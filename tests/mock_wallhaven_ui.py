#!/usr/bin/env python3
"""Actual Sangui UI; only the explicitly compiled network-free fixture binary is accepted."""
import json,os,socket,subprocess,sys,tempfile,shutil,time
from pathlib import Path
from PIL import Image
from mock_wallpaper_gallery import Gallery,png

FIXTURE='''#!/usr/bin/env python3
import json,os,sys,urllib.parse
from pathlib import Path
root=Path(os.environ['SANGUI_WALLHAVEN_FIXTURE']).parent
url=sys.argv[-1];u=urllib.parse.urlparse(url)
with (root/'requests').open('a') as f:f.write(url+'\\n')
if u.hostname=='wallhaven.cc':
 q=urllib.parse.parse_qs(u.query);assert q['purity']==['100'] and q['q']==['space']
 page=int(q['page'][0]);ids=['ab1234','ab1235'] if page==1 else ['ab1236']
 data=[]
 for id in ids:
  data.append(dict(id=id,purity='sfw',dimension_x=160,dimension_y=90,file_size=(root/'full.png').stat().st_size,file_type='image/png',path=f'https://w.wallhaven.cc/full/ab/wallhaven-{id}.png',thumbs=dict(large=f'https://th.wallhaven.cc/lg/ab/{id}.jpg')))
 data.append(dict(id='ab9999',purity='nsfw'))
 sys.stdout.write(json.dumps(dict(data=data,meta=dict(current_page=page,last_page=2))))
elif u.hostname=='th.wallhaven.cc':
 assert '9999' not in u.path;sys.stdout.buffer.write((root/'thumb.jpg').read_bytes())
elif u.hostname=='w.wallhaven.cc':
 assert '9999' not in u.path;sys.stdout.buffer.write((root/'full.png').read_bytes())
else:raise AssertionError(url)
'''

def exercise(binary,scale,w,h):
    with tempfile.TemporaryDirectory() as d:
        root=Path(d);assets=root/'assets';assets.mkdir();exe=root/'sangui';shutil.copy2(binary,exe)
        png(assets/'pulse.jpg',(192,48,32));png(root/'full.png',(40,130,220));Image.new('RGB',(160,90),(40,130,220)).save(root/'thumb.jpg',quality=95)
        fixture=root/'fixture';fixture.write_text(FIXTURE);fixture.chmod(0o700)
        cfg=root/'cfg'/'sangui'/'config.ini';cfg.parent.mkdir(parents=True);cfg.write_text('[wallpaper]\nmanaged=false\n')
        a,b=socket.socketpair();env=dict(os.environ,HOME=d,XDG_CONFIG_HOME=str(root/'cfg'),XDG_STATE_HOME=d,XDG_DATA_HOME=str(root/'data'),XDG_RUNTIME_DIR=d,WAYLAND_SOCKET=str(a.fileno()),SANGUI_WALLHAVEN_FIXTURE=str(fixture))
        for k in ('WAYLAND_DISPLAY','DBUS_SESSION_BUS_ADDRESS','NIRI_SOCKET','HYPRLAND_INSTANCE_SIGNATURE'):env.pop(k,None)
        p=subprocess.Popen([str(exe),'wallpapers'],env=env,pass_fds=(a.fileno(),),stderr=subprocess.PIPE,stdout=subprocess.PIPE);a.close();g=Gallery(b,scale,w,h,True)
        def requests():return (root/'requests').read_text().splitlines() if (root/'requests').exists() else []
        def click(x,y):
            old=len(g.frames);g.click(x,y);g.until_frames(old+1);g.settle(.08)
        try:
            g.until_frames(1);g.focus();assert not requests()
            click(194 if w<420 else 235,64);assert not requests()
            click(w//2,h//2+68);assert not requests()
            g.click(60,65);g.settle(.08)
            for k in (31,25,30,46,18):
                old=len(g.frames);g.key(k);g.until_frames(old+1);g.settle(.03)
            g.settle(.18);assert not requests()
            click(w-54,65)
            g.await_condition(lambda:len(requests())>=2,'search did not submit and visible thumbnail did not load')
            g.await_condition(lambda:g.pixel(w//2 if w<420 else 80,165) and g.pixel(w//2 if w<420 else 80,165)[2]>180,'decoded visible thumbnail never painted')
            assert all('9999' not in x for x in requests())
            if w<420:
                assert not any('ab1235.jpg' in x for x in requests()),'offscreen thumbnail requested'
                assert g.pixel(w-9,140)!=g.pixel(w-2,140),'overflow scroll indicator not painted'
            assert 'selected=' not in cfg.read_text();click(80,165);assert 'selected=' not in cfg.read_text()
            click(w-136,h-31)
            path=root/'data'/'sangui'/'wallpapers'/'wallhaven'/'wallhaven-ab1234.png'
            g.await_condition(lambda:path.exists(),'explicit Save did not persist selected image')
            assert path.read_bytes()==(root/'full.png').read_bytes() and 'selected=' not in cfg.read_text()
            click(w-55,h-31)
            g.await_condition(lambda:'selected='+str(path) in cfg.read_text(),'explicit Apply did not set selected image')
            click(w-55,102)
            g.await_condition(lambda:any('page=2' in x for x in requests()),'Load more did not append next page')
            assert all('9999' not in x for x in requests())
            click(w-55,26);g.settle(.2);n=len(requests());g.settle(.2);assert len(requests())==n
            g.key(1);assert p.wait(timeout=4)==0,p.stderr.read()
        finally:
            if p.poll() is None:p.kill();p.wait()
            g.close();b.close()

if __name__=='__main__':
    if len(sys.argv)!=2 or 'wallhaven-ui-fixture' not in Path(sys.argv[1]).name or b'SANGUI_WALLHAVEN_FIXTURE\0' not in Path(sys.argv[1]).read_bytes():raise SystemExit('pass the separately compiled wallhaven-ui-fixture binary only')
    for scale,w,h in ((1,900,640),(2,320,300)):exercise(Path(sys.argv[1]).resolve(),scale,w,h)
    print('PASS: opt-in and explicit search, SFW filtering, bounded visible previews, explicit Save and Apply, appended results and no requests after leaving')
