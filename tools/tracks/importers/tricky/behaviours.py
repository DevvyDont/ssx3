"""SSX Tricky's object behaviours that SSX 3 has no native form for -> the Track IR's behaviours chunk (IR schema 1.3;
notes/tracks/IR.md 13, TRICKY.md 13, COMPILER.md 11).

Sources, all on the user's disc, read only: the SSF's effect stream (an object's slot set, slot 1 = a rider's hit;
type-0 records construct a node whose word +8 is its type, type-7 records apply an effect to another instance), the
PBD's instances and models, the AIP's race lines. What each node does was read from the game's own code on the disc
and is described (not transcribed) in TRICKY.md 13.

- force: the boost nodes (Boost 7, LapBoost 15, ZBoost 18, TubeEndBoost 24). While a rider overlaps the object's box,
  each 60 Hz frame its velocity gains dir * (target - v . dir) * rate / 60 when that gap is positive (cm/s; the
  target is stored in m/s). ZBoost also stops the horizontal motion and, within `snap` cm below its target height,
  moves the rider to it. LapBoost also holds the rider in its box (`hold`: the horizontal motion damped and pulled
  to the box's vertical axis; the port's approximation of its centring, TRICKY.md 13.2).
- toggle: a trigger object whose hit applies an AnimObject node (256) to a door ("door" in its editor name): the door
  is hidden and its collision is turned off (the opening animation itself is not played: TRICKY.md 13.3).
- lap_gate: a race line holding Tricky's lap code 12 (Megaplex): the finish line counts on the 4th pass only (the
  game's own counter for that course: the start section and three laps).
"""

import math
import re
import struct

import ssf

FORCE_NODES = {7: "Boost", 15: "LapBoost", 18: "ZBoost", 24: "TubeEndBoost"}
ANIM_OBJECT = 256           # the node an object's animation starts with (TRICKY.md 13.3)
LAP_CODE = 12               # the race-line event code of the lap marker (TRICKY.md 10.2, 13.4)
LAP_PASSES = 4              # the game's counter for a course with the lap marker: the start section + 3 laps
HIT_SLOT = 1                # a slot set's entry for a rider's hit
FORCE_MARGIN = 150.0        # cm added to a force box: Tricky tests the rider's sphere, the port the rider's position
THIN = 150.0                # cm: the least half extent of a trigger (as race.THIN)
TUBE_EXIT = 1               # TubeEndBoost's exit (of 3) the port uses: the rider leaves LapBoost's box high


def _bits(x):
    return struct.unpack("<I", struct.pack("<f", x))[0]


def _hex(x):
    return "%08x" % _bits(x)


def _box(s, rec, ins, models, margin, least):
    """The object's box as (centre, three half-extent vectors) in cm, world space: a collision mesh's vertex box or a
    box object's model extents (centred on the model origin) through the instance matrix, else the PBD world box."""
    m = ins["matrix"]
    rows = [m[0:3], m[4:7], m[8:11]]
    if rec[5] == ssf.METHOD_MESH and rec[6] < len(s["meshes"]):
        vs = [v for mesh in s["meshes"][rec[6]] for v in mesh["verts"]]
        lo = [min(v[i] for v in vs) for i in range(3)]
        hi = [max(v[i] for v in vs) for i in range(3)]
    elif rec[5] == ssf.METHOD_BOX and 0 <= ins["model"] < len(models):
        sc = models[ins["model"]]["scale"]
        lo, hi = [-x for x in sc], list(sc)
    else:
        lo, hi = list(ins["box"][0:3]), list(ins["box"][3:6])
        rows = [(1.0, 0.0, 0.0), (0.0, 1.0, 0.0), (0.0, 0.0, 1.0)]
        m = (1.0, 0, 0, 0, 0, 1.0, 0, 0, 0, 0, 1.0, 0, 0.0, 0.0, 0.0, 1.0)
    mid = [(lo[i] + hi[i]) / 2 for i in range(3)]
    centre = [m[12 + j] + sum(mid[i] * rows[i][j] for i in range(3)) for j in range(3)]
    axes = []
    for i in range(3):
        norm = math.sqrt(sum(x * x for x in rows[i])) or 1.0
        half = max((hi[i] - lo[i]) / 2 * norm + margin, least)
        axes.append([_hex(rows[i][j] / norm * half) for j in range(3)])
    return [_hex(x) for x in centre], axes


def _hit_effects(s, rec):
    slot = rec[7]
    if slot == 0xFFFF or slot >= len(s["slots"]) or len(s["slots"][slot]) <= HIT_SLOT:
        return []
    e = s["slots"][slot][HIT_SLOT]
    return [e] if 0 <= e < len(s["effects"]) else []


def _nodes(s, e):
    """Effect @p e's node records: (node type, record bytes)."""
    out = []
    for r in s["effects"][e]:
        if struct.unpack_from("<i", r)[0] == 0 and len(r) >= 12:
            out.append((struct.unpack_from("<i", r, 8)[0], r))
    return out


def _unit(v):
    n = math.sqrt(sum(x * x for x in v))
    return [x / n for x in v] if n > 0 else None


def _force(kind, r):
    """A force node's parameters: (dir, target m/s, rate 1/s, flat, z target or None, snap cm)."""
    f = lambda o: struct.unpack_from("<f", r, o)[0]
    if kind == 7:
        return [f(28), f(32), f(36)], f(24), f(20), False, None, 0.0
    if kind == 15:
        return [f(20), f(24), f(28)], f(16), f(12), False, None, 0.0
    if kind == 18:
        return [f(20), f(24), f(28)], f(16), f(12), True, f(32), f(36)
    o = 40 + 12 * TUBE_EXIT
    return [f(o), f(o + 4), f(o + 8)], f(76 + 4 * TUBE_EXIT), f(20), False, None, 0.0


def build(up, s, pinst, models, names, lines, unsupported, prov):
    """The behaviours chunk of world @p up (None when it has none): from the decoded SSF @p s, the PBD instances
    @p pinst and models @p models, the decoded race lines @p lines (race.decode_lines). Node types the port does not
    run go to @p unsupported with their counts; @p prov gets each behaviour's sources."""
    out, other = [], {}
    toggles = {}
    for n, ins in enumerate(pinst):
        if s["instances"][n] < 0:
            continue
        rec = s["records"][s["instances"][n]]
        if rec[5] == ssf.METHOD_NONE or not rec[3] & ssf.FLAG_TRIGGER:
            continue                # no collision or no hit report: its hit effect never runs
        sid = "tricky:%s.PBD:instance:%d" % (up, n)
        for e in _hit_effects(s, rec):
            for kind, r in _nodes(s, e):
                if kind in FORCE_NODES:
                    d, target, rate, flat, zt, snap = _force(kind, r)
                    d = _unit(d)
                    if d is None:
                        continue
                    centre, axes = _box(s, rec, ins, models, FORCE_MARGIN, 0.0)
                    if zt is not None:
                        centre, axes = _column(centre, axes, zt)
                    b = {"kind": "force", "centre": centre, "axes": axes, "dir": [_hex(x) for x in d],
                         "target": _hex(target * 100.0), "rate": _hex(rate), "flat": flat, "hold": kind == 15,
                         "z_target": _hex(zt) if zt is not None else None, "snap": _hex(snap),
                         "source": "tricky:%s.SSF:effect:%d" % (up, e), "instance": sid}
                    out.append(b)
                    prov.setdefault("behaviours", []).append({"id": sid, "src": {
                        "name": names.get(n, ""), "node": FORCE_NODES[kind], "effect": e}})
                else:
                    other[kind] = other.get(kind, 0) + 1
            for r in s["effects"][e]:
                if struct.unpack_from("<i", r)[0] != 7 or len(r) < 16:
                    continue
                tgt, te = struct.unpack_from("<ii", r, 8)
                if not (0 <= te < len(s["effects"]) and 0 <= tgt < len(pinst)):
                    continue
                if any(k == ANIM_OBJECT for k, _ in _nodes(s, te)) and re.search("door", names.get(tgt, ""), re.I):
                    centre, axes = _box(s, rec, ins, models, 0.0, THIN)
                    t = toggles.setdefault(tgt, {"triggers": [], "effect": te})
                    t["triggers"].append({"centre": centre, "axes": axes, "instance": sid})
    for tgt, t in sorted(toggles.items()):
        tid = "tricky:%s.PBD:instance:%d" % (up, tgt)
        out.append({"kind": "toggle", "actions": ["hide", "no_collision"], "instances": [tid],
                    "triggers": t["triggers"], "source": "tricky:%s.SSF:effect:%d" % (up, t["effect"])})
        prov.setdefault("behaviours", []).append({"id": tid, "src": {"name": names.get(tgt, ""), "node": "AnimObject",
                                                                     "triggers": len(t["triggers"])}})
    if any(e[0] == LAP_CODE for p in lines for e in p["events"]):
        src = "tricky:%s.AIP:track-event:%d" % (up, LAP_CODE)
        out.append({"kind": "lap_gate", "passes": LAP_PASSES, "source": src})
        unsupported[:] = [u for u in unsupported if u["source"] != src]
    for kind, c in sorted(other.items()):
        unsupported.append({"source": "tricky:%s.SSF:node:%d" % (up, kind),
                            "what": "%d hit effect node(s) of type %d: not run (TRICKY.md 13.1)" % (c, kind)})
    if not out:
        return None
    return {"behaviours": out}


def _column(centre, axes, z_target):
    """ZBoost's box extended up to its target height (world z): Tricky holds a rider it caught until it reaches the
    target; the port keeps no per-rider state for that and pushes any rider in the column below the target instead."""
    h = lambda x: struct.unpack("<f", struct.pack("<I", int(x, 16)))[0]
    c = [h(x) for x in centre]
    ax = [[h(x) for x in a] for a in axes]
    k = max(range(3), key=lambda i: abs(ax[i][2]))
    u = ax[k] if ax[k][2] > 0 else [-x for x in ax[k]]
    if u[2] <= 0 or c[2] + u[2] >= z_target:
        return centre, axes
    scale = (z_target - c[2] + u[2]) / (2 * u[2])
    u2 = [x * scale for x in u]
    c = [c[j] - u[j] + u2[j] for j in range(3)]
    ax[k] = u2
    return [_hex(x) for x in c], [[_hex(x) for x in a] for a in ax]
