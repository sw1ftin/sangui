#!/bin/sh
# Optional development test: official libpolkit-agent linkage, no registered agent.
set -eu
root=$(CDPATH= cd -- "$(dirname -- "$0")/../.." && pwd)
cd "$root"
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT HUP INT TERM
if [ -z "${POLKIT_CFLAGS:-}" ] || [ -z "${POLKIT_LIBS:-}" ]; then
    pkg-config --exists polkit-agent-1 gio-2.0 || { echo 'Optional Polkit development headers required' >&2; exit 2; }
    POLKIT_CFLAGS=$(pkg-config --cflags polkit-agent-1 gio-2.0)
    POLKIT_LIBS=$(pkg-config --libs polkit-agent-1 gio-2.0)
fi
sh tests/build_blood_test_abi.sh "$work/policy.a" "$root/src/polkit/agent_policy.blood"
# Production object has no fixture entry point or auth/registration capability.
${CC:-cc} -std=c17 -Wall -Wextra -Werror ${POLKIT_EXTRA_CFLAGS:-} $POLKIT_CFLAGS -c polkit-agent/native/listener.c -o "$work/listener.o"
if nm "$work/listener.o" | grep -Eq 'sangui_polkit_fixture_|polkit_agent_listener_register|polkit_agent_session_(new|initiate|response)'; then
    echo 'Unexpected native authentication or fixture capability in production object' >&2; exit 1
fi
${CC:-cc} -std=c17 -Wall -Wextra -Werror ${POLKIT_EXTRA_CFLAGS:-} -DSANGUI_POLKIT_TEST $POLKIT_CFLAGS polkit-agent/native/listener.c polkit-agent/tests/listener_test.c "$work/policy.a" $POLKIT_LIBS -lm -pthread -ldl -o "$work/listener-test"
G_DEBUG=fatal-warnings "$work/listener-test"

if [ -z "${POLKIT_SYSTEMD_CFLAGS:-}" ] && [ -z "${POLKIT_SYSTEMD_LIBS:-}" ]; then
    pkg-config --exists libsystemd || { echo 'Optional logind development headers required' >&2; exit 2; }
    POLKIT_SYSTEMD_CFLAGS=$(pkg-config --cflags libsystemd)
    POLKIT_SYSTEMD_LIBS=$(pkg-config --libs libsystemd)
fi
${CC:-cc} -std=c17 -Wall -Wextra -Werror ${POLKIT_EXTRA_CFLAGS:-} -DSANGUI_POLKIT_TEST ${POLKIT_SYSTEMD_CFLAGS:-} polkit-agent/native/session_guard.c polkit-agent/tests/session_guard_test.c $POLKIT_SYSTEMD_LIBS -o "$work/session-guard-test"
"$work/session-guard-test"
