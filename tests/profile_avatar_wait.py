#!/usr/bin/env python3
"""Private socketpair compositor: real multi-host wait, no user session."""
from mock_wayland import Server, words
from pathlib import Path
from PIL import Image
import os, socket, struct, subprocess, sys, tempfile, time, shutil

class AvatarServer(Server):
    def request(self, oid, op, payload):
        kind=self.objects[oid]
        if kind=='zwlr_layer_shell_v1' and op==0:
            self.layer,surface,_,layer=struct.unpack_from('=IIII',payload)
            assert surface==self.surface and layer==2
            self.objects[self.layer]='layer';return
        if kind=='wl_surface' and op==6 and not self.frames and not self.pending_buffer:
            assert self.layer_props[0]==(620,160)
            self.serial+=1;self.send(self.layer,0,words(self.serial,620,160));return
        if kind=='wl_surface' and op==6 and self.pending_buffer:
            super().request(oid,op,payload);self.send(self.frames[-1][0],0);return
        if kind=='wl_surface' and op==3:
            raise AssertionError('avatar must use a bounded timer, not continuous frame callbacks')
        super().request(oid,op,payload)

def scenario(binary,root,kind,source=''):
    a,b=socket.socketpair();env=dict(os.environ,XDG_CONFIG_HOME=str(root),WAYLAND_SOCKET=str(b.fileno()))
    for key in ('WAYLAND_DISPLAY','NIRI_SOCKET','HYPRLAND_INSTANCE_SIGNATURE','DBUS_SESSION_BUS_ADDRESS'):env.pop(key,None)
    proc=subprocess.Popen([binary,'--profile-wait-fixture',str(kind),str(source)],env=env,pass_fds=(b.fileno(),),stdout=subprocess.PIPE,stderr=subprocess.PIPE);b.close();server=AvatarServer(a)
    try:
        try:
            while True:server.pump(time.monotonic()+8)
        except (BrokenPipeError,ConnectionResetError):pass
        except AssertionError as e:
            if str(e)!='client disconnected unexpectedly':raise
        out,err=proc.communicate(timeout=3);assert proc.returncode==0,(out,err,len(server.frames))
        colors=[]
        for _,w,h,stride,pixels,_ in server.frames:
            assert (w,h)==(620,160)
            i=64*stride+64*4;colors.append(pixels[i:i+3])
        if kind==0:
            assert b'\x00\x00\xff' in colors and b'\x00\xff\x00' in colors, colors
            assert colors[-1] not in (b'\x00\x00\xff',b'\x00\xff\x00'),colors
            assert 3<=len(colors)<=7,colors
        elif kind==1:
            assert colors[0]==b'\x00\x00\xff' and len(colors)==2,colors
        else:
            assert 'avatar_animated=true' in (root/'sangui/config.ini').read_text()
            assert len(list((root/'sangui/avatars').glob('avatar-motion-*.png')))==1
    finally:
        if proc.poll() is None:proc.kill();proc.wait()
        server.close();a.close()

with tempfile.TemporaryDirectory() as d:
    root=Path(d);cfg=root/'sangui';cfg.mkdir();atlas=root/'atlas.png';image=Image.new('RGB',(576,384))
    for i in range(24):image.paste((255,0,0) if i%2==0 else (0,255,0),((i%6)*96,(i//6)*96,(i%6+1)*96,(i//6+1)*96))
    image.save(atlas)
    binary=Path(sys.argv[1]).resolve();config=cfg/'config.ini'
    for kind,scheme in ((0,'expressive'),(1,'reduced')):
        config.write_text(f'[profile]\navatar_path={atlas}\navatar_animated=true\n[animations]\nscheme={scheme}\n');scenario(binary,root,kind)
    if shutil.which('ffmpeg'):
        source=root/'fixture.gif';subprocess.run(['ffmpeg','-hide_banner','-loglevel','error','-nostdin','-f','lavfi','-i','testsrc=size=96x96:rate=12','-t','1','-c:v','gif','-y',source],check=True,stdin=subprocess.DEVNULL)
        config.write_text('[animations]\nscheme=expressive\n');scenario(binary,root,2,source)
print('PASS: actual shell multi-host wait, visible 12fps atlas updates, reduced/hidden idle'+(', async import completion' if shutil.which('ffmpeg') else ', optional FFmpeg import skipped'))
