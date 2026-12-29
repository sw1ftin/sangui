#!/bin/sh
set -eu
root=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
cd "$root"
for fixture in provider oauth loopback json optional jobs blood_fixture write; do sh "tests/google_calendar_$fixture.sh"; done
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT HUP INT TERM
CC=${CC:-cc}
flags='-std=c17 -Wall -Wextra -Werror -Wno-misleading-indentation -I native'
glib=$(pkg-config --cflags --libs glib-2.0)
"$CC" $flags tests/google_calendar_config_test.c native/google_calendar_config.c $glib -o "$work/config"
"$work/config"
"$CC" $flags tests/google_calendar_settings_test.c native/google_calendar_settings.c native/google_calendar_config.c $glib -o "$work/settings"
"$work/settings"
"$CC" $flags tests/google_calendar_source_picker_test.c native/google_calendar_source_picker.c $glib -o "$work/source-picker"
"$work/source-picker"
"$CC" $flags tests/google_calendar_settings_ui_test.c native/google_calendar_settings_ui.c native/google_calendar_settings.c native/google_calendar_source_picker.c native/google_calendar_config.c $glib -o "$work/settings-ui"
"$work/settings-ui"
"$CC" $flags tests/google_calendar_view_test.c native/google_calendar_view.c $glib -o "$work/view"
"$work/view"
sh tests/build_blood_test_abi.sh "$work/host.a" --host
sources=$(sed -n 's/^ *c_sources: \[\(.*\)\]$/\1/p' package.blood | tr -d ',"' | tr ' ' '\n' | grep -v '^native/host.c$')
flags=$(pkg-config --cflags --libs wayland-client wayland-cursor cairo xkbcommon gio-unix-2.0 glib-2.0 json-c gdk-pixbuf-2.0 freetype2 fontconfig)
"$CC" -std=c17 -O0 -Inative -ffunction-sections -fdata-sections -Wl,--gc-sections tests/google_calendar_consent_ui_test.c $sources "$work/host.a" $flags -lm -pthread -ldl -o "$work/consent"
"$work/consent"
