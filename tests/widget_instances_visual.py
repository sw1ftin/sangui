#!/usr/bin/env python3
from pathlib import Path
from PIL import Image, ImageChops
import os, subprocess, sys, tempfile
binary=Path(sys.argv[1]).resolve()
with tempfile.TemporaryDirectory() as d:
    root=Path(d); config=root/'sangui'; config.mkdir(); env=dict(os.environ,XDG_CONFIG_HOME=d)
    def fixture(option, scale, width):
        rows=[('clock',0,120,40,4,0,1),('language',0,48,30,4,0,1),('clock',2,144,32,8,2,option),('language',2,60,30,4,1,2),('cpu',1,72,24,2,0,1)]
        payload='SANGUI-WIDGETS\t1\t6\t0\n'+''.join('I\t%d\t%s\n'%(i+1,'\t'.join(map(str,row))) for i,row in enumerate(rows))
        (config/'config.ini').write_text('[panel]\ninstances-v1='+payload.replace('\t','\\t').replace('\n','\\n')+'\n')
        path=root/'panel.png'; subprocess.run([binary,'--preview-panel',str(width),str(scale),path],env=env,check=True)
        panel=Image.open(path).convert('RGB'); assert panel.size==(width*scale,40*scale); return panel
    for scale in (1,2):
        base=fixture(3,scale,900); other=fixture(0,scale,900)
        diff=ImageChops.difference(base,other).getbbox(); assert diff and diff[0]>=450*scale
        fixture(3,scale,140)
        path=root/'designer.png'; subprocess.run([binary,'--preview-settings-tab','0','0',str(scale),'900',path],env=env,check=True)
        assert Image.open(path).size==(900*scale,680*scale)
print('PASS: native per-clock option isolation, 1×/2× and overflow preview')
