#!/usr/bin/env python3
"""pun_check: code that reaches a polymorphic object's storage by the retail (g++ 2.95) layout, not through its class.

    tools/.venv-clang/bin/python tools/pc/pun_check.py [--root DIR] [-v] [--tsv FILE] [--count] [--files F ...]
                                                          [--depth N] [--jobs N]

(re-executes itself under tools/.venv-clang when libclang is missing). Read-only on the fork.

Background (include/layout.h, tools/.harness/poly/BRIEF_PUN.md): g++ 2.95 puts a class's vptr after the first
polymorphic class's own data; clang (the host) puts it at offset 0, and the host build keeps clang's layout for every
polymorphic class. Code that reads such an object by the retail layout instead of through the class reads the wrong
bytes on the host while the PS2 build stays byte-identical. Round boot's first crash: cMenu::addItem read cMenu's
NumItems through `struct cMenuList` (count at 0), where the host has the vptr.

Every src/ unit the host links (host_build.DROPPED left out) and host/ (but host/stubs) is parsed with libclang with
the host flags (tools/pc/host_compile.py: i386, -DSKIP_ASM -DHOST), so the PS2 side of `#if RETAIL_VTABLES` /
`#if EE_INLINE_ASM` is not seen. A class is polymorphic as clang sees it (a virtual method or destructor, or a
polymorphic or virtual base). Kinds (one site per expression):
  VIEW-CAST   an explicit cast from a pointer / reference to a polymorphic class P (looked through casts to void*)
              to one to a plain record R that is not a base of P (a view struct), or from a plain record pointer to
              P; a cast to a real base or derived class is host-correct and not listed
  SELF-VIEW   a use through a view of a parameter that holds P: `p->f` on a plain-record-typed parameter, `(R*)p`,
              a C `R* v = p;`. A void* / scalar pointer / integer / plain record pointer parameter holds P when it
              is parameter 0 of a free function (or static member) whose link symbol is a member label of P
              (`label`) or is named `<P>_..`, `_$_<n>P` (`name`); when some call hands it a P through raw
              conversions only (void*, char*, an integer) or as P* (`call`; a call through a declaration that
              disagrees with the definition binds by the definition's parameter order); or when a parameter that
              holds P is passed on to it (`passed on`, to a fixpoint)
  RAW-OFFSET  a cast of P* (or of such a parameter) to a scalar pointer or an integer that is dereferenced,
              subscripted or offset by an integer (`*(int*)p`, `((u8*)p)[i]`, `(char*)self + 0x10`, VPTR_AT)
  COPY        a memcpy / memmove / bcopy-like call between P and anything that is not P's own class family (a
              plain record, a byte buffer); or a call that hands P to a generic routine's parameter (one that
              other calls hand plain records or byte arrays, and whose body reads it; operator delete / free-like
              names are not copies). A generic routine's own body is not listed
  OTHER       a cast from P to an unrelated polymorphic class (a polymorphic view class, `((cGfx_X*)GrMan)->f`)
              used for its data or kept; a method call through one is vslot_check --views' business
Each site names the class, the view, and the offset when known (a view field's offset, a literal offset), with
P's retail field there (CHECK_OFFSETs of P and its primary bases) and the host's (clang's offsets of P's own and its
primary bases' fields; <vptr> at 0..3). Status (host bytes): `wrong` the host reads other bytes (the two fields
differ, or, offset unknown, P's CHECK_OFFSET fields sit elsewhere on the host / its vptr root has data); `same` the
two fields agree, or P's data sits at its retail offsets (a vptr root with no data: the vptr is at 0 on both; a
derived class's own fields usually agree too); `?` a polymorphic view (its own offsets are clang's, not retail's).
Tags: [FM] inside a FAKEMATCH INCLUDE_ASM block (abi_check.text_facts); [boot] in a boot-path function: the static
initialisers (`__sti__*`), main, systemInit, cAppMan / cSSXApp / cFEFlowState / cOVStateManager methods, the
functions of ps2main / appman / ssxapp / feflowstate, and what they reach over direct calls (constructors included,
virtual calls not) within --depth calls (default 2).

Output: one line per class (the 40 largest: sites per kind, units, boot, FM, status), then `pun: N sites (..)`.
-v lists every site (file:line, function, class via view, @offset .field (retail F, host G), {how}, tags);
--tsv FILE writes them all; --count prints only `viewcast selfview raw copy other` (the full_check gate).
Options:
  --root DIR    read the sources from DIR (a full copy of the fork's src/, include/ and host/); default the fork
  --files F ..  report only the sites in these files (paths relative to the root); every unit is still parsed
  --drafts      splice the host drafts as offset_check --drafts does (--draft-dir D .. first, then the root's
                host/drafts); a draft's sites are at the draft file's line
  --offsets     judge each RAW-OFFSET site with offset_check (its bindings and the retail / host layouts): an
                offset_check site on the same line in the same class family, else the class at the literal offset;
                -v and --tsv (columns oc, oc_how) show it, and a `raw-offset by offset_check` line counts them
Limits: a void* that holds a P without a visible source (a field, a container, a callback argument) is not traced;
a view local made from a cast is one site (its later `v->f` uses are not listed one by one); a parameter copied to
a local is not followed; the `name` binding trusts the splat naming; a polymorphic template instantiation with no
visible definition counts as plain; secondary-base fields have no host offset; a literal hidden in a macro
argument (VPTR_AT(p, 8)) leaves the offset unknown; static functions are matched across units by name.
"""
import argparse
import collections
import ctypes
import os
import re
import sys
from concurrent.futures import ProcessPoolExecutor
from pathlib import Path

sys.path.insert(0, str(Path(__file__).absolute().parent))
from paths import CLANG_HINT, CLANG_PY, FORK  # noqa: E402  (tools/pc/paths.py)
KINDS = ["VIEW-CAST", "SELF-VIEW", "RAW-OFFSET", "COPY", "OTHER"]


def cli():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter,
                                 usage=argparse.SUPPRESS)
    ap.add_argument("--root", type=Path, default=FORK)
    ap.add_argument("--files", nargs="*")
    ap.add_argument("--tsv", type=Path)
    ap.add_argument("--drafts", action="store_true")
    ap.add_argument("--draft-dir", type=Path, action="append")
    ap.add_argument("--offsets", action="store_true")
    ap.add_argument("--count", action="store_true")
    ap.add_argument("--depth", type=int, default=2)
    ap.add_argument("-v", action="store_true")
    ap.add_argument("--jobs", type=int, default=min(24, os.cpu_count() or 4))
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
import abi_check as ac  # noqa: E402  (units, text_facts: FAKEMATCH blocks, the boot roots)
import ctor_ret_check as crc  # noqa: E402  (the host parse flags, dialect, symbol)

sys.setrecursionlimit(20000)
K = ci.CursorKind
T = ci.TypeKind
RECS = (K.CLASS_DECL, K.STRUCT_DECL, K.UNION_DECL)
FUNCS = (K.FUNCTION_DECL, K.CXX_METHOD, K.CONSTRUCTOR, K.DESTRUCTOR, K.FUNCTION_TEMPLATE, K.CONVERSION_FUNCTION)
CASTS = (K.CSTYLE_CAST_EXPR, K.CXX_STATIC_CAST_EXPR, K.CXX_REINTERPRET_CAST_EXPR, K.CXX_CONST_CAST_EXPR,
         K.CXX_FUNCTIONAL_CAST_EXPR)
SEE_THRU = (K.PAREN_EXPR, K.UNEXPOSED_EXPR)
REFS = (T.POINTER, T.LVALUEREFERENCE, T.RVALUEREFERENCE)
ADD, SUB, ASSIGN, DEREF = 6, 7, 22, 6   # CXBinaryOperator_Add / _Sub / _Assign, CXUnaryOperator_Deref
COPIES = re.compile(r"(?i)(mem_?cpy|memcopy|memmove|bcopy)$")
CHECK = re.compile(r"\bCHECK_OFFSET\(\s*(\w+)\s*,\s*([\w.\[\]]+)\s*,\s*(0x[0-9A-Fa-f]+|\d+)\s*\)")
INTLIT = re.compile(r"^(0[xX][0-9A-Fa-f]+|\d+)[uUlL]*$")
VIEW_NAME = re.compile(r"(_[0-9A-Fa-f]{3,8}|View)$")   # view / address-named record types
DEALLOC = re.compile(r"(?i)(delete|free|dealloc)")   # a generic routine that hands the block back: no copy
BOOT_ROOT = re.compile(r"^(__sti__|_GLOBAL_\$I\$)")

# --- per-unit scan (worker process) -------------------------------------------------------------------------------

_W = {}


def lib():
    if "idx" not in _W:
        _W["idx"] = ci.Index.create()
        for name in ("clang_getCursorBinaryOperatorKind", "clang_getCursorUnaryOperatorKind"):
            f = getattr(ci.conf.lib, name)
            f.argtypes, f.restype = [ci.Cursor], ctypes.c_int
            _W[name] = f
        _W["seen"] = set()   # header functions / classes already walked by this worker
        _W["poly"] = {}      # usr -> bool
        _W["bases"] = {}     # usr -> [(base usr, virtual)]
    return _W


def binop(c):
    return _W["clang_getCursorBinaryOperatorKind"](c)


def unop(c):
    return _W["clang_getCursorUnaryOperatorKind"](c)


def qual(d):
    parts = []
    while d is not None and d.kind in RECS + (K.NAMESPACE, K.CLASS_TEMPLATE) and d.spelling:
        parts.append(d.spelling)
        d = d.semantic_parent
    return "::".join(reversed(parts))


def rec_def(t):
    """The record definition behind a (canonical) record type, or None."""
    d = t.get_canonical().get_declaration()
    if d is None or d.kind not in RECS + (K.CLASS_TEMPLATE,):
        return None
    return d.get_definition() or d


def bases(d):
    if not d.is_definition():
        return []   # incomplete here: nothing cached (another unit may define it)
    u = d.get_usr()
    out = _W["bases"].get(u)
    if out is None:
        out = []
        _W["bases"][u] = out
        for b in d.get_children():
            if b.kind == K.CXX_BASE_SPECIFIER:
                bd = rec_def(b.type)
                if bd is not None:
                    out.append((bd, any(t.spelling == "virtual" for t in b.get_tokens())))
    return out


def is_poly(d):
    if d is None or not d.is_definition():
        return False   # incomplete here: not cached
    u = d.get_usr()
    if u in _W["poly"]:
        return _W["poly"][u]
    _W["poly"][u] = False   # recursion guard
    p = False
    for ch in d.get_children():
        if ch.kind in (K.CXX_METHOD, K.DESTRUCTOR) and ch.is_virtual_method():
            p = True
            break
    if not p:
        p = any(virt or is_poly(bd) for bd, virt in bases(d))
    _W["poly"][u] = p
    return p


def is_base(b, d, depth=0):
    """b is a (transitive) base of d."""
    if depth > 12:
        return False
    bu = b.get_usr()
    return any(x.get_usr() == bu or is_base(b, x, depth + 1) for x, _ in bases(d))


def related(a, b):
    return a.get_usr() == b.get_usr() or is_base(a, b) or is_base(b, a)


def shape(t):
    """(what, record definition, element size): what is rec (pointer / reference to a record), obj (a record
    lvalue), void (void*), scalar (pointer to a non-record), int, other."""
    t = t.get_canonical()
    if t.kind in REFS:
        p = t.get_pointee().get_canonical()
        if p.kind == T.RECORD:
            return "rec", rec_def(p), 0
        if p.kind == T.VOID:
            return "void", None, 1
        return "scalar", None, max(p.get_size(), 1)
    if t.kind == T.RECORD:
        return "obj", rec_def(t), 0
    if t.kind in crc.INT:
        return "int", None, 1
    return "other", None, 0


def peel(e):
    """Look through parens, implicit conversions and explicit casts to void* (and `&*`)."""
    while True:
        k = e.kind
        kids = list(e.get_children())
        if k in SEE_THRU and len(kids) == 1:
            e = kids[0]
        elif k in CASTS and kids and shape(e.type)[0] == "void":
            e = kids[-1]
        else:
            return e


def literal(e):
    toks = [t.spelling for t in e.get_tokens()]
    while len(toks) >= 2 and toks[0] == "(" and toks[-1] == ")":
        toks = toks[1:-1]
    if len(toks) == 1 and INTLIT.match(toks[0]):
        return int(toks[0].rstrip("uUlL"), 0)
    return None


class Scan:
    def __init__(self, root: str, rel: str, text=None, lmap=None):
        lib()
        self.root, self.rel, self.lmap = root + "/", rel, lmap or []
        self.sites, self.funcs, self.binds, self.polys, self.calls = [], [], [], {}, []
        cpp = rel.endswith(".cpp")
        lang = (["-x", "c++", "-std=gnu++98"] if cpp else
                ["-x", "c", "-std=gnu11" if rel.startswith(("host/", "pc/")) else "-std=gnu89"])
        if text is None:
            text = Path(root, rel).read_text(encoding="latin-1")
        cwd = os.getcwd()
        os.chdir(root)
        try:
            self.tu = _W["idx"].parse(rel, args=lang + crc.HOST_FLAGS + ["-I" + str(Path(rel).parent)],
                                      unsaved_files=[(rel, crc.dialect(text).encode("latin-1"))])
        finally:
            os.chdir(cwd)
        self.errors = sum(1 for d in self.tu.diagnostics if d.severity >= ci.Diagnostic.Error)
        self.fn = None
        self.walk_decls(self.tu.cursor)

    def where(self, c):
        loc = c.location
        if loc.file is None:
            return None, 0, 0
        f = loc.file.name
        if f.startswith(self.root):
            f = f[len(self.root):]
        elif f.startswith("/"):
            return None, 0, 0   # a system header
        if f == self.rel and self.lmap:   # a spliced draft (--drafts): its own file and line
            shift = 0
            for inc, n, label, cmap in self.lmap:
                if loc.line <= inc:
                    break
                if loc.line <= inc + n:
                    i = loc.line - inc - 2
                    return label, (cmap[i] if 0 <= i < len(cmap) else 0), loc.column
                shift += n
            return f, loc.line - shift, loc.column
        return f, loc.line, loc.column

    def walk_decls(self, c):
        for ch in c.get_children():
            k = ch.kind
            if k in (K.NAMESPACE, K.LINKAGE_SPEC, K.UNEXPOSED_DECL):
                self.walk_decls(ch)
                continue
            f, line, _ = self.where(ch)
            if f is None:
                continue
            key = (f, line, ch.spelling, k.value)
            in_header = f != self.rel
            if k in RECS + (K.CLASS_TEMPLATE,):
                if in_header and key in _W["seen"]:
                    continue
                if in_header:
                    _W["seen"].add(key)
                if ch.is_definition() and k in RECS:
                    self.note_class(ch, f, line)
                self.walk_decls(ch)
            elif k in FUNCS and ch.is_definition():
                if in_header:
                    if key in _W["seen"]:
                        continue
                    _W["seen"].add(key)
                self.function(ch, f, line)

    def note_class(self, d, f, line):
        if not is_poly(d):
            return
        labels = []
        fields = {}
        for ch in d.get_children():
            if ch.kind in (K.CXX_METHOD, K.CONSTRUCTOR, K.DESTRUCTOR) and not ch.is_static_method():
                labels.append(crc.symbol(ch))
            elif ch.kind == K.FIELD_DECL:
                off = ch.get_field_offsetof()
                if off >= 0:
                    fields[off // 8] = ch.spelling
        bs = bases(d)
        prim = next((bd for bd, virt in bs if not virt and is_poly(bd)), None)
        root_data = None
        if prim is None:   # this class introduces the vptr: does it have data the vptr follows on the PS2?
            root_data = bool(fields) or bool(bs)
        self.polys[d.get_usr()] = (qual(d), "%s:%d" % (f, line), labels, fields,
                                   prim.get_usr() if prim is not None else None, root_data)

    # --- function bodies ------------------------------------------------------------------------------------------

    def function(self, fn, f, line):
        self.fn = (crc.symbol(fn), fn.spelling)
        self.callees = set()
        self.params = {}   # (line, col) of a void* / scalar pointer / integer / plain record pointer parameter -> index
        for i, a in enumerate(fn.get_arguments()):
            what, d, _ = shape(a.type)
            if what in ("void", "scalar", "int") or (what == "rec" and d is not None and not is_poly(d)):
                self.params[(a.location.line, a.location.column)] = i
        self.uses = collections.defaultdict(list)   # parameter index -> its view / raw uses
        self.fwd = []                               # (parameter index, callee symbol, argument index)
        args = list(fn.get_arguments())
        own0 = bool(args) and self.own_type(args[0].type)
        for ch in fn.get_children():
            if ch.kind == K.COMPOUND_STMT:
                self.walk(ch, [])
        self.calls.append((self.fn[0], f, sorted(self.callees)))
        free = fn.kind in (K.FUNCTION_DECL, K.FUNCTION_TEMPLATE) or \
            (fn.kind == K.CXX_METHOD and fn.is_static_method())
        if self.uses or self.fwd:
            self.funcs.append((self.fn[0], self.fn[1], "%s:%d" % (f, line), free,
                               {i: (args[i].type.spelling, u) for i, u in self.uses.items()}, self.fwd, own0))

    def own_type(self, t):
        """A parameter type that names what the parameter holds, so a splat-style name (`cX_method`) is no reason to
        bind it to class cX: a pointer to a non-polymorphic record defined under include/ (a real type such as
        tInstanceRecord or t4Vector, not a unit's view struct), or a pointer to a record pointer (an array of them)."""
        t = t.get_canonical()
        if t.kind not in REFS:
            return False
        p = t.get_pointee().get_canonical()
        if p.kind in REFS:
            return p.get_pointee().get_canonical().kind == T.RECORD
        if p.kind != T.RECORD:
            return False
        d = rec_def(p)
        if d is None or not d.is_definition() or is_poly(d) or VIEW_NAME.search(d.spelling or ""):
            return False   # a view named by an address (cHpB_1446F8) or *View is no type of its own, even in include/
        f = self.where(d)[0]
        return f is not None and f.startswith("include/")

    def param_of(self, c):
        """The index of the tracked parameter a DECL_REF_EXPR names, or None."""
        r = c.referenced
        if r is not None and r.kind == K.PARM_DECL:
            return self.params.get((r.location.line, r.location.column))
        return None

    def walk(self, c, parents):
        k = c.kind
        if k in CASTS:
            self.cast(c, parents)
        elif k == K.CALL_EXPR:
            self.call(c, parents)
        elif k == K.DECL_REF_EXPR and self.params:
            i = self.param_of(c)
            if i is not None:
                self.param_use(c, parents, i)
        parents.append(c)
        for ch in c.get_children():
            self.walk(ch, parents)
        parents.pop()

    def up(self, parents, node):
        """(effective parent, the child on its side) above node, looking through parens and implicit casts."""
        child = node
        for p in reversed(parents):
            if p.kind in SEE_THRU:
                child = p
                continue
            return p, child
        return None, child

    def site(self, kind, node, cls, view, off=None, field=None, how=""):
        f, line, col = self.where(node)
        if f is None:
            return
        self.sites.append((kind, f, line, col, self.fn[0], self.fn[1], cls, view, off, field, how))

    def member_off(self, parents, node):
        """When node (a record pointer) is the base of `->f`: (f, its offset, f is a field)."""
        p, _ = self.up(parents, node)
        if p is not None and p.kind == K.MEMBER_REF_EXPR:
            r = p.referenced
            if r is not None and r.kind == K.FIELD_DECL:
                o = r.get_field_offsetof()
                return r.spelling, (o // 8 if o >= 0 else None), True
            return (r.spelling if r is not None else None), None, False
        return None, None, None

    def raw_use(self, parents, node, size):
        """A scalar pointer / integer made from a P*: (dereferenced?, offset or None) or None if not used so."""
        p, child = self.up(parents, node)
        if p is None:
            return None
        if p.kind == K.UNARY_OPERATOR and unop(p) == DEREF:
            return True, 0
        if p.kind == K.ARRAY_SUBSCRIPT_EXPR:
            kids = list(p.get_children())
            if kids and kids[0] == child:
                n = literal(kids[1]) if len(kids) > 1 else None
                return True, n * size if n is not None else None
            return None
        if p.kind == K.BINARY_OPERATOR and binop(p) in (ADD, SUB):
            kids = list(p.get_children())
            other = kids[1] if kids and kids[0] == child else kids[0]
            if shape(other.type)[0] != "int":
                return None   # a pointer difference
            n = literal(other)
            if n is not None:
                n = n * size if binop(p) == ADD else -n * size
            return True, n
        return None

    def is_arg(self, parents, node):
        p, _ = self.up(parents, node)
        return p is not None and p.kind == K.CALL_EXPR

    def cast(self, c, parents):
        kids = list(c.get_children())
        if not kids:
            return
        dwhat, dd, dsize = shape(c.type)
        if dwhat == "void" or (dwhat in ("scalar", "int") and self.is_arg(parents, c)):
            return   # a raw argument binds the callee's parameter (judged in the callee's body)
        src = peel(kids[-1])
        swhat, sd, _ = shape(src.type)
        if swhat in ("rec", "obj") and sd is not None and is_poly(sd):
            cls = qual(sd)
            if dwhat in ("rec", "obj") and dd is not None:
                if related(sd, dd) or embeds(dd, sd):
                    return
                field, off, is_field = self.member_off(parents, c)
                if not is_poly(dd):
                    self.site("VIEW-CAST", c, cls, qual(dd), off, field)
                elif is_field is not False:   # a method call through a polymorphic view: vslot_check --views
                    self.site("OTHER", c, cls, qual(dd), off, field, "poly view")
            elif dwhat in ("scalar", "int"):
                r = self.raw_use(parents, c, dsize if dwhat == "scalar" else 1)
                if r is not None:
                    self.site("RAW-OFFSET", c, cls, c.type.spelling, r[1])
        elif swhat == "rec" and sd is not None and dwhat == "rec" and dd is not None and is_poly(dd) and \
                not is_poly(sd) and not related(sd, dd) and not embeds(sd, dd):
            field, off, _ = self.member_off(parents, c)
            self.site("VIEW-CAST", c, qual(dd), qual(sd), None, field, "view to class")

    def call(self, c, parents):
        r = c.referenced
        if r is None or r.kind not in (K.FUNCTION_DECL, K.CXX_METHOD, K.CONSTRUCTOR, K.DESTRUCTOR):
            return
        if r.kind == K.CXX_METHOD and r.is_virtual_method():
            return
        sym = crc.symbol(r)
        self.callees.add(sym)
        args = list(c.get_arguments())
        if COPIES.search(r.spelling or "") and len(args) >= 2:
            self.copy(c, r, args[:2])
            return
        member = r.kind in (K.CONSTRUCTOR, K.DESTRUCTOR) or (r.kind == K.CXX_METHOD and not r.is_static_method())
        if member and r.kind != K.CONSTRUCTOR:
            P = rec_def(r.semantic_parent.type) if r.semantic_parent is not None else None
            if P is not None and is_poly(P):
                self.binds.append((sym, -1, member, qual(P), None))   # `this`, for a free-function definition
        for i, a in enumerate(args):
            w, d, _ = shape(a.type)
            if w in ("rec", "obj") and d is not None and not is_poly(d):
                continue   # a plain record: any view cast in it is judged at the cast
            e = raw_origin(a)
            if e.kind == K.DECL_REF_EXPR and self.params:
                j = self.param_of(e)
                if j is not None:
                    self.fwd.append((j, sym, i, member))
                    continue
            w, d = obj_of(e)
            if d is not None and is_poly(d):
                f, line, col = self.where(a)
                self.binds.append((sym, i, member, qual(d), (f, line, col, self.fn[0], self.fn[1], r.spelling)))
            elif d is not None or e.type.get_canonical().kind == T.CONSTANTARRAY:
                self.binds.append((sym, i, member, None, None))   # a plain record / byte buffer: generic

    def copy(self, c, r, args):
        sides = [obj_of(origin(a)) for a in args]
        polys = [d for w, d in sides if d is not None and is_poly(d)]
        if not polys:
            return
        (w0, d0), (w1, d1) = sides
        if d0 is not None and d1 is not None and related(d0, d1):
            return
        other = [d for d in (d0, d1) if d is not None and d is not polys[0]]
        self.site("COPY", c, qual(polys[0]), qual(other[0]) if other else "bytes", None, None, r.spelling)

    def param_use(self, c, parents, i):
        """A use of a tracked parameter (void* / scalar pointer / integer / plain record pointer)."""
        p, child = self.up(parents, c)
        if p is None:
            return
        f, line, col = self.where(c)
        what, d, size = shape(c.type)
        u = self.uses[i]
        if p.kind == K.MEMBER_REF_EXPR and what == "rec" and d is not None:
            field, off, _ = self.member_off(parents, c)
            u.append(("SELF-VIEW", f, line, col, qual(d), off, field))
        elif p.kind in CASTS:
            dwhat, dd, dsize = shape(p.type)
            pp = parents[:parents.index(p)]
            if dwhat in ("rec", "obj") and dd is not None:
                if not is_poly(dd):
                    field, off, _ = self.member_off(pp, p)
                    u.append(("SELF-VIEW", f, line, col, qual(dd), off, field))
            elif dwhat in ("scalar", "int") and not self.is_arg(pp, p):
                r = self.raw_use(pp, p, dsize if dwhat == "scalar" else 1)
                if r is not None:
                    u.append(("RAW-OFFSET", f, line, col, p.type.spelling, r[1], None))
        elif what in ("scalar", "void"):
            r = self.raw_use(parents, c, size)
            if r is not None:
                u.append(("RAW-OFFSET", f, line, col, c.type.spelling, r[1], None))
        elif p.kind == K.VAR_DECL or (p.kind == K.BINARY_OPERATOR and binop(p) == ASSIGN):
            dwhat, dd, _ = shape(p.type)
            if what in ("void", "int") and dwhat == "rec" and dd is not None and not is_poly(dd):
                u.append(("SELF-VIEW", f, line, col, qual(dd), None, None))


def raw_origin(e):
    """Through parens, implicit conversions and explicit casts to void*, a scalar pointer or an integer."""
    while True:
        kids = list(e.get_children())
        if kids and (e.kind in SEE_THRU or (e.kind in CASTS and shape(e.type)[0] in ("void", "scalar", "int"))):
            e = kids[-1]
        else:
            return e


def origin(e):
    """Through parens, implicit conversions and every explicit cast."""
    while True:
        kids = list(e.get_children())
        if e.kind in SEE_THRU + CASTS and kids:
            e = kids[-1]
        else:
            return e


def obj_of(e):
    """(shape, record definition) of the object an origin expression points at (`&obj` included)."""
    kids = list(e.get_children())
    if e.kind == K.UNARY_OPERATOR and kids and e.type.get_canonical().kind == T.POINTER and \
            kids[0].type.get_canonical().kind == T.RECORD:
        return "rec", rec_def(kids[0].type)
    w, d, _ = shape(e.type)
    return w, (d if w in ("rec", "obj") else None)


def first_member(d):
    """The record type of d's first data member at offset 0 (an array's element), or None."""
    for ch in d.get_children():
        if ch.kind == K.CXX_BASE_SPECIFIER:
            return None
        if ch.kind == K.FIELD_DECL:
            if ch.get_field_offsetof() != 0:
                return None
            t = ch.type.get_canonical()
            while t.kind == T.CONSTANTARRAY:
                t = t.element_type.get_canonical()
            return rec_def(t) if t.kind == T.RECORD else None
    return None


def embeds(r, p, depth=0):
    """Plain record r holds a class related to p as its first member (at offset 0 on both builds)."""
    m = first_member(r) if depth < 6 else None
    return m is not None and (related(m, p) or embeds(m, p, depth + 1))


def scan(job):
    root, rel, text, lmap = job
    try:
        s = Scan(root, rel, text, lmap)
    except ci.TranslationUnitLoadError:
        return rel, None, None, None, None, None, True
    return rel, s.sites, s.funcs, s.binds, s.polys, s.calls, s.errors > 0


# --- the merge (main process) -------------------------------------------------------------------------------------

def retail_checks(root: Path):
    """{class name: {offset: field}} from every CHECK_OFFSET in include/ and src/."""
    out = collections.defaultdict(dict)
    for top in ("include", "src"):
        for p in (root / top).rglob("*"):
            if p.suffix in (".h", ".hpp", ".c", ".cpp", ".inc"):
                text = p.read_text(encoding="latin-1")
                if "CHECK_OFFSET" in text:
                    for cls, field, off in CHECK.findall(text):
                        out[cls].setdefault(int(off, 0), field)
    return out


class Model:
    def __init__(self, polys, checks):
        self.p, self.checks = polys, checks
        self.by_name = {}
        self.labels = {}
        self._shift = {}
        for u, (name, wh, labels, fields, prim, root_data) in polys.items():
            self.by_name.setdefault(name, u)
            for lab in labels:
                self.labels.setdefault(lab, name)

    def chain(self, name):
        u, out = self.by_name.get(name), []
        while u is not None and u in self.p and len(out) < 16:
            out.append(u)
            u = self.p[u][4]
        return out

    def unshifted(self, name):
        """True when the class's data sits at the same offsets on both builds: every field with a CHECK_OFFSET (its
        own and its primary bases') has it on the host too; with none, when its vptr root has no data (vptr at 0 on
        both builds). False when some field moved; None when unknown."""
        if name not in self._shift:
            ch = self.chain(name)
            host, retail = {}, {}
            for u in ch:
                for off, f in self.p[u][3].items():
                    host.setdefault(f, off)
                for off, f in self.checks.get(self.p[u][0], {}).items():
                    retail.setdefault(f, off)
            common = [f for f in retail if f in host]
            if common:
                self._shift[name] = all(host[f] == retail[f] for f in common)
            else:
                self._shift[name] = (self.p[ch[-1]][5] is False) if ch else None
        return self._shift[name]

    def field_at(self, name, off):
        """(retail field, host field) of class `name` at byte offset off."""
        if off is None:
            return "", ""
        retail, host = "", ""
        for u in self.chain(name):
            nm = self.p[u][0]
            retail = retail or self.checks.get(nm, {}).get(off, "")
            host = host or self.p[u][3].get(off, "")
        if off in (0, 1, 2, 3) and self.chain(name):
            host = "<vptr>" if off == 0 else "<vptr+%d>" % off
        return retail, host

    def owner(self, sym, name=None):
        """(class, how) of a free function: its symbol is a member label, or its symbol / name has the splat name
        pattern (`cX_method`, `cX__cX`, `_$_<len>cX`)."""
        if sym in self.labels:
            return self.labels[sym], "label"
        if sym.startswith("_$_"):
            n = re.sub(r"^_\$_\d*", "", sym)
            return (n, "name") if n in self.by_name else (None, None)
        for x in (sym, name or ""):   # the longest `<class>_` prefix
            cut = [i for i, ch in enumerate(x) if ch == "_" and i > 0]
            for i in reversed(cut):
                if x[:i] in self.by_name:
                    return x[:i], "name"
        return None, None


def def_index(i, call_member, def_free):
    """A call's argument index (-1: `this`) as the definition's parameter index (None: the definition's this)."""
    j = i + (1 if call_member and def_free else 0) - (1 if not call_member and not def_free else 0)
    return j if j >= 0 else None


def bind_params(M, funcs, binds):
    """The parameter sites: a tracked parameter holds a polymorphic object when its function's symbol is the class's
    member label / splat name (parameter 0 of a free function; for a splat name, not when that parameter's declared
    type already says what it holds: Scan.own_type), when a call passes such an object there through raw
    conversions only (void*, char*, an integer), or when a bound parameter is passed on to it (to a fixpoint). A
    parameter that some call also hands a plain record or a byte array is a generic routine (memset-like): its body
    is not listed; the calls that pass it a polymorphic object are, as COPY."""
    bound = collections.defaultdict(dict)   # (symbol, parameter index) -> {class: how}
    generic = set()
    by_sym = collections.defaultdict(list)
    for x in funcs.values():
        by_sym[x[0]].append(x)
        sym, name, wh, free, uses, fwd, own0 = x
        if free:
            cls, how = M.owner(sym, name)
            if cls is not None and not (how == "name" and own0):
                bound[(sym, 0)].setdefault(cls, how)
    free_of = {s: xs[0][3] for s, xs in by_sym.items()}
    callers = collections.defaultdict(list)
    for sym, i, member, cls, at in binds:
        if sym not in free_of:
            continue
        j = def_index(i, member, free_of[sym])
        if j is None:
            continue
        if cls is None:
            generic.add((sym, j))
        elif i >= 0 or M.owner(sym)[0] is None:
            bound[(sym, j)].setdefault(cls, "call")
            if at is not None:
                callers[(sym, j)].append((cls, at))
    edges = collections.defaultdict(set)
    for sym, name, wh, free, uses, fwd, _ in funcs.values():
        for j, callee, i, member in fwd:
            if callee in free_of:
                k = def_index(i, member, free_of[callee])
                if k is not None:
                    edges[(sym, j)].add((callee, k))
    todo = list(bound)
    while todo:
        k = todo.pop()
        if k in generic:
            continue
        for n in edges.get(k, ()):
            new = [c for c in bound[k] if c not in bound[n]]
            for c in new:
                bound[n][c] = "passed on"
            if new:
                todo.append(n)
    out = []
    for (sym, i), classes in bound.items():
        if (sym, i) in generic and not any(h in ("label", "name") for h in classes.values()):
            # the body must read the bytes (a view or raw use); passing it on or storing the pointer is not a copy
            if DEALLOC.search(sym) or not any(x[4].get(i, (None, []))[1] for x in by_sym.get(sym, ())):
                continue   # operator delete / free, or a body that never reads the bytes: not a copy
            for cls, (f, line, col, csym, cname, callee) in callers.get((sym, i), ()):
                out.append(("COPY", f, line, col, csym, cname, cls, "bytes", None, None,
                            "to a generic routine's param %d: %s" % (i, callee)))
            continue
        for _, name, wh, free, uses, fwd, _ in by_sym.get(sym, ()):
            if i not in uses:
                continue
            ptype, us = uses[i]
            cls = sorted(classes, key=lambda c: (classes[c] not in ("label", "name"), c))[0]
            how = "param %d %s (%s%s)" % (i, ptype, classes[cls], ", +%d classes" % (len(classes) - 1)
                                         if len(classes) > 1 else "")
            for kind, f, line, col, view, off, field in us:
                out.append((kind, f, line, col, sym, name, cls, view, off, field, how))
    return out, generic


def raw_offsets(a, root, jobs, labels, rows):
    """--offsets: judges each RAW-OFFSET site with offset_check (its own binding and the retail / host layout): an
    offset_check site on the same line of the same class family (`site`), else the class at the literal offset
    (Layout.judge, `map`); r["oc"] = same / wrong / ?, r["oc_how"] what decided it."""
    import offset_check as ocm   # offset_check imports this module: load it only here
    ojobs = [(r_, u, t if t is not None else Path(r_, u).read_text(encoding="latin-1"), lm) for r_, u, t, lm in jobs]
    L, orows = ocm.offsets(root, a.jobs, ojobs, labels)
    at = collections.defaultdict(list)
    for o in orows:
        at[(o[1], o[2])].append(o)

    def name(c):
        return c if c in L.rows else c.split("::")[-1]

    def family(x, y):
        return x == y or x in L.desc.get(y, ()) or y in L.desc.get(x, ())

    for r in rows:
        if r["kind"] != "RAW-OFFSET":
            r["oc"], r["oc_how"] = "", ""
            continue
        cls = name(r["cls"])
        hits = [o for o in at.get((r["file"], r["line"]), ()) if family(o[4], cls)]
        if hits:
            st = {o[0].rstrip("~") for o in hits}
            r["oc"] = "wrong" if "wrong" in st else "same" if st == {"same"} else "?"
            r["oc_how"] = "site " + ", ".join(sorted({"%s +0x%X %s {%s}" % (o[4], o[5], o[6] or "?", o[9])
                                                      for o in hits}))[:120]
        elif r["off"] != "":
            off = int(r["off"], 16) if r["off"].startswith("0x") else int(r["off"])
            got = L.judge(cls, off)
            r["oc"], r["oc_how"] = got[0].rstrip("~"), "map %s +%s %s" % (cls, r["off"], got[1] or "?")
        else:
            r["oc"], r["oc_how"] = "?", "no offset"


def main(a):
    root = a.root.resolve()
    plan, labels = {}, {}
    if a.drafts:
        dirs = ac.host_build.default_draft_dirs(a.draft_dir, root / "host")
        plan, labels, _ = ac.draft_plan(root, dirs)
    jobs = [(str(root), u) + plan.get(u, (None, None)) for u, dropped in ac.units(root) if not dropped]
    sites, funcs, binds, polys, calls, failed, errs = {}, {}, [], {}, {}, [], []
    boot_unit_fns = set()
    with ProcessPoolExecutor(a.jobs) as ex:
        for rel, us, uf, ub, up, uc, err in ex.map(scan, jobs, chunksize=2):
            if us is None:
                failed.append(rel)
                continue
            if err:
                errs.append(rel)
            for s in us:
                sites.setdefault((s[1], s[2], s[3], s[0]), s)
            for x in uf:
                funcs.setdefault(x[2], x)
            binds += ub
            polys.update(up)
            for sym, f, cs in uc:
                calls.setdefault(sym, set()).update(cs)
                if f in ac.BOOT_UNITS:
                    boot_unit_fns.add(sym)
    M = Model(polys, retail_checks(root))
    found, generic = bind_params(M, funcs, binds)
    for x in found:
        sites.setdefault((x[1], x[2], x[3], x[0]), x)
    _, _, fm = ac.text_facts(root)
    roots = {s for s in calls if s in ac.BOOT_SYMS or BOOT_ROOT.match(s) or any(n in s for n in ac.BOOT_NAMES)}
    roots |= boot_unit_fns
    reach, frontier = dict.fromkeys(roots, 0), sorted(roots)
    for depth in range(1, a.depth + 1):
        nxt = []
        for c in frontier:
            for callee in calls.get(c, ()):
                if callee not in reach:
                    reach[callee] = depth
                    nxt.append(callee)
        frontier = nxt
    rows = []
    for key, (kind, f, line, col, sym, name, cls, view, off, field, how) in sorted(sites.items()):
        in_fm = any(lo <= line <= hi for lo, hi in fm.get(f, ()))
        boot = sym in reach or f in ac.BOOT_UNITS
        retail, host = M.field_at(cls, off)
        sh = M.unshifted(cls)
        same = (retail == host) if off is not None and retail and host else sh
        status = "?" if how == "poly view" else "same" if same else "wrong" if same is False else "?"
        rows.append(dict(kind=kind, file=f, line=line, fn=name, sym=sym, cls=cls, view=view,
                         off="" if off is None else "0x%X" % off if off >= 0 else str(off), field=field or "",
                         retail=retail, host=host, how=how, fm=in_fm, boot=boot,
                         status=status))
    if a.offsets:
        raw_offsets(a, root, jobs, labels, rows)
    counts = collections.Counter(r["kind"] for r in rows)
    if a.count:
        print(" ".join(str(counts[k]) for k in KINDS))
        return 0
    show = [r for r in rows if not a.files or r["file"] in a.files]
    cols = ["kind", "file", "line", "fn", "sym", "cls", "view", "off", "field", "retail", "host", "how", "fm",
            "boot", "status"] + (["oc", "oc_how"] if a.offsets else [])
    if a.tsv:
        with open(a.tsv, "w") as fh:
            fh.write("\t".join(cols) + "\n")
            for r in show:
                fh.write("\t".join(str(r[c]) for c in cols) + "\n")
    if a.v:
        for r in sorted(show, key=lambda r: (KINDS.index(r["kind"]), r["file"], r["line"])):
            at = ""
            if r["off"]:
                at = " @%s%s" % (r["off"], " .%s" % r["field"] if r["field"] else "")
                if r["retail"] or r["host"]:
                    at += " (retail %s, host %s)" % (r["retail"] or "?", r["host"] or "?")
            tags = "".join([" [FM]" if r["fm"] else "", " [boot]" if r["boot"] else "",
                            "" if r["status"] == "wrong" else " [%s]" % r["status"],
                            " [offset_check %s: %s]" % (r["oc"], r["oc_how"]) if r.get("oc") else ""])
            print("%-10s %s:%d  %s  %s via %s%s%s%s" % (r["kind"], r["file"], r["line"], r["fn"], r["cls"],
                                                       r["view"], at, " {%s}" % r["how"] if r["how"] else "", tags))
    per = collections.defaultdict(list)
    for r in show:
        per[r["cls"]].append(r)
    if not a.v:
        for cls in sorted(per, key=lambda c: (-len(per[c]), c))[:40]:
            rs = per[cls]
            kc = collections.Counter(r["kind"] for r in rs)
            print("  %-28s %4d  %s  %d units, %d boot, %d FM; %d wrong, %d same, %d ?" % (
                cls, len(rs), " ".join("%s %d" % (k, kc[k]) for k in KINDS if kc[k]), len({r["file"] for r in rs}),
                sum(r["boot"] for r in rs), sum(r["fm"] for r in rs),
                *(sum(r["status"] == x for r in rs) for x in ("wrong", "same", "?"))))
        if len(per) > 40:
            print("  ... %d more classes" % (len(per) - 40))
    print("pun_check: %d units (%d with host parse errors%s), %d polymorphic classes" % (
        len(jobs), len(errs), ", %d failed" % len(failed) if failed else "", len(M.by_name)))
    st = collections.Counter(r["status"] for r in rows)
    if a.offsets:
        oc = collections.Counter(r["oc"] for r in rows if r["kind"] == "RAW-OFFSET")
        print("raw-offset by offset_check: %d same, %d wrong, %d unknown" % (oc["same"], oc["wrong"], oc["?"]))
    print("pun: %d sites (%s), %d classes, %d units; %d boot, %d FAKEMATCH; host bytes: %d wrong, %d same, %d ?" % (
        len(rows), ", ".join("%s %d" % (k, counts[k]) for k in KINDS), len({r["cls"] for r in rows}),
        len({r["file"] for r in rows}), sum(r["boot"] for r in rows), sum(r["fm"] for r in rows),
        st["wrong"], st["same"], st["?"]))
    return 0


if __name__ == "__main__":
    sys.exit(main(ARGS))
