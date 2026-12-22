#!/usr/bin/env bash
# Round L1d (notes/launcher/DESIGN.md 2.4, 8.3 test 7): the download key on Windows, driven from WSL, against the
# website run locally (launcher/tests/e2e/run.sh up WORK: the site on 127.0.0.1, which Windows reaches through WSL's
# localhost). The real SSX3Plus.exe of the test publish (it trusts run.sh's throwaway keys), hidden (--background),
# in a scratch install of %TEMP% with APPDATA and LOCALAPPDATA pointed at scratch folders. The browser the launcher
# opens is the stand-in (SSX3PLUS_TEST_BROWSER) writing the page it was given; the rider's half is approve.js.
#
#   launcher/tests/windows/link.sh WORK [SHOTS]
#
# The steps: the DPAPI self-test (--key-selftest); a link (--link: the code, the browser opened, the website's Link,
# the key stored with DPAPI); an update through the key; the website's Unlink, then the next check's 401 (the key
# file deleted, the update waits for a link); a link again; the launcher's Unlink (--unlink). Never while the user's
# game runs (checked before each launch by path). Prints PASS / FAIL with the numbers; exit 1 when any failed.
set -uo pipefail
WORK=$(realpath "$1"); SHOTS=${2:-}
HERE=$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)
LAUNCHER=$(cd "$HERE/../.." && pwd)
. "$WORK/env"
fails=0
ok() { echo "PASS $*"; }
bad() { echo "FAIL $*"; fails=$((fails + 1)); }
G1=0.8.0-test+00000001; G2=0.8.1-test+00000002

[ -e /proc/sys/fs/binfmt_misc/WSLInterop ] || { echo "link: no WSL interop" >&2; exit 2; }
cd /tmp
WTEMP=$(cmd.exe /c echo %TEMP% 2>/dev/null | tr -d '\r')
games() {
    powershell.exe -NoProfile -Command "Get-CimInstance Win32_Process | Where-Object { (\$_.Name -like 'ssx3*.exe') \
        -and -not (\"\$(\$_.ExecutablePath)\").StartsWith('$WTEMP\\', [StringComparison]::OrdinalIgnoreCase) } | \
        ForEach-Object { \$_.ProcessId }" 2>/dev/null | tr -d '\r'
}
guard() { if [ -n "$(games)" ]; then echo "link: the user's game is running: stopping here" >&2; exit 3; fi; }
guard
W=$(wslpath "$WTEMP")/ssx3plus-l1d-$$
mkdir -p "$W/appdata" "$W/local" "$W/runs" "$W/browser"
[ -n "$SHOTS" ] || SHOTS=$W/shots
mkdir -p "$SHOTS"
win() { wslpath -w "$1"; }
cp "$LAUNCHER/out/standin/ssx3.exe" "$W/browser/browser.exe"
export APPDATA=$(win "$W/appdata") LOCALAPPDATA=$(win "$W/local") SSX3PLUS_TEST=1 SSX3PLUS_ORIGIN=$ORIGIN
export SSX3PLUS_TEST_BROWSER=$(win "$W/browser/browser.exe") SSX3_STANDIN_ARG1=1 SSX3_STANDIN_MS=200
export SSX3_STANDIN_OUT=$(win "$W/browser/opened.txt")
export WSLENV=APPDATA/w:LOCALAPPDATA/w:SSX3PLUS_TEST/w:SSX3PLUS_ORIGIN/w:SSX3PLUS_TEST_BROWSER/w
WSLENV=$WSLENV:SSX3_STANDIN_ARG1/w:SSX3_STANDIN_MS/w:SSX3_STANDIN_OUT/w
. "$HERE/nopads.sh"      # no controller of this PC is opened
LOGS=$W/local/SSX3/logs
KEYFILE=$W/appdata/SSX3/launcher/download_key.bin
n=0
switch() { "$LAUNCHER/tests/e2e/run.sh" switch "$WORK" "$1"; }
approve() { "$LAUNCHER/tests/e2e/run.sh" approve "$WORK" "$@"; }

# the install: first-r1.zip unzipped (as the player does)
python3 -I -m zipfile -e "$FIRST" "$W/unz" && mv "$W/unz"/ssx3-* "$W/a" && rmdir "$W/unz"
# launch ARGS...: the install's SSX3Plus.exe, hidden, until it ends (120 s at most); its log in $RUN
launch() {
    guard
    local before; before=$(ls "$LOGS" 2>/dev/null)
    n=$((n + 1)); RUN=$W/runs/$(printf %02d $n)-$TNAME.log
    local t0; t0=$(date +%s%N)
    (cd "$W" && timeout 120 "$W/a/SSX3Plus.exe" --background "$@" >/dev/null 2>&1); RC=$?
    MS=$(( ($(date +%s%N) - t0) / 1000000 ))
    : > "$RUN"
    for f in $(comm -13 <(echo "$before" | sort) <(ls "$LOGS" | sort) | grep '^launcher-'); do
        cat "$LOGS/$f" >> "$RUN"
    done
}
has() { grep -q -- "$1" "$RUN"; }
line() { grep -m1 -- "$1" "$RUN" | cut -c14- | cut -c1-140; }
st() { sed -n "s/^$1=//p" "$W/a/launcher/state.txt" 2>/dev/null; }
pc() { grep -o 'PC [0-9a-f]\{8\}' "$RUN" | tail -1; }
magic() { head -c 8 "$KEYFILE" 2>/dev/null; }

# the browser's half, beside a --link run: when the stand-in browser has written the page, the website's Link
answer_when_opened() {
    rm -f "$W/browser/opened.txt"
    (
        for _ in $(seq 600); do
            url=$(sed -n 's/^arg1=//p' "$W/browser/opened.txt" 2>/dev/null | tr -d '\r')
            if [ -n "$url" ]; then approve link "$url" > "$W/browser/approve.txt" 2>&1; exit 0; fi
            sleep 0.1
        done
        echo "approve: the browser never opened" > "$W/browser/approve.txt"
    ) &
    APPROVER=$!
}
opened_ok() {   # the page the browser got: the site's /link with the code; the log names it without the code
    local url; url=$(sed -n 's/^arg1=//p' "$W/browser/opened.txt" | tr -d '\r')
    [[ "$url" == "$ORIGIN/link?code="[A-Z][A-Z][A-Z][A-Z]-[A-Z][A-Z][A-Z][A-Z] ]] && has "link?code=<the code>" \
        && ! grep -qF "${url#*code=}" "$RUN"
}

TNAME=selftest; launch --key-selftest --no-auto
if [ "$RC" = 0 ] && has "key self-test: .*PASS" && ! has "FAIL"; then
    ok "DPAPI self-test: $(grep -c 'PASS' "$RUN") checks passed ($(grep -m1 -o 'stored ([0-9]* bytes' "$RUN" \
        | cut -c9-)), ${MS} ms"
else bad "DPAPI self-test (rc $RC, $RUN)"; fi
[ ! -e "$KEYFILE.selftest" ] || bad "the self-test's file left"

switch r2
TNAME=link; answer_when_opened; launch --link --no-auto --exit-when-idle --shot "$(win "$SHOTS/win_link.png")"
wait "$APPROVER"
PC1=$(pc)
if has "link: ended: Linked" && opened_ok && [ "$(magic)" = SSX3PDK1 ] && ! grep -qa 'dk_' "$KEYFILE" \
    && [ -f "$SHOTS/win_link_code.png" ] && [ -f "$SHOTS/win_link_linked.png" ]; then
    ok "link: the code shown, the browser opened on $ORIGIN/link?code=<code> ($(line 'link: opened' \
        | cut -c1-90)), the website's Link: $PC1; the key file $(stat -c %s "$KEYFILE") bytes, DPAPI" \
        "(SSX3PDK1, no clear key); $(cat "$W/browser/approve.txt"); ${MS} ms in all"
else bad "link (rc $RC, $RUN; $(cat "$W/browser/approve.txt" 2>/dev/null))"; fi
SITE_PCS=$(approve pcs)
[ "$SITE_PCS" = "approve: linked: $PC1" ] && ok "the account page names the same PC: ${SITE_PCS#approve: }" \
    || bad "the account page: $SITE_PCS (the launcher: $PC1)"

TNAME=update; launch --exit-when-idle
if [ "$(st game)" = "$G2" ] && has "updates: installed" && has "download key: $PC1 (Windows DPAPI"; then
    ok "an update through the key: $G1 -> $G2: $(line 'updates: installed'); ${MS} ms"
else bad "update with the key ($RUN)"; fi

approve unlink "$PC1" >/dev/null && switch r4
TNAME=unlinked; launch --exit-when-idle
if has "HTTP 401" && [ ! -e "$KEYFILE" ] && [ "$(st game)" = "$G2" ] && has "link"; then
    ok "unlinked on the website: $(line 'HTTP 401'); the key file deleted; the update (r4) waits for a link"
else bad "after the website's Unlink ($RUN)"; fi

TNAME=relink; answer_when_opened; launch --link --no-auto --exit-when-idle --shot "$(win "$SHOTS/win_relink.png")"
wait "$APPROVER"
PC2=$(pc)
if has "link: ended: Linked" && [ "$(magic)" = SSX3PDK1 ] && [ -n "$PC2" ] && [ "$PC2" != "$PC1" ]; then
    ok "linked again: $PC2 (was $PC1), ${MS} ms"
else bad "link again ($RUN)"; fi

TNAME=unlink; launch --unlink --no-auto --exit-when-idle --shot "$(win "$SHOTS/win_unlink.png")"
SITE_PCS=$(approve pcs)
if has "unlink" && [ ! -e "$KEYFILE" ] && [ "$SITE_PCS" = "approve: linked: none" ] && [ -f "$SHOTS/win_unlink.png" ]
then
    ok "the launcher's Unlink: $(line 'unlink:'); the key file deleted; the account page: ${SITE_PCS#approve: }"
else bad "the launcher's Unlink ($RUN; $SITE_PCS)"; fi

# privacy: no key, link code or user code in any of the launcher's logs
C=BCDFGHJKLMNPQRSTVWXZ
if cat "$LOGS"/launcher-* | grep -qE "(dk|lc)_[A-Za-z0-9_-]{8}|[$C]{4}-[$C]{4}"; then
    bad "a secret in the launcher's logs"
else ok "privacy: the launcher's $(cat "$LOGS"/launcher-* | wc -l) log lines name no key, link code or user code"; fi
cp "$W"/runs/*.log "$SHOTS/" 2>/dev/null
[ "$SHOTS" = "$W/shots" ] || rm -rf -- "${W:?}"
echo "link: $fails failed"
[ $fails = 0 ]
