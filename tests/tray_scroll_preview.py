"""Offline native tray scroll fixture. Never opens a live StatusNotifier bus."""
import os
import pathlib
import subprocess
import sys
import tempfile

binary = pathlib.Path(sys.argv[1]).resolve()
with tempfile.TemporaryDirectory(prefix="sangui-tray-preview-") as work:
    env = dict(os.environ, XDG_CONFIG_HOME=work)
    for mode, w, h in ((4, 240, 180), (6, 112, 112)):
        for scale in (1, 2):
            images = []
            for offset in (0, 17, 9999):
                file = pathlib.Path(work) / f"tray-{mode}-{scale}-{offset}.png"
                subprocess.run([binary, "--preview-tray-scroll", str(mode), str(w), str(h), str(scale), str(offset), file], check=True, env=env)
                data = file.read_bytes()
                assert data[:8] == b"\x89PNG\r\n\x1a\n"
                assert int.from_bytes(data[16:20], "big") == w * scale
                assert int.from_bytes(data[20:24], "big") == h * scale
                images.append(data)
            assert len(set(images)) == 3, (mode, scale)
print("Tray menu and hidden icon grid: native start/mid/end previews at 1x and 2x passed")
