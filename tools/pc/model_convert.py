#!/usr/bin/env python3
"""Reference extractor: SSX 3 PS2 models (streamed world models, character MPF parts) -> triangles, OBJ, preview PNG.

    python3 tools/pc/model_convert.py --disc DIR | --iso ISO  COMMAND ...  -o OUTDIR
    python3 tools/pc/model_convert.py --selftest

DIR is a directory holding the disc's DATA/ tree (or the parts of it used); ISO is the user's own disc image. Output
goes to OUTDIR (a scratch directory: the OBJs and PNGs are derived from the user's disc and are game data, never to
be committed). This tool contains no game data. docs/port/MODELS.md describes the formats and has the evidence.

Commands:
  world-list [--section S]          list the streamed models (type 2) and instance counts per section of bam.ssb
  world RID [--inst N] [--no-tex]   one world model (RID = index << 8 | section, e.g. 0x0501): model space with its
                                    normals; --inst N uses the N-th instance of it instead (world space, the
                                    instance's prelit colours)
  section S [--max N]               every instance of section S placed in world space (prelit colours)
  char-list [PATTERN]               the MPF members of DATA/CHAR/MDLPS2.BIG and their parts
  char MEMBER[:PART] ...            character / board parts (PART = index or name, default 0 = the high LOD), in
                                    bind pose, textured from the rider's TXP archive (--txp ARCHIVE, --tex
                                    NAME=MEMBER override the choice)

Options: --view AZ,EL (degrees; default 35,20), --size N (PNG side, default 512), --no-png, --no-obj.

How it decodes (the game's own path, emulated): the streamed record is fixed up like cPS2ChunkResolve does (the REF
pairs relocated, the MSCAL placeholder patched to 0x2270 / 0x22C8, the split extra passes added), the DMA chain is
walked (TTE on: the tags' upper words are VIF codes) through a VIF model with STCYCL / STMASK / STROW / STCOL /
STMOD / ITOP / MSCAL and every UNPACK format, into a model of VU1 data memory; at each MSCAL of a geometry entry the
batch is read back from that memory the way the microprogram reads it.
"""
import argparse
import fnmatch
import math
import os
import struct
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).absolute().parent))
import tex_convert as tc  # noqa: E402  (RefPack, BIG, ISO, shapes, PNG)

# ------------------------------------------------------------------------------------------------ disc access


class Disc:
    def __init__(self, root=None, iso=None):
        self.root, self.iso, self.cache = root, iso, {}

    def read(self, path):
        if path not in self.cache:
            if self.iso:
                self.cache[path] = tc.iso_read(self.iso, path)
            else:
                p = Path(self.root) / path
                if not p.exists():      # case-insensitive fallback
                    cur = Path(self.root)
                    for part in path.split("/"):
                        hits = [c for c in cur.iterdir() if c.name.lower() == part.lower()] if cur.is_dir() else []
                        if not hits:
                            raise FileNotFoundError(path)
                        cur = hits[0]
                    p = cur
                self.cache[path] = p.read_bytes()
        return self.cache[path]

    def member(self, big, name):
        for n, d in tc.big_members(self.read(big)):
            if n.lower() == name.lower():
                return d
        raise FileNotFoundError("%s:%s" % (big, name))


# ------------------------------------------------------------------------------------------------ VIF / VU1 memory

def s16(v):
    return v - 0x10000 if v & 0x8000 else v


def s32(v):
    return v - 0x100000000 if v & 0x80000000 else v


def f32(v):
    return struct.unpack("<f", struct.pack("<I", v & 0xFFFFFFFF))[0]


class Vif:
    """VIF1 code interpreter writing a model of VU1 data memory (1024 qw of four 32-bit words).

    fmt[qw] records the UNPACK format that last wrote the quadword (e.g. 'V3-16', 'V4-5') so a decoder can tell
    normals from colours. on_mscal(vif, entry) is called at every MSCAL / MSCALF / MSCNT (entry None)."""

    def __init__(self, on_mscal=None, size=1024):
        self.mem = [[0, 0, 0, 0] for _ in range(size)]
        self.fmt = [None] * size
        self.cl = self.wl = 1
        self.mask = 0
        self.row = [0] * 4
        self.col = [0] * 4
        self.mode = 0
        self.itops = 0
        self.tops = 0
        self.on_mscal = on_mscal
        self.log = []

    def unpack(self, cmd, imm, num, words, i):
        vn, vl = (cmd >> 2) & 3, cmd & 3
        masked = bool(cmd & 0x10)
        usn = bool(imm & 0x4000)
        addr = (imm & 0x3FF) + (self.tops if imm & 0x8000 else 0)
        num = num or 256
        v45 = vn == 3 and vl == 3
        bits = 32 >> vl
        nel = vn + 1
        name = "V4-5" if v45 else "%s-%d" % ("S V2 V3 V4".split()[vn], bits)
        # how many input elements are consumed: with WL > CL only CL of every WL writes take data
        if self.wl > self.cl:
            full = (num // self.wl) * self.cl + min(num % self.wl, self.cl)
        else:
            full = num
        nbytes = full * 2 if v45 else full * nel * bits // 8
        nw = (nbytes + 3) // 4
        raw = struct.pack("<%dI" % nw, *words[i:i + nw])
        k_in = 0
        for k in range(num):
            if self.cl >= self.wl:
                cyc = k % self.wl
                qa = addr + (k // self.wl) * self.cl + cyc
                fill = False
            else:
                cyc = k % self.wl
                qa = addr + k
                fill = cyc >= self.cl
            e = None
            if not fill:
                if v45:
                    h = struct.unpack_from("<H", raw, 2 * k_in)[0]
                    e = [(h & 31) << 3, (h >> 5 & 31) << 3, (h >> 10 & 31) << 3, (h >> 15 & 1) << 7]
                else:
                    fmt = {32: "I", 16: "H", 8: "B"}[bits]
                    e = []
                    for j in range(nel):
                        v = struct.unpack_from("<" + fmt, raw, (k_in * nel + j) * bits // 8)[0]
                        if bits < 32 and not usn and v & (1 << (bits - 1)):
                            v -= 1 << bits
                        e.append(v & 0xFFFFFFFF)
                    if nel == 1:
                        e = e * 4
                    elif nel == 2:      # V2: z, w are the x, y of the next element on hardware; masked here
                        e = e + [e[0], e[1]]
                    elif nel == 3:      # V3: w is the next element's x on hardware; models always mask it
                        e = e + [0]
                k_in += 1
            q = self.mem[qa % len(self.mem)]
            mrow = min(cyc, 3)
            for j in range(4):
                m = (self.mask >> (mrow * 8 + j * 2)) & 3 if masked else 0
                if fill and not masked:
                    m = 1
                if m == 3:
                    continue
                if m == 1:
                    q[j] = self.row[j]
                    continue
                if m == 2:
                    q[j] = self.col[mrow]
                    continue
                v = e[j]
                if self.mode == 1:
                    v = (v + self.row[j]) & 0xFFFFFFFF
                elif self.mode == 2:
                    self.row[j] = (v + self.row[j]) & 0xFFFFFFFF
                    v = self.row[j]
                q[j] = v
            self.fmt[qa % len(self.mem)] = name
        return nw

    def run(self, words):
        i, n = 0, len(words)
        while i < n:
            w = words[i]
            cmd, num, imm = (w >> 24) & 0x7F, (w >> 16) & 0xFF, w & 0xFFFF
            i += 1
            if cmd == 0x00 or cmd in (0x02, 0x03, 0x06, 0x07, 0x10, 0x11, 0x13):
                continue                    # NOP, OFFSET, BASE, MSKPATH3, MARK, FLUSHE / FLUSH / FLUSHA
            if cmd == 0x01:
                self.cl, self.wl = imm & 0xFF, (imm >> 8) & 0xFF
            elif cmd == 0x04:
                self.itops = imm & 0x3FF
            elif cmd == 0x05:
                self.mode = imm & 3
            elif cmd in (0x14, 0x15):
                if self.on_mscal:
                    self.on_mscal(self, imm * 8)
            elif cmd == 0x17:
                if self.on_mscal:
                    self.on_mscal(self, None)
            elif cmd == 0x20:
                self.mask = words[i]
                i += 1
            elif cmd == 0x30:
                self.row = list(words[i:i + 4])
                i += 4
            elif cmd == 0x31:
                self.col = list(words[i:i + 4])
                i += 4
            elif cmd == 0x4A:
                i += 2 * (num or 256)        # MPG: microcode is not modelled here
            elif cmd in (0x50, 0x51):
                i += (imm or 0x10000) * 4    # DIRECT / DIRECTHL: GIF data, skipped
            elif cmd & 0x60 == 0x60:
                i += self.unpack(cmd, imm, num, words, i)
            else:
                self.log.append("unknown VIF code 0x%08X" % w)
        return i

    def q(self, a):
        return self.mem[(self.tops + a) % len(self.mem)]

    def qfmt(self, a):
        return self.fmt[(self.tops + a) % len(self.fmt)]


class Space:
    """A flat 32-bit address space made of byte buffers placed at chosen bases (the EE side of the DMA)."""

    def __init__(self):
        self.regions = []

    def add(self, base, buf):
        self.regions.append((base, buf))
        return base

    def find(self, addr):
        for base, buf in self.regions:
            if base <= addr < base + len(buf):
                return buf, addr - base
        raise ValueError("address 0x%X not mapped" % addr)

    def read(self, addr, n):
        buf, o = self.find(addr)
        return bytes(buf[o:o + n])

    def u64(self, addr):
        return struct.unpack("<Q", self.read(addr, 8))[0]

    def put32(self, addr, v):
        buf, o = self.find(addr)
        struct.pack_into("<I", buf, o, v & 0xFFFFFFFF)

    def put64(self, addr, v):
        buf, o = self.find(addr)
        struct.pack_into("<Q", buf, o, v & 0xFFFFFFFFFFFFFFFF)

    def get32(self, addr):
        return struct.unpack("<I", self.read(addr, 4))[0]


def dma_words(space, addr, tte=True, limit=100000):
    """Follow a VIF1 source chain (cnt / next / ref / refe / refs / call / ret / end) and return the VIF words it
    sends. With TTE the tag's upper 64 bits are sent first (VIF codes)."""
    words, stack = [], []
    for _ in range(limit):
        lo, hi = struct.unpack("<QQ", space.read(addr, 16))
        qwc, tid, a = lo & 0xFFFF, (lo >> 28) & 7, (lo >> 32) & 0x7FFFFFFF
        if tte:
            words += [hi & 0xFFFFFFFF, hi >> 32]
        if tid in (0, 3, 4):
            data, nxt = space.read(a, qwc * 16), addr + 16
        else:
            data, nxt = space.read(addr + 16, qwc * 16), addr + 16 + qwc * 16
        words += struct.unpack("<%dI" % (qwc * 4), data)
        if tid in (0, 7):
            break
        if tid == 2:
            nxt = a
        elif tid == 5:
            stack.append(nxt)
            nxt = a
        elif tid == 6:
            if not stack:
                break
            nxt = stack.pop()
        addr = nxt
    return words


# ------------------------------------------------------------------------------------------------ geometry container

class Mesh:
    """Triangles with per-corner data: verts [(x, y, z)], uvs, cols (r, g, b, a as 0..255 PS2 ints, 0x80 = 1.0) or
    normals, and per-triangle material keys."""

    def __init__(self):
        self.v, self.vt, self.vn, self.vc = [], [], [], []
        self.tris = []          # (i0, i1, i2, material)
        self.batches = 0
        self.strips = 0
        self.notes = []

    def add_strips(self, pos, uv, nrm, col, lens, mat, adc=None):
        """Append one batch: per-vertex arrays and the strip lengths (GIF strip, restarted at each length)."""
        base = len(self.v)
        self.v += pos
        self.vt += uv
        self.vn += nrm if nrm else [None] * len(pos)
        self.vc += col if col else [None] * len(pos)
        self.batches += 1
        k = 0
        for ln in lens:
            self.strips += 1
            for j in range(2, ln):
                a, b, c = base + k + j - 2, base + k + j - 1, base + k + j
                if j & 1:
                    a, b = b, a
                if pos[a - base] == pos[b - base] or pos[b - base] == pos[c - base] or pos[a - base] == pos[c - base]:
                    continue    # degenerate (strip joins)
                self.tris.append((a, b, c, mat))
            k += ln
        if k != len(pos):
            self.notes.append("batch: strip lengths sum %d != %d vertices" % (k, len(pos)))

    def transformed(self, m):
        """A copy with positions through a row-vector 4x4 matrix (rows r0..r3: p' = x r0 + y r1 + z r2 + r3) and
        normals through its 3x3 part."""
        o = Mesh()
        o.vt, o.vc, o.tris, o.batches, o.strips = self.vt, self.vc, self.tris, self.batches, self.strips
        o.notes = list(self.notes)
        for x, y, z in self.v:
            o.v.append(tuple(x * m[0][j] + y * m[1][j] + z * m[2][j] + m[3][j] for j in range(3)))
        for n in self.vn:
            if n is None:
                o.vn.append(None)
            else:
                x, y, z = n
                t = [x * m[0][j] + y * m[1][j] + z * m[2][j] for j in range(3)]
                ln = math.sqrt(sum(c * c for c in t)) or 1.0
                o.vn.append(tuple(c / ln for c in t))
        return o

    def extend(self, other):
        base = len(self.v)
        self.v += other.v
        self.vt += other.vt
        self.vn += other.vn
        self.vc += other.vc
        self.tris += [(a + base, b + base, c + base, m) for a, b, c, m in other.tris]
        self.batches += other.batches
        self.strips += other.strips
        self.notes += other.notes


# ------------------------------------------------------------------------------------------------ world models

MSCAL = lambda a: 0x14000000 | (a >> 3)  # noqa: E731
VA_MODEL, VA_INST, VA_SHARED = 0x01000000, 0x02000000, 0x03000000
SHARED = {0x2400: VA_SHARED, 0x2270: VA_SHARED + 0x10, 0x22C8: VA_SHARED + 0x20}


def shared_packets():
    """cPS2ChunkResolve_mscal{2400,2270,22C8}Packet (func_003AD290): one qw each, a zero doubleword then a VIF NOP
    and an MSCAL."""
    b = bytearray(0x30)
    for entry, va in SHARED.items():
        struct.pack_into("<IIII", b, va - VA_SHARED, 0, 0, 0, MSCAL(entry))
    return b


def ref_tag(va):
    return (va << 32) | 0x30000001


def patch_submesh_chain(sp, tag, mbase, split):
    """cPS2ChunkResolve::patchSubMeshChain on the model's chain at tag (offsets relative to mbase)."""
    first = True
    while True:
        tid = (sp.u64(tag) >> 28) & 7
        if tid == 3:
            a = sp.get32(tag + 4)
            if a & 0x80000000:
                split = True
                a &= 0x7FFFFFFF
            sp.put32(tag + 4, mbase + a)
            tag += 16
            a2 = mbase + sp.get32(tag + 4)
            sp.put32(tag + 4, a2)
            qwc = sp.u64(tag) & 0xFFFF
            tag += 16
            sp.put32(a2 + (qwc - 1) * 16 + 8, MSCAL(0x2270 if first else 0x22C8))
            if split:
                nxt = tag + 16
                if (sp.u64(nxt) >> 28) & 7 == 6:
                    sp.put64(tag + 8, 0)
                    sp.put64(tag, ref_tag(SHARED[0x2400]))
                    sp.put64(tag + 16, ref_tag(SHARED[0x2270 if first else 0x22C8]))
                    sp.put64(tag + 24, 0)
                    sp.put64(tag + 32, 0x60000000)
                    sp.put64(tag + 40, 0)
                else:
                    a = sp.get32(tag + 4)
                    if a & 0x80000000:
                        a &= 0x7FFFFFFF
                    sp.put32(tag + 4, mbase + a)
                    tag = nxt
                    a2 = mbase + sp.get32(tag + 4)
                    sp.put32(tag + 4, a2)
                    qwc = sp.u64(tag) & 0xFFFF
                    tag += 16
                    sp.put32(a2 + (qwc - 1) * 16 + 8, MSCAL(0x22C8))
                    sp.put64(tag, ref_tag(SHARED[0x2270 if first else 0x22C8]))
                    sp.put64(tag + 8, 0)
                    sp.put64(tag + 16, ref_tag(SHARED[0x22C8]))
                    sp.put64(tag + 24, 0)
                tag += 32
            first = False
        elif tid == 6:
            return tag + 16
        else:
            raise ValueError("unexpected DMA tag id %d in a model chain" % tid)


def patch_instance_chain(sp, tag, mbase, ibase):
    """cPS2ChunkResolve::patchInstanceChain: the first REF of each pair into the model's data, the second into the
    instance's; returns the next chain."""
    first = True
    while True:
        tid = (sp.u64(tag) >> 28) & 7
        if tid == 3:
            a = sp.get32(tag + 4)
            flag = bool(a & 0x80000000)
            sp.put32(tag + 4, mbase + (a & 0x7FFFFFFF))
            tag += 16
            a2 = ibase + sp.get32(tag + 4)
            sp.put32(tag + 4, a2)
            qwc = sp.u64(tag) & 0xFFFF
            tag += 16
            sp.put32(a2 + (qwc - 1) * 16 + 8, MSCAL(0x2270 if first else 0x22C8))
            if flag:
                nxt = tag + 16
                if (sp.u64(nxt) >> 28) & 7 == 6:
                    t = sp.u64(tag)
                    addr = mbase + sp.get32(tag + 4)
                    qwc = t & 0xFFFF
                    sp.put32(addr + (qwc - 1) * 16 + 8, MSCAL(0x2270 if first else 0x22C8))
                    sp.put64(tag + 32, 0x60000000)
                    sp.put64(tag + 16, (0x30000000 | qwc) | (addr << 32))
                    sp.put64(tag, ref_tag(SHARED[0x2400]))
                    sp.put64(tag + 8, 0)
                    sp.put64(tag + 24, 0)
                    sp.put64(tag + 40, 0)
                    tag += 32
                else:
                    a = sp.get32(tag + 4) & 0x7FFFFFFF
                    sp.put32(tag + 4, mbase + a)
                    tag = nxt
                    a2 = ibase + sp.get32(tag + 4)
                    sp.put32(tag + 4, a2)
                    qwc = sp.u64(tag) & 0xFFFF
                    tag += 16
                    sp.put32(a2 + (qwc - 1) * 16 + 8, MSCAL(0x22C8))
                    for _ in range(2):
                        a2 = mbase + sp.get32(tag + 4)
                        sp.put32(tag + 4, a2)
                        qwc = sp.u64(tag) & 0xFFFF
                        tag += 16
                        sp.put32(a2 + (qwc - 1) * 16 + 8, MSCAL(0x2270 if first and _ == 0 else 0x22C8))
            first = False
        elif tid == 6:
            return tag + 16
        else:
            raise ValueError("unexpected DMA tag id %d in an instance chain" % tid)


def read_chain3_batch(vif, entry, mat, mesh, scale):
    """The 0x2270 / 0x22C8 family's batch layout (chain 3, VU1.md section 5): S = TOPS + 0x1B for the first batch
    (TOPS + 0 .. 0x1A hold the object constants), TOPS for later ones. S: GIF tag; S+1: (nStrips, -, nVerts, -);
    S+2..: strip lengths (x); then nVerts positions (int16 xyz, ITOF15), nVerts UVs (int16, ITOF12), nVerts normals
    (int16, ITOF15) or colours (RGBA5551 -> 8-bit ints)."""
    s = 0x1B if entry in (0x2270, 0x2320) else 0
    hdr = vif.q(s + 1)
    ns, n = hdr[0], hdr[2]
    lens = [vif.q(s + 2 + k)[0] for k in range(ns)]
    p0 = s + 2 + ns
    pos, uv, nrm, col = [], [], [], []
    third = vif.qfmt(p0 + 2 * n) if n else None
    for i in range(n):
        q = vif.q(p0 + i)
        pos.append(tuple(s32(q[j]) / 32768.0 * scale[j] for j in range(3)))
        t = vif.q(p0 + n + i)
        uv.append((s32(t[0]) / 4096.0, s32(t[1]) / 4096.0))
        c = vif.q(p0 + 2 * n + i)
        if third == "V4-5" or third == "V4-8" or third == "V4-32":
            col.append(tuple(c[j] & 0xFF for j in range(4)))
        else:
            nrm.append(tuple(s32(c[j]) / 32768.0 for j in range(3)))
    gif = vif.q(s)
    if (gif[0] & 0x7FFF) != n:
        mesh.notes.append("GIF NLOOP %d != %d vertices" % (gif[0] & 0x7FFF, n))
    mesh.add_strips(pos, uv, nrm or None, col or None, lens, mat)
    return third


class World:
    """bam.ssb: CBXS / CEND chunks (8-byte header: tag, chunk size), each a RefPack stream; the decompressed chunks of
    one page concatenate into blocks of (type byte, 24-bit size, resource id) + data (cStreamMan::processChunk)."""

    def __init__(self, disc, name="bam"):
        big = disc.read("DATA/WORLDS/%s.BIG" % name.upper())
        self.ssb = dict((n.split("/")[-1].lower(), d) for n, d in tc.big_members(big))["%s.ssb" % name]
        self.index = {}         # (type, rid) -> (page, off, size), first occurrence
        self.pages = {}
        self.page_offsets = []
        o = 0
        start = 0
        while o < len(self.ssb):
            tag, sz = self.ssb[o:o + 4], struct.unpack_from("<I", self.ssb, o + 4)[0]
            if tag not in (b"CBXS", b"CEND"):
                raise ValueError("bad chunk at 0x%X" % o)
            o += sz
            if tag == b"CEND":
                self.page_offsets.append((start, o))
                start = o

    def page(self, pg):
        if pg not in self.pages:
            a, b = self.page_offsets[pg]
            out = bytearray()
            o = a
            while o < b:
                sz = struct.unpack_from("<I", self.ssb, o + 4)[0]
                out += tc.refpack_decode(self.ssb, o + 8)
                o += sz
            if len(self.pages) > 8:
                self.pages.clear()
            self.pages[pg] = bytes(out)
        return self.pages[pg]

    def blocks(self, pg):
        p = self.page(pg)
        o = 0
        while o + 8 <= len(p):
            h = struct.unpack_from("<Q", p, o)[0]
            yield h & 0xFF, h >> 32, o + 8, (h >> 8) & 0xFFFFFF
            o += 8 + ((h >> 8) & 0xFFFFFF)

    def build_index(self, types=(0, 2, 3, 9, 10)):
        for pg in range(len(self.page_offsets)):
            for t, rid, o, sz in self.blocks(pg):
                if t in types:
                    self.index.setdefault((t, rid), (pg, o, sz))
                if t == 3:
                    self.index.setdefault(("inst", rid), (pg, o, sz))

    def get(self, t, rid):
        pg, o, sz = self.index[(t, rid)]
        return self.page(pg)[o:o + sz]


def parse_model(m):
    """tModelRecord (world/worldrecords.h): offsets relative to the record before the fix-up."""
    rid, nmesh, mh, mb, flags = struct.unpack_from("<IiIIi", m, 0)
    anim = struct.unpack_from("<f", m, 0x14)[0]
    scale = struct.unpack_from("<3f", m, 0x18)
    dma = struct.unpack_from("<I", m, 0x24)[0]
    meshes = []
    for i in range(nmesh):
        par, mesh, manim, mmat = struct.unpack_from("<iIII", m, mh + 16 * i)
        mat = None
        if mmat not in (0xFFFFFFFF,):
            mat = [struct.unpack_from("<4f", m, mmat + 16 * r) for r in range(4)]
        ctxs = []
        if mesh:
            nctx, pctx = struct.unpack_from("<iI", m, mesh + 0x1C)
            for c in range(nctx):
                cp = struct.unpack_from("<I", m, pctx + 4 * c)[0]
                mi, cfl, off = struct.unpack_from("<hHI", m, cp)
                ctxs.append((mi, cfl, off, cp))
        meshes.append(dict(parent=par, mesh=mesh, anim=manim, matrix=mat, ctxs=ctxs))
    nmat = struct.unpack_from("<i", m, mb)[0]
    mats = list(struct.unpack_from("<%dI" % nmat, m, mb + 4))
    return dict(rid=rid, flags=flags, anim=anim, scale=scale, dma=dma, meshes=meshes, mats=mats)


def mesh_matrices(model):
    """The mesh hierarchy's model-space matrices (RenderModel without animmats: child = parent x local)."""
    out = []
    for me in model["meshes"]:
        m = me["matrix"] or [(1, 0, 0, 0), (0, 1, 0, 0), (0, 0, 1, 0), (0, 0, 0, 1)]
        if me["parent"] >= 0:
            m = matmul(m, out[me["parent"]])
        out.append(m)
    return out


def matmul(a, b):
    """Row-vector convention: (a x b) applies a first, then b."""
    return [tuple(sum(a[i][k] * b[k][j] for k in range(4)) for j in range(4)) for i in range(4)]


def decode_world_model(world, rid, inst=None):
    """Decode one model: with inst (an instance record's bytes) through the instance's chain (prelit colours),
    else through the model's own chain (normals). Returns (Mesh in model space, model dict, material texture map)."""
    m = bytearray(world.get(2, rid))
    model = parse_model(m)
    sp = Space()
    sp.add(VA_SHARED, shared_packets())
    sp.add(VA_MODEL, m)
    mbase = VA_MODEL + model["dma"]
    if inst is not None:
        ib = bytearray(inst)
        sp.add(VA_INST, ib)
        ibase = VA_INST + struct.unpack_from("<I", ib, 0x98)[0]
        cur = ibase
    mats = {}
    for k, mr in enumerate(model["mats"]):
        try:
            rec = world.get(0, mr)
            mats[k] = struct.unpack_from("<hhIIIi", rec, 0)
        except KeyError:
            mats[k] = None
    out = Mesh()
    xf = mesh_matrices(model)
    thirds = set()
    for mi, me in enumerate(model["meshes"]):
        if not me["ctxs"]:
            continue
        part = Mesh()
        for (matidx, cfl, off, cp) in me["ctxs"]:
            if inst is None:
                start = mbase + off
                split = bool(struct.unpack_from("<I", m, cp)[0] & 0x60000)
                patch_submesh_chain(sp, start, mbase, split)
            else:
                start = cur
                cur = patch_instance_chain(sp, cur, mbase, ibase)
            words = dma_words(sp, start)

            def on_mscal(vif, entry, matidx=matidx):
                if entry in (0x2270, 0x22C8) and vif.itops == 0:
                    thirds.add(read_chain3_batch(vif, entry, matidx, part, model["scale"]))
            vif = Vif(on_mscal)
            vif.run(words)
            out.notes += vif.log
        out.extend(part.transformed(xf[mi]))
    out.notes.append("third-array formats: %s" % ", ".join(sorted(str(t) for t in thirds)))
    return out, model, mats


def world_texture(world, tex_id, cache):
    """Image bind id -> RGBA (image records are section 0xFF: RID = id << 8 | 0xFF; light pages are type 10)."""
    if tex_id in cache:
        return cache[tex_id]
    img = None
    for t in (9, 10):
        key = (t, (tex_id << 8) | 0xFF)
        if key in world.index:
            d = world.get(*key)
            try:
                info, levels, warn = tc.decode_shape(d, 0)
                if levels:
                    img = levels[0]
            except Exception as e:     # noqa: BLE001
                print("texture %d: %s" % (tex_id, e), file=sys.stderr)
            break
    cache[tex_id] = img
    return img


# ------------------------------------------------------------------------------------------------ characters (MPF)

RIDER_TXP = {"arielle": "ALLEGTXP", "grommet": "GRIFFTXP", "rocco": "NATETXP", "deiter": "VIGGOTXP",
             "psymon": "PSYMOTXP", "elise": "ELISETXP", "kaori": "KAORITXP", "mac": "MACTXP", "moby": "MOBYTXP",
             "zoe": "ZOETXP"}


def mpf_parts(d):
    """tMdfArchive: cookie, part count (short), header offset (short), body offset; 0x60-byte part headers."""
    cookie, nparts, ho, bo = struct.unpack_from("<IhhI", d, 0)
    parts = []
    for i in range(nparts):
        h = d[ho + 0x60 * i: ho + 0x60 * (i + 1)]
        parts.append((h[:16].split(b"\0")[0].decode("latin1"), h, bo))
    return cookie, parts


def mpf_unpack(d, h, bo):
    do, ds = struct.unpack_from("<II", h, 0x10)
    if not ds:
        return b""
    u = tc.refpack_decode(d, bo + do) if d[bo + do + 1] == 0xFB else d[bo + do: bo + do + ds]
    return u


def read_chain6_batch(vif, mat, mesh, bones):
    """Chain 6's batch (MSCAL 0x0 / 0x50 / 0x398; S = TOPS): S GIF tag; S+1 (nStrips, boneAddr, nrmAddr, nVerts);
    S+2..: strip lengths; then 3 qw per vertex: (u, v int16 4.12, boneAddr, nrmAddr), normal (int16 1.15, w row),
    position (float xyz, w = 1.0 from the row)."""
    hdr = vif.q(1)
    ns, n = hdr[0], hdr[3]
    lens = [vif.q(2 + k)[0] for k in range(ns)]
    p0 = 2 + ns
    pos, uv, nrm = [], [], []
    for i in range(n):
        a, b, c = vif.q(p0 + 3 * i), vif.q(p0 + 3 * i + 1), vif.q(p0 + 3 * i + 2)
        uv.append((s32(a[0]) / 4096.0, s32(a[1]) / 4096.0))
        bones.append((a[2], a[3]))
        nrm.append(tuple(s32(b[j]) / 32768.0 for j in range(3)))
        pos.append(tuple(f32(c[j]) for j in range(3)))
    gif = vif.q(0)
    if (gif[0] & 0x7FFF) != n:
        mesh.notes.append("GIF NLOOP %d != %d vertices" % (gif[0] & 0x7FFF, n))
    mesh.add_strips(pos, uv, nrm, None, lens, mat)


def decode_mpf_part(u, h):
    """One part's geometry in bind pose. Header (tMdfModelHeader, 0x60): 0x20 chunk table offset, 0x48 chunk count;
    chunk (0x14): flags, name-record index, env, alpha, sub count, sub table; sub (8): key table, key count; key (8):
    DMA chain offset, morph-delta offset (relative to the chain)."""
    co = struct.unpack_from("<I", h, 0x20)[0]
    nch = struct.unpack_from("<h", h, 0x48)[0]
    sp = Space()
    sp.add(0, bytearray(u))
    mesh = Mesh()
    bones = []
    names = []
    for c in range(nch):
        fl, nmi, env, alpha, nsub, so = struct.unpack_from("<IIhhII", u, co + 0x14 * c)
        rec = u[nmi * 32: nmi * 32 + 32]
        names.append(rec[:16].split(b"\0")[0].decode("latin1").strip())
        for s in range(nsub):
            kp, kn = struct.unpack_from("<II", u, so + 8 * s)
            keys = [struct.unpack_from("<Ii", u, kp + 8 * k) for k in range(kn)]
            if fl & 1:
                vif = Vif(lambda v, e, c=c: read_chain6_batch(v, c, mesh, bones) if e in (0x0, 0x50) else None)
                # DrawCharModel: CALL of the first key's chain (it carries its own MSCALs and ends with RET)
                vif.run(dma_words(sp, keys[0][0]))
            elif fl & 0x100:
                # morph chunk: each key is one batch without an MSCAL (DrawCharModel adds the morph deltas and
                # MSCAL 0x398); the base shape is the batch as sent
                for a, _d in keys:
                    vif = Vif()
                    vif.run(dma_words(sp, a))
                    read_chain6_batch(vif, c, mesh, bones)
            mesh.notes += vif.log if (fl & 1) else []
    return mesh, names, bones


def char_texture(disc, member, name, overrides, cache):
    """A chunk's texture name ('head', 'suit', ...) -> the first <rider>_<name>_*.ssh of the rider's TXP archive
    (the game picks the outfit's variant and registers it under the 4-character name)."""
    key = (member, name)
    if key in cache:
        return cache[key]
    rider = member.split("_")[0].lower()
    img = None
    want = overrides.get(name)
    big = "DATA/CHAR/%s.BIG" % (overrides.get("__txp") or RIDER_TXP.get(rider, "OTHERTXP"))
    if overrides.get("__txp"):
        rider = overrides["__txp"].lower().replace("txp", "")
    try:
        for n, d in tc.big_members(disc.read(big)):
            ln = n.lower()
            if (want and ln == want.lower()) or \
                    (not want and fnmatch.fnmatch(ln, "%s_%s_*.ssh" % (rider, name.lower()))):
                dd = tc.maybe_unpack(d)
                off = struct.unpack_from("<i", dd, 0x14)[0]
                info, levels, warn = tc.decode_shape(dd, off)
                img = levels[0] if levels else None
                break
    except FileNotFoundError:
        pass
    cache[key] = img
    return img


# ------------------------------------------------------------------------------------------------ output

def write_obj(path, mesh, matnames):
    with open(path, "w") as f:
        f.write("# derived from the user's SSX 3 disc: game data, scratch only\n")
        for x, y, z in mesh.v:
            f.write("v %.5f %.5f %.5f\n" % (x, y, z))
        for u, v in mesh.vt:
            f.write("vt %.5f %.5f\n" % (u, 1.0 - v))
        hasn = all(n is not None for n in mesh.vn) and mesh.vn
        if hasn:
            for n in mesh.vn:
                f.write("vn %.5f %.5f %.5f\n" % n)
        cur = None
        for a, b, c, m in mesh.tris:
            if m != cur:
                f.write("usemtl %s\n" % matnames.get(m, "m%s" % m))
                cur = m
            if hasn:
                f.write("f %d/%d/%d %d/%d/%d %d/%d/%d\n"
                        % (a + 1, a + 1, a + 1, b + 1, b + 1, b + 1, c + 1, c + 1, c + 1))
            else:
                f.write("f %d/%d %d/%d %d/%d\n" % (a + 1, a + 1, b + 1, b + 1, c + 1, c + 1))


def render(mesh, textures, size, az=35.0, el=20.0, zup=True):
    """A tiny z-buffered software rasterizer: orthographic view from azimuth / elevation, nearest texture sampling
    (wrapping), modulated by the vertex colour (PS2 0x80 = 1.0) or a Lambert term from the normals."""
    W = H = size
    img = bytearray(b"\x30\x30\x38\xff" * (W * H))
    zb = [-1e30] * (W * H)
    if not mesh.tris:
        return img
    ca, sa = math.cos(math.radians(az)), math.sin(math.radians(az))
    ce, se = math.cos(math.radians(el)), math.sin(math.radians(el))

    def view(p):
        x, y, z = p if zup else (p[0], -p[2], p[1])
        vx = x * ca - y * sa
        d = x * sa + y * ca
        vy = z * ce - d * se
        vz = z * se + d * ce
        return vx, vy, -vz
    used = sorted({i for t in mesh.tris for i in t[:3]})
    pv = {i: view(mesh.v[i]) for i in used}
    xs = [p[0] for p in pv.values()]
    ys = [p[1] for p in pv.values()]
    span = max(max(xs) - min(xs), max(ys) - min(ys)) or 1.0
    sc = (size * 0.92) / span
    cx, cy = (max(xs) + min(xs)) / 2, (max(ys) + min(ys)) / 2
    scr = {i: (W / 2 + (p[0] - cx) * sc, H / 2 - (p[1] - cy) * sc, p[2]) for i, p in pv.items()}
    L = (0.4, -0.5, 0.75)
    ln = math.sqrt(sum(c * c for c in L))
    L = tuple(c / ln for c in L)

    def shade(i):
        c = mesh.vc[i]
        if c is not None:
            return (c[0] / 128.0, c[1] / 128.0, c[2] / 128.0)
        n = mesh.vn[i]
        if n is not None:
            k = 0.35 + 0.75 * max(0.0, n[0] * L[0] + n[1] * L[1] + n[2] * L[2])
            return (k, k, k)
        return (1.0, 1.0, 1.0)
    for a, b, c, m in mesh.tris:
        tex = textures.get(m)
        (x0, y0, z0), (x1, y1, z1), (x2, y2, z2) = scr[a], scr[b], scr[c]
        area = (x1 - x0) * (y2 - y0) - (x2 - x0) * (y1 - y0)
        if abs(area) < 1e-9:
            continue
        s0, s1, s2 = shade(a), shade(b), shade(c)
        u0, u1, u2 = mesh.vt[a], mesh.vt[b], mesh.vt[c]
        minx, maxx = max(0, int(min(x0, x1, x2))), min(W - 1, int(max(x0, x1, x2)) + 1)
        miny, maxy = max(0, int(min(y0, y1, y2))), min(H - 1, int(max(y0, y1, y2)) + 1)
        inv = 1.0 / area
        for py in range(miny, maxy + 1):
            fy = py + 0.5
            for px in range(minx, maxx + 1):
                fx = px + 0.5
                w0 = ((x1 - fx) * (y2 - fy) - (x2 - fx) * (y1 - fy)) * inv
                w1 = ((x2 - fx) * (y0 - fy) - (x0 - fx) * (y2 - fy)) * inv
                w2 = 1.0 - w0 - w1
                if w0 < 0 or w1 < 0 or w2 < 0:
                    continue
                z = w0 * z0 + w1 * z1 + w2 * z2
                k = py * W + px
                if z <= zb[k]:
                    continue
                zb[k] = z
                r = w0 * s0[0] + w1 * s1[0] + w2 * s2[0]
                g = w0 * s0[1] + w1 * s1[1] + w2 * s2[1]
                bl = w0 * s0[2] + w1 * s1[2] + w2 * s2[2]
                if tex:
                    tw, th, px_ = tex
                    u = w0 * u0[0] + w1 * u1[0] + w2 * u2[0]
                    v = w0 * u0[1] + w1 * u1[1] + w2 * u2[1]
                    ti = ((int(math.floor(v * th)) % th) * tw + (int(math.floor(u * tw)) % tw)) * 4
                    tr, tg, tb = px_[ti], px_[ti + 1], px_[ti + 2]
                else:
                    tr = tg = tb = 200
                img[k * 4] = min(255, int(tr * r))
                img[k * 4 + 1] = min(255, int(tg * g))
                img[k * 4 + 2] = min(255, int(tb * bl))
    return img


def emit(args, label, mesh, textures, matnames, zup=True):
    os.makedirs(args.out, exist_ok=True)
    base = os.path.join(args.out, label)
    if not args.no_obj:
        write_obj(base + ".obj", mesh, matnames)
    if not args.no_png:
        az, el = (float(x) for x in args.view.split(","))
        tc.write_png(base + ".png", args.size, args.size, bytes(render(mesh, textures, args.size, az, el, zup)))
    print("%s: %d vertices, %d triangles, %d batches, %d strips%s" % (
        label, len(mesh.v), len(mesh.tris), mesh.batches, mesh.strips,
        ("; " + "; ".join(sorted(set(mesh.notes)))) if mesh.notes else ""))


# ------------------------------------------------------------------------------------------------ commands

def cmd_world_list(args, disc):
    w = World(disc)
    w.build_index(types=(2, 3))
    per = {}
    for (t, rid) in w.index:
        if t == 2:
            per.setdefault(rid & 0xFF, []).append(rid)
    inst = {}
    for pg in range(len(w.page_offsets)):
        for t, rid, o, sz in w.blocks(pg):
            if t == 3:
                mr = struct.unpack_from("<I", w.page(pg), o + 0x80)[0]
                inst[mr] = inst.get(mr, 0) + 1
    for sec in sorted(per):
        if args.section is not None and sec != args.section:
            continue
        rids = sorted(per[sec])
        print("section %d: %d models; %s" % (sec, len(rids), " ".join(
            "0x%X(%d)" % (r, inst.get(r, 0)) for r in rids[:40])) + (" ..." if len(rids) > 40 else ""))


def instance_transform(inst):
    """An instance record's placement of its model (row vectors): the world transform at 0x10 with rows 0-2 times
    the instance scale at 0x84, as RenderModel's object matrix world x diag(vertexScale x instScale, 1) (MODELS.md
    section 6; the hierarchy's bone translations scale by it too, so the whole model scales)."""
    xf = [list(struct.unpack_from("<4f", inst, 0x10 + 16 * r)) for r in range(4)]
    s = struct.unpack_from("<f", inst, 0x84)[0]
    return [[c * s for c in xf[r]] if r < 3 else xf[r] for r in range(4)]


def find_instances(w, rid, maxn=None):
    out = []
    for pg in range(len(w.page_offsets)):
        for t, r, o, sz in w.blocks(pg):
            if t == 3 and struct.unpack_from("<I", w.page(pg), o + 0x80)[0] == rid:
                out.append(w.page(pg)[o:o + sz])
                if maxn and len(out) >= maxn:
                    return out
    return out


def world_textures(w, mats, args):
    textures, names, cache = {}, {}, {}
    for k, rec in mats.items():
        if rec is None:
            continue
        names[k] = "tex%d" % rec[0]
        if not args.no_tex and rec[0] >= 0:
            img = world_texture(w, rec[0], cache)
            if img:
                textures[k] = img
    return textures, names


def cmd_world(args, disc):
    w = World(disc)
    w.build_index()
    rid = int(args.rid, 0)
    inst = None
    if args.inst is not None:
        insts = find_instances(w, rid, args.inst + 1)
        if len(insts) <= args.inst:
            raise SystemExit("model 0x%X has %d instances" % (rid, len(insts)))
        inst = insts[args.inst]
    mesh, model, mats = decode_world_model(w, rid, inst)
    if inst is not None:
        xf = instance_transform(inst)
        mesh = mesh.transformed(xf)
    textures, names = world_textures(w, mats, args)
    print("model 0x%X: %d meshes, %d materials, flags 0x%X, vertex scale %s" % (
        rid, len(model["meshes"]), len(model["mats"]), model["flags"], ", ".join("%.2f" % s for s in model["scale"])))
    emit(args, "world_%X%s" % (rid, "_i%d" % args.inst if inst is not None else ""), mesh, textures, names)


def cmd_frame(args, disc):
    """Host mesh records vs this tool's placement of the same instances: a host frame file written with
    SSX3_FRAME_MESHVERTS=1 (host/gfx: each mesh record's vertices in world space, an 'mv' line after its 'mesh'
    line), its model records' world instances placed as `section` places them (the model's mesh x the instance
    transform). Per host vertex: the nearest placed vertex, in world units and in pixels through the record's view
    (terrain_convert.Ps2Camera: the PS2's projection of that frame); per placed instance: the share of its vertices
    the host drew (within --tol). Records of other models (the sky, objects outside the world's instances) are counted
    apart."""
    import terrain_convert as tcv
    w = World(disc)
    w.build_index()
    inst = {}
    for pg in range(len(w.page_offsets)):
        for t, rid, o, sz in w.blocks(pg):
            if t == 3 and rid not in inst:
                inst[rid] = w.page(pg)[o:o + sz]
    host, last = [], None
    for line in open(args.frame):
        f = line.split()
        if f and f[0] == "mesh":
            last = (int(f[2]), int(f[4], 16))
        elif f and f[0] == "mv" and last:
            v = [float(x) for x in f[1:]]
            host.append((last[0], last[1], [tuple(v[i:i + 3]) for i in range(0, len(v), 3)]))
            last = None
    if not host:
        raise SystemExit("%s: no 'mv' lines (run the host with SSX3_FRAME_MESHVERTS=1)" % args.frame)
    cell, tol = 64.0, args.tol
    grid, placed, models, other = {}, [], {}, 0
    for view, rid, f in tcv.frame_records(args.frame, "model"):
        rec = inst.get(rid)
        if rec is None:
            other += 1
            continue
        mrid = struct.unpack_from("<I", rec, 0x80)[0]
        if mrid not in models:
            try:
                models[mrid] = decode_world_model(w, mrid)[0].v
            except (KeyError, ValueError):
                models[mrid] = []
        xf = instance_transform(rec)
        pts = [tuple(x * xf[0][j] + y * xf[1][j] + z * xf[2][j] + xf[3][j] for j in range(3))
               for x, y, z in models[mrid]]
        k = len(placed)
        placed.append((rid, pts, [0] * len(pts)))
        for i, p in enumerate(pts):
            grid.setdefault(tuple(int(math.floor(p[e] / cell)) for e in range(3)), []).append((p, k, i))
    cams, dist, pix, unmatched, unmatched_rids, nv, hgrid = {}, [], [], 0, set(), 0, {}
    for view, mrid, pts in host:
        if view not in cams:
            cams[view] = tcv.Ps2Camera(args.frame, view)
        cam = cams[view]
        for p in pts:
            nv += 1
            c0 = [int(math.floor(p[e] / cell)) for e in range(3)]
            best = None
            for dx in (-1, 0, 1):
                for dy in (-1, 0, 1):
                    for dz in (-1, 0, 1):
                        for q, k, i in grid.get((c0[0] + dx, c0[1] + dy, c0[2] + dz), ()):
                            d = math.dist(p, q)
                            if best is None or d < best[0]:
                                best = (d, q, k, i)
            if best is None or best[0] > cell:
                unmatched += 1
                unmatched_rids.add(mrid)
                continue
            d, q, k, i = best
            dist.append(d)
            hgrid.setdefault(tuple(c0), []).append(p)
            a, b = cam.to_camera(p), cam.to_camera(q)
            if a[2] > cam.near and b[2] > cam.near:
                sa, sb = cam.to_screen(a), cam.to_screen(b)
                pix.append(math.hypot(sa[0] - sb[0], sa[1] - sb[1]))

    for _, pts, hit in placed:          # a placed vertex counts as drawn when some host vertex lies within tol
        for i, p in enumerate(pts):
            c0 = [int(math.floor(p[e] / cell)) for e in range(3)]
            hit[i] = any(math.dist(p, h) <= tol for dx in (-1, 0, 1) for dy in (-1, 0, 1) for dz in (-1, 0, 1)
                         for h in hgrid.get((c0[0] + dx, c0[1] + dy, c0[2] + dz), ()))

    def q(v, f):
        return v[min(len(v) - 1, int(len(v) * f))] if v else 0.0
    dist.sort()
    pix.sort()
    full = sum(1 for _, pts, hit in placed if pts and sum(hit) >= 0.99 * len(pts))
    empty = sum(1 for _, pts, hit in placed if not pts)
    print("%s: %d host mesh records, %d vertices; %d world instances placed (%d models, %d without a mesh), %d other "
          "model records" % (os.path.basename(args.frame), len(host), nv, len(placed), len(models), empty, other))
    print("  host vertex -> nearest placed vertex: %d matched (%.2f%% within %g units); units median %.3g, 99%% %.3g, "
          "max %.3g; pixels median %.3g, 99.9%% %.3g, max %.3g" %
          (len(dist), 100.0 * sum(1 for d in dist if d <= tol) / max(1, len(dist)), tol, q(dist, 0.5),
           q(dist, 0.99), dist[-1] if dist else 0, q(pix, 0.5), q(pix, 0.999), pix[-1] if pix else 0))
    print("  %d host vertices with no placed vertex within %g units (models %s); placed instances the host drew "
          "whole (99%% of vertices): %d of %d" % (unmatched, cell, " ".join("%x" % r for r in sorted(unmatched_rids))
                                                   or "-", full, len(placed) - empty))


def cmd_section(args, disc):
    w = World(disc)
    w.build_index()
    sec = args.section_id
    scene = Mesh()
    textures, names = {}, {}
    n = 0
    tcache = {}
    for pg in range(len(w.page_offsets)):
        for t, rid, o, sz in w.blocks(pg):
            if t != 3 or (rid & 0xFF) != sec:
                continue
            inst = w.page(pg)[o:o + sz]
            mrid = struct.unpack_from("<I", inst, 0x80)[0]
            try:
                mesh, model, mats = decode_world_model(w, mrid, inst)
            except (KeyError, ValueError) as e:
                print("instance 0x%X: model 0x%X: %s" % (rid, mrid, e), file=sys.stderr)
                continue
            xf = instance_transform(inst)
            mesh = mesh.transformed(xf)
            remap = {}
            for k, rec in mats.items():
                if rec is None:
                    continue
                key = rec[0]
                remap[k] = key
                names[key] = "tex%d" % key
                if not args.no_tex and key >= 0 and key not in textures:
                    img = world_texture(w, key, tcache)
                    if img:
                        textures[key] = img
            mesh.tris = [(a, b, c, remap.get(m, m)) for a, b, c, m in mesh.tris]
            scene.extend(mesh)
            n += 1
            if args.max and n >= args.max:
                break
        if args.max and n >= args.max:
            break
    print("section %d: %d instances" % (sec, n))
    emit(args, "section_%d" % sec, scene, textures, names)


def cmd_char_list(args, disc):
    big = disc.read("DATA/CHAR/MDLPS2.BIG")
    for n, d in tc.big_members(big):
        if args.pattern and not fnmatch.fnmatch(n.lower(), args.pattern.lower()):
            continue
        cookie, parts = mpf_parts(d)
        print("%s: cookie %d, parts %s" % (n, cookie, ", ".join(p[0] for p in parts)))


def cmd_char(args, disc):
    overrides = dict(x.split("=", 1) for x in (args.tex or []))
    if args.txp:
        overrides["__txp"] = args.txp.upper()
    scene = Mesh()
    textures, names, cache = {}, {}, {}
    for spec in args.members:
        member, _, part = spec.partition(":")
        d = disc.member("DATA/CHAR/MDLPS2.BIG", member)
        cookie, parts = mpf_parts(d)
        idx = 0
        if part:
            idx = int(part) if part.isdigit() else [p[0] for p in parts].index(part)
        pname, h, bo = parts[idx]
        u = mpf_unpack(d, h, bo)
        mesh, chunk_names, bones = decode_mpf_part(u, h)
        key0 = len(names)
        remap = {}
        for c, nm in enumerate(chunk_names):
            remap[c] = key0 + c
            names[key0 + c] = "%s_%s" % (pname, nm)
            if not args.no_tex:
                img = char_texture(disc, member, nm, overrides, cache)
                if img:
                    textures[key0 + c] = img
        mesh.tris = [(a, b, c, remap[m]) for a, b, c, m in mesh.tris]
        print("%s:%s: %d chunks (%s), bone refs %s" % (member, pname, len(chunk_names), ",".join(chunk_names),
                                                    sorted({b for b, _ in bones})[:8]))
        scene.extend(mesh)
    label = "char_" + "+".join(s.split(".")[0].split(":")[0] for s in args.members)[:80]
    emit(args, label, scene, textures, names)


# ------------------------------------------------------------------------------------------------ self-test

def selftest():
    """Synthetic packets (no game data): a world batch through the patcher, DMA walker, VIF masks and the decoder;
    a character batch through the STCYCL 3,1 interleave."""
    ok = True
    # --- world: one REF pair, model chain, then RET
    n = 4
    hdr = struct.pack("<4I", 0x8000 | n, 0x302E4000, 0x412, 0) + struct.pack("<4I", 1, 0, n, 0)
    pos = [(16384, -16384, 0), (-32768, 0, 8192), (0, 32767, -8192), (100, 200, 300)]
    uv = [(0x1000, 0), (0, 0x1000), (0x800, 0x800), (0, 0)]
    nrm = [(0, 0, 32767)] * n

    def vif(*w):
        return list(w)
    w1 = vif(0x01000101, 0x05000000, 0x30000000, 0x3F800000, 0x3F800000, 0x3F800000, 0x3F800000, 0x04000000)
    w1 += [0x6C028000 | 0x1B] + list(struct.unpack("<8I", hdr))
    w1 += [0x66018000 | 0x1D, n]                                     # V2-8: strip length n
    w1 += [0x20000000, 0x50505050, 0x75008000 | (0x1E + n) | (n << 16)]
    w1 += list(struct.unpack("<%dI" % n, b"".join(struct.pack("<hh", *t) for t in uv)))
    w1 += [0x20000000, 0x40404040, 0x79008000 | 0x1E | (n << 16)]
    raw = b"".join(struct.pack("<hhh", *p) for p in pos)
    raw += b"\0" * (-len(raw) % 4)
    w1 += list(struct.unpack("<%dI" % (len(raw) // 4), raw))
    w1 += [0] * (-len(w1) % 4)
    w2 = [0x20000000, 0x40404040, 0x79008000 | (0x1E + 2 * n) | (n << 16)]
    raw = b"".join(struct.pack("<hhh", *t) for t in nrm)
    raw += b"\0" * (-len(raw) % 4)
    w2 += list(struct.unpack("<%dI" % (len(raw) // 4), raw))
    w2 += [0] * (-len(w2) % 4)
    w2 += [0x20000000, 0, 0xDEADBEEF, 0x04000001]
    d1 = struct.pack("<%dI" % len(w1), *w1)
    d2 = struct.pack("<%dI" % len(w2), *w2)
    model = bytearray(0x40) + d1 + d2
    tags = struct.pack("<QQ", (0x40 << 32) | 0x30000000 | (len(d1) // 16), 0)
    tags += struct.pack("<QQ", ((0x40 + len(d1)) << 32) | 0x30000000 | (len(d2) // 16), 0)
    tags += struct.pack("<QQ", 0x60000000, 0)
    model[0:len(tags)] = tags
    sp = Space()
    sp.add(VA_SHARED, shared_packets())
    sp.add(VA_MODEL, model)
    patch_submesh_chain(sp, VA_MODEL, VA_MODEL, False)
    got = Mesh()
    seen = []
    v = Vif(lambda vf, e: (seen.append(e), read_chain3_batch(vf, e, 0, got, (2.0, 4.0, 8.0))))
    v.run(dma_words(sp, VA_MODEL))
    exp = [(p[0] / 32768 * 2, p[1] / 32768 * 4, p[2] / 32768 * 8) for p in pos]
    good = seen == [0x2270] and got.v == exp and got.vt[0] == (1.0, 0.0) and got.vn[0] == (0.0, 0.0, 32767 / 32768) \
        and len(got.tris) == 2 and got.tris[1][:3] == (2, 1, 3)
    print("%s world batch: patch (MSCAL 0x2270), DMA, VIF masks, layout" % ("ok  " if good else "FAIL"))
    ok &= good
    # --- character: STCYCL 3,1 interleave, masked rows
    n = 3
    w = [0x01000101, 0x6C038000]
    w += [0x8000 | n, 0x302E4000, 0x412, 0, 1, 0x11, 0x75, n, n, 0, 0, 0]
    w += [0x01000103, 0x6D008003 | (n << 16)]
    raw = b"".join(struct.pack("<hhhh", 0x100 * k, 0x200, 0x11, 0x75) for k in range(n))
    w += list(struct.unpack("<%dI" % (len(raw) // 4), raw))
    w += [0x30000000, 0, 0, 0, 0x3F800000, 0x20000000, 0x40404040, 0x01000103, 0x78008005 | (n << 16)]
    raw = b"".join(struct.pack("<3f", k, 2.0 * k, -k) for k in range(n))
    w += list(struct.unpack("<%dI" % (len(raw) // 4), raw))
    w += [0x14000000]
    got = Mesh()
    bones = []
    v = Vif(lambda vf, e: read_chain6_batch(vf, 0, got, bones))
    v.run(w)
    good = got.v == [(0.0, 0.0, -0.0), (1.0, 2.0, -1.0), (2.0, 4.0, -2.0)] \
        and got.vt[1] == (0x100 / 4096, 0x200 / 4096) \
        and bones[0] == (0x11, 0x75) and len(got.tris) == 1 and v.q(5)[3] == 0x3F800000
    print("%s character batch: STCYCL 3,1, STROW / STMASK w, layout" % ("ok  " if good else "FAIL"))
    ok &= good
    return ok


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--disc", help="directory holding DATA/")
    ap.add_argument("--iso", help="the user's disc image")
    ap.add_argument("-o", "--out", default=None, help="output directory (scratch only)")
    ap.add_argument("--view", default="35,20")
    ap.add_argument("--size", type=int, default=512)
    ap.add_argument("--no-png", action="store_true")
    ap.add_argument("--no-obj", action="store_true")
    ap.add_argument("--no-tex", action="store_true")
    ap.add_argument("--selftest", action="store_true")
    sub = ap.add_subparsers(dest="cmd")
    p = sub.add_parser("world-list")
    p.add_argument("--section", type=int)
    p = sub.add_parser("world")
    p.add_argument("rid")
    p.add_argument("--inst", type=int)
    p = sub.add_parser("section")
    p.add_argument("section_id", type=int)
    p.add_argument("--max", type=int)
    p = sub.add_parser("frame", help="host mesh records (SSX3_FRAME_MESHVERTS frame file) vs this tool's placement")
    p.add_argument("frame")
    p.add_argument("--tol", type=float, default=0.5, help="world units for a vertex to count as drawn")
    p = sub.add_parser("char-list")
    p.add_argument("pattern", nargs="?")
    p = sub.add_parser("char")
    p.add_argument("members", nargs="+")
    p.add_argument("--tex", action="append", help="NAME=MEMBER.ssh texture override")
    p.add_argument("--txp", help="texture archive (e.g. ELISETXP) instead of the one the member's rider prefix picks")
    args = ap.parse_args()
    if args.selftest:
        sys.exit(0 if selftest() else 1)
    if not args.cmd:
        ap.error("a command is required")
    if not (args.disc or args.iso):
        ap.error("--disc or --iso is required")
    if args.cmd in ("world", "section", "char") and not args.out:
        ap.error("-o OUTDIR is required")
    disc = Disc(args.disc, args.iso)
    {"world-list": cmd_world_list, "world": cmd_world, "section": cmd_section, "char-list": cmd_char_list,
     "char": cmd_char, "frame": cmd_frame}[args.cmd](args, disc)


if __name__ == "__main__":
    main()
