"""SSX (2000)'s world index `<track>.wdx`: a reader and a byte-identical writer (notes/tracks/OG.md section 4).

Little-endian. The layout was read from SLUS_200.95's world loader (0x221a30: the version test and the table
pointers at 0x221eb0-0x221f1c) and closes exactly on all 9 track files and the front end's:

    0x00 f32 version 9.71 (the loader compares it), f32 0.03, i32 revision (11)
    0x0C f32[3] world min, f32[3] world max (cm)
    0x24 i32 cell size (10000 cm), i32 grid rows, i32 grid columns
    0x30 i32 models, i32 materials, i32 effect slots (20 bytes each), i32 splines
    0x40 u16 x4: 0x42 = the sub-grid side (4: each cell has 4 x 4 sub-cells); the others are kept raw
    0x48 models: (u32 offset into the .wdr, u32 size)
         grid: rows x columns (u32 offset into the .wdf, u32 size); size 0 = an empty cell
         effect slots: 20 bytes each, kept raw
         materials: u32 flags, u16 texture (a .ssh shape index), u16 (0xFFFF or a small index), u32 colour
         splines: 52 bytes each (f32[3] min, f32[3] max, then 7 u32 / u16 fields), kept raw
Standard library only.
"""
import struct

VERSION = 9.71
HEADER = struct.Struct('<ffi3f3fiiiiiii4H')
MATERIAL = struct.Struct('<IHHI')
SLOT_SIZE, SPLINE_SIZE = 20, 52


class WdxError(ValueError):
    pass


def read(data):
    h = HEADER.unpack_from(data, 0)
    if abs(h[0] - VERSION) > 1e-4:
        raise WdxError('version %r, the loader wants %r' % (h[0], VERSION))
    w = {'header': h, 'min': h[3:6], 'max': h[6:9], 'cell': h[9], 'rows': h[10], 'cols': h[11],
         'n_models': h[12], 'n_materials': h[13], 'n_slots': h[14], 'n_splines': h[15], 'sub': h[17]}
    p = HEADER.size
    w['models'] = [struct.unpack_from('<II', data, p + 8 * i) for i in range(w['n_models'])]
    p += 8 * w['n_models']
    w['grid'] = [struct.unpack_from('<II', data, p + 8 * i) for i in range(w['rows'] * w['cols'])]
    p += 8 * len(w['grid'])
    w['slots'] = [data[p + SLOT_SIZE * i:p + SLOT_SIZE * (i + 1)] for i in range(w['n_slots'])]
    p += SLOT_SIZE * w['n_slots']
    w['materials'] = [MATERIAL.unpack_from(data, p + MATERIAL.size * i) for i in range(w['n_materials'])]
    p += MATERIAL.size * w['n_materials']
    w['splines'] = [data[p + SPLINE_SIZE * i:p + SPLINE_SIZE * (i + 1)] for i in range(w['n_splines'])]
    p += SPLINE_SIZE * w['n_splines']
    if p != len(data):
        raise WdxError('the tables end at %d, the file at %d' % (p, len(data)))
    return w


def write(w):
    out = bytearray(HEADER.pack(*w['header']))
    for t in w['models'] + w['grid']:
        out += struct.pack('<II', *t)
    out += b''.join(w['slots'])
    for m in w['materials']:
        out += MATERIAL.pack(*m)
    out += b''.join(w['splines'])
    return bytes(out)
