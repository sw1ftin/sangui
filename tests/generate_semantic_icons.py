#!/usr/bin/env python3
"""Regenerate the trusted built-in icon registry and physical Cairo alpha masks.

Offline developer tool only. No shell/network/resources. Runtime never calls SVG
parsers. Inputs are the static SVGs checked into assets/ui-icons.
"""
import ctypes as C
import json
from pathlib import Path
import re
import xml.etree.ElementTree as ET

ROOT = Path(__file__).resolve().parents[1]
ASSETS = ROOT / 'assets/ui-icons'
M = json.loads((ASSETS / 'manifest.json').read_text())
ROLES = M['roles']
SIZES = (16, 24, 32, 48, 64, 96)
assert len(ROLES)==len(set(ROLES))==64
assert len(M['assets'])==86
assert all(re.fullmatch(r'[a-z-]+', role) for role in ROLES)
assert M['defaultPack']=='rail'

# Trusted source subset: no references, URL-bearing attributes, external entities,
# CSS, comments, processing instructions, fonts, arbitrary text or transforms.
ATTRS = {'svg': {'viewBox','width','height','fill','stroke','stroke-width','stroke-linecap','stroke-linejoin'},
         'g': {'fill','stroke'}, 'path': {'d','fill','stroke','stroke-width','stroke-linecap','stroke-linejoin','fill-rule'},
         'circle': {'cx','cy','r','stroke','fill','stroke-width'}, 'rect': {'x','y','width','height','rx','stroke','fill'}}
def svg_bytes(path):
    p=ASSETS/path
    assert p.resolve().is_relative_to(ASSETS.resolve()) and not p.is_symlink()
    b=p.read_bytes();assert len(b)<8192 and b'< !' not in b and b'<!' not in b and b'<?' not in b and b'&' not in b
    doc=ET.fromstring(b)
    assert doc.tag=='{http://www.w3.org/2000/svg}svg'
    for node in doc.iter():
        tag=node.tag.removeprefix('{http://www.w3.org/2000/svg}')
        assert tag in ATTRS and set(node.attrib)<=ATTRS[tag]
        assert not (node.text or '').strip() and not (node.tail or '').strip()
        for value in node.attrib.values():
            assert re.fullmatch(r'[A-Za-z0-9# .,+-]+',value)
            assert 'url' not in value.lower()
    return b

cairo=C.CDLL('libcairo.so.2');rsvg=C.CDLL('librsvg-2.so.2');gobj=C.CDLL('libgobject-2.0.so.0')
def bind(lib,name,result,*args):
    f=getattr(lib,name);f.restype=result;f.argtypes=args;return f
ptr=C.c_void_p; integer=C.c_int
surface=bind(cairo,'cairo_image_surface_create',ptr,integer,integer,integer)
context=bind(cairo,'cairo_create',ptr,ptr)
flush=bind(cairo,'cairo_surface_flush',None,ptr)
stride=bind(cairo,'cairo_image_surface_get_stride',integer,ptr)
data=bind(cairo,'cairo_image_surface_get_data',C.POINTER(C.c_ubyte),ptr)
destroy=bind(cairo,'cairo_destroy',None,ptr);destroy_surface=bind(cairo,'cairo_surface_destroy',None,ptr)
load=bind(rsvg,'rsvg_handle_new_from_data',ptr,ptr,C.c_size_t,ptr)
class Rect(C.Structure): _fields_=[('x',C.c_double),('y',C.c_double),('width',C.c_double),('height',C.c_double)]
render=bind(rsvg,'rsvg_handle_render_document',integer,ptr,ptr,C.POINTER(Rect),ptr)
unref=bind(gobj,'g_object_unref',None,ptr)
def mask_rle(svg,size):
    h=load(svg,len(svg),None);assert h
    s=surface(2,size,size);cr=context(s) # CAIRO_FORMAT_A8
    assert render(h,cr,C.byref(Rect(0,0,size,size)),None)
    flush(s);d=data(s);st=stride(s)
    pixels=bytes(d[y*st+x] for y in range(size) for x in range(size))
    destroy(cr);destroy_surface(s);unref(h)
    assert 0<sum(v!=0 for v in pixels)<size*size
    out=[];count=0;last=0
    for v in pixels:
        if count and (last!=v or count==255):out.extend((count,last));count=0
        last=v;count+=1
    if count:out.extend((count,last))
    return out

# Preserve existing built-in asset indices; append Weather's optional masks.
ids=sorted(M['assets'], key=lambda aid: (M['assets'][aid]['role'].startswith('weather-'), aid)); defaults=M['commonDefaults'].copy();defaults.update(M['packs'][0]['defaults'])
blob=[];rows=[]
for aid in ids:
    asset=M['assets'][aid];role=asset['role'];path=asset['path']
    assert aid.split(':')[1]==role and role in ROLES
    assert re.fullmatch(r'(common|variants/(rail|tile|gear))/[a-z-]+\.svg',path)
    svg=svg_bytes(path);spans=[]
    for size in SIZES:
        rle=mask_rle(svg,size);spans.append((len(blob),len(rle)));blob.extend(rle)
    rows.append('    {"'+aid+'", '+str(ROLES.index(role))+', {'+', '.join('{%d,%d}'%span for span in spans)+'}},')
lines=['/* Generated from assets/ui-icons by tests/generate_semantic_icons.py. */',
       'static const int physical_sizes[] = {'+', '.join(map(str,SIZES))+'};',
       'static const char *const roles[] = {'+', '.join(json.dumps(r) for r in ROLES)+'};',
       'static const int defaults[] = {'+', '.join(str(ids.index(defaults[r])) for r in ROLES)+'};',
       'static const unsigned char mask_data[] = {']
lines.extend('    '+','.join(map(str,blob[i:i+24]))+',' for i in range(0,len(blob),24))
lines+=['};','static const BuiltinIcon builtin_icons[] = {']+rows+['};','']
(ROOT/'native/semantic_icon_masks.inc').write_text('\n'.join(lines))
print(f'{len(ids)} icons at {len(SIZES)} physical sizes: {len(blob)} RLE bytes')
