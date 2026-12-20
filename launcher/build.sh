#!/usr/bin/env bash
# Round L1a (notes/launcher/DESIGN.md 4.4, 8.2): the SSX3+ launcher's build, with the website's pinned .NET SDK
# (web/build.sh sdk: 11.0.101 in DEPS, tools/pc/env.sh), nothing installed system-wide. Every command but `restore`
# restores in locked mode: the packages are exactly the committed packages.lock.json files'.
#
#   launcher/build.sh restore        restore, updating the lock files (after a change of Directory.Packages.props)
#   launcher/build.sh build          build the solution (Release; warnings are errors)
#   launcher/build.sh test           the unit tests (SSX3Plus.Tests) and the headless UI tests (SSX3Plus.UiTests:
#                                    the screens against goldens.txt, the focus paths); the screens' PNGs go to
#                                    launcher/out/shots/
#   launcher/build.sh goldens        the UI tests, accepting today's screens as the goldens (rewrites goldens.txt;
#                                    look at launcher/out/shots/ first)
#   launcher/build.sh publish [DIR]  the launcher for win-x64 as the install holds it (round LT: a folder, no
#                                    single-file bundle): DIR/launcher/bin/ the publish (trimmed, ReadyToRun,
#                                    reproducible: ContinuousIntegrationBuild, no debug information; SDL3.dll and
#                                    Avalonia's natives; the SDK's apphost SSX3Plus.exe), DIR/SSX3Plus.exe the root's
#                                    apphost (its app launcher\bin\SSX3Plus.dll); DIR defaults to
#                                    launcher/out/publish. SSX3PLUS_ORIGIN, when
#                                    set, is compiled in as the update source (release.sh's --service, later)
#                                    SSX3PLUS_TEST_KEYS=DIR (tests only, never a release): DIR's throwaway public
#                                    keys (release*.pub.pem, backup*.pub.pem) instead of launcher/keys/, the exe marked
#                                    a test build; SSX3PLUS_VERSION=X.Y.Z: another version than launcher/VERSION (the
#                                    self-update tests' second launcher)
#   launcher/build.sh repro [REF]    two publishes from two copies of launcher/ in two folders: byte-identical
#                                    (and identical to the publish folder REF: release.sh's, round L1c1)
#   launcher/build.sh check DIR      the publish folder holds exactly release_files.txt's ours and pin files (the
#                                    rows to add or drop are printed); both exes' resources and characteristics
#                                    (llvm-readobj from the pinned llvm-mingw)
#   launcher/build.sh standin        the Windows tests' stand-in game (tests/standin/standin.c, llvm-mingw), in
#                                    launcher/out/standin/ssx3.exe, and its console twin (i686, a console program as
#                                    the game is) in launcher/out/standin_console/ssx3.exe
#   launcher/build.sh scrub          host/plat/logfile.c's scrub on tests/scrub/scrub_vectors.txt (Linux; and the
#                                    Windows rule through llvm-mingw when WSL can run Windows programs)
#   launcher/build.sh vuln           fail on any vulnerable package, direct or transitive
#   launcher/build.sh dotnet ARGS... the pinned dotnet, as is
#
# Telemetry: DOTNET_CLI_TELEMETRY_OPTOUT and TESTINGPLATFORM_TELEMETRY_OPTOUT; AVALONIA_TELEMETRY_OPTOUT plus the
# empty AvaloniaStats target (Directory.Build.targets).
set -euo pipefail

LAUNCHER=$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)
. "$LAUNCHER/../tools/pc/env.sh"      # FORK, WS, DEPS
cd "$LAUNCHER"                         # dotnet reads global.json from the current folder up

SDK_VERSION=11.0.101                   # web/build.sh's pin; `web/build.sh sdk` fetches and checks it
SDK_DIR=$DEPS/dotnet-sdk-$SDK_VERSION
SLN=$LAUNCHER/SSX3Plus.slnx
APP=$LAUNCHER/src/SSX3Plus.Launcher/SSX3Plus.Launcher.csproj
SDL3_X64=$DEPS/SDL3/x86_64-w64-mingw32/bin/SDL3.dll
SDL3_X64_SHA256=4659d5a1e240e7d58fb92808f84afeb53395818cec62385d4796b72977a7d859   # SDL 3.4.18 (fetch_deps.sh)
LLVM=$DEPS/llvm-mingw/bin
# The shipped files of a publish (DESIGN.md 2.6, 3.1; round LT: the folder's): release_files.txt's ours and pin rows,
# nothing else, no .pdb.
shipped() { grep -v '^#' "$LAUNCHER/release_files.txt" | awk -F'\t' '$2 == "ours" || $2 == "pin" { print $1 }' | sort; }

export DOTNET_CLI_TELEMETRY_OPTOUT=1 DOTNET_NOLOGO=1 DOTNET_SKIP_FIRST_TIME_EXPERIENCE=1
export TESTINGPLATFORM_TELEMETRY_OPTOUT=1 AVALONIA_TELEMETRY_OPTOUT=1 DOTNET_GENERATE_ASPNET_CERTIFICATE=false

use_sdk() {
    [ -x "$SDK_DIR/dotnet" ] || { echo "build: .NET SDK $SDK_VERSION missing (web/build.sh sdk)" >&2; exit 1; }
    export DOTNET_ROOT=$SDK_DIR PATH=$SDK_DIR:$PATH
}

sdl3() {
    [ -f "$SDL3_X64" ] || { echo "build: $SDL3_X64 missing (tools/pc/fetch_deps.sh)" >&2; exit 1; }
    echo "$SDL3_X64_SHA256  $SDL3_X64" | sha256sum -c --status \
        || { echo "build: SDL3.dll's sha256 differs" >&2; exit 1; }
}

locked() {
    local log
    log=$(dotnet restore "$1" --locked-mode "${@:2}" 2>&1) && return 0
    echo "$log" >&2
    echo "build: the locked restore failed (after a package change: build.sh restore, then commit the lock files)" >&2
    return 1
}

# publish DIR [SRC]: SRC is a copy of launcher/ (repro); the output is only the shipped files: DIR/launcher/bin/ the
# publish, DIR/SSX3Plus.exe the root's apphost (SSX3Plus.Launcher.csproj's SSX3PlusRootAppHost).
publish() {
    local out=$1 src=${2:-$LAUNCHER} obj
    sdl3
    rm -rf -- "${out:?}"
    locked "$src/src/SSX3Plus.Launcher/SSX3Plus.Launcher.csproj"
    dotnet publish "$src/src/SSX3Plus.Launcher/SSX3Plus.Launcher.csproj" -c Release -r win-x64 --self-contained true \
        --no-restore \
        -p:ContinuousIntegrationBuild=true -p:DebugType=none -p:DebugSymbols=false \
        -p:SSX3_SDL3_X64="$SDL3_X64" -p:SSX3PlusOrigin="${SSX3PLUS_ORIGIN:-}" \
        ${SSX3PLUS_TEST_KEYS:+-p:SSX3PlusKeysDir="$SSX3PLUS_TEST_KEYS/"} ${SSX3PLUS_VERSION:+-p:SSX3PlusVersion="$SSX3PLUS_VERSION"} \
        -p:SSX3PlusRootExe="$out/SSX3Plus.exe" -o "$out/launcher/bin" -v:q -nologo
    [ -f "$out/SSX3Plus.exe" ] || { echo "publish: no root SSX3Plus.exe (SSX3PlusRootAppHost)" >&2; exit 1; }
    echo "publish: $out"
}

check() {
    local dir=$1 got want
    got=$(cd "$dir" && find . -type f | sed 's|^\./||' | sort)
    want=$(shipped)
    if [ "$got" != "$want" ]; then
        echo "check: the publish folder differs from release_files.txt's ours and pin rows:" >&2
        comm -13 <(echo "$want") <(echo "$got") | sed 's/^/  not listed (add its row): /' >&2
        comm -23 <(echo "$want") <(echo "$got") | sed 's/^/  not published (drop its row): /' >&2
        exit 1
    fi
    echo "check: files: $(echo "$got" | wc -l) (release_files.txt's ours and pin rows)," \
        "$(du -sb "$dir" | cut -f1) bytes"
    (cd "$dir" && for f in SSX3Plus.exe launcher/bin/SSX3Plus.exe launcher/bin/SSX3Plus.dll; do
        printf '  %-28s %10d  %s\n' "$f" "$(stat -c %s "$f")" "$(sha256sum "$f" | cut -c1-16)"; done)
    local ro=$LLVM/llvm-readobj exe
    for exe in "$dir/SSX3Plus.exe" "$dir/launcher/bin/SSX3Plus.exe"; do
        "$ro" --file-headers "$exe" \
            | grep -E 'Characteristics|DLLCharacteristics|IMAGE_DLL_CHARACTERISTICS|IMAGE_FILE' > "$dir.headers.txt" || true
        for c in IMAGE_DLL_CHARACTERISTICS_DYNAMIC_BASE IMAGE_DLL_CHARACTERISTICS_HIGH_ENTROPY_VA \
                 IMAGE_DLL_CHARACTERISTICS_NX_COMPAT IMAGE_DLL_CHARACTERISTICS_GUARD_CF; do
            grep -q "$c" "$dir.headers.txt" || { echo "check: $exe: $c missing" >&2; exit 1; }
        done
    done
    echo "check: ASLR, high-entropy addresses, DEP and CFG on (both apphosts)"
    exe=$dir/SSX3Plus.exe
    ! cmp -s "$exe" "$dir/launcher/bin/SSX3Plus.exe" && grep -qaF 'launcher\bin\SSX3Plus.dll' "$exe" \
        || { echo "check: the root exe's app path isn't launcher\bin\SSX3Plus.dll" >&2; exit 1; }
    echo "check: the root exe's app: launcher\bin\SSX3Plus.dll"
    "$ro" --coff-resources "$exe" > "$dir.resources.txt"
    for r in 'Type: ICON' 'Type: GROUP_ICON' 'Type: VERSION' 'Type: MANIFEST'; do
        grep -q "$r" "$dir.resources.txt" || { echo "check: resource $r missing" >&2; exit 1; }
    done
    echo "check: resources: icons, the icon group, the version, the manifest"
    # The exe's own resource section (tools/peinfo.py)
    python3 -I "$LAUNCHER/tools/peinfo.py" "$exe" > "$dir.version.txt"
    for want in 'ProductName: SSX3+' 'FileDescription: SSX3+ Launcher' "ProductVersion: ${SSX3PLUS_VERSION:-$(cat "$LAUNCHER/VERSION")}" \
                'Icons: 16 24 32 48 64 256'; do
        grep -qx "$want" "$dir.version.txt" || { echo "check: the resources lack '$want'" >&2; exit 1; }
    done
    grep -E '^(ProductName|FileDescription|ProductVersion|CompanyName|Icons):' "$dir.version.txt" | sed 's/^/  /'
    grep -q 'level="asInvoker"' "$dir.version.txt" && grep -q 'PerMonitorV2' "$dir.version.txt" \
        && grep -q '8e0f7a12-bfb3-4fe8-b9a5-48fd50a15a9a' "$dir.version.txt" \
        || { echo "check: the manifest is not ours" >&2; exit 1; }
    echo "check: manifest: asInvoker, Windows 10 and 11, PerMonitorV2"
}

# Avalonia's headless UI tests need one thread per process: the two test projects run one after the other.
run_tests() {
    use_sdk
    locked "$SLN"
    dotnet build "$SLN" -c Release --no-restore -v:q -nologo
    dotnet test --project "$LAUNCHER/tests/SSX3Plus.Tests" -c Release --no-build
    SSX3PLUS_SHOTS=${SSX3PLUS_SHOTS:-$LAUNCHER/out/shots} \
        dotnet test --project "$LAUNCHER/tests/SSX3Plus.UiTests" -c Release --no-build
}

cmd=${1:-build}; shift || true
case $cmd in
    dotnet) use_sdk; exec dotnet "$@" ;;
    restore) use_sdk; dotnet restore "$SLN" --force-evaluate ;;
    build) use_sdk; locked "$SLN"; dotnet build "$SLN" -c Release --no-restore ;;
    test) run_tests ;;
    goldens) SSX3PLUS_ACCEPT_GOLDENS="$LAUNCHER/tests/SSX3Plus.UiTests/goldens.txt" run_tests ;;
    publish) use_sdk; out=$(realpath -m "${1:-$LAUNCHER/out/publish}"); publish "$out"; check "$out" ;;
    check) check "$(realpath "$1")" ;;
    repro)
        use_sdk
        ref=${1:+$(realpath "$1")}
        tmp=$(mktemp -d "${TMPDIR:-/tmp}/ssx3plus-repro.XXXXXX")
        for n in a b; do
            # different folders and different depths: no build path may leak. launcher/ as tracked, with the brand
            # it takes from the fork (tools/pc/brand/ and win_icon.py), in the same layout
            mkdir -p "$tmp/$n/x$n/launcher" "$tmp/$n/x$n/tools/pc"
            (cd "$LAUNCHER" && git ls-files -co --exclude-standard . | tar -cf - -T -) \
                | tar -xf - -C "$tmp/$n/x$n/launcher"
            cp -r "$LAUNCHER/../tools/pc/brand" "$LAUNCHER/../tools/pc/win_icon.py" "$tmp/$n/x$n/tools/pc/"
            publish "$tmp/$n/out" "$tmp/$n/x$n/launcher"
        done
        if [ -n "$ref" ] && ! diff -r "$tmp/a/out" "$ref" >/dev/null; then
            echo "repro: FAIL: the two folders' publish differs from $ref ($tmp)" >&2; exit 1
        fi
        if diff -r "$tmp/a/out" "$tmp/b/out" >/dev/null; then
            echo "repro: byte-identical, $(find "$tmp/a/out" -type f | wc -l) files" \
                "($(cd "$tmp/a/out" && sha256sum launcher/bin/SSX3Plus.dll | cut -c1-16) SSX3Plus.dll)${ref:+," \
                "and identical to $ref}"
            rm -rf -- "${tmp:?}"
        else
            echo "repro: FAIL: the publishes differ ($tmp; the differing files below)" >&2
            diff -rq "$tmp/a/out" "$tmp/b/out" | head -20 >&2; exit 1
        fi
        ;;
    standin)
        mkdir -p "$LAUNCHER/out/standin"
        "$LLVM/x86_64-w64-mingw32-clang" -O2 -Wall -Werror -municode -mwindows -static \
            -o "$LAUNCHER/out/standin/ssx3.exe" "$LAUNCHER/tests/standin/standin.c"
        echo "standin: $LAUNCHER/out/standin/ssx3.exe"
        # round L1f: the console twin (i686 and a console program, as ssx3.exe is)
        mkdir -p "$LAUNCHER/out/standin_console"
        "$LLVM/i686-w64-mingw32-clang" -O2 -Wall -Werror -municode -mconsole -static -DSTANDIN_CONSOLE \
            -o "$LAUNCHER/out/standin_console/ssx3.exe" "$LAUNCHER/tests/standin/standin.c"
        echo "standin: $LAUNCHER/out/standin_console/ssx3.exe (a console program)"
        ;;
    scrub)
        out=$LAUNCHER/out/scrub; mkdir -p "$out"
        # logfile.c as the game compiles it (its own warnings are the game's checks' business: -w here)
        cc -O1 -w -pthread -c -o "$out/logfile.o" "$FORK/host/plat/logfile.c"
        cc -O1 -Wall -Werror -pthread -I"$FORK/host/plat" -o "$out/scrub_check" \
            "$LAUNCHER/tests/scrub/scrub_check.c" "$out/logfile.o"
        "$out/scrub_check" "$LAUNCHER/tests/scrub/scrub_vectors.txt" linux
        "$LLVM/x86_64-w64-mingw32-clang" -O1 -w -c -o "$out/logfile.obj" "$FORK/host/plat/logfile.c"
        "$LLVM/x86_64-w64-mingw32-clang" -O1 -Wall -Werror -I"$FORK/host/plat" -o "$out/scrub_check.exe" \
            "$LAUNCHER/tests/scrub/scrub_check.c" "$out/logfile.obj" -static -lpthread
        if [ -e /proc/sys/fs/binfmt_misc/WSLInterop ]; then
            win=$(cd /tmp && cmd.exe /c echo %TEMP% 2>/dev/null | tr -d '\r'); wdir=$(wslpath "$win")/ssx3plus-scrub-$$
            mkdir -p "$wdir" && cp "$out/scrub_check.exe" "$LAUNCHER/tests/scrub/scrub_vectors.txt" "$wdir/"
            rc=0; (cd "$wdir" && ./scrub_check.exe scrub_vectors.txt windows) || rc=$?
            rm -rf -- "${wdir:?}"; [ $rc -eq 0 ] || exit $rc
        else
            echo "scrub: the Windows rule not run (no WSL interop)"
        fi
        ;;
    vuln)
        use_sdk
        res=$(dotnet list "$SLN" package --vulnerable --include-transitive 2>&1); echo "$res"
        if grep -q 'has the following vulnerable packages' <<<"$res"; then echo "vuln: FAIL" >&2; exit 1; fi
        echo "vuln: none"
        ;;
    *) sed -n '2,/^set -euo/p' "$0" | grep '^#' >&2; exit 2 ;;
esac
