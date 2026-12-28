#!/usr/bin/env python3
"""Exercise the release staging contract without building or installing binaries."""
import hashlib
import os
import pathlib
import stat
import shutil
import runpy
import subprocess
import tarfile
import tempfile

repo = pathlib.Path(__file__).resolve().parents[1]
with tempfile.TemporaryDirectory() as temp:
    root = pathlib.Path(temp)
    bins = root / 'bin'; bins.mkdir()
    toolchain = root / 'blood'; toolchain.mkdir()
    for binary in ('sangui', 'sangui-lock'):
        target = bins / binary
        target.write_bytes(b'fixture executable')
        target.chmod(0o755)
    helper_source=repo/'scripts/local-release-install.py'
    staged_helper=bins/'sangui-update-apply'
    shutil.copyfile(helper_source,staged_helper);staged_helper.chmod(0o755)
    for name in ('LICENSE', 'THIRD-PARTY-NOTICES.md', 'UNICODE-LICENSE.txt'):
        (toolchain / name).write_text('fixture notice')
    out = root / 'out'
    command = ['bash', repo / 'scripts/package-release.sh']
    # Artifact staging fixtures must not impersonate an official tagged CI job.
    env = dict(os.environ, GITHUB_ACTIONS='true', GITHUB_EVENT_NAME='workflow_dispatch')
    env.pop('SANGUI_AUTORELEASE_TAG',None)
    metadata = subprocess.check_output(['bash', repo / 'scripts/release-identity.sh', repo, 'v0.0.1'], env=env)
    marker = bins / 'RELEASE-METADATA.txt'; marker.write_bytes(metadata)
    def package(tag):
        return subprocess.run([*command, tag, bins, toolchain, out], env=env, capture_output=True)
    for invalid in ('v01.0.1', 'v1234567890.0.1', '0.0.1', 'v0.0', 'v0.0.1/extra', 'v0.0.1;echo surprise'):
        assert package(invalid).returncode != 0, invalid
        assert not out.exists()
    marker.write_bytes(metadata.replace(b'official=0', b'official=1'))
    assert package('v0.0.1').returncode != 0 and not out.exists(), 'forged metadata must fail'
    marker.write_bytes(metadata)
    staged_helper.write_bytes(b'changed helper')
    assert package('v0.0.1').returncode != 0 and not out.exists(), 'changed staged helper must fail'
    shutil.copyfile(helper_source,staged_helper)
    result = package('v0.0.1')
    assert result.returncode == 0, result.stderr.decode()
    stem = 'sangui-v0.0.1-linux-x86_64'
    archive = out / (stem + '.tar.gz')
    assert archive.is_file()
    assert (out / 'SHA256SUMS').read_text() == f'{hashlib.sha256(archive.read_bytes()).hexdigest()}  {archive.name}\n'
    required = {
        'usr/bin/sangui', 'usr/bin/sangui-lock', 'usr/lib/sangui/sangui-update-apply',
        'usr/share/applications/sangui.settings.desktop', 'usr/share/applications/sangui.agent-hub.desktop',
        'usr/share/icons/hicolor/scalable/apps/sangui.svg',
        'usr/share/icons/hicolor/scalable/apps/sangui-settings.svg', 'usr/share/icons/hicolor/scalable/apps/sangui-agent-hub.svg',
        'usr/share/sangui/wallpapers/pulse.jpg', 'usr/share/sangui/wallpapers/pulse-angular.jpg',
        'usr/share/licenses/sangui/LICENSE', 'usr/share/licenses/sangui/THIRD_PARTY_NOTICES.md',
        'usr/share/licenses/sangui/blood/LICENSE', 'usr/share/licenses/sangui/blood/THIRD-PARTY-NOTICES.md',
        'usr/share/licenses/sangui/blood/UNICODE-LICENSE.txt',
        'README.md', 'RELEASE-NOTES.md', 'RELEASE-METADATA.txt',
    }
    with tarfile.open(archive, 'r:gz') as tar:
        paths = {m.name.removeprefix(stem + '/'): m for m in tar.getmembers() if m.isfile()}
        assert set(paths) == required, paths.keys()
        for name, member in paths.items():
            mode = 0o755 if name.startswith('usr/bin/') or name == 'usr/lib/sangui/sangui-update-apply' else 0o644
            assert stat.S_IMODE(member.mode) == mode, name
        assert all(m.name == stem or m.name.startswith(stem + '/') for m in tar.getmembers())
        assert all(m.isdir() or m.isfile() for m in tar.getmembers())
        assert b'alpha' in tar.extractfile(paths['RELEASE-NOTES.md']).read().lower()
        assert tar.extractfile(paths['RELEASE-METADATA.txt']).read() == metadata
        assert tar.extractfile(paths['usr/lib/sangui/sangui-update-apply']).read() == helper_source.read_bytes()
        assert b'version=\n' in metadata and b'origin=build-check\n' in metadata and b'official=0\n' in metadata
        assert tar.extractfile(paths['usr/share/icons/hicolor/scalable/apps/sangui.svg']).read() == (repo / 'assets/sangui.svg').read_bytes()
    assert package('v0.0.1').returncode != 0, 'must not overwrite existing archive'
    # Have the actual helper parser consume the actual packaging script's
    # output from a disposable, clean official-tag checkout. No payload runs
    # or gets installed; this catches tar-format and manifest drift.
    checkout=root/'official-checkout';checkout.mkdir()
    for name in ('scripts/package-release.sh','scripts/release-identity.sh',
                 'scripts/local-release-install.py','LICENSE','THIRD_PARTY_NOTICES.md',
                 'README.md','docs/releases/v0.0.1.md'):
        target=checkout/name;target.parent.mkdir(parents=True,exist_ok=True)
        shutil.copy2(repo/name,target)
    shutil.copytree(repo/'assets',checkout/'assets')
    clean_env={k:v for k,v in os.environ.items() if not k.startswith('GITHUB_') and k!='SANGUI_AUTORELEASE_TAG'}
    def git(*args):
        return subprocess.check_output(['git',*args],cwd=checkout,env=clean_env,
                                       stderr=subprocess.DEVNULL,text=True).strip()
    git('init','-q');git('config','user.name','Fixture');git('config','user.email','fixture@example.invalid')
    git('add','.');git('commit','-qm','fixture');commit=git('rev-parse','HEAD')
    git('tag','v0.0.1');git('update-ref','refs/remotes/origin/main',commit)
    official_env=dict(clean_env,GITHUB_ACTIONS='true',GITHUB_EVENT_NAME='push',GITHUB_REF='refs/tags/v0.0.1',
                      GITHUB_REPOSITORY='sw1ftin/sangui',GITHUB_SHA=commit)
    marker.write_bytes(subprocess.check_output(['bash',checkout/'scripts/release-identity.sh',checkout,'v0.0.1'],env=official_env))
    official_out=root/'official-out'
    subprocess.run(['bash',checkout/'scripts/package-release.sh','v0.0.1',bins,toolchain,official_out],
                   env=official_env,check=True,capture_output=True)
    official_archive=official_out/archive.name
    official_sha=hashlib.sha256(official_archive.read_bytes()).hexdigest()
    load_archive=runpy.run_path(str(helper_source))['load_archive']
    files=load_archive(official_archive,official_sha,'v0.0.1',commit)
    assert files['usr/bin/sangui']==b'fixture executable'
    assert files['usr/lib/sangui/sangui-update-apply']==helper_source.read_bytes()
    try:
        load_archive(archive,hashlib.sha256(archive.read_bytes()).hexdigest(),'v0.0.1',commit)
    except ValueError as error:
        assert 'metadata mismatch' in str(error), error
    else:
        raise AssertionError('helper must reject build-only archive')
    (bins / 'sangui-lock').unlink()
    missing = package('v0.0.2')
    assert missing.returncode != 0 and b'Missing executable' in missing.stderr, 'missing companion must fail packaging'
print('PASS: tag validation, file layout, executable permissions, notices, checksum, non-overwrite and missing companion')
