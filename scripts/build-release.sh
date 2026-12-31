#!/usr/bin/env bash
# Build and test both binaries, then call the same staging code used by CI.
# The pinned, extracted Blood distribution must already be present.
set -euo pipefail
if [[ $# != 3 ]]; then
    echo "Usage: $0 vX.Y.Z BLOOD_DISTRIBUTION OUTPUT_DIR" >&2
    exit 2
fi
tag=$1
[[ $tag =~ ^v(0|[1-9][0-9]{0,8})\.(0|[1-9][0-9]{0,8})\.(0|[1-9][0-9]{0,8})$ ]] || { echo "Expected vX.Y.Z" >&2; exit 2; }
[[ $(uname -s) == Linux && $(uname -m) == x86_64 ]] || { echo 'Release target is Linux x86_64' >&2; exit 2; }
repo=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.." && pwd -P)
blood_dist=$(realpath -- "$2")
out=$(realpath -m -- "$3")
blood="$blood_dist/blood"
[[ -x $blood ]] || { echo "Missing compiler: $blood" >&2; exit 1; }
[[ $("$blood" --version) == 'blood 0.0.28 '* ]] || { echo 'Blood 0.0.28 is required' >&2; exit 1; }

python=${PYTHON:-python3}
for tool in clang pkg-config "$python"; do
    command -v "$tool" >/dev/null || { echo "Missing tool: $tool" >&2; exit 1; }
done
pkg-config --exists wayland-client wayland-cursor cairo freetype2 fontconfig xkbcommon gio-unix-2.0 json-c gdk-pixbuf-2.0
work=$(mktemp -d)
trap 'rm -rf -- "$work"' EXIT
# The requested archive name is not proof of an installed version.
bash "$repo/scripts/release-identity.sh" "$repo" "$tag" > "$work/RELEASE-METADATA.txt"
mapfile -t identity < "$work/RELEASE-METADATA.txt"
export SANGUI_BUILD_VERSION=${identity[1]#version=}
export SANGUI_BUILD_OFFICIAL_RELEASE=${identity[4]#official=}
cat "$work/RELEASE-METADATA.txt"
# Stage the exact optional helper before compilation, and pin its bytes only
# in official release builds so the app never trusts a receipt alone.
install -m755 "$repo/scripts/local-release-install.py" "$work/sangui-update-apply"
export SANGUI_UPDATE_HELPER_SHA256=
if [[ $SANGUI_BUILD_OFFICIAL_RELEASE == 1 ]]; then
    helper_hash=$(sha256sum "$work/sangui-update-apply")
    export SANGUI_UPDATE_HELPER_SHA256=${helper_hash%% *}
fi
# Blood manifests use Arch GLib include paths. Add distro-specific paths.
export SANGUI_CLANG=$(command -v clang)
cat > "$work/clang" <<'WRAPPER'
#!/usr/bin/env bash
set -euo pipefail
flags=$(pkg-config --cflags gio-unix-2.0 gdk-pixbuf-2.0 freetype2 fontconfig)
for optional in libcurl libsecret-1; do
    if pkg-config --exists "$optional"; then flags+=" $(pkg-config --cflags "$optional")"; fi
done
read -r -a includes <<< "$flags"
exec "$SANGUI_CLANG" "${includes[@]}" \
    "-DSANGUI_BUILD_VERSION=\"$SANGUI_BUILD_VERSION\"" \
    "-DSANGUI_BUILD_OFFICIAL_RELEASE=$SANGUI_BUILD_OFFICIAL_RELEASE" \
    "-DSANGUI_UPDATE_HELPER_SHA256=\"$SANGUI_UPDATE_HELPER_SHA256\"" "$@"
WRAPPER
chmod 755 "$work/clang"
export BLOOD_CC="$work/clang"
export BLOOD_CPU=generic
export BLOOD_TOOLCHAIN=0.0.28
export BLOOD_JOBS=${BLOOD_JOBS:-2}
export BLOOD_NO_VERDICT_CACHE=1
export PATH="$blood_dist:$PATH"

cd "$repo"
"$blood" check
# Policy/unit tests run in Blood's VM; the two native smoke tests below
# separately exercise the compiled C FFI and actual CPU renderer.
"$blood" test --engine vm 2>&1 | tee "$work/blood-test.log"
summary=$(grep -E '^ok listed=0 picked=[0-9]+ executed=[0-9]+ passed=[0-9]+ failed=0 skipped=0 refused=0$' "$work/blood-test.log" | tail -1)
[[ $summary =~ picked=([1-9][0-9]*)\ executed=([1-9][0-9]*)\ passed=([1-9][0-9]*) ]]
[[ ${BASH_REMATCH[1]} == "${BASH_REMATCH[2]}" && ${BASH_REMATCH[2]} == "${BASH_REMATCH[3]}" ]] || { echo 'Not all workspace tests passed' >&2; exit 1; }
"$blood" lint
"$blood" build --release -o "$work/sangui"
(cd lockscreen && "$blood" build --release -o "$work/sangui-lock")
# Both binaries resolve bundled wallpapers relative to /proc/self/exe. Match
# a source checkout during headless tests instead of silently using fallback colors.
ln -s -- "$repo/assets" "$work/assets"
env -u WAYLAND_DISPLAY "$python" tests/preview.py "$work/sangui"
"$python" tests/profile_avatar_wait.py "$work/sangui"
env -u WAYLAND_DISPLAY "$python" lockscreen/tests/preview.py "$work/sangui-lock" --bundled-assets
"$python" tests/release_identity.py
"$python" tests/auto_release.py
"$python" tests/local_release_install.py
"$python" tests/release_package.py
"$python" tests/aur_package.py
"$python" lockscreen/tests/packaging.py
bash tests/install_test.sh
# Confirm dynamic runtime libraries were resolved on the build runner.
for binary in sangui sangui-lock; do
    dependencies=$(ldd "$work/$binary")
    printf '%s dependencies:\n%s\n' "$binary" "$dependencies"
    if grep -Eq 'not found|libwgpu|libvulkan|libQt[56]|libgtk-[34]|libwebkit' <<< "$dependencies"; then
        echo "Unexpected or missing dynamic runtime dependency: $binary" >&2
        exit 1
    fi
done
bash scripts/package-release.sh "$tag" "$work" "$blood_dist" "$out"
