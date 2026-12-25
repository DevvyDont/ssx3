#!/usr/bin/env python3
"""Reference converter: SSX 3 PS2 textures (EA shape files) -> RGBA8 PNGs.

    python3 tools/pc/tex_convert.py SRC... -o OUTDIR [--iso ISO] [--mips] [--raw-alpha] [--list]
    python3 tools/pc/tex_convert.py --selftest

SRC is one of
  - a file on disk:                      DIR/DATA/UI/FE_1.SSH
  - a file inside the user's ISO:        --iso ISO DATA/UI/FE_1.SSH
  - members of a BIG archive (fnmatch):  DATA/CHAR/ELISETXP.BIG:elise_icon_0*.ssh
  - a bare SHAPE record at an offset:    FILE@0x1234   (streamed world images have no SHPS header)
Containers: SHPS shape files (also RefPack-packed whole, as the TXP.BIG members are), BIGF archives, FNTS fonts
(the glyph sheet, with the palette the game builds for it), and bare SHAPE records.

Output: OUTDIR/<container>/<index>_<name>.png (and _mipN.png with --mips). The PNGs are derived from the user's disc:
write them to a scratch directory, never to a tracked one. This tool contains no game data.

What it reproduces (docs/port/TEXTURES.md has the evidence):
  - shape types 1 (PAL4), 2 (PAL8), 3 (RGB15 -> PSMCT16), 5 (RGB32), each optionally RefPack-packed (type | 0x80);
  - the "swizzled" flag 0x2000 (texel formats INDEX8S / INDEX4S): the data is a PSMCT32 image that the game uploads
    at half / quarter size; the texels are recovered by writing it into a model of GS local memory as PSMCT32 and
    reading it back as PSMT8 / PSMT4, with the same rectangles and buffer widths cTextureMan::buildPixelUpload uses;
  - the 256-entry CLUT in GS CSM1 order (entries 8-15 and 16-23 of each 32 swapped), 16-entry CLUTs linear;
  - alpha: PS2 0x80 = 1.0; written as min(255, round(a * 255 / 128)) unless --raw-alpha; PSMCT16 alpha from the game's
    TEXA (TA0 = TA1 = 0x80, AEM 0): always opaque.
"""
import argparse
import fnmatch
import os
import struct
import sys
import zlib

# ------------------------------------------------------------------------------------------------ GS local memory
# The GS swizzles every pixel storage mode into 8 KB pages of 32 blocks (256 bytes each). The layouts below are the
# public GS User's Manual ones, written as formulas: page = 64x32 (PSMCT32), 128x64 (PSMT8), 128x128 (PSMT4) pixels.


def _blk32(bx, by):
    """Block number in a page for block column bx (0..7), row by (0..3): PSMCT32 and PSMT8."""
    return (bx & 1) | ((by & 1) << 1) | (((bx >> 1) & 1) << 2) | (((by >> 1) & 1) << 3) | ((bx >> 2) << 4)


def _blk4(bx, by):
    """PSMT4 block number for block column bx (0..3), row by (0..7): the PSMCT32 table transposed."""
    return _blk32(by, bx)


def _word32(x, y):
    """Word (0..63) of pixel (x, y) in an 8x8 PSMCT32 block: 4 columns of 8x2."""
    return ((y >> 1) << 4) | (x & 1) | ((x >> 1) << 2) | ((y & 1) << 1)


def _rot(x, y):
    """PSMT8 / PSMT4: in a column, rows 2-3 of even columns and rows 0-1 of odd ones are rotated by 4 words."""
    return (x & 7) ^ (4 if ((y >> 1) & 1) ^ ((y >> 2) & 1) else 0)


def _byte8(x, y):
    """Byte (0..255) of pixel (x, y) in a 16x16 PSMT8 block."""
    # column y >> 2 (16 words), the PSMCT32 word pair of row y & 1, byte 1 / 3 on rows 2-3, byte 2 / 3 for x >= 8
    return ((y >> 2) * 16 + _word32(_rot(x, y), y & 1)) * 4 + ((y >> 1) & 1) + ((x >> 3) << 1)


def _nib4(x, y):
    """Nibble (0..511) of pixel (x, y) in a 32x16 PSMT4 block."""
    return ((y >> 2) * 16 + _word32(_rot(x, y), y & 1)) * 8 + ((y >> 1) & 1) + ((x >> 3) << 1)


COL32 = [[_word32(x, y) for x in range(8)] for y in range(8)]
COL8 = [[_byte8(x, y) for x in range(16)] for y in range(16)]
COL4 = [[_nib4(x, y) for x in range(32)] for y in range(16)]
BLK32 = [[_blk32(bx, by) for bx in range(8)] for by in range(4)]
BLK4 = [[_blk4(bx, by) for bx in range(4)] for by in range(8)]


def addr32(x, y, bp, bw):
    """Word address of a PSMCT32 pixel (bp in 256-byte blocks, bw in 64-pixel units)."""
    page = (x >> 6) + (y >> 5) * bw
    return (bp + page * 32 + BLK32[(y >> 3) & 3][(x >> 3) & 7]) * 64 + COL32[y & 7][x & 7]


def addr8(x, y, bp, bw):
    """Byte address of a PSMT8 pixel. Pages per row = bw >> 1, as the GS (and PCSX2) compute it."""
    page = (x >> 7) + (y >> 6) * (bw >> 1)
    return (bp + page * 32 + BLK32[(y >> 4) & 3][(x >> 4) & 7]) * 256 + COL8[y & 15][x & 15]


def addr4(x, y, bp, bw):
    """Nibble address of a PSMT4 pixel."""
    page = (x >> 7) + (y >> 7) * (bw >> 1)
    return (bp + page * 32 + BLK4[(y >> 4) & 7][(x >> 5) & 3]) * 512 + COL4[y & 15][x & 31]


def unswizzle(data, w, h, bpp, upw, uph, warn):
    """Texels of a w x h PSMT8 / PSMT4 level whose bytes were uploaded as a upw x uph PSMCT32 image.

    Mirrors cTextureMan::buildPixelUpload: BITBLTBUF DBW = (upw + 63) >> 6 at DBP 0, TRXREG upw x uph; the texture is
    then read with TBW = (w + 63) >> 6 (TEX0 / MIPTBP). Returns a list of indices, row-major."""
    dbw = max(1, (upw + 63) >> 6)
    tbw = (w + 63) >> 6
    mem = {}
    words = struct.unpack_from("<%dI" % (upw * uph), data, 0)
    i = 0
    for y in range(uph):
        for x in range(upw):
            mem[addr32(x, y, 0, dbw)] = words[i]
            i += 1
    out = []
    seen = set()
    if bpp == 8:
        for y in range(h):
            for x in range(w):
                a = addr8(x, y, 0, tbw)
                if a in seen:
                    warn.append("aliasing at %d,%d (TBW %d)" % (x, y, tbw))
                    return None
                seen.add(a)
                out.append((mem.get(a >> 2, 0) >> ((a & 3) * 8)) & 0xFF)
    else:
        for y in range(h):
            for x in range(w):
                a = addr4(x, y, 0, tbw)
                if a in seen:
                    warn.append("aliasing at %d,%d (TBW %d)" % (x, y, tbw))
                    return None
                seen.add(a)
                out.append((mem.get(a >> 3, 0) >> ((a & 7) * 4)) & 0xF)
    return out


# ------------------------------------------------------------------------------------------------ containers


def refpack_decode(d, p=0):
    """EA RefPack (the game's REF_decode / unpackz): flag byte 0x10 / 0x90 (| 1: compressed size present), 0xFB."""
    b0 = d[p]
    if d[p + 1] != 0xFB:
        raise ValueError("not RefPack")
    n = 4 if b0 & 0x80 else 3
    p += 2 + (n if b0 & 1 else 0)
    usize = int.from_bytes(d[p:p + n], "big")
    p += n
    out = bytearray()
    while True:
        c = d[p]
        if c < 0x80:
            c1 = d[p + 1]
            p += 2
            plain, ln, off = c & 3, ((c & 0x1C) >> 2) + 3, ((c & 0x60) << 3) + c1 + 1
        elif c < 0xC0:
            c1, c2 = d[p + 1], d[p + 2]
            p += 3
            plain, ln, off = (c1 >> 6) & 3, (c & 0x3F) + 4, ((c1 & 0x3F) << 8) + c2 + 1
        elif c < 0xE0:
            c1, c2, c3 = d[p + 1], d[p + 2], d[p + 3]
            p += 4
            plain, ln, off = c & 3, ((c & 0x0C) << 6) + c3 + 5, ((c & 0x10) << 12) + (c1 << 8) + c2 + 1
        elif c < 0xFC:
            p += 1
            plain, ln, off = ((c & 0x1F) << 2) + 4, 0, 0
        else:
            p += 1
            out += d[p:p + (c & 3)]
            break
        out += d[p:p + plain]
        p += plain
        for _ in range(ln):
            out.append(out[-off])
    if len(out) != usize:
        raise ValueError("RefPack size %d != %d" % (len(out), usize))
    return bytes(out)


def maybe_unpack(d):
    return refpack_decode(d) if len(d) > 2 and d[1] == 0xFB and d[0] in (0x10, 0x11, 0x90, 0x91) else d


def big_members(d):
    n, = struct.unpack_from(">I", d, 8)
    o = 16
    for _ in range(n):
        off, sz = struct.unpack_from(">II", d, o)
        e = d.index(b"\0", o + 8)
        yield d[o + 8:e].decode("latin1"), d[off:off + sz]
        o = e + 1


def iso_read(iso, path):
    """Read one file from an ISO 9660 image (primary volume descriptor, no Joliet)."""
    with open(iso, "rb") as f:
        def sect(lba, n=2048):
            f.seek(lba * 2048)
            return f.read(n)
        pvd = sect(16)
        root = pvd[156:156 + 34]
        lba, size = struct.unpack_from("<I", root, 2)[0], struct.unpack_from("<I", root, 10)[0]
        parts = [p for p in path.replace("\\", "/").upper().split("/") if p]
        for i, part in enumerate(parts):
            d = sect(lba, size)
            o = 0
            found = None
            while o < len(d):
                ln = d[o]
                if ln == 0:
                    o = (o // 2048 + 1) * 2048
                    continue
                nlen = d[o + 32]
                name = d[o + 33:o + 33 + nlen].decode("latin1").split(";")[0]
                if name == part:
                    found = (struct.unpack_from("<I", d, o + 2)[0], struct.unpack_from("<I", d, o + 10)[0])
                    break
                o += ln
            if not found:
                raise FileNotFoundError(path)
            lba, size = found
        return sect(lba, size)


# ------------------------------------------------------------------------------------------------ shapes

TYPES = {1: "PAL4", 2: "PAL8", 3: "RGB15", 5: "RGB32"}
UNSUPPORTED = {4: "RGB24 (the game maps it to PSMCT32: unusable)", 6: "RGB16 (mapped to PSMCT32: unusable)",
               0x60: "DXT1", 0x61: "DXT3", 0x62: "DXT5"}


def clut_index8(i):
    """Logical index -> position in a 256-entry CSM1 CLUT as uploaded (bits 3 and 4 swapped)."""
    return (i & 0xE7) | ((i & 0x08) << 1) | ((i & 0x10) >> 1)


def alpha8(a, raw):
    return a if raw else min(255, (a * 255 + 64) // 128)


def shape_blocks(d, o):
    """The image header at o and the blocks chained after it: [(type, offset, w, h, flags)]."""
    out = []
    while True:
        w0, = struct.unpack_from("<I", d, o)
        w, h, cx, cy, fl = struct.unpack_from("<hhhhI", d, o + 4)
        out.append((w0 & 0xFF, o, w, h, fl, cx))
        if (w0 >> 8) == 0 or o + (w0 >> 8) >= len(d):
            return out
        o += w0 >> 8


def longname(d, blocks):
    for t, o, *_ in blocks:
        if t == 0x70:
            e = d.find(b"\0", o + 4)
            return d[o + 4:e].decode("latin1", "replace")
    return ""


def decode_shape(d, o, raw_alpha=False, mips=False, pal_override=None):
    """Decode the shape at d[o:]. Returns (info dict, [(w, h, rgba bytes)] per level, warnings)."""
    blocks = shape_blocks(d, o)
    t, _, w, h, fl, cx = blocks[0]
    warn = []
    info = {"type": t, "w": w, "h": h, "flags": fl, "mips": fl >> 28, "swz": bool(fl & 0x2000),
            "longname": longname(d, blocks), "centerx": cx}
    if t & 0x80:  # packed: 16-byte header, RefPack data after it (SHAPE_unpack)
        data = refpack_decode(d, o + 16)
        t &= 0x7F
        info["packed"] = True
    elif fl & 0x1000:  # referenced: the pixels sit at the offset in the word after the header
        data = d[o + struct.unpack_from("<I", d, o + 16)[0]:]
    else:
        data = d[o + 16:]
    info["type"] = t
    if t not in TYPES:
        info["error"] = "unsupported type 0x%X %s" % (t, UNSUPPORTED.get(t, ""))
        return info, [], warn
    bpp = {1: 4, 2: 8, 3: 16, 5: 32}[t]
    clut = None
    if t in (1, 2):
        if pal_override is not None:
            pal = pal_override
        else:
            pb = blocks[1] if len(blocks) > 1 else None
            if pb is None or pb[0] not in (0x21,):
                info["error"] = "palette block missing or not 32-bit (type %s)" % (hex(pb[0]) if pb else None)
                return info, [], warn
            if t == 2 and not (pb[4] & 0x2000):
                warn.append("PAL8 palette without flag 0x2000 (the game still reads it in CSM1 order)")
            po = pb[1] + (struct.unpack_from("<I", d, pb[1] + 16)[0] if pb[4] & 0x1000 else 16)
            n = 16 if t == 1 else 256
            pal = d[po:po + 4 * n].ljust(4 * n, b"\0")  # the game DMAs 256 entries whatever the block holds
            info["palette_n"] = pb[2]
        n = 16 if t == 1 else 256
        clut = []
        for i in range(n):
            p = clut_index8(i) if t == 2 else i
            r, g, b, a = pal[4 * p:4 * p + 4]
            clut.append(bytes((r, g, b, alpha8(a, raw_alpha))))
    levels = []
    src = 0
    nlev = (fl >> 28) + 1 if mips else 1
    for lv in range(nlev):
        lw, lh = w >> lv, h >> lv
        if lw < 1 or lh < 1:
            break
        size = max(lw * lh * bpp // 8, 256)  # cTextureMan::buildPixelUpload: each level at least 0x100 bytes
        ld = data[src:src + size]
        src += size
        if len(ld) < lw * lh * bpp // 8:
            warn.append("level %d truncated" % lv)
            break
        if t in (1, 2):
            if info["swz"]:
                if t == 2:
                    upw, uph = (w >> 1) >> lv, (h >> 1) >> lv
                elif w == h:
                    upw, uph = (w >> 1) >> lv, (h >> 2) >> lv
                else:
                    upw, uph = (w >> 2) >> lv, (h >> 1) >> lv
                idx = unswizzle(ld, lw, lh, bpp, max(upw, 1), max(uph, 1), warn)
                if idx is None:
                    break
            elif bpp == 8:
                idx = ld[:lw * lh]
            else:
                idx = [(ld[i >> 1] >> ((i & 1) * 4)) & 0xF for i in range(lw * lh)]
            rgba = b"".join(clut[i] for i in idx)
        elif t == 3:
            px = struct.unpack_from("<%dH" % (lw * lh), ld)
            a = alpha8(0x80, raw_alpha)  # TEXA TA0 = TA1 = 0x80, AEM 0
            rgba = b"".join(bytes(((v & 31) << 3, ((v >> 5) & 31) << 3, ((v >> 10) & 31) << 3, a)) for v in px)
        else:
            rgba = bytearray(ld[:lw * lh * 4])
            for i in range(3, len(rgba), 4):
                rgba[i] = alpha8(rgba[i], raw_alpha)
            rgba = bytes(rgba)
        levels.append((lw, lh, rgba))
    return info, levels, warn


def font_palette():
    """cFont_downloadTexture's CLUT: white (0x80) with alpha (i << 7) / 15, in file byte order R, G, B, A."""
    return b"".join(bytes((0x80, 0x80, 0x80, (i << 7) // 15)) for i in range(16))


def shapes_in(name, d, args):
    """Yield (label, data, offset, pal_override) for every shape in the container d."""
    d = maybe_unpack(d)
    if d[:4] == b"SHPS":
        num, = struct.unpack_from("<i", d, 8)
        for i in range(num):
            nm, off = struct.unpack_from("<4si", d, 0x10 + 8 * i)
            yield "%03d_%s" % (i, nm.decode("latin1").strip().replace("/", "_") or "x"), d, off, None
    elif d[:4] == b"BIGF":
        for mname, md in big_members(d):
            if args.member and not fnmatch.fnmatch(mname.lower(), args.member.lower()):
                continue
            for lab, dd, off, po in shapes_in(mname, md, args):
                yield mname.rsplit(".", 1)[0] + "/" + lab, dd, off, po
    elif d[:4] == b"FNTS":
        yield "glyphs", d, struct.unpack_from("<I", d, 0x1C)[0], font_palette()
    else:
        print("%s: unknown container %r" % (name, d[:4]), file=sys.stderr)


# ------------------------------------------------------------------------------------------------ PNG


def write_png(path, w, h, rgba):
    raw = b"".join(b"\0" + rgba[y * w * 4:(y + 1) * w * 4] for y in range(h))

    def chunk(t, b):
        return struct.pack(">I", len(b)) + t + b + struct.pack(">I", zlib.crc32(t + b) & 0xFFFFFFFF)
    with open(path, "wb") as f:
        f.write(b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", struct.pack(">IIBBBBB", w, h, 8, 6, 0, 0, 0))
                + chunk(b"IDAT", zlib.compress(raw, 6)) + chunk(b"IEND", b""))


# ------------------------------------------------------------------------------------------------ self-test


def selftest():
    """Check the GS tables (permutations) and the unswizzle against cPS2GraphicsMan_GetTexel's address arithmetic
    (render/ps2graphicsman.cpp; the retail INDEX8S / INDEX4S paths), on synthetic data."""
    ok = True
    for name, t, n in (("COL32", COL32, 64), ("COL8", COL8, 256), ("COL4", COL4, 512)):
        flat = sorted(v for row in t for v in row)
        if flat != list(range(n)):
            print("FAIL %s is not a permutation" % name)
            ok = False
    for name, t in (("BLK32", BLK32), ("BLK4", BLK4)):
        if sorted(v for row in t for v in row) != list(range(32)):
            print("FAIL %s" % name)
            ok = False

    def gettexel8(x, y, W):
        row = ((y >> 6) << 5) + (((y & 0x3C) >> 1) + (y & 1))
        col = ((x >> 7) << 6) + (((x & 0x70) >> 1) + ((x & 7) ^ ((y & 2) << 1) ^ (y & 4)))
        return (((row * W) // 2 + col) << 5) + (((x & 8) << 1) + ((y & 2) << 2))

    def gettexel4(x, y, W):
        row = ((y >> 7) << 5) + ((((x & 0x60) >> 2) + ((y & 0xC) >> 1)) + (y & 1))
        col = ((x >> 7) << 6) + (((y & 0x70) >> 1) + ((x & 7) ^ ((y & 2) << 1) ^ (y & 4)))
        return (((row * W) // 2 + col) << 5) + ((x & 0x18) + ((y & 2) << 1))

    for bpp, sizes, gt in ((8, ((32, 32), (64, 64), (128, 128), (256, 256), (512, 512), (256, 128), (128, 256)),
                            gettexel8),
                           (4, ((32, 32), (64, 64), (128, 128), (256, 256), (512, 512)), gettexel4)):
        for w, h in sizes:
            upw, uph = (w >> 1, h >> 1) if bpp == 8 else (w >> 1, h >> 2)
            nbytes = upw * uph * 4
            # synthetic data: each source nibble / byte carries its own position
            if bpp == 8:
                data = bytes((i * 7 + (i >> 8)) & 0xFF for i in range(nbytes))
            else:
                data = bytes((i * 13 + (i >> 7)) & 0xFF for i in range(nbytes))
            warn = []
            idx = unswizzle(data, w, h, bpp, upw, uph, warn)
            bad = 0
            for y in range(h):
                for x in range(w):
                    bit = gt(x, y, w)
                    v = data[bit >> 3] if bpp == 8 else (data[bit >> 3] >> (bit & 4)) & 0xF
                    if idx is None or idx[y * w + x] != v:
                        bad += 1
            print("%s PSMT%d %dx%d vs GetTexel: %s" % ("ok  " if not bad else "FAIL", bpp, w, h,
                                                    "match" if not bad else "%d texels differ" % bad))
            ok = ok and not bad
    return ok


# ------------------------------------------------------------------------------------------------ main


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("src", nargs="*")
    ap.add_argument("-o", "--out", help="output directory (scratch only)")
    ap.add_argument("--iso", help="read SRC paths from this ISO 9660 image")
    ap.add_argument("--mips", action="store_true", help="also write the stored mip levels")
    ap.add_argument("--raw-alpha", action="store_true", help="keep the PS2 alpha byte (0x80 = opaque)")
    ap.add_argument("--list", action="store_true", help="list the shapes; write nothing")
    ap.add_argument("--selftest", action="store_true")
    args = ap.parse_args()
    if args.selftest:
        sys.exit(0 if selftest() else 1)
    if not args.src or not (args.out or args.list):
        ap.error("SRC and -o (or --list) are required")
    problems = 0
    for src in args.src:
        args.member = None
        at = None
        if "@" in src:
            src, at = src.rsplit("@", 1)
        if ":" in src and not os.path.exists(src):
            src, args.member = src.split(":", 1)
        d = iso_read(args.iso, src) if args.iso else open(src, "rb").read()
        base = "_".join(src.replace("\\", "/").split("/")[-2:]).replace(".", "_")  # UI_FE_1_SSH vs TEXTURES_FE_1_SSH
        items = [("shape_%s" % at, maybe_unpack(d), int(at, 0), None)] if at else shapes_in(src, d, args)
        for label, dd, off, po in items:
            info, levels, warn = decode_shape(dd, off, args.raw_alpha, args.mips, po)
            kind = TYPES.get(info["type"], hex(info["type"]))
            line = "%s/%s %s%s %dx%d mips %d%s%s" % (base, label, kind, "S" if info["swz"] else "",
                                                    info["w"], info["h"], info["mips"],
                                                    " packed" if info.get("packed") else "",
                                                    (" '%s'" % info["longname"]) if info["longname"] else "")
            if "error" in info or warn:
                problems += 1
                line += "  !! " + "; ".join(([info["error"]] if "error" in info else []) + warn)
            print(line)
            if args.list or not levels:
                continue
            for lv, (lw, lh, rgba) in enumerate(levels):
                path = os.path.join(args.out, base, label + ("" if lv == 0 else "_mip%d" % lv) + ".png")
                os.makedirs(os.path.dirname(path), exist_ok=True)
                write_png(path, lw, lh, rgba)
    sys.exit(1 if problems else 0)


if __name__ == "__main__":
    main()
