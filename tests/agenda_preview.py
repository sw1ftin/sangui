#!/usr/bin/env python3
"""Real native agenda list fixture at 1x/2x, no personal data or network."""
import os,subprocess,sys,tempfile
from pathlib import Path
from preview import load_png
binary=Path(sys.argv[1]).resolve();out=Path(sys.argv[2]) if len(sys.argv)>2 else None
with tempfile.TemporaryDirectory() as td:
    root=Path(td);env=dict(os.environ,HOME=td,XDG_CONFIG_HOME=td,XDG_STATE_HOME=td,XDG_DATA_HOME=td,XDG_DATA_DIRS=td,XDG_RUNTIME_DIR=td)
    for key in ('WAYLAND_DISPLAY','WAYLAND_SOCKET','DBUS_SESSION_BUS_ADDRESS','NIRI_SOCKET','HYPRLAND_INSTANCE_SIGNATURE'):env.pop(key,None)
    for scale in (1,2):
        rows={}
        for state in (0,1,2,3):
            target=(out or root)/f'agenda-{state}-{scale}x.png';target.parent.mkdir(parents=True,exist_ok=True)
            subprocess.run([binary,'--preview-agenda','300','304',str(scale),str(state),str(target)],env=env,check=True)
            w,h,image=load_png(target);assert (w,h)==(300*scale,304*scale);rows[state]=image
        assert rows[0][65*scale:230*scale]!=rows[1][65*scale:230*scale]
        assert rows[1][65*scale:230*scale]!=rows[2][65*scale:230*scale]
        assert rows[0][65*scale:230*scale]!=rows[3][65*scale:230*scale]
        assert rows[2][265*scale:292*scale]!=rows[1][265*scale:292*scale]
print('PASS: actual native agenda list at 1x/2x, empty/populated/confirm/unavailable states')

with tempfile.TemporaryDirectory() as td:
    root=Path(td);env=dict(os.environ,HOME=td,XDG_CONFIG_HOME=td,XDG_STATE_HOME=td,XDG_DATA_HOME=td,XDG_DATA_DIRS=td,XDG_RUNTIME_DIR=td)
    for key in ('WAYLAND_DISPLAY','WAYLAND_SOCKET','DBUS_SESSION_BUS_ADDRESS','NIRI_SOCKET','HYPRLAND_INSTANCE_SIGNATURE'):env.pop(key,None)
    for scale in (1,2):
        for width in (300,580):
            images=[]
            for k in range(8):
                target=(out or root)/f'agenda-popup-{width}-{k}-{scale}x.png';target.parent.mkdir(parents=True,exist_ok=True)
                subprocess.run([binary,'--preview-agenda-popup',str(width),str(scale),str(k),str(target)],env=env,check=True)
                w,h,image=load_png(target);assert (w,h)==(width*scale,304*scale);images.append(image)
            assert all(images[i]!=images[j] for i in range(8) for j in range(i))
    assert not (root/'sangui'/'agenda.tsv').exists(), 'native previews must not create persistent agenda data'
print('PASS: actual compact and wide native agenda popup, empty/populated/editor/delete/error at both scales')

with tempfile.TemporaryDirectory() as td:
    root=Path(td);env=dict(os.environ,HOME=td,XDG_CONFIG_HOME=td,XDG_STATE_HOME=td,XDG_DATA_HOME=td,XDG_DATA_DIRS=td,XDG_RUNTIME_DIR=td)
    for key in ('WAYLAND_DISPLAY','WAYLAND_SOCKET','DBUS_SESSION_BUS_ADDRESS','NIRI_SOCKET','HYPRLAND_INSTANCE_SIGNATURE'):env.pop(key,None)
    for scale in (1,2):
        for height in (220,260,280):
            images=[]
            for k in (0,1,2,5,6,7):
                target=(out or root)/f'agenda-short-{height}-{k}-{scale}x.png';target.parent.mkdir(parents=True,exist_ok=True)
                subprocess.run([binary,'--preview-agenda-popup','300',str(height),str(scale),str(k),str(target)],env=env,check=True)
                w,h,image=load_png(target);assert (w,h)==(300*scale,height*scale);images.append(image)
            assert all(images[i]!=images[j] for i in range(6) for j in range(i))
print('PASS: actual compact calendar/list/editor at constrained 220/260/280px both scales')

with tempfile.TemporaryDirectory() as td:
    root=Path(td);env=dict(os.environ,HOME=td,XDG_CONFIG_HOME=td,XDG_STATE_HOME=td,XDG_DATA_HOME=td,XDG_DATA_DIRS=td,XDG_RUNTIME_DIR=td)
    for key in ('WAYLAND_DISPLAY','WAYLAND_SOCKET','DBUS_SESSION_BUS_ADDRESS','NIRI_SOCKET','HYPRLAND_INSTANCE_SIGNATURE'):env.pop(key,None)
    for scale in (1,2):
        for width in (300,580):
            images=[]
            for k in (8,9,10,11):
                target=(out or root)/f'agenda-google-{width}-{k}-{scale}x.png';target.parent.mkdir(parents=True,exist_ok=True)
                subprocess.run([binary,'--preview-agenda-popup',str(width),str(scale),str(k),str(target)],env=env,check=True)
                w,h,image=load_png(target);assert (w,h)==(width*scale,304*scale);images.append(image)
            assert all(images[i]!=images[j] for i in range(4) for j in range(i))
    assert not (root/'sangui'/'agenda.tsv').exists()
print('PASS: offline synthetic Google connected, missing-source, keyring and mixed read-only Calendar rows at both scales')

with tempfile.TemporaryDirectory() as td:
    root=Path(td);env=dict(os.environ,HOME=td,XDG_CONFIG_HOME=td,XDG_STATE_HOME=td,XDG_DATA_HOME=td,XDG_DATA_DIRS=td,XDG_RUNTIME_DIR=td)
    for key in ('WAYLAND_DISPLAY','WAYLAND_SOCKET','DBUS_SESSION_BUS_ADDRESS','NIRI_SOCKET','HYPRLAND_INSTANCE_SIGNATURE'):env.pop(key,None)
    for scale in (1,2):
        for width,height in ((300,220),(300,304),(580,304)):
            images=[]
            for k in (12,13,14,15,16,17):
                target=(out or root)/f'agenda-google-editor-{width}-{height}-{k}-{scale}x.png';target.parent.mkdir(parents=True,exist_ok=True)
                subprocess.run([binary,'--preview-agenda-popup',str(width),str(height),str(scale),str(k),str(target)],env=env,check=True)
                w,h,image=load_png(target);assert (w,h)==(width*scale,height*scale);images.append(image)
            assert all(images[i]!=images[j] for i in range(6) for j in range(i))
    assert not (root/'sangui'/'agenda.tsv').exists()
print('PASS: offline writable Google row, destination chooser, event/task editor and explicit remote deletion at constrained sizes')
