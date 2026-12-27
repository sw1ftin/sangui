#!/usr/bin/env python3
"""Real native screenshot surfaces with synthetic frozen pixels, no display."""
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
        image=Image.new("RGB",(6400,2160),(34,80,120))
        ImageDraw.Draw(image).rectangle((3840,0,6399,1439),fill=(160,90,35))
        image.save(source)
        for i,size,color,inside in (
            (0,(1920,1080),(34,80,120),(1890,350)),
            (1,(2560,1440),(160,90,35),(300,700)),
        ):
            out=d/f"output-{i}.png"
            subprocess.run([binary,"--preview-shot-output",str(i),source,out],check=True)
            result=Image.open(out).convert("RGB")
            assert result.size==size,(i,result.size)
            assert result.getpixel(inside)==color,(i,result.getpixel(inside))
            assert result.getpixel((20,20))!=color  # dimmed outside selection
    print("PASS: mixed-scale native overlays show only their original frozen output and local selection")

if __name__=="__main__":
    main()
