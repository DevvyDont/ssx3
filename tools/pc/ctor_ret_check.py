#!/usr/bin/env python3
"""ctor_ret_check: host calls that reach a member constructor (or destructor) through a free declaration.

    tools/.venv-clang/bin/python tools/pc/ctor_ret_check.py [--root DIR] [--files F ...] [--subst REL=PATH ...]
                                                                [--count] [--quiet] [--jobs N]

(re-executes itself under tools/.venv-clang when libclang is missing). Read-only on the fork.

The bug class (docs/port/VTABLES_HOST.md, "ctor_ret_check"): many constructors are members with an asm label naming
the retail symbol, `cList() __asm__("cList_cList");`, while other units still call that symbol by a C name,
`extern "C" void* cList_cList(void* self);`, often using its result (`p = cX_cX(mem, ..)`, `return cX_cX(..)`).
Under g++ 2.95 (old ABI) a constructor returns `this` in $2, so that works on the PS2. Under clang (Itanium ABI) a
constructor returns void: the i386 caller reads whatever eax holds (MSVC's thiscall breaks it further).

Every src/ and host/ unit the host links (host_build.DROPPED left out) is parsed with libclang with the host flags
(tools/pc/host_compile.py: i386, -DSKIP_ASM -DHOST), so `#if RETAIL_VTABLES` / `#if EE_INLINE_ASM` code is not
seen: only what clang compiles. Collected per unit:
  - each constructor / destructor declaration or definition and its symbol (asm label, else clang's mangled name);
  - each free-function definition (a possible by-name wrapper) and its symbol;
  - each call of a free function (C, extern "C" or C++; not a member), its host symbol, and whether its result is
    used: anything but a discarded expression statement (`f(..);`, `(void)f(..);`, a comma's left side, a for's
    init / increment) counts as used.
A call is a site when its host symbol is a constructor's / destructor's symbol (the call binds to the member), or
when its retail name is a constructor's label (the label itself, or `<name>__F..` for an unlabelled C++ declaration
named <name>, the g++ 2.95 free-function mangling) while the host symbol differs. Kinds:
  ARGS       binds to the member, and the declaration's parameters don't line up with it: `this` first, then the
             constructor's parameters (a destructor: `this`, optionally g++ 2.95's int flags), by count and rough
             kind (ptr / int / float / struct); unprototyped and variadic calls use the argument types
  USED       binds to the member and the result is used (garbage on the host)
  DISCARDED  binds to the member, result discarded (works, but stays a by-name call of a member)
  WRAPPED    a src/ or host/ unit defines the call's host symbol as a free function (a by-name wrapper such as vh1b's
             `return new (p) cX;`): the call binds there; not counted
  UNBOUND    retail binds it to the member, but the host symbol (clang's mangling of the C++ declaration) is defined
             nowhere: the host link leaves it undefined (host_link / gen_stubs); not counted
One line per site, then `ctor_ret: N used, N args, N discarded (N sites, N units, N wrapped, N unbound)`, where the
first three count the sites that bind to the member and `units` the files holding them. Exit 1 when used + args > 0.

Options:
  --root DIR       read the sources from DIR (a scratch worktree of the fork, same layout); default the fork
  --files F ...    report only sites in these files (paths relative to the root); all units are still parsed
  --subst REL=PATH parse unit REL with PATH's text (planted test cases); repeatable
  --count          print only `used args discarded` (three numbers, for a baseline) and exit 0
  --quiet          print only the summary line
Limits: see docs/port/VTABLES_HOST.md, "ctor_ret_check".
"""
import argparse
import collections
import ctypes
import os
import re
import subprocess
import sys
from concurrent.futures import ProcessPoolExecutor
from pathlib import Path

sys.path.insert(0, str(Path(__file__).absolute().parent))
from paths import CLANG_HINT, CLANG_PY, FORK  # noqa: E402  (tools/pc/paths.py)
import retail_names  # noqa: E402


def cli():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter,
                                 usage=argparse.SUPPRESS)
    ap.add_argument("--root", type=Path, default=FORK)
    ap.add_argument("--files", nargs="*")
    ap.add_argument("--subst", action="append", default=[])
    ap.add_argument("--count", action="store_true")
    ap.add_argument("--quiet", action="store_true")
    ap.add_argument("--jobs", type=int, default=min(16, os.cpu_count() or 4))
    return ap.parse_args()


if __name__ == "__main__":
    ARGS = cli()   # --help exits here, before libclang is needed
try:
    import clang.cindex as ci
except ImportError:
    venv = CLANG_PY
    if venv.exists() and Path(sys.executable) != venv:
        os.execv(str(venv), [str(venv), __file__, *sys.argv[1:]])
    sys.exit(CLANG_HINT)
import host_build  # noqa: E402  (DROPPED: the units the host link leaves out)
import host_compile  # noqa: E402  (FLAGS: the host compile flags)

sys.setrecursionlimit(20000)
K = ci.CursorKind
T = ci.TypeKind
HOST_FLAGS = [f for f in host_compile.FLAGS if f != "-c"] + ["-fno-spell-checking"]


def resource_dir():
    """The system clang's builtin headers (stdarg.h, stddef.h): the libclang wheel ships none."""
    try:
        d = subprocess.run(["clang", "-print-resource-dir"], capture_output=True, text=True).stdout.strip()
    except OSError:
        return []
    return ["-resource-dir", d] if d and (Path(d) / "include/stdarg.h").exists() else []


HOST_FLAGS += resource_dir()
THRU = {K.PAREN_EXPR, K.UNEXPOSED_EXPR, K.CSTYLE_CAST_EXPR, K.CXX_STATIC_CAST_EXPR, K.CXX_REINTERPRET_CAST_EXPR,
        K.CXX_CONST_CAST_EXPR, K.CXX_FUNCTIONAL_CAST_EXPR}
LAST_IS_STMT = {K.WHILE_STMT, K.SWITCH_STMT, K.CASE_STMT, K.DEFAULT_STMT, K.LABEL_STMT}
COMMA = 33  # CXBinaryOperator_Comma (clang-c/Index.h, LLVM 17+)
PTR = {T.POINTER, T.LVALUEREFERENCE, T.RVALUEREFERENCE, T.MEMBERPOINTER, T.CONSTANTARRAY, T.INCOMPLETEARRAY,
       T.VARIABLEARRAY, T.FUNCTIONPROTO, T.FUNCTIONNOPROTO, T.NULLPTR}
INT = {T.BOOL, T.CHAR_U, T.UCHAR, T.CHAR16, T.CHAR32, T.USHORT, T.UINT, T.ULONG, T.ULONGLONG, T.UINT128, T.CHAR_S,
       T.SCHAR, T.WCHAR, T.SHORT, T.INT, T.LONG, T.LONGLONG, T.INT128, T.ENUM}
FLT = {T.FLOAT, T.DOUBLE, T.LONGDOUBLE, T.HALF, T.FLOAT128}


def dialect(text: str) -> str:
    """g++'s `<?` / `>?` and named return values blanked at the same length (tools/pc/vslot_check.py's dialect)."""
    text = text.replace("<?", "< ").replace(">?", "> ")
    return re.sub(r"(\)\s*)(return\s+\w+)(\s*\{)", lambda m: m.group(1) + " " * len(m.group(2)) + m.group(3), text)


def units(root: Path):
    out = []
    for top in ("src", "host", "pc"):     # not host/drafts: spliced into their units by the host build
        for p in sorted((root / top).rglob("*")):
            rel = str(p.relative_to(root))
            if rel.startswith("host/drafts/"):
                continue
            if p.suffix in (".c", ".cpp") and not (top == "src" and rel[4:].rsplit(".", 1)[0] in host_build.DROPPED):
                out.append(rel)
    return out


# --- per-unit scan (worker process) -------------------------------------------------------------------------------

_W = {}


def kind_of(t):
    t = t.get_canonical()
    if t.kind in PTR:
        return "ptr"
    if t.kind in INT:
        return "int"
    if t.kind in FLT:
        return "float"
    if t.kind == T.RECORD:
        return "struct"
    return t.spelling or t.kind.spelling


def has_label(c):
    for x in (c, c.canonical):
        if any(a.kind == K.ASM_LABEL_ATTR for a in x.get_children()):
            return True
    return False


def symbol(c):
    """The retail link name: the asm label, else clang's name with a game member's put as g++ 2.95 has it."""
    return retail_names.link_name(c)


def qual(c):
    parts, p = [], c.semantic_parent
    while p is not None and p.kind not in (K.TRANSLATION_UNIT,) and p.spelling:
        parts.append(p.spelling)
        p = p.semantic_parent
    return "::".join(reversed(parts))


class Scan:
    def __init__(self, root: Path, rel: str, text: str):
        self.root, self.rel = str(root) + "/", rel
        self.ctors, self.defs, self.calls = [], [], []
        self.cpp = rel.endswith(".cpp")
        lang = (["-x", "c++", "-std=gnu++98"] if self.cpp else
                ["-x", "c", "-std=gnu11" if rel.startswith(("host/", "pc/")) else "-std=gnu89"])
        if "idx" not in _W:
            _W["idx"] = ci.Index.create()
            f = ci.conf.lib.clang_getCursorBinaryOperatorKind
            f.argtypes, f.restype = [ci.Cursor], ctypes.c_int
            _W["binop"] = f
            _W["seen"] = set()   # header functions / classes already walked by this worker
        cwd = os.getcwd()
        os.chdir(root)
        try:
            self.tu = _W["idx"].parse(rel, args=lang + HOST_FLAGS + ["-I" + str(Path(rel).parent)],
                                      unsaved_files=[(rel, dialect(text).encode("latin-1"))])
        finally:
            os.chdir(cwd)
        self.errors = sum(1 for d in self.tu.diagnostics if d.severity >= ci.Diagnostic.Error)
        self.walk_decls(self.tu.cursor)

    def where(self, c):
        loc = c.location
        if loc.file is None:
            return None, 0
        f = loc.file.name
        if f.startswith(self.root):
            f = f[len(self.root):]
        elif f.startswith("/"):
            return None, 0   # a system header
        return f, loc.line

    def walk_decls(self, c):
        for ch in c.get_children():
            k = ch.kind
            if k in (K.NAMESPACE, K.LINKAGE_SPEC, K.UNEXPOSED_DECL):
                self.walk_decls(ch)
                continue
            f, line = self.where(ch)
            if f is None:
                continue
            key = (f, line, ch.spelling, k.value)
            in_header = f != self.rel
            if k in (K.CLASS_DECL, K.STRUCT_DECL, K.UNION_DECL, K.CLASS_TEMPLATE):
                if in_header and key in _W["seen"]:
                    continue
                if in_header:
                    _W["seen"].add(key)
                self.walk_decls(ch)
            elif k in (K.CONSTRUCTOR, K.DESTRUCTOR, K.FUNCTION_DECL, K.CXX_METHOD, K.FUNCTION_TEMPLATE, K.VAR_DECL):
                if in_header and ch.is_definition() and k != K.VAR_DECL:
                    if key in _W["seen"]:
                        continue
                    _W["seen"].add(key)
                if k in (K.CONSTRUCTOR, K.DESTRUCTOR):
                    params = ["ptr"] + [kind_of(a.type) for a in ch.get_arguments()]
                    self.ctors.append((symbol(ch), has_label(ch), "%s::%s" % (qual(ch), ch.spelling),
                                       k == K.DESTRUCTOR, params, ch.is_definition(), "%s:%d" % (f, line)))
                elif k == K.FUNCTION_DECL and ch.is_definition():
                    internal = ch.linkage == ci.LinkageKind.INTERNAL
                    self.defs.append((symbol(ch), self.rel if internal else None, ch.spelling, "%s:%d" % (f, line)))
                self.visit(ch, False)

    def is_stmt_parent(self, c, kids):
        """Per child: True when it stands in statement position (its value discarded)."""
        k = c.kind
        if k == K.COMPOUND_STMT:
            return [True] * len(kids)
        if k == K.IF_STMT:
            return [False] + [True] * (len(kids) - 1)
        if k == K.DO_STMT:
            return [True] + [False] * (len(kids) - 1)
        if k in LAST_IS_STMT:
            return [False] * (len(kids) - 1) + [True]
        if k == K.FOR_STMT:
            return self.for_parts(c, kids)
        return None

    def for_parts(self, c, kids):
        """for (init; cond; inc) body: init, inc and body are discarded, cond is used (by token offsets)."""
        semis, depth, close = [], 0, None
        for t in c.get_tokens():
            s = t.spelling
            if s == "(":
                depth += 1
            elif s == ")":
                depth -= 1
                if depth == 0:
                    close = t.extent.start.offset
                    break
            elif s == ";" and depth == 1:
                semis.append(t.extent.start.offset)
        if len(semis) != 2 or close is None:
            return [False] * len(kids)
        out = []
        for ch in kids:
            o = ch.extent.start.offset
            out.append(not (semis[0] < o < semis[1]))
        return out

    def visit(self, c, disc):
        kids = list(c.get_children())
        k = c.kind
        if k == K.CALL_EXPR:
            self.call(c, disc)
            flags = [False] * len(kids)
        elif k in THRU:
            flags = [disc] * len(kids)
        elif k == K.BINARY_OPERATOR and len(kids) == 2 and _W["binop"](c) == COMMA:
            flags = [True, disc]
        elif k == K.CONDITIONAL_OPERATOR and len(kids) == 3:
            flags = [False, disc, disc]
        else:
            flags = self.is_stmt_parent(c, kids) or [False] * len(kids)
        for ch, d in zip(kids, flags):
            self.visit(ch, d)

    def call(self, c, disc):
        d = c.referenced
        if d is None or d.kind != K.FUNCTION_DECL:
            return
        f, line = self.where(c)
        if f is None:
            return
        ft = d.type
        args = list(c.get_arguments())
        if ft.kind == T.FUNCTIONPROTO:
            params = [kind_of(a) for a in ft.argument_types()]
            if ft.is_function_variadic():
                params += [kind_of(a.type) for a in args[len(params):]]
        else:   # unprototyped (K&R or implicit): what the call passes
            params = [kind_of(a.type) for a in args]
        internal = d.linkage == ci.LinkageKind.INTERNAL
        self.calls.append((f, line, c.location.column, d.spelling, symbol(d), has_label(d), self.cpp and not
                           (d.mangled_name or "").lstrip("\x01") == d.spelling, internal, not disc, params,
                           ft.get_result().kind == T.VOID))


def scan(job):
    root, rel, path = job
    text = Path(path).read_text(encoding="latin-1")
    try:
        s = Scan(Path(root), rel, text)
    except ci.TranslationUnitLoadError as e:
        return rel, None, None, None, str(e)
    return rel, s.ctors, s.defs, s.calls, s.errors


# --- joining the units --------------------------------------------------------------------------------------------

def args_ok(have, want, dtor):
    if dtor and len(have) == 2 and have[1] == "int":
        have = have[:1]
    return have == want


def main(a):
    root = a.root.resolve()
    subst = dict(s.split("=", 1) for s in a.subst)
    jobs = [(str(root), u, subst.get(u, str(root / u))) for u in units(root)]
    ctors, ctor_defs, defs, calls, failed, errs = {}, {}, collections.defaultdict(list), {}, [], []
    with ProcessPoolExecutor(a.jobs) as ex:
        for rel, uc, ud, ucalls, err in ex.map(scan, jobs, chunksize=4):
            if uc is None:
                failed.append(rel)
                continue
            if err:
                errs.append(rel)
            for sym, lab, name, dtor, params, is_def, where in uc:
                ctors.setdefault(sym, (lab, name, dtor, params, where))
                if is_def:
                    ctor_defs.setdefault(sym, where)
            for sym, scope, name, where in ud:
                if where not in [w for _, w in defs[(sym, scope)]]:
                    defs[(sym, scope)].append((name, where))
            for cl in ucalls:
                calls.setdefault(cl[:3] + (cl[4],), (rel,) + cl)
    labels = {s: v for s, v in ctors.items() if v[0]}
    by_base = {}
    for s in labels:
        if "__F" in s and not s.startswith("__"):
            by_base.setdefault(s.split("__F", 1)[0], s)

    def wrapper(sym, unit):
        w = defs.get((sym, None)) or defs.get((sym, unit))
        return w[0][1] if w else None

    sites = []
    for key, (unit, f, line, col, name, sym, lab, mangled, internal, used, params, void) in sorted(calls.items()):
        if a.files and f not in a.files:
            continue
        if internal:
            continue   # a static function binds to its own unit's definition
        if sym in ctors:
            target, retail = sym, sym
        elif not lab and mangled and name in by_base:
            target, retail = None, by_base[name]
        else:
            continue
        lab_, cname, dtor, cparams, cwhere = ctors[retail]
        w = wrapper(sym, unit)
        if w:
            kind = "WRAPPED"
        elif target is None:
            kind = "UNBOUND"
        elif not args_ok(params, cparams, dtor):
            kind = "ARGS"
        else:
            kind = "USED" if used and not void else "DISCARDED"
        extra = ""
        if kind == "ARGS":
            why = "count" if len(params) != len(cparams) else "kind"
            extra = "  %s (%s) vs (%s)%s" % (why, ",".join(params), ",".join(cparams),
                                            ", result used" if used and not void else ", result discarded")
        if w:
            dup = ctor_defs.get(sym) if target else None
            extra = "  wrapper %s%s" % (w, "  (the ctor's label is defined too: %s)" % dup if dup else "")
        if kind == "UNBOUND":
            extra = "  host symbol %s" % sym
        sites.append((kind, f, line, name, cname, retail, extra))
    n = collections.Counter(s[0] for s in sites)
    bound = [s for s in sites if s[0] in ("USED", "ARGS", "DISCARDED")]
    nunits = len({s[1] for s in bound})
    if a.count:
        print(n["USED"], n["ARGS"], n["DISCARDED"])
        return 0
    if not a.quiet:
        order = {"ARGS": 0, "USED": 1, "DISCARDED": 2, "WRAPPED": 3, "UNBOUND": 4}
        for kind, f, line, name, cname, retail, extra in sorted(sites, key=lambda s: (order[s[0]], s[1], s[2])):
            print("%-9s %s:%d  %s -> %s%s%s" % (kind, f, line, name, cname,
                                              "" if retail == name else " [%s]" % retail, extra))
        if failed:
            print("parse failed: " + " ".join(failed))
        if errs:
            print("%d units parsed with errors (sites there may be missed): %s" % (len(errs), " ".join(errs[:8])))
    print("ctor_ret: %d used, %d args, %d discarded (%d sites, %d units, %d wrapped, %d unbound)"
          % (n["USED"], n["ARGS"], n["DISCARDED"], len(bound), nunits, n["WRAPPED"], n["UNBOUND"]))
    return 1 if n["USED"] + n["ARGS"] else 0


if __name__ == "__main__":
    sys.exit(main(ARGS))
