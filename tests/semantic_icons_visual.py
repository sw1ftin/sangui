#!/usr/bin/env python3
"""Verify live compiled shell uses configured role masks, not only settings previews."""
from pathlib import Path
from PIL import Image, ImageChops, ImageDraw
import os, subprocess, sys, tempfile

binary = Path(sys.argv[1]).resolve()
with tempfile.TemporaryDirectory() as d:
    root = Path(d); cfg = root/'config'/'sangui'; cfg.mkdir(parents=True, mode=0o700)
    data = root/'data'; data.mkdir(); state = root/'state'; state.mkdir()
    slot = cfg/'semantic-icon-assets'; slot.mkdir(mode=0o700)
    image = Image.new('RGBA',(32,32),(0,0,0,0)); ImageDraw.Draw(image).rectangle((5,5,26,26),fill=(0,0,0,255)); image.save(slot/'volume.png')
    env = dict(os.environ, XDG_CONFIG_HOME=str(cfg.parent), XDG_DATA_HOME=str(data), XDG_DATA_DIRS=str(data), XDG_STATE_HOME=str(state), HOME=d)
    env.pop('WAYLAND_DISPLAY',None)
    def configure(pack, rows=''):
        (cfg/'semantic-icons.tsv').write_text(f'SANGUI-ICONS\t1\t{pack}\n'+rows)
    def render(args):
        output=root/'render.png';subprocess.run([str(binary),*map(str,args),str(output)],env=env,check=True)
        return Image.open(output).convert('RGB')
    for theme in ('Sangui','Paper'):
        (cfg/'config.ini').write_text(f'[appearance]\ntheme={theme}\n')
        for scale in (1,2):
            args=['--preview-settings-tab',18,0,scale,900]
            configure('rail');rail=render(args)
            configure('gear');gear=render(args)
            configure('gear','settings\trail:settings\n');override=render(args)
            box=tuple(v*scale for v in (18,18,44,45))
            assert ImageChops.difference(rail.crop(box),gear.crop(box)).getbbox(), 'live Settings logo did not change with pack'
            assert not ImageChops.difference(rail.crop(box),override.crop(box)).getbbox(), 'explicit role override did not survive pack switch'
            assert rail.size==(900*scale,680*scale)
            drop=render(['--preview-settings-tab',18,9043,scale,900]);assert drop.size==rail.size
        configure('rail');default=render(['--preview-control-center',5])
        configure('rail','volume\tlocal:volume\n');custom=render(['--preview-control-center',5])
        box=(15,14,37,36)
        assert ImageChops.difference(default.crop(box),custom.crop(box)).getbbox(), 'custom role did not change real control center glyph'
print('PASS: real Settings mark follows pack and per-role override at 1×/2× dark/light; local PNG changes actual Control Center glyph')
