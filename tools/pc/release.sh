#!/bin/bash
# release.sh: the online alpha's release (round CL3; notes/online/ALPHA.md 2.1 step 7, 5, 6.8; decisions D5, D6).
#
#   tools/pc/release.sh [--out DIR] [--jobs N] [--service https://DOMAIN] [--dry-run]
#                       [--channel C] [--notes FILE] [--notes-url URL] [--launcher-min V] [--launcher | --classic]
#   tools/pc/release.sh --finish ID [--out DIR] [--keys DIR]
#   tools/pc/release.sh --reissue OLD_ID [--out DIR] [--notes FILE] [--dry-run]
#
# Round L1c1 (notes/launcher/RELEASE.md; DESIGN.md 2.2, 2.3, 2.9): the SSX3+ launcher's update chain. Round L1f, the
# first launcher release (0.8.0): **from tools/pc/VERSION 0.8.0 on, the launcher's release is the default**;
# --classic (or a version below 0.8.0 without --launcher) is the 0.7.x release, unchanged: one zip, ssx3-<id>.zip
# (the box's downloads-add refuses such a folder once the update channel is in use).
# The launcher's keys (round L1f): a release compiles in launcher/keys/release.pub.pem and backup.pub.pem, both
#   committed and two different P-256 keys (the user's key sitting, RELEASE.md 6), and refuses SSX3PLUS_TEST_KEYS; a
#   --dry-run may take SSX3PLUS_TEST_KEYS=DIR (throwaway public keys: a test of the whole flow, never for the box;
#   DIR/<id>/TEST_KEYS says so). After the publish, the exe's own metadata must read those keys (SSX3PlusKeys:
#   release | test) and --service's origin (SSX3PlusOrigin). sign_release.sh and --finish refuse a test-keys
#   launcher with the fork's keys.
# The launcher's release: steps 1-4 and 6 as below; step 5 writes instead the game's update zip,
#   DIR/<id>/ssx3-game-<id>.zip
#   (the stage under the top folder ssx3-game-<id>/, plus release.txt: id, label, converter), and the launcher's
#   update zip, DIR/<id>/ssx3-launcher-<version>.zip (launcher/build.sh publish with --service compiled in, the
#   publish checked reproducible by launcher/build.sh repro against it, then exactly launcher/release_files.txt's
#   members), both checked by clean_check.py --zip (the launcher's pins); the first-install README
#   (tools/pc/release_README_launcher.txt) into DIR/<id>/README_launcher.txt; then the unsigned manifest,
#   DIR/<id>/seq-<N>/manifest.json (tools/pc/release_manifest.py), N the next release number from tools/pc/MANIFESTS.
#   A launcher version is released with one set of bytes: a different launcher under a version MANIFESTS lists is
#   refused (bump launcher/VERSION). Step 7 also appends the manifest's line to tools/pc/MANIFESTS (not with
#   --dry-run): commit it with RELEASES. Then the user signs (tools/pc/sign_release.sh ID, in their own terminal).
# --finish ID: after the user signed DIR/<id>/seq-<N>/: checks the signature with the public keys (DIR: --keys, else
#   launcher/keys: release.pub.pem, backup.pub.pem), the manifest against the two zips, writes the envelope and the
#   first-install zip ssx3-<id>.zip (the launcher's files, launcher/manifest.txt, game/<id>/, README.txt), checks it
#   with clean_check.py --zip, and gathers the box's folder DIR/<id>/seq-<N>/downloads/ (the three zips, their
#   .sha256, manifest.txt, README.txt) for the website's downloads-add (DESIGN.md 2.8).
# --reissue OLD_ID: a rollback (R-3): a new unsigned manifest for OLD_ID's signed release, its zips unchanged, with
#   the next release number (DIR/<old id>/seq-<N>/; MANIFESTS gains a "reissue" line unless --dry-run); then the user
#   signs it and --finish OLD_ID, as for a release.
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
LAUNCHER= MODE=release CHANNEL=alpha NOTES= NOTES_URL= LMIN= KEYS=$FORK/launcher/keys TARGET=   # round L1c1
while [ $# -gt 0 ]; do
    case "$1" in
        --out) OUTROOT=$2; shift 2;;
        --jobs) JOBS=$2; shift 2;;
        --service) SERVICE=$2; shift 2;;
        --dry-run) DRY=1; shift;;
        --launcher) LAUNCHER=1; shift;;
        --classic) LAUNCHER=0; shift;;         # round L1f: the 0.7.x one-zip release
        --channel) CHANNEL=$2; shift 2;;
        --notes) NOTES=$(realpath "$2"); shift 2;;
        --notes-url) NOTES_URL=$2; shift 2;;
        --launcher-min) LMIN=$2; shift 2;;
        --finish) MODE=finish TARGET=$2; shift 2;;
        --reissue) MODE=reissue TARGET=$2; shift 2;;
        --keys) KEYS=$(realpath "$2"); shift 2;;
        --alpha) echo "release: --alpha is gone (round VS): the version comes from tools/pc/VERSION" >&2; exit 2;;
        *) echo "usage: $0 [--out DIR] [--jobs N] [--service https://DOMAIN] [--dry-run] [--channel C]" \
                "[--notes FILE] [--notes-url URL] [--launcher-min V] [--launcher | --classic] | --finish ID" \
                "| --reissue OLD_ID" >&2; exit 2;;
    esac
done
die() { echo "release: $*" >&2; exit 1; }
RM=$FORK/tools/pc/release_manifest.py      # round L1c1: the manifest, the envelope, the zips, MANIFESTS
LEDGER=$FORK/tools/pc/MANIFESTS
# newest_seq DIR [signed|unsigned]: DIR's highest seq-<N> folder holding a manifest (signed: with manifest.sig)
newest_seq() {
    local q best= n=0
    for q in "$1"/seq-*; do
        [ -f "$q/manifest.json" ] || continue
        [ "${2:-}" != signed ] || [ -f "$q/manifest.sig" ] || continue
        [ "${q##*/seq-}" -gt "$n" ] && { n=${q##*/seq-}; best=$q; }
    done
    echo "$best"
}
manifest_field() { python3 -I -c 'import json, sys
m = json.load(open(sys.argv[1]))
for k in sys.argv[2].split("."):
    m = m[k]
print(m)' "$1" "$2"; }

if [ "$MODE" = finish ]; then
    R=$OUTROOT/$TARGET
    Q=$(newest_seq "$R" signed)
    [ -n "$Q" ] || die "no signed manifest in $R/seq-*/ (tools/pc/sign_release.sh $TARGET first)"
    M=$Q/manifest.json
    [ "$(manifest_field "$M" game.id)" = "$TARGET" ] || die "$M is not $TARGET's"
    python3 -I "$RM" check "$M" --zips "$R" || die "$R's zips are not its manifest's"
    who=$(python3 -I "$RM" verify "$M" "$Q/manifest.sig" --keys "$KEYS") \
        || die "$Q/manifest.sig does not verify with $KEYS's public keys"
    [ "$who" = release ] \
        || echo "release: signed by the $who key: a recovery release (launchers use its launcher part only)"
    D=$Q/downloads GZ=$(manifest_field "$M" game.zip.name) LZ=$(manifest_field "$M" launcher.zip.name)
    # round L1f: a launcher that trusts test keys is a dry run's, never finished with the fork's keys
    LKIND=$(python3 -I "$RM" exe-metadata "$R/$LZ" | sed -n 's/^keys=//p') || die "$LZ: no launcher exe metadata"
    if [ "$LKIND" != release ]; then
        [ "$KEYS" != "$FORK/launcher/keys" ] || die "$LZ's launcher trusts TEST keys (a dry run's release):" \
            "finished only with --keys DIR, never for the box"
        echo "release: TEST keys: $LZ's launcher trusts only the dry run's keys; this folder never goes to the box"
    fi
    rm -rf -- "${D:?}"
    mkdir -p "$D"
    python3 -I "$RM" envelope "$M" "$Q/manifest.sig" "$D/manifest.txt"
    python3 -I "$RM" open "$D/manifest.txt" --keys "$KEYS" --channel "$(manifest_field "$M" channel)" > /dev/null \
        || die "the envelope does not open"
    F=$D/ssx3-$TARGET.zip
    [ -f "$R/README_launcher.txt" ] || die "no $R/README_launcher.txt (release.sh --launcher writes it)"
    python3 -I "$RM" first-install "$F.part" --envelope "$D/manifest.txt" --game-zip "$R/$GZ" --launcher-zip "$R/$LZ" \
        --readme "$R/README_launcher.txt"
    python3 "$FORK/tools/pc/clean_check.py" --build "$R/build_win" --exe "$R/build_win/ssx3_host.exe" --zip "$F.part" \
        > "$Q/clean_check_first_install.txt" 2>&1 \
        || die "clean_check failed on the first-install zip ($Q/clean_check_first_install.txt)"
    mv -- "$F.part" "$F"
    echo "release: the first-install zip: $(tail -1 "$Q/clean_check_first_install.txt")"
    cp -- "$R/$GZ" "$R/$LZ" "$D/"
    cp -- "$R/README_launcher.txt" "$D/README.txt"
    (cd "$D" && for z in "ssx3-$TARGET.zip" "$GZ" "$LZ"; do sha256sum "$z" > "$z.sha256"; done)
    echo "release: signed by the $who key; the box's folder $D:"
    (cd "$D" && for f in *; do printf '  %-48s %12s bytes\n' "$f" "$(stat -c %s "$f")"; done)
    echo "release: next, on the box (notes/launcher/RELEASE.md 7): release-add (the hub), then the website's" \
        "downloads-add $D and downloads-use"
    exit 0
fi

if [ "$MODE" = reissue ]; then
    R=$OUTROOT/$TARGET
    Q=$(newest_seq "$R" signed)
    [ -n "$Q" ] || die "no signed manifest in $R/seq-*/ to re-issue"
    python3 -I "$RM" check "$Q/manifest.json" --zips "$R" || die "$R's zips are not its manifest's"
    OLDSEQ=$(manifest_field "$Q/manifest.json" seq)
    TOP=$(newest_seq "$R")
    N=$(python3 -I "$RM" next-seq "$LEDGER" --min $(( ${TOP##*/seq-} + 1 )))
    mkdir -p "$R/seq-$N"
    python3 -I "$RM" reissue "$Q/manifest.json" "$R/seq-$N/manifest.json" --seq "$N" ${NOTES:+--notes "$NOTES"}
    if [ "$DRY" = 1 ]; then
        echo "release: --dry-run: tools/pc/MANIFESTS unchanged"
    else
        python3 -I "$RM" ledger-add "$LEDGER" "$N" "$(manifest_field "$Q/manifest.json" channel)" "$TARGET" \
            "$(manifest_field "$Q/manifest.json" launcher.version)" "$(python3 -I "$RM" digest "$Q/manifest.json")" \
            "reissue $OLDSEQ"
        echo "release: recorded in tools/pc/MANIFESTS: commit it" \
            "(git commit -m \"reissue $TARGET as seq $N\" tools/pc/MANIFESTS)"
    fi
    echo "release: the re-issue of $TARGET (seq $OLDSEQ) as seq $N: the user signs it (tools/pc/sign_release.sh" \
        "$TARGET), then tools/pc/release.sh --finish $TARGET"
    exit 0
fi
[ -n "$SERVICE" ] || [ ! -f "$OUTROOT/service.txt" ] || SERVICE=$(head -n1 "$OUTROOT/service.txt" | tr -d '[:space:]')
[[ $SERVICE =~ ^https://[A-Za-z0-9.-]+(:[0-9]+)?$ ]] \
    || die "the alpha hub's address: --service https://DOMAIN (or one line in $OUTROOT/service.txt)"
[ -z "$(git -C "$FORK" status --porcelain -- . ':!tools/pc/RELEASES' ':!tools/pc/MANIFESTS')" ] \
    || die "the fork has changes (git status): commit them first"
FORK8=$(git -C "$FORK" rev-parse --short=8 HEAD)
VERSION=$(grep -v '^#' "$FORK/tools/pc/VERSION" | sed -n '/[^[:space:]]/{s/[[:space:]]//g;p;q}')
[[ $VERSION =~ ^(0|[1-9][0-9]*)\.(0|[1-9][0-9]*)\.(0|[1-9][0-9]*)-([a-z]+)$ ]] \
    || die "tools/pc/VERSION: \"$VERSION\" is not MAJOR.MINOR.PATCH-TAG (e.g. 0.2.0-alpha)"
CORE=${VERSION%%-*} TAG=${VERSION#*-}
if [ -z "$LAUNCHER" ]; then                 # round L1f: the launcher's release from 0.8.0 on (RELEASE.md 8)
    if [ "$(printf '%s\n' 0.8.0 "$CORE" | sort -V | head -n1)" = 0.8.0 ]; then LAUNCHER=1; else LAUNCHER=0; fi
fi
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
TOPNAME=ssx3-$ID
if [ "$LAUNCHER" = 1 ]; then                # round L1c1: the game's update zip and the launcher's
    TOPNAME=ssx3-game-$ID
    [ ! -e "$R/$TOPNAME.zip" ] || die "$R/$TOPNAME.zip exists already"
    LV=$(tr -d '[:space:]' < "$FORK/launcher/VERSION")
    [[ $LV =~ ^(0|[1-9][0-9]{0,3})\.(0|[1-9][0-9]{0,3})\.(0|[1-9][0-9]{0,3})$ ]] \
        || die "launcher/VERSION: \"$LV\" is not MAJOR.MINOR.PATCH"
    [[ $CHANNEL =~ ^[a-z][a-z0-9-]{0,31}$ ]] || die "--channel $CHANNEL is not a channel name"
    # round L1f: the keys the launcher compiles in
    TESTKEYS=${SSX3PLUS_TEST_KEYS:-}
    if [ -n "$TESTKEYS" ]; then
        [ "$DRY" = 1 ] || die "SSX3PLUS_TEST_KEYS is set: a release compiles in launcher/keys/ only (test keys:" \
            "--dry-run)"
        python3 -I "$RM" keys-check "$TESTKEYS" > /dev/null || die "SSX3PLUS_TEST_KEYS=$TESTKEYS: see above"
        echo "release: a dry run with TEST keys ($TESTKEYS): its launcher trusts only them; never for the box"
    else
        for k in release backup; do
            git -C "$FORK" ls-files --error-unmatch "launcher/keys/$k.pub.pem" > /dev/null 2>&1 \
                || die "launcher/keys/$k.pub.pem is not committed: the user's key sitting first" \
                    "(notes/launcher/RELEASE.md 6)"
        done
        FPS=$(python3 -I "$RM" keys-check "$FORK/launcher/keys") || die "launcher/keys/: see above"
        echo "release: the launcher trusts launcher/keys/:" $(cut -c1-24 <<< "$FPS" | sed 's/ /:/')
    fi
else
    [ -z "${SSX3PLUS_TEST_KEYS:-}" ] || die "SSX3PLUS_TEST_KEYS is set, and this is a release without the launcher"
fi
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
if [ "$LAUNCHER" = 1 ]; then                # round L1c1: the launcher, its origin the hub's (one origin, WEB.md 3.9)
    SSX3PLUS_ORIGIN=$SERVICE "$FORK/launcher/build.sh" publish "$R/launcher_publish" > "$R/build_launcher.log" 2>&1 \
        || die "the launcher's publish failed ($R/build_launcher.log)"
    SSX3PLUS_ORIGIN=$SERVICE "$FORK/launcher/build.sh" repro "$R/launcher_publish" > "$R/repro_launcher.log" 2>&1 \
        || die "the launcher's build is not reproducible ($R/repro_launcher.log)"
    echo "release: built $R/launcher_publish/SSX3Plus.exe ($(tail -1 "$R/repro_launcher.log"))"
    # round L1f: the exe's own metadata, the keys and the origin it was built with
    META=$(python3 -I "$RM" exe-metadata "$R/launcher_publish/SSX3Plus.exe") || die "the launcher's exe: see above"
    [ "$(sed -n 's/^keys=//p' <<< "$META")" = "$([ -n "$TESTKEYS" ] && echo test || echo release)" ] \
        || die "the launcher's exe was built with the wrong keys ($META)"
    [ "$(sed -n 's/^origin=//p' <<< "$META")" = "$SERVICE" ] \
        || die "the launcher's compiled-in origin is not --service's ($META)"
    if [ -n "$TESTKEYS" ]; then
        printf 'A dry run with TEST keys (%s): its launcher trusts only them. Never to the box.\n' "$TESTKEYS" \
            > "$R/TEST_KEYS"
    fi
fi

# 3. no disc bytes in the server
python3 "$FORK/tools/pc/clean_check.py" --build "$R/build_server" > "$R/clean_check_server.txt" 2>&1 \
    || die "clean_check failed on the server ($R/clean_check_server.txt)"
echo "release: the server: $(tail -1 "$R/clean_check_server.txt")"
[ -d "$R/build_win/prompts" ] || die "no button prompt atlases in $R/build_win/prompts (the fork's pc/assets/prompts)"

# 4. the stage
OBJCOPY=$DEPS/llvm-mingw/bin/llvm-objcopy
S=$R/stage/$TOPNAME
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

# 5. the zip (members in a fixed order and time: tools/pc/release_manifest.py zip, round CL3's writer)
CONV=$(python3 -I "$FORK/tools/tracks/convert_pack.py" --version)
if [ "$LAUNCHER" = 1 ]; then                # round L1c1: game\<id>\release.txt (DESIGN.md 3.1)
    python3 -I "$RM" release-txt "$S/release.txt" "$ID" "$LABEL" "$CONV"
fi
Z=$R/$TOPNAME.zip
rm -f -- "$Z.part"
python3 -I "$RM" zip "$R/stage" "$Z.part"
LZIP=
if [ "$LAUNCHER" = 1 ]; then
    LZIP=$R/ssx3-launcher-$LV.zip
    rm -f -- "$LZIP.part"
    python3 -I "$RM" launcher-zip "$R/launcher_publish" "$LV" "$LZIP.part"
fi
# the unstripped exe for the labels (its symbols), the zip (the stripped one in it) for the scan
python3 "$FORK/tools/pc/clean_check.py" --build "$R/build_win" --exe "$R/build_win/ssx3_host.exe" --zip "$Z.part" \
    ${LZIP:+--zip "$LZIP.part"} \
    > "$R/clean_check_zip.txt" 2>&1 || die "clean_check failed on the client or the zip ($R/clean_check_zip.txt)"
mv -- "$Z.part" "$Z"
[ -z "$LZIP" ] || mv -- "$LZIP.part" "$LZIP"
echo "release: the zip: $(tail -1 "$R/clean_check_zip.txt")"
(cd "$R" && sha256sum "$TOPNAME.zip" > "$TOPNAME.zip.sha256")
echo "release: $Z ($(stat -c %s "$Z") bytes), sha256 $(cut -d' ' -f1 "$R/$TOPNAME.zip.sha256")"
python3 -c 'import sys, zipfile
for m in zipfile.ZipFile(sys.argv[1]).infolist():
    print(f"  {m.filename} ({m.file_size:,} bytes)")' "$Z"
if [ "$LAUNCHER" = 1 ]; then                # round L1c1: the launcher's zip, the README, the unsigned manifest
    (cd "$R" && sha256sum "${LZIP##*/}" > "${LZIP##*/}.sha256")
    echo "release: $LZIP ($(stat -c %s "$LZIP") bytes), sha256 $(cut -d' ' -f1 "$LZIP.sha256")"
    sed -e "s/{ID}/$ID/g" -e "s/{VERSION}/$CORE/g" -e "s/{LABEL}/$LABEL/g" -e "s/{LAUNCHER}/$LV/g" -e 's/$/\r/' \
        "$FORK/tools/pc/release_README_launcher.txt" > "$R/README_launcher.txt"
    SEQ=$(python3 -I "$RM" next-seq "$LEDGER")
    mkdir -p "$R/seq-$SEQ"
    python3 -I "$RM" write "$R/seq-$SEQ/manifest.json" --seq "$SEQ" --channel "$CHANNEL" --game-zip "$Z" \
        --game-id "$ID" --label "$LABEL" --converter "$CONV" --launcher-zip "$LZIP" --launcher-version "$LV" \
        ${LMIN:+--launcher-min "$LMIN"} ${NOTES:+--notes "$NOTES"} ${NOTES_URL:+--notes-url "$NOTES_URL"}
    python3 -I "$RM" check "$R/seq-$SEQ/manifest.json" --zips "$R" > /dev/null || die "the manifest is not its zips'"
    LDIG=$(python3 -I "$RM" digest "$R/seq-$SEQ/manifest.json")
    LSTATE=$(python3 -I "$RM" ledger-check "$LEDGER" "$LV" "$LDIG") || die "the launcher $LV: see above"
    echo "release: the launcher $LV ($LSTATE in tools/pc/MANIFESTS; files digest ${LDIG:0:16})"
    python3 -I "$RM" summary "$R/seq-$SEQ/manifest.json"
fi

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
if [ "$LAUNCHER" = 1 ]; then                # round L1c1: the release number
    if [ "$DRY" = 1 ]; then
        echo "release: --dry-run: tools/pc/MANIFESTS unchanged (this manifest's seq $SEQ is not reserved)"
    else
        python3 -I "$RM" ledger-add "$LEDGER" "$SEQ" "$CHANNEL" "$ID" "$LV" "$LDIG" release
        echo "release: recorded seq $SEQ in tools/pc/MANIFESTS: commit it with RELEASES"
    fi
    echo "release: next, the user signs in their own terminal: tools/pc/sign_release.sh $ID" \
        "$([ "$OUTROOT" = "$WS/releases" ] || echo "--out $OUTROOT"); then tools/pc/release.sh --finish $ID" \
        "(notes/launcher/RELEASE.md 3)"
fi
