#!/usr/bin/env python3
"""abi_check: direct calls whose declaration disagrees with the called function's definition on the i386 host.

    tools/.venv-clang/bin/python tools/pc/abi_check.py [--root DIR] [-v] [--tsv FILE] [--count] [--files F ...]
                                                           [--jobs N] [--drafts [--draft-dir D ..]] [--fnptr]

(re-executes itself under tools/.venv-clang when libclang is missing). Read-only on the fork.

Background (tools/.harness/poly/BRIEF_ABI.md): on the PS2 ints and floats travel in separate registers and an ignored
$v0 / $f0 costs nothing, so a declaration that disagrees with the definition it calls can still build byte-identical.
On i386 (cdecl, Itanium C++ ABI) every argument shares one stack, a float result comes back in x87 st(0), and a
struct result goes through a hidden pointer the callee pops (`ret $4`): the same mismatch is a host-only bug.

Every src/ unit the host links (host_build.DROPPED left out) and host/ (but host/stubs, whose HOST_STUB bodies only
abort) is parsed with libclang with the host flags (tools/pc/host_compile.py: i386, -DSKIP_ASM -DHOST). The dropped
units are parsed for their definitions only. For each direct call (a free function, a non-virtual member, a
constructor or destructor, an overloaded operator; also a C-name declaration whose asm label names a member) the
declaration the call binds to is compared with the definition of the same link symbol (the asm label, else clang's
mangled name) anywhere in the tree, both reduced to their i386 call classes:
  return  V void, I eax (<= 4-byte integer / pointer), D edx:eax (8-byte integer), X x87 st(0) (float, double),
          S<n> a record returned through the hidden pointer (all records on i386 Linux), Q<n> a vector (xmm0);
          a constructor or destructor returns V (Itanium)
  slots   the stack slots in order: the hidden result pointer first, then `this`, then the parameters: I4 / I8
          (integers, pointers, references, enums), F4 / F8 / F12 (float, double, long double), R<n> a record by
          value (n rounded to 4), a 4-byte record is I4 unless it holds a float (F4), a C++ record with a non-trivial
          copy constructor or destructor (or virtuals) goes by invisible reference (I4), Q<n> a vector
An unprototyped (K&R / implicit) declaration passes the call's arguments with the default promotions (float ->
double, small integers -> int), and so does a variadic declaration past its fixed parameters; a K&R definition
reads promoted parameters. Classes (a call can have several):
  RET-SRET    one side returns a record through the hidden pointer and the other does not (`void f_out(T* out, ..)`
              for `T f(..)`), or both do with different sizes: the callee pops 4 bytes the caller does not expect
  RET-X87     one side returns float / double and the other does not: a leaked or an empty x87 stack slot
  RET-USED    the call uses a result the definition does not return (void), or the 64-bit / 32-bit halves differ
  ARGS-SLOT   at some slot the size or the int / float class differs (every later argument is off too), or a
              prototyped float reaches a variadic definition's `...`
  ARGS-FEWER  the slots agree but the call passes fewer than the definition reads (it reads stack garbage)
  NOPROTO     ARGS-SLOT or ARGS-FEWER through an unprototyped declaration (promoted arguments)
  ARGS-MORE   more arguments than the definition reads: harmless under cdecl (counted, not fatal)
  ARGS-UNREAD the only disagreeing slots are parameters the definition's body never names (counted, not fatal)
Arguments compare by stack offset: each parameter the definition reads needs an argument of its size and class at
its offset (a slot whose size differs moves every later one). The first six classes are fatal.
Not checked (counted by reason): virtual calls (tools/pc/vslot_check.py), calls through function pointers, static
functions (they bind in their own unit), implicit members, templates, and symbols with no C definition: asm
(an INCLUDE_ASM with no C body: the host splices a draft), dropped (defined only in a dropped SDK /
runtime unit), stub (a host/stubs name), libc (declared in a system or include/sdk header, a `__` builtin, or a C
library name: the host's libc), none (defined nowhere else; a C++ name the host link cannot resolve lands here).
Calls through a constructor's C name are ctor_ret_check's class too (an i386 constructor returns nothing).

Output: one line per class (sites, symbols, files; sites in FAKEMATCH blocks; sites in boot-path functions: main,
systemInit, cAppMan / cSSXApp / cFEFlowState / cOVStateManager methods, ps2main / appman / ssxapp / feflowstate's
functions, and what they reach over direct calls within --depth calls), the unchecked counts, then
`abi: N fatal (...)`. -v lists every site (file:line, caller, symbol, the declaration's and the definition's
location and call classes); --tsv FILE writes them all. Exit 1 when a fatal class is not empty.
Options:
  --root DIR    read the sources from DIR (a full copy of the fork's src/, include/ and host/); default the fork
  --files F ..  report only the sites in these files (paths relative to the root); every unit is still parsed
  --count       print only the eight counts `sret x87 used fewer slot noproto more unread` and exit 0
  --depth N     the boot-path depth (default 2)
  --unchecked   also list the symbols with no C definition (reason, sites, symbol)
  --drafts      the host drafts define what the fork leaves as asm: each no-C function of
                tools/pc/data/no_c_functions.tsv (its unit not dropped) whose INCLUDE_ASM site has no C body gets
                its draft spliced at the site, as tools/pc/host_build.py picks and splices them (--draft-dir dirs
                first, then the root's host/drafts: host_build.default_draft_dirs), and the unit is parsed with the
                host flags.
                A draft's definitions count only where src/ has none; a draft with host parse errors in its lines
                defines nothing (host_build leaves it out). Its own calls are checked too (sites at the draft file's
                line; a stale func_XXXXXXXX callee resolves through notes/renames).
  --draft-dir D fixed draft copies tried first, in order (repeatable, as host_build's)
  --fnptr       calls through function pointers, against the functions C stores in them (a second block of the
                same classes). A store is a C conversion of a function name to a pointer: a table's or variable's
                initialiser, a struct initialiser's field, an assignment (`p = f`, `tab[i] = &f`, `s->fn = f`), a call
                argument, a return. Each lands under a key: a variable by link symbol (asm-label aliases are one
                table; statics and locals per file), a struct field (record, field; a table of structs keys its
                elements' fields), a parameter (function, index), a function's result. A pointer value copied from
                one key to another (`s->fn = cb`, `CODANew[0] = allocFunc` with an int parameter) joins their stored
                functions. Each call through a keyed pointer passes the pointer type's slots (an unprototyped one:
                its promoted arguments) and is compared with every function that can reach it, as a direct call is
                (`fnptr calls`, fatal). The stores no call reaches are compared by their pointer type alone (`fnptr
                stores`, not fatal: a carrier type such as `void (*)(void)` is cast back before its call, out of
                sight). Unchecked (counted): calls with no key, keys with no C store (`asm-data`: the variable has no
                C definition, a splat table), functions converted to an integer or void* (`opaque`).
                --count then prints 24 counts: the direct eight, the fnptr calls' and the fnptr stores'.
  An unused `this` (a non-static method whose body names no member and no `this`) counts as an unread slot.
"""
import argparse
import collections
import os
import re
import sys
from concurrent.futures import ProcessPoolExecutor
from pathlib import Path

sys.path.insert(0, str(Path(__file__).absolute().parent))
from paths import CLANG_HINT, CLANG_PY, DATA, FORK, WS, renamed, site_regex  # noqa: E402  (tools/pc/paths.py)
CLASSES = ["RET-SRET", "RET-X87", "RET-USED", "ARGS-FEWER", "ARGS-SLOT", "NOPROTO", "ARGS-MORE", "ARGS-UNREAD"]
FATAL = CLASSES[:6]
NODEF = ("asm", "dropped", "stub", "libc", "none")
REASONS = ["virtual", "pointer", "internal", "implicit", "template"] + list(NODEF)
ASSIGN = 22  # CXBinaryOperator_Assign (clang-c/Index.h, LLVM 17+)
ARG_CLASSES = {"ARGS-FEWER", "ARGS-SLOT", "NOPROTO", "ARGS-MORE", "ARGS-UNREAD"}


def cli():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter,
                                 usage=argparse.SUPPRESS)
    ap.add_argument("--root", type=Path, default=FORK)
    ap.add_argument("--files", nargs="*")
    ap.add_argument("--tsv", type=Path)
    ap.add_argument("--count", action="store_true")
    ap.add_argument("--depth", type=int, default=2)
    ap.add_argument("-v", action="store_true")
    ap.add_argument("--unchecked", action="store_true")
    ap.add_argument("--jobs", type=int, default=min(24, os.cpu_count() or 4))
    ap.add_argument("--drafts", action="store_true")
    ap.add_argument("--draft-dir", type=Path, action="append")
    ap.add_argument("--fnptr", action="store_true")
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
import ctor_ret_check as crc  # noqa: E402  (the host parse, the result-used walk)
import host_build  # noqa: E402  (DROPPED, the draft choice and splice)

K = ci.CursorKind
T = ci.TypeKind
FUNCS = (K.FUNCTION_DECL, K.CXX_METHOD, K.CONSTRUCTOR, K.DESTRUCTOR)
RECS = (K.CLASS_DECL, K.STRUCT_DECL, K.UNION_DECL)
INTS = crc.INT | {T.ENUM}
ARRS = {T.CONSTANTARRAY, T.INCOMPLETEARRAY, T.VARIABLEARRAY, T.DEPENDENTSIZEDARRAY}
# a pointer value's expression (its key copied to the context's: an edge)
VALUE = {K.DECL_REF_EXPR, K.MEMBER_REF_EXPR, K.ARRAY_SUBSCRIPT_EXPR, K.UNEXPOSED_EXPR, K.PAREN_EXPR,
         K.CSTYLE_CAST_EXPR, K.CXX_STATIC_CAST_EXPR, K.CXX_REINTERPRET_CAST_EXPR}
# fm_audit.BLOCK: the comment lines above an INCLUDE_ASM, the line, and its `#ifdef SKIP_ASM ... #endif` body
BLOCK = re.compile(r'^(?P<marker>(?://[^\n]*\n)*)INCLUDE_ASM\("(?P<unit>[^"]+)",\s*(?P<sym>[\w$]+)\);[ \t]*\n'
                   r'#ifdef SKIP_ASM\n(?P<body>.*?)^#endif[ \t]*\n', re.M | re.S)
ASM_ONLY = re.compile(r'^INCLUDE_ASM\("[^"]+",\s*([\w$]+)\);[ \t]*\n(?!#ifdef SKIP_ASM)', re.M)
LIBC = set("memset memcpy memmove memcmp memchr strcpy strncpy strlen strcmp strncmp strcat strncat strchr strrchr "
           "strstr strtok abs labs sprintf vsprintf printf atoi atof strtol strtoul toupper tolower qsort rand srand "
           "malloc free calloc realloc strcasecmp strncasecmp".split())
# the boot path (notes/port/HOST_BUILD.md step 2): these units' functions, these symbols and these classes' methods,
# and what they reach over direct calls within --depth calls (virtual calls are not followed)
BOOT_UNITS = {"src/bx/ps2main.cpp", "src/bx/appman.cpp", "src/main/ssxapp.cpp", "src/main/ssxapp2.cpp",
              "src/fe/feflowstate.cpp"}
BOOT_SYMS = {"main", "systemInit"}
BOOT_NAMES = ("cAppMan", "cSSXApp", "cFEFlowState", "cOVStateManager")
STUB = re.compile(r'^HOST_STUB\("\w+",\s*(\w+)\)', re.M)


# --- call classes (worker side) -----------------------------------------------------------------------------------

def is_dropped(rel):
    return rel.startswith("src/") and rel[4:].rsplit(".", 1)[0] in host_build.DROPPED


class Sig:
    """A function's i386 call classes: ret, slots (with the hidden result pointer and `this`), variadic, noproto."""
    __slots__ = ("ret", "slots", "variadic", "noproto", "text", "unread")

    def __init__(self, ret, slots, variadic, noproto, text):
        self.ret, self.slots, self.variadic, self.noproto, self.text = ret, tuple(slots), variadic, noproto, text
        self.unread = frozenset()   # (a definition's) slots of parameters its body never names

    def key(self):
        return (self.ret, self.slots, self.variadic, self.noproto)

    def show(self):
        return "%s(%s%s)" % (self.ret, ",".join(self.slots), ",..." if self.variadic else "")


class AbiScan(crc.Scan):
    def __init__(self, root, rel, text, defs_only, opts):
        self.defs_only = defs_only
        self.fdefs, self.sites, self.skips = [], [], []
        self.stores, self.fpcalls, self.vardefs, self.edges = [], [], set(), set()
        self.fnptr = opts.get("fnptr", False)
        self.lmap = opts.get("lmap") or []          # the spliced drafts: (INCLUDE_ASM line, lines added, label, map)
        self.labels = {x[2] for x in self.lmap}
        self.caller = None
        self.memo = {}
        crc._W.setdefault("abi_seen", set())
        crc._W.setdefault("rec", {})
        super().__init__(root, rel, text)
        self.derr = collections.Counter()           # host parse errors per draft
        if self.lmap:
            for dg in self.tu.diagnostics:
                if dg.severity >= ci.Diagnostic.Error and dg.location.file is not None \
                        and dg.location.file.name.endswith(self.rel):
                    f, _ = self.remap(dg.location.line)
                    if f != self.rel:
                        self.derr[f] += 1
            self.errors -= sum(self.derr.values())

    # --- drafts: a spliced unit's lines map back to the unit's and the draft files' lines
    def remap(self, line):
        shift = 0
        for inc, n, label, cmap in self.lmap:
            if line <= inc:
                break
            if line <= inc + n:
                i = line - inc - 2   # the #ifdef SKIP_ASM line, then the draft's lines
                return label, (cmap[i] if 0 <= i < len(cmap) else 0)
            shift += n
        return self.rel, line - shift

    def where(self, c):
        f, line = super().where(c)
        if f == self.rel and self.lmap:
            return self.remap(line)
        return f, line

    # the declarations: definitions are recorded, their bodies walked for calls (header ones once per worker)
    def walk_decls(self, c):
        seen = crc._W["abi_seen"]
        for ch in c.get_children():
            k = ch.kind
            if k in (K.NAMESPACE, K.LINKAGE_SPEC, K.UNEXPOSED_DECL):
                self.walk_decls(ch)
                continue
            f, line = self.where(ch)
            if f is None:
                continue
            key = (f, line, ch.spelling, k.value)
            in_header = f != self.rel and f not in self.labels
            if k in RECS:
                if in_header:
                    if key in seen:
                        continue
                    seen.add(key)
                self.walk_decls(ch)
            elif k in FUNCS and ch.is_definition():
                if in_header:
                    if key in seen:
                        continue
                    seen.add(key)
                self.define(ch, f, line)
                if not self.defs_only:
                    self.caller = ch
                    self.visit(ch, False)
                    self.caller = None
            elif k == K.VAR_DECL and not self.defs_only and not in_header:
                self.visit(ch, False)   # a global's initialiser (constructor calls, function pointer stores)
            if k == K.VAR_DECL and self.fnptr and ch.is_definition():
                self.vardefs.add(self.var_key(ch))

    def define(self, d, f, line):
        sym = crc.symbol(d)
        if not sym or self.templated(d):
            return
        scope = self.rel if d.linkage == ci.LinkageKind.INTERNAL else None
        self.fdefs.append((sym, scope, self.sig(d), "%s:%d" % (f, line), is_dropped(self.rel), f in self.labels))

    @staticmethod
    def templated(d):
        p = d.semantic_parent
        if d.kind == K.FUNCTION_TEMPLATE:
            return True
        pattern = ci.conf.lib.clang_getSpecializedCursorTemplate(d)   # None unless a template specialization
        if pattern is not None and not pattern.kind.is_invalid():
            return True
        return p is not None and p.kind in RECS and p.type.get_num_template_arguments() > 0

    # --- classes
    def record_info(self, t):
        """(nontrivial for calls, holds a float) of a record type."""
        key = t.spelling
        rec = crc._W["rec"]
        if key in rec:
            return rec[key]
        rec[key] = (False, False)   # recursion guard
        d = t.get_declaration()
        nontriv = flt = False
        for ch in d.get_children():
            k = ch.kind
            if self.cpp and (k == K.DESTRUCTOR or (k == K.CONSTRUCTOR and ch.is_copy_constructor())
                             or (k == K.CXX_METHOD and ch.is_virtual_method())):
                nontriv = True
            elif k == K.CXX_BASE_SPECIFIER:
                bt = ch.type.get_canonical()
                n, fl = self.record_info(bt) if bt.kind == T.RECORD else (False, False)
                nontriv |= n or bool(ci.conf.lib.clang_isVirtualBase(ch))
                flt |= fl
            elif k == K.FIELD_DECL:
                ft = ch.type.get_canonical()
                while ft.kind in ARRS:
                    ft = ft.element_type.get_canonical()
                if ft.kind in crc.FLT:
                    flt = True
                elif ft.kind == T.RECORD:
                    n, fl = self.record_info(ft)
                    nontriv |= n
                    flt |= fl
        rec[key] = (nontriv, flt)
        return rec[key]

    def rclass(self, t):
        t = t.get_canonical()
        k, sz = t.kind, t.get_size()
        if k == T.VOID:
            return "V"
        if k in crc.FLT:
            return "X"
        if k == T.RECORD:
            return "S%d" % sz if sz >= 0 else "S?"
        if k == T.VECTOR:
            return "Q%d" % sz
        if k == T.MEMBERPOINTER:
            return "D" if sz == 8 else "I"
        if k in crc.PTR:
            return "I"   # (sizeof a reference type is its referent's)
        if k in INTS:
            return "D" if sz == 8 else "I"
        return "?"

    def aclass(self, t, promote=False):
        t = t.get_canonical()
        k, sz = t.kind, t.get_size()
        if k in crc.FLT:
            return "F8" if promote and sz == 4 else "F%d" % sz
        if k == T.RECORD:
            if sz < 0:
                return "?"
            nontriv, flt = self.record_info(t)
            if nontriv:
                return "I4"   # by invisible reference
            if sz <= 4:
                return "F4" if flt and sz == 4 else "I4"
            return "R%d" % ((sz + 3) & ~3)
        if k == T.VECTOR:
            return "Q%d" % sz
        if k == T.MEMBERPOINTER:
            return "R8" if sz == 8 else "I4"
        if k in crc.PTR:
            return "I4"
        if k in INTS:
            return "I8" if sz == 8 else "I4"
        return "?"

    def sig(self, d):
        h = d.hash
        if h in self.memo:
            return self.memo[h]
        t = d.type
        xtor = d.kind in (K.CONSTRUCTOR, K.DESTRUCTOR)
        ret = "V" if xtor else self.rclass(t.get_result())
        slots = ["I4"] if ret.startswith("S") else []
        if xtor or (d.kind == K.CXX_METHOD and not d.is_static_method()):
            slots.append("I4")
        noproto = t.kind == T.FUNCTIONNOPROTO
        if noproto:   # a K&R definition reads promoted parameters (a declaration has none)
            slots += [self.aclass(a.type, True) for a in d.get_arguments()]
        else:
            slots += [self.aclass(a) for a in t.argument_types()]
        variadic = t.kind == T.FUNCTIONPROTO and t.is_function_variadic()
        text = t.spelling
        if d.kind in (K.CXX_METHOD, K.CONSTRUCTOR, K.DESTRUCTOR):
            text = "%s::%s %s" % (d.semantic_parent.spelling, d.spelling, text)
        s = Sig(ret, slots, variadic, noproto, text)
        if d.is_definition():   # the slots of the parameters the body never names (and an unused `this`)
            params = list(d.get_arguments())
            body = list(d.walk_preorder())
            named = {n.referenced.hash for n in body
                     if n.kind == K.DECL_REF_EXPR and n.referenced is not None and n.referenced.kind == K.PARM_DECL}
            first = len(slots) - len(params)
            s.unread = frozenset(first + i for i, p in enumerate(params) if p.hash not in named)
            if d.kind == K.CXX_METHOD and not d.is_static_method() and not any(
                    n.kind in (K.CXX_THIS_EXPR, K.MEMBER_REF_EXPR)
                    or (n.kind == K.CALL_EXPR and n.referenced is not None and n.referenced.kind == K.CXX_METHOD)
                    for n in body):
                s.unread |= {first - 1}
        self.memo[h] = s
        return s

    def tsig(self, t):
        """The call classes of a function or function pointer type, else None."""
        t = t.get_canonical()
        if t.kind in (T.POINTER, T.LVALUEREFERENCE):
            t = t.get_pointee().get_canonical()
        if t.kind not in (T.FUNCTIONPROTO, T.FUNCTIONNOPROTO):
            return None
        ret = self.rclass(t.get_result())
        slots = ["I4"] if ret.startswith("S") else []
        noproto = t.kind == T.FUNCTIONNOPROTO
        if not noproto:
            slots += [self.aclass(a) for a in t.argument_types()]
        return Sig(ret, slots, not noproto and t.is_function_variadic(), noproto, t.spelling)

    # --- function pointers: what a pointer is (its key), the functions stored in it, the calls through it
    def var_key(self, d):
        if d.linkage == ci.LinkageKind.EXTERNAL:
            return ("var", None, crc.symbol(d))
        if d.linkage == ci.LinkageKind.INTERNAL:   # (per unit; a header's statics by the header: same text)
            return ("var", self.where(d)[0], crc.symbol(d))
        return ("local",) + self.where(d) + (d.spelling,)

    def fn_key(self, kind, d, *rest):
        return (kind, self.where(d)[0] if d.linkage == ci.LinkageKind.INTERNAL else None, crc.symbol(d)) + rest

    def key_of(self, e, callee):
        """The key of a pointer expression: a variable, a field, a parameter, a function's result (else None)."""
        while e.kind in crc.THRU or e.kind == K.ARRAY_SUBSCRIPT_EXPR or (callee and e.kind == K.UNARY_OPERATOR):
            kids = list(e.get_children())
            if not kids:
                return None
            e = kids[0]
        d = e.referenced
        if d is None:
            return None
        if e.kind == K.DECL_REF_EXPR and d.kind == K.VAR_DECL:
            return self.var_key(d)
        if e.kind == K.DECL_REF_EXPR and d.kind == K.PARM_DECL:
            fn = d.semantic_parent
            if fn is None or fn.kind not in FUNCS:
                return None
            names = [a.spelling for a in fn.get_arguments()]
            return self.fn_key("param", fn, names.index(d.spelling)) if d.spelling in names else None
        if e.kind == K.MEMBER_REF_EXPR and d.kind == K.FIELD_DECL:
            return ("field", rec_name(d.semantic_parent.type), d.spelling)
        if e.kind == K.CALL_EXPR and d.kind in FUNCS:
            return self.fn_key("return", d)
        return None

    @staticmethod
    def fnref(c):
        """The function a designator chain names (f, &f, (T)f, (f)), else None."""
        while True:
            k = c.kind
            if k == K.DECL_REF_EXPR:
                d = c.referenced
                if d is not None and (d.kind == K.FUNCTION_DECL or (d.kind == K.CXX_METHOD and d.is_static_method())):
                    return d
                return None
            if k not in crc.THRU and k != K.UNARY_OPERATOR:
                return None
            kids = list(c.get_children())
            if len(kids) != 1:
                return None
            c = kids[0]

    def kid_ctx(self, c, k, kids, ctx):
        """Each child's store context: the key a function converted there is stored under."""
        n = len(kids)
        if k == K.CALL_EXPR:
            out = [None] * n
            if n:
                out[0] = "callee"
            d = c.referenced
            if d is not None and d.kind in FUNCS and not d.spelling.startswith("operator"):
                args = {a.hash: i for i, a in enumerate(c.get_arguments())}
                out = [self.fn_key("param", d, args[ch.hash]) if ch.hash in args else x for ch, x in zip(kids, out)]
            return out
        if k == K.VAR_DECL:
            return [self.var_key(c)] * n
        if k == K.BINARY_OPERATOR and n == 2 and crc._W["binop"](c) == ASSIGN:
            return [None, self.key_of(kids[0], False)]
        if k in crc.THRU:
            return [ctx] * n
        if k == K.CONDITIONAL_OPERATOR and n == 3:
            return [None, ctx, ctx]
        if k == K.INIT_LIST_EXPR and isinstance(ctx, tuple):
            t = c.type.get_canonical()
            if t.kind == T.RECORD:   # a struct's initialiser: its elements are its fields (unless braces are elided)
                fields = [x for x in t.get_declaration().get_children() if x.kind == K.FIELD_DECL]
                if n <= len(fields):
                    return [("field", rec_name(t), x.spelling) for x in fields[:n]]
            return [ctx] * n
        if k == K.RETURN_STMT and self.caller is not None:
            return [self.fn_key("return", self.caller)] * n
        return [None] * n

    def store(self, c, fn, ctx):
        f, line = self.where(c)
        if f is None or self.templated(fn):
            return
        caller = crc.symbol(self.caller) if self.caller is not None else ""
        df, dl = self.where(fn)
        scope = self.rel if fn.linkage == ci.LinkageKind.INTERNAL else None
        self.stores.append(((f, line, c.location.column), ctx if isinstance(ctx, tuple) else None, self.tsig(c.type),
                            crc.symbol(fn), scope, fn.spelling, "%s:%s" % (df, dl), c.type.spelling, caller,
                            self.caller.spelling if self.caller else "", self.rel))

    def visit(self, c, disc, ctx=None):
        k = c.kind
        if self.fnptr and ctx != "callee" and (k == K.DECL_REF_EXPR or k in crc.THRU or k == K.UNARY_OPERATOR):
            fn = self.fnref(c)
            if fn is not None:
                self.store(c, fn, ctx)
                return
        if self.fnptr and isinstance(ctx, tuple) and k in VALUE:   # a pointer value copied: an edge between keys
            src = self.key_of(c, False)
            if src is not None and src != ctx and (src[0] == "param" or self.tsig(c.type) is not None):
                self.edges.add((src, ctx))
        kids = list(c.get_children())
        if k == K.CALL_EXPR:
            self.call(c, disc)
            flags = [False] * len(kids)
        elif k in crc.THRU:
            flags = [disc] * len(kids)
        elif k == K.BINARY_OPERATOR and len(kids) == 2 and crc._W["binop"](c) == crc.COMMA:
            flags = [True, disc]
        elif k == K.CONDITIONAL_OPERATOR and len(kids) == 3:
            flags = [False, disc, disc]
        else:
            flags = self.is_stmt_parent(c, kids) or [False] * len(kids)
        ctxs = self.kid_ctx(c, k, kids, ctx) if self.fnptr else [None] * len(kids)
        for ch, d, x in zip(kids, flags, ctxs):
            self.visit(ch, d, x)

    def fpcall(self, c, key, disc):
        kids = list(c.get_children())
        p = self.tsig(kids[0].type) if kids else None
        k = self.key_of(kids[0], True) if kids else None
        args = list(c.get_arguments())
        aslots = None   # what the call passes: the prototype's slots, else the promoted arguments
        if p is not None:
            nfixed = 0 if p.noproto else len(p.slots) - (1 if p.ret.startswith("S") else 0)
            aslots = tuple(p.slots if not p.noproto else (["I4"] if p.ret.startswith("S") else []))
            if p.noproto or p.variadic:
                aslots += tuple(self.aclass(a.type, True) for a in args[nfixed:])
        caller = crc.symbol(self.caller) if self.caller is not None else ""
        self.fpcalls.append((key, k, p, aslots, not disc, caller, self.caller.spelling if self.caller else "",
                             self.rel, kids[0].type.spelling if kids else ""))

    # --- calls
    def call(self, c, disc):
        f, line = self.where(c)
        if f is None:
            return
        key = (f, line, c.location.column)
        d = c.referenced
        if d is None or d.kind in (K.VAR_DECL, K.FIELD_DECL, K.PARM_DECL):
            self.skips.append((key, "pointer"))
            if self.fnptr:
                self.fpcall(c, key, disc)
            return
        if d.kind not in FUNCS:
            self.skips.append((key, "template" if d.kind == K.FUNCTION_TEMPLATE else "pointer"))
            return
        sym = crc.symbol(d)
        if d.kind == K.CXX_METHOD and d.is_virtual_method():
            self.skips.append((key + (sym,), "virtual"))
            return
        p = d.semantic_parent
        if d.kind != K.FUNCTION_DECL and p is not None and d.location == p.location:
            self.skips.append((key + (sym,), "implicit"))
            return
        if not sym or self.templated(d):
            self.skips.append((key + (sym,), "template"))
            return
        if d.linkage == ci.LinkageKind.INTERNAL:
            self.skips.append((key + (sym,), "internal"))
            return
        s = self.sig(d)
        dslots = s.slots
        if s.noproto:   # what the call passes, promoted (an unprototyped declaration is a free C function)
            dslots = tuple((["I4"] if s.ret.startswith("S") else [])
                           + [self.aclass(a.type, True) for a in c.get_arguments()])
        elif s.variadic:   # and past a variadic declaration's fixed parameters
            nfixed = len(list(d.type.argument_types()))
            dslots += tuple(self.aclass(a.type, True) for a in list(c.get_arguments())[nfixed:])
        df, dl = self.where(d)
        caller = crc.symbol(self.caller) if self.caller is not None else ""
        self.sites.append((key + (sym,), self.rel, sym, d.spelling, "%s:%s" % (df, dl), s.ret, dslots, s.noproto,
                           s.variadic, s.text, not disc, caller, self.caller.spelling if self.caller else ""))


def rec_name(t):
    return re.sub(r"^(struct|union|class) ", "", t.get_canonical().spelling)


def scan(job):
    root, rel, defs_only, opts = job
    text = opts.get("text") or (Path(root) / rel).read_text(encoding="latin-1")
    try:
        s = AbiScan(Path(root), rel, text, defs_only, opts)
    except ci.TranslationUnitLoadError as e:
        return rel, None, None, None, str(e), None
    return rel, s.fdefs, s.sites, s.skips, s.errors, (s.stores, s.fpcalls, s.vardefs, s.derr, s.edges)


# --- comparing ----------------------------------------------------------------------------------------------------

def same(a, b):
    return a == b or (a is not None and (a == "?" or b == "?"))


def compare(dret, dslots, dnoproto, used, f: Sig):
    """-> the classes of one call against the definition."""
    out = []
    fr = f.ret
    if dret.startswith("S") or fr.startswith("S"):
        if dret != fr:
            out.append("RET-SRET")
    elif (dret == "X") != (fr == "X"):
        out.append("RET-X87")
    elif used and dret != "V" and dret != "?" and fr != "?" and (fr == "V" or dret != fr):
        out.append("RET-USED")
    # by stack offset: each parameter the definition reads must find an argument of its size and class there
    at, dend = {}, 0
    for s in dslots:
        at[dend] = s
        dend += size(s)
    slot = fewer = unread = False
    off = 0
    for j, s in enumerate(f.slots):
        if not same(at.get(off), s):
            if j in f.unread:
                unread = True
            elif off >= dend:
                fewer = True
            else:
                slot = True
        off += size(s)
    if f.variadic and any(at.get(o) == "F4" for o in at if o >= off):
        slot = True   # a prototyped float where va_arg reads a double
    if slot:
        out.append("NOPROTO" if dnoproto else "ARGS-SLOT")
    elif fewer:
        out.append("NOPROTO" if dnoproto else "ARGS-FEWER")
    elif unread:
        out.append("ARGS-UNREAD")
    elif dend > off and not f.variadic:
        out.append("ARGS-MORE")
    return out


def size(s):
    return int(s[1:]) if s and s[1:].isdigit() else 4


def units(root: Path):
    out = []
    for top in ("src", "host", "pc"):     # not host/drafts: spliced into their units (--drafts)
        for p in sorted((root / top).rglob("*")):
            rel = str(p.relative_to(root))
            if p.suffix in (".c", ".cpp") and not rel.startswith(("host/stubs/", "host/drafts/")):
                out.append((rel, is_dropped(rel)))
    return out


def text_facts(root: Path):
    """(asm-only symbols, stub names, {file: [(first, last) line of each FAKEMATCH block]})."""
    asm, stubs, fm = set(), set(), {}
    for top in ("src", "include"):
        for p in (root / top).rglob("*"):
            if p.suffix not in (".c", ".cpp", ".h", ".inc"):
                continue
            text = p.read_text(encoding="latin-1")
            if "INCLUDE_ASM" not in text:
                continue
            asm.update(ASM_ONLY.findall(text))
            for m in BLOCK.finditer(text):
                if "FAKEMATCH" in m.group("marker") or "FAKEMATCH" in m.group("body"):
                    a = text.count("\n", 0, m.start()) + 1
                    fm.setdefault(str(p.relative_to(root)), []).append((a, a + m.group(0).count("\n")))
    for p in (root / "host/stubs").glob("*.c"):
        stubs.update(STUB.findall(p.read_text(encoding="latin-1")))
    return asm, stubs, fm


def cand_map(raw, cand):
    """The draft file's line of each line of its candidate text (host_build.candidate drops some lines)."""
    rl, out, i = raw.splitlines(), [], 0
    for c in cand.splitlines():
        j = i
        while j < len(rl) and rl[j].strip() != c.strip():
            j += 1
        out.append(j + 1 if j < len(rl) else 0)
        i = j + 1 if j < len(rl) else i
    return out


def draft_plan(root: Path, dirs):
    """-> ({unit file: (text with the drafts spliced, line map)}, {draft label: symbol}, what was not spliced)."""
    noc = {}
    for ln in (DATA / "no_c_functions.tsv").read_text().splitlines()[1:]:
        f = ln.split("\t")
        noc[f[0]] = f[1]
    by_unit, stats, labels = collections.defaultdict(dict), collections.Counter(), {}
    for sym, unit in sorted(noc.items()):
        p = host_build.draft_path(sym, dirs)
        if unit in host_build.DROPPED:
            stats["dropped unit"] += 1
        elif p is None:
            stats["no draft"] += 1
        else:
            by_unit[unit][sym] = p
    plan = {}
    for unit, d in sorted(by_unit.items()):
        src = next((f"src/{unit}{e}" for e in (".cpp", ".c") if (root / f"src/{unit}{e}").exists()), None)
        if src is None:
            stats["no unit"] += len(d)
            continue
        text = (root / src).read_text(encoding="latin-1")
        items = []
        for sym, p in d.items():
            m = site_regex(unit, sym).search(text)
            if not m:
                stats["no site"] += 1
            elif m.group("body"):
                stats["C in src"] += 1
            else:
                items.append((m.end("inc"), sym, p))
        out, pos, lmap, shift = [], 0, [], 0
        for end, sym, p in sorted(items):   # as host_build.splice: the INCLUDE_ASM line, then #ifdef SKIP_ASM ..
            raw = p.read_text(encoding="latin-1")
            cand = host_build.candidate(raw)
            ins = "#ifdef SKIP_ASM\n" + cand + "#endif\n"
            out += [text[pos:end], ins]
            pos = end
            label = str(p.relative_to(WS)) if p.is_relative_to(WS) else str(p)
            lmap.append((text.count("\n", 0, end) + shift, ins.count("\n"), label, cand_map(raw, cand)))
            labels[label] = sym
            shift += ins.count("\n")
        if items:
            plan[src] = ("".join(out) + text[pos:], lmap)
    return plan, labels, stats


def main(a):
    root = a.root.resolve()
    plan, labels, dstats = ({}, {}, collections.Counter())
    if a.drafts:
        plan, labels, dstats = draft_plan(root, host_build.default_draft_dirs(a.draft_dir, root / "host"))
    jobs = []
    for u, d in units(root):
        opts = {"fnptr": a.fnptr}
        if u in plan:
            opts["text"], opts["lmap"] = plan[u]
        jobs.append((str(root), u, d, opts))
    defs = collections.defaultdict(dict)   # (sym, scope) -> {where: (Sig, dropped, from a draft)}
    sites, skips, failed, errs = {}, {}, [], []
    stores, fpcalls, vardefs, derr, edges = {}, {}, set(), collections.Counter(), set()
    with ProcessPoolExecutor(a.jobs) as ex:
        for rel, ud, us, uk, err, fp in ex.map(scan, jobs, chunksize=2):
            if ud is None:
                failed.append(rel)
                continue
            if err and not is_dropped(rel):
                errs.append(rel)
            for sym, scope, sig, where, dropped, draft in ud:
                defs[(sym, scope)].setdefault(where, (sig, dropped, draft))
            for s in us:
                sites.setdefault(s[0], s)
            for key, why in uk:
                skips.setdefault(key, why)
            st, fc, vd, de, ed = fp
            edges |= ed
            for s in st:
                stores.setdefault(s[0] + (s[3],), s)
            for c in fc:
                fpcalls.setdefault(c[0], c)
            vardefs |= vd
            derr.update(de)
    bad = set(derr)   # drafts with host parse errors: host_build leaves them out
    sites = {k: v for k, v in sites.items() if k[0] not in bad}
    stores = {k: v for k, v in stores.items() if k[0] not in bad}
    fpcalls = {k: v for k, v in fpcalls.items() if k[0] not in bad}
    asm, stubs, fm = text_facts(root)
    graph = collections.defaultdict(set)
    for s in sites.values():
        graph[s[11]].add(s[2])
    roots = {sym for (sym, scope), ws in defs.items()
             if sym in BOOT_SYMS or any(n in sym for n in BOOT_NAMES)
             or any(w.split(":")[0] in BOOT_UNITS for w in ws)}
    reach, frontier = dict.fromkeys(roots, 0), sorted(roots)
    for depth in range(1, a.depth + 1):
        nxt = []
        for c in frontier:
            for callee in graph.get(c, ()):
                if callee not in reach:
                    reach[callee] = depth
                    nxt.append(callee)
        frontier = nxt
    conflicts = set()

    def resolve(sym, scope, dwhere, at):
        """-> (definition's location, its Sig, None), or (None, None, why there is none)."""
        cand = defs.get((sym, scope))
        if not cand and at in labels and re.fullmatch(r"func_[0-9A-F]{8}", sym) and renamed(sym) != sym:
            sym = renamed(sym)   # a draft older than the callee's name (host_build renames it by address)
            cand = defs.get((sym, scope))
        cand = {w: v for w, v in (cand or {}).items() if w.rsplit(":", 1)[0] not in bad}
        if not cand:
            return None, None, ("asm" if sym in asm else "stub" if sym in stubs else
                                "libc" if dwhere.startswith(("None", "include/sdk/")) or sym.startswith("__")
                                or sym in LIBC else "none")
        live = {w: v for w, v in cand.items() if not v[1]}
        live = {w: v for w, v in live.items() if not v[2]} or live   # a draft defines only what src/ doesn't
        if not live:
            return None, None, "libc" if sym in LIBC else "dropped"
        if len({v[0].key() for v in live.values()}) > 1:
            conflicts.add(sym)
        fwhere = sorted(live)[0]
        return fwhere, live[fwhere][0], None

    def row(c, f, line, unit, cname, sym, name, dwhere, fwhere, dsig, fsig, dtext, used, caller, via):
        in_fm = any(lo <= line <= hi for lo, hi in fm.get(f, ()))
        return (c, f, line, unit, cname, sym, name, dwhere, fwhere, dsig, fsig.show(), dtext, fsig.text, used, in_fm,
                caller in reach, via)

    unchecked = collections.Counter(skips.values())
    nodef = collections.Counter()   # (reason, symbol) of the sites with no C definition
    found = []
    for key, (_, unit, sym, name, dwhere, dret, dslots, dnoproto, dvar, dtext, used, caller, cname) \
            in sorted(sites.items()):
        fwhere, fsig, why = resolve(sym, None, dwhere, key[0])
        if fsig is None:
            unchecked[why] += 1
            nodef[(why, sym)] += 1
            continue
        for c in compare(dret, dslots, dnoproto, used, fsig):
            found.append(row(c, key[0], key[1], unit, cname, sym, name, dwhere, fwhere,
                             "%s(%s)" % (dret, ",".join(dslots)), fsig, dtext, used, caller,
                             "draft" if key[0] in labels else "direct"))
    fpfound, stfound, fpun, ncompared = [], [], collections.Counter(), 0
    if a.fnptr:
        direct = collections.defaultdict(dict)   # key -> {(symbol, scope): store}
        for s in sorted(stores.values(), key=lambda s: s[0]):
            if s[1] is not None:
                direct[s[1]].setdefault((s[3], s[4]), s)
        into = collections.defaultdict(set)   # key -> the keys whose pointer values are copied into it
        for src, dst in edges:
            into[dst].add(src)
        memo = {}

        def reached(k):
            """-> {(symbol, scope): store} of the functions a pointer under key k can hold."""
            if k not in memo:
                seen, todo, out = {k}, [k], {}
                while todo:
                    x = todo.pop()
                    for kk, v in direct.get(x, {}).items():
                        out.setdefault(kk, v)
                    for y in into.get(x, ()):
                        if y not in seen:
                            seen.add(y)
                            todo.append(y)
                memo[k] = out
            return memo[k]
        covered = set()
        for site, (_, key, p, aslots, used, caller, cname, unit, ptype) in sorted(fpcalls.items()):
            if p is None or key is None:   # (no function type: a constructor temporary, a member pointer call)
                fpun["unkeyed" if p is not None else "not a pointer"] += 1
                continue
            st = reached(key)
            if not st:
                fpun["asm-data" if key[0] == "var" and key not in vardefs else "nostore"] += 1
                continue
            ncompared += 1
            for (sym, scope), s in sorted(st.items()):
                covered.add(s[0] + (s[3],))
                fwhere, fsig, why = resolve(sym, scope, s[6], s[0][0])
                if fsig is None:
                    fpun["stored " + why] += 1
                    continue
                for c in compare(p.ret, aslots, p.noproto, used, fsig):
                    fpfound.append(row(c, site[0], site[1], unit, cname, sym, s[5], "%s:%d" % s[0][:2], fwhere,
                                       "%s(%s)" % (p.ret, ",".join(aslots)), fsig, ptype, used, caller, "call"))
        # the stores no call reaches: the pointer type against the definition (the return classes, and the
        # arguments of a prototyped pointer). Not fatal: a carrier type (`void (*)(void)`) is cast back before
        # its call, and the call (raw offsets, asm) is out of sight
        for k, s in sorted(stores.items()):
            site, key, p, sym, scope, name, dwhere, ptype, caller, cname, unit = s
            if k in covered:
                continue
            if p is None:
                fpun["opaque"] += 1
                continue
            fwhere, fsig, why = resolve(sym, scope, dwhere, site[0])
            if fsig is None:
                continue
            deferred = p.noproto or p.variadic   # the arguments are a call's
            for c in compare(p.ret, fsig.slots if deferred else p.slots, False, False, fsig):
                stfound.append(row(c, site[0], site[1], unit, cname, sym, name, dwhere, fwhere, p.show(), fsig,
                                   ptype, False, caller, "store"))
    counts = collections.Counter(x[0] for x in found)
    fpcounts = collections.Counter(x[0] for x in fpfound)
    stcounts = collections.Counter(x[0] for x in stfound)
    if a.count:
        print(" ".join(str(n[c]) for n in ([counts, fpcounts, stcounts] if a.fnptr else [counts]) for c in CLASSES))
        return 0
    show = [x for x in found + fpfound + stfound if not a.files or x[1] in a.files]
    order = {"direct": 0, "draft": 0, "call": 1, "store": 2}
    show.sort(key=lambda x: (order[x[16]], CLASSES.index(x[0]), x[1], x[2]))
    if a.tsv:
        with open(a.tsv, "w") as fh:
            fh.write("class\tfile\tline\tunit\tcaller\tsymbol\tname\tdecl_at\tdef_at\tdecl_sig\tdef_sig\tdecl_type"
                     "\tdef_type\tused\tfakematch\tboot\tvia\n")
            for x in show:
                fh.write("\t".join(str(v) for v in x) + "\n")
    if a.v:
        for x in show:
            c, f, line, unit, cname, sym, name, dwhere, fwhere, dsig, fsg, dtext, ftext, used, in_fm, boot, via = x
            tags = "".join([" [FM]" if in_fm else "", " [boot]" if boot else "", "" if used else " (unused)",
                            "" if via == "direct" else " [%s]" % via])
            print("%-10s %s:%d  %s -> %s%s%s" % (c, f, line, cname or "(global)", name,
                                                "" if sym == name else " [%s]" % sym, tags))
            print("    %s %s  %s  %s" % ("decl" if via in ("direct", "draft") else "ptr ", dwhere, dsig, dtext))
            print("    def  %s  %s  %s" % (fwhere, fsg, ftext))
    if a.unchecked:
        for (why, sym), n in sorted(nodef.items(), key=lambda x: (x[0][0], -x[1], x[0][1])):
            print("unchecked %-7s %4d  %s" % (why, n, sym))
    nsites = len(sites) + len(skips)
    print("abi_check: %d units (%d with host parse errors%s%s), %d direct calls: %d checked, %d unchecked (%s)"
          % (len(jobs), len(errs), ": " + " ".join(errs) if 0 < len(errs) <= 4 else "",
             ", %d failed" % len(failed) if failed else "", nsites,
             len(sites) - sum(unchecked[r] for r in NODEF),
             sum(unchecked.values()), ", ".join("%s %d" % (r, unchecked[r]) for r in REASONS if unchecked[r])))
    if a.drafts:
        print("drafts: %d spliced in %d units (%d with host parse errors%s)%s; %d sites in drafts" % (
            len(labels), len(plan), len(bad), ": " + " ".join(sorted(labels[b] for b in bad)) if bad else "",
            "".join(", %s %d" % kv for kv in sorted(dstats.items())), sum(1 for k in sites if k[0] in labels)))

    def summary(rows):
        for c in CLASSES:
            xs = [x for x in rows if x[0] == c]
            print("  %-10s %5d sites %5d symbols %4d files  (%d in FAKEMATCH blocks, %d on the boot path)"
                  % (c, len(xs), len({x[5] for x in xs}), len({x[1] for x in xs}), sum(x[14] for x in xs),
                     sum(x[15] for x in xs)))
    summary(found)
    if conflicts:
        print("  %d symbols have C definitions with different call classes (compared with the first)" % len(conflicts))
    fatal = sum(counts[c] for c in FATAL)
    print("abi: %d fatal (%s), %d ARGS-MORE" % (fatal, ", ".join("%s %d" % (c, counts[c]) for c in FATAL),
                                                counts["ARGS-MORE"]))
    if a.fnptr:
        calls = ("not a pointer", "unkeyed", "nostore", "asm-data")
        print("fnptr: %d function-to-pointer stores (%d keyed, %d pointer copies between keys), %d calls through "
              "pointers: %d reach stored functions, unchecked: %s; %s"
              % (len(stores), sum(1 for s in stores.values() if s[1] is not None), len(edges),
                 len(fpcalls) - fpun["not a pointer"], ncompared, ", ".join("%s %d" % (r, fpun[r]) for r in calls[1:]),
                 ", ".join("%s %d" % kv for kv in sorted(fpun.items()) if kv[0] not in calls[1:])))
        summary(fpfound)
        fatal += sum(fpcounts[c] for c in FATAL)
        print("abi fnptr: %d fatal (%s), %d ARGS-MORE" % (
            sum(fpcounts[c] for c in FATAL), ", ".join("%s %d" % (c, fpcounts[c]) for c in FATAL),
            fpcounts["ARGS-MORE"]))
        print("fnptr stores no call reaches: %d (pointer type vs definition; not fatal: a carrier type is cast back "
              "before its call)" % len({x[1:3] for x in stfound}))
        summary(stfound)
    return 1 if fatal else 0


if __name__ == "__main__":
    sys.exit(main(ARGS))
