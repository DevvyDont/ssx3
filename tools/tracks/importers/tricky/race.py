"""SSX Tricky's race data -> the Track IR's race chunk (IR schema 1.2; notes/tracks/TRICKY.md 10, IR.md 12).

Sources, all on the user's disc, read only:
- the AIP's group A, the AI paths, and group B, the race lines. Both use SSX 3's own serialized path (cPath::initPath:
  extras (id, size, data), node and event counts, the start, the box, the nodes (a unit x / y direction, the rise per
  cm, a horizontal length), the events (code, argument, start / end distance)). Group B's header is (1, the byte size
  after these two words, the path count, 0).
- the SSF's reset effect (effect record type 13, reached from an object's slot set): the objects that reset a rider.

The event codes are Tricky's own. Each is mapped by MAP_AI / MAP_TRACK below; a code with no entry goes to the
`unsupported` list with its count, never into the IR. The evidence for each row is in TRICKY.md 10.2.
"""
import math
import struct
from collections import Counter

import ir as I
import paths as P
import ssf

# Tricky AI path event code -> SSX 3 event (IR name), status, and the argument's conversion (None: as is). Evidence:
# TRICKY.md 10.2 (argument ranges, spans, the path's height over the terrain in each zone) and 11 (round T4A: what SSX
# 3's AI reads from each event's argument, and the measured races).
JUMP_KMH_PER_UNIT = 0.2     # Tricky 100's argument -> km/h: Garibaldi's quartiles become 69 / 80 / 84, retail
                            # ARA1's jump approach speeds (argument >> 4) are 64 / 77 / 85 (TRICKY.md 11.2)


def _jump_arg(arg):
    """Tricky 100's argument -> SSX 3's jump word (cComputer::checkForJumpEvent: the approach speed in km/h from bit 4
    up; bits 3-0 the into-pipe, onto-rail, spin and flip flags, left clear: Tricky's argument has no such bits)."""
    return int(math.floor(arg * JUMP_KMH_PER_UNIT + 0.5)) << 4


MAP_AI = {-1: ("null", "verified: the same null code, argument 0, as SSX 3's -1", None),
          300: ("fork", "verified: argument 0, a point (span 0), as SSX 3's 300", None),
          101: ("speed_zone", "provisional: arguments 43-120 (SSX 3's speed zones 60-160, km/h), on the ground", None),
          100: ("jump", "provisional: arguments 184-471, zones 0.5-3 m above the terrain; the argument is a speed, "
                "converted to SSX 3's approach speed", _jump_arg),
          105: ("reset_zone_end", "provisional: argument 0, the path 50-100 m above the terrain (a gap): a reset "
                "inside the span lands at its end (cAIPath_getResetPos); round T4A, it was a jump", None)}
# Tricky race-line (track path) event code -> SSX 3 event.
MAP_TRACK = {9: ("finish", "verified: at distance left 0 at the end of the main chain", None),
             300: ("fork", "verified: as in the AI paths", None)}
RESET_EFFECT = 13           # the SSF effect record type every reset object carries (TRICKY.md 9.3, 10.3)
SOLID_MARGIN = 100.0        # cm added to a solid reset object's half extents: contact, not inside
THIN = 150.0                # cm: the least half extent of a trigger (a 40 x 40 m plane is crossed within a tick)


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


def build(up, a, s, pinst, names, starts, unsupported, prov):
    """The race chunk for world @p up: from the decoded AIP @p a (aip.decode), SSF @p s, PBD instances @p pinst.
    Sets each start's ai_path / track_path (lanes: group A's start list; the track path whose start is nearest).
    Appends the unmapped event codes to @p unsupported; @p prov gets the provenance ids of the paths and volumes."""
    dropped = Counter()
    ai = []
    for k, p in enumerate(a["paths"]):
        weight, reset = split_extras(p["params"])
        ai.append({"start": ["%08x" % _bits(x) for x in p["start"]],
                   "nodes": [["%08x" % _bits(x) for x in n] for n in p["points"]],
                   "events": _events([(e[0], e[1], _bits(e[2]), _bits(e[3])) for e in p["events"]], MAP_AI, "ai",
                                     dropped),
                   "reset": reset, "weight": weight})
        prov.setdefault("race_ai_paths", []).append({"id": "tricky:%s.AIP:path:%d" % (up, k)})
    track = []
    for k, p in enumerate(decode_lines(a["group_b"])):
        if [c for c, _ in p["extras"]] != [P.X_TRACK_BASE] or len(p["extras"][0][1]) != 4:
            raise RaceError("race line %d: extras %s" % (k, [c for c, _ in p["extras"]]))
        track.append({"start": ["%08x" % x for x in p["start"]], "nodes": [["%08x" % x for x in n] for n in p["nodes"]],
                      "events": _events(p["events"], MAP_TRACK, "track", dropped),
                      "distance_left": "%08x" % struct.unpack("<I", p["extras"][0][1])[0]})
        prov.setdefault("race_track_paths", []).append({"id": "tricky:%s.AIP:line:%d" % (up, k)})
    for (where, code), n in sorted(dropped.items()):
        unsupported.append({"source": "tricky:%s.AIP:%s-event:%d" % (up, where, code),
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
    volumes = reset_volumes(up, s, pinst, names, prov, unsupported)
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


def _inside(v, p):
    """Whether point @p p (cm) lies in the oriented box @p v (reset_volumes' form)."""
    c = [I.hexf(x) for x in v["centre"]]
    d = [p[j] - c[j] for j in range(3)]
    for ax in v["axes"]:
        a = [I.hexf(x) for x in ax]
        ln2 = sum(x * x for x in a)
        if ln2 == 0 or abs(sum(d[j] * a[j] for j in range(3))) > ln2:
            return False
    return True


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


def reset_volumes(up, s, pinst, names, prov, unsupported=None):
    """The objects whose slot set holds the reset effect, as oriented boxes (centre, three half-extent vectors, cm):
    - a collision mesh: its vertices' box in model space, through the instance's matrix;
    - otherwise (a sphere body: the rivers): the instance's world box (the PBD's, axis-aligned).
    A solid object resets on contact (half extents + SOLID_MARGIN); a trigger (no solid bit) when inside (a half
    extent at least THIN: Garibaldi's ResetZones are 40 x 40 m planes).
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
        if rec[5] == ssf.METHOD_MESH and rec[6] < len(s["meshes"]):
            vs = [v for mesh in s["meshes"][rec[6]] for v in mesh["verts"]]
            lo = [min(v[i] for v in vs) for i in range(3)]
            hi = [max(v[i] for v in vs) for i in range(3)]
            rows = [m[0:3], m[4:7], m[8:11]]
        else:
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
        prov.setdefault("race_reset_volumes", []).append({"id": "tricky:%s.PBD:instance:%d" % (up, n),
                                                          "src": {"name": names.get(n, ""), "solid": solid}})
    if moving and unsupported is not None:
        unsupported.append({"source": "tricky:%s.PBD:instances:%s" % (up, ",".join(str(n) for n in moving)),
                            "what": "reset objects animated from the start (%s): their motion is not played, their "
                            "reset left out (TRICKY.md 13.6)" % ", ".join(sorted({names.get(n, "?") for n in moving}))})
    return out
