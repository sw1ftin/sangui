#!/bin/sh
set -eu
if [ "$#" -ne 1 ]; then
    echo 'Usage: tests/blood_cli_fixtures.sh /path/to/sangui' >&2
    exit 2
fi
binary=$(realpath "$1")
[ -f "$binary" ] && [ -x "$binary" ]
root=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
cd "$root/tests/cli-fixtures"
SANGUI_TEST_BINARY="$binary" BLOOD_NO_VERDICT_CACHE=1 blood test --engine native --timeout 120
