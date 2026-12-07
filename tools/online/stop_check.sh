#!/bin/bash
# tools/online/stop_check.sh: a race server stopped mid-race, as a hub stub's stop does (round OL3b, 2026-12-07;
# notes/online/SESSION.md 32.2). Linux host builds, loopback, plain UDP, graphics and audio null, the disc from
# tools/.harness/iso_path. Two processes per check: the server (SSX3_DEDICATED) and one client (slot 0, riding forward
# with a jump every 300 ticks).
#   tools/online/stop_check.sh --exe OUT/ssx3_host [--server OUT/ssx3_server] --out DIR [--port P] [--hold MS]
#  race:     Snow Jam, 1 human + 5 AI. freeride: Peak 3's backcountry (location 14), Free Ride's lines, 1 human.
# Once the server's log shows race tick 600 (SSX3_NET_LOG), its control file (SSX3_CTL) says "exit", as hub_stub.py's
# stop tells every race server: exit() runs on the control thread while the game's thread goes on.
# The client, which rides on alone after the server's goodbye, is told to exit 5 s after the server has. Both get
# SSX3_NET_EXIT_HOLD=MS (default 500): the process lives that long after the session's teardown, so the game's thread
# runs about 30 frames past it (before OL3b: signal 11 in PcNetServerPoll on the torn-down server, at once). Passes:
# the server exits 0 past race tick 600 with its exit lines, the client exits 0, no [crash] line in either log.
# Exit 0: both pass; 1: a check failed; 2: usage. DIR/race, DIR/freeride: the logs (after a crash, its dumps: game
# memory; DIR stays outside the repos, never commit it).
set -u
. "$(dirname "$0")/../pc/env.sh"   # FORK, WS, DEPS, HARNESS, iso_path (tools/pc/env.sh)
EXE="" SRV="" OUT="" PORT=37180 HOLD=500
usage() {
    echo "usage: $0 --exe OUT/ssx3_host [--server OUT/ssx3_server] --out DIR [--port P] [--hold MS]" >&2
    exit 2
}
while [ $# -gt 0 ]; do
    case "$1" in
        --exe) EXE=$2; shift 2 ;;
        --server) SRV=$2; shift 2 ;;
        --out) OUT=$2; shift 2 ;;
        --port) PORT=$2; shift 2 ;;
        --hold) HOLD=$2; shift 2 ;;
        *) usage ;;
    esac
done
[ -x "$EXE" ] && [ -n "$OUT" ] || usage
[ -z "$SRV" ] && SRV=$EXE
ISO=$(iso_path)
rm -rf -- "${OUT:?}"; mkdir -p "$OUT"

# one check: NAME FREERIDE(0|1) PORT
check() {
    local name=$1 fr=$2 port=$3 d="$OUT/$1" n=6 s t
    mkdir -p "$d/server" "$d/user"
    [ "$fr" = 1 ] && n=1                # (Free Ride: humans only)
    {
        if [ "$fr" = 1 ]; then printf 'ssx3race 1\nlocation 14\npath 0\nmode 4\nevent 12\n'
        else printf 'ssx3race 1\nlocation 0\npath 2\nmode 0\nevent 0\n'; fi
        printf 'difficulty 0\nrace_time 0\nbam 1\nhumans 1\nmission 0\nai %d\nriders %d\ngates 0 1 2 3 4 5\n' \
            $((n - 1)) "$n"
        printf 'players 0 1 2 3 4 5\nseed 0x00000001\nintro 1\nrider_streams 1\nstats_max 1\n'
        [ "$fr" = 1 ] && printf 'freeride 1\nstart 9\nsession 1800\nfinish 0\n'
        for ((s = 0; s < n; s++)); do
            printf 'slot %d ctrl 0 char 4 cheat 0 map 0 flags 0x02 camera 0 aux 0 name %s\n' "$s" \
                "$(printf '%024d' 0)"
        done
    } > "$d/race.txt"
    { echo "0 0 22=1"; for ((t = 270; t <= 20100; t += 300)); do echo "$t 0 10=1"; echo "$((t + 30)) 0 10=0"; done; } \
        > "$d/ride.txt"
    local base=(SSX3_ISO="$ISO" SSX3_HIDDEN=1 SSX3_AUDIO=null SSX3_GFX=null SSX3_MOVIES=0 SSX3_INTRO_MOVIES=0
                SSX3_STATE_HASH=1 SSX3_NET_LOG=600 SSX3_CRASH_DIR="$d")
    (cd "$d/server" && env -u SSX3_CONNECT "${base[@]}" SSX3_CTL="$d/server.ctl" SSX3_SAVE_DIR="$d/server" \
        SSX3_SETTINGS="$d/server/settings.ini" SSX3_SERVER=127.0.0.1:"$port" SSX3_RACE="$d/race.txt" \
        SSX3_DEDICATED=1 SSX3_NET_EXIT_HOLD="$HOLD" timeout 400 "$SRV" 2> "$d/server.log"; echo $? > "$d/server.exit") &
    local ps=$!
    sleep 3
    (cd "$d/user" && env -u SSX3_SERVER "${base[@]}" SSX3_CTL="$d/user.ctl" SSX3_SAVE_DIR="$d/user" \
        SSX3_SETTINGS="$d/user/settings.ini" SSX3_CONNECT=127.0.0.1:"$port" SSX3_NET_SLOT=0 \
        SSX3_NET_PAD="$d/ride.txt" SSX3_RACE_EXIT=1 SSX3_NET_EXIT_HOLD="$HOLD" timeout 400 "$EXE" 2> "$d/user.log"
        echo $? > "$d/user.exit") &
    local pu=$!
    # the stop: at race tick 600 (or after 300 s)
    for ((t = 0; t < 600; t++)); do
        grep -a -q '^\[net\] tick 600:' "$d/server.log" 2>/dev/null && break
        [ -f "$d/server.exit" ] && break
        sleep 0.5
    done
    echo exit > "$d/server.ctl"
    wait "$ps"
    sleep 5                             # (the client rides on alone after the server's goodbye: it is told to exit)
    [ -f "$d/user.exit" ] || echo exit > "$d/user.ctl"
    wait "$pu"
    local se ue at crash ok=1
    se=$(cat "$d/server.exit" 2>/dev/null) ue=$(cat "$d/user.exit" 2>/dev/null)
    at=$(grep -a -o '^\[net\] server at tick -\?[0-9]*' "$d/server.log" | grep -o -- '-\?[0-9]*$' | tail -1)
    crash=$(grep -a -h -m1 '^\[crash\]' "$d/server.log" "$d/user.log" | head -1 | cut -c1-70)
    [ "$se" = 0 ] && [ "${at:--1}" -ge 600 ] && [ -z "$crash" ] && [ "$ue" = 0 ] || ok=0
    echo "$name: $([ $ok = 1 ] && echo PASS || echo FAIL): server exit $se at race tick ${at:-?}, client exit" \
        "${ue:-?}${crash:+; $crash}"
    [ $ok = 1 ]
}

rc=0
check race 0 "$PORT" || rc=1
check freeride 1 $((PORT + 1)) || rc=1
exit $rc
