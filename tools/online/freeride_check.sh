#!/bin/bash
# tools/online/freeride_check.sh: two offline Free Ride checks of a Linux host build (round FS1, 2026-12-07;
# notes/online/MODES_ONLINE.md 12.7). Graphics and audio null, lockstep, the disc from tools/.harness/iso_path.
#   tools/online/freeride_check.sh --exe OUT/ssx3_host --out DIR
#  1. hub: the hub race's free ride (Peak 3's backcountry from the top, six humans, riders apart: SSX3_FREEROAM_SPAWN
#     0,3,4,5,6,1) to race tick 17,000: commits load Peak 3's hub and ERA5 while riders ride, and rider 0 rides past
#     ERA5's instances, whose focus scripts add themselves to the multi-particle system ERA5's global scripts make.
#     Passes: no crash (before FS1: cMultiParticleMan::addInst on a null system at about 16,170) and the commits'
#     sections' global scripts logged.
#  2. own: the same backcountry, sync test (K 8, every second rollback mispredicted), local slot 4 (its camera's own
#     stream pauses at AI ticks 46 and 3,539) to race tick 3,700. Passes: every rollback fence follows a commit
#     (before FS1 the stream pauses ended the ring too) and 0 sync test failures.
#  3. six: the same backcountry, sync test, local slot 0, to race tick 3,000; at 600 riders 1-5's locations become
#     0, 2, 3, 4 and 5 (one commit loads five locations: their global scripts' collectibles, about 30 each, overflowed
#     the game's one collect pool of 64 into cWScriptMan::GlobalTables and crashed), at 2,400 the hubs 17-21 (MEM1's
#     six-location run, fr6). Passes: no crash, section script runs logged, every fence a commit's, 0 failures.
# The music crash (FS1's second) needs a client's song to open inside its ring: the 6-human loopback is its check.
# Exit 0: all pass; 1: a check failed; 2: usage. DIR/hub, DIR/own, DIR/six hold the logs.
set -u
. "$(dirname "$0")/../pc/env.sh"   # FORK, WS, DEPS, HARNESS, iso_path (tools/pc/env.sh)
EXE="" OUT=""
while [ $# -gt 0 ]; do
    case "$1" in
        --exe) EXE=$2; shift 2 ;;
        --out) OUT=$2; shift 2 ;;
        *) echo "usage: $0 --exe OUT/ssx3_host --out DIR" >&2; exit 2 ;;
    esac
done
[ -x "$EXE" ] && [ -n "$OUT" ] || { echo "usage: $0 --exe OUT/ssx3_host --out DIR" >&2; exit 2; }
ISO=$(iso_path)
rm -rf -- "${OUT:?}"; mkdir -p "$OUT"
# The inputs: the hub race's descriptor (its six riders' characters and outfits), a six-rider descriptor of Peak 3's
# backcountry from the top, and two ride files (TICK SLOT k=v; forward held, a jump every 300 ticks; the second with
# seeded steering bursts).
cat > "$OUT/hub.race.txt" <<'DESC'
ssx3race 1
location 16
path 0
mode 4
event 12
difficulty 0
race_time 0
bam 1
humans 6
mission 0
ai 0
riders 6
gates 0 1 2 3 4 5
players 0 1 2 3 4 5
seed 0x49f0ea07
intro 1
rider_streams 1
stats_max 1
freeride 1
start 0
session 600
finish 0
host 0
slot 0 ctrl 0 char 4 cheat 0 map 0 flags 0x02 camera 0 aux 0 name 6863796f7500000000000000
slot 1 ctrl 1 char 0 cheat 0 map 0 flags 0x03 camera 0 aux 0 name 506172746e65723100000000
slot 2 ctrl 0 char 8 cheat 0 map 0 flags 0x02 camera 0 aux 0 name 506172746e65723200000000
slot 3 ctrl 0 char 5 cheat 0 map 0 flags 0x03 camera 0 aux 0 name 506172746e65723300000000
slot 4 ctrl 0 char 9 cheat 0 map 0 flags 0x02 camera 0 aux 0 name 506172746e65723400000000
slot 5 ctrl 0 char 6 cheat 0 map 0 flags 0x03 camera 0 aux 0 name 506172746e65723500000000
DESC
python3 -I - "$OUT" <<'PY'
import random, sys
out = sys.argv[1]
L = ["ssx3race 1", "location 16", "path 0", "mode 4", "event 12", "difficulty 0", "race_time 0", "bam 1", "humans 6",
     "mission 0", "ai 0", "riders 6", "gates 0 1 2 3 4 5", "players 0 1 2 3 4 5", "seed 0x00000001", "intro 0",
     "rider_streams 1", "freeride 1", "start 0", "session 150", "finish 0", "end 0"]
for s, ch in enumerate([4, 0, 1, 2, 3, 5]):
    L.append(f"slot {s} ctrl {1 if s == 1 else 0} char {ch} cheat 0 map 0 flags 0x0{2 | (s & 1)} camera 0 aux 0 "
             f"name {'0' * 24}")
open(f"{out}/own.race.txt", "w").write("\n".join(L) + "\n")
def ride(name, ticks, steer):
    ev = []
    for s in range(6):
        rng = random.Random(100 + s)
        ev.append((s * 7, s, "22=1"))
        for t in range(270 + s * 7, ticks, 300):
            ev += [(t, s, "10=1"), (t + 30, s, "10=0")]
        t = 60 + s * 11
        while t < ticks and steer > 0:
            k = rng.choice(["20", "21"]); m = round(rng.uniform(0.3, 1.0) * steer, 2); d = rng.randint(40, 200)
            ev += [(t, s, f"{k}={m}"), (t + d, s, f"{k}=0")]
            t += d + rng.randint(100, 500)
    ev.sort(key=lambda e: (e[0], e[1]))
    open(f"{out}/{name}", "w").write("".join(f"{t} {s} {v}\n" for t, s, v in ev))
ride("hub.ride.txt", 20100, 0.0)
ride("own.ride.txt", 40000, 1.0)
PY
run() {     # run NAME DESC RIDE EXITTICK [K=V...]
    local name=$1 desc=$2 ride=$3 tick=$4; shift 4
    mkdir -p "$OUT/$name/save"
    (cd "$OUT/$name" && timeout -s KILL 2400 env SSX3_ISO="$ISO" SSX3_SAVE_DIR="$OUT/$name/save" \
        SSX3_SETTINGS="$OUT/$name/save/settings.ini" SSX3_HIDDEN=1 SSX3_AUDIO=null SSX3_GFX=null SSX3_MOVIES=0 \
        SSX3_INTRO_MOVIES=0 SSX3_LOCKSTEP=1 SSX3_CLOCK=1070000000 SSX3_STATE_HASH=1 \
        SSX3_STATE_HASH_FILE="$OUT/$name/hashes.txt" SSX3_EXIT_TICK="$tick" SSX3_RACE_EXIT=1 SSX3_CTL="$OUT/$name/ctl" \
        SSX3_RACE="$OUT/$desc" SSX3_RACE_SLOT=0 SSX3_LOCAL_PAD="$OUT/$ride" SSX3_REMOTE_PAD="$OUT/$ride" \
        SSX3_TICK_LOG=600 SSX3_WORLD_POOLS=1 SSX3_FREEROAM_SPAWN=0,3,4,5,6,1 "$@" "$EXE" > /dev/null 2> "$OUT/$name/log"
     echo $? > "$OUT/$name/exit")
}
run hub hub.race.txt hub.ride.txt 17000 &
run own own.race.txt own.ride.txt 3700 SSX3_SYNCTEST=8 SSX3_SYNCTEST_WRONG=2 SSX3_RACE_SLOT=4 &
run six own.race.txt own.ride.txt 3000 SSX3_SYNCTEST=8 SSX3_SYNCTEST_WRONG=2 \
    SSX3_FREEROAM_PLACE=600:1:0,600:2:2,600:3:3,600:4:4,600:5:5,2400:1:17,2400:2:18,2400:3:19,2400:4:20,2400:5:21 &
wait
fail=0
h=$OUT/hub/log
crash=$(grep -c '^\[crash\]' "$h"); scripts=$(grep -c 'the global world scripts of sections' "$h")
if [ "$(cat "$OUT/hub/exit")" = 0 ] && [ "$crash" = 0 ] && [ "$scripts" -gt 0 ]; then r=PASS; else r=FAIL; fail=1; fi
echo "hub: $r (exit $(cat "$OUT/hub/exit"), crashes $crash, section script runs $scripts)"
o=$OUT/own/log
fences=$(grep -c 'fence at frame' "$o"); commits=$(grep -c 'commit [0-9]* (decided' "$o")
failures=$(grep -o '[0-9]* failures' "$o" | tail -1 | cut -d' ' -f1)
if [ "$(cat "$OUT/own/exit")" = 0 ] && [ "$fences" = "$commits" ] && [ "${failures:-x}" = 0 ]; then r=PASS
else r=FAIL; fail=1; fi
echo "own: $r (exit $(cat "$OUT/own/exit"), ring fences $fences, commits $commits, sync test failures ${failures:-?})"
x=$OUT/six/log
crash=$(grep -c '^\[crash\]' "$x"); scripts=$(grep -c 'the global world scripts of sections' "$x")
fences=$(grep -c 'fence at frame' "$x"); commits=$(grep -c 'commit [0-9]* (decided' "$x")
failures=$(grep -o '[0-9]* failures' "$x" | tail -1 | cut -d' ' -f1)
if [ "$(cat "$OUT/six/exit")" = 0 ] && [ "$crash" = 0 ] && [ "$scripts" -gt 0 ] && [ "$fences" = "$commits" ] \
    && [ "${failures:-x}" = 0 ]; then r=PASS; else r=FAIL; fail=1; fi
echo "six: $r (exit $(cat "$OUT/six/exit"), crashes $crash, section script runs $scripts, fences $fences, commits" \
     "$commits, sync test failures ${failures:-?})"
exit $fail
