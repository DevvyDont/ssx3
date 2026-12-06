"""SSX Tricky's waving flags (Flag, node 13) and jumbotron screens (Movie, node 23) -> the Track IR's screens chunk
(IR schema 1.19; notes/tracks/IR.md 29, TRICKY.md 26). Render only.

Sources, all on the user's disc, read only, at convert time: the SSF's effect records, the PBD's models, instances and
mesh packets, DATA/VIDEO/J<course>.SSS. Nothing of them is in the source.

What Tricky does (SLUS_203.26, read only; described, not transcribed; TRICKY.md 26):
- **Flag** (node 13, set-up 0x144938, update 0x144e48 -> 0x144ec8, draw 0x145258). The record: +12 an int (which end
  holds still), +16 the wave's rate in cycles a second, +20 its amplitude (-1: random), +24 a lifetime in seconds (0:
  none). The set-up reads the first four vertices of the model's first mesh packet (object 0, LOD 0, mesh 0: the
  renderer's 0x1e2948 reads the texture coordinates at +144, the normals at +208, the positions at +256, x 1/32767 and
  1 / 4096), scales their x by 0.004, and builds an 8 x 2 grid: row A from vertex 0 to 1, row B from 2 to 3, column i
  at i / 7, the texture coordinates likewise. The draw scale is (max(scale.x, 1) x 250, scale.y, scale.z) of the
  model's scale, and the amplitude is divided by its x. Each frame the phase grows by rate / 60 (wrapping at 1) and
  column i moves along x by amplitude x i / 8 x sin(i / 8 x 2 pi - phase x 2 pi), column 0 still (record +12 = 0) or
  the order reversed (column 7 still). The grid is drawn with normals (1, 0, 0) through the instance's light matrix,
  the object's matrix with its rows scaled by the draw scale, in place of the model.
- **Movie** (node 23, init 0x148b28, draw 0x148d28). The course's stream `data/video/j<course>.sss` is opened once on
  the movie manager (128 x 64, looping, 15 frames a second, shared by every screen of the course). Each game frame the
  manager (0x1ffa88) takes the next 4,152-byte SSSF chunk every 60 / 15 = 4 frames and decodes it (0x1ff928 ->
  0x2c2318: EA shape type 0x60, DXT1, into a 16-bit texture by 0x2c27c8: below), looping at the end. The draw gives
  the model the stream's material block, whose four entries are one material with the video texture: every mesh of
  the screen's model shows the video.
- **The DXT1 rule** (0x2c27c8, per 4 x 4 block): colours c0, c1 (RGB565); when c1 < c0 (unsigned) c2 = (5 c0 + 3 c1)
  / 8 and c3 = (3 c0 + 5 c1) / 8 per field (truncated, in place), else c2 = (c0 + c1) / 2 and c3 = 0; a zero c0 or
  c1 becomes 1; then each colour other than 0 becomes the PS2's 16-bit RGBA5551 (B << 10 | G5 << 5 | R | 0x8000),
  0 stays 0 (transparent). The rows' indices are the block's bytes 4..7, two bits a pixel from the low end.
"""
import math
import struct

import pbd
import ssf

N_FLAG, N_MOVIE = 13, 23
R_NODE = 0
SLOT_START = 0
GRID = 8                            # the grid's columns (0x144938's loop); two rows
POS_K = struct.unpack("<f", struct.pack("<I", 0x38000100))[0]       # 0x1e2948's x 1/32767
UV_K = 1.0 / 4096.0
X_SQUEEZE = struct.unpack("<f", struct.pack("<I", 0x3B83126F))[0]   # 0.004
SEVENTH = struct.unpack("<f", struct.pack("<I", 0x3E124925))[0]     # 1/7
SIXTIETH = struct.unpack("<f", struct.pack("<I", 0x3C888889))[0]    # 1/60
SSS_CHUNK, SSS_HEAD, SSS_W, SSS_H = 4152, 24, 128, 64
SHAPE_DXT1 = 0x60
VIDEO_RATE = 15                     # 0x148b28's frames a second; the manager steps every 60 / 15 frames
MOVIE_MATERIALS = 4                 # the stream's material block holds four entries (0x1ff6f0)
NAMES = ("gari", "snow", "elysium", "mesa", "merquer", "aloha", "pipe", "megaple", "alaska")   # 0x36c3d8's rows


class ScreensError(ValueError):
    pass


def f32(x):
    return struct.unpack("<f", struct.pack("<f", x))[0]


def _hex(x):
    return struct.pack(">f", f32(x)).hex()


def _node(s, e, kind):
    """Effect @p e's first node record of type @p kind at time 0 on its own instance (no wait before it), or None."""
    for r in s["effects"][e] if 0 <= e < len(s["effects"]) else []:
        typ = struct.unpack_from("<i", r, 0)[0]
        if typ == 4:                # a wait: the node would start later
            return None
        if typ == R_NODE and len(r) >= 12 and struct.unpack_from("<i", r, 8)[0] == kind:
            return r
    return None


def first_quad(data, md, m):
    """The four vertices 0x1e2948 reads: object 0, LOD 0, mesh 0's packet (its pointer, 16 bytes into the file's chain)
    at +144 (UV, 2 x i16), +208 (normals), +256 (positions, 3 x i16) -> ([pos ints], [uv ints]) or None. They are the
    first batch's first four vertices (mesh.decode)."""
    if not m["objects"] or not m["objects"][0]["lods"][0]:
        return None
    lod = m["lods"].get(m["table"] + m["objects"][0]["lods"][0])
    if not lod or not lod["meshes"]:
        return None
    o = md + lod["meshes"][0]["offset"] + 16          # the runtime's packet pointer: past the chain's first tag
    if o + 256 + 24 > len(data):
        return None
    pos = [struct.unpack_from("<3h", data, o + 256 + 6 * k) for k in range(4)]
    uv = [struct.unpack_from("<2h", data, o + 144 + 4 * k) for k in range(4)]
    return pos, uv


def flag(rec, m, quad, ins, bake):
    """One Flag: Tricky's set-up in f32 (0x144938): the grid's rows A / B (node space), their texture coordinates, the
    draw matrix (the instance's rows x the draw scale), the amplitude and rate (None: Tricky's random pick), the still
    end, the lifetime in frames, the colour (RGBA, the host's 5-bit form)."""
    end, hz, amp, life = struct.unpack_from("<ifff", rec, 12)
    pos, uv = quad
    p = [[f32(c * POS_K) for c in v] for v in pos]
    for v in p:
        v[0] = f32(v[0] * X_SQUEEZE)
    t = [[f32(c * UV_K) for c in v] for v in uv]
    sx, sy, sz = (f32(x) for x in m["scale"])
    dx = f32(f32(max(sx, 1.0)) * 250.0)
    rows, uvs = [], []
    for a, b in ((0, 1), (2, 3)):
        rows.append([[f32(p[a][c] + f32(f32(f32(p[b][c] - p[a][c]) * i) * SEVENTH)) for c in range(3)]
                     for i in range(GRID)])
        uvs.append([[f32(t[a][c] + f32(f32(f32(t[b][c] - t[a][c]) * i) * SEVENTH)) for c in range(2)]
                    for i in range(GRID)])
    rate = f32(f32(hz) * SIXTIETH)
    mat = list(ins["matrix"])
    for c in range(4):
        mat[c], mat[4 + c], mat[8 + c] = f32(mat[c] * dx), f32(mat[4 + c] * sy), f32(mat[8 + c] * sz)
    rgba = bytes((x >> 3) << 3 for x in bake[:3]) + bytes([0x80 if bake[3] >= 0x40 else 0])
    return {"end": 1 if end else 0, "rate": None if rate == -1.0 else _hex(rate),
            "amp": None if amp == -1.0 else _hex(f32(amp) / dx), "draw_x": _hex(dx),
            "life": int(f32(f32(life) * 60.0)) if life > 0 else 0,
            "rows": [[_hex(c) for v in r for c in v] for r in rows],
            "uvs": [[_hex(c) for v in r for c in v] for r in uvs],
            "matrix": [_hex(x) for x in mat], "rgba": rgba.hex()}


def dxt1(block):
    """One 8-byte DXT1 block -> 16 PS2 RGBA5551 pixels (row-major) by 0x2c27c8's rule."""
    c0, c1 = struct.unpack_from("<2H", block, 0)
    f = lambda c: (c & 0xF800, c & 0x7E0, c & 0x1F)
    if c1 < c0:
        a, b = f(c0), f(c1)
        c2 = ((5 * a[0] + 3 * b[0]) >> 3) & 0xF800 | ((5 * a[1] + 3 * b[1]) >> 3) & 0x7E0 | \
            ((5 * a[2] + 3 * b[2]) >> 3) & 0x1F
        c3 = ((3 * a[0] + 5 * b[0]) >> 3) & 0xF800 | ((3 * a[1] + 5 * b[1]) >> 3) & 0x7E0 | \
            ((3 * a[2] + 5 * b[2]) >> 3) & 0x1F
    else:
        a, b = f(c0), f(c1)
        c2 = ((a[0] + b[0]) >> 1) & 0xF800 | ((a[1] + b[1]) >> 1) & 0x7E0 | ((a[2] + b[2]) >> 1)
        c3 = 0
    pal = [c0 or 1, c1 or 1, c2, c3]
    pal = [((c & 0x1F) << 10 | (c >> 1) & 0x3E0 | c >> 11 | 0x8000) if c else 0 for c in pal]
    return [pal[(block[4 + y] >> (2 * x)) & 3] for y in range(4) for x in range(4)]


def video(raw, name):
    """A .SSS stream -> its frames as PS2 RGBA5551 (128 x 64, row-major, little-endian u16), checked chunk by chunk."""
    if len(raw) % SSS_CHUNK:
        raise ScreensError("%s: %d bytes is not a whole number of %d-byte chunks" % (name, len(raw), SSS_CHUNK))
    out = bytearray()
    for o in range(0, len(raw), SSS_CHUNK):
        magic, size, typ, w, h = struct.unpack_from("<4sIB3xHH", raw, o)
        if magic != b"SSSF" or size != SSS_CHUNK or typ != SHAPE_DXT1 or (w, h) != (SSS_W, SSS_H):
            raise ScreensError("%s: chunk %d is not a 128 x 64 DXT1 frame" % (name, o // SSS_CHUNK))
        px = [0] * (SSS_W * SSS_H)
        b = o + SSS_HEAD
        for by in range(SSS_H // 4):
            for bx in range(SSS_W // 4):
                for k, c in enumerate(dxt1(raw[b:b + 8])):
                    px[(4 * by + k // 4) * SSS_W + 4 * bx + k % 4] = c
                b += 8
        out += struct.pack("<%dH" % len(px), *px)
    return bytes(out)


def build(world, up, s, data, pinst, ir_id, names, bake, unsupported, prov):
    """The screens chunk (screens.json's object, screens.bin's bytes: the video's frames) or (None, None). @p ir_id:
    Tricky instance -> its IR instance id or None; @p bake(ins, normals) -> per-vertex RGBA (world_objects._bake)."""
    h = pbd.header(data)
    models = pbd.models(data, h)[0]
    md = h["offsets"]["mesh_data"]
    flags, movies, lost = [], [], {}
    for n in range(len(s["instances"])):
        rec = s["records"][s["instances"][n]]
        k = rec[7]
        e = s["slots"][k][SLOT_START] if k != 0xFFFF and k < len(s["slots"]) and s["slots"][k] else -1
        fr, mv = _node(s, e, N_FLAG), _node(s, e, N_MOVIE)
        if fr is None and mv is None:
            continue
        iid, ins = ir_id(n), pinst[n]
        sid = "tricky:%s.PBD:instance:%d" % (up, n)
        if iid is None:
            lost["on an instance the IR leaves out"] = lost.get("on an instance the IR leaves out", 0) + 1
            continue
        m = models[ins["model"]] if 0 <= ins["model"] < len(models) else None
        if fr is not None:
            quad = first_quad(data, md, m) if m and len(fr) >= 28 else None
            if quad is None:
                lost["a Flag without a mesh packet"] = lost.get("a Flag without a mesh packet", 0) + 1
                continue
            f = flag(fr, m, quad, ins, bake(ins, [(1.0, 0.0, 0.0)]))
            f.update({"instance": iid, "source": "tricky:%s.SSF:effect:%d" % (up, e)})
            flags.append(f)
            prov.setdefault("screens", []).append({"id": sid, "src": {"name": names.get(n, ""), "node": "flag"}})
        else:
            mats = {r["material"] for lod in (m or {}).get("lods", {}).values() for r in lod["meshes"]}
            if not m or len(mats) > MOVIE_MATERIALS:
                lost["a Movie on a model of more than 4 materials"] = \
                    lost.get("a Movie on a model of more than 4 materials", 0) + 1
                continue
            movies.append({"instance": iid, "source": "tricky:%s.SSF:effect:%d" % (up, e)})
            prov.setdefault("screens", []).append({"id": sid, "src": {"name": names.get(n, ""), "node": "movie"}})
    frames = b""
    vid = None
    if movies:
        code = world.info["code"]
        path = "DATA/VIDEO/J%s.SSS" % code.upper()
        if code not in NAMES:
            raise ScreensError("%s: no video for course code %s (0x36c3d8)" % (up, code))
        frames = video(world.disc.read(path), path)
        vid = {"source": "tricky:%s" % path, "width": SSS_W, "height": SSS_H, "rate": VIDEO_RATE,
               "frames": len(frames) // (2 * SSS_W * SSS_H), "loop": True}
        prov.setdefault("screens", []).append({"id": "tricky:%s" % path, "src": {"frames": vid["frames"]}})
    for why, c in sorted(lost.items()):
        unsupported.append({"source": "tricky:%s.SSF:effects" % up, "what": "screens: %d %s (TRICKY.md 26)" % (c, why)})
    if not flags and not movies:
        return None, None
    return {"flags": flags, "movies": movies, "video": vid}, frames
