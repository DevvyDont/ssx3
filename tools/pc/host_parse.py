#!/usr/bin/env python3
"""Phase 3 step 0 triage: what stops the fork's C from compiling for a 32-bit x86 host (notes/port/PLATFORM.md).

    tools/.venv-clang/bin/python tools/pc/host_parse.py [--jobs N] [--units PREFIX ...] [--out DIR]

Parses every unit with libclang (syntax and semantic checks, no code generation) twice, with the same flags the
readability scorer uses (-DSKIP_ASM, the fork's include paths, gnu++98 / gnu89):
  - mips:  -target mipsel-unknown-linux-gnu (the scorer's baseline: errors there are clang-vs-g++-2.95 dialect issues)
  - host:  -target i386-pc-linux-gnu -DHOST (the port target: errors only here are host issues)
Writes DIR/host_errors.tsv (target, unit, line, kind, message) and prints a table of error kinds per target.
Read-only: nothing in the fork changes.
"""
import argparse
import collections
import re
import sys
from concurrent.futures import ProcessPoolExecutor
from pathlib import Path

import clang.cindex as ci

sys.path.insert(0, str(Path(__file__).absolute().parent))
from paths import FORK, WS  # noqa: E402  (tools/pc/paths.py)
SSX3 = FORK
COMMON = ["-DSKIP_ASM", "-Iinclude", "-isystem", "include/sdk/ee", "-w", "-ferror-limit=0", "-fno-spell-checking"]
# include/gcc (the PS2 compiler's local headers) only for the mips parse; the host uses clang's own
TARGETS = {"mips": ["-target", "mipsel-unknown-linux-gnu", "-isystem", "include/gcc"],
           "host": ["-target", "i386-pc-linux-gnu", "-malign-double", "-DHOST"]}
KINDS = [  # (kind, regex on the message), first match wins
    ("inline asm", r"asm|register name|constraint|clobber"),
    ("layout assert", r"static.?assert|CHECK_OFFSET|CHECK_SIZE|negative size|array size is negative"),
    ("128-bit type", r"__int128|128|vector size|mode\(TI\)|TImode"),
    ("long long / 64-bit", r"long long|mode\(DI\)"),
    ("redeclaration / conflict", r"redefinition|conflicting|redeclar|different type|ambiguous"),
    ("undeclared", r"undeclared|unknown type name|no member named|use of undeclared|no matching"),
    ("cast / conversion", r"cannot (cast|initialize|convert)|incompatible|cast from|invalid conversion|narrow"),
    ("g++ 2.95 extension", r"<\?|>\?|__builtin_|signature|named return|typeof"),
]
_index = None


def kind_of(msg: str) -> str:
    for k, rx in KINDS:
        if re.search(rx, msg, re.I):
            return k
    return "other"


def parse(job):
    target, path = job
    global _index
    if _index is None:
        _index = ci.Index.create()
    rel = str(path.relative_to(SSX3))
    lang = ["-x", "c++", "-std=gnu++98"] if path.suffix == ".cpp" else ["-x", "c", "-std=gnu89"]
    src = path.read_bytes().decode("latin-1")
    try:
        tu = _index.parse(rel, args=lang + COMMON + TARGETS[target] + [f"-I{Path(rel).parent}"],
                          unsaved_files=[(rel, src)], options=ci.TranslationUnit.PARSE_SKIP_FUNCTION_BODIES * 0)
    except ci.TranslationUnitLoadError as e:
        return [(target, rel, 0, "parse failed", str(e))]
    out = []
    for d in tu.diagnostics:
        if d.severity >= ci.Diagnostic.Error:
            f = d.location.file.name if d.location.file else rel
            out.append((target, f, d.location.line, kind_of(d.spelling), d.spelling.replace("\t", " ")))
    return out


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--jobs", type=int, default=16)
    ap.add_argument("--units", nargs="*")
    ap.add_argument("--out", type=Path, default=WS / "notes/port")
    a = ap.parse_args()
    import os
    os.chdir(SSX3)
    units = sorted(p for p in (SSX3 / "src").rglob("*") if p.suffix in (".c", ".cpp"))
    if a.units:
        units = [p for p in units if any(str(p.relative_to(SSX3 / "src")).startswith(u) for u in a.units)]
    jobs = [(t, p) for t in TARGETS for p in units]
    rows = []
    with ProcessPoolExecutor(a.jobs) as ex:
        for r in ex.map(parse, jobs, chunksize=4):
            rows += r
    # a header's error is reported once per includer: count each (target, file, line, message) once
    rows = sorted(set(rows))
    a.out.mkdir(parents=True, exist_ok=True)
    with open(a.out / "host_errors.tsv", "w") as f:
        f.write("target\tfile\tline\tkind\tmessage\n")
        for r in rows:
            f.write("\t".join(map(str, r)) + "\n")
    tally = collections.Counter((r[0], r[3]) for r in rows)
    files = collections.Counter((r[0], r[1]) for r in rows)
    kinds = sorted({k for _, k in tally})
    print(f"{len(units)} units; distinct errors: mips {sum(v for (t, _), v in tally.items() if t == 'mips')}, "
          f"host {sum(v for (t, _), v in tally.items() if t == 'host')}")
    print(f"{'kind':28} {'mips':>6} {'host':>6}")
    for k in sorted(kinds, key=lambda k: -tally[("host", k)]):
        print(f"{k:28} {tally[('mips', k)]:6} {tally[('host', k)]:6}")
    print("files with most host errors:", ", ".join(f"{f} {n}" for (t, f), n in files.most_common(40)
                                                    if t == "host")[:600])


if __name__ == "__main__":
    main()
