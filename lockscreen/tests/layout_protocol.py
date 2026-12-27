"""Private mock compositor; actual XKB keymaps and fixture-only password auth."""
import os,pathlib,socket,subprocess,sys,tempfile
from PIL import Image,ImageChops
from mock_protocol import Session,fixture,words


def expected(exe,root,state):
 path=root/f'{state}.png'
 env=dict(os.environ,XDG_CONFIG_HOME=str(root));env.pop('WAYLAND_SOCKET',None);env.pop('WAYLAND_DISPLAY',None)
 subprocess.run([exe,'--preview','640','480','1',state,path],env=env,check=True)
 return Image.open(path).convert('RGB').crop((404,204,442,244))


def matches(frame,preview):
 pixels=Image.frombytes('RGB',(640,480),frame[2],'raw','BGRX').crop((404,204,442,244))
 return ImageChops.difference(pixels,preview).getbbox() is None


def scenario(exe,root,layouts,preference,initial,steps):
 cfg=root/'sangui/config.ini';cfg.write_text(f'[lockscreen]\nbackground=solid\nmotion=false\nclock=false\ndate=false\nkeyboard_layout={preference}\n')
 labels={k:expected(exe,root,v) for k,v in {'en':'idle','ru':'idle-ru','l2':'idle-l2'}.items()}
 a,b=socket.socketpair();env=dict(os.environ,WAYLAND_SOCKET=str(b.fileno()),XDG_CONFIG_HOME=str(root),XDG_RUNTIME_DIR=str(root));env.pop('WAYLAND_DISPLAY',None)
 proc=subprocess.Popen([exe,'--lock'],env=env,pass_fds=(b.fileno(),),stdout=subprocess.PIPE,stderr=subprocess.PIPE);b.close();s=Session(a,layouts,initial)
 try:
  s.until(lambda:s.lock is not None);s.until(lambda:len(s.frames)>=1)
  s.focus(s.frames[0][0]);s.send(s.lock,0);s.locked=True
  group=initial
  for action,label in steps:
   count=len(s.frames)
   if action=='toggle':
    s.send(s.kbd,4,words(1,4,0,0,group));s.key([57]);s.send(s.kbd,4,words(2,0,0,0,group)) # Ctrl+Space, no compositor group change
   elif isinstance(action,int):
    group=action;s.send(s.kbd,4,words(3,0,0,0,group))
   s.until(lambda:len(s.frames)>count and matches(s.frames[-1],labels[label]))
   assert s.unlocks==0
  # Four physical keys must reach the fixture as the original "test", not fabricated text.
  before=s.syncs;s.key([20,18,31,20,28]);s.until(lambda:s.unlocks==1 and s.syncs>before)
  out,err=proc.communicate(timeout=5);assert proc.returncode==0,(out,err)
  print('layout protocol:',layouts,preference,initial,steps,'verified effective label + fixture auth')
 finally:
  if proc.poll() is None:proc.kill();proc.wait()
  s.close();a.close()

if __name__=='__main__':
 with tempfile.TemporaryDirectory() as d:
  root=pathlib.Path(d);(root/'sangui').mkdir();exe=fixture(root,pathlib.Path(sys.argv[1]).resolve())
  scenario(exe,root,'us,ru','english',1,[(None,'en')])
  scenario(exe,root,'us,ru','last',1,[(None,'ru'),('toggle','en')])
  scenario(exe,root,'us,ru','english',1,[(None,'en'),(0,'en'),(1,'ru'),('toggle','en')])
  scenario(exe,root,'ru,de','english',1,[(None,'l2')])
