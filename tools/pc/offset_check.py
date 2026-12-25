#!/usr/bin/env python3
"""offset_check: raw byte offsets into a class whose host (i386 clang) layout differs from the retail one.

    tools/.venv-clang/bin/python tools/pc/offset_check.py [--root DIR] [--drafts [--draft-dir D ..]] [-v | --all]
                                                             [--tsv FILE] [--count] [--files F ..] [--jobs N]
    tools/pc/offset_check.py --selftest | --getters       the regression test / the getter table
    tools/pc/offset_check.py --map TYPE:OFF[,OFF..] ..    the member at a retail offset and where it sits on the host
    tools/pc/offset_check.py --classes                    the classes whose CHECK_OFFSET members move on the host

(re-executes itself under tools/.venv-clang when libclang is missing). Read-only on the fork.

Why: a draft or a src function that reads `*(int*)((char*)p + 0x364)` means the retail member at 0x364. On the host
that member can sit elsewhere: g++ 2.95 puts the vptr after the first polymorphic class's data and clang at 0, so
every member of a class derived from (or holding) such a class shifts (cRider's state +16, cWScriptMan +4, cSSXAudio
-16, tActiveAvalancheNode's tail +16 ...). pun_check.py lists retail-layout uses of polymorphic classes at a known
field; this tool maps every literal offset through the retail CHECK_OFFSETs to the member that holds it (the nearest
one at or below the offset) and that member's host offset, so it also covers the plain classes that move, offsets
inside a member, and the drafts.

The layout: every CHECK_OFFSET(T, f, off) in include/ and src/ (with T's base chain's, a base at retail offset 0, as
`class T : public B`) is the retail table; the host offset of each is __builtin_offsetof(T, f) in a probe parsed with
the host flags (a header: common.h + the header; a src file: its own text), and the member's size. A class moves when
one of its probed members has another host offset.
The sites (every unit the host links, host/ but host/stubs, and with --drafts the host drafts spliced as
host_build.py splices them; abi_check.draft_plan): an integer literal added to / subtracted from, or a subscript of,
a byte / scalar pointer or an integer made from an object of a probed class T, a dereference of one at offset 0,
and a member read through an ad-hoc view struct laid over one (`((sPad_D5A8*)game)->f0C`: the view member's offset).
The object is known when, through parens and casts, the expression is
  type      a pointer to T (`(char*)this + 0x10`, `(u8*)&s->sub + 4`: the member's own class); a conversion to a
            probed class pointer on the way says what it is (`(char*)static_cast<cRider*>(this)`: cRider)
  name      a void* / char* parameter 0 of a non-static free function named `T_..` (the splat naming:
            `cRider::loadRider(void* self)`)
  helper    a void* / char* (or view) parameter of a static or inline helper when every call in the unit passes an
            object of one class and the helper's address is not taken (interprocedural within the unit)
  global    a global void* / char* named `T_..` (`cWScriptMan_TheWScriptMan`; not an array: a static member's own)
  gvar      a global void* / char* that some unit declares as a pointer to T (`SharedLoginMan`)
  call      a void* / char* call result: the getter table. Phase A walks every unit first and records what each
            function's result points to: a probed class pointer result type, or its return statements bound by
            these same rules (all of them agreeing; `return 0` ignored), following calls up to 3 hops
            (cSSXApp::getMCManager -> cMCOverlayManager_getManager -> cMCOverlayManager_instance). --getters lists it
  getname   a call to a function with no body in any host unit named T_get / T_getThis / T_getInstance /
            T_getManager .. (T) or X_getY with a probed cY / Y
  chain     a pointer loaded from a pointer member of a known class (`*(char**)(game + 0xC)`: cGame::AI is a cAI*;
            an element of an array of pointers too; the member types come from the probe)
  view      through a view struct (no bases, not polymorphic, not probed, a view name `_D5A8` / `View` or a pad /
            unk member; not a view written for both layouts with RETAIL_VTABLES inside it: its offsets are the host's)
  local     a local initialised from one of these (after an assignment, only when every assignment stores the same
            class; a view local assigned a value of its own view type, `n = n->next`, keeps it)
The members: the CHECK_OFFSETs, and every other member of the probed classes placed by a checked member of the same
declaring class (Layout.inferred: a class's own members are contiguous in both layouts), so chains run through
unchecked pointer members too (SSXApp -> Game +0x84 -> mCurrentState +0x200).
Status: `wrong` the host offset of the member there differs (the read hits other bytes on the host), `same`, `?` not
known. Past the class's CHECK_SIZE the object is a derived one: the variable's other uses in the function name the
class (a cast to D*, a D* parameter, argument 0 of `D_..`: how `derived<..`), or every derived class (and record that
starts with the class) reaching the offset agrees (`{N derived}`); with none, the data after a header or an array's
next element (`<tail>`) and the element before (`<array>`) are `same` when the class does not move. Below the first
probed member of a plain class: `<head>`. Word 0 of a class that starts with g++ 2.95's virtual-base pointer:
`<vbase ptr>`, wrong (the host has the vptr there). A `~` marks an offset past the probed member's end.

Output: one line per class with wrong sites (sites, files), then `offset: N sites (..)`. -v lists the wrong sites
(file:line, function, class +offset = member(+d) retail R host H (delta) {how} [draft]); --all lists every site;
--tsv FILE writes them all; --count prints only `wrong wrong_in_drafts same unknown` (the full_check gate).
Baseline (round T2): `--drafts --count` = 55 0 ..: 55 known wrong sites in PS2-only code the host never runs
(bezierman.cpp's Render_B370 / SetTexture_B370 views 53, particle.cpp lineStripPacket_close 1,
cPS2FogParticleMan::platformrender 1; docs/port/RACE.md, offset_check's rules); a new wrong site raises the count.
Options:
  --root DIR    read the sources from DIR (a full copy of the fork's src/, include/ and host/); default the fork
  --drafts      splice the host drafts (abi_check --drafts: --draft-dir dirs first, then the root's host/drafts);
                a draft's sites are at the draft file's line
  --files F ..  report only the sites in these files (paths relative to the root, or draft paths)
  --getters     print the getter table (function -> the class its result points to) and stop
  --selftest    the regression test (SELFTEST): the crashes the tool missed (CA_01, CA_02, GP_01, PA_01, the
                transport map's mOverlayDone) on their pre-fix sources (the fork's git, or a draft kept beside
                its fix) must show as wrong sites, and one case per round T2 pattern as its `same` member
  --unbound     list the raw `(T*)x + N` offsets whose object is not known and stop
Limits: an object reached through a container or a pointer computed into an object (`p = (char*)o + 8`) is not
traced; a helper's parameter binds only from calls in its own unit (a header's helper: the first unit's walk); the
base chain is read from `class T : public B` lines (a qualified base, `public online::Event`, is not); a derived class
with no CHECK_OFFSET is not a candidate; the `name` binding trusts the splat naming (a callback's void* parameter, as
cSSXAudio_HandleUserChunk's message, is taken for the object); a negative offset is `?` but for the element before.
"""
import argparse
import collections
import os
import re
import shutil
import subprocess
import sys
import tempfile
from concurrent.futures import ProcessPoolExecutor
from pathlib import Path

sys.path.insert(0, str(Path(__file__).absolute().parent))
from paths import CLANG_HINT, CLANG_PY, FORK, WS  # noqa: E402  (tools/pc/paths.py)


def cli():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter,
                                 usage=argparse.SUPPRESS)
    ap.add_argument("--root", type=Path, default=FORK)
    ap.add_argument("--drafts", action="store_true")
    ap.add_argument("--draft-dir", type=Path, action="append")
    ap.add_argument("--files", nargs="*")
    ap.add_argument("--tsv", type=Path)
    ap.add_argument("--count", action="store_true")
    ap.add_argument("-v", action="store_true")
    ap.add_argument("--all", action="store_true")
    ap.add_argument("--map", nargs="*")
    ap.add_argument("--classes", action="store_true")
    ap.add_argument("--getters", action="store_true")
    ap.add_argument("--unbound", action="store_true")
    ap.add_argument("--selftest", action="store_true")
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
import abi_check as ac  # noqa: E402  (units, draft_plan)
import ctor_ret_check as crc  # noqa: E402  (the host parse flags, dialect, symbol)
import pun_check as pc  # noqa: E402  (libclang helpers: shape, literal, binop / unop, CHECK)

K, T = ci.CursorKind, ci.TypeKind
BASE = re.compile(r"^\s*(?:struct|class)\s+(\w+)\s*:\s*(?:public\s+)?(?!virtual)(\w+)", re.M)
SIZE = re.compile(r"\bCHECK_SIZE\(\s*(\w+)\s*,\s*(0x[0-9A-Fa-f]+|\d+)\s*\)")
PROBE = re.compile(r"^OC(\d+)_(\d+)_([OS])$")
PROBE_T = re.compile(r"^OC(\d+)_0_T$")
GLOBAL_PARENTS = (K.TRANSLATION_UNIT, K.NAMESPACE, K.LINKAGE_SPEC)
_SEEN = set()   # header function bodies already walked by this worker
_TEXT = {}      # header file -> lines (dual views)


# --- the layout table ------------------------------------------------------------------------------------------------

def check_files(root: Path):
    """{file rel: [(class, field, retail offset)]}, {class: retail size}, {class: base} from include/ and src/."""
    out, sizes, base = {}, {}, {}
    for top in ("include", "src"):
        for p in sorted((root / top).rglob("*")):
            if p.suffix not in (".h", ".hpp", ".c", ".cpp", ".inc"):
                continue
            text = p.read_text(encoding="latin-1")
            for m in BASE.finditer(text):
                base.setdefault(m.group(1), m.group(2))
            if "CHECK_OFFSET" not in text and "CHECK_SIZE" not in text:
                continue
            rows = [(c, f, int(o, 0)) for c, f, o in pc.CHECK.findall(text)]
            if rows:
                out[str(p.relative_to(root))] = rows
            for c, n in SIZE.findall(text):
                sizes.setdefault(c, int(n, 0))
    return out, sizes, base


def chain_rows(cls, own, base):
    """cls's CHECK rows and its base chain's (a non-virtual first base sits at retail offset 0)."""
    rows, seen, b = list(own.get(cls, [])), {cls}, base.get(cls)
    while b and b not in seen and len(seen) < 16:
        seen.add(b)
        rows += [(f, o) for f, o in own.get(b, [])]
        b = base.get(b)
    return rows


def parse(w, root, name, lang, rel, text):
    cwd = os.getcwd()
    os.chdir(root)
    try:
        return w["idx"].parse(name, args=lang + crc.HOST_FLAGS + ["-I" + str(Path(rel).parent),
                                                                   "-Wno-invalid-offsetof"],
                              unsaved_files=[(name, text)])
    finally:
        os.chdir(cwd)


def first_field(d, depth=0):
    """(the first data member of record d, depth-first through its bases, the class that declares it), or None."""
    if d is None or depth > 16:
        return None
    for ch in d.get_children():
        if ch.kind == K.CXX_BASE_SPECIFIER:
            got = first_field(pc.rec_def(ch.type), depth + 1)
            if got:
                return got
        elif ch.kind == K.FIELD_DECL and ch.spelling:
            return ch.spelling, d
    return None


def starts_with(d):
    """The record type of d's own first data member when d has no base class (`struct tPatchRecord { nash_Node
    m_iIntersect; ..`: a tPatchRecord is also a nash_Node), or None."""
    for ch in d.get_children():
        if ch.kind == K.CXX_BASE_SPECIFIER:
            return None
        if ch.kind == K.FIELD_DECL:
            t = ch.type.get_canonical()
            if t.kind != T.RECORD:
                return None
            r = pc.rec_def(t)
            return tuple(n for n in (pc.qual(r), r.spelling, r.type.spelling) if n) if r is not None else None
    return None


def vbase_first(d, depth=0):
    """g++ 2.95 puts a class's pointer to its virtual base (_vb$) first: true when d, or the base at its offset 0, has
    a direct virtual base (`struct cMusicSys : virtual cStreamSys`); clang has the vptr there."""
    if d is None or depth > 16:
        return False
    for ch in d.get_children():
        if ch.kind == K.CXX_BASE_SPECIFIER:
            if ci.conf.lib.clang_isVirtualBase(ch):
                return True
            return vbase_first(pc.rec_def(ch.type), depth + 1)
        if ch.kind == K.FIELD_DECL:
            return False
    return False


def all_fields(d, out, depth=0):
    """{field: the record that declares it} of d and its non-virtual bases (a field that hides a base's: d's)."""
    if d is None or depth > 16:
        return out
    for ch in d.get_children():
        if ch.kind == K.CXX_BASE_SPECIFIER and not ci.conf.lib.clang_isVirtualBase(ch):
            all_fields(pc.rec_def(ch.type), out, depth + 1)
        elif ch.kind == K.FIELD_DECL and ch.spelling:
            out[ch.spelling] = pc.qual(d) or d.spelling
    return out


def first_fields(tu, classes, starts=None):
    """{class: (its first data member, that member's retail offset)}: 0, or 4 when the class that declares it has a
    dynamic base with no data (g++ 2.95 then has the vptr at 0, as clang). starts gets {class: the record type names
    of its own first member} (starts_with)."""
    out = {}
    starts = {} if starts is None else starts

    def visit(c):
        for ch in c.get_children():
            if ch.kind in (K.NAMESPACE, K.LINKAGE_SPEC, K.UNEXPOSED_DECL):
                visit(ch)
            elif ch.kind in pc.RECS and ch.is_definition() and ch.spelling in classes and ch.spelling not in out:
                got = first_field(ch)
                if got:
                    f, owner = got
                    dyn = any(b.kind == K.CXX_BASE_SPECIFIER and pc.rec_def(b.type) is not None and
                              pc.rec_def(b.type).type.get_canonical().kind == T.RECORD and
                              pc.is_poly(pc.rec_def(b.type)) for b in owner.get_children())
                    out[ch.spelling] = (f, 4 if dyn else 0)
                    sw = starts_with(ch)
                    if sw:
                        starts[ch.spelling] = sw
                    if vbase_first(ch):
                        starts.setdefault("@vbase", set()).add(ch.spelling)
                    starts.setdefault("@fields", {})[ch.spelling] = all_fields(ch, {})
            elif ch.kind == K.TYPEDEF_DECL and ch.spelling in classes and ch.spelling not in out:
                d = pc.rec_def(ch.underlying_typedef_type)
                got = first_field(d) if d is not None and d.is_definition() else None
                if got:
                    out[ch.spelling] = (got[0], 0)
                    starts.setdefault("@fields", {})[ch.spelling] = all_fields(d, {})
                    sw = starts_with(d)
                    if sw:
                        starts[ch.spelling] = sw
    visit(tu.cursor)
    return out


def probe(job):
    """Parses one probe (worker): -> (rel, {(class, field): (host offset, size)}, {class: polymorphic})."""
    root, rel, items = job
    w = pc.lib()
    root = Path(root)
    if rel.startswith("include/"):
        head = '#include "common.h"\n#include "%s"\n' % rel[len("include/"):]
        name, lang = "offset_check_probe.cpp", ["-x", "c++", "-std=gnu++98"]
    else:
        head = crc.dialect((root / rel).read_text(encoding="latin-1")) + "\n"
        name = rel
        lang = ["-x", "c++", "-std=gnu++98"] if rel.endswith(".cpp") else ["-x", "c", "-std=gnu89"]
    first = head.count("\n") + 1
    classes = sorted({c for c, _ in items})
    starts = {}
    anchors = first_fields(parse(w, root, name, lang, rel, head), set(classes), starts)
    items = list(items) + [(c, f) for c, (f, _) in sorted(anchors.items()) if (c, f) not in items]
    fields = starts.pop("@fields", {})
    have = set(items)
    items += [(c, f) for c in classes for f in fields.get(c, ()) if (c, f) not in have]   # the unchecked members
    lines = []
    for i, (c, f) in enumerate(items):
        lines.append("enum { OC%d_0_O = (int)__builtin_offsetof(%s, %s) };" % (i, c, f))
        lines.append("enum { OC%d_0_S = (int)sizeof(((%s*)0)->%s) };" % (i, c, f))
        lines.append("typedef __typeof__(((%s*)0)->%s) OC%d_0_T;" % (c, f, i))
    for j, c in enumerate(classes):
        if lang[1] == "c++":
            lines.append("enum { OC%d_1_O = __is_polymorphic(%s) };" % (j, c))
        lines.append("enum { OC%d_2_O = (int)sizeof(%s) };" % (j, c))
    tu = parse(w, root, name, lang, rel, head + "\n".join(lines) + "\n")
    bad = {d.location.line for d in tu.diagnostics
           if d.severity >= ci.Diagnostic.Error and d.location.file is not None and
           d.location.file.name.endswith(name) and d.location.line >= first}
    vals, ptrs = {}, {}
    for e in tu.cursor.get_children():
        if e.kind not in (K.ENUM_DECL, K.TYPEDEF_DECL) or e.location.file is None or \
                not e.location.file.name.endswith(name):
            continue
        if e.location.line < first or e.location.line in bad:
            continue
        if e.kind == K.TYPEDEF_DECL:
            m = PROBE_T.match(e.spelling)
            got = ptr_target(e.underlying_typedef_type) if m else None
            if got:
                ptrs[items[int(m.group(1))]] = got
            continue
        for k in e.get_children():
            m = PROBE.match(k.spelling)
            if m:
                vals[(int(m.group(1)), m.group(2), m.group(3))] = k.enum_value
    host, poly, hsize = {}, {}, {}
    for i, (c, f) in enumerate(items):
        if (i, "0", "O") in vals and (i, "0", "S") in vals:
            host[(c, f)] = (vals[(i, "0", "O")], vals[(i, "0", "S")])
    for j, c in enumerate(classes):
        if (j, "1", "O") in vals:
            poly[c] = bool(vals[(j, "1", "O")])
        if (j, "2", "O") in vals:
            hsize[c] = vals[(j, "2", "O")]
    return rel, host, poly, {c: (f, r) for c, (f, r) in anchors.items() if (c, f) in host}, ptrs, hsize, \
        {c: sw for c, sw in starts.items() if c in classes or c == "@vbase"}, \
        {(c, f): dcl for c, fs in fields.items() for f, dcl in fs.items() if (c, f) in host}


def ptr_target(t):
    """((candidate class names), element size) of a pointer member (size 0) or an array of pointers, or None."""
    t = t.get_canonical()
    esz = 0
    if t.kind == T.CONSTANTARRAY:
        t = t.element_type.get_canonical()
        esz = max(t.get_size(), 1)
    if t.kind != T.POINTER or t.get_pointee().get_canonical().kind != T.RECORD:
        return None
    d = pc.rec_def(t.get_pointee())
    if d is None:
        return None
    return tuple(n for n in (pc.qual(d), d.spelling, d.type.spelling) if n), esz


class Layout:
    """Retail CHECK_OFFSETs and their host offsets: {class: [(retail off, field, host off, size)]} sorted."""

    def __init__(self, root: Path, jobs: int):
        files, self.sizes, base = check_files(root)
        own = collections.defaultdict(list)
        home = {}
        for rel, rows in files.items():
            for c, f, o in rows:
                own[c].append((f, o))
                home.setdefault(c, rel)
        work = collections.defaultdict(list)   # probe file -> [(class, field)]
        for c, rel in home.items():
            for f, _ in chain_rows(c, own, base):
                if (c, f) not in work[rel]:
                    work[rel].append((c, f))
        host, self.poly, anchor, self.ptrs, self.hsize, starts = {}, {}, {}, {}, {}, {}
        self.vbase = set()   # the classes whose retail word 0 is g++ 2.95's virtual-base pointer
        decl = {}            # (class, field) -> the record that declares the field
        with ProcessPoolExecutor(jobs) as ex:
            for rel, h, p, an, pt, hs, sw, dc in ex.map(probe, [(str(root), r, it)
                                                                for r, it in sorted(work.items())]):
                host.update(h)
                self.poly.update(p)
                anchor.update(an)
                self.ptrs.update(pt)
                self.hsize.update(hs)
                self.vbase |= sw.pop("@vbase", set())
                decl.update(dc)
                starts.update(sw)
        self.rows = {}
        self.unprobed = set()
        for c in home:
            rows = {(o, f) for f, o in chain_rows(c, own, base)}
            if c in anchor and anchor[c][0] not in {f for _, f in rows}:
                rows.add((anchor[c][1], anchor[c][0]))   # the first data member: below the first CHECK_OFFSET
            rows = sorted(rows)
            out = [(o, f) + host[(c, f)] for o, f in rows if (c, f) in host]
            out += self.inferred(c, out, host, decl)
            out.sort()
            if out:
                self.rows[c] = out
            else:
                self.unprobed.add(c)
        # the classes an object of B can really be: B's derived classes (`class D : public B`, a base at retail
        # offset 0) and the records that start with a B member, transitively
        up = collections.defaultdict(set)
        for c in self.rows:
            if base.get(c) in self.rows:
                up[c].add(base[c])
            for n in starts.get(c, ()):
                if n in self.rows and n != c:
                    up[c].add(n)
        self.desc = collections.defaultdict(set)
        for c in self.rows:
            todo, seen = list(up.get(c, ())), set()
            while todo:
                b = todo.pop()
                if b in seen or b == c:
                    continue
                seen.add(b)
                self.desc[b].add(c)
                todo += up.get(b, ())

    @staticmethod
    def inferred(c, out, host, decl):
        """c's members with no CHECK_OFFSET, placed by the checked member of the same declaring class at or before it
        on the host, else the first one after it (a class's own members are contiguous in both layouts: the vptr goes
        after the first polymorphic class's own data, and before a derived class's): retail = host - its delta."""
        names = {f for _, f, _, _ in out}
        taken = {o: h for o, _, h, _ in out}
        got = []
        for (cc, f), dcl in decl.items():
            if cc != c or f in names:
                continue
            h, size = host[(c, f)]
            near = [(hh, o) for o, ff, hh, _ in out if decl.get((c, ff)) == dcl and hh <= h]
            after = [(hh, o) for o, ff, hh, _ in out if decl.get((c, ff)) == dcl and hh > h]
            if not near and not after:
                continue
            hh, o = max(near) if near else min(after)
            r = h - (hh - o)
            if r < 0 or taken.get(r, h) != h:
                continue
            got.append((r, f, h, size))
        return got

    def members(self, names):
        """{class: [(retail off, size, the probed class its pointer member points to or None, element size)]}."""
        out = {}
        for c, rows in self.rows.items():
            out[c] = []
            for o, f, _, size in rows:
                pt = self.ptrs.get((c, f))
                cls = next((n for n in pt[0] if n in names), None) if pt else None
                out[c].append((o, size, cls, pt[1] if pt else 0))
        return out

    def moves(self, c):
        return any(h != o for o, _, h, _ in self.rows.get(c, ()))

    def judge(self, c, off):
        """(status, member, retail, host) of retail offset off in an object of class c (main's columns). Inside c's
        CHECK_SIZE: its probed member there. Past it, a derived object: the classes it can be (desc) that reach
        off, when they all agree (member `{N derived}`, or the one's `D::f`); with none, an array of c or the data
        after a header (`<tail>`), or the element before (`<array>`; one over 0x10 bytes: not a new[] cookie), is
        `same` when c does not move and its host size is the retail one. Below c's first probed member: `same`
        (`<head>`) when c is not polymorphic and that member does not move. Word 0 of a class that starts with g++
        2.95's virtual-base pointer (vbase_first) is `wrong` (`<vbase ptr>`)."""
        size = self.sizes.get(c, 1 << 30)
        if 0 <= off < 4 and c in self.vbase:   # retail: the _vb$ pointer; the host has the vptr there
            return "wrong", "<vbase ptr>", "0x0", "<vptr>"
        if 0 <= off < size:
            got = self.at(c, off)
            if got is not None:
                fld, d, h, past = got
                return (("wrong" if h != off else "same") + ("~" if past else ""), fld + ("+0x%X" % d if d else ""),
                        "0x%X" % (off - d), "0x%X" % h)
            rows = self.rows.get(c)
            if rows and not self.poly.get(c) and rows[0][0] == rows[0][2]:
                return "same", "<head>", "0x%X" % off, "0x%X" % off
            return "?", "", "", ""
        if off < 0:   # the element before (`(tSpringNode*)((int)nd - 0x50)`); else a container or an array cookie
            if 0x10 < size < (1 << 30) and off == -size and not self.moves(c) and self.hsize.get(c) == size:
                return "same", "<array>", "0x%X" % off, "0x%X" % off
            return "?", "", "", ""
        cands = [d for d in sorted(self.desc.get(c, ())) if off < self.sizes.get(d, 1 << 30) and self.at(d, off)]
        if cands:
            got = {d: self.judge(d, off) for d in cands}
            st = {g[0].rstrip("~") for g in got.values()}
            if len(st) == 1 and "?" not in st:
                one = next(iter(got.values()))
                hosts = {g[3] for g in got.values()}
                member = ("%s::%s" % (cands[0], one[1])) if len(cands) == 1 else "{%d derived}" % len(cands)
                return st.pop(), member, "0x%X" % off, hosts.pop() if len(hosts) == 1 else "?"
            return "?", "", "", ""
        if not self.desc.get(c) and not self.moves(c) and self.hsize.get(c) == self.sizes.get(c):
            return "same", "<tail>", "0x%X" % off, "0x%X" % off
        return "?", "", "", ""

    def at(self, c, off):
        """(member, delta inside it, host offset, past its end) of retail offset off in class c, or None."""
        best = None
        for row in self.rows.get(c, ()):
            if row[0] <= off:
                best = row
        if best is None:
            return None
        o, f, h, size = best
        return f, off - o, h + (off - o), off - o >= max(size, 1)


# --- the sites -------------------------------------------------------------------------------------------------------

NULLS = (K.INTEGER_LITERAL, K.GNU_NULL_EXPR, K.CXX_NULL_PTR_LITERAL_EXPR)
PAD_FIELD = re.compile(r"^_?(pad|unk)", re.I)
GETTER = re.compile(r"_get(\w*)$")
SINGLETON = ("", "This", "Instance", "Manager", "Man", "Singleton", "Self")
_G = {"names": frozenset(), "memb": {}, "table": {}, "defined": frozenset(), "gvars": {}, "desc": {}, "sizes": {}}


def init_worker(names, memb, table, defined, gvars, desc=None, sizes=None):
    """A worker's shared tables: the probed classes, their pointer members, the getters, the typed globals, each
    class's derived classes (Layout.desc) and the retail sizes."""
    _G.update(names=names, memb=memb, table=table, defined=defined, gvars=gvars, desc=desc or {}, sizes=sizes or {})


def strip(e):
    """Through parens, implicit conversions and explicit casts."""
    while True:
        kids = list(e.get_children())
        if e.kind in pc.SEE_THRU + pc.CASTS and kids:
            e = kids[-1]
        else:
            return e


def arr_type(e):
    return e.type.get_canonical().kind in (T.CONSTANTARRAY, T.INCOMPLETEARRAY)


def byte_ptr(t):
    """A void* / char* / u8* (the splat naming's object pointer), not a pointer to wider scalars."""
    t = t.get_canonical()
    if t.kind != T.POINTER:
        return False
    p = t.get_pointee().get_canonical()
    return p.kind == T.VOID or (p.kind != T.RECORD and p.get_size() == 1)


def class_name(d, names):
    """The probed class name of a record definition (its qualified name, its spelling, a typedef of it)."""
    if d is None:
        return None
    for n in (pc.qual(d), d.spelling, d.type.spelling):
        if n in names:
            return n
    return None


def member_class(c, off):
    """The probed class a pointer member of class c at retail offset off points to (an element of an array of
    pointers too), or None."""
    best = None
    for row in _G["memb"].get(c, ()):
        if row[0] <= off:
            best = row
    if best is None:
        return None
    o, size, cls, esz = best
    d = off - o
    if cls is None or (d != 0 if esz == 0 else (d % esz or d >= size)):
        return None
    return cls


class Ctx:
    """One function body: its parameters, the locals it assigns again, its return statements."""
    __slots__ = ("fn", "args", "reassigned", "returns")

    def __init__(self, fn):
        self.fn, self.args = fn, [a.get_usr() or a.spelling for a in fn.get_arguments()]
        self.reassigned, self.returns = {}, []


class Scan:
    """phase A: what each function's void* / char* result points to (returns()) and the typed globals (gvars());
    phase B: the sites."""

    def __init__(self, root, rel, text, lmap, phase="B"):
        w = pc.lib()
        self.rel, self.root, self.lmap, self.phase = rel, str(root) + "/", lmap or [], phase
        self.names, self.table = _G["names"], _G["table"]
        self.lines = text.split("\n")
        self.sites, self.fn, self.ctxs, self.cands, self.loose = [], None, [], [], []
        self.calls = collections.defaultdict(list)   # function usr -> [(caller ctx, argument cursors)]
        self.uses = collections.defaultdict(list)    # (ctx id, variable usr) -> [its parents, nearest first]
        self.nrefs = collections.Counter()           # function usr -> references (calls, tables, address-of)
        self.pmemo, self.vmemo, self.lmemo = {}, {}, {}
        cpp = rel.endswith(".cpp")
        lang = (["-x", "c++", "-std=gnu++98"] if cpp else
                ["-x", "c", "-std=gnu11" if rel.startswith(("host/", "pc/")) else "-std=gnu89"])
        cwd = os.getcwd()
        os.chdir(root)
        try:
            self.tu = w["idx"].parse(rel, args=lang + crc.HOST_FLAGS + ["-I" + str(Path(rel).parent)],
                                     unsaved_files=[(rel, crc.dialect(text))])
        finally:
            os.chdir(cwd)
        self.prefixes = sorted(self.names, key=len, reverse=True)
        self.decls(self.tu.cursor)
        if phase == "B":
            for node, ctx, kind in self.cands:
                self.fn = ctx.fn
                getattr(self, kind)(node, ctx)

    def where(self, c):
        loc = c.location
        if loc.file is None:
            return None, 0
        f = loc.file.name
        if f.startswith(self.root):
            f = f[len(self.root):]
        elif f.startswith("/"):
            return None, 0
        if f == self.rel and self.lmap:
            shift = 0
            for inc, n, label, cmap in self.lmap:
                if loc.line <= inc:
                    break
                if loc.line <= inc + n:
                    i = loc.line - inc - 2
                    return label, (cmap[i] if 0 <= i < len(cmap) else 0)
                shift += n
            return f, loc.line - shift
        return f, loc.line

    # -- the walk: every body once, its candidate nodes, calls and assignments; then the sites --

    def decls(self, c):
        for ch in c.get_children():
            if ch.kind in (K.NAMESPACE, K.LINKAGE_SPEC, K.UNEXPOSED_DECL, K.CLASS_TEMPLATE) or ch.kind in pc.RECS:
                self.decls(ch)
            elif ch.kind in pc.FUNCS and ch.is_definition():
                f, line = self.where(ch)
                if f is None:
                    continue
                if f != self.rel and not f.startswith("tools/") and not f.startswith("/"):
                    key = (f, line, ch.spelling)   # a header's inline body: once per worker
                    if key in _SEEN:
                        continue
                    _SEEN.add(key)
                ctx = Ctx(ch)
                self.ctxs.append(ctx)
                self.collect(ch, ctx, [])
            elif ch.kind == K.VAR_DECL and ch.location.file is not None and ch.location.file.name == self.rel:
                self.refs(ch)   # a function in a table: its callers are not all known

    def refs(self, c):
        for ch in c.get_children():
            if ch.kind == K.DECL_REF_EXPR and ch.referenced is not None and ch.referenced.kind == K.FUNCTION_DECL:
                self.nrefs[ch.referenced.get_usr()] += 1
            self.refs(ch)

    def collect(self, c, ctx, stack):
        k = c.kind
        parent = stack[-1] if stack else None
        if k == K.BINARY_OPERATOR:
            op = pc.binop(c)
            if op == pc.ASSIGN:
                self.assign(c, ctx)
            elif op in (pc.ADD, pc.SUB) and self.phase == "B":
                self.cands.append((c, ctx, "arith"))
        elif k == K.ARRAY_SUBSCRIPT_EXPR and self.phase == "B":
            self.cands.append((c, ctx, "subscript"))
        elif k == K.UNARY_OPERATOR and self.phase == "B":
            if pc.unop(c) == pc.DEREF:
                self.cands.append((c, ctx, "deref"))
        elif k == K.MEMBER_REF_EXPR and self.phase == "B":
            if parent is None or parent.kind != K.MEMBER_REF_EXPR:   # `a.b.c`: the whole path is one site
                self.cands.append((c, ctx, "member"))
        elif k == K.CALL_EXPR:
            f = c.referenced
            if f is not None and f.kind == K.FUNCTION_DECL:
                self.calls[f.get_usr()].append((ctx, list(c.get_arguments())))
        elif k == K.DECL_REF_EXPR:
            r = c.referenced
            if r is not None and r.kind == K.FUNCTION_DECL:
                self.nrefs[r.get_usr()] += 1
            elif r is not None and r.kind in (K.VAR_DECL, K.PARM_DECL) and self.phase == "B":
                self.uses[(id(ctx), r.get_usr() or r.spelling)].append((c, stack[:-7:-1]))
        elif k == K.RETURN_STMT:
            ctx.returns.append(c)
        stack.append(c)
        for ch in c.get_children():
            self.collect(ch, ctx, stack)
        stack.pop()

    def assign(self, c, ctx):
        """A local assigned after its declaration (its initialiser no longer says what it holds)."""
        lhs = next(iter(c.get_children()), None)
        lhs = strip(lhs) if lhs is not None else None
        if lhs is not None and lhs.kind == K.DECL_REF_EXPR and lhs.referenced is not None:
            key = lhs.referenced.get_usr() or lhs.referenced.spelling
            first, rhs = ctx.reassigned.get(key, (c.extent.start.offset, []))
            rhs.append(list(c.get_children())[-1])
            ctx.reassigned[key] = (min(first, c.extent.start.offset), rhs)

    # -- binding: the class of the object a raw expression is made from --

    def owner(self, e, ctx, depth=0):
        """(class, how) of the object a raw expression is made from, or None."""
        if depth > 8:
            return None
        inner = e
        while inner.kind in pc.SEE_THRU + pc.CASTS and list(inner.get_children()):
            w, d, _ = pc.shape(inner.type)   # a conversion to a probed class pointer says what it is: the
            if w == "rec" and inner.type.get_canonical().kind == T.POINTER:   # static_cast<cRider*>(this)
                n = class_name(d, self.names)
                if n:
                    return n, "type"
            inner = list(inner.get_children())[-1]
        k = inner.kind
        kids = list(inner.get_children())
        canon = inner.type.get_canonical()
        if k == K.UNARY_OPERATOR and kids and canon.kind == T.POINTER and \
                kids[0].type.get_canonical().kind == T.RECORD:
            n = class_name(pc.rec_def(kids[0].type), self.names)
            return (n, "type") if n else None
        what, d, _ = pc.shape(inner.type)
        view = False
        if what == "rec":
            n = class_name(d, self.names)
            if n:
                return n, "type"
            if not self.is_view(d):
                return None
            view = True   # a pad / view struct pointer: where did it come from?
        ptr = view or what in ("scalar", "void") or pc.shape(e.type)[0] in ("scalar", "void")
        if k == K.CALL_EXPR:
            return self.call_owner(inner) if view or byte_ptr(inner.type) else None
        if k == K.UNARY_OPERATOR and kids and ptr and pc.unop(inner) == pc.DEREF:
            return self.loaded(self.addr(kids[0], ctx, depth + 1))   # *(char**)(game + 0xC)
        if k == K.ARRAY_SUBSCRIPT_EXPR and len(kids) == 2 and ptr:
            n, size = pc.literal(kids[1]), self.raw(kids[0])
            if n is None or size is None or pc.shape(kids[0].type)[0] == "int":
                return None
            at = self.addr(kids[0], ctx, depth + 1)
            return self.loaded((at[0], at[1] + n * size, at[2]) if at else None)
        if k == K.MEMBER_REF_EXPR and ptr:
            if arr_type(inner):
                return None   # `v->arr` is an address inside the object (arr_member), not a loaded pointer
            return self.loaded(self.view_member(inner, ctx, depth + 1))   # ((sPad_D5A8*)game)->f0C
        arr = canon.kind in (T.CONSTANTARRAY, T.INCOMPLETEARRAY)
        if k != K.DECL_REF_EXPR or (what not in ("scalar", "void") and not arr and not view):
            return None   # an integer holds an object only by an explicit cast from its pointer (`type`)
        r = inner.referenced
        if r is None:
            return None
        if r.kind == K.PARM_DECL:
            return self.param_owner(r, ctx, arr, depth)
        if r.kind == K.VAR_DECL:
            if r.semantic_parent is not None and r.semantic_parent.kind in GLOBAL_PARENTS:
                if arr or not (byte_ptr(r.type) or view):
                    return None   # `cX_mTable[i]`: a static member's own storage, not an object
                # a byte or view pointer global: by its name, or as another unit types its symbol (`extern
                # sMgr_20DF38* SSXApp_20DF38 __asm__("SSXApp")`: cSSXApp)
                sym = crc.symbol(r)
                cls = _G["gvars"].get(sym)   # first: `cGameState_mpGame` is cGameState::mpGame, a cGame*
                if cls:
                    return cls, "gvar"
                cls = self.prefix(r.spelling) or self.prefix(sym)
                return (cls, "global") if cls else None
            u = r.get_usr() or r.spelling
            first, rhs = ctx.reassigned.get(u, (1 << 62, []))
            key = (id(ctx), u, inner.extent.start.offset > first)
            if key not in self.lmemo:
                self.lmemo[key] = None   # recursion guard
                self.lmemo[key] = self.local_owner(r, ctx, rhs if key[2] else (), depth)
            return self.lmemo[key]
        return None

    def local_owner(self, r, ctx, rhs, depth):
        """A local: its initialiser's class; after an assignment, only when every assignment stores that class (a
        view pointer assigned a value of its own view type, `n = n->next`, keeps it)."""
        init = [x for x in r.get_children() if x.kind not in (K.TYPE_REF, K.NAMESPACE_REF, K.TEMPLATE_REF)]
        got = self.owner(init[-1], ctx, depth + 1) if init else None
        if rhs:
            own = pc.shape(r.type)
            own = own[1].get_usr() if own[0] == "rec" and own[1] is not None else None
            stored = set()
            for x in rhs:
                sx = pc.shape(x.type)
                if own and sx[0] == "rec" and sx[1] is not None and sx[1].get_usr() == own:
                    continue   # a node of the same view: the same class
                stored.add((self.owner(x, ctx, depth + 1) or (None,))[0])
            if got:
                stored.add(got[0])
            elif not init and len(stored) == 1 and None not in stored:
                got = (next(iter(stored)), "local")
            if len(stored) > 1:
                return None
        if not got:
            return None
        return got[0], "local" if got[1] in ("type", "name", "global", "local") else ("local<" + got[1])[:40]

    def param_owner(self, r, ctx, arr, depth):
        """A parameter: of a static (or inline) helper, the one class every call in the unit passes; parameter 0
        of a non-static free function named `T_..`, T."""
        fn = ctx.fn
        u = r.get_usr() or r.spelling
        if arr or u not in ctx.args or fn.kind != K.FUNCTION_DECL:
            return None   # a method's parameter 0 is not its object
        i = ctx.args.index(u)
        view = pc.shape(r.type)[0] == "rec" and self.is_view(pc.shape(r.type)[1])
        if not byte_ptr(r.type) and not view:
            return None   # a float* / int* one is an out-parameter
        static = fn.storage_class == ci.StorageClass.STATIC
        if static or self.local_fn(fn):
            got = self.helper_arg(fn, i, depth)
            if got or static:
                return got
        if i != 0 or view:
            return None
        for nm in (crc.symbol(fn), fn.spelling):
            cls = self.prefix(nm)
            if cls:
                return cls, "name"
        return None

    def local_fn(self, fn):
        """Internal linkage, or an inline function defined in this unit's own file (its callers are here)."""
        if self.internal(fn):
            return True
        f, _ = self.where(fn)
        if f != self.rel:
            return False
        line = fn.extent.start.line
        head = " ".join(self.lines[max(line - 1, 0):line + 1])
        return re.search(r"\b(__)?inline(__)?\b", head) is not None

    def internal(self, f):
        if f.storage_class == ci.StorageClass.STATIC or f.canonical.storage_class == ci.StorageClass.STATIC:
            return True
        p = f.semantic_parent
        while p is not None and p.kind != K.TRANSLATION_UNIT:
            if p.kind == K.NAMESPACE and not p.spelling:
                return True
            p = p.semantic_parent
        return False

    def helper_arg(self, fn, i, depth):
        u = fn.get_usr()
        if (u, i) in self.pmemo:
            return self.pmemo[(u, i)]
        self.pmemo[(u, i)] = None   # recursion guard
        calls, out = self.calls.get(u, []), None
        if calls and self.nrefs[u] == len(calls):   # every reference is a call in this unit
            got = set()
            for cctx, args in calls:
                g = self.owner(args[i], cctx, depth + 1) if i < len(args) else None
                if g is None:
                    got = None
                    break
                got.add(g[0])
            if got and len(got) == 1:
                out = (got.pop(), "helper")
        self.pmemo[(u, i)] = out
        return out

    def fkey(self, f):
        """A function's key in the getter table: its symbol; file::symbol with internal linkage."""
        sym = crc.symbol(f)
        if self.internal(f):
            d = f.get_definition() or f
            file, _ = self.where(d)
            return "%s::%s" % (file or self.rel, sym)
        return sym

    def call_owner(self, call):
        """A void* / char* call result: the class the callee's body returns (the getter table), or by its name."""
        f = call.referenced
        if f is None or f.kind not in pc.FUNCS:
            return None
        key = self.fkey(f)
        cls = self.table.get(key)
        if cls:
            return cls, "call"
        if self.phase == "A":
            return "@" + key, "call"   # resolved once every unit's getters are known
        if key in _G["defined"]:
            return None
        m = GETTER.search(f.spelling)
        if not m:
            return None
        cls = self.prefix(f.spelling)
        if cls and f.spelling == cls + "_get" + m.group(1) and m.group(1) in SINGLETON:
            return cls, "getname"   # T_getThis / T_getInstance ..
        for n in ("c" + m.group(1), m.group(1)):
            if m.group(1) and n in self.names:
                return n, "getname"   # X_getAI -> cAI
        return None

    def addr(self, e, ctx, depth):
        """(class, retail offset, how) a raw pointer expression points at: an object, `object + literal`, a view's
        array member (`v->arr`, `v->arr + 2`)."""
        inner = strip(e)
        if inner.kind == K.BINARY_OPERATOR and pc.binop(inner) in (pc.ADD, pc.SUB):
            kids = list(inner.get_children())
            if len(kids) != 2:
                return None
            size, n = self.raw(kids[0]), pc.literal(kids[1])
            if size is None or n is None or pc.shape(kids[1].type)[0] != "int":
                return None
            sign = -1 if pc.binop(inner) == pc.SUB else 1
            at = self.arr_member(kids[0], ctx, depth)
            if at:
                return at[0], at[1] + n * size * sign, at[2]
            got = self.owner(kids[0], ctx, depth)
            return (got[0], n * size * sign, got[1]) if got else None
        at = self.arr_member(e, ctx, depth)
        if at:
            return at
        got = self.owner(e, ctx, depth)
        return (got[0], 0, got[1]) if got else None

    def arr_member(self, e, ctx, depth):
        """(class, retail offset, how) of an array member read through a view struct (`((sHud_9AD0*)self)->icons`:
        the array's own address inside the object), or None."""
        inner = strip(e)
        if inner.kind != K.MEMBER_REF_EXPR or not arr_type(inner):
            return None
        at = self.view_member(inner, ctx, depth + 1)
        return at if at and not at[0].startswith("@") else None

    def loaded(self, at):
        """The class of the pointer loaded from a known class's pointer member at a retail offset, or None."""
        if not at or at[0].startswith("@") or at[1] < 0:
            return None
        cls = member_class(at[0], at[1])
        return (cls, ("chain<" + at[2])[:40]) if cls else None

    def is_view(self, d):
        """An ad-hoc pad / view struct: not probed, no bases, not polymorphic, a view name (`_D5A8`, `View`) or a
        pad / unk member."""
        if d is None:
            return False
        u = d.get_usr() or d.spelling
        v = self.vmemo.get(u)
        if v is None:
            d2 = d.get_definition() or d
            v = False
            if d2.is_definition() and class_name(d2, self.names) is None and not pc.is_poly(d2) and \
                    not self.dual(d2):
                fields, based = [], False
                for ch in d2.get_children():
                    if ch.kind == K.CXX_BASE_SPECIFIER:
                        based = True
                    elif ch.kind == K.FIELD_DECL:
                        fields.append(ch.spelling)
                v = not based and bool(fields) and (pc.VIEW_NAME.search(d2.spelling or "") is not None or
                                                     any(PAD_FIELD.match(f) for f in fields))
            self.vmemo[u] = v
        return v

    def dual(self, d):
        """A view written for both layouts (`#if !RETAIL_VTABLES void* hostVptr;`): its offsets are host ones."""
        f = d.extent.start.file
        if f is None:
            return False
        name = f.name
        if name == self.rel:
            lines = self.lines
        else:
            lines = _TEXT.get(name)
            if lines is None:
                p = Path(name) if name.startswith("/") else Path(self.root) / name
                try:
                    lines = p.read_text(encoding="latin-1").split("\n")
                except OSError:
                    lines = []
                _TEXT[name] = lines
        return any("RETAIL_VTABLES" in x for x in lines[d.extent.start.line - 1:d.extent.end.line])

    def view_member(self, m, ctx, depth):
        """(class, retail offset, how) of a member read through a view struct laid over a known object."""
        f = m.referenced
        if f is None or f.kind != K.FIELD_DECL or depth > 8:
            return None
        rec = f.semantic_parent
        if rec is None or rec.kind not in pc.RECS or not self.is_view(rec):
            return None
        off = f.get_field_offsetof()
        if off is None or off < 0 or off % 8:
            return None
        off //= 8
        kids = list(m.get_children())
        if not kids:
            return None
        base = kids[0]
        if base.type.get_canonical().kind == T.POINTER:   # ->
            at = self.addr(base, ctx, depth + 1)
        else:   # . on a view path or on *(V*)x
            b = base
            while b.kind in pc.SEE_THRU and list(b.get_children()):
                b = list(b.get_children())[0]
            if b.kind == K.MEMBER_REF_EXPR:
                at = self.view_member(b, ctx, depth + 1)
            elif b.kind == K.UNARY_OPERATOR and pc.unop(b) == pc.DEREF and list(b.get_children()):
                at = self.addr(list(b.get_children())[0], ctx, depth + 1)
            else:
                at = None
        if not at or at[0].startswith("@"):
            return None
        return at[0], at[1] + off, ("view<" + at[2])[:40]

    def prefix(self, name):
        if not name:
            return None
        for c in self.prefixes:
            if name.startswith(c + "_") and len(name) > len(c) + 1:
                return c
        return None

    def raw(self, e):
        """The element size of a raw byte / scalar pointer or integer expression, or None (a record pointer)."""
        what, _, size = pc.shape(e.type)
        if what == "scalar":
            return size
        if what in ("void", "int"):
            return 1
        return None

    # -- phase B: the sites --

    def arith(self, c, ctx):
        kids = list(c.get_children())
        if len(kids) != 2:
            return
        for base, other in ((kids[0], kids[1]), (kids[1], kids[0])):
            size = self.raw(base)
            if size is None or pc.shape(other.type)[0] != "int":
                continue
            n = pc.literal(other)
            if n is None or (pc.binop(c) == pc.SUB and base is kids[1]):
                continue
            sign = -1 if pc.binop(c) == pc.SUB else 1
            at = self.arr_member(base, ctx, 0)
            if at:
                self.site(c, at[0::2], at[1] + n * size * sign)
                return
            got = self.owner(base, ctx)
            if got and strip(base) is not base:   # made from the object by a conversion
                self.site(c, got, n * size * sign, base, ctx)
            elif not got and strip(base) is not base and n > 0:
                self.unbound(c, base, n * size * sign)
            return

    def subscript(self, c, ctx):
        kids = list(c.get_children())
        if len(kids) != 2:
            return
        size = self.raw(kids[0])
        n = pc.literal(kids[1])
        if size is None or n is None or pc.shape(kids[0].type)[0] == "int":
            return
        at = self.arr_member(kids[0], ctx, 0)
        if at:
            self.site(c, at[0::2], at[1] + n * size)
            return
        got = self.owner(kids[0], ctx)
        if got and strip(kids[0]) is not kids[0]:
            self.site(c, got, n * size, kids[0], ctx)

    def deref(self, c, ctx):
        kids = list(c.get_children())
        if not kids or self.raw(kids[0]) is None or pc.shape(kids[0].type)[0] == "int":
            return
        e = kids[0]
        while e.kind == K.PAREN_EXPR and list(e.get_children()):
            e = list(e.get_children())[0]
        if e.kind == K.BINARY_OPERATOR:
            return   # the arithmetic is the site
        got = self.owner(kids[0], ctx)
        if got and strip(kids[0]) is not kids[0]:
            self.site(c, got, 0, kids[0], ctx)

    def member(self, c, ctx):
        at = self.view_member(c, ctx, 0)
        if at:
            self.site(c, at[0::2], at[1])

    def unbound(self, node, base, off):
        """A raw `(char*)x + N` whose object is not known (--unbound): its file, line, function, offset and x."""
        f, line = self.where(node)
        if f is not None:
            x = strip(base)
            self.loose.append((f, line, crc.symbol(self.fn) if self.fn is not None else "", off,
                               "%s %s" % (x.kind.name.lower()[:12], (x.spelling or x.type.spelling)[:40])))

    def site(self, node, got, off, base=None, ctx=None):
        f, line = self.where(node)
        if f is None:
            return
        cls = got[0]
        if base is not None and cls in _G["desc"] and not 0 <= off < _G["sizes"].get(cls, 1 << 30):
            d = self.derived(base, ctx, cls)   # past the class's size: which derived object is it?
            if d:
                got = (d, ("derived<" + got[1])[:40])
        sym = crc.symbol(self.fn) if self.fn is not None else ""
        self.sites.append((f, line, node.location.column, sym, got[0], got[1], off))

    def derived(self, base, ctx, cls):
        """The derived class of cls a variable really holds, by its other uses in the function: a cast of it to a
        pointer to one (`(cUIText*)w`), an argument whose parameter is one, or argument 0 of a free function named
        after one (`cUIProgress::setValue(bar, ..)`); the most derived of them when they lie on one chain."""
        r = strip(base)
        if r.kind != K.DECL_REF_EXPR or r.referenced is None:
            return None
        kids = _G["desc"].get(cls, ())
        seen = set()
        for prev, parents in self.uses.get((id(ctx), r.referenced.get_usr() or r.referenced.spelling), ()):
            for p in parents:
                if p.kind in pc.CASTS:
                    w, d, _ = pc.shape(p.type)
                    n = class_name(d, self.names) if w == "rec" else None
                    if n in kids:
                        seen.add(n)
                        break
                elif p.kind == K.CALL_EXPR:
                    args = list(p.get_arguments())
                    i = next((j for j, a in enumerate(args) if a == prev), None)
                    f = p.referenced
                    if i is not None and f is not None and f.kind in pc.FUNCS:
                        params = list(f.get_arguments())
                        w, d, _ = pc.shape(params[i].type) if i < len(params) else (None, None, 0)
                        n = class_name(d, self.names) if w == "rec" else None
                        if n is None and i == 0 and f.kind == K.FUNCTION_DECL:
                            n = self.prefix(crc.symbol(f)) or self.prefix(f.spelling)
                        if n in kids:
                            seen.add(n)
                    break
                elif p.kind not in pc.SEE_THRU:
                    break
                prev = p
        best = [n for n in seen if all(m == n or m not in _G["desc"].get(n, ()) for m in seen)]
        if len(best) == 1 and all(m == best[0] or best[0] in _G["desc"].get(m, ()) for m in seen):
            return best[0]
        return None

    # -- phase A: the getters --

    def returns(self):
        """{function key: [('cls', class) | ('call', key) | ('none',)]}: what a void* / char* (or view) result
        points to, from its return statements; a probed class pointer result is its class."""
        out = {}
        for ctx in self.ctxs:
            fn = ctx.fn
            if fn.kind not in (K.FUNCTION_DECL, K.CXX_METHOD):
                continue
            what, d, _ = pc.shape(fn.result_type)
            items = None
            if what == "rec" and fn.result_type.get_canonical().kind == T.POINTER:
                n = class_name(d, self.names)
                if n:
                    items = [("cls", n)]
                elif not self.is_view(d):
                    continue
            elif not byte_ptr(fn.result_type):
                continue
            if items is None:
                items = []
                for r in ctx.returns:
                    kids = list(r.get_children())
                    if not kids or strip(kids[0]).kind in NULLS:
                        continue
                    got = self.owner(kids[0], ctx)
                    items.append(("none",) if got is None else ("call", got[0][1:]) if got[0].startswith("@")
                                 else ("cls", got[0]))
            out.setdefault(self.fkey(fn), []).extend(items or [("none",)])
        return out

    def gvars(self):
        """{global symbol: class} of the globals declared as a pointer to a probed class (`cSSXApp* SSXApp`)."""
        out = {}

        def visit(c):
            for ch in c.get_children():
                if ch.kind in (K.NAMESPACE, K.LINKAGE_SPEC, K.UNEXPOSED_DECL) or \
                        (ch.kind in pc.RECS and ch.is_definition()):   # a class's static data members too
                    visit(ch)
                elif ch.kind == K.VAR_DECL and ch.type.get_canonical().kind == T.POINTER:
                    what, d, _ = pc.shape(ch.type)
                    n = class_name(d, self.names) if what == "rec" else None
                    if n:
                        out[crc.symbol(ch)] = n
        visit(self.tu.cursor)
        return out


def scan(job):
    root, rel, text, lmap, phase = job
    try:
        s = Scan(root, rel, text, lmap, phase)
    except ci.TranslationUnitLoadError:
        return rel, None
    return rel, (s.sites + [("@loose",) + x for x in s.loose] if phase == "B" else (s.returns(), s.gvars()))


def resolve(rets, hops=3):
    """{key: class}: each getter's returns resolved through up to `hops` calls; bound only when they agree."""
    def res(key, depth, stack):
        items = rets.get(key)
        if not items or key in stack:
            return None
        got = set()
        for it in items:
            if it[0] == "cls":
                got.add(it[1])
            elif it[0] == "call" and depth < hops:
                r = res(it[1], depth + 1, stack | {key})
                if r is None:
                    return None
                got.add(r)
            else:
                return None
        return got.pop() if len(got) == 1 else None
    out = {}
    for k in rets:
        r = res(k, 0, frozenset())
        if r:
            out[k] = r
    return out


# --- report ----------------------------------------------------------------------------------------------------------

SELFTEST = (   # (rev, file, function, class, offset, expected): `wrong`, or the member column of a `same` site
    # the pre-fix sources of the crashes the first version missed
    ("d7c5c7f9^", "src/fe/fememcardcallbacks.cpp", "notifyK1D8700", "cMCOverlayManager", 0x440, "wrong"),   # CA_01
    ("d7c5c7f9^", "src/fe/fememcard.cpp", "callbackConfirmFormat__15cFEStateMemCard", "cMCOverlayManager", 0x428,
     "wrong"),
    ("ece85b04^", "src/fe/ovtemplatedialog.cpp", "Rider_D5A8", "cAI", 0x40, "wrong"),   # GP_01
    ("ece85b04", "src/sound/soundsys.cpp", "SpeakPAResult__9cSSXAudio", "cAI", 0x28, "wrong"),   # PA_01
    # round T2's patterns (fork 4038e359): a view's array member indexed (not a pointer loaded from it), a derived
    # class from the variable's other uses, every derived class agreeing, a record that starts with the class, the
    # data after a header, the head of a plain class below its first probed member, an earlier array element
    ("4038e359", "src/fe/all_in_one_fe.cpp", "renderWipeoutMeter", "cOVStateHUD1P", 0x4D4, "mpGenTexElem+0x40"),
    ("4038e359", "src/fe/festatecharselect.cpp", "updateWidget", "cUIProgress", 0x80, "mNumValues"),
    ("4038e359", "src/fe/festateoptions.cpp", "updateWidget__20cFEStateOptionsSound", "cUIThing", 0x78,
     "{11 derived}"),
    ("4038e359", "src/intersect/worldsphtree.cpp", "overlapObj_33A3D8", "nash_Node", 0x158,
     "tPatchRecord::m_fvMin"),
    ("4038e359", "src/worldpainter/worldpaintermanquery.cpp", "cQuadTree::resolve", "cQuadTree", 0x28, "<tail>"),
    ("4038e359", "src/bx/cubicspline.cpp", "initAsNatural", "cCubicSplineInterpolant", 0, "<head>"),
    ("4038e359", "src/object/spring.cpp", "update__7cSpring", "tSpringNode", -0x50, "<array>"),
    # a draft (rev "draft": a workspace file spliced in place of its symbol's draft): the transport map's Yes wrote
    # cGameState::mOverlayDone through SSXApp -> Game (+0x84) -> mCurrentState (+0x200, no CHECK_OFFSET: inferred)
    ("draft", "tools/.harness/results_host/cUITemplate_MAP_onWidgetEvent.cpp.s0g.orig", "onWidgetEvent",
     "cGameState", 0x8, "wrong"),
)
def draft_dirs(root: Path, extra=None) -> list:
    """The draft lookup (host_build.default_draft_dirs): EXTRA (--draft-dir), then ROOT/host/drafts."""
    return ac.host_build.default_draft_dirs(extra, root / "host")


def draft_label(f):
    """A draft case's file in the selftest's rows: its symbol's draft name (`X.cpp.s0g.orig` -> `X.cpp`)."""
    return Path(f).name.split(".cpp")[0] + ".cpp"


def selftest_over(root):
    """The selftest's unit texts: {unit: (text, line map)} from git and from the spliced draft cases."""
    over = {f: (git_show("%s:%s" % (rev, f)), None) for rev, f, _, _, _, _ in SELFTEST if rev != "draft"}
    tmp = Path(tempfile.mkdtemp(prefix="offset_check_"))
    try:
        for rev, f, _, _, _, _ in SELFTEST:
            if rev == "draft":
                shutil.copy(WS / f, tmp / draft_label(f))
        plan, _, _ = ac.draft_plan(root, draft_dirs(root, [tmp]))
        for unit, (text, lmap) in plan.items():
            if any(str(lb).startswith(str(tmp)) for _, _, lb, _ in lmap or ()):
                over[unit] = (text, [(i, n, Path(lb).name if str(lb).startswith(str(tmp)) else lb, cm)
                                     for i, n, lb, cm in lmap])
    finally:
        shutil.rmtree(tmp, ignore_errors=True)
    return over


def git_show(spec):
    return subprocess.run(["git", "-C", str(FORK), "show", spec], capture_output=True, check=True,
                          text=True, encoding="latin-1").stdout


def tables(ex_jobs, jobs, names, memb):
    """Phase A over every unit: the getter table, the functions that have a body, the typed globals."""
    rets, gv, bad = {}, {}, set()
    with ProcessPoolExecutor(ex_jobs, initializer=init_worker, initargs=(names, memb, {}, frozenset(), {})) as ex:
        for rel, got in ex.map(scan, [j[:4] + ("A",) for j in jobs], chunksize=2):
            if got is None:
                continue
            r, g = got
            for k, items in r.items():
                rets.setdefault(k, []).extend(items)
            for s, c in g.items():
                if gv.get(s, c) != c:
                    bad.add(s)
                gv[s] = c
    return resolve(rets), frozenset(rets), {s: c for s, c in gv.items() if s not in bad}


LOOSE = set()   # phase_b's unbound raw offsets: (file, line, symbol, offset, what the pointer is made from)


def phase_b(L, njobs, jobs, tabs, labels, files=None):
    """The sites of jobs [(root, rel, text, line map)] judged by L: ([(status, file, line, symbol, class, offset,
    member, retail, host, how, in a draft)], the units that failed to parse). tabs: (names, memb, table, defined,
    gvars) from phase A."""
    sites, failed = {}, []
    desc = {c: frozenset(ds) for c, ds in L.desc.items()}
    with ProcessPoolExecutor(njobs, initializer=init_worker, initargs=tabs + (desc, L.sizes)) as ex:
        for rel, us in ex.map(scan, [j + ("B",) for j in jobs], chunksize=2):
            if us is None:
                failed.append(rel)
                continue
            for s in us:
                if s[0] == "@loose":
                    LOOSE.add(s[1:])
                else:
                    sites.setdefault((s[0], s[1], s[2]), s)
    rows = []
    for (f, line, col), (_, _, _, sym, cls, how, off) in sorted(sites.items()):
        if files and f not in files:
            continue
        status, member, retail, host = L.judge(cls, off)
        rows.append((status, f, line, sym, cls, off, member, retail, host, how, f in labels))
    return rows, failed


def offsets(root, njobs, jobs, labels=()):
    """Every site of jobs [(root, rel, text, line map)] (pun_check --offsets): (the Layout, phase_b's rows)."""
    L = Layout(root, njobs)
    names = frozenset(L.rows)
    memb = L.members(names)
    table, defined, gvars = tables(njobs, jobs, names, memb)
    return L, phase_b(L, njobs, jobs, (names, memb, table, defined, gvars), labels)[0]


def main(a):
    root = a.root.resolve()
    L = Layout(root, a.jobs)
    if a.map:
        for arg in a.map:
            cls, offs = arg.split(":")
            for o in offs.split(","):
                off = int(o, 16)
                got = L.at(cls, off)
                if got is None:
                    print("%s +0x%X: no probed member at or below (probed: %s)" % (cls, off, cls in L.rows))
                    continue
                f, d, h, past = got
                print("%s +0x%X: %s%s -> host 0x%X%s%s" % (cls, off, f, "+0x%X" % d if d else "", h,
                                                           "  DIFF %+d" % (h - off) if h != off else "",
                                                           "  (past the member: ~)" if past else ""))
        return 0
    if a.classes:
        for c in sorted(L.rows):
            if L.moves(c):
                mv = [(o, f, h) for o, f, h, _ in L.rows[c] if h != o]
                print("%s%s: %d / %d members move, first %s 0x%X -> 0x%X (%+d)" % (
                    c, " (poly)" if L.poly.get(c) else "", len(mv), len(L.rows[c]), mv[0][1], mv[0][0], mv[0][2],
                    mv[0][2] - mv[0][0]))
        print("classes: %d probed, %d move, %d with CHECK_OFFSETs not probed" % (
            len(L.rows), sum(1 for c in L.rows if L.moves(c)), len(L.unprobed)))
        return 0
    names = frozenset(L.rows)
    memb = L.members(names)
    plan, labels = {}, {}
    if a.drafts:
        dirs = draft_dirs(root, a.draft_dir)
        plan, labels, _ = ac.draft_plan(root, dirs)
    over = {}
    if a.selftest:
        over = selftest_over(root)
    jobs = []
    for rel, dropped in ac.units(root):
        if dropped:
            continue
        text, lmap = over.get(rel) or plan.get(rel, (None, None))
        if text is None:
            text = (root / rel).read_text(encoding="latin-1")
        jobs.append((str(root), rel, text, lmap))
    table, defined, gvars = tables(a.jobs, jobs, names, memb)
    if a.getters:
        for k, c in sorted(table.items()):
            print("%s -> %s" % (k, c))
        print("getters: %d bound of %d void* / char* / class-pointer results; %d typed globals" % (
            len(table), len(defined), len(gvars)))
        return 0
    if a.selftest:
        jobs = [j for j in jobs if j[1] in over]
    rows, failed = phase_b(L, a.jobs, jobs, (names, memb, table, defined, gvars), labels, a.files)
    wrong = [r for r in rows if r[0].startswith("wrong")]
    if a.unbound:
        for f, line, sym, off, what in sorted(x for x in LOOSE if not a.files or x[0] in a.files):
            print("  %s:%d %s: +0x%X of %s" % (f, line, sym, off, what))
        print("unbound: %d raw `(T*)x + N` offsets whose object is not known" % len(LOOSE))
        return 0
    if a.selftest:
        bad = 0
        for rev, f, fn, cls, off, want in SELFTEST:
            at = draft_label(f) if rev == "draft" else f
            hit = [r for r in rows if r[1] == at and fn in r[3] and r[4] == cls and r[5] == off and
                   (r[0].startswith("wrong") if want == "wrong" else r[0].startswith("same") and r[6] == want)]
            bad += not hit
            print("%s %s:%s %s %s %s0x%X %s%s" % (
                "PASS" if hit else "FAIL", rev, f, fn, cls, "-" if off < 0 else "+", abs(off), want,
                " {%s} line %d" % (hit[0][9], hit[0][2]) if hit else ""))
        print("selftest: %d / %d found" % (len(SELFTEST) - bad, len(SELFTEST)))
        return 1 if bad else 0
    if a.count:
        print(len(wrong), sum(1 for r in wrong if r[10]), sum(1 for r in rows if r[0].startswith("same")),
              sum(1 for r in rows if r[0] == "?"))
        return 0
    if a.tsv:
        with open(a.tsv, "w") as fh:
            fh.write("status\tfile\tline\tsym\tclass\toffset\tmember\tretail\thost\thow\tdraft\n")
            for r in rows:
                fh.write("\t".join(str(x) if i != 5 else "0x%X" % x for i, x in enumerate(r)) + "\n")
    by = collections.defaultdict(list)
    for r in wrong:
        by[r[4]].append(r)
    for c, rs in sorted(by.items(), key=lambda kv: -len(kv[1])):
        print("%-34s %3d wrong in %s" % (c, len(rs), ", ".join(sorted({r[1] for r in rs}))[:150]))
    if a.v or a.all:
        for r in rows if a.all else wrong:
            status, f, line, sym, cls, off, member, retail, host, how, draft = r
            print("  %s:%d %s: %s +0x%X = %s retail %s host %s %s {%s}%s" % (
                f, line, sym, cls, off, member or "?", retail or "?", host or "?", status, how,
                " [draft]" if draft else ""))
    print("offset: %d sites (wrong %d, %d of them in drafts; same %d; ? %d), %d classes probed (%d move); "
          "%d units%s%s" % (len(rows), len(wrong), sum(1 for r in wrong if r[10]),
                            sum(1 for r in rows if r[0].startswith("same")), sum(1 for r in rows if r[0] == "?"),
                            len(L.rows), sum(1 for c in L.rows if L.moves(c)), len(jobs),
                            "; %d drafts spliced" % len(labels) if a.drafts else "",
                            "; parse failed: " + " ".join(failed) if failed else ""))
    return 0


if __name__ == "__main__":
    sys.exit(main(ARGS))
