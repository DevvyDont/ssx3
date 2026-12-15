#!/usr/bin/env python3
"""Self-test of the SSX (2000) readers on synthetic data only (no game data): BIGF, SHPS GIMX, .wdx, .wdf, .aip.

    python3 -I tools/tracks/importers/og/selftest.py
Each format is built by hand from docs/tracks/OG.md's layouts, read back, and re-encoded byte for byte.
"""
import struct
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))
sys.path.append(str(HERE.parent / 'tricky'))
sys.path.append(str(HERE.parents[1]))         # tools/tracks: ir (ogbehaviours -> tricky race)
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
    # the Showoff tail (OG.md 21.1): sub-cell 0 lists its 1 entry in Showoff only, then in every mode
    import ogbehaviours
    import ogobjects
    import ogsurfaces
    sub = wdf.chunks(data, w)[0][1]['sub']
    tail = bytearray(data)
    struct.pack_into('<2h', tail, sub + 2, 0, 1)
    every = bytearray(data)
    struct.pack_into('<2h', every, sub + 2, 1, 1)
    check(ogobjects.showoff_tail(bytes(tail), w) == {(0, 0)} and not ogobjects.showoff_tail(bytes(every), w),
          '.wdf: an entry past the every-mode count is Showoff only', fails)
    # an instance's ride surface (OG.md 23.1): +0xFE = an OG surface value makes it ground (no wall); 0xFFFF a solid
    ins = {'w_fe': 14, 'bounce': 1e30, 'grip': 0.5}
    g, sol = ogobjects.collision_part(ins, False, 'g'), ogobjects.collision_part(dict(ins, w_fe=0xFFFF), False, 's')
    check(g['surface'] == ogsurfaces.GLASS and not g['wall'] and sol['surface'] == -1 and sol['wall'] and
          not ogobjects.collision_part(dict(ins, w_fe=0xFFFF), True, 't')['wall'],
          'objects: +0xFE 14 rides as glass, no wall; 0xFFFF is a wall unless passed through', fails)
    # surface 0 resets a rider riding on it (OG.md 27.3: 0x1388e8 / 0x139dd8 test rider +528 == 0); no other value
    check(ogsurfaces.resets(0) and not any(ogsurfaces.resets(v) for v in range(1, 20)) and
          ogsurfaces.lookup(0, 's0') == (ogsurfaces.SNOW_PACKED, True), 'surfaces: 0 is snow that resets', fails)
    # a solid object whose hit chain is a Cracked node (OG.md 25): mapped with its strength and break (slot 4); not when
    # hit-only, nor with a lifetime that counts down
    def crk(life):
        return struct.pack('<HHi2f', 0, 16, 14, life, 2.0)
    fx = {'stream': crk(0.0) + struct.pack('<HH2i', 0, 12, 5, 2) + crk(1.0), 'effect_index': [(1, 0), (1, 16), (1, 28)],
          'slots': [[-1, 0, -1, -1, 1, -1, -1], [-1, 2, -1, -1, 1, -1, -1]]}
    inst = [(0, 0, {'flags': 0xA1, 'method': 2, 'slots': 0}), (0, 1, {'flags': 0x21, 'method': 1, 'slots': 0}),
            (0, 2, {'flags': 0xA1, 'method': 1, 'slots': 1})]
    check(ogbehaviours.cracked(fx, inst) == {(0, 0): (2.0, 0, 1, None)},
          'behaviours: a solid Cracked object (strength 2, break slot 4); not hit-only, not with a lifetime', fails)
    # a hit-only pane whose break kills one solid object (round T7T: Megaplex's GlassPane over its GlassSurface): mapped
    # with that object as its cover
    fx['stream'] += struct.pack('<HHHHHHi', 6, 16, 0, 0, 3, 0, 1)
    fx['effect_index'].append((1, 44))
    fx['slots'].append([-1, 0, -1, -1, 3, -1, -1])
    inst += [(0, 3, {'flags': 0xA0, 'method': 1, 'slots': -1}), (0, 4, {'flags': 0x21, 'method': 1, 'slots': 2})]
    check(ogbehaviours.cracked(fx, inst) == {(0, 0): (2.0, 0, 1, None), (0, 4): (2.0, 0, 3, (0, 3))},
          'behaviours: a hit-only Cracked pane whose break kills one solid object: that object its cover', fails)
    # a solid Cracked pane's parts are walls (round TF2, OG.md 28.2): the compiler keeps their wall bit, bounce and grip
    # in its hit record (IR 1.45); a hit-only part stays a bare contact surface
    import objmap
    wall = dict(ogobjects.HIT_PART, bounce=ogobjects.wo._h(1e30), grip=ogobjects.wo._h(0.5), wall=True)
    got = [objmap.record_from_ir({'method': 'mesh', 'model': 0, 'hits': 'behaviour', 'parts': [p]}, None, 0, [1],
                                 True)['surfaces'] for p in (wall, ogobjects.HIT_PART)]
    check(got == [[[objmap.hw(ogobjects.wo._h(1e30)), objmap.hw(ogobjects.wo._h(0.5)), objmap.CONTACT_SURFACE | 1]],
                  [[0, 0, objmap.CONTACT_SURFACE]]],
          'objects: a solid Cracked part compiles as a wall (bounce, grip, bit 0); a hit-only part as a contact', fails)
    # Snow Dream's chair lifts (round TF2, OG.md 28.3): a SplinePath in an instance's start effect makes it an owner;
    # its turned model under turn_matrix lands where the original did, OG's up (y) on z
    import ogscripts
    sp = struct.pack('<HHiHHiiiffi4f', 1, 52, ogscripts.SPLINE_PATH, 0, 7, ogscripts.SPLINE_WRAP, 2, 10, 10.0, 0.0, 1,
                     1.0, 0.1, 0.1, 0.1)
    sfx = {'stream': sp, 'effect_index': [(1, 0)], 'slots': [[0, -1, -1, -1, -1, -1, -1]]}
    owners = ogscripts.spline_owners(sfx, [(0, 0, {'slots': 0}), (0, 1, {'slots': -1})])
    m = (0.6, 0.8, 0.0, 0.0, 0.0, 0.0, 1.0, 0.0, 0.8, -0.6, 0.0, 0.0, 10.0, 20.0, 30.0, 1.0)

    def place(v, m):
        return tuple(round(v[0] * m[c] + v[1] * m[4 + c] + v[2] * m[8 + c] + m[12 + c], 4) for c in range(3))
    v = (1.0, -476.0, 116.0)
    check(owners == {(0, 0)} and place(ogobjects.turn_y_up(v), ogobjects.turn_matrix(m)) == place(v, m) and
          ogobjects.turn_y_up(v)[2] == v[1], 'objects: a SplinePath owner; its model turned y up -> z up, drawn in '
          'place', fails)
    # a TrickTrigger hit chain (round T7T, OG.md 26): its points (+12) and its hold (+16 s x 60)
    import ogparticles
    tt = {'stream': struct.pack('<HHihhif', 0, 20, 21, 0, 0, 1000, 20.0), 'effect_index': [(1, 0)],
          'slots': [[-1, 0, -1, -1, -1, -1, -1]]}
    check(ogparticles.trick_trigger(tt, {'slots': 0}) == (1000, 1200) and
          ogparticles.trick_trigger(fx, {'slots': 0}) is None,
          'particles: a TrickTrigger hit chain gives its points and hold frames; a Cracked one none', fails)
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
    sound_test(fails)
    worldconf_test(fails)
    print('%d failures' % len(fails))
    return 1 if fails else 0


def sound_test(fails):
    """ogsounds.convert on a hand-made BNKl version 4 bank (OG.md 19): patch 1 two PS-ADPCM timbres (one with OG's
    azimuth 0x9c), patch 2 an EA-XA timbre (codec 10) beside a PS-ADPCM one, patch 3 EA-XA alone."""
    import ogsounds

    def tag(t, v, n):
        return bytes([t, n]) + v.to_bytes(n, 'big')

    def patch(tims):
        return b'PT\x05\x00' + b'\xfe'.join(b''.join(tag(*x) for x in tm) for tm in tims) + b'\xff'
    hdr = 0x100
    ts = [[[(0x06, 90, 1), (0x80, 2, 1), (0x85, 28, 4), (0x88, hdr, 4), (0x9c, 255, 1)],
           [(0x06, 90, 1), (0x85, 28, 4), (0x88, hdr + 16, 4)]],
          [[(0xa0, 10, 1), (0xa1, 2, 1), (0x85, 28, 4), (0x88, hdr + 32, 4)], [(0x85, 28, 4), (0x88, hdr + 48, 4)]],
          [[(0xa0, 10, 1), (0x85, 28, 4), (0x88, hdr + 32, 4)]]]
    ps = [patch(t) for t in ts]
    body, offs = b'', []
    for p in ps:
        offs.append(0x14 + 16 + len(body))
        body += p + bytes(-len(p) % 4)
    head = b'BNKl\x04\x00' + struct.pack('<HIII', 4, hdr, 64, 0xFFFFFFFF)
    table = struct.pack('<I', 0) + b''.join(struct.pack('<I', o - (0x14 + 4 * (k + 1))) for k, o in enumerate(offs))
    v4 = head + table + body
    v4 = v4 + bytes(hdr - len(v4)) + bytes(range(64))
    out, sizes, empty = ogsounds.convert(v4, {1, 2, 3, 5})
    n, nh, spu, iop = struct.unpack_from('<HIII', out, 6)
    pts = {i: 0x14 + 4 * i + struct.unpack_from('<I', out, 0x14 + 4 * i)[0] for i in range(n)
           if struct.unpack_from('<I', out, 0x14 + 4 * i)[0]}
    t1 = ogsounds.timbres(ogsounds.parse_tags(out, pts[1])[0])
    t2 = ogsounds.timbres(ogsounds.parse_tags(out, pts[2])[0])
    smp = lambda tm: [v for t, v, _, _ in tm if t == 0x88][0]
    check(out[:6] == b'BNKl\x05\x00' and iop == 0 and nh + spu == len(out) and sorted(pts) == [1, 2] and
          sorted(empty) == [3, 5], 'sounds: v4 -> v5 (iopcpusize 0), patches 1 / 2 kept, 3 (EA-XA) / 5 empty', fails)
    check(len(t1) == 2 and all(t != 0x9c for tm in t1 for t, _, _, _ in tm) and len(t2) == 1 and
          out[smp(t1[0]):smp(t1[0]) + 16] == bytes(range(16)) and out[smp(t1[1]):smp(t1[1]) + 16] ==
          bytes(range(16, 32)) and out[smp(t2[0]):smp(t2[0]) + 16] == bytes(range(48, 64)) and spu == 48,
          'sounds: OG\'s azimuth dropped, the EA-XA timbre left out, samples repacked and rebased', fails)
    check(ogsounds.course_key(b'[WARM]\nBANK = "circuit1.bnk"\n[MESA]\n BANK = "m.bnk"\n', 'mesablanca', 'BANK') ==
          'm.bnk', 'sounds: BANKS.INF\'s section by its name in the course file name', fails)



def worldconf_test(fails):
    """ogworldconf's interpreter on a synthetic executable: a filler at FILLER (the default loop, then one record's
    colour from an immediate, a gp constant and a register), its gp from a .reginfo section (OG.md 36.1)."""
    import ogworldconf as wc

    def i(op, rs, rt, imm):
        return op << 26 | rs << 21 | rt << 16 | imm & 0xFFFF

    def r(rs, rt, rd, fn):
        return rs << 21 | rt << 16 | rd << 11 | fn
    k = 9 * wc.RECORD + wc.CLEAR                           # record 9's colour
    code = [i(0x09, 29, 29, -16), i(0x3F, 29, 16, 0),      # addiu sp,sp,-16; sd s0,0(sp)
            r(4, 0, 3, 0x2D), i(0x09, 0, 8, wc.RECORDS),   # move v1,a0; li t0,11
            i(0x2B, 3, 0, 72), i(0x2B, 3, 0, 76), i(0x2B, 3, 0, 80), i(0x09, 8, 8, -1),  # the loop: zeros, t0 - 1
            i(0x05, 8, 0, -5), i(0x09, 3, 3, wc.RECORD),   # bnez t0,loop; addiu v1,v1,124
            i(0x09, 0, 2, 57), i(0x2B, 4, 2, k),           # li v0,57; sw v0,+72
            i(0x31, 28, 0, -16), i(0x39, 4, 0, k + 4),     # lwc1 $f0,-16(gp) (94); swc1 $f0,+76
            i(0x09, 0, 2, 172), 0x44800000 | 2 << 16 | 1 << 11, i(0x39, 4, 1, k + 8),  # li v0,172; mtc1; swc1 +80
            i(0x37, 29, 16, 0), r(31, 0, 0, 8), i(0x09, 29, 29, 16)]                     # ld s0; jr ra; addiu sp
    text = b''.join(struct.pack('<I', w) for w in code)
    data_va, data = 0x2c0000, struct.pack('<I', 94)
    reginfo = bytes(20) + struct.pack('<I', data_va + 16)
    ph, sh = 52, 52 + 2 * 32
    body = 52 + 2 * 32 + 2 * 40
    elf = bytearray(b'\x7fELF\x01\x01\x01' + bytes(9))
    elf += struct.pack('<HHIIIIIHHHHHH', 2, 8, 1, wc.FILLER, ph, sh, 0, 52, 32, 2, 40, 2, 0)
    elf += struct.pack('<8I', 1, body, wc.FILLER, wc.FILLER, len(text), len(text), 5, 16)
    elf += struct.pack('<8I', 1, body + len(text), data_va, data_va, 4, 4, 6, 16)
    elf += bytes(40) + struct.pack('<10I', 0, 0x70000006, 2, 0, body + len(text) + 4, 24, 0, 0, 4, 24)
    elf += text + data + reginfo
    table = wc.run_filler(wc.Elf(bytes(elf)))
    got = [struct.unpack_from('<3i', table, n * wc.RECORD + wc.CLEAR) for n in range(wc.RECORDS)]
    check(got[9] == (57, 94, 172) and all(c == (0, 0, 0) for n, c in enumerate(got) if n != 9),
          'worldconf: the filler runs on a fake table (loop, immediates, a gp constant, mtc1)', fails)
    bad = bytearray(elf)
    struct.pack_into('<I', bad, body + 10 * 4, 0x0c000000)  # a jal in its body
    try:
        wc.run_filler(wc.Elf(bytes(bad)))
        ok = False
    except wc.WorldConfError:
        ok = True
    check(ok, 'worldconf: a call out of the filler is refused', fails)


if __name__ == '__main__':
    sys.exit(main())
