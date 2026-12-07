"""SSX (2000)'s course sounds -> the Track IR's sounds chunk (IR 1.11 / 1.36; notes/tracks/OG.md 19, IR.md 45). Standard
library only.

Sources, all on the user's disc, read only, at convert time: DATA/CONFIG/BANKS.INF (the course's banks), the banks in
DATA/AUDIO/AUDIO.BIG, the track's .wfx (the effect records) and .wdf (the instances), and SLUS_200.95 (the rules
below, read at the sites named and checked word by word). Nothing of them is in the source: the chunk is written into
the user's IR, as every other chunk is.

What SSX (2000) does (SLUS_200.95, read only; described, not transcribed):
- **The banks** (0x1fa400..: BANKS.INF's section for the course, picked by its name appearing in the course's file
  name, the INF's own comment): MAIN slot 1 (0x1fa51c), BANK slot 2 (0x1fa564), CROWD slot 3 (0x1fa5a8), each loaded
  by name from BASEPATH (|data\\audio\\) through 0x1f4a50.
- **The bank format: EA BNKl version 4.** OG's SNDbankadd (0x225530) reads the version-5 header's fields (u16
  patches +6, hdrsize +8, the sound-memory section's size +12) and uploads only that one section (hdrsize bytes in, in
  12 KB pieces); +16 (SSX 3's iopcpusize) holds 0xFFFFFFFF and is never read. The patch table and the "PT" patches
  are version 5's (self-relative offsets at +0x14; tags, 0xFE between timbres, 0xFF the end), parsed by OG's
  SNDI_parsetimbre (0x2297d0: common tags 0..37, platform tags 128..161) and played by its SNDBANKI_playpatch
  (0x22a0e8: every timbre whose key and velocity ranges hold the note starts, as SSX 3's does). Two of OG's tags differ
  from SSX 3's reading: 0x9c / 0x9d (stp[28] / [29]) are OG's absolute channel azimuths (mono 0xFF, stereo 0x1FFF /
  0xDFFF in their low 16 bits: +-45 degrees) where SSX 3 adds the tag to its own channel table (srcchancfg3d: mono
  0, stereo 0xE000 / 0x2000, ignored for a stereo patch on 2 speakers), so the converter drops them and SSX 3's table
  gives the same spread [I: mono's 0xFF is OG's centre]; 0xa1 (stp[33]) sets OG's render mode (0x229c00: 2 -> mode 4,
  the CPU mixer) for the timbres of codec 0xa0 = 10 (EA-XA, 15 bytes per 28 samples) and 4 (MicroTalk): SSX 3 has no
  tag 0xa1 and would play them on the SPU2, so such timbres are left out (listed). Every other timbre is PS-ADPCM
  (codec 5, the default: 16 bytes per 28 samples) in the sound-memory section, as Tricky's and SSX 3's.
- **Record 7** (0x1233d0 -> 0x1fe810(audio, owner, id)): a sound of bank 2 (+20944 = 2), patch = the record's id, at
  the owner instance's position (its matrix row 3, +48), unless the owner is in the play history (0x1fd470); the
  handle then goes into the history for 50 frames (0x1feab8: addiu a3, a3, 50). Its play options: the levels' 100 /
  90 / 50 (Tricky's and SSX 3's defaults) and **one distance, 100.0 (lui 0x42c8 at 0x1fe9dc), in the slot Tricky's
  0x226dd8 gives its second argument** (the arrays' order: 8416, 8432 the handle, 8448, 8464 = Tricky's +100, +104,
  +108, +112): SSX 3's mVanish (the volume's fall-off range, Dist2Vol) = 100 m, mRadius (the cut-off) 0 = none
  (cBankMonitorInstance::CheckActive). Tricky's 0x2165c8 sets both to 30.
- **When a hit chain runs** (0x10f6cc -> 0x122e10): while the owner holds a node (+256), its vtable +100 decides; the
  base's (0x122ca0, returns 0: Debounce 0x2a9348, Boost 0x2a9c80, DeadNode 0x2a8bb0) refuses, so a hit runs the
  chain only when the owner holds no node. A Debounce node (2, 0x126a10) lives for its f32 +8 seconds x 60 frames
  (lui 0x4270 at 0x126a3c, trunc) and then ends itself (0x126ac8; one of 0 frames or fewer never counts down: once,
  Megaplex's -1 s): the trees' leaves, the kicker beacons, the flags
  and the water play their sound at most once per that time per object. A chain that makes its owner dead (State 2)
  runs once (its hit bits cleared, 0x1226c0); a chain whose first node is another kind runs once [I: its node lives
  on: Boost mode 0 never ends; Cracked and AnimObject not read]; a chain with no node runs on every hit, its sound
  then held back by the play history.

The chunk (IR 1.36, IR.md 45): the course bank's used patches converted to a BNKl version 5 subset (Tricky's numbering
kept: the record's id is the patch), `world` (the record's distances and history) and `box_hits`: per sound a hit
chain plays at once (before its first wait or speed test), the owner's trigger box (ogbehaviours' toggle box: the
collision box grown by the rider's sphere), the position it plays at (the owner, or the instance an apply record (6)
names for a sound of its applied effect), the patch, and the gate (once, or the Debounce frames). pc/tracks/sounds.cpp
tests the riders against the boxes each presented tick (presentation only).
"""
import struct
from collections import Counter

import bigf
import ogbehaviours as ob

INF_PATH = 'DATA/CONFIG/BANKS.INF'
BIG_PATH = 'DATA/AUDIO/AUDIO.BIG'
R_SOUND = 7
DEBOUNCE = 2
BANK_COURSE = 2
HISTORY = 50
SPU_LIMIT = 1536 * 1024         # the port's bound for a course's sound-memory section (Tricky's: sounds.py)
CODEC_ADPCM = 5                 # tag 0xa0's default (0x2298b8: li t1, 5; SSX 3's stp[0x20] default too)
DROP_TAGS = (0x9c, 0x9d)        # OG's absolute channel azimuths (module note)
TABLE_TAGS = (0x12, 0x17, 0x19, 0x1d, 0x20)     # a value that is a byte offset from the tag's data (relative)
# SLUS_200.95 sites, checked against the disc's executable: (address, the word, what it holds)
SITES = (
    (0x1fa564, 0x24050002, 'li a1, 2: BANKS.INF\'s BANK -> bank slot 2'),
    (0x1fa524, 0x245055f8, 'addiu s0, v0, 0x55f8: the BANK key string (0x2c55f8)'),
    (0x1fea10, 0x24030002, 'li v1, 2: record 7\'s bank (stored at +20944)'),
    (0x1fe9dc, 0x3c0142c8, 'lui at, 0x42c8: record 7\'s distance, 100.0 (stored at +8448)'),
    (0x1feab8, 0x24e70032, 'addiu a3, a3, 50: record 7\'s play-history frames'),
    (0x1233d8, 0x0c07fa04, 'jal 0x1fe810: the effect reader\'s record 7'),
    (0x126a3c, 0x3c014270, 'lui at, 0x4270: Debounce\'s seconds x 60.0'),
    (0x2a93ac, 0x00122ca0, 'Debounce\'s vtable +100: 0x122ca0 (returns 0: a hit is refused)'),
    (0x225568, 0x2402fff6, 'OG\'s SNDbankadd (li v0, -10)'),
    (0x2255bc, 0x8e46000c, 'lw a2, 12(s2): SNDbankadd uploads the +12 section only'),
)
SITE_NAMES = {'banks': 'elf:0x1fa400', 'bankadd': 'elf:0x225530', 'parsetimbre': 'elf:0x2297d0',
              'playpatch': 'elf:0x22a0e8', 'world_sound': 'elf:0x1fe810', 'hit': 'elf:0x122e10',
              'debounce': 'elf:0x126a10', 'history': 'elf:0x1fd470'}


class SoundsError(Exception):
    pass


def _hex(x):
    return '%08x' % struct.unpack('<I', struct.pack('<f', x))[0]


def check_elf(e):
    """The words SITES names in executable @p e (bytes): [] or the sites that differ."""
    ph, n = struct.unpack_from('<I', e, 0x1c)[0], struct.unpack_from('<H', e, 0x2c)[0]
    segs = [struct.unpack_from('<8I', e, ph + 32 * i) for i in range(n)]

    def word(va):
        o = next((s[1] + va - s[2] for s in segs if s[2] <= va < s[2] + s[4]), None)
        return None if o is None else struct.unpack_from('<I', e, o)[0]
    return [(va, what) for va, w, what in SITES if word(va) != w]


def course_key(inf, base, key):
    """The @p key file of BANKS.INF's first section whose name appears in course file name @p base (any case)."""
    sec = None
    for line in inf.decode('latin-1').replace('\r', '').split('\n'):
        s = line.split('#', 1)[0].strip()
        if s.startswith('[') and s.endswith(']'):
            sec = s[1:-1].upper()
            sec = sec if sec in base.upper() else None
        elif sec and '=' in s and s.split('=')[0].strip() == key:
            return s.split('=', 1)[1].strip().strip('"')
    return None


def parse_tags(d, p):
    """The tags of the "PT" patch at @p p: [(tag, value or None, offset of the tag byte, end of the tag)], up to and
    excluding the 0xFF end (whose offset is the last end)."""
    if d[p:p + 2] != b'PT':
        raise SoundsError('bank: no PT header at 0x%x' % p)
    q, out = p + 4, []
    while True:
        t = d[q]
        if t == 0xFF:
            return out, q
        if t in (0xFC, 0xFD, 0xFE):
            out.append((t, None, q, q + 1))
            q += 1
            continue
        n = d[q + 1]
        out.append((t, int.from_bytes(d[q + 2:q + 2 + n], 'big'), q, q + 2 + n))
        q += 2 + n


def timbres(tags):
    """Split a patch's tags at 0xFE: [[tag tuples]]."""
    out = [[]]
    for t in tags:
        if t[0] == 0xFE:
            out.append([])
        else:
            out[-1].append(t)
    return out


def convert(bank, keep):
    """OG's BNKl version 4 @p bank -> a BNKl version 5 bank (SSX 3's: iopcpusize 0) holding only patches @p keep, the
    numbering kept, each kept patch's PS-ADPCM timbres and their samples packed again; DROP_TAGS left out. ->
    (bytes, {patch: sample bytes}, {patch: why it is empty})."""
    if bank[:4] != b'BNKl' or bank[4] != 4:
        raise SoundsError('bank: not an EA BNKl version 4 bank')
    n, hdr, spu = struct.unpack_from('<HII', bank, 6)
    if hdr + spu != len(bank):
        raise SoundsError('bank: hdrsize + the sound-memory size is not the bank\'s size')
    pts = {}
    for i in range(n):
        o = struct.unpack_from('<I', bank, 0x14 + 4 * i)[0]
        if o:
            pts[i] = 0x14 + 4 * i + o
    parsed = {i: parse_tags(bank, p) for i, p in pts.items()}
    starts = sorted({v for tags, _ in parsed.values() for t, v, _, _ in tags if t in (0x88, 0x89)} | {len(bank)})
    span = {s: starts[k + 1] - s for k, s in enumerate(starts[:-1])}
    heads, data, moved, sizes, empty = {}, b'', {}, {}, {}
    for i in sorted(keep):
        if i not in pts:
            empty[i] = 'no patch in the bank (SSX 2000 plays nothing)'
            continue
        tags, end = parsed[i]
        tims = timbres(tags)
        good = [tm for tm in tims if dict((t, v) for t, v, _, _ in tm).get(0xa0, CODEC_ADPCM) == CODEC_ADPCM]
        if not good:
            empty[i] = 'no PS-ADPCM timbre (codec %s: SSX 2000\'s CPU mixer; not played on PC)' % sorted(
                {dict((t, v) for t, v, _, _ in tm).get(0xa0) for tm in tims})
            continue
        if len(good) < len(tims) and any(t in TABLE_TAGS for tm in tims for t, _, _, _ in tm):
            empty[i] = 'a CPU-mixer timbre beside a table tag (not rewritten)'
            continue
        out = bytearray(bank[pts[i]:pts[i] + 4])
        for k, tm in enumerate(good):
            if k:
                out.append(0xFE)
            for t, v, a, b in tm:
                raw = bytearray(bank[a:b])
                if t in DROP_TAGS:
                    continue
                if t in (0x88, 0x89):
                    if b - a != 6 or not hdr <= v < len(bank):
                        raise SoundsError('bank: patch %d\'s sample offset tag 0x%x' % (i, t))
                    if v not in moved:
                        moved[v] = len(data)
                        data += bank[v:v + span[v]]
                    raw[2:6] = struct.pack('>I', moved[v])      # rebased below
                    sizes[i] = sizes.get(i, 0) + span[v]
                out += raw
        out.append(0xFF)
        heads[i] = bytes(out) + bytes(-len(out) % 4)
    table_end = 0x14 + 4 * n
    newhdr = (table_end + sum(len(h) for h in heads.values()) + 15) & ~15
    out = bytearray(b'BNKl' + bytes([5, 0]) + struct.pack('<HIII', n, newhdr, len(data), 0))
    out += bytes(table_end - len(out))
    at = table_end
    for i in sorted(heads):
        struct.pack_into('<I', out, 0x14 + 4 * i, at - (0x14 + 4 * i))
        at += len(heads[i])
    for i in sorted(heads):
        out += heads[i]
    out += bytes(newhdr - len(out))
    for i in sorted(heads):
        p = 0x14 + 4 * i + struct.unpack_from('<I', out, 0x14 + 4 * i)[0]
        for t, v, a, b in parse_tags(out, p)[0]:
            if t in (0x88, 0x89):
                struct.pack_into('>I', out, a + 2, newhdr + v)
    return bytes(out + data), sizes, empty


def _gate(recs):
    """(once, Debounce frames) of a hit chain's records run at once (module note)."""
    if any(k == ob.STATE and len(b) >= 8 and ob._i(b, 8) == ob.STATE_DEAD for k, b in ob.nodes(recs)) or \
            any(t in ob.PICKUPS for t, _ in recs):
        return True, 0
    ns = ob.nodes(recs)
    if not ns:
        return False, 0
    if ns[0][0] == DEBOUNCE and len(ns[0][1]) >= 8:
        frames = int(ob._f(ns[0][1], 8) * 60.0)
        return (True, 0) if frames <= 0 else (False, frames)     # 0x126ad8: blez, a node of <= 0 frames never ends
    return True, 0


def _sound_ids(recs):
    return [struct.unpack_from('<i', b, 0)[0] for t, b in recs if t == R_SOUND and len(b) >= 4]


def build(up, base, disc, fx, models, instances, names, unsupported, prov, extra=frozenset(), handled=frozenset()):
    """The sounds chunk of track @p up (course file name @p base): -> (sounds.json's object or None, the bank or None).
    @p fx: wfx.read; @p models: wdr.read; @p instances: [(cell, index, decoded)]; @p names: {(cell, index): name};
    @p extra: the patches the particles chunk's box rows play (IR 1.43, round T7T), kept in the bank too; @p handled:
    the (owner, slot) chains whose other sounds those rows play (not listed here as not played)."""
    sid = lambda cell, k: 'og:%s.WDF:cell:%d:instance:%d' % (up, cell, k)
    try:
        e = disc.read(ob.SERIAL)
    except Exception as ex:     # noqa: BLE001 (a folder without the executable)
        unsupported.append({'source': 'og:%s' % ob.SERIAL, 'what': 'sounds: the executable is not read (%s)' % ex})
        return None, None
    bad = check_elf(e)
    if bad:
        unsupported.append({'source': 'og:%s' % ob.SERIAL, 'what': 'sounds: an unknown executable revision (%s)'
                            % ', '.join('0x%x %s' % b for b in bad[:3])})
        return None, None
    inf = disc.read(INF_PATH)
    name = course_key(inf, base, 'BANK')
    if not name:
        unsupported.append({'source': 'og:%s' % INF_PATH, 'what': 'sounds: no BANK for %s' % base})
        return None, None
    big = disc.read(BIG_PATH)
    members = {n.replace('\\', '/').split('/')[-1].lower(): (o, s) for n, o, s in bigf.read(big)[2]}
    at = members.get(name.lower())
    if not at:
        raise SoundsError('%s: no %s' % (BIG_PATH, name))
    bank = big[at[0]:at[0] + at[1]]
    by_ck = {(cell, k): ins for cell, k, ins in instances}
    hits, later, other = [], Counter(), Counter()
    for cell, k, ins in instances:
        if not 0 <= ins['slots'] < len(fx['slots']):
            continue
        for slot, eff in enumerate(fx['slots'][ins['slots']]):
            if eff < 0:
                continue
            recs = ob.records(fx, eff)
            n_all = len(_sound_ids(recs)) + sum(len(_sound_ids(ob.records(fx, ob._i(b, 12))))
                                                for t, b in recs if t == ob.APPLY and len(b) >= 12
                                                and 0 <= ob._i(b, 12) < len(fx['effect_index']))
            if not n_all:
                continue
            mine = ((cell, k), slot) in handled
            if slot != ob.HIT_SLOT or not ins['flags'] & ob.F_HITS or ins['method'] == ob.M_NONE:
                if not mine:
                    other['%d sounds in slot-%d chains%s' % (n_all, slot, '' if slot != ob.HIT_SLOT else
                                                             ' of objects that report no hit')] += 1
                continue
            now = recs
            for j, (t, _) in enumerate(recs):
                if t in (ob.WAIT, ob.SPEED_TEST):
                    now = recs[:j]
                    later['sounds after a wait or a speed test in hit chains'] += 0 if mine else \
                        len(_sound_ids(recs[j:]))
                    break
            once, frames = _gate(now)
            centre, axes = ob._trigger_box(ins, fx, models)
            plays = [((cell, k), i) for i in _sound_ids(now)]
            for t, b in now:
                if t == ob.APPLY and len(b) >= 12:
                    tc, ti, te = struct.unpack_from('<H', b, 0)[0], struct.unpack_from('<H', b, 4)[0], ob._i(b, 12)
                    if (tc, ti) not in by_ck or not 0 <= te < len(fx['effect_index']):
                        continue
                    sub = ob.records(fx, te)
                    for j, (t2, _) in enumerate(sub):
                        if t2 in (ob.WAIT, ob.SPEED_TEST):
                            later['sounds after a wait or a speed test in applied effects'] += \
                                0 if mine else len(_sound_ids(sub[j:]))
                            sub = sub[:j]
                            break
                    plays += [((tc, ti), i) for i in _sound_ids(sub)]
            for (pc, pk), patch in plays:
                m = by_ck[(pc, pk)]['matrix']
                hits.append({'owner': sid(cell, k), 'at': sid(pc, pk), 'patch': patch, 'once': once,
                             'frames': frames, 'pos': [_hex(m[12]), _hex(m[13]), _hex(m[14])],
                             'centre': centre, 'axes': axes, 'name': names.get((cell, k)) or ''})
    keep = {h['patch'] for h in hits} | set(extra)
    if not keep:
        for why, c in sorted((other + later).items()):
            unsupported.append({'source': 'og:%s.WFX:effects' % up, 'what': 'sounds: %d %s: not played' % (c, why)})
        return None, None       # no hit chain plays a sound (Warm Up)
    out, sizes, empty = convert(bank, keep)
    if struct.unpack_from('<I', out, 12)[0] > SPU_LIMIT:
        raise SoundsError('%s: the course\'s sounds take %d KB of sound memory, over the %d KB the port leaves a '
                          'course' % (name, len(out) >> 10, SPU_LIMIT >> 10))
    dropped = Counter(h['patch'] for h in hits if h['patch'] not in sizes)
    hits = [h for h in hits if h['patch'] in sizes]
    for p, why in sorted(empty.items()):
        unsupported.append({'source': 'og:%s:%s' % (BIG_PATH, name), 'what': 'sounds: patch %d (%d hit sounds): %s'
                            % (p, dropped[p], why)})
    for why, c in sorted((other + later).items()):
        unsupported.append({'source': 'og:%s.WFX:effects' % up, 'what': 'sounds: %d chains: %s: not played' % (c, why)
                            if not why.startswith('sounds after') else 'sounds: %d %s: not played' % (c, why)})
    gates = Counter('once' if h['once'] else 'debounce' if h['frames'] else 'every hit' for h in hits)
    prov.setdefault('sounds', []).append({'id': 'og:%s:%s' % (BIG_PATH, name), 'src': {
        'bank': name, 'version': 4, 'patches': sorted(sizes), 'bytes': len(out), 'sites': SITE_NAMES,
        'box_hits': dict(gates)}})
    for h in hits:
        h.pop('name')
    return {'bank': name, 'patches': sorted(sizes),
            'world': {'radius': _hex(0.0), 'vanish': _hex(100.0), 'history': HISTORY},
            'hit': {'camera_range': _hex(0.0), 'history': HISTORY, 'speeds': [0, 0, 0, 0], 'volumes': [0, 0, 0, 0]},
            'scripts': {}, 'hits': [], 'emitters': [], 'banks': [],
            'box_hits': sorted(hits, key=lambda h: (h['owner'], h['at'], h['patch']))}, out
