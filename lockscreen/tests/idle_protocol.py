"""Private mock compositor; actual lock UI, activity and fixture-only auth."""
import os
import hashlib
import ctypes
import struct
import zlib
import pathlib
import socket
import subprocess
import sys
import tempfile
import time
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
            # Require the actual final native-rendered footer at each scale;
            # a noisy host can miss intermediate frames, not the terminal UI.
            refs={surface:preview_footer(exe,root,(640,480),True,server.scales[surface]) for surface in (primary,secondary)}
            def terminal(surface):
                scale=server.scales[surface]
                return crop_hash(last(surface)[2],0,640*scale*4,280*scale,440*scale,80*scale,20*scale)==refs[surface]
            server.until(lambda:terminal(primary) and terminal(secondary))
        assert not server.unlocks
        if output is not None:
            from PIL import Image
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


def crop_hash(data, offset, stride, x, y, w, h):
    digest=hashlib.sha256()
    for row in range(y,y+h):
        pixels=data[offset+row*stride+x*4:offset+row*stride+(x+w)*4]
        for k in range(3):digest.update(pixels[k::4])
    return digest.digest()


def preview_footer(exe,root,size,hidden,scale=1):
    path=root/'reference.png';env=dict(os.environ,XDG_CONFIG_HOME=str(root),XDG_RUNTIME_DIR=str(root))
    env.pop('WAYLAND_SOCKET',None);env.pop('WAYLAND_DISPLAY',None)
    w,h=size;subprocess.run([exe,'--preview',str(w),str(h),str(scale),'idle-hidden' if hidden else 'idle',path],env=env,check=True)
    cairo=ctypes.CDLL('libcairo.so.2');load=cairo.cairo_image_surface_create_from_png;load.argtypes=[ctypes.c_char_p];load.restype=ctypes.c_void_p
    surface=load(os.fsencode(path));status=cairo.cairo_surface_status;status.argtypes=[ctypes.c_void_p];assert status(surface)==0
    get_stride=cairo.cairo_image_surface_get_stride;get_stride.argtypes=[ctypes.c_void_p]
    get_data=cairo.cairo_image_surface_get_data;get_data.argtypes=[ctypes.c_void_p];get_data.restype=ctypes.c_void_p
    flush=cairo.cairo_surface_flush;flush.argtypes=[ctypes.c_void_p];flush(surface)
    stride=get_stride(surface);data=ctypes.string_at(get_data(surface),stride*h*scale)
    destroy=cairo.cairo_surface_destroy;destroy.argtypes=[ctypes.c_void_p];destroy(surface)
    return crop_hash(data,0,stride,(w//2-40)*scale,(h-40)*scale,80*scale,20*scale)


class PacedSession(Session):
    """Pace callback events after real buffer commits; count unique content."""
    def __init__(self, conn, hz, size):
        super().__init__(conn, activity=True)
        self.period=1/hz;self.epoch=time.monotonic();self.size=size
        self.callbacks={};self.releases={};self.awaiting={}
        self.commits=[];self.buffer_ids=set();self.field=False;self.corner=None;self.latest=None;self.footer=None;self.event_log=[]
    def request(self, oid, op, payload):
        kind=self.objects[oid]
        if kind=='lock' and op==1:
            ident,surface,output=struct.unpack('=III',payload);assert self.surfaces[surface] is None
            self.surfaces[surface]=output;self.objects[ident]='role';self.roles[ident]=(surface,output);self.serial+=1
            self.send(ident,0,words(self.serial,*self.size));return
        if kind=='surface' and op==3:
            ident,=struct.unpack('=I',payload);assert oid not in self.awaiting
            self.objects[ident]='callback';self.awaiting[oid]=ident;self.requested_frames+=1;return
        if kind=='surface' and op==6:
            ident=self.pending.pop(oid);assert ident not in self.releases,'compositor-owned buffer reused'
            m,offset,w,h,stride=self.buffers[ident];assert (w,h)==self.size and self.scales[oid]==1
            self.latest=(m,offset,w,h,stride)
            # Hash actual rendered UI pixels, not callback counts or entire 8MB
            # screen copies in the test server. Also check static wallpaper.
            center=(w//2);digest=hashlib.sha256()
            for row in range(max(0,h//2-180),min(h,h//2+160),2):
                x=max(0,center-265);end=min(w,center+265);digest.update(m[offset+row*stride+x*4:offset+row*stride+end*4])
            def pixel(x,y):return m[offset+y*stride+x*4:offset+y*stride+x*4+3]
            current=pixel(5,5)
            if self.corner is None:self.corner=current
            assert current==self.corner,'static opaque background changed during motion'
            ch=min(72,w//4,h//5)+8;dh=24;gap=min(32,max(8,h//12));fh=min(48,max(22,h//5));base=ch+dh+gap+fh+32
            field_y=max(0,(h-base)//2)+ch+dh+gap
            sample=pixel((w-min(320,w-2*min(64,max(12,w//20))))//2+5,field_y+fh//2)
            # Filtering the intentionally uniform wallpaper can round edge and
            # center by 1. Detect the actual contrasting form, not that rounding.
            self.field=max(abs(a-b) for a,b in zip(sample,current))>8
            self.footer=crop_hash(m,offset,stride,w//2-40,h-40,80,20)
            hash_value=digest.digest();now=time.monotonic();self.event_log.append((round(now-self.epoch,3),self.field,self.footer.hex()[:8],hash_value.hex()[:8]));self.frames.append((oid,ident,hash_value));self.commits.append((now,hash_value));self.buffer_ids.add(ident)
            tick=self.epoch+(int((now-self.epoch)/self.period)+1)*self.period
            if oid in self.awaiting:self.callbacks[self.awaiting.pop(oid)]=tick
            self.releases[ident]=tick+self.period*.5;return
        super().request(oid,op,payload)
    def full_rgb_hash(self):
        m,offset,w,h,stride=self.latest;digest=hashlib.sha256()
        for row in range(h):
            pixels=m[offset+row*stride:offset+row*stride+w*4]
            for k in range(3):digest.update(pixels[k::4])
        return digest.digest()
    def receive(self, deadline):
        while True:
            now=time.monotonic()
            for ident,due in list(self.callbacks.items()):
                if due<=now:
                    del self.callbacks[ident]
                    self.send(ident,0,words(int(now*1000)&0xffffffff));self.delete(ident)
            for ident,due in list(self.releases.items()):
                if due<=now:del self.releases[ident];self.send(ident,0)
            if now>=deadline:raise TimeoutError()
            try:return super().receive(min([deadline,*self.callbacks.values(),*self.releases.values()]))
            except TimeoutError:
                if time.monotonic()>=deadline:raise


class MinuteRollover(Exception):
    """The real rendered clock changed; repeat the entire cadence case."""


def require_minute(start, now=None):
    if int((time.time() if now is None else now)//60) != start:
        raise MinuteRollover()


def stable_cadence(run):
    # The full RGB comparison must never ignore changed pixels. A minute
    # rollover changes real clock glyphs, so require a complete stable run.
    for attempt in range(3):
        try:return run()
        except MinuteRollover:
            if attempt==2:raise AssertionError('no stable minute for lock cadence')
            print('lockscreen clock minute changed; repeating cadence case')


def minute_guard_regression():
    # Deterministic rollover just before the former baseline capture.
    attempts=[]
    def run():
        attempts.append(1)
        require_minute(10, 660 if len(attempts)==1 else 659)
        return 'full RGB comparisons ran'
    assert stable_cadence(run)=='full RGB comparisons ran' and len(attempts)==2
    try:stable_cadence(lambda:require_minute(10,660))
    except AssertionError:pass
    else:raise AssertionError('repeated rollovers must fail, not skip comparison')


def cadence(exe,root,hz,size=(640,480),wallpaper=False):
    return stable_cadence(lambda:cadence_once(exe,root,hz,size,wallpaper))


def cadence_once(exe,root,hz,size,wallpaper):
    conf='[lockscreen]\nbackground=solid\nidle_delay_ms=1000\nmotion=true\n'
    if wallpaper:
        photo=root/'cadence.png'
        def chunk(name,data):return struct.pack('>I',len(data))+name+data+struct.pack('>I',zlib.crc32(name+data))
        photo.write_bytes(b'\x89PNG\r\n\x1a\n'+chunk(b'IHDR',struct.pack('>IIBBBBB',800,480,8,2,0,0,0))+chunk(b'IDAT',zlib.compress((b'\0'+b'\xff'*2400)*480))+chunk(b'IEND',b''))
        conf=f'[wallpaper]\nselected={photo}\nauto_palette=false\n[lockscreen]\nbackground=wallpaper\nblur=5\ndim=58\nidle_delay_ms=1000\nmotion=true\n'
    (root/'sangui/config.ini').write_text(conf)
    footer={hidden:preview_footer(exe,root,size,hidden) for hidden in (False,True)}
    a,b=socket.socketpair();env=dict(os.environ,WAYLAND_SOCKET=str(b.fileno()),XDG_CONFIG_HOME=str(root),XDG_RUNTIME_DIR=str(root))
    env.pop('WAYLAND_DISPLAY',None);env.pop('DBUS_SESSION_BUS_ADDRESS',None)
    stable_minute=int(time.time()//60) # before any rendered frame can observe the wall clock
    proc=subprocess.Popen([exe,'--lock'],env=env,pass_fds=(b.fileno(),),stderr=subprocess.PIPE);b.close()
    server=PacedSession(a,hz,size)
    try:
        server.until(lambda:server.lock is not None and server.frames)
        primary=server.frames[-1][0];server.focus(primary);server.send(server.lock,0);server.locked=True
        def field():return server.field
        server.until(lambda:field() and server.pointer)
        if wallpaper:assert all(100<=channel<=110 for channel in server.corner), ("real dimmed wallpaper required",server.corner)
        def drain(seconds):
            deadline=time.monotonic()+seconds
            while time.monotonic()<deadline:
                try:server.pump(deadline)
                except TimeoutError:break
        def settle(wanted):
            deadline=time.monotonic()+.85
            while time.monotonic()<deadline:
                drain(.05);require_minute(stable_minute)
                if field()==wanted and server.footer==footer[not wanted] and not server.callbacks and not server.awaiting and not server.releases and time.monotonic()-server.commits[-1][0]>=.05:return
            raise AssertionError(('animation did not settle',wanted,field(),server.footer.hex()[:8],footer[not wanted].hex()[:8],server.event_log[-8:]))
        def stable_idle(message):
            require_minute(stable_minute);before=len(server.commits);drain(.12);require_minute(stable_minute)
            assert len(server.commits)==before,(message,server.event_log[-8:],footer[True].hex()[:8])
        def stable_hash():
            require_minute(stable_minute);value=server.full_rgb_hash();require_minute(stable_minute);return value
        drain(.12);visible=stable_hash()
        first=len(server.commits);callbacks=server.requested_frames
        server.until(lambda:not field());settle(False)
        down=len({digest for _,digest in server.commits[first:]})
        assert server.requested_frames>callbacks,('idle requires compositor frames',hz,server.requested_frames-callbacks)
        stable_idle('hidden screen must not redraw in idle');before=len(server.commits)
        callbacks=server.requested_frames;server.send(server.pointer,0,words(30,primary,100*256,100*256));server.send(server.pointer,2,words(0,200*256,200*256));server.until(field);settle(True)
        up=len({digest for _,digest in server.commits[before:]})
        assert server.requested_frames>callbacks,('wake requires compositor frames',hz,server.requested_frames-callbacks)
        stable_idle('visible screen must not redraw in idle')
        assert stable_hash()==visible,'reused buffer must restore every previous foreground pixel'
        assert down>1 and up>1 and not server.unlocks
        # Reverse the next hide while it is actually in progress.
        callbacks=server.requested_frames;server.until(lambda:server.requested_frames>callbacks)
        server.send(server.pointer,2,words(0,210*256,210*256));settle(True)
        stable_idle('reversed screen must not redraw in idle')
        assert stable_hash()==visible,'reverse must not leave stale foreground pixels'
        assert len(server.buffer_ids)<=2, 'per-output buffer slots are bounded'
        print(f'lockscreen motion {size[0]}x{size[1]} {hz}Hz wallpaper={wallpaper}: {down} unique hide, {up} unique reveal; idle stable; {len(server.buffer_ids)} buffers')
        return down,up
    finally:
        if proc.poll() is None:proc.kill();proc.wait()
        server.close();a.close()

def avatar_motion(exe,root,reduced=False):
    return stable_cadence(lambda:avatar_motion_once(exe,root,reduced))

def avatar_motion_once(exe,root,reduced):
    from PIL import Image
    atlas=root/'avatar-atlas.png';image=Image.new('RGB',(576,384))
    for i in range(24):image.paste((255,0,0) if i%2==0 else (0,255,0),((i%6)*96,(i//6)*96,(i%6+1)*96,(i//6+1)*96))
    image.save(atlas)
    (root/'sangui/config.ini').write_text(f'[lockscreen]\nbackground=solid\nidle_delay_ms=1000\nmotion=true\n[profile]\nlock_greeting=true\navatar_path={atlas}\navatar_animated=true\n[animations]\nscheme={"reduced" if reduced else "expressive"}\n')
    a,b=socket.socketpair();env=dict(os.environ,WAYLAND_SOCKET=str(b.fileno()),XDG_CONFIG_HOME=str(root),XDG_RUNTIME_DIR=str(root));env.pop('WAYLAND_DISPLAY',None);env.pop('DBUS_SESSION_BUS_ADDRESS',None)
    stable_minute=int(time.time()//60)
    proc=subprocess.Popen([exe,'--lock'],env=env,pass_fds=(b.fileno(),),stderr=subprocess.PIPE);b.close();server=Session(a,activity=True)
    try:
        server.until(lambda:server.lock is not None and server.frames)
        primary=server.frames[-1][0];server.focus(primary);server.send(server.lock,0);server.locked=True
        def color(frame):
            data=frame[2];sample=b''.join(data[y*640*4+270*4:y*640*4+370*4] for y in range(150,350))
            return 1 if sample.count(b'\x00\x00\xff')>300 else 2 if sample.count(b'\x00\xff\x00')>300 else 0
        def drain(seconds):
            deadline=time.monotonic()+seconds
            while time.monotonic()<deadline:
                try:server.pump(deadline)
                except TimeoutError:break
        server.until(lambda:color(server.frames[-1])!=0)
        if reduced:
            drain(.35);assert {color(f) for f in server.frames if color(f)}=={1}
        else:
            server.until(lambda:{1,2}.issubset({color(f) for f in server.frames}));assert len(server.frames)<40
        server.until(lambda:color(server.frames[-1])==0);drain(.35);require_minute(stable_minute);before=len(server.frames);drain(.25);require_minute(stable_minute)
        assert len(server.frames)==before,'hidden animated avatar must not schedule redraws'
        assert not server.unlocks
        print('avatar motion: actual frame colors, reduced poster, no hidden redraw' if reduced else 'avatar motion: real animated atlas and no hidden redraw')
    finally:
        if proc.poll() is None:proc.kill();proc.wait()
        server.close();a.close()

if __name__=='__main__':
    minute_guard_regression()
    with tempfile.TemporaryDirectory() as d:
        root=pathlib.Path(d);(root/'sangui').mkdir()
        exe=fixture(root,pathlib.Path(sys.argv[1]).resolve())
        scenario(exe,root,False)
        scenario(exe,root,True,pathlib.Path(sys.argv[2]) if len(sys.argv)>2 else None)
        counts={hz:cadence(exe,root,hz) for hz in (60,120,144,180)}
        full= cadence(exe,root,180,(1920,1080),True)
        avatar_motion(exe,root)
        avatar_motion(exe,root,True)
        # Wall-clock performance is host-dependent. The optional proof gate is
        # for an unloaded benchmark host, not shared CI workers.
        if os.environ.get('SANGUI_LOCK_PERF_GATE')=='1':
            assert all(high>low for high,low in zip(counts[180],counts[60])),counts
            assert min(full)>=24,full # >=100 unique updates/sec across the 240ms motion.
