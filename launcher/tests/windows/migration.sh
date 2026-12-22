#!/usr/bin/env bash
# Round L1f (notes/launcher/DESIGN.md 3.2): a 0.7.x tester's move to the launcher, on Windows, driven from WSL, with
# a release's first-install zip (release.sh --finish's ssx3-<id>.zip) and the 0.7.3 release zip (our build, no disc
# data). Everything in a scratch folder of %TEMP%: APPDATA and LOCALAPPDATA point at scratch folders holding a made-up
# 0.7.x tester's data (settings.ini, disc.ini, a memory card file, a Track Pack's file, a log); every launcher hidden.
#
#   launcher/tests/windows/migration.sh FIRST_ZIP ZIP073 [SHOTS]
#
# A. The first-install zip in a new folder, the 0.7.3 folder elsewhere: the first start seeds state.txt, checks every
#    file and shows the welcome notice (the earlier data kept, the old folder can go); the next start shows nothing;
#    the 0.7.3 folder is left as it was.
# B. The first-install zip unzipped over the 0.7.3 folder (0.7.x's README said to unzip each new zip over the old
#    folder): the launcher offers to delete ssx3.exe, prompts, converter, licenses and SOURCE_OFFER.txt;
#    --notice-first presses "Delete old files"; they are gone, the launcher's files and the game are whole (Verify
#    files), the old crash report is kept, and the next start offers nothing.
# C. The tester's data is byte for byte what it was (the launcher only adds its own launcher\ and logs).
# Never while a game of the user's runs (an ssx3.exe or ssx3_host-*.exe from outside %TEMP%, by its path).
set -uo pipefail
HERE=$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)
FIRST=$(realpath "$1"); OLD=$(realpath "$2"); SHOTS=${3:-}
fails=0
ok() { echo "PASS $*"; }
bad() { echo "FAIL $*"; fails=$((fails + 1)); }
[ -e /proc/sys/fs/binfmt_misc/WSLInterop ] || { echo "migration: no WSL interop" >&2; exit 2; }
cd /tmp
WTEMP=$(cmd.exe /c echo %TEMP% 2>/dev/null | tr -d '\r')
games() {
    powershell.exe -NoProfile -Command "Get-CimInstance Win32_Process | Where-Object { (\$_.Name -like 'ssx3*.exe') \
        -and -not (\"\$(\$_.ExecutablePath)\").StartsWith('$WTEMP\\', [StringComparison]::OrdinalIgnoreCase) } | \
        ForEach-Object { \$_.ProcessId }" 2>/dev/null | tr -d '\r'
}
guard() { if [ -n "$(games)" ]; then echo "migration: the user's game is running: stopping here" >&2; exit 3; fi; }
guard
W=$(wslpath "$WTEMP")/ssx3plus-l1f-mig-$$
win() { wslpath -w "$1"; }
[ -n "$SHOTS" ] || SHOTS=$W/shots
mkdir -p "$SHOTS" "$W/runs" "$W/appdata/SSX3/mc0" "$W/local/SSX3/TrackPacks/TRICKY" "$W/local/SSX3/logs"
printf '[graphics]\r\nvsync = 1\r\n' > "$W/appdata/SSX3/settings.ini"
printf 'iso_path = C:\\Games\\SSX3.iso\r\n' > "$W/appdata/SSX3/disc.ini"
printf 'a memory card' > "$W/appdata/SSX3/mc0/card.bin"
printf 'a pack' > "$W/local/SSX3/TrackPacks/TRICKY/pack.txt"
printf 'a 0.7.3 log\r\n' > "$W/local/SSX3/logs/ssx3-20261213-200000.log"
data() { (cd "$W" && find appdata/SSX3 local/SSX3 -type f ! -path '*/launcher/*' ! -name 'launcher-*.log' -print0 \
          | sort -z | xargs -0 sha256sum); }
D0=$(data)
unzip_to() {    # unzip_to ZIP DIR: the zip's one top folder becomes DIR
    rm -rf -- "${W:?}/u"; python3 -I -m zipfile -e "$1" "$W/u" && mv "$W/u"/* "$2" && rmdir "$W/u"
}
tree() { (cd "$1" && find . -type f -print0 | sort -z | xargs -0 sha256sum); }
unzip_to "$OLD" "$W/old"
printf 'a crash report' > "$W/old/ssx3.crash-20261213-101500.txt"
O0=$(tree "$W/old")
export APPDATA=$(win "$W/appdata") LOCALAPPDATA=$(win "$W/local") SSX3PLUS_TEST=1
export WSLENV=APPDATA/w:LOCALAPPDATA/w:SSX3PLUS_TEST/w
. "$HERE/nopads.sh"      # no controller of this PC is opened
LOGS=$W/local/SSX3/logs
n=0
launch() {      # launch DIR NAME ARGS...: DIR's SSX3Plus.exe, hidden, until it ends (120 s at most); its log in $RUN
    guard
    local d=$1 before; before=$(ls "$LOGS")
    n=$((n + 1)); RUN=$W/runs/$(printf %02d $n)-$2.log; shift 2
    (cd "$W" && timeout 120 "$d/SSX3Plus.exe" --background "$@" >/dev/null 2>&1); RC=$?
    : > "$RUN"
    for f in $(comm -13 <(echo "$before" | sort) <(ls "$LOGS" | sort) | grep '^launcher-'); do
        cat "$LOGS/$f" >> "$RUN"
    done
}
has() { grep -q -- "$1" "$RUN"; }
line() { grep -m1 -- "$1" "$RUN" | cut -c14- | cut -c1-150; }

# A. A new folder
unzip_to "$FIRST" "$W/a"
ID=$(sed -n 's/^game=//p' <(python3 -I -c 'import base64, json, sys
lines = open(sys.argv[1], "rb").read().decode().splitlines()
m = json.loads(base64.b64decode(lines[2].split()[1]))
print("game=" + m["game"]["id"])' "$W/a/launcher/manifest.txt"))
launch "$W/a" first --no-auto --shot "$(win "$SHOTS/mig_a_welcome.png")" --exit
if has "state.txt seeded" && has "full check: every file matches" && has "the welcome notice" \
   && ! has "offered for deletion"; then
    ok "A1: a new folder's first start: $(line 'state.txt seeded'); $(line 'full check:'); the welcome notice"
else bad "A1: $(grep -E 'start:|old game' "$RUN" | cut -c14- | tr '\n' ' ')"; fi
launch "$W/a" second --no-auto --hold 1500
has "first frame" && ! has "old game:" && ok "A2: the next start shows no notice" || bad "A2: $(line 'old game')"
[ "$(tree "$W/old")" = "$O0" ] && ok "A3: the 0.7.3 folder elsewhere is as it was ($(echo "$O0" | wc -l) files)" \
    || bad "A3: the 0.7.3 folder changed"

# B. Over the old folder
cp -r "$W/old" "$W/b"
rm -rf -- "${W:?}/u"; python3 -I -m zipfile -e "$FIRST" "$W/u" && cp -r "$W/u"/*/. "$W/b/" && rm -rf -- "${W:?}/u"
[ -f "$W/b/ssx3.exe" ] && [ -d "$W/b/prompts" ] && [ -f "$W/b/SSX3Plus.exe" ] || bad "B0: the merge"
launch "$W/b" over --no-auto --shot "$(win "$SHOTS/mig_b_old_files.png")" --notice-first --hold 3000
if has "offered for deletion" && has "notice-first: \"The old version's files can go\": Delete old files" \
   && has "old game: its files are deleted"; then
    ok "B1: $(line 'offered for deletion'); \"Delete old files\" pressed: $(grep -c 'old game: deleted' "$RUN") deleted"
else bad "B1: $(grep 'old game' "$RUN" | cut -c14- | tr '\n' ' ')"; fi
left=""; for x in ssx3.exe SOURCE_OFFER.txt prompts converter licenses; do [ -e "$W/b/$x" ] && left="$left $x"; done
kept=""; for x in SSX3Plus.exe SDL3.dll README.txt launcher/manifest.txt "game/$ID/ssx3.exe" \
                  ssx3.crash-20261213-101500.txt; do [ -f "$W/b/$x" ] || kept="$kept $x"; done
[ -z "$left$kept" ] && ok "B2: the old files gone; the launcher's, the game's and the old crash report kept" \
    || bad "B2: left:$left; missing:$kept"
launch "$W/b" verify --no-auto --verify --exit-when-idle
has "verify: every file matches" && ! has "old game:" \
    && ok "B3: Verify files: $(line 'verify:'); the next start offers nothing" || bad "B3: $(line 'verify:')"

# C. The data
[ "$(data)" = "$D0" ] && ok "C: the tester's settings.ini, disc.ini, memory card, pack and log are unchanged" \
    || bad "C: the data changed: $(diff <(echo "$D0") <(data) | tr '\n' ' ')"
cp "$W"/runs/*.log "$SHOTS/" 2>/dev/null
[ -n "${KEEP:-}" ] && echo "INFO kept $W" || rm -rf -- "${W:?}"
echo "migration tests: $fails failed"
[ $fails -eq 0 ]
