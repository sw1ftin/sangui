#!/usr/bin/env python3
"""Exercise the generated AUR recipe with inert source and a real C marker fixture."""
import ast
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
    checkout=src/'sangui-0.0.32';checkout.mkdir()
    for sub in ('lockscreen','plugin-sdk/runtime'):
        (checkout/sub).mkdir(parents=True)
        shutil.copyfile(repo/'native/build_version.h',checkout/sub/'build_version.h')
    shutil.copyfile(repo/'native/build_version.h',checkout/'build_version.h')
    (checkout/'marker.c').write_text('#include "build_version.h"\n#include <stdio.h>\nint main(void){printf("%s|%d|%s", SANGUI_BUILD_VERSION, SANGUI_BUILD_OFFICIAL_RELEASE, SANGUI_UPDATE_HELPER_SHA256);return 0;}\n')
    for sub in ('lockscreen','plugin-sdk/runtime'):
        shutil.copyfile(checkout/'marker.c', checkout/sub/'marker.c')
    for name in ('assets','LICENSE','THIRD_PARTY_NOTICES.md'):
        if (repo/name).is_dir(): shutil.copytree(repo/name,checkout/name)
        else: shutil.copyfile(repo/name,checkout/name)
    # Later released sources embed Geist and provide its separate OFL notice.
    fonts=checkout/'assets/fonts';fonts.mkdir(exist_ok=True)
    font_license=fonts/'Geist-OFL.txt'
    if not font_license.exists(): font_license.write_text('fixture font OFL notice')
    archive=root/'sangui-0.0.32.tar.gz'
    with tarfile.open(archive,'w:gz') as tar:
        tar.add(checkout,arcname=checkout.name)
    def executable(name,text):
        path=tools/name;path.write_text(text);path.chmod(0o755)
    executable('pkg-config','#!/usr/bin/env bash\nset -eu\n[[ $* == "--cflags libcurl libsecret-1" ]]\nprintf "\\n"\n')
    executable('makepkg','#!/usr/bin/env bash\nset -eu\n[[ $* == --printsrcinfo ]]\nprintf "pkgbase = sangui\\n"\n')
    cc=shutil.which('clang') or shutil.which('cc')
    assert cc
    executable('clang',f'#!/usr/bin/env bash\nexec "{cc}" "$@"\n')
    executable('blood','#!/usr/bin/env bash\nset -eu\nif [[ $* == --version ]]; then echo "blood 0.0.28 (fixture)"; else [[ $# == 5 && $1 == build && $2 == --release && $3 == --frozen && $4 == -o ]]; "${BLOOD_CC:-clang}" marker.c -o "$5"; fi\n')
    out=root/'recipe'
    env=dict(os.environ,PATH=str(tools)+os.pathsep+os.environ['PATH'])
    env.pop('BLOOD_CC',None)
    result=subprocess.run(['bash',repo/'packaging/arch/prepare-aur.sh',archive,out],env=env,check=True,capture_output=True)
    # A renamed unrelated archive or a member escaping the version root is not valid source.
    for name in ('unrelated/file','sangui-0.0.33/../../escape'):
        bad=root/'sangui-0.0.33.tar.gz'
        with tarfile.open(bad,'w:gz') as tar:
            info=tarfile.TarInfo(name)
            tar.addfile(info)
        rejected=subprocess.run(['bash',repo/'packaging/arch/prepare-aur.sh',bad,root/'bad-recipe'],env=env,capture_output=True)
        assert rejected.returncode!=0,name
    # The independent clean Arch gate rejects incorrect source bytes and an
    # existing destination before invoking any build tool. It never uses sudo.
    gate=repo/'packaging/arch/verify-aur.sh'
    wrong=root/'wrong-gate'
    rejected=subprocess.run(['bash',gate,archive,'0'*64,wrong],env=env,capture_output=True)
    assert rejected.returncode!=0 and b'Source SHA-256 mismatch' in rejected.stderr
    assert not wrong.exists()
    exists=root/'existing-gate';exists.mkdir()
    rejected=subprocess.run(['bash',gate,archive,hashlib.sha256(archive.read_bytes()).hexdigest(),exists],env=env,capture_output=True)
    assert rejected.returncode!=0 and b'Output directory must not exist' in rejected.stderr
    dangling=root/'dangling-gate';dangling.symlink_to(root/'not-created')
    rejected=subprocess.run(['bash',gate,archive,hashlib.sha256(archive.read_bytes()).hexdigest(),dangling],env=env,capture_output=True)
    assert rejected.returncode!=0 and b'Output directory must not exist' in rejected.stderr
    assert not (root/'not-created').exists()
    pkgbuild=out/'PKGBUILD'
    assert hashlib.sha256(archive.read_bytes()).hexdigest() in pkgbuild.read_text()
    assert '@SOURCE_SHA256@' not in pkgbuild.read_text()
    assert (out/'.SRCINFO').read_text()=='pkgbase = sangui\n'
    assert (out/'LICENSE').read_bytes()==(repo/'LICENSE').read_bytes()
    subprocess.run(['bash','-n',pkgbuild],check=True)
    declarations=subprocess.check_output(['bash','-c','source "$1"; printf "%s\\n" "${depends[@]}"; printf "CHECK:%s\\n" "${checkdepends[@]}"; printf "LICENSE:%s\\n" "${license[@]}"; printf "OPTION:%s\\n" "${options[@]}"','fixture',pkgbuild],text=True).splitlines()
    assert {'fontconfig','freetype2','shared-mime-info','CHECK:python-pillow'} <= set(declarations), declarations
    assert any('OFL-1.1' in x for x in declarations if x.startswith('LICENSE:'))
    assert [x for x in declarations if x.startswith('OPTION:')]==['OPTION:!debug'], declarations
    # Arch Glycin needs its system loader registry when the actual .45 fixture
    # isolates XDG data. Only the exact setup lines may be added, never assertions.
    original=repo/'lockscreen/tests/preview.py'
    before=original.read_text()
    adapted=root/'lockscreen-preview.py'
    subprocess.run(['bash','-euc','source "$1"; _lock_preview_source "$2" "$3"','fixture',pkgbuild,original,adapted],env=env,check=True)
    after=adapted.read_text()
    marker="        (empty/'mime').symlink_to(mime,target_is_directory=True)\n"
    addition="""        glycin_loaders = pathlib.Path('/usr/share/glycin-loaders')
        if glycin_loaders.is_dir():
            (empty/'glycin-loaders').symlink_to(glycin_loaders, target_is_directory=True)
"""
    assert after == (before if "glycin-loaders" in before else before.replace(marker,marker+addition))
    assert original.read_text()==before
    assertion_nodes=lambda text:[ast.dump(x) for x in ast.walk(ast.parse(text)) if isinstance(x,ast.Assert)]
    assert assertion_nodes(before)==assertion_nodes(after)
    assert 'Pulse must render its bundled JPEG' in after and 'Pulse Angular must render its bundled JPEG' in after
    changed=root/'changed-fixture.py';changed.write_text('assert True\n')
    refused=subprocess.run(['bash','-euc','source "$1"; _lock_preview_source "$2" "$3"','fixture',pkgbuild,changed,root/'refused-preview.py'],env=env,capture_output=True)
    assert refused.returncode!=0 and not (root/'refused-preview.py').exists()

    # Caller-provided official/digest variables must never make this package
    # appear as an official user-local archive installation.
    env.update(SANGUI_BUILD_OFFICIAL_RELEASE='1',SANGUI_UPDATE_HELPER_SHA256='f'*64,SANGUI_BUILD_VERSION='v9.9.9')
    subprocess.run(['bash','-euc','source "$1"; export srcdir="$2"; cd "$2"; build','fixture',pkgbuild,src],env=env,check=True,capture_output=True)
    for name in ('sangui','sangui-lock','sangui-plugin-host'):
        assert subprocess.check_output([checkout/name],text=True)=='v0.0.32|0|'
    # Staging uses actual install(1); redirect only the absent Arch compiler notices.
    notices=root/'compiler-notices';notices.mkdir()
    for name in ('LICENSE','UNICODE-LICENSE.txt','THIRD-PARTY-NOTICES.md'):
        (notices/name).write_text('fixture notice')
    real_install=shutil.which('install')
    executable('install',f'''#!/usr/bin/env bash
set -eu
args=()
for value; do
  case "$value" in /usr/share/licenses/blood-lang/*) value="{notices}/${{value##*/}}";; esac
  args+=("$value")
done
exec "{real_install}" "${{args[@]}}"
''')
    stage=root/'stage'
    subprocess.run(['bash','-euc','source "$1"; export srcdir="$2" pkgdir="$3"; cd "$2"; package','fixture',pkgbuild,src,stage],env=env,check=True,capture_output=True)
    paths={str(p.relative_to(stage)) for p in stage.rglob('*') if p.is_file()}
    expected={'usr/bin/'+name for name in ('sangui','sangui-lock','sangui-plugin-host')}
    expected|={'usr/share/applications/'+name for name in ('sangui.settings.desktop','sangui.agent-hub.desktop')}
    expected|={'usr/share/icons/hicolor/scalable/apps/'+name for name in ('sangui.svg','sangui-settings.svg','sangui-agent-hub.svg')}
    expected|={'usr/share/sangui/wallpapers/'+name for name in ('pulse.jpg','pulse-angular.jpg')}
    expected|={'usr/share/licenses/sangui/'+name for name in ('LICENSE','THIRD_PARTY_NOTICES.md','Blood-LICENSE','Blood-UNICODE-LICENSE.txt','Blood-THIRD-PARTY-NOTICES.md','Geist-OFL.txt')}
    assert paths==expected,(paths-expected,expected-paths)
    assert (stage/'usr/share/licenses/sangui/Geist-OFL.txt').read_bytes()==font_license.read_bytes()
    assert all((stage/name).stat().st_mode & 0o777==0o755 for name in expected if name.startswith('usr/bin/'))
    assert not list(src.glob('.sangui-package-clang.*'))
    malformed=subprocess.run(['bash','-euc','source "$1"; pkgver="01.0.1"; export srcdir="$2"; cd "$2"; build','fixture',pkgbuild,src],env=env,capture_output=True)
    assert malformed.returncode!=0 and b'Expected a numeric release version' in malformed.stderr
print('PASS: source checksum, three compiled companions, exact package manifest, nonofficial origin, no helper or PAM policy, malformed version refused')
subprocess.run(['python3', repo/'tests/aur_compiler_archive.py'], check=True)
