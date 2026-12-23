#!/bin/bash
# tools/online/pause_check.sh: the race server rides out its own pause (round VF, 2026-12-08; docs/online/SESSION.md
# section 35). A Linux loopback of the race server and ONE client (2 game processes; plain UDP; graphics and audio
# null; the disc from tools/.harness/iso_path or SSX3_ISO), through a relay of this script's (python3, no game):
#   tools/online/pause_check.sh --exe OUT/ssx3_host --out DIR [--port P] [--sim SIM] [--pauses "S:MS,S:MS"]
#       [--mode vm|stop|cut|rejoin] [--exit-at T] [--desc "KEY VALUE;KEY VALUE..."] [--secs S]
# The race: a Super Pipe Jam at The Junction (location 11), humans 2. Slot 1 never connects, so the server's bot
# drives it from tick 0. The client is slot 0, conditioned (SIM, default lat=20,jit=5: the alpha VPS's round trip),
# riding forward with a jump every 5 s; it reaches the server through the relay (port P + 1). Each pause S:MS
# begins S seconds after the server announces the start and lasts MS ms (default 10:1500,20:9000: the alpha VPS's
# two hypervisor pauses of 2026-12-08). The modes:
#   vm (default): the server is stopped (SIGSTOP to its explicit PID; never by name) and the relay drops the client's
#     datagrams meanwhile, as a paused virtual machine receives none (a stopped process on loopback finds them
#     queued in its socket, which hides the absent rule: mode stop). Passes when the server logs each pause ("the
#     server was paused N ms"), no slot is absent, the bot never takes slot 0 (its bot ticks 0 at its finish and in
#     the Jam's results: no AUTO), the race ends, the client checked its hashes with 0 bad and its corrected timeline
#     equals the server's from the countdown (compare_runs.py --corrected --realtime). Before round VF each pause put
#     every slot on AUTO with its score frozen (the user's 3-player Jam on the alpha VPS).
#   stop: the server is stopped, the relay passes everything (the datagrams wait in the server's socket); passes as vm.
#   cut: the player's own link is down instead (the relay drops both ways; nothing is stopped): passes when the server
#     counts slot 0 absent and the bot drives it (AUTO, as before VF), the player takes it back, no server pause is
#     logged and the client's hashes and timeline are good.
#   rejoin (fork issue #8): no pause; the client exits at race tick T (--exit-at, default 600; SSX3_NET_EXIT_AT, a
#     crash) and a second process rejoins its slot (SSX3_NET_RESUME, as the hub's Rejoin Race), takes the rider back
#     from the bot and finishes: passes when the server counts slot 0 absent, the bot drives it and the player takes
#     it back, the rejoin's hashes are good and its Jam line is the server's. Without --desc the race is a Slopestyle
#     Jam at location 6 (the bot rides Super Pipe's slot 0 in before the second process is in: about 12 s).
# Every mode: the results' AUTO is presence at the event's end (round VF, fork issue #8): only slot 1 (the bot's from
# tick 0) is AUTO in the Jam line, the results screen's line (both processes) and the hub's standings (hub_stub.py's
# own parser over the server's log); slot 0, back or never gone, is its own result whatever the bot rode.
# Exit 0: pass; 1: a check failed; 2: usage. DIR holds the logs (game memory never; no disc data).
set -u
. "$(dirname "$0")/../pc/env.sh"   # FORK, WS, DEPS, HARNESS, iso_path (tools/pc/env.sh)
EXE="" OUT="" PORT=37290 SIM="lat=20,jit=5" PAUSES="10:1500,20:9000" MODE=vm EXITAT=600 DESC="" SECS=600
usage() { echo "usage: $0 --exe OUT/ssx3_host --out DIR [--port P] [--sim SIM] [--pauses 'S:MS,...']" \
    "[--mode vm|stop|cut|rejoin] [--exit-at T] [--desc 'KEY VALUE;...'] [--secs S]" >&2; exit 2; }
while [ $# -gt 0 ]; do
    case "$1" in
        --exe) EXE=$2; shift 2 ;;
        --out) OUT=$2; shift 2 ;;
        --port) PORT=$2; shift 2 ;;
        --sim) SIM=$2; shift 2 ;;
        --pauses) PAUSES=$2; shift 2 ;;
        --mode) MODE=$2; shift 2 ;;
        --exit-at) EXITAT=$2; shift 2 ;;
        --desc) DESC=$2; shift 2 ;;
        --secs) SECS=$2; shift 2 ;;
        *) usage ;;
    esac
done
[ -x "$EXE" ] && [ -n "$OUT" ] || usage
[[ "$MODE" =~ ^(vm|stop|cut|rejoin)$ ]] && [[ "$PAUSES" =~ ^[0-9]+:[0-9]+(,[0-9]+:[0-9]+)*$ ]] || usage
[[ "$EXITAT" =~ ^[0-9]+$ ]] || usage
[ "$MODE" = rejoin ] && PAUSES="" && DESC=${DESC:-"location 6;mode 1;event 1"}
ISO=$(iso_path)
[ -n "$ISO" ] || { echo "no disc: SSX3_ISO or tools/.harness/iso_path" >&2; exit 2; }
rm -rf -- "${OUT:?}"; mkdir -p "$OUT/server" "$OUT/user"
cat > "$OUT/base.txt" <<'DESC'
ssx3race 1
location 11
path 2
mode 3
event 2
difficulty 0
race_time 0
bam 1
humans 2
mission 0
ai 0
riders 2
gates 0 1 2 3 4 5
players 0 1 2 3 4 5
seed 0x38e9d689
intro 1
rider_streams 1
stats_max 1
format jam
contact 0
DESC
python3 - "$OUT/base.txt" "$DESC" > "$OUT/race.txt" <<'PY'
import sys
over = [x.strip() for x in sys.argv[2].split(';') if x.strip()]
drop = {o[1:] for o in over if o.startswith('-')}
keys = {o.split()[0]: o for o in over if not o.startswith('-')}
out = [keys.pop(l.split()[0], l.rstrip('\n')) for l in open(sys.argv[1]) if l.split()[0] not in drop]
print('\n'.join(out + [o for o in over if o.split()[0] in keys]))
PY
for s in 0 1 2 3 4 5; do
    ch=4 fl=2; [ $s = 0 ] && ch=5; [ $s = 1 ] && ch=1 fl=3
    printf 'slot %d ctrl %d char %d cheat 0 map 0 flags 0x0%d camera 0 aux 0 name %s\n' "$s" \
        "$([ $s = 1 ] && echo 1 || echo 0)" "$ch" "$fl" 000000000000000000000000
done >> "$OUT/race.txt"
{
    printf '0 0 22=1\n'
    for ((t = 270; t <= 80000; t += 300)); do printf '%d 0 10=1\n%d 0 10=0\n' "$t" "$((t + 30))"; done
} > "$OUT/ride.txt"
# the relay: the client's port + 1 -> the server's port; while OUT/drop holds "up" it drops the client's datagrams,
# "both" both ways (counted in OUT/relay.txt at its end)
python3 - "$PORT" "$OUT" <<'PY' &
import os, select, socket, sys
port, out = int(sys.argv[1]), sys.argv[2]
srv = ('127.0.0.1', port)
s = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
s.bind(('127.0.0.1', port + 1))
client, n = None, {'up': 0, 'down': 0, 'up dropped': 0, 'down dropped': 0}
def flag():
    try:
        return open(os.path.join(out, 'drop')).read().strip()
    except OSError:
        return ''
while not os.path.exists(os.path.join(out, 'relay.stop')):
    if not select.select([s], [], [], 0.2)[0]:
        continue
    d, a = s.recvfrom(4096)
    up = a != srv
    if up:
        client = a
    f, k = flag(), 'up' if up else 'down'
    if (up and f in ('up', 'both')) or (not up and f == 'both'):
        n[k + ' dropped'] += 1
        continue
    n[k] += 1
    if up:
        s.sendto(d, srv)
    elif client:
        s.sendto(d, client)
open(os.path.join(out, 'relay.txt'), 'w').write(', '.join(f'{k} {v}' for k, v in n.items()) + '\n')
PY
trap 'touch "$OUT/relay.stop"' EXIT    # (the relay ends with the script)
common=(SSX3_ISO="$ISO" SSX3_HIDDEN=1 SSX3_AUDIO=null SSX3_GFX=null SSX3_MOVIES=0 SSX3_INTRO_MOVIES=0
        SSX3_STATE_HASH=1 SSX3_NET_LOG=1800 SSX3_CRASH_DIR="$OUT")
# each process writes its own PID before it becomes the game (exec keeps the PID): a pause stops that PID only
run() {   # run NAME DIR UNSET [K=V...]: the game in DIR without UNSET; NAME.log, NAME.pid (its PID), NAME.exit
    local n=$1 d=$2 u=$3; shift 3
    (cd "$d" && timeout "$SECS" sh -c 'echo $$ > "$0"; exec env "$@"' "$OUT/$n.pid" -u "$u" "${common[@]}" "$@" \
        "$EXE" 2> "$OUT/$n.log"; echo $? > "$OUT/$n.exit")
}
run server "$OUT/server" SSX3_CONNECT SSX3_SERVER=127.0.0.1:$PORT SSX3_RACE="$OUT/race.txt" SSX3_DEDICATED=1 \
    SSX3_NET_LOAD_WAIT=8000 SSX3_CTL="$OUT/server.ctl" SSX3_SAVE_DIR="$OUT/server" \
    SSX3_SETTINGS="$OUT/server/settings.ini" SSX3_STATE_HASH_FILE="$OUT/server/hashes.txt" &
sleep 3
user=(SSX3_CONNECT=127.0.0.1:$((PORT + 1)) SSX3_NET_SLOT=0 SSX3_NET_SIM="$SIM" SSX3_NET_PAD="$OUT/ride.txt"
      SSX3_RACE_EXIT=1 SSX3_CTL="$OUT/user.ctl" SSX3_SAVE_DIR="$OUT/user" SSX3_SETTINGS="$OUT/user/settings.ini")
[ "$MODE" = rejoin ] && user+=(SSX3_NET_RESUME="$OUT/user/resume.txt")
# (rejoin: the first process exits at EXITAT, then the second rejoins: one client process at a time)
{ run user "$OUT/user" SSX3_SERVER "${user[@]}" SSX3_STATE_HASH_FILE="$OUT/user/hashes.txt" \
      $([ "$MODE" = rejoin ] && echo "SSX3_NET_EXIT_AT=$EXITAT")
  # (the rejoin straight to the server: a new process has a new address; through the relay's one socket the server
  # would take its connect for the old connection's repeat)
  [ "$MODE" != rejoin ] || run rejoin "$OUT/user" SSX3_SERVER "${user[@]}" SSX3_CONNECT=127.0.0.1:$PORT \
      SSX3_STATE_HASH_FILE="$OUT/user/rejoin.txt"
} &
for ((i = 0; i < SECS; i++)); do
    grep -a -q 'the race starts in' "$OUT/server.log" 2>/dev/null && break
    [ -s "$OUT/server.exit" ] && break
    sleep 1
done
t0=$SECONDS
for p in ${PAUSES//,/ }; do
    at=${p%%:*} ms=${p##*:}
    while [ $((SECONDS - t0)) -lt "$at" ] && [ ! -s "$OUT/server.exit" ]; do sleep 0.2; done
    pid=$(cat "$OUT/server.pid" 2>/dev/null)
    [ -n "$pid" ] && [ ! -s "$OUT/server.exit" ] && [ ! -s "$OUT/user.exit" ] || break
    secs=$(awk -v m="$ms" 'BEGIN { printf "%.3f", m / 1000 }')
    case $MODE in
        vm) echo up > "$OUT/drop"; kill -STOP "$pid"; sleep "$secs"; kill -CONT "$pid"; rm -f -- "$OUT/drop" ;;
        stop) kill -STOP "$pid"; sleep "$secs"; kill -CONT "$pid" ;;
        cut) echo both > "$OUT/drop"; sleep "$secs"; rm -f -- "$OUT/drop" ;;
    esac
    echo "$at s: $MODE for $ms ms (server PID $pid)" >> "$OUT/pauses.txt"
done
procs="server user"; [ "$MODE" = rejoin ] && procs+=" rejoin"
for r in $procs; do
    while [ ! -s "$OUT/$r.exit" ] && [ $((SECONDS - t0)) -lt "$SECS" ]; do sleep 1; done
done
touch "$OUT/relay.stop"
wait
bad=0
fail() { echo "FAIL: $*"; bad=$((bad + 1)); }
U=$OUT/user.log V=$OUT/server.log H=$OUT/user/hashes.txt
[ "$MODE" = rejoin ] && U=$OUT/rejoin.log H=$OUT/user/rejoin.txt
for r in $procs; do
    want=0; [ "$MODE" = rejoin ] && [ $r = user ] && want=9     # (SSX3_NET_EXIT_AT's _exit)
    x=$(cat "$OUT/$r.exit" 2>/dev/null); [ "$x" = $want ] || fail "$r exit '$x'"
done
np=$(echo "$PAUSES" | tr ',' '\n' | grep -c .)
n=$(grep -a -c ' for [0-9]* ms' "$OUT/pauses.txt" 2>/dev/null)
[ "${n:-0}" = "$np" ] || fail "${n:-0} of $np pauses done"
paused=$(grep -a -c 'server: the server was paused' "$V")
fin=$(grep -a -o 'slot 0 crossed the finish line at race tick [0-9]* ([^)]*)' "$V" | head -1)
res='0: score [0-9]*, dnf [0-9], auto [0-9], bot_ticks [0-9]*, spells [0-9]*'
jam=$(grep -a -o 'format jam: .*' "$V" | tail -1 | grep -a -o "$res" | head -1)
[ -n "$fin" ] || fail "slot 0 never crossed the finish line"
[ -n "$jam" ] || fail "no Jam results line"
if [ "$MODE" = vm ] || [ "$MODE" = stop ]; then
    [ "$paused" = "$np" ] || fail "the server logged $paused pauses ($np expected)"
    n=$(grep -a -c -E 'is absent|absent: the bot drives' "$V"); [ "$n" = 0 ] || fail "$n absent line(s)"
    # (round P94: the race's own lines; since round DC2 the server polls its socket while it says the end again,
    # SESSION.md 42, so the client's own goodbye at the end logs "slot 0: a goodbye: the bot drives it": no other
    # take after the race's end)
    n=$(sed -n '/\[race\] the race is over/q;p' "$V" | grep -a -c 'slot 0: [a-z ]*: the bot drives it')
    [ "$n" = 0 ] || fail "the bot took slot 0 $n time(s)"
    n=$(sed -n '/\[race\] the race is over/,$p' "$V" | grep -a 'slot 0: [a-z ]*: the bot drives it' \
        | grep -a -c -v 'slot 0: a goodbye: ')
    [ "$n" = 0 ] || fail "the bot took slot 0 $n time(s) after the race's end (not its goodbye)"
    [[ "$fin" == *"the bot drove 0 ticks"* ]] || fail "slot 0's finish: '$fin'"
    [[ "$jam" == *"auto 0, bot_ticks 0, spells 0" ]] || fail "slot 0's results: '$jam'"
else
    [ "$paused" = 0 ] || fail "the server logged $paused pause(s) of its own"
    grep -a -q 'slot 0 is absent' "$V" || fail "slot 0 was never absent"
    grep -a -q 'slot 0: absent: the bot drives' "$V" || fail "the bot never took slot 0"
    grep -a -q 'server: slot 0: the player from tick' "$V" || fail "slot 0 never came back from the bot"
    [[ "$fin" =~ the\ player\ driving\;\ the\ bot\ drove\ [1-9] ]] || fail "slot 0's finish: '$fin'"
    [[ "$jam" =~ auto\ 0,\ bot_ticks\ [1-9] ]] || fail "slot 0's results: '$jam'"
fi
if [ "$MODE" = rejoin ]; then
    grep -a -q 'SSX3_NET_EXIT_AT: exiting' "$OUT/user.log" || fail "the first process never exited at $EXITAT"
    grep -a -q 'client: rejoining slot 0' "$U" || fail "the second process did not rejoin"
    jr=$(grep -a -o 'format jam: .*' "$U" | tail -1) js=$(grep -a -o 'format jam: .*' "$V" | tail -1)
    [ -n "$js" ] && [ "$jr" = "$js" ] || fail "the Jam lines: server '$js', the rejoin '$jr'"
fi
# fork issue #8: AUTO is presence at the event's end: slot 1 only (the bot's from tick 0), everywhere
for f in "$V" "$U"; do
    a=$(grep -a -o 'results: AUTO for .*' "$f" | tail -1)
    [ "$a" = "results: AUTO for 1" ] || fail "$(basename "$f")'s results screen: '$a' (AUTO for 1 expected)"
done
hub=$(python3 - "$(dirname "$0")" "$V" <<'PY'
import sys, types
sys.path.insert(0, sys.argv[1])
from ssx3hub import races     # (the hub's own standings parser over the server's log)
r = races.Race.__new__(races.Race)
r.log_path, r.event, r.chars = sys.argv[2], "race", [5, 1]
r.humans = [types.SimpleNamespace(id=k + 1, name=f"P{k + 1}") for k in range(2)]
print(" ".join(f"{x['slot']}:{'AUTO' if x['auto'] else 'own'}" for x in sorted(r.standings(), key=lambda x: x["slot"])))
PY
)
[ "$hub" = "0:own 1:AUTO" ] || fail "the hub's AUTO tags: '$hub' (0:own 1:AUTO expected)"
h=$(grep -a -o 'hashes [0-9]* checked, [0-9]* bad' "$U" | tail -1)     # (rejoin: the second process's)
[[ "$h" =~ hashes\ ([0-9]+)\ checked,\ 0\ bad ]] && [ "${BASH_REMATCH[1]}" -gt 0 ] || fail "hashes: '$h'"
# the client's corrected timeline (its ticks as the server's inputs made them) against the server's, from the countdown
tl=$(python3 "$(dirname "$0")/compare_runs.py" --corrected --realtime "$H" "$OUT/server/hashes.txt" | head -1)
[[ "$tl" == *"identical"* ]] || fail "the timelines: $tl"
cat "$OUT/pauses.txt" "$OUT/relay.txt" 2>/dev/null
grep -a -h -E 'server was paused|is absent|the bot drives|is back|the player from tick|caught up' "$V" | cut -c1-160
grep -a -h -E 'RECONNECT|held [0-9]+ ms|the server is silent|longest gap' "$U" | cut -c1-160 | awk '!seen[$0]++'
echo "slot 0: $fin; $jam; client: $h; the hub: $hub"
echo "$tl" | cut -c1-200
[ $bad = 0 ] && echo "RESULT: PASS" || echo "RESULT: FAIL ($bad)"
exit $((bad > 0))
