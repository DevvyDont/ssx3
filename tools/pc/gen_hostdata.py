#!/usr/bin/env python3
"""Host build step 1.4: the data labels the host objects need, from the user's own splat output (HOSTDATA.md).

    python3 tools/pc/gen_hostdata.py --objs DIR --out DIR [--ssx3 DIR] [--elf PATH] [--tree DIR] [--probe DIR]
                                       [--no-assemble] [--check N]

  --objs   the host objects (*.o), e.g. host_link.py's OUT/hc/obj: what the host defines and what it still needs
  --out    output directory (required). The output is game data (hard rule 1): a scratch or gitignored directory,
           never a tracked one, and never `git add` it
  --ssx3   the fork (default: the workspace's ssx3/), read only: splat's asm/data/*.{data,rodata,lit4,sdata}.s,
           config/undefined_syms*.txt, symbol_addrs.txt, gap_symbol_addrs.txt, disc/SLUS_207.72 (--elf overrides)
  --tree   sources for the declaration scan (default: OBJS/../tree when it exists, as host_link.py leaves it)
  --probe  a host_link.py output directory: its undefined.tsv / data_closure.tsv groups name the unbound targets
  --check  after assembling, compare N labels of hostdata.o (a quarter with pointers, two of them function
           pointers) against the retail ELF: bytes, size, alignment, relocation symbol and addend; N >= the label
           count checks every label

What it emits (OUT/hostdata.s, i386 GNU as; OUT/hostdata.o with clang -m32 -c unless --no-assemble):
- every data label a host object references but no host object defines, plus everything their pointers reach;
- each label global, `.type @object`, `.size` = the distance to the next label (the retail padding included);
- bytes from the retail ELF (PROGBITS); labels that fall in .sbss / .bss (NOBITS) become zeros in .bss. splat's
  .sdata segment runs on past the real .sdata into .sbss and early .bss, so its bytes there are not the game's;
- `.word SYM [+ off]` as `.long HOSTSYM+off`: data labels keep their name, functions take the host's name (the
  probe's binding map: host_link.clang_name_for), absolute hardware / VU / scratchpad addresses stay numbers;
- labels adjacent in the retail image stay adjacent (one run), and every run starts at its retail address modulo
  16, so each label keeps its retail alignment up to 16 bytes;
- retail .data / .sdata -> .data, .rodata -> .rodata (read only), .sbss / .bss -> .bss.
Code addresses splat left as numbers inside a dropped unit become the host function named in HOST_CODE_WORDS.
Text (and code) splat wrote as label + offset, because its 32 bits lie inside a label, stays bytes: TEXT_WORDS.
Dropped (host has its own): retail vtables (vtable option (a)), g++ 2.95 typeinfo nodes, crt_ehFrameTable, .lit4,
jump tables, .gcc_except_table. A pointer word in a kept label that names a dropped one becomes 0.
Also writes OUT/hostdata.tsv (one row per label) and OUT/hostdata_report.txt (counts, dropped kinds, unbound code
pointers, objects whose host layout differs, the check); neither holds data contents.

--clean (round CL, notes/online/ALPHA.md section 2; host_build.py --clean): the same labels, sizes, alignment and
pointer words, but every byte run between pointer words is `.zero N`, so hostdata.s holds no disc bytes, and
OUT/recipe.tsv lists the runs to fill at start (label, offset, retail address, size; runs whose retail bytes are all
zero are left out, and runs that touch in both images are one). host/clean/discdata.c copies them from the player's
own SLUS_207.72. The words kept as absolute numbers are bytes of the runs: copied, equal by construction.
"""
import argparse
import bisect
import collections
import random
import re
import struct
import subprocess
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).absolute().parent))
import host_link as hl  # noqa: E402

sys.path.insert(0, str(Path(__file__).absolute().parent))
from paths import FORK  # noqa: E402  (tools/pc/paths.py)
DATA_FILES = ("data", "rodata", "lit4", "sdata")
HOST_SEC = {".data": "data", ".sdata": "data", ".rodata": "rodata", ".lit4": "rodata", ".gcc_except_table": "rodata",
            ".sbss": "bss", ".bss": "bss"}
SEC_DIRECTIVE = {"data": ".data", "rodata": '.section .rodata,"a",@progbits', "bss": '.section .bss,"aw",@nobits'}
LINE = re.compile(r"\s*/\* ([0-9A-F]+) ([0-9A-F]{8})(?: ([0-9A-F]+))? \*/ \.(\w+)\s*(.*)$")
TYPEINFO = re.compile(r"__t[if](?:Q\d|\d|[SU]?[a-z]$|P)")
CAP = 16            # alignment kept modulo this (the largest the host types need: 128-bit / SSE)
# names splat gave to plain numbers that happen to equal a code address: 0x100000 (crt0's entry) is 1 << 20 in
# LobbyUtil_hashRangeLow and cDirtysock_tag_flagBitTable
NUMBERS = {"func_00100000"}
# numeric .word lines that are code addresses inside a dropped unit, with the host function that replaces each:
# __CTOR_LIST__'s last entry (run first) is crt0's frame-info constructor (func_001001D0 + 8, after its exit
# syscall stub), which registers crt_ehFrameTable with g++ 2.95's unwinder; the host runtime registers its own
HOST_CODE_WORDS = {("__CTOR_LIST__", 0x001001D8): "crt0_registerEhFrames"}
# .word lines splat wrote as a symbol that are plain numbers (label, retail address): halfword / byte fields of the
# HUD's tHUDDef tables whose 32 bits equal a function's address. A pointer there would put host-address bytes in the
# fields: cOVStateHUD1P_rankHUDDefs entry 6 (the place suffix) holds sx 40, sy 22 = 0x00160028
# (cCameraJitterer::updatePositionalJitter), so the host drew "6" without "TH" and the "/6" 87 pixels low; element 10
# of the one- and two-rider layouts holds pivotX 0, pivotY 1, layer 26 = 0x001A0100 (cFERider_isDoneLoadingModels).
# D_00456650 is a table of bit masks; its 0x00180000 is cFEInput::isOptionReleased (its 0x00100000 is NUMBERS').
NUMBER_WORDS = {("cOVStateHUD1P_rankHUDDefs", 0x0047800C), ("D_00477120", 0x00477188), ("D_00477B88", 0x00477CC8),
                ("D_00456650", 0x00456674)}
# .word lines splat wrote as label + offset that are text or code (label, retail address): their 32 bits lie inside a
# data label, so splat named them, and relocated they held host-address bytes. They stay retail bytes. str_REP "REP"
# (0x00504552, inside cSimpleTube_m_vertices) is the replay file type: the FE's card check listed
# "BASLUS-20772-<garbage>*", and a replay save took those bytes into its directory name (SAVE.md, round M1). str_TOS
# "TOS" is a tag of the lobby login (LobbyMan::authenticate). str_BPM "BPM" is a music.inf key: the disc's songs set
# 85 to 207 BPM, and every song kept the constructor's 120. D_004983C8 holds the USB keyboard map's 16-bit "IJ"
# (0x004A0049), D_00455A18 MIPS code (subu a2, v0, s0). gMonsterComboTable's last two rows end in the bytes postSpin,
# grab, lateGrab: The Automator's 0, 30, 69 = 0x00451E00 and Placebo's 0, 3, 70 = 0x00460300, both labels, so the host
# never recognised either monster trick. The report lists any other label + offset word into another data label.
TEXT_WORDS = {("str_REP", 0x004A2CA8), ("str_TOS", 0x004A30C0), ("str_BPM", 0x004A3818),
              ("D_004983C8", 0x004985E0), ("D_00455A18", 0x00455E28),
              ("gMonsterComboTable", 0x0043D774), ("gMonsterComboTable", 0x0043D784)}
# retail address ranges emitted as one block with their retail layout: code indexes a label past its own end into
# later labels, so every label in the range is emitted and a dropped object (a retail vtable) in it keeps its place as
# zero bytes (PAD_PREFIX, no symbol). tNISList::GetVideoDBRecord: D_004823DC / D_0048247C are the widescreen / 4:3
# video tables (tVideoDB[3] at 0x482708 / 0x4827A8) less 29 records, indexed by the entry's category 29-31
# (RACE.md, crash 19).
LAYOUT_SPANS = [(0x004823DC, 0x00482820)]
PAD_PREFIX = ".Lhostdata_pad_"


# ---- retail side -----------------------------------------------------------------------------------------------

class Obj:
    """A retail data object: a splat dlabel, or an absolute .sbss / .bss name."""
    __slots__ = ("name", "addr", "size", "sec", "relocs", "checks", "aliases", "origin", "numwords", "halfpairs",
                 "strwords")

    def __init__(self, name, addr, sec, origin):
        self.name, self.addr, self.sec, self.origin = name, addr, sec, origin
        self.size, self.relocs, self.checks, self.aliases, self.numwords = 0, {}, [], [], []
        self.halfpairs = []     # offsets of 4-aligned words splat wrote as two .short (a pointer in a struct of halves)
        self.strwords = []      # offsets of 4-aligned 4-byte strings (.asciz of 3 characters: maybe a pointer)

    @property
    def hsec(self):
        return HOST_SEC[self.sec]


def read_elf(path: Path):
    """-> (bytes, [(name, type, addr, offset, size)]) for the allocated sections at or above 0x100000."""
    b = path.read_bytes()
    shoff, = struct.unpack_from("<I", b, 0x20)
    shentsize, shnum, shstrndx = struct.unpack_from("<HHH", b, 0x2E)
    hdr = [struct.unpack_from("<IIIIII", b, shoff + i * shentsize) for i in range(shnum)]
    stroff = hdr[shstrndx][4]
    secs = []
    for name, typ, flags, addr, off, size in hdr:
        if flags & 2 and addr >= 0x100000 and size:
            n = b[stroff + name:b.index(b"\0", stroff + name)].decode()
            secs.append((".data" if n.startswith(".gnu.linkonce.d.") else n, typ, addr, off, size))
    return b, sorted(secs, key=lambda s: s[2])


class Retail:
    def __init__(self, ssx3: Path, elf: Path):
        self.elf, self.secs = read_elf(elf)
        self.starts = [s[2] for s in self.secs]
        self.objs, self.alias = {}, {}       # name -> Obj; alias name -> (primary name, offset)
        self.absyms = {}                     # names outside every data section: name -> address
        self.addr_of = {}                    # every retail name with a known address (for the check)
        self.mismatch = 0
        self.numptrs = []                    # (label, offset, target, target offset): numbers made pointers
        self.textwords = []                  # (label, retail address): TEXT_WORDS found in splat's output
        self.vtable_tails = []               # (vtable label, its new size, the tail's size): split by _vtable_tails
        self._dlabels(ssx3)
        self._absolute(ssx3)
        self._vtable_tails()
        self._numeric_pointers()

    def section(self, a):
        i = bisect.bisect_right(self.starts, a) - 1
        if i >= 0:
            n, typ, addr, off, size = self.secs[i]
            if a < addr + size:
                return n, typ, addr, off, size
        return None

    def bytes_at(self, a, n):
        s = self.section(a)
        if not s or s[1] == 8:              # NOBITS
            return bytes(n)
        return self.elf[s[3] + a - s[2]:s[3] + a - s[2] + n]

    def _dlabels(self, ssx3: Path):
        for f in sorted((ssx3 / "asm/data").glob("*.*.s")):
            if f.name.split(".")[1] not in DATA_FILES:
                continue
            labels, cur = [], None
            for line in f.read_text(errors="replace").splitlines():
                m = re.match(r"dlabel (\S+)", line)
                if m:
                    cur = [m.group(1), None, {}, [], [], [], []]
                    labels.append(cur)
                    continue
                m = LINE.match(line)
                if not (m and cur):
                    continue
                vram = int(m.group(2), 16)
                if cur[1] is None:
                    cur[1] = vram
                if m.group(3):
                    cur[3].append((vram, bytes.fromhex(m.group(3))))
                arg = m.group(5).strip()
                if m.group(4) == "word" and (cur[0], vram) in TEXT_WORDS:
                    self.textwords.append((cur[0], vram))   # text: retail bytes, neither a pointer nor a number
                elif m.group(4) == "word" and (cur[0], vram) in NUMBER_WORDS:
                    cur[4].append(vram - cur[1])        # a number: _numeric_pointers keeps it (its value is code)
                elif m.group(4) == "word" and re.match(r"[A-Za-z_.$]", arg):
                    sym, _, add = arg.partition("+")
                    cur[2][vram - cur[1]] = (sym.strip(), int(add.strip(), 0) if add else 0)
                elif m.group(4) == "word" and (cur[0], int(arg, 0)) in HOST_CODE_WORDS:
                    cur[2][vram - cur[1]] = (HOST_CODE_WORDS[(cur[0], int(arg, 0))], 0)
                elif m.group(4) == "word":
                    cur[4].append(vram - cur[1])
                elif m.group(4) == "short":
                    cur[5].append(vram - cur[1])
                elif m.group(4) in ("asciz", "ascii"):
                    cur[6].append(vram - cur[1])
            labels = [x for x in labels if x[1] is not None]
            for (name, addr, relocs, checks, numwords, halves, strs), nxt in zip(labels, labels[1:] + [None]):
                s = self.section(addr)
                if not s or s[0] not in HOST_SEC:
                    continue
                end = min(nxt[1] if nxt else s[2] + s[4], s[2] + s[4])
                o = Obj(name, addr, s[0], "dlabel")
                o.size = end - addr
                if s[1] != 8:                   # PROGBITS: relocations and byte checks hold
                    o.relocs = {k: v for k, v in relocs.items() if k + 4 <= o.size}
                    o.checks = checks
                    o.numwords = [k for k in numwords if k + 4 <= o.size]
                    hs = set(halves)
                    o.halfpairs = [k for k in halves if (addr + k) % 4 == 0 and k + 2 in hs and k + 4 <= o.size]
                    o.strwords = [k for k in strs if (addr + k) % 4 == 0 and k + 4 <= o.size]
                    for a, want in checks:
                        if a + len(want) <= end and self.bytes_at(a, len(want)) != want:
                            self.mismatch += 1
                if name in self.objs:
                    sys.exit(f"duplicate dlabel {name}")
                self.objs[name] = o
                self.addr_of[name] = addr

    def _vtable_tails(self):
        """splat ends a label at the next one, so data with no label of its own after a retail vtable belongs to the
        vtable's label, and dropping the vtable (drop_kind) dropped it too: cAIPath_vtbl + 0x58.. holds "bad_alloc",
        "data\\missions" and "|%s\\playback.big", which kPlaybackPath / kPlaybackBigFmt point to (RACE.md, crash 9).
        What follows the vtable's last code pointer becomes a label of its own, D_<address>, when any byte of it is
        nonzero; its relocations, numeric words and aliases move with it."""
        for o in list(self.objs.values()):
            if drop_kind(o) != "retail vtable":
                continue
            code = [k for k, (t, _) in o.relocs.items() if self.resolve(t) is None and t not in self.absyms]
            start = max(code) + 4 if code else 0
            name = f"D_{o.addr + start:08X}"
            if start >= o.size or not any(self.bytes_at(o.addr + start, o.size - start)) or name in self.objs:
                continue
            tail = Obj(name, o.addr + start, o.sec, o.origin)
            tail.size, o.size = o.size - start, start
            tail.relocs = {k - start: v for k, v in o.relocs.items() if k >= start}
            o.relocs = {k: v for k, v in o.relocs.items() if k < start}
            tail.numwords = [k - start for k in o.numwords if k >= start]
            o.numwords = [k for k in o.numwords if k < start]
            tail.halfpairs = [k - start for k in o.halfpairs if k >= start]
            o.halfpairs = [k for k in o.halfpairs if k < start]
            tail.strwords = [k - start for k in o.strwords if k >= start]
            o.strwords = [k for k in o.strwords if k < start]
            tail.aliases = [(k - start, n) for k, n in o.aliases if k >= start]
            o.aliases = [(k, n) for k, n in o.aliases if k < start]
            for k, n in tail.aliases:
                self.alias[n] = (name, k)
            self.objs[name] = tail
            self.addr_of[name] = tail.addr
            self.vtable_tails.append((o.name, start, tail.size))

    def _numeric_pointers(self):
        """splat leaves a pointer as a number when its target has no label of its own (a string inside a rodata
        blob: cSSXApp_modelBigFileName -> "data/models/..."): a numeric word whose value lies inside a data label
        becomes that label + offset. Values in .text or outside every label stay numbers (1 << 20 is crt0's
        address, NUMBERS). Text stored as words looks like such pointers too ("BAM\\0" = 0x004D4142, the
        bigfileName of every cBELibrary_locationDB record; character codes in kHighScoresDefault), so a target must
        also look like a pointer's: in .data / .rodata (not .bss), 4-aligned, and at its label's start or just
        after a NUL. Of the 123 numeric words in the retail range that lie inside a data label, 34 pass.

        splat also writes a word as two .short when its label is a struct of halfwords: kGrabDB's tBEGrabDB records
        end in their ubers pointer (0x0045B058 = .short 0xB058, .short 0x0045), and the host read it as a PS2
        address (RACE.md, the grab animations). Such a 4-aligned pair becomes a pointer only when its value is
        exactly the start of a .data / .rodata label, the stricter test, since halves are mostly small numbers.

        And splat writes a pointer as a string when its bytes read as one: the NIS video record of ABC1ws.mpc
        (D_0048247C[29], 0x004827A8) holds 0x00482760 = .asciz "`'H", and the host passed that PS2 address to
        STREAM_queuefile, so the career's first Big Challenge video never read a byte and its player waited forever
        (MOVIES.md, round M1). A 4-aligned string of exactly three characters (four bytes with its NUL) becomes a
        pointer under the halves' strict test: its value is exactly the start of a .data / .rodata label."""
        data = sorted((o.addr, o.addr + o.size, o.name) for o in self.objs.values() if o.size > 0)
        starts = [d[0] for d in data]
        for o in self.objs.values():
            keep = []
            for k in o.numwords:
                v, = struct.unpack_from("<I", self.bytes_at(o.addr + k, 4))
                i = bisect.bisect_right(starts, v) - 1
                sec = HOST_SEC.get((self.section(v) or ("",))[0])
                if (i >= 0 and v < data[i][1] and sec in ("data", "rodata") and v % 4 == 0
                        and (v == data[i][0] or self.bytes_at(v - 1, 1) == b"\0")):
                    o.relocs[k] = (data[i][2], v - data[i][0])
                    self.numptrs.append((o.name, k, data[i][2], v - data[i][0]))
                else:
                    keep.append(k)
            o.numwords = keep
            for k in o.halfpairs + [k for k in o.strwords if all(self.bytes_at(o.addr + k, 3))
                                    and self.bytes_at(o.addr + k + 3, 1) == b"\0"]:
                if k in o.relocs:
                    continue
                v, = struct.unpack_from("<I", self.bytes_at(o.addr + k, 4))
                i = bisect.bisect_right(starts, v) - 1
                sec = HOST_SEC.get((self.section(v) or ("",))[0])
                if i >= 0 and v == data[i][0] and sec in ("data", "rodata"):
                    o.relocs[k] = (data[i][2], 0)
                    self.numptrs.append((o.name, k, data[i][2], 0))

    def _absolute(self, ssx3: Path):
        """config/undefined_syms*.txt: .sbss / .bss names become objects sized to the next known address, names
        inside a data label become aliases of it, the rest (text, hardware, VU, scratchpad) stay absolute."""
        pat = re.compile(r"^\s*([A-Za-z_$.][\w$.]*)\s*=\s*(0x[0-9A-Fa-f]+)\s*;", re.M)
        absn = {}
        for fn in ("undefined_syms_auto.txt", "undefined_syms.txt"):
            p = ssx3 / "config" / fn
            if p.exists():
                for m in pat.finditer(p.read_text()):
                    absn.setdefault(m.group(1), int(m.group(2), 16))
        hints = set()
        for fn in ("symbol_addrs.txt", "gap_symbol_addrs.txt"):
            p = ssx3 / "config" / fn
            if p.exists():
                for m in pat.finditer(p.read_text()):
                    self.addr_of.setdefault(m.group(1), int(m.group(2), 16))
                    hints.add(int(m.group(2), 16))
        for n, a in absn.items():
            self.addr_of.setdefault(n, a)
        prog = sorted((o.addr, o.name) for o in self.objs.values() if o.hsec != "bss")
        pa = [x[0] for x in prog]
        by_addr = {o.addr: o.name for o in self.objs.values()}
        bss_new = {}
        for n, a in sorted(absn.items(), key=lambda x: x[1]):
            if n in self.objs:
                continue
            s = self.section(a)
            if not s or s[0] not in HOST_SEC:
                self.absyms[n] = a
            elif s[1] != 8:
                i = bisect.bisect_right(pa, a) - 1
                if i >= 0 and a < pa[i] + self.objs[prog[i][1]].size:
                    self.alias[n] = (prog[i][1], a - pa[i])
                else:
                    self.absyms[n] = a
            elif a in by_addr:
                self.alias[n] = (by_addr[a], 0)
            else:
                bss_new[n] = Obj(n, a, s[0], "absolute")
                by_addr[a] = n
        self.objs.update(bss_new)
        # NOBITS sizes: to the next known address (dlabel, absolute name or symbol_addrs hint) or the section end
        bss = sorted((o.addr, o.name) for o in self.objs.values() if o.hsec == "bss")
        bounds = sorted({a for a, _ in bss} | {a for a in hints if (self.section(a) or (0, 0))[1] == 8}
                        | {s[2] + s[4] for s in self.secs if s[1] == 8})
        for a, n in bss:
            s = self.section(a)
            nxt = bounds[bisect.bisect_right(bounds, a)]
            self.objs[n].size = min(nxt, s[2] + s[4]) - a
        for n, (p, off) in self.alias.items():
            self.objs[p].aliases.append((off, n))

    def resolve(self, name):
        """-> (Obj, offset) for a data label or an alias of one, else None."""
        if name in self.objs:
            return self.objs[name], 0
        if name in self.alias:
            p, off = self.alias[name]
            return self.objs[p], off
        return None


def drop_kind(o: Obj):
    n = o.name
    if n.endswith("_vtbl") or n.startswith("_vt$"):
        return "retail vtable"
    if TYPEINFO.match(n):
        return "g++ 2.95 typeinfo"
    if n == "crt_ehFrameTable":
        return "crt_ehFrameTable"
    if n.startswith("jtbl_"):
        return "jump table"
    if o.sec in (".lit4", ".gcc_except_table"):
        return o.sec
    return None


def code_drop_kind(name):
    if TYPEINFO.match(name):
        return "g++ 2.95 typeinfo function"
    if name == "__pure_virtual":
        return "g++ 2.95 __pure_virtual"
    if name == "crt_deregisterFrameInfo":         # crt0's EH-frame teardown: the static destructor list's last entry
        return "crt0 (dropped)"
    return None


# ---- host side -------------------------------------------------------------------------------------------------

class Host:
    def __init__(self, objs, linkdir: Path):
        """The undefined list is lld's (as host_link.py's), not nm's: nm also lists the names only an
        `__asm__("a = b")` equate mentions (_vt$X = X_vtbl), which no relocation uses."""
        self.defs, _, _ = hl.nm_scan(objs)
        linkdir.mkdir(exist_ok=True)
        self.undefined, _ = hl.link(objs, linkdir, "raw", [])
        c = hl.Ctx()
        c.defs = self.defs
        c.rev = hl.reverse_index(c)
        self.c = c

    def name_for(self, t):
        """retail function name -> (host symbol, how) or (None, None)."""
        if t in self.defs:
            return t, "same name"
        z = hl.clang_name_for(self.c, t)
        if z:
            return z, "clang mangling (probe map)"
        m = re.match(r"(\w+?)__F", t)
        if m and m.group(1) in self.defs:
            return m.group(1), "2.95 free-function mangling over an unmangled host name"
        return None, None


# ---- declarations: which labels are objects whose host layout differs -------------------------------------------

def scan_types(tree: Path, names: set, retail_vt: set):
    """-> (polymorphic classes, HOST_OWN_LAYOUT types, typedefs, {name: [(file, type text)]}, {name: static-init fn},
    {name: [(class, how, file)]}): how a label becomes a polymorphic object at run time (placement new, a constructor
    call with the label as `this`, VPTR_OF / VPTR_AT, a statement that stores a retail `X_vtbl` into it)."""
    files = [p for d in ("include", "src") for p in sorted((tree / d).rglob("*")) if p.suffix in (".h", ".c", ".cpp")]
    texts = {}
    for p in files:
        t = re.sub(r"/\*.*?\*/", " ", p.read_text(errors="replace"), flags=re.S)
        texts[p] = re.sub(r"//[^\n]*", " ", t)
    virt, bases, members, typedef, own = set(), collections.defaultdict(set), collections.defaultdict(set), {}, set()
    skip = {"public", "private", "protected", "virtual", "struct", "class", "const", "volatile", "unsigned", "signed"}
    for p, t in texts.items():
        own.update(re.findall(r"\bHOST_OWN_LAYOUT\((\w+)\)", t))
        for m in re.finditer(r"\btypedef\s+(?:struct\s+|class\s+)?(\w+)\s+(\w+)\s*;", t):
            typedef.setdefault(m.group(2), m.group(1))
        for m in re.finditer(r"\b(?:class|struct)\s+(\w+)\s*(?:final\s*)?(:[^{;()]*)?\{", t):
            i, depth = m.end(), 1
            while depth and i < len(t):
                depth += {"{": 1, "}": -1}.get(t[i], 0)
                i += 1
            body, cls = t[m.end():i], m.group(1)
            if re.search(r"\bvirtual\b", body):
                virt.add(cls)
            if m.group(2):
                bases[cls].update(x for x in re.findall(r"\w+", m.group(2)) if x not in skip)
            members[cls].update(re.findall(r"^\s*(?:mutable\s+)?(?:struct\s+|class\s+)?(\w+)\s+\w+\s*"
                                           r"(?:\[[^\]]*\]\s*)*;", body, re.M))
    poly = set(virt)
    while True:
        add = {c for c in set(bases) | set(members) if c not in poly
               and (bases[c] & poly or {typedef.get(x, x) for x in members[c]} & poly)}
        if not add:
            break
        poly |= add
    # extern declarations, also under another C name: `extern T* GrMan_ui __asm__("GrMan");`
    decl, label_of, ptr = collections.defaultdict(list), {}, set()
    dpat = re.compile(r'\bextern\s+(?:"C"\s+)?([^;{}()=]*?)\b([A-Za-z_]\w*)\s*((?:\[[^\]]*\]\s*)*)'
                      r'(?:__asm__\s*\(\s*"([^"]+)"\s*\)\s*)?;')
    for p, t in texts.items():
        for m in dpat.finditer(t):
            label = m.group(4) or m.group(2)
            if label in names:
                decl[label].append((str(p.relative_to(tree)), m.group(1).strip()))
                label_of[m.group(2)] = label
                if "*" in m.group(1):
                    ptr.add(m.group(2))
    # the label itself is the object: `&x`, or x not declared as a pointer (an array or an object)
    obj = lambda amp, cid: label_of.get(cid) if cid in label_of and (amp or cid not in ptr) else None  # noqa: E731
    built, sti = collections.defaultdict(list), {}
    arg = r"\s*(?:\(\s*[\w\s\*]+\)\s*)?(&?)\s*(\w+)"     # an argument: optional cast, optional &, the name
    is_poly = lambda c: c in poly or c + "_vtbl" in retail_vt  # noqa: E731
    for p, t in texts.items():
        f = str(p.relative_to(tree))
        for m in re.finditer(r"\bnew\s*\(" + arg + r"\s*\)\s*(\w+)", t):     # placement: one argument
            n = obj(*m.group(1, 2))
            if n and is_poly(typedef.get(m.group(3), m.group(3))):
                built[n].append((m.group(3), "placement new", f))
        for m in re.finditer(r"\b(\w+)\s*\(" + arg + r"\b", t):
            fn, n = m.group(1), obj(*m.group(2, 3))
            c = re.fullmatch(r"(\w+?)_(?:\1|ctor)|__(\d+)(\w+)", fn)
            if n and c:
                cls = c.group(1) or c.group(3)[:int(c.group(2))]
                if is_poly(cls):
                    built[n].append((cls, f"constructor {fn}", f))
        for m in re.finditer(r"\bVPTR_OF\s*\(\s*(\w+)\s*," + arg, t):
            n = obj(*m.group(2, 3))
            if n:
                built[n].append((m.group(1), "VPTR_OF", f))
        for m in re.finditer(r"\bVPTR_AT\s*\(" + arg, t):
            n = obj(*m.group(1, 2))
            if n:
                built[n].append(("?", "VPTR_AT", f))
        for m in re.finditer(r"[^;{}]*\b(\w+)_vtbl\b[^;{}]*;", t):
            lhs = m.group(0).split("=")[0] if "=" in m.group(0) else ""
            for amp, cid in re.findall(r"(&?)\s*\b(\w+)", lhs):
                n = obj(amp, cid)
                if n:
                    built[n].append((m.group(1), "stores " + m.group(1) + "_vtbl", f))
        for m in re.finditer(r"\b(__sti__\w*)\s*\([^)]*\)\s*\{", t):
            i, depth = m.end(), 1
            while depth and i < len(t):
                depth += {"{": 1, "}": -1}.get(t[i], 0)
                i += 1
            for cid in set(re.findall(r"\w+", t[m.end():i])) & set(label_of):
                sti.setdefault(label_of[cid], m.group(1))
    return poly, own, typedef, decl, sti, built


def decl_type(text):
    """'const struct cFoo' -> ('cFoo', pointer?)"""
    toks = [x for x in re.findall(r"\w+", text) if x not in
            ("const", "volatile", "struct", "class", "union", "enum", "static", "unsigned", "signed")]
    return (toks[-1] if toks else ""), "*" in text


# ---- emission --------------------------------------------------------------------------------------------------

def q(sym):
    return sym if re.fullmatch(r"[A-Za-z_.][\w.]*", sym) else f'"{sym}"'


def lowbit(a):
    return min(CAP, a & -a) if a else CAP


def runs(objs):
    out = []
    for o in sorted(objs, key=lambda x: x.addr):
        if out and out[-1][-1].addr + out[-1][-1].size == o.addr and out[-1][-1].sec == o.sec:
            out[-1].append(o)
        else:
            out.append([o])
    return out


def emit(path: Path, emitted, rt: Retail, words, names, recipe=None):
    """words: (obj name, offset) -> ('sym', text) | ('zero', why) | ('num', why); others are plain bytes. names:
    the labels to define (the objects and the alias names inside them that the host does not define). recipe (a list:
    --clean): the byte runs become `.zero N`, and each run whose retail bytes are not all zero is appended as
    [label, offset, retail address, size], one entry for runs that touch in both images (adjacent labels of one run)."""
    out = ["# Generated by tools/pc/gen_hostdata.py from the user's own disc: game data, never commit (rule 1).",
           "# i386 GNU as. Retail addresses in comments.", '.section .note.GNU-stack,"",@progbits']
    if recipe is not None:
        out[:2] = ["# Generated by tools/pc/gen_hostdata.py --clean: the labels, sizes and pointer words, every byte",
                   "# run zeroed (no disc bytes; recipe.tsv: what host/clean/discdata.c copies in at start)."]
    cur = []                                    # --clean: the open run [label, offset, retail address, size]

    def flush():
        if cur and any(rt.bytes_at(cur[2], cur[3])):
            recipe.append(list(cur))
        cur.clear()

    def zero_run(o, i, n):
        """--clean: bytes i..i+n of label o, zeroed and recorded."""
        out.append(f".zero {n}")
        if cur and cur[2] + cur[3] == o.addr + i:
            cur[3] += n
        else:
            flush()
            cur.extend([o.name, i, o.addr + i, n])
    by_sec = collections.defaultdict(list)
    for o in emitted:
        by_sec[o.hsec].append(o)
    for sec in ("data", "rodata", "bss"):
        if not by_sec[sec]:
            continue
        out.append(f"\n{SEC_DIRECTIVE[sec]}")
        for run in runs(by_sec[sec]):
            if recipe is not None:
                flush()
            m = max(lowbit(o.addr) for o in run)
            out.append(f"\n.p2align {m.bit_length() - 1}")
            if run[0].addr % m:
                out.append(f".zero {run[0].addr % m}")
            for o in run:
                if o.name.startswith(PAD_PREFIX):
                    if recipe is not None:
                        flush()
                    out.append(f"\n# {o.sec} 0x{o.addr:08X}: a dropped object's place (LAYOUT_SPANS)\n.zero {o.size}")
                    continue
                out.append(f"\n# {o.sec} 0x{o.addr:08X}\n.globl {q(o.name)}\n.type {q(o.name)}, @object\n"
                           f".size {q(o.name)}, {o.size}\n{q(o.name)}:")
                for off, n in sorted(o.aliases):
                    if n in names:
                        out.append(f".globl {q(n)}\n.set {q(n)}, {q(o.name)}+{off}")
                if sec == "bss":
                    out.append(f".zero {o.size}")
                    continue
                data = rt.bytes_at(o.addr, o.size)
                rel = {off: words[(o.name, off)] for off in o.relocs if words[(o.name, off)][0] != "num"}
                if recipe is not None:
                    i = 0
                    for off in sorted(rel) + [o.size]:
                        if off > i:
                            zero_run(o, i, off - i)
                        if off < o.size:
                            flush()
                            kind, text = rel[off]
                            out.append(f".long {text}" if kind == "sym" else f".long 0  # {text}")
                        i = off + 4
                    continue
                i, chunk = 0, []
                while i < o.size:
                    if i in rel:
                        if chunk:
                            out.append(".byte " + ",".join(f"0x{x:02x}" for x in chunk))
                            chunk = []
                        kind, text = rel[i]
                        out.append(f".long {text}" if kind == "sym" else f".long 0  # {text}")
                        i += 4
                        continue
                    chunk.append(data[i])
                    i += 1
                    if len(chunk) == 16:
                        out.append(".byte " + ",".join(f"0x{x:02x}" for x in chunk))
                        chunk = []
                if chunk:
                    out.append(".byte " + ",".join(f"0x{x:02x}" for x in chunk))
    if recipe is not None:
        flush()
    path.write_text("\n".join(out) + "\n")


# ---- check: the assembled object against the retail ELF ---------------------------------------------------------

def read_obj(path: Path):
    """ELF32 relocatable -> ({sym: (value, size, section name)}, {section: bytes}, {section: {off: (sym, type)}})."""
    b = path.read_bytes()
    shoff, = struct.unpack_from("<I", b, 0x20)
    shentsize, shnum, shstrndx = struct.unpack_from("<HHH", b, 0x2E)
    sh = [struct.unpack_from("<IIIIIIIIII", b, shoff + i * shentsize) for i in range(shnum)]
    name = lambda tab, o: b[sh[tab][4] + o:b.index(b"\0", sh[tab][4] + o)].decode()  # noqa: E731
    secname = [name(shstrndx, s[0]) for s in sh]
    data = {secname[i]: (bytes(s[5]) if s[1] == 8 else b[s[4]:s[4] + s[5]]) for i, s in enumerate(sh)}
    syms, symlist = {}, []
    for i, s in enumerate(sh):
        if s[1] == 2:                       # SYMTAB
            for k in range(s[5] // 16):
                st_name, value, size, info, other, shndx = struct.unpack_from("<IIIBBH", b, s[4] + k * 16)
                n = name(s[6], st_name) if st_name else ""
                symlist.append(n)
                if n and 0 < shndx < shnum:
                    syms[n] = (value, size, secname[shndx])
    rels = collections.defaultdict(dict)
    for s in sh:
        if s[1] == 9:                       # REL
            for k in range(s[5] // 8):
                off, info = struct.unpack_from("<II", b, s[4] + k * 8)
                rels[secname[s[7]]][off] = (symlist[info >> 8], info & 0xFF)
    return syms, data, rels


def check(objpath: Path, rt: Retail, emitted, words, n: int, clean=False):
    """N labels of hostdata.o against the retail ELF; --clean: every byte but the pointer words must be zero."""
    syms, data, rels = read_obj(objpath)
    rng = random.Random(20261201)
    withp = sorted(o.name for o in emitted if any(words[(o.name, k)][0] == "sym" for k in o.relocs))
    wp = set(withp)
    code = [x for x in withp if any(words[(x, k)][0] == "sym" and not rt.resolve(t)
                                    for k, (t, _) in rt.objs[x].relocs.items())]   # a function pointer among them
    plain = sorted(o.name for o in emitted if o.name not in wp)
    npt = max(1, n // 4)
    pick = rng.sample(code, min(2, len(code), npt))
    pick += rng.sample(sorted(wp - set(pick)), min(npt - len(pick), len(wp) - len(pick)))
    pick += rng.sample(plain, min(n - len(pick), len(plain)))
    rows, bad = [], 0
    for name in pick:
        o = rt.objs[name]
        value, size, sec = syms[name]
        got = data[sec][value:value + size]
        want = bytearray(rt.bytes_at(o.addr, o.size) if o.hsec != "bss" else bytes(o.size))
        nrel = unver = 0
        errs = []
        for off, (t, add) in sorted(o.relocs.items()):
            kind, text = words[(name, off)]
            r = rels[sec].get(value + off)
            retail_word, = struct.unpack_from("<I", want, off)
            if kind == "sym":
                nrel += 1
                host_sym = text.split("+")[0].strip('"')
                if not r or r[0] != host_sym or r[1] != 1:
                    errs.append(f"+{off:#x}: relocation {r} != {host_sym}")
                ta = rt.addr_of.get(t)
                if ta is None:
                    unver += 1
                elif ta + add != retail_word:
                    errs.append(f"+{off:#x}: retail word {retail_word:#x} != {t}+{add:#x}")
                struct.pack_into("<I", want, off, add)      # REL: the addend sits in place
            elif kind == "zero":
                struct.pack_into("<I", want, off, 0)
        if clean:
            kept = bytearray(len(want))
            for off in o.relocs:
                if words[(name, off)][0] != "num":
                    kept[off:off + 4] = want[off:off + 4]
            want = kept
        if size != o.size:
            errs.append(f"size {size} != {o.size}")
        if got != bytes(want):
            errs.append("bytes differ")
        if value % lowbit(o.addr):
            errs.append(f"alignment: offset {value:#x}, retail {o.addr:#x}")
        bad += bool(errs)
        rows.append(f"  {'BAD' if errs else 'ok '} {name:40} {o.sec:7} 0x{o.addr:08X} {o.size:6} B, "
                    f"{nrel} relocs" + (f" ({unver} targets without a retail address)" if unver else "")
                    + ("; " + "; ".join(errs[:3]) if errs else ""))
    return bad, rows


# ---- main ------------------------------------------------------------------------------------------------------

def main():
    ap = argparse.ArgumentParser(description=__doc__.split("\n\n")[0])
    ap.add_argument("--objs", type=Path, required=True, help="directory of host objects (*.o)")
    ap.add_argument("--out", type=Path, required=True, help="output directory (gitignored or scratch; game data)")
    ap.add_argument("--ssx3", type=Path, default=FORK, help="the fork, read only")
    ap.add_argument("--elf", type=Path, help="the retail ELF (default SSX3/disc/SLUS_207.72)")
    ap.add_argument("--tree", type=Path, help="sources for the declaration scan (default OBJS/../tree, else SSX3)")
    ap.add_argument("--probe", type=Path, help="a host_link.py output directory (names the unbound targets)")
    ap.add_argument("--no-assemble", action="store_true")
    ap.add_argument("--cc", choices=("system", "pinned"), default="system",
                    help="the assembler's clang (host_build.py --cc; tools/pc/host_compile.py set_toolchain)")
    ap.add_argument("--check", type=int, default=0, metavar="N", help="spot-check N labels of hostdata.o")
    ap.add_argument("--clean", action="store_true",
                    help="zeros for every byte run and OUT/recipe.tsv (host_build.py --clean; the module's comment)")
    a = ap.parse_args()
    out = a.out.resolve()
    out.mkdir(parents=True, exist_ok=True)
    tree = a.tree or (a.objs.parent / "tree" if (a.objs.parent / "tree").is_dir() else a.ssx3)

    rt = Retail(a.ssx3, a.elf or a.ssx3 / "disc/SLUS_207.72")
    if rt.mismatch:
        sys.exit(f"{rt.mismatch} splat byte comments disagree with the ELF: regenerate asm/ (configure.py) first")
    host = Host(sorted(a.objs.glob("*.o")), out / "link")
    groups = {}
    if a.probe:
        for fn in ("undefined.tsv", "data_closure.tsv"):
            for ln in (a.probe / fn).read_text().splitlines()[1:]:
                f = ln.split("\t")
                groups.setdefault(f[2], f"({f[0]}) {f[1]}")

    # the labels the host needs, then everything their pointer words reach
    need = sorted(r for r in host.undefined if rt.resolve(r))
    emitted, words = {}, {}
    dropped_needed = collections.defaultdict(set)    # kind -> names the host objects still reference
    dropped_words = collections.Counter()            # kind -> pointer words zeroed
    bound = collections.Counter()
    unbound = collections.defaultdict(list)          # target -> [(label, offset)]
    numeric = collections.Counter()
    vptr = collections.defaultdict(list)             # label -> [(offset, vtable)]
    reached = set()
    # A struct's tail: splat splits a retail object wherever another unit's asm referenced a field, giving the field
    # its own D_XXXXXXXX label (gFileSysOpts at 0x450C10 is 0x24 bytes; D_00450C14 / D_00450C18 are its malloc and
    # free). An emitted label is therefore followed by the D_ labels adjacent to it, so the object keeps its retail
    # bytes and size even when no host object names those fields. A named label ends the run.
    by_start = {}
    for ob in rt.objs.values():
        by_start.setdefault(ob.addr, ob)
    tails = set()
    todo = list(need)
    pads = []
    for lo, hi in LAYOUT_SPANS:
        for o in sorted(rt.objs.values(), key=lambda x: x.addr):
            if lo <= o.addr < hi:
                if drop_kind(o) or o.name in host.defs:
                    pad = Obj(f"{PAD_PREFIX}{o.addr:08X}", o.addr, o.sec, o.origin)
                    pad.size = o.size
                    pads.append(pad)
                else:
                    todo.append(o.name)
    while todo:
        n = todo.pop()
        o, _ = rt.resolve(n)
        k = drop_kind(o)
        if k:
            if n in need:
                dropped_needed[k].add(o.name)
            continue
        if o.name in emitted:
            continue
        emitted[o.name] = o
        nx = by_start.get(o.addr + o.size)
        if (nx and re.fullmatch(r"D_[0-9A-F]{8}", nx.name) and nx.name not in host.defs and nx.name not in emitted
                and not drop_kind(nx) and nx.hsec == o.hsec):
            tails.add(nx.name)
            todo.append(nx.name)
        for off, (t, add) in sorted(o.relocs.items()):
            txt = q(t) + (f"+{add:#x}" if add else "")
            r = None if t in host.defs else rt.resolve(t)
            if t in host.defs:
                words[(o.name, off)] = ("sym", txt)
                bound["host symbol, same name"] += 1
            elif r:
                k = drop_kind(r[0])
                if k:
                    words[(o.name, off)] = ("zero", f"dropped {k}: {t}")
                    dropped_words[k] += 1
                    if k == "retail vtable":
                        vptr[o.name].append((off, t))
                else:
                    words[(o.name, off)] = ("sym", txt)
                    bound["hostdata label"] += 1
                    if r[0].name not in emitted:
                        reached.add(r[0].name)
                        todo.append(t)
            elif t in NUMBERS or t in rt.absyms and not 0x100000 <= rt.absyms[t] < 0x10000000:
                words[(o.name, off)] = ("num", t)
                numeric[t] += 1
            elif code_drop_kind(t):
                words[(o.name, off)] = ("zero", f"dropped {code_drop_kind(t)}: {t}")
                dropped_words[code_drop_kind(t)] += 1
            else:
                hn, how = host.name_for(t)
                if hn:
                    words[(o.name, off)] = ("sym", q(hn) + (f"+{add:#x}" if add else ""))
                    bound[how] += 1
                else:
                    words[(o.name, off)] = ("sym", txt)
                    unbound[t].append((o.name, off))
    emitted_names = set(emitted) | {n for o in emitted.values() for _, n in o.aliases if n not in host.defs}
    em = list(emitted.values())
    recipe = [] if a.clean else None
    emit(out / "hostdata.s", em + pads, rt, words, emitted_names, recipe)
    if recipe is not None:
        with open(out / "recipe.tsv", "w") as f:
            f.write("label\toffset\tretail\tsize\tsection\n")
            for name, off, va, size in recipe:
                f.write(f"{name}\t{off}\t0x{va:08X}\t{size}\t{rt.objs[name].hsec}\n")
        rods = sorted((o.addr, o.name, o.size) for o in em if o.hsec == "rodata")
        (out / "rodata_range.txt").write_text(f"{rods[0][1]}\t{rods[-1][1]}\t{rods[-1][2]}\n" if rods else "")

    # objects whose host layout differs
    retail_vt = {n for n in rt.objs if n.endswith("_vtbl")}
    poly, own, typedef, decl, sti, built = scan_types(tree, set(emitted_names), retail_vt)
    layout = {}                                       # name -> (group, [reasons])
    for o in em:
        why, grp = [], None
        if o.name in vptr:
            why.append("retail vptr word at " + ", ".join(f"+{off:#x} ({t})" for off, t in vptr[o.name]))
            grp = "static retail vptr"
        for f, text in decl.get(o.name, []):
            t, ptr = decl_type(text)
            t = typedef.get(t, t)
            if not ptr and (t in poly or t in own):
                why.append(f"declared {'HOST_OWN_LAYOUT' if t in own else 'polymorphic'} {t} ({f})")
                grp = grp or ("HOST_OWN_LAYOUT" if t in own else "C++ class (clang layout)")
                break
        seen = set()
        for cls, how, f in built.get(o.name, []):
            if (cls, how) not in seen:
                seen.add((cls, how))
                why.append(f"{how} {cls} ({f})" if how in ("placement new", "VPTR_OF") else f"{how} ({f})")
                if how == "placement new" or (how.startswith("constructor") and cls in poly and "_" not in
                                               how.split()[-1].lstrip("_")):
                    grp = grp or "C++ class (clang layout)"
        if why:
            layout[o.name] = (grp or "retail vptr stored at run time", why)

    # splat's numeric .word lines in the retail address range, and those equal to a known retail label or
    # function address: pointers splat may have left as numbers (jump tables are dropped)
    known = set(rt.addr_of.values())
    suspect, inrange = collections.Counter(), 0
    for o in em:
        if o.hsec == "bss":
            continue
        b = rt.bytes_at(o.addr, o.size)
        for off in o.numwords:
            v, = struct.unpack_from("<I", b, off)
            if 0x100000 <= v < 0x53EB00:
                inrange += 1
                suspect[o.name] += v in known

    # tables and report
    with open(out / "hostdata.tsv", "w") as f:
        f.write("label\tretail_section\taddr\tsize\talign\tptr_words\tzeroed\tunbound\tneeded_by_host\tlayout\n")
        for o in sorted(em, key=lambda x: x.addr):
            ks = [words[(o.name, k)] for k in o.relocs]
            f.write(f"{o.name}\t{o.sec}\t0x{o.addr:08X}\t{o.size}\t{lowbit(o.addr)}\t"
                    f"{sum(1 for x in ks if x[0] == 'sym')}\t{sum(1 for x in ks if x[0] == 'zero')}\t"
                    f"{sum(1 for t, u in unbound.items() for x in u if x[0] == o.name)}\t"
                    f"{'yes' if o.name in need or any(n in need for _, n in o.aliases) else 'closure'}\t"
                    f"{'; '.join(layout.get(o.name, ('', []))[1])}\n")
    tally = collections.Counter(o.hsec for o in em)
    size = collections.Counter()
    for o in em:
        size[o.hsec] += o.size
    nptr = sum(1 for v in words.values() if v[0] == "sym")
    rep = [f"hostdata: {len(em)} labels ({len(set(need))} referenced by the host objects, "
           f"{len(em) - len([o for o in em if o.name in need or any(n in need for _, n in o.aliases)])} more "
           f"reached by pointers or as a struct's tail ({len(tails & {o.name for o in em})})), "
           f"{sum(size.values()):,} bytes",
           "  " + ", ".join(f"{s} {tally[s]} labels / {size[s]:,} B" for s in ("data", "rodata", "bss")),
           f"  {sum(1 for o in em for _, n in o.aliases if n in emitted_names)} alias labels inside them "
           f"(names splat gives by address)",
           f"pointer words: {nptr} relocations ("
           + ", ".join(f"{n} {k}" for k, n in bound.most_common()) + f"; {sum(len(v) for v in unbound.values())} "
           f"to {len(unbound)} unbound names), {sum(dropped_words.values())} zeroed, {sum(numeric.values())} kept "
           f"as absolute numbers ({', '.join(sorted(numeric))})",
           "dropped kinds (labels the host objects still reference / pointer words zeroed in kept labels):"]
    for k in sorted(set(dropped_needed) | set(dropped_words)):
        rep.append(f"  {k}: {len(dropped_needed[k])} referenced / {dropped_words[k]} words")
    rep.append(f"unbound code pointers: {len(unbound)} names, {sum(len(v) for v in unbound.values())} words")
    for t, refs in sorted(unbound.items(), key=lambda x: (groups.get(x[0], "~"), x[0])):
        rep.append(f"  {t}\t{groups.get(t, '(not in the probe tables)')}\t{len(refs)} words, in "
                   + ", ".join(sorted({r[0] for r in refs})[:3]))
    lg = collections.Counter(g for g, _ in layout.values())
    rep.append(f"objects whose host layout differs: {len(layout)} (" + ", ".join(f"{n} {g}" for g, n in lg.items())
               + ")")
    for n, (grp, why) in sorted(layout.items(), key=lambda x: (x[1][0], x[0])):
        o = emitted[n]
        init = o.hsec != "bss" and any(rt.bytes_at(o.addr, o.size))
        by = f"{sti[n]} constructs it" if n in sti else "constructed at run time"
        fix = ("host-side definition with the retail field values in a HOST static initializer (drop it here)"
               if init else f"host-side storage of sizeof(T) (drop it here); {by}")
        if grp == "retail vptr stored at run time":
            fix += "; its constructor becomes a real C++ one (the VPTR_OF / VPTR_AT conversion)"
        rep.append(f"  [{grp}] {n}\t{o.sec} {o.size} B\t{'; '.join(why)[:200]}\t-> {fix}")
    made = [x for x in rt.numptrs if x[0] in emitted_names]
    rep.append(f"numeric .word lines made label + offset pointers (their value lies inside a data label): "
               f"{len(made)} in emitted labels ({len(rt.numptrs)} in all), e.g. "
               + ", ".join(f"{n}+{k} -> {t}+{d}" for n, k, t, d in made[:4]))
    madek = {(n, k) for n, k, _, _ in rt.numptrs}
    inner = [(o.name, k, t, d) for o in rt.objs.values() for k, (t, d) in sorted(o.relocs.items())
             if d and t != o.name and t in rt.objs and (o.name, k) not in madek]
    rep.append(f"text .word lines splat wrote as label + offset (TEXT_WORDS, kept as retail bytes): "
               f"{len(rt.textwords)} of {len(TEXT_WORDS)}; other label + offset words into another data label: "
               f"{len(inner)}" + "".join(f", {n}+{k} -> {t}+{d}" for n, k, t, d in inner[:8]))
    rep.append(f"numeric .word lines in the retail address range: {inrange}; {sum(suspect.values())} of them equal "
               f"a known retail label / function address (possible pointers left as numbers), in "
               f"{sum(1 for v in suspect.values() if v)} labels: "
               + ", ".join(f"{n} {c}" for n, c in suspect.most_common(8) if c))
    if not a.no_assemble:
        import host_compile as hc
        hc.set_toolchain(a.cc)
        r = subprocess.run(hc.CLANG + ["-m32", "-c", str(out / "hostdata.s"), "-o", str(out / "hostdata.o")],
                           capture_output=True, text=True)
        rep.append(f"assemble (clang -m32 -c): {'ok' if r.returncode == 0 else 'FAILED'}"
                   + (f", {len(r.stderr.splitlines())} lines of diagnostics" if r.stderr else ", no diagnostics"))
        if r.returncode:
            print(r.stderr[-2000:], file=sys.stderr)
        elif a.check:
            bad, rows = check(out / "hostdata.o", rt, em, words, a.check, a.clean)
            rep.append(f"spot check: {len(rows) - bad} / {len(rows)} labels match the retail ELF "
                       "(bytes, size, alignment, relocation symbol and addend)")
            rep.extend(rows)
    (out / "hostdata_report.txt").write_text("\n".join(rep) + "\n")
    if recipe is not None:
        rep.insert(1, f"  --clean: every byte run zeroed; recipe.tsv: {len(recipe)} runs, "
                      f"{sum(r[3] for r in recipe):,} bytes to fill at start")
        (out / "hostdata_report.txt").write_text("\n".join(rep) + "\n")
    for ln in rep:
        if not ln.startswith("  ") or len(ln) < 100:
            print(ln if len(ln) <= 160 else ln[:157] + "...")


if __name__ == "__main__":
    main()
