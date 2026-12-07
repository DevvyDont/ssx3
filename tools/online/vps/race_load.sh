#!/bin/bash
# race_load.sh: the alpha VPS's capacity test (ALPHA.md 3.2, A3's gate; round DP). Runs inside the runtime image:
#   docker run --rm --network host --user UID:GID -v /srv/ssx3/discs:/discs:ro -v BIN:/opt/load:ro -v OUT:/out \
#       ssx3-alpha:current /opt/load/race_load.sh N SECS [humans=H] [clients=C] [port0=P] [stagger=S] \
#       [bind=ADDR public=IP remote=K[,K...]] [idle=1]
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
set -u
N=${1:?N} SECS=${2:?SECS}
shift 2
H=2 C=1 P0=37400 STAGGER=3 BIND=127.0.0.1 PUBLIC= REMOTE=, IDLE=()
for a in "$@"; do case $a in
    humans=*) H=${a#*=};; clients=*) C=${a#*=};; port0=*) P0=${a#*=};; stagger=*) STAGGER=${a#*=};;
    bind=*) BIND=${a#*=};; public=*) PUBLIC=${a#*=};; remote=*) REMOTE=,${a#*=},;;
    idle=1) IDLE=(chrt --idle 0);; idle=0) IDLE=();;
    *) echo "unknown $a"; exit 2;; esac; done
TOKADDR=${PUBLIC:-$BIND}
BIN=/opt/load OUT=/out ISO=${SSX3_ISO:-/discs/ssx3_usa.iso}
common=(SSX3_ISO="$ISO" SSX3_HIDDEN=1 SSX3_AUDIO=null SSX3_GFX=null SSX3_MOVIES=0 SSX3_INTRO_MOVIES=0 SSX3_NET_LOG=1800)

env SSX3_NET_GENKEY="$OUT/test.key" "$BIN/ssx3_server" > "$OUT/genkey.log" 2>&1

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
        timeout $((SECS + 60)) "$BIN/ssx3_server" 2> "$d/server.log"; echo $? > "$d/server.exit") &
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
(sleep "$SECS"; for f in "$OUT"/race*/*.ctl; do echo exit > "$f"; done) & dog=$!
wait "${pids[@]}"
kill $dog 2>/dev/null
echo "elapsed $(( $(date +%s) - t0 )) s"
for ((k = 0; k < N; k++)); do
    d=$OUT/race$k
    cost=$(grep -a -o 'cost: .*ms mean, p50 [0-9.]*, p99 [0-9.]*, max [0-9.]*' "$d/server.log" | tail -1)
    over=$(grep -a -o '[0-9]* ticks of 8 ms or more, [0-9]* of a vblank period or more' "$d/server.log" | tail -1)
    late=$(grep -a 'vblanks (' "$d/server.log" | grep -a 'race: game state' \
        | sed -E 's/.*\(([0-9]+) caught up\).*/\1/' | awk '{s += $1} END {print s + 0}')
    secs=$(grep -a -c 'race: game state' "$d/server.log")
    printf 'race %d (loc %d): server exit %s; %s; late fields in %d race s: %s; clients:' "$k" $((k % 5)) \
        "$(cat "$d/server.exit" 2>/dev/null)" "${cost:-no cost line}${over:+; $over}" "$secs" "$late"
    for ((c = 0; c < C; c++)); do printf ' c%d exit %s' "$c" "$(cat "$d/c$c.exit" 2>/dev/null)"; done
    echo
done
