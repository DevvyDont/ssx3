#!/usr/bin/env bash
# Round L1d (notes/launcher/DESIGN.md 8.3 test 7): the download key end to end against the website run locally, as
# the website's own E2E tests run it (web/tests/Ssx3Web.E2E/SiteFixture.cs): the published site in Production on a
# free loopback port, the hub stub on its fixture (the internal API's secret on standard input), a fake Discord
# (fake_discord.py) for the rider's sign-in, a scratch web.db, and a downloads folder whose `current` names one of
# the test releases (launcher/tests/windows/make_releases.sh: throwaway keys made here, never kept). The rider's half
# runs in a headless Chromium (approve.js, the website's E2E browser); the launcher's half is SSX3Plus.Tests'
# E2ELinkTests on Linux, or the real SSX3Plus.exe on Windows (tests/windows/link.sh).
#
#   run.sh up WORK ZIP073     build what is missing (the test keys, a test publish, the stand-in, the releases, the
#                             site's publish) and start the hub stub, the fake Discord and the site; WORK/env names
#                             them (ORIGIN, ...). ZIP073: a released game zip (our build, no disc data)
#   run.sh site WORK DL       round L1f: only the hub stub, the fake Discord and the site, serving the downloads folder
#                             DL as it is (the release dry run's copy of the box's /srv/ssx3/web/downloads, filled by
#                             ssx3-web-ops downloads-add); nothing is built but the site's publish
#   run.sh linux WORK         E2ELinkTests against it (its numbers in WORK/e2e.txt), then the site's output checked:
#                             no `dk_` or `lc_` in it
#   run.sh switch WORK rN     the site's downloads/current -> release rN
#   run.sh approve WORK link|decline URL | unlink "PC 1a2b3c4d"    the rider's browser (fixture account 1056)
#   run.sh down WORK          stop what `up` started
# Everything listens on 127.0.0.1 only (a Windows program on this PC reaches it through WSL's localhost).
set -euo pipefail
HERE=$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)
LAUNCHER=$(cd "$HERE/../.." && pwd)
. "$LAUNCHER/../tools/pc/env.sh"      # FORK, WS, DEPS
cmd=$1; WORK=$(realpath -m "$2"); shift 2
RIDER=100000000000001056               # the hub fixture's account 1056 (the website's LinkTests use it too)
PW_VERSION=$(sed -n 's/.*"Microsoft.Playwright" Version="\([^"]*\)".*/\1/p' "$FORK/web/Directory.Packages.props")
PW_DRIVER=${NUGET_PACKAGES:-$HOME/.nuget/packages}/microsoft.playwright/$PW_VERSION/.playwright

free_port() { python3 -I -c 'import socket; s=socket.socket(); s.bind(("127.0.0.1",0)); print(s.getsockname()[1])'; }

browser_env() {
    export PLAYWRIGHT_PACKAGE=$PW_DRIVER/package PLAYWRIGHT_BROWSERS_PATH=$DEPS/ms-playwright
    local libs=$DEPS/ms-playwright/libs/root/usr/lib/x86_64-linux-gnu
    [ -d "$libs" ] && export LD_LIBRARY_PATH=$libs${LD_LIBRARY_PATH:+:$LD_LIBRARY_PATH}
    [ -x "$PW_DRIVER/node/linux-x64/node" ] \
        || { echo "e2e: no Playwright driver in $PW_DRIVER (web/build.sh browsers)" >&2; exit 1; }
}

up() {
    local zip073=$(realpath "$1")
    mkdir -p "$WORK"
    # Throwaway P-256 keys: A signs the releases (the test publish trusts A as its release key, B as its backup)
    if [ ! -f "$WORK/keys/test_a.pem" ]; then
        mkdir -p "$WORK/keys" "$WORK/keys_ab" && chmod 700 "$WORK/keys"
        for k in a b; do
            openssl genpkey -algorithm EC -pkeyopt ec_paramgen_curve:P-256 -out "$WORK/keys/test_$k.pem" 2>/dev/null
        done
        openssl pkey -in "$WORK/keys/test_a.pem" -pubout -out "$WORK/keys_ab/release.pub.pem"
        openssl pkey -in "$WORK/keys/test_b.pem" -pubout -out "$WORK/keys_ab/backup.pub.pem"
    fi
    if [ ! -f "$WORK/pub/1.0.0/SSX3Plus.exe" ]; then
        SSX3PLUS_TEST_KEYS=$WORK/keys_ab "$LAUNCHER/build.sh" publish "$WORK/pub/1.0.0" >"$WORK/publish.log" 2>&1
        # make_releases.sh wants three publishes; only r1, r2 and r4 (launcher 1.0.0) are served here
        for v in 1.0.1 1.0.2; do rm -rf "$WORK/pub/$v"; cp -al "$WORK/pub/1.0.0" "$WORK/pub/$v"; done
    fi
    [ -f "$LAUNCHER/out/standin/ssx3.exe" ] || "$LAUNCHER/build.sh" standin >/dev/null
    if [ ! -f "$WORK/srv/first-r1.zip" ]; then
        "$LAUNCHER/tests/windows/make_releases.sh" "$WORK/srv" "$WORK/pub" "$WORK/keys" "$zip073" \
            "$LAUNCHER/out/standin/ssx3.exe" >"$WORK/releases.log"
    fi
    mkdir -p "$WORK/dl" && ln -sfn "$WORK/srv/r2" "$WORK/dl/current"
    serve "$WORK/dl"
    cat >>"$WORK/env" <<EOT
KEYS=$WORK/keys_ab
FIRST=$WORK/srv/first-r1.zip
PUB=$WORK/pub/1.0.0
EOT
    echo "e2e: up: the site on $(sed -n 's/^ORIGIN=//p' "$WORK/env") (releases r1..r5 in $WORK/srv, current r2; cap 4" \
         "a day)"
}

# serve DL: the hub stub, the fake Discord and the published site (downloads from DL); WORK/env names them
serve() {
    local dl=$1 site=$FORK/web/src/Ssx3Web/bin/Release/net11.0/publish
    [ -f "$site/Ssx3Web.dll" ] || "$FORK/web/build.sh" publish >"$WORK/webpub.log" 2>&1

    # The hub stub on its fixture, the internal API on a Unix socket
    rm -rf "$WORK/hub" && mkdir -p "$WORK/hub/runs"
    python3 -I "$FORK/tools/online/hub_stub.py" --fixture "$WORK/hub" >"$WORK/hub_fixture.log" 2>&1
    local secret; secret=$(python3 -I -c 'import secrets; print(secrets.token_hex(32))')
    printf 'SSX3_INTERNAL_SECRET=%s\n' "$secret" | setsid python3 -I "$FORK/tools/online/hub_stub.py" --port 0 \
        --state "$WORK/hub/state/hub_state.json" --crash-dir "$WORK/hub/crash" --runs "$WORK/hub/runs" \
        --internal-sock "$WORK/hub/internal.sock" --name-cooldown 4000000000 --internal-writes \
        >"$WORK/hub.log" 2>&1 &
    echo $! >"$WORK/pids"
    for _ in $(seq 300); do [ -S "$WORK/hub/internal.sock" ] && break; sleep 0.1; done
    [ -S "$WORK/hub/internal.sock" ] || { echo "e2e: the hub stub didn't start" >&2; cat "$WORK/hub.log" >&2; exit 1; }

    local dport port; dport=$(free_port); port=$(free_port)
    setsid python3 -I "$HERE/fake_discord.py" "$dport" >"$WORK/discord.log" 2>&1 &
    echo $! >>"$WORK/pids"
    rm -f "$WORK"/web.db*
    printf '# e2e\nSSX3_INTERNAL_SECRET=%s\nDISCORD_CLIENT_ID=123456789012345678\nDISCORD_CLIENT_SECRET=%s\n' \
        "$secret" "e2e-discord-client-secret" | (cd "$site" && \
        ASPNETCORE_ENVIRONMENT=Production DOTNET_NOLOGO=1 DOTNET_ROOT=$DEPS/dotnet-sdk-11.0.101 \
        Hub__SocketPath=$WORK/hub/internal.sock Hub__SecretSource=stdin Hub__StatusCacheSeconds=0 \
        Hub__UnreachableCacheSeconds=0 Discord__AuthorizeUrl=http://127.0.0.1:$dport/oauth2/authorize \
        Discord__ApiUrl=http://127.0.0.1:$dport/api Site__RootAdminDiscordId=100000000000001002 \
        Site__RevalidateSeconds=2 Site__SignInPerMinute=1000 Site__RequestBurst=10000000 \
        Site__RequestsPerSecond=1000000 Site__DatabasePath=$WORK/web.db Site__OutputCache=false \
        Site__Downloads=true Site__DownloadsPath=$dl Site__UpdateDailyCap=${E2E_DAILY_CAP:-4} \
        exec setsid "$DEPS/dotnet-sdk-11.0.101/dotnet" Ssx3Web.dll --urls "http://127.0.0.1:$port") \
        >"$WORK/site.log" 2>&1 &
    echo $! >>"$WORK/pids"      # (the subshell execs setsid, which execs the site: one pid)
    for _ in $(seq 240); do
        curl -fs -o /dev/null "http://127.0.0.1:$port/" && break; sleep 0.25
    done
    curl -fs -o /dev/null "http://127.0.0.1:$port/" \
        || { echo "e2e: the site didn't start" >&2; tail -20 "$WORK/site.log" >&2; exit 1; }
    cat >"$WORK/env" <<EOT
ORIGIN=http://127.0.0.1:$port
DISCORD=http://127.0.0.1:$dport
EOT
}

approve() {
    . "$WORK/env"
    browser_env
    "$PW_DRIVER/node/linux-x64/node" "$HERE/approve.js" "$ORIGIN" "$RIDER" "$@"
}

linux() {
    . "$WORK/env"
    rm -f "$WORK/e2e.txt"
    SSX3PLUS_E2E_ORIGIN=$ORIGIN SSX3PLUS_E2E_FIRST=$FIRST SSX3PLUS_E2E_KEYS=$KEYS SSX3PLUS_E2E_OUT=$WORK/e2e.txt \
    SSX3PLUS_E2E_APPROVE="'$HERE/run.sh' approve '$WORK'" SSX3PLUS_E2E_SWITCH="'$HERE/run.sh' switch '$WORK'" \
        "$LAUNCHER/build.sh" dotnet test --project "$LAUNCHER/tests/SSX3Plus.Tests" -c Release --no-build -- \
        --filter-class SSX3Plus.Tests.E2ELinkTests
    cat "$WORK/e2e.txt"
    site_privacy
}

site_privacy() {
    local n
    n=$(cat "$WORK/site.log" "$WORK/hub.log" | grep -cE '(dk|lc)_[A-Za-z0-9_-]{8}' || true)
    echo "e2e: the site's and the hub's output: $(wc -l <"$WORK/site.log") + $(wc -l <"$WORK/hub.log") lines," \
         "$n with a key or a link code"
    [ "$n" = 0 ]
}

switch() { ln -sfn "$WORK/srv/$1" "$WORK/dl/current"; }

down() {
    [ -f "$WORK/pids" ] || return 0
    while read -r pid; do
        [ -n "$pid" ] && kill "$pid" 2>/dev/null || true
    done <"$WORK/pids"
    rm -f "$WORK/pids"
    echo "e2e: down"
}

case $cmd in
    up) up "$@" ;;
    site) mkdir -p "$WORK"; serve "$(realpath "$1")"; echo "e2e: the site on $(sed -n 's/^ORIGIN=//p' "$WORK/env")" ;;
    linux) linux ;;
    approve) approve "$@" ;;
    switch) switch "$1" ;;
    down) down ;;
    *) sed -n '2,/^set -euo/p' "$0" | grep '^#' >&2; exit 2 ;;
esac
