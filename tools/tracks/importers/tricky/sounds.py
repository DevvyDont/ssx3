"""SSX Tricky's course sounds -> the Track IR's sounds chunk (IR schema 1.11; notes/tracks/IR.md 22, TRICKY.md 22).

Sources, all on the user's disc, read only, at convert time: DATA/CONFIG/BANKS.INF (the course's bank), the bank in
DATA/AUDIO/AUDIO.BIG, the world's SSF (its sound records) and ADL member (the objects' hit sounds), the PBD's name
hash table, and SLUS_203.26 (the rules below). Nothing of them is in the source: the chunk is written into the
user's IR, as every other chunk is.

What Tricky does (SLUS_203.26, read only; described, not transcribed):
- **The banks** (0x2113b0): BANKS.INF's section for the course names its banks by key: MAIN 0, BOARD 1, BANK 2,
  CROWD 3, TRICKY 5. A section is picked when its name appears in the course's file name (the INF's own comment);
  the world codes here are the section names' prefixes (MEGAPLE / MEGAPLEX, MERQUER / MERQUERY, UNTRACK / UNTRACKED).
- **The bank format** is EA's BNKl version 5, the one SSX 3's SND library reads (include/ealib/sballoc.h BANKVER5):
  hdrsize, spusize, iopcpusize, then numpatches self-relative offsets to "PT" patches (tag, length, big-endian value;
  0x88 / 0x89 the channels' sample offsets, counted from the file's start). Tricky's course banks keep their
  PS-ADPCM samples in the sound-memory section (spusize).
- **Script sounds** (effect record 8, handler 0x2165c8): bank 2's patch = the record's id, at the object's position,
  a 3D radius of 30 m (0x226dd8's two radii, both 30), skipped while the object is in the play history (50 frames).
- **Hit sounds** (0x216c50, from the rider's object tests 0x125268 / 0x12572c / 0x1264dc / 0x10eac0): an object
  whose ADL entry exists (instance +244, set by the ADL's load 0x22a5f0: hash -> instance through the PBD's name hash
  table, 0x2550c8) plays its record's first word as a sound id when a camera is within 40 m of the rider (0x20f9b0)
  and the object is not in the play history: id -> bank / patch by 0x22d8a8's switch (table 0x3a1600, ids 2..182;
  most are bank 2), at the rider's position, volume = curve 2 of 0x20d928 (piecewise linear over the rider's speed,
  table 0x343098) through 0x22d508.

The IR keeps the subset of the course bank those two use (the patches' headers as they are, their samples packed
again), so a compiled world carries only what it plays.
"""

import struct

import worldconf

INF_PATH = "DATA/CONFIG/BANKS.INF"
BIG_PATH = "DATA/AUDIO/AUDIO.BIG"
R_SOUND = 8
BANK_COURSE = 2             # BANKS.INF's BANK key (0x211480: the third key, slot 2)
# SLUS_203.26 sites (worldconf.ELF_SHA256's revision)
SW_TABLE, SW_FIRST, SW_COUNT = 0x3a1600, 2, 181     # 0x22d8a8: sltiu (id - 2) < 181, jump table
BANK_CROWD, SWAP_BANK = 3, 6
SW_RETURN = 0x22dc1c                                # the switch's return (1): the bank / patch stores are done
SW_PRESET = 0x22d8f4                                # sw $2 (2) to the bank pointer before the jump: bank 2 by default
SWAP_CALL, SWAP_FN, SWAP_ID_FN = 0x22d8c4, 0x22e388, 0x22e3f0   # ids that play swap bank 6's patch 0
SWAP_BANK_SET = 0x22d8d0                            # addiu $3, $0, 6: the swap bank's slot
CURVE_TABLE, CURVE_HIT = 0x343098, 2                # 0x20d928's tables: 4 x s16 speeds, 4 x s16 volumes, 16 bytes
LUI_RADIUS = 0x21686c                               # lui $1, f32 hi: the world sound's radius (0x226dd8's f12)
LUI_RANGE = 0x216c78                                # lui $1, f32 hi: the hit sound's camera range (0x20f9b0's f12)
SPU_LIMIT = 1536 * 1024     # the sound-memory section's bound: the host's raised SPU2 RAM (4 MB, round R2C2) leaves
                            # ~2.2 MB free in a race; every Tricky course bank is below 1 MB
HISTORY = 50                                        # 0x216d30 / 0x2168c4: addiu a3, (+128), 50: the history's frames
SITES = {"banks": "elf:0x2113b0", "world_sound": "elf:0x2165c8", "hit_sound": "elf:0x216c50",
         "id_switch": "elf:0x22d8a8", "volume_curve": "elf:0x20d928", "adl_load": "elf:0x22a5f0"}


class SoundsError(Exception):
    pass


def _bigf(big):
    """{lower-case base name: (offset, size)} of a BIGF archive."""
    if big[:4] != b"BIGF":
        raise SoundsError("%s: not a BIGF archive" % BIG_PATH)
    count, o, out = struct.unpack_from(">I", big, 8)[0], 16, {}
    for _ in range(count):
        off, size = struct.unpack_from(">II", big, o)
        end = big.index(b"\0", o + 8)
        out[big[o + 8:end].decode("latin-1").replace("\\", "/").split("/")[-1].lower()] = (off, size)
        o = end + 1
    return out


def course_bank(inf, code):
    """The BANK file of BANKS.INF's section whose name starts with world @p code (upper case), or None."""
    sec = None
    for line in inf.decode("latin-1").replace("\r", "").split("\n"):
        s = line.strip()
        if s.startswith("[") and s.endswith("]"):
            sec = s[1:-1]
        elif sec and sec.startswith(code) and s.split("=")[0].strip() == "BANK":
            return s.split("=", 1)[1].strip().strip('"')
    return None


def parse_patch(d, p):
    """A "PT" patch at @p p: [(tag, value or None, offset of the value, its length)]."""
    if d[p:p + 2] != b"PT":
        raise SoundsError("bank: no PT header at 0x%x" % p)
    q, tags = p + 4, []
    while True:
        t = d[q]
        q += 1
        if t == 0xFF:
            return tags
        if t in (0xFC, 0xFD, 0xFE):
            tags.append((t, None, q, 0))
            continue
        n = d[q]
        tags.append((t, int.from_bytes(d[q + 1:q + 1 + n], "big"), q + 1, n))
        q += 1 + n


def subset(bank, keep):
    """BNKl v5 @p bank with only patches @p keep (the rest empty), samples packed again: -> (bytes, {patch: bytes of
    samples}). The numbering stays the source's, so a sound id is the same patch in both."""
    if bank[:4] != b"BNKl" or bank[4] != 5:
        raise SoundsError("bank: not an EA BNKl version 5 bank")
    n, hdr, spu, iop = struct.unpack_from("<HIII", bank, 6)
    if iop or hdr + spu != len(bank):
        raise SoundsError("bank: an IOP section or a size that is not hdrsize + spusize")
    pts = {}
    for i in range(n):
        o = struct.unpack_from("<I", bank, 0x14 + 4 * i)[0]
        if o:
            pts[i] = 0x14 + 4 * i + o
    starts = sorted({v for p in pts.values() for t, v, _, _ in parse_patch(bank, p) if t in (0x88, 0x89)})
    span = {s: (starts[k + 1] if k + 1 < len(starts) else len(bank)) - s for k, s in enumerate(starts)}
    keep = sorted(p for p in keep if p in pts)
    table_end = 0x14 + 4 * n
    heads, data, moved, sizes = b"", b"", {}, {}
    for i in keep:
        tags = parse_patch(bank, pts[i])
        end = tags[-1][2] + tags[-1][3] + 1 if tags else pts[i] + 5
        raw = bytearray(bank[pts[i]:(end + 3) & ~3])
        for t, v, at, ln in tags:
            if t in (0x88, 0x89):
                if ln != 4 or not hdr <= v < len(bank):
                    raise SoundsError("bank: patch %d's sample offset tag 0x%x" % (i, t))
                if v not in moved:
                    moved[v] = len(data)
                    data += bank[v:v + span[v]]
                raw[at - pts[i]:at - pts[i] + 4] = struct.pack(">I", moved[v])     # rebased below
        sizes[i] = sum(span[v] for t, v, _, _ in tags if t in (0x88, 0x89) and v in moved)
        heads += bytes(raw)
    newhdr = (table_end + len(heads) + 15) & ~15
    out = bytearray(b"BNKl" + bytes([5, 0]) + struct.pack("<HIII", n, newhdr, len(data), 0))
    out += bytes(table_end - len(out))
    at = table_end
    for i in keep:
        tags = parse_patch(bank, pts[i])
        size = ((tags[-1][2] + tags[-1][3] + 1 if tags else pts[i] + 5) + 3 & ~3) - pts[i]
        struct.pack_into("<I", out, 0x14 + 4 * i, at - (0x14 + 4 * i))
        at += size
    out += heads
    out += bytes(newhdr - len(out))
    for i in keep:          # the sample offsets: from the new file's start
        p = 0x14 + 4 * i + struct.unpack_from("<I", out, 0x14 + 4 * i)[0]
        for t, v, a, ln in parse_patch(out, p):
            if t in (0x88, 0x89):
                struct.pack_into(">I", out, a, newhdr + v)
    return bytes(out + data), sizes


def _lui_f32(elf, va):
    w = elf.word(va)
    if w >> 16 != 0x3C01:
        raise SoundsError("%s: 0x%x is not lui $1 (0x%08x)" % (worldconf.ELF_PATH, va, w))
    return struct.unpack("<f", struct.pack("<I", (w & 0xFFFF) << 16))[0]


def _case(elf, pc):
    """(bank, patch) one case of the id switch (0x22d8a8) stores, or None (no patch stored: the caller's stack word,
    whatever it holds). The cases are short runs of `addiu r, $0, k`, `sw r, 0($17)` (the bank), `sw r, 0($16)`
    (the patch) and `beq $0, $0` (with its delay slot) to the common store or the return; anything else is None."""
    reg, bank, patch = {0: 0}, BANK_COURSE, None
    if elf.word(SW_PRESET) != 0xAE220000:           # sw $2, 0($17): the preset of bank 2
        raise SoundsError("%s: 0x%x is not the bank preset" % (worldconf.ELF_PATH, SW_PRESET))
    reg[2] = BANK_COURSE

    def step(w):
        nonlocal bank, patch
        op, rs, rt, imm = w >> 26, (w >> 21) & 31, (w >> 16) & 31, w & 0xFFFF
        if op == 9 and rs == 0:
            reg[rt] = imm - 0x10000 if imm & 0x8000 else imm
        elif op == 0x2B and imm == 0 and rs in (16, 17) and rt in reg:
            if rs == 17:
                bank = reg[rt]
            else:
                patch = reg[rt]
        elif w != 0:
            return False
        return True
    for _ in range(16):
        if pc == SW_RETURN:
            return (bank, patch) if patch is not None else None
        w = elf.word(pc)
        if w >> 16 == 0x1000:                       # beq $0, $0: the delay slot, then the target
            if not step(elf.word(pc + 4)):
                return None
            pc = pc + 4 + (((w & 0xFFFF) ^ 0x8000) - 0x8000 << 2)
            continue
        if not step(w):
            return None
        pc += 4
    return None


def _swap_ids(elf):
    """The ids 0x22e388 sends to swap bank 6 (patch 0): its `addiu $2, $5, -lo; sltiu $2, $2, n` ranges and
    0x22e3f0's `xori $2, $5, id`."""
    if elf.word(SWAP_CALL) != 0x0C000000 | SWAP_FN >> 2 or elf.word(SWAP_BANK_SET) != 0x24030006:
        raise SoundsError("%s: 0x%x does not call the swap check" % (worldconf.ELF_PATH, SWAP_CALL))
    out, pc = set(), SWAP_FN + 4
    while elf.word(pc) >> 16 == 0x24A2 and elf.word(pc + 4) >> 16 == 0x2C42:
        lo = 0x10000 - (elf.word(pc) & 0xFFFF)
        out |= set(range(lo, lo + (elf.word(pc + 4) & 0xFFFF)))
        pc += 16
    w = elf.word(SWAP_ID_FN)
    if w >> 16 != 0x38A2 or not out:
        raise SoundsError("%s: the swap check at 0x%x does not decode" % (worldconf.ELF_PATH, SWAP_FN))
    return out | {w & 0xFFFF}


def rules(elf):
    """-> (the id switch {id: (bank, patch)}, the hit curve (speeds, volumes), world radius, hit camera range) read
    from SLUS_203.26 (@p elf: worldconf.Elf)."""
    sw = {}
    for k in range(SW_COUNT):
        bp = _case(elf, elf.word(SW_TABLE + 4 * k))
        if bp:
            sw[SW_FIRST + k] = bp
    for i in _swap_ids(elf):
        sw[i] = (SWAP_BANK, 0)
    o = elf.offset(CURVE_TABLE + 16 * CURVE_HIT, 16)
    v = struct.unpack_from("<8h", elf.data, o)
    if list(v[:4]) != sorted(v[:4]) or not all(0 <= x <= 127 for x in v[4:]):
        raise SoundsError("%s: the hit volume curve at 0x%x does not decode" % (worldconf.ELF_PATH, CURVE_TABLE))
    return sw, (list(v[:4]), list(v[4:])), _lui_f32(elf, LUI_RADIUS), _lui_f32(elf, LUI_RANGE)


def name_hashes(pbd_data, header, table_spans):
    """{name hash: instance index} from the PBD's hash table (its first sub-table: the instances')."""
    for k, o, _, span, _ in table_spans(pbd_data, header):
        if k == "hash_table":
            ht = pbd_data[o:o + span]
            n_inst = header["counts"]["instances"]
            off, n = struct.unpack_from("<II", ht, 8)
            if n != n_inst:
                raise SoundsError("PBD: the hash table's first sub-table has %d entries for %d instances" % (n, n_inst))
            return dict(struct.unpack_from("<II", ht, off + 8 * i) for i in range(n))
    raise SoundsError("PBD: no hash table")


def adl_hits(adl, hashes):
    """([(instance index, sound id)], entries naming no instance) of the ADL member: u32 0, f32 1.0, u32 count,
    (hash, offset) entries; a record's first word is the hit sound (0x216c50 reads it)."""
    if len(adl) < 12 or struct.unpack_from("<f", adl, 4)[0] != 1.0:
        raise SoundsError("ADL: not a version-1.0 list")
    n = struct.unpack_from("<I", adl, 8)[0]
    out, lost = [], 0
    for i in range(n):
        h, o = struct.unpack_from("<II", adl, 12 + 8 * i)
        if not 0 <= o <= len(adl) - 4:
            raise SoundsError("ADL: entry %d's record at %d is outside the member" % (i, o))
        if h not in hashes:
            lost += 1           # 0x22a5f0 skips an entry whose hash names no instance (0x2550c8 returns 0)
            continue
        out.append((hashes[h], struct.unpack_from("<I", adl, o)[0]))
    return out, lost


def script_ids(s):
    """{sound id: record count} over the SSF's effects (record 8: u32 type, u32, i32 id)."""
    out = {}
    for e in s["effects"]:
        for r in e:
            if struct.unpack_from("<i", r, 0)[0] == R_SOUND and len(r) >= 12:
                i = struct.unpack_from("<i", r, 8)[0]
                out[i] = out.get(i, 0) + 1
    return out


def build(world, up, sd, pbd_data, pbd_mod, unsupported, prov):
    """The sounds chunk of a world: -> (sounds.json's object or None, the subset bank or None)."""
    disc = world.disc
    elf_data = disc.read(worldconf.ELF_PATH)
    import hashlib
    if hashlib.sha256(elf_data).hexdigest() != worldconf.ELF_SHA256:
        unsupported.append({"source": "tricky:%s" % worldconf.ELF_PATH,
                            "what": "sounds: an unknown executable revision (the id switch and curves unread)"})
        return None, None
    sw, curve, radius, rng = rules(worldconf.Elf(elf_data))
    name = course_bank(disc.read(INF_PATH), world.info["code"].upper())
    if not name:
        unsupported.append({"source": "tricky:%s" % INF_PATH, "what": "sounds: no BANK for %s" % up})
        return None, None
    big = disc.read(BIG_PATH)
    at = _bigf(big).get(name.lower())
    if not at:
        raise SoundsError("%s: no %s" % (BIG_PATH, name))
    bank = big[at[0]:at[0] + at[1]]
    sids = script_ids(sd)
    hits_src, lost = adl_hits(world.member(".adl"), name_hashes(pbd_data, pbd_mod.header(pbd_data),
                                                                pbd_mod.table_spans))
    if lost:
        unsupported.append({"source": "tricky:%s.ADL" % up, "what": "sounds: %d entries name no instance (Tricky "
                            "skips them too: 0x22a5f0)" % lost})
    hits, other, absent = [], {}, 0
    in_ir = {e["id"] for e in prov.get("instances", [])}
    for inst, sid in hits_src:
        bp, iid = sw.get(sid), "tricky:%s.PBD:instance:%d" % (up, inst)
        if not bp or bp[0] != BANK_COURSE:
            other[sid] = other.get(sid, 0) + 1
        elif iid not in in_ir:
            absent += 1         # an instance the IR leaves out (no model and no collision: nothing to hit)
        else:
            hits.append({"instance": iid, "patch": bp[1]})
    keep = set(sids) | {h["patch"] for h in hits}
    out, sizes = subset(bank, keep)
    if struct.unpack_from("<I", out, 12)[0] > SPU_LIMIT:            # spusize
        raise SoundsError("%s: the course's sounds take %d KB of sound memory, over the %d KB the port leaves a "
                          "course (pc/tracks/sounds.cpp)" % (name, len(out) >> 10, SPU_LIMIT >> 10))
    empty = sorted(p for p in keep if p not in sizes)
    hits = [h for h in hits if h["patch"] in sizes]     # an empty patch: nothing to play (in Tricky too)
    if other:
        unsupported.append({"source": "tricky:%s.ADL" % up, "what": "sounds: %d hit sounds of ids %s are not course-"
                            "bank patches (0x22d8a8: the crowd bank 3, the swap bank 6, or none: id 0 stores no "
                            "patch)" % (sum(other.values()), ", ".join(str(i) for i in sorted(other)))})
    if absent:
        unsupported.append({"source": "tricky:%s.ADL" % up, "what": "sounds: %d hit sounds on instances the IR leaves "
                            "out" % absent})
    if empty:
        unsupported.append({"source": "tricky:%s:%s" % (BIG_PATH, name), "what": "sounds: patches %s are empty in the "
                            "bank: Tricky plays nothing for them either" % ", ".join(str(p) for p in empty)})
    unsupported.append({"source": "tricky:%s.ADL" % up, "what": "sounds: the ADL's ambient emitters (the records after "
                        "the hit id) are not imported"})
    prov.setdefault("sounds", []).append({"id": "tricky:%s:%s" % (BIG_PATH, name), "src": {
        "bank": name, "patches": sorted(sizes), "bytes": len(out), "sites": SITES}})
    return {"bank": name, "patches": sorted(sizes),
            "world": {"radius": "%08x" % struct.unpack("<I", struct.pack("<f", radius))[0], "history": HISTORY},
            "hit": {"camera_range": "%08x" % struct.unpack("<I", struct.pack("<f", rng))[0], "history": HISTORY,
                    "speeds": curve[0], "volumes": curve[1]},
            "scripts": {str(k): v for k, v in sorted(sids.items())},
            "hits": sorted(hits, key=lambda h: (int(h["instance"].rsplit(":", 1)[1]), h["patch"]))}, out
