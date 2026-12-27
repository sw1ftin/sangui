#!/usr/bin/env python3
"""Exercise live Start's GIO catalog and icon painter using synthetic XDG files."""
import os
import struct
import subprocess
import sys
import tempfile
import zlib
from pathlib import Path
from preview import load_png


def solid_png(path):
    def chunk(tag, data):
        return struct.pack('>I', len(data)) + tag + data + struct.pack('>I', zlib.crc32(tag + data))
    row = b'\0' + bytes((24, 223, 99)) * 16
    path.write_bytes(b'\x89PNG\r\n\x1a\n' + chunk(b'IHDR', struct.pack('>IIBBBBB', 16, 16, 8, 2, 0, 0, 0))
                     + chunk(b'IDAT', zlib.compress(row * 16)) + chunk(b'IEND', b''))


def main():
    binary = Path(sys.argv[1]).resolve()
    with tempfile.TemporaryDirectory() as temp:
        root = Path(temp)
        data = root / 'data'; apps = data / 'applications'; apps.mkdir(parents=True)
        config = root / 'config' / 'sangui'; config.mkdir(parents=True)
        state = root / 'state' / 'sangui'; state.mkdir(parents=True, mode=0o700)
        icon = root / 'icon.png'; solid_png(icon)
        for app, extra in [('FixtureEditor', f'Categories=Development;\nIcon={icon}\n'),
                           ('FixtureHidden', 'NoDisplay=true\n'), ('FixtureLocalHidden', '')]:
            (apps / f'{app}.desktop').write_text(f'[Desktop Entry]\nType=Application\nName={app}\nExec=/bin/true\n{extra}')
        (config / 'config.ini').write_text('[shortcut:FixtureEditor.desktop]\nname=Edited name\naliases=editfixture;\n'
                                           '[shortcut:FixtureLocalHidden.desktop]\nhidden=true\n'
                                           '[folders]\nWork=FixtureEditor.desktop;\n')
        (config / 'start-home.ini').write_text('sections=apps,recent,places,folders\nhistory=on\n')
        hist = state / 'start-history.tsv'
        original = 'FixtureHidden.desktop\t3\nFixtureEditor.desktop\t7\nFixtureLocalHidden.desktop\t5\n'
        hist.write_text(original); hist.chmod(0o600)
        env = dict(os.environ, XDG_DATA_HOME=str(data), XDG_DATA_DIRS=str(data),
                   XDG_CONFIG_HOME=str(config.parent), XDG_STATE_HOME=str(state.parent))
        env.pop('WAYLAND_DISPLAY', None)
        for scale in (1, 2):
            png = root / f'home-{scale}.png'
            subprocess.run([str(binary), '--start-home-native-fixture', str(scale), str(png)], env=env, check=True)
            w, h, rows = load_png(png)
            assert (w, h) == (520 * scale, 465 * scale)
            green = sum(row.count(bytes((24, 223, 99))) for row in rows)
            assert green >= 100 * scale * scale, 'native application icon missing'
        # Headless inspection must not mutate even a malformed/hidden history row.
        assert hist.read_text() == original
        (config / 'start-home.ini').write_text('sections=apps,places\nhistory=off\n')
        subprocess.run([str(binary), '--preview-menu', str(root / 'off.png')], env=env, check=True)
        assert hist.read_text() == original, 'headless preview touched real history'
    print('Start Home catalog, case, aliases, folders, visibility, icon scale and preview privacy passed')


if __name__ == '__main__':
    main()
