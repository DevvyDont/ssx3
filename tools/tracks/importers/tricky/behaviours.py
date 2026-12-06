"""SSX Tricky's object behaviours that SSX 3 has no native form for -> the Track IR's behaviours chunk (IR schema 1.3;
notes/tracks/IR.md 13, TRICKY.md 13, COMPILER.md 11).

Sources, all on the user's disc, read only: the SSF's effect stream (an object's slot set, slot 1 = a rider's hit;
type-0 records construct a node whose word +8 is its type, type-7 records apply an effect to another instance), the
PBD's instances and models, the AIP's race lines. What each node does was read from the game's own code on the disc
and is described (not transcribed) in TRICKY.md 13.

- force: the boost nodes (Boost 7, LapBoost 15, ZBoost 18, TubeEndBoost 24; round R2E: TRICKY.md 13.2, 23). Each
  frame its velocity gains dir * (target - v . dir) * rate / 60 when that gap is positive (cm/s; the target is stored
  in m/s). Which riders a node acts on is Tricky's own test (`test`, IR 1.14): the game's sweep-and-prune pairs a
  rider whose body box (its joint spheres) overlaps the object's world box (`world_box`, the PBD instance's: the
  object's +204 / +216); LapBoost acts on those pairs alone (`bounds`), Boost, ZBoost and TubeEndBoost also need
  the rider's sphere to reach the object's collision: its box (`sphere_box`: `centre` / `axes`, the collision box
  through the instance matrix) or its mesh (`sphere_mesh`: `tris`, world space). ZBoost keeps a rider it caught
  until it reaches its target height (z_target), zeroing the horizontal motion, and within `snap` cm below the target
  moves it there. LapBoost (`lap`: the box's bottom, its centre and the object's x axis) and TubeEndBoost (`exits`:
  three directions and speeds) carry what their own rules read (round T5C; RECON_MEGAPLEX.md 1.2).
- toggle: a trigger object whose hit applies an AnimObject node (256) to a door ("door" in its editor name): the door
  is hidden and its collision is turned off (TRICKY.md 13.3). When the trigger's chain is a world script (IR 1.7,
  scripts.py) the door's own animation opens it and its collision follows the animated parts; the toggle then only
  keeps the door's reset volumes off while that animation runs (action `anim`, no trigger boxes; TRICKY.md 18.5).
- lap_gate: a race line holding Tricky's lap code 12 (Megaplex): the finish line counts on the 4th pass only (the
  game's own counter for that course: the start section and three laps). `marker_left`: the lap marker's distance
  left on its line (cm; Megaplex 3,612, 36 m before the finish), where the counter drops and the lap texts show.
- pickup (round T5F; notes/tracks/FREESTYLE.md 2): an object whose hit effect holds record 14, Tricky's trick-multiplier
  gem (0x11e660): `value` the multiplier (2, 3 or 5), `dead` when the chain then makes it dead (a State node of
  argument 2: hidden, no collision; the gems' chains: the pickup, two particle records, State 2). Its hit is
  Tricky's rider-versus-static-objects test (0x125088 -> 0x25b878; round R2G, TRICKY.md 25.3): the rider's body box
  overlaps the object's world box (`world_box`) and the rider's sphere reaches its collision box through a face
  (`test` sphere_box: `centre` / `axes`, the collision box through the instance matrix), as a force's (IR 1.17).
  Every gem on the disc is a box object; a pickup of another method keeps the box grown by PICKUP_MARGIN (the port's
  stand-in for the sphere, tested against the rider's position) and is listed as unsupported. In Showoff a rider in
  the air or on a rail (Tricky's states 1 / 3) raises the current trick's multiplier to the value (0x155cd0: SSX 3's
  cRider::flagEventTrickMultiplier does the same).
  Round R5 (IR 1.21; TRICKY.md 28): the speed and trick boosts are pickups too, `effect` speed_boost (record 17,
  0x11e910: the rider's speed power-up timer +308 = max(itself, value)) and trick_boost (record 18, 0x11e930: the
  trick power-up timer +312 = max(itself, value), +316 = 1); `value` is then the time in s (5 / 15, Aloha's 3 / 10).
  Their chains: the record, nine particle records, State 2. A gem's `effect` is trick_multiplier (absent before 1.21).
"""

import math
import re
import struct

import pbd
import race
import ssf

FORCE_NODES = {7: "Boost", 15: "LapBoost", 18: "ZBoost", 24: "TubeEndBoost"}
ANIM_OBJECT = 256           # the node an object's animation starts with (TRICKY.md 13.3)
LAP_CODE = 12               # the race-line event code of the lap marker (TRICKY.md 10.2, 13.4)
LAP_PASSES = 4              # the game's counter for a course with the lap marker: the start section + 3 laps
PICKUP_RECORD = 14          # an effect record: a pickup, f32 +8 its multiplier (0x11e660; TRICKY.md 18.1)
PICKUP_EFFECTS = {PICKUP_RECORD: "trick_multiplier", 17: "speed_boost", 18: "trick_boost"}   # f32 +8 the value:
                            # records 17 / 18 its time in s (0x11e910, 0x11e930; TRICKY.md 28)
STATE_NODE, STATE_DEAD = 5, 2   # a State node (+12 its argument): 2 makes the object dead (scripts.STATE_DEAD)
HIT_SLOT = 1                # a slot set's entry for a rider's hit
PICKUP_MARGIN = 150.0       # cm added to the box of a pickup that is not a box object (none on the disc): tested
                            # against the rider's position, the stand-in for Tricky's sphere (IR before 1.17)
FORCE_TESTS = {ssf.METHOD_MESH: "sphere_mesh", ssf.METHOD_BOX: "sphere_box"}   # by the object's collision method
THIN = 150.0                # cm: the least half extent of a trigger (as race.THIN)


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


def _spin_part(ins, models):
    """A box object's animated part (Tricky's per-object test 0x25bf48, round T5F6): the model object holding its
    geometry, when it is the only one and its animation (object word +0x10) turns it. While the object's node is an
    animation (node type bit 8: AnimObject 256), Tricky tests the rider's sphere against that object's LOD box in the
    object's live matrix (the part matrices 0x1998d0) and pairs the rider with a cube around the instance's position
    (0x25b878: the instance box's lowest and highest offsets on every axis), as the part may turn anywhere in it.
    @return (object index, its LOD box lo + hi in its own frame, the cube lo + hi in world cm) or None"""
    if not 0 <= ins["model"] < len(models):
        return None
    m = models[ins["model"]]
    geo = [k for k, ob in enumerate(m["objects"]) if ob["lods"][0]]
    if len(geo) != 1 or not m["objects"][geo[0]]["w_10"]:
        return None
    k = geo[0]
    box = m["lods"][m["table"] + pbd.OBJECT.size * k + m["objects"][k]["lods"][0]]["box"]
    t, b = ins["matrix"][12:15], ins["box"]
    lo = min(b[i] - t[i] for i in range(3))
    hi = max(b[3 + i] - t[i] for i in range(3))
    return k, list(box[0:6]), [t[i] + lo for i in range(3)] + [t[i] + hi for i in range(3)]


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


def _pickup(s, e):
    """Effect @p e's pickup: (its value, whether a State node then makes the object dead, its effect: PICKUP_EFFECTS),
    or None. The first pickup record counts (no chain on the disc holds two)."""
    recs = s["effects"][e]
    vals = [(struct.unpack_from("<f", r, 8)[0], PICKUP_EFFECTS[struct.unpack_from("<i", r)[0]]) for r in recs
            if struct.unpack_from("<i", r)[0] in PICKUP_EFFECTS and len(r) >= 12]
    if not vals:
        return None
    dead = any(k == STATE_NODE and len(r) >= 16 and struct.unpack_from("<i", r, 12)[0] == STATE_DEAD
               for k, r in _nodes(s, e))
    return vals[0][0], dead, vals[0][1]


def _unit(v):
    n = math.sqrt(sum(x * x for x in v))
    return [x / n for x in v] if n > 0 else None


def _force(kind, r):
    """A force node's parameters: (dir, target m/s, rate 1/s, flat, z target or None, snap cm). TubeEndBoost's are its
    exit 0's (the exits themselves: _exits)."""
    f = lambda o: struct.unpack_from("<f", r, o)[0]
    if kind == 7:
        return [f(28), f(32), f(36)], f(24), f(20), False, None, 0.0
    if kind == 15:
        return [f(20), f(24), f(28)], f(16), f(12), False, None, 0.0
    if kind == 18:
        return [f(20), f(24), f(28)], f(16), f(12), True, f(32), f(36)
    return [f(40), f(44), f(48)], f(76), f(20), False, None, 0.0


def _exits(r):
    """TubeEndBoost's three exits (record +40: 3 x f32[3] directions, +76: 3 x f32 speeds in m/s; 0x1418a8 normalises
    the direction it takes): [{dir (unit, hex), speed (cm/s, hex)}], or None when a direction is zero."""
    f = lambda o: struct.unpack_from("<f", r, o)[0]
    out = []
    for e in range(3):
        d = _unit([f(40 + 12 * e), f(44 + 12 * e), f(48 + 12 * e)])
        if d is None:
            return None
        out.append({"dir": [_hex(x) for x in d], "speed": _hex(f(76 + 4 * e) * 100.0)})
    return out


def _lap(ins):
    """LapBoost's own frame (0x140b90 reads the object's world box, node +40 -> +204 .. +224, and its instance matrix's
    first row): the box's bottom (world z, cm), its centre's x / y, and the matrix's x axis in the horizontal plane
    (unit), whose side of the centre picks exits 1 / 2. The PBD instance's world box stands for the object's [I]."""
    b, m = ins["box"], ins["matrix"]
    side = _unit([m[0], m[1], 0.0]) or [1.0, 0.0, 0.0]
    return {"bottom": _hex(b[2]), "centre": [_hex((b[0] + b[3]) / 2), _hex((b[1] + b[4]) / 2)],
            "side": [_hex(side[0]), _hex(side[1])]}


def build(up, s, pinst, models, names, lines, unsupported, prov, scripted=None, cracked=None):
    """The behaviours chunk of world @p up (None when it has none): from the decoded SSF @p s, the PBD instances
    @p pinst and models @p models, the decoded race lines @p lines (race.decode_lines). Node types the port does not
    run go to @p unsupported with their counts; @p prov gets each behaviour's sources. @p scripted: {Tricky trigger:
    the animated targets of its hit chain} for the chains emitted as world scripts (scripts.build), whose nodes are
    not counted here and whose doors take an `anim` toggle. @p cracked: the Cracked behaviours of the emitted hit
    chains (scripts.build; IR 1.9), added as they are."""
    scripted = scripted or {}
    out, other = list(cracked or []), {}
    toggles = {}
    for n, ins in enumerate(pinst):
        if s["instances"][n] < 0:
            continue
        rec = s["records"][s["instances"][n]]
        if rec[5] == ssf.METHOD_NONE or not rec[3] & ssf.FLAG_TRIGGER:
            continue                # no collision or no hit report: its hit effect never runs
        sid = "tricky:%s.PBD:instance:%d" % (up, n)
        for e in _hit_effects(s, rec):
            pick = _pickup(s, e)
            if pick is not None and n not in scripted:
                box = rec[5] == ssf.METHOD_BOX
                centre, axes = _box(s, rec, ins, models, 0.0 if box else PICKUP_MARGIN, 0.0)
                p = {"kind": "pickup", "value": _hex(pick[0]), "dead": pick[1], "centre": centre, "axes": axes,
                     "source": "tricky:%s.SSF:effect:%d" % (up, e), "instance": sid}
                if pick[2] != "trick_multiplier":
                    p["effect"] = pick[2]       # IR 1.21: a speed or trick boost (a gem's stays implicit)
                if box:     # Tricky's test (IR 1.17): the world boxes overlap, the sphere reaches the box's face
                    p.update({"test": FORCE_TESTS[rec[5]], "world_box": [_hex(x) for x in ins["box"][0:6]]})
                    spin = _spin_part(ins, models)
                    if spin is not None:    # IR 1.24: the box turns with its animated part (a gem's spin)
                        p.update({"part": spin[0], "part_box": [_hex(x) for x in spin[1]],
                                  "spin_box": [_hex(x) for x in spin[2]]})
                else:
                    unsupported.append({"source": sid, "what": "a pickup of collision method %d: its box grown by "
                                        "%.0f cm against the rider's position (TRICKY.md 25.3)" % (rec[5],
                                                                                                PICKUP_MARGIN)})
                out.append(p)
                prov.setdefault("behaviours", []).append({"id": sid, "src": {
                    "name": names.get(n, ""), "node": "pickup" if pick[2] == "trick_multiplier" else pick[2],
                    "effect": e}})
            for kind, r in _nodes(s, e):
                if n in scripted and kind not in FORCE_NODES:
                    continue
                if pick is not None and kind == STATE_NODE and pick[1]:
                    continue            # the pickup's own end (`dead`)
                if kind in FORCE_NODES:
                    d, target, rate, flat, zt, snap = _force(kind, r)
                    d = _unit(d)
                    if d is None:
                        continue
                    test = "bounds" if kind == 15 else FORCE_TESTS.get(rec[5])
                    if test is None:
                        other[kind] = other.get(kind, 0) + 1    # a sphere body: no force object has one (0x257af8)
                        continue
                    centre, axes = _box(s, rec, ins, models, 0.0, 0.0)
                    b = {"kind": "force", "centre": centre, "axes": axes, "dir": [_hex(x) for x in d],
                         "target": _hex(target * 100.0), "rate": _hex(rate), "flat": flat,
                         "lap": _lap(ins) if kind == 15 else None, "exits": _exits(r) if kind == 24 else None,
                         "z_target": _hex(zt) if zt is not None else None, "snap": _hex(snap), "test": test,
                         "world_box": [_hex(x) for x in ins["box"][0:6]],
                         "source": "tricky:%s.SSF:effect:%d" % (up, e), "instance": sid}
                    if test == "sphere_mesh":
                        b["tris"] = race.mesh_tris(s["meshes"][rec[6]], ins["matrix"])
                    if kind == 24 and b["exits"] is None:
                        continue
                    out.append(b)
                    prov.setdefault("behaviours", []).append({"id": sid, "src": {
                        "name": names.get(n, ""), "node": FORCE_NODES[kind], "effect": e, "test": test}})
                else:
                    other[kind] = other.get(kind, 0) + 1
            for r in s["effects"][e]:
                if struct.unpack_from("<i", r)[0] != 7 or len(r) < 16:
                    continue
                tgt, te = struct.unpack_from("<ii", r, 8)
                if not (0 <= te < len(s["effects"]) and 0 <= tgt < len(pinst)):
                    continue
                if any(k == ANIM_OBJECT for k, _ in _nodes(s, te)) and re.search("door", names.get(tgt, ""), re.I):
                    t = toggles.setdefault(tgt, {"triggers": [], "effect": te, "anim": False})
                    if tgt in scripted.get(n, ()):
                        t["anim"] = True        # the script plays the door; the toggle keeps its reset volumes
                        continue
                    centre, axes = _box(s, rec, ins, models, 0.0, THIN)
                    t["triggers"].append({"centre": centre, "axes": axes, "instance": sid})
    for tgt, t in sorted(toggles.items()):
        tid = "tricky:%s.PBD:instance:%d" % (up, tgt)
        acts = ["anim"] if t["anim"] else ["hide", "no_collision"]
        out.append({"kind": "toggle", "actions": acts, "instances": [tid],
                    "triggers": [] if t["anim"] else t["triggers"],
                    "source": "tricky:%s.SSF:effect:%d" % (up, t["effect"])})
        prov.setdefault("behaviours", []).append({"id": tid, "src": {"name": names.get(tgt, ""), "node": "AnimObject",
                                                                     "triggers": len(t["triggers"])}})
    marks = [_line_left(p) - struct.unpack("<f", struct.pack("<I", e[2]))[0] for p in lines for e in p["events"]
             if e[0] == LAP_CODE]
    if marks:
        src = "tricky:%s.AIP:track-event:%d" % (up, LAP_CODE)
        out.append({"kind": "lap_gate", "passes": LAP_PASSES, "marker_left": _hex(min(marks)), "source": src})
        unsupported[:] = [u for u in unsupported if u["source"] != src]
    for kind, c in sorted(other.items()):
        unsupported.append({"source": "tricky:%s.SSF:node:%d" % (up, kind),
                            "what": "%d hit effect node(s) of type %d: not run (TRICKY.md 13.1)" % (c, kind)})
    if not out:
        return None
    return {"behaviours": out}


def _line_left(p):
    """A decoded race line's distance left at its start (cm): its first extra (as race.build reads it)."""
    return struct.unpack("<f", p["extras"][0][1])[0]

