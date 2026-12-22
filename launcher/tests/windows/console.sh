#!/usr/bin/env bash
# Round L1f (notes/launcher/BUILD.md 5d): the game started by the launcher opens no console window, and still writes
# its log. ssx3.exe is a console program; a GUI parent's console child gets a console of its own (a window, or a
# Windows Terminal tab) unless started with CREATE_NO_WINDOW, and host/plat/logfile.c writes its log file only when
# its standard error is a console. The launcher is started as Explorer starts it (Start-Process: no standard handles
# to inherit; from WSL they would be pipes), hidden, with APPDATA and LOCALAPPDATA in a scratch folder of %TEMP%.
#
#   tests/windows/console.sh PUBLISH STANDIN_CONSOLE [GAME_DIR GAME_ISO]
#
# 1. The console stand-in (launcher/build.sh standin: out/standin_console/ssx3.exe, i686, a console program) reports
#    its console window (GetConsoleWindow), whether it is visible, and its standard error's type (2: a console).
#    Meanwhile the visible top-level console windows (ConsoleWindowClass, Windows Terminal's) are listed.
# 2. With GAME_DIR (a release's game folder) and GAME_ISO (a Windows path to the user's disc image, written into the
#    scratch disc.ini): the real game, hidden (SSX3_HIDDEN) and stopped through SSX3_CTL, no SSX3_LOG_FILE: no
#    visible console window while it runs, and its log in the scratch LOCALAPPDATA\SSX3\logs. Round AV2: a release's
#    ssx3.exe is a GUI program (no console, no standard handles from the launcher); it logs all the same.
# Never while a game of the user's runs (an ssx3.exe or ssx3_host-*.exe from outside %TEMP%, by its path).
set -uo pipefail
HERE=$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)
PUBLISH=$(realpath "$1"); STANDIN=$(realpath "$2"); GAME_DIR=${3:-}; GAME_ISO=${4:-}
ID=0.8.0-alpha+3f2a91c0
CONV=4e6e217ebe42cc1f0c879ff0b97fdb077fbf51cd1d77a8c6536b88905d056b9b   # 0.7.3's converter (64 hex digits, L1c1)
fails=0
ok() { echo "PASS $*"; }
bad() { echo "FAIL $*"; fails=$((fails + 1)); }
[ -e /proc/sys/fs/binfmt_misc/WSLInterop ] || { echo "console: no WSL interop" >&2; exit 2; }
cd /tmp
WTEMP=$(cmd.exe /c echo %TEMP% 2>/dev/null | tr -d '\r')
games() {
    powershell.exe -NoProfile -Command "Get-CimInstance Win32_Process | Where-Object { (\$_.Name -like 'ssx3.exe' \
        -or \$_.Name -like 'ssx3_host*.exe') -and -not (\"\$(\$_.ExecutablePath)\").StartsWith('$WTEMP\\', \
        [StringComparison]::OrdinalIgnoreCase) } | ForEach-Object { \$_.ProcessId }" 2>/dev/null | tr -d '\r'
}
[ -z "$(games)" ] || { echo "console: a game of the user's is running: not now" >&2; exit 3; }
W=$(wslpath "$WTEMP")/ssx3plus-l1f-console-$$
win() { wslpath -w "$1"; }
mkdir -p "$W/i/launcher" "$W/i/game/$ID" "$W/appdata" "$W/local"
cp -r "$PUBLISH"/. "$W/i/"        # round LT: SSX3Plus.exe and launcher\bin\
cp "$STANDIN" "$W/i/game/$ID/ssx3.exe"
printf '# the tests fixture\nchannel=alpha\nseq=12\ngame=%s\nlauncher=1.0.0\n' "$ID" > "$W/i/launcher/state.txt"
printf 'id=%s\nlabel=ALPHA 0.8.0 (3f2a91c0)\nconverter=%s\n' "$ID" "$CONV" > "$W/i/game/$ID/release.txt"
export APPDATA=$(win "$W/appdata") LOCALAPPDATA=$(win "$W/local") SSX3PLUS_TEST=1
export SSX3_STANDIN_MS=${SSX3_STANDIN_MS:-4000} SSX3_STANDIN_OUT=$(win "$W/standin.txt")
export WSLENV=APPDATA/w:LOCALAPPDATA/w:SSX3PLUS_TEST/w:SSX3_STANDIN_MS/w:SSX3_STANDIN_OUT/w
. "$HERE/nopads.sh"      # no controller of this PC is opened
LOGS=$W/local/SSX3/logs

# The visible top-level console windows: classic (ConsoleWindowClass) and Windows Terminal's, as "class|title"
CONSOLES='Add-Type -TypeDefinition "using System;using System.Text;using System.Runtime.InteropServices;
public static class Wins{public delegate bool P(IntPtr h,IntPtr l);
[DllImport(\"user32.dll\")]public static extern bool EnumWindows(P p,IntPtr l);
[DllImport(\"user32.dll\")]public static extern bool IsWindowVisible(IntPtr h);
[DllImport(\"user32.dll\",CharSet=CharSet.Unicode)]
public static extern int GetClassName(IntPtr h,StringBuilder s,int n);
[DllImport(\"user32.dll\",CharSet=CharSet.Unicode)]
public static extern int GetWindowText(IntPtr h,StringBuilder s,int n);
public static string List(){var o=new StringBuilder();EnumWindows((h,l)=>{if(!IsWindowVisible(h))return true;
var c=new StringBuilder(256);GetClassName(h,c,256);var k=c.ToString();
if(k==\"ConsoleWindowClass\"||k==\"CASCADIA_HOSTING_WINDOW_CLASS\"){var t=new StringBuilder(512);
GetWindowText(h,t,512);o.Append(k+\"|\"+t+\"\n\");}return true;},IntPtr.Zero);return o.ToString();}}";'
# explorer_start ARGS...: the launcher as Explorer starts it; while it runs, the console windows listed each 250 ms
# into $W/consoles.txt (those whose title names ssx3.exe count: the game's)
explorer_start() {
    local args; args=$(printf "'%s'," "$@"); args=${args%,}
    before=$(ls "$LOGS" 2>/dev/null)
    powershell.exe -NoProfile -Command "$CONSOLES \$p = Start-Process -PassThru -FilePath '$(win "$W/i/SSX3Plus.exe")' \
        -WorkingDirectory '$(win "$W")' -ArgumentList $args; \$seen = @{}; \$t0 = Get-Date; \
        while (-not \$p.HasExited) { if (((Get-Date) - \$t0).TotalSeconds -gt 120) { \
        Stop-Process -Id \$p.Id -Force; 'TIMEOUT|the launcher stopped after 120 s' }; \
        foreach (\$l in [Wins]::List().Split([char]10)) { if (\$l) { \$seen[\$l] = 1 } }; \
        Start-Sleep -Milliseconds 250 }; \$seen.Keys" > "$W/consoles.txt" 2>&1
    LAST=$LOGS/$(comm -13 <(echo "$before" | sort) <(ls "$LOGS" | sort) | grep '^launcher-' | head -1)
}
game_consoles() { tr -d '\r' < "$W/consoles.txt" | grep -i 'ssx3\.exe' || true; }

# 1. The console stand-in
explorer_start --background --auto-play --exit-after-game
R=$(tr -d '\r' < "$W/standin.txt" 2>/dev/null)
cw=$(sed -n 's/^console_window=//p' <<< "$R"); vis=$(sed -n 's/^console_visible=//p' <<< "$R")
et=$(sed -n 's/^stderr_type=//p' <<< "$R")
echo "INFO the stand-in: console_window=$cw console_visible=$vis stderr_type=$et; console windows naming ssx3.exe:" \
     "$(game_consoles | wc -l)"
game_consoles | sed 's/^/INFO   /'
if grep -q "play: the game ended: Normal, code 0" "$LAST" && [ "$cw" = none ] && [ -z "$(game_consoles)" ]; then
    ok "1a: the launcher started the console program with no console window (GetConsoleWindow none; none listed)"
else bad "1a: console_window=$cw visible=$vis; $(game_consoles | tr '\n' ' '); $(grep 'play:' "$LAST" | tail -1)"; fi
[ "$et" = 2 ] && ok "1b: its standard error is a console (FILE_TYPE_CHAR): logfile.c's Due() holds" \
    || bad "1b: stderr_type=$et (2 a console, 3 a pipe, 0 none): the game would write no log file"

# 2. The real game
if [ -n "$GAME_DIR" ]; then
    rm -rf "$W/i/game/$ID"; mkdir -p "$W/i/game/$ID"; cp -r "$GAME_DIR"/. "$W/i/game/$ID/"
    printf 'id=%s\nlabel=ALPHA 0.8.0 (3f2a91c0)\nconverter=%s\n' "$ID" "$CONV" > "$W/i/game/$ID/release.txt"
    mkdir -p "$W/appdata/SSX3"
    printf 'iso_path = %s\r\n' "$GAME_ISO" > "$W/appdata/SSX3/disc.ini"
    CTL=$W/game.ctl
    export SSX3_HIDDEN=1 SSX3_CTL=$(win "$CTL") WSLENV=$WSLENV:SSX3_HIDDEN/w:SSX3_CTL/w
    ( sleep "${GAME_SECONDS:-30}"; echo exit > "$CTL" ) & PC=$!
    explorer_start --background --auto-play --exit-after-game
    wait $PC
    G=$(ls -t "$LOGS"/ssx3-*.log 2>/dev/null | head -1)
    if grep -q "play: the game ended: Normal, code 0" "$LAST" && [ -z "$(game_consoles)" ] && [ -n "$G" ]; then
        ok "2: the real game ran with no console window and exited 0; its log $(basename "$G") ($(wc -l < "$G")" \
           "lines) without SSX3_LOG_FILE"
        grep -i -m3 -E "title|intro|disc ok|SSX3_CTL" "$G" | sed 's/^/INFO game: /'
    else bad "2: $(grep 'play:' "$LAST" | tail -1); consoles: $(game_consoles | tr '\n' ' '); log: ${G:-none}"; fi
fi
[ -n "${KEEP:-}" ] && echo "INFO kept $W" || rm -rf -- "${W:?}"
echo "console tests: $fails failed"
[ $fails -eq 0 ]
