#!/usr/bin/env python3
"""Actual Quick Run CLI and renderer, isolated config and inert copy executable."""
import os, pathlib, subprocess, sys, tempfile, time
binary=pathlib.Path(sys.argv[1]).resolve()
with tempfile.TemporaryDirectory() as tmp:
    root=pathlib.Path(tmp);cfg=root/'config'/'sangui';cfg.mkdir(parents=True)
    bindir=root/'bin';bindir.mkdir();log=root/'copy'
    fake=bindir/'wl-copy';fake.write_text('#!/bin/sh\n[ "$1" = --type ] && [ "$2" = "text/plain;charset=utf-8" ] && [ "$3" = -- ] && [ "$#" = 4 ] || exit 9\nprintf "%s" "$4" > "$COPY_LOG"\n');fake.chmod(0o700)
    env=dict(os.environ,HOME=tmp,XDG_CONFIG_HOME=str(cfg.parent),XDG_DATA_HOME=tmp,XDG_DATA_DIRS=tmp,XDG_STATE_HOME=tmp,XDG_RUNTIME_DIR=tmp,PATH=str(bindir),COPY_LOG=str(log))
    env.pop('WAYLAND_DISPLAY',None);env.pop('WAYLAND_SOCKET',None)
    def run(*args,code=0):
        p=subprocess.run([binary,*args],env=env,capture_output=True,text=True,timeout=12)
        assert p.returncode==code,(args,p.returncode,p.stdout,p.stderr)
        return p.stdout
    def rows(q):return [line.split('\t',1) for line in run('--local-provider-fixture',q).splitlines()]
    assert rows('calc 2+3*4')==[]
    run('--provider-action-fixture','calc 2+3*4',code=2)
    assert not log.exists()
    (cfg/'config.ini').write_text('[runner-providers]\ncalculator=true\nunits=true\nemoji=true\n')
    assert rows('calc 2+3*4')==[['14','14']]
    assert rows('unit 32 F to C')==[['0 C','0 C']]
    assert rows('emoji heart')[0]==['❤️','❤️  Red heart'] and len(rows('emoji heart'))>1
    assert len(rows('emoji'))==7
    for q in ('calc 1/0','calc 1;echo hi','unit 1 km to kg','emoji zzzzzz'):
        assert rows(q)==[]
        run('--provider-action-fixture',q,code=2)
    for scale in ('1','2'):
        out=root/f'preview-{scale}.png';run('--preview-runner-frame',scale,'120','emoji heart',out)
        assert out.read_bytes()[:8]==b'\x89PNG\r\n\x1a\n'
    assert not log.exists()
    run('--provider-action-fixture','calc -5+2')
    for _ in range(100):
        if log.exists():break
        time.sleep(.01)
    assert log.read_text()=='-3';log.unlink()
    run('--local-provider-pick-fixture','emoji heart','1')
    for _ in range(100):
        if log.exists():break
        time.sleep(.01)
    assert log.read_text()==rows('emoji heart')[1][0]
    log.unlink();run('--local-provider-pick-fixture','emoji heart','7',code=2);assert not log.exists()
print('PASS: actual local Quick Run calculator, converter, emoji picker, opt-in and explicit copy only')
with tempfile.TemporaryDirectory() as tmp:
    root=pathlib.Path(tmp);cfg=root/'config'/'sangui';cfg.mkdir(parents=True)
    files=root/'files';files.mkdir();(files/'Report.txt').write_text('fixture');(files/'Report Archive').mkdir();(files/'.hidden-report').write_text('hidden')
    (root/'outside-Report.txt').write_text('outside');(files/'Report-link').symlink_to(root/'outside-Report.txt')
    (files/'Report-executable').write_text('no');(files/'Report-executable').chmod(0o700)
    bindir=root/'bin';bindir.mkdir();log=root/'open'
    fake=bindir/'xdg-open';fake.write_text('#!/bin/sh\n[ "$#" = 1 ] || exit 9\nprintf "%s" "$1" > "$OPEN_LOG"\n');fake.chmod(0o700)
    env=dict(os.environ,HOME=tmp,XDG_CONFIG_HOME=str(cfg.parent),XDG_DATA_HOME=tmp,XDG_DATA_DIRS=tmp,XDG_STATE_HOME=tmp,XDG_RUNTIME_DIR=tmp,PATH=str(bindir),OPEN_LOG=str(log))
    env.pop('WAYLAND_DISPLAY',None);env.pop('WAYLAND_SOCKET',None)
    def run(*args,code=0):
        p=subprocess.run([binary,*args],env=env,capture_output=True,text=True,timeout=12);assert p.returncode==code,(args,p.returncode,p.stdout,p.stderr);return p.stdout
    def rows(q):return [line.split('\t',1) for line in run('--local-provider-fixture',q).splitlines()]
    (cfg/'config.ini').write_text('[runner-providers]\nfiles=true\nwindows=true\n')
    assert rows('file Report')==[]
    (cfg/'config.ini').write_text(f'[runner-providers]\nfiles=true\nwindows=true\nfile-root={files}\n')
    hits=rows('file Report');assert {x[0] for x in hits}=={str(files/'Report.txt'),str(files/'Report Archive')}
    assert rows('file hidden')==[] and rows('file outside')==[] and rows('file link')==[] and rows('file executable')==[]
    assert rows('file')==[] and not log.exists()
    run('--provider-action-fixture','file Report.txt')
    for _ in range(100):
        if log.exists():break
        time.sleep(.01)
    assert log.read_text()==str(files/'Report.txt')
    assert run('--local-window-fixture','win blender').splitlines()==['0x1\tPreview: Blender']
    assert run('--local-window-fixture','win missing')==''
print('PASS: bounded scoped file names, hidden/symlink/executable exclusion, actual window state ranking and explicit file opening')
