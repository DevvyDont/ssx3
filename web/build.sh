#!/usr/bin/env bash
# Round WB0 (docs/online/WEB.md 3.10, Q-WEB1): the website's toolchain. The .NET SDK is pinned here and unpacked
# into DEPS (tools/pc/env.sh: SSX3_DEPS, else a workspace's refs/toolchains, else deps/ in the checkout; gitignored),
# so nothing is installed system-wide and no sudo is needed. CI (.github/workflows/web.yml) runs this same script.
#
#   web/build.sh sdk [--check]   fetch the pinned SDK (if missing), verify its sha512, unpack; --check downloads nothing
#   web/build.sh restore         restore, updating the NuGet lock files
#   web/build.sh build           build (Release; warnings are errors)
#   web/build.sh test            the unit and component (bUnit) tests (xUnit v3 on Microsoft.Testing.Platform,
#                                global.json's "test" runner), then the contract tests
#   web/build.sh contract        the internal API's contract (contracts/internal-api.json) against the real hub:
#                                tools/online/hub_stub.py on its fixture (needs python3; Linux: a Unix socket)
#   web/build.sh browsers [--with-deps]  Playwright's Chromium for the e2e tests; without sudo, missing system
#                                libraries are unpacked into DEPS (apt-get download); CI passes --with-deps
#   web/build.sh publish         the site as the box runs it (src/Ssx3Web/bin/Release/net11.0/publish): only a
#                                published site serves its precompressed assets outside Development
#   web/build.sh release         a web release for the box (web/deploy/README.md): the published site, from a clean
#                                web/ at a commit, as web/out/ID.tar.gz (ID: web-YYYYmmdd-<fork8>)
#   web/build.sh e2e             the Playwright end-to-end tests (axe-core on every page, the gallery's snapshots);
#                                the Production site runs from the publish folder
#   web/build.sh vuln            fail on any vulnerable package, direct or transitive
#   web/build.sh ci              what CI runs: restore --locked-mode, build, test, contract, vuln, e2e (run
#                                browsers first)
#   web/build.sh run [URL]       the site in Development on URL (default http://127.0.0.1:5280; the gallery is at
#                                /dev/gallery); a Windows browser on the same PC reaches it through WSL's localhost
#   web/build.sh dotnet ARGS...  the pinned dotnet, as is
#
# The SDK: .NET 11.0.1 (2026-12-08, a security release; STS, end of support 2028-11-14), SDK 11.0.101, from
# builds.dotnet.microsoft.com, checked against the sha512 in Microsoft's release metadata
# (dotnet/release-metadata/11.0/releases.json). Telemetry is off.
set -euo pipefail

WEB=$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)
. "$WEB/../tools/pc/env.sh"      # FORK, WS, DEPS
# dotnet reads global.json (the SDK and the test runner) from the current folder up, not from the project's path.
cd "$WEB"

SDK_VERSION=11.0.101
SDK_NAME=dotnet-sdk-$SDK_VERSION-linux-x64.tar.gz
SDK_URL=https://builds.dotnet.microsoft.com/dotnet/Sdk/$SDK_VERSION/$SDK_NAME
SDK_SHA512=295c0ef8402bc44557afca3ec502aae5cff0fd3b0311e3aa617b15b04d5346be\
c039012c109fc27f116ab4db2b96f3af0846d72b38dfc5fd7d1aa2c0fc2d6c06
SDK_DIR=$DEPS/dotnet-sdk-$SDK_VERSION
SDK_LINK=$DEPS/dotnet
SLN=$WEB/Ssx3Web.slnx

export DOTNET_CLI_TELEMETRY_OPTOUT=1 DOTNET_NOLOGO=1 DOTNET_SKIP_FIRST_TIME_EXPERIENCE=1
export DOTNET_GENERATE_ASPNET_CERTIFICATE=false

sdk() {
    local check_only=${1:-}
    if [ -x "$SDK_DIR/dotnet" ]; then
        if [ "$(readlink "$SDK_LINK" 2>/dev/null)" != "dotnet-sdk-$SDK_VERSION" ]; then
            ln -sfn "dotnet-sdk-$SDK_VERSION" "$SDK_LINK"
        fi
        echo "sdk: $SDK_VERSION in $SDK_DIR"
        return 0
    fi
    if [ "$check_only" = --check ]; then echo "sdk: $SDK_VERSION missing (web/build.sh sdk)" >&2; return 1; fi
    mkdir -p "$DEPS/dl"
    local tgz=$DEPS/dl/$SDK_NAME
    if [ ! -f "$tgz" ] || ! echo "$SDK_SHA512  $tgz" | sha512sum -c --status; then
        echo "sdk: downloading $SDK_NAME"
        curl -fL --retry 3 -o "$tgz.part" "$SDK_URL"
        mv "$tgz.part" "$tgz"
    fi
    echo "$SDK_SHA512  $tgz" | sha512sum -c --status || { echo "sdk: sha512 mismatch for $tgz" >&2; return 1; }
    rm -rf "$SDK_DIR.part" && mkdir -p "$SDK_DIR.part"
    tar -xzf "$tgz" -C "$SDK_DIR.part"
    mv "$SDK_DIR.part" "$SDK_DIR"
    ln -sfn "dotnet-sdk-$SDK_VERSION" "$SDK_LINK"
    echo "sdk: $SDK_VERSION unpacked in $SDK_DIR"
}

use_sdk() {
    sdk --check >/dev/null
    export DOTNET_ROOT=$SDK_DIR PATH=$SDK_DIR:$PATH
}

PW_LIBS=$DEPS/ms-playwright/libs

e2e_env() {
    # The e2e tests start the built site themselves (tests/Ssx3Web.E2E/SiteFixture.cs).
    export PLAYWRIGHT_BROWSERS_PATH=${PLAYWRIGHT_BROWSERS_PATH:-$DEPS/ms-playwright}
    if [ -d "$PW_LIBS/root/usr/lib/x86_64-linux-gnu" ]; then
        export LD_LIBRARY_PATH=$PW_LIBS/root/usr/lib/x86_64-linux-gnu${LD_LIBRARY_PATH:+:$LD_LIBRARY_PATH}
    fi
}

# Chromium's system libraries without sudo: on this distro (Ubuntu 24.04) only NSS was missing. `apt-get download`
# needs no root; the packages are unpacked into DEPS, never installed. CI uses --with-deps instead.
browser_libs() {
    local need
    need=$(ldd "$1" 2>/dev/null | awk '/not found/ {print $1}' || true)
    [ -n "$need" ] || return 0
    echo "browsers: missing $(echo $need | tr '\n' ' '); fetching libnss3 and libnspr4 into $PW_LIBS"
    mkdir -p "$PW_LIBS/deb"
    (cd "$PW_LIBS/deb" && apt-get download libnss3 libnspr4)
    for f in "$PW_LIBS"/deb/*.deb; do dpkg-deb -x "$f" "$PW_LIBS/root"; done
    e2e_env
    if ldd "$1" | grep -q 'not found'; then
        echo "browsers: still missing:" >&2; ldd "$1" | grep 'not found' >&2; return 1
    fi
}

# Fails on any vulnerable package, direct or transitive (NuGet's advisory data).
vuln() {
    local out
    out=$(dotnet list "$SLN" package --vulnerable --include-transitive 2>&1)
    echo "$out"
    if grep -q 'has the following vulnerable packages' <<<"$out"; then echo "vuln: FAIL" >&2; return 1; fi
    echo "vuln: none"
}

cmd=${1:-build}; shift || true
case $cmd in
    sdk) sdk "${1:-}" ;;
    dotnet) use_sdk; exec dotnet "$@" ;;
    restore) use_sdk; dotnet restore "$SLN" --force-evaluate ;;
    build) use_sdk; dotnet build "$SLN" -c Release ;;
    test)
        use_sdk
        dotnet test --project "$WEB/tests/Ssx3Web.Components.Tests" -c Release
        dotnet test --project "$WEB/tests/Ssx3Web.Contract.Tests" -c Release
        ;;
    contract) use_sdk; dotnet test --project "$WEB/tests/Ssx3Web.Contract.Tests" -c Release ;;
    browsers)
        use_sdk; e2e_env
        dotnet build "$WEB/tests/Ssx3Web.E2E" -c Release
        pwsh_script=$(ls "$WEB"/tests/Ssx3Web.E2E/bin/Release/net*/playwright.ps1 | head -1)
        # The .NET package ships its Node driver; `install` fetches the pinned Chromium build into
        # PLAYWRIGHT_BROWSERS_PATH. --with-deps (CI) apt-gets the system libraries with sudo; without it,
        # browser_libs fills the gaps in DEPS.
        node_dir=$(dirname "$pwsh_script")/.playwright/node/linux-x64
        "$node_dir/node" "$(dirname "$pwsh_script")/.playwright/package/cli.js" install chromium "$@"
        shell=$(ls -d "$PLAYWRIGHT_BROWSERS_PATH"/chromium_headless_shell-*/chrome-headless-shell-linux64 | tail -1)
        [[ " $* " == *" --with-deps "* ]] || browser_libs "$shell/chrome-headless-shell"
        ;;
    publish)
        use_sdk
        dotnet publish "$WEB/src/Ssx3Web" -c Release
        ;;
    release)
        use_sdk
        [ -z "$(git -C "$WEB" status --porcelain -- .)" ] || { echo "web/ has uncommitted changes" >&2; exit 1; }
        id=web-$(date -u +%Y%m%d)-$(git -C "$WEB" rev-parse --short=8 HEAD)
        rm -rf "$WEB/out/$id" && mkdir -p "$WEB/out"
        dotnet publish "$WEB/src/Ssx3Web" -c Release -o "$WEB/out/$id"
        rm -f "$WEB/out/$id/appsettings.Development.json"
        tar -C "$WEB/out" -czf "$WEB/out/$id.tar.gz" "$id"
        echo "release: web/out/$id.tar.gz (web/deploy/README.md: copy it to the box, then"
        echo "  ssx3-ops web release-add DIR $id; ssx3-ops web release-use $id)"
        ;;
    e2e)
        use_sdk; e2e_env
        dotnet build "$SLN" -c Release
        dotnet publish "$WEB/src/Ssx3Web" -c Release --no-build
        dotnet test --project "$WEB/tests/Ssx3Web.E2E" -c Release --no-build
        ;;
    vuln) use_sdk; vuln ;;
    ci)
        use_sdk; e2e_env
        dotnet restore "$SLN" --locked-mode
        dotnet build "$SLN" -c Release --no-restore
        dotnet test --project "$WEB/tests/Ssx3Web.Components.Tests" -c Release --no-build
        dotnet test --project "$WEB/tests/Ssx3Web.Contract.Tests" -c Release --no-build
        vuln
        dotnet publish "$WEB/src/Ssx3Web" -c Release --no-build
        dotnet test --project "$WEB/tests/Ssx3Web.E2E" -c Release --no-build
        ;;
    run)
        use_sdk
        url=${1:-http://127.0.0.1:5280}
        ASPNETCORE_ENVIRONMENT=Development exec dotnet run --project "$WEB/src/Ssx3Web" -c Release --no-launch-profile \
            --urls "$url"
        ;;
    *) sed -n '2,/^set -euo/p' "$0" | grep '^#' >&2; exit 2 ;;
esac
