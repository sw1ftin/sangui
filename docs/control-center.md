# Compact control widgets

Blood owns the control state, explicit pointer-hit actions, status labels,
OSD transition/deadline, and Cairo-host UI. Linux transport is
`native/control_center.c`; it requires only the existing GIO/GLib dependencies.
Optional commands: WirePlumber's `wpctl`, PulseAudio-compatible `pactl`
for event subscription, and `brightnessctl` / `ddcutil` for brightness changes. No
commands execute when controls are not requested, apart from explicitly
enabled caffeine holding its descriptor.

## Enable and use

Open Settings → Panel layout → Widget library, select **Controls**, and
add or drag it to the panel. This opt-in strip is off by default; the
clock remains a separate widget. Its 214 logical pixels contain six
independent controls in order: battery/power profiles, audio,
display/keyboard brightness, network, Bluetooth and caffeine. Click one icon for
its compact, separate popup; click it again or press Escape to close.
Clipped icons do not accept actions. An unavailable device or backend
is indicated in grey, with an explicit unavailable state in its popup.
The controls never request credentials or change device settings until
a valid left-button press/release or explicit keyboard action on the relevant control.

The adaptive Power popup shows the observed charge, state, and positive compatible time estimate (only when provided by UPower), the actually advertised power profiles, and the Keep awake session inhibitor. On a desktop without a battery, battery details are omitted.
Sound combines a compact master volume/mute row, current output and input selectors, and observed app streams. The default **Mixing desk** uses vertical channel faders; **Channel rack** uses horizontal controls. Choose Settings → Tools & Services → System services → Mixer layout, or set `[controls] mixer_layout=desk` (default) or `rack`. Both share the same actual backend and settings. Inner sizing/fader/press motion follows the global motion scheme and the Hover feedback setting, separately from popup-opening effects. The popup grows with observed contents up to available screen space and a compact maximum; wheel/paging controls appear only for additional rows/columns. Outputs with less than 300 logical pixels of available popup height use the space-efficient rack temporarily, preserving the saved desk preference and at least 40 logical pixels of fader travel whenever the desk is shown. Clicking an output/input opens the observed device list; clicking the same header returns to applications. Tab cycles views, Up/Down focuses rows, Left/Right adjusts volume, Enter toggles mute or selects a device. While held, volume and brightness slider values follow the raw pointer immediately; changes commit exactly once at release. The mixer is enabled by default when Controls is present; disable it in Settings → Tools & Services → System services → Audio mixer, or set `[controls] mixer=false`. Display brightness uses independently observed kernel and optional DDC/CI monitor devices; keyboard backlight appears only for actual supported keyboard LED devices. The content-sized Display popup uses the same tactile sliders and shared motion, explicit refresh, and actual value/max. Screen brightness is bounded to nonzero hardware raw values; keyboard may be turned off. Network and Bluetooth menus grow with their observed cached network/device rows, within the output work area, and page only beyond capacity. Network and Power share the same bounded content-size spring and Hover feedback setting as Sound; input is disabled until the compositor confirms the settled geometry. Network distinguishes observed Ethernet state, link speed and NetworkManager primary connection, including when Wi-Fi radio is off. Wi-Fi and Bluetooth retain their radio toggle. Bluetooth device symbols and battery values use reported device properties. Scan is explicit; known Wi-Fi profiles and paired Bluetooth devices are actionable. Unconfigured secured Wi-Fi and unpaired Bluetooth say to configure/pair in system settings; Sangui does not handle credentials. Set `[controls] connections=false` or switch off the Connection picker in Settings → Tools & Services → System services for the original radio-only popup.
Caffeine is a session-only inhibitor, not a persisted setting.
If caffeine is on, removing the strip does not silently cancel the
user's inhibitor: add the strip again and toggle caffeine off, or
stop Sangui to release it.

Select Controls in the constructor and turn on **Show volume / brightness
OSD** to display a compact top-center overlay for 1.2 seconds after
an observed change. No OSD appears on first discovery; it does not take
pointer or keyboard focus. This option is independent of panel visibility
and off by default. Without a supported event source, open the relevant
control popup to refresh the state; not all hardware provides
reliable unsolicited backlight events.

Mixer app icons use bounded theme icon names from observed audio-server metadata, never arbitrary file paths. The selected stream is revalidated by the audio backend before dispatch, and a geometry revision invalidates presses across resizes. Visual animation does not change hit targets or optimistic device values.

The panel module is serialized as `controls` in the existing INI layout
and its OSD preference as `[controls] osd=true`. These settings configure
Sangui only, never the device settings themselves.

## Native integration

The constructor reserves module ID 31 and setting code 42. The popup
modes are 83 (control detail) and 84 (noninteractive OSD). The Blood
model owns strip geometry, press/release validation and OSD expiry;
native host reports genuine button gestures and supplies the same
layer-shell surfaces and shared GLib/Wayland wait loop as existing
widgets. No dedicated polling thread or second D-Bus loop is used.
The transport's demand mask is 63 with the strip enabled, otherwise
only the opted-in OSD bits (6) and active caffeine bit (32). Opening
details explicitly refreshes that device. Changes to device state are
observed through revision updates and never applied optimistically.
On exit, demand is reset to zero and the inhibitor closes.

## Capabilities and limits

Negative means unavailable, not off or zero. Battery reads UPower's
DisplayDevice IsPresent, Percentage and State; PPD reads advertised
Profiles and ActiveProfile through the current or legacy D-Bus service.
A desktop without a battery can still have a supported power profile.
The connection picker reads cached NetworkManager access points and relevant saved device profiles, and BlueZ known devices on the first adapter. Wi-Fi scan requests and Bluetooth discovery only begin on explicit action; Bluetooth discovery is stopped for Sangui’s own D-Bus sender on hide or after 15 seconds. Open unconfigured Wi-Fi uses a volatile, nonpersistent connection; no passwords or secret APIs. Bluetooth pairing is left to the system agent. Battery is shown only when BlueZ reports Battery1.Percentage. Async calls are bounded; D-Bus unique service owner and exact target are revalidated before explicit connect/disconnect.
Caffeine obtains a logind Inhibit idle:sleep block descriptor on explicit
on; this is a real inhibitor, not guaranteed against policy override.
Process exit closes the descriptor even if graceful shutdown is skipped.

Audio queries the current default sink with wpctl. It accepts 0–100%
volume and mute; amplified levels above 100% are represented at the 100%
end of this bounded control. One pactl subscribe child is active only with
audio demand; sink/source/server events coalesce for 100ms. The advanced mixer uses optional pactl JSON support (PulseAudio or PipeWire Pulse server); rows are bounded to 48 per tab. Explicit refresh and observed audio events refresh only an open mixer; bounded subprocess operations run off the UI thread, canceled on close. Every edit checks the rendered revision and re-reads the exact target identity before dispatch. Unsupported or disconnected backends show unavailable rather than synthetic devices. No recording is initiated, and no shell is used. The basic master slider remains the wpctl control. The adapter does not
claim device-level PipeWire recording status. The basic brightness OSD remains best-effort on the first usable kernel backlight. The advanced Display popup reads actual kernel device scales, standard keyboard backlight LEDs, and external DRM-linked DDC targets (using monitor model only when supplied in the actual EDID), with optional `brightnessctl` and `ddcutil` commands. It uses exact target identity, observed raw scale, no shell, and explicit user gestures. DDC reads are targeted only for connected real DRM/EDID/bus identities while the popup is open; no broad hidden scan. Unsupported tools expose read-only observed rows or N/A, not a fabricated off state.
A file monitor and explicit refresh provide best-effort event delivery;
not all drivers emit useful events. No screen gamma/night-light or
mic/camera/screenshare indicator is exposed because a functioning backend
has not been verified. This is intentionally not a false off state.
Local D-Bus calls use no service auto-start and a 500ms call deadline;
optional subprocesses get a bounded execution window. No direct network requests; NetworkManager or BlueZ performs only explicit user-selected connection actions.

## Tests and fixture preview

Use the usual `blood check` / `blood test`. Strict transport checks:

```sh
sh tests/service_policy_native.sh
# Optional isolated fake logind bus:
sh tests/service_policy_native.sh --session
```

The D-Bus test supplies a private fake logind service with a real pipe
descriptor so it cannot change the owner's system. A restricted environment
may deny Unix sockets; run on a developer machine in that case.
The fixture renderer uses the real native host with only illustrative
state. It never acquires an inhibitor or touches local system settings:

```sh
blood build --release -o ./sangui
./sangui --preview-control-strip strip.png
./sangui --preview-control-center 0 battery.png
./sangui --preview-control-center 5 audio.png
./sangui --preview-audio-mixer 0 apps.png
./sangui --preview-audio-mixer 1 outputs.png
./sangui --preview-audio-mixer 2 inputs.png
./sangui --preview-connections 0 wifi.png
./sangui --preview-connections 1 bluetooth.png
sh tests/connections_native.sh
sh tests/brightness_native.sh
./sangui --preview-brightness 0 2 1920 1080 display.png
./sangui --preview-control-osd osd.png
python3 tests/control_center_integration.py ./sangui
sh tests/blood_config_fixture.sh
```

The native fixture exercises real press/release dispatch, rejects a right
click, an unmatched press, a release without a press, and a pointer
leave. The config test uses a temporary configuration root and proves
that the tile and OSD are optional and persist correctly. Live
compositor and actual device changes are not claimed. All additions use
the repository license and existing linked GLib/GIO libraries; optional
system executables are not bundled.

If a kernel brightness row says **Install brightnessctl**, the existing brightness
can be read, but its optional userspace control tool is missing. On Arch/CachyOS
install the official `brightnessctl` package and refresh the Display popup.
For supported external monitors, `ddcutil` is separate. **Access denied** is
reported only for an observed permission/authorization error; unsupported
devices, timeouts and changed target identities are distinguished. The tools
use the permissions of your ordinary local session (see the upstream
[brightnessctl permissions guide](https://github.com/Hummer12007/brightnessctl#permissions)).
Sangui does not run elevated or modify device permissions.

## Night Light

Settings → Network & Devices → Night Light offers **Off** (default), **Manual**,
or a local-time **Schedule**, including overnight ranges. Temperatures from
3000–6500 K use an approximate warm display correction; 6500 K is neutral and
releases gamma controls. Equal start and end times disable the schedule.

The compositor must advertise `zwlr_gamma_control_manager_v1`. Sangui uses
one control per supported output on its existing output-probe connection,
does not displace other gamma controllers, and releases controls when disabled
or on exit. Unsupported or refused outputs are reported instead of pretending
that the color changed. An active schedule rechecks local time on minute
boundaries, including changes to the system clock. It does not poll while off
or in manual mode.

The same preferences can be edited in the INI file and reloaded:

```ini
[night-light]
mode=off
temperature=4200
start=22:00
end=07:00
```

The nominal temperature is not a calibrated measurement of a specific monitor.
The Blood model uses a Planckian-locus chromaticity approximation (Kang et al.,
2002), normalized to its 6500 K white point before conversion to bounded
per-channel ramps.
