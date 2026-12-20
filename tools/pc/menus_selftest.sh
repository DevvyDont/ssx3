#!/bin/bash
# menus_selftest.sh: the menus filter's self-test (round C2; docs/port/CONTROLS.md 3, 12). It builds
# pc/controls/menus.c and pc/controls/menutest.c alone (no SDL, no game, no disc) and runs it: the held-across-switch
# idle (either way, twice, analog, the sticks never), the menu line in menu context only, classic = 1, the ports.
#
#   tools/pc/menus_selftest.sh [--out DIR]
#
# Exit status: the test's (0 when every check passed).
set -e
. "$(dirname "$0")/env.sh"      # FORK (tools/pc/env.sh)
FORK=${SSX3_FORK:-$FORK}
OUT=/tmp/ssx3_menus_selftest
while [ $# -gt 0 ]; do
    case $1 in
        --out) OUT=$2; shift 2;;
        *) echo "usage: $0 [--out DIR]" >&2; exit 2;;
    esac
done
mkdir -p "$OUT"
clang -m32 -O1 -g -Wall -Wextra -Wno-unused-parameter -std=gnu11 -DPC_MENUS_SELFTEST_MAIN \
    "$FORK/pc/controls/menus.c" "$FORK/pc/controls/menutest.c" -o "$OUT/menus_selftest"
"$OUT/menus_selftest"
