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
    print('%d failures' % len(fails))
    return 1 if fails else 0


if __name__ == '__main__':
    sys.exit(main())
