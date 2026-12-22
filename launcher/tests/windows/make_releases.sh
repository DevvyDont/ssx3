#!/usr/bin/env bash
# Round L1c2: the Windows update tests' releases (launcher/tests/windows/updates.sh), made with release.sh --launcher's
# own writer (tools/pc/release_manifest.py: zip, launcher-zip, write, reissue, envelope, first-install) and signed
# with throwaway test keys by openssl as sign_release.sh signs. The game's files are a released game zip's (ZIP073:
# our build, no disc data) with ssx3.exe replaced by the stand-in game (tests/standin), tagged per version.
#
#   make_releases.sh OUT PUB KEYS ZIP073 STANDIN
#     OUT     the stand-in server's root (update_server.py): r1..r5 and the first-install zips
#     PUB     the test publishes: PUB/1.0.0, 1.0.1 (keys A and B), 1.0.2 (another key only: its proof fails); other
#             versions with V0, V1, V2 (round LC1: V0=1.3.0, built from that release's source, V1=1.4.0, V2=1.4.1)
#     KEYS    the throwaway private keys test_a.pem (the release key) and test_b.pem (the backup key)
#
#   r1  seq 1  game G1, launcher 1.0.0        r2  seq 2  game G2, launcher 1.0.0 (a game update)
#   r3  seq 3  game G2, launcher 1.0.1        r4  seq 4  r1 re-issued (a rollback: lower game and launcher)
#   r5  seq 5  game G2, launcher 1.0.2 (built with another key: it can't prove itself)
set -euo pipefail
V0=${V0:-1.0.0} V1=${V1:-1.0.1} V2=${V2:-1.0.2}
OUT=$(realpath -m "$1"); PUB=$(realpath "$2"); KEYS=$(realpath "$3"); ZIP073=$(realpath "$4"); STANDIN=$(realpath "$5")
FORK=$(cd "$(dirname "${BASH_SOURCE[0]}")/../../.." && pwd)
RM="python3 -I $FORK/tools/pc/release_manifest.py"
CONV=4e6e217ebe42cc1f0c879ff0b97fdb077fbf51cd1d77a8c6536b88905d056b9b
G1=0.8.0-test+00000001; G2=0.8.1-test+00000002
rm -rf "$OUT"; mkdir -p "$OUT/zips" "$OUT/stage"
src=$OUT/stage/src; mkdir -p "$src"; python3 -I -m zipfile -e "$ZIP073" "$src"
top=$(ls "$src")

game() {   # game ID TAG -> OUT/zips/ssx3-game-ID.zip
    local id=$1 tag=$2 st=$OUT/stage/g-$1
    mkdir -p "$st"; cp -r "$src/$top" "$st/ssx3-game-$id"
    { cat "$STANDIN"; printf 'SSX3PLUS-TEST-GAME %s\n' "$tag"; } > "$st/ssx3-game-$id/ssx3.exe"
    printf '\nTest game %s\n' "$tag" >> "$st/ssx3-game-$id/README.txt"
    $RM release-txt "$st/ssx3-game-$id/release.txt" "$id" "TEST ${id%%-*} ($tag)" "$CONV" >/dev/null
    $RM zip "$st" "$OUT/zips/ssx3-game-$id.zip"
}
game "$G1" G1; game "$G2" G2
for v in "$V0" "$V1" "$V2"; do $RM launcher-zip "$PUB/$v" "$v" "$OUT/zips/ssx3-launcher-$v.zip"; done

sign() {   # sign DIR KEY: manifest.json -> manifest.sig -> manifest.txt (the envelope)
    openssl dgst -sha256 -sign "$2" -out "$1/manifest.sig" "$1/manifest.json"
    $RM envelope "$1/manifest.json" "$1/manifest.sig" "$1/manifest.txt" >/dev/null
}
release() {   # release NAME SEQ GAME LAUNCHER
    local d=$OUT/$1 gid=$3 v=$4
    mkdir -p "$d"
    $RM write "$d/manifest.json" --channel alpha --game-id "$gid" --label "TEST ${gid%%-*}" --converter "$CONV" \
        --launcher-version "$v" --seq "$2" --game-zip "$OUT/zips/ssx3-game-$gid.zip" \
        --launcher-zip "$OUT/zips/ssx3-launcher-$v.zip" --issued 2026-12-14T12:00:00Z >/dev/null
    sign "$d" "$KEYS/test_a.pem"
    ln "$OUT/zips/ssx3-game-$gid.zip" "$OUT/zips/ssx3-launcher-$v.zip" "$d/"
}
release r1 1 "$G1" "$V0"
release r2 2 "$G2" "$V0"
release r3 3 "$G2" "$V1"
mkdir -p "$OUT/r4"
$RM reissue "$OUT/r1/manifest.json" "$OUT/r4/manifest.json" --seq 4 --issued 2026-12-14T13:00:00Z >/dev/null
sign "$OUT/r4" "$KEYS/test_a.pem"; ln "$OUT/zips/ssx3-game-$G1.zip" "$OUT/zips/ssx3-launcher-$V0.zip" "$OUT/r4/"
release r5 5 "$G2" "$V2"
printf 'The SSX3+ launcher tests: a stand-in README.\n' > "$OUT/stage/README.txt"
for r in r1 r2 r3; do
    gid=$(python3 -I -c "import json,sys; print(json.load(open(sys.argv[1]))['game']['id'])" "$OUT/$r/manifest.json")
    v=$(python3 -I -c "import json,sys; print(json.load(open(sys.argv[1]))['launcher']['version'])" "$OUT/$r/manifest.json")
    $RM first-install "$OUT/first-$r.zip" --envelope "$OUT/$r/manifest.txt" --game-zip "$OUT/zips/ssx3-game-$gid.zip" \
        --launcher-zip "$OUT/zips/ssx3-launcher-$v.zip" --readme "$OUT/stage/README.txt"
done
for r in r1 r2 r3 r4 r5; do $RM check "$OUT/$r/manifest.json" --zips "$OUT/$r" >/dev/null && echo "make_releases: $r OK"; done
rm -rf "$OUT/stage"
echo r1 > "$OUT/current"
ls -l "$OUT/zips" | awk 'NR > 1 { print "  " $5, $9 }'
