#!/usr/bin/env python3
"""Reproducibly encode the exact upstream OFL faces as immutable C bytes."""
import argparse
import hashlib
from pathlib import Path
ROOT = Path(__file__).resolve().parents[1]
FONTS = {
    'Geist-Regular': 'bcfc822b25d278866568521de92385dc99b40bd2c3e99db954683d54bf600e70',
    'Geist-Bold': 'f911b9088a14bbc90214a8c0c69fed11320f6976fb9445a90029b2196879b2f8',
}
parser=argparse.ArgumentParser();parser.add_argument('--check', action='store_true');args=parser.parse_args()
for name, digest in FONTS.items():
    src=(ROOT/'assets/fonts'/f'{name}.ttf').read_bytes()
    if hashlib.sha256(src).hexdigest()!=digest:raise SystemExit(f'Unexpected upstream bytes: {name}')
    text=''.join('"'+''.join(f'\\{b:03o}' for b in src[i:i+32])+'"\n' for i in range(0,len(src),32))
    dest=ROOT/'native/fonts'/f'{name}.inc'
    if args.check:
        if dest.read_text()!=text:raise SystemExit(f'Embedded bytes differ: {name}')
    else:dest.write_text(text)
print('PASS: both embedded Geist TTFs match pinned upstream SHA256 and original source bytes')
