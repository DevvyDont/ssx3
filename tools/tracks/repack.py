#!/usr/bin/env python3
"""Track import round T0c: a standalone world repacked from SSX 3's mountain (notes/tracks/T0.md 8, FORMAT.md 9).

    python3 -I tools/tracks/repack.py (--iso ISO | --big BIG) --name NAME --out MOUNT [options]

Reads bam.sdb / bam.ssb (/DATA/WORLDS/BAM.BIG of the user's own SSX 3 (NTSC-U) image, read only) and writes
MOUNT/DATA/WORLDS/<NAME>.BIG, a big with two members, data/worlds/<name>.sdb and .ssb (no .phm, .psm or serial.txt:
the game names only the .sdb and the .ssb). It holds the sections a location loads (Snow Jam's by default) under BAM's
section numbers, so no resource id changes:
  - the sdb: sections 0..k-1 (k = the last kept section + 1) with their BSP nodes and hulls, a prefix of BAM's arrays
    (truncation, no renumbering); the header's cookie, checksum and shared m_iTable copied (the world-script blocks
    carry the checksum; the shared table fixes the texture ids); the hull table regenerated from the new ssb;
  - the ssb: the kept sections' pages (global and tree) copied chunk for chunk. The sections in between, which no row
    loads, keep their pages (--between keep) or are stubbed (--between stub: their m_iTable zeroed and every hull of
    theirs on one shared empty page, a CEND chunk whose RefPack stream decodes to 0 bytes);
  - --strip T[,T...] (the strip tests): the kept sections' global pages without the blocks of those types, decompressed
    and re-chunked (one literal-only RefPack stream per chunk), their m_iTable counts for those types zeroed;
  - --reencode: every kept global page re-chunked so, each into as many chunks as its whole page needs, stripped or not:
    the strip tests' baseline (a page's chunk count sets the stream's reads, and with them when the page arrives);
  - --rename OLD=NEW: a section renamed (cSectionMan binds back-end sections to world sections by name, game.cpp:680).
The same input and options give the same bytes: the tool prints the sha256 of the big and of each member. It then
reads its output back and compares every kept page's blocks with BAM's (sdb.py check --subset checks the rest).

The output is game data from the user's disc: it goes to a gitignored folder (builds/x/...) or scratch, never into
git, and it is never shared.
"""
import argparse
import hashlib
import re
import struct
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))    # -I leaves the script's folder out of sys.path
import sdb as S  # noqa: E402  (tools/tracks/sdb.py: the decoder)

SNOW_JAM = "TRANSP,A_ARA1,ARA1,ARA1_B,ASKY"     # cSectionMan_mLocationMap[0]: BE 0, 37, 40, sky 44, transport 43
BIG_ALIGN = 2048                                # members start on a sector, as in the disc's bigs
PIECE = 112 * 289       # decompressed bytes per re-encoded chunk: literal-only RefPack (5 + 289 + 32,368 + 1 bytes)
                        # fits a 0x8000-byte chunk's 0x7FF8 payload; far below the 0x14000 decompress buffer
assert 5 + PIECE // 112 + PIECE + 1 <= S.CHUNK - 8


def refpack_literal(data):
    """A RefPack stream of @p data with literal runs only (header 0x10: no compressed size, a 3-byte size; runs of
    4..112 bytes as control bytes 0xE0-0xFB; 0xFC-0xFF end the stream with 0-3 more bytes). Deterministic."""
    out = bytearray(b"\x10\xFB") + len(data).to_bytes(3, "big")
    p, n = 0, len(data)
    while n - p >= 4:
        run = min(112, (n - p) & ~3)
        out.append(0xE0 + ((run - 4) >> 2))
        out += data[p:p + run]
        p += run
    out.append(0xFC + (n - p))
    out += data[p:]
    return bytes(out)


def chunk(tag, stream):
    """One 0x8000-byte chunk: the tag, the size, the RefPack stream, zeros to the end."""
    if 8 + len(stream) > S.CHUNK:
        raise ValueError("a RefPack stream of %d bytes does not fit a chunk" % len(stream))
    return tag + struct.pack("<I", S.CHUNK) + stream + bytes(S.CHUNK - 8 - len(stream))


def encode_page(page, n=None):
    """A decompressed page as chunks, CBXS ... CEND: PIECE bytes each, or @p n chunks of near-equal size (an empty page
    is one empty CEND chunk)."""
    if n is None:
        n = max(1, -(-len(page) // PIECE))
    q = -(-len(page) // n)
    if q > PIECE:
        raise ValueError("%d bytes do not fit %d chunks" % (len(page), n))
    pieces = [page[i * q:(i + 1) * q] for i in range(n)]
    return b"".join(chunk(b"CEND" if i == len(pieces) - 1 else b"CBXS", refpack_literal(p))
                    for i, p in enumerate(pieces))


EMPTY_PAGE = encode_page(b"")


def read_source(args):
    """(big directory trailer, sdb bytes, ssb bytes) from --iso or --big."""
    if args.iso:
        off, size = S.iso_extent(args.iso, S.SOURCE)
        with open(args.iso, "rb") as f:
            f.seek(off)
            big = f.read(size)
    else:
        big = open(args.big, "rb").read()
    members = S.big_members(big)
    sdb = [v for k, v in members.items() if k.endswith(".sdb")]
    ssb = [v for k, v in members.items() if k.endswith(".ssb")]
    if len(sdb) != 1 or len(ssb) != 1:
        sys.exit("repack: the big has no single .sdb / .ssb pair")
    count, hsize = struct.unpack_from(">II", big, 8)
    at = 16
    for _ in range(count):
        at = big.index(b"\0", at + 8) + 1
    return big[at:hsize], sdb[0], ssb[0]


def write_big(trailer, members):
    """A BIGF file: "BIGF", the file size (little endian), the member count and the directory size (big endian), the
    entries (offset, size, name), the source's trailer ("L231" ...); the members from the next sector on, each
    sector-aligned."""
    names = b"".join(struct.pack(">II", 0, 0) + n.encode("latin-1") + b"\0" for n, _ in members)
    hsize = 16 + len(names) + len(trailer)
    offs, at = [], (hsize + BIG_ALIGN - 1) // BIG_ALIGN * BIG_ALIGN
    for _, data in members:
        offs.append(at)
        at = (at + len(data) + BIG_ALIGN - 1) // BIG_ALIGN * BIG_ALIGN
    end = offs[-1] + len(members[-1][1])
    out = bytearray(b"BIGF" + struct.pack("<I", end) + struct.pack(">II", len(members), hsize))
    for (n, data), o in zip(members, offs):
        out += struct.pack(">II", o, len(data)) + n.encode("latin-1") + b"\0"
    out += trailer
    for (_, data), o in zip(members, offs):
        out += bytes(o - len(out)) + data
    return bytes(out)


def encode_sdb(src, k, nodes, hulls, tables, names):
    """The sdb of the first @p k sections of @p src (an sdb.Sdb) with @p nodes BSP nodes, the hull table @p hulls, the
    section tables @p tables and the section names @p names; the header's cookie, checksum and shared table copied."""
    out = bytearray(S.HDR.pack(src.cookie, src.checksum, k, nodes, len(hulls), 0, *src.table))
    for i in range(k):
        s = src.sections[i]
        out += S.SEC.pack(names[i], s["nodes"], s["hulls"], s["global_hull"], s["root"], *tables[i])
    out += bytes(-len(out) % 16)                # cWorldView::init: the nodes start 16-aligned
    for n in src.nodes[:nodes]:
        out += S.NODE.pack(*n)
    for h in hulls:
        out += S.HULL.pack(h["blocks"], h["index"], h["offset"], h["total"], *h["counts"])
    return bytes(out)


def repack(w, keep_names, between, strip, renames, reencode=False):
    """(sdb bytes, ssb bytes, report lines) of the standalone world."""
    d = w.sdb
    keep = sorted(set(w.section_index(n) for n in keep_names))
    k = keep[-1] + 1
    own = d.owner()
    nodes = sum(d.sections[i]["nodes"] for i in range(k))
    nh = sum(d.sections[i]["hulls"] for i in range(k))
    # the prefix (FORMAT.md 2.2, 9): sections 0..k-1 own nodes [0, nodes) and hulls [0, nh), in order
    if d.sections[k - 1]["root"] + d.sections[k - 1]["nodes"] != nodes or \
            sorted(h for h, (s, _) in own.items() if s < k) != list(range(nh)):
        sys.exit("repack: sections 0..%d are not a prefix of the BSP and hull arrays" % (k - 1))
    for i in range(k):
        if not d.tree(i)[0] <= set(range(nodes)):
            sys.exit("repack: section %s's tree leaves the prefix" % d.name(i))
    names = [d.sections[i]["name"] for i in range(k)]
    for old, new in renames:
        i = w.section_index(old)
        if i >= k or not re.fullmatch(r"[A-Za-z0-9_]{1,15}", new):
            sys.exit("repack: --rename %s=%s: not a kept section, or not 1-15 of [A-Za-z0-9_]" % (old, new))
        names[i] = new.encode("latin-1").ljust(16, b"\0")
    tables = [list(d.sections[i]["table"]) for i in range(k)]
    ssb, hulls, empty_at, report = bytearray(), [], None, []
    for h in range(nh):
        s, kind = own[h]
        if s in keep or between == "keep":
            a, b = w.ssb.pages[h]
            blocks = w.blocks(h)
            if s in keep and kind == "G" and (reencode or any(t in strip for t, *_ in blocks)):
                page = w.ssb.page(h)
                kept = [x for x in blocks if x[0] not in strip]
                gone = len(blocks) - len(kept)
                data = encode_page(S.encode_blocks(page, kept), max(1, -(-len(page) // PIECE)) if reencode else None)
                report.append("page %d (%s): %d of %d blocks stripped, %d chunks -> %d" % (
                    h, d.name(s), gone, len(blocks), b - a, len(data) // S.CHUNK))
                blocks = kept
            else:
                data = b"".join(w.ssb.raw[o:o + size] for o, tag, size in w.ssb.chunks[a:b])
            hulls.append(S.hull_from_blocks(h, len(ssb), blocks))
            ssb += data
        else:
            if empty_at is None:
                empty_at = len(ssb)
                ssb += EMPTY_PAGE
            hulls.append(S.hull_from_blocks(h, empty_at, []))
    for i in range(k):
        if i not in keep and between == "stub":
            tables[i] = [0] * S.NUM_TYPES
        elif i in keep:
            for t in strip:
                tables[i][t] = 0
    report.insert(0, "sections 0-%d (%d nodes, %d hulls); kept %s; in between %s: %s" % (
        k - 1, nodes, nh, ",".join(d.name(i) for i in keep), between,
        ",".join(d.name(i) for i in range(k) if i not in keep) or "none"))
    return encode_sdb(d, k, nodes, hulls, tables, names), bytes(ssb), report


def verify(w, out, keep_names, strip):
    """Reads the output back: every kept section's pages hold BAM's blocks (less the stripped types), byte for byte."""
    o = S.World(*out)
    bad = 0
    for name in keep_names:
        i, j = w.section_index(name), None
        for n in range(len(o.sdb.sections)):
            if o.sdb.sections[n]["global_hull"] == w.sdb.sections[i]["global_hull"]:
                j = n
        hulls = sorted(w.sdb.tree(i)[1]) + [w.sdb.sections[i]["global_hull"]]
        for h in hulls:
            src = [(t, r, sz, w.block_data(h, x)) for x in w.blocks(h) for t, r, _, sz in [x]
                   if not (strip and h == w.sdb.sections[i]["global_hull"] and t in strip)]
            pg = o.hull_page(h)
            dst = [(t, r, sz, o.block_data(pg, x)) for x in o.blocks(pg) for t, r, _, sz in [x]]
            bad += src != dst or j is None
    return bad


def main():
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("--iso", type=Path, help="the user's SSX 3 (USA) image (read only)")
    ap.add_argument("--big", type=Path, help="a BAM.BIG copy")
    ap.add_argument("--name", required=True, help="engine name: 1-15 of [A-Za-z0-9_], not BAM")
    ap.add_argument("--out", type=Path, required=True, help="the mount folder (gitignored or scratch)")
    ap.add_argument("--sections", default=SNOW_JAM, help="the sections to keep, by name (default Snow Jam's row)")
    ap.add_argument("--between", choices=("keep", "stub"), default="keep",
                    help="the pages of the sections in between that no row loads (default keep)")
    ap.add_argument("--strip", default="", help="block types to drop from the kept global pages, e.g. 13,15")
    ap.add_argument("--rename", action="append", default=[], metavar="OLD=NEW", help="rename a section")
    ap.add_argument("--reencode", action="store_true",
                    help="re-chunk every kept global page (literal-only), with its whole page's chunk count")
    ap.add_argument("--no-verify", action="store_true", help="skip reading the output back")
    a = ap.parse_args()
    if bool(a.iso) == bool(a.big):
        ap.error("need one of --iso, --big")
    if not re.fullmatch(r"[A-Za-z0-9_]{1,15}", a.name) or a.name.lower() == "bam":
        ap.error("--name must be 1-15 of [A-Za-z0-9_] and not BAM")
    strip = sorted(set(int(t) for t in a.strip.split(",") if t))
    if any(t < 0 or t >= S.NUM_TYPES or t in (9, 10) for t in strip):
        ap.error("--strip: types 0-27 except 9 / 10 (the shared images and light pages)")
    renames = []
    for r in a.rename:
        if r.count("=") != 1:
            ap.error("--rename OLD=NEW")
        renames.append(tuple(r.split("=")))
    keep_names = [n.strip().upper() for n in a.sections.split(",") if n.strip()]
    trailer, sdb_bytes, ssb_bytes = read_source(a)
    w = S.World(sdb_bytes, ssb_bytes)
    new_sdb, new_ssb, report = repack(w, keep_names, a.between, strip, renames, a.reencode)
    low = a.name.lower()
    big = write_big(trailer, [("data/worlds/%s.sdb" % low, new_sdb), ("data/worlds/%s.ssb" % low, new_ssb)])
    dst = a.out / "DATA" / "WORLDS" / ("%s.BIG" % a.name.upper())
    dst.parent.mkdir(parents=True, exist_ok=True)
    dst.write_bytes(big)
    for line in report:
        print("repack:", line)
    if not a.no_verify:
        bad = verify(w, (new_sdb, new_ssb), keep_names, strip)
        print("repack: read back: %s" % ("every kept page's blocks equal BAM's" + (" (less types %s)" % strip
                                                                                    if strip else "")
                                        if not bad else "%d page(s) differ" % bad))
        if bad:
            return 1
    sha = lambda b: hashlib.sha256(b).hexdigest()[:16]
    print("repack: %s: %d bytes, sha256 %s (sdb %d bytes %s, ssb %d bytes %s, %d chunks)" % (
        dst, len(big), sha(big), len(new_sdb), sha(new_sdb), len(new_ssb), sha(new_ssb), len(new_ssb) // S.CHUNK))
    return 0


if __name__ == "__main__":
    sys.exit(main())
