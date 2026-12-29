#!/bin/sh
set -eu
root=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
cd "$root"
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT HUP INT TERM
"${CC:-cc}" -std=c17 -Wall -Wextra -Werror -Wno-misleading-indentation -I native tests/google_calendar_json_test.c native/google_calendar_json.c $(pkg-config --cflags --libs glib-2.0 json-c) -o "$work/google-json"
"$work/google-json"
