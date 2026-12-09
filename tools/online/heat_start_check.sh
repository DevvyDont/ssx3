#!/bin/bash
# tools/online/heat_start_check.sh: a match's heats start without a desync (round HD, 2026-12-08;
# docs/online/MODES_ONLINE.md 10.6). A Linux loopback of the race server and ONE client (2 processes; plain UDP;
# graphics and audio null; the disc from tools/.harness/iso_path or SSX3_ISO):
#   tools/online/heat_start_check.sh --exe OUT/ssx3_host --out DIR [--port P] [--sim SIM] [--no-force]
#       [--desync N | --rejoin T | --spectate T] [--end-gap] [--desc "KEY VALUE;KEY VALUE..."] [--secs S]
# The race: a 2-heat Super Pipe Jam at The Junction (location 11, best heat), humans 2. Slot 1 never connects, so
# the server's bot drives it from tick 0 (each heat's first tick carries its AUTO flag, which the client predicts
# without). The client is slot 0, conditioned (SIM, default lat=130,jit=30: the user's second PC over the internet),
# riding forward with a jump every 5 s. SSX3_NET_FORCE_ROLLBACK=lock (unless --no-force) makes each tick of a heat's
# lockstep ask for a one-tick rollback: the correction a slow client has due when heat 1 ends.
# Before HD: heat 1's tick 0 was a rollback past the ring (a desync at the start), and heat 1's last correction
# outlived the ring and was read by heat 2's first frame as a rollback past the ring (the user's desync at heat 2's
# second tick, which dropped a hub player to the lobby).
# Passes: no "not in the ring" line and no desync (client or server), both heats started, the forced rollback fired
# (unless --no-force), the match line the same on both and "ended complete", 0 bad hashes.
# --desync N: the client moves its rider N ticks into heat 2 (SSX3_NET_DESYNC=h+N); passes when that one desync is
# recovered from the snapshot of heat 2's start (no reload, no second desync) and the match ends as above.
# --rejoin T: the client exits at race tick T without a goodbye (SSX3_NET_EXIT_AT, a crash) and a second process
# rejoins its slot (SSX3_NET_RESUME, as the hub's Rejoin Race); passes when it catches up into heat 2, takes its
# rider back and the match ends as above, with 0 bad hashes on the second process.
# --end-gap (round HE, fork issue #22): the server ends the match (told to exit by SSX3_CTL: its goodbye) while a
# process waits between heats: the client, 2 s into heat 1's card (the server's card held: SSX3_HEAT_CARD_MS
# =60000); with --spectate T a spectator in the rejoin's place (T in heat 1), the same; with --rejoin T (T in heat 2)
# the rejoin, as its catch-up from tick 0 begins (the match over while it still catches up: it goes on to heat 1's
# end with the frames it has, and waits there). Passes when that process gets to heat 1's end, then leaves the race
# at the goodbye (the match's results so far, "ended by the host", back to the front end), with no desync and 0 bad
# hashes; it is then told to exit (its SSX3_CTL). Before round HE it stayed between heats (told to exit after 20 s;
# a rejoin 120 s).
# --spectate T (with --end-gap): the client exits at race tick T as --rejoin's, and a spectator connects instead.
# --desc: descriptor lines that replace the base's (or are added; "-KEY" removes one): another event, location or
# format (3 heats: the checks are on heat 2's start). --secs: each process's time limit (900).
# Exit 0: pass; 1: a check failed; 2: usage. DIR holds the logs (game memory never; no disc data).
set -u
. "$(dirname "$0")/../pc/env.sh"   # FORK, WS, DEPS, HARNESS, iso_path (tools/pc/env.sh)
EXE="" OUT="" PORT=37190 SIM="lat=130,jit=30" FORCE=1 DESYNC="" REJOIN="" SPECT="" GAP="" DESC="" SECS=900
usage() { echo "usage: $0 --exe OUT/ssx3_host --out DIR [--port P] [--sim SIM] [--no-force] [--desync N |" \
    "--rejoin T | --spectate T] [--end-gap] [--desc 'KEY VALUE;...'] [--secs S]" >&2; exit 2; }
while [ $# -gt 0 ]; do
    case "$1" in
        --exe) EXE=$2; shift 2 ;;
        --out) OUT=$2; shift 2 ;;
        --port) PORT=$2; shift 2 ;;
        --sim) SIM=$2; shift 2 ;;
        --no-force) FORCE=0; shift ;;
        --desync) DESYNC=$2; shift 2 ;;
        --rejoin) REJOIN=$2; shift 2 ;;
        --spectate) SPECT=$2; shift 2 ;;
        --end-gap) GAP=1; shift ;;
        --desc) DESC=$2; shift 2 ;;
        --secs) SECS=$2; shift 2 ;;
        *) usage ;;
    esac
done
[ -x "$EXE" ] && [ -n "$OUT" ] || usage
[ -z "$DESYNC" ] || [ -z "$REJOIN" ] || usage
[ -z "$SPECT" ] || { [ -n "$GAP" ] && [ -z "$DESYNC$REJOIN" ]; } || usage
[ -z "$GAP" ] || [ -z "$DESYNC" ] || usage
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
heats 2
heat_score best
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
common=(SSX3_ISO="$ISO" SSX3_HIDDEN=1 SSX3_AUDIO=null SSX3_GFX=null SSX3_MOVIES=0 SSX3_INTRO_MOVIES=0
        SSX3_STATE_HASH=1 SSX3_NET_LOG=1800 SSX3_CRASH_DIR="$OUT")
sx=(); [ -n "$GAP" ] && [ -z "$REJOIN" ] && sx=(SSX3_HEAT_CARD_MS=60000)   # (--end-gap: the card outlasts the wait)
(cd "$OUT/server" && env -u SSX3_CONNECT "${common[@]}" "${sx[@]}" SSX3_SERVER=127.0.0.1:$PORT \
    SSX3_RACE="$OUT/race.txt" SSX3_DEDICATED=1 SSX3_NET_LOAD_WAIT=8000 SSX3_CTL="$OUT/server.ctl" \
    SSX3_SAVE_DIR="$OUT/server" SSX3_SETTINGS="$OUT/server/settings.ini" timeout "$SECS" "$EXE" 2> "$OUT/server.log"
    echo $? > "$OUT/server.exit") &
srv=$!
sleep 3
extra=(); [ "$FORCE" = 1 ] && extra=(SSX3_NET_FORCE_ROLLBACK=lock)
[ -n "$DESYNC" ] && extra+=(SSX3_NET_DESYNC=h+$DESYNC)
[ -n "$REJOIN" ] && extra+=(SSX3_NET_EXIT_AT=$REJOIN SSX3_NET_RESUME="$OUT/user/resume.txt")
[ -n "$SPECT" ] && extra+=(SSX3_NET_EXIT_AT=$SPECT)
client() {   # client NAME [K=V...]: slot 0's process (the K=V last: a spectator's empty slot), its log NAME.log
    local n=$1; shift
    (cd "$OUT/user" && env -u SSX3_SERVER "${common[@]}" SSX3_CONNECT=127.0.0.1:$PORT SSX3_NET_SLOT=0 \
        SSX3_NET_SIM="$SIM" SSX3_NET_PAD="$OUT/ride.txt" SSX3_RACE_EXIT=1 SSX3_CTL="$OUT/user.ctl" \
        SSX3_SAVE_DIR="$OUT/user" SSX3_SETTINGS="$OUT/user/settings.ini" "$@" timeout "$SECS" "$EXE" 2> "$OUT/$n.log"
        echo $? > "$OUT/$n.exit")
}
W=$OUT/user.log      # (--end-gap: the process that waits between heats)
[ -n "$REJOIN" ] && W=$OUT/rejoin.log
[ -n "$SPECT" ] && W=$OUT/spectate.log
left='back to the menus|aborted at its barrier: back to the front end'     # (the race left: the leave, the abort)
gend='heat 1 of [0-9]* over (at |\()race tick [0-9]*|heat 1 over at race tick [0-9]*: waiting'   # (held: unconfirmed)
gap() {   # round HE: the server told to exit while W waits between heats (a rejoin: as its catch-up begins)
    local i=0 at='heat 1 of [0-9]* over (race tick' hold=2 wait=100
    [ -n "$REJOIN" ] && at='start: race tick 0 = AI tick' hold=0 wait=600
    until grep -a -q "$at" "$W" 2> /dev/null || [ -s "${W%.log}.exit" ] || [ $((i++)) -ge $((SECS * 5)) ]; do
        sleep 0.2
    done
    sleep $hold
    echo exit > "$OUT/server.ctl"
    i=0; until [ -s "$OUT/server.exit" ] || [ $((i++)) -ge 100 ]; do sleep 0.2; done
    i=0; until grep -a -q -E "$left" "$W" || [ $((i++)) -ge $wait ]; do sleep 0.2; done
    sleep 2
    echo exit > "$OUT/user.ctl"
}
[ -n "$GAP" ] && { gap & gw=$!; }
client user "${extra[@]}"
[ -n "$REJOIN" ] && client rejoin SSX3_NET_RESUME="$OUT/user/resume.txt"
[ -n "$SPECT" ] && client spectate SSX3_NET_SPECTATE=1 SSX3_NET_SLOT=
[ -n "$GAP" ] && wait $gw
for ((i = 0; i < 120; i++)); do [ -s "$OUT/server.exit" ] && break; sleep 1; done
echo exit > "$OUT/server.ctl"           # (the server ends after the match's end; this only hurries a stray one)
wait $srv
bad=0
fail() { echo "FAIL: $*"; bad=$((bad + 1)); }
U=$OUT/user.log V=$OUT/server.log R=$W
who=${W##*/} who=${who%.log}
for r in server user $([ -n "$REJOIN" ] && echo rejoin) $([ -n "$SPECT" ] && echo spectate); do
    want=0; [ -n "$REJOIN$SPECT" ] && [ $r = user ] && want=9     # (SSX3_NET_EXIT_AT's _exit)
    x=$(cat "$OUT/$r.exit" 2>/dev/null); [ "$x" = $want ] || fail "$r exit '$x'"
done
first() { cat "${@:2}" | grep -a -m1 -E "$1" | cut -c1-150; }
quiet() {   # (a rejoin's or a spectator's own RECONNECTING)
    cat "$U" "$R" | grep -a -v -e "the server's bot has our rider" -e "catching up to watch"
}
ring='\[rollback\] online: AI tick [0-9]* not in the ring'
n=$(cat "$U" "$R" | grep -a -c "$ring"); [ "$n" = 0 ] || fail "$n 'not in the ring' line(s): $(first "$ring" "$U")"
h2=$(grep -a -o 'client: heat 2 starts at race tick [0-9]*' "$R" | head -1)
card=$(grep -a -o -E "$gend" "$R" | head -1)
if [ -n "$GAP" ]; then
    # round HE: W on heat 1's card, the server's exit (its goodbye) before its heat 2, and W out of the race at it
    [ -n "$card" ] || fail "$who never reached heat 1's end"
    grep -a -q 'SSX3_CTL: exit' "$V" || fail "the server was never told to exit"
    n=$(grep -a -c 'heat 2 of [0-9]*: the clock' "$V")     # (a rejoin's: in heat 2)
    [ "$n" = 0 ] || [ -n "$REJOIN" ] || fail "the server's heat 2 began before its exit"
    grep -a -q 'the server said goodbye' "$R" || fail "$who never had the server's goodbye"
    [ -z "$h2" ] || fail "$who started heat 2 after the server's goodbye"
    ended=$(first 'the match is ended by the host .*' "$R") back=$(first "$left" "$R")
    [ -n "$ended" ] && [ -n "$back" ] || fail "$who stayed between heats after the server's goodbye (then told to" \
        "exit)"
    mu=$(grep -a -o 'match: heats [0-9]*, .*' "$R" | tail -1)
    [[ "$mu" == *"played 1,"*"ended by the host"* ]] || fail "$who's match line (the results so far): '$mu'"
else
    [ -n "$h2" ] || fail "heat 2 never started on the client"
fi
pat='RECONNECTING|resynchronising|a rollback past the ring|back to the hub|is reloaded'
if [ -n "$DESYNC" ]; then
    grep -a -q 'SSX3_NET_DESYNC: our rider moved' "$U" || fail "the forced desync never fired"
    grep -a -q "resynchronising from the snapshot of race tick ${h2##* } " "$U" \
        || fail "no resynchronisation from heat 2's start: $(first "$pat" "$U")"
    n=$(grep -a -c -E 'is reloaded|back to the hub' "$U"); [ "$n" = 0 ] || fail "$(first 'reloaded|hub' "$U")"
    n=$(grep -a -c 'DESYNC' "$V"); [ "$n" = 1 ] || fail "the server saw $n desyncs (1 expected)"
    grep -a -q 'server: slot 0 caught up' "$V" || fail "the server never gave slot 0 back"
else
    n=$(quiet | grep -a -c -E "$pat"); [ "$n" = 0 ] || fail "the client desynchronised: $(quiet | first "$pat" -)"
    n=$(grep -a -c 'DESYNC' "$V"); [ "$n" = 0 ] || fail "the server saw $n desync(s): $(first DESYNC "$V")"
fi
if [ -n "$REJOIN$SPECT" ]; then
    grep -a -q 'SSX3_NET_EXIT_AT: exiting' "$U" || fail "the first process never exited at $REJOIN$SPECT"
fi
if [ -n "$REJOIN" ]; then
    grep -a -q 'client: rejoining slot 0' "$R" || fail "the second process did not rejoin"
    [ -n "$GAP" ] || grep -a -q 'server: slot 0 caught up' "$V" || fail "the server never gave slot 0 back"
fi
[ -z "$SPECT" ] || grep -a -q 'server: .* watches (spectator' "$V" || fail "the spectator never watched"
[ "$FORCE" = 0 ] || [ -n "$REJOIN$SPECT" ] || grep -a -q 'SSX3_NET_FORCE_ROLLBACK: a rollback' "$U" \
    || fail "the forced rollback never fired"
if [ -z "$GAP" ]; then
    mu=$(grep -a -o 'match: heats [0-9]*, .*' "$R" | tail -1) ms=$(grep -a -o 'match: heats [0-9]*, .*' "$V" | tail -1)
    [ -n "$ms" ] && [ "$mu" = "$ms" ] && [[ "$ms" == *"ended complete"* ]] \
        || fail "match lines: server '$ms', client '$mu'"
fi
h=$(grep -a -o 'hashes [0-9]* checked, [0-9]* bad' "$R" | tail -1)
ok='0'; [ -n "$DESYNC" ] && ok='[01]'      # (the desync's own check is a bad hash)
[[ "$h" =~ hashes\ ([0-9]+)\ checked,\ $ok\ bad ]] && [ "${BASH_REMATCH[1]}" -gt 0 ] || fail "hashes: '$h'"
echo "${h2:-$card}; forced $(grep -a -c 'SSX3_NET_FORCE_ROLLBACK: a rollback' "$U"); $h"
grep -a -o 'online: [0-9]* rollbacks.*' "$R" | tail -1 | cut -c1-200
grep -a -h -E "heat [0-9]'s start .race tick|resynchronising from|rejoining slot|caught up" "$U" "$R" "$V" \
    | cut -c1-160 | awk '!seen[$0]++'
[ -z "$GAP" ] || grep -a -h -E "said goodbye|match is ended by the host|$left" "$R" | cut -c1-160
[ $bad = 0 ] && echo "RESULT: PASS" || echo "RESULT: FAIL ($bad)"
exit $((bad > 0))
