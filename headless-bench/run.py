#!/usr/bin/env python3
"""Disposable CPU-only Wayland comparison. No network, real user state or GPU."""
import base64
import json
import os
import pathlib
import signal
import statistics
import subprocess as sp
import sys
import tempfile
import time
import tomllib
import traceback
from PIL import Image, ImageChops

TRIALS = 3
SECONDS = 10
HZ = os.sysconf('SC_CLK_TCK')
P = pathlib.Path

SANGUI_CFG = '''[panel]
modules=runner;clock;
labels=false
[zones]
runner=0
clock=2
[wallpaper]
managed=false
auto_palette=false
[appearance]
motion=true
[runner]
position=center
[desktop-widgets]
enabled=false
[clipboard]
enabled=false
[notifications]
enabled=false
[clock]
show_date=false
[theme_export]
hyprland=false
'''
NOCTALIA_CFG = '''[shell]
telemetry_enabled = false
offline_mode = true
setup_wizard_enabled = false
polkit_agent = false
clipboard_enabled = false
[shell.panel]
launcher_placement = "floating"
launcher_position = "center"
[shell.launcher]
layout = "simple"
track_usage = false
sort_by_usage = false
fetch_exchange_rates = false
categories = false
show_app_origin_indicator = false
[wallpaper]
enabled = false
[desktop_widgets]
enabled = false
[lockscreen]
enabled = false
[system.monitor]
enabled = false
[weather]
enabled = false
[calendar]
enabled = false
[idle.behavior.lock]
enabled = false
[idle.behavior.screen-off]
enabled = false
[bar.main]
position = "bottom"
thickness = 40
margin_ends = 0
margin_edge = 0
radius = 0
background_opacity = 0.96
compositor_blur = false
shadow = false
reserve_space = true
start = ["launcher"]
center = []
end = ["clock"]
[widget.clock]
format = "{:%H:%M}"
show_glyph = false
[dock]
enabled = false
[plugins]
enabled = []
auto_update = "none"
'''
SWAY_CFG = '''xwayland disable
output * mode 1920x1080@60Hz scale 1 bg "#273142" solid_color
focus_follows_mouse no
default_border none
default_floating_border none
seat seat0 fallback true
'''

def emit(tag, x):
    print(tag, json.dumps(x, sort_keys=True), flush=True)

def run(cmd, env, timeout=10):
    return sp.check_output(cmd, env=env, stderr=sp.PIPE, timeout=timeout, text=True)

def pidstat(pid):
    try:
        f = (P('/proc')/str(pid)/'stat').read_text()
        v = f[f.rfind(')')+2:].split()
        return int(v[1]), int(v[3]), int(v[19]), int(v[11])+int(v[12]), v[0]
    except (OSError, ValueError, IndexError):
        return None

def proc_sample(root):
    stats = {int(p.name): pidstat(int(p.name)) for p in P('/proc').iterdir() if p.name.isdigit()}
    stats = {p:v for p,v in stats.items() if v is not None}
    if root not in stats or stats[root][4] in ('Z','X','x'):
        raise RuntimeError(f'missing or dead process root {root}')
    members = {root} | {p for p,v in stats.items() if v[1] == root}
    while True:
        children = {p for p,v in stats.items() if v[0] in members}
        if children <= members:
            break
        members |= children
    # Zombies have no address space; smaps_rollup reports ESRCH. Never
    # discard a live process, and track dead identities for CPU stability.
    dead=sorted((p,stats[p][2]) for p in members if stats[p][4] in ('Z','X','x'))
    members={p for p in members if stats[p][4] not in ('Z','X','x')}
    mem = [0,0]
    ticks = 0
    identities = []
    for p in sorted(members):
        v = stats[p]
        try:
            rollup=(P('/proc')/str(p)/'smaps_rollup').read_text()
        except OSError as exc:
            raise RuntimeError(f'live PID {p} state={v[4]} smaps_rollup read failed: {exc}; now={pidstat(p)}') from exc
        f = dict((line.split(':',1)[0], line.split(':',1)[1].strip().split()[0])
                 for line in rollup.splitlines()
                 if line.startswith(('Pss:', 'Rss:')))
        fresh = pidstat(p)
        if fresh is None or fresh[2] != v[2] or fresh[4] in ('Z','X','x'):
            raise RuntimeError('process changed during sampling')
        identities.append((p,v[2]))
        mem[0] += int(f['Pss'])
        mem[1] += int(f['Rss'])
        ticks += fresh[3]
    return {'at':time.monotonic(), 'members':identities, 'dead':dead, 'ticks':ticks, 'pss_kib':mem[0], 'rss_kib':mem[1]}

def measure(shell, compositor, env, scenario, label):
    start = time.monotonic()
    records = {'shell':[], 'compositor':[]}
    for i in range(SECONDS+1):
        time.sleep(max(0,start+i-time.monotonic()))
        records['shell'].append(proc_sample(shell.pid))
        records['compositor'].append(proc_sample(compositor.pid))
    for kind, samples in records.items():
        first,last = samples[0],samples[-1]
        stable = all(s['members']==first['members'] for s in samples)
        # Do not silently drop races or churn. Steady state only.
        cpu_stable=stable and all(s['dead']==first['dead'] for s in samples) and last['ticks']>=first['ticks']
        cpu = (last['ticks']-first['ticks']) / HZ / (last['at']-first['at']) * 100 if cpu_stable else None
        emit('RESULT',{'trial':label,'scenario':scenario,'kind':kind,'stable':stable,'cpu_stable':cpu_stable,
             'pss_kib':statistics.median(s['pss_kib'] for s in samples) if stable else None,
             'rss_kib':statistics.median(s['rss_kib'] for s in samples) if stable else None,
             'cpu_core_pct':cpu,'samples':samples})

def screen(path, env):
    run(['grim','-o',env['BENCH_OUTPUT'],str(path)],env)
    im = Image.open(path).convert('RGB')
    if im.size != (1920,1080):
        raise RuntimeError('unexpected image dimensions')
    return im

def proof(path, label):
    emit('SCREEN', {'label':label,'png_b64':base64.b64encode(path.read_bytes()).decode('ascii')})

def changed(a,b,region):
    red,green,blue=ImageChops.difference(a.crop(region),b.crop(region)).split()
    diff=ImageChops.lighter(ImageChops.lighter(red,green),blue)
    return sum(diff.histogram()[12:])

def find_windows(node):
    result=[]
    if node.get('app_id') in ('bench-a','bench-b'):
        result.append((node['app_id'],node['rect']))
    for child in node.get('nodes',[])+node.get('floating_nodes',[]):
        result += find_windows(child)
    return result

def trial(name, index):
    started=[]
    logs=[]
    with tempfile.TemporaryDirectory(prefix='shell-bench-') as tmp:
        wd=P(tmp)
        env=dict(os.environ)
        for var, directory in [('HOME','home'),('XDG_CONFIG_HOME','config'),('XDG_STATE_HOME','state'),('XDG_CACHE_HOME','cache'),('XDG_DATA_HOME','data'),('XDG_RUNTIME_DIR','run')]:
            d=wd/directory; d.mkdir(mode=0o700); env[var]=str(d)
        env.update({'XDG_SESSION_TYPE':'wayland','XDG_CURRENT_DESKTOP':'sway','XDG_SESSION_DESKTOP':'sway',
                    'LIBGL_ALWAYS_SOFTWARE':'1','GALLIUM_DRIVER':'llvmpipe','WLR_BACKENDS':'headless','WLR_HEADLESS_OUTPUTS':'1',
                    'WLR_RENDERER':'pixman','WLR_LIBINPUT_NO_DEVICES':'1','LANG':'C.UTF-8','TZ':'UTC',
                    'XDG_DATA_DIRS':'/opt/sangui/usr/share:/usr/local/share:/usr/share'})
        # No inherited bus or display. Launch a private bus on this trial's runtime dir.
        for var in ['DBUS_SESSION_BUS_ADDRESS','DBUS_SYSTEM_BUS_ADDRESS','WAYLAND_DISPLAY','DISPLAY','SWAYSOCK']:
            env.pop(var,None)
        def launch(cmd, log):
            file=wd/log; logs.append(file)
            with file.open('wb') as out:
                p=sp.Popen(cmd,env=env,stdin=sp.DEVNULL,stdout=out,stderr=sp.STDOUT,start_new_session=True)
            started.append(p)
            return p
        label=f'{name}-{index}'
        try:
            emit('TRIAL', {'id':label,'sangui_config':SANGUI_CFG,'noctalia_config':NOCTALIA_CFG})
            # The rootless container has no system bus. Only this trial's explicit private bus exists.
            addr=f'unix:path={env["XDG_RUNTIME_DIR"]}/bus'
            dbus=launch(['dbus-daemon','--session','--nofork','--address='+addr],'bus.log')
            env['DBUS_SESSION_BUS_ADDRESS']=addr
            (wd/'sway.conf').write_text(SWAY_CFG)
            sway=launch(['sway','-c',str(wd/'sway.conf')],'sway.log')
            for i in range(100):
                socks=list((wd/'run').glob('sway-ipc.*.sock'))
                displays=[p for p in (wd/'run').glob('wayland-*') if not p.name.endswith('.lock')]
                if len(socks)==1 and len(displays)==1:
                    env['SWAYSOCK']=str(socks[0]); env['WAYLAND_DISPLAY']=displays[0].name
                    break
                if sway.poll() is not None:
                    raise RuntimeError('sway exited')
                time.sleep(.1)
            else: raise RuntimeError('no Wayland or Sway socket')
            outputs=json.loads(run(['swaymsg','-t','get_outputs','-r'],env))
            active=[o for o in outputs if o['active']]
            if not active:
                # Newer wlroots may start with no virtual outputs; explicit Sway
                # create_output is supported in the headless backend.
                run(['swaymsg','create_output'],env)
                time.sleep(1)
                outputs=json.loads(run(['swaymsg','-t','get_outputs','-r'],env))
                active=[o for o in outputs if o['active']]
            emit('OUTPUT',outputs)
            assert len(active)==1 and active[0]['name'].startswith('HEADLESS-') and active[0]['scale']==1
            env['BENCH_OUTPUT']=active[0]['name']
            assert active[0]['current_mode']['width']==1920 and active[0]['current_mode']['height']==1080
            # Two identical terminal clients, independent of both measured process trees.
            for suffix in ['a','b']:
                launch(['foot','--config=/dev/null',f'--title=Benchmark-{suffix}',f'--app-id=bench-{suffix}',
                        '/bin/sh','-c',f'printf "Benchmark window {suffix}\\n"; exec sleep 600'],f'foot-{suffix}.log')
                time.sleep(.5)
            time.sleep(2)
            tree=json.loads(run(['swaymsg','-t','get_tree','-r'],env))
            windows=find_windows(tree)
            emit('WINDOWS',windows)
            assert sorted(w[0] for w in windows)==['bench-a','bench-b']
            base=screen(wd/'base.png',env)
            proof(wd/'base.png',label+'-base')
            # Actual daemon, not a native preview or fixture.
            cfg=wd/'config'/name; cfg.mkdir()
            if name=='sangui':
                (cfg/'config.ini').write_text(SANGUI_CFG)
                shell=launch(['sangui'],'shell.log')
                toggle=['sangui','runner']
            else:
                (cfg/'config.toml').write_text(NOCTALIA_CFG)
                emit('CONFIG_VALIDATE',run(['noctalia','config','validate',str(cfg/'config.toml')],env))
                shell=launch(['noctalia'],'shell.log')
                toggle=['noctalia','msg','panel-toggle','launcher']
            time.sleep(7)
            if shell.poll() is not None: raise RuntimeError('shell exited before measurement')
            if name=='noctalia':
                effective={}
                for key in ['shell.setup_wizard_enabled','shell.offline_mode','shell.clipboard_enabled',
                            'wallpaper.enabled','system.monitor.enabled','bar.main.position','bar.main.thickness',
                            'bar.main.start','bar.main.center','bar.main.end','bar.main.reserve_space','shell.launcher.layout']:
                    effective[key]=run(['noctalia','msg','config-get',key],env).strip()
                emit('CONFIG_EFFECTIVE',effective)
                for key, wanted in [('bar.main.start',['launcher']),('bar.main.center',[]),('bar.main.end',['clock'])]:
                    if tomllib.loads('v='+effective[key])['v'] != wanted:
                        raise RuntimeError(f'effective config mismatch: {key}')
                for key, wanted in [('shell.setup_wizard_enabled',False),('shell.offline_mode',True),
                                    ('shell.clipboard_enabled',False),('wallpaper.enabled',False),
                                    ('system.monitor.enabled',False),('bar.main.position','bottom'),
                                    ('bar.main.thickness',40),('bar.main.reserve_space',True),('shell.launcher.layout','simple')]:
                    if tomllib.loads('v='+effective[key])['v'] != wanted:
                        raise RuntimeError(f'effective config mismatch: {key}')
            live_tree=json.loads(run(['swaymsg','-t','get_tree','-r'],env))
            live_windows=find_windows(live_tree)
            emit('IDLE_WINDOWS',live_windows)
            assert sorted(w[0] for w in live_windows)==['bench-a','bench-b']
            assert all(rect['y']==0 and rect['height']==1040 for _,rect in live_windows), '40px bottom bar did not reserve expected space'
            idle=screen(wd/'idle.png',env)
            proof(wd/'idle.png',label+'-idle')
            # Visible panel is required. Screenshots are retained for independent visual review.
            panel_change=changed(base,idle,(0,1040,1920,1080))
            emit('PANEL_DIFF', {'trial':label,'pixels':panel_change})
            if panel_change < 5000: raise RuntimeError('no visible panel change')
            measure(shell,sway,env,'idle',label)
            try:
                run(toggle,env)
                time.sleep(3)
                opened=screen(wd/'launcher.png',env)
                proof(wd/'launcher.png',label+'-launcher')
                launcher_change=changed(idle,opened,(0,0,1920,1040))
                emit('LAUNCHER_DIFF', {'trial':label,'pixels':launcher_change})
                if launcher_change < 4000:
                    raise RuntimeError('launcher not visibly open')
                measure(shell,sway,env,'launcher_static',label)
            except Exception as e:
                emit('NA',{'trial':label,'scenario':'launcher_static','reason':repr(e)})
            return True
        except Exception as e:
            emit('NA',{'trial':label,'scenario':'trial','reason':repr(e),'traceback':traceback.format_exc()})
            return False
        finally:
            # Stop only processes created for this synthetic trial.
            for p in reversed(started):
                try: os.killpg(p.pid,signal.SIGTERM)
                except ProcessLookupError: pass
            for p in reversed(started):
                try: p.wait(timeout=2)
                except sp.TimeoutExpired:
                    try: os.killpg(p.pid,signal.SIGKILL)
                    except ProcessLookupError: pass
                    p.wait()
            for file in logs:
                if file.exists():
                    emit('LOG',{'trial':label,'file':file.name,'tail':file.read_bytes()[-20000:].decode(errors='replace')})

if __name__=='__main__':
    emit('META',{'packages':P('/opt/package-versions.txt').read_text(),'uname':os.uname().sysname+' '+os.uname().release,
                 'cpu':next((x for x in P('/proc/cpuinfo').read_text().splitlines() if x.startswith('model name')),'unknown'),
                 'cpu_count':os.cpu_count(),'compositor':'Sway headless pixman, llvmpipe for clients',
                 'duration_s':SECONDS,'trial_count':TRIALS,'cpu_proc_scope':'root+recursive descendants+same SID; independently launched D-Bus and foot clients excluded; compositor includes its swaybg descendant; no physical GPU or refresh timing'})
    count={'sangui':0,'noctalia':0}
    for i in range(TRIALS):
        order=['sangui','noctalia'] if i%2==0 else ['noctalia','sangui']
        for name in order:
            count[name] += trial(name,i+1)
    emit('DONE',count)
    sys.exit(0 if all(v==TRIALS for v in count.values()) else 1)
