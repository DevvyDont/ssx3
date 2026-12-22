#!/bin/bash
# tools/online/track_check.sh: an online race on an imported track, from its descriptor, without the hub (round TN,
# 2026-12-11; docs/online/SESSION.md section 38). The race server (Linux) and ONE client (2 game processes; plain
# UDP; graphics and audio null; the disc from tools/.harness/iso_path or SSX3_ISO): the client is slot 0, the other
# human slots never connect (the server's bot drives them from tick 0, as heat_start_check.sh's).
#   tools/online/track_check.sh --exe OUT/ssx3_host --out DIR --mount MOUNT --pack tricky|ssx --engine NAME
#       [--event race|jam|showoff|freeride] [--humans H] [--heats N] [--client-exe EXE] [--win-exe WIN/ssx3_host.exe]
#       [--client-mount MOUNT|none] [--hash HEX] [--retail] [--expect pass|refused|server-refused]
#       [--desync N] [--sim SIM] [--port P] [--secs S] [--finish 0|1] [--reset-at T[,T...]]
# MOUNT: a folder the game mounts (SSX3_MOUNTS) holding DATA/WORLDS/<NAME>.JSON and its worlds: a converted course,
# made at run time (tools/pc/play.sh's track_world, Track Packs' converter), game data: never in git; none: the server
# has no mounts (with --hash: the server refuses the race; with --retail: a retail server). The race:
#   race  a Race, H humans (default 2) + 6 - H AI, on the track's race world (<NAME>_R);
#   jam   a Slopestyle Jam of H humans (default 2), N heats (default 2, best), on its freestyle world (<NAME>_S).
#         Round BC1: a backcountry course's trick event is the backcountry Jam (both games' Untracked: mode 6, event 5),
#         Trick Tutorial's Big Air (mode 2, event 3); showoff: the same event as a Showoff (2 humans, contact);
#   freeride  a Free Ride of H humans (default 2) on its free ride world (<NAME>_F): the gate's spots, finish zones
#         on (--finish 1, the default: a finish line offers a reset to the gate, round FZ) or off (--finish 0), a
#         session of S seconds (--session, default 150). --reset-at T,...: the client's pad script presses the reset
#         button (Select) at those race ticks (a press away from a finish zone is the game's own reset).
# The descriptor's track line carries the content hash this script computes from MOUNT (the definition of
# pc/net/track.cpp PcNetTrackHash and round TP's manifest.json: BLAKE2b-256 over DATA/WORLDS/<NAME>.JSON, <NAME>.SSH,
# <NAME>_F.BIG, _R.BIG and _S.BIG, those there, by file name in byte order, each as its name, a 0 byte, its size as 8
# bytes little-endian and its bytes), or HEX (--hash). --retail races Snow Jam (location 0, no track line) with the
# mounts as given: a machine's installed packs must not matter to another race. --client-mount gives the client
# other mounts (none: no track; another folder: a track that differs). --client-exe: the Linux client's exe (another
# build, e.g. -O0); --win-exe: the client is the Windows exe instead (from %TEMP%; the server then binds WSL's own
# address, which Windows reaches: WSL's NAT does not forward UDP from Windows to Linux's loopback). Never while the
# user's game runs (tasklist: refused).
# --expect: pass (default): both processes exit 0, the client checked its hashes with 0 bad, the server saw no desync,
# both loaded the track (the race's own log line), a jam's match line agrees and "ended complete", a free ride's
# session ended by its timer on both (the client, back at the menus, is then told to exit: SSX3_CTL);
# refused: the client exits 3 with the reason ("refused: the race's imported track ...") before any load;
# server-refused: the server stops before it listens (its FATAL line names the track) and the client never races.
# --desync N: the client moves its rider N ticks after the start (SSX3_NET_DESYNC=N): passes when that one desync is
# recovered from a snapshot (no reload) and the race ends as above.
# --autopilot: the client's rider is driven by the input bot (SSX3_TRACK_AUTOPILOT=1, pc/tracks Autopilot; a
# development build's switch, which a release build ignores) instead of the fixed ride (forward, a press every 5 s, no
# steering): the pad script has no changes then (a script's pad takes the autopilot's place), so a course whose fixed
# ride ends off the course still finishes (round TK: Snowdream once its crash bags roll). Round AP1: the client's
# session samples the autopilot's pad at the frame's top and sends it (pc/net/netgame.cpp AutopilotPad; before, the
# online rider rode hands off), so a race passes only when the client's autopilot held the pad ("autopilot: holds
# the pad" in its log) and the client's rider (slot 0's, rider 0) crossed the line by the server's "at the finish"
# line (a time, not "not across").
# Exit 0: pass; 1: a check failed; 2: usage. DIR holds the logs (game memory never; no disc data).
set -u
. "$(dirname "$0")/../pc/env.sh"   # FORK, WS, DEPS, HARNESS, iso_path (tools/pc/env.sh)
EXE="" OUT="" MOUNT="" PACK="" ENGINE="" EVENT=race HUMANS=2 HEATS=2 CEXE="" WEXE="" CMOUNT="-" HASH="" RETAIL=0
EXPECT=pass DESYNC="" SIM="lat=40,jit=10" PORT=37390 SECS=900 SESSION=150 AUTOPILOT=0 FINISH=1 RESETS=""
usage() { echo "usage: $0 --exe OUT/ssx3_host --out DIR --mount MOUNT --pack P --engine NAME [--event E]" \
    "[--humans H] [--heats N] [--session S] [--client-exe EXE] [--win-exe EXE] [--client-mount M|none]" \
    "[--hash HEX] [--retail]" \
    "[--expect pass|refused|server-refused] [--desync N] [--sim SIM] [--port P] [--secs S] [--autopilot]" \
    "[--finish 0|1] [--reset-at T[,T...]]" >&2
    exit 2; }
while [ $# -gt 0 ]; do
    case "$1" in
        --exe) EXE=$2; shift 2 ;;
        --out) OUT=$2; shift 2 ;;
        --mount) MOUNT=$2; shift 2 ;;
        --pack) PACK=$2; shift 2 ;;
        --engine) ENGINE=$2; shift 2 ;;
        --event) EVENT=$2; shift 2 ;;
        --humans) HUMANS=$2; shift 2 ;;
        --heats) HEATS=$2; shift 2 ;;
        --client-exe) CEXE=$2; shift 2 ;;
        --win-exe) WEXE=$2; shift 2 ;;
        --client-mount) CMOUNT=$2; shift 2 ;;
        --hash) HASH=$2; shift 2 ;;
        --retail) RETAIL=1; shift ;;
        --expect) EXPECT=$2; shift 2 ;;
        --desync) DESYNC=$2; shift 2 ;;
        --sim) SIM=$2; shift 2 ;;
        --port) PORT=$2; shift 2 ;;
        --secs) SECS=$2; shift 2 ;;
        --session) SESSION=$2; shift 2 ;;
        --autopilot) AUTOPILOT=1; shift ;;
        --finish) FINISH=$2; shift 2 ;;
        --reset-at) RESETS=$2; shift 2 ;;
        *) usage ;;
    esac
done
[ -x "$EXE" ] && [ -n "$OUT" ] && [ -n "$MOUNT" ] && [ -n "$ENGINE" ] || usage
case "$EVENT" in race|jam|showoff|freeride) ;; *) usage ;; esac
case "$PACK" in tricky|ssx) ;; *) usage ;; esac
[ "$EVENT" = showoff ] && HUMANS=2
case "$EXPECT" in pass|refused|server-refused) ;; *) usage ;; esac
[ "$CMOUNT" = - ] && CMOUNT=$MOUNT
[ -n "$CEXE" ] || CEXE=$EXE
ISO=$(iso_path)
[ -n "$ISO" ] || { echo "no disc: SSX3_ISO or tools/.harness/iso_path" >&2; exit 2; }
if [ -n "$WEXE" ]; then
    [ -f "$WEXE" ] || usage
    if (cd /mnt/c && tasklist.exe /fo csv /nh 2> /dev/null) | grep -a -i -q '"ssx3[^"]*\.exe"'; then
        echo "an ssx3 process runs on Windows (the user's game?): no Windows client now" >&2; exit 2
    fi
fi
rm -rf -- "${OUT:?}"; mkdir -p "$OUT/server" "$OUT/user"
if [ -z "$HASH" ] && [ "$RETAIL" = 0 ]; then
    HASH=$(python3 -I - "$MOUNT" "$ENGINE" <<'PY'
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
fi
ai=0 mode=0 ev=0 loc=22 more=""
if [ "$EVENT" = race ]; then
    ai=$((6 - HUMANS)) world=race
elif [ "$EVENT" = freeride ]; then
    mode=4 ev=12 world=freeride more="freeride 1;start -1;session $SESSION;finish $FINISH"
else
    mode=1 ev=1 world=freestyle more="format $EVENT;heats $HEATS;heat_score best;contact $([ $EVENT = jam ]; echo $?)"
    case "$ENGINE" in       # round BC1: the course's kind's event (pc/tracks/packs.cpp kCourseKinds)
        TRK_UNTRACK|OG_UNTRACK) mode=6 ev=5 ;;
        TRK_TRICK) mode=2 ev=3 ;;
    esac
fi
[ "$RETAIL" = 1 ] && loc=0
{
    printf 'ssx3race 1\nlocation %d\npath 2\nmode %d\nevent %d\ndifficulty 0\nrace_time 0\nbam 1\n' $loc $mode $ev
    printf 'humans %d\nmission 0\nai %d\nriders %d\n' "$HUMANS" $ai $((HUMANS + ai))
    printf 'gates 0 1 2 3 4 5\nplayers 0 1 2 3 4 5\nseed 0x5eed7a11\nintro 1\nrider_streams 1\nstats_max 1\n'
    echo "$more" | tr ';' '\n' | grep -v '^$'
    [ "$RETAIL" = 1 ] || echo "track $PACK $ENGINE $world $HASH"
    for s in 0 1 2 3 4 5; do
        fl=2; [ $s -lt "$HUMANS" ] && fl=$((2 | (s & 1)))
        printf 'slot %d ctrl %d char %d cheat 0 map 0 flags 0x0%d camera 0 aux 0 name %s\n' "$s" \
            "$([ $s = 1 ] && echo 1 || echo 0)" $(((s * 3 + 1) % 10)) "$fl" 000000000000000000000000
    done
} > "$OUT/race.txt"
{
    if [ "$AUTOPILOT" = 1 ]; then
        echo '# --autopilot: no changes, so the client sends its device pad, which the input bot holds'
    else
        printf '0 0 22=1\n'
        for ((t = 270; t <= 80000; t += 300)); do printf '%d 0 10=1\n%d 0 10=0\n' "$t" "$((t + 30))"; done
    fi
    for t in ${RESETS//,/ }; do printf '%d 0 0=1\n%d 0 0=0\n' "$t" "$((t + 6))"; done    # round FZ: Select
} | sort -n -s -k1,1 > "$OUT/ride.txt"
HOST=127.0.0.1
if [ -n "$WEXE" ]; then
    HOST=$(ip -4 -o addr show eth0 2> /dev/null | awk '{print $4}' | cut -d/ -f1 | head -1)
    [ -n "$HOST" ] || { echo "no eth0 address (WSL's own, which Windows reaches)" >&2; exit 2; }
fi
sm=(); [ "$MOUNT" != none ] && sm=(SSX3_MOUNTS="$MOUNT")
common=(SSX3_HIDDEN=1 SSX3_AUDIO=null SSX3_GFX=null SSX3_MOVIES=0 SSX3_INTRO_MOVIES=0 SSX3_STATE_HASH=1
        SSX3_NET_LOG=1800)
cm=(); [ "$CMOUNT" != none ] && cm=(SSX3_MOUNTS="$CMOUNT")
extra=(); [ -n "$DESYNC" ] && extra=(SSX3_NET_DESYNC=$DESYNC)
[ "$AUTOPILOT" = 1 ] && extra+=(SSX3_TRACK_AUTOPILOT=1)     # the client's rider by the input bot (pc/tracks Autopilot)
if [ -n "$WEXE" ]; then
    # the Windows client: staged in %TEMP% before the server starts (the exe, SDL3.dll, the pad script; deleted after;
    # the copy takes seconds, the server's load cap runs from its start), its mounts and disc as Windows paths; the
    # .bat's environment is the client's alone
    WTEMP=$(cd /mnt/c && cmd.exe /d /c echo %TEMP% 2> /dev/null | tr -d '\r')
    [ -n "$WTEMP" ] || { echo "no Windows %TEMP% (interop?)" >&2; exit 2; }
    WDIR="$WTEMP\\ssx3_track_check_$PORT"
    LDIR=$(wslpath -u "$WTEMP")/ssx3_track_check_$PORT
    rm -rf -- "${LDIR:?}"; mkdir -p "$LDIR/user"
    cp "$WEXE" "$LDIR/ssx3_host.exe"
    DLL=$(dirname "$WEXE")/SDL3.dll; [ -f "$DLL" ] || DLL=$PLAY/SDL3.dll
    cp "$DLL" "$LDIR/SDL3.dll"
    cp "$OUT/ride.txt" "$LDIR/ride.txt"
    wm=""; [ "$CMOUNT" != none ] && wm=$(wslpath -w "$CMOUNT")
    {
        echo '@echo off'
        echo 'setlocal'
        for kv in "${common[@]}" "${extra[@]}"; do echo "set \"$kv\""; done
        echo "set \"SSX3_ISO=$(wslpath -w "$ISO")\""
        [ -n "$wm" ] && echo "set \"SSX3_MOUNTS=$wm\""
        echo "set \"SSX3_CONNECT=$HOST:$PORT\""
        echo 'set "SSX3_NET_SLOT=0"'
        echo "set \"SSX3_NET_SIM=$SIM\""
        echo "set \"SSX3_NET_PAD=$WDIR\\ride.txt\""
        echo 'set "SSX3_RACE_EXIT=1"'
        echo "set \"SSX3_SAVE_DIR=$WDIR\\user\""
        echo "set \"SSX3_SETTINGS=$WDIR\\user\\settings.ini\""
        echo "set \"SSX3_CTL=$WDIR\\user.ctl\""
        echo "set \"SSX3_CRASH_DIR=$WDIR\""
        echo "set \"SSX3_STATE_HASH_FILE=$WDIR\\user.hashes.txt\""
        echo "\"$WDIR\\ssx3_host.exe\" 2> \"$WDIR\\user.log\""
        echo "echo %ERRORLEVEL% > \"$WDIR\\user.exit\""
    } | sed 's/$/\r/' > "$LDIR/user.bat"
fi
(cd "$OUT/server" && env -u SSX3_CONNECT -u SSX3_DEV_TRACK "${common[@]}" SSX3_ISO="$ISO" SSX3_CRASH_DIR="$OUT" \
    "${sm[@]}" SSX3_SERVER=$HOST:$PORT SSX3_RACE="$OUT/race.txt" SSX3_DEDICATED=1 SSX3_NET_LOAD_WAIT=8000 \
    SSX3_CTL="$OUT/server.ctl" SSX3_SAVE_DIR="$OUT/server" SSX3_SETTINGS="$OUT/server/settings.ini" \
    SSX3_STATE_HASH_FILE="$OUT/server.hashes.txt" timeout "$SECS" "$EXE" 2> "$OUT/server.log"
    echo $? > "$OUT/server.exit") &
srv=$!
sleep 3
if [ -z "$WEXE" ]; then
    (cd "$OUT/user" && env -u SSX3_SERVER -u SSX3_DEV_TRACK -u SSX3_MOUNTS "${common[@]}" SSX3_ISO="$ISO" \
        SSX3_CRASH_DIR="$OUT" "${cm[@]}" SSX3_CONNECT=$HOST:$PORT SSX3_NET_SLOT=0 SSX3_NET_SIM="$SIM" \
        SSX3_NET_PAD="$OUT/ride.txt" SSX3_RACE_EXIT=1 SSX3_CTL="$OUT/user.ctl" SSX3_SAVE_DIR="$OUT/user" \
        SSX3_SETTINGS="$OUT/user/settings.ini" SSX3_STATE_HASH_FILE="$OUT/user.hashes.txt" "${extra[@]}" \
        timeout "$SECS" "$CEXE" 2> "$OUT/user.log"
     echo $? > "$OUT/user.exit") &
    cli=$!
    if [ "$EVENT" = freeride ]; then    # the session's end takes a client back to the menus: it stays (a player's)
        for ((i = 0; i < SECS; i++)); do
            [ -s "$OUT/user.exit" ] && break
            grep -a -q 'back to the menus' "$OUT/user.log" 2> /dev/null && { sleep 2; echo exit > "$OUT/user.ctl"; }
            sleep 1
        done
    fi
    wait $cli
else
    (cd /mnt/c && timeout "$SECS" cmd.exe /d /c "$WDIR\\user.bat" > /dev/null 2>&1) &
    cli=$!
    for ((i = 0; i < SECS; i++)); do    # a free ride's client stays at the menus after the session: told to exit
        kill -0 $cli 2> /dev/null || break
        [ "$EVENT" = freeride ] && grep -a -q 'back to the menus' "$LDIR/user.log" 2> /dev/null \
            && { sleep 2; echo exit > "$LDIR/user.ctl"; }
        sleep 1
    done
    wait $cli || echo exit > "$LDIR/user.ctl"
    for f in user.log user.exit user.hashes.txt; do [ -f "$LDIR/$f" ] && tr -d '\r' < "$LDIR/$f" > "$OUT/$f"; done
    rm -rf -- "${LDIR:?}"
fi
for ((i = 0; i < 120; i++)); do [ -s "$OUT/server.exit" ] && break; sleep 1; done
echo exit > "$OUT/server.ctl"           # (the server ends after the race; this only hurries a stray one)
wait $srv
bad=0
fail() { echo "FAIL: $*"; bad=$((bad + 1)); }
U=$OUT/user.log V=$OUT/server.log
first() { grep -a -m1 -E "$1" "$2" | cut -c1-200; }
xs=$(cat "$OUT/server.exit" 2> /dev/null) xu=$(cat "$OUT/user.exit" 2> /dev/null | tr -d ' ')
loaded='the race.s imported track: .* loads [A-Z0-9_]+ at location 22'
if [ "$EXPECT" = server-refused ]; then
    [ "$xs" != 0 ] || fail "the server exit 0"
    s=$(first 'FATAL: .*the race.s imported track' "$V"); [ -n "$s" ] || fail "no server refusal line"
    grep -a -q 'race .*: the .* loads\|\[race\] load:' "$V" && fail "the server loaded a race"
    echo "server: exit $xs; ${s:-}"
elif [ "$EXPECT" = refused ]; then
    [ "$xu" = 3 ] || fail "the client exit '$xu' (3: the session failed)"
    r=$(first 'session failed: refused: the event.s imported track' "$U"); [ -n "$r" ] || fail "no refusal line"
    grep -a -q '\[race\] load:' "$U" && fail "the client loaded the race before refusing it"
    echo "client: exit $xu; ${r:-}"
else
    [ "$xs" = 0 ] || fail "server exit '$xs'"
    [ "$xu" = 0 ] || fail "client exit '$xu'"
    if [ "$RETAIL" = 0 ]; then
        grep -a -q -E "$loaded" "$V" || fail "the server never loaded the track"
        grep -a -q -E "$loaded" "$U" || fail "the client never loaded the track"
    fi
    pat='RECONNECTING|resynchronising|is reloaded|\[rollback\] online: AI tick [0-9]* not in the ring'
    if [ -n "$DESYNC" ]; then
        grep -a -q 'SSX3_NET_DESYNC: our rider moved' "$U" || fail "the forced desync never fired"
        grep -a -q 'resynchronising from the snapshot of race tick' "$U" || fail "no resync from a snapshot: $(first \
            "$pat" "$U")"
        n=$(grep -a -c 'is reloaded' "$U"); [ "$n" = 0 ] || fail "the client reloaded the race"
        n=$(grep -a -c 'DESYNC' "$V"); [ "$n" = 1 ] || fail "the server saw $n desyncs (1 expected)"
    else
        n=$(grep -a -c -E "$pat" "$U"); [ "$n" = 0 ] || fail "the client: $(first "$pat" "$U")"
        n=$(grep -a -c 'DESYNC' "$V"); [ "$n" = 0 ] || fail "the server saw $n desync(s): $(first DESYNC "$V")"
    fi
    h=$(grep -a -o 'hashes [0-9]* checked, [0-9]* bad' "$U" | tail -1)
    ok='0'; [ -n "$DESYNC" ] && ok='[01]'
    [[ "$h" =~ hashes\ ([0-9]+)\ checked,\ $ok\ bad ]] && [ "${BASH_REMATCH[1]}" -gt 0 ] || fail "hashes: '$h'"
    if [ "$EVENT" = freeride ]; then
        for f in "$V" "$U"; do
            grep -a -q 'free ride: the timer at race tick' "$f" || fail "$(basename "$f"): no end by the timer"
        done
        grep -a -h -o 'race [0-9]* free ride: .*' "$V" | tail -1 | cut -c1-160
        grep -a -h -o 'rider [0-9] crosses a finish line\|rider [0-9] resets to the gate' "$V" | sort | uniq -c \
            | head -6
    fi
    if [ "$EVENT" = jam ] || [ "$EVENT" = showoff ]; then
        mu=$(grep -a -o 'match: heats [0-9]*, .*' "$U" | tail -1)
        ms=$(grep -a -o 'match: heats [0-9]*, .*' "$V" | tail -1)
        [ -n "$ms" ] && [ "$mu" = "$ms" ] && [[ "$ms" == *"ended complete"* ]] || fail "match lines: '$ms' / '$mu'"
        echo "match: ${ms:-none}"
    fi
    if [ "$AUTOPILOT" = 1 ] && [ "$EVENT" = race ]; then     # round AP1: the autopilot steered the rider home
        grep -a -q 'SSX3_TRACK_AUTOPILOT: ignored' "$U" && fail "the client ignored the autopilot (a release build)"
        grep -a -q 'autopilot: holds the pad' "$U" || fail "the client's autopilot never held the pad"
        fin=$(grep -a -o 'at the finish (race tick [0-9]*; rider: state, time): 0: [a-z ]*, [0-9]*' "$V" | tail -1)
        [[ "$fin" == *": 0: crossed, "* ]] || fail "the client's rider did not cross the line: '${fin:-no finish line}'"
        echo "autopilot: rider 0 ${fin##*: 0: }"
    fi
    echo "client: $h; $(grep -a -o 'online: [0-9]* rollbacks[^;]*' "$U" | tail -1 | cut -c1-120)"
    grep -a -h -E "$loaded|resynchronising from" "$V" "$U" | cut -c1-160 | awk '!seen[$0]++'
    grep -a -h -o 'race [0-9]* format [js][a-z]*: .*' "$V" | tail -1 | cut -c1-200
fi
[ $bad = 0 ] && echo "RESULT: PASS" || echo "RESULT: FAIL ($bad)"
exit $((bad > 0))
