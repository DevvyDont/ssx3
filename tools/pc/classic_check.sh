#!/bin/bash
# classic_check.sh: the classic determinism gate (ssx3/pc/README.md). A scripted race on the Linux host must put every
# rider at the same place at every logged race tick as the reference run: the PC layers (host/, pc/ with its features
# off) may not change how the PS2 game plays.
#
#   tools/pc/classic_check.sh --exe EXE [--ref FILE] [--out FILE] [--ticks N] [--stall S] [--keep DIR]
#   tools/pc/classic_check.sh --exe EXE --accept        # record (or re-record) the reference from this run
#   tools/pc/classic_check.sh --compare A B             # compare two tick logs only
#
# EXE: a Linux host build (tools/pc/host_build.py OUT/ssx3_host; tools/full_check.sh passes its own). The run: the
# user's disc (SSX3_ISO, else the path in tools/.harness/iso_path), every other SSX3_ variable cleared, a fresh save
# folder and settings.ini (the defaults) with SSX3_CLASSIC=1 (round M2: every pc/ feature at its classic value, the
# PS2's behaviour, whatever its own default; pc/classic.h), audio null, movies off, the debug front end (SSX3_DEBUGFE=1)
# and the pad script of round S0c (tools/.harness/flat/s0c_nav_race_ara1.txt, then start / cross / cross, then
# s0c_ride_race_ara1.txt: the Snow Jam race, ridden), the RTC fixed (SSX3_CLOCK=1070000000: the game seeds its random
# numbers from it, FRAMERATE.md 5.1), SSX3_TICK_LOG=1 (host/plat/cheats.cpp: each rider's position, speed and motion
# state at the first frame end of every race tick) and SSX3_LOCKSTEP=1 (round D1, host/plat/eekernel.c: the EE clock is
# virtual, moved only by the game's own progress, so the vblanks and the pad script's frames fall at the same points of
# the game's work under any CPU load; the run goes as fast as the CPU allows). The run stops at race tick N (default
# 3000: 50 s of racing; ticks 0..N-1 are kept), or fails when it stalls: no log line for S host seconds (default 120;
# lockstep logs every 600th vblank) or the game's own lockstep watchdog (no virtual time for 60 s).
# The run must also end with "[hw] watched accesses: 0 faults" (round NOFAULT, host/plat/hwmap.c): an access to a PS2
# hardware register's address fails the check, for a release has nothing there.
# The comparison: every race tick logged by both runs must agree on all fields (the AI tick, and per rider the
# position, speed and motion state, as printed: 2 decimals); ticks only one run logged (a frame that ended after two
# ticks) are skipped, but both runs must log 95% of the reference's ticks. Prints the first diverging tick and rider.
# The reference (default tools/.harness/baseline/classic.txt) is run output from the user's disc: gitignored, never
# committed. Exit 0 identical, 1 different or failed, 2 no reference yet (this run's ticks still go to --out).
set -u
. "$(dirname "$0")/env.sh"      # FORK, WS, DEPS, HARNESS, iso_path (tools/pc/env.sh)
EXE=""; REF=$HARNESS/baseline/classic.txt; OUT=""; TICKS=3000; STALL=120; KEEP=""; ACCEPT=""
CMP=""
while [ $# -gt 0 ]; do
    case "$1" in
        --exe) EXE=$2; shift 2;;
        --ref) REF=$2; shift 2;;
        --out) OUT=$2; shift 2;;
        --ticks) TICKS=$2; shift 2;;
        --stall) STALL=$2; shift 2;;
        --keep) KEEP=$2; shift 2;;
        --accept) ACCEPT=1; shift;;
        --compare) CMP=1; A=$2; Bf=$3; shift 3;;
        *) echo "classic: unknown option $1" >&2; exit 1;;
    esac
done

# compare TICKLOG_A TICKLOG_B: prints one line, exit 0 identical, 1 different
compare() {
    python3 - "$1" "$2" <<'EOF'
import re, sys
def load(p):
    d = {}
    for ln in open(p, encoding="latin-1"):
        m = re.match(r"(?:\[tick\] )?race tick (\d+), AI tick (\d+):(.*)", ln)
        if m:
            riders = re.findall(r" r(\d) (\([^)]*\) v \S+ m\S+)", m.group(3))
            d.setdefault(int(m.group(1)), (m.group(2), riders))
    return d
ref, run = load(sys.argv[1]), load(sys.argv[2])
if not ref:
    sys.exit(print(f"classic: no race ticks in the reference {sys.argv[1]}") or 1)
common = sorted(set(ref) & set(run))
for t in common:
    (ai_a, ra), (ai_b, rb) = ref[t], run[t]
    if ai_a != ai_b:
        sys.exit(print(f"classic: DIFFERENT at race tick {t}: AI tick {ai_a} (reference) vs {ai_b}") or 1)
    if ra != rb:
        da, db = dict(ra), dict(rb)
        r = next(i for i in sorted(set(da) | set(db)) if da.get(i) != db.get(i))
        sys.exit(print(f"classic: DIFFERENT at race tick {t}, rider r{r}: {da.get(r)} (reference) vs {db.get(r)}")
                 or 1)
cover = len(common) / len(ref)
last = max(ref)
if cover < 0.95 or (run and max(run) < last):
    sys.exit(print(f"classic: FAILED: only {len(common)} of the reference's {len(ref)} race ticks logged "
                   f"(the run's last {max(run) if run else 'none'}, the reference's {last})") or 1)
nr = max(len(ref[t][1]) for t in common)
print(f"classic: identical: {len(common)} race ticks (0..{last}, up to {nr} riders each), "
      f"{len(ref) - len(common)} logged by one run only")
EOF
}

if [ -n "$CMP" ]; then
    compare "$A" "$Bf"; exit $?
fi
[ -x "$EXE" ] || { echo "classic: FAILED: --exe: no host executable ($EXE)"; exit 1; }
ISO=$(iso_path)
[ -f "$ISO" ] || { echo "classic: FAILED: set SSX3_ISO (or tools/.harness/iso_path) to your SSX 3 (USA) image"
                   exit 1; }
FLAT=$HARNESS/flat
NAV=$(cat "$FLAT/s0c_nav_race_ara1.txt" 2>/dev/null); RIDE=$(cat "$FLAT/s0c_ride_race_ara1.txt" 2>/dev/null)
[ -n "$NAV" ] && [ -n "$RIDE" ] || { echo "classic: FAILED: no pad script in $FLAT (s0c_*_race_ara1.txt)"; exit 1; }

R=$(mktemp -d "${TMPDIR:-/tmp}/classic_check.XXXXXX")
[ -n "$KEEP" ] || trap 'rm -rf "$R"' EXIT
mkdir -p "$R/save"
for v in $(compgen -e | grep '^SSX3_'); do unset "$v"; done
# a backstop only (a stall ends the run long before): the run takes about 10 s idle, 25 s with every core busy
LIMIT=3600
(cd "$R" && exec env SSX3_ISO="$ISO" SSX3_SAVE_DIR="$R/save" SSX3_SETTINGS="$R/save/settings.ini" SSX3_HIDDEN=1 \
    SSX3_AUDIO=null SSX3_MOVIES=0 SSX3_DEBUGFE=1 SSX3_CLOCK=1070000000 SSX3_TICK_LOG=1 SSX3_LOCKSTEP=1 \
    SSX3_CLASSIC=1 \
    SSX3_PAD_SCRIPT="$NAV,1700-1706:start,1900-1906:cross,2050-2056:cross,$RIDE" \
    timeout -s TERM "$LIMIT" "$EXE" > "$R/log.txt" 2>&1) &
pid=$!
start=$SECONDS
# the last race tick logged so far (0 before the race)
last_tick() {
    grep "^\[tick\] race tick" "$R/log.txt" 2>/dev/null | tail -1 | awk '{t = $4; sub(",", "", t); print t + 0}'
}
# stop the run (its own pid, never a name match) once race tick TICKS is logged, or when the log stops growing
size=0; still=0; STALLED=""
{ while kill -0 "$pid" 2>/dev/null; do
    if [ "$(last_tick)" -ge "$TICKS" ] 2>/dev/null; then
        kill -TERM "$pid" 2>/dev/null
        break
    fi
    now=$(stat -c %s "$R/log.txt" 2>/dev/null || echo 0)
    if [ "$now" != "$size" ]; then
        size=$now; still=0
    elif [ $((still += 1)) -ge "$STALL" ]; then
        STALLED=1; kill -TERM "$pid" 2>/dev/null
        break
    fi
    sleep 1
done
wait "$pid"; } 2>/dev/null          # (also bash's notice of a run that aborted: the log has the reason)
reached=$(last_tick)
grep "^\[tick\] race tick" "$R/log.txt" | sed 's/^\[tick\] //' |
    awk -v n="$TICKS" '{ t = $3; sub(",", "", t); if (t + 0 < n) print }' > "$R/ticks.txt"
[ -n "$KEEP" ] && mkdir -p "$KEEP" && cp "$R/log.txt" "$R/ticks.txt" "$KEEP/"
[ -n "$OUT" ] && cp "$R/ticks.txt" "$OUT"
echo "classic: run of $((SECONDS - start)) s (lockstep), race ticks 0..$((TICKS - 1)) kept," \
     "reached ${reached:-none}"
if [ "${reached:-0}" -lt "$TICKS" ]; then
    why=$([ -n "$STALLED" ] && echo "no log line for $STALL s; ")
    echo "classic: FAILED: the run did not reach race tick $TICKS (${why}log: $(grep -m2 -iE \
        'abort|fatal|error|stopped' "$R/log.txt" | tr '\n' ' ' | cut -c1-200))"
    # the lockstep watchdog's report: the stalled thread's pc and frames, as functions
    pcs=$(grep -m1 '^\[lockstep\] EE thread' "$R/log.txt" | grep -oE '0x[0-9a-f]+' | tr '\n' ' ')
    [ -n "$pcs" ] && echo "classic: stalled in: $(addr2line -f -e "$EXE" $pcs 2>/dev/null | awk 'NR % 2' |
        tr '\n' ' ' | cut -c1-300)"
    exit 1
fi
# round NOFAULT: no code may touch a PS2 hardware address: a development build watches them (host/plat/hwmap.c)
hw=$(grep '^\[hw\]' "$R/log.txt")
if ! grep -q '^\[hw\] watched accesses: 0 faults, 0 single steps$' <<< "$hw"; then
    echo "classic: FAILED: accesses to PS2 hardware addresses, or no count of them (host/plat/hwmap.c; a release" \
         "would crash there):"
    head -12 <<< "${hw:-(no [hw] line)}"
    exit 1
fi
if [ -n "$ACCEPT" ]; then
    mkdir -p "$(dirname "$REF")" && cp "$R/ticks.txt" "$REF"
    echo "classic: reference recorded: $REF ($(wc -l < "$REF") race ticks)"
    exit 0
fi
[ -f "$REF" ] || { echo "classic: no reference yet ($REF): record one with --accept"; exit 2; }
compare "$REF" "$R/ticks.txt"
