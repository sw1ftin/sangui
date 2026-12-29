#!/bin/sh
# Real native host/renderer fixtures on private socketpairs; no desktop.
set -eu
root=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
cd "$root"
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT HUP INT TERM
sh tests/build_blood_test_abi.sh "$work/host.a" --host
# The fixture includes host.c; link the same other native sources as production.
sources=$(sed -n 's/^ *c_sources: \[\(.*\)\]$/\1/p' package.blood | tr -d ',"' | tr ' ' '\n' | grep -v '^native/host.c$')
flags=$(pkg-config --cflags --libs wayland-client wayland-cursor cairo freetype2 fontconfig xkbcommon gio-unix-2.0 glib-2.0 json-c gdk-pixbuf-2.0)
for fixture in motion settings_groups_ui language_panel; do
    "${CC:-cc}" -std=c17 -O0 -Inative -ffunction-sections -fdata-sections -Wl,--gc-sections "tests/${fixture}_test.c" $sources "$work/host.a" $flags -lm -pthread -ldl -o "$work/$fixture"
    "$work/$fixture"
done
sources_without_bridge=$(printf '%s\n' "$sources" | grep -v '^native/display_bridge.c$')
"${CC:-cc}" -std=c17 -O0 -Inative -ffunction-sections -fdata-sections -Wl,--gc-sections tests/display_host_transaction_test.c $sources_without_bridge "$work/host.a" $flags -lm -pthread -ldl -o "$work/display_host_transaction"
"$work/display_host_transaction"
"$work/motion" dropdown-pixels
"$work/motion" shared-axis
python3 tests/mock_start_motion.py "$work/motion"
python3 tests/mock_group_scroll.py "$work/motion" launchers
python3 tests/mock_group_scroll.py "$work/motion" designer

python3 tests/mock_pulse_resize.py "$work/motion"

"${CC:-cc}" -std=c17 -O0 -Inative -ffunction-sections -fdata-sections -Wl,--gc-sections tests/night_runtime_test.c $sources "$work/host.a" $flags -lm -pthread -ldl -o "$work/night-runtime"
python3 tests/mock_night_gamma.py "$work/night-runtime" --host
python3 tests/mock_settings_nav_motion.py "$work/motion"
python3 tests/mock_dropdown_motion.py "$work/motion"

sources_without_input_task=$(printf '%s\n' "$sources" | grep -v '^native/input_edit_task.c$')
"${CC:-cc}" -std=c17 -O0 -Inative -ffunction-sections -fdata-sections -Wl,--gc-sections tests/input_host_transaction_test.c $sources_without_input_task "$work/host.a" $flags -lm -pthread -ldl -o "$work/input_host_transaction"
"$work/input_host_transaction"
"${CC:-cc}" -std=c17 -O0 -Inative -ffunction-sections -fdata-sections -Wl,--gc-sections -Wl,--wrap=wl_display_connect tests/task_preview_capture_test.c $sources "$work/host.a" $flags -lm -pthread -ldl -o "$work/task-preview"
python3 -S tests/mock_task_preview_capture.py "$work/task-preview"
"${CC:-cc}" -std=c17 -O0 -Inative -ffunction-sections -fdata-sections -Wl,--gc-sections -Wl,--wrap=wl_display_connect -Wl,--wrap=ipc_cursor_position tests/runner_target_test.c $sources "$work/host.a" $flags -lm -pthread -ldl -o "$work/runner-target"
python3 tests/mock_runner_target.py "$work/runner-target"
"${CC:-cc}" -std=c17 -O0 -Inative -ffunction-sections -fdata-sections -Wl,--gc-sections tests/folder_motion_test.c $sources "$work/host.a" $flags -lm -pthread -ldl -o "$work/folder-motion"
python3 tests/mock_folder_motion.py "$work/folder-motion"
