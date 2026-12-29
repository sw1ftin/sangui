#!/bin/sh
set -eu
root=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
cd "$root"
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT HUP INT TERM
sh tests/build_blood_test_abi.sh "$work/profile.a" config-policy/src/workspace_profiles.blood src/settings/workspace_profile_ui.blood src/settings/workspace_profile_paint.blood tests/workspace_profiles_fixture.blood
${CC:-clang} -std=c17 -O2 -Inative tests/workspace_profiles_ui_test.c native/ui.c native/typeface.c "$work/profile.a" $(pkg-config --cflags --libs cairo glib-2.0 freetype2 fontconfig) -lm -pthread -ldl -o "$work/profile-ui"
"$work/profile-ui" "$@"
