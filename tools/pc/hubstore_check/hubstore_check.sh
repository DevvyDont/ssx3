#!/usr/bin/env bash
# Round LT (docs/port/ANTIVIRUS.md 4, docs/online/HUB.md 16): pc/hub/hubstore.cpp's stored sign-in, checked by
# hubstore_check.cpp in a scratch save folder (SSX3_SAVE_DIR): nothing stored at first, an earlier version's file
# removed unread (Windows), stored and read back, another service's refused, another save folder's apart, kept across
# processes, forgotten, the token never logged.
#
#   tools/pc/hubstore_check/hubstore_check.sh linux     the Linux build (the 0600 file)
#   tools/pc/hubstore_check/hubstore_check.sh windows   llvm-mingw i686 (as the game), run on Windows from WSL in a
#                                                       scratch folder of %TEMP%: Credential Manager, the target name
#                                                       of that scratch save folder only (deleted at the end)
set -euo pipefail
HERE=$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)
. "$HERE/../env.sh"                   # FORK, DEPS
OUT=$(mktemp -d "${TMPDIR:-/tmp}/hubstore_check.XXXXXX")
trap 'rm -rf -- "${OUT:?}"' EXIT
TOK=tok_$(head -c 24 /dev/urandom | base64 | tr '+/' '-_' | tr -d '=\n')   # made up for this run
SVC=hub.invalid:7000
SRC=("$HERE/hubstore_check.cpp" "$FORK/pc/hub/hubstore.cpp")

case ${1:-} in
linux)
    cc -O1 -Wall -Werror -c -o "$OUT/savefs.o" "$FORK/host/plat/savefs.c"
    c++ -O1 -Wall -Werror -o "$OUT/hubstore_check" "${SRC[@]}" "$OUT/savefs.o" -lpthread
    rc=0
    for step in "store A" "other B" "reload A"; do
        set -- $step
        echo "== $1 (save folder $2)"
        SSX3_SAVE_DIR=$OUT/$2 "$OUT/hubstore_check" "$1" "$TOK" "$SVC" 2> "$OUT/$1.log" || rc=1
    done
    ;;
windows)
    [ -e /proc/sys/fs/binfmt_misc/WSLInterop ] || { echo "hubstore_check: no WSL interop" >&2; exit 2; }
    B=$DEPS/llvm-mingw/bin
    "$B/i686-w64-mingw32-clang" -O1 -Wall -Werror -c -o "$OUT/savefs.o" "$FORK/host/plat/savefs.c"
    "$B/i686-w64-mingw32-clang++" -O1 -Wall -Werror -o "$OUT/hubstore_check.exe" "${SRC[@]}" "$OUT/savefs.o" \
        -static -ladvapi32 -lole32 -lshell32 -lpthread
    WT=$(cd /tmp && cmd.exe /c echo %TEMP% 2>/dev/null | tr -d '\r')
    W=$(wslpath "$WT")/ssx3-hubstore-$(date +%s)-$$
    mkdir -p "$W"
    cp "$OUT/hubstore_check.exe" "$W/"
    run() { SSX3_SAVE_DIR=$(wslpath -w "$W/$2") WSLENV=SSX3_SAVE_DIR/w "$W/hubstore_check.exe" "$1" "$TOK" "$SVC"; }
    rc=0
    for step in "store A" "other B" "reload A"; do
        set -- $step
        echo "== $1 (save folder $2)"
        (cd "$W" && run "$1" "$2" 2> "$W/$1.log" | tr -d '\r') || rc=1
    done
    for f in A B; do (cd "$W" && run clear "$f" > /dev/null 2>&1) || true; done      # whatever failed: none left
    rm -rf -- "${W:?}"
    ;;
*) sed -n '2,/^set -euo/p' "$0" | grep '^#' >&2; exit 2 ;;
esac
echo "hubstore_check: $([ $rc = 0 ] && echo PASS || echo FAIL)"
exit $rc
