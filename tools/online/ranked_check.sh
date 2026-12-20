#!/bin/bash
# ranked_check.sh: 0.9.0's ranked mode end to end on this PC's Linux loopback, with real headless game clients riding
# real races (round R5C; docs/online/RANKED.md, "the end-to-end ranked check"; round UR: v3, section 19, every match
# of 2 or more humans rated). One hub (tools/online/hub_stub.py as the alpha runs it: accounts and records on file,
# only EXE's build id let in, the alpha's rate limits, a race-port range, the admin socket; signed in by the device
# flow the stub approves; --ranked-queue --ranked-level 1: v2's ranked queue kept for its cases, new riders search at
# once), its race servers the real Linux ssx3_server SRV, and up to four game clients (EXE, hidden, null
# graphics and audio; SSX3_HUB_TEST steps; every slot's pad forward with a jump every 5 s: release_race.sh's ride).
# The made-up riders RkRider1-5. The cases, in this order (--cases picks some; each needs the ones before it):
#
#   qm       round UR (v3): RkRider1-3 search Quick Match (Race): one match of 3 humans + 3 AI, rated on the Race
#            ladder (no ranked queue)
#   jam      RkRider1-3 search Quick Match Big Air Jam: one match (its heats each rated), on the Freestyle ladder
#   lobby    RkRider1 creates a private lobby (the stub's --code), RkRider2 joins: their race is rated (Race)
#
#   The ranked queue's cases (v2, behind the stub's --ranked-queue):
#
#   race     RkRider1-3 search ranked Race, N matches back to back (--matches, default 5: placement): each a match of
#            3 humans + 3 AI (the early start or the 60 s fill), ridden to the finish, rated, ranks at the 5th
#   showoff  RkRider1 and RkRider2 search ranked Showoff (the Freestyle ladder): one match (a random trick event), rated
#   duo      RkRider4 and RkRider5 make a party (friend, accept, invite, accept) and search ranked Race as a duo with
#            RkRider1 alone: it must not start in --wait seconds (default 200: past the 60 s fill and the 3 min
#            unranked offer, which a group with a duo never gets); then RkRider2 searches too, with no input for its
#            first 60 s of the race (the idle rule, Q-R16): 4 humans start, rated
#   calloff  a player who quits on its loading screen's SYNCING (the go decided, its time not come: round R5C's
#            fix) is a no-show: RkRider1-3 search ranked Race; RkRider3 quits: the server logs it a no-show at the go
#            and calls the match off (2 of 3), the hub re-queues RkRider1 and 2 and gives RkRider3 its cooldown and
#            -20 RP (placed); RkRider3 searches again and is refused; RkRider4 searches: RkRider1, 2 and 4 ride a rated
#            match (the clients past an abort at the barrier: no crash at the go)
#   noshow   RkRider1, 2, 4 and 5 search, an idle rider online (signed in, its event stream open: so the early start
#            waits and the fill takes all 4, past every window: --fill); RkRider1 quits on SYNCING: the match runs
#            with 3, rated; RkRider1 a no-show (-20 RP once placed, its cooldown), no human in the others' XP
#
# Then tools/online/ranked_audit.py checks the records (every rating against ranked_sim.py, every XP line against the
# table, the levels, the no-show's penalty), and the public reads agree with them (GET /v1/ranked/race|freestyle, each
# rider's /v1/riders/NAME/profile ranks and level).
#
#   tools/online/ranked_check.sh --exe EXE --server SRV --out DIR [--port P] [--matches N] [--wait S] [--keep]
#                                [--cases qm,jam,lobby,race,showoff,duo,calloff,noshow] [--fill S]
#
# --keep: DIR of an earlier run is kept (the hub's accounts and records, the clients' saves): the cases given run on
# (e.g. the later cases after a failed one's fix); without it DIR starts empty. Give --keep the earlier run's --port
# (hub.log's "hub_stub: http://127.0.0.1:PORT/v1"): a client's stored sign-in is for one hub address; on another port
# each client signs in as a new account with no name (round P94). --fill: the hub's --ai-fill (default
# 66, the alpha's is 60): 4 searchers who start a few seconds apart are all past the windows' widening (60 s) at the
# fill, so noshow's 4 make one match; at 60 the fill took the 3 inside each other's windows (RANKED.md 18).
# EXE: a host_build.py Linux ssx3_host; SRV: a host_build.py --target server ssx3_server; both of 0.9.0 or later
# (before tools/pc/VERSION says 0.9.0, build both with --build-id 0.9.0-alpha.dev+<fork8>: an id whose build metadata
# is 8 hex digits, as a release's; the stub reads an exe's ids by that form). DIR: the results, outside the repos
# (logs, the records file, the race servers' folders: their input logs; no disc data). The disc: SSX3_ISO, else the
# path in tools/.harness/iso_path. Linux only; at most 4 game clients and 1 race server at a time; only this script's
# own processes, stopped by PID. About 80 minutes for every case (qm, jam and lobby: 25). Exits 1 when a check fails.
set -u
. "$(dirname "$0")/../pc/env.sh"   # FORK, WS, HARNESS, iso_path (tools/pc/env.sh)
F="$FORK/tools/online"
EXE= SRV= OUT= PORT= CASES=qm,jam,lobby,race,showoff,duo,calloff,noshow MATCHES=5 WAIT=200 KEEP=0 FILL=66
while [ $# -gt 0 ]; do
    case $1 in
        --exe) EXE=$2; shift 2;;
        --server) SRV=$2; shift 2;;
        --out) OUT=$2; shift 2;;
        --port) PORT=$2; shift 2;;
        --cases) CASES=$2; shift 2;;
        --matches) MATCHES=$2; shift 2;;
        --wait) WAIT=$2; shift 2;;
        --keep) KEEP=1; shift;;
        --fill) FILL=$2; shift 2;;
        *) echo "ranked_check.sh: unknown option $1" >&2; exit 2;;
    esac
done
[ -x "$EXE" ] && [ -x "$SRV" ] && [ -n "$OUT" ] || {
    echo "usage: ranked_check.sh --exe EXE --server SRV --out DIR [--port P] [--cases ...] [--matches N]" >&2; exit 2; }
ISO=$(iso_path)
[ -f "$ISO" ] || { echo "ranked_check.sh: no disc (SSX3_ISO or tools/.harness/iso_path)" >&2; exit 2; }
export SSX3_ISO="$ISO"              # (the hub's race servers read it too)
ID_RE='[0-9]+\.[0-9]+\.[0-9]+(-[0-9A-Za-z.]+)?\+[0-9a-f]{8}[0-9A-Za-z.]*'
# (round RP: the exe holds other ids too, e.g. pc/hub/hubfake.cpp's replay test's 0.9.1-alpha+0f0f0f0f, so the id of
# this checkout's tools/pc/VERSION first, then any)
VER=$(grep -v '^#' "$FORK/tools/pc/VERSION" 2>/dev/null | grep -m1 . | tr -d '\r')
BID=$(grep -aoE "$ID_RE" "$EXE" | grep -v '^0\.0\.0-' | { [ -n "$VER" ] && grep -F "$VER" || cat; } | head -1)
[ -n "$BID" ] || BID=$(grep -aoE "$ID_RE" "$EXE" | grep -v '^0\.0\.0-' | head -1)
[ -n "$BID" ] && grep -aqF "$BID" "$SRV" || { echo "ranked_check.sh: EXE and SRV need one build id of the form" \
    "X.Y.Z-tag+<8 hex> (EXE's: '${BID:-none}')" >&2; exit 2; }
[ $KEEP = 1 ] || rm -rf -- "${OUT:?}"
mkdir -p "$OUT/runs" "$OUT/state"; : > "$OUT/state/stub.ctl"
OUT=$(cd "$OUT" && pwd)
FREE='import socket; s = socket.socket(); s.bind(("127.0.0.1", 0)); print(s.getsockname()[1])'
[ -n "$PORT" ] || PORT=$(python3 -c "$FREE")
HUB_URL="http://127.0.0.1:$PORT"
ride() {    # ride FILE [IDLE]: every slot forward with a jump every 5 s (7 ticks apart); IDLE ticks of nothing first
    local i=${2:-0}
    for s in 0 1 2 3 4 5; do printf '%d %d 22=1\n' $((i + s * 7)) $s
        for ((t = i + 270 + s * 7; t <= i + 30000; t += 300)); do printf '%d %d 10=1\n%d %d 10=0\n' $t $s $((t + 30)) $s
        done
    done | sort -s -n -k1,1 > "$1"
}
ride "$OUT/ride.txt"; ride "$OUT/idle.txt" 3600
HUB=
declare -A PIDS=()
cleanup() {
    for p in "${PIDS[@]}"; do kill "$p" 2>/dev/null; done
    [ -n "${IDLE:-}" ] && kill "$IDLE" 2>/dev/null
    [ -n "$HUB" ] && kill "$HUB" 2>/dev/null
    wait 2>/dev/null
}
trap cleanup EXIT
python3 "$F/hub_stub.py" --port "$PORT" --exe "$SRV" --runs "$OUT/runs/$(date +%H%M%S)" \
    --state "$OUT/state/hub_state.json" \
    --ctl "$OUT/state/stub.ctl" --admin-sock "$OUT/state/admin.sock" --crash-dir "$OUT/crash" \
    --race-ports $((PORT + 100))-$((PORT + 103)) --max-races 4 --builds "$BID" --rate 50/100 --device-rate 60 \
    --auto-approve 2 --device-interval 1 --ai-fill "$FILL" --vote 15 --member-timeout 20 --code K7M2QA \
    --ranked-queue --ranked-level 1 \
    >> "$OUT/hub.log" 2>&1 &
HUB=$!
sleep 2
client() {  # client NAME STEPS [PAD]: a game client in OUT/NAME (its save keeps the sign-in from case to case)
    local c="$OUT/$1"
    mkdir -p "$c"; [ -f "$c/settings.ini" ] || : > "$c/settings.ini"; : > "$c/ctl"
    echo "--- $(date +%T) $2" >> "$c/client.log"
    ( cd "$c" && exec env SSX3_ISO="$ISO" SSX3_HIDDEN=1 SSX3_AUDIO=null SSX3_GFX=null SSX3_MOVIES=0 \
        SSX3_INTRO_MOVIES=0 SSX3_RACE_RESULTS=10 SSX3_NET_PAD="${3:-$OUT/ride.txt}" SSX3_CTL="$c/ctl" \
        SSX3_SAVE_DIR="$c" SSX3_SETTINGS="$c/settings.ini" SSX3_CRASH_DIR="$c" SSX3_ONLINE=1 SSX3_ONLINE_HUB=http \
        SSX3_ONLINE_SERVICE="127.0.0.1:$PORT" SSX3_HUB_TEST="$2" \
        SSX3_PAD_SCRIPT="900-+6:start,+300-+6:up,+60-+6:cross" timeout -s KILL 3600 "$EXE" > /dev/null \
        2>> "$c/client.log" ) &
    PIDS[$1]=$!
}
stop() {    # stop NAME...: each client's ctl says exit; killed by PID after 30 s
    local n j
    for n in "$@"; do echo exit > "$OUT/$n/ctl"; done
    for n in "$@"; do
        for ((j = 0; j < 30; j++)); do kill -0 "${PIDS[$n]}" 2>/dev/null || break; sleep 1; done
        kill "${PIDS[$n]}" 2>/dev/null; wait "${PIDS[$n]}" 2>/dev/null; unset "PIDS[$n]"
    done
}
since() {   # since NAME: the lines of NAME's client log from its current run (after the last "---" line)
    awk '/^--- /{b=""} {b=b $0 "\n"} END{printf "%s", b}' "$OUT/$1/client.log"
}
marks() {   # marks SECONDS NAME...: waits until each client's current run logged its last step (mark), or SECONDS
    local s=$1 n ok j; shift
    for ((j = 0; j < s; j++)); do
        ok=1
        for n in "$@"; do since "$n" | grep -aq 'SSX3_HUB_TEST: mark$' || ok=0; done
        [ $ok = 1 ] && return 0
        sleep 1
    done
    return 1
}
FAIL=0
check() {   # check WHAT COMMAND...: ok / FAIL by the command's exit
    if "${@:2}" > /dev/null 2>&1; then echo "ok: $1"; else echo "FAIL: $1"; FAIL=1; fi
}
count() {   # count NAME PATTERN N: NAME's current run logged PATTERN (grep -E) at least N times
    [ "$(since "$1" | grep -acE "$2")" -ge "$3" ]
}
has() { grep -aqE "$2" "$OUT/$1"; }
quit_on_sync() {    # quit_on_sync NAME SECONDS: quits NAME on its next loading screen's SYNCING (the go decided)
    local n j
    n=$(wc -l < "$OUT/$1/client.log")
    for ((j = 0; j < $2 * 10; j++)); do
        tail -n +$((n + 1)) "$OUT/$1/client.log" | grep -aq 'loading: SYNCING: the go in' && {
            echo exit > "$OUT/$1/ctl"; return 0; }
        sleep 0.1
    done
    return 1
}
IDLE=
idle_rider() {      # idle_rider NAME: signed in by the dev sign-in, its event stream held open, nothing else
    python3 - "$HUB_URL" "$1" "$BID" "$OUT/idle_stop" <<'IDLE_PY' &
import http.client, json, os, sys, time, urllib.request
hub, name, bid, stop = sys.argv[1:5]
h = {"Content-Type": "application/json", "X-SSX3-Build": bid}
req = urllib.request.Request(hub + "/v1/auth/dev", json.dumps({"name": name}).encode(), h)
tok = json.loads(urllib.request.urlopen(req, timeout=10).read())["access"]
host, port = hub.split("//")[1].rsplit(":", 1)
while not os.path.exists(stop):
    try:
        c = http.client.HTTPConnection(host, int(port), timeout=30)
        c.request("GET", "/v1/events", headers={"Authorization": "Bearer " + tok, "X-SSX3-Build": bid})
        r = c.getresponse()
        while not os.path.exists(stop) and r.readline():
            pass
    except (OSError, http.client.HTTPException):
        time.sleep(1)
IDLE_PY
    IDLE=$!
}
on() { case ",$CASES," in *",$1,"*) return 0;; esac; return 1; }
ladder_rows() { curl -s "$HUB_URL/v1/ranked/$1" > "$OUT/ladder_$1.json"; }
RATED_RACE='race\.results: ranked race: rated'
RATED_ANY='race\.results: ranked [a-z]+: rated'  # (the trick ladder's: a client before round UR's reads its word as
                                                # race; the hub's log line names the ladder)

if on qm; then
    echo "== qm: RkRider1-3, one Quick Match race (v3: rated on the Race ladder)"
    t0=$(($(wc -l < "$OUT/hub.log") + 1))
    for i in 1 2 3; do client RkRider$i "signin,name:RkRider$i,quickmode:0,quick,raced:1,sleep:6,mark"; sleep 2; done
    marks 900 RkRider1 RkRider2 RkRider3 || echo "qm: the clients' steps did not end in time"
    stop RkRider1 RkRider2 RkRider3
    for i in 1 2 3; do check "RkRider$i: a rated Quick Match (Race)" count RkRider$i "$RATED_RACE" 1; done
    check "the hub: the Quick Match rated on the Race ladder, 3 humans" bash -c "tail -n +$t0 '$OUT/hub.log' \
        | grep -aE 'ladder race \([a-z0-9]+\): rated: ' | grep -a RkRider1 | grep -a RkRider2 | grep -aq RkRider3"
fi
if on jam; then
    echo "== jam: RkRider1-3, one Quick Match Big Air Jam (v3: each heat rated on the Freestyle ladder)"
    t0=$(($(wc -l < "$OUT/hub.log") + 1))
    for i in 1 2 3; do client RkRider$i "signin,quickmode:2.2,quick,raced:1,sleep:6,mark"; sleep 2; done
    marks 1200 RkRider1 RkRider2 RkRider3 || echo "jam: the clients' steps did not end in time"
    stop RkRider1 RkRider2 RkRider3
    for i in 1 2 3; do check "RkRider$i: a rated Jam" count RkRider$i "$RATED_ANY" 1; done
    check "the hub: the Jam rated on the Freestyle ladder" bash -c "tail -n +$t0 '$OUT/hub.log' \
        | grep -aE 'ladder freestyle \([a-z0-9]+\): rated: ' | grep -a RkRider1 | grep -a RkRider2 | grep -aq RkRider3"
fi
if on lobby; then
    echo "== lobby: RkRider1 creates a private lobby, RkRider2 joins; their race is rated (Race)"
    t0=$(($(wc -l < "$OUT/hub.log") + 1))
    client RkRider1 "signin,create,ready,start:2,raced:1,sleep:6,mark"
    for ((j = 0; j < 120; j++)); do tail -n +$t0 "$OUT/hub.log" | grep -aq 'K7M2QA' && break; sleep 1; done
    client RkRider2 "signin,join:K7M2QA,ready,raced:1,sleep:6,mark"
    marks 900 RkRider1 RkRider2 || echo "lobby: the clients' steps did not end in time"
    stop RkRider1 RkRider2
    for i in 1 2; do check "RkRider$i: a rated lobby race" count RkRider$i "$RATED_RACE" 1; done
    check "the hub: the lobby's race rated on the Race ladder" bash -c "tail -n +$t0 '$OUT/hub.log' \
        | grep -aE 'ladder race \([a-z0-9]+\): rated: ' | grep -a RkRider1 | grep -aq RkRider2"
fi

if on race; then
    echo "== race: RkRider1-3, $MATCHES ranked Race matches"
    for i in 1 2 3; do
        st="signin,name:RkRider$i,profile:me"
        for ((m = 1; m <= MATCHES; m++)); do st="$st,ranked:race,raced:$m,sleep:6"; done
        client RkRider$i "$st,toasts,profile:me,mark"; sleep 2
    done
    marks $((MATCHES * 480 + 180)) RkRider1 RkRider2 RkRider3 || echo "race: the clients' steps did not end in time"
    stop RkRider1 RkRider2 RkRider3
    for i in 1 2 3; do
        check "RkRider$i: $MATCHES rated ranked Race results" count RkRider$i "$RATED_RACE" "$MATCHES"
        [ "$MATCHES" -ge 5 ] && check "RkRider$i: placed at the 5th (a rank on the results)" \
            count RkRider$i "race\.results: ranked: RkRider$i level [0-9]+: [A-Z][a-z]+ (I|II|III)\b" 1
    done
    check "every match ridden to the finish by its 3 humans" has hub.log \
        "race $MATCHES: the race is over \(finished\)"
fi
if on showoff; then
    echo "== showoff: RkRider1 and RkRider2, one ranked Showoff"
    for i in 1 2; do client RkRider$i "signin,ranked:showoff,raced:1,sleep:6,toasts,profile:me,mark"; sleep 2; done
    marks 600 RkRider1 RkRider2 || echo "showoff: the clients' steps did not end in time"
    stop RkRider1 RkRider2
    check "a ranked Showoff matched" has hub.log 'ranked (showoff|trick|freestyle) \(pair\): '
    for i in 1 2; do check "RkRider$i: rated Showoff results" count RkRider$i "$RATED_ANY" 1; done
fi
if on duo; then
    echo "== duo: RkRider4 + RkRider5 (a party) with RkRider1 for $WAIT s, then RkRider2 (idle for 60 s)"
    client RkRider5 "signin,name:RkRider5,accept:RkRider4,acceptinvite,party:2,raced:1,sleep:6,mark"
    for ((j = 0; j < 120; j++)); do grep -aq 'named RkRider5$' "$OUT/hub.log" && break; sleep 1; done
    client RkRider4 "signin,name:RkRider4,friend:RkRider5,invite:RkRider5,party:2,ranked:race,raced:1,sleep:6,mark"
    for ((j = 0; j < 180; j++)); do grep -aq 'queue: RkRider4 and RkRider5 search ranked race as a duo' "$OUT/hub.log" \
        && break; sleep 1; done
    check "RkRider4 and RkRider5 search as a duo (a party of 2)" has hub.log 'search ranked race as a duo'
    client RkRider1 "signin,ranked:race,raced:1,sleep:6,mark"
    t0=$(($(wc -l < "$OUT/hub.log") + 1)); sleep "$WAIT"
    check "the duo + 1 did not start in $WAIT s" bash -c "! tail -n +$t0 '$OUT/hub.log' \
        | grep -aqE '^[0-9:]+ ranked race'"
    check "no unranked offer for a group with a duo" bash -c "! grep -aq 'unranked offer' '$OUT/RkRider1/client.log'"
    client RkRider2 "signin,ranked:race,raced:1,sleep:6,mark" "$OUT/idle.txt"
    marks 900 RkRider1 RkRider2 RkRider4 RkRider5 || echo "duo: the clients' steps did not end in time"
    stop RkRider1 RkRider2 RkRider4 RkRider5
    check "the duo's match started with 4 humans" bash -c "tail -n +$t0 '$OUT/hub.log' \
        | grep -aE '^[0-9:]+ ranked race' \
        | grep -a RkRider4 | grep -a RkRider5 | grep -a RkRider1 | grep -aq RkRider2"
    for i in 1 2 4 5; do check "RkRider$i: rated results" count RkRider$i "$RATED_RACE" 1; done
fi
if on calloff; then
    echo "== calloff: RkRider1-3; RkRider3 quits on SYNCING: called off"
    t0=$(($(wc -l < "$OUT/hub.log") + 1))
    for i in 1 2; do client RkRider$i "signin,ranked:race,raced:2,sleep:6,mark"; sleep 1; done
    client RkRider3 "signin,ranked:race,raced:1,sleep:2,mark"
    check "RkRider3 quit on its loading screen's SYNCING" quit_on_sync RkRider3 400
    for ((j = 0; j < 60; j++)); do tail -n +$t0 "$OUT/hub.log" | grep -aq 'called off: ' && break; sleep 1; done
    stop RkRider3
    srv=$(tail -n +$t0 "$OUT/hub.log" | grep -aoE '[^ ]*/race[0-9]+_[0-9]+/server.log' | tail -1)
    check "the server: a no-show at the go's time, the match called off (exit 5)" bash -c "tail -n +$t0 \
        '$OUT/hub.log' | grep -aq 'the server exited (5)' && grep -aq 'no player at the go, a no-show (it left' '$srv'"
    check "the hub: not rated, RkRider3 a no-show, the others re-queued" bash -c "tail -n +$t0 '$OUT/hub.log' \
        | grep -aq 'not rated (called off); RkRider3: a no-show' && tail -n +$t0 '$OUT/hub.log' \
        | grep -aqE 'called off: RkRider[12], RkRider[12] back in the ranked queue'"
    client RkRider3 "signin,ranked:race,sleep:2,mark"
    marks 120 RkRider3; stop RkRider3
    # (round P94: the client's own text for the cooldown's error since round URC, any cooldown: pc/hub/hub.cpp)
    check "RkRider3's next ranked search refused (the cooldown)" count RkRider3 \
        'SSX3_HUB_TEST: ranked:race: You left matches today: matchmaking opens again soon' 1
    t1=$(($(wc -l < "$OUT/hub.log") + 1))
    client RkRider4 "signin,ranked:race,raced:1,sleep:6,mark"
    marks 900 RkRider1 RkRider2 RkRider4 || echo "noshow: the clients' steps did not end in time"
    stop RkRider1 RkRider2 RkRider4
    check "RkRider1, 2 (re-queued) and 4 matched after the call-off" bash -c "tail -n +$t1 '$OUT/hub.log' \
        | grep -aE 'ranked race \((early|ai_fill)\): ' | grep -a RkRider1 | grep -a RkRider2 | grep -aq RkRider4"
    for i in 1 2 4; do check "RkRider$i: no crash" bash -c "! grep -aq '\[crash\] signal' \
        '$OUT/RkRider$i/client.log'"; check "RkRider$i: rated" count RkRider$i "$RATED_RACE" 1
    done
fi
if on noshow; then
    echo "== noshow: RkRider1, 2, 4, 5 with an idle rider online; RkRider1 quits on SYNCING: 3 ride, rated"
    rm -f "$OUT/idle_stop"; idle_rider RkIdle1; sleep 2
    t0=$(($(wc -l < "$OUT/hub.log") + 1))
    for i in 1 2 4 5; do client RkRider$i "signin,ranked:race,raced:1,sleep:6,mark"; sleep 1; done
    check "RkRider1 quit on its loading screen's SYNCING" quit_on_sync RkRider1 400
    marks 900 RkRider2 RkRider4 RkRider5 || echo "noshow: the clients' steps did not end in time"
    stop RkRider1 RkRider2 RkRider4 RkRider5
    touch "$OUT/idle_stop"; kill "$IDLE" 2>/dev/null; wait "$IDLE" 2>/dev/null; IDLE=
    check "the 4 humans' match (the 60 s fill)" bash -c "tail -n +$t0 '$OUT/hub.log' \
        | grep -aE 'ranked race \(ai_fill\)' | grep -a RkRider1 | grep -a RkRider2 | grep -a RkRider4 \
        | grep -aq RkRider5"
    check "the hub: 3 rated, RkRider1 a no-show" bash -c "tail -n +$t0 '$OUT/hub.log' \
        | grep -aE 'ladder race \(alpha\): rated: ' | grep -av 'RkRider1 ' | grep -aq '; RkRider1: a no-show'"
    for i in 2 4 5; do check "RkRider$i: rated results" count RkRider$i "$RATED_RACE" 1; done
fi
ladder_rows race; ladder_rows freestyle
for i in 1 2 3 4 5; do curl -s "$HUB_URL/v1/riders/RkRider$i/profile" > "$OUT/profile_RkRider$i.json"; done
printf 'exit\n' > "$OUT/state/stub.ctl"; sleep 3
echo "== the records (tools/online/ranked_audit.py)"
python3 "$F/ranked_audit.py" "$OUT/state/results.db" > "$OUT/audit.txt" 2>&1
check "ranked_audit.py: every rating, XP line, level and penalty" grep -q '^RESULT: OK' "$OUT/audit.txt"
check "the public reads agree with the records" python3 - "$OUT" <<'PY'
import json, os, sqlite3, sys
out = sys.argv[1]
db = sqlite3.connect(os.path.join(out, "state", "results.db"))
names = dict(db.execute("SELECT name_at_time, account_id FROM race_riders WHERE account_id IS NOT NULL"))
bad = []
for lad in ("race", "freestyle"):
    rows = json.load(open(os.path.join(out, f"ladder_{lad}.json"))).get("rows", [])
    want = {n: rp for n, rp in db.execute(
        "SELECT rr.name_at_time, r.rp FROM ratings r JOIN (SELECT DISTINCT account_id, name_at_time FROM race_riders) "
        "rr USING (account_id) WHERE r.ladder = ? AND r.placed = 1", (lad,))}
    got = {r.get("name"): r.get("rp") for r in rows}
    if got != want:
        bad.append(f"{lad} ladder {got} vs {want}")
for n, aid in names.items():
    p = json.load(open(os.path.join(out, f"profile_{n}.json")))
    lv = db.execute("SELECT level FROM levels WHERE account_id = ?", (aid,)).fetchone()
    if lv and p.get("level", {}).get("level") != lv[0]:
        bad.append(f"{n}: level {p.get('level')} vs {lv[0]}")
    for lad in ("race", "freestyle"):
        r = db.execute("SELECT rp, placed, matches FROM ratings WHERE account_id = ? AND ladder = ?",
                       (aid, lad)).fetchone()
        q = p.get("ranked", {}).get(lad) or {}
        if r and r[1] and q.get("rp") != r[0]:
            bad.append(f"{n} {lad}: rp {q.get('rp')} vs {r[0]}")
        if r and not r[1] and (q.get("placement") or {}).get("played") != r[2]:
            bad.append(f"{n} {lad}: placement {q.get('placement')} vs {r[2]} matches")
print("\n".join(bad))
sys.exit(1 if bad else 0)
PY
grep -aE '^  (race|freestyle) .*rated|^  final:|^  level:|no_show:|leave:' "$OUT/audit.txt" | cut -c1-160
exit $FAIL
