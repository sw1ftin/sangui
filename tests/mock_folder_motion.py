#!/usr/bin/env python3
"""Actual native folder card transform, before/open/after and paced compositor frames."""
from mock_wayland import Server,words
from pathlib import Path
import hashlib,os,socket,struct,subprocess,sys,tempfile,time

class Folder(Server):
    def __init__(self,conn,hz):
        super().__init__(conn);self.hz=hz;self.callback=None;self.callbacks=0;self.areas=[];self.hashes=[];self.last_tick=time.monotonic()
    def request(self,oid,op,p):
        kind=self.objects[oid];vals=struct.unpack('='+'I'*(len(p)//4),p)
        if kind=='zwlr_layer_shell_v1' and op==0:
            self.layer,surface,output,layer=vals[:4];assert surface==self.surface and output==self.output and layer==2;self.objects[self.layer]='layer';return
        if kind=='wl_surface' and op==3:
            assert self.callback is None;self.callback=vals[0];self.objects[vals[0]]='frame';self.callbacks+=1;return
        if kind=='wl_surface' and op==6:
            if not self.frames and not self.pending_buffer:
                assert self.layer_props[0]==(480,380);self.send(self.surface,0,words(self.output));self.serial+=1;self.send(self.layer,0,words(self.serial,480,380));return
            if self.pending_buffer:
                super().request(oid,op,p);ident,w,h,stride,pixels,scale=self.frames[-1];assert (w,h)==(480*scale,380*scale)
                area=pixels.count(b'\xff\x00\xff')
                self.areas.append(area);self.hashes.append(hashlib.sha256(pixels).digest());self.send(ident,0)
            if self.callback is not None:
                delay=self.last_tick+1/self.hz-time.monotonic()
                if delay>0:time.sleep(delay)
                self.last_tick=time.monotonic();cb=self.callback;self.callback=None;self.send(cb,0,words(0));self.delete(cb)
            return
        super().request(oid,op,p)

binary=Path(sys.argv[1]).resolve()
for hz,scheme in ((60,0),(120,0),(180,0),(180,2),(180,3)):
    with tempfile.TemporaryDirectory() as d:
        a,b=socket.socketpair();env=dict(os.environ,XDG_CONFIG_HOME=d,WAYLAND_SOCKET=str(a.fileno()));env.pop('WAYLAND_DISPLAY',None)
        proc=subprocess.Popen([binary,str(scheme)],env=env,pass_fds=(a.fileno(),),stdout=subprocess.PIPE,stderr=subprocess.PIPE);a.close();server=Folder(b,hz)
        try:
            try:
                while True:server.pump(time.monotonic()+3)
            except (ConnectionError,TimeoutError):pass
            except AssertionError as e:
                if str(e)!='client disconnected unexpectedly':raise
            out,err=proc.communicate(timeout=3);assert proc.returncode==0,(hz,scheme,out,err,server.areas)
            assert server.areas[0]==0 and server.areas[-1]==0 and server.hashes[0]==server.hashes[-1],server.areas
            peak=max(server.areas);assert peak==2400,server.areas
            if scheme<2:
                peak_at=server.areas.index(peak)
                assert len(set(server.areas[1:peak_at]))>=3 and len(set(server.areas[peak_at+1:-1]))>=3,(hz,server.areas)
                assert server.callbacks>=6,(hz,server.callbacks)
            else:assert server.callbacks==0 and server.areas==[0,2400,0],(scheme,server.callbacks,server.areas)
            print(f'PASS: folder {hz}Hz scheme={scheme}, {len(set(server.hashes))} actual pixel frames, {server.callbacks} callbacks, restored exact initial frame')
        finally:
            if proc.poll() is None:proc.kill();proc.wait()
            server.close();b.close()
