#!/usr/bin/env python3
from mock_start_motion import Start
from pathlib import Path
import os,socket,subprocess,sys,tempfile,time

binary=Path(sys.argv[1]).resolve()
for scale,hz in ((1,60),(1,120),(1,180),(2,60),(2,120),(2,180)):
    with tempfile.TemporaryDirectory() as d:
        a,b=socket.socketpair();env=dict(os.environ,XDG_CONFIG_HOME=d,WAYLAND_SOCKET=str(a.fileno()));env.pop('WAYLAND_DISPLAY',None)
        proc=subprocess.Popen([binary,'protocol-folder'],env=env,pass_fds=(a.fileno(),),stdout=subprocess.PIPE,stderr=subprocess.PIPE);a.close();server=Start(b,scale,hz)
        try:
            while proc.poll() is None:
                try:server.pump(time.monotonic()+2)
                except (ConnectionError,TimeoutError):break
                except AssertionError as e:
                    if str(e)=='client disconnected unexpectedly':break
                    raise
            assert proc.wait(timeout=3)==0,proc.stderr.read()
            print(f"PASS: folder {scale}× {hz}Hz, {len(server.frames)} frames, {server.callbacks} callbacks; {proc.stdout.read().decode().strip()}")
        finally:
            if proc.poll() is None:proc.kill();proc.wait()
            server.close();b.close()
print('PASS: folder reversals preserve native painted scale')
