#!/bin/sh
# Link the exact production Blood ABI into native fixtures. No live desktop.
set -eu
root=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
cd "$root"
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT HUP INT TERM
lib="$work/policy.a"
sh tests/build_blood_test_abi.sh "$lib"
CC=${CC:-cc}
flags='-std=c17 -Wall -Wextra -Werror -Wno-misleading-indentation -I native'
libs='-lm -pthread -ldl'
gio=$(pkg-config --cflags --libs gio-unix-2.0)
img=$(pkg-config --cflags --libs gio-unix-2.0 cairo gdk-pixbuf-2.0 freetype2 fontconfig)
json=$(pkg-config --cflags --libs json-c)
clip=$(pkg-config --cflags --libs glib-2.0 wayland-client cairo)
clip_sources='clipboard/native/history.c clipboard/native/wayland.c clipboard/native/thumbnail.c clipboard/native/ext-data-control-v1-protocol.c'
run() {
    name=$1; shift
    "$CC" $flags "$@" "$lib" $libs -o "$work/$name"
    "$work/$name"
}
run list-scroll tests/list_scroll_test.c
# The updater tests use only inert archives, a private HOME and a synthetic child.
"$CC" $flags tests/updates_test.c native/update_helper.c $gio $json $libs -o "$work/updates"
"$work/updates"
"$CC" $flags tests/update_helper_test.c $gio $libs -o "$work/update-helper"
"$work/update-helper"
helper_sha=$(sha256sum scripts/local-release-install.py | cut -d' ' -f1)
"$CC" $flags -Wno-unused-function '-DSANGUI_BUILD_VERSION="v0.0.1"' -DSANGUI_BUILD_OFFICIAL_RELEASE=1 "-DSANGUI_UPDATE_HELPER_SHA256=\"$helper_sha\"" tests/updates_apply_test.c native/update_helper.c $gio $json $libs -o "$work/updates-apply"
python3 tests/updates_apply_integration.py "$work/updates-apply"
run system-widgets tests/system_widgets_test.c native/system_widgets.c
run wallpaper-catalog tests/wallpaper_catalog_test.c native/wallpaper_gallery.c $gio
run wallpaper-thumbs -Wl,--wrap=gdk_pixbuf_get_file_info -Wl,--wrap=gdk_pixbuf_new_from_stream_at_scale tests/wallpaper_thumbs_test.c native/wallpaper_gallery.c native/wallpaper_thumbs.c $img
run wallpaper-session tests/wallpaper_session_test.c native/wallpaper_gallery.c native/wallpaper_thumbs.c native/wallpaper_session.c $img
run wallpaper-output-config tests/wallpaper_output_config_test.c native/config.c native/google_calendar_config.c native/icons.c $img
run wallpaper-fit tests/wallpaper_fit_test.c native/wallpaper.c $img
run wallhaven-store -Wl,--wrap=gdk_pixbuf_get_file_info -Wl,--wrap=gdk_pixbuf_new_from_file_at_scale tests/wallhaven_store_test.c native/wallhaven_store.c native/wallhaven_fetch.c $img
"$CC" $flags -DSANGUI_WALLHAVEN_TEST tests/wallhaven_fetch_test.c native/wallhaven_fetch.c native/wallhaven_store.c $img -o "$work/wallhaven-fetch"
"$work/wallhaven-fetch"
run agenda-store tests/agenda_store_test.c native/agenda_store.c $gio
lib="$work/app-preferences.a"
sh tests/build_blood_test_abi.sh "$lib" "$root/src/settings/app_preferences/app_preferences.blood" "$root/src/settings/app_preferences/app_preferences_layout.blood"
run app-preferences tests/app_preferences_native_test.c native/app_preferences.c native/app_preferences_view.c $gio
lib="$work/policy.a"
"$CC" $flags tests/app_theme_writer_test.c native/app_theme_writer.c -o "$work/app-theme-writer"
"$work/app-theme-writer"
run clock-locale tests/clock_locale_test.c native/clock_locale.c $gio
run clock-config tests/clock_config_test.c native/config.c native/google_calendar_config.c native/icons.c $img
run workspace-profiles -Wl,--wrap=g_file_set_contents_full tests/workspace_profiles_native_test.c native/config.c native/google_calendar_config.c native/icons.c $img
run typography-config tests/typography_config_test.c native/config.c native/google_calendar_config.c native/icons.c $img
run typography-native tests/typeface_native_test.c native/typeface.c native/ui.c $img
run profile-media tests/profile_media_test.c native/config.c native/google_calendar_config.c native/icons.c $img
run idle-engine tests/idle_engine_test.c native/idle_engine.c
"$CC" $flags tests/idle_notifier_test.c native/idle_engine.c native/ext-idle-notify-v1-protocol.c $(pkg-config --cflags --libs gio-unix-2.0 wayland-client) "$lib" $libs -o "$work/idle-notifier"
python3 tests/mock_idle_notifier.py "$work/idle-notifier"
run ipc tests/ipc_test.c native/input_snapshot.c native/input_layout_cycle.c $json $gio
run shortcuts tests/shortcuts_test.c native/shortcuts.c $json $gio
"$CC" $flags tests/display_snapshot_test.c native/display_snapshot.c native/wlr-output-management-unstable-v1-protocol.c $(pkg-config --cflags --libs wayland-client wayland-server glib-2.0) -o "$work/display-snapshot"
"$work/display-snapshot"
"$CC" $flags tests/display_guardian_test.c native/display_guardian.c $(pkg-config --cflags wayland-client) -o "$work/display-guardian"
"$work/display-guardian"
"$CC" $flags tests/display_protocol_wire_test.c native/display_guardian.c native/display_protocol_backend.c native/display_snapshot.c native/wlr-output-management-unstable-v1-protocol.c $(pkg-config --cflags --libs wayland-client wayland-server glib-2.0) -o "$work/display-wire"
"$work/display-wire"
"$CC" $flags tests/display_process_test.c native/display_process.c native/display_guardian.c native/display_protocol_backend.c native/display_snapshot.c native/wlr-output-management-unstable-v1-protocol.c $(pkg-config --cflags --libs wayland-client glib-2.0) -o "$work/display-process"
"$work/display-process"
"$CC" $flags tests/display_bridge_test.c native/display_process.c native/display_guardian.c native/display_protocol_backend.c native/display_snapshot.c native/wlr-output-management-unstable-v1-protocol.c $(pkg-config --cflags --libs wayland-client glib-2.0) -o "$work/display-bridge"
"$work/display-bridge"
"$CC" $flags tests/input_snapshot_test.c native/input_snapshot.c $json $gio -lm -o "$work/input-snapshot"
"$CC" $flags tests/input_async_test.c native/input_snapshot.c $json $gio -lm -o "$work/input-async"
"$work/input-async"
"$CC" $flags tests/input_edit_wire_test.c native/input_edit_wire.c native/input_snapshot.c $json $gio -lm -pthread -o "$work/input-edit-wire"
"$CC" $flags tests/input_export_test.c native/input_export.c native/input_edit_wire.c native/input_snapshot.c $json $gio -lm -o "$work/input-export"
"$CC" $flags tests/games_export_test.c native/games_export.c -o "$work/games-export"
"$work/games-export"
"$work/input-export"
"$work/input-edit-wire"
"$CC" $flags tests/input_edit_task_test.c native/input_edit_task.c $gio -o "$work/input-edit-task"
"$work/input-edit-task"
"$CC" $flags tests/input_edit_endpoint_test.c native/input_edit_endpoint.c native/input_edit_wire.c native/input_snapshot.c $json $gio -lm -pthread -o "$work/input-edit-endpoint"
"$work/input-edit-endpoint"
"$work/input-snapshot"
run input-layout-cycle tests/input_layout_cycle_test.c native/input_layout_cycle.c native/input_snapshot.c $json $gio
run paste-policy tests/paste_transport_test.c native/paste_transport.c $clip
run paste-host -ffunction-sections -fdata-sections -Wl,--gc-sections -Wno-unused-function tests/paste_host_test.c native/config.c native/google_calendar_config.c native/paste_transport.c $clip_sources clipboard/native/panel.c $img $json $(pkg-config --cflags --libs wayland-server wayland-client)

run recording-sources tests/recording_sources_test.c native/recording_sources.c $json $gio
run recording-indicator -ffunction-sections -fdata-sections -Wl,--gc-sections -Wno-unused-function tests/recording_indicator_test.c $img $json $clip
CC="$CC" sh tests/recording_backend.sh
run output-view tests/output_view_test.c native/taskbar.c native/config.c native/google_calendar_config.c native/icons.c native/input_snapshot.c native/input_layout_cycle.c $img $json
run media tests/media_widget_test.c native/media_widget.c native/media_art.c $img
run media-art tests/media_art_test.c native/media_art.c $img
run cc tests/control_center_test.c native/control_center.c native/audio_mixer.c native/connections.c $gio $json
"$CC" $flags tests/control_center_process_test.c native/control_center.c native/audio_mixer.c native/connections.c $gio $json "$lib" $libs -o "$work/cc-process"
python3 tests/control_center_process.py "$work/cc-process"
"$CC" $flags tests/audio_mixer_test.c native/audio_mixer.c $gio $json $libs -o "$work/mixer-process"
python3 tests/audio_mixer_process.py "$work/mixer-process"
if [ "${WORKSPACE:-}" = "$root" ] || [ "${1:-}" = --session ]; then
    sh tests/connections_native.sh
    "$CC" $flags tests/control_center_power_bus_test.c native/control_center.c native/audio_mixer.c native/connections.c $gio $json "$lib" $libs -o "$work/power-bus"
    env -u DBUS_SESSION_BUS_ADDRESS -u DBUS_SYSTEM_BUS_ADDRESS SANGUI_PRIVATE_POWER_BUS=1 timeout 15 dbus-run-session -- "$work/power-bus"
fi
for name in bus mutes privacy; do run "notice-$name" "tests/notifications_${name}_test.c" native/notifications_bus.c $gio; done
run notice-peer tests/notifications_peer_test.c $gio
run tray tests/tray_test.c native/config.c native/google_calendar_config.c native/icons.c $img
run desktop-config tests/desktop_widgets_config_test.c native/config.c native/google_calendar_config.c $img
run weather-config tests/weather_config_test.c native/config.c native/google_calendar_config.c native/icons.c $img
"$CC" $flags -DSANGUI_WEATHER_TEST tests/weather_fetch_test.c native/weather_fetch.c $gio -o "$work/weather-fetch"
"$work/weather-fetch"
run opacity-presets tests/opacity_presets_test.c native/config.c native/google_calendar_config.c native/settings_controls.c native/icons.c native/typeface.c $img
run mixer-settings tests/mixer_settings_test.c native/config.c native/google_calendar_config.c native/settings_controls.c native/icons.c native/typeface.c $img
run night-settings tests/night_settings_test.c native/config.c native/google_calendar_config.c native/settings_controls.c native/icons.c native/typeface.c $img
sh tests/build_blood_test_abi.sh "$work/night.a" "$root/src/controls/night_policy.blood"
"$CC" $flags tests/night_gamma_test.c native/night_gamma.c native/wlr-gamma-control-unstable-v1-protocol.c "$work/night.a" $(pkg-config --cflags --libs wayland-client) $libs -o "$work/night-gamma"
python3 tests/mock_night_gamma.py "$work/night-gamma"
run idle-settings tests/idle_settings_test.c native/config.c native/google_calendar_config.c native/settings_controls.c native/icons.c native/typeface.c $img
run app-icons tests/app_icon_theme_test.c native/config.c native/google_calendar_config.c native/icons.c native/settings_controls.c native/typeface.c $img
"$work/app-icons" --no-mime
run notice-output -ffunction-sections -fdata-sections -Wl,--gc-sections -Wno-unused-function tests/notice_output_test.c $img $json $clip
sh tests/brightness_native.sh
sh tests/blood_config_fixture.sh
lib="$work/clipboard-ui.a"
sh tests/build_blood_test_abi.sh "$lib" --clipboard
run clip-panel clipboard/tests/panel_test.c $clip_sources $clip
lib="$work/policy.a"
run clip-history clipboard/tests/history_test.c clipboard/native/history.c
run semantic-icons tests/semantic_icons_test.c native/semantic_icons.c $(pkg-config --cflags --libs cairo)
run semantic-live tests/semantic_icons_live_test.c native/semantic_icons.c native/semantic_icons_live.c $(pkg-config --cflags --libs glib-2.0 cairo)
lib="$work/semantic-ui.a"
sh tests/build_blood_test_abi.sh "$lib" --semantic
run semantic-settings tests/semantic_icons_settings_test.c native/semantic_icons.c native/semantic_icons_live.c native/semantic_icons_settings.c native/ui.c native/typeface.c $(pkg-config --cflags --libs glib-2.0 cairo freetype2 fontconfig)
lib="$work/policy.a"
run agent-profile tests/agent_profiles_test.c native/agent_hub.c $(pkg-config --cflags --libs glib-2.0 json-c)
run plugin-settings tests/plugin_settings_test.c native/ui.c native/typeface.c $img $json
lib="$work/clock-host.a"
sh tests/build_blood_test_abi.sh "$lib" --host
run agent-scroll-host -Wno-unused-function tests/agent_scroll_host_test.c $(find native -maxdepth 1 -name '*.c' ! -name host.c | sort) $clip_sources clipboard/native/panel.c $img $json $(pkg-config --cflags --libs wayland-client wayland-cursor xkbcommon)
run tray-scroll-host -Wno-unused-function tests/tray_scroll_host_test.c $(find native -maxdepth 1 -name '*.c' ! -name host.c | sort) $clip_sources clipboard/native/panel.c $img $json $(pkg-config --cflags --libs wayland-client wayland-cursor xkbcommon)
if pkg-config --exists libcurl libsecret-1; then
    run google-settings-host -Wno-unused-function tests/google_calendar_settings_host_test.c $(find native -maxdepth 1 -name '*.c' ! -name host.c | sort) $clip_sources clipboard/native/panel.c $img $json $(pkg-config --cflags --libs wayland-client wayland-cursor xkbcommon) $(pkg-config --cflags libcurl libsecret-1)
fi
run app-preferences-ui -Wno-unused-function tests/app_preferences_ui_test.c $(find native -maxdepth 1 -name '*.c' ! -name host.c | sort) $clip_sources clipboard/native/panel.c $img $json $(pkg-config --cflags --libs wayland-client wayland-cursor xkbcommon)
run notification-popup -Wno-unused-function tests/notification_popup_test.c $(find native -maxdepth 1 -name '*.c' ! -name host.c | sort) $clip_sources clipboard/native/panel.c $img $json $(pkg-config --cflags --libs wayland-client wayland-cursor xkbcommon)
run quick-settings -Wno-unused-function tests/quick_settings_ui_test.c $(find native -maxdepth 1 -name '*.c' ! -name host.c | sort) $clip_sources clipboard/native/panel.c $img $json $(pkg-config --cflags --libs wayland-client wayland-cursor xkbcommon)
run workspace-settings -Wno-unused-function tests/workspace_profiles_settings_test.c $(find native -maxdepth 1 -name '*.c' ! -name host.c | sort) $clip_sources clipboard/native/panel.c $img $json $(pkg-config --cflags --libs wayland-client wayland-cursor xkbcommon)
run typography-settings -Wno-unused-function tests/typography_settings_ui_test.c $(find native -maxdepth 1 -name '*.c' ! -name host.c | sort) $clip_sources clipboard/native/panel.c $img $json $(pkg-config --cflags --libs wayland-client wayland-cursor xkbcommon)
run clock-settings -Wno-unused-function tests/clock_settings_ui_test.c $(find native -maxdepth 1 -name '*.c' ! -name host.c | sort) $clip_sources clipboard/native/panel.c $img $json $(pkg-config --cflags --libs wayland-client wayland-cursor xkbcommon)
run resources-ui -Wno-unused-function tests/resource_widget_ui_test.c $(find native -maxdepth 1 -name '*.c' ! -name host.c | sort) $clip_sources clipboard/native/panel.c $img $json $(pkg-config --cflags --libs wayland-client wayland-cursor xkbcommon)
run desktop-output-lifecycle -Wno-unused-function tests/desktop_output_lifecycle_test.c $(find native -maxdepth 1 -name '*.c' ! -name host.c | sort) $clip_sources clipboard/native/panel.c $img $json $(pkg-config --cflags --libs wayland-client wayland-cursor xkbcommon)
run weather-settings -Wno-unused-function tests/weather_settings_ui_test.c $(find native -maxdepth 1 -name '*.c' ! -name host.c | sort) $clip_sources clipboard/native/panel.c $img $json $(pkg-config --cflags --libs wayland-client wayland-cursor xkbcommon)
lib="$work/policy.a"
if [ "${1:-}" = --session ]; then
    # These three tests require a disposable private named bus, never the
    # person's desktop session. Restricted sandboxes may deny bind().
    "$CC" $flags tests/media_widget_bus_test.c native/media_widget.c native/media_art.c $img "$lib" $libs -o "$work/media-bus"
    env -u DBUS_SESSION_BUS_ADDRESS timeout 10 dbus-run-session -- "$work/media-bus"
    "$CC" $flags tests/control_center_bus_test.c native/control_center.c native/audio_mixer.c native/connections.c $gio $json "$lib" $libs -o "$work/cc-bus"
    env -u DBUS_SESSION_BUS_ADDRESS timeout 10 dbus-run-session -- "$work/cc-bus"
    "$CC" $flags tests/notifications_session_test.c native/notifications_bus.c $gio "$lib" $libs -o "$work/notice-session"
    env -u DBUS_SESSION_BUS_ADDRESS timeout 10 dbus-run-session -- "$work/notice-session" --isolated-session
fi
# The headless workflow leaves the exact built daemon in one of these paths.
# Socket transport is intentionally exercised only in the isolated CI runtime;
# developers can also invoke mock_palette_wallpaper.py with their own build.
if [ "${WORKSPACE:-}" = "$root" ]; then
    case "${DISTRO:-}" in
        arch) daemon="$root/sangui" ;;
        ubuntu|fedora) daemon="$HOME/.local/bin/sangui" ;;
        *) daemon='' ;;
    esac
    if [ -n "$daemon" ]; then
        sh tests/blood_cli_fixtures.sh "$daemon"
        python3 tests/media_widget_integration.py "$daemon"
        python3 tests/app_theme_export.py "$daemon"
        SANGUI_TEST_SOCKET=1 python3 tests/local_runner.py "$daemon"
        python3 tests/mock_palette_wallpaper.py "$daemon"
        python3 tests/mock_desktop_widgets.py "$daemon"
        python3 tests/mock_desktop_grid.py "$daemon"
        python3 tests/mock_desktop_runtime.py "$daemon"
        python3 tests/mock_weather_input.py "$daemon"
        python3 tests/weather_panel.py "$daemon"
        python3 tests/clock_format_native.py "$daemon"
        python3 tests/mock_clock_seconds.py "$daemon"
        sh tests/motion_native.sh
        python3 tests/mock_agenda_input.py "$daemon"
        python3 -S tests/mock_wallpaper_gallery.py "$daemon"
        python3 tests/agenda_preview.py "$daemon"
        python3 tests/designer_scroll.py "$daemon"
        python3 tests/mock_agent_window.py "$daemon"
        python3 tests/agent_hub.py "$daemon"
        if [ "${DISTRO:-}" = ubuntu ]; then command -v ffmpeg >/dev/null; fi
        python3 tests/profile_avatar_wait.py "$daemon"
    fi
fi

# Verify opaque lock surfaces, output identity/focus and hotplug with fixture-only authentication.
python3 lockscreen/tests/multi_output_protocol.py "$(command -v blood)"
python3 lockscreen/tests/idle_protocol.py "$(command -v blood)"
