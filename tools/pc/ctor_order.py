#!/usr/bin/env python3
"""ctor_order: no code that runs before the clean build's fill reads the game's data (round CL, notes/online/ALPHA.md
section 2.1 step 4; a full_check step).

    python3 tools/pc/ctor_order.py OUT        # a host_build.py output directory (its Linux objects)

A clean build (host_build.py --clean) holds zeros where hostdata.o and vutext.o hold the retail bytes, and
host/clean/discdata.c's constructor (priority 103) copies them in from the player's disc. Whatever runs earlier must
not read them: .preinit_array, the constructors of priority 101-102 (plat/hwmap.c's windows, plat/mem.c's arena,
plat/eekernel.c's dump signal) and the others of priority 103 (plat/fptrap.c's; their order against the fill is the
linker's). Only hostdata's .data / .rodata labels and the VU chains count: its .bss is zeros in every build. From
those roots the check follows every function they may reach, through the objects' relocations and their direct
calls (objdump -dr: a call within one object needs no relocation), into game, host/ and pc/ objects alike; an
address-taken function counts as reached, and a reference to an object's .text section reaches all of that object's
functions. It fails when a reached function references such a label (OUT/hostdata/hostdata.s,
OUT/vutext.s, OUT/aliases.ld's names) and prints the chain from the constructor. The same sources make the Windows
image, so the Linux objects stand for both. A default build is checked the same way (the labels are the same).
Exit 0 OK, 1 a violation, 2 usage.
"""
import collections
import re
import struct
import subprocess
import sys
from pathlib import Path

FILL = "DiscDataFill"
LAST = 103           # host/clean/discdata.c's priority: roots are below it, or equal to it and not the fill


def early_ctors(path: Path):
    """-> [(function, section)]: the functions an ELF32 relocatable's .preinit_array and .init_array.N (N <= LAST)
    name. A REL entry names a symbol, often the section `.text` with the function's offset in place (a static
    function): that offset is resolved through the symbol table."""
    b = path.read_bytes()
    if b[:4] != b"\x7fELF":
        return []
    shoff, = struct.unpack_from("<I", b, 0x20)
    shentsize, shnum, shstrndx = struct.unpack_from("<HHH", b, 0x2E)
    sh = [struct.unpack_from("<IIIIIIIIII", b, shoff + i * shentsize) for i in range(shnum)]
    st = sh[shstrndx][4]
    name = [b[st + s[0]:b.index(b"\0", st + s[0])].decode() for s in sh]
    early = {i for i, n in enumerate(name) if n == ".preinit_array"
             or (re.fullmatch(r"\.init_array\.\d+", n) and int(n.split(".")[2]) <= LAST)}
    if not early:
        return []
    syms = []
    for s in sh:
        if s[1] == 2:                                   # SYMTAB
            for k in range(s[5] // 16):
                stn, value, size, info, _, shndx = struct.unpack_from("<IIIBBH", b, s[4] + k * 16)
                strtab = sh[s[6]][4]
                syms.append((b[strtab + stn:b.index(b"\0", strtab + stn)].decode(), value, size, info & 15, shndx))
    res = []
    for s in sh:
        if s[1] == 9 and s[7] in early:                 # REL for an early section
            for k in range(s[5] // 8):
                off, info = struct.unpack_from("<II", b, s[4] + k * 8)
                sym = syms[info >> 8]
                add, = struct.unpack_from("<I", b, sh[s[7]][4] + off)
                if sym[3] == 3:                         # STT_SECTION: the function at that offset
                    fn = next((n for n, v, z, typ, x in syms if typ == 2 and x == sym[4] and v == add), None)
                else:
                    fn = sym[0]
                res.append((fn or f"{name[sym[4]]}+{add:#x}", name[s[7]]))
    return res


def objects(out: Path) -> list:
    """The Linux link's objects of OUT (game units, the replaced units' copies, host/ and pc/, the libraries)."""
    res = []
    for d in ("hc/replaced", "hc/obj", "host", "mpeg2/linux", "crypto/linux"):
        res += sorted((out / d).glob("*.o"))
    seen, uniq = set(), []
    for p in res:                                   # hc/replaced's copy of a unit wins over hc/obj's
        if p.name not in seen:
            seen.add(p.name)
            uniq.append(p)
    return uniq


def data_labels(out: Path) -> set:
    """The labels the fill writes: hostdata's .data / .rodata ones (its .bss is zeros in every build), vutext's, and
    aliases.ld's names (labels + offsets)."""
    names, sec = set(), ".data"
    for f in (out / "hostdata/hostdata.s", out / "vutext.s"):
        if not f.exists():
            continue
        for ln in f.read_text().splitlines():
            m = re.match(r"\s*(?:\.section\s+)?(\.data|\.rodata|\.bss)\b", ln)
            if m:
                sec = m.group(1)
            m = re.match(r'\s*\.globl\s+"?([^"\s]+)"?', ln)
            if m and sec != ".bss":
                names.add(m.group(1))
    if (out / "aliases.ld").exists():
        names |= set(re.findall(r"PROVIDE\((\S+) =", (out / "aliases.ld").read_text()))
    return names


class Disasm:
    """objdump -dr of an object, per function: the symbols its relocations name and its direct call / jump targets."""

    def __init__(self):
        self.cache = {}

    def funcs(self, obj: Path) -> dict:
        if obj not in self.cache:
            out = subprocess.run(["objdump", "-dr", "--no-show-raw-insn", str(obj)], capture_output=True,
                                 text=True).stdout
            res, cur = collections.defaultdict(set), None
            for ln in out.splitlines():
                m = re.match(r"^[0-9a-f]+ <(.+)>:$", ln)
                if m:
                    cur = m.group(1)
                    res[cur]
                    continue
                if cur is None:
                    continue
                m = re.search(r"\sR_386_\w+\s+(\S+?)(?:[+-]0x[0-9a-f]+)?$", ln)
                if m:
                    res[cur].add(m.group(1))
                    continue
                m = re.search(r"\s(?:call|jmp|j\w+)\s+[0-9a-f]+ <([^>+]+)(?:\+0x[0-9a-f]+)?>", ln)
                if m:
                    res[cur].add(m.group(1))
            self.cache[obj] = res
        return self.cache[obj]


def main():
    if len(sys.argv) != 2:
        print(__doc__.split("\n\n")[1], file=sys.stderr)
        sys.exit(2)
    out = Path(sys.argv[1]).resolve()
    objs = objects(out)
    if not objs:
        sys.exit(f"{out}: no host build objects")
    labels = data_labels(out)
    if not labels:
        sys.exit(f"{out}: no hostdata.s")
    # global functions: name -> object (nm -A over every object at once)
    defs = {}
    r = subprocess.run(["nm", "-A", "--defined-only"] + [str(o) for o in objs], capture_output=True, text=True)
    for ln in r.stdout.splitlines():
        m = re.match(r"^(.+?):\s*[0-9a-f]+ ([TtWw]) (\S+)$", ln)
        if m and m.group(2) in "TW":
            defs.setdefault(m.group(3), Path(m.group(1)))
    # roots: the constructors that may run before the fill
    roots = [(o, f, sec) for o in objs for f, sec in early_ctors(o) if f != FILL]
    dis = Disasm()
    parent, todo, bad = {}, [], []
    for o, f, sec in roots:
        key = (o, f)
        if key not in parent:
            parent[key] = (None, sec)
            todo.append(key)
    while todo:
        o, f = todo.pop()
        fns = dis.funcs(o)
        for t in sorted(fns.get(f, ())):
            if t in labels:
                bad.append(((o, f), t))
                continue
            if t.startswith(".text"):
                nxt = [(o, g) for g in fns]                # an address-taken static function: all of the object's
            elif t in fns and t not in defs:
                nxt = [(o, t)]                             # a local function of the same object
            elif t in defs:
                nxt = [(defs[t], t)]
            else:
                nxt = []                                   # data, or a library function
            for k in nxt:
                if k not in parent:
                    parent[k] = ((o, f), None)
                    todo.append(k)
    print(f"ctor_order: {len(roots)} constructors run before or beside the fill (priority <= {LAST}, .preinit_array): "
          + ", ".join(f"{f} ({o.name} {s})" for o, f, s in roots))
    print(f"ctor_order: {len(parent)} functions reachable from them in {len({o for o, _ in parent})} objects; "
          f"{len(labels)} hostdata / vutext labels")
    for (k, label) in bad[:20]:
        chain = [k]
        while parent[chain[-1]][0]:
            chain.append(parent[chain[-1]][0])
        print(f"  FAIL: {label} is read by " + " <- ".join(f"{f} ({o.name})" for o, f in chain))
    print("ctor_order: " + (f"FAILED: {len(bad)} references to the game's data before the fill" if bad else "OK"))
    sys.exit(1 if bad else 0)


if __name__ == "__main__":
    main()
