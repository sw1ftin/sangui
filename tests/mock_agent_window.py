#!/usr/bin/env python3
"""Agent drawer layer-shell role, output affinity, motion and close over socketpair.

No local agent is launched by this test. It replaces the former XDG-window test.
"""
from mock_wayland import Server,words,read_string
from pathlib import Path
import os,socket,struct,subprocess,sys,tempfile,time

class AgentDrawer(Server):
    def __init__(self,conn,scale,left):
        super().__init__(conn);self.scale=scale;self.left=left
        self.globals=[(1,'wl_compositor',4),(2,'wl_shm',1),(3,'zwlr_layer_shell_v1',4),(4,'wl_seat',1),(5,'wl_output',2),(7,'wl_output',2),(6,'wp_cursor_shape_manager_v1',1)]
        self.outputs={};self.initial=False;self.input_empty=False;self.input_full=False;self.shapes=[];self.closed=False;self.regions={};self.callbacks=[]
    def request(self,oid,opcode,p):
        kind=self.objects[oid];vals=struct.unpack('='+'I'*(len(p)//4),p)
        if kind=='registry' and opcode==0:
            super().request(oid,opcode,p);iface,after=read_string(p,4)
            if iface=='wl_output': self.outputs[vals[0]]=struct.unpack_from('=II',p,after)[1]
        elif kind=='zwlr_layer_shell_v1' and opcode==0:
            self.layer,surface,output,layer=vals[:4];namespace,_=read_string(p,16)
            assert surface==self.surface and output==self.outputs[7] and layer==3 and namespace=='sangui-agent-hub'
            self.objects[self.layer]='layer'
        elif kind=='wl_compositor' and opcode==1:
            super().request(oid,opcode,p);self.regions[vals[0]]=False
        elif kind=='region' and opcode==1:
            self.regions[oid]=True;super().request(oid,opcode,p)
        elif kind=='wl_surface' and opcode==3:
            self.objects[vals[0]]='callback';self.callbacks.append(vals[0])
        elif kind=='wl_surface' and opcode==5:
            if vals[0]==0:self.input_full=True
            elif not self.regions.get(vals[0],True):self.input_empty=True
        elif kind=='wl_surface' and opcode==6 and not self.initial:
            assert self.layer_props[0]==(432,0)
            assert self.layer_props[1]==((1|2|4) if self.left else (1|2|8),)
            assert self.layer_props[2]==(0,) and self.layer_props[4]==(2,)
            self.initial=True;self.send(self.surface,0,words(self.outputs[7]));self.serial+=1;self.send(self.layer,0,words(self.serial,432,720))
        elif kind=='wl_surface' and opcode==6 and self.pending_buffer:
            super().request(oid,opcode,p);ident,w,h,stride,pixels,scale=self.frames[-1]
            assert (w,h)==(432*scale,720*scale)
            self.send(ident,0)
            for cb in self.callbacks:self.send(cb,0,words(0));self.delete(cb)
            self.callbacks.clear()
            if self.input_full and not self.closed:
                self.closed=True
                self.send(self.pointer,0,words(25,self.surface,400*256,25*256))
                self.send(self.pointer,3,words(26,0,0x110,1));self.send(self.pointer,3,words(27,0,0x110,0))
        elif kind=='wl_surface' and opcode==6 and self.initial:
            # A frame callback commit is valid even when integer displacement
            # has not changed enough to attach another buffer.
            for cb in self.callbacks:self.send(cb,0,words(0));self.delete(cb)
            self.callbacks.clear()
        elif kind=='wp_cursor_shape_manager_v1' and opcode==1:
            dev,pointer=vals;assert pointer==self.pointer;self.objects[dev]='cursor_shape_device'
        elif kind=='cursor_shape_device' and opcode==1:self.shapes.append(vals[1])
        elif kind in ('wp_cursor_shape_manager_v1','cursor_shape_device') and opcode==0:self.delete(oid)
        elif kind=='zwlr_layer_shell_v1' and opcode==1:self.delete(oid)
        else:super().request(oid,opcode,p)

binary=Path(sys.argv[1]).resolve()
for scale,left,override in ((1,False,None),(2,True,None),(1,False,"left"),(2,True,"right")):
    with tempfile.TemporaryDirectory() as d:
        folder=Path(d)/'sangui';folder.mkdir(mode=0o700)
        profile=folder/'agent-hub.ini';profile.write_text(f'[hub]\nleft={int(left)}\n');profile.chmod(0o600)
        client,peer=socket.socketpair();env=dict(os.environ,XDG_CONFIG_HOME=d,WAYLAND_SOCKET=str(client.fileno()));env.pop('WAYLAND_DISPLAY',None)
        original=profile.read_bytes();args=[binary,'agent-hub-drawer','7']+([override] if override else [])
        proc=subprocess.Popen(args,env=env,pass_fds=(client.fileno(),),stderr=subprocess.PIPE);client.close();server=AgentDrawer(peer,scale,override=='left' if override else left)
        try:
            end=time.monotonic()+8
            while proc.poll() is None and time.monotonic()<end:
                try:server.pump(end)
                except ConnectionError:break
                except AssertionError as e:
                    if str(e)=='client disconnected unexpectedly':break
                    raise
            assert proc.wait(timeout=3)==0,proc.stderr.read()
            assert server.input_empty and server.input_full and len(server.frames)>=2
            assert not (folder/'agent-bookmark.json').exists()
            assert profile.read_bytes()==original
        finally:
            if proc.poll() is None:proc.kill();proc.wait()
            server.close();peer.close()
# Panel button geometry uses actual rendered module placement, not the global preferred edge.
with tempfile.TemporaryDirectory() as d:
    folder=Path(d)/'sangui';folder.mkdir(mode=0o700)
    env=dict(os.environ,XDG_CONFIG_HOME=d);env.pop('WAYLAND_DISPLAY',None);env.pop('WAYLAND_SOCKET',None)
    run=lambda:subprocess.check_output([binary,'--agent-button-edge-fixture'],env=env,text=True).strip()
    assert run()=='' # optional Agent Hub is absent from default panel
    cfg=folder/'config.ini';payload='SANGUI-WIDGETS\t1\t4\t0\n'+''.join(f'I\t{i+1}\tagent-hub\t{i}\t0\t0\t2\t0\t0\n' for i in range(3))
    cfg.write_text('[panel]\ninstances-v1='+payload.replace('\t','\\t').replace('\n','\\n')+'\n')
    assert run()=='left,right,right'
print('PASS: Agent Hub layer-shell overlay, selected output, non-reserving left/right, slide input exclusion, 1×/2× and release-click close')
