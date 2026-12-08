#!/bin/bash
# tools/online/heat_start_check.sh: a match's heats start without a desync (round HD, 2026-12-08;
# docs/online/MODES_ONLINE.md 10.6). A Linux loopback of the race server and ONE client (2 processes; plain UDP;
# graphics and audio null; the disc from tools/.harness/iso_path or SSX3_ISO):
#   tools/online/heat_start_check.sh --exe OUT/ssx3_host --out DIR [--port P] [--sim SIM] [--no-force]
#       [--desync N | --rejoin T] [--desc "KEY VALUE;KEY VALUE..."] [--secs S]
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
# --desc: descriptor lines that replace the base's (or are added; "-KEY" removes one): another event, location or
# format (3 heats: the checks are on heat 2's start). --secs: each process's time limit (900).
# Exit 0: pass; 1: a check failed; 2: usage. DIR holds the logs (game memory never; no disc data).
set -u
. "$(dirname "$0")/../pc/env.sh"   # FORK, WS, DEPS, HARNESS, iso_path (tools/pc/env.sh)
EXE="" OUT="" PORT=37190 SIM="lat=130,jit=30" FORCE=1 DESYNC="" REJOIN="" DESC="" SECS=900
usage() { echo "usage: $0 --exe OUT/ssx3_host --out DIR [--port P] [--sim SIM] [--no-force] [--desync N |" \
    "--rejoin T] [--desc 'KEY VALUE;...'] [--secs S]" >&2; exit 2; }
while [ $# -gt 0 ]; do
    case "$1" in
        --exe) EXE=$2; shift 2 ;;
        --out) OUT=$2; shift 2 ;;
        --port) PORT=$2; shift 2 ;;
        --sim) SIM=$2; shift 2 ;;
        --no-force) FORCE=0; shift ;;
        --desync) DESYNC=$2; shift 2 ;;
        --rejoin) REJOIN=$2; shift 2 ;;
        --desc) DESC=$2; shift 2 ;;
        --secs) SECS=$2; shift 2 ;;
        *) usage ;;
    esac
done
[ -x "$EXE" ] && [ -n "$OUT" ] || usage
[ -z "$DESYNC" ] || [ -z "$REJOIN" ] || usage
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
(cd "$OUT/server" && env -u SSX3_CONNECT "${common[@]}" SSX3_SERVER=127.0.0.1:$PORT SSX3_RACE="$OUT/race.txt" \
    SSX3_DEDICATED=1 SSX3_NET_LOAD_WAIT=8000 SSX3_CTL="$OUT/server.ctl" SSX3_SAVE_DIR="$OUT/server" \
    SSX3_SETTINGS="$OUT/server/settings.ini" timeout "$SECS" "$EXE" 2> "$OUT/server.log"
    echo $? > "$OUT/server.exit") &
srv=$!
sleep 3
extra=(); [ "$FORCE" = 1 ] && extra=(SSX3_NET_FORCE_ROLLBACK=lock)
[ -n "$DESYNC" ] && extra+=(SSX3_NET_DESYNC=h+$DESYNC)
[ -n "$REJOIN" ] && extra+=(SSX3_NET_EXIT_AT=$REJOIN SSX3_NET_RESUME="$OUT/user/resume.txt")
client() {   # client NAME [K=V...]: slot 0's process, its log NAME.log
    local n=$1; shift
    (cd "$OUT/user" && env -u SSX3_SERVER "${common[@]}" "$@" SSX3_CONNECT=127.0.0.1:$PORT SSX3_NET_SLOT=0 \
        SSX3_NET_SIM="$SIM" SSX3_NET_PAD="$OUT/ride.txt" SSX3_RACE_EXIT=1 SSX3_CTL="$OUT/user.ctl" \
        SSX3_SAVE_DIR="$OUT/user" SSX3_SETTINGS="$OUT/user/settings.ini" timeout "$SECS" "$EXE" 2> "$OUT/$n.log"
        echo $? > "$OUT/$n.exit")
}
client user "${extra[@]}"
[ -n "$REJOIN" ] && client rejoin SSX3_NET_RESUME="$OUT/user/resume.txt"
for ((i = 0; i < 120; i++)); do [ -s "$OUT/server.exit" ] && break; sleep 1; done
echo exit > "$OUT/server.ctl"           # (the server ends after the match's end; this only hurries a stray one)
wait $srv
bad=0
fail() { echo "FAIL: $*"; bad=$((bad + 1)); }
U=$OUT/user.log V=$OUT/server.log R=$OUT/user.log
[ -n "$REJOIN" ] && R=$OUT/rejoin.log
for r in server user $([ -n "$REJOIN" ] && echo rejoin); do
    want=0; [ -n "$REJOIN" ] && [ $r = user ] && want=9     # (SSX3_NET_EXIT_AT's _exit)
    x=$(cat "$OUT/$r.exit" 2>/dev/null); [ "$x" = $want ] || fail "$r exit '$x'"
done
first() { cat "${@:2}" | grep -a -m1 -E "$1" | cut -c1-150; }
quiet() { cat "$U" "$R" | grep -a -v "the server's bot has our rider"; }     # (a rejoin's own RECONNECTING)
ring='\[rollback\] online: AI tick [0-9]* not in the ring'
n=$(cat "$U" "$R" | grep -a -c "$ring"); [ "$n" = 0 ] || fail "$n 'not in the ring' line(s): $(first "$ring" "$U")"
h2=$(grep -a -o 'client: heat 2 starts at race tick [0-9]*' "$R" | head -1)
[ -n "$h2" ] || fail "heat 2 never started on the client"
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
if [ -n "$REJOIN" ]; then
    grep -a -q 'SSX3_NET_EXIT_AT: exiting' "$U" || fail "the first process never exited at $REJOIN"
    grep -a -q 'client: rejoining slot 0' "$R" || fail "the second process did not rejoin"
    grep -a -q 'server: slot 0 caught up' "$V" || fail "the server never gave slot 0 back"
fi
[ "$FORCE" = 0 ] || [ -n "$REJOIN" ] || grep -a -q 'SSX3_NET_FORCE_ROLLBACK: a rollback' "$U" \
    || fail "the forced rollback never fired"
mu=$(grep -a -o 'match: heats [0-9]*, .*' "$R" | tail -1) ms=$(grep -a -o 'match: heats [0-9]*, .*' "$V" | tail -1)
[ -n "$ms" ] && [ "$mu" = "$ms" ] && [[ "$ms" == *"ended complete"* ]] || fail "match lines: server '$ms', client '$mu'"
h=$(grep -a -o 'hashes [0-9]* checked, [0-9]* bad' "$R" | tail -1)
ok='0'; [ -n "$DESYNC" ] && ok='[01]'      # (the desync's own check is a bad hash)
[[ "$h" =~ hashes\ ([0-9]+)\ checked,\ $ok\ bad ]] && [ "${BASH_REMATCH[1]}" -gt 0 ] || fail "hashes: '$h'"
echo "$h2; forced $(grep -a -c 'SSX3_NET_FORCE_ROLLBACK: a rollback' "$U"); $h"
grep -a -o 'online: [0-9]* rollbacks.*' "$R" | tail -1 | cut -c1-200
grep -a -h -E "heat [0-9]'s start .race tick|resynchronising from|rejoining slot|caught up" "$U" "$R" "$V" \
    | cut -c1-160 | awk '!seen[$0]++'
[ $bad = 0 ] && echo "RESULT: PASS" || echo "RESULT: FAIL ($bad)"
exit $((bad > 0))
