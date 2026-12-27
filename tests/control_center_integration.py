"""Native Blood/Cairo fixture routes, no live control services or writes to user config."""
import os
import pathlib
import struct
import subprocess
import sys
import tempfile

exe = pathlib.Path(sys.argv[1]).resolve()
with tempfile.TemporaryDirectory() as d:
    root = pathlib.Path(d)
    env = {**os.environ, "XDG_CONFIG_HOME": str(root), "WAYLAND_DISPLAY": "none"}
    def render(args, name, size):
        out = root / name
        subprocess.run([exe, *args, out], env=env, check=True, timeout=10)
        data = out.read_bytes()
        assert data[:8] == b"\x89PNG\r\n\x1a\n" and struct.unpack(">II", data[16:24]) == size
        return data
    render(["--preview-control-strip"], "strip.png", (214,40))
    render(["--preview-control-osd"], "osd.png", (300,70))
    before = render(["--preview-control-center","8"], "wifi.png", (300,112))
    after = render(["--control-pointer-fixture","0"], "left-click.png", (300,112))
    assert before != after, "valid press/release did not change fixture UI"
    for scenario in range(1,5):
        assert render(["--control-pointer-fixture",str(scenario)],f"rejected-{scenario}.png",(300,112)) == before
    for kind,height in [(0,168),(4,112),(5,160),(7,112),(9,112)]:
        render(["--preview-control-center", str(kind)], f"control-{kind}.png", (300,height))
    assert not (root/"sangui"/"config.ini").exists(), "fixture saved a real configuration"
print("native controls: all compact views, independent OSD, genuine press/release, rejected wrong/right/unpaired/leave gestures")
