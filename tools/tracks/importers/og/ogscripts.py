"""SSX (2000)'s start chains -> the Track IR's scripts chunk (IR schema 1.7, IR.md 18; round T7E, docs/tracks/OG.md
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

**Start scripts of toggles** (round T7F, OG.md 17.2): a toggle a hit makes through an apply record (6) also runs the
applied effect's animation records at once: its records before its first wait, the animation nodes and the signals
(Elysium's iris: AnimDelta, signal 2 with 48 frames: it opens over 1.6 s, then its State 2 after the 2 s wait is the
toggle's delay). They are translated as above into an unbound script, every call naming its instance, which pc/tracks
runs once, when the toggle's group starts (the toggle's `script`, IR 1.35). The applied effect's State nodes are the
toggle's own; any other record there (a sound, particles) is counted and left out.

**Debris** (round T7G, OG.md 18.2): a breakable's hit (its own State 2 at once) applies a cMeshAnim (node 20, init
0x12d4f8) to its undrawn junk twin. OG's record: +8 i32 the type, +12 drag, +16 life (s), +20..+28 a start velocity,
+32..+40 the disperse: Tricky's MeshAnim 4 bytes earlier, with no VelScale word (OG multiplies the contact term by the
constant 0.8, gp-29784), so it is rewritten as Tricky's with VelScale 0.8 and translated by Tricky's module onto
MakeMeshAnim on the twin (kept hidden: ogbehaviours.twins). OG uses a non-zero start velocity as given, in world space
(0x12d65c-0x12d708: no turn, no scale; each mesh moves velocity / 60 a frame, gp-29776), not turned by the matrix as
Tricky's: VelX..Z are the record's, VelScale 0 (SSX 3 then adds no contact term, as OG). The script is the
breakable's toggle's (`script`), run when it is hit, with the hitting rider's contact (pc/tracks StartGroup).

**A Roller behind a speed test** (round T7Q; OG.md 24.1): Mesa's 138 `railPipesBottom` run a speed test (75 km/h), a
Roller (mass 200, elasticity 0.001), a 2 s wait and their own State 2. The test is the toggle's trigger's
(`speed_min`, T7H) and the State 2 its delayed action (T7F), so the Roller goes in the toggle's start script as T7I's
rollers do in their collide scripts (MakeObject + AddRoller, Tricky's opt-in `roller`): run on the first fast hit,
with the hitting rider's contact and the pipe's own sphere tree (pc/tracks StartGroup).
"""
import math
import struct

import scripts as tricky_scripts    # importers/tricky

NODE, SIGNAL, WAIT, SPEED_TEST, APPLY, SIGNAL8 = 0, 2, 3, 4, 6, 8
SOUND = 7                       # OG's record 7: a sound (ogsounds.py plays a hit chain's)
STATE = 5                       # OG's State node (0x122488): a toggle's own action when a start script is made
STATE_DEAD = 2                  # its argument 2: DeadNode (0x1226c0), SSX 3's MakeDead Type 0 (Tricky's STATE_DEAD)
ANIM, DELTA, COMBO = 256, 257, 258
MESHANIM = 20                   # OG's cMeshAnim node (0x12d4f8) = Tricky's N_MESHANIM
ROLLER, UVSCROLL = 0, 10        # OG's Roller (0x1243d0) and UVScroll (0x128748): Tricky's records 4 bytes earlier
TEXFLIP = 11                    # OG's TexFlip (0x129690) = Tricky's N_TEXFLIP (round OM: _texflip)
TEXFLIP_RANDOM = -2             # its start -2: a random frame at each step (0x129888 +0x48), which SSX 3 has not
HIT_SLOT = 1
MESHANIM_VELSCALE = 0.8         # gp-29784 (0x2c1b98): OG's fixed scale of the contact term (0x12d6cc)
BACKWARDS = 4                   # OG +10 / Tricky +40: plays backwards
FROM_DEFAULT = 1.0              # 0x19cc94: a from frame below 0 starts at frame 1.0
RATE_TICKS = 30.0               # OG rate 1 = 30 frames a second = SSX 3's Speed 30 (0x19cd58, cAnimObjectNode)
UNKNOWN, UNKNOWN_NODE = 1000, 2000     # an unmapped OG record type T / node kind K: 1000 + T / 2000 + K
T_NODE, T_SIGNAL, T_WAIT, T_APPLY = 0, 3, 4, 7      # Tricky's record types (importers/tricky/scripts.py)
PARTICLE, SPLINE_PATH, T_PARTICLE = 1, 1, 2    # OG's record 1 of kind 1 (+4): a SplinePath (0x1e6b68); Tricky's
DEBOUNCE = 2                    # OG's Debounce node (0x126a10): the SplinePath's keep-alive (below)
CROWDBOX = 17                   # OG's CrowdBox node (0x12b858): its chain is ogcrowds.py's (round OM3)
ANIMTEXFLIP = 259               # OG's AnimTexFlip node (0x19ee90): with a SplinePath of sequence 3 (SPLINE_LEADER,
SPLINE_LEADER = 3               # 0x1e7538: the race's leader) the chain is ogcrowds.py's car (round OM4)
# OG's SplinePath orientation (+16; 0x1e7370: 2 and 3 take no heading, 1 and 3 no pitch) -> SSX 3's AddMultiSpline
# Orient (kSplineOrient_None 0, Pitch 1, Heading 2, HeadingPitch 3)
SPLINE_ORIENT = {0: 3, 1: 2, 2: 1, 3: 0}
SPLINE_WRAP = 1                 # OG's sequence (+12; 0x1e71c4): 0 ends, 1 wraps, 2 bounces, 3 stops; SSX 3's wraps
KMH_PER_MS = 3.6                # OG's speed (+24) x 100 / 60 cm a frame (0x1e6c84) = m/s; SSX 3's Speed is km/h
TICK = struct.unpack('<f', struct.pack('<f', 1.0 / 60.0))[0]    # gp-0x74A4: the UVScroll timer's step (0x1288c0)
UV_SIGNALS = {1: 201, 2: 200, 3: 202, 4: 203, 5: 204, 6: 205}     # OG UVScroll signal -> SSX 3's (round OM5)


def _rec(typ, payload):
    """A Tricky record: i32 type, i32 size, the payload."""
    return struct.pack('<ii', typ, 8 + len(payload)) + payload


def _f32(x):
    """@p x rounded to float32, to nearest (the PC's SSE)."""
    return struct.unpack('<f', struct.pack('<f', x))[0]


def _f32_chop(x):
    """@p x rounded to float32 toward zero (the PS2's FPU, which never rounds up)."""
    r = _f32(x)
    if abs(r) > abs(x):
        bits = struct.unpack('<I', struct.pack('<f', r))[0] - 1
        r = struct.unpack('<f', struct.pack('<I', bits))[0]
    return r


def _ticks(limit, add):
    """The timer's steps until it reaches @p limit (0x1288c0: time += 1/60, then time >= limit), summing with
    @p add, and the sums before and at that step."""
    t, n = 0.0, 0
    while True:
        prev, t, n = t, add(t + TICK), n + 1
        if t >= limit:
            return n, prev, t


def ps2_time(limit):
    """A UVScroll phase length @p limit (s) the PC's timer (SSE, round to nearest) ends on the PS2's frame (round
    toward zero; round OM, fork issue #66: Megaplex's flipping billboards, TimeOn 0.5 of a two-image texture, end 29
    frames in on the PC, 1/60 short of the next image, and drift): the PS2's count of 1/60 steps, as the midpoint
    between the PC's sums before and at that count. @p limit itself when the counts agree or it is 0."""
    if not limit > 0.0 or limit > 600.0:
        return limit
    n, _, _ = _ticks(limit, _f32_chop)
    if _ticks(limit, _f32)[0] == n:
        return limit
    t = 0.0
    for _ in range(n - 1):
        t = _f32(t + TICK)
    return _f32((t + _f32(t + TICK)) / 2)


def _uvscroll(b):
    """OG UVScroll record @p b (header included) -> Tricky's node record: the kind, then the fields as Tricky's;
    the phases of a mode that runs at a constant speed (0 and 2; 1 eases) on the PS2's frames (ps2_time)."""
    kind, mode, u, v, on, off, dur = struct.unpack_from('<2i5f', b, 4)
    if mode in (0, 2):
        on, off = ps2_time(on), ps2_time(off)
    return _rec(T_NODE, struct.pack('<2i5f', kind, mode, u, v, on, off, dur))


def _texflip(b):
    """OG TexFlip record @p b (header included; 0x129690: +8 the start frame, below 0 a random one (ceil(rand x 7)),
    +12 unused, +16 frames a second, +20 the duration in s, 0 for ever) -> Tricky's node record (+12 start, +16
    backwards, +20 fps, +24 duration, +28 mode): OG's update (0x129888) steps forward and wraps to frame 0, SSX 3's
    kTexFlip_Sequence (a negative StartId picks a random start); or None (start -2, short)."""
    if len(b) < 24:
        return None
    start, fps, dur = struct.unpack_from('<i', b, 8)[0], struct.unpack_from('<f', b, 16)[0], \
        struct.unpack_from('<f', b, 20)[0]
    if start == TEXFLIP_RANDOM:
        return None
    return _rec(T_NODE, struct.pack('<3iffi', TEXFLIP, max(start, -1), 0, fps, dur, 0))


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


def _spline_path(b):
    """OG's SplinePath record @p b (record 1 of kind 1, header included; 0x1e6b68) -> the Tricky-form record of
    importers/tricky/scripts.py's opt-in `splinepath` (AddMultiSpline's fields, SSX 3's units), or None (short, or a
    sequence other than a wrap). OG: +10 u16 the spline (the .wdx's, the IR's rail of that index), +12 the sequence,
    +16 the orientation, +20 the copies, +24 the speed (m/s), +28 a heading (rad) added to the yaw's pi / 2
    (gp-22448; 0x1e73c4), +32 draw the spline, +36..+48 its colour (A, R, G, B: 0x218b58's, SSX 3's tARGB order)."""
    if len(b) < 52:
        return None
    spline, seq, orient, n, speed, heading, draw = struct.unpack_from('<H2ii2fi', b, 10)
    if seq != SPLINE_WRAP or orient not in SPLINE_ORIENT or n <= 0:
        return None
    return _rec(T_PARTICLE, struct.pack('<3i6f2i', SPLINE_PATH, spline, SPLINE_ORIENT[orient], speed * KMH_PER_MS,
                                        90.0 + heading * 180.0 / math.pi, *struct.unpack_from('<4f', b, 36),
                                        1 if draw else 0, n))


def spline_owners(fx, instances):
    """{(cell, index)} of @p instances (ogobjects.instances) whose start effect (slot 0) holds a SplinePath that
    adapt converts (record 1 of kind 1; _spline_path): Snow Dream's chair lifts. SLUS_200.95 draws each copy with
    the matrix S x A (the draw 0x1e7628 builds S at 0x1e7c18: rows (1 0 0), (0 0 1), (0 -1 0), the model's y up onto
    A's third row; A the copy's heading / pitch at its spline point, 0x1e7370), never the instance's own matrix
    (round TF2, OG.md 28.3)."""
    out = set()
    for cell, k, ins in instances:
        if not 0 <= ins['slots'] < len(fx['slots']) or fx['slots'][ins['slots']][0] < 0:
            continue
        n, p = fx['effect_index'][fx['slots'][ins['slots']][0]]
        for _ in range(n):
            t, size = struct.unpack_from('<HH', fx['stream'], p)
            b = fx['stream'][p:p + size]
            p += size
            if t == PARTICLE and len(b) >= 8 and struct.unpack_from('<i', b, 4)[0] == SPLINE_PATH and \
                    _spline_path(b) is not None:
                out.add((cell, k))
    return out


def adapt(fx, instances, rollers=None, shared=None):
    """OG's slot sets and effects -> Tricky's decoded SSF form for scripts.translate / build: @p instances in the
    instances' order (ogobjects.instances: (cell, index, decoded)); slot 0 of each set is kept, and slot 1 where it
    is a Roller chain (@p rollers: ogbehaviours.rollers' effects). The effects' records are rewritten as the module's
    note says. @p shared (a Counter, optional) gets what the UVScroll carriers' models give (model_scrolls)."""
    flat = {(cell, k): n for n, (cell, k, _) in enumerate(instances)}
    roller_fx = set((rollers or {}).values())
    effects = []
    for e in range(len(fx['effect_index'])):
        n, off = fx['effect_index'][e]
        out, p, keep_alive, leader = [], off, [], False
        for _ in range(n):
            t, size = struct.unpack_from('<HH', fx['stream'], p)
            b = fx['stream'][p:p + size]
            p += size
            r = None
            if t == NODE and len(b) >= 8 and struct.unpack_from('<i', b, 4)[0] in (ANIM, DELTA, COMBO):
                r = _anim(struct.unpack_from('<i', b, 4)[0], b)
            elif t == NODE and len(b) >= 32 and struct.unpack_from('<i', b, 4)[0] == UVSCROLL:
                r = _uvscroll(b)
            elif t == NODE and len(b) >= 8 and struct.unpack_from('<i', b, 4)[0] == TEXFLIP:
                r = _texflip(b)
            elif t == NODE and len(b) >= 32 and struct.unpack_from('<i', b, 4)[0] == ROLLER:
                r = _rec(T_NODE, b[4:32])       # the kind, then the fields as Tricky's (module note)
            elif t == NODE and len(b) >= 44 and struct.unpack_from('<i', b, 4)[0] == MESHANIM:
                r = _rec(T_NODE, struct.pack('<i', MESHANIM) + b[8:44] + struct.pack('<f', MESHANIM_VELSCALE))
            elif t in (SIGNAL, SIGNAL8) and len(b) >= 12:
                r = _rec(T_SIGNAL, b[4:12])
            elif t == WAIT and len(b) >= 8:
                r = _rec(T_WAIT, b[4:8])
            elif t == APPLY and len(b) >= 16:
                cell, k = struct.unpack_from('<H', b, 4)[0], struct.unpack_from('<H', b, 8)[0]
                r = _rec(T_APPLY, struct.pack('<ii', flat.get((cell, k), -1), struct.unpack_from('<i', b, 12)[0]))
            elif t == PARTICLE and len(b) >= 8 and struct.unpack_from('<i', b, 4)[0] == SPLINE_PATH:
                r = _spline_path(b)
                leader = leader or (len(b) >= 16 and struct.unpack_from('<i', b, 12)[0] == SPLINE_LEADER)
            elif t == NODE and len(b) >= 12 and struct.unpack_from('<if', b, 4) == (DEBOUNCE, -1.0):
                keep_alive.append(len(out))
            if r is None:
                kind = struct.unpack_from('<i', b, 4)[0] if t == NODE and len(b) >= 8 else -1
                r = _rec(UNKNOWN_NODE + kind if kind >= 0 else UNKNOWN + t, b'')
            out.append(r)
        if any(struct.unpack_from('<i', r, 0)[0] == UNKNOWN_NODE + CROWDBOX for r in out):
            out = []            # the CrowdBox stands: ogcrowds.py's (crowdboxes.json, round OM3; OG.md 32)
        if any(struct.unpack_from('<i', r, 0)[0] == UNKNOWN_NODE + ANIMTEXFLIP for r in out) and leader:
            out = []            # the leader-following car: ogcrowds.py's (IR 1.53 `cars`, round OM4; OG.md 33)
        if any(struct.unpack_from('<2i', r, 0) == (T_PARTICLE, 52) for r in out):
            # a Debounce of -1 s beside a SplinePath is its keep-alive (0x1e7298: the path ends when its owner holds
            # no node; a Debounce of 0 frames or fewer never ends, OG.md 19.2): SSX 3's MakeObject holds the path
            out = [r for j, r in enumerate(out) if j not in keep_alive]
        effects.append(out)
    slots = [[s[0], s[HIT_SLOT] if s[HIT_SLOT] in roller_fx else -1] + [-1] * (len(s) - 2) for s in fx['slots']]
    records = [(0, 0, 0, i['flags'], 0, i['method'], 0, i['slots'] if 0 <= i['slots'] < len(slots) else 0xFFFF)
               for _, _, i in instances]
    model_scrolls(instances, effects, slots, records, shared)
    return {'instances': list(range(len(instances))), 'records': records, 'slots': slots, 'effects': effects,
            'event_records': [], 'events': [], 'roller': True, 'splinepath': True}


def model_scrolls(instances, effects, slots, records, shared=None):
    """A UVScroll scrolls its owner's model on every instance of that model (round T7I; OG.md 21.4): the node's draw
    (0x128c10) writes its u / v offsets into the model's own GS packet, per material (+52), unless its box test
    (0x1be110) has it draw its owner itself with them; so OG puts one carrier per model, often far off the course
    (`eventturnsignalL_9999`, `jumboflake_9999`), and every placed instance of the model scrolls in step. SSX 3's
    AddUVScroll is per instance (cMoveNode's texture matrix), so each instance of a carrier's model with no start
    chain of its own takes the carrier's start effect (@p slots and @p records are changed in place); one with its
    own (a spinning snowflake's AnimObject) keeps it and is counted in @p shared."""
    carrier = {}                # model -> the carrier's slot-0 effect (the first carrier, in the instances' order)
    for n, (_, _, ins) in enumerate(instances):
        k = records[n][7]
        e = slots[k][0] if k != 0xFFFF else -1
        if e >= 0 and any(struct.unpack_from('<i', r, 0)[0] == T_NODE and len(r) >= 12 and
                          struct.unpack_from('<i', r, 8)[0] == UVSCROLL for r in effects[e]):
            carrier.setdefault(ins['model'], e)
    sets = {}
    for n, (_, _, ins) in enumerate(instances):
        e = carrier.get(ins['model'])
        k = records[n][7]
        if e is None or (k != 0xFFFF and slots[k][0] == e):
            continue
        if k != 0xFFFF and slots[k][0] >= 0:
            if shared is not None:
                shared['a model\'s UVScroll on an instance with its own start chain'] += 1
            continue
        hit = slots[k][HIT_SLOT] if k != 0xFFFF else -1
        if (e, hit) not in sets:
            sets[(e, hit)] = len(slots)
            slots.append([e, hit] + [-1] * 5)
        records[n] = records[n][:7] + (sets[(e, hit)],)
        if shared is not None:
            shared['instances given their model\'s UVScroll'] += 1


def build(up, fx, instances, out, unsupported, starts=(), rollers=None, cracked=None):
    """The scripts chunk of track @p up (or None) from its start chains: @p out: the IR so far (its provenance's
    instance ids, instances and models: ogobjects.build's). Chains not emitted go to @p unsupported. @p starts:
    ogbehaviours.build's (toggle, [((cell, index), effect)]): each toggle whose items start an animation or debris
    gets its `script` (the module's note). @p rollers: ogbehaviours.rollers': their hit chains as collide scripts.
    @p cracked: ogbehaviours.cracked': each object's break as its expire script (round T7S)."""
    from collections import Counter
    shared = Counter()
    s = adapt(fx, instances, rollers, shared)
    for what, c in sorted(shared.items()):
        unsupported.append({'source': 'og:%s.WFX:effects' % up, 'what': '%d %s (OG.md 21.4)' % (c, what)})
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
        flips = [len(out.materials[x]['flip']) for x in m['materials'] if 'flip' in out.materials[x]]
        return any(nd.get('anim') for nd in m['nodes']), bool(flips), len(m['materials']), flips[0] if flips else 0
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
    flat = {(cell, k): n for n, (cell, k, _) in enumerate(instances)}
    left = {}

    st = tricky_scripts.start_nodes(s)

    def item_calls(ck, e, gated=False, button=False):
        """The calls effect @p e starts at once on instance @p ck (its animation nodes, debris and signals before its
        first wait; @p gated: the records after its speed test, a Roller among them: round T7Q), or None when it
        starts none, @p ck is not emitted or the records do not translate."""
        now, anim = [], False
        recs = s['effects'][e]
        if gated:               # the records after the speed test (its toggle's trigger tests the speed)
            recs = recs[next(j for j, r in enumerate(recs) if struct.unpack_from('<i', r, 0)[0] ==
                             UNKNOWN + SPEED_TEST) + 1:]
        for r in recs:
            typ = struct.unpack_from('<i', r, 0)[0]
            if typ == T_WAIT or typ == UNKNOWN + SPEED_TEST:
                break
            kind = struct.unpack_from('<i', r, 8)[0] if typ == T_NODE else -1
            if typ == T_NODE and (kind in (ANIM, DELTA, COMBO, MESHANIM) or (gated and kind == ROLLER)):
                now.append(r)
                anim = True
            elif typ == T_SIGNAL:
                now.append(r)
            elif typ not in (UNKNOWN_NODE + STATE, UNKNOWN + SOUND):     # the toggle's own actions; a
                # sound is played by its trigger's box hit (ogsounds.py, round T7H)
                what = 'record %d' % (typ - UNKNOWN) if typ >= UNKNOWN and typ < UNKNOWN_NODE else \
                    'node %d' % (typ - UNKNOWN_NODE) if typ >= UNKNOWN_NODE else 'record %d' % typ
                left[what] = left.get(what, 0) + 1
        if not (anim or (button and now)) or flat.get(ck) not in ir_of:
            return None
        s2 = dict(s, effects=s['effects'] + [now])
        # a button's signals (round OM) go to the node its target's start chain made (its AnimDelta)
        ch = tricky_scripts.translate(s2, len(s['effects']), flat[ck], start_node=st.get if button else None)
        if ch.fail or ch.later:
            why = 'a start script that does not translate (%s)' % (ch.fail or ['a later step'])[0]
            left[why] = left.get(why, 0) + 1
            return None
        calls = []
        for f, a in ch.calls:
            b = {}
            for k, v in a.items():
                if k == 'InstId':
                    b[k] = {'instance': ir_of[v]}
                elif k == 'SplineId' and isinstance(v, tuple) and v[0] == 'rail':
                    b[k] = {'rail': v[1]}       # IR 1.42: the IR rail (OG's .wdx spline of that index)
                elif k == 'Vel' and isinstance(v, tuple) and v[0] == tricky_scripts.MESHANIM_VEL:
                    for c, name in enumerate(('VelX', 'VelY', 'VelZ')):
                        b[name] = tricky_scripts._hex(v[2][c])      # OG: as given, world space (module note)
                else:
                    b[k] = v
            calls.append([f, b])
        return calls

    bank_patches = set((out.sounds or {}).get('patches', []))
    slot0 = {(c, k): fx['slots'][i['slots']][0] for c, k, i in instances if 0 <= i['slots'] < len(fx['slots'])}

    def machine_calls(ck, e, sounds, kind):
        """Round OM5 (ogmachines.py, OG.md 34): the look of effect @p e on @p ck, whose node is of @p kind: its
        animation node and the signals after it (item_calls), a timed UVScroll (MakeDebounce for its time, then
        AddUVScroll on it: SSX 3's debounce node runs and draws its modifiers and its end takes them away, as Tricky's
        timed TexFlip, round MX2), signals to a UVScroll (OG 1-6 -> SSX 3's cUVScrollModifier::signal 201, 200, 202,
        203, 204, 205) or an animation (AnimObject 1 / 4 -> 100 / 101, AnimDelta 2 -> 140) and, with @p sounds, its
        sounds in the course bank (PlayAudio). None when @p ck is not emitted or nothing translates."""
        if flat.get(ck) not in ir_of:
            return None
        me = {'instance': ir_of[flat[ck]]}
        recs = _og_records(fx, e)
        calls = []
        if any(t == NODE and struct.unpack_from('<i', b, 4)[0] in (ANIM, DELTA, COMBO) for t, b in recs):
            c = item_calls(ck, e, button=True)
            if c is None:
                return None
            calls += c
        else:
            uvmode = None       # the UVScroll's mode: this effect's (a timed scroll) or the start chain's
            for t, b in recs + (_og_records(fx, slot0[ck]) if slot0.get(ck, -1) >= 0 else []):
                if t == NODE and struct.unpack_from('<i', b, 4)[0] == UVSCROLL and len(b) >= 32 and uvmode is None:
                    uvmode = struct.unpack_from('<i', b, 8)[0]
            for t, b in recs:
                if t == NODE and struct.unpack_from('<i', b, 4)[0] == UVSCROLL and len(b) >= 32:
                    _, mode, u, v, on, off, dur = struct.unpack_from('<2i5f', b, 4)
                    if mode in (0, 2):
                        on, off = ps2_time(on), ps2_time(off)
                    a = {'InstId': me, 'UScroll': tricky_scripts._hex(u), 'VScroll': tricky_scripts._hex(v),
                         'TimeOn': tricky_scripts._hex(on), 'TimeOff': tricky_scripts._hex(off)}
                    if tricky_scripts.UVSCROLL_TYPE.get(mode) is not None:
                        a['Type'] = tricky_scripts.UVSCROLL_TYPE[mode]
                    calls.append(['MakeDebounce', {'InstId': me, 'Time': tricky_scripts._hex(dur)}])
                    calls.append(['AddUVScroll', a])
                elif t in (SIGNAL, SIGNAL8) and len(b) >= 12:
                    sig, arg = struct.unpack_from('<if', b, 4)
                    to = {'uv': UV_SIGNALS, 'timer': UV_SIGNALS, 'delta': {1: 100, 2: 140, 4: 101},
                          'anim': {1: 100, 4: 101}, 'start': {1: 100, 4: 101}}.get(kind, {}).get(sig)
                    if to in (202, 203) and kind in ('uv', 'timer') and uvmode in (0, 2):
                        arg = ps2_time(arg)     # a phase length on the PS2's frames, as the record's (_uvscroll)
                    if to is not None:
                        calls.append(['Signal', {'InstId': me, 'Signal': to, 'Arg': tricky_scripts._hex(arg)}])
        for t, b in recs:
            if sounds and t == SOUND and len(b) >= 8 and struct.unpack_from('<i', b, 4)[0] in bank_patches:
                calls.append(['PlayAudio', {'InstId': me, 'SoundId': struct.unpack_from('<i', b, 4)[0]}])
        return calls or None

    for toggle, items in starts:
        calls, srcs, n = [], [], None
        for item in items:
            ck, e = item[:2]
            if item[2:3] == ('machine',):
                c = machine_calls(ck, e, item[3], item[4])
                if c is not None:
                    calls += c
                    srcs.append(e)
                    n = flat[ck] if n is None else n
                continue
            c = item_calls(ck, e, item[2:] == ('gated',), item[2:] == ('button',))
            if c is None:
                continue
            calls += c
            srcs.append(e)
            n = flat[ck] if n is None else n
        if not calls:
            continue
        if chunk is None:
            chunk = {'scripts': [], 'bindings': []}
        src = 'og:%s.WFX:effect:%s' % (up, '+'.join(str(e) for e in srcs))
        for k, sc in enumerate(chunk['scripts']):
            if sc['calls'] == calls:
                toggle['script'] = k
                break
        else:
            toggle['script'] = len(chunk['scripts'])
            chunk['scripts'].append({'calls': calls, 'source': src})
            out.provenance.setdefault('scripts', []).append({'id': src, 'src': {'event': 'toggle start',
                                                                                 'instance': n}})
    for what, c in sorted(left.items()):
        unsupported.append({'source': 'og:%s.WFX:effects' % up,
                            'what': '%d %s in a toggle\'s applied effect: not run (OG.md 17.2)' % (c, what)})
    # a Cracked object's break (round T7S, OG.md 25): its slot-4 effect as its expire script, which pc/tracks' Cracked
    # runs at strength 0 (hits.cpp): State 2 on itself -> MakeDead, an apply -> what the applied effect starts on its
    # target (the junk twin's MakeMeshAnim) and MakeDead where that effect holds a State 2
    left = {}
    bank = set((out.sounds or {}).get('patches', []))
    for ck, (_, _, brk, _) in sorted((cracked or {}).items(), key=lambda kv: flat[kv[0]]):
        n = flat[ck]
        if n not in ir_of:
            continue
        calls = []
        for t, b in _og_records(fx, brk):
            if t == NODE and len(b) >= 12 and struct.unpack_from('<2i', b, 4) == (STATE, STATE_DEAD):
                calls.append(['MakeDead', {'InstId': 'self', 'Type': tricky_scripts.STATE_DEAD[STATE_DEAD]}])
            elif t == APPLY and len(b) >= 16:
                tc, ti = struct.unpack_from('<H', b, 4)[0], struct.unpack_from('<H', b, 8)[0]
                te = struct.unpack_from('<i', b, 12)[0]
                c = item_calls((tc, ti), te) if 0 <= te < len(s['effects']) else None
                calls += c or []
                if flat.get((tc, ti)) in ir_of and any(
                        tt == NODE and len(bb) >= 12 and struct.unpack_from('<2i', bb, 4) == (STATE, STATE_DEAD)
                        for tt, bb in _og_records(fx, te)):
                    calls.append(['MakeDead', {'InstId': {'instance': ir_of[flat[(tc, ti)]]},
                                               'Type': tricky_scripts.STATE_DEAD[STATE_DEAD]}])
            elif t == SOUND and len(b) >= 8 and struct.unpack_from('<i', b, 4)[0] in bank:
                # the break's sound (0x1233d0 -> 0x1fe810: the course bank's patch at the owner): PlayAudio, which
                # pc/tracks/sounds.cpp plays on an imported track (round T7T)
                calls.append(['PlayAudio', {'InstId': 'self', 'SoundId': struct.unpack_from('<i', b, 4)[0]}])
            else:
                what = 'record %d (a sound not in the course bank)' % t if t == SOUND else 'record %d' % t
                left[what] = left.get(what, 0) + 1
        if not calls:
            continue
        if chunk is None:
            chunk = {'scripts': [], 'bindings': []}
        src = 'og:%s.WFX:effect:%d' % (up, brk)
        for k, sc in enumerate(chunk['scripts']):
            if sc['calls'] == calls:
                break
        else:
            k = len(chunk['scripts'])
            chunk['scripts'].append({'calls': calls, 'source': src})
            out.provenance.setdefault('scripts', []).append({'id': src, 'src': {'event': 'expire', 'instance': n}})
        bind = [bd for bd in chunk['bindings'] if bd['instance'] == ir_of[n]]
        if bind and 'expire' in bind[0]:
            left['a Cracked break on an instance with an expire script'] = \
                left.get('a Cracked break on an instance with an expire script', 0) + 1
        elif bind:
            bind[0]['expire'] = k
        else:
            chunk['bindings'].append({'instance': ir_of[n], 'expire': k})
            chunk['bindings'].sort(key=lambda bd: bd['instance'])
    for what, c in sorted(left.items()):
        unsupported.append({'source': 'og:%s.WFX:effects' % up,
                            'what': '%d %s in a Cracked break (slot 4): not run (OG.md 25)' % (c, what)})
    return chunk


def _og_records(fx, e):
    """OG effect @p e's records up to its first wait or speed test: [(OG type, the record, header included)]."""
    n, off = fx['effect_index'][e]
    out, p = [], off
    for _ in range(n):
        t, size = struct.unpack_from('<HH', fx['stream'], p)
        if t in (WAIT, SPEED_TEST):
            break
        out.append((t, fx['stream'][p:p + size]))
        p += size
    return out


COUNTDOWN_EFFECT = 0            # world effect 0 (0x2229e8 slot 0; called at 0x1022b4, a race-state method's)
COUNTDOWN_STEP = 60             # AI ticks between SSX 3's countdown seconds (cCountdownHandler: 180, 120, 60, 0)
TEXFLIP_SET = 301               # SSX 3's kTexFlipSignal_SetTexture (Tricky's TexFlip signal 2: SIGNALS)
COUNTDOWN_AFTER_MAX = 600       # the latest step after the gate (AI ticks; IR 1.50: a step's `left` down to -600)


def countdown(up, fx, instances, out, unsupported):
    """The start lights (round OM, the SSX (2000) half of fork issue #58; OG.md 30.4, 31.5): world effect 0 applies a
    TexFlip held on one frame (fps 0) for a duration (7 s) to each light (Megaplex's `startlightshang_00`, Merqury's
    four `startlightshang_N000`), then, after waits, TexFlip signals 2 (the frame) to them; the TexFlip's end (its
    duration, 0x129888: the node deletes itself, and its destructor, 0x129ac8 -> 0x129548, gives the material its own
    texture back: the flipbook's frame 0, the lights off) comes 4.5 s after the last signal. -> the lights' start
    script (bound, focus: MakeObject + AddTexFlip at the start frame, speed 0) in @p out.scripts and the IR 1.48
    behaviour `countdown`: one unbound script per step (a Signal 301 to each light), run as SSX 3's countdown shows 3,
    2, 1 and opens the gate, the last signal on the gate's tick, and (IR 1.50, round OM2) the TexFlip's end as a step
    the duration less the last signal's time after the gate (`left` below 0: AI ticks after it), frame 0. None when
    the effect holds no such lights."""
    if len(fx['effect_index']) <= COUNTDOWN_EFFECT:
        return None
    flat = {(cell, k): n for n, (cell, k, _) in enumerate(instances)}
    sid = {'og:%s.WDF:cell:%d:instance:%d' % (up, cell, k): n for n, (cell, k, _) in enumerate(instances)}
    ir_of = {}
    for i, p in enumerate(out.provenance['instances']):
        n = sid.get(p['id'])
        if n is not None and n not in ir_of:
            ir_of[n] = i
    lights, start, dur, frames, why, now, at = [], None, None, [], None, 0.0, None
    for t, b in _all_records(fx, COUNTDOWN_EFFECT):
        if t == WAIT and len(b) >= 8:
            now += struct.unpack_from('<f', b, 4)[0]
            continue
        if t != APPLY or len(b) < 16:
            why = 'record %d' % t
            break
        ck = (struct.unpack_from('<H', b, 4)[0], struct.unpack_from('<H', b, 8)[0])
        te = struct.unpack_from('<i', b, 12)[0]
        n = flat.get(ck)
        if n is None or n not in ir_of or not 0 <= te < len(fx['effect_index']):
            why = 'an apply to a missing instance'
            break
        for t2, b2 in _all_records(fx, te):
            if t2 == NODE and len(b2) >= 24 and struct.unpack_from('<i', b2, 4)[0] == TEXFLIP and n not in lights:
                s0, fps, d = struct.unpack_from('<i', b2, 8)[0], *struct.unpack_from('<2f', b2, 16)
                if fps != 0.0 or s0 < 0 or (start is not None and (s0, d) != (start, dur)) or frames:
                    why = 'a TexFlip that runs, or lights that differ'
                    break
                lights.append(n)
                start, dur = s0, d
            elif t2 in (SIGNAL, SIGNAL8) and len(b2) >= 12 and n in lights and \
                    struct.unpack_from('<i', b2, 4)[0] == 2:
                f = struct.unpack_from('<f', b2, 8)[0]
                if not frames or frames[-1][0] != now:
                    frames.append((now, f, []))
                elif frames[-1][1] != f:
                    why = 'lights given different frames'
                    break
                frames[-1][2].append(n)
            else:
                why = 'record %d in an applied effect' % t2
                break
        if why:
            break
    if not lights or not frames or why or len(frames) > 180 // COUNTDOWN_STEP + 1 or \
            any(sorted(f[2]) != sorted(lights) for f in frames):
        if lights or why:
            unsupported.append({'source': 'og:%s.WFX:effect:%d' % (up, COUNTDOWN_EFFECT),
                                'what': 'the countdown\'s effect: %s: not run (OG.md 30.4)' %
                                        (why or 'no frames, or a light not signalled at each step')})
        return None
    chunk = out.scripts or {'scripts': [], 'bindings': []}
    src = 'og:%s.WFX:effect:%d' % (up, COUNTDOWN_EFFECT)

    def script(calls, event):
        for k, sc in enumerate(chunk['scripts']):
            if sc['calls'] == calls:
                return k
        chunk['scripts'].append({'calls': calls, 'source': src})
        out.provenance.setdefault('scripts', []).append({'id': src, 'src': {'event': event,
                                                                             'instance': lights[0]}})
        return len(chunk['scripts']) - 1
    if any(bd['instance'] == ir_of[n] for bd in chunk['bindings'] for n in lights):
        unsupported.append({'source': src, 'what': 'the start lights hold a script of their own: not run (OG.md '
                                                   '30.4)'})
        return None
    k = script([['MakeObject', {'InstId': 'self'}],
                ['AddTexFlip', {'InstId': 'self', 'Type': 0, 'StartId': start, 'Speed': tricky_scripts._hex(0.0)}]],
               'focus')
    for n in lights:
        chunk['bindings'].append({'instance': ir_of[n], 'focus': k})
    chunk['bindings'].sort(key=lambda bd: bd['instance'])

    def signals(f):
        return [['Signal', {'InstId': {'instance': ir_of[n]}, 'Signal': TEXFLIP_SET, 'Arg': tricky_scripts._hex(f)}]
                for n in lights]
    steps = []
    for j, (_, f, _) in enumerate(frames):
        steps.append({'left': COUNTDOWN_STEP * (len(frames) - 1 - j), 'script': script(signals(f), 'countdown')})
    after = int(round((dur - frames[-1][0]) * 60.0)) if dur and dur > 0 else 0
    if 0 < after <= COUNTDOWN_AFTER_MAX:     # the TexFlip's end: the material's own texture (frame 0), lights off
        steps.append({'left': -after, 'script': script(signals(0.0), 'countdown')})
    out.scripts = chunk
    return {'kind': 'countdown', 'steps': steps, 'source': src,
            'instance': out.provenance['instances'][ir_of[lights[0]]]['id']}


COMBO_START2 = 130              # SSX 3's kAnimComboSignal_Start2 (cAnimComboNode::signal): OG's AnimCombo signal 3


def hit_scripts(up, fx, instances, out, anims, unsupported):
    """The own-hit animations (round OM2, fork issue #69; OG.md 31.4) as collide scripts bound to their instances,
    which report hits (IR 1.30): @p anims, ogbehaviours.hit_anims'. 'combo2': Signal 130 to the instance itself (OG's
    AnimCombo signal 3, 0x19eb80: the second part from from2 unless it runs; SSX 3's cAnimComboNode::signal does the
    same), the AnimCombo its focus script made; 'anim': the AnimObject record translated as a start chain's
    (MakeAnimObject on itself). A rider's contact runs the script (SSX 3's collide event), in the simulation."""
    if not anims:
        return
    flat = {(cell, k): n for n, (cell, k, _) in enumerate(instances)}
    sid = {'og:%s.WDF:cell:%d:instance:%d' % (up, cell, k): n for n, (cell, k, _) in enumerate(instances)}
    ir_of = {}
    for i, p in enumerate(out.provenance['instances']):
        n = sid.get(p['id'])
        if n is not None and n not in ir_of:
            ir_of[n] = i
    chunk = out.scripts or {'scripts': [], 'bindings': []}
    s = adapt(fx, instances)
    left = {}
    for ck, (kind, e) in sorted(anims.items(), key=lambda kv: flat[kv[0]]):
        n = flat[ck]
        if n not in ir_of:
            continue
        if kind == 'combo2':
            calls = [['Signal', {'InstId': 'self', 'Signal': COMBO_START2, 'Arg': tricky_scripts._hex(0.0)}]]
        else:
            recs = [r for r in s['effects'][e] if struct.unpack_from('<i', r, 0)[0] == T_NODE]
            ch = tricky_scripts.translate(dict(s, effects=s['effects'] + [recs]), len(s['effects']), n)
            if ch.fail or ch.later or not ch.calls:
                left['an own-hit animation that does not translate'] = \
                    left.get('an own-hit animation that does not translate', 0) + 1
                continue
            calls = [[f, {k: ('self' if k == 'InstId' else v) for k, v in a.items()}] for f, a in ch.calls]
        src = 'og:%s.WFX:effect:%d' % (up, e)
        for k, sc in enumerate(chunk['scripts']):
            if sc['calls'] == calls:
                break
        else:
            k = len(chunk['scripts'])
            chunk['scripts'].append({'calls': calls, 'source': src})
            out.provenance.setdefault('scripts', []).append({'id': src, 'src': {'event': 'collide', 'instance': n}})
        bind = [bd for bd in chunk['bindings'] if bd['instance'] == ir_of[n]]
        if bind and 'collide' in bind[0]:
            left['an own-hit animation on an instance with a collide script'] = \
                left.get('an own-hit animation on an instance with a collide script', 0) + 1
        elif bind:
            bind[0]['collide'] = k
        else:
            chunk['bindings'].append({'instance': ir_of[n], 'collide': k})
            chunk['bindings'].sort(key=lambda bd: bd['instance'])
    for what, c in sorted(left.items()):
        unsupported.append({'source': 'og:%s.WFX:hit-effects' % up, 'what': '%d %s: not run (OG.md 31.4)' % (c, what)})
    out.scripts = chunk if chunk['scripts'] else out.scripts


def _all_records(fx, e):
    """OG effect @p e's records: [(OG type, the record, header included)]."""
    n, off = fx['effect_index'][e]
    out, p = [], off
    for _ in range(n):
        t, size = struct.unpack_from('<HH', fx['stream'], p)
        out.append((t, fx['stream'][p:p + size]))
        p += size
    return out
