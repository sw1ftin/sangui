#!/bin/sh
set -eu
root=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
cd "$root"
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT HUP INT TERM
bash tests/build_blood_test_abi.sh "$work/google-blood.a" src/panel/widgets/system_widgets.blood src/calendar/agenda_model.blood src/calendar/agenda_draft.blood src/calendar/providers/remote_sync_model.blood src/calendar/providers/remote_sync_policy.blood src/calendar/providers/google_job_abi.blood src/calendar/providers/google_catalog.blood src/calendar/providers/google_page_abi.blood src/calendar/providers/google_read_flow.blood src/calendar/providers/google_read_runtime.blood src/calendar/providers/google_popup_model.blood src/calendar/providers/google_popup_runtime.blood src/calendar/providers/google_settings_catalog.blood src/calendar/providers/google_write_runtime.blood src/calendar/providers/google_editor.blood tests/google-calendar-fixture/src/fixture.blood
"${CC:-cc}" -std=c17 -Wall -Wextra -Werror -Wno-misleading-indentation -DSANGUI_GOOGLE_BLOOD_FIXTURE -DSANGUI_GOOGLE_SECRET_DISABLED -DSANGUI_GOOGLE_HTTP_DISABLED -I native tests/google_calendar_jobs_test.c native/google_calendar_provider.c native/google_calendar_write.c native/google_calendar_mutation.c native/google_calendar_oauth.c native/google_calendar_loopback.c native/google_calendar_secret.c native/google_calendar_http.c native/google_calendar_json.c "$work/google-blood.a" $(pkg-config --cflags --libs gio-unix-2.0 json-c) -ldl -pthread -lm -o "$work/google-fixture"
"$work/google-fixture"
