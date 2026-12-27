#!/usr/bin/env python3
"""Exercise actual native widget rendering with isolated config and inert data."""
import os
import struct
import subprocess
import sys
import tempfile
from pathlib import Path

binary = str(Path(sys.argv[1]).resolve())
with tempfile.TemporaryDirectory(prefix="sangui-widget-preview-") as tmp:
    root = Path(tmp)
    config = root / "config" / "sangui"
    config.mkdir(parents=True)
    env = dict(os.environ, XDG_CONFIG_HOME=str(root / "config"))
    for name in ("WAYLAND_DISPLAY", "NIRI_SOCKET", "HYPRLAND_INSTANCE_SIGNATURE",
                 "DBUS_SESSION_BUS_ADDRESS"):
        env.pop(name, None)

    def render(args, name, size):
        out = root / name
        subprocess.run([binary, *args, str(out)], env=env, check=True, timeout=30)
        png = out.read_bytes()
        assert png[:8] == b"\x89PNG\r\n\x1a\n"
        assert struct.unpack_from(">II", png, 16) == size
        return png

    for kind, size in [(1, (300, 304)), (2, (300, 260)), (3, (300, 156))]:
        render(["--preview-system-widget", str(kind)], f"{kind}.png", size)

    panel = "[panel]\nmodules=cpu;memory;gpu;disk;network;media;clock;\n"
    zones = "[zones]\ncpu=0\nmemory=0\ngpu=0\ndisk=1\nnetwork=1\nmedia=1\nclock=2\n"
    path = config / "config.ini"
    path.write_text(panel + zones)
    default = render(["--preview-widget-bar"], "default.png", (820, 40))
    path.write_text(panel + zones + "[clock]\nshow_date=false\n")
    no_date = render(["--preview-widget-bar"], "no-date.png", (820, 40))
    path.write_text(panel + zones + "[clock]\nshow_date=true\ndate_format=2\n")
    formatted = render(["--preview-widget-bar"], "formatted.png", (820, 40))
    assert len({default, no_date, formatted}) == 3, "clock settings affect actual rendering"
    print("PASS: native calendar, resource, media popups and configured widget bar")
