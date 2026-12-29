#!/bin/bash
# hw_selftest.sh: the PS2 hardware registers' self-test (round NOFAULT; docs/port/WIN32.md, "Hardware registers"):
# host/plat/hwmap.c, eedevices.c and hwtest.c alone, no game and no disc.
#
#   tools/pc/hw_selftest.sh [--wine] [--out DIR]
#
# A development build: the same accesses by calls and at the PS2 addresses under the watch give the same values, the
# watch counts every one of the latter (as many single steps as faults, not 0) and none of the former. A release build
# (SSX3_RELEASE_BUILD) has no watch: the calls give the same, and one write at a register's address ends the process,
# with the register named (Linux; on Windows wincrash.c, not in this test, writes the report). --wine: the Windows
# build, under Wine. Exit status 0: every line passed.
set -u
. "$(dirname "$0")/env.sh"      # FORK, DEPS (tools/pc/env.sh)
OUT=${TMPDIR:-/tmp}/ssx3_hw_selftest WIN=0
while [ $# -gt 0 ]; do
    case $1 in
        --wine) WIN=1; shift;;
        --out) OUT=$2; shift 2;;
        *) echo "usage: $0 [--wine] [--out DIR]" >&2; exit 2;;
    esac
done
mkdir -p "$OUT" && OUT=$(cd "$OUT" && pwd)
cd "$FORK/host/plat" || exit 2
SRC="hwmap.c eedevices.c hwtest.c" FLAGS="-O2 -std=gnu11 -Wall -Wextra -DHW_SELFTEST_MAIN"
if [ $WIN = 1 ]; then
    CC="$DEPS/llvm-mingw/bin/i686-w64-mingw32-clang -static" X=.exe RUN="timeout 60 wine"
    export WINEDEBUG=-all WINEDLLOVERRIDES=winedbg.exe=d    # (no crash window)
else
    CC="clang -m32" X="" RUN=""
fi
$CC $FLAGS $SRC -o "$OUT/dev$X" && $CC $FLAGS -DSSX3_RELEASE_BUILD $SRC -o "$OUT/rel$X" || exit 1
bad=0
pass() { if [ "$2" = 1 ]; then echo "PASS $1"; else echo "FAIL $1"; bad=1; fi; }
run() { log=$($RUN "$OUT/$1$X" "${@:2}" 2>&1 | tr -d '\r'); }
run dev calls
calls=$(grep " values:" <<< "$log")
grep -q "watched accesses: 0 faults, 0 single steps$" <<< "$log"; pass "the calls fault nowhere" $((!$?))
run dev watched
f=$(sed -n 's/^\[hw\] watched accesses: \([0-9]*\) faults, \([0-9]*\) single steps.*/\1 \2/p' <<< "$log" | head -1)
same() { [ -n "$calls" ] && [ "$calls" = "$(grep " values:" <<< "$log")" ]; }
same; pass "calls and watched accesses give the same values" $((!$?))
[ -n "$f" ] && [ "${f% *}" -gt 0 ] && [ "${f% *}" = "${f#* }" ]; pass "the watch counted them ($f)" $((!$?))
export SSX3_HW_WATCH=0
run dev touch 10000810
! grep -q "went through" <<< "$log"; pass "the watch off: a write to T1_MODE ends the process" $((!$?))
unset SSX3_HW_WATCH
run rel calls
same && ! grep -q "watched" <<< "$log"; pass "a release: the calls, no watch" $((!$?))
run rel touch 10000810
! grep -q "went through" <<< "$log"; pass "a release: a write to T1_MODE ends the process" $((!$?))
if [ $WIN = 0 ]; then
    grep -q "register 0x10000810 T1_MODE" <<< "$log"; pass "its report names the register" $((!$?))
fi
exit $bad
