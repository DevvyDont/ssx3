#!/usr/bin/env bash
# Round LC1 (notes/launcher/DESIGN.md 4.5, 7.3): the online sign-in and Play on Windows, driven from WSL, against the
# hub's own service on WSL's loopback (tools/online/hub_stub.py --auto-approve: the device flow without a browser page
# or Discord), which Windows reaches through WSL's localhost. Hidden, in a scratch install of %TEMP% with APPDATA,
# LOCALAPPDATA and the save folder pointed at scratch folders: the sign-in is kept in a Credential Manager entry of that
# folder's own name (never the player's), deleted at the end; the game is the stand-in.
#
#   launcher/tests/windows/signin.sh PUBLISH STANDIN [SHOTS]     (PUBLISH: a test build: no origin compiled in, or
#                                                                 SSX3PLUS_TEST_KEYS)
#   GUARD=SCRIPT  run before every start; not exit 0: stop;  TEST_ROOT=DIR  the scratch folder's parent
#
#   1. Signed out: no sign-in; Home rendered.
#   2. Sign in asked for by Play (--sign-in --then-play): the code, signed in, the game started by itself; "Don't ask
#      again" (launcher.ini's ask_sign_in=0) is forgotten.
#   3. The next start checks the stored sign-in with the hub.
#   4. The hub ended it: the next start says so, not signed in.
#   5. A sign-in declined: why, and the game isn't started.
#   6. Signed in, then the hub away: still signed in, "can't reach"; the hub back: found by itself within a minute;
#      signed out and the hub away: Home rendered.
#   7. Sign out; no Credential Manager entry is left.
set -uo pipefail
PUBLISH=$(realpath "$1"); STANDIN=$(realpath "$2"); SHOTS=${3:+$(realpath -m "$3")}
FORK=$(cd "$(dirname "${BASH_SOURCE[0]}")/../../.." && pwd)
ID=0.8.0-alpha+3f2a91c0
CONV=4e6e217ebe42cc1f0c879ff0b97fdb077fbf51cd1d77a8c6536b88905d056b9b
fails=0
ok() { echo "PASS $*"; }
bad() { echo "FAIL $*"; fails=$((fails + 1)); }
[ -e /proc/sys/fs/binfmt_misc/WSLInterop ] || { echo "signin: no WSL interop" >&2; exit 2; }
guard() { [ -z "${GUARD:-}" ] || "$GUARD" >/dev/null 2>&1 || { echo "signin: GUARD says stop" >&2; exit 3; }; }
guard
cd /tmp
WTEMP=$(cmd.exe /c echo %TEMP% 2>/dev/null | tr -d '\r')
W=$(wslpath "${TEST_ROOT:-$WTEMP}")/ssx3plus-lc1-$$
win() { wslpath -w "$1"; }
mkdir -p "$W/app" "$W/local" "$W/save" "$W/i/launcher" "$W/i/game/$ID"
[ -n "$SHOTS" ] || SHOTS=$W/shots
mkdir -p "$SHOTS"
STUB=
stub_up() {     # stub_up [ARGS...]: the hub on $PORT (it runs no race); its state kept in $W/hub.json
    : > "$W/stub.ctl"
    python3 "$FORK/tools/online/hub_stub.py" --port "$PORT" --exe /bin/true --runs "$W/hubruns" --ctl "$W/stub.ctl" \
        --state "$W/hub.json" --device-interval 1 "$@" > "$W/stub.log" 2>&1 &
    STUB=$!
    for _ in $(seq 100); do
        python3 -c "import sys, urllib.request; urllib.request.urlopen(urllib.request.Request('http://127.0.0.1:$PORT/v1/status', headers={'X-SSX3-Build': '$ID'}))" \
            2>/dev/null && return 0
        sleep 0.1
    done
    echo "signin: the hub did not start: $(tail -3 "$W/stub.log")" >&2; exit 2
}
stub_down() { [ -n "$STUB" ] && { kill "$STUB" 2>/dev/null; wait "$STUB" 2>/dev/null; STUB=; }; }
cred() {        # how many Credential Manager entries of the scratch save folder there are (its own name only)
    (cd /mnt/c && cmd.exe /d /c "cmdkey /list:\"$TARGET\"" 2>/dev/null | tr -d '\r' | grep -c "Target: .*$TARGET")
}
trap 'stub_down; [ "$(cred)" = 0 ] || (cd /mnt/c && cmd.exe /d /c "cmdkey /delete:\"$TARGET\"" >/dev/null 2>&1)' EXIT
PORT=$(python3 -c 'import socket; s = socket.socket(); s.bind(("127.0.0.1", 0)); print(s.getsockname()[1])')
# the entry's name: SignInNames.Target (hubstore.cpp's FNV-1a of the save folder)
TARGET=$(python3 - "$(win "$W/save")" <<'PY'
import sys
h = 14695981039346656037
for x in sys.argv[1].rstrip("\\/").encode():
    c = 92 if x == 47 else (x + 32 if 65 <= x <= 90 else x)
    h = ((h ^ c) * 1099511628211) & (2**64 - 1)
print("SSX3+ online sign-in %016x" % h)
PY
)
cp -r "$PUBLISH"/. "$W/i/"; cp "$STANDIN" "$W/i/game/$ID/ssx3.exe"
printf '# the tests fixture\nchannel=alpha\nseq=12\ngame=%s\nlauncher=1.0.0\n' "$ID" > "$W/i/launcher/state.txt"
printf 'id=%s\nlabel=ALPHA 0.8.0 (3f2a91c0)\nconverter=%s\n' "$ID" "$CONV" > "$W/i/game/$ID/release.txt"
export APPDATA=$(win "$W/app") LOCALAPPDATA=$(win "$W/local") SSX3_SAVE_DIR=$(win "$W/save") SSX3PLUS_TEST=1
export SSX3PLUS_ORIGIN=http://127.0.0.1:$PORT SSX3_STANDIN_MS=1500 SSX3_STANDIN_OUT=$(win "$W/standin.txt")
export WSLENV=APPDATA/w:LOCALAPPDATA/w:SSX3_SAVE_DIR/w:SSX3PLUS_TEST/w:SSX3PLUS_ORIGIN/w:SSX3_STANDIN_MS/w:SSX3_STANDIN_OUT/w
. "$FORK/launcher/tests/windows/nopads.sh"      # no controller of this PC is opened
LOGS=$W/local/SSX3/logs INI=$W/app/SSX3/launcher/launcher.ini
n=0
launch() {      # launch NAME ARGS...: the launcher, hidden, until it ends (90 s at most); its log is $LAST
    guard
    local name=$1 before; shift; before=$(ls "$LOGS" 2>/dev/null)
    (cd "$W" && timeout 90 "$W/i/SSX3Plus.exe" --background --no-auto "$@" < /dev/null > /dev/null 2>&1); RC=$?
    LAST=$LOGS/$(comm -13 <(echo "$before" | sort) <(ls "$LOGS" | sort) | grep '^launcher-' | head -1)
    n=$((n + 1)); cp "$LAST" "$SHOTS/signin_$n-$name.log"
}
has() { grep -qF -- "$1" "$LAST"; }
said() { grep -E 'sign-in|play: (started|the game ended)|online status|settings' "$LAST" | cut -c14- | tail -7 | tr '\n' ';'; }

stub_up --auto-approve 1
launch out --shot "$(win "$SHOTS/win_10_signed_out.png")" --exit
has "sign-in: none" && has "online status: Open" && ok "1: signed out, SSX 3 Online open" || bad "1: $(said)"

mkdir -p "$(dirname "$INI")"; printf 'check_updates=1\nwhile_playing=tray\nask_sign_in=0\n' > "$INI"
rm -f "$W/standin.txt"
launch play --sign-in --then-play --exit-after-game --shot "$(win "$SHOTS/win_11_after_the_game.png")"
if has "the player chose Sign in (at Play)" && has "signed in for Play: the game starts" && has "play: started game" \
   && has "play: the game ended: Normal" && [ -s "$W/standin.txt" ] && [ "$(cred)" = 1 ]; then
    ok "2a: signed in from Play, then the game started by itself; the sign-in kept in Credential Manager"
else bad "2a: rc $RC cred $(cred): $(said)"; fi
! grep -q '^ask_sign_in' "$INI" && has "ask_sign_in=1" && ok "2b: \"Don't ask again\" forgotten by the sign-in" \
    || bad "2b: $(tr '\r\n' ' ' < "$INI")"

launch again --shot "$(win "$SHOTS/win_12_signed_in.png")" --exit --shot-after 2000
has "sign-in: one stored" && has "sign-in: renewed" && ok "3: the next start renewed the stored sign-in" || bad "3: $(said)"

echo "revoke all" > "$W/stub.ctl"; sleep 2
launch ended --hold 4000
has "forgotten" && [ "$(cred)" = 0 ] && ok "4a: the hub ended the sign-in: forgotten at the start" || bad "4a: $(said)"
launch ended2 --shot "$(win "$SHOTS/win_13_ended.png")" --exit
has "sign-in: none" && ok "4b: not signed in" || bad "4b: $(said)"

# declined: the page the launcher opens goes to a stand-in browser, whose report has the code for the hub's "deny"
stub_down; stub_up
cp "$STANDIN" "$W/browser.exe"; rm -f "$W/page.txt"
( for _ in $(seq 300); do
      code=$(sed -n 's/^arg1=.*code=//p' "$W/page.txt" 2>/dev/null | tr -d '\r')
      [ -n "$code" ] && { sleep 1; echo "deny $code" > "$W/stub.ctl"; exit 0; }
      sleep 0.1
  done ) & DENY=$!
SSX3PLUS_TEST_BROWSER=$(win "$W/browser.exe") SSX3_STANDIN_ARG1=1 SSX3_STANDIN_OUT=$(win "$W/page.txt") \
    WSLENV=$WSLENV:SSX3PLUS_TEST_BROWSER/w:SSX3_STANDIN_ARG1/w \
    launch declined --sign-in --then-play --shot "$(win "$SHOTS/win_14_declined.png")"
wait $DENY
has "test: --sign-in ended: SignedOut" && ! has "play: started" \
    && ok "5: declined: $(grep -o 'ended: SignedOut.*' "$LAST" | tr -d '\r'); the game not started" || bad "5: $(said)"
stub_down; stub_up --auto-approve 1
launch signin --sign-in
stub_down
launch away --shot "$(win "$SHOTS/win_15_signed_in_hub_away.png")" --exit --shot-after 9000
has "online status: Unreachable" && [ "$(cred)" = 1 ] && ok "6a: the hub away: the sign-in kept" || bad "6a: $(said)"
# the hub back while the launcher is open: found within a minute by itself, and the stored sign-in checked then
launch back --hold 78000 & LP=$!
sleep 8; stub_up --auto-approve 1; wait $LP
LAST=$(ls -t "$LOGS"/launcher-*.log | head -1); n=$((n + 1))
[ "$(grep -o 'online status: Open\|online status: Unreachable\|sign-in: renewed' "$LAST" | tr '\n' ',')" \
    = "online status: Unreachable,online status: Open,sign-in: renewed," ] \
    && ok "6c: the hub back: online and the sign-in checked, without a restart" || bad "6c: $(said)"
launch signout --sign-out
has "test: --sign-out ended (the hub said 200)" && [ "$(cred)" = 0 ] && ok "7: signed out; no entry left" || bad "7: $(said)"
stub_down
launch away2 --shot "$(win "$SHOTS/win_16_signed_out_hub_away.png")" --exit --shot-after 9000
has "online status: Unreachable" && ok "6b: signed out and the hub away" || bad "6b: $(said)"

cat "$LOGS"/launcher-*.log | grep -qE '[BCDFGHJKLMNPQRSTVWXZ]{4}-[BCDFGHJKLMNPQRSTVWXZ]{4}|rt_[A-Za-z0-9_-]{8}' \
    && bad "8: a code or token in a log" || ok "8: no code or token in the launcher's logs"
[ "$SHOTS" = "$W/shots" ] || rm -rf -- "${W:?}"
echo "signin: $fails failed"
[ $fails = 0 ]
