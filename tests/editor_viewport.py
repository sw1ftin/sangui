#!/usr/bin/env python3
"""Actual Cairo renderer, synthetic mixed-scale desktop; no screen access."""
import subprocess
import sys
import tempfile
from pathlib import Path
from PIL import Image, ImageDraw

def main():
    binary=Path(sys.argv[1]).resolve()
    with tempfile.TemporaryDirectory() as d:
        d=Path(d)
        source=d/"frozen.png"
        img=Image.new("RGB",(6400,2160),(34,80,120))
        ImageDraw.Draw(img).rectangle((3840,0,6399,1439),fill=(160,90,35))
        img.save(source)
        for scale in (1,2):
            out=d/f"viewport-{scale}.png"
            subprocess.run([binary,"--editor-viewport-fixture",str(scale),source,out],check=True)
            result=Image.open(out).convert("RGB")
            assert result.size==(1280*scale,720*scale)
            # canvas y=108; source x=6200 appears at logical x=1072
            assert result.getpixel((1072*scale,348*scale))==(0,0,0)
            assert result.getpixel((600*scale,348*scale))==(160,90,35)
        out=d/"export.png"
        subprocess.run([binary,"--editor-viewport-fixture","0",source,out],check=True)
        result=Image.open(out).convert("RGB")
        assert result.size==img.size
        assert result.getpixel((6200,240))==(0,0,0)
        assert result.getpixel((5000,240))==(160,90,35)
        assert result.getpixel((100,100))==(34,80,120)
    print("PASS: original pixel annotation through panned 1×/2× viewport and original-scale export")

if __name__=="__main__":
    main()
