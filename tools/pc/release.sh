#!/bin/bash
# release.sh: the online alpha's release (round CL3; notes/online/ALPHA.md 2.1 step 7, 5, 6.8; decisions D5, D6).
#
#   tools/pc/release.sh [--out DIR] [--jobs N] [--service https://DOMAIN] [--dry-run]
#
# 1. Refuses a fork with any change (git status; tools/pc/RELEASES aside): the release's id names its commit and the
#    source offer points at it. Round VS: the id is tools/pc/VERSION's version with the commit as SemVer build
#    metadata, `0.2.0-alpha+<fork8>` (tools/pc/README.md "Versions", ALPHA.md 5), shown in the game's corner as
#    `ALPHA 0.2.0 (<fork8>)`. Refuses a version that tools/pc/RELEASES lists from another commit (bump VERSION in its
#    own commit first; a rebuild from the same commit is fine). Alpha 1's id was `a1-579dd0a6-713e6c8d` (0.1.0: `aN-`
#    ids, with the private workspace's commit before 2026-12-07).
# 2. Builds the clean Windows client (host_build.py --target win32 --opt 2 --clean: the pinned LLVM) and the clean
#    Linux race server (--target server --opt 2 --clean) with that id as the build id, into DIR/aN-.../build_win and
#    build_server (DIR: WS/releases, tools/pc/env.sh; gitignored). Round DP2: the client's online settings are fixed to
#    the alpha's hub, --service's https://DOMAIN (host_build.py --service; else DIR/service.txt's one line). The
#    address is never in git: only in the exe, the zip and DIR.
# 3. tools/pc/clean_check.py on the server build: no disc bytes (the client's with the zip, step 5).
# 4. Stages the zip: ssx3.exe (stripped; the symbols stay in DIR/<id>/symbols: ssx3.exe.debug through
#    --add-gnu-debuglink, and the unstripped exe, for crash reports), SDL3.dll, prompts/ (CC0), licenses/ (libmpeg2's
#    COPYING: the GPL; SDL3, Monocypher, FSR 1, LLVM's runtime), SOURCE_OFFER.txt (the GPL's written offer, D5) and
#    README.txt (the tester guide, ALPHA.md 6.8: tools/pc/release_README.txt with the id filled in). Never DLSS
#    (D6), the race server, a .bat or anything from a disc.
#    Round TP (docs/tracks/PACKAGING.md): converter/, the Track Packs converter the game runs on the player's PC:
#    converter/python/ (python.org's embeddable CPython as tools/pc/fetch_deps.sh pins it, unchanged; its licence as
#    licenses/Python_PSF.txt) and converter/tools/ (the commit's tools/tracks converter and tools/pc/track_fe.py,
#    exactly the files `convert_pack.py --sources` names: the converter version hashes them). Never a converted track.
# 5. Writes DIR/<id>/ssx3-<id>.zip (members in a fixed order and time), checks it with clean_check.py --zip and
#    prints its sha256 (the guide's download page gives it). The button prompt atlases are the fork's (gitignored,
#    made by tools/pc/prompt_atlas.py from the CC0 pack): the build copies them from its pc/assets/prompts. The
#    server binary stays in DIR/<id>/ssx3_server for the alpha VPS's deployment (round DP).
# 6. Round DP2: the alpha VPS's release folder, DIR/<id>/vps/<id>: start-hub, ssx3_server (the clean server: it reads
#    the disc at SSX3_ISO, as the client does), race_sandbox.py (round P12: the Landlock launcher start-hub starts every
#    race server through), inputlog_check.py (round L4: ssx3-ops inputlog-check), hub/hub_stub.py and hub/hub_admin.py
#    (the fork commit's), converter/ (round TO: the zip's converter/tools/ and converter/VERSION, its converter
#    version: `ssx3-ops packs-build` converts the box's own Tricky and SSX (2000) discs with it, the Track Packs the
#    hub's lobbies offer; the box's python is its runtime image's CPython 3.12) and
#    release.env (SSX3_BUILDS = the id, SSX3_DATA = the disc's data hash). Deploy it (notes/online/OPS.md 3):
#    `scp -r DIR/<id>/vps/<id> ssx-vps:/tmp/`, then on the box `sudo ssx3-ops release-add /tmp/<id> <id>`, maintenance
#    on, `sudo ssx3-ops release-use <id>`, maintenance off.
# 7. Round VS: records the release in tools/pc/RELEASES (a line: version, fork8, date, id), unless --dry-run (a test
#    release, e.g. --out in a scratch folder): commit that file (notes/RUNBOOK.md, "Cutting a version").
set -euo pipefail
. "$(dirname "$0")/env.sh"      # FORK, WS, DEPS (tools/pc/env.sh)
OUTROOT=$WS/releases JOBS=8 SERVICE= DRY=0
while [ $# -gt 0 ]; do
    case "$1" in
        --out) OUTROOT=$2; shift 2;;
        --jobs) JOBS=$2; shift 2;;
        --service) SERVICE=$2; shift 2;;
        --dry-run) DRY=1; shift;;
        --alpha) echo "release: --alpha is gone (round VS): the version comes from tools/pc/VERSION" >&2; exit 2;;
        *) echo "usage: $0 [--out DIR] [--jobs N] [--service https://DOMAIN] [--dry-run]" >&2; exit 2;;
    esac
done
die() { echo "release: $*" >&2; exit 1; }
[ -n "$SERVICE" ] || [ ! -f "$OUTROOT/service.txt" ] || SERVICE=$(head -n1 "$OUTROOT/service.txt" | tr -d '[:space:]')
[[ $SERVICE =~ ^https://[A-Za-z0-9.-]+(:[0-9]+)?$ ]] \
    || die "the alpha hub's address: --service https://DOMAIN (or one line in $OUTROOT/service.txt)"
[ -z "$(git -C "$FORK" status --porcelain -- . ':!tools/pc/RELEASES')" ] \
    || die "the fork has changes (git status): commit them first"
FORK8=$(git -C "$FORK" rev-parse --short=8 HEAD)
VERSION=$(grep -v '^#' "$FORK/tools/pc/VERSION" | sed -n '/[^[:space:]]/{s/[[:space:]]//g;p;q}')
[[ $VERSION =~ ^(0|[1-9][0-9]*)\.(0|[1-9][0-9]*)\.(0|[1-9][0-9]*)-([a-z]+)$ ]] \
    || die "tools/pc/VERSION: \"$VERSION\" is not MAJOR.MINOR.PATCH-TAG (e.g. 0.2.0-alpha)"
CORE=${VERSION%%-*} TAG=${VERSION#*-}
ID=$VERSION+$FORK8                          # SemVer: the commit as build metadata
LABEL="${TAG^^} $CORE ($FORK8)"             # the game's corner (host/plat/hostlog.c HostBuildLabelOf)
# tools/pc/RELEASES: version <TAB> fork8 <TAB> date <TAB> id; a version is released from one commit only
prev=$(awk -F'\t' -v v="$VERSION" '!/^#/ && $1 == v {print $2; exit}' "$FORK/tools/pc/RELEASES")
[ -z "$prev" ] || [ "$prev" = "$FORK8" ] \
    || die "$VERSION was released from $prev (tools/pc/RELEASES): bump tools/pc/VERSION in its own commit first"
R=$OUTROOT/$ID
if [ "$OUTROOT" = "$WS/releases" ]; then
    ign=0; git -C "$WS" check-ignore -q "$R" 2> /dev/null || ign=$?
    [ "$ign" != 1 ] || die "$WS/releases is not gitignored"
fi
[ ! -e "$R/ssx3-$ID.zip" ] || die "$R/ssx3-$ID.zip exists already"
mkdir -p "$R"
echo "release $ID ($LABEL): fork $(git -C "$FORK" rev-parse HEAD)"

# 2. the builds
for t in win server; do
    tgt=$([ $t = win ] && echo win32 || echo server)
    python3 "$FORK/tools/pc/host_build.py" --out "$R/build_$t" --rev HEAD --jobs "$JOBS" --target "$tgt" --opt 2 \
        --clean --build-id "$ID" --service "$SERVICE" > "$R/build_$t.log" 2>&1 \
        || die "the $tgt build failed ($R/build_$t.log)"
done
grep -q "^win32 link OK" "$R/build_win.log" || die "the Windows client does not link ($R/build_win.log)"
grep -q "^link OK" "$R/build_server.log" || die "the race server does not link ($R/build_server.log)"
echo "release: built $R/build_win/ssx3_host.exe and $R/build_server/ssx3_server"

# 3. no disc bytes in the server
python3 "$FORK/tools/pc/clean_check.py" --build "$R/build_server" > "$R/clean_check_server.txt" 2>&1 \
    || die "clean_check failed on the server ($R/clean_check_server.txt)"
echo "release: the server: $(tail -1 "$R/clean_check_server.txt")"
[ -d "$R/build_win/prompts" ] || die "no button prompt atlases in $R/build_win/prompts (the fork's pc/assets/prompts)"

# 4. the stage
OBJCOPY=$DEPS/llvm-mingw/bin/llvm-objcopy
S=$R/stage/ssx3-$ID
rm -rf -- "${R:?}/stage" "${R:?}/symbols"
mkdir -p "$S/licenses" "$S/prompts" "$R/symbols"
cp "$R/build_win/ssx3_host.exe" "$R/symbols/ssx3_unstripped.exe"
"$OBJCOPY" --only-keep-debug "$R/build_win/ssx3_host.exe" "$R/symbols/ssx3.exe.debug"
"$OBJCOPY" --strip-all "$R/build_win/ssx3_host.exe" "$S/ssx3.exe"
(cd "$R/symbols" && "$OBJCOPY" --add-gnu-debuglink=ssx3.exe.debug "$S/ssx3.exe")
cp "$R/build_server/ssx3_server" "$R/ssx3_server"
cp "$R/build_win/SDL3.dll" "$S/"
cp "$R/build_win/prompts/"*.png "$R/build_win/prompts/"*.txt "$S/prompts/"
cp "$FORK/pc/assets/prompts/README.md" "$S/licenses/button_prompts_CC0.txt" 2>/dev/null \
    || printf 'Button prompt icons: "FREE Input Prompts Pack" by juliocacko, CC0 1.0 Universal.\n' \
        > "$S/licenses/button_prompts_CC0.txt"
T=$DEPS
cp "$T/libmpeg2/COPYING" "$S/licenses/libmpeg2_COPYING_GPL-2.txt"
cp "$T/SDL3/LICENSE.txt" "$S/licenses/SDL3_zlib.txt"
cp "$T/monocypher/LICENCE.md" "$S/licenses/Monocypher.txt"
cp "$T/llvm-mingw/LICENSE.TXT" "$S/licenses/LLVM_runtime_Apache-2.0-LLVM-exception.txt"
cp "$R/build_win/licenses/AMD_FidelityFX_FSR1_MIT.txt" "$S/licenses/"
# round TP: the Track Packs converter (the interpreter unchanged, the sources the converter version hashes)
PYE=$DEPS/python-embed
[ -f "$PYE/python.exe" ] && [ -f "$PYE/.unpacked" ] || die "no embeddable CPython in $PYE (tools/pc/fetch_deps.sh)"
mkdir -p "$S/converter/python"
(cd "$PYE" && find . -type f ! -name .unpacked -print0 | sort -z | xargs -0 cp --parents -t "$S/converter/python")
cp "$PYE/LICENSE.txt" "$S/licenses/Python_PSF.txt"
python3 -I "$FORK/tools/tracks/convert_pack.py" --sources > "$R/converter_sources.txt"
while IFS= read -r rel; do
    mkdir -p "$S/converter/tools/$(dirname "$rel")"
    cp "$FORK/tools/$rel" "$S/converter/tools/$rel"
done < "$R/converter_sources.txt"
python3 - "$S" "$ID" "$(git -C "$FORK" rev-parse HEAD)" \
    "$(git -C "$FORK" remote get-url origin 2>/dev/null || echo 'the fork')" <<'PY'
import sys
from pathlib import Path
stage, rid, fork, url = sys.argv[1:]
url = url.replace("git@github.com:", "https://github.com/").removesuffix(".git")
if not url.startswith("https://"):
    sys.exit(f"release: the fork's origin ({url}) is not a public https URL: the source offer names it")
offer = f"""SSX 3 PC {rid}: the written offer of source code

This program contains libmpeg2 0.5.1 (the movies' MPEG-2 decoder), which is free software under the GNU General
Public License, version 2 or later (licenses/libmpeg2_COPYING_GPL-2.txt). The program as a whole is distributed under
the terms of that licence where it applies.

The complete corresponding source code of this release is:
- the SSX 3 decompilation and PC port, with the build tools that made this executable (tools/pc/host_build.py and
  the tools it runs): {url}, commit {fork};
- libmpeg2 0.5.1, SDL 3.4.18, Monocypher 4.0.3 and llvm-mingw (the compiler and its runtime libraries), unmodified,
  as the build tools fetch them (tools/pc/fetch_deps.sh).

For three years from the date you received this release, anyone who has it may ask the person who gave it to them for
a copy of that source code, on a medium customarily used for software interchange, for no more than the cost of
providing it. The source contains no game data: to build or run the game you need your own SSX 3 (USA) disc.
"""
(Path(stage) / "SOURCE_OFFER.txt").write_text(offer.replace("\n", "\r\n"))
PY
sed -e "s/{ID}/$ID/g" -e "s/{VERSION}/$CORE/g" -e "s/{LABEL}/$LABEL/g" -e 's/$/\r/' \
    "$FORK/tools/pc/release_README.txt" > "$S/README.txt"

# 5. the zip
Z=$R/ssx3-$ID.zip
rm -f -- "$Z.part"
python3 - "$R/stage" "$Z.part" <<'PY'
import sys
import zipfile
from pathlib import Path
stage, out = Path(sys.argv[1]), sys.argv[2]
with zipfile.ZipFile(out, "w", zipfile.ZIP_DEFLATED, compresslevel=9) as z:
    for p in sorted(stage.rglob("*")):
        if p.is_file():
            info = zipfile.ZipInfo(str(p.relative_to(stage)), date_time=(2026, 1, 1, 0, 0, 0))
            info.compress_type = zipfile.ZIP_DEFLATED
            info.external_attr = 0o644 << 16
            z.writestr(info, p.read_bytes(), compresslevel=9)
PY
# the unstripped exe for the labels (its symbols), the zip (the stripped one in it) for the scan
python3 "$FORK/tools/pc/clean_check.py" --build "$R/build_win" --exe "$R/build_win/ssx3_host.exe" --zip "$Z.part" \
    > "$R/clean_check_zip.txt" 2>&1 || die "clean_check failed on the client or the zip ($R/clean_check_zip.txt)"
mv -- "$Z.part" "$Z"
echo "release: the zip: $(tail -1 "$R/clean_check_zip.txt")"
(cd "$R" && sha256sum "ssx3-$ID.zip" > "ssx3-$ID.zip.sha256")
echo "release: $Z ($(stat -c %s "$Z") bytes), sha256 $(cut -d' ' -f1 "$R/ssx3-$ID.zip.sha256")"
python3 -c 'import sys, zipfile
for m in zipfile.ZipFile(sys.argv[1]).infolist():
    print(f"  {m.filename} ({m.file_size:,} bytes)")' "$Z"

# 6. the alpha VPS's release folder (round DP2): never in git, a patch, the zip or a served path
V=$R/vps/$ID
rm -rf -- "${R:?}/vps"
mkdir -p "$V/hub"
cp "$FORK/tools/online/vps/start-hub" "$R/ssx3_server" "$FORK/tools/online/race_sandbox.py" "$V/"
cp "$FORK/tools/online/inputlog_check.py" "$V/"     # round L4: ssx3-ops inputlog-check (OPS.md section 17)
cp "$FORK/tools/online/hub_stub.py" "$FORK/tools/online/hub_admin.py" "$V/hub/"
chmod 0755 "$V/start-hub" "$V/ssx3_server"
# round TO: the converter the game ships, for the box's own packs (ssx3-ops packs-build; OPS.md section 18)
mkdir -p "$V/converter"
cp -r "$S/converter/tools" "$V/converter/"
python3 -I "$FORK/tools/tracks/convert_pack.py" --version > "$V/converter/VERSION"
[ "$(python3 -I "$V/converter/tools/tracks/convert_pack.py" --version)" = "$(cat "$V/converter/VERSION")" ] \
    || die "the VPS folder's converter is not the commit's (converter/VERSION)"
cat > "$V/release.env" <<EOF
# release $ID (tools/pc/release.sh): fork $(git -C "$FORK" rev-parse HEAD)
SSX3_BUILDS=$ID
SSX3_DATA=2cec1430
SSX3_MESSAGE="SSX 3 PC $TAG $CORE"
EOF
(cd "$V" && find . -type f -print0 | sort -z | xargs -0 sha256sum > "$R/vps/$ID.sha256")
echo "release: the alpha VPS's folder $V (deploy: notes/online/OPS.md 3)"

# 7. the ledger (round VS)
if [ "$DRY" = 1 ]; then
    echo "release: --dry-run: tools/pc/RELEASES unchanged"
elif [ -n "$prev" ]; then
    echo "release: $VERSION from $FORK8 is in tools/pc/RELEASES already (a rebuild)"
else
    printf '%s\t%s\t%s\t%s\n' "$VERSION" "$FORK8" "$(date -u +%Y-%m-%d)" "$ID" >> "$FORK/tools/pc/RELEASES"
    echo "release: recorded in tools/pc/RELEASES: commit it (git commit -m \"release $ID\" tools/pc/RELEASES)"
fi
