#!/usr/bin/env python3
"""Actual native Start and Places-row pixels; all fixtures use local generated data."""
import os, pathlib, struct, subprocess, sys, tempfile, zlib
from preview import load_png
binary=pathlib.Path(sys.argv[1]).resolve()
def png(path,color):
    def chunk(t,x):return struct.pack('>I',len(x))+t+x+struct.pack('>I',zlib.crc32(t+x)&0xffffffff)
    width=32;data=b''.join(b'\0'+bytes(color)*width for _ in range(width))
    path.write_bytes(b'\x89PNG\r\n\x1a\n'+chunk(b'IHDR',struct.pack('>IIBBBBB',width,width,8,2,0,0,0))+chunk(b'IDAT',zlib.compress(data))+chunk(b'IEND',b''))
def crop(im,box,scale):
    w,h,rows=im;x0,y0,x1,y1=[x*scale for x in box]
    assert 0<=x0<x1<=w and 0<=y0<y1<=h
    return b''.join(row[3*x0:3*x1] for row in rows[y0:y1])
with tempfile.TemporaryDirectory() as tmp:
    root=pathlib.Path(tmp);cfg=root/'config'/'sangui';cfg.mkdir(parents=True,mode=0o700)
    data=root/'data';data.mkdir();state=root/'state';state.mkdir();project=root/'project';project.mkdir()
    env=dict(os.environ,XDG_CONFIG_HOME=str(cfg.parent),XDG_DATA_HOME=str(data),XDG_DATA_DIRS=str(data),XDG_STATE_HOME=str(state),HOME=tmp)
    env.pop('WAYLAND_DISPLAY',None);env.pop('WAYLAND_SOCKET',None)
    for theme,color in [('FixtureA',(230,40,50)),('FixtureB',(30,210,120))]:
        base=data/'icons'/theme;directory=base/'32x32'/'places';directory.mkdir(parents=True)
        (base/'index.theme').write_text('[Icon Theme]\nName='+theme+'\nDirectories=32x32/places\n[32x32/places]\nSize=32\nType=Fixed\nContext=Places\n')
        png(directory/'fixture-project.png',color)
    def configure(pack,override='',theme='FixtureA',custom='fixture-project'):
        (cfg/'semantic-icons.tsv').write_text('SANGUI-ICONS\t1\t'+pack+'\n'+override)
        (cfg/'config.ini').write_text(f'[appearance]\nicons={theme}\n[profile]\ndisplay_name=WWWWWWWWWWWWWWWWWWWW\n[start]\nplaces=home;downloads;documents;custom-demo;\n[start-place:custom-demo]\nlabel=Demo\npath={project}\nicon={custom}\n')
    def render(args):
        out=root/'render.png';subprocess.run([binary,*map(str,args),out],env=env,check=True);return load_png(out)
    for scale in (1,2):
        args=['--preview-start-design','home',620,620,scale]
        # Profile width is capped at 124 logical pixels, so Place slots begin at x139.
        boxes=[(139+i*34+7,588,139+i*34+27,608) for i in range(4)]
        configure('rail');rail=render(args)
        configure('tile');tile=render(args)
        configure('gear');gear=render(args)
        for box in boxes[:3]:
            assert len({crop(im,box,scale) for im in (rail,tile,gear)})==3,('pack did not affect builtin Place',scale,box)
        assert crop(rail,boxes[3],scale)==crop(gear,boxes[3],scale)
        configure('gear','place-home\tcommon:place-home\n');override=render(args)
        assert crop(override,boxes[0],scale)==crop(rail,boxes[0],scale)
        assert all(crop(override,b,scale)==crop(gear,b,scale) for b in boxes[1:])
        configure('gear',theme='FixtureB');system=render(args)
        assert crop(system,boxes[3],scale)!=crop(gear,boxes[3],scale),'XDG theme selection did not affect custom Place'
        assert all(crop(system,b,scale)==crop(gear,b,scale) for b in boxes[:3])
        settings_args=['--preview-settings-tab',16,0,scale,900]
        rowboxes=[(272,216+i*50,294,238+i*50) for i in range(4)]
        configure('rail');settings_rail=render(settings_args)
        configure('gear');settings_gear=render(settings_args)
        assert all(crop(settings_rail,b,scale)!=crop(settings_gear,b,scale) for b in rowboxes[:3])
        assert crop(settings_rail,rowboxes[3],scale)==crop(settings_gear,rowboxes[3],scale)
        local=root/'local.png';png(local,(140,45,230));configure('gear',custom=str(local));settings_local=render(settings_args)
        assert crop(settings_local,rowboxes[3],scale)!=crop(settings_gear,rowboxes[3],scale)
        assert all(crop(settings_local,b,scale)==crop(settings_gear,b,scale) for b in rowboxes[:3])
    configure('rail');before=root/'before.png';after=root/'after.png';reordered=root/'reordered.png'
    subprocess.run([binary,'--places-live-fixture',before,after,reordered],env=env,check=True)
    images=[load_png(x) for x in (before,after,reordered)];boxes=[(146+i*34,588,166+i*34,608) for i in range(4)]
    assert all(crop(images[0],b,1)!=crop(images[1],b,1) for b in boxes[:3]),'same open Start did not refresh pack'
    assert crop(images[1],boxes[2],1)==crop(images[2],boxes[0],1),'same open Start did not refresh reordered Places'
    assert crop(images[1],boxes[0],1)==crop(images[2],boxes[2],1)

print('PASS: native Start built-in Place pack variants, independent role override, custom XDG icon theme at 1×/2×')
