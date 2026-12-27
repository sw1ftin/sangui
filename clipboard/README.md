# Clipboard history

Run `sangui clipboard` to open the native popup; the panel designer also has an optional Clipboard widget.
History is **off by default**, even if you add its widget or open the popup. Click the popup heading or go to **Settings → Appearance → Clipboard history** to enable it. The setting is saved as a boolean in the shell's local config. No clipboard payload is written to disk.

Use Up/Down to select, Enter or a deliberate row click to restore the selected item to the clipboard, and Escape to close. Search is local, with UTF-8 literal matching and ASCII case-insensitive matching. Pin/Delete are distinct row icons; pins survive capacity eviction but not expiry. Click the image icon to display a bounded PNG thumbnail. Clear discards the saved history and any clipboard ownership created by restore. Sangui never pastes automatically.

Optional manual compositor shortcuts (check existing bindings first):

```lua
hl.bind("SUPER + V", hl.dsp.exec_cmd("sangui clipboard"))
```

```conf
bind = SUPER, V, exec, sangui clipboard
```

## Privacy and support

- The main shell uses the existing display registry, seat and event loop. There is no second data-control client or independent clipboard daemon. It binds the `ext_data_control_manager_v1` device only when the setting is enabled and the compositor actually exposes the protocol. No global or seat means unavailable. Modern Hyprland supports this protocol; older compositors offering only zwlr-data-control do not work with this version.
- History keeps at most 24 entries, 8 MiB total, 2 MiB per item and a 30-minute monotonic expiry; temporary transfer buffers are bounded separately. Data is cleared when disabled, on device loss or shutdown. Secure wiping is best effort; RAM may be swapped by the operating system.
- Text and PNG only. Invalid UTF-8, oversized items, unsupported MIME types and recognized sensitive/private/password-manager MIME hints are rejected. The protocol does not generally expose source application, password-field state or private-selection flags. **Unmarked secrets may be captured.** Disable history while handling secrets; Sangui does not promise to detect them or automatically pause on external lock screens. No network, clipboard content logs, disk history or automated paste.
- An explicit restored selection is released on expiry, clear or disable. Pins are transient. Sensitive MIME filtering and exact fixture restores have protocol-level tests; no live compositor smoke test has been performed.

## Development

The component's native files are in `clipboard/native`; the canonical Blood layout/model and tests live at `src/clipboard_*.blood`; `native/clipboard_bridge.c` owns the root lifecycle adapter. The root package links the component directly (no nested package to avoid duplicate symbols).

```sh
blood check
blood test --engine vm
blood build --release -o sangui
./sangui --preview-clipboard preview.png
./sangui --preview-clipboard-disabled disabled.png
python3 tests/clipboard_integration.py ./sangui
cc -std=c17 -Wall -Wextra clipboard/tests/history_test.c clipboard/native/history.c -o /tmp/clip-history-test
/tmp/clip-history-test
cc -std=c17 -Wall -Wextra $(pkg-config --cflags glib-2.0) tests/clipboard_bridge_test.c native/clipboard_bridge.c native/config.c clipboard/native/history.c clipboard/native/wayland.c clipboard/native/ext-data-control-v1-protocol.c $(pkg-config --libs glib-2.0 wayland-client wayland-server) -lm -o /tmp/clip-bridge-test
/tmp/clip-bridge-test
```

Previews use hardcoded synthetic fixtures and never connect to a real clipboard. The C mock fixture uses a private socketpair and child Wayland server; the CLI integration fixture additionally needs permission to bind a private AF_UNIX socket. It can be run on a normal Linux test machine when the build sandbox forbids named sockets. Protocol XML and generated bindings preserve their permissive notices; original component code follows WTFPL.
