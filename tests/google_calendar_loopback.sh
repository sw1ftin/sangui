#!/bin/sh
set -eu
root=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
cd "$root"
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT HUP INT TERM
"${CC:-cc}" -std=c17 -Wall -Wextra -Werror -Wno-misleading-indentation -DSANGUI_GOOGLE_SECRET_DISABLED -I native tests/google_calendar_loopback_test.c native/google_calendar_oauth.c native/google_calendar_secret.c $(pkg-config --cflags --libs gio-unix-2.0 json-c) -ldl -o "$work/google-loopback"
"$work/google-loopback"
