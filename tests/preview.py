#!/usr/bin/env python3
"""Exercise the Blood entry point and verify that the Cairo preview contains text.
The PNG decoder uses only Python's standard library. The final CLI fixtures require Blood; no desktop session or GPU.
"""
import collections
import os
import resource
import struct
import subprocess
import sys
import tempfile
import zlib
from pathlib import Path


def load_png(path):
    data = path.read_bytes()
    assert data[:8] == b'\x89PNG\r\n\x1a\n'
    offset = 8; compressed = bytearray()
    while offset < len(data):
        n, kind = struct.unpack_from('>I4s', data, offset)
        content = data[offset+8:offset+8+n]
        if kind == b'IHDR':
            w, h, depth, typ, c, f, interlace = struct.unpack('>IIBBBBB', content)
            assert depth==8 and typ in (2,6) and (c,f,interlace)==(0,0,0)
        if kind == b'IDAT': compressed.extend(content)
        offset += n+12
    stream = zlib.decompress(compressed)
    channels=4 if typ==6 else 3; stride=w*channels; prev=bytearray(stride); rows=[]
    for y in range(h):
        start = y*(stride+1); mode = stream[start]
        row = bytearray(stream[start+1:start+1+stride])
        for x in range(stride):
            a = row[x-channels] if x >= channels else 0; b = prev[x]; c = prev[x-channels] if x >= channels else 0
            if mode == 0: diff = 0
            elif mode == 1: diff = a
            elif mode == 2: diff = b
            elif mode == 3: diff = (a+b)//2
            elif mode == 4:
                p = a+b-c; pa,pb,pc = abs(p-a),abs(p-b),abs(p-c)
                diff = a if pa <= pb and pa <= pc else b if pb <= pc else c
            else: raise AssertionError(f'unknown PNG filter {mode}')
            row[x] = (row[x]+diff)&255
        rows.append(bytearray(v for i,v in enumerate(row) if channels==3 or i%4!=3)); prev = row
    return w, h, rows


def main():
    binary = Path(sys.argv[1]).resolve()
    env = dict(os.environ); env.pop('WAYLAND_DISPLAY', None)
    # A missing Wayland session must not silently launch an ordinary window.
    fail = subprocess.run([str(binary)], env=env, capture_output=True)
    assert fail.returncode == 2 and b'Wayland session is required' in fail.stderr
    with tempfile.TemporaryDirectory() as temp:
        env["XDG_CONFIG_HOME"]=str(Path(temp)/"config")
        png = Path(temp)/"preview.png"
        subprocess.run([str(binary), "--preview", str(png)], env=env, check=True)
        
        w,h,rows = load_png(png)
        assert (w,h) == (1920,40)
        bg=(17,19,27); accent=(244,143,164)
        def pixel(x,y): return tuple(rows[y][3*x:3*x+3])
        assert pixel(0,0)==(60,64,82)
        assert pixel(60,9)==accent
        assert sum(pixel(x,y)!=bg for y in range(8,28) for x in range(1800,1919))>20
        # A controlled XDG application directory: real GIO catalog, not production user data.
        data=Path(temp)/"data"; apps=data/"applications"; apps.mkdir(parents=True)
        for name,extra in [("Telegram",""),("Blender",""),("Hidden App","NoDisplay=true\n")]:
            (apps/(name+".desktop")).write_text("[Desktop Entry]\nType=Application\nName="+name+"\nExec=/bin/true\n"+extra)
        env.update(XDG_DATA_HOME=str(data),XDG_DATA_DIRS=str(data))
        def render(args,name,size):
            target=Path(temp)/name
            subprocess.run([str(binary),*args,str(target)],env=env,check=True)
            w,h,rows=load_png(target);assert (w,h)==size
            return rows
        all_apps=render(["--preview-menu"],"all.png",(620,620))
        latin=render(["--preview-menu-search","tel"],"latin.png",(620,620))
        russian=render(["--preview-menu-search","еуд"],"russian.png",(620,620))
        translit=render(["--preview-menu-search","телеграм"],"translit.png",(620,620))
        assert translit[62:110]==latin[62:110], "Russian transliteration must match English Telegram"
        none=render(["--preview-menu-search","impossible-match"],"none.png",(620,620))
        assert latin[62:110]==russian[62:110]
        assert latin[62:110]!=none[62:110]
        assert all_apps[62:110]!=latin[62:110]
        (apps/"russian-browser.desktop").write_text("[Desktop Entry]\nType=Application\nName=Браузер\nExec=/bin/true\n")
        cyr=render(["--preview-menu-search","браузер"],"cyr.png",(620,620))
        rom=render(["--preview-menu-search","brauzer"],"rom.png",(620,620))
        assert cyr[62:110]==rom[62:110], "Latin transliteration must match Cyrillic app names"
        render(["--preview-surface","start","2"],"start2.png",(1240,1240))
        render(["--preview-panel","1280","1"],"bar-compact.png",(1280,40))
        render(["--preview-panel","1920","2"],"bar2.png",(3840,80))
        for n in (0,1,5):
            rr=render(["--preview-panel","1920","1",str(n)],f"tasks-{n}.png",(1920,40))
            dock_width=40+2+40+(2+40*n+2*(n-1) if n else 0)
            x=(1920-dock_width)//2+8
            assert any(tuple(rr[y][3*z:3*z+3])==accent for y in range(10,30) for z in range(x,x+24)), (n,x)
        render(["--preview-panel","800","1","42"],"many.png",(800,40))
        target=Path(temp)/"tray2.png";subprocess.run([str(binary),"--preview-surface","tray","2",str(target)],env=env,check=True)
        w,h,_=load_png(target);assert 352<=w<=800 and h==352,(w,h)
        render(["--preview-hover-fallback"],"hover-fallback.png",(300,72))
        overview=render(["--preview-overview"],"workspace-overview.png",(1040,640))
        assert overview[100]!=overview[500], "overview must paint real workspace cards"
        shortcuts=render(["--preview-shortcuts"],"shortcuts.png",(840,600))
        filtered=render(["--preview-shortcuts-search","super+shift"],"shortcuts-filtered.png",(840,600))
        missing=render(["--preview-shortcuts-search","private-command"],"shortcuts-redacted.png",(840,600))
        empty=render(["--preview-shortcuts-search","no matching synthetic shortcut"],"shortcuts-empty.png",(840,600))
        assert shortcuts[90:560]!=filtered[90:560], "shortcut filtering must change rendered rows"
        assert missing[130:540]==empty[130:540], "raw exec arguments must not be searchable"

        for scale in (1,2):
            rec=render(["--preview-recording","setup",str(scale)],f"recording-setup-{scale}.png",(540*scale,410*scale))
            empty_rec=render(["--preview-recording","empty",str(scale)],f"recording-empty-{scale}.png",(540*scale,410*scale))
            active=render(["--preview-recording","active",str(scale)],f"recording-active-{scale}.png",(500*scale,160*scale))
            review=render(["--preview-recording","review",str(scale)],f"recording-review-{scale}.png",(500*scale,160*scale))
            error=render(["--preview-recording","error",str(scale)],f"recording-error-{scale}.png",(500*scale,160*scale))
            options=render(["--preview-recording","dropdown",str(scale)],f"recording-options-{scale}.png",(540*scale,410*scale))
            selected=render(["--preview-recording","selected",str(scale)],f"recording-selected-{scale}.png",(540*scale,410*scale))
            narrow=render(["--preview-recording","active-mic-compact",str(scale)],f"recording-compact-{scale}.png",(280*scale,160*scale))
            assert rec!=empty_rec and active!=review and review!=error and options!=rec and selected!=rec and len(narrow)>0, "recording control states must render differently"
        for scale in (1,2):
            multi=render(["--preview-display","multi",str(scale)],f"display-multi-{scale}.png",(720*scale,461*scale))
            single=render(["--preview-display","single",str(scale)],f"display-single-{scale}.png",(720*scale,461*scale))
            external=render(["--preview-display","external",str(scale)],f"display-external-{scale}.png",(720*scale,434*scale))
            disabled=render(["--preview-display","disabled",str(scale)],f"display-disabled-{scale}.png",(720*scale,380*scale))
            empty=render(["--preview-display","empty",str(scale)],f"display-empty-{scale}.png",(720*scale,164*scale))
            absent=render(["--preview-display","unavailable",str(scale)],f"display-unavailable-{scale}.png",(720*scale,164*scale))
            assert multi!=single and multi!=external and empty!=absent and disabled!=external, "display inspector native states must render differently"
            pointers=render(["--preview-input","pointers",str(scale)],f"input-pointers-{scale}.png",(680*scale,460*scale))
            touchpad=render(["--preview-input","touchpad",str(scale)],f"input-touchpad-{scale}.png",(680*scale,350*scale))
            keyboards=render(["--preview-input","keyboards",str(scale)],f"input-keyboards-{scale}.png",(680*scale,496*scale))
            partial=render(["--preview-input","partial",str(scale)],f"input-partial-{scale}.png",(680*scale,350*scale))
            empty_input=render(["--preview-input","empty",str(scale)],f"input-empty-{scale}.png",(680*scale,350*scale))
            absent=render(["--preview-input","unavailable",str(scale)],f"input-unavailable-{scale}.png",(680*scale,164*scale))
            assert pointers!=keyboards and touchpad!=partial and empty_input!=touchpad and empty_input!=absent, "input inspector states must render differently"
            compact=render(["--preview-input","compact",str(scale)],f"input-compact-{scale}.png",(320*scale,280*scale))
            tiny=render(["--preview-input","tiny",str(scale)],f"input-tiny-{scale}.png",(220*scale,150*scale))
            assert compact!=tiny
        # Controlled config must affect actual native rendering.
        root=Path(env["XDG_CONFIG_HOME"])/"sangui";root.mkdir(parents=True)
        (root/"config.ini").write_text("[appearance]\ntheme=Paper\n[panel]\nmodules=start;clock;settings;\n[folders]\nWork=Telegram.desktop;\n")
        configured=render(["--preview-menu"],"configured.png",(620,620))
        assert configured[150]!=all_apps[150], "theme and folders must affect real pixels"
        render(["--preview-settings"],"settings.png",(600,620))
        render(["--preview-settings-window"],"settings-window.png",(900,680))
        marker=Path(temp)/"executed"
        render(["--preview-runner",">touch "+str(marker)],"runner.png",(580,110))
        assert not marker.exists()
        print(f"PASS: actual CPU panel, XDG search/grid, Russian-layout fallback, theme/folder configuration, constructor and safe runner preview; integer scale 1× and 2×")



if __name__ == '__main__':
    main()
    subprocess.run([Path(__file__).with_name("blood_cli_fixtures.sh"), sys.argv[1]], check=True)
    subprocess.run([sys.executable, Path(__file__).with_name("displays_embedded_visual.py"), sys.argv[1]], check=True)
    subprocess.run([sys.executable, Path(__file__).with_name("input_embedded_visual.py"), sys.argv[1]], check=True)

    subprocess.run([sys.executable, Path(__file__).with_name("places_icons.py"), sys.argv[1]], check=True)

    subprocess.run([sys.executable, Path(__file__).with_name("designer_scroll.py"), sys.argv[1]], check=True)
