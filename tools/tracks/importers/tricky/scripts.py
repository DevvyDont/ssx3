"""SSX Tricky's effect chains -> the Track IR's scripts chunk (IR schema 1.7; notes/tracks/IR.md 18, WSCRIPT.md 7-8,
TRICKY.md 18).

Sources, all on the user's disc, read only: the SSF's slot sets and effect streams (TRICKY.md 13.1), the PBD's
instances, models and material flipbooks. What each Tricky node and record does was read from the game's code on the
disc (SLUS_203.26) and is described, not transcribed, in TRICKY.md 18; each maps onto one of SSX 3's own world-script
functions (tools/tracks/wscript.py CFUNCS), so the compiled world plays them with SSX 3's nodes.

- An object's slot 0 (the world's start) becomes its **focus** script (built when a rider nears it, as SSX 3's own
  props are); slot 1 (a rider's hit, on an object whose record reports hits) its **collide** script.
- Records, in order, with a running time offset t (seconds):
  - a node (type 0) on the current object: Debounce (2) -> MakeDebounce; UVScroll (10) -> MakeObject + AddUVScroll
    (Tricky's u / v are per 60 Hz frame, SSX 3's per tick: equal); TexFlip (11) -> MakeObject + AddTexFlip, and a
    duration -> MakeDebounce for that time (it keeps the modifier, then ends it, as Tricky's TexFlip ends); AnimObject
    (256), AnimDelta (257), AnimCombo (258) -> MakeAnimObject / MakeAnimDelta / MakeAnimCombo field for field, a start
    after t > 0 -> Signal 100 (the start delay; the record's +32 is not a delay, TRICKY.md 18.2); State (5) ->
    MakeDead (2 dead, 4 restore, 0 the flags reset);
  - a signal (3) -> Signal to the current node: TexFlip 1 / 2 / 3 -> 300 / 301 / 302, AnimObject 1 / 4 -> 100 / 101,
    AnimDelta 2 -> 140;
  - a wait (4) adds to t; an apply (7) runs another effect on another object at t; a hide (25) -> HideInstance;
  - particles (2) and sounds (8) are left out (R2c) and counted.
- A chain with anything else (a reset, a pickup, a boost, a conditional wait, a timed node other than an animation, a
  node SSX 3 has no script for) is not emitted: it stays with pc/tracks' behaviours or in `unsupported`.
- A hit-only trigger (drawn bit clear, a box record that reports hits) whose chain is emitted is kept as a hidden
  instance (IR 1.7 instance flag `hidden`) with its model (the box test's boxes) and a trigger record.
"""

import struct

import ssf

SLOT_START, SLOT_HIT = 0, 1
N_DEBOUNCE, N_STATE, N_UVSCROLL, N_TEXFLIP = 2, 5, 10, 11
N_ANIM, N_DELTA, N_COMBO = 256, 257, 258
R_NODE, R_PARTICLE, R_SIGNAL, R_WAIT, R_APPLY, R_SOUND, R_HIDE = 0, 2, 3, 4, 7, 8, 25
DROPPED = {R_PARTICLE: "particle", R_SOUND: "sound"}
ANIM_FUNC = {N_ANIM: "MakeAnimObject", N_DELTA: "MakeAnimDelta", N_COMBO: "MakeAnimCombo"}
# Tricky's signal ids per node type -> SSX 3's (TRICKY.md 18.2: TexFlip 0x1433d8, AnimObject 0x199850, AnimDelta
# 0x199eb0; SSX 3: cTexFlipModifier::signal, cAnimObjectNode::signal, cAnimDeltaNode::signal)
SIGNALS = {N_TEXFLIP: {1: 300, 2: 301, 3: 302}, N_ANIM: {1: 100, 4: 101}, N_DELTA: {1: 100, 2: 140, 4: 101},
           N_COMBO: {1: 100, 4: 101}}
STATE_DEAD = {2: 0, 4: 3, 0: 1}          # Tricky state argument -> SSX 3 MakeDead Type (Dead, Restore, ResetFlags)
REVERSE = 4                             # AnimObject +40: plays backwards (TRICKY.md 17.2)
TEXFLIP_MATERIALS = 8                   # SSX 3's cTexFlipModifier holds 8 material records (texflipmodifier.h)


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


def translate(s, e, owner, models=None, start_node=None):
    """Effect @p e run on Tricky instance @p owner -> a Chain. @p models (optional): Tricky instance -> (IR model has
    an animation, its flip materials, its material count) for the model checks; @p start_node: Tricky instance -> the
    node type its slot-0 effect makes (a signal's target outside the chain)."""
    ch = Chain()
    current = {}            # instance -> the node type the chain last made on it
    seen = set()

    def ref(n):
        return n

    def run(e, obj, t, depth):
        if not 0 <= e < len(s["effects"]) or depth > 8 or (e, obj) in seen:
            ch.fail.append("effect %d: out of range or recursive" % e)
            return t
        seen.add((e, obj))
        tail = []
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
                    if mode not in (0, 2) or dur != 0 or t > 0:
                        ch.fail.append("a UVScroll of mode %d, duration %g, at %g s" % (mode, dur, t))
                    ch.calls.append(("MakeObject", {"InstId": ref(obj)}))
                    ch.calls.append(("AddUVScroll", {"InstId": ref(obj), "UScroll": _hex(u), "VScroll": _hex(v),
                                                     "TimeOn": _hex(on), "TimeOff": _hex(off)}))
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
                    ch.calls.append(("MakeObject", {"InstId": ref(obj)}))
                    a = {"InstId": ref(obj), "Type": mode, "StartId": start, "Speed": _hex(fps)}
                    if back:
                        a["Dir"] = 1
                    ch.calls.append(("AddTexFlip", a))
                    if dur > 0:
                        tail.append(("MakeDebounce", {"InstId": ref(obj), "Time": _hex(dur)}))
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
                    if t > 0:       # the record's +32 is a hit lockout, not a delay (TRICKY.md 18.2): waits only
                        ch.calls.append(("Signal", {"InstId": ref(obj), "Signal": 100, "Arg": _hex(t)}))
                elif kind == N_STATE:
                    arg = _i(r, 12)
                    if arg not in STATE_DEAD or t > 0:
                        ch.fail.append("a State node %d at %g s" % (arg, t))
                    else:
                        ch.calls.append(("MakeDead", {"InstId": ref(obj), "Type": STATE_DEAD[arg]}))
                else:
                    ch.fail.append("node %d" % kind)
            elif typ == R_SIGNAL and len(r) >= 16:
                sig, arg = _i(r, 8), _f(r, 12)
                node = current.get(obj, start_node(obj) if start_node else None)
                to = SIGNALS.get(node, {}).get(sig)
                if to is None or t > 0:
                    ch.fail.append("signal %d to node %s at %g s" % (sig, node, t))
                else:
                    ch.calls.append(("Signal", {"InstId": ref(obj), "Signal": to, "Arg": _hex(arg)}))
            elif typ == R_WAIT and len(r) >= 12:
                t += _f(r, 8)
            elif typ == R_APPLY and len(r) >= 16:
                tgt, te = _i(r, 8), _i(r, 12)
                if not 0 <= tgt < len(s["instances"]):
                    ch.fail.append("apply to instance %d" % tgt)
                else:
                    run(te, tgt, t, depth + 1)
            elif typ == R_HIDE and len(r) >= 12:
                if t > 0:
                    ch.fail.append("a hide at %g s" % t)
                ch.calls.append(("HideInstance", {"InstId": ref(_i(r, 8) if _i(r, 8) >= 0 else obj)}))
            elif typ in DROPPED:
                ch.dropped[DROPPED[typ]] = ch.dropped.get(DROPPED[typ], 0) + 1
            else:
                ch.fail.append("record %d" % typ)
        ch.calls.extend(tail)
        return t

    run(e, owner, 0.0, 0)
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


def triggers(s):
    """The Tricky instances to keep as hidden triggers: hit-reporting, not drawn, a box (or no) collision, and a hit
    chain that translates (the model checks aside)."""
    st = start_nodes(s)
    out = set()
    for n in range(len(s["instances"])):
        rec = s["records"][s["instances"][n]]
        if rec[3] & ssf.FLAG_DRAWN or rec[5] != ssf.METHOD_BOX or not hit_reporting(rec):
            continue
        e = slot_effect(s, n, SLOT_HIT)
        if e >= 0 and not translate(s, e, n, None, st.get).fail:
            out.add(n)
    return out


def build(up, s, ir_of, model_info, unsupported, prov):
    """(the scripts chunk or None, {Tricky instance: the animated targets of its emitted hit chain}): @p ir_of:
    Tricky instance -> IR instance (None when not emitted); @p model_info: Tricky instance -> (animated, has a
    flipbook material, material count). Chains that cannot be emitted go to @p unsupported, counted by their first
    reason; @p prov gets one entry per script."""
    st = start_nodes(s)
    scripts, index, binds, hits = [], {}, {}, {}
    skipped, dropped = {}, {}

    def resolve(ch, owner):
        out = []
        for func, args in ch.calls:
            a = {}
            for k, v in args.items():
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
        rec = s["records"][s["instances"][n]]
        for slot, event in ((SLOT_START, "focus"), (SLOT_HIT, "collide")):
            if slot == SLOT_HIT and not hit_reporting(rec):
                continue
            e = slot_effect(s, n, slot)
            if e < 0 or not s["effects"][e]:
                continue
            ch = translate(s, e, n, model_info, st.get)
            if ch.fail:
                why = ch.fail[0]
                skipped[why] = skipped.get(why, 0) + 1
                continue
            body = resolve(ch, n)
            if body is None:
                skipped["a target not emitted"] = skipped.get("a target not emitted", 0) + 1
                continue
            if not body:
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
            if slot == SLOT_HIT:
                hits[n] = set(ch.anims)
    for why, c in sorted(skipped.items()):
        unsupported.append({"source": "tricky:%s.SSF:effects" % up,
                            "what": "%d slot effect chain(s) not emitted as scripts: %s (TRICKY.md 18)" % (c, why)})
    for k, c in sorted(dropped.items()):
        unsupported.append({"source": "tricky:%s.SSF:effects" % up,
                            "what": "%d %s record(s) left out of the emitted scripts (R2c)" % (c, k)})
    if not scripts:
        return None, hits
    bindings = [dict({"instance": i}, **ev) for i, ev in sorted(binds.items())]
    return {"scripts": scripts, "bindings": bindings}, hits
