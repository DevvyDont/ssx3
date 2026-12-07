#!/usr/bin/env python3
"""VU micro-mode disassembler (PS2 VU0 / VU1), plus a VIF / DMA chain walker that rebuilds VU memory images.

    python3 tools/pc/vudis.py --elf ssx3/disc/SLUS_207.72 --chain 0x43BD00 [--chain ...] [--tte] [--vu 0|1]
                                [--entry 0x570=name ...] [--images DIR] [--check] [-o FILE]
    python3 tools/pc/vudis.py --raw FILE [--load 0x0] ...

--chain walks a DMA source chain in the ELF (tags cnt / next / ref / refe / refs / call / ret / end; --tte when the
channel transfers the tag's upper 64 bits to the VIF) and runs its VIF codes (STCYCL, STMASK, STMOD, STROW, STCOL,
OFFSET, BASE, ITOP, MSCAL / MSCALF / MSCNT, FLUSH*, MARK, MPG, UNPACK, DIRECT / DIRECTHL). MPG fills micro memory,
UNPACK (all formats; CL / WL, STMOD and STMASK are honoured only as far as noted in the listing) fills data memory.
--raw takes a micro-memory image instead. The listing shows every loaded instruction pair: address, the two words,
the upper and lower instruction, the flag bits (I E M D T) and labels for entries and branch targets. With --images
DIR it also writes DIR/micro.bin and DIR/data.bin (data memory as the chain leaves it) for an interpreter.
--check exits non-zero when a word does not decode or a branch leaves the loaded code.

The listing of game microcode is game code: write it to a scratch directory, never to a tracked file.

Encodings: the VU micro-mode opcode maps as public documentation describes them (VU User's Manual layout; the PCSX2
VU interpreter's dispatch tables were used to check the upper FD_xx and lower T3_xx maps). Micro instructions are
64 bits: the lower instruction is the word at the lower address, the upper the word above it.

Module use: decode(lo, hi, pc, vu) -> Pair; walk_chain(read, vaddr, tte) -> Vif;
disassemble(image, base, loaded, entries, vu) -> (lines, pairs, problems).
"""
import argparse
import struct
import sys
from pathlib import Path

DEST = "xyzw"
BC = "xyzw"


def dest_s(d):
    s = "".join(c for i, c in enumerate(DEST) if d & (8 >> i))
    return s or "-"


def sx(v, bits):
    v &= (1 << bits) - 1
    return v - (1 << bits) if v & (1 << (bits - 1)) else v


# --------------------------------------------------------------------------------------------------- upper (FMAC)
# opcode bits 5-0; 0x3C-0x3F use the 11-bit "special" index (bits 10-6 << 2) | (bits 1-0)
UPPER = {}
for _i, _n in enumerate(("add", "sub", "madd", "msub", "max", "mini", "mul")):
    for _b in range(4):
        UPPER[_i * 4 + _b] = (_n, "bc", _b)
UPPER.update({0x1C: ("mul", "q", None), 0x1D: ("max", "i", None), 0x1E: ("mul", "i", None),
              0x1F: ("mini", "i", None), 0x20: ("add", "q", None), 0x21: ("madd", "q", None),
              0x22: ("add", "i", None), 0x23: ("madd", "i", None), 0x24: ("sub", "q", None),
              0x25: ("msub", "q", None), 0x26: ("sub", "i", None), 0x27: ("msub", "i", None),
              0x28: ("add", "", None), 0x29: ("madd", "", None), 0x2A: ("mul", "", None), 0x2B: ("max", "", None),
              0x2C: ("sub", "", None), 0x2D: ("msub", "", None), 0x2E: ("opmsub", "", None),
              0x2F: ("mini", "", None)})
USPECIAL = {}
for _i, _n in enumerate(("adda", "suba", "madda", "msuba")):
    for _b in range(4):
        USPECIAL[_i * 4 + _b] = (_n, "bc", _b)
for _b, _s in enumerate((0, 4, 12, 15)):
    USPECIAL[0x10 + _b] = ("itof%d" % _s, "conv", _s)
    USPECIAL[0x14 + _b] = ("ftoi%d" % _s, "conv", _s)
for _b in range(4):
    USPECIAL[0x18 + _b] = ("mula", "bc", _b)
USPECIAL.update({0x1C: ("mula", "q", None), 0x1D: ("abs", "conv", None), 0x1E: ("mula", "i", None),
                 0x1F: ("clip", "clip", None), 0x20: ("adda", "q", None), 0x21: ("madda", "q", None),
                 0x22: ("adda", "i", None), 0x23: ("madda", "i", None), 0x24: ("suba", "q", None),
                 0x25: ("msuba", "q", None), 0x26: ("suba", "i", None), 0x27: ("msuba", "i", None),
                 0x28: ("adda", "", None), 0x29: ("madda", "", None), 0x2A: ("mula", "", None),
                 0x2C: ("suba", "", None), 0x2D: ("msuba", "", None), 0x2E: ("opmula", "", None),
                 0x2F: ("nop", "nop", None)})


class Upper:
    """op: base name (add, madda, clip, ftoi4, nop...); form: 'bc' / 'q' / 'i' / '' / 'conv' / 'clip' / 'nop';
    acc: writes ACC; bc: broadcast field; dest mask; fd / fs / ft register numbers."""

    def __init__(self, w):
        self.word = w
        self.dest = (w >> 21) & 15
        self.ft = (w >> 16) & 31
        self.fs = (w >> 11) & 31
        self.fd = (w >> 6) & 31
        op = w & 0x3F
        if op >= 0x3C:
            key = ((w >> 6) & 0x1F) << 2 | (w & 3)
            ent = USPECIAL.get(key)
            self.acc = True
        else:
            ent = UPPER.get(op)
            self.acc = False
        self.valid = ent is not None
        self.op, self.form, self.arg = ent if ent else ("?", "?", None)
        if self.op == "opmsub":
            self.acc = False
        if self.form in ("conv", "clip", "nop"):
            self.acc = False

    @property
    def bc(self):
        return self.arg if self.form == "bc" else None

    def text(self):
        if not self.valid:
            return ".word 0x%08X (upper ?)" % self.word
        d = dest_s(self.dest)
        if self.form == "nop":
            return "nop"
        if self.form == "clip":
            return "clipw.xyz vf%d, vf%dw" % (self.fs, self.ft)
        if self.form == "conv":
            return "%s.%s vf%d, vf%d" % (self.op, d, self.ft, self.fs)
        tgt = "ACC" if self.acc else "vf%d" % self.fd
        if self.form == "bc":
            return "%s%s.%s %s, vf%d, vf%d%s" % (self.op, BC[self.arg], d, tgt, self.fs, self.ft, BC[self.arg])
        if self.form in ("q", "i"):
            return "%s%s.%s %s, vf%d, %s" % (self.op, self.form, d, tgt, self.fs, self.form.upper())
        return "%s.%s %s, vf%d, vf%d" % (self.op, d, tgt, self.fs, self.ft)


# --------------------------------------------------------------------------------------------------- lower
LOWER = {0x00: "lq", 0x01: "sq", 0x04: "ilw", 0x05: "isw", 0x08: "iaddiu", 0x09: "isubiu", 0x10: "fceq",
         0x11: "fcset", 0x12: "fcand", 0x13: "fcor", 0x14: "fseq", 0x15: "fsset", 0x16: "fsand", 0x17: "fsor",
         0x18: "fmeq", 0x1A: "fmand", 0x1B: "fmor", 0x1C: "fcget", 0x20: "b", 0x21: "bal", 0x24: "jr",
         0x25: "jalr", 0x28: "ibeq", 0x29: "ibne", 0x2C: "ibltz", 0x2D: "ibgtz", 0x2E: "iblez", 0x2F: "ibgez"}
LOWER40 = {0x30: "iadd", 0x31: "isub", 0x32: "iaddi", 0x34: "iand", 0x35: "ior"}
# 0x40 group, bits 5-0 = 0x3C-0x3F: index (bits 10-6 << 2) | (bits 1-0)
LOWER_T3 = {0x30: "move", 0x31: "mr32", 0x34: "lqi", 0x35: "sqi", 0x36: "lqd", 0x37: "sqd", 0x38: "div",
            0x39: "sqrt", 0x3A: "rsqrt", 0x3B: "waitq", 0x3C: "mtir", 0x3D: "mfir", 0x3E: "ilwr", 0x3F: "iswr",
            0x40: "rnext", 0x41: "rget", 0x42: "rinit", 0x43: "rxor", 0x64: "mfp", 0x68: "xtop", 0x69: "xitop",
            0x6C: "xgkick", 0x70: "esadd", 0x71: "ersadd", 0x72: "eleng", 0x73: "erleng", 0x74: "eatanxy",
            0x75: "eatanxz", 0x76: "esum", 0x78: "esqrt", 0x79: "ersqrt", 0x7A: "ercpr", 0x7B: "waitp",
            0x7C: "esin", 0x7D: "eatan", 0x7E: "eexp"}
BRANCHES = {"b", "bal", "ibeq", "ibne", "ibltz", "ibgtz", "iblez", "ibgez"}
JUMPS = {"jr", "jalr"}


class Lower:
    """name; it / is / id (VI numbers, bits 20-16 / 15-11 / 10-6); ft / fs for VF forms; dest; fsf / ftf (bits
    22-21 / 24-23); imm (sign-extended where the instruction is signed); target (branch, byte address)."""

    def __init__(self, w, pc, pcmask=0xFFF):
        self.word = w
        self.it = self.ft = (w >> 16) & 31
        self.is_ = self.fs = (w >> 11) & 31
        self.id = (w >> 6) & 31
        self.dest = (w >> 21) & 15
        self.fsf = (w >> 21) & 3
        self.ftf = (w >> 23) & 3
        self.target = None
        self.imm = None
        op = (w >> 25) & 0x7F
        if op == 0x40:
            f = w & 0x3F
            if f >= 0x3C:
                name = LOWER_T3.get(((w >> 6) & 0x1F) << 2 | (w & 3))
            else:
                name = LOWER40.get(f)
        else:
            name = LOWER.get(op)
        self.valid = name is not None
        self.name = name or "?"
        n = self.name
        if n in ("lq", "sq", "ilw", "isw") or n in BRANCHES:
            self.imm = sx(w, 11)
        elif n in ("iaddiu", "isubiu"):
            self.imm = ((w >> 10) & 0x7800) | (w & 0x7FF)
        elif n in ("fceq", "fcset", "fcand", "fcor"):
            self.imm = w & 0xFFFFFF
        elif n in ("fseq", "fsset", "fsand", "fsor"):
            self.imm = ((w >> 10) & 0x800) | (w & 0x7FF)
        elif n == "iaddi":
            self.imm = sx(w >> 6, 5)
        if n in BRANCHES:
            self.target = (pc + 8 + self.imm * 8) & pcmask      # micro memory wraps: 4 KB (VU0), 16 KB (VU1)
        # a lower NOP is "move vf0, vf0" with an empty dest mask
        self.is_nop = n == "move" and self.dest == 0 and self.ft == 0 and self.fs == 0

    def text(self, label=None):
        if not self.valid:
            return ".word 0x%08X (lower ?)" % self.word
        n, d = self.name, dest_s(self.dest)
        F = "xyzw"
        it, is_, id_ = "vi%d" % self.it, "vi%d" % self.is_, "vi%d" % self.id
        tgt = label(self.target) if (label and self.target is not None) else (
            "0x%X" % self.target if self.target is not None else "")
        if self.is_nop:
            return "nop"
        if n == "lq":
            return "lq.%s vf%d, %d(%s)" % (d, self.ft, self.imm, is_)
        if n == "sq":
            return "sq.%s vf%d, %d(%s)" % (d, self.fs, self.imm, it)
        if n in ("ilw", "isw"):
            return "%s.%s %s, %d(%s)" % (n, d, it, self.imm, is_)
        if n in ("iaddiu", "isubiu"):
            return "%s %s, %s, 0x%X" % (n, it, is_, self.imm)
        if n in ("fceq", "fcand", "fcor"):
            return "%s vi1, 0x%06X" % (n, self.imm)
        if n == "fcset":
            return "fcset 0x%06X" % self.imm
        if n in ("fseq", "fsand", "fsor"):
            return "%s %s, 0x%03X" % (n, it, self.imm)
        if n == "fsset":
            return "fsset 0x%03X" % self.imm
        if n in ("fmeq", "fmand", "fmor"):
            return "%s %s, %s" % (n, it, is_)
        if n == "fcget":
            return "fcget %s" % it
        if n == "b":
            return "b %s" % tgt
        if n == "bal":
            return "bal %s, %s" % (it, tgt)
        if n == "jr":
            return "jr %s" % is_
        if n == "jalr":
            return "jalr %s, %s" % (it, is_)
        if n in ("ibeq", "ibne"):
            return "%s %s, %s, %s" % (n, it, is_, tgt)
        if n in BRANCHES:
            return "%s %s, %s" % (n, is_, tgt)
        if n in ("iadd", "isub", "iand", "ior"):
            return "%s %s, %s, %s" % (n, id_, is_, it)
        if n == "iaddi":
            return "iaddi %s, %s, %d" % (it, is_, self.imm)
        if n in ("move", "mr32"):
            return "%s.%s vf%d, vf%d" % (n, d, self.ft, self.fs)
        if n == "lqi":
            return "lqi.%s vf%d, (%s++)" % (d, self.ft, is_)
        if n == "sqi":
            return "sqi.%s vf%d, (%s++)" % (d, self.fs, it)
        if n == "lqd":
            return "lqd.%s vf%d, (--%s)" % (d, self.ft, is_)
        if n == "sqd":
            return "sqd.%s vf%d, (--%s)" % (d, self.fs, it)
        if n in ("div", "rsqrt"):
            return "%s Q, vf%d%s, vf%d%s" % (n, self.fs, F[self.fsf], self.ft, F[self.ftf])
        if n == "sqrt":
            return "sqrt Q, vf%d%s" % (self.ft, F[self.ftf])
        if n in ("waitq", "waitp"):
            return n
        if n == "mtir":
            return "mtir %s, vf%d%s" % (it, self.fs, F[self.fsf])
        if n == "mfir":
            return "mfir.%s vf%d, %s" % (d, self.ft, is_)
        if n in ("ilwr", "iswr"):
            return "%s.%s %s, (%s)" % (n, d, it, is_)
        if n in ("rnext", "rget"):
            return "%s.%s vf%d, R" % (n, d, self.ft)
        if n in ("rinit", "rxor"):
            return "%s R, vf%d%s" % (n, self.fs, F[self.fsf])
        if n == "mfp":
            return "mfp.%s vf%d, P" % (d, self.ft)
        if n in ("xtop", "xitop"):
            return "%s %s" % (n, it)
        if n == "xgkick":
            return "xgkick %s" % is_
        if n in ("esadd", "ersadd", "eleng", "erleng", "eatanxy", "eatanxz", "esum"):
            return "%s P, vf%d" % (n, self.fs)
        return "%s P, vf%d%s" % (n, self.fs, F[self.fsf])     # esqrt ersqrt ercpr esin eatan eexp


class Pair:
    def __init__(self, lo, hi, pc, vu=0):
        self.pc, self.lo_word, self.hi_word = pc, lo, hi
        self.I = bool(hi >> 31 & 1)
        self.E = bool(hi >> 30 & 1)
        self.M = bool(hi >> 29 & 1)
        self.D = bool(hi >> 28 & 1)
        self.T = bool(hi >> 27 & 1)
        self.upper = Upper(hi & 0x07FFFFFF)
        # with the I bit the lower word is a float immediate for the I register, not an instruction
        self.lower = None if self.I else Lower(lo, pc, 0xFFF if vu == 0 else 0x3FFF)
        self.imm_f = struct.unpack("<f", struct.pack("<I", lo))[0] if self.I else None

    @property
    def valid(self):
        return self.upper.valid and (self.lower is None or self.lower.valid)

    def flags(self):
        return "".join(c if getattr(self, c) else "." for c in "IEMDT")

    def text(self, label=None):
        lo = "loi %s  ; 0x%08X" % (repr(self.imm_f), self.lo_word) if self.I else self.lower.text(label)
        return "%-34s %s" % (self.upper.text(), lo)


def decode(lo, hi, pc, vu=0):
    return Pair(lo, hi, pc, vu)


# --------------------------------------------------------------------------------------------------- VIF / DMA
class Vif:
    """VU memory as a chain leaves it: micro (bytes), data (bytes), loaded (set of micro byte addresses), events."""

    def __init__(self, vu):
        self.vu = vu
        self.micro = bytearray(0x1000 if vu == 0 else 0x4000)
        self.data = bytearray(0x1000 if vu == 0 else 0x4000)
        self.loaded = set()
        self.dwritten = set()
        self.events = []
        self.cl = self.wl = 1
        self.mode = 0
        self.mask = 0
        self.row = [0] * 4
        self.col = [0] * 4
        self.tops = 0
        self.unknown = []

    def mpg(self, addr, words):
        for k in range(0, len(words), 2):
            a = (addr + k * 4) % len(self.micro)
            struct.pack_into("<II", self.micro, a, words[k], words[k + 1])
            self.loaded.add(a)

    def unpack(self, cmd, imm, num, words):
        vn, vl = (cmd >> 2) & 3, cmd & 3
        masked = bool(cmd & 0x10)
        usn = bool(imm & 0x4000)
        addr = imm & 0x3FF
        if imm & 0x8000:
            addr += self.tops
        bits = 32 >> vl
        nelem = vn + 1
        raw = b"".join(struct.pack("<I", w) for w in words)
        vals = []
        if vn == 3 and vl == 3:         # V4-5: RGBA 5551
            for k in range(num):
                h = struct.unpack_from("<H", raw, 2 * k)[0]
                vals.append([(h & 31) << 3, (h >> 5 & 31) << 3, (h >> 10 & 31) << 3, (h >> 15 & 1) << 7])
        else:
            fmt = {32: "I", 16: "H", 8: "B"}[bits]
            for k in range(num):
                e = []
                for j in range(nelem):
                    v = struct.unpack_from("<" + fmt, raw, (k * nelem + j) * bits // 8)[0]
                    if bits < 32 and not usn and v & (1 << (bits - 1)):
                        v -= 1 << bits
                    e.append(v & 0xFFFFFFFF)
                if nelem == 1:
                    e = e * 4
                elif nelem == 2:
                    e = e + [0, 0]          # z / w undefined for V2: left as 0 here
                elif nelem == 3:
                    e = e + [0]
                vals.append(e)
        size = len(self.data) // 16
        qw = addr
        for k, e in enumerate(vals):
            if self.cl >= self.wl:
                cyc = k % self.wl
                qw_k = addr + (k // self.wl) * self.cl + cyc
            else:
                qw_k = addr + k     # fill-mode writes (WL > CL) are not modelled: listed only
            a = (qw_k % size) * 16
            for j in range(4):
                v = e[j]
                if self.mode == 1:
                    v = (v + self.row[j]) & 0xFFFFFFFF
                elif self.mode == 2:
                    self.row[j] = (v + self.row[j]) & 0xFFFFFFFF
                    v = self.row[j]
                struct.pack_into("<I", self.data, a + 4 * j, v)
            self.dwritten.add(qw_k % size)
            qw = qw_k
        note = " (masked: STMASK 0x%08X not applied)" % self.mask if masked and self.mask else ""
        note += " (WL>CL fill not modelled)" if self.wl > self.cl else ""
        self.events.append("UNPACK %s-%d num %d -> qw 0x%X%s%s" % (
            "S V2 V3 V4".split()[vn], bits if not (vn == 3 and vl == 3) else 5, num, addr,
            " usn" if usn else "", note))
        return qw

    def stream(self, words):
        """Run a VIF code stream (a list of 32-bit words). Returns the number of words consumed."""
        i, n = 0, len(words)
        while i < n:
            w = words[i]
            cmd, num, imm = (w >> 24) & 0x7F, (w >> 16) & 0xFF, w & 0xFFFF
            i += 1
            if cmd == 0x00:
                continue
            if cmd == 0x01:
                self.cl, self.wl = imm & 0xFF, (imm >> 8) & 0xFF
            elif cmd == 0x02:
                self.events.append("OFFSET 0x%X" % (imm & 0x3FF))
            elif cmd == 0x03:
                self.events.append("BASE 0x%X" % (imm & 0x3FF))
            elif cmd == 0x04:
                self.events.append("ITOP 0x%X" % (imm & 0x3FF))
            elif cmd == 0x05:
                self.mode = imm & 3
            elif cmd == 0x06:
                self.events.append("MSKPATH3 %d" % (imm >> 15 & 1))
            elif cmd == 0x07:
                self.events.append("MARK 0x%X" % imm)
            elif cmd in (0x10, 0x11, 0x13):
                self.events.append({0x10: "FLUSHE", 0x11: "FLUSH", 0x13: "FLUSHA"}[cmd])
            elif cmd in (0x14, 0x15, 0x17):
                nm = {0x14: "MSCAL", 0x15: "MSCALF", 0x17: "MSCNT"}[cmd]
                self.events.append(nm + (" 0x%X" % (imm * 8) if cmd != 0x17 else ""))
            elif cmd == 0x20:
                self.mask = words[i] if i < n else 0
                i += 1
            elif cmd == 0x30:
                self.row = list(words[i:i + 4])
                i += 4
            elif cmd == 0x31:
                self.col = list(words[i:i + 4])
                i += 4
            elif cmd == 0x4A:
                cnt = num or 256
                self.events.append("MPG %d instr -> 0x%X" % (cnt, imm * 8))
                self.mpg(imm * 8, words[i:i + 2 * cnt])
                i += 2 * cnt
            elif cmd in (0x50, 0x51):
                cnt = (imm or 0x10000) * 4
                self.events.append("%s %d qw" % ("DIRECT" if cmd == 0x50 else "DIRECTHL", cnt // 4))
                i += cnt
            elif cmd & 0x60 == 0x60:
                vn, vl = (cmd >> 2) & 3, cmd & 3
                cnt = num or 256
                if self.wl > self.cl:
                    full = (cnt // self.wl) * self.cl + min(cnt % self.wl, self.cl)
                else:
                    full = cnt
                nbytes = full * (vn + 1) * (32 >> vl) // 8 if not (vn == 3 and vl == 3) else full * 2
                nw = (nbytes + 3) // 4
                self.unpack(cmd, imm, full, words[i:i + nw])
                i += nw
            else:
                self.unknown.append(w)
                self.events.append("VIF ? 0x%08X" % w)
        return i


def elf_reader(path):
    """read(vaddr, size) over an ELF's PT_LOAD segments."""
    b = Path(path).read_bytes()
    if b[:4] != b"\x7fELF":
        raise SystemExit("not an ELF: %s" % path)
    phoff, = struct.unpack_from("<I", b, 0x1C)
    phentsize, phnum = struct.unpack_from("<HH", b, 0x2A)
    segs = []
    for k in range(phnum):
        p_type, off, va, _pa, fsz, _msz = struct.unpack_from("<IIIIII", b, phoff + k * phentsize)
        if p_type == 1:
            segs.append((va, off, fsz))

    def read(va, size):
        for sva, off, fsz in segs:
            if sva <= va and va + size <= sva + fsz:
                return b[off + va - sva: off + va - sva + size]
        raise SystemExit("address 0x%X+%d is not in a loaded segment" % (va, size))
    return read


def walk_chain(read, vaddr, tte=False, vu=0, limit=4096, vif=None):
    """Follow a DMA source chain from vaddr, feeding its data (and with tte the tag's upper 64 bits) to a VIF (a new
    one, or vif: several chains uploaded in turn)."""
    vif = vif or Vif(vu)
    words = []
    p, stack, tags = vaddr, [], []
    for _ in range(limit):
        lo, hi = struct.unpack("<QQ", read(p, 16))
        qwc, tid, addr = lo & 0xFFFF, (lo >> 28) & 7, (lo >> 32) & 0x7FFFFFF0
        tags.append("0x%X: %s qwc %d addr 0x%X" % (p, "refe cnt next ref refs call ret end".split()[tid],
                                                    qwc, addr))
        if tte:
            words += [hi & 0xFFFFFFFF, hi >> 32]
        if tid in (0, 3, 4):                    # refe / ref / refs: data elsewhere, then the next tag
            data, nxt = read(addr, qwc * 16), p + 16
        else:
            data = read(p + 16, qwc * 16)
            nxt = p + 16 + qwc * 16
        words += list(struct.unpack("<%dI" % (qwc * 4), data))
        if tid == 0 or tid == 7:
            break
        if tid == 2:
            nxt = addr
        elif tid == 5:
            stack.append(nxt)
            nxt = addr
        elif tid == 6:
            if not stack:
                break
            nxt = stack.pop()
        p = nxt
    vif.tags = getattr(vif, "tags", []) + tags
    vif.stream(words)
    return vif


# --------------------------------------------------------------------------------------------------- listing
def disassemble(image, base=0, loaded=None, entries=None, vu=0):
    """Return (lines, pairs, problems). image: micro memory bytes; loaded: byte addresses to list (default all)."""
    entries = dict(entries or {})
    addrs = sorted(loaded) if loaded is not None else list(range(base, base + len(image), 8))
    pairs = {}
    for a in addrs:
        lo, hi = struct.unpack_from("<II", image, a - base)
        pairs[a] = Pair(lo, hi, a, vu)
    labels = {a: n for a, n in entries.items()}
    problems = []
    for a, p in pairs.items():
        if not p.valid:
            problems.append("0x%04X: undecodable (%08X %08X)" % (a, p.hi_word, p.lo_word))
        t = p.lower.target if p.lower else None
        if t is not None:
            if t not in pairs:
                problems.append("0x%04X: branch to 0x%X outside the loaded code" % (a, t))
            labels.setdefault(t, "L%04X" % t)

    def label(t):
        return labels.get(t, "0x%X" % t)
    lines = []
    for a in addrs:
        p = pairs[a]
        if a in labels:
            lines.append("%s:  ; 0x%04X" % (labels[a], a))
        lines.append("  %04X  %08X %08X  %s  %s" % (a, p.hi_word, p.lo_word, p.flags(), p.text(label)))
        if p.E:
            lines.append("  ; --- end (E bit; the next pair is the delay slot)")
    return lines, pairs, problems


def parse_entry(s):
    a, _, n = s.partition("=")
    a = int(a, 0)
    return a, n or "entry_%04X" % a


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    src = ap.add_mutually_exclusive_group(required=True)
    src.add_argument("--chain", type=lambda s: int(s, 0), action="append",
                     help="DMA chain address in --elf (repeatable: the chains are uploaded in turn)")
    src.add_argument("--raw", help="a micro-memory image")
    ap.add_argument("--elf", help="the ELF holding the chain")
    ap.add_argument("--tte", action="store_true", help="the tag's upper 64 bits go to the VIF (TTE=1)")
    ap.add_argument("--vu", type=int, default=0, choices=(0, 1))
    ap.add_argument("--load", type=lambda s: int(s, 0), default=0, help="--raw: load address")
    ap.add_argument("--entry", action="append", default=[], help="ADDR=NAME label (repeatable)")
    ap.add_argument("--images", help="write micro.bin and data.bin here")
    ap.add_argument("--check", action="store_true")
    ap.add_argument("-o", "--out", help="listing file (default stdout)")
    a = ap.parse_args()
    entries = dict(parse_entry(s) for s in a.entry)
    head = []
    if a.chain is not None:
        if not a.elf:
            ap.error("--chain needs --elf")
        read, vif = elf_reader(a.elf), None
        for c in a.chain:
            vif = walk_chain(read, c, a.tte, a.vu, vif=vif)
        image, base, loaded = bytes(vif.micro), 0, vif.loaded
        head += ["; DMA: " + t for t in vif.tags] + ["; VIF: " + e for e in vif.events]
        if a.images:
            d = Path(a.images)
            d.mkdir(parents=True, exist_ok=True)
            (d / "micro.bin").write_bytes(vif.micro)
            (d / "data.bin").write_bytes(vif.data)
    else:
        image, base = Path(a.raw).read_bytes(), a.load
        image = image[:len(image) // 8 * 8]
        loaded = None
    lines, pairs, problems = disassemble(image, base, loaded, entries, a.vu)
    used = {}
    for p in pairs.values():
        low = ("nop(lower)" if p.lower.is_nop else p.lower.name) if p.lower else "loi"
        for nm in (p.upper.op, low):
            used[nm] = used.get(nm, 0) + 1
    tail = ["; %d pairs, %d E bits, %d I bits, %d M bits" % (
        len(pairs), sum(p.E for p in pairs.values()), sum(p.I for p in pairs.values()),
        sum(p.M for p in pairs.values()))]
    tail.append("; opcodes: " + " ".join("%s:%d" % kv for kv in sorted(used.items())))
    tail += ["; PROBLEM " + s for s in problems] or ["; every word decodes; every branch lands in loaded code"]
    out = "\n".join(head + lines + tail) + "\n"
    if a.out:
        Path(a.out).write_text(out)
        print("\n".join(tail))
    else:
        sys.stdout.write(out)
    if a.check and problems:
        sys.exit(1)


if __name__ == "__main__":
    main()
