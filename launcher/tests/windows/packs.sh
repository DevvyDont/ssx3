#!/usr/bin/env bash
# Round L1B (notes/launcher/DESIGN.md 1.2, 1.3): the launcher's Track Packs on Windows, driven from WSL, with a real
# game build and the player's own discs, read in place (never copied). Everything runs in a scratch install of %TEMP%
# with APPDATA and LOCALAPPDATA pointed at scratch folders, the launcher hidden (off screen, never activated).
#
#   launcher/tests/windows/packs.sh PUBLISH GAME DISCS [SHOTS]
#     PUBLISH  launcher/build.sh publish's folder;  GAME  a win32 host build's folder (tools/pc/host_build.py --target
#              win32: ssx3_host.exe, SDL3.dll, prompts/);  DISCS  the folder of the player's SSX 3 (USA).iso, which
#              holds the SSX Tricky and SSX (2000) images too (the launcher's search looks there)
#     SHOTS    where the screenshots and logs go (default: the scratch folder, deleted at the end)
#
#   1. The first start: the offer (the discs found beside SSX 3's by their serials), Convert now: both packs
#      converted in place under their writer locks, then the thumbnails' run; disc.ini remembers the discs.
#   2. The locks on Windows: a writer (FileShare.None, as the launcher's) keeps the game from mounting that pack; the
#      game's reader locks keep a writer out while it runs; the game's mutex Local\SSX3.Game while it runs.
#   3. A new converter (faked: the manifests name another one): the launcher updates the packs before Play; Play now
#      at the third course cancels (the converter exits 3), the game starts, then ends.
#   4. The next start resumes: only the courses not yet converted by this converter; both packs ready.
#   5. Round AV2 (the game no longer starts the thumbnails' run): a start with nothing to convert and a picture missing
#      runs the thumbnails' run (the picture made again); the next start, nothing changed, runs none.
#
# Never while a game or launcher of the player's runs (checked first: an ssx3.exe, ssx3_host*.exe or SSX3Plus.exe
# from outside %TEMP%, by its path). Prints PASS / FAIL per test; exit 1 when any failed.
set -uo pipefail
PUBLISH=$(realpath "$1"); GAME=$(realpath "$2"); DISCS=$(realpath "$3"); SHOTS=${4:-}
FORK=$(realpath "$(dirname "$0")/../../..")
ID=0.8.1-alpha+00000000
fails=0
ok() { echo "PASS $*"; }
bad() { echo "FAIL $*"; fails=$((fails + 1)); }

if [ ! -e /proc/sys/fs/binfmt_misc/WSLInterop ]; then echo "packs: no WSL interop" >&2; exit 2; fi
[ -f "$DISCS/SSX 3 (USA).iso" ] || { echo "packs: no SSX 3 (USA).iso in $DISCS" >&2; exit 2; }
cd /tmp
WTEMP=$(cmd.exe /c echo %TEMP% 2>/dev/null | tr -d '\r')
[ -n "$WTEMP" ] || { echo "packs: no %TEMP%" >&2; exit 2; }
theirs() {     # the player's game or launcher: by ExecutablePath, outside %TEMP%
    powershell.exe -NoProfile -Command "Get-CimInstance Win32_Process | Where-Object { (\$_.Name -like 'ssx3.exe' \
        -or \$_.Name -like 'ssx3_host*.exe' -or \$_.Name -like 'SSX3Plus.exe') -and -not \
        (\"\$(\$_.ExecutablePath)\").StartsWith('$WTEMP\\', [StringComparison]::OrdinalIgnoreCase) } | \
        ForEach-Object { \$_.ProcessId }" 2>/dev/null | tr -d '\r'
}
if [ -n "$(theirs)" ]; then echo "packs: the player's game or launcher is running: not now" >&2; exit 3; fi
W=$(wslpath "${TEST_ROOT:-$WTEMP}")/ssx3plus-l1b-$$      # (TEST_ROOT: a folder of %TEMP%\\ssx3*)
mkdir -p "$W"
[ -n "$SHOTS" ] || SHOTS=$W/shots
mkdir -p "$SHOTS"
win() { wslpath -w "$1"; }
python3 -I "$FORK/tools/tracks/convert_pack.py" --version > "$W/conv" || exit 2
CONV=$(cat "$W/conv")
. "$FORK/tools/pc/env.sh"

# The install: the launcher, launcher\state.txt, game\<id>\ (the build, release.txt, converter\ as a release has it)
I=$W/i G=$I/game/$ID
mkdir -p "$I/launcher" "$G/prompts" "$G/converter/python"
cp -r "$PUBLISH"/. "$I/"           # round LT: SSX3Plus.exe and launcher\bin\
cp "$GAME/ssx3_host.exe" "$G/ssx3.exe"; cp "$GAME/SDL3.dll" "$G/"; cp "$GAME/prompts/"* "$G/prompts/"
printf '# the tests fixture\nchannel=alpha\nseq=2\ngame=%s\nlauncher=%s\n' "$ID" "$(cat "$FORK/launcher/VERSION")" \
    > "$I/launcher/state.txt"
printf 'id=%s\nlabel=ALPHA 0.8.1 (test)\nconverter=%s\n' "$ID" "$CONV" > "$G/release.txt"
(cd "$DEPS/python-embed" && find . -type f ! -name .unpacked -print0 | xargs -0 cp --parents -t "$G/converter/python")
python3 -I "$FORK/tools/tracks/convert_pack.py" --sources | while IFS= read -r rel; do
    mkdir -p "$G/converter/tools/$(dirname "$rel")"; cp "$FORK/tools/$rel" "$G/converter/tools/$rel"
done
mkdir -p "$W/appdata/SSX3" "$W/local"
printf 'iso_path = %s\r\n' "$(win "$DISCS/SSX 3 (USA).iso")" > "$W/appdata/SSX3/disc.ini"
export APPDATA=$(win "$W/appdata") LOCALAPPDATA=$(win "$W/local") SSX3PLUS_TEST=1 SSX3_LOG_FILE=1
export WSLENV=APPDATA/w:LOCALAPPDATA/w:SSX3PLUS_TEST/w:SSX3_LOG_FILE/w
. "$FORK/launcher/tests/windows/nopads.sh"      # no controller of this PC is opened
LOGS=$W/local/SSX3/logs P=$W/local/SSX3/TrackPacks L=$I/SSX3Plus.exe
run() {        # run TIMEOUT ARGS...: the launcher in the foreground; its log is $LAST
    # GUARD=SCRIPT: run before every start; not exit 0 (the player's game or launcher runs): stop here (round LC1)
    [ -z "${GUARD:-}" ] || "$GUARD" >/dev/null 2>&1 || { echo "packs: GUARD says stop" >&2; exit 3; }
    local t=$1 before; shift; before=$(ls "$LOGS" 2>/dev/null)
    (cd "$W" && timeout "$t" "$L" --background "$@" >/dev/null 2>&1); RC=$?
    LAST=$LOGS/$(comm -13 <(echo "$before" | sort) <(ls "$LOGS" | sort) | grep '^launcher-' | head -1)
    cp "$LAST" "$SHOTS/" 2>/dev/null
}
manifest() {   # manifest PACK FIELD: the pack's manifest's converter / tracks / missing / per-track converters
    python3 -I - "$P/$1/manifest.json" "$2" <<'PY'
import json, sys
m = json.load(open(sys.argv[1]))
f = sys.argv[2]
print({"converter": lambda: m["converter"], "tracks": lambda: len(m["tracks"]), "missing": lambda: len(m["missing"]),
       "convs": lambda: " ".join(sorted({t.get("converter", "") for t in m["tracks"].values()}))}[f]())
PY
}

# 1. The first start: the offer, Convert now, both packs, the thumbnails
t0=$(date +%s)
run 3600 --first-start --convert-now --exit-when-idle --no-auto --shots "$(win "$SHOTS/first")"
echo "INFO 1: the first start took $(( $(date +%s) - t0 )) s (exit $RC)"
if grep -q "packs: the first start's offer" "$LAST" \
   && grep -q "the offer's answer: convert now (2 discs found)" "$LAST" \
   && [ "$(manifest tricky tracks)" = 11 ] && [ "$(manifest ssx tracks)" = 9 ] \
   && [ "$(manifest tricky converter)" = "$CONV" ] && [ "$(manifest ssx converter)" = "$CONV" ]; then
    ok "1a: the offer found both discs by their serials; Convert now made SSX Tricky (11) and SSX (2000) (9)"
else bad "1a: $(grep 'packs:\|discs:' "$LAST" | tail -4 | tr '\n' ' ')"; fi
nt=$(ls "$P"/tricky/THUMBS/*.PNG "$P"/ssx/THUMBS/*.PNG 2>/dev/null | wc -l)
if grep -q "the thumbnails' run ended: exit 0" "$LAST" && [ "$nt" -eq 20 ]; then
    ok "1b: the thumbnails' run (ssx3.exe --thumbs-run, hidden) made $nt pictures in the packs"
else bad "1b: $nt pictures; $(grep "thumbnails' run" "$LAST" | tail -2 | tr '\n' ' ')"; fi
ini=$(cat "$W/appdata/SSX3/disc.ini")
if grep -q '^tricky_path = .*SSX Tricky (USA).iso' <<<"$ini" && grep -q '^ssx_path = .*SSX (USA)' <<<"$ini" \
   && grep -q '^iso_path = ' <<<"$ini" && [ ! -e "$W/appdata/SSX3/thumbrun" ]; then
    ok "1c: disc.ini remembers both discs (iso_path kept); the run's own save folder is beside the packs"
else bad "1c: disc.ini: $(tr '\r\n' '  ' <<<"$ini")"; fi
grep -q '^packs_offered=1' "$W/appdata/SSX3/launcher/launcher.ini" && ok "1d: launcher.ini: the offer is made" \
    || bad "1d: launcher.ini: $(cat "$W/appdata/SSX3/launcher/launcher.ini" | tr '\n' ' ')"

# 2. The locks: a writer (FileShare.None) keeps the game from mounting tricky; the game's readers keep a writer out
CTL=$W/game.ctl
game() {       # game SECONDS: the installed game, hidden, stopped through its control file; its stderr in $W/game.txt
    local stopper
    rm -f "$CTL"
    ( sleep "$1"; echo exit > "$CTL" ) & stopper=$!
    (cd "$G" && SSX3_HIDDEN=1 SSX3_CTL=$(win "$CTL") WSLENV=$WSLENV:SSX3_HIDDEN/w:SSX3_CTL/w \
        timeout 120 ./ssx3.exe > "$W/game.txt" 2>&1)
    wait "$stopper"
}
holder=$(win "$P/tricky.lock")
powershell.exe -NoProfile -Command "\$f = [IO.File]::Open('$holder', 'OpenOrCreate', 'ReadWrite', 'None'); \
    Start-Sleep -Seconds 25; \$f.Close()" & HP=$!
sleep 3
game 12
wait $HP
if grep -q "tricky: the SSX3+ launcher is converting it" "$W/game.txt" \
   && ! grep -q "ssx: the SSX3+ launcher is converting it" "$W/game.txt"; then
    ok "2a: with SSX Tricky's lock held by a writer, the game mounted SSX (2000) only"
else bad "2a: $(grep -i 'packs\]' "$W/game.txt" | head -3 | tr '\n' ' ')"; fi
cp "$W/game.txt" "$SHOTS/game_lock.txt"
( game 25 ) & GP=$!
sleep 15
probe=$(powershell.exe -NoProfile -Command "try { \$f = [IO.File]::Open('$holder', 'OpenOrCreate', 'ReadWrite', \
    'None'); \$f.Close(); 'opened' } catch { 'refused' }; \$m = \$null; \
    if ([Threading.Mutex]::TryOpenExisting('Local\SSX3.Game', [ref]\$m)) { 'mutex' } else { 'no-mutex' }" \
    2>/dev/null | tr -d '\r' | tr '\n' ' ')
wait $GP
if [ "$probe" = "refused mutex " ]; then
    ok "2b: while the game runs, a writer can't take SSX Tricky's lock and Local\\SSX3.Game exists"
else bad "2b: $probe"; fi

# 3. A new converter (faked): the update before Play, Play now at the third course, the game, its end
for p in tricky ssx; do
    python3 -I - "$P/$p/manifest.json" <<'PY'
import json, sys
m = json.load(open(sys.argv[1]))
m["converter"] = "0" * 64
for t in m["tracks"].values():
    t["converter"] = "0" * 64
open(sys.argv[1], "w").write(json.dumps(m, indent=1, sort_keys=True) + "\n")
PY
done
rm -f "$CTL"
(   # the game ends 30 s after the launcher starts it
    for _ in $(seq 1 1200); do grep -qs "play: started" "$LOGS"/launcher-*.log && break; sleep 1; done
    sleep 30; echo exit > "$CTL"
) & PC=$!
export SSX3_HIDDEN=1 SSX3_CTL=$(win "$CTL")
WSLENV=$WSLENV:SSX3_HIDDEN/w:SSX3_CTL/w run 1800 --play-now-at 3 --exit-after-game --no-auto \
    --shots "$(win "$SHOTS/update")"
kill $PC 2>/dev/null; wait $PC 2>/dev/null
unset SSX3_HIDDEN SSX3_CTL
if grep -q "packs: converting before Play: SSX Tricky, SSX (2000)" "$LAST" \
   && grep -q "packs: SSX Tricky: converter exit 3" "$LAST" && grep -q "play: started" "$LAST" \
   && grep -q "play: the game ended: Normal, code 0" "$LAST" \
   && grep -q '^packs_next=tricky ssx' "$W/appdata/SSX3/launcher/launcher.ini"; then
    ok "3: the outdated packs updated before Play; Play now cancelled (exit 3), the game ran and ended; both put off"
else bad "3: $(grep 'packs:\|play:' "$LAST" | tail -6 | tr '\n' ' ')"; fi
if [ "$(manifest tricky converter)" = "$(printf '0%.0s' $(seq 64))" ]; then
    ok "3b: SSX Tricky, half updated, still names the old converter (its courses name" \
       "$(manifest tricky convs | wc -w) converters)"
else bad "3b: $(manifest tricky converter)"; fi

# 4. The next start resumes: only the courses left
run 3600 --exit-when-idle --no-auto --no-pictures
kept=$(grep -o "SSX Tricky: converter exit 0 in [0-9]* s ([0-9]* converted, [0-9]* kept" "$LAST")
if [ "$(manifest tricky converter)" = "$CONV" ] && [ "$(manifest ssx converter)" = "$CONV" ] \
   && [ "$(manifest tricky convs)" = "$CONV" ] && grep -q "kept" <<<"$kept" && ! grep -q " 0 kept" <<<"$kept"; then
    ok "4: the next start resumed: $kept; both packs current"
else bad "4: $(grep 'packs:' "$LAST" | tail -4 | tr '\n' ' ')"; fi

# 5. Round AV2: the launcher's start runs the thumbnails' run when a picture is missing, and only then
gone=$(ls "$P"/tricky/THUMBS/*.PNG | head -1)
rm -f -- "$gone"
run 900 --exit-when-idle --no-auto
nt=$(ls "$P"/tricky/THUMBS/*.PNG "$P"/ssx/THUMBS/*.PNG 2>/dev/null | wc -l)
if grep -q "packs: some course pictures may be stale or missing: the thumbnails' run" "$LAST" \
   && grep -q "the thumbnails' run ended: exit 0" "$LAST" && [ "$nt" -eq 20 ] && [ -f "$gone" ] \
   && grep -q '^pictures_for=[0-9a-f]\{16\}$' "$W/appdata/SSX3/launcher/launcher.ini"; then
    ok "5a: a start with $(basename "$gone") missing ran the thumbnails' run: $(grep -o "exit 0, [0-9]* made" "$LAST")"
else bad "5a: $nt pictures; $(grep "packs:" "$LAST" | tail -3 | tr '\n' ' ')"; fi
run 300 --exit-when-idle --no-auto
if ! grep -q "thumbnails' run started" "$LAST" && grep -q "packs:" "$LAST"; then
    ok "5b: the next start, nothing changed, ran no thumbnails' run"
else bad "5b: $(grep "packs:" "$LAST" | tail -3 | tr '\n' ' ')"; fi

cp "$LOGS"/ssx3-*.log "$SHOTS/" 2>/dev/null
[ "$SHOTS" = "$W/shots" ] || rm -rf -- "${W:?}"
echo "packs tests: $fails failed"
[ $fails -eq 0 ]
