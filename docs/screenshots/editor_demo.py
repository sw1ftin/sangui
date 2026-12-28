"""Capture the actual editor after annotating its native Settings input."""
import socket
import subprocess
from PIL import Image
from mock_editor_draft import Editor

def capture(binary, source, output, env):
    a, b = socket.socketpair()
    env = dict(env, WAYLAND_SOCKET=str(a.fileno()))
    proc = subprocess.Popen([binary, "edit", source], env=env,
                            pass_fds=(a.fileno(),), stderr=subprocess.PIPE)
    a.close()
    server = Editor(b, 1)
    try:
        server.until_frames(1)
        server.focus()
        server.tool(2)
        original = server.canvas()
        # The source is placed at 1:1, canvas origin (8,108).
        # Highlight the panel designer's three-zone layout for a review note.
        server.move(475, 232)
        server.button(True)
        server.move(640, 345)
        server.settle()
        draft = server.await_canvas(original, False, "editor annotation is visible")
        server.button(False)
        server.settle()
        server.await_canvas(draft, True, "editor committed the rectangle")
        _, w, h, stride, pixels, _ = server.frames[-1]
        Image.frombytes("RGB", (w, h), pixels, "raw", "BGRX", stride, 1).save(output, optimize=True)
    finally:
        if proc.poll() is None:
            proc.kill()
            proc.wait()
        server.close()
        b.close()
