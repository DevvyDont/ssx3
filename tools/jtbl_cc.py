#!/usr/bin/env python3
"""Compile a unit, pointing each switch jump table that is verified identical at the retail `jtbl_*` symbol.

    python3 tools/jtbl_cc.py --unit UNIT -- <compiler argv with -c SRC ... -o OUT.o>

Why: splat leaves every jump table in the shared rodata segment as raw words (asm/data/*.rodata.s,
`dlabel jtbl_X`), and the retail functions name it (`lui %hi(jtbl_X)`). Our C makes the compiler emit its own
copy into the unit's .rodata (`.rdata / $L16: / .word $L8 ...`, referenced as `%hi($L16)`), so objdiff sees
`jtbl_X` against `[.rodata]` and no function with a switch table can reach 100%, even when its code is
identical. The original toolchain also emitted a local table per unit; the shared, named one is a splat artifact
(the same situation as the .lit4 literal pool; configure.py `rewrite_lit4_loads_for_objdiff`).

What it does: compile to assembly, then assemble it once as is, with gas `-L` so the local labels are in the
symbol table. For each function, the k-th jump table it references is paired with the k-th jtbl_* its retail
asm references (asm/nonmatchings/UNIT/FUNC.s). The pair is accepted only if every entry points at the same
offset from the start of the function as the retail word (word - retail start address) and any retail words
past our last entry are 0 (alignment padding). Accepted tables are dropped from the assembly and their
%hi/%lo references renamed to jtbl_X; then the assembly is assembled again into OUT.o. A table that doesn't
verify is left as is, so the function still mismatches. Without any jump table the output is the same object
the plain `-c` compile gives (the driver also compiles to assembly and assembles it).

Also usable as a library by wrappers that already compile via -S (tools/gen/hybrid_cc.py in the workspace):
repoint(asm_text, unit, assemble) -> (new_asm_text, log lines).

8-byte literals get the same treatment: g++ writes a soft-float double constant as `li.d $N, value`, which gas builds
with `lui $at` + `ld` from the object's own .rodata. Retail names the unit's pool entry (`ld $N, %lo(D_x)($at)`),
and splat moved that pool into the shared rodata segment. Each `li.d` whose value is the k-th not-yet-used
`ld ... %lo(D_x)` of the function's retail asm with that value becomes `lui $at, %hi(D_x)` + `ld $N, %lo(D_x)($at)`:
the same two instructions, relocated to the retail entry. Values the retail code didn't load from memory are left alone. String literals
(`$LCn: .ascii "..."`) likewise: a function's references to one are renamed to the retail D_x it addresses whose
`.asciz` bytes are the same. Pointer-to-member-function constants (`$LCn: .half delta / .half index / .word f` in
.sdata) are renamed to the retail .sdata entry the function addresses with the same delta, index and function.
"""
import re
import subprocess
import sys
from functools import lru_cache
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent

TABLE = re.compile(r"^\s*\.rdata\s*\n(?:\s*\.align\s+\d+\s*\n)?(\$L\d+):\s*\n((?:\s*\.word\s+\$L\d+\s*\n)+)\s*\.text\s*\n", re.M)


@lru_cache(maxsize=None)
def retail_tables() -> dict[str, list[int]]:
    """jtbl_X -> its words, from splat's data asm."""
    out = {}
    for f in (ROOT / "asm/data").glob("*.s"):
        text = f.read_text(errors="replace")
        if "dlabel jtbl_" not in text:
            continue
        for name, body in re.findall(r"dlabel (jtbl_[0-9A-F]+)\n(.*?)enddlabel \1", text, re.S):
            # entries are raw words, or `.word .LXXXXXXXX` where splat put a branch label at the target address
            out[name] = [int(h or l, 16) for h, l in re.findall(r"\.word (?:0x([0-9A-Fa-f]+)|\.L([0-9A-Fa-f]{8})\b)", body)]
    return out


@lru_cache(maxsize=None)
def retail_table_tails() -> dict[str, list[list[int]]]:
    """jtbl_X -> the word lists of the labels that directly follow it (address-contiguous, `.word`-only, not jtbl_).

    splat starts a new label wherever some .data word points into a table (a false pointer: e.g. code embedded in
    .data), so a retail table can be split as jtbl_X (one entry) + D_Y (the rest). repoint() extends a table that is
    shorter than ours into these, one label at a time, and only as far as ours reaches."""
    word = re.compile(r"/\* [0-9A-F]+ ([0-9A-F]{8}) [0-9A-F]{8} \*/ \.word (?:0x([0-9A-Fa-f]+)|\.L([0-9A-Fa-f]{8})\b)")
    out = {}
    for f in (ROOT / "asm/data").glob("*.s"):
        text = f.read_text(errors="replace")
        if "dlabel jtbl_" not in text:
            continue
        labels = []  # (name, start, words) for labels whose every data line is a .word
        for name, body in re.findall(r"dlabel (\S+)\n(.*?)enddlabel \1", text, re.S):
            lines = [l for l in body.splitlines() if l.strip()]
            hits = [word.search(l) for l in lines]
            if not lines or not all(hits):
                labels.append((name, None, None))
                continue
            labels.append((name, int(hits[0].group(1), 16), [int(m.group(2) or m.group(3), 16) for m in hits]))
        for i, (name, start, words) in enumerate(labels):
            if not name.startswith("jtbl_") or start is None:
                continue
            tails, end = [], start + 4 * len(words)
            for nxt, nstart, nwords in labels[i + 1:]:
                if nxt.startswith("jtbl_") or nstart != end:
                    break
                tails.append(nwords)
                end += 4 * len(nwords)
            out[name] = tails
    return out


def retail_func(unit: str, func: str) -> tuple[int, list[str]] | None:
    """(start address, jtbl_* names in order of first reference) from the function's retail asm."""
    p = ROOT / "asm/nonmatchings" / unit / f"{func}.s"
    if not p.exists():
        hits = list((ROOT / "asm/nonmatchings").rglob(f"{func}.s"))
        if len(hits) != 1:
            return None
        p = hits[0]
    text = p.read_text(errors="replace")
    m = re.search(r"/\* [0-9A-F]+ ([0-9A-F]{8}) [0-9A-F]{8} \*/", text)
    if not m:
        return None
    names = []
    for n in re.findall(r"%hi\((jtbl_[0-9A-F]+)\)", text):
        if n not in names:
            names.append(n)
    return int(m.group(1), 16), names


def local_symbols(obj: Path) -> dict[str, int]:
    """name -> value, from `readelf -s` of an object assembled with -L."""
    r = subprocess.run(["mips-linux-gnu-readelf", "-sW", str(obj)], capture_output=True, text=True, check=True)
    syms = {}
    for line in r.stdout.splitlines():
        f = line.split()
        if len(f) >= 8 and f[0].endswith(":") and re.fullmatch(r"[0-9a-fA-F]{8}", f[1]):
            syms.setdefault(f[7], int(f[1], 16))
    return syms


def functions(text: str):
    """(name, start, end) character spans of each `.ent NAME` ... `.end NAME` block."""
    for m in re.finditer(r"^\s*\.ent\s+(\S+)\s*$", text, re.M):
        e = re.compile(r"^\s*\.end\s+%s\s*$" % re.escape(m.group(1)), re.M).search(text, m.end())
        if e:
            yield m.group(1), m.start(), e.end()


@lru_cache(maxsize=None)
def retail_dwords() -> dict[str, int]:
    """D_x -> 64-bit value of its first two words, for rodata entries splat wrote as two raw words."""
    out = {}
    word = r"\s+/\* [0-9A-F]+ [0-9A-F]{8} [0-9A-F]{8} \*/ \.word 0x([0-9A-Fa-f]+)\n"
    for f in (ROOT / "asm/data").glob("*.rodata.s"):
        for name, lo, hi in re.findall(r"dlabel (" + DSYM + r")\n" + word + word, f.read_text(errors="replace")):
            out[name] = int(hi, 16) << 32 | int(lo, 16)
    return out


# A retail data label: splat's D_XXXXXXXX, or the name config/symbol_addrs.txt gives it (tools/apply_data_names.py
# rounds name strings and pool constants too). Every match is looked up in the retail data tables below.
DSYM = r"(?<![\w$.])[A-Za-z_$.][\w$.]*"


LI_D = re.compile(r"^(\s*)li\.d\s+(\$\d+),\s*(\S+)\s*$", re.M)


def repoint_literals(text: str, unit: str) -> tuple[str, list[str]]:
    """`li.d $N, value` -> `ld $N, D_x` where the retail function loads that value from pool entry D_x."""
    import struct
    if not LI_D.search(text):
        return text, []
    log = []
    for func, a, b in reversed(list(functions(text))):
        body = text[a:b]
        if not LI_D.search(body):
            continue
        p = ROOT / "asm/nonmatchings" / unit / f"{func}.s"
        if not p.exists():
            continue
        vals = retail_dwords()
        refs = [s for s in re.findall(r"\bld\s+\$\d+, %lo\((" + DSYM + r")\)", p.read_text(errors="replace")) if s in vals]
        used = set()

        def sub(m):
            bits = struct.unpack("<Q", struct.pack("<d", float(m.group(3))))[0]
            k = next((i for i, s in enumerate(refs) if i not in used and vals[s] == bits), None)
            if k is None:
                return m.group(0)
            used.add(k)
            log.append(f"{func}: li.d {m.group(3)} -> {refs[k]}")
            # spelled out: gas's own `ld $N, sym` macro builds the address in $N, li.d (and retail) use $at
            ind = m.group(1)
            return (f"{ind}.set\tnoat\t# was li.d {m.group(3)}\n{ind}lui\t$1,%hi({refs[k]})\n"
                    f"{ind}ld\t{m.group(2)},%lo({refs[k]})($1)\n{ind}.set\tat")

        text = text[:a] + LI_D.sub(sub, body) + text[b:]
    return text, log


def _unescape(s: str) -> bytes | None:
    try:
        return s.encode("latin1").decode("unicode_escape").encode("latin1")
    except (UnicodeError, ValueError):
        return None


@lru_cache(maxsize=None)
def retail_strings() -> dict[str, bytes]:
    """D_x -> the leading bytes of its rodata entry: `.asciz`/`.ascii` text and raw `.word`/`.short`/`.byte` values,
    up to the first directive that isn't plain data (splat writes some strings as words, e.g. D_00470678)."""
    out = {}
    item = re.compile(r'^\s+/\* [0-9A-F]+ [0-9A-F]{8}(?: [0-9A-F]+)? \*/ \.(asciz|ascii|word|short|half|byte) (.*)$')
    for f in [*(ROOT / "asm/data").glob("*.rodata.s"), *(ROOT / "asm/data").glob("*.sdata.s")]:
        for name, block in re.findall(r"dlabel (" + DSYM + r")\n(.*?)enddlabel \1", f.read_text(errors="replace"), re.S):
            data = b""
            for line in block.split("\n"):
                m = item.match(line)
                if not m:
                    if line.strip() and not line.strip().startswith("/*"):
                        break
                    continue
                kind, arg = m.groups()
                if kind in ("asciz", "ascii"):
                    sm = re.fullmatch(r'"((?:[^"\\]|\\.)*)"\s*', arg)
                    b = _unescape(sm.group(1)) if sm else None
                    if b is None:
                        break
                    data += b + (b"\0" if kind == "asciz" else b"")
                    continue
                vm = re.fullmatch(r"0x([0-9A-Fa-f]+)\s*", arg)
                if not vm:
                    break
                size = {"word": 4, "short": 2, "half": 2, "byte": 1}[kind]
                data += int(vm.group(1), 16).to_bytes(size, "little")
            if data:
                out[name] = data
    return out


@lru_cache(maxsize=None)
def sdata_names() -> frozenset:
    out = set()
    for f in (ROOT / "asm/data").glob("*.sdata.s"):
        out.update(re.findall(r"dlabel (" + DSYM + r")\n", f.read_text(errors="replace")))
    return frozenset(out)


def _same_string(ours: bytes, retail: bytes) -> bool:
    return retail[:len(ours)] == ours and not retail[len(ours):].strip(b"\0")


STR_DEF = re.compile(r'^(\$LC\d+):\s*\n((?:\s*\.ascii\s+"(?:[^"\\]|\\.)*"\s*\n)+)', re.M)


def repoint_strings(text: str, unit: str) -> tuple[str, list[str]]:
    """References to a string literal `$LCn` -> the retail D_x with the same bytes that the function names.

    Like the tables: the original unit had its own string pool, splat moved it into the shared rodata segment
    and names each string the retail code addresses. Our copy stays in the object's .rdata (never linked).
    """
    defs = {}
    for m in STR_DEF.finditer(text):
        parts = [_unescape(s) for s in re.findall(r'\.ascii\s+"((?:[^"\\]|\\.)*)"', m.group(2))]
        if all(x is not None for x in parts):
            defs[m.group(1)] = b"".join(parts)
    if not defs:
        return text, []
    strings = retail_strings()
    log = []
    for func, a, b in reversed(list(functions(text))):
        body = text[a:b]
        labels = [l for l in dict.fromkeys(re.findall(r"\$LC\d+\b", body)) if l in defs]
        if not labels:
            continue
        p = ROOT / "asm/nonmatchings" / unit / f"{func}.s"
        if not p.exists():
            continue
        refs = [s for s in dict.fromkeys(x if isinstance(x, str) else (x[0] or x[1]) for x in re.findall(r"%(?:hi|lo)\((" + DSYM + r")\)|\s\((" + DSYM + r")\) /\* gp_rel", p.read_text(errors="replace")))
                if s in strings]
        for label in labels:
            # every zeroed variable starts with the bytes of "": only a label splat's string scan named is one
            hit = next((s for s in refs if _same_string(defs[label], strings[s])
                        and (defs[label] != b"\0" or s.startswith("str_"))), None)
            if hit is None:
                continue
            body = re.sub(re.escape(label) + r"\b", hit, body)
            if hit in sdata_names() and len(defs[label]) <= 8:
                body = f"\t.extern\t{hit}, {len(defs[label])}\n" + body
            log.append(f"{func}: {label} -> {hit} ({defs[label][:24]!r})")
        text = text[:a] + body + text[b:]
    # Drop the definitions nothing references any more (the linker keeps C objects' .rodata, as for the tables).
    for label in defs:
        if re.search(re.escape(label) + r"\b(?!:)", text):
            continue
        text = re.sub(r'^(?:\s*\.align\s+\d+\s*\n)?' + re.escape(label) + r':\s*\n(?:\s*\.ascii\s+"(?:[^"\\]|\\.)*"\s*\n)+',
                      "", text, flags=re.M)
    text = re.sub(r"^\s*\.rdata\s*\n(?=\s*\.text\s*\n)", "", text, flags=re.M)
    return text, log


POOL_DEF = re.compile(r"^(\$LC\d+):\s*\n((?:\s*\.word\s+(?:0x[0-9A-Fa-f]+|-?\d+)[^\n]*\n)+)", re.M)


def repoint_pool(text: str, unit: str) -> tuple[str, list[str]]:
    """References to a numeric pool constant `$LCn: .word ...` -> the retail D_x with the same bytes that the function names.

    The compiler writes a double/float constant it can't build in registers (-inf, NaN, 1e300 in newlib's libm) as
    words in the unit's own .rdata and loads it with `lui %hi($LCn)` + `ld`/`lw`/`lwc1 %lo($LCn)`. As for the strings,
    splat moved that pool into the shared rodata segment and the retail function names the entry, so the
    references are renamed to the k-th D_x of the function's retail asm whose leading bytes are the same
    (entries our body already names, e.g. the unit's static consts declared extern, are skipped).
    """
    defs = {}
    for m in POOL_DEF.finditer(text):
        words = [int(v, 0) & 0xFFFFFFFF for v in re.findall(r"\.word\s+(0x[0-9A-Fa-f]+|-?\d+)", m.group(2))]
        defs[m.group(1)] = b"".join(w.to_bytes(4, "little") for w in words)
    if not defs:
        return text, []
    data = retail_strings()
    log = []
    for func, a, b in reversed(list(functions(text))):
        body = text[a:b]
        labels = [l for l in dict.fromkeys(re.findall(r"\$LC\d+\b", body)) if l in defs]
        if not labels:
            continue
        p = ROOT / "asm/nonmatchings" / unit / f"{func}.s"
        if not p.exists():
            continue
        named = {s for s in re.findall(DSYM, body) if s in data}
        refs = [s for s in dict.fromkeys(re.findall(r"%lo\((" + DSYM + r")\)", p.read_text(errors="replace")))
                if s in data and s not in named]
        used = set()
        for label in labels:
            hit = next((s for s in refs if s not in used and data[s][:len(defs[label])] == defs[label]), None)
            if hit is None:
                continue
            used.add(hit)
            body = re.sub(re.escape(label) + r"\b", hit, body)
            log.append(f"{func}: {label} -> {hit} ({defs[label].hex()})")
        text = text[:a] + body + text[b:]
    for label in defs:
        if re.search(re.escape(label) + r"\b(?!:)", text):
            continue
        text = re.sub(r"^(?:\s*\.align\s+\d+\s*\n)?" + re.escape(label) + r":\s*\n(?:\s*\.word\s+(?:0x[0-9A-Fa-f]+|-?\d+)[^\n]*\n)+",
                      "", text, flags=re.M)
    text = re.sub(r"^\s*\.rdata\s*\n(?=\s*\.text\s*\n)", "", text, flags=re.M)
    return text, log


# g++ 2.95 pointer-to-member-function constant: {short delta, short index, pfn} (index -1 = non-virtual).
PTMF_DEF = re.compile(r"^(\$LC\d+):[ \t]*\n[ \t]*\.half[ \t]+(-?\d+)[ \t]*\n[ \t]*\.half[ \t]+(-?\d+)[ \t]*\n"
                      r"[ \t]*\.word[ \t]+([A-Za-z_$.][\w$.]*)[ \t]*\n", re.M)


@lru_cache(maxsize=None)
def symbol_addrs() -> dict[str, int]:
    """name -> address, from config/symbol_addrs.txt, gap_symbol_addrs.txt and lib_symbol_addrs.txt."""
    out = {}
    for name in ("symbol_addrs.txt", "gap_symbol_addrs.txt", "lib_symbol_addrs.txt"):
        p = ROOT / "config" / name
        if p.exists():
            for s, a in re.findall(r"^\s*([^\s=;/]+)\s*=\s*0x([0-9A-Fa-f]+)\s*;", p.read_text(errors="replace"), re.M):
                out.setdefault(s, int(a, 16))
    return out


@lru_cache(maxsize=None)
def retail_ptmfs() -> dict[str, tuple[int, int, object]]:
    """D_x -> (delta, index, pfn) for .sdata entries that start like a pointer-to-member constant: 4 numeric bytes,
    then the function as a symbolic `.word SYM` (pfn = the name) or as numeric bytes (pfn = the address; splat
    writes an entry that is only read with lh as four `.short`s)."""
    out = {}
    item = re.compile(r"^\s+/\* [0-9A-F]+ [0-9A-F]{8}(?: [0-9A-F]+)? \*/ \.(word|short|half|byte) (\S+)\s*$")
    for f in (ROOT / "asm/data").glob("*.sdata.s"):
        blocks = re.findall(r"dlabel (" + DSYM + r")\n(.*?)enddlabel \1", f.read_text(errors="replace"), re.S)
        for name, block in blocks:
            data, sym = b"", None
            for line in block.split("\n"):
                if len(data) >= 8:
                    break
                m = item.match(line)
                if not m:
                    if line.strip() and not line.strip().startswith("/*"):
                        break
                    continue
                kind, arg = m.groups()
                vm = re.fullmatch(r"0x([0-9A-Fa-f]+)", arg)
                if vm:
                    data += int(vm.group(1), 16).to_bytes({"word": 4, "short": 2, "half": 2, "byte": 1}[kind], "little")
                elif kind == "word" and len(data) == 4 and re.fullmatch(DSYM, arg):
                    data, sym = data + b"\0\0\0\0", arg
                else:
                    break
            if len(data) >= 8:
                out[name] = (int.from_bytes(data[0:2], "little", signed=True),
                             int.from_bytes(data[2:4], "little", signed=True),
                             sym if sym is not None else int.from_bytes(data[4:8], "little"))
    return out


def _same_function(ours: str, retail) -> bool:
    if ours == retail:
        return True
    addrs = symbol_addrs()
    a = addrs.get(ours)
    b = retail if isinstance(retail, int) else addrs.get(retail)
    return a is not None and a == b


def repoint_ptmf(text: str, unit: str) -> tuple[str, list[str]]:
    """References to a pointer-to-member-function constant `$LCn` -> the retail D_x with the same value.

    g++ 2.95 writes `&cX::f` as a constant `$LCn: .half delta / .half index / .word f` in .sdata and loads it with
    %hi / %lo (uld, lh). As for the pools above, the retail function names the unit's entry (D_x in the shared .sdata
    segment): each constant a function references is renamed to the k-th not-yet-used D_x of its retail asm with the
    same delta, index and function, and a definition nothing references any more is dropped.
    """
    defs = {m.group(1): (int(m.group(2)), int(m.group(3)), m.group(4)) for m in PTMF_DEF.finditer(text)}
    if not defs:
        return text, []
    log = []
    for func, a, b in reversed(list(functions(text))):
        body = text[a:b]
        labels = [l for l in dict.fromkeys(re.findall(r"\$LC\d+\b", body)) if l in defs]
        if not labels:
            continue
        p = ROOT / "asm/nonmatchings" / unit / f"{func}.s"
        if not p.exists():
            continue
        ptmfs = retail_ptmfs()
        refs = [s for s in dict.fromkeys(re.findall(r"%(?:hi|lo)\((" + DSYM + r")", p.read_text(errors="replace")))
                if s in ptmfs]
        used = set()
        for label in labels:
            delta, index, fn = defs[label]
            hit = next((s for s in refs if s not in used and ptmfs[s][:2] == (delta, index)
                        and _same_function(fn, ptmfs[s][2])), None)
            if hit is None:
                continue
            used.add(hit)
            body = re.sub(re.escape(label) + r"\b(?!:)", hit, body)
            log.append(f"{func}: {label} -> {hit} (ptmf {delta}, {index}, {fn})")
        text = text[:a] + body + text[b:]
    dropped = False
    for label in defs:
        if re.search(re.escape(label) + r"\b(?!:)", text):
            continue
        text, n = re.subn(r"^(?:[ \t]*\.align[ \t]+\d+[ \t]*\n)?" + re.escape(label) + r":[ \t]*\n[ \t]*\.half[^\n]*\n"
                          r"[ \t]*\.half[^\n]*\n[ \t]*\.word[^\n]*\n", "", text, flags=re.M)
        dropped = dropped or n > 0
    if dropped:
        text = re.sub(r"^[ \t]*\.sdata[ \t]*\n(?=[ \t]*\.text[ \t]*\n)", "", text, flags=re.M)
    return text, log


LOCAL_STATIC = re.compile(r"(?<![\w$.])(?:_\$tmp_\d+|[A-Za-z_]\w*)\.\d+(?![\w$.])")
LOCAL_DEF = (r"(?:^\s*\.align\s+\d+\s*\n)?(?:^\s*\.size\s+{0},(\d+)\s*\n)?^{0}:[^\n]*\n"
             r"((?:\s*\.(?:align|word|half|byte|space|float|double|dword)\s[^\n]*\n)+)")


@lru_cache(maxsize=None)
def retail_words(name: str) -> bytes:
    """The leading words of a named data symbol, from splat's data files."""
    for f in (ROOT / "asm/data").glob("*.s"):
        m = re.search(r"dlabel " + re.escape(name) + r"\n((?:\s+/\*[^\n]*\.word 0x[0-9A-Fa-f]+\s*\n)+)",
                      f.read_text(errors="replace"))
        if m:
            return b"".join(int(w, 16).to_bytes(4, "little") for w in re.findall(r"\.word 0x([0-9A-Fa-f]+)", m.group(1)))
    return b""


def _references(lines) -> list[tuple[str, str, int]]:
    """[(how, symbol, offset)] of the data that instructions name, in order: how is %hi, %lo or gp-relative."""
    out = []
    off = r"[ \t]*(\+[ \t]*-?\w+)?"
    for line in lines:
        m = re.search(r"%(hi|lo)\(([\w$.]+)" + off, line)
        if m is None:
            m = re.search(r"/\* gp_rel: \((?P<s>[\w$.]+)" + off, line) \
                or re.match(r"\s*(?:l[bhwdq]u?|s[bhwdq]|l\.[sd]|s\.[sd]|[ls][wd]c1|la)\s+\$\w+,\s*"
                            r"(?P<s>[A-Za-z_][\w$.]*)" + off, line)
            if m:
                out.append(("gp", m.group("s"), int((m.group(2) or "0").lstrip("+ \t"), 0)))
        else:
            out.append((m.group(1), m.group(2), int((m.group(3) or "0").lstrip("+ \t"), 0)))
    return out


_ADDRESS: dict[str, int] = {}


def _address(name: str) -> int | None:
    """A retail data symbol's address: from its name (D_004A5828), else config/symbol_addrs.txt."""
    m = re.fullmatch(r"D_([0-9A-F]{8})", name)
    if m:
        return int(m[1], 16)
    if not _ADDRESS:
        text = (ROOT / "config/symbol_addrs.txt").read_text(errors="replace")
        _ADDRESS.update((n, int(x, 16)) for n, x in re.findall(r"^([\w$.]+)\s*=\s*0x([0-9A-Fa-f]+);", text, re.M))
    return _ADDRESS.get(name)


def _same_place(name: str, offset: int, other: str) -> bool:
    """Whether retail's symbol `other` is the byte `offset` after `name`: a later part of it that splat named, or, with a
    constant taken off an index, a place before it that has another object's name."""
    a, b = _address(name), _address(other)
    return a is not None and b is not None and a + offset == b


def repoint_statics(text: str, unit: str) -> tuple[str, list[str]]:
    """A function's own static data (`name.123`, and the flag `_$tmp_0.124` of a constructed one) -> retail's names.

    splat names retail's copy like any global (D_x, AddParentFunc_initFlag). The function's data references are paired
    with the retail asm's one by one; a static is renamed only if every other reference is the same and each of its own
    lands on one retail symbol. Constant data must also hold retail's bytes. The local copy is dropped."""
    log, renamed = [], set()
    for func, a, b in reversed(list(functions(text))):
        body = text[a:b]
        if not LOCAL_STATIC.search(body):
            continue
        p = ROOT / "asm/nonmatchings" / unit / f"{func}.s"
        if not p.exists():
            continue
        ours, retail = _references(body.splitlines()), _references(p.read_text(errors="replace").splitlines())
        names, taken, inside = {}, {}, {}
        same = len(ours) == len(retail)
        pairs = sorted(zip(ours, retail), key=lambda p: p[0][2] != p[1][2])     # a symbol's own start names it
        for (how, x, at), (rhow, y, rat) in pairs:
            if not LOCAL_STATIC.fullmatch(x):
                continue
            if at and not rat and _same_place(names.get(x, ""), at, y):         # splat split the object there
                inside[f"{x}+{at}"] = y
                same = same and how == rhow
                continue
            same = same and how == rhow and names.setdefault(x, y) == y and taken.setdefault(y, x) == x
        if not same or not names:
            log.append(f"{func}: its statics stay local ({len(ours)} references here, {len(retail)} in retail)")
            continue
        for x, y in names.items():
            d = re.search(LOCAL_DEF.format(re.escape(x)), text, re.M)
            if d is None:
                continue
            words = re.findall(r"\.word\s+(-?\w+)", d.group(2))
            if words and all(re.fullmatch(r"-?\d+|0x[0-9A-Fa-f]+", w) for w in words):
                ours_b = b"".join((int(w, 0) & 0xFFFFFFFF).to_bytes(4, "little") for w in words)
                if retail_words(y)[:len(ours_b)] != ours_b:
                    log.append(f"{func}: {x} holds other bytes than {y}; left local")
                    continue
            for part, z in inside.items():
                if part.startswith(x + "+"):
                    body = f"\t.extern\t{z}, 4\n" + re.sub(r"(?<![\w$.])" + re.escape(part) + r"(?!\w)",
                                                           lambda m, z=z: z, body)
            body = re.sub(r"(?<![\w$.])" + re.escape(x) + r"(?![\w$.])", lambda m, y=y: y, body)
            if any(how == "gp" and s == x for how, s, _ in ours):
                body = f"\t.extern\t{y}, {d.group(1) or 4}\n" + body
            log.append(f"{func}: {x} -> {y}")
            renamed.add(x)
        text = text[:a] + body + text[b:]
    for x in renamed:
        rest = re.sub(LOCAL_DEF.format(re.escape(x)), "", text, flags=re.M)
        rest = re.sub(rf"^\s*\.(?:type|local|l?comm)\s+{re.escape(x)}\b[^\n]*\n", "", rest, flags=re.M)
        if not re.search(r"(?<![\w$.])" + re.escape(x) + r"(?![\w$.])", rest):
            text = rest
    return text, log


def place_header_functions(text: str) -> str:
    """The copies of inline functions a unit's HEADER_INCLUDE_ASM lines ask for go to those lines' places, as in retail.

    `#pragma implementation` makes g++ emit a header's inline functions at the end of the unit, each in a section of
    its own (.gnu.linkonce.t.X), which our link drops. Each HEADER_INCLUDE_ASM(folder, X) line leaves a comment
    `#HEADER_FUNCTION X`, which X's block replaces. What else it emits there (the vtables, constructors retail has no
    copy of) stays in those sections in a unit of headers only, and goes in one with functions of its own: there a
    vtable would hide the one RETAIL_VTABLE_ALIAS binds its name to.
    """
    names = re.findall(r"^\s*#HEADER_FUNCTION (\S+)$", text, re.M)
    mixed = re.search(r"^\s*\.ent\s", text.split(".gnu.linkonce.", 1)[0], re.M) is not None
    for n in names:
        name = re.escape(n)
        m = re.search(rf"^\s*\.section\s+\.gnu\.linkonce\.t\.{name},[^\n]*\n(.*?^\s*\.end\s+{name}\n)", text, re.M | re.S)
        if m is None:
            sys.exit(f"HEADER_INCLUDE_ASM: no inline function {n} in the unit's headers")
        text = text[:m.start()] + text[m.end():]
        body = re.sub(rf"^(\s*)\.weak(\s+){name}$", rf"\1.globl\2{n}", "\t.text\n" + m.group(1), flags=re.M)
        text = re.sub(rf"^\s*#HEADER_FUNCTION {name}$", lambda _: body, text, flags=re.M)
    if mixed:       # a template's instances too, which every unit that uses it emits: one of them has retail's
        text = re.sub(r"^\s*\.section\s+\.gnu\.linkonce\." + ("" if names else r"t\.\w+__\w*\dZ\d") + r".*?"
                      r"(?=^\s*\.(?:section|text|data|rdata|sdata|extern)\b|\Z)", "", text, flags=re.M | re.S)
    elif names:
        text += "\t.text\n\t.align\t3\n"    # retail's objects end 8-byte aligned
    return text


def repoint(text: str, unit: str, assemble, symbols=None) -> tuple[str, list[str]]:
    """assemble(asm_text, extra_flags) -> object Path. Returns the rewritten assembly and a log.

    symbols(asm_text) -> {name: .text offset} for the functions and the table entries' labels; default: gas -L.
    (tools/ps2eeas_cc.py passes one that reads Ps2EeAs's own layout, which gas doesn't reproduce.)"""
    text = place_header_functions(text)
    text, log = repoint_literals(text, unit)
    text, slog = repoint_strings(text, unit)
    log += slog
    text, plog = repoint_pool(text, unit)
    log += plog
    text, mlog = repoint_ptmf(text, unit)
    log += mlog
    text, tlog = repoint_statics(text, unit)
    log += tlog
    if not TABLE.search(text):
        return text, log
    syms = symbols(text) if symbols else local_symbols(assemble(text, ["-Wa,-L"]))
    for func, a, b in reversed(list(functions(text))):  # back to front: earlier spans stay valid
        body = text[a:b]
        tables = list(TABLE.finditer(body))
        if not tables:
            continue
        info = retail_func(unit, func)
        if info is None or func not in syms:
            log.append(f"{func}: no retail asm, tables left local")
            continue
        start, names = info
        if len(names) != len(tables):
            log.append(f"{func}: {len(tables)} tables here, {len(names)} in retail; left local")
            continue
        accepted = []
        for t, name in zip(tables, names):
            label, entries = t.group(1), re.findall(r"\$L\d+", t.group(2))
            ours = [syms.get(e, -1) - syms[func] for e in entries]
            words = retail_tables().get(name)
            if words is not None and len(words) < len(ours):
                words = list(words)
                for tail in retail_table_tails().get(name, []):
                    words += tail
                    if len(words) >= len(ours):
                        log.append(f"{func}: {name} continues past splat label(s) to {len(words)} words")
                        break
            if words is None or len(words) < len(ours):
                log.append(f"{func}: {name} missing or shorter than {label}; left local")
                continue
            if ours != [w - start for w in words[:len(ours)]] or any(words[len(ours):]):
                log.append(f"{func}: {label} differs from {name}; left local")
                continue
            accepted.append((t, name))
            log.append(f"{func}: {label} -> {name} ({len(ours)} entries)")
        for t, name in reversed(accepted):
            body = body[:t.start()] + body[t.end():]
        for t, name in accepted:
            body = re.sub(r"%(hi|lo)\(" + re.escape(t.group(1)) + r"\)", lambda m, n=name: f"%{m.group(1)}({n})", body)
        text = text[:a] + body + text[b:]
    return text, log


def main() -> None:
    args = sys.argv[1:]
    unit = args[args.index("--unit") + 1]
    argv = args[args.index("--") + 1:]
    out = Path(argv[argv.index("-o") + 1])
    src = next(a for a in argv if a.endswith((".cpp", ".c")))

    s_path = Path(str(out) + ".jt.s")
    cmd = list(argv)
    cmd[cmd.index("-c")] = "-S"
    cmd[cmd.index("-o") + 1] = str(s_path)
    r = subprocess.run(cmd, capture_output=True, text=True)
    sys.stderr.write(r.stderr)
    if r.returncode:
        sys.exit(r.returncode)

    asm_base = [a for a in argv if a not in ("-xc++", "-xc")]

    def assemble(text: str, extra: list[str], dest: Path | None = None) -> Path:
        dest = dest or Path(str(out) + ".jtcheck.o")
        path = Path(str(dest) + ".s")
        path.write_text(text)
        c = list(asm_base)
        c[c.index(src)] = str(path)
        c[c.index("-o") + 1] = str(dest)
        c[c.index("-c"):c.index("-c") + 1] = ["-c", *extra]
        rr = subprocess.run(c, capture_output=True, text=True)
        if rr.returncode:
            sys.stderr.write(rr.stderr)
            sys.exit(rr.returncode)
        path.unlink()
        return dest

    text = s_path.read_text()
    new, log = repoint(text, unit, assemble)
    assemble(new, [], out)
    for p in (s_path, Path(str(out) + ".jtcheck.o")):
        p.unlink(missing_ok=True)
    if log and "-v" in args[:args.index("--")]:
        sys.stderr.write("".join(f"jtbl_cc: {l}\n" for l in log))


if __name__ == "__main__":
    main()
