"""SSX Tricky's effect chains -> the Track IR's scripts chunk (IR schema 1.7; docs/tracks/IR.md 18, WSCRIPT.md 7-8,
TRICKY.md 18).

Sources, all on the user's disc, read only: the SSF's slot sets and effect streams (TRICKY.md 13.1), the PBD's
instances, models and material flipbooks. What each Tricky node and record does was read from the game's code on the
disc (SLUS_203.26) and is described, not transcribed, in TRICKY.md 18; each maps onto one of SSX 3's own world-script
functions (tools/tracks/wscript.py CFUNCS), so the compiled world plays them with SSX 3's nodes.

- An object's slot 0 (the world's start) becomes its **focus** script (built when a rider nears it, as SSX 3's own
  props are); slot 1 (a rider's hit, on an object whose record reports hits) its **collide** script.
- Records, in order, with a running time offset t (seconds):
  - a node (type 0) on the current object: Debounce (2) -> MakeDebounce; UVScroll (10) -> MakeObject + AddUVScroll
    (Tricky's u / v are per 60 Hz frame, SSX 3's per tick: equal); TexFlip (11) -> MakeObject + AddTexFlip; one
    with a duration -> MakeDebounce for that time + AddTexFlip on it (round MX2, TRICKY.md 46.2: SSX 3's debounce
    node is a move node that runs and draws its modifiers, and deleting it at the end gives the object back its own
    look, as Tricky's TexFlip node ends; a Debounce after MakeObject replaced the object node and its flip); AnimObject
    (256), AnimDelta (257), AnimCombo (258) -> MakeAnimObject / MakeAnimDelta / MakeAnimCombo field for field, a start
    after t > 0 -> Signal 100 (the start delay; the record's +32 is not a delay, TRICKY.md 18.2); State (5) ->
    MakeDead (2 dead, 4 restore, 0 the flags reset);
  - a signal (3) -> Signal to the current node: TexFlip 1 / 2 / 3 -> 300 / 301 / 302, AnimObject 1 / 4 -> 100 / 101,
    AnimDelta 2 -> 140;
  - a wait (4) adds to t; an apply (7) runs another effect on another object at t; a hide (25) -> HideInstance in
    the adapted forms (SSX 2000's); Tricky's 25 switches a spline (a rail) on or off (round AK, TRICKY.md 49:
    ssf.mode_lists), which SSX 3's scripts cannot do: after a wait it stays a later step (a RailSwitch: the owner's
    Debounce times it, as before round AK) whose expire chain is never emitted; at 0 s it is dropped;
  - an event (21) runs the SSF event's records from t on (its applies and waits; TRICKY.md 39: the shortcut gates'
    BreakLogo, Pipedream's BreakWall_), with its own clock: the chain goes on at once;
  - a sound (8) -> PlayAudio: the course bank's patch (sounds.py), plus the frames it waits (t x 60) << 8, which the
    host plays that much later (pc/tracks/sounds.cpp: SSX 3's scripts have no wait); an emitter (2, particles.py) ->
    PlayAudio with SoundId particles.MARK | its fire (the emitter and the time t: pc/tracks/particles.cpp); a
    SplinePath (2, kind 1) is left out and counted.
- A chain with anything else (a reset, a pickup, a boost, a conditional wait, a timed node other than an animation, a
  node SSX 3 has no script for) is not emitted: it stays with pc/tracks' behaviours or in `unsupported`.
- A hit-only trigger (drawn bit clear, a box record that reports hits) whose chain is emitted is kept as a hidden
  instance (IR 1.7 instance flag `hidden`) with its model (the box test's boxes) and a trigger record.
"""

import struct

import particles
import ssf

SLOT_START, SLOT_HIT, SLOT_OUTPUT = 0, 1, 4
N_ROLLER, N_DEBOUNCE, N_STATE, N_COUNTER, N_UVSCROLL, N_TEXFLIP, N_CRACKED, N_MESHANIM = 0, 2, 5, 6, 10, 11, 14, 20
N_ANIM, N_DELTA, N_COMBO = 256, 257, 258
SCREEN_NODES = {13: "Flag", 23: "Movie"}     # carried by the screens chunk (IR 1.19, round R2H)
R_NODE, R_PARTICLE, R_SIGNAL, R_WAIT, R_APPLY, R_SOUND, R_EVENT, R_HIDE = 0, 2, 3, 4, 7, 8, 21, 25
RAIL_SWITCH = "RailSwitch"      # Tricky's record 25 in a chain (round AK): a later step only, never emitted
DROPPED = {R_PARTICLE: "spline path"}     # record 2 of kind 1 (particles.SPLINE_PATH); emitters are fires
SPLINE_PATH = particles.SPLINE_PATH      # record 2's kind at +8: a SplinePath (an adapted form's opt-in `splinepath`)
SOUND_DELAY_SHIFT = 8                   # PlayAudio SoundId: the patch | the delay in 60 Hz frames << 8 (COMPILER.md 19)
ANIM_FUNC = {N_ANIM: "MakeAnimObject", N_DELTA: "MakeAnimDelta", N_COMBO: "MakeAnimCombo"}
# Tricky's signal ids per node type -> SSX 3's (TRICKY.md 18.2: TexFlip 0x1433d8, AnimObject 0x199850, AnimDelta
# 0x199eb0; SSX 3: cTexFlipModifier::signal, cAnimObjectNode::signal, cAnimDeltaNode::signal)
# Counter 0x13b2f0: 1 once per level, 2 in order, 3 always (SSX 3's cCounterNode::signal 500 / 501 / 502)
SIGNALS = {N_TEXFLIP: {1: 300, 2: 301, 3: 302}, N_ANIM: {1: 100, 4: 101}, N_DELTA: {1: 100, 2: 140, 4: 101},
           N_COMBO: {1: 100, 4: 101}, N_COUNTER: {1: 500, 2: 501, 3: 502}}
R_SIGNAL_ANY = 9                        # record 9: record 3's signal with no owner test (the dispatcher 0x13bfd0, jump
                                        # table 0x36b630: case 9 = 0x13c07c, case 3's tail); the countdown's lights
COUNTDOWN_EVENT = "CountDownStart"      # the event Tricky's countdown start runs (0x113520 runs StartCountDown, whose
                                        # record 21 runs it): the start lights' frames (countdown(); TRICKY.md 47)
TRICKY_COUNTDOWN = 2.5                  # s from that start to GO: 0x113520 sets the timer to -300, 0x113600 adds 2.0 a
                                        # frame and runs EndCountdown at 0 (150 frames)
TRICKY_BEAT = 0.5                       # s between its beeps (0x113600: 0x216930 when trunc(timer) % 60 == 0)
SSX3_COUNTDOWN = 3.0                    # s from SSX 3's StartlightBegin (cGFGateState::gainFocus, with beep 3) to its
                                        # StartgateOpen (cGFGateState::update, CountdownTicksLeft 180 -> 0)
SSX3_BEAT = 1.0                         # s between SSX 3's beeps (every 60 ticks)
TEXFLIP_SPEED, TEXFLIP_SET = 300, 301   # SSX 3's cTexFlipModifier::signal: its speed, its texture
STATE_DEAD = {2: 0, 4: 3, 0: 1}          # Tricky state argument -> SSX 3 MakeDead Type (Dead, Restore, ResetFlags)
REVERSE = 4                             # AnimObject +40: plays backwards (TRICKY.md 17.2)
TEXFLIP_MATERIALS = 8                   # SSX 3's cTexFlipModifier holds 8 material records (texflipmodifier.h)
# UVScroll's mode (record +12; 0x1422e0, TRICKY.md 36.1) -> SSX 3's AddUVScroll Type (cUVScrollModifier::update):
# Tricky's 2 turns the scroll round each time an on phase ends (the jumbotrons' slats swap ads and swap back), as SSX
# 3's 2 does; Tricky's 0 scrolls one way, as every SSX 3 type but 2 / 6 does (AddUVScrollFunc's default 5 is kept).
# Tricky's 1 turns round with an ease (SSX 3's 6, EasedPingPong); it is on no Tricky course, but SSX (2000)'s update
# (0x1288c0) has the same branches (node +52: 1 and 2 turn round, 1 eases) and Aloha's water and Megaplex's arrows
# use it (round T7I; OG.md 21.4)
UVSCROLL_TYPE = {0: None, 1: 6, 2: 2}
# MeshAnim (0x1466b8; TRICKY.md 20.3): Tricky's type -> SSX 3's MakeMeshAnim Type. Tricky 1 keeps the node and stops
# drawing at the end of its life (0x147230), SSX 3's 1 does the same (expire leaves any type but 0 / 2); Tricky's other
# types end with the base end (0x13a980: the flags restored, the node deleted: the twin hidden again), SSX 3's 0 makes
# the twin dead (hidden, no collision; the twins have none)
MESHANIM_TYPE = {0: 0, 1: 1}
# Tricky's init (0x146f40) spins each mesh at (8 rand + 2) / 60 rad a frame: 2-10 rad/s, mean 6; SSX 3's init spins it
# at AngVel x rand(0.5, 1) degrees a second, so AngVel 8 rad/s (458.37 deg/s) gives Tricky's mean spin
MESHANIM_ANGVEL = 458.3662
MESHANIM_VEL = "meshanim_vel"      # a MakeMeshAnim start velocity, turned by the target's matrix in build
# a hit chain's steps after a wait (delayed()): the owner's Debounce Type, from the owner's MakeDead Type when the wait
# ends: cDebounceNode::expire / loseFocus leave Type 0 a DeadNode, 3 a RestoreNode, others no node
DEBOUNCE_END = {0: 0, 3: 3}
DEBOUNCE_GONE = 1
NOT_HIT = ", not in a hit chain"


def _hex(x):
    return "%08x" % struct.unpack("<I", struct.pack("<f", x))[0]


def _f(r, o):
    return struct.unpack_from("<f", r, o)[0]


def _i(r, o):
    return struct.unpack_from("<i", r, o)[0]


class Chain:
    """One translated effect chain: the calls (func, {field: value}) with "self" / {"instance": n} references to
    Tricky instances (resolved to IR instances by build), the reasons it cannot be emitted, the dropped records."""

    def __init__(self):
        self.calls, self.fail, self.dropped, self.targets, self.anims = [], [], {}, set(), set()
        self.flips = set()
        self.twins = set()      # MeshAnim targets: kept as hidden instances with their models
        self.cracked = None     # (strength, lifetime s) when the chain makes a Cracked node on its own instance
        self.counter = False    # the chain makes a Counter on its own instance (its slot 4 is the output)
        self.later = []         # (t, func, args): the steps after a wait that need SSX 3's timer (delayed())
        self.expire = None      # delayed(): the calls the owner's Debounce runs when it expires (its expire script)
        self.delayed = False    # an expire chain made of a hit chain's later steps (its source is slot 1)


def translate(s, e, owner, models=None, start_node=None):
    """Effect @p e run on Tricky instance @p owner -> a Chain. @p models (optional): Tricky instance -> (IR model has
    an animation, its flip materials, its material count) for the model checks; @p start_node: Tricky instance -> the
    node type its slot-0 effect makes (a signal's target outside the chain)."""
    ch = Chain()
    current = {}            # instance -> the node type the chain last made on it
    made = {}               # instance -> (the animation node type, the time) the chain made on it
    seen = set()

    def later(t, func, args):
        """A step at @p t s: now, or after the wait (ch.later; delayed() maps it onto the owner's Debounce)."""
        if t > 0:
            ch.later.append((t, func, args))
        else:
            ch.calls.append((func, args))

    def ref(n):
        return n

    def run(e, obj, t, depth):
        if not 0 <= e < len(s["effects"]) or depth > 8 or (e, obj) in seen:
            ch.fail.append("effect %d: out of range or recursive" % e)
            return t
        seen.add((e, obj))
        for r in s["effects"][e]:
            typ = _i(r, 0)
            if typ == R_NODE and len(r) >= 12:
                kind = _i(r, 8)
                current[obj] = kind
                ch.targets.add(obj)
                if kind == N_DEBOUNCE:
                    if t > 0:
                        ch.fail.append("a Debounce after a wait")
                    ch.calls.append(("MakeDebounce", {"InstId": ref(obj), "Time": _hex(_f(r, 12))}))
                elif kind == N_UVSCROLL:
                    mode, u, v, on, off, dur = _i(r, 12), _f(r, 16), _f(r, 20), _f(r, 24), _f(r, 28), _f(r, 32)
                    if mode not in UVSCROLL_TYPE or dur != 0 or t > 0:
                        ch.fail.append("a UVScroll of mode %d, duration %g, at %g s" % (mode, dur, t))
                    a = {"InstId": ref(obj), "UScroll": _hex(u), "VScroll": _hex(v), "TimeOn": _hex(on),
                         "TimeOff": _hex(off)}
                    if UVSCROLL_TYPE.get(mode) is not None:
                        a["Type"] = UVSCROLL_TYPE[mode]
                    ch.calls.append(("MakeObject", {"InstId": ref(obj)}))
                    ch.calls.append(("AddUVScroll", a))
                elif kind == N_TEXFLIP:
                    start, back, fps, dur, mode = _i(r, 12), _i(r, 16), _f(r, 20), _f(r, 24), _i(r, 28)
                    if t > 0 or mode not in (0, 1, 2):
                        ch.fail.append("a TexFlip of mode %d at %g s" % (mode, t))
                    if models is not None:
                        m = models(obj)
                        if not m[1]:
                            ch.fail.append("a TexFlip on a model without a flipbook")
                        elif m[2] > TEXFLIP_MATERIALS:
                            ch.fail.append("a TexFlip on a model of %d materials" % m[2])
                    ch.flips.add(obj)
                    if dur > 0:     # the node that holds the flip for its time (a MakeObject would delete it)
                        ch.calls.append(("MakeDebounce", {"InstId": ref(obj), "Time": _hex(dur)}))
                    else:
                        ch.calls.append(("MakeObject", {"InstId": ref(obj)}))
                    a = {"InstId": ref(obj), "Type": mode, "StartId": start, "Speed": _hex(fps)}
                    if back:
                        a["Dir"] = 1
                    ch.calls.append(("AddTexFlip", a))
                elif kind in ANIM_FUNC:
                    if models is not None and not models(obj)[0]:
                        ch.fail.append("an animation node on a model without an animation")
                    ch.anims.add(obj)
                    a = {"InstId": ref(obj), "Type": _i(r, 12) & 0xFFFF, "Speed": _hex(_f(r, 24))}
                    if _f(r, 16) != -1.0:
                        a["FromTime"] = _hex(_f(r, 16))
                    if _f(r, 20) != -1.0:
                        a["ToTime"] = _hex(_f(r, 20))
                    if _f(r, 28) != 0.0:
                        a["SpeedRange"] = _hex(_f(r, 28))
                    if _i(r, 36):
                        a["RandomStart"] = 1
                    if _i(r, 40) == REVERSE:
                        a["Dir"] = 1
                    if kind == N_COMBO:
                        if len(r) < 60:
                            ch.fail.append("a short AnimCombo record")
                        else:
                            a.update({"FromTime2": _hex(_f(r, 44)), "ToTime2": _hex(_f(r, 48)),
                                      "Speed2": _hex(_f(r, 52)), "Stop": _i(r, 56)})
                    ch.calls.append((ANIM_FUNC[kind], a))
                    made[obj] = (kind, t)
                    if t > 0:       # the record's +32 is a hit lockout, not a delay (TRICKY.md 18.2): waits only
                        ch.calls.append(("Signal", {"InstId": ref(obj), "Signal": 100, "Arg": _hex(t)}))
                elif kind == N_MESHANIM:
                    # 0x1466b8: +12 Type, +16 Drag, +20 Life (s), +24..+32 a start velocity in the instance's frame,
                    # +36..+44 Disperse, +48 VelScale (TRICKY.md 20.3) -> MakeMeshAnim field for field
                    if len(r) < 52:
                        ch.fail.append("a short MeshAnim record")
                        continue
                    typ_ = _i(r, 12)
                    if typ_ not in MESHANIM_TYPE:
                        ch.fail.append("a MeshAnim of type %d, start velocity (%g, %g, %g), at %g s"
                                       % (typ_, _f(r, 24), _f(r, 28), _f(r, 32), t))
                        continue
                    ch.twins.add(obj)
                    a = {"InstId": ref(obj), "Type": MESHANIM_TYPE[typ_], "Drag": _hex(_f(r, 16)),
                         "Life": _hex(_f(r, 20)), "DisperseX": _hex(_f(r, 36)), "DisperseY": _hex(_f(r, 40)),
                         "DisperseZ": _hex(_f(r, 44)), "VelScale": _hex(_f(r, 48)), "AngVel": _hex(MESHANIM_ANGVEL)}
                    vel = (_f(r, 24), _f(r, 28), _f(r, 32))
                    if any(v != 0.0 for v in vel):
                        # a start velocity (TRICKY.md 30.4): Tricky's 0x1466b8 turns it by the target's matrix (rows
                        # 0-2, as the row vector (x, y, z, 0)) and scales it by VelScale, with no contact term; SSX
                        # 3's InitVel is the data Vel (world) plus the contact's direction x |speed| x VelScale, so
                        # the world vector goes in Vel and VelScale becomes 0 (resolved in build: MESHANIM_VEL)
                        a["Vel"] = (MESHANIM_VEL, obj, vel, _f(r, 48))
                        a["VelScale"] = _hex(0.0)
                    later(t, "MakeMeshAnim", a)
                elif kind == N_COUNTER:
                    # 0x13b0b8: +12 the count (u16), +16 a lifetime (s; 0 none) -> MakeCounter StartCount
                    if t > 0 or obj != owner or _f(r, 16) != 0.0:
                        ch.fail.append("a Counter with a lifetime, on another instance or at %g s" % t)
                        continue
                    ch.counter = True
                    ch.calls.append(("MakeCounter", {"InstId": ref(obj), "StartCount": _i(r, 12) & 0xFFFF}))
                elif kind == N_CRACKED:
                    # 0x145458: +12 lifetime (s, -1 none), +16 strength: pc/tracks' Cracked behaviour; its look, the
                    # embedded TexFlip at frame 1 (0x142c78: a flipbook of fewer than 3 frames shows frame 1, more
                    # frames a random one), is MakeObject + AddTexFlip that does not run (Speed 0)
                    life, strength = _f(r, 12), _f(r, 16)
                    if t > 0 or obj != owner or life != -1.0 or strength <= 0.0:
                        ch.fail.append("a Cracked node of lifetime %g, strength %g, on another instance or at %g s"
                                       % (life, strength, t))
                        continue
                    if models is not None:
                        m = models(obj)
                        if not m[1] or len(m) < 4 or not 0 < m[3] < 3:
                            ch.fail.append("a Cracked node on a model without a 2-frame flipbook")
                    ch.cracked = (strength, life)
                    ch.flips.add(obj)
                    ch.calls.append(("MakeObject", {"InstId": ref(obj)}))
                    ch.calls.append(("AddTexFlip", {"InstId": ref(obj), "Type": 0, "StartId": 1,
                                                    "Speed": _hex(0.0)}))
                elif kind == N_STATE:
                    arg = _i(r, 12)
                    if arg not in STATE_DEAD:
                        ch.fail.append("a State node %d at %g s" % (arg, t))
                    else:
                        later(t, "MakeDead", {"InstId": ref(obj), "Type": STATE_DEAD[arg]})
                elif kind == N_ROLLER and s.get("roller"):
                    # opt-in `roller` (Tricky's importer, TRICKY.md 47; SSX 2000's adapted form, ogscripts.py, OG.md
                    # 21.3): a Roller with no model of its own (Tricky's init 0x13d6c0: +12 the mass, its inverse
                    # kept, +16 the elasticity (node +208), +24..+32 a model vector, zero; SSX 2000's 0x1243d0 the
                    # same in this form) -> MakeObject + AddRoller (SSX 3's cRollerModifier: Mass, Elast; the
                    # rider's contact from the collide event)
                    if len(r) < 36 or t > 0 or obj != owner or any(_f(r, o) != 0.0 for o in (24, 28, 32)) or \
                            not _f(r, 12) > 0.0:
                        ch.fail.append("a Roller with a model of its own, on another instance or at %g s" % t)
                        continue
                    ch.calls.append(("MakeObject", {"InstId": ref(obj)}))
                    ch.calls.append(("AddRoller", {"InstId": ref(obj), "Mass": _hex(_f(r, 12)),
                                                   "Elast": _hex(_f(r, 16))}))
                elif kind in SCREEN_NODES:
                    # Flag / Movie: the screens chunk (screens.py; TRICKY.md 26) draws them, not a script
                    if t > 0 or obj != owner:
                        ch.fail.append("a %s node on another instance or at %g s" % (SCREEN_NODES[kind], t))
                else:
                    ch.fail.append("node %d" % kind)
            elif typ == R_SIGNAL and len(r) >= 16:
                sig, arg = _i(r, 8), _f(r, 12)
                node = current.get(obj, start_node(obj) if start_node else None)
                to = SIGNALS.get(node, {}).get(sig)
                if to is None:
                    ch.fail.append("signal %d to node %s at %g s" % (sig, node, t))
                elif made.get(obj) == (node, t):
                    # to the animation node this chain made at the same time: sent with the make, which waits out
                    # its start (Signal 100) before it plays, as Tricky's node made then would
                    ch.calls.append(("Signal", {"InstId": ref(obj), "Signal": to, "Arg": _hex(arg)}))
                else:
                    later(t, "Signal", {"InstId": ref(obj), "Signal": to, "Arg": _hex(arg)})
            elif typ == R_WAIT and len(r) >= 12:
                t += _f(r, 8)
            elif typ == R_APPLY and len(r) >= 16:
                tgt, te = _i(r, 8), _i(r, 12)
                if not 0 <= tgt < len(s["instances"]):
                    ch.fail.append("apply to instance %d" % tgt)
                else:
                    run(te, tgt, t, depth + 1)
            elif typ == R_HIDE and len(r) >= 12 and not s.get("splinepath"):
                # Tricky's rail switch (Mesa's effect 221 turns splines 88 and 87 on 3.56 s after its hit): the
                # wait keeps its Debounce, the switch itself is reported (chains())
                if t > 0:
                    ch.later.append((t, RAIL_SWITCH, {"Spline": _i(r, 8), "On": int(_i(r, 12) != 0)}))
                else:
                    ch.dropped["rail switch"] = ch.dropped.get("rail switch", 0) + 1
            elif typ == R_HIDE and len(r) >= 12:
                later(t, "HideInstance", {"InstId": ref(_i(r, 8) if _i(r, 8) >= 0 else obj)})
            elif typ == R_EVENT and len(r) >= 12:
                if _i(r, 8) >= 0:       # 0x13c448 skips a negative index
                    event(_i(r, 8), obj, t, depth + 1)
            elif typ == R_SOUND and len(r) >= 12:
                sid = _i(r, 8)
                if not 0 <= sid < 1 << SOUND_DELAY_SHIFT:
                    ch.fail.append("sound %d" % sid)
                else:
                    ch.calls.append(("PlayAudio", {"InstId": ref(obj),
                                                   "SoundId": sid | int(round(t * 60)) << SOUND_DELAY_SHIFT}))
            elif particles.is_emitter(r):
                ch.calls.append(("PlayAudio", {"InstId": ref(obj), "SoundId": ("particle", e, r, t)}))
            elif typ == R_PARTICLE and len(r) >= 12 and _i(r, 8) == SPLINE_PATH and s.get("splinepath"):
                # an adapted form's opt-in (SSX 2000's SplinePath, importers/og/ogscripts.py; OG.md 24.2): the
                # record holds AddMultiSpline's fields from +12 (SPLINE_FIELDS) -> MakeObject + AddMultiSpline
                # (SSX 3's cMultiSplineModifier: NumModels copies of the instance along a looping world spline);
                # Tricky's own SplinePath records stay dropped
                if len(r) < 52 or t > 0 or obj != owner:
                    ch.fail.append("a SplinePath on another instance or at %g s" % t)
                    continue
                rail, orient, speed, heading, a, r_, g, b, draw, n = struct.unpack_from("<2i6f2i", r, 12)
                ch.calls.append(("MakeObject", {"InstId": ref(obj)}))
                ch.calls.append(("AddMultiSpline", {"InstId": ref(obj), "SplineId": ("rail", rail), "Orient": orient,
                                                    "Speed": _hex(speed), "Heading": _hex(heading),
                                                    "ColourA": _hex(a), "ColourR": _hex(r_), "ColourG": _hex(g),
                                                    "ColourB": _hex(b), "DrawSpline": draw, "NumModels": n}))
            elif typ in DROPPED:
                ch.dropped[DROPPED[typ]] = ch.dropped.get(DROPPED[typ], 0) + 1
            else:
                ch.fail.append("record %d" % typ)
        return t

    def event(k, obj, t, depth):
        """Record 21 (the effect dispatcher 0x13bfe0, case 0x13c448): a new script node (240 bytes, 0x13bc78, mode 3)
        on the same object and contact runs event @p k's records (0x260e68: the SSF's event table, 24-byte entries)
        from now, beside the chain that made it: its waits do not hold the caller's later records."""
        if not k < len(s["event_records"]) or depth > 8 or ("event", k, obj) in seen:
            ch.fail.append("event %d: out of range or recursive" % k)
            return
        seen.add(("event", k, obj))
        for r in s["event_records"][k]:
            typ = _i(r, 0)
            if typ == R_APPLY and len(r) >= 16:
                tgt, te = _i(r, 8), _i(r, 12)
                if not 0 <= tgt < len(s["instances"]):
                    ch.fail.append("apply to instance %d" % tgt)
                else:
                    run(te, tgt, t, depth + 1)
            elif typ == R_WAIT and len(r) >= 12:
                t += _f(r, 8)
            elif typ == R_EVENT and len(r) >= 12:
                if _i(r, 8) >= 0:
                    event(_i(r, 8), obj, t, depth + 1)
            else:
                ch.fail.append("record %d in event %s" % (typ, s["events"][k][2]))

    run(e, owner, 0.0, 0)
    if ch.later and not ch.fail:
        t, func, _ = ch.later[0]
        ch.fail.append("a %s at %g s%s" % (func, t, NOT_HIT))      # until delayed() maps it
    return ch


def delayed(s, ch, owner):
    """Maps hit chain @p ch's steps after a wait (ch.later: a State, a MeshAnim, a hide, a signal) onto SSX 3's own
    timer, a Debounce on the owner (WSCRIPT.md 3: SSX 3's scripts have no wait; a node's lifetime and its expire
    script are its timed steps): the hit makes `MakeDebounce` Time = the wait, Type = the owner's state at the end;
    when its life (Time x 60 ticks) runs out, cDebounceNode::expire runs the owner's expire script, the later steps
    (ch.expire); a lose-focus first leaves the owner as Type says. One wait per chain; the owner keeps the Debounce
    meanwhile, so it may not have another node then, nor a slot-4 output. A State on an undrawn, unsolid owner at 0 s
    (a trigger turned off) is set when the wait ends: the Debounce, whose hits do nothing, stands for it until then.
    Returns @p ch, with ch.fail set when it cannot be mapped."""
    if not ch.later:
        return ch
    ch.fail = [f for f in ch.fail if not f.endswith(NOT_HIT)]
    if ch.fail:
        return ch
    times = sorted({t for t, _, _ in ch.later})
    own = [c for c in ch.calls if c[1].get("InstId") == owner]
    state = [c for c in own if c[0] == "MakeDead"]
    flags = s["records"][s["instances"][owner]][3]
    if len(times) > 1:
        ch.fail.append("steps after %d different waits (%s s)" % (len(times), ", ".join("%g" % x for x in times)))
    elif ch.cracked or ch.counter:
        ch.fail.append("a step after a wait with a Cracked node or a Counter (slot 4)")
    elif any(f != "MakeDead" and f.startswith(("Make", "Add")) for f, _ in own):
        ch.fail.append("a step after a wait, with a node on its own instance meanwhile")
    elif state and flags & (ssf.FLAG_DRAWN | ssf.FLAG_SOLID):
        ch.fail.append("a step after a wait, with a State on its own drawn or solid instance at 0 s")
    if ch.fail:
        return ch
    later = [(f, a) for _, f, a in ch.later]
    ch.calls = [c for c in ch.calls if not any(c is x for x in state)]
    if state and not any(f == "MakeDead" and a["InstId"] == owner for f, a in later):
        later = state[-1:] + later
    end = [a["Type"] for f, a in later if f == "MakeDead" and a["InstId"] == owner]
    ch.calls.append(("MakeDebounce", {"InstId": owner, "Time": _hex(times[0]),
                                      "Type": DEBOUNCE_END.get(end[-1] if end else None, DEBOUNCE_GONE)}))
    ch.expire = later
    return ch


def slot_effect(s, n, slot):
    rec = s["records"][s["instances"][n]]
    k = rec[7]
    if k == 0xFFFF or k >= len(s["slots"]) or len(s["slots"][k]) <= slot:
        return -1
    e = s["slots"][k][slot]
    return e if 0 <= e < len(s["effects"]) else -1


def hit_reporting(rec):
    return rec[5] != ssf.METHOD_NONE and bool(rec[3] & ssf.FLAG_TRIGGER)


def start_nodes(s):
    """{Tricky instance: the node type its slot-0 effect's first node record makes}."""
    out = {}
    for n in range(len(s["instances"])):
        e = slot_effect(s, n, SLOT_START)
        for r in s["effects"][e] if e >= 0 else []:
            if _i(r, 0) == R_NODE and len(r) >= 12:
                out[n] = _i(r, 8)
                break
    return out


def output_effect(s, n):
    """The effect of Tricky instance @p n's slot 4 (its output: the break a Cracked node runs at strength 0, 0x1455a0,
    or a Counter's at 0, 0x13b178), or -1."""
    return slot_effect(s, n, SLOT_OUTPUT)


def chains(s, n, models=None, st=None):
    """[(event, Chain)] of Tricky instance @p n: slot 0 as its focus chain, slot 1 as its collide chain (when its
    record reports hits), and slot 4 as its expire chain when its own slot-1 chain makes a Cracked node or its slot-0
    chain a Counter (the nodes that run slot 4)."""
    rec = s["records"][s["instances"][n]]
    out = []
    for slot, event in ((SLOT_START, "focus"), (SLOT_HIT, "collide")):
        if slot == SLOT_HIT and not hit_reporting(rec):
            continue
        e = slot_effect(s, n, slot)
        if e >= 0 and s["effects"][e]:
            ch = translate(s, e, n, models, st)
            out.append((event, delayed(s, ch, n) if slot == SLOT_HIT else ch))
    e = output_effect(s, n)
    if e >= 0 and s["effects"][e] and any((c.cracked or c.counter) and not c.fail for _, c in out):
        out.append(("expire", translate(s, e, n, models, st)))
    for event, c in list(out):
        if c.expire is not None and not c.fail:
            # the later steps of a hit chain (delayed()): the owner's expire script, from its slot-1 effect
            x = Chain()
            x.calls, x.twins, x.delayed = c.expire, c.twins, True
            if any(f == RAIL_SWITCH for f, _ in c.expire):
                x.fail.append("a rail switch (record 25: SSX 3's scripts cannot switch a rail; round AK)")
            out.append(("expire", x))
    return out


def triggers(s):
    """{Tricky instance: kind} of the hit-only instances (hit-reporting, not solid) whose hit chain translates (the
    model checks aside), kept with a record that takes hits: "box" (a box: SSX 3's box trigger; hidden when it is not
    drawn), "report" (a mesh: its triangles report hits to its collide script, flag 2) or "contact" (a mesh whose hit
    chain makes a Cracked node: its contacts go to pc/tracks, flag 0, TRICKY.md 20.2). A drawn instance keeps its
    model and look; an undrawn one becomes a hidden instance."""
    st = start_nodes(s)
    out = {}
    for n in range(len(s["instances"])):
        rec = s["records"][s["instances"][n]]
        if rec[3] & ssf.FLAG_SOLID or rec[5] not in (ssf.METHOD_BOX, ssf.METHOD_MESH) or not hit_reporting(rec):
            continue
        e = slot_effect(s, n, SLOT_HIT)
        if e < 0:
            continue
        ch = delayed(s, translate(s, e, n, None, st.get), n)
        if ch.fail:
            continue
        if rec[5] == ssf.METHOD_BOX:
            out[n] = "box"
        else:
            out[n] = "contact" if ch.cracked else "report"
    return out


def countdown(s, models=None):
    """The start lights' frames on SSX 3's countdown: {"StartlightBegin": calls, "StartgateOpen": calls} (InstId: a
    Tricky instance), or (None, why). Tricky's countdown event (COUNTDOWN_EVENT; TRICKY.md 47) applies to one instance
    a TexFlip node (no speed, sequence mode, a duration) at its start, then its signal 2 (the frame) with the frames
    a, a + 1, a + 2, a + 3 on the last three beeps and GO. SSX 3's countdown has three beeps a second apart; its world
    scripts run StartlightBegin with the first and StartgateOpen at GO (cGFGateState). So: StartlightBegin makes the
    node (MakeDebounce for the time it holds after GO, as Tricky's, plus SSX 3's countdown; TRICKY.md 46.2) with an
    AddTexFlip that shows frame a and steps a frame a beat; StartgateOpen sets the last frame and stops the steps."""
    k = next((k for k, e in enumerate(s["events"]) if e[2] == COUNTDOWN_EVENT), None)
    if k is None:
        return None, None
    t, target, flip, sigs = 0.0, None, None, []
    for r in s["event_records"][k]:
        typ = _i(r, 0)
        if typ == R_WAIT and len(r) >= 12:
            t += _f(r, 8)
            continue
        if typ != R_APPLY or len(r) < 16 or not 0 <= _i(r, 12) < len(s["effects"]):
            return None, "a record %d in the countdown event" % typ
        if target not in (None, _i(r, 8)):
            return None, "a countdown on two instances"
        target = _i(r, 8)
        for q in s["effects"][_i(r, 12)]:
            qt = _i(q, 0)
            if qt == R_NODE and len(q) >= 32 and _i(q, 8) == N_TEXFLIP and flip is None and t == 0.0:
                flip = (_i(q, 12), _i(q, 16), _f(q, 20), _f(q, 24), _i(q, 28))
            elif qt in (R_SIGNAL, R_SIGNAL_ANY) and len(q) >= 16 and _i(q, 8) == 2 and flip is not None:
                sigs.append((t, _f(q, 12)))
            else:
                return None, "a record %d in a countdown effect" % qt
    if target is None:
        return None, None                   # Alaska's: waits alone
    if flip is None or flip[1] or flip[2] != 0.0 or flip[4] != 0 or not flip[3] > TRICKY_COUNTDOWN:
        return None, "a countdown TexFlip of %r" % (flip,)
    n = len(sigs)
    first = sigs[0][1] if sigs else -1.0
    beats = [(TRICKY_COUNTDOWN - (n - 1 - j) * TRICKY_BEAT, first + j) for j in range(n)]
    if n != int(SSX3_COUNTDOWN / SSX3_BEAT) + 1 or first != int(first) or \
            any(abs(a - b) > 1e-4 or v != w for (a, v), (b, w) in zip(sigs, beats)):
        return None, "countdown frames %r: not one a beat, ending at GO" % (sigs,)
    if models is not None and (not models(target)[1] or models(target)[2] > TEXFLIP_MATERIALS):
        return None, "countdown lights without a flipbook"
    hold = SSX3_COUNTDOWN + flip[3] - TRICKY_COUNTDOWN
    return {"StartlightBegin": [("MakeDebounce", {"InstId": target, "Time": _hex(hold)}),
                                ("AddTexFlip", {"InstId": target, "Type": 0, "StartId": int(first),
                                                "Speed": _hex(1.0 / SSX3_BEAT)})],
            "StartgateOpen": [("Signal", {"InstId": target, "Signal": TEXFLIP_SET, "Arg": _hex(sigs[-1][1])}),
                              ("Signal", {"InstId": target, "Signal": TEXFLIP_SPEED, "Arg": _hex(0.0)})]}, None


def reporters(s):
    """{Tricky instance: passes} of the solid instances whose hits run their slot-1 chain (a record with the solid and
    hit bits, a mesh, box or body, whose chain translates): their records keep their walls and surfaces and report hits
    too (IR 1.30 `report`). Without it SSX 3 never runs their collide scripts (only a surface with flag 2 does,
    cRider::checkObjectCollisions). @c passes: the chain makes the instance dead or restoring at once (State 2 / 4 at
    0 s on itself), whose node constructors clear its solid bit (flags &= ~0xf0: 0x13af38, 0x13aff8); Tricky's rider
    test runs the hit chain first (0x125088 -> 0x13bd40) and stops the rider only if the object is still solid then
    (object +232 & 0x80 -> 0x125a00), so such an object never stops a rider (TRICKY.md 39: the balloons)."""
    st = start_nodes(s)
    out = {}
    for n in range(len(s["instances"])):
        rec = s["records"][s["instances"][n]]
        if not rec[3] & ssf.FLAG_SOLID or rec[5] == ssf.METHOD_NONE or not hit_reporting(rec):
            continue
        e = slot_effect(s, n, SLOT_HIT)
        if e < 0 or not s["effects"][e]:
            continue
        ch = delayed(s, translate(s, e, n, None, st.get), n)
        if not ch.fail:
            out[n] = any(f == "MakeDead" and a["InstId"] == n and a["Type"] in (STATE_DEAD[2], STATE_DEAD[4])
                         for f, a in ch.calls)
    return out


def twins(s):
    """The Tricky instances that a translated chain's MeshAnim names (the shatter twins: *_Junk, *_Break): undrawn
    and without collision in the SSF, they are kept as hidden instances with their models, which SSX 3's cMeshAnimNode
    draws when it runs (TRICKY.md 20.3)."""
    st = start_nodes(s)
    out = set()
    for n in range(len(s["instances"])):
        for _, ch in chains(s, n, None, st.get):
            if not ch.fail:
                out |= ch.twins
    return out


def build(up, s, ir_of, model_info, unsupported, prov, cracked=None, fires=None, matrices=None):
    """(the scripts chunk or None, {Tricky instance: the animated targets of its emitted hit chain}): @p ir_of:
    Tricky instance -> IR instance (None when not emitted); @p model_info: Tricky instance -> (animated, has a
    flipbook material, material count). Chains that cannot be emitted go to @p unsupported, counted by their first
    reason; @p prov gets one entry per script; @p cracked (a list) gets pc/tracks' Cracked behaviours (IR 1.9: the
    instance, its strength), one per instance whose hit chain makes a Cracked node (TRICKY.md 20.2); @p fires
    (particles.Fires) numbers the emitters' fires and notes the chains emitted (without it they are left out); @p
    matrices: Tricky instance -> its PBD matrix (16 floats, row vectors), for a MeshAnim's start velocity (without it
    such a chain is left out)."""
    st = start_nodes(s)
    scripts, index, binds, hits = [], {}, {}, {}
    skipped, dropped = {}, {}

    def resolve(ch, owner, fire=False):
        out = []
        for func, args in ch.calls:
            sid = args.get("SoundId")
            if isinstance(sid, tuple):      # an emitter: the fire on its instance, or at its matrix when left out
                if not fire:
                    continue
                _, e, rec, t = sid
                obj = args["InstId"]
                at = None if obj == owner or ir_of(obj) is not None else obj
                k = fires.fire(rec, e, t, at=at)
                out.append([func, {"InstId": "self" if at is not None or obj == owner else {"instance": ir_of(obj)},
                                   "SoundId": particles.MARK | k}])
                continue
            a = {}
            for k, v in args.items():
                if k == "SplineId" and isinstance(v, tuple) and v[0] == "rail":
                    a[k] = {"rail": v[1]}       # IR 1.42: an IR rail (the `splinepath` opt-in's spline)
                    continue
                if k == "Vel" and isinstance(v, tuple) and v[0] == MESHANIM_VEL:
                    if matrices is None:
                        return None
                    _, obj, (x, y, z), scale = v
                    m = matrices[obj]
                    for c, name in enumerate(("VelX", "VelY", "VelZ")):
                        a[name] = _hex((x * m[c] + y * m[4 + c] + z * m[8 + c]) * scale)
                    continue
                if k == "InstId":
                    if v == owner:
                        a[k] = "self"
                    elif ir_of(v) is None:
                        return None
                    else:
                        a[k] = {"instance": ir_of(v)}
                else:
                    a[k] = v
            out.append([func, a])
        return out

    for n in range(len(s["instances"])):
        if ir_of(n) is None:
            continue
        for event, ch in chains(s, n, model_info, st.get):
            slot = {"focus": SLOT_START, "collide": SLOT_HIT, "expire": SLOT_OUTPUT}[event]
            if ch.delayed:
                slot = SLOT_HIT
            e = slot_effect(s, n, slot)
            if ch.fail:
                why = ch.fail[0]
                skipped[why] = skipped.get(why, 0) + 1
                continue
            body = resolve(ch, n)
            if body is None:
                skipped["a target not emitted"] = skipped.get("a target not emitted", 0) + 1
                continue
            if fires is not None:
                body = resolve(ch, n, True)
            elif any(isinstance(a.get("SoundId"), tuple) for _, a in ch.calls):
                dropped["particle"] = dropped.get("particle", 0) + 1
            if not body and not ch.counter:
                continue
            for k, c in ch.dropped.items():
                dropped[k] = dropped.get(k, 0) + c
            key = repr(body)
            if key not in index:
                index[key] = len(scripts)
                scripts.append({"calls": body, "source": "tricky:%s.SSF:effect:%d" % (up, e)})
                prov.setdefault("scripts", []).append({"id": "tricky:%s.SSF:effect:%d" % (up, e),
                                                       "src": {"event": event, "slot": slot, "instance": n}})
            binds.setdefault(ir_of(n), {})[event] = index[key]
            if fires is not None:
                fires.emitted.add((n, slot))
            if slot == SLOT_HIT and not ch.delayed:
                hits[n] = set(ch.anims)
            if event == "expire" and cracked and cracked[-1]["instance"] == "tricky:%s.PBD:instance:%d" % (up, n):
                # the solid instances its break removes (Megaplex: the glass surface 20 cm over the pane): SSX 3's
                # sphere test never reaches the pane under them, so their landings stand for Tricky's contacts
                cracked[-1]["covers"] = ["tricky:%s.PBD:instance:%d" % (up, a["InstId"]) for f, a in ch.calls
                                         if f == "MakeDead" and a["InstId"] != n and ir_of(a["InstId"]) is not None
                                         and s["records"][s["instances"][a["InstId"]]][3] & ssf.FLAG_SOLID]
            if ch.cracked and cracked is not None:
                cracked.append({"kind": "cracked", "instance": "tricky:%s.PBD:instance:%d" % (up, n), "covers": [],
                                "strength": _hex(ch.cracked[0]),
                                "source": "tricky:%s.SSF:effect:%d" % (up, e)})
    for why, c in sorted(skipped.items()):
        unsupported.append({"source": "tricky:%s.SSF:effects" % up,
                            "what": "%d slot effect chain(s) not emitted as scripts: %s (TRICKY.md 18)" % (c, why)})
    for k, c in sorted(dropped.items()):
        unsupported.append({"source": "tricky:%s.SSF:effects" % up,
                            "what": "%d %s record(s) left out of the emitted scripts (R2c)" % (c, k)})
    functions = []                          # IR 1.49: the start lights on SSX 3's countdown (TRICKY.md 47)
    fn, why = countdown(s, model_info)
    if why:
        unsupported.append({"source": "tricky:%s.SSF:events" % up, "what": "the start lights: %s" % why})
    for name, calls in sorted((fn or {}).items()):
        tgt = calls[0][1]["InstId"]
        if ir_of(tgt) is None:
            unsupported.append({"source": "tricky:%s.SSF:events" % up, "what": "the start lights: not emitted"})
            break
        body = [[f, dict(a, InstId={"instance": ir_of(tgt)})] for f, a in calls]
        functions.append({"name": name, "script": len(scripts)})
        scripts.append({"calls": body, "source": "tricky:%s.SSF:event:%s" % (up, COUNTDOWN_EVENT)})
        prov.setdefault("scripts", []).append({"id": "tricky:%s.SSF:event:%s:%s" % (up, COUNTDOWN_EVENT, name),
                                               "src": {"event": COUNTDOWN_EVENT, "function": name, "instance": tgt}})
    if not scripts:
        return None, hits
    bindings = [dict({"instance": i}, **ev) for i, ev in sorted(binds.items())]
    out = {"scripts": scripts, "bindings": bindings}
    if functions:
        out["functions"] = functions
    return out, hits
