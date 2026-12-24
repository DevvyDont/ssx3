#!/usr/bin/env python3
"""override_check: the pc/ layer's guard (ssx3/pc/README.md). Whole-function overrides must be re-reviewed when the
decomp's original changes, and the PC_HOOK registry must agree with its uses.

    python3 tools/pc/override_check.py [--root FORK] [-v]     # check (exit 1 on any finding)
    python3 tools/pc/override_check.py [--root FORK] --update # accept: rewrite FORK/host/overrides.sha

1. Overrides. host/replaced_functions.txt lists the game functions that host/ or pc/ replaces at link time
   (tools/pc/host_build.py weakens the game's definition). host/overrides.sha holds, per symbol, a hash of the
   decomp's original as the host build would otherwise compile it, found by the first rule that applies:
     skip_asm  an INCLUDE_ASM site for the symbol with an `#ifdef SKIP_ASM` C body: the `//NN%` marker above the
               site, and the body up to its #endif;
     draft     an INCLUDE_ASM site with no C body: the vendored draft host/drafts/<sym>.cpp the host build splices;
     asm       an INCLUDE_ASM site with neither: the retail asm, which cannot change (the site's unit only);
     c         no INCLUDE_ASM site: the C definition of the symbol in src/ (signature through its closing brace).
   An Itanium name (`_Z20cBezierMan_constructv`, the host's spelling of a C++ function) is demangled with c++filt
   and matched to the INCLUDE_ASM name of the same function in g++ 2.95's spelling (`cBezierMan_construct__Fv`).
   The hash is the sha1 (12 digits) of the kind, the marker and the code with comments and whitespace runs removed,
   so documentation and layout rounds pass and any code change fails. A symbol not in the file, a stale row, or a
   changed hash fails with what to re-review; after the review, --update accepts (commit the file with the round).
2. Hooks (include/pc_hook.h). The names of pc/hooks.tsv's rows, of the PC_HOOK_DECL / PC_HOOK_DECL_INT lines in
   include/pc_hook.h and of the PcHook_<name> definitions in pc/ must be one set; every PC_HOOK(name, ...) or
   PC_HOOK_HANDLED(name, ...) in src/, include/ or host/drafts/ must name a registered hook (and every registered hook be used,
   at the file its row's site names); and no hook argument may contain `++`, `--` or an assignment (the PS2 never
   evaluates them: include/pc_hook.h's contract).
Output: one line per finding (-v also lists every override), then `override_check: N overrides, M hooks, K findings`.
"""
import argparse
import hashlib
import re
import subprocess
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).absolute().parent))
from paths import FORK  # noqa: E402  (tools/pc/paths.py)
SITE = re.compile(r'INCLUDE_ASM\(\s*"(?P<unit>[^"]+)"\s*,\s*(?P<sym>[A-Za-z0-9_$.]+)\s*\);')
HEADER = """# The decomp originals of the functions host/replaced_functions.txt replaces, hashed by
# tools/pc/override_check.py (its docstring says what is hashed). A changed original fails tools/full_check.sh until
# the override is re-reviewed against it and `tools/pc/override_check.py --update` rewrites this file.
# SYMBOL                              HASH          KIND      SOURCE
"""


def uncomment(text: str) -> str:
    """TEXT without comments (string literals are kept as they are)."""
    out, i, n = [], 0, len(text)
    while i < n:
        c = text[i]
        if c in "\"'":
            j = i + 1
            while j < n and text[j] != c:
                j += 2 if text[j] == "\\" else 1
            out.append(text[i:j + 1])
            i = j + 1
        elif text.startswith("//", i):
            j = text.find("\n", i)
            i = n if j < 0 else j
        elif text.startswith("/*", i):
            j = text.find("*/", i + 2)
            out.append("\n" * text.count("\n", i, n if j < 0 else j))
            i = n if j < 0 else j + 2
        else:
            out.append(c)
            i += 1
    return "".join(out)


def norm(code: str) -> str:
    """CODE without comments, its whitespace runs as single spaces (what the hash sees)."""
    return " ".join(uncomment(code).split())


def digest(*parts: str) -> str:
    """The first 12 hex digits of the sha1 of PARTS (NUL-separated)."""
    return hashlib.sha1("\0".join(parts).encode("latin-1")).hexdigest()[:12]


def manifest(root: Path) -> dict:
    """host/replaced_functions.txt -> {symbol: module}."""
    res = {}
    for ln in (root / "host/replaced_functions.txt").read_text().splitlines():
        if ln.strip() and not ln.lstrip().startswith("#"):
            f = ln.split(None, 2)
            res[f[0]] = f[1] if len(f) > 1 else "?"
    return res


def sources(root: Path) -> dict:
    """{path relative to ROOT: text} of src/'s units."""
    return {str(p.relative_to(root)): p.read_text(encoding="latin-1")
            for p in sorted((root / "src").rglob("*")) if p.suffix in (".c", ".cpp", ".inl")}


def block_end(text: str, start: int) -> int:
    """The end of the `#ifdef SKIP_ASM` block opening at START (after its #endif line), nesting-aware."""
    depth, pos = 0, start
    for m in re.finditer(r"(?m)^[ \t]*#[ \t]*(if|ifdef|ifndef|endif)\b.*$", text[start:]):
        depth += 1 if m.group(1) != "endif" else -1
        pos = start + m.end()
        if depth == 0:
            return pos
    raise ValueError("unbalanced #ifdef SKIP_ASM")


def brace_end(text: str, open_at: int) -> int:
    """The index after the brace closing the one at OPEN_AT (TEXT without comments)."""
    depth = 0
    for i in range(open_at, len(text)):
        if text[i] == "{":
            depth += 1
        elif text[i] == "}":
            depth -= 1
            if depth == 0:
                return i + 1
    raise ValueError("unbalanced braces")


def demangle(sym: str) -> str:
    """An Itanium name's demangled spelling, else SYM."""
    if not sym.startswith("_Z"):
        return sym
    r = subprocess.run(["c++filt", sym], capture_output=True, text=True)
    return r.stdout.strip() or sym


def site_names(sym: str, sites: dict) -> list:
    """The INCLUDE_ASM names SYM can be: itself, or for an Itanium name the g++ 2.95 spelling of the same function
    (`name__F...` for a free function, `name__<len>Class...` for a member)."""
    if sym in sites:
        return [sym]
    dm = demangle(sym)
    if dm == sym:
        return []
    qual = dm.split("(")[0]
    base = qual.split("::")[-1]
    cls = qual.split("::")[-2] if "::" in qual else None
    pre = f"{base}__F" if cls is None else f"{base}__{len(cls)}{cls}"
    return [s for s in sites if s.startswith(pre)]


def original(root: Path, sym: str, srcs: dict, sites: dict) -> tuple:
    """SYM's original -> (hash, kind, source) or (None, error, "")."""
    names = site_names(sym, sites)
    if len(names) > 1:
        return None, f"several INCLUDE_ASM sites may be it: {', '.join(names)}", ""
    if names:
        name = names[0]
        rel, m = sites[name]
        text = srcs[rel]
        prev = text[:m.start()].rstrip("\n").rsplit("\n", 1)[-1]
        marker = prev.strip() if re.match(r"\s*//\s*[0-9.]+\s*%", prev) else ""
        rest = text[m.end():]
        sk = re.match(r"[ \t]*\n[ \t]*#[ \t]*ifdef[ \t]+SKIP_ASM\b", rest)
        if sk:
            start = m.end() + sk.group(0).index("#")
            end = block_end(text, start)
            return digest("skip_asm", name, marker, norm(text[start:end])), "skip_asm", rel
        draft = root / "host/drafts" / f"{name}.cpp"
        if draft.exists():
            return (digest("draft", name, norm(draft.read_text(encoding="latin-1"))), "draft",
                    str(draft.relative_to(root)))
        return digest("asm", name, rel), "asm", rel
    # a C definition: the symbol's name (or the demangled one's last component) at a definition
    dm = demangle(sym).split("(")[0]
    spell = re.escape(dm).replace(r"\:\:", r"\s*::\s*") if "::" in dm else re.escape(dm)
    pat = re.compile(r"(?m)^[A-Za-z_][^;{}()=#]*?\b" + spell + r"\s*\([^;{}]*\)[^;{}]*\{")
    hits = []
    for rel, text in srcs.items():
        if dm.split("::")[-1] not in text:
            continue
        code = uncomment(text)
        for m in pat.finditer(code):
            hits.append((rel, code, m))
    if len(hits) != 1:
        return None, ("no definition in src/" if not hits else
                      f"{len(hits)} definitions: " + ", ".join(sorted({h[0] for h in hits}))), ""
    rel, code, m = hits[0]
    end = brace_end(code, m.end() - 1)
    return digest("c", sym, norm(code[m.start():end])), "c", rel


def read_sha(path: Path) -> dict:
    """host/overrides.sha -> {symbol: (hash, kind, source)}."""
    res = {}
    if path.exists():
        for ln in path.read_text().splitlines():
            f = ln.split()
            if f and not f[0].startswith("#") and len(f) >= 4:
                res[f[0]] = (f[1], f[2], f[3])
    return res


def check_overrides(root: Path, update: bool, verbose: bool) -> tuple[int, list]:
    """-> (override count, findings); --update rewrites host/overrides.sha."""
    srcs = sources(root)
    sites = {}
    for rel, text in srcs.items():
        for m in SITE.finditer(text):
            sites.setdefault(m.group("sym"), (rel, m))
    man = manifest(root)
    shaf = root / "host/overrides.sha"
    old = read_sha(shaf)
    new, bad = {}, []
    for sym in man:
        h, kind, src = original(root, sym, srcs, sites)
        if h is None:
            bad.append(f"OVERRIDE {sym}: the original is not found ({kind}): name it in src/ or fix the manifest")
            continue
        new[sym] = (h, kind, src)
        if verbose:
            print(f"  {sym}: {kind} {src} {h}")
        if update:
            continue
        if sym not in old:
            bad.append(f"OVERRIDE {sym} ({man[sym]}): not accepted yet: review the replacement against {src} "
                       f"({kind}), then --update")
        elif old[sym][0] != h:
            bad.append(f"OVERRIDE {sym} ({man[sym]}): the original changed ({old[sym][1]} {old[sym][2]} -> {kind} "
                       f"{src}): re-review host/ or pc/'s replacement against it, then --update")
    if not update:
        bad += [f"OVERRIDE {s}: in host/overrides.sha but not replaced any more: --update" for s in old if s not in man]
    elif not bad:
        w = max([len(s) for s in new] + [36])
        shaf.write_text(HEADER + "".join(f"{s:<{w}}  {h}  {k:<8}  {src}\n" for s, (h, k, src) in new.items()))
        print(f"wrote {shaf} ({len(new)} overrides)")
    return len(man), bad


def check_hooks(root: Path) -> tuple[int, list]:
    """-> (registered hook count, findings) of the PC_HOOK registry."""
    bad = []
    tsv = root / "pc/hooks.tsv"
    rows = {}
    if tsv.exists():
        for ln in tsv.read_text().splitlines()[1:]:
            f = ln.split("\t")
            if f and f[0].strip() and not f[0].startswith("#"):
                rows[f[0].strip()] = f[1].strip() if len(f) > 1 else ""
    hdr = root / "include/pc_hook.h"
    decls = set(re.findall(r"\bPC_HOOK_DECL(?:_INT)?\(\s*(\w+)\s*,", uncomment(hdr.read_text()))) \
        if hdr.exists() else set()
    decls.discard("name")       # the macro's own definition
    defs = set()
    if (root / "pc").is_dir():
        for p in (root / "pc").rglob("*"):
            if p.suffix in (".c", ".cpp"):
                defs |= set(re.findall(r"\bPcHook_(\w+)\s*\([^;{}]*\)\s*\{",
                                       uncomment(p.read_text(encoding="latin-1"))))
    for what, names in (("include/pc_hook.h PC_HOOK_DECL", decls), ("pc/ PcHook_ definition", defs)):
        for n in sorted(set(rows) - names):
            bad.append(f"HOOK {n}: in pc/hooks.tsv, no {what}")
        for n in sorted(names - set(rows)):
            bad.append(f"HOOK {n}: a {what} not in pc/hooks.tsv")
    used = {}
    units = sources(root)
    units.update({str(p.relative_to(root)): p.read_text(encoding="latin-1")     # round FR1: a hook in a vendored
                  for p in sorted((root / "host/drafts").glob("*.cpp"))})       # draft (host/drafts/<sym>.cpp)
    units.update({str(p.relative_to(root)): p.read_text(encoding="latin-1")     # a header's inline function
                  for p in sorted((root / "include").rglob("*.h")) if p.name != "pc_hook.h"})
    for rel, text in units.items():
        code = uncomment(text)
        for m in re.finditer(r"\bPC_HOOK(?:_HANDLED)?\(\s*(\w+)", code):
            i, depth = m.end(), 1
            while i < len(code) and depth:
                depth += {"(": 1, ")": -1}.get(code[i], 0)
                i += 1
            args = code[m.end():i - 1]
            line = code.count("\n", 0, m.start()) + 1
            used.setdefault(m.group(1), set()).add(rel)
            if m.group(1) not in rows:
                bad.append(f"HOOK {m.group(1)}: used at {rel}:{line}, not registered in pc/hooks.tsv")
            if re.search(r"\+\+|--|(?<![=!<>+\-*/%&|^])=(?!=)|[+\-*/%&|^]=|<<=|>>=", args):
                bad.append(f"HOOK {m.group(1)}: {rel}:{line}: an argument with a side effect ({args.strip()})")
    for n, site in rows.items():
        f = site.split(":")[0]
        if n not in used:
            bad.append(f"HOOK {n}: registered, never used in src/ or include/")
        elif f and f not in used[n]:
            bad.append(f"HOOK {n}: pc/hooks.tsv names {f}, used in {', '.join(sorted(used[n]))}")
    return len(rows), bad


def main():
    ap = argparse.ArgumentParser(description=__doc__.split("\n\n")[0])
    ap.add_argument("--root", type=Path, default=FORK, help="the fork tree (default the fork's working tree)")
    ap.add_argument("--update", action="store_true", help="accept: rewrite host/overrides.sha")
    ap.add_argument("-v", action="store_true", help="list every override's original")
    a = ap.parse_args()
    root = a.root.resolve()
    n, bad = check_overrides(root, a.update, a.v)
    nh, hbad = check_hooks(root)
    bad += hbad
    for b in bad:
        print(b)
    print(f"override_check: {n} overrides, {nh} hooks, {len(bad)} findings")
    sys.exit(1 if bad else 0)


if __name__ == "__main__":
    main()
