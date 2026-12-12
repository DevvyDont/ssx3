#!/usr/bin/env python3
"""Track import F3 (round T3A): codecs for SSX 3's race blocks (docs/tracks/FORMAT.md 16-18):

    type 14 AIPath  decode_paths / encode_paths (the path file: AI paths, track paths, checkpoints, start points)
    type 17 Camera  decode_camera / encode_camera (the camera-trigger file: its cookie and header; the triggers raw)
    type 21 Radar   decode_radar / encode_radar (the HUD's course-progress data: nodes and markers)

Every decoder gives back everything the block holds (floats as raw 32-bit words, so nothing is rounded) and every
encoder lays the block out as the disc does, so encode(decode(b)) == b. `check` proves it on a disc; `show` prints a
section's race data:

    python3 -I tools/tracks/paths.py --iso "SSX 3 (USA).iso" check
    python3 -I tools/tracks/paths.py --iso "SSX 3 (USA).iso" show --section ARA1

The path file's layout is the readers' (cPathSys::resolvePaths, bx/bxstringctor.cpp; cPath::initPath; cPathSys::
loadCheckpoints / loadStartpoints, path/pathsys.cpp). Standard library only. Reads the user's own disc, read only.
"""
import argparse
import struct
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import sdb as S  # noqa: E402

T_PATH, T_CAMERA, T_RADAR = 14, 17, 21

# cPath_populateEvent's kEventTypeToUID: the file's event code -> tPathEventType (On Tour's names; index = the enum).
EVENT_CODES = {-1: "null", 0: "finish", 1: "lap", 10: "start", 11: "shortcut", 12: "shortcut_out", 13: "nearly_done",
               14: "out_of_gate", 15: "tunnel", 16: "halfway", 17: "end", 18: "chapter", 100: "reset_zone_start",
               101: "disable_reset", 102: "reset_zone_end", 103: "railslide", 110: "jump", 111: "speed_zone",
               112: "user_fork", 113: "board_press", 300: "fork"}
EVENT_NAMES = {v: k for k, v in EVENT_CODES.items()}
# The path extras cAIPath::populateData / cTrackPath::populateData read (any other id is skipped by the reader).
X_TRACK_BASE, X_AI_ATTR, X_AI_RESET = 0, 100, 101
MAX_CHECKPOINTS = 6         # cPathSys::CheckpointList[6]; loadCheckpoints does not limit the count (FORMAT.md 16.3)
START_UID = (0, 1)          # kPathStartToUID {-1, 0, 1}: UID 0 = type 1 (Default, the race lanes), 1 = type 2 (Session)


class CodecError(Exception):
    pass


class Reader:
    def __init__(self, d, o=0):
        self.d, self.o = d, o

    def i32(self):
        if self.o + 4 > len(self.d):
            raise CodecError("path file ends inside a word at +%d" % self.o)
        v = struct.unpack_from("<i", self.d, self.o)[0]
        self.o += 4
        return v

    def words(self, n):
        if self.o + 4 * n > len(self.d):
            raise CodecError("path file ends inside %d words at +%d" % (n, self.o))
        v = list(struct.unpack_from("<%dI" % n, self.d, self.o))
        self.o += 4 * n
        return v

    def raw(self, n):
        if n < 0 or self.o + n > len(self.d):
            raise CodecError("bad chunk size %d at +%d" % (n, self.o))
        v = self.d[self.o:self.o + n]
        self.o += n
        return v


def f32(bits):
    return struct.unpack("<f", struct.pack("<I", bits))[0]


def bits(x):
    return struct.unpack("<I", struct.pack("<f", x))[0]


# ---- type 14 ------------------------------------------------------------------------------------------------------

def decode_path(r):
    """One serialized cPath (cPath::initPath): the extras (id, data), the start, the box, the nodes (dir + length, raw
    words) and the events (code, arg, start / end distance bits)."""
    n = r.i32()
    if not 0 <= n < 64:
        raise CodecError("path: %d extras" % n)
    extras = []
    for _ in range(n):
        cid, size = r.i32(), r.i32()
        extras.append((cid, bytes(r.raw(size))))
    nn, ne = r.i32(), r.i32()
    if not (0 <= nn < 100000 and 0 <= ne < 100000):
        raise CodecError("path: %d nodes, %d events" % (nn, ne))
    start, lo, hi = r.words(3), r.words(3), r.words(3)
    nodes = [r.words(4) for _ in range(nn)]
    events = []
    for _ in range(ne):
        code, arg = r.i32(), r.i32()
        events.append([code, arg] + r.words(2))
    return dict(extras=extras, start=start, min=lo, max=hi, nodes=nodes, events=events)


def encode_path(p):
    out = struct.pack("<i", len(p["extras"]))
    for cid, data in p["extras"]:
        out += struct.pack("<ii", cid, len(data)) + data
    out += struct.pack("<ii", len(p["nodes"]), len(p["events"]))
    out += struct.pack("<9I", *p["start"], *p["min"], *p["max"])
    out += b"".join(struct.pack("<4I", *n) for n in p["nodes"])
    out += b"".join(struct.pack("<iiII", *e) for e in p["events"])
    return out


def decode_paths(d):
    """A path file (cPathSys::resolvePaths): the header word, the AI paths, the track paths, the checkpoints
    (distance-left bits, time bonus) and the start points (arg, UID, pos / dir bits, AI path, track path)."""
    r = Reader(bytes(d))
    head = r.words(1)[0]
    ai = [decode_path(r) for _ in range(r.i32())]
    track = [decode_path(r) for _ in range(r.i32())]
    ncp = r.i32()
    if not 0 <= ncp <= 64:
        raise CodecError("%d checkpoints" % ncp)
    cps = []
    for _ in range(ncp):
        dist = r.words(1)[0]
        cps.append([dist, r.i32()])
    starts = []
    for _ in range(r.i32()):
        arg, uid = r.i32(), r.i32()
        starts.append([arg, uid] + r.words(6) + [r.i32(), r.i32()])
    if r.o != len(r.d):
        raise CodecError("%d bytes after the start points" % (len(r.d) - r.o))
    return dict(header=head, ai=ai, track=track, checkpoints=cps, starts=starts)


def encode_paths(v):
    out = struct.pack("<I", v["header"])
    for k in ("ai", "track"):
        out += struct.pack("<i", len(v[k])) + b"".join(encode_path(p) for p in v[k])
    out += struct.pack("<i", len(v["checkpoints"])) + b"".join(struct.pack("<Ii", *c) for c in v["checkpoints"])
    out += struct.pack("<i", len(v["starts"]))
    out += b"".join(struct.pack("<ii6Iii", *s) for s in v["starts"])
    return out


def extra_int(p, cid, default):
    for c, data in p["extras"]:
        if c == cid and len(data) >= 4:
            return struct.unpack_from("<i", data)[0]
    return default


def extra_float(p, cid, default):
    for c, data in p["extras"]:
        if c == cid and len(data) >= 4:
            return struct.unpack_from("<f", data)[0]
    return default


def path_length(p):
    return sum(f32(n[3]) for n in p["nodes"])


# ---- types 17 and 21 ----------------------------------------------------------------------------------------------

def decode_camera(d):
    """The camera-trigger file (cCameraTriggerList::loadFromBuffer): only its first four words are read here (the
    cookie, version and counts as the reader takes them [I]); the triggers stay raw."""
    if len(d) < 16:
        raise CodecError("camera file of %d bytes" % len(d))
    return dict(head=list(struct.unpack_from("<4I", d)), rest=bytes(d[16:]))


def encode_camera(v):
    return struct.pack("<4I", *v["head"]) + v["rest"]


def decode_radar(d):
    """The course-progress data (sRadarHeader, fe/hudradar.h): node count, node offset, marker count, marker offset,
    course length; the nodes (axis x / y, origin x / y, distance; 0x14 each) and the markers (type, distance).
    Anything between or after the tables is kept as gaps."""
    nn, no, nm, mo, length = struct.unpack_from("<iiiiI", d)
    if no < 20 or mo < 20 or no + 0x14 * nn > len(d) or mo + 8 * nm > len(d):
        raise CodecError("radar: tables outside the block")
    nodes = [list(struct.unpack_from("<5I", d, no + 0x14 * k)) for k in range(nn)]
    markers = [list(struct.unpack_from("<iI", d, mo + 8 * k)) for k in range(nm)]
    spans = sorted([(no, no + 0x14 * nn), (mo, mo + 8 * nm)])
    if spans[0][1] > spans[1][0] and nm and nn:
        raise CodecError("radar: tables overlap")
    gaps, at = [], 20
    for a, b in spans:
        gaps.append(bytes(d[at:a]))
        at = max(at, b)
    gaps.append(bytes(d[at:]))
    return dict(length=length, node_offset=no, marker_offset=mo, nodes=nodes, markers=markers, gaps=gaps)


def encode_radar(v):
    nn, nm = len(v["nodes"]), len(v["markers"])
    tabs = {v["node_offset"]: b"".join(struct.pack("<5I", *n) for n in v["nodes"]),
            v["marker_offset"]: b"".join(struct.pack("<iI", *m) for m in v["markers"])}
    out = struct.pack("<iiiiI", nn, v["node_offset"], nm, v["marker_offset"], v["length"])
    for k, off in enumerate(sorted(tabs)):
        out += v["gaps"][k]
        if len(out) != off:
            raise CodecError("radar: table at +%d, writer at +%d" % (off, len(out)))
        out += tabs[off]
    return out + v["gaps"][2]


HEADER = 0x69696969         # every path file's header word on the disc ("iiii")
AI_ATTR_DEFAULT = 46        # cAIPath::populateDataWithDefaults' PathAttributes


AI_ATTR_NEVER = 0x20        # the same speed rule (PS_NoPref, bits 4-6) with no difficulty bit (bits 1-3)
AI_ATTR_WEIGHT_SHIFT = 16   # bits 16-23: the source's path weight (0-100) for pc/tracks' path switch (rider_rules
                            # path_scoring false; COMPILER.md 24); cComputer::scorePath masks bits 0-9 only


def ai_attributes(rp):
    """An IR AI path's PathAttributes when no native hint gives them (COMPILER.md 9.1). cComputer::scorePath reads bit 0
    (a shortcut), bits 1-3 (hard, medium, easy: a path without its rider's bit scores 0) and the speed rule (bits 4-6;
    7-9 the speed). A source weight of 0 (Tricky: a path its AI never picks) takes no difficulty bit, so no computer
    picks it at a fork; it stays a reset path if its flag says so. Every other weight takes the default 46 (all three
    difficulties, no speed preference): SSX 3 has no fork probability, its occupancy term spreads the riders over the
    branches instead (TRICKY.md 11.4)."""
    return AI_ATTR_NEVER if rp.get("weight", -1) == 0 else AI_ATTR_DEFAULT


def hexf(bits_):
    return "%08x" % bits_


def unhex(h):
    return int(h, 16)


def path_ir(p, kind):
    """A decoded cPath -> its IR form (IR.md 12): start, nodes and events as raw float bits (8 hex digits)."""
    out = {"start": [hexf(x) for x in p["start"]], "nodes": [[hexf(x) for x in n] for n in p["nodes"]],
           "events": [[EVENT_CODES[e[0]], e[1], hexf(e[2]), hexf(e[3])] for e in p["events"]]}
    if kind == "ai":
        out["reset"] = extra_int(p, X_AI_RESET, 1)
        out["weight"] = -1
    else:
        out["distance_left"] = hexf(bits(extra_float(p, X_TRACK_BASE, 0.0)))
    return out


def race_from_file(v):
    """A decoded path file -> (race, native, start paths): the IR race chunk, the native hints that are not the
    defaults (the header word, AI path attributes), and each start record's (AI path, track path)."""
    for p in v["ai"]:
        if [c for c, _ in p["extras"]] != [X_AI_ATTR, X_AI_RESET] or any(len(d) != 4 for _, d in p["extras"]):
            raise CodecError("an AI path's extras are not (100, 101)")
    for p in v["track"]:
        if [c for c, _ in p["extras"]] != [X_TRACK_BASE] or len(p["extras"][0][1]) != 4:
            raise CodecError("a track path's extras are not (0)")
    for p in v["ai"] + v["track"]:
        if any(e[0] not in EVENT_CODES for e in p["events"]):
            raise CodecError("an event code outside kEventTypeToUID")
        if derived_box(p) != (p["min"], p["max"]):
            raise CodecError("a path box is not its vertices' box")
    cps = list(v["checkpoints"])
    while cps and cps[-1] == [0, 0]:
        cps.pop()
    race = {"ai_paths": [path_ir(p, "ai") for p in v["ai"]], "track_paths": [path_ir(p, "track") for p in v["track"]],
            "checkpoints": [{"distance_left": hexf(c[0]), "time_bonus": c[1]} for c in cps],
            "reset_volumes": [], "rules": {"laps": 1}}
    native = {"header": v["header"], "ai_attributes": [extra_int(p, X_AI_ATTR, AI_ATTR_DEFAULT) for p in v["ai"]]}
    return race, native, [(s[8], s[9]) for s in v["starts"]]


def _f(x):
    return struct.unpack("<f", struct.pack("<f", x))[0]


def vertices(p):
    """A path's vertices as the f32 sums the game's walk makes (start + dir * len, each product and sum rounded to
    float32): the box the file stores is exactly these vertices' box (FORMAT.md 16.2)."""
    pos = [f32(x) for x in p["start"]]
    out = [pos[:]]
    for n in p["nodes"]:
        dx, dy, dz, ln = (f32(x) for x in n)
        pos = [_f(pos[0] + _f(dx * ln)), _f(pos[1] + _f(dy * ln)), _f(pos[2] + _f(dz * ln))]
        out.append(pos)
    return out


def derived_box(p):
    vs = vertices(p)
    return ([bits(min(v[k] for v in vs)) for k in range(3)], [bits(max(v[k] for v in vs)) for k in range(3)])


def path_file(race, starts, native=None, weights=False):
    """The IR race chunk -> a decoded path file (encode_paths' input). @p starts: the IR starts (lane -> type 1 / UID 0,
    arg = lane; freeride -> UID 1 arg 1; spawn -> UID 1 arg = its index), each with its ai_path / track_path (0 when
    absent). @p native: native/race.json (the header word, the AI attributes), else the defaults. @p weights: each AI
    path's source weight (0-100) goes into its attributes' bits 16-23 (AI_ATTR_WEIGHT_SHIFT)."""
    native = native or {}
    attrs = native.get("ai_attributes") or [ai_attributes(rp) for rp in race["ai_paths"]]
    if weights:
        attrs = [a | (rp["weight"] << AI_ATTR_WEIGHT_SHIFT if 0 <= rp.get("weight", -1) <= 100 else 0)
                 for a, rp in zip(attrs, race["ai_paths"])]

    def one(rp, extras):
        p = {"extras": extras, "start": [unhex(x) for x in rp["start"]],
             "nodes": [[unhex(x) for x in n] for n in rp["nodes"]],
             "events": [[EVENT_NAMES[e[0]], e[1], unhex(e[2]), unhex(e[3])] for e in rp["events"]]}
        p["min"], p["max"] = derived_box(p)
        return p
    ai = [one(rp, [(X_AI_ATTR, struct.pack("<i", attrs[k])), (X_AI_RESET, struct.pack("<i", rp["reset"]))])
          for k, rp in enumerate(race["ai_paths"])]
    track = [one(rp, [(X_TRACK_BASE, struct.pack("<I", unhex(rp["distance_left"])))]) for rp in race["track_paths"]]
    cps = [[unhex(c["distance_left"]), c["time_bonus"]] for c in race["checkpoints"]]
    cps += [[0, 0]] * (MAX_CHECKPOINTS - len(cps))
    recs = []
    for s in starts:
        if s["kind"] == "lane":
            uid, arg = 0, s["index"]
        elif s["kind"] == "freeride":
            uid, arg = 1, 1
        else:
            uid, arg = 1, s["index"]
        recs.append([arg, uid] + [bits(x) for x in list(s["pos"]) + list(s["dir"])] +
                    [s.get("ai_path", 0), s.get("track_path", 0)])
    return dict(header=native.get("header", HEADER), ai=ai, track=track, checkpoints=cps, starts=recs)


def main_chain(race, first):
    """The track paths a rider follows from track path @p first to the finish: each next one is the path whose start
    is nearest the current one's end among those with less distance left (the game switches by proximity,
    cRider::checkTrackPathSwitch). Stops at a path with a finish event."""
    tps = [{"start": [unhex(x) for x in t["start"]], "nodes": [[unhex(x) for x in n] for n in t["nodes"]]}
           for t in race["track_paths"]]
    out, cur = [first], first
    while not any(e[0] == "finish" for e in race["track_paths"][cur]["events"]) and len(out) < len(tps):
        end = vertices(tps[cur])[-1]
        left = f32(unhex(race["track_paths"][cur]["distance_left"]))
        best = None
        for k, t in enumerate(tps):
            if k in out or f32(unhex(race["track_paths"][k]["distance_left"])) >= left:
                continue
            st = [f32(x) for x in t["start"]]
            d = sum((a - b) ** 2 for a, b in zip(st, end))
            if best is None or d < best[0]:
                best = (d, k)
        if best is None:
            break
        out.append(best[1])
        cur = best[1]
    return out


def start_left(race, pos, first):
    """Where a rider standing at @p pos starts on the track paths: (the path, its distance left there). The path is
    @p first (a lane's own) unless @p pos lies more than 500 cm across it (x / y), when it is the nearest path: the
    game's first tick switches then (cRider::updateTrackPath -> checkTrackPathSwitch(0); pc/tracks track_path_init
    does it at the start, round TF). The distance left is the path's at its point nearest @p pos."""
    def near(k):
        t = race["track_paths"][k]
        p = {"start": [unhex(x) for x in t["start"]], "nodes": [[unhex(x) for x in n] for n in t["nodes"]]}
        vs = vertices(p)
        best, acc = None, 0.0
        for i, n in enumerate(p["nodes"]):
            a, b, ln = vs[i], vs[i + 1], f32(n[3])
            d = [b[j] - a[j] for j in range(3)]
            dd = sum(x * x for x in d) or 1.0
            u = max(0.0, min(1.0, sum((pos[j] - a[j]) * d[j] for j in range(3)) / dd))
            q = [a[j] + u * d[j] for j in range(3)]
            xy = ((pos[0] - q[0]) ** 2 + (pos[1] - q[1]) ** 2) ** 0.5
            d3 = sum((pos[j] - q[j]) ** 2 for j in range(3))
            if best is None or d3 < best[0]:
                best = (d3, xy, f32(unhex(t["distance_left"])) - (acc + u * ln))
            acc += ln
        return best
    own = near(first)
    if own[1] <= 500.0:
        return first, own[2]
    k = min(range(len(race["track_paths"])), key=lambda j: near(j)[0])
    return k, near(k)[2]


def build_radar(race, chain, passes=1, lap=0.0, lap_chain=None, start=None):
    """A radar block (decode_radar's form, no gaps) from the track paths of @p chain: a node per vertex (its x / y as
    the origin, the axis across the course: the segment's direction turned 90 degrees in x / y, unit), its distance
    from the start (the course length minus the distance left there); markers 0 (the start, at 0) and 2 (the finish,
    at the course length), as retail's race radars.
    A lap course (@p passes > 1 of the finish line, each lap @p lap cm: round MX, COMPILER.md 52) has the laps after
    the first pass in its course length, as the riders' distance left has them (pc/tracks track_path_init /
    track_path_dist add the laps still to ride): the HUD's percentage (mCourseLength minus the distance left) then
    counts the whole race, not only the last pass. Each further pass repeats the nodes of @p lap_chain (the lap from
    the wrap to the finish), a lap length on. @p start: the first pass's length (the riders' distance left at their
    start, start_left) in place of chain[0]'s whole length; the nodes before it keep their distances below 0 (the
    HUD's node walk, cHUDRadar::updateRadarRider, needs the first node at 0 or below)."""
    length = f32(unhex(race["track_paths"][chain[0]]["distance_left"])) if start is None else f32(bits(start))
    nodes = []

    def add(paths, at):
        for k in paths:
            t = race["track_paths"][k]
            p = {"start": [unhex(x) for x in t["start"]], "nodes": [[unhex(x) for x in n] for n in t["nodes"]]}
            vs = vertices(p)
            left = f32(unhex(t["distance_left"]))
            acc = 0.0
            for i, n in enumerate(p["nodes"]):
                dx, dy = f32(n[0]), f32(n[1])
                h = (dx * dx + dy * dy) ** 0.5 or 1.0
                dist = at - (left - acc)
                if not nodes or dist > f32(nodes[-1][4]):
                    nodes.append([bits(-dy / h), bits(dx / h), bits(vs[i][0]), bits(vs[i][1]), bits(dist)])
                acc += f32(n[3])
    add(chain, length)
    total = length
    if passes > 1 and lap > 0.0 and lap_chain:
        for k in range(1, passes):
            add(lap_chain, f32(bits(length + k * lap)))
        total = f32(bits(length + (passes - 1) * lap))
    return dict(length=bits(total), node_offset=20, marker_offset=20 + 0x14 * len(nodes), nodes=nodes,
                markers=[[0, 0], [2, bits(total)]], gaps=[b"", b"", b""])


# ---- the disc -----------------------------------------------------------------------------------------------------

CODECS = {T_PATH: (decode_paths, encode_paths), T_CAMERA: (decode_camera, encode_camera),
          T_RADAR: (decode_radar, encode_radar)}


def world_of(iso):
    off, size = S.iso_extent(iso, S.SOURCE)
    with open(iso, "rb") as f:
        f.seek(off)
        big = f.read(size)
    m = S.big_members(big)
    sdb = [v for k, v in m.items() if k.endswith(".sdb")][0]
    return S.World(sdb, [v for k, v in m.items() if k.endswith(".ssb")][0])


def section_race(w, name):
    """{type: {rid: bytes}} of a section's global page, for types 14, 17, 21."""
    s = w.section_index(name)
    pg = w.hull_page(w.sdb.sections[s]["global_hull"])
    out = {t: {} for t in CODECS}
    for b in w.blocks(pg):
        if b[0] in CODECS and b[1] & 0xFF == s:
            out[b[0]][b[1]] = bytes(w.block_data(pg, b))
    return out


def cmd_check(w, args):
    names = args.section or [w.sdb.name(i) for i in range(len(w.sdb.sections))]
    bad, tally, empty = 0, {t: 0 for t in CODECS}, {t: 0 for t in CODECS}
    for name in names:
        for t, blocks in section_race(w, name).items():
            for rid, d in sorted(blocks.items()):
                if not d:
                    empty[t] += 1
                    continue
                try:
                    if CODECS[t][1](CODECS[t][0](d)) != d:
                        raise CodecError("re-encodes differently")
                    tally[t] += 1
                except (CodecError, struct.error) as e:
                    bad += 1
                    print("%s type %d %s: %s" % (name, t, S.rid_str(rid), e))
    for t in CODECS:
        print("type %d: %d blocks round trip, %d empty" % (t, tally[t], empty[t]))
    print("FAIL %d block(s)" % bad if bad else "PASS")
    return 1 if bad else 0


def describe_path(k, p, kind):
    ev = {}
    for e in p["events"]:
        ev[EVENT_CODES.get(e[0], str(e[0]))] = ev.get(EVENT_CODES.get(e[0], str(e[0])), 0) + 1
    if kind == "ai":
        extra = "attr %d reset %d" % (extra_int(p, X_AI_ATTR, 46), extra_int(p, X_AI_RESET, 1))
    else:
        extra = "base %.0f" % extra_float(p, X_TRACK_BASE, 0.0)
    s = [f32(x) for x in p["start"]]
    return "  %s %d: %d nodes, %.0f cm, start (%.0f, %.0f, %.0f), %s, extras %s, events %s" % (
        kind, k, len(p["nodes"]), path_length(p), *s, extra, [c for c, _ in p["extras"]], ev)


def cmd_show(w, args):
    for t, blocks in section_race(w, args.section).items():
        for rid, d in sorted(blocks.items()):
            head = "type %d %s, %d bytes" % (t, S.rid_str(rid), len(d))
            if not d:
                print(head, "(empty)")
            elif t == T_PATH:
                v = decode_paths(d)
                print(head, "header 0x%08X: %d AI paths, %d track paths, %d checkpoints, %d starts" % (
                    v["header"], len(v["ai"]), len(v["track"]), len(v["checkpoints"]), len(v["starts"])))
                for k, p in enumerate(v["ai"]):
                    print(describe_path(k, p, "ai"))
                for k, p in enumerate(v["track"]):
                    print(describe_path(k, p, "track"))
                    if args.events:
                        for e in p["events"]:
                            print("     %s arg %d %.0f..%.0f" % (EVENT_CODES.get(e[0], e[0]), e[1], f32(e[2]),
                                                               f32(e[3])))
                print("  checkpoints:", [(round(f32(c[0])), c[1]) for c in v["checkpoints"]])
                for s in v["starts"]:
                    print("  start uid %d arg %d pos (%.0f, %.0f, %.0f) ai %d track %d" % (
                        s[1], s[0], *(f32(x) for x in s[2:5]), s[8], s[9]))
            elif t == T_RADAR:
                v = decode_radar(d)
                print(head, "length %.0f, %d nodes (at +%d), %d markers (at +%d) %s, gaps %s" % (
                    f32(v["length"]), len(v["nodes"]), v["node_offset"], len(v["markers"]), v["marker_offset"],
                    [(m[0], round(f32(m[1]))) for m in v["markers"]], [len(g) for g in v["gaps"]]))
            else:
                v = decode_camera(d)
                print(head, "head %s" % ["0x%X" % x for x in v["head"]])
    return 0


def main():
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("--iso", required=True)
    sub = ap.add_subparsers(dest="cmd", required=True)
    c = sub.add_parser("check")
    c.add_argument("--section", action="append")
    s = sub.add_parser("show")
    s.add_argument("--section", required=True)
    s.add_argument("--events", action="store_true")
    args = ap.parse_args()
    w = world_of(args.iso)
    return cmd_check(w, args) if args.cmd == "check" else cmd_show(w, args)


if __name__ == "__main__":
    sys.exit(main())
