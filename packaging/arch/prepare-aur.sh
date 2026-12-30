#!/usr/bin/env bash
# SPDX-License-Identifier: WTFPL
set -euo pipefail

# Generate a publishable PKGBUILD and .SRCINFO only after the release tag exists.
if (( $# != 2 )); then
  echo 'Usage: prepare-aur.sh /path/to/verified/sangui-X.Y.Z.tar.gz /path/to/aur-checkout' >&2
  exit 2
fi
here=$(CDPATH= cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd -P)
archive=$(realpath -- "$1")
out=$(realpath -m -- "$2")
command -v makepkg >/dev/null && command -v python3 >/dev/null || { echo 'Run on Arch/CachyOS with makepkg and python installed.' >&2; exit 1; }
[[ -f $archive ]]
[[ $(basename -- "$archive") =~ ^sangui-((0|[1-9][0-9]{0,8})\.(0|[1-9][0-9]{0,8})\.(0|[1-9][0-9]{0,8}))\.tar\.gz$ ]] || {
  echo 'Expected the release tag source archive, not the pre-built binary.' >&2; exit 1;
}
version=${BASH_REMATCH[1]}
# Inspect archive metadata only; the verified release must have a single safe source root.
python3 - "$archive" "sangui-$version" <<'PYTHON'
import sys
import tarfile

archive, root = sys.argv[1:]
seen = set()
with tarfile.open(archive, "r:gz") as source:
    for member in source:
        name = member.name.rstrip("/")
        parts = name.split("/")
        if (parts[0] != root or any(part in ("", ".", "..") for part in parts)
                or name in seen or not (member.isdir() or member.isfile())
                or (name == root and not member.isdir())):
            sys.exit("Invalid release source archive member")
        seen.add(name)
if root not in seen or len(seen) < 2:
    sys.exit("Missing release source root")
PYTHON
sha=$(sha256sum -- "$archive")
sha=${sha%% *}
[[ $sha =~ ^[0-9a-f]{64}$ ]]
mkdir -p -- "$out"
sed -e "s/@PKGVER@/$version/" -e "s/@SOURCE_SHA256@/$sha/" "$here/PKGBUILD.in" > "$out/PKGBUILD"
install -m644 "$here/../../LICENSE" "$out/LICENSE"
(cd "$out"; makepkg --printsrcinfo > .SRCINFO)
printf 'Prepared %s/PKGBUILD, .SRCINFO and LICENSE with source SHA-256 %s\n' "$out" "$sha"
echo 'Verify the source archive, run makepkg --verifysource, build and run namcap before publishing.'
