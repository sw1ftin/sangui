#!/bin/sh
set -eu
root=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
cd "$root"
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT HUP INT TERM
"${CC:-cc}" -std=c17 -Wall -Wextra -Werror -Wno-misleading-indentation -DSANGUI_GOOGLE_SECRET_DISABLED -DSANGUI_GOOGLE_HTTP_DISABLED -I native tests/google_calendar_jobs_test.c native/google_calendar_provider.c native/google_calendar_write.c native/google_calendar_mutation.c native/google_calendar_oauth.c native/google_calendar_loopback.c native/google_calendar_secret.c native/google_calendar_http.c native/google_calendar_json.c $(pkg-config --cflags --libs gio-unix-2.0 json-c) -ldl -pthread -o "$work/google-jobs"
"$work/google-jobs"
