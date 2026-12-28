# Focused text paste

Ctrl+V works in the Agent Hub's project directory, custom argv and prompt/session-ID fields, in the read-only shortcut search, and in the shell's ordinary focused text entries. The Cyrillic keyboard equivalent is also supported. It uses the compositor's core Wayland data-device selection, independently of optional clipboard history.

Only an explicit shortcut in a focused editable field requests bytes. MIME announcements contain metadata only; no selection payload is fetched in the background. The transfer is nonblocking, capped at 255 bytes and 2 seconds, and accepted only as valid single-line UTF-8. Oversized data, embedded NUL, controls and line separators are rejected without partially changing the field. The normal Blood text editor replaces the selection atomically and updates the caret. Field/focus/selection changes cancel outstanding transfers. Paste never executes the input, enables history, accesses the network or logs clipboard data. The separate secure lockscreen is intentionally excluded.

Tests (synthetic only):

```sh
blood check
blood test --engine vm
cc -std=c17 -Wall -Wextra $(pkg-config --cflags glib-2.0) tests/paste_transport_test.c native/paste_transport.c $(pkg-config --libs glib-2.0 wayland-client) -o /tmp/paste-policy
/tmp/paste-policy
cc -std=c17 -Wall -Wextra $(pkg-config --cflags glib-2.0) tests/paste_wire_test.c native/paste_transport.c $(pkg-config --libs glib-2.0 wayland-client wayland-server) -o /tmp/paste-wire
/tmp/paste-wire
cc -std=c17 -ffunction-sections -fdata-sections $(pkg-config --cflags glib-2.0 gio-unix-2.0 gdk-pixbuf-2.0) tests/paste_host_test.c native/paste_transport.c clipboard/native/history.c clipboard/native/panel.c clipboard/native/thumbnail.c clipboard/native/wayland.c clipboard/native/ext-data-control-v1-protocol.c -Wl,--gc-sections $(pkg-config --libs glib-2.0 wayland-client wayland-server cairo) -lm -o /tmp/paste-host
/tmp/paste-host
```

The wire and host tests use private socketpairs and fixture-only clipboard text. A live compositor and physical keyboard have not been tested here.
