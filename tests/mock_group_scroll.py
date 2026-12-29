#!/usr/bin/env python3
"""Private Wayland v5 pointer events with compositor-paced callback commits."""
from mock_wayland import Server, words, read_string, string
from pathlib import Path
import os, socket, struct, subprocess, sys, tempfile, time

class Group(Server):
    def __init__(self,conn,hz,kind=0):
        super().__init__(conn);self.globals=[(i,n,5 if n=='wl_seat' else v) for i,n,v in self.globals];self.globals.append((6,'wp_cursor_shape_manager_v1',1))
        self.size=(680,332) if kind==6 else (332,132);self.kind=kind;self.sign=-1 if kind==4 else 1;self.hz=hz;self.callback=None;self.callbacks=0;self.offsets=[];self.stage=0;self.last_tick=time.monotonic()
    def scroll(self,source,axis,value,source_last=False):
        if not source_last:self.send(self.pointer,6,words(source))
        self.send(self.pointer,4,words(0,axis,int(value*256)&0xffffffff))
        if source_last:self.send(self.pointer,6,words(source))
        self.send(self.pointer,5)
    def request(self,oid,op,p):
        kind=self.objects[oid];vals=struct.unpack('='+'I'*(len(p)//4),p)
        if kind=='registry' and op==0:
            iface,after=read_string(p,4);version,new=struct.unpack_from('=II',p,after)
            if iface=='wl_seat':
                assert version==5;super().request(oid,op,p);self.send(new,1,string('Private fixture seat'));return
        if kind=='wp_cursor_shape_manager_v1':
            if op==1:self.objects[vals[0]]='cursor_device'
            elif op==0:self.delete(oid)
            else:raise AssertionError((kind,op))
            return
        if kind=='cursor_device':
            if op==0:self.delete(oid)
            elif op!=1:raise AssertionError((kind,op))
            return
        if kind=='zwlr_layer_shell_v1' and op==0:
            self.layer,surface,_,layer=vals[:4];assert surface==self.surface and layer==2;self.objects[self.layer]='layer';return
        if kind=='display' and op==0 and self.stage in (1,2):
            super().request(oid,op,p)
            if self.stage==1:
                assert self.offsets[-1]==30 and self.callback is None
                self.stage=2;self.scroll(1,1 if self.kind==0 else 0,self.sign*1.25)
            else:
                assert self.offsets[-1]==31 and self.callback is None
                self.stage=3;self.scroll(0,0,self.sign*.125)
            return
        if kind=='wl_surface' and op==3:
            assert self.callback is None;self.callback=vals[0];self.objects[vals[0]]='frame';self.callbacks+=1;return
        if kind=='wl_surface' and op==6:
            if not self.frames and not self.pending_buffer:
                assert self.layer_props[0]==self.size;self.serial+=1;self.send(self.layer,0,words(self.serial,*self.size));return
            if self.pending_buffer:
                super().request(oid,op,p);ident,w,h,stride,pixels,scale=self.frames[-1];assert (w,h)==self.size and scale==1
                row=pixels[25*stride:26*stride];offset=next(x-10 for x in range(10,260) if row[x*4:x*4+3]==b'\xff\x00\xff');self.offsets.append(offset);self.send(ident,0)
                if self.stage==0:
                    assert offset==0;self.stage=1;self.send(self.pointer,0,words(25,self.surface,120*256,(120 if self.kind==6 else 40)*256));self.scroll(0,0,self.sign*10,True)
                elif self.stage==3 and offset==32:self.stage=4
            if self.callback is not None:
                delay=self.last_tick+1/self.hz-time.monotonic()
                if delay>0:time.sleep(delay)
                self.last_tick=time.monotonic();cb=self.callback;self.callback=None;self.send(cb,0,words(0));self.delete(cb)
            return
        super().request(oid,op,p)

binary=Path(sys.argv[1]).resolve()
cases=[(0,hz,0) for hz in (60,120,180)]
if len(sys.argv)>2 and sys.argv[2]=='launchers':
    cases += [(kind,hz,0) for kind in (1,2,3,4,5) for hz in (60,120,180)]
    cases += [(kind,180,scheme) for kind in (1,2,3,4,5) for scheme in (2,3)]
if len(sys.argv)>2 and sys.argv[2]=='designer':
    cases=[(6,hz,0) for hz in (60,120,180)]+[(6,180,s) for s in (2,3)]
for kind,hz,scheme in cases:
    with tempfile.TemporaryDirectory() as d:
        a,b=socket.socketpair();env=dict(os.environ,XDG_CONFIG_HOME=d,WAYLAND_SOCKET=str(a.fileno()));env.pop('WAYLAND_DISPLAY',None)
        args=[binary,'group-scroll-protocol'] if kind==0 else [binary,'launcher-scroll-protocol',str(kind),str(scheme)]
        proc=subprocess.Popen(args,env=env,pass_fds=(a.fileno(),),stdout=subprocess.PIPE,stderr=subprocess.PIPE);a.close();server=Group(b,hz,kind)
        try:
            try:
                while True:server.pump(time.monotonic()+3)
            except (ConnectionError,TimeoutError):pass
            except AssertionError as e:
                if str(e)!='client disconnected unexpectedly':raise
            out,err=proc.communicate(timeout=3);assert proc.returncode==0,(kind,scheme,out,err,server.offsets,server.callbacks)
            assert server.stage==4 and server.offsets[0]==0 and server.offsets[-3:]==[30,31,32],(kind,scheme,server.offsets)
            assert len(set(server.offsets))>=4
            if scheme>=2:assert server.callbacks==0,(kind,scheme,server.callbacks)
            else:assert server.callbacks>=2,(kind,server.offsets,server.callbacks)
            label=['Task preview','Start all apps','Start Home','Quick Run center','Quick Run bottom','Quick Run top','Panel Designer'][kind]
            print(f'PASS: {label} {hz}Hz scheme={scheme}, {len(set(server.offsets))} unique pixel frames, {server.callbacks} callbacks, direct finger and tiny wheel settle')
        finally:
            if proc.poll() is None:proc.kill();proc.wait()
            server.close();b.close()
