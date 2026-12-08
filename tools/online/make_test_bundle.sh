#!/bin/bash
# make_test_bundle.sh: the cross-PC determinism test kit (online N0b, docs/online/DETERMINISM.md).
#
#   tools/online/make_test_bundle.sh [--build DIR]     # DIR: a host_build.py --target win32 output (default play/dev/.build/o0)
#   tools/online/make_test_bundle.sh --opt 2           # (or SSX3_OPT=2) the -O2 build: play/dev/.build/o2 (play.sh --opt 2)
#
# Writes play/testbundle-<fork commit>[-O2]-<exe sha1, 6>/ (play/ is gitignored; -O2 when the build is: its
# state.json): the Windows exe, SDL3.dll, the button
# prompts, the licences (no DLSS files), the scripted route (the classic gate's pad script: tools/.harness/flat/
# s0c_*_race_ara1.txt, the Snow Jam race), determinism_test.bat (its helper kit.ps1), compare_runs.py, a README and
# SHA256SUMS (every file of the bundle; the .bat checks them before it runs).
# determinism_test.bat (one click, hidden, the user's own disc) runs the route twice, each to race tick 3000 and a
# clean exit (SSX3_EXIT_TICK): in lockstep (SSX3_LOCKSTEP=1, the virtual EE clock) and in real time. It writes
# results\<computer>\{lockstep,realtime}\ with hashes.txt (the per-tick state hash, pc/net/statehash.cpp), ticks.txt
# (the classic tick log) and log.txt, and results\<computer>\sysinfo.txt: text only, to be compared with
# tools/online/compare_runs.py (real time: --realtime). Round FP3: the real-time run holds the route's pad frames while
# the game loads a module (SSX3_PAD_SCRIPT_HOLD=loads, host/plat/input.c), so its presses meet the race's intro as in
# lockstep however long the load takes (on a slow PC the route's crosses came during the race's load, the intro
# waited for a press for good: docs/port/FRAMERATE.md section 14); the lockstep run is unchanged.
# The exe holds data from the user's disc (host data): the bundle is for the user's own machines only (CLAUDE.md hard
# rule 1, its private-testing exception); never commit or upload it.
set -euo pipefail
. "$(dirname "$0")/../pc/env.sh"   # FORK, WS, DEPS, HARNESS, iso_path (tools/pc/env.sh)
BUILD=""
opt=${SSX3_OPT:-0}
while [ $# -gt 0 ]; do
    case "$1" in
        --build) BUILD=$(cd "$2" && pwd); shift 2;;
        --opt) opt=${2:-}; shift 2;;
        *) echo "usage: $0 [--build DIR] [--opt 0|2]" >&2; exit 1;;
    esac
done
case "$opt" in 0) BUILD=${BUILD:-$PLAY/.build/o0};; 2) BUILD=${BUILD:-$PLAY/.build/o2};;
    *) echo "--opt: 0 or 2" >&2; exit 1;; esac
EXE=$BUILD/ssx3_host.exe
if [ ! -f "$EXE" ] || [ ! -f "$BUILD/SDL3.dll" ]; then
    echo "no ssx3_host.exe + SDL3.dll in $BUILD (host_build.py --target win32)" >&2
    exit 1
fi
FLAT=$HARNESS/flat
if [ ! -f "$FLAT/s0c_nav_race_ara1.txt" ] || [ ! -f "$FLAT/s0c_ride_race_ara1.txt" ]; then
    echo "no route in $FLAT" >&2
    exit 1
fi
REV=$(python3 -c "import json,sys; print(json.load(open(sys.argv[1]))['sha'][:8])" "$BUILD/state.json" 2>/dev/null ||
      echo unknown)
# the build's optimisation (host_build.py's state.json: [cc, opt, ...]): -O2 bundles are named and described so
TAG=$(python3 -c "import json,sys; print('-O2' if json.load(open(sys.argv[1]))['toolchain'][1] else '')" \
      "$BUILD/state.json" 2>/dev/null || true)
NAME=testbundle-$REV$TAG-$(sha1sum "$EXE" | cut -c1-6)
OUT=$PLAY/$NAME
rm -rf "$OUT.new"
mkdir -p "$OUT.new/licenses"
cp "$EXE" "$BUILD/SDL3.dll" "$OUT.new/"
[ -d "$BUILD/prompts" ] && cp -r "$BUILD/prompts" "$OUT.new/prompts"
# licences: everything the build ships but NVIDIA's (no DLSS files in the kit), SDL3 (zlib), libmpeg2 (GPL-2+), and
# the notices of the game's newlib functions the exe carries (host/game_runtime.txt: BSD qsort / bsearch, Sun fdlibm)
for f in "$BUILD"/licenses/*; do
    case "$(basename "$f")" in NVIDIA*|*DLSS*|*dlss*) ;; *) cp "$f" "$OUT.new/licenses/";; esac
done
cp "$DEPS/SDL3/LICENSE.txt" "$OUT.new/licenses/SDL3_zlib.txt"
cp "$DEPS/libmpeg2/COPYING" "$OUT.new/licenses/libmpeg2_GPL-2.txt"
python3 - "$FORK" "$OUT.new/licenses/newlib_notices.txt" <<'EOF'
import re, subprocess, sys
fork, dst = sys.argv[1], sys.argv[2]
show = lambda p: subprocess.run(["git", "-C", fork, "show", f"HEAD:{p}"], capture_output=True, text=True).stdout
out = ["The executable carries newlib functions of the game (the PS2's C library, newlib 1.9) compiled from the",
       "fork's C: libm's expf, logf, tanf, fmodf, log and their kernels (fdlibm), and stdlib's qsort and bsearch.", ""]
for path, key in (("src/seg/seg_316FB8.c", "libc/stdlib/qsort.c"), ("src/seg/seg_2FE810.c", "Sun Microsystems")):
    m = re.search(r"/\*((?:(?!\*/).)*?" + re.escape(key) + r".*?)\*/", show(path), re.S)
    if m:
        out += [re.sub(r"^\s?\* ?", "", ln) for ln in m.group(1).splitlines()] + [""]
open(dst, "w").write("\r\n".join(out) + "\r\n")
EOF
# the route: the classic gate's (tools/pc/classic_check.sh), one entry list, CRLF
printf '%s,1700-1706:start,1900-1906:cross,2050-2056:cross,%s\r\n' "$(tr -d '\r\n' < "$FLAT/s0c_nav_race_ara1.txt")" \
    "$(tr -d '\r\n' < "$FLAT/s0c_ride_race_ara1.txt")" > "$OUT.new/route.txt"
cp "$FORK/tools/online/compare_runs.py" "$OUT.new/"
sed 's/$/\r/' > "$OUT.new/determinism_test.bat" <<'EOF'
@echo off
rem SSX 3 PC port: the determinism test (online N0b; docs/online/DETERMINISM.md in the workspace). One click: runs
rem the Snow Jam route twice, hidden, to race tick 3000 (lockstep, then real time), and writes results\<computer>\.
rem Needs your own SSX 3 (USA) disc image; nothing is sent anywhere.
setlocal
pushd "%~dp0"
if not defined SSX3_ISO if exist iso_path.txt set /p SSX3_ISO=<iso_path.txt
if not defined SSX3_ISO set /p SSX3_ISO=Path of your SSX 3 (USA) disc image (.iso):
set SSX3_ISO=%SSX3_ISO:"=%
if not exist "%SSX3_ISO%" goto noiso
> iso_path.txt echo %SSX3_ISO%
echo checking the files (SHA256SUMS) ...
powershell -NoProfile -ExecutionPolicy Bypass -File kit.ps1 check
if errorlevel 1 goto badsums
set "OUT=%CD%\results\%COMPUTERNAME%"
if not exist "%OUT%" mkdir "%OUT%"
powershell -NoProfile -ExecutionPolicy Bypass -File kit.ps1 sysinfo > "%OUT%\sysinfo.txt"
call :run lockstep 1
call :run realtime 0
echo.
echo done: send the folder results\%COMPUTERNAME% back (text files only).
echo compare two machines: python compare_runs.py A\lockstep B\lockstep  (real time: --realtime A\realtime B\realtime)
popd
pause
exit /b 0

:run
set "R=%OUT%\%1"
if exist "%R%" rmdir /s /q "%R%"
mkdir "%R%\save"
echo running the %1 test (to race tick 3000) ...
set "SSX3_SAVE_DIR=%R%\save"
set "SSX3_SETTINGS=%R%\save\settings.ini"
set "SSX3_STATE_HASH_FILE=%R%\hashes.txt"
set SSX3_LOCKSTEP=%2
set SSX3_PAD_SCRIPT_HOLD=
if "%2"=="0" set SSX3_PAD_SCRIPT_HOLD=loads
set SSX3_HIDDEN=1
set SSX3_AUDIO=null
set SSX3_MOVIES=0
set SSX3_INTRO_MOVIES=0
set SSX3_DEBUGFE=1
set SSX3_CLASSIC=1
set SSX3_CLOCK=1070000000
set SSX3_TICK_LOG=1
set "SSX3_PAD_SCRIPT_FILE=%CD%\route.txt"
set SSX3_STATE_HASH=1
set SSX3_EXIT_TICK=3000
powershell -NoProfile -ExecutionPolicy Bypass -File kit.ps1 run "%R%\log.txt"
echo   exit code %errorlevel%
findstr /l /b /c:"[tick] race tick" "%R%\log.txt" > "%R%\ticks.txt"
rmdir /s /q "%R%\save"
for /f %%n in ('find /c /v "" ^< "%R%\hashes.txt"') do echo   %%n lines in %1\hashes.txt
exit /b 0

:noiso
echo no such file: "%SSX3_ISO%"
popd
pause
exit /b 1

:badsums
echo the bundle's files do not match SHA256SUMS: copy the bundle again
popd
pause
exit /b 1
EOF
sed 's/$/\r/' > "$OUT.new/kit.ps1" <<'EOF'
# kit.ps1 (determinism_test.bat's helper): `check` verifies the bundle against SHA256SUMS (exit 1 on a mismatch);
# `sysinfo` prints the machine's CPU, Windows and 32-bit C runtime versions; `run LOG` runs the game (the environment
# the .bat set), its log to LOG, and stops it after 30 minutes (round FP3: a run once sat for 59 hours unattended).
param([string]$what, [string]$log)
if ($what -eq 'run') {
    $p = Start-Process -FilePath (Join-Path $PSScriptRoot 'ssx3_host.exe') -NoNewWindow -PassThru `
        -RedirectStandardError $log
    $null = $p.Handle                       # (else ExitCode stays empty once the process has gone)
    if (-not $p.WaitForExit(1800000)) {
        Stop-Process -Id $p.Id -Force
        Write-Host '  stopped after 30 minutes (the run did not reach race tick 3000)'
        exit 124
    }
    exit $p.ExitCode
}
if ($what -eq 'check') {
    $bad = 0
    foreach ($line in Get-Content SHA256SUMS) {
        $h, $f = $line -split '  ', 2
        if ((Get-FileHash -Algorithm SHA256 -LiteralPath $f).Hash.ToLower() -ne $h) {
            Write-Host ('MISMATCH: ' + $f)
            $bad = 1
        }
    }
    exit $bad
}
$os = Get-CimInstance Win32_OperatingSystem
'computer: ' + $env:COMPUTERNAME
'cpu: ' + (Get-CimInstance Win32_Processor).Name
'os: ' + $os.Caption + ' ' + $os.Version
'ucrtbase (32-bit): ' + (Get-Item "$env:windir\SysWOW64\ucrtbase.dll").VersionInfo.FileVersion
'date: ' + (Get-Date -Format s)
EOF
sed 's/$/\r/' > "$OUT.new/README.txt" <<EOF
SSX 3 PC port: determinism test kit ($NAME)

1. Double-click determinism_test.bat. The first time it asks for your SSX 3 (USA) disc image (.iso) and remembers
   it in iso_path.txt. It checks the files, then runs the game twice, hidden (no window, no sound), along a scripted
   Snow Jam race to race tick 3000 (50 s of racing): first in lockstep (a virtual clock: as fast as the CPU allows),
   then in real time (about a minute and a half). Do not use the PC heavily meanwhile.
2. Send back the folder results\<this computer's name>: text files only (hashes.txt: a hash of the game's state per
   tick; ticks.txt: the riders' positions; log.txt; sysinfo.txt: CPU, Windows and C runtime versions).
3. Comparing two machines (Python 3): python compare_runs.py A\lockstep B\lockstep, and with --realtime for the real
   time runs. It names the first tick and field group (rider, kind of field) that differ, or says identical.

The executable carries data from your own disc: keep this folder on your own machines (no uploads, no sharing).
Build: fork $REV${TAG:+, $TAG (pinned LLVM)}. Licences: licenses\ (SDL3, libmpeg2, AMD FSR 1, the game's newlib
functions).
EOF
(cd "$OUT.new" && find . -type f ! -name SHA256SUMS | sed 's|^\./||' | LC_ALL=C sort | xargs -d '\n' sha256sum \
    > SHA256SUMS)
rm -rf "$OUT" && mv "$OUT.new" "$OUT"
echo "bundle: $OUT ($(du -sh "$OUT" | cut -f1), $(wc -l < "$OUT/SHA256SUMS") files; SHA256SUMS sha256" \
     "$(sha256sum "$OUT/SHA256SUMS" | cut -c1-16))"
