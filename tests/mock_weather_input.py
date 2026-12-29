#!/usr/bin/env python3
"""Actual Weather popup pointer/keyboard, explicit lookup, synthetic provider only."""
import configparser,os,socket,struct,subprocess,sys,tempfile
from pathlib import Path
from mock_editor_draft import Editor,words
from mock_wayland import Server,read_string,string

class Weather(Editor):
    def __init__(self,conn,scale,height,modern=False):
        super().__init__(conn,scale);self.height=height;self.modern=modern;self.frame_requests=0
        if modern:self.globals=[(n,t,5 if t=="wl_seat" else v) for n,t,v in self.globals]
    def request(self,oid,op,p):
        kind=self.objects[oid];vals=struct.unpack('='+'I'*(len(p)//4),p)
        if self.modern and kind=='registry' and op==0:
            iface,after=read_string(p,4)
            if iface=='wl_seat':
                version,new=struct.unpack_from('=II',p,after);assert version==5
                super().request(oid,op,p);self.send(new,1,string('seat-test'));return
        if self.modern and kind=='wl_seat' and op==1:
            super().request(oid,op,p);self.send(self.keyboard,5,words(25,600));return
        if kind=='wl_surface' and op==3:self.frame_requests+=1
        if kind=='zwlr_layer_shell_v1' and op==0:
            self.layer,surface,output,layer=vals[:4];assert surface==self.surface and layer==2
            self.objects[self.layer]='layer';return
        if kind=='wl_surface' and op==6 and not self.frames and not self.pending_buffer:
            assert self.layer_props[0][1]==320 and self.layer_props[2]==(0,)
            self.send(self.surface,0,words(self.output));self.serial+=1;self.send(self.layer,0,words(self.serial,320,self.height));return
        if kind=='wl_surface' and op==6 and self.pending_buffer:
            Server.request(self,oid,op,p);ident,w,h,*_=self.frames[-1];assert (w,h)==(320*self.scale,self.height*self.scale);self.send(ident,0);return
        return super().request(oid,op,p)
    def focus(self):
        self.send(self.pointer,0,words(25,self.surface,150*256,150*256));self.send(self.keyboard,1,words(26,self.surface,0));self.send(self.keyboard,4,words(27,0,0,0,0));self.settle(.05)
    def click_settle(self,x,y):
        n=len(self.frames);self.click(x,y);self.until_frames(n+1);self.settle(.08)

def selected(path):
    c=configparser.ConfigParser();c.read(path);return c.get('weather','city',fallback='')
def exercise(binary,scale,height,days,modern=False):
    with tempfile.TemporaryDirectory() as d:
        root=Path(d);cfg=root/'sangui'/'config.ini';cfg.parent.mkdir();cfg.write_text(f'[panel]\nmodules=start;weather;clock;\n[weather]\nnetwork=true\ndays={days}\n[animations]\nscheme={"standard" if modern else "off"}\n')
        a,b=socket.socketpair();env=dict(os.environ,HOME=d,XDG_CONFIG_HOME=d,XDG_STATE_HOME=d,XDG_DATA_HOME=d,XDG_DATA_DIRS=d,XDG_RUNTIME_DIR=d,WAYLAND_SOCKET=str(a.fileno()))
        for key in ('WAYLAND_DISPLAY','DBUS_SESSION_BUS_ADDRESS','NIRI_SOCKET','HYPRLAND_INSTANCE_SIGNATURE'):env.pop(key,None)
        p=subprocess.Popen([binary,'--weather-protocol'],env=env,pass_fds=(a.fileno(),),stderr=subprocess.PIPE,stdout=subprocess.PIPE);a.close();server=Weather(b,scale,height,modern)
        try:
            server.until_frames(1);server.focus();assert selected(cfg)==''
            server.click_settle(276,22) # City
            for key in (48,18,19,38,23,49):server.key(key) # berlin
            server.settle(.12);assert selected(cfg)==''
            typed=server.frames[-1][4];n=len(server.frames)
            server.key(28) # explicit Search submit only
            server.until_frames(n+1);server.settle(.15);assert selected(cfg)=='' and server.frames[-1][4]!=typed
            server.click_settle(105,118) # explicit first choice
            server.await_condition(lambda:selected(cfg)=='Berlin, Germany','city selection never persisted')
            c=configparser.ConfigParser();c.read(cfg);assert c.getint('weather','latitude-e6')==52520000 and c.getint('weather','longitude-e6')==13405000 and c.getboolean('weather','confirmed')
            server.settle(.15)
            if days==5 and height==220:
                before=server.frames[-1][4];n=len(server.frames)
                frames=server.frame_requests
                if modern:server.send(server.pointer,6,words(1))
                server.send(server.pointer,4,struct.pack("=IIi",0,0,7*256))
                if modern:server.send(server.pointer,5)
                server.until_frames(n+1);server.settle(.08)
                assert server.frames[-1][4]!=before,"compact forecast wheel did not scroll"
                if modern:
                    assert server.frame_requests==frames,"finger scrolling must be direct"
                    server.send(server.pointer,6,words(0));server.send(server.pointer,4,struct.pack("=IIi",0,0,15*256));server.send(server.pointer,5)
                    server.settle(.35);assert server.frame_requests>frames,"wheel scrolling must request frames"
                    settled=server.frame_requests;server.settle(.12);assert server.frame_requests==settled,"scroll must stop requesting frames at rest"
            server.serial+=1;server.send(server.keyboard,3,words(server.serial,0,1,1));assert p.wait(timeout=3)==0,p.stderr.read()
        finally:
            if p.poll() is None:p.kill();p.wait()
            server.close();b.close()
for scale in (1,2):
    for height,days in ((320,3),(220,5)):exercise(Path(sys.argv[1]).resolve(),scale,height,days)
exercise(Path(sys.argv[1]).resolve(),1,220,5,True)
print('PASS: actual 1×/2× standard/constrained Weather popup typing, explicit submit, unconfirmed results and persisted chosen coordinates, compact forecast scrolling; synthetic provider only')
