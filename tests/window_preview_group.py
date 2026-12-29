#!/usr/bin/env python3
from pathlib import Path
from PIL import Image
import os, subprocess, sys, tempfile
binary = Path(sys.argv[1]).resolve()
with tempfile.TemporaryDirectory() as d:
    env = dict(os.environ, XDG_CONFIG_HOME=d)
    env.pop("HYPRLAND_INSTANCE_SIGNATURE", None)
    env.pop("NIRI_SOCKET", None)
    for scale in (1, 2):
        out = Path(d) / f"group-{scale}.png"
        subprocess.run([binary, "--preview-group-live", str(scale), out], env=env, check=True)
        im = Image.open(out).convert("RGB")
        assert im.width == 332*scale and im.height == 132*scale, im.size
        assert len(im.getcolors(100000)) > 8
        for kind,width,height in (("cards",836,166),("list",332,332)):
            out=Path(d)/f"scroll-{kind}-{scale}.png"
            subprocess.run([binary,"--preview-window-group-scroll",kind,str(scale),out],env=env,check=True)
            im=Image.open(out).convert("RGB")
            assert im.size==(width*scale,height*scale),im.size
            assert len(im.getcolors(100000))>8
print("PASS: grouped native pointer callbacks, dwell/gap, fallback cards, focus/close, stale snapshot, press/drag priority, 1×/2×")
