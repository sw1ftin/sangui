# Notifications module integration

The notification daemon is opt-in. The module does not claim `org.freedesktop.Notifications` until explicitly enabled, does not install a D-Bus service/autostart file and never queues for or replaces an existing owner. Startup status: `1` acquired, `0` off, `-1` unavailable, `-2` already served by another daemon. Display the latter states honestly; do not pretend notifications are being captured or repeatedly retry acquisition in a hot loop. If the bus disconnects, stop displaying old active notifications and shut down the module; require another explicit enable/retry. No dependency beyond existing GIO/Cairo and Blood.

## Host wiring

- Add `native/notifications_bus.c` to `package.blood`; the existing `sangui_shm_*` FFI allowlist covers its symbols. Include `native/notifications_bus.h` in the host for GLib event readiness.
- Include `NoticeBus` in `run`'s `needs` and the main `provide`. Own one `NoticeState` from `notice_state()` in the main shell process. Call `NoticeBus.enable(1)` **only** when the user explicitly enables the notification daemon in configuration/settings. Do not query or otherwise interact with notifications while disabled.
- The state initially uses a privacy-safe locked/unknown state. Before rendering **any** notifications, call `notice_lock(mut state,false)` only when the host verifies the current session is unlocked. Call `notice_lock(mut state,true)` and close center/toast surfaces before initiating Sangui's lock flow, and whenever lock state becomes unknown or another lock is reported. Use actual lock lifecycle/session state, not keyboard focus or an assumed timeout. Never send notification text to the lockscreen process or place a toast on a layer above a lock surface. Keep incoming history in memory while locked; no toast replay after unlock.
- Include `sangui_shm_notice_status()==1` in the host's condition for polling/dispatching the **default** GLib main context, also when the tray is disabled. Call `notice_pump(mut state,ShmHost.now_ms())` each main loop after dispatch; it replies to bounded pending D-Bus requests, expires notifications and emits signals. Use `notice_wait(state,now,other_timeout)` to choose the nearest lifecycle deadline without periodic fast polling. The queue retains at most 16 pending calls.
- Use `notice_panel_button(h,state,x,y)` for a 36px bell near the clock, only when enabled and acquired; hide it or show an explicit unavailable state otherwise. Mark panel dirty when `state.revision` changes. On clicking the bell, close mutually exclusive shell popups, `notice_read(mut state)` to acknowledge current history and hide existing toasts, then open a regular shell popup of logical size `NOTICE_WIDTH` × `NOTICE_CENTER_HEIGHT`. Non-exclusive, no keyboard input grab by toast. Close both surfaces when disabled, lost, or locked. No lockscreen notification composition.
- `notice_center_draw(h,state,page)` begins/presents through the same native SHM/Cairo host. It returns -1 on failure, 0 when a buffer is not ready, 1 when rendered. Retain the successful drawn revision and page. On explicit left-button click release invoke `page=notice_center_click(mut state,drawn_page,width,height,x,y,drawn_revision)` and safely redraw before accepting another click. The center paginates newest first, 3 cards per page, with clear/DND/actions/dismissal. If the state changed since the last successful draw, stale clicks are rejected. Opening the center marks all entries read; when receiving while open, mark read as desired and keep the toast hidden.
- `notice_toast(state)` returns a visible active ID or `0`. If nonzero, center is closed, unlocked and DND off, open a separate regular non-exclusive no-focus **non-lockscreen** popup sized `NOTICE_WIDTH` × `NOTICE_TOAST_HEIGHT`. The host must add both center/toast handles to its event wait/poll path. `notice_toast_draw(h,state,id)` and `notice_toast_click(mut state,drawn_id,width,x,y,drawn_revision)` use the same return convention, stale-ID/revision guard and explicit left-click rule. Destroy toast on `0`, lock, disabled or bus loss. The shell can suppress toasts while an editor or full-screen session is active without altering history.
- When disabling or exiting call `notice_shutdown(mut state)` **before** releasing any GLib/event-loop infrastructure; it closes active IDs with reason 4, clears memory, responds to pending calls with errors and releases only our bus name. Do not use D-Bus APIs on the user's actual session for preview or tests.
- For a headless native fixture CLI, route `--preview-notifications center|toast FILE` to `notice_preview(FILE,mode=="toast")` after usual configuration loading. It constructs synthetic notifications and never starts the D-Bus bus.

## Model and capability decisions

32 RAM-only history entries; rejected or oversized inputs are not retained, no text is logged. No disk history yet: this avoids persisting messages without an additional explicit privacy setting. The module advertises `body` and `actions` only; no durable or unbounded persistence, markup, hyperlink execution, images or sound. Raw pixel hints, app icons and file/URL paths are deliberately ignored, not decoded or fetched. Native neutral glyphs keep untrusted image inputs off the renderer. The wire message limit is 256 KiB and each field is bounded, UTF-8 character-safe and strips control/Bidi formatting from display text. Four bounded, original action keys are retained; no action triggers until explicit click. All signals are addressed only to the original unique D-Bus sender. ID replacement is atomic for the same live sender and same active ID; unauthorized/stale IDs allocate new IDs without overwriting another sender's message. New requests with zero replacement ID remain separate (no content-based coalescing that could destroy valid protocol IDs). Expired non-transient records stay in memory as history, but no longer have live actions. Transient notifications are discarded on close. Explicit sender recall removes the record; explicit dismissal/clear removes records and closes live IDs. DND and lock suppress toasts without losing ordinary history. Default timeout is 5 seconds (critical default indefinite); explicit positive milliseconds and zero (indefinite) are honored. The host provides monotonic time.

## Tests

```
blood check
blood test
blood lint
cc -std=c17 -Wall -Wextra -Werror $(pkg-config --cflags gio-2.0) -I native tests/notifications_bus_test.c native/notifications_bus.c $(pkg-config --libs gio-2.0) -o /tmp/sangui-notification-wire-test
/tmp/sangui-notification-wire-test
cc -std=c17 -Wall -Wextra -Werror $(pkg-config --cflags gio-2.0) -I native tests/notifications_peer_test.c $(pkg-config --libs gio-2.0) -o /tmp/sangui-notification-peer-test
/tmp/sangui-notification-peer-test
cc -std=c17 -Wall -Wextra -Werror $(pkg-config --cflags gio-2.0) -I native tests/notifications_session_test.c native/notifications_bus.c $(pkg-config --libs gio-2.0) -o /tmp/sangui-notification-session-test
env -u DBUS_SESSION_BUS_ADDRESS dbus-run-session -- /tmp/sangui-notification-session-test --isolated-session
```

The peer test uses only an anonymous connected socketpair and synthetic GDBus messages/notifications. The session test creates its own disposable bus and verifies no name takeover, protocol methods, directed signals and release. A sandbox that disallows AF_UNIX bind cannot run the latter; never run it against a real user session as a workaround. Runtime Wayland placement, actual login/lock state observation and event loop integration must be smoke-tested on a real compositor after the coordinator integrates the module.

## Pulse toast stack integration

The polished toast path uses its own `NoticeStack` initialized with
`notice_stack_state()`, alongside the existing protocol/history state. Keep the
single-toast legacy entry point only for backwards compatibility. Use the
352 logical pixel width (`NOTICE_STACK_WIDTH`) and
`notice_stack_height(stack)`, a maximum of three visible 140-pixel cards
separated by 8 pixels. Anchor the layer surface top-right on the selected
output, with 12 logical pixels margin beyond the panel's exclusive zone; allow
the output and top/right offsets to be configured and constrain to the output
work area. Do not steal keyboard focus or create an exclusive zone. A compact
rounded outline separates cards, with app and title hierarchy, bounded wrapped
body and explicit action buttons. No untrusted icon, URL or file is opened.

The motion model is independent of the compositor:

- Before each redraw, call
  `notice_stack_sync(mut stack,mut state,now,reduced_motion)`. It reconciles
  active IDs and existing ghost snapshots, including removal and reflow. Lock
  or DND immediately deletes all visual snapshots. Also clear the visual state
  when disabled, service loss or the center opens, and resume any paused timeout
  via `notice_hover(mut state,0,now)`.
- Fold `notice_stack_wait(stack,now,other_wait)` into the normal event-loop
  deadline after `notice_wait`; during a transition it requests at most one
  frame every 16 ms, and after the final frame it adds no wake. Reconcile and
  draw that final frame even when the last deadline returns zero; when the
  height reaches zero close the surface. Keep it open for the exit animation
  even if `notice_toast(state)` is zero. Respect the compositor frame callback
  or SHM buffer readiness when available. `notice_stack_draw` uses real native
  primitives; the current fallback clears onto the theme background. The host
  should provide a transparent native clear instead of the opaque fallback,
  and set the input region to visible card bounds, excluding ghost/gap
  geometry. Never route keyboard from other applications.
- On pointer entry/motion with no active press, obtain
  `notice_stack_hit(stack,x,y)` and pass it to
  `notice_hover(mut state,id,now)`. This pauses the actual lifetime of that
  toast, restoring the remaining time on departure. On leave pass zero, except
  during an implicit button/gesture grab. Always clear hover on closed surfaces.
- On actual left press hit the rendered card and call
  `notice_stack_press(mut stack,mut state,id,x,now)`; store the drawn revision
  and press coordinates. Forward motion with `notice_stack_drag(mut stack,x)`
  while pressed, and on release call `notice_stack_release(mut stack,mut state,x,now)`.
  A displacement of 92+ pixels, or a 40+ pixel flick with average velocity
  ≥500px/sec, dismisses in either direction and retains a short visual ghost.
  Otherwise it snaps back; only a genuinely stationary click (both coordinate
  deltas ≤5 logical pixels) may subsequently invoke
  `notice_stack_click(mut stack,mut state,id,x,y,drawn_revision,false)`.
  Never invoke actions on a swipe, cancelled gesture, different ID/revision,
  leave, or stale frame. Right release or ellipsis opens the inline controls
  with `notice_stack_click(...,true)` for the right release. Escape calls
  `notice_stack_escape` only from explicitly focused notification UI, otherwise
  expose an opt-in compositor shortcut instead of grabbing the keyboard.
- Reduced motion sets all stack appearance, reflow and snap/exit transitions
  immediately. Actual pointer movement remains direct.
- An app's mute is a grouping preference, not an authorization identity.
  The wire bridge derives a SHA-256 grouping key from a validated, bounded
  desktop-entry hint (case-folded) or sanitized case-folded app label when
  absent. The notification sender remains the sole authority for replacements
  and addressed signals. A muted app keeps ordinary unread RAM history and
  receives no new toast; unmute never replays old toasts. Center cards offer
  mute/unmute even on inactive history. DND remains all-app suppression.
  `notice_load_mutes(mut state)` reads at most 128 opaque keys only during
  explicit daemon startup; `notice_save_mutes(state)` atomically writes
  `$XDG_CONFIG_HOME/sangui/notification-mutes` only on user-initiated rule
  changes. Never persist notification text, sender, summary or body. Report
  persistence failures accurately, don't claim a rule was saved to disk.
  The center and stack clicks change the model only; the host saves if the
  muted vector changed. A locked session cannot perform changes.

A preview invocation
`sangui --preview-notification-toast FILE` renders a synthetic stack via the
same new stack draw function. Test persistent mute storage only in a fixture's
disposable XDG config directory:

```
cc -std=c17 -Wall -Wextra -Werror $(pkg-config --cflags gio-2.0) -I native tests/notifications_mutes_test.c native/notifications_bus.c $(pkg-config --libs gio-2.0) -o /tmp/sangui-notification-mutes-test
/tmp/sangui-notification-mutes-test
```

## Integrated shell runtime

The regular Sangui process now owns a `NoticeRuntime` and registers both
notification layer surfaces in the native poll loop. A neutral bell sits next
to the clock even when the daemon is off, opening a status-only center.
**Settings → Appearance → Notification daemon** is an explicit persistent
toggle; disabled is the fresh-install default. No notification bus or login
observer is started until enabled. A failed acquisition or another owner is
reported in Settings and the center; no takeover, autostart, automatic retry or
system daemon change is performed. Toggle off/on to retry.

Notification toasts use a dedicated TOP layer with TOP|RIGHT anchors, no
keyboard interactivity, no focus grab and exclusive zone zero. The center
uses BOTTOM|RIGHT and on-demand keyboard interaction where supported. Both
choose the panel's actual output by default, rather than an arbitrary
monitor. Optional settings in `$XDG_CONFIG_HOME/sangui/config.ini` are:

```ini
[notifications]
enabled=false
output=DP-1
margin-top=12
margin-right=12
```

Omit `output` to follow the panel. An explicit missing connector or output
too small for the initial surface is not silently replaced with another
monitor. Output names are exact; margins are clamped 0–96 logical pixels.
`sangui reload` closes/reconciles the surfaces with changed settings. The
toast surface uses Cairo ARGB clearing, rounded cards, per-card swipe/entry/
exit opacity, and an input region formed solely from clipped live-card
rectangles; ghosts and transparent gaps have no input.

Privacy stays fail-closed. The system login observer requests only the
current process's logind session and checks present boolean `Active` and
`LockedHint` properties, a known bus owner and local lock lifecycle.
Logind Lock/Unlock signals are observed, and lost/replaced owners invalidate
the observation. Missing properties, absent logind/session or inactive
session keep all contents private. Sangui's Start lock action unmaps both
notification surfaces before launching its locker, and the local guard stays
closed until the child successfully exits; a crashed/failed locker leaves
the guard private. Third-party lock implementations must faithfully publish
their logind lock state; no generic Wayland client can determine another
locker's state independently. Sangui notification surfaces are never on the
lockscreen/overlay layer.

The input path queues native pointer edges and motion in order, rejects stale
drawn revisions, wrong cards, movement-return taps, accidental multi-button
release and leave/cancel. No action is triggered by arrival/hover/swipe.
Mute data remains opaque keys only; failure to persist is shown in history.
The shell pumps the bounded GLib queue even during frame activity and uses
the nearest expiration/motion deadline, so the stack adds no idle wake.
Synthetic previews and tests (never a live desktop D-Bus session):

```sh
blood check
blood test --engine vm -k notification -k toast -k swipe -k mute -k hover -k settings
python3 tests/notifications_preview.py ./sangui
./sangui --preview-notification-motion entry entry.png
./sangui --preview-notification-motion drag drag.png
./sangui --preview-notification-motion exit exit.png
```

The runtime still needs compositor smoke testing of actual layer placement,
pointer grabs and lock/unlock propagation. Headless frames are not evidence
of such a smoke test.
