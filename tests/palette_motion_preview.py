#!/usr/bin/env python3
"""A held panel and held Start surface share each palette sample; endpoints match stable renders."""
from pathlib import Path
import os, subprocess, sys, tempfile

def check_palette_motion(binary):
    binary=Path(binary).resolve()
    with tempfile.TemporaryDirectory() as tmp:
        root=Path(tmp);cfg=root/'config'/'sangui';cfg.mkdir(parents=True)
        env=dict(os.environ,XDG_CONFIG_HOME=str(cfg.parent),XDG_DATA_HOME=str(root/'data'))
        env.pop('WAYLAND_DISPLAY',None)
        prefix=root/'motion'
        run=lambda *a: subprocess.run([binary,*map(str,a)],check=True,env=env)
        for scale in (1,2):
            run('--preview-palette-motion',scale,prefix)
            for theme,age in (('Sangui',0),('Tundra',220)):
                (cfg/'config.ini').write_text(f'[appearance]\ntheme={theme}\n')
                for mode in ('panel','start'):
                    expected=root/f'{theme}-{mode}.png'
                    if mode=='panel': run('--preview-panel',1280,scale,expected)
                    else: run('--preview-surface','start',scale,expected)
                    actual=Path(f'{prefix}-{mode}-{age}.png').read_bytes()
                    assert actual==expected.read_bytes(),(scale,mode,age)
            for mode in ('panel','start'):
                frames=[Path(f'{prefix}-{mode}-{age}.png').read_bytes() for age in (0,55,110,165,220)]
                assert all(a!=b for a,b in zip(frames,frames[1:])),mode
            (cfg/'config.ini').unlink()
    print('PASS: actual panel + Start share a smooth 5-frame palette, exact stable endpoints at 1× and 2×')

if __name__=="__main__":
    check_palette_motion(sys.argv[1])
