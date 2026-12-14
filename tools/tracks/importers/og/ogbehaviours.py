"""SSX (2000)'s object behaviours -> the Track IR's behaviours chunk: forces, pickups and dead toggles (round T7D;
docs/tracks/OG.md 15; IR.md 13, 16, 21, 25, 28, 30, 42). Standard library only.

Sources, all on the user's disc, read only: the .wfx's slot sets and effect records (wfx.py), the instances (.wdf,
ogobjects.py) and the .wdr models' mesh boxes. What each record does was read in SLUS_200.95's effect reader 0x123098
(an 18-way jump table at 0x2a8d90) and described in OG.md 15, not transcribed:

- An effect is a list of records (u16 type, u16 size, payload). Type 0 makes a node on the effect's owner (its i32
  +4 the node type, the payload after it; 0x1234c8): the node classes are Tricky's (the allocator's names: Roller,
  Debounce, Counter, Boost, Timer, Rail, UVScroll, TexFlip, Fence, Flag, Cracked, LapBoost, RandomBoost, CrowdBox,
  ZBoost, UVScrollTexFlip, cMeshAnim, TrickTrigger, Particle, AnimObject, AnimCombo, AnimTexFlip; State 5 at
  0x122488) and so are the type numbers; a node's fields are Tricky's (TRICKY.md 13.2) 4 bytes earlier.
- A rider's hit runs entry 1 of the instance's slot set (0x10f6cc -> 0x122e10 -> 0x222970(.., 1)); the owner is the
  instance, the rider the one that hit it. Type 6 runs effect (+12) on another instance (u16 cell +4, u16 index +8;
  0x123304: the instance looked up in the world's table 0x299cc8, a new effect player on it with the same rider).
- Forces (`force`; the port's Boost rule, pc/tracks/race.cpp Forces):
  - Boost (7): i16 mode +8, f32 seconds +12, rate +16, target m/s +20, dir +24 (0x127240). Its update (0x127440)
    adds dir * (target - v . dir) * rate / 60 to a rider in contact with the owner (0x1223c8 -> 0x21ed18, the
    object's own collision test). Mode 1 lives while a rider is in contact or for its seconds; mode 0 never dies and
    acts on every contact unless a signal 1 (record 2 / 8) has paused it for its seconds. Both act on contact only, so
    both are the port's force (a pause started by another object's chain is not run: listed).
  - LapBoost (15): rate +8, target +12, dir +16 (0x1276f8). Its update (0x127918) is Tricky's (TRICKY.md 13.2): the
    pairs of the owner's world box alone (no contact test), a rider in a wipeout damped x 0.95, no lift beyond 10 m
    from the box's vertical axis, the first lifted tick nudges it 20 cm in and 10 cm up, then x 0.92 and the boost;
    a rider whose laps left were 0 at its arrival is let through (+88[k] < 0). OG has no exit table (no TubeEndBoost).
  - ZBoost (18): rate +8, target +12, dir +16, f32 target height +28 (0x128270); **no snap field**: its update
    (0x128450) snaps a caught rider within 40,000 cm below the target to it (gp-29868 = 0x2c1b44, ZBOOST_SNAP), else
    unwipes it (state 5), boosts it and zeroes its horizontal velocity; it lets go at the target height. Tricky's
    ZBoost with that snap.
  - RandomBoost (16): a Boost (0x127e20 calls 0x127240) with a second direction +36 (`random`, IR 1.33): at a
    rider's first contact (0x127f80) the direction is drawn per axis between the two (uniform, 0x210a00) and
    normalised; it holds while the rider stays in contact (0x1281b8 forgets it after a tick without one).
- Pickups (`pickup`; the port's rules, IR 1.10 / 1.17 / 1.21): record 13 (0x10ac10: in Showoff, modes 3 / 5, a rider
  in the air or on a rail raises its trick multiplier to the value, 0x136ec8: Tricky's gem record 14), 16 (0x10ae78:
  the speed power-up timer +172 = max(itself, value): Tricky's 17) and 17 (0x10ae98: the trick power-up timer +176 =
  max, +180 = 1: Tricky's 18); a State node of argument 2 in the chain makes the object dead (DeadNode 0x1226c0:
  live flags' hit, solid and shown bits cleared).
- Dead toggles (`toggle` hide + no_collision): a hit chain that makes another instance dead (type 6 -> an effect
  holding State 2), or its own drawn or solid instance dead (a breakable, a trigger that disappears). A State 2 behind
  waits alone (record 3: the player sleeps, 0x12320c; its countdown 0x122f48 takes 1/60 s a frame) is a delayed
  toggle (`delay`, the waits' sum in s; round T7F: Elysium's finish iris dies 2 s after its first trigger). A rider
  speed test (record 4 of kind 0, 0x12321c: flags 1 ends the effect when the rider's speed +224, |velocity| in cm/s,
  is below f32 +12 km/h x 27.7778 (gp-29980); flags 0 when it is above +12 as given) gates what follows it: the
  trigger boxes of the toggles it makes carry `speed_min` / `speed_max` (cm/s; IR 1.37, round T7H: Mesa's rolling
  pipes die 2 s after a hit at 75 km/h, Merquery's sewer wall trigger at 60 km/h). A random test (kind 1) and every
  other record after a wait are listed, not run. OG's hit
  runs the chain before the solid response (0x10f6d4 tests the solid bit after 0x122e10), so the trigger box is the
  object's collision box grown by the rider's sphere (Tricky's and SSX 3's 100 cm, RIDER_SPHERE) [I: OG's sphere].
Every other node and record goes to `unsupported` with its count (OG.md 15 has the table).
"""
import math
import struct
from collections import Counter

import race as tricky_race          # importers/tricky: mesh_tris (a mesh's world triangles)

NODE, PARTICLE, SIGNAL, WAIT, SPEED_TEST, APPLY, SIGNAL8, RESET = 0, 1, 2, 3, 4, 6, 8, 12
KMH = 27.7778                       # gp-29980 (SLUS_200.95): km/h -> cm/s, the speed test's flags 1
SOUND = 7                   # played by ogsounds.py's box hits (round T7H)
GEM, SPEED, TRICK = 13, 16, 17
PICKUPS = {GEM: 'trick_multiplier', SPEED: 'speed_boost', TRICK: 'trick_boost'}
NODE_NAMES = {0: 'Roller', 2: 'Debounce', 5: 'State', 6: 'Counter', 7: 'Boost', 8: 'Timer', 9: 'Rail',
              10: 'UVScroll', 11: 'TexFlip', 12: 'Fence', 13: 'Flag', 14: 'Cracked', 15: 'LapBoost',
              16: 'RandomBoost', 17: 'CrowdBox', 18: 'ZBoost', 19: 'UVScrollTexFlip', 20: 'cMeshAnim',
              21: 'TrickTrigger', 22: 'Particle', 256: 'AnimObject', 257: 'AnimDelta', 258: 'AnimCombo',
              259: 'AnimTexFlip'}
RECORD_NAMES = {0: 'node', 1: 'particle', 2: 'signal', 3: 'wait', 4: 'speed test', 5: 'time', 6: 'apply effect',
                7: 'sound', 8: 'signal', 9: 'anim start / stop', 10: 'anim stop', 11: 'sound stop', 12: 'reset',
                13: 'trick multiplier', 14: 'time', 15: 'time', 16: 'speed boost', 17: 'trick boost'}
BOOST, LAPBOOST, RANDOMBOOST, ZBOOST = 7, 15, 16, 18
FORCE_NODES = {BOOST: 'Boost', LAPBOOST: 'LapBoost', RANDOMBOOST: 'RandomBoost', ZBOOST: 'ZBoost'}
STATE, STATE_DEAD = 5, 2
DEBOUNCE = 2                    # OG's Debounce node (0x126a10): +8 f32 s; 0 or less never ends (a button's lockout)
ROLLER = 0                  # Roller (848 bytes, init 0x1243d0): a rigid body a rider knocks (OG.md 21.3)
MESHANIM = 20               # cMeshAnim (0x12d4f8): the debris a breakable's hit applies to its hidden junk twin
ZBOOST_SNAP = 40000.0       # cm: 0x128450 compares the gap below the target with gp-29868 (0x2c1b44 = 40,000.0)
RIDER_SPHERE = 100.0        # cm: the rider sphere the port's forces test (race.cpp kRiderSphere) [I: OG's own]
HIT_SLOT = 1
CRACKED = 14                # Cracked (112 bytes, ctor 0x12b3d0): Tricky's (TRICKY.md 20.2), its fields 4 bytes earlier
BREAK_SLOT = 4              # the slot its update runs at strength 0 (0x12b5a4: 0x222970(.., 4)), the break
F_DRAWN, F_HITS, F_SOLID = 0x1, 0x20, 0x80
M_NONE, M_MESH, M_BOX, M_BODY = 0, 1, 2, 3
SERIAL = 'SLUS_200.95'


def _bits(x):
    return struct.unpack('<I', struct.pack('<f', x))[0]


def _h(x):
    return '%08x' % _bits(x)


def records(fx, e):
    """Effect @p e's records: [(type, payload bytes after the 4-byte header)]."""
    n, off = fx['effect_index'][e]
    out, p = [], off
    for _ in range(n):
        t, size = struct.unpack_from('<HH', fx['stream'], p)
        out.append((t, fx['stream'][p + 4:p + size]))
        p += size
    return out


def _f(b, o):
    return struct.unpack_from('<f', b, o - 4)[0]      # o: the offset in the record (header included)


def _i(b, o):
    return struct.unpack_from('<i', b, o - 4)[0]


def nodes(recs):
    """The node records of a record list: [(node type, payload)]."""
    return [(_i(b, 4), b) for t, b in recs if t == NODE and len(b) >= 4]


def _unit(v):
    n = math.sqrt(sum(x * x for x in v))
    return [x / n for x in v] if n > 0 else None


def _force(kind, b):
    """(dir, target m/s, rate 1/s, flat, z target or None, snap cm, second dir or None) of force node @p b."""
    if kind == BOOST:
        return [_f(b, 24), _f(b, 28), _f(b, 32)], _f(b, 20), _f(b, 16), False, None, 0.0, None
    if kind == RANDOMBOOST:
        return ([_f(b, 24), _f(b, 28), _f(b, 32)], _f(b, 20), _f(b, 16), False, None, 0.0,
                [_f(b, 36), _f(b, 40), _f(b, 44)])
    if kind == LAPBOOST:
        return [_f(b, 16), _f(b, 20), _f(b, 24)], _f(b, 12), _f(b, 8), False, None, 0.0, None
    return [_f(b, 16), _f(b, 20), _f(b, 24)], _f(b, 12), _f(b, 8), True, _f(b, 28), ZBOOST_SNAP, None


def _dead_now(fx, e):
    """Whether effect @p e makes its owner dead at once: a State 2 among the records before its first wait or speed
    test (DeadNode 0x1226c0 clears the live flags' hit, solid and shown bits as it is made)."""
    for t, b in records(fx, e):
        if t in (WAIT, SPEED_TEST):
            return False
        if t == NODE and len(b) >= 8 and _i(b, 4) == STATE and _i(b, 8) == STATE_DEAD:
            return True
    return False


def _hit_effect(fx, ins):
    """The hit effect (slot entry 1) of an instance whose hits run it (it reports hits and collides), or -1."""
    if not ins['flags'] & F_HITS or ins['method'] == M_NONE or not 0 <= ins['slots'] < len(fx['slots']):
        return -1
    return fx['slots'][ins['slots']][HIT_SLOT]


def passes(fx, instances):
    """{(cell, index)} of the solid objects a rider passes through (round T7I; OG.md 21.2): OG's rider-object test runs
    the hit chain (0x10f6cc -> 0x122e10) before the solid response, which 0x10f6d4 gives only while the live word's
    solid bit (0x80) is still set, so a chain that makes its own object dead at once (Snow Dream's SSX glass panels,
    the breakables, Mesa's fences) never stops the rider: its walls are dropped (Tricky's importer 39 rule)."""
    out = set()
    for cell, k, ins in instances:
        e = _hit_effect(fx, ins)
        if e >= 0 and ins['flags'] & F_SOLID and _dead_now(fx, e):
            out.add((cell, k))
    return out


def _roller_ok(b):
    """Whether node payload @p b is a Roller with no model of its own (+20..+28 zero: 0x124468's test; every Roller on
    the disc) and a mass (+8) above 0."""
    return len(b) >= 28 and _i(b, 4) == ROLLER and all(_f(b, o) == 0.0 for o in (20, 24, 28)) and _f(b, 8) > 0.0


def cracked(fx, instances):
    """{(cell, index): (strength km/h, hit effect, break effect, cover or None)} of the objects that crack and break
    (round T7S; OG.md 25): a hit chain of one Cracked node (14) on its own instance, beside sounds only, with a break
    (slot 4). OG's Cracked is Tricky's (0x12b3d0 / 0x12b788 / 0x12b520 = TRICKY.md 20.2's 0x145458 / 0x145808 /
    0x1455a0): +8 the lifetime x 60 (+52), +12 the strength (+60), a 30-frame cooldown; the node's first hit is the
    contact that made it; a hit takes |Direct . Normal x Vel| x 0.036 off the strength (gp-29796); at strength <= 0
    the update runs slot 4. The rider-object test runs the hit chain before the solid response (0x10f6cc, 0x10f6d4),
    and the break makes the object dead (State 2), so the object stops a rider only until a hit breaks it (Elysium's
    dividerglass: 2 km/h). A lifetime <= 0 never counts down (0x12b53c `blez`); a positive one (none on the disc) is
    not mapped.
    A hit-only pane (not solid: Megaplex's 88 GlassPane, round T7T) is taken when its break makes exactly one solid
    object dead (an apply (6) of an effect holding State 2: its GlassSurface, the riding surface over it): the cover,
    whose touchdowns stand for the pane's contacts, as Tricky's Megaplex panes (TRICKY.md 20.6)."""
    out = {}
    by_ck = {(cell, k): ins for cell, k, ins in instances}
    for cell, k, ins in instances:
        e = _hit_effect(fx, ins)
        solid = bool(ins['flags'] & F_SOLID)
        if e < 0 or not (solid or ins['flags'] & F_HITS) or ins['method'] not in (M_MESH, M_BOX):
            continue
        recs = records(fx, e)
        ns = nodes(recs)
        if len(ns) != 1 or ns[0][0] != CRACKED or len(ns[0][1]) < 12 or \
                any(t not in (NODE, SOUND) for t, _ in recs):
            continue
        life, strength = _f(ns[0][1], 8), _f(ns[0][1], 12)
        slots = fx['slots'][ins['slots']]
        brk = slots[BREAK_SLOT] if len(slots) > BREAK_SLOT else -1
        if not (life <= 0.0 and strength > 0.0 and brk >= 0):
            continue
        cover = None
        if not solid:
            dead = [(tc, ti) for t, b in records(fx, brk) if t == APPLY and len(b) >= 12
                    for tc, ti in [(struct.unpack_from('<H', b, 0)[0], struct.unpack_from('<H', b, 4)[0])]
                    if (tc, ti) in by_ck and by_ck[(tc, ti)]['flags'] & F_SOLID and 0 <= _i(b, 12) <
                    len(fx['effect_index']) and any(n == STATE and len(bb) >= 8 and _i(bb, 8) == STATE_DEAD
                                                    for n, bb in nodes(records(fx, _i(b, 12))))]
            if len(dead) != 1:
                continue
            cover = dead[0]
        out[(cell, k)] = (strength, e, brk, cover)
    return out


def break_sounds(fx, crk):
    """The patches the breaks of @p crk (cracked's) play (record 7 before a wait: their expire scripts' PlayAudio)."""
    out = set()
    for _, _, brk, _ in crk.values():
        for t, b in records(fx, brk):
            if t in (WAIT, SPEED_TEST):
                break
            if t == SOUND and len(b) >= 4:
                out.add(struct.unpack_from('<i', b, 0)[0])
    return out


def roller_record(fx, e):
    """The Roller node record (payload) when effect @p e is one Roller node alone with no model of its own (+20..+28
    zero: 0x124468's test; every Roller on the disc), else None (round T7I; OG.md 21.3)."""
    if e < 0:
        return None
    recs = records(fx, e)
    if len(recs) != 1 or recs[0][0] != NODE:
        return None
    b = recs[0][1]
    return b if _roller_ok(b) else None


def rollers(fx, instances):
    """{(cell, index): effect} of the objects whose hit runs a Roller alone (the pole guides, barrels, barricades,
    ball markers, penguins): carried as SSX 3 collide scripts (MakeObject + AddRoller: ogscripts.py)."""
    out = {}
    for cell, k, ins in instances:
        e = _hit_effect(fx, ins)
        if roller_record(fx, e) is not None:
            out[(cell, k)] = e
    return out


ANIM, COMBO = 256, 258          # AnimObject (0x19cc48) and AnimCombo (0x19e7d0)
COMBO_START2 = 3                # AnimCombo's signal 3 (0x19eb80): the second part from from2, once (SSX 3's 130)


def hit_anims(fx, instances):
    """{(cell, index): (kind, effect)} of the solid objects whose own hit runs an animation and nothing else but its
    sounds (round OM2, fork issue #69; OG.md 31.4): kind 'combo2' a signal 3 to the AnimCombo its start chain made
    (Megaplex's 13 `movingbarrierpad`: the pad's dip, frames 121-195), 'anim' one AnimObject node (the 2
    `PinBallFlipper`s: the flip). Carried as SSX 3 collide scripts (ogscripts.hit_scripts; the instances report hits,
    IR 1.30), so a rider's contact runs them inside the simulation, as OG's hit chain (run at each hit, no
    Debounce) does."""
    out = {}
    for cell, k, ins in instances:
        e = _hit_effect(fx, ins)
        if e < 0 or not ins['flags'] & F_SOLID:
            continue
        recs = [(t, b) for t, b in records(fx, e) if t != SOUND]
        if len(recs) != 1:
            continue
        t, b = recs[0]
        start = fx['slots'][ins['slots']][0]
        if t == SIGNAL and len(b) >= 8 and _i(b, 4) == COMBO_START2 and start >= 0 and \
                any(n == COMBO for n, _ in nodes(records(fx, start))):
            out[(cell, k)] = ('combo2', e)
        elif t == NODE and len(b) >= 32 and _i(b, 4) == ANIM:
            out[(cell, k)] = ('anim', e)
    return out


def _rows(ins):
    m = ins['matrix']
    return m, [m[0:3], m[4:7], m[8:11]]


def _obox(m, rows, lo, hi, margin):
    """An oriented box (centre, axes as hex) of model-space box lo..hi through instance matrix rows, grown by
    @p margin cm on every side."""
    mid = [(lo[i] + hi[i]) / 2 for i in range(3)]
    centre = [m[12 + j] + sum(mid[i] * rows[i][j] for i in range(3)) for j in range(3)]
    axes = []
    for i in range(3):
        norm = math.sqrt(sum(x * x for x in rows[i])) or 1.0
        half = (hi[i] - lo[i]) / 2 * norm + margin
        axes.append([_h(rows[i][j] / norm * half) for j in range(3)])
    return [_h(x) for x in centre], axes


def _boxes(ins, fx, models):
    """The object's collision boxes in model space: [(lo, hi)]: a mesh object's vertex box, a box object's .wdr mesh
    boxes (0x21f3f4, OG.md 14.4), else []."""
    if ins['method'] == M_MESH and 0 <= ins['cmodel'] < len(fx['cmodels']) and fx['cmodels'][ins['cmodel']]:
        vs = [v[:3] for piece in fx['cmodels'][ins['cmodel']] for v in piece['verts']]
        return [([min(v[i] for v in vs) for i in range(3)], [max(v[i] for v in vs) for i in range(3)])]
    if ins['method'] == M_BOX and 0 <= ins['model'] < len(models):
        return [(list(r['box'][0:3]), list(r['box'][3:6])) for r in models[ins['model']]['meshes']]
    return []


def _world_box(ins):
    return [_h(x) for x in list(ins['min']) + list(ins['max'])]


def _trigger_box(ins, fx, models):
    """A toggle's trigger box: the object's collision box (one: the union of a box object's mesh boxes) grown by the
    rider's sphere, or its world box grown so."""
    m, rows = _rows(ins)
    bx = _boxes(ins, fx, models)
    if bx:
        lo = [min(b[0][i] for b in bx) for i in range(3)]
        hi = [max(b[1][i] for b in bx) for i in range(3)]
        return _obox(m, rows, lo, hi, RIDER_SPHERE)
    ident = (1.0, 0, 0, 0, 0, 1.0, 0, 0, 0, 0, 1.0, 0, 0.0, 0.0, 0.0, 1.0)
    return _obox(ident, [(1.0, 0.0, 0.0), (0.0, 1.0, 0.0), (0.0, 0.0, 1.0)], ins['min'], ins['max'], RIDER_SPHERE)


def _test(ins, fx, models):
    """The force / pickup test of the object (IR 1.14 / 1.17): ('sphere_mesh', tris) for a mesh object,
    ('sphere_box', (centre, axes)) for a box object of one mesh box, else None."""
    if ins['method'] == M_MESH and 0 <= ins['cmodel'] < len(fx['cmodels']) and fx['cmodels'][ins['cmodel']]:
        return 'sphere_mesh', tricky_race.mesh_tris(fx['cmodels'][ins['cmodel']], list(ins['matrix']))
    bx = _boxes(ins, fx, models)
    if ins['method'] == M_BOX and len(bx) == 1:
        m, rows = _rows(ins)
        return 'sphere_box', _obox(m, rows, bx[0][0], bx[0][1], 0.0)
    return None


def _debris(fx, recs, by_ck):
    """The apply records (6) among @p recs (a hit's records before its first wait) whose effect makes a cMeshAnim
    (node 20) on an undrawn instance: [((cell, index), effect)], the junk twins a breakable's hit throws (OG.md
    18.2)."""
    out = []
    for t, b in recs:
        if t == APPLY and len(b) >= 12:
            ck, te = (struct.unpack_from('<H', b, 0)[0], struct.unpack_from('<H', b, 4)[0]), _i(b, 12)
            tw = by_ck.get(ck)
            if tw is not None and not tw['flags'] & F_DRAWN and 0 <= te < len(fx['effect_index']) and \
                    any(k == MESHANIM for k, _ in nodes(records(fx, te))):
                out.append((ck, te))
    return out


def twins(fx, instances):
    """The junk twins (cell, index) of @p instances (ogobjects.instances) that a hit throws as debris: kept as hidden
    instances (IR 1.7 `hidden`) for the hitting object's start script (MakeMeshAnim, ogscripts), and those a Cracked
    object's break throws (its expire script; round T7S)."""
    by_ck = {(cell, k): ins for cell, k, ins in instances}
    out = set()
    for cell, k, ins in instances:
        if not ins['flags'] & F_HITS or ins['method'] == M_NONE or not 0 <= ins['slots'] < len(fx['slots']):
            continue
        e = fx['slots'][ins['slots']][HIT_SLOT]
        if e < 0:
            continue
        recs = records(fx, e)
        for n, (t, _) in enumerate(recs):
            if t in (WAIT, SPEED_TEST):
                recs = recs[:n]
                break
        out |= {ck for ck, _ in _debris(fx, recs, by_ck)}
    for _, _, brk, _ in cracked(fx, instances).values():   # a Cracked object's break (slot 4: round T7S)
        out |= {ck for ck, _ in _debris(fx, _ungated(records(fx, brk)), by_ck)}
    return out


def _ungated(recs):
    """@p recs up to the first wait (record 3) or speed test (record 4)."""
    for n, (t, _) in enumerate(recs):
        if t in (WAIT, SPEED_TEST):
            return recs[:n]
    return recs


def build(up, fx, models, instances, names, ir_ids, unsupported, prov, keep_shown=frozenset(), starts=None):
    """The behaviours of track @p up: forces, pickups and dead toggles (see the module's note). @p fx: wfx.read;
    @p models: wdr.read; @p instances: [(cell, index, decoded instance)]; @p ir_ids: the provenance ids of the IR's
    instances (a toggle or pickup names only those). @p keep_shown: the instance names of triggers whose dead toggles
    are not emitted (the importer's --keep-shown: Aloha's `triggertopdissapear_00`, OG.md 16.4; empty: OG's way).
    @p starts (a list, optional) gets (toggle, [((cell, index), effect[, 'gated'])]) for each toggle with something
    to start: the effect an apply record (6) gives its target (its records before its first wait: animation nodes and
    signals, round T7F), on a breakable's own toggle the debris its hit applies to its junk twins (round T7G) and, on a
    speed-tested toggle of its own instance, the Roller its test lets run (`'gated'`: the effect's records after its
    speed test; Mesa's rolling pipes, round T7Q); run when the group starts (ogscripts.build).
    @return ([behaviour], Counter of what was mapped)"""
    by_ck = {(cell, k): ins for cell, k, ins in instances}
    crk = cracked(fx, instances)
    sid = lambda cell, k: 'og:%s.WDF:cell:%d:instance:%d' % (up, cell, k)
    out, mapped, other, started = [], Counter(), Counter(), Counter()
    toggles = {}                    # target (cell, k) -> [trigger boxes], in the instances' order
    debris = {}                     # a breakable's own toggle -> [(junk twin (cell, k), its cMeshAnim effect)]
    buttons = []                    # (trigger, source, its id, name, the Debounce's s, [((cell, k), effect, 'button')])
    rolls = {}                      # a speed-tested own toggle -> [((cell, k), its effect, 'gated')]: its Roller

    def ungated(recs):
        """The records a hit runs at once: those before the first wait (record 3: the player sleeps) or speed test
        (record 4: 0x12321c ends the effect when the rider's speed fails it)."""
        for k, (t, b) in enumerate(recs):
            if t in (WAIT, SPEED_TEST):
                return recs[:k], True
        return recs, False

    def dead(e):
        now, _ = ungated(records(fx, e))
        return any(k == STATE and len(b) >= 8 and _i(b, 8) == STATE_DEAD for k, b in nodes(now))

    def speed_gate(recs):
        """A rider speed test standing first among @p recs' gated records (record 4 of kind 0, flags 0 or 1:
        0x12321c), or None: (('speed_min' or 'speed_max', the cm/s bits), the records it runs at once (up to the next
        wait or test), every record after it)."""
        now, gated = ungated(recs)
        if not gated or recs[len(now)][0] != SPEED_TEST:
            return None
        b = recs[len(now)][1]
        if len(b) < 12 or _i(b, 4) != 0 or _i(b, 8) not in (0, 1):
            return None
        gate = ('speed_min', _h(_f(b, 12) * KMH)) if _i(b, 8) == 1 else ('speed_max', _h(_f(b, 12)))
        after = recs[len(now) + 1:]
        return gate, ungated(after)[0], after

    def dead_later(e, recs=None):
        """The seconds after which effect @p e (or the records @p recs) makes its owner dead when only waits stand
        before its State 2 (record 3: the player sleeps f32 s, 0x12320c; no speed test, record 4, before it: 0x12321c
        ends the effect on a failed test, which a delay cannot stand for), or None (dead at once, never, or behind a
        speed test)."""
        t = 0.0
        for k, (typ, b) in enumerate(records(fx, e) if recs is None else recs):
            if typ == SPEED_TEST:
                return None
            if typ == WAIT and len(b) >= 4:
                t += _f(b, 4)
            elif typ == NODE and len(b) >= 8 and _i(b, 4) == STATE and _i(b, 8) == STATE_DEAD:
                return t if t > 0 else None
        return None

    def apply_to(t, b, ins, src, me, gate):
        """An apply record (6) @p b of @p ins's hit chain: the dead toggle it makes on its target (behind rider speed
        test @p gate or None), the forces it would start listed."""
        tc, ti = struct.unpack_from('<H', b, 0)[0], struct.unpack_from('<H', b, 4)[0]   # u16 +4, u16 +8
        te = _i(b, 12)
        tgt = by_ck.get((tc, ti))
        if tgt is None or not 0 <= te < len(fx['effect_index']):
            other['an apply record to a missing instance or effect'] += 1
            return
        later = None if dead(te) else dead_later(te)
        if (dead(te) or later is not None) and sid(tc, ti) in ir_ids:
            toggles.setdefault((tc, ti, later or 0.0, gate), []).append((ins, src, me, te))
        for kind, _ in nodes(records(fx, te)):
            if kind in FORCE_NODES:
                started['%s started on another object by a hit' % FORCE_NODES[kind]] += 1
    anims = hit_anims(fx, instances)
    for cell, k, ins in instances:
        if not ins['flags'] & F_HITS or ins['method'] == M_NONE or not 0 <= ins['slots'] < len(fx['slots']):
            continue                # no hit report or no collision: its hit effect never runs
        e = fx['slots'][ins['slots']][HIT_SLOT]
        if e < 0:
            continue
        if (cell, k) in anims and sid(cell, k) in ir_ids:
            mapped['an animation on its own hit (a collide script)'] += 1     # ogscripts.hit_scripts
            continue
        recs, gated = ungated(records(fx, e))
        own_later = dead_later(e) if gated and not dead(e) else None
        sg = speed_gate(records(fx, e))
        sg_dead = sg is not None and any(k2 == STATE and len(b) >= 8 and _i(b, 8) == STATE_DEAD for k2, b in
                                         nodes(sg[1]))
        sg_later = None if sg is None or sg_dead else dead_later(e, sg[2])
        me = sid(cell, k)
        picks = [(t, _f(b, 4)) for t, b in recs if t in PICKUPS and len(b) >= 4]
        # a Roller the speed test lets run, on an object the test's toggle makes dead (Mesa's `railPipesBottom`: test
        # 75 km/h, Roller, wait 2 s, State 2; round T7Q): the toggle's start script runs it (MakeObject + AddRoller)
        sg_roll = sg is not None and (sg_dead or sg_later is not None) and not picks and me in ir_ids and \
            bool(ins['flags'] & (F_DRAWN | F_SOLID)) and any(k2 == ROLLER and _roller_ok(b) for k2, b in nodes(sg[1]))
        if gated:
            later = records(fx, e)[len(recs):]
            for n2, (t, b) in enumerate(later):
                if own_later is not None and t == NODE and _i(b, 4) == STATE and _i(b, 8) == STATE_DEAD:
                    continue        # a delayed dead toggle on its own instance (below)
                if sg is not None and (n2 == 0 or (t == NODE and _i(b, 4) == STATE and _i(b, 8) == STATE_DEAD and
                                                   (sg_dead or sg_later is not None)) or
                                       (t == APPLY and n2 <= len(sg[1])) or
                                       (sg_roll and t == NODE and n2 <= len(sg[1]) and _roller_ok(b))):
                    continue        # the speed test and the dead toggles / applies / Roller it gates (below)
                what = 'node %d (%s)' % (_i(b, 4), NODE_NAMES.get(_i(b, 4), '?')) if t == NODE else \
                    'record %d (%s)' % (t, RECORD_NAMES.get(t, '?'))
                other['%s after a wait or a speed test' % what] += 1
        src = 'og:%s.WFX:effect:%d' % (up, e)
        nm = names.get((cell, k)) or ''
        is_dead = dead(e)
        if picks and me in ir_ids:
            t, value = picks[0]
            test = _test(ins, fx, models)
            if test is None or test[0] != 'sphere_box':
                other['pickup of collision method %d' % ins['method']] += 1
            else:
                p = {'kind': 'pickup', 'value': _h(value), 'dead': is_dead, 'centre': test[1][0],
                     'axes': test[1][1], 'source': src, 'instance': me, 'test': 'sphere_box',
                     'world_box': _world_box(ins)}
                if PICKUPS[t] != 'trick_multiplier':
                    p['effect'] = PICKUPS[t]
                out.append(p)
                mapped[PICKUPS[t]] += 1
                prov.setdefault('behaviours', []).append({'id': me, 'src': {'name': nm, 'node': PICKUPS[t],
                                                                            'effect': e, 'record': t}})
        # a button (round OM; OG.md 30.3): a Debounce on the trigger itself, then applies that start animations
        # and signal them (Megaplex's ramps, pillars, flippers and their buttons): a toggle of no actions whose
        # start script is the applied effects, started again by a hit once the Debounce has ended (`rearm`)
        db = [b for kind, b in nodes(recs) if kind == DEBOUNCE and len(b) >= 8]
        items = []
        if db and recs[0][0] == NODE and _i(recs[0][1], 4) == DEBOUNCE and not picks and not is_dead and \
                starts is not None:     # (a wait's later records: listed above)
            for t, b in recs:
                if t == APPLY and len(b) >= 12:
                    tc, ti, te = struct.unpack_from('<H', b, 0)[0], struct.unpack_from('<H', b, 4)[0], _i(b, 12)
                    if sid(tc, ti) in ir_ids and 0 <= te < len(fx['effect_index']) and not dead(te) and \
                            dead_later(te) is None:
                        items.append(((tc, ti), te, 'button'))
        for kind, b in nodes(recs):
            if kind in FORCE_NODES:
                d, target, rate, flat, zt, snap, d2 = _force(kind, b)
                d = _unit(d)
                if d is None or (d2 is not None and _unit(d2) is None):
                    other['%s with a zero direction' % FORCE_NODES[kind]] += 1
                    continue
                test = ('bounds', None) if kind == LAPBOOST else _test(ins, fx, models)
                if test is None:
                    other['%s on collision method %d' % (FORCE_NODES[kind], ins['method'])] += 1
                    continue
                if test[0] == 'sphere_box':
                    centre, axes = test[1]
                else:
                    ident = (1.0, 0, 0, 0, 0, 1.0, 0, 0, 0, 0, 1.0, 0, 0.0, 0.0, 0.0, 1.0)
                    centre, axes = _obox(ident, [(1.0, 0.0, 0.0), (0.0, 1.0, 0.0), (0.0, 0.0, 1.0)], ins['min'],
                                         ins['max'], 0.0)
                f = {'kind': 'force', 'centre': centre, 'axes': axes, 'dir': [_h(x) for x in d],
                     'target': _h(target * 100.0), 'rate': _h(rate), 'flat': flat, 'lap': None, 'exits': None,
                     'z_target': _h(zt) if zt is not None else None, 'snap': _h(snap), 'test': test[0],
                     'world_box': _world_box(ins), 'source': src, 'instance': me}
                if kind == LAPBOOST:
                    m = ins['matrix']
                    side = _unit([m[0], m[1], 0.0]) or [1.0, 0.0, 0.0]
                    f['lap'] = {'bottom': _h(ins['min'][2]),
                                'centre': [_h((ins['min'][0] + ins['max'][0]) / 2),
                                           _h((ins['min'][1] + ins['max'][1]) / 2)],
                                'side': [_h(side[0]), _h(side[1])]}
                if test[0] == 'sphere_mesh':
                    f['tris'] = test[1]
                if d2 is not None:
                    f['random'] = [_h(x) for x in _unit(d2)]
                out.append(f)
                mapped[FORCE_NODES[kind]] += 1
                src_p = {'name': nm, 'node': FORCE_NODES[kind], 'effect': e, 'test': test[0]}
                if kind == ZBOOST:
                    src_p['snap'] = 'og:%s:elf:0x128450 gp-29868 (0x2c1b44)' % SERIAL
                prov.setdefault('behaviours', []).append({'id': me, 'src': src_p})
            elif kind == ROLLER and roller_record(fx, e) is not None:
                mapped['Roller (a collide script)'] += 1        # ogscripts.py: MakeObject + AddRoller
            elif kind == CRACKED and (cell, k) in crk and me in ir_ids and \
                    (crk[(cell, k)][3] is None or sid(*crk[(cell, k)][3]) in ir_ids):
                strength, _, brk, cover = crk[(cell, k)]
                out.append({'kind': 'cracked', 'instance': me, 'covers': [sid(*cover)] if cover else [],
                            'strength': _h(strength), 'source': src})   # IR 1.9: pc/tracks/hits.cpp; the break:
                                                                        # its expire script
                mapped['Cracked (pc/tracks)'] += 1
                prov.setdefault('behaviours', []).append({'id': me, 'src': {
                    'name': nm, 'node': 'Cracked', 'effect': e, 'break': brk, 'rule': 'og:%s:elf:0x12b3d0, '
                    '0x12b788, 0x12b520 (Tricky\'s 0x145458, 0x145808, 0x1455a0)' % SERIAL}})
            elif kind == CRACKED and not ins['flags'] & F_SOLID:
                other['node 14 (Cracked) on a hit-only pane under a ride surface (OG.md 25)'] += 1
            elif kind == DEBOUNCE and items:
                pass                    # a button's lockout: its toggle's rearm (below)
            elif not (kind == STATE and is_dead and (picks or me in ir_ids)):
                other['node %d (%s)' % (kind, NODE_NAMES.get(kind, '?'))] += 1
        if (is_dead or any(t == APPLY for t, _ in recs)) and nm in keep_shown:
            other['the dead toggles of %s (kept shown: --keep-shown)' % nm] += 1
            continue
        chains = [(recs, is_dead, own_later, None)]
        if sg is not None:
            chains.append((sg[1], sg_dead, sg_later, sg[0]))     # what the rider speed test gates
        for now, own_dead, own_l, gate in chains:
            if (own_dead or own_l is not None) and not picks:
                key = (cell, k, own_l or 0.0, gate)
                if me in ir_ids and ins['flags'] & (F_DRAWN | F_SOLID):
                    toggles.setdefault(key, []).append((ins, src, me, None))
                    for ck, te in _debris(fx, now, by_ck):
                        if sid(*ck) in ir_ids and (ck, te) not in debris.get(key, []):
                            debris.setdefault(key, []).append((ck, te))
                    if gate is not None and sg_roll:
                        rolls.setdefault(key, []).append(((cell, k), e, 'gated'))
                        mapped['Roller behind a speed test (the toggle\'s start script)'] += 1
                else:
                    other['a hit-only object that disappears'] += 1
            if gate is not None:
                for t, b in now:
                    if t == APPLY and len(b) >= 12:
                        apply_to(t, b, ins, src, me, gate)
        if items:
            buttons.append((ins, src, me, nm, _f(db[0], 8), items))
            for t, b in recs:
                if t == APPLY and len(b) >= 12:
                    apply_to(t, b, ins, src, me, None)      # the forces it would start, listed
            continue
        for t, b in recs:
            if t == APPLY and len(b) >= 12:
                apply_to(t, b, ins, src, me, None)
            elif t not in PICKUPS and t not in (NODE, RESET, APPLY, SOUND, PARTICLE):
                # sounds: ogsounds.py (T7H); particles: ogparticles.py (T7P), which lists the ones it does not run
                other['record %d (%s)' % (t, RECORD_NAMES.get(t, '?'))] += 1
    for (tc, ti, later, gate), trig in toggles.items():
        boxes = []
        for ins, src, who, _ in trig:
            centre, axes = _trigger_box(ins, fx, models)
            boxes.append({'centre': centre, 'axes': axes, 'instance': who})
            if gate is not None:
                boxes[-1][gate[0]] = gate[1]    # IR 1.37: the hitting rider's speed test (0x12321c)
        tid = sid(tc, ti)
        t = {'kind': 'toggle', 'actions': ['hide', 'no_collision'], 'instances': [tid], 'triggers': boxes,
             'source': trig[0][1]}
        src_p = {'name': names.get((tc, ti)) or '', 'node': 'State 2 (DeadNode)', 'triggers': len(boxes)}
        if gate is not None:
            src_p['speed_test'] = 'og:%s:elf:0x12321c (rider +224 vs f32 +12; flags 1: x gp-29980 27.7778)' % SERIAL
            mapped['speed-tested dead toggle'] += 1
        if later:
            t['delay'] = _h(later)      # IR 1.35: the group's first hit, then the waits (OG.md 17.1)
            src_p['delay'] = 'og:%s:elf:0x12320c wait, 0x122f48 countdown (gp-29984, 1/60 s)' % SERIAL
            mapped['delayed dead toggle'] += 1
        else:
            mapped['dead toggle'] += 1
        out.append(t)
        prov.setdefault('behaviours', []).append({'id': tid, 'src': src_p})
        applied = sorted({te for _, _, _, te in trig if te is not None})
        items = [((tc, ti), applied[0])] if applied else []
        items += debris.get((tc, ti, later, gate), [])
        items += rolls.get((tc, ti, later, gate), [])[:1]
        if starts is not None and items:
            starts.append((t, items))
            if len(applied) > 1:
                other['a toggle whose triggers apply %d different effects (the first runs)' % len(applied)] += 1
    for ins, src, who, nm, rearm, items in buttons:
        centre, axes = _trigger_box(ins, fx, models)
        tids = []
        for ck, _, _ in items:
            if sid(*ck) not in tids:
                tids.append(sid(*ck))
        t = {'kind': 'toggle', 'actions': [], 'instances': tids,
             'triggers': [{'centre': centre, 'axes': axes, 'instance': who}], 'source': src}
        if rearm > 0:
            t['rearm'] = _h(rearm)      # IR 1.48: a hit starts it again once its Debounce has ended
        out.append(t)
        starts.append((t, items))
        mapped['button (a toggle started again after its Debounce)' if rearm > 0 else 'button (once)'] += 1
        prov.setdefault('behaviours', []).append({'id': who, 'src': {
            'name': nm, 'node': 'Debounce + apply', 'rearm': 'og:%s:elf:0x126a10 Debounce (+8 s)' % SERIAL}})
    for what, n in sorted((other + started).items()):
        unsupported.append({'source': 'og:%s.WFX:hit-effects' % up,
                            'what': '%d hit effect item(s): %s: not run (OG.md 15)' % (n, what)})
    return out, mapped
