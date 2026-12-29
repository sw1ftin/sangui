#!/usr/bin/env python3
"""Actual native output selection and runner layer transport, private socketpairs."""
from mock_wayland import Server,words,string,read_string
from pathlib import Path
import os,socket,subprocess,sys,tempfile,time,threading,struct

class Display(Server):
    def __init__(self,conn,target,drop_sync=4,replacement=False):
        super().__init__(conn)
        self.target=target;self.replacement=replacement;self.drop_sync=drop_sync;self.scale=2 if target==6 else 1
        self.globals[-1]=(5,"wl_output",4)
        self.globals.extend([(6,"wl_output",4),(7,"zxdg_output_manager_v1",2)])
        self.outputs={};self.registry=None;self.syncs=0
    def request(self,oid,op,p):
        kind=self.objects[oid];v=struct.unpack("="+"I"*(len(p)//4),p)
        if kind=="display" and op==1:self.registry=v[0]
        if kind=="display" and op==0 and self.target is None:
            self.syncs+=1
            if self.syncs==self.drop_sync:self.send(self.registry,1,words(6))
        if kind=="registry" and op==0:
            iface,after=read_string(p,4);version,new=struct.unpack_from("=II",p,after)
            if iface=="wl_output":
                name=v[0];self.outputs[name]=new;self.objects[new]=iface
                scale=1 if name==5 else 2
                self.send(new,1,words(1,1920 if scale==1 else 2560,1080 if scale==1 else 1440,60000))
                self.send(new,3,words(scale));self.send(new,4,string("eDP-1" if name==5 else "DP-9" if self.replacement else "DP-2"));self.send(new,2);return
        if kind=="zxdg_output_manager_v1":
            if op==0:self.delete(oid);return
            assert op==1
            ident,output=v;name=next(k for k,o in self.outputs.items() if o==output);self.objects[ident]="xdg_output"
            self.send(ident,0,struct.pack("=ii",-1920 if name==5 else 0,0))
            self.send(ident,1,words(1920 if name==5 else 1280,1080 if name==5 else 720))
            self.send(ident,3,string("eDP-1" if name==5 else "DP-9" if self.replacement else "DP-2"));self.send(ident,2);return
        if kind=="xdg_output" and op==0:self.delete(oid);return
        if kind=="zwlr_layer_shell_v1" and op==0:
            self.layer,surface,output,layer=v[:4]
            assert self.target and surface==self.surface and output==self.outputs[self.target] and layer==2
            self.output=output;self.objects[self.layer]="layer";return
        if kind=="wl_surface" and op==3:
            self.objects[v[0]]="frame";self.send(v[0],0,words(0));self.delete(v[0]);return
        if kind=="wl_surface" and op==6 and not self.frames and not self.pending_buffer:
            assert self.layer_props[0]==(580,362) and self.layer_props[1]==(1,) and self.layer_props[2]==(0xffffffff,)
            assert self.layer_props[3]==(330 if self.target==6 else 510,0,0,0)
            self.send(self.surface,0,words(self.output));self.serial+=1;self.send(self.layer,0,words(self.serial,580,362));return
        if kind=="wl_surface" and op==6 and self.pending_buffer:
            super().request(oid,op,p);ident,w,h,stride,pixels,scale=self.frames[-1]
            assert (w,h)==(580*scale,362*scale) and pixels;self.send(ident,0);return
        super().request(oid,op,p)

def main():
    binary=Path(sys.argv[1]).resolve()
    with tempfile.TemporaryDirectory() as d:
        pairs=[socket.socketpair() for _ in range(5)]
        env=dict(os.environ,XDG_CONFIG_HOME=d);env.pop("WAYLAND_SOCKET",None)
        fds=tuple(a.fileno() for a,b in pairs)
        proc=subprocess.Popen([binary,*map(str,fds)],env=env,pass_fds=fds,stderr=subprocess.PIPE,stdout=subprocess.PIPE)
        servers=[Display(pairs[0][1],None),Display(pairs[1][1],6),Display(pairs[2][1],5),Display(pairs[3][1],None,drop_sync=2),Display(pairs[4][1],6,replacement=True)]
        for a,b in pairs:a.close()
        errors=[]
        def serve(s):
            try:
                while True:s.pump(time.monotonic()+15)
            except (BrokenPipeError,ConnectionResetError):pass
            except AssertionError as e:
                if str(e)!="client disconnected unexpectedly":errors.append(repr(e))
            except Exception as e:errors.append(repr(e))
        workers=[threading.Thread(target=serve,args=(s,),daemon=True) for s in servers]
        for t in workers:t.start()
        try:
            try:out,err=proc.communicate(timeout=15)
            except subprocess.TimeoutExpired:
                proc.kill();out,err=proc.communicate()
                raise AssertionError((out,err,errors,[(s.target,s.syncs,s.objects,s.layer_props,len(s.frames)) for s in servers]))
            assert proc.returncode==0,(out,err,errors)
            for t in workers:t.join(timeout=1)
            assert not errors,errors
            assert not servers[0].frames and not servers[3].frames and not servers[4].frames and all(len(s.frames)==1 for s in servers[1:3])
            print(out.decode().strip())
        finally:
            if proc.poll() is None:proc.kill();proc.wait()
            for s in servers:s.close();s.conn.close()
if __name__=="__main__":main()
