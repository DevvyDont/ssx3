#!/bin/bash
# race_load.sh: the alpha VPS's capacity test (ALPHA.md 3.2, A3's gate; round DP). Runs inside the runtime image:
#   docker run --rm --network host --user UID:GID -v /srv/ssx3/discs:/discs:ro -v BIN:/opt/load:ro -v OUT:/out \
#       ssx3-alpha:current /opt/load/race_load.sh N SECS [humans=H] [clients=C] [port0=P] [stagger=S] \
#       [bind=ADDR public=IP remote=K[,K...]] [idle=1] [ctm=1]
# N scripted races at once, each a dedicated server (ssx3_server, keyed: sealed packets, connect tokens) with six
# riders (H humans + 6-H AI) and C headless Linux clients (ssx3_host, null graphics and audio) on loopback riding
# loopback_race.sh's scripted pad; human slots without a client go to the server's bot at the load deadline. Locations
# rotate over the five race courses. Per race: the server's tick cost (cGame::update to the tick's end: mean, p50,
# p99, max) from its exit line, and the vblank fields delivered late (SSX3_RATE_LOG's "caught up": a tick that ran
# a whole period late = a missed deadline) during the race. Logs only in /out. bind / public / remote: an internet
# test: the servers listen on ADDR (0.0.0.0) and name IP in their tokens; race K's client 0 is not started here, its
# token is /out/raceK/c0.token (issued before the server starts) for a client elsewhere (SSX3_CONNECT=IP:PORT).
# idle=1: the clients run under SCHED_IDLE (chrt --idle 0), so they take only the CPU time the servers leave: the
# servers' figures then approach a box that runs servers only (the testers' clients are on their own PCs).
# ctm=1 (round K15, CTM3_TECH.md 4.4): N co-op Conquer the Mountain worlds instead, as the hub starts them (two new
# careers from the server's own new career job, a commit every 3600 ticks), both players scripted clients on loopback:
# what a session costs. Every line then ends with the server's CPU seconds and its peak memory.
set -u
N=${1:?N} SECS=${2:?SECS}
shift 2
H=2 C=1 P0=37400 STAGGER=3 BIND=127.0.0.1 PUBLIC= REMOTE=, IDLE=() CTM=0
for a in "$@"; do case $a in
    humans=*) H=${a#*=};; clients=*) C=${a#*=};; port0=*) P0=${a#*=};; stagger=*) STAGGER=${a#*=};;
    bind=*) BIND=${a#*=};; public=*) PUBLIC=${a#*=};; remote=*) REMOTE=,${a#*=},;;
    ctm=1) CTM=1 H=2 C=2;;
    idle=1) IDLE=(chrt --idle 0);; idle=0) IDLE=();;
    *) echo "unknown $a"; exit 2;; esac; done
TOKADDR=${PUBLIC:-$BIND}
BIN=${SSX3_LOAD_BIN:-/opt/load} OUT=${SSX3_LOAD_OUT:-/out} ISO=${SSX3_ISO:-/discs/ssx3_usa.iso}
common=(SSX3_ISO="$ISO" SSX3_HIDDEN=1 SSX3_AUDIO=null SSX3_GFX=null SSX3_MOVIES=0 SSX3_INTRO_MOVIES=0 SSX3_NET_LOG=1800)

export SSX3_ISO="$ISO"        # the key and token steps read the disc too (0.10.0's first run: no key, idle servers)
env SSX3_NET_GENKEY="$OUT/test.key" "$BIN/ssx3_server" > "$OUT/genkey.log" 2>&1
[ -s "$OUT/test.key" ] || { echo "FAIL: no test key: $OUT/genkey.log"; exit 1; }

CAREER=
if [ $CTM = 1 ]; then       # the new career job (ssx3hub/career.py ctm_job): it reads a descriptor, never races
    mkdir -p "$OUT/careers" "$OUT/job"
    printf 'ssx3race 1\nlocation 0\npath 2\nmode 0\nevent 0\ndifficulty 0\nrace_time 0\nbam 1\nhumans 1\nmission 0\nai 0
riders 1\ngates 0 1 2 3 4 5\nplayers 0 1 2 3 4 5\nseed 0x00000001\nintro 0\nrider_streams 1\nstats_max 1
slot 0 ctrl 0 char 4 cheat 0 map 0 flags 0x02 camera 0 aux 0 name 000000000000000000000000\n' > "$OUT/job/race.txt"
    (cd "$OUT/job" && env "${common[@]}" SSX3_RACE="$OUT/job/race.txt" SSX3_CTM_NEW_CAREER="$OUT/job/new.ssx3car" \
        SSX3_SAVE_DIR="$OUT/job" SSX3_SETTINGS="$OUT/job/settings.ini" SSX3_CRASH_DIR="$OUT/job" \
        timeout 120 "$BIN/ssx3_server" 2> "$OUT/job/log")
    CAREER=$(grep -a -o 'new career [0-9a-f]\{64\}' "$OUT/job/log" | cut -d' ' -f3)
    [ -n "$CAREER" ] || { echo "the new career job failed: $OUT/job/log"; exit 1; }
    cp "$OUT/job/new.ssx3car" "$OUT/careers/$CAREER.ssx3car"
    common+=(SSX3_CAREER_DIR="$OUT/careers")
fi

world() {   # world K: a co-op career world's descriptor (ssx3hub/career_sessions.py CtmSegment.descriptor)
    local locs=(14 17 0 5 8)
    printf 'ssx3race 1\nlocation %d\npath 0\nmode 4\nevent 12\n' "${locs[$(($1 % 5))]}"
    printf 'difficulty 0\nrace_time 0\nbam 1\nhumans 2\nmission 0\nai 0\nriders 2\n'
    printf 'gates 0 1 2 3 4 5\nplayers 0 1 2 3 4 5\nseed 0x%08x\nintro 0\nrider_streams 1\n' $((0x5200 + $1))
    printf 'stats_max 0\nfreeride 1\nstart -1\nsession 0\nfinish 0\nend 0\ncareer 2\n'
    printf 'career_rec 0 %s\ncareer_rec 1 %s\ncareer_commit 3600\n' "$CAREER" "$CAREER"
    printf 'slot 0 ctrl 0 char 4 cheat 0 map 0 flags 0x02 camera 0 aux 0 name %024d\n' 0
    printf 'slot 1 ctrl 1 char 3 cheat 0 map 0 flags 0x03 camera 0 aux 0 name %024d\n' 0
}

race() {   # race K: one server and its clients
    local k=$1 port=$((P0 + k)) d=$OUT/race$k loc=$((k % 5)) s c ch fl
    mkdir -p "$d/server"
    {
        printf 'ssx3race 1\nlocation %d\npath 2\nmode 0\nevent 0\n' "$loc"
        printf 'difficulty 0\nrace_time 0\nbam 1\nhumans %d\n' "$H"
        printf 'mission 0\nai %d\nriders 6\ngates 0 1 2 3 4 5\nplayers 0 1 2 3 4 5\n' $((6 - H))
        printf 'seed 0x%08x\nintro 1\nrider_streams 1\nstats_max 1\n' $((0x5100 + k))
        local chars=(4 0 1 2 3 5)
        for s in 0 1 2 3 4 5; do
            ch=4 fl=2; [ $s -lt "$H" ] && ch=${chars[$s]} fl=$((2 | (s & 1)))
            printf 'slot %d ctrl %d char %d cheat 0 map 0 flags 0x0%d camera 0 aux 0 name %s\n' "$s" \
                "$([ $s = 1 ] && echo 1 || echo 0)" "$ch" "$fl" "$(printf '%-24s' '' | tr ' ' 0)"
        done
    } > "$d/race.txt"
    [ $CTM = 0 ] || { world "$k" > "$d/race.txt"; mkdir -p "$d/out"; }
    {
        for ((s = 0; s < H; s++)); do local sh=$((s * 7)); printf '%d %d 22=1\n' "$sh" "$s"
            for ((t = 270 + sh; t <= 30000; t += 300)); do
                printf '%d %d 10=1\n%d %d 10=0\n' "$t" "$s" "$((t + 30))" "$s"
            done
        done | sort -s -n -k1,1
    } > "$d/ride.txt"
    for ((c = 0; c < C; c++)); do
        local issue="key=$OUT/test.key,race=$((1000 + k)),server=$TOKADDR:$port,slot=$c"
        env SSX3_NET_ISSUE="$issue,player=$((k * 10 + c)),expire=3600,out=$d/c$c.token" \
            "$BIN/ssx3_host" > "$d/c$c.issue.log" 2>&1
    done
    : > "$d/server.ctl"
    (cd "$d/server" && env "${common[@]}" SSX3_SERVER=$BIND:$port ${PUBLIC:+SSX3_NET_PUBLIC=$PUBLIC:$port} \
        SSX3_RACE="$d/race.txt" SSX3_DEDICATED=1 \
        SSX3_NET_KEY_FILE="$OUT/test.key" SSX3_NET_RACE_ID=$((1000 + k)) SSX3_NET_LOAD_WAIT=15000 SSX3_RATE_LOG=1 \
        SSX3_CTL="$d/server.ctl" SSX3_SAVE_DIR="$d/server" SSX3_SETTINGS="$d/server/settings.ini" SSX3_CRASH_DIR="$d" \
        SSX3_CAREER_OUT="$d/out" bash -c 'timeout "$0" "$1" 2> "$2"; e=$?; times; exit $e' $((SECS + 60)) \
        "$BIN/ssx3_server" "$d/server.log" > "$d/server.times"; echo $? > "$d/server.exit") &
    sleep 3
    for ((c = 0; c < C; c++)); do
        [ $c = 0 ] && [[ $REMOTE == *,$k,* ]] && { echo remote > "$d/c$c.exit"; continue; }
        mkdir -p "$d/c$c"
        : > "$d/c$c.ctl"
        (cd "$d/c$c" && env "${common[@]}" SSX3_CONNECT=127.0.0.1:$port SSX3_NET_TOKEN="$d/c$c.token" SSX3_NET_SLOT=$c \
            SSX3_NET_PAD="$d/ride.txt" SSX3_RACE_EXIT=1 SSX3_CTL="$d/c$c.ctl" SSX3_SAVE_DIR="$d/c$c" \
            SSX3_SETTINGS="$d/c$c/settings.ini" SSX3_CRASH_DIR="$d" \
            timeout $((SECS + 60)) "${IDLE[@]}" "$BIN/ssx3_host" 2> "$d/c$c.log"; echo $? > "$d/c$c.exit") &
    done
    wait
}

t0=$(date +%s)
pids=()
for ((k = 0; k < N; k++)); do race $k & pids+=($!); sleep "$STAGGER"; done
(sleep "$SECS"; for ((k = 0; k < N; k++)); do   # (by name: a process takes its control file away as it reads it)
    [ $CTM = 0 ] || { echo end > "$OUT/race$k/server.ctl"; sleep 2; }     # (a world's own end: its last commit, cost)
    for f in server c0 c1 c2 c3 c4 c5; do echo exit > "$OUT/race$k/$f.ctl"; done; done) & dog=$!
wait "${pids[@]}"
kill $dog 2>/dev/null
echo "elapsed $(( $(date +%s) - t0 )) s"
bad=0
for ((k = 0; k < N; k++)); do
    d=$OUT/race$k
    cost=$(grep -a -o 'cost: .*ms mean, p50 [0-9.]*, p99 [0-9.]*, max [0-9.]*' "$d/server.log" | tail -1)
    over=$(grep -a -o '[0-9]* ticks of 8 ms or more, [0-9]* of a vblank period or more' "$d/server.log" | tail -1)
    late=$(grep -a 'vblanks (' "$d/server.log" | grep -a 'race: game state' \
        | sed -E 's/.*\(([0-9]+) caught up\).*/\1/' | awk '{s += $1} END {print s + 0}')
    secs=$(grep -a -c 'race: game state' "$d/server.log")
    # nothing measured: the server simulated no tick (no cost line), or a client was turned away at its token
    void=; [ -n "$cost" ] || void="no cost line"
    grep -a -q 'not a connect token' "$d"/c*.log 2>/dev/null && void="${void:+$void, }a client without a token"
    [ -z "$void" ] || { echo "FAIL: race $k measured nothing ($void)"; bad=1; }
    printf 'race %d (loc %d): server exit %s; %s; late fields in %d race s: %s; clients:' "$k" $((k % 5)) \
        "$(cat "$d/server.exit" 2>/dev/null)" "${cost:-no cost line}${over:+; $over}" "$secs" "$late"
    for ((c = 0; c < C; c++)); do printf ' c%d exit %s' "$c" "$(cat "$d/c$c.exit" 2>/dev/null)"; done
    [ $CTM = 0 ] || printf '; the server: CPU (user, system) %s in %d s, %s' "$(tail -1 "$d/server.times")" "$SECS" \
        "$(grep -a -o 'peak working set [0-9.]* MB' "$d/server.log" | tail -1)"
    echo
done
exit $bad
