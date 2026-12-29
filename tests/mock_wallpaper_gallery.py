#!/usr/bin/env python3
"""Actual xdg-toplevel wallpaper gallery and asynchronous pixels on a private socketpair."""
import os, socket, struct, subprocess, sys, tempfile, shutil, zlib
from pathlib import Path
from mock_editor_draft import Editor, words
from mock_wayland import Server, read_string, string

def png(path,color):
    def chunk(t,d):return struct.pack('>I',len(d))+t+d+struct.pack('>I',zlib.crc32(t+d)&0xffffffff)
    width,height=160,90
    path.write_bytes(b'\x89PNG\r\n\x1a\n'+chunk(b'IHDR',struct.pack('>IIBBBBB',width,height,8,2,0,0,0))+chunk(b'IDAT',zlib.compress((b'\0'+bytes(color)*width)*height))+chunk(b'IEND',b''))

class Gallery(Editor):
    def __init__(self,conn,scale,width,height,named=False):
        super().__init__(conn,scale);self.width=width;self.height=height;self.globals.append((7,'xdg_wm_base',1));self.xdg=self.top=None;self.configured=False;self.named=named;self.frame_requests=0
        if named:self.globals=[(n,t,4 if t=="wl_output" else 5 if t=="wl_seat" else v) for n,t,v in self.globals];self.globals.append((8,"wl_output",4))
    def request(self,oid,op,p):
        kind=self.objects[oid];vals=struct.unpack('='+'I'*(len(p)//4),p)
        if kind=='registry' and op==0 and self.named:
            iface,after=read_string(p,4)
            if iface=='wl_output':
                version,new=struct.unpack_from('=II',p,after);self.objects[new]=iface;self.output=new
                self.send(new,3,words(self.scale));self.send(new,4,string('DP-1' if vals[0]==5 else 'HDMI-A-1'));self.send(new,2);return
        if kind=='wl_surface' and op==3:self.frame_requests+=1
        if kind=='xdg_wm_base':
            if op==2:self.xdg,surface=vals;assert surface==self.surface;self.objects[self.xdg]='xdg_surface'
            elif op==0:self.delete(oid)
            else:raise AssertionError((kind,op))
            return
        if kind=='xdg_surface':
            if op==1:self.top=vals[0];self.objects[self.top]='xdg_toplevel'
            elif op==4:assert vals==(self.serial,)
            elif op==3:pass
            elif op==0:self.delete(oid)
            else:raise AssertionError((kind,op))
            return
        if kind=='xdg_toplevel':
            if op==2:assert read_string(p,0)[0]=='Sangui Wallpapers'
            elif op==3:assert read_string(p,0)[0]=='sangui.wallpapers'
            elif op in (7,8):pass
            elif op==0:self.delete(oid)
            else:raise AssertionError((kind,op))
            return
        if kind=='wl_surface' and op==6:
            if not self.configured and not self.pending_buffer:
                self.configured=True;self.send(self.surface,0,words(self.output));self.serial+=1;self.send(self.top,0,words(self.width,self.height,0));self.send(self.xdg,0,words(self.serial));return
            if self.pending_buffer:
                Server.request(self,oid,op,p);ident,w,h,*_=self.frames[-1];assert (w,h)==(self.width*self.scale,self.height*self.scale);self.send(ident,0);return
            return
        super().request(oid,op,p)
    def pixel(self,x,y):
        if not self.frames:return None
        _,_,_,stride,pixels,s=self.frames[-1];at=y*s*stride+x*s*4;return tuple(reversed(pixels[at:at+3]))
    def wheel(self,direction,finger=False):
        if self.named:self.send(self.pointer,6,words(1 if finger else 0))
        super().wheel(direction)
        if self.named:self.send(self.pointer,5)
    def focus(self):
        self.send(self.pointer,0,words(25,self.surface,150*256,150*256));self.send(self.keyboard,1,words(26,self.surface,0));self.send(self.keyboard,4,words(27,0,0,0,0));self.settle(.05)

def exercise(binary,scale,w,h,named=False):
    with tempfile.TemporaryDirectory() as d:
        root=Path(d);assets=root/'assets';assets.mkdir();exe=root/'sangui';shutil.copy2(binary,exe)
        png(assets/'pulse.jpg',(192,48,32));png(assets/'pulse-angular.jpg',(28,112,208));(assets/'z.webm').write_bytes(b'local video fixture')
        cfg=root/'cfg'/'sangui'/'config.ini';cfg.parent.mkdir(parents=True);cfg.write_text('[wallpaper]\nmanaged=false\n')
        a,b=socket.socketpair();env=dict(os.environ,HOME=d,XDG_CONFIG_HOME=str(root/'cfg'),XDG_STATE_HOME=d,XDG_DATA_HOME=str(root/'data'),XDG_RUNTIME_DIR=d,WAYLAND_SOCKET=str(a.fileno()))
        for k in ('WAYLAND_DISPLAY','DBUS_SESSION_BUS_ADDRESS','NIRI_SOCKET','HYPRLAND_INSTANCE_SIGNATURE'):env.pop(k,None)
        p=subprocess.Popen([str(exe),'wallpapers'],env=env,pass_fds=(a.fileno(),),stderr=subprocess.PIPE,stdout=subprocess.PIPE);a.close();g=Gallery(b,scale,w,h,named)
        try:
            g.until_frames(1);g.focus();g.await_condition(lambda:g.pixel(80,165)==(192,48,32),'actual gallery first thumbnail not rendered')
            x=240 if w>=900 else 80
            if w<900:
                assert g.pixel(w-9,140)!=g.pixel(w-2,140), "overflow scroll indicator not painted"
                frames=g.frame_requests
                g.wheel(45 if named else 15, finger=named)
                g.await_condition(lambda:g.pixel(80,224)==(28,112,208),'partial next row did not enter viewport')
                if named:assert g.frame_requests==frames, 'finger movement must not animate'
                g.wheel(40);g.settle(.28)
                if named:
                    assert g.frame_requests>frames, 'wheel did not request compositor animation frames'
                    done=g.frame_requests;g.settle(.1);assert g.frame_requests==done, 'gallery kept requesting frames at rest'
            g.await_condition(lambda:g.pixel(x,165)==(28,112,208),'actual second thumbnail not rendered')
            assert 'selected=' not in cfg.read_text();g.click(x,165);g.settle(.06);assert 'selected=' not in cfg.read_text()
            if named:
                g.click(80,102);g.settle(.05);g.click(80,168);g.settle(.05)
                g.click(w//2+60,102);g.settle(.05);g.click(w//2+60,168);g.settle(.05)
            g.click(w-147,h-31);g.await_condition(lambda:'selected='+str(assets/'pulse-angular.jpg') in cfg.read_text(),'explicit Apply did not persist actual selected local file')
            if named:
                import configparser
                config=configparser.ConfigParser();config.read(cfg);assert config['wallpaper:DP-1']['selected']==str(assets/'pulse-angular.jpg');assert config['wallpaper:DP-1']['fit']=='contain';assert 'selected' not in config['wallpaper']
                g.click(w-75,26);g.await_condition(lambda:'palette-output=DP-1' in cfg.read_text(),'palette target not persisted')
            g.click(144,64);g.settle(.12);assert g.pixel(80,165)!=(28,112,208);assert 'selected='+str(assets/'pulse-angular.jpg') in cfg.read_text()
            if named:
                g.click(80,165);g.settle(.06);g.click(w-147,h-31)
                g.await_condition(lambda:'file='+str(assets/'z.webm') in cfg.read_text(),'explicit live selection not persisted')
                config.read(cfg);assert config['wallpaper-video DP-1'].getboolean('enabled');assert config.get('wallpaper-video HDMI-A-1','file',fallback='')==''
            # Online view remains inert before explicit search; enabling and typing alone never apply or save.
            before=cfg.read_bytes();old=len(g.frames);g.click(194 if w<420 else 235,64);g.until_frames(old+1);g.settle(.05)
            if os.environ.get('SANGUI_WALLHAVEN_CAPTURES'):
                from PIL import Image
                _,fw,fh,stride,pixels,sc=g.frames[-1];Image.frombytes('RGB',(fw,fh),pixels,'raw','BGRX',stride,1).save(Path(os.environ['SANGUI_WALLHAVEN_CAPTURES'])/f'wallhaven-consent-{w}-{scale}.png')
            old=len(g.frames);g.click(w//2,h//2+68);g.until_frames(old+1);g.settle(.05)
            g.key(31);g.key(25);g.key(30);g.key(46);g.key(18);g.settle(.1)
            assert cfg.read_bytes()==before and not (root/'data'/'sangui'/'wallpapers'/'wallhaven').exists()
            if os.environ.get('SANGUI_WALLHAVEN_CAPTURES'):
                _,fw,fh,stride,pixels,sc=g.frames[-1];Image.frombytes('RGB',(fw,fh),pixels,'raw','BGRX',stride,1).save(Path(os.environ['SANGUI_WALLHAVEN_CAPTURES'])/f'wallhaven-enabled-{w}-{scale}.png')
            old=len(g.frames);g.click(w-55,26);g.until_frames(old+1);g.settle(.05)
            g.serial+=1;g.send(g.keyboard,3,words(g.serial,0,1,1));assert p.wait(timeout=4)==0,p.stderr.read()
        finally:
            if p.poll() is None:p.kill();p.wait()
            g.close();b.close()
if __name__=='__main__':
    for scale,w,h in ((1,900,640),(2,900,640),(1,320,300),(2,320,300)):exercise(Path(sys.argv[1]).resolve(),scale,w,h)
    exercise(Path(sys.argv[1]).resolve(),1,900,640,True)
    exercise(Path(sys.argv[1]).resolve(),1,320,300,True)
    print('PASS: actual 1x/2x compact and normal native gallery, decoded thumbnail pixels, selection without persistence, explicit Apply, local Live tab, close')
