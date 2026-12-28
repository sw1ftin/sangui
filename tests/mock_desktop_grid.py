#!/usr/bin/env python3
"""Actual native output overlay: pointer follows before release, saved snap, toggle/remove."""
from mock_wayland import Server,words,read_string
import configparser,os,socket,struct,subprocess,sys,tempfile,time
from pathlib import Path
class Grid(Server):
    def __init__(self,conn,scale,scheme):
        super().__init__(conn)
        self.scale=scale;self.scheme=scheme;self.initial=False;self.stage=0;self.callbacks=0
        self.globals.append((6,'wp_cursor_shape_manager_v1',1))
    def alpha(self,frame,x,y):
        _,w,h,stride,pixels,scale=frame
        return pixels[(y*scale)*stride+(x*scale)*4+3]
    def click(self,x,y):
        self.send(self.pointer,2,words(0,x*256,y*256))
        self.send(self.pointer,3,words(26,0,0x110,1))
        self.send(self.pointer,3,words(27,0,0x110,0))
    def request(self,oid,op,p):
        kind=self.objects[oid];vals=struct.unpack('='+'I'*(len(p)//4),p)
        if kind=='zwlr_layer_shell_v1' and op==0:
            self.layer,surface,output,layer=vals[:4];namespace,_=read_string(p,16)
            assert surface==self.surface and output==self.output and layer==3 and namespace=='sangui-desktop-editor'
            self.objects[self.layer]='layer';return
        if kind=='wl_surface' and op==6 and not self.initial:
            self.initial=True
            assert self.layer_props[0]==(0,0) and self.layer_props[1]==(15,) and self.layer_props[2]==(0xffffffff,) and self.layer_props[4]==(1,),self.layer_props
            self.send(self.surface,0,words(self.output));self.serial+=1;self.send(self.layer,0,words(self.serial,800,600));return
        if kind=='wl_surface' and op==6 and self.pending_buffer:
            super().request(oid,op,p);f=self.frames[-1]
            assert f[1:3]==(800*self.scale,600*self.scale)
            self.send(f[0],0)
            if self.stage==0:
                assert self.alpha(f,50,80)>240 and self.alpha(f,358,190)<230
                self.stage=1
                self.send(self.pointer,0,words(25,self.surface,44*256,44*256))
                self.send(self.pointer,3,words(26,0,0x110,1))
                self.send(self.pointer,2,words(0,377*256,159*256))
            elif self.stage==1 and self.alpha(f,358,190)>240:
                # The actual center-left held card is at raw x357, NOT snapped x360.
                assert self.alpha(f,50,80)<230
                assert self.callbacks==0,"held pointer motion must not schedule an animation"
                self.drag_frame=f;self.stage=2
                self.send(self.pointer,3,words(27,0,0x110,0))
            elif self.stage==2 and self.alpha(f,359,190)<230 and self.alpha(f,363,190)>240:
                self.snap_frame=f;self.stage=3;self.snap_callbacks=self.callbacks
                # 520-wide toolbar x140, y490; third toggle remove zone x632, y554.
                self.click(632,554)
            elif self.stage==3 and self.alpha(f,50,370)<230:
                self.removed_frame=f;self.stage=4
                self.click(590,515) # Done rect x578..648
            return
        if kind=='wl_surface' and op==6:return
        if kind=='wl_surface' and op==3:
            self.callbacks+=1;self.objects[vals[0]]='frame';self.send(vals[0],0,words(0));self.delete(vals[0]);return
        if kind=='wp_cursor_shape_manager_v1' and op==1:self.objects[vals[0]]='cursor_shape_device';return
        if kind=='cursor_shape_device' and op==1:return
        if kind in ('wp_cursor_shape_manager_v1','cursor_shape_device') and op==0:self.delete(oid);return
        super().request(oid,op,p)

def save(frame,path):
    _,w,h,stride,pixels,_=frame
    rgb=bytearray()
    for y in range(h):
        for x in range(w):
            i=y*stride+x*4;b,g,r=pixels[i:i+3];rgb.extend((r,g,b))
    path.write_bytes(f'P6\n{w} {h}\n255\n'.encode()+rgb)

binary=Path(sys.argv[1]).resolve();capture=Path(sys.argv[2]) if len(sys.argv)>2 else None
for scale,scheme in ((1,"off"),(2,"off"),(1,"standard"),(1,"reduced")):
    with tempfile.TemporaryDirectory() as d:
        cfg=Path(d)/'sangui'/'config.ini';cfg.parent.mkdir()
        cfg.write_text(f'[desktop-widgets]\nenabled=true\n[animations]\nscheme={scheme}\ndrag-duration=140\n')
        a,b=socket.socketpair();env=dict(os.environ,XDG_CONFIG_HOME=d,WAYLAND_SOCKET=str(a.fileno()));env.pop('WAYLAND_DISPLAY',None);env.pop('DBUS_SESSION_BUS_ADDRESS',None)
        proc=subprocess.Popen([binary,'--desktop-grid-protocol'],env=env,pass_fds=(a.fileno(),),stderr=subprocess.PIPE);a.close()
        server=Grid(b,scale,scheme)
        try:
            until=time.monotonic()+9
            while time.monotonic()<until:
                try:server.pump(until)
                except (ConnectionError,TimeoutError):break
                except AssertionError as e:
                    if str(e)=='client disconnected unexpectedly':break
                    raise
            assert proc.wait(timeout=2)==0,proc.stderr.read()
            assert server.stage==4,(server.stage,len(server.frames))
            assert server.callbacks==server.snap_callbacks,server.callbacks
            assert (server.callbacks>0)==(scheme=="standard"),(scheme,server.callbacks)
            config=configparser.ConfigParser();config.read(cfg)
            section=config['desktop-widget:DP-1']
            assert section.getint('clock-x')==360 and section.getint('clock-y')==144 and not section.getboolean('resources-enabled')
            if capture:
                capture.mkdir(parents=True,exist_ok=True)
                for name,frame in [('initial',server.frames[0]),('drag',server.drag_frame),('snap',server.snap_frame),('removed',server.removed_frame)]:save(frame,capture/f'{name}-{scale}x-{scheme}.ppm')
        finally:
            if proc.poll() is None:proc.kill();proc.wait()
            server.close();b.close()
    print(f'PASS: {scale}x actual overlay, immediate pointer-follow before release, exact snapped config, card removal, Done, Motion {scheme}, {server.callbacks} callbacks confined to release')
