#!/bin/sh
# No Wayland session, microphone, codecs, or actual recorder required.
set -eu
root=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
cd "$root"
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT HUP INT TERM
cc=${CC:-cc}
"$cc" -std=c17 -Wall -Wextra -Werror tests/recording_backend_fake.c -o "$work/wf-recorder"
"$cc" -std=c17 -Wall -Wextra -Werror tests/recording_backend_test.c native/recording_backend.c -o "$work/test"
"$work/test" "$work"

"$cc" -std=c17 -Wall -Wextra -Werror tests/recording_pidfd_fallback_test.c -o "$work/pidfd-test"
"$work/pidfd-test"
