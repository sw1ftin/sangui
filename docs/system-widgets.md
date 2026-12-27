# Compact system widgets

The widget model and rendering live in `src/system_widgets.blood` and
`src/system_widgets_ui.blood`; Linux procfs/sysfs and D-Bus transport are in
`native/system_widgets.c` and `native/media_widget.c`. No new package, graphics
backend, daemon, or player process is required.

## Using the widgets

In Settings → Panel layout, scroll the widget library to the optional CPU,
RAM, GPU, Disk, Net and Media tiles. Drag a tile to a panel zone or select
it and press Add. Clicking resource, media or clock tiles opens a compact
anchored native popup. Select Clock in the constructor to choose whether
to show its date and which date format to use.

## Constructor integration

Use stable module IDs `cpu`, `memory`, `disk`, `network`, `gpu`, `media`
and existing `clock`. Reserve 72 logical pixels for CPU/RAM/disk/GPU,
116 for network, 132 for media, and 72 for clock. Defaults: resource and media
tiles optional/off; clock date shown by default. The current clock module stores its configuration in the `[clock]`
section of config.ini (for migration to per-instance configuration): boolean `show_date` (default true); integer `date_format` (0 = 27 Dec,
1 = 27.12, 2 = 12/27).

Both C files are linked by the existing native package. The service
`WidgetHost` is separate from `ShmHost`, and the main loop provides both.
Stable built-in IDs are 14–19; clock keeps ID 6.

- Maintain one process-wide Blood `WidgetResources` initialized with
  `widget_resources_new()`. Union the actually visible metrics (including
  open resource popups): CPU=1, RAM=2, disk=4, network=8, GPU=16. Pass this
  mask and monotonic milliseconds to `widget_resource_step` once per real
  frame or sample deadline. The C adapter caches the result for at least 1 s
  for an unchanged mask. A single owner must pass the union, not one call per
  tile. When all are hidden call with mask=0 to reset both state and sampler.
  Redraw at most once per sample; no extra polling when there is no demand.
- After panel background and hit registration, call
  `widget_draw_metric(h, resources, mask_bit, x, width)`,
  `widget_draw_clock(h, datetime, show_date, date_format, x, width)`, or
  `widget_draw_media_bar(h, WidgetHost.media_status(),
  widget_media_text(0), x, width)`. These draw into an already-begun frame.
  Set native hit regions, clipping, and module labels through the existing
  panel constructor; keep widths and viewport visibility under its ownership.
- Resource popup: 300×260, anchored to the resource tile. To populate details,
  temporarily OR all five metric bits into the visible union. Call
  `widget_draw_resources` for full-frame drawing. Disk usage is the root
  filesystem's fraction of blocks unavailable to the user; network sums
  non-loopback interface byte counters (virtual interfaces can double-count).
  GPU reads the first available DRM gpu_busy_percent sensor from card0–15,
  discovered once when enabled. Unsupported hardware is shown as N/A.
  No nvidia-smi, subprocess, or driver-library dependency.
- Calendar: 300×304 anchored native popup. On open use
  `widget_month_today(widget_current_date())`, retain that month per open
  popup, use `widget_calendar_click(month, widget_month_today(now), x, y)`
  for arrows and Today, and `widget_draw_calendar(h, month, now)` to draw.
  Date updates should use the existing clock's wall-time redraw; calendar
  contains no account data. Month navigation is local Gregorian calendar.
- Media: enable the service only if a media tile or popup is visible:
  `WidgetHost.media_enable(1)`, disable with 0. In `native/host.c`,
  include `media_widget.h` and change GLib wait's activation guard to
  `tray_active() || sangui_shm_media_active()` so the same event context is
  serviced with the tray disabled. Observe `WidgetHost.media_revision()` on
  wake to redraw if changed. The async adapter lists up to eight local MPRIS
  players on enable and updates via owner/property signals, never periodically.
  Prefers playing, then paused, then stopped, sorted by service name in ties.
  Native popup 300×156: call `widget_draw_media(h, status, title, artist)`;
  route actual user click through `widget_media_click(status,x,y)` then
  `WidgetHost.media_action(action)` for nonzero action. Capabilities are
  checked both in UI and transport. This never queries remote artwork,
  downloads music, starts a player, or preserves media history.

The popups are intended for the existing native menu surface/placement and
pointer focus lifecycle, not Start menu or a control center. Popup mode IDs are calendar 74, resources 75 and media 76. Place on the output using the existing popup fitting logic.

## Verification

The fixture-driven native preview is exposed inside the existing `run`
CLI dispatcher:

```blood
if args.len()==3&&args[0]=="--preview-system-widget" {
    return widget_preview(args[2],ShmHost.parse_int(std.bytes.of_str(args[1])))
}
```

`sangui --preview-system-widget 1 calendar.png` (calendar), 2 (resources),
3 (media). Fixtures use December 2026, known values, and fictional media.
The preview uses actual Blood/native Cairo drawing, not static mock images.
The renderer uses inert fixtures; `sangui --preview-widget-bar bar.png` also
shows the configured panel with static fixture metrics and media. Neither
preview opens a player or samples the system. Run `python3 tests/widget_preview.py ./sangui`
for an actual native preview regression.

Run `blood check` and `blood test --engine vm`; on normal Linux dev hosts:

```sh
cc -std=c17 -Wall -Wextra -Werror tests/system_widgets_test.c native/system_widgets.c -o /tmp/system-widgets-test
/tmp/system-widgets-test
cc -std=c17 -Wall -Wextra -Werror tests/media_widget_test.c native/media_widget.c $(pkg-config --cflags --libs gio-2.0) -o /tmp/media-widget-test
/tmp/media-widget-test
cc -std=c17 -Wall -Wextra -Werror tests/media_widget_bus_test.c native/media_widget.c $(pkg-config --cflags --libs gio-2.0) -o /tmp/media-bus-test
dbus-run-session -- /tmp/media-bus-test
```

The last test owns a fake MPRIS name in a disposable private session, exercises
metadata, playback event and explicit pause, then drops the fake owner. It does
not interact with any real desktop player. Live Hyprland and real GPU sensor
availability still need verification on a desktop.
