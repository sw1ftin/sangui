"""Private mock compositor; actual lock UI, activity and fixture-only auth."""
import os
import hashlib
import struct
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


class PacedSession(Session):
    """Pace callback events after real buffer commits; count unique content."""
    def __init__(self, conn, hz):
        super().__init__(conn, activity=True)
        self.period=1/hz
        self.callbacks={}
        self.awaiting={}
        self.commits=[]
    def request(self, oid, op, payload):
        if self.objects[oid]=='surface' and op==3:
            ident,=struct.unpack('=I',payload)
            assert oid not in self.awaiting
            self.objects[ident]='callback';self.awaiting[oid]=ident
            self.requested_frames+=1;return
        frame=self.objects[oid]=='surface' and op==6
        super().request(oid,op,payload)
        if frame:
            self.commits.append((time.monotonic(),hashlib.md5(self.frames[-1][2]).digest()))
            if oid in self.awaiting:
                self.callbacks[self.awaiting.pop(oid)]=time.monotonic()+self.period
    def receive(self, deadline):
        while True:
            now=time.monotonic()
            for ident,due in list(self.callbacks.items()):
                if due<=now:
                    del self.callbacks[ident]
                    self.send(ident,0,words(int(now*1000)&0xffffffff));self.delete(ident)
            if now>=deadline:raise TimeoutError()
            try:return super().receive(min([deadline,*self.callbacks.values()]))
            except TimeoutError:
                if time.monotonic()>=deadline:raise


def cadence(exe,root,hz):
    (root/'sangui/config.ini').write_text('[lockscreen]\nbackground=solid\nidle_delay_ms=1000\nmotion=true\n')
    a,b=socket.socketpair();env=dict(os.environ,WAYLAND_SOCKET=str(b.fileno()),XDG_CONFIG_HOME=str(root),XDG_RUNTIME_DIR=str(root))
    env.pop('WAYLAND_DISPLAY',None);env.pop('DBUS_SESSION_BUS_ADDRESS',None)
    proc=subprocess.Popen([exe,'--lock'],env=env,pass_fds=(b.fileno(),),stderr=subprocess.PIPE);b.close()
    server=PacedSession(a,hz)
    try:
        server.until(lambda:server.lock is not None and server.frames)
        primary=server.frames[-1][0];server.focus(primary);server.send(server.lock,0);server.locked=True
        def field():
            pix=server.frames[-1][2]
            return pix[(290*640+165)*4:(290*640+165)*4+3]!=pix[(5*640+5)*4:(5*640+5)*4+3]
        server.until(lambda:field() and server.pointer)
        def drain(seconds):
            deadline=time.monotonic()+seconds
            while time.monotonic()<deadline:
                try:server.pump(deadline)
                except TimeoutError:break
        first=len(server.commits);callbacks=server.requested_frames
        server.until(lambda:not field());drain(.35)
        down=len({digest for _,digest in server.commits[first:]})
        assert server.requested_frames>callbacks+3,('idle requires compositor frames',hz,server.requested_frames-callbacks)
        before=len(server.commits);drain(.12);assert len(server.commits)==before,'hidden screen must not redraw in idle'
        callbacks=server.requested_frames;server.send(server.pointer,0,words(30,primary,100*256,100*256));server.send(server.pointer,2,words(0,200*256,200*256));server.until(field);drain(.35)
        up=len({digest for _,digest in server.commits[before:]})
        assert server.requested_frames>callbacks+3,('wake requires compositor frames',hz,server.requested_frames-callbacks)
        before=len(server.commits);drain(.12);assert len(server.commits)==before,'visible screen must not redraw in idle'
        assert down>4 and up>4 and not server.unlocks
        print(f'lockscreen motion {hz}Hz: {down} unique hide, {up} unique reveal; idle stable')
    finally:
        if proc.poll() is None:proc.kill();proc.wait()
        server.close();a.close()

if __name__=='__main__':
    with tempfile.TemporaryDirectory() as d:
        root=pathlib.Path(d);(root/'sangui').mkdir()
        exe=fixture(root,pathlib.Path(sys.argv[1]).resolve())
        scenario(exe,root,False)
        scenario(exe,root,True,pathlib.Path(sys.argv[2]) if len(sys.argv)>2 else None)
        for hz in (60,120,144,180):cadence(exe,root,hz)
