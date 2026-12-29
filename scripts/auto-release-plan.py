#!/usr/bin/env python3
"""Read-only automatic patch decision from a trusted checkout and remote snapshots."""
import argparse
import hashlib
import json
import pathlib
import re
import subprocess

TAG=re.compile(r'v(0|[1-9][0-9]{0,8})\.(0|[1-9][0-9]{0,8})\.(0|[1-9][0-9]{0,8})')
SHA=re.compile(r'[0-9a-f]{40}')
CHANGE=re.compile(r'^(feat|fix|perf)(\([^()\r\n]+\))?!?:\s+')
WORKFLOW='.github/workflows/auto-release.yml'


def git(repo, *args):
    return subprocess.check_output(['git','-C',str(repo),*args],stderr=subprocess.DEVNULL).decode('utf-8','surrogateescape').strip()


def ancestor(repo, before, after):
    return subprocess.run(['git','-C',str(repo),'merge-base','--is-ancestor',before,after],
                          stdout=subprocess.DEVNULL,stderr=subprocess.DEVNULL).returncode==0


def versions(names):
    return {name:tuple(map(int,match.groups())) for name in names if (match:=TAG.fullmatch(name))}


def records(content, fields):
    result={}
    for line in content.decode('utf-8').splitlines():
        row=line.split('\t')
        if len(row)!=fields or row[0] in result:
            raise ValueError('Malformed or duplicate remote snapshot entry')
        result[row[0]]=row[1:]
    return result


def product_path(path):
    parts=pathlib.PurePosixPath(path).parts
    test_dirs={'test','tests','__tests__','fixture','fixtures','mock','mocks'}
    # Blood keeps *_tests.blood beside runtime files; several source packages
    # also contain explicit *_fixture helpers. Test-only fixes must not allocate.
    stem=pathlib.PurePosixPath(path).stem.lower()
    test_stem=r'^(tests?|fixtures?|mocks?)([_.-]|$)|[_.-](tests?|fixtures?|mocks?)$'
    if (path.lower().endswith(('.md','.rst')) or
        any(part.lower() in test_dirs for part in parts[:-1]) or re.search(test_stem,stem)):
        return False
    return path in {'install.sh','package.blood','workspace.blood','scripts/local-release-install.py',
                    'packaging/arch/PKGBUILD.in','lockscreen/install-pam-arch.sh','lockscreen/package.blood','config-policy/package.blood',
                    'clipboard/package.blood','plugin-sdk/runtime/package.blood'} or path.startswith(
                    ('src/','native/','assets/','lockscreen/src/','lockscreen/native/',
                     'clipboard/src/','clipboard/native/','config-policy/src/','config-policy/native/',
                     'lockscreen/packaging/arch/',
                     'plugin-sdk/src/','plugin-sdk/runtime/src/','plugin-sdk/runtime/native/'))


def changed_paths(repo, before, after):
    raw=subprocess.check_output(['git','-C',str(repo),'diff','--name-only','--no-renames','-z',before,after])
    return {path.decode('utf-8','surrogateescape') for path in raw.split(b'\0') if path}


def meaningful(repo, before, head):
    final={path for path in changed_paths(repo,before,head) if product_path(path)}
    if not final:
        return False
    for commit in git(repo,'rev-list',before+'..'+head).splitlines():
        if not CHANGE.match(git(repo,'show','-s','--format=%s',commit)):
            continue
        parent=git(repo,'rev-parse',commit+'^1')
        if changed_paths(repo,parent,commit)&final:
            return True
    return False


def decide(repo, head, main, tag_bytes, release_bytes):
    state=hashlib.sha256(tag_bytes+b'\n-- releases --\n'+release_bytes).hexdigest()
    def result(reason, tag='', base=''):
        return {'eligible':bool(tag),'tag':tag,'commit':head,'base_tag':base,'state':state,'reason':reason}
    if not SHA.fullmatch(head) or not SHA.fullmatch(main):
        raise ValueError('Invalid event or remote main SHA')
    if head!=main or git(repo,'rev-parse','HEAD')!=head or git(repo,'rev-parse','origin/main')!=head:
        return result('Superseded main snapshot')
    # The first-parent addition of this workflow is the activation boundary.
    # Do not publish historical changes just because automation was enabled.
    additions=git(repo,'log','--first-parent','--reverse','--diff-filter=A','--format=%H','--',WORKFLOW).splitlines()
    if not additions:
        return result('Automatic workflow activation not found')
    enabled=additions[-1]
    if not ancestor(repo,enabled,head):
        return result('Activation history is not trusted main ancestry')
    tags=records(tag_bytes,2)
    releases=records(release_bytes,3)
    if any(not SHA.fullmatch(row[0]) for row in tags.values()) or any(
        flag not in ('true','false') for row in releases.values() for flag in row):
        raise ValueError('Invalid remote snapshot fields')
    names=set(tags)|set(releases)
    known=versions(names)
    if any(re.match(r'^v[0-9]+\.',name) and name not in known for name in names):
        return result('Unsupported version-like manual reservation exists')
    if any(version[0]!=0 for version in known.values()):
        return result('Automatic prereleases stop at an explicitly chosen 1.x or later tag')
    for name in known:
        if name not in tags or name not in releases or releases[name]!=['false','true']:
            return result('Manual, draft, unpublished or inconsistent version reservation exists')
        try:
            local=git(repo,'rev-parse','--verify','refs/tags/'+name+'^{commit}')
        except subprocess.CalledProcessError:
            return result('Local and remote tag snapshots differ')
        if local!=tags[name][0] or not ancestor(repo,local,head):
            return result('Tag does not identify a trusted main ancestor')
    base=''
    before=enabled
    if known:
        base=max(known,key=known.get)
        base_commit=tags[base][0]
        if ancestor(repo,enabled,base_commit):
            before=base_commit
        elif not ancestor(repo,base_commit,enabled):
            return result('Release and workflow activation histories differ')
        major,minor,patch=known[base]
        if patch==999999999:
            return result('Patch range exhausted; choose a larger version manually')
        tag=f'v{major}.{minor}.{patch+1}'
    else:
        tag='v0.0.1'
    if tag in tags or tag in releases:
        return result('Version already occupied')
    if not meaningful(repo,before,head):
        return result('No unreleased product feat/fix/perf after release or activation boundary')
    return result('Unreleased product feat/fix/perf on current main',tag,base)


def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--repo',type=pathlib.Path,required=True)
    parser.add_argument('--head',required=True)
    parser.add_argument('--main',required=True)
    parser.add_argument('--tags',type=pathlib.Path,required=True)
    parser.add_argument('--releases',type=pathlib.Path,required=True)
    parser.add_argument('--output',type=pathlib.Path)
    args=parser.parse_args()
    result=decide(args.repo,args.head,args.main,args.tags.read_bytes(),args.releases.read_bytes())
    print(json.dumps(result,sort_keys=True))
    if args.output:
        with args.output.open('a') as out:
            for key in ('eligible','tag','commit','base_tag','state'):
                value=str(result[key]).lower() if key=='eligible' else result[key]
                out.write(f'{key}={value}\n')


if __name__=='__main__':
    main()
