#!/bin/bash
# punchguard_selftest.sh: the punch guard's self-test (round C4; docs/port/CONTROLS.md 5, 10). It builds the rules'
# pure function (pc/controls/punchguard.c with PC_PUNCHGUARD_PURE) and pc/controls/pgtest.c alone (no game, no SDL, no
# settings, no disc) and runs it: scripted rider states, Cross and attack values per line through every rule (a
# roll-off holding L1, a landing holding grabs, a rail exit with a press at 40 / 60 ms, a jump edge with a press at
# 90 / 110 ms, the landing window, L1 then Cross within 50 ms, a tap shorter than the prewind window, menus, no rider,
# the windows at 0, the guard off).
#
#   tools/pc/punchguard_selftest.sh [--win32] [--out DIR] [-v]
#
# --win32 builds the Windows exe with llvm-mingw (tools/pc/fetch_deps.sh) and runs it through WSL's interop. -v prints
# each case's trace (the guard's decisions). Exit status: the test's (0 when every check passed).
set -e
. "$(dirname "$0")/env.sh"      # FORK, WS, DEPS, HARNESS, iso_path (tools/pc/env.sh)
OUT=/tmp/ssx3_punchguard_selftest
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
SRC="$FORK/pc/controls/punchguard.c $FORK/pc/controls/pgtest.c"
# -msse2 -mfpmath=sse as the host build compiles pc/
FLAGS="-O1 -g -Wall -Wextra -std=gnu11 -msse2 -mfpmath=sse -DPC_PUNCHGUARD_PURE -DPC_PUNCHGUARD_SELFTEST_MAIN"
if [ $WIN = 0 ]; then
    clang -m32 $FLAGS $SRC -o "$OUT/punchguard_selftest"
    set +e
    "$OUT/punchguard_selftest" $ARGS
else
    M=$DEPS/llvm-mingw/bin
    EXE="$OUT/punchguard_selftest_$(date +%s).exe"     # a new name each build (a stale image: SESSION.md 6.3)
    "$M/i686-w64-mingw32-clang" -static $FLAGS $SRC -o "$EXE"
    set +e
    "$EXE" $ARGS
fi
