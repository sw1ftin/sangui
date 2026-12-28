#!/usr/bin/env python3
"""Verify release metadata against disposable Git refs, without publishing."""
import os
import pathlib
import shutil
import subprocess
import tempfile

repo = pathlib.Path(__file__).resolve().parents[1]
helper = repo / 'scripts/release-identity.sh'
clean_env = {k: v for k, v in os.environ.items() if not k.startswith('GITHUB_') and k!='SANGUI_AUTORELEASE_TAG'}
with tempfile.TemporaryDirectory() as temp:
    root = pathlib.Path(temp)
    def git(*args):
        return subprocess.check_output(['git', *args], cwd=root, env=clean_env, text=True, stderr=subprocess.DEVNULL).strip()
    git('init', '-q')
    git('config', 'user.name', 'Fixture')
    git('config', 'user.email', 'fixture@example.invalid')
    (root/'source').write_text('release source')
    git('add', 'source'); git('commit', '-qm', 'release')
    commit = git('rev-parse', 'HEAD')
    git('tag', '-a', 'v0.0.1', '-m', 'release')
    tag_object = git('rev-parse', 'refs/tags/v0.0.1')
    git('update-ref', 'refs/remotes/origin/main', commit)
    def identity(tag='v0.0.1', **event):
        completed = subprocess.run(['bash', helper, root, tag], env=dict(clean_env, **event), capture_output=True, text=True)
        if completed.returncode:
            return completed.returncode, completed.stderr
        return dict(line.split('=', 1) for line in completed.stdout.splitlines())
    def check(actual, version, origin, official, tag='v0.0.1', sha=commit):
        assert actual == {'artifact_tag': tag, 'version': version, 'commit': sha, 'origin': origin, 'official': official}, actual
    event = {'GITHUB_ACTIONS': 'true', 'GITHUB_EVENT_NAME': 'push', 'GITHUB_REF': 'refs/tags/v0.0.1', 'GITHUB_REPOSITORY': 'sw1ftin/sangui', 'GITHUB_SHA': tag_object}
    check(identity(), 'v0.0.1', 'local-tag', '0')
    check(identity(**event), 'v0.0.1', 'official-release', '1')
    auto=dict(event,GITHUB_REF='refs/heads/main',GITHUB_SHA=commit,
              GITHUB_WORKFLOW_REF='sw1ftin/sangui/.github/workflows/auto-release.yml@refs/heads/main',
              SANGUI_AUTORELEASE_TAG='v0.0.1')
    check(identity(**auto),'v0.0.1','official-release','1')
    assert isinstance(identity(**dict(auto,GITHUB_WORKFLOW_REF='sw1ftin/sangui/.github/workflows/release.yml@refs/heads/main')),tuple)
    assert isinstance(identity(**dict(auto,GITHUB_EVENT_NAME='workflow_dispatch')),tuple)
    assert isinstance(identity(**dict(auto,SANGUI_AUTORELEASE_TAG='v0.0.2')),tuple)
    assert isinstance(identity(**dict(auto,GITHUB_SHA='0'*40)),tuple)
    check(identity('v0.0.2'), '', 'build-check', '0', tag='v0.0.2')
    check(identity(**dict(event, GITHUB_REF='refs/heads/main')), '', 'build-check', '0')
    check(identity(**dict(event, GITHUB_EVENT_NAME='workflow_dispatch')), '', 'build-check', '0')
    check(identity(**dict(event, GITHUB_REPOSITORY='fork/sangui')), '', 'build-check', '0')
    assert isinstance(identity(**dict(event, GITHUB_SHA='0'*40)), tuple)
    assert isinstance(identity('v0.0.2', **event), tuple)
    assert isinstance(identity(**dict(event, GITHUB_SHA='')), tuple)
    assert isinstance(identity('v01.0.1'), tuple)
    assert isinstance(identity('v1234567890.0.1'), tuple)
    (root/'source').write_text('modified source')
    check(identity(), '', 'build-check', '0')
    assert isinstance(identity(**event), tuple)
    git('restore', 'source')
    (root/'untracked.blood').write_text('untracked source')
    check(identity(), '', 'build-check', '0')
    assert isinstance(identity(**event), tuple)
    (root/'untracked.blood').unlink()
    git('update-ref', '-d', 'refs/remotes/origin/main')
    assert isinstance(identity(**event), tuple), 'official release needs trusted main ancestry'
    # Exercise the exact compiler wrapper used by build-release, not just
    # a duplicate of its -D quoting. A fixture pkg-config avoids distro headers.
    wrapper_text = (repo/'scripts/build-release.sh').read_text().split("<<'WRAPPER'\n",1)[1].split('\nWRAPPER\n',1)[0]
    wrapper = root/'clang-wrapper'; wrapper.write_text(wrapper_text+'\n'); wrapper.chmod(0o755)
    pkg = root/'pkg-config'; pkg.write_text('#!/bin/sh\nprintf "%s" "-I."\n'); pkg.chmod(0o755)
    compiler = shutil.which('clang') or shutil.which('cc')
    assert compiler, 'C compiler is required to verify release marker quoting'
    program = root/'marker.c'
    program.write_text('#include <stdio.h>\nint main(void){printf("%s|%d|%s",SANGUI_BUILD_VERSION,SANGUI_BUILD_OFFICIAL_RELEASE,SANGUI_UPDATE_HELPER_SHA256);return 0;}\n')
    binary = root/'marker'
    import hashlib
    digest=hashlib.sha256((repo/'scripts/local-release-install.py').read_bytes()).hexdigest()
    for version, official, helper_hash in (('v0.0.1','1',digest),('v0.0.1','0',''),('','0','')):
        env = dict(clean_env, PATH=str(root)+os.pathsep+clean_env['PATH'], SANGUI_CLANG=compiler,
                   SANGUI_BUILD_VERSION=version, SANGUI_BUILD_OFFICIAL_RELEASE=official, SANGUI_UPDATE_HELPER_SHA256=helper_hash)
        subprocess.run([wrapper,program,'-o',binary], cwd=root, env=env, check=True)
        assert subprocess.check_output([binary], text=True)==f'{version}|{official}|{helper_hash}'
print('PASS: exact clean tag, annotated event SHA, build-only/fork/dirty/untagged metadata, invalid SHA/tag and missing main ancestry, compiled marker quoting')
