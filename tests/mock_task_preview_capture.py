#!/usr/bin/env python3
"""Actual toplevel export mapping/copy buffers via private synthetic Wayland sockets."""
from mock_wayland import Server,words,string,read_string
from pathlib import Path
import os,socket,subprocess,sys,threading,time,struct,mmap

class Capture(Server):
    def __init__(self,conn,address,color):
        super().__init__(conn)
        self.globals=[(2,"wl_shm",1),(3,"zwlr_foreign_toplevel_manager_v1",1),
                      (4,"hyprland_toplevel_mapping_manager_v1",1),(5,"hyprland_toplevel_export_manager_v1",2)]
        self.address=address;self.color=color;self.handle=0xff000000;self.copies=0
    def request(self,oid,op,p):
        kind=self.objects[oid];v=struct.unpack("="+"I"*(len(p)//4),p)
        if kind=="registry" and op==0:
            iface,after=read_string(p,4);version,new=struct.unpack_from("=II",p,after);self.objects[new]=iface
            if iface=="zwlr_foreign_toplevel_manager_v1":
                self.objects[self.handle]="handle";self.send(new,0,words(self.handle));self.send(self.handle,0,string("Synthetic window"));self.send(self.handle,1,string("fixture"));self.send(self.handle,5)
            return
        if kind=="hyprland_toplevel_mapping_manager_v1" and op==1:
            ident,handle=v;assert handle==self.handle;self.objects[ident]="mapping";self.send(ident,0,words(0,self.address));return
        if kind=="hyprland_toplevel_export_manager_v1" and op==2:
            ident,cursor,handle=v;assert cursor==0 and handle==self.handle;self.objects[ident]="frame"
            if self.color is None:self.send(ident,4);return
            self.send(ident,0,words(1,8,4,32));self.send(ident,6);return
        if kind=="wl_shm" and op==0:
            ident,size=v;fd=self.fds.popleft();m=mmap.mmap(fd,size,access=mmap.ACCESS_WRITE);os.close(fd);self.mappings.append(m);self.pools[ident]=m;self.objects[ident]="pool";return
        if kind=="frame" and op==0:
            ident,damage=v;assert damage==1
            m,offset,w,h,stride=self.buffers[ident];assert (w,h,stride)==(8,4,32)
            m[offset:offset+stride*h]=struct.pack("=I",self.color|0xff000000)*(w*h)
            self.copies+=1;self.send(oid,2,words(0));self.send(oid,3,words(0,1,0));return
        super().request(oid,op,p)

def main():
    binary=Path(sys.argv[1]).resolve();pairs=[socket.socketpair() for _ in range(5)]
    fds=tuple(a.fileno() for a,b in pairs)
    proc=subprocess.Popen([binary,*map(str,fds)],pass_fds=fds,stdout=subprocess.PIPE,stderr=subprocess.PIPE)
    servers=[Capture(pairs[i][1],address,color) for i,(address,color) in enumerate([(1,0xffffff),(5,0x3355aa),(6,0xaa3355),(7,0x22bb44),(8,None)])]
    for a,b in pairs:a.close()
    errors=[]
    def serve(s):
        try:
            while True:s.pump(time.monotonic()+8)
        except (BrokenPipeError,ConnectionResetError):pass
        except AssertionError as e:
            if str(e)!="client disconnected unexpectedly":errors.append(repr(e))
        except Exception as e:errors.append(repr(e))
    workers=[threading.Thread(target=serve,args=(s,),daemon=True) for s in servers]
    for t in workers:t.start()
    try:
        try:out,err=proc.communicate(timeout=10)
        except subprocess.TimeoutExpired:
            proc.kill();out,err=proc.communicate();raise AssertionError((out,err,errors,[s.objects for s in servers]))
        assert proc.returncode==0,(out,err,errors)
        for t in workers:t.join(timeout=1)
        assert not errors,errors
        assert [s.copies for s in servers]==[1,1,1,1,0]
        print(out.decode().strip())
    finally:
        if proc.poll() is None:proc.kill();proc.wait()
        for s in servers:s.close();s.conn.close()
if __name__=="__main__":main()
