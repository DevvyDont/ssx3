#!/bin/bash
# devices_selftest.sh: the controllers core's self-test (round C5; docs/port/CONTROLS.md section 6). It builds
# pc/controls/devices.c and pc/controls/devtest.c alone (no SDL, no game, no disc) and runs it: the PS2's stick curve
# against cPS2PadDevice's formula for all 256 raw steps, Radial and the triggers against the code they replace, the
# assignment rules, duplicates, Ignored, identities and controllers.ini's round trip.
#
#   tools/pc/devices_selftest.sh [--win32] [--out DIR] [-v]
#
# --win32 builds the Windows exe with llvm-mingw (tools/pc/fetch_deps.sh) and runs it through WSL's interop. -v prints
# the model's log lines. Exit status: the test's (0 when every check passed).
set -e
. "$(dirname "$0")/env.sh"      # FORK, WS, DEPS, HARNESS, iso_path (tools/pc/env.sh)
FORK=${SSX3_FORK:-$FORK}
OUT=/tmp/ssx3_devices_selftest
WIN=0
ARGS=""
while [ $# -gt 0 ]; do
    case $1 in
        --win32) WIN=1; shift;;
        --out) OUT=$2; shift 2;;
        -v) ARGS=-v; shift;;
        *) echo "usage: $0 [--win32] [--out DIR] [-v]" >&2; exit 2;;
    esac
done
mkdir -p "$OUT"
OUT=$(cd "$OUT" && pwd)
SRC="$FORK/pc/controls/devices.c $FORK/pc/controls/devtest.c"
# -msse2 -mfpmath=sse as the host build compiles pc/ (the float results compared bit for bit)
FLAGS="-O1 -g -Wall -Wextra -Wno-unused-parameter -std=gnu11 -msse2 -mfpmath=sse -DPC_DEVICES_SELFTEST_MAIN"
if [ $WIN = 0 ]; then
    clang -m32 $FLAGS $SRC -lm -o "$OUT/devices_selftest"
    set +e
    "$OUT/devices_selftest" $ARGS
else
    M=$DEPS/llvm-mingw/bin
    EXE="$OUT/devices_selftest_$(date +%s).exe"     # a new name each build (a stale image: SESSION.md 6.3)
    "$M/i686-w64-mingw32-clang" -static $FLAGS $SRC -o "$EXE"
    set +e
    "$EXE" $ARGS
fi
