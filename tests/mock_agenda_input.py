#!/usr/bin/env python3
"""Exercise exact local agenda edit pipeline on an isolated Wayland socketpair."""
import os,socket,struct,subprocess,sys,tempfile,time
from pathlib import Path
from mock_editor_draft import Editor,words
from mock_wayland import Server,read_string

class Agenda(Editor):
    def __init__(self,conn,scale,width,height):
        super().__init__(conn,scale);self.width=width;self.height=height
    def request(self,oid,op,p):
        kind=self.objects[oid];vals=struct.unpack('='+'I'*(len(p)//4),p)
        if kind=='zwlr_layer_shell_v1' and op==0:
            self.layer,surface,output,layer=vals[:4];assert surface==self.surface and layer==2
            self.objects[self.layer]='layer';return
        if kind=='wl_surface' and op==6 and not self.frames and not self.pending_buffer:
            assert self.layer_props[0][1]==304 and self.layer_props[2]==(0,)
            self.send(self.surface,0,words(self.output));self.serial+=1;self.send(self.layer,0,words(self.serial,self.width,self.height));return
        if kind=='wl_surface' and op==6 and self.pending_buffer:
            Server.request(self,oid,op,p);ident,w,h,*_=self.frames[-1];assert (w,h)==(self.width*self.scale,self.height*self.scale);self.send(ident,0);return
        return super().request(oid,op,p)
    def focus(self):
        self.send(self.pointer,0,words(25,self.surface,150*256,150*256));self.send(self.keyboard,1,words(26,self.surface,0));self.send(self.keyboard,4,words(27,0,0,0,0));self.settle(.05)
    def wait_file(self,path,want):
        self.await_condition(lambda:path.exists() and path.read_text()==want,'actual agenda mutation never persisted expected exact records');self.settle(.05)
    def click_settle(self,x,y):
        n=len(self.frames);self.click(x,y);self.until_frames(n+1);self.settle(.05)
    def type(self,keys):
        for k in keys:self.key(k)
        self.settle(.05)

def exercise(binary,scale,width,height):
    with tempfile.TemporaryDirectory() as d:
        root=Path(d);state=root/'sangui'/'agenda.tsv';a,b=socket.socketpair();env=dict(os.environ,HOME=d,XDG_CONFIG_HOME=d,XDG_STATE_HOME=d,XDG_DATA_HOME=d,XDG_RUNTIME_DIR=d,WAYLAND_SOCKET=str(a.fileno()))
        for key in ('WAYLAND_DISPLAY','DBUS_SESSION_BUS_ADDRESS','NIRI_SOCKET','HYPRLAND_INSTANCE_SIGNATURE'):env.pop(key,None)
        p=subprocess.Popen([binary,'--agenda-protocol'],env=env,pass_fds=(a.fileno(),),stderr=subprocess.PIPE,stdout=subprocess.PIPE);a.close();server=Agenda(b,scale,width,height)
        offset=300 if width==580 else 0
        footer=height-28;rh=max(14,min(28,(height-134)//6));day_y=85+4*rh+rh//2
        try:
            server.until_frames(1);server.focus();assert not state.exists()
            server.click_settle(72,day_y);server.click_settle(34,day_y) # actual Dec 29 then 28
            if width==300:server.click_settle(245,footer)
            # Actual + Event pointer, title input, Tab to explicit optional HH:MM field.
            server.click_settle(offset+65,footer);server.type([18,47,18,49,20]);server.key(15);server.settle(.05)
            server.type([11,10]);server.send(server.keyboard,4,words(27,1,0,0,0));server.key(39);server.send(server.keyboard,4,words(28,0,0,0,0));server.type([4,11]);server.key(28)
            event='1\t1\t2026\t12\t28\t570\t0\tevent\n';server.wait_file(state,'agenda-v1\t2\n'+event)
            server.click_settle(offset+210,footer);server.type([20,24,32,24]);server.key(28)
            task='2\t2\t2026\t12\t28\t-1\t0\ttodo\n';server.wait_file(state,'agenda-v1\t3\n'+event+task)
            server.click(offset+30,106);done=task.replace('\t0\ttodo','\t1\ttodo');server.wait_file(state,'agenda-v1\t3\n'+event+done)
            server.click_settle(offset+(250 if width==580 else 270),70);assert state.read_text()=='agenda-v1\t3\n'+event+done
            server.click_settle(offset+65,footer);assert state.read_text()=='agenda-v1\t3\n'+event+done
            server.click_settle(offset+(250 if width==580 else 270),70);server.click(offset+210,footer);server.wait_file(state,'agenda-v1\t3\n'+done)
            server.key(1);assert p.wait(timeout=3)==0,p.stderr.read()
        finally:
            if p.poll() is None:p.kill();p.wait()
            server.close();b.close()
for scale in (1,2):
    for width,height in ((300,304),(580,304),(300,260),(300,280)):
        exercise(Path(sys.argv[1]).resolve(),scale,width,height)
print('PASS: actual compact/wide and constrained 260/280px at 1x/2x calendar selection and agenda pointer/keyboard; timed event/task save, task completion, cancel and confirmed delete with exact persistent data')
