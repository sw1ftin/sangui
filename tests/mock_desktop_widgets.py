#!/usr/bin/env python3
"""Verify genuine bottom-layer transport, passive normal input and edit drop."""
from mock_wayland import Server,words,read_string
import os,socket,struct,subprocess,sys,tempfile,time
from pathlib import Path
class Desktop(Server):
    def __init__(self,conn,scale):
        super().__init__(conn);self.scale=scale;self.callbacks=0;self.frame_times=[];self.synced_after_move=False;self.globals.append((6,'wp_cursor_shape_manager_v1',1))
        self.regions={};self.input=[];self.inputs=[];self.margins=[];self.initial=False;self.sent_drag=False
    def request(self,oid,op,p):
        kind=self.objects[oid];vals=struct.unpack('='+'I'*(len(p)//4),p)
        if kind=='display' and op==0 and len(self.margins)>=2:self.synced_after_move=True
        if kind=='zwlr_layer_shell_v1' and op==0:
            self.layer,surface,output,layer=vals[:4];namespace,_=read_string(p,16)
            assert surface==self.surface and output==self.output and layer==1 and namespace=='sangui-desktop-widget'
            self.objects[self.layer]='layer';return
        if kind=='layer' and op==3:self.margins.append(vals)
        if kind=='wl_compositor' and op==1:self.regions[vals[0]]=[]
        if kind=='region' and op==1:self.regions[oid].append(vals);return
        if kind=='wl_surface' and op==5:self.input=list(self.regions.get(vals[0],[]));self.inputs.append(self.input);return
        if kind=='wl_surface' and op==6 and not self.initial:
            self.initial=True;assert self.layer_props[0]==(240,108) and self.layer_props[1]==(5,) and self.layer_props[2]==(0,) and self.layer_props[4]==(0,)
            assert self.margins==[(36,0,0,24)] and not self.input
            self.send(self.surface,0,words(self.output));self.serial+=1;self.send(self.layer,0,words(self.serial,240,108));return
        if kind=='wl_surface' and op==6 and self.pending_buffer:
            super().request(oid,op,p);ident,w,h,stride,pixels,scale=self.frames[-1]
            assert (w,h)==(240*self.scale,108*self.scale);self.frame_times.append(time.monotonic());self.send(ident,0)
            if self.input and not self.sent_drag:
                self.sent_drag=True;self.send(self.pointer,0,words(25,self.surface,16*256,20*256))
                self.send(self.pointer,3,words(26,0,0x110,1));self.send(self.pointer,2,words(0,118*256,92*256));self.send(self.pointer,3,words(27,0,0x110,0))
            return
        if kind=='wl_surface' and op==6:return
        if kind=='wl_surface' and op==3:
            self.callbacks+=1;self.objects[vals[0]]='frame';self.send(vals[0],0,words(0));self.delete(vals[0]);return
        if kind=='wp_cursor_shape_manager_v1' and op==1:
            self.objects[vals[0]]='cursor_shape_device';return
        if kind=='cursor_shape_device' and op==1:return
        if kind in ('wp_cursor_shape_manager_v1','cursor_shape_device') and op==0:self.delete(oid);return
        super().request(oid,op,p)
binary=Path(sys.argv[1]).resolve()
capture=Path(sys.argv[2]) if len(sys.argv)>2 else None
with tempfile.TemporaryDirectory() as d:
    env=dict(os.environ,XDG_CONFIG_HOME=d);env.pop('WAYLAND_DISPLAY',None);env.pop('WAYLAND_SOCKET',None);env.pop('DBUS_SESSION_BUS_ADDRESS',None)
    subprocess.run([binary,'--desktop-widget-history-lifecycle'],env=env,check=True)
print('PASS: desktop resource disable/re-enable starts a fresh history')
for scale in (1,2):
    with tempfile.TemporaryDirectory() as d:
        a,b=socket.socketpair();env=dict(os.environ,XDG_CONFIG_HOME=d,WAYLAND_SOCKET=str(a.fileno()));env.pop('WAYLAND_DISPLAY',None);env.pop('DBUS_SESSION_BUS_ADDRESS',None)
        proc=subprocess.Popen([binary,'--desktop-widget-protocol'],env=env,pass_fds=(a.fileno(),),stderr=subprocess.PIPE);a.close()
        server=Desktop(b,scale)
        try:
            until=time.monotonic()+8
            # Process final margin, wl_display.sync, and destruction; no timing assumptions.
            while time.monotonic()<until:
                try:server.pump(until)
                except (ConnectionError,TimeoutError):break
                except AssertionError as e:
                    if str(e)=='client disconnected unexpectedly':break
                    raise
            assert proc.wait(timeout=2)==0,proc.stderr.read()
            assert len(server.frames)>=2 and server.sent_drag
            assert any(not r for r in server.inputs) and any(r for r in server.inputs)
            assert server.margins==[(36,0,0,24),(108,0,0,132)],server.margins
            assert server.synced_after_move, "client must acknowledge final margin before exit"
            assert server.frame_times[1]-server.frame_times[0]>=.15,server.frame_times
            assert server.callbacks==0,server.callbacks
            if capture:
                capture.mkdir(parents=True,exist_ok=True)
                for name,frame in [('passive',server.frames[0]),('edit',server.frames[-1])]:
                    _,w,h,stride,pixels,_=frame;rgb=bytearray()
                    for y in range(h):
                        for x in range(w):
                            off=y*stride+x*4;bb,g,r=pixels[off:off+3];rgb.extend((r,g,bb))
                    (capture/f'{name}-{scale}x.ppm').write_bytes(f'P6\n{w} {h}\n255\n'.encode()+rgb)
        finally:
            if proc.poll() is None:proc.kill();proc.wait()
            server.close();b.close()
    print(f'PASS: {scale}x desktop widget bottom layer, no keyboard/exclusive zone, passive input, edit drop geometry, settled no frame callbacks')
