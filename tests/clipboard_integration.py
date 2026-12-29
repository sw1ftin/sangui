#!/usr/bin/env python3
"""Actual sangui entry point over a private mock Wayland socket.
No access to a user's compositor, applications, or clipboard.
"""
import array
import os
import socket
import subprocess
import sys
import tempfile
import threading
import time
from pathlib import Path
from mock_wayland import Server, HEADER, words, string, read_string

PAYLOAD = b"synthetic clipboard fixture"
MIME = "text/plain;charset=utf-8"

class ClipboardServer(Server):
    def __init__(self, conn):
        super().__init__(conn)
        self.globals = [(ident,name,5 if name=="wl_seat" else version) for ident,name,version in self.globals]
        self.seat_version=0
        self.globals += [(6, "ext_data_control_manager_v1", 1),
                         (7, "wp_cursor_shape_manager_v1", 1)]
        self.binds = self.receives = self.destroyed = 0
        self.manager = self.device = None
        self.offer_id = 0xfeffffff
        self.source_types = []
        self.restore_fd = None
        self.restored = bytearray()
        self.closed = False
        self.error = None
        self.logical = None

    def give_offer(self, private=False):
        self.offer_id += 1
        ident = self.offer_id
        self.objects[ident] = "private_offer" if private else "data_offer"
        self.send(self.device, 0, words(ident))
        self.send(ident, 0, string(MIME))
        if private:
            self.send(ident, 0, string("application/x-kde-passwordManagerHint"))
        self.send(self.device, 1, words(ident))

    def send_restore_request(self, ident):
        rd, wr = os.pipe2(os.O_NONBLOCK | os.O_CLOEXEC)
        data = string(MIME)
        packet = HEADER.pack(ident, ((len(data) + 8) << 16)) + data
        self.conn.sendmsg([packet], [(socket.SOL_SOCKET, socket.SCM_RIGHTS, array.array("i", [wr]))])
        os.close(wr)
        self.restore_fd = rd

    def request(self, oid, opcode, p):
        kind = self.objects[oid]
        if kind == "registry" and opcode == 0:
            iface, after = read_string(p, 4)
            if iface == "ext_data_control_manager_v1":
                self.binds += 1
            if iface == "wl_seat":
                import struct
                self.seat_version,new=struct.unpack_from("=II",p,after)
                super().request(oid,opcode,p)
                if self.seat_version>=2:self.send(new,1,string("Fixture seat"))
                return
        if kind == "zwlr_layer_shell_v1" and opcode == 0:
            import struct
            self.layer, surface, _, layer = struct.unpack_from("=IIII", p)
            assert surface == self.surface and layer == 2
            self.objects[self.layer] = "layer"
            return
        if kind == "wl_surface" and opcode == 6 and not self.pending_buffer and not self.frames:
            width, height = self.layer_props[0]
            self.logical = (width or 1920, height)
            if self.output:
                self.send(self.surface, 0, words(self.output))
            self.serial += 1
            self.send(self.layer, 0, words(self.serial, *self.logical))
            return
        if kind == "wl_surface" and opcode == 6 and self.pending_buffer:
            super().request(oid, opcode, p)
            self.send(self.frames[-1][0], 0)
            return
        if kind == "ext_data_control_manager_v1":
            if opcode == 1: # get_data_device(new id, seat)
                self.device = int.from_bytes(p[:4], sys.byteorder)
                self.objects[self.device] = "data_device"
                self.manager = oid
                self.give_offer()
            elif opcode == 0: # create_data_source
                ident = int.from_bytes(p[:4], sys.byteorder)
                self.objects[ident] = "data_source"
            elif opcode == 2:
                self.delete(oid)
            else:
                raise AssertionError(("manager", opcode))
            return
        if kind in ("data_offer", "private_offer"):
            if opcode == 0:
                assert kind == "data_offer", "sensitive offer was requested"
                mime, _ = read_string(p, 0)
                assert mime == MIME
                fd = self.fds.popleft()
                os.write(fd, PAYLOAD)
                os.close(fd)
                self.receives += 1
            elif opcode == 1:
                self.objects.pop(oid)
            return
        if kind == "data_source":
            if opcode == 0:
                mime, _ = read_string(p, 0)
                self.source_types.append(mime)
            elif opcode == 1:
                self.delete(oid)
            return
        if kind == "data_device":
            if opcode == 0:
                assert "application/x-sangui-no-history" in self.source_types
                ident = int.from_bytes(p[:4], sys.byteorder)
                self.send_restore_request(ident)
                self.give_offer(private=True)
            elif opcode == 1:
                self.destroyed += 1
                self.delete(oid)
            return
        if kind == "wp_cursor_shape_manager_v1":
            if opcode == 1:
                ident = int.from_bytes(p[:4], sys.byteorder)
                self.objects[ident] = "cursor_device"
            elif opcode == 0:
                self.delete(oid)
            return
        if kind == "cursor_device":
            if opcode == 0:
                self.delete(oid)
            return
        super().request(oid, opcode, p)

    def serve(self):
        try:
            while True:
                if self.restore_fd is not None:
                    try:
                        got = os.read(self.restore_fd, 4096)
                        self.restored.extend(got)
                        if not got:
                            os.close(self.restore_fd)
                            self.restore_fd = None
                    except BlockingIOError:
                        pass
                try:
                    self.pump(time.monotonic() + 0.1)
                except socket.timeout:
                    pass
                except AssertionError as e:
                    if str(e) == "client disconnected unexpectedly":
                        break
                    raise
        except (BrokenPipeError, ConnectionResetError):
            pass
        except BaseException as e:
            self.error = e
        finally:
            self.closed = True
            if self.restore_fd is not None:
                os.close(self.restore_fd)
            self.close()
            self.conn.close()

    def click(self, x, y):
        self.send(self.pointer, 0, words(25, self.surface, x * 256, y * 256))
        self.send(self.pointer, 3, words(26, 0, 0x110, 1))
        self.send(self.pointer, 3, words(27, 0, 0x110, 0))
        if self.seat_version>=5:self.send(self.pointer,5)

    def scroll(self, source, value, source_last=False):
        assert self.seat_version>=5
        if not source_last:self.send(self.pointer,6,words(source))
        self.send(self.pointer,4,words(0,0,int(value*256)))
        if source_last:self.send(self.pointer,6,words(source))
        self.send(self.pointer,5)

def until(pred, servers, seconds=8):
    stop = time.monotonic() + seconds
    while time.monotonic() < stop:
        for s in servers:
            if s.error:
                raise s.error
        if pred():
            return
        time.sleep(0.02)
    raise AssertionError("timed out waiting for fixture state")

def main():
    binary = Path(sys.argv[1]).resolve()
    with tempfile.TemporaryDirectory(prefix="sangui-clipboard-wire-") as tmp:
        with socket.socket(socket.AF_UNIX) as listener:
            listener.bind(str(Path(tmp) / "wayland-fixture"))
            listener.listen(4)
            listener.settimeout(8)
            env = dict(os.environ, XDG_RUNTIME_DIR=tmp, XDG_CONFIG_HOME=tmp,
                       WAYLAND_DISPLAY="wayland-fixture", XDG_DATA_HOME=tmp, XDG_DATA_DIRS=tmp)
            for key in ("WAYLAND_SOCKET", "NIRI_SOCKET", "HYPRLAND_INSTANCE_SIGNATURE",
                        "DBUS_SESSION_BUS_ADDRESS"):
                env.pop(key, None)
            proc = subprocess.Popen([str(binary)], env=env, stdout=subprocess.PIPE, stderr=subprocess.PIPE)
            servers = []
            def accept():
                conn, _ = listener.accept()
                s = ClipboardServer(conn)
                servers.append(s)
                threading.Thread(target=s.serve, daemon=True).start()
                return s
            def command(c):
                subprocess.run([str(binary), c], env=env, check=True, timeout=5)
            try:
                root = accept()  # Shared registry / clipboard service owner, never maps a surface.
                panel = accept()
                until(lambda: panel.frames, servers)
                assert root.binds == 0 and not root.frames and not root.pointer and panel.binds == 0
                command("clipboard")
                disabled = accept()
                until(lambda: disabled.frames, servers)
                assert disabled.logical == (320, 300) and disabled.binds == 0
                command("clipboard")
                until(lambda: disabled.closed, servers)
                config = Path(tmp) / "sangui" / "config.ini"
                config.parent.mkdir(exist_ok=True)
                config.write_text("[clipboard]\nenabled=true\n")
                command("reload")
                until(lambda: root.receives == 1, servers)
                time.sleep(0.1)
                command("clipboard")
                enabled = accept()
                until(lambda: enabled.frames and enabled.pointer, servers)
                assert enabled.logical == (320, 300) and enabled.binds == 0 and enabled.seat_version==5
                enabled.scroll(0,10)
                enabled.scroll(1,1.25,source_last=True)
                assert enabled.frames[-1][4] != disabled.frames[-1][4]
                enabled.click(90, 90)
                until(lambda: bytes(root.restored) == PAYLOAD, servers)
                until(lambda: enabled.closed, servers)
                assert root.binds == 1 and root.receives == 1 and panel.binds == 0
                config.write_text("[clipboard]\nenabled=false\n")
                command("reload")
                until(lambda: root.destroyed == 1, servers)
                command("clipboard")
                again = accept()
                until(lambda: again.frames, servers)
                assert again.binds == 0 and root.binds == 1
                assert again.frames[-1][4] == disabled.frames[-1][4]
                command("stop")
                out, err = proc.communicate(timeout=5)
                assert proc.returncode == 0, (out, err)
                print("PASS: actual sangui clipboard CLI, opt-in and shared registry, native popup, explicit fixture restore, private MIME rejection, disable/clear")
            finally:
                if proc.poll() is None:
                    proc.kill()
                    proc.wait()

if __name__ == "__main__":
    main()
