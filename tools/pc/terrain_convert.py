#!/usr/bin/env python3
"""Reference extractor: SSX 3 PS2 terrain (Bezier patches, stream type 1) -> triangles, OBJ, preview PNGs.

    python3 tools/pc/terrain_convert.py --disc DIR | --iso ISO  COMMAND ...  -o OUTDIR
    python3 tools/pc/terrain_convert.py --selftest

DIR holds the disc's DATA/ tree (or the parts used: DATA/WORLDS/BAM.BIG); ISO is the user's own disc image. Output
goes to OUTDIR, a scratch directory: the OBJs and PNGs derive from the user's disc and are game data, never to be
committed. This tool contains no game data. docs/port/TERRAIN.md describes the formats and the evidence.

Commands:
  list                         sections (names from bam.sdb) with patch counts and bounds
  survey                       record statistics: layer types, flag bits, texture ids, UV ranges
  draw                         tessellate the selection: OBJ (+ MTL, textures) and PNG views
  seams                        check that neighbouring patches of the selection meet (T-junctions, gaps)

Selection (draw, seams; default every patch):
  --section S[,S...]           the patches of these sections (index or bam.sdb name, e.g. 8 or ARA1)
  --around=X,Y,Z,R             the patches whose bounding sphere comes within R (cm) of the point

Options:
  --lod 4|6|8|N|auto           grid order (default 8). 4 / 6 / 8 use the game's basis tables; another N gives an
                               N x N grid (a PC choice); auto picks per-edge LODs from --eye as the game does and
                               draws uniform and mixed (stitched) patches like chains 1 and 2
  --eye X,Y,Z                  eye for --lod auto and the perspective view (default: above the selection's centre)
  --look X,Y,Z                 look-at point for the perspective view (default: the selection's centre)
  --lod-near CM --lod-far CM   the LOD distances (default 3000 / 15000, cPS2BezierMan::Init)
  --views top,persp            which PNGs to write (default both); --size N, --fov DEG
  --shade final|base|light|lod how to colour the PNG (default final: base, then the lightmap pass as the GS blends it)
  --gain K                     scale the final colour (default 1.0)
  --uv base|lm                 which UV set the OBJ carries (default base); --no-obj, --no-png, --normals

How it tessellates (the game's own path): positions are evaluated from the record's 16 power-basis coefficient
vectors with the cBezierCache basis tables (evalPatchPositions), the UVs are bilinear in the four corner UVs
(fillPatchUVs) and the lightmap UVs an even grid over the patch's lightmap rectangle (fillPatchLightmapUVs). Uniform
patches are drawn as n - 1 strips of row pairs (chain 1). Mixed patches keep the 8 x 8 grid, re-evaluate each edge
whose LOD is below 8 at that LOD's parameters, relinearise the edge UVs, and stitch the 6 x 6 interior to the four
edges with one zigzag strip per edge (chain 2).
"""
import argparse
import math
import os
import random
import struct
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).absolute().parent))
import tex_convert as tc  # noqa: E402  (RefPack, BIG, ISO, shapes, PNG)
import model_convert as mc  # noqa: E402  (Disc, World: the bam.ssb stream)

T_PATCH, T_IMAGE, T_LIGHTPAGE = 1, 9, 10
REC_SIZE = 0x1B0
LAYER_BASE, LAYER_LIGHTMAP = 1, 5
LOD_TABLE = (4, 4, 6, 8)        # patchLodContext_fogLevelTable, indexed by the clamped level 1..3


def f32(x):
    return struct.unpack("<f", struct.pack("<f", x))[0]


# ------------------------------------------------------------------------------------------------ basis tables

STEP = {4: f32(0.33333334), 6: f32(0.2), 8: f32(0.14285715)}   # cBezierCache::allocateCaches constants


def basis_table(n):
    """Rows (t^3, t^2, t, 1), t = i * step in float32 as cBezierCache::allocateCaches builds them; other n (a PC
    choice) use t = i / (n - 1)."""
    rows = []
    for i in range(n):
        t = f32(i * STEP[n]) if n in STEP else f32(i / (n - 1))
        tt = f32(t * t)
        rows.append((f32(tt * t), tt, t, 1.0))
    return rows


def dbasis_table(n):
    """Rows (3t^2, 2t, 1, 0) as the derivative tables (t * (t * 3), t + t)."""
    rows = []
    for i in range(n):
        t = f32(i * STEP[n]) if n in STEP else f32(i / (n - 1))
        rows.append((f32(t * f32(t * 3.0)), f32(t + t), 1.0, 0.0))
    return rows


# ------------------------------------------------------------------------------------------------ the record

class Patch:
    """tPatchRecord (include/world/patchrecord.h), 0x1B0 bytes, as stored in the stream (before the resolver adds
    m_iNumImages to the light-page id at +0x1A2)."""

    def __init__(self, rec, rid=None):
        self.raw = rec
        self.rid = struct.unpack_from("<I", rec, 0x150)[0] if rid is None else rid
        self.section = self.rid & 0xFF
        self.stype, self.sflags, self.flags = struct.unpack_from("<hHI", rec, 8)
        self.lm = struct.unpack_from("<4f", rec, 0x10)          # lightmap rectangle: origin u, v, size u, v
        u = struct.unpack_from("<8f", rec, 0x20)
        # first row: left (u0, v0), right (u1, v1); last row: left, right
        self.uv = ((u[0], u[1]), (u[2], u[3]), (u[4], u[5]), (u[6], u[7]))
        # coef[a][k]: block a (+0x40 + a * 0x40) is the t^(3-a) term, row k inside it the s^(3-k) term
        self.coef = [[struct.unpack_from("<4f", rec, 0x40 + a * 0x40 + k * 0x10) for k in range(4)]
                     for a in range(4)]
        self.sphere = struct.unpack_from("<4f", rec, 0x140)
        self.bmin = struct.unpack_from("<3f", rec, 0x158)
        self.bmax = struct.unpack_from("<3f", rec, 0x164)
        self.corners = [struct.unpack_from("<3f", rec, 0x170 + 12 * c) for c in range(4)]
        self.tex = struct.unpack_from("<3h", rec, 0x1A0)        # base image, light page, shine texture

    def layers(self):
        return [(self.flags >> (3 * i)) & 7 for i in range(3)]

    def point(self, bs, bt):
        """P = sum_a (sum_k coef[a][k] * bs[k]) * bt[a], accumulated in the VU0 order (x, y, z, w)."""
        rows = []
        for a in range(4):
            c = self.coef[a]
            rows.append([((c[0][e] * bs[0] + c[1][e] * bs[1]) + c[2][e] * bs[2]) + c[3][e] * bs[3] for e in range(3)])
        return tuple(((rows[0][e] * bt[0] + rows[1][e] * bt[1]) + rows[2][e] * bt[2]) + rows[3][e] * bt[3]
                     for e in range(3))


def grid_positions(p, n):
    b = basis_table(n)
    return [p.point(b[i], b[j]) for i in range(n) for j in range(n)]


def grid_uvs(p, n):
    """fillPatchUVs: row i runs from its left end to its right end; the ends step from the first row to the last."""
    (l0, r0, l1, r1) = p.uv
    st = 1.0 / (n - 1)
    out = []
    for i in range(n):
        L = (l0[0] + (l1[0] - l0[0]) * st * i, l0[1] + (l1[1] - l0[1]) * st * i)
        R = (r0[0] + (r1[0] - r0[0]) * st * i, r0[1] + (r1[1] - r0[1]) * st * i)
        for j in range(n):
            out.append((L[0] + (R[0] - L[0]) * st * j, L[1] + (R[1] - L[1]) * st * j))
    return out


def grid_lmuvs(p, n):
    """fillPatchLightmapUVs: u = origin.u + size.u * i / (n - 1), v = origin.v + size.v * j / (n - 1)."""
    ou, ov, su, sv = p.lm
    st = 1.0 / (n - 1)
    return [(ou + su * st * i, ov + sv * st * j) for i in range(n) for j in range(n)]


def grid_normals(p, n):
    """computePatchNormals: normalize(dP/dt x dP/ds)."""
    b, db = basis_table(n), dbasis_table(n)
    out = []
    for i in range(n):
        for j in range(n):
            ds = p.point(db[i], b[j])
            dt = p.point(b[i], db[j])
            c = (dt[1] * ds[2] - dt[2] * ds[1], dt[2] * ds[0] - dt[0] * ds[2], dt[0] * ds[1] - dt[1] * ds[0])
            ln = math.sqrt(c[0] * c[0] + c[1] * c[1] + c[2] * c[2])
            out.append((c[0] / ln, c[1] / ln, c[2] / ln) if ln else c)
    return out


# ------------------------------------------------------------------------------------------------ LOD and topology

def edge_lods(p, eye, near=3000.0, far=15000.0):
    """cPatchLodContext::cPatchLodContext / _submitPatch: per edge (01, 23, 02, 13) level = c + k * (d_a^2 + d_b^2) clamped to
    [1, 3], mapped through {4, 4, 6, 8}."""
    nn, ff = near * near * 2.0, far * far * 2.0
    k = (1.0 - 3.0) / (ff - nn)
    c = 3.0 - k * nn
    d = [sum((eye[e] - q[e]) ** 2 for e in range(3)) for q in p.corners]
    out = []
    for a, b in ((0, 1), (2, 3), (0, 2), (1, 3)):
        lv = c + k * (d[a] + d[b])
        lv = min(lv, 3.0) if lv >= 1.0 else 1.0
        out.append(LOD_TABLE[int(lv)])
    return out


def strip_tris(seq):
    """A GS triangle strip -> triangles (winding alternated so all face the same way)."""
    out = []
    for k in range(len(seq) - 2):
        a, b, c = seq[k], seq[k + 1], seq[k + 2]
        out.append((a, b, c) if k % 2 == 0 else (b, a, c))
    return out


def uniform_strips(n):
    """Chain 1: n - 1 strips, strip r zigzags rows r and r + 1: (r,0) (r+1,0) (r,1) (r+1,1) ..."""
    return [[(r + d) * n + c for c in range(n) for d in (0, 1)] for r in range(n - 1)]


# the four edges of the 8 x 8 grid in chain 2's terms: (edgeLods index, edge cell (row, col) of step k, inner cell)
MIXED_EDGES = (
    (0, lambda k: (0, k), lambda k: (1, 1 + k)),     # edge 01: row 0
    (1, lambda k: (7, k), lambda k: (6, 1 + k)),     # edge 23: row 7
    (2, lambda k: (k, 0), lambda k: (1 + k, 1)),     # edge 02: column 0
    (3, lambda k: (k, 7), lambda k: (1 + k, 6)),     # edge 13: column 7
)


def mixed_strips(lods):
    """Chain 2 (kernel 0x0D90 and the stitch routine 0x2BD8): 5 interior strips over rows 1-6 / columns 1-6, then per
    edge a strip between the 6 inner points A/B and the edge's L points (the longer sequence first)."""
    strips = [[(r + d) * 8 + c for c in range(1, 7) for d in (0, 1)] for r in range(1, 6)]
    for li, edge, inner in MIXED_EDGES:
        L = lods[li]
        E = [edge(k)[0] * 8 + edge(k)[1] for k in range(L)]
        inn = [inner(k)[0] * 8 + inner(k)[1] for k in range(6)]
        A, B = (inn, E) if 6 > L else (E, inn)
        seq = []
        for k in range(len(B)):
            seq += [A[k], B[k]]
        seq += A[len(B):]
        strips.append(seq)
    return strips


def mixed_grid(p, lods):
    """The 8 x 8 VU memory image after kernel 0x0D90: edges with LOD < 8 re-evaluated at that LOD's parameters
    (positions 1..L-1 along the edge), and the edge UVs / lightmap UVs relinearised with the edge's step (1..5)."""
    n = 8
    pos, uv, lm = grid_positions(p, n), grid_uvs(p, n), grid_lmuvs(p, n)
    for li, edge, _ in MIXED_EDGES:
        L = lods[li]
        if L < 8:
            b = basis_table(L)
            for k in range(1, L):
                r, c = edge(k)
                s_i, t_i = {0: (0, k), 1: (L - 1, k), 2: (k, 0), 3: (k, L - 1)}[li]
                pos[r * 8 + c] = p.point(b[s_i], b[t_i])
    for arr in (uv, lm):
        for li, edge, _ in MIXED_EDGES:
            f = STEP[lods[li]]
            a0 = arr[edge(0)[0] * 8 + edge(0)[1]]
            a7 = arr[edge(7)[0] * 8 + edge(7)[1]]
            d = ((a7[0] - a0[0]) * f, (a7[1] - a0[1]) * f)
            for k in range(1, 6):
                r, c = edge(k)
                arr[r * 8 + c] = (a0[0] + d[0] * k, a0[1] + d[1] * k)
    return pos, uv, lm


class TMesh:
    def __init__(self):
        self.v, self.uv, self.lm, self.vn, self.tris = [], [], [], [], []   # tris: (a, b, c, patch index)
        self.patches, self.kind = [], []

    def add(self, p, mode, eye=None, near=3000.0, far=15000.0, normals=False):
        """mode: an int grid order, or 'auto' (the game's LOD choice from eye)."""
        pi = len(self.patches)
        self.patches.append(p)
        if mode == "auto":
            lods = edge_lods(p, eye, near, far)
            if lods[0] == lods[1] == lods[2] == lods[3]:
                n = lods[0]
                pos, uv, lm, strips, kind = grid_positions(p, n), grid_uvs(p, n), grid_lmuvs(p, n), \
                    uniform_strips(n), n
            else:
                n = 8
                pos, uv, lm = mixed_grid(p, lods)
                strips, kind = mixed_strips(lods), 0
        else:
            n = mode
            pos, uv, lm, strips, kind = grid_positions(p, n), grid_uvs(p, n), grid_lmuvs(p, n), \
                uniform_strips(n), n
        self.kind.append(kind)
        nrm = grid_normals(p, n) if normals else [None] * (n * n)
        base = len(self.v)
        self.v += pos
        self.uv += uv
        self.lm += lm
        self.vn += nrm
        for s in strips:
            for a, b, c in strip_tris(s):
                if a != b and b != c and a != c:
                    self.tris.append((base + a, base + b, base + c, pi))


# ------------------------------------------------------------------------------------------------ world access

def section_names(disc):
    """bam.sdb: a 0x50-byte header, then 0x58-byte section records with the name at +0 (49 on the disc)."""
    big = disc.read("DATA/WORLDS/BAM.BIG")
    sdb = dict((n.split("/")[-1].lower(), d) for n, d in tc.big_members(big)).get("bam.sdb")
    if not sdb:
        return {}
    cnt = struct.unpack_from("<I", sdb, 8)[0]
    return {i: sdb[0x50 + i * 0x58:0x50 + i * 0x58 + 16].split(b"\0")[0].decode("latin1") for i in range(cnt)}


def all_patches(world):
    """Every patch block (type 1, one 0x1B0 record each), first occurrence per resource id."""
    seen = {}
    for pg in range(len(world.page_offsets)):
        for t, rid, o, sz in world.blocks(pg):
            if t == T_PATCH and rid not in seen:
                if sz != REC_SIZE:
                    print("patch %#x: size %d" % (rid, sz), file=sys.stderr)
                    continue
                seen[rid] = Patch(world.page(pg)[o:o + sz], rid)
    return list(seen.values())


def load_textures(world, mesh, shade):
    """Base images (type 9, id = m_sTextures[0]) and light pages (type 10, id = m_sTextures[1] as stored), raw PS2
    alpha (0x80 = 1.0)."""
    world.build_index(types=(T_IMAGE, T_LIGHTPAGE))
    want = set()
    for p in mesh.patches:
        if shade in ("final", "base", "lod"):
            want.add((T_IMAGE, p.tex[0]))
        if shade in ("final", "light", "lod"):
            want.add((T_LIGHTPAGE, p.tex[1]))
    out = {}
    for t, i in want:
        key = (t, (i << 8) | 0xFF)
        if i < 0 or key not in world.index:
            continue
        try:
            info, levels, warn = tc.decode_shape(world.get(*key), 0, raw_alpha=True)
            if levels:
                out[(t, i)] = levels[0]
        except Exception as e:     # noqa: BLE001
            print("texture %s: %s" % ((t, i), e), file=sys.stderr)
    return out


# ------------------------------------------------------------------------------------------------ output

def write_obj(path, mesh, which="base"):
    uvs = mesh.uv if which == "base" else mesh.lm
    ti = 0 if which == "base" else 1
    with open(path, "w") as f:
        f.write("# terrain_convert.py: game data derived from the user's disc; scratch only\n")
        f.write("mtllib %s\n" % (os.path.basename(path)[:-4] + ".mtl"))
        for v in mesh.v:
            f.write("v %.3f %.3f %.3f\n" % v)
        for u in uvs:
            f.write("vt %.6f %.6f\n" % (u[0], 1.0 - u[1]))
        hasn = mesh.vn and mesh.vn[0] is not None
        if hasn:
            for n in mesh.vn:
                f.write("vn %.5f %.5f %.5f\n" % n)
        cur = None
        for a, b, c, pi in sorted(mesh.tris, key=lambda t: mesh.patches[t[3]].tex[ti]):
            m = mesh.patches[pi].tex[ti]
            if m != cur:
                f.write("usemtl %s%d\n" % ("img" if ti == 0 else "lp", m))
                cur = m
            if hasn:
                f.write("f %d/%d/%d %d/%d/%d %d/%d/%d\n"
                        % (a + 1, a + 1, a + 1, b + 1, b + 1, b + 1, c + 1, c + 1, c + 1))
            else:
                f.write("f %d/%d %d/%d %d/%d\n" % (a + 1, a + 1, b + 1, b + 1, c + 1, c + 1))
    with open(path[:-4] + ".mtl", "w") as f:
        for m in sorted({p.tex[ti] for p in mesh.patches}):
            name = "%s%d" % ("img" if ti == 0 else "lp", m)
            f.write("newmtl %s\nKd 1 1 1\nmap_Kd tex_%s.png\n" % (name, name))


def sample(tex, u, v, wrap_u=True, wrap_v=True):
    """Bilinear sample of an RGBA level at GS coordinates (texel centres at (i + 0.5) / size)."""
    w, h, px = tex
    x, y = u * w - 0.5, v * h - 0.5
    x0, y0 = math.floor(x), math.floor(y)
    fx, fy = x - x0, y - y0
    out = [0.0, 0.0, 0.0, 0.0]
    for dy, wy in ((0, 1 - fy), (1, fy)):
        yy = y0 + dy
        yy = yy % h if wrap_v else min(max(yy, 0), h - 1)
        for dx, wx in ((0, 1 - fx), (1, fx)):
            xx = x0 + dx
            xx = xx % w if wrap_u else min(max(xx, 0), w - 1)
            k = (yy * w + xx) * 4
            wt = wx * wy
            out[0] += px[k] * wt
            out[1] += px[k + 1] * wt
            out[2] += px[k + 2] * wt
            out[3] += px[k + 3] * wt
    return out


LOD_TINT = {4: (0.55, 0.7, 1.0), 6: (0.6, 1.0, 0.6), 8: (1.0, 0.6, 0.55), 0: (1.0, 0.95, 0.45)}


def render(mesh, textures, size, view, shade="final", gain=1.0, eye=None, look=None, fov=60.0, aspect=0.75,
           cover=None):
    """A z-buffered software rasterizer. view 'top': orthographic, looking down -Z over the mesh bounds; 'persp':
    a pinhole camera at eye looking at look (Z up), clipped at a near plane, perspective-correct attributes.
    @p cover: a bytearray of W * H set to 1 where a triangle drew (the terrain pixels), or None."""
    W, H = size, int(size * (aspect if view == "persp" else 1.0))
    if view == "ps2":
        W, H = 640, 448
    img = bytearray(b"\x40\x48\x58\xff" * (W * H))
    zb = [-1e30] * (W * H)
    if not mesh.tris:
        return W, H, img
    if view == "top":
        xs = [v[0] for v in mesh.v]
        ys = [v[1] for v in mesh.v]
        span = max(max(xs) - min(xs), max(ys) - min(ys)) or 1.0
        sc = W * 0.96 / span
        cx, cy = (max(xs) + min(xs)) / 2, (max(ys) + min(ys)) / 2

        def proj(p):
            return (W / 2 + (p[0] - cx) * sc, H / 2 - (p[1] - cy) * sc, p[2], 1.0)
        near = None
    elif view == "ps2":         # eye is a Ps2Camera: the game's view and projection from a host frame file
        cam, proj, near = eye.to_camera, eye.to_screen, eye.near
    else:
        f = [look[e] - eye[e] for e in range(3)]
        fl = math.sqrt(sum(c * c for c in f))
        f = [c / fl for c in f]
        r = [f[1], -f[0], 0.0]
        rl = math.sqrt(r[0] ** 2 + r[1] ** 2) or 1.0
        r = [c / rl for c in r]
        u = [r[1] * f[2] - r[2] * f[1], r[2] * f[0] - r[0] * f[2], r[0] * f[1] - r[1] * f[0]]
        foc = (W / 2) / math.tan(math.radians(fov) / 2)
        near = 30.0

        def cam(p):
            d = (p[0] - eye[0], p[1] - eye[1], p[2] - eye[2])
            return (d[0] * r[0] + d[1] * r[1] + d[2] * r[2], d[0] * u[0] + d[1] * u[1] + d[2] * u[2],
                    d[0] * f[0] + d[1] * f[1] + d[2] * f[2])

        def proj(c):
            iz = 1.0 / c[2]
            return (W / 2 + c[0] * iz * foc, H / 2 - c[1] * iz * foc, iz, iz)
    for a, b, c, pi in mesh.tris:
        p = mesh.patches[pi]
        attrs = [(mesh.uv[i][0], mesh.uv[i][1], mesh.lm[i][0], mesh.lm[i][1]) for i in (a, b, c)]
        if near is None:
            polys = [[(proj(mesh.v[i]), at) for i, at in zip((a, b, c), attrs)]]
        else:
            cv = [cam(mesh.v[i]) for i in (a, b, c)]
            if all(q[2] < near for q in cv):
                continue
            poly = list(zip(cv, attrs))
            if any(q[2] < near for q in cv):
                out = []
                for k in range(len(poly)):
                    (p0, t0), (p1, t1) = poly[k], poly[(k + 1) % len(poly)]
                    if p0[2] >= near:
                        out.append((p0, t0))
                    if (p0[2] >= near) != (p1[2] >= near):
                        s = (near - p0[2]) / (p1[2] - p0[2])
                        out.append((tuple(p0[e] + (p1[e] - p0[e]) * s for e in range(3)),
                                    tuple(t0[e] + (t1[e] - t0[e]) * s for e in range(4))))
                poly = out
            pp = [(proj(q), t) for q, t in poly]
            polys = [[pp[0], pp[k], pp[k + 1]] for k in range(1, len(pp) - 1)]
        base = textures.get((T_IMAGE, p.tex[0]))
        lmap = textures.get((T_LIGHTPAGE, p.tex[1]))
        wrap_u = not (p.flags & 0x80000)     # CLAMP_1 from flags 0x180000 (emitUniformPatch)
        wrap_v = not (p.flags & 0x100000)
        tint = LOD_TINT.get(mesh.kind[pi], (1, 1, 1)) if shade == "lod" else None
        for tri in polys:
            (s0, t0), (s1, t1), (s2, t2) = tri
            x0, y0, z0, w0_ = s0
            x1, y1, z1, w1_ = s1
            x2, y2, z2, w2_ = s2
            area = (x1 - x0) * (y2 - y0) - (x2 - x0) * (y1 - y0)
            if abs(area) < 1e-9:
                continue
            inv = 1.0 / area
            minx, maxx = max(0, int(min(x0, x1, x2))), min(W - 1, int(max(x0, x1, x2)) + 1)
            miny, maxy = max(0, int(min(y0, y1, y2))), min(H - 1, int(max(y0, y1, y2)) + 1)
            if minx > maxx or miny > maxy:
                continue
            for py in range(miny, maxy + 1):
                fy = py + 0.5
                for px_ in range(minx, maxx + 1):
                    fx = px_ + 0.5
                    b0 = ((x1 - fx) * (y2 - fy) - (x2 - fx) * (y1 - fy)) * inv
                    b1 = ((x2 - fx) * (y0 - fy) - (x0 - fx) * (y2 - fy)) * inv
                    b2 = 1.0 - b0 - b1
                    if b0 < 0 or b1 < 0 or b2 < 0:
                        continue
                    z = b0 * z0 + b1 * z1 + b2 * z2
                    k = py * W + px_
                    if z <= zb[k]:
                        continue
                    zb[k] = z
                    if cover is not None:
                        cover[k] = 1
                    q0, q1, q2 = b0 * w0_, b1 * w1_, b2 * w2_
                    qs = 1.0 / (q0 + q1 + q2)
                    at = [(q0 * t0[e] + q1 * t1[e] + q2 * t2[e]) * qs for e in range(4)]
                    col = [255.0, 255.0, 255.0]
                    if shade in ("final", "base", "lod") and base:
                        col = sample(base, at[0], at[1], wrap_u, wrap_v)[:3]
                    if shade in ("final", "light", "lod") and lmap:
                        lm = sample(lmap, at[2], at[3], False, False)
                        # ALPHA_2 mode 8 (gsPacket_addAlpha): Cv = (Cd - Cs) * As / 128, on the base pass's colour
                        col = [max(0.0, (col[e] - lm[e]) * lm[3] / 128.0) for e in range(3)]
                    if tint:
                        col = [col[e] * tint[e] for e in range(3)]
                    img[k * 4] = min(255, int(col[0] * gain))
                    img[k * 4 + 1] = min(255, int(col[1] * gain))
                    img[k * 4 + 2] = min(255, int(col[2] * gain))
    return W, H, img


# ------------------------------------------------------------------------------------------------ the PS2 camera

def vu0_mul(b, a):
    """b * a for row-vector 4x4 matrices in float32, each row accumulated as the VU0 does (and the host's C):
    ((b.x * a0 + b.y * a1) + b.z * a2) + b.w * a3 (cPS2GraphicsMan computeMatrices' Mat4MulVolatile(d, a, b))."""
    return [[f32(f32(f32(f32(b[i][0] * a[0][j]) + f32(b[i][1] * a[1][j])) + f32(b[i][2] * a[2][j]))
                 + f32(b[i][3] * a[3][j])) for j in range(4)] for i in range(4)]


def ulps(a, b):
    """The distance between float32 values a and b in units in the last place (0: identical)."""
    ia, ib = (struct.unpack("<i", struct.pack("<f", v))[0] for v in (a, b))
    ia, ib = (v if v >= 0 else -0x80000000 - v for v in (ia, ib))
    return abs(ia - ib)


class Ps2Camera:
    """One 3D view of a host frame file (SSX3_FRAME_DIR's frame_NNNNNN.txt, written by host/gfx cPCGraphicsMan): the
    game's view matrix (world -> camera, row vectors) and viewport, the host's matrices, and cPS2GraphicsMan's
    matrices recomputed here from the same inputs by the PS2 formulas (render/particle.cpp SetViewportPerspective,
    computeMatrices) in float32. Only perspective views (every 3D view of the race)."""

    NAMES = ("camera", "net", "screenworld", "guardband", "screenmatrix", "viewproj", "guardview", "clip")

    def __init__(self, path, index=None):
        views, cur, self.tv, counts = {}, None, (0, 1.0, 1.0), {}
        for line in open(path):
            w = line.split()
            if not w:
                continue
            if w[0] == "tv":
                self.tv = (int(w[1]), float(w[2]), float(w[3]))
            elif w[0] == "view":
                cur = {"window": tuple(float(x) for x in w[3:7]), "fov": float(w[8]), "near": float(w[10]),
                       "far": float(w[12]), "zbias": float(w[14]), "ortho": int(w[16])}
                views[int(w[1])] = cur
            elif w[0] in self.NAMES or w[0] == "vectors":
                v = [float(x) for x in w[1:]]
                cur[w[0]] = v if w[0] == "vectors" else [v[4 * i:4 * i + 4] for i in range(4)]
            elif w[0] in ("model", "patch"):
                key = (w[0], int(w[2]))
                counts[key] = counts.get(key, 0) + 1
        if index is None:       # the view most patch records were drawn in
            index = max(views, key=lambda v: (counts.get(("patch", v), 0), counts.get(("model", v), 0)))
        self.index, self.view = index, views[index]
        self.window = self.view["window"]
        self.near = self.view["near"]
        self.ps2 = self.compute()

    def compute(self):
        """SetViewportPerspective's matrices and vectors (PSMZ24 depth), then computeMatrices' products."""
        v = self.view
        x, y, w, h = (f32(c) for c in v["window"])
        fov, zn, zf, zbias = (f32(v[k]) for k in ("fov", "near", "far", "zbias"))
        zscale, zlo, zhi = 16777215.0, -8388467.5, 8388467.5
        mode, xadj, yadj = self.tv
        clamp = 0 <= mode < 3
        aspect = f32(f32(448.0 * f32(1.3333334)) / 640.0)
        sinf, cosf = f32(math.sin(fov)), f32(math.cos(fov))     # fSinCos (the game's own; may differ in the last bit)
        sx = f32(f32(w * 0.5) / f32(sinf / cosf))
        sy = f32(sx * aspect)
        if clamp:
            sx, sy = f32(sx * f32(xadj)), f32(sy * f32(yadj))
        offx, offy = 32768.0 - 640 * 8, 32768.0 - 448 * 8
        za = f32(f32(-zscale * zn) / f32(zf - zn))
        zb = f32(f32(-zf * za) + zbias)
        sm = [[f32(sx * 16.0), 0.0, 0.0, 0.0], [0.0, f32(-sy * 16.0), 0.0, 0.0],
              [f32(f32(f32(w * 0.5) + x) * 16.0) + offx, f32(f32(f32(h * 0.5) + y) * 16.0) + offy, za, 1.0],
              [0.0, 0.0, zb, 0.0]]
        sm = [[f32(c) for c in r] for r in sm]
        clipmin = [f32(f32(x * 16.0) + offx), f32(f32(y * 16.0) + offy), f32(f32(za * zn) + zb), f32(1.0 / zn)]
        clipmax = [f32(f32(f32(x + w) * 16.0) + offx), f32(f32(f32(y + h) * 16.0) + offy), f32(f32(za * zf) + zb),
                   f32(1.0 / zf)]
        aspect2 = f32(aspect * f32(w / h))
        tan = f32(math.tan(fov))
        px = f32(1.0 / tan)
        py = f32(f32(1.0 / tan) * aspect2)
        if clamp:
            px, py = f32(px * f32(xadj)), f32(py * f32(yadj))
        cx = f32(f32(f32(w * 0.5) - 320.0) + x)
        cy = f32(f32(f32(h * 0.5) - 224.0) + y)
        zz = f32(f32(zf + zn) / f32(zf - zn))
        zw = f32(-f32(f32(2.0 * zf) * zn) / f32(zf - zn))
        vp = [[px, 0.0, 0.0, 0.0], [0.0, py, 0.0, 0.0], [0.0, 0.0, zz, 1.0], [0.0, 0.0, zw, 0.0]]
        scale = [f32(w * 0.5), f32(-f32(h * 0.5)), zlo, 0.0]
        offset = [f32(cx + 2047.5), f32(cy + 2047.5), f32(zhi + zbias), 0.0]
        gw, gh = f32(2048.0 - f32(2.0 * abs(cx))), f32(2048.0 - f32(2.0 * abs(cy)))
        gv = [[f32(f32(w / gw) * px), 0.0, 0.0, 0.0], [0.0, f32(f32(h / gh) * py), 0.0, 0.0], [0.0, 0.0, zz, 1.0],
              [0.0, 0.0, zw, 0.0]]
        gscale = [f32(gw * 0.5), f32(-f32(gh * 0.5)), zlo, 0.0]
        cam = [[f32(c) for c in r] for r in v["camera"]]
        net = vu0_mul(cam, vp)
        # the host list's clip space (cPCGraphicsMan::recordView): GS pixels -> (-1..1, 1..-1, 0 near..1 far)
        k = [[0.0] * 4 for _ in range(4)]
        k[0][0] = f32(scale[0] / 320.0)
        k[3][0] = f32(f32(f32(offset[0] - 1728.0) / 320.0) - 1.0)
        k[1][1] = f32(-scale[1] / 224.0)
        k[3][1] = f32(1.0 - f32(f32(offset[1] - 1824.0) / 224.0))
        k[2][2] = f32(-scale[2] / zscale)
        k[3][2] = f32(1.0 - f32(offset[2] / zscale))
        k[3][3] = 1.0
        clip = [[f32(f32(f32(f32(net[i][0] * k[0][j]) + f32(net[i][1] * k[1][j])) + f32(net[i][2] * k[2][j]))
                     + f32(net[i][3] * k[3][j])) for j in range(4)] for i in range(4)]
        return {"camera": cam, "screenmatrix": sm, "viewproj": vp, "guardview": gv, "net": net,
                "screenworld": vu0_mul(cam, sm), "guardband": vu0_mul(cam, gv), "clip": clip,
                "vectors": clipmin + clipmax + scale + offset + gscale + offset[:2] + [f32(zhi + zbias), 0.0],
                "sx": sx, "sy": sy}

    def check(self):
        """[(name, the largest ulp distance host vs formula, where)] over the logged matrices and vectors."""
        out = []
        for name in self.NAMES[1:] + ("vectors",):
            if name not in self.view:
                continue
            a, b = self.view[name], self.ps2[name]
            if name != "vectors":
                a, b = sum(a, []), sum(b, [])
            worst = max(range(len(a)), key=lambda i: ulps(a[i], b[i]))
            out.append((name, ulps(a[worst], b[worst]), worst, a[worst], b[worst]))
        return out

    def to_camera(self, p):
        m = self.view["camera"]
        return tuple(p[0] * m[0][e] + p[1] * m[1][e] + p[2] * m[2][e] + m[3][e] for e in range(3))

    def to_screen(self, c):
        """Camera space -> (x, y) in this tool's pixel convention (pixel i sampled at i + 0.5): the PS2's VU path
        places a vertex at the window centre + 2047.5 (half a pixel up-left of the screen matrix's 2048), and the
        host draws pixel i at i, so both conventions land on the same pixels."""
        x, y, w, h = self.window
        iz = 1.0 / c[2]
        return (x + w / 2 + self.ps2["sx"] * c[0] * iz, y + h / 2 - self.ps2["sy"] * c[1] * iz, iz, iz)


def parse_camera(spec):
    path, _, idx = spec.partition(":") if not os.path.exists(spec) else (spec, "", "")
    return Ps2Camera(path, int(idx) if idx else None)


def frame_records(path, kind):
    """The records of @p kind ('patch' / 'model') in a host frame file: [(view, rid, fields)]."""
    out = []
    for line in open(path):
        w = line.split()
        if w and w[0] == kind:
            out.append((int(w[2]), int(w[4], 16), w))
    return out


def read_png(path):
    """An 8-bit RGBA / RGB PNG (the host's frame dumps, tex_convert's output) -> (w, h, RGBA bytes)."""
    import zlib
    data = open(path, "rb").read()
    pos, idat, w = 8, b"", None
    while pos < len(data):
        n, tag = struct.unpack_from(">I4s", data, pos)
        body = data[pos + 8:pos + 8 + n]
        if tag == b"IHDR":
            w, h, depth, ctype = struct.unpack_from(">IIBB", body)
            if depth != 8 or ctype not in (2, 6):
                raise ValueError("%s: PNG type %d/%d" % (path, depth, ctype))
            bpp = 4 if ctype == 6 else 3
        elif tag == b"IDAT":
            idat += body
        pos += 12 + n
    raw, out, prev = zlib.decompress(idat), bytearray(), bytearray(w * bpp)
    stride = w * bpp
    for r in range(h):
        f, row = raw[r * (stride + 1)], bytearray(raw[r * (stride + 1) + 1:(r + 1) * (stride + 1)])
        for i in range(stride):
            a = row[i - bpp] if i >= bpp else 0
            b, c = prev[i], prev[i - bpp] if i >= bpp else 0
            if f == 1:
                row[i] = (row[i] + a) & 255
            elif f == 2:
                row[i] = (row[i] + b) & 255
            elif f == 3:
                row[i] = (row[i] + (a + b) // 2) & 255
            elif f == 4:
                pa, pb, pc = abs(b - c), abs(a - c), abs(a + b - 2 * c)
                row[i] = (row[i] + (a if pa <= pb and pa <= pc else b if pb <= pc else c)) & 255
        prev = row
        out += row if bpp == 4 else b"".join(bytes(row[i:i + 3]) + b"\xff" for i in range(0, stride, 3))
    return w, h, bytes(out)


# the host's patch wireframe colours (host/gfx/gfxdraw.cpp GfxRecordWireframe): LOD 8, 6, 4, mixed
WIRE_PATCH = {(0xFF, 0x60, 0x50), (0x50, 0xFF, 0x60), (0x60, 0x80, 0xFF), (0xFF, 0x60, 0xFF)}


def patch_outline(p, camera, segments=8):
    """Pixels of patch @p p's four edge curves (s or t = 0 / 1), projected by @p camera and stepped like the host's
    software lines (pixel i at i); the near side only."""
    px = set()
    for c in range(4):
        pts = []
        for k in range(segments + 1):
            u = k / segments
            s, t = ((0.0, 1.0)[c], u) if c < 2 else (u, (0.0, 1.0)[c - 2])
            q = p.point((s * s * s, s * s, s, 1.0), (t * t * t, t * t, t, 1.0))
            pts.append(camera.to_camera(q))
        for a, b in zip(pts, pts[1:]):
            if a[2] < camera.near or b[2] < camera.near:
                continue
            (x0, y0, _, _), (x1, y1, _, _) = camera.to_screen(a), camera.to_screen(b)
            x0, y0, x1, y1 = x0 - 0.5, y0 - 0.5, x1 - 0.5, y1 - 0.5
            n = int(math.ceil(max(abs(x1 - x0), abs(y1 - y0))))
            if n > 4000:
                continue
            for i in range(n + 1):
                f = i / n if n else 0.0
                px.add((int(math.floor(x0 + (x1 - x0) * f + 0.5)), int(math.floor(y0 + (y1 - y0) * f + 0.5))))
    return px


def compare_outline(host_png, pats, camera, out_path=None, base=None):
    """The host's patch wireframe pixels vs this tool's patch edges from the same camera: the share of host pixels
    within 1 pixel of an extractor edge (and the reverse, over the extractor's pixels on screen). Writes an overlay:
    the extractor render (or black), extractor edges in white, the host's patch lines in their colours."""
    W, H, host = read_png(host_png)
    mine = set()
    for p in pats:
        mine |= patch_outline(p, camera)
    hostpx = {(i % W, i // W) for i in range(W * H) if tuple(host[4 * i:4 * i + 3]) in WIRE_PATCH}
    near = lambda q, s: any((q[0] + dx, q[1] + dy) in s for dx in (-1, 0, 1) for dy in (-1, 0, 1))
    hit = sum(1 for q in hostpx if near(q, mine))
    onscreen = {q for q in mine if 0 <= q[0] < W and 0 <= q[1] < H}
    back = sum(1 for q in onscreen if near(q, hostpx))
    if out_path:
        img = bytearray(base if base else b"\x00\x00\x00\xff" * (W * H))
        for x, y in onscreen:
            img[4 * (y * W + x):4 * (y * W + x) + 3] = b"\xff\xff\xff"
        for x, y in hostpx:
            k = 4 * (y * W + x)
            img[k:k + 3] = host[k:k + 3]
        tc.write_png(out_path, W, H, bytes(img))
    return len(hostpx), hit, len(onscreen), back


def compare_fill(host_png, img, cover, out_path=None, tol=(8, 16, 32)):
    """The host's filled terrain (a frame dump without SSX3_GFX_BOXES) vs this tool's render @p img of the same
    camera, over the pixels this tool's patches cover (@p cover): per-pixel max |difference| over R, G, B. Returns
    (pixels, mean, median, p95, max, [share within each tolerance], host pixels there still at the clear colour).
    Writes a difference image: |diff| x 4 on the covered pixels, black elsewhere."""
    W, H, host = read_png(host_png)
    diffs, out = [], bytearray(b"\x00\x00\x00\xff" * (W * H))
    clear = tuple(host[0:3])            # the top-left pixel: the frame's clear colour unless drawn over
    unfilled = 0
    for k in range(W * H):
        if not cover[k]:
            continue
        h, e = host[4 * k:4 * k + 3], img[4 * k:4 * k + 3]
        d = max(abs(h[c] - e[c]) for c in range(3))
        diffs.append(d)
        unfilled += tuple(h) == clear and d > tol[-1]
        out[4 * k:4 * k + 3] = bytes(min(255, abs(h[c] - e[c]) * 4) for c in range(3))
    if out_path:
        tc.write_png(out_path, W, H, bytes(out))
    if not diffs:
        return 0, 0.0, 0, 0, 0, [0.0] * len(tol), 0
    srt = sorted(diffs)
    n = len(srt)
    return (n, sum(srt) / n, srt[n // 2], srt[min(n - 1, int(n * 0.95))], srt[-1],
            [sum(1 for d in srt if d <= t) / n for t in tol], unfilled)


def cmd_camera(args, world, names):
    """Checks a host frame file's matrices against the PS2 formulas (no disc needed)."""
    cam = parse_camera(args.camera)
    v = cam.view
    print("view %d: window %s fov %g near %g far %g zbias %g; tv %s" % (cam.index, v["window"], v["fov"], v["near"],
                                                                        v["far"], v["zbias"], cam.tv))
    for name, u, where, a, b in cam.check():
        print("  %-12s max %d ulp (element %d: host %.9g, formula %.9g)" % (name, u, where, a, b))


# ------------------------------------------------------------------------------------------------ commands

def parse_vec(s):
    return tuple(float(x) for x in s.split(","))


def select(args, world, names):
    pats = all_patches(world)
    if args.section:
        want = set()
        for s in args.section.split(","):
            if s.isdigit():
                want.add(int(s))
            else:
                want |= {i for i, n in names.items() if n.lower() == s.lower()}
        return [p for p in pats if p.section in want]
    if args.around:
        x, y, z, rad = parse_vec(args.around)
        return [p for p in pats if math.dist((x, y, z), p.sphere[:3]) <= rad + p.sphere[3]]
    return pats


def centre_of(pats):
    lo = [min(p.bmin[e] for p in pats) for e in range(3)]
    hi = [max(p.bmax[e] for p in pats) for e in range(3)]
    return tuple((lo[e] + hi[e]) / 2 for e in range(3)), lo, hi


def cmd_list(args, world, names):
    pats = all_patches(world)
    by = {}
    for p in pats:
        by.setdefault(p.section, []).append(p)
    print("%d patches in %d sections" % (len(pats), len(by)))
    for s in sorted(by):
        c, lo, hi = centre_of(by[s])
        print("%3d %-8s %5d  x %8.0f..%8.0f  y %8.0f..%8.0f  z %8.0f..%8.0f" %
              (s, names.get(s, "?"), len(by[s]), lo[0], hi[0], lo[1], hi[1], lo[2], hi[2]))


def cmd_survey(args, world, names):
    from collections import Counter
    pats = all_patches(world)
    lay, fl, st, sf, t2, ext = Counter(), Counter(), Counter(), Counter(), Counter(), [1e30, -1e30, 1e30, -1e30]
    wmax = 0.0
    for p in pats:
        lay[tuple(p.layers())] += 1
        for b in range(9, 32):
            if p.flags & (1 << b):
                fl[1 << b] += 1
        st[p.stype] += 1
        sf[p.sflags] += 1
        t2[p.tex[2] >= 0] += 1
        for u, v in p.uv:
            ext = [min(ext[0], u), max(ext[1], u), min(ext[2], v), max(ext[3], v)]
        wmax = max(wmax, max(abs(c[3] - 1.0) for a in p.coef for c in a))
        # corners are the patch's evaluated corners: (s, t) = (0,0), (0,1), (1,0), (1,1)
        for q, (s, t) in zip(p.corners, ((0, 0), (0, 1), (1, 0), (1, 1))):
            e = p.point((s, s, s, 1.0), (t, t, t, 1.0))
            if math.dist(e, q) > 0.5:
                print("corner mismatch %#x" % p.rid)
                break
    print("patches", len(pats))
    print("layer types (3 bits each):", lay.most_common(8))
    print("flag bits >= 0x200:", sorted(("%#x" % k, v) for k, v in fl.items()))
    print("surface types:", st.most_common(12))
    print("surface flags:", sf.most_common(8))
    print("shine texture set:", dict(t2))
    print("corner UV range u %.2f..%.2f v %.2f..%.2f; max |coef.w - 1| %.3g" % (*ext, wmax))


def build(args, pats, eye):
    mode = "auto" if args.lod == "auto" else int(args.lod)
    m = TMesh()
    for p in pats:
        m.add(p, mode, eye, args.near, args.far, args.normals)
    return m


def cmd_draw(args, world, names):
    camera = parse_camera(args.camera) if args.camera else None
    if camera:
        path = args.camera if os.path.exists(args.camera) else args.camera.rpartition(":")[0]
        rids = {rid for view, rid, _ in frame_records(path, "patch") if view == camera.index}
        pats = [p for p in all_patches(world) if p.rid in rids]
        print("camera: view %d of %s; %d of the frame's %d patches found on the disc" %
              (camera.index, path, len(pats), len(rids)))
        for name, u, where, a, b in camera.check():
            print("  %-12s host vs PS2 formula: max %d ulp" % (name, u))
        args.views = "ps2"
    else:
        pats = select(args, world, names)
    if not pats:
        sys.exit("no patches selected")
    c, lo, hi = centre_of(pats)
    eye = parse_vec(args.eye) if args.eye else (c[0], c[1], hi[2] + 2000.0)
    if camera:
        eye = camera
    look = parse_vec(args.look) if args.look else c
    m = build(args, pats, eye)
    from collections import Counter
    kinds = Counter(m.kind)
    print("%d patches, %d vertices, %d triangles; grids %s" %
          (len(pats), len(m.v), len(m.tris), {("mixed" if k == 0 else "%dx%d" % (k, k)): v for k, v in kinds.items()}))
    os.makedirs(args.out, exist_ok=True)
    label = args.label or ("sec_" + args.section.replace(",", "_") if args.section else "around")
    if not args.no_obj:
        write_obj(os.path.join(args.out, label + ".obj"), m, args.uv)
    if not args.no_png:
        tex = load_textures(world, m, args.shade)
        if not args.no_obj:
            for (t, i), (w, h, px) in tex.items():
                if (t == T_IMAGE) == (args.uv == "base"):
                    tc.write_png(os.path.join(args.out, "tex_%s%d.png" % ("img" if t == T_IMAGE else "lp", i)), w, h,
                                 bytes(px[k] if k % 4 != 3 else 255 for k in range(len(px))))
        for v in args.views.split(","):
            cover = bytearray(640 * 448) if camera and args.fill else None
            W, H, img = render(m, tex, args.size, v, args.shade, args.gain, eye, look, args.fov, cover=cover)
            path = os.path.join(args.out, "%s_%s_%s.png" % (label, v, args.shade))
            tc.write_png(path, W, H, bytes(img))
            print("wrote", path)
            if camera and args.overlay and args.fill:
                over = os.path.join(args.out, "%s_diff.png" % label)
                n, mean, med, p95, top, within, unfilled = compare_fill(args.overlay, img, cover, over)
                print("filled terrain: %d pixels this tool covers; host vs this tool max |dR, dG, dB|: mean %.2f,"
                      " median %d, 95%% %d, max %d; within 8 / 16 / 32: %s; %d still the clear colour; wrote %s" %
                      (n, mean, med, p95, top, " / ".join("%.2f%%" % (100 * w) for w in within), unfilled, over))
            elif camera and args.overlay:
                over = os.path.join(args.out, "%s_overlay.png" % label)
                n, hit, mine, back = compare_outline(args.overlay, pats, camera, over, img)
                print("host patch lines: %d pixels, %.1f%% within 1 px of this tool's patch edges; this tool's edges:"
                      " %d pixels on screen, %.1f%% within 1 px of a host line; wrote %s" %
                      (n, 100.0 * hit / max(n, 1), mine, 100.0 * back / max(mine, 1), over))


def cmd_seams(args, world, names):
    """Where two patches meet, their boundary vertices must coincide. Counts the boundary vertices (edges used by
    one triangle) that lie on another patch's boundary edge between its ends (T-junctions: the crack the mixed
    patches exist to avoid) and those within 20 cm of one without touching it (gaps in the data)."""
    pats = select(args, world, names)
    c, lo, hi = centre_of(pats)
    eye = parse_vec(args.eye) if args.eye else (c[0], c[1], hi[2] + 2000.0)
    m = build(args, pats, eye)
    key = lambda i: tuple(round(x * 4) for x in m.v[i])    # noqa: E731  (0.25 cm)
    cnt, own = {}, {}
    for a, b, c_, pi in m.tris:
        for e in ((a, b), (b, c_), (c_, a)):
            k = tuple(sorted((key(e[0]), key(e[1]))))
            cnt[k] = cnt.get(k, 0) + 1
            own[k] = pi
    bnd = [k for k, n in cnt.items() if n == 1]
    cell = 400.0
    grid = {}
    for k in bnd:
        p0, p1 = [tuple(x / 4.0 for x in v) for v in k]
        for gx in range(int(math.floor(min(p0[0], p1[0]) / cell)), int(math.floor(max(p0[0], p1[0]) / cell)) + 1):
            for gy in range(int(math.floor(min(p0[1], p1[1]) / cell)), int(math.floor(max(p0[1], p1[1]) / cell)) + 1):
                grid.setdefault((gx, gy), []).append(k)
    verts = {}
    for k in bnd:
        for v in k:
            verts.setdefault(v, own[k])
    tj = gap = 0
    worst = 0.0
    for v, pi in verts.items():
        q = tuple(x / 4.0 for x in v)
        best = None
        for k in grid.get((int(math.floor(q[0] / cell)), int(math.floor(q[1] / cell))), ()):
            if own[k] == pi or v in k:
                continue
            p0, p1 = [tuple(x / 4.0 for x in w) for w in k]
            d = [p1[e] - p0[e] for e in range(3)]
            dd = sum(x * x for x in d) or 1e-9
            t = sum((q[e] - p0[e]) * d[e] for e in range(3)) / dd
            if t <= 0.02 or t >= 0.98:
                continue
            dist = math.dist(q, [p0[e] + d[e] * t for e in range(3)])
            best = dist if best is None else min(best, dist)
        if best is not None:
            if best < 1.0:
                tj += 1
            elif best < 20.0:
                gap += 1
                worst = max(worst, best)
    from collections import Counter
    print("%d patches, %d triangles, %d boundary edges, %d boundary vertices: %d T-junctions (< 1 cm from another "
          "patch's edge), %d near misses (1-20 cm, worst %.1f cm); grids %s"
          % (len(pats), len(m.tris), len(bnd), len(verts), tj, gap, worst, dict(Counter(m.kind))))


# ------------------------------------------------------------------------------------------------ self-test

def synth_patch(origin=(0.0, 0.0, 0.0), size=1000.0, bump=0.0, lm=(0.25, 0.5, 0.125, 0.125)):
    """A patch over [origin, origin + size]^2 in x, y with P(s, t) = origin + (size t, size s, bump s t (1-s)(1-t)),
    written in the record's power basis (coef[a][k] multiplies t^(3-a) s^(3-k))."""
    coef = [[[0.0, 0.0, 0.0, 1.0] for _ in range(4)] for _ in range(4)]
    coef[3][3][:3] = list(origin)            # constant
    coef[2][3][0] = size                     # t
    coef[3][2][1] = size                     # s
    # bump * s t (1 - s)(1 - t) = bump * (st - s^2 t - s t^2 + s^2 t^2)
    coef[2][2][2] += bump                    # t s
    coef[2][1][2] -= bump                    # t s^2
    coef[1][2][2] -= bump                    # t^2 s
    coef[1][1][2] += bump                    # t^2 s^2
    rec = bytearray(REC_SIZE)
    struct.pack_into("<hHI", rec, 8, 3, 0x41, LAYER_BASE | LAYER_LIGHTMAP << 3)
    struct.pack_into("<4f", rec, 0x10, *lm)
    struct.pack_into("<8f", rec, 0x20, 0.0, 0.0, 1.0, 0.0, 0.0, 1.0, 1.0, 1.0)
    for a in range(4):
        for k in range(4):
            struct.pack_into("<4f", rec, 0x40 + a * 0x40 + k * 0x10, *coef[a][k])
    p0 = Patch(bytes(rec), 0x101)
    for ci, (s, t) in enumerate(((0, 0), (0, 1), (1, 0), (1, 1))):
        struct.pack_into("<3f", rec, 0x170 + 12 * ci, *p0.point((s, s, s, 1.0), (t, t, t, 1.0)))
    struct.pack_into("<3h", rec, 0x1A0, 7, 3, -1)
    return Patch(bytes(rec), 0x101)


def tri_area(m):
    tot = 0.0
    for a, b, c, _ in m.tris:
        p, q, r = m.v[a], m.v[b], m.v[c]
        tot += abs((q[0] - p[0]) * (r[1] - p[1]) - (r[0] - p[0]) * (q[1] - p[1])) / 2
    return tot


def selftest():
    ok = True

    def check(cond, msg):
        nonlocal ok
        if not cond:
            ok = False
            print("FAIL", msg)
    b4 = basis_table(4)
    check(b4[1][2] == f32(0.33333334) and b4[3][3] == 1.0 and abs(b4[3][0] - 1.0) < 1e-6, "basis 4x4")
    p = synth_patch(bump=400.0)
    # corners and grid placement: row i = s, column j = t
    g = grid_positions(p, 4)
    check(math.dist(g[0], p.corners[0]) < 1e-3 and math.dist(g[3], p.corners[1]) < 1e-3 and
          math.dist(g[12], p.corners[2]) < 1e-3 and math.dist(g[15], p.corners[3]) < 1e-3, "corners at grid ends")
    check(abs(g[1][0] - 1000.0 / 3) < 0.05 and abs(g[4][1] - 1000.0 / 3) < 0.05, "t along columns, s along rows")
    mid = p.point((0.125, 0.25, 0.5, 1.0), (0.125, 0.25, 0.5, 1.0))
    check(abs(mid[2] - 400.0 / 16) < 1e-3, "power-basis evaluation")
    uv = grid_uvs(p, 4)
    check(uv[0] == (0.0, 0.0) and math.dist(uv[3], (1.0, 0.0)) < 1e-6 and math.dist(uv[12], (0.0, 1.0)) < 1e-6,
          "corner UV order")
    lm = grid_lmuvs(p, 4)
    check(math.dist(lm[3], (0.25, 0.625)) < 1e-6 and math.dist(lm[12], (0.375, 0.5)) < 1e-6, "lightmap UV axes")
    nrm = grid_normals(synth_patch(), 4)
    check(all(abs(n[2] - (-1.0)) < 1e-6 or abs(n[2] - 1.0) < 1e-6 for n in nrm), "flat normals")
    # topology: uniform and every mixed combination covers the flat square exactly once (area), with the expected
    # triangle counts (uniform 2 (n-1)^2; mixed 50 interior + sum over edges of (6 + L - 2))
    flat = synth_patch()
    for n in (4, 6, 8):
        m = TMesh()
        m.add(flat, n)
        check(len(m.tris) == 2 * (n - 1) ** 2 and abs(tri_area(m) - 1e6) < 1.0, "uniform %d" % n)
    for l0 in (4, 6, 8):
        for l1 in (4, 6, 8):
            for l2 in (4, 6, 8):
                for l3 in (4, 6, 8):
                    lods = (l0, l1, l2, l3)
                    pos, uvs, lms = mixed_grid(flat, lods)
                    m = TMesh()
                    m.patches.append(flat)
                    m.kind.append(0)
                    m.v, m.uv, m.lm = pos, uvs, lms
                    for s in mixed_strips(lods):
                        for a, b, c in strip_tris(s):
                            m.tris.append((a, b, c, 0))
                    want = 50 + sum(4 + L for L in lods)
                    check(len(m.tris) == want and abs(tri_area(m) - 1e6) < 1.0,
                          "mixed %s: %d tris (want %d), area %.1f" % (lods, len(m.tris), want, tri_area(m)))
                    # each edge's used vertices are exactly the L-point tessellation of that edge
                    used = {i for t in m.tris for i in t[:3]}
                    for li, edge, _ in MIXED_EDGES:
                        L = lods[li]
                        # (the far corner is drawn by the next edge's strip; point L - 1 sits on it)
                        on = {tuple(round(x, 2) for x in pos[edge(k)[0] * 8 + edge(k)[1]])
                              for k in range(8) if edge(k)[0] * 8 + edge(k)[1] in used}
                        check(len(on) == L, "mixed %s edge %d: %d points" % (lods, li, len(on)))
                    # UVs stay the patch's bilinear UVs at the vertices' parameters (flat patch: uv = (x, y) / 1000)
                    for i in used:
                        check(math.dist((pos[i][0] / 1000.0, pos[i][1] / 1000.0), uvs[i]) < 1e-5,
                              "mixed %s uv %d" % (lods, i))
    # a uniform 4x4 neighbour and a mixed patch whose shared edge is at LOD 4 meet at the same points
    a = synth_patch(bump=300.0)
    pos, _, _ = mixed_grid(a, (4, 8, 8, 8))
    g4 = grid_positions(a, 4)
    check(all(math.dist(pos[k], g4[k]) < 1e-3 for k in range(4)), "mixed edge = uniform 4x4 edge")
    # LOD selection
    e = edge_lods(flat, (0.0, 0.0, 10.0))
    check(e == [8, 8, 8, 8], "near LOD")
    e = edge_lods(flat, (0.0, 0.0, 1e6))
    check(e == [4, 4, 4, 4], "far LOD")
    # strips: alternate winding gives a consistent orientation
    m = TMesh()
    m.add(flat, 4)
    sgn = {((m.v[b][0] - m.v[a][0]) * (m.v[c][1] - m.v[a][1]) - (m.v[c][0] - m.v[a][0]) * (m.v[b][1] - m.v[a][1])) > 0
           for a, b, c, _ in m.tris}
    check(len(sgn) == 1, "consistent winding")
    # GS blend of the lightmap pass
    w, h = 2, 2
    base = (w, h, bytes([200, 100, 50, 128] * 4))
    lmap = (w, h, bytes([50, 50, 50, 64] * 4))
    m = TMesh()
    m.add(flat, 4)
    _, _, img = render(m, {(T_IMAGE, 7): base, (T_LIGHTPAGE, 3): lmap}, 16, "top", "final")
    check(tuple(img[(8 * 16 + 8) * 4:(8 * 16 + 8) * 4 + 3]) == (75, 25, 0), "lightmap blend %s" %
          (tuple(img[(8 * 16 + 8) * 4:(8 * 16 + 8) * 4 + 3]),))
    print("selftest", "ok" if ok else "FAILED")
    return ok


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--disc")
    ap.add_argument("--iso")
    ap.add_argument("--selftest", action="store_true")
    ap.add_argument("cmd", nargs="?", choices=("list", "survey", "draw", "seams", "camera"))
    ap.add_argument("--section")
    ap.add_argument("--around")
    ap.add_argument("-o", "--out", default="terrain_out")
    ap.add_argument("--label")
    ap.add_argument("--lod", default="8")
    ap.add_argument("--eye")
    ap.add_argument("--look")
    ap.add_argument("--lod-near", dest="near", type=float, default=3000.0)
    ap.add_argument("--lod-far", dest="far", type=float, default=15000.0)
    ap.add_argument("--views", default="top,persp")
    ap.add_argument("--size", type=int, default=640)
    ap.add_argument("--fov", type=float, default=60.0)
    ap.add_argument("--shade", default="final", choices=("final", "base", "light", "lod"))
    ap.add_argument("--gain", type=float, default=1.0)
    ap.add_argument("--uv", default="base", choices=("base", "lm"))
    ap.add_argument("--normals", action="store_true")
    ap.add_argument("--no-obj", action="store_true")
    ap.add_argument("--no-png", action="store_true")
    ap.add_argument("--camera", help="FRAME.txt[:VIEW]: a host frame file (SSX3_FRAME_DIR): 'camera' checks its "
                    "matrices against the PS2 formulas; 'draw' renders that frame's patches from its camera")
    ap.add_argument("--overlay", help="draw --camera: the host's frame dump (SSX3_GFX_BOXES=1) to compare with")
    ap.add_argument("--fill", action="store_true", help="draw --camera --overlay: the dump has the filled terrain "
                    "(no SSX3_GFX_BOXES): score its pixels against this tool's render instead of the patch lines")
    args = ap.parse_args()
    if args.selftest:
        sys.exit(0 if selftest() else 1)
    if args.cmd == "camera" and args.camera:
        sys.exit(cmd_camera(args, None, None))
    if not args.cmd or not (args.disc or args.iso):
        ap.error("need --disc or --iso and a command")
    disc = mc.Disc(root=args.disc, iso=args.iso)
    world = mc.World(disc)
    names = section_names(disc)
    random.seed(1)
    {"list": cmd_list, "survey": cmd_survey, "draw": cmd_draw, "seams": cmd_seams}[args.cmd](args, world, names)


if __name__ == "__main__":
    main()
