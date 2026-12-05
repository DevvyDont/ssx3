#!/usr/bin/env python3
"""Track import round F1: a decoder for SSX 3's world files, <world>.sdb and <world>.ssb (notes/tracks/FORMAT.md).

    python3 -I tools/tracks/sdb.py (--iso ISO | --big BIG | --sdb SDB --ssb SSB) COMMAND [args]

COMMAND is one of:
    info                    the header and the totals
    sections                the section table (name, BSP, global hull, per-type counts)
    pages [--section NAME]  each hull page: owner, global / tree, chunks, blocks, kinds, sizes
    blocks --section NAME   the blocks of a section's global page (type, RID, size)
    types --section NAME    the per-section tables (types 13, 14, 15, 18, 22) of a section, decoded
    check [--subset]        every claim of FORMAT.md, checked; round trips; exits 1 on a failure. --subset: a
                            repacked world (tools/tracks/repack.py): the shared images and light pages present are a
                            subset of the header's counts, stub hulls share one empty page

--iso reads /DATA/WORLDS/BAM.BIG from the user's own SSX 3 (NTSC-U) image, read only; --big reads a BIGF file;
--sdb / --ssb read loose members. Nothing is written: the tool prints. Its output describes game data: keep dumps in
scratch or a gitignored folder (builds/x/...), never in git.

Layout (cWorldCache::init, cWorldView::init: src/world/worldcache.cpp):
    sdb = tStreamDataHeader (0x50) + tBxSection[m_uiNumSections] (0x58 each) + zero pad to 16
          + tBxBSPNode[m_uiNumBSPNodes] (0x60 each) + tBxBSPHull[m_uiNumBSPHulls] (0x44 each)
    ssb = one page per hull, in hull order; a page = 0x8000-byte chunks tagged CBXS, the last one CEND, each an 8-byte
          header (tag, chunk size) and a RefPack stream; a page's decompressed chunks concatenate into blocks of
          (type byte, 24-bit size, tResourceID) + data (cStreamMan::processChunk, src/world/streamman.cpp)
"""
import argparse
import collections
import struct
import sys

SECTOR = 2048
SOURCE = "/DATA/WORLDS/BAM.BIG"

TYPE_NAMES = [  # eBxStreamDataType (include/world/worldcache.h), On Tour's names
    "Material", "Patch", "Model", "Instance", "ParticleModel", "ParticleInstance", "RealTimeLight", "HaloLight",
    "Spline", "Image", "LightPage", "VisCurtain", "CollideModel", "IcePick", "AIPath", "WorldPainter", "ColdSpell",
    "CameraFile", "NISTable", "Mission", "AudioBank", "Radar", "Avalanche", "ModelBuffer", "RGBBuffer",
    "CoordBuffer", "NormalBuffer", "UVBuffer"]
NUM_TYPES = 28
COUNTED_TYPES = 13      # tBxBSPHull counts and sizes cover types 0..12 only (FORMAT.md section 2.4)
SHARED = 0xFF           # cWorldCache::kSharedBank: the RID section byte of the shared table
COOKIE = 0x3800         # tStreamDataHeader::kCookie (isValidMap: the first halfword)
BIND_IDS = 1500         # cTextureMan's bound texture ids 0..1499 (include/render/bxps2tex.h)
CHUNK = 0x8000          # every retail chunk; cStreamMan reads by the chunk header's size
DECOMP_MAX = 0x14000    # cStreamMan's "cStreamMan DECOMPRESS" buffer: one chunk's decompressed size at most
MAX_SECTIONS = 64       # cWorldMemoryMan::m_pSectionAllocator[64], cWorldView::mp_SectionState[64]
MAX_HULLS = 256         # cWorldCache::m_HullPages[256]
AVALANCHE_MAGIC = 0x2BEEF00   # cAvalanche::kFileMagic
WP_VERSION = 16               # tWPHeader::kVersion
WS_COOKIE = 0x1000            # tScriptFileHeader::kCookie (type 16's first halfword)

HDR = struct.Struct("<4sIIIII28h")      # tStreamDataHeader (include/world/worldview.h)
SEC = struct.Struct("<16siiiI28h")      # tBxSection: name, tBxBSPHeader (nodes, hulls, global hull, root), m_iTable
NODE = struct.Struct("<20I3iI")         # tBxBSPNode: 5 x t4Vector (raw float bits), in / out child, hull, pad
HULL = struct.Struct("<HHiI28H")        # tBxBSPHull: m_uiNumChunk, m_uiHullIndex, m_iStreamOffset, total, counts
BLOCK = struct.Struct("<II")            # a block header: type | size << 8, tResourceID


def rid_str(rid):
    """A tResourceID as section:index (section 0xFF = shared); -1 = tResourceID::Invalid()."""
    if rid == 0xFFFFFFFF:
        return "-1"
    return "%s:%d" % ("sh" if rid & 0xFF == SHARED else str(rid & 0xFF), rid >> 8)


def f32(bits):
    return struct.unpack("<f", struct.pack("<I", bits))[0]


# ---- sources ----------------------------------------------------------------------------------------------------

def iso_extent(path, want):
    """The (offset, size) of file WANT ("/DIR/NAME.EXT") in the ISO 9660 image at PATH."""
    with open(path, "rb") as iso:
        def read(lsn, n):
            iso.seek(lsn * SECTOR)
            return iso.read(n)
        pvd = read(16, SECTOR)
        if pvd[1:6] != b"CD001":
            sys.exit("sdb: not an ISO 9660 image")
        lsn, size = struct.unpack_from("<I", pvd, 158)[0], struct.unpack_from("<I", pvd, 166)[0]
        for part in want.strip("/").split("/"):
            buf, at, found = read(lsn, size), 0, None
            while at < size:
                n = buf[at]
                if n == 0:
                    at = (at // SECTOR + 1) * SECTOR
                    continue
                name = buf[at + 33:at + 33 + buf[at + 32]].decode("latin-1").split(";")[0].rstrip(".")
                if name.upper() == part.upper():
                    found = struct.unpack_from("<I", buf, at + 2)[0], struct.unpack_from("<I", buf, at + 10)[0]
                    break
                at += n
            if not found:
                sys.exit("sdb: %s not in the image" % want)
            lsn, size = found
    return lsn * SECTOR, size


def big_members(big):
    """BIGF directory: {lower-case member base name: bytes}."""
    if big[:4] != b"BIGF":
        sys.exit("sdb: not a BIGF big file")
    count = struct.unpack_from(">I", big, 8)[0]
    out, o = {}, 16
    for _ in range(count):
        off, size = struct.unpack_from(">II", big, o)
        end = big.index(b"\0", o + 8)
        out[big[o + 8:end].decode("latin-1").split("/")[-1].lower()] = big[off:off + size]
        o = end + 1
    return out


def load(args):
    if args.iso or args.big:
        if args.iso:
            off, size = iso_extent(args.iso, SOURCE)
            with open(args.iso, "rb") as f:
                f.seek(off)
                big = f.read(size)
        else:
            big = open(args.big, "rb").read()
        m = big_members(big)
        sdb = [v for k, v in m.items() if k.endswith(".sdb")]
        ssb = [v for k, v in m.items() if k.endswith(".ssb")]
        if len(sdb) != 1 or len(ssb) != 1:
            sys.exit("sdb: the big has no single .sdb / .ssb pair")
        return sdb[0], ssb[0]
    if not (args.sdb and args.ssb):
        sys.exit("sdb: need --iso, --big, or --sdb and --ssb")
    return open(args.sdb, "rb").read(), open(args.ssb, "rb").read()


# ---- RefPack ----------------------------------------------------------------------------------------------------

def refpack_decode(d, p=0):
    """EA RefPack (the game's unpack): header 0x10 / 0x90 (| 1: a compressed size follows), 0xFB, the size."""
    b0 = d[p]
    if d[p + 1] != 0xFB:
        raise ValueError("not RefPack at 0x%X" % p)
    n = 4 if b0 & 0x80 else 3
    p += 2 + (n if b0 & 1 else 0)
    usize = int.from_bytes(d[p:p + n], "big")
    p += n
    out = bytearray()
    while True:
        c = d[p]
        if c < 0x80:
            c1 = d[p + 1]
            p += 2
            plain, ln, off = c & 3, ((c & 0x1C) >> 2) + 3, ((c & 0x60) << 3) + c1 + 1
        elif c < 0xC0:
            c1, c2 = d[p + 1], d[p + 2]
            p += 3
            plain, ln, off = (c1 >> 6) & 3, (c & 0x3F) + 4, ((c1 & 0x3F) << 8) + c2 + 1
        elif c < 0xE0:
            c1, c2, c3 = d[p + 1], d[p + 2], d[p + 3]
            p += 4
            plain, ln, off = c & 3, ((c & 0x0C) << 6) + c3 + 5, ((c & 0x10) << 12) + (c1 << 8) + c2 + 1
        elif c < 0xFC:
            p += 1
            plain, ln, off = ((c & 0x1F) << 2) + 4, 0, 0
        else:
            p += 1
            out += d[p:p + (c & 3)]
            p += c & 3
            break
        out += d[p:p + plain]
        p += plain
        if off > len(out):
            raise ValueError("RefPack back reference before the start")
        for _ in range(ln):
            out.append(out[-off])
    if len(out) != usize:
        raise ValueError("RefPack size %d != %d" % (len(out), usize))
    return bytes(out), p


# ---- sdb --------------------------------------------------------------------------------------------------------

class Sdb:
    """The section database: decoded field by field, encode() rebuilds the bytes."""

    def __init__(self, data):
        self.raw = data
        (self.cookie, self.checksum, ns, nn, nh, self.p_section, *tab) = HDR.unpack_from(data, 0)
        self.table = list(tab)                  # m_iTable: per-type slot counts of the shared table
        self.sections = []
        for i in range(ns):
            name, nnod, nhul, gh, root, *t = SEC.unpack_from(data, HDR.size + i * SEC.size)
            self.sections.append(dict(name=name, nodes=nnod, hulls=nhul, global_hull=gh, root=root, table=list(t)))
        end = HDR.size + ns * SEC.size
        self.node_off = (end + 15) & ~15        # cWorldView::init: the nodes start 16-aligned
        self.pad = data[end:self.node_off]
        self.nodes = [list(NODE.unpack_from(data, self.node_off + i * NODE.size)) for i in range(nn)]
        self.hull_off = self.node_off + nn * NODE.size
        self.hulls = []
        for i in range(nh):
            nc, hi, so, tot, *cnt = HULL.unpack_from(data, self.hull_off + i * HULL.size)
            self.hulls.append(dict(blocks=nc, index=hi, offset=so, total=tot, counts=list(cnt)))
        self.end = self.hull_off + nh * HULL.size
        self.tail = data[self.end:]

    def name(self, i):
        return self.sections[i]["name"].split(b"\0")[0].decode("latin-1")

    def encode(self, hulls=None, tables=None, shared=None):
        """The file's bytes; HULLS / TABLES (per section) / SHARED replace the decoded ones when given."""
        out = bytearray(HDR.pack(self.cookie, self.checksum, len(self.sections), len(self.nodes), len(self.hulls),
                                 self.p_section, *(shared if shared is not None else self.table)))
        for i, s in enumerate(self.sections):
            t = tables[i] if tables is not None else s["table"]
            out += SEC.pack(s["name"], s["nodes"], s["hulls"], s["global_hull"], s["root"], *t)
        out += self.pad
        for n in self.nodes:
            out += NODE.pack(*n)
        for h in (hulls if hulls is not None else self.hulls):
            out += HULL.pack(h["blocks"], h["index"], h["offset"], h["total"], *h["counts"])
        return bytes(out + self.tail)

    def tree(self, s):
        """(nodes reached from section S's root, hulls those nodes reference)."""
        seen, hulls, todo = set(), set(), [self.sections[s]["root"]]
        while todo:
            x = todo.pop()
            if x in seen:
                continue
            seen.add(x)
            ic, oc, hu = self.nodes[x][20:23]
            if hu >= 0:
                hulls.add(hu)
            todo += [c for c in (ic, oc) if c >= 0]
        return seen, hulls

    def owner(self):
        """{hull: (section, 'G' global or 'T' tree)}."""
        own = {}
        for s, sec in enumerate(self.sections):
            own[sec["global_hull"]] = (s, "G")
            for h in self.tree(s)[1]:
                own.setdefault(h, (s, "T"))
        return own


# ---- ssb --------------------------------------------------------------------------------------------------------

class Ssb:
    """The stream: chunks, pages (a page ends with its CEND chunk), decompressed pages, blocks."""

    def __init__(self, data):
        self.raw = data
        self.chunks = []        # (offset, tag, size)
        self.pages = []         # [first chunk, end chunk)
        o, first = 0, 0
        while o < len(data):
            tag, size = data[o:o + 4], struct.unpack_from("<I", data, o + 4)[0]
            if tag not in (b"CBXS", b"CEND") or size < 8:
                raise ValueError("bad chunk at 0x%X" % o)
            self.chunks.append((o, tag, size))
            o += size
            if tag == b"CEND":
                self.pages.append((first, len(self.chunks)))
                first = len(self.chunks)
        if first != len(self.chunks):
            raise ValueError("the stream ends inside a page")
        self.cache = {}

    def page_offset(self, pg):
        return self.chunks[self.pages[pg][0]][0]

    def chunk_payload(self, i):
        """(decompressed bytes, RefPack bytes used, chunk size)."""
        o, tag, size = self.chunks[i]
        data, end = refpack_decode(self.raw, o + 8)
        return data, end - (o + 8), size

    def page(self, pg):
        if pg not in self.cache:
            a, b = self.pages[pg]
            self.cache = {pg: b"".join(self.chunk_payload(i)[0] for i in range(a, b))}
        return self.cache[pg]

    def encode(self):
        """The stream rebuilt from its chunks (the envelope round trip)."""
        return b"".join(self.raw[o:o + size] for o, tag, size in self.chunks)


def parse_blocks(page):
    """[(type, rid, data offset, size)] of a decompressed page."""
    out, o = [], 0
    while o + 8 <= len(page):
        word, rid = BLOCK.unpack_from(page, o)
        size = word >> 8
        out.append((word & 0xFF, rid, o + 8, size))
        o += 8 + size
    if o != len(page):
        raise ValueError("page ends inside a block")
    return out


def encode_blocks(page, blocks):
    """The decompressed page rebuilt from its parsed blocks (the block round trip)."""
    return b"".join(BLOCK.pack(t | sz << 8, rid) + page[o:o + sz] for t, rid, o, sz in blocks)


def hull_from_blocks(index, offset, blocks):
    """A tBxBSPHull regenerated from a page's blocks (FORMAT.md section 2.4)."""
    counts = [0] * NUM_TYPES
    total = 0
    for t, rid, o, sz in blocks:
        if t < COUNTED_TYPES:
            counts[t] += 1
            total += 8 + sz
    return dict(blocks=len(blocks), index=index, offset=offset, total=total, counts=counts)


class World:
    def __init__(self, sdb, ssb):
        self.sdb = Sdb(sdb)
        self.ssb = Ssb(ssb)
        self._blocks = {}
        self._at = None

    def hull_page(self, h):
        """The page hull H names: the page that starts at its stream offset (hull i = page i on the disc; a repack's
        stub hulls share one empty page). KeyError when no page starts there."""
        if self._at is None:
            self._at = {self.ssb.page_offset(p): p for p in range(len(self.ssb.pages))}
        return self._at[self.sdb.hulls[h]["offset"]]

    def blocks(self, pg):
        if pg not in self._blocks:
            self._blocks[pg] = parse_blocks(self.ssb.page(pg))
        return self._blocks[pg]

    def all_blocks(self):
        """Walks every page once: {page: blocks}; keeps no page data."""
        return {pg: self.blocks(pg) for pg in range(len(self.ssb.pages))}

    def section_index(self, name):
        for i in range(len(self.sdb.sections)):
            if self.sdb.name(i) == name.upper():
                return i
        sys.exit("sdb: no section %s" % name)

    def block_data(self, pg, blk):
        t, rid, o, sz = blk
        return self.ssb.page(pg)[o:o + sz]


# ---- per-section tables -----------------------------------------------------------------------------------------

def t13_decode(d):
    """IcePick (world audio file): func_002B6B50 / cWorldSound::DesolveAudioFile. +0 a byte that must be 0 (else the
    file is ignored), +0xC the tInstanceAudio count, +0x10 the 0x18-byte records (+0xC an instance RID or -1, +0x10 an
    offset into the file), then the data the offsets point at."""
    if not d:
        return None
    n = struct.unpack_from("<i", d, 0xC)[0]
    recs = [struct.unpack_from("<6I", d, 0x10 + i * 0x18) for i in range(max(n, 0))]
    return dict(flag=d[0], head=d[:0x10], count=n, records=recs, tail=d[0x10 + 0x18 * max(n, 0):])


def t13_encode(v):
    return v["head"] + b"".join(struct.pack("<6I", *r) for r in v["records"]) + v["tail"]


def t15_decode(d):
    """WorldPainter: tWPHeader (version 16, layer count), then one offset per layer (-1 = none), then the layers
    (cWorldPainterSection::resolve)."""
    if not d:
        return None
    ver, n = struct.unpack_from("<ii", d, 0)
    offs = list(struct.unpack_from("<%di" % n, d, 8)) if ver == WP_VERSION else []
    return dict(version=ver, layers=n, offsets=offs, rest=d[8 + 4 * len(offs):])


def t15_encode(v):
    return struct.pack("<ii", v["version"], v["layers"]) + struct.pack("<%di" % len(v["offsets"]), *v["offsets"]) \
        + v["rest"]


def t18_decode(d):
    """NISTable / anchor table: one instance RID (or -1) per anchor object slot
    (cSSXScriptEngine::FillOrientationFromObjectOrientationInfo indexes it by slot)."""
    if not d:
        return None
    n = len(d) // 4
    return list(struct.unpack("<%dI" % n, d[:4 * n])) + ([d[4 * n:]] if len(d) % 4 else [])


def t18_encode(v):
    words = [x for x in v if isinstance(x, int)]
    return struct.pack("<%dI" % len(words), *words) + b"".join(x for x in v if isinstance(x, bytes))


def t22_decode(d):
    """Avalanche: the cookie 0x2BEEF00, a word, then a cursor stream whose layout follows the avalanche list the scripts
    build (cAvalanche::resolveDataPointers); not self-describing."""
    if not d:
        return None
    magic, word = struct.unpack_from("<II", d, 0)
    return dict(magic=magic, word=word, rest=d[8:])


def t22_encode(v):
    return struct.pack("<II", v["magic"], v["word"]) + v["rest"]


def t14_decode(d):
    """AIPath (the path file cPathSys::resolvePaths reads): a header word, then the AI paths, track paths and
    checkpoints (not decoded here), then the start points (cPathSys::loadStartpoints): a count and 0x28-byte records
    (Arg, the file's UID word, Pos, Dir, AI path index, track path index), which end the file. The table is found from
    the end: the largest count N whose records all carry a UID that kPathStartToUID {-1, 0, 1} maps (UID 0 = type 1
    Default, UID 1 = type 2 Session)."""
    if not d:
        return None
    starts, at = [], None
    for n in range((len(d) - 4) // 0x28, 0, -1):
        o = len(d) - 4 - 0x28 * n
        if struct.unpack_from("<i", d, o)[0] != n:
            continue
        recs = [struct.unpack_from("<ii6fii", d, o + 4 + 0x28 * k) for k in range(n)]
        if all(r[1] in (0, 1) for r in recs):
            starts, at = recs, o
            break
    return dict(header=struct.unpack_from("<I", d, 0)[0], size=len(d), start_table=at, starts=starts)


START_TYPE = {0: 1, 1: 2}   # the file's UID word -> tPathStartType (kPathStartToUID = {-1, 0, 1})


CODECS = {13: (t13_decode, t13_encode), 15: (t15_decode, t15_encode), 18: (t18_decode, t18_encode),
          22: (t22_decode, t22_encode)}


# ---- commands ---------------------------------------------------------------------------------------------------

def cmd_info(w, args):
    s = w.sdb
    print("cookie %s (halfword 0x%04X), checksum 0x%08X, sections %d, BSP nodes %d, hulls %d" % (
        s.cookie.hex(), struct.unpack("<H", s.cookie[:2])[0], s.checksum, len(s.sections), len(s.nodes),
        len(s.hulls)))
    print("layout: header 0x0, sections 0x50, pad %d, nodes 0x%X, hulls 0x%X, end 0x%X (file %d bytes)" % (
        len(s.pad), s.node_off, s.hull_off, s.end, len(s.raw)))
    print("shared table: %s" % ", ".join("%s %d" % (TYPE_NAMES[t], v) for t, v in enumerate(s.table) if v))
    print("texture ids: images 0..%d, light pages %d..%d (bound ids end at %d)" % (
        s.table[9] - 1, s.table[9], s.table[9] + s.table[10] - 1, BIND_IDS - 1))
    print("stream: %d bytes, %d chunks, %d pages" % (len(w.ssb.raw), len(w.ssb.chunks), len(w.ssb.pages)))


def cmd_sections(w, args):
    s = w.sdb
    print("  # name         nodes hulls global root  counts (type:n)")
    for i, sec in enumerate(s.sections):
        counts = " ".join("%d:%d" % (t, v) for t, v in enumerate(sec["table"]) if v)
        print("%3d %-12s %5d %5d %6d %4d  %s" % (i, s.name(i), sec["nodes"], sec["hulls"], sec["global_hull"],
                                                sec["root"], counts))


def cmd_pages(w, args):
    own = w.sdb.owner()
    want = w.section_index(args.section) if args.section else None
    print("hull owner       kind chunks blocks  decoded  kinds (section:type:n)")
    for h in range(len(w.sdb.hulls)):
        s, kind = own.get(h, (-1, "?"))
        if want is not None and s != want:
            continue
        pg = w.hull_page(h)
        a, b = w.ssb.pages[pg]
        bl = w.blocks(pg)
        kinds = collections.Counter(("sh" if r & 0xFF == SHARED else str(r & 0xFF), t) for t, r, o, z in bl)
        print("%4d %-12s %s %6d %6d %8d  %s" % (h, w.sdb.name(s), kind, b - a, len(bl), len(w.ssb.page(pg)),
                                              " ".join("%s:%d:%d" % (k[0], k[1], v) for k, v in sorted(kinds.items()))))


def cmd_blocks(w, args):
    s = w.section_index(args.section)
    pg = w.hull_page(w.sdb.sections[s]["global_hull"])
    for t, rid, o, sz in w.blocks(pg):
        if args.type is None or t == args.type:
            print("%2d %-16s %-10s %8d" % (t, TYPE_NAMES[t], rid_str(rid), sz))


def cmd_types(w, args):
    s = w.section_index(args.section)
    pg = w.hull_page(w.sdb.sections[s]["global_hull"])
    sec = w.sdb.sections[s]
    for blk in w.blocks(pg):
        t, rid = blk[0], blk[1]
        if t not in (13, 14, 15, 18, 22):
            continue
        d = w.block_data(pg, blk)
        head = "type %d %s %s, %d bytes:" % (t, TYPE_NAMES[t], rid_str(rid), len(d))
        if not d:
            print(head, "empty (resolved with no data)")
        elif t == 13:
            v = t13_decode(d)
            rids = [r[3] for r in v["records"]]
            linked = sum(1 for r in rids if r != 0xFFFFFFFF)
            secs = collections.Counter(r & 0xFF for r in rids if r != 0xFFFFFFFF)
            print(head, "flag %d, %d records (%d with an instance; sections %s), tail %d bytes" % (
                v["flag"], v["count"], linked, dict(secs), len(v["tail"])))
        elif t == 14:
            v = t14_decode(d)
            print(head, "path file header 0x%08X; start-point table at +%s, %d points:" % (
                v["header"], v["start_table"], len(v["starts"])))
            for k, r in enumerate(v["starts"]):
                print("    +%d type %d arg %d pos (%.0f, %.0f, %.0f) dir (%.2f, %.2f, %.2f) AI path %d "
                      "track path %d" % (v["start_table"] + 4 + 0x28 * k, START_TYPE[r[1]], r[0], *r[2:]))
        elif t == 15:
            v = t15_decode(d)
            print(head, "version %d, %d layers, offsets %s" % (v["version"], v["layers"], v["offsets"]))
        elif t == 18:
            v = t18_decode(d)
            print(head, " ".join("%d=%s" % (i, rid_str(x)) for i, x in enumerate(v) if isinstance(x, int)
                                 and x != 0xFFFFFFFF), "(other slots -1; %d slots)" % len(v))
        elif t == 22:
            v = t22_decode(d)
            print(head, "magic 0x%X, word %d, %d more bytes" % (v["magic"], v["word"], len(v["rest"])))
    print("section counts for types 13-22: %s" % sec["table"][13:23])


class Checker:
    def __init__(self):
        self.failed = 0

    def __call__(self, ok, what):
        print("%s %s" % ("ok  " if ok else "FAIL", what))
        if not ok:
            self.failed += 1


def cmd_check(w, args):
    c = Checker()
    s, ssb = w.sdb, w.ssb
    sub = args.subset
    ns, nn, nh = len(s.sections), len(s.nodes), len(s.hulls)
    # 1. the sdb's layout and round trip
    c(struct.unpack("<H", s.cookie[:2])[0] == COOKIE, "sdb cookie halfword 0x%04X" % COOKIE)
    c(s.p_section == 0, "m_pSection is 0 in the file (cWorldCache::init fixes it up)")
    c(s.pad == bytes(len(s.pad)), "the %d bytes between the sections and the 16-aligned nodes are zero" % len(s.pad))
    c(not s.tail, "the hulls end the file (0x%X = %d bytes)" % (s.end, len(s.raw)))
    c(s.encode() == s.raw, "sdb round trip: decode -> encode byte-identical")
    c(ns <= MAX_SECTIONS and nh <= MAX_HULLS, "%d sections <= %d, %d hulls <= %d" % (ns, MAX_SECTIONS, nh, MAX_HULLS))
    # 2. the BSP: per-section node ranges, trees, hull ownership
    cur, ranges_ok, counts_ok = 0, True, True
    for i, sec in enumerate(s.sections):
        nodes, hulls = s.tree(i)
        ranges_ok &= nodes == set(range(cur, cur + sec["nodes"])) and sec["root"] == cur
        counts_ok &= sec["hulls"] == len(hulls) + 1 and sec["global_hull"] not in hulls
        cur += sec["nodes"]
    c(ranges_ok and cur == nn, "each section's nodes are a contiguous run from its root, in section order")
    c(counts_ok, "a section's hull count = its tree's hulls + its global hull (never in the tree)")
    own = s.owner()
    refs = collections.Counter([sec["global_hull"] for sec in s.sections]
                               + [n[22] for n in s.nodes if n[22] >= 0])
    c(sorted(own) == list(range(nh)) and max(refs.values()) == 1, "every hull belongs to one section, once")
    c(all(n[23] == 0 for n in s.nodes), "node word 0x5C (pad) is 0")
    c(all(n[3] == n[7] == 0x3F800000 for n in s.nodes), "node box min / max w = 1.0")
    # 3. the stream envelope
    c(ssb.encode() == ssb.raw, "ssb envelope round trip: chunks re-concatenated byte-identical")
    try:
        hp = [w.hull_page(i) for i in range(nh)]
    except KeyError:
        hp = None
    if sub:
        c(hp is not None and sorted(set(hp)) == list(range(len(ssb.pages))),
          "subset: every hull starts a page and every page is a hull's (%d pages, %d hulls)" % (len(ssb.pages), nh))
    else:
        c(len(ssb.pages) == nh and hp == list(range(nh)), "one page per hull: %d pages" % len(ssb.pages))
    if hp is None:
        print("%d check(s) failed" % c.failed)
        return 1
    c(all(size == CHUNK for o, tag, size in ssb.chunks), "every chunk is 0x%X bytes" % CHUNK)
    maxu, pad_ok, flags = 0, True, collections.Counter()
    for i, (o, tag, size) in enumerate(ssb.chunks):
        data, used, size = ssb.chunk_payload(i)
        maxu = max(maxu, len(data))
        flags[ssb.raw[o + 8]] += 1
        pad_ok &= ssb.raw[o + 8 + used:o + size] == bytes(size - 8 - used)
    c(maxu <= DECOMP_MAX, "largest decompressed chunk %d <= 0x%X (the decompress buffer)" % (maxu, DECOMP_MAX))
    c(pad_ok, "after each RefPack stream the chunk is zero-filled")
    print("     RefPack header bytes: %s" % ", ".join("0x%02X x%d" % kv for kv in sorted(flags.items())))
    # 4. pages, blocks, the hull table regenerated
    blocks = w.all_blocks()
    rt = all(encode_blocks(ssb.page(pg), blocks[pg]) == ssb.page(pg) for pg in range(len(ssb.pages)))
    c(rt, "block round trip: every page re-encoded from its blocks byte-identical")
    regen = [hull_from_blocks(i, ssb.page_offset(hp[i]), blocks[hp[i]]) for i in range(nh)]
    for key in ("index", "offset", "blocks", "total", "counts"):
        c(all(regen[i][key] == s.hulls[i][key] for i in range(nh)), "hull field %s regenerated from the ssb" % key)
    c(s.encode(hulls=regen) == s.raw, "sdb rebuilt with the regenerated hull table: byte-identical")
    # 5. RIDs, the section and shared tables
    ids = collections.defaultdict(set)
    occ = collections.Counter()
    for pg, bl in blocks.items():
        for t, rid, o, sz in bl:
            ids[(rid & 0xFF, t)].add(rid >> 8)
            occ[(rid & 0xFF, t)] += 1
    dense = all(v == set(range(len(v))) for k, v in ids.items() if not (sub and k[0] == SHARED))
    c(dense, "RID indices are dense from 0 for every (section, type)" + (" (subset: sections only)" if sub else ""))
    c(all(b < ns or b == SHARED for b, t in ids), "every RID's section byte is a section or 0xFF")
    tables = [[len(ids.get((i, t), ())) for t in range(NUM_TYPES)] for i in range(ns)]
    shared = [len(ids.get((SHARED, t), ())) for t in range(NUM_TYPES)]
    c(all(tables[i] == s.sections[i]["table"] for i in range(ns)), "section m_iTable = distinct RIDs per type")
    if sub:
        c(all(max(ids.get((SHARED, t), {-1})) < s.table[t] for t in range(NUM_TYPES)),
          "subset: the shared RIDs present (images %d, light pages %d) are below the header's counts (%d, %d)" % (
              shared[9], shared[10], s.table[9], s.table[10]))
        shared = s.table
    else:
        c(shared == s.table, "header m_iTable = distinct shared RIDs per type (images %d, light pages %d)" % (
            shared[9], shared[10]))
    c(s.encode(hulls=regen, tables=tables, shared=shared) == s.raw,
      "sdb rebuilt with regenerated hulls and tables: byte-identical")
    c(all(occ[k] == len(ids[k]) for k in ids if k[0] != SHARED), "a section's own resource is stored once")
    c(set(t for b, t in ids if b == SHARED) == {9, 10}, "the shared section holds only images and light pages")
    c(s.table[9] + s.table[10] <= BIND_IDS, "texture ids: %d images + %d light pages = %d <= %d bound ids" % (
        s.table[9], s.table[10], s.table[9] + s.table[10], BIND_IDS))
    c(max(len(bl) for bl in blocks.values()) <= 0xFFFF, "blocks per page <= 0xFFFF (cHullPage entries)")
    c(max(max(v) for v in ids.values()) <= 0x7FFF, "RID indices <= 0x7FFF (m_iTable shorts, tPageEntry halfwords)")
    # 6. pages: global pages hold the section, tree pages only shared images / light pages
    glob_ok, tree_ok, both = True, True, []
    for h in range(nh):
        bl = blocks[hp[h]]
        sec, kind = own[h]
        banks = set(r & 0xFF for t, r, o, z in bl)
        if kind == "G":
            glob_ok &= banks <= {sec, SHARED} and all(r & 0xFF == SHARED for t, r, o, z in bl if t in (9, 10))
            if SHARED in banks:
                both.append(s.name(sec))
        else:
            tree_ok &= (banks == {SHARED} or (sub and not bl)) and set(t for t, r, o, z in bl) <= {9, 10}
    c(glob_ok, "a global page holds its own section's blocks (plus shared images in %d: %s)" % (
        len(both), ", ".join(both)))
    c(tree_ok, "a tree page holds only shared images and light pages")
    c(all(sum(1 for t, r, o, z in blocks[hp[sec["global_hull"]]] if t == ty) == n
          for sec in s.sections for ty, n in ((13, 1), (14, 3), (15, 1), (16, 1), (18, 1), (20, 2), (22, 1))
          if not (sub and not blocks[hp[sec["global_hull"]]])),
      "every section has 1 x type 13, 3 x 14, 1 x 15, 1 x 16, 1 x 18, 2 x 20, 1 x 22" + (
          " (subset: stubbed sections left out)" if sub else ""))
    # 7. the per-section tables: round trips and the claims of FORMAT.md section 6
    rts = collections.Counter()
    t13_ok = t15_ok = t18_ok = t22_ok = t16_ok = True
    empty15 = empty16 = 0
    for i, sec in enumerate(s.sections):
        pg = hp[sec["global_hull"]]
        for blk in blocks[pg]:
            t = blk[0]
            d = w.block_data(pg, blk)
            if t in CODECS and d:
                dec, enc = CODECS[t]
                rts[(t, enc(dec(d)) == d)] += 1
            if t == 13:
                v = t13_decode(d)
                t13_ok &= v["flag"] == 0 and len(d) == 0x10 + 0x18 * v["count"] + len(v["tail"]) and all(
                    r[3] == 0xFFFFFFFF or (r[3] & 0xFF == i and r[3] >> 8 < sec["table"][3]) for r in v["records"])
                t13_ok &= all(0x10 + 0x18 * v["count"] <= r[4] < len(d) for r in v["records"])
            elif t == 15:
                v = t15_decode(d)
                empty15 += d == bytes(8)
                t15_ok &= d == bytes(8) or (v["version"] == WP_VERSION and v["layers"] > 0 and all(
                    o == -1 or 8 + 4 * v["layers"] <= o < len(d) for o in v["offsets"]))
            elif t == 18:
                v = t18_decode(d)
                t18_ok &= len(d) == 72 and all(x == 0xFFFFFFFF or (x & 0xFF == i and x >> 8 < sec["table"][3])
                                               for x in v)
            elif t == 22 and d:
                t22_ok &= t22_decode(d)["magic"] == AVALANCHE_MAGIC
            elif t == 16 and d:
                empty16 += d == bytes(len(d))
                t16_ok &= d == bytes(len(d)) or (struct.unpack_from("<H", d, 0)[0] == WS_COOKIE
                                                 and struct.unpack_from("<I", d, 0xC)[0] == s.checksum)
    for t in sorted(CODECS):
        c(rts[(t, False)] == 0, "type %d round trip on %d non-empty blocks" % (t, rts[(t, True)]))
    c(t13_ok, "type 13: flag 0; 0x10 + 0x18 x count + tail; record RIDs are own-section instances or -1; "
              "offsets into the tail")
    c(t15_ok, "type 15: version 16, layers > 0, offsets -1 or inside the block; or 8 zero bytes (%d: version 0, "
              "dropped by resolve)" % empty15)
    c(t18_ok, "type 18: 18 slots, each -1 or an instance RID of its own section")
    c(t22_ok, "type 22: every non-empty block starts with 0x%X" % AVALANCHE_MAGIC)
    c(t16_ok, "type 16: cookie 0x%X and +0xC = the sdb checksum 0x%08X; or all zero (%d: dropped by resolve)" % (
        WS_COOKIE, s.checksum, empty16))
    print("%d check(s) failed" % c.failed if c.failed else "all checks passed")
    return 1 if c.failed else 0


def main():
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("--iso")
    ap.add_argument("--big")
    ap.add_argument("--sdb")
    ap.add_argument("--ssb")
    sub = ap.add_subparsers(dest="cmd")
    sub.add_parser("info")
    sub.add_parser("sections")
    p = sub.add_parser("pages")
    p.add_argument("--section")
    p = sub.add_parser("blocks")
    p.add_argument("--section", required=True)
    p.add_argument("--type", type=int)
    p = sub.add_parser("types")
    p.add_argument("--section", required=True)
    p = sub.add_parser("check")
    p.add_argument("--subset", action="store_true", help="a repacked world (tools/tracks/repack.py)")
    args = ap.parse_args()
    if not args.cmd:
        ap.error("need a command")
    w = World(*load(args))
    return {"info": cmd_info, "sections": cmd_sections, "pages": cmd_pages, "blocks": cmd_blocks,
            "types": cmd_types, "check": cmd_check}[args.cmd](w, args) or 0


if __name__ == "__main__":
    sys.exit(main())
