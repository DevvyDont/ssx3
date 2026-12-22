#!/usr/bin/env python3
"""The host executable's pointer table (round K12c, docs/online/SESSION.md 44, docs/online/CTM3_TECH.md 5.6).

A co-op snapshot join (pc/net/snapjoin.cpp) restores memory from bytes a partner sent. Before the joiner takes them it
checks every received word that differs from its own against the shape of a pointer into its own executable: a word
whose value lies in the code must be a function's entry, one that lies in a vtable must be one of its address points
(pc/net/ptrshape.cpp). The table those checks read is this executable's own, built here after the link from its
symbols (an ELF's .symtab, a PE's COFF symbol table: an unstripped link; a release strips the copy it ships after
this) and written into the reserved array gPcPtrTab (pc/net/ptrtab_data.c, read-only data), so a stripped exe keeps
it. A table that is not filled, or not this executable's, makes every join fail (the regroup).

  ptrtab.py EXE             fills EXE's table (host_build.py runs it after each link)
  ptrtab.py EXE --check     prints the counts, writes nothing
  ptrtab.py EXE --audit F   classifies a joiner's word audit (SSX3_NET_SNAPJOIN_AUDIT: records of address, its own
                            value, the received value) against EXE's symbols (a test's aid)

The table (32-bit little-endian words): magic, version, capacity, the anchor (PcPtrTabAnchor's address, checked at run
time against the function's own), the image's range, the arena's range (excluded: the game's heap, part of a Windows
image), up to kRanges code ranges, then the counts and the sorted arrays: function entries, vtable address points,
vtable spans (start, end).
"""
import struct
import sys
from pathlib import Path

MAGIC_EMPTY = 0x30425450        # "PTB0": the array as compiled (pc/net/ptrtab_data.c kPtrTabEmpty)
MAGIC_FULL = 0x31425450         # "PTB1": filled
VERSION = 1
RANGES = 8                      # code ranges at most
HEAD = 16 + 2 * RANGES          # header words before the arrays
ARENA = (0x01400000, 0x08000000)    # host/plat/mem.c ARENA_BASE, + ARENA_SIZE (tools/pc/host_win32.py ARENA)
HOSTOBJ = (0x0F000000, 0x10000000)  # host/plat/hostobj.cpp's region
TABLE = "gPcPtrTab"
ANCHOR = "PcPtrTabAnchor"


class Image:
    """An executable's sections and symbols: (name, va, size, kind) with kind 'F' code symbol, 'D' data symbol."""

    def __init__(self, path: Path):
        self.path = path
        self.b = bytearray(path.read_bytes())
        self.secs = []          # (name, va, size, file offset or None, exec, writable)
        self.syms = []          # (name, va, size or None, exec section)
        self.lo = self.hi = 0
        if self.b[:4] == b"\x7fELF":
            self._elf()
        elif self.b[:2] == b"MZ":
            self._pe()
        else:
            sys.exit(f"ptrtab: {path}: neither ELF nor PE")

    def _elf(self):
        b = self.b
        if b[4] != 1:
            sys.exit("ptrtab: not a 32-bit ELF")
        phoff, shoff = struct.unpack_from("<II", b, 0x1C)
        phentsize, phnum, shentsize, shnum, shstrndx = struct.unpack_from("<HHHHH", b, 0x2A)
        loads = []
        for i in range(phnum):
            p_type, p_off, p_va, _, p_filesz, p_memsz = struct.unpack_from("<IIIIII", b, phoff + i * phentsize)
            if p_type == 1:
                loads.append((p_va, p_va + p_memsz))
        self.lo, self.hi = min(x[0] for x in loads), max(x[1] for x in loads)
        raw = [struct.unpack_from("<IIIIIIIIII", b, shoff + i * shentsize) for i in range(shnum)]
        strtab = raw[shstrndx]

        def name(tab, off):
            o = tab[4] + off
            return b[o:b.index(b"\0", o)].decode()
        for sh in raw:
            nm, typ, flags, addr, off, size = sh[:6]
            alloc = flags & 2
            self.secs.append((name(strtab, nm), addr, size, off if typ != 8 else None, bool(flags & 4),
                              bool(flags & 1)) if alloc else (name(strtab, nm), 0, 0, None, False, False))
        for sh in raw:
            if sh[1] != 2:          # SHT_SYMTAB
                continue
            st = raw[sh[6]]
            for k in range(sh[5] // 16):
                st_name, value, size, info, _, shndx = struct.unpack_from("<IIIBBH", b, sh[4] + 16 * k)
                typ = info & 15
                if typ in (3, 4) or shndx == 0 or shndx >= 0xFF00 or shndx >= len(self.secs):
                    continue        # section, file, undefined, absolute, common
                sec = self.secs[shndx]
                if not sec[1] and not sec[2]:
                    continue        # not allocated
                n = name(st, st_name)
                if not n or n.startswith(".L") or n.startswith("$"):
                    continue
                if sec[4] and typ not in (2, 10) and not (typ == 0 and info >> 4 in (1, 2)):
                    continue        # code: functions (STT_FUNC, IFUNC) and global untyped asm entries, no labels
                self.syms.append((n, value, size if size else None, sec[4]))

    def _pe(self):
        b = self.b
        pe, = struct.unpack_from("<I", b, 0x3C)
        nsec, = struct.unpack_from("<H", b, pe + 6)
        symtab, nsym = struct.unpack_from("<II", b, pe + 12)
        opt, = struct.unpack_from("<H", b, pe + 20)
        base, = struct.unpack_from("<I", b, pe + 24 + 28)
        size_image, = struct.unpack_from("<I", b, pe + 24 + 56)
        self.lo, self.hi = base, base + size_image
        strings = symtab + 18 * nsym
        for i in range(nsec):
            h = pe + 24 + opt + 40 * i
            nm = b[h:h + 8].rstrip(b"\0").decode(errors="replace")
            if nm.startswith("/") and symtab:
                o = strings + int(nm[1:])
                nm = b[o:b.index(b"\0", o)].decode(errors="replace")
            vsize, va, rawsize, rawptr = struct.unpack_from("<IIII", b, h + 8)
            chars, = struct.unpack_from("<I", b, h + 36)
            self.secs.append((nm, base + va, vsize, rawptr if rawsize else None, bool(chars & 0x20000000),
                              bool(chars & 0x80000000)))
        if not symtab:
            sys.exit(f"ptrtab: {self.path}: no COFF symbol table (a stripped exe): fill the table before stripping")
        k = 0
        while k < nsym:
            s = symtab + 18 * k
            if b[s:s + 4] == b"\0\0\0\0":
                off, = struct.unpack_from("<I", b, s + 4)
                nm = b[strings + off:b.index(b"\0", strings + off)].decode(errors="replace")
            else:
                nm = b[s:s + 8].rstrip(b"\0").decode(errors="replace")
            value, secno, typ, cls, aux = struct.unpack_from("<IhHBB", b, s + 8)
            k += 1 + aux
            if secno <= 0 or secno > len(self.secs) or cls not in (2, 3, 105) or nm.startswith("."):
                continue            # undefined, absolute, debug; section and label names
            if nm.startswith("$") or nm.startswith("L") and nm[1:2] in "._":
                continue
            sec = self.secs[secno - 1]
            self.syms.append((nm[1:] if nm.startswith("_") else nm, sec[1] + value, None, sec[4]))
        # sizes: up to the next symbol in the same section (COFF has none)
        bysec = {}
        for i, (nm, va, size, ex) in enumerate(self.syms):
            bysec.setdefault(self._sec_of(va), []).append(i)
        for si, idx in bysec.items():
            idx.sort(key=lambda i: self.syms[i][1])
            end = self.secs[si][1] + self.secs[si][2] if si is not None else None
            for j, i in enumerate(idx):
                nxt = next((self.syms[idx[m]][1] for m in range(j + 1, len(idx))
                            if self.syms[idx[m]][1] > self.syms[i][1]), end)
                nm, va, _, ex = self.syms[i]
                self.syms[i] = (nm, va, (nxt - va) if nxt else None, ex)

    def _sec_of(self, va):
        for i, s in enumerate(self.secs):
            if s[2] and s[1] <= va < s[1] + s[2]:
                return i
        return None

    def offset(self, va):
        """File offset of virtual address @va (in a section with file bytes) or None."""
        for nm, sva, size, off, ex, wr in self.secs:
            if off is not None and size and sva <= va < sva + size:
                return off + (va - sva)
        return None

    def word(self, va):
        o = self.offset(va)
        return struct.unpack_from("<I", self.b, o)[0] if o is not None else None

    def sym(self, name):
        for nm, va, size, ex in self.syms:
            if nm == name:
                return va, size
        return None, None


def build(img: Image):
    """-> (code ranges, function entries, vtable address points, vtable spans, data spans, warnings)."""
    code = sorted((s[1], s[1] + s[2]) for s in img.secs if s[4] and s[2])
    merged = []
    for lo, hi in code:
        if merged and lo <= merged[-1][1]:
            merged[-1] = (merged[-1][0], max(hi, merged[-1][1]))
        else:
            merged.append((lo, hi))
    funcs = sorted({va for nm, va, size, ex in img.syms if ex})
    typeinfo = {va for nm, va, size, ex in img.syms if nm.startswith("_ZTI")}
    aps, spans, warn = set(), [], []
    for nm, va, size, ex in img.syms:
        if ex or not (nm.startswith("_ZTV") or nm.startswith("_ZTC")):
            continue
        if not size:
            warn.append(f"{nm}: no size")
            continue
        spans.append((va, va + size))
        found = 0
        for a in range(va, va + size - 4, 4):
            w = img.word(a)
            if w in typeinfo:
                aps.add(a + 4)
                found += 1
        if not found:
            aps.add(va + 8)
            warn.append(f"{nm}: no typeinfo slot (address point taken at +8)")
    data = sorted((va, va + size) for nm, va, size, ex in img.syms
                  if not ex and size and not (nm.startswith("_ZTV") or nm.startswith("_ZTC"))
                  and not (ARENA[0] <= va < ARENA[1]) and nm != TABLE)
    return merged, funcs, sorted(aps), sorted(spans), data, warn


def table_words(img: Image, cap: int):
    code, funcs, aps, spans, data, warn = build(img)
    anchor, _ = img.sym(ANCHOR)
    if anchor is None:
        sys.exit(f"ptrtab: {img.path}: no {ANCHOR} symbol")
    if len(code) > RANGES:
        sys.exit(f"ptrtab: {len(code)} code ranges, room for {RANGES}")
    w = [MAGIC_FULL, VERSION, cap, anchor, img.lo, img.hi, ARENA[0], ARENA[1], len(code), len(funcs), len(aps),
         len(spans), 0, 0, 0, 0]
    for lo, hi in code + [(0, 0)] * (RANGES - len(code)):
        w += [lo, hi]
    assert len(w) == HEAD
    w += funcs + aps
    for lo, hi in spans:
        w += [lo, hi]
    return w, (code, funcs, aps, spans, data, warn)


def fill(exe: Path, check=False, log=print) -> bool:
    img = Image(exe)
    at, size = img.sym(TABLE)
    if at is None:
        log(f"ptrtab: {exe.name}: no {TABLE} (a tree before round K12c): nothing to fill")
        return True
    off = img.offset(at)
    if off is None or img.word(at) not in (MAGIC_EMPTY, MAGIC_FULL):
        log(f"ptrtab: {exe.name}: {TABLE} at {at:#x} has no table header")
        return False
    cap = img.word(at + 8)
    words, (code, funcs, aps, spans, data, warn) = table_words(img, cap)
    msg = (f"ptrtab: {exe.name}: {len(funcs)} function entries, {len(aps)} vtable address points in {len(spans)} "
           f"vtables, {len(code)} code ranges ({sum(h - l for l, h in code):,} bytes); {len(words):,} of {cap:,} words")
    if len(words) > cap:
        log(msg + ": the table does not fit (pc/net/ptrtab_data.c kPtrTabWords)")
        return False
    if warn:
        log(f"ptrtab: {len(warn)} vtables without a typeinfo slot (address point at +8), e.g. {warn[0]}")
    if check:
        log(msg + " (not written)")
        return True
    img.b[off:off + 4 * len(words)] = struct.pack(f"<{len(words)}I", *words)
    exe.write_bytes(img.b)
    log(msg)
    return True


def classify_fn(img: Image):
    """-> classify(v): one letter for a word's value against @img: F function entry, C code but no entry, V vtable
    address point, v inside a vtable, D inside a data symbol, R other read-only image data, W other writable image
    data, I other image, A arena, O host objects, M an EE mirror (0x2xxxxxxx / 0x3xxxxxxx of the arena or data), Z 0,
    N anything else."""
    import bisect
    code, funcs, aps, spans, data, warn = build(img)
    fs, ap = set(funcs), set(aps)
    sl = [s[0] for s in spans]
    dl = [d[0] for d in data]
    secs = [(s[1], s[1] + s[2], s[5]) for s in img.secs if s[2]]

    def inside(lst, starts, v):
        i = bisect.bisect_right(starts, v) - 1
        return i >= 0 and lst[i][0] <= v < lst[i][1]

    def cls(v):
        if v == 0:
            return "Z"
        if ARENA[0] <= v < ARENA[1]:
            return "A"
        if HOSTOBJ[0] <= v < HOSTOBJ[1]:
            return "O"
        if (v >> 28) in (2, 3) and (ARENA[0] <= (v & 0x0FFFFFFF) < ARENA[1] or img.lo <= (v & 0x0FFFFFFF) < img.hi):
            return "M"
        if not (img.lo <= v < img.hi):
            return "N"
        if any(lo <= v < hi for lo, hi in code):
            return "F" if v in fs else "C"
        if inside(spans, sl, v):
            return "V" if v in ap else "v"
        if inside(data, dl, v):
            return "D"
        for lo, hi, wr in secs:
            if lo <= v < hi:
                return "W" if wr else "R"
        return "I"
    return cls, data, dl


def audit(exe: Path, recs: Path):
    import bisect
    import collections
    img = Image(exe)
    cls, data, dl = classify_fn(img)
    names = sorted((va, nm) for nm, va, size, ex in img.syms)
    nl = [n[0] for n in names]

    def where(a):
        if ARENA[0] <= a < ARENA[1]:
            return "arena"
        i = bisect.bisect_right(nl, a) - 1
        return f"{names[i][1]}+{a - names[i][0]:#x}" if i >= 0 else "?"
    raw = recs.read_bytes()
    n = len(raw) // 12
    mat = collections.Counter()
    odd = collections.defaultdict(list)
    for k in range(n):
        a, mine, theirs = struct.unpack_from("<III", raw, 12 * k)
        cm, ct = cls(mine), cls(theirs)
        mat[(cm, ct)] += 1
        if ct in "CvRWI" or (cm in "FV" and ct != cm):
            odd[(cm, ct)].append((a, mine, theirs))
    print(f"{recs.name}: {n:,} differing words; image {img.lo:#x}-{img.hi:#x}")
    tot = collections.Counter()
    for (cm, ct), c in sorted(mat.items(), key=lambda x: -x[1]):
        tot[ct] += c
    print("  received: " + " ".join(f"{k}:{v}" for k, v in sorted(tot.items(), key=lambda x: -x[1])))
    print("  own -> received (pointer kinds): " + " ".join(f"{cm}>{ct}:{c}" for (cm, ct), c in sorted(mat.items())
                                                           if cm in "FVDRWCvIOM" or ct in "FVDRWCvIOM"))
    for key, lst in sorted(odd.items()):
        print(f"  {key[0]}>{key[1]}: {len(lst)}: " + "; ".join(
            f"{a:#x} ({where(a)}) {m:#x} -> {t:#x} ({where(t)})" for a, m, t in lst[:6]))


def main():
    if len(sys.argv) < 2:
        sys.exit(__doc__)
    exe = Path(sys.argv[1])
    if "--audit" in sys.argv:
        audit(exe, Path(sys.argv[sys.argv.index("--audit") + 1]))
        return
    sys.exit(0 if fill(exe, check="--check" in sys.argv) else 1)


if __name__ == "__main__":
    main()
