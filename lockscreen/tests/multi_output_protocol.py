"""Private named-output compositor fixture. Mock auth only; no real session lock."""
import os,pathlib,socket,struct,subprocess,sys,tempfile,time
from mock_protocol import Session,fixture,words,string,read_string

class NamedOutputs(Session):
    def __init__(self,conn):
        super().__init__(conn)
        self.globals=[(i,n,4 if n=='wl_output' else v) for i,n,v in self.globals]+[(6,'wl_output',4)]
    def request(self,oid,op,p):
        if self.objects[oid]=='registry' and op==0:
            vals=struct.unpack('='+('I'*(len(p)//4)),p);iface,after=read_string(p,4);version,new=struct.unpack_from('=II',p,after)
            if iface=='wl_output':
                assert version==4;self.objects[new]=iface;scale=2 if vals[0]==6 else 1
                self.outputs[new]=(vals[0],scale);self.send(new,4,string('DP-2' if vals[0]==6 else 'eDP-1'));self.send(new,3,words(scale));self.send(new,2);return
        kind=self.objects[oid]
        super().request(oid,op,p)
        if kind=='surface' and op==0:self.surfaces.pop(oid,None)
        if kind=='role' and op==0:self.roles.pop(oid,None)
    def hotplug(self):self.send(self.registry_id,0,words(6)+string('wl_output')+words(4))
    def identify(self,global_id):return next(surface for surface,output in self.surfaces.items() if output and self.outputs[output][0]==global_id)
    def image(self,surface):
        scale=self.scales[surface];frame=next(f for f in reversed(self.frames) if f[0]==surface)
        raw=frame[2];assert len(raw)==640*480*scale*scale*4
        return raw
    def field(self,surface):
        raw=self.image(surface);s=self.scales[surface];stride=640*s*4
        def pixel(x,y):
            offset=y*s*stride+x*s*4
            return raw[offset:offset+3]
        return pixel(165,290)!=pixel(5,5)
    def field_pixels(self,surface):
        raw=self.image(surface);s=self.scales[surface];stride=640*s*4
        rows=[raw[y*stride+160*s*4:y*stride+480*s*4] for y in range(270*s,325*s)]
        # Ignore the unused X byte of RGB24, just like converting BGRX to RGB.
        return b''.join(row[c::4] for row in rows for c in range(3))
    def uniform(self,surface):
        raw=self.image(surface);count=len(raw)//4
        return all(raw[c::4]==raw[c:c+1]*count for c in range(3))
    def focus_move(self,old,new):
        self.send(self.kbd,2,words(50,old));self.focus(new)


def scenario(exe,root,mode,other):
    cfg=root/'sangui/config.ini';cfg.write_text(f'[panel]\nprimary-output=DP-2\n[lockscreen]\nbackground=solid\nmotion=false\nidle_hide=false\noutput-mode={mode}\nsecondary-output={other}\n')
    a,b=socket.socketpair();env=dict(os.environ,WAYLAND_SOCKET=str(b.fileno()),XDG_CONFIG_HOME=str(root),XDG_RUNTIME_DIR=str(root));env.pop('WAYLAND_DISPLAY',None);env.pop('DBUS_SESSION_BUS_ADDRESS',None)
    proc=subprocess.Popen([exe,'--lock'],env=env,pass_fds=(b.fileno(),),stderr=subprocess.PIPE);b.close();s=NamedOutputs(a)
    try:
        s.until(lambda:s.lock and len({f[0] for f in s.frames})==2)
        one,two=s.identify(5),s.identify(6);assert s.scales[one]==1 and s.scales[two]==2
        mirror=mode=='mirrored';assert s.field(two) and s.field(one)==mirror
        if not mirror:
            assert s.uniform(one)==(other=='wallpaper')
        # The compositor focuses the secondary instead of the configured primary.
        s.focus(one);s.key([20,18,31,20,28]);s.send(s.lock,0);s.locked=True
        s.until(lambda:s.field(one) and s.field(two)==mirror);assert not s.unlocks
        before_one=s.field_pixels(one);before_two=s.field_pixels(two)
        s.key([20]);s.until(lambda:s.field_pixels(one)!=before_one)
        if mirror:s.until(lambda:s.field_pixels(two)!=before_two)
        else:assert s.field_pixels(two)==before_two
        # Focus transition clears typed bytes and requires a newly painted visible field.
        s.focus_move(one,two);s.key([20,18,31,20,28])
        s.until(lambda:s.field(two) and s.field(one)==mirror);assert not s.unlocks
        # Removal of focused output must render the fallback while retaining coverage.
        before=len(s.frames);s.send(s.registry_id,1,words(6));s.focus(one)
        s.until(lambda:len(s.frames)>before and s.field(one));assert not s.unlocks
        before=len(s.frames);s.hotplug()
        def new_surface():return next((surface for surface,output in s.surfaces.items() if output and s.outputs[output][0]==6),None)
        s.until(lambda:new_surface() is not None and any(f[0]==new_surface() for f in s.frames[before:]))
        new=new_surface();assert s.scales[new]==2 and s.field(new)==mirror
        # Only the actual fixture helper accepts the known inert key sequence.
        sync=s.syncs;s.key([20,18,31,20,28]);s.until(lambda:s.unlocks==1 and s.syncs>sync)
        assert proc.wait(timeout=5)==0
        print(f'multi-output protocol: {mode}/{other}, named primary + visible focus fallback, shared masked state, hotplug/remove, full RGB24 coverage, 1×/2×')
    finally:
        if proc.poll() is None:proc.kill();proc.wait()
        s.close();a.close()

if __name__=='__main__':
    with tempfile.TemporaryDirectory() as d:
        root=pathlib.Path(d);(root/'sangui').mkdir();exe=fixture(root,pathlib.Path(sys.argv[1]).resolve())
        scenario(exe,root,'mirrored','clock');scenario(exe,root,'primary','clock');scenario(exe,root,'primary','wallpaper')
