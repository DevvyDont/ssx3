#!/bin/bash
# cross_pc.sh: an online race between this PC and a second Windows PC over Tailscale (rounds N1I, N1I2, N3B;
# docs/online/SESSION.md section 9). Every process is the Windows exe, hidden, with null graphics and audio (WSL's NAT
# drops UDP from Windows to Linux, so nothing runs on Linux). Slot 0 (the "user", scripted) always runs on this PC and
# slot 1 (the scripted "bot" rider) on the second PC; the server runs on either.
#
#   tools/online/cross_pc.sh stage              # the exe, SDL3.dll, the race files and the .bats to both PCs
#   tools/online/cross_pc.sh run NAME [options] # one whole race; results in $XPC_OUT/NAME (logs, hashes, summary.txt)
#   tools/online/cross_pc.sh summary NAME       # the summary of a run again
#   tools/online/cross_pc.sh host [options]     # a rendered test: the server and the bot (slot 1) here, hidden; the
#                                               # player starts ssx3_xpc_play.bat at the second PC's desktop (slot 0)
#   tools/online/cross_pc.sh keys               # lists any key or token left on either PC (none, between runs)
#   tools/online/cross_pc.sh clean [--keep-play] # removes what stage and run put on both PCs (not $XPC_OUT);
#                                               # --keep-play keeps what ssx3_xpc_play.bat needs on the second PC
#   tools/online/cross_pc.sh stage-hub          # the hub across both PCs (round XH1): the play build's exe, SDL3.dll,
#                                               # prompts\ and ssx3_hub_join.bat to the second PC's hub folder
#
# run's options:
#   --server there|here  the PC that runs the server (default there: the second PC; its SSH session has no desktop,
#                        so no firewall prompt can show there)
#   --bind ADDR          the server's bind address (default: that PC's Tailscale IP; 0.0.0.0 for every interface)
#   --sim SIM            the server's network conditioner on top of the link (SSX3_NET_SIM, e.g. lat=100,jit=10,loss=2)
#   --cut                the far client (the one not on the server's PC) loses its link for 3 s at race tick 3,000
#   --reject             before the riders join, three clients on the far PC that the server must refuse: "stale" (a
#                        token that expired a minute ago), "other" (a token for the other PC's address) and "plain"
#                        (no token; it gives up after 120 s); then the race as usual (round N3B; secure runs only)
#   --port N             the UDP port (default 27800)
#   --minutes N          the watchdog: every process is told to exit after N minutes (default 12; host: 20)
#   --plain              the LAN mode: no key, plain UDP (round N3A; by default the race is secure, as below)
# host takes --sim, --port, --minutes and --plain. Round N3A (docs/online/TOKENS.md): each run (and host) makes a
# fresh test key, a race id and a connect token per player here, with the exe's stand-ins for the backend, in this
# PC's %TEMP% folder; the second PC gets what its processes need (the server's key, the bot's or the player's token)
# over the same SSH. They are deleted when the run ends (or is interrupted), before the results are fetched: never in
# $XPC_OUT or git; the run then lists what is left on either PC (round N3B: nothing). Each client's connect is timed
# by logwatch.ps1 beside it (the game's log lines carry no time): ROLE.watch.txt, in the summary. XPC_PROMPTS
# (stage): a folder on the second PC with the button prompts (prompts\), copied beside the exe there for the game.
#
# Environment: XPC_HOST (ssh user@address of the second PC) and XPC_KEY (its SSH key, a Windows path) are required:
# from the environment, else the checkout's untracked tools/.local.env (tools/pc/env.sh). XPC_RDIR (the second
# PC's folder, default C:\ssx3test\n1i), XPC_RISO (the disc image there, default C:\ssx3test\ssx3.iso), XPC_HUBDIR
# (stage-hub's folder there, default C:\ssx3test\hub), XPC_PLAY (stage-hub's source, default PLAY (tools/pc/env.sh):
# tools/pc/play.sh's folder; its ssx3_hub.bat names the exe, XPC_HUBEXE another), XPC_ISO
# (this PC's, default play/ssx3.bat's), XPC_EXE (default play/dev/.build/o2/ssx3_host.exe,
# tools/pc/play.sh's default; play/dev/.build/o0/ssx3_host.exe is its -O0 one), XPC_OUT (results, default
# $TMPDIR/ssx3_xpc). This PC's processes run from %TEMP%\ssx3_xpc (a write to the \\wsl.localhost share takes
# 40-120 ms: round N1F).
# Firewall: nothing is changed. Tailscale's own rule "Tailscale-In" admits any inbound traffic to the PC's Tailscale
# IP on the Private profile, which the Tailscale adapter has (SESSION.md section 9.2).
# The exe holds data from the user's disc: it goes to the user's own second PC over SSH only (CLAUDE.md rule 1's
# private-testing exception); never anywhere else.
set -euo pipefail
SELF=$(cd "$(dirname "$0")" && pwd)/$(basename "$0")
. "$(dirname "$0")/../pc/env.sh"   # FORK, WS (tools/pc/env.sh); XPC_* settings from tools/.local.env
HOST=${XPC_HOST:-}
KEY=${XPC_KEY:-}
case "${1:-}" in stage|run|host|keys|clean|stage-hub)
    [ -n "$HOST" ] && [ -n "$KEY" ] || { echo "cross_pc: set XPC_HOST (ssh user@address of the second PC) and XPC_KEY" \
        "(its SSH key, a Windows path), in the environment or in $FORK/tools/.local.env (gitignored)" >&2; exit 2; };;
esac
RDIR=${XPC_RDIR:-'C:\ssx3test\n1i'}
HDIR=${XPC_HUBDIR:-'C:\ssx3test\hub'}
RISO=${XPC_RISO:-'C:\ssx3test\ssx3.iso'}
EXE=${XPC_EXE:-$PLAY/.build/o2/ssx3_host.exe}
OUT=${XPC_OUT:-${TMPDIR:-/tmp}/ssx3_xpc}
OSSH=/mnt/c/Windows/System32/OpenSSH
TS="/mnt/c/Program Files/Tailscale/tailscale.exe"
cd /mnt/c                                       # Windows programs started from a \\wsl.localhost cwd warn
WTEMP=$(cmd.exe /d /c echo %TEMP% 2>/dev/null | tr -d '\r')
LWIN="$WTEMP\\ssx3_xpc"                         # this PC's folder (Windows path) ...
LDIR=$(wslpath -u "$WTEMP")/ssx3_xpc            # ... and from WSL

rsh() { "$OSSH/ssh.exe" -n -o BatchMode=yes -o ConnectTimeout=15 -i "$KEY" "$HOST" "$@" | tr -d '\r'; }
rcp() { "$OSSH/scp.exe" -q -o BatchMode=yes -i "$KEY" "$@"; }
win() { wslpath -w "$1"; }
here_ip() { "$TS" ip -4 | tr -d '\r' | head -1; }
there_ip() { echo "${HOST#*@}"; }

# The race (N1A's 2-human Multi Play descriptor, RACE.md section 2) and the scripted pads: tools/pc/play.sh's online
# launcher writes the same two files.
race_files() {
    {
        printf '# SSX 3 race descriptor (pc/net/race.cpp; docs/online/RACE.md): written by tools/online/cross_pc.sh\n'
        printf 'ssx3race 1\nlocation 0\npath 2\nmode 0\nevent 0\ndifficulty 0\nrace_time 0\nbam 1\nhumans 2\n'
        printf 'mission 0\nai 4\nriders 6\ngates 0 1 2 3 4 5\nplayers 0 1 2 3 4 5\nseed 0x00000001\nintro 1\n'
        printf 'rider_streams 1\n'
        for s in 0 1 2 3 4 5; do
            printf 'slot %d ctrl %d char %d cheat 0 map 0 flags 0x0%d camera 0 aux 0 name %s\n' "$s" \
                "$([ $s = 1 ] && echo 1 || echo 0)" "$([ $s = 1 ] && echo 0 || echo 4)" \
                "$([ $s = 1 ] && echo 3 || echo 2)" 000000000000000000000000
        done
    } > "$1/race.txt"
    {
        printf '# race input (tools/online/cross_pc.sh): forward, a jump every 300 ticks\n'
        for s in 0 1; do
            sh=$((s * 7))
            printf '%d %d 22=1\n' "$sh" "$s"
            for ((t = 270 + sh; t <= 20100; t += 300)); do
                printf '%d %d 10=1\n%d %d 10=0\n' "$t" "$s" "$((t + 30))" "$s"
            done
        done | sort -s -n -k1,1
    } > "$1/bot_ride.txt"
}

# xpc_role.bat ROLE ADDR PORT DIR SIM: one process. ROLE server binds ADDR:PORT; user (slot 0), bot (slot 1) and
# run --reject's stale, other and plain (their token's slot, or none) connect to it. SIM is SSX3_NET_SIM with '#'
# for '=' and '+' for ',' (cmd splits arguments at both), or none.
# Logs, the state hash file and the control file (echo exit > DIR\ROLE.ctl ends it) are DIR\ROLE.*.
role_bat() {
    sed 's/$/\r/' > "$1/xpc_role.bat" <<'EOF'
@echo off
rem xpc_role.bat ROLE ADDR PORT DIR SIM: one process of a cross-PC online race (tools/online/cross_pc.sh; docs/online/
rem SESSION.md section 9). Hidden, null graphics and audio, its own saves and settings in DIR\ROLE\.
setlocal
set "HERE=%~dp0"
set /p SSX3_ISO=<"%HERE%iso_path.txt"
set "SSX3_HIDDEN=1"
set "SSX3_AUDIO=null"
set "SSX3_GFX=null"
set "SSX3_MOVIES=0"
set "SSX3_INTRO_MOVIES=0"
set "SSX3_STATE_HASH=1"
set "SSX3_STATE_HASH_FILE=%~4\%~1.hashes.txt"
set "SSX3_NET_LOG=1800"
set "SSX3_CTL=%~4\%~1.ctl"
set "SSX3_SAVE_DIR=%~4\%~1"
set "SSX3_SETTINGS=%~4\%~1\settings.ini"
set "SSX3_NET_SIM=%~5"
if "%SSX3_NET_SIM%"=="none" set "SSX3_NET_SIM="
if defined SSX3_NET_SIM set "SSX3_NET_SIM=%SSX3_NET_SIM:#==%"
if defined SSX3_NET_SIM set "SSX3_NET_SIM=%SSX3_NET_SIM:+=,%"
if not exist "%~4\%~1" mkdir "%~4\%~1"
if "%~1"=="server" (
  set "SSX3_SERVER=%~2:%~3"
  set "SSX3_RACE=%HERE%race.txt"
  set "SSX3_DEDICATED=1"
) else (
  set "SSX3_CONNECT=%~2:%~3"
  set "SSX3_NET_PAD=%HERE%bot_ride.txt"
  set "SSX3_RACE_EXIT=1"
)
if "%~1"=="user" set "SSX3_NET_SLOT=0"
if "%~1"=="bot" set "SSX3_NET_SLOT=1"
rem round N3A: the run's test key (the server) and connect tokens (the clients), when the run made them
if "%~1"=="server" if exist "%~4\test.key" set "SSX3_NET_KEY_FILE=%~4\test.key"
if "%~1"=="server" if exist "%~4\race_id.txt" set /p SSX3_NET_RACE_ID=<"%~4\race_id.txt"
if exist "%~4\%~1.token" set "SSX3_NET_TOKEN=%~4\%~1.token"
echo [xpc] %~1: %COMPUTERNAME%, %~2:%~3, sim "%SSX3_NET_SIM%", %DATE% %TIME%> "%~4\%~1.start.txt"
"%HERE%ssx3_host.exe" 2> "%~4\%~1.log"
echo [xpc] %~1: exit code %errorlevel%, %DATE% %TIME%>> "%~4\%~1.start.txt"
EOF
}

# ssx3_xpc_play.bat [--plain] [SERVER]: the player's rendered game on the second PC (slot 0), started by hand at its
# desktop. Secure by default (round N3B): it joins with play.token, the race's connect token that "host" sends beside
# it and deletes when it ends; without one it says so and stops. --plain: the LAN mode (no token), for "host --plain".
play_bat() {
    sed 's/$/\r/' > "$1/ssx3_xpc_play.bat" <<EOF
@echo off
rem ssx3_xpc_play.bat [--plain] [SERVER]: SSX 3 online over the internet, your game in a window on this PC (rounds
rem N1I, N3B; docs/online/SESSION.md section 9). The server and a scripted rider run hidden on the main PC: start
rem them there first, in WSL:  tools/online/cross_pc.sh host   (or: host --sim lat=100,jit=10,loss=2)
rem That sends this folder the race's connect token (play.token), which this file uses: the race is secure (connect
rem tokens, every packet encrypted). Then run this file at this PC's desktop (not over SSH). You are slot 0 against
rem the scripted rider; the race starts when both are ready, and the game exits at the race's end (or close its
rem window). The main PC deletes play.token when its server ends. Log: play\\client.log.
rem --plain: the LAN mode, no token, against "cross_pc.sh host --plain" only (a secure server ignores it).
setlocal
pushd "%~dp0"
set "PLAIN="
if /i "%~1"=="--plain" set "PLAIN=1"
if defined PLAIN shift
set "SERVER=%~1"
if "%SERVER%"=="" set "SERVER=$2:27800"
set "SSX3_NET_TOKEN="
set "MODE=plain (the LAN mode, no token)"
if defined PLAIN goto run
if exist play.token goto secure
echo No connect token here (play.token). Start the server on the main PC first, in WSL:
echo     tools/online/cross_pc.sh host
echo It sends this race's token to this folder; then run this file again. The LAN mode (no token):
echo     cross_pc.sh host --plain   on the main PC, then   ssx3_xpc_play.bat --plain   here.
popd
pause
exit /b 1
:secure
set "SSX3_NET_TOKEN=%CD%\\play.token"
set "MODE=secure (this race's connect token)"
:run
set /p SSX3_ISO=<iso_path.txt
set "SSX3_CONNECT=%SERVER%"
set "SSX3_NET_SLOT=0"
set "SSX3_NET_LOG=1800"
set "SSX3_RACE_EXIT=1"
set "SSX3_INTRO_MOVIES=0"
set "SSX3_SAVE_DIR=%CD%\\play"
set "SSX3_SETTINGS=%CD%\\play\\settings.ini"
if not exist play mkdir play
if exist play\\client.log move /y play\\client.log play\\client.prev.log > nul
echo SSX 3 online: joining %SERVER% as slot 0, %MODE%.
echo If Windows asks about ssx3_host.exe and the network, choose Allow.
"%~dp0ssx3_host.exe" 2> play\\client.log
set "RC=%errorlevel%"
echo The game has ended (exit code %RC%; log: %CD%\\play\\client.log).
if "%RC%"=="3" echo The server refused this game or stopped answering: the log's "[net] client:" lines say why.
popd
pause
EOF
}

# logwatch.ps1 LOG OUT [SECONDS]: times a client's connect (round N3B). The game's log lines carry no time, so this
# reads the growing log (its stderr file) and writes each "[net]" line with the milliseconds since the watch began:
# polling every 1 ms, then spinning from "connecting to" for 5 s (the handshake's few round trips need better than the
# timer's 15.6 ms). It ends at "accepted as", "exiting" or after SECONDS (default 300).
watch_ps1() {
    sed 's/$/\r/' > "$1/logwatch.ps1" <<'EOF'
param([string]$Log, [string]$Out, [int]$Seconds = 300)
# logwatch.ps1: a client's "[net]" log lines with the ms since this watch began (tools/online/cross_pc.sh, round N3B)
$sw = [Diagnostics.Stopwatch]::StartNew()
$pos = 0; $buf = ''; $spinTo = -1.0; $done = $false; $first = $true
$w = New-Object IO.StreamWriter($Out)
while (-not $done -and $sw.Elapsed.TotalSeconds -lt $Seconds) {
    $now = $sw.Elapsed.TotalMilliseconds
    if (Test-Path -LiteralPath $Log) {
        try {
            $fs = [IO.File]::Open($Log, 'Open', 'Read', 'ReadWrite, Delete')
            if ($fs.Length -gt $pos) {
                $fs.Position = $pos
                $b = New-Object byte[] ($fs.Length - $pos)
                $n = $fs.Read($b, 0, $b.Length)
                $pos += $n
                $buf += [Text.Encoding]::ASCII.GetString($b, 0, $n)
            }
            $fs.Close()
        } catch { }
        while (($i = $buf.IndexOf("`n")) -ge 0) {
            $line = $buf.Substring(0, $i).TrimEnd("`r")
            $buf = $buf.Substring($i + 1)
            if ($line -match '^\[net\] (client|data hash)') {
                $w.WriteLine(('{0:F1} {1}{2}' -f $now, $(if ($first) { '(first read) ' } else { '' }), $line))
                $w.Flush()
            }
            if ($line -match 'connecting to') { $spinTo = $now + 5000 }
            if ($line -match 'accepted as|client: exiting') { $done = $true }
        }
        $first = $false
    }
    if ($now -ge $spinTo) { Start-Sleep -Milliseconds 1 }
}
$w.Close()
EOF
}

stage() {
    [ -f "$EXE" ] || { echo "no $EXE (host_build.py --target win32)" >&2; exit 1; }
    local dll iso st sum rsum f
    dll=$(dirname "$EXE")/SDL3.dll
    [ -f "$dll" ] || dll=$PLAY/SDL3.dll
    iso=${XPC_ISO:-$(tr -d '\r' < "$PLAY/ssx3.bat" | sed -n 's/^set "SSX3_ISO=\(.*\)"$/\1/p' | head -1)}
    [ -n "$iso" ] || { echo "set XPC_ISO (this PC's disc image, a Windows path)" >&2; exit 1; }
    st=$(mktemp -d)
    race_files "$st"
    role_bat "$st"
    play_bat "$st" "$(here_ip)"
    watch_ps1 "$st"
    mkdir -p "$LDIR"
    cp "$EXE" "$LDIR/ssx3_host.exe"
    cp "$dll" "$LDIR/SDL3.dll"
    cp "$st"/race.txt "$st"/bot_ride.txt "$st"/xpc_role.bat "$st"/logwatch.ps1 "$LDIR/"
    printf '%s\r\n' "$iso" > "$LDIR/iso_path.txt"
    printf '%s\r\n' "$RISO" > "$st/iso_path.txt"
    echo "here: $LWIN ($(here_ip))"
    rsh "if not exist $RDIR mkdir $RDIR" > /dev/null
    for f in ssx3_host.exe SDL3.dll; do
        sum=$(sha256sum "$LDIR/$f" | cut -c1-64)
        rsum=$(rsh "powershell -NoProfile -Command \"if (Test-Path $RDIR\\$f) { (Get-FileHash $RDIR\\$f).Hash }\"" |
               tr 'A-F' 'a-f')
        if [ "$sum" != "$rsum" ]; then
            echo "there: sending $f"
            tar -C "$LDIR" -czf "$st/$f.tgz" "$f"
            rcp "$(win "$st/$f.tgz")" "$HOST:${RDIR//\\//}/$f.tgz"
            rsh "cd /d $RDIR && tar -xzf $f.tgz && del $f.tgz" > /dev/null
        fi
    done
    for f in race.txt bot_ride.txt xpc_role.bat logwatch.ps1 ssx3_xpc_play.bat iso_path.txt; do
        rcp "$(win "$st/$f")" "$HOST:${RDIR//\\//}/$f"
    done
    # the button prompts for the rendered game: XPC_PROMPTS names a folder on the second PC that has them
    [ -z "${XPC_PROMPTS:-}" ] ||
        rsh "if not exist $RDIR\\prompts xcopy /e /i /q $XPC_PROMPTS $RDIR\\prompts" > /dev/null
    rm -f "$st"/*.txt "$st"/*.bat "$st"/*.ps1 "$st"/*.tgz
    rmdir "$st"
    echo "there: $RDIR ($(there_ip)): $(rsh "dir /b $RDIR" | tr '\n' ' ')"
}

# stage-hub (round XH1; SESSION.md section 9.8, PLAYTEST.md): what the second PC's ssx3_hub_join.bat needs, from the
# play build (tools/pc/play.sh writes the .bat, with this PC's Tailscale address as its default): the exe (as
# ssx3_host.exe), SDL3.dll, prompts\ and the .bat, each sent only when its hash differs from the copy there.
# iso_path.txt: the second PC's existing one ($RDIR's), else XPC_RISO. The game's settings, saves, sign-in and logs
# stay in that folder (save\, logs\), never in that PC's %APPDATA%. Stage while no game runs from that folder.
stage_hub() {
    local play=${XPC_PLAY:-$PLAY} exe st f sum have n=0 files two
    exe=$(tr -d '\r' < "$play/ssx3_hub.bat" 2> /dev/null | sed -n 's/^set "EXE=\(.*\)"$/\1/p' | head -1 || true)
    exe=${XPC_HUBEXE:-$play/$exe}
    two=$play/second_pc                     # round PF: play.sh writes the second PC's launchers there
    [ -f "$two/ssx3_hub_join.bat" ] || two=$play
    [ -f "$exe" ] && [ -f "$two/ssx3_hub_join.bat" ] && [ -d "$play/prompts" ] ||
        { echo "no hub build in $play (its exe, ssx3_hub_join.bat, prompts\\): run tools/pc/play.sh first" >&2
          exit 1; }
    st=$(mktemp -d)
    mkdir "$st/prompts"
    cp "$exe" "$st/ssx3_host.exe"
    cp "$play/SDL3.dll" "$two/ssx3_hub_join.bat" "$st/"
    [ ! -f "$two/ssx3_solo.bat" ] || cp "$two/ssx3_solo.bat" "$st/"     # the offline launcher (play.sh)
    cp "$play"/prompts/* "$st/prompts/"
    rsh "if not exist $HDIR\\prompts mkdir $HDIR\\prompts" > /dev/null
    have=$(rsh "powershell -NoProfile -Command \"cd $HDIR; Get-ChildItem -Recurse -File | % {" \
               "(Get-FileHash \$_.FullName).Hash + ' ' + (Resolve-Path -Relative \$_.FullName) }\"" |
           awk '{ p = $2; gsub(/\\/, "/", p); sub(/^\.\//, "", p); print tolower($1), p }')
    # (a list, not a read loop: a Windows program run through WSL's interop reads this shell's stdin)
    mapfile -t files < <(cd "$st" && find . -type f | sed 's|^\./||' | sort)
    for f in "${files[@]}"; do
        sum=$(sha256sum "$st/$f" | cut -c1-64)
        ! grep -qx "$sum $f" <<< "$have" || continue
        n=$((n + 1))
        if [ "$f" = ssx3_host.exe ]; then           # (about 7 MB gzipped)
            tar -C "$st" -czf "$st/x.tgz" ssx3_host.exe
            rcp "$(win "$st/x.tgz")" "$HOST:${HDIR//\\//}/ssx3_host.exe.tgz"
            rsh "cd /d $HDIR && tar -xzf ssx3_host.exe.tgz && del ssx3_host.exe.tgz" > /dev/null
        else
            rcp "$(win "$st/$f")" "$HOST:${HDIR//\\//}/$f"
        fi
        echo "there: sent $f"
    done
    rsh "if not exist $HDIR\\iso_path.txt if exist $RDIR\\iso_path.txt (copy /y $RDIR\\iso_path.txt $HDIR > nul)" \
        "else (echo $RISO> $HDIR\\iso_path.txt)" > /dev/null
    rm -rf -- "${st:?}"
    echo "there: $HDIR ($n sent; $(basename "$exe")): $(rsh "dir /b $HDIR" | tr '\n' ' ')"
    echo "there: the disc image: $(rsh "type $HDIR\\iso_path.txt")"
}

# summary DIR: the processes' closing lines, the session's events and the state hash comparisons
summary() {
    local d=$1 f
    for f in "$d"/*/*.start.txt; do cat "$f"; done
    for f in "$d"/*/*.log; do
        echo "== ${f#$d/}"
        grep -E '\[net\] (server at tick|client at tick|server: |client: |data hash)' "$f" | cut -c1-400 | head -40 ||
            true
        grep -E '\[race\]' "$f" | tail -2 | cut -c1-300 || true
        grep -oE '(secure|plain \(no key\)): .*$' "$f" | tail -1 | cut -c1-700 || true
        rate "$f"
    done
    for f in "$d"/*/*.watch.txt; do
        [ -f "$f" ] || continue
        awk -v n="${f#$d/}" '/connecting to/ { c = $1 } /token handshake is done/ { h = $1 } /accepted as/ { a = $1 }
            /refused|giving up/ { r = $1 } /first read/ && /connecting to/ { late = 1 }
            function ms(x) { return c != "" && x != "" ? sprintf("%.1f ms", x - c) : "-" }
            END { printf "== %s: from \"connecting to\": the handshake done %s, accepted %s, refused %s%s\n", n,
                  ms(h), ms(a), ms(r), late ? " (the watch began late: not timed)" : "" }' "$f"
    done
    local s=$d/*/server.hashes.txt
    for f in "$d"/*/user.hashes.txt "$d"/*/bot.hashes.txt; do
        [ -f "$f" ] || continue
        echo "== compare_runs --realtime --all ${f#$d/} vs the server"
        python3 "$FORK/tools/online/compare_runs.py" --realtime --all "$f" $s || true
    done
    echo "== compare_runs --realtime --all user vs bot"
    python3 "$FORK/tools/online/compare_runs.py" --realtime --all "$d"/*/user.hashes.txt "$d"/*/bot.hashes.txt || true
}

# rate LOG: the closing report's bytes sent, per second of the race (its last tick / 60; the connect and the load
# add a little): what the plain mode would send (the same messages) and the sealed bytes on the wire
rate() {
    local t b
    t=$(grep -oE '\[net\] (server|client) at tick [0-9]+' "$1" | tail -1 | grep -oE '[0-9]+$' || true)
    b=$(grep -oE 'bytes [0-9]+ plain, [0-9]+ on the wire' "$1" | tail -1 || true)
    [ -n "$t" ] && [ -n "$b" ] && [ "$t" -gt 0 ] || return 0
    echo "$b" | awk -v t="$t" '{ printf "sent per race second (%d ticks): %.0f B plain, %.0f B on the wire " \
                                         "(%+.1f%%)\n", t,
                                  $2 * 60 / t, $4 * 60 / t, ($2 > 0 ? ($4 / $2 - 1) * 100 : 0) }'
}

# fetch NAME DIR [THERE]: this PC's run folder and the second PC's (THERE=1) into DIR/here and DIR/there, with any
# crash's minidump and report (host/plat/wincrash.c: <exe>.crash-<date>-<time>.dmp / .txt, beside the exe); both
# folders removed
fetch() {
    local name=$1 d=$2 there=${3:-1}
    mv "$LDIR/runs/$name"/* "$d/here/" 2> /dev/null || true
    mv "$LDIR"/*.crash-* "$d/here/" 2> /dev/null || true       # a crash's minidump and report (beside the exe)
    rmdir "$LDIR/runs/$name/"* "$LDIR/runs/$name" 2> /dev/null || true
    [ "$there" = 1 ] || return 0
    rsh "cd /d $RDIR && (if exist *.crash-* move /y *.crash-* runs\\$name\\ > nul) &" \
        "cd runs && tar -czf $name.tgz $name" > /dev/null
    rcp "$HOST:${RDIR//\\//}/runs/$name.tgz" "$(win "$d")\\there.tgz"
    tar -C "$d/there" --strip-components=1 -xzf "$d/there.tgz" && rm -f "$d/there.tgz"
    rsh "cd /d $RDIR\\runs && del $name.tgz && rmdir /s /q $name" > /dev/null
}

# keys NAME ADDR [OTHER]: round N3A (docs/online/TOKENS.md): a fresh test key (test.key), a race id (race_id.txt)
# and the connect tokens user.token (slot 0) and bot.token (slot 1) for the server at ADDR (IP:PORT), made here by
# the exe's stand-ins for the backend in this PC's run folder %TEMP%\ssx3_xpc\runs\NAME. With OTHER (run --reject,
# round N3B) also two the server must refuse: stale.token (slot 0, expired 60 s ago) and other.token (slot 0, for the
# address OTHER: the other PC).
keys() {
    local ld="$LDIR/runs/$1" lw="$LWIN\\runs\\$1" addr=$2 r race=$(( (RANDOM << 15 | RANDOM) + 1 ))
    local tok="user:0:$addr:7200:1 bot:1:$addr:7200:2" n sl ip pt ex pl
    [ -z "${3:-}" ] || tok="$tok stale:0:$addr:-60:11 other:0:$3:7200:12"
    {
        # the helper runs read and could write settings / saves: the run folder's own, never the user's %APPDATA%
        printf '@echo off\nsetlocal\nset "SSX3_HIDDEN=1"\nset "SSX3_AUDIO=null"\nset "SSX3_SAVE_DIR=%s\\keys"\n' "$lw"
        printf 'set "SSX3_SETTINGS=%s\\keys\\settings.ini"\nset "SSX3_NET_GENKEY=%s\\test.key"\n' "$lw" "$lw"
        printf '"%s\\ssx3_host.exe" 2> "%s\\keys.log"\nset "SSX3_NET_GENKEY="\n' "$LWIN" "$lw"
        for r in $tok; do               # NAME:SLOT:SERVER:EXPIRE:PLAYER (SERVER is IP:PORT: fields 3 and 4)
            IFS=: read -r n sl ip pt ex pl <<< "$r"
            printf 'set "SSX3_NET_ISSUE=key=%s\\test.key,race=%d,server=%s:%s,slot=%d,player=%d,expire=%d,' \
                   "$lw" "$race" "$ip" "$pt" "$sl" "$pl" "$ex"
            printf 'out=%s\\%s.token"\n' "$lw" "$n"
            printf '"%s\\ssx3_host.exe" 2>> "%s\\keys.log"\n' "$LWIN" "$lw"
        done
    } | sed 's/$/\r/' > "$ld/keys.bat"
    mkdir -p "$ld/keys"
    printf '%d\r\n' "$race" > "$ld/race_id.txt"
    cmd.exe /d /c "$lw\\keys.bat" > /dev/null 2>&1 || true
    [ -f "$ld/test.key" ] && [ -f "$ld/bot.token" ] && { [ -z "${3:-}" ] || [ -f "$ld/other.token" ]; } ||
        { echo "no test key or token ($ld/keys.log: $(tr -d '\r' < "$ld/keys.log" | tail -1))" >&2; exit 1; }
}

# unkey NAME: the run's key and tokens deleted here and on the second PC (before its results are fetched; host's
# play.token too)
unkey() {
    rm -f "$LDIR/runs/$1/test.key" "$LDIR/runs/$1/"*.token "$LDIR/runs/$1/keys.bat"
    # one del per name: a del stops at a name whose folder is missing (host's runs\NAME there), so the play.token after
    # it stayed (round N3B)
    rsh "(del /q $RDIR\\play.token 2> nul) & (del /q $RDIR\\runs\\$1\\test.key 2> nul) &" \
        "(del /q $RDIR\\runs\\$1\\*.token 2> nul)" > /dev/null || true
}

# here_start ROLE ADDR PORT RUN SIM: one process on this PC (xpc_role.bat through WSL interop) in the background, its
# pid in hpid; cmd's own output in DIR/here/ROLE.cmd.txt. Once (round N1I2) a launch ended without a word: no cmd
# left, no start line, the server waiting for the slot. A launch that ends before the bat's start line is retried.
here_start() {
    local i n
    for n in 1 2; do
        cmd.exe /d /c "$LWIN\\xpc_role.bat" "$@" > "$d/here/$1.cmd.txt" 2>&1 & hpid=$!
        for i in $(seq 30); do
            [ ! -f "$LDIR/runs/$name/$1.start.txt" ] || return 0
            kill -0 "$hpid" 2> /dev/null || break
            sleep 1
        done
        ! kill -0 "$hpid" 2> /dev/null || return 0               # slow, but running
        [ ! -f "$LDIR/runs/$name/$1.start.txt" ] || return 0
        echo "$name: the $1 process here ended before it started:" \
             "$(tr -d '\r' < "$d/here/$1.cmd.txt" | head -c 200)" >&2
        mv "$d/here/$1.cmd.txt" "$d/here/$1.cmd$n.txt"
    done
}

# keycheck [NAME]: lists any key or token left in this PC's folder, the second PC's (and $XPC_OUT/NAME): none once a
# run or host has ended (round N3B)
keycheck() {
    local h t o=
    h=$(find "$LDIR" \( -name '*.key' -o -name '*.token' \) 2> /dev/null | sed "s|^$LDIR/||" | tr '\n' ' ' || true)
    t=$( (rsh "cd /d $RDIR && dir /s /b *.key *.token 2> nul" || true) | tr '\n' ' ')
    [ -z "${1:-}" ] || o=$(find "$OUT/$1" \( -name '*.key' -o -name '*.token' \) | tr '\n' ' ')
    echo "keys and tokens left: here ${h:-none}; there ${t:-none}${1:+; in the results ${o:-none}}"
}

# the run's keys and tokens are deleted on an interruption too
KEYRUN=
on_exit() {
    [ -z "$KEYRUN" ] || { echo "(ended early: the keys and tokens of $KEYRUN deleted)" >&2; unkey "$KEYRUN"; }
}
trap on_exit EXIT
trap 'exit 130' INT TERM

# watch_here ROLE / watch_there ROLE: logwatch.ps1 on ROLE's log (this PC's run folder / the second PC's) in the
# background, its pid added to wpids; started 2 s before the client, so its first "[net]" lines are timed
watch_here() {
    powershell.exe -NoProfile -ExecutionPolicy Bypass -File "$LWIN\\logwatch.ps1" -Log "$lrun\\$1.log" \
        -Out "$lrun\\$1.watch.txt" > /dev/null 2>&1 & wpids+=($!)
    sleep 2
}
watch_there() {
    rsh "powershell -NoProfile -ExecutionPolicy Bypass -File $RDIR\\logwatch.ps1 -Log $rrun\\$1.log -Out" \
        "$rrun\\$1.watch.txt" > /dev/null 2>&1 & wpids+=($!)
    sleep 2
}

run() {
    local name=$1; shift
    local where=there bind= sim=none cut=none port=27800 minutes=12 plain=0 reject=0
    while [ $# -gt 0 ]; do
        case "$1" in
            --plain) plain=1; shift;;
            --server) where=$2; shift 2;;
            --bind) bind=$2; shift 2;;
            --sim) sim=$2; shift 2;;
            --cut) cut=cut=3000,cutat=3000; shift;;
            --reject) reject=1; shift;;
            --port) port=$2; shift 2;;
            --minutes) minutes=$2; shift 2;;
            *) echo "run: unknown option $1" >&2; exit 1;;
        esac
    done
    [ $plain = 0 ] || [ $reject = 0 ] || { echo "run: --reject needs the secure mode" >&2; exit 1; }
    local enc_sim=${sim//=/#} enc_cut=${cut//=/#} hip tip sip fip
    enc_sim=${enc_sim//,/+}
    enc_cut=${enc_cut//,/+}
    hip=$(here_ip)
    tip=$(there_ip)
    local d=$OUT/$name lrun="$LWIN\\runs\\$name" rrun="$RDIR\\runs\\$name"
    [ ! -e "$d" ] || { echo "$d exists: another NAME, or move it away" >&2; exit 1; }
    mkdir -p "$d/here" "$d/there" "$LDIR/runs/$name"
    rsh "(if exist $rrun rmdir /s /q $rrun) & mkdir $rrun" > /dev/null   # (cmd: an if takes the rest of its line)
    local pids=() wpids=() rpids=() hpid f r
    [ "$where" = there ] && { sip=$tip; fip=$hip; } || { sip=$hip; fip=$tip; }
    if [ $plain = 0 ]; then
        KEYRUN=$name
        keys "$name" "$sip:$port" $([ $reject = 0 ] || echo "$fip:$port")
        rcp "$(win "$LDIR/runs/$name/bot.token")" "$HOST:${RDIR//\\//}/runs/$name/bot.token"
        if [ "$where" = there ]; then
            for f in test.key race_id.txt; do
                rcp "$(win "$LDIR/runs/$name/$f")" "$HOST:${RDIR//\\//}/runs/$name/$f"
                rm -f "$LDIR/runs/$name/$f"
            done
        elif [ $reject = 1 ]; then              # the refused clients run on the far PC: the second one
            for f in stale.token other.token; do
                rcp "$(win "$LDIR/runs/$name/$f")" "$HOST:${RDIR//\\//}/runs/$name/$f"
                rm -f "$LDIR/runs/$name/$f"
            done
        fi
    fi
    if [ "$where" = there ]; then
        rsh "$RDIR\\xpc_role.bat server ${bind:-$tip} $port $rrun $enc_sim" > /dev/null & pids+=($!)
        sleep 10
    else
        here_start server "${bind:-$hip}" "$port" "$lrun" "$enc_sim"; pids+=($hpid)
        sleep 10
    fi
    echo "$name: server on $where ($sip:$port, bind ${bind:-$sip}), sim $sim, the far client's fault $cut," \
         "$([ $plain = 1 ] && echo "plain (LAN mode)" || echo "secure (a fresh test key)"); started $(date +%T)"
    # the watchdog: past the limit every process is told to exit (its control file), then the results are fetched
    ( sleep $((minutes * 60))
      for r in server user bot stale other plain; do echo exit > "$LDIR/runs/$name/$r.ctl"; done
      rsh "for %r in (server bot stale other plain) do echo exit> $rrun\\%r.ctl" > /dev/null ) & local dog=$!
    if [ $reject = 1 ]; then
        # round N3B: three clients on the far PC the server must refuse, all at once; the riders join once they end
        for r in stale other plain; do
            if [ "$where" = there ]; then
                watch_here "$r"
                here_start "$r" "$tip" "$port" "$lrun" none; rpids+=($hpid)
            else
                watch_there "$r"
                rsh "$RDIR\\xpc_role.bat $r $hip $port $rrun none" > /dev/null & rpids+=($!)
            fi
        done
        wait "${rpids[@]}" || true
        echo "$name: the refused clients ended $(date +%T); the riders join"
    fi
    if [ "$where" = there ]; then
        watch_there bot
        rsh "$RDIR\\xpc_role.bat bot $tip $port $rrun none" > /dev/null & pids+=($!)
        watch_here user
        here_start user "$tip" "$port" "$lrun" "$enc_cut"; pids+=($hpid)
    else
        watch_here user
        here_start user "$hip" "$port" "$lrun" none; pids+=($hpid)
        watch_there bot
        rsh "$RDIR\\xpc_role.bat bot $hip $port $rrun $enc_cut" > /dev/null & pids+=($!)
    fi
    wait "${pids[@]}" || true
    kill "$dog" 2> /dev/null || true
    wait "${wpids[@]}" 2> /dev/null || true
    echo "$name: ended $(date +%T)"
    unkey "$name"
    KEYRUN=
    fetch "$name" "$d"
    summary "$d" | tee "$d/summary.txt"
    keycheck "$name" | tee -a "$d/summary.txt"
}

# host [--sim SIM] [--port N] [--minutes N] [--plain]: the server (on this PC's Tailscale IP) and the scripted rider
# (slot 1) here, hidden; slot 0 is the player's rendered game on the second PC (ssx3_xpc_play.bat, which joins with
# the play.token sent here, or with --plain against host --plain). Results: $XPC_OUT/host-*.
host() {
    local sim=none port=27800 minutes=20 hip name hpid plain=0
    while [ $# -gt 0 ]; do
        case "$1" in
            --plain) plain=1; shift;;
            --sim) sim=$2; shift 2;;
            --port) port=$2; shift 2;;
            --minutes) minutes=$2; shift 2;;
            *) echo "host: unknown option $1" >&2; exit 1;;
        esac
    done
    name=host-$(date +%Y%m%d-%H%M%S)
    local enc=${sim//=/#} d=$OUT/$name lrun="$LWIN\\runs\\$name"
    enc=${enc//,/+}
    hip=$(here_ip)
    mkdir -p "$d/here" "$LDIR/runs/$name"
    rsh "del /q $RDIR\\play.token 2> nul" > /dev/null || true
    if [ $plain = 0 ]; then                 # the player's token: slot 0's, beside ssx3_xpc_play.bat
        KEYRUN=$name
        keys "$name" "$hip:$port"
        rcp "$(win "$LDIR/runs/$name/user.token")" "$HOST:${RDIR//\\//}/play.token"
    fi
    here_start server "$hip" "$port" "$lrun" "$enc"; local srv=$hpid
    sleep 5
    here_start bot "$hip" "$port" "$lrun" none; local bot=$hpid
    echo "host: the server on $hip:$port (sim $sim, $([ $plain = 1 ] && echo "plain: run ssx3_xpc_play.bat --plain" ||
         echo "secure: play.token sent")) and the scripted rider (slot 1) run; start $RDIR\\ssx3_xpc_play.bat at the" \
         "second PC's desktop now (the watchdog ends them in $minutes minutes)"
    ( sleep $((minutes * 60)); for r in server bot; do echo exit > "$LDIR/runs/$name/$r.ctl"; done ) & local dog=$!
    wait "$srv" "$bot" || true
    kill "$dog" 2> /dev/null || true
    unkey "$name"
    KEYRUN=
    fetch "$name" "$d" 0
    summary "$d" | tee "$d/summary.txt"
    keycheck "$name" | tee -a "$d/summary.txt"
}

# clean [--keep-play]: what stage and run put on both PCs; --keep-play keeps the second PC's ssx3_host.exe, SDL3.dll,
# ssx3_xpc_play.bat, iso_path.txt, prompts\ and play\ (the player's saves and log): what the rendered game needs
clean() {
    local f keep=${1:-}
    for f in ssx3_host.exe SDL3.dll race.txt bot_ride.txt iso_path.txt xpc_role.bat logwatch.ps1; do
        rm -f "$LDIR/$f"
    done
    rmdir "$LDIR/runs" "$LDIR" 2> /dev/null || true
    if [ "$keep" = --keep-play ]; then
        rsh "cd /d $RDIR && del /q race.txt bot_ride.txt xpc_role.bat logwatch.ps1 play.token 2> nul &" \
            "if exist runs rmdir /s /q runs" > /dev/null || true
        echo "removed what stage put in $LWIN here; $RDIR on the second PC keeps: $(rsh "dir /b $RDIR" | tr '\n' ' ')"
        return 0
    fi
    rsh "cd /d $RDIR && del /q ssx3_host.exe SDL3.dll race.txt bot_ride.txt iso_path.txt xpc_role.bat logwatch.ps1 \
ssx3_xpc_play.bat play.token 2> nul & for %d in (runs prompts play) do if exist %d rmdir /s /q %d" > /dev/null || true
    echo "removed what stage put in $LWIN here and in $RDIR on the second PC"
}

case "${1:-}" in
    stage) stage;;
    run) shift; [ $# -ge 1 ] || { echo "run NAME [options]" >&2; exit 1; }; run "$@";;
    host) shift; host "$@";;
    summary) summary "$OUT/$2";;
    keys) keycheck;;
    clean) shift; clean "$@";;
    stage-hub) stage_hub;;
    *) sed -n '2,50p' "$SELF" | sed 's/^# \{0,1\}//'; exit 1;;
esac
