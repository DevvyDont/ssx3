#!/bin/bash
# net_selftest.sh: the online session's self-test (docs/online/SESSION.md section 6.1). It builds
# pc/net/{protocol,transport,session,nettest}.cpp and host/plat/udp.c alone (no game code, no disc) and runs it on
# loopback UDP.
#
#   tools/pc/net_selftest.sh [--win32] [--out DIR] [-- ARGS...]
#
# ARGS go to the test: [ticks] [sim...] (each sim an SSX3_NET_SIM string, "" for none, ",hitch=MS" a client stall),
# or --serve [host:]port ticks / --join host:port ticks (one role per process), or (round N3A) --fuzz SECONDS,
# --gen-key FILE, --issue-token SPEC (docs/online/TOKENS.md). Without ARGS: 1200 ticks over none,
# lat 50 / 100 / 150 with jitter 10 and loss 2, and a 300 ms hitch. --win32 builds the Windows exe with llvm-mingw
# (tools/pc/fetch_deps.sh) and runs it through WSL's interop. Exit status: the test's (0 when every check passed).
set -e
. "$(dirname "$0")/env.sh"      # FORK, WS, DEPS, HARNESS, iso_path (tools/pc/env.sh)
FORK=${SSX3_FORK:-$FORK}     # the checkout to test (default: this one)
OUT=/tmp/ssx3_net_selftest
WIN=0
while [ $# -gt 0 ]; do
    case $1 in
        --win32) WIN=1; shift;;
        --out) OUT=$2; shift 2;;
        --) shift; break;;
        *) echo "usage: $0 [--win32] [--out DIR] [-- ARGS...]" >&2; exit 2;;
    esac
done
mkdir -p "$OUT"
OUT=$(cd "$OUT" && pwd)
SRC="$FORK/pc/net/protocol.cpp $FORK/pc/net/transport.cpp $FORK/pc/net/session.cpp $FORK/pc/net/nettest.cpp"
SRC="$SRC $FORK/pc/net/secure.cpp $FORK/pc/net/sectest.cpp $FORK/pc/net/inputlog.cpp"     # (round L4: inputlog)
# -msse2 -mfpmath=sse as the host build compiles pc/: x87 excess precision changes the quantisation
FLAGS="-O1 -g -Wall -Wextra -Wno-unused-parameter -std=gnu++98 -msse2 -mfpmath=sse -DPC_NET_SELFTEST_MAIN"
# round N3A: Monocypher (tools/pc/fetch_deps.sh) at -O2, as host_build.py compiles it; without it the secure tests
# are skipped (each says SKIPPED and the summary counts them; a clone outside the workspace: set SSX3_DEPS).
# SAN=1: an AddressSanitizer + UndefinedBehaviorSanitizer build (Linux).
MONO=$DEPS/monocypher/src
MFLAGS=""
[ -f "$MONO/monocypher.c" ] && MFLAGS="-isystem $MONO -DHOST_MONOCYPHER=1"
SANF=""
[ "${SAN:-0}" = 1 ] && SANF="-fsanitize=address,undefined -fno-omit-frame-pointer -fno-sanitize-recover=undefined"
cd "$OUT"                       # (the secure tests write and remove two small files in the current directory)
if [ $WIN = 0 ]; then
    clang -m32 -c -O1 -g -Wall $SANF "$FORK/host/plat/udp.c" -o "$OUT/udp.o"
    MOBJ=""
    if [ -n "$MFLAGS" ]; then
        clang -m32 -c -O2 -g $SANF "$MONO/monocypher.c" -o "$OUT/monocypher.o"
        MOBJ="$OUT/monocypher.o"
    fi
    clang++ -m32 $FLAGS $MFLAGS $SANF $SRC "$OUT/udp.o" $MOBJ -o "$OUT/net_selftest"
    set +e
    "$OUT/net_selftest" "$@"
else
    M=$DEPS/llvm-mingw/bin
    "$M/i686-w64-mingw32-clang" -c -O1 -g -Wall "$FORK/host/plat/udp.c" -o "$OUT/udpw.o"
    MOBJ=""
    if [ -n "$MFLAGS" ]; then
        "$M/i686-w64-mingw32-clang" -c -O2 -g "$MONO/monocypher.c" -o "$OUT/monocypherw.o"
        MOBJ="$OUT/monocypherw.o"
    fi
    # a new name each build: Windows can run a stale image of an exe rebuilt at the same path (SESSION.md section 6.3)
    EXE="$OUT/net_selftest_$(date +%s).exe"
    "$M/i686-w64-mingw32-clang++" -static $FLAGS $MFLAGS $SRC "$OUT/udpw.o" $MOBJ -lws2_32 -lbcrypt -o "$EXE"
    set +e
    "$EXE" "$@"
fi
