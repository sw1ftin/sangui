#!/usr/bin/env python3
"""Actual daemon on a private Wayland mock: palette frames must not repaint bitmap wallpaper."""
from clipboard_integration import ClipboardServer, until, words, read_string
from pathlib import Path
import os, socket, struct, subprocess, sys, tempfile, threading, time, zlib

class Display(ClipboardServer):
    def request(self, oid, opcode, payload):
        kind=self.objects[oid]
        if kind=='zwlr_layer_shell_v1' and opcode==0:
            self.layer,surface,_,layer=struct.unpack_from('=IIII',payload)
            name,_=read_string(payload,16)
            assert surface==self.surface
            self.wallpaper=name=='sangui-wallpaper'
            assert layer==(0 if self.wallpaper else 2)
            self.objects[self.layer]='layer'
            return
        if kind=='wl_surface' and opcode==6 and not self.pending_buffer and not self.frames and getattr(self,'wallpaper',False):
            assert self.layer_props[0]==(0,0) and self.layer_props[1]==(15,)
            self.logical=(640,360)
            if self.output:self.send(self.surface,0,words(self.output))
            self.serial+=1;self.send(self.layer,0,words(self.serial,*self.logical))
            return
        super().request(oid,opcode,payload)

def main():
    binary=Path(sys.argv[1]).resolve()
    with tempfile.TemporaryDirectory(prefix='sangui-palette-wire-') as tmp, socket.socket(socket.AF_UNIX) as listener:
        listener.bind(str(Path(tmp)/'wayland-fixture'));listener.listen(5);listener.settimeout(8)
        env=dict(os.environ,XDG_RUNTIME_DIR=tmp,XDG_CONFIG_HOME=tmp,WAYLAND_DISPLAY='wayland-fixture',XDG_DATA_HOME=tmp,XDG_DATA_DIRS=tmp)
        for key in ('WAYLAND_SOCKET','NIRI_SOCKET','HYPRLAND_INSTANCE_SIGNATURE','DBUS_SESSION_BUS_ADDRESS'):env.pop(key,None)
        config=Path(tmp)/'sangui'/'config.ini';config.parent.mkdir()
        def write(theme,wallpaper,export=False):
            config.write_text(f'[appearance]\ntheme={theme}\n[wallpaper]\nmanaged=true\nselected={wallpaper}\n[notifications]\nenabled=false\n[animations]\npalette-duration=220\n[theme_export]\ngtk={str(export).lower()}\nkitty={str(export).lower()}\nghostty={str(export).lower()}\nhyprtoolkit={str(export).lower()}\n')
        generated=config.parent/'generated'
        app_files=[generated/'gtk-colors.css',generated/'kitty-colors.conf',generated/'ghostty-colors.conf',generated/'hyprtoolkit.conf']
        def app_snapshot():
            return [(p.stat().st_ino,p.stat().st_mtime_ns,p.read_bytes()) for p in app_files]
        def image(name, rgb):
            path=Path(tmp)/name
            def chunk(kind,data):return struct.pack('>I',len(data))+kind+data+struct.pack('>I',zlib.crc32(kind+data)&0xffffffff)
            pixels=(b'\x00'+bytes(rgb)*32)*32
            path.write_bytes(b'\x89PNG\r\n\x1a\n'+chunk(b'IHDR',struct.pack('>IIBBBBB',32,32,8,2,0,0,0))+chunk(b'IDAT',zlib.compress(pixels))+chunk(b'IEND',b''))
            return path
        first=image('first.png',(45,60,90));second=image('second.png',(100,55,30))
        write('Sangui',first)
        proc=subprocess.Popen([binary],env=env,stdout=subprocess.PIPE,stderr=subprocess.PIPE)
        servers=[]
        def accept():
            conn,_=listener.accept();s=Display(conn);servers.append(s);threading.Thread(target=s.serve,daemon=True).start();return s
        def command(name):subprocess.run([binary,name],env=env,check=True,timeout=5)
        try:
            root=accept();panel=accept();wallpaper=accept()
            until(lambda:panel.frames and wallpaper.frames,servers)
            assert not root.frames and not panel.wallpaper and wallpaper.wallpaper
            time.sleep(.15)
            assert not generated.exists(),'application color export must default off'
            n=len(wallpaper.frames);panel_n=len(panel.frames);old=panel.frames[-1][4];old_wall=wallpaper.frames[-1][4]
            write('Tundra',first,True);command('reload')
            until(lambda:all(p.is_file() for p in app_files),servers)
            exported=app_snapshot()
            assert {p.name for p in generated.iterdir()}=={p.name for p in app_files}
            check=Path(tmp)/'expected';(check/'sangui').mkdir(parents=True)
            (check/'sangui'/'config.ini').write_text('[appearance]\ntheme=Tundra\n')
            subprocess.run([binary,'theme','export-apps','all'],env=dict(env,XDG_CONFIG_HOME=str(check)),check=True,timeout=5)
            assert [v[2] for v in exported]==[(check/'sangui'/'generated'/p.name).read_bytes() for p in app_files]
            until(lambda:len(panel.frames)>panel_n+1 and panel.frames[-1][4]!=old,servers)
            time.sleep(.40)
            assert len(panel.frames)>panel_n+1,'palette must actually animate the panel'
            # Config reload bumps the existing wallpaper revision once. Valid bitmap frames
            # are identical; no repeated decode/attach during each subsequent color sample.
            assert len(wallpaper.frames)==n+1,(n,len(wallpaper.frames))
            assert wallpaper.frames[-1][4]==old_wall
            assert app_snapshot()==exported,'transition frames must not rewrite app palette'
            n=len(wallpaper.frames);write('Tundra',second,True);command('reload')
            until(lambda:len(wallpaper.frames)>n,servers);time.sleep(.30)
            assert len(wallpaper.frames)==n+1 and wallpaper.frames[-1][4]!=old_wall
            assert app_snapshot()==exported,'identical semantic target must not rewrite files'
            n=len(panel.frames);write('Paper',second,False);command('reload')
            until(lambda:len(panel.frames)>n,servers);time.sleep(.35)
            assert app_snapshot()==exported,'disabling app exports must not rewrite/delete existing output'

            command('stop');out,err=proc.communicate(timeout=5);assert proc.returncode==0,(out,err)
            print('PASS: real daemon wallpaper/palette transitions and default-off, target-only app theme exports')
        finally:
            if proc.poll() is None:proc.kill();proc.wait()

if __name__=='__main__':main()
