#!/usr/bin/env python3
"""Track import T6: a contact sheet, many frame dumps on one PNG grid (notes/tracks/TRICKY.md 12).

    python3 -I tools/tracks/contact_sheet.py OUT.png FRAME.png[=LABEL] ... [--cols 3] [--scale 4] [--title TEXT]

Each frame (an 8-bit RGB or RGBA PNG, as SSX3_FRAME_DIR writes them) is shrunk by --scale (a box filter), labelled
with LABEL (default: the file's name) in a small built-in font, and placed row by row; --title heads the sheet. The
frames are game output from the user's disc: write the sheet to scratch or a gitignored folder, never to git. Standard
library only (zlib); the output is byte-reproducible.
"""
import argparse
import struct
import sys
import zlib
from pathlib import Path

# A 3 x 5 font: 15 bits per glyph, row by row from the top, the high bit of each row on the left.
FONT = {
    "0": 0x7B6F, "1": 0x2C97, "2": 0x73E7, "3": 0x73CF, "4": 0x5BC9, "5": 0x79CF, "6": 0x79EF, "7": 0x7249,
    "8": 0x7BEF, "9": 0x7BCF, "A": 0x2BED, "B": 0x6BAE, "C": 0x7927, "D": 0x6B6E, "E": 0x79A7, "F": 0x79A4,
    "G": 0x796F, "H": 0x5BED, "I": 0x7497, "J": 0x126A, "K": 0x5BAD, "L": 0x4927, "M": 0x5FED, "N": 0x7B6D,
    "O": 0x2B6A, "P": 0x6BA4, "Q": 0x2B73, "R": 0x6BAD, "S": 0x388E, "T": 0x7492, "U": 0x5B6F, "V": 0x5B6A,
    "W": 0x5BFD, "X": 0x5AAD, "Y": 0x5A92, "Z": 0x72A7, " ": 0, "-": 0x01C0, ":": 0x0410, ".": 0x0002,
    "/": 0x12A4, "_": 0x0007, "(": 0x2922, ")": 0x2252, ",": 0x0014, "+": 0x05D0, "%": 0x4AA5,
}
GLYPH_SCALE = 3         # each font pixel drawn as 3 x 3
LABEL_H = 5 * GLYPH_SCALE + 6
GAP = 6
BACK = (24, 24, 24)
INK = (235, 235, 235)


class PngError(ValueError):
    pass


def read_png(path):
    """(width, height, rows of RGB bytes) of an 8-bit, non-interlaced RGB / RGBA / grey PNG."""
    data = Path(path).read_bytes()
    if data[:8] != b"\x89PNG\r\n\x1a\n":
        raise PngError("%s: not a PNG" % path)
    pos, idat, hdr = 8, [], None
    while pos < len(data):
        n, kind = struct.unpack(">I4s", data[pos:pos + 8])
        body = data[pos + 8:pos + 8 + n]
        if kind == b"IHDR":
            hdr = struct.unpack(">IIBBBBB", body)
        elif kind == b"IDAT":
            idat.append(body)
        elif kind == b"IEND":
            break
        pos += 12 + n
    if not hdr:
        raise PngError("%s: no IHDR" % path)
    w, h, depth, ctype, _, _, interlace = hdr
    bpp = {0: 1, 2: 3, 6: 4}.get(ctype)
    if depth != 8 or bpp is None or interlace:
        raise PngError("%s: only 8-bit grey / RGB / RGBA, not interlaced" % path)
    raw = zlib.decompress(b"".join(idat))
    stride = w * bpp
    rows, prev = [], bytearray(stride)
    for y in range(h):
        f, line = raw[y * (stride + 1)], bytearray(raw[y * (stride + 1) + 1:(y + 1) * (stride + 1)])
        if f == 1:
            for i in range(bpp, stride):
                line[i] = (line[i] + line[i - bpp]) & 0xFF
        elif f == 2:
            for i in range(stride):
                line[i] = (line[i] + prev[i]) & 0xFF
        elif f == 3:
            for i in range(stride):
                line[i] = (line[i] + ((line[i - bpp] if i >= bpp else 0) + prev[i]) // 2) & 0xFF
        elif f == 4:
            for i in range(stride):
                a, b, c = (line[i - bpp] if i >= bpp else 0), prev[i], (prev[i - bpp] if i >= bpp else 0)
                p = a + b - c
                pa, pb, pc = abs(p - a), abs(p - b), abs(p - c)
                line[i] = (line[i] + (a if pa <= pb and pa <= pc else b if pb <= pc else c)) & 0xFF
        elif f != 0:
            raise PngError("%s: filter %d" % (path, f))
        prev = line
        if bpp == 3:
            rows.append(bytes(line))
        elif bpp == 4:
            rows.append(bytes(b for i in range(0, stride, 4) for b in line[i:i + 3]))
        else:
            rows.append(bytes(v for v in line for _ in range(3)))
    return w, h, rows


def shrink(w, h, rows, k):
    """The image shrunk k times in each axis by averaging k x k boxes: (width, height, rows)."""
    nw, nh = w // k, h // k
    out = []
    for y in range(nh):
        acc = [0] * (nw * 3)
        for dy in range(k):
            r = rows[y * k + dy]
            for x in range(nw):
                base = x * k * 3
                for dx in range(k):
                    o = base + dx * 3
                    acc[3 * x] += r[o]
                    acc[3 * x + 1] += r[o + 1]
                    acc[3 * x + 2] += r[o + 2]
        n = k * k
        out.append(bytes((v + n // 2) // n for v in acc))
    return nw, nh, out


def draw_text(canvas, cw, x0, y0, text):
    """Writes @p text (upper-cased; unknown characters as spaces) into the RGB canvas rows at (x0, y0)."""
    x = x0
    for ch in text.upper():
        bits = FONT.get(ch, 0)
        for gy in range(5):
            for gx in range(3):
                if bits >> (14 - (gy * 3 + gx)) & 1:
                    for sy in range(GLYPH_SCALE):
                        row = canvas[y0 + gy * GLYPH_SCALE + sy]
                        for sx in range(GLYPH_SCALE):
                            px = x + gx * GLYPH_SCALE + sx
                            if 0 <= px < cw:
                                row[3 * px:3 * px + 3] = bytes(INK)
        x += 4 * GLYPH_SCALE


def write_png(path, w, h, rows):
    raw = b"".join(b"\x00" + bytes(r) for r in rows)

    def chunk(kind, body):
        return struct.pack(">I", len(body)) + kind + body + struct.pack(">I", zlib.crc32(kind + body) & 0xFFFFFFFF)
    Path(path).write_bytes(b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", struct.pack(">IIBBBBB", w, h, 8, 2, 0, 0, 0)) +
                           chunk(b"IDAT", zlib.compress(raw, 9)) + chunk(b"IEND", b""))


def sheet(out, frames, cols, scale, title):
    tiles = []
    for spec in frames:
        path, _, label = spec.partition("=")
        w, h, rows = shrink(*read_png(path), scale)
        tiles.append((w, h, rows, label or Path(path).stem))
    tw, th = max(t[0] for t in tiles), max(t[1] for t in tiles)
    nrows = (len(tiles) + cols - 1) // cols
    head = LABEL_H if title else 0
    cw = GAP + cols * (tw + GAP)
    ch = GAP + head + nrows * (th + LABEL_H + GAP)
    canvas = [bytearray(bytes(BACK) * cw) for _ in range(ch)]
    if title:
        draw_text(canvas, cw, GAP, GAP, title)
    for i, (w, h, rows, label) in enumerate(tiles):
        x0 = GAP + (i % cols) * (tw + GAP)
        y0 = GAP + head + (i // cols) * (th + LABEL_H + GAP)
        draw_text(canvas, cw, x0, y0 + 2, label)
        for y in range(h):
            canvas[y0 + LABEL_H + y][3 * x0:3 * (x0 + w)] = rows[y]
    write_png(out, cw, ch, canvas)
    return cw, ch


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("out")
    ap.add_argument("frames", nargs="+", help="FRAME.png or FRAME.png=LABEL")
    ap.add_argument("--cols", type=int, default=3)
    ap.add_argument("--scale", type=int, default=4)
    ap.add_argument("--title", default="")
    args = ap.parse_args(argv)
    try:
        w, h = sheet(args.out, args.frames, max(1, args.cols), max(1, args.scale), args.title)
    except (OSError, PngError, zlib.error) as e:
        print("error: %s" % e, file=sys.stderr)
        return 1
    print("%s: %d x %d, %d frames" % (args.out, w, h, len(args.frames)))
    return 0


if __name__ == "__main__":
    sys.exit(main())
