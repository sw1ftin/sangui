#!/usr/bin/env bash
# Stage a versioned binary archive. This script never installs anything.
set -euo pipefail

if [[ $# != 4 ]]; then
    echo "Usage: $0 vX.Y.Z BUILT_BINARIES BLOOD_DISTRIBUTION OUTPUT_DIR" >&2
    exit 2
fi
tag=$1
if [[ ! $tag =~ ^v(0|[1-9][0-9]*)\.(0|[1-9][0-9]*)\.(0|[1-9][0-9]*)$ ]]; then
    echo "Expected a release tag in vX.Y.Z format" >&2
    exit 2
fi

repo=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.." && pwd -P)
bins=$(realpath -- "$2")
blood_dist=$(realpath -- "$3")
out=$(realpath -m -- "$4")
stem="sangui-$tag-linux-x86_64"
for binary in sangui sangui-lock; do
    [[ -f $bins/$binary && -x $bins/$binary ]] || { echo "Missing executable: $bins/$binary" >&2; exit 1; }
done
metadata="$bins/RELEASE-METADATA.txt"
[[ -s $metadata ]] && cmp -s -- "$metadata" <(bash "$repo/scripts/release-identity.sh" "$repo" "$tag") ||
    { echo 'Build metadata is missing or does not match the checkout' >&2; exit 1; }
for notice in LICENSE THIRD-PARTY-NOTICES.md UNICODE-LICENSE.txt; do
    [[ -f $blood_dist/$notice ]] || { echo "Missing Blood distribution notice: $notice" >&2; exit 1; }
done
for path in "$out/$stem.tar.gz" "$out/SHA256SUMS" "$out/RELEASE-NOTES.md"; do
    [[ ! -e $path && ! -L $path ]] || { echo "Refusing to overwrite $path" >&2; exit 1; }
done

work=$(mktemp -d)
trap 'rm -rf -- "$work"' EXIT
tree="$work/$stem"
for binary in sangui sangui-lock; do
    install -Dm755 "$bins/$binary" "$tree/usr/bin/$binary"
done
for asset in sangui.settings.desktop sangui.agent-hub.desktop; do
    install -Dm644 "$repo/assets/$asset" "$tree/usr/share/applications/$asset"
done
for asset in sangui.svg sangui-settings.svg sangui-agent-hub.svg; do
    install -Dm644 "$repo/assets/$asset" "$tree/usr/share/icons/hicolor/scalable/apps/$asset"
done
for asset in pulse.jpg pulse-angular.jpg; do
    install -Dm644 "$repo/assets/$asset" "$tree/usr/share/sangui/wallpapers/$asset"
done
for notice in LICENSE THIRD_PARTY_NOTICES.md; do
    install -Dm644 "$repo/$notice" "$tree/usr/share/licenses/sangui/$notice"
done
for notice in LICENSE THIRD-PARTY-NOTICES.md UNICODE-LICENSE.txt; do
    install -Dm644 "$blood_dist/$notice" "$tree/usr/share/licenses/sangui/blood/$notice"
done
install -m644 "$repo/README.md" "$tree/README.md"
install -m644 "$metadata" "$tree/RELEASE-METADATA.txt"
if [[ -f $repo/docs/releases/$tag.md ]]; then
    install -m644 "$repo/docs/releases/$tag.md" "$tree/RELEASE-NOTES.md"
else
    printf '# Sangui %s\n\nSee the [installation and safety guidance](https://github.com/sw1ftin/sangui/blob/%s/README.md). Hyprland is the primary target; Niri support and the optional locker remain experimental.\n' "$tag" "$tag" > "$tree/RELEASE-NOTES.md"
    chmod 644 "$tree/RELEASE-NOTES.md"
fi
epoch=${SOURCE_DATE_EPOCH:-$(git -C "$repo" log -1 --format=%ct)}
tar --sort=name --mtime="@$epoch" --owner=0 --group=0 --numeric-owner \
    -C "$work" -cf - "$stem" | gzip -n > "$work/$stem.tar.gz"
(cd "$work"; sha256sum "$stem.tar.gz" > SHA256SUMS)
mkdir -p -- "$out"
install -m644 "$work/$stem.tar.gz" "$out/$stem.tar.gz"
install -m644 "$work/SHA256SUMS" "$out/SHA256SUMS"
install -m644 "$tree/RELEASE-NOTES.md" "$out/RELEASE-NOTES.md"
(cd "$out"; sha256sum --check SHA256SUMS)
