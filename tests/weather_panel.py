#!/usr/bin/env python3
"""Actual native panel painter must request weather only for a visible optional widget."""
import os,subprocess,sys,tempfile
from pathlib import Path
binary=Path(sys.argv[1]).resolve();out=Path(sys.argv[2]) if len(sys.argv)>2 else None
with tempfile.TemporaryDirectory() as d:
    env=dict(os.environ,XDG_CONFIG_HOME=d,XDG_DATA_HOME=d,XDG_DATA_DIRS=d)
    for k in ('WAYLAND_DISPLAY','WAYLAND_SOCKET','DBUS_SESSION_BUS_ADDRESS','HYPRLAND_INSTANCE_SIGNATURE','NIRI_SOCKET'):env.pop(k,None)
    root=Path(d)/'sangui';root.mkdir();cfg=root/'config.ini'
    for scale in (1,2):
        for name,modules,w,state,expected in [
            ('absent','start;clock;',320,1,0),
            ('visible','start;weather;clock;',640,1,1),
            ('off','start;weather;clock;',640,0,1),
            ('fahrenheit','start;weather;clock;',640,2,1),
            ('too-narrow','weather;',24,1,0),
        ]:
            cfg.write_text(f'[panel]\nmodules={modules}\n')
            target=(out or root)/f'{name}-{scale}x.png'
            target.parent.mkdir(parents=True,exist_ok=True)
            subprocess.run([binary,'--preview-weather-panel',str(w),str(scale),str(state),str(expected),target.resolve()],env=env,check=True,timeout=10)
            assert target.read_bytes()[:8]==b'\x89PNG\r\n\x1a\n'
print('PASS: actual 1×/2× panel Weather optional, offline/visible/Fahrenheit and no provider demand for absent or too-narrow slot; no network')
