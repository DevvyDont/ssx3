#!/usr/bin/env bash
# Port layer P1 (docs/port/PORT_LAYER.md decision 2 / 3): fetch the pinned Windows cross toolchain and SDL3; round M1
# (docs/port/MOVIES.md): the MPEG-2 decoder; online round N3A: Monocypher.
#
#   tools/pc/fetch_deps.sh            # download (if missing), verify, unpack; idempotent
#   tools/pc/fetch_deps.sh --check    # verify what is there, download nothing
#
# Both come from their official GitHub release pages, pinned to the newest release that was at least a month old
# when pinned (2026-12-03), and are checked against the sha256 recorded here (GitHub's asset digest, re-hashed
# locally). Everything lands in DEPS (tools/pc/env.sh: SSX3_DEPS, else a workspace's refs/toolchains, else deps/
# in the checkout; gitignored): never commit it.
#   llvm-mingw  mstorsjo/llvm-mingw   20261020      ucrt, x86_64 Linux host (clang, lld, mingw-w64 headers, libc++)
#   SDL3        libsdl-org/SDL        release-3.4.18  SDL3-devel-*-mingw (i686-w64-mingw32 / x86_64 trees)
#   libmpeg2    0.5.1 (2008, the last release; GPL-2+, its COPYING stays in the unpacked tree): Debian's
#               mpeg2dec_0.5.1.orig.tar.gz, the upstream tarball byte for byte (Debian's mpeg2dec_0.5.1-11.dsc lists the
#               same sha256); libmpeg2.sourceforge.net no longer serves it. Source only: host_build.py compiles its
#               libmpeg2/*.c for each target (the movies' MPEG-2 video, host/plat/movie.cpp).
#   Monocypher  LoupVaillant/Monocypher 4.0.3 (2026-06-15; BSD-2-Clause or CC0-1.0, its LICENCE.md stays in the
#               unpacked tree): online round N3A's crypto (docs/online/TOKENS.md: connect tokens, XChaCha20-Poly1305,
#               BLAKE2b). Source only: host_build.py compiles src/monocypher.c for each target at -O2.
# Round D2 (docs/port/AA.md), with the user's permission (2026-12-04): two SDKs that are git trees, not release
# archives, so single files are fetched from raw.githubusercontent.com at the release tag's commit (the tag's
# repository is 882 MB; we need 7 files of it). Each was checked against the commit's git blob sha1 (GitHub's tree
# API) when pinned, and is checked here against its sha256.
#   DLSS        NVIDIA/DLSS v310.9.16 (2026-10-16, commit 9981c635; DLSS 4.5: presets J / K / L / M): the NGX headers,
#               the x64 static library (linked into ssx3_dlss.exe, host/dlss/), nvngx_dlss.dll (rel: shipped beside
#               the .exe; dev: NGX's debug overlay, for development only, never shipped), the licence, the programming
#               guide and the RTX UI guidelines. NVIDIA RTX SDK licence: docs/port/AA.md lists its obligations.
#   FSR 1       GPUOpen-Effects/FidelityFX-FSR v1.0.2 (2021, commit a21ffb8f; MIT): ffx_a.h, ffx_fsr1.h (EASU + RCAS),
#               compiled into the D3D11 back end's shaders (#embed); the licence text goes beside the .exe.
# Round TP (notes/tracks/PACKAGING.md): the Track Packs converter's interpreter, shipped in the release zip (never run
# here: the testers' Windows runs it, tools/pc/release.sh copies it unchanged).
#   CPython     python.org's Windows embeddable package 3.12.10 (amd64; 2025-04-08, the last 3.12 release with Windows
#               binaries: the minor version tools/tracks pins, PLAN.md R6.2, and the Linux side's 3.12); PSF licence,
#               its LICENSE.txt in the unpacked tree. The sha256 is python.org's own (the .sigstore bundle's digest).
# Paths for the build: DEPS/llvm-mingw/bin (a symlink to the unpacked release) and DEPS/SDL3/i686-w64-mingw32,
# DEPS/libmpeg2, DEPS/dlss, DEPS/fsr1, DEPS/monocypher, DEPS/python-embed.
set -euo pipefail

. "$(dirname "${BASH_SOURCE[0]}")/env.sh"      # FORK, WS, DEPS, HARNESS, iso_path (tools/pc/env.sh)
DEST=$DEPS
DL="$DEST/dl"
CHECK_ONLY=0
[[ "${1:-}" == "--check" ]] && CHECK_ONLY=1

# name|url|sha256|unpacked dir|link name
DEPS=(
  "llvm-mingw-20261020-ucrt-ubuntu-22.04-x86_64.tar.xz|https://github.com/mstorsjo/llvm-mingw/releases/download/\
20261020/llvm-mingw-20261020-ucrt-ubuntu-22.04-x86_64.tar.xz|\
55064b60b991a1e1e8090b8c2f84e82b22cfe5903d12c159d65064cf5e8ae335|llvm-mingw-20261020-ucrt-ubuntu-22.04-x86_64|\
llvm-mingw"
  "SDL3-devel-3.4.18-mingw.tar.gz|https://github.com/libsdl-org/SDL/releases/download/release-3.4.18/\
SDL3-devel-3.4.18-mingw.tar.gz|049b9dd711e3fb3f8d84feb998dfec54a75e17cf539c4a80ff4d058d839771cf|SDL3-3.4.18|SDL3"
  "mpeg2dec_0.5.1.orig.tar.gz|https://deb.debian.org/debian/pool/main/m/mpeg2dec/mpeg2dec_0.5.1.orig.tar.gz|\
dee22e893cb5fc2b2b6ebd60b88478ab8556cb3b93f9a0d7ce8f3b61851871d4|libmpeg2-0.5.1|libmpeg2"
  "monocypher-4.0.3.tar.gz|https://github.com/LoupVaillant/Monocypher/releases/download/4.0.3/monocypher-4.0.3.tar.gz|\
8cc9bc341a66249016db9bd70e9142d8d0aef9945973744b1ac05dbc55d8ee66|monocypher-4.0.3|monocypher"
)

# Zip archives with no top-level folder (round TP): name|url|sha256|unpacked dir|link name
ZIPS=(
  "python-3.12.10-embed-amd64.zip|https://www.python.org/ftp/python/3.12.10/python-3.12.10-embed-amd64.zip|\
4acbed6dd1c744b0376e3b1cf57ce906f9dc9e95e68824584c8099a63025a3c3|python-3.12.10-embed-amd64|python-embed"
)

# Single files: dir|raw base URL (the commit)|link name, then its files as link|path|sha256 lines
DLSS_RAW=https://raw.githubusercontent.com/NVIDIA/DLSS/9981c6350dc58c0ce21f024fd65e31e851c31689
FSR1_RAW=https://raw.githubusercontent.com/GPUOpen-Effects/FidelityFX-FSR/a21ffb8f6c13233ba336352bdff293894c706575
FILESETS=("dlss-310.9.16|$DLSS_RAW|dlss" "fsr1-1.0.2|$FSR1_RAW|fsr1")
FILES=(
  "dlss|LICENSE.txt|d4216e39ebef5f9b50a6712ebb37beeb5379862a67733a9999c651f21592aaf0"
  "dlss|include/nvsdk_ngx.h|dc38e7467cf415379c9d12ae1b6e4a494c453ed92720fb53e92aecb523e7b848"
  "dlss|include/nvsdk_ngx_defs.h|ea23f33497cd274860d1c25a97644fce807dcb0037c594547203343103fad03e"
  "dlss|include/nvsdk_ngx_params.h|943bc8cc5cdae03b6303016fbad3183636f2335ae27a2d18776798c3b4efabbc"
  "dlss|include/nvsdk_ngx_helpers.h|5bcbadfe7478b802cf6d3aca4dc5ddd7d0889b99726e69c63f9e9bd555f44471"
  "dlss|include/nvsdk_ngx_helpers_d3d.h|ec75224f36ed6580baaf250fa83620405ad81a1d98c2c436654a0c9cf6a6b8ba"
  "dlss|lib/Windows_x86_64/x64/nvsdk_ngx_s.lib|7b9a5239c1145af5f645ab472aa066f9ea79db36ac819562312aae69d65f3765"
  "dlss|lib/Windows_x86_64/rel/nvngx_dlss.dll|d00b5b0ab29c3ca101b70c3a5ecb3a01b7ef33766a3383a28a18623083e6123e"
  "dlss|lib/Windows_x86_64/dev/nvngx_dlss.dll|90f2f70d4d48978e0314900e85ef2e74dc79113c0a4e6b9841a1e50a1bf2b940"
  "dlss|doc/DLSS_Programming_Guide_Release.pdf|dca4d2e68ccedc04a431803595867a893474b1cce033e65a41e9eab9f6b436f8"
  "dlss|doc/RTX UI Developer Guidelines.pdf|33ece89ff05e2ac0ce747ec467d4780314711aee532673fe6dfcc6cecd40e7d2"
  "fsr1|license.txt|db089274ce766da70f5b7d791029c3486f9f9e27c8c79c652689603d3192e802"
  "fsr1|ffx-fsr/ffx_a.h|f60e2722fcd13989523b9164d776ab382b3692791767f3bf8bb19967f763f3fb"
  "fsr1|ffx-fsr/ffx_fsr1.h|93c3922362ea7fc99cbcc698ca30c98de4f8c246d1fbb0b09e015ddef38ce3a5"
)

# inside a git checkout (the fork's deps/, the workspace's refs/toolchains), DEST must be gitignored there
ign=0; git -C "$(dirname "$DEST")" check-ignore -q "$DEST/x" 2> /dev/null || ign=$?
[ "$ign" != 1 ] || { echo "$DEST is not gitignored: refusing" >&2; exit 1; }
mkdir -p "$DL"

for d in "${DEPS[@]}"; do
  IFS='|' read -r name url sum dir link <<<"$d"
  f="$DL/$name"
  if [[ ! -f "$f" ]] || ! echo "$sum  $f" | sha256sum -c --quiet - 2>/dev/null; then
    if (( CHECK_ONLY )); then echo "$name: missing or bad checksum" >&2; exit 1; fi
    echo "downloading $name"
    curl -fsSL --retry 3 -o "$f.part" "$url"
    echo "$sum  $f.part" | sha256sum -c --quiet - || { echo "$name: sha256 mismatch" >&2; rm -f "$f.part"; exit 1; }
    mv "$f.part" "$f"
  fi
  if [[ ! -f "$DEST/$dir/.unpacked" ]]; then
    if (( CHECK_ONLY )); then echo "$name: not unpacked" >&2; exit 1; fi
    # each archive unpacks into a fresh directory of its own, then moves into place
    tmp="$(mktemp -d "$DEST/.unpack.XXXXXX")"
    tar -xf "$f" -C "$tmp"
    [[ -d "$tmp/$dir" ]] || { echo "$name: expected top-level $dir" >&2; exit 1; }
    rm -rf "${DEST:?}/$dir"
    mv "$tmp/$dir" "$DEST/$dir"
    rmdir "$tmp"
    touch "$DEST/$dir/.unpacked"
  fi
  ln -sfn "$dir" "$DEST/$link"
  echo "$link: $DEST/$dir (sha256 ok)"
done

for d in "${ZIPS[@]}"; do
  IFS='|' read -r name url sum dir link <<<"$d"
  f="$DL/$name"
  if [[ ! -f "$f" ]] || ! echo "$sum  $f" | sha256sum -c --quiet - 2>/dev/null; then
    if (( CHECK_ONLY )); then echo "$name: missing or bad checksum" >&2; exit 1; fi
    echo "downloading $name"
    curl -fsSL --retry 3 -o "$f.part" "$url"
    echo "$sum  $f.part" | sha256sum -c --quiet - || { echo "$name: sha256 mismatch" >&2; rm -f "$f.part"; exit 1; }
    mv "$f.part" "$f"
  fi
  if [[ ! -f "$DEST/$dir/.unpacked" ]]; then
    if (( CHECK_ONLY )); then echo "$name: not unpacked" >&2; exit 1; fi
    tmp="$(mktemp -d "$DEST/.unpack.XXXXXX")"
    python3 -I -m zipfile -e "$f" "$tmp/$dir"
    rm -rf "${DEST:?}/$dir"
    mv "$tmp/$dir" "$DEST/$dir"
    rmdir "$tmp"
    touch "$DEST/$dir/.unpacked"
  fi
  ln -sfn "$dir" "$DEST/$link"
  echo "$link: $DEST/$dir (sha256 ok)"
done

for s in "${FILESETS[@]}"; do
  IFS='|' read -r dir base link <<<"$s"
  for e in "${FILES[@]}"; do
    IFS='|' read -r fdir path sum <<<"$e"
    [[ "$fdir" == "$link" ]] || continue
    f="$DEST/$dir/$path"
    if [[ ! -f "$f" ]] || ! echo "$sum  $f" | sha256sum -c --quiet - 2>/dev/null; then
      if (( CHECK_ONLY )); then echo "$dir/$path: missing or bad checksum" >&2; exit 1; fi
      echo "downloading $dir/$path"
      mkdir -p "$(dirname "$f")"
      curl -fsSL --retry 3 -o "$f.part" "$base/${path// /%20}"
      if ! echo "$sum  $f.part" | sha256sum -c --quiet -; then
        echo "$dir/$path: sha256 mismatch" >&2; rm -f "$f.part"; exit 1
      fi
      mv "$f.part" "$f"
    fi
  done
  ln -sfn "$dir" "$DEST/$link"
  echo "$link: $DEST/$dir (sha256 ok)"
done
