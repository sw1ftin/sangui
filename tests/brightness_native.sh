#!/bin/sh
set -eu
root=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
cd "$root"
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT HUP INT TERM
gio=$(pkg-config --cflags --libs gio-2.0)
for name in brightness_devices brightness_ddc; do
    "${CC:-cc}" -std=c17 -Wall -Wextra -Werror -Wno-misleading-indentation "tests/${name}_test.c" native/brightness_devices.c $gio -o "$work/$name"
    "$work/$name"
done

"${CC:-cc}" -DSANGUI_BRIGHTNESS_TEST -std=c17 -Wall -Wextra -Werror -Wno-misleading-indentation tests/brightness_transport_test.c native/brightness_transport.c native/brightness_devices.c $gio -o "$work/brightness-transport"
"$work/brightness-transport"
