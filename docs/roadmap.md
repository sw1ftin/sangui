# Current roadmap

Sangui targets Hyprland first. The completed checkpoints are built with Blood 0.0.30 and native Wayland shared memory/Cairo. All listed completed features have headless/unit or synthetic native fixture coverage; this is not a certification of a live compositor session.

## Implemented

- Bottom panel with independent output layers, primary/all displays, centered dock group, local workspaces/windows, repeatable widget instances and visible drag/drop designer. Shared services are not duplicated per output.
- Stable desktop-ID taskbar pins, grouping/order, focus and explicit window actions, interactive delayed grouped previews with bounded one-shot Hyprland capture or title/icon fallback. The capture protocol is optional. No global pointer warp or compositor settings changes.
- Compact Start Home with configurable rows, folders, continuous All Apps scrolling, local opt-in launch history, Places/profile/power actions with confirmation; Quick Run uses fixed input geometry and quick result expansion. Both support aliases, transliteration, wrong-layout and bounded typo matching, Unicode edits and local shortcut overrides.
- Native Settings window, grouped navigation/search, dropdowns, sliders and numeric fields, per-role semantic icons, two bundled wallpapers and adaptive/fixed palettes, optional generated compositor theme, rounded ordinary background transparency, configurable motion and reduced motion. System portal chooser by default; optional own native chooser.
- Compact tray and hidden icon grid, persistent drag order and content-fit DBusMenu; clock/date and calendar, resource widgets, MPRIS, optional notifications and OSD, battery/power profiles, audio/brightness, Wi-Fi radio, Bluetooth adapter and caffeine controls.
- Frozen screenshot and per-output selection, original-resolution drawing/redaction/text/undo, pan/zoom, explicit copy/save and exclusive Save As. Cursor excluded by default. Local optional animated wallpaper backend and opt-in RAM-only clipboard history with sensitive MIME filtering, bounded thumbnails, pin/expire and clear.
- Optional ACP Agent Hub drawer with local explicit provider/model/project setup, permission approval, bounded stream/cancel and supported session-list/resume; opt-in native plugin companion with reviewed source, explicit capabilities, hash-pinned approval and mandatory successful isolation. Separate experimental PAM/session-lock client with local effective keyboard layout and optional profile greeting.
- Independent visual review and real renderer baseline, actual C→Blood migration of panel/popup geometry and painting, Start grid/order, Runner geometry, Settings search/option/controls, taskbar grouping/projection, clipboard metadata and monolith decomposition. See [architecture](architecture.md), [design review](design-review.md) and [benchmarks](benchmarks.md).

## Target-machine release gate

- Run a genuine Hyprland session smoke: rapid toggle/reload, exclusive zones, keyboard focus/outside dismissal, hotplug and mixed scale, grouped preview capture and actions, tray registration/submenus/drag, screenshot with menus visible, pointer drag and paste. Validate native screenshot/export and portal in the actual desktop environment.
- Verify real D-Bus service ownership/coexistence, clipboard data-control support, controls/media hardware and video wallpaper process lifecycle. Test actual Agent Hub adapters and local plugin isolation with the positive probe; keep unsupported or unapproved functionality unavailable. Check PAM with explicit auth probe, reviewed policy and recovery before invoking the lock screen.
- Deferred tray bug: a client (Telegram Desktop) created an active SNI item but was absent from the watcher registration list. Determine whether registration was never sent or was rejected; test restart ordering and actual bus request before altering icon rendering.
- Measure matched live workloads with the [process-tree benchmark](../benchmarks/live-compare/README.md), including compositor baseline, CPU, RSS/PSS, one and two displays, idle and actual interactions; only report measured results. Headless before/after metrics are not a live cross-shell comparison.

## Further capabilities and boundaries

- Complete supported device details and discoverability: full network connection picker if appropriate, remaining battery estimate when reported by the backend, night light and mic/camera/screencast indicator only from real supported state. Unsupported means unavailable, never a fabricated inactive value. Keep utilities compact and separate from Start.
- Extend the general trusted plugin API to direct Quick Run contributions and editable per-plugin configuration, preserving explicit grants, no network by default and fail-closed sandbox behavior. No automatic external installs or unreviewed execution.
- Optional clipboard disk persistence needs an explicit privacy design and opt-in; current history is RAM-only. Keep raw retained content away from policy copies, no telemetry or secret logs.
- Continue Blood-first migration of remaining native UI/domain logic in small tested slices while retaining low-level Wayland/Cairo/XKB/GIO/GLib/PAM/D-Bus/IPC boundaries and generated bindings. Preserve actual ABI/protocol and pixel fixtures; move pure tests into Blood, not duplicate C stubs. Current C is not solely thin ABI.
- Fractional scaling, full IME/Compose, accessibility and further Niri parity remain work. Add external application theme export only as explicit user-owned generated files, never rewrite unrelated global configuration.

Use short conventional commits and merge verified checkpoints gradually, with no forced history rewrite. Keep original assets/licensing and native resource budgets.
