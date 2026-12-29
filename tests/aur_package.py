#!/usr/bin/env python3
"""Exercise the generated AUR recipe with inert source and a real C marker fixture."""
import hashlib
import os
import pathlib
import shutil
import subprocess
import tarfile
import tempfile

repo=pathlib.Path(__file__).resolve().parents[1]
with tempfile.TemporaryDirectory() as work:
    root=pathlib.Path(work)
    tools=root/'tools';tools.mkdir()
    src=root/'src';src.mkdir()
    checkout=src/'sangui-0.0.1';checkout.mkdir()
    shutil.copyfile(repo/'native/build_version.h',checkout/'build_version.h')
    (checkout/'marker.c').write_text('#include "build_version.h"\n#include <stdio.h>\nint main(void){printf("%s|%d|%s", SANGUI_BUILD_VERSION, SANGUI_BUILD_OFFICIAL_RELEASE, SANGUI_UPDATE_HELPER_SHA256);return 0;}\n')
    archive=root/'sangui-0.0.1.tar.gz'
    with tarfile.open(archive,'w:gz') as tar:
        tar.add(checkout,arcname=checkout.name)
    def executable(name,text):
        path=tools/name;path.write_text(text);path.chmod(0o755)
    executable('makepkg','#!/usr/bin/env bash\nset -eu\n[[ $* == --printsrcinfo ]]\nprintf "pkgbase = sangui\\n"\n')
    cc=shutil.which('clang') or shutil.which('cc')
    assert cc
    executable('clang',f'#!/usr/bin/env bash\nexec "{cc}" "$@"\n')
    executable('blood','#!/usr/bin/env bash\nset -eu\nif [[ $* == --version ]]; then echo "blood 0.0.26 (fixture)"; else [[ $* == "build --release --frozen -o sangui" ]]; "${BLOOD_CC:-clang}" marker.c -o sangui; fi\n')
    out=root/'recipe'
    env=dict(os.environ,PATH=str(tools)+os.pathsep+os.environ['PATH'])
    env.pop('BLOOD_CC',None)
    result=subprocess.run(['bash',repo/'packaging/arch/prepare-aur.sh',archive,out],env=env,check=True,capture_output=True)
    pkgbuild=out/'PKGBUILD'
    assert hashlib.sha256(archive.read_bytes()).hexdigest() in pkgbuild.read_text()
    assert '@SOURCE_SHA256@' not in pkgbuild.read_text()
    assert (out/'.SRCINFO').read_text()=='pkgbase = sangui\n'
    assert (out/'LICENSE').read_bytes()==(repo/'LICENSE').read_bytes()
    subprocess.run(['bash','-n',pkgbuild],check=True)
    # Caller-provided official/digest variables must never make this package
    # appear as an official user-local archive installation.
    env.update(SANGUI_BUILD_OFFICIAL_RELEASE='1',SANGUI_UPDATE_HELPER_SHA256='f'*64,SANGUI_BUILD_VERSION='v9.9.9')
    subprocess.run(['bash','-euc','source "$1"; export srcdir="$2"; cd "$2"; build','fixture',pkgbuild,src],env=env,check=True,capture_output=True)
    assert subprocess.check_output([checkout/'sangui'],text=True)=='v0.0.1|0|'
    assert not list(src.glob('.sangui-package-clang.*'))
    malformed=subprocess.run(['bash','-euc','source "$1"; pkgver="01.0.1"; export srcdir="$2"; cd "$2"; build','fixture',pkgbuild,src],env=env,capture_output=True)
    assert malformed.returncode!=0 and b'Expected a numeric release version' in malformed.stderr
print('PASS: generated inert recipe, exact source checksum, compiled package version and nonofficial origin, no helper digest, malformed version refused')
