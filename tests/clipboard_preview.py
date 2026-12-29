#!/usr/bin/env python3
"""Check actual root clipboard renderer at logical and HiDPI/narrow sizes."""
import os
import subprocess
import sys
import tempfile
from pathlib import Path
from preview import load_png

def main():
    binary = Path(sys.argv[1]).resolve()
    with tempfile.TemporaryDirectory(prefix="sangui-clipboard-preview-") as temp:
        env = dict(os.environ, XDG_CONFIG_HOME=temp)
        for k in ("WAYLAND_DISPLAY", "WAYLAND_SOCKET", "DBUS_SESSION_BUS_ADDRESS"):
            env.pop(k, None)
        for width, scale in ((320,1),(320,2),(260,1)):
            path = Path(temp)/f"clip-{width}-{scale}.png"
            subprocess.run([str(binary),"--preview-clipboard-size",str(width),str(scale),str(path)],env=env,check=True)
            w,h,rows = load_png(path)
            assert (w,h)==(width*scale,300*scale)
            def pixel(x,y):
                return tuple(rows[y*scale][x*scale*3:x*scale*3+3])
            # Rounded first card's corner is background; its center is raised.
            assert pixel(8,74)==pixel(1,70)
            assert pixel(width//2,108)!=pixel(1,70)
            # Rounded three controls and text must be inside image bounds.
            assert any(pixel(x,18)!=pixel(1,70) for x in range(width-74,width-10))
            # The pinned head's interior is filled with the default accent.
            assert pixel(width-52,90)==(244,143,164)
            # Its ordinary outline counterpart has a different interior.
            assert pixel(width-52,130)!=pixel(width-52,90)
            # Automatic fixture PNG is visible without pressing a preview action.
            assert any(pixel(x,y)==(232,121,121) for y in range(154,190) for x in range(12,44))
        path=Path(temp)/"disabled.png"
        subprocess.run([str(binary),"--preview-clipboard-disabled",str(path)],env=env,check=True)
        assert load_png(path)[:2]==(320,300)
        print("PASS: actual clipboard root preview 1×/2×/narrow and disabled state")
if __name__=="__main__":
    main()
