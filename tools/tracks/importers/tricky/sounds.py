"""SSX Tricky's course sounds -> the Track IR's sounds chunk (IR schema 1.11; docs/tracks/IR.md 22, TRICKY.md 22).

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
- **A boost volume's hit sound** (round MX2, TRICKY.md 46.1): the query behind those tests (0x25b878) takes every
  object with collide flag 0x20 and a collision part, the boost volumes too (25.3), and its hit handler (0x13bd40)
  calls 0x216c50 for one that is not solid: Tokyo Megaplex's conveyor boost volumes (id 43, patch 51) and tube boost
  volumes (id 26, patch 83) sound when a rider rides into them. The volumes are behaviours in the IR, not instances:
  their hits go to `force_hits` (the force behaviour's `instance`), which the port plays when the force reaches the
  rider (pc/tracks/race.cpp). Tricky's boost nodes themselves play nothing (0x140688, 0x141cd8, 0x140b90, 0x1418a8).

- **An object's emitters play whatever the object is** (round PF1, TRICKY.md 51): 0x22b370 reads the object's position
  (+48) from the grid cell and tests its emitters; no object flag is read. So the emitters of an object the IR leaves
  out (undrawn, not solid: Megaplex's air-shaft volumes, Alaska's wind volume, Mesa's waterfall event) are kept with
  `at`, the object's PBD position, in place of `instance` (IR 1.55): the port plays them there in every mode.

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
# the ambient emitters (round R2D): the grid 0x22a6d8 builds from the ADL, the update 0x22b370 (per camera, from
# 0x116774), the falloff 0x22bc40, the slot table 0x22d260 / 0x22d370, a slot's voice 0x22bf60 and its stop 0x22c5a0
EMITTER_SIZE = {0: 28, 1: 48, 2: 48, 3: 24}         # 0x22b370's walk over a record's emitters
FALLOFF_SWITCH, FALLOFF_TABLE, FALLOFF_N = 0x22bc4c, 0x3a0950, 6    # sltiu v0, v1, 6; the classes' jump table
FALLOFF_CASES = (0x22bc70, 0x22bc84, 0x22bcb4, 0x22bcc4, 0x22bcf4, 0x22bd0c)   # 1-t^2, 1-t/(1.5-t/2), 1-t, ...
SLOTS_AT = 0x22d38c                                 # li s1, 39: the 40 ambient slots
FADE_AT = 0x22c5e0                                  # lui at, f32 hi: a slot's stop fade (s)
SCALE_AT = 0x22bfe0                                 # lui at, f32 hi: gain -> volume (127.0)
SWAP_NAME_SW, SWAP_NAME_TABLE, SWAP_NAME_FIRST, SWAP_NAME_N = 0x22c664, 0x3a1430, 79, 107   # 0x22c648's switch
SWAP_BY_RIDER = 102                                 # 0x22c648's case 0x22c7cc: the name depends on the rider
CROWD_IDS = (97, 99)                                # 0x22c638: addiu v0, a1, -97; sltiu v0, v0, 3: the crowd path
CROWD_INF = "DATA/CONFIG/CROWD.INF"                 # the crowd system's cheers (cCrowdSys::Init 0x2209c8)
CHEER_KEYS = ("TRICK", "FALL", "ANTICIPATE")        # 1..3 each: an EA MIDI (.eam) file of the GLOBAL section
CHEER_BANK_AT = 0x21166c                            # li t0, 3: the cheer bank 0x2113b0 gives cCrowdSys::Init
SITES = {"banks": "elf:0x2113b0", "world_sound": "elf:0x2165c8", "hit_sound": "elf:0x216c50",
         "id_switch": "elf:0x22d8a8", "volume_curve": "elf:0x20d928", "adl_load": "elf:0x22a5f0",
         "emitters": "elf:0x22b370", "falloff": "elf:0x22bc40", "slots": "elf:0x22d260", "swap_names": "elf:0x22c648",
         "crowd_init": "elf:0x2209c8", "crowd_object": "elf:0x2212a0", "cheer": "elf:0x221068"}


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


def course_key(inf, code, key):
    """The @p key file of BANKS.INF's section whose name starts with world @p code (upper case), or None."""
    sec = None
    for line in inf.decode("latin-1").replace("\r", "").split("\n"):
        s = line.strip()
        if s.startswith("[") and s.endswith("]"):
            sec = s[1:-1]
        elif sec and sec.startswith(code) and s.split("=")[0].strip() == key:
            return s.split("=", 1)[1].strip().strip('"')
    return None


def cheer_patches(inf, big, big_dir):
    """The crowd bank's patches the cheers play: CROWD.INF's GLOBAL section names TRICK / FALL / ANTICIPATE 1..3, each
    an EA MIDI file ("MIDx", u8 version, then events) in @p big whose first event is a program change (0xC0, p): the
    cheer plays patch p of the crowd bank (cCrowdInstance::PlayTrickCheer, MIDI_Begin(mCrowdBank, sample)). On the
    disc p is 16 (FALL), 17 (ANTICIPATE) or 18 (TRICK): the crowd bank's only patches past its three loops. -> set."""
    sec, out = None, set()
    for line in inf.decode("latin-1").replace("\r", "").split("\n"):
        s = line.split("#", 1)[0].strip()
        if s.startswith("[") and s.endswith("]"):
            sec = s[1:-1]
        elif sec == "GLOBAL" and "=" in s and s.split("=")[0].strip().rstrip("123") in CHEER_KEYS:
            name = s.split("=", 1)[1].strip().strip('"').replace("\\", "/").split("/")[-1].lower()
            at = big_dir.get(name)
            if not at:
                raise SoundsError("%s: %s names %s, not in %s" % (CROWD_INF, s.split("=")[0].strip(), name, BIG_PATH))
            m = big[at[0]:at[0] + at[1]]
            if len(m) < 7 or m[:4] != b"MIDx" or m[5] & 0xF0 != 0xC0 or m[6] >= 0x80:
                raise SoundsError("%s: %s does not start with a program change" % (BIG_PATH, name))
            out.add(m[6])
    return out


def course_bank(inf, code):
    """The BANK file of BANKS.INF's section whose name starts with world @p code (upper case), or None."""
    return course_key(inf, code, "BANK")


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


def _swap_names(elf):
    """{sound id: swap bank file name} of 0x22c648's switch (ids 79..185, table 0x3a1430): a case that loads
    0x3a0000 + K into a register (`lui r, 0x3a; addiu r', r, K`) names the string there; others name none."""
    w = elf.word(SWAP_NAME_SW)
    if w != 0x2C620000 | SWAP_NAME_N:
        raise SoundsError("%s: 0x%x is not the swap names' switch" % (worldconf.ELF_PATH, SWAP_NAME_SW))
    out = {}
    for k in range(SWAP_NAME_N):
        pc = elf.word(SWAP_NAME_TABLE + 4 * k)
        a, b = elf.word(pc), elf.word(pc + 4)
        if a >> 16 in (0x3C02, 0x3C03) and a & 0xFFFF == 0x3A and b >> 26 == 9 and (b >> 21) & 31 == (a >> 16) & 31:
            name = elf.cstr(0x3A0000 + (b & 0xFFFF)).replace("\\", "/").split("/")[-1]
            out[SWAP_NAME_FIRST + k] = name
    return out


def _falloff(elf):
    """Checks 0x22bc40's six falloff classes (the formulas are pc/tracks/sounds.cpp's Falloff); -> the class count."""
    if elf.word(FALLOFF_SWITCH) != 0x2C620000 | FALLOFF_N or \
            [elf.word(FALLOFF_TABLE + 4 * k) for k in range(FALLOFF_N)] != list(FALLOFF_CASES):
        raise SoundsError("%s: the falloff switch at 0x%x does not decode" % (worldconf.ELF_PATH, FALLOFF_SWITCH))
    if elf.word(SLOTS_AT) != 0x24110027:
        raise SoundsError("%s: 0x%x is not li s1, 39" % (worldconf.ELF_PATH, SLOTS_AT))
    return FALLOFF_N


def adl_emitters(adl, hashes):
    """([(instance index, emitter)], [unsupported types]) of the ADL member's records: after the hit word, u32 a
    count, then emitters: u32 a type, u32 a sound id, f32[3] an offset (cm) from the instance; type 0 (a sphere):
    f32 a radius, f32 a falloff class; type 1 (an ellipsoid): f32[3] radii, f32[3] an axis, f32 a class."""
    n = struct.unpack_from("<I", adl, 8)[0]
    out, other = [], []
    for i in range(n):
        h, o = struct.unpack_from("<II", adl, 12 + 8 * i)
        if h not in hashes:
            continue
        cnt, p = struct.unpack_from("<I", adl, o + 4)[0], o + 8
        for _ in range(cnt):
            t, sid = struct.unpack_from("<II", adl, p)
            if t not in EMITTER_SIZE:
                raise SoundsError("ADL: an emitter of type %d at %d" % (t, p))
            v = struct.unpack_from("<%df" % (EMITTER_SIZE[t] // 4 - 2), adl, p + 8)
            if t == 0:
                out.append((hashes[h], {"type": 0, "id": sid, "offset": v[0:3], "radii": (v[3], v[3], v[3]),
                                        "axis": (0.0, 0.0, 0.0), "class": v[4]}))
            elif t == 1:
                out.append((hashes[h], {"type": 1, "id": sid, "offset": v[0:3], "radii": v[3:6], "axis": v[6:9],
                                        "class": v[9]}))
            else:
                other.append(t)
            p += EMITTER_SIZE[t]
    return out, other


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


def build(world, up, sd, pbd_data, pbd_mod, unsupported, prov, forces=()):
    """The sounds chunk of a world: -> (sounds.json's object or None, the subset bank or None). @p forces: the IR ids
    of the instances the force behaviours come from (their hits go to `force_hits`)."""
    disc = world.disc
    elf_data = disc.read(worldconf.ELF_PATH)
    import hashlib
    if hashlib.sha256(elf_data).hexdigest() != worldconf.ELF_SHA256:
        unsupported.append({"source": "tricky:%s" % worldconf.ELF_PATH,
                            "what": "sounds: an unknown executable revision (the id switch and curves unread)"})
        return None, None, None
    sw, curve, radius, rng = rules(worldconf.Elf(elf_data))
    name = course_bank(disc.read(INF_PATH), world.info["code"].upper())
    if not name:
        unsupported.append({"source": "tricky:%s" % INF_PATH, "what": "sounds: no BANK for %s" % up})
        return None, None, None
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
    hits, force_hits, other, absent = [], [], {}, 0
    in_ir = {e["id"] for e in prov.get("instances", [])}
    for inst, sid in hits_src:
        bp, iid = sw.get(sid), "tricky:%s.PBD:instance:%d" % (up, inst)
        if not bp or bp[0] != BANK_COURSE:
            other[sid] = other.get(sid, 0) + 1
        elif iid in in_ir:
            hits.append({"instance": iid, "patch": bp[1]})
        elif iid in forces:
            force_hits.append({"instance": iid, "patch": bp[1]})    # a boost volume (a force behaviour)
        else:
            absent += 1         # an instance the IR leaves out (no model and no collision: nothing to hit)
    # the ambient emitters (round R2D): course-bank patches, the crowd bank's (ids 97-99) and the swap banks' loops
    elf = worldconf.Elf(elf_data)
    _falloff(elf)
    names = _swap_names(elf)
    ems_src, types = adl_emitters(world.member(".adl"), name_hashes(pbd_data, pbd_mod.header(pbd_data),
                                                                     pbd_mod.table_spans))
    emitters, em_other, crowd_keep, swaps = [], {}, set(), []
    big_dir = _bigf(big)
    pinst = pbd_mod.table(pbd_data, "instances", pbd_mod.decode_instance, pbd_mod.INSTANCE.size,
                          pbd_mod.header(pbd_data))
    for inst, em in ems_src:
        bp, iid, sid = sw.get(em["id"]), "tricky:%s.PBD:instance:%d" % (up, inst), em["id"]
        snd = None
        if bp and bp[0] == BANK_COURSE:
            snd = {"bank": "course", "patch": bp[1], "id": sid}
        elif bp and bp[0] == BANK_CROWD and CROWD_IDS[0] <= sid <= CROWD_IDS[1]:
            snd = {"bank": "crowd", "patch": bp[1], "id": sid}
        elif bp and bp[0] == SWAP_BANK and sid in names and names[sid].lower() in big_dir:
            nm = names[sid]
            if nm not in swaps:
                swaps.append(nm)
            snd = {"bank": "swap", "patch": bp[1], "swap": swaps.index(nm), "id": sid}
        if snd is None:
            why = "id %d (%s)" % (sid, "a swap id whose bank 0x22c648 picks by the rider" if sid == SWAP_BY_RIDER
                                  else "a swap id 0x22c648 names no bank for" if bp and bp[0] == SWAP_BANK
                                  else "no bank and patch")
            em_other[why] = em_other.get(why, 0) + 1
            continue
        if snd["bank"] == "crowd":
            crowd_keep.add(snd["patch"])
        f = lambda xs: ["%08x" % struct.unpack("<I", struct.pack("<f", x))[0] for x in xs]
        # round PF1: an object the IR leaves out: its PBD position (0x22b370 reads the object's +48, its translation)
        where = {"instance": iid} if iid in in_ir else {"at": f(pinst[inst]["matrix"][12:15])}
        emitters.append(dict(where, type=em["type"], sound=snd, offset=f(em["offset"]), radii=f(em["radii"]),
                             axis=f(em["axis"]), **{"class": int(em["class"])}))
    keep = set(sids) | {h["patch"] for h in hits + force_hits} | {e["sound"]["patch"] for e in emitters
                                                     if e["sound"]["bank"] == "course"}
    out, sizes = subset(bank, keep)
    if struct.unpack_from("<I", out, 12)[0] > SPU_LIMIT:            # spusize
        raise SoundsError("%s: the course's sounds take %d KB of sound memory, over the %d KB the port leaves a "
                          "course (pc/tracks/sounds.cpp)" % (name, len(out) >> 10, SPU_LIMIT >> 10))
    empty = sorted(p for p in keep if p not in sizes)
    hits = [h for h in hits if h["patch"] in sizes]     # an empty patch: nothing to play (in Tricky too)
    force_hits = [h for h in force_hits if h["patch"] in sizes]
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
    for why, k in sorted(em_other.items()):
        unsupported.append({"source": "tricky:%s.ADL" % up, "what": "sounds: %d ambient emitters %s: not imported"
                            % (k, why)})
    if types:
        unsupported.append({"source": "tricky:%s.ADL" % up, "what": "sounds: %d emitters of types %s (0x22b370's cone "
                            "and plain volume): not imported" % (len(types), sorted(set(types)))})
    # the extra banks (sounds_banks.bin): the crowd bank's used patches, then each swap bank whole (one-patch loops)
    extra, banks, cheers = b"", [], set()
    if crowd_keep:
        cname = course_key(disc.read(INF_PATH), world.info["code"].upper(), "CROWD")
        at = big_dir.get((cname or "").lower())
        if not at:
            raise SoundsError("%s: no CROWD bank %s for %s" % (BIG_PATH, cname, up))
        if elf.word(CHEER_BANK_AT) != 0x24080000 | BANK_CROWD:
            raise SoundsError("%s: 0x%x is not li t0, %d (the cheer bank)" % (worldconf.ELF_PATH, CHEER_BANK_AT,
                                                                             BANK_CROWD))
        cheers = cheer_patches(disc.read(CROWD_INF), big, big_dir)      # round R2I: the cheers play this bank too
        crowd_keep |= cheers
        cb, csz = subset(big[at[0]:at[0] + at[1]], crowd_keep)
        missing = sorted(p for p in crowd_keep if p not in csz)
        if missing:
            raise SoundsError("%s: the crowd bank's patches %s are empty" % (cname, missing))
        banks.append({"role": "crowd", "name": cname, "offset": len(extra), "size": len(cb), "patches": sorted(csz)})
        extra += cb + bytes(-len(cb) % 16)
    for nm in swaps:
        at = big_dir[nm.lower()]
        sb = big[at[0]:at[0] + at[1]]       # whole: one patch, its samples in the header section (main memory)
        if sb[:4] != b"BNKl" or sb[4] != 5 or struct.unpack_from("<H", sb, 6)[0] != 1 or \
                sum(struct.unpack_from("<III", sb, 8)) != len(sb) or not struct.unpack_from("<I", sb, 0x14)[0]:
            raise SoundsError("%s: a swap bank is not a one-patch BNKl version 5 bank" % nm)
        banks.append({"role": "swap", "name": nm, "offset": len(extra), "size": len(sb), "patches": [0]})
        extra += sb + bytes(-len(sb) % 16)
    for b in banks:
        if struct.unpack_from("<I", extra, b["offset"] + 12)[0] > SPU_LIMIT:
            raise SoundsError("%s: over the sound-memory bound" % b["name"])
    prov.setdefault("sounds", []).append({"id": "tricky:%s:%s" % (BIG_PATH, name), "src": {
        "bank": name, "patches": sorted(sizes), "bytes": len(out), "sites": SITES,
        "cheers": sorted(cheers) if crowd_keep else []}})
    so = {"bank": name, "patches": sorted(sizes),
          "world": {"radius": "%08x" % struct.unpack("<I", struct.pack("<f", radius))[0], "history": HISTORY},
          "hit": {"camera_range": "%08x" % struct.unpack("<I", struct.pack("<f", rng))[0], "history": HISTORY,
                  "speeds": curve[0], "volumes": curve[1]},
          "scripts": {str(k): v for k, v in sorted(sids.items())},
          "hits": sorted(hits, key=lambda h: (int(h["instance"].rsplit(":", 1)[1]), h["patch"])),
          "emitters": emitters, "banks": banks,
          "ambient": {"slots": 40, "fade": "%08x" % struct.unpack("<I", struct.pack("<f", _lui_f32(elf, FADE_AT)))[0],
                      "scale": "%08x" % struct.unpack("<I", struct.pack("<f", _lui_f32(elf, SCALE_AT)))[0]}}
    if force_hits:              # IR 1.47 (round MX2): only a world whose boost volumes have hit sounds
        so["force_hits"] = sorted(force_hits, key=lambda h: (int(h["instance"].rsplit(":", 1)[1]), h["patch"]))
    return so, out, extra
