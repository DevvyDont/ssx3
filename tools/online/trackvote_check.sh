#!/bin/bash
# trackvote_check.sh: matchmaking's track vote and the match lobby end to end on this PC's Linux loopback (round TV1;
# round TV2: the game's own screens; docs/online/HUB.md sections 63 and 65, docs/online/TRACKVOTE.md). One hub
# (tools/online/hub_stub.py, records in memory), its race servers the real Linux ssx3_server SRV, one headless game
# client EXE (hidden, null graphics and audio; SSX3_HUB_TEST steps drive its screens as the pad would; every slot's pad
# forward with a jump every 5 s: release_race.sh's ride) and two HTTP bots (hub_bots.py --trackvote: they send
# X-SSX3-Features, vote, say back and go again from the match lobby). The made-up riders TvRider1 (the game) and
# Tvbot1-2.
#
#   0. (round TV2) The capability: a hub without --test-trackvote votes only when every human's client sends
#      X-SSX3-Features: trackvote. TvRider1 and the bots search Jam: the vote opens on TvRider1's Match found (its
#      header got through), TvRider1 votes its first card there (round VC: its call's answer and the hub's
#      match.vote shown once), then leaves the vote with Back (no penalty: idle);
#      the bots' vote goes on without it. That hub and that game end.
#   1. A hub with --test-trackvote (the bots' HTTP-only riders, AUTO at each race's end, stay in the match lobby).
#      TvRider1 searches Jam (all three trick events); the bots search too: one match of 3 votes; TvRider1 votes its
#      first card on its screen, the bots vote Random: Random wins, its track drawn (never a Marathon, none on the
#      ballot); the game rides the race RIDE s, then the script ends it (the race server's control file: the host's
#      End match). (Round TV2p) The fresh hub's countdown is the reveal's 2 s: the server is slower, the game says
#      Starting server past it; the hub times that start, and races 2 and 3's countdowns end at their race.ready.
#   2. Its match lobby: the game's lobby screen opens after the race (its `back`), TvRider1 picks Go again there; the
#      bots say back and Go again: everyone went again, so the next vote starts at once (a vote from the lobby, an open
#      Jam); TvRider1 votes on its screen, the bots vote the Marathon card (--marathon-share 1: every Race and Jam
#      ballot has one): the Marathon Jam starts (the race server takes its descriptor, the game connects); RIDE s
#      later the script ends it.
#   3. (round ML) The match lobby comes back: the bots go again, TvRider1 stays on its lobby screen without pressing Go
#      again (Back on its roster). At the timer (--again-wait 45 s after the first rider back) the next vote takes
#      TvRider1 too (the hub: back without a pick; nobody left out): its lobby screen opens Match found's vote, it votes
#      its first card (the bots the first card too), the Jam starts with all three; 30 s later the script ends it.
#   4. (round ML) The match lobby comes back (the bots leave); TvRider1 watches race 3's replay from the Last match
#      band (its Watch; SSX3_REPLAY_TEST pauses the view at its first tick and leaves it 45 s later): the game tells
#      the hub (back {watching: true}), so the timer finds nobody back, closes the lobby and leaves TvRider1 out with
#      "Your match lobby closed."; the watch ends on the Play tab with that note (not the lobby screen). The hub keeps
#      every match's replay (--replays in DIR, as the box); race 3's server is told to exit after the host's end (a
#      host-ended race's server stays at its menus until the hub's kill 60 s later, and a killed server writes no
#      input log, so no replay).
#
#   tools/online/trackvote_check.sh --exe EXE --server SRV --out DIR [--port P] [--ride S]
#
# EXE: a host_build.py Linux ssx3_host with round TV2's screens; SRV: a host_build.py --target server ssx3_server,
# both of one build id (the hub is this script's). DIR: the results, outside the repos (logs, the race servers'
# folders; no disc data). The disc: SSX3_ISO, else the path in tools/.harness/iso_path. Linux only; 1 game client and
# 1 race server at a time; only this script's own processes, stopped by PID. About 18 minutes. Exits 1 when a check
# fails.
set -u
. "$(dirname "$0")/../pc/env.sh"   # FORK, WS, HARNESS, iso_path (tools/pc/env.sh)
F="$FORK/tools/online"
EXE= SRV= OUT= PORT= RIDE=60
while [ $# -gt 0 ]; do
    case $1 in
        --exe) EXE=$2; shift 2;;
        --server) SRV=$2; shift 2;;
        --out) OUT=$2; shift 2;;
        --port) PORT=$2; shift 2;;
        --ride) RIDE=$2; shift 2;;
        *) echo "trackvote_check.sh: unknown option $1" >&2; exit 2;;
    esac
done
[ -x "$EXE" ] && [ -x "$SRV" ] && [ -n "$OUT" ] || {
    echo "usage: trackvote_check.sh --exe EXE --server SRV --out DIR [--port P] [--ride S]" >&2; exit 2; }
ISO=$(iso_path)
[ -f "$ISO" ] || { echo "trackvote_check.sh: no disc (SSX3_ISO or tools/.harness/iso_path)" >&2; exit 2; }
export SSX3_ISO="$ISO"              # (the hub's race servers read it too)
rm -rf -- "${OUT:?}"
mkdir -p "$OUT/runs"
OUT=$(cd "$OUT" && pwd)
FREE='import socket; s = socket.socket(); s.bind(("127.0.0.1", 0)); print(s.getsockname()[1])'
[ -n "$PORT" ] || PORT=$(python3 -c "$FREE")
for s in 0 1 2 3 4 5; do printf '%d %d 22=1\n' $((s * 7)) $s
    for ((t = 270 + s * 7; t <= 60000; t += 300)); do printf '%d %d 10=1\n%d %d 10=0\n' $t $s $((t + 30)) $s; done
done | sort -s -n -k1,1 > "$OUT/ride.txt"
HUB= BOTS= GAME=
cleanup() {
    [ -n "$GAME" ] && kill "$GAME" 2>/dev/null
    [ -n "$BOTS" ] && kill "$BOTS" 2>/dev/null
    [ -n "$HUB" ] && kill "$HUB" 2>/dev/null
    wait 2>/dev/null
}
trap cleanup EXIT
start_hub() {   # start_hub LOG [flags]: the hub on PORT
    local log=$1
    shift
    python3 "$F/hub_stub.py" --port "$PORT" --exe "$SRV" --runs "$OUT/runs" --auto-approve 2 --device-interval 1 \
        --ai-fill 20 --vote 15 --member-timeout 30 --marathon-share 1 --track-vote 15 --again-wait 45 \
        --replays "$OUT/replays" "$@" >> "$log" 2>&1 &
    HUB=$!
    sleep 2
}
start_game() {  # start_game DIR STEPS: TvRider1's game client (its own folder: settings, saves, log)
    mkdir -p "$1"; : > "$1/settings.ini"; : > "$1/ctl"
    ( cd "$1" && exec env SSX3_ISO="$ISO" SSX3_HIDDEN=1 SSX3_AUDIO=null SSX3_GFX=null SSX3_MOVIES=0 \
        SSX3_INTRO_MOVIES=0 SSX3_RACE_RESULTS=10 SSX3_NET_PAD="$OUT/ride.txt" SSX3_CTL="$1/ctl" \
        SSX3_SAVE_DIR="$1" SSX3_SETTINGS="$1/settings.ini" SSX3_CRASH_DIR="$1" SSX3_ONLINE=1 SSX3_ONLINE_HUB=http \
        SSX3_ONLINE_SERVICE="127.0.0.1:$PORT" SSX3_HUB_TEST="$2" \
        SSX3_REPLAY_TEST="1:start,w45000:triangle" \
        SSX3_PAD_SCRIPT="900-+6:start,+300-+6:up,+60-+6:cross" timeout -s KILL 2400 "$EXE" > /dev/null \
        2>> "$1/client.log" ) &
    GAME=$!
}
start_bots() {  # start_bots LOG STOP [AGAIN]: the two bots (going again from AGAIN match lobbies, then Leave)
    python3 "$F/hub_bots.py" --hub "http://127.0.0.1:$PORT" --roles tvbot1,tvbot2 --delay 3 --stop "$2" \
        --trackvote jam --vote-for random,marathon,0 --again "${3:-1}" >> "$1" 2>&1 &
    BOTS=$!
}
stop_all() {    # the phase's game (its ctl's exit, then by PID), bots and hub
    [ -n "$GAME" ] && echo exit > "$c/ctl"
    for ((j = 0; j < 30; j++)); do [ -n "$GAME" ] && kill -0 "$GAME" 2>/dev/null || break; sleep 1; done
    cleanup
    GAME= BOTS= HUB=
}
FAIL=0
check() {   # check WHAT COMMAND...: ok / FAIL by the command's exit
    if "${@:2}" > /dev/null 2>&1; then echo "ok: $1"; else echo "FAIL: $1"; FAIL=1; fi
}
cl() { grep -aqE "$1" "$c/client.log"; }
once() {    # (round VC) the game showed its vote once: its call's answer and the hub's match.vote (one ballot) made one
            # "ui: vote update" (never the same line twice in a row), the second dropped as handed on
    awk '/ui: vote update: / { l = substr($0, index($0, "ui: vote update: ")); d += l == p; p = l }
         END { exit d > 0 }' "$c/client.log" \
        && cl "http: vote [0-9]+: the (hub's event|call's answer) after .*: handed on once"
}
clwait() {  # clwait SECONDS PATTERN: the game's log has PATTERN (grep -E) within SECONDS
    local j
    for ((j = 0; j < $1; j++)); do cl "$2" && return 0; sleep 1; done
    return 1
}
echo "== 0: the capability (no --test-trackvote): TvRider1's screens vote, then Back leaves the vote"
c="$OUT/TvRider0"
start_hub "$OUT/hub0.log"
start_game "$c" "signin,name:TvRider1,picks:2.7.0,search,voting,sleep:3,focus:v0,press:confirm,sleep:3,press:back,\
sleep:4,mark"
start_bots "$OUT/bots0.log" "$OUT/bots0.stop"
clwait 300 'SSX3_HUB_TEST: mark$' || echo "TvRider1's phase 0 steps did not end"
check "TvRider1's client sends X-SSX3-Features: trackvote (a hub without --test-trackvote opens a vote on its screen)" \
    cl "ui: vote opens: Jam, [23] cards: "
check "TvRider1 votes its first card on Match found (the vote's answer: yours 0)" cl "ui: vote update: .*; yours 0;"
check "TvRider1's vote shown once (its answer and the hub's match.vote: one update)" once
check "TvRider1 leaves the vote with Back (out of the vote; the hub's leave)" cl "ui: vote: leave"
check "the hub: TvRider1 left the vote" grep -aqE "match [0-9]+: TvRider1 left the vote" "$OUT/hub0.log"
touch "$OUT/bots0.stop"
stop_all
echo "== 1: a Jam of 3 votes on TvRider1's screen; the bots vote Random"
c="$OUT/TvRider1"
start_hub "$OUT/hub.log" --test-trackvote
start_game "$c" "signin,name:TvRider1,picks:2.7.0,search,voting,sleep:2,focus:v0,press:confirm,raced:1,matchlobby,\
sleep:2,press:alt,voting,sleep:2,focus:v0,press:confirm,raced:2,matchlobby,voting,sleep:2,focus:v0,press:confirm,\
raced:3,matchlobby,sleep:12,open:last,sleep:2,focus:lrw,press:confirm,sleep:4,mark"
start_bots "$OUT/bots.log" "$OUT/bots.stop" 2
hub() { grep -aqE "$1" "$OUT/hub.log"; }
waitfor() { # waitfor SECONDS PATTERN: the hub's log has PATTERN (grep -E) within SECONDS
    local j
    for ((j = 0; j < $1; j++)); do hub "$2" && return 0; sleep 1; done
    return 1
}
vote_secs() {    # vote_secs M: tvbot1 saw match M's vote decided 14-16.5 s after its match.found (a monotonic count)
    local t
    t=$(grep -aoE "\[tvbot1\] event match\.decided: match $1 .*; decided [0-9.]+ s after" "$OUT/bots.log" | head -1 \
        | grep -oE '[0-9.]+ s after$' | grep -oE '^[0-9.]+')
    [ -n "$t" ] && python3 -c "import sys; sys.exit(0 if 14 <= float('$t') <= 16.5 else 1)"
}
end_race() {     # end_race N [S]: after S (default RIDE) s of race N, the host's End match (its control file), its
                 # end waited for
    local d
    sleep "${2:-$RIDE}"
    d=$(ls -d "$OUT"/runs/race"$1"_* | head -1)
    [ -n "$d" ] && echo end > "$d/server.ctl"
    waitfor 180 "race $1: the race is over" || echo "race $1 did not end"
}
marathon_jam() {    # marathon_jam N: race N's descriptor is a Marathon Jam's (round MR: path 0, mode 6)
    local d
    d=$(ls -d "$OUT"/runs/race"$1"_* | head -1)
    [ -n "$d" ] && grep -qx 'path 0' "$d/race.txt" && grep -qx 'mode 6' "$d/race.txt" \
        && grep -qE '^event (9|10|11)$' "$d/race.txt"
}
went_again() { [ "$(grep -ac 'back (200), Go again (200)' "$OUT/bots.log")" -ge "${1:-2}" ]; }
ready_ms() {     # ready_ms N: (round TV2p) the game's race.ready of race N against Match found's countdown's end, ms
                 # (negative: before it)
    grep -aoE "ui: race ready: race $1, .*; [0-9]+ ms (after|before) the countdown's end" "$c/client.log" | head -1 \
        | sed -E 's/.*; ([0-9]+) ms (after|before) .*/\2 \1/' | awk '{ print ($1 == "before" ? -$2 : $2) }'
}
on_time() {      # on_time N: race N's race.ready came within 1.5 s of the game's countdown's end
    local v
    v=$(ready_ms "$1")
    [ -n "$v" ] && [ "$v" -ge -1500 ] && [ "$v" -le 1500 ]
}
waitfor 300 'match [0-9]+: Jam \(.*\): .*; the vote: ' || echo "no vote in 300 s"
M1=$(grep -aoE 'match [0-9]+: Jam \(' "$OUT/hub.log" | head -1 | grep -oE '[0-9]+')
waitfor 60 "match $M1: the vote ended" || echo "the vote did not end"
check "match $M1: 3 humans vote (TvRider1, Tvbot1, Tvbot2), a Marathon card on the ballot" hub \
    "match $M1: Jam \(slopestyle, bigair, superpipe\): .*TvRider1.*; the vote: .*\(Marathon\).*\| Random"
check "match $M1: the vote ran its 15 s (Tvbot1's monotonic count: match.found to match.decided)" vote_secs "$M1"
check "match $M1: Random wins (2 votes), its track drawn, not a Marathon" hub \
    "match $M1: the vote ended: .*Random 2; the winner: Random, drawn: .* \[(slopestyle|bigair|superpipe|backcountry):"
check "TvRider1's Match found: the vote's three cards, its vote on the first (yours 0)" cl \
    "ui: vote update: Jam, 3 cards: .*; yours 0; 3 riders"
check "TvRider1's Match found: each vote shown once (its answer and the hub's match.vote: one update)" once
check "TvRider1's Match found: the reveal (Random won, its drawn track)" cl "ui: vote decided: card 2 \(Random\): "
waitfor 240 "race $M1: race.ready to " || echo "race $M1 not ready"
check "race $M1 (the vote's id): race.ready after the reveal, TvRider1 in it" hub "race $M1: race.ready to .*TvRider1"
check "race $M1 (round TV2p): a fresh hub's countdown is the reveal's 2 s; it timed the server's start, slower" hub \
    "race $M1: race.ready to .* \(the server up in [0-9.]+ s; the countdown 2\.0 s, [0-9.]+ s late\)"
check "race $M1: the game's countdown ended first and said Starting server until race.ready" cl \
    "ui: race ready: race $M1, .* ms after the countdown's end \(Starting server shown\)"
end_race "$M1"
check "race $M1: over after $RIDE s, TvRider1 riding it" bash -c "grep -aE 'race $M1: the race is over' '$OUT/hub.log' \
    | grep -aq TvRider1"
echo "== 2: the match lobby: TvRider1's Go again on its screen; the next vote; the bots vote the Marathon"
waitfor 120 "lobby [A-Z0-9]+: the match lobby of race $M1" || echo "no match lobby"
waitfor 180 "match [0-9]+: lobby [A-Z0-9]+ goes again" || echo "the lobby did not go again"
M2=$(grep -aoE 'match [0-9]+: lobby [A-Z0-9]+ goes again' "$OUT/hub.log" | head -1 | grep -oE '^match [0-9]+' \
    | grep -oE '[0-9]+')
check "the match lobby of race $M1: both bots back and Go again" went_again
check "TvRider1's lobby screen after race $M1: back from the event (its back call), then Go again (its key)" bash -c \
    "grep -aq 'back from event $M1 (the lobby screen)' '$c/client.log' && grep -aq 'ui: match lobby: Go again' \
    '$c/client.log'"
check "the hub: TvRider1 goes again from the match lobby" hub "lobby [A-Z0-9]+: TvRider1 goes again"
check "match $M2: the lobby's three vote again (TvRider1 too; an open Jam), everyone picked (not the timer)" hub \
    "match $M2: lobby [A-Z0-9]+ goes again \(Jam\): .*TvRider1.*; everyone picked; the vote: "
waitfor 60 "match $M2: the vote ended" || echo "vote 2 did not end"
check "match $M2: the vote ran its 15 s (not full: no early end)" vote_secs "$M2"
check "match $M2: the Marathon card wins (2 votes)" hub \
    "match $M2: the vote ended: .*; the winner: .* \[marathon:1[456]\]"
waitfor 240 "race $M2: race.ready to " || echo "race $M2 not ready"
check "race $M2: the race server takes the Marathon Jam (race.ready to its 3)" hub \
    "race $M2: race.ready to (TvRider1|Tvbot1|Tvbot2), (TvRider1|Tvbot1|Tvbot2), (TvRider1|Tvbot1|Tvbot2)"
check "race $M2 (round TV2p): the countdown is the hub's timed server start (over the reveal's 2 s)" hub \
    "race $M2: race.ready to .* \(the server up in [0-9.]+ s; the countdown ([3-9]|[12][0-9])\.[0-9] s, "
check "race $M2: the game's race.ready within 1.5 s of its countdown's end ($(ready_ms "$M2") ms)" on_time "$M2"
check "race $M2's descriptor: a Marathon Jam (path 0, mode 6, event 9-11)" marathon_jam "$M2"
end_race "$M2"
check "race $M2: over after $RIDE s, TvRider1 riding it" bash -c "grep -aE 'race $M2: the race is over' \
    '$OUT/hub.log' | grep -aq 'TvRider1'"
check "the match lobby after race $M2" hub "lobby [A-Z0-9]+: after race $M2 "
check "TvRider1's Match found from the match lobby: its vote on its first card" cl \
    "match\.vote: vote $M2: Jam \(the match lobby's\), .*\(yours\)"
echo "== 3: the match lobby again: TvRider1 stays Back (no Go again); the timer's next vote takes it"
waitfor 240 "match [0-9]+: lobby [A-Z0-9]+ goes again \(Jam\): .*back without a pick" \
    || echo "the lobby did not go again with a rider back"
M3=$(grep -aoE 'match [0-9]+: lobby [A-Z0-9]+ goes again' "$OUT/hub.log" | sed -n 2p | grep -oE '^match [0-9]+' \
    | grep -oE '[0-9]+')
check "the match lobby of race $M2: both bots back and Go again" went_again 4
check "TvRider1's lobby screen after race $M2: back from the event, no Go again (one Go again: race $M1's lobby)" \
    bash -c "grep -aq 'back from event $M2 (the lobby screen)' '$c/client.log' \
    && [ \"\$(grep -ac 'ui: match lobby: Go again' '$c/client.log')\" = 1 ] \
    && [ \"\$(grep -acE 'lobby [A-Z0-9]+: TvRider1 goes again' '$OUT/hub.log')\" = 1 ]"
check "match $M3: the timer's vote takes TvRider1, back without a pick (with the bots)" hub \
    "match $M3: lobby [A-Z0-9]+ goes again \(Jam\): .*TvRider1.* \(back without a pick: TvRider1\); the timer, "
check "match $M3: at the timer, 45-50 s after the first rider back (the hub's monotonic count), not at once" hub \
    "match $M3: lobby [A-Z0-9]+ goes again .*; the timer, 4[5-9] s after the first rider back; the vote: "
check "nobody left out of the match lobby (no late rider)" bash -c "! grep -aqE 'lobby [A-Z0-9]+: .* left out' \
    '$OUT/hub.log' && ! grep -aq 'the late rider' '$c/client.log'"
waitfor 60 "match $M3: the vote ended" || echo "vote 3 did not end"
check "TvRider1's lobby screen opens the vote (Match found from the match lobby) and it votes its first card" bash -c \
    "grep -aq 'ui: lobby: match found' '$c/client.log' && grep -aqE \
    'match\.vote: vote $M3: Jam \(the match lobby.s\), .*\(yours\)' '$c/client.log'"
check "match $M3: the first card wins (3 votes)" hub "match $M3: the vote ended: [^;]* 3, "
waitfor 240 "race $M3: race.ready to " || echo "race $M3 not ready"
check "race $M3: race.ready to its 3, TvRider1 in it" hub \
    "race $M3: race.ready to (TvRider1|Tvbot1|Tvbot2), (TvRider1|Tvbot1|Tvbot2), (TvRider1|Tvbot1|Tvbot2)"
check "race $M3: the game's race.ready within 1.5 s of its countdown's end ($(ready_ms "$M3") ms)" on_time "$M3"
end_race "$M3" 30
check "race $M3: over after 30 s, TvRider1 riding it" bash -c "grep -aE 'race $M3: the race is over' \
    '$OUT/hub.log' | grep -aq 'TvRider1'"
check "the match lobby after race $M3" hub "lobby [A-Z0-9]+: after race $M3 "
d=$(ls -d "$OUT"/runs/race"$M3"_* | head -1)
[ -n "$d" ] && echo exit > "$d/server.ctl"     # (its input log at its exit: the replay; see the header's phase 4)
waitfor 60 "race $M3: the server exited" || echo "race $M3's server did not exit"
echo "== 4: TvRider1 watches race $M3's replay from the match lobby; the timer leaves it out, the lobby closed"
clwait 120 'lobby [A-Z0-9]+: watching the replay' || echo "TvRider1's watch did not start"
check "TvRider1 watches race $M3's replay from the Last match band (Watch; its back {watching: true})" bash -c \
    "grep -aqE 'replays: watch [A-Z0-9]{4}-[A-Z0-9]{4} ' '$c/client.log' \
    && grep -aqE 'lobby [A-Z0-9]+: watching the replay \(the hub: watching\)' '$c/client.log'"
check "the hub keeps race $M3's replay (the server's input log)" bash -c "! grep -aqE \
    'race $M3: replay [A-Z0-9-]+: the race server.s input log is not kept' '$OUT/hub.log'"
check "the hub: TvRider1 watching (it was back; no Go again to clear)" hub \
    "lobby [A-Z0-9]+: TvRider1 watches the replay \(back\)$"
check "the bots leave the match lobby of race $M3 (their third: Leave)" bash -c \
    "[ \"\$(grep -ac 'back (200), Leave (200)' '$OUT/bots.log')\" -ge 2 ]"
waitfor 120 "lobby [A-Z0-9]+: TvRider1 left out" || echo "TvRider1 was not left out"
check "the timer leaves TvRider1 out while it watches: nobody back, the lobby closed (no next vote, no search)" \
    bash -c "grep -aqE 'lobby [A-Z0-9]+: TvRider1 left out \(watching\): the lobby closed' '$OUT/hub.log' \
    && [ \"\$(grep -acE 'match [0-9]+: lobby [A-Z0-9]+ goes again' '$OUT/hub.log')\" = 2 ] \
    && ! grep -aq 'Too few riders to go again' '$OUT/hub.log'"
clwait 180 'back from replay ' || echo "TvRider1's watch did not end"
check "the watch ends on the Play tab (its match lobby gone), not the lobby screen" cl \
    "back from replay [A-Z0-9]{4}-[A-Z0-9]{4}: left; the Play tab \(the match lobby is gone\)"
check "the game took the hub's lobby.left as the late rider's note (left out while watching)" cl \
    "lobby left: Your match lobby closed\. \(the late rider's note\)"
check "the Play tab's note: the hub's words, Your match lobby closed." clwait 30 \
    "ui: the late rider's note: Your match lobby closed\.$"
check "the game never reported back from that watch (the lobby was gone)" bash -c \
    "! grep -aq 'back from the replay (the hub: back)' '$c/client.log'"
clwait 60 'SSX3_HUB_TEST: mark$' || true
check "TvRider1's steps ended (3 races and a watch back in the hub)" cl 'SSX3_HUB_TEST: mark$'
touch "$OUT/bots.stop"
echo exit > "$c/ctl"
for ((j = 0; j < 30; j++)); do kill -0 "$GAME" 2>/dev/null || break; sleep 1; done
grep -aE '^[0-9:]+ (match [0-9]+|lobby [A-Z0-9]+|race [0-9]+: the race is over)' "$OUT/hub.log" > "$OUT/summary.txt"
echo "trackvote_check: $([ $FAIL = 0 ] && echo PASSED || echo FAILED) (logs: $OUT)"
exit $FAIL
