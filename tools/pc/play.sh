#!/bin/bash
# Builds the PC port's Windows .exe (port milestones P1-P5) and launches it in a window on the Windows desktop.
#
#   SSX3_ISO=/mnt/c/.../SSX\ 3\ \(USA\).iso tools/pc/play.sh          # build (if needed) and run
#   SSX3_ISO=... tools/pc/play.sh --build-only                        # build, and write play/dev/ssx3.bat
#   SSX3_ISO=... tools/pc/play.sh --rebuild [--build-only]            # rebuild from scratch
#   SSX3_ISO=... tools/pc/play.sh --opt 0 [...]                       # (or SSX3_OPT=0) the unoptimised build
#
# The default is the optimised build (2026-12-05, round O2B's evidence: 13 routes, sessions, sync tests and cross-OS
# runs identical to -O0; docs/port/O2.md section 8): the pinned LLVM at -O2 (host_build.py --opt 2) in
# play/dev/.build/o2. --opt 0 / SSX3_OPT=0 builds -O0 with the system clang in play/dev/.build/o0: either is one flag
# away and neither rebuilds
# the other. The launchers start the build made last (an -O2 exe's name says so:
# ssx3_host-<version>-<fork>-O2-<sha1>.exe, the version from tools/pc/VERSION: round VS). The game shows its version
# in the bottom-right corner (tools/pc/README.md "Versions": a play build's is "ALPHA 0.2.0 dev (<fork>[+local])").
#
# Everything lands in play/dev/ (tools/pc/env.sh PLAY; gitignored): the .exe and its data are built from your own
# disc's ELF (CLAUDE.md hard rule 1), so they never go into git. Round PF (2026-12-08) keeps the folder plain:
#   ssx3.bat            the game (Windows Explorer: \\wsl.localhost\<distro>\<path to play>\dev\ssx3.bat)
#   ssx3_hub.bat        online on this PC (the stand-in hub); ssx3_hub_host.bat: with your second PC too
#   ssx3_host-*.exe     the newest build, with SDL3.dll, the DLSS helper, prompts\, licenses\, online\ (the hub's)
#   tests\              test launchers: ssx3_race.bat (the debug front end, where Start launches a race),
#                       ssx3_record.bat (the input recorder), ssx3_online.bat (a scripted rider online:
#                       notes/online/PLAYTEST.md), ssx3_track.bat / ssx3_tracks.bat (Track Packs' worlds by hand)
#   second_pc\          what tools/online/cross_pc.sh stage-hub sends to the second PC (ssx3_hub_join.bat, solo)
#   old\                the previous builds (crash dumps beside theirs symbolize there)
#   .build\             the build trees (o2, o0)
# A controller (Xbox / PlayStation / Switch) or the keyboard works; docs/port/INPUT.md has the mapping. Closing the
# window quits.
set -euo pipefail
. "$(dirname "$0")/env.sh"      # FORK, WS, DEPS, HARNESS, iso_path (tools/pc/env.sh)
: "${SSX3_ISO:?set SSX3_ISO to your SSX 3 (USA) disc image (a /mnt/c/... path)}"
[ -f "$SSX3_ISO" ] || { echo "SSX3_ISO: no such file: $SSX3_ISO" >&2; exit 1; }

usage() { echo "usage: SSX3_ISO=... [SSX3_OPT=0|2] $0 [--build-only] [--rebuild] [--opt 0|2]" >&2; exit 1; }
mode=run rebuild="" opt=${SSX3_OPT:-2}
while [ $# -gt 0 ]; do
    case "$1" in
        --build-only) mode=build ;;
        --rebuild) rebuild=1 ;;
        --opt) [ $# -ge 2 ] || usage; opt=$2; shift ;;
        --opt=*) opt=${1#--opt=} ;;
        *) usage ;;
    esac
    shift
done
case "$opt" in 0) BUILD=$PLAY/.build/o0; tag="" ;; 2) BUILD=$PLAY/.build/o2; tag="-O2" ;; *) usage ;; esac
[ -n "$rebuild" ] && rm -rf "$BUILD"

mkdir -p "$PLAY"
"$FORK/tools/pc/fetch_deps.sh" --check > /dev/null 2>&1 || "$FORK/tools/pc/fetch_deps.sh"
args=(--out "$BUILD" --rev HEAD --jobs "$(nproc)" --target win32 --opt "$opt")
# drafts and the host data are made only by a full build (which writes drafts.tsv; a host-only build doesn't): the
# fork's host/drafts changed since then makes the host-only build refuse ("rebuild fully", below); gen_hostdata.py
# edited since the last full build means a full rebuild
if [ -f "$BUILD/drafts.tsv" ] && [ -n "$(find "$FORK/tools/pc/gen_hostdata.py" \
        -newer "$BUILD/drafts.tsv" -type f -print -quit 2>/dev/null)" ]; then
    echo "the host data generator changed since the last full build: rebuilding fully"
    rm -rf "$BUILD"
fi
# builds into $BUILD: host-only when a full build exists; prints the log's tail and fails on an error
build() {
    local a=("${args[@]}")
    [ -f "$BUILD/state.json" ] && a+=(--host-only)
    echo "building (log: $BUILD/play_build.log) ..."
    mkdir -p "$BUILD"
    python3 "$FORK/tools/pc/host_build.py" "${a[@]}" > "$BUILD/play_build.log" 2>&1 || { tail -5 "$BUILD/play_build.log"
        return 1; }
}
# a host-only build refuses (non-zero) when the fork's src/ include/ config/ or host/drafts moved since the full
# build: rebuild fully, once
if ! build; then
    grep -q "rebuild fully" "$BUILD/play_build.log" || exit 1
    echo "the fork's sources changed since the last full build: rebuilding fully"
    rm -rf "$BUILD"
    build
fi
grep -q "win32 link OK" "$BUILD/play_build.log" || { grep -E "FAIL|error" "$BUILD/play_build.log" | head -3; exit 1; }
# copy, then rename into place: a copy already running from play/ keeps its old file
for f in SDL3.dll; do
    cp "$BUILD/$f" "$PLAY/.$f.new" && mv -f "$PLAY/.$f.new" "$PLAY/$f"
done
rm -f "$PLAY/ssx3_host.exe"                     # round PF: only the named build (below), never a second copy
# round D2 (docs/port/AA.md): the DLSS helper and NVIDIA's DLL when built (the DLSS SDK fetched), and the licences
for f in ssx3_dlss.exe nvngx_dlss.dll; do
    if [ -f "$BUILD/$f" ]; then
        cp "$BUILD/$f" "$PLAY/.$f.new" && mv -f "$PLAY/.$f.new" "$PLAY/$f"
    else
        rm -f "$PLAY/$f"
    fi
done
if [ -d "$BUILD/licenses" ]; then
    rm -rf "$PLAY/.licenses.new" && cp -r "$BUILD/licenses" "$PLAY/.licenses.new" \
        && rm -rf "$PLAY/licenses" && mv "$PLAY/.licenses.new" "$PLAY/licenses"
fi
if [ -d "$BUILD/prompts" ]; then                # round K1: the button prompt atlases beside the .exe
    rm -rf "$PLAY/.prompts.new" && cp -r "$BUILD/prompts" "$PLAY/.prompts.new" \
        && rm -rf "$PLAY/prompts" && mv "$PLAY/.prompts.new" "$PLAY/prompts"
fi

# Each build also gets its own file name, and the launchers start that one. Windows caches a program's image by its
# path on the \\wsl.localhost share: after a rebuild replaced ssx3_host.exe, a start from WSL ran a stale mix of old
# and new pages and crashed in the CRT start-up (0xC0000005 before main, 2026-12-04); the same bytes under a new name
# ran. A new name per build never meets a stale image, and the last few builds stay for symbolizing crash logs.
# (the version, the fork commit and the first 6 hex digits of the file's sha1: a rebuild of the same commit with other
# bytes still gets a new name)
ver=$(grep -v '^#' "$FORK/tools/pc/VERSION" | sed -n '/[^[:space:]]/{s/[[:space:]]//g;p;q}')
rev=$(git -C "$FORK" rev-parse --short=8 HEAD)
sum=$(sha1sum "$BUILD/ssx3_host.exe" | cut -c1-6)
exe="ssx3_host-$ver-$rev$tag-$sum.exe"
cp "$BUILD/ssx3_host.exe" "$PLAY/.$exe.new" && mv -f "$PLAY/.$exe.new" "$PLAY/$exe"
# Round PF: only the newest build stays beside the launchers; the previous ones move into old\ with their crashes
# (round C2's crash handler writes <exe name>.crash-<date>-<time>.dmp and .txt next to the .exe, and only that .exe
# symbolizes them: docs/port/MODES.md). A running one can be moved: Windows keeps its file open. old\ keeps the 3
# newest builds and every build with a crash beside it; the 8 newest crashes are kept.
mkdir -p "$PLAY/old"
for old in "$PLAY"/ssx3_host-*.exe; do
    [ -f "$old" ] && [ "${old##*/}" != "$exe" ] || continue
    mv -f "$old" "$PLAY/old/"
    for c in "${old%.exe}".crash-*; do [ -f "$c" ] && mv -f "$c" "$PLAY/old/"; done
done
{ ls -t "$PLAY"/ssx3_host-*.crash-*.dmp "$PLAY"/old/ssx3_host-*.crash-*.dmp 2> /dev/null || true; } | tail -n +9 |
    while read -r old; do rm -f "$old" "${old%.dmp}.txt"; done
ls -t "$PLAY"/old/ssx3_host-*.exe 2> /dev/null | tail -n +4 | while read -r old; do
    compgen -G "${old%.exe}.crash-*.dmp" > /dev/null || rm -f "$old"
done

# Windows launcher: pushd maps the UNC folder to a drive letter so the .exe finds SDL3.dll next to it. The .exe is
# called by its full path (%~dp0): cmd with NoDefaultCurrentDirectoryInExePath set runs nothing by bare name
iso_win=$(wslpath -w "$SSX3_ISO")
# launcher NAME LOG [SET...]: each start keeps the previous run's log (a crash report survives a relaunch: LOG ->
# LOG without .log + .prev.log). Round N1F: the game writes its log on this PC's own disk (%TEMP%\ssx3_play) and the
# .bat copies it here when the game ends, whatever the end (the race's, the window closed, a crash: cmd runs the next
# line in every case). A write to the \\wsl.localhost share takes 40-120 ms and every log line is one, so periodic
# lines (pc/net/rollback's cost summary every 600 frames, SSX3_PERF_LOG's) stalled the game 0.1-0.5 s each time.
# A log left in %TEMP% (the console window closed before the copy) becomes LOG's .prev.log at the next start.
launcher() {
    local name=$1 log=$2 prev=${2%.log}.prev.log; shift 2
    {
        printf '@echo off\r\npushd "%%~dp0"\r\nset "SSX3_ISO=%s"\r\n' "$iso_win"
        for v in "$@"; do printf 'set "%s"\r\n' "$v"; done
        printf 'set "LOGTMP=%%TEMP%%\\ssx3_play"\r\nif not exist "%%LOGTMP%%" mkdir "%%LOGTMP%%"\r\n'
        printf 'if exist "%%LOGTMP%%\\%s" (move /y "%%LOGTMP%%\\%s" %s > nul) ' "$log" "$log" "$prev"
        printf 'else if exist %s move /y %s %s > nul\r\n' "$log" "$log" "$prev"
        printf '"%%~dp0%s" 2> "%%LOGTMP%%\\%s"\r\n' "$exe" "$log"
        printf 'copy /y "%%LOGTMP%%\\%s" %s > nul && del "%%LOGTMP%%\\%s"\r\npopd\r\n' "$log" "$log" "$log"
    } > "$PLAY/$name"
}
launcher ssx3.bat ssx3.log
# a second launcher straight into a race: the game's debug front end (SSX3_DEBUGFE; Start launches its Free Ride)
launcher ssx3_race.bat ssx3_race.log SSX3_DEBUGFE=1
# round N0d: the game with the per-tick input recorder on (a file per race in %APPDATA%\SSX3\input_records;
# docs/online/INPUT_STATS.md says what to play and how the statistics are made)
launcher ssx3_record.bat ssx3_record.log SSX3_INPUT_RECORD=1
# Round T1A (track import T1; docs/tracks/COMPILER.md "Try it"): ssx3_track.bat is ssx3.bat with SSX Tricky's
# Garibaldi in the virtual location 22. Pick Snow Jam in the front end (Free Ride first, Race too) and the game loads
# the compiled world instead (pc/tracks/devtrack.cpp: SSX3_DEV_TRACK; the file overlay serves SSX3_MOUNTS). With
# SSX3_TRICKY_ISO set to your SSX Tricky (USA) image (a /mnt/c/... path, as SSX3_ISO), --build-only converts it
# (tools/tracks: the Tricky importer, then the compiler) into builds/x/tracks/gari/ (gitignored: game data from your
# disc, hard rule 1) when the world is missing or older than the converter. Without it, a world already there is
# used, and otherwise ssx3_track.bat is not written.
# Round T2C: one world per event mode (COMPILER.md 7.6), TRK_GARI_F for free ride and TRK_GARI_R for race (Garibaldi's
# objects differ by mode); the game picks by the event. When the selector stops the game (no world, a bad big: it never
# falls back to retail Snow Jam) the .bat shows the log's FATAL line and waits for a key.
# Round T3A: the worlds carry the race (AI paths, the race line, the finish, reset volumes: COMPILER.md 8), so a
# Snow Jam race event (Quick Play, Race) rides Garibaldi to the results: the FE is the race launcher, no other .bat.
# Round T6A (docs/tracks/T0.md 3, COMPILER.md 10): every Tricky course world is converted into
# builds/x/tracks/<code>/ (the same rule: with SSX3_TRICKY_ISO, when missing or older than the converter), one big per
# event mode (_F free ride, _R race, _S freestyle: Showoff's objects; its events wait for T5), and ssx3_tracks.bat
# offers a menu of the converted courses (the selector takes any world by its engine name, SSX3_DEV_TRACK=TRK_<CODE>).
# ssx3_track.bat stays Garibaldi.
TRICKY_COURSES="GARI ALASKA ALOHA ELYSIUM MEGAPLE MERQUER MESA PIPE SNOW TRICK UNTRACK"
# Round FE2 (docs/tracks/FE.md): the front end's Track Packs menu lists the tracks the mounts serve, each by its JSON
# beside its worlds (<mount>/DATA/WORLDS/TRK_<CODE>.JSON, written here; gitignored with the worlds), in the order
# SSX Tricky's own menus list its courses (the list in its executable, SLUS_203.26 0x3AF8D0: Garibaldi, Snowdream,
# Elysium Alps, Mesablanca, Merqury City, Tokyo Megaplex, Aloha Ice Jam, Alaska, Untracked, Pipedream), then Trick
# Tutorial and Big Air Dome, which that list leaves out (Big Air Dome is not converted).
TRICKY_ORDER="GARI SNOW ELYSIUM MESA MERQUER MEGAPLE ALOHA ALASKA UNTRACK PIPE TRICK BIGAIR"
# track_fe_json CODE DIR: the course's JSON for the Track Packs menu (tools/pc/track_fe.py: its title, modes, map
# row; with SSX3_TRICKY_ISO set, SSX Tricky's own description and loading picture of it from your disc)
track_fe_json() {
    local code=$1 dir=$2 order=0 n=0 c
    for c in $TRICKY_ORDER; do n=$((n + 1)); [ "$c" = "$code" ] && order=$n; done
    python3 -I "$FORK/tools/pc/track_fe.py" "$dir" "$code" "$order" ${SSX3_TRICKY_ISO:+--iso "$SSX3_TRICKY_ISO"}
}
# track_world CODE: converts one course when SSX3_TRICKY_ISO is set and its worlds are missing or older than the
# converter; returns 0 when its free ride and race worlds are there
track_world() {
    local code=$1 dir tt=$FORK/tools/tracks k
    dir=$WS/builds/x/tracks/$(echo "$code" | tr 'A-Z' 'a-z')
    local name=TRK_$code w=$dir/mount/DATA/WORLDS/TRK_$code kinds="F:freeride R:race S:freestyle"
    if [ -n "${SSX3_TRICKY_ISO:-}" ] && [ -f "$tt/importers/tricky/importer.py" ] && { [ ! -f "${w}_S.BIG" ] ||
            [ -n "$(find "$tt" -name '*.py' -newer "${w}_S.BIG" -print -quit)" ]; }; then
        [ -f "$SSX3_TRICKY_ISO" ] || { echo "SSX3_TRICKY_ISO: no such file: $SSX3_TRICKY_ISO" >&2; exit 1; }
        echo "converting $code from $SSX3_TRICKY_ISO into $dir"
        rm -rf "$dir/ir" "$dir/mount" "$dir"/report*.json
        python3 -I "$tt/importers/tricky/importer.py" --iso "$SSX3_TRICKY_ISO" --world "$code" import -o "$dir/ir" \
            > /dev/null || return 1
        for k in $kinds; do
            python3 -I "$tt/compile.py" "$dir/ir" --out "$dir/mount" --name "${name}_${k%%:*}" --modes "${k#*:}" \
                --report "$dir/report_${k%%:*}.json" > /dev/null || return 1
        done
    fi
    [ -f "${w}_F.BIG" ] && [ -f "${w}_R.BIG" ] && [ -f "$dir/report_F.json" ]     # _S: only freestyle events need it
}
# the .bat's FATAL display: when the selector stops the game, show the log's FATAL line and wait for a key
track_fatal_lines() {
    printf 'findstr /c:"FATAL: " "%%~dp0%s" > nul && (echo SSX 3 stopped: & ' "$2" >> "$PLAY/$1"
    printf 'findstr /c:"FATAL: " "%%~dp0%s" & pause)\r\n' "$2" >> "$PLAY/$1"
}
# Round T7G (docs/tracks/OG.md 18, FE.md): SSX (2000)'s nine courses in Track Packs' SSX 2000 tab. With SSX3_OG_ISO
# set to your SSX (USA) image (the .bin of its .bin / .cue; default: builds/SSX (USA).bin when it is there), each
# course is converted (tools/tracks: the OG importer, then the compiler) into builds/x/tracks/og_<code>/ (gitignored)
# when missing or older than the converter: OG_<CODE>_F (free ride) always, _R (race) and _S (Slopestyle: OG's
# Showoff) where SSX (2000) itself offers that mode on the course (its track select screen's table, importer.worlds;
# round BC1: Untracked's too, a backcountry course in the port),
# and the menu's JSON / picture from your disc (track_fe.py --og). In SSX (2000)'s order: Warm Up (its first mode),
# then its track select screen's list (SLUS_200.95 0x283860).
OG_ORDER="WARMUP SNOW ELYSIUM MESA MERQUERY MEGAPLEX PIPE ALOHA UNTRACK"
[ -z "${SSX3_OG_ISO:-}" ] && [ -f "$WS/builds/SSX (USA).bin" ] && SSX3_OG_ISO="$WS/builds/SSX (USA).bin"
OG_MOUNTS=""
# og_world CODE ORDER: converts one SSX (2000) course when SSX3_OG_ISO is set and its worlds are missing or older than
# the converter, and writes its JSON; returns 0 when its free ride world and JSON are there
og_world() {
    local code=$1 order=$2 tt=$FORK/tools/tracks dir modes k
    dir=$WS/builds/x/tracks/og_$(echo "$code" | tr 'A-Z' 'a-z')
    local w=$dir/mount/DATA/WORLDS/OG_$code
    if [ -n "${SSX3_OG_ISO:-}" ] && [ -f "$tt/importers/og/importer.py" ] && { [ ! -f "${w}_F.BIG" ] ||
            [ -n "$(find "$tt" -name '*.py' -newer "${w}_F.BIG" -print -quit)" ]; }; then
        [ -f "$SSX3_OG_ISO" ] || { echo "SSX3_OG_ISO: no such file: $SSX3_OG_ISO" >&2; exit 1; }
        echo "converting SSX (2000)'s $code from $SSX3_OG_ISO into $dir"
        rm -rf "$dir/ir" "$dir/mount" "$dir"/report*.json
        python3 -I "$tt/importers/og/importer.py" --image "$SSX3_OG_ISO" --track "$code" import -o "$dir/ir" \
            > /dev/null || return 1
        modes=$(python3 -I -c 'import sys; sys.path.insert(0, sys.argv[1]); import importer
print(" ".join(importer.worlds(sys.argv[2])))' "$tt/importers/og" "$code") || return 1
        # free ride's world is required; another mode's world the compiler refuses is left out (its mode shows the
        # JSON's "unbuilt" line: Tokyo Megaplex's Slopestyle, 8 time gate passes over SSX 3's 6 checkpoints)
        for k in F:freeride R:race S:freestyle; do
            case " freeride $modes " in *" ${k#*:} "*) ;; *) continue ;; esac
            python3 -I "$tt/compile.py" "$dir/ir" --out "$dir/mount" --name "OG_${code}_${k%%:*}" --modes "${k#*:}" \
                --report "$dir/report_${k%%:*}.json" > "$dir/compile_${k%%:*}.log" 2>&1 && continue
            [ "${k%%:*}" = F ] && { tail -1 "$dir/compile_F.log"; return 1; }
            echo "SSX (2000)'s $code: no ${k#*:} world: $(tail -1 "$dir/compile_${k%%:*}.log")"
        done
    fi
    local json=$dir/mount/DATA/WORLDS/OG_$code.JSON        # written again when older than its inputs
    if [ -n "${SSX3_OG_ISO:-}" ] && [ -f "${w}_F.BIG" ] && { [ ! "$json" -nt "${w}_F.BIG" ] ||
            [ ! "$json" -nt "$FORK/tools/pc/track_fe.py" ] || [ ! "$json" -nt "$SSX3_OG_ISO" ]; }; then
        python3 -I "$FORK/tools/pc/track_fe.py" "$dir" "$code" "$order" --og "$SSX3_OG_ISO" || return 1
    fi
    [ -f "${w}_F.BIG" ] && [ -f "$json" ]
}
og_tracks() {
    local code n=0 dir
    for code in $OG_ORDER; do
        n=$((n + 1))
        og_world "$code" "$n" || continue
        dir=$WS/builds/x/tracks/og_$(echo "$code" | tr 'A-Z' 'a-z')
        OG_MOUNTS="$OG_MOUNTS${OG_MOUNTS:+;}$(wslpath -w "$dir/mount")"
    done
    [ -n "$OG_MOUNTS" ] || echo "SSX (2000)'s courses not converted: set SSX3_OG_ISO to your SSX (USA) image (.bin)"
}
og_tracks
track_launcher() {
    local code menu=() row="" title c dir n=0
    for code in $TRICKY_COURSES; do
        track_world "$code" || continue
        dir=$WS/builds/x/tracks/$(echo "$code" | tr 'A-Z' 'a-z')
        title=$(python3 -I -c 'import json, sys; print(json.load(open(sys.argv[1]))["title"])' "$dir/ir/manifest.json")
        row=$(python3 -I -c 'import json, sys; print(json.load(open(sys.argv[1]))["row"])' "$dir/report_F.json")
        menu+=("$code|$title|$(wslpath -w "$dir/mount")")
        track_fe_json "$code" "$dir" || return 1
    done
    rm -f "$PLAY/ssx3_track.bat" "$PLAY/ssx3_tracks.bat"
    # round FE2: ssx3.bat mounts every converted course, so Select Peak's Track Packs row lists them
    local all=""
    for c in "${menu[@]}"; do all="$all${all:+;}${c##*|}"; done
    all="$all${all:+${OG_MOUNTS:+;}}$OG_MOUNTS"        # round T7G: and SSX (2000)'s
    [ -n "$all" ] && launcher ssx3.bat ssx3.log "SSX3_MOUNTS=$all"
    if [ ${#menu[@]} = 0 ]; then
        echo "ssx3_track.bat / ssx3_tracks.bat not written: set SSX3_TRICKY_ISO to your SSX Tricky (USA) image"
        return 0
    fi
    if [ "${menu[0]%%|*}" = GARI ]; then
        launcher ssx3_track.bat ssx3_track.log "SSX3_MOUNTS=${menu[0]##*|}" "SSX3_DEV_TRACK=TRK_GARI" \
            "SSX3_DEV_TRACK_ROW=$row" "SSX3_DEV_TRACK_TITLE=Garibaldi"
        track_fatal_lines ssx3_track.bat ssx3_track.log
    fi
    # ssx3_tracks.bat: launcher's form with a menu between its first lines and the game (set /p; no choice.exe)
    launcher ssx3_tracks.bat ssx3_tracks.log "SSX3_DEV_TRACK_ROW=$row"
    {
        head -n 3 "$PLAY/ssx3_tracks.bat"
        printf 'echo SSX 3 with an SSX Tricky course: pick Snow Jam in the front end; its events load the course\r\n'
        for c in "${menu[@]}"; do
            n=$((n + 1))
            IFS='|' read -r code title dir <<< "$c"
            printf 'echo   %2d  %s\r\n' "$n" "$title"
        done
        printf 'set "N="\r\nset "SSX3_DEV_TRACK="\r\nset /p "N=Course number (Enter quits): "\r\n'
        n=0
        for c in "${menu[@]}"; do
            n=$((n + 1))
            IFS='|' read -r code title dir <<< "$c"
            printf 'if "%%N%%"=="%d" (set "SSX3_DEV_TRACK=TRK_%s" & ' "$n" "$code"
            printf 'set "SSX3_DEV_TRACK_TITLE=%s" & set "SSX3_MOUNTS=%s")\r\n' "$title" "$dir"
        done
        printf 'if not defined SSX3_DEV_TRACK (popd & exit /b 0)\r\n'
        tail -n +4 "$PLAY/ssx3_tracks.bat"
    } > "$PLAY/.ssx3_tracks.bat.new" && mv -f "$PLAY/.ssx3_tracks.bat.new" "$PLAY/ssx3_tracks.bat"
    track_fatal_lines ssx3_tracks.bat ssx3_tracks.log
    echo "track: $PLAY/tests/ssx3_track.bat (Garibaldi) and ssx3_tracks.bat (a menu of ${#menu[@]} Tricky courses) through" \
        "location 22: pick a Snow Jam event (COMPILER.md \"Try it\")"
}
track_launcher
# round N1D (notes/online/PLAYTEST.md): online play on one PC. ssx3_online.bat starts a hidden server and a hidden
# second client (a scripted rider: forward, a jump every 5 s) on this PC's loopback, then your game in a window; you
# race the scripted rider through the real netcode (prediction, rollback, smoothing), with a simulated latency picked
# from a menu (or `ssx3_online.bat 1..5`; 5 also cuts your link for 3 s at race tick 3,000, round N1F). Snow Jam,
# 2 humans + 4 AI. At the race's end your game shows the results and goes back to the (debug) menus (round N3D: by
# your confirm or after 30 s, SSX3_RACE_RESULTS); the server and the scripted rider stop there. Closing your window
# ends the session (SSX3_CTL). Logs in play\online\ (server.log, bot.log, client.log; the run before as *.prev.log).
# Round N3J: the riders have names (the nametags, spectating, the results): yours is the online_name setting
# (SSX3_ONLINE_NAME, else your settings.ini's; empty: your Windows user name), the scripted rider's "Partner"; the .bat
# adds them to a copy of race.txt in %TEMP% as the descriptor's "name" lines (docs/online/RACE.md section 2).
online_launcher() {
    local dir=$PLAY/online
    mkdir -p "$dir"
    # the race: N1A's 2-human Multi Play descriptor (docs/online/RACE.md section 2)
    {
        printf '# SSX 3 race descriptor (pc/net/race.cpp; docs/online/RACE.md): written by tools/pc/play.sh\n'
        printf 'ssx3race 1\nlocation 0\npath 2\nmode 0\nevent 0\ndifficulty 0\nrace_time 0\nbam 1\nhumans 2\n'
        printf 'mission 0\nai 4\nriders 6\ngates 0 1 2 3 4 5\nplayers 0 1 2 3 4 5\nseed 0x00000001\nintro 1\n'
        printf 'rider_streams 1\n'
        for s in 0 1 2 3 4 5; do
            printf 'slot %d ctrl %d char %d cheat 0 map 0 flags 0x0%d camera 0 aux 0 name %s\n' "$s" \
                "$([ $s = 1 ] && echo 1 || echo 0)" "$([ $s = 1 ] && echo 0 || echo 4)" \
                "$([ $s = 1 ] && echo 3 || echo 2)" 000000000000000000000000
        done
    } > "$dir/race.txt"
    # the second rider's pad (SSX3_NET_PAD, "tick slot k=v"): stick forward, the jump button held 30 ticks every 300
    # (slot 1 seven ticks behind slot 0; the bot uses the lines of the slot it is given)
    {
        printf '# race input (tools/pc/play.sh): forward, a jump every 300 ticks\n'
        for s in 0 1; do
            sh=$((s * 7))
            printf '%d %d 22=1\n' "$sh" "$s"
            for ((t = 270 + sh; t <= 20100; t += 300)); do
                printf '%d %d 10=1\n%d %d 10=0\n' "$t" "$s" "$((t + 30))" "$s"
            done
        done | sort -s -n -k1,1
    } > "$dir/bot_ride.txt"
    sed 's/$/\r/' > "$PLAY/ssx3_online.bat" <<EOF
@echo off
rem SSX 3 online play test on one PC (notes/online/PLAYTEST.md; written by tools/pc/play.sh). A hidden server and
rem a hidden second client (a scripted rider) run on this PC; your game joins them in a window, through the real
rem netcode. Close the game window to end: the hidden processes exit with it.
rem   ssx3_online.bat [1-5]   the network choice without the menu
setlocal
pushd "%~dp0"
if "%~1"==":role" goto role
set "SSX3_ISO=$iso_win"
set "EXE=$exe"
set "PICK=%~1"
if not "%PICK%"=="" goto picked
echo SSX 3 online play test: you race a scripted rider through the online code, all on this PC.
echo Simulated network:  1 = none   2 = 50 ms   3 = 100 ms   4 = 150 ms   (2-4: 10 ms jitter, 2%% loss)
echo                     5 = 100 ms, and your connection drops for 3 s about 50 s into the race
choice /c 12345 /n /m "Pick 1-5: "
set "PICK=%errorlevel%"
:picked
set "SIM="
if "%PICK%"=="2" set "SIM=lat=50,jit=10,loss=2"
if "%PICK%"=="3" set "SIM=lat=100,jit=10,loss=2"
if "%PICK%"=="4" set "SIM=lat=150,jit=10,loss=2"
if "%PICK%"=="5" set "SIM=lat=100,jit=10,loss=2"
set /a PORT=20000 + %RANDOM% %% 20000
if not exist online\server mkdir online\server
if not exist online\bot mkdir online\bot
rem the logs and control files live on this PC's own disk while the race runs, and the logs are copied to online\
rem when your game ends, however it ends (round N1F; ssx3.bat's note in play.sh): a write to the \\wsl.localhost share
rem takes 40-120 ms, and pc/net/rollback's lines every 600 frames stalled the games 0.35-0.5 s every 10 s. Logs left
rem in %TEMP% (the console window closed first) become the *.prev.log at the next start.
set "LOGS=%TEMP%\ssx3_online"
if not exist "%LOGS%" mkdir "%LOGS%"
del /q "%LOGS%\*.ctl" 2> nul
for %%r in (server bot client) do if exist "%LOGS%\%%r.log" (
  move /y "%LOGS%\%%r.log" online\%%r.prev.log > nul
) else if exist online\%%r.log move /y online\%%r.log online\%%r.prev.log > nul
rem round N3A (docs/online/TOKENS.md): the race is secure, as an internet server's: a fresh test key each time, in
rem %TEMP% only (never in play\ or git), a race id, and a connect token per player made by the exe's stand-ins for
rem the backend; all deleted when the race ends. A build without crypto: the LAN mode (plain UDP), said below.
del /q "%LOGS%\test.key" "%LOGS%\*.token" 2> nul
rem round N3J: the riders' names, shown by the nametags, spectating and the results: yours is the online_name setting
rem (SSX3_ONLINE_NAME, else your settings.ini's, else your Windows user name), the scripted rider's Partner; the
rem race file with them (its "name" lines) is the server's
set "NAME0=%SSX3_ONLINE_NAME%"
set "INI=%SSX3_SETTINGS%"
if not defined INI set "INI=%APPDATA%\SSX3\settings.ini"
if not defined NAME0 if exist "%INI%" call :inname "%INI%"
if not defined NAME0 set "NAME0=%USERNAME%"
copy /y online\race.txt "%LOGS%\race.txt" > nul
setlocal EnableDelayedExpansion
>> "%LOGS%\race.txt" echo name 0 !NAME0!
>> "%LOGS%\race.txt" echo name 1 Partner
endlocal
set /a RACEID=%RANDOM% * 32768 + %RANDOM% + 1
setlocal
set "SSX3_HIDDEN=1"
set "SSX3_NET_GENKEY=%LOGS%\test.key"
"%~dp0%EXE%" 2> "%LOGS%\keys.log"
set "SSX3_NET_GENKEY="
set "K=%LOGS%\test.key"
set "SRV=127.0.0.1:%PORT%"
for %%s in (0 1) do (
  set "SSX3_NET_ISSUE=key=%K%,race=%RACEID%,server=%SRV%,slot=%%s,player=%%s,expire=7200,out=%LOGS%\slot%%s.token"
  "%~dp0%EXE%" 2>> "%LOGS%\keys.log"
)
endlocal
set "MODE=secure: a fresh test key"
if not exist "%LOGS%\slot1.token" set "MODE=LAN mode, plain UDP: this build has no crypto"
echo Starting: server on port %PORT%, network "%SIM%", %MODE% (logs in %CD%\online at the end).
echo Close the game window to end.
rem the hidden processes: no window, no sound, their own settings and saves; measurements are your game's (a hash
rem file asked for gets a suffix)
setlocal
set "SSX3_HIDDEN=1"
set "SSX3_AUDIO=null"
set "SSX3_GFX=null"
set "SSX3_MOVIES=0"
set "SSX3_INTRO_MOVIES=0"
set "SSX3_PERF_TIMES="
set "SSX3_NET_SMOOTH_LOG="
if defined SSX3_STATE_HASH_FILE set "HASHFILE=%SSX3_STATE_HASH_FILE%"
set "SSX3_SERVER=127.0.0.1:%PORT%"
set "SSX3_RACE=%LOGS%\race.txt"
set "SSX3_DEDICATED=1"
set "SSX3_NET_SIM=%SIM%"
if exist "%LOGS%\slot1.token" set "SSX3_NET_KEY_FILE=%LOGS%\test.key"
set "SSX3_NET_RACE_ID=%RACEID%"
set "SSX3_CTL=%LOGS%\server.ctl"
set "SSX3_SAVE_DIR=%CD%\online\server"
set "SSX3_SETTINGS=%CD%\online\server\settings.ini"
if defined HASHFILE set "SSX3_STATE_HASH_FILE=%HASHFILE%.server"
start "" /b cmd /d /c ""%CD%\%~nx0" :role server"
set "SSX3_SERVER="
set "SSX3_RACE="
set "SSX3_DEDICATED="
set "SSX3_NET_SIM="
set "SSX3_NET_KEY_FILE="
set "SSX3_NET_RACE_ID="
set "SSX3_CONNECT=127.0.0.1:%PORT%"
set "SSX3_NET_PAD=%CD%\online\bot_ride.txt"
set "SSX3_NET_SLOT=1"
if exist "%LOGS%\slot1.token" set "SSX3_NET_TOKEN=%LOGS%\slot1.token"
set "SSX3_RACE_EXIT=1"
set "SSX3_CTL=%LOGS%\bot.ctl"
set "SSX3_SAVE_DIR=%CD%\online\bot"
set "SSX3_SETTINGS=%CD%\online\bot\settings.ini"
if defined HASHFILE set "SSX3_STATE_HASH_FILE=%HASHFILE%.bot"
start "" /b cmd /d /c ""%CD%\%~nx0" :role bot"
endlocal
rem your game: slot 0 (SSX3_NET_SLOT, round N1C; the scripted rider asks for slot 1). At the race's end it shows the
rem results, then the menus (round N3D); the rollback's defaults (lean points, a large-address-aware exe) fit
set "SSX3_CONNECT=127.0.0.1:%PORT%"
set "SSX3_NET_SLOT=0"
if exist "%LOGS%\slot0.token" set "SSX3_NET_TOKEN=%LOGS%\slot0.token"
set "SSX3_INTRO_MOVIES=0"
rem pick 5: your own link is cut for 3 s at race tick 3,000 (round N1F: the notice, the server's bot, the catch-up)
if "%PICK%"=="5" set "SSX3_NET_SIM=cut=3000,cutat=3000"
"%~dp0%EXE%" 2> "%LOGS%\client.log"
echo exit> "%LOGS%\server.ctl"
echo exit> "%LOGS%\bot.ctl"
ping -n 3 127.0.0.1 > nul
for %%r in (server bot client) do if exist "%LOGS%\%%r.log" copy /y "%LOGS%\%%r.log" online\%%r.log > nul
del /q "%LOGS%\*.log" "%LOGS%\*.ctl" "%LOGS%\test.key" "%LOGS%\*.token" "%LOGS%\race.txt" 2> nul
popd
exit /b
:role
if "%~2"=="bot" ping -n 11 127.0.0.1 > nul
"%~dp0%EXE%" 2> "%LOGS%\%~2.log"
exit /b
:inname
rem the online_name line of settings.ini %1 ("online_name = NAME"): NAME, its outer spaces dropped (none: unset)
for /f "usebackq tokens=1,* delims==" %%a in (\`findstr /b /c:"online_name" %1\`) do (
  for /f "tokens=*" %%n in ("%%b") do set "NAME0=%%n"
)
exit /b
EOF
}
online_launcher

# round H2 (docs/online/HUB.md section 14, PLAYTEST.md): the online hub against the loopback stand-in service.
# ssx3_hub.bat starts tools/online/hub_stub.py (a copy in play\online\; Windows' py launcher, Python 3) and your game
# with the hub on its http back end (online = 1, online_hub = http, through the environment: your settings.ini is
# unchanged). Online on the main menu, then Quick Match (AI riders fill the rest after 15 s) or Create Lobby; each race
# is a real race server the stub starts. `ssx3_hub.bat 2` adds a hidden partner (a scripted client named Partner that
# queues for Quick Match, rides forward with a jump every 5 s, and votes Race Again); `ssx3_hub.bat 3` adds a hidden
# partner that joins the lobby code K7M2QA (your first lobby's) and readies. Round H4: `ssx3_hub.bat 6` adds five
# hidden lobby partners (Partner1-5: each a different first pick and random gear) that join K7M2QA and ready, so
# your lobby shows six riders in their looks. Logs in play\online\hub\.
# Round H5: your game signs in with the device flow (the code is confirmed on the stub's page,
# http://127.0.0.1:47800/device, which the game opens in the browser); the stub keeps its accounts in
# %TEMP%\ssx3_hub\stub_state.json (hashes only), so the next run signs in silently. The partner keeps the test name
# (SSX3_ONLINE_NAME).
# Round XH1 (PLAYTEST.md, SESSION.md section 9.8): `ssx3_hub.bat host [2,3,6]` hosts the hub for the second PC too: the
# stub also serves this PC's Tailscale address (found at run time: the Tailscale CLI, else the Tailscale adapter's
# 100.x address) and its race servers bind that address, so both PCs reach them; your game still calls 127.0.0.1
# (its stored sign-in stays valid). The second PC runs ssx3_hub_join.bat [MAIN] (written here with this PC's Tailscale
# address as MAIN's default; tools/online/cross_pc.sh stage-hub sends it there with the exe, SDL3.dll and prompts\).
# Its settings, saves, sign-in and logs stay in its own folder.
# round H4: ssx3_hub.bat 6's five lobby partners (each its own name, save folder, first pick and random gear)
five_partners() {
    local i lists=(0.8.5.9.6.4 8.5.9.6.4.0 5.9.6.4.0.8 9.6.4.0.8.5 6.4.0.8.5.9)
    for i in 1 2 3 4 5; do
        printf 'if not exist "%%LOGS%%\\partner%d" mkdir "%%LOGS%%\\partner%d"\n' $i $i
        printf 'echo.> "%%LOGS%%\\partner%d\\ctl"\n' $i
        printf 'set "SSX3_ONLINE_NAME=Partner%d"\n' $i
        printf 'set "SSX3_SAVE_DIR=%%LOGS%%\\partner%d"\n' $i
        printf 'set "SSX3_SETTINGS=%%LOGS%%\\partner%d\\settings.ini"\n' $i
        printf 'set "SSX3_CTL=%%LOGS%%\\partner%d\\ctl"\n' $i
        printf 'set "SSX3_HUB_TEST=riders:%s,outfit:%d,join:K7M2QA,ready"\n' ${lists[$((i - 1))]} $((i * 7))
        printf 'start "" /b cmd /d /c ""%%CD%%\\%%EXE%%" 2> "%%LOGS%%\\partner%d.log""\n' $i
        printf 'ping -n 7 127.0.0.1 > nul\n'
    done
}
# round XH1: ssx3_hub.bat's host mode: this PC's Tailscale address in TSIP (or a message and the end)
hub_host_lines() {
    cat <<'EOB'
if not defined HOSTMODE goto local
set "TSIP="
set "TSEXE=%ProgramFiles%\Tailscale\tailscale.exe"
if exist "%TSEXE%" for /f "usebackq delims=" %%a in (`"%TSEXE%" ip -4`) do if not defined TSIP set "TSIP=%%a"
set "TSPS=powershell -NoProfile -ExecutionPolicy Bypass -File online\tailscale_ip.ps1"
if not defined TSIP for /f "usebackq delims=" %%a in (`%TSPS%`) do if not defined TSIP set "TSIP=%%a"
if not defined TSIP (
  echo ssx3_hub.bat host: this PC has no Tailscale address. Start Tailscale ^(signed in^), then run this again.
  pause
  exit /b 1
)
set "BIND=%TSIP%,127.0.0.1"
:local
EOB
}
# round XH1: what the second PC runs, once the service is up (or why it is not)
hub_host_banner() {
    cat <<'EOB'
if not defined HOSTMODE goto banner_done
ping -n 3 127.0.0.1 > nul
findstr /c:"cannot serve" "%LOGS%\stub.log" > nul 2> nul && (
  type "%LOGS%\stub.log"
  echo The service did not start ^(above^). Close any other ssx3_hub.bat window, then run this again.
  pause
  exit /b 1
)
echo.
echo   SSX 3 online hub, hosted for your second PC on %TSIP%:47800 ^(over Tailscale only^).
echo   On the second PC, double-click   C:\ssx3test\hub\ssx3_hub_join.bat
echo   ^(another address: ssx3_hub_join.bat %TSIP%^). If Windows asks about Python or ssx3_host and the
echo   network on either PC, choose Allow.
echo.
:banner_done
EOB
}
# round XH1: ssx3_hub_join.bat, the second PC's launcher (cross_pc.sh stage-hub copies it, as ssx3_host.exe's)
hub_join_launcher() {
    local main
    main=$("/mnt/c/Program Files/Tailscale/tailscale.exe" ip -4 2> /dev/null | tr -d '\r' | head -1 || true)
    sed 's/$/\r/' > "$PLAY/ssx3_hub_join.bat" <<EOF
@echo off
rem ssx3_hub_join.bat [MAIN[:PORT]]: the online hub on your second PC, against the service your main PC hosts over
rem Tailscale (notes/online/PLAYTEST.md; written by tools/pc/play.sh, sent here by tools/online/cross_pc.sh
rem stage-hub). On the main PC first: play\\ssx3_hub_host.bat. MAIN: its Tailscale address (default ${main:-none}).
rem This folder keeps your settings, saves and sign-in (save\\) and the logs (logs\\); iso_path.txt: the disc image.
setlocal
pushd "%~dp0"
set "MAIN=%~1"
if "%MAIN%"=="" set "MAIN=$main"
if "%MAIN%"=="" (echo Give the main PC's Tailscale address: ssx3_hub_join.bat 100.x.y.z & pause & exit /b 1)
echo %MAIN%| find ":" > nul || set "MAIN=%MAIN%:47800"
if not exist iso_path.txt (echo No iso_path.txt here: put your SSX 3 disc image's path in it. & pause & exit /b 1)
set /p SSX3_ISO=<iso_path.txt
if not exist save mkdir save
if not exist logs mkdir logs
curl.exe -s -m 5 -o nul http://%MAIN%/v1/status || (
  echo Can't reach the hub at %MAIN%. On the main PC, start play\\ssx3_hub_host.bat first, then run this again.
  pause
  exit /b 1
)
set "SSX3_ONLINE=1"
set "SSX3_ONLINE_HUB=http"
set "SSX3_ONLINE_SERVICE=%MAIN%"
set "SSX3_INTRO_MOVIES=0"
set "SSX3_SAVE_DIR=%CD%\\save"
set "SSX3_SETTINGS=%CD%\\save\\settings.ini"
set "SSX3_CRASH_DIR=%CD%\\logs"
:you
if exist logs\\client.log move /y logs\\client.log logs\\client.prev.log > nul
echo SSX 3 online hub on %MAIN%: Online on the main menu. Close the game window, then N, to end.
echo If Windows asks about ssx3_host and the network, choose Allow.
"%~dp0ssx3_host.exe" 2> logs\\client.log
choice /c YN /n /m "Start the game again (Rejoin event, if your event is still on)? [Y/N] "
if not errorlevel 2 goto you
popd
exit /b
EOF
}
# the second PC's offline launcher (2026-12-07): ssx3_hub_join.bat's folder (settings, saves, logs), without the hub
hub_solo_launcher() {
    sed 's/$/\r/' > "$PLAY/ssx3_solo.bat" <<'EOF'
@echo off
rem ssx3_solo.bat: SSX 3 offline on your second PC, without the main PC's hub (written by tools/pc/play.sh, sent
rem here by tools/online/cross_pc.sh stage-hub). It shares ssx3_hub_join.bat's folder: settings and saves in save\,
rem the log in logs\solo.log, the disc image's path in iso_path.txt.
setlocal
pushd "%~dp0"
if not exist iso_path.txt (echo No iso_path.txt here: put your SSX 3 disc image's path in it. & pause & exit /b 1)
set /p SSX3_ISO=<iso_path.txt
if not exist save mkdir save
if not exist logs mkdir logs
set "SSX3_SAVE_DIR=%CD%\save"
set "SSX3_SETTINGS=%CD%\save\settings.ini"
set "SSX3_CRASH_DIR=%CD%\logs"
if exist logs\solo.log move /y logs\solo.log logs\solo.prev.log > nul
echo SSX 3 offline. Close the game window to end.
"%~dp0ssx3_host.exe" 2> logs\solo.log
popd
exit /b
EOF
}
hub_launcher() {
    mkdir -p "$PLAY/online/hub"
    cp "$FORK/tools/online/hub_stub.py" "$PLAY/online/hub_stub.py"
    rm -rf -- "${PLAY:?}/online/ssx3hub"; cp -r "$FORK/tools/online/ssx3hub" "$PLAY/online/"
    # round HL2: the launcher's lobby preset file, as an example (copy it to online\lobby.txt to use it)
    sed 's/$/\r/' > "$PLAY/online/lobby.example.txt" <<'EOF'
# online\lobby.txt (tests; PLAYTEST.md section 33): every lobby ssx3_hub.bat / ssx3_hub_host.bat creates starts with
# these rules. Copy this file to online\lobby.txt and keep the lines you want (# starts a comment); a preset name on
# the launcher's line (ssx3_hub_host.bat 3 bigair-showoff) wins over the file. Delete lobby.txt to go back to normal.
# The keys, one per line or /-separated:
#   event    race, slopestyle, bigair, superpipe, freeride (the event's first course unless loc says)
#   loc      the course: 0-4 races, 5-7 Slopestyle, 8-10 Big Air, 11-13 Super Pipe, 14-16 Free Ride (Peak 1-3)
#   format   jam (2-6 riders) or showoff (a 1v1): Slopestyle, Big Air, Super Pipe
#   heats    1-3; score: best or total (trick events), points or time (races); contact 0 or 1
#   start    Free Ride's start point; session its timer in seconds (300, 600, 900, 1800, 0 = no limit); finish 0 or 1
# A course of another event is refused (the service's message), so is an unknown key.
event=bigair
format=showoff
heats=2
score=total
EOF
    sed 's/$/\r/' > "$PLAY/online/tailscale_ip.ps1" <<'EOF'
# tailscale_ip.ps1: this PC's Tailscale IPv4 address, when its CLI gives none (ssx3_hub.bat host; tools/pc/play.sh)
$a = Get-NetIPAddress -AddressFamily IPv4 -ErrorAction SilentlyContinue
$t = @($a | Where-Object { $_.InterfaceAlias -like 'Tailscale*' })
if (-not $t) { $t = @($a | Where-Object { $_.IPAddress -match '^100\.(6[4-9]|[7-9][0-9]|1[01][0-9]|12[0-7])\.' }) }
if ($t) { $t[0].IPAddress }
EOF
    sed 's/$/\r/' > "$PLAY/ssx3_hub.bat" <<EOF
@echo off
rem SSX 3 online hub on one PC (notes/online/PLAYTEST.md; written by tools/pc/play.sh): the stand-in service
rem (online\\hub_stub.py) and your game with the hub on. Close the game window to end: the service stops with it.
rem   ssx3_hub.bat [1-3,6]   1 just you, 2 with a Quick Match partner, 3 with a lobby partner (code K7M2QA),
rem                          6 with five lobby partners (code K7M2QA; round H4's rider scene)
rem   ssx3_hub.bat host [1-3,6]   the same, and your second PC joins over Tailscale (ssx3_hub_join.bat there)
rem   ... [PRESET]   tests (round HL2, PLAYTEST.md section 33): every lobby you create starts with PRESET's event and
rem                  rules (race, race-3heats, slopestyle, slopestyle-showoff, bigair, bigair-showoff, superpipe,
rem                  superpipe-showoff, freeride); without one, online\lobby.txt's lines when that file exists
rem                  (online\lobby.example.txt shows how). You can still change everything in the lobby.
setlocal
pushd "%~dp0"
set "SSX3_ISO=$(wslpath -w "$SSX3_ISO")"
set "EXE=$exe"
set "HOSTMODE="
set "BIND=127.0.0.1"
if /i "%~1"=="host" set "HOSTMODE=1"
if defined HOSTMODE shift
$(hub_host_lines)
set "PICK="
for %%p in (1 2 3 6) do if "%~1"=="%%p" set "PICK=%%p"
if defined PICK (set "PRESET=%~2") else (set "PRESET=%~1")
if not defined PICK set "PICK=1"
set "PRESETARG="
if exist "online\lobby.txt" set "PRESETARG=--preset @online\lobby.txt"
if not "%PRESET%"=="" set "PRESETARG=--preset %PRESET%"
where py > nul 2> nul || (echo ssx3_hub.bat needs Python 3 and its py launcher ^(python.org^). & pause & exit /b 1)
set "LOGS=%TEMP%\\ssx3_hub"
if not exist "%LOGS%" mkdir "%LOGS%"
if not exist "%LOGS%\\partner" mkdir "%LOGS%\\partner"
rem round H5B: an earlier start's service (its window still at the question below) holds its log and port 47800: stop it
if exist "%LOGS%\\stub.log" move /y "%LOGS%\\stub.log" online\\hub\\stub.prev.log > nul 2> nul
if exist "%LOGS%\\stub.log" (
  echo An earlier ssx3_hub.bat's service is still running: stopping it and its partners. Close that window.
  echo exit> "%LOGS%\\stub.ctl"
  echo exit> "%LOGS%\\partner\\ctl"
  for %%i in (1 2 3 4 5) do if exist "%LOGS%\\partner%%i\\ctl" echo exit> "%LOGS%\\partner%%i\\ctl"
  ping -n 6 127.0.0.1 > nul
)
echo.> "%LOGS%\\stub.ctl"
echo.> "%LOGS%\\partner\\ctl"
set "HUBLOGS=stub client partner partner1 partner2 partner3 partner4 partner5"
for %%r in (%HUBLOGS%) do if exist "%LOGS%\\%%r.log" move /y "%LOGS%\\%%r.log" online\\hub\\%%r.prev.log > nul
if exist "%LOGS%\\stub.log" echo The service's log is still in use: close the other ssx3_hub.bat window first.
if exist "%LOGS%\\stub.log" (pause & exit /b 1)
start "" /b py -3 online\\hub_stub.py --exe "%CD%\\%EXE%" --bind %BIND% --port 47800 --ai-fill 15 --code K7M2QA --ctl "%LOGS%\\stub.ctl" --runs "%LOGS%\\runs" --state "%LOGS%\\stub_state.json" %PRESETARG% > "%LOGS%\\stub.log" 2>&1
if not defined PRESETARG goto preset_done
ping -n 3 127.0.0.1 > nul
findstr /c:"error: --preset" "%LOGS%\\stub.log" > nul 2> nul || goto preset_ok
type "%LOGS%\\stub.log"
echo Fix the lobby preset ^(PLAYTEST.md section 33^), then run this again.
pause
exit /b 1
:preset_ok
echo Lobby preset: %PRESETARG:--preset =% ^(each lobby you create starts with it; change anything in the lobby^)
:preset_done
set "SSX3_ONLINE=1"
set "SSX3_ONLINE_HUB=http"
set "SSX3_ONLINE_SERVICE=127.0.0.1:47800"
set "SSX3_INTRO_MOVIES=0"
$(hub_host_banner)
if "%PICK%"=="1" goto you
setlocal
set "SSX3_HIDDEN=1"
set "SSX3_AUDIO=null"
set "SSX3_GFX=null"
set "SSX3_MOVIES=0"
set "SSX3_ONLINE_NAME=Partner"
set "SSX3_SAVE_DIR=%LOGS%\\partner"
set "SSX3_SETTINGS=%LOGS%\\partner\\settings.ini"
set "SSX3_CTL=%LOGS%\\partner\\ctl"
set "SSX3_NET_PAD=%CD%\\online\\bot_ride.txt"
set "SSX3_RACE_RESULTS=10"
set "SSX3_PAD_SCRIPT=900-+6:start,+300-+6:up,+60-+6:cross"
if "%PICK%"=="2" set "SSX3_HUB_TEST=quick,again"
if "%PICK%"=="3" set "SSX3_HUB_TEST=join:K7M2QA,ready"
if "%PICK%"=="6" goto five
start "" /b cmd /d /c ""%CD%\\%EXE%" 2> "%LOGS%\\partner.log""
endlocal
goto you
:five
$(five_partners)
endlocal
:you
echo SSX 3 online hub: Online on the main menu. Close the game window, then N, to end.
"%~dp0%EXE%" 2> "%LOGS%\\client.log"
rem round H3: the service and the partner stay up, so a closed game can come back and Rejoin its race
choice /c YN /n /m "Start the game again (Rejoin event, if your event is still on)? [Y/N] "
if not errorlevel 2 (copy /y "%LOGS%\\client.log" online\\hub\\client.before.log > nul & goto you)
echo exit> "%LOGS%\\partner\\ctl"
for %%i in (1 2 3 4 5) do if exist "%LOGS%\\partner%%i\\ctl" echo exit> "%LOGS%\\partner%%i\\ctl"
echo exit> "%LOGS%\\stub.ctl"
ping -n 4 127.0.0.1 > nul
for %%r in (%HUBLOGS%) do if exist "%LOGS%\\%%r.log" copy /y "%LOGS%\\%%r.log" online\\hub\\%%r.log > nul
popd
exit /b
EOF
}
hub_launcher
hub_join_launcher
hub_solo_launcher
# round XH1: a double-click starts the host mode
printf '@echo off\r\nrem %s\r\ncall "%%~dp0ssx3_hub.bat" host %%*\r\n' \
    'ssx3_hub_host.bat [1-3,6]: ssx3_hub.bat host (the hub for your second PC too; PLAYTEST.md)' \
    > "$PLAY/ssx3_hub_host.bat"
# Round PF (2026-12-08): the user's folder stays plain (the header's list). The test launchers go into tests\, each
# pointed one folder up (its %~dp0 becomes %~dp0..\: the exe, online\ and its log stay beside ssx3.bat); the second
# PC's into second_pc\ as they are (cross_pc.sh stage-hub sends them; there they sit beside their exe).
mkdir -p "$PLAY/tests" "$PLAY/second_pc"
for b in ssx3_race.bat ssx3_record.bat ssx3_online.bat ssx3_track.bat ssx3_tracks.bat; do
    rm -f "$PLAY/tests/$b"
    if [ -f "$PLAY/$b" ]; then
        sed 's/%~dp0/%~dp0..\\/g' "$PLAY/$b" > "$PLAY/tests/$b" && rm -f "$PLAY/$b"
    fi
done
for b in ssx3_hub_join.bat ssx3_solo.bat; do
    rm -f "$PLAY/second_pc/$b"
    [ ! -f "$PLAY/$b" ] || mv -f "$PLAY/$b" "$PLAY/second_pc/$b"
done
sed 's/$/\r/' > "$PLAY/README.txt" <<EOF
SSX 3 PC - your dev build ($ver, fork $rev; written by tools/pc/play.sh)

  ssx3.bat            play (offline; online too when settings.ini has online = 1: the stand-in hub)
  ssx3_hub.bat        online on this PC, against the stand-in hub (ssx3_hub.bat 2 or 3: with a scripted partner)
  ssx3_hub_host.bat   online with your second PC (it runs second_pc\ssx3_hub_join.bat, sent by cross_pc.sh)

  $exe   the build those start; the version shows in the game's bottom-right corner
  tests\              test launchers (a race from the debug front end, the input recorder, ...): when asked
  second_pc\          the second PC's launchers
  old\                previous builds, kept for crash reports
  .build\             the build trees: never needed by hand
EOF
echo "built: $PLAY/$exe (launchers: $PLAY/ssx3.bat; $PLAY/ssx3_hub.bat (online on this PC) and ssx3_hub_host.bat"\
     "(with your second PC); test launchers in tests\\, the second PC's in second_pc\\; $PLAY/README.txt)"
[ "$mode" = build ] && exit 0

cd "$PLAY"
echo "running (stderr: $PLAY/ssx3.log); close the window to quit"
SSX3_ISO="$SSX3_ISO" WSLENV=SSX3_ISO/p "./$exe" 2> ssx3.log
