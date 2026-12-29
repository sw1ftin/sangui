#!/usr/bin/env python3
"""Exercise the actual Settings page (not the standalone monitor window)."""
from pathlib import Path
import os, subprocess, sys, tempfile

binary = Path(sys.argv[1]).resolve()
with tempfile.TemporaryDirectory() as directory:
    root = Path(directory)
    env = dict(os.environ, XDG_CONFIG_HOME=directory)
    def capture(scenario, scale, width):
        path = root / f'{scenario}-{scale}-{width}.png'
        subprocess.run([binary, '--preview-settings-tab', '34', str(scenario), str(scale), str(width), path], env=env, check=True)
        return path.read_bytes()
    for scale in (1, 2):
        for width in (600, 900):
            normal = capture(0, scale, width)
            unavailable = capture(2, scale, width)
            assert normal != unavailable, 'Displays must respond to its snapshot, not show a static Open button'
print('PASS: embedded native Displays snapshot states at both scales/widths')
