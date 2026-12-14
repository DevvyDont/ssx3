#!/bin/bash
# tools/online/load_test.sh: an online race under rollback load, on this PC's loopback (round NC, 2026-12-13;
# docs/online/SESSION.md section 40). Linux host builds, plain UDP, graphics and audio null (headless), the disc from
# tools/.harness/iso_path or SSX3_ISO. A race server (SSX3_DEDICATED) and 3 clients (4 game processes), 3 humans and
# 3 AI riders, each client's pad scripted (SSX3_NET_PAD) and its link conditioned (SSX3_NET_SIM):
#   tools/online/load_test.sh --exe OUT/ssx3_host --out DIR [--port P] [--pads human|every] [--secs S]
#       [--client N "SIM" "K=V ..."] [--all "K=V ..."] [--desc "KEY VALUE;KEY VALUE..."]
#       [--mount MOUNT --pack tricky|ssx --engine NAME] [--seed N]
# The clients by default (modelled on the user's three-client 0.7.1 race, SESSION.md section 40):
#   0  "fast"  lat=30 (a fast PC near the server)
#   1  "far"   lat=100,jit=6 (a tester at 100 ms)
#   2  "slow"  lat=100,jit=6 and SSX3_NET_SLOW=1000,6000 (a slow machine: 1 ms of CPU burned per simulated tick, 6 ms
#      more per first-run tick: about 1.35 ms a re-simulated tick here, the tester's 1.34-1.42 ms)
# --client N SIM ENV replaces client N's link and environment (ENV: extra K=V words, e.g. "SSX3_NET_COALESCE=0");
# --all ENV goes to every client (after theirs). The pads (python, seeded per slot): every pad holds the stick
# forward (22=1) and jumps every 3-5 s (Cross, 10); "human" (default) moves the left stick on about 45% of the ticks
# (a random walk of small steps, the user's measured rate: docs/online/INPUT_STATS.md) with a trick button now and
# then; "every" changes the stick on every tick (the worst case). The pads go on after a rider's finish (a player
# mashing while spectating). The race: Snow Jam (location 0), or --mount's imported course (its race world; the
# descriptor's track line with the content hash, as track_check.sh's). --desc replaces descriptor lines (or adds;
# "-KEY" drops one). Each process stops at the race's end (SSX3_RACE_EXIT) or after S seconds (default 600).
# The report (DIR/report.txt, also printed): per client, from its log: rollbacks/s and re-simulated ticks/s over the
# race, the rollback work a frame (pc/net/rollback's "per frame in all" over its 600-frame windows: their mean of
# means, and the largest), catch-up ticks, holds, hashes checked / bad, desyncs; the coalescing level's ticks, the
# corrections from finished riders, the depth's parts (pc/net/netgame's race line). The server writes the race's
# input log (DIR/server/race.ssx3il: tools/online/finish_input_check.py). Exit 0: every process exited 0
# with 0 bad hashes and no desync; 1: not; 2: usage. DIR holds the logs (game memory never; no disc data).
set -u
. "$(dirname "$0")/../pc/env.sh"   # FORK, WS, DEPS, HARNESS, iso_path (tools/pc/env.sh)
EXE="" OUT="" PORT=37420 PADS=human SECS=600 ALL="" DESC="" MOUNT="" PACK="" ENGINE="" SEED=1
SIMS=("lat=30" "lat=100,jit=6" "lat=100,jit=6")
ENVS=("" "" "SSX3_NET_SLOW=1000,6000")
NAMES=(fast far slow)
usage() { echo "usage: $0 --exe OUT/ssx3_host --out DIR [--port P] [--pads human|every] [--secs S]" \
    "[--client N SIM ENV] [--all ENV] [--desc 'KEY VALUE;...'] [--mount M --pack P --engine NAME] [--seed N]" >&2
    exit 2; }
while [ $# -gt 0 ]; do
    case "$1" in
        --exe) EXE=$2; shift 2 ;;
        --out) OUT=$2; shift 2 ;;
        --port) PORT=$2; shift 2 ;;
        --pads) PADS=$2; shift 2 ;;
        --secs) SECS=$2; shift 2 ;;
        --client) [ $# -ge 4 ] && [[ "$2" =~ ^[012]$ ]] || usage; SIMS[$2]=$3; ENVS[$2]=$4; shift 4 ;;
        --all) ALL=$2; shift 2 ;;
        --desc) DESC=$2; shift 2 ;;
        --mount) MOUNT=$2; shift 2 ;;
        --pack) PACK=$2; shift 2 ;;
        --engine) ENGINE=$2; shift 2 ;;
        --seed) SEED=$2; shift 2 ;;
        *) usage ;;
    esac
done
[ -x "$EXE" ] && [ -n "$OUT" ] || usage
case $PADS in human|every) ;; *) usage ;; esac
[ -z "$MOUNT" ] || { [ -n "$ENGINE" ] && [[ "$PACK" =~ ^(tricky|ssx)$ ]]; } || usage
ISO=$(iso_path)
[ -n "$ISO" ] || { echo "no disc: SSX3_ISO or tools/.harness/iso_path" >&2; exit 2; }
rm -rf -- "${OUT:?}"; mkdir -p "$OUT/server" "$OUT/c0" "$OUT/c1" "$OUT/c2"
OUT=$(cd "$OUT" && pwd)

# the descriptor: Snow Jam (or the imported course's race world), 3 humans + 3 AI
loc=0 track=""
if [ -n "$MOUNT" ]; then
    hash=$(python3 -I - "$MOUNT" "$ENGINE" <<'PY'
import hashlib, os, sys
mount, engine = sys.argv[1], sys.argv[2]
wd = os.path.join(mount, "DATA", "WORLDS")
names = [engine + s for s in (".JSON", ".SSH", "_F.BIG", "_R.BIG", "_S.BIG")]
h = hashlib.blake2b(digest_size=32)
for name in sorted((n for n in names if os.path.isfile(os.path.join(wd, n))), key=lambda n: n.encode()):
    data = open(os.path.join(wd, name), "rb").read()
    h.update(name.encode() + b"\0" + len(data).to_bytes(8, "little") + data)
print(h.hexdigest())
PY
)
    loc=22 track="track $PACK $ENGINE race $hash"
fi
{
    printf 'ssx3race 1\nlocation %d\npath 2\nmode 0\nevent 0\ndifficulty 0\nrace_time 0\nbam 1\nhumans 3\n' $loc
    printf 'mission 0\nai 3\nriders 6\ngates 0 1 2 3 4 5\nplayers 0 1 2 3 4 5\nseed 0x%08x\nintro 1\n' "$SEED"
    printf 'rider_streams 1\nstats_max 1\n'
    [ -z "$track" ] || echo "$track"
} > "$OUT/base.txt"
python3 -I - "$OUT/base.txt" "$DESC" > "$OUT/race.txt" <<'PY'
import sys
over = [x.strip() for x in sys.argv[2].split(';') if x.strip()]
drop = {o[1:] for o in over if o.startswith('-')}
keys = {o.split()[0]: o for o in over if not o.startswith('-')}
out = [keys.pop(l.split()[0], l.rstrip('\n')) for l in open(sys.argv[1]) if l.split()[0] not in drop]
print('\n'.join(out + [o for o in over if o.split()[0] in keys]))
PY
chars=(4 0 1 2 3 5)
for s in 0 1 2 3 4 5; do
    ch=4 fl=2; [ $s -lt 3 ] && ch=${chars[$s]} fl=$((2 | (s & 1)))
    printf 'slot %d ctrl %d char %d cheat 0 map 0 flags 0x0%d camera 0 aux 0 name %s\n' "$s" \
        "$([ $s = 1 ] && echo 1 || echo 0)" "$ch" "$fl" 000000000000000000000000
done >> "$OUT/race.txt"

# the pads: pc/net/race's input format ("tick slot k=v ...", a value held until changed)
python3 -I - "$OUT" "$PADS" "$SEED" <<'PY'
import os, random, sys
out, kind, seed = sys.argv[1], sys.argv[2], int(sys.argv[3])
TICKS = 60 * 60 * 12                    # 12 minutes of pad: past any race's end
for slot in range(3):
    rnd = random.Random(seed * 1000 + slot)
    lines = ["0 %d 22=1" % slot]
    lx, jump_at, jump_end, trick_end = 0.0, rnd.randint(180, 300), -1, -1
    for t in range(1, TICKS):
        ch = []
        if kind == "every" or rnd.random() < 0.45:
            step = rnd.choice((-1, 1)) * rnd.choice((0.03, 0.06, 0.1))
            lx = max(-0.45, min(0.45, lx * 0.9 + step))
            if kind == "every" and abs(lx) < 0.015:
                lx = 0.03
            q = round(lx, 3)
            ch += ["20=%g" % (max(0.0, -q)), "21=%g" % (max(0.0, q))]
        if t == jump_at:
            ch.append("10=1")
            jump_end = t + rnd.randint(8, 40)
            jump_at = t + rnd.randint(180, 300)
        elif t == jump_end:
            ch.append("10=0")
        if trick_end < 0 and rnd.random() < 0.004:
            ch.append("%d=1" % rnd.choice((8, 9, 11, 12, 13)))
            trick_end = t + rnd.randint(4, 20)
        elif t == trick_end:
            ch += ["%d=0" % k for k in (8, 9, 11, 12, 13)]
            trick_end = -1
        if ch:
            lines.append("%d %d %s" % (t, slot, " ".join(ch)))
    with open(os.path.join(out, "pad%d.txt" % slot), "w") as f:
        f.write("\n".join(lines) + "\n")
PY

sm=(); [ -n "$MOUNT" ] && sm=(SSX3_MOUNTS="$MOUNT")
common=(SSX3_ISO="$ISO" SSX3_HIDDEN=1 SSX3_AUDIO=null SSX3_GFX=null SSX3_MOVIES=0 SSX3_INTRO_MOVIES=0
        SSX3_NET_LOG=1800 SSX3_CRASH_DIR="$OUT" "${sm[@]}")
(cd "$OUT/server" && env -u SSX3_CONNECT "${common[@]}" SSX3_SERVER=127.0.0.1:$PORT SSX3_RACE="$OUT/race.txt" \
    SSX3_DEDICATED=1 SSX3_NET_LOAD_WAIT=30000 SSX3_RACE_EXIT=1 SSX3_CTL="$OUT/server.ctl" \
    SSX3_NET_INPUT_LOG="$OUT/server/race.ssx3il" \
    SSX3_SAVE_DIR="$OUT/server" SSX3_SETTINGS="$OUT/server/settings.ini" timeout "$SECS" "$EXE" 2> "$OUT/server.log"
    echo $? > "$OUT/server.exit") &
srv=$!
sleep 2
pids=()
for n in 0 1 2; do
    # shellcheck disable=SC2206
    extra=(${ENVS[$n]} $ALL)
    (cd "$OUT/c$n" && env -u SSX3_SERVER "${common[@]}" SSX3_CONNECT=127.0.0.1:$PORT SSX3_NET_SLOT=$n \
        SSX3_NET_SIM="${SIMS[$n]}" SSX3_NET_PAD="$OUT/pad$n.txt" SSX3_RACE_EXIT=1 SSX3_CTL="$OUT/c$n.ctl" \
        SSX3_SAVE_DIR="$OUT/c$n" SSX3_SETTINGS="$OUT/c$n/settings.ini" "${extra[@]}" timeout "$SECS" "$EXE" \
        2> "$OUT/c$n.log"; echo $? > "$OUT/c$n.exit") &
    pids+=($!)
done
wait "${pids[@]}"
for ((i = 0; i < 60; i++)); do [ -s "$OUT/server.exit" ] && break; sleep 1; done
echo exit > "$OUT/server.ctl"
wait $srv

python3 -I - "$OUT" "${NAMES[@]}" "${SIMS[@]}" "${ENVS[@]}" <<'PY' | tee "$OUT/report.txt"
import os, re, sys
out = sys.argv[1]
names, sims, envs = sys.argv[2:5], sys.argv[5:8], sys.argv[8:11]
bad = 0
def ex(name):
    try:
        return open(os.path.join(out, name + ".exit")).read().strip()
    except OSError:
        return "?"
print("load test: %s" % out)
sx = ex("server")
srv = open(os.path.join(out, "server.log"), errors="replace").read()
desync_srv = len(re.findall(r"DESYNC", srv))
print("server: exit %s, desyncs seen %d" % (sx, desync_srv))
bad += sx != "0" or desync_srv > 0
for n in range(3):
    log = open(os.path.join(out, "c%d.log" % n), errors="replace").read()
    x = ex("c%d" % n)
    win = re.findall(r"\[rollback\] last frames: (\d+) frames, (\d+) rollbacks \((\d+) frames", log)
    per = re.findall(r"per frame in all ([\d.]+) ms \(max ([\d.]+)\)", log)
    fin = re.findall(r"\[net\] client at tick (\d+) \(confirmed -?\d+\): (.*)", log)
    race = re.findall(r"\[net\] client: rollbacks, the race \((\d+) ticks\): (.*)", log)
    line = fin[-1][1] if fin else ""
    ticks = int(fin[-1][0]) if fin else 0
    def num(pat, s=line, d=-1):
        m = re.search(pat, s)
        return int(m.group(1)) if m else d
    rb = num(r"rollbacks done (\d+)")
    fr = num(r"rollbacks done \d+ \((\d+) frames\)")
    cu = num(r"catch-up ticks (\d+)")
    holds = num(r"holds (\d+)")
    chk = num(r"hashes (\d+) checked")
    hb = num(r"(\d+) bad")
    ds = num(r"desyncs (\d+)")
    secs = ticks / 59.94 if ticks else 0
    avg = sum(float(a) for a, _ in per) / len(per) if per else 0.0
    mx = max((float(b) for _, b in per), default=0.0)
    # the race windows only: those with rollbacks
    rw = [(float(a), float(b)) for (f, r, _), (a, b) in zip(win, per) if int(r) > 0]
    ravg = sum(a for a, _ in rw) / len(rw) if rw else 0.0
    print("client %d (%s; %s; %s): exit %s, race ticks %d" % (n, names[n], sims[n], envs[n] or "-", x, ticks))
    if secs:
        print("  rollbacks %.1f/s, re-simulated ticks %.1f/s; rollback work a frame: mean %.2f ms over the race's "
              "windows (%.2f over all), max %.2f ms; catch-up ticks %d, holds %d; hashes %d checked, %d bad, "
              "desyncs %d" % (rb / secs, fr / secs, ravg, avg, mx, cu, holds, chk, hb, ds))
    if race:
        r = race[-1][1]
        m = re.search(r"coalescing (\w+), level now \d \(ticks at 1/2/3/4: ([\d/]+)\)", r)
        w = re.search(r"work a frame that rolled back ([\d.]+) ms \(max ([\d.]+)\), a tick ([\d.]+) ms", r)
        d = re.search(r"depth seen ([\d.]+) = rtt ([\d.]+) \+ send ([\d.]+) \+ lead (-?[\d.]+) \+ wait ([\d.]+) ms "
                      r"\((-?[\d.]+) ticks\)", r)
        mo = re.search(r"the model: a tick ([\d.]+) ms, a rollback's fixed part ([\d.]+) ms", r)
        c = re.search(r"corrections (\d+), of finished riders (\d+)", r)
        ne = re.search(r"past the line sent neutral (\d+)", r)
        print("  coalescing %s (ticks at levels 1/2/3/4: %s); netgame's estimate: work a rolling-back frame %s ms "
              "(max %s), %s ms a tick; a re-simulated tick %s ms" % (m.group(1) if m else "?", m.group(2) if m else "?",
              w.group(1) if w else "?", w.group(2) if w else "?", w.group(3) if w else "?",
              mo.group(1) if mo else "?"))
        if d:
            print("  depth %s ticks seen = rtt %s + send %s + lead %s + wait %s ms (%s ticks)" % d.groups())
        print("  corrections %s, of finished riders %s; sent neutral past the line %s" % (
            c.group(1) if c else "?", c.group(2) if c else "?", ne.group(1) if ne else "?"))
    bad += x != "0" or hb != 0 or ds != 0 or chk <= 0
print("finishes (server): " + ", ".join("slot %s at %s" % f for f in
      re.findall(r"slot (\d) crossed the finish line at race tick (\d+)", srv)))
print("RESULT: %s" % ("PASS" if not bad else "FAIL"))
sys.exit(1 if bad else 0)
PY
exit "${PIPESTATUS[0]}"
