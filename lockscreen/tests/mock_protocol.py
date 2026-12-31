#!/usr/bin/env python3
"""Exercise the Blood CLI against a private in-process Wayland test server.
A separate fixture package links mock_auth.c instead of auth.c; never use its binary outside the test.
"""
import array, ctypes, importlib.util, mmap, os, pathlib, shutil, socket, struct, subprocess, sys, tempfile, time
P=pathlib.Path(__file__).resolve().parents[1]
spec=importlib.util.spec_from_file_location('wire',P.parent/'tests/mock_wayland.py');wire=importlib.util.module_from_spec(spec);spec.loader.exec_module(wire)
words, string, read_string=wire.words, wire.string, wire.read_string

def keymap(layout="us"):
    class Names(ctypes.Structure):
        _fields_=[(name,ctypes.c_char_p) for name in ("rules","model","layout","variant","options")]
    names=Names(None,None,layout.encode(),None,None)
    x=ctypes.CDLL('libxkbcommon.so.0');x.xkb_context_new.restype=ctypes.c_void_p
    x.xkb_keymap_new_from_names.argtypes=[ctypes.c_void_p,ctypes.c_void_p,ctypes.c_int];x.xkb_keymap_new_from_names.restype=ctypes.c_void_p
    x.xkb_keymap_get_as_string.argtypes=[ctypes.c_void_p,ctypes.c_int];x.xkb_keymap_get_as_string.restype=ctypes.c_void_p
    x.xkb_keymap_unref.argtypes=[ctypes.c_void_p];x.xkb_context_unref.argtypes=[ctypes.c_void_p]
    libc=ctypes.CDLL(None);libc.free.argtypes=[ctypes.c_void_p]
    context=x.xkb_context_new(0);km=x.xkb_keymap_new_from_names(context,ctypes.byref(names),0);assert km
    p=x.xkb_keymap_get_as_string(km,1);value=ctypes.string_at(p)+b'\0';libc.free(p);x.xkb_keymap_unref(km);x.xkb_context_unref(context)
    fd=os.memfd_create('test-keymap');os.write(fd,value);os.lseek(fd,0,os.SEEK_SET);return fd,len(value)

class Session(wire.Server):
    def __init__(self,conn,layouts="us",initial_group=0,activity=False):
        super().__init__(conn)
        self.layouts=layouts;self.initial_group=initial_group;self.activity=activity;self.pointer=None;self.touch=None
        self.globals=[(1,'wl_compositor',4),(2,'wl_shm',1),(3,'ext_session_lock_manager_v1',1),(4,'wl_seat',1),(5,'wl_output',2)]
        self.registry_id=None;self.kbd=None;self.lock=None;self.surfaces={};self.outputs={};self.roles={};self.pending={};self.scales={};self.acked=set();self.unlocks=0;self.requested_frames=0;self.locked=False;self.finished=False;self.syncs=0
    def send_keymap(self,kbd):
        fd,n=keymap(self.layouts);p=words(1,n);header=wire.HEADER.pack(kbd,((len(p)+8)<<16)|0)
        self.conn.sendmsg([header+p],[(socket.SOL_SOCKET,socket.SCM_RIGHTS,array.array('i',[fd]))]);os.close(fd)
    def request(self,oid,op,p):
        kind=self.objects[oid];v=struct.unpack('='+('I'*(len(p)//4)),p)
        if kind=='display' and op==1:
            self.registry_id=v[0];self.objects[v[0]]='registry'
            for i,n,k in self.globals:self.send(v[0],0,words(i)+string(n)+words(k))
        elif kind=='display' and op==0:
            self.syncs+=1;self.objects.pop(v[0],None)
            # Deliver the sync callback and its delete_id together; an unlocking
            # client is allowed to disconnect immediately after the callback.
            self.conn.sendall(wire.HEADER.pack(v[0],(12<<16)|0)+words(0)+wire.HEADER.pack(1,(12<<16)|1)+words(v[0]))
        elif kind=='registry' and op==0:
            iface,after=read_string(p,4);version,new=struct.unpack_from('=II',p,after);self.objects[new]=iface
            if iface=='wl_seat':self.send(new,0,words(7 if self.activity else 2))
            elif iface=='wl_shm':self.send(new,0,words(1));self.send(new,0,words(0))
            elif iface=='wl_output':
                scale=2 if v[0]==6 else 1;self.outputs[new]=(v[0],scale);self.send(new,3,words(scale));self.send(new,2)
        elif kind=='wl_seat' and op==0:self.pointer=v[0];self.objects[v[0]]='pointer'
        elif kind=='wl_seat' and op==2:self.touch=v[0];self.objects[v[0]]='touch'
        elif kind=='wl_seat' and op==1:self.kbd=v[0];self.objects[v[0]]='keyboard';self.send_keymap(v[0]);self.send(v[0],4,words(1,0,0,0,self.initial_group))
        elif kind=='ext_session_lock_manager_v1' and op==1:self.lock=v[0];self.objects[v[0]]='lock'
        elif kind=='wl_compositor' and op==0:self.objects[v[0]]='surface';self.surfaces[v[0]]=None
        elif kind=='lock' and op==1:
            ident,surface,output=v;assert self.surfaces[surface] is None;self.surfaces[surface]=output;self.objects[ident]='role';self.roles[ident]=(surface,output);self.serial+=1;self.send(ident,0,words(self.serial,640,480))
        elif kind=='role' and op==1:self.acked.add(self.roles[oid][0])
        elif kind=='surface' and op==1:assert v[0] and oid in self.acked;self.pending[oid]=v[0]
        elif kind=='surface' and op==8:self.scales[oid]=v[0]
        elif kind=='surface' and op==9:pass
        elif kind=='surface' and op==3:self.requested_frames+=1;self.objects[v[0]]='callback';self.send(v[0],0,words(int(time.monotonic()*1000)&0xffffffff));self.delete(v[0])
        elif kind=='surface' and op==6:
            ident=self.pending.pop(oid);m,offset,w,h,stride=self.buffers[ident];assert self.scales[oid]==self.outputs[self.surfaces[oid]][1];assert (w,h)==(640*self.scales[oid],480*self.scales[oid]);self.frames.append((oid,ident,bytes(m[offset:offset+stride*h])));self.send(ident,0)
        elif kind=='wl_shm' and op==0:
            ident,size=v;fd=self.fds.popleft();m=mmap.mmap(fd,size,access=mmap.ACCESS_READ);os.close(fd);self.mappings.append(m);self.pools[ident]=m;self.objects[ident]='pool'
        elif kind=='pool' and op==0:
            ident,offset,w,h,stride,fmt=v;assert fmt==1;self.buffers[ident]=(self.pools[oid],offset,w,h,stride);self.objects[ident]='buffer'
        elif kind=='pool' and op==1:self.delete(oid);del self.pools[oid]
        elif kind=='buffer' and op==0:self.delete(oid);del self.buffers[oid]
        elif (kind,op)==('lock',2):assert self.locked;self.unlocks+=1;self.delete(oid)
        elif (kind,op)==('lock',0):assert not self.locked;self.finished=True;self.delete(oid)
        elif (kind,op) in [('role',0),('surface',0),('ext_session_lock_manager_v1',0)]:self.delete(oid)
        else:raise AssertionError((kind,oid,op,v))
    def key(self,codes):
        for k in codes:self.serial+=1;self.send(self.kbd,3,words(self.serial,0,k,1));self.send(self.kbd,3,words(self.serial,0,k,0))
    def until(self,predicate,timeout=8):
        deadline=time.monotonic()+timeout
        while not predicate():self.pump(deadline)
    def focus(self,surface,group=None):
        self.send(self.kbd,1,words(1,surface,0))
        # wl_keyboard.enter must be followed by authoritative modifiers.
        self.send(self.kbd,4,words(2,0,0,0,self.initial_group if group is None else group))
    def hotplug(self):self.globals.append((6,'wl_output',2));self.send(self.registry_id,0,words(6)+string('wl_output')+words(2))

def fixture(root,blood):
    package=root/'lockscreen';package.mkdir();shutil.copytree(P/'src',package/'src');shutil.copytree(P/'native',package/'native');(package/'tests').mkdir();shutil.copy(P/'tests/mock_auth.c',package/'tests/mock_auth.c')
    (root/'native').mkdir()
    shutil.copytree(P.parent/'config-policy',root/'config-policy',ignore=shutil.ignore_patterns('.blood','.git','package.lock'))
    (root/'workspace.blood').write_text('Workspace { members: ["lockscreen", "config-policy"], toolchain: "0.0.28" }\n')
    for name in ['config.c','config.h','config_policy_abi.h','google_calendar_config.h','wallpaper.c','wallpaper.h']:shutil.copy(P.parent/'native'/name,root/'native'/name)
    for include in (P.parent/'native').glob('*.inc'):shutil.copy(include,root/'native'/include.name)
    (package/'package.blood').write_text((P/'package.blood').read_text().replace('"native/auth.c"','"tests/mock_auth.c"').replace(', "pam"',''))
    exe=package/'test-lock';subprocess.run([blood,'build','--release','-o',exe],cwd=package,check=True);return exe

def run(exe,root,denied=False,motion=False,check=False,worker_loss=False,observer=False):
    a,b=socket.socketpair();env=dict(os.environ,WAYLAND_SOCKET=str(b.fileno()),XDG_CONFIG_HOME=str(root),XDG_RUNTIME_DIR=str(root));env.pop('WAYLAND_DISPLAY',None)
    argv=[exe,'--check' if check else '--lock'];fds=[b.fileno()]
    o,p=None,None
    if observer:
        o,p=socket.socketpair(socket.AF_UNIX,socket.SOCK_SEQPACKET);o.setblocking(False)
        argv=[exe,'--lock-observer',str(p.fileno())];fds.append(p.fileno())
    proc=subprocess.Popen(argv,env=env,pass_fds=tuple(fds),stdout=subprocess.PIPE,stderr=subprocess.PIPE);b.close();s=Session(a)
    if p:p.close()
    def no_signal():
        if o:
            try:raise AssertionError(("unexpected lock observation or EOF",o.recv(1)))
            except BlockingIOError:pass
    try:
        if check:
            s.until(lambda:s.syncs>=3)
            out,err=proc.communicate(timeout=5);assert proc.returncode==0 and s.lock is None,(out,err)
            print('protocol: --check exits without requesting a lock')
            return
        s.until(lambda:s.lock is not None)
        if denied:
            before=s.syncs;s.send(s.lock,1);s.until(lambda:s.finished and s.syncs>before)
            out,err=proc.communicate(timeout=5);assert proc.returncode!=0 and s.unlocks==0,(out,err)
            return
        s.until(lambda:len(s.frames)>=1);no_signal();surface=s.frames[0][0];s.focus(surface)
        # Valid fixture password entered before compositor confirms secure cover: ignored.
        s.key([20,18,31,20,28]);s.send(s.lock,0);s.locked=True
        count=len(s.frames);s.until(lambda:len(s.frames)>count);assert s.unlocks==0
        if o:assert o.recv(1)==b"L"
        if worker_loss:
            count=len(s.frames);s.key([32,18,30,32,28]);s.until(lambda:len(s.frames)>=count+2)
            assert proc.poll() is None and s.unlocks==0
            # Killing only this fixture must never issue an unlock request.
            proc.kill();proc.wait();assert s.unlocks==0
            print('protocol: auth worker loss kept locker alive; fixture crash issued no unlock')
            return
        s.hotplug();s.until(lambda:len({f[0] for f in s.frames})==2);assert s.requested_frames==0
        # Wrong password must render feedback without an unlock request.
        count=len(s.frames);s.key([17,28]);s.until(lambda:len(s.frames)>=count+3);assert s.unlocks==0
        no_signal()
        if motion:s.until(lambda:s.requested_frames>0)
        else:assert s.requested_frames==0
        # Hotplugged output is removed; primary remains focused and usable.
        before=s.syncs;s.send(s.registry_id,1,words(6));s.key([20,18,31,20,28]);s.until(lambda:s.unlocks==1 and s.syncs>before)
        # A roundtrip sync from the actual client must follow unlock.
        out,err=proc.communicate(timeout=5);assert proc.returncode==0,(out,err)
        if o:assert o.recv(1)==b"U"
        print('protocol: compositor-confirmed lock, 2x hotplug, pre-lock input ignored, rejection held lock, authenticated unlock + sync; motion',motion)
    finally:
        if proc.poll() is None:proc.kill();proc.wait()
        s.close();a.close()
        if o:o.close()

if __name__=='__main__':
    blood=pathlib.Path(sys.argv[1]).resolve()
    with tempfile.TemporaryDirectory() as d:
        root=pathlib.Path(d);(root/'sangui').mkdir();(root/'sangui/config.ini').write_text('[lockscreen]\nbackground=solid\nmotion=false\nidle_hide=false\n')
        exe=fixture(root,blood);run(exe,root,check=True);run(exe,root,True);run(exe,root);run(exe,root,observer=True);run(exe,root,worker_loss=True)
        (root/'sangui/config.ini').write_text('[lockscreen]\nbackground=solid\nmotion=true\nidle_hide=false\n');run(exe,root,motion=True)
