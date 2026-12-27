"""Headless CLI preflight: must not fake a lock on missing prerequisites."""
import os,subprocess,sys,tempfile,pathlib
exe=pathlib.Path(sys.argv[1]).resolve()
with tempfile.TemporaryDirectory() as d:
 env=dict(os.environ,XDG_RUNTIME_DIR=d,WAYLAND_DISPLAY='does-not-exist')
 p=subprocess.run([exe,'--lock'],env=env,capture_output=True,timeout=4)
 assert p.returncode!=0
 q=subprocess.run([exe,'--check'],env=env,capture_output=True,timeout=4)
 assert q.returncode!=0 and b'secure lock unavailable' in q.stderr
 assert b'secure lock unavailable' in p.stderr,p.stderr
 print('secure preflight refuses absent PAM or unavailable Wayland')
