#!/usr/bin/env bash
# Round WB0 (WEB.md 6.4, D-WEB8): rebuild the site's self-hosted fonts in src/Ssx3Web/wwwroot/fonts/ from pinned
# sources. The outputs are committed; run this only to change them.
#
#   web/tools/fonts.sh
#
# Sources: github.com/google/fonts at commit 021c06b7 (2026-12-10), checked against the sha256 below.
#   Audiowide  (SIL OFL 1.1, Reserved Font Name "Audiowide"): copied unmodified, as TrueType. Subsetting or
#              converting it would make a Modified Version, which may not use the reserved name (OFL condition 3).
#   Saira      (SIL OFL 1.1, no Reserved Font Name): instanced to normal width, then subset to Latin and saved as
#              WOFF2 with fontTools: the roman as a variable font over weights 400-800, the italic as a static 800
#              (the numerals' face, WEB.md 6.4).
# Each font's licence is copied beside it (OFL-*.txt) and listed on the site's notices page.
# fontTools 4.69.1 and brotli 1.2.1 come from PyPI into a virtual env in DEPS (tools/pc/env.sh).
set -euo pipefail

WEB=$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)
. "$WEB/../tools/pc/env.sh"      # DEPS
OUT=$WEB/src/Ssx3Web/wwwroot/fonts
RAW=https://raw.githubusercontent.com/google/fonts/021c06b794de30df58b379887af96d0f2c7ac6a5
SRC=$DEPS/web-fonts/src
VENV=$DEPS/web-fonts/venv

# local name|path in google/fonts|sha256
FILES=(
    "Audiowide-Regular.ttf|ofl/audiowide/Audiowide-Regular.ttf|\
c7c0f2b0f6fad8c623e31772ce79f94a4edb9321ffce9fce978ea892d20ae730"
    "OFL-Audiowide.txt|ofl/audiowide/OFL.txt|4fe01b13ffb41faa8f030d84843a95dab32792dfeeca7c072abbfd3f4d6896ad"
    "Saira[wdth,wght].ttf|ofl/saira/Saira%5Bwdth,wght%5D.ttf|\
9d050fc5a01c85f74c4257c207d50b55d1e40c37308c642f974a2c5003231dde"
    "Saira-Italic[wdth,wght].ttf|ofl/saira/Saira-Italic%5Bwdth,wght%5D.ttf|\
965972c2543b72948aedb55fae36e23175661d0f9d2d8d7f14a1009e466912f8"
    "OFL-Saira.txt|ofl/saira/OFL.txt|f2665d4718b452b3818a877191355ac884a6b9b419d35408fe7ee487e9e8f30f"
)

mkdir -p "$SRC" "$OUT"
for f in "${FILES[@]}"; do
    IFS='|' read -r name path sum <<<"$f"
    if [ ! -f "$SRC/$name" ] || ! echo "$sum  $SRC/$name" | sha256sum -c --status; then
        curl -fsSL -o "$SRC/$name.part" "$RAW/$path" && mv "$SRC/$name.part" "$SRC/$name"
    fi
    echo "$sum  $SRC/$name" | sha256sum -c --status || { echo "fonts: sha256 mismatch: $name" >&2; exit 1; }
done

if [ ! -x "$VENV/bin/pyftsubset" ]; then
    python3 -m venv "$VENV"
    "$VENV/bin/pip" install -q fonttools==4.69.1 brotli==1.2.1
fi

# Google Fonts' "latin" range, plus the arrows.
LATIN="U+0000-00FF,U+0131,U+0152-0153,U+02BB-02BC,U+02C6,U+02DA,U+02DC,U+0304,U+0308,U+0329,U+2000-206F,\
U+20AC,U+2122,U+2190-2193,U+2212,U+2215,U+FEFF,U+FFFD"
TMP=$(mktemp -d)
trap 'rm -rf "$TMP"' EXIT
"$VENV/bin/fonttools" varLib.instancer -q -o "$TMP/roman.ttf" "$SRC/Saira[wdth,wght].ttf" wdth=100 wght=400:800
"$VENV/bin/fonttools" varLib.instancer -q -o "$TMP/italic.ttf" "$SRC/Saira-Italic[wdth,wght].ttf" wdth=100 wght=800
for v in roman:Saira-Latin.woff2 italic:Saira-Latin-Italic-800.woff2; do
    "$VENV/bin/pyftsubset" "$TMP/${v%%:*}.ttf" --unicodes="$LATIN" --layout-features='*' --flavor=woff2 \
        --output-file="$OUT/${v#*:}"
done
cp "$SRC/Audiowide-Regular.ttf" "$SRC/OFL-Audiowide.txt" "$SRC/OFL-Saira.txt" "$OUT/"
ls -l "$OUT"
