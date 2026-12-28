#!/usr/bin/env python3
"""Exercise the release staging contract without building or installing binaries."""
import hashlib
import os
import pathlib
import stat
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
    for name in ('LICENSE', 'THIRD-PARTY-NOTICES.md', 'UNICODE-LICENSE.txt'):
        (toolchain / name).write_text('fixture notice')
    out = root / 'out'
    command = ['bash', repo / 'scripts/package-release.sh']
    # Artifact staging fixtures must not impersonate an official tagged CI job.
    env = dict(os.environ, GITHUB_ACTIONS='true', GITHUB_EVENT_NAME='workflow_dispatch')
    metadata = subprocess.check_output(['bash', repo / 'scripts/release-identity.sh', repo, 'v0.0.1'], env=env)
    marker = bins / 'RELEASE-METADATA.txt'; marker.write_bytes(metadata)
    def package(tag):
        return subprocess.run([*command, tag, bins, toolchain, out], env=env, capture_output=True)
    for invalid in ('v01.0.1', '0.0.1', 'v0.0', 'v0.0.1/extra', 'v0.0.1;echo surprise'):
        assert package(invalid).returncode != 0, invalid
        assert not out.exists()
    marker.write_bytes(metadata.replace(b'official=0', b'official=1'))
    assert package('v0.0.1').returncode != 0 and not out.exists(), 'forged metadata must fail'
    marker.write_bytes(metadata)
    result = package('v0.0.1')
    assert result.returncode == 0, result.stderr.decode()
    stem = 'sangui-v0.0.1-linux-x86_64'
    archive = out / (stem + '.tar.gz')
    assert archive.is_file()
    assert (out / 'SHA256SUMS').read_text() == f'{hashlib.sha256(archive.read_bytes()).hexdigest()}  {archive.name}\n'
    required = {
        'usr/bin/sangui', 'usr/bin/sangui-lock',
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
            mode = 0o755 if name.startswith('usr/bin/') else 0o644
            assert stat.S_IMODE(member.mode) == mode, name
        assert all(m.name == stem or m.name.startswith(stem + '/') for m in tar.getmembers())
        assert all(m.isdir() or m.isfile() for m in tar.getmembers())
        assert b'alpha' in tar.extractfile(paths['RELEASE-NOTES.md']).read().lower()
        assert tar.extractfile(paths['RELEASE-METADATA.txt']).read() == metadata
        assert b'version=\n' in metadata and b'origin=build-check\n' in metadata and b'official=0\n' in metadata
        assert tar.extractfile(paths['usr/share/icons/hicolor/scalable/apps/sangui.svg']).read() == (repo / 'assets/sangui.svg').read_bytes()
    assert package('v0.0.1').returncode != 0, 'must not overwrite existing archive'
    (bins / 'sangui-lock').unlink()
    missing = package('v0.0.2')
    assert missing.returncode != 0 and b'Missing executable' in missing.stderr, 'missing companion must fail packaging'
print('PASS: tag validation, file layout, executable permissions, notices, checksum, non-overwrite and missing companion')
