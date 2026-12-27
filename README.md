<div align="center">
  <img src="assets/sangui.svg" alt="Sangui logo" width="80" />
  <h1>Sangui</h1>
  <p>Lightweight Hyprland shell built with Blood.</p>
  <p><a href="#installation">Install</a> · <a href="#quick-start">Quick start</a> · <a href="docs/guide.md">Documentation</a></p>
</div>

![Sangui panel and Start menu on the Pulse wallpaper](docs/desktop.png)

<sub>Native renderer preview with the bundled Pulse wallpaper and sample panel state; not a live compositor capture.</sub>

Sangui is a customizable Wayland shell built around Blood, shared-memory buffers and Cairo. No wgpu, Vulkan, Qt, GTK or webview runtime. Hyprland is the primary target; Niri support is partial. Live compositor integration is still experimental.

## Features

- **Panel** — workspaces, task dock with pins and grouped windows, layout/language indicators, and configurable StatusNotifier tray
- **Start & Quick Run** — application grid, folders, keyboard-first search with Cyrillic/Latin transliteration, explicit command launching
- **Settings** — visual panel constructor, rearrangeable modules, themes, icon themes, transparency and local declarative plugins
- **Wallpaper** — bundled Pulse presets, optional wallpaper management, automatic color palette and Hyprland theme export
- **Screenshots** — frozen region or screen capture, annotation editor, explicit export to file or clipboard
- **Clipboard history** — opt-in, local RAM only, searchable text and PNG items; explicit restore
- **Lock screen** — separate, opt-in experimental `ext-session-lock-v1` client with PAM (see [requirements](#optional-lock-screen))

## Installation

### Arch Linux / CachyOS

Install [Blood](https://github.com/anomalyco/blood#readme), then build from source:

```sh
sudo pacman -S --needed base-devel clang lld git wayland cairo libxkbcommon glib2 json-c gdk-pixbuf2 librsvg ttf-dejavu hicolor-icon-theme
blood toolchain install 0.0.25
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

Optional capture tools: `sudo pacman -S --needed grim slurp wl-clipboard`. Install an icon theme (e.g. Breeze) if you want themed icons rather than fallback monograms.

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
| `sangui screenshot edit region` | Capture and annotate a region |
| `sangui theme export` | Generate Hyprland theme files |
| `sangui reload` / `sangui stop` | Reload config / stop the daemon |

Settings persist in `$XDG_CONFIG_HOME/sangui/config.ini` (usually `~/.config/sangui/config.ini`). User themes, wallpapers and plugins live in sibling directories. See the [configuration guide](docs/guide.md#configuration) for examples. Wallpaper management is off by default. Clipboard history is also off by default; enable it explicitly in Settings → Appearance → Clipboard history. See [clipboard privacy and setup](clipboard/README.md).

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

- [User & developer guide](docs/guide.md) — configuration, integration, troubleshooting, screenshot commands, tests and architecture
- [Design](DESIGN.md) — visual language and native rendering
- [Benchmarks](BENCHMARKS.md) — reproducible headless measurements (not live idle RAM)

Run `blood check`, `blood test`, `blood lint` and `python3 tests/preview.py ./sangui` from the built checkout. See the guide for remaining live integration checks.

## License

Original Sangui code and assets: [WTFPL v2](LICENSE). Third-party and generated protocol files remain under their respective licenses; see [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).
