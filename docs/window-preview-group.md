# Grouped taskbar preview integration

The preview model and renderer are in `src/panel/taskbar/window_preview_group.blood` and
`src/panel/taskbar/window_preview_group_ui.blood`. The current branch deliberately does
not edit `main.blood`, the shared native host, compositor bridges or manifest.
The coordinator wires these modules to the existing main event loop.

## Host contract

Use the task-group key and a membership generation, not a row number or the
currently focused window, as the stable token and epoch. Snapshot the ordered
member addresses/titles once when opening. Deduplicate addresses; require
that the current compositor still reports the **same exact address and group**
before handling an action. Increment epoch for membership changes, group
reordering, output changes, drag/mode changes or session lock. Cancel and
discard on any such change. No pinned-only (zero windows) preview.

1. With monotonic milliseconds, hovering the same icon calls
   `group_preview_enter(mut state, token, epoch, now, dwell)`, using configured
   dwell (default 350 ms). Do not restart dwell for ordinary pointer motion.
   `group_preview_tick` returns true once; only then snapshot and start a
   capture batch. Open popup immediately; draw the list if the compositor or
   preview protocol is unsupported.
2. On bar/popup pointer leave call `group_preview_leave`. Phase 3 keeps the
   popup open for an absolute 220 ms corridor; repeated outside motion does
   not extend it. On popup enter call `group_preview_popup`; return to the
   original group uses `group_preview_enter`. Do not cancel just because the
   bar no longer has pointer focus: this would make the gap uncrossable.
   Expiry is handled by `group_preview_tick` even with no mouse movement.
   Outside click (when observable), Escape, drag, workspace/mode change,
   shutdown and compositor loss call `group_preview_cancel` immediately.
   Block the dismissed icon until it is actually left; avoid immediately
   rearming from the same stationary mouse. Wayland cannot promise global
   outside-click detection without compositor focus/deactivation support;
   leave grace is the non-grabbing fallback.
3. Compute `group_preview_layout(output_logical_width, output_logical_height,
   bar_height, group_center, member_count, page, can_capture)`. It returns
   output-local logical x/y/w/h; use output-bound bottom layer placement,
   zero exclusive zone and the same output scale as the originating panel.
   Never intercept the gap with a fullscreen input overlay. Layout has
   maximum four thumbnails per page and a compact paginated list on
   unsupported or too-small outputs. No popup if capacity is zero. Keep
   addresses/title vector in snapshot order; hit indices are absolute.
4. `group_preview_draw(h, layout, windows, hot)` uses the ordinary Cairo
   theme roles and draws the title, close X, cursor region, thumbnail (if
   available), or generic window icon. `windows` is an immutable
   `[GroupPreviewCard]` slice. Each card contains UTF-8 title and a borrowed
   Cairo image-surface pointer packed as u64 (0 = unavailable). The host
   owns and releases these surfaces. Rendering uses existing editor_image
   primitive without any screenshot file or retained desktop recording.
   On very small output the empty layout is never mapped.
5. The current Hyprland v2 backend has one worker: start only the first
   `group_preview_capture_count(member_count,supported)` addresses
   sequentially (<=4) during the dwell session, with one job at a time.
   The host tags each job with state.serial and the snapshot address.
   Use `group_preview_accept(state, serial)` plus exact membership
   validation before assigning a completed image. On cancel call
   window_preview_cancel; drain worker completion, destroy any stale
   surface and destroy all held surfaces. Do not retry failed captures or
   recapture for a page switch, redraw, motion, title update or timer. Niri
   has the actionable title list without claiming screenshot support.
6. On left-button press/release within popup, call `group_preview_hit`
   against the same immutable layout and pass its result to
   `group_preview_press/release`. If matching, release returns
   kind 1 = focus member, kind 2 = close exact member, kind 3 = page change,
   kind 0 = no action. The first two close the popup. Do not dispatch on
   down, hover, right/middle click or a stale release. A page change does
   not increase capture budget. Native bridge must focus the selected
   actual window using existing compositor IPC, not modify a global
   cursor-warp option or force a pointer location. Close only uses the
   compositor's explicit close-window operation. Esc and pointer leave
   simply dismiss, never focus/close a target.

The fixture uses synthetic titles and no captured windows. Its private
`group_preview_fixture(path,cards,scale)` route can be exposed by the
coordinator for headless screenshot verification. Real compositor and
pointer/focus behavior still require a local compositor smoke test.

## Integrated runtime

The group popup now uses private mode 82. The existing passive pinned-app and
tray tooltip stays mode 10. Only the group popup accepts pointer input and
on-demand keyboard focus where supported, never an exclusive keyboard grab.
The real event loop uses a monotonic dwell deadline and leave grace, exact
address snapshots, stable taskbar tokens, output identity/geometry and
membership checks. A failed/unsupported capture falls back to the actionable
list and small outputs never start an invisible capture. Images are released
at dismissal. The compositor capture worker is one-shot and shared with
existing previews; the coordinator never stores a desktop image.

Run `python3 tests/window_preview_group.py ./sangui` after a release build.
It exercises real native pointer callbacks with a synthetic three-window
group, focus/close dispatch validation without contacting a compositor,
gap grace, stale snapshot rejection, press/drag priority and fallback at scale 1×/2×. Real
Wayland pointer transitions and capture protocol availability need a live
compositor smoke check. Escape is handled when the compositor delivers keys;
outside clicks on unrelated applications cannot be observed by a layer
surface, so the leave timeout dismisses without a global grab.

The grouped preview must not bind Hyprland's focus-grab manager: that would
consume the initial taskbar press. The native regression uses a real Wayland
client and mock server advertising the manager; it checks the grab requests
and drag, cancellation and click routing:

```sh
sh tests/build_blood_test_abi.sh /tmp/libsangui-host-abi.a --host
cc -ffunction-sections -fdata-sections tests/taskbar_preview_grab_test.c $(find native -maxdepth 1 -name '*.c' ! -name host.c | sort) \
  clipboard/native/{history,wayland,panel,thumbnail,ext-data-control-v1-protocol}.c /tmp/libsangui-host-abi.a \
  $(pkg-config --cflags --libs wayland-client wayland-cursor xkbcommon cairo gio-unix-2.0 json-c gdk-pixbuf-2.0) \
  -Wl,--gc-sections -Wl,--wrap=taskbar_activate -lm -pthread -ldl -o taskbar-preview-grab-test
python3 tests/mock_taskbar_preview.py ./taskbar-preview-grab-test
```
