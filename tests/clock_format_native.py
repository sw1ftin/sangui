#!/usr/bin/env python3
"""Actual configured clock instances and native calendar/panel previews."""
import os
from pathlib import Path
import subprocess
import sys
import tempfile

def main():
    binary=Path(sys.argv[1]).resolve()
    with tempfile.TemporaryDirectory(prefix="sangui-clock-format-") as tmp:
        root=Path(tmp)/"sangui";root.mkdir()
        config=root/"config.ini"
        env=dict(os.environ,HOME=tmp,XDG_CONFIG_HOME=tmp,XDG_DATA_HOME=tmp,XDG_STATE_HOME=tmp,XDG_RUNTIME_DIR=tmp)
        rows="SANGUI-WIDGETS\t1\t3\t0\nI\t1\tclock\t0\t0\t0\t4\t0\t4\nI\t2\tclock\t2\t0\t0\t4\t0\t9\n"
        encoded=rows.replace("\\","\\\\").replace("\t","\\t").replace("\n","\\n")
        def write(locale="ru",mode="9",custom="",seconds=True):
            current=encoded.replace("\\t9\\n","\\t"+mode+"\\n")
            config.write_text("[panel]\ninstances-v1="+current+"\n[clock]\nlocale=en\ntime_format=24h\nseconds=false\n[clock-instance-2]\nlocale="+locale+"\ntime_format=12h\nseconds="+str(seconds).lower()+"\ncustom_format="+custom+"\n")
        def labels(id):
            return subprocess.check_output([binary,"--clock-format-fixture",str(id)],env=env,text=True,timeout=10).rstrip("\n").split("\t")
        write()
        assert labels(10001)==["13:05","27 Dec","0","1"]
        assert labels(10002)==["1:05:06 PM","27 декабря 2026","0","1"]
        write("C","10",seconds=False)
        assert labels(10002)==["1:05 PM","12/27/26","6","1"]
        write("sangui_missing_LOCALE.UTF-8","4",seconds=False)
        assert labels(10002)==["1:05 PM","27 Dec","0","0"]
        write("ru","11","%A %d.%m.%Y",False)
        assert labels(10002)==["1:05 PM","Воскресенье 27.12.2026","0","1"]
        before=config.read_bytes()
        for scale in (1,2):
            a=Path(tmp)/f"panel-{scale}.png";b=Path(tmp)/f"en-{scale}.png";c=Path(tmp)/f"ru-{scale}.png"
            subprocess.run([binary,"--preview-panel","1280",str(scale),a],env=env,check=True,timeout=10)
            subprocess.run([binary,"--preview-calendar-locale","10001",str(scale),b],env=env,check=True,timeout=10)
            subprocess.run([binary,"--preview-calendar-locale","10002",str(scale),c],env=env,check=True,timeout=10)
            assert all(p.read_bytes().startswith(b"\x89PNG\r\n\x1a\n") for p in (a,b,c)) and b.read_bytes()!=c.read_bytes()
        assert config.read_bytes()==before
        print("PASS: actual independent clock instance labels, installed/fallback locale week start, custom format and native 1×/2× calendar/panel previews")
if __name__=="__main__":main()
