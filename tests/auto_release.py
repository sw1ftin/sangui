#!/usr/bin/env python3
"""Exercise the automatic patch planner and publication guard without remote writes."""
import hashlib
import io
import json
import os
import pathlib
import subprocess
import tarfile
import tempfile

project=pathlib.Path(__file__).resolve().parents[1]
planner=project/'scripts/auto-release-plan.py'
with tempfile.TemporaryDirectory() as work:
    root=pathlib.Path(work);repo=root/'repo';repo.mkdir()
    tags=root/'tags.tsv';releases=root/'releases.tsv'
    tags.write_text('');releases.write_text('')
    def git(*args):
        return subprocess.check_output(['git',*args],cwd=repo,text=True,stderr=subprocess.DEVNULL).strip()
    def commit(subject, path, text):
        target=repo/path;target.parent.mkdir(parents=True,exist_ok=True);target.write_text(text)
        git('add',path);git('commit','-qm',subject);return git('rev-parse','HEAD')
    def plan(head=None, main=None):
        head=head or git('rev-parse','HEAD');main=main or head
        git('update-ref','refs/remotes/origin/main',main)
        result=subprocess.run(['python3',planner,'--repo',repo,'--head',head,'--main',main,'--tags',tags,'--releases',releases],
                              capture_output=True,text=True,check=True)
        return json.loads(result.stdout)
    def expect(result, tag=None):
        assert result['eligible']==(tag is not None), result
        assert result['tag']==(tag or ''), result
        assert result['state']==hashlib.sha256(tags.read_bytes()+b'\n-- releases --\n'+releases.read_bytes()).hexdigest()
    def published(tag, sha):
        git('tag',tag,sha)
        with tags.open('a') as f:f.write(f'{tag}\t{sha}\n')
        with releases.open('a') as f:f.write(f'{tag}\tfalse\ttrue\n')
    git('init','-q');git('config','user.name','Fixture');git('config','user.email','fixture@example.invalid')
    commit('feat: historical unreleased feature','src/main.blood','historical')
    activation=commit('ci: enable automatic patch releases','.github/workflows/auto-release.yml','fixture')
    expect(plan()) # activation itself must never bootstrap historical code
    commit('docs: update README','README.md','docs')
    expect(plan())
    commit('fix(docs): correct example','docs/example.md','docs')
    expect(plan())
    # Blood tests live beside runtime sources, not only in tests/ directories.
    for path in ('src/settings/settings_tests.blood','lockscreen/src/model_tests.blood',
                 'config-policy/src/config_policy_tests.blood','plugin-sdk/runtime/src/policy_tests.blood',
                 'src/agent/agent_hub_fixture.blood','native/example_test.c','native/fixtures/sample.c'):
        commit('fix(tests): correct fixture',path,'fixture')
        expect(plan())
    feat=commit('feat(panel): add widget','src/main.blood','feature')
    expect(plan(),'v0.0.1')
    # A concurrent initial reservation blocks bootstrap, even before upload.
    git('tag','v0.0.1',feat)
    tags.write_text(f'v0.0.1\t{feat}\n')
    expect(plan())
    git('tag','-d','v0.0.1');tags.write_text('')
    docs=commit('docs: follow-up while build runs','README.md','new docs')
    expect(plan(head=feat,main=docs)) # superseded event
    expect(plan(),'v0.0.1') # latest head batches the still-unreleased feature
    published('v0.0.1',docs)
    expect(plan())
    commit('chore: tidy implementation','src/main.blood','chore')
    expect(plan())
    commit('refactor: tidy implementation','src/main.blood','refactor')
    expect(plan())
    commit('ci: verify build','.github/workflows/check.yml','fixture')
    expect(plan())
    commit('perf(docs): optimize example','docs/example.md','fast docs')
    expect(plan())
    commit('perf(tests): optimize fixture','lockscreen/src/model_tests.blood','fast fixture')
    expect(plan())
    commit('perf(lockscreen): pace animations','lockscreen/src/main.blood','fast runtime')
    expect(plan(),'v0.0.2')
    fix=commit('fix(tests): repair actual widget implementation','native/panel.c','fix')
    expect(plan(),'v0.0.2')
    published('v0.1.0',fix) # explicit larger release resets patch series
    expect(plan())
    next_fix=commit('fix: next patch','src/main.blood','next')
    expect(plan(),'v0.1.1')
    git('tag','v0.1.1',next_fix)
    with tags.open('a') as f:f.write(f'v0.1.1\t{next_fix}\n')
    expect(plan()) # occupied unpublished tag blocks next allocation
    with releases.open('a') as f:f.write('v0.1.1\ttrue\ttrue\n')
    expect(plan()) # upload left draft: pause
    releases.write_text(releases.read_text().replace('v0.1.1\ttrue','v0.1.1\tfalse'))
    expect(plan())
    later=commit('feat!: new release content','src/main.blood','later')
    expect(plan(),'v0.1.2')
    tags_before=tags.read_text()
    tags.write_text(tags_before+f'v00.2.0\t{later}\n')
    expect(plan()) # unsupported version-like reservation
    tags.write_text(tags_before)
    # A published version on an unmerged side branch is not trusted ancestry.
    branch=git('branch','--show-current')
    git('switch','-c','off-main-fixture')
    off_main=commit('fix: unmerged branch','src/side.blood','side')
    published('v0.2.0',off_main)
    git('switch',branch)
    expect(plan())
    git('tag','-d','v0.2.0')
    tags.write_text(tags_before)
    releases.write_text(releases.read_text().replace('v0.2.0\tfalse\ttrue\n',''))
    published('v1.0.0',later)
    expect(plan()) # no automatic 1.x even after manual major
    # A normal merge introducing automation must also exclude historical work.
    git('switch','--orphan','activation-fixture')
    git('rm','-rf','--ignore-unmatch','.')
    initial=commit('feat: historical feature','src/old.blood','old')
    git('switch','-c','workflow-fixture')
    commit('ci: add automatic workflow','.github/workflows/auto-release.yml','fixture')
    git('switch','activation-fixture')
    commit('feat: before enabling workflow','src/extra.blood','before')
    git('merge','--no-ff','workflow-fixture','-m','Merge automation')
    tags.write_text('');releases.write_text('')
    expect(plan())
    commit('docs: after enabling automation','README.md','docs')
    expect(plan())
    commit('fix: change after activation','src/old.blood','after')
    expect(plan(),'v0.0.1')
print('PASS: bootstrap only after activation (fast-forward or merge), product feat/fix/perf, docs/tests/CI/chore/refactor skip, superseded coalescing, manual minor, collision, draft and major stop')

# Exercise the exact shell publication guard with a fake gh executable. No
# network access, tag creation, release, or archive payload execution occurs.
with tempfile.TemporaryDirectory() as work:
    root=pathlib.Path(work);artifact=root/'release-artifacts';artifact.mkdir()
    temp=root/'runner';temp.mkdir();tools=root/'tools';tools.mkdir()
    calls=root/'calls.jsonl'
    version='v0.0.2';head='a'*40
    stem=f'sangui-{version}-linux-x86_64'
    archive=artifact/(stem+'.tar.gz')
    metadata=f'artifact_tag={version}\nversion={version}\ncommit={head}\norigin=official-release\nofficial=1\n'.encode()
    def write_archive(data):
        with tarfile.open(archive,'w:gz',format=tarfile.USTAR_FORMAT) as tar:
            member=tarfile.TarInfo(stem+'/RELEASE-METADATA.txt');member.size=len(data)
            tar.addfile(member,io.BytesIO(data))
        (artifact/'SHA256SUMS').write_text(f'{hashlib.sha256(archive.read_bytes()).hexdigest()}  {archive.name}\n')
    write_archive(metadata)
    (artifact/'RELEASE-NOTES.md').write_text('fixture notes')
    publish=(project/'.github/workflows/auto-release.yml').read_text().split('      - name: Publish newly allocated tag and prerelease\n',1)[1]
    command=publish.split('        run: |\n',1)[1]
    command='\n'.join(line[10:] for line in command.splitlines())+'\n'
    gh=tools/'gh'
    gh.write_text("""#!/usr/bin/env python3
import json,os,sys
args=sys.argv[1:]
with open(os.environ['MOCK_CALLS'],'a') as log:
    log.write(json.dumps(args)+'\\n')
if args[0]=='api':
    if args[1]=='--method':
        assert args[2]=='POST' and args[3]=='repos/sw1ftin/sangui/git/refs'
        assert args[4:]==['-f','ref=refs/tags/'+os.environ['VERSION'],'-f','sha='+os.environ['BUILT_COMMIT']]
        sys.exit(1 if os.environ.get('MOCK_COLLISION')=='1' else 0)
    if args[1].endswith('/git/ref/heads/main'):
        print(os.environ['MOCK_MAIN'])
    elif args[1]=='--paginate' and '/tags?' in args[2]:
        print(os.environ['MOCK_TAGS'],end='')
    elif args[1]=='--paginate' and '/releases?' in args[2]:
        print(os.environ['MOCK_RELEASES'],end='')
    elif args[1].endswith('/commits/'+os.environ['VERSION']):
        print(os.environ['BUILT_COMMIT'])
    else:
        sys.exit('unexpected API call')
elif args[:2]==['release','create']:
    assert args[2]==os.environ['VERSION'] and '--verify-tag' in args and '--prerelease' in args
    sys.exit(1 if os.environ.get('MOCK_UPLOAD_FAIL')=='1' else 0)
else:
    sys.exit('unexpected gh command')
""")
    gh.chmod(0o755)
    tags='v0.0.1\t'+'b'*40+'\n';releases='v0.0.1\tfalse\ttrue\n'
    state=hashlib.sha256((tags+'\n-- releases --\n'+releases).encode()).hexdigest()
    env={k:v for k,v in os.environ.items() if k not in ('GH_TOKEN','GITHUB_TOKEN')}
    env.update(PATH=str(tools)+os.pathsep+env['PATH'],GH_REPO='sw1ftin/sangui',GITHUB_SHA=head,BUILT_COMMIT=head,
               VERSION=version,PLANNED_STATE=state,RUNNER_TEMP=str(temp),MOCK_CALLS=str(calls),
               MOCK_MAIN=head,MOCK_TAGS=tags,MOCK_RELEASES=releases)
    def run(**changes):
        calls.unlink(missing_ok=True)
        result=subprocess.run(['bash','-c',command],cwd=root,env=dict(env,**changes),capture_output=True,text=True)
        executed=[json.loads(line) for line in calls.read_text().splitlines()] if calls.exists() else []
        post=[args for args in executed if args[:3]==['api','--method','POST']]
        release=[args for args in executed if args[:2]==['release','create']]
        assert not any('DELETE' in args or '--force' in args or '--clobber' in args for args in executed)
        return result,post,release
    result,post,release=run(MOCK_MAIN='c'*40)
    assert result.returncode==0 and not post and not release and 'Superseded main' in result.stdout
    result,post,release=run(MOCK_TAGS=tags+'v0.0.2\t'+'c'*40+'\n')
    assert result.returncode==0 and not post and not release and 'Remote tags/releases changed' in result.stdout
    result,post,release=run()
    assert result.returncode==0 and len(post)==len(release)==1,result.stderr
    result,post,release=run(MOCK_COLLISION='1')
    assert result.returncode!=0 and len(post)==1 and not release
    result,post,release=run(MOCK_UPLOAD_FAIL='1')
    assert result.returncode!=0 and len(post)==len(release)==1
    write_archive(metadata.replace(b'official=1',b'official=0'))
    result,post,release=run()
    assert result.returncode!=0 and not post and not release
print('PASS: actual publish guard refuses stale SHA/snapshot, metadata mismatch and collision; failed upload retains tag; no remote writes')
