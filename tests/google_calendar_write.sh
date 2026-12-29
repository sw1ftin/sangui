#!/bin/sh
set -eu
root=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
cd "$root"
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT HUP INT TERM
CC=${CC:-cc}
flags='-std=c17 -Wall -Wextra -Werror -Wno-misleading-indentation'
"$CC" $flags tests/google_calendar_mutation_test.c native/google_calendar_mutation.c $(pkg-config --cflags --libs glib-2.0 json-c) -o "$work/mutation"
"$work/mutation"
"$CC" $flags tests/google_calendar_write_test.c native/google_calendar_mutation.c $(pkg-config --cflags --libs gio-2.0 json-c) -o "$work/write"
"$work/write"
sh tests/google_calendar_optional.sh
