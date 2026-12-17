"""SSX Tricky's <world>.ssf: collision meshes, sphere bodies, collision records, effects and events
(docs/tracks/TRICKY.md section 9.3). Little-endian; standard library only.

Header (0x4C bytes): u32 0x001E0200, u32 0x00101500, u32 a build time (Unix seconds), then eight (count, offset)
pairs: effect slot sets, sphere body index, collision mesh index, effects, events, collision records, the instances'
records, the splines' rail words. Every table, the effect stream and both blob areas re-encode byte-identical
(roundtrip()); a
sphere body is SSX 3's packed sphere octree, field for field.
"""
import struct

HEAD = struct.Struct("<3I16I")
TABLES = ("slots", "bodies", "meshes", "effects", "events", "records", "instances", "splines")
SLOT = struct.Struct("<7i")             # an effect slot set: 7 effect indices (-1 = empty)
BLOB = struct.Struct("<IIi")            # (file offset, size, count): a sphere body (count 1) or a collision model
EFFECT = struct.Struct("<ii")           # (record count, offset from the effect stream's start)
EVENT = struct.Struct("<ii16s")         # (record count, offset from the effect stream's start, name)
# A collision record, 24 bytes: bounce (f32: 0 = the rider only bumps, 1e30 = never gives), grip (f32), u16 0, u16
# flags (bit 0 drawn, bit 5 reports hits (triggers), bit 7 solid, bits 12-13 [I]), i32 -1, u16 method (0 none,
# 1 mesh, 2 box, 3 sphere body: SSX 3's CR_ numbering), u16 the mesh or body (0xFFFF = none), u16 the effect slot
# set (0xFFFF = none), u16 0.
RECORD = struct.Struct("<2fHHiHHHH")
RAIL = struct.Struct("<hhi")            # per spline: (1, 1) grindable or (-1, -2) not; the Tricky surface (-1 = none)
FLAG_DRAWN, FLAG_TRIGGER, FLAG_SOLID = 0x1, 0x20, 0x80
METHOD_NONE, METHOD_MESH, METHOD_BOX, METHOD_BODY = 0, 1, 2, 3


class SsfError(ValueError):
    pass


def decode(data):
    v = HEAD.unpack_from(data, 0)
    if v[0] != 0x001E0200 or v[1] != 0x00101500:
        raise SsfError("not an SSF (0x%08x 0x%08x)" % v[:2])
    t = {name: (v[3 + 2 * k], v[4 + 2 * k]) for k, name in enumerate(TABLES)}

    def rows(name, st):
        n, o = t[name]
        return [st.unpack_from(data, o + st.size * i) for i in range(n)]
    s = {"head": v[:3], "tables": t, "slots": rows("slots", SLOT), "body_index": rows("bodies", BLOB),
         "mesh_index": rows("meshes", BLOB), "effect_index": rows("effects", EFFECT),
         "events": [(c, o, nm.split(b"\0")[0].decode("ascii"), nm) for c, o, nm in rows("events", EVENT)],
         "records": rows("records", RECORD), "instances": [r[0] for r in rows("instances", struct.Struct("<i"))],
         "rails": rows("splines", RAIL)}
    s["stream_at"] = t["effects"][1] + EFFECT.size * t["effects"][0]
    s["effects"] = [_effect_records(data, s["stream_at"] + o, c) for c, o in s["effect_index"]]
    s["event_records"] = [_effect_records(data, s["stream_at"] + o, c) for c, o, _, _ in s["events"]]
    s["stream_end"] = max([s["stream_at"]] + [s["stream_at"] + o + sum(len(r) for r in recs)
                                              for (c, o), recs in zip(s["effect_index"], s["effects"])] +
                          [s["stream_at"] + o + sum(len(r) for r in recs)
                           for (c, o, _, _), recs in zip(s["events"], s["event_records"])])
    s["stream"] = data[s["stream_at"]:s["stream_end"]]
    s["meshes"] = [decode_cmodel(data, o, n, c) for o, n, c in s["mesh_index"]]
    s["bodies"] = [decode_bodies(data[o:o + n], c) for o, n, c in s["body_index"]]
    return s


def _effect_records(data, o, count):
    out = []
    for _ in range(count):
        typ, size = struct.unpack_from("<ii", data, o)
        if size < 8 or size % 4:
            raise SsfError("effect record at 0x%x: size %d" % (o, size))
        out.append(data[o:o + size])
        o += size
    return out


# A sphere body: SSX 3's packed sphere octree (tSphTreeInfo's data without its pointers; IR.md 11.3): u32 head,
# u32 size, u32 compressed (1; 0 on three Merqury trees and Untracked's), u32 depth, f32[3] the root centre, f32[3]
# the centre of mass, f32[9] the inertia,
# f32[9] its inverse (0x70 bytes), then depth + 1 levels (f32 radius, f32 the children's offset along the diagonals,
# i32 the index step), then head + size bytes of run-length-coded child-occupancy bits.
BODY_HEAD = struct.Struct("<4I3f3f9f9f")
LEVEL = struct.Struct("<ffi")


def decode_body(raw):
    v = BODY_HEAD.unpack_from(raw, 0)
    head, size, comp, depth = v[:4]
    lv = [LEVEL.unpack_from(raw, BODY_HEAD.size + LEVEL.size * i) for i in range(depth + 1)]
    at = BODY_HEAD.size + LEVEL.size * (depth + 1)
    if at + head + size > len(raw) or comp not in (0, 1) or lv[0][1:] != (0.0, 1):
        raise SsfError("sphere body: layout (%d + %d + %d bytes of %d)" % (at, head, size, len(raw)))
    return {"head": head, "size": size, "compressed": comp, "depth": depth, "center": v[4:7],
            "mass_center": v[7:10], "inertia": v[10:19], "inv_inertia": v[19:28], "levels": lv,
            "bits": raw[at:at + head + size]}


def decode_bodies(raw, count):
    """An index entry's trees, back to back (count of them); every byte accounted for."""
    out, p = [], 0
    for _ in range(count):
        b = decode_body(raw[p:])
        out.append(b)
        p += len(encode_body(b))
    if p != len(raw):
        raise SsfError("sphere bodies: %d of %d bytes" % (p, len(raw)))
    return out


def encode_body(b):
    return BODY_HEAD.pack(b["head"], b["size"], b["compressed"], b["depth"], *b["center"], *b["mass_center"],
                          *b["inertia"], *b["inv_inertia"]) + b"".join(LEVEL.pack(*x) for x in b["levels"]) + \
        b["bits"]


def record_type(rec):
    return struct.unpack_from("<i", rec, 0)[0]


def decode_cmodel(data, o, size, count):
    """A collision model: count meshes (parts) back to back, each 16-aligned."""
    out, p = [], o
    for _ in range(count):
        m = decode_mesh(data, p)
        out.append(m)
        p += m["size"]
    if p - o != size:
        raise SsfError("collision model at 0x%x: %d bytes, the index says %d" % (o, p - o, size))
    return out


def decode_mesh(data, o):
    """A collision mesh: u32 triangles, u32 vertices, u32 pad (the zero bytes after the indices), i32[3] per
    triangle, zeros to 16, f32[4] per vertex (x, y, z, 1; cm, the model's space), f32[4] per triangle (the unit
    normal of (a, b, c) right-handed, 0)."""
    nt, nv, pad = struct.unpack_from("<3I", data, o)
    faces = [struct.unpack_from("<3i", data, o + 12 + 12 * i) for i in range(nt)]
    vo = o + 12 + 12 * nt + pad
    verts = [struct.unpack_from("<4f", data, vo + 16 * i) for i in range(nv)]
    norms = [struct.unpack_from("<4f", data, vo + 16 * nv + 16 * i) for i in range(nt)]
    if vo % 16 or pad > 12:
        raise SsfError("collision mesh at 0x%x: layout" % o)
    return {"faces": faces, "verts": verts, "normals": norms, "pad": pad, "size": vo + 16 * (nv + nt) - o}


def encode_mesh(m):
    nt = len(m["faces"])
    out = struct.pack("<3I", nt, len(m["verts"]), m["pad"]) + b"".join(struct.pack("<3i", *f) for f in m["faces"])
    out += bytes(m["pad"])
    return out + b"".join(struct.pack("<4f", *v) for v in m["verts"] + m["normals"])


def encode(s, size):
    buf = bytearray(size)
    t = s["tables"]
    HEAD.pack_into(buf, 0, *s["head"], *[x for name in TABLES for x in t[name]])

    def put(name, st, rows):
        for i, r in enumerate(rows):
            st.pack_into(buf, t[name][1] + st.size * i, *r)
    put("slots", SLOT, s["slots"])
    put("bodies", BLOB, s["body_index"])
    put("meshes", BLOB, s["mesh_index"])
    put("effects", EFFECT, s["effect_index"])
    put("events", EVENT, [(c, o, nm) for c, o, _, nm in s["events"]])
    put("records", RECORD, s["records"])
    put("instances", struct.Struct("<i"), [(x,) for x in s["instances"]])
    put("splines", RAIL, s["rails"])
    for (c, o), recs in list(zip(s["effect_index"], s["effects"])) + \
            [((c, o), recs) for (c, o, _, _), recs in zip(s["events"], s["event_records"])]:
        raw = b"".join(recs)
        buf[s["stream_at"] + o:s["stream_at"] + o + len(raw)] = raw
    for (o, n, _), cm in zip(s["mesh_index"], s["meshes"]):
        buf[o:o + n] = b"".join(encode_mesh(m) for m in cm)
    for (o, n, _), b in zip(s["body_index"], s["bodies"]):
        buf[o:o + n] = b"".join(encode_body(x) for x in b)
    return bytes(buf)


def roundtrip(data):
    s = decode(data)
    return {"ssf": encode(s, len(data)) == data}


# Mode event records (round AK, TRICKY.md 49): type 7 applies an effect to an instance (the mode lists' effects set
# state 2: the instance hidden), type 25 sets a SPLINE's (a rail's) bit 0 (its value: 0 off, else on), type 21 runs
# another event. SLUS_203.26: the effect dispatcher 0x13bfe0 (jump table 0x36b630) sends 25 to 0x149030, which keeps
# (spline, value) in a 128-entry table ("RailMan") and sets or clears bit 0 of the word at +24 of the record
# 0x2609b0 -> 0x254b20 returns: the PBD's table 7 (count at header +32, offset +92), 40-byte records = the splines;
# type 7's 0x254a28 reads table 2, 256-byte records = the instances. Every world's type-25 indices are below its
# spline count (Garibaldi's highest 168 of 169 splines).
R_INSTANCE, R_SPLINE, R_CALL = 7, 25, 21


def mode_lists(s):
    """{mode event: {"instances": the instances its type-7 records hide, "splines": the splines its type-25 records
    switch off, "on": those they switch on, "other": {other record type: count}}} for RaceMode / ShowoffMode /
    FreerideMode, following their type-21 calls (e.g. HideRace / HideShowOff on Garibaldi) [the names' meaning: the
    sets checked against the modes' names in TRICKY.md 9.4]."""
    by_name = {nm: k for k, (_, _, nm, _) in enumerate(s["events"])}
    out = {}
    for mode in ("RaceMode", "ShowoffMode", "FreerideMode"):
        lists = {"instances": set(), "splines": set(), "on": set(), "other": {}}
        todo, seen = [by_name[mode]] if mode in by_name else [], set()
        while todo:
            ev = todo.pop()
            if ev in seen:
                continue
            seen.add(ev)
            for r in s["event_records"][ev]:
                typ, size, arg = struct.unpack_from("<3i", r)
                if typ == R_CALL:
                    todo.append(arg)
                elif typ == R_INSTANCE:
                    lists["instances"].add(arg)
                elif typ == R_SPLINE and size >= 16:
                    lists["on" if struct.unpack_from("<i", r, 12)[0] else "splines"].add(arg)
                else:
                    lists["other"][typ] = lists["other"].get(typ, 0) + 1
        out[mode] = lists
    return out


def chain_rails(s):
    """{spline: {value}} of the type-25 records in the effect chains (Mesa's effect 221: splines 88 and 87 on, 3.56 s
    after its owner's hit; round AK2). Tricky's loader (0x25f8a4) starts every spline in its SSF word's state (the
    disc's grind rails: on); a mode event switches some off at the mode's start, a chain later (0x149030)."""
    out = {}
    for recs in s["effects"]:
        for r in recs:
            if record_type(r) == R_SPLINE and len(r) >= 16:
                k, v = struct.unpack_from("<2i", r, 8)
                out.setdefault(k, set()).add(int(v != 0))
    return out


def mode_hidden(s):
    """{mode event: (the instances it hides, {other record type: count})} (mode_lists' instances; type 25 names
    splines, not instances: round AK)."""
    return {mode: (m["instances"], m["other"]) for mode, m in mode_lists(s).items()}
