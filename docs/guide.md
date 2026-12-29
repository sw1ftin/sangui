# User and developer guide

[Back to Sangui](../README.md)

A native, customizable Wayland desktop shell with a Blood event loop and layout model. Native platform bindings and remaining UI paths use C and are being migrated toward Blood. Hyprland first; a partial Niri adapter is retained. The renderer uses Wayland shared memory and Cairo, not wgpu, Vulkan, Qt, GTK or a webview. Sangui has its own source and visual assets.

## Current development build

- **Panel:** optionally on all displays, with a bottom layer-shell bar with compact icon-only app dock, left/center/right zones, configurable modules, native workspace tabs, grouped Hyprland windows and persistent pinned launchers (click to focus/cycle or launch, drag to reorder, right-click for window actions), actual themed app icons, active-workspace layout indicator, language (full name / two letters / keyboard-layout flag), clock. Empty task lists and unavailable IPC are not replaced with dummy data. No Quit button.
- **Start:** configurable Home, folders and Places shortcuts, with a scrollable all-apps grid, live UTF-8 search with Cyrillic/Latin transliteration, Russian physical-key fallback, bounded typo correction (for example `telgram` or `telegarm` finds Telegram), and local search aliases; Ctrl+Backspace deletes a word, Ctrl+A selects the query, XDG application icon lookup, panel pin badges and right-click application actions, folders from config, click or Enter to launch. Right-click does not launch. Arrows navigate; Escape backs out of folders/closes.
- **Runner:** compact input-only launcher, centered on the output by default. Results reveal in a short interruptible expansion after typing; change placement under Settings → Launcher. Type `>` for explicit local command mode (shell-style quoting, no shell expansion/pipelines). Only explicit Enter/click runs the command; typing and previews never execute.
- **Constructor:** resizable xdg-toplevel Settings window (app ID `sangui.settings`, independent of the panel and launcher), opened from Start, CLI or optional keybind, live schematic with zone swapping, toggleable modules, persistent drag-to-zone and reorder, editable padding and gap, six task-oriented sections and searchable settings. Select an installed theme to apply, cycle local menu-background images, choose language representation. `sangui reload` rereads manually edited configuration. See [Settings groups](settings-groups.md), [widget instances](widget-instances.md), [semantic icons](semantic-icons.md), [motion](motion.md) and the [file picker](file-picker.md).
- **Tray:** StatusNotifierItem/AppIndicator host, starts a watcher only if none owns the standard name; uses existing watcher otherwise. Visible and hidden groups, drag reorder and drag between groups (SNI Id based, persisted), item icon theme/pixmap, dynamic registration/removal/status, click Activate, middle SecondaryActivate, right ContextMenu or basic D-BusMenu popup (submenu, enabled/visible, toggle indicators). No XEmbed fallback. The full D-Bus protocol has not been live-tested.
- **Extensions:** optional reviewed Blood plugin builds with explicit per-capability approval, a separate native sandbox companion and guarded panel/action integration. Old command manifests are inert. See the [Plugin SDK](../plugin-sdk/README.md) and [Settings integration](../plugin-sdk/runtime/SETTINGS.md).

## Arch / CachyOS

```sh
sudo pacman -S --needed base-devel clang lld git wayland cairo freetype2 fontconfig libxkbcommon glib2 json-c gdk-pixbuf2 librsvg ttf-dejavu hicolor-icon-theme
# Install Blood 0.0.26 using https://github.com/anomalyco/blood#readme
blood toolchain install 0.0.26
unset BLOOD_CC
blood test
blood check
blood lint
blood build --release -o ./sangui
./sangui
```

Geist Regular/Bold are embedded by default, including English and Cyrillic; no separate Geist installation is needed. Appearance → Style lets you select an installed font with the required glyphs and adjust text size from 90–115%. The System choice and monospaced fields use installed fallback fonts supporting both scripts (for example Noto Sans, Noto Sans Mono or DejaVu Sans). FreeType and Fontconfig provide native text rendering and installed-font discovery. SVG decoding uses the installed GdkPixbuf loader. GLib/GdkPixbuf are not GTK. Icon search handles the configured theme and inheritance, XDG directories, hicolor/Adwaita/Breeze and pixmaps; missing icons fall back to a monogram. Other distributions with different GLib/GdkPixbuf header directories may need a Clang wrapper with `pkg-config --cflags gio-unix-2.0 gdk-pixbuf-2.0 freetype2 fontconfig`.

For user-local installation (including the Settings application's official icon), from the built checkout:

```sh
install -Dm755 sangui "$HOME/.local/bin/sangui"
install -Dm644 assets/sangui.settings.desktop "$HOME/.local/share/applications/sangui.settings.desktop"
install -Dm644 assets/sangui.agent-hub.desktop "$HOME/.local/share/applications/sangui.agent-hub.desktop"
install -Dm644 assets/sangui-settings.svg "$HOME/.local/share/icons/hicolor/scalable/apps/sangui-settings.svg"
install -Dm644 assets/sangui-agent-hub.svg "$HOME/.local/share/icons/hicolor/scalable/apps/sangui-agent-hub.svg"
install -Dm644 assets/pulse.jpg "$HOME/.local/share/sangui/wallpapers/pulse.jpg"
install -Dm644 assets/pulse-angular.jpg "$HOME/.local/share/sangui/wallpapers/pulse-angular.jpg"
```

These files are not installed automatically; remove those user-local files to uninstall. Settings uses the XDG app ID `sangui.settings`, matching the shipped desktop entry.

### Ubuntu 24.04 / Fedora 44 source installation

Headless x86-64 tests on these releases used Blood 0.0.25 and preinstalled native dependencies. Both built and installed the main shell with a custom absolute `XDG_DATA_HOME`, and the six installed desktop, icon and wallpaper files matched the sources. Ubuntu passed the Blood/native tests and Fedora successfully rendered an installed-binary headless preview. The [Linux CI workflow](../.github/workflows/arch-headless.yml) repeats source and installer checks on Arch, Ubuntu 24.04 and Fedora 44.

After installing Blood and reviewing the distro-specific dependency plan, run the source installer as your normal user:

```sh
./install.sh --dry-run
# After installing the listed dependencies:
./install.sh --skip-deps
```

The installer supplies a temporary Clang wrapper for the distro's GLib/GdkPixbuf headers; direct Blood commands may need the equivalent `pkg-config --cflags gio-unix-2.0 gdk-pixbuf-2.0 freetype2 fontconfig` flags. The CI workspace tests install PAM development headers separately for the optional locker; these are not a main-shell installer dependency. No automatic dependency installation or live compositor/lockscreen/PAM integration was tested. Debian and other Ubuntu/Fedora releases remain unverified.

Stop any old panel first. Sangui uses a private, per-display control socket under XDG_RUNTIME_DIR (single daemon per Wayland display).

```sh
sangui toggle     # Start
sangui runner     # app/command runner
sangui settings   # panel designer, also available in Start
sangui tray       # compact hidden SNI icons
sangui clipboard  # open history popup (opt-in history)
sangui agent-hub  # optional local ACP drawer
sangui capture region # configured screenshot behavior
sangui reload     # read local config again
sangui layout-refresh # query the current Hyprland workspace layout now
sangui stop       # stop shell; no Quit widget
```

For current Hyprland Lua config, the official [solo modifier release binding](https://wiki.hypr.land/configuring/core/binds/#binding-modkeys-only) is:

```lua
hl.on("hyprland.start", function()
    hl.exec_cmd("sangui")
end)
hl.bind("Super_L", hl.dsp.exec_cmd("sangui toggle"), { release = true })
hl.bind("SUPER + Space", hl.dsp.exec_cmd("sangui runner"))
hl.bind("SUPER + SHIFT + Space", hl.dsp.exec_cmd("sangui settings"))
```

For older hyprland.conf:

```conf
exec-once = sangui
bindr = SUPER, SUPER_L, exec, sangui toggle
bind = SUPER, SPACE, exec, sangui runner
bind = SUPER SHIFT, SPACE, exec, sangui settings
```

Use the absolute binary path if it isn't installed in PATH. The release bind is documented to avoid triggering on another Super combination; verify this with your compositor/version and existing binds. Sangui attempts current Lua focus dispatch then legacy focus dispatch, using only validated numeric workspace IDs and hexadecimal window addresses. No config edits are performed automatically. Hyprland currently offers no documented per-focus-dispatch no-warp flag. To disable pointer warps globally yourself, consult the official `cursor.no_warps` option (legacy `cursor:no_warps`); Sangui never changes it.

The tiling/scrolling indicator reads the active workspace's actual layout. Workspace and config events refresh it immediately; Hyprland's socket2 does not currently announce an in-place layout rule change. Without a bridge, Sangui checks infrequently (every three seconds) for compatibility. To remove that delay and stop the periodic check, optionally add this [documented Lua event](https://wiki.hypr.land/configuring/core/advanced-configuration/events/) to your Hyprland configuration:

```lua
hl.on("config.props_refreshed", function()
    hl.dispatch(hl.dsp.event("sangui-layout"))
end)
```

For older/custom layout switch scripts, invoke `sangui layout-refresh` after the change has taken effect. Sangui does not write these bindings or change compositor settings.

To capture menus and the panel as they appear at the moment of a screenshot, bind Win+Shift+S to `sangui screenshot edit region` and Print to `sangui screenshot edit screen`. When the shell is running, these commands first ask it to freeze the currently mapped desktop, before the editor receives focus. The editor receives a private anonymous PNG file descriptor. Nothing is saved or copied until you choose an export; external capture commands may run only after popup focus has already changed.

## Configuration

See the [configuration guide](configuration.md) for preferences, panel instances, theme files and plugins.

### Themes and menu backgrounds

See [theme and menu background settings](configuration.md#themes-and-menu-backgrounds).

### Plugins

See the [configuration and plugin guide](configuration.md#plugins).

## Tests and preview

See [development and verification](development.md), including native ABI fixtures and deterministic render tests.

### README image

See [the native hero generation procedure](development.md#readme-image).

## Performance and limitations

See [benchmarks](benchmarks.md), [development limits](development.md#performance-and-limitations) and [native design review](design-review.md).

## Architecture

See [architecture and language boundaries](architecture.md).

## Screenshot tool

Optional dependencies: `sudo pacman -S --needed grim slurp wl-clipboard`. Use Print or the CLI. Screenshots are not a panel module; the obsolete screenshot module entry in older configuration files is ignored and removed on the next configuration save. Escape cancels region selection or editing without saving. No automatic clipboard copy unless explicitly enabled for a direct capture.

```sh
sangui screenshot edit region
sangui screenshot edit screen
sangui edit image.png
sangui screenshot region       # direct save without editor
sangui screenshot screen
sangui screenshot region --copy
./sangui --preview-screenshot screenshot.png
python3 tests/screenshot.py ./sangui
```

Files are written to XDG Pictures/Screenshots (fallback ~/Pictures/Screenshots), with unique timestamp/random suffix and PNG format. Failed captures remove the reserved file. In a Wayland session both region commands take one full grim snapshot **before** mapping the selection overlay, then crop the region from the frozen original-resolution pixels. Open Start, Quick Run, tray and panel pixels are present if they were visible at capture time. The editor overlay may subsequently take focus and dismiss those live menus, but their captured pixels are retained. The headless legacy grim/slurp adapter uses validated geometry arguments without shell interpolation. The preview does not take a screenshot.

Optional Hyprland Lua binds:

```lua
hl.bind("Print", hl.dsp.exec_cmd("sangui screenshot edit region"))
hl.bind("SHIFT + Print", hl.dsp.exec_cmd("sangui screenshot edit screen"))
```

Legacy:

```conf
bind = , Print, exec, sangui screenshot edit region
bind = SHIFT, Print, exec, sangui screenshot edit screen
```

Window-specific screenshots are deferred until output scale/transform and compositor window geometry can be tested reliably. Fake CLI fixtures verify argument boundaries, cancellation, unique paths, copy opt-in and cleanup without capturing a real display. Actual grim/slurp integration requires a supported Wayland screencopy session and remains unverified here.


### Tray management

The chevron opens the visible and hidden icon groups. Drag icons within a group or to the other group; dragging a visible bar icon onto its chevron hides it. Click to activate and right-click for the application's own actions. Items with stable SNI Id values retain their visibility and order after restart; unknown transient IDs stay visible until identified. Management is also accessible from Settings → Panel & Displays → Tray.

### Cursor positioning on Hyprland

Sangui uses the standard focus dispatcher. Hyprland's [current dispatchers](https://wiki.hypr.land/configuring/core/dispatchers/) do not document a per-focus no-warp option. If you want to disable compositor cursor warps globally, you can optionally set [cursor.no_warps](https://wiki.hypr.land/configuring/core/config-options/) in Hyprland Lua:

```lua
hl.config({ cursor = { no_warps = true } })
```

Legacy hyprland.conf: `cursor { no_warps = true }`. This affects other focus actions/keybindings too; Sangui does not write or temporarily toggle your compositor configuration.

### Annotation editor (experimental)

The editor opens in an independent native layer-shell overlay after an explicit screen capture, optionally with a frozen-frame region selection, or from a local PNG. The Blood state machine owns tool selection, grouped freehand strokes, undo/redo, and export. Use the toolbar to select pen, rectangle, arrow, opaque black redaction or text; click a palette color or cycle line width. Annotations appear while dragging; release to commit one undoable stroke or shape. For text, click the image, type while seeing the exact text on the image, and press Enter to commit. Choose Pan (drag the image with the grabbing cursor) to move a viewport larger than the canvas; scroll to zoom, or use Fit and Actual Size. Zoom in first if the entire image fits. Save creates an original-resolution PNG in the configured screenshot directory (default Pictures/Screenshots). Save As uses the chosen portal or native file dialog and refuses to overwrite an existing file; Copy writes only a temporary image for wl-copy and removes it afterwards. Escape cancels an active draft without touching undo/redo history; Escape with no draft or Cancel closes the editor. Source capture uses a private temporary file. The running shell unlinks its frozen PNG before passing an anonymous file descriptor to the editor; stand-alone capture removes it immediately after loading. Opaque redaction is flattened into exported pixels; blur is not provided. Preview and exports share the same Cairo primitives. The editor does not save or copy without an explicit export.

Input frozen PNGs and overlay buffers have a bounded 256 MiB pixel-data limit. Each output uses its own logical-size selection overlay and scale; global selection maps directly to frozen source pixels, including signed coordinates across monitors. The editor supports pan/zoom without resampling the exported image. Actual pointer, focus, multi-monitor scale, clipboard and capture on a physical compositor require smoke testing. Synthetic fixture validation uses Python Pillow.

```sh
python3 tests/editor.py ./sangui
python3 tests/mock_editor_draft.py ./sangui  # private synthetic Wayland input + export
./sangui --preview-editor image.png preview.png
./sangui --editor-fixture image.png annotated.png
```

The two fixture commands operate on an existing input PNG and add deterministic sample marks; neither captures a display.

Start, Quick Run and tray/context popups use Hyprland's [focus-grab protocol](https://github.com/hyprwm/hyprland-protocols/blob/main/protocols/hyprland-focus-grab-v1.xml) if advertised. The compositor clears the grab on outside input and Sangui dismisses the popup. Pointer leave alone never dismisses it. Without the extension, layer-shell v4 on-demand keyboard focus closes a popup when focus is lost; older compositors may require Escape or the toggle hotkey. No full-screen pointer-intercepting overlay is installed. Actual Hyprland focus-grab and xdg settings behavior still need live verification.

### Surface transparency

The default **Soft** material uses a 96% opaque background and modest 10px popup corners. **Opaque** is fully solid within the surface shape. Foreground controls, text and icons retain their own opacity. Settings → Transparency changes the preset or individual surface opacity (65–100%). Selecting a preset resets individual overrides to its defaults. Old experimental Glass preset configurations migrate to Soft while retaining explicit opacity overrides. Screenshot and editor exports remain opaque. These are native premultiplied ARGB shared-memory surfaces.

If you explicitly want backdrop blur, enable it in your compositor (optional, Sangui never changes compositor configuration). Current [Hyprland Lua layer rules](https://wiki.hypr.land/configuring/core/rules/layer-rules/) can match Sangui's layer namespace:

```lua
hl.layer_rule({ match = { namespace = "^sangui$" }, blur = true, ignore_alpha = 0.1 })
```

For legacy hyprland.conf: `layerrule = blur, ^sangui$` and `layerrule = ignorealpha 0.1, ^sangui$`. Window blur for the independent Settings toplevel follows Hyprland's normal window blur settings; its app ID is `sangui.settings`. No screenshots of the desktop are taken for transparency.

### Desktop wallpaper and automatic palette

Settings → Appearance → Wallpaper includes **Pulse** (default selected preset) and **Pulse Angular**; place local JPEG/PNG/WebP files in `~/.config/sangui/wallpapers/` and reload to include them. Sangui searches for the built-in JPEGs under the executable's `assets/` directory, then XDG data directories under `sangui/wallpapers/`. When installing the binary separately, install `assets/pulse.jpg` and `assets/pulse-angular.jpg` to `~/.local/share/sangui/wallpapers/`.

Preview the selected image, then enable **Manage desktop wallpaper** to start Sangui's noninteractive Wayland background layer. Management is off by default, so an existing wallpaper service is not changed. See [Displays](output-view.md) and [video wallpapers](video-wallpaper.md) for output selection and fallback behavior. Disable the toggle to remove Sangui’s background surfaces.

Enable **Automatic wallpaper palette** to derive a neutral dark/light ramp and accent from downsampled wallpaper colors. Blood computes the dominant color and checks WCAG contrast for accent, normal and muted text. Samples are cached by file identity and modification time and refreshed only on selection/config reload. Grayscale uses a coral fallback; corrupt/missing images preserve the chosen fixed theme. Disable the toggle to restore that fixed theme.

For optional Hyprland theme export, use **Export Hyprland theme now**, or `sangui theme export`. Enable auto-export to regenerate on theme/palette changes. The two generated files are written atomically to `$XDG_CONFIG_HOME/sangui/generated/` (or `~/.config/sangui/generated/`). No instructions are injected into your compositor configuration and Sangui never invokes a reload.

Legacy hyprland.conf, manually include:

```conf
source = ~/.config/sangui/generated/hyprland-theme.conf
```

Current Lua config, manually include the absolute path using Hyprland's [require syntax](https://wiki.hypr.land/configuring/core/), for example:

```lua
require((os.getenv("XDG_CONFIG_HOME") or os.getenv("HOME") .. "/.config") .. "/sangui/generated/hyprland-theme.lua")
```

The active border uses a muted, contrast-checked focus role with a subtle tint from the actual palette, rather than the vivid logo accent. Custom manual themes may set `[colors] focus=#RRGGBB`; an explicit `[theme_export] active_border=#RRGGBB` overrides only the generated border. Invalid values fall back safely. Active/inactive borders and shadow colors use [documented Hyprland keys](https://wiki.hypr.land/configuring/core/config-options/) and fixed validated hexadecimal palette values; no unverified urgent-border option is emitted. Hyprland itself may notice changes to a file you have included. No automatic reload is performed by Sangui. Test actual compositor behavior on your version.

```sh
./sangui --preview-wallpaper wallpaper.png
./sangui --preview-wallpaper-settings wallpaper-settings.png
python3 tests/wallpaper.py ./sangui
```

Quick Run opens with a 60px input and expands its results within a fixed, transparent layer-shell envelope. Center, top and bottom positions preserve the field origin across results animation and context menus. Only painted material and the foreground menu are included in its input region. The socketpair mock verifies the actual layer requests and cursor roles, not a live compositor.

### Window hover previews

Hover a task for 350 ms by default. Change the preview delay in Settings → Panel & Displays → Behavior or set `[taskbar] preview_delay=350` (100–1000 ms). Sangui requests a single window frame only if Hyprland advertises both [toplevel-export v2](https://github.com/hyprwm/hyprland-protocols/blob/main/protocols/hyprland-toplevel-export-v1.xml) and [full 64-bit toplevel mapping](https://github.com/hyprwm/hyprland-protocols/blob/main/protocols/hyprland-toplevel-mapping-v1.xml) with wlr-foreign-toplevel handles. The complete window address must match, not its truncated low bits. Capture uses a private, bounded shm buffer on a separate connection, with a 500 ms deadline. It does not record, save, send or continuously refresh screenshots. The scaled thumbnail is discarded on hover leave/click or target change. Unsupported protocol/format, timeout, or idle pinned launcher uses the clearly labeled title/icon tooltip instead. The preview popup has no keyboard focus or input region. Actual compositor capture and tooltip placement have not been live-tested in the development sandbox.


The tray shows 18px icons in compact 26px panel slots. The chevron opens only hidden items in a fitted grid just above the button, without a reserved label footer. Both visible and hidden items have separate delayed tooltips sized to their measured label. Drag a visible icon to the chevron to hide it; drag a hidden icon onto the tray area of the panel to show it. In the hidden grid, arrow keys select, Enter activates and Space moves the selected item to the panel. Ordering and visibility persist by SNI identity. Cross-surface drag uses the Wayland implicit pointer grab and still needs live compositor verification.


Search and shortcut text fields use Unicode byte-safe Blood editing state, with a pointer-positioned caret, Shift-selection, Ctrl+A, Ctrl+Backspace, Home/End, Delete and Left/Right. Arrows navigate application results after moving focus away from the search field. The screenshot editor's text tool has the same input behavior. Right-click an application, choose Edit shortcut, and edit Aliases (comma-separated, up to eight, with individual remove buttons). The aliases affect both Start and Quick Run and never rewrite the system desktop file. The blinking text caret is visible only while an editable field is focused, and becomes steady under reduced motion. Pointer cursors use cursor-shape-v1 when available, or a lazily loaded Wayland cursor theme; interactive controls, text entry, drag, and resize use separate roles. The renderer reuses measured input advances; frame damage is limited to changed pixels where two distinct shared buffers are available.

## License

Sangui's original code and assets are licensed under [WTFPL v2](../LICENSE) (SPDX: WTFPL). Third-party and generated protocol files remain under their respective licenses; see [THIRD_PARTY_NOTICES.md](../THIRD_PARTY_NOTICES.md).


### Tray startup and troubleshooting

Start the Sangui daemon before Discord or other Electron applications in the compositor's startup configuration. Electron may fall back to a legacy XEmbed icon if no StatusNotifierHost is present at startup. Sangui supports the KDE and freedesktop SNI interfaces and does not implement a legacy XEmbed bridge; if Discord started first, fully exit and reopen it once Sangui is running. Sangui joins an existing watcher rather than replacing it, retries bounded transient item-property failures, checks the real item sender, and puts Passive items in the hidden grid unless explicitly shown.

Inspect registration on a running Hyprland session:

```sh
busctl --user get-property org.kde.StatusNotifierWatcher /StatusNotifierWatcher org.kde.StatusNotifierWatcher RegisteredStatusNotifierItems
busctl --user list | grep -Ei 'discord|StatusNotifier|indicator'
busctl --user monitor org.kde.StatusNotifierWatcher
```

For a listed entry, substitute its service and object path:

```sh
gdbus call --session --dest SERVICE --object-path OBJECT --method org.freedesktop.DBus.Properties.GetAll org.kde.StatusNotifierItem
gdbus call --session --dest SERVICE --object-path OBJECT --method org.freedesktop.DBus.Properties.GetAll org.freedesktop.StatusNotifierItem
```

An active Telegram SNI object does not prove that the watcher accepted its registration. To diagnose a missing entry, start the monitor **before** changing the startup order. Use a disposable desktop session; do not stop another desktop's watcher on your normal session.

```sh
k=org.kde.StatusNotifierWatcher
f=org.freedesktop.StatusNotifierWatcher
busctl --user monitor "$k" "$f"
```

With Telegram's tray option enabled, try three cases separately: (1) start Sangui, then Telegram; (2) fully quit both, start Telegram, then Sangui; (3) after a successful registration, restart only Sangui and leave Telegram running. After each case, in a second terminal check who owns each watcher name and which items it lists, without activating a missing service:

```sh
for w in org.kde.StatusNotifierWatcher org.freedesktop.StatusNotifierWatcher; do
    busctl --user call org.freedesktop.DBus /org/freedesktop/DBus org.freedesktop.DBus GetNameOwner s "$w"
    busctl --user --auto-start=no call "$w" /StatusNotifierWatcher org.freedesktop.DBus.Properties Get ss "$w" RegisteredStatusNotifierItems
done
```

Record whether the watcher owner actually changed: if another watcher kept its name, restarting Sangui tested a **host** restart. Match Telegram's `RegisterStatusNotifierItem` call (sender, destination and string argument) to its return or error using the call's `Cookie` and the reply's `ReplyCookie`. A path argument belongs to the calling connection; a bare service name uses `/StatusNotifierItem`. If no call was observed, check the session bus, watcher owner and capture interval before blaming Telegram. A D-Bus error, a call without an observed reply, and success followed by a missing list entry are different results. Check for an item disconnect or watcher change before interpreting that last case. Only investigate visibility or rendering once the item is listed. Share the relevant headers and result, not a raw desktop bus trace.

See the [SNI specification](https://specifications.freedesktop.org/status-notifier-item/latest-single/) and [Electron Tray documentation](https://www.electronjs.org/docs/latest/api/tray). Live user-session D-Bus/compositor integration remains unverified.


## Optional secure lock screen

The separate [locker](../lockscreen/README.md) is not built or enabled by the default shell install. It requires the system PAM development package, a compositor supporting `ext-session-lock-v1`, an administrator-reviewed local PAM service, and a tested recovery path.

```sh
# Arch/CachyOS: package-managed PAM service, normal user, prompts before install
./lockscreen/install-pam-arch.sh
(cd lockscreen && blood build --release -o ../sangui-lock)
install -Dm755 sangui-lock "$HOME/.local/bin/sangui-lock"
sangui-lock --test-auth
sangui lock --check
```

Only after a successful explicit auth probe, reviewing the separate [security and verification guidance](../lockscreen/README.md#secure-lock-experimental) and testing in a disposable session, invoke `sangui lock`. Settings → Security & Plugins → Lock screen manages the shared `[lockscreen]` configuration and lets you enable a Start action after the prerequisite check. No default lock binding, no runtime PAM writes, no automatic lock or fallback overlay. The optional Arch package refuses an existing service; other distributions require administrator-reviewed policy. Actual PAM password authentication and a real compositor lock have not been verified.

### Displays

Choose a primary connector or Automatic and optionally show the panel on all displays. See [per-output panels](output-view.md) for configuration, fallback and native protocol tests.
