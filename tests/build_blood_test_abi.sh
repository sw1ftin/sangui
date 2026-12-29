#!/bin/sh
# Native C transport fixtures link the actual pure Blood policy, not a C clone.
# Additional self-contained Blood ABI source paths may follow the output path.
# --host includes host, chooser, semantic settings and clipboard renderer exports.
# --chooser, --semantic and --clipboard select each isolated native renderer.
set -eu
[ "$#" -ge 1 ] || { echo "usage: $0 OUTPUT [--host | --chooser | --semantic | --clipboard | BLOOD-SOURCE ...]" >&2; exit 2; }
out=$(realpath -m "$1"); shift
root=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
if [ "$#" -eq 0 ] || [ "${1:-}" = --host ] || [ "${1:-}" = --chooser ] || [ "${1:-}" = --semantic ] || [ "${1:-}" = --clipboard ]; then
  host=${1:-}; set -- "$root/src/launcher/start/start_grid.blood" "$root/src/launcher/runner/runner_scroll_policy.blood" "$root/src/launcher/runner/runner_target_policy.blood" "$root/src/settings/settings_policy.blood" "$root/src/panel/taskbar/taskbar_policy.blood" "$root/src/clipboard/clipboard_policy.blood" "$root/src/host/host_policy.blood" "$root/src/palette/palette_transition.blood" "$root/src/updates/updates_policy.blood" "$root/src/chooser/chooser_policy.blood" "$root/src/services/service_policy.blood" "$root/src/services/idle/idle_policy.blood" "$root/src/services/resource_parse.blood" "$root/src/panel/tray_policy.blood" "$root/src/settings/icons/icon_policy.blood" "$root/src/agent/agent_transport_policy.blood" "$root/src/settings/icons/semantic_settings_policy.blood" "$root/src/motion/spring.blood" "$root/src/motion/launcher_motion.blood" "$root/src/motion/list_scroll.blood" "$root/src/input/input_cycle.blood" "$root/src/motion/settings_nav_motion.blood" "$root/src/motion/dropdown_motion.blood" "$root/src/wallpaper/gallery_policy.blood"
  if [ "$host" = --host ]; then set -- "$@" "$root/src/host/host_pages_paint.blood" "$root/src/settings/app_preferences/app_preferences.blood" "$root/src/settings/app_preferences/app_preferences_layout.blood" "$root/src/settings/app_preferences/app_preferences_ui.blood" "$root/src/controls/night_policy.blood" "$root/src/geometry.blood" "$root/src/display/display_model.blood" "$root/src/display/display_mode_choices.blood" "$root/src/display/display_transport.blood" "$root/src/display/display_embedded_ui.blood" "$root/src/input/input_model.blood" "$root/src/input/input_transport.blood" "$root/src/input/input_rows.blood" "$root/src/input/input_edit_policy.blood" "$root/src/input/input_edit_controller.blood" "$root/src/input/input_export.blood" "$root/src/input/input_edit_ui.blood" "$root/src/input/input_embedded_ui.blood" "$root/src/settings/workspace_profile_ui.blood" "$root/src/settings/workspace_profile_paint.blood"; fi
  if [ "$host" = --host ] || [ "$host" = --chooser ]; then set -- "$@" "$root/src/chooser/chooser_paint.blood"; fi
  if [ "$host" = --host ] || [ "$host" = --semantic ]; then set -- "$@" "$root/src/settings/icons/semantic_settings_paint.blood"; fi
  if [ "$host" = --host ] || [ "$host" = --clipboard ]; then set -- "$@" "$root/src/clipboard/clipboard_model.blood" "$root/src/clipboard/clipboard_ui.blood"; fi
fi
set -- "$@" "$root/config-policy/src/config_policy.blood" "$root/config-policy/src/widget_instances.blood" "$root/config-policy/src/workspace_profiles.blood"
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT HUP INT TERM
mkdir "$work/src"
for f in "$@"; do cp -- "$f" "$work/src/"; done
cat >"$work/package.blood" <<'PACKAGE'
Package {
 name: "sangui"
 ffi: .Some { value: Ffi {
 symbols: ["sangui_*"]
 } }
}
PACKAGE
cd "$work"
unset BLOOD_DB
blood build sangui --release --emit staticlib -o "$out"
