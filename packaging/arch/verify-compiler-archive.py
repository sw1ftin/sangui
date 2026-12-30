#!/usr/bin/env python3
"""Check the frozen, decompressed Blood compiler package before container root install."""
import os
import pathlib
import sys
import tarfile

LIMIT = 2 * 1024**3
METADATA = {".PKGINFO", ".BUILDINFO", ".MTREE"}
DIRS = {
    "usr", "usr/bin", "usr/lib", "usr/lib/blood", "usr/lib/blood/std-store",
    "usr/lib/blood/share", "usr/share", "usr/share/licenses", "usr/share/licenses/blood-lang",
}
LINKS = {
    "usr/bin/blood": "../lib/blood/blood",
    "usr/bin/blood-dev": "../lib/blood/blood-dev",
}
BINARIES = {"usr/lib/blood/blood", "usr/lib/blood/blood-dev"}
LICENSES = {
    "usr/share/licenses/blood-lang/" + n
    for n in ("LICENSE", "UNICODE-LICENSE.txt", "THIRD-PARTY-NOTICES.md")
}
REQUIRED = METADATA | DIRS | set(LINKS) | BINARIES | LICENSES
PAX_KEYS = {
    "path", "linkpath", "size", "mtime", "atime", "ctime", "uid", "gid", "uname",
    "gname", "hdrcharset", "LIBARCHIVE.creationtime",
}


def require(ok, message):
    if not ok:
        raise ValueError(message)


def member_name(raw):
    name = raw[2:] if raw.startswith("./") else raw
    require(
        bool(name) and all(part not in ("", ".", "..") for part in name.split("/"))
        and "\\" not in name
        and not any(ord(c) < 32 or ord(c) == 127 for c in name),
        "unsafe archive member path",
    )
    return name


def validate(path):
    path = pathlib.Path(path)
    require(path.is_file() and not path.is_symlink() and 0 < path.stat().st_size <= LIMIT,
            "expected bounded regular frozen tar")
    seen = {}
    payload_end = 0
    with tarfile.open(path, "r:") as archive:
        for member in archive:
            name = member_name(member.name)
            require(name not in seen, "duplicate archive member")
            require(member.uid == 0 and member.gid == 0, "unexpected file ownership")
            require(not (member.mode & 0o7000), "setuid, setgid or sticky mode refused")
            require(not member.sparse, "sparse entry refused")
            require(set(member.pax_headers) <= PAX_KEYS, "unexpected extended metadata (ACL/xattr/flags)")
            require(set(archive.pax_headers) <= PAX_KEYS, "unexpected global extended metadata")
            if name in LINKS:
                require(member.type == tarfile.SYMTYPE and member.linkname == LINKS[name],
                        "unexpected compiler link")
                require(member.size == 0, "unexpected link data")
                kind = "link"
            elif name in DIRS:
                require(member.type == tarfile.DIRTYPE and member.size == 0, "expected directory")
                kind = "directory"
            elif name in METADATA | BINARIES | LICENSES:
                require(member.type in (tarfile.REGTYPE, tarfile.AREGTYPE), "expected regular file")
                require(member.size > 0, "expected nonempty file")
                if name in BINARIES:
                    require(member.mode & 0o111 == 0o111, "compiler binary must be executable")
                kind = "file"
            elif name.startswith(("usr/lib/blood/std-store/", "usr/lib/blood/share/")):
                require(member.type in (tarfile.REGTYPE, tarfile.AREGTYPE, tarfile.DIRTYPE),
                        "unexpected compiler store/share entry type")
                kind = "directory" if member.type == tarfile.DIRTYPE else "file"
                require(kind != "directory" or member.size == 0, "unexpected directory data")
            else:
                raise ValueError("unexpected compiler package path")
            if kind != "link":
                require(not (member.mode & 0o022), "group/other writable mode refused")
            require(0 <= member.size <= LIMIT, "oversize archive member")
            payload_end = max(payload_end, member.offset_data + ((member.size + 511) // 512) * 512)
            seen[name] = kind
        require(set(archive.pax_headers) <= PAX_KEYS, "unexpected global extended metadata")
    require(REQUIRED <= seen.keys(), "missing required compiler files, links or directories")
    for name in seen:
        parent = pathlib.PurePosixPath(name).parent
        while str(parent) != ".":
            require(seen.get(str(parent)) == "directory", "member parent missing or not a directory")
            parent = parent.parent
    for prefix in ("usr/lib/blood/std-store/", "usr/lib/blood/share/"):
        require(any(name.startswith(prefix) and kind == "file" for name, kind in seen.items()),
                "empty compiler store or share")
    # Reject appended payloads/concatenated archives: only zero end blocks/padding
    # may remain after the final tar member.
    with path.open("rb") as stream:
        stream.seek(payload_end)
        tail_size = os.fstat(stream.fileno()).st_size - payload_end
        require(tail_size >= 1024, "missing tar end blocks")
        while chunk := stream.read(1024 * 1024):
            require(not any(chunk), "unexpected data after tar members")
    print(f"Verified compiler archive: {len(seen)} members, exactly two expected links, no privileged metadata")


if __name__ == "__main__":
    try:
        require(len(sys.argv) == 2, "Usage: verify-compiler-archive.py FROZEN_UNCOMPRESSED_TAR")
        validate(sys.argv[1])
    except (OSError, ValueError, tarfile.TarError) as error:
        sys.exit(f"Compiler archive refused: {error}")
