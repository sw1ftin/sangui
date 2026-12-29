#!/usr/bin/env python3
from pathlib import Path
from PIL import Image,ImageChops
import os,subprocess,sys,tempfile
binary=Path(sys.argv[1]).resolve()
with tempfile.TemporaryDirectory() as d:
    root=Path(d);apps=root/"data"/"applications";apps.mkdir(parents=True)
    for i in range(3):
        (apps/f"fixture-{i}.desktop").write_text(f"[Desktop Entry]\nType=Application\nName=Fixture {i}\nExec=/bin/true\n")
    env=dict(os.environ,XDG_CONFIG_HOME=str(root/"config"),XDG_DATA_HOME=str(root/"data"),XDG_DATA_DIRS=str(root/"data"))
    cfg=root/"config"/"sangui";cfg.mkdir(parents=True)
    for position in ("center","bottom","top"):
        bottom=position=="bottom"
        (cfg/"config.ini").write_text("[runner]\nposition="+position+"\n")
        for scale in (1,2):
            out=root/"empty.png"
            subprocess.run([binary,"--preview-surface","runner",str(scale),out],env=env,check=True)
            assert Image.open(out).size==(580*scale,60*scale)
            frames=[]
            for ms in (0,20,50,80,120):
                out=root/f"frame-{ms}.png"
                subprocess.run([binary,"--preview-runner-frame",str(scale),str(ms),"fixture",out],env=env,check=True)
                im=Image.open(out).convert("RGBA");assert im.size==(580*scale,362*scale);frames.append(im)
            a,b,_,_,c=frames
            # Same input position throughout the expansion; fully transparent unrevealed area.
            y=(362-60)*scale if bottom else 0
            field=(16*scale,y+6*scale,560*scale,y+52*scale)
            assert all(ImageChops.difference(a.crop(field).convert("RGB"),frame.crop(field).convert("RGB")).getbbox() is None for frame in frames)
            edge=362-184 if bottom else 184
            assert a.getpixel((290*scale,edge*scale))[3]==0
            assert c.getpixel((290*scale,edge*scale))[3]>200
            assert ImageChops.difference(a,b).getbbox() is not None
            out=root/"context.png"
            subprocess.run([binary,"--preview-runner-context",str(scale),"fixture",out],env=env,check=True)
            ctx=Image.open(out).convert("RGBA")
            assert ctx.size==(580*scale,362*scale)
            # Foreground pixels extend past the list's painted material without changing the layer size.
            cy=140 if bottom else 220
            assert ctx.getpixel((400*scale,cy*scale))[3]==255
    for i in range(12):
        (apps/f"scrollapp-{i}.desktop").write_text(f"[Desktop Entry]\nType=Application\nName=ScrollApp {i:02}\nExec=/bin/true\n")
    for position in ("center","bottom","top"):
        (cfg/"config.ini").write_text("[runner]\nposition="+position+"\n")
        for scale in (1,2):
            a,b=root/"scroll-before.png",root/"scroll-after.png"
            subprocess.run([binary,"--runner-scroll-fixture",str(scale),a,b],env=env,check=True)
            before=Image.open(a).convert("RGBA");after=Image.open(b).convert("RGBA")
            field=(0,302*scale,580*scale,362*scale) if position=="bottom" else (0,0,580*scale,60*scale)
            assert ImageChops.difference(before.crop(field),after.crop(field)).convert("RGB").getbbox() is None
            assert ImageChops.difference(before,after).convert("RGB").getbbox() is not None
            subprocess.run([binary,"--runner-key-reveal-fixture",str(scale)],env=env,check=True)
print("PASS: actual input-only runner, same field pixels during 120ms reveal, centered, top and bottom, 1×/2×")
