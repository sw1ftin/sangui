#!/bin/sh
# A private bus per fixture; never use the user's desktop or system bus.
set -eu
root=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
cd "$root"
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT HUP INT TERM
flags='-std=c17 -Wall -Wextra -Werror -Wno-misleading-indentation'
gio=$(pkg-config --cflags --libs gio-2.0)
for name in connections_bus_test connections_wifi_bus_test; do
    "${CC:-cc}" $flags "tests/$name.c" native/connections.c $gio -pthread -o "$work/$name"
    env -u DBUS_SESSION_BUS_ADDRESS -u DBUS_SYSTEM_BUS_ADDRESS SANGUI_PRIVATE_CONNECTION_BUS=1 timeout 30 dbus-run-session -- "$work/$name"
done
