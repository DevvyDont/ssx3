"""SSX (2000)'s per-course configuration in its executable (round OGS; OG.md 36): the frame's clear colour.

SSX (2000) clears the frame to a colour of each course's own before it draws the world, and its sky model is an open
band (OG.md 36.1): above the band's top ring the player sees that colour. The colour is not in the course's files: the
executable holds it, in the course records its game module fills in code ("WorldConf", the same records whose +0x60
is the far plane: OG.md 20.9). This module reads it from the user's own SLUS_200.95 (read only; the importer's disc),
as the game does, with the evidence (addresses in that executable; no code is transcribed):

- 0x21be10 fills 11 records of 0x7C bytes, one per course in the course table's order (0x27e140: 0 Snow Dream ..
  10 Warm Up). It is straight-line stores plus one loop (the defaults: +72, +76, +80 zero), so this module runs it on a
  fake table with a small interpreter for the instruction kinds it uses. The colour is s32 R, G, B (0-255) at +72,
  +76, +80 (the offsets of SSX Tricky's world record: TRICKY.md 15.1).
- 0x186ec8 (the game module's set-up; the game object at *(0x2859e4)) allocates the table (1,364 bytes = 11 x 0x7C,
  tag "WorldConf"), calls the filler, takes the record of the current course (0x27ba84, clamped 0..10), keeps it at
  the game's +0x24 and stores its +72, +76, +80 divided by 255.0 at the game's +72 (an RGB of floats; 0x187348..
  0x1873a0).
- 0x189900, the game's run (the app calls it right after the set-up, 0x183f20), multiplies those floats by 255.0 and
  packs them, R | G << 8 | B << 16, into the screen state's clear colour (0x2913b0 + 4820; 0x1899a4..0x1899fc).
- The frame's clear packet (0x1c3bf0) writes that word with alpha 0x80 (| 0x80000000, 0x1c441c..0x1c4428) as the
  RGBAQ of the sprite that fills the frame before the world draws. The game's destructor (0x187a38, after the run)
  stores black there again (0x187ae4..0x187b28), as SSX 3's cGame::loseFocus does.

The executable must be the one revision this module knows (ELF_SHA256); another one gets no colour and an
`unsupported` entry. Standard library only.
"""
import hashlib
import struct

ELF_PATH = 'SLUS_200.95'
ELF_SHA256 = '899a586adf6b42a8683e48d214441de7c669062c0b9988e89897788a848c49b1'
FILLER = 0x21be10           # the records' filler: a0 = the table
FILLER_END = 0x21c644       # its end (the first instruction after its jr ra's delay slot)
RECORDS, RECORD = 11, 0x7C  # 0x186ec8 allocates 1,364 bytes = 11 x 124
CLEAR = 72                  # a record's clear colour: s32 R, G, B (0-255) at +72, +76, +80
SITES = {'table': 'elf:0x21be10', 'module': 'elf:0x187344', 'run': 'elf:0x1899a4', 'clear': 'elf:0x1c441c'}
EVIDENCE = ('SLUS_200.95: 0x21be10 fills 11 course records of 0x7C bytes; 0x186ec8 (the game module\'s set-up) keeps '
            'the current course\'s record and copies its +72..+80 / 255 to the game\'s +72 (0x187344..0x1873a0); '
            '0x189900 packs them x 255 into the screen\'s clear colour (0x2913b0 + 4820; 0x1899a4..0x1899fc), which '
            'the frame\'s clear sprite draws with alpha 0x80 (0x1c441c..0x1c4428) before the world (OG.md 36)')
# The chain's instruction words, checked on the disc by `check` (CHAIN_CLAIM): (va, word, what it is).
CHAIN = ((0x1872ec, 0x24050554, 'li a1,1364: the table, 11 x 0x7C'),
         (0x18730c, 0x0c086f84, 'jal 0x21be10: the filler'),
         (0x187344, 0x2402007c, 'li v0,124: the record stride'),
         (0x187348, 0x3c01437f, 'lui at,0x437f: 255.0'),
         (0x187358, 0xc4420050, 'lwc1 $f2,80(v0): B'),
         (0x187360, 0xae620024, 'sw v0,36(s3): the record at the game\'s +0x24'),
         (0x187364, 0xc4400048, 'lwc1 $f0,72(v0): R'),
         (0x18736c, 0xc441004c, 'lwc1 $f1,76(v0): G'),
         (0x18739c, 0xb6650048, 'sdr a1,72(s3): R, G / 255 at the game\'s +72'),
         (0x1873a0, 0xae620050, 'sw v0,80(s3): B / 255'),
         (0x183f18, 0x0c061bb2, 'jal 0x186ec8: the set-up'),
         (0x183f20, 0x0c062640, 'jal 0x189900: the run'),
         (0x1899a4, 0xc66c0048, 'lwc1 $f12,72(s3): R / 255'),
         (0x1899fc, 0xae5012d4, 'sw s0,4820(s2): the packed colour'),
         (0x1c441c, 0x8ee212d4, 'lw v0,4820(s7): the clear sprite\'s colour'),
         (0x1c4428, 0x00491025, 'or v0,v0,t1: alpha 0x80 (t1 = 0x80000000)'))


class WorldConfError(ValueError):
    pass


class Elf:
    """A little-endian ELF32 executable's loadable segments by virtual address, and its gp (.reginfo)."""

    def __init__(self, data):
        if data[:4] != b'\x7fELF' or data[4] != 1 or data[5] != 1:
            raise WorldConfError('%s: not a little-endian ELF32 executable' % ELF_PATH)
        self.data = data
        phoff, = struct.unpack_from('<I', data, 28)
        phentsize, phnum = struct.unpack_from('<HH', data, 42)
        self.segs, self.gp = [], None
        for i in range(phnum):
            ptype, off, vaddr, _, filesz, _, _, _ = struct.unpack_from('<8I', data, phoff + i * phentsize)
            if ptype == 1:
                self.segs.append((vaddr, off, filesz))
        shoff, = struct.unpack_from('<I', data, 32)
        shentsize, shnum = struct.unpack_from('<HH', data, 46)
        for i in range(shnum):
            _, stype, _, _, off, size = struct.unpack_from('<6I', data, shoff + i * shentsize)
            if stype == 0x70000006 and size >= 24:          # SHT_MIPS_REGINFO: ri_gp_value at +20
                self.gp, = struct.unpack_from('<I', data, off + 20)
        if self.gp is None:
            raise WorldConfError('%s: no .reginfo (gp)' % ELF_PATH)

    def offset(self, va, n=4):
        for vaddr, off, size in self.segs:
            if vaddr <= va and va + n <= vaddr + size:
                return off + va - vaddr
        raise WorldConfError('%s: address 0x%x is not in a loaded segment' % (ELF_PATH, va))

    def word(self, va):
        return struct.unpack_from('<I', self.data, self.offset(va))[0]


def _s16(x):
    return x - 0x10000 if x & 0x8000 else x


def _s32(x):
    x &= 0xFFFFFFFF
    return x - (1 << 32) if x & 0x80000000 else x


def run_filler(elf, base=0x10000, stack=0x20000):
    """Runs the filler (0x21be10) on a zeroed fake table at @p base; returns the table's 11 x 0x7C bytes. Loads outside
    the fake memory read the executable (its gp constants); stores there, any instruction kind the filler does not
    use, a jump out or a runaway loop raise WorldConfError."""
    mem = bytearray(stack + 0x1000)
    gpr, fpr = [0] * 32, [0] * 32
    gpr[4], gpr[28], gpr[29] = base, _s32(elf.gp), stack
    pc, steps = FILLER, 0

    def addr(w):
        return (gpr[(w >> 21) & 31] + _s16(w & 0xFFFF)) & 0xFFFFFFFF

    def load(a, n):
        if a + n <= len(mem):
            return bytes(mem[a:a + n])
        return elf.data[elf.offset(a, n):elf.offset(a, n) + n]

    def store(a, b):
        if a + len(b) > len(mem):
            raise WorldConfError('filler: a store at 0x%x outside the table and the stack (0x%x)' % (a, pc))
        mem[a:a + len(b)] = b

    def execute(w):
        op, rs, rt, rd = w >> 26, (w >> 21) & 31, (w >> 16) & 31, (w >> 11) & 31
        imm = w & 0xFFFF
        if op == 0:
            fn = w & 63
            if fn == 0:                                     # sll (nop)
                gpr[rd] = _s32(gpr[rt] << ((w >> 6) & 31))
            elif fn in (0x21, 0x2D):                        # addu; daddu (move)
                gpr[rd] = _s32(gpr[rs] + gpr[rt])
            elif fn == 0x2A:                                # slt
                gpr[rd] = 1 if _s32(gpr[rs]) < _s32(gpr[rt]) else 0
            else:
                raise WorldConfError('filler: special function 0x%x at 0x%x' % (fn, pc))
        elif op == 0x09:                                    # addiu (li)
            gpr[rt] = _s32(gpr[rs] + _s16(imm))
        elif op == 0x0F:                                    # lui
            gpr[rt] = _s32(imm << 16)
        elif op == 0x11 and rs == 4:                        # mtc1
            fpr[rd] = gpr[rt] & 0xFFFFFFFF
        elif op in (0x23, 0x31):                            # lw, lwc1
            v, = struct.unpack('<I', load(addr(w), 4))
            if op == 0x23:
                gpr[rt] = _s32(v)
            else:
                fpr[rt] = v
        elif op in (0x2B, 0x39):                            # sw, swc1
            store(addr(w), struct.pack('<I', (gpr[rt] if op == 0x2B else fpr[rt]) & 0xFFFFFFFF))
        elif op == 0x37:                                    # ld
            gpr[rt], = struct.unpack('<Q', load(addr(w), 8))
        elif op == 0x3F:                                    # sd
            store(addr(w), struct.pack('<Q', gpr[rt] & 0xFFFFFFFFFFFFFFFF))
        else:
            raise WorldConfError('filler: instruction 0x%08x at 0x%x' % (w, pc))
        gpr[0] = 0

    while True:
        steps += 1
        if steps > 100000 or not FILLER <= pc < FILLER_END:
            raise WorldConfError('filler: left its body at 0x%x' % pc)
        w = elf.word(pc)
        if w >> 26 == 0 and w & 63 == 8 and (w >> 21) & 31 == 31:     # jr ra: run the delay slot, done
            execute(elf.word(pc + 4))
            break
        if w >> 26 in (0x04, 0x05):                                    # beq, bne, with the delay slot
            a, b = gpr[(w >> 21) & 31], gpr[(w >> 16) & 31]
            taken = (a == b) if w >> 26 == 0x04 else (a != b)
            target = pc + 4 + (_s16(w & 0xFFFF) << 2)
            pc += 4
            execute(elf.word(pc))
            pc = target if taken else pc + 4
            continue
        if w >> 26 in (0x02, 0x03, 0x14, 0x15, 0x01, 0x06, 0x07) or (w >> 26 == 0 and w & 63 in (8, 9)):
            raise WorldConfError('filler: an unexpected branch or jump at 0x%x' % pc)
        execute(w)
        pc += 4
    return bytes(mem[base:base + RECORDS * RECORD])


def _elf(disc):
    data = disc.read(ELF_PATH)
    digest = hashlib.sha256(data).hexdigest()
    if digest != ELF_SHA256:
        raise WorldConfError('%s: sha256 %s is an unsupported revision' % (ELF_PATH, digest))
    return Elf(data), digest


def read(disc):
    """-> ({course index: (r, g, b)}, the executable's sha256) from the disc's SLUS_200.95 (WorldConfError when it is
    not the known revision or the table does not decode)."""
    elf, digest = _elf(disc)
    table = run_filler(elf)
    out = {}
    for k in range(RECORDS):
        rgb = struct.unpack_from('<3i', table, k * RECORD + CLEAR)
        if not all(0 <= c <= 255 for c in rgb):
            raise WorldConfError('%s: course %d\'s clear colour %r is out of range' % (ELF_PATH, k, rgb))
        out[k] = tuple(rgb)
    return out, digest


def chain_ok(elf):
    """True when the executable's words at CHAIN are the evidence's instructions (the `check` claim)."""
    return all(elf.word(va) == w for va, w, _ in CHAIN)
