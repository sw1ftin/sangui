#!/usr/bin/env bash
# SPDX-License-Identifier: WTFPL
# Deliberately manual, runs only in an already prepared clean Arch environment.
# No package install, AUR submission, network setup or credentials in this gate.
set -euo pipefail
if (( $# != 3 )); then
  echo 'Usage: verify-aur.sh VERIFIED_SOURCE.tar.gz EXPECTED_SHA256 NEW_OUTPUT_DIR' >&2
  exit 2
fi
(( EUID != 0 )) || { echo 'Run the package build as an unprivileged user' >&2; exit 1; }
archive=$(realpath -- "$1")
expected=$2
out=$(realpath -m -- "$3")
[[ -f $archive && $expected =~ ^[0-9a-f]{64}$ ]] || { echo 'Expected regular source archive and a lowercase SHA-256' >&2; exit 2; }
actual=$(sha256sum -- "$archive"); actual=${actual%% *}
[[ $actual == "$expected" ]] || { echo 'Source SHA-256 mismatch' >&2; exit 1; }
[[ ! -L $3 && ! -e $out && ! -L $out ]] || { echo 'Output directory must not exist' >&2; exit 1; }
[[ $(basename -- "$archive") =~ ^sangui-((0|[1-9][0-9]{0,8})\.(0|[1-9][0-9]{0,8})\.(0|[1-9][0-9]{0,8}))\.tar\.gz$ ]] || {
  echo 'Expected tagged source archive, not binary release' >&2; exit 2;
}
version=${BASH_REMATCH[1]}
. /etc/os-release
[[ ${ID:-} == arch ]] || { echo 'The clean package gate requires official Arch Linux' >&2; exit 1; }
for cmd in makepkg namcap pacman blood clang pkg-config ffmpeg python3 desktop-file-validate bsdtar readelf; do
  command -v "$cmd" >/dev/null || { echo "Missing prepared dependency: $cmd" >&2; exit 1; }
done
[[ $(pacman -Q blood-lang) =~ ^blood-lang\ 0\.0\.30-[0-9]+$ ]] || { echo 'Expected reviewed installed blood-lang 0.0.30 package' >&2; exit 1; }
python3 -c 'from PIL import Image, ImageChops'
pkg-config --exists libcurl libsecret-1
# Inputs and dependencies are already verified and provisioned. Do not fetch or
# execute an AUR recipe here; the release source below is pinned by expected SHA.
here=$(CDPATH= cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd -P)
umask 077
mkdir -- "$out"
"$here/prepare-aur.sh" "$archive" "$out"
cp -- "$archive" "$out/$(basename -- "$archive")"
cd "$out"
pacman -Q > installed-package-versions.txt
export SRCDEST="$out" PKGDEST="$out" SRCPKGDEST="$out" BUILDDIR="$out/build" LOGDEST="$out"
mkdir -- "$BUILDDIR"
# No --syncdeps, --install, sudo, credentials, or skip-checksum flags.
makepkg --verifysource
makepkg --cleanbuild --clean --noconfirm --log
mapfile -t packages < <(makepkg --packagelist)
(( ${#packages[@]} == 1 )) || { echo 'Expected exactly one package' >&2; exit 1; }
package=$(realpath -- "${packages[0]}")
[[ $package == "$out"/sangui-"$version"-1-x86_64.pkg.tar.* && -f $package ]] || { echo 'Unexpected package path' >&2; exit 1; }
# Persist lint output rather than hiding warnings. Review namcap's diagnostics
# before publication even when its exit code is zero.
namcap PKGBUILD "$package" 2>&1 | tee namcap.txt
pacman -Qip "$package" | tee package-info.txt
pacman -Qlp "$package" | tee manifest.txt
# Inspect the actual tar members, including hidden .INSTALL metadata that
# pacman's normal file listing does not expose.
bsdtar -tf "$package" | sed 's|^\./||' > tar-manifest.txt
bsdtar -tvf "$package" > tar-modes.txt
for path in usr/bin/sangui usr/bin/sangui-lock usr/bin/sangui-plugin-host \
    usr/share/licenses/sangui/Geist-OFL.txt; do
  grep -Fxq -- "$path" tar-manifest.txt || { echo "Missing package path: $path" >&2; exit 1; }
done
if grep -Eq '^etc(/|$)|^usr/lib/(systemd|sangui)(/|$)|^usr/share/(dbus-1|polkit-1)(/|$)|^usr/share/applications/.*autostart|^\.INSTALL$|\.install$' tar-manifest.txt; then
  echo 'Unexpected service, PAM, updater or install hook in package' >&2; exit 1
fi
mkdir -- elf-proof
for binary in sangui sangui-lock sangui-plugin-host; do
  bsdtar -xOf "$package" "usr/bin/$binary" > "elf-proof/$binary"
  readelf -h -d "elf-proof/$binary" > "elf-proof/$binary.txt"
  rm -- "elf-proof/$binary"
done
sha256sum -- "$package" | tee package.sha256
printf 'Package built at %s. Review namcap.txt and manifest.txt before publishing.\n' "$package"
