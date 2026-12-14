"""SSX (2000)'s particles and snowfall -> the Track IR's particles chunk (IR 1.15, 1.38; docs/tracks/OG.md 22, IR.md
26 and 47). Standard library only.

Sources, all on the user's disc, read only: the .wfx's slot sets and effect records (wfx.py), the instances (.wdf,
ogobjects.py), DATA/TEXTURES/PARTICLE.SSH (the particle images) and SLUS_200.95 (the image table, the snowfall's
constants). What each piece does was read in SLUS_200.95 and is described here, not transcribed:

- **Record 1** (the effect reader's case 1, 0x123fb8; nothing while the owner's node is a dead State): the i32 at
  payload +0 is the kind. 0: an **Emitter** node (400 bytes, 0x12e908) whose emitter 0x1dfb38 sets up from the
  instance's matrix and the 0xCC parameter bytes at payload +4 (record +8): Tricky's record (TRICKY.md 24.1) four
  bytes earlier, the same parameters (TextureId +0xC4, BlendMode +0xC8: SSX 3's tParticleData without SizeFinal and
  the flipbook). 1: a **SplinePath** (176 bytes, 0x1e6b68: copies of an object moved along a spline, Snow Dream's
  chair lift: ogscripts.py carries it as SSX 3's AddMultiSpline, round T7Q).
  2: a **Script** that calls the owner's CrowdBox node (the crowd placers). Only kind 0 is a particle effect.
- **The draw** (0x1e0298): the image is entry TextureId of the table the loader 0x1d7ce8 fills from
  data/textures/particle.ssh by the names at 0x296648 (34 x 12 bytes, the name at +0; Tricky's first 34 names in
  Tricky's order); the blend is BlendMode clamped to 0..7 with 0 <-> 5 and 1 <-> 3 swapped (Tricky's table
  {5, 3, 2, 1, 4, 0, 6, 7}), a preset that the jump table 0x2b76e0 (0x1d44fc) writes as the GS ALPHA register, the
  same nine values as Tricky's (importers/tricky/particles.py PRESET_ALPHA).
- **When an emitter starts**: in a slot-0 chain (run when the world starts), a hit chain (slot 1: a rider's hit) or
  an effect such a chain applies to another instance (record 6, at once: 0x123304). A wait (record 3) delays what
  follows by SSX 2000's countdown (1/60 s a frame in f32, OG.md 17.1). A test (record 4, 0x12321c; OG.md 19.4) ends
  the effect when it fails: kind 0 the rider's speed (no rider: it passes), kind 1 a draw in 0..1 (the fireworks: each
  beacon fires with its own chance). The start chain of an object the IR leaves out (undrawn, no collision: Snow
  Dream's `snowspray`) fires once at the world's start from its matrix (`world` rows). A box row keeps its test
  (`tests`, one draw per hit); a second test on one path and the random tests of start and pickup chains are
  counted, not run.
- **The fireworks** (Snow Dream's `Ftrigger` boxes, Merquery's): a hit chain that applies emitters (and a sound) to
  `KickerBeacon` instances in a timed sequence. A hit-only trigger is not an IR instance, so its fires are `box`
  rows: the trigger box (the collision box grown by the rider's sphere, ogbehaviours._trigger_box), `once` when the
  chain makes its owner dead (State 2) or holds a pickup, else re-armed when its last fire ends (Tricky's hit rows).
- **The snowfall** (SnowFallMan, 1,232 bytes, made by the world's constructor 0x186ec8 at 0x187544; ctor 0x1c1be0,
  update 0x1c20d0, render 0x1c2510 -> 0x1c2188 -> 0x1c2120; VU1 program at micro 0 of the chain 0x276d60):
  - on: 0x1874cc sets the world's +112 when the race has fewer than 3 riders and a draw of generator A (seeded from
    the clock at boot, 0x18aad8) is below the course's chance: the course record (124 bytes, 0x21be10's table, index
    the course 0x27ba84) +84: 0.250012 for course 0 (Snow Dream, gp-21012 = 0x2c3ddc), 0 for every other course;
  - its density d = 0.05 + 0.15 r (gp-26180, gp-26176) per world load, which the camera rider's +24 follows
    (0x105ff0: 1/120 a frame toward it, toward 0 while the rider's flag 0x100000 is set [I: covered]);
  - a lattice of 350 cm cells (ctor: +1208) around the camera's cell, 4 cells each way (the render's octree to
    depth 4), frustum culled; cell (x, y, z) draws flake set (x & 1, y & 1, z & 1) of 8, each trunc(d x 350^3 /
    1e6) flakes (gp-23120) at VU random places in the cell;
  - a flake is a GS sprite of the whole image, half size u in [a, b) world cm through the projection (a = 5 + r,
    b = 7 - r: 0x1875cc..0x187620), colour (128, 128, 128) and alpha 0.1875 x 128 (ctor +1200), faded linearly to 0
    from 6 to 7 cells from the camera; image `str2` (the render's table entry 19), blend preset 5 (add);
  - the lattice falls 300 cm/s (ctor +1184 = (0, 0, -300); update: x 1/60 a frame), wrapped to 2 cells.
Nothing of them is in the source: the importer reads the images and checks the words below in the user's executable.
"""
import struct
from collections import Counter

import ogbehaviours as ob
import particles as tricky_particles  # importers/tricky: PRESET_ALPHA, ALPHA_BLEND (the same presets)
import ssh

SSH_PATH = 'DATA/TEXTURES/PARTICLE.SSH'
R_PARTICLE = 1
EMITTER, SPLINE_PATH, SCRIPT = 0, 1, 2
KIND_NAMES = {SPLINE_PATH: 'SplinePath (an object moved along a spline)', SCRIPT: 'Script (a CrowdBox call)'}
DATA_AT, DATA_SIZE = 4, 0xCC        # the payload's parameters after its kind word
TEX_AT, BLEND_AT = 0xC4, 0xC8
NAMES_VA, NAMES_COUNT, NAMES_STRIDE = 0x296648, 34, 12
TEST_KINDS = {0: 'speed', 1: 'random'}     # record 4's kind (0x12321c; OG.md 19.4)
TRICK_TRIGGER = 21                        # TrickTrigger (216 bytes, ctor 0x12e4d8; trick_trigger)
OUTPUT_SLOT = 4                           # the slot a TrickTrigger runs (0x222970(.., 4))
BLEND_PRESET = [5, 3, 2, 1, 4, 0, 6, 7]   # 0x1e02d4: BlendMode clamped to 0..7, 0 <-> 5 and 1 <-> 3
SNOW_COURSES = {'SNOW': 0x2c3ddc}         # the course record +84 of course 0 (gp-21012); 0 for the others
SNOW_IMAGE = 19                           # the render's table entry (+76): `str2`
SNOW_BLEND_PRESET = 5                     # 0x1c2690: 0x11ed48(.., 5)
SNOW = {'cell': 350.0, 'cells': 4, 'fade_from': 6.0, 'fade_to': 7.0, 'fall': -300.0, 'alpha': 0.1875,
        'colour': [128, 128, 128], 'per_cm3': 1e-6, 'density': [0.05, 0.15], 'size_a': [5.0, 1.0],
        'size_b': [7.0, -1.0]}
# the executable's words behind the constants above (va, word, what): checked before anything is read
SITES = ((0x2c3ddc, 0x3e80019f, 'Snow Dream\'s snow chance (0.250012, gp-21012)'),
         (0x2c29ac, 0x3d4ccccd, 'the snow density base (0.05, gp-26180)'),
         (0x2c29b0, 0x3e19999a, 'the snow density range (0.15, gp-26176)'),
         (0x2c35a0, 0x49742400, 'the flakes per cm^3 divisor (1e6, gp-23120)'),
         (0x2c35a4, 0x3c888889, 'the snow step (1/60, gp-23116)'),
         (0x1c1ca8, 0x3c0143af, 'the snow cell (lui at, 0x43af: 350.0)'),
         (0x1c1c70, 0x3c01c396, 'the snow fall (lui at, 0xc396: -300.0)'),
         (0x1c1ca0, 0x3c013e40, 'the snow alpha (lui at, 0x3e40: 0.1875)'),
         (0x1c2238, 0x3c0140e0, 'the snow reach (lui at, 0x40e0: 7.0 cells)'),
         (0x1875d8, 0x3c0140a0, 'the flake size a (lui at, 0x40a0: 5.0 + r)'),
         (0x187600, 0x3c0140e0, 'the flake size b (lui at, 0x40e0: 7.0 - r)'),
         (0x2b76e0, 0x001d4520, 'the blend presets\' jump table (0x1d44fc)'),
         (0x296648, 0x74726170, 'the particle image table (`part` first)'))
FRAME = struct.unpack('<f', struct.pack('<f', 1.0 / 60.0))[0]      # gp-29984, the effect player's step


class ParticlesError(Exception):
    pass


def _hex(x):
    return '%08x' % struct.unpack('<I', struct.pack('<f', x))[0]


def _f32(x):
    return struct.unpack('<f', struct.pack('<f', x))[0]


def wait_frames(seconds):
    """The frames a wait of @p seconds sleeps: SSX 2000's countdown (0x122f48: 1/60 off in f32 each frame, the next
    records on the frame it falls below 0; pc/tracks/race.cpp DelayTicks)."""
    w, n = _f32(seconds), 0
    while True:
        n += 1
        w = _f32(w - FRAME)
        if not (w >= 0.0) or n >= 600 * 60 + 2:
            return n


def _elf(disc):
    """(word(va), names) from the user's executable, or (None, why)."""
    try:
        e = disc.read(ob.SERIAL)
    except Exception as ex:     # noqa: BLE001 (a folder without the executable)
        return None, 'not read (%s)' % ex
    ph, n = struct.unpack_from('<I', e, 0x1c)[0], struct.unpack_from('<H', e, 0x2c)[0]
    segs = [struct.unpack_from('<8I', e, ph + 32 * i) for i in range(n)]

    def off(va):
        return next((s[1] + va - s[2] for s in segs if s[2] <= va < s[2] + s[4]), None)

    def word(va):
        o = off(va)
        return None if o is None else struct.unpack_from('<I', e, o)[0]
    bad = [(va, what) for va, w, what in SITES if word(va) != w]
    if bad:
        return None, 'an unknown executable revision (%s)' % ', '.join('0x%x %s' % b for b in bad[:3])
    names = []
    for k in range(NAMES_COUNT):
        o = off(NAMES_VA + NAMES_STRIDE * k)
        names.append(e[o:o + 8].split(b'\0')[0].decode('latin-1'))
    if not all(names):
        return None, 'the particle image table at 0x%x does not decode' % NAMES_VA
    return word, names


class Fires:
    """The emitters and fires of one course (Tricky's particles.Fires with SSX 2000's record layout)."""

    def __init__(self, up):
        self.up, self.emitters, self.ekey, self.fires, self.fkey = up, [], {}, [], {}

    def emitter(self, payload, e):
        data = bytes(payload[DATA_AT:DATA_AT + DATA_SIZE])
        if data not in self.ekey:
            self.ekey[data] = len(self.emitters)
            self.emitters.append({'data': data.hex(), 'source': 'og:%s.WFX:effect:%d' % (self.up, e)})
        return self.ekey[data]

    def fire(self, payload, e, frames, at=None, target=None):
        f = {'emitter': self.emitter(payload, e), 'delay': frames}
        if at is not None:
            f['at'] = [_hex(x) for x in at]
        if target is not None:
            f['target'] = target
        key = repr(sorted(f.items()))
        if key not in self.fkey:
            self.fkey[key] = len(self.fires)
            self.fires.append(f)
        return self.fkey[key]


def walk(fx, e, owner, frames=0, depth=0, out=None, lost=None, gate=None, tests=None, sounds=None, late=False):
    """Effect @p e run on instance @p owner ((cell, index)) -> ([(instance, effect, payload, frames, gate)], lost):
    the waits add their countdown, an apply runs its effect on its instance at once (inheriting the gate), a test
    (record 4) gates what follows: @p gate is an index into @p tests ({'kind', 'flags', 'value'}, one draw per run),
    a second test on the same path ends the walk (counted in @p lost). @p sounds, when given, gets each sound
    (record 7: the course bank's patch, 0x1233d0) as (instance, patch, frames, gate, played): played when ogsounds'
    box hits play it already (a hit chain's sound before any wait or test, in the chain or an effect it applies:
    OG.md 19.2), with @p late set past a wait or a test."""
    out = [] if out is None else out
    lost = Counter() if lost is None else lost
    tests = [] if tests is None else tests
    if not 0 <= e < len(fx['effect_index']) or depth > 8:
        return out, lost
    recs = ob.records(fx, e)
    for j, (t, b) in enumerate(recs):
        if t == ob.WAIT and len(b) >= 4:
            frames += wait_frames(struct.unpack_from('<f', b, 0)[0])
            late = True
        elif t == ob.SPEED_TEST and len(b) >= 12:
            late = True
            kind, flags, value = struct.unpack_from('<iif', b, 0)
            if gate is not None or kind not in TEST_KINDS or flags not in (0, 1):
                lost['particle records after %s' % ('a second test' if gate is not None else 'a test of kind %d'
                                                     % kind)] += sum(1 for r in recs[j:] if r[0] == R_PARTICLE)
                if sounds is not None:
                    lost['sounds after %s' % ('a second test' if gate is not None else 'a test of kind %d'
                                              % kind)] += sum(1 for r in recs[j:] if r[0] == ob.SOUND)
                break
            gate = len(tests)
            tests.append({'kind': TEST_KINDS[kind], 'flags': flags, 'value': _hex(value)})
        elif t == ob.APPLY and len(b) >= 12:
            tc, ti, te = struct.unpack_from('<H', b, 0)[0], struct.unpack_from('<H', b, 4)[0], ob._i(b, 12)
            walk(fx, te, (tc, ti), frames, depth + 1, out, lost, gate, tests, sounds, late)
        elif t == ob.SOUND and len(b) >= 4 and sounds is not None:
            sounds.append((owner, struct.unpack_from('<i', b, 0)[0], frames, gate, not late and depth <= 1))
        elif t == R_PARTICLE and len(b) >= 4:
            kind = struct.unpack_from('<i', b, 0)[0]
            if kind == EMITTER and len(b) >= DATA_AT + DATA_SIZE:
                out.append((owner, e, b, frames, gate))
            elif kind not in (SPLINE_PATH, SCRIPT):     # a SplinePath: ogscripts.py's (AddMultiSpline, round T7Q;
                # OG.md 24.2); a Script: ogcrowds.py's (the CrowdBox stands, round OM3; OG.md 32)
                lost['%s records' % KIND_NAMES.get(kind, 'particle kind %d' % kind)] += 1
    return out, lost


def trick_trigger(fx, ins):
    """(points, hold frames) when instance @p ins's hit chain is one TrickTrigger node (21) alone, else None (round
    T7T). Its constructor 0x12e4d8 keeps the hitting rider (+76), its points then (+60: rider +0x83d0 +112, the
    score 0x159328 medals), the record's +12 (+56: the points to gain) and +16 x 60 (+72: frames). Its update
    0x12e6c0, while it has the rider: the rider in the owner's box (the node's volume, 0x132f40 with the owner's
    world box) and not in the air (+844 != 1) has gained the points -> slot 4 runs (0x12e7ac) and the node lets the
    rider go, then lives +72 frames (the hit dispatch 0x122e10 refuses a hit while the owner holds a node); short of
    them, or out of the box, the node ends (0x1221d8), so the next hit arms it again."""
    if not 0 <= ins['slots'] < len(fx['slots']):
        return None
    e = fx['slots'][ins['slots']][ob.HIT_SLOT]
    recs = ob.records(fx, e) if e >= 0 else []
    if len(recs) != 1 or recs[0][0] != ob.NODE or len(recs[0][1]) < 16 or ob._i(recs[0][1], 4) != TRICK_TRIGGER:
        return None
    b = recs[0][1]
    return ob._i(b, 12), int(round(ob._f(b, 16) * 60.0))


def keep_sounds(up, p, patches, unsupported):
    """Drops from particles chunk @p p the box sounds whose patch the course bank does not hold (@p patches: the
    sounds chunk's; ogsounds lists why), renumbering the rows' `sound`."""
    if not p or not p.get('sounds'):
        return
    have, new, rows, gone = set(patches), {}, [], 0
    for i, sd in enumerate(p['sounds']):
        if sd['patch'] in have:
            new[i] = len(new)
    for r in p['instances']:
        if 'sound' in r:
            if r['sound'] not in new:
                gone += 1
                continue
            r = dict(r, sound=new[r['sound']])
        rows.append(r)
    p['instances'] = rows
    p['sounds'] = [sd for i, sd in enumerate(p['sounds']) if i in new]
    if not p['sounds']:
        del p['sounds']
    if gone:
        unsupported.append({'source': 'og:%s.WFX:effects' % up, 'what': 'particles: %d box sounds of patches not in '
                            'the course bank: not played (OG.md 26)' % gone})


def _holds_pickup(fx, e):
    for t, _ in ob.records(fx, e):
        if t in (ob.WAIT, ob.SPEED_TEST):
            return False
        if t in ob.PICKUPS:
            return True
    return False


def _once(fx, e):
    """A hit chain that makes its owner dead (State 2) or holds a pickup runs once (OG.md 19.2's rule)."""
    recs = []
    for t, b in ob.records(fx, e):
        if t in (ob.WAIT, ob.SPEED_TEST):
            break
        recs.append((t, b))
    return any(k == ob.STATE and len(b) >= 8 and ob._i(b, 8) == ob.STATE_DEAD for k, b in ob.nodes(recs)) or \
        any(t in ob.PICKUPS for t, _ in recs)


def build(up, disc, fx, models, instances, names, ir_ids, unsupported, prov, handled=None):
    """The particles chunk of course @p up: (particles.json's object, particles.bin's bytes) or (None, None).
    @p fx: wfx.read; @p models: wdr.read; @p instances: [(cell, index, decoded)]; @p names: {(cell, index): name};
    @p ir_ids: the IR's instance ids; @p handled, when given, gets the (owner, slot) chains whose box rows play their
    sounds here (IR 1.43 `sounds`: those ogsounds' box hits do not play; round T7T)."""
    sid = lambda ck: 'og:%s.WDF:cell:%d:instance:%d' % (up, ck[0], ck[1])
    by_ck = {(cell, k): ins for cell, k, ins in instances}
    fires, rows, boxes, tests, lost = Fires(up), [], [], [], Counter()
    sounds, skey, tricks = [], {}, 0
    for cell, k, ins in instances:
        if not 0 <= ins['slots'] < len(fx['slots']):
            continue
        owner = (cell, k)
        trick = trick_trigger(fx, ins)
        for slot, e in enumerate(fx['slots'][ins['slots']]):
            if e < 0:
                continue
            run, snd = [], []
            output = slot == OUTPUT_SLOT and trick is not None     # a TrickTrigger's slot 4: a box row (round T7T)
            found, why = walk(fx, e, owner, tests=run, sounds=snd if slot == ob.HIT_SLOT or output else None)
            lost.update(why)
            used = {}
            if not found:
                continue
            hits = slot in (ob.HIT_SLOT, OUTPUT_SLOT) and ins['flags'] & ob.F_HITS and ins['method'] != ob.M_NONE
            if slot not in (0, ob.HIT_SLOT) and not output or (slot != 0 and not hits):
                lost['emitter records in slot-%d chains%s' % (slot, ' of objects that report no hit'
                                                               if slot == ob.HIT_SLOT or output else ' (signals)')] \
                    += len(found)
                continue
            pickup = slot == ob.HIT_SLOT and _holds_pickup(fx, e) and sid(owner) in ir_ids
            world = slot == 0 and sid(owner) not in ir_ids     # an undrawn object's start chain: `world` rows
            if slot != 0 and not pickup:
                centre, axes = ob._trigger_box(ins, fx, models)
                box = {'owner': sid(owner), 'centre': centre, 'axes': axes, 'once': not output and _once(fx, e),
                       'name': names.get(owner) or ''}
                if output:
                    box['trick'] = {'points': trick[0], 'hold': trick[1]}
                    tricks += 1
                boxes.append(box)
            for obj, eff, payload, frames, gate in found:
                tgt = sid(obj) if sid(obj) in ir_ids else None
                if tgt is None and obj not in by_ck:
                    lost['emitter records applied to a missing instance'] += 1
                    continue
                if gate is not None and (slot == 0 or pickup):
                    if slot == 0 and run[gate]['kind'] == 'speed':
                        gate = None     # 0x123238: a speed test with no rider passes
                    else:
                        lost['emitter records behind a test in %s chains' % ('pickup' if pickup else 'start')] += 1
                        continue
                if world:
                    f = fires.fire(payload, eff, frames, at=by_ck[obj]['matrix'])
                    rows.append({'event': 'world', 'fire': f})
                elif slot == 0 or pickup:
                    f = fires.fire(payload, eff, frames, at=None if obj == owner or tgt else by_ck[obj]['matrix'],
                                   target=tgt if obj != owner and tgt else None)
                    rows.append({'instance': sid(owner), 'event': 'pickup' if pickup else 'start', 'fire': f})
                else:       # a box row: never the owner's handle (a trigger has none): a target or a matrix
                    f = fires.fire(payload, eff, frames, at=None if tgt else by_ck[obj]['matrix'], target=tgt)
                    row = {'box': len(boxes) - 1, 'event': 'box', 'fire': f}
                    if gate is not None:
                        if gate not in used:
                            used[gate] = len(tests)
                            tests.append(run[gate])
                        row['test'] = used[gate]
                    rows.append(row)
            if slot == 0 or pickup:
                continue
            # the box's sounds ogsounds does not play (after a wait or a test, deeper applies, a slot-4 chain): at
            # the instance that runs them (0x1fe810: the owner's matrix row 3), after their waits, behind their test
            if handled is not None and any(output or not played for _, _, _, _, played in snd):
                handled.add((owner, slot))
            for obj, patch, frames, gate, played in snd:
                if played and not output:
                    continue
                if obj not in by_ck:
                    lost['sounds applied to a missing instance'] += 1
                    continue
                m = by_ck[obj]['matrix']
                sd = {'patch': patch, 'delay': frames, 'at': [_hex(m[12]), _hex(m[13]), _hex(m[14])]}
                key = repr(sorted(sd.items()))
                if key not in skey:
                    skey[key] = len(sounds)
                    sounds.append(sd)
                row = {'box': len(boxes) - 1, 'event': 'box', 'sound': skey[key]}
                if gate is not None:
                    if gate not in used:
                        used[gate] = len(tests)
                        tests.append(run[gate])
                    row['test'] = used[gate]
                rows.append(row)
    snow = up in SNOW_COURSES
    for why, c in sorted(lost.items()):
        unsupported.append({'source': 'og:%s.WFX:effects' % up, 'what': 'particles: %d %s: not run (OG.md 22)'
                            % (c, why)})
    if not fires.emitters and not snow:
        return None, None
    word, names_tab = _elf(disc)
    if word is None:
        unsupported.append({'source': 'og:%s' % ob.SERIAL, 'what': 'particles: the executable: %s' % names_tab})
        return None, None
    shapes = {sh['name']: sh for sh in ssh.read(disc.read(SSH_PATH))['shapes']}
    images, image_of, blob = [], {}, bytearray()

    def image(tex, what):
        name = names_tab[tex] if 0 <= tex < NAMES_COUNT else None
        if name not in shapes:
            raise ParticlesError('%s: %s\'s texture %d (%r) is not in %s' % (up, what, tex, name, SSH_PATH))
        if name not in image_of:
            w, h, px = ssh.rgba(shapes[name], ps2_alpha=False)
            image_of[name] = len(images)
            images.append({'name': name, 'width': w, 'height': h, 'offset': len(blob), 'size': len(px)})
            blob.extend(px)
        return image_of[name]
    for em in fires.emitters:
        data = bytes.fromhex(em['data'])
        tex, mode = struct.unpack_from('<2i', data, TEX_AT)
        em['image'] = image(tex, 'emitter %s' % em['source'])
        preset = BLEND_PRESET[min(max(mode, 0), len(BLEND_PRESET) - 1)]
        em['blend'] = tricky_particles.ALPHA_BLEND[tricky_particles.PRESET_ALPHA[preset]]
    out = {'images': images, 'emitters': fires.emitters, 'fires': fires.fires,
           'instances': sorted(rows, key=lambda r: (r.get('instance', ''), r.get('box', -1), r['event'],
                                                    r.get('fire', -1), r.get('sound', -1), r.get('test', -1)))}
    if boxes:
        out['boxes'] = boxes
    if tests:
        out['tests'] = tests
    if sounds:
        out['sounds'] = sounds
    if snow:
        chance = struct.unpack('<f', struct.pack('<I', word(SNOW_COURSES[up])))[0]
        out['snowfall'] = {
            'image': image(SNOW_IMAGE, 'the snowfall'),
            'blend': tricky_particles.ALPHA_BLEND[tricky_particles.PRESET_ALPHA[SNOW_BLEND_PRESET]],
            'chance': _hex(chance), 'density': [_hex(x) for x in SNOW['density']],
            'per_cm3': _hex(SNOW['per_cm3']), 'cell': _hex(SNOW['cell']), 'cells': SNOW['cells'],
            'fade': [_hex(SNOW['fade_from']), _hex(SNOW['fade_to'])], 'fall': _hex(SNOW['fall']),
            'size_a': [_hex(x) for x in SNOW['size_a']], 'size_b': [_hex(x) for x in SNOW['size_b']],
            'alpha': _hex(SNOW['alpha']), 'colour': list(SNOW['colour']), 'min_riders_off': 3,
            'source': 'og:%s:elf:0x187544 SnowFallMan' % ob.SERIAL}
    prov.setdefault('particles', []).append({'id': 'og:%s' % SSH_PATH, 'src': {
        'emitters': len(fires.emitters), 'boxes': len(boxes), 'tests': len(tests), 'snowfall': snow,
        'sounds': len(sounds), 'trick_triggers': tricks,
        'sites': {'record': 'elf:0x123fb8', 'emitter': 'elf:0x12e908', 'setup': 'elf:0x1dfb38', 'draw': 'elf:0x1e0298',
                  'images': 'elf:0x1d7ce8', 'blend': 'elf:0x2b76e0', 'snowfall': 'elf:0x1c1be0'}}})
    return out, bytes(blob)
