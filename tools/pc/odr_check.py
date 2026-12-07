#!/usr/bin/env python3
"""odr_check: inline functions and other weak definitions that two host objects define differently.

    python3 tools/pc/odr_check.py OUT [--baseline FILE] [-v]

C++'s one-definition rule lets every unit that uses an inline function (a member defined in its class, an implicit
constructor or destructor, a vtable) emit its own copy; the linker keeps one and drops the rest, assuming they are
all the same. Our units break that assumption easily: many declare their own local view of a type (a helper struct
with EA's constructors, a class's ctor / dtor written out where retail inlined it), and two views with one name but
different bodies are an ODR violation. On the PS2 build the matched code is retail's asm, or g++ 2.95 inlined the
helper; the host compiles at -O0, inlines nothing, and every caller in the program runs whichever copy the linker
kept. Round B2: instanceman.cpp's t4VectorWXYZ(w, x, y, z) and bx/ps2main.cpp's t4VectorWXYZ(x, y, z, w) shared
one mangled constructor, so cMeshAnimNode::update turned every broken-object piece about 180 degrees a tick (the
"flickery shatter": shards and tree leaves alternating every other frame).

The check reads the host build's i386 ELF objects (OUT/hc/obj: the game units, OUT/host: platform, runtime and pc/,
OUT/drafts/test: the drafts) directly: for every weak symbol defined in more than one object it compares the bytes
of each copy, with every relocated field cleared and the relocation's target compared instead (a named symbol by
name and offset; a string literal by its text; a constant-pool entry by its value), so the same source compiled in
two units compares equal. What it does not see: two views of a type whose members are not inline (their layouts
differ without a shared symbol: tools/pc/offset_check.py and the CHECK_OFFSET asserts cover those).

Some differences are harmless: clang at -O0 skips a destructor's vptr store when every member's destructor body is
visible and empty, so one unit's copy may lack it, and two views may set bit-fields in another order. The
baseline FILE (default tools/pc/odr_baseline.txt) lists the accepted symbols, one per line with the reason after
a `#`. Prints the count; -v or a finding past the baseline also lists them, with the units of each variant. Exit 1
when a symbol outside the baseline differs.

An -O2 build (host_build.py --opt 2; OUT/state.json) adds tools/pc/odr_baseline_o2.txt (--o2-baseline): copies that
are equal at -O0 (the same source) but differ at -O2 because their units can inline different callees (a weak inline
function calling a function one of the units defines). The -O0 build stays the source-level check; the -O2 one adds
the class -O0 cannot see (a callee declared with other attributes in one unit), and its baseline the inlining cases,
each checked by hand (notes/port/O2.md section 8).
"""
import argparse
import collections
import json
import struct
import subprocess
import sys
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

sys.path.insert(0, str(Path(__file__).absolute().parent))
from paths import HERE  # noqa: E402  (tools/pc/paths.py)
SHT_SYMTAB, SHT_REL, SHT_NOBITS = 2, 9, 8
STB_WEAK, STT_SECTION = 2, 3
R_386_PC32 = 2


class Elf32:
    """The parts of a little-endian ELF32 relocatable object the check needs: sections, symbols, REL relocations."""
    renames: dict = {}

    def __init__(self, path: Path):
        self.path = path
        d = self.data = path.read_bytes()
        if d[:4] != b"\x7fELF" or d[4] != 1 or d[5] != 1:
            raise ValueError(f"{path}: not a little-endian ELF32 object")
        shoff, = struct.unpack_from("<I", d, 0x20)
        shentsize, shnum, shstrndx = struct.unpack_from("<HHH", d, 0x2E)
        self.sec = [struct.unpack_from("<IIIIIIIIII", d, shoff + i * shentsize) for i in range(shnum)]
        shstr = self.sec[shstrndx]
        self.names = [self.cstr(shstr[4] + s[0]) for s in self.sec]
        self.syms, self.rels = [], collections.defaultdict(list)
        for i, s in enumerate(self.sec):
            if s[1] == SHT_SYMTAB:
                strtab = self.sec[s[6]][4]
                for off in range(s[4], s[4] + s[5], 16):
                    name, value, size, info, _, shndx = struct.unpack_from("<IIIBBH", d, off)
                    self.syms.append((self.cstr(strtab + name), value, size, info, shndx))
        for s in self.sec:
            if s[1] == SHT_REL:
                for off in range(s[4], s[4] + s[5], 8):
                    r_off, r_info = struct.unpack_from("<II", d, off)
                    self.rels[s[7]].append((r_off, r_info >> 8, r_info & 0xFF))

    def cstr(self, off: int) -> str:
        return self.data[off:self.data.index(b"\0", off)].decode("latin-1")

    def sec_bytes(self, idx: int) -> bytes:
        s = self.sec[idx]
        return b"\0" * s[5] if s[1] == SHT_NOBITS else self.data[s[4]:s[4] + s[5]]

    def weak_defs(self):
        """-> (name, section index, value, size) of the defined weak symbols."""
        return [(n, sh, v, sz) for n, v, sz, info, sh in self.syms if info >> 4 == STB_WEAK and 0 < sh < 0xFF00]

    def target(self, sym: int, addend: int) -> str:
        """A relocation target as a unit-independent string: a name and offset, or the bytes it points at."""
        name, value, _, info, shndx = self.syms[sym]
        if info & 0xF != STT_SECTION:
            return f"{self.renames.get(name, name)}+{addend}"
        sname = self.names[shndx]
        body = self.sec_bytes(shndx)
        off = value + addend
        if sname.startswith(".rodata.str"):
            end = body.find(b"\0", off)
            return f"str:{body[off:end if end >= 0 else None]!r}"
        if sname.startswith(".rodata"):                  # a pool entry: its element size (.rodata.cst4: 4)
            return f"const:{body[off:off + (self.sec[shndx][9] or 4)].hex()}"
        for n, v, sz, inf, sh in self.syms:              # a unit-local function or object: by its own name
            if sh == shndx and n and inf & 0xF != STT_SECTION and v <= off < v + max(sz, 1):
                return f"{n}+{off - v}"
        return f"{sname}+{off}"

    def normalized(self, shndx: int, value: int, size: int) -> tuple:
        """-> a definition's bytes with every relocated field zeroed, and the relocations' types and targets."""
        body = bytearray(self.sec_bytes(shndx)[value:value + size])
        relocs = []
        for r_off, sym, typ in sorted(self.rels.get(shndx, ())):
            if value <= r_off < value + size:
                at = r_off - value
                addend, = struct.unpack_from("<i", body, at)
                body[at:at + 4] = b"\0\0\0\0"
                relocs.append((at, typ, self.target(sym, addend + 4 if typ == R_386_PC32 else addend)))
        return bytes(body), tuple(relocs)


def objects(out: Path) -> list:
    """-> the host objects the executable links: game units, platform / runtime / pc, and the drafts."""
    return sorted(p for d in ("hc/obj", "host", "drafts/test") for p in (out / d).glob("*.o"))


def findings(out: Path) -> dict:
    """-> {weak symbol: [[unit, ...] per distinct definition]} for the symbols defined differently."""
    with ThreadPoolExecutor() as ex:
        elves = list(ex.map(Elf32, objects(out)))
    renames = out / "renames.json"                       # a draft's stale func_<addr> name -> the unit's real one
    Elf32.renames = json.loads(renames.read_text()) if renames.exists() else {}
    defs = collections.defaultdict(list)
    for e in elves:
        for name, sh, value, size in e.weak_defs():
            defs[name].append((e, sh, value, size))
    bad = {}
    for name, copies in defs.items():
        if len(copies) < 2:
            continue
        variants = collections.defaultdict(list)
        for e, sh, value, size in copies:
            variants[e.normalized(sh, value, size)].append(e.path.name.replace(".o", ""))
        if len(variants) > 1:
            bad[name] = sorted(variants.values(), key=lambda units: units[0])
    return bad


def read_baseline(path: Path) -> set:
    if not path.exists():
        return set()
    return {ln.split("#")[0].strip() for ln in path.read_text().splitlines() if ln.split("#")[0].strip()}


def build_opt(out: Path) -> int:
    """The optimisation level OUT was built at (host_build.py's state.json: toolchain [cc, opt, ...]); 0 if unknown."""
    try:
        return int(json.loads((out / "state.json").read_text())["toolchain"][1])
    except (OSError, ValueError, KeyError, IndexError, TypeError):
        return 0


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("out", type=Path, help="a host_build.py output directory")
    ap.add_argument("--baseline", type=Path, default=HERE / "odr_baseline.txt")
    ap.add_argument("--o2-baseline", type=Path, default=HERE / "odr_baseline_o2.txt",
                    help="added to --baseline for an -O2 build: copies that differ only by what their units inline")
    ap.add_argument("-v", action="store_true", help="list every finding, baseline ones too")
    a = ap.parse_args()
    if not (a.out / "hc/obj").is_dir():
        sys.exit(f"{a.out}: no hc/obj (not a host_build.py output directory)")
    bad = findings(a.out)
    base = read_baseline(a.baseline) | (read_baseline(a.o2_baseline) if build_opt(a.out) == 2 else set())
    new = sorted(set(bad) - base)
    print(f"odr: {len(bad)} weak symbols defined differently ({len(new)} outside the baseline of {len(base)})")
    show = sorted(bad) if a.v else new
    if show:
        demangled = subprocess.run(["c++filt"], input="\n".join(show), capture_output=True,
                                   text=True).stdout.split("\n")
        for sym, dem in zip(show, demangled):
            mark = "" if sym in base else "NEW "
            print(f"  {mark}{sym}  ({dem})")
            for units in bad[sym]:
                print(f"      {', '.join(units[:4])}{' ...' if len(units) > 4 else ''}")
    gone = sorted(base - set(bad))
    if gone and a.v:
        print(f"  baseline entries no longer found: {', '.join(gone)}")
    return 1 if new else 0


if __name__ == "__main__":
    sys.exit(main())
