#!/usr/bin/env python3
"""Track import T2 (round T2A): codecs for SSX 3's object blocks (notes/tracks/FORMAT.md 12-16):

    type 2  Model         decode_model / encode_model
    type 3  Instance      decode_instance / encode_instance (the record and its DMA data: chains + baked colours)
    type 8  Spline        decode_spline / encode_spline
    type 12 CollideModel  decode_collide / encode_collide
    type 16 ColdSpell     decode_wscript / encode_wscript (the world-script file: scripts, collide tables, spline data)

Every decoder gives back everything the block holds (floats as raw 32-bit words, so nothing is rounded) and every
encoder lays the block out by the rules EA's tool used, so encode(decode(b)) == b. `check` proves it on a disc:

    python3 -I tools/tracks/objects.py --iso "SSX 3 (USA).iso" check [--section ARA1 ...]

Standard library only. Reads the user's own disc, read only; nothing it decodes is written anywhere.
"""
import argparse
import struct
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import sdb as S  # noqa: E402

NONE = 0xFFFFFFFF
ONE = 0x3F800000                    # 1.0f
DEADBEEF = 0xDEADBEEF               # the MSCAL placeholder cPS2ChunkResolve patches (MODELS.md 4)
GIF_HI = 0x302E4000                 # the batch GIF tag's upper word: PRE, PRIM 0x5C (strip, Gouraud, textured, blended)
GIF_REGS = 0x412                    # ST, RGBAQ, XYZF2
S_FIRST = 0x1B                      # a context's first batch unpacks above RenderModel's object constants
SPLIT = 0x80000000                  # a geometry REF's address bit: the context is split (a second pass)
SPLIT_GROUP = 2                     # a split context repeats its normal REFs after every 2 batches [verified: BAM]
V4_32, V2_8, V2_16M, V3_16M, V4_5 = 0x6C, 0x66, 0x75, 0x79, 0x6F
MASK_UV, MASK_XYZ = 0x50505050, 0x40404040


class CodecError(Exception):
    pass


def u32s(d, o, n):
    return list(struct.unpack_from("<%dI" % n, d, o))


def i32(v):
    return v - (1 << 32) if v & 0x80000000 else v


# ---- the VIF / DMA layer -----------------------------------------------------------------------------------------

class Words:
    """A VIF stream under construction, in 32-bit words."""

    def __init__(self):
        self.w = []

    def pad_to(self, slot):
        while len(self.w) % 4 != slot:
            self.w.append(0)

    def unpack(self, cmd, num, addr, data):
        self.pad_to(3)
        self.w.append(cmd << 24 | (num & 0xFF) << 16 | 0x8000 | addr)
        data = bytes(data) + bytes(-len(data) % 4)
        self.w.extend(struct.unpack("<%dI" % (len(data) // 4), data))

    def bytes(self):
        self.pad_to(0)
        return struct.pack("<%dI" % len(self.w), *self.w)


def vif_tokens(d, o, end):
    """[(cmd, imm, num, data)] of a VIF stream; NOPs dropped, the placeholder as cmd -1."""
    out = []
    while o < end:
        w = struct.unpack_from("<I", d, o)[0]
        o += 4
        if w == DEADBEEF:
            out.append((-1, 0, 0, b""))
            continue
        cmd, num, imm = w >> 24 & 0x7F, w >> 16 & 0xFF, w & 0xFFFF
        if cmd >= 0x60:
            vn, vl = cmd >> 2 & 3, cmd & 3
            bits = 16 if (vn, vl) == (3, 3) else (32 >> vl) * (vn + 1)
            n = ((num or 256) * bits + 31) // 32 * 4
        else:
            n = {0x20: 4, 0x30: 16, 0x31: 16}.get(cmd, 0)
        if cmd:
            out.append((cmd, imm, num, bytes(d[o:o + n])))
        o += n
    if o != end:
        raise CodecError("a VIF stream runs past its block")
    return out


def batch_geometry(b, first):
    """One batch's geometry block (MODELS.md 4): [init], ITOP 0, the GIF tag + header, strips, uvs, positions."""
    w = Words()
    n, ns = len(b["pos"]) // 6, len(b["strips"]) // 2
    s = S_FIRST if first else 0
    p = s + 2 + ns
    if first:
        w.w += [0x01000101, 0x05000000, 0, 0x30000000, ONE, ONE, ONE, ONE]
    w.w += [0, 0x04000000]
    w.unpack(V4_32, 2, s, struct.pack("<8I", n | 0x8000, GIF_HI, GIF_REGS, 0, ns, 0, n, 0))
    w.unpack(V2_8, ns, s + 2, b["strips"])
    w.pad_to(0)
    w.w += [0x20000000, MASK_UV]
    w.unpack(V2_16M, n, p + n, b["uv"])
    w.pad_to(0)
    w.w += [0x20000000, MASK_XYZ]
    w.unpack(V3_16M, n, p, b["pos"])
    return w.bytes(), p


def batch_third(data, n, p, cmd):
    """One batch's third-array block: normals (V3-16 masked, a model) or colours (V4-5, an instance), then the tail."""
    w = Words()
    w.w += [0x20000000, MASK_XYZ] if cmd == V3_16M else [0, 0x01000101]
    w.unpack(cmd, n, p + 2 * n, data)
    w.pad_to(0)
    w.w += [0x20000000, 0, DEADBEEF, 0x04000001]
    return w.bytes()


def parse_batch(d, a, qwc, first):
    """A geometry block -> {strips, uv, pos} (raw bytes, unpadded); checks it re-encodes exactly."""
    tk = vif_tokens(d, a, a + qwc * 16)
    un = [t for t in tk if t[0] >= 0x60]
    if [t[0] for t in un] != [V4_32, V2_8, V2_16M, V3_16M]:
        raise CodecError("a geometry block's unpacks: %s" % [hex(t[0]) for t in un])
    n, ns = un[2][2], un[1][2]
    b = {"strips": un[1][3][:2 * ns], "uv": un[2][3][:4 * n], "pos": un[3][3][:6 * n]}
    enc, p = batch_geometry(b, first)
    if enc != bytes(d[a:a + qwc * 16]):
        raise CodecError("a geometry block does not re-encode")
    return b, n, p


def parse_third(d, a, qwc, n, p, cmd):
    tk = vif_tokens(d, a, a + qwc * 16)
    un = [t for t in tk if t[0] >= 0x60]
    if len(un) != 1 or un[0][0] != cmd or un[0][2] != n:
        raise CodecError("a third-array block: %s" % [(hex(t[0]), t[2]) for t in un])
    size = 6 * n if cmd == V3_16M else 2 * n
    data = un[0][3][:size]
    if batch_third(data, n, p, cmd) != bytes(d[a:a + qwc * 16]):
        raise CodecError("a third-array block does not re-encode")
    return data


def read_chain(d, o):
    """[(qwc, addr)] of the REF tags from @p o to the RET."""
    tags = []
    while True:
        lo, hi, x, y = struct.unpack_from("<4I", d, o)
        if x or y:
            raise CodecError("a DMA tag with VIF codes")
        if lo == 0x60000000 and hi == 0:
            return tags
        if lo >> 16 != 0x3000:
            raise CodecError("a DMA tag 0x%08X is not REF / RET" % lo)
        tags.append((lo & 0xFFFF, hi))
        o += 16


def chain_qw(c):
    """A context's chain in qwords: its tags and the RET, rounded up to an odd count (a split chain of 3 tags gets one
    zero qword after its RET [verified: BAM])."""
    n = len(chain_order(len(c["batches"]), bool(c["flags"] & 6))) + 1
    return n | 1


def tag(qwc, addr):
    return struct.pack("<4I", 0x30000000 | qwc, addr, 0, 0)


RET = struct.pack("<4I", 0x60000000, 0, 0, 0)


def chain_order(nb, split):
    """The REF order of one context's chain: [(batch, 'g' | 't')] (MODELS.md 4: a split context repeats its third-array
    REFs after every SPLIT_GROUP batches)."""
    out = []
    for g in range(0, nb, SPLIT_GROUP if split else nb or 1):
        grp = range(g, min(nb, g + (SPLIT_GROUP if split else nb)))
        for b in grp:
            out += [(b, "g"), (b, "t")]
        if split:
            out += [(b, "t") for b in grp]
    return out


def model_dma(ctxs):
    """A model's geometry and normal blocks and, per batch in model order, {gq, ga, nq, na, n, p}: the qword counts and
    DMA-relative offsets of its two blocks, its vertex count and its VU address P (MODELS.md 4)."""
    geo, nrm, refs = [], [], []
    at = sum(chain_qw(c) * 16 for c in ctxs)
    for c in ctxs:
        for bi, b in enumerate(c["batches"]):
            g, p = batch_geometry(b, bi == 0)
            n = len(b["pos"]) // 6
            geo.append(g)
            nrm.append(batch_third(b["nrm"], n, p, V3_16M))
            refs.append({"gq": len(g) // 16, "ga": at, "n": n, "p": p})
            at += len(g)
    for r, t in zip(refs, nrm):
        r["nq"], r["na"] = len(t) // 16, at
        at += len(t)
    return geo, nrm, refs


# ---- type 2: Model -------------------------------------------------------------------------------------------------

def decode_model(d):
    """tModelRecord (MODELS.md 2, FORMAT.md 12) -> dict; floats as raw words."""
    d = bytes(d)
    rid, nmesh, mh, mb, flags, anim_time = struct.unpack_from("<IiIIiI", d, 0)
    scale = u32s(d, 0x18, 3)
    dma = struct.unpack_from("<I", d, 0x24)[0]
    nmat = struct.unpack_from("<i", d, mb)[0]
    m = {"rid": rid, "flags": flags, "anim_time": anim_time, "scale": scale,
         "materials": u32s(d, mb + 4, nmat), "nodes": []}
    for i in range(nmesh):
        par, mesh, anim, mat = struct.unpack_from("<iIII", d, mh + 16 * i)
        node = {"parent": par, "matrix": None if mat == NONE else u32s(d, mat, 16), "mesh": None, "anim": None,
                "mesh_none": mesh, "anim_none": anim}
        if mesh not in (0, NONE):
            box = u32s(d, mesh, 6)
            mfl, nctx, pctx = struct.unpack_from("<iiI", d, mesh + 0x18)
            ctxs = []
            for c in range(nctx):
                cp = struct.unpack_from("<I", d, pctx + 4 * c)[0]
                mi, cfl, off = struct.unpack_from("<hHI", d, cp)
                ctxs.append({"material": mi, "flags": cfl, "off": off})
            node["mesh"] = {"box": box, "flags": mfl, "ctxs": ctxs}
            del node["mesh_none"]
        if anim not in (0, NONE):
            node["anim"] = decode_anim(d, anim)
            del node["anim_none"]
        m["nodes"].append(node)
    # the DMA data: every context's chain, its geometry and normal blocks
    for node in m["nodes"]:
        for c in (node["mesh"] or {}).get("ctxs", []):
            tags = read_chain(d, dma + c.pop("off"))
            split = bool(c["flags"] & 6)
            nb = sum(1 for q, a in tags) // 2
            if split:
                nb = 0
                while len(chain_order(nb, True)) < len(tags):
                    nb += 1
            order = chain_order(nb, split)
            if len(order) != len(tags):
                raise CodecError("a chain of %d tags is not %d batches" % (len(tags), nb))
            gq, tq = {}, {}
            for (b, kind), (q, a) in zip(order, tags):
                if kind == "g":
                    if bool(a & SPLIT) != split:
                        raise CodecError("a geometry REF's split bit")
                    gq[b] = (q, a & ~SPLIT)
                elif b in tq and tq[b] != (q, a):
                    raise CodecError("a repeated normal REF differs")
                else:
                    tq[b] = (q, a)
            c["batches"] = []
            for b in range(nb):
                bt, n, p = parse_batch(d, dma + gq[b][1], gq[b][0], b == 0)
                bt["nrm"] = parse_third(d, dma + tq[b][1], tq[b][0], n, p, V3_16M)
                c["batches"].append(bt)
    if encode_model(m) != d:
        raise CodecError("model 0x%X does not re-encode" % rid)
    return m


def decode_anim(d, o):
    rest = u32s(d, o, 6)
    mask, nch, pch = struct.unpack_from("<iiI", d, o + 0x18)
    chans = []
    for c in range(nch):
        cp = struct.unpack_from("<I", d, pch + 4 * c)[0]
        ns, ps = struct.unpack_from("<iI", d, cp)
        chans.append([u32s(d, ps + 0x18 * k, 6) for k in range(ns)])
    if bin(mask).count("1") != nch:
        raise CodecError("an animation's mask 0x%X has not %d channels" % (mask, nch))
    return {"rest": rest, "mask": mask, "channels": chans}


def encode_anim(a, base):
    """An animation record at offset @p base: the record, its channel table, each channel and its segments."""
    nch = len(a["channels"])
    out = bytearray(struct.pack("<6IiiI", *a["rest"], a["mask"], nch, base + 0x24))
    tab = len(out)
    out += bytes(4 * nch)
    for c, segs in enumerate(a["channels"]):
        struct.pack_into("<I", out, tab + 4 * c, base + len(out))
        out += struct.pack("<iI", len(segs), base + len(out) + 8)
        for s in segs:
            out += struct.pack("<6I", *s)
    return bytes(out)


def model_batches(m):
    """[(node, ctx, batch index, batch)] in the model's order."""
    out = []
    for ni, node in enumerate(m["nodes"]):
        for ci, c in enumerate((node["mesh"] or {}).get("ctxs", [])):
            for bi, b in enumerate(c["batches"]):
                out.append((ni, ci, bi, b))
    return out


def encode_model(m):
    nodes = m["nodes"]
    out = bytearray(0x28)
    mb = len(out)
    out += struct.pack("<i%dI" % len(m["materials"]), len(m["materials"]), *m["materials"])
    mh = len(out)
    out += bytes(16 * len(nodes))
    ctx_sites = []
    ptr = [[node["parent"], node.get("mesh_none", NONE), node.get("anim_none", NONE), NONE] for node in nodes]
    out += bytes(-len(out) % 16)                # the matrices, 16-aligned, then the meshes, then the animations
    for i, node in enumerate(nodes):
        if node["matrix"] is not None:
            ptr[i][3] = len(out)
            out += struct.pack("<16I", *node["matrix"])
    for i, node in enumerate(nodes):
        if node["mesh"] is not None:
            me = node["mesh"]
            ptr[i][1] = len(out)
            nctx = len(me["ctxs"])
            out += struct.pack("<6IiiI", *me["box"], me["flags"], nctx, ptr[i][1] + 0x24)
            tab = len(out)
            out += bytes(4 * nctx)
            for k, c in enumerate(me["ctxs"]):
                struct.pack_into("<I", out, tab + 4 * k, len(out))
                ctx_sites.append((len(out), c))
                out += struct.pack("<hHI", c["material"], c["flags"], 0)
    for i, node in enumerate(nodes):
        if node["anim"] is not None:
            ptr[i][2] = len(out)
            out += encode_anim(node["anim"], len(out))
    for i, p in enumerate(ptr):
        struct.pack_into("<iIII", out, mh + 16 * i, *p)
    out += bytes(-len(out) % 16)
    dma = len(out)
    # the chains, then every geometry block, then every normal block
    ctxs = [c for _, c in ctx_sites]
    geo, nrm, refs = model_dma(ctxs)
    k = 0
    chains = bytearray()
    for site, c in ctx_sites:
        struct.pack_into("<I", out, site + 4, len(chains))
        split = bool(c["flags"] & 6)
        nb = len(c["batches"])
        for b, kind in chain_order(nb, split):
            r = refs[k + b]
            chains += tag(r["gq"], r["ga"] | (SPLIT if split else 0)) if kind == "g" else tag(r["nq"], r["na"])
        chains += RET
        chains += bytes(16 * (chain_qw(c) - len(chain_order(nb, split)) - 1))
        k += nb
    out += chains + b"".join(geo) + b"".join(nrm)
    struct.pack_into("<IiIIiI3II", out, 0, m["rid"], len(nodes), mh, mb, m["flags"], m["anim_time"], *m["scale"], dma)
    return bytes(out)


# ---- type 3: Instance -------------------------------------------------------------------------------------------

INST_HEAD = 0xA0            # the record's words before its DMA data (tInstanceRecord + the DMA offset word and a 0)


def model_ctxs(m):
    return [c for node in m["nodes"] for c in (node["mesh"] or {}).get("ctxs", [])]


def decode_instance(d, m):
    """tInstanceRecord + its DMA data (MODELS.md 5, FORMAT.md 13) -> {"head": 40 words, "colors": [bytes per batch]};
    @p m is the instance's decoded model. The chains are derived from the model's (chain_order: the geometry REFs and
    the repeated split REFs point into the model's data, the others at the instance's colour blocks)."""
    d = bytes(d)
    head = u32s(d, 0, INST_HEAD // 4)
    if head[0x98 // 4] != INST_HEAD:
        raise CodecError("an instance's DMA data is not at 0xA0")
    ctxs = model_ctxs(m)
    _, _, refs = model_dma(ctxs)
    o, k, colors = INST_HEAD, 0, []
    for c in ctxs:
        tags = read_chain(d, o)
        nb = len(c["batches"])
        firsts = {}
        for (b, kind), (q, a) in zip(chain_order(nb, bool(c["flags"] & 6)), tags):
            if kind == "t" and b not in firsts:
                firsts[b] = (q, a)
        for b in range(nb):
            q, a = firsts[b]
            colors.append(parse_third(d, INST_HEAD + a, q, refs[k + b]["n"], refs[k + b]["p"], V4_5))
        o += 16 * chain_qw(c)
        k += nb
    i = {"head": head, "colors": colors}
    if encode_instance(i, m) != d:
        raise CodecError("instance 0x%X does not re-encode" % head[0x78 // 4])
    return i


def encode_instance(i, m):
    ctxs = model_ctxs(m)
    _, _, refs = model_dma(ctxs)
    blocks = [batch_third(col, r["n"], r["p"], V4_5) for col, r in zip(i["colors"], refs)]
    at = sum(chain_qw(c) * 16 for c in ctxs)
    cat = []
    for b in blocks:
        cat.append(at)
        at += len(b)
    chains, k = bytearray(), 0
    for c in ctxs:
        split, nb = bool(c["flags"] & 6), len(c["batches"])
        seen = set()
        for b, kind in chain_order(nb, split):
            r = refs[k + b]
            if kind == "g":
                chains += tag(r["gq"], r["ga"] | (SPLIT if split else 0))
            elif b in seen:
                chains += tag(r["nq"], r["na"])
            else:
                seen.add(b)
                chains += tag(len(blocks[k + b]) // 16, cat[k + b])
        chains += RET + bytes(16 * (chain_qw(c) - len(chain_order(nb, split)) - 1))
        k += nb
    return struct.pack("<40I", *i["head"]) + bytes(chains) + b"".join(blocks)


# ---- type 8: Spline ----------------------------------------------------------------------------------------------

SPLINE_HEAD, SEG = 0x30, 0x90


def decode_spline(d, index, seg_base):
    """tSplineRecord + its segments (worldrecords.h, FORMAT.md 14) -> dict. @p index is the spline's RID index and
    @p seg_base the section's count of segments before it: the segments' prev / next / parent words hold those global
    indices on the disc (resolveSpline turns them into pointers)."""
    d = bytes(d)
    rid = struct.unpack_from("<I", d, 0)[0]
    box = u32s(d, 4, 6)
    flags, nseg, head, surf, pad = struct.unpack_from("<iiIiI", d, 0x1C)
    segs = []
    for j in range(nseg):
        o = SPLINE_HEAD + SEG * j
        w = u32s(d, o, SEG // 4)
        segs.append({"isect": w[0:3], "length": w[3], "basis": w[4:20], "inv": w[20:24], "box": w[27:33],
                     "distance": w[33], "tail": w[34:36]})
    sp = {"rid": rid, "box": box, "flags": flags, "head": head, "surface": surf, "pad": pad, "segments": segs}
    if encode_spline(sp, index, seg_base) != d:
        raise CodecError("spline 0x%X does not re-encode" % rid)
    return sp


def encode_spline(sp, index, seg_base):
    segs = sp["segments"]
    out = bytearray(struct.pack("<I6IiiIiI", sp["rid"], *sp["box"], sp["flags"], len(segs), sp["head"],
                                sp["surface"], sp["pad"]))
    for j, g in enumerate(segs):
        prev = seg_base + j - 1 if j else -1
        nxt = seg_base + j + 1 if j + 1 < len(segs) else -1
        out += struct.pack("<3II16I4Iii i6II2I", *g["isect"], g["length"], *g["basis"], *g["inv"], prev, nxt, index,
                           *g["box"], g["distance"], *g["tail"])
    return bytes(out)


# ---- type 12: CollideModel ---------------------------------------------------------------------------------------

def align(x, a):
    return x + (-x % a)


def decode_collide(d):
    """tCollideModelRecord (worldrecords.h, FORMAT.md 13) -> dict. Method 1: per mesh its faces (u8 triples), boxes
    (one per 10 faces), vertices and face normals (t4Vector words); method 3: the packed sphere trees, raw."""
    d = bytes(d)
    meth, n, cd, lo, go = struct.unpack_from("<HHiii", d, 0)
    c = {"method": meth, "meshes": [], "tree": None}
    if meth == 1:
        o = cd
        for k in range(n):
            nf, nv, fo, bo, vo, no = struct.unpack_from("<HHIIII", d, o)
            nb = (nf + 9) // 10
            c["meshes"].append({"faces": d[o + fo:o + fo + 3 * nf], "boxes": u32s(d, o + bo, 6 * nb),
                                "verts": u32s(d, o + vo, 4 * nv), "normals": u32s(d, o + no, 4 * nf)})
            o = o + no + 16 * nf
    elif meth == 3:
        c["tree"] = d[cd:lo]
        c["count"] = n
    else:
        raise CodecError("collide model method %d" % meth)
    if encode_collide(c) != d:
        raise CodecError("a collide model does not re-encode")
    return c


def encode_collide(c):
    out = bytearray(16)
    if c["method"] == 1:
        n = len(c["meshes"])
        for me in c["meshes"]:
            o = len(out)
            nf, nv = len(me["faces"]) // 3, len(me["verts"]) // 4
            fo = 0x14
            bo = align(fo + 3 * nf, 4)
            vo = align(o + bo + 24 * ((nf + 9) // 10), 16) - o
            no = vo + 16 * nv
            out += struct.pack("<HHIIII", nf, nv, fo, bo, vo, no) + me["faces"]
            out += bytes(o + bo - len(out))
            out += struct.pack("<%dI" % len(me["boxes"]), *me["boxes"])
            out += bytes(o + vo - len(out))
            out += struct.pack("<%dI" % len(me["verts"]), *me["verts"]) + struct.pack("<%dI" % len(me["normals"]),
                                                                                       *me["normals"])
        geo_size = 4 * n
    else:
        n = c["count"]
        out += c["tree"]
        geo_size = 0x140 * n
    lo = align(len(out), 4)
    out += bytes(lo - len(out)) + struct.pack("<II", DEADBEEF, DEADBEEF)
    go = align(len(out), 16)
    out += bytes(go - len(out)) + struct.pack("<I", DEADBEEF) * (geo_size // 4)
    struct.pack_into("<HHiii", out, 0, c["method"], n, 16, lo, go)
    return bytes(out)


# ---- type 16: ColdSpell, the world-script file ----------------------------------------------------------------------

WS_HEAD = 0x5C
WS_FIELDS = ("cookie", "coldfusion", "scriptcookie", "checksum", "n_global", "global", "n_inst", "inst", "n_mission",
             "mission", "n_process", "process", "n_task", "task", "n_headers", "headers", "colrec", "n_handles",
             "handles", "n_colrec", "colentry", "n_spline", "spline")


def decode_wscript(d):
    """tScriptFileHeader and its tables (wscriptcache.h, FORMAT.md 15) -> dict: the header words, the script part
    (0x5C .. the collide records: global / instance / mission / process / task data, script headers and code) raw,
    the collide records [(method, init flags, script id, collide model RID, [surface words...])], the per-instance
    handles, the spline data [(flags, surface)]."""
    d = bytes(d)
    h = dict(zip(WS_FIELDS, struct.unpack_from("<4s4s4s20i", d, 0)))
    if struct.unpack_from("<H", d, 0)[0] != S.WS_COOKIE:
        raise CodecError("a world-script file's cookie")
    ent = struct.unpack_from("<%di" % h["n_colrec"], d, h["colentry"])
    recs = []
    for k, e in enumerate(ent):
        o = h["colrec"] + e
        end = h["colrec"] + ent[k + 1] if k + 1 < len(ent) else h["handles"]
        if (end - o - 16) % 12:
            raise CodecError("a collide record of %d bytes" % (end - o))
        meth, init, sid, cm = struct.unpack_from("<iiII", d, o)
        recs.append({"method": meth, "init": init, "script": sid, "model": cm,
                     "surfaces": [u32s(d, x, 3) for x in range(o + 16, end, 12)]})
    w = {"head": h, "scripts": d[WS_HEAD:h["colrec"]], "records": recs,
         "handles": list(struct.unpack_from("<%dH" % h["n_handles"], d, h["handles"])),
         "splines": [struct.unpack_from("<hh", d, h["spline"] + 4 * k) for k in range(h["n_spline"])]}
    if encode_wscript(w) != d:
        raise CodecError("a world-script file does not re-encode")
    return w


def encode_wscript(w):
    """The file: the header, the script part as given (its table offsets kept from the header), the collide records,
    the handles (4-aligned), the entry table, the spline data."""
    h = dict(w["head"])
    out = bytearray(WS_HEAD) + w["scripts"]
    h["colrec"] = len(out)
    ent = []
    for r in w["records"]:
        ent.append(len(out) - h["colrec"])
        out += struct.pack("<iiII", r["method"], r["init"], r["script"], r["model"])
        for sw in r["surfaces"]:
            out += struct.pack("<3I", *sw)
    h["handles"], h["n_handles"] = len(out), len(w["handles"])
    out += struct.pack("<%dH" % len(w["handles"]), *w["handles"])
    out += bytes(-len(out) % 4)
    h["colentry"], h["n_colrec"] = len(out), len(ent)
    out += struct.pack("<%di" % len(ent), *ent)
    h["spline"], h["n_spline"] = len(out), len(w["splines"])
    for f, s in w["splines"]:
        out += struct.pack("<hh", f, s)
    struct.pack_into("<4s4s4s20i", out, 0, *[h[k] for k in WS_FIELDS])
    return bytes(out)


# ---- the check -------------------------------------------------------------------------------------------------------

def world_of(args):
    off, size = S.iso_extent(args.iso, S.SOURCE)
    with open(args.iso, "rb") as f:
        f.seek(off)
        big = f.read(size)
    m = S.big_members(big)
    sdb = [v for k, v in m.items() if k.endswith(".sdb")][0]
    return S.World(sdb, [v for k, v in m.items() if k.endswith(".ssb")][0])


NAMES = {2: "model", 3: "instance", 8: "spline", 12: "collide", 16: "wscript"}


def section_objects(w, name):
    """{type: {rid: bytes}} of a section's global page, for the object types."""
    s = w.section_index(name)
    pg = w.hull_page(w.sdb.sections[s]["global_hull"])
    out = {t: {} for t in NAMES}
    for b in w.blocks(pg):
        if b[0] in NAMES and b[1] & 0xFF == s:
            out[b[0]][b[1]] = bytes(w.block_data(pg, b))
    return out


def decode_section(objs):
    """Every object block of a section decoded: {type: {rid: dict}}; raises CodecError on the first block that does not
    round trip."""
    out = {t: {} for t in NAMES}
    for r, d in objs[2].items():
        out[2][r] = decode_model(d)
    for r, d in objs[3].items():
        mr = struct.unpack_from("<I", d, 0x80)[0]
        if mr not in out[2]:
            raise CodecError("instance 0x%X: model 0x%X not in its section" % (r, mr))
        out[3][r] = decode_instance(d, out[2][mr])
    base = 0
    for r in sorted(objs[8]):
        out[8][r] = decode_spline(objs[8][r], r >> 8, base)
        base += len(out[8][r]["segments"])
    for r, d in objs[12].items():
        out[12][r] = decode_collide(d)
    for r, d in objs[16].items():
        if d != bytes(len(d)):          # the skies' 92 zero bytes: no world scripts (dropped by the cookie)
            out[16][r] = decode_wscript(d)
    return out


def cmd_check(w, args):
    names = args.section or [w.sdb.name(i) for i in range(len(w.sdb.sections))]
    bad, tally = 0, {t: 0 for t in NAMES}
    for name in names:
        objs = section_objects(w, name)
        try:
            dec = decode_section(objs)
            for t in NAMES:
                tally[t] += len(dec[t])
        except (CodecError, struct.error) as e:
            bad += 1
            print("%s: %s" % (name, e))
    for t in NAMES:
        print("%-8s %6d blocks round trip" % (NAMES[t], tally[t]))
    print("FAIL %d section(s)" % bad if bad else "PASS")
    return 1 if bad else 0


def main():
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("--iso", required=True)
    sub = ap.add_subparsers(dest="cmd", required=True)
    c = sub.add_parser("check")
    c.add_argument("--section", action="append")
    args = ap.parse_args()
    return cmd_check(world_of(args), args)


if __name__ == "__main__":
    sys.exit(main())
