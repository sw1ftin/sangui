#!/usr/bin/env python3
"""Actual Blood annotation export via exclusive PNG fd, synthetic only."""
import subprocess
import sys
import tempfile
from pathlib import Path
from PIL import Image

def main():
    binary=Path(sys.argv[1]).resolve()
    with tempfile.TemporaryDirectory() as d:
        d=Path(d)
        source=d/"source.png"
        for scale in (1,2):
            size=(1920*scale,1080*scale)
            Image.new("RGB",size,(57,66,79)).save(source)
            target=d/f"chosen-{scale}.png"
            cmd=[binary,"--editor-save-as-fixture",source,target]
            subprocess.run(cmd,check=True)
            result=Image.open(target).convert("RGB")
            assert result.size==size
            assert result.getpixel((275,155))==(0,0,0)
            assert result.getpixel((190,20))==(255,209,102)
            assert result.getpixel((500,500))==(57,66,79)
            before=target.read_bytes()
            Image.new("RGB",size,(255,255,255)).save(source)
            assert subprocess.run(cmd).returncode==3
            assert target.read_bytes()==before
            link=d/f"link-{scale}.png"
            link.symlink_to(target)
            assert subprocess.run([binary,"--editor-save-as-fixture",source,link]).returncode==3
            assert target.read_bytes()==before and link.is_symlink()
    print("PASS: original-resolution annotation Save As, no overwrite or symlink follow")

if __name__=="__main__":
    main()
