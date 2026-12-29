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
    run('--local-window-guard-fixture','win preview')
print('PASS: bounded scoped file names, hidden/symlink/executable exclusion, actual window state ranking and painted selection guard')

if os.environ.get('SANGUI_TEST_SOCKET') == '1':
    import socket, threading, json
    def window_socket(stale=False,refresh=False,failed=False,repaint=False):
        with tempfile.TemporaryDirectory() as tmp:
            root=pathlib.Path(tmp);cfg=root/'config'/'sangui';cfg.mkdir(parents=True)
            (cfg/'config.ini').write_text('[runner-providers]\nwindows=true\n')
            hypr=root/'hypr'/'fixture';hypr.mkdir(parents=True)
            command=socket.socket(socket.AF_UNIX,socket.SOCK_STREAM);command.bind(str(hypr/'.socket.sock'));command.listen(4);command.settimeout(.2)
            events=socket.socket(socket.AF_UNIX,socket.SOCK_STREAM);events.bind(str(hypr/'.socket2.sock'));events.listen(1);events.settimeout(4)
            state={'done':False,'actions':[],'error':None}
            replies={'j/activewindow':{'address':'0xcafe','title':'Example Window'},'j/clients':[{'address':'0xcafe','mapped':True,'class':'fixture','title':'Example Window'}],'j/monitors':[],'j/activeworkspace':{'id':1},'j/workspaces':[{'id':1}],'j/devices':{'keyboards':[]}}
            def serve():
                try:
                    event,_=events.accept()
                    with event:
                        while not state['done']:
                            try:c,_=command.accept()
                            except socket.timeout:continue
                            with c:
                                c.settimeout(1);b=b''
                                while part:=c.recv(4096):b+=part
                                q=b.decode()
                                if q.startswith('/dispatch '):state['actions'].append(q);c.sendall(b'ok')
                                else:
                                    c.sendall(json.dumps(replies[q]).encode())
                                    if stale and q=='j/devices':
                                        replies['j/activewindow']={'address':'0xbeef','title':'Example Window'}
                                        replies['j/clients']=None if failed else [{'address':'0xbeef','mapped':True,'class':'fixture','title':'Example Window'}]
                                        event.sendall(b'closewindow>>cafe\n')
                except BaseException as e:state['error']=e
            thread=threading.Thread(target=serve);thread.start()
            env=dict(os.environ,XDG_CONFIG_HOME=str(cfg.parent),XDG_RUNTIME_DIR=tmp,HOME=tmp,HYPRLAND_INSTANCE_SIGNATURE='fixture');env.pop('NIRI_SOCKET',None)
            try:
                args=[binary,'--local-window-action-fixture','win Example']
                if refresh:args.append('refresh-paint' if repaint else 'refresh')
                result=subprocess.run(args,env=env,timeout=12)
                assert result.returncode==(2 if stale else 0),state
                assert state['actions']==([] if stale else ['/dispatch hl.dsp.focus({ window = "address:0xcafe" })']),state
            finally:
                state['done']=True;thread.join(2);command.close();events.close()
            assert state['error'] is None
    window_socket();window_socket(stale=True);window_socket(stale=True,refresh=True)
    window_socket(stale=True,failed=True);window_socket(stale=True,refresh=True,failed=True,repaint=True)
    print('PASS: actual Hyprland mock focus only for painted window, rejects stale replacement and failed snapshots before or during activation')

# Contextual providers coexist with exact applications, and remain inert until selection.
with tempfile.TemporaryDirectory() as tmp:
    root=pathlib.Path(tmp);cfg=root/'config'/'sangui';cfg.mkdir(parents=True)
    desktop=root/'applications';desktop.mkdir()
    (desktop/'calc-exact.desktop').write_text('[Desktop Entry]\nType=Application\nName=2+2\nExec=/bin/true\n')
    env=dict(os.environ,HOME=tmp,XDG_CONFIG_HOME=str(cfg.parent),XDG_DATA_HOME=tmp,XDG_DATA_DIRS=tmp,XDG_STATE_HOME=tmp,XDG_RUNTIME_DIR=tmp)
    env.pop('WAYLAND_DISPLAY',None);env.pop('WAYLAND_SOCKET',None)
    def run(*args,code=0):
        p=subprocess.run([binary,*args],env=env,capture_output=True,text=True,timeout=12);assert p.returncode==code,(args,p.returncode,p.stdout,p.stderr);return p.stdout
    def mixed(q):return run('--runner-results-fixture',q).splitlines()
    assert mixed('2+2')==['app:calc-exact.desktop']
    (cfg/'config.ini').write_text('[runner-providers]\ncalculator=true\nunits=true\ngoogle=true\n')
    assert mixed('2+2')[:2]==['app:calc-exact.desktop','calculator:4']
    assert mixed('(2+3)*4')[0]=='calculator:20'
    assert mixed('1 km to m')[0]=='units:1000 m'
    assert mixed('32 F to C')[0]=='units:0 C'
    assert not any(x.startswith('calculator:') for x in mixed('42'))
    assert not any(x.startswith('calculator:') for x in mixed('2+'))
    for query in ('audio mixer','звук','zvuk','audio mixr','settings audio mixer'):
        assert mixed(query)[0].startswith('settings:Audio mixer'),(query,mixed(query))
    assert mixed('g hello')==['provider:google']
    assert not any(x.startswith('provider:') for x in mixed('hello'))
    bindir=root/'bin';bindir.mkdir();log=root/'copy'
    fake=bindir/'wl-copy';fake.write_text('#!/bin/sh\n[ "$1" = --type ] && [ "$2" = "text/plain;charset=utf-8" ] && [ "$3" = -- ] && [ "$#" = 4 ] || exit 9\nprintf "%s" "$4" > "$COPY_LOG"\n');fake.chmod(0o700)
    env.update(PATH=str(bindir),COPY_LOG=str(log))
    assert not log.exists()
    run('--runner-copy-fixture','(2+3)*4','key')
    for _ in range(100):
        if log.exists():break
        time.sleep(.01)
    assert log.read_text()=='20';log.unlink()
    run('--runner-copy-fixture','1 km to m','click')
    for _ in range(100):
        if log.exists():break
        time.sleep(.01)
    assert log.read_text()=='1000 m';log.unlink()
    run('--runner-copy-fixture','(2+3)*4','stale',code=2);assert not log.exists()
    initial=(cfg/'config.ini').read_bytes()
    assert run('--runner-setting-fixture','звук')=='System services\tAudio mixer\n'
    assert run('--runner-setting-fixture','звук','click')=='System services\tAudio mixer\n'
    run('--runner-setting-fixture','звук','identity',code=2)
    assert (cfg/'config.ini').read_bytes()==initial
print('PASS: prefixless safe contextual rows and exact settings navigation without config mutation')
