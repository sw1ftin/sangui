# Pulse Lock

A standalone experimental Sangui locker. Blood owns the layout, palette, display states and animation curve; the C boundary owns Cairo, Wayland shared-memory buffers, xkb input and the system PAM worker. No GPU runtime, browser engine, layer-shell lock imitation, background service or extra tray/IPC daemon.

## Build and preview

The main Sangui build dependencies plus system PAM (`pam` on Arch/CachyOS; `libpam0g-dev` on Debian) are required. The session-lock protocol bindings are included so a protocol generator is not needed to build.

```sh
cd lockscreen
blood check
blood test
blood build --release -o ../sangui-lock
../sangui-lock --preview 1920 1080 1 idle lock.png
../sangui-lock --preview 480 720 2 caps lock-2x.png
```

States: `idle`, `typing`, `caps`, `checking`, `error`, `error-mid`. Previews are real offscreen renderer images, not Wayland screenshots: no compositor connection or authentication occurs. Build beside the root `assets/` directory for development; installed wallpaper assets use the parent's XDG data locations. Missing/corrupt wallpaper falls back to the opaque theme background. Wallpaper-only CPU blur and dim never read desktop pixels.

The shared XDG `sangui/config.ini`, theme files, `wallpaper.selected`, and `wallpaper.auto_palette` are read at invocation; no config or theme files are written. `[appearance] motion=false` disables all movement. The scoped defaults are:

```ini
[lockscreen]
clock=true
date=true
alignment=center
background=wallpaper
dim=60
blur=0
motion=true
duration=140
```

`alignment`: center, left, right. `background`: wallpaper, solid. `dim`: 58–90% (minimum preserves readable white clock/status even on white wallpaper). `blur`: 0–16 logical px, approximate CPU blur. `duration`: 120–160ms. Reduced motion is immediate. The authentication rejection moves the field by at most 4 logical px then settles; no animation frame callbacks while idle or on reduced motion. The opaque background is always presented; never fade the desktop in or out. Clock/date redraw at minute boundaries, not at frame rate.

## Secure lock (experimental)

```sh
../sangui-lock --check  # prerequisite inspection only; no lock and no password attempt
# Explicit live invocation only after administrative policy and recovery testing:
../sangui-lock --lock
```

**Do not switch your everyday session to this experimental locker before testing a disposable session and establishing a compositor recovery path.** A conforming compositor retains the lock on client failure, possibly requiring recovery or a new login. No real compositor or real PAM password verification was performed in the development cloud. The application does not install or change PAM policies; `--check` does not validate password authentication or policy contents.

The secure path requires an unprivileged process, working memory locking, a usable Wayland keyboard and `ext-session-lock-v1`, plus a nonempty regular administrator-owned `/etc/pam.d/sangui-lock` service file (not group/world writable, not a symlink). An administrator/package maintainer must supply and review that service using the distro's trusted local password/account policy. Do not copy a random online PAM file, use `pam_permit`, or run/setuid the locker as root. There is no implicit PAM `other` fallback. The supported flow is one non-empty local password prompt; fingerprint, multiple authentication prompts, MFA, password renewal and compose/IME handling are not implemented. The application uses no network for credentials; the PAM stack itself is administrator-controlled, so use an appropriate local-only policy. No actual password test is run by automated tests.

The compositor creates opaque coverage for every output before its `locked` event. Password input is ignored before that event. A private worker receives only one bounded transient UTF-8 secret at a time; the parent clears its memory after submission and the worker clears its copy after PAM returns. The process disables dumps, uses locked memory for primary secret buffers, clears on Escape, keyboard leave and backspace, and never stores or logs passwords. PAM's internal copies and administrative logging are managed by PAM itself. Enter submits, Backspace deletes one codepoint, Ctrl+U/Escape clears. The right-arrow marker denotes the keyboard submission action, not a pointer button. No clipboard paste, notification content or desktop capture.

A native unlock request requires confirmed compositor lock plus the current worker's successful `pam_authenticate` and `pam_acct_mgmt`; protocol synchronization is required before successful exit. Auth rejection or worker loss cannot request unlock. Hotplug creates an output-specific opaque lock surface and removal frees it. Fractional-scale protocol, multiple independent-seat input validation, and real compositor recovery remain unverified. If prerequisites are absent, it fails before requesting a lock, and the caller should report that failure; use a trusted installed compositor-supported secure locker such as `swaylock` as a separate fallback. Never attempt a fallback overlay after a lock request.

## Verification

```sh
blood check
blood test
python3 tests/preview.py ../sangui-lock
python3 tests/lifecycle.py ../sangui-lock
cc -std=c17 -Wall -Wextra -Werror tests/auth_test.c native/secret.c $(pkg-config --cflags --libs glib-2.0) -o /tmp/pulse-secret-test
/tmp/pulse-secret-test
python3 tests/mock_protocol.py "$(command -v blood)"
```

The final test builds a temporary fixture with a test-only auth source instead of PAM, then invokes the real Blood entry point against a private socketpair mock Wayland server. It validates `--check`, rejection, pre-lock input ignored, real SHM buffers and 2x hotplug, auth failure and worker loss holding lock, authenticated unlock and sync, and active/reduced motion callbacks. The test binary never appears in the production package or connects to an actual session.

Protocol header and C binding are generated from official wayland-protocols 1.44 `staging/ext-session-lock/ext-session-lock-v1.xml`, with wayland-scanner 1.23.1. Copyright 2021 Isaac Freund, MIT notice retained verbatim in both generated files. All project-specific implementation is original Sangui code.
