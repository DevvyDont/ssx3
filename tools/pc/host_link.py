#!/usr/bin/env python3
"""Host build step 1 probe: link every host object and classify what is missing (notes/port/HOST_LINK.md).

    python3 tools/pc/host_link.py [--rev REV] [--out DIR] [--jobs N] [--no-compile] [--no-keyfn]

1. Compiles the fork snapshot with host_compile.py into DIR/hc (--no-compile reuses DIR/hc).
2. Links every object with ld.lld twice (clang -m32 -nostdlib -nostartfiles, entry 0, raw symbol names): with no
   libraries, which lists every undefined symbol (DIR/raw.log), then with the host C / C++ runtime (-lstdc++ -lm,
   plus clang's -lc -lgcc) to see which of them the host provides (DIR/libs.log).
3. Reads every object's symbol table (nm): names defined in more than one object, and names only an
   `__asm__("a = b")` equate mentions (nm shows them undefined, but no relocation uses them, so lld doesn't care).
4. Classifies each undefined symbol by where the PS2 build defines it: asm/data labels, config/undefined_syms*.txt
   (absolute addresses), the INCLUDE_ASM index of src/ (name -> unit), the 81 functions with no C
   (tools/pc/data/no_c_functions.tsv), the units the host drops or can't compile yet, include/plat/eesystem.h.
   Itanium-mangled names are demangled (c++filt) and mapped to retail names first: a caller that declares
   `void f(void*);` in C++ gets f__FPv from ee-gcc 2.95 (the retail name) but _Z1fPv from clang.
5. With the libclang venv (tools/.venv-clang), finds the key function of each class whose vtable or typeinfo is
   missing: clang emits both only in the unit that defines that function as a member.
6. Follows the `.word` pointers of the data labels the link needs (what a gen_hostdata pass must also resolve),
   and compiles the VU0-blocked units to LLVM IR (inline asm fails only at code generation) to preview what they
   will define and need.
Writes DIR/undefined.tsv, multidef.tsv, vtables.tsv and data_closure.tsv, and prints the counts. Reads the retail ELF
(disc/) and splat's asm/data from the fork's disk; nothing it writes holds game data, but DIR/hc/tree is fork source.
"""
import argparse
import bisect
import collections
import json
import re
import struct
import subprocess
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).absolute().parent))
from paths import CLANG_PY, DATA, FORK, HERE  # noqa: E402  (tools/pc/paths.py)
SSX3 = FORK
VENV_PY = CLANG_PY
DROPPED = {"seg/seg_2FE810", "seg/seg_325220", "seg/seg_3249A0", "seg/seg_312310", "seg/seg_313F58",
           "seg/seg_3113A0_eh", "seg/seg_313800_exception", "seg/seg_315B68_tinfo", "seg/seg_316FB8", "sce/crt0",
           "seg/ctor_1218"}   # ctor_1218: crt EH-frame teardown (HOST_LINK.md)
RUNTIME_UNITS = {"seg/seg_312310": "libgcc", "seg/seg_313F58": "libgcc soft-float",
                 "seg/seg_3113A0_eh": "g++ 2.95 EH", "seg/seg_313800_exception": "g++ 2.95 EH",
                 "seg/seg_315B68_tinfo": "g++ 2.95 RTTI", "seg/seg_316FB8": "newlib"}
# units that waited on the VU0 microprogram ports: all compile since round vu0p (fork 7f5af0ac)
VU0_UNITS: set = set()
LINK = ["clang", "-m32", "-fuse-ld=lld", "-nostartfiles", "-no-pie", "-Wl,--no-demangle", "-Wl,--error-limit=0",
        "-Wl,-e,0"]
CATS = {"a": "data that exists only as splat asm", "b": "the 81 functions with no C",
        "c": "SDK / IOP / hardware (platform layer)", "d": "C / C++ runtime", "e": "defined in a VU0-blocked unit",
        "f": "Plat* (include/plat/eesystem.h)", "g": "other"}


def sh(cmd, **kw):
    return subprocess.run(cmd, capture_output=True, text=True, **kw)


def rev_text(rev: str, path: str) -> str:
    """A tracked fork file at REV (config/ matches the snapshot's src/); asm/ is splat output, read from disk."""
    if rev == "WORKTREE":
        return (SSX3 / path).read_text()
    r = sh(["git", "show", f"{rev}:{path}"], cwd=SSX3)
    return r.stdout if r.returncode == 0 else (SSX3 / path).read_text()


# ---- PS2 side --------------------------------------------------------------------------------------------------

def elf_sections(path: Path) -> dict:
    """name -> (addr, size) from the retail ELF's section headers (it has no symbol table)."""
    b = path.read_bytes()
    shoff, = struct.unpack_from("<I", b, 0x20)
    shentsize, shnum, shstrndx = struct.unpack_from("<HHH", b, 0x2E)
    hdr = [struct.unpack_from("<IIIIII", b, shoff + i * shentsize) for i in range(shnum)]
    stroff = hdr[shstrndx][4]
    out = {}
    for name, _, _, addr, _, size in hdr:
        out[b[stroff + name:b.index(b"\0", stroff + name)].decode()] = (addr, size)
    return out


def data_labels(secs: dict) -> dict:
    """dlabel name -> {sec, addr, size, ptrs}: size runs to the next label (or the section end); ptrs counts the
    `.word symbol` lines (relocations) inside it."""
    out = {}
    for f in sorted((SSX3 / "asm/data").glob("*.*.s")):
        sec = "." + f.name.split(".")[1]
        end = sum(secs[sec])
        cur = None
        labels = []
        for line in f.read_text(errors="replace").splitlines():
            m = re.match(r"dlabel (\S+)", line)
            if m:
                cur = {"name": m.group(1), "sec": sec, "addr": None, "ptrs": 0, "targets": []}
                labels.append(cur)
                continue
            m = re.match(r"\s*/\* [0-9A-F]+ ([0-9A-F]{8}) [^*]*\*/\s*\.(\w+)\s*(\S*)", line)
            if m and cur:
                if cur["addr"] is None:
                    cur["addr"] = int(m.group(1), 16)
                if m.group(2) == "word" and re.match(r"[A-Za-z_.$]", m.group(3)):
                    cur["ptrs"] += 1
                    cur["targets"].append(re.split(r"[+-]", m.group(3))[0])
        labels = [x for x in labels if x["addr"] is not None]
        for x, nxt in zip(labels, labels[1:] + [None]):
            x["size"] = (nxt["addr"] if nxt else end) - x["addr"]
            out[x["name"]] = x
    return out


def absolute_syms(secs: dict, rev: str) -> dict:
    """config/undefined_syms*.txt: name -> {addr, region, size}; bss sizes run to the next symbol."""
    out = {}
    for f in ("undefined_syms_auto.txt", "undefined_syms.txt"):
        for m in re.finditer(r"^\s*([A-Za-z_$.][\w$.]*)\s*=\s*(0x[0-9A-Fa-f]+)\s*;", rev_text(rev, f"config/{f}"),
                             re.M):
            out.setdefault(m.group(1), {"addr": int(m.group(2), 16)})
    bounds = {s: (secs[s][0], sum(secs[s])) for s in (".sbss", ".bss")}
    for s, (lo, hi) in bounds.items():
        inside = sorted((v["addr"], k) for k, v in out.items() if lo <= v["addr"] < hi)
        for (a, k), nxt in zip(inside, inside[1:] + [(hi, None)]):
            out[k].update(region=s, size=nxt[0] - a)
    for v in out.values():
        a = v["addr"]
        if "region" in v:
            continue
        v["size"] = 0
        sec = next((n for n, (lo, sz) in secs.items() if n and lo <= a < lo + sz and lo >= 0x100000), None)
        v["region"] = ("EE / GS hardware register" if 0x10000000 <= a < 0x14000000 else
                       "scratchpad" if 0x70000000 <= a < 0x70004000 else
                       "uncached / accelerated mirror" if 0x20000000 <= a < 0x40000000 else
                       "VU micro memory address" if a < 0x4000 else "low address" if a < 0x100000 else
                       sec or "other address")
    return out


def include_asm_index(tree: Path) -> dict:
    """INCLUDE_ASM name -> unit (path under src/, no extension)."""
    out = {}
    for p in sorted((tree / "src").rglob("*")):
        if p.suffix not in (".c", ".cpp"):
            continue
        unit = str(p.relative_to(tree / "src").with_suffix(""))
        for m in re.finditer(r'INCLUDE_ASM\(\s*"[^"]+"\s*,\s*([^)\s]+)\s*\)', p.read_text(errors="replace")):
            out.setdefault(m.group(1), unit)
    return out


def asm_aliases(tree: Path) -> dict:
    """`name = target` equates inside __asm__ strings (src/ and include/): name -> target."""
    out = {}
    pat = re.compile(r'(?:\\n|")\s*([A-Za-z_$.][\w$.]*)\s*=\s*([A-Za-z_$.][\w$.]*)\s*(?=\\n|")')
    for p in sorted(tree.glob("src/**/*")) + sorted(tree.glob("include/**/*.h")):
        if p.suffix in (".c", ".cpp", ".h"):
            for m in pat.finditer(p.read_text(errors="replace")):
                out.setdefault(m.group(1), m.group(2))
    return out


def sdk_groups() -> dict:
    out = {}
    for line in (DATA / "sdk_calls.tsv").read_text().splitlines()[1:]:
        cat, callee = line.split("\t")[:2]
        out.setdefault(callee, cat)
    return out


def proto_classes(tree: Path) -> set:
    """Classes of the `*_classes.h` prototype headers: scaffolding whose placeholder virtuals make ee-gcc emit the
    retail virtual-base destructor code; they have no definitions of their own."""
    out = set()
    for h in (tree / "include").rglob("*_classes.h"):
        t = h.read_text(errors="replace")
        if "Prototype classes" in t:
            out.update(re.findall(r"^\s*(?:class|struct)\s+(\w+)", t, re.M))
            # the VB_*_BASE(addr, ...) macros declare cVbDtor<addr>
            out.update("cVbDtor" + a for a in re.findall(r"\bVB_\w*BASE0?\((\w+)", t))
    return out


def plat_names(tree: Path) -> set:
    return set(re.findall(r"\b(Plat\w+)\s*\(", (tree / "include/plat/eesystem.h").read_text()))


# ---- host side -------------------------------------------------------------------------------------------------

def link(objs, out: Path, name: str, libs: list) -> tuple:
    """-> (undefined symbols, duplicate symbols) as lld reports them; with no libs, -nostdlib."""
    r = sh(LINK + ([] if libs else ["-nostdlib"]) + [str(o) for o in objs] + libs + ["-o", str(out / f"{name}.elf")])
    (out / f"{name}.log").write_text(r.stderr)
    dup = re.findall(r"duplicate symbol: (\S+)", r.stderr)
    return sorted(set(re.findall(r"undefined symbol: (\S+)", r.stderr))), sorted(set(dup))


def nm_scan(objs):
    """symbol -> {obj: type} for definitions; symbol -> set(obj) for undefined references; sizes per definition."""
    r = sh(["nm", "-A", "-P"] + [str(o) for o in objs])
    defs, refs, sizes = collections.defaultdict(dict), collections.defaultdict(set), collections.defaultdict(set)
    for line in r.stdout.splitlines():
        m = re.match(r"(.*?\.o): (\S+) (\S)\s*(\S*)\s*(\S*)", line)
        if not m:
            continue
        obj, sym, t, _, size = m.groups()
        obj = Path(obj).name
        if t == "U":
            refs[sym].add(obj)
        elif t not in "rtbdNn?" and not sym.startswith(".L"):
            defs[sym][obj] = t
            sizes[sym].add(size)
    return defs, refs, sizes


def demangle(names) -> dict:
    if not names:
        return {}
    r = sh(["c++filt"], input="\n".join(names) + "\n")
    return dict(zip(names, r.stdout.splitlines()))


def split_sig(dm: str):
    """'a::b::f(int)' -> ('a::b', 'f'); 'f(int)' -> ('', 'f')."""
    depth, cut = 0, len(dm)
    for i, ch in enumerate(dm):
        if ch == "(" and depth == 0:
            cut = i
            break
        if ch in "<":
            depth += 1
        elif ch in ">":
            depth -= 1
    head = dm[:cut]
    parts = head.rsplit("::", 1)
    return (parts[0], parts[1]) if len(parts) == 2 else ("", head)


def retail_candidates(dm: str) -> tuple:
    """The retail names a demangled clang symbol may stand for: exact names and 2.95-mangled prefixes."""
    cls, fn = split_sig(dm)
    if not cls:
        return [fn], [fn + "__F"]
    parts = cls.split("::")
    short, joined = parts[-1], "_".join(parts)
    q = "".join(f"{len(x)}{x}" for x in parts)
    q = f"Q{len(parts)}{q}" if len(parts) > 1 else q     # 2.95's qualified name: Q2 6online 9ChatEvent
    if fn == "~" + short:
        return [f"_$_{q}", f"{joined}__{short}", f"{joined}_dtor"], []
    if fn == short:
        return [f"{joined}_{short}", f"__{q}"], [f"__{q}"]
    return [f"{joined}_{fn}"], [f"{joined}_{fn}__", f"{fn}__{q}"]


# ---- classification --------------------------------------------------------------------------------------------

class Ctx:
    pass


def reverse_index(c: Ctx) -> dict:
    """retail name -> the clang-mangled symbol the host defines for it (a definition without an asm label)."""
    host_z = sorted(s for s in c.defs if s.startswith("_Z"))
    rev = {}
    for s, dm in demangle(host_z).items():
        if re.match(r"(vtable|typeinfo|VTT|guard variable|construction vtable|(non-)?virtual thunk)", dm):
            continue
        exact, _ = retail_candidates(dm)
        for e in exact:
            rev.setdefault(e, s)
    return rev


def clang_name_for(c: Ctx, name: str):
    """The host's clang-mangled definition of a retail name, if any: exact (Class_method, _$_<n>Class), the base of a
    2.95-mangled free function (f__FPc -> f), or a 2.95-mangled member (m__<n>Class... -> Class_m)."""
    if name in c.rev:
        return c.rev[name]
    m = re.match(r"(\w+?)__F", name)
    if m and m.group(1) in c.rev:
        return c.rev[m.group(1)]
    m = re.match(r"(?:_\$_|__)(?:Q\d(?:\d+\w+?)*?)?(\d+)(\w+)", name)   # 2.95 ctor __<n>C..., dtor _$_<n>C
    if m and len(m.group(2)) >= int(m.group(1)):
        cls = m.group(2)[:int(m.group(1))]
        z = c.rev.get(f"{name[:3] if name.startswith('_$_') else '__'}{len(cls)}{cls}")
        if z:
            return z
    m = re.match(r"(\w+?)__(\d+)(\w+)", name)
    if m and len(m.group(3)) >= int(m.group(2)):
        cand = m.group(3)[:int(m.group(2))] + "_" + m.group(1)
        return c.rev.get(cand)
    return None


def unit_category(c: Ctx, name: str, unit: str) -> tuple:
    if name in c.noc and unit not in DROPPED:
        return "b", "no C (harness draft exists)"
    if unit in VU0_UNITS:
        return "e", unit
    if name == "__main":
        return "d", "__main: g++ ctor-list runner (host runs __CTOR_LIST__ itself)"
    if unit in RUNTIME_UNITS and c.sdk.get(name) not in ("kernel",) and not name.startswith("sce"):
        return "d", f"{RUNTIME_UNITS[unit]} (no host equivalent)"
    if unit in DROPPED:
        return "c", c.sdk.get(name) or sdk_prefix_group(name, unit)
    return None


def sdk_prefix_group(name: str, unit: str) -> str:
    for pat, g in ((r"sceUsbKb", "sdk-usbkb"), (r"sceGs|SetGsCrt", "sdk-graph"), (r"libdma_|sceDma", "sdk-dma"),
                   (r"Dnas|DNAS", "sdk-dnas"), (r"sceSif|Sif", "sdk-sif"), (r"sceCd", "sdk-cdvd"),
                   (r"^libkernl_|^i?[A-Z][a-z]\w*$", "kernel")):
        if re.search(pat, name):
            return g
    return f"sdk ({unit})"


def classify(c: Ctx, name: str) -> tuple:
    """-> (category letter, group, PS2 location, size, pointer words, binding note)"""
    if name in c.plat:
        return "f", "eesystem.h", "include/plat/eesystem.h", 0, 0, ""
    if name in c.by_libs:
        return "d", "host libs provide it", c.libexp.get(name, "host lib"), 0, 0, ""
    if name.startswith("_Z"):
        return classify_mangled(c, name)
    if name in c.noc and c.asm_idx.get(name) not in DROPPED:
        return "b", "no C (harness draft exists)", c.asm_idx.get(name, ""), 0, 0, ""
    if name in c.data:
        d = c.data[name]
        grp = ("retail vtable" if name.endswith("_vtbl") or name.startswith("_vt$") else
               "string" if name.startswith("str_") else "float literal" if d["sec"] == ".lit4" else "data")
        return "a", f"{d['sec']} {grp}", f"{d['sec']}@{d['addr']:08X}", d["size"], d["ptrs"], ""
    if name in c.absyms:
        v = c.absyms[name]
        if v["region"] in (".sbss", ".bss", ".data", ".rodata", ".sdata", ".lit4"):
            return "a", v["region"], f"{v['region']}@{v['addr']:08X}", v["size"], 0, ""
        if v["region"] == ".vutext":
            return "c", "VU1 microcode (.vutext)", f"abs@{v['addr']:08X}", 0, 0, ""
        return "c", f"hardware: {v['region']}", f"abs@{v['addr']:08X}", 0, 0, ""
    if name in c.alias and not (name in c.asm_idx and unit_category(c, name, c.asm_idx[name])):
        t = c.alias[name]
        z = t if t in c.defs else clang_name_for(c, t)
        return ("g", "PORT asm alias to a 2.95 name clang doesn't emit" if z else "asm alias, target not on host",
                c.asm_idx.get(name, ""), 0, 0, f"{t} -> {z or '?'}")
    if name in c.asm_idx:
        unit = c.asm_idx[name]
        uc = unit_category(c, name, unit)
        if uc:
            return uc[0], uc[1], unit, 0, 0, ""
        z = clang_name_for(c, name)
        if z:
            return "g", "retail name; host defines it only under clang's mangling", unit, 0, 0, z
        return "g", "asm-only in a compiled unit (no host C)", unit, 0, 0, ""
    if name in c.sdk:
        return "c", c.sdk[name], "", 0, 0, ""
    z = clang_name_for(c, name)
    if z:
        return "g", "retail name; host defines it only under clang's mangling", "", 0, 0, z
    if name == "_gp":
        return "c", "PS2 linker symbol ($gp base)", "", 0, 0, ""
    if name in c.symaddr:
        a = c.symaddr[name]
        sec = next((n for n, (lo, sz) in c.secs.items() if n and lo <= a < lo + sz and lo >= 0x100000), "?")
        if sec == ".vutext":
            return "c", "VU1 microcode (.vutext)", f"{sec}@{a:08X}", 0, 0, ""
        return "c", sdk_prefix_group(name, sec), f"{sec}@{a:08X}", 0, 0, ""
    base = name.split("__F")[0] if "__F" in name else None
    if base and base in c.defs:
        return "g", "retail-name variant: host defines the base name", base, 0, 0, ""
    return "g", "no PS2 definition found", "", 0, 0, ""


def classify_mangled(c: Ctx, name: str) -> tuple:
    if name not in c.dm:
        c.dm.update(demangle([name]))
    dm = c.dm.get(name, name)
    m = re.match(r"(vtable|typeinfo|typeinfo name|VTT) for (.*)", dm)
    if m:
        return "g", f"clang {m.group(1)}", m.group(2), 0, 0, "see vtables.tsv"
    m = re.match(r"(?:non-)?virtual thunk to (.*)", dm)
    target = m.group(1) if m else dm
    kind = "thunk" if m else "mangled call"
    cls = split_sig(target)[0].rsplit("::", 1)[-1]
    if cls in c.proto:
        return "g", f"{kind}: prototype class (matching scaffold)", target, 0, 0, dm
    exact, prefixes = retail_candidates(target)
    pref = [n for p in prefixes for n in c.prefix_index(p)]
    hits = ([n for n in exact + pref if n in c.defs] or [n for n in exact if n in c.asm_idx] or
            [n for n in pref if n in c.asm_idx])
    if not hits:
        return "g", f"{kind}: no retail function found", target, 0, 0, dm
    retail = hits[0]
    if retail in c.defs:
        return "g", f"{kind}: host defines the retail name (needs an asm label)", retail, 0, 0, dm
    unit = c.asm_idx.get(retail, "")
    uc = unit_category(c, retail, unit) if unit else None
    if uc:
        return uc[0], uc[1] + f" (via {kind})", f"{unit}:{retail}", 0, 0, dm
    z = clang_name_for(c, retail)
    if not z and retail in c.alias:
        z = clang_name_for(c, c.alias[retail])
        if z:
            return "g", f"{kind}: host defines it under another clang name (PORT asm alias)", retail, 0, 0, z
    if z:
        return "g", f"{kind}: host defines it under another clang name (signatures differ)", retail, 0, 0, z
    return "g", f"{kind}: retail asm-only in a compiled unit", f"{unit}:{retail}", 0, 0, dm


def g_bucket(group: str) -> str:
    if "prototype class" in group:
        return "prototype-class scaffolding"
    if group.startswith("clang "):
        return "clang vtable / typeinfo"
    if "no retail function" in group:
        return "declared virtual, no retail function"
    if re.search(r"host defines|asm alias", group):
        return "binding mismatch (the code is on the host under another name)"
    return "unexplained"


# ---- look-ahead: the VU0-blocked units -------------------------------------------------------------------------

def ir_symbols(tree: Path, unit: str, out: Path):
    """Compile a unit that fails only at code generation to LLVM IR: -> (strong defs, weak defs, declarations), or
    None if the front end fails too."""
    ll = out / (unit.replace("/", "_") + ".ll")
    r = sh(["clang", "-m32", "-malign-double", "-O0", "-S", "-emit-llvm", "-DSKIP_ASM", "-DHOST", "-Iinclude",
            "-isystem", "include/sdk/ee", "-w", "-fno-strict-aliasing", "-fwrapv", "-x", "c++", "-std=gnu++98",
            f"-I{Path(unit).parent}", unit, "-o", str(ll)], cwd=tree)
    if r.returncode:
        return None
    strong, weak, decl = set(), set(), set()
    name = r'@(?:"\\01)?"?([^\s"(]+)"?'
    for line in ll.read_text(errors="replace").splitlines():
        m = re.match(r"define\s+(.*?)" + name + r"\(", line)
        g = re.match(name + r"\s*=\s*(.*)", line)
        if m:
            (weak if re.search(r"linkonce|weak|available_externally", m.group(1)) else
             strong if "internal" not in m.group(1) and "private" not in m.group(1) else set()).add(m.group(2))
        elif line.startswith("declare"):
            d = re.search(name + r"\(", line)
            if d:
                decl.add(d.group(1))
        elif g:
            attrs = g.group(2)
            if attrs.startswith("external"):
                decl.add(g.group(1))
            elif not re.match(r"(internal|private)", attrs):
                (weak if re.match(r"(linkonce|weak|comdat)", attrs) else strong).add(g.group(1))
    return strong, weak, decl


# ---- vtables ---------------------------------------------------------------------------------------------------

KEYFN_PROBE = r'''
import json, sys
import clang.cindex as ci
tree, unit, classes = sys.argv[1], sys.argv[2], set(sys.argv[3].split(","))
lang = ["-x", "c++", "-std=gnu++98"] if unit.endswith(".cpp") else ["-x", "c", "-std=gnu89"]
args = lang + ["-m32", "-malign-double", "-DSKIP_ASM", "-DHOST", "-Iinclude", "-isystem", "include/sdk/ee", "-w",
               "-I" + unit.rsplit("/", 1)[0]]
import os; os.chdir(tree)
tu = ci.Index.create().parse(unit, args=args)
out = {}
def walk(cur):
    for ch in cur.get_children():
        if ch.kind in (ci.CursorKind.CLASS_DECL, ci.CursorKind.STRUCT_DECL) and ch.is_definition() \
                and ch.spelling in classes and ch.spelling not in out:
            virt = [m for m in ch.get_children() if m.kind in (ci.CursorKind.CXX_METHOD, ci.CursorKind.DESTRUCTOR)
                    and m.is_virtual_method()]
            key = None
            for m in virt:
                toks = [t.spelling for t in m.get_tokens()][:4]
                if m.is_pure_virtual_method() or m.is_definition() or "inline" in toks:
                    continue
                key = m
                break
            out[ch.spelling] = {"nvirt": len(virt), "key": key.displayname if key else None,
                                "sym": key.mangled_name if key else None,
                                "file": str(ch.location.file) if ch.location.file else ""}
        elif ch.kind in (ci.CursorKind.NAMESPACE, ci.CursorKind.UNEXPOSED_DECL, ci.CursorKind.LINKAGE_SPEC):
            walk(ch)
walk(tu.cursor)
print(json.dumps(out))
'''


def key_functions(c: Ctx, tree: Path, classes: dict) -> dict:
    """class -> {key, sym, file}: parse one referencing unit per class with libclang."""
    if not VENV_PY.exists():
        return {}
    by_unit = collections.defaultdict(set)
    for cls, objs in classes.items():
        for o in sorted(objs):
            unit = c.obj_unit.get(o)
            if unit:
                by_unit[unit].add(cls)
                break
    out = {}
    for unit, clss in sorted(by_unit.items()):
        short = {cl.rsplit("::", 1)[-1]: cl for cl in clss}
        r = sh([str(VENV_PY), "-I", "-c", KEYFN_PROBE, str(tree), unit, ",".join(sorted(short))])
        try:
            out.update({short[k]: v for k, v in json.loads(r.stdout.strip().splitlines()[-1]).items()})
        except (IndexError, json.JSONDecodeError):
            pass
    return out


def main():
    ap = argparse.ArgumentParser(description=__doc__.split("\n\n")[0])
    ap.add_argument("--rev", default="HEAD", help="a fork revision, or WORKTREE for the working tree")
    ap.add_argument("--out", type=Path, required=True, help="scratch directory")
    ap.add_argument("--jobs", type=int, default=8)
    ap.add_argument("--no-compile", action="store_true", help="reuse OUT/hc from an earlier run")
    ap.add_argument("--no-keyfn", action="store_true", help="skip the libclang key-function pass")
    ap.add_argument("--extra-obj", type=Path, action="append", default=[],
                    help="extra object(s) to link in, e.g. gen_hostdata's hostdata.o")
    a = ap.parse_args()
    out = a.out.resolve()
    out.mkdir(parents=True, exist_ok=True)
    hc = out / "hc"
    if not a.no_compile:
        src = ["--worktree"] if a.rev == "WORKTREE" else ["--rev", a.rev]
        r = subprocess.run([sys.executable, str(HERE / "host_compile.py"), *src, "--out", str(hc),
                            "--jobs", str(a.jobs)], capture_output=True, text=True)
        print(r.stdout.splitlines()[0] if r.stdout else r.stderr[-400:])
    tree = SSX3 if a.rev == "WORKTREE" else hc / "tree"   # --rev WORKTREE: the fork's working tree
    objs = sorted((hc / "obj").glob("*.o")) + [p.resolve() for p in a.extra_obj]
    failing = [ln.split("\t")[0] for ln in (hc / "failing.txt").read_text().splitlines()]

    c = Ctx()
    und, dups = link(objs, out, "raw", [])
    und_libs, _ = link(objs, out, "libs", ["-lstdc++", "-lm"])
    c.by_libs = set(und) - set(und_libs)
    c.defs, refs, sizes = nm_scan(objs)
    srcs = {str(p.relative_to(tree)).replace("/", "_"): str(p.relative_to(tree))
            for p in (tree / "src").rglob("*") if p.suffix in (".c", ".cpp")}
    c.obj_unit = {o.name: srcs.get(o.name[:-2]) for o in objs}
    c.libexp = {}
    for lib in ("libc.so.6", "libm.so.6", "libstdc++.so.6", "libgcc_s.so.1"):
        p = Path("/usr/lib32") / lib
        if p.exists():
            for ln in sh(["nm", "-D", "--defined-only", str(p)]).stdout.splitlines():
                c.libexp.setdefault(ln.split()[-1].split("@")[0], lib)
    for name in c.by_libs:
        c.libexp.setdefault(name, "libgcc.a")
    secs = c.secs = elf_sections(SSX3 / "disc/SLUS_207.72")
    c.symaddr = {m.group(1): int(m.group(2), 16) for m in re.finditer(
        r"^([A-Za-z_$.][\w$.]*)\s*=\s*(0x[0-9A-Fa-f]+)", rev_text(a.rev, "config/symbol_addrs.txt"), re.M)}
    c.data = data_labels(secs)
    c.absyms = absolute_syms(secs, a.rev)
    c.asm_idx = include_asm_index(tree)
    c.sdk = sdk_groups()
    c.plat = plat_names(tree)
    c.proto = proto_classes(tree)
    c.alias = asm_aliases(tree)
    c.noc = {ln.split("\t")[0] for ln in (DATA / "no_c_functions.tsv").read_text().splitlines()[1:]}
    pool = sorted(set(c.asm_idx) | set(c.defs))

    def prefix_index(p: str) -> list:
        i = bisect.bisect_left(pool, p)
        return [n for n in pool[i:i + 50] if n.startswith(p)] if p else []
    c.prefix_index = prefix_index
    c.dm = demangle([n for n in und if n.startswith("_Z")])
    c.rev = reverse_index(c)

    rows = []
    for name in und:
        cat, grp, loc, size, ptrs, note = classify(c, name)
        rows.append((cat, grp, name, loc, size, ptrs, len(refs.get(name, ())), note))
    rows.sort()
    with open(out / "undefined.tsv", "w") as f:
        f.write("cat\tgroup\tsymbol\tps2_location\tbytes\tptr_words\tref_objs\tdemangled\n")
        for r in rows:
            f.write("\t".join(map(str, r)) + "\n")

    # multiply defined: strong in 2+ objects (a link error), strong + weak (the strong one wins silently), and
    # weak in 2+ (vague linkage: inline functions, vtables, typeinfo; fine unless their sizes differ)
    multi = []
    for sym, d in c.defs.items():
        if len(d) < 2:
            continue
        strong = [o for o, t in d.items() if t in "TDBRC"]
        kind = "strong x2+" if len(strong) > 1 else "strong + weak" if strong else "weak only"
        what = ("vtable" if sym.startswith("_ZTV") else "typeinfo" if sym.startswith(("_ZTI", "_ZTS")) else
                "guard variable" if sym.startswith("_ZGV") else "mangled inline / template" if sym.startswith("_Z")
                else "clang EH helper" if sym.startswith(("DW.ref.", "__clang_"))
                else "retail-named (asm label) inline")
        multi.append((kind, what, sym, len(d), "sizes differ" if len(sizes[sym]) > 1 else "", ",".join(sorted(d))))
    multi.sort()
    with open(out / "multidef.tsv", "w") as f:
        f.write("kind\twhat\tsymbol\tobjs\tnote\tobjects\n")
        for r in multi:
            f.write("\t".join(map(str, r)) + "\n")

    # vtables / typeinfo the link is missing: the class's key function
    vt = {}
    for cat, grp, name, loc, *_ in rows:
        if grp.startswith("clang "):
            vt.setdefault(loc, set()).update(refs.get(name, ()))
    keys = {} if a.no_keyfn else key_functions(c, tree, vt)
    with open(out / "vtables.tsv", "w") as f:
        f.write("class\tmissing\tkey_function\tkey_symbol\tkey_status\tdeclared_in\n")
        for cls in sorted(vt):
            miss = ",".join(sorted(r[1].split()[1] for r in rows if r[1].startswith("clang ") and r[3] == cls))
            k = keys.get(cls, {})
            sym = (k.get("sym") or "").lstrip("\x01")
            status = ""
            if sym:
                cat, grp, loc, *_ = classify(c, sym) if sym not in c.defs else ("", "defined on host", "")
                status = (f"{cat}: {grp} {loc}".strip() if sym not in c.defs else
                          "symbol defined on host, but not as this member (no vtable emitted)")
            elif k:
                status = "no key function found (all virtuals inline or pure?)"
            f.write(f"{cls}\t{miss}\t{k.get('key') or ''}\t{sym}\t{status}\t"
                    f"{str(k.get('file', '')).replace(str(tree) + '/', '')}\n")

    # the data's own relocations: from the labels the link needs, follow .word pointers through other data labels;
    # every other target must exist on the host too once gen_hostdata emits these labels
    def closure_of(need):
        todo, closure, ext = list(need), set(need), collections.Counter()
        while todo:
            for t in c.data[todo.pop()]["targets"]:
                if t in c.data:
                    if t not in closure:
                        closure.add(t)
                        todo.append(t)
                elif t not in c.defs:
                    ext[t] += 1
        return closure, ext

    need = {r[2] for r in rows if r[0] == "a" and r[2] in c.data}
    closure, ext = closure_of(need)
    # under vtable option (a) the host emits none of g++ 2.95's vtables, typeinfo nodes or EH frame table
    is_vt = lambda n: n.endswith("_vtbl") or n.startswith(("_vt$", "__ti")) or n == "crt_ehFrameTable"  # noqa: E731
    novt_closure, novt_ext = closure_of({n for n in need if not is_vt(n)})
    ext_rows = [(classify(c, t), t) for t in sorted(ext)]
    with open(out / "data_closure.tsv", "w") as f:
        f.write("cat\tgroup\ttarget\tps2_location\tptr_words\n")
        for (cat, grp, loc, *_), t in ext_rows:
            f.write(f"{cat}\t{grp}\t{t}\t{loc}\t{ext[t]}\n")

    # look-ahead: what the VU0-blocked units would add once their microprograms are ported
    ahead = {}
    irdir = out / "ir"
    irdir.mkdir(exist_ok=True)
    for u in failing:
        unit = u[len("src/"):].rsplit(".", 1)[0]
        if unit in VU0_UNITS:
            ahead[unit] = ir_symbols(tree, u, irdir)
    strong_host = {sym for sym, d in c.defs.items() if any(t in "TDBRC" for t in d.values())}
    ir_def = set().union(*[x[0] | x[1] for x in ahead.values() if x])

    # summary
    print(f"link of {len(objs)} objects ({len(failing)} units not compiled): {len(und)} undefined, "
          f"{len(dups)} duplicate (lld); host libs resolve {len(c.by_libs)}")
    eq_only = sorted(s for s in refs if s not in c.defs and s not in set(und))
    print(f"  plus {len(eq_only)} names only an asm equate mentions (not needed)")
    tally = collections.Counter(r[0] for r in rows)
    for k in "abcdefg":
        sub = collections.Counter(r[1] for r in rows if r[0] == k)
        extra = ""
        if k == "a":
            extra = (f", {sum(r[4] for r in rows if r[0] == 'a'):,} bytes, "
                     f"{sum(1 for r in rows if r[0] == 'a' and r[5])} with pointers "
                     f"({sum(r[5] for r in rows if r[0] == 'a'):,} pointer words)")
        if k == "a":
            vt_objs = {o for r in rows if r[0] == "a" and "retail vtable" in r[1] for o in refs.get(r[2], ())}
            extra += f"; retail vtables are referenced by {len(vt_objs)} objects"
        print(f"  ({k}) {tally[k]:5} {CATS[k]}{extra}")
        for g, n in sub.most_common():
            b = sum(r[4] for r in rows if r[0] == k and r[1] == g)
            print(f"        {n:5} {g}" + (f" ({b:,} bytes, {sum(r[5] for r in rows if r[0] == k and r[1] == g):,} "
                                          f"pointer words)" if k == "a" else ""))
    extra_labels = closure - need
    print(f"data closure: the {len(need)} data labels reach {len(extra_labels)} more "
          f"({sum(c.data[x]['size'] for x in extra_labels):,} bytes) and {len(ext)} symbols the host lacks:",
          ", ".join(f"({k}) {n}" for k, n in sorted(collections.Counter(e[0][0] for e in ext_rows).items())))
    print(f"  without 2.95 vtables, typeinfo and crt_ehFrameTable (option (a)): "
          f"{len(novt_closure - need)} more labels, {len(novt_ext)} symbols the host lacks:",
          ", ".join(f"({k}) {n}" for k, n in sorted(collections.Counter(classify(c, t)[0] for t in novt_ext).items())))
    for unit, x in sorted(ahead.items()):
        if not x:
            print(f"  look-ahead {unit}: the front end fails too (no IR)")
            continue
        st, wk, dc = x
        new_und = {d for d in dc if d not in c.defs and d not in ir_def and d not in set(und)}
        print(f"  look-ahead {unit}: defines {len(st)} (+{len(wk)} weak), {len(st & strong_host)} also defined by the "
              f"host link; resolves {len(st & set(und))} undefined; needs {len(new_und)} new names")
    buckets = collections.Counter(g_bucket(r[1]) for r in rows if r[0] == "g")
    print("  (g) by cause:", "; ".join(f"{n} {b}" for b, n in buckets.most_common()))
    mk = collections.Counter((r[0], r[1]) for r in multi)
    print("multiply defined:", "; ".join(f"{n} {k} ({w})" for (k, w), n in mk.most_common()))
    print(f"vtables / typeinfo missing for {len(vt)} classes; tables in {out}")


if __name__ == "__main__":
    main()
