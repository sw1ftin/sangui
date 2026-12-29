#!/usr/bin/env python3
"""Exercise actual Wayland gamma transport with the real Blood ramps and a private socketpair."""
import fcntl
import os
import socket
import struct
import subprocess
import sys
import time
import tempfile
from pathlib import Path
from mock_wayland import Server, read_string, words


class GammaServer(Server):
    def __init__(self, conn, host=False):
        super().__init__(conn)
        self.globals = [(5, "wl_output", 1), (6, "wl_output", 1),
                        (7, "zwlr_gamma_control_manager_v1", 1)]
        if host:
            self.globals += [(1, "wl_compositor", 4), (2, "wl_shm", 1), (3, "zwlr_layer_shell_v1", 1)]
        self.output_ids = {}
        self.control_ids = {}
        self.created = []
        self.destroyed = []
        self.ramps = []

    def request(self, oid, op, payload):
        kind = self.objects[oid]
        if kind == "registry" and op == 0:
            name, = struct.unpack_from("=I", payload)
            iface, after = read_string(payload, 4)
            version, new = struct.unpack_from("=II", payload, after)
            assert (name, iface, version) in self.globals
            self.objects[new] = iface
            if iface == "wl_output":
                self.output_ids[new] = name
            return
        if kind == "zwlr_gamma_control_manager_v1":
            if op == 0:
                new, output = struct.unpack("=II", payload)
                name = self.output_ids[output]
                self.created.append(name)
                self.control_ids[new] = name
                self.objects[new] = "gamma"
                self.send(new, 0, words(16)) if name == 5 else self.send(new, 1)
            else:
                assert op == 1 and payload == b""
                self.delete(oid)
            return
        if kind == "gamma":
            name = self.control_ids[oid]
            if op == 0:
                assert name == 5 and not payload
                fd = self.fds.popleft()
                try:
                    assert os.fstat(fd).st_size == 96
                    required = 0x000f  # Linux F_SEAL_SEAL|SHRINK|GROW|WRITE
                    assert fcntl.fcntl(fd, getattr(fcntl, "F_GET_SEALS", 1034)) & required == required
                    values = struct.unpack("=48H", os.pread(fd, 96, 0))
                finally:
                    os.close(fd)
                for i in range(0, 48, 16):
                    assert values[i] == 0 and list(values[i:i+16]) == sorted(values[i:i+16])
                assert values[15] == 65535 and values[15] > values[31] > values[47]
                self.ramps.append(values)
            else:
                assert op == 1 and not payload
                self.destroyed.append(name)
                del self.control_ids[oid]
                self.delete(oid)
            return
        super().request(oid, op, payload)




def run(runtime):
    a, b = socket.socketpair()
    with a, b:
        env = dict(os.environ, WAYLAND_SOCKET=str(b.fileno()), XDG_CONFIG_HOME=runtime, XDG_RUNTIME_DIR=runtime)
        env.pop("DBUS_SESSION_BUS_ADDRESS", None)
        env.pop("DBUS_SYSTEM_BUS_ADDRESS", None)
        p = subprocess.Popen([str(Path(sys.argv[1]).resolve())], env=env,
                             pass_fds=(b.fileno(),), stdout=subprocess.PIPE, stderr=subprocess.PIPE)
        b.close()
        server = GammaServer(a, "--host" in sys.argv[2:])
        try:
            while True:
                try:
                    server.pump(time.monotonic() + 10)
                except ConnectionResetError:
                    break
                except AssertionError as e:
                    if str(e) == "client disconnected unexpectedly":
                        break
                    raise
            out, err = p.communicate(timeout=3)
            assert p.returncode == 0, (out, err)
            assert server.created == [5, 6, 5, 6], server.created
            assert sorted(server.destroyed) == [5, 5, 6, 6], server.destroyed
            assert len(server.ramps) == 3 and server.ramps[0] == server.ramps[2]
            assert server.ramps[1][31] < server.ramps[0][31]
            assert server.ramps[1][47] < server.ramps[0][47]
            print(out.decode().strip())
            print("PASS: real sealed 16-bit gamma FD, no retries on failed outputs, neutral restores")
        finally:
            if p.poll() is None:
                p.kill()
                p.wait()
            server.close()

if __name__ == "__main__":
    with tempfile.TemporaryDirectory(prefix="sangui-night-") as runtime:
        run(runtime)
