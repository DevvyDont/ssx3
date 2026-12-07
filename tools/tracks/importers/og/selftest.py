#!/usr/bin/env python3
"""Self-test of the SSX (2000) readers on synthetic data only (no game data): BIGF, SHPS GIMX, .wdx, .wdf, .aip.

    python3 -I tools/tracks/importers/og/selftest.py
Each format is built by hand from notes/tracks/OG.md's layouts, read back, and re-encoded byte for byte.
"""
import struct
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))
sys.path.append(str(HERE.parent / 'tricky'))
import bigf  # noqa: E402
import ogaip  # noqa: E402
import shps  # noqa: E402
import ssh  # noqa: E402
import wdf  # noqa: E402
import wdx  # noqa: E402


def check(ok, what, fails):
    print('%s %s' % ('ok  ' if ok else 'FAIL', what))
    if not ok:
        fails.append(what)


def main():
    fails = []
    # BIGF: two members
    body = [b'abc', b'defgh']
    names = [b'data/models/t.wdx', b'data/models/t.wdf']
    hdr = 16 + sum(8 + len(n) + 1 for n in names)
    offs = [hdr, hdr + len(body[0])]
    big = b'BIGF' + struct.pack('<I', 0) + struct.pack('>II', 2, hdr - 16)
    big += b''.join(struct.pack('>II', o, len(b)) + n + b'\0' for o, b, n in zip(offs, body, names)) + b''.join(body)
    check(list(bigf.members(big).values()) == body, 'BIGF: members by table', fails)
    # SHPS GIMX: one 2 x 2 PAL8 shape (odd table: the 8-byte pad)
    img = struct.pack('<IHHHHI', 2 | (16 + 4) << 8, 2, 2, 0, 0, 0) + bytes([0, 1, 2, 3])
    pal = struct.pack('<IHHHHI', 0x21, 256, 1, 0, 0, 0) + bytes(1024)
    s = bytearray(b'SHPS' + struct.pack('<II', 0, 1) + b'GIMX' + b'obj ' + struct.pack('<I', 32) + b'Buy ERTS')
    s += img + pal
    struct.pack_into('<I', s, 4, len(s))
    check(shps.write(ssh.read(bytes(s))) == bytes(s), 'SHPS GIMX: re-encodes byte-identical', fails)
    # .wdf: one chunk (2 x 2 sub-grid, 1 list entry, 1 patch, 1 light: an odd multiple of 8 bytes long)
    side = 2
    chunk = bytearray(struct.pack('<9f6h', *([0.0] * 9), 0, 1, 1, 0, 1, -1))
    chunk += bytes(side * side * wdf.SUB) + struct.pack('<HH', 0, 0)
    chunk += bytes((-len(chunk)) % 16)
    coef = [(float(a), float(k), 0.0, 1.0) for a in range(4) for k in range(4)]
    patch = {'lm': (0.0, 0.0, 0.0625, 0.0625), 'uv': [(0.0, 0.0, 1.0, 1.0)] * 4, 'coef': coef,
             'corners': [(0.0, 0.0, 0.0, 1.0)] * 4, 'min': (0.0, 0.0, 0.0, 1.0), 'max': (1.0, 1.0, 1.0, 1.0),
             'material': 0, 'lightmap': 0, 'surface': 17, 'tail': 0xFFFFFFFF}
    chunk += wdf.encode_patch(patch) + bytes(wdf.LIGHT)
    data = bytes(chunk) + bytes(8)
    # .wdx: a 1 x 1 grid naming that chunk, one material
    head = (wdx.VERSION, 0.03, 11, 0.0, 0.0, 0.0, 1.0, 1.0, 1.0, 10000, 1, 1, 0, 1, 0, 0, 0, side, 0, 0xFFFF)
    xd = wdx.HEADER.pack(*head) + struct.pack('<II', 0, len(chunk) + 8) + wdx.MATERIAL.pack(64, 0, 0xFFFF, 0x80808080)
    w = wdx.read(xd)
    check(wdx.write(w) == xd, '.wdx: re-encodes byte-identical', fails)
    got = wdf.patches(data, w)
    check(len(got) == 1 and got[0][2]['surface'] == 17 and got[0][2]['coef'] == coef, '.wdf: the patch decodes',
          fails)
    check(wdf.roundtrip(data, w), '.wdf: the chunk re-encodes byte-identical (size rounded up by 8)', fails)
    # .aip: one race line, one AI path, 8 lanes on AI path 0
    path = struct.pack('<III', 0, 1, 1) + struct.pack('<9f', *([0.0] * 9)) + struct.pack('<4f', 1.0, 0.0, 0.0, 100.0)
    path += struct.pack('<iiff', 9, 0, 50.0, 60.0)
    ad = struct.pack('<3I', 1, 1, 0) + struct.pack('<8I', *([0] * 8)) + path + path
    a = ogaip.read(ad)
    check(ogaip.write(a) == ad and len(ogaip.lanes(a)) == 8, '.aip: re-encodes byte-identical, 8 lanes', fails)
    # the race (round T7C): OG's codes onto the IR's events, the checkpoints, the lap gate on Megaplex only
    sys.path.append(str(HERE.parent.parent))
    import ograce
    line = struct.pack('<fII', 300.0, 1, 3) + struct.pack('<9f', *([0.0] * 9)) + struct.pack('<4f', 1, 0, 0, 300.0)
    line += struct.pack('<iiff', 12, 60, 100.0, 100.0) + struct.pack('<iiff', 13, 0, 200.0, 200.0)
    line += struct.pack('<iiff', 10, 0, 300.0, 300.0)
    ai = struct.pack('<III', 50, 1, 5) + struct.pack('<9f', *([0.0] * 9)) + struct.pack('<4f', 1, 0, 0, 300.0)
    for code, arg in ((14, 280), (15, 0), (15, 1), (15, 69), (16, 70)):
        ai += struct.pack('<iiff', code, arg, 10.0, 20.0)
    a = ogaip.read(struct.pack('<3I', 1, 1, 0) + struct.pack('<8I', *([0] * 8)) + line + ai)
    fx = {'effect_index': [], 'stream': b'', 'slots': [], 'cmodels': []}
    starts = [{'kind': 'lane', 'index': k, 'pos': [0.0, 0.0, 0.0]} for k in range(6)]
    got = [ograce.build('T', c, a, fx, [], [], {}, [dict(s) for s in starts], [], {}) for c in (4, 0)]
    r, lap = got[0][0], got[0][1]
    check([e[:2] for e in r['ai_paths'][0]['events']] == [['jump', 70 << 4], ['reset_zone_end', 0],
          ['reset_zone_start', 0], ['disable_reset', 0], ['speed_zone', 70]] and r['ai_paths'][0]['weight'] == 50,
          'race: AI codes 14 / 15 (by argument) / 16 onto jump, reset zones, speed zone; the weight', fails)
    check([e[0] for e in r['track_paths'][0]['events']] == ['finish'] and r['checkpoints'] == [
          {'distance_left': '43480000', 'time_bonus': 60}], 'race: the finish, a checkpoint 200 cm before it', fails)
    check(lap and lap['passes'] == 4 and lap['marker_left'] == '42c80000' and got[1][1] is None,
          'race: the lap gate (4 passes) on course 4 only', fails)
    # the animation block (round T7E, oganim.py): a z rotation keyed 0..10 and 20..30 frames (a gap), a translation
    import math
    import oganim
    blk = struct.pack('<16f', *[float(i % 5 == 0) for i in range(16)]) + struct.pack('<HhI', 0x21, 2, 72)
    blk += struct.pack('<IIII', 1, 152, 2, 88) + struct.pack('<8f', 0, 0, 0.1, 0, 0, 10, 0, 0)
    blk += struct.pack('<8f', 0, 0, 0.0, 1.0, 20, 30, 0, 0) + struct.pack('<8f', 0, 0, 2.0, 5.0, 0, 30, 0, 0)
    a = oganim.decode(blk, {'at': 0, 'anim': 0})
    ir = oganim.to_ir(a)
    rz = ir['channels'][5]
    f = lambda h: struct.unpack('<f', bytes.fromhex(h)[::-1])[0]
    check([(round(f(x['start']), 4), round(f(x['end']), 4)) for x in rz] == [(0, 0.3333), (0.3333, 0.6667),
          (0.6667, 1.0)] and abs(f(rz[0]['coef'][2]) - 0.1 * 30 * -180 / math.pi) < 1e-3 and
          rz[1]['coef'] == rz[2]['coef'] and abs(f(ir['channels'][0][0]['coef'][2]) - 60.0) < 1e-6,
          'anim: frames -> s, radians -> minus degrees, a gap takes the last key', fails)
    m = oganim.matrix(a, 5.0)
    check(abs(m[0] - math.cos(0.5)) < 1e-6 and abs(m[1] + math.sin(0.5)) < 1e-6 and abs(m[12] - 15.0) < 1e-6,
          'anim: the frame matrix (Rz row 0 = (cos, -sin), translation in row 3)', fails)
    print('%d failures' % len(fails))
    return 1 if fails else 0


if __name__ == '__main__':
    sys.exit(main())
