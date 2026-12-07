"""SSX (2000)'s start chains -> the Track IR's scripts chunk (IR schema 1.7, IR.md 18; round T7E, notes/tracks/OG.md
16.2). Standard library only.

OG's effect records are Tricky's in another form (OG.md 15.1-15.2: a u16 type and size, the node fields 4 bytes
earlier, other type numbers), and the records this module maps were each read in SLUS_200.95 and found to do what
Tricky's do (TRICKY.md 17.2, 18.2), so OG's slot effects are rewritten as Tricky records and translated by Tricky's
own scripts module (importers/tricky/scripts.py: translate, build) onto SSX 3's world-script functions:

- **AnimObject (256; init 0x19cc48)**: OG +8 u16 Type (0 once, 1 cycle, 2 oscillate: the update 0x19d348), +10 i16
  (4 = backwards, 0x19cd6c), +12 / +16 the from / to frame (from -1 = **frame 1**, to -1 = the model's length), +20
  the rate (the time steps rate x 30 / 60 frames a tick: rate 1 = 30 frames a second, so SSX 3's Speed = 30 x rate),
  +24 the rate's range (0x210a68: rate + range x rand(-1, 1) = SSX 3's AIrangernd, so SpeedRange = 30 x range), +28 a
  lockout (x 60 at +24; no wait: TRICKY.md 18.2's "+32 is not a delay"), +32 a random start (0x210a00 between from and
  to: SSX 3's RandomStart). Tricky's record is the same with the direction in its own word (+40).
- **AnimDelta (257; 0x19e5e0)**: AnimObject's init, posed at once and not running; its signal 2 adds the argument (in
  frames) to its delta (0x19e770), others go to AnimObject's: Tricky's.
- **AnimCombo (258; 0x19e7d0)**: AnimObject's record, then +36 from2 (-1 = the to frame), +40 to2 (-1 = the length),
  +44 rate2 (x 30 / 60 a tick), +48 stop (!= 0 stop, < 0 in place): SSX 3's cAnimComboNode reads the same, from
  Tricky's +44..+56.
- **Signals 2 / 8** (i32 +4, f32 +8 to the owner's node; 8 skips the owner test): AnimObject's handler 0x19e0c8 takes 1
  (a start delay: the argument x 60 ticks) and 4 (the time, frames, inside from..to): Tricky's 1 / 4 (SSX 3's 100 /
  101); AnimDelta's 2 (SSX 3's 140).
- **Wait 3** (f32 +4 s): Tricky's 4. **Apply 6** (u16 cell +4, u16 index +8, i32 effect +12): Tricky's 7 with the
  instance's place in the instances' order.

Every other record is passed as an unknown record (type 1000 + OG's type; a node of another kind as 2000 + its
kind), so a chain holding one is not emitted and is counted in `unsupported` ("record 10NN" / "record 20NN"). Only
the start chains (slot 0, run when the world starts; SSX 3 runs a focus script when a rider nears the object, as for
Tricky's) are given to Tricky's module: the hit chains stay with ogbehaviours.py (forces, pickups, dead toggles).
"""
import struct

import scripts as tricky_scripts    # importers/tricky

NODE, SIGNAL, WAIT, APPLY, SIGNAL8 = 0, 2, 3, 6, 8
ANIM, DELTA, COMBO = 256, 257, 258
BACKWARDS = 4                   # OG +10 / Tricky +40: plays backwards
FROM_DEFAULT = 1.0              # 0x19cc94: a from frame below 0 starts at frame 1.0
RATE_TICKS = 30.0               # OG rate 1 = 30 frames a second = SSX 3's Speed 30 (0x19cd58, cAnimObjectNode)
UNKNOWN, UNKNOWN_NODE = 1000, 2000     # an unmapped OG record type T / node kind K: 1000 + T / 2000 + K
T_NODE, T_SIGNAL, T_WAIT, T_APPLY = 0, 3, 4, 7      # Tricky's record types (importers/tricky/scripts.py)


def _rec(typ, payload):
    """A Tricky record: i32 type, i32 size, the payload."""
    return struct.pack('<ii', typ, 8 + len(payload)) + payload


def _anim(kind, b):
    """OG animation node record @p b (header included) -> a Tricky node record, or None (short)."""
    if len(b) < 36 or (kind == COMBO and len(b) < 52):
        return None
    typ, d = struct.unpack_from('<Hh', b, 8)
    frm, to, rate, rng, lock, rnd = struct.unpack_from('<5fi', b, 12)
    if frm < 0:
        frm = FROM_DEFAULT
    p = struct.pack('<ii5fii', kind, typ, frm, to, rate * RATE_TICKS, rng * RATE_TICKS, lock, rnd,
                    BACKWARDS if d == BACKWARDS else 0)
    if kind == COMBO:
        f2, t2, r2, stop = struct.unpack_from('<3fi', b, 36)
        p += struct.pack('<3fi', f2, t2, r2 * RATE_TICKS, stop)
    return _rec(T_NODE, p)


def adapt(fx, instances):
    """OG's slot sets and effects -> Tricky's decoded SSF form for scripts.translate / build: @p instances in the
    instances' order (ogobjects.instances: (cell, index, decoded)); only slot 0 of each set is kept. The effects'
    records are rewritten as the module's note says."""
    flat = {(cell, k): n for n, (cell, k, _) in enumerate(instances)}
    effects = []
    for e in range(len(fx['effect_index'])):
        n, off = fx['effect_index'][e]
        out, p = [], off
        for _ in range(n):
            t, size = struct.unpack_from('<HH', fx['stream'], p)
            b = fx['stream'][p:p + size]
            p += size
            r = None
            if t == NODE and len(b) >= 8 and struct.unpack_from('<i', b, 4)[0] in (ANIM, DELTA, COMBO):
                r = _anim(struct.unpack_from('<i', b, 4)[0], b)
            elif t in (SIGNAL, SIGNAL8) and len(b) >= 12:
                r = _rec(T_SIGNAL, b[4:12])
            elif t == WAIT and len(b) >= 8:
                r = _rec(T_WAIT, b[4:8])
            elif t == APPLY and len(b) >= 16:
                cell, k = struct.unpack_from('<H', b, 4)[0], struct.unpack_from('<H', b, 8)[0]
                r = _rec(T_APPLY, struct.pack('<ii', flat.get((cell, k), -1), struct.unpack_from('<i', b, 12)[0]))
            if r is None:
                kind = struct.unpack_from('<i', b, 4)[0] if t == NODE and len(b) >= 8 else -1
                r = _rec(UNKNOWN_NODE + kind if kind >= 0 else UNKNOWN + t, b'')
            out.append(r)
        effects.append(out)
    slots = [[s[0]] + [-1] * (len(s) - 1) for s in fx['slots']]
    records = [(0, 0, 0, i['flags'], 0, i['method'], 0, i['slots'] if 0 <= i['slots'] < len(slots) else 0xFFFF)
               for _, _, i in instances]
    return {'instances': list(range(len(instances))), 'records': records, 'slots': slots, 'effects': effects,
            'event_records': [], 'events': []}


def build(up, fx, instances, out, unsupported):
    """The scripts chunk of track @p up (or None) from its start chains: @p out: the IR so far (its provenance's
    instance ids, instances and models: ogobjects.build's). Chains not emitted go to @p unsupported."""
    s = adapt(fx, instances)
    sid = {'og:%s.WDF:cell:%d:instance:%d' % (up, cell, k): n for n, (cell, k, _) in enumerate(instances)}
    ir_of = {}
    for i, p in enumerate(out.provenance['instances']):
        n = sid.get(p['id'])
        if n is not None and n not in ir_of:     # a split model's first group (OG.md 13.2)
            ir_of[n] = i

    def model_info(n):
        mi = out.instances[ir_of[n]][17] if n in ir_of else -1
        if mi < 0:
            return False, False, 0, 0
        m = out.models[mi]
        return any(nd.get('anim') for nd in m['nodes']), False, len(m['materials']), 0
    before = len(unsupported)
    chunk, _ = tricky_scripts.build(up, s, ir_of.get, model_info, unsupported, out.provenance)
    for u in unsupported[before:]:      # Tricky's wording, OG's sources
        u['source'] = 'og:%s.WFX:effects' % up
        u['what'] = u['what'].replace('(TRICKY.md 18)', '(OG.md 16.2; record 10NN = OG record NN, 20NN = OG node NN)')
    for p in out.provenance.get('scripts', []):
        p['id'] = p['id'].replace('tricky:%s.SSF:' % up, 'og:%s.WFX:' % up)
    if chunk:
        for sc in chunk['scripts']:
            sc['source'] = sc['source'].replace('tricky:%s.SSF:' % up, 'og:%s.WFX:' % up)
    return chunk
