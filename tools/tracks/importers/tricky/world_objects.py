"""Track import T2, the Tricky side: models, instances, collision, rails and the sky's geometry onto the Track IR
schema 1.1 (docs/tracks/IR.md section 11; the formats: TRICKY.md section 9). Standard library only.

build(world, out, tex_base, unsupported) adds the materials and the sky's geometry to `out` (an ir.IR) and returns
{file name: bytes} of the 1.1 chunks; write_v11() lays them next to what ir.write() wrote and lists them in the
manifest (until tools/tracks/ir.py knows the 1.1 kinds).
"""
import json
import math
import re
import struct
from collections import Counter

import anim
import ltg
import mesh
import pbd
import ssf
import surfaces

VERTEX = struct.Struct("<8f")
INSTANCE = struct.Struct("<16ffiiiBBBBI")
assert INSTANCE.size == 0x58
CHUNKS_V11 = {"models.json": ("models", "render"), "vertices.bin": ("vertices", "render"),
              "instances.bin": ("instances", "sim"), "colors.bin": ("colors", "render"),
              "collision.json": ("collision", "sim"), "cvertices.bin": ("cvertices", "sim"),
              "cfaces.bin": ("cfaces", "sim"), "rails.json": ("rails", "sim")}
# PBD material flags (+64): Tricky files a mesh by them into its draw lists (0x1e2660; TRICKY.md 33): 0x40000 the
# depth-sorted list 2 (translucent, the IR's "translucent"), else 0x20000 list 1 (the alpha-tested cut-out), else
# list 0 (opaque); every texture with alpha has one of the two (TRICKY.md 9.5)
MATERIAL_CUTOUT, MATERIAL_TRANSLUCENT = 0x20000, 0x40000
NO_TEXTURE = 0xFFFF             # a PBD material's texture word when it has none (TRICKY.md 12)
SKY_AMBIENT = round(1.992 * 128)  # the sky's vertex colour: Tricky's sky node lights it with an ambient of 1.992
                                 # (SLUS_203.26 0x1c7a78; x 128 by 0x1ce140), 255 on the 0x80 scale (TRICKY.md 15.2)
# Tricky's rail surfaces (the SSF spline words) -> the IR enum; provisional (TRICKY.md 9.5)
RAIL_SURFACE = {13: 10, 12: 9, 5: 4, 1: 0}
# Tricky's rails have no handplant flag; SSX 3's own grind rails carry it (spline m_iFlags bit 1, the handplant probe's
# mask 2) by surface: metal 419 of 419, ice 16 of 16, wood 155 of 183, snow_packed 0 of 2 (sections ARA1, ASS1,
# DRA4, ERA5). A grind rail takes it when its SSX 3 surface is one of these (round T5F5b; FREESTYLE.md 11.6)
HANDPLANT_SURFACES = (10, 9, 4)    # metal, wood, ice
MODE_BITS = {"FreerideMode": 1, "RaceMode": 2, "ShowoffMode": 4}     # IR: bit 0 freeride, 1 race, 2 freestyle
# Round AK (TRICKY.md 49): the mode events' type-25 records switch splines (rails) off, not instances (ssf.mode_lists);
# importers before 49 hid the instances with those indices (the bars of Alaska's gate for lanes 0-2, Garibaldi's
# start stands, Merqury's start roof). The instances that reading hid and that a rider can touch (a solid or hit-taking
# record, or one with collision) keep that hiding while this holds: showing them changes the races (the user decides,
# TRICKY.md 49.3); the rest (drawn only) show in every mode Tricky shows them in.
HOLD_SPLINE_MISREAD = True
RIDE_UP = 0.7                   # a face whose normal's z is at least this (45 degrees) faces up
RIDE_SHARE = 0.5                # a collision piece with at least this share of its area facing up is ridden
RIDE_SURFACE = 0                # ... as snow_packed when nothing in the data names one (retail ARA1: 0 or 9) [I]
RIDE_PENDING = -2               # (a piece waiting for the rails' vote, ride_surfaces)
# A grating (round TRK, fork issue #90; TRICKY.md 48.1): Tricky's object records name StandardSnow (1) as their
# editor's default (Merqury's glass ramps and metal fences carry it too). A ridden object whose drawn materials are all
# cut-out (an open mesh: Tricky's alpha-tested draw list) with that word is a grating and rides as metal, as SSX
# (2000)'s Megaplex rides the same lap tube's end grate (endfangrating_: ride surface 13, its METAL sound). On the disc:
# Tokyo Megaplex's 4 Mdl_EndFan_Grating records, nothing else.
GRATING_WORD, GRATING_SURFACE = 1, 10      # Tricky's StandardSnow; the IR's metal
RAIL_NEAR, RAIL_ABOVE = 100.0, 300.0    # cm: a rail point over a piece's world box (+-1 m, and up to 3 m above)
CMESH_MAX = 256                 # IR: vertices per collision mesh (SSX 3's u8 face indices)


class ObjectsError(ValueError):
    pass


def _mul(a, b):
    return [sum(a[4 * r + k] * b[4 * k + c] for k in range(4)) for r in range(4) for c in range(4)]


def _blend(flags):
    """A PBD material's IR blend from its flags, in the order Tricky's draw tests them (0x1e2660: 0x40000 first)."""
    if flags & MATERIAL_TRANSLUCENT:
        return "translucent"
    return "cutout" if flags & MATERIAL_CUTOUT else "opaque"


def _model_ir(m, mats_global, data, md, sid):
    """One PBD model -> (IR model, [(pos, uv, normal)] in model order, [model-space normal] for baking, [the node's
    model-space matrix] per vertex)."""
    nodes, verts, bake_n, vwm = [], [], [], []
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
                        vwm.append(wm)
                        bake_n.append(tuple(sum(nm[i] * wm[4 * i + c] for i in range(3)) for c in range(3)))
                parts.append({"material": r["material"], "first": first, "strips": strips})
        nodes.append({"parent": ob["parent"], "matrix": None if local is None else [_h(x) for x in local],
                      "anim": None, "parts": parts})
    return {"materials": mats_global, "nodes": nodes, "anim_time": _h(0.0)}, verts, bake_n, vwm


def _inv3(m):
    """The inverse of a 3 x 3 matrix (row-major list of 9)."""
    a, b, c, d, e, f, g, h, i = m
    det = a * (e * i - f * h) - b * (d * i - f * g) + c * (d * h - e * g)
    return [(e * i - f * h) / det, (c * h - b * i) / det, (b * f - c * e) / det,
            (f * g - d * i) / det, (a * i - c * g) / det, (c * d - a * f) / det,
            (d * h - e * g) / det, (b * g - a * h) / det, (a * e - b * d) / det]


def _affine_inv(m):
    """The inverse of an affine 4 x 4 row-vector matrix (translation in the last row)."""
    li = _inv3([m[0], m[1], m[2], m[4], m[5], m[6], m[8], m[9], m[10]])
    t = [-(m[12] * li[c] + m[13] * li[3 + c] + m[14] * li[6 + c]) for c in range(3)]
    return [li[0], li[1], li[2], 0.0, li[3], li[4], li[5], 0.0, li[6], li[7], li[8], 0.0, t[0], t[1], t[2], 1.0]


def split_scale(matrix):
    """An instance matrix (row vectors, the scale folded into the rows) -> (the matrix with unit rotation rows, the
    row lengths). Tricky folds an instance's scale into its rows (TRICKY.md 12); the IR keeps it apart (IR.md 11)."""
    sc = [math.sqrt(sum(matrix[4 * r + c] ** 2 for c in range(3))) for r in range(3)]
    if min(sc) <= 0:
        raise ObjectsError("an instance matrix with a zero row")
    out = list(matrix)
    for r in range(3):
        for c in range(3):
            out[4 * r + c] = matrix[4 * r + c] / sc[r]
    return out, sc


def uniform(sc):
    """1 when the three row lengths are one scale (within 1e-3 of the largest), so the IR's uniform scale holds it."""
    return max(sc) - min(sc) <= 1e-3 * max(sc)


def scaled_vertices(verts, vwm, bake_n, sc):
    """A model's vertices with a non-uniform instance scale @p sc baked in (TRICKY.md 12): a vertex v of a node whose
    model-space matrix is W becomes v W S W^-1 (so that it lands where v W S does), its normal the inverse transpose,
    renormalized; the baking normals (model space) take S^-1."""
    out, bn = [], []
    s4 = [sc[0], 0.0, 0.0, 0.0, 0.0, sc[1], 0.0, 0.0, 0.0, 0.0, sc[2], 0.0, 0.0, 0.0, 0.0, 1.0]
    cache = {}
    for (pos, uv, nm), w in zip(verts, vwm):
        key = id(w)
        if key not in cache:
            a = _mul(_mul(w, s4), _affine_inv(w))
            cache[key] = (a, _inv3([a[0], a[1], a[2], a[4], a[5], a[6], a[8], a[9], a[10]]))
        a, ai = cache[key]
        p = tuple(pos[0] * a[c] + pos[1] * a[4 + c] + pos[2] * a[8 + c] + a[12 + c] for c in range(3))
        n = [nm[0] * ai[3 * c] + nm[1] * ai[3 * c + 1] + nm[2] * ai[3 * c + 2] for c in range(3)]
        ln = math.sqrt(sum(x * x for x in n)) or 1.0
        out.append((p, uv, tuple(x / ln for x in n)))
    for n in bake_n:
        n = [n[c] / sc[c] for c in range(3)]
        ln = math.sqrt(sum(x * x for x in n)) or 1.0
        bn.append(tuple(x / ln for x in n))
    return out, bn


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


def oriented_face(f, verts, normal):
    """A Tricky collision face (vertex indices @p f into @p verts) in SSX 3's winding, oriented by its stored @p normal
    (round T6A): re-wound (ssx3_face) when the normal is Tricky's (b - a) x (c - a), as on 98 % of faces; kept when
    it is the opposite (114 faces on Snowdream, 26 on Untracked: flood lights, snow blowers, bridge rails, a tree), so
    SSX 3's (c - a) x (b - a) is the stored normal either way; a degenerate face is re-wound."""
    a, b, c = (verts[x] for x in f)
    u = [b[k] - a[k] for k in range(3)]
    v = [c[k] - a[k] for k in range(3)]
    x = [u[1] * v[2] - u[2] * v[1], u[2] * v[0] - u[0] * v[2], u[0] * v[1] - u[1] * v[0]]
    return tuple(f) if sum(x[k] * normal[k] for k in range(3)) < 0 else ssx3_face(f)

def object_surface(word, sid):
    """[I] The IR surface of a collision record's surface word (TRICKY.md 12): Tricky's surface numbers, read as on
    rails (12 wood, 13 metal) where the rail table has the value, else as on patches (surfaces.TABLE)."""
    return RAIL_SURFACE[word] if word in RAIL_SURFACE else surfaces.lookup(word, sid)[0]


def ride_surfaces(records, cmodels, cverts, inst_out, rail_pts, ride):
    """The surface of each piece left RIDE_PENDING (mostly facing up, its record naming none): the grind rails over
    the piece's world box (RAIL_NEAR) at the record's instances vote with their surface (a bridge's or a stair's
    rails); with no rail over any, RIDE_SURFACE (the fallback, counted). Parts are replaced, never edited in place
    (a scaled variant's record shares its source's)."""
    users = {}
    for t in inst_out:
        users.setdefault(t[19], []).append(t)
    for k, rec in enumerate(records):
        if rec["method"] != "mesh" or all(p["surface"] != RIDE_PENDING for p in rec["parts"]):
            continue
        votes = Counter()
        for t in users.get(k, []):
            m, sc = t[:16], t[16]
            for p, me in zip(rec["parts"], cmodels[rec["model"]]["meshes"]):
                if p["surface"] != RIDE_PENDING:
                    continue
                w = [[sum(v[i] * sc * m[i * 4 + j] for i in range(3)) + m[12 + j] for j in range(3)]
                     for v in cverts[me["first"]:me["first"] + me["count"]]]
                lo = [min(v[j] for v in w) - RAIL_NEAR for j in range(3)]
                hi = [max(v[j] for v in w) + (RAIL_NEAR, RAIL_NEAR, RAIL_ABOVE)[j] for j in range(3)]
                got = Counter(sf for q, sf in rail_pts if all(lo[j] <= q[j] <= hi[j] for j in range(3)))
                if got:
                    votes[max(got, key=lambda x: (got[x], -x))] += 1
        sf = max(votes, key=lambda x: (votes[x], -x)) if votes else RIDE_SURFACE
        n = sum(1 for p in rec["parts"] if p["surface"] == RIDE_PENDING)
        ride["rails" if votes else "fallback"] += n
        rec["parts"] = [dict(p, surface=sf) if p["surface"] == RIDE_PENDING else p for p in rec["parts"]]


def up_fraction(faces, verts):
    """The share of a collision piece's area whose SSX 3 normal ((c - a) x (b - a), IR.md 11.3) has z >= RIDE_UP."""
    tot = up = 0.0
    for a, b, c in faces:
        A, B, C = verts[a], verts[b], verts[c]
        u = [C[i] - A[i] for i in range(3)]
        v = [B[i] - A[i] for i in range(3)]
        n = [u[1] * v[2] - u[2] * v[1], u[2] * v[0] - u[0] * v[2], u[0] * v[1] - u[1] * v[0]]
        ln = math.sqrt(sum(x * x for x in n))
        tot += ln
        if ln and n[2] / ln >= RIDE_UP:
            up += ln
    return up / tot if tot else 0.0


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


def misread(s, lists, touchable):
    """{mode event: the instances importers before 49 hid there by reading its type-25 (spline) records as instance
    indices}; @p touchable: only those a rider can touch (the record solid, taking hits, or with a collision method),
    which stay hidden while HOLD_SPLINE_MISREAD holds (a drawn-only instance is not held)."""
    out = {}
    for mode, m in lists.items():
        out[mode] = set()
        for n in m["splines"]:
            if 0 <= n < len(s["instances"]):
                rec = s["records"][s["instances"][n]]
                if not touchable or rec[3] & (ssf.FLAG_SOLID | ssf.FLAG_TRIGGER) or rec[5] != ssf.METHOD_NONE:
                    out[mode].add(n)
    return out


SHOWOFF_RAIL = re.compile(r"^Spline_RailMetal_?ShowOff_\d+$")    # the name fallback for a rail's modes


def build(world, out, tex_base, unsupported, names=None, spline_names=None, triggers=None, twins=(), reporters=None):
    """The 1.1 chunks (IR.md 11) of @p world. @p triggers: {Tricky instance: kind} of the hit-only instances kept with
    a record that takes hits (scripts.triggers): "box" a trigger record (IR 1.7), "report" / "contact" a mesh record
    whose surfaces report hits to the collide script / to pc/tracks (IR 1.9: `hits` "script" / "behaviour"); an undrawn
    one is a hidden instance (IR 1.7's flag `hidden`). @p twins: undrawn instances kept hidden with their models (the
    MeshAnim shatter twins, IR 1.9). @p reporters: {solid instance: passes} of those whose hits run their collide
    script (scripts.reporters): their records keep walls and surfaces and also report hits (IR 1.30 `report`); a
    record whose users all pass (their chains clear the solid bit at once) loses its walls (importer 39)."""
    reporters = reporters or {}
    triggers = triggers or {}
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
    flipbooks = pbd.counted_lists(data, h["offsets"]["texture_flipbooks"], h["counts"]["texture_flipbooks"])[0] \
        if h["counts"]["texture_flipbooks"] else []
    n_flip = 0
    for tag, d, hh, tb, ntex in (("PBD", data, h, tex_base["%s.ssh" % code], n_img),
                                 ("SKY.PBD", sky, hs, tex_base["%s_sky.ssh" % code], n_sky)):
        mat_base[tag] = len(out.materials)
        for i, m in enumerate(pbd.materials(d, hh)):
            sid = "tricky:%s_%s:material:%d" % (up, tag, i) if tag != "PBD" else "tricky:%s.PBD:material:%d" % (up, i)
            untextured = m["texture"] == NO_TEXTURE
            if not untextured and not 0 <= m["texture"] < ntex:
                raise ObjectsError("%s: texture %d of %d" % (sid, m["texture"], ntex))
            if untextured:      # one per world on 5 worlds (flags 0x15000; TRICKY.md 12): the IR's "no texture"
                unsupported.append({"source": sid, "what": "no texture (0xFFFF): texture -1, drawn untextured"})
            # the sky's clamp u and v (round RG, fork issue #59): each dome piece maps one whole image over 0..1, and
            # SSX 3's own skies clamp both (their materials' flags 0x180000); a repeat there reads the image's far
            # edge at the pieces' borders (bilinear's half texel, and at high resolution the D3D11 back end's GS
            # sample-point shift, RENDERER3D.md "RF1 results"): thin lines across the sky
            sky_clamp = tag == "SKY.PBD"
            out.materials.append({"texture": -1 if untextured else tb + m["texture"], "texture2": -1,
                                  "clamp_u": sky_clamp, "clamp_v": sky_clamp,
                                  "blend": _blend(m["flags"]), "reflect": False})
            prov["materials"].append({"id": sid, "src": {"id": i, "flags": m["flags"], "texture_hi": m["texture_hi"],
                                                         "flipbook": m["flipbook"]}})
            # a flipbook (IR 1.7 `flip`): the images a TexFlip node steps through (TRICKY.md 18.3); frame 0 is the
            # material's own texture on every flipbook material on the disc
            fb = m["flipbook"]
            if tag == "PBD" and fb != -1 and 0 <= fb < len(flipbooks) and flipbooks[fb] and \
                    all(0 <= x < ntex for x in flipbooks[fb]):
                out.materials[-1]["flip"] = [tb + x for x in flipbooks[fb]]
                n_flip += 1
            if m["texture_hi"] != 0xFFFF:
                unsupported.append({"source": sid, "what": "a second texture (%d): not mapped (texture2 -1)"
                                    % m["texture_hi"]})
    flips = [m for m in pbd.materials(data, h) if m["flipbook"] != -1]
    if len(flips) > n_flip:
        unsupported.append({"source": "tricky:%s.PBD:table:texture_flipbooks" % up,
                            "what": "%d of %d flipbook materials: not imported (an image outside the world's)"
                                    % (len(flips) - n_flip, len(flips))})

    # models: the course's, then the sky's
    models_ir, verts, bake_n, nverts, model_vwm, model_base = [], [], [], [], [], []
    anim_objects = 0
    for tag, d, hh in (("PBD", data, h), ("SKY.PBD", sky, hs)):
        ms, _ = pbd.models(d, hh)
        blocks, _ = pbd.counted_lists(d, hh["offsets"]["material_blocks"], hh["counts"]["material_blocks"])
        md = hh["offsets"]["mesh_data"]
        for i, m in enumerate(ms):
            sid = "tricky:%s_%s:model:%d" % (up, tag, i) if tag != "PBD" else "tricky:%s.PBD:model:%d" % (up, i)
            mats = [mat_base[tag] + x for x in blocks[i]]
            mir, vs, bn, vw = _model_ir(m, mats, d, md, sid)
            anim_objects += anim.apply(mir, m)          # the PBD's animation blocks (TRICKY.md 17)
            base = len(verts)
            model_base.append(base)
            for node in mir["nodes"]:
                for p in node["parts"]:
                    p["first"] += base
            models_ir.append(mir)
            verts += vs
            bake_n.append(bn)
            model_vwm.append(vw)
            nverts.append(len(vs))
            prov["models"].append({"id": sid, "src": {"objects": len(m["objects"]), "w_10": m["w_10"],
                                                      "w_14": m["w_14"], "lod_word": sorted(
                                                          set(lod["w_24"] for lod in m["lods"].values()))}})
    sky_model = len(models_ir) - 1

    # collision models: every SSF model (index = the SSF's), each mesh split to <= 256 vertices
    cmodels, cverts, cfaces, pieces_of, flipped = [], [], [], [], []
    n_cv = n_cf = 0
    up_of = []          # per SSF model, per piece: the share of its area facing up (RIDE_UP)
    for k, cm in enumerate(s["meshes"]):
        meshes, per_part, ups = [], [], []
        for part in cm:
            pos = [v[:3] for v in part["verts"]]
            faces = [oriented_face(f, pos, n) for f, n in zip(part["faces"], part["normals"])]
            flipped += [1 for f, g in zip(part["faces"], faces) if tuple(f) == g]
            pcs = _split_cmesh(faces, pos)
            per_part.append(len(pcs))
            for pv, pf in pcs:
                meshes.append({"first": n_cv, "count": len(pv), "faces": n_cf, "nfaces": len(pf)})
                cverts += [tuple(v) for v in pv]
                cfaces += [tuple(f) for f in pf]
                ups.append(up_fraction(pf, pv))
                n_cv += len(pv)
                n_cf += len(pf)
        cmodels.append({"kind": "mesh", "meshes": meshes})
        pieces_of.append(per_part)
        up_of.append(ups)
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
    ride = Counter()
    users = {}
    for n, r in enumerate(s["instances"]):
        users.setdefault(r, []).append(n)

    def kind(n):
        return re.sub(r"_\d+$", "", names.get(n, "instance %d" % n)) if names else "instance"

    inst_model = [i["model"] for i in pbd.table(data, "instances", pbd.decode_instance, pbd.INSTANCE.size, h)]

    def grating(k):
        """Whether every instance of SSF record @p k draws a model with cut-out materials only (GRATING_WORD)."""
        ms = [inst_model[n] for n in users.get(k, []) if n < len(inst_model)]
        return bool(ms) and all(0 <= m < sky_model and models_ir[m]["materials"] and
                                all(out.materials[x]["blend"] == "cutout" for x in models_ir[m]["materials"])
                                for m in ms)
    for k, (bounce, grip, z0, flags, word, method, model, slots, z1) in enumerate(s["records"]):
        part = {"surface": -1, "bounce": _h(bounce), "grip": _h(grip),
                "wall": bool(flags & ssf.FLAG_SOLID) and bounce > 0}
        # Tricky's solid record with its hit bit (0x20) runs the object's slot-1 chain on a rider's hit as well as
        # stopping it (TRICKY.md 37): SSX 3's surface flag 2 beside the wall bit
        report = {"report": True} if any(n in reporters for n in users.get(k, [])) else {}
        if users.get(k) and all(reporters.get(n) for n in users[k]):
            # importer 39: every user's hit chain clears its solid bit at once (scripts.reporters), so Tricky never
            # stops a rider on it (0x125088): the hit is reported (flag 2) with no wall (Snowdream's balloons)
            part["wall"] = False
        if method == ssf.METHOD_MESH and flags & ssf.FLAG_SOLID:
            # a ridden piece needs a surface, or the engine's ground test (cOverlapList::terrainIntersect) skips it
            # and the rider falls through (Mesablanca's bridge, T6A). The record's surface word names one for its
            # whole mesh; without it, a piece mostly facing up (a deck, a ramp, a roof) waits for ride_surfaces
            if word >= 0:
                sf = object_surface(word, "tricky:%s.SSF:record:%d" % (up, k))
                if word == GRATING_WORD and grating(k):
                    sf = GRATING_SURFACE
                    ride["grating"] += len(up_of[model])
                parts = [dict(part, surface=sf) for _ in up_of[model]]
                ride["record"] += len(parts)
            else:
                parts = [dict(part, surface=RIDE_PENDING if u >= RIDE_SHARE else -1) for u in up_of[model]]
            records.append(dict({"method": "mesh", "model": model, "parts": parts}, **report))
        elif method == ssf.METHOD_BODY and flags & ssf.FLAG_SOLID:
            kinds_body.update(kind(n) for n in users.get(k, []))
            records.append(dict({"method": "spheres", "model": body_base + model,
                                 "parts": [dict(part) for _ in s["bodies"][model]]}, **report))
        elif method == ssf.METHOD_BOX and flags & ssf.FLAG_SOLID:
            records.append(dict({"method": "box", "model": -1, "parts": [part]}, **report))
        else:
            if method != ssf.METHOD_NONE:
                kinds_trigger.update(kind(n) for n in users.get(k, []))
            records.append({"method": "none", "model": -1, "parts": [dict(part, bounce=_h(0.0), wall=False)]})
    if kinds_trigger:
        unsupported.append({"source": "tricky:%s.SSF:triggers" % up,
                            "what": "trigger volumes (no solid bit; pickups, boosts, reset zones): no collision, "
                                    "T5 behaviours: %s" % ", ".join("%s x%d" % kv
                                                                     for kv in sorted(kinds_trigger.items()))})

    # hit-only instances (scripts.py): a copy of their SSF record as SSX 3's box trigger (IR 1.7), or as a mesh whose
    # surfaces take hits and nothing else (IR 1.9: no wall, no ride surface, bounce 0)
    trig_rec = {}
    hit_part = {"surface": -1, "bounce": _h(0.0), "grip": _h(0.0), "wall": False}
    for n, how in sorted(triggers.items()):
        k = s["instances"][n]
        if (k, how) in trig_rec:
            continue
        trig_rec[(k, how)] = len(records)
        if how == "box":
            records.append({"method": "box", "model": -1, "trigger": True, "parts": [dict(hit_part)]})
        else:
            model = s["records"][k][6]
            records.append({"method": "mesh", "model": model, "hits": "script" if how == "report" else "behaviour",
                            "parts": [dict(hit_part) for _ in up_of[model]]})

    # instances: the SSF's mode events hide some per mode (section 9.4); the LTG's gem tail is Showoff only (TRICKY.md
    # section 19: the instances no sub-cell lists in its models part, only after it)
    lists = ssf.mode_lists(s)
    hidden = {mode: (m["instances"], m["other"]) for mode, m in lists.items()}
    held = misread(s, lists, True) if HOLD_SPLINE_MISREAD else {}
    held_boxes = misread(s, lists, False) if HOLD_SPLINE_MISREAD else {}    # the rails' box test (below)
    head, tail = ltg.split(ltg.decode(world.member(".ltg")))
    showoff_only = tail - head
    inst_out, colors, skipped = [], bytearray(), Counter()
    n_inst = n_col = 0
    pinst = pbd.table(data, "instances", pbd.decode_instance, pbd.INSTANCE.size, h)
    if len(s["instances"]) != len(pinst):
        raise ObjectsError("tricky:%s.SSF: %d instance records for %d instances" % (up, len(s["instances"]),
                                                                                    len(pinst)))
    inst_modes, box_modes = [], []
    scaled, variants = Counter(), {}

    def _scaled_variant(model, sc, col, n, sid):
        """A copy of @p model (and of collision record @p col's mesh) with the non-uniform scale @p sc baked in, made
        once per (model, scale, record): (the copy's model index, its record index)."""
        key = (model, sc, col)
        if key in variants:
            return variants[key]
        nonlocal n_cv, n_cf
        b, cnt = model_base[model], nverts[model]
        vs, bn = scaled_vertices(verts[b:b + cnt], model_vwm[model][:cnt], bake_n[model], sc)
        mir = json.loads(json.dumps(models_ir[model]))
        nb = len(verts)
        for node in mir["nodes"]:
            for p in node["parts"]:
                p["first"] += nb - b
        verts.extend(vs)
        models_ir.append(mir)
        model_base.append(nb)
        nverts.append(cnt)
        bake_n.append(bn)
        model_vwm.append(None)
        prov["models"].append({"id": "tricky:%s.PBD:model:%d" % (up, model), "src": {"scaled_for": n,
                                                                                    "scale": [_h(x) for x in sc]}})
        rec = records[col]
        if rec["method"] == "mesh":
            meshes = []
            for m in cmodels[rec["model"]]["meshes"]:
                meshes.append({"first": n_cv, "count": m["count"], "faces": n_cf, "nfaces": m["nfaces"]})
                cverts.extend(tuple(v[c] * sc[c] for c in range(3)) for v in cverts[m["first"]:m["first"] + m["count"]])
                cfaces.extend(cfaces[m["faces"]:m["faces"] + m["nfaces"]])
                n_cv += m["count"]
                n_cf += m["nfaces"]
            cmodels.append({"kind": "mesh", "meshes": meshes})
            prov["collision"].append({"id": "tricky:%s.SSF:collision:%d" % (up, rec["model"]),
                                      "src": {"scaled_for": n, "scale": [_h(x) for x in sc]}})
            records.append(dict(rec, model=len(cmodels) - 1))
            col = len(records) - 1
        elif rec["method"] == "spheres":
            unsupported.append({"source": sid, "what": "a non-uniform scale on a sphere body: the body unscaled"})
        variants[key] = (len(models_ir) - 1, col)
        return variants[key]

    for n, ins in enumerate(pinst):
        sid = "tricky:%s.PBD:instance:%d" % (up, n)
        rec = s["records"][s["instances"][n]]
        modes = box = 7
        for mode, (hid, other) in hidden.items():
            if n in hid or n in held.get(mode, ()):
                modes &= ~MODE_BITS[mode]
            if n in hid or n in held_boxes.get(mode, ()):
                box &= ~MODE_BITS[mode]
        if n in showoff_only:
            modes &= MODE_BITS["ShowoffMode"]
            box &= MODE_BITS["ShowoffMode"]
        inst_modes.append(modes)
        box_modes.append(box)
        drawn = bool(rec[3] & ssf.FLAG_DRAWN)
        col = s["instances"][n]
        trigger = (n in triggers or n in twins) and not drawn
        if n in triggers:
            col = trig_rec[(col, triggers[n])]
        elif trigger:
            pass                    # a shatter twin: its model, no collision (its SSF record's none)
        elif not drawn and records[col]["method"] in ("none", "box"):
            skipped[kind(n)] += 1
            continue
        if modes == 0:
            skipped[kind(n) + " (hidden in every mode)"] += 1
            continue
        if ins["model"] != ins["model2"] or not 0 <= ins["model"] < sky_model:
            raise ObjectsError("%s: model %d / %d" % (sid, ins["model"], ins["model2"]))
        cidx = -1
        mat, scale, model = ins["matrix"], 1.0, ins["model"]
        rot, sc = split_scale(mat)
        if any(abs(x - 1.0) > 1e-3 for x in sc):    # a scaled instance (TRICKY.md 12); unit rows stay as stored
            if uniform(sc):
                mat, scale = rot, sum(sc) / 3
                scaled["uniform"] += 1
            else:
                mat = rot
                model, col = _scaled_variant(model, tuple(sc), col, n, sid)
                scaled["baked"] += 1
        if drawn or trigger:
            cidx = n_col
            colors += _bake(ins, bake_n[model])
            n_col += nverts[model]
        inst_out.append((*mat, scale, model if drawn or trigger else -1, cidx, col, 0,
                         irmod.IF_HIDDEN if trigger else 0, modes, 0, 0))
        src = {"record": col, "flags": rec[3], "next": ins["next"], "prev": ins["prev"]}
        if any(n in h for h in held.values()):
            src["modes_held"] = "the spline records' old reading (TRICKY.md 49.3)"
        if n in showoff_only:
            src["modes_from"] = "ltg"
        prov["instances"].append({"id": sid, "src": src})
        n_inst += 1
    # the sky: one section-1 instance of the sky model, lit as Tricky lights it (TRICKY.md 15.2): its sky node
    # (0x1c79e8) builds a light matrix (0x1ce140) with no directional light and an ambient of 1.992 (x 128 = 254.976:
    # 255 on the 0x80 scale) and alpha 1.0 (0x80); the band's top texels x 1.992 meet the world's clear colour
    ident = [1.0 if r == c else 0.0 for r in range(4) for c in range(4)]
    inst_out.append((*ident, 1.0, sky_model, n_col, -1, 1, 0, 7, 0, 0))
    colors += bytes([SKY_AMBIENT, SKY_AMBIENT, SKY_AMBIENT, 0x80] * nverts[sky_model])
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
    rails, null_inv, name_modes, rail_pts = [], 0, 0, []
    segs = pbd.table(data, "segments", pbd.decode_segment, pbd.SEGMENT.size, h)
    # a rail's modes: those of the instances whose boxes hold it; while HOLD_SPLINE_MISREAD holds, with the instance
    # modes of the spline records' old reading (TRICKY.md 49.3: Tricky's own type-25 spline modes differ on Elysium,
    # Merqury, Mesa and Snowdream, a change of the races)
    boxes = [(i["box"], box_modes[n]) for n, i in enumerate(pinst)]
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
            if grind:
                rail_pts += [([((coef[j] * u + coef[3 + j]) * u + coef[6 + j]) * u + coef[9 + j] for j in range(3)],
                              RAIL_SURFACE[surf]) for u in (i / 10 for i in range(11))]
            out_segs.append({"coef": [_h(x) for x in coef], "length": _h(sg["length"]),
                             "inv": None if inv is None else [_h(x) for x in inv]})
        hand = grind and RAIL_SURFACE[surf] in HANDPLANT_SURFACES
        rails.append({"grind": grind, "handplant": hand, "surface": RAIL_SURFACE.get(surf, -1) if grind else -1,
                      "active": True, "modes": modes, "segments": out_segs})
        prov["rails"].append({"id": sid, "src": {"words": [a, b], "surface": surf, "modes_from": source}})

    ride_surfaces(records, cmodels, cverts, inst_out, rail_pts, ride)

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
                        "what": "the spatial grid: read for its gem tails only (Showoff-only instances); its cells, "
                                "lights and particle lists are not imported (SSX 3 builds its own)"})

    data = {"models": models_ir, "vertices": [(*p, *uv, *nm) for p, uv, nm in verts], "instances": inst_out,
            "colors": bytes(colors), "collision": {"models": cmodels, "records": records}, "cvertices": cverts,
            "cfaces": cfaces, "rails": rails}
    stats = {"models": len(models_ir), "anim_nodes": anim_objects, "vertices": len(verts), "instances": n_inst,
             "colors": len(colors) // 4, "cmodels": len(cmodels), "cvertices": n_cv, "cfaces": n_cf,
             "split_parts": split, "records": len(records), "octrees": len(s["bodies"]), "body_users": dict(kinds_body),
             "rails": len(rails), "null_inv": null_inv, "mode_rails": sum(1 for r in rails if r["modes"] != 7),
             "name_mode_rails": name_modes, "showoff_only": len(showoff_only),
             "showoff_only_gem_names": sum(1 for n in showoff_only if (names or {}).get(n, "").startswith("Gem_")),
             "materials": len(out.materials), "scaled": dict(scaled),
             "kept_winding_faces": len(flipped), "ride_surfaces": dict(sorted(ride.items()))}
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
          "instances: rotation rows unit length (no scale), last column (0, 0, 0, 1)", True)
    claim(all(i["model"] == i["model2"] for i in ins) and all(-1 in (i["next"], i["prev"]) or
                                                              ins[i["next"]]["prev"] == n for n, i in enumerate(ins)),
          "instances: the model words agree; next / prev form linked chains", True)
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
    rh, opposite = True, 0
    for cm in s["meshes"]:
        for m in cm:
            for f, n in zip(m["faces"], m["normals"]):
                a, b, c = (m["verts"][x] for x in f)
                u = [b[k] - a[k] for k in range(3)]
                v = [c[k] - a[k] for k in range(3)]
                x = [u[1] * v[2] - u[2] * v[1], u[2] * v[0] - u[0] * v[2], u[0] * v[1] - u[1] * v[0]]
                ln = math.sqrt(sum(t * t for t in x))
                dot = sum(x[k] / ln * n[k] for k in range(3)) if ln > 1e-3 else 1.0
                rh &= abs(dot) > 0.99
                opposite += dot < 0
    claim(rh, "SSF collision meshes: each stored normal is the unit +-(b - a) x (c - a) (the opposite on %d faces)"
          % opposite)
    rw = True
    for cm in s["meshes"]:
        for m in cm:
            pos = [v[:3] for v in m["verts"]]
            for f, n in zip(m["faces"], m["normals"]):
                a, b, c = (m["verts"][x] for x in oriented_face(f, pos, n))
                u = [c[k] - a[k] for k in range(3)]
                v = [b[k] - a[k] for k in range(3)]
                x = [u[1] * v[2] - u[2] * v[1], u[2] * v[0] - u[0] * v[2], u[0] * v[1] - u[1] * v[0]]
                ln = math.sqrt(sum(t * t for t in x))
                rw &= ln <= 1e-3 or sum(x[k] / ln * n[k] for k in range(3)) > 0.99
    claim(rw, "IR collision faces (oriented_face): SSX 3's (c - a) x (b - a) is the stored normal")
    lists = ssf.mode_lists(s)
    claim(not any(m["other"] or m["on"] for m in lists.values()),
          "SSF mode events: only instance hides (7), spline switches off (25, value 0) and calls (21)")
    n_splines = pbd.header(world.member(".pbd"))["counts"]["splines"]
    claim(all(n < n_splines for m in lists.values() for n in m["splines"]),
          "SSF mode events: every type-25 index is a spline (round AK)")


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
