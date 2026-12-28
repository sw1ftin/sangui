# Architecture

Blood owns the shell's domain models and growing share of production layout, input policy and UI composition. It is not a pure Blood binary: the current build deliberately retains native C interfaces and implementation where required by existing platform bindings or remaining migration work.

- `src/main.blood`, `src/shell_cli.blood`, `src/shell_surfaces.blood`, `src/host/native_host.blood`: process lifecycle, CLI, surface routing and platform interface
- `src/panel/`, `src/panel/taskbar/`, `src/panel/widgets/`, `src/popup_paint.blood`: panel layout, placement, rendering orchestration, task and widget policy
- `src/launcher/start/`, `src/launcher/search/`, `src/launcher/runner/`, `src/settings/`, `src/settings/icons/`, `src/motion.blood`: application/keyboard matching, editable state, settings policy and composition
- `src/capture/`, `src/clipboard/`, `src/notifications/`, `src/controls/`, `src/agent/`, `src/easter-egg/`, `src/palette/`, `src/wallpaper/`, `src/updates/`: component state, policies, interaction and native graphics composition
- `src/host/`, `src/chooser/`: fixed and dynamic Settings pages, designer placement/drop policy, navigation/action routing, shortcut and picker composition, motion and keyboard/pointer geometry
- `config-policy/`: one checked Blood package shared by the shell and Pulse Lock for widget schema/constructor edits, undo and config validation, theme colors, motion and preference settings, durable alias/pin/tray/Places list rules
- `src/services/`, `src/panel/tray_policy.blood`, `src/settings/icons/icon_policy.blood`, `src/agent/agent_transport_policy.blood`: bounded IPC/resource/media/tray/notification/ACP domain policies and image metadata validation
- `src/clipboard/clipboard_ui.blood`, `src/settings/icons/semantic_settings_policy.blood`, `src/settings/icons/semantic_settings_paint.blood`: clipboard composition and icon Settings focus, hit, scroll, dropdown and paint policy; private clipboard payloads and native icon/pixel primitives stay in C
- `native/host.c`, `ui.c`, `config.c`, `taskbar.c`, and the other C adapters: remaining native event-loop, surface and input handling, Cairo/pixel primitives, text/icon/PNG processing, GLib/GIO data and persistence, compositor/IPC, system/D-Bus and process transport, and remaining UI implementation
- `lockscreen/`: separately compiled Blood logic and C Wayland/Cairo/XKB/PAM boundary; `plugin-sdk/runtime/`: separately compiled Blood policy and native sandbox/process boundary

Internal `src/` folders share the `sangui` namespace and root package; matching Blood tests remain next to their subsystem.

Generated protocol files retain their upstream notices. No duplicate GUI framework is required. See [benchmarks](benchmarks.md) for measured migration metrics and [native regression](design-review.md) for pixel comparisons. Remaining C is not claimed to be only a thin ABI.
