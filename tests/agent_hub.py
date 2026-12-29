#!/usr/bin/env python3
import os, pathlib, subprocess, sys, tempfile

binary = pathlib.Path(sys.argv[1]).resolve()
mock = pathlib.Path(__file__).with_name('mock_acp_agent.py').resolve()
with tempfile.TemporaryDirectory(prefix='ACP path with spaces ') as work:
    env = dict(os.environ, XDG_STATE_HOME=work, XDG_CONFIG_HOME=work)
    for mode in ('normal','approve','cancel','unsupported','malformed','oversize','eof','version','large','error'):
        result=subprocess.run([binary,'--agent-hub-fixture',sys.executable,mock,work,mode],env=env,timeout=12)
        assert result.returncode==0,(mode,result.returncode)
    path=pathlib.Path(work)/'sangui'/'agent-bookmark.json'
    assert not path.exists()
    for flag in ('--preview-agent-hub','--preview-agent-permission'):
        output=pathlib.Path(work)/(flag+'.png')
        subprocess.run([binary,flag,output],env=env,check=True,timeout=12)
        assert output.read_bytes()[:8]==b'\x89PNG\r\n\x1a\n'
    for view in range(7):
        for w,h,scale in [(432,720,1),(432,900,2),(360,700,1)]:
            output=pathlib.Path(work)/f'drawer-{view}-{w}-{h}-{scale}.png'
            subprocess.run([binary,'--preview-agent-drawer',str(view),str(w),str(h),str(scale),output],env=env,check=True,timeout=12)
            with output.open('rb') as f:
                assert f.read(8)==b'\x89PNG\r\n\x1a\n'
                f.read(8); assert int.from_bytes(f.read(4),'big')==w*scale and int.from_bytes(f.read(4),'big')==h*scale
    for view in range(7,11):
        for w,h,scale in ([(360,620,1),(432,650,2)] if view==7 else [(360,700,1),(432,900,2)]):
            images=[]
            for offset in (0,17,9999):
                output=pathlib.Path(work)/f'scroll-{view}-{w}-{h}-{scale}-{offset}.png'
                subprocess.run([binary,'--preview-agent-scroll',str(view),str(w),str(h),str(scale),str(offset),output],env=env,check=True,timeout=12)
                data=output.read_bytes();assert data[:8]==b'\x89PNG\r\n\x1a\n';assert int.from_bytes(data[16:20],'big')==w*scale and int.from_bytes(data[20:24],'big')==h*scale
                images.append(data)
            assert len(set(images))==3,(view,w,h)
print('Agent Hub: 10 ACP fixtures, native drawer and continuous-scroll PNG previews passed')
