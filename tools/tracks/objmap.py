"""Track import T2 (round T2A): the IR 1.1 object kinds (docs/tracks/IR.md 11) <-> SSX 3's decoded object blocks
(objects.py), both directions: `*_to_ir` for the bam importer, `*_from_ir` for the compiler.

A `*_to_ir` function returns the neutral element plus its native hint (IR.md 11.6: only what the compiler cannot
derive); a `*_from_ir` function takes the hint or None, derives what is missing (COMPILER.md 7), and returns the
decoded form that objects.py encodes. Floats in the JSON kinds are 8 hex digits of their raw bits (IR.md 0).
"""
import math
import struct

import ir as I
import objects as O

ONE = O.ONE
NONE = O.NONE


def wh(w):
    return "%08x" % w


def hw(s):
    """A JSON float (hex string, or a number rounded to float32) -> its raw word."""
    if isinstance(s, str):
        I.hexf(s)
        return int(s, 16)
    return fw(I.f32(s))


def wf(w):
    return struct.unpack("<f", struct.pack("<I", w))[0]


def fw(x):
    return struct.unpack("<I", struct.pack("<f", x))[0]


def f32(x):
    return struct.unpack("<f", struct.pack("<f", x))[0]


def s16(v):
    return v - 0x10000 if v & 0x8000 else v


def clamp16(x):
    return max(-32768, min(32767, int(round(x))))


# ---- models -------------------------------------------------------------------------------------------------------

def model_to_ir(m, mat_index, vbase):
    """(IR model, [VERTEX tuples], native). @p mat_index maps a material RID to its IR index."""
    scale = [wf(w) for w in m["scale"]]
    verts, nodes, nat_nodes = [], [], []
    for node in m["nodes"]:
        n = {"parent": node["parent"], "matrix": None if node["matrix"] is None else [wh(w) for w in node["matrix"]],
             "anim": None, "parts": []}
        nn = {}
        if node.get("mesh_none", 0):             # retail: 0 on every BAM node without a mesh / an anim
            nn["mesh_none"] = node["mesh_none"]
        if node.get("anim_none", 0):
            nn["anim_none"] = node["anim_none"]
        a = node["anim"]
        if a is not None:
            chans = [None] * a["mask"].bit_length()
            k = 0
            for bit in range(a["mask"].bit_length()):
                if a["mask"] >> bit & 1:
                    chans[bit] = [{"coef": [wh(w) for w in s[0:4]], "start": wh(s[4]), "end": wh(s[5])}
                                  for s in a["channels"][k]]
                    k += 1
            n["anim"] = {"translation": [wh(w) for w in a["rest"][0:3]], "rotation": [wh(w) for w in a["rest"][3:6]],
                         "channels": chans}
        me = node["mesh"]
        if me is not None:
            nn["box"] = [wh(w) for w in me["box"]]
            nn["mflags"] = me["flags"]
            nn["ctx"] = []
            for c in me["ctxs"]:
                strips, counts = [], []
                first = vbase + len(verts)
                for b in c["batches"]:
                    pairs = b["strips"]
                    if any(pairs[1::2]):
                        raise O.CodecError("a strip length's second byte is not 0")
                    strips += list(pairs[0::2])
                    counts.append(len(pairs) // 2)
                    nv = len(b["pos"]) // 6
                    pos = struct.unpack("<%dh" % (3 * nv), b["pos"])
                    uv = struct.unpack("<%dh" % (2 * nv), b["uv"])
                    nrm = struct.unpack("<%dh" % (3 * nv), b["nrm"])
                    for v in range(nv):
                        verts.append(tuple(f32(pos[3 * v + j] / 32768.0 * scale[j]) for j in range(3)) +
                                     (uv[2 * v] / 4096.0, uv[2 * v + 1] / 4096.0) +
                                     tuple(nrm[3 * v + j] / 32768.0 for j in range(3)))
                n["parts"].append({"material": c["material"], "first": first, "strips": strips})
                nn["ctx"].append({"flags": c["flags"], "batches": counts})
        nodes.append(n)
        nat_nodes.append(nn)
    irm = {"materials": [mat_index(r) for r in m["materials"]], "nodes": nodes, "anim_time": wh(m["anim_time"])}
    return irm, verts, {"flags": m["flags"], "scale": [wh(w) for w in m["scale"]], "nodes": nat_nodes}


BATCH_MAX = 60          # [I] vertices per batch when the IR has no batching hint (retail: < 64 in first batches)
BATCH_STRIPS = 3        # strips per batch (retail: 1-3)


def batching(strips, hint):
    """[[strip lengths] per batch]: the hint's strips-per-batch counts, else greedy (BATCH_MAX vertices, BATCH_STRIPS
    strips). A strip longer than BATCH_MAX is split with a 2-vertex overlap (its pieces are separate strips); returns
    (batches, the vertex index map: [IR vertex offset per batch vertex])."""
    pieces, at = [], 0
    for n in strips:
        if hint is None and n > BATCH_MAX:
            k = 0
            while k + 2 < n:
                m = min(BATCH_MAX, n - k)
                pieces.append((at + k, m))
                k += m - 2
        else:
            pieces.append((at, n))
        at += n
    out = []
    if hint is not None:
        k = 0
        for c in hint:
            out.append(pieces[k:k + c])
            k += c
        if k != len(pieces):
            raise O.CodecError("the batching hint does not cover the part's strips")
    else:
        cur, cv = [], 0
        for p in pieces:
            if cur and (cv + p[1] > BATCH_MAX or len(cur) == BATCH_STRIPS):
                out.append(cur)
                cur, cv = [], 0
            cur.append(p)
            cv += p[1]
        if cur:
            out.append(cur)
    return [[n for _, n in b] for b in out], [[o + j for o, n in b for j in range(n)] for b in out]


def material_ctx_flags(mat):
    """[I] a context's flags from its material, after ARA1's 1,225 contexts (COMPILER.md 7): bit 0 with alpha (cutout
    375 / 375, translucent 428 / 428), bit 1 with a reflection (34 / 34); bits 2 and 3 (1 and 38 contexts) stay 0."""
    return (1 if mat["blend"] != "opaque" else 0) | (2 if mat.get("reflect") else 0)


def model_from_ir(irm, verts, nat, rid, mat_rids, ir_mats):
    """The decoded model (objects.encode_model's input) and, per part in model order, the batch vertex maps (for the
    instances' colours)."""
    nat = nat or {}
    nn = nat.get("nodes") or [{}] * len(irm["nodes"])
    used = [verts[p["first"] + k] for n in irm["nodes"] for p in n["parts"] for k in range(sum(p["strips"]))]
    if "scale" in nat:
        scale_w = [hw(x) for x in nat["scale"]]
    else:
        scale_w = [fw(f32(max([abs(v[j]) for v in used] + [0.0]) or 1.0)) for j in range(3)]
    scale = [wf(w) for w in scale_w]
    nodes, vmaps = [], []
    model_flags = 0
    mbase = 0                   # the part's first vertex in the model's vertex order (the instances' colours)
    for node, hint in zip(irm["nodes"], nn):
        d = {"parent": node["parent"], "matrix": None if node["matrix"] is None else [hw(x) for x in node["matrix"]],
             "mesh": None, "anim": None}
        if node["anim"] is not None:
            a = node["anim"]
            mask, chans = 0, []
            for bit, ch in enumerate(a["channels"]):
                if ch is not None:
                    mask |= 1 << bit
                    chans.append([[hw(x) for x in s["coef"]] + [hw(s["start"]), hw(s["end"])] for s in ch])
            d["anim"] = {"rest": [hw(x) for x in a["translation"] + a["rotation"]], "mask": mask, "channels": chans}
        else:
            d["anim_none"] = hint.get("anim_none", 0)     # 0, not -1: the game reads a non-zero word as an offset
        if node["parts"]:
            ctxs, lo, hi = [], [math.inf] * 3, [-math.inf] * 3
            for pi, p in enumerate(node["parts"]):
                ch = (hint.get("ctx") or [None] * len(node["parts"]))[pi] or {}
                strips_b, vmap = batching(p["strips"], ch.get("batches"))
                vmaps.append([[mbase + k for k in b] for b in vmap])
                mbase += sum(p["strips"])
                mat = ir_mats[irm["materials"][p["material"]]] if 0 <= p["material"] < len(irm["materials"]) else None
                cfl = ch.get("flags", material_ctx_flags(mat) if mat else 0)
                model_flags |= cfl & 0xB               # ARA1: the model's bits 1 and 3 = its contexts' OR
                batches = []
                for sb, vm in zip(strips_b, vmap):
                    vs = [verts[p["first"] + k] for k in vm]
                    for v in vs:
                        for j in range(3):
                            lo[j], hi[j] = min(lo[j], v[j]), max(hi[j], v[j])
                    batches.append({
                        "strips": bytes(x for n in sb for x in (n, 0)),
                        "uv": struct.pack("<%dh" % (2 * len(vs)), *[clamp16(v[3 + j] * 4096.0) for v in vs
                                                                     for j in range(2)]),
                        "pos": struct.pack("<%dh" % (3 * len(vs)), *[clamp16(v[j] / scale[j] * 32768.0) for v in vs
                                                                      for j in range(3)]),
                        "nrm": struct.pack("<%dh" % (3 * len(vs)), *[clamp16(v[5 + j] * 32768.0) for v in vs
                                                                      for j in range(3)])})
                ctxs.append({"material": p["material"], "flags": cfl, "batches": batches})
            box = [hw(x) for x in hint["box"]] if "box" in hint else [fw(f32(x)) for x in lo + hi]
            d["mesh"] = {"box": box, "flags": hint.get("mflags", 0), "ctxs": ctxs}
        else:
            d["mesh_none"] = hint.get("mesh_none", 0)
        nodes.append(d)
    m = {"rid": rid, "flags": nat.get("flags", model_flags), "anim_time": hw(irm["anim_time"]), "scale": scale_w,
         "materials": mat_rids, "nodes": nodes}
    return m, vmaps


def carrier_boxes(c, cm):
    """The model-space box of each mesh (or octree tree) of the decoded collide model @p c (IR collide model @p cm),
    in the engine's order: the boxes of carrier_model's nodes."""
    if c["method"] == 3:
        out = []
        for t in cm["trees"]:
            ctr, r = [wf(hw(x)) for x in t["center"]], wf(hw(t["levels"][0][0]))
            out.append([ctr[j] - r for j in range(3)] + [ctr[j] + r for j in range(3)])
        return out
    out = []
    for me in c["meshes"]:
        v = [wf(w) for w in me["verts"]]
        pts = [v[k:k + 3] for k in range(0, len(v), 4)]
        out.append([min(p[j] for p in pts) for j in range(3)] + [max(p[j] for p in pts) for j in range(3)])
    return out


CARRIER_MARGIN = 25.0       # cm added around each carrier box


def carrier_model(rid, boxes, mats=None):
    """[verified: intersect::instanceIntersect, src/intersect/intersect.cpp] A collision carrier (round T6A,
    COMPILER.md 10): the engine tests collide mesh (or tree) k of an instance's record in the space of the k-th node of
    its model that has a mesh, and only when the query is inside that node mesh's box; parts are named by node index.
    So an imported instance's collision rides on a model of one root node per collide mesh, each with an empty mesh
    (no contexts: nothing drawn) whose box is the collide mesh's (+ CARRIER_MARGIN). Drawn models keep no record.
    @p mats: node k's matrix words (carrier_mats; None: identity), the drawn mesh node's place (COMPILER.md 35.2)."""
    nodes = []
    for k, b in enumerate(boxes):
        box = [b[j] - CARRIER_MARGIN for j in range(3)] + [b[3 + j] + CARRIER_MARGIN for j in range(3)]
        mat = list(mats[k]) if mats and mats[k] is not None else None
        nodes.append({"parent": -1, "matrix": mat, "mesh": {"box": [fw(f32(x)) for x in box], "flags": 0, "ctxs": []},
                      "anim": None, "anim_none": 0})
    return {"rid": rid, "flags": 0, "anim_time": 0, "scale": [ONE] * 3, "materials": [], "nodes": nodes}


def carrier_mats(irm, nparts):
    """[verified: Tricky's per-object test 0x25bf48 (TRICKY.md 37.5); intersect::instanceIntersect] The matrix words of
    each of a carrier's @p nparts nodes for an instance of IR model @p irm, or None when every one is the identity.
    Tricky tests an object's collision part k in the frame of its model's k-th node with a mesh (LOD 0): the node's
    matrix times its parents' times the instance's; SSX 3 tests collide mesh k in its model's k-th mesh node's frame.
    So carrier node k takes the drawn model's k-th mesh node's matrix, its parents' composed in (row vectors: node x
    parent). The importer splits only a single-node model's part (TRICKY.md 37.5: every Tricky model with mesh
    collision has as many parts as mesh nodes), so one mesh node places every part; other counts keep the identity."""
    ident = [[float(r == c) for c in range(4)] for r in range(4)]
    words, world = [], []
    for n in irm["nodes"]:
        loc = [[wf(hw(n["matrix"][4 * r + c])) for c in range(4)] for r in range(4)] if n["matrix"] else None
        par = world[n["parent"]] if n["parent"] >= 0 else (None, None)
        if loc is None:
            world.append(par)
        elif par[0] is None:
            world.append(([hw(x) for x in n["matrix"]], loc))          # the node's own words, unrounded
        else:
            m = mat_mul(loc, par[1])
            world.append(([fw(f32(m[r][c])) for r in range(4) for c in range(4)], m))
    mesh = [w[0] for n, w in zip(irm["nodes"], world) if n["parts"]]
    if len(mesh) == 1:
        mesh = mesh * nparts
    if len(mesh) != nparts or all(w is None or [wf(x) for x in w] == [x for r in ident for x in r] for w in mesh):
        return None
    return tuple(None if w is None else tuple(w) for w in mesh)


def empty_model(rid):
    """A model with one node and nothing to draw (a collision-only instance's, IR.md 11.3)."""
    return {"rid": rid, "flags": 0, "anim_time": 0, "scale": [ONE] * 3, "materials": [],
            "nodes": [{"parent": -1, "matrix": None, "mesh": None, "anim": None, "mesh_none": NONE,
                       "anim_none": NONE}]}


# ---- instances ----------------------------------------------------------------------------------------------------

def color_to_rgba(v):
    return bytes(((v & 31) << 3, (v >> 5 & 31) << 3, (v >> 10 & 31) << 3, 0x80 if v & 0x8000 else 0))


def rgba_to_color(c):
    return (c[0] >> 3) | (c[1] >> 3) << 5 | (c[2] >> 3) << 10 | (0x8000 if c[3] >= 0x40 else 0)


H_SPHERE, H_BOX, H_RID, H_SMAP, H_MODEL, H_SCALE, H_LIGHT, H_DMA = 20, 24, 30, 31, 32, 33, 36, 38
DERIVED_WORDS = {0: 0, 1: 0, 2: 0, 3: 0, 34: 0, 35: 0, 36: 0xFFFF, 37: 0, 38: O.INST_HEAD, 39: 0}


def instance_to_ir(i, model_index, coll, section, cbase):
    """(INSTANCE tuple, RGBA bytes, native) of a decoded instance; @p coll is its collision record or -1."""
    h = i["head"]
    rflags = h[H_LIGHT] >> 16
    rgba = b"".join(color_to_rgba(v) for col in i["colors"] for v in struct.unpack("<%dH" % (len(col) // 2), col))
    t = tuple(wf(w) for w in h[4:20]) + (wf(h[H_SCALE]), model_index, cbase, coll, section, rflags & I.IF_DEFORM,
                                        I.MODES_ALL, 0, 0)
    nat = {"sphere": [wh(w) for w in h[H_SPHERE:H_SPHERE + 4]], "box": [wh(w) for w in h[H_BOX:H_BOX + 6]]}
    words = {}
    for k, v in DERIVED_WORDS.items():
        want = v | ((rflags & I.IF_DEFORM) << 16 if k == H_LIGHT else 0)
        if h[k] != want:
            words[str(k)] = h[k]
    if h[H_SMAP] & 0xFF:
        words[str(H_SMAP)] = h[H_SMAP] & 0xFF          # the lock byte
    if words:
        nat["words"] = words
    return t, rgba, nat


def mat_mul(a, b):
    return [[sum(a[i][k] * b[k][j] for k in range(4)) for j in range(4)] for i in range(4)]


ANIM_STEP = 1.0 / 30.0      # s: the animation frames anim_poses samples (Tricky's and SSX 3's 30 fps frames)


def anim_value(ch, rest, tm):
    """Channel @p ch at time @p tm (IR.md 17: the cubic of the segment holding tm, else the nearest segment's, at tm
    itself), or @p rest for a channel the node does not animate."""
    if ch is None:
        return rest
    seg = ch[0]
    for sg in ch:
        seg = sg
        if tm <= I.hexf(sg["end"]):
            break
    c = [I.hexf(x) for x in seg["coef"]]
    return ((c[0] * tm + c[1]) * tm + c[2]) * tm + c[3]


def anim_matrix(anim, tm):
    """A node's local matrix at time @p tm, as cMeshAnimFrame::update builds it (src/object/meshanimnode.cpp): channels
    0-2 the translation (cm), the X-Y-Z Euler matrix of minus channels 3-5 (degrees), row vectors."""
    chans = anim["channels"] + [None] * (6 - len(anim["channels"]))
    rest = [I.hexf(x) for x in anim["translation"]] + [I.hexf(x) for x in anim["rotation"]]
    v = [anim_value(chans[k], rest[k], tm) for k in range(6)]
    sx, sy, sz = (math.sin(-v[k] * math.pi / 180.0) for k in (3, 4, 5))
    cx, cy, cz = (math.cos(-v[k] * math.pi / 180.0) for k in (3, 4, 5))
    return [[cy * cz, -cy * sz, sy, 0.0],
            [sx * sy * cz + cx * sz, cx * cz - sx * sy * sz, -sx * cy, 0.0],
            [sx * sz - cx * sy * cz, cx * sz * sy + sx * cz, cx * cy, 0.0],
            [v[0], v[1], v[2], 1.0]]


def anim_poses(irm):
    """Round T5F12 (COMPILER.md 37): the IR model @p irm's animated poses, a {node: local matrix} per 30 fps frame
    from 0 to the animation's end (`anim_time`, else its last segment's end), its segments' ends included; [] when no
    node is animated. An animation node's matrix replaces the node's own (IR.md 17)."""
    anims = {k: n["anim"] for k, n in enumerate(irm["nodes"]) if n.get("anim")}
    if not anims:
        return []
    ends = {I.hexf(sg[e]) for a in anims.values() for ch in a["channels"] if ch for sg in ch for e in ("start", "end")}
    end = I.hexf(irm["anim_time"]) or max(ends | {0.0})
    times = sorted({k * ANIM_STEP for k in range(int(end / ANIM_STEP) + 1)} | {x for x in ends if 0.0 <= x <= end} |
                   {end})
    return [{k: anim_matrix(a, tm) for k, a in anims.items()} for tm in times]


def model_bounds(m, inst_matrix, scale, poses=None):
    """[I] an instance's box and sphere from its model's mesh boxes (corners through the node and instance
    matrices). Round T5F12: with @p poses (anim_poses), the box holds every pose: Tricky's own instance box covers its
    animation (Aloha's kicker: the PBD box is the union of its poses, TRICKY.md 40), and SSX 3's broad phase tests an
    instance whose node has no box of its own against it (cOverlapList::terrainIntersect, flags 0x20)."""
    lo, hi = [math.inf] * 3, [-math.inf] * 3
    for pose in poses or [{}]:
        mats = []
        for k, node in enumerate(m["nodes"]):
            loc = pose[k] if k in pose else [[wf(node["matrix"][4 * r + c]) for c in range(4)] for r in range(4)] \
                if node["matrix"] else [[float(r == c) for c in range(4)] for r in range(4)]
            mats.append(mat_mul(loc, mats[node["parent"]]) if node["parent"] >= 0 else loc)
        for node, mm in zip(m["nodes"], mats):
            if node["mesh"] is None:
                continue
            b = [wf(w) for w in node["mesh"]["box"]]
            for cx in (b[0], b[3]):
                for cy in (b[1], b[4]):
                    for cz in (b[2], b[5]):
                        p = [cx * mm[0][j] + cy * mm[1][j] + cz * mm[2][j] + mm[3][j] for j in range(3)]
                        w = [scale * p[0], scale * p[1], scale * p[2]]
                        q = [w[0] * inst_matrix[0][j] + w[1] * inst_matrix[1][j] + w[2] * inst_matrix[2][j] +
                             inst_matrix[3][j] for j in range(3)]
                        for j in range(3):
                            lo[j], hi[j] = min(lo[j], q[j]), max(hi[j], q[j])
    if lo[0] == math.inf:
        lo = hi = [inst_matrix[3][j] for j in range(3)]
    c = [(lo[j] + hi[j]) / 2 for j in range(3)]
    r = math.sqrt(sum((hi[j] - c[j]) ** 2 for j in range(3)))
    return [fw(f32(x)) for x in c + [r]], [fw(f32(x)) for x in lo + hi]


def instance_from_ir(t, colors, nat, m, vmaps, rid, section, hull, model_rid, poses=None):
    """The decoded instance (objects.encode_instance's input). @p vmaps are model_from_ir's batch vertex maps;
    @p poses: an animated instance's anim_poses (its box holds them all)."""
    nat = nat or {}
    mat = [[t[4 * r + c] for c in range(4)] for r in range(4)]
    h = [0] * 40
    for k, v in DERIVED_WORDS.items():
        h[k] = v
    h[4:20] = [fw(x) for x in t[0:16]]
    sph, box = model_bounds(m, mat, t[16], poses) if "sphere" not in nat or "box" not in nat else (None, None)
    h[H_SPHERE:H_SPHERE + 4] = [hw(x) for x in nat["sphere"]] if "sphere" in nat else sph
    h[H_BOX:H_BOX + 6] = [hw(x) for x in nat["box"]] if "box" in nat else box
    h[H_RID] = rid
    h[H_SMAP] = (hull & 0xFFFF) << 16 | (section & 0xFF) << 8
    h[H_MODEL] = model_rid
    h[H_SCALE] = fw(t[16])
    h[H_LIGHT] = 0xFFFF | (t[21] & I.IF_DEFORM) << 16
    for k, v in (nat.get("words") or {}).items():
        k = int(k)
        h[k] = (h[k] & ~0xFF) | v if k == H_SMAP else v
    cols = []
    for vmap in vmaps:
        for b in vmap:
            if t[18] < 0:
                cols.append(struct.pack("<%dH" % len(b), *[rgba_to_color(b"\x80\x80\x80\x80")] * len(b)))
            else:
                cols.append(struct.pack("<%dH" % len(b), *[rgba_to_color(colors[4 * (t[18] + k):4 * (t[18] + k) + 4])
                                                           for k in b]))
    return {"head": h, "colors": cols}


def model_vertex_count(irm):
    return sum(sum(p["strips"]) for n in irm["nodes"] for p in n["parts"])


# ---- rails (type 8 + the type-16 spline data) ---------------------------------------------------------------------

def bezier_box(c):
    """The box of a cubic segment's Bezier control points (power basis c0 u^3 + c1 u^2 + c2 u + c3)."""
    lo, hi = [], []
    for j in range(3):
        c0, c1, c2, c3 = c[j], c[3 + j], c[6 + j], c[9 + j]
        pts = (c3, c3 + c2 / 3.0, c3 + 2.0 * c2 / 3.0 + c1 / 3.0, c3 + c2 + c1 + c0)
        lo.append(min(pts))
        hi.append(max(pts))
    return lo + hi


def rail_to_ir(sp, sdata):
    """(IR rail, native) of a decoded spline and its type-16 (flags, surface)."""
    sflags, surf = sdata
    segs, nsegs = [], []
    dist = 0.0
    seg_lo, seg_hi = [math.inf] * 3, [-math.inf] * 3
    for g in sp["segments"]:
        b = g["basis"]
        coef = [b[4 * r + j] for r in range(4) for j in range(3)]
        segs.append({"coef": [wh(w) for w in coef], "length": wh(g["length"]), "inv": [wh(w) for w in g["inv"]]})
        ns = {}
        if [b[3], b[7], b[11], b[15]] != [0, 0, 0, ONE]:
            ns["w"] = [b[3], b[7], b[11], b[15]]
        if g["isect"] != [0, 0, 0]:
            ns["isect"] = g["isect"]
        if g["tail"] != [0, 0]:
            ns["tail"] = g["tail"]
        box = [fw(f32(x)) for x in bezier_box([wf(w) for w in coef])]
        if box != g["box"]:
            ns["box"] = [wh(w) for w in g["box"]]
        if fw(f32(dist)) != g["distance"]:
            ns["distance"] = wh(g["distance"])
        dist = f32(dist + wf(g["length"]))
        for j in range(3):
            seg_lo[j], seg_hi[j] = min(seg_lo[j], wf(g["box"][j])), max(seg_hi[j], wf(g["box"][3 + j]))
        nsegs.append(ns)
    rail = {"grind": bool(sflags & 1), "handplant": bool(sflags & 2), "surface": surf, "modes": I.MODES_ALL,
            "active": True, "segments": segs}
    nat = {"segments": nsegs}
    if sflags & ~3:
        nat["sflags"] = sflags
    if [fw(f32(x)) for x in seg_lo + seg_hi] != sp["box"]:
        nat["box"] = [wh(w) for w in sp["box"]]
    for k, want in (("flags", 0), ("head", 0), ("surface", -1), ("pad", 0)):
        if sp[k] != want:
            nat[k] = sp[k]
    return rail, nat


def fit_inverse(coef, length):
    """[I] the inverse arc-length cubic of one segment, u(d) = ((i0 d + i1) d + i2) d + i3: least squares of u against
    the distance at 33 points, constrained through u(0) = 0 and u(length) = 1 (t = d / length: u = t + a (t^3 - t) +
    b (t^2 - t)); the linear u = t when that fit is not increasing."""
    P = lambda u: [((coef[j] * u + coef[3 + j]) * u + coef[6 + j]) * u + coef[9 + j] for j in range(3)]
    us = [k / 256.0 for k in range(257)]
    ds, d, prev = [0.0], 0.0, P(0.0)
    for u in us[1:]:
        p = P(u)
        d += math.dist(prev, p)
        ds.append(d)
        prev = p
    L = length if length > 0 else 1.0
    ts = [ds[8 * k] / ds[-1] if ds[-1] > 0 else k / 32.0 for k in range(33)]
    ys = [us[8 * k] for k in range(33)]
    f1 = [t ** 3 - t for t in ts]
    f2 = [t * t - t for t in ts]
    r = [y - t for t, y in zip(ts, ys)]
    s11, s12, s22 = sum(x * x for x in f1), sum(x * y for x, y in zip(f1, f2)), sum(x * x for x in f2)
    r1, r2 = sum(x * y for x, y in zip(f1, r)), sum(x * y for x, y in zip(f2, r))
    det = s11 * s22 - s12 * s12
    a, b = ((r1 * s22 - r2 * s12) / det, (s11 * r2 - s12 * r1) / det) if det > 1e-12 else (0.0, 0.0)
    if any(3 * a * t * t + 2 * b * t + 1 - a - b <= 0 for t in (k / 32.0 for k in range(33))):
        a = b = 0.0                         # not increasing: the linear inverse
    return [a / L ** 3, b / L ** 2, (1 - a - b) / L, 0.0]


def rail_from_ir(rail, nat, rid, index, seg_base):
    """(the decoded spline, the type-16 spline data (flags, surface)) of one IR rail."""
    nat = nat or {}
    nsegs = nat.get("segments") or [{}] * len(rail["segments"])
    segs, dist = [], 0.0
    lo, hi = [math.inf] * 3, [-math.inf] * 3
    for g, ns in zip(rail["segments"], nsegs):
        coef = [hw(x) for x in g["coef"]]
        cf = [wf(w) for w in coef]
        w = ns.get("w", [0, 0, 0, ONE])
        basis = []
        for r in range(4):
            basis += coef[3 * r:3 * r + 3] + [w[r]]
        length = hw(g["length"])
        inv = [hw(x) for x in g["inv"]] if g.get("inv") is not None else \
            [fw(f32(x)) for x in fit_inverse(cf, wf(length))]
        box = [hw(x) for x in ns["box"]] if "box" in ns else [fw(f32(x)) for x in bezier_box(cf)]
        dw = hw(ns["distance"]) if "distance" in ns else fw(f32(dist))
        dist = f32(dist + wf(length))
        for j in range(3):
            lo[j], hi[j] = min(lo[j], wf(box[j])), max(hi[j], wf(box[3 + j]))
        segs.append({"isect": ns.get("isect", [0, 0, 0]), "length": length, "basis": basis, "inv": inv, "box": box,
                     "distance": dw, "tail": ns.get("tail", [0, 0])})
    sbox = [hw(x) for x in nat["box"]] if "box" in nat else [fw(f32(x)) for x in lo + hi]
    sp = {"rid": rid, "box": sbox, "flags": nat.get("flags", 0), "head": nat.get("head", 0),
          "surface": nat.get("surface", -1), "pad": nat.get("pad", 0), "segments": segs}
    if not rail.get("active", True):
        sflags = 0
    else:
        sflags = nat.get("sflags", (1 if rail["grind"] else 0) | (2 if rail["handplant"] else 0))
    return sp, (sflags, rail["surface"])


# ---- collision (type 12 + the type-16 collide records) -------------------------------------------------------------

def face_normal(a, b, c):
    """SSX 3's collision face normal: the unit (c - a) x (b - a) (IR.md 11.3)."""
    u = [c[j] - a[j] for j in range(3)]
    v = [b[j] - a[j] for j in range(3)]
    x = [u[1] * v[2] - u[2] * v[1], u[2] * v[0] - u[0] * v[2], u[0] * v[1] - u[1] * v[0]]
    n = math.sqrt(sum(t * t for t in x))
    return [t / n for t in x] if n else [0.0, 0.0, 0.0]


def face_boxes(V, faces):
    out = []
    for k in range(0, len(faces), 10):
        pts = [V[i] for f in faces[k:k + 10] for i in f]
        out += [min(p[j] for p in pts) for j in range(3)] + [max(p[j] for p in pts) for j in range(3)]
    return out


TREE_INFO = struct.Struct("<4I24f")     # head, size, compressed, depth; centre 3, mass centre 3, inertia 9, inverse 9


def split_trees(blob, n):
    out, o = [], 0
    for _ in range(n):
        v = TREE_INFO.unpack_from(blob, o)
        head, size, comp, depth = v[0:4]
        lv = [struct.unpack_from("<IIi", blob, o + TREE_INFO.size + 12 * k) for k in range(depth + 1)]
        bo = o + TREE_INFO.size + 12 * (depth + 1)
        raw = struct.unpack_from("<24I", blob, o + 16)
        out.append({"depth": depth, "compressed": comp, "center": [wh(w) for w in raw[0:3]],
                    "mass_center": [wh(w) for w in raw[3:6]], "inertia": [wh(w) for w in raw[6:15]],
                    "inv_inertia": [wh(w) for w in raw[15:24]],
                    "levels": [[wh(a), wh(b), c] for a, b, c in lv], "head": head, "size": size,
                    "bits": blob[bo:bo + head + size].hex()})
        o = bo + head + size
    if o != len(blob):
        raise O.CodecError("the sphere trees end at %d of %d bytes" % (o, len(blob)))
    return out


def join_trees(trees):
    out = bytearray()
    for t in trees:
        raw = [hw(x) for x in t["center"] + t["mass_center"] + t["inertia"] + t["inv_inertia"]]
        out += struct.pack("<4I24I", t["head"], t["size"], t["compressed"], t["depth"], *raw)
        for a, b, c in t["levels"]:
            out += struct.pack("<IIi", hw(a), hw(b), c)
        out += bytes.fromhex(t["bits"])
    return bytes(out)


def collide_to_ir(c, vbase, fbase):
    """(IR collision model, [CVERTEX], [CFACE], native)."""
    if c["method"] == 3:
        return {"kind": "octree", "trees": split_trees(c["tree"], c["count"])}, [], [], {}
    meshes, cv, cf, nat_m = [], [], [], []
    for me in c["meshes"]:
        V = [tuple(wf(w) for w in me["verts"][4 * k:4 * k + 3]) for k in range(len(me["verts"]) // 4)]
        F = [tuple(me["faces"][3 * k:3 * k + 3]) for k in range(len(me["faces"]) // 3)]
        nm = {}
        if any(me["verts"][4 * k + 3] != ONE for k in range(len(V))):
            nm["vw"] = [me["verts"][4 * k + 3] for k in range(len(V))]
        norms = {}
        for k, f in enumerate(F):
            want = [fw(f32(x)) for x in face_normal(V[f[0]], V[f[1]], V[f[2]])] + [0]
            got = me["normals"][4 * k:4 * k + 4]
            if want != got:
                norms[str(k)] = [wh(w) for w in got]
        if norms:
            nm["normals"] = norms
        if [fw(f32(x)) for x in face_boxes(V, F)] != me["boxes"]:
            nm["boxes"] = [wh(w) for w in me["boxes"]]
        meshes.append({"first": vbase + len(cv), "count": len(V), "faces": fbase + len(cf), "nfaces": len(F)})
        cv += V
        cf += F
        nat_m.append(nm)
    nat = {"meshes": nat_m} if any(nat_m) else {}
    return {"kind": "mesh", "meshes": meshes}, cv, cf, nat


ICO = None


def icosphere():
    """(42 unit vertices, 80 faces): an icosahedron subdivided once."""
    global ICO
    if ICO:
        return ICO
    t = (1 + 5 ** 0.5) / 2
    vs = [(-1, t, 0), (1, t, 0), (-1, -t, 0), (1, -t, 0), (0, -1, t), (0, 1, t), (0, -1, -t), (0, 1, -t),
          (t, 0, -1), (t, 0, 1), (-t, 0, -1), (-t, 0, 1)]
    vs = [tuple(x / math.sqrt(sum(y * y for y in v)) for x in v) for v in vs]
    fs = [(0, 11, 5), (0, 5, 1), (0, 1, 7), (0, 7, 10), (0, 10, 11), (1, 5, 9), (5, 11, 4), (11, 10, 2), (10, 7, 6),
          (7, 1, 8), (3, 9, 4), (3, 4, 2), (3, 2, 6), (3, 6, 8), (3, 8, 9), (4, 9, 5), (2, 4, 11), (6, 2, 10),
          (8, 6, 7), (9, 8, 1)]
    mid = {}

    def m(a, b):
        k = (min(a, b), max(a, b))
        if k not in mid:
            p = [(vs[a][j] + vs[b][j]) / 2 for j in range(3)]
            n = math.sqrt(sum(x * x for x in p))
            vs.append(tuple(x / n for x in p))
            mid[k] = len(vs) - 1
        return mid[k]
    out = []
    for a, b, c in fs:
        ab, bc, ca = m(a, b), m(b, c), m(c, a)
        out += [(a, ab, ca), (b, bc, ab), (c, ca, bc), (ab, bc, ca)]
    ICO = (vs, out)
    return ICO


def collide_from_ir(cm, cverts, cfaces, nat, stats):
    """(the decoded collide model, parts per IR part: how many SSX 3 meshes each IR part became)."""
    nat = nat or {}
    if cm["kind"] == "octree":
        return {"method": 3, "meshes": [], "tree": join_trees(cm["trees"]), "count": len(cm["trees"])}, \
            [1] * len(cm["trees"])
    meshes, per = [], []
    if cm["kind"] == "spheres":
        vs, fs = icosphere()
        for body in cm["bodies"]:
            sph = [[wf(hw(x)) for x in s] for s in body["spheres"]]
            n0 = len(meshes)
            for k in range(0, len(sph), 6):
                V, F = [], []
                for cx, cy, cz, r in sph[k:k + 6]:
                    base = len(V)
                    V += [(cx + r * v[0], cy + r * v[1], cz + r * v[2]) for v in vs]
                    F += [(base + a, base + c, base + b) for a, b, c in fs]     # SSX 3 winding: (c - a) x (b - a)
                meshes.append((V, F, {}))
            stats["spheres"] = stats.get("spheres", 0) + len(sph)
            stats["bodies"] = stats.get("bodies", 0) + 1
            per.append(len(meshes) - n0)
    else:
        nm = nat.get("meshes") or [{}] * len(cm["meshes"])
        for me, h in zip(cm["meshes"], nm):
            V = [cverts[me["first"] + k] for k in range(me["count"])]
            F = [cfaces[me["faces"] + k] for k in range(me["nfaces"])]
            meshes.append((V, F, h or {}))
            per.append(1)
    out = []
    for V, F, h in meshes:
        verts = []
        vw = h.get("vw")
        for k, v in enumerate(V):
            verts += [fw(f32(x)) for x in v] + [vw[k] if vw else ONE]
        normals = []
        hn = h.get("normals") or {}
        for k, f in enumerate(F):
            if str(k) in hn:
                normals += [hw(x) for x in hn[str(k)]]
            else:
                normals += [fw(f32(x)) for x in face_normal(V[f[0]], V[f[1]], V[f[2]])] + [0]
        boxes = [hw(x) for x in h["boxes"]] if "boxes" in h else [fw(f32(x)) for x in face_boxes(V, F)]
        out.append({"faces": bytes(i for f in F for i in f), "boxes": boxes, "verts": verts, "normals": normals})
    return {"method": 1, "meshes": out, "tree": None}, per


def record_to_ir(r, model_index):
    """(IR collision record, native) of a decoded type-16 collide record."""
    meth = r["method"]
    parts, raw = [], False
    for b, g, fs in r["surfaces"]:
        flags, st = fs & 0xFFFF, s16(fs >> 16)
        if flags & ~1:
            raw = True
        parts.append({"surface": st, "bounce": wh(b), "grip": wh(g), "wall": bool(flags & 1)})
    rec = {"method": I.COLLIDE_METHODS[meth], "model": model_index(r["model"]) if meth in (1, 3) else -1,
           "parts": parts}
    nat = {"init": r["init"], "script": r["script"]}
    if raw:
        nat["surfaces"] = r["surfaces"]
    if meth not in (1, 3) and r["model"] != NONE:
        nat["model"] = r["model"]
    return rec, nat


INIT_DEFAULT = {"none": 0x10000, "mesh": 0x210000, "box": 0x200000, "spheres": 0x210000}     # [I] ARA1's commonest
TRIGGER_SURFACE = 0xFFFF0002   # a box trigger's surface word: flags 2, type -1 (retail's triggers, WSCRIPT.md 3)
CONTACT_SURFACE = 0xFFFF0000   # IR 1.9 hits "behaviour": flags 0 (no wall response, no report), type -1 (no ride): the
                               # rider's static-object test still lists the hit (cRider::objectIntersect), pc/tracks
                               # reads it (COMPILER.md 17)
REPORT_FLAG = 0x2              # a surface word's flag 2: the hit runs the instance's collide script (TRIGGER_SURFACE's)
INIT_DRAWN = 0x10000            # InitFlags bit 16 -> the instance's m_iFlags bit 0: drawn (the world view lists an
                                # instance only with m_iFlags bits 0 and 1 set; FrustumIntersector_AddAllInstances*)


def record_from_ir(rec, nat, model_rid, per, script_ok, drawn=False, bones=1, undrawn=False):
    """The decoded collide record. @p per = how many SSX 3 meshes each IR part became (sphere bodies split). @p drawn:
    a drawn instance uses the record, so a hint-free box record gets the drawn bit (retail's are hidden triggers).
    @p bones: the most model nodes of an instance using the record (a box record's surfaces are read per node).
    @p undrawn: only hidden instances use it, so it has no drawn bit, whatever its method's default (T5F6B)."""
    nat = nat or {}
    meth = I.COLLIDE_METHODS.index(rec["method"])
    if rec.get("trigger"):
        # IR 1.7: SSX 3's box trigger (retail's form, WSCRIPT.md 3): method 2, surfaces (0, 0, flags 2, type -1);
        # a rider's hit runs the instance's collide script and nothing blocks it. intersect::instanceIntersect reads a
        # box's surface by the node index (not the mesh count), so each node gets one (round T5F6, COMPILER.md 31): a
        # 2-node model (a root and the pane) read past a single surface, took the pane for a ride surface and stopped
        # the rider at Pipedream's cut-out panes
        return {"method": meth, "init": INIT_DEFAULT["box"] | (INIT_DRAWN if drawn else 0), "script": NONE,
                "model": NONE, "surfaces": [[0, 0, TRIGGER_SURFACE]] * max(1, bones)}
    if rec.get("hits"):
        # IR 1.9: a hit-only mesh (Tricky's hit-reporting, not solid pieces): flag 2 reports a hit to the collide script
        # (cRider::checkObjectCollisions caches it, cRider::updateSplit10 runs the script) as retail's box triggers do;
        # "behaviour" leaves the report to pc/tracks. No wall bit (no rebound) and type -1 (no ride surface)
        word = TRIGGER_SURFACE if rec["hits"] == "script" else CONTACT_SURFACE
        surfs = []
        for p, n in zip(rec["parts"], per or [1] * len(rec["parts"])):
            # IR 1.45 (round TF2): a "behaviour" part that is a wall (SSX 2000's solid Cracked panes) keeps the wall
            # bit, its bounce and grip: cRider::checkObjectCollisions answers its contacts with doObjectCollision
            # while the pane lives, and the static-object test still lists its hits for pc/tracks
            if rec["hits"] == "behaviour" and p.get("wall"):
                surfs += [[hw(p["bounce"]), hw(p["grip"]), CONTACT_SURFACE | 1]] * n
            else:
                surfs += [[0, 0, word]] * n
    elif "surfaces" in nat:
        surfs = [list(s) for s in nat["surfaces"]]
    else:
        # IR 1.30 `report`: a solid piece whose hits also run its collide script (flag 2 beside the wall bit, flag 1:
        # cRider::checkObjectCollisions caches the contact for cRider::updateSplit10 and resolves the wall)
        rep = REPORT_FLAG if rec.get("report") else 0
        surfs = []
        for p, n in zip(rec["parts"], per or [1] * len(rec["parts"])):
            word = (1 if p["wall"] else 0) | rep | (p["surface"] & 0xFFFF) << 16
            surfs += [[hw(p["bounce"]), hw(p["grip"]), word]] * n
        if rec["method"] == "box" and len(surfs) == 1:
            # compiler 39: a box's hit takes the surface of its model node's index (intersect::instanceIntersect, as
            # the trigger's above), so each node gets the one surface: Snowdream's balloons (2 nodes, the mesh in
            # node 1) read past it and never reported their hits (TRICKY.md 39)
            surfs *= max(1, bones)
    init = INIT_DEFAULT[rec["method"]] & ~(INIT_DRAWN if undrawn else 0) | (INIT_DRAWN if drawn else 0)
    return {"method": meth, "init": nat.get("init", init),
            "script": nat.get("script", NONE) if script_ok else NONE,
            "model": model_rid if meth in (1, 3) else nat.get("model", NONE), "surfaces": surfs}
