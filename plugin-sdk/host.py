"""Standalone v1 SDK reference host (not loaded by the shell). Linux x86_64."""
import argparse
import ctypes
import fcntl
import hashlib
import json
import os
from pathlib import Path
import re
import resource
import selectors
import signal
import stat
import subprocess
import tempfile
import shutil
import time

MAX = 16384
BWRAP = "/usr/bin/bwrap"
F_ADD_SEALS = getattr(fcntl, "F_ADD_SEALS", 1033)  # Linux UAPI
ALL_SEALS = 0x0001 | 0x0002 | 0x0004 | 0x0008
CAPS = {"panel.widget", "menu.items", "commands", "quick-run"}
KINDS = {"render": ("panel.widget", "panel.widget"),
         "widget.click": ("panel.widget", "panel.widget"),
         "menu": ("menu.items", "menu.items"),
         "commands": ("commands", "commands"),
         "command": ("commands", "command.result"),
         "quick-run": ("quick-run", "quick-run.result")}

class Denied(ValueError):
    pass

def need(ok, text="invalid protocol"):
    if not ok:
        raise Denied(text)

def keys(obj, expected):
    need(type(obj) is dict and obj.keys() == set(expected))

def word(value):
    need(type(value) is str and re.fullmatch(r"[a-z][a-z0-9_-]{0,31}", value) is not None)

def text(value, limit=256, empty=False):
    need(type(value) is str and (empty or value != ""))
    try:
        need(len(value.encode("utf-8")) <= limit)
    except UnicodeError as exc:
        raise Denied("invalid unicode") from exc
    # No terminal control chars, bidi overrides, or invisible formatting.
    import unicodedata
    need(all(unicodedata.category(c) not in {"Cc", "Cf", "Cs"} for c in value))

def version(obj):
    need(type(obj["api"]) is int and obj["api"] == 1, "unsupported API")

def decode(data):
    need(len(data) <= MAX, "oversize message")
    def pairs(items):
        result = {}
        for k, v in items:
            need(k not in result, "duplicate key")
            result[k] = v
        return result
    def constant(_):
        raise Denied("non-finite number")
    try:
        obj = json.loads(data.decode("utf-8"), object_pairs_hook=pairs, parse_constant=constant)
    except (UnicodeError, ValueError, RecursionError) as exc:
        raise Denied("malformed JSON") from exc
    need(type(obj) is dict)
    return obj

def encode(obj):
    data = json.dumps(obj, ensure_ascii=True, separators=(",", ":"), allow_nan=False).encode() + b"\n"
    need(len(data) <= 4096, "oversize input")
    return data

def setting(value, spec):
    if spec["type"] == "string":
        text(value, 128, True)
    elif spec["type"] == "bool":
        need(type(value) is bool)
    else:
        need(type(value) is int and -1000 <= value <= 1000)

def manifest(obj):
    keys(obj, {"api", "id", "name", "capabilities", "settings"})
    version(obj)
    word(obj["id"])
    text(obj["name"], 128)
    caps = obj["capabilities"]
    need(type(caps) is list and all(type(c) is str and c in CAPS for c in caps))
    need(len(caps) == len(set(caps)) and len(caps) <= len(CAPS))
    settings = obj["settings"]
    need(type(settings) is dict and len(settings) <= 8)
    for k, v in settings.items():
        word(k)
        keys(v, {"type", "default"})
        need(v["type"] in ("string", "bool", "int"))
        setting(v["default"], v)
    return obj

def event(obj, m, grants):
    keys(obj, {"api", "kind", "settings", "input"})
    version(obj)
    kind = obj["kind"]
    need(type(kind) is str and kind in KINDS)
    need(grants <= CAPS and grants <= set(m["capabilities"]), "unknown/undeclared grant")
    need(KINDS[kind][0] in grants, "capability not granted")
    settings = obj["settings"]
    need(type(settings) is dict and settings.keys() == m["settings"].keys())
    for k, v in settings.items():
        setting(v, m["settings"][k])
    if kind == "command":
        word(obj["input"])
    elif kind == "quick-run":
        text(obj["input"], 256, True)
    else:
        need(obj["input"] == "")
    encode(obj)
    return obj

def response(obj, m, grants, request):
    event(request, m, grants)
    expected = KINDS[request["kind"]][1]
    field = "items" if expected in ("menu.items", "commands") else "text"
    keys(obj, {"api", "kind", "id", field})
    version(obj)
    need(obj["kind"] == expected and obj["id"] == m["id"], "response does not match request")
    if field == "text":
        text(obj["text"], 256, True)
    else:
        items = obj["items"]
        need(type(items) is list and len(items) <= 8)
        seen = set()
        for item in items:
            keys(item, {"id", "label"})
            word(item["id"]); text(item["label"], 128)
            need(item["id"] not in seen)
            seen.add(item["id"])
    return obj

def _limits():
    resource.setrlimit(resource.RLIMIT_CORE, (0, 0))
    resource.setrlimit(resource.RLIMIT_CPU, (1, 1))
    resource.setrlimit(resource.RLIMIT_AS, (128 * 1024**2, 128 * 1024**2))
    resource.setrlimit(resource.RLIMIT_FSIZE, (1024**2, 1024**2))
    resource.setrlimit(resource.RLIMIT_NOFILE, (32, 32))

def _bounded(argv, data, pass_fds, timeout=1.0):
    # This function is private and the CLI is single-threaded. Never invoke a bare plug-in here.
    need(len(data) <= 4096, "oversize input")
    p = subprocess.Popen(argv, stdin=subprocess.PIPE, stdout=subprocess.PIPE,
                         stderr=subprocess.DEVNULL, env={}, cwd="/",
                         close_fds=True, pass_fds=pass_fds, start_new_session=True,
                         preexec_fn=_limits)
    out = bytearray()
    deadline = time.monotonic() + timeout
    try:
        os.set_blocking(p.stdin.fileno(), False)
        need(os.write(p.stdin.fileno(), data) == len(data), "input failed")
        p.stdin.close()
        os.set_blocking(p.stdout.fileno(), False)
        with selectors.DefaultSelector() as selector:
            selector.register(p.stdout, selectors.EVENT_READ)
            while True:
                remaining = deadline - time.monotonic()
                need(remaining > 0 and bool(selector.select(remaining)), "plugin timed out")
                chunk = os.read(p.stdout.fileno(), MAX + 1 - len(out))
                if not chunk:
                    break
                out.extend(chunk)
                need(len(out) <= MAX, "oversize response")
        need(p.wait(timeout=max(0, deadline - time.monotonic())) == 0,
             "sandbox/plugin failed (no unsandboxed fallback)")
        return bytes(out)
    except (OSError, subprocess.TimeoutExpired) as exc:
        raise Denied("sandbox/plugin failed") from exc
    finally:
        try: os.killpg(p.pid, signal.SIGKILL)
        except ProcessLookupError: pass
        p.wait()
        p.stdin.close()
        p.stdout.close()

def _seccomp():
    """Export a native-arch seccomp filter into a sealed memfd for bwrap."""
    lib = ctypes.CDLL("libseccomp.so.2")
    lib.seccomp_init.argtypes = [ctypes.c_uint32]
    lib.seccomp_init.restype = ctypes.c_void_p
    lib.seccomp_syscall_resolve_name.argtypes = [ctypes.c_char_p]
    lib.seccomp_rule_add.argtypes = [ctypes.c_void_p, ctypes.c_uint32, ctypes.c_int, ctypes.c_uint]
    lib.seccomp_export_bpf.argtypes = [ctypes.c_void_p, ctypes.c_int]
    lib.seccomp_release.argtypes = [ctypes.c_void_p]
    # Deny-by-default syscall allowlist. Initial execve is required by bwrap.
    ctx = lib.seccomp_init(0x00050001)  # EPERM
    need(bool(ctx), "seccomp initialization failed")
    fd = os.memfd_create("sangui-plugin-seccomp", os.MFD_CLOEXEC | os.MFD_ALLOW_SEALING)
    try:
        for name in """read write readv writev close fstat newfstatat stat lstat statx
            mmap mprotect munmap mremap brk madvise arch_prctl set_tid_address
            set_robust_list rseq rt_sigaction rt_sigprocmask rt_sigreturn sigaltstack
            getrandom getpid gettid getuid geteuid getgid getegid clock_gettime
            clock_nanosleep nanosleep gettimeofday futex sched_yield sched_getaffinity
            prlimit64 getrlimit ioctl fcntl lseek openat access faccessat faccessat2
            readlink readlinkat getcwd getdents64 uname exit exit_group execve
            poll ppoll select pselect6""".split():
            nr = lib.seccomp_syscall_resolve_name(name.encode())
            need(nr >= 0 and lib.seccomp_rule_add(ctx, 0x7fff0000, nr, 0) == 0,
                 "seccomp allowlist unavailable")
        need(lib.seccomp_export_bpf(ctx, fd) == 0, "seccomp export failed")
        os.lseek(fd, 0, os.SEEK_SET)
        fcntl.fcntl(fd, F_ADD_SEALS, ALL_SEALS)
        return fd
    except BaseException:
        os.close(fd)
        raise
    finally:
        lib.seccomp_release(ctx)

def _runtime_mounts():
    need(os.uname().machine == "x86_64", "unsupported runtime architecture")
    # Explicit, trusted distro libc paths only; never ldd an untrusted artifact.
    candidates = [("/usr/lib/libc.so.6", "/usr/lib/ld-linux-x86-64.so.2"),
                  ("/lib/x86_64-linux-gnu/libc.so.6", "/lib64/ld-linux-x86-64.so.2")]
    for libc, loader in candidates:
        if Path(libc).is_file() and Path(loader).is_file():
            return ["--ro-bind", libc, "/lib/libc.so.6",
                    "--ro-bind", libc, "/usr/lib/libc.so.6",
                    "--ro-bind", libc, "/lib/x86_64-linux-gnu/libc.so.6",
                    "--ro-bind", loader, "/lib64/ld-linux-x86-64.so.2"]
    raise Denied("supported glibc runtime unavailable")

def run_sandbox(artifact, data, digest=None):
    need(os.path.isfile(BWRAP) and os.access(BWRAP, os.X_OK), "bubblewrap unavailable")
    try:
        # A non-root owner invokes this; no suid artifact execution or extra capabilities.
        need(os.geteuid() != 0, "refusing root execution")
        fd = os.open(artifact, os.O_RDONLY | os.O_CLOEXEC | os.O_NOFOLLOW | os.O_NONBLOCK)
        try:
            st = os.fstat(fd)
            need(stat.S_ISREG(st.st_mode) and st.st_size <= 16 * 1024**2, "invalid artifact")
            # Mount a sealed snapshot, not an attacker-swappable pathname.
            snap = os.memfd_create("sangui-plugin", os.MFD_CLOEXEC | os.MFD_ALLOW_SEALING)
            try:
                with os.fdopen(os.dup(fd), "rb") as artifact_file:
                    content = artifact_file.read(16 * 1024**2 + 1)
                need(content[:4] == b"\x7fELF" and len(content) == st.st_size, "invalid ELF")
                need(type(digest) is str and hashlib.sha256(content).hexdigest() == digest, "artifact changed; reinstall")
                with os.fdopen(os.dup(snap), "wb") as target:
                    target.write(content)
                os.fchmod(snap, 0o500)
                fcntl.fcntl(snap, F_ADD_SEALS, ALL_SEALS)
                os.lseek(snap, 0, os.SEEK_SET)
                sec = _seccomp()
                try:
                    argv = [BWRAP, "--unshare-user", "--unshare-net", "--unshare-pid",
                            "--unshare-ipc", "--unshare-uts", "--unshare-cgroup",
                            "--disable-userns", "--die-with-parent", "--cap-drop", "ALL",
                            "--clearenv", "--setenv", "LANG", "C", "--size", "1048576",
                            "--tmpfs", "/tmp", "--chdir", "/tmp", *_runtime_mounts(),
                            "--ro-bind-fd", str(snap), "/plugin", "--remount-ro", "/", "--seccomp", str(sec),
                            "--", "/plugin"]
                    return _bounded(argv, data, (snap, sec))
                finally: os.close(sec)
            finally: os.close(snap)
        finally: os.close(fd)
    except (OSError, subprocess.SubprocessError) as exc:
        raise Denied("sandbox unavailable; no execution") from exc

def read_cap(path, cap=MAX):
    fd = os.open(path, os.O_RDONLY | os.O_CLOEXEC | os.O_NOFOLLOW | os.O_NONBLOCK)
    with os.fdopen(fd, "rb") as f:
        need(stat.S_ISREG(os.fstat(f.fileno()).st_mode), "regular file required")
        data = f.read(cap + 1)
    need(len(data) <= cap, "file too large")
    return data

def install(source, dest, blood, trusted, clang=None, cache=None):
    need(trusted, "explicit trusted-local-source confirmation required")
    need(os.geteuid() != 0, "refusing root installation")
    need(source.is_dir() and not source.is_symlink() and not dest.exists(), "invalid install paths")
    m = manifest(decode(read_cap(source / "manifest.json")))
    need((source / "plugin.blood").is_file() and not (source / "plugin.blood").is_symlink(), "invalid source")
    code = read_cap(source / "plugin.blood", 65536)
    # Caller supplies a trusted, installed compiler, not a package-provided binary.
    blood = blood.resolve(strict=True)
    env = {"PATH": "/usr/bin:/bin", "LANG": "C", "BLOOD_JOBS": "1", "BLOOD_THREADS": "1"}
    if clang is not None:
        env["BLOOD_CC"] = str(clang.resolve(strict=True))
    with tempfile.TemporaryDirectory(prefix="sangui-sdk-build-") as work:
        base = Path(work)
        work = base / "source"
        work.mkdir()
        cache = (base / "cache") if cache is None else cache.resolve()
        cache.mkdir(mode=0o700, parents=True, exist_ok=True)
        need(cache.stat().st_uid == os.getuid() and cache.stat().st_mode & 0o077 == 0, "private compiler cache required")
        env.update(HOME=str(base), XDG_CACHE_HOME=str(cache), TMPDIR=str(base))
        # Toolchain store is part of the trusted installed distribution.
        version_out = subprocess.check_output([blood, "--version"], env=env, cwd=work, timeout=5)
        need(version_out.startswith(b"blood 0.0.26 ("), "Blood 0.0.26 required")
        (work / "src").mkdir()
        (work / "src" / "plugin.blood").write_bytes(code)
        (work / "package.blood").write_text('Package { name: "plugin", version: "0.1.0", entry: "plugin.main", toolchain: "0.0.26", caps: [.Stdio] }\n')
        # Blood 0.0.26 binds an explicit database to one workspace root.
        # The source root is temporary; the optional reusable XDG cache is not its database.
        subprocess.run([blood, "--db", str(base / "db"), "build", "--dev", "--frozen", "-o", str(work / "plugin")],
                       env=env, cwd=work, check=True, timeout=300)
        binary = read_cap(work / "plugin", 16 * 1024**2)
        need(binary[:4] == b"\x7fELF", "invalid compiler output")
        dest.mkdir(mode=0o700, parents=False)
        try:
            (dest / "manifest.json").write_bytes(encode(m))
            (dest / "plugin").write_bytes(binary)
            (dest / "plugin").chmod(0o500)
            (dest / "sha256").write_text(hashlib.sha256(binary).hexdigest())
        except BaseException:
            shutil.rmtree(dest)
            raise
    return m

def main():
    parser = argparse.ArgumentParser(description=__doc__)
    sub = parser.add_subparsers(dest="action", required=True)
    i = sub.add_parser("install")
    i.add_argument("source", type=Path); i.add_argument("dest", type=Path)
    i.add_argument("--blood", type=Path, required=True)
    i.add_argument("--clang", type=Path)
    i.add_argument("--cache", type=Path)
    i.add_argument("--trusted-local-source", action="store_true")
    r = sub.add_parser("invoke")
    r.add_argument("installed", type=Path)
    r.add_argument("kind", choices=KINDS)
    r.add_argument("--grant", action="append", default=[])
    r.add_argument("--input", default="")
    r.add_argument("--settings", default="{}")
    a = parser.parse_args()
    try:
        if a.action == "install":
            print(install(a.source, a.dest, a.blood, a.trusted_local_source, a.clang, a.cache)["id"])
        else:
            m = manifest(decode(read_cap(a.installed / "manifest.json")))
            settings = {k: v["default"] for k, v in m["settings"].items()}
            settings.update(decode(a.settings.encode()))
            grants = set(a.grant)
            req = event({"api": 1, "kind": a.kind, "settings": settings, "input": a.input}, m, grants)
            digest = read_cap(a.installed / "sha256", 64).decode("ascii")
            result = decode(run_sandbox(a.installed / "plugin", encode(req), digest))
            print(json.dumps(response(result, m, grants, req), ensure_ascii=False))
    except (ValueError, OSError, subprocess.SubprocessError) as exc:
        parser.exit(1, f"SDK: {exc}\n")

if __name__ == "__main__":
    main()
