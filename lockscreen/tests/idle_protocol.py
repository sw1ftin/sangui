"""Private mock compositor; actual lock UI, activity and fixture-only auth."""
import os
import pathlib
import socket
import subprocess
import sys
import tempfile
import time
from PIL import Image
from mock_protocol import Session, fixture, words

def scenario(exe, root, motion, output=None):
    (root/'sangui/config.ini').write_text(
        f'[lockscreen]\nbackground=solid\nidle_delay_ms=1000\nmotion={str(motion).lower()}\n')
    a,b=socket.socketpair()
    env=dict(os.environ,WAYLAND_SOCKET=str(b.fileno()),XDG_CONFIG_HOME=str(root),XDG_RUNTIME_DIR=str(root))
    env.pop('WAYLAND_DISPLAY',None)
    env.pop('DBUS_SESSION_BUS_ADDRESS',None)
    proc=subprocess.Popen([exe,'--lock'],env=env,pass_fds=(b.fileno(),),stderr=subprocess.PIPE)
    b.close()
    server=Session(a,activity=True)
    try:
        server.until(lambda:server.lock is not None and len(server.frames)>=1)
        primary=server.frames[-1][0]
        server.focus(primary)
        server.send(server.lock,0);server.locked=True
        server.hotplug()
        server.until(lambda:len({f[0] for f in server.frames})==2 and server.pointer and server.touch)
        secondary=next(f[0] for f in server.frames if f[0]!=primary)
        def last(surface):
            return next(f for f in reversed(server.frames) if f[0]==surface)
        def pixel(surface,xy):
            scale=server.scales[surface]
            frame=last(surface)
            x,y=xy
            idx=((y*scale)*(640*scale)+x*scale)*4
            return frame[2][idx:idx+3]
        def field(surface):
            return pixel(surface,(165,290))!=pixel(surface,(5,5))
        server.until(lambda:field(primary) and field(secondary))
        start=len(server.frames)
        server.until(lambda:not field(primary) and not field(secondary))
        if motion:
            # Capture full transition after the clock reaches the final frame.
            server.until(lambda:len(server.frames)>start+8)
        assert not server.unlocks
        if output is not None:
            images=[]
            for frame in server.frames[start-1:]:
                if frame[0]==primary:
                    images.append(Image.frombytes('RGB',(640,480),frame[2],'raw','BGRX'))
            images[0].save(output,save_all=True,append_images=images[1:],duration=45,loop=0)
        # Pointer movement and touch wake presentation only, on both outputs.
        server.send(server.pointer,0,words(30,primary,100*256,100*256))
        server.send(server.pointer,2,words(0,200*256,200*256))
        server.until(lambda:field(primary) and field(secondary))
        server.until(lambda:not field(primary) and not field(secondary))
        server.send(server.touch,0,words(31,0,primary,0,160*256,160*256))
        server.send(server.touch,1,words(32,0,0))
        server.until(lambda:field(primary) and field(secondary))
        server.until(lambda:not field(primary) and not field(secondary))
        # Rejected credentials must keep the field visible, even after timeout.
        server.key([17,28])
        server.until(lambda:field(primary) and field(secondary))
        deadline=time.monotonic()+1.3
        while time.monotonic()<deadline:
            try:server.pump(deadline)
            except TimeoutError:break
        assert field(primary) and field(secondary) and server.unlocks==0
        # Escape clears the error/empty field, allowing idle again.
        server.key([1])
        server.until(lambda:not field(primary) and not field(secondary))
        # The first character from hidden state must reach real keyboard handling.
        # A nonempty field stays visible beyond idle timeout.
        server.key([20])
        server.until(lambda:field(primary) and field(secondary))
        deadline=time.monotonic()+1.3
        while time.monotonic()<deadline:
            try:server.pump(deadline)
            except TimeoutError:break
        assert field(primary) and field(secondary) and server.unlocks==0
        # The remaining physical keys complete "test"; mock auth checks exact bytes.
        before=server.syncs
        server.key([18,31,20,28])
        server.until(lambda:server.unlocks==1 and server.syncs>before)
        assert proc.wait(timeout=5)==0
        print('idle protocol: pointer, touch, first printable wake; typed field stays visible; two scales; motion',motion)
    finally:
        if proc.poll() is None:proc.kill();proc.wait()
        server.close();a.close()

if __name__=='__main__':
    with tempfile.TemporaryDirectory() as d:
        root=pathlib.Path(d);(root/'sangui').mkdir()
        exe=fixture(root,pathlib.Path(sys.argv[1]).resolve())
        scenario(exe,root,False)
        scenario(exe,root,True,pathlib.Path(sys.argv[2]) if len(sys.argv)>2 else None)
