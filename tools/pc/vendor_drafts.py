#!/usr/bin/env python3
"""vendor_drafts: copy the harness drafts the host build and its checks splice into the fork's host/drafts, and audit
that directory (CLAUDE.md hard rule 1: no game data in git).

    python3 tools/pc/vendor_drafts.py [--dest DIR] [--from D ..] [--only SYM ..] [--dry-run]   # vendor
    python3 tools/pc/vendor_drafts.py --audit [DIR]                                             # audit only

The host build (tools/pc/host_build.py) splices a draft into its unit for every no-C function the link references
(tools/pc/data/no_c_functions.tsv); abi_check / offset_check / pun_check --drafts splice one for every no-C function
whose unit the host keeps (not host_build.DROPPED). Vendoring copies exactly that second set (a superset of the
first), each from the first of the --from directories that has it (default tools/.harness/results_host, then allc,
then results: host_build's old lookup order), to DEST/<sym>.cpp (default ssx3/host/drafts), in the same format, with
one change: the PS2 branches of `#if EE_INLINE_ASM` blocks (inline asm, the EE's half) are dropped and their host
branches (`#else`) kept, since the host never compiles the PS2 branch; one comment line marks each dropped block. The
harness drafts keep their PS2 branches. --only limits vendoring to the given symbols (a re-vendored draft after a
harness fix); --dry-run lists what would change.

Audit (after vendoring, and --audit): every DEST file but README.md is a <sym>.cpp of a no-C function, with no
INCLUDE_ASM / INCLUDE_RODATA line, no EE_INLINE_ASM block, no asm statement (asm labels, `__asm__("name")`, are
fine), no splat marker (glabel, .set noreorder, address comments) and no brace initializer of 64 numbers or more (a
data table: those come from the disc). Prints the file count and sizes; exit 1 on any finding.
"""
import argparse
import re
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).absolute().parent))
from paths import DATA, FORK, HARNESS  # noqa: E402  (tools/pc/paths.py)
import host_build  # noqa: E402

FROM = [HARNESS / "results_host", HARNESS / "allc", HARNESS / "results"]
IF_EE = re.compile(r"\s*#\s*if\s+EE_INLINE_ASM\s*(/[*/].*)?$")
IF_ANY = re.compile(r"\s*#\s*if(n?def)?\b")
ELIF = re.compile(r"\s*#\s*elif\b")
ELSE = re.compile(r"\s*#\s*else\b")
ENDIF = re.compile(r"\s*#\s*endif\b")
NOTE = "// host/drafts: the PS2 branch (#if EE_INLINE_ASM) is not vendored; the harness draft has it"
ASM = re.compile(r"\b(asm|__asm__|__asm)\b\s*(volatile\b|__volatile__\b)?\s*\(")
ASM_LABEL = re.compile(r"\(\s*\"[A-Za-z0-9_$.]+\"\s*\)")
SPLAT = re.compile(r"\bglabel\b|\.set\s+no(reorder|at)\b|/\*\s*[0-9A-F]{6} [0-9A-F]{8} [0-9A-F]{8}\s*\*/")
NUM = re.compile(r"\b(0x[0-9A-Fa-f]+|\d+\.\d*f?|\d+)\b")
INIT = re.compile(r"=\s*\{(?:[^{};]|\{[^{}]*\})*\}")


def strip_ee(text: str, name: str) -> tuple[str, int]:
    """TEXT with each `#if EE_INLINE_ASM` block's PS2 branch dropped and its `#else` branch kept -> (text, blocks)."""
    out, stack, n = [], [], 0      # stack: None for another conditional, "asm" / "host" for an EE_INLINE_ASM one

    def keeping():
        return all(f != "asm" for f in stack)
    for ln in text.split("\n"):
        if IF_EE.match(ln):
            if keeping():
                out.append(ln[:len(ln) - len(ln.lstrip())] + NOTE)
            stack.append("asm")
            n += 1
        elif IF_ANY.match(ln):
            if keeping():
                out.append(ln)
            stack.append(None)
        elif stack and stack[-1] is not None and ELIF.match(ln):
            sys.exit(f"{name}: #elif in an EE_INLINE_ASM block: vendor it by hand")
        elif stack and stack[-1] is not None and ELSE.match(ln):
            stack[-1] = "host"
        elif stack and ENDIF.match(ln):
            if stack.pop() is None and keeping():
                out.append(ln)
        elif keeping():
            out.append(ln)
    if stack:
        sys.exit(f"{name}: unbalanced #if")
    return "\n".join(out), n


def uncomment(text: str) -> str:
    """TEXT without its comments (lines kept)."""
    text = re.sub(r"/\*.*?\*/", lambda m: "\n" * m.group(0).count("\n"), text, flags=re.S)
    return re.sub(r"//[^\n]*", "", text)


def audit_text(text: str) -> list:
    """The hard-rule-1 findings in one draft -> [(line, what)]."""
    bad = []
    code = uncomment(text)
    for i, ln in enumerate(code.split("\n"), 1):
        if re.match(r"\s*INCLUDE_(ASM|RODATA)\(", ln):
            bad.append((i, "INCLUDE_ASM / INCLUDE_RODATA line"))
        if "EE_INLINE_ASM" in ln:
            bad.append((i, "an EE_INLINE_ASM block (vendor the host branch only)"))
        for m in ASM.finditer(ln):
            if not ASM_LABEL.match(ln, m.end() - 1):
                bad.append((i, "an asm statement (only asm labels are allowed)"))
    for i, ln in enumerate(text.split("\n"), 1):
        if SPLAT.search(ln):
            bad.append((i, "a splat marker"))
    for m in INIT.finditer(code):
        n = len(NUM.findall(m.group(0)))
        if n >= 64:
            bad.append((code.count("\n", 0, m.start()) + 1, f"a brace initializer of {n} numbers (a data table?)"))
    return bad


def no_c() -> dict:
    """tools/pc/data/no_c_functions.tsv -> {symbol: unit}."""
    rows = (DATA / "no_c_functions.tsv").read_text().splitlines()[1:]
    return {f[0]: f[1] for f in (ln.split("\t") for ln in rows if ln.strip())}


def audit(dest: Path) -> int:
    """Audits DEST/*.cpp; prints the findings and a summary -> the finding count."""
    noc = no_c()
    files = sorted(p for p in dest.glob("*") if p.name != "README.md")
    nbad = 0
    for p in files:
        if p.suffix != ".cpp" or p.stem not in noc:
            print(f"AUDIT {p.name}: not a <sym>.cpp of a no-C function (tools/pc/data/no_c_functions.tsv)")
            nbad += 1
            continue
        for line, what in audit_text(p.read_text(encoding="latin-1")):
            print(f"AUDIT {p.name}:{line}: {what}")
            nbad += 1
    sizes = sorted((p.stat().st_size, p.name) for p in files)
    total = sum(s for s, _ in sizes)
    big = ", ".join(f"{n} {s // 1024} KB" for s, n in sizes[-3:][::-1])
    print(f"drafts audit: {len(files)} files, {total // 1024} KB (largest: {big}), {nbad} findings")
    return nbad


def main():
    ap = argparse.ArgumentParser(description=__doc__.split("\n\n")[0])
    ap.add_argument("--dest", type=Path, default=FORK / "host/drafts")
    ap.add_argument("--from", dest="src", type=Path, action="append", help="draft directories, in lookup order")
    ap.add_argument("--only", nargs="+", metavar="SYM")
    ap.add_argument("--dry-run", action="store_true")
    ap.add_argument("--audit", nargs="?", const="", metavar="DIR", help="audit DIR (default --dest) and stop")
    a = ap.parse_args()
    if a.audit is not None:
        sys.exit(1 if audit(Path(a.audit) if a.audit else a.dest) else 0)
    dirs = [d.resolve() for d in (a.src or FROM)]
    want = {s: u for s, u in no_c().items() if u not in host_build.DROPPED}
    if a.only:
        unknown = sorted(set(a.only) - set(want))
        if unknown:
            sys.exit(f"not a no-C function of a kept unit: {', '.join(unknown)}")
        want = {s: want[s] for s in a.only}
    a.dest.mkdir(parents=True, exist_ok=True)
    tally = {"new": 0, "changed": 0, "same": 0, "no draft": 0, "stripped": 0}
    for sym in sorted(want):
        p = host_build.draft_path(sym, dirs)
        if not p:
            print(f"{sym}: no draft in {', '.join(map(str, dirs))}")
            tally["no draft"] += 1
            continue
        text, n = strip_ee(p.read_text(encoding="latin-1"), p.name)
        tally["stripped"] += n > 0
        d = a.dest / f"{sym}.cpp"
        old = d.read_text(encoding="latin-1") if d.exists() else None
        what = "same" if old == text else "new" if old is None else "changed"
        tally[what] += 1
        if what != "same":
            print(f"{sym}: {what} from {p.parent.name}" + (f" ({n} EE_INLINE_ASM blocks dropped)" if n else ""))
            if not a.dry_run:
                d.write_text(text, encoding="latin-1")
    print("vendored: " + ", ".join(f"{v} {k}" for k, v in tally.items()) + (" (dry run)" if a.dry_run else ""))
    if not a.dry_run:
        sys.exit(1 if audit(a.dest) else 0)


if __name__ == "__main__":
    main()
