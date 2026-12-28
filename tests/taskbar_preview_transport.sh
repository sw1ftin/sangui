#!/bin/sh
# Exercise actual Wayland input transport with a disposable socketpair server.
set -eu
root=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
cd "$root"
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT HUP INT TERM
sh tests/build_blood_test_abi.sh "$work/host.a" --host
sources=$(python3 -c 'import re;print(" ".join(p for p in re.findall(r"\"([^\"]+\.c)\"",open("package.blood").read()) if p!="native/host.c"))')
${CC:-cc} -std=c17 -O0 -Inative -ffunction-sections -fdata-sections -Wl,--gc-sections -Wl,--wrap=taskbar_activate tests/taskbar_preview_grab_test.c $sources "$work/host.a" $(pkg-config --cflags --libs wayland-client wayland-cursor cairo xkbcommon gio-unix-2.0 glib-2.0 json-c gdk-pixbuf-2.0) -lm -pthread -ldl -o "$work/taskbar-preview"
python3 tests/mock_taskbar_preview.py "$work/taskbar-preview"
python3 tests/mock_taskbar_preview_drag.py "$work/taskbar-preview"
