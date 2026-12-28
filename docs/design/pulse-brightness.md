# Pulse Display controls

Design checkpoint, not a claim that hardware is already integrated.

## Interaction

Click the brightness panel icon for a content-sized Display menu. Each actual independently controllable display gets one compact row with connector/model label, observed percentage, tactile slider and optional backlight-kind icon. A keyboard-backlight section is omitted when no matching device exists. Keep a single explicit refresh button and no background DDC scans. Use the same geometry and motion vocabulary as Pulse Sound: no fixed empty regions, constrained work-area size, paging only beyond capacity, immediate stable hit regions with rendered revision validation. Screen brightness never intentionally sets raw zero; keyboard backlight may be extinguished. An unsupported/unreadable display must say unavailable, not show 0% or a fabricated slider. Never substitute gamma adjustment for hardware brightness.

Night Light is a separate optional row with Off, Manual and Schedule modes. Temperature range 3000–6500 K, local scheduled start/end (overnight supported). No location access; equal times are not an all-day schedule. Persist and expose all preferences in Settings, use explicit enable before gamma acquisition, default Off. On output removal, unsupported or failed gamma ownership, compositor reconnect or shell stop, release owned gamma objects and never interfere with another client. Show observed capability, requested state and failure separately.

## Native boundary plan

- Internal kernel backlight: enumerate actual `/sys/class/backlight` devices only with valid observed current/max; associate physical connector only when supported by actual device data. Do not assign arbitrary eDP names or duplicate competing implementations for one screen. Existing basic backlight control remains available. Use bounded exact raw brightness via existing optional `brightnessctl`, no shell or elevated privileges. Match exact device class and identity, reject wildcards; revalidate before a user-requested write, refresh observed value after completion. No write when hidden.
- External displays: optional DDC/CI backend, no mandatory dependency. Explicit discovery in an asynchronous bounded worker, only actual `getvcp 10` continuous value/max enables a slider (capability strings may be incomplete). Use DRM connector/EDID and exact observed DDC bus identity, never an unstable ordinal after a hotplug. If mapping cannot be established, show an unavailable or explicitly unmapped hardware row without attaching it to a guessed Wayland output. Revalidate live target before writes; preserve authorization and cancellation; no hidden scans, no background polling. Do not invoke scan or write on unrelated I2C devices. DDC devices exposed through kernel backlight should be deduplicated against DDC/CI controls.
- Keyboard: use actual LED class device whose function is `kbd_backlight`; do not include caps lock/power/RGB decorative indicators. Exact device and native raw/max. Optional `brightnessctl -c leds` with exact identity; separate value from display brightness.
- Night Light: use compositor-advertised `zwlr_gamma_control_manager_v1` only. One exclusive object per supported output; wait for known valid gamma size before setting bounded RGB ramps using native-memory u16 tables, with a bounded fd and correct byte length per protocol. Treat `failed` as invalid/unavailable immediately. Destroy releases ownership/restores compositor state; never attempt to steal another client's gamma control. Schedule only evaluates when enabled and at next boundary/date/timezone change, not per frame. No external process or global config modification.

## Sources and tests

- Kernel backlight ABI: https://www.kernel.org/doc/html/latest/admin-guide/abi-stable.html
- Kernel keyboard LED naming: https://docs.kernel.org/leds/leds-class.html
- brightnessctl interface and authorization: https://github.com/Hummer12007/brightnessctl
- DDC/CI selection and reads: https://www.ddcutil.com/display_selection/ and https://www.ddcutil.com/command_getvcp/
- Wayland protocol: https://github.com/swaywm/wlr-protocols/blob/master/unstable/wlr-gamma-control-unstable-v1.xml

Blood's initial policy implements bounded raw conversion, revision/identity checks, schedule and gamma capability validation. Further native tests must use an isolated fake device directory, mock executable/argv/descriptor transport, private compositor protocol fixture and simulated clock. Do not use the test runner's actual monitor, keyboard LED or gamma state. Native UI fixture must cover one/two/five devices, no devices, unavailable optional tools, stale target after hotplug, small work areas, scaled 1×/2× and keyboard selection. No real device support is claimed until these boundaries are implemented and tested.
