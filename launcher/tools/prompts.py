#!/usr/bin/env python3
"""The launcher's controller prompts (round LC1): the six pictures it shows (the four face buttons, L1 and R1) of each
controller family, cut from the game's own prompt atlases (pc/assets/prompts, made by the workspace's
tools/port/prompt_atlas.py from juliocacko's "FREE Input Prompts Pack", CC0 1.0 Universal; that folder's README.md).

    python3 -I launcher/tools/prompts.py ATLAS_DIR OUT.png

OUT.png: 6 columns x 4 rows of 128-pixel cells; the columns A B X Y L1 R1 (Cross Circle Square Triangle on a
PlayStation controller), the rows xbox, ps4, ps5, switch (Pad/PadPrompts.cs reads them). Only the standard library.
The output is committed (src/SSX3Plus.Launcher/Assets/Prompts/pads.png), so a build needs neither the atlases (not in
git) nor this script.
"""
import struct
import sys
import zlib
from pathlib import Path

CELL, COLS = 128, 4                         # the atlases' (prompt_atlas.py)
ROWS = ("xbox", "ps4", "ps5", "switch")
CELLS = (0, 1, 2, 3, 9, 10)                 # A B X Y, L1, R1


def read_png(path):
    """(width, height, rows of RGBA bytes) of an 8-bit RGBA, non-interlaced PNG."""
    data = path.read_bytes()
    if data[:8] != b"\x89PNG\r\n\x1a\n":
        sys.exit(f"prompts: {path} is not a PNG")
    at, idat, w, h = 8, b"", 0, 0
    while at < len(data):
        n, kind = struct.unpack(">I4s", data[at:at + 8])
        body = data[at + 8:at + 8 + n]
        if kind == b"IHDR":
            w, h, depth, colour, _, _, interlace = struct.unpack(">IIBBBBB", body)
            if (depth, colour, interlace) != (8, 6, 0):
                sys.exit(f"prompts: {path}: not 8-bit RGBA")
        elif kind == b"IDAT":
            idat += body
        at += 12 + n
    raw, stride = zlib.decompress(idat), w * 4
    rows, prev = [], bytearray(stride)
    for y in range(h):
        f = raw[y * (stride + 1)]
        line = bytearray(raw[y * (stride + 1) + 1:(y + 1) * (stride + 1)])
        for i in range(stride):
            a = line[i - 4] if i >= 4 else 0
            b, c = prev[i], prev[i - 4] if i >= 4 else 0
            if f == 1:
                p = a
            elif f == 2:
                p = b
            elif f == 3:
                p = (a + b) // 2
            elif f == 4:
                e = a + b - c
                pa, pb, pc = abs(e - a), abs(e - b), abs(e - c)
                p = a if pa <= pb and pa <= pc else b if pb <= pc else c
            else:
                p = 0
            line[i] = (line[i] + p) & 255
        rows.append(line)
        prev = line
    return w, h, rows


def write_png(path, w, rows):
    def chunk(kind, body):
        return struct.pack(">I", len(body)) + kind + body + struct.pack(">I", zlib.crc32(kind + body))
    out, prev = bytearray(), bytes(w * 4)
    for r in rows:                          # filter 2 (up): small, and no per-row choice to depend on
        out.append(2)
        out += bytes((x - y) & 255 for x, y in zip(r, prev))
        prev = r
    path.write_bytes(b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", struct.pack(">IIBBBBB", w, len(rows), 8, 6, 0, 0, 0))
                     + chunk(b"IDAT", zlib.compress(bytes(out), 9)) + chunk(b"IEND", b""))


def main():
    if len(sys.argv) != 3:
        sys.exit(__doc__)
    rows = []
    for family in ROWS:
        w, h, px = read_png(Path(sys.argv[1]) / f"prompts_{family}.png")
        if w != CELL * COLS or h != CELL * COLS:
            sys.exit(f"prompts: prompts_{family}.png is {w} x {h}")
        for y in range(CELL):
            line = bytearray()
            for c in CELLS:
                x0, y0 = c % COLS * CELL, c // COLS * CELL
                line += px[y0 + y][x0 * 4:(x0 + CELL) * 4]
            rows.append(line)
    write_png(Path(sys.argv[2]), CELL * len(CELLS), rows)
    print(f"prompts: {sys.argv[2]}: {len(CELLS)} x {len(ROWS)} cells of {CELL}")


main()
