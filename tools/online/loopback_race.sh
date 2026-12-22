#!/bin/bash
# loopback_race.sh: scripted online races on this PC's loopback (Windows host, from WSL): a dedicated server, the user
# client (slot 0) and the bot client (slot 1, play\ssx3_online.bat's bot role), all hidden, real time, audio and
# graphics null, the state hash on. Round N1J's regression test (docs/online/ROLLBACK.md section 6.1): with the
# server's simulated latency at 65 ms the bot of fork 29fa9127 crashed in EA's mixer at race tick 15127. Round N2A:
# --humans H (2-6) races H humans (the user client and H - 1 bots, slots 1 .. H-1) and 6 - H AI. Round N3A: secure by
# default (docs/online/TOKENS.md): each session makes a fresh test key and a connect token per client with the exe's
# stand-ins for the backend (SSX3_NET_GENKEY, SSX3_NET_ISSUE) in its %TEMP% folder, deleted with it (never in DIR, play/
# or git); --plain runs the LAN mode (no key, plain UDP).
#
#   tools/online/loopback_race.sh --exe EXE --out DIR [--runs N] [--sim SIM] [--port P] [--minutes M]
#                                 [--humans H] [--bot-env "K=V ..."] [--user-env "K=V ..."] [--server-env "K=V ..."]
#                                 [--role-env ROLE "K=V ..."] [--plain] [--keep-hashes] [--rendered ROLE]
#                                 [--results [S]] [--intro-presses] [--bot-delay S] [--names A,B,...] [--name-lines]
#
# EXE: a host_build.py --target win32 ssx3_host.exe (its SDL3.dll: next to it, else play/SDL3.dll). DIR: the results,
# outside the repos (they hold logs and, after a crash, minidumps: game memory; never commit them). N sessions run at
# once (ports P, P+1, ...; default 1 at 37100); SIM is the server's SSX3_NET_SIM (default lat=65; "none": off). Each
# process stops at its race's end (SSX3_RACE_EXIT) or after M minutes (default 9, through SSX3_CTL). The race: Snow
# Jam, H humans (default 2) + 6 - H AI, seed 1; every client rides forward with a jump every 5 s (SSX3_NET_PAD; slot s
# 7 s ticks behind slot 0); the bots of slots 2-5 ride characters of their own (1, 2, 3, 5). The disc: the path in
# tools/.harness/iso_path. Prints a line per session (exit codes, crashes, hashes checked / bad, the sound seam's
# line, the finish crossings) and exits 1 when any process crashed, exited non-zero or saw a bad hash.
# Round N3C: --server-env adds to the server's environment, --role-env ROLE to one client's (user, bot, bot2 .. bot5;
# after --bot-env, which goes to every bot). The summary gives the race tick at which each process left the results'
# first state ("ends together at T" when all agree; else "apart", a failure). --keep-hashes keeps each process's
# per-tick state hashes (SSX3_STATE_HASH_FILE: DIR/run<i>/ROLE.hashes.txt, about 10 MB each) for
# tools/online/compare_runs.py, and the summary compares each client's file with the server's over the finish window
# (from the first tick in AI state 6, the race over, to the end: "finish window ... identical"; else a failure); round
# N3I: with the client's corrected lines (compare_runs.py --corrected: its rollbacks' re-simulated ticks). The
# stage folder in %TEMP% is per exe and port, so runs on other ports can go at the same time.
# Round N3D: --rendered ROLE (repeatable) makes that client render as a player's does (hidden, the D3D11 back end:
# SSX3_GFX unset) so a memory regression shows; every process's peak working set is in its line ("[net] memory").
# --results [S]: the clients do not exit at the race's end; they show the results (SSX3_RACE_RESULTS=S, default 30)
# and go back to the menus, and each is stopped 10 s after its "back to the menus" line. Every process logs the race's
# standings at its end: the summary says whether they agree ("standings agree"; else a failure) and, with --results,
# each client's way to the menus.
# Round N3F: --intro-presses makes the user client's own pad press Cross on every second pad frame from boot to pad
# frame 4000 (SSX3_PAD_SCRIPT_FILE: the load, the pre-race and the barrier; its ride stays SSX3_NET_PAD's): the
# regression test of the tick-30 desync (docs/online/SESSION.md section 15), where a local press cut one machine's
# pre-race short. Every process logs the pre-race's length at the countdown ("countdown: after N ticks of the
# pre-race"): the summary's "pre-race together at N" (else "apart", a failure; "-" from a build before N3F).
# Round N3G: --bot-delay S starts the bots S seconds after the user client (play\ssx3_online.bat's bot starts 10 s
# late), so the user client waits at the load barrier ("waiting for players"): the summary's "user waited W s at the
# barrier" (from its log).
# Round N3H: --names gives the human slots' player names (comma separated, slot 0 first, up to 12 characters each;
# the descriptor's name fields, shown by the nametags and the spectate prompt); without it they are empty (P1, P2 ...).
# Round N3J: --name-lines writes them as the descriptor's "name" lines instead (play\ssx3_online.bat's form).
# Round OL3: a loaded client waits on its loading screen for the server's go (protocol 11), so the intros start
# together: the summary's "go" gives each client's time held there and how far after the go's time it left, and the
# spread of the clients' first intro ticks (the net clock: one machine's). --bot-delay or --bot-env
# SSX3_NET_LOAD_DELAY=MS (a slow loader) makes the user client wait there.
set -euo pipefail
. "$(dirname "$0")/../pc/env.sh"   # FORK, WS, DEPS, HARNESS, iso_path (tools/pc/env.sh)
EXE="" OUT="" RUNS=1 SIM=lat=65 PORT=37100 MINUTES=9 BOTENV="" USERENV="" SRVENV="" ROLEENV=() HUMANS=2 PLAIN=0 KEEP=0
RESULTS=0 PRESSES=0 BOTDELAY=0 NAMES="" NAMELINES=0
while [ $# -gt 0 ]; do
    case "$1" in
        --exe) EXE=$(realpath "$2"); shift 2;;
        --out) mkdir -p "$2"; OUT=$(cd "$2" && pwd); shift 2;;
        --runs) RUNS=$2; shift 2;;
        --sim) SIM=$2; shift 2;;
        --port) PORT=$2; shift 2;;
        --minutes) MINUTES=$2; shift 2;;
        --humans) HUMANS=$2; shift 2;;
        --bot-env) BOTENV=$2; shift 2;;
        --user-env) USERENV=$2; shift 2;;
        --server-env) SRVENV=$2; shift 2;;
        --role-env) ROLEENV+=("$2" "$3"); shift 3;;
        --plain) PLAIN=1; shift;;
        --keep-hashes) KEEP=1; shift;;
        --rendered) ROLEENV+=("$2" "SSX3_GFX="); shift 2;;
        --results) RESULTS=30; shift; case "${1:-}" in [0-9]*) RESULTS=$1; shift;; esac;;
        --intro-presses) PRESSES=1; shift;;
        --bot-delay) BOTDELAY=$2; shift 2;;
        --names) NAMES=$2; shift 2;;
        --name-lines) NAMELINES=1; shift;;
        *) echo "usage: $0 --exe EXE --out DIR [--runs N] [--sim SIM] [--port P] [--minutes M] [--humans H]" \
                "[--bot-env ENV] [--user-env ENV] [--server-env ENV] [--role-env ROLE ENV] [--plain]" \
                "[--keep-hashes] [--rendered ROLE] [--results [S]] [--intro-presses] [--bot-delay S]" \
                "[--names A,B,..] [--name-lines]" >&2
           exit 2;;
    esac
done
[ -f "$EXE" ] && [ -n "$OUT" ] || { echo "$0: --exe and --out are required" >&2; exit 2; }
case $HUMANS in 2|3|4|5|6) ;; *) echo "$0: --humans is 2 to 6" >&2; exit 2;; esac
ROLES="user bot"; for ((s = 2; s < HUMANS; s++)); do ROLES="$ROLES bot$s"; done
ISO=$(wslpath -w "$(iso_path)")
DLL=$(dirname "$EXE")/SDL3.dll; [ -f "$DLL" ] || DLL=$PLAY/SDL3.dll
WTEMP=$(cd /mnt/c && cmd.exe /d /c echo %TEMP% 2> /dev/null | tr -d '\r')
TAG=$(sha1sum "$EXE" | cut -c1-8)-$PORT     # round N3C: per port, so runs on other ports can go at the same time
WDIR="$WTEMP\\ssx3_loopback\\$TAG"
LDIR=$(wslpath -u "$WTEMP")/ssx3_loopback/$TAG

# the stage: the exe, the race descriptor, the pad script, role.bat
mkdir -p "$LDIR/runs"
cp "$EXE" "$LDIR/ssx3_host.exe"; cp "$DLL" "$LDIR/SDL3.dll"
P=$(dirname "$EXE")/prompts; [ -d "$P" ] && cp -r "$P" "$LDIR/"     # round N3J: the button prompts' atlases
printf '%s\r\n' "$ISO" > "$LDIR/iso_path.txt"
{
    printf 'ssx3race 1\nlocation 0\npath 2\nmode 0\nevent 0\ndifficulty 0\nrace_time 0\nbam 1\nhumans %d\n' "$HUMANS"
    printf 'mission 0\nai %d\nriders 6\ngates 0 1 2 3 4 5\nplayers 0 1 2 3 4 5\n' $((6 - HUMANS))
    printf 'seed 0x00000001\nintro 1\nrider_streams 1\n'
    chars=(4 0 1 2 3 5)                     # the humans' characters (slots 2-5: their own); the AI's are the game's
    IFS=, read -r -a names <<< "$NAMES"
    for s in 0 1 2 3 4 5; do
        ch=4 fl=2; [ $s -lt "$HUMANS" ] && ch=${chars[$s]} fl=$((2 | (s & 1)))
        nm=${names[$s]:-}; hex=$(printf '%s' "${nm:0:12}" | od -An -tx1 | tr -d ' \n')    # round N3H: --names
        [ $NAMELINES = 1 ] && hex=""
        printf 'slot %d ctrl %d char %d cheat 0 map 0 flags 0x0%d camera 0 aux 0 name %s\n' "$s" \
            "$([ $s = 1 ] && echo 1 || echo 0)" "$ch" "$fl" "$(printf '%-24s' "$hex" | tr ' ' 0)"
    done
    if [ $NAMELINES = 1 ]; then
        for s in 0 1 2 3 4 5; do
            if [ -n "${names[$s]:-}" ]; then printf 'name %d %s\n' "$s" "${names[$s]}"; fi
        done
    fi
} > "$LDIR/race.txt"
{
    for ((s = 0; s < HUMANS; s++)); do
        sh=$((s * 7))
        printf '%d %d 22=1\n' "$sh" "$s"
        for ((t = 270 + sh; t <= 20100; t += 300)); do
            printf '%d %d 10=1\n%d %d 10=0\n' "$t" "$s" "$((t + 30))" "$s"
        done
    done | sort -s -n -k1,1
} > "$LDIR/bot_ride.txt"
# round N3F: the user's own Cross presses (--intro-presses), as SSX3_PAD_SCRIPT_FILE's entries
[ $PRESSES = 0 ] || seq -f '%g-+1:cross' 0 2 3998 | paste -s -d, > "$LDIR/intro_presses.txt"
[ $PRESSES = 1 ] && ROLEENV+=(user "SSX3_PAD_SCRIPT_FILE=$WDIR\\intro_presses.txt")
sed 's/$/\r/' > "$LDIR/role.bat" <<'EOB'
@echo off
rem role.bat ROLE PORT DIR: one hidden process of a loopback race (tools/online/loopback_race.sh)
setlocal
set "HERE=%~dp0"
set /p SSX3_ISO=<"%HERE%iso_path.txt"
set "SSX3_HIDDEN=1"
set "SSX3_AUDIO=null"
set "SSX3_GFX=null"
set "SSX3_MOVIES=0"
set "SSX3_INTRO_MOVIES=0"
set "SSX3_STATE_HASH=1"
set "SSX3_NET_LOG=1800"
set "SSX3_CTL=%~3\%~1.ctl"
set "SSX3_SAVE_DIR=%~3\%~1"
set "SSX3_SETTINGS=%~3\%~1\settings.ini"
set "SSX3_CRASH_DIR=%~3"
if "%~1"=="server" (
  set "SSX3_SERVER=127.0.0.1:%~2"
  set "SSX3_RACE=%HERE%race.txt"
  set "SSX3_DEDICATED=1"
) else (
  set "SSX3_CONNECT=127.0.0.1:%~2"
  set "SSX3_NET_PAD=%HERE%bot_ride.txt"
  if not exist "%~3\results.txt" set "SSX3_RACE_EXIT=1"
  if exist "%~3\results.txt" set /p SSX3_RACE_RESULTS=<"%~3\results.txt"
)
if "%~1"=="user" set "SSX3_NET_SLOT=0"
if "%~1"=="bot" set "SSX3_NET_SLOT=1"
for %%k in (2 3 4 5) do if "%~1"=="bot%%k" set "SSX3_NET_SLOT=%%k"
rem round N3A: the session's test key (the server) and connect tokens (the clients), when the session made them
if "%~1"=="server" if exist "%~3\test.key" set "SSX3_NET_KEY_FILE=%~3\test.key"
if "%~1"=="server" if exist "%~3\race_id.txt" set /p SSX3_NET_RACE_ID=<"%~3\race_id.txt"
if exist "%~3\%~1.token" set "SSX3_NET_TOKEN=%~3\%~1.token"
if exist "%~3\keep_hashes" set "SSX3_STATE_HASH_FILE=%~3\%~1.hashes.txt"
if exist "%~3\%~1.env.bat" call "%~3\%~1.env.bat"
"%HERE%ssx3_host.exe" 2> "%~3\%~1.log"
>"%~3\%~1.exit" echo %errorlevel%
EOB

# keys RL RW PORT: a fresh test key (RL/test.key), a race id and a connect token per role (RL/ROLE.token) from the
# exe's stand-ins for the backend (docs/online/TOKENS.md); RW: RL as a Windows path. They stay in %TEMP%.
keys() {
    local rl=$1 rw=$2 port=$3 r slot=0 race=$(( (RANDOM << 15 | RANDOM) + 1 ))
    {
        # the helper runs read and could write settings / saves: the session's own folder, never the user's %APPDATA%
        printf '@echo off\nsetlocal\nset "SSX3_HIDDEN=1"\nset "SSX3_AUDIO=null"\nset "SSX3_SAVE_DIR=%s\\keys"\n' "$rw"
        printf 'set "SSX3_SETTINGS=%s\\keys\\settings.ini"\nset "SSX3_NET_GENKEY=%s\\test.key"\n' "$rw" "$rw"
        printf '"%s\\ssx3_host.exe" 2> "%s\\keys.log"\nset "SSX3_NET_GENKEY="\n' "$WDIR" "$rw"
        for r in $ROLES; do
            printf 'set "SSX3_NET_ISSUE=key=%s\\test.key,race=%d,server=127.0.0.1:%d,slot=%d,player=%d,' \
                   "$rw" "$race" "$port" "$slot" "$((slot + 1))"
            printf 'expire=%d,out=%s\\%s.token"\n"%s\\ssx3_host.exe" 2>> "%s\\keys.log"\n' \
                   "$((MINUTES * 60 + 600))" "$rw" "$r" "$WDIR" "$rw"
            slot=$((slot + 1))
        done
    } | sed 's/$/\r/' > "$rl/keys.bat"
    printf '%d\r\n' "$race" > "$rl/race_id.txt"
    (cd /mnt/c && cmd.exe /d /c "$rw\\keys.bat" > /dev/null 2>&1) || true
    [ -f "$rl/test.key" ] || { echo "$0: no test key (keys.log: $(tr -d '\r' < "$rl/keys.log" | tail -1))" >&2
                               return 1; }
}

# one session: the server, then the clients (ROLES); the results move to OUT/run<i>
session() {
    local i=$1 port=$((PORT + $1)) name=run$1 r v kv k
    local rl=$LDIR/runs/$name rw="$WDIR\\runs\\$name"
    rm -rf "$rl"; mkdir -p "$rl/server" "$rl/keys"; for r in $ROLES; do mkdir -p "$rl/$r"; done
    [ $PLAIN = 1 ] || keys "$rl" "$rw" "$port" || return 1
    [ $KEEP = 0 ] || : > "$rl/keep_hashes"
    [ $RESULTS = 0 ] || printf '%d\r\n' "$RESULTS" > "$rl/results.txt"
    : > "$rl/server.env.bat"
    # the server's conditioner through its env file (round N3C: as role.bat's 4th argument, cmd split "lat=65" at the
    # "=" and the server logged "SSX3_NET_SIM: malformed ...; off": no latency in any earlier loopback run)
    [ "$SIM" = none ] || printf 'set "SSX3_NET_SIM=%s"\r\n' "$SIM" >> "$rl/server.env.bat"
    for kv in $SRVENV; do printf 'set "%s"\r\n' "$kv" >> "$rl/server.env.bat"; done
    for r in $ROLES; do
        v=$([ $r = user ] && echo "$USERENV" || echo "$BOTENV"); : > "$rl/$r.env.bat"
        for kv in $v; do printf 'set "%s"\r\n' "$kv" >> "$rl/$r.env.bat"; done
        for ((k = 0; k < ${#ROLEENV[@]}; k += 2)); do
            [ "${ROLEENV[k]}" = "$r" ] || continue
            for kv in ${ROLEENV[k + 1]}; do printf 'set "%s"\r\n' "$kv" >> "$rl/$r.env.bat"; done
        done
    done
    (cd /mnt/c && cmd.exe /d /c "$WDIR\\role.bat" server "$port" "$rw" > /dev/null 2>&1) & local p1=$!
    sleep 8
    local pids=$p1
    for r in $ROLES; do
        local wait=0
        [ $r = user ] || wait=$BOTDELAY
        (sleep $wait; cd /mnt/c && cmd.exe /d /c "$WDIR\\role.bat" "$r" "$port" "$rw" > /dev/null 2>&1) &
        pids="$pids $!"
    done
    (sleep $((MINUTES * 60)); for r in server $ROLES; do echo exit > "$rl/$r.ctl"; done) & local dog=$!
    local menus=""
    if [ $RESULTS != 0 ]; then
        # round N3D: each client stops 10 s after it is back in the menus
        (declare -A at; while sleep 2; do
             for r in $ROLES; do
                 [ -z "${at[$r]:-}" ] && grep -a -q 'back to the menus' "$rl/$r.log" 2> /dev/null && at[$r]=$SECONDS
                 [ -n "${at[$r]:-}" ] && [ $((SECONDS - at[$r])) -ge 10 ] && echo exit > "$rl/$r.ctl"
             done
         done) & menus=$!
    fi
    wait $pids || true
    kill $dog $menus 2> /dev/null || true
    rm -rf "${OUT:?}/$name"; mkdir -p "$OUT/$name"
    mv "$rl"/*.log "$rl"/*.exit "$OUT/$name/" 2> /dev/null || true
    rm -f "$rl/race_id.txt"
    mv "$rl"/*.dmp "$rl"/*.txt "$OUT/$name/" 2> /dev/null || true
    rm -rf "$rl"                    # (the test key and the tokens with it)
}
for ((i = 0; i < RUNS; i++)); do session $i & sleep 2; done
wait

fail=0
for ((i = 0; i < RUNS; i++)); do
    d=$OUT/run$i line="run$i:"
    for r in server $ROLES; do
        code=$(tr -d '\r ' < "$d/$r.exit" 2> /dev/null || echo "?")
        crash=$(grep -a -c '^\[crash\] exception' "$d/$r.log" 2> /dev/null || true)
        [ "${crash:-0}" -gt 0 ] && code="$code (crashed)"
        line="$line $r $code"
        [ "$code" = 0 ] || fail=1
    done
    for r in $ROLES; do
        h=$(grep -a -h -o 'hashes [0-9]* checked, [0-9]* bad' "$d/$r.log" 2> /dev/null | tail -1)
        line="$line; $r ${h:-no hashes}"
        case "$h" in *", 0 bad"|"") ;; *) fail=1;; esac
    done
    seam=$(grep -a -h -o 'sound seam [a-z]*' "$d/bot.log" 2> /dev/null | tail -1)
    fin=$(grep -a -c 'slot [0-9] crossed the finish line' "$d/server.log" 2> /dev/null || true)
    sec=plain; grep -a -q 'connect tokens required' "$d/server.log" 2> /dev/null && sec=secure
    ends=""
    for r in server $ROLES; do
        ends="$ends $(grep -a -h -o 'race 1 over after race tick [0-9]*' "$d/$r.log" 2> /dev/null | tail -1 \
                      | grep -o '[0-9]*$' || echo -)"
    done
    set -- $ends
    if [ "$(printf '%s\n' "$@" | sort -u | wc -l)" = 1 ] && [ "$1" != - ]; then
        ends="together at $1"
    else
        ends="apart:$ends"; fail=1
    fi
    pre=""                          # round N3F: the pre-race's length (the first race's countdown line)
    for r in server $ROLES; do
        pre="$pre $(grep -a -h -o 'countdown: after [0-9]* ticks' "$d/$r.log" 2> /dev/null | head -1 \
                    | grep -o '[0-9][0-9]*' || echo -)"
    done
    set -- $pre
    if [ "$(printf '%s\n' "$@" | sort -u | wc -l)" = 1 ]; then
        pre="together at $1"
    else
        pre="apart:$pre"; fail=1
    fi
    # round N3G: the user client's wait at the load barrier, and its intro skip
    waited=$(grep -a -h -o '[0-9.]* s at the barrier' "$d/user.log" 2> /dev/null | head -1 | cut -d' ' -f1 || true)
    pre="$pre; user waited ${waited:--} s at the barrier"
    grep -a -q 'intro skipped by the player' "$d/user.log" 2> /dev/null && pre="$pre (intro skipped)"
    go="" its=""                    # round OL3: the go (the loading screens left together) and the intros' spread
    for r in $ROLES; do
        g=$(grep -a -h -o 'left [0-9]* ms after the load was done, [-0-9.]* ms' "$d/$r.log" 2> /dev/null | head -1 \
            | awk '{print $2 " ms held, +" $9 " ms"}')
        go="$go $r ${g:--};"
        its="$its $(grep -a -h -o "the pre-race's first tick (net clock [0-9.]*" "$d/$r.log" 2> /dev/null | head -1 \
                    | grep -o '[0-9.]*$')"
    done
    pre="$pre; go:$go intros $(printf '%s\n' $its | sort -n | awk 'NR == 1 { a = $1 } { b = $1 }
                                END { if (NR) printf "within %.1f ms", (b - a) * 1000; else printf "-" }')"
    win=""
    if [ $KEEP = 1 ]; then
        win="; finish window"
        for r in $ROLES; do
            # the race's ticks only: a client that shows the results (--results) goes on hashing its local replay,
            # whose AI ticks start again (the first step back after AI state 6, the race over)
            awk '$1 ~ /^[0-9]+$/ { if (over && $1 + 0 < last) exit; if ($3 == 6) over = 1; last = $1 + 0 } { print }' \
                "$d/$r.hashes.txt" > "$d/$r.race.hashes.txt"
            # round N3I: the client's corrected lines (its predicted ticks that a rollback re-simulated), not its
            # first runs, which differ from the server's for a misprediction's few ticks (a false positive before)
            if python3 "$FORK/tools/online/compare_runs.py" --corrected --from-state 6 --ignore rand.bx \
                   "$d/server.hashes.txt" "$d/$r.race.hashes.txt" > "$d/$r.window.txt" 2>&1; then
                win="$win $r identical"
            else
                win="$win $r DIFFERENT"; fail=1
            fi
        done
    fi
    # round N3D: the standings every process logged at its race's end, each process's peak working set, and with
    # --results each client's way from the results to the menus
    st=$(grep -a -h -o 'standings (rider: place, final score): .*' "$d/server.log" 2> /dev/null | tail -1)
    stand="standings agree"
    for r in $ROLES; do
        [ -n "$st" ] && [ "$(grep -a -h -o 'standings (rider: place, final score): .*' "$d/$r.log" 2> /dev/null \
                             | tail -1)" = "$st" ] || { stand="standings DIFFER ($r)"; fail=1; }
    done
    mem="; peak working set / private bytes (Windows)"
    for r in server $ROLES; do
        m=$(grep -a -h -o 'peak working set [0-9.]* MB' "$d/$r.log" 2> /dev/null | tail -1 | grep -o '[0-9.]*')
        p=$(grep -a -h -o 'peak private [0-9.]* MB' "$d/$r.log" 2> /dev/null | tail -1 | grep -o '[0-9.]*')
        mem="$mem $r ${m:-?}${p:+ / $p} MB"
    done
    res=""
    if [ $RESULTS != 0 ]; then
        res="; results"
        for r in $ROLES; do
            ov=$(grep -a -h -o 'the results: overlay [0-9]*' "$d/$r.log" 2> /dev/null | grep -o '[0-9]*$' | tr '\n' ' ')
            way=$(grep -a -h -o 'back to the menus ([^,)]*' "$d/$r.log" 2> /dev/null | tail -1 | sed 's/.*(//')
            res="$res $r: overlays ${ov:-none}-> ${way:-NOT BACK}"
            [ -n "$way" ] || fail=1
        done
    fi
    echo "$line; bot: ${seam:-no seam line}; finishes $fin; pre-race $pre; ends $ends$win; $sec; $stand$mem$res"
done
exit $fail
