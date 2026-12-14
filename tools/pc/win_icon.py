#!/usr/bin/env python3
"""win_icon.py: the Windows exe's icon, SSX3+'s logo (round DF; docs/port/WIN32.md, "Resources").

The art is the brand's (tools/pc/brand/README.md): ssx3plus_<N>.png, an exact rendering for each icon size, 16 to 48
the simplified badge, 64 and up the full one (8-bit RGBA PNGs with transparent cut corners). This script packs 16,
24, 32, 48, 64 and 256 into an .ico: 32-bit BMP entries (with the 1-bit mask), the 256 PNG as it is. Standard library
only; deterministic (host_build.py runs it at each Windows link, through host_win32.resources, which packs again only
when the script or the art changes).

    win_icon.py BRAND_DIR OUT.ico
"""
import struct
import sys
import zlib
from pathlib import Path

SIZES = (16, 24, 32, 48, 64, 256)


def png_read(path: Path) -> tuple:
    """A non-interlaced 8-bit RGB / RGBA PNG -> (width, height, RGBA bytes, top-down)."""
    b = path.read_bytes()
    if b[:8] != b"\x89PNG\r\n\x1a\n":
        sys.exit(f"{path}: not a PNG")
    pos, idat, w = 8, b"", 0
    while pos < len(b):
        n, tag = struct.unpack_from(">I4s", b, pos)
        data = b[pos + 8:pos + 8 + n]
        if tag == b"IHDR":
            w, h, depth, ctype, _, _, inter = struct.unpack(">IIBBBBB", data)
            if depth != 8 or ctype not in (2, 6) or inter:
                sys.exit(f"{path}: needs 8-bit RGB or RGBA, not interlaced (depth {depth}, colour type {ctype})")
        elif tag == b"IDAT":
            idat += data
        pos += 12 + n
    bpp = 4 if ctype == 6 else 3
    raw, stride = zlib.decompress(idat), w * bpp
    out, prev, i = bytearray(), bytearray(stride), 0
    for _ in range(h):
        f, row = raw[i], bytearray(raw[i + 1:i + 1 + stride])
        i += 1 + stride
        for x in range(stride):
            a = row[x - bpp] if x >= bpp else 0
            c = prev[x - bpp] if x >= bpp else 0
            up = prev[x]
            if f == 1:
                row[x] = (row[x] + a) & 255
            elif f == 2:
                row[x] = (row[x] + up) & 255
            elif f == 3:
                row[x] = (row[x] + ((a + up) >> 1)) & 255
            elif f == 4:
                p = a + up - c
                pa, pb, pc = abs(p - a), abs(p - up), abs(p - c)
                row[x] = (row[x] + (a if pa <= pb and pa <= pc else up if pb <= pc else c)) & 255
        prev = row
        if bpp == 4:
            out += row
        else:
            for x in range(w):
                out += row[x * 3:x * 3 + 3] + b"\xff"
    return w, h, bytes(out)


def bmp(size: int, rgba: bytes) -> bytes:
    """An icon entry's DIB: BITMAPINFOHEADER (height doubled), BGRA rows bottom-up, then the 1-bit AND mask."""
    head = struct.pack("<IiiHHIIiiII", 40, size, size * 2, 1, 32, 0, 0, 0, 0, 0, 0)
    pix, mask = bytearray(), bytearray()
    stride = ((size + 31) // 32) * 4
    for y in range(size - 1, -1, -1):
        bits = bytearray(stride)
        for x in range(size):
            r, g, b, a = rgba[(y * size + x) * 4:(y * size + x) * 4 + 4]
            pix += bytes((b, g, r, a))
            if a == 0:
                bits[x // 8] |= 0x80 >> (x % 8)
        mask += bits
    return head + bytes(pix) + bytes(mask)


def images(brand: Path) -> dict:
    """size -> (the PNG's bytes, RGBA top-down) for every size in SIZES."""
    res = {}
    for s in SIZES:
        path = brand / f"ssx3plus_{s}.png"
        w, h, rgba = png_read(path)
        if (w, h) != (s, s):
            sys.exit(f"{path}: {w} x {h}, not {s} x {s}")
        res[s] = path.read_bytes(), rgba
    return res


def ico(brand: Path) -> bytes:
    imgs = images(brand)
    entries = [(s, imgs[s][0] if s >= 256 else bmp(s, imgs[s][1])) for s in SIZES]
    off = 6 + 16 * len(entries)
    dirs, blobs = b"", b""
    for s, data in entries:
        dirs += struct.pack("<BBBBHHII", s % 256, s % 256, 0, 0, 1, 32, len(data), off + len(blobs))
        blobs += data
    return struct.pack("<HHH", 0, 1, len(entries)) + dirs + blobs


def main():
    if len(sys.argv) != 3 or sys.argv[1].startswith("-"):
        sys.exit(__doc__)
    Path(sys.argv[2]).write_bytes(ico(Path(sys.argv[1])))


if __name__ == "__main__":
    main()
