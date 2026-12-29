"""Native Blood/Cairo fixture routes, no live control services or writes to user config."""
import os
import io
from PIL import Image, ImageChops
import pathlib
import struct
import subprocess
import sys
import tempfile

exe = pathlib.Path(sys.argv[1]).resolve()
with tempfile.TemporaryDirectory() as d:
    root = pathlib.Path(d)
    env = {**os.environ, "XDG_CONFIG_HOME": str(root), "WAYLAND_DISPLAY": "none"}
    def render(args, name, size):
        out = root / name
        subprocess.run([exe, *args, out], env=env, check=True, timeout=10)
        data = out.read_bytes()
        assert data[:8] == b"\x89PNG\r\n\x1a\n" and struct.unpack(">II", data[16:24]) == size
        return data
    render(["--preview-control-strip"], "strip.png", (214,40))
    render(["--preview-control-osd"], "osd.png", (300,70))
    before = render(["--preview-control-center","8"], "wifi.png", (300,112))
    after = render(["--control-pointer-fixture","0"], "left-click.png", (300,112))
    assert before != after, "valid press/release did not change fixture UI"
    baseline=Image.open(io.BytesIO(before)).convert("RGB")
    for scenario in range(1,5):
        frame=render(["--control-pointer-fixture",str(scenario)],f"rejected-{scenario}.png",(300,112))
        bounds=ImageChops.difference(baseline,Image.open(io.BytesIO(frame)).convert("RGB")).getbbox()
        # Rejected actions may still show genuine hover, never a changed device state.
        if scenario==4: assert bounds is None
        else: assert bounds is not None and bounds[0]>=16 and bounds[1]>=57 and bounds[2]<=284 and bounds[3]<=89,bounds
    for kind,height in [(0,168),(4,112),(5,160),(7,112),(9,112)]:
        render(["--preview-control-center", str(kind)], f"control-{kind}.png", (300,height))
    mixer = [render(["--preview-audio-mixer",str(i)],f"mixer-{i}.png",((324,344) if i==0 else (324,304))) for i in range(3)]
    assert len(set(mixer))==3
    # Both actual UI layouts, content-dependent dimensions and bounded small monitor.
    for style, dims in [(0,[(264,208),(264,344),(264,344),(398,344),(398,354)]),(1,[(324,208),(324,224),(324,264),(324,384),(324,600)])]:
        for count,size in zip((0,1,2,5,20),dims):
            render(["--preview-mixer-layout","0",str(style),str(count),"1920","1080","1"],f"mixer-{style}-{count}.png",size)
    fallback=render(["--preview-mixer-layout","0","0","20","320","280","1"],"mixer-small-desk.png",(296,256))
    assert fallback==render(["--preview-mixer-layout","0","1","20","320","280","1"],"mixer-small-rack-1x.png",(296,256))
    render(["--preview-mixer-layout","0","1","20","320","280","2"],"mixer-small-rack.png",(592,512))
    # Scroll by a fractional row/channel and preserve the window and fixed header.
    for style, size in [(0,(398,354)),(1,(324,600))]:
        start = render(["--preview-mixer-scroll","0",str(style),"20","1920","1080","1","0"],f"scroll-{style}-start.png",size)
        partial = render(["--preview-mixer-scroll","0",str(style),"20","1920","1080","1","19"],f"scroll-{style}-partial.png",size)
        tail = render(["--preview-mixer-scroll","0",str(style),"20","1920","1080","1","9999"],f"scroll-{style}-tail.png",size)
        images = [Image.open(io.BytesIO(data)).convert("RGB") for data in (start,partial,tail)]
        assert len({data for data in (start,partial,tail)}) == 3
        assert all(ImageChops.difference(images[0].crop((0,0,size[0],80)),im.crop((0,0,size[0],80))).getbbox() is None for im in images[1:])
        subprocess.run([exe,"--mixer-scroll-fixture",str(style)],env=env,check=True,timeout=10)
    render(["--mixer-geometry-fixture"],"mixer-geometry.png",(324,264))
    # Default inner mixer motion is expressive even though opening effects are off.
    subprocess.run([exe, "--mixer-motion-settings-fixture", "0"], env=env, check=True, timeout=10)
    for i, scheme in enumerate(("expressive", "standard", "reduced", "off", "expressive")):
        config = root / f"motion-{i}" / "sangui"
        config.mkdir(parents=True)
        (config / "config.ini").write_text(f"[animations]\nscheme={scheme}\n" + ("hover-style=none\n" if i == 4 else ""))
        subprocess.run([exe, "--mixer-motion-settings-fixture", str(3 if i == 4 else i)], env={**env, "XDG_CONFIG_HOME":str(config.parent)}, check=True, timeout=10)
    connections = [render(["--preview-connections",str(i)],f"connections-{i}.png",(300,360)) for i in range(2)]
    assert len(set(connections))==2
    subprocess.run([exe, "--pulse-gesture-fixture"], env=env, check=True, timeout=10)
    def pulse(kind, scenario, scale, work_w=1920, work_h=1080):
        out = root / f"pulse-{kind}-{scenario}-{scale}-{work_h}.png"
        subprocess.run([exe, f"--preview-pulse-{kind}", str(scenario), str(scale), str(work_w), str(work_h), out], env=env, check=True, timeout=10)
        im = Image.open(out).convert("RGB")
        assert 220 <= im.width // scale <= min(324, work_w - 24)
        assert 100 <= im.height // scale <= min(560, work_h - 24)
        return im.size
    for kind, count in [("network", 9), ("power", 4)]:
        for i in range(count):
            one = pulse(kind, i, 1)
            two = pulse(kind, i, 2)
            assert two == (one[0] * 2, one[1] * 2)
    pulse("network",2,2,320,280)
    pulse("power",0,2,320,280)
    subprocess.run([exe, "--brightness-gesture-fixture"], env=env, check=True, timeout=10)
    for scenario in range(7):
        sizes=[]
        for scale in (1,2):
            out=root/f"brightness-{scenario}-{scale}.png"
            subprocess.run([exe,"--preview-brightness",str(scenario),str(scale),"1920","1080",out],env=env,check=True,timeout=10)
            sizes.append(Image.open(out).size)
        assert sizes[1]==(2*sizes[0][0],2*sizes[0][1])
    out=root/"brightness-compact.png"
    subprocess.run([exe,"--preview-brightness","3","2","320","280",out],env=env,check=True,timeout=10)
    assert Image.open(out).width<=592 and Image.open(out).height<=512
    assert not (root/"sangui"/"config.ini").exists(), "fixture saved a real configuration"
print("native controls: all compact views, independent OSD, genuine press/release, rejected wrong/right/unpaired/leave gestures")
