#!/bin/sh
set -eu
root=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
cd "$root"
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT HUP INT TERM
CC=${CC:-cc}
flags="-std=c17 -Wall -Wextra -Werror -Wno-misleading-indentation -I native"
gio=$(pkg-config --cflags --libs gio-unix-2.0 json-c)
"$CC" $flags -DSANGUI_GOOGLE_HTTP_DISABLED -DSANGUI_GOOGLE_SECRET_DISABLED tests/google_calendar_optional_disabled_test.c native/google_calendar_http.c native/google_calendar_secret.c $gio -ldl -o "$work/disabled"
"$work/disabled"
if pkg-config --exists libcurl; then
 "$CC" $flags -Wno-unused-function tests/google_calendar_http_test.c native/google_calendar_json.c native/google_calendar_mutation.c $(pkg-config --cflags libcurl) $gio -ldl -o "$work/http"
 "$work/http"
 if ldd "$work/http" | grep -Eq 'libcurl|libsecret'; then exit 1; fi
fi
if pkg-config --exists libsecret-1; then
 "$CC" $flags tests/google_calendar_secret_test.c $(pkg-config --cflags libsecret-1) $gio -ldl -o "$work/secret"
 "$work/secret"
 if ldd "$work/secret" | grep -Eq 'libcurl|libsecret'; then exit 1; fi
fi
