"""Track import T2, the Tricky side: models, instances, collision, rails and the sky's geometry onto the Track IR
schema 1.1 (notes/tracks/IR.md section 11; the formats: TRICKY.md section 9). Standard library only.

build(world, out, tex_base, unsupported) adds the materials and the sky's geometry to `out` (an ir.IR) and returns
{file name: bytes} of the 1.1 chunks; write_v11() lays them next to what ir.write() wrote and lists them in the
manifest (until tools/tracks/ir.py knows the 1.1 kinds).
"""
import json
import math
import re
import struct
from collections import Counter

import mesh
import pbd
import ssf

VERTEX = struct.Struct("<8f")
INSTANCE = struct.Struct("<16ffiiiBBBBI")
assert INSTANCE.size == 0x58
CHUNKS_V11 = {"models.json": ("models", "render"), "vertices.bin": ("vertices", "render"),
              "instances.bin": ("instances", "sim"), "colors.bin": ("colors", "render"),
              "collision.json": ("collision", "sim"), "cvertices.bin": ("cvertices", "sim"),
              "cfaces.bin": ("cfaces", "sim"), "rails.json": ("rails", "sim")}
MATERIAL_ALPHA = 0x60000        # PBD material flags: 0x20000 / 0x40000 on every texture with alpha (TRICKY.md 9.5)
# Tricky's rail surfaces (the SSF spline words) -> the IR enum; provisional (TRICKY.md 9.5)
RAIL_SURFACE = {13: 10, 12: 9, 5: 4, 1: 0}
MODE_BITS = {"FreerideMode": 1, "RaceMode": 2, "ShowoffMode": 4}     # IR: bit 0 freeride, 1 race, 2 freestyle
CMESH_MAX = 256                 # IR: vertices per collision mesh (SSX 3's u8 face indices)


class ObjectsError(ValueError):
    pass


def _mul(a, b):
    return [sum(a[4 * r + k] * b[4 * k + c] for k in range(4)) for r in range(4) for c in range(4)]


def _model_ir(m, mats_global, data, md, sid):
    """One PBD model -> (IR model, [(pos, uv, normal)] in model order, [model-space normal] for baking)."""
    nodes, verts, bake_n = [], [], []
    world_m = []
    for k, ob in enumerate(m["objects"]):
        if ob["parent"] >= k:
            raise ObjectsError("%s: object %d's parent %d" % (sid, k, ob["parent"]))
        at = None if ob["matrix"] == -1 else m["table"] + pbd.OBJECT.size * k + ob["matrix"]
        local = list(m["matrices"][at]) if at is not None else None
        ident = [1.0 if r == c else 0.0 for r in range(4) for c in range(4)]
        wm = _mul(local or ident, world_m[ob["parent"]]) if ob["parent"] >= 0 else (local or ident)
        world_m.append(wm)
        parts = []
        lod = ob["lods"][0]
        if lod:
            for r in m["lods"][m["table"] + pbd.OBJECT.size * k + lod]["meshes"]:
                dec = mesh.decode(data, md, r)
                if r["material"] >= len(mats_global):
                    raise ObjectsError("%s: mesh material %d of %d" % (sid, r["material"], len(mats_global)))
                strips = []
                first = len(verts)
                for st, vs in mesh.vertices(dec, m["scale"]):
                    if min(st) < 3:
                        raise ObjectsError("%s: a strip of %d vertices" % (sid, min(st)))
                    strips += st
                    for pos, uv, nm in vs:
                        verts.append((pos, uv, nm))
                        bake_n.append(tuple(sum(nm[i] * wm[4 * i + c] for i in range(3)) for c in range(3)))
                parts.append({"material": r["material"], "first": first, "strips": strips})
        nodes.append({"parent": ob["parent"], "matrix": None if local is None else [_h(x) for x in local],
                      "anim": None, "parts": parts})
    return {"materials": mats_global, "nodes": nodes, "anim_time": _h(0.0)}, verts, bake_n


def _h(x):
    return struct.pack(">f", x).hex()


def _bake(inst, normals):
    """Tricky's per-instance lighting baked per vertex (PS2 scale, 0x80 = 1.0): ambient + sum over the three lights
    of max(0, n . d_i) x colour_i, clamped to 255 [I: the VU1 lighting the matrices are laid out for]."""
    d, c = inst["light_dirs"], inst["light_colours"]
    dirs = [(d[i], d[4 + i], d[8 + i]) for i in range(3)]
    cols = [c[4 * i:4 * i + 3] for i in range(3)]
    amb = c[12:15]
    out = bytearray()
    for n in normals:
        rgb = list(amb)
        for dv, cv in zip(dirs, cols):
            k = n[0] * dv[0] + n[1] * dv[1] + n[2] * dv[2]
            if k > 0:
                rgb = [rgb[j] + k * cv[j] for j in range(3)]
        out += bytes([max(0, min(255, int(round(v)))) for v in rgb] + [0x80])
    return out


def ssx3_face(f):
    """A Tricky collision face in SSX 3's winding. Tricky stores the outward normal (b - a) x (c - a); SSX 3 derives
    (c - a) x (b - a) (IR.md 11.3), so the face is re-wound (a, c, b). Copied unchanged, every normal pointed inward
    and a rider who met a rock passed into it and stayed inside (COMPILER.md 7.5, round T2C)."""
    return (f[0], f[2], f[1])


def _split_cmesh(faces, verts):
    """Greedy split of one SSF mesh into pieces of <= CMESH_MAX vertices: [(vertex list, faces local)]."""
    pieces, cur_v, cur_f, where = [], [], [], {}
    for f in faces:
        new = [v for v in dict.fromkeys(f) if v not in where]
        if len(cur_v) + len(new) > CMESH_MAX:
            pieces.append((cur_v, cur_f))
            cur_v, cur_f, where = [], [], {}
            new = list(dict.fromkeys(f))
        for v in new:
            where[v] = len(cur_v)
            cur_v.append(verts[v])
        cur_f.append(tuple(where[v] for v in f))
    if cur_f:
        pieces.append((cur_v, cur_f))
    return pieces


def _inv_cm(seg):
    """The segment's inverse arc-length cubic converted from metres to cm (E1), or None when it misses the
    validator's thresholds (the compiler then fits it)."""
    i0, i1, i2, i3 = seg["inv_m"]
    inv = [i0 / 1e6, i1 / 1e4, i2 / 1e2, i3]
    inv = [struct.unpack("<f", struct.pack("<f", x))[0] for x in inv]
    L = seg["length"]

    def u(dd):
        return ((inv[0] * dd + inv[1]) * dd + inv[2]) * dd + inv[3]
    pts = [u(L * k / 16) for k in range(17)]
    if abs(pts[0]) > 0.05 or abs(pts[-1] - 1) > 0.3 or any(b <= a for a, b in zip(pts, pts[1:])):
        return None
    return inv


SHOWOFF_RAIL = re.compile(r"^Spline_RailMetal_?ShowOff_\d+$")    # the name fallback for a rail's modes


def build(world, out, tex_base, unsupported, names=None, spline_names=None):
    import ir as irmod
    code, up = world.info["code"], world.name
    data, sky = world.member(".pbd"), world.member("_sky.pbd")
    h, hs = pbd.header(data), pbd.header(sky)
    n_img, n_sky = tex_base["%s_L.ssh" % code] - tex_base["%s.ssh" % code], len(out.sky["textures"])
    s = ssf.decode(world.member(".ssf"))
    prov = out.provenance
    for k in ("models", "instances", "collision", "rails"):
        prov.setdefault(k, [])

    # materials: the course's, then the sky's
    mat_base = {}
    for tag, d, hh, tb, ntex in (("PBD", data, h, tex_base["%s.ssh" % code], n_img),
                                 ("SKY.PBD", sky, hs, tex_base["%s_sky.ssh" % code], n_sky)):
        mat_base[tag] = len(out.materials)
        for i, m in enumerate(pbd.materials(d, hh)):
            sid = "tricky:%s_%s:material:%d" % (up, tag, i) if tag != "PBD" else "tricky:%s.PBD:material:%d" % (up, i)
            if not 0 <= m["texture"] < ntex:
                raise ObjectsError("%s: texture %d of %d" % (sid, m["texture"], ntex))
            out.materials.append({"texture": tb + m["texture"], "texture2": -1, "clamp_u": False, "clamp_v": False,
                                  "blend": "cutout" if m["flags"] & MATERIAL_ALPHA else "opaque", "reflect": False})
            prov["materials"].append({"id": sid, "src": {"id": i, "flags": m["flags"], "texture_hi": m["texture_hi"],
                                                         "flipbook": m["flipbook"]}})
            if m["texture_hi"] != 0xFFFF:
                unsupported.append({"source": sid, "what": "a second texture (%d): not mapped (texture2 -1)"
                                    % m["texture_hi"]})
    flips = [m for m in pbd.materials(data, h) if m["flipbook"] != -1]
    if flips:
        unsupported.append({"source": "tricky:%s.PBD:table:texture_flipbooks" % up,
                            "what": "%d texture flipbooks on %d materials: drawn with their first texture (T6)"
                                    % (h["counts"]["texture_flipbooks"], len(flips))})

    # models: the course's, then the sky's
    models_ir, verts, bake_n, nverts = [], [], [], []
    anim_objects = 0
    for tag, d, hh in (("PBD", data, h), ("SKY.PBD", sky, hs)):
        ms, _ = pbd.models(d, hh)
        blocks, _ = pbd.counted_lists(d, hh["offsets"]["material_blocks"], hh["counts"]["material_blocks"])
        md = hh["offsets"]["mesh_data"]
        for i, m in enumerate(ms):
            sid = "tricky:%s_%s:model:%d" % (up, tag, i) if tag != "PBD" else "tricky:%s.PBD:model:%d" % (up, i)
            mats = [mat_base[tag] + x for x in blocks[i]]
            mir, vs, bn = _model_ir(m, mats, d, md, sid)
            base = len(verts)
            for node in mir["nodes"]:
                for p in node["parts"]:
                    p["first"] += base
            models_ir.append(mir)
            verts += vs
            bake_n.append(bn)
            nverts.append(len(vs))
            anim_objects += len(m["anims"])
            prov["models"].append({"id": sid, "src": {"objects": len(m["objects"]), "w_10": m["w_10"],
                                                      "w_14": m["w_14"], "lod_word": sorted(
                                                          set(lod["w_24"] for lod in m["lods"].values()))}})
    sky_model = len(models_ir) - 1
    if anim_objects:
        unsupported.append({"source": "tricky:%s.PBD:models:animations" % up,
                            "what": "%d animated objects (raw blocks kept; drawn at rest): T5" % anim_objects})

    # collision models: every SSF model (index = the SSF's), each mesh split to <= 256 vertices
    cmodels, cverts, cfaces, pieces_of = [], [], [], []
    n_cv = n_cf = 0
    for k, cm in enumerate(s["meshes"]):
        meshes, per_part = [], []
        for part in cm:
            pcs = _split_cmesh(part["faces"], [v[:3] for v in part["verts"]])
            per_part.append(len(pcs))
            for pv, pf in pcs:
                meshes.append({"first": n_cv, "count": len(pv), "faces": n_cf, "nfaces": len(pf)})
                cverts += [tuple(v) for v in pv]
                cfaces += [ssx3_face(f) for f in pf]
                n_cv += len(pv)
                n_cf += len(pf)
        cmodels.append({"kind": "mesh", "meshes": meshes})
        pieces_of.append(per_part)
        prov["collision"].append({"id": "tricky:%s.SSF:collision:%d" % (up, k), "src": {"parts": len(cm)}})
    split = sum(1 for p in pieces_of for x in p if x > 1)
    # the sphere bodies: SSX 3's packed octree, one IR model per SSF body entry (index = len(meshes) + the SSF's)
    body_base = len(cmodels)
    for k, trees in enumerate(s["bodies"]):
        cmodels.append({"kind": "octree", "trees": [{
            "depth": t["depth"], "compressed": t["compressed"], "center": [_h(x) for x in t["center"]],
            "mass_center": [_h(x) for x in t["mass_center"]], "inertia": [_h(x) for x in t["inertia"]],
            "inv_inertia": [_h(x) for x in t["inv_inertia"]],
            "levels": [[_h(r), _h(o), i] for r, o, i in t["levels"]], "head": t["head"], "size": t["size"],
            "bits": t["bits"].hex()} for t in trees]})
        prov["collision"].append({"id": "tricky:%s.SSF:body:%d" % (up, k), "src": {"trees": len(trees)}})

    # collision records: one per SSF record (index = the SSF's)
    records, kinds_body, kinds_trigger = [], Counter(), Counter()
    users = {}
    for n, r in enumerate(s["instances"]):
        users.setdefault(r, []).append(n)

    def kind(n):
        return re.sub(r"_\d+$", "", names.get(n, "instance %d" % n)) if names else "instance"
    for k, (bounce, grip, z0, flags, scr, method, model, slots, z1) in enumerate(s["records"]):
        part = {"surface": -1, "bounce": _h(bounce), "grip": _h(grip),
                "wall": bool(flags & ssf.FLAG_SOLID) and bounce > 0}
        if method == ssf.METHOD_MESH and flags & ssf.FLAG_SOLID:
            parts = [dict(part) for x in pieces_of[model] for _ in range(x)]
            records.append({"method": "mesh", "model": model, "parts": parts})
        elif method == ssf.METHOD_BODY and flags & ssf.FLAG_SOLID:
            kinds_body.update(kind(n) for n in users.get(k, []))
            records.append({"method": "spheres", "model": body_base + model,
                            "parts": [dict(part) for _ in s["bodies"][model]]})
        elif method == ssf.METHOD_BOX and flags & ssf.FLAG_SOLID:
            records.append({"method": "box", "model": -1, "parts": [part]})
        else:
            if method != ssf.METHOD_NONE:
                kinds_trigger.update(kind(n) for n in users.get(k, []))
            records.append({"method": "none", "model": -1, "parts": [dict(part, bounce=_h(0.0), wall=False)]})
    if kinds_trigger:
        unsupported.append({"source": "tricky:%s.SSF:triggers" % up,
                            "what": "trigger volumes (no solid bit; pickups, boosts, reset zones): no collision, "
                                    "T5 behaviours: %s" % ", ".join("%s x%d" % kv
                                                                     for kv in sorted(kinds_trigger.items()))})

    # instances
    hidden = ssf.mode_hidden(s)
    inst_out, colors, skipped = [], bytearray(), Counter()
    n_inst = n_col = 0
    pinst = pbd.table(data, "instances", pbd.decode_instance, pbd.INSTANCE.size, h)
    if len(s["instances"]) != len(pinst):
        raise ObjectsError("tricky:%s.SSF: %d instance records for %d instances" % (up, len(s["instances"]),
                                                                                    len(pinst)))
    inst_modes = []
    for n, ins in enumerate(pinst):
        sid = "tricky:%s.PBD:instance:%d" % (up, n)
        rec = s["records"][s["instances"][n]]
        modes = 7
        for mode, (hid, other) in hidden.items():
            if n in hid:
                modes &= ~MODE_BITS[mode]
        inst_modes.append(modes)
        drawn = bool(rec[3] & ssf.FLAG_DRAWN)
        col = s["instances"][n]
        if not drawn and records[col]["method"] in ("none", "box"):
            skipped[kind(n)] += 1
            continue
        if modes == 0:
            skipped[kind(n) + " (hidden in every mode)"] += 1
            continue
        if ins["model"] != ins["model2"] or not 0 <= ins["model"] < sky_model:
            raise ObjectsError("%s: model %d / %d" % (sid, ins["model"], ins["model2"]))
        cidx = -1
        if drawn:
            cidx = n_col
            colors += _bake(ins, bake_n[ins["model"]])
            n_col += nverts[ins["model"]]
        inst_out.append((*ins["matrix"], 1.0, ins["model"] if drawn else -1, cidx, col, 0, 0, modes, 0, 0))
        prov["instances"].append({"id": sid, "src": {"record": col, "flags": rec[3], "next": ins["next"],
                                                     "prev": ins["prev"]}})
        n_inst += 1
    # the sky: one section-1 instance of the sky model, unlit (0x80)
    ident = [1.0 if r == c else 0.0 for r in range(4) for c in range(4)]
    inst_out.append((*ident, 1.0, sky_model, n_col, -1, 1, 0, 7, 0, 0))
    colors += bytes([0x80] * 4 * nverts[sky_model])
    prov["instances"].append({"id": "tricky:%s_SKY.PBD:model:0" % up, "src": {"sky": 1}})
    n_inst += 1
    if skipped:
        unsupported.append({"source": "tricky:%s.PBD:instances:hidden" % up,
                            "what": "instances neither drawn nor solid, not emitted (T5 triggers): %s"
                                    % ", ".join("%s x%d" % kv for kv in sorted(skipped.items()))})
    chains = sum(1 for i in pinst if i["prev"] == -1 and i["next"] != -1)
    if chains:
        unsupported.append({"source": "tricky:%s.PBD:instances:chains" % up,
                            "what": "%d linked instance chains (next / prev words): kept in provenance" % chains})

    # rails
    rails, null_inv, name_modes = [], 0, 0
    segs = pbd.table(data, "segments", pbd.decode_segment, pbd.SEGMENT.size, h)
    boxes = [(i["box"], inst_modes[n]) for n, i in enumerate(pinst)]
    for k, sp in enumerate(pbd.table(data, "splines", pbd.decode_spline, pbd.SPLINE.size, h)):
        sid = "tricky:%s.PBD:spline:%d" % (up, k)
        a, b, surf = s["rails"][k]
        grind = (a, b) == (1, 1)
        if grind and surf not in RAIL_SURFACE:
            raise ObjectsError("%s: rail surface %d not in the table" % (sid, surf))
        restricted = [md for bx, md in boxes if md != 7 and all(bx[i] - 50 <= sp["box"][i] and
                                                                sp["box"][3 + i] <= bx[3 + i] + 50 for i in range(3))]
        modes, source = 0, "instances" if restricted else "default"
        for md in restricted:
            modes |= md
        if not modes and spline_names and SHOWOFF_RAIL.match(spline_names.get(k, "")):
            modes, source = MODE_BITS["ShowoffMode"], "name"
            name_modes += 1
        modes = modes or 7
        out_segs = []
        for j in range(sp["count"]):
            sg = segs[sp["first"] + j]
            if sg["spline"] != k:
                raise ObjectsError("%s: segment %d belongs to spline %d" % (sid, sp["first"] + j, sg["spline"]))
            inv = _inv_cm(sg)
            null_inv += inv is None
            coef = [x for r in sg["rows"] for x in r[:3]]
            out_segs.append({"coef": [_h(x) for x in coef], "length": _h(sg["length"]),
                             "inv": None if inv is None else [_h(x) for x in inv]})
        rails.append({"grind": grind, "handplant": False, "surface": RAIL_SURFACE.get(surf, -1) if grind else -1,
                      "active": True, "modes": modes, "segments": out_segs})
        prov["rails"].append({"id": sid, "src": {"words": [a, b], "surface": surf, "modes_from": source}})

    # the sky's geometry: the section-1 instance
    out.sky["geometry"] = "instances"
    out.sky["materials"] = sorted(set(models_ir[sky_model]["materials"]))
    unsupported[:] = [u for u in unsupported if not u["source"].startswith("tricky:%s_SKY.PBD:models" % up)]
    for k, o, c, span, rs in pbd.table_spans(data, h):
        if k in ("instances", "materials", "material_blocks", "lights", "splines", "segments", "model_pointers",
                 "models", "mesh_data", "texture_flipbooks"):
            unsupported[:] = [u for u in unsupported if u["source"] != "tricky:%s.PBD:table:%s" % (up, k)]
        else:
            for u in unsupported:
                if u["source"] == "tricky:%s.PBD:table:%s" % (up, k):
                    u["what"] = u["what"].replace("not imported in T1", "not imported").replace(
                        "T2 (objects) or later", "particles: T6; the name hash: not needed")
    effect_types = Counter(ssf.record_type(r) for recs in s["effects"] for r in recs)
    unsupported.append({"source": "tricky:%s.SSF:effects" % up,
                        "what": "%d effects, %d events, %d slot sets; record types %s: T5 behaviours"
                                % (len(s["effects"]), len(s["events"]), len(s["slots"]),
                                   ", ".join("%d x%d" % kv for kv in sorted(effect_types.items())))})
    unsupported.append({"source": "tricky:%s.PBD:table:lights" % up,
                        "what": "%d lights: used through each instance's baked light matrices, not imported"
                                % h["counts"]["lights"]})
    unsupported.append({"source": "tricky:%s.LTG" % up,
                        "what": "the spatial grid with its mode lists: not read (the SSF's mode events give the "
                                "modes)"})

    data = {"models": models_ir, "vertices": [(*p, *uv, *nm) for p, uv, nm in verts], "instances": inst_out,
            "colors": bytes(colors), "collision": {"models": cmodels, "records": records}, "cvertices": cverts,
            "cfaces": cfaces, "rails": rails}
    stats = {"models": len(models_ir), "vertices": len(verts), "instances": n_inst, "colors": len(colors) // 4,
             "cmodels": len(cmodels), "cvertices": n_cv, "cfaces": n_cf, "split_parts": split,
             "records": len(records), "octrees": len(s["bodies"]), "body_users": dict(kinds_body),
             "rails": len(rails), "null_inv": null_inv, "mode_rails": sum(1 for r in rails if r["modes"] != 7),
             "name_mode_rails": name_modes, "materials": len(out.materials)}
    return data, stats


def files_v11(data):
    """{file name: bytes} of the 1.1 chunks (IR.md 11), as tools/tracks/ir.py 1.1 writes them."""
    import ir as irmod
    return {
        "models.json": irmod.canonical_json({"models": data["models"]}),
        "vertices.bin": irmod.pack_chunk("vertices", VERTEX.size, b"".join(VERTEX.pack(*v) for v in data["vertices"])),
        "instances.bin": irmod.pack_chunk("instances", INSTANCE.size,
                                          b"".join(INSTANCE.pack(*i) for i in data["instances"])),
        "colors.bin": irmod.pack_chunk("colors", 4, data["colors"]),
        "collision.json": irmod.canonical_json(data["collision"]),
        "cvertices.bin": irmod.pack_chunk("cvertices", 12, b"".join(struct.pack("<3f", *v) for v in data["cvertices"])),
        "cfaces.bin": irmod.pack_chunk("cfaces", 6, b"".join(struct.pack("<3H", *f) for f in data["cfaces"])),
        "rails.json": irmod.canonical_json({"rails": data["rails"]}),
    }


def write(ir_, out_dir):
    """Writes the IR: through tools/tracks/ir.py when it knows schema 1.1 (IR.has_objects), else ir.write() and then
    the 1.1 chunks laid next to it (write_v11). Returns the manifest's sha256."""
    import hashlib
    import ir as irmod
    from pathlib import Path
    if hasattr(ir_, "has_objects"):
        for k, v in ir_.v11.items():
            setattr(ir_, k, v)
        irmod.write(ir_, out_dir)
        return hashlib.sha256((Path(out_dir) / "manifest.json").read_bytes()).hexdigest()
    irmod.write(ir_, out_dir)
    return write_v11(out_dir, files_v11(ir_.v11))


def write_v11(out_dir, files):
    """Writes the 1.1 chunks and lists them in manifest.json (schema 1.1.0); returns the manifest's sha256."""
    import hashlib
    import ir as irmod
    from pathlib import Path
    out_dir = Path(out_dir)
    man = json.loads((out_dir / "manifest.json").read_bytes())
    for n, b in files.items():
        (out_dir / n).write_bytes(b)
        man["chunks"].append({"name": n, "kind": CHUNKS_V11[n][0], "class": CHUNKS_V11[n][1],
                              "sha256": hashlib.sha256(b).hexdigest(), "size": len(b)})
    man["chunks"].sort(key=lambda c: c["name"])
    man["schema"] = "1.1.0"
    raw = irmod.canonical_json(man)
    (out_dir / "manifest.json").write_bytes(raw)
    return hashlib.sha256(raw).hexdigest()


# ---- check and survey: the claims of TRICKY.md section 9 ----------------------------------------------------------

def check(world, claim):
    """Runs every T2 claim tagged "check" in TRICKY.md 9 on the disc."""
    code = world.info["code"]
    for suf in (".pbd", "_sky.pbd"):
        d = world.member(suf)
        h = pbd.header(d)
        rt = pbd.object_roundtrip(d)
        claim(all(rt.values()), "PBD %s%s: object tables round trip (%s)" % (code, suf, ", ".join(sorted(rt))))
        ok, cover, md = True, [], h["offsets"]["mesh_data"]
        ms, _ = pbd.models(d, h)
        for m in ms:
            for lod in m["lods"].values():
                for r in lod["meshes"]:
                    dec = mesh.decode(d, md, r)
                    ok &= mesh.encode(dec, r, d, md) == d[md + r["offset"]:md + r["offset"] + r["length"]]
                    cover.append((r["offset"], r["length"]))
        cover = sorted(set(cover))
        tiled = cover[0][0] == 0 and all(a[0] + a[1] == b[0] for a, b in zip(cover, cover[1:])) and \
            cover[-1][0] + cover[-1][1] == len(d) - md
        claim(ok, "PBD %s%s: %d mesh packets re-encode from their decoded values" % (code, suf, len(cover)))
        claim(tiled, "PBD %s%s: the packets tile the mesh data exactly" % (code, suf))
        claim(all(len(set(o["lods"])) == 1 for m in ms for o in m["objects"]),
              "PBD %s%s: every object's three LOD offsets are equal" % (code, suf))
    d = world.member(".pbd")
    h = pbd.header(d)
    md = h["offsets"]["mesh_data"]
    ms, _ = pbd.models(d, h)
    full = unit = True
    for m in ms:
        top = 0
        for lod in m["lods"].values():
            for r in lod["meshes"]:
                for b in mesh.decode(d, md, r)["batches"]:
                    top = max([top] + [abs(x) for p in b["pos"] for x in p])
                    unit &= all(abs(math.sqrt(sum(x * x for x in n)) - 32767) < 40 for n in b["normal"])
        full &= top >= 32700
    claim(full, "models: every model's positions reach the int16 range on some axis (scale = the half extent)")
    claim(unit, "models: every normal is unit length (1.15)")
    ins = pbd.table(d, "instances", pbd.decode_instance, pbd.INSTANCE.size, h)
    claim(all(abs(math.sqrt(sum(i["matrix"][4 * r + c] ** 2 for c in range(3))) - 1) < 1e-3 for i in ins for r in
              range(3)) and all(i["matrix"][3::4] == (0.0, 0.0, 0.0, 1.0) for i in ins),
          "instances: rotation rows unit length (no scale), last column (0, 0, 0, 1)")
    claim(all(i["model"] == i["model2"] for i in ins) and all(-1 in (i["next"], i["prev"]) or
                                                              ins[i["next"]]["prev"] == n for n, i in enumerate(ins)),
          "instances: the model words agree; next / prev form linked chains")
    segs = pbd.table(d, "segments", pbd.decode_segment, pbd.SEGMENT.size, h)
    worst_m = worst_cm = 0.0
    for sg in segs:
        i0, i1, i2, i3 = sg["inv_m"]
        for scale, store in ((100.0, "m"), (1.0, "cm")):
            dd = sg["length"] / scale
            err = abs(((i0 * dd + i1) * dd + i2) * dd + i3 - 1)
            if store == "m":
                worst_m = max(worst_m, err)
            else:
                worst_cm = max(worst_cm, err)
    claim(worst_m < 0.3 < 1000 < worst_cm, "E1: the inverse arc-length cubic takes metres (|u(L)-1| %.3f in m, "
                                            "%.3g in cm)" % (worst_m, worst_cm))
    raw = world.member(".ssf")
    claim(ssf.roundtrip(raw)["ssf"], "SSF %s.ssf: byte-identical round trip (meshes, bodies, effects decoded)" % code)
    s = ssf.decode(raw)
    claim(len(s["instances"]) == len(ins) and len(s["rails"]) == h["counts"]["splines"],
          "SSF: one record word per PBD instance, one rail word per spline")
    rh = True
    for cm in s["meshes"]:
        for m in cm:
            for f, n in zip(m["faces"], m["normals"]):
                a, b, c = (m["verts"][x] for x in f)
                u = [b[k] - a[k] for k in range(3)]
                v = [c[k] - a[k] for k in range(3)]
                x = [u[1] * v[2] - u[2] * v[1], u[2] * v[0] - u[0] * v[2], u[0] * v[1] - u[1] * v[0]]
                ln = math.sqrt(sum(t * t for t in x)) or 1.0
                rh &= sum(x[k] / ln * n[k] for k in range(3)) > 0.99
    claim(rh, "SSF collision meshes: each stored normal is the unit (b - a) x (c - a)")
    rw = True
    for cm in s["meshes"]:
        for m in cm:
            for f, n in zip(m["faces"], m["normals"]):
                a, b, c = (m["verts"][x] for x in ssx3_face(f))
                u = [c[k] - a[k] for k in range(3)]
                v = [b[k] - a[k] for k in range(3)]
                x = [u[1] * v[2] - u[2] * v[1], u[2] * v[0] - u[0] * v[2], u[0] * v[1] - u[1] * v[0]]
                ln = math.sqrt(sum(t * t for t in x)) or 1.0
                rw &= sum(x[k] / ln * n[k] for k in range(3)) > 0.99
    claim(rw, "IR collision faces (re-wound): SSX 3's (c - a) x (b - a) is the stored normal")
    hid = ssf.mode_hidden(s)
    claim(not any(o for _, o in hid.values()), "SSF mode events: only hide (7, 25) and call (21) records")


def survey(disc):
    for name in ("ALASKA", "ALOHA", "ELYSIUM", "GARI", "MEGAPLE", "MERQUER", "MESA", "PIPE", "SNOW", "TRICK",
                 "UNTRACK", "SSXFE"):
        import cofb
        import refpack
        for member, raw in sorted(cofb.members(disc.read("DATA/MODELS/%s.BIG" % name)).items()):
            short = member.split("/")[-1]
            if short.endswith(".pbd"):
                d = refpack.unpack(raw)
                h = pbd.header(d)
                rt = pbd.object_roundtrip(d)
                md, n, ok = h["offsets"]["mesh_data"], 0, True
                for m in pbd.models(d, h)[0]:
                    for lod in m["lods"].values():
                        for r in lod["meshes"]:
                            dec = mesh.decode(d, md, r)
                            ok &= mesh.encode(dec, r, d, md) == d[md + r["offset"]:md + r["offset"] + r["length"]]
                            n += 1
                print("%-8s %-18s objects %s, %d packets %s" % (name, short, "ok" if all(rt.values()) else rt, n,
                                                                  "ok" if ok else "FAIL"))
            elif short.endswith(".ssf"):
                d = refpack.unpack(raw)
                s = ssf.decode(d)
                hid = ssf.mode_hidden(s)
                print("%-8s %-18s round trip %s; %d collision models (%d parts), %d bodies (%d trees); hidden: %s; "
                      "rails %s" % (name, short, "ok" if ssf.roundtrip(d)["ssf"] else "FAIL", len(s["meshes"]),
                                    sum(len(c) for c in s["meshes"]), len(s["bodies"]),
                                    sum(len(b) for b in s["bodies"]),
                                    " ".join("%s %d" % (k[:-4], len(v[0])) for k, v in hid.items()),
                                    dict(Counter(s["rails"]))))
