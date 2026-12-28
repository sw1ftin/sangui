# Clipboard history

Run `sangui clipboard` to open the native popup; the panel designer also has an optional Clipboard widget.
History is **off by default**, even if you add its widget or open the popup. Click the settings gear or go to **Settings → Tools & Services → Services → Clipboard history** to enable it. The setting is saved as a boolean in the shell's local config. No clipboard payload is written to disk.

Use Up/Down to select, Enter or a deliberate row click to restore the selected item to the clipboard, and Escape to close. Search is local, with UTF-8 literal matching and ASCII case-insensitive matching. Hover or select a row to reveal its 16px controls. The outline pin becomes a solid filled accent pin when active. Pin moves the item to the pinned section at the top; it survives expiry and eviction while history remains enabled. Unpin returns it to recent items and starts a fresh ordinary lifetime. PNG thumbnails load automatically for the visible rows and one adjacent row on each side. A single asynchronous worker decodes only already-captured RAM data; at most seven 80×80 thumbnails and one bounded compressed copy are retained. The worker limits temporary decode dimensions to 2048×2048 and frees the full-size image before delivering the small result; and filtered/removed/closed entries are cancelled and wiped. No idle polling or decoding occurs when the cache is complete. The trash button requires a second deliberate click to clear all items, including pins and any clipboard ownership created by restore. Sangui never pastes automatically.

Optional manual compositor shortcuts (check existing bindings first):

```lua
hl.bind("SUPER + V", hl.dsp.exec_cmd("sangui clipboard"))
```

```conf
bind = SUPER, V, exec, sangui clipboard
```

## Privacy and support

- The main shell uses the existing display registry, seat and event loop. There is no second data-control client or independent clipboard daemon. It binds the `ext_data_control_manager_v1` device only when the setting is enabled and the compositor actually exposes the protocol. No global or seat means unavailable. Modern Hyprland supports this protocol; older compositors offering only zwlr-data-control do not work with this version.
- History keeps at most 24 entries, 8 MiB total, 2 MiB per item and a 30-minute monotonic expiry for unpinned items; pins share the same strict entry/byte budget. When all available capacity is pinned, new items are rejected rather than removing pins. Temporary transfer buffers are bounded separately. All data, including pins, is cleared when disabled, on device loss or shutdown. Secure wiping is best effort; RAM may be swapped by the operating system.
- Text and PNG only. Invalid UTF-8, oversized items, unsupported MIME types and recognized sensitive/private/password-manager MIME hints are rejected. The protocol does not generally expose source application, password-field state or private-selection flags. **Unmarked secrets may be captured.** Disable history while handling secrets; Sangui does not promise to detect them or automatically pause on external lock screens. No network, clipboard content logs, disk history or automated paste.
- An explicit restored selection is released after 30 minutes from restore, clear or disable. Pins are session-local and never persisted. Sensitive MIME filtering and exact fixture restores have protocol-level tests; no live compositor smoke test has been performed.

## Development

The component's native files are in `clipboard/native`; the canonical Blood layout/model and tests live at `src/clipboard/`; `native/clipboard_bridge.c` owns the root lifecycle adapter. The root package links the component directly (no nested package to avoid duplicate symbols).

```sh
blood check
blood test
blood build --release -o sangui
./sangui --preview-clipboard preview.png
./sangui --preview-clipboard-disabled disabled.png
./sangui --preview-clipboard-size 360 2 preview-2x.png
./sangui --preview-clipboard-size 260 1 preview-narrow.png
python3 tests/clipboard_integration.py ./sangui
python3 tests/clipboard_preview.py ./sangui
sh tests/build_blood_test_abi.sh /tmp/clip-policy.a
sh tests/build_blood_test_abi.sh /tmp/clip-ui.a --clipboard
cc -std=c17 -Wall -Wextra clipboard/tests/history_test.c clipboard/native/history.c /tmp/clip-policy.a -lm -pthread -ldl -o /tmp/clip-history-test
/tmp/clip-history-test
cc -std=c17 -Wall -Wextra $(pkg-config --cflags glib-2.0) clipboard/tests/panel_test.c clipboard/native/history.c clipboard/native/wayland.c clipboard/native/thumbnail.c clipboard/native/ext-data-control-v1-protocol.c $(pkg-config --libs glib-2.0 wayland-client cairo) /tmp/clip-ui.a -lm -pthread -ldl -o /tmp/clip-panel-test
/tmp/clip-panel-test
cc -std=c17 -Wall -Wextra $(pkg-config --cflags glib-2.0) tests/clipboard_bridge_test.c native/clipboard_bridge.c native/config.c clipboard/native/history.c clipboard/native/panel.c clipboard/native/thumbnail.c clipboard/native/wayland.c clipboard/native/ext-data-control-v1-protocol.c $(pkg-config --libs glib-2.0 wayland-client wayland-server cairo) /tmp/clip-ui.a -lm -pthread -ldl -o /tmp/clip-bridge-test
/tmp/clip-bridge-test
```

The native panel fixture calls the exact production Blood `sangui_clip_paint` composition export; payload text and thumbnail decoding remain native and wiped. Previews use hardcoded synthetic fixtures and never connect to a real clipboard. The C mock fixture uses a private socketpair and child Wayland server; the CLI integration fixture additionally needs permission to bind a private AF_UNIX socket. It can be run on a normal Linux test machine when the build sandbox forbids named sockets. Protocol XML and generated bindings preserve their permissive notices; original component code follows WTFPL.
