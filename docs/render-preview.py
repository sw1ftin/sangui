#!/usr/bin/env python3
"""Render the README desktop image using Sangui's real CPU surfaces (Pillow required)."""
import os
import subprocess
import sys
import tempfile
from pathlib import Path

from PIL import Image, ImageOps

ROOT = Path(__file__).resolve().parent.parent
binary = Path(sys.argv[1] if len(sys.argv) > 1 else ROOT / 'sangui').resolve()
output = Path(sys.argv[2] if len(sys.argv) > 2 else ROOT / 'docs/desktop.png').resolve()

with tempfile.TemporaryDirectory(prefix='sangui-docs-') as tmp:
    tmp = Path(tmp)
    config = tmp / 'config/sangui'
    config.mkdir(parents=True)
    data = tmp / 'data'
    data.mkdir()
    (config / 'config.ini').write_text('[appearance]\ntheme=Sangui\nicons=breeze\n')
    env = dict(os.environ, XDG_CONFIG_HOME=str(tmp / 'config'),
               XDG_DATA_HOME=str(data), XDG_DATA_DIRS='/usr/share', LANG='C.UTF-8')
    env.pop('WAYLAND_DISPLAY', None)
    width, height = 1280, 720
    panel = tmp / 'panel.png'
    start = tmp / 'start.png'
    subprocess.run([binary, '--preview-panel', str(width), '1', panel],
                   cwd=ROOT, env=env, check=True)
    subprocess.run([binary, '--preview-menu', start], cwd=ROOT, env=env, check=True)
    with Image.open(ROOT / 'assets/pulse.jpg') as wallpaper:
        canvas = ImageOps.fit(wallpaper.convert('RGB'), (width, height),
                              method=Image.Resampling.LANCZOS).convert('RGBA')
    with Image.open(panel) as source:
        canvas.alpha_composite(source.convert('RGBA'), (0, height - source.height))
        panel_height = source.height
    with Image.open(start) as source:
        pos = ((width - source.width) // 2, height - panel_height - 8 - source.height)
        canvas.alpha_composite(source.convert('RGBA'), pos)
    canvas.convert('RGB').save(output, optimize=True)
