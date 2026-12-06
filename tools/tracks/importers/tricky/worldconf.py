"""SSX Tricky's per-world configuration in its executable (round R4; TRICKY.md 15): the frame's clear colour.

Tricky clears the frame to a colour of each world's own before it draws the world, and the sky's model is an open
band (TRICKY.md 15.1): above it, the player sees that colour. The colour is not in the world's files. The executable
holds it, in a table its game module fills in code. This module reads it from the user's own SLUS_203.26 (read only;
the importer's disc), as the game does, with the evidence (addresses in that executable; no code is transcribed):

- 0x257dc0 fills a table of 13 records of 148 bytes, one per world in the order of the world-name table at 0x332f28
  (28-byte entries, the world's code name at +16: gari, snow, ..., alaska, ssxfe). It is straight-line stores plus one
  loop, so this module runs it on a fake table with a small interpreter for the 21 instruction kinds it uses.
- 0x17e148 (the game module's set-up) takes the record of the current world (index at 0x32b390 + 11000, clamped to
  12) and stores its s32 words +72, +76, +80 divided by 255 at the module's +92 (an RGB of floats).
- 0x180d08 (the module gaining focus) calls the graphics manager's slot at vtable +104 (0x1e8e20, the screen clear
  colour: x 255 into +5924) with the module's +92. The frame's clear (0x1e4288) fills the frame with it, alpha 0x80.
  Leaving the module (0x17ecf4) sets black again, as SSX 3's cGame::loseFocus does.

The executable must be the one revision this module knows (ELF_SHA256); another one gets no colour and an
`unsupported` entry. Standard library only.
"""
import hashlib
import struct

ELF_PATH = "SLUS_203.26"
ELF_SHA256 = "494f94e0e4cebf09e282c4747f6426857b770ed0a11dc6568725fe39755bcf66"
FILLER = 0x257dc0           # the table's filler: a0 = the table
FILLER_END = 0x259028       # its end (the first instruction after its jr ra)
RECORDS, RECORD = 13, 148   # 0x17e148 allocates 1,924 bytes = 13 x 148
CLEAR = 72                  # a record's clear colour: s32 R, G, B (0-255) at +72, +76, +80
NAMES, NAME_STRIDE, NAME_CODE = 0x332f28, 28, 16
SITES = {"table": "elf:0x257dc0", "module": "elf:0x17e5f0", "focus": "elf:0x180d08", "setter": "elf:0x1e8e20",
         "clear": "elf:0x1e4350"}
EVIDENCE = ("SLUS_203.26: 0x257dc0 fills a 13 x 148-byte world table; 0x17e5f0 copies the world's record +72..+80 "
            "/ 255 into the game module's +92; 0x180d08 (the module gaining focus) passes it to the graphics "
            "manager's screen clear colour (0x1e8e20, read by the frame clear at 0x1e4350); 0x17ecf4 sets black "
            "on leaving (TRICKY.md 15)")


# Round T5F (notes/tracks/FREESTYLE.md 1): Showoff's clock. The world-name table's word +12 is each course's Showoff
# time in 1/100 s (Garibaldi 12,000, Alaska 13,500, Untracked and the tutorial 0, the others 9,000). The race manager's
# set-up (0x113740, vtable 0x364808) stores table[course] +12 / 100 as its clock (+20, seconds) in game modes 3 / 5 and
# 0 otherwise; its update (0x113820) takes 1/60 s off it each frame in modes 3 / 5 and at 0 runs the finish (0x11da40)
# for every rider; a race-line event of code 12 (the file's 11) adds its argument in seconds (0x11a348 -> 0x11e6f8).
CLOCK = 12                  # a name-table entry's Showoff time, 1/100 s
CLOCK_SITES = {"setup": "elf:0x113784", "update": "elf:0x1138b0", "gate": "elf:0x11e6f8"}
CLOCK_EVIDENCE = ("SLUS_203.26: 0x113784 stores the world-name table's +12 (0x332f28 + 28 x course) / 100 as the race "
                  "manager's clock (+20, s) in game modes 3 / 5 (Showoff); 0x1138b0 counts it down by 1/60 a frame and "
                  "at 0 runs the finish (0x11da40) for every rider; race-line code 12 (the file's 11) adds its "
                  "argument (0x11e6f8)")

# Round T5F4 (notes/tracks/FREESTYLE.md 7.2): Showoff's medals by points. The medal routine 0x16baa8 (score, course)
# -> 0 gold, 1 silver, 2 bronze, 3 none, run by 0x114024 in game modes 3 / 5 with the rider's score: for course 6
# (Pipedream) three constants in its code (score > each: gold, silver, bronze), for the others the row of the table at
# 0x335370 that 0x16ba60 finds by the course's index (8 rows of 4 words: course, gold, silver, bronze; the first column
# the score reaches, score >= value). A course with no row gets the last row (Alaska's) from 0x16ba60's fallback; no
# such course runs Showoff in the port (Untracked runs SSX 3's jam: FREESTYLE.md 7.3), so none is given one here.
MEDALS, MEDAL_ROWS, MEDAL_ROW = 0x335370, 8, 16
MEDAL_CODE_COURSE = (0x16baac, 6)       # the routine's `li v0, 6`: the course its constants are for
MEDAL_CODE = ((0x16bac4, 0x16bac8), (0x16bad8, 0x16badc), (0x16bae8, 0x16baf8))  # lui / ori pairs: score > the word
MEDAL_SITES = {"routine": "elf:0x16baa8", "table": "elf:0x335370", "lookup": "elf:0x16ba60", "caller": "elf:0x114024"}
MEDAL_EVIDENCE = ("SLUS_203.26: 0x114024 runs the medal routine 0x16baa8 (score, course) in game modes 3 / 5 "
                  "(Showoff); it gives gold, silver or bronze by the first threshold the score reaches: course 6's "
                  "three constants in its code (score > each), the others' row of the table at 0x335370 (course, "
                  "gold, silver, bronze; found by 0x16ba60)")


class WorldConfError(ValueError):
    pass


class Elf:
    """A little-endian ELF32 executable's loadable segments, by virtual address."""

    def __init__(self, data):
        if data[:4] != b"\x7fELF" or data[4] != 1 or data[5] != 1:
            raise WorldConfError("%s: not a little-endian ELF32 executable" % ELF_PATH)
        self.data = data
        phoff, = struct.unpack_from("<I", data, 28)
        phentsize, phnum = struct.unpack_from("<HH", data, 42)
        self.segs = []
        for i in range(phnum):
            ptype, off, vaddr, _, filesz, _, _, _ = struct.unpack_from("<8I", data, phoff + i * phentsize)
            if ptype == 1:
                self.segs.append((vaddr, off, filesz))

    def offset(self, va, n=4):
        for vaddr, off, size in self.segs:
            if vaddr <= va and va + n <= vaddr + size:
                return off + va - vaddr
        raise WorldConfError("%s: address 0x%x is not in a loaded segment" % (ELF_PATH, va))

    def word(self, va):
        return struct.unpack_from("<I", self.data, self.offset(va))[0]

    def cstr(self, va):
        o = self.offset(va, 1)
        return self.data[o:self.data.index(b"\0", o)].decode("latin-1")


def _s16(x):
    return x - 0x10000 if x & 0x8000 else x


def _s32(x):
    x &= 0xFFFFFFFF
    return x - (1 << 32) if x & 0x80000000 else x


def run_filler(elf, base=0x10000, stack=0x20000):
    """Runs the filler (0x257dc0) on a zeroed fake table at @p base; returns the table's 13 x 148 bytes. Only the
    instruction kinds the filler uses are known; any other one, a jump out or a runaway loop raises WorldConfError."""
    mem = bytearray(stack + 0x1000)
    gpr, fpr = [0] * 32, [0] * 32
    gpr[4], gpr[29] = base, stack
    pc, steps = FILLER, 0

    def addr(w):
        return (gpr[(w >> 21) & 31] + _s16(w & 0xFFFF)) & 0xFFFFFFFF

    def execute(w):
        op, rs, rt, rd = w >> 26, (w >> 21) & 31, (w >> 16) & 31, (w >> 11) & 31
        imm = w & 0xFFFF
        if op == 0:
            fn = w & 63
            if fn == 0:                                     # sll
                gpr[rd] = _s32(gpr[rt] << ((w >> 6) & 31))
            elif fn == 0x21:                                # addu
                gpr[rd] = _s32(gpr[rs] + gpr[rt])
            elif fn == 0x2D:                                # daddu
                gpr[rd] = (gpr[rs] + gpr[rt]) & 0xFFFFFFFFFFFFFFFF
            elif fn == 0x18:                                # mult (R5900: rd = lo)
                gpr[rd] = _s32(_s32(gpr[rs]) * _s32(gpr[rt]))
            else:
                raise WorldConfError("filler: special function 0x%x at 0x%x" % (fn, pc))
        elif op == 0x09:                                    # addiu
            gpr[rt] = _s32(gpr[rs] + _s16(imm))
        elif op == 0x0F:                                    # lui
            gpr[rt] = _s32(imm << 16)
        elif op == 0x0D:                                    # ori
            gpr[rt] = gpr[rs] | imm
        elif op == 0x0A:                                    # slti
            gpr[rt] = 1 if _s32(gpr[rs]) < _s16(imm) else 0
        elif op == 0x11 and rs == 4:                        # mtc1
            fpr[rd] = gpr[rt] & 0xFFFFFFFF
        elif op in (0x23, 0x31):                            # lw, lwc1
            v = struct.unpack_from("<I", mem, addr(w))[0]
            if op == 0x23:
                gpr[rt] = _s32(v)
            else:
                fpr[rt] = v
        elif op in (0x2B, 0x39):                            # sw, swc1
            struct.pack_into("<I", mem, addr(w), (gpr[rt] if op == 0x2B else fpr[rt]) & 0xFFFFFFFF)
        elif op in (0x37, 0x1B):                            # ld; ldr (its ldl pair at +7 checked below)
            gpr[rt] = struct.unpack_from("<Q", mem, addr(w))[0]
        elif op in (0x3F, 0x2D):                            # sd; sdr (its sdl pair checked below)
            struct.pack_into("<Q", mem, addr(w), gpr[rt] & 0xFFFFFFFFFFFFFFFF)
        elif op in (0x1A, 0x2C):                            # ldl, sdl: the other half of an 8-byte unaligned pair
            nxt = elf.word(pc + 4)
            pair = {0x1A: 0x1B, 0x2C: 0x2D}[op]
            if nxt >> 26 != pair or (nxt >> 16) & 31 != rt or (nxt >> 21) & 31 != rs or \
                    _s16(imm) != _s16(nxt & 0xFFFF) + 7:
                raise WorldConfError("filler: an unpaired unaligned access at 0x%x" % pc)
        else:
            raise WorldConfError("filler: instruction 0x%08x at 0x%x" % (w, pc))
        gpr[0] = 0

    while True:
        steps += 1
        if steps > 100000 or not FILLER <= pc < FILLER_END:
            raise WorldConfError("filler: left its body at 0x%x" % pc)
        w = elf.word(pc)
        if w >> 26 == 0 and w & 63 == 8 and (w >> 21) & 31 == 31:     # jr ra: run the delay slot, done
            execute(elf.word(pc + 4))
            break
        if w >> 26 == 0x05:                                            # bne, with its delay slot
            taken = gpr[(w >> 21) & 31] != gpr[(w >> 16) & 31]
            target = pc + 4 + (_s16(w & 0xFFFF) << 2)
            pc += 4
            execute(elf.word(pc))
            pc = target if taken else pc + 4
            continue
        if w >> 26 in (0x02, 0x03, 0x04, 0x14, 0x15, 0x01) or (w >> 26 == 0 and w & 63 in (8, 9)):
            raise WorldConfError("filler: an unexpected branch or jump at 0x%x" % pc)
        execute(w)
        pc += 4
    return bytes(mem[base:base + RECORDS * RECORD])


def read(disc):
    """-> ({world code: (r, g, b)}, the executable's sha256) from the disc's SLUS_203.26 (WorldConfError when it is not
    the known revision or the table does not decode)."""
    data = disc.read(ELF_PATH)
    digest = hashlib.sha256(data).hexdigest()
    if digest != ELF_SHA256:
        raise WorldConfError("%s: sha256 %s is an unsupported revision" % (ELF_PATH, digest))
    elf = Elf(data)
    table = run_filler(elf)
    out = {}
    for k in range(RECORDS):
        code = elf.cstr(elf.word(NAMES + k * NAME_STRIDE + NAME_CODE))
        rgb = struct.unpack_from("<3i", table, k * RECORD + CLEAR)
        if not all(0 <= c <= 255 for c in rgb):
            raise WorldConfError("%s: world %s's clear colour %r is out of range" % (ELF_PATH, code, rgb))
        out[code] = tuple(rgb)
    return out, digest


def showoff_clocks(disc):
    """-> ({world code: Showoff's clock in 1/100 s, 0 for none}, the executable's sha256) from the disc's SLUS_203.26
    (WorldConfError when it is not the known revision): the world-name table's word +12 (CLOCK_EVIDENCE)."""
    data = disc.read(ELF_PATH)
    digest = hashlib.sha256(data).hexdigest()
    if digest != ELF_SHA256:
        raise WorldConfError("%s: sha256 %s is an unsupported revision" % (ELF_PATH, digest))
    elf = Elf(data)
    out = {}
    for k in range(RECORDS):
        code = elf.cstr(elf.word(NAMES + k * NAME_STRIDE + NAME_CODE))
        cs = elf.word(NAMES + k * NAME_STRIDE + CLOCK)
        if cs > 60000:
            raise WorldConfError("%s: world %s's Showoff clock %d (1/100 s) is out of range" % (ELF_PATH, code, cs))
        out[code] = cs
    return out, digest


def _lui_ori(elf, lui, ori):
    """The 32-bit constant a `lui r, hi` at @p lui and an `ori r, r, lo` at @p ori build (WorldConfError otherwise)."""
    a, b = elf.word(lui), elf.word(ori)
    r = (a >> 16) & 31
    if a >> 26 != 0x0F or b >> 26 != 0x0D or (b >> 21) & 31 != r or (b >> 16) & 31 != r:
        raise WorldConfError("%s: 0x%x / 0x%x are not a lui / ori pair (%08x %08x)" % (ELF_PATH, lui, ori, a, b))
    return (a & 0xFFFF) << 16 | (b & 0xFFFF)


def showoff_medals(disc):
    """-> ({world code: (gold, silver, bronze) points, the least score of each}, the executable's sha256) from the
    disc's SLUS_203.26 (WorldConfError when it is not the known revision): MEDAL_EVIDENCE. Courses with neither a row
    nor the code's constants are not in the result."""
    data = disc.read(ELF_PATH)
    digest = hashlib.sha256(data).hexdigest()
    if digest != ELF_SHA256:
        raise WorldConfError("%s: sha256 %s is an unsupported revision" % (ELF_PATH, digest))
    elf = Elf(data)
    codes = [elf.cstr(elf.word(NAMES + k * NAME_STRIDE + NAME_CODE)) for k in range(RECORDS)]
    out = {}
    for r in range(MEDAL_ROWS):
        course, gold, silver, bronze = (elf.word(MEDALS + r * MEDAL_ROW + 4 * i) for i in range(4))
        if course >= RECORDS or not 0 < bronze <= silver <= gold <= 10000000:
            raise WorldConfError("%s: medal row %d (course %d: %d / %d / %d) is out of range" % (
                ELF_PATH, r, course, gold, silver, bronze))
        out[codes[course]] = (gold, silver, bronze)
    va, course = MEDAL_CODE_COURSE
    if elf.word(va) != 0x24020000 | course:     # addiu v0, zero, 6
        raise WorldConfError("%s: 0x%x is not the medal routine's course test (%08x)" % (ELF_PATH, va, elf.word(va)))
    gold, silver, bronze = (_lui_ori(elf, lui, ori) + 1 for lui, ori in MEDAL_CODE)
    if not 0 < bronze <= silver <= gold <= 10000000:
        raise WorldConfError("%s: course %d's medal constants %d / %d / %d" % (ELF_PATH, course, gold, silver, bronze))
    out[codes[course]] = (gold, silver, bronze)
    return out, digest
