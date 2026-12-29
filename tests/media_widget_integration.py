"""Actual Cairo panel states, with a disposable local cover and config."""
import os
import pathlib
import subprocess
import sys
import tempfile
from PIL import Image, ImageChops

exe = pathlib.Path(sys.argv[1]).resolve()
with tempfile.TemporaryDirectory() as directory:
    root = pathlib.Path(directory)
    config = root / 'sangui'
    config.mkdir()
    (config / 'config.ini').write_text('[panel]\nmodules=start;media;clock;\n[zones]\nmedia=2\n')
    cover = root / 'album cover.png'
    Image.new('RGB', (480, 480), (51, 119, 204)).save(cover)
    env = {**os.environ, 'XDG_CONFIG_HOME': str(root), 'WAYLAND_DISPLAY': 'none'}
    def render(state, scale, uri=''):
        out = root / f'{state}-{scale}-{bool(uri)}.png'
        subprocess.run([exe, '--preview-media-state', str(state), str(scale), uri, out], env=env, check=True, timeout=10)
        image = Image.open(out).convert('RGB')
        expected = (300, 156) if state == 4 else (640, 40)
        assert image.size == tuple(v * scale for v in expected)
        return image
    for scale in (1, 2):
        idle, stopped = render(0, scale), render(3, scale)
        assert ImageChops.difference(idle, stopped).getbbox() is None
        playing, paused = render(1, scale, cover.as_uri()), render(2, scale, cover.as_uri())
        assert ImageChops.difference(idle, playing).getbbox()
        assert ImageChops.difference(idle, paused).getbbox()
        # A central pixel of the decoded fixture is part of the actual panel cover;
        # the URL is never displayed or fetched. The popup uses the same artwork.
        assert any(color == (51, 119, 204) for _, color in playing.getcolors(playing.width*playing.height))
        popup = render(4, scale, cover.as_uri())
        assert popup.getpixel((40 * scale, 40 * scale)) == (51, 119, 204)
        remote = render(1, scale, 'https://example.invalid/art.png')
        assert not any(color == (51, 119, 204) for _, color in remote.getcolors(remote.width*remote.height))
print('PASS: actual hidden stopped/idle media, playing and paused states, bounded local cover and popup at 1×/2×')
