"""Run native offscreen fixtures; never claim or access the session bus."""
from pathlib import Path
import subprocess
import sys
import tempfile
from PIL import Image

binary = str(Path(sys.argv[1]).resolve())
with tempfile.TemporaryDirectory() as temp:
    temp = Path(temp)
    stack = temp / "stack.png"
    subprocess.run([binary, "--preview-notification-toast", str(stack)], check=True)
    im = Image.open(stack).convert("RGBA")
    assert im.size == (352, 288), im.size
    assert im.getpixel((0, 0))[3] == 0
    assert im.getpixel((24, 10))[3] > 200
    assert im.getpixel((24, 144))[3] == 0
    assert im.getpixel((24, 158))[3] > 200
    history = []
    for scale in (1, 2):
        for offset in (0, 47, 9999):
            path = temp / f"history-{scale}-{offset}.png"
            subprocess.run([binary, "--preview-notification-history", "300", "260", str(scale), str(offset), str(path)], check=True)
            frame = Image.open(path).convert("RGBA")
            assert frame.size == (300 * scale, 260 * scale)
            # Headers stay fixed across scroll offsets; each viewport really changes.
            header = frame.crop((0, 0, 300 * scale, 62 * scale)).tobytes()
            body = frame.crop((0, 68 * scale, 300 * scale, 252 * scale)).tobytes()
            history.append((scale, header, body))
    for scale in (1, 2):
        samples = [v for v in history if v[0] == scale]
        assert len({v[1] for v in samples}) == 1
        assert len({v[2] for v in samples}) == 3
    frames = []
    for mode in ("entry", "drag", "exit"):
        path = temp / (mode + ".png")
        subprocess.run([binary, "--preview-notification-motion", mode, str(path)], check=True)
        frame = Image.open(path).convert("RGBA")
        assert frame.size == (352, 140), frame.size
        alpha = frame.getchannel("A")
        assert alpha.getextrema()[0] == 0
        assert 0 < alpha.getextrema()[1] < 255, (mode, alpha.getextrema())
        frames.append(frame.tobytes())
    assert len(set(frames)) == 3
print("native notification stack and animated alpha frames: ok")
