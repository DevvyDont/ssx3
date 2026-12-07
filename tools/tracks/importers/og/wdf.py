"""SSX (2000)'s world chunks `<track>.wdf`: a reader and a byte-identical writer (notes/tracks/OG.md section 5).

The .wdx grid gives each non-empty cell's chunk (offset, size). The chunk layout is SLUS_200.95's (0x21b4f0 sets a
cell's table pointers; 0x21e3c4 walks a sub-cell's patches for collision):

    0x00 f32[3] centre, f32[3] min, f32[3] max (the cell's box, cm)
    0x24 i16 instances, i16 patches, i16 lights, i16 spline segments, i16 list entries, i16 (-1)
    0x30 sub-cells: side x side records of 48 bytes (side = the .wdx's u16 at 0x42); each holds i16 list ranges
         (+14: the first entry of its patch list, read by 0x21e398)
         the list: entries x (u16, u16); the second u16 is a patch index in this chunk (0x21e3c0)
         zeros up to the next 16-byte boundary of the chunk
         instances x 0x110, patches x 0x1C0, spline segments x 0x80, lights x 0x58
The size in the grid is only tested against 0 by the loader (0x221f88); it is the chunk's length rounded to 16 bytes
in either direction, so the bytes between one chunk's end and the next chunk are kept raw.

The patch (0x1C0):
    0x000 f32[4] light-map rectangle (u, v, du, dv); du = dv = 1/16 on every patch of the disc
    0x010 4 x f32[4] corner UVs (u, v, 1, 1)
    0x050 16 x f32[4] power-basis coefficients (x, y, z, 1): SSX 3's and Tricky's basis
    0x150 4 x f32[4] corners P(0,0), P(0,1), P(1,0), P(1,1)
    0x190 f32[4] min, 0x1A0 f32[4] max (the collision walk's box test, 0x21e3f0-0x21e46c)
    0x1B0 u32 material (an index into the .wdx materials), u32 light page (a `<track>l.ssh` shape),
          u32 surface (17 = no collision: 0x21e3d8 skips it), u32 0xFFFFFFFF
Standard library only.
"""
import struct

HDR = struct.Struct('<9f6h')
SUB, INSTANCE, PATCH, SEGMENT, LIGHT = 48, 0x110, 0x1C0, 0x80, 0x58


class WdfError(ValueError):
    pass


def chunk_layout(data, off, side):
    """The chunk at `off`: its header fields and the offsets of its tables (absolute)."""
    h = HDR.unpack_from(data, off)
    ni, np_, nl, ns, nlist, tail = h[9:15]
    if min(ni, np_, nl, ns, nlist) < 0:
        raise WdfError('chunk at %d: a negative count' % off)
    c = {'off': off, 'header': h, 'n_inst': ni, 'n_patch': np_, 'n_light': nl, 'n_seg': ns, 'n_list': nlist}
    c['sub'] = off + 0x30
    c['list'] = c['sub'] + side * side * SUB
    c['inst'] = off + ((side * side * SUB + nlist * 4 + 63) & -16)        # 0x21b524-0x21b530
    c['patch'] = c['inst'] + ni * INSTANCE
    c['seg'] = c['patch'] + np_ * PATCH
    c['light'] = c['seg'] + ns * SEGMENT
    c['end'] = c['light'] + nl * LIGHT
    return c


def chunks(data, w):
    """[(cell index, layout)] in file order, checked to tile the file (no overlaps; every gap under 16 bytes)."""
    side = w['sub']
    cells = sorted((o, i, s) for i, (o, s) in enumerate(w['grid']) if s)
    out, pos = [], 0
    for o, i, s in cells:
        if o < pos:
            raise WdfError('cell %d at %d overlaps the previous chunk (ends %d)' % (i, o, pos))
        c = chunk_layout(data, o, side)
        if abs(c['end'] - (o + s)) >= 16:
            raise WdfError('cell %d: the chunk ends at %d, its size says %d' % (i, c['end'], o + s))
        out.append((i, c))
        pos = c['end']
    if pos > len(data):
        raise WdfError('the last chunk ends at %d, past the file (%d)' % (pos, len(data)))
    return out


def decode_patch(data, p):
    f = struct.unpack_from('<108f', data, p)
    v = lambda k: tuple(f[4 * k:4 * k + 4])
    mat, page, surface, tail = struct.unpack_from('<4I', data, p + 0x1B0)
    return {'lm': v(0), 'uv': [v(1 + i) for i in range(4)], 'coef': [v(5 + i) for i in range(16)],
            'corners': [v(21 + i) for i in range(4)], 'min': v(25), 'max': v(26),
            'material': mat, 'lightmap': page, 'surface': surface, 'tail': tail}


def encode_patch(q):
    vals = list(q['lm']) + [x for v in q['uv'] for x in v] + [x for v in q['coef'] for x in v]
    vals += [x for v in q['corners'] for x in v] + list(q['min']) + list(q['max'])
    return struct.pack('<108f4I', *vals, q['material'], q['lightmap'], q['surface'], q['tail'])


def patches(data, w):
    """[(cell, index in the chunk, patch dict)] in file order."""
    out = []
    for i, c in chunks(data, w):
        for k in range(c['n_patch']):
            out.append((i, k, decode_patch(data, c['patch'] + PATCH * k)))
    return out


def roundtrip(data, w):
    """Rebuild the file from its chunks: headers, raw tables, re-encoded patches and the raw gaps."""
    out, pos = bytearray(), 0
    for i, c in chunks(data, w):
        out += data[pos:c['off']]
        out += data[c['off']:c['patch']]
        for k in range(c['n_patch']):
            out += encode_patch(decode_patch(data, c['patch'] + PATCH * k))
        out += data[c['seg']:c['end']]
        pos = c['end']
    out += data[pos:]
    return bytes(out) == data
