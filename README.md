<div align="center">
  <img src="assets/sangui.svg" alt="Sangui logo" width="80" />
  <h1>Sangui</h1>
  <p>Lightweight Hyprland shell built with Blood.</p>
  <p><a href="#installation">Install</a> · <a href="#quick-start">Quick start</a> · <a href="docs/guide.md">Documentation</a></p>
</div>

![Sangui panel, Start Home and visual panel designer on Pulse](docs/desktop.png)

<sub>Composite of the actual native renderer surfaces on the bundled Pulse wallpaper, with sample desktop state. Not a live compositor screenshot.</sub>

Sangui combines *sanguis* (Latin for “blood”) and GUI. Built around Blood, Wayland shared memory and Cairo, it needs no wgpu, Vulkan, Qt, GTK or webview runtime. Hyprland is the primary target; Niri support is partial. Live integration is still experimental.

## Features

- **Panel** — multi-display workspaces, task dock with pins and grouped window previews, repeatable widgets, layout/language, tray and device controls
- **Start & Quick Run** — customizable Home, app grid, folders, Places, aliases, Cyrillic/Latin search and explicit commands/providers
- **Personalization** — visual panel designer, searchable Settings, themes, wallpaper palettes, per-role icons, transparency and motion
- **Tools** — frozen region/screen capture, annotation and Save As, optional RAM-only clipboard history and notifications
- **Idle manager** — opt-in AC and battery profiles for automatic lock, display power and suspend ([guide](docs/idle-manager.md))
- **Extensions** — optional Blood plugin SDK and guarded panel/action integration, local ACP Agent Hub
- **Wallpaper & lock** — optional static/video wallpaper management and separate experimental PAM/session-lock client

## Gallery

| Clipboard history | Clipboard search |
| :---: | :---: |
| <img src="docs/screenshots/clipboard.png" alt="Clipboard with a pinned link, code, text and wallpaper thumbnail" width="360" /> | <img src="docs/screenshots/clipboard-search.png" alt="Clipboard filtered to matching design-related text and a pinned link" width="360" /> |

| Start | App folders |
| :---: | :---: |
| <img src="docs/screenshots/start.png" alt="Start app grid, recent apps and Places" width="420" /> | <img src="docs/screenshots/start-folder.png" alt="Start with the Work folder expanded" width="420" /> |

<details>
<summary>Quick Run, screenshot editor and panel designer</summary>

<img src="docs/screenshots/quick-run.png" alt="Quick Run with matching app results" width="580" />

| Screenshot editor | Panel designer |
| :---: | :---: |
| <img src="docs/screenshots/editor.png" alt="Native screenshot editor highlighting the panel designer center zone" width="450" /> | <img src="docs/screenshots/settings.png" alt="Settings with drag-and-drop panel designer and widget library" width="450" /> |

</details>

<sub>Native headless renders with synthetic demo inputs, not live desktop captures. [Reproduce the gallery](docs/screenshots/README.md).</sub>

## Installation

### Installer

From a source checkout, install [Blood](https://github.com/anomalyco/blood#readme) first, then run:

```sh
./install.sh --dry-run
./install.sh
```

The installer builds with Blood 0.0.28 as your normal user. It asks before using `sudo` for system dependencies; pass `--skip-deps` if they are already installed. No compositor configuration, PAM or global installation is changed. It installs the main shell under `~/.local/bin` and desktop entries, icons and wallpapers under `${XDG_DATA_HOME:-$HOME/.local/share}` (absolute paths only). Conflicting file/directory destinations are refused; files are staged before the executable is replaced.

Arch/CachyOS remains the documented desktop target. The x86-64 source installer has passed headless `--skip-deps` checks on Ubuntu 24.04 and Fedora 44 with preinstalled dependencies, including the user-local executable and XDG resources. Ubuntu also passed the Blood and native suites; Fedora rendered a headless preview. Automatic dependency installation, Debian and other distribution releases, and real Wayland sessions on Ubuntu/Fedora have not been validated. Use a distribution with Clang 16+ and the Blood-supported CPU/glibc requirements; see [the guide](docs/guide.md).

### Arch Linux / CachyOS

Install [Blood](https://github.com/anomalyco/blood#readme), then build from source:

```sh
sudo pacman -S --needed base-devel clang lld git wayland cairo libxkbcommon glib2 json-c gdk-pixbuf2 librsvg ttf-dejavu hicolor-icon-theme
blood toolchain install 0.0.28
git clone https://github.com/sw1ftin/sangui.git
cd sangui
blood build --release -o ./sangui
```

Install into your user directory (make sure `~/.local/bin` is on your `PATH`):

```sh
install -Dm755 sangui "$HOME/.local/bin/sangui"
install -Dm644 assets/sangui.settings.desktop "$HOME/.local/share/applications/sangui.settings.desktop"
install -Dm644 assets/sangui.agent-hub.desktop "$HOME/.local/share/applications/sangui.agent-hub.desktop"
install -Dm644 assets/sangui-settings.svg "$HOME/.local/share/icons/hicolor/scalable/apps/sangui-settings.svg"
install -Dm644 assets/sangui-agent-hub.svg "$HOME/.local/share/icons/hicolor/scalable/apps/sangui-agent-hub.svg"
install -Dm644 assets/pulse.jpg "$HOME/.local/share/sangui/wallpapers/pulse.jpg"
install -Dm644 assets/pulse-angular.jpg "$HOME/.local/share/sangui/wallpapers/pulse-angular.jpg"
```

Optional extras: `grim`, `slurp`, `wl-clipboard` for capture; an app icon theme such as Breeze; `wpctl`, `pactl`, `brightnessctl` for device controls; `ddcutil` for displays with DDC/CI; `mpvpaper` for video wallpaper; `ffmpeg` for optional local animated avatar import. Install only what you use.

## Quick start

Stop your old panel, then start `sangui` in a Hyprland session. Open Settings from the Start menu or run `sangui settings`. In Appearance → Icons, select a preset or override each semantic icon individually; local PNG masks use your configured file chooser.

For current Hyprland Lua configuration:

```lua
hl.on("hyprland.start", function()
    hl.exec_cmd("sangui")
end)
hl.bind("Super_L", hl.dsp.exec_cmd("sangui toggle"), { release = true })
hl.bind("SUPER + Space", hl.dsp.exec_cmd("sangui runner"))
hl.bind("SUPER + SHIFT + Space", hl.dsp.exec_cmd("sangui settings"))
```

<details>
<summary>Legacy hyprland.conf</summary>

```conf
exec-once = sangui
bindr = SUPER, SUPER_L, exec, sangui toggle
bind = SUPER, SPACE, exec, sangui runner
bind = SUPER SHIFT, SPACE, exec, sangui settings
```

</details>

These are optional, manual bindings. Sangui does not write compositor configuration. Check the solo-Super release binding against your compositor's version and existing shortcuts.

| Command | Action |
| --- | --- |
| `sangui toggle` | Open or close Start |
| `sangui runner` | Search apps or type `>` followed by a command |
| `sangui settings` | Customize the shell |
| `sangui tray` | Show hidden tray icons |
| `sangui clipboard` | Open or close clipboard history |
| `sangui capture region` / `sangui capture screen` | Capture with your configured export behavior |
| `sangui screenshot edit region` | Capture and explicitly open the editor |
| `sangui agent-hub` | Open the optional native ACP drawer |
| `sangui theme export` | Generate Hyprland theme files |
| `sangui reload` / `sangui stop` | Reload config / stop the daemon |

Settings persist in `$XDG_CONFIG_HOME/sangui/config.ini` (usually `~/.config/sangui/config.ini`). User themes and wallpapers live in sibling directories; managed plugin builds are stored under `$XDG_DATA_HOME/sangui/managed-plugins`. See the [configuration guide](docs/configuration.md) for examples. Wallpaper management, clipboard history, notifications and agents are opt-in. The [clipboard guide](clipboard/README.md) explains the privacy limits.

### Optional plugins

Build and install the companion only if you intend to use reviewed local Blood plugins:

```sh
(cd plugin-sdk/runtime && BLOOD_JOBS=1 blood build --release --frozen -o ../../sangui-plugin-host)
install -Dm755 sangui-plugin-host "$HOME/.local/bin/sangui-plugin-host"
```

The companion must sit next to the shell binary. A real, positive `bubblewrap` isolation probe and explicit per-capability approval are required before activation. See the [SDK](plugin-sdk/README.md) and [Settings guide](plugin-sdk/runtime/SETTINGS.md). No plugin runs automatically; direct Quick Run plugin dispatch is not implemented.

### Optional lock screen

The locker is not built or enabled by the main install. It requires `pam`, a compositor supporting `ext-session-lock-v1`, an administrator-reviewed `/etc/pam.d/sangui-lock` and a tested recovery path.

```sh
# Arch/CachyOS: optional dedicated PAM package, normal user, prompts before install
./lockscreen/install-pam-arch.sh
(cd lockscreen && blood build --release -o ../sangui-lock)
install -Dm755 sangui-lock "$HOME/.local/bin/sangui-lock"
sangui-lock --test-auth
sangui lock --check
```

The explicit auth probe tests one local password without locking; preflight checks prerequisites. The PAM package refuses to overwrite an existing service. No default lock binding, runtime PAM changes or insecure fallback. Read the [locker safety guidance](lockscreen/README.md#secure-lock-experimental) and test in a disposable session before `sangui lock`. Real PAM authentication and live compositor lock have not yet been verified.

## Documentation

- [User guide](docs/guide.md) · [Configuration](docs/configuration.md) · [Settings](docs/settings-groups.md)
- [Architecture](docs/architecture.md) · [Development](docs/development.md) · [Roadmap](docs/roadmap.md)
- [Start](docs/start-home.md) · [Quick Run](docs/runner-providers.md) · [Widgets](docs/system-widgets.md) · [Agent Hub](docs/agent-hub.md)
- [Design](docs/design.md) · [Native visual regression](docs/design-review.md) · [Benchmarks](docs/benchmarks.md)

Run `blood check`, `blood test`, `blood lint` and `python3 tests/preview.py ./sangui` from the built checkout. Headless rendering and synthetic protocol tests do not establish idle RAM/latency, live Hyprland, real PAM, real portal dialogs/video playback or a positive plugin isolation result on your machine.

## License

Original Sangui code and assets: [WTFPL v2](LICENSE). Third-party and generated protocol files remain under their respective licenses; see [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).


### Desktop widgets

Desktop widgets are **off by default**. Open Settings → Panel & Displays → Displays to enable the clock, local media controls and CPU/memory history. Open Edit widget layout to see the selected display on a visible logical 12-pixel grid. Cards follow the pointer immediately and snap only on release. Add/remove the three fixed-size cards for that display, use the arrows to select a monitor, and press Done or Escape to leave the editor. Only the explicit editor owns full-display input; normal cards remain passive. Clock and resource cards are pointer-transparent normally, and media intercepts only enabled buttons. Each small widget uses the Wayland bottom layer, reserves no panel space, and never asks for keyboard focus.

The optional manual configuration in `~/.config/sangui/config.ini`:

```ini
[desktop-widgets]
enabled=true
clock=true
media=true
resources=true
all-outputs=false
# Empty output follows the configured primary panel display (including fallback).
output=
# If an explicitly chosen display disappears, widgets stay dormant by default.
fallback=false

[desktop-widget:DP-1]
clock-enabled=true
clock-x=24
clock-y=24
media-x=24
media-y=144
resources-x=24
resources-y=312
```

Per-display positions persist on a completed drop. The default card switches apply to displays without an explicit per-display enabled preference. The visual editor saves explicit preferences and the selected display in single-display mode. On smaller outputs positions are clamped; cards that cannot fit stay dormant. No weather or network provider runs implicitly. CPU/memory sampling and MPRIS share the panel's existing demand-driven services, and disabled desktop widgets add no timers or surfaces.

### Weather

Weather is an optional panel widget, **not installed and not connected by default**. Open Settings → Tools & Services → Weather to add it. Separately enable Open-Meteo network access, then choose a city: type a query, submit the search, and select the intended result. Sangui never infers your location from IP, account, system timezone or device coordinates.

The widget shows the current model-derived temperature and condition when available. Open its forecast for three or five daily entries; select Celsius or Fahrenheit in Settings. Inactive, unavailable, stale and failed states are explicit, not replacement sample data. Removing the widget clears its in-memory forecast. Disabling network access stops all requests immediately; any retained forecast is explicitly marked offline/stale. A city remains saved until explicitly cleared, so removing and re-adding the widget does not require setting it up again.

The optional provider uses the Open-Meteo geocoding and forecast APIs through an installed `/usr/bin/curl` (HTTPS only; no redirects or user curl configuration). No key is required for the provider’s free non-commercial service; see its [terms](https://open-meteo.com/en/terms). Search runs only on explicit submit; forecast refresh is demand-driven with a bounded in-memory cache, 30-minute refresh and no background requests while Weather is absent or not visible. Weather data: [Open-Meteo](https://open-meteo.com/) under [CC BY 4.0](https://open-meteo.com/en/license); city data via [GeoNames](https://www.geonames.org/) through the [Open-Meteo geocoding API](https://open-meteo.com/en/docs/geocoding-api). Temperature values are rounded and optionally converted for display.

### Workspace overview (Hyprland)

Run `sangui overview` to open a transient overview on the focused monitor.
It lists existing regular workspaces from all monitors, including empty ones,
with mapped, non-hidden windows. Drag a window card onto another workspace
to move it without switching focus. Use the wheel or Page Up / Page Down
to browse more cards; Esc or losing keyboard focus closes the overlay.

Window cards use icons and titles by default. To explicitly allow a short,
in-memory capture of up to four currently visible windows, run
`sangui overview --thumbnails`. Unknown/inactive/locked sessions, unsupported
capture protocols and other workspaces use the icon/title fallback. Captures
are not stored on disk, are discarded with snapshot changes and stop on exit.
No periodic capture or background service is added.

Example manual Hyprland bind (choose a free key):
`bind = SUPER, TAB, exec, sangui overview`.
The shell never edits your compositor configuration.

### Keyboard shortcuts (Hyprland)

Run `sangui shortcuts` for a searchable, read-only snapshot of your active
Hyprland bindings. Search by key combination, action, submap or flags; Page
Up / Page Down and the scroll wheel browse matching rows, Esc closes.
Descriptions supplied by Hyprland are shown when available. Opaque Lua
callbacks and command bindings without descriptions are labeled generically;
raw command arguments are intentionally not displayed or searched. No bind
is executed and no compositor configuration is loaded or changed.

Example manual bind (choose a free key):
`bind = SUPER, F1, exec, sangui shortcuts`.

### Physical displays

Open Settings → Displays to see the compositor's monitor arrangement. Drag one enabled display, choose its advertised resolution and refresh rate, scale or orientation, then Apply. Keep the temporary layout within 15 seconds or the independent guardian attempts to restore the previous layout. Refresh after the result before editing again.

The optional wlr-output-management protocol is required for editing; unsupported or incomplete state is shown without applying changes. No compositor configuration files are rewritten. `sangui display` remains a standalone read-only inspector. See [display safety](docs/display-transactions.md) for the transaction details.

### Gaming (Hyprland)

Settings → Network & Devices → Gaming can export an optional focused-game pointer confinement rule for fullscreen and maximized games. Review and manually include the generated Lua file; Sangui never edits or reloads your compositor configuration. See [Gaming](docs/gaming.md) for the module path and exact per-game matches.

### Input devices (read-only)

Run `sangui input` to inspect Hyprland's pointer devices, keyboard keymaps and
configured layouts, and separately the global pointer, touchpad, and keyboard
settings reported by the compositor. Pointers includes mice and touchpads;
Hyprland does not reliably identify the hardware type or expose every per-device
effective setting. Reported default speed is not current sensitivity. Unknown
values remain unavailable, rather than inferred from config defaults.

Choose a category or press Tab, use the arrows to select a reported device,
scroll if needed, and press R or Refresh for a fresh read-only snapshot. Esc
closes. The inspector sends only fixed `devices` and `getoption` queries;
it does not alter settings, switch keymaps, emulate input, or access raw devices.

Separately, left-click the panel's keyboard-language indicator to cycle an
exactly identified Hyprland main keyboard through its actual configured layouts.
The action is available only with a known current index and at least two layouts;
the new label follows observed compositor state. No global or guessed keyboard
is selected, no config is written, and unsupported compositors stay read-only.

### Screen recording (optional)

Run `sangui record`. Choose an exact output, 15/30/60 FPS and MP4 or MKV,
and optionally an identified physical microphone (off by default). Continue
moves a compact visible control onto that display; only its explicit Start
button launches the optional `wf-recorder` backend. The control remains
visible and will be included in the recorded output. Stop finalizes to a
private temporary file; Save explicitly publishes a unique local file under
`$XDG_VIDEOS_DIR/Sangui` (or `~/Videos/Sangui`). Discard cancels without
publishing. No capture is started automatically or hidden in the background.

The controller stops/discards if active-session privacy, exact output identity
or indicator visibility cannot be verified. Region capture is currently
unavailable: the supported backend can silently expand an invalid region to
an entire output, which Sangui refuses. It requires compatible compositor
protocols and installed `wf-recorder`; optional verified microphone selection
additionally requires `pactl` and Pulse support in that backend. Actual codecs
and compositor support depend on the local installation. No packages are
installed by Sangui. An abrupt controller kill stops its owned child immediately;
a private unfinished `.sangui-recording-*` directory can remain after a crash,
never published as a recording.
## Calendar and tasks

Click a panel clock to open Calendar. A wide display shows events and tasks beside the month; a narrow display has a Calendar/Events switch. Pick a date and add an all-day event, time (`HH:MM`) or time range, or a task. Click a row to edit it; repeating events support daily, weekly, monthly or yearly recurrence with an optional end date. Editing or deleting a repeating event applies to the whole series. Click the task checkbox to complete it; deletion requires confirmation. Local Calendar and tasks are enabled by default and do not connect to a network, run a service, or request an account. Disable them in Settings → Clock. Local edits are stored in `$XDG_STATE_HOME/sangui/agenda.tsv` (or `~/.local/state/sangui/agenda.tsv`); disabling the feature preserves them. Invalid or inaccessible data is reported without overwriting it. Optional [Google Calendar and Tasks sync (read-only by default)](docs/google-calendar.md) has its own setup and consent controls.
