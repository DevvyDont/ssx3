#!/usr/bin/env python3
"""Track import T1: SSX 3's world texture records (stream types 9 and 10: bare EA SHAPE records) <-> IR textures.

A world image or light page block is one SHAPE record (notes/port/TEXTURES.md 2, notes/tracks/COMPILER.md):
    +0x00 u32  type (low byte: 1 PAL4, 2 PAL8, 5 RGB32) | the palette block's offset << 8 (0 = none)
    +0x04 u16  width, height, centerx, centery (the mip LOD words)
    +0x0C u32  flags: 0x1000 referenced (the pixels at the offset in +0x10), 0x2000 swizzled, mips << 28
    +0x10 u32  0x80, then zeros to +0x80; the levels from +0x80, each max(bytes, 256) long
    the palette block (indexed only): the same 16-byte header (0x21, width = entries used, height 1, centerx = width,
    centery 0, flags 0x1000, | 0x2000 for 8 bit), +0x10 0x80, zeros, then 32-bit entries from +0x80 in GS CLUT
    order (an 8-bit CLUT's index bits 3 and 4 swapped, CSM1), covering the used entries' highest position.
Swizzled levels are GS memory images: an INDEX8S level of w x h is uploaded as a PSMCT32 image of w/2 x h/2, INDEX4S
as w/2 x h/4 (square) or w/4 x h/2, and read back as PSMT8 / PSMT4 with TBW = (w + 63) >> 6 (the GS User's Manual
page / block / column layouts, as cTextureMan_buildPixelUpload uploads them). decode() unswizzles to row-major
indices; encode() swizzles back. Standard library only.
"""
import struct

T_PAL4, T_PAL8, T_RGB32 = 1, 2, 5
FMT_OF = {T_PAL4: "indexed4", T_PAL8: "indexed8", T_RGB32: "rgba32"}
TYPE_OF = {v: k for k, v in FMT_OF.items()}
BPP = {T_PAL4: 4, T_PAL8: 8, T_RGB32: 32}
F_REF, F_SWZ = 0x1000, 0x2000
HDR = struct.Struct("<IHHHHI")
PIX_AT = 0x80


class ShapeError(Exception):
    pass


# ---- GS local memory (PSMCT32 / PSMT8 / PSMT4 addressing) ---------------------------------------------------------

def _blk32(bx, by):
    return (bx & 1) | ((by & 1) << 1) | (((bx >> 1) & 1) << 2) | (((by >> 1) & 1) << 3) | ((bx >> 2) << 4)


def _word32(x, y):
    return ((y >> 1) << 4) | (x & 1) | ((x >> 1) << 2) | ((y & 1) << 1)


def _rot(x, y):
    return (x & 7) ^ (4 if ((y >> 1) & 1) ^ ((y >> 2) & 1) else 0)


_COL32 = [[_word32(x, y) for x in range(8)] for y in range(8)]
_COL8 = [[((y >> 2) * 16 + _word32(_rot(x, y), y & 1)) * 4 + ((y >> 1) & 1) + ((x >> 3) << 1) for x in range(16)]
         for y in range(16)]
_COL4 = [[((y >> 2) * 16 + _word32(_rot(x, y), y & 1)) * 8 + ((y >> 1) & 1) + ((x >> 3) << 1) for x in range(32)]
         for y in range(16)]
_BLK32 = [[_blk32(bx, by) for bx in range(8)] for by in range(4)]
_BLK4 = [[_blk32(by, bx) for bx in range(4)] for by in range(8)]


def _addr32(x, y, bw):
    page = (x >> 6) + (y >> 5) * bw
    return (page * 32 + _BLK32[(y >> 3) & 3][(x >> 3) & 7]) * 64 + _COL32[y & 7][x & 7]


def _addr8(x, y, bw):
    page = (x >> 7) + (y >> 6) * (bw >> 1)
    return (page * 32 + _BLK32[(y >> 4) & 3][(x >> 4) & 7]) * 256 + _COL8[y & 15][x & 15]


def _addr4(x, y, bw):
    page = (x >> 7) + (y >> 7) * (bw >> 1)
    return (page * 32 + _BLK4[(y >> 4) & 7][(x >> 5) & 3]) * 512 + _COL4[y & 15][x & 31]


_PERM = {}


def upload_size(t, w, h, lv):
    """The PSMCT32 upload rectangle of level @p lv of a swizzled w x h texture of type @p t."""
    if t == T_PAL8:
        upw, uph = (w >> 1) >> lv, (h >> 1) >> lv
    elif w == h:
        upw, uph = (w >> 1) >> lv, (h >> 2) >> lv
    else:
        upw, uph = (w >> 2) >> lv, (h >> 1) >> lv
    return max(upw, 1), max(uph, 1)


def swizzle_perm(t, w, h, lv):
    """[texel (row-major) -> its position in the stored level: a byte index (8 bit) or a nibble index (4 bit); -1 for
    a texel whose GS address the upload does not write (BAM's four 16 x 16 INDEX4S images: half their texels read
    memory the upload leaves alone)], or None when two texels share a GS address."""
    key = (t, w, h, lv)
    if key in _PERM:
        return _PERM[key]
    lw, lh = w >> lv, h >> lv
    upw, uph = upload_size(t, w, h, lv)
    dbw, tbw = max(1, (upw + 63) >> 6), (lw + 63) >> 6
    where = {}
    for y in range(uph):
        for x in range(upw):
            where[_addr32(x, y, dbw)] = y * upw + x
    perm, seen = [], set()
    for y in range(lh):
        for x in range(lw):
            if t == T_PAL8:
                a = _addr8(x, y, tbw)
                word, sub = a >> 2, a & 3
                pos = where.get(word, -1) * 4 + sub if word in where else -1
            else:
                a = _addr4(x, y, tbw)
                word, sub = a >> 3, a & 7
                pos = where.get(word, -1) * 8 + sub if word in where else -1
            if pos in seen:
                _PERM[key] = None
                return None
            if pos >= 0:
                seen.add(pos)
            perm.append(pos)
    _PERM[key] = perm
    return perm


def clut_pos(i, t):
    """Logical palette index -> its stored position (CSM1: an 8-bit CLUT swaps index bits 3 and 4)."""
    if t == T_PAL8:
        return (i & 0xE7) | ((i & 0x08) << 1) | ((i & 0x10) >> 1)
    return i


def level_bytes(t, w, h, lv):
    return max(((w >> lv) * (h >> lv) * BPP[t]) // 8, 256)


# ---- decode / encode ----------------------------------------------------------------------------------------------

def decode(d, role):
    """A SHAPE block -> (IR texture dict, native hint dict). Raises ShapeError on a form T1 does not handle."""
    tn, w, h, cx, cy, fl = HDR.unpack_from(d, 0)
    t, nxt = tn & 0xFF, tn >> 8
    if t not in FMT_OF:
        raise ShapeError("SHAPE type %d" % t)
    if not fl & F_REF or struct.unpack_from("<I", d, 0x10)[0] != PIX_AT or any(d[0x14:PIX_AT]):
        raise ShapeError("not a referenced record with its pixels at +0x80")
    if fl & 0x0FFF or (fl >> 16) & 0xFFF or (t == T_RGB32 and fl & F_SWZ):
        raise ShapeError("flags 0x%X" % fl)
    nlev = (fl >> 28) + 1
    swz = bool(fl & F_SWZ)
    end = nxt if nxt else len(d)
    sizes = [level_bytes(t, w, h, lv) for lv in range(nlev)]
    native = {"store": "swizzled" if swz else "linear", "centerx": cx, "centery": cy}
    if PIX_AT + sum(sizes) != end:
        # the stored levels are not max(bytes, 256) each: keep the sizes the record has (last level takes the rest)
        sizes[-1] += end - PIX_AT - sum(sizes)
        if sizes[-1] < ((w >> (nlev - 1)) * (h >> (nlev - 1)) * BPP[t]) // 8:
            raise ShapeError("the levels do not fit before the palette")
        native["level_bytes"] = sizes
    levels, at, fill = [], PIX_AT, []
    for lv in range(nlev):
        raw = bytes(d[at:at + sizes[lv]])
        lw, lh = w >> lv, h >> lv
        n = lw * lh
        if t == T_RGB32:
            px = raw[:4 * n]
        elif swz:
            perm = swizzle_perm(t, w, h, lv)
            if perm is None:
                raise ShapeError("swizzle aliases at level %d" % lv)
            if t == T_PAL8:
                px = bytes(raw[q] if q >= 0 else 0 for q in perm)
            else:
                px = bytes((raw[q >> 1] >> (4 * (q & 1))) & 0xF if q >= 0 else 0 for q in perm)
        elif t == T_PAL8:
            px = raw[:n]
        else:
            px = bytes((raw[i >> 1] >> (4 * (i & 1))) & 0xF for i in range(n))
        if encode_level(t, w, h, lv, px, sizes[lv], swz) != raw:
            fill.append([lv, raw.hex()])        # bytes no texel covers are not zero: keep the level as stored
        levels.append(px)
        at += sizes[lv]
    if fill:
        native["level_raw"] = fill
    tex = {"role": role, "format": FMT_OF[t], "width": w, "height": h, "levels": levels, "palette": None}
    if t != T_RGB32:
        if not nxt:
            raise ShapeError("an indexed SHAPE without a palette block")
        pn, pw, ph, pcx, pcy, pfl = HDR.unpack_from(d, nxt)
        want_fl = F_REF | (F_SWZ if t == T_PAL8 else 0)
        if pn != 0x21 or ph != 1 or pcx != pw or pcy or pfl != want_fl or \
                struct.unpack_from("<I", d, nxt + 0x10)[0] != PIX_AT or any(d[nxt + 0x14:nxt + PIX_AT]):
            raise ShapeError("palette block form %r" % ((pn, pw, ph, pcx, pcy, hex(pfl)),))
        stored = (len(d) - nxt - PIX_AT) // 4
        if len(d) - nxt - PIX_AT != 4 * stored:
            raise ShapeError("palette bytes not whole entries")
        pal_at = nxt + PIX_AT
        top = max(max(lv) for lv in levels) + 1 if levels and any(levels) else 1
        count = max(pw, top)
        ent = []
        for i in range(count):
            p = clut_pos(i, t)
            ent.append(d[pal_at + 4 * p:pal_at + 4 * p + 4] if p < stored else b"\0\0\0\0")
        tex["palette"] = b"".join(ent)
        if count != pw:
            native["palette_width"] = pw
        if stored != _pal_stored(pw, t):
            native["palette_stored"] = stored
        mapped = set(clut_pos(i, t) for i in range(count))
        extra = [[p, d[pal_at + 4 * p:pal_at + 4 * p + 4].hex()] for p in range(stored)
                 if p not in mapped and any(d[pal_at + 4 * p:pal_at + 4 * p + 4])]
        if extra:
            native["palette_extra"] = extra
        if any(clut_pos(i, t) >= stored for i in range(count) if any(ent[i])):
            raise ShapeError("palette entries beyond the stored block")
    return tex, native


def _pal_stored(n, t):
    """The palette block's stored entries: the used entries' highest CLUT position + 1, rounded up to 4 (16 bytes)."""
    return (max(clut_pos(i, t) for i in range(n)) + 4) & ~3 if n else 0


def encode_level(t, w, h, lv, px, size, swz):
    """Level @p lv's stored bytes (@p size long, zero where no texel lands) from its row-major texels @p px."""
    out = bytearray(size)
    if t == T_RGB32 or (not swz and t == T_PAL8):
        out[:len(px)] = px
    elif swz:
        perm = swizzle_perm(t, w, h, lv)
        if perm is None:
            raise ShapeError("%dx%d cannot be stored swizzled (level %d aliases)" % (w, h, lv))
        if t == T_PAL8:
            for i, q in enumerate(perm):
                if q >= 0:
                    out[q] = px[i]
        else:
            for i, q in enumerate(perm):
                if q >= 0:
                    out[q >> 1] |= (px[i] & 0xF) << (4 * (q & 1))
    else:
        for i, v in enumerate(px):
            out[i >> 1] |= (v & 0xF) << (4 * (i & 1))
    return bytes(out)


def default_native(tex):
    """The hints the compiler derives for a texture without native/textures.json."""
    t = TYPE_OF[tex["format"]]
    rgba_image = t == T_RGB32 and tex["role"] == "image"
    return {"store": "swizzled" if t != T_RGB32 else "linear", "centerx": 32767 if rgba_image else 0,
            "centery": 32767 if rgba_image else 0}


def encode(tex, native=None):
    """An IR texture (+ its native hint, or the derived one) -> the SHAPE block bytes."""
    nat = dict(default_native(tex))
    if native:
        nat.update(native)
    t = TYPE_OF[tex["format"]]
    w, h = tex["width"], tex["height"]
    nlev = len(tex["levels"])
    swz = nat["store"] == "swizzled"
    if swz and t == T_RGB32:
        raise ShapeError("rgba32 is never stored swizzled")
    sizes = nat.get("level_bytes") or [level_bytes(t, w, h, lv) for lv in range(nlev)]
    raw_over = {lv: bytes.fromhex(hx) for lv, hx in nat.get("level_raw", [])}
    pix = bytearray()
    for lv, px in enumerate(tex["levels"]):
        pix += raw_over[lv] if lv in raw_over else encode_level(t, w, h, lv, px, sizes[lv], swz)
    fl = F_REF | (F_SWZ if swz else 0) | ((nlev - 1) << 28)
    body_end = PIX_AT + len(pix)
    nxt = body_end if t != T_RGB32 else 0
    rec = bytearray(HDR.pack(t | nxt << 8, w, h, nat["centerx"], nat["centery"], fl))
    rec += struct.pack("<I", PIX_AT) + bytes(PIX_AT - 0x14) + pix
    if t != T_RGB32:
        pal = tex["palette"]
        count = len(pal) // 4
        pw = nat.get("palette_width", count)
        stored = nat.get("palette_stored", _pal_stored(pw, t))
        cl = bytearray(4 * stored)
        for i in range(count):
            p = clut_pos(i, t)
            if p < stored:
                cl[4 * p:4 * p + 4] = pal[4 * i:4 * i + 4]
        for p, hx in nat.get("palette_extra", []):
            cl[4 * p:4 * p + 4] = bytes.fromhex(hx)
        rec += HDR.pack(0x21, pw, 1, pw, 0, F_REF | (F_SWZ if t == T_PAL8 else 0))
        rec += struct.pack("<I", PIX_AT) + bytes(PIX_AT - 0x14) + cl
    return bytes(rec)
