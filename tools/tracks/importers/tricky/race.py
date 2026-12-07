"""SSX Tricky's race data -> the Track IR's race chunk (IR schema 1.2; notes/tracks/TRICKY.md 10, IR.md 12).

Sources, all on the user's disc, read only:
- the AIP's group A, the AI paths, and group B, the race lines. Both use SSX 3's own serialized path (cPath::initPath:
  extras (id, size, data), node and event counts, the start, the box, the nodes (a unit x / y direction, the rise per
  cm, a horizontal length), the events (code, argument, start / end distance)). Group B's header is (1, the byte size
  after these two words, the path count, 0).
- the SSF's reset effect (effect record type 13, reached from an object's slot set): the objects that reset a rider.
- Showoff's path file, <world>.sop (round T5F; notes/tracks/FREESTYLE.md): the same format; Tricky loads it in place of
  the AIP in Showoff (0x25F0B4). Its race lines' time gates (code 11) become SSX 3's path checkpoints (time_gates).

The event codes are Tricky's own. Each is mapped by MAP_AI / MAP_TRACK below; a code with no entry goes to the
`unsupported` list with its count, never into the IR. The evidence for each row is in TRICKY.md 10.2.
"""
import math
import struct
from collections import Counter

import ir as I
import paths as P
import pbd
import ssf

# Tricky AI path event code -> SSX 3 event (IR name), status, and the argument's conversion (None: as is). Evidence:
# TRICKY.md 10.2 (argument ranges, spans, the path's height over the terrain in each zone) and 11 (round T4A: what SSX
# 3's AI reads from each event's argument, and the measured races).
JUMP_SPEED_SHIFT = 2        # Tricky 100's argument: km/h from bit 2 up, bits 1-0 two trick flags (0x1392a8, R4)
JUMP_TRICK_BITS = 3         # bits 1-0: Tricky's setupPrewindState (0x139d58) takes them as SSX 3's takes isSpin, isFlip


def _jump_arg(arg):
    """Tricky 100's argument -> SSX 3's jump word. Tricky's checkForJumpEvent (0x1392a8) reads km/h = argument >> 2
    (x 27.78 to cm/s) and passes bits 1 and 0 to its prewind setup (0x139d58: the chance of a trick off the jump),
    in the order SSX 3's cComputer::checkForJumpEvent passes its bits 1 (isSpin) and 0 (isFlip) to setupPrewindState.
    SSX 3's word: the speed from bit 4 up, bits 3-2 toPipe / toRail (Tricky has none: clear), bits 1-0 as Tricky's."""
    return ((arg >> JUMP_SPEED_SHIFT) << 4) | (arg & JUMP_TRICK_BITS)


MAP_AI = {-1: ("null", "verified: the same null code, argument 0, as SSX 3's -1", None),
          300: ("fork", "verified: argument 0, a point (span 0), as SSX 3's 300", None),
          101: ("speed_zone", "provisional: arguments 43-120 (SSX 3's speed zones 60-160, km/h), on the ground", None),
          100: ("jump", "verified: Tricky's checkForJumpEvent (0x1392a8) reads km/h from bit 2 up and two trick "
                "flags (bits 1-0); converted to SSX 3's jump word", _jump_arg),
          105: ("reset_zone_end", "provisional: argument 0, the path 50-100 m above the terrain (a gap): a reset "
                "inside the span lands at its end (cAIPath_getResetPos); round T4A, it was a jump", None)}
# Tricky race-line (track path) event code -> SSX 3 event.
MAP_TRACK = {9: ("finish", "verified: at distance left 0 at the end of the main chain", None),
             300: ("fork", "verified: as in the AI paths", None)}
# Round T5F: Tricky's race-line code 11 (its handler's 12: 0x11a348 -> 0x11e6f8) is a time gate in Showoff: a rider not
# yet finished adds the argument (seconds) to the clock (TRICKY.md, FREESTYLE.md 1). SSX 3's slopestyle has the same
# rule in its path checkpoints (cRider_checkTrackPathEvents -> cRiderMetrix::evCheckpoint ->
# cGMBigAirHandler::riderCheckpointHit: the time limit grows by the bonus), so the gates become checkpoints. In a race
# (Tricky's modes 2 / 4) the code does something else (0x11f118) and the AIP's gates stay unmapped.
TIME_GATE = 11
GATE_SPAN = 500.0           # cm: gates of parallel race lines whose distances left lie this close are one gate
RESET_EFFECT = 13           # the SSF effect record type every reset object carries (TRICKY.md 9.3, 10.3)
SOLID_MARGIN = 100.0        # cm added to a solid reset object's half extents: contact, not inside (sphere bodies)
THIN = 150.0                # cm: the least half extent of a trigger (sphere bodies); the start filter's reach
# Round T5F15 (TRICKY.md 42): Tricky's own test for a reset object of method 1 (mesh) or 2 (box). Each rider update its
# static-object query (0x125088 -> 0x25b878 -> 0x25bf48) tests the rider's body against the object's parts, each in
# its model node's frame: a mesh part's triangles one- or two-sided by the node's LOD 0 word +28 bit 0 (0x25c4e4), a
# box part as that LOD's box (lo +4, hi +16; 0x25c420). The rider-side rule (which spheres) is pc/tracks/race.cpp's.
SIDED_TWO = 1               # LOD 0 +28: bit 0 set = the part's triangles are two-sided (vtable +48: 0x237d50)


# Dead-end AI paths (round T5B; TRICKY.md 14.3): SSX 3's rules for a computer at its path's end. Within END_MARGIN of
# the end it looks for another path (cRider::updateAIPath, checkAIPathSwitch: a candidate needs more than END_MARGIN
# left past its nearest point to the probe, LOOK_AHEAD past the rider); a computer scores only paths within REACH of
# that probe (cComputer::scorePath); and one more than 10 m off its path for 223 ticks is reset to it
# (cComputer::checkForReset). A path with no next path that ends before the finish therefore sends its computers
# back to its end, again and again (the Trick Tutorial: its six paths end 41-52 m short of the line).
LOOK_AHEAD = 796.0          # cm: the computer's aim point ahead along its path (cRider::calculateAheadDist)
END_MARGIN = 200.0          # cm: checkAIPathSwitch's window at a path's end
REACH = 5000.0              # cm: the farthest path cComputer::scorePath accepts from the probe
RUN_OUT = LOOK_AHEAD + END_MARGIN   # cm past the finish: the aim point and the switch window stay on the path through
                                    # the line


class RaceError(ValueError):
    pass


def split_extras(params):
    """Group A's seven words: (2, 100, 4, weight, 101, 4, reset)."""
    if len(params) != 7 or params[0] != 2 or params[1:3] != (100, 4) or params[4:6] != (101, 4):
        raise RaceError("an AI path's extras are not (100, 101): %s" % (params,))
    return params[3], params[6]


def _bits(x):
    return struct.unpack("<I", struct.pack("<f", x))[0]


def decode_lines(group_b):
    """Group B: (1, size, count, 0), then count serialized paths; re-encodes byte for byte."""
    r = P.Reader(bytes(group_b))
    head = r.words(4)
    if head[0] != 1 or head[1] != len(group_b) - 8 or head[3] != 0:
        raise RaceError("group B's header %s" % head)
    lines = [P.decode_path(r) for _ in range(head[2])]
    if r.o != len(group_b):
        raise RaceError("group B: %d bytes after its paths" % (len(group_b) - r.o))
    if struct.pack("<4I", *head) + b"".join(P.encode_path(p) for p in lines) != bytes(group_b):
        raise RaceError("group B does not re-encode")
    return lines


def _events(evs, table, src, dropped):
    out = []
    for code, arg, a, b in evs:
        if code not in table:
            dropped[(src, code)] += 1
            continue
        conv = table[code][2]
        out.append([table[code][0], conv(arg) if conv else arg, "%08x" % a, "%08x" % b])
    return out


def build(up, a, s, pinst, names, starts, unsupported, prov, member="AIP", models=None):
    """The race chunk for world @p up: from the decoded AIP @p a (aip.decode), SSF @p s, PBD instances @p pinst.
    Sets each start's ai_path / track_path (lanes: group A's start list; the track path whose start is nearest).
    Appends the unmapped event codes to @p unsupported; @p prov gets the provenance ids of the paths and volumes.
    @p member: the path file's kind in the ids ("AIP", or "SOP" for Showoff's: round T5F). @p models: the PBD's
    models (pbd.models): reset objects of method 1 / 2 get Tricky's sphere tests (round T5F15); None: the position
    test."""
    dropped = Counter()
    ai = []
    for k, p in enumerate(a["paths"]):
        weight, reset = split_extras(p["params"])
        ai.append({"start": ["%08x" % _bits(x) for x in p["start"]],
                   "nodes": [["%08x" % _bits(x) for x in n] for n in p["points"]],
                   "events": _events([(e[0], e[1], _bits(e[2]), _bits(e[3])) for e in p["events"]], MAP_AI, "ai",
                                     dropped),
                   "reset": reset, "weight": weight})
        prov.setdefault("race_ai_paths", []).append({"id": "tricky:%s.%s:path:%d" % (up, member, k)})
    track = []
    for k, p in enumerate(decode_lines(a["group_b"])):
        if [c for c, _ in p["extras"]] != [P.X_TRACK_BASE] or len(p["extras"][0][1]) != 4:
            raise RaceError("race line %d: extras %s" % (k, [c for c, _ in p["extras"]]))
        track.append({"start": ["%08x" % x for x in p["start"]], "nodes": [["%08x" % x for x in n] for n in p["nodes"]],
                      "events": _events(p["events"], MAP_TRACK, "track", dropped),
                      "distance_left": "%08x" % struct.unpack("<I", p["extras"][0][1])[0]})
        prov.setdefault("race_track_paths", []).append({"id": "tricky:%s.%s:line:%d" % (up, member, k)})
    for (where, code), n in sorted(dropped.items()):
        unsupported.append({"source": "tricky:%s.%s:%s-event:%d" % (up, member, where, code),
                            "what": "%d %s path event(s) of Tricky code %d: no SSX 3 mapping (TRICKY.md 10.2)" % (
                                n, "AI" if where == "ai" else "race-line", code)})
    lane_paths = a["starts"]
    for st in starts:
        lane = st["index"] if st["kind"] == "lane" else 0
        st["ai_path"] = lane_paths[lane]
        best = None
        for k, t in enumerate(track):
            d = sum((I.hexf(x) - y) ** 2 for x, y in zip(t["start"], st["pos"]))
            if best is None or d < best[0]:
                best = (d, k)
        st["track_path"] = best[1]
    extend_dead_ends(up, ai, track, prov, unsupported)
    volumes = reset_volumes(up, s, pinst, names, prov, unsupported, models)
    # a reset volume holding a start position is not a fall-out zone: the riders start in it (Snowdream's
    # Mdl_Trigger_ResetStart around the gate reset every rider every 41 ticks until it left; round T6A)
    held = [k for k, v in enumerate(volumes) if any(_inside(v, st["pos"]) for st in starts)]
    for k in held:
        unsupported.append({"source": volumes[k]["source"], "what": "a reset trigger around the start positions: "
                            "left out (a rider starts in it; its Tricky rule, likely riding back to the gate, is T5)"})
    keep = [k for k in range(len(volumes)) if k not in held]
    prov["race_reset_volumes"] = [prov["race_reset_volumes"][k] for k in keep] if held else \
        prov.get("race_reset_volumes", [])
    volumes = [volumes[k] for k in keep]
    return {"ai_paths": ai, "track_paths": track, "checkpoints": [], "reset_volumes": volumes, "rules": {"laps": 1}}


def time_gates(lines):
    """Showoff's time gates (TIME_GATE) on race lines @p lines (decode_lines) as SSX 3's checkpoints, in the game's
    order (the distance left falling): ([{distance_left (hex f32), time_bonus (s)}], [the gates whose lines' bonuses
    differ: (distance left, the bonuses)]). A gate is an event at a distance left of its line's base minus its
    position; the gates of parallel lines within GATE_SPAN are one checkpoint, at their greatest distance left (the
    first of them a rider reaches), with the largest bonus: SSX 3's checkpoints are per distance, not per line
    (Megaplex: 150 s on line 0, 120 s on lines 2 and 4, alternative routes from the tube's top)."""
    gates = []
    for k, p in enumerate(lines):
        base = _line_left(p)
        for code, arg, x, _ in p["events"]:
            if code == TIME_GATE and arg > 0:
                gates.append((base - struct.unpack("<f", struct.pack("<I", x))[0], arg, k))
    gates.sort(key=lambda g: -g[0])
    groups = []
    for g in gates:
        if groups and groups[-1][-1][0] - g[0] <= GATE_SPAN:
            groups[-1].append(g)
        else:
            groups.append([g])
    out, mixed = [], []
    for grp in groups:
        top = max(g[0] for g in grp)
        out.append({"distance_left": "%08x" % _bits(top), "time_bonus": max(g[1] for g in grp)})
        if len(set(g[1] for g in grp)) > 1:
            mixed.append((top, sorted(set(g[1] for g in grp), reverse=True)))
    return out, mixed


def _line_left(p):
    """A race line's distance left at its start (its extra 0: cTrackPath's base distance), cm."""
    return struct.unpack("<f", p["extras"][0][1])[0]


def _verts(p):
    """A path's vertices (cm) from its IR form: the start, then each node's dir * horizontal length (the rise per cm
    for z), in float32 as the game's walk sums them (paths.vertices)."""
    return P.vertices({"start": [P.unhex(x) for x in p["start"]],
                       "nodes": [[P.unhex(x) for x in n] for n in p["nodes"]]})


def _nearest_xy(vs, q):
    """(the horizontal distance from @p q to the polyline @p vs, the arc length there, the polyline's length, the
    point, the segment index)."""
    best, acc = None, 0.0
    for i in range(len(vs) - 1):
        a, b = vs[i], vs[i + 1]
        dx, dy = b[0] - a[0], b[1] - a[1]
        ln2 = dx * dx + dy * dy
        u = 0.0 if ln2 == 0 else max(0.0, min(1.0, ((q[0] - a[0]) * dx + (q[1] - a[1]) * dy) / ln2))
        pt = [a[k] + (b[k] - a[k]) * u for k in range(3)]
        d = math.hypot(q[0] - pt[0], q[1] - pt[1])
        if best is None or d < best[0]:
            best = (d, acc + u * math.sqrt(ln2), pt, i)
        acc += math.sqrt(ln2)
    return best[0], best[1], acc, best[2], best[3]


def _node(a, b):
    """The IR node from vertex @p a to @p b: the unit horizontal direction, the rise per cm, the horizontal length."""
    ln = math.hypot(b[0] - a[0], b[1] - a[1])
    return ["%08x" % _bits(x) for x in ((b[0] - a[0]) / ln, (b[1] - a[1]) / ln, (b[2] - a[2]) / ln, ln)]


def extend_dead_ends(up, ai, track, prov, unsupported, source="tricky:%s.AIP:path:%d"):
    """Extends each AI path in @p ai that is a dead end by SSX 3's rules (above) and ends before the finish, along the
    race line it ends by, at its own offset from that line, to RUN_OUT past the finish (the race line's own
    vertices, then straight on along its last direction). A dead end more than REACH off every race line (a side path)
    is left alone, to @p unsupported (as @p source % (up, path)). The race lines and the other paths are not changed."""
    race = {"track_paths": track}
    tverts = [_verts(t) for t in track]
    left0 = [I.hexf(t["distance_left"]) for t in track]
    averts = [_verts(p) for p in ai]
    for k, p in enumerate(ai):
        vs = averts[k]
        if len(vs) < 2:
            continue
        e = vs[-1]
        last = [I.hexf(x) for x in p["nodes"][-1]]
        probe = (e[0] + last[0] * LOOK_AHEAD, e[1] + last[1] * LOOK_AHEAD)
        if any(_nearest_xy(averts[j], probe)[0] <= REACH and
               _nearest_xy(averts[j], probe)[2] - _nearest_xy(averts[j], probe)[1] > END_MARGIN
               for j in range(len(ai)) if j != k and len(averts[j]) > 1):
            continue                # a next path: SSX 3's switch takes it
        off, t = min((_nearest_xy(tv, e)[0], n) for n, tv in enumerate(tverts) if len(tv) > 1)
        _, s, _, pt, seg = _nearest_xy(tverts[t], e)
        left = left0[t] - s
        if left <= 0.0:
            continue                # past the finish already
        if off > REACH:
            unsupported.append({"source": source % (up, k), "what": "an AI path with no next path "
                                "ends %.0f m before the finish, %.0f m off the race line: not extended (TRICKY.md "
                                "14.3)" % (left / 100.0, off / 100.0)})
            continue
        # the side offset at the junction, kept along the race line (its left normal), and the height offset
        a, b = tverts[t][seg], tverts[t][seg + 1]
        dl = math.hypot(b[0] - a[0], b[1] - a[1]) or 1.0
        side = ((e[0] - pt[0]) * -(b[1] - a[1]) + (e[1] - pt[1]) * (b[0] - a[0])) / dl
        dz = e[2] - pt[2]
        chain = P.main_chain(race, t)
        pts, cur = [], e
        for n in chain:
            tv = tverts[n]
            acc = 0.0
            for i in range(1, len(tv)):
                acc += math.hypot(tv[i][0] - tv[i - 1][0], tv[i][1] - tv[i - 1][1])
                lf = left0[n] - acc
                if n == t and acc <= s + 1.0:
                    continue        # behind the path's end
                ux, uy = tv[i][0] - tv[i - 1][0], tv[i][1] - tv[i - 1][1]
                ul = math.hypot(ux, uy) or 1.0
                q = [tv[i][0] - uy / ul * side, tv[i][1] + ux / ul * side, tv[i][2] + dz]
                if lf < -RUN_OUT:   # the last stretch: only up to RUN_OUT past the finish
                    back = -RUN_OUT - lf
                    q = [q[0] - ux / ul * back, q[1] - uy / ul * back,
                         q[2] - (tv[i][2] - tv[i - 1][2]) / ul * back]
                if math.hypot(q[0] - cur[0], q[1] - cur[1]) >= 1.0:
                    pts.append((q, lf))
                    cur = q
                if lf <= -RUN_OUT:
                    break
            else:
                continue
            break
        end_left = pts[-1][1] if pts else left
        if end_left > -RUN_OUT:     # the race line stops short of RUN_OUT past the finish: straight on
            tv = tverts[chain[-1]]
            ux, uy = tv[-1][0] - tv[-2][0], tv[-1][1] - tv[-2][1]
            ul = math.hypot(ux, uy) or 1.0
            rise = (tv[-1][2] - tv[-2][2]) / ul
            more = end_left + RUN_OUT
            q = [cur[0] + ux / ul * more, cur[1] + uy / ul * more, cur[2] + rise * more]
            pts.append((q, -RUN_OUT))
            cur = q
        prev = e
        for q, _ in pts:
            p["nodes"].append(_node(prev, q))
            prev = q
        added = sum(I.hexf(n[3]) for n in p["nodes"][len(vs) - 1:])
        prov["race_ai_paths"][k]["src"] = {"extended_cm": int(round(added)), "reason": "no next path, %.0f m before "
                                           "the finish (TRICKY.md 14.3)" % (left / 100.0)}


def _inside(v, p):
    """Whether point @p p (cm) lies in the oriented box @p v (reset_volumes' form) and, for a mesh volume, within its
    reach of one of its triangles (pc/tracks/race.cpp's test). A volume with Tricky's sphere test (round T5F15): the
    point within THIN of one of its triangles, or in its `obox` grown by THIN (the start filter's reach, as before)."""
    if v.get("test") == "sphere_mesh":
        return any(_tri_dist2(p, [I.hexf(x) for x in t]) <= THIN * THIN for t in v["tris"])
    if v.get("test") == "sphere_box":
        ob = v["obox"]
        d = [p[j] - I.hexf(ob["centre"][j]) for j in range(3)]
        return all(abs(sum(d[j] * I.hexf(ax[j]) for j in range(3))) <= I.hexf(h) + THIN
                   for ax, h in zip(ob["axes"], ob["half"]))
    c = [I.hexf(x) for x in v["centre"]]
    d = [p[j] - c[j] for j in range(3)]
    for ax in v["axes"]:
        a = [I.hexf(x) for x in ax]
        ln2 = sum(x * x for x in a)
        if ln2 == 0 or abs(sum(d[j] * a[j] for j in range(3))) > ln2:
            return False
    if "tris" not in v:
        return True
    r2 = I.hexf(v["reach"]) ** 2
    return any(_tri_dist2(p, [I.hexf(x) for x in t]) <= r2 for t in v["tris"])


def _tri_dist2(p, t):
    """The squared distance from point @p p to triangle @p t (9 floats): the closest point by its Voronoi region."""
    sub = lambda u, w: [u[0] - w[0], u[1] - w[1], u[2] - w[2]]
    dot = lambda u, w: u[0] * w[0] + u[1] * w[1] + u[2] * w[2]
    a, b, c = t[0:3], t[3:6], t[6:9]
    ab, ac, ap = sub(b, a), sub(c, a), sub(p, a)
    d1, d2 = dot(ab, ap), dot(ac, ap)
    if d1 <= 0 and d2 <= 0:
        q = a
    else:
        bp = sub(p, b)
        d3, d4 = dot(ab, bp), dot(ac, bp)
        cp = sub(p, c)
        d5, d6 = dot(ab, cp), dot(ac, cp)
        vc, vb, va = d1 * d4 - d3 * d2, d5 * d2 - d1 * d6, d3 * d6 - d5 * d4
        if d3 >= 0 and d4 <= d3:
            q = b
        elif d6 >= 0 and d5 <= d6:
            q = c
        elif vc <= 0 and d1 >= 0 and d3 <= 0:
            k = d1 / (d1 - d3)
            q = [a[j] + k * ab[j] for j in range(3)]
        elif vb <= 0 and d2 >= 0 and d6 <= 0:
            k = d2 / (d2 - d6)
            q = [a[j] + k * ac[j] for j in range(3)]
        elif va <= 0 and d4 - d3 >= 0 and d5 - d6 >= 0:
            k = (d4 - d3) / ((d4 - d3) + (d5 - d6))
            q = [b[j] + k * (c[j] - b[j]) for j in range(3)]
        else:
            den = va + vb + vc
            if den == 0:
                return min(dot(sub(p, x), sub(p, x)) for x in (a, b, c))
            v_, w_ = vb / den, vc / den
            q = [a[j] + ab[j] * v_ + ac[j] * w_ for j in range(3)]
    e = sub(p, q)
    return dot(e, e)


def _has_reset(s, rec):
    slot = rec[7]
    if slot == 0xFFFF or slot >= len(s["slots"]):
        return False
    for e in s["slots"][slot]:
        if e >= 0 and any(struct.unpack_from("<i", r)[0] == RESET_EFFECT for r in s["effects"][e]):
            return True
    return False


ANIM_NODES = (20, 256)      # MeshAnim, AnimObject: an object animated from the world's start (TRICKY.md 13.1)


def _animated(s, rec):
    """Whether the object's start entry (slot 0) runs an animation node: it moves the whole race."""
    slot = rec[7]
    if slot == 0xFFFF or slot >= len(s["slots"]) or not s["slots"][slot] or s["slots"][slot][0] < 0:
        return False
    return any(struct.unpack_from("<i", r)[0] == 0 and struct.unpack_from("<i", r, 8)[0] in ANIM_NODES
               for r in s["effects"][s["slots"][slot][0]])


def _world_tris(pieces, m):
    """The triangles of collision model @p pieces (its mesh pieces) through instance matrix @p m, world space."""
    rows = [m[0:3], m[4:7], m[8:11]]
    world = lambda v: [m[12 + j] + sum(v[i] * rows[i][j] for i in range(3)) for j in range(3)]
    tris = []
    for mesh in pieces:
        vs = [world(v) for v in mesh["verts"]]
        tris += [vs[a] + vs[b] + vs[c] for a, b, c in mesh["faces"]]
    return tris


def mesh_tris(pieces, m):
    """A mesh force's `tris` (behaviours.py, IR 1.14): _world_tris as 9 hex floats each."""
    return [["%08x" % _bits(x) for x in t] for t in _world_tris(pieces, m)]


def _mesh_volume(up, n, pieces, m, reach):
    """A mesh reset volume: the triangles of collision model @p pieces (its mesh pieces) through instance matrix @p m,
    world space, and the broad-phase box on the matrix's axes (the triangles' extent grown by @p reach)."""
    rows = [m[0:3], m[4:7], m[8:11]]
    tris = _world_tris(pieces, m)
    units = []
    for i in range(3):
        norm = math.sqrt(sum(x * x for x in rows[i])) or 1.0
        units.append([x / norm for x in rows[i]])
    centre, axes = [0.0, 0.0, 0.0], []
    for u in units:
        d = [sum(t[3 * k + j] * u[j] for j in range(3)) for t in tris for k in range(3)]
        lo, hi = min(d), max(d)
        centre = [centre[j] + u[j] * (lo + hi) / 2 for j in range(3)]
        axes.append(["%08x" % _bits(u[j] * ((hi - lo) / 2 + reach)) for j in range(3)])
    return {"centre": ["%08x" % _bits(x) for x in centre], "axes": axes, "delay": "00000000",
            "tris": [["%08x" % _bits(x) for x in t] for t in tris], "reach": "%08x" % _bits(reach),
            "source": "tricky:%s.PBD:instance:%d" % (up, n)}


def _mul(a, b):
    """4 x 4 row-major product a b (Tricky's row vectors: a point times a, then b)."""
    return [sum(a[4 * r + k] * b[4 * k + c] for k in range(4)) for r in range(4) for c in range(4)]


def node_frames(model, m):
    """The world matrix of each object of PBD model @p model that has a LOD 0, in object order, with that LOD:
    [(matrix, lod)]. An object's matrix is its own (identity when it has none) times its parent's, times the instance
    matrix @p m: the frame Tricky's per-object test (0x25bf48) tests the object's next collision part in (TRICKY.md
    37.5)."""
    ident = [1.0 if r == c else 0.0 for r in range(4) for c in range(4)]
    world, out = [], []
    for k, ob in enumerate(model["objects"]):
        at = None if ob["matrix"] == -1 else model["table"] + pbd.OBJECT.size * k + ob["matrix"]
        local = list(model["matrices"][at]) if at is not None else ident
        world.append(_mul(local, world[ob["parent"]]) if 0 <= ob["parent"] < k else local)
        if ob["lods"][0]:
            out.append((_mul(world[-1], list(m)), model["lods"][model["table"] + pbd.OBJECT.size * k + ob["lods"][0]]))
    return out


def _world_box(ins):
    """The PBD instance's world box (Tricky's object +204 / +216, the pairing box of its static-object query) as
    reset_volumes' centre and axis-aligned half-extent axes."""
    lo, hi = ins["box"][0:3], ins["box"][3:6]
    return (["%08x" % _bits((lo[i] + hi[i]) / 2) for i in range(3)],
            [["%08x" % _bits((hi[i] - lo[i]) / 2 if j == i else 0.0) for j in range(3)] for i in range(3)])


def _sphere_mesh_volume(up, n, pieces, frames, ins):
    """A mesh reset object as Tricky tests it (round T5F15): each collision part k's triangles through node frame k
    (node_frames), wound so that (b - a) x (c - a) is the part's stored normal through the frame (the side Tricky's
    one-sided test 0x237480 takes as the front); `sided` 1 or 2 by the node's LOD 0 word +28 bit 0; the world box as
    the pairing box. @return the volume, or None when the parts' sides differ (not on the disc)"""
    tris, sides = [], set()
    for piece, (fm, lod) in zip(pieces, frames):
        sides.add(2 if lod["w_1c"] & SIDED_TWO else 1)
        rows = [fm[0:3], fm[4:7], fm[8:11]]
        world = lambda v: [fm[12 + j] + sum(v[i] * rows[i][j] for i in range(3)) for j in range(3)]
        vs = [world(v) for v in piece["verts"]]
        for (a, b, c), nm in zip(piece["faces"], piece["normals"]):
            p, q, r = vs[a], vs[b], vs[c]
            u, w = [q[j] - p[j] for j in range(3)], [r[j] - p[j] for j in range(3)]
            x = [u[1] * w[2] - u[2] * w[1], u[2] * w[0] - u[0] * w[2], u[0] * w[1] - u[1] * w[0]]
            nw = [sum(nm[i] * rows[i][j] for i in range(3)) for j in range(3)]     # the normal through the frame
            tris.append(p + q + r if sum(x[j] * nw[j] for j in range(3)) >= 0 else p + r + q)
    if len(sides) != 1:
        return None
    centre, axes = _world_box(ins)
    return {"centre": centre, "axes": axes, "delay": "00000000", "test": "sphere_mesh", "sided": sides.pop(),
            "tris": [["%08x" % _bits(x) for x in t] for t in tris], "source": "tricky:%s.PBD:instance:%d" % (up, n)}


def _sphere_box_volumes(up, n, frames, ins):
    """A box reset object as Tricky tests it (round T5F15): one volume per model object with a LOD 0, its LOD box
    (lo, hi) in that object's frame (0x25c420: the box test 0x257ba8 -> 0x238640 -> 0x23b6e8), as `obox`: the centre,
    the frame's unit axes and the half extents (a plane's may be 0); the world box as the pairing box."""
    out = []
    for fm, lod in frames:
        lo, hi = lod["box"][0:3], lod["box"][3:6]
        rows = [fm[0:3], fm[4:7], fm[8:11]]
        mid = [(lo[i] + hi[i]) / 2 for i in range(3)]
        cen = [fm[12 + j] + sum(mid[i] * rows[i][j] for i in range(3)) for j in range(3)]
        norms = [math.sqrt(sum(x * x for x in r)) or 1.0 for r in rows]
        centre, axes = _world_box(ins)
        out.append({"centre": centre, "axes": axes, "delay": "00000000", "test": "sphere_box",
                    "obox": {"centre": ["%08x" % _bits(x) for x in cen],
                             "axes": [["%08x" % _bits(x / norms[i]) for x in rows[i]] for i in range(3)],
                             "half": ["%08x" % _bits((hi[i] - lo[i]) / 2 * norms[i]) for i in range(3)]},
                    "source": "tricky:%s.PBD:instance:%d" % (up, n)})
    return out


def reset_volumes(up, s, pinst, names, prov, unsupported=None, models=None):
    """The objects whose slot set holds the reset effect, the reset volumes (centre, three half-extent vectors, cm).
    With @p models (round T5F15, IR 1.32; TRICKY.md 42) a mesh or box object carries Tricky's own test, which
    pc/tracks/race.cpp runs with Tricky's rider body (its bounding sphere and the motion state's joint spheres):
    - a collision mesh: `test` sphere_mesh, its triangles in world space (`tris`, each part in its model node's frame,
      wound front-facing) and `sided`; Megaplex's `Mdl_Resetzone_ABC_4000` keeps its 10-11 m hole over the lap tube's
      axis (RECON_MEGAPLEX.md 1.1);
    - a box object: `test` sphere_box, one volume per model node with geometry, its LOD box (`obox`);
    - both: `centre` / `axes` are the PBD instance's world box, the pairing box of Tricky's query.
    A sphere body (the rivers, Merqury's zones; its packed octree's spheres are not decoded) and every object without
    @p models keep the position test: the instance's world box (the PBD's, axis-aligned), a solid object's half
    extents + SOLID_MARGIN (contact), a trigger's at least THIN; before IR 1.32 a mesh was its triangles with a reach
    (SOLID_MARGIN, THIN) around the rider's position (round T5C).
    A reset object animated from the start (a moving hazard: Megaplex's rotating pinball door) is left out, to
    @p unsupported: without its motion it is a fixed object that resets every rider who touches it, lap after lap."""
    out, moving = [], []
    for n, ins in enumerate(pinst):
        rec = s["records"][s["instances"][n]]
        if not _has_reset(s, rec) or rec[5] == ssf.METHOD_NONE or not rec[3] & ssf.FLAG_TRIGGER:
            continue                # no collision or no hit report: the effect can never fire (the 4x4 crowds)
        if _animated(s, rec):
            moving.append(n)        # a moving hazard (Megaplex's rotating door): its motion is not played (T5A)
            continue
        solid = bool(rec[3] & ssf.FLAG_SOLID)
        m = ins["matrix"]
        frames = node_frames(models[ins["model"]], m) if models and 0 <= ins["model"] < len(models) else None
        src = {"name": names.get(n, ""), "solid": solid}
        if frames and rec[5] == ssf.METHOD_MESH and rec[6] < len(s["meshes"]) and \
                len(frames) == len(s["meshes"][rec[6]]):
            v = _sphere_mesh_volume(up, n, s["meshes"][rec[6]], frames, ins)
            if v:
                out.append(v)
                prov.setdefault("race_reset_volumes", []).append({"id": v["source"], "src": dict(
                    src, tris=len(v["tris"]), test="sphere_mesh", sided=v["sided"])})
                continue
        if frames and rec[5] == ssf.METHOD_BOX:
            for v in _sphere_box_volumes(up, n, frames, ins):
                out.append(v)
                prov.setdefault("race_reset_volumes", []).append({"id": v["source"], "src": dict(src,
                                                                                               test="sphere_box")})
            continue
        if rec[5] == ssf.METHOD_MESH and rec[6] < len(s["meshes"]):
            out.append(_mesh_volume(up, n, s["meshes"][rec[6]], m, SOLID_MARGIN if solid else THIN))
            prov.setdefault("race_reset_volumes", []).append({"id": "tricky:%s.PBD:instance:%d" % (up, n),
                                                              "src": dict(src, tris=len(out[-1]["tris"]))})
            continue
        lo, hi = list(ins["box"][0:3]), list(ins["box"][3:6])
        rows = [(1.0, 0.0, 0.0), (0.0, 1.0, 0.0), (0.0, 0.0, 1.0)]
        m = (1.0, 0, 0, 0, 0, 1.0, 0, 0, 0, 0, 1.0, 0, 0.0, 0.0, 0.0, 1.0)
        mid = [(lo[i] + hi[i]) / 2 for i in range(3)]
        centre = [m[12 + j] + sum(mid[i] * rows[i][j] for i in range(3)) for j in range(3)]
        axes = []
        for i in range(3):
            half = (hi[i] - lo[i]) / 2 + (SOLID_MARGIN if solid else 0.0)
            half = max(half, THIN) if not solid else half
            norm = math.sqrt(sum(x * x for x in rows[i])) or 1.0
            axes.append(["%08x" % _bits(rows[i][j] / norm * half) for j in range(3)])
        out.append({"centre": ["%08x" % _bits(x) for x in centre], "axes": axes, "delay": "00000000",
                    "source": "tricky:%s.PBD:instance:%d" % (up, n)})
        prov.setdefault("race_reset_volumes", []).append({"id": "tricky:%s.PBD:instance:%d" % (up, n), "src": src})
    if moving and unsupported is not None:
        unsupported.append({"source": "tricky:%s.PBD:instances:%s" % (up, ",".join(str(n) for n in moving)),
                            "what": "reset objects animated from the start (%s): their motion is not played, their "
                            "reset left out (TRICKY.md 13.6)" % ", ".join(sorted({names.get(n, "?") for n in moving}))})
    return out
