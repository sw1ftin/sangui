#!/bin/sh
set -eu
root=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
cd "$root"
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT HUP INT TERM
gio=$(pkg-config --cflags --libs gio-2.0)
"${CC:-cc}" -std=c17 -Wall -Wextra -Werror -Wno-misleading-indentation tests/brightness_devices_test.c native/brightness_devices.c $gio -o "$work/brightness-devices"
"$work/brightness-devices"
