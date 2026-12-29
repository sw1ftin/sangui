#!/usr/bin/env python3
from mock_wayland import Server,words
from pathlib import Path
import os,socket,subprocess,sys,tempfile,time,struct

class Dropdown(Server):
    def __init__(self,conn,scale,hz):
        super().__init__(conn);self.scale=scale;self.hz=hz;self.stamps=[];self.samples=[];self.callbacks=0
    def request(self,oid,op,p):
        kind=self.objects[oid];vals=struct.unpack('='+'I'*(len(p)//4),p)
        if kind=='wl_surface' and op==3:
            self.callbacks+=1;self.objects[vals[0]]='frame';time.sleep(1/self.hz);self.send(vals[0],0,words(0));self.delete(vals[0]);return
        if kind=='wl_surface' and op==6:
            if self.pending_buffer:
                super().request(oid,op,p);ident,w,h,stride,pixels,scale=self.frames[-1];assert (w,h)==(324*scale,160*scale)
                self.stamps.append(time.monotonic());self.samples.append(pixels[60*scale*stride+60*scale*4]);self.send(ident,0);return
            if not self.frames:
                assert self.layer_props[0]==(324,160);self.send(self.surface,0,words(self.output));self.serial+=1;self.send(self.layer,0,words(self.serial,324,160));return
        super().request(oid,op,p)

binary=Path(sys.argv[1]).resolve()
for hz,scale,scheme in ((60,1,0),(120,2,0),(180,1,0),(120,1,2),(120,2,3)):
    with tempfile.TemporaryDirectory() as d:
        a,b=socket.socketpair();env=dict(os.environ,XDG_CONFIG_HOME=d,WAYLAND_SOCKET=str(a.fileno()));env.pop('WAYLAND_DISPLAY',None)
        proc=subprocess.Popen([binary,'dropdown-protocol',str(scheme)],env=env,pass_fds=(a.fileno(),),stderr=subprocess.PIPE);a.close();server=Dropdown(b,scale,hz)
        try:
            while proc.poll() is None:
                try:server.pump(time.monotonic()+2)
                except (ConnectionError,TimeoutError):break
                except AssertionError as e:
                    if str(e)=='client disconnected unexpectedly':break
                    raise
            assert proc.wait(timeout=3)==0,proc.stderr.read()
            assert len(server.samples)>=2 and server.samples[-1]<server.samples[0],server.samples
            if scheme==3:assert not server.callbacks and len(server.samples)==2
            else:
                assert server.callbacks>=2 and max(server.samples)>server.samples[0],server.samples
                peak=server.samples.index(max(server.samples));assert server.samples[:peak+1]==sorted(server.samples[:peak+1]);assert server.samples[peak:]==sorted(server.samples[peak:],reverse=True)
            assert max(b-a for a,b in zip(server.stamps,server.stamps[1:]))>=.15
            print(f'PASS: Dropdown {hz}Hz synthetic compositor, {scale}×, scheme {scheme}: {len(server.frames)} frames, {server.callbacks} callbacks, actual pixels monotone, no idle redraw')
        finally:
            if proc.poll() is None:proc.kill();proc.wait()
            server.close();b.close()

for hz,scale,scheme in ((60,1,0),(120,2,0),(180,1,0),(120,1,2),(120,2,3)):
    with tempfile.TemporaryDirectory() as d:
        a,b=socket.socketpair();env=dict(os.environ,XDG_CONFIG_HOME=d,WAYLAND_SOCKET=str(a.fileno()));env.pop('WAYLAND_DISPLAY',None)
        proc=subprocess.Popen([binary,'dropdown-scroll-protocol',str(scheme)],env=env,pass_fds=(a.fileno(),),stderr=subprocess.PIPE);a.close();server=Dropdown(b,scale,hz)
        try:
            while proc.poll() is None:
                try:server.pump(time.monotonic()+2)
                except (ConnectionError,TimeoutError):break
                except AssertionError as e:
                    if str(e)=='client disconnected unexpectedly':break
                    raise
            assert proc.wait(timeout=3)==0,proc.stderr.read()
            print(f'PASS: Dropdown scroll {hz}Hz, {scale}×, scheme {scheme}: continuous pixels, direct finger input, no idle redraw')
        finally:
            if proc.poll() is None:proc.kill();proc.wait()
            server.close();b.close()
