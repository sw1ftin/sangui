#!/usr/bin/env python3
from mock_wayland import Server,words
from pathlib import Path
import os,socket,subprocess,sys,tempfile,time,struct

class Settings(Server):
    def __init__(self,conn,scale,hz):
        super().__init__(conn);self.scale=scale;self.hz=hz;self.stamps=[];self.positions=[];self.callbacks=0
    def request(self,oid,op,p):
        kind=self.objects[oid];vals=struct.unpack('='+'I'*(len(p)//4),p)
        if kind=='wl_surface' and op==3:
            self.callbacks+=1;self.objects[vals[0]]='frame';time.sleep(1/self.hz);self.send(vals[0],0,words(0));self.delete(vals[0]);return
        if kind=='wl_surface' and op==6:
            if self.pending_buffer:
                super().request(oid,op,p);ident,w,h,stride,pixels,scale=self.frames[-1];assert (w,h)==(900*scale,680*scale)
                self.stamps.append(time.monotonic())
                row=pixels[(101*scale)*stride:(101*scale)*stride+w*4];positions=[x for x in range(260*scale,820*scale) if row[x*4+2]>200 and 95<row[x*4+1]<190 and row[x*4]>130];assert positions
                self.positions.append(min(positions)//scale);self.send(ident,0);return
            if not self.frames:
                assert self.layer_props[0]==(900,680);self.send(self.surface,0,words(self.output));self.serial+=1;self.send(self.layer,0,words(self.serial,900,680));return
        super().request(oid,op,p)

binary=Path(sys.argv[1]).resolve()
for hz,scale,scheme in ((60,1,0),(120,2,0),(180,1,0),(120,1,2),(120,2,3)):
    with tempfile.TemporaryDirectory() as d:
        a,b=socket.socketpair();env=dict(os.environ,XDG_CONFIG_HOME=d,WAYLAND_SOCKET=str(a.fileno()));env.pop('WAYLAND_DISPLAY',None)
        proc=subprocess.Popen([binary,'nav-protocol',str(scheme)],env=env,pass_fds=(a.fileno(),),stderr=subprocess.PIPE);a.close();server=Settings(b,scale,hz)
        try:
            while proc.poll() is None:
                try:server.pump(time.monotonic()+2)
                except (ConnectionError,TimeoutError):break
                except AssertionError as e:
                    if str(e)=='client disconnected unexpectedly':break
                    raise
            assert proc.wait(timeout=3)==0,proc.stderr.read()
            assert len(server.positions)>=2 and abs(server.positions[0]-268)<=1 and abs(server.positions[-1]-454)<=1,server.positions
            if scheme<2:assert server.callbacks and any(280<x<442 for x in server.positions),server.positions
            else:assert all(abs(x-454)<=1 for x in server.positions[1:]),server.positions
            if scheme==3:assert not server.callbacks
            print(f'PASS: Settings nav {hz}Hz synthetic compositor, {scale}×, scheme {scheme}: {len(server.frames)} frames, {server.callbacks} callbacks, actual moving highlight and constant click target')
        finally:
            if proc.poll() is None:proc.kill();proc.wait()
            server.close();b.close()
