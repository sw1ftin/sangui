#!/usr/bin/env python3
from mock_wayland import Server,words
from pathlib import Path
import os,socket,subprocess,sys,tempfile,time,struct

class Pulse(Server):
    def __init__(self,conn,scale):
        super().__init__(conn);self.scale=scale;self.configures=[];self.callbacks=0;self.size_dirty=False;self.sequence=[]
    def request(self,oid,op,p):
        kind=self.objects[oid];vals=struct.unpack('='+'I'*(len(p)//4),p)
        if kind=='layer' and op==0:self.size_dirty=True
        if kind=='wl_surface' and op==3:
            self.callbacks+=1;self.objects[vals[0]]='frame';self.send(vals[0],0,words(0));self.delete(vals[0]);return
        if kind=='wl_surface' and op==6:
            if self.pending_buffer:
                super().request(oid,op,p);ident,w,h,stride,pixels,scale=self.frames[-1];assert (w,h)==(324*scale,self.configures[-1]*scale)
                self.sequence.append(('paint',h//scale));self.send(ident,0);return
            if self.size_dirty:
                w,h=self.layer_props[0];assert w==324
                if self.configures:assert self.sequence[-1]==('paint',self.configures[-1]),self.sequence
                else:self.send(self.surface,0,words(self.output))
                self.configures.append(h);self.sequence.append(('configure',h));self.size_dirty=False;self.serial+=1;self.send(self.layer,0,words(self.serial,w,h));return
        super().request(oid,op,p)

binary=Path(sys.argv[1]).resolve()
for scale in (1,2):
    with tempfile.TemporaryDirectory() as d:
        a,b=socket.socketpair();env=dict(os.environ,XDG_CONFIG_HOME=d,WAYLAND_SOCKET=str(a.fileno()));env.pop('WAYLAND_DISPLAY',None)
        proc=subprocess.Popen([binary,'pulse-protocol'],env=env,pass_fds=(a.fileno(),),stderr=subprocess.PIPE);a.close();server=Pulse(b,scale)
        try:
            server.until_frames(3)
            while proc.poll() is None:
                try:server.pump(time.monotonic()+2)
                except (ConnectionError,TimeoutError):break
                except AssertionError as e:
                    if str(e)=='client disconnected unexpectedly':break
                    raise
            assert proc.wait(timeout=3)==0,proc.stderr.read()
            assert server.sequence==[(event,h) for h in (160,240,320) for event in ('configure','paint')],server.sequence
            assert server.callbacks==2,server.callbacks
        finally:
            if proc.poll() is None:proc.kill();proc.wait()
            server.close();b.close()
print('PASS: private Wayland control popup buffers painted at every accepted configure before next resize; frame callbacks settled at 1×/2×')
