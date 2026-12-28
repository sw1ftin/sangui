import os, pathlib, subprocess, sys, tempfile
from PIL import Image, ImageChops

exe = pathlib.Path(sys.argv[1]).resolve()
assert exe.is_file(), 'native renderer has not been built'
with tempfile.TemporaryDirectory() as work:
    root = pathlib.Path(work)
    config = root/'sangui'; config.mkdir()
    ini = config/'config.ini'
    env = dict(os.environ, XDG_CONFIG_HOME=work)
    env.pop('WAYLAND_DISPLAY',None)
    def render(state,w=1920,h=1080,scale=1):
        output = root/f'{state}-{w}-{h}-{scale}.png'
        subprocess.run([exe,'--preview',str(w),str(h),str(scale),state,output],env=env,check=True)
        im=Image.open(output).convert('RGBA'); assert im.size==(w*scale,h*scale)
        assert im.getchannel('A').getextrema()==(255,255)
        return im
    ini.write_text('[lockscreen]\nbackground=solid\n')
    start = render('idle')
    ru = render('idle-ru')
    unknown=render('idle-unknown')
    assert ImageChops.difference(start.convert('RGB'),ru.convert('RGB')).getbbox(), 'EN/RU markers visibly differ'
    assert ImageChops.difference(ru.convert('RGB'),unknown.convert('RGB')).getbbox(), 'unknown must not fabricate a language'
    error = render('error')
    assert ImageChops.difference(start.convert('RGB'),error.convert('RGB')).getbbox(), 'feedback must visibly change'
    assert start.getpixel((0,0)) == (24,26,36,255)
    for scale in (1,2):
        idle=render('idle',640,480,scale)
        hidden=render('idle-hidden',640,480,scale)
        hidden_ru=render('idle-hidden-ru',640,480,scale)
        assert idle.getpixel((165*scale,290*scale))!=idle.getpixel((5*scale,5*scale))
        assert hidden.getpixel((165*scale,290*scale))==hidden.getpixel((5*scale,5*scale))
        assert ImageChops.difference(hidden.convert('RGB'),hidden_ru.convert('RGB')).getbbox()
    ini.write_text('[lockscreen]\nbackground=solid\nidle_hide=false\n')
    assert ImageChops.difference(render('idle',640,480).convert('RGB'),render('idle-hidden',640,480).convert('RGB')).getbbox() is None
    ini.write_text('[lockscreen]\nbackground=solid\nmotion=false\n')
    assert ImageChops.difference(render('idle-mid',640,480).convert('RGB'),render('idle-hidden',640,480).convert('RGB')).getbbox() is None
    render('caps',240,320,2)
    ini.write_text('[appearance]\ntheme=Paper\n[lockscreen]\nbackground=solid\nclock=false\ndate=false\nalignment=right\n')
    paper=render('idle',720,960)
    assert paper.getpixel((0,0)) == (245,241,235,255)
    ini.write_text('[lockscreen]\nbackground=solid\nmotion=true\nduration=140\n')
    final=render('error',720,480);mid=render('error-mid',720,480)
    assert ImageChops.difference(final.convert('RGB'),mid.convert('RGB')).getbbox(), 'active error shake shifts field'
    ini.write_text('[lockscreen]\nbackground=solid\nmotion=false\n')
    still=render('error-mid',720,480);final=render('error',720,480)
    assert ImageChops.difference(still.convert('RGB'),final.convert('RGB')).getbbox() is None, 'reduced motion is static'
    bright=root/'bright.png';Image.new('RGB',(640,480),'white').save(bright)
    ini.write_text(f'[wallpaper]\nselected={bright}\nauto_palette=true\n[lockscreen]\nbackground=wallpaper\ndim=0\nblur=5\n')
    white=render('idle',640,480)
    assert max(white.getpixel((0,0))[:3])<=108, 'wallpaper dim clamps for clock contrast'
    if '--bundled-assets' in sys.argv[2:]:
        # Isolate Sangui's XDG wallpaper fallbacks, but keep the shared MIME
        # database: GdkPixbuf needs it to identify JPEG files even by signature.
        empty=root/'empty-data'; empty.mkdir()
        system_dirs=(env.get('XDG_DATA_DIRS') or '/usr/local/share:/usr/share').split(os.pathsep)
        mime=next((pathlib.Path(d)/'mime' for d in system_dirs if d and
                   (pathlib.Path(d)/'mime/mime.cache').is_file()),None)
        assert mime is not None, 'shared-mime-info database is required for JPEG rendering'
        (empty/'mime').symlink_to(mime,target_is_directory=True)
        env.update(XDG_DATA_HOME=str(empty), XDG_DATA_DIRS=str(empty))
        assert (exe.parent/'assets/pulse.jpg').is_file()
        assert (exe.parent/'assets/pulse-angular.jpg').is_file()
        def builtin(name):
            ini.write_text(f'[wallpaper]\nselected={name}\nauto_palette=false\n[lockscreen]\nbackground=wallpaper\ndim=58\nblur=0\n')
            return render('idle',640,480)
        pulse=builtin('Pulse'); angular=builtin('Pulse Angular')
        ini.write_text('[lockscreen]\nbackground=solid\n')
        solid=render('idle',640,480)
        # Compare a corner of the background, not the clock or text palette.
        def corner(image): return image.convert('RGB').crop((0,0,96,96))
        assert ImageChops.difference(corner(pulse),corner(solid)).getbbox(), 'Pulse must render its bundled JPEG'
        assert ImageChops.difference(corner(angular),corner(solid)).getbbox(), 'Pulse Angular must render its bundled JPEG'
        assert ImageChops.difference(corner(pulse),corner(angular)).getbbox(), 'bundled wallpaper choices must visibly differ'
    for arg in ('bad','-1','90000'):
        result=subprocess.run([exe,'--preview',arg,'320','1','idle',root/'invalid.png'],env=env)
        assert result.returncode!=0 and not (root/'invalid.png').exists()
print('native preview smoke: dimensions, opacity, state changes, theme, narrow/2x, invalid input')
