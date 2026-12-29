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

States: `idle`, `typing`, `caps`, `checking`, `error`, `error-mid`; layout fixtures `idle-ru`, `idle-unknown` and `idle-l2` show Russian, unavailable or another real group-index marker. The default preview uses an English fixture, not a read of your real keyboard. Previews are real offscreen renderer images, not Wayland screenshots: no compositor connection or authentication occurs. Build beside the root `assets/` directory for development; installed wallpaper assets use the parent's XDG data locations. Missing/corrupt wallpaper falls back to the opaque theme background. Wallpaper-only CPU blur and dim never read desktop pixels.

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
keyboard_layout=english
```

`alignment`: center, left, right. `background`: wallpaper, solid. `dim`: 58–90% (minimum preserves readable white clock/status even on white wallpaper). `blur`: 0–16 logical px, approximate CPU blur. `duration`: 120–160ms. Reduced motion is immediate. `keyboard_layout`: `english` (default) or `last`. English mode selects an actual English-named group from the compositor's keymap, preserving the current English variant if already active. With no English group, it uses the actual current group instead. Last preserves the compositor's first authoritative focused keyboard group at lock; it is not saved across sessions. Initial selection waits for the focused keyboard modifier snapshot, which may arrive after the compositor confirms the secure cover. The field displays `EN`/`RU` based on the effective XKB group; other groups are honestly shown as `L1`, `L2`, etc. and unavailable state as `—`. Ctrl+Space cycles real local groups if the compositor delivers that chord; compositor group changes also update the indicator. None of these operations changes the compositor's global layout or reinterprets already-entered password bytes. The field waits for its updated indicator to be rendered before accepting keystrokes with the new group. The authentication rejection moves the field by at most 4 logical px then settles; no animation frame callbacks while idle or on reduced motion. The opaque background is always presented; never fade the desktop in or out. Clock/date redraw at minute boundaries, not at frame rate.

## Optional local profile

The shared local profile is off on the lock screen by default. To show a nickname and/or avatar, the matching settings are:

```ini
[profile]
display_name=Jake
avatar_path=/absolute/path/to/avatar.png
lock_greeting=true
```

The greeting switch gates both fields. `Welcome, Jake!` is just display text; authentication still uses the actual local account and administrator-controlled PAM policy. No username or avatar is discovered automatically. Empty or invalid names are not displayed, and a configured but invalid avatar gets a neutral icon. An empty profile has no extra row. Disable `lock_greeting` to hide the whole profile before the next lock.

The nickname is bounded to 128 UTF-8 bytes / 64 codepoints without control or format characters. Avatars are explicit absolute local PNG/JPEG regular files, at most 8 MiB and 2048×2048 pixels. Symlinks, nonregular files, relative paths, other image types, corrupt and oversized images are rejected. Static images are cached locally. An optional animated avatar imported through Sangui Settings (GIF/MP4/MOV/WebM/MKV, optional FFmpeg at import only) provides a bounded 96-pixel, 24-frame PNG atlas. Pulse Lock reads only the validated atlas, loops silently at 12 fps while visible, and uses the first frame in Reduced/Off motion. Hidden avatars do not redraw. No raw video decoder, network resource, desktop pixel access or profile/configuration writes occur in the locker. The lock screen reads the shared config at invocation, as it does for the other appearance settings.

## Secure lock (experimental)

For Arch Linux and CachyOS, the repository supplies a small package that owns the dedicated PAM policy. Run these from the repository root as the **normal user**, not with sudo:

```sh
./lockscreen/install-pam-arch.sh
(cd lockscreen && blood build --release -o ../sangui-lock)
./sangui-lock --test-auth
./sangui-lock --check
```

The first command builds `sangui-lock-pam` with `makepkg` and uses the ordinary pacman confirmation to install it. No hand editing of PAM files is necessary. It installs only the dedicated `/etc/pam.d/sangui-lock` service and license, with package ownership and a backup entry. It uses `auth include login` and `account include login`, preserving the system's normal administrator-configured local authentication and account policy. The installer refuses an existing service (including a dangling symlink), an untrusted/missing login service, root execution, or an unsupported distro. It does not modify existing files or pass `--overwrite`/`--noconfirm`; package conflict checks also protect against an unexpected existing file. On an already installed custom service, stop and review the service rather than replacing it.

`--test-auth` performs **one correct local password attempt** through the same PAM worker as the locker, using the foreground controlling terminal with echo disabled. It never requests a Wayland connection or lock, reads no password from stdin, arguments or environment, and makes no password file or history entry. Enter your own correct password once; a failure may count toward your system's normal lockout policy, so do not retry repeatedly. Ctrl+C cancels the input. Exit code 0 means accepted; 1 means PAM rejected; 2 means unavailable/cancelled or the worker/terminal failed. If the test fails, do not enable the locker. The probe checks functionality, not the security of an arbitrary administrator-supplied PAM policy.

`--check` checks prerequisites without authentication or locking. After both checks succeed, test in a disposable session with a recovery path before enabling the binding:

```sh
./sangui-lock --lock
```

**Do not switch your everyday session to this experimental locker before testing a disposable session and establishing a compositor recovery path.** A conforming compositor retains the lock on client failure, possibly requiring recovery or a new login. No real compositor or real PAM password verification was performed in the development cloud. The application does not install or change PAM policies at runtime; `--check` does not validate password authentication or policy contents. Installation is always a separate user-invoked package-manager step.

The secure path requires an unprivileged process, working memory locking, a usable Wayland keyboard and `ext-session-lock-v1`, plus a nonempty regular administrator-owned `/etc/pam.d/sangui-lock` service file (not group/world writable, not a symlink). The packaged Arch/CachyOS service includes the system login authentication and account policy without replacing it. On other distributions, an administrator/package maintainer must supply and review an appropriate service using the distro's trusted local password/account policy. Do not copy a random online PAM file, use `pam_permit`, or run/setuid the locker as root. There is no implicit PAM `other` fallback. The supported flow is one non-empty local password prompt; fingerprint, multiple authentication prompts, MFA, password renewal and compose/IME handling are not implemented. The application uses no network for credentials; the PAM stack itself is administrator-controlled, so use an appropriate local-only policy. Automated tests only submit fixture credentials to a separately linked mock worker; no actual password is tested.

The compositor creates opaque coverage for every output before its `locked` event. Password input is ignored before that event. A private worker receives only one bounded transient UTF-8 secret at a time; the parent clears its memory after submission and the worker clears its copy after PAM returns. The process disables dumps, uses locked memory for primary secret buffers, clears on Escape, keyboard leave and backspace, and never stores or logs passwords. PAM's internal copies and administrative logging are managed by PAM itself. Enter submits, Backspace deletes one codepoint, Ctrl+U/Escape clears, Ctrl+Space cycles available keyboard groups locally. The right-arrow marker denotes the keyboard submission action, not a pointer button. No clipboard paste, notification content or desktop capture.

A native unlock request requires confirmed compositor lock plus the current worker's successful `pam_authenticate` and `pam_acct_mgmt`; protocol synchronization is required before successful exit. Auth rejection or worker loss cannot request unlock. Hotplug creates an output-specific opaque lock surface and removal frees it. Fractional-scale protocol, simultaneous independent-seat focus on a real compositor, and real compositor recovery remain unverified. Each Wayland seat keeps its own keymap/group; only one focused active seat accepts input at a time. If prerequisites are absent, it fails before requesting a lock, and the caller should report that failure; use a trusted installed compositor-supported secure locker such as `swaylock` as a separate fallback. Never attempt a fallback overlay after a lock request.

## Verification

```sh
blood check
blood test
python3 tests/preview.py ../sangui-lock
python3 tests/profile.py ../sangui-lock
python3 tests/lifecycle.py ../sangui-lock
python3 tests/packaging.py
python3 tests/auth_probe.py "$(command -v blood)"
cc -std=c17 -Wall -Wextra -Werror tests/keyboard_group_test.c native/keyboard_group.c $(pkg-config --cflags --libs xkbcommon) -o /tmp/pulse-group-test
/tmp/pulse-group-test
python3 tests/layout_protocol.py "$(command -v blood)"
cc -std=c17 -Wall -Wextra -Werror tests/policy_test.c native/policy.c -o /tmp/pulse-policy-test
/tmp/pulse-policy-test
cc -std=c17 -Wall -Wextra -Werror tests/auth_test.c native/secret.c $(pkg-config --cflags --libs glib-2.0) -o /tmp/pulse-secret-test
/tmp/pulse-secret-test
python3 tests/mock_protocol.py "$(command -v blood)"
python3 tests/idle_protocol.py "$(command -v blood)"
```

The package test stages files in a temporary directory instead of installing them. The PTY test checks echo restoration, a single correct/incorrect fixture password, cancellation and non-TTY refusal without Wayland. The final protocol test builds a temporary fixture with a test-only auth source instead of PAM, then invokes the real Blood entry point against a private socketpair mock Wayland server. It validates `--check`, rejection, pre-lock input ignored, real SHM buffers and 2x hotplug, auth failure and worker loss holding lock, authenticated unlock and sync, and active/reduced motion callbacks. The test binary never appears in the production package or connects to an actual session.

Protocol header and C binding are generated from official wayland-protocols 1.44 `staging/ext-session-lock/ext-session-lock-v1.xml`, with wayland-scanner 1.23.1. Copyright 2021 Isaac Freund, MIT notice retained verbatim in both generated files. All project-specific implementation is original Sangui code.


### Idle clock

By default, after five seconds with an empty password and no active authentication or
error, the password controls disappear and the larger clock moves toward the center.
The active keyboard language remains visible. Mouse movement, a key press or touch
reveals the controls; typing is handled immediately. Caps Lock, nonempty input,
checking and authentication errors keep the controls visible. Disabling clock
display also disables idle hiding. Motion follows the existing global and locker
motion preferences.

Open Settings → Security & Plugins → Lock screen to toggle idle hiding or edit
the delay (milliseconds). The settings are stored in the shared configuration:

```ini
[lockscreen]
idle_hide=true
idle_delay_ms=5000
```

The delay is bounded to 1000–60000 ms. No authentication or session-lock policy
is changed. `--preview ... idle-hidden PATH` renders the idle endpoint without
locking; `idle-mid` renders a representative transition frame.
