#!/usr/bin/env python3
"""Check real panel clock redraw only for visible seconds on isolated Wayland."""
from clipboard_integration import ClipboardServer, until
from pathlib import Path
import os, socket, subprocess, sys, tempfile, threading, time

def main():
    binary=Path(sys.argv[1]).resolve()
    with tempfile.TemporaryDirectory(prefix="sangui-clock-wire-") as tmp, socket.socket(socket.AF_UNIX) as listener:
        listener.bind(str(Path(tmp)/"wayland-fixture"));listener.listen(5);listener.settimeout(8)
        env=dict(os.environ,XDG_RUNTIME_DIR=tmp,XDG_CONFIG_HOME=tmp,WAYLAND_DISPLAY="wayland-fixture",XDG_DATA_HOME=tmp,XDG_DATA_DIRS=tmp)
        for key in ("WAYLAND_SOCKET","NIRI_SOCKET","HYPRLAND_INSTANCE_SIGNATURE","DBUS_SESSION_BUS_ADDRESS"):env.pop(key,None)
        config=Path(tmp)/"sangui"/"config.ini";config.parent.mkdir()
        def write(seconds):
            config.write_text(f"[clock]\nseconds={str(seconds).lower()}\n[wallpaper]\nmanaged=false\n[notifications]\nenabled=false\n")
        write(False)
        proc=subprocess.Popen([binary],env=env,stdout=subprocess.PIPE,stderr=subprocess.PIPE)
        servers=[]
        def accept():
            conn,_=listener.accept();s=ClipboardServer(conn);servers.append(s);threading.Thread(target=s.serve,daemon=True).start();return s
        def command(name):subprocess.run([binary,name],env=env,check=True,timeout=5)
        def stable_minute():
            sec=time.localtime().tm_sec
            if sec>54:time.sleep(61-sec)
        try:
            root=accept();panel=accept()
            until(lambda:panel.frames,servers)
            stable_minute();time.sleep(.2)
            n=len(panel.frames);old=panel.frames[-1][4]
            time.sleep(2.2);assert all(f[4]==old for f in panel.frames[n:]),"disabled seconds changed pixels within minute"
            write(True);command("reload")
            until(lambda:len(panel.frames)>n and panel.frames[-1][4]!=old,servers)
            n=len(panel.frames);start=panel.frames[-1][4]
            time.sleep(2.5)
            assert len({start,*(f[4] for f in panel.frames[n:])})>=3,"seconds require actual changing panel pixels"
            n=len(panel.frames);write(False);command("reload")
            until(lambda:len(panel.frames)>n,servers)
            stable_minute();time.sleep(.2);n=len(panel.frames);old=panel.frames[-1][4]
            time.sleep(2.2);assert all(f[4]==old for f in panel.frames[n:]),"disabled seconds kept changing pixels"
            command("stop");out,err=proc.communicate(timeout=5);assert proc.returncode==0,(out,err)
            print("PASS: real daemon seconds redraw changes panel pixels only with seconds enabled")
        finally:
            if proc.poll() is None:proc.kill();proc.wait()
if __name__=="__main__":main()
