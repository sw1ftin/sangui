#!/usr/bin/env bash
# SPDX-License-Identifier: WTFPL
# Manual Arch CI only. Build the independently pinned AUR recipe as an unprivileged user.
set -euo pipefail
(( EUID != 0 )) || { echo 'Run the compiler build as an unprivileged user' >&2; exit 1; }
(( $# == 1 )) || { echo 'Usage: prepare-compiler-ci.sh NEW_WORK_DIR' >&2; exit 2; }
work=$(realpath -m -- "$1")
[[ ! -e $work && ! -L $1 ]] || { echo 'Compiler work directory must be new' >&2; exit 1; }
. /etc/os-release
[[ ${ID:-} == arch ]] || { echo 'Requires the prepared Arch CI container' >&2; exit 1; }
for program in git makepkg sha256sum pacman bsdtar; do command -v "$program" >/dev/null; done
umask 077
mkdir -- "$work"
mkdir -- "$work/recipe" "$work/src" "$work/out" "$work/build"
readonly aur_commit=813c7c5df7d65d0f5c3c28d3e0b2a5fa00f24ddb
readonly recipe_sha=97e4d01dc3995ef22ed675a48250ae62e3a081354ac09daa9554a868e6b46f96
readonly info_sha=414babf02c4cc11c457eae2084fbe87f01fa02af7b81e0e053e14c4bb90124ee
# Do not run checkout hooks or use arbitrary AUR references. Read only the two reviewed files.
git init -q "$work/aur"
git -C "$work/aur" -c credential.helper= fetch --no-tags --depth=1 \
  https://aur.archlinux.org/blood-lang.git "$aur_commit"
[[ $(git -C "$work/aur" rev-parse FETCH_HEAD) == "$aur_commit" ]]
[[ $(git -C "$work/aur" ls-tree --name-only FETCH_HEAD) == $'.SRCINFO\nPKGBUILD' ]]
git -C "$work/aur" show FETCH_HEAD:PKGBUILD > "$work/recipe/PKGBUILD"
git -C "$work/aur" show FETCH_HEAD:.SRCINFO > "$work/recipe/.SRCINFO"
printf '%s  %s\n%s  %s\n' "$recipe_sha" "$work/recipe/PKGBUILD" \
  "$info_sha" "$work/recipe/.SRCINFO" | sha256sum -c -
cd "$work/recipe"
export SRCDEST="$work/src" PKGDEST="$work/out" BUILDDIR="$work/build" LOGDEST="$work/out"
export BLOOD_JOBS=2 MAKEFLAGS=-j2
makepkg --verifysource
# Verify both exact upstream files independently of makepkg's own source check.
printf '%s  %s\n%s  %s\n' \
  '29e0f3b40f6ef090eb334f1909a25c95c7194065a64277b2a367e8b742040b26' "$SRCDEST/v0.0.30.tar.gz" \
  '9b79537d6096747979ea1d63d92a14aacd4a041ab8e1b4c6e8e74329ab421083' "$SRCDEST/blood-0.0.29-linux-x86_64.tar.gz" | sha256sum -c -
# The AUR recipe itself checks the upstream seed pin and tests the source-built compiler.
# No --syncdeps, sudo, --install, skip checksum/signature flags or user credentials.
makepkg --cleanbuild --clean --noconfirm --log
mapfile -t paths < <(makepkg --packagelist)
(( ${#paths[@]} == 1 ))
readonly package="$work/out/blood-lang-0.0.30-2-x86_64.pkg.tar.zst"
[[ ${paths[0]} == "$package" && -f $package && ! -L $package ]]
[[ $(pacman -Qp "$package") == 'blood-lang 0.0.30-2' ]]
bsdtar -tf "$package" | sed 's|^\./||' > "$work/compiler-manifest.txt"
# Permit only the reviewed compiler/store/tools/license locations and standard metadata.
while IFS= read -r name; do
  name=${name%/}
  [[ -n $name && $name != /* && /$name/ != *'/../'* && /$name/ != *'/./'* && /$name/ != *'//'* ]] || exit 1
  case "$name" in
    .PKGINFO|.BUILDINFO|.MTREE|usr|usr/bin|usr/bin/blood|usr/bin/blood-dev|usr/lib|usr/lib/blood|usr/lib/blood/*|usr/share|usr/share/licenses|usr/share/licenses/blood-lang|usr/share/licenses/blood-lang/*) ;;
    *) echo "Unexpected compiler package member" >&2; exit 1;;
  esac
done < "$work/compiler-manifest.txt"
for path in usr/bin/blood usr/lib/blood/blood usr/share/licenses/blood-lang/LICENSE; do
  grep -Fxq -- "$path" "$work/compiler-manifest.txt"
done
sha256sum -- "$package" > "$work/compiler-package.sha256"
printf '%s\n' "$aur_commit" > "$work/aur-commit.txt"
printf '%s  PKGBUILD\n%s  .SRCINFO\n' "$recipe_sha" "$info_sha" > "$work/aur-recipe.sha256"
pacman -Qip "$package" > "$work/compiler-package-info.txt"
