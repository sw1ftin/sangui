#!/usr/bin/env python3
"""Inert local tar fixtures for the pre-install compiler package policy."""
import io
import pathlib
import subprocess
import sys
import tarfile
import tempfile

repo = pathlib.Path(__file__).resolve().parents[1]
validator = repo / "packaging/arch/verify-compiler-archive.py"
directories = [
    "usr", "usr/bin", "usr/lib", "usr/lib/blood", "usr/lib/blood/std-store",
    "usr/lib/blood/share", "usr/share", "usr/share/licenses", "usr/share/licenses/blood-lang",
]
files = [
    ".PKGINFO", ".BUILDINFO", ".MTREE",
    "usr/lib/blood/blood", "usr/lib/blood/blood-dev",
    "usr/lib/blood/std-store/store.bin", "usr/lib/blood/share/README.md",
    "usr/share/licenses/blood-lang/LICENSE", "usr/share/licenses/blood-lang/UNICODE-LICENSE.txt",
    "usr/share/licenses/blood-lang/THIRD-PARTY-NOTICES.md",
]


def add(archive, name, kind=tarfile.REGTYPE, mode=0o644, link="", uid=0, pax=None):
    info = tarfile.TarInfo(name)
    info.type, info.mode, info.linkname, info.uid = kind, mode, link, uid
    info.pax_headers = pax or {}
    data = b"fixture" if kind == tarfile.REGTYPE else b""
    info.size = len(data)
    archive.addfile(info, io.BytesIO(data))


def fixture(path, case):
    with tarfile.open(path, "w", format=tarfile.PAX_FORMAT) as archive:
        for name in directories:
            add(archive, name, tarfile.DIRTYPE, 0o755)
        for name in files:
            if case == "missing" and name.endswith("/LICENSE"):
                continue
            mode = 0o755 if name in ("usr/lib/blood/blood", "usr/lib/blood/blood-dev") else 0o644
            if name == "usr/lib/blood/blood":
                mode = {"setuid": 0o4755, "setgid": 0o2755, "writable": 0o777}.get(case, mode)
            add(archive, name, mode=mode, uid=1000 if case == "owner" and name == ".MTREE" else 0,
                pax={"SCHILY.xattr.security.capability": "fixture"} if case == "xattr" and name == ".PKGINFO" else None)
        add(archive, "usr/bin/blood", tarfile.SYMTYPE, 0o777,
            "/etc/passwd" if case == "wrong-link" else "../lib/blood/blood")
        add(archive, "usr/bin/blood-dev", tarfile.SYMTYPE, 0o777, "../lib/blood/blood-dev")
        if case == "duplicate":
            add(archive, "./.PKGINFO")
        elif case == "traversal":
            add(archive, "usr/lib/blood/share/../../outside")
        elif case == "absolute":
            add(archive, "/usr/lib/blood/share/outside")
        elif case == "unexpected":
            add(archive, ".INSTALL")
        elif case == "fifo":
            add(archive, "usr/lib/blood/share/fifo", tarfile.FIFOTYPE)
        elif case == "unexpected-link":
            add(archive, "usr/lib/blood/share/link", tarfile.SYMTYPE, 0o777, "../blood")
        elif case == "hardlink":
            add(archive, "usr/lib/blood/share/link", tarfile.LNKTYPE, 0o644, "usr/lib/blood/blood")
        elif case == "file-parent":
            add(archive, "usr/lib/blood/share/README.md/child")
        elif case == "control":
            add(archive, "usr/lib/blood/share/new\nline")
    if case == "trailing":
        with path.open("ab") as stream:
            stream.write(b"unexpected archive data")


with tempfile.TemporaryDirectory() as work:
    cases = ("valid", "missing", "setuid", "setgid", "writable", "owner", "xattr", "wrong-link",
             "duplicate", "traversal", "absolute", "unexpected", "fifo", "unexpected-link",
             "hardlink", "file-parent", "control", "trailing")
    for case in cases:
        archive = pathlib.Path(work) / f"{case}.tar"
        fixture(archive, case)
        result = subprocess.run([sys.executable, validator, archive], capture_output=True, text=True)
        assert (result.returncode == 0) == (case == "valid"), (case, result.stdout, result.stderr)
print(f"PASS: frozen compiler archive policy, 1 valid and {len(cases)-1} rejected inert tar cases")
