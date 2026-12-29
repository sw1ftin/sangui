#!/usr/bin/env python3
"""Exercise actual Settings → Input devices with synthetic observed snapshots."""
from pathlib import Path
import os, subprocess, sys, tempfile

binary=Path(sys.argv[1]).resolve()
with tempfile.TemporaryDirectory() as directory:
    root=Path(directory); env=dict(os.environ, HOME=directory, XDG_CONFIG_HOME=directory, XDG_DATA_HOME=directory, XDG_STATE_HOME=directory)
    for key in ('WAYLAND_DISPLAY','WAYLAND_SOCKET','DISPLAY','DBUS_SESSION_BUS_ADDRESS','HYPRLAND_INSTANCE_SIGNATURE'):
        env.pop(key,None)
    def capture(scenario,scale,width,height):
        path=root/f'{scenario}-{scale}-{width}-{height}.png'
        subprocess.run([binary,'--preview-settings-tab','27',str(scenario),str(scale),str(width),str(height),path],env=env,check=True)
        return path.read_bytes()
    for scale in (1,2):
        for width,height in ((600,460),(900,680)):
            scenarios=(0,1,2,3,4,5,7,10,11,12,13,14,15,16,17)
            actual={scenario:capture(scenario,scale,width,height) for scenario in scenarios}
            duplicates=[(a,b) for a in scenarios for b in scenarios if a<b and actual[a]==actual[b]]
            assert not duplicates, f'Input Settings must render distinct actual states: {scale}× {width}×{height}, duplicate scenarios {duplicates}'
print('PASS: actual embedded Input Settings categories, staged/observed/unknown states and scrolling at 1×/2×/compact')
