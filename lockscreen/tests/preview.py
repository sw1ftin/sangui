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
    for arg in ('bad','-1','90000'):
        result=subprocess.run([exe,'--preview',arg,'320','1','idle',root/'invalid.png'],env=env)
        assert result.returncode!=0 and not (root/'invalid.png').exists()
print('native preview smoke: dimensions, opacity, state changes, theme, narrow/2x, invalid input')
