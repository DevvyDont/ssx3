#!/usr/bin/env bash
# Round L1a (notes/launcher/DESIGN.md 8.2, test 4): the launcher on Windows, driven from WSL. Everything runs in a
# scratch folder of %TEMP%, hidden (the window off screen, never activated, no taskbar button), with APPDATA and
# LOCALAPPDATA pointed at scratch folders; the game is the stand-in (tests/standin) unless GAME_DIR names a dev build.
#
#   launcher/tests/windows/run.sh PUBLISH STANDIN [SHOTS]
#     PUBLISH  launcher/build.sh publish's folder;  STANDIN  launcher/build.sh standin's ssx3.exe
#     SHOTS    where the screenshots go (default: the scratch folder, deleted at the end)
#   GAME_DIR=DIR GAME_ISO=WINPATH     also Play a real ssx3.exe: DIR's files (a build of the game) copied in as the
#                                     installed version, the user's SSX 3 image named by a scratch disc.ini; the game
#                                     hidden (SSX3_HIDDEN) and stopped after GAME_SECONDS (default 40) through its
#                                     control file (SSX3_CTL "exit"), both passed through the launcher's environment
#
# Never while a game runs (checked first: an ssx3.exe or ssx3_host-*.exe from outside %TEMP%). Prints PASS / FAIL
# per test; exit 1 when any failed.
set -uo pipefail
HERE=$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)
PUBLISH=$(realpath "$1"); STANDIN=$(realpath "$2"); SHOTS=${3:+$(realpath -m "$3")}
ID=0.8.0-alpha+3f2a91c0
CONV=4e6e217ebe42cc1f0c879ff0b97fdb077fbf51cd1d77a8c6536b88905d056b9b   # 0.7.3's converter (64 hex digits, L1c1)
fails=0
ok() { echo "PASS $*"; }
bad() { echo "FAIL $*"; fails=$((fails + 1)); }

if [ ! -e /proc/sys/fs/binfmt_misc/WSLInterop ]; then echo "run: no WSL interop" >&2; exit 2; fi
cd /tmp
WTEMP=$(cmd.exe /c echo %TEMP% 2>/dev/null | tr -d '\r')
# Any game of the user's: a release's ssx3.exe or a dev build's ssx3_host-*.exe, by its ExecutablePath; the hidden
# tests of other rounds, which run from %TEMP%, are not the user's
games() {
    powershell.exe -NoProfile -Command "Get-CimInstance Win32_Process | Where-Object { (\$_.Name -like 'ssx3.exe' \
        -or \$_.Name -like 'ssx3_host*.exe') -and -not (\"\$(\$_.ExecutablePath)\").StartsWith('$WTEMP\\', \
        [StringComparison]::OrdinalIgnoreCase) } | ForEach-Object { \$_.ProcessId }" 2>/dev/null | tr -d '\r'
}
if [ -n "$(games)" ]; then
    echo "run: a game (ssx3.exe or ssx3_host-*.exe outside %TEMP%) is running: not now" >&2; exit 3
fi
WUSER=$(cmd.exe /c echo %USERNAME% 2>/dev/null | tr -d '\r')
W=$(wslpath "${TEST_ROOT:-$WTEMP}")/ssx3plus-l1a-$$      # (TEST_ROOT: a folder of %TEMP%\\ssx3*)
mkdir -p "$W"
[ -n "$SHOTS" ] || SHOTS=$W/shots
mkdir -p "$SHOTS"
win() { wslpath -w "$1"; }

# Two installs, each: the launcher's files (round LT: SSX3Plus.exe and launcher\bin\), launcher\state.txt,
# game\<id>\ (the stand-in and release.txt)
install() {
    local d=$1
    mkdir -p "$d/launcher" "$d/game/$ID"
    cp -r "$PUBLISH"/. "$d/"
    cp "$STANDIN" "$d/game/$ID/ssx3.exe"
    printf '# the tests fixture\nchannel=alpha\nseq=12\ngame=%s\nlauncher=1.0.0\n' "$ID" > "$d/launcher/state.txt"
    printf 'id=%s\nlabel=ALPHA 0.8.0 (3f2a91c0)\nconverter=%s\n' "$ID" "$CONV" > "$d/game/$ID/release.txt"
}
install "$W/i1"; install "$W/i2"
mkdir -p "$W/appdata" "$W/local"
export APPDATA=$(win "$W/appdata") LOCALAPPDATA=$(win "$W/local") SSX3PLUS_TEST=1
export SSX3_STANDIN_MS=1500 SSX3_STANDIN_EXIT=0 SSX3_STANDIN_OUT=$(win "$W/standin.txt")
export WSLENV=APPDATA/w:LOCALAPPDATA/w:SSX3PLUS_TEST/w:SSX3_STANDIN_MS/w:SSX3_STANDIN_EXIT/w:SSX3_STANDIN_OUT/w
. "$HERE/nopads.sh"      # no controller of this PC is opened
LOGS=$W/local/SSX3/logs
L1=$W/i1/SSX3Plus.exe; L2=$W/i2/SSX3Plus.exe

newest() { ls -t "$LOGS"/launcher-*.log 2>/dev/null | head -1; }
# GUARD=SCRIPT: run before every start; not exit 0 (the player's game or launcher runs): stop here (round LC1)
guard_first() { [ -z "${GUARD:-}" ] || "$GUARD" >/dev/null 2>&1 || { echo "run: GUARD says stop" >&2; exit 3; }; }
# run EXE ARGS...: the launcher in the foreground (90 s at most); its log is $LAST, the one log that is new (not the
# newest by time: a launcher already running may have written to its own log since)
run() {
    guard_first
    local before; before=$(ls "$LOGS" 2>/dev/null)
    (cd "$W" && timeout 90 "$@" >/dev/null 2>&1); RC=$?
    LAST=$LOGS/$(comm -13 <(echo "$before" | sort) <(ls "$LOGS" | sort) | grep '^launcher-' | head -1)
}
waitfor() {   # waitfor FILE TEXT SECONDS
    for _ in $(seq 1 $(($3 * 10))); do grep -q "$2" "$1" 2>/dev/null && return 0; sleep 0.1; done; return 1
}
cd "$W"

# 1. One launcher per install: a second start shows the first one's window and exits; another install runs beside
"$L1" --background --hold 12000 >/dev/null 2>&1 & P1=$!
sleep 1; F1=$(newest)
waitfor "$F1" "first frame" 30 || bad "1: the first launcher showed no frame"
run "$L1" --background --hold 5000
if grep -q "already open: the launcher holding this install was asked to show its window; exiting" "$LAST" \
   && waitfor "$F1" "show: a second start asked for the window" 5; then
    ok "1a: a second start of install 1 set the Show event and exited (rc $RC); the first one's window was shown"
else bad "1a: second start: $(tail -2 "$LAST" | tr '\n' ' ')"; fi
run "$L2" --background --hold 3000
grep -q "first frame" "$LAST" && ! grep -q "already open" "$LAST" \
    && ok "1b: install 2's launcher ran beside install 1's" || bad "1b: install 2: $(tail -2 "$LAST" | tr '\n' ' ')"
wait $P1
# A launcher.lock held by another process with no Show event (as from another Windows session): "already open"
LOCK=$(win "$W/i2/launcher/launcher.lock")
powershell.exe -NoProfile -Command \
    "\$f=[IO.File]::Open('$LOCK','OpenOrCreate','ReadWrite','None'); Start-Sleep 9; \$f.Close()" >/dev/null 2>&1 &
PH=$!
sleep 2
run "$L2" --background --shot "$(win "$SHOTS/win_05_already_open.png")" --exit
grep -q "already open elsewhere" "$LAST" && [ -f "$SHOTS/win_05_already_open.png" ] \
    && ok "1c: a held launcher.lock without a Show event: the 'already open' screen" || bad "1c: $(tail -2 "$LAST")"
wait $PH

# 2. Play with the stand-in: exit codes 0, 3, 20, 0xC0000005; its environment; not started suspended
for code in 0 3 20 0xC0000005; do
    rm -f "$W/standin.txt"
    SSX3_STANDIN_EXIT=$code run "$L1" --background --auto-play --exit-after-game \
        --shot "$(win "$SHOTS/win_play_exit_$code.png")"
    want=$(case $code in 0) echo "Normal, code 0";; 3) echo "DiscCheckFailed, code 3";;
           20) echo "UpdateRequested, code 20";; *) echo "Crashed, code 0xC0000005 (access violation)";; esac)
    if grep -q "play: the game ended: $want" "$LAST" && grep -q "PLAY is greyed while the game runs" "$LAST" \
       && grep -q "while playing: hidden to the notification area" "$LAST"; then
        ok "2: exit $code -> \"$want\"; PLAY greyed while it ran; hidden to the notification area"
    else bad "2: exit $code: $(grep 'play:' "$LAST" | tail -3 | tr '\n' ' ')"; fi
done
S=$W/standin.txt
tr -d '\r' < "$S" > "$S.lf"        # the stand-in writes text mode (CRLF)
crash=$(win "$W/local")\\SSX3\\crashes
VER=$(tr -d '\r\n' < "$HERE/../../VERSION")    # the launcher's own version (not state.txt's)
if grep -qx "SSX3_LAUNCHER=$VER" "$S.lf" && grep -qxF "SSX3_CRASH_DIR=$crash" "$S.lf" && grep -qx "args=0" "$S.lf" \
   && grep -qxF "cwd=$(win "$W/i1/game/$ID")" "$S.lf"; then
    ok "2e: the game saw SSX3_LAUNCHER=$VER, SSX3_CRASH_DIR=%LOCALAPPDATA%\\SSX3\\crashes, its folder, no arguments"
else bad "2e: $(tr '\n' ' ' < "$S.lf")"; fi
# Not suspended: while the stand-in sleeps, its thread waits on the delay (Sleep), never "Suspended"
rm -f "$S"
SSX3_STANDIN_MS=5000 "$L1" --background --auto-play --exit-after-game >/dev/null 2>&1 & P1=$!
waitfor "$S" "pid=" 20; SPID=$(sed -n 's/^pid=//p' "$S" | tr -d '\r')
TS=$(powershell.exe -NoProfile -Command \
    "(Get-Process -Id $SPID).Threads | ForEach-Object { \"\$(\$_.ThreadState)/\$(\$_.WaitReason)\" }" 2>/dev/null \
    | tr -d '\r' | sort | uniq -c | tr '\n' ' ')
wait $P1
[[ "$TS" != *Suspended* && "$TS" == *ExecutionDelay* ]] \
    && ok "2f: the game's threads while it ran: $TS(none suspended)" \
    || bad "2f: threads: $TS"

# 3. The launcher closed while the game runs: the game keeps running; a new launcher takes the install's lock
rm -f "$S"
# Started as Explorer starts it (Start-Process: no inherited handles), not by run: a Windows program started from
# WSL gets pipes as its standard handles, the game inherits them, and WSL's side waits until the game closes them
before=$(ls "$LOGS")
SSX3_STANDIN_MS=6000 powershell.exe -NoProfile -Command "\$p = Start-Process -PassThru -FilePath '$(win "$L1")' \
    -WorkingDirectory '$(win "$W")' -ArgumentList '--background','--auto-play','--quit-after-start'; \
    \$p.WaitForExit()" >/dev/null 2>&1
LAST=$LOGS/$(comm -13 <(echo "$before" | sort) <(ls "$LOGS" | sort) | grep '^launcher-' | head -1)
# The launcher has exited: the game's report has its pid but not yet its end
SPID=$(grep -o 'play: started .*, pid [0-9]*' "$LAST" | grep -o '[0-9]*$')
if grep -q "quit (the game keeps running)" "$LAST" && waitfor "$S" "pid=" 5 && ! grep -q "ended=1" "$S"; then
    ok "3a: the launcher closed; the game (pid $SPID) was still running"
else bad "3a: pid ${SPID:-?}, report: $(tr -d '\r' < "$S" | tr '\n' ' '); $(tail -2 "$LAST" | tr '\n' ' ')"; fi
run "$L1" --background --hold 1500
grep -q "first frame" "$LAST" && ! grep -q "already open" "$LAST" \
    && ok "3b: while that game runs, a new launcher takes launcher.lock (the game holds no handle of it)" \
    || bad "3b: $(tail -2 "$LAST" | tr '\n' ' ')"
waitfor "$S" "ended=1" 15 && ok "3c: the game ran to its end on its own" || bad "3c: the stand-in did not end"

# 4. The pads (round LC1): SDL3 virtual gamepads, an Xbox, a PlayStation 5, a PlayStation 4 and a Switch one: a press
#    while the window is not active does nothing; each shows its own buttons once used; the one used goes away
run "$L1" --background --pad-selftest --shot "$(win "$SHOTS/win_pad.png")"
grep -q "selftest: PASS" "$LAST" && ! grep -q "FAILED" "$LAST" \
    && ok "4: the pads: $(grep -c 'selftest: ok' "$LAST") checks" || bad "4: $(grep selftest "$LAST" | tr '\n' ' ')"
grep -o 'selftest: ok: .*' "$LAST" | sed 's/^selftest: ok:/INFO /'

# 5. The first frame, 4 starts; the home and settings rendered by the app itself
times=""
for n in 1 2 3 4; do
    run "$L1" --background --shot "$(win "$SHOTS/win_01_home.png")" --exit
    times="$times $(grep -o 'first frame: [0-9]* ms' "$LAST" | grep -o '[0-9]*')"
done
echo "INFO first frame (ms after the process started):$times"
echo "INFO $(grep -o 'window: .*' "$LAST")"
# each of Settings' tabs, and Home at the smallest size (round LC1)
for s in general updates games about; do
    run "$L1" --background --no-auto --screen $s --shot "$(win "$SHOTS/win_02_settings_$s.png")" --exit
    [ -f "$SHOTS/win_02_settings_$s.png" ] || bad "5: no shot of Settings > $s"
done
run "$L1" --background --no-auto --size 960x540 --shot "$(win "$SHOTS/win_03_home_960x540.png")" --exit
[ -f "$SHOTS/win_03_home_960x540.png" ] && ok "5: Home, Settings' four tabs and the smallest window rendered" \
    || bad "5: no shot at 960 x 540"

# 6. A real ssx3.exe (GAME_DIR): Play reaches the title and exits; its log in the scratch LOCALAPPDATA
if [ -n "${GAME_DIR:-}" ]; then
    rm -rf "$W/i1/game/$ID"; mkdir -p "$W/i1/game/$ID"; cp -r "$GAME_DIR"/. "$W/i1/game/$ID/"
    printf 'id=%s\nlabel=ALPHA 0.8.0 (3f2a91c0)\nconverter=%s\n' "$ID" "$CONV" > "$W/i1/game/$ID/release.txt"
    mkdir -p "$W/appdata/SSX3"
    printf 'iso_path = %s\r\n' "$GAME_ISO" > "$W/appdata/SSX3/disc.ini"
    CTL=$W/game.ctl
    # SSX3_LOG_FILE=1: the game writes its log file only when its stderr is a console (logfile.c Due()); started
    # from WSL, the launcher's and so the game's standard handles are pipes
    export SSX3_HIDDEN=1 SSX3_CTL=$(win "$CTL") SSX3_LOG_FILE=1
    ( sleep "${GAME_SECONDS:-40}"; echo exit > "$CTL" ) & PC=$!
    WSLENV=$WSLENV:SSX3_HIDDEN/w:SSX3_CTL/w:SSX3_LOG_FILE/w run "$L1" --background --auto-play --exit-after-game \
        --shot "$(win "$SHOTS/win_real_game_after.png")"
    wait $PC
    G=$(ls -t "$LOGS"/ssx3-*.log 2>/dev/null | head -1)
    if grep -q "play: the game ended: Normal, code 0" "$LAST" && [ -n "$G" ]; then
        ok "6: the real game started by the launcher ran and exited 0; its log $(basename "$G") ($(wc -l < "$G") lines)"
        cp "$G" "$SHOTS/real_game_log.txt"
        grep -i -m3 -E "title|intro|disc ok|SSX3_CTL" "$G" | sed 's/^/INFO game: /' 
    else bad "6: $(grep 'play:' "$LAST" | tail -2 | tr '\n' ' ') game log: ${G:-none}"; fi
fi

# 7. The logs: 5 kept, and no Windows user name in any
n=$(ls "$LOGS"/launcher-*.log | wc -l)
[ "$n" -le 5 ] && ok "7a: $n launcher logs kept after more than 15 runs (5 at most)" \
    || bad "7a: $n launcher logs"
if [ -n "$WUSER" ] && grep -qi -- "$WUSER" "$LOGS"/launcher-*.log; then bad "7b: a log names the Windows user"
else ok "7b: no launcher log names the Windows user (paths read %USERPROFILE%\\...)"; fi
grep -h "install \|data: " "$(newest)" | sed 's/^/INFO /' | head -2

cp "$LOGS"/launcher-*.log "$SHOTS/" 2>/dev/null
[ "$SHOTS" = "$W/shots" ] || rm -rf -- "${W:?}"
echo "windows tests: $fails failed"
[ $fails -eq 0 ]
