#!/usr/bin/env python3
"""Host build step 1: compile and link the i386 host executable (docs/port/HOST_LINK_STEP1.md).

    python3 tools/pc/host_build.py --out DIR [--rev REV] [--jobs N] [--draft-dir DIR] [--host-dir HDIR] [--run]
    python3 tools/pc/host_build.py --out DIR --host-only [--run] [--hostdata]    # after a full build into DIR

Like tools/allc_build.sh for the all-C PS2 build. Everything goes to --out (scratch or gitignored): the data object
holds the user's game data and the executable is built from it, so neither is ever committed.

1. Compiles every unit of the fork snapshot (git archive REV) with host_compile.py's flags, into OUT/hc.
2. Leaves out the units the host drops (host_link.DROPPED: the Sony SDK and runtime, crt0) and seg/ctor_1218 (crt's
   EH-frame teardown).
2b. host/game_runtime.txt (online N0b): functions of dropped units that the host compiles from their C anyway (the
   game's newlib: expf, logf, tanf, fmodf, log, qsort, bsearch), cut out into OUT/hc/tree/src/hostrt/ (game_runtime).
3. The no-C functions the link references (tools/pc/data/no_c_functions.tsv): each one's draft is spliced into its unit
   at its INCLUDE_ASM site (so it shares the unit's statics), first alone, to see which drafts compile for the host,
   then all together. Drafts come from the host tree's drafts/ (the fork's host/drafts: one <sym>.cpp per function,
   host-only C, tools/pc/vendor_drafts.py), after any --draft-dir given (an agent's fixed copies, tried first).
   Repeats while drafts reference more no-C functions.
4. Compiles the fork's host/ directory (working tree; .c gnu11, .cpp gnu++98): host/plat, host/runtime, host/stubs
   (never host/drafts), and the fork's pc/ (PC-only features, pc/README.md; --pc-dir), as platform objects.
5. tools/pc/gen_hostdata.py over every object but the stubs (the data labels, from the user's ELF), and the VU
   microcode chains in .vutext that the code references (vu0prog.h reads vu0_programChainB), from the same ELF.
6. A probe (host_link.py --no-compile) of everything but the stubs: its category (c) is what gen_stubs.py stubs, and
   it classifies whatever else is undefined.
7. The real link: clang -m32 -fuse-ld=lld -no-pie with crt1 / libc / libstdc++ / libm, `main` from bx/ps2main; the
   image at host_win32.IMAGE_BASE (0x100000, the PS2 executable's address) on both hosts (round B2: docs/port/BOOT.md,
   "Memory layout").
   Undefined names are listed by the probe's category. --run then runs it once under `timeout 10`.

--host-only (the fix-and-run loop, a few seconds): reuses DIR's game objects (drafts spliced, stale names renamed),
stubs, hostdata and vutext.o from the last full build (DIR/state.json), recompiles only the fork's host/ (plat and
runtime) and pc/ and relinks with the same command. It refuses when REV's src/, include/ or config/, or the drafts,
differ from the full build's (rebuild fully then; a commit that touches only host/ but host/drafts, pc/ or tools
needs no rebuild). gen_hostdata reruns
(about 20 s) only when host/ changes what it reads: a name the host objects leave for hostdata, or a host definition
of a name the game objects or hostdata refer to; --hostdata forces it. host/replaced_functions.txt names the game
functions host/ replaces: their game definitions are weakened in copies of the objects (replace_game). The result
is the binary a full build of the same inputs gives (DIR/ssx3_host).

--host-dir HDIR (both modes): compiles HDIR (a copy of host/: plat, runtime, stubs, drafts, replaced_functions.txt)
instead of the fork's host/ working tree, e.g. an agent's copy in scratch; object names stay host_<path>.o. Its
drafts/ are the default drafts. --pc-dir PDIR likewise for pc/ (object names pc_<path>.o).

--patch-dir PDIR (both modes): applies PDIR/*.patch, proposed src/ / include/ fixes (diff -u, a/ b/ paths), to the
snapshot after the drafts are spliced in, and recompiles the units they change (headers: every unit that includes
them). Dropping a patch from PDIR undoes it on the next run. The fork itself is never touched.

--clean (both targets and modes; round CL, notes/online/ALPHA.md section 2, docs/port/HOSTDATA.md "Clean builds"):
the build for other people's PCs, with no disc bytes in it. gen_hostdata.py --clean and the .vutext chains emit zeros
for every byte run that came from the ELF (pointer words stay), OUT/discdata_recipe.o lists the runs (where each goes,
its retail address, its size; the BLAKE2b-256 of their bytes), and host/clean/ (compiled only by --clean:
discdata.c) copies them from the player's own SLUS_207.72 before any game constructor runs. Same layout and code as the
default build otherwise; tools/pc/clean_check.py proves the result holds no disc bytes.

--cc pinned (both modes; docs/port/O2.md): the Linux objects and link with llvm-mingw's clang (the Windows build's,
tools/pc/fetch_deps.sh) for i386-pc-linux-gnu, one LLVM release for both targets; default the system clang.
--opt 2: game, host/ and pc/ code at -O2 with the flags decompiled code needs (host_compile.OPT2), both targets;
--o0-units FILE keeps the game units it lists at -O0 (bisecting, or a written exception). --opt 2 builds with the
pinned compiler unless --cc system is given, and keeps the frame pointer in every function (-fno-omit-frame-pointer:
whole crash backtraces and thread dumps, for no measured cost) unless --no-frame-pointers is given. A full build
records these and --host-only refuses another choice. The default stays -O0.
"""
import argparse
import collections
import json
from bisect import bisect_right
import os
import re
import shutil
import subprocess
import sys
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

sys.path.insert(0, str(Path(__file__).absolute().parent))
from paths import DATA, FORK, HERE, WS, site_regex  # noqa: E402  (tools/pc/paths.py)
SSX3 = FORK
import gen_hostdata as gh  # noqa: E402
import host_compile as hc  # noqa: E402
import host_link as hl  # noqa: E402
import host_win32 as hw  # noqa: E402
import ptrtab  # noqa: E402  (round K12c: the executable's pointer table)
import retail_names as rn  # noqa: E402

DROPPED = set(hl.DROPPED) | {"seg/ctor_1218"}
HOST = SSX3 / "host"       # the host/ tree compiled: --host-dir (default the fork's working tree)
PC = SSX3 / "pc"           # the pc/ tree compiled: --pc-dir (default the fork's working tree)
EXE = "ssx3_host"          # the Linux executable's name in OUT (--target server: ssx3_server)
SERVER_DEFINES = []        # --target server: host/ and pc/ compiled with SSX3_DEDICATED (pc/net/race.cpp's defaults)
CLANG = ["clang"]          # the Linux compiler: --cc (host_compile.set_toolchain)
CC = ["clang", "-m32", "-malign-double", "-msse2", "-mfpmath=sse", "-ffp-contract=off", "-fno-pic", "-O0", "-g",
      "-std=gnu11", "-Wall", "-Wno-unused-function"]
LINK = ["clang", "-m32", "-fuse-ld=lld", "-no-pie", f"-Wl,--image-base={hw.IMAGE_BASE:#x}", "-Wl,--error-limit=0",
        "-Wl,--no-demangle"]
OPT = 0                    # --opt
CLEAN = False              # --clean: zeros and a recipe for the disc bytes; host/clean/ compiled (discdata.c)
ELF_SHA1 = "77114dfd1205eaccf1ccc18c5f9650097fa78bd8"     # the decomp's SLUS_207.72 (host/clean/discdata.c's too)


def set_toolchain(a, out: Path):
    """--cc, --opt, --o0-units and --frame-pointers: the compiler and flags here, in host_compile (game units) and
    host_win32. At -O2 the functions the link replaces or wraps are weakened in the IR (OUT/weak.txt;
    host_compile.weaken)."""
    global CLANG, CC, LINK, OPT
    weak = None
    if a.frame_pointers:
        hc.OPT2 = hc.OPT2 + hc.FRAME_POINTERS
    if a.opt:
        weak = out / "weak.txt"
        weak.write_text("".join(n + "\n" for n in sorted(inline_barriers())))
    hc.set_toolchain(a.cc, a.opt, a.o0_units, weak, a.cflag)
    CLANG, OPT = hc.CLANG, a.opt
    CC = CLANG + hc.opt_flags(CC[1:], a.opt)
    LINK = CLANG + LINK[1:]
    if a.opt:
        # win32: the IR is made unoptimised but ready for the optimiser (no optnone), then optimised at -O2
        hw.GAME_FLAGS = hc.opt_flags(hw.GAME_FLAGS, a.opt) + ["-Xclang", "-disable-llvm-passes"]
        hw.HOST_FLAGS = hc.opt_flags(hw.HOST_FLAGS, a.opt)


def inline_barriers() -> set:
    """-O2: the game functions no caller may inline: host/replaced_functions.txt's (host/ defines them) and the
    sound seam's (every call goes through its __wrap_ stub: seam_wraps)."""
    return set(replaced_names()) | {f[len("-Wl,--wrap="):] for f in seam_wraps()}


def toolchain_key(a) -> list:
    """What --host-only must find in the full build's state: the compiler, the level, the -O0 units and the frame
    pointers."""
    return [a.cc, a.opt, sorted(hc.O0_UNITS)] + ([a.cflag] if a.cflag else []) \
        + (["frame-pointers"] if a.frame_pointers else []) + (["clean"] if a.clean else [])


def ir_opt(unit: str = None) -> str:
    """The win32 IR step's level: -O2 in an -O2 build but for the --o0-units."""
    return "-O2" if OPT and (unit is None or unit not in hc.O0_UNITS) else "-O0"
LIBS = ["-lstdc++", "-lm"]


def run(cmd, **kw):
    return subprocess.run(cmd, capture_output=True, text=True, **kw)


def obj_name(src_rel: str) -> str:
    return src_rel.replace("/", "_") + ".o"


# ---- the game's own C runtime (online N0b) ----------------------------------------------------------------------
INC_RE = re.compile(r'INCLUDE_ASM\("[^"]+", (\w+)\);')


def runtime_manifest() -> dict:
    """host/game_runtime.txt -> {unit (src-relative, no suffix): [symbol]}: game functions of dropped units that the
    host still compiles from their C (game_runtime)."""
    man = HOST / "game_runtime.txt"
    want = collections.defaultdict(list)
    for ln in (man.read_text().splitlines() if man.exists() else []):
        if not ln.strip() or ln.lstrip().startswith("#"):
            continue
        f = ln.split(None, 2)
        if len(f) < 3:
            sys.exit(f"{man}: '{ln}': want SYMBOL UNIT REASON")
        if f[1] not in DROPPED:
            sys.exit(f"{man}: {f[1]} is not a dropped unit (its functions are compiled anyway)")
        want[f[1]].append(f[0])
    return want


def runtime_key() -> str:
    """The manifest's hash: a change needs a full build (--host-only refuses)."""
    man = HOST / "game_runtime.txt"
    return sha(man) if man.exists() else "absent"


def runtime_unit(text: str, unit: str, syms: list) -> str:
    """The C of a game runtime unit: UNIT's preamble (its lines before the first INCLUDE_ASM: includes and shared
    declarations) and each of SYMS' `#ifdef SKIP_ASM` blocks, verbatim, in the unit's order (a block may use what an
    earlier one declares)."""
    lines = text.split("\n")
    first = next(i for i, ln in enumerate(lines) if INC_RE.match(ln))
    res = [f"/* Generated by tools/pc/host_build.py from src/{unit} for host/game_runtime.txt: the unit's preamble",
           f" * and the C of {len(syms)} of its functions, verbatim. Host build only. */"] + lines[:first]
    found = set()
    for i, ln in enumerate(lines):
        m = INC_RE.match(ln)
        if not m or m.group(1) not in syms:
            continue
        if not lines[i + 1].strip().startswith("#ifdef SKIP_ASM"):
            sys.exit(f"src/{unit}: {m.group(1)} has no `#ifdef SKIP_ASM` block after its INCLUDE_ASM")
        depth, j = 0, i + 1
        while j < len(lines):
            s = lines[j].strip()
            if re.match(r"#\s*if(n?def)?\b", s):
                depth += 1
            elif re.match(r"#\s*endif\b", s):
                depth -= 1
                if depth == 0:
                    break
            j += 1
        res += [f"/* {m.group(1)}: src/{unit}:{i + 1} */"] + lines[i + 1:j + 1]
        found.add(m.group(1))
    miss = sorted(set(syms) - found)
    if miss:
        sys.exit(f"src/{unit}: no INCLUDE_ASM site for {', '.join(miss)} (host/game_runtime.txt)")
    return "\n".join(res) + "\n"


def game_runtime(tree: Path, objdir: Path, log) -> list:
    """Step 2b (online N0b, docs/online/DETERMINISM.md): host/game_runtime.txt's functions of the dropped units (the
    game's newlib: libm's expf / logf / tanf / fmodf / log, qsort, bsearch) from their own C, so the host runs the
    PS2's algorithms instead of the host C library's (glibc and the Windows CRT differ, and differ from the PS2).
    Each unit's functions go to TREE/src/hostrt/<unit>.c (runtime_unit), compiled as a game unit (host_compile's
    flags; the win32 build compiles it from the tree like every unit). -> its objects."""
    res = []
    for unit, syms in sorted(runtime_manifest().items()):
        src = next((tree / "src" / (unit + e) for e in (".c", ".cpp") if (tree / "src" / (unit + e)).exists()), None)
        if src is None:
            sys.exit(f"host/game_runtime.txt: no src/{unit}.c")
        rel = f"src/hostrt/{Path(unit).name}{src.suffix}"
        (tree / rel).parent.mkdir(parents=True, exist_ok=True)
        (tree / rel).write_text(runtime_unit(src.read_text(), str(src.relative_to(tree / "src")), syms))
        _, ok, errs = hc.compile_one(tree, objdir, rel)
        if not ok:
            sys.exit(f"{rel} (host/game_runtime.txt) does not compile: "
                     + " | ".join(f"{e[0]}:{e[1]}: {e[2]}" for e in errs[:4]))
        res.append(objdir / obj_name(rel))
    if res:
        log(f"game runtime: {sum(len(v) for v in runtime_manifest().values())} functions of "
            f"{len(res)} dropped units from their C (host/game_runtime.txt)")
    return res


# ---- drafts ----------------------------------------------------------------------------------------------------

def default_draft_dirs(extra=None, host: Path | None = None) -> list:
    """The draft directories, in lookup order: EXTRA (--draft-dir: an agent's fixed copies), then the host tree's
    drafts/ (HOST, or HOST_ROOT/drafts: the fork's host/drafts by default)."""
    return [Path(d).resolve() for d in (extra or [])] + [((host or HOST) / "drafts").resolve()]


def draft_path(sym: str, draft_dirs) -> Path | None:
    """SYM's draft: the first DRAFT_DIRS/<sym>.cpp (default_draft_dirs gives the order), or None."""
    for d in list(draft_dirs or default_draft_dirs()):
        if (d / f"{sym}.cpp").exists():
            return d / f"{sym}.cpp"
    return None


def drafts_key(draft_dirs) -> str:
    """A digest of every draft the lookup can find (names and texts, in DRAFT_DIRS order): --host-only refuses when it
    differs from the full build's (the drafts are spliced into the game objects there)."""
    import hashlib
    h = hashlib.sha1()
    for d in draft_dirs:
        for p in sorted(Path(d).glob("*.cpp")):
            h.update(f"{d}/{p.name}\0".encode() + p.read_bytes() + b"\0")
    return h.hexdigest()


def layer_sources() -> list:
    """The host/ and pc/ sources the build compiles -> [(tree-relative path, file)]: HOST but HOST/drafts (spliced
    into their units, never compiled alone), HOST/dlss (ssx3_dlss.exe, a program of its own: win32_dlss) and, but in a
    --clean build, HOST/clean (the disc data's filler), and PC (pc/README.md)."""
    skip = ("drafts", "dlss") + (() if CLEAN else ("clean",))
    res = [(Path("host") / p.relative_to(HOST), p) for p in sorted(HOST.rglob("*"))
           if p.suffix in (".c", ".cpp") and p.relative_to(HOST).parts[0] not in skip]
    if PC.is_dir():
        res += [(Path("pc") / p.relative_to(PC), p) for p in sorted(PC.rglob("*")) if p.suffix in (".c", ".cpp")]
    return res


def candidate(text: str) -> str:
    """A draft's C: its INCLUDE_ASM line, `//NN%` score markers and an `#ifdef SKIP_ASM` wrapper (with its last
    #endif) removed; other preprocessor blocks (a host fix's `#if EE_INLINE_ASM`) stay."""
    lines = text.splitlines()
    if any(re.match(r"\s*#\s*ifdef\s+SKIP_ASM\b", ln) for ln in lines):
        i = next(i for i, ln in enumerate(lines) if re.match(r"\s*#\s*ifdef\s+SKIP_ASM\b", ln))
        j = max((k for k, ln in enumerate(lines) if re.match(r"\s*#\s*endif\b", ln)), default=-1)
        lines = [ln for k, ln in enumerate(lines) if k not in (i, j)]
    lines = [ln for ln in lines if not re.match(r"\s*INCLUDE_ASM\(", ln)
             and not re.match(r"\s*//[ \t]*[0-9.]+[ \t]*%", ln)]
    return "\n".join(lines).strip() + "\n"


def splice(text: str, unit: str, cands: dict) -> tuple[str, dict]:
    """The unit with each draft at its INCLUDE_ASM site -> (text, sym -> (first line, last line) of the draft)."""
    spans = {}
    for sym, cand in cands.items():
        m = site_regex(unit, sym).search(text)
        if not m:
            raise ValueError(f"{sym}: no INCLUDE_ASM site in {unit}")
        new = m.group("inc") + "#ifdef SKIP_ASM\n" + cand + "#endif\n"
        text = text[:m.start("inc")] + new + text[m.end():]
    for sym, cand in cands.items():
        m = site_regex(unit, sym).search(text)
        first = text.count("\n", 0, m.start("inc")) + 3            # after the INCLUDE_ASM and #ifdef lines
        spans[sym] = (first, first + cand.count("\n") - 1)
    return text, spans


def no_c_referenced(objs, work: Path, noc: dict) -> set:
    und, _ = hl.link(objs, work, "noc", [])
    return {n for n in und if n in noc and noc[n] not in DROPPED}


def build_drafts(a, out: Path, tree: Path, objdir: Path, objs: list, noc: dict, done: set, log) -> tuple[list, dict]:
    """-> (objects, report rows): splices the referenced no-C functions' drafts into their units. `done` (updated)
    holds the functions already tried, so a failing draft is tried once."""
    ddir = out / "drafts"
    (ddir / "test").mkdir(parents=True, exist_ok=True)
    (ddir / "orig").mkdir(exist_ok=True)
    report = {}
    work = out / "work"
    work.mkdir(exist_ok=True)
    while True:
        want = no_c_referenced(objs, work, noc) - done
        if not want:
            break
        by_unit = collections.defaultdict(dict)
        for sym in sorted(want):
            p = draft_path(sym, a.draft_dir)
            if not p:
                report[sym] = ("no draft", noc[sym], "", [])
                continue
            by_unit[noc[sym]][sym] = (p, candidate(p.read_text()))
        done |= want
        srcs = {}
        for unit in by_unit:
            src = next((f"src/{unit}{e}" for e in (".cpp", ".c") if (tree / f"src/{unit}{e}").exists()), None)
            srcs[unit] = src
            orig = ddir / "orig" / obj_name(src)[:-2]
            if not orig.exists():
                shutil.copy(tree / src, orig)

        # each draft alone, in its unit
        def one(job):
            unit, sym = job
            src = srcs[unit]
            p, cand = by_unit[unit][sym]
            base = (ddir / "orig" / obj_name(src)[:-2]).read_text()
            text, spans = splice(base, unit, {sym: cand})
            test_src = str(Path(src).with_name(f"{Path(src).stem}.hostdraft_{sym}{Path(src).suffix}"))
            (tree / test_src).write_text(text)
            _, ok, errs = hc.compile_one(tree, ddir / "test", test_src)
            (tree / test_src).unlink()
            lo, hi = spans[sym]
            mine = [e for e in errs if e[0] == test_src and lo <= int(e[1]) <= hi]
            return sym, unit, p, ok, errs, mine
        jobs = [(u, s) for u in by_unit for s in by_unit[u]]
        with ThreadPoolExecutor(a.jobs) as ex:
            for sym, unit, p, ok, errs, mine in ex.map(one, jobs):
                src_label = "host/drafts" if p.parent == (HOST / "drafts").resolve() else \
                    str(p.parent.relative_to(WS)) if p.parent.is_relative_to(WS) else str(p.parent)
                report[sym] = ("ok" if ok else "fails", unit, src_label,
                               [f"{l}: {m}" for _, l, m in (mine or errs)][:6])

        # then every working draft of a unit together, replacing the unit's object
        for unit, d in sorted(by_unit.items()):
            src = srcs[unit]
            base = (tree / src).read_text()   # may already hold an earlier round's drafts
            good = {s: c for s, (p, c) in d.items() if report[s][0] == "ok"}
            if not good:
                continue
            text, _ = splice(base, unit, good)
            (tree / src).write_text(text)
            _, ok, errs = hc.compile_one(tree, objdir, src)
            if not ok:
                log(f"  {unit}: the drafts compile alone but not together; keeping the unit without them: "
                    f"{errs[:2]}")
                (tree / src).write_text(base)
                hc.compile_one(tree, objdir, src)
                for s in good:
                    report[s] = ("fails together", unit, report[s][2], [f"{l}: {m}" for _, l, m in errs][:4])
            o = objdir / obj_name(src)
            if o not in objs and o.exists():
                objs.append(o)
    return objs, report


# ---- stale names: drafts written before a function or global got its name -------------------------------------------

def stale_names(out: Path, objs: list, plat: list, rt, known: set, log) -> list:
    """A draft older than a name still says func_XXXXXXXX / D_XXXXXXXX[_suffix]; tools/gen/allc.py resolves those by
    address with PROVIDE. Here: a function, or a data label's start, is renamed in the referencing objects
    (objcopy --redefine-sym) to the name the host has at that address; a name inside a data label becomes
    `PROVIDE(name = label + offset)` in OUT/aliases.ld, and OUT/aliasrefs.o references the label so gen_hostdata
    emits it. -> the extra link inputs (aliases.ld, aliasrefs.o), or []."""
    # host/ objects that replace game functions collide with them until replace_game weakens the game's copies,
    # and a link with duplicates reports no undefined names: leave those objects out of this probe
    repl = set(replaced_names())
    plat = [p for p in plat if not (repl & global_syms([p])[0])]
    defs, refs, _ = hl.nm_scan(objs + plat)
    und, _ = hl.link(objs + plat, out / "work", "stale", [])
    c = hl.Ctx()
    c.defs = defs
    c.rev = hl.reverse_index(c)
    names_at = collections.defaultdict(list)
    for n, ad in rt.addr_of.items():
        names_at[ad].append(n)
    starts = sorted((o.addr, o.name) for o in rt.objs.values())
    renames = collections.defaultdict(dict)       # object -> {old: new}
    provide, labels, rows = [], set(), []
    for n in und:
        m = re.fullmatch(r"(func|D)_([0-9A-F]{8})(\w*)", n)
        if not m or rt.resolve(n) or n in rt.addr_of or n in known:   # known: INCLUDE_ASM names
            continue
        ad = int(m.group(2), 16)
        new = None
        if m.group(1) == "func":
            cands = [x for x in names_at.get(ad, []) if x != n]
            host = [x for x in cands if x in defs] + [z for z in map(lambda x: hl.clang_name_for(c, x), cands) if z]
            new = (host or cands or [None])[0]
        else:
            i = bisect_right([s[0] for s in starts], ad) - 1
            if i >= 0 and ad < starts[i][0] + rt.objs[starts[i][1]].size:
                lab, off = starts[i][1], ad - starts[i][0]
                if off == 0:
                    new = lab
                else:
                    provide.append(f"PROVIDE({n} = {lab} + {off:#x});\n")
                    labels.add(lab)
                    rows.append(f"{n} -> {lab}+{off:#x}")
                    continue
        if not new:
            rows.append(f"{n} -> ? (no name at {ad:#010x})")
            continue
        rows.append(f"{n} -> {new}")
        for o in refs.get(n, ()):
            renames[o][n] = new
    byname = {o.name: o for o in objs + plat}
    rf = out / "renames.json"       # every rename so far (the loop calls this again), for overlay()'s recompiles
    allren = json.loads(rf.read_text()) if rf.exists() else {}
    for mp in renames.values():
        allren.update(mp)
    rf.write_text(json.dumps(allren, sort_keys=True))
    for oname, mp in renames.items():
        cmd = ["objcopy"] + [x for k, v in sorted(mp.items()) for x in ("--redefine-sym", f"{k}={v}")]
        r = run(cmd + [str(byname[oname])])
        if r.returncode:
            sys.exit(f"objcopy {oname}: {r.stderr[-400:]}")
    (out / "stale_names.txt").write_text("".join(x + "\n" for x in rows))
    extra = []
    if provide:
        (out / "aliases.ld").write_text("".join(provide))
        (out / "aliasrefs.s").write_text(".section .rodata\n" + "".join(f".long {x}\n" for x in sorted(labels)))
        run(CLANG + ["-m32", "-c", str(out / "aliasrefs.s"), "-o", str(out / "aliasrefs.o")], check=True)
        extra = [out / "aliases.ld", out / "aliasrefs.o"]
    if rows:
        log(f"stale names: {len(rows)} (stale_names.txt): {sum(len(v) for v in renames.values())} renamed in "
            f"{len(renames)} objects, {len(provide)} PROVIDE aliases")
    return extra


# ---- patch overlay: proposed src/ / include/ fixes, applied to the snapshot ------------------------------------

def patch_files(patch: Path) -> list:
    return re.findall(r"^\+\+\+ b/(\S+)", patch.read_text(), re.M)


def sha(p: Path) -> str:
    import hashlib
    return hashlib.sha1(p.read_bytes()).hexdigest()


def unit_deps(out: Path, tree: Path, units: list) -> dict:
    """unit -> the headers it includes (clang -MM with the host flags, on the tree as patched now)."""

    def one(u):
        lang = ["-x", "c++", "-std=gnu++98"] if u.endswith(".cpp") else ["-x", "c", "-std=gnu89"]
        flags = [f for f in hc.FLAGS if f != "-c"]
        r = run(CLANG + flags + lang + ["-MM", f"-I{Path(u).parent}", u], cwd=tree)
        return u, sorted(set(x for x in r.stdout.replace("\\\n", " ").split()[2:] if x.startswith("include/")))
    with ThreadPoolExecutor(24) as ex:
        return dict(ex.map(one, units))


def o2_gate(objdir: Path, log):
    """--opt 2: refuses the build while a game object's compile reported a same-module ABI mismatch
    (host_compile.abi_mismatches: two declarations of one function; docs/port/O2.md). Read after the --patch-dir
    overlay, from the units' .err files, so a patch that fixes one clears it."""
    hits = [ln for e in sorted(objdir.glob("*.err")) for ln in e.read_text(errors="replace").splitlines()
            if hc.ABI_MARK in ln]
    for ln in hits:
        log(f"  {ln}")
    if hits:
        sys.exit(f"-O2: {len(hits)} same-module ABI mismatches (docs/port/O2.md): fix them at the source")


def overlay(a, out: Path, tree: Path, objdir: Path, objs: list, st: dict, log) -> bool:
    """Applies --patch-dir's *.patch (sorted) to the snapshot in OUT/hc/tree and recompiles the units they change
    (with the drafts already spliced into the tree, and the stale-name renames redone). A file patched in an earlier
    run is restored from OUT/hc/pristine first, so dropping a patch undoes it. st['tree_hash'] records what each
    such file held when its units were last compiled. -> True when a game object changed."""
    pristine = out / "hc/pristine"
    pristine.mkdir(exist_ok=True)
    created_f = out / "hc/pristine_created.json"           # files a patch creates: restoring deletes them
    created = set(json.loads(created_f.read_text())) if created_f.exists() else set()
    before = {str(p.relative_to(pristine)) for p in pristine.rglob("*") if p.is_file()}
    for rel in before:
        shutil.copy(pristine / rel, tree / rel)
    for rel in created:
        (tree / rel).unlink(missing_ok=True)
    patches = sorted(a.patch_dir.glob("*.patch")) if a.patch_dir else []
    for pt in patches:
        for rel in patch_files(pt):
            if not (pristine / rel).exists() and rel not in created:
                if (tree / rel).exists():
                    (pristine / rel).parent.mkdir(parents=True, exist_ok=True)
                    shutil.copy(tree / rel, pristine / rel)
                else:
                    created.add(rel)
        created_f.write_text(json.dumps(sorted(created)))
        r = run(["patch", "-p1", "-d", str(tree), "--forward", "--batch", "--no-backup-if-mismatch", "-i", str(pt)])
        if r.returncode:
            sys.exit(f"patch {pt.name} does not apply: {(r.stdout + r.stderr)[-600:]}")
    files = {str(p.relative_to(pristine)) for p in pristine.rglob("*") if p.is_file()} | created
    th = st.setdefault("tree_hash", {})

    def h(path: Path) -> str:
        return sha(path) if path.exists() else "absent"
    changed = [f for f in sorted(files) if h(tree / f) != th.get(f, h(pristine / f))]
    if patches:
        log(f"patches: {len(patches)} ({', '.join(p.name for p in patches)}), {len(files)} files")
    if not changed:
        return False
    units = sorted(str(p.relative_to(tree)) for p in (tree / "src").rglob("*") if p.suffix in (".c", ".cpp"))
    redo = {f for f in changed if f.startswith("src/")}
    hdrs = {f for f in changed if f.startswith("include/")}
    if hdrs:
        deps = unit_deps(out, tree, units)
        redo |= {u for u in units if hdrs & set(deps.get(u, []))}
    drop = {obj_name(f"src/{u}{e}") for u in DROPPED for e in (".c", ".cpp")}
    redo = sorted(u for u in redo if obj_name(u) not in drop)
    ren = json.loads((out / "renames.json").read_text()) if (out / "renames.json").exists() else {}

    def one(u):
        _, ok, errs = hc.compile_one(tree, objdir, u)
        o = objdir / obj_name(u)
        if ok:
            und = set(run(["nm", "-u", str(o)]).stdout.split()) & set(ren)
            if und:
                run(["objcopy"] + [x for k in sorted(und) for x in ("--redefine-sym", f"{k}={ren[k]}")] + [str(o)])
        return u, ok, errs
    with ThreadPoolExecutor(a.jobs) as ex:
        res = list(ex.map(one, redo))
    bad = [(u, e) for u, ok, e in res if not ok]
    for u, e in bad:
        log(f"  {u}: FAILED to compile with the patches: " + " | ".join(f"{f}:{l}: {m}" for f, l, m in e[:3]))
    if bad:
        sys.exit("patch overlay: units fail to compile")
    for f in changed:
        th[f] = h(tree / f)
    log(f"patches: recompiled {len(redo)} units ({len(changed)} files changed)")
    return True


# ---- data: .vutext -------------------------------------------------------------------------------------------------

def vutext_object(out: Path, needed: set, rev: str, elf: Path, log, recipe=None) -> Path | None:
    """The VU microcode chains the host references, as bytes from the retail ELF (sized to the next known .vutext
    name or the section's end), in .data (the PS2 loads them in its one RWE segment). recipe (a list: --clean): each
    chain is `.zero N` instead, appended as [name, 0, retail address, size] when its bytes are not all zero."""
    secs = hl.elf_sections(elf)
    lo, size = secs[".vutext"]
    names = {}
    for f in ("undefined_syms_auto.txt", "undefined_syms.txt", "symbol_addrs.txt"):
        for m in re.finditer(r"^\s*([A-Za-z_$.][\w$.]*)\s*=\s*(0x[0-9A-Fa-f]+)", hl.rev_text(rev, f"config/{f}"), re.M):
            v = int(m.group(2), 16)
            if lo <= v < lo + size:
                names.setdefault(m.group(1), v)
    want = sorted((names[n], n) for n in needed if n in names)
    if not want:
        return None
    addrs = sorted(set(names.values())) + [lo + size]
    b = elf.read_bytes()
    off, seg_vaddr = next((o, a) for o, a, s in elf_progs(b) if a <= lo < a + s)   # the segment holding .vutext
    lines = ["# The user's own VU microcode chains (.vutext), from the retail ELF. Game data: never commit.\n",
             ".data\n"]
    if recipe is not None:
        lines[0] = "# The VU microcode chains' places (.vutext), zeroed: host/clean/discdata.c fills them at start.\n"
    for a, n in want:
        end = next(x for x in addrs if x > a)
        data = b[off + a - seg_vaddr: off + end - seg_vaddr]
        lines.append(f".p2align 4\n.zero {a % 16}\n.globl {n}\n.type {n}, @object\n.size {n}, {len(data)}\n{n}:\n")
        if recipe is not None:
            lines.append(f".zero {len(data)}\n")
            if any(data):
                recipe.append([n, 0, a, len(data)])
            continue
        for i in range(0, len(data), 16):
            lines.append(".byte " + ",".join(str(x) for x in data[i:i + 16]) + "\n")
    s = out / "vutext.s"
    s.write_text("".join(lines))
    o = out / "vutext.o"
    r = run(CLANG + ["-m32", "-c", str(s), "-o", str(o)])
    if r.returncode:
        sys.exit(r.stderr[-800:])
    log(f"vutext.o: {len(want)} chains, {sum(next(x for x in addrs if x > a) - a for a, _ in want):,} bytes: "
        + ", ".join(n for _, n in want))
    return o


def recipe_object(out: Path, recipe: list, rodata: str, elf: Path, log) -> Path:
    """--clean: OUT/discdata_recipe.s / .o, what host/clean/discdata.c reads: HostDiscRecipe (one record per zeroed
    run: `.long LABEL+OFF` (its link address), its retail address, its size), HostDiscRecipeCount, HostDiscRecipeBytes,
    HostDiscRecipeHash (BLAKE2b-256 of the runs' retail bytes in record order, taken through the ELF's program headers
    as discdata.c takes them) and HostDiscRodata (hostdata's read-only labels: [first, last + size), from RODATA:
    gen_hostdata's rodata_range.txt). Addresses, sizes and a hash only: no disc bytes."""
    import hashlib
    b = elf.read_bytes()
    progs = list(elf_progs(b))
    h = hashlib.blake2b(digest_size=32)
    lines = ["# Generated by tools/pc/host_build.py --clean: where host/clean/discdata.c copies the clean build's",
             "# zeroed runs from at start (link and retail addresses, sizes; their BLAKE2b-256). No disc bytes.",
             '.section .note.GNU-stack,"",@progbits', ".section .rodata", ".p2align 2", ".globl HostDiscRecipe",
             "HostDiscRecipe:"]
    total = 0
    for name, off, va, size in recipe:
        seg = next(((o, a, s) for o, a, s in progs if a <= va and va + size <= a + s), None)
        if seg is None:
            sys.exit(f"--clean: the run {name}+{off} ({va:#x}, {size} B) lies outside the ELF's PT_LOAD segments")
        h.update(b[seg[0] + va - seg[1]: seg[0] + va - seg[1] + size])
        total += size
        lines += [f".long {gh.q(name)}" + (f"+{off:#x}" if off else ""), f".long {va:#010x}", f".long {size}"]
    first, last, size = (rodata.split("\t") + ["", "", "0"])[:3] if rodata.strip() else ("", "", "0")
    lines += [".globl HostDiscRecipeCount", "HostDiscRecipeCount:", f".long {len(recipe)}",
              ".globl HostDiscRecipeBytes", "HostDiscRecipeBytes:", f".long {total}", ".globl HostDiscRecipeHash",
              "HostDiscRecipeHash:",
              ".byte " + ",".join(f"0x{x:02x}" for x in h.digest()), ".globl HostDiscRodata", "HostDiscRodata:",
              f".long {gh.q(first)}" if first else ".long 0",
              f".long {gh.q(last)}+{int(size.strip())}" if last else ".long 0"]
    s = out / "discdata_recipe.s"
    s.write_text("\n".join(lines) + "\n")
    o = s.with_suffix(".o")
    r = run(CLANG + ["-m32", "-c", str(s), "-o", str(o)])
    if r.returncode:
        sys.exit(f"--clean: discdata_recipe.s: {r.stderr[-800:]}")
    with open(out / "discdata_recipe.tsv", "w") as f:
        f.write("index\tlabel\toffset\tretail\tsize\n")
        for i, (name, off, va, size) in enumerate(recipe):
            f.write(f"{i}\t{name}\t{off}\t0x{va:08X}\t{size}\n")
    log(f"--clean: discdata_recipe.o: {len(recipe)} runs, {total:,} bytes to fill from the player's disc at start")
    return o


def elf_progs(b: bytes):
    import struct
    phoff, = struct.unpack_from("<I", b, 0x1C)
    phentsize, phnum = struct.unpack_from("<HH", b, 0x2A)
    for i in range(phnum):
        typ, off, vaddr, _, filesz, _, _, _ = struct.unpack_from("<IIIIIIII", b, phoff + i * phentsize)
        if typ == 1:
            yield off, vaddr, filesz


# ---- host/ ---------------------------------------------------------------------------------------------------------

# Round C2: the build's name in its logs (host/plat/hostlog.c's "[build]" line and the crash report), compiled into
# host/ as SSX3_BUILD_REV; set by main. Round VS: it is the build's id, tools/pc/VERSION's version with the fork commit
# (build_id: 0.2.0-alpha.dev+<fork8>[.local]; a release's from tools/pc/release.sh, --build-id 0.2.0-alpha+<fork8>),
# the online hub's and the race server's check; host/ shows it on screen (hostlog.h HostBuildLabel). BUILD_COMMIT is
# the fork commit alone (build_commit), SSX3_BUILD_COMMIT: the input records' 16-byte field.
BUILD_REV = "unknown"
BUILD_COMMIT = "unknown"
# --service: a release's online hub (host/plat/settings.c's SSX3_RELEASE_SERVICE); "" for every other build.
SERVICE = ""
# Round DF: --build-id (a release's id) or --clean (the testers' exe) makes a release build (SSX3_RELEASE_BUILD:
# host/plat/wincrash.c leaves its development aids out)
RELEASE = False
# Round VS: the version file (MAJOR.MINOR.PATCH-TAG on its first line that is not a # comment) and an id's form
VERSION_FILE = HERE / "VERSION"
VERSION_RE = re.compile(r"(0|[1-9][0-9]*)\.(0|[1-9][0-9]*)\.(0|[1-9][0-9]*)(-[a-z]+)?")
BUILD_ID_RE = re.compile(r"[A-Za-z0-9][A-Za-z0-9.+-]{0,47}")


def read_version(path: Path = VERSION_FILE) -> str:
    """Round VS: tools/pc/VERSION's version, e.g. 0.2.0-alpha (exits when the file has none in SemVer's form)."""
    lines = [ln.strip() for ln in path.read_text().splitlines() if ln.strip() and not ln.lstrip().startswith("#")]
    if not lines or not VERSION_RE.fullmatch(lines[0]):
        sys.exit(f"{path}: no version line MAJOR.MINOR.PATCH[-TAG] (e.g. 0.2.0-alpha)")
    return lines[0]


def build_commit(rev: str) -> str:
    """The fork commit of REV (8 hex digits, as play.sh names the .exe), plus "+local" when the host/ or pc/ compiled,
    or tools/pc/VERSION, are not that commit's (the fork's working tree with changes or new files, or another
    --host-dir / --pc-dir)."""
    short = run(["git", "rev-parse", "--short=8", rev], cwd=SSX3).stdout.strip() or "unknown"
    own = HOST == (SSX3 / "host").resolve() and PC == (SSX3 / "pc").resolve()
    paths = ["host", "pc", str(VERSION_FILE.relative_to(SSX3))]
    changed = run(["git", "diff", "--quiet", rev, "--"] + paths, cwd=SSX3).returncode != 0
    new = run(["git", "ls-files", "--others", "--exclude-standard", "--"] + paths, cwd=SSX3).stdout.strip()
    return short if own and not changed and not new else short + "+local"


def build_id(commit: str) -> str:
    """Round VS: a development build's id: the version, "dev" and the commit, as SemVer (the prerelease tag gains
    ".dev", the commit is build metadata and "+local" becomes ".local"): 0.2.0-alpha.dev+2fd4882f.local."""
    version = read_version()
    dev = version + (".dev" if "-" in version else "-dev")
    return f"{dev}+{commit.replace('+', '.')}"


def rev_define() -> list:
    """The -D flags that name the build in host/ (BUILD_REV, BUILD_COMMIT) and, for a release, its online hub
    (SERVICE) and that it is one (RELEASE, round DF); and the port's name (host_win32.PRODUCT: the window's title)."""
    return [f'-DSSX3_BUILD_REV="{BUILD_REV}"', f'-DSSX3_BUILD_COMMIT="{BUILD_COMMIT}"'] \
        + ([f'-DSSX3_RELEASE_SERVICE="{SERVICE}"'] if SERVICE else []) \
        + (["-DSSX3_RELEASE_BUILD=1"] if RELEASE else []) + [f'-DSSX3_PRODUCT="{hw.PRODUCT}"']


def compile_host(out: Path, tree: Path, log) -> tuple[list, list]:
    """Compiles the fork's host/ (working tree; not host/drafts) and pc/ into OUT/host -> (platform / runtime / pc/
    objects, stub objects)."""
    hostobj = out / "host"
    if hostobj.exists():
        shutil.rmtree(hostobj)
    hostobj.mkdir()
    srcs = layer_sources()

    def one(item):
        rel, src = item                                 # object names as for the fork's host/ and pc/
        o = hostobj / obj_name(str(rel))
        cc = CC if src.suffix == ".c" else [f for f in CC if f != "-std=gnu11"] + ["-x", "c++", "-std=gnu++98"]
        cmd = cc + hw.MPEG2_FLAGS + hw.MONO_FLAGS + rev_define() + SERVER_DEFINES \
            + ["-c", f"-I{tree / 'include'}", f"-I{src.parent}", str(src), "-o", str(o)]
        # C++ meets the game's classes: its small return values widened as the game's (win32_host likewise)
        if hc.WIDEN and src.suffix != ".c":
            return rel, o, hc.widened(cmd, o)
        r = run(cmd)
        if r.returncode == 0 and src.suffix != ".c":
            rn.rename_object(o)
        return rel, o, r
    plat, stubs, failed = [], [], 0
    with ThreadPoolExecutor(16) as ex:
        for rel, o, r in ex.map(one, srcs):
            if r.returncode or r.stderr.strip():
                log(f"{rel}: " + ("FAILED " if r.returncode else "warnings ") + r.stderr.strip()[:600])
            if r.returncode:
                failed += 1
            else:
                (stubs if rel.parts[:2] == ("host", "stubs") else plat).append(o)
    npc = sum(1 for rel, _ in srcs if rel.parts[0] == "pc")
    log(f"host/: {len(plat) - npc} platform / runtime objects, {len(stubs)} stub objects, pc/: {npc} objects"
        + (f", {failed} FAILED" if failed else ""))
    return plat + mpeg2_objects(out, "linux", log) + crypto_objects(out, "linux", log), stubs


# libmpeg2's config.h for the host build (its configure is not run): portable C only, no CPU detection or assembly.
MPEG2_CONFIG = """/* libmpeg2 0.5.1 for the SSX 3 host build (tools/pc/host_build.py): portable C, \
no accel, no detection. */
#define HAVE_BUILTIN_EXPECT 1
#define HAVE_INTTYPES_H 1
#define HAVE_STDINT_H 1
#define HAVE_STDLIB_H 1
#define HAVE_STRING_H 1
#define ATTRIBUTE_ALIGNED_MAX 64
"""
MPEG2_PREFIX = "libmpeg2_"


def mpeg2_objects(out: Path, target: str, log) -> list:
    """libmpeg2 (host_win32.MPEG2, tools/pc/fetch_deps.sh) for TARGET ("linux" / "win32") into OUT/mpeg2/TARGET at
    -O2 -> its objects (linked as platform objects); reused while they are there (the source is pinned). [] without the
    source: plat/movie then builds as the null movie."""
    if not hw.MPEG2_FLAGS:
        log("note: refs/toolchains/libmpeg2 missing (tools/pc/fetch_deps.sh): movies build as the null movie")
        return []
    d = out / "mpeg2" / target
    d.mkdir(parents=True, exist_ok=True)
    cfg = d / "config.h"
    if not cfg.exists() or cfg.read_text() != MPEG2_CONFIG:
        cfg.write_text(MPEG2_CONFIG)
        for o in d.glob("*.o"):
            o.unlink()
    if target == "win32":
        cc = [hw.CC, "-msse2", "-mfpmath=sse", "-fno-auto-import", "-mno-ms-bitfields"]
    else:
        cc = CLANG + ["-m32", "-malign-double", "-msse2", "-mfpmath=sse", "-fno-pic"]
    cc += ["-O2", "-std=gnu99", "-w", f"-I{d}", f"-I{hw.MPEG2 / 'include'}", f"-I{hw.MPEG2 / 'libmpeg2'}"]

    def one(name):
        o = d / f"{MPEG2_PREFIX}{name}.o"
        if o.exists():
            return o, None
        r = run(cc + ["-c", str(hw.MPEG2 / "libmpeg2" / f"{name}.c"), "-o", str(o)])
        return o, (r.stderr.strip()[:400] if r.returncode else None)
    with ThreadPoolExecutor(8) as ex:
        res = list(ex.map(one, hw.MPEG2_SRCS))
    bad = [f"{o.name}: {e}" for o, e in res if e]
    if bad:
        sys.exit(f"libmpeg2 ({target}) does not compile: " + " | ".join(bad))
    return [o for o, _ in res]


CRYPTO_PREFIX = "monocypher_"


def crypto_objects(out: Path, target: str, log) -> list:
    """Monocypher (host_win32.MONO, tools/pc/fetch_deps.sh; online round N3A, docs/online/TOKENS.md) for TARGET
    ("linux" / "win32") into OUT/crypto/TARGET at -O2 -> its object (linked as a platform object; never game code:
    the determinism audit's "crypto" origin). [] without the source: the online session has no secure mode."""
    if not hw.MONO_FLAGS:
        log("note: refs/toolchains/monocypher missing (tools/pc/fetch_deps.sh): online play has no secure mode")
        return []
    d = out / "crypto" / target
    d.mkdir(parents=True, exist_ok=True)
    o = d / f"{CRYPTO_PREFIX}monocypher.o"
    if o.exists():
        return [o]
    if target == "win32":
        cc = [hw.CC, "-msse2", "-mfpmath=sse", "-fno-auto-import", "-mno-ms-bitfields"]
    else:
        cc = CLANG + ["-m32", "-malign-double", "-msse2", "-mfpmath=sse", "-fno-pic"]
    r = run(cc + ["-O2", "-std=gnu99", "-w", "-c", str(hw.MONO / "src/monocypher.c"), "-o", str(o)])
    if r.returncode:
        sys.exit(f"Monocypher ({target}) does not compile: {r.stderr.strip()[:400]}")
    return [o]


def global_syms(objs) -> tuple[set, set]:
    """-> (defined globals, undefined names) over the objects."""
    defs, refs, _ = hl.nm_scan(objs)
    return set(defs), set(refs)


def hostdata_key(out: Path, objs, plat, game_defs: set, game_refs: set) -> dict:
    """What gen_hostdata reads from host/: the names the host objects leave undefined that no game or host object or
    host library defines (hostdata or a stub supplies them), and the host definitions of names hostdata.s defines or
    points to. Equal keys give the same hostdata. (A host definition of a function only the game code calls does not
    change it: gen_hostdata emits data labels, and a pointer word to such a function keeps its text.)"""
    pdefs, prefs = global_syms(plat)
    hd = out / "hostdata/hostdata.s"
    hd_names = set(re.findall(r"[A-Za-z_.$][\w.$]*", hd.read_text())) if hd.exists() else set()
    return {"undefined": sorted(prefs - pdefs - game_defs - lib_exports()),
            "defines": sorted(pdefs & hd_names)}


def gen_data(a, out: Path, tree: Path, objs, plat, alias_extra, log) -> list:
    """5. gen_hostdata over the game and host objects, plus the .vutext chains -> the extra link objects."""
    data_objs = out / "data_objs"
    if data_objs.exists():
        shutil.rmtree(data_objs)
    data_objs.mkdir()
    for o in objs + plat + [x for x in alias_extra if x.suffix == ".o"]:
        (data_objs / o.name).symlink_to(o)
    r = run([sys.executable, str(HERE / "gen_hostdata.py"), "--objs", str(data_objs), "--out",
             str(out / "hostdata"), "--tree", str(tree), "--elf", str(a.elf), "--cc", a.cc]
            + (["--clean"] if CLEAN else []))
    log("gen_hostdata: " + (r.stdout.strip().splitlines()[0] if r.stdout.strip() else r.stderr[-600:]))
    if r.returncode:
        sys.exit("gen_hostdata failed")
    extra = [out / "hostdata/hostdata.o"] + alias_extra
    und, _ = hl.link(objs + plat + extra, out / "work", "pre_vutext", [])
    recipe = None
    if CLEAN:
        recipe = []
        for ln in (out / "hostdata/recipe.tsv").read_text().splitlines()[1:]:
            f = ln.split("\t")
            recipe.append([f[0], int(f[1]), int(f[2], 16), int(f[3])])
    vt = vutext_object(out, set(und), a.rev, a.elf, log, recipe)
    if vt:
        extra.append(vt)
    if CLEAN:
        extra.append(recipe_object(out, recipe, (out / "hostdata/rodata_range.txt").read_text(), a.elf, log))
    return extra


def data_marks(out: Path, target: str) -> list:
    """The game-data markers (online rollback: host/plat/rollset.c PlatGameDataRanges, docs/online/ROLLBACK.md): four
    objects of 4 bytes in .data and 4 in .bss each, GameMarkA..D, linked around the game units (A, B) and around
    hostdata, the ELF's data (C, D). The linkers keep input sections in command-line order (lld, both targets), so the
    game's own .data / .bss lie in [A, B) and [C, D) and no map is needed at run time."""
    d = out / ("win" if target == "win32" else "marks")
    d.mkdir(parents=True, exist_ok=True)
    res = []
    for x in "ABCD":
        text = (f".data\n.globl GameMark{x}_data\nGameMark{x}_data:\n.long 0\n"
                f".section .bss,\"aw\",@nobits\n.globl GameMark{x}_bss\nGameMark{x}_bss:\n.zero 4\n")
        src = d / f"gamemark{x}.s"
        if target == "win32":
            src.write_text(hw.coff_asm(text))
            cmd = [hw.CC, "-c", str(src), "-o", str(src.with_suffix(".o"))]
        else:
            src.write_text(text + ".section .note.GNU-stack,\"\",@progbits\n")
            cmd = CLANG + ["-m32", "-c", str(src), "-o", str(src.with_suffix(".o"))]
        r = run(cmd)
        if r.returncode:
            sys.exit(f"data marks: {src.name}: {r.stderr.strip()[:400]}")
        res.append(src.with_suffix(".o"))
    return res


def with_marks(out: Path, target: str, game: list, mid: list, data: list) -> list:
    """The link's inputs: the game units and the data objects (hostdata first) bracketed by data_marks."""
    m = data_marks(out, target)
    if not data or not data[0].name.startswith("hostdata"):
        sys.exit(f"data marks: hostdata is not the first data object ({data[:1]})")
    return [m[0]] + game + [m[1]] + mid + [m[2], data[0], m[3]] + data[1:]


def seam_wraps() -> list:
    """The linker's --wrap flags of the sound seam (online rollback, docs/online/ROLLBACK.md section 6): every
    function of pc/net/sndseam_table.inc (tools/pc/sndseam_gen.py) is called through its __wrap_ stub in
    pc/net/sndseam_wrap.c, which goes straight to the function (__real_) unless rollback turned the seam on. Both
    targets' LLD accept it."""
    table = PC / "net/sndseam_table.inc"
    if not table.exists():
        return []
    return [f"-Wl,--wrap={m.group(1)}" for m in re.finditer(r"^SEAM\(\d+, (\S+),", table.read_text(), re.M)]


def link_exe(out: Path, inputs: list, cats: dict, log) -> bool:
    """7. The real link -> True when it succeeded. Undefined names go to OUT/undefined.tsv by the probe's category."""
    exe = out / EXE
    if exe.exists():
        exe.unlink()
    r = run(LINK + seam_wraps() + [str(o) for o in inputs] + LIBS + ["-o", str(exe)])
    (out / "link.log").write_text(r.stderr)
    und = sorted(set(re.findall(r"undefined symbol: (\S+)", r.stderr)))
    dup = sorted(set(re.findall(r"duplicate symbol: (\S+)", r.stderr)))
    with open(out / "undefined.tsv", "w") as f:
        f.write("cat\tgroup\tsymbol\n")
        for n in und:
            c, g = cats.get(n, ("?", "not in the probe"))
            f.write(f"{c}\t{g}\t{n}\n")
    if r.returncode:
        by = collections.Counter(cats.get(n, ("?",))[0] for n in und)
        log(f"link FAILED: {len(und)} undefined, {len(dup)} duplicate: "
            + ", ".join(f"({k}) {n}" for k, n in sorted(by.items())) + " (undefined.tsv, link.log)")
        for k in sorted(by):
            g = collections.Counter(cats.get(n, ("?", "?"))[1] for n in und if cats.get(n, ("?",))[0] == k)
            log(f"  ({k}) " + "; ".join(f"{n} {grp}" for grp, n in g.most_common(8)))
        if dup:
            log("  duplicate: " + ", ".join(dup[:12]))
        other = [x for x in r.stderr.splitlines() if "error:" in x and "undefined symbol" not in x
                 and "duplicate symbol" not in x]
        if other:
            log("  other link errors: " + " | ".join(other[:5]))
        return False
    if not ptrtab.fill(exe, log=log):           # round K12c: the pointer table a snapshot join checks words with
        log("link FAILED: the pointer table (tools/pc/ptrtab.py)")
        return False
    log(f"link OK: {exe} ({exe.stat().st_size:,} bytes)")
    return True


def run_exe(out: Path, log):
    exe = out / EXE
    r = subprocess.run(["timeout", "10", str(exe)], capture_output=True, cwd=out)
    (out / "run.log").write_bytes(b"stdout:\n" + r.stdout + b"\nstderr:\n" + r.stderr)
    first = (r.stderr or r.stdout).decode(errors="replace").strip().splitlines()[:5]
    log(f"run: exit {r.returncode}" + (f" (signal {-r.returncode})" if r.returncode < 0 else "")
        + "; first output: " + (" | ".join(first) if first else "(none)"))


_LIBEXP = None


def lib_exports() -> set:
    """The names the host libraries (libc, libm, libstdc++, libgcc_s) export."""
    global _LIBEXP
    if _LIBEXP is None:
        _LIBEXP = set()
        for lib in ("libc.so.6", "libm.so.6", "libstdc++.so.6", "libgcc_s.so.1"):
            p = Path("/usr/lib32") / lib
            if p.exists():
                _LIBEXP |= {ln.split()[-1].split("@")[0] for ln in run(["nm", "-D", "--defined-only", str(p)])
                            .stdout.splitlines() if ln.split()[1:2] and ln.split()[1] in "TWDBRiVv"}
    return _LIBEXP


# Host definitions meant to interpose the library's: C++ replaceable functions (host/runtime/shims_cpp.cpp routes
# the global operator delete to the game's cMemMan for blocks of the game arena, BOOT.md crash 25).
# host/game_runtime.txt's functions (the game's own newlib) interpose libc's / libm's by design (shadow_check).
INTENDED_SHADOW = {"_ZdlPv", "_ZdaPv", "sqrtf"}   # sqrtf: host/runtime/sqrtf.c (SSE sqrtss), online N0b


def shadow_check(objs, log):
    """Warns about a definition with a host library's exported name (it would interpose the library's), but those in
    INTENDED_SHADOW."""
    libexp = lib_exports() - INTENDED_SHADOW - {n for v in runtime_manifest().values() for n in v}
    defs, _, _ = hl.nm_scan(objs)
    shadow = sorted(n for n, d in defs.items() if n in libexp and any(t in "TDBRC" for t in d.values()))
    if shadow:
        log(f"WARNING: {len(shadow)} definitions shadow a host library export: {', '.join(shadow[:20])}")


def snapshot_trees(rev: str) -> dict:
    """The git tree ids of what a full build reads from REV: src/ and include/ (the snapshot) and config/ (splat's
    symbol files). Commits that touch only host/ or tools leave them unchanged."""
    return {d: run(["git", "rev-parse", f"{rev}:{d}"], cwd=SSX3).stdout.strip() for d in ("src", "include", "config")}


def replaced_names() -> dict:
    """host/replaced_functions.txt -> {symbol: module} (see replace_game)."""
    man = HOST / "replaced_functions.txt"
    want = {}
    for ln in (man.read_text().splitlines() if man.exists() else []):
        if not ln.strip() or ln.lstrip().startswith("#"):
            continue
        f = ln.split(None, 2)
        if len(f) < 3:
            sys.exit(f"{man}: '{ln}': want SYMBOL MODULE REASON")
        want[f[0]] = f[1]
    return want


def replace_game(out: Path, objs: list, plat: list, log) -> list:
    """host/replaced_functions.txt: game functions that host/ replaces at a platform seam (PLATFORM.md principle 3),
    one per line: SYMBOL MODULE REASON. Each one's game definition is weakened (objcopy --weaken-symbol) in a copy
    of its object under OUT/hc/replaced, so the host's strong definition wins at link time; any other collision
    between host/ and the game stays a duplicate-symbol error. A call inside the defining object that the assembler
    resolved without a relocation would still run the game's body: those are reported, never worked around.
    -> the game objects to link (copies where weakened)."""
    man = HOST / "replaced_functions.txt"
    rdir = out / "hc/replaced"
    if rdir.exists():
        shutil.rmtree(rdir)
    want = replaced_names()
    if not want:
        return list(objs)
    pdefs, _ = global_syms(plat)
    gdefs, _, _ = hl.nm_scan(objs)
    bad = sorted(set(want) - pdefs) + sorted(n for n in want if n not in gdefs)
    if bad:
        sys.exit(f"{man}: not defined by host/ or by no game object: {', '.join(bad)}")
    rdir.mkdir(parents=True)
    by_obj = collections.defaultdict(list)
    for n in want:
        for o in gdefs[n]:
            by_obj[o].append(n)
    res, unbound = [], []
    for o in objs:
        names = by_obj.get(o.name)
        if not names:
            res.append(o)
            continue
        c = rdir / o.name
        r = run(["objcopy"] + [f"--weaken-symbol={n}" for n in names] + [str(o), str(c)])
        if r.returncode:
            sys.exit(f"objcopy --weaken-symbol on {o.name}: {r.stderr.strip()[:300]}")
        res.append(c)
        # calls / jumps to a replaced function inside this object must carry a relocation against it
        dis = run(["llvm-objdump-18", "-dr", "--no-show-raw-insn", str(c)]).stdout.splitlines()
        for i, ln in enumerate(dis):
            m = re.search(r"\s(call|jmp)l?\s+0x[0-9a-f]+ <([^>+]+)>", ln)     # the entry, not a branch inside
            if m and m.group(2) in names and not (i + 1 < len(dis) and "R_386_" in dis[i + 1]):
                unbound.append(f"{o.name}: {ln.strip()}")
    mods = collections.Counter(want.values())
    log(f"replaced: {len(want)} game functions weakened in {len(by_obj)} objects for host/ ("
        + ", ".join(f"{m} {n}" for m, n in mods.most_common()) + ")")
    if unbound:
        log(f"WARNING: {len(unbound)} same-object calls to a replaced function have no relocation (they still run "
            f"the game's body): " + "; ".join(unbound[:6]))
    return res


def host_only(a, out: Path, log):
    """--host-only: recompile host/, reuse the rest of the last full build in OUT, relink."""
    sf = out / "state.json"
    if not sf.exists():
        sys.exit(f"{sf}: no full build in {out}; run without --host-only first")
    st = json.loads(sf.read_text())
    if snapshot_trees(a.rev) != st["trees"]:
        sys.exit(f"{a.rev}'s src/ include/ config/ differ from the full build's ({st['sha'][:10]}): rebuild fully")
    if drafts_key(a.draft_dir) != st.get("drafts_key"):
        sys.exit(f"the drafts ({', '.join(map(str, a.draft_dir))}) differ from the full build's: rebuild fully")
    if runtime_key() != st.get("runtime_key", "absent"):
        sys.exit("host/game_runtime.txt differs from the full build's: rebuild fully")
    if toolchain_key(a) != st.get("toolchain", ["system", 0, []]):
        sys.exit(f"--cc / --opt / --o0-units / --clean differ from the full build's ({st.get('toolchain')}): "
                 "rebuild fully")
    tree = out / "hc/tree"
    objs = [Path(x) for x in st["objs"]]
    stubs_old = [Path(x) for x in st["stubs"]]
    alias_extra = [Path(x) for x in st["alias_extra"]]
    game_changed = overlay(a, out, tree, out / "hc/obj", objs, st, log)
    if OPT:
        o2_gate(out / "hc/obj", log)
    regen = False
    if game_changed:
        game_defs, game_refs = global_syms(objs)
        regen = sorted(game_refs - game_defs) != st["game_open"]
        st.update({"game_defs": sorted(game_defs), "game_refs": sorted(game_refs),
                   "game_open": sorted(game_refs - game_defs)})
    sf.write_text(json.dumps(st))
    plat, stubs = compile_host(out, tree, log)
    nhost = len([o for o in plat if not o.name.startswith((MPEG2_PREFIX, CRYPTO_PREFIX))])
    if nhost + len(stubs) != len(layer_sources()):
        sys.exit("host/ or pc/ does not compile")
    if [str(x) for x in stubs] != [str(x) for x in stubs_old]:
        log("note: the stub objects changed since the full build (gen_stubs.py rerun?)")
    lobjs = replace_game(out, objs, plat, log)
    key = hostdata_key(out, objs, plat, set(st["game_defs"]), set(st["game_refs"]))
    if a.hostdata or regen or key != st["hostdata_key"]:
        why = "forced" if a.hostdata else "the patched units' references changed" if regen else \
            "host/ changed what it reads"
        log(f"hostdata: regenerating ({why})")
        extra = gen_data(a, out, tree, lobjs, plat, alias_extra, log)
        st["extra"] = [str(x) for x in extra]
        st["hostdata_key"] = hostdata_key(out, objs, plat, set(st["game_defs"]), set(st["game_refs"]))
        sf.write_text(json.dumps(st))
    else:
        log("hostdata: reused")
    extra = [Path(x) for x in st["extra"]]
    shadow_check(plat, log)
    cats = {k: tuple(v) for k, v in st["cats"].items()}
    if link_exe(out, with_marks(out, "linux", lobjs, plat + stubs, extra), cats, log) and a.run \
            and a.target in ("linux", "server"):
        run_exe(out, log)
    if a.target == "win32":
        win32_build(a, out, tree, objs, extra, alias_extra, cats, log)


# ---- win32 (--target win32): the i686-w64-mingw32 image from the same tree ---------------------------------------

def win32_units(tree: Path, objs: list) -> dict:
    """ELF game object path -> its unit (relative to the tree)."""
    by = {obj_name(str(p.relative_to(tree))): str(p.relative_to(tree))
          for p in (tree / "src").rglob("*") if p.suffix in (".c", ".cpp")}
    return {o: by[o.name] for o in objs if o.name in by}


def win32_game(a, out: Path, tree: Path, objs: list, log, force=False) -> list:
    """Compiles each game unit for i686-w64-mingw32 through LLVM IR (host_win32.ir_fix: asm labels to plain names,
    the stale-name renames, the replaced functions weakened) into OUT/win/obj. A unit is redone when its ELF object
    is newer than its COFF one (a full build, or --host-only's patch overlay). -> the COFF objects."""
    wdir = out / "win"
    (wdir / "obj").mkdir(parents=True, exist_ok=True)
    (wdir / "ll").mkdir(exist_ok=True)
    units = win32_units(tree, objs)
    import hashlib
    ren = json.loads((out / "renames.json").read_text()) if (out / "renames.json").exists() else {}
    weak = set(replaced_names()) | (inline_barriers() if OPT else set())
    # the replaced functions (weakened) and the renames are applied in the IR too: a manifest change redoes every unit
    key = hashlib.sha1((json.dumps([hw.CC, hw.GAME_FLAGS, a.win32_members, sorted(weak), sorted(ren.items())]
                                   + ([OPT, sorted(hc.O0_UNITS)] if OPT else []))
                        + Path(hw.__file__).read_text()).encode()).hexdigest()
    kf = wdir / "compile_key.txt"
    if not kf.exists() or kf.read_text() != key:
        force = True            # the flags, the IR pass, the manifest or the renames changed: every unit again
    res = {}

    def one(item):
        eo, unit = item
        o = wdir / "obj" / eo.name
        if not force and o.exists() and o.stat().st_mtime >= eo.stat().st_mtime:
            return o, None, [], set()
        ll = wdir / "ll" / (eo.name[:-2] + ".ll")
        flags = hw.GAME_FLAGS if ir_opt(unit) == "-O2" else hw.GAME_FLAGS_O0
        r = run([hw.CC] + flags + hw.lang(unit) + [f"-I{Path(unit).parent}", "-S", "-emit-llvm", unit, "-o", str(ll)],
                cwd=tree)
        if r.returncode:
            return o, f"{unit}: " + r.stderr.strip()[-400:], [], set()
        text, notes, wk = hw.ir_fix(rn.ir(ll.read_text()), ren, weak)
        fx = ll.with_suffix(".fix.ll")
        fx.write_text(text)             # names fixed, conventions as clang chose them: cc_check's input
        text = hw.widen_returns(text)
        if ir_opt(unit) == "-O2":
            bad = hc.abi_mismatches(text)   # two declarations of one function (host_compile.abi_mismatches)
            if bad:
                return o, f"{unit}: -O2 ABI mismatch: " + "; ".join(bad), notes, wk
            text = hc.no_weak_jump_tables(hc.cap_align(hc.unconst(text)))   # host_compile's -O2 passes
        if a.win32_members == "cdecl":
            ll.write_text(hw.cdecl_members(text))
        else:
            ll.write_text(text)
        r = run([hw.CC, ir_opt(unit), "-c", "-x", "ir", str(ll), "-o", str(o)])
        ll.unlink()
        if r.returncode:
            o.unlink(missing_ok=True)
            return o, f"{unit} (IR): " + r.stderr.strip()[-400:], notes, wk
        return o, None, notes, wk
    with ThreadPoolExecutor(a.jobs) as ex:
        rows = list(ex.map(one, sorted(units.items(), key=lambda x: x[1])))
    bad = [e for _, e, _, _ in rows if e]
    kf.write_text("" if bad else key)
    for e in bad[:8]:
        log("  win32 compile FAILED: " + e)
    weak_done = set().union(*[w for _, _, _, w in rows])
    notes = [n for _, _, ns, _ in rows for n in ns]
    for n in notes[:6]:
        log("  win32 IR note: " + n)
    log(f"win32 game: {len(rows) - len(bad)} / {len(rows)} units ({len(bad)} failed)"
        + (f", replaced (weak) {len(weak_done)}" if weak_done else ""))
    if bad:
        sys.exit("win32: game units fail to compile")
    return [o for o, _, _, _ in rows]


def win32_host(out: Path, tree: Path, log, members: str = "cdecl") -> tuple[list, list]:
    """The host/ (not host/drafts) and pc/ trees for i686-w64-mingw32 (compiled directly: they include the mingw
    headers) -> (plat, stubs)."""
    hostobj = out / "win/host"
    if hostobj.exists():
        shutil.rmtree(hostobj)
    hostobj.mkdir(parents=True)
    srcs = layer_sources()

    def one(item):
        rel, src = item
        o = hostobj / obj_name(str(rel))
        lang = ["-x", "c", "-std=gnu11"] if src.suffix == ".c" else ["-x", "c++", "-std=gnu++98"]
        inc = [f"-I{tree / 'include'}", f"-I{src.parent}"]
        if src.suffix == ".c" or members != "cdecl":
            return rel, o, run([hw.CC] + hw.HOST_FLAGS + rev_define() + lang + ["-c"] + inc + [str(src), "-o", str(o)])
        # C++ that meets the game's classes takes the game's member convention (host_win32.cdecl_members)
        ll = o.with_suffix(".ll")
        r = run([hw.CC] + hw.HOST_FLAGS + (["-Xclang", "-disable-llvm-passes"] if OPT else []) + rev_define()
                + lang + ["-S", "-emit-llvm"] + inc + [str(src), "-o", str(ll)])
        if r.returncode:
            return rel, o, r
        text, notes, _ = hw.ir_fix(rn.ir(ll.read_text()), {}, set(), host=True)
        text = hw.widen_returns(text)
        o2 = hc.no_weak_jump_tables(hc.cap_align(hc.unconst(text))) if OPT else text
        ll.write_text(hw.cdecl_members(o2))
        r2 = run([hw.CC, ir_opt(), "-c", "-x", "ir", str(ll), "-o", str(o)])
        r2.stderr = r.stderr + r2.stderr + "".join(f"IR note: {n}\n" for n in notes)
        ll.unlink()
        return rel, o, r2
    plat, stubs, failed = [], [], 0
    with ThreadPoolExecutor(16) as ex:
        for rel, o, r in ex.map(one, srcs):
            if r.returncode or r.stderr.strip():
                log(f"win32 {rel}: " + ("FAILED " if r.returncode else "warnings ") + r.stderr.strip()[:600])
            if r.returncode:
                failed += 1
            else:
                (stubs if rel.parts[:2] == ("host", "stubs") else plat).append(o)
    npc = sum(1 for rel, _ in srcs if rel.parts[0] == "pc")
    log(f"win32 host/: {len(plat) - npc} platform / runtime objects, {len(stubs)} stub objects, pc/: {npc} objects"
        + (f", {failed} FAILED" if failed else ""))
    if failed:
        sys.exit("win32: host/ or pc/ does not compile")
    return plat + mpeg2_objects(out, "win32", log) + crypto_objects(out, "win32", log), stubs


def win32_data(out: Path, extra: list, alias_extra: list, log) -> list:
    """hostdata.s (+ the PROVIDE aliases of aliases.ld, as .set lines: COFF links take no linker script) and
    vutext.s, rewritten for COFF (host_win32.coff_asm) and assembled -> the COFF data objects."""
    wdir = out / "win"
    res = []
    for e in extra:
        if e.suffix != ".o" or e.name == "aliasrefs.o":
            continue
        s = e.with_suffix(".s")
        text = s.read_text()
        if e.name == "hostdata.o" and (out / "aliases.ld").exists():
            for m in re.finditer(r"PROVIDE\((\S+) = (\S+) \+ (\S+)\);", (out / "aliases.ld").read_text()):
                text += f"\n.globl {m.group(1)}\n.set {m.group(1)}, {m.group(2)}+{m.group(3)}\n"
        ws = wdir / (e.stem + "_coff.s")
        ws.write_text(hw.coff_asm(text))
        wo = ws.with_suffix(".o")
        r = run([hw.CC, "-c", str(ws), "-o", str(wo)])
        if r.returncode:
            sys.exit(f"win32: assembling {ws.name}: {r.stderr.strip()[:600]}")
        res.append(wo)
    log("win32 data: " + ", ".join(o.name for o in res))
    return res


def win32_link(out: Path, inputs: list, cats: dict, log) -> bool:
    exe = out / "ssx3_host.exe"
    if exe.exists():
        exe.unlink()
    libs = hw.LIBS + (["-lcomdlg32", "-lole32"] if CLEAN else [])      # --clean: host/clean's file dialog
    if RELEASE:     # round AV3 (docs/port/ANTIVIRUS.md 8): a release's crash report is text only (no minidump)
        libs = [x for x in libs if x != "-ldbghelp"]
    res, why = hw.resources(out / "win/res", read_version(), BUILD_REV)   # round DF: version, manifest, icon
    if not res:
        log(f"win32 link FAILED: resources: {why}")
        return False
    r = run(hw.LINK + (hw.RELEASE_LINK if RELEASE else []) + seam_wraps() + [str(o) for o in inputs] + [str(res)]
            + libs + ["-o", str(exe)])
    (out / "win/link.log").write_text(r.stderr)
    raw = sorted(set(re.findall(r"undefined symbol: (\S+)", r.stderr)))
    und = sorted({n[1:] if n.startswith("_") else n for n in raw})
    dup = sorted(set(re.findall(r"duplicate symbol: (\S+)", r.stderr)))
    with open(out / "win/undefined.tsv", "w") as f:
        f.write("cat\tgroup\tsymbol\n")
        for n in und:
            c, g = cats.get(n, ("?", "not in the probe"))
            f.write(f"{c}\t{g}\t{n}\n")
    if r.returncode:
        by = collections.Counter(cats.get(n, ("?",))[0] for n in und)
        log(f"win32 link FAILED: {len(und)} undefined, {len(dup)} duplicate: "
            + ", ".join(f"({k}) {n}" for k, n in sorted(by.items())) + " (win/undefined.tsv, win/link.log)")
        if und:
            log("  undefined: " + ", ".join(und[:16]))
        if dup:
            log("  duplicate: " + ", ".join(dup[:12]))
        other = [x for x in r.stderr.splitlines() if "error:" in x and "undefined symbol" not in x
                 and "duplicate symbol" not in x]
        if other:
            log("  other link errors: " + " | ".join(other[:5]))
        return False
    bad = hw.check_layout(exe)                              # the image holds the game arena (host_win32 part 5)
    if bad:
        log(f"win32 link FAILED: layout: {bad}")
        return False
    if not ptrtab.fill(exe, log=log):                       # round K12c: the snapshot join's pointer table
        log("win32 link FAILED: the pointer table (tools/pc/ptrtab.py)")
        return False
    shutil.copy2(hw.SDL3_DLL, out / hw.SDL3_DLL.name)      # the .exe loads it from its own directory
    dlss = win32_dlss(out, log)                             # round D2: the DLSS helper, its DLL, the licences
    prompts = PC / "assets" / "prompts"                     # round K1: the button prompt atlases, read from
    if not prompts.is_dir():                                # OUT/prompts (SDL_GetBasePath); a scratch --pc-dir
        prompts = SSX3 / "pc" / "assets" / "prompts"        # clone lacks them (gitignored): the fork's (UX3)
    if prompts.is_dir():
        shutil.rmtree(out / "prompts", ignore_errors=True)
        shutil.copytree(prompts, out / "prompts", ignore=shutil.ignore_patterns("*.md"))
    log(f"win32 link OK: {exe} ({exe.stat().st_size:,} bytes; version information, manifest and icon: "
        f"{hw.PRODUCT} {BUILD_REV}{'; GUI subsystem' if RELEASE else ''}), {hw.SDL3_DLL.name} copied"
        + (", prompts/ copied" if prompts.is_dir() else "") + (", ssx3_dlss.exe + nvngx_dlss.dll" if dlss else ""))
    return True


def win32_dlss(out: Path, log) -> bool:
    """Round D2 (docs/port/AA.md): ssx3_dlss.exe, the 64-bit DLSS helper (HOST/dlss: NVIDIA's NGX static library
    and the MSVC runtime shim, for x86_64-w64-mingw32), nvngx_dlss.dll beside it (SSX3_DLSS_DEV=1 at build time:
    NVIDIA's development DLL, with its on-screen debug overlay; never shipped) and OUT/licenses (the DLSS SDK's and
    FSR 1's licence texts). Without the DLSS SDK (tools/pc/fetch_deps.sh) no helper: DLSS shows as unavailable.
    -> 1 when the helper was built"""
    for f in ("ssx3_dlss.exe", "nvngx_dlss.dll"):
        (out / f).unlink(missing_ok=True)
    shutil.rmtree(out / "licenses", ignore_errors=True)
    lic = out / "licenses"
    lic.mkdir()
    if (hw.FSR1 / "license.txt").exists():
        shutil.copy2(hw.FSR1 / "license.txt", lic / "AMD_FidelityFX_FSR1_MIT.txt")
    lib = hw.DLSS / "lib/Windows_x86_64/x64/nvsdk_ngx_s.lib"
    if not lib.exists() or not (HOST / "dlss").is_dir():
        log("win32 DLSS: no DLSS SDK (tools/pc/fetch_deps.sh) or host/dlss: no ssx3_dlss.exe")
        return False
    shutil.copy2(hw.DLSS / "LICENSE.txt", lic / "NVIDIA_RTX_SDK_LICENSE.txt")
    wdir = out / "win/dlss"
    shutil.rmtree(wdir, ignore_errors=True)
    wdir.mkdir(parents=True)
    for name in ("LIBCMT", "OLDNAMES", "libcpmt"):          # the library's /DEFAULTLIB directives: empty stand-ins
        run([hw.AR, "rcs", str(wdir / f"lib{name}.a")])
    objs = []
    for src in sorted((HOST / "dlss").glob("*.c*")):
        o = wdir / (src.stem + ".o")
        cc = [hw.CC64, "-std=gnu11"] if src.suffix == ".c" else [hw.CXX64, "-std=gnu++17"]
        r = run(cc + ["-O2", "-Wall", f"-I{hw.DLSS / 'include'}", "-c", str(src), "-o", str(o)])
        if r.returncode or r.stderr.strip():
            log(f"win32 DLSS {src.name}: " + ("FAILED " if r.returncode else "warnings ") + r.stderr.strip()[:600])
        if r.returncode:
            return False
        objs.append(o)
    exe = out / "ssx3_dlss.exe"
    r = run([hw.CXX64, "-fuse-ld=lld", "-static"] + [str(o) for o in objs]
            + [str(lib), f"-L{wdir}", "-ld3d11", "-ldxgi", "-ladvapi32", "-lversion", "-o", str(exe)])
    if r.returncode:
        log("win32 DLSS link FAILED: " + r.stderr.strip()[:600])
        return False
    kind = "dev" if os.environ.get("SSX3_DLSS_DEV") == "1" else "rel"
    shutil.copy2(hw.DLSS / f"lib/Windows_x86_64/{kind}/nvngx_dlss.dll", out / "nvngx_dlss.dll")
    log(f"win32 DLSS: {exe.name} ({exe.stat().st_size:,} bytes), nvngx_dlss.dll ({kind}) copied")
    return True


def win32_build(a, out: Path, tree: Path, objs: list, extra: list, alias_extra: list, cats: dict, log,
                force=False):
    """--target win32, after the Linux steps: the game units, host/ and the data for i686-w64-mingw32, linked into
    OUT/ssx3_host.exe."""
    if not Path(hw.CC).exists():
        sys.exit(f"{hw.CC}: missing; run tools/pc/fetch_deps.sh")
    game = win32_game(a, out, tree, objs, log, force)
    plat, stubs = win32_host(out, tree, log, a.win32_members)
    data = win32_data(out, extra, alias_extra, log)
    return win32_link(out, with_marks(out, "win32", game, plat + stubs, data), cats, log)


# ---- main ------------------------------------------------------------------------------------------------------

def main():
    ap = argparse.ArgumentParser(description=__doc__.split("\n\n")[0])
    ap.add_argument("--out", type=Path, required=True, help="scratch / gitignored output directory")
    ap.add_argument("--rev", default="HEAD")
    ap.add_argument("--jobs", type=int, default=16)
    ap.add_argument("--draft-dir", type=Path, action="append",
                    help="fixed draft copies (<sym>.cpp), tried first, in the order given, before the host tree's "
                         "drafts/ (repeatable)")
    ap.add_argument("--elf", type=Path, default=SSX3 / "disc/SLUS_207.72")
    ap.add_argument("--target", choices=("linux", "win32", "server"), default="linux",
                    help="win32: also build OUT/ssx3_host.exe for i686-w64-mingw32 (llvm-mingw from "
                         "tools/pc/fetch_deps.sh); the Linux steps still run and do the analysis. server: the "
                         "Linux build as the dedicated server OUT/ssx3_server (host/ and pc/ with SSX3_DEDICATED: "
                         "null graphics, audio and movies, no window, a race descriptor required; "
                         "docs/online/RACE.md)")
    ap.add_argument("--win32-members", choices=("cdecl", "thiscall"), default="cdecl",
                    help="win32: the C++ member convention of the game (and host/ C++): cdecl (default; `this` on "
                         "the stack as on the Linux host, so free / member bindings of one symbol agree) or the "
                         "target's thiscall (needs every binding to be a real member call: tools/pc/cc_check.py)")
    ap.add_argument("--run", action="store_true", help="run the executable once under `timeout 10`")
    ap.add_argument("--host-only", action="store_true",
                    help="recompile only host/ and relink, reusing DIR's last full build (state.json)")
    ap.add_argument("--hostdata", action="store_true", help="--host-only: regenerate hostdata even if not needed")
    ap.add_argument("--host-dir", type=Path, default=SSX3 / "host",
                    help="the host/ tree to compile (plat, runtime, stubs, drafts, replaced_functions.txt); default "
                         "the fork's host/ working tree")
    ap.add_argument("--pc-dir", type=Path, default=SSX3 / "pc",
                    help="the pc/ tree to compile (PC-only features); default the fork's pc/ working tree")
    ap.add_argument("--patch-dir", type=Path,
                    help="apply DIR/*.patch (proposed src/ / include/ fixes, -p1) to the snapshot before linking")
    ap.add_argument("--cc", choices=("system", "pinned"),
                    help="the Linux compiler: system (the PATH's clang; the default at --opt 0) or pinned "
                         "(llvm-mingw's clang for i386-pc-linux-gnu: the Windows build's LLVM release; the default "
                         "at --opt 2; docs/port/O2.md)")
    ap.add_argument("--opt", type=int, choices=(0, 2), default=0,
                    help="optimisation of game, host/ and pc/ code, both targets: 0 (default) or 2 (docs/port/O2.md)")
    ap.add_argument("--frame-pointers", action=argparse.BooleanOptionalAction,
                    help="--opt 2: keep the frame pointer in every function (-fno-omit-frame-pointer), both targets: "
                         "whole backtraces and thread dumps (the default at --opt 2; docs/port/O2.md section 8.3)")
    ap.add_argument("--o0-units", type=Path,
                    help="--opt 2: a file of game units (src-relative paths) kept at -O0")
    ap.add_argument("--build-id", help="the build's id in its logs, crash reports, on screen and in the online "
                    "CONNECT (SSX3_BUILD_REV) instead of tools/pc/VERSION's development id: tools/pc/release.sh's "
                    "release id, 0.2.0-alpha+<fork8>. Round DF: a release build, without the development aids "
                    "(host/plat/wincrash.c's SSX3_PROF and SSX3_BREAK; --clean leaves them out too)")
    ap.add_argument("--service", default="",
                    help="a release's online hub, https://DOMAIN[:PORT] (tools/pc/release.sh --service): the exe's "
                         "online settings are fixed to it (online, online_hub = http, online_service; "
                         "host/plat/settings.c), whatever the settings file says")
    ap.add_argument("--clean", action="store_true",
                    help="no disc bytes in the build: zeros and a recipe, filled from the player's own disc at start "
                         "(host/clean/; round CL, notes/online/ALPHA.md section 2)")
    ap.add_argument("--cflag", action="append", default=[],
                    help="an extra compiler flag for the game units, Linux target (a diagnosis, docs/port/O2.md: "
                         "--cflag=-ftrivial-auto-var-init=pattern)")
    a = ap.parse_args()
    a.cc = a.cc or ("pinned" if a.opt else "system")
    if a.frame_pointers is not None and not a.opt:
        sys.exit("--[no-]frame-pointers: -O0 keeps every frame pointer already; it goes with --opt 2")
    a.frame_pointers = bool(a.opt) if a.frame_pointers is None else a.frame_pointers
    if a.cc == "pinned" and not hc.PINNED.exists():
        sys.exit(f"{hc.PINNED}: missing; run tools/pc/fetch_deps.sh")
    if a.clean:
        global CLEAN, RELEASE
        CLEAN = RELEASE = True
        if not hw.MONO_FLAGS:
            sys.exit(f"--clean: {hw.MONO}: missing (host/clean/discdata.c's BLAKE2b); run tools/pc/fetch_deps.sh")
        import hashlib
        if hashlib.sha1(a.elf.read_bytes()).hexdigest() != ELF_SHA1:
            sys.exit(f"--clean: {a.elf}'s sha1 is not {ELF_SHA1}, the one host/clean/discdata.c accepts")
    if a.target == "server":
        global EXE
        EXE = "ssx3_server"
        SERVER_DEFINES.append("-DSSX3_DEDICATED=1")
    global HOST, PC, BUILD_REV, BUILD_COMMIT, SERVICE      # RELEASE: with CLEAN above
    HOST = a.host_dir.resolve()
    PC = a.pc_dir.resolve()
    if not (HOST / "plat").is_dir():
        sys.exit(f"{HOST}: not a host/ tree (no plat/)")
    BUILD_COMMIT = build_commit(a.rev)
    BUILD_REV = build_id(BUILD_COMMIT)
    if a.build_id:
        if not BUILD_ID_RE.fullmatch(a.build_id):
            sys.exit(f"--build-id {a.build_id!r}: 1-48 letters, digits, '.', '+' or '-'")
        BUILD_REV = a.build_id
        RELEASE = True
    if a.service:
        if not re.fullmatch(r"https://[A-Za-z0-9.-]{1,200}(:[0-9]{1,5})?", a.service):
            sys.exit(f"--service {a.service!r}: https://DOMAIN or https://DOMAIN:PORT")
        SERVICE = a.service
    out = a.out.resolve()
    if out.is_relative_to(SSX3) or (out.is_relative_to(WS) and run(["git", "-C", str(WS), "check-ignore", "-q",
                                                                     str(out)]).returncode == 1):
        sys.exit(f"{out}: must be a scratch or gitignored directory (it will hold game data)")
    a.draft_dir = default_draft_dirs(a.draft_dir)
    out.mkdir(parents=True, exist_ok=True)
    set_toolchain(a, out)
    logf = open(out / ("build_host.log" if a.host_only else "build.log"), "w", buffering=1)

    def log(s):
        print(s)
        logf.write(s + "\n")

    log(f"build id {BUILD_REV} (fork {BUILD_COMMIT})")    # round VS: what the build shows on screen and online
    if a.host_only:
        return host_only(a, out, log)
    # 1-2. compile the snapshot, leave out the dropped units
    r = run([sys.executable, str(HERE / "host_compile.py"), "--rev", a.rev, "--out", str(out / "hc"),
             "--jobs", str(a.jobs), "--cc", a.cc, "--opt", str(a.opt)]
            + (["--o0-units", str(a.o0_units.resolve())] if a.o0_units else [])
            + (["--weak", str(out / "weak.txt")] if a.opt else []) + [f"--cflag={f}" for f in a.cflag]
            + (["--frame-pointers"] if a.frame_pointers else []))
    log(r.stdout.splitlines()[0] if r.stdout else r.stderr[-600:])
    tree, objdir = out / "hc/tree", out / "hc/obj"
    rev = run(["git", "rev-parse", "--short", a.rev], cwd=SSX3).stdout.strip()
    drop_objs = {obj_name(f"src/{u}{e}") for u in DROPPED for e in (".c", ".cpp")}
    for o in objdir.glob("src_hostrt_*.o"):                 # a previous build's game runtime units
        o.unlink()
    objs = sorted(o for o in objdir.glob("*.o") if o.name not in drop_objs)
    log(f"fork {rev}: {len(objs)} game objects ({len(DROPPED)} dropped units left out)")
    objs = sorted(objs + game_runtime(tree, objdir, log))   # 2b. the game's own C runtime

    # 3. host/
    plat, stubs = compile_host(out, tree, log)
    # 4. drafts
    noc = {}
    for ln in (DATA / "no_c_functions.tsv").read_text().splitlines()[1:]:
        f = ln.split("\t")
        noc[f[0]] = f[1]
    rt = gh.Retail(SSX3, a.elf)
    known = set(hl.include_asm_index(tree))
    rep, alias_extra, tried = {}, [], set()
    # the pristine unit copies drafts splice into come from this snapshot: a previous build's (an older rev) are stale
    shutil.rmtree(out / "drafts" / "orig", ignore_errors=True)
    while True:     # drafts can reference more no-C functions, and stale names can name one
        objs, new = build_drafts(a, out, tree, objdir, objs, noc, tried, log)
        rep.update(new)
        alias_extra = stale_names(out, objs, plat, rt, known, log)
        if not new:
            break
    with open(out / "drafts.tsv", "w") as f:
        f.write("symbol\tresult\tunit\tsource\terrors\n")
        for s, (st, u, src, errs) in sorted(rep.items()):
            f.write(f"{s}\t{st}\t{u}\t{src}\t{' | '.join(errs)}\n")
    tally = collections.Counter(v[0] for v in rep.values())
    log(f"drafts: {len(rep)} referenced no-C functions: " + ", ".join(f"{n} {k}" for k, n in tally.most_common())
        + " (drafts.tsv)")

    # 4b. proposed src/ / include/ fixes (--patch-dir)
    st = {}
    overlay(a, out, tree, objdir, objs, st, log)
    if OPT:
        o2_gate(objdir, log)
    lobjs = replace_game(out, objs, plat, log)      # 4c. host/replaced_functions.txt

    # 5. data
    extra = gen_data(a, out, tree, lobjs, plat, alias_extra, log)

    # 6. probe: everything but the stubs
    probe = out / "probe"
    if probe.exists():
        shutil.rmtree(probe)
    (probe / "hc/obj").mkdir(parents=True)
    for o in lobjs + plat:
        (probe / "hc/obj" / o.name).symlink_to(o)
    (probe / "hc/tree").symlink_to(tree)
    shutil.copy(out / "hc/failing.txt", probe / "hc/failing.txt")
    cmd = [sys.executable, str(HERE / "host_link.py"), "--rev", a.rev, "--out", str(probe), "--no-compile",
           "--no-keyfn"] + [x for e in extra for x in ("--extra-obj", str(e))]
    r = run(cmd)
    (probe / "summary.txt").write_text(r.stdout + r.stderr)
    log("probe (no stubs): " + (r.stdout.splitlines()[0] if r.stdout else r.stderr[-600:]))
    cats = {}
    for ln in (probe / "undefined.tsv").read_text().splitlines()[1:]:
        f = ln.split("\t")
        cats[f[2]] = (f[0], f[1])

    # stubs against the probe's (c)
    stubbed = set()
    for o in stubs:
        stubbed |= {ln.split()[-1] for ln in run(["nm", "--defined-only", "-g", str(o)]).stdout.splitlines()}
    want_c = {n for n, (c, g) in cats.items() if c == "c"}
    vut = {n for n, (c, g) in cats.items() if g == "VU1 microcode (.vutext)"}
    miss = sorted(want_c - stubbed - vut)
    if miss:
        log(f"stubs: {len(miss)} (c) names have no stub; rerun tools/pc/gen_stubs.py --probe {probe}: "
            + ", ".join(miss[:12]))
    log(f"stubs: {len(want_c & stubbed)} of the probe's {len(want_c)} (c) names stubbed, "
        f"{len(stubbed - want_c - {'HostStubAbort'})} stubs not needed by this link")

    # libc interposition: a game / host definition with a host library's exported name
    shadow_check(lobjs + plat + stubs + extra, log)

    # state for --host-only
    game_defs, game_refs = global_syms(objs)
    st.update({"sha": run(["git", "rev-parse", a.rev], cwd=SSX3).stdout.strip(), "trees": snapshot_trees(a.rev),
               "toolchain": toolchain_key(a),
               "drafts_key": drafts_key(a.draft_dir), "runtime_key": runtime_key(),
               "objs": [str(x) for x in objs],
               "stubs": [str(x) for x in stubs], "alias_extra": [str(x) for x in alias_extra],
               "extra": [str(x) for x in extra], "cats": cats, "game_defs": sorted(game_defs),
               "game_refs": sorted(game_refs), "game_open": sorted(game_refs - game_defs)})
    st["hostdata_key"] = hostdata_key(out, objs, plat, game_defs, game_refs)
    (out / "state.json").write_text(json.dumps(st))

    # 7. link
    if link_exe(out, with_marks(out, "linux", lobjs, plat + stubs, extra), cats, log) and a.run \
            and a.target in ("linux", "server"):
        run_exe(out, log)
    # 8. --target win32: the same tree for i686-w64-mingw32
    if a.target == "win32":
        win32_build(a, out, tree, objs, extra, alias_extra, cats, log, force=True)


if __name__ == "__main__":
    main()
