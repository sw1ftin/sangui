#!/usr/bin/env python3
"""Exercise the actual screenshot editor input/render pipeline over a socketpair."""
import array
import ctypes
import os
import socket
import struct
import subprocess
import sys
import tempfile
import time
from pathlib import Path
from mock_wayland import Server, HEADER, words, read_string

WIDTH, HEIGHT, CANVAS_Y = 960, 720, 108

def keymap_fd():
    lib = ctypes.CDLL("libxkbcommon.so.0")
    libc = ctypes.CDLL(None)
    class Names(ctypes.Structure):
        _fields_ = [(name,ctypes.c_char_p) for name in ("rules","model","layout","variant","options")]
    lib.xkb_context_new.restype = ctypes.c_void_p
    lib.xkb_keymap_new_from_names.argtypes = [ctypes.c_void_p, ctypes.POINTER(Names), ctypes.c_int]
    lib.xkb_keymap_new_from_names.restype = ctypes.c_void_p
    lib.xkb_keymap_get_as_string.argtypes = [ctypes.c_void_p, ctypes.c_int]
    lib.xkb_keymap_get_as_string.restype = ctypes.c_void_p
    lib.xkb_keymap_unref.argtypes = [ctypes.c_void_p]
    lib.xkb_context_unref.argtypes = [ctypes.c_void_p]
    libc.free.argtypes = [ctypes.c_void_p]
    context = lib.xkb_context_new(0)
    names = Names(None,None,b"us,ru",None,None)
    keymap = lib.xkb_keymap_new_from_names(context, ctypes.byref(names), 0)
    assert keymap
    ptr = lib.xkb_keymap_get_as_string(keymap, 1)
    data = ctypes.string_at(ptr) + b"\0"
    libc.free(ptr); lib.xkb_keymap_unref(keymap); lib.xkb_context_unref(context)
    fd = os.memfd_create("editor-test-keymap")
    os.write(fd, data); os.lseek(fd, 0, os.SEEK_SET)
    return fd, len(data)

class Editor(Server):
    def __init__(self, conn, scale):
        super().__init__(conn)
        self.scale = scale
        self.keyboard = None
        self.shapes = []
        self.globals.append((6, "wp_cursor_shape_manager_v1", 1))

    def request(self, oid, op, p):
        kind = self.objects[oid]
        vals = struct.unpack("=" + "I" * (len(p)//4), p)
        if kind == "registry" and op == 0:
            iface, after = read_string(p, 4)
            if iface == "wl_seat":
                version, new = struct.unpack_from("=II", p, after)
                self.objects[new] = iface; self.send(new, 0, words(3)); return
        if kind == "wl_seat" and op == 1:
            self.keyboard = vals[0]; self.objects[self.keyboard] = "keyboard"
            fd, n = keymap_fd(); data = words(1, n)
            self.conn.sendmsg([HEADER.pack(self.keyboard, ((len(data)+8)<<16)), data],
                              [(socket.SOL_SOCKET, socket.SCM_RIGHTS, array.array("i", [fd]))])
            os.close(fd); return
        if kind == "wp_cursor_shape_manager_v1" and op == 1:
            ident, pointer = vals; assert pointer == self.pointer
            self.objects[ident] = "cursor_shape_device"; return
        if kind == "cursor_shape_device" and op == 1:
            self.shapes.append(vals[1]); return
        if kind in ("wp_cursor_shape_manager_v1", "cursor_shape_device") and op == 0:
            self.delete(oid); return
        if kind == "zwlr_layer_shell_v1" and op == 0:
            self.layer, surface, output, layer = vals[:4]
            assert surface == self.surface and layer == 3 and output in (0,self.output)
            self.objects[self.layer] = "layer"; return
        if kind == "wl_surface" and op == 3:
            self.objects[vals[0]] = "frame"
            self.send(vals[0], 0, words(0)); self.delete(vals[0]); return
        if kind == "wl_surface" and op == 6 and not self.frames and not self.pending_buffer:
            assert self.layer_props[0] == (0,0) and self.layer_props[1] == (15,)
            self.send(self.surface,0,words(self.output)); self.serial += 1
            self.send(self.layer,0,words(self.serial,WIDTH,HEIGHT)); return
        if kind == "wl_surface" and op == 6 and self.pending_buffer:
            super().request(oid,op,p)
            ident,w,h,*_ = self.frames[-1]
            assert (w,h) == (WIDTH*self.scale,HEIGHT*self.scale)
            self.send(ident,0); return
        super().request(oid,op,p)

    def settle(self, wait=0.12):
        end = time.monotonic()+wait
        while time.monotonic()<end:
            try: self.pump(end)
            except TimeoutError: break

    def await_condition(self, predicate, reason):
        end=time.monotonic()+5
        while not predicate():
            try: self.pump(end)
            except TimeoutError as error: raise AssertionError(reason) from error

    def await_canvas(self, original, equal, reason):
        expected=original.tobytes()
        self.await_condition(lambda: (self.canvas().tobytes()==expected)==equal,reason)
        return self.canvas()


    def focus(self):
        self.send(self.pointer,0,words(25,self.surface,100*256,300*256))
        self.send(self.keyboard,1,words(26,self.surface,0))
        self.send(self.keyboard,4,words(27,0,0,0,0))
        self.settle()

    def layout(self,group):
        self.send(self.keyboard,4,words(27,0,0,0,group))
    def move(self,x,y):
        self.send(self.pointer,2,words(0,x*256,y*256))
    def button(self,down):
        self.serial += 1
        self.send(self.pointer,3,words(self.serial,0,0x110,int(down)))
    def click(self,x,y):
        self.move(x,y); self.button(True); self.button(False)
    def wheel(self,direction):
        self.send(self.pointer,4,struct.pack("=IIi",0,0,direction*256))
    def key(self,code):
        self.serial += 1; self.send(self.keyboard,3,words(self.serial,0,code,1))
        self.serial += 1; self.send(self.keyboard,3,words(self.serial,0,code,0))
    def tool(self,id,wait=True):
        slot = 9 if id==22 else id if id>=10 else id-1
        old=len(self.frames)
        stride, row = (48,46) if WIDTH<720 else (78,34)
        columns=max(1,min(12,(WIDTH-16)//stride))
        self.click((WIDTH-columns*stride)//2+(slot%columns)*stride+(stride//2),8+(slot//columns)*row+(row//2))
        if wait: self.until_frames(old+1); self.settle()
    def canvas(self):
        from PIL import Image
        _,w,h,stride,pixels,scale=self.frames[-1]
        image=Image.frombytes("RGB",(w,h),pixels,"raw","BGRX",stride,1)
        return image.crop((8*scale,CANVAS_Y*scale,(WIDTH-8)*scale,(HEIGHT-8)*scale))

def exercise(binary,scale):
    from PIL import Image, ImageDraw
    with tempfile.TemporaryDirectory() as d:
        path=Path(d); (path/"sangui").mkdir()
        (path/"exports").mkdir()
        (path/"sangui/config.ini").write_text(f"[appearance]\nmotion=false\n[screenshot]\ndirectory={path / 'exports'}\n")
        source=path/"source.png"
        img=Image.new("RGB",(1500,900),(34,80,120))
        ImageDraw.Draw(img).rectangle((650,200,1400,850),fill=(160,90,35))
        img.save(source)
        a,b=socket.socketpair()
        env=dict(os.environ,XDG_CONFIG_HOME=d,WAYLAND_SOCKET=str(a.fileno()))
        env.pop("WAYLAND_DISPLAY",None); env.pop("DBUS_SESSION_BUS_ADDRESS",None)
        proc=subprocess.Popen([binary,"edit",source],env=env,pass_fds=(a.fileno(),),stderr=subprocess.PIPE)
        a.close(); server=Editor(b,scale)
        try:
            server.until_frames(1); server.focus()
            server.tool(5); server.click(300,260); server.settle()
            before=server.canvas()
            server.key(30); server.key(48); server.key(46); server.settle()
            draft=server.await_canvas(before,False,"typed text must appear on the image before Enter")
            server.layout(1); server.key(30); server.settle()
            server.await_canvas(draft,False,"Cyrillic text updates the live image")
            server.key(14); server.settle()
            server.await_canvas(draft,True,"backspace removes one whole Unicode character in the draft")
            server.layout(0); server.key(14); server.settle()
            server.await_canvas(draft,False,"backspace must change the live image")
            server.key(1); server.settle()
            server.await_canvas(before,True,"Escape cancels the draft without closing the editor")
            assert proc.poll() is None
            server.click(300,260); server.settle()
            for code in (30,48,46): server.key(code)
            server.settle(); draft=server.await_canvas(before,False,"second text draft visible")
            old=len(server.frames); server.key(28); server.until_frames(old+1); server.settle()
            assert server.canvas().tobytes()==draft.tobytes(), "Enter commits the exact visible text"

            for tool in (1,2,3,4):
                server.tool(tool); previous=server.canvas()
                server.move(520,360); server.button(True); server.settle()
                if tool==1:
                    server.await_canvas(previous,False,"pen dot visible before pointer movement")
                server.move(760,500); server.settle()
                draft=server.await_canvas(previous,False,f"tool {tool} must render live while pressed")
                server.settle(); draft=server.canvas()
                old=len(server.frames); server.button(False); server.until_frames(old+1); server.settle()
                assert server.canvas().tobytes()==draft.tobytes(), f"tool {tool} final pixels must match its draft"
                server.tool(7)
                server.await_canvas(previous,True,f"tool {tool} is one undo group")
                server.tool(tool); server.move(400,280); server.button(True); server.move(460,340); server.settle()
                server.await_canvas(previous,False,"second draft visible")
                server.key(1); server.settle(); server.button(False); server.settle()
                server.await_canvas(previous,True,f"tool {tool} Escape cancels the uncommitted draft")
                assert proc.poll() is None
                server.tool(8)
                server.await_canvas(draft,True,"cancelled draft must preserve redo history")

            committed=server.canvas()
            server.tool(6); server.move(600,400); server.settle()
            server.await_condition(lambda:server.shapes[-1]==16,"Pan should show grab")
            server.button(True); server.settle()
            server.await_condition(lambda:server.shapes[-1]==17,"dragging Pan should show grabbing")
            server.move(350,300); server.settle()
            panned=server.await_canvas(committed,False,"Pan moves the visible portion of the source image")
            server.button(False); server.settle()
            server.await_condition(lambda:server.shapes[-1]==16,"Pan release returns to grab")
            server.await_canvas(panned,True,"Pan release keeps viewport")
            server.tool(9); server.settle()
            server.await_condition(lambda:len(list((path/"exports").glob("*.png")))==1,"Save completed")
            files=list((path/"exports").glob("*.png"))
            assert len(files)==1, "Save produced exactly one original-resolution PNG"
            exported=Image.open(files[0]).convert("RGB")
            assert exported.size==img.size
            if scale==1:
                assert exported.crop((0,0,WIDTH-16,HEIGHT-CANVAS_Y-8)).tobytes()==committed.tobytes(), "panning must not move original annotations in exported pixels"
            assert exported.getpixel((650,360))==(0,0,0), "opaque redaction stays in source coordinates"

            server.tool(6); server.move(350,300); server.button(True)
            server.move(600,400); server.button(False); server.settle()
            server.await_canvas(committed,True,"reverse drag restores exact viewport")
            server.wheel(-15); server.settle()
            server.await_canvas(committed,False,"wheel zoom changes view")
            server.tool(20); server.tool(6); server.move(600,400);server.settle()
            fitted=server.canvas()
            assert server.shapes[-1]!=16, "fitted image does not advertise an impossible drag"
            server.button(True);server.move(300,300);server.button(False);server.settle()
            assert server.canvas().tobytes()==fitted.tobytes(), "Pan preserves full fitted image"
            # Final Escape closes the client on key-down; no key-up can be
            # required after the Wayland connection has already closed.
            server.serial += 1
            server.send(server.keyboard,3,words(server.serial,0,1,1))
            assert proc.wait(timeout=3)==0, "Escape without an active draft closes editor"
        finally:
            if proc.poll() is None: proc.kill();proc.wait()
            server.close();b.close()

def exercise_narrow(binary,scale):
    from PIL import Image
    global WIDTH, HEIGHT, CANVAS_Y
    WIDTH,HEIGHT,CANVAS_Y=520,420,178
    with tempfile.TemporaryDirectory() as d:
        path=Path(d); (path/"sangui").mkdir()
        (path/"sangui/config.ini").write_text("[appearance]\nmotion=false\n")
        source=path/"source.png"; Image.new("RGB",(900,600),(34,80,120)).save(source)
        a,b=socket.socketpair()
        env=dict(os.environ,XDG_CONFIG_HOME=d,WAYLAND_SOCKET=str(a.fileno()))
        env.pop("WAYLAND_DISPLAY",None); env.pop("DBUS_SESSION_BUS_ADDRESS",None)
        proc=subprocess.Popen([binary,"edit",source],env=env,pass_fds=(a.fileno(),),stderr=subprocess.PIPE)
        a.close(); server=Editor(b,scale)
        try:
            server.until_frames(1); server.focus(); server.tool(2)
            before=server.canvas(); server.move(100,220); server.button(True);server.move(250,320);server.button(False);server.settle()
            server.await_canvas(before,False,"wrapped rectangle control must annotate")
            server.tool(7); server.await_canvas(before,True,"wrapped undo control must restore canvas")
            server.tool(8);server.await_canvas(before,False,"wrapped redo control must restore annotation")
            server.tool(20);server.tool(11,False)
            assert proc.wait(timeout=3)==0,"wrapped Cancel must close editor"
        finally:
            if proc.poll() is None:proc.kill();proc.wait()
            server.close();b.close()

if __name__=="__main__":
    binary=Path(sys.argv[1]).resolve()
    for scale in (1,2): exercise(binary,scale)
    for scale in (1,2): exercise_narrow(binary,scale)
    print("PASS: actual 1×/2× editor pointer and keyboard; live text/pen/rectangle/arrow/redaction, exact commit, cancel/undo/redo, grab/grabbing pan, wheel/fit and source-coordinate export")
