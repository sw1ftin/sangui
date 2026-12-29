"""Actual Cairo panel states, with a disposable local cover and config."""
import os
import pathlib
import struct
import subprocess
import sys
import tempfile
import zlib
from preview import load_png


def solid_png(path, color):
    def chunk(tag, data):
        return struct.pack('>I', len(data)) + tag + data + struct.pack('>I', zlib.crc32(tag + data))
    row = b'\0' + bytes(color) * 480
    path.write_bytes(b'\x89PNG\r\n\x1a\n' + chunk(b'IHDR', struct.pack('>IIBBBBB', 480, 480, 8, 2, 0, 0, 0))
                     + chunk(b'IDAT', zlib.compress(row * 480)) + chunk(b'IEND', b''))


def has_pixel(rows, color):
    wanted = bytes(color)
    return any(row[i:i+3] == wanted for row in rows for i in range(0, len(row), 3))

exe = pathlib.Path(sys.argv[1]).resolve()
with tempfile.TemporaryDirectory() as directory:
    root = pathlib.Path(directory)
    config = root / 'sangui'
    config.mkdir()
    (config / 'config.ini').write_text('[panel]\nmodules=start;media;clock;\n[zones]\nmedia=2\n')
    cover = root / 'album cover.png'
    solid_png(cover, (51, 119, 204))
    env = {**os.environ, 'XDG_CONFIG_HOME': str(root), 'WAYLAND_DISPLAY': 'none'}
    def render(state, scale, uri=''):
        out = root / f'{state}-{scale}-{bool(uri)}.png'
        subprocess.run([exe, '--preview-media-state', str(state), str(scale), uri, out], env=env, check=True, timeout=10)
        w, h, rows = load_png(out)
        expected = (300, 156) if state == 4 else (640, 40)
        assert (w, h) == tuple(v * scale for v in expected)
        return rows
    for scale in (1, 2):
        idle, stopped = render(0, scale), render(3, scale)
        assert idle == stopped
        playing, paused = render(1, scale, cover.as_uri()), render(2, scale, cover.as_uri())
        assert idle != playing
        assert idle != paused
        # A central pixel of the decoded fixture is part of the actual panel cover;
        # the URL is never displayed or fetched. The popup uses the same artwork.
        assert has_pixel(playing, (51, 119, 204))
        popup = render(4, scale, cover.as_uri())
        assert tuple(popup[40 * scale][120 * scale:120 * scale + 3]) == (51, 119, 204)
        remote = render(1, scale, 'https://example.invalid/art.png')
        assert not has_pixel(remote, (51, 119, 204))
print('PASS: actual hidden stopped/idle media, playing and paused states, bounded local cover and popup at 1×/2×')
