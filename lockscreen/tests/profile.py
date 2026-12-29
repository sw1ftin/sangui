"""Synthetic local profile previews only. No account data or real avatar access."""
import hashlib, os, pathlib, struct, subprocess, sys, tempfile
from PIL import Image, ImageChops

exe=pathlib.Path(sys.argv[1]).resolve()
with tempfile.TemporaryDirectory() as work:
 root=pathlib.Path(work);cfg=root/'sangui';cfg.mkdir();ini=cfg/'config.ini';env=dict(os.environ,XDG_CONFIG_HOME=work);env.pop('WAYLAND_DISPLAY',None);env.pop('WAYLAND_SOCKET',None)
 def render(label,profile='',w=640,h=480,scale=1):
  ini.write_text('[lockscreen]\nbackground=solid\nclock=false\ndate=false\n'+profile)
  before=hashlib.sha256(ini.read_bytes()).digest();out=root/f'{label}.png'
  subprocess.run([exe,'--preview',str(w),str(h),str(scale),'idle',out],env=env,check=True,timeout=8)
  assert hashlib.sha256(ini.read_bytes()).digest()==before,'profile preview must not write config'
  im=Image.open(out).convert('RGBA');assert im.size==(w*scale,h*scale) and im.getchannel('A').getextrema()==(255,255)
  return im.convert('RGB')
 def equal(a,b):return ImageChops.difference(a,b).getbbox() is None
 def green(im):
  d=im.tobytes();return sum(1 for r,g,b in zip(d[0::3],d[1::3],d[2::3]) if g>180 and r<45 and b<65)
 avatar=root/'fixture.png';Image.new('RGB',(128,96),(13,212,37)).save(avatar)
 jpeg=root/'fixture.jpg';Image.new('RGB',(96,128),(13,212,37)).save(jpeg,quality=95)
 corrupt=root/'corrupt.png';corrupt.write_bytes(b'\x89PNG\r\n\x1a\n'+b'broken')
 huge=root/'huge.png';huge.write_bytes(b'\x89PNG\r\n\x1a\n'+struct.pack('>I',13)+b'IHDR'+struct.pack('>II',100000,100000)+b'\x08\x02\x00\x00\x00')
 huge_jpeg=root/'huge.jpg';huge_jpeg.write_bytes(b'\xff\xd8\xff\xc0'+struct.pack('>H',11)+b'\x08'+struct.pack('>HH',65535,65535)+b'\x01\x01\x11\x00')
 symlink=root/'link.png';symlink.symlink_to(avatar)
 big=root/'oversize.png';big.write_bytes(b'\x89PNG\r\n\x1a\n');os.truncate(big,8*1024*1024+1)
 fifo=root/'fifo.png';os.mkfifo(fifo)
 def profile(name='',path='',on=True):return f'[profile]\nlock_greeting={"true" if on else "false"}\ndisplay_name={name}\navatar_path={path}\n'
 base=render('base');off=render('off',profile('Fixture',avatar,False));assert equal(base,off)
 assert equal(base,render('empty',profile()))
 assert equal(base,render('invalid-name',profile('bad\\nname')))
 assert equal(base,render('long-name',profile('x'*129)))
 assert equal(base,render('more-than-64-codepoints',profile('x'*65)))
 assert equal(base,render('off-fifo',profile('Fixture',fifo,False)))
 welcome=render('name',profile('Fixture'));assert not equal(base,welcome)
 img=render('png',profile('Fixture',avatar));assert green(img)>200 and not equal(welcome,img)
 jpg=render('jpg',profile('Fixture',jpeg));assert green(jpg)>200
 invalid=render('corrupt',profile('Fixture',corrupt));assert green(invalid)==0 and not equal(welcome,invalid)
 for i,path in enumerate([huge,huge_jpeg,symlink,big,fifo,'https://invalid.example/avatar.png','relative.png']):assert equal(invalid,render(f'fallback-{i}',profile('Fixture',path))),path
 atlas=root/'atlas.png';tiles=Image.new('RGB',(576,384),(212,13,37));tiles.paste((13,212,37),(0,0,96,96));tiles.save(atlas)
 assert green(render('animated-poster',profile('Fixture',atlas)+'avatar_animated=true\n'))>200
 assert equal(invalid,render('wrong-atlas',profile('Fixture',avatar)+'avatar_animated=true\n'))
 assert green(render('avatar-only',profile('',avatar)))>200
 assert green(render('2x-narrow',profile('Fixture',avatar),240,320,2))>100
 render('tiny-long-name',profile('x'*64,avatar),120,180,1)
 print('profile: opt-out, empty/invalid/long name, native PNG/JPEG, neutral corrupt/huge/symlink/FIFO/URI fallback, 2x/narrow, no writes')
