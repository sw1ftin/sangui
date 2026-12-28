# Optional video wallpapers

Pulse stays the default static wallpaper. Wallpaper management is off by
default, and enabling it alone never starts a video. No packages, media or
other files are downloaded automatically.

Open **Settings → Wallpaper → Video wallpapers**:

1. Select the connected output (the exact connector name reported by Wayland).
2. Enter an absolute **local video** path and press Enter to save; Esc cancels.
   The current input field holds up to 255 UTF-8 bytes. Longer paths can be
   entered in the local INI described below. Clearing the video path disables
   that selection.
3. Optionally enter a local JPEG/PNG/WebP poster. It becomes the fallback image
   and, for the panel's output, the source of automatic palette colors. An
   empty or unreadable poster uses the selected static wallpaper.
4. Turn on **Enable local video** for this output. Turn on **Manage desktop
   wallpaper** in the main Wallpaper page if it is not already enabled.
5. The optional **Hardware decode** switch passes the backend's safe auto
   setting. **Retry player** makes one new attempt for the selected output.

Video always loops and is muted. It supports MP4/MOV/M4V, MKV/WebM, AVI and
OGV containers; the installed decoder must also support the actual codec.
No URL, playlist or arbitrary command/options field is provided. User mpv
config, scripts and ytdl are disabled; the forced libavformat container and
file-protocol whitelist restrict media input. The backend is an optional,
separately installed [mpvpaper executable](https://github.com/GhostNaN/mpvpaper);
none of its implementation or assets are bundled in Sangui.

If mpvpaper is absent, invalid/unavailable, or exits, the native static
fallback remains. The player runs in the foreground on the Wayland bottom
layer (above the native background, behind regular windows). An older
backend without the documented layer argument fails back to static.
Sangui does not claim that a running PID proves rendered video frames.
Actual video rendering, layer behavior and GPU decoding need testing in
the target compositor. CPU/GPU work and memory usage are higher than static;
select Static to stop decoding. Fullscreen/idle auto-pause is not implemented
because the backend's detection varies by compositor; no pause state is
claimed or simulated.

## Local configuration

The existing app-owned config.ini contains output-specific entries such as:

```ini
[wallpaper]
selected=Pulse
managed=true
auto_palette=true

[wallpaper-video DP-1]
enabled=true
file=/home/you/Videos/local-loop.webm
poster=/home/you/Pictures/poster.jpg
hwdec=false

[wallpaper-video HDMI-A-1]
enabled=false
```

This is an example of opt-in configuration, not the default. The settings
pane only lists named connected outputs. Neither wildcard nor case-insensitive
ALL is accepted. Output selections remain independent; unplugging an output
stops its owned player and removes its fallback. Reconnecting reloads its
persisted selection. A player that fails is not restarted until the selection
changes, Retry is clicked, output reconnects or management is toggled off/on.
No compositor config edits are performed.

## Implementation and multi-output integration hooks

- `native/config.c`: bounded per-output records, exact-name persistence,
  selection-specific revisions, nonpersisted status. Selection changes are
  explicit and validated. Static path decoding remains in `native/wallpaper.c`.
- `native/host.c`: consumes wl_output.name (v4+) or xdg-output name on the
  existing bar's Wayland connection, tags each named output with an in-process
  generation token (reconnect/rename invalidates the slot), and registers
  optional named fallback surfaces in the existing wait loop. The Settings
  subpage has standard native text-entry/dropdown/toggle interactions.
- `src/wallpaper/video_wallpaper_live.blood`: one state and static fallback per enabled
  connected named output. Map the static background, then start the foreground
  process. Only active children add a bounded 1-second health deadline. Stop
  owned players and close their background surfaces on disable/disconnect/exit.
- `src/wallpaper/video_wallpaper.blood` and `native/video_process.c`: fixed command and
  process lifecycle. No shell, no daemonization, no global process signals.
  TERM, bounded wait, KILL if necessary; parent-death cleanup on abrupt exit.
  The host must not reap all children via waitpid(-1) or ignore SIGCHLD.
- The ordinary static wallpaper surface retains the compositor-selected
  placement for backward compatibility. Explicit video selections get their
  own exact-target static fallback, including on secondary outputs. A future
  unified multi-output wallpaper/panel registry can supply connector tokens
  and manage all static surfaces using the same lifecycle hooks. There is
  intentionally no per-frame video palette sampling; only the panel output's
  explicit poster or static image is sampled after settings/output changes.

## Verification

```sh
blood check
blood test --engine vm -k video
python3 tests/video_wallpaper.py
sh tests/build_blood_test_abi.sh /tmp/libsangui-blood-abi.a
cc tests/video_config_test.c native/config.c /tmp/libsangui-blood-abi.a $(pkg-config --cflags --libs glib-2.0) -lm -pthread -ldl -o video-config-test
./video-config-test
sh tests/build_blood_test_abi.sh /tmp/libsangui-host-abi.a --host
cc tests/video_integration_ui.c $(find native -maxdepth 1 -name '*.c' ! -name host.c) \
  clipboard/native/{history,wayland,panel,thumbnail,ext-data-control-v1-protocol}.c \
  /tmp/libsangui-host-abi.a $(pkg-config --cflags --libs wayland-client wayland-cursor cairo xkbcommon gio-unix-2.0 json-c gdk-pixbuf-2.0) -lm -pthread -ldl -o video-ui-test
./video-ui-test
python3 tests/wallpaper.py ./sangui
./sangui --preview-video-settings video-settings.png
```

The preview shows native settings with fixture output names, never launches a
player or changes the live wallpaper. Process tests use a fake executable;
native Settings tests use isolated temporary config and simulated registry
events. Test actual video frame rendering and layer behavior on a compatible
Wayland compositor before enabling it in your normal session.
