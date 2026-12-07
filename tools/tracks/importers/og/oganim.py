"""SSX (2000)'s mesh animations -> the Track IR's node `anim` (IR.md 11.1, 17; round T7E, notes/tracks/OG.md 16).
Standard library only.

The block (a .wdr mesh record's +0x1C, an offset from the mesh; 0xDEADBEEF none; 0x21a950 / 0x21aa08 make it and its
channel table pointers), checked on every block of the 9 tracks:

    +0   f32[16] the mesh's rest matrix (row vectors): the frame its vertices and its collision part are placed in
         while no animation node plays it (0x21a900, read by the collision walk 0x21f1d0)
    +64  u16 the channel mask (bit i = channel i), +66 i16 the channel count (the mask's bits), +68 u32 the channel
         table's offset from the block: per channel (u32 key count, u32 the keys' offset from the block)
    key  32 bytes: f32 c0, c1, c2, c3, f32 start, end (frames), 2 x 0: SSX 3's tAnimRecord segment

The player (SLUS_200.95), described here as rules, not code:

- **The frame 0x1d7e00** (per animated mesh, from AnimObject's pose step 0x19d570, at the node's time t in frames):
  each masked channel takes its current key if start <= t < end, else the key search 0x1d8598 (the next key, then the
  first key that holds t, **else the last key**), and evaluates ((c0 t + c1) t + c2) t + c3 at the absolute time t, as
  SSX 3's cAnimFrame does; an unmasked channel is 0 (there are no rest values). Channels 0-2 are the translation
  (cm), 3-5 rotations about x, y, z in **radians** (0x218128's sine / cosine takes radians: 2 / pi at gp-21944),
  6-8 a scale (no block on the disc masks them). The matrix is Rx(c3) Ry(c4) Rz(c5) (each by Rodrigues' formula
  about the unit axis, 0x1d7fe0), the scale diagonal under it, the translation in row 3: SSX 3's
  cMeshAnimFrame::update builds Rx(a) Ry(b) Rz(c) of minus its channels in degrees, so SSX 3's rotation channel is
  minus OG's in degrees.
- **Time:** OG's keys and node times are frames (the model's +0x0C is the length in frames, the last key's end);
  the IR's are seconds at 30 frames a second (an AnimObject advances rate x 30 / 60 frames a tick, 0x19cd58: rate 1
  plays 30 frames a second). So each key's times are / 30 and its cubic's coefficients x 30^3, 30^2, 30, 1.
- **The last-key rule:** a time outside every key takes the last one; SSX 3 takes the nearest. The importer fills
  each gap between keys (and the time before the first, which OG's keys never leave: they start at 0) with the last
  key's coefficients, so both games evaluate the same cubic at every time.
"""
import math
import struct

NONE = 0xDEADBEEF
FPS = 30.0                      # frames per second of OG's keys and node times (0x19cd58: rate x 30 / 60 per tick)
DEG = -180.0 / math.pi          # OG's radians -> SSX 3's degrees, sign flipped (cMeshAnimFrame::update: minus Vals)
MESH_CHANNELS = 6               # SSX 3's mesh frame reads channels 0-5; OG's 6-8 (scale) are unused on the disc
KEY = struct.Struct('<8f')


class AnimError(ValueError):
    pass


def f32(x):
    return struct.unpack('<f', struct.pack('<f', x))[0]


def fhex(x):
    return '%08x' % struct.unpack('<I', struct.pack('<f', f32(x)))[0]


def decode(data, mesh):
    """The animation block of .wdr mesh record @p mesh (wdr.read_model's) in @p data, or None:
    {'rest': f32[16], 'mask': int, 'channels': {index: [(c0, c1, c2, c3, start, end)]}}."""
    if mesh['anim'] == NONE:
        return None
    b = mesh['at'] + mesh['anim']
    rest = struct.unpack_from('<16f', data, b)
    mask, count, table = struct.unpack_from('<HhI', data, b + 64)
    idx = [i for i in range(16) if mask >> i & 1]
    if len(idx) != count:
        raise AnimError('block at %d: mask %#x, %d channels' % (b, mask, count))
    chans = {}
    for k, i in enumerate(idx):
        n, off = struct.unpack_from('<II', data, b + table + 8 * k)
        keys = [KEY.unpack_from(data, b + off + KEY.size * j) for j in range(n)]
        if not keys or any(key[6] or key[7] or not key[4] <= key[5] for key in keys):
            raise AnimError('block at %d: channel %d keys' % (b, i))
        chans[i] = [key[:6] for key in keys]
    return {'rest': rest, 'mask': mask, 'channels': chans}


def evaluate(keys, t):
    """Channel @p keys at time @p t (frames), as 0x1d7e00 / 0x1d8598 (the last key outside every key)."""
    key = next((k for k in keys if k[4] <= t < k[5]), keys[-1])
    return ((key[0] * t + key[1]) * t + key[2]) * t + key[3]


def matrix(block, t):
    """The mesh's matrix (16 floats, row vectors) at time @p t (frames), as 0x1d7e00 builds it."""
    v = [evaluate(block['channels'][i], t) if i in block['channels'] else 0.0 for i in range(9)]

    def rot(axis, a):
        c, s = math.cos(a), math.sin(a)
        x, y, z = axis
        return [[(1 - c) * x * x + c, (1 - c) * x * y - s * z, (1 - c) * x * z + s * y],
                [(1 - c) * x * y + s * z, (1 - c) * y * y + c, (1 - c) * y * z - s * x],
                [(1 - c) * x * z - s * y, (1 - c) * y * z + s * x, (1 - c) * z * z + c]]

    def mul(a, b):
        return [[sum(a[r][k] * b[k][c] for k in range(3)) for c in range(3)] for r in range(3)]
    m = [[v[6] if 6 in block['channels'] else 1.0, 0, 0], [0, v[7] if 7 in block['channels'] else 1.0, 0],
         [0, 0, v[8] if 8 in block['channels'] else 1.0]]
    for axis, i in (((0, 0, 1), 5), ((0, 1, 0), 4), ((1, 0, 0), 3)):
        if v[i] != 0.0:
            m = mul(rot(axis, v[i]), m)
    return [m[0][0], m[0][1], m[0][2], 0.0, m[1][0], m[1][1], m[1][2], 0.0, m[2][0], m[2][1], m[2][2], 0.0,
            v[0], v[1], v[2], 1.0]


def _segment(key, start, end, scale):
    c = [key[0] * FPS ** 3 * scale, key[1] * FPS ** 2 * scale, key[2] * FPS * scale, key[3] * scale]
    return {'coef': [fhex(x) for x in c], 'start': fhex(start / FPS), 'end': fhex(end / FPS)}


def to_ir(block):
    """A decoded block -> the IR node's `anim` (IR.md 11.1): the rest values 0 (OG's unmasked channels are 0), the
    channels in seconds and SSX 3's units, the gaps filled with the last key (the module's note)."""
    if max(block['channels']) >= MESH_CHANNELS:
        raise AnimError('a scale channel (mask %#x)' % block['mask'])
    chans = [None] * (max(block['channels']) + 1)
    for i, keys in block['channels'].items():
        scale = DEG if i >= 3 else 1.0
        out, t = [], 0.0
        for key in keys:
            if key[4] > t:
                out.append(_segment(keys[-1], t, key[4], scale))
            out.append(_segment(key, key[4], key[5], scale))
            t = key[5]
        chans[i] = out
    zero = fhex(0.0)
    return {'translation': [zero] * 3, 'rotation': [zero] * 3, 'channels': chans}
