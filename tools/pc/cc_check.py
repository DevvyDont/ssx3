#!/usr/bin/env python3
"""cc_check: calling-convention mismatches of the Windows host (PLATFORM.md risk 7), from the win32 build's LLVM IR.

    python3 tools/pc/cc_check.py --out OUT [--host-dir HDIR] [--pc-dir PDIR] [--tsv FILE] [-v] [--count]

OUT is a `host_build.py --target win32` output directory: its OUT/win/ll/*.fix.ll are the game units exactly as the
Windows image is built from them (asm labels merged into plain names by host_win32.ir_fix). The host/ tree (HDIR,
default the fork's host/, but host/drafts: spliced into the game units) and the pc/ tree (PDIR, default the fork's
pc/) are compiled to IR once more here, with the same flags, for their definitions and calls.

Background: on i686 Windows (MinGW and MSVC alike) a non-variadic C++ member function is __thiscall: `this` in ecx,
and the callee pops its stack arguments. Every other function is cdecl (all arguments on the stack, the caller pops).
The Linux i386 host passes `this` on the stack like any argument, so a free function bound to a member's symbol (an
`extern "C" f(cX* self, ...)` declaration with the member's asm label, or the reverse) works there and breaks here:
the callee reads `this` from ecx (garbage) or from the stack (shifted), and the stack pointer drifts by the popped
bytes. clang records the convention on every IR definition and call (`x86_thiscallcc`), so the check is exact for
what the image does, across units:
  CALL-MEMBER   a cdecl direct call to a function defined __thiscall (a free-function binding of a member)
  CALL-FREE     a __thiscall direct call (a member call) to a function defined cdecl (a free definition of a member)
  VTABLE        a vtable slot (clang's `_ZTV` tables) holding a function not defined __thiscall: a virtual call
                passes `this` in ecx
  MEMPTR        a member-function pointer constant to a function not defined __thiscall
  FNPTR         the address of a __thiscall function used as a plain value (a table, a callback argument, a store):
                fatal if it is called through a cdecl pointer type (not visible in IR: listed for review)
  DECL          one symbol declared with both conventions where no unit defines it (both sides cannot be right)
  EXTERN-MEMBER a __thiscall call to a member defined outside the game and host/ IR (libc++, a COM-style library):
                fatal when the build gives the members cdecl (host_build --win32-members cdecl, the default), since
                the library keeps __thiscall; harmless with --win32-members thiscall
The first four (and DECL) are fatal for --win32-members thiscall; EXTERN-MEMBER for cdecl. Functions defined in no
unit (libc, stubs, asm-only) are not checked.
Output: one line per class (sites, symbols, units), `cc: N fatal`; -v lists the sites; --tsv FILE writes them all
(class, site file:line, caller, symbol, call cc, definition cc, defining unit); --count prints the six counts only.
"""
import argparse
import collections
import re
import subprocess
import sys
from concurrent.futures import ProcessPoolExecutor
from pathlib import Path

sys.path.insert(0, str(Path(__file__).absolute().parent))
from paths import FORK  # noqa: E402  (tools/pc/paths.py)
import host_win32 as hw  # noqa: E402
import retail_names as rn  # noqa: E402

NAME = r'(?:"(?:[^"\\]|\\.)*"|[-a-zA-Z$._][-a-zA-Z$._0-9]*)'
DEF = re.compile(r'define\b([^@]*)@(' + NAME + r')\((.*)$')
DECL = re.compile(r'declare\b([^@]*)@(' + NAME + r')\((.*)$')
CALL = re.compile(r'\b(call|invoke)\b([^@%]*?)@(' + NAME + r')\(')
TOK = re.compile(r'@(' + NAME + r')')
CCS = ("x86_thiscallcc", "x86_stdcallcc", "x86_fastcallcc", "x86_vectorcallcc", "x86_regcallcc")
DBG = re.compile(r'!dbg !(\d+)')
MD = re.compile(r'^!(\d+) = (?:distinct )?!(DILocation|DISubprogram|DILexicalBlock|DILexicalBlockFile|DIFile)\((.*)\)$')
CLASSES = ("CALL-MEMBER", "CALL-FREE", "VTABLE", "MEMPTR", "FNPTR", "DECL", "EXTERN-MEMBER")
FATAL = {"CALL-MEMBER", "CALL-FREE", "VTABLE", "MEMPTR", "DECL"}


def unq(t: str) -> str:
    return hw._unq(t) if t.startswith('"') else t


def cc_of(head: str) -> str:
    return next((c for c in CCS if c in head.split()), "ccc")


def scan(path: str):
    """One IR module -> (definitions {sym: (cc, variadic)}, declarations {sym: cc}, calls [(sym, cc, caller, dbg)],
    value uses [(sym, context kind, context name, dbg)], metadata {id: (kind, fields)})."""
    defs, decls, calls, uses, md = {}, {}, [], [], {}
    cur = None
    for ln in open(path, encoding="utf-8", errors="replace"):
        if ln.startswith("!"):
            m = MD.match(ln.rstrip("\n"))
            if m:
                md[int(m.group(1))] = (m.group(2), m.group(3))
            continue
        if ln.startswith("define "):
            m = DEF.match(ln)
            sym = unq(m.group(2))
            defs[sym] = (cc_of(m.group(1)), "...)" in m.group(3))
            cur = sym
            continue
        if ln.startswith("}"):
            cur = None
            continue
        if ln.startswith("declare "):
            m = DECL.match(ln)
            if m:
                decls.setdefault(unq(m.group(2)), cc_of(m.group(1)))
            continue
        if "@" not in ln:
            continue
        d = DBG.search(ln)
        dbg = int(d.group(1)) if d else None
        callee = None
        if cur:
            m = CALL.search(ln)
            if m:
                callee = (m.start(3), m.group(3))
                calls.append((unq(m.group(3)), cc_of(m.group(2)), cur, dbg))
        if ln.startswith("@"):
            g = re.match(r'@(' + NAME + r') = (.*)$', ln)
            al = re.search(r'\balias .*, ptr @(' + NAME + r')\s*$', ln) if g else None
            if al:              # D1 = D2, C1 = C2 ...: the alias takes its target's convention
                defs.setdefault(unq(g.group(1)), ("alias", unq(al.group(1))))
                continue
            ctx_name = unq(g.group(1)) if g else "?"
            kind = "vtable" if ctx_name.startswith("_ZTV") else "global"
            body = g.group(2) if g else ln
            for t in TOK.finditer(body):
                s = unq(t.group(1))
                pre = body[max(0, t.start() - 40):t.start()]
                uses.append((s, "memptr" if re.search(r"ptrtoint \(ptr\s*$", pre) and "{ i32" in body else kind,
                             ctx_name, None))
        elif cur:
            for t in TOK.finditer(ln):
                if callee and t.start(1) == callee[0]:
                    continue
                s = unq(t.group(1))
                pre = ln[max(0, t.start() - 40):t.start()]
                uses.append((s, "memptr" if re.search(r"ptrtoint \(ptr\s*$", pre) else "code", cur, dbg))
    return path, defs, decls, calls, uses, md


def where(md: dict, dbg) -> str:
    """A DILocation id -> 'file:line'."""
    if dbg is None or dbg not in md:
        return "?"
    kind, f = md[dbg]
    line = re.search(r"\bline: (\d+)", f)
    scope = re.search(r"\bscope: !(\d+)", f)
    file = None
    seen = 0
    s = int(scope.group(1)) if scope else None
    while s is not None and s in md and seen < 64:
        k, sf = md[s]
        fm = re.search(r"\bfile: !(\d+)", sf)
        if fm:
            file = int(fm.group(1))
            break
        sm = re.search(r"\bscope: !(\d+)", sf)
        s = int(sm.group(1)) if sm else None
        seen += 1
    fname = "?"
    if file in md:
        fm = re.search(r'filename: "([^"]*)"', md[file][1])
        fname = fm.group(1) if fm else "?"
    return f"{fname}:{line.group(1) if line else '?'}"


def host_ir(out: Path, host: Path, tree: Path, pc: Path | None = None) -> list:
    """host/ (not host/drafts) and pc/ compiled to IR as host_build's win32_host compiles them -> the .ll files."""
    hdir = out / "win/hostll"
    hdir.mkdir(parents=True, exist_ok=True)
    res = []
    srcs = [(Path("host") / p.relative_to(host), p) for p in sorted(host.rglob("*"))
            if p.suffix in (".c", ".cpp") and p.relative_to(host).parts[0] not in ("drafts", "dlss")]
    if pc and pc.is_dir():
        srcs += [(Path("pc") / p.relative_to(pc), p) for p in sorted(pc.rglob("*")) if p.suffix in (".c", ".cpp")]
    for rel, src in srcs:
        ll = hdir / (str(rel).replace("/", "_") + ".ll")
        lang = ["-x", "c", "-std=gnu11"] if src.suffix == ".c" else ["-x", "c++", "-std=gnu++98"]
        r = subprocess.run([hw.CC] + hw.HOST_FLAGS + lang + ["-S", "-emit-llvm", f"-I{tree / 'include'}",
                                                              f"-I{src.parent}", str(src), "-o", str(ll)],
                           capture_output=True, text=True)
        if r.returncode:
            sys.exit(f"{src}: {r.stderr[-400:]}")
        if src.suffix == ".cpp":    # as host_build's win32_host: the game's asm-label names get their plain IR names
            ll.write_text(hw.ir_fix(rn.ir(ll.read_text()), {}, set(), host=True)[0])
        res.append(ll)
    return res


def main():
    ap = argparse.ArgumentParser(description=__doc__.split("\n\n")[0])
    ap.add_argument("--out", type=Path, required=True, help="a host_build.py --target win32 output directory")
    ap.add_argument("--host-dir", type=Path, default=FORK / "host")
    ap.add_argument("--pc-dir", type=Path, default=FORK / "pc")
    ap.add_argument("--tsv", type=Path)
    ap.add_argument("-v", action="store_true")
    ap.add_argument("--count", action="store_true", help="print the seven counts only")
    ap.add_argument("--members", choices=("cdecl", "thiscall"), default="cdecl",
                    help="the build's member convention (host_build --win32-members): which classes are fatal")
    ap.add_argument("--jobs", type=int, default=16)
    a = ap.parse_args()
    game = sorted((a.out / "win/ll").glob("*.fix.ll"))
    if not game:
        sys.exit(f"{a.out}/win/ll: no IR (run host_build.py --target win32 --out {a.out})")
    files = [str(p) for p in game + host_ir(a.out, a.host_dir.resolve(), a.out / "hc/tree", a.pc_dir.resolve())]
    with ProcessPoolExecutor(a.jobs) as ex:
        mods = list(ex.map(scan, files, chunksize=4))
    defs, decls, aliases = {}, collections.defaultdict(dict), {}
    for path, d, dc, _, _, _ in mods:
        unit = Path(path).name.replace(".fix.ll", "").replace(".ll", "")
        for s, v in d.items():
            if v[0] == "alias":
                aliases.setdefault(s, (v[1], unit))
            else:
                defs.setdefault(s, (v[0], v[1], unit))
    for s, (t, unit) in aliases.items():
        if s not in defs and t in defs:
            defs[s] = (defs[t][0], defs[t][1], unit)
        for s, c in dc.items():
            decls[s][unit] = c
    rows = []
    for path, _, _, calls, uses, md in mods:
        unit = Path(path).name.replace(".fix.ll", "").replace(".ll", "")
        for s, cc, caller, dbg in calls:
            if s not in defs and cc == "x86_thiscallcc":
                rows.append(("EXTERN-MEMBER", where(md, dbg), caller, s, cc, "-", "-"))
            if s not in defs or s.startswith("llvm."):
                continue
            dcc, var, du = defs[s]
            if cc != dcc:
                cls = "CALL-MEMBER" if dcc == "x86_thiscallcc" else "CALL-FREE" if cc == "x86_thiscallcc" else \
                    "CALL-MEMBER"
                rows.append((cls, where(md, dbg), caller, s, cc, dcc, du))
        for s, kind, ctx, dbg in uses:
            if s not in defs:
                continue
            dcc, var, du = defs[s]
            if kind == "vtable":
                if dcc != "x86_thiscallcc" and not var and s != "__cxa_pure_virtual" and not s.startswith("_ZTI"):
                    rows.append(("VTABLE", unit, ctx, s, "x86_thiscallcc", dcc, du))
            elif kind == "memptr":
                if dcc != "x86_thiscallcc" and not var:
                    rows.append(("MEMPTR", where(md, dbg) if dbg else unit, ctx, s, "x86_thiscallcc", dcc, du))
            elif dcc == "x86_thiscallcc":
                rows.append(("FNPTR", where(md, dbg) if dbg else unit, ctx, s, "value", dcc, du))
    for s, by in sorted(decls.items()):
        if s not in defs and len(set(by.values())) > 1:
            rows.append(("DECL", ",".join(sorted(by)), "-", s, "/".join(sorted(set(by.values()))), "-", "-"))
    rows = sorted(set(rows), key=lambda r: (CLASSES.index(r[0]), r[1], r[3]))
    by = collections.defaultdict(list)
    for r in rows:
        by[r[0]].append(r)
    if a.count:
        print(" ".join(str(len(by[c])) for c in CLASSES))
        return
    if a.tsv:
        with open(a.tsv, "w") as f:
            f.write("class\tsite\tcaller\tsymbol\tcall_cc\tdef_cc\tdef_unit\n")
            for r in rows:
                f.write("\t".join(r) + "\n")
    for c in CLASSES:
        rs = by[c]
        units = {r[1].split(":")[0] for r in rs}
        print(f"  {c:13} {len(rs):5} sites, {len({r[3] for r in rs}):4} symbols, {len(units):4} files"
              + ("" if c in FATAL or c == "EXTERN-MEMBER" else " (review)"))
        if a.v:
            for r in rs:
                print(f"    {r[1]}  {r[2]} -> {r[3]}  ({r[4]} vs {r[5]}, defined in {r[6]})")
    fatal = {"EXTERN-MEMBER"} if a.members == "cdecl" else FATAL
    nf = sum(len(by[c]) for c in fatal)
    print(f"cc (--members {a.members}): {nf} fatal ({', '.join(f'{c} {len(by[c])}' for c in CLASSES if c in fatal)});"
          f" bindings to unify for thiscall: {sum(len(by[c]) for c in FATAL)}")
    sys.exit(1 if nf else 0)


if __name__ == "__main__":
    main()
