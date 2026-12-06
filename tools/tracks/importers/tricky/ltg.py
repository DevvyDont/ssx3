"""SSX Tricky's world grid, <world>.ltg (TRICKY.md section 19; RECON_MODES.md section 3): the lists of what each
part of the course holds, and the one place that says which instances only Showoff shows.

Little-endian. Header (0x54): u32 magic 0x001B1500; f32[3] the world box's min, f32[3] its max, f32[3] its centre;
f32 the cell size (10,000 cm); i32 columns, rows, cells (= columns x rows), non-empty cells, empty cells; f32 the
sub-cell size (2,500 cm); i32 sub-cells per side (4), sub-cells per cell (16); i32 the offset of the cell table
(0x54), i32 the offset of the first cell block (the table's end). The cell table: one u32 per cell, the offset of its
block, 0 = an empty cell. Blocks follow one another in table order with no gaps, to the end of the file.

A block (offsets inside it count from its start):
  the cell record (84 bytes): f32[9] the box min, max, centre; i16[6] the counts of its six lists (below), summed
  over its sub-cells; i16[2] 0; i32 the six counts' sum; i32 84 (the sub-cells' offset); i32[6] the offset of each
  list kind's first entry (0 when the kind is empty);
  then the sub-cells (76 bytes each): f32[9] the box; i16 patches, i16 **models**, i16 **models and gems**, i16
  splines, i16 lights inside, i16 lights crossing, i16 particle models, i16 0; i32[6] the offset of each list (0 when
  it is empty);
  then the lists, i32 entries: every sub-cell's patch list in sub-cell order, then every model list, the spline
  lists, the light lists (inside, crossing) and the particle-model lists.

Tricky's own debug dump names the sub-cell's counts ("Num Models Inside", "Num Models & Gems Inside", ...). A
sub-cell's model list holds PBD instance indices: its first `models` entries are drawn in every mode, the rest (the
gem tail) only in Showoff: the five routines that walk the list take the longer count in Showoff (game mode 3 or 5)
and the shorter one otherwise, for the draw, the visibility flag, the node start and the collision (RECON_MODES.md
section 3.2, read in SLUS_203.26). decode() + encode() reproduce the file byte for byte. Standard library only.
"""
import struct

MAGIC = 0x001B1500
HEADER = struct.Struct("<I9ff5if3i")
assert HEADER.size == 0x50
CELL = struct.Struct("<9f6h2h2i6i")
SUB = struct.Struct("<9f8h6i")
assert CELL.size == 84 and SUB.size == 76
KINDS = ("patches", "models", "splines", "lights_inside", "lights_crossing", "particle_models")


class LtgError(ValueError):
    pass


def _list(data, at, n, what):
    if at < 0 or at + 4 * n > len(data):
        raise LtgError("%s: a list of %d leaves the file" % (what, n))
    return list(struct.unpack_from("<%di" % n, data, at))


def decode(data):
    """{header: {...}, cells: [None (empty) | {box, subs: [{box, models, lists: {kind: [index]}}]}]}; raises
    LtgError where the file breaks a rule of the module's docstring."""
    if len(data) < HEADER.size + 4:
        raise LtgError("LTG: %d bytes, shorter than the header" % len(data))
    v = HEADER.unpack_from(data, 0)
    first, = struct.unpack_from("<i", data, HEADER.size)
    hdr = {"box": list(v[1:10]), "cell_size": v[10], "columns": v[11], "rows": v[12], "sub_size": v[16],
           "sub_side": v[17]}
    ncells, nfull, nempty, nsub, table = v[13], v[14], v[15], v[18], v[19]
    if v[0] != MAGIC:
        raise LtgError("LTG: magic %08x" % v[0])
    if ncells != v[11] * v[12] or nsub != v[17] * v[17] or table != HEADER.size + 4 or \
            first != table + 4 * ncells or nfull + nempty != ncells:
        raise LtgError("LTG: header %r, first block %d" % (v[11:20], first))
    offs = _list(data, table, ncells, "LTG cell table")
    cells, at = [], first
    for ci, o in enumerate(offs):
        if not o:
            cells.append(None)
            continue
        what = "LTG cell %d" % ci
        if o != at or o + CELL.size + nsub * SUB.size > len(data):
            raise LtgError("%s: block at %d, expected %d" % (what, o, at))
        c = CELL.unpack_from(data, o)
        counts, total, sub_at, list_at = c[9:15], c[17], c[18], c[19:25]
        if c[15:17] != (0, 0) or sub_at != CELL.size or total != sum(counts):
            raise LtgError("%s: record %r" % (what, c[9:]))
        subs, sub_offs = [], []
        for k in range(nsub):
            s = SUB.unpack_from(data, o + sub_at + k * SUB.size)
            n = (s[9], s[11], s[12], s[13], s[14], s[15])     # the list lengths (models: with the gems)
            if s[16] != 0 or not 0 <= s[10] <= s[11] or min(n) < 0:
                raise LtgError("%s sub-cell %d: counts %r" % (what, k, s[9:17]))
            lists = {}
            for kind, cnt, off in zip(KINDS, n, s[17:23]):
                if (off == 0) != (cnt == 0):
                    raise LtgError("%s sub-cell %d: %s at %d for %d entries" % (what, k, kind, off, cnt))
                lists[kind] = _list(data, o + off, cnt, "%s sub-cell %d %s" % (what, k, kind)) if cnt else []
            subs.append({"box": list(s[0:9]), "models": s[10], "lists": lists})
            sub_offs.append(s[17:23])
        pos = CELL.size + nsub * SUB.size
        for j, kind in enumerate(KINDS):
            n = sum(len(sb["lists"][kind]) for sb in subs)
            if n != counts[j] or list_at[j] != (pos if n else 0):
                raise LtgError("%s: %s count %d / %d at %d" % (what, kind, counts[j], n, list_at[j]))
            for k, sb in enumerate(subs):
                if sb["lists"][kind] and sub_offs[k][j] != pos:
                    raise LtgError("%s sub-cell %d: %s list at %d, expected %d" % (what, k, kind, sub_offs[k][j], pos))
                pos += 4 * len(sb["lists"][kind])
        cells.append({"box": list(c[0:9]), "subs": subs})
        at = o + pos
    if at != len(data) or sum(c is not None for c in cells) != nfull:
        raise LtgError("LTG: the blocks end at %d of %d bytes" % (at, len(data)))
    return {"header": hdr, "cells": cells}


def encode(g):
    """The file of a decode()d grid: the counts and offsets are derived from the lists."""
    h, cells = g["header"], g["cells"]
    nsub = h["sub_side"] * h["sub_side"]
    nfull = sum(c is not None for c in cells)
    table = HEADER.size + 4
    first = table + 4 * len(cells)
    out = bytearray(HEADER.pack(MAGIC, *h["box"], h["cell_size"], h["columns"], h["rows"], len(cells), nfull,
                                len(cells) - nfull, h["sub_size"], h["sub_side"], nsub, table))
    out += struct.pack("<i", first)
    offs, blocks, at = [], [], first
    for c in cells:
        if c is None:
            offs.append(0)
            continue
        if len(c["subs"]) != nsub:
            raise LtgError("LTG encode: %d sub-cells, expected %d" % (len(c["subs"]), nsub))
        pos = CELL.size + nsub * SUB.size
        starts, sub_at = [], [[0] * len(KINDS) for _ in c["subs"]]
        body = bytearray()
        for j, kind in enumerate(KINDS):
            n = sum(len(sb["lists"][kind]) for sb in c["subs"])
            starts.append(pos if n else 0)
            for k, sb in enumerate(c["subs"]):
                lst = sb["lists"][kind]
                if lst:
                    sub_at[k][j] = pos
                    body += struct.pack("<%di" % len(lst), *lst)
                    pos += 4 * len(lst)
        counts = [sum(len(sb["lists"][kind]) for sb in c["subs"]) for kind in KINDS]
        blk = bytearray(CELL.pack(*c["box"], *counts, 0, 0, sum(counts), CELL.size, *starts))
        for k, sb in enumerate(c["subs"]):
            ls = sb["lists"]
            blk += SUB.pack(*sb["box"], len(ls["patches"]), sb["models"], len(ls["models"]), len(ls["splines"]),
                            len(ls["lights_inside"]), len(ls["lights_crossing"]), len(ls["particle_models"]), 0,
                            *sub_at[k])
        blk += body
        offs.append(at)
        blocks.append(bytes(blk))
        at += len(blk)
    out += struct.pack("<%dI" % len(offs), *offs)
    for b in blocks:
        out += b
    return bytes(out)


def split(g):
    """(head, tail): the PBD instances some sub-cell lists in its models part (every mode) and in its gem tail
    (Showoff only)."""
    head, tail = set(), set()
    for c in g["cells"]:
        for sb in c["subs"] if c else ():
            head.update(sb["lists"]["models"][:sb["models"]])
            tail.update(sb["lists"]["models"][sb["models"]:])
    return head, tail
