#!/usr/bin/env python3
"""vslot_check: does each host-side real virtual call reach the function that retail's vtable holds at the hand slot?

    tools/.venv-clang/bin/python tools/pc/vslot_check.py [--files F ...] [--root DIR]     site mode (default)
    tools/.venv-clang/bin/python tools/pc/vslot_check.py --classes [-v]                  class mode
    tools/.venv-clang/bin/python tools/pc/vslot_check.py --views [-v]                    views mode
    tools/.venv-clang/bin/python tools/pc/vslot_check.py --from-calls calls.jsonl         inventory mode

(re-executes itself under tools/.venv-clang when libclang is missing). Read-only on the fork.

Background (docs/port/VTABLES_HOST.md): each hand virtual call that stays a hand call on the PS2 gets a dual form
    #if RETAIL_VTABLES
        sVEntry<...>* vt = (sVEntry<...>*)VPTR_OF(cRoot, obj);  vt[k].fn(vthis(obj, vt[k]), args);
    #else
        obj->method(args);
    #endif /* RETAIL_VTABLES */
The PS2 build compiles only the `#if` side, so the byte gate cannot see whether the `#else` calls the same function.

The g++ 2.95 rules used for the fork's own slot numbers (gcc-2.95 class.c): a class shares the vtable of its first
non-virtual base that has one (its primary base) and keeps that base's slots, overrides in place; its virtuals that
override nothing in any base are appended in declaration order (one that overrides only a secondary base's virtual
gets no primary slot); slot 0 is the all-zero entry. Each secondary base keeps its own vtable (`_vt$D$B`).
Retail truth: the splat data (asm/data/*.s, `dlabel X_vtbl`, 8-byte {delta, index, fn} entries) and the fork's
`_vt$<class> = X_vtbl` equates. A fork method's retail symbol is its asm label, `_$_<class>` for an unlabelled
destructor, `__pure_virtual` for a pure one; symbols compare by name, then by address (config/*symbol_addrs.txt,
the data words, the headers' `A = B` equates), then by the splat naming pattern (`cX_method`, `cX__cX`) for a
method with no label (reported as a name match).

Modes:
  site (default): every `#if RETAIL_VTABLES` / `#else` / `#endif` site in the fork's src/ and include/ (or --files).
    The unit is parsed twice with libclang (mipsel, -DSKIP_ASM): once with the sites' `#if` forced on (hand view)
    and once forced off (host view). Hand side: each slot call's class (the object's static class, else the
    VPTR_OF root) and slot k (vt[k], an enum, a saved &vt[k].fn, a byte offset), and each vptr store's vtable
    (a call whose second argument is the vthis takes a struct result's address first: a by-value return).
    A virtual call through a unit's view class (no retail vtable for it or a class derived from it) is a hand
    call too: its slot is the method's g++ 2.95 slot in the view. Host side: the real member calls, a
    `switch (slot)` of real calls (slot-switch helpers), `new` / delete / explicit dtor calls. Unit macros: a
    site that #defines a macro is checked at every expansion of it.
    A call PASSes when retail's function at slot k of the class (or, when that class has no retail vtable or the
    slot is pure there, the nearest derived class with one, named in the line) is the fork's final overrider of the
    called method. Also FAIL: an unrelated class, a different argument count, an `#else` without the call, a store
    whose `#else` does not construct / destroy / delete that class (or a class derived from it), a missing #else.
    One line per site, then `vslot: N PASS, N FAIL, N UNRESOLVED`; exit 1 on any FAIL.
  --classes: for every polymorphic fork class with a retail vtable (primary, and secondary vtables named by an
    equate), compare each retail slot with the fork's final overrider at that slot. Prints mismatches, length
    differences and counts; -v also lists the classes without a retail vtable.
  --views: real virtual calls (and deletes through a virtual destructor) whose dispatch class no retail vtable
    describes: neither that class nor any class derived from it has one, so on the host the call indexes the
    class's own clang vtable (a unit's view class with placeholder virtuals, `((cGfx_22B008*)GrMan)->f()`) and
    reaches another function than the object's real class holds there. VIEW: the method's class has no retail
    vtable either; VIA-BASE: the method comes from a real base (correct only if the object is that base at
    offset 0). Prints the sites and `vslot views: N VIEW calls (M classes), K VIA-BASE`.
  --from-calls FILE: the design inventory (calls.jsonl from the vtab scan, or its calls.tsv): treats each hand
    call's declaration-order method as if it were the `#else` call and counts agreement with retail.

--root DIR reads sources from DIR (a scratch copy of the fork tree, same layout) instead of the fork; retail data
and config always come from the fork. Site mode builds its class model from DIR too, so DIR must hold the whole
src/ and include/ (a class's identity is its definition's file and line: a header edited only in DIR would not
match the fork's class, and its derived classes would be missed). Limits: see docs/port/VTABLES_HOST.md, "vslot_check".
"""
import argparse
import collections
import json
import os
import re
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).absolute().parent))
from paths import CLANG_HINT, CLANG_PY, FORK  # noqa: E402  (tools/pc/paths.py)
import retail_names  # noqa: E402
if len(sys.argv) > 1 and sys.argv[1] in ("-h", "--help"):
    print(__doc__)
    sys.exit(0)
try:
    import clang.cindex as ci
except ImportError:
    venv = CLANG_PY
    if venv.exists() and Path(sys.executable) != venv:
        os.execv(str(venv), [str(venv), __file__, *sys.argv[1:]])
    sys.exit(CLANG_HINT)

sys.setrecursionlimit(20000)
K = ci.CursorKind
CLANG_ARGS = ["-target", "mipsel-unknown-linux-gnu", "-DSKIP_ASM", "-Iinclude", "-isystem", "include/sdk/ee",
              "-isystem", "include/gcc", "-w", "-ferror-limit=0", "-fno-spell-checking"]
PURE = "__pure_virtual"
RECORDS = (K.CLASS_DECL, K.STRUCT_DECL)
SCOPES = (K.NAMESPACE, K.LINKAGE_SPEC, K.UNEXPOSED_DECL)
THRU = {K.PAREN_EXPR, K.UNEXPOSED_EXPR}
CASTS = {K.CSTYLE_CAST_EXPR, K.CXX_REINTERPRET_CAST_EXPR, K.CXX_STATIC_CAST_EXPR, K.CXX_CONST_CAST_EXPR,
         K.CXX_FUNCTIONAL_CAST_EXPR}


# --- retail side --------------------------------------------------------------------------------------------------

WORD = re.compile(r"\s*/\*\s*[0-9A-Fa-f]+\s+([0-9A-Fa-f]{8})\s+([0-9A-Fa-f]{8})\s*\*/\s*\.word\s+(\S+(?:\s*\+\s*\S+)?)")
SYMLINE = re.compile(r"\s*([A-Za-z_$.][\w$.]*)\s*=\s*0x([0-9A-Fa-f]+)\s*;")
ASMSTR = re.compile(r'__asm__\s*\(\s*"((?:[^"\\]|\\.)*)"\s*\)')
# vtable.h's equate macro (stage vh0): RETAIL_VTABLE_ALIAS("_vt$7cSSXApp", "cSSXApp_vtbl") = `_vt$7cSSXApp = ...`
ALIASMAC = re.compile(r'\bRETAIL_VTABLE_ALIAS\(\s*"([^"]+)"\s*,\s*"([^"]+)"\s*\)')
EQU = re.compile(r"^\s*([A-Za-z_$.][\w$.]*)\s*=\s*([A-Za-z_$.][\w$.]*)\s*$")


class Retail:
    """The retail vtables (splat data), symbol addresses, and the fork's `_vt$` / alias equates."""

    def __init__(self, fork: Path, src_root: Path):
        self.tables = {}        # label -> [(delta, sym, addr)], index 0 = slot 1
        self.addr = {}          # symbol -> address
        self.alias = {}         # symbol -> canonical symbol (header `A = B` equates)
        self.vt_equ = {}        # (class mangled, head mangled or None) -> label
        self.label_cls = {}     # label -> (class mangled, head mangled or None): the first equate
        self.label_all = {}     # label -> every (class, head) equated to it (a shared secondary table)
        for f in ("symbol_addrs.txt", "gap_symbol_addrs.txt", "lib_symbol_addrs.txt"):
            p = fork / "config" / f
            if p.exists():
                for line in p.read_text(encoding="latin-1").splitlines():
                    m = SYMLINE.match(line)
                    if m:
                        self.addr.setdefault(m.group(1), int(m.group(2), 16))
        for f in sorted((fork / "asm" / "data").glob("*.s")):
            self._load(f)
        for top in ("include", "src"):
            for p in sorted((src_root / top).rglob("*")):
                if p.suffix in (".h", ".hpp", ".cpp", ".c", ".inc"):
                    self._equates(p.read_text(encoding="latin-1"))

    def _load(self, f: Path):
        """One word stream per file: a vtable can run on past a splat label split (a `D_xxxx` dlabel that some
        `&vt[k].fn` reference created), so each `_vtbl` label is read from the stream, not from its dlabel."""
        words, starts = [], []
        for line in open(f, encoding="latin-1"):
            if line.startswith("dlabel "):
                starts.append((line.split()[1], len(words)))
            elif line.startswith(("enddlabel", "nonmatching", "glabel", "endlabel")) or not line.strip():
                continue
            else:
                m = WORD.match(line)
                if m:
                    val = int.from_bytes(bytes.fromhex(m.group(2)), "little")
                    words.append((int(m.group(1), 16), val, m.group(3)))
                elif not line.lstrip().startswith((".section", ".align", ".globl", ".type", ".size", "#")):
                    words.append(None)
        vt_starts = {i for name, i in starts if name.endswith("_vtbl")}
        for name, i in starts:
            if name.endswith("_vtbl"):
                end = min([j for j in vt_starts if j > i] + [len(words)])
                self._split(name, words[i:end])

    def _split(self, label, words):
        cur, name = None, label
        for i in range(0, len(words) - 1, 2):
            a, b = words[i], words[i + 1]
            if a is None or b is None:
                break
            # entry 0: no function (its delta is the offset to the top), or the type-info function under -frtti
            if b[1] == 0 or b[2].startswith("__tf"):
                if cur:
                    self.tables[name] = cur
                    name = "%s@%08X" % (label, a[0])
                cur = []
                continue
            sym = b[2]
            if cur is None or sym.startswith("0x") or "+" in sym:
                if cur:
                    self.tables[name] = cur
                cur = None
                continue
            delta = a[1] & 0xFFFF
            cur.append((delta - 0x10000 if delta & 0x8000 else delta, sym, b[1]))
            self.addr.setdefault(sym, b[1])
        if cur:
            self.tables[name] = cur

    def _equates(self, text):
        strings = [m.group(1) for m in ASMSTR.finditer(text)]
        strings += [f"{m.group(1)} = {m.group(2)}" for m in ALIASMAC.finditer(text)]
        for s in strings:
            for part in s.replace("\\n", "\n").split("\n"):
                e = EQU.match(part)
                if not e:
                    continue
                a, b = e.group(1), e.group(2)
                if a.startswith("_vt$"):
                    ps = a[4:].split("$")
                    key = (ps[0], ps[1] if len(ps) > 1 else None)
                    self.vt_equ.setdefault(key, b)
                    self.label_cls.setdefault(b, key)
                    if key not in self.label_all.setdefault(b, []):
                        self.label_all[b].append(key)
                else:
                    self.alias.setdefault(a, b)

    def resolve(self, sym):
        seen = set()
        while sym in self.alias and sym not in seen:
            seen.add(sym)
            sym = self.alias[sym]
        return sym

    def address(self, sym):
        if sym is None:
            return None
        return self.addr.get(sym, self.addr.get(self.resolve(sym)))

    def table_of(self, mangled, head=None, name=None):
        """(label, entries) of a class's vtable: the `_vt$` equate, else `<name>_vtbl` for a primary."""
        lab = self.vt_equ.get((mangled, head))
        if lab is None and head is None and name:
            lab = name + "_vtbl"
        if lab in self.tables:
            return lab, self.tables[lab]
        return None, None


# --- fork side: g++ 2.95 vtable layouts from the class declarations -----------------------------------------------

class Method:
    __slots__ = ("cls", "mcls", "name", "key", "dtor", "pure", "label", "implicit", "nargs", "where")

    def __init__(self, cls, mcls, name, key, dtor, pure, label, implicit, nargs, where):
        self.cls, self.mcls, self.name, self.key, self.dtor = cls, mcls, name, key, dtor
        self.pure, self.label, self.implicit, self.nargs, self.where = pure, label, implicit, nargs, where

    def sym(self):
        """The retail symbol this method is bound to, as far as the declarations say."""
        if self.pure:
            return PURE
        if self.label:
            return self.label
        if self.dtor and self.mcls:
            return "_$_" + self.mcls
        return None

    def show(self):
        nm = "~" + self.cls.split("::")[-1] if self.dtor else self.name
        s = "%s::%s" % (self.cls, nm)
        return s + (" (implicit)" if self.implicit else "") + (" (pure)" if self.pure else "")


class Layout:
    __slots__ = ("key", "name", "mangled", "slots", "virtuals", "secondaries", "bases", "poly", "incomplete",
                 "where", "vbase", "primary", "ctor_labels")

    def __init__(self, key, name, mangled, where):
        self.key, self.name, self.mangled, self.where = key, name, mangled, where
        self.slots = []          # [Method] by slot, index 0 = slot 1: the final overrider in this class
        self.ctor_labels = []    # asm labels of its constructors visible to this parse (the host's)
        self.virtuals = {}       # every virtual key (all vtables) -> final overrider here
        self.secondaries = []    # [(head mangled, head name, [Method])]: the secondary vtables
        self.bases = []          # [(base layout key, virtual?)]
        self.poly = False
        self.incomplete = False  # a base with no definition
        self.vbase = False       # has a virtual base (construction vtables; checked as plain secondaries)
        self.primary = None      # the primary base's layout key


def mangle_class(c):
    """g++ 2.95 mangled class name (`4cFoo`, `Q24RCMP7DECODER`); None for templates."""
    comps = []
    while c is not None and c.kind in RECORDS + (K.NAMESPACE,):
        if not c.spelling:
            return None
        comps.append(c.spelling)
        c = c.semantic_parent
    if c is not None and c.kind not in (K.TRANSLATION_UNIT, K.LINKAGE_SPEC, K.UNEXPOSED_DECL):
        return None
    comps.reverse()
    body = "".join("%d%s" % (len(x), x) for x in comps)
    if len(comps) == 1:
        return body
    return ("Q%d" % len(comps) if len(comps) < 10 else "Q_%d_" % len(comps)) + body


def qual_name(c):
    comps = []
    while c is not None and c.kind in RECORDS + (K.NAMESPACE,):
        comps.append(c.spelling)
        c = c.semantic_parent
    return "::".join(reversed(comps))


def where(c):
    loc = c.location
    return "%s:%d" % (loc.file.name if loc.file else "?", loc.line)


def method_key(c):
    if c.kind == K.DESTRUCTOR:
        return "~"
    at = tuple(a.type.get_canonical().spelling for a in c.get_arguments())
    return (c.spelling, at, c.is_const_method())


def asm_label(c):
    for x in (c, c.canonical):
        for a in x.get_children():
            if a.kind == K.ASM_LABEL_ATTR:
                return a.spelling
    own = retail_names.link_name(c)     # g++'s own name, when the game has it
    return None if own.startswith("_Z") else own


class Classes:
    """g++ 2.95 layouts of every class definition seen, keyed by (usr, file:line); cursors are not kept."""

    def __init__(self):
        self.by_key = {}
        self.by_name = collections.defaultdict(list)

    def key(self, c):
        d = c.get_definition()
        if d is None:
            return None, None
        return (d.get_usr(), where(d)), d

    def layout(self, c):
        k, d = self.key(c)
        if k is None:
            return None
        if k in self.by_key:
            return self.by_key[k]
        L = Layout(k, qual_name(d), mangle_class(d), k[1])
        self.by_key[k] = L
        self.by_name[L.name].append(L)
        bases = []
        for b in d.get_children():
            if b.kind != K.CXX_BASE_SPECIFIER:
                continue
            bd = b.type.get_canonical().get_declaration()
            virt = any(t.spelling == "virtual" for t in b.get_tokens())
            bl = self.layout(bd) if bd is not None and bd.kind in RECORDS + (K.CLASS_TEMPLATE,) else None
            if bl is None:
                L.incomplete = True
                continue
            bases.append((bl, virt))
            L.bases.append((bl.key, virt))
            L.vbase = L.vbase or virt or bl.vbase
        for ch in d.get_children():
            if ch.kind == K.CONSTRUCTOR:
                lab = asm_label(ch)
                if lab and lab not in L.ctor_labels:
                    L.ctor_labels.append(lab)
        prim = next((bl for bl, virt in bases if bl.poly and not virt), None)
        L.primary = prim.key if prim else None
        inherited = {}
        for bl, virt in bases:
            for kk, m in bl.virtuals.items():
                inherited.setdefault(kk, m)
        slots = list(prim.slots) if prim else []
        index = {m.key: i for i, m in enumerate(slots)}
        own = {}
        declares_dtor = False
        for m in d.get_children():
            if m.kind == K.DESTRUCTOR:
                declares_dtor = True
            elif m.kind != K.CXX_METHOD or m.is_static_method():
                continue
            kk = method_key(m)
            if not (m.is_virtual_method() or kk in inherited):
                continue
            meth = Method(L.name, L.mangled, m.spelling, kk, m.kind == K.DESTRUCTOR, m.is_pure_virtual_method(),
                          asm_label(m), False, len(list(m.get_arguments())), where(m))
            own[kk] = meth
            if kk in index:
                slots[index[kk]] = meth
            elif kk not in inherited:
                index[kk] = len(slots)
                slots.append(meth)
        if not declares_dtor and ("~" in inherited or "~" in index):
            meth = Method(L.name, L.mangled, "~", "~", True, False, None, True, 0, L.where)
            own["~"] = meth
            if "~" in index:
                slots[index["~"]] = meth
        L.slots = slots
        L.virtuals = dict(inherited)
        L.virtuals.update(own)
        L.poly = bool(L.virtuals)
        for bl, virt in bases:
            if bl.poly and bl is not prim:
                L.secondaries.append((bl.mangled, bl.name, [own.get(m.key, m) for m in bl.slots]))
            if bl.poly:
                for hm, hn, sl in bl.secondaries:
                    L.secondaries.append((hm, hn, [own.get(m.key, m) for m in sl]))
        return L

    def collect(self, tu_cursor):
        """Lay out every class definition in a translation unit (headers included)."""
        def walk(c):
            for ch in c.get_children():
                if ch.kind in SCOPES:
                    walk(ch)
                elif ch.kind in RECORDS and ch.is_definition():
                    self.layout(ch)
                    walk(ch)
        walk(tu_cursor)

    def derived_of(self, L):
        """Every layout that has L as a (transitive) base, nearest first (BFS)."""
        kids = collections.defaultdict(list)
        for X in self.by_key.values():
            for bk, _ in X.bases:
                kids[bk].append(X)
        out, seen, todo = [], {L.key}, [L]
        while todo:
            nxt = []
            for X in todo:
                for Y in kids.get(X.key, ()):
                    if Y.key not in seen:
                        seen.add(Y.key)
                        out.append(Y)
                        nxt.append(Y)
            todo = nxt
        return out

    def is_base(self, B, D):
        """B is D or a (transitive) base of D."""
        todo, seen = [D], set()
        while todo:
            X = todo.pop()
            if X.key == B.key or (X.name == B.name and X.mangled == B.mangled):
                return True
            seen.add(X.key)
            todo += [self.by_key[k] for k, _ in X.bases if k in self.by_key and k not in seen]
        return False


# --- comparing a fork method with a retail slot ------------------------------------------------------------------

def judge(R: Retail, m: Method, rsym, raddr):
    """'exact' / 'name' / 'mismatch' / 'unknown' (an unnamed retail function and no label to compare)."""
    pure_addr = R.address(PURE)
    rpure = rsym == PURE or (raddr is not None and raddr == pure_addr)
    if m.pure or rpure:
        return "exact" if (m.pure and rpure) else "mismatch"
    fsym = m.sym()
    if fsym:
        if fsym == rsym or R.resolve(fsym) == R.resolve(rsym):
            return "exact"
        fa = R.address(fsym)
        if fa is not None:
            return "exact" if fa == raddr else "mismatch"
    short = m.cls.split("::")[-1]
    flat = m.cls.replace("::", "_")
    if m.dtor:
        pats = [r"_\$_%s" % re.escape(m.mcls or "")] + [r"%s__%s\d*(?:__\w+)?" % (re.escape(x), re.escape(short))
                                                        for x in {short, flat}]
    else:
        pats = [r"%s_%s\d*(?:__\w+)?" % (re.escape(x), re.escape(m.name)) for x in {short, flat}]
    if any(re.fullmatch(p, rsym) for p in pats):
        return "name"
    if re.match(r"(func|lbl|D)_[0-9A-Fa-f]{6,8}$", rsym) and not fsym:
        return "unknown"
    return "mismatch"


def why_differs(m: Method, rsym):
    """A mismatch's kind: ('override', class) when retail holds another class's function of the same name (an
    override the fork does not declare, or declares with another signature), ('unnamed', '') for a func_ label,
    ('other', '') otherwise (another method: a declaration-order or a class error)."""
    if re.match(r"(func|lbl)_[0-9A-Fa-f]{6,8}$", rsym):
        return "unnamed", ""
    base = re.sub(r"__F\w*$", "", rsym)
    flat = m.cls.replace("::", "_")
    if m.dtor:
        d = re.fullmatch(r"_\$_(?:\d+)(\w+)", base) or re.fullmatch(r"(\w+?)__\1\d*", base)
        if d and d.group(1) != flat:
            return "override", d.group(1)
        return "other", ""
    p = re.fullmatch(r"(\w+)_%s\d*" % re.escape(m.name), base)
    q = re.fullmatch(r"%s__C?(\d+)(\w+)" % re.escape(m.name), base)     # g++'s own name: the class's length, its name
    if q and len(q.group(2)) >= int(q.group(1)):
        cls = q.group(2)[:int(q.group(1))]
        return ("override", cls) if cls != flat else ("other", "")
    if p and p.group(1) != flat:
        return "override", p.group(1)
    return "other", ""


# --- parsing units ------------------------------------------------------------------------------------------------

_index = None


def index():
    global _index
    if _index is None:
        _index = ci.Index.create()
    return _index


def dialect(text: str) -> str:
    """g++'s `<?` / `>?` and named return values blanked at the same length (as readability.py does)."""
    text = text.replace("<?", "< ").replace(">?", "> ")
    return re.sub(r"(\)\s*)(return\s+\w+)(\s*\{)", lambda m: m.group(1) + " " * len(m.group(2)) + m.group(3), text)


def latin1_bytes(text: str) -> bytes:
    """The text as the bytes it was read from (latin-1: one character per byte); UTF-8 for text that never was."""
    try:
        return text.encode("latin-1")
    except UnicodeEncodeError:
        return text.encode("utf-8")


def parse(root: Path, rel: str, overrides=None, bodies=True):
    lang = ["-x", "c", "-std=gnu89"] if rel.endswith(".c") else ["-x", "c++", "-std=gnu++98"]
    unsaved = dict(overrides or {})
    if rel not in unsaved:
        unsaved[rel] = (root / rel).read_text(encoding="latin-1")
    # bytes, not str: the bindings encode a str as UTF-8, and a non-ASCII character (read as latin-1, one per byte)
    # would then shift every libclang offset after it against our latin-1 text (a section sign in a comment: 2026-12-05)
    unsaved = [(k, latin1_bytes(dialect(v))) for k, v in unsaved.items()]
    opts = ci.TranslationUnit.PARSE_DETAILED_PROCESSING_RECORD
    if not bodies:
        opts |= ci.TranslationUnit.PARSE_SKIP_FUNCTION_BODIES
    cwd = os.getcwd()
    os.chdir(root)
    try:
        return index().parse(rel, args=lang + CLANG_ARGS + ["-I" + str(Path(rel).parent)],
                             unsaved_files=unsaved, options=opts)
    finally:
        os.chdir(cwd)


def yaml_units(fork: Path):
    out = []
    for line in (fork / "config" / "ssx3_us.yaml").read_text().splitlines():
        m = re.match(r"\s*- \[0x[0-9A-Fa-f]+, cpp, ([\w/]+)\]", line)
        if m and (fork / "src" / (m.group(1) + ".cpp")).exists():
            out.append("src/%s.cpp" % m.group(1))
    return sorted(set(out))


def global_classes(root: Path, quiet=False):
    """Lay out the classes of every C++ unit in the yaml (function bodies skipped)."""
    C = Classes()
    units = yaml_units(FORK)
    for i, u in enumerate(units):
        if not (root / u).exists():
            continue
        tu = parse(root, u, bodies=False)
        C.collect(tu.cursor)
        if not quiet and i % 40 == 39:
            print("  parsed %d/%d units" % (i + 1, len(units)), file=sys.stderr)
    return C


# --- views mode ---------------------------------------------------------------------------------------------------

_real = {}


def real_class(R: Retail, C: Classes, L):
    """L, or a class derived from it, has a retail vtable (False: a unit's view class, or a host-only class)."""
    if L is None:
        return False
    if L.key not in _real:
        _real[L.key] = any(R.table_of(X.mangled, None, X.name)[0] is not None
                           for X in [L] + C.derived_of(L) if X.mangled)
    return _real[L.key]


def view_hand_calls(R: Retail, C: Classes, calls):
    """The hand side's virtual calls through a view class (no retail vtable describes it), as hand slot calls: slot
    k is the method's g++ 2.95 slot in the view (its placeholders are declared in retail's slot order), and the
    #else's class decides whose retail vtable is read. -> (hand calls, the other calls)."""
    hands, rest = [], []
    for h in calls:
        L = h["cls"]
        if h["virtual"] and not h["qualified"] and L is not None and L.poly and not real_class(R, C, L):
            j = next((i for i, x in enumerate(L.slots, 1) if x.key == h["key"]), None)
            hands.append(dict(off=h["off"], k=j, cls=None, root=None, nargs=h["nargs"],
                              text="%s (view)" % h["name"], view=h["key"]))
        else:
            rest.append(h)
    return hands, rest

FUNCS = (K.FUNCTION_DECL, K.CXX_METHOD, K.CONSTRUCTOR, K.DESTRUCTOR, K.FUNCTION_TEMPLATE, K.CONVERSION_FUNCTION)


def body_nodes(tu, done):
    """Every node of every function definition in tu, skipping files already walked (headers seen in an earlier
    unit); adds the files walked here to done."""
    here = set()

    def walk(c):
        for ch in c.get_children():
            f = ch.location.file
            fn = f.name if f is not None else None
            if fn is None or fn in done:
                continue
            here.add(fn)
            if ch.kind in SCOPES or ch.kind in RECORDS or ch.kind == K.CLASS_TEMPLATE:
                yield from walk(ch)
            elif ch.kind in FUNCS and ch.is_definition():
                yield from ch.walk_preorder()
    yield from walk(tu.cursor)
    done |= here


def views_mode(R: Retail, root: Path, verbose=False):
    C = Classes()
    cands = {}
    done = set()
    units = yaml_units(FORK)
    for i, u in enumerate(units):
        if not (root / u).exists():
            continue
        tu = parse(root, u)
        C.collect(tu.cursor)
        for n in body_nodes(tu, done):
            if n.kind == K.CALL_EXPR:
                m = n.referenced
                if m is None or m.kind not in (K.CXX_METHOD, K.DESTRUCTOR) or not m.is_virtual_method():
                    continue
                ch = list(n.get_children())
                mref = strip(ch[0]) if ch else None
                if mref is None or mref.kind != K.MEMBER_REF_EXPR:
                    continue        # an implicit-this call inside the class itself: judged at its callers
                if any(c.kind in (K.TYPE_REF, K.TEMPLATE_REF, K.NAMESPACE_REF) for c in mref.get_children()):
                    continue        # `obj->cX::m()`: no dispatch
                oc = list(mref.get_children())
                if not oc:
                    continue
                o = strip(oc[0])
                if oc[0].type.get_canonical().kind == ci.TypeKind.RECORD and o is not None and \
                        o.kind in (K.DECL_REF_EXPR, K.MEMBER_REF_EXPR) and \
                        o.type.get_canonical().kind == ci.TypeKind.RECORD:
                    continue        # `obj.m()` on an object (not a reference): its class is known, no dispatch
                rec = record_of(oc[0].type)
                what = "%s::%s" % (qual_name(m.semantic_parent), m.spelling)
            elif n.kind == K.CXX_DELETE_EXPR:
                oc = list(n.get_children())
                rec = record_of(oc[-1].type) if oc else None
                m = None
                what = "delete"
            else:
                continue
            if rec is None:
                continue
            key = (n.location.file.name, n.location.line, n.location.column)
            if key not in cands:
                cands[key] = (rec, m, what)
        if i % 40 == 39:
            print("  parsed %d/%d units" % (i + 1, len(units)), file=sys.stderr)

    def real(L):
        return real_class(R, C, L)

    views, via = collections.defaultdict(list), collections.defaultdict(list)
    for (f, line, col), (rec, m, what) in sorted(cands.items()):
        S = C.layout(rec)
        if S is None or not S.poly or real(S):
            continue
        if m is None and not any(x.dtor for x in S.slots):
            continue        # a delete with no virtual destructor dispatches nothing
        P = C.layout(m.semantic_parent) if m is not None else S
        row = "%s:%d: %s through %s" % (f, line, what, S.name)
        (via if P is not S and real(P) else views)[S.name].append(row)
    print("vslot views: %d VIEW calls (%d classes), %d VIA-BASE calls (%d classes)" % (
        sum(map(len, views.values())), len(views), sum(map(len, via.values())), len(via)))
    for title, grp in (("VIEW", views), ("VIA-BASE", via)):
        for name in sorted(grp, key=lambda k: (-len(grp[k]), k)):
            rows = grp[name]
            print("  %s %s: %d call(s)" % (title, name, len(rows)))
            for r in rows if verbose else rows[:2]:
                print("    " + r)
    return 0


# --- class mode ---------------------------------------------------------------------------------------------------

def class_mode(R: Retail, C: Classes, verbose=False):
    seen_names = set()
    stats = collections.Counter()
    mism, shortf, longf, unres = [], [], [], []
    undecl = collections.defaultdict(list)   # (retail function, fork overrider) -> [class slot k]
    unnamed = collections.defaultdict(list)
    for L in sorted(C.by_key.values(), key=lambda x: (x.name, x.where)):
        if not L.poly or not L.mangled:
            continue
        ident = (L.name, tuple((m.sym() or m.show()) for m in L.slots))
        if ident in seen_names:
            continue        # the same class seen through two definitions with the same slots
        seen_names.add(ident)
        tables = [(None, L.name, L.slots)] + L.secondaries
        found = False
        for head, hname, slots in tables:
            if head is None and not slots:
                continue
            lab, ent = R.table_of(L.mangled, head, L.name if head is None else None)
            if lab is None:
                continue
            found = True
            stats["vtables"] += 1
            if head is not None:
                stats["secondary"] += 1
            tag = L.name if head is None else "%s (in %s)" % (L.name, hname)
            for i, (m, (delta, rsym, raddr)) in enumerate(zip(slots, ent), 1):
                r = judge(R, m, rsym, raddr)
                stats["slot_" + r] += 1
                if r == "mismatch":
                    kind, _ = why_differs(m, rsym)
                    if kind == "override":
                        undecl[(rsym, m.show())].append("%s %d" % (tag, i))
                    elif kind == "unnamed":
                        unnamed[(rsym, m.show())].append("%s %d" % (tag, i))
                    else:
                        mism.append("%s slot %d: retail %s, fork %s [%s]" % (tag, i, rsym, m.show(),
                                                                             m.sym() or "-"))
            if len(slots) < len(ent):
                shortf.append("%s: fork %d slots, retail %d (missing: %s)" % (
                    tag, len(slots), len(ent), ", ".join(s for _, s, _ in ent[len(slots):][:4])))
            elif len(slots) > len(ent):
                longf.append("%s: fork %d slots, retail %d (extra: %s)" % (
                    tag, len(slots), len(ent), ", ".join(m.show() for m in slots[len(ent):][:4])))
        if found:
            stats["classes"] += 1
        else:
            unres.append("%s (%s)%s" % (L.name, L.where, " abstract" if any(m.pure for m in L.slots) else ""))
    print("vslot classes: %d classes checked (%d vtables, %d secondary), %d slots: %d exact, %d by name, "
          "%d differ, %d unknown" % (stats["classes"], stats["vtables"], stats["secondary"],
                                     sum(v for k, v in stats.items() if k.startswith("slot_")),
                                     stats["slot_exact"], stats["slot_name"], stats["slot_mismatch"],
                                     stats["slot_unknown"]))
    print("  differ: %d another method (MISMATCH), %d slots / %d functions an undeclared override, "
          "%d slots / %d functions an unnamed retail function" % (
              len(mism), sum(map(len, undecl.values())), len(undecl), sum(map(len, unnamed.values())),
              len(unnamed)))
    for line in mism:
        print("  MISMATCH " + line)
    # clang gives a labelled constructor of a class with virtual bases ONE symbol for its complete- and base-object
    # variants, so a derived host constructor runs the complete one and builds the virtual base again (vh3g): such
    # labels must be PS2-only (#if RETAIL_VTABLES on the declaration)
    vbl = sorted({(L.name, lab) for L in C.by_key.values() if L.vbase for lab in L.ctor_labels})
    print("  %d labelled constructors of classes with virtual bases" % len(vbl))
    for name, lab in vbl:
        print("  VBASE-LABEL %s: %s" % (name, lab))
    lim = None if verbose else 12
    for title, grp in (("undeclared", undecl), ("unnamed", unnamed)):
        rows = sorted(grp.items(), key=lambda kv: (-len(kv[1]), kv[0]))
        for (rsym, fm), where_ in rows[:lim]:
            print("  %s %s (fork: %s) in %d: %s%s" % (title, rsym, fm, len(where_), ", ".join(where_[:3]),
                                                     " ..." if len(where_) > 3 else ""))
        if lim and len(rows) > lim:
            print("  ... %d more %s (-v)" % (len(rows) - lim, title))
    print("  fork shorter than retail: %d; fork longer: %d" % (len(shortf), len(longf)))
    for line in longf:
        print("  LONGER " + line)
    for line in shortf[: (None if verbose else 10)]:
        print("  shorter " + line)
    if len(shortf) > 10 and not verbose:
        print("  ... %d more (-v)" % (len(shortf) - 10))
    print("  polymorphic classes with no retail vtable: %d (%d abstract)" % (
        len(unres), sum(1 for u in unres if u.endswith("abstract"))))
    if verbose:
        for u in unres:
            print("  no-vtable " + u)
    return 1 if mism or longf else 0


# --- the slot check shared by site mode and --from-calls ------------------------------------------------------------

def strip(c):
    while c is not None and c.kind in THRU:
        ch = list(c.get_children())
        if len(ch) != 1:
            break
        c = ch[0]
    return c


def strip_casts(c):
    while c is not None and (c.kind in THRU or c.kind in CASTS):
        ch = list(c.get_children())
        if not ch:
            break
        c = ch[-1]
    return c


def chain(C: Classes, L):
    """L and its primary bases: the classes that share L's primary vtable."""
    out = []
    while L is not None:
        out.append(L)
        L = C.by_key.get(L.primary) if L.primary else None
    return out


def family(R: Retail, C: Classes, D, root, mkey=None):
    """(slots, label, entries, what) of the vtable of D that the hand call reads: the primary one when root (the
    VPTR_OF class) is in D's primary chain, the secondary `_vt$D$H` whose head H has root in its primary chain;
    with no root (VPTR_AT) or an unrelated one, the vtable that holds the called method (mkey), primary first."""
    prim = (D.slots, *R.table_of(D.mangled, None, D.name), D.name)
    secs = []
    for hm, hn, sl in D.secondaries:
        H = next((x for x in C.by_name.get(hn, ()) if x.mangled == hm), None)
        secs.append((H, (sl, *R.table_of(D.mangled, hm), "%s (in %s)" % (D.name, hn))))
    if root is not None:
        if any(x.name == root.name for x in chain(C, D)):
            return prim
        for H, fam in secs:
            if H is not None and any(x.name == root.name for x in chain(C, H)):
                return fam
    if mkey is None or any(m.key == mkey for m in D.slots):
        return prim
    for H, fam in secs:
        if any(m.key == mkey for m in fam[0]):
            return fam
    return prim


def check_call(R: Retail, C: Classes, Lh, root, k, Lm, mkey):
    """Is the method with key mkey, called on an object of static class Lm, what slot k of the hand class Lh
    (vptr of class root) holds in retail? -> (verdict, text)."""
    if Lh is not None and Lm is not None and not (C.is_base(Lh, Lm) or C.is_base(Lm, Lh)):
        return "FAIL", "#else calls %s::%s, hand side reads %s slot %d (unrelated classes)" % (
            Lm.name, mname(mkey), Lh.name, k)
    Ls = Lm if Lh is None or (Lm is not None and C.is_base(Lh, Lm)) else Lh
    if Ls is None:
        return "UNRESOLVED", "no class for slot %d" % k
    if mkey not in Ls.virtuals:
        return "FAIL", "%s::%s is not virtual in %s (hand slot %d)" % (Lm.name if Lm else "?", mname(mkey),
                                                                      Ls.name, k)
    for Lr in [Ls] + C.derived_of(Ls):
        slots, lab, ent, what = family(R, C, Lr, root, mkey)
        if not ent or k > len(ent) or slots is None:
            continue
        _, rsym, raddr = ent[k - 1]
        if rsym == PURE or raddr == R.address(PURE):
            continue
        m = Lr.virtuals.get(mkey)
        if m is None:
            continue
        j = next((i for i, x in enumerate(slots, 1) if x.key == mkey), None)
        r = judge(R, m, rsym, raddr)
        via = "" if Lr is Ls else " (via %s)" % what
        if r in ("exact", "name"):
            order = "" if j == k else "; fork declaration order says slot %s" % j
            return "PASS", "%s slot %d = %s [%s]%s%s" % (Ls.name, k, m.show(), r, via, order)
        if r == "mismatch":
            kind, owner = why_differs(m, rsym)
            if kind == "override" and j == k:
                return "FAIL", "slot %d is %s, but retail %s holds %s: the fork's %s does not declare that " \
                    "override%s" % (k, m.show(), what, rsym, owner, via)
            return "FAIL", "retail %s slot %d = %s, #else reaches %s (fork slot %s)%s" % (
                what, k, rsym, m.show(), j, via)
        break
    slots, _, ent, what = family(R, C, Ls, root, mkey)
    j = next((i for i, x in enumerate(slots or (), 1) if x.key == mkey), None)
    if ent and k > len(ent):
        return "FAIL", "hand slot %d, but retail %s has %d slots; %s is its slot %s" % (
            k, what, len(ent), Ls.virtuals[mkey].show(), j)
    if j == k:
        return "UNRESOLVED", "no retail vtable for %s or a derived class; declaration order agrees (%s)" % (
            Ls.name, Ls.virtuals[mkey].show())
    return "FAIL", "%s is %s slot %s by declaration order, hand slot %d (no retail vtable)" % (
        Ls.virtuals[mkey].show(), what, j, k)


def mname(mkey):
    return "~" if mkey == "~" else mkey[0]


# --- site mode ----------------------------------------------------------------------------------------------------

RV_LINE = re.compile(r"^([ \t]*#[ \t]*if[ \t]+)RETAIL_VTABLES\b", re.M)
PP_IF = re.compile(r"[ \t]*#[ \t]*if(?:n?def)?\b")
PP_ELSE = re.compile(r"[ \t]*#[ \t]*(?:else|elif)\b")
PP_ENDIF = re.compile(r"[ \t]*#[ \t]*endif\b")
STORE = re.compile(r"=\s*(?:\(\s*[\w\s\*:<>]+\)\s*)?&?\s*(\w+_vtbl)\b(?!\s*\[)")
DEFINE = re.compile(r"^[ \t]*#[ \t]*define[ \t]+(\w+)", re.M)
COMMENT = re.compile(r'//[^\n]*|/\*.*?\*/', re.S)


def view(text, on):
    """The text with every `#if RETAIL_VTABLES` forced on (hand view) or off (host view), offsets unchanged."""
    return RV_LINE.sub(lambda m: m.group(1) + ("1" if on else "0").ljust(len("RETAIL_VTABLES")), text)


class Site:
    def __init__(self, rel, line, hand, host, label_ok):
        self.rel, self.line, self.hand, self.host, self.label_ok = rel, line, hand, host, label_ok


def find_sites(rel, text):
    """[Site]: hand = (start, end) offsets of the `#if` side, host = those of the `#else` side (None if none)."""
    lines = text.split("\n")
    offs, o = [], 0
    for ln in lines:
        offs.append(o)
        o += len(ln) + 1
    out = []
    for i, ln in enumerate(lines):
        if not RV_LINE.match(ln):
            continue
        depth, els, end = 1, None, None
        for j in range(i + 1, len(lines)):
            if PP_IF.match(lines[j]):
                depth += 1
            elif PP_ENDIF.match(lines[j]):
                depth -= 1
                if depth == 0:
                    end = j
                    break
            elif depth == 1 and PP_ELSE.match(lines[j]) and els is None:
                els = j
        if end is None:
            continue
        hand = (offs[i + 1], offs[els if els is not None else end])
        host = (offs[els + 1], offs[end]) if els is not None else None
        out.append(Site(rel, i + 1, hand, host, "RETAIL_VTABLES" in lines[end]))
    return out


class View:
    """One parse of a unit, with the nodes of one file (parent and enclosing-function maps)."""

    def __init__(self, root, unit, rel, overrides, C: Classes):
        self.rel = rel
        self.root = root
        self.tu = parse(root, unit, overrides)
        self.src = dialect(overrides.get(rel) or (root / rel).read_text(encoding="latin-1"))
        C.collect(self.tu.cursor)
        self.nodes, self.parent, self.func, self.macros = [], {}, {}, []
        self._walk(self.tu.cursor, None)
        self._xlabels = None

    def xtor_labels(self):
        """{asm label: (class qual name, "ctor" | "dtor")} of every labelled constructor / destructor declared in
        the parse (class bodies, any file; function bodies are not entered)."""
        if self._xlabels is None:
            self._xlabels = {}
            todo = [self.tu.cursor]
            while todo:
                c = todo.pop()
                for ch in c.get_children():
                    if ch.kind in (K.NAMESPACE, K.LINKAGE_SPEC) or ch.kind in RECORDS:
                        todo.append(ch)
                    elif ch.kind in (K.CONSTRUCTOR, K.DESTRUCTOR):
                        lab = asm_label(ch)
                        if lab:
                            self._xlabels.setdefault(lab, (qual_name(ch.semantic_parent),
                                                           "ctor" if ch.kind == K.CONSTRUCTOR else "dtor"))
        return self._xlabels

    def _walk(self, c, fn):
        for ch in c.get_children():
            f = ch.location.file
            if f is None or os.path.normpath(f.name) != self.rel:
                continue
            if ch.kind == K.MACRO_INSTANTIATION:
                self.macros.append(ch)
                continue
            self.parent[ch.hash] = c
            nf = ch if ch.kind in (K.FUNCTION_DECL, K.CXX_METHOD, K.CONSTRUCTOR, K.DESTRUCTOR) and \
                ch.is_definition() else fn
            self.func[ch.hash] = nf
            self.nodes.append(ch)
            self._walk(ch, nf)

    def text(self, c):
        return self.src[c.extent.start.offset:c.extent.end.offset]

    def inside(self, lo, hi):
        return [n for n in self.nodes if lo <= n.extent.start.offset < hi]


def var_init(v: View, ref, fn, seen):
    d = ref.referenced
    if d is None or d.kind != K.VAR_DECL or d.hash in seen or fn is None:
        return None
    f2 = v.func.get(d.hash)
    if f2 is None or f2.hash != fn.hash:
        return None
    seen.add(d.hash)
    ch = [c for c in d.get_children() if c.kind not in (K.TYPE_REF, K.TEMPLATE_REF, K.NAMESPACE_REF)]
    return ch[-1] if ch else None


def pruned(c):
    yield c
    for ch in c.get_children():
        if ch.kind == K.CALL_EXPR and ch.spelling != "vthis":
            continue
        yield from pruned(ch)


def slotinfo(v: View, c, fn, seen=None, depth=0):
    """What an expression reads from a hand vtable (after the vtab inventory's scan.py): slot=(vt, k) for an fn
    slot, dslot for a delta, this=the object of vthis, root=the VPTR_OF class, off=a byte offset literal."""
    seen = seen if seen is not None else set()
    info = {}
    if c is None or depth > 3:
        return info
    for x in pruned(c):
        if x.kind == K.MEMBER_REF_EXPR and x.spelling in ("fn", "delta"):
            b = list(x.get_children())
            sb = strip(b[0]) if b else None
            vt, k = None, None
            if sb is not None and sb.kind == K.ARRAY_SUBSCRIPT_EXPR:
                sc = list(sb.get_children())
                vt = v.text(sc[0]).strip()
                kk = strip(sc[1])
                if kk.kind == K.INTEGER_LITERAL:
                    try:
                        k = int(v.text(kk).rstrip("uUlL"), 0)
                    except ValueError:
                        pass
                elif kk.kind == K.DECL_REF_EXPR and kk.referenced is not None:
                    if kk.referenced.kind == K.ENUM_CONSTANT_DECL:
                        k = kk.referenced.enum_value
                    else:
                        k = "var:" + kk.spelling
            elif sb is not None:
                vt = v.text(sb).strip()
                # an entry pointer reassigned between calls (`p = &obj->vt[24]; p->fn(..); p = &obj->vt[26]; ..`):
                # the slot is the nearest assignment to it before this use, inside the function
                ent = strip(sb)
                if fn is not None and ent.kind == K.DECL_REF_EXPR and ent.referenced is not None and \
                        ent.referenced.kind == K.VAR_DECL:
                    lo, use = fn.extent.start.offset, x.extent.start.offset
                    last = None
                    for m in re.finditer(r"\b%s\s*=\s*&\s*\(?\s*([\w.>-]+?)\s*\[\s*(\d+)\s*\]\s*\)?\s*(?:;|,)"
                                         % re.escape(ent.spelling), v.src[lo:use]):
                        last = m
                    if last is not None:
                        vt, k = last.group(1), int(last.group(2))
            info.setdefault("slot" if x.spelling == "fn" else "dslot", (vt, k))
        elif x.kind == K.CALL_EXPR and x.spelling == "vthis":
            va = list(x.get_arguments())
            if va:
                info.setdefault("this", strip(va[0]))
        elif x.kind == K.DECL_REF_EXPR:
            init = var_init(v, x, fn, seen)
            if init is None and fn is not None and x.referenced is not None and x.referenced.kind == K.VAR_DECL:
                ftxt = v.text(fn)
                m = re.search(r"\b%s\s*=\s*&\s*\(?\s*(\w+)\s*\[\s*(\d+)\s*\]\s*\)?\s*\.fn" % re.escape(x.spelling),
                              ftxt)
                if m:
                    info.setdefault("slot", (m.group(1), int(m.group(2))))
                m = re.search(r"\b%s\s*=\s*[^;]*VPTR_OF\s*\(\s*([\w:]+)\s*," % re.escape(x.spelling), ftxt)
                if m:
                    info.setdefault("root", m.group(1))
                continue
            if init is None:
                continue
            si = strip_casts(init)
            if si is not None and si.kind == K.CALL_EXPR and si.spelling != "vthis":
                continue
            m = re.search(r"VPTR_OF\s*\(\s*([\w:]+)\s*,", v.text(init))
            if m:
                info.setdefault("root", m.group(1))
            for kk, vv in slotinfo(v, init, fn, seen, depth + 1).items():
                info.setdefault(kk, vv)
        elif x.kind == K.INTEGER_LITERAL:
            try:
                info.setdefault("off", int(v.text(x).rstrip("uUlL"), 0))
            except ValueError:
                pass
    return info


def record_of(t):
    t = t.get_canonical()
    if t.kind in (ci.TypeKind.POINTER, ci.TypeKind.LVALUEREFERENCE):
        t = t.get_pointee().get_canonical()
    d = t.get_declaration()
    return d if d is not None and d.kind in RECORDS else None


def hand_calls(v: View, C: Classes, nodes):
    """The hand slot calls among nodes: [dict(off, k, cls=Layout|None, root=Layout|None, nargs, text)]."""
    out = []
    for n in nodes:
        if n.kind != K.CALL_EXPR or n.spelling == "vthis":
            continue
        ch = list(n.get_children())
        if not ch:
            continue
        callee = strip(ch[0])
        if callee is not None and callee.kind == K.MEMBER_REF_EXPR and callee.spelling != "fn":
            continue
        fn = v.func.get(n.hash)
        info = slotinfo(v, ch[0], fn)
        args = list(n.get_arguments())
        ai = slotinfo(v, args[0], fn) if args else {}
        sret = False
        a1c = strip_casts(args[1]) if len(args) >= 2 else None
        if a1c is not None and a1c.kind == K.CALL_EXPR and a1c.spelling == "vthis" and \
                v.text(args[0]).lstrip().startswith("&") and "this" not in ai and "dslot" not in ai:
            # a method that returns a struct by value: g++ 2.95 passes the result's address first, then this
            # (`vt[4].fn(&out, vthis(obj, vt[4]))`)
            ai, sret = slotinfo(v, args[1], fn), True
            args = args[1:]
        if "slot" not in info and "dslot" not in ai:
            continue
        vt, k = info.get("slot") or ai.get("dslot")
        if k is None and "off" in info and (info["off"] - 4) % 8 == 0:
            k = (info["off"] - 4) // 8
        obj = object_of(v, ai.get("this") or (args[0] if args else None), fn)
        L = None
        if obj is not None and obj.type is not None:
            rec = record_of(obj.type)
            if rec is not None:
                L = C.layout(rec)
        rootname = info.get("root") or ai.get("root")
        root = pick(C, rootname)
        if L is not None and not L.poly:
            L = None
        out.append(dict(off=n.extent.start.offset, k=k, cls=L or root, root=root, nargs=max(len(args) - 1, 0),
                        text=v.text(n)[:60].replace("\n", " "), sret=sret))
    return out


def object_of(v: View, e, fn, depth=0):
    """The object a hand call runs on: through casts, `(char*)obj + vt[k].delta`, and a local holding either."""
    while e is not None and (e.kind in CASTS or e.kind in THRU):
        ch = list(e.get_children())
        if not ch:
            break
        e = ch[-1]
    if e is None or depth > 3:
        return e
    if e.kind == K.BINARY_OPERATOR:
        ch = list(e.get_children())
        return object_of(v, ch[0], fn, depth + 1) if ch else e
    if e.kind == K.CALL_EXPR and e.spelling == "vthis":
        va = list(e.get_arguments())
        return object_of(v, va[0], fn, depth + 1) if va else e
    if e.kind == K.DECL_REF_EXPR and record_of(e.type) is None:
        init = var_init(v, e, fn, set())
        if init is not None:
            return object_of(v, init, fn, depth + 1)
    return e


def macro_slot(htext, name, invocation):
    """Slot k of a unit macro's hand body: a literal `[k].fn`, or the argument passed for a `[param].fn`."""
    m = re.search(r"^[ \t]*#[ \t]*define[ \t]+%s(\(([^)]*)\))?((?:[^\n]*\\\n)*[^\n]*)" % re.escape(name), htext,
                  re.M)
    if not m:
        return None
    s = re.search(r"\[\s*(\w+)\s*\]\s*\)?\s*\.fn", m.group(3))
    if not s:
        return None
    tok = s.group(1)
    params = [x.strip() for x in (m.group(2) or "").split(",")]
    if tok in params:
        a = re.match(r"\w+\s*\((.*)\)\s*$", invocation, re.S)
        args, depth, cur = [], 0, ""
        for ch in (a.group(1) if a else ""):
            if ch == "," and depth == 0:
                args.append(cur)
                cur = ""
                continue
            depth += ch in "([{"
            depth -= ch in ")]}"
            cur += ch
        args.append(cur)
        tok = args[params.index(tok)].strip() if params.index(tok) < len(args) else ""
    try:
        return int(tok.rstrip("uUlL"), 0)
    except ValueError:
        return None


def pick(C: Classes, name):
    if not name:
        return None
    ls = [x for x in C.by_name.get(name, ()) if x.poly]
    return ls[0] if ls else None


def member_calls(v: View, C: Classes, nodes):
    """Real member calls among nodes: [dict(off, key, cls=Layout, nargs, usr, qualified, virtual, name)]."""
    out = []
    for n in nodes:
        if n.kind != K.CALL_EXPR:
            continue
        m = n.referenced
        if m is None or m.kind not in (K.CXX_METHOD, K.DESTRUCTOR) or (m.kind == K.CXX_METHOD and
                                                                    m.is_static_method()):
            continue
        ch = list(n.get_children())
        mref = strip(ch[0]) if ch else None
        obj = None
        if mref is not None and mref.kind == K.MEMBER_REF_EXPR:
            oc = list(mref.get_children())
            obj = oc[0] if oc else None
        rec = record_of(obj.type) if obj is not None else m.semantic_parent
        L = C.layout(rec) if rec is not None else None
        key = method_key(m)
        # `obj->cX::m()`: the qualifier shows as a TYPE_REF child of the member expression (no dispatch)
        qualified = bool(mref is not None and mref.kind == K.MEMBER_REF_EXPR and any(
            c.kind in (K.TYPE_REF, K.TEMPLATE_REF, K.NAMESPACE_REF) for c in mref.get_children()))
        out.append(dict(off=n.extent.start.offset, key=key, cls=L, nargs=len(list(n.get_arguments())),
                        usr=m.get_usr(), qualified=qualified, virtual=bool(L and key in L.virtuals),
                        name="%s::%s" % (qual_name(m.semantic_parent), m.spelling),
                        sret=m.result_type.get_canonical().kind == ci.TypeKind.RECORD))
    return out


def how_kind(how):
    """built_classes' `how` without the member / helper decoration: "new cUIScreen (member mThreads)" -> "new"."""
    if " (via helper " in how:
        how = how.split(" (via helper ")[0]
    if " (member " in how:
        return how.split(" (member ")[0].rsplit(" ", 1)[0]
    return how


HELPERS = {}


def find_helper(root, name, C: Classes):
    """(rel, (lo, hi), View) of a host helper's definition in a C++ unit (`extern "C" void f(..) { .. }`), or None."""
    if name in HELPERS:
        return HELPERS[name]
    HELPERS[name] = None
    head = re.compile(r'^(?:extern\s+"C"\s+)?[\w\s\*:<>&]+?\b%s\s*\([^;{}]*\)\s*\{' % re.escape(name), re.M)
    units = set(yaml_units(FORK))
    for f in sorted((Path(root) / "src").rglob("*.cpp")):
        rel = str(f.relative_to(root))
        text = f.read_text(encoding="latin-1")
        if rel not in units or not head.search(view(text, False)):
            continue
        hv = View(root, rel, rel, {rel: view(text, False)}, C)
        for n in hv.nodes:
            if n.kind == K.FUNCTION_DECL and n.is_definition() and (n.spelling == name or asm_label(n) == name):
                HELPERS[name] = (rel, (n.extent.start.offset, n.extent.end.offset), hv)
                return HELPERS[name]
    return None


def helper_built(v: View, C: Classes, nodes):
    """An #else that hands the object to a host helper defined in another unit (a C unit's site: C has no new or
    delete): the classes the helper's body builds or destroys, from that unit's host-side parse."""
    out = []
    for n in nodes:
        if n.kind != K.CALL_EXPR or n.referenced is None or n.referenced.kind != K.FUNCTION_DECL:
            continue
        if n.referenced.get_definition() is not None:
            continue
        name = asm_label(n.referenced) or n.referenced.spelling
        found = find_helper(v.root, name, C)
        if found is None:
            continue
        rel, (lo, hi), hv = found
        for b in built_classes(hv, C, hv.inside(lo, hi)):
            out.append((b[0], b[1], "%s (via helper %s, %s)" % (b[2], name, rel)))
    return out


def built_classes(v: View, C: Classes, nodes):
    """Classes the host side constructs, destroys or deletes: [(Layout or None, name, how)]."""
    out = []
    for n in nodes:
        rec, how = None, None
        if n.kind == K.CXX_NEW_EXPR:
            rec, how = record_of(n.type), "new"
        elif n.kind == K.CXX_DELETE_EXPR:
            ch = [c for c in n.get_children()]
            rec, how = (record_of(ch[-1].type) if ch else None), "delete"
        elif n.kind == K.CALL_EXPR and n.referenced is not None and \
                n.referenced.kind in (K.CONSTRUCTOR, K.DESTRUCTOR):
            rec, how = n.referenced.semantic_parent, ("ctor" if n.referenced.kind == K.CONSTRUCTOR else "dtor")
        elif n.kind in (K.CONSTRUCTOR, K.DESTRUCTOR) and n.is_definition():
            # the host's own member ctor / dtor (a C-only class's or a method-written-as-ctor's real form)
            rec, how = n.semantic_parent, ("ctor definition" if n.kind == K.CONSTRUCTOR else "dtor definition")
        if rec is not None:
            out.append((C.layout(rec), qual_name(rec), how))
            # its member sub-objects (and its bases' members), built / destroyed with it: a hand store into an
            # embedded member's vptr (cList's sentinels, cUIGroup's mList) is answered by the outer class
            for mrec, path in member_records(rec):
                out.append((C.layout(mrec), qual_name(mrec), "%s %s (member %s)" % (how, qual_name(rec), path)))
    return out


def member_records(rec, path="", seen=None):
    """[(record cursor, member path)]: the class-typed data members of rec and of its bases, recursively (arrays
    by element)."""
    seen = set() if seen is None else seen
    d = rec.get_definition()
    if d is None or d.get_usr() in seen:
        return []
    seen.add(d.get_usr())
    out = []
    for ch in d.get_children():
        if ch.kind == K.CXX_BASE_SPECIFIER:
            bd = ch.type.get_canonical().get_declaration()
            if bd is not None and bd.kind in RECORDS:
                out += member_records(bd, path, seen)
        elif ch.kind == K.FIELD_DECL:
            t = ch.type.get_canonical()
            while t.kind in (ci.TypeKind.CONSTANTARRAY, ci.TypeKind.INCOMPLETEARRAY):
                t = t.element_type.get_canonical()
            md = t.get_declaration()
            if t.kind == ci.TypeKind.RECORD and md is not None and md.kind in RECORDS:
                p = path + "." + ch.spelling if path else ch.spelling
                out.append((md, p))
                out += member_records(md, p, set(seen))
    return out


def demangle_class(m):
    """`4cFoo` / `Q24RCMP7DECODER` -> `cFoo` / `RCMP::DECODER`."""
    q = re.match(r"Q(?:_(\d+)_|(\d))(.*)", m)
    parts, rest = [], (q.group(3) if q else m)
    n = int(q.group(1) or q.group(2)) if q else 1
    for _ in range(n):
        d = re.match(r"(\d+)(.*)", rest)
        if not d:
            return None
        ln = int(d.group(1))
        parts.append(d.group(2)[:ln])
        rest = d.group(2)[ln:]
    return "::".join(parts)


VTBL = re.compile(r"\b(\w+_vtbl)\b(?!\s*\[)")
NEWKW = re.compile(r"\bnew\s*\(")


def balanced(text, i, op="(", cl=")"):
    """text[i] == op: the index just past its matching cl (len(text) if unbalanced)."""
    d = 0
    for j in range(i, len(text)):
        if text[j] == op:
            d += 1
        elif text[j] == cl:
            d -= 1
            if d == 0:
                return j + 1
    return len(text)


def view_struct(src, name):
    """(base name or None, body text) of a struct / class defined in the unit, or None."""
    m = re.search(r"\b(?:struct|class)\s+%s\s*(?::\s*(?:public\s+)?(\w+)\s*)?\{" % re.escape(name), src)
    if not m:
        return None
    b = m.end() - 1
    return m.group(1), src[b:balanced(src, b, "{", "}")]


def view_ctors(name, body):
    """[(params, init list, body)] of the constructors written in a view's body."""
    out = []
    for m in re.finditer(r"\b%s\s*\(" % re.escape(name), body):
        p0 = m.end() - 1
        p1 = balanced(body, p0)
        rest = body[p1:]
        mm = re.match(r"\s*(?::([^{;]*))?\{", rest)
        if not mm:
            continue
        b0 = p1 + mm.end() - 1
        out.append((body[p0 + 1:p1 - 1].strip(), mm.group(1) or "", body[b0:balanced(body, b0, "{", "}")]))
    return out


def nargs(text):
    text = text.strip()
    if not text or text == "void":
        return 0
    d, n = 0, 1
    for ch in text:
        if ch in "([{<":
            d += 1
        elif ch in ")]}>":
            d -= 1
        elif ch == "," and d == 0:
            n += 1
    return n


def view_vtable(src, name, args, depth=0):
    """The vtable a view's construction leaves in the object: the view's own ctor body's last vptr store, else a
    vtable its init list passes to the base, else the base view's (its ctor picked by argument count)."""
    if depth > 6:
        return None
    v = view_struct(src, name)
    if v is None:
        return None
    base, body = v
    ctors = view_ctors(name, body)
    if not ctors:
        return view_vtable(src, base, "", depth + 1) if base else None
    want = nargs(args)
    c = [x for x in ctors if nargs(x[0]) == want] or ctors
    params, init, cbody = c[0]
    st = STORE.findall(COMMENT.sub(" ", cbody))
    if st:
        return st[-1]
    iv = VTBL.findall(init)
    if iv:
        return iv[-1]
    if base:
        m = re.search(r"\b%s\s*\(" % re.escape(base), init)
        bargs = init[m.end():balanced(init, m.end() - 1) - 1] if m else ""
        return view_vtable(src, base, bargs, depth + 1)
    return None


def view_stores(src, htext):
    """The vptr stores of the views a hand side constructs (`new (tag, 0, 0) sView(args)` / `new (p) sView`): the
    vtable passed to the view, else the one its ctor chain stores (view_vtable). Real classes are not views."""
    out = []
    for m in NEWKW.finditer(htext):
        e = balanced(htext, m.end() - 1)
        mm = re.match(r"\s*(\w+)\s*", htext[e:])
        if not mm:
            continue
        name = mm.group(1)
        a0 = e + mm.end()
        args = ""
        if a0 < len(htext) and htext[a0] == "(":
            args = htext[a0 + 1:balanced(htext, a0) - 1]
        av = VTBL.findall(args)
        if av and view_struct(src, name) is not None:
            out.append(av[-1])
            continue
        vt = view_vtable(src, name, args)
        if vt:
            out.append(vt)
    return out


def store_class(R: Retail, label):
    """The class a vptr store's label belongs to. A secondary table that several classes equate
    (cRider_cScriptObjRider_vtbl: cRider and the classes derived from it) belongs to the class it is named after."""
    keys = R.label_all.get(label) or ([R.label_cls[label]] if label in R.label_cls else [])
    names = [demangle_class(k[0]) for k in keys]
    for n in sorted(names, key=len, reverse=True):
        if label.startswith(n + "_"):
            return n
    if names:
        return names[0]
    return label[:-len("_vtbl")]


def worst(a, b):
    order = {"PASS": 0, "UNRESOLVED": 1, "FAIL": 2}
    return a if order[a] >= order[b] else b


def check_pairs(R, C, hands, hosts, both):
    """Pair hand slot calls with the host's virtual member calls (source order) -> [(verdict, text)]."""
    res = []
    hv = [h for h in hosts if h["virtual"] or h["qualified"]]
    for u in both:      # a real call that the hand side makes too is not a counterpart
        for i, h in enumerate(hv):
            if h["usr"] == u["usr"]:
                del hv[i]
                break
    if len(hands) != len(hv):
        names = ", ".join(h["name"] for h in hosts) or "no member call"
        res.append(("FAIL", "%d hand slot call(s), #else has %d virtual call(s) (%s)" % (len(hands), len(hv),
                                                                                        names)))
    for hc, h in zip(sorted(hands, key=lambda x: x["off"]), sorted(hv, key=lambda x: x["off"])):
        if not isinstance(hc["k"], int):
            res.append(("UNRESOLVED", "no fixed slot in %s" % hc["text"]))
            continue
        if h["qualified"]:
            res.append(("FAIL", "%s is a qualified call (no virtual dispatch)" % h["name"]))
            continue
        if hc.get("sret") and not h.get("sret"):
            res.append(("FAIL", "slot %d: hand passes a result address first, but %s returns no struct" % (
                hc["k"], h["name"])))
            continue
        if hc["nargs"] != h["nargs"]:
            res.append(("FAIL", "slot %d: hand passes %d argument(s), %s takes %d" % (hc["k"], hc["nargs"],
                                                                                     h["name"], h["nargs"])))
            continue
        res.append(check_call(R, C, hc["cls"], hc["root"], hc["k"], h["cls"], h["key"]))
    return res


def switch_cases(v: View, nodes):
    """For a host `switch (slot)`: [(case value, [nodes of that case])]."""
    out = []
    for sw in (n for n in nodes if n.kind == K.SWITCH_STMT):
        body = next((c for c in sw.get_children() if c.kind == K.COMPOUND_STMT), None)
        if body is None:
            continue
        cur = None
        for st in body.get_children():
            s = st
            while s.kind in (K.CASE_STMT, K.DEFAULT_STMT):
                if s.kind == K.CASE_STMT:
                    val = strip(list(s.get_children())[0])
                    try:
                        num = val.referenced.enum_value if val.kind == K.DECL_REF_EXPR else int(
                            v.text(val).rstrip("uUlL"), 0)
                    except (ValueError, AttributeError):
                        num = None
                    cur = [num, []]
                    out.append(cur)
                else:
                    cur = None
                ch = list(s.get_children())
                s = ch[-1] if ch else None
                if s is None:
                    break
            if cur is not None and s is not None:
                cur[1].extend(s.walk_preorder())
    return out


def check_site(R, C, hv: View, sv: View, site: Site):
    """-> (verdict, text) for one dual-form site."""
    if site.host is None:
        return "FAIL", "no #else branch"
    htext = COMMENT.sub(" ", hv.src[site.hand[0]:site.hand[1]])
    stext = COMMENT.sub(" ", sv.src[site.host[0]:site.host[1]])
    res = []
    defs = DEFINE.findall(htext)
    if defs:            # a unit macro: check it at each expansion
        sdefs = set(DEFINE.findall(stext))
        if not set(defs) <= sdefs:
            return "FAIL", "#else does not define %s" % ", ".join(sorted(set(defs) - sdefs))
        uses = 0
        for mi in hv.macros:
            if mi.spelling not in defs:
                continue
            lo, hi = mi.extent.start.offset, mi.extent.end.offset
            hands = hand_calls(hv, C, hv.inside(lo, hi + 1))
            ks = macro_slot(htext, mi.spelling, hv.src[lo:hi])
            for h in hands:
                if ks is not None and h["k"] != ks:
                    h["k"] = ks     # the AST's literal text inside an expansion is the invocation's
            hosts = member_calls(sv, C, sv.inside(lo, hi + 1))
            vh, both = view_hand_calls(R, C, member_calls(hv, C, hv.inside(lo, hi + 1)))
            hands += vh
            uses += 1
            res += check_pairs(R, C, hands, hosts, both)
        if not uses:
            return "UNRESOLVED", "macro %s is never expanded here" % ", ".join(defs)
        return summarize(res, "macro %s, %d use(s)" % (",".join(defs), uses))
    hn = hv.inside(*site.hand)
    sn = sv.inside(*site.host)
    hands = hand_calls(hv, C, hn)
    hosts = member_calls(sv, C, sn)
    vh, both = view_hand_calls(R, C, member_calls(hv, C, hn))
    hands += vh     # a virtual call through a view class is a hand slot call too
    stores = STORE.findall(htext)
    vstores = view_stores(COMMENT.sub(" ", hv.src), htext)
    # constructor / destructor calls by a C name (`(cX*)cX_cX(cMemMan_alloc(..), ..)`, `_$_2cX(p, 3)`): the #else
    # must build / destroy that class, as for a vptr store
    xl = hv.xtor_labels()
    cnamed = []
    for n in hn:
        if n.kind == K.CALL_EXPR and n.referenced is not None and n.referenced.kind == K.FUNCTION_DECL:
            sym = asm_label(n.referenced) or n.referenced.spelling
            if sym in xl:
                cnamed.append((sym,) + xl[sym])
    built = built_classes(sv, C, sn)
    if not built:
        built = helper_built(sv, C, sn)
    what = []
    for lab in stores + vstores:
        sname = store_class(R, lab)
        SL = pick(C, sname)
        ok = [b for b in built if b[1] == sname or (SL is not None and b[0] is not None and C.is_base(SL, b[0]))]
        if ok:
            res.append(("PASS", "store %s: #else %s %s" % (lab, ok[0][2], ok[0][1])))
        elif built:
            res.append(("FAIL", "store %s (%s): #else builds %s" % (lab, sname, ", ".join(sorted(
                {b[1] for b in built})))))
        else:
            res.append(("FAIL", "store %s (%s): #else constructs, destroys or deletes nothing" % (lab, sname)))
    if stores:
        what.append("%d store(s)" % len(stores))
    if vstores:
        what.append("%d view store(s)" % len(vstores))
    for sym, cname, kind in cnamed:
        CL = pick(C, cname)
        want = ("new", "ctor", "ctor definition") if kind == "ctor" else ("delete", "dtor", "dtor definition")
        # a ctor is answered by building that class or one derived from it (a base ctor call inside a derived
        # class's construction); a dtor also by deleting through a base (a virtual destructor)
        ok = [b for b in built if how_kind(b[2]) in want and (b[1] == cname or (
            CL is not None and b[0] is not None and (C.is_base(CL, b[0]) or (kind == "dtor" and C.is_base(b[0], CL)))))]
        if ok:
            res.append(("PASS", "%s %s by C name %s: #else %s %s" % (kind, cname, sym, ok[0][2], ok[0][1])))
        elif (stores or vstores) and built:
            # inside a constructor / destructor body (the stores are checked above): a base or member ctor called by
            # C name whose class the fork's model doesn't make a base or member of the class built is a class-model
            # gap (cFEStateRiderDetail written out flat, cRollerModifier's cRigidBody), not a host-call bug
            res.append(("UNRESOLVED", "%s %s by C name %s: not a base or member of %s in the fork's class model" % (
                kind, cname, sym, ", ".join(sorted({b[1] for b in built if how_kind(b[2]) in want})) or "the class")))
        else:
            res.append(("FAIL", "%s %s by C name %s: #else %s" % (kind, cname, sym, "builds " + ", ".join(sorted(
                {b[1] for b in built})) if built else "constructs, destroys or deletes nothing")))
    if cnamed:
        what.append("%d C-name %s call(s)" % (len(cnamed), "ctor / dtor"))
    var = [h for h in hands if not isinstance(h["k"], int)]
    if var:
        cases = switch_cases(sv, sn)
        if not cases:
            res.append(("FAIL", "variable slot (%s) but #else has no switch on it" % var[0]["text"]))
        for num, body in cases:
            hs = [h for h in member_calls(sv, C, body) if h["virtual"]]
            if num is None or not hs:
                continue
            fake = dict(var[0], k=num)
            res += check_pairs(R, C, [fake], hs[:1], [])
        what.append("slot switch, %d case(s)" % sum(1 for c in cases if c[0] is not None))
        hands = [h for h in hands if isinstance(h["k"], int)]
        if not hands:
            return summarize(res, ", ".join(what))
        hosts = [h for h in hosts if not any(h["off"] == x.extent.start.offset for _, b in cases for x in b)]
    if stores:          # the host's own ctor / dtor calls answer the stores, not the slot calls
        hosts = [h for h in hosts if h["key"] != "~"]
    # g++ 2.95's slot 1 is the destructor (`vt[1].fn(vthis(p, vt[1]), 3)` deletes p): a host `delete` of, or
    # destructor call on, the same class (or a base / derived one) answers it
    for hc in [h for h in hands if h["k"] == 1 and h.get("view", "~") == "~"]:   # a view's slot 1 is its method's
        hl = hc.get("cls")
        ok = [b for b in built if b[2] in ("delete", "dtor") and (hl is None or (b[0] is not None and (
            b[0] is hl or C.is_base(hl, b[0]) or C.is_base(b[0], hl))))]
        if ok:
            note = "" if hl is not None else " (class unresolved)"
            res.append(("PASS", "slot 1 (destructor): #else %s %s%s" % (ok[0][2], ok[0][1], note)))
            hands = [h for h in hands if h is not hc]
    if hands:
        if stores and built and not [h for h in hosts if h["virtual"]]:
            what.append("%d call(s) inside the real ctor / dtor, not checked" % len(hands))
        else:
            res += check_pairs(R, C, hands, hosts, both)
            what.append("%d call(s)" % len(hands))
    if not res:
        if declarations_only(hv, hn) and declarations_only(sv, sn):
            # both sides only declare (a ctor's asm label kept PS2-only, a host-only declaration): no call, store or
            # definition to check
            return "DECL", "declarations only"
        return "UNRESOLVED", "no hand call or vptr store found on the #if side"
    return summarize(res, ", ".join(what))


def declarations_only(v: View, nodes):
    """No node is inside a function body or is a function definition."""
    for n in nodes:
        if v.func.get(n.hash) is not None:
            return False
        if n.kind in (K.FUNCTION_DECL, K.CXX_METHOD, K.CONSTRUCTOR, K.DESTRUCTOR, K.FUNCTION_TEMPLATE) and \
                n.is_definition():
            return False
    return True


def summarize(res, what):
    v = "PASS"
    for r, _ in res:
        v = worst(v, r)
    first = next((t for r, t in res if r == v), res[0][1] if res else "")
    return v, "%s: %s" % (what, first) if what else first


def includer(root: Path, rel):
    """A yaml unit that includes the header rel (directly)."""
    tail = rel.split("include/", 1)[-1]
    pat = re.compile(r'#\s*include\s*"%s"' % re.escape(tail))
    for u in yaml_units(FORK):
        p = root / u
        if p.exists() and pat.search(p.read_text(encoding="latin-1")):
            return u
    return None


def site_mode(R: Retail, root: Path, files):
    dual = {}
    for top in ("include", "src"):
        for p in sorted((root / top).rglob("*")):
            if p.suffix in (".h", ".hpp", ".cpp", ".c", ".inc"):
                t = p.read_text(encoding="latin-1")
                if RV_LINE.search(t):
                    dual[str(p.relative_to(root))] = t
    targets = [os.path.normpath(str(Path(f).resolve().relative_to(root))) for f in files] if files else sorted(dual)
    if not any(find_sites(t, dual.get(t, "")) for t in targets):
        print("vslot: 0 PASS, 0 FAIL, 0 UNRESOLVED (no RETAIL_VTABLES sites)")
        return 0
    C = global_classes(root, quiet=True)    # every class (of the tree checked), for the derived classes
    counts = collections.Counter()
    for rel in targets:
        text = dual.get(rel) or (root / rel).read_text(encoding="latin-1")
        sites = find_sites(rel, text)
        if not sites:
            continue
        unit = rel if rel.endswith((".cpp", ".c")) else includer(root, rel)
        if unit is None:
            for s in sites:
                counts["UNRESOLVED"] += 1
                print("UNRESOLVED %s:%d no unit includes this header" % (rel, s.line))
            continue
        on = {k: view(t, True) for k, t in dual.items()}
        off = {k: view(t, False) for k, t in dual.items()}
        for d, t in ((on, text), (off, text)):
            d.setdefault(rel, view(t, d is on))
        hv = View(root, unit, rel, on, C)
        sv = View(root, unit, rel, off, C)
        for s in sites:
            try:
                verdict, why = check_site(R, C, hv, sv, s)
            except Exception as e:      # a parse shape the checker does not know: never a silent PASS
                verdict, why = "UNRESOLVED", "checker error: %s" % e
            if not s.label_ok:
                why += " (#endif not labelled /* RETAIL_VTABLES */)"
            counts[verdict] += 1
            print("%s %s:%d %s" % (verdict, rel, s.line, why))
    print("vslot: %d PASS, %d FAIL, %d UNRESOLVED, %d declaration-only" % (
        counts["PASS"], counts["FAIL"], counts["UNRESOLVED"], counts["DECL"]))
    return 1 if counts["FAIL"] else 0


# --- inventory mode -----------------------------------------------------------------------------------------------

def from_calls(R: Retail, C: Classes, path, verbose=False):
    rows = []
    if path.endswith(".jsonl"):
        rows = [json.loads(x) for x in open(path)]
    else:
        for r in csv_rows(path):
            r["k"] = int(r["slot"]) if r["slot"].lstrip("-").isdigit() else None
            r["cls"], r["meth"], r["file"] = r["class"] or None, r["method"] or None, r["unit"]
            r["args"] = None
            rows.append(r)
    counts, why = collections.Counter(), collections.Counter()
    fails = []
    for r in rows:
        k, cls, meth = r.get("k"), r.get("cls"), r.get("meth")
        L = pick(C, cls)
        root = pick(C, r.get("root")) if r.get("root") not in (None, "VPTR_AT") else None
        if not isinstance(k, int) or L is None or not meth:
            counts["UNRESOLVED"] += 1
            why["no fixed slot" if not isinstance(k, int) else "no class / method"] += 1
            continue
        keys = [kk for kk in L.virtuals if mname(kk) == (meth if not meth.startswith("~") else "~")]
        if len(keys) > 1 and r.get("args") is not None:
            keys = [kk for kk in keys if L.virtuals[kk].nargs == len(r["args"])] or keys
        if len(keys) != 1:
            counts["UNRESOLVED"] += 1
            why["overloaded method" if keys else "method not virtual"] += 1
            continue
        verdict, text = check_call(R, C, L, root, k, L, keys[0])
        counts[verdict] += 1
        if verdict == "UNRESOLVED":
            why[re.sub(r" for \S+.*", "", text)] += 1
        if verdict == "FAIL":
            fails.append("%s:%s %s" % (r.get("file"), r.get("line"), text))
    print("vslot from-calls: %d hand calls; %d agree with retail, %d differ, %d unresolved" % (
        len(rows), counts["PASS"], counts["FAIL"], counts["UNRESOLVED"]))
    for t, n in why.most_common():
        print("  unresolved: %s %d" % (t, n))
    for f in fails[: (None if verbose else 25)]:
        print("  FAIL " + f)
    if len(fails) > 25 and not verbose:
        print("  ... %d more (-v)" % (len(fails) - 25))
    return 1 if fails else 0


def csv_rows(path):
    import csv
    return list(csv.DictReader(open(path), delimiter="\t"))


def main():
    ap = argparse.ArgumentParser(description="vslot_check (see the module docstring)")
    ap.add_argument("--classes", action="store_true", help="class mode")
    ap.add_argument("--views", action="store_true", help="views mode")
    ap.add_argument("--from-calls", metavar="FILE", help="inventory mode over calls.jsonl / calls.tsv")
    ap.add_argument("--files", nargs="+", metavar="F", help="site mode on these files (paths under --root)")
    ap.add_argument("--root", default=str(FORK), help="source tree (default: the fork)")
    ap.add_argument("-v", "--verbose", action="store_true")
    a = ap.parse_args()
    root = Path(a.root).resolve()
    R = Retail(FORK, root)
    if a.classes:
        sys.exit(class_mode(R, global_classes(root), a.verbose))
    if a.views:
        sys.exit(views_mode(R, root, a.verbose))
    if a.from_calls:
        sys.exit(from_calls(R, global_classes(root), a.from_calls, a.verbose))
    sys.exit(site_mode(R, root, a.files))


if __name__ == "__main__":
    main()
