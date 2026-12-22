#!/usr/bin/env bash
# Round L1c2 (notes/launcher/DESIGN.md 2.5, 2.6, 8.3 tests 4-6): the update chain on Windows, driven from WSL,
# against the local stand-in server (tests/standin/update_server.py) serving make_releases.sh's releases. Every
# install is a scratch folder of %TEMP%, every launcher hidden (--background) and quitting when its update work ends
# (--exit-when-idle), APPDATA and LOCALAPPDATA pointed at scratch folders.
#
#   launcher/tests/windows/updates.sh SRV PORT [TEST...]
#     SRV   the server's root (make_releases.sh OUT; its "current" and "faults.txt" are switched here)
#     PORT  the server's port on 127.0.0.1;  TEST  some of: first game self rollback older badlauncher hang kills
#           selfkills bad verify file handle (default: all)
#   V0, V1  make_releases.sh's launcher versions (default 1.0.0 and 1.0.1)
#
# Never while a game runs (checked before each test: an ssx3.exe or ssx3_host-*.exe from outside %TEMP%). Prints
# PASS / FAIL with the measured numbers; the logs of every run in $W/runs/; exit 1 when any failed.
set -uo pipefail
SRV=$(realpath "$1"); PORT=$2; shift 2
TESTS=${*:-first game self rollback older badlauncher hang kills selfkills bad verify file handle}
V0=${V0:-1.0.0} V1=${V1:-1.0.1}
fails=0
ok() { echo "PASS $*"; }
bad() { echo "FAIL $*"; fails=$((fails + 1)); }
G1=0.8.0-test+00000001; G2=0.8.1-test+00000002

FORK=$(cd "$(dirname "${BASH_SOURCE[0]}")/../../.." && pwd); KEYS=${KEYS:?KEYS: the throwaway keys folder}
[ -e /proc/sys/fs/binfmt_misc/WSLInterop ] || { echo "updates: no WSL interop" >&2; exit 2; }
cd /tmp
WTEMP=$(cmd.exe /c echo %TEMP% 2>/dev/null | tr -d '\r')
games() {
    powershell.exe -NoProfile -Command "Get-CimInstance Win32_Process | Where-Object { (\$_.Name -like 'ssx3.exe' \
        -or \$_.Name -like 'ssx3_host*.exe') -and -not (\"\$(\$_.ExecutablePath)\").StartsWith('$WTEMP\\', \
        [StringComparison]::OrdinalIgnoreCase) } | ForEach-Object { \$_.ProcessId }" 2>/dev/null | tr -d '\r'
}
guard() {
    if [ -n "$(games)" ]; then echo "updates: the user's game is running: stopping here" >&2; exit 3; fi
    # GUARD=SCRIPT: a check of the caller's, before every start too; not exit 0: stop here (round LC1)
    [ -z "${GUARD:-}" ] || "$GUARD" >/dev/null 2>&1 || { echo "updates: GUARD says stop" >&2; exit 3; }
}
guard
W=$(wslpath "${TEST_ROOT:-$WTEMP}")/ssx3plus-l1c2-$$      # (TEST_ROOT: a folder of %TEMP%\\ssx3*)
mkdir -p "$W/appdata" "$W/local" "$W/runs"
win() { wslpath -w "$1"; }
export APPDATA=$(win "$W/appdata") LOCALAPPDATA=$(win "$W/local") SSX3PLUS_TEST=1
# Since L1d an update downloads only with a download key: a made-up one (the stand-in server takes any well-formed
# key), stored as the launcher stores it (SSX3PDK1 and the DPAPI blob of this user, the launcher's entropy)
DK=dk_$(head -c 32 /dev/urandom | base64 | tr '+/' '-_' | tr -d '=\n')
mkdir -p "$W/appdata/SSX3/launcher"
powershell.exe -NoProfile -Command "Add-Type -AssemblyName System.Security; \
    \$b = [Security.Cryptography.ProtectedData]::Protect([Text.Encoding]::ASCII.GetBytes('$DK'), \
        [Text.Encoding]::UTF8.GetBytes('SSX3+ launcher download key, v1'), 'CurrentUser'); \
    [IO.File]::WriteAllBytes('$(win "$W/appdata/SSX3/launcher/download_key.bin")', \
        [byte[]]([Text.Encoding]::ASCII.GetBytes('SSX3PDK1') + \$b))" >/dev/null 2>&1
[ "$(head -c 8 "$W/appdata/SSX3/launcher/download_key.bin" 2>/dev/null)" = SSX3PDK1 ] \
    || { echo "updates: the stand-in download key couldn't be stored" >&2; exit 2; }
unset DK
export SSX3PLUS_ORIGIN=http://127.0.0.1:$PORT SSX3PLUS_TEST_FAULT= SSX3PLUS_TEST_PAUSE= SSX3PLUS_TEST_HANDOVER_S=
export SSX3_STANDIN_MS=1000 SSX3_STANDIN_EXIT=0 SSX3_STANDIN_OUT=$(win "$W/standin.txt")
export WSLENV=APPDATA/w:LOCALAPPDATA/w:SSX3PLUS_TEST/w:SSX3PLUS_ORIGIN/w:SSX3PLUS_TEST_FAULT/w:SSX3PLUS_TEST_PAUSE/w:SSX3PLUS_TEST_HANDOVER_S/w:SSX3_STANDIN_MS/w:SSX3_STANDIN_EXIT/w:SSX3_STANDIN_OUT/w
. "$FORK/launcher/tests/windows/nopads.sh"      # no controller of this PC is opened
LOGS=$W/local/SSX3/logs
serve() { echo "$1" > "$SRV/current"; : > "$SRV/faults.txt"; }
fault() { echo "$1" >> "$SRV/faults.txt"; }
n=0

# a fresh install: a first-install zip unzipped into $W/<name> (as the player does)
newinst() {
    rm -rf "$W/$1" "$W/unz"; mkdir -p "$W/unz"
    python3 -I -m zipfile -e "$SRV/first-$2.zip" "$W/unz"
    mv "$W/unz"/ssx3-* "$W/$1"; rmdir "$W/unz"
}
# launch DIR ARGS...: DIR's SSX3Plus.exe (or EXE=...), hidden, until it and any launcher it started end (180 s at
# most); every log it made is appended to $RUN (also $W/runs/NN-name.log)
launch() {
    guard
    local d=$1; shift
    local before; before=$(ls "$LOGS" 2>/dev/null)
    n=$((n + 1)); RUN=$W/runs/$(printf %02d $n)-${TNAME}.log
    local t0; t0=$(date +%s%N)
    (cd "$W" && timeout 180 "${EXE:-$d/SSX3Plus.exe}" --background ${IDLE---exit-when-idle} "$@" >/dev/null 2>&1); RC=$?
    waitgone
    MS=$(( ($(date +%s%N) - t0) / 1000000 ))
    : > "$RUN"
    for f in $(comm -13 <(echo "$before" | sort) <(ls "$LOGS" | sort) | grep '^launcher-'); do
        echo "== $f" >> "$RUN"; cat "$LOGS/$f" >> "$RUN"
    done
}
# until no launcher or game of $W runs (a self-update's new launcher outlives the one started; 90 s at most)
running() {
    powershell.exe -NoProfile -Command "Get-Process SSX3Plus,ssx3 -ErrorAction SilentlyContinue | Where-Object { \$_.Path -like '$(win "$W")\\*' } | ForEach-Object { \$_.Id }" 2>/dev/null | tr -d '\r'
}
waitgone() { for _ in $(seq 1 90); do [ -z "$(running)" ] && return 0; sleep 1; done; echo "updates: still running: $(running)" >&2; }
st() { sed -n "s/^$2=//p" "$W/$1/launcher/state.txt" 2>/dev/null; }
has() { grep -q -- "$1" "$RUN"; }
line() { grep -m1 -- "$1" "$RUN" | cut -c14- | cut -c1-150; }
same() { cmp -s "$1" "$2"; }
gamedirs() { ls "$W/$1/game" 2>/dev/null | tr '\n' ' ' | sed 's/ $//'; }
rootexe() { sha256sum "$W/$1/SSX3Plus.exe" 2>/dev/null | cut -c1-12; }
PUBEXE() { unzip_one "$SRV/zips/ssx3-launcher-$1.zip" "ssx3-launcher-$1/SSX3Plus.exe" | sha256sum | cut -c1-12; }
unzip_one() { python3 -I -c "import sys,zipfile; sys.stdout.buffer.write(zipfile.ZipFile(sys.argv[1]).read(sys.argv[2]))" "$1" "$2"; }

t_first() {   # the first start seeds state.txt from the first-install zip's envelope and checks every file
    TNAME=first; serve r1; newinst a r1; launch "$W/a"
    if [ "$(st a seq)" = 1 ] && [ "$(st a game)" = "$G1" ] && has "seeded from" && has "full check: every file matches" \
        && has "check: .*seq 1 ("; then
        ok "first start: state.txt seeded (seq 1, $G1), $(line 'full check: every') ; up to date (${MS} ms)"
    else bad "first start ($RUN)"; fi
}

t_game() {   # a game update while the old game runs: waits, then installs and switches; a cut download resumes
    TNAME=game; serve r2; fault "cut=ssx3-game-$G2.zip:4000000:1"
    SSX3_STANDIN_MS=9000 "$W/a/game/$G1/ssx3.exe" & local gp=$!
    sleep 1
    launch "$W/a"; wait $gp 2>/dev/null
    if [ "$(st a game)" = "$G2" ] && [ "$(st a seq)" = 2 ] && [ "$(gamedirs a)" = "$G2" ] && has "resumed at" \
        && has "waits until it closes" && has "full check: every file matches" && [ ! -d "$W/a/downloads" -o -z "$(ls -A "$W/a/downloads" 2>/dev/null)" ]; then
        ok "game update: $G1 -> $G2 with the old game running: waited, then $(line 'updates: installed'); $(line 'resumed at'); ${MS} ms in all"
    else bad "game update ($RUN)"; fi
}

t_self() {   # the launcher's self-update: the handover, the new launcher's proof, the commit
    TNAME=self; serve r3
    launch "$W/a"
    local want; want=$(PUBEXE $V1)
    if [ "$(st a launcher)" = $V1 ] && [ "$(rootexe a)" = "$want" ] && has "the new launcher proved itself" \
        && has "self-update: proven" && has "launcher $V1 committed" && [ ! -e "$W/a/launcher/update.txt" ] \
        && ! ls -d "$W/a/launcher"/old-* >/dev/null 2>&1; then
        local t1 t2; t1=$(grep -m1 'started the new launcher' "$RUN" | cut -c1-12); t2=$(grep -m1 'self-update: proven' "$RUN" | cut -c1-12)
        ok "self-update $V0 -> $V1: started $t1, proven $t2, committed; root exe $want; ${MS} ms in all"
    else bad "self-update ($RUN)"; fi
}

t_rollback() {   # a re-issue of r1 with seq 4: a lower launcher and a lower game, both taken
    TNAME=rollback; serve r4
    launch "$W/a"
    if [ "$(st a seq)" = 4 ] && [ "$(st a launcher)" = $V0 ] && [ "$(st a game)" = "$G1" ] \
        && [ "$(rootexe a)" = "$(PUBEXE $V0)" ] && [ "$(gamedirs a)" = "$G1" ]; then
        ok "rollback re-issue (seq 4 = r1's parts): launcher $V1 -> $V0 and game $G2 -> $G1, ${MS} ms"
    else bad "rollback ($RUN)"; fi
}

t_older() {   # an older seq: refused, nothing changes
    TNAME=older; serve r2
    launch "$W/a"
    if has "refused (Seq:" && [ "$(st a seq)" = 4 ] && [ "$(st a game)" = "$G1" ]; then
        ok "older seq: $(line 'refused (Seq:')"
    else bad "older seq ($RUN)"; fi
}

t_badlauncher() {   # a new launcher that can't verify the manifest (other keys): its proof fails, the old one is back
    TNAME=badlauncher; serve r5
    local before; before=$(rootexe a)
    launch "$W/a"
    if [ "$(rootexe a)" = "$before" ] && [ "$(st a launcher)" = $V0 ] && has "proof failed" \
        && has "handover: ExitedFirst" && has "reverted to $V0" && [ ! -e "$W/a/launcher/update.txt" ]; then
        ok "a launcher built with another key: $(line 'proof failed' | cut -c1-110); ExitedFirst, reverted (${MS} ms)"
    else bad "bad launcher ($RUN)"; fi
    launch "$W/a" --no-auto    # the next start deletes failed-<n>
    ls -d "$W/a/launcher"/failed-* >/dev/null 2>&1 && bad "failed-<n> left" || ok "failed-<n> deleted at the next start"
}

t_hang() {   # a new launcher that hangs before its proof: ended at the timeout (8 s here), the files back
    TNAME=hang; mk "$(st a game)" $V1; serve "$REL"
    SSX3PLUS_TEST_FAULT=new-hang SSX3PLUS_TEST_HANDOVER_S=8 launch "$W/a"
    if [ "$(st a launcher)" = $V0 ] && [ "$(rootexe a)" = "$(PUBEXE $V0)" ] && has "handover: TimedOutEnded" \
        && has "reverted to $V0" && [ -z "$(powershell.exe -NoProfile -Command "Get-Process SSX3Plus -ErrorAction SilentlyContinue | Where-Object { \$_.Path -like '$(win "$W")*' } | ForEach-Object { \$_.Id }" | tr -d '\r')" ]; then
        ok "a new launcher hanging past the timeout: ended (TimedOutEnded), reverted, no launcher left (${MS} ms)"
    else bad "hang ($RUN)"; fi
    rm -f "$W/a/launcher/attempts.txt"
}

t_kills() {   # the game's install killed at each step; the next start leaves one whole version, Play works
    for step in downloaded unpacked renamed switch-manifest switched; do
        guard
        TNAME=kill-$step
        local from to; from=$(st a game); to=$G2; [ "$from" = "$G2" ] && to=$G1
        mk "$to" "$(st a launcher)"; serve "$REL"
        SSX3PLUS_TEST_FAULT=$step launch "$W/a"
        local killed=$RC want=$from
        case $step in switch-manifest|switched) want=$to;; esac
        IDLE= launch "$W/a" --no-auto --auto-play --exit-after-game
        if [ "$(st a game)" = "$want" ] && [ "$(gamedirs a)" = "$want" ] && has "play: started game" \
            && has "full check: every file matches"; then
            ok "killed at $step (rc $killed): the next start has $want whole (full check), Play started it"
        else bad "kill at $step ($RUN)"; fi
        launch "$W/a"            # and the update completes
        [ "$(st a game)" = "$to" ] && [ "$(st a seq)" = "$KSEQ" ] || bad "kill at $step: not completed after ($RUN)"
    done
}

# mk GAME LAUNCHER: a release of those parts under the next seq (11, 12, ...), signed with the test release key;
# its folder's name in $REL (not echoed: KSEQ must change in this shell)
mk() {
    KSEQ=$((KSEQ + 1)); local d=$SRV/k$KSEQ
    mkdir -p "$d"
    python3 -I "$FORK/tools/pc/release_manifest.py" write "$d/manifest.json" --channel alpha --game-id "$1" \
        --label "TEST ${1%%-*}" --converter 4e6e217ebe42cc1f0c879ff0b97fdb077fbf51cd1d77a8c6536b88905d056b9b \
        --launcher-version "$2" --seq "$KSEQ" --game-zip "$SRV/zips/ssx3-game-$1.zip" \
        --launcher-zip "$SRV/zips/ssx3-launcher-$2.zip" --issued 2026-12-14T15:00:00Z >/dev/null
    openssl dgst -sha256 -sign "$KEYS/test_a.pem" -out "$d/manifest.sig" "$d/manifest.json"
    python3 -I "$FORK/tools/pc/release_manifest.py" envelope "$d/manifest.json" "$d/manifest.sig" "$d/manifest.txt" >/dev/null
    ln -f "$SRV/zips/ssx3-game-$1.zip" "$SRV/zips/ssx3-launcher-$2.zip" "$d/"
    REL=k$KSEQ
}

t_selfkills() {   # the self-update killed at each step; the next start (README.txt's way when the exe is gone)
    # (since round LT the launcher is a folder: each launcher file moves alone, the root exe last)
    for step in next-ready journal exe-out moved handover new-proof new-locked new-commit; do
        guard
        TNAME=selfkill-$step
        mk "$(st a game)" $V1; serve "$REL"
        SSX3PLUS_TEST_FAULT=$step launch "$W/a"
        local killed=$RC exe=yes first=$RUN; [ -e "$W/a/SSX3Plus.exe" ] || exe=no
        # README.txt's way when the root exe is gone (round LT): launcher\bin\SSX3Plus.exe
        if [ $exe = no ]; then EXE=$W/a/launcher/bin/SSX3Plus.exe launch "$W/a" --no-auto
        else launch "$W/a" --no-auto; fi
        local v okv=$V0; v=$(st a launcher)
        case $step in moved|handover|new-locked|new-commit) okv=$V1;; esac
        if [ $exe = no ] && ! has "the restored launcher started"; then bad "exe-out: no restart from the root ($RUN)"; fi
        if [ "$v" = "$okv" ] && [ "$(rootexe a)" = "$(PUBEXE "$okv")" ] && [ ! -e "$W/a/launcher/update.txt" ] \
            && has "first frame" \
            && ! ls -d "$W/a/launcher"/old-* "$W/a/launcher/next" >/dev/null 2>&1; then
            ok "self-update killed at $step (rc $killed; root exe there: $exe): the next start has launcher $v whole ($(grep -m1 -o 'recovery at the start: [A-Za-z]*' "$RUN" || echo 'no journal')$([ $exe = no ] && echo '; then the root exe restarted'))"
        else bad "self-update kill at $step ($first, $RUN)"; fi
        if [ "$v" = $V1 ]; then           # back to $V0 for the next step (a newer seq naming $V0)
            mk "$(st a game)" $V0; serve "$REL"; launch "$W/a"
            [ "$(st a launcher)" = $V0 ] || bad "back to $V0 after $step ($RUN)"
        fi
        rm -f "$W/a/launcher/attempts.txt"
    done
}

t_verify() {   # Verify files after a planted bad byte and a deleted file; Repair; once per release; Play's check
    TNAME=verify; local g; g=$(st a game); serve "$(cat "$SRV/current")"
    python3 -I -c "import sys; p=sys.argv[1]; b=bytearray(open(p,'rb').read()); b[len(b)//2]^=1; open(p,'wb').write(b)" \
        "$W/a/game/$g/converter/python/python312.zip"
    rm -f "$W/a/game/$g/SOURCE_OFFER.txt"
    launch "$W/a" --no-auto --verify
    has "verify: .*SOURCE_OFFER.txt (missing)" && has "verify: .*converter/python/python312.zip (changed)" \
        && ok "Verify files: $(line 'verify: game:')" || bad "verify ($RUN)"
    launch "$W/a" --no-auto --repair
    if has "repair: SOURCE_OFFER.txt restored" && has "full check: every file matches"; then
        ok "Repair: $(line 'download: ssx3-game') ; 2 files restored, every file matches (${MS} ms)"
    else bad "repair ($RUN)"; fi
    rm -f "$W/a/game/$g/SOURCE_OFFER.txt"
    launch "$W/a" --no-auto --repair
    has "repaired once already" && ok "a second Repair of the same release: refused (once per release)" \
        || bad "repair twice ($RUN)"
    # Play's check: ssx3.exe changed -> the notice, the game not started
    printf 'x' >> "$W/a/game/$g/ssx3.exe"
    IDLE= launch "$W/a" --no-auto --auto-play --hold 4000
    has "play: checked ssx3.exe and SDL3.dll in" && has "ssx3.exe (changed)" && ! has "play: started game" \
        && ok "Play's check: $(line 'play: checked')" || bad "play check ($RUN)"
    truncate -s -1 "$W/a/game/$g/ssx3.exe"
}

t_file() {   # Install from a file, offline (no origin): a first-install zip of a newer release
    TNAME=file; rm -rf "$W/b"; newinst b r1
    SSX3PLUS_ORIGIN= launch "$W/b"
    SSX3PLUS_ORIGIN= launch "$W/b" --install-file "$(win "$SRV/first-r2.zip")"
    [ "$(st b game)" = "$G2" ] && [ "$(st b seq)" = 2 ] && has "a first-install zip of $G2" \
        && ok "Install from a file (offline): $G1 -> $G2 from first-r2.zip (${MS} ms)" || bad "file r2 ($RUN)"
    SSX3PLUS_ORIGIN= launch "$W/b" --install-file "$(win "$SRV/first-r3.zip")"
    [ "$(st b launcher)" = $V1 ] && [ "$(rootexe b)" = "$(PUBEXE $V1)" ] && [ "$(st b seq)" = 3 ] \
        && ok "Install from a file (offline): the launcher $V0 -> $V1 from first-r3.zip, the handover (${MS} ms)" \
        || bad "file r3 ($RUN)"
    SSX3PLUS_ORIGIN= launch "$W/b" --install-file "$(win "$SRV/first-r1.zip")"
    has "refused (Seq:" && ok "an older first-install zip: refused" || bad "file r1 older ($RUN)"
}

t_bad() {   # a zip of another hash (one byte flipped by the server): refused, its .part deleted, nothing installed
    TNAME=bad; local from id=$G2; from=$(st a game); [ "$from" = "$G2" ] && id=$G1
    mk "$id" "$(st a launcher)"; serve "$REL"; fault "bad=ssx3-game-$id.zip"
    launch "$W/a"
    if [ "$(st a game)" = "$from" ] && has "updates: failed: Hash" && [ -z "$(ls "$W/a/downloads" 2>/dev/null)" ] \
        && [ "$(gamedirs a)" = "$from" ]; then
        ok "a zip of another hash: $(line 'updates: failed: Hash' | cut -c1-120); $from unchanged, downloads\\ empty"
    else bad "bad hash ($RUN)"; fi
    TNAME=redirect; serve "$REL"; fault "redirect=1"
    launch "$W/a"
    if [ "$(st a game)" = "$from" ] && has "updates: failed: Network" && grep -q ' 302$' "$SRV/requests.log"; then
        ok "a redirect on the zip: not followed: $(line 'updates: failed: Network' | cut -c1-120)"
    else bad "redirect ($RUN)"; fi
    serve "$REL"; launch "$W/a"
    [ "$(st a game)" = "$id" ] && ok "served right again: installed $id" || bad "after bad/redirect ($RUN)"
}

t_handle() {   # a file held open by another process during the switch: retried, then done; held too long: the message
    TNAME=handle; local id=$G2; [ "$(st a game)" = "$G2" ] && id=$G1
    mk "$id" "$(st a launcher)"; serve "$REL"
    hold() {   # hold SECONDS: once the unpack is flushed (the new log says so), game\<id>.tmp\ssx3.exe held open
        local before f=; before=$(ls "$LOGS")
        for _ in $(seq 1 1200); do
            f=$(comm -13 <(echo "$before" | sort) <(ls "$LOGS" | sort) | grep '^launcher-' | head -1)
            [ -n "$f" ] && grep -q "unpacked and flushed" "$LOGS/$f" && break; sleep 0.1
        done
        powershell.exe -NoProfile -Command "\$f=[IO.File]::Open('$(win "$W/a/game")\\$id.tmp\\ssx3.exe','Open','Read','Read'); Start-Sleep -Seconds $1; \$f.Close()" >/dev/null 2>&1
    }
    hold 3 & local hp=$!
    SSX3PLUS_TEST_PAUSE=unpacked:2500 launch "$W/a"; wait $hp
    local tries; tries=$(grep -c 'file: retry' "$RUN")
    [ "$(st a game)" = "$id" ] && [ "$tries" -ge 1 ] \
        && ok "a handle held 3 s during the rename: $tries retries ($(line 'file: retry 1' | cut -c1-90)), then switched" \
        || bad "handle 3 s ($RUN)"
    local from; from=$(st a game); id=$G2; [ "$from" = "$G2" ] && id=$G1
    mk "$id" "$(st a launcher)"; serve "$REL"
    hold 16 & hp=$!
    SSX3PLUS_TEST_PAUSE=unpacked:2500 launch "$W/a"; wait $hp
    tries=$(grep -c 'file: retry' "$RUN")
    [ "$(st a game)" = "$from" ] && has "updates: failed" && [ "$tries" -ge 19 ] \
        && ok "a handle held 16 s: $tries retries over 10 s, then: $(line 'updates: failed' | cut -c1-110); $from still installed" \
        || bad "handle 16 s ($RUN)"
    launch "$W/a"
    [ "$(st a game)" = "$id" ] && ok "the next start: the update done ($id)" || bad "handle after ($RUN)"
}

KSEQ=10
for t in $TESTS; do
    guard
    "t_$t"
done
echo "updates: $fails failed; runs in $W/runs"
[ $fails -eq 0 ]
