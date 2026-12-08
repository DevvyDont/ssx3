#!/usr/bin/env bash
# Download the PS2 compilers into tools/cc/ (gitignored), each checked against its pinned sha1. Idempotent: a
# compiler that is already there is skipped. Nothing is left behind in /tmp. Sources and licences:
# tools/cc/README.md.
#   eegcc-2.95.3-V1.36   SN Systems' ee-gcc 2.95.3 (SN BUILD v1.36), the game's compiler (Windows; runs under Wine)
#   eegcc-2.95.3-114     SN ee-gcc 2.95.3 build 114: one EA library unit (configure.py UNIT_CC)
#   ee-gcc2.9-991111-01  Sony's ee-gcc 2.9-ee-991111-01 (Linux i386): the SDK and runtime library units
#                        (configure.py UNIT_CC_NATIVE)
# configure.py derives the rest on its first run: the vec_mark copy of V1.36 (tools/patch_vecmark.py) and the
# assemblers' chunk-size patch (tools/patch_as_chunk.py).
set -euo pipefail

TOP=$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)
CC_DIR=$TOP/tools/cc
DECOMPME=https://github.com/decompme/compilers/releases/download/compilers

# dir|url|sha1|a file the finished tree has
COMPILERS=(
  "eegcc-2.95.3-V1.36|https://github.com/AngheloAlf/SN-Systems-ProDG_for_PS2_3.01/releases/download/1/\
eegcc_2.95.3_sn_v1.36.tar.gz|c83e5ae344d2b2abc1348056dfb1b944e4257233|bin/ee-gcc2953.exe"
  "eegcc-2.95.3-114|$DECOMPME/ee-gcc2.95.3-114.tar.gz|f6b8dde1aa3280950b13bb0e7611d91323af6718|bin/ee-gcc2953.exe"
  "ee-gcc2.9-991111-01|$DECOMPME/ee-gcc2.9-991111-01.tar.xz|9d18c4bdf501c4ce0162591bf7a2dec8ef15b4e9|bin/ee-gcc"
)

if command -v curl > /dev/null; then fetch() { curl -fsSL -o "$2" "$1"; }
elif command -v wget > /dev/null; then fetch() { wget -qO "$2" "$1"; }
else echo "setup.sh: needs curl or wget" >&2; exit 1
fi

TMP=$(mktemp -d)
trap 'rm -rf -- "${TMP:?}"' EXIT
mkdir -p "$CC_DIR"

for entry in "${COMPILERS[@]}"; do
    IFS='|' read -r dir url sha1 marker <<< "$entry"
    dest=$CC_DIR/$dir
    if [ -e "$dest/$marker" ]; then
        echo "$dir: already there"
        continue
    fi
    name=$(basename "$url")
    echo "Downloading $name..."
    fetch "$url" "$TMP/$name"
    if ! echo "$sha1  $TMP/$name" | sha1sum -c --status -; then
        echo "setup.sh: $name: sha1 mismatch (expected $sha1); the download changed, nothing installed" >&2
        exit 1
    fi
    echo "Extracting $name into tools/cc/$dir..."
    rm -rf -- "${TMP:?}/x" && mkdir "$TMP/x"
    tar -xf "$TMP/$name" -C "$TMP/x"
    # configure.py runs every SN driver as bin/ee-gcc2953.exe; the decomp.me build 114 names it ee-gcc.exe
    if [ "$dir" = eegcc-2.95.3-114 ]; then ln -s ee-gcc.exe "$TMP/x/bin/ee-gcc2953.exe"; fi
    [ -e "$TMP/x/$marker" ] || { echo "setup.sh: $name has no $marker" >&2; exit 1; }
    rm -rf -- "${dest:?}"
    mv "$TMP/x" "$dest"
    rm -f -- "$TMP/$name"
done
echo "Compilers ready in tools/cc."
