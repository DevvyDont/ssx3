"""SSX (2000)'s conveyors and fan switch -> the Track IR's `nodes` behaviour (IR 1.54; round OM5, fork issue #69;
docs/tracks/OG.md 34). Standard library only.

Megaplex's conveyors are chains of OG's effect nodes that a rider sets going through its buttons: a trigger's hit
counts on a Counter, whose full count starts a Boost, a ramp and a belt; the buttons go down and come back up, and
their end arms the trigger again. Every step was read in SLUS_200.95 (OG.md 33.4 and 34.1), not transcribed:

- **One node per instance** (0x1234c8): a node record on an instance that holds a node of the same kind keeps it
  (the base answer 0x122ca0 is 0: no retrigger), of another kind replaces it; an instance holding a node takes no hit
  (0x122e10: the node eats it, the hit chain does not run).
- **Counter** (node 6, 0x122790): u16 the count (+8), f32 the life (+12, s; x 60 truncated, <= 0 none). Its signal
  (0x1229d8): the argument 1 / 2 / 3 / 4 is a bit 1 / 2 / 4 / 8 (else 0); signal 1 counts once per bit, 2 only in
  order (argument 1, or the bit below already counted), 3 always; a count takes 1 off while above 0. Its update
  (0x122860): at 0 the owner's slot 4 runs and the node dies with no slot 3 (die(0)); else the life counts down and at 0
  the node dies with its slot 3 (die(1): 0x122960 runs slot 3 when the owner has one, else the node is deleted).
- **Boost** (node 7, 0x127240): i16 the mode (+8), f32 the life (+12, s x 60), the push (rate +16, m/s +20, direction
  +24; ogbehaviours' force). Mode 1 starts its timer at the life, mode 0 at 0. Its update (0x127440): a timer above 0
  counts down; mode 1 lives while the timer is 1 or more or a rider touched it this frame, mode 0 for ever; mode 0
  pushes no one while its timer is above 0 (paused). Its signal 1 (0x127680) sets the timer to the life (the argument
  is not read): mode 0 pauses for the life.
- **AnimDelta** (257, 0x19e5e0) and **AnimObject** (256): the animation's time starts at the from frame (+12; below 0
  frame 1) and steps rate x 1/60 x 30 frames a tick (0x19cd54) to the to frame (+16; below 0 the model's length); a
  play-once animation (+8 type 0) that reaches it dies with its slot 3 (0x19d348). AnimDelta steps only while its
  budget (+104, frames) is above 0, taking |step| off it a tick; signal 2 adds the argument to it (0x19e770); its step
  runs on the active flag of the tick before (+12, set from the budget after the step: 0x19e688).
- **UVScroll** (10, 0x128748) with a duration (+28, s x 60): it dies with its slot 3 at the end (0x1288c0).
- **Records**: signal (2 / 8) to the owner's node, startstop (9, 0x123168: die(argument)), State 0 (0x122488: the
  node deleted, a trigger's Debounce with it: armed again), apply (6: the effect on another instance, at once), wait
  (3: the player sleeps, 0x12320c; the port's DelayTicks), sound (7: the course bank's patch).

The port (pc/tracks/machines.cpp) keeps each node's state in the track's simulation page; a node's look is SSX 3's
own node made by an unbound world script when the port makes the node (MakeAnimObject / MakeAnimDelta, MakeDebounce
+ AddUVScroll for a timed scroll, Signal 140 / 202 / 203), a Boost is a pc/tracks force the node switches on. A
button's toggle (ogbehaviours, round OM) runs ops when its group starts; the nodes run their slot 3 / slot 4 ops.
"""
import struct
from collections import Counter

import ogbehaviours as ob

NODE, SIGNAL, WAIT, SPEED_TEST, APPLY, SOUND, SIGNAL8, STARTSTOP = 0, 2, 3, 4, 6, 7, 8, 9
DEBOUNCE, STATE, COUNTER, BOOST, UVSCROLL, PARTICLE = 2, 5, 6, 7, 10, 22
ANIM, DELTA = 256, 257
SLOT0, HIT, SLOT3, SLOT4 = 0, 1, 3, 4
STATE_ARM = 0                   # State 0 (0x122488): deletes the instance's node (a trigger's Debounce: armed again)
BACKWARDS = 4                   # AnimObject +10 = 4: plays backwards (0x19cd6c)
ONCE = 0                        # AnimObject +8 type 0: plays once and dies at the end (0x19d348)
FROM_DEFAULT = 1.0              # 0x19cc94: a from frame below 0 is frame 1
TICK_S = struct.unpack('<f', struct.pack('<I', 0x3C888889))[0]   # gp-25868: f32 1/60 (the anim step's)
SERIAL = 'SLUS_200.95'
# OG UVScroll signal -> SSX 3's cUVScrollModifier::signal (u / v speed, TimeOn / TimeOff, u / v offset)
UV_SIGNALS = {1: 201, 2: 200, 3: 202, 4: 203, 5: 204, 6: 205}


def _chop(x):
    """@p x as float32 rounded toward zero (the PS2's FPU)."""
    r = struct.unpack('<f', struct.pack('<f', x))[0]
    if abs(r) > abs(x):
        r = struct.unpack('<f', struct.pack('<I', struct.unpack('<I', struct.pack('<f', r))[0] - 1))[0]
    return r


def _ticks(s):
    """OG's frames of a time in s (mul.s by 60.0, trunc.w.s: 0x122790, 0x127240, 0x128748)."""
    return int(_chop(_chop(s) * 60.0))


def _h(x):
    return '%08x' % struct.unpack('<I', struct.pack('<f', x))[0]


class Machines:
    """The nodes and ops of one track. Instances are (cell, index); ops are lists:
    ['make', node, look], ['signal', node, signal, arg hex, look], ['stop', node, 0 | 1], ['arm', trigger id],
    ['script', look, instance id], ['wait', seconds hex, ops]: the ops after an effect's wait (that effect's player
    sleeps; its caller goes on). A look is a request dict (`requests`) that ogscripts.build turns into an unbound
    script index (finalize), or None. Built in two passes, so that every op sees the node its target will hold
    (OG's chains signal nodes another branch of the chain makes)."""

    def __init__(self, up, fx, models, instances, names, ir_ids, triggers, forced):
        self.up, self.fx, self.models, self.names, self.ir_ids = up, fx, models, names, ir_ids
        self.forced = forced            # the instances whose own hit is a Boost (ogbehaviours' forces)
        self.by_ck = {(c, k): i for c, k, i in instances}
        self.triggers = triggers        # trigger (cell, index) -> its toggle
        self.nodes, self.node_of = [], {}
        self.new_pass()

    def new_pass(self):
        self.requests = []              # (holder, items): ogscripts.build's toggle-start form ('machine' items)
        self.left = Counter()           # what is not run
        self.bad = []                   # reasons a chain cannot run (the toggle is left as it was)
        self.slots_done = set()
        self.sounds = set()             # the course bank's patches the looks play (ogsounds' extra)
        self.handled = set()            # ((cell, index), slot): the slot chains run here (ogsounds' handled)
        for nd in self.nodes:
            nd.pop('slot3', None), nd.pop('slot4', None)

    def mark(self):
        return (len(self.nodes), len(self.requests), len(self.bad), Counter(self.left), set(self.slots_done),
                set(self.sounds), set(self.handled))

    def undo(self, m):
        """Back to mark @p m (a chain that cannot run leaves no node, look or listing behind)."""
        del self.nodes[m[0]:]
        self.node_of = {ck: n for ck, n in self.node_of.items() if n < m[0]}
        del self.requests[m[1]:]
        del self.bad[m[2]:]
        self.left, self.slots_done, self.sounds, self.handled = m[3], m[4], m[5], m[6]

    def sid(self, ck):
        return 'og:%s.WDF:cell:%d:instance:%d' % (self.up, ck[0], ck[1])

    def slots(self, ck):
        ins = self.by_ck.get(ck)
        if ins is None or not 0 <= ins['slots'] < len(self.fx['slots']):
            return [-1] * 7
        return self.fx['slots'][ins['slots']]

    def start_kind(self, ck):
        """The node kind the instance's start chain (slot 0) makes, or None."""
        e = self.slots(ck)[SLOT0]
        kinds = [k for k, _ in ob.nodes(ob.records(self.fx, e))] if e >= 0 else []
        return kinds[-1] if kinds else None

    def now(self, e):
        """The count of effect @p e's records before its first wait."""
        recs = ob.records(self.fx, e)
        return next((j for j, (t, _) in enumerate(recs) if t in (WAIT, SPEED_TEST)), len(recs))

    def script(self, ck, e, kind, sounds, late):
        """A request for the look of effect @p e on @p ck (its animation, timed scroll, signals and, with
        @p sounds, its sounds; ogscripts.build), the node there being of @p kind ('anim', 'delta', 'timer', 'uv': a
        start chain's UVScroll, 'start': its AnimObject, None)."""
        if late:
            self.bad.append('a look after a wait on %s' % self.names.get(ck))
        if self.sid(ck) not in self.ir_ids:
            self.bad.append('a look on %s, which is not in the IR' % self.names.get(ck))
        holder = {}
        self.requests.append((holder, [(ck, e, 'machine', sounds, kind)]))
        if sounds:
            self.sounds |= {struct.unpack_from('<i', b, 0)[0] for t, b in ob.records(self.fx, e)[:self.now(e)]
                            if t == SOUND and len(b) >= 4}
        return holder

    def node(self, ck, kind, **kw):
        """The node of @p ck (made once; one per instance, as OG's)."""
        n = self.node_of.get(ck)
        if n is not None:
            if self.nodes[n]['node'] != kind:
                self.bad.append('instance %s holds a %s and a %s' % (self.names.get(ck), self.nodes[n]['node'],
                                                                    kind))
            return n
        if self.slots(ck)[HIT] >= 0 and not (kind == 'boost' and self.sid(ck) in self.forced):
            self.bad.append('a %s on %s, whose own hit chain it would hold back (0x122e10)' % (kind,
                                                                                            self.names.get(ck)))
        n = len(self.nodes)
        self.node_of[ck] = n
        d = {'node': kind, 'instance': self.sid(ck), 'name': self.names.get(ck) or ''}
        d.update(kw)
        self.nodes.append(d)
        return n

    def anim(self, ck, kind, b):
        """An AnimObject / AnimDelta node of @p ck from its record @p b (header included)."""
        typ, back = struct.unpack_from('<Hh', b, 8)
        frm, to, rate, rng = struct.unpack_from('<4f', b, 12)
        if typ != ONCE or back == BACKWARDS or struct.unpack_from('<i', b, 32)[0]:
            self.bad.append('an animation of type %d (%d), random start %d on %s (play-once, forwards only)' % (
                typ, back, struct.unpack_from('<i', b, 32)[0], self.names.get(ck)))
        mi = self.by_ck[ck]['model']
        if to < 0.0:
            to = self.models[mi]['anim_time'] if 0 <= mi < len(self.models) else 0.0
        if frm < 0.0:
            frm = FROM_DEFAULT
        if rng != 0.0 or not to > 0.0:
            self.bad.append('an animation of rate range %g, length %g on %s' % (rng, to, self.names.get(ck)))
        step = _chop(_chop(rate * TICK_S) * 30.0)
        if back == BACKWARDS:
            step = -step
        return self.node(ck, 'delta' if kind == DELTA else 'anim', once=typ == ONCE, **{
            'from': _h(frm), 'to': _h(to), 'step': _h(step)})

    def ops(self, e, ck, depth=0, sounds=False):
        """The ops of effect @p e run on instance @p ck. @p sounds: the looks play the effect's sounds (a slot 3 / 4
        chain's and what it applies; a hit chain's and its applied effects' play as its box hits: ogsounds.py)."""
        if not 0 <= e < len(self.fx['effect_index']) or depth > 8:
            self.bad.append('effect %d out of range or too deep' % e)
            return []
        return self.run(ob.records(self.fx, e), e, ck, depth, sounds, False)

    def run(self, recs, e, ck, depth, sounds, late):
        """The ops of records @p recs of effect @p e on @p ck, in order: an apply's effect runs at once, in place
        (0x122f48); a wait puts the rest in a 'wait' op (@p late: after one)."""
        out = []
        made = None                     # the node kind this effect made on ck
        look = False                    # a look request is made for this effect (once)
        for j, (t, b) in enumerate(recs):
            rb = struct.pack('<HH', t, len(b) + 4) + b          # header included (OG offsets)
            n = self.node_of.get(ck)
            nd = self.nodes[n]['node'] if n is not None else None
            if t == WAIT:
                rest = self.run(recs[j + 1:], e, ck, depth, sounds, True)
                if rest:                # what the effect does after its wait (none: the wait ends it)
                    out.append(['wait', _h(struct.unpack_from('<f', rb, 4)[0]), rest])
                break
            elif t == SPEED_TEST:
                self.bad.append('a speed test in a machine chain')
            elif t == NODE:
                kind = struct.unpack_from('<i', rb, 4)[0]
                if kind == COUNTER:
                    count, life = struct.unpack_from('<Hxxf', rb, 8)
                    n = self.node(ck, 'counter', count=count, life=_ticks(life))
                    out.append(['make', n, None])
                    self.outcomes(ck, n, (SLOT3, SLOT4), depth)
                elif kind == BOOST:
                    mode, life = struct.unpack_from('<hxxf', rb, 8)
                    n = self.node(ck, 'boost', mode=mode, life=_ticks(life), effect=e, record=rb)
                    out.append(['make', n, None])
                    if self.sid(ck) not in self.forced and (
                            ob._unit([struct.unpack_from('<f', rb, o)[0] for o in (24, 28, 32)]) is None or
                            (ob._test(self.by_ck[ck], self.fx, self.models) or ('',))[0] not in ('sphere_mesh',
                                                                                                 'sphere_box')):
                        self.bad.append('a Boost on %s with no direction or collision test' % self.names.get(ck))
                    if self.slots(ck)[SLOT3] >= 0:
                        self.bad.append('a Boost with a slot 3 chain on %s' % self.names.get(ck))
                elif kind in (ANIM, DELTA):
                    n = self.anim(ck, kind, rb)
                    out.append(['make', n, None if look else self.script(ck, e, self.nodes[n]['node'], sounds,
                                                                         late)])
                    look = True
                    self.outcomes(ck, n, (SLOT3,), depth)
                elif kind == UVSCROLL and struct.unpack_from('<f', rb, 28)[0] > 0.0:
                    n = self.node(ck, 'timer', life=_ticks(struct.unpack_from('<f', rb, 28)[0]))
                    out.append(['make', n, None if look else self.script(ck, e, 'timer', sounds, late)])
                    look = True
                    self.outcomes(ck, n, (SLOT3,), depth)
                elif kind == STATE and struct.unpack_from('<i', rb, 8)[0] == STATE_ARM and ck in self.triggers:
                    out.append(['arm', self.sid(ck)])
                elif kind == DEBOUNCE and ck in self.triggers and depth == 0:
                    pass                # the trigger's own lockout: its toggle's rearm
                elif kind == PARTICLE and not sounds:
                    pass                # a hit chain's emitter, or one it applies: ogparticles' box rows
                elif kind == PARTICLE:
                    self.left['an emitter a machine node\'s end starts (%s)' % (self.names.get(ck) or '?')] += 1
                else:
                    self.bad.append('node %d (%s) on %s' % (kind, ob.NODE_NAMES.get(kind, '?'), self.names.get(ck)))
                made = kind
            elif t in (SIGNAL, SIGNAL8):
                sig, arg = struct.unpack_from('<if', rb, 4)
                sk = self.start_kind(ck)
                if nd in ('counter', 'boost', 'delta') and sig not in {'counter': (1, 2, 3), 'boost': (1,),
                                                                        'delta': (2,)}[nd]:
                    self.bad.append('signal %d to a %s on %s' % (sig, nd, self.names.get(ck)))
                elif nd in ('counter', 'boost', 'delta'):
                    out.append(['signal', n, sig, _h(arg), None if look or nd != 'delta' else
                                self.script(ck, e, 'delta', sounds, late)])
                    look = look or nd == 'delta'
                elif nd is None and sk in (ANIM, UVSCROLL):
                    if not look:        # a start chain's node (focus scripts): SSX 3's own node takes it
                        out.append(['script', self.script(ck, e, 'uv' if sk == UVSCROLL else 'start', sounds, late),
                                    self.sid(ck)])
                        look = True
                elif nd is None and sk == PARTICLE:
                    self.left['a signal to a particle emitter (%s)' % (self.names.get(ck) or '?')] += 1
                elif nd is None and sk is None:
                    pass                # a signal to an instance holding no node: OG drops it (0x123130)
                elif nd not in ('anim', 'timer'):
                    self.bad.append('a signal %d to a %s on %s' % (sig, nd or sk, self.names.get(ck)))
            elif t == STARTSTOP:
                if n is not None:
                    out.append(['stop', n, struct.unpack_from('<i', rb, 4)[0]])
            elif t == APPLY:
                tc, ti, te = struct.unpack_from('<HxxHxxi', rb, 4)
                if (tc, ti) not in self.by_ck:
                    self.bad.append('an apply to a missing instance')
                else:
                    out += self.ops(te, (tc, ti), depth + 1, sounds or depth >= 1)
            elif t == SOUND:
                if sounds and not look and made is None:
                    out.append(['script', self.script(ck, e, None, sounds, late), self.sid(ck)])
                    look = True
            elif t == 1:
                self.left['particles (record 1)'] += 1
            else:
                self.bad.append('record %d' % t)
        return out

    def outcomes(self, ck, n, which, depth):
        """The slot 3 / slot 4 ops of node @p n on @p ck (once a pass)."""
        for sl in which:
            if (ck, sl) in self.slots_done:
                continue
            self.slots_done.add((ck, sl))
            e = self.slots(ck)[sl]
            if e >= 0:
                self.handled.add((ck, sl))
                self.nodes[n]['slot%d' % sl] = self.ops(e, ck, depth + 1, True)


def _is_machine(fx, e):
    """Whether hit effect @p e (a button's) applies a Counter, a Boost or a timed UVScroll (a machine chain)."""
    for t, b in ob.records(fx, e):
        if t == APPLY and len(b) >= 12:
            te = ob._i(b, 12)
            if 0 <= te < len(fx['effect_index']) and any(
                    k in (COUNTER, BOOST) or (k == UVSCROLL and len(bb) >= 28 and ob._f(bb, 28) > 0.0)
                    for k, bb in ob.nodes(ob.records(fx, te))):
                return True
    return False


def build(up, fx, models, instances, names, ir_ids, beh, starts, unsupported, prov, mapped):
    """The machines of track @p up: the button toggles of @p beh (ogbehaviours.build's) whose hit chains run a
    machine get `ops` (and `rearm` -1: armed again only by an apply's State 0) and lose their start script items
    (@p starts: the ops make the looks); Boosts become forces switched by their nodes (`node`). @return the Machines
    (its `out`: the `nodes` behaviour, appended to @p beh; `sounds`, `handled`: ogsounds') or None; the look requests
    are appended to @p starts (finalize after ogscripts.build)."""
    sid_ck = {'og:%s.WDF:cell:%d:instance:%d' % (up, c, k): (c, k) for c, k, _ in instances}
    toggles = []
    for t in beh:
        if t['kind'] != 'toggle' or t['actions'] or len(t['triggers']) != 1:
            continue
        e = int(t['source'].rsplit(':', 1)[1])
        if _is_machine(fx, e):
            toggles.append((t, e, sid_ck[t['triggers'][0]['instance']]))
    if not toggles:
        return None
    m = Machines(up, fx, models, instances, names, ir_ids, {ck: t for t, _, ck in toggles},
                 {f['instance'] for f in beh if f['kind'] == 'force'})
    for _ in range(2):          # pass 1 finds the nodes, pass 2 writes the ops with them all known
        m.new_pass()
        kept, failed = [], []
        for t, e, ck in toggles:
            mk = m.mark()
            ops = m.ops(e, ck)
            if len(m.bad) > mk[2]:
                failed.append((e, ck, m.bad[mk[2]:]))
                m.undo(mk)
            else:
                kept.append((t, e, ck, ops))
    for e, ck, why in failed:
        unsupported.append({'source': 'og:%s.WFX:effect:%d' % (up, e), 'what': 'a machine chain (%s): %s: not run '
                            '(OG.md 34)' % (names.get(ck) or '?', '; '.join(why))})
    if not kept:
        return None
    for t, e, ck, ops in kept:
        db = [ob._f(b, 8) for k, b in ob.nodes(ob.records(fx, e)) if k == DEBOUNCE]
        t['ops'] = ops
        mapped['button running effect nodes (OG.md 34)'] += 1
        if db and db[0] <= 0.0:
            t['rearm'] = _h(-1.0)       # IR 1.54: armed again only by an apply's State 0 (its button's end)
            mapped['button (once)'] -= 1
        else:
            mapped['button (a toggle started again after its Debounce)'] -= 1
        for k, (tg, items) in enumerate(starts):
            if tg is t:
                del starts[k]           # the ops make the looks
                t.pop('script', None)
                break
    # the forces: an own-hit Boost (ogbehaviours' force on the same instance) is switched by its node; a Boost made on
    # another instance only becomes a force here
    forces = {f['instance']: f for f in beh if f['kind'] == 'force'}
    for n, nd in enumerate(m.nodes):
        if nd['node'] != 'boost':
            continue
        rb = nd.pop('record')
        e = nd.pop('effect')
        ck = sid_ck[nd['instance']]
        f = forces.get(nd['instance'])
        if f is not None:
            nd['alive'] = True          # its own hit makes it at the first contact (OG.md 34.1): there from the start
        else:
            ins = m.by_ck[ck]
            d = ob._unit([ob._f(rb[4:], o) for o in (24, 28, 32)])     # Boost +20 (record +24): the direction
            target, rate = ob._f(rb[4:], 20), ob._f(rb[4:], 16)          # +16 m/s, +12 the rate (0x127240)
            test = ob._test(ins, fx, models)    # checked in the pass (Machines.run)
            if test[0] == 'sphere_box':
                centre, axes = test[1]
            else:
                ident = (1.0, 0, 0, 0, 0, 1.0, 0, 0, 0, 0, 1.0, 0, 0.0, 0.0, 0.0, 1.0)
                centre, axes = ob._obox(ident, [(1.0, 0.0, 0.0), (0.0, 1.0, 0.0), (0.0, 0.0, 1.0)], ins['min'],
                                        ins['max'], 0.0)
            f = {'kind': 'force', 'centre': centre, 'axes': axes, 'dir': [_h(x) for x in d],
                 'target': _h(target * 100.0), 'rate': _h(rate), 'flat': False, 'lap': None, 'exits': None,
                 'z_target': None, 'snap': _h(0.0), 'test': test[0], 'world_box': ob._world_box(ins),
                 'source': 'og:%s.WFX:effect:%d' % (up, e), 'instance': nd['instance']}
            if test[0] == 'sphere_mesh':
                f['tris'] = test[1]
            beh.append(f)
            forces[nd['instance']] = f
            nd['alive'] = False
        f['node'] = n
    boosts = sum(1 for _, e, _, _ in kept for t, b in ob.records(fx, e) if t == APPLY and len(b) >= 12
                 and 0 <= ob._i(b, 12) < len(fx['effect_index'])
                 for k, _ in ob.nodes(ob.records(fx, ob._i(b, 12))) if k in ob.FORCE_NODES)
    for u in list(unsupported):
        w = u['what']
        if boosts and w.endswith(' hit effect item(s): Boost started on another object by a hit: not run (OG.md 15)'):
            c = int(w.split(' ', 1)[0]) - boosts
            unsupported.remove(u)
            if c > 0:
                unsupported.append(dict(u, what='%d%s' % (c, w[w.index(' '):])))
    for k in [k for k, c in mapped.items() if c <= 0]:
        del mapped[k]
    for holder, items in m.requests:
        starts.append((holder, items))
    for what, c in sorted(m.left.items()):
        unsupported.append({'source': 'og:%s.WFX:machines' % up, 'what': '%d %s: not run (OG.md 34)' % (c, what)})
    prov.setdefault('behaviours', []).append({'id': 'og:%s.WFX:nodes' % up, 'src': {
        'toggles': len(kept), 'nodes': len(m.nodes), 'rules': 'og:%s:elf:0x1234c8, 0x122790 / 0x122860 / 0x1229d8, '
        '0x127240 / 0x127440 / 0x127680, 0x19cc48 / 0x19d348 / 0x19e688 / 0x19e770, 0x128748 / 0x1288c0, 0x122488, '
        '0x123168, 0x12320c' % SERIAL}})
    out = {'kind': 'nodes', 'nodes': m.nodes, 'source': 'og:%s.WFX:nodes' % up}
    beh.append(out)
    m.out = out
    return m


def finalize(beh):
    """After ogscripts.build: each op's look request becomes its script index (None: no look runs), the names and
    an op left with nothing to do dropped."""
    def fix(ops):
        out = []
        for op in ops:
            op = list(op)
            if op[0] == 'wait':
                op[2] = fix(op[2])
            if op[0] in ('make', 'signal', 'script'):
                k = 2 if op[0] == 'make' else 4 if op[0] == 'signal' else 1
                op[k] = op[k].get('script') if isinstance(op[k], dict) else op[k]
                if op[0] == 'script' and op[1] is None:
                    continue
            out.append(op)
        return out
    for b in beh:
        if b['kind'] == 'toggle' and 'ops' in b:
            b['ops'] = fix(b['ops'])
        elif b['kind'] == 'nodes':
            for nd in b['nodes']:
                nd.pop('name', None)
                for sl in ('slot3', 'slot4'):
                    if sl in nd:
                        nd[sl] = fix(nd[sl])
