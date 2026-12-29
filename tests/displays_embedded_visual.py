#!/usr/bin/env python3
"""Exercise the actual Settings page (not the standalone monitor window)."""
from pathlib import Path
import os, subprocess, sys, tempfile

binary = Path(sys.argv[1]).resolve()
with tempfile.TemporaryDirectory() as directory:
    root = Path(directory)
    env = dict(os.environ, HOME=directory, XDG_CONFIG_HOME=directory, XDG_STATE_HOME=directory, XDG_DATA_HOME=directory)
    for key in ('WAYLAND_DISPLAY','WAYLAND_SOCKET','DISPLAY','DBUS_SESSION_BUS_ADDRESS'):
        env.pop(key,None)
    def capture(scenario, scale, width, height):
        path = root / f'{scenario}-{scale}-{width}-{height}.png'
        subprocess.run([binary, '--preview-settings-tab', '34', str(scenario), str(scale), str(width), str(height), path], env=env, check=True)
        return path.read_bytes()
    for scale in (1, 2):
        for width,height in ((600,460),(600,620),(900,680)):
            previews=[capture(scenario,scale,width,height) for scenario in (0,1,2,3,5,6,7,8)]
            assert len(set(previews))==len(previews), 'Displays must render distinct snapshots, dropdown, staged and confirmation states'
print('PASS: embedded native Displays snapshot states at both scales/widths')
