# Development and verification

## Tests and preview

```sh
./sangui --preview preview.png
./sangui --preview-menu menu.png
./sangui --preview-menu-search 'еуд' menu-search.png
./sangui --preview-runner '>echo hello' runner.png
./sangui --preview-settings settings.png
./sangui --preview-settings-window settings-window.png
./sangui --preview-panel 1920 2 panel-2x.png
./sangui --preview-surface start 2 start-2x.png
./sangui --preview-surface tray-overflow 1 tray.png
./sangui --preview-tray-panel 2 tray-panel-2x.png
python3 tests/tray_visual.py ./sangui
python3 tests/preview.py ./sangui
# Lower-level native ABI and interaction fixtures: see respective component guides.
python3 tests/mock_wayland.py ./sangui
```

The bar preview uses explicitly deterministic preview workspace/window/layout data, not real live state. Menu preview uses actual XDG apps; tests isolate them under temporary XDG directories. Native tests exercise event/snapshot parsing, config persistence, control command whitelist, SNI registration/visibility/removal, ARGB decoding and D-BusMenu layout parsing. They are **not** a substitute for running Hyprland/Niri or a real Discord/Telegram tray. Protocol fixtures use synthetic local sockets; live compositor/hardware integration still needs target-session validation. On a real Hyprland session, verify: solo Super vs Super-key combinations, menu keyboard focus, active and inactive tasks/workspaces, external tray watcher coexistence, menu activation, themes/settings persistence, and memory over time.

### README image

From a built checkout, run `python3 docs/render-preview.py ./sangui` (requires Pillow). The script composites native offscreen panel, Start Home and Settings PNGs over the bundled Pulse wallpaper. It uses a fresh temporary config, only the system app catalog under `/usr/share`, and sample panel state. It never connects to a compositor or captures the desktop. Fonts, icons and installed applications vary by machine.

## Performance and limitations

Two owned CPU pixel buffers per layer surface, released/reused only after compositor release; no GPU renderer. Surface transitions use compositor frame callbacks only for the ~140 ms transition window; pointer motion within a single hit region does not request another frame. Dynamic system libraries handle fonts, SVG/PNG icon loading, D-Bus and application launch. No Qt/GTK/browser runtime. Icons have a bounded 96-image cache; only active menu resources are retained. The event loop sleeps on the Wayland/control/compositor sockets and clock timeout; GDBus callbacks are serviced on the same host loop. Hyprland refreshes relevant snapshots on socket2 events, rather than polling every frame.

Live integration remains experimental. Check focus/grab, capture, input, output hotplug and third-party D-Bus behavior in the target compositor. Fractional scale, full IME/Compose, accessibility and all D-BusMenu edge cases remain incomplete. The optional [output views](output-view.md), [notification daemon](notifications-integration.md), [control widgets](control-center.md) and [video wallpapers](video-wallpaper.md) have separate integration guides. The layout icon reads the active workspace’s `tiledLayout` (or legacy `layout`) property. It shows a neutral dash if the compositor does not expose a recognized layout, not the global default. Niri retains workspace/title/layout, not full taskbar parity.

## Native policy fixtures

For the pure Settings option/label/step ABI fixture, link the verbatim Blood
policy library (also includes Start geometry, taskbar grouping, clipboard metadata and the shared runtime config policy used by native fixtures):

```sh
sh tests/build_blood_test_abi.sh /tmp/libsangui-blood-abi.a
cc tests/settings_policy_test.c native/{settings_controls,config}.c /tmp/libsangui-blood-abi.a $(pkg-config --cflags --libs glib-2.0) -lm -pthread -ldl -o /tmp/settings-policy-test
/tmp/settings-policy-test
cc tests/config_blood_native_test.c native/config.c /tmp/libsangui-blood-abi.a $(pkg-config --cflags --libs glib-2.0) -lm -pthread -ldl -o /tmp/config-policy-test
/tmp/config-policy-test
cc tests/config_lists_test.c native/config.c /tmp/libsangui-blood-abi.a $(pkg-config --cflags --libs glib-2.0) -lm -pthread -ldl -o /tmp/config-lists-test
/tmp/config-lists-test
```

The stable control code-to-label/step mapping lives in
`src/settings/settings_policy.blood`; dynamic output and filesystem reads/writes remain
native. The single local `config-policy` package shared by the shell and Pulse
Lock owns exact identifier allowlists, image header bounds, palette math,
animation preference metadata and widget payload/mutation policy. The GKeyFile,
Unicode normalization, bounded file reads and persistent write/rollback remain
native. The root workspace includes the two independent applications and this
shared package; plain `blood test` covers all three. Both applications still
build with their existing per-directory commands. No file-picker default or
configuration schema changes accompany these migrations. Alias admission and
case-fold identity deduplication, pin/tray and Places list mutations, Start
order validation, legacy Places parsing and lock/theme/runner preference
resolution also run in the shared Blood policy. The bounded tray/Places readers
stop as soon as accepted capacity is reached; GLib still supplies exact string
identities, Unicode normalization and GKeyFile persistence.

See [native visual regression](design-review.md), [benchmarks](benchmarks.md) and [architecture](architecture.md) for reproducibility and remaining platform boundaries.

Native fixtures that include `native/host.c` also need the rendering exports: `sh tests/build_blood_test_abi.sh /tmp/libsangui-host-abi.a --host`. Standalone chooser fixtures can use `--chooser`; policy and service fixtures can use the default archive.
