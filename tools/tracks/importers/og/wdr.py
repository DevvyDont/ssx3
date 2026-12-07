"""SSX (2000)'s models `<track>.wdr` and the sky model `<track>_sky.mdr` (notes/tracks/OG.md 13.2). Standard
library only.

The .wdx gives each model's (offset, size) in the .wdr; the models tile the file. The sky's .mdr is one model of the
same form followed by its material table. The layout is SLUS_200.95's model fixup (0x21a870 per model, 0x21a950 and
0x21a998 per mesh), checked on every model of the disc:

    model +0x00 u32 meshes, u32 0, u32 size (the next model: 0x21a8d8), f32 an animation time (0, or 30-60 on
          animated models), f32[3] the vertex scale (the largest |coordinate| per axis), u32, u32,
          u32[meshes] the meshes' offsets in the model (0x21a8a0 makes them pointers)
    mesh  +0x00 f32[3] min, f32[3] max, u32 0, u32 the animation block's offset in the mesh (0xDEADBEEF = none:
          0x21a950), u32, u32 the material (a .wdx material; the .mdr's own table on the sky), i32 -1,
          u32 the packet's length, u32 0xDEADBEEF (0x21a998 puts the packet's address there), u32[3] the packet's
          three shared quadwords (packet-relative: length - 48, - 32, - 16)
    the packet: at the first 128-byte boundary after the mesh record (0x21a9b0: (mesh + 0x40 + 0x7F) & ~0x7F;
          "WDR-128-align"), Tricky's VU1 chain (TRICKY.md 9.2; importers/tricky/mesh.py decodes it): strips, uv 4.12,
          normals 1.15, positions int16 / 32768 x the scale
"""
import struct

import mesh  # Tricky's packet reader (importers/tricky/mesh.py)

NONE = 0xDEADBEEF
HEAD = struct.Struct('<IIIf3fII')
MESH = struct.Struct('<6fIIIIiIII3I')
MATERIAL = struct.Struct('<IHHI')       # the .mdr's table: as the .wdx materials (flags, texture, u16, colour)


class WdrError(ValueError):
    pass


def read_model(data, at, size=None):
    """The model at @p at: header fields and its meshes (decoded packets)."""
    h = HEAD.unpack_from(data, at)
    n, z, msize, atime = h[0], h[1], h[2], h[3]
    if z != 0 or not 0 < n <= 64 or (size is not None and msize != size):
        raise WdrError('model at %d: header (%d meshes, size %d of %r)' % (at, n, msize, size))
    m = {'at': at, 'size': msize, 'anim_time': atime, 'scale': h[4:7], 'w1c': h[7], 'w20': h[8],
         'offsets': struct.unpack_from('<%dI' % n, data, at + HEAD.size), 'meshes': []}
    for mo in m['offsets']:
        p = at + mo
        v = MESH.unpack_from(data, p)
        rec = {'at': p, 'box': v[0:6], 'w18': v[6], 'anim': v[7], 'w20': v[8], 'material': v[9], 'w28': v[10],
               'length': v[11], 'placeholder': v[12], 'shared': v[13:16], 'offset': (p + 0x40 + 0x7F) & ~0x7F}
        if rec['placeholder'] != NONE or v[6] != 0 or not rec['offset'] + rec['length'] <= at + msize:
            raise WdrError('mesh at %d: record' % p)
        try:
            rec['dec'] = mesh.decode(data, 0, rec)
        except mesh.MeshError as e:
            raise WdrError('mesh at %d: %s' % (p, e))
        m['meshes'].append(rec)
    return m


def read(data, table):
    """Every model of a .wdr; @p table: the .wdx's (offset, size) list. The models must tile the file."""
    out, pos = [], 0
    for i, (o, s) in enumerate(table):
        if o != pos:
            raise WdrError('model %d at %d: the previous ends at %d' % (i, o, pos))
        out.append(read_model(data, o, s))
        pos = o + s
    if pos != len(data):
        raise WdrError('the models end at %d, the file at %d' % (pos, len(data)))
    return out


def read_sky(data):
    """The sky's .mdr: one model, then u32 0, u32 count and count materials (MATERIAL)."""
    m = read_model(data, 0)
    z, n = struct.unpack_from('<2I', data, m['size'])
    if z != 0 or m['size'] + 8 + MATERIAL.size * n != len(data):
        raise WdrError('sky .mdr: the material table does not close the file')
    m['materials'] = [MATERIAL.unpack_from(data, m['size'] + 8 + MATERIAL.size * i) for i in range(n)]
    return m


def reencoded(data, m):
    """The model's bytes with every packet re-encoded from its decoded values (the round trip's evidence)."""
    out = bytearray(data[m['at']:m['at'] + m['size']])
    for r in m['meshes']:
        b = mesh.encode(r['dec'], r, data, 0)
        out[r['offset'] - m['at']:r['offset'] - m['at'] + len(b)] = b
    return bytes(out)


def vertices(m, r):
    """[(strip lengths, [(pos cm, uv, normal)])] of mesh @p r of model @p m, in the model's space."""
    return mesh.vertices(r['dec'], m['scale'])
