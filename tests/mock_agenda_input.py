#!/usr/bin/env python3
"""Exercise exact local agenda edit pipeline on an isolated Wayland socketpair."""
import os,socket,struct,subprocess,sys,tempfile,time
from pathlib import Path
from mock_editor_draft import Editor,words
from mock_wayland import Server,read_string

class Agenda(Editor):
    def __init__(self,conn,scale,width,height,seat_v5=False):
        super().__init__(conn,scale);self.width=width;self.height=height;self.seat_v5=seat_v5;self.callbacks=0
        if seat_v5:self.globals=[(i,n,5 if n=="wl_seat" else v) for i,n,v in self.globals]
    def wheel(self,direction,source=0):
        if self.seat_v5:self.send(self.pointer,6,words(source))
        self.send(self.pointer,4,struct.pack("=IIi",0,0,int(direction*256)))
        if self.seat_v5:self.send(self.pointer,5)
    def request(self,oid,op,p):
        kind=self.objects[oid];vals=struct.unpack('='+'I'*(len(p)//4),p)
        if kind=='zwlr_layer_shell_v1' and op==0:
            self.layer,surface,output,layer=vals[:4];assert surface==self.surface and layer==2
            self.objects[self.layer]='layer';return
        if kind=='wl_surface' and op==3:
            self.callbacks+=1
            if self.seat_v5:time.sleep(1/180)
        if kind=='wl_surface' and op==6 and not self.frames and not self.pending_buffer:
            assert self.layer_props[0][1]==304 and self.layer_props[2]==(0,)
            self.send(self.surface,0,words(self.output));self.serial+=1;self.send(self.layer,0,words(self.serial,self.width,self.height));return
        if kind=='wl_surface' and op==6 and self.pending_buffer:
            Server.request(self,oid,op,p);ident,w,h,*_=self.frames[-1];assert (w,h)==(self.width*self.scale,self.height*self.scale);self.send(ident,0);return
        return super().request(oid,op,p)
    def batch_keys(self,*codes):
        data=b""
        for code in codes:
            for down in (1,0):
                self.serial+=1;payload=words(self.serial,0,code,down)
                data+=words(self.keyboard,((8+len(payload))<<16)|3)+payload
        self.conn.sendall(data)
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
            server.click_settle(offset+65,footer);server.type([18,47,18,49,20]);server.batch_keys(15,11,10);server.settle(.05) # Tab + digits in one dispatch
            server.send(server.keyboard,4,words(27,1,0,0,0));server.key(39);server.send(server.keyboard,4,words(28,0,0,0,0));server.type([4,11]);server.key(28)
            event='1\t1\t2026\t12\t28\t570\t0\tevent\n';server.wait_file(state,'agenda-v1\t2\n'+event)
            server.click_settle(offset+210,footer);server.batch_keys(15,20,24,32,24);server.settle(.05);server.key(28) # Task remains single-field
            task='2\t2\t2026\t12\t28\t-1\t0\ttodo\n';server.wait_file(state,'agenda-v1\t3\n'+event+task)
            server.click(offset+30,106);done=task.replace('\t0\ttodo','\t1\ttodo');server.wait_file(state,'agenda-v1\t3\n'+event+done)
            server.click_settle(offset+(250 if width==580 else 270),70);assert state.read_text()=='agenda-v1\t3\n'+event+done
            server.click_settle(offset+65,footer);assert state.read_text()=='agenda-v1\t3\n'+event+done
            server.click_settle(offset+(250 if width==580 else 270),70);server.click(offset+210,footer);server.wait_file(state,'agenda-v1\t3\n'+done)
            server.serial+=1;server.send(server.keyboard,3,words(server.serial,0,1,1))
            assert p.wait(timeout=3)==0,p.stderr.read()
        finally:
            if p.poll() is None:p.kill();p.wait()
            server.close();b.close()
def exercise_extended(binary,scale,width,height):
    from datetime import date
    with tempfile.TemporaryDirectory() as d:
        root=Path(d);state=root/'sangui'/'agenda.tsv';a,b=socket.socketpair();env=dict(os.environ,HOME=d,XDG_CONFIG_HOME=d,XDG_STATE_HOME=d,XDG_DATA_HOME=d,XDG_RUNTIME_DIR=d,WAYLAND_SOCKET=str(a.fileno()))
        for key in ('WAYLAND_DISPLAY','DBUS_SESSION_BUS_ADDRESS','NIRI_SOCKET','HYPRLAND_INSTANCE_SIGNATURE'):env.pop(key,None)
        p=subprocess.Popen([binary,'--agenda-protocol'],env=env,pass_fds=(a.fileno(),),stderr=subprocess.PIPE,stdout=subprocess.PIPE);a.close();server=Agenda(b,scale,width,height)
        offset=300 if width==580 else 0
        footer=height-28;rh=max(14,min(28,(height-134)//6));controls_y=147 if height<280 else 184
        try:
            server.until_frames(1);server.focus()
            if width==300:server.click_settle(245,footer)
            server.click_settle(offset+65,footer);server.type([18,47,18,49,20]);server.batch_keys(15,11,10);server.settle(.05) # Tab + digits in one dispatch
            server.send(server.keyboard,4,words(27,1,0,0,0));server.key(39);server.send(server.keyboard,4,words(28,0,0,0,0));server.type([4,11]);server.key(28)
            old='agenda-v1\t2\n1\t1\t2026\t12\t28\t570\t0\tevent\n'
            server.wait_file(state,old)
            # Edit the existing row, not a second copy; prefill title and point time.
            server.click_settle(offset+120,70);server.key(45);server.key(15);server.settle(.05)
            server.type([12,2,11]);server.send(server.keyboard,4,words(27,1,0,0,0));server.key(39);server.send(server.keyboard,4,words(28,0,0,0,0));server.type([4,11])
            server.click_settle(offset+130,controls_y);server.click_settle(offset+130,109) # Weekly
            server.click_settle(offset+230,controls_y)
            server.batch_keys(15,3,11,3,8,12,11,2,12,4,2);server.settle(.05);server.key(28);server.settle(.05) # Auxiliary repeat-end date remains single-field
            server.key(28)
            until=date(2027,1,31).toordinal()
            extended=f'agenda-v2\t2\n1\t1\t2026\t12\t28\t570\t630\t2\t{until}\t0\teventx\n'
            server.wait_file(state,extended)
            # Next month, pick Jan 4 weekly occurrence and edit series; anchor stays Dec 28.
            if width==300:server.click_settle(35,25)
            server.click_settle(270,25);server.click_settle(34,85+rh+rh//2)
            if width==300:server.click_settle(245,footer)
            server.click_settle(offset+120,70);server.key(21);server.key(28)
            server.wait_file(state,extended.replace('eventx','eventxy'))
            server.click_settle(offset+(250 if width==580 else 270),70)
            assert state.read_text()==extended.replace('eventx','eventxy')
            server.click(offset+210,footer);server.wait_file(state,'agenda-v1\t2\n')
            server.serial+=1;server.send(server.keyboard,3,words(server.serial,0,1,1))
            assert p.wait(timeout=3)==0,p.stderr.read()
        finally:
            if p.poll() is None:p.kill();p.wait()
            server.close();b.close()

def exercise_scroll_date(binary,scale):
    with tempfile.TemporaryDirectory() as d:
        root=Path(d);folder=root/'sangui';folder.mkdir(mode=0o700);state=folder/'agenda.tsv'
        rows=[f'{i}\t2\t2026\t12\t28\t-1\t0\tTask {i}\n' for i in range(1,9)]
        state.write_text('agenda-v1\t9\n'+''.join(rows));state.chmod(0o600)
        a,b=socket.socketpair();env=dict(os.environ,HOME=d,XDG_CONFIG_HOME=d,XDG_STATE_HOME=d,XDG_DATA_HOME=d,XDG_RUNTIME_DIR=d,WAYLAND_SOCKET=str(a.fileno()))
        for key in ('WAYLAND_DISPLAY','DBUS_SESSION_BUS_ADDRESS','NIRI_SOCKET','HYPRLAND_INSTANCE_SIGNATURE'):env.pop(key,None)
        p=subprocess.Popen([binary,'--agenda-protocol'],env=env,pass_fds=(a.fileno(),),stderr=subprocess.PIPE,stdout=subprocess.PIPE);a.close();server=Agenda(b,scale,300,220,seat_v5=True)
        try:
            server.until_frames(1);server.focus();server.click_settle(245,192)
            server.batch_keys(107,57) # queued End + Space must not complete a previously unseen task
            server.settle(.12);assert state.read_text()=="agenda-v1\t9\n"+"".join(rows)
            server.key(28);server.settle(.12);server.key(45);server.key(28) # Explicit Enter after focus was presented edits Task 8
            rows[7]=rows[7].replace("Task 8","Task 8x");server.wait_file(state,"agenda-v1\t9\n"+"".join(rows))
            server.key(102);server.settle(.05) # Home reveals first row immediately
            server.move(30,70);server.settle(.12);server.button(True);server.settle(.03)
            n=len(server.frames);server.wheel(36,source=1);server.button(False);server.until_frames(n+1);server.settle(.35)
            assert state.read_text()=="agenda-v1\t9\n"+"".join(rows), "press before scrolling must not complete a different row"
            # Measure scrolling independently of the button's legitimate feedback frames.
            server.key(102);server.move(285,100);server.settle(.35)
            n=len(server.frames);callbacks=server.callbacks;server.wheel(36,source=1);server.until_frames(n+1);server.settle(.05)
            assert server.callbacks==callbacks, "direct finger scroll must not schedule interpolation frames"
            n=len(server.frames);server.wheel(12,source=0);server.until_frames(n+1);server.settle(.23)
            assert server.callbacks>callbacks, "smooth wheel scroll needs compositor callbacks"
            idle=server.callbacks;server.settle(.15);assert server.callbacks==idle, "scroll must stop requesting frames when settled"
            print(f"PASS: {scale}x direct finger 0 callbacks, smooth wheel {idle-callbacks} callbacks, settled idle 0, keyboard End/Home exact focus")
            server.click_settle(130,70);server.key(45) # first visible row must be Task 3
            server.click_settle(50,147)
            for _ in range(10):server.key(14)
            server.type([3,11,3,7,12,2,3,12,3,10]);server.key(28);server.settle(.05)
            server.key(28)
            rows[2]=rows[2].replace('12\t28','12\t29').replace('Task 3','Task 3x')
            server.wait_file(state,'agenda-v1\t9\n'+''.join(rows))
            server.serial+=1;server.send(server.keyboard,3,words(server.serial,0,1,1))
            assert p.wait(timeout=3)==0,p.stderr.read()
        finally:
            if p.poll() is None:p.kill();p.wait()
            server.close();b.close()

if __name__=="__main__":
    for scale in (1,2):
        for width,height in ((300,304),(580,304),(300,260),(300,280)):
            exercise(Path(sys.argv[1]).resolve(),scale,width,height)
        for width,height in ((300,220),(580,304)):
            exercise_extended(Path(sys.argv[1]).resolve(),scale,width,height)
        exercise_scroll_date(Path(sys.argv[1]).resolve(),scale)
    print('PASS: actual compact/wide and constrained calendar selection, event/task save, edit, time range, repeat until, series identity, completion and confirmed delete with exact persistent data')
