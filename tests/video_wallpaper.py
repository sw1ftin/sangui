"""Isolated subprocess/argv regression; no real Wayland display required."""
import ctypes as C
import os
from pathlib import Path
import subprocess
import tempfile
import time

ROOT = Path(__file__).resolve().parents[1]
with tempfile.TemporaryDirectory(prefix="sangui-video-") as tmp:
    root = Path(tmp)
    signal_test = root / "video-pidfd-fallback"
    subprocess.run(["cc", "-std=c17", "-Wall", "-Wextra", "-Werror",
                    str(ROOT / "tests/video_pidfd_fallback_test.c"), "-o", str(signal_test)], check=True)
    subprocess.run([str(signal_test)], check=True, timeout=8)
    libpath = root / "video.so"
    subprocess.run(["cc", "-std=c17", "-Wall", "-Wextra", "-Werror", "-fPIC",
                    "-shared", str(ROOT / "native/video_process.c"), "-o", str(libpath)], check=True)
    lib = C.CDLL(str(libpath))
    start = lib.sangui_shm_video_start
    start.argtypes = [C.c_char_p, C.c_uint64, C.c_char_p, C.c_uint64, C.c_char_p, C.c_uint64]
    start.restype = C.c_uint64
    status = lib.sangui_shm_video_status
    status.argtypes = [C.c_uint64]
    status.restype = C.c_int32
    close = lib.sangui_shm_video_close
    close.argtypes = [C.c_uint64]
    close.restype = None
    avail = lib.sangui_shm_video_available
    avail.restype = C.c_int32
    opts = b"no-config no-audio loop-file=inf ytdl=no load-scripts=no demuxer=lavf demuxer-lavf-format=mov demuxer-lavf-o=protocol_whitelist=file"
    os.environ["PATH"] = str(root)
    os.environ["LOG"] = str(root / "argv")
    fake = root / "mpvpaper"
    video = root / "a video ' quotes; &.mp4"
    video.write_bytes(b"fixture")
    def launch(output=b"DP-2", file=os.fsencode(video), options=opts):
        return start(output,len(output),file,len(file),options,len(options))
    assert avail() == 0
    assert launch() == 0
    fake.write_text("#!" + os.path.realpath(os.sys.executable) + "\n"
                    "import sys, os, time, signal\n"
                    "with open(os.environ['LOG'],'wb') as f: f.write(b'\\0'.join(os.fsencode(x) for x in sys.argv[1:]))\n"
                    "if sys.argv[-2] == 'DP-9': sys.exit(12)\n"
                    "if sys.argv[-2] == 'HDMI-A-1': signal.signal(signal.SIGTERM,signal.SIG_IGN)\n"
                    "with open(os.environ['LOG']+'pid','w') as f: f.write(str(os.getpid()))\n"
                    "while True: time.sleep(.02)\n")
    fake.chmod(0o700)
    assert avail() == 1
    invalid = [b"", b"ALL", b"all", b"All", b"*", b"-p", b"DP-1 DP-2", b"DP-1\0bad"]
    for output in invalid:
        assert launch(output=output) == 0, output
    for path in [b"https://example.org/a.mp4", b"relative.mp4", b"/missing.mp4", os.fsencode(root)]:
        assert launch(file=path) == 0, path
    playlist = root / "bad.m3u"
    playlist.write_text("https://example.org/a.mp4")
    assert launch(file=os.fsencode(playlist)) == 0
    assert launch(options=opts + b" --script=/tmp/evil.lua") == 0
    assert launch(options=opts + b" panscan=1.0 --script=/tmp/evil.lua") == 0
    assert launch(options=opts + b" keepaspect=no panscan=1.0") == 0
    for fit in (b" panscan=1.0",b" keepaspect=no",b" hwdec=auto-safe panscan=1.0",b" hwdec=auto-safe keepaspect=no"):
        h=launch(options=opts+fit);assert h;close(h)
    for name in ("argv","argvpid"):
        (root/name).unlink(missing_ok=True)
    innocent = subprocess.Popen([os.sys.executable, "-c", "import time; time.sleep(20)"])
    def wait_pid():
        pid_file = root / "argvpid"
        deadline=time.monotonic()+2
        while not pid_file.exists() and time.monotonic()<deadline: time.sleep(.01)
        return int(pid_file.read_text())
    def gone(pid):
        try: os.kill(pid,0)
        except ProcessLookupError: return True
        return False
    handle = launch()
    assert handle
    try:
        log = root / "argv"
        deadline = time.monotonic() + 2
        while not log.exists() and time.monotonic() < deadline:
            time.sleep(.01)
        assert log.read_bytes().split(b"\0") == [b"-l", b"bottom", b"-o", opts, b"--", b"DP-2", os.fsencode(video)]
        assert status(handle) == 1
        pid = wait_pid()
    finally:
        close(handle)
    assert gone(pid)
    assert innocent.poll() is None
    innocent.terminate()
    innocent.wait(timeout=2)
    dead = launch(b"DP-9")
    assert dead
    deadline = time.monotonic() + 2
    while status(dead) == 1 and time.monotonic() < deadline:
        time.sleep(.01)
    assert status(dead) == 0
    close(dead)
    (root / "argvpid").unlink()
    recovered = launch(b"HDMI-A-1")
    assert recovered and status(recovered) == 1
    pid=wait_pid()
    close(recovered)
    assert gone(pid)
    print("video process: missing backend, local path, argv, exact output, cancellation, ownership, failure/recovery passed")
