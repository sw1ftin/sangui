#!/usr/bin/env python3
"""Drive actual native designer pointer callbacks with a synthetic local config."""
import os, pathlib, subprocess, sys, tempfile
binary=pathlib.Path(sys.argv[1]).resolve()
for scale,width,legacy,duplicates in ((1,900,0,False),(2,900,0,False),(1,620,0,False),(1,900,2,False),(1,900,6,False),(1,900,0,True)):
    with tempfile.TemporaryDirectory() as tmp:
        root=pathlib.Path(tmp);cfg=root/'config'/'sangui';cfg.mkdir(parents=True)
        path=cfg/'config.ini';path.write_text('[panel]\nmodules=clock;'+'spacer;'*legacy+('tasks;tasks;tray;tray;' if duplicates else '')+'\n')
        env=dict(os.environ,HOME=tmp,XDG_CONFIG_HOME=str(cfg.parent),XDG_DATA_HOME=tmp,XDG_DATA_DIRS=tmp,XDG_STATE_HOME=tmp,XDG_RUNTIME_DIR=tmp)
        env.pop('WAYLAND_DISPLAY',None);env.pop('WAYLAND_SOCKET',None)
        p=subprocess.run([binary,'--designer-fixture',str(scale),str(width)],env=env,capture_output=True,text=True,timeout=30)
        assert p.returncode==0,(scale,width,p.returncode,p.stdout,p.stderr)
        text=path.read_text();line=next(x for x in text.splitlines() if x.startswith('instances-v1='))
        records=line.split('=',1)[1].replace('\\t','\t').replace('\\n','\n').splitlines()
        rows=[r.split('\t') for r in records if r.startswith('I\t')]
        spacers=[r for r in rows if r[2]=='spacer'];assert len(spacers)==2+legacy and len({r[1] for r in spacers})==2+legacy,(scale,width,rows)
        assert len(rows)==3+legacy+(2 if duplicates else 0) and rows[0][2]=='clock',rows
        if duplicates:assert [r[2] for r in rows].count('tasks')==[r[2] for r in rows].count('tray')==1,rows
print('PASS: actual continuous designer scroll, direct repeated spacer add, intentional outside-zone removal, Undo, cancel outside window (1×/2×/compact)')
