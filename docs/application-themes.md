# Application palettes

Sangui can generate application-side colors from the current target theme (including the wallpaper-derived palette). It never changes GTK, Qt, Kitty, WezTerm, Ghostty or Hyprtoolkit configuration, starts those apps or reloads them.

## Generate

```sh
sangui theme export-apps                 # all six formats
sangui theme export-apps gtk             # gtk | qt | kitty | wezterm | ghostty | hyprtoolkit | all
sangui theme export-apps hyprtoolkit-style # optional, explicit manual style
```

Files live in `$XDG_CONFIG_HOME/sangui/generated/` (normally `~/.config/sangui/generated/`):

| Application | File |
|---|---|
| GTK 3 / GTK 4 | `gtk-colors.css` |
| Qt 6 via qt6ct | `qt-colors.conf` |
| Kitty | `kitty-colors.conf` |
| WezTerm | `wezterm-colors.toml` |
| Ghostty | `ghostty-colors.conf` |
| Hyprtoolkit (colors only) | `hyprtoolkit.conf` |
| Hyprtoolkit (optional full style) | `hyprtoolkit-style.conf` |

If the config home does not exist, create it yourself first. Output is written atomically, is unchanged when the palette is unchanged, and refuses symlinked directories, linked files, or a filename containing manually created content. Do not edit the generated files directly; keep overrides in the application's own configuration.

## Auto-generate on theme changes

All application exports are off by default. To enable specific files, edit the existing `[theme_export]` group in Sangui's `config.ini`:

```ini
[theme_export]
gtk=true
qt=false
kitty=true
wezterm=false
ghostty=false
hyprtoolkit=false
```

Then run `sangui reload`. Enabled outputs are refreshed once on a target palette revision, not at every color-animation frame. Disabling an export leaves previously generated files untouched. Manual export works regardless of these toggles. Existing Hyprland export settings in the same group remain independent.

## Include manually

Adjust paths below if using a nonstandard config home. These examples only describe changes **you** can make; Sangui does not write them.

- **GTK:** add `@import url("../sangui/generated/gtk-colors.css");` near the top of `~/.config/gtk-3.0/gtk.css` and/or `gtk-4.0/gtk.css`. The output defines semantic named colors, not global widget styling; the extent of theme adoption depends on the selected GTK theme and libadwaita version.
- **Qt:** expose `qt-colors.conf` in your qt6ct colors directory by manually linking it (e.g. `~/.config/qt6ct/colors/sangui.conf`), then select the custom palette in qt6ct. Qt6ct must already be configured as your Qt platform theme. The format is the upstream `ColorScheme` list, including the Accent role for Qt 6.6+.
- **Kitty:** add `include ../sangui/generated/kitty-colors.conf` to `~/.config/kitty/kitty.conf`. See [Kitty color schemes and includes](https://sw.kovidgoyal.net/kitty/conf/).
- **WezTerm:** set `color_scheme_dirs` to include `~/.config/sangui/generated` and choose the generated scheme named `Sangui`. See [WezTerm color schemes](https://wezterm.org/config/appearance.html) and [loading a scheme](https://wezterm.org/config/lua/wezterm.color/load_scheme.html).

- **Ghostty:** set `theme = /absolute/path/to/sangui/generated/ghostty-colors.conf` in your Ghostty config. See [Ghostty color themes](https://ghostty.org/docs/features/theme).

- **Hyprtoolkit:** manually add `source = ~/.config/sangui/generated/hyprtoolkit.conf` to `~/.config/hypr/hyprtoolkit.conf` (adjust for a nonstandard config home). The current toolkit supports this include; older versions may require manually copying the palette values. The output contains only palette colors, not font settings, authentication settings, launch commands, or agent configuration. The toolkit is used by applications such as hyprpolkitagent; Sangui does not modify or start that agent. Shared toolkit foreground stays readable on all three exported surfaces, adjusting an incompatible mixed-polarity base only when necessary. See [Hyprtoolkit configuration](https://wiki.hypr.land/hypr-ecosystem/user/hyprtoolkit/) and [upstream source support](https://github.com/hyprwm/hyprtoolkit/blob/main/src/palette/ConfigManager.cpp).

Qt6ct's parser: [upstream implementation](https://github.com/trialuser02/qt6ct/blob/55dba8704c0a748b0ce9f2d3cc2cf200ca3db464/src/qt6ct-common/qt6ct.cpp#L146-L184). Terminal palettes preserve semantic surface/foreground/selection colors and derive readable ANSI colors from the target.

### Optional Hyprtoolkit style

For an already installed application using current Hyprtoolkit, such as the trusted system `hyprpolkitagent`, explicitly generate `hyprtoolkit-style` and manually include `~/.config/sangui/generated/hyprtoolkit-style.conf` **instead of** the colors-only file. This affects all compatible Hyprtoolkit applications sharing that configuration, not just the authentication dialog. The optional target is deliberately excluded from `all` and automatic export; regenerate it after changing the Sangui palette or typography. Existing colors-only exports remain unchanged.

The style includes the same accessible colors, the configured font family when representable as a conservative plain ASCII Hyprlang value (otherwise `Sans Serif`), toolkit font sizes scaled to the shell's 90–115% text scale, and restrained 8/4 logical-pixel rounding. The selected family should also be installed for external applications; Sangui's bundled fonts alone do not install fonts system-wide. See the [toolkit configuration schema](https://wiki.hypr.land/hypr-ecosystem/user/hyprtoolkit/) and [official agent configuration](https://github.com/hyprwm/hyprpolkitagent#configuration). Layout and authentication behavior remain those of the trusted agent. No Sangui authentication frontend, credential input, registration, service launch, reload or configuration modification is provided by this export.
