"""SSX (2000)'s world effects and collision `<track>.wfx`: a reader and a byte-identical writer (notes/tracks/OG.md
13.4).

Little-endian, read on the disc (all 9 tracks re-encode byte-identical, `importer.py check`):

    0x00 f32 1.01 (the version), f32 (0.00024: not read)
         (count, offset) x 4: the slot sets, the sphere-body index, the collision-model index, the effect table
    slot sets: 7 x i32 each (effect indices, -1 = empty): an instance's +0xFC names one
    body index: (offset, size, count) per entry: count packed sphere octrees back to back (SSX 3's and Tricky's
         format: Tricky's ssf.decode_bodies reads them); an instance with method 3 names one at +0xF4
    collision-model index: (offset, size, count): count triangle meshes back to back (Tricky's SSF mesh layout,
         ssf.decode_cmodel); an instance with method 1 names one at +0xF2. The stored face normal is
         (c - a) x (b - a) on most faces (SSX 3's rule; Tricky stored the opposite): faces are oriented by it
    effect table: (record count, offset into the effect stream) per effect; the stream follows the table
The bodies and the meshes follow the effect stream; every byte between the tables is accounted for.
Standard library only.
"""
import struct

import ssf  # Tricky's SSF readers: the sphere bodies and the collision meshes share the layout

VERSION = 1.01
HEAD = struct.Struct('<2f8I')
SLOT = struct.Struct('<7i')
BLOB = struct.Struct('<3I')
EFFECT = struct.Struct('<2I')


class WfxError(ValueError):
    pass


def read(data):
    h = HEAD.unpack_from(data, 0)
    if struct.pack('<f', h[0]) != struct.pack('<f', VERSION):
        raise WfxError('version %r, not %r' % (h[0], VERSION))
    (ns, os_), (nb, ob), (nc, oc), (ne, oe) = [(h[2 + 2 * i], h[3 + 2 * i]) for i in range(4)]
    w = {'header': h, 'slots': [SLOT.unpack_from(data, os_ + SLOT.size * i) for i in range(ns)],
         'body_index': [BLOB.unpack_from(data, ob + BLOB.size * i) for i in range(nb)],
         'cmodel_index': [BLOB.unpack_from(data, oc + BLOB.size * i) for i in range(nc)],
         'effect_index': [EFFECT.unpack_from(data, oe + EFFECT.size * i) for i in range(ne)]}
    if (os_, ob, oc, oe) != (HEAD.size, os_ + SLOT.size * ns, ob + BLOB.size * nb, oc + BLOB.size * nc):
        raise WfxError('the tables do not follow each other: %r' % ((os_, ob, oc, oe),))
    w['stream_at'] = oe + EFFECT.size * ne
    blobs = sorted([o for o, s, c in w['body_index'] + w['cmodel_index'] if s])
    w['stream_end'] = blobs[0] if blobs else len(data)
    w['stream'] = data[w['stream_at']:w['stream_end']]
    try:
        w['bodies'] = [ssf.decode_bodies(data[o:o + s], c) if s else [] for o, s, c in w['body_index']]
        w['cmodels'] = [ssf.decode_cmodel(data, o, s, c) if s else [] for o, s, c in w['cmodel_index']]
    except ssf.SsfError as e:
        raise WfxError(str(e))
    return w


def write(w, size):
    """The file rebuilt from the decoded tables (bodies and meshes re-encoded, the effect stream raw); @p size: the
    original's length (the end is checked, not padded)."""
    out = bytearray(HEAD.pack(*w['header']))
    out += b''.join(SLOT.pack(*s) for s in w['slots'])
    out += b''.join(BLOB.pack(*b) for b in w['body_index'])
    out += b''.join(BLOB.pack(*b) for b in w['cmodel_index'])
    out += b''.join(EFFECT.pack(*e) for e in w['effect_index'])
    out += w['stream']
    blobs = [(o, b''.join(ssf.encode_body(t) for t in trees)) for (o, s, c), trees in zip(w['body_index'], w['bodies'])
             if s]
    blobs += [(o, b''.join(ssf.encode_mesh(m) for m in ms)) for (o, s, c), ms in zip(w['cmodel_index'], w['cmodels'])
              if s]
    for o, b in sorted(blobs):
        if o < len(out):
            raise WfxError('a blob at %d overlaps the one before (ends %d)' % (o, len(out)))
        out += bytes(o - len(out)) + b
    out += bytes(max(0, size - len(out)))
    return bytes(out)
