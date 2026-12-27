#!/usr/bin/env python3
import os, pathlib, subprocess, sys, tempfile

binary = pathlib.Path(sys.argv[1]).resolve()
mock = pathlib.Path(__file__).with_name('mock_acp_agent.py').resolve()
with tempfile.TemporaryDirectory() as work:
    env = dict(os.environ, XDG_STATE_HOME=work)
    for mode in ('normal','approve','cancel','unsupported','malformed','oversize','eof','version'):
        result=subprocess.run([binary,'--agent-hub-fixture',sys.executable,mock,work,mode],env=env,timeout=12)
        assert result.returncode==0,(mode,result.returncode)
    path=pathlib.Path(work)/'sangui'/'agent-bookmark.json'
    assert not path.exists()
    for flag in ('--preview-agent-hub','--preview-agent-permission'):
        output=pathlib.Path(work)/(flag+'.png')
        subprocess.run([binary,flag,output],env=env,check=True,timeout=12)
        assert output.read_bytes()[:8]==b'\x89PNG\r\n\x1a\n'
print('Agent Hub: 8 ACP fixtures, 2 native PNG previews passed')
