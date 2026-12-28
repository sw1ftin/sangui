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
  host=${1:-}; set -- "$root/src/start_grid.blood" "$root/src/settings_policy.blood" "$root/src/taskbar_policy.blood" "$root/src/clipboard_policy.blood" "$root/src/host_policy.blood" "$root/src/palette_transition.blood" "$root/src/updates_policy.blood" "$root/src/chooser_policy.blood" "$root/src/service_policy.blood" "$root/src/resource_parse.blood" "$root/src/tray_policy.blood" "$root/src/icon_policy.blood" "$root/src/agent_transport_policy.blood" "$root/src/semantic_settings_policy.blood"
  if [ "$host" = --host ]; then set -- "$@" "$root/src/host_pages_paint.blood"; fi
  if [ "$host" = --host ] || [ "$host" = --chooser ]; then set -- "$@" "$root/src/chooser_paint.blood"; fi
  if [ "$host" = --host ] || [ "$host" = --semantic ]; then set -- "$@" "$root/src/semantic_settings_paint.blood"; fi
  if [ "$host" = --host ] || [ "$host" = --clipboard ]; then set -- "$@" "$root/src/clipboard_model.blood" "$root/src/clipboard_ui.blood"; fi
fi
set -- "$@" "$root/config-policy/src/config_policy.blood" "$root/config-policy/src/widget_instances.blood"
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
