#!/usr/bin/env python3
"""The determinism audit (online N0b, notes/online/DETERMINISM.md; DESIGN.md section 4.7): both host binaries of a
build.

    python3 tools/pc/determinism_audit.py OUT [--target linux|win32|both] [--report FILE.md] [--quiet]

OUT is a tools/pc/host_build.py output directory (--target win32 builds both: OUT/ssx3_host and OUT/ssx3_host.exe,
with their objects: OUT/hc/obj + OUT/host for Linux, OUT/win/obj + OUT/win/host for Windows). Two checks per binary:

1. Instructions. The binary is disassembled and each instruction attributed to its function; functions are ours when
   one of OUT's objects defines them (game: src/, the spliced drafts and the game's own C runtime, host_build.py's
   src/hostrt units from host/game_runtime.txt; host: host/ and pc/; mpeg2: libmpeg2, presentation only; crypto:
   Monocypher, online round N3A: its instructions are checked as ours, and no game function may call it). Ours may
   not contain an approximation that differs between CPU vendors (rcpss / rsqrtss / rcpps / rsqrtps and their AVX /
   AVX-512 forms), a fused multiply-add (FMA3 / FMA4), an x87 transcendental (fsin, fcos, fsincos, fptan, fpatan,
   f2xm1, fyl2x, fyl2xp1) or any other x87 arithmetic (fadd ... fsqrt, fprem, fscale: its result depends on the x87
   precision control, 64-bit on Linux and 53-bit on Windows); x87 loads, stores, conversions and compares are exact
   and allowed (i386 returns floats in st(0)). A library function that game code calls may not contain one either.
2. Library calls. Every call or address our objects take of a name no object of OUT defines is a C-runtime (or
   C++-runtime, SDL3, OS) function. Game code may only use ALLOW (exact operations, the C++ runtime, memory and
   text; GAME_PRESENTATION lists reviewed exceptions): no math, sorting or random numbers from a library (the game
   brings its own: host/game_runtime.txt, host/runtime/sqrtf.c). host/ and pc/ code may use the OS side freely, and
   math only from HOST_PRESENTATION (the renderer, the audio mixer, the PC options: never the simulation); NEVER
   (random numbers, the locale, the FP environment) nowhere. The binary may not import a NEVER name either.

Exit 0: no finding; 1: findings (each printed); 2: usage / missing binary. --report writes the full table (every
library name our code uses, its category and its call sites, per binary) as Markdown.
"""
import argparse
import collections
import re
import subprocess
import sys
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

sys.path.insert(0, str(Path(__file__).absolute().parent))
from paths import DEPS  # noqa: E402  (tools/pc/paths.py)
OBJDUMP = str(DEPS / "llvm-mingw/bin/llvm-objdump")
NM = str(DEPS / "llvm-mingw/bin/llvm-nm")

# Exact or result-independent library names game code may use (the C++ runtime, memory, text, integer parsing).
ALLOW = set("""
memcpy memmove memset memcmp bcmp memchr strlen strcpy strncpy strcat strncat strcmp strncmp strcasecmp strncasecmp
_stricmp _strnicmp stricmp strnicmp strchr strrchr strstr strspn strcspn strpbrk strdup _strdup tolower toupper
sprintf snprintf vsprintf vsnprintf printf fprintf vfprintf puts putchar sscanf atoi atol strtol strtoul strtoll
strtoull __isoc99_sscanf __isoc23_strtol __isoc23_strtoul __isoc23_strtoll __isoc23_strtoull __mingw_sprintf
__mingw_snprintf __mingw_vsprintf __mingw_vsnprintf __mingw_printf __mingw_fprintf __mingw_vfprintf __mingw_sscanf
__ms_sprintf __ms_snprintf __ms_vsnprintf abort exit abs labs
_Znwj _Znaj _ZdlPv _ZdaPv _ZdlPvj _ZdaPvj _ZSt9terminatev __cxa_pure_virtual __cxa_begin_catch __cxa_end_catch
__cxa_rethrow __cxa_allocate_exception __cxa_free_exception __cxa_throw __cxa_call_unexpected __cxa_atexit
__cxa_guard_acquire __cxa_guard_release __cxa_guard_abort __cxa_bad_cast __cxa_bad_typeid __dynamic_cast
__gxx_personality_v0 _Unwind_Resume __gxx_personality_sj0 _Unwind_SjLj_Resume _Unwind_SjLj_Register
_Unwind_SjLj_Unregister __stack_chk_fail __stack_chk_guard ___chkstk_ms __chkstk _alloca _chkstk __alloca
_ZTVN10__cxxabiv117__class_type_infoE _ZTVN10__cxxabiv120__si_class_type_infoE _ZTVN10__cxxabiv121__vmi_class_type_infoE
_ZTVN10__cxxabiv119__pointer_type_infoE _ZTVN10__cxxabiv120__function_type_infoE _ZTISt9exception _ZTIPKc _ZTIi
__divdi3 __udivdi3 __moddi3 __umoddi3 __divmoddi4 __udivmoddi4 __ashldi3 __ashrdi3 __lshrdi3 __muldi3
__fixsfdi __fixdfdi __fixunssfdi __fixunsdfdi __floatdisf __floatdidf __floatundisf __floatundidf
_ftol2 _ftol2_sse _allmul _alldiv _aulldiv _allrem _aullrem _allshl _allshr _aullshr
__register_frame_info __deregister_frame_info crt_ehFrameTable
""".split())
# Floating-point text: correctly rounded in glibc and in the UCRT (VS 2019's parser and printer) [S]; only on config
# and data text; listed so a new game caller is reviewed.
ALLOW |= {"atof", "strtof", "strtod", "__isoc23_strtof", "__isoc23_strtod", "fcvt", "_fcvt", "ecvt", "_ecvt"}
# (name, game function) pairs reviewed as presentation only (never the simulation); none since round N0b.
GAME_PRESENTATION: set = set()
# Math from the C library that host/ and pc/ may use: presentation only, never read by the simulation (the audit's
# report lists each caller). The game's own (host/game_runtime.txt) interposes expf, logf, tanf, fmodf, log, floorf,
# fabsf, copysignf, scalbnf for the whole executable, and host/runtime/sqrtf.c sqrtf.
HOST_PRESENTATION = {
    "sinf", "cosf", "atanf", "ceilf",       # the 2D sprites' rotation, the null back end's projection, the FOV options
    "exp2f", "log2f", "powf",               # the D3D11 back end: mip levels, FSR 1 constants, gamma
    "sin", "cos", "lrintf", "lroundf",      # the audio upsampler (host/plat/audio.c), the FOV choices
    "sqrt", "exp", "tan", "atan", "pow", "floor", "ceil", "fabs", "fmod", "log10", "log2", "exp2", "lrint", "lround",
    "round", "trunc", "modf", "frexp", "ldexp", "hypot", "atan2", "atan2f", "roundf", "truncf"}
MATH = {"expf", "logf", "powf", "exp2f", "log2f", "log10f", "sinf", "cosf", "tanf", "asinf", "acosf", "atanf",
        "atan2f", "sinhf", "coshf", "tanhf", "expm1f", "log1pf", "cbrtf", "hypotf", "sqrtf", "fmodf", "floorf",
        "ceilf", "roundf", "truncf", "rintf", "nearbyintf", "remainderf", "fabsf", "ldexpf", "frexpf", "modff",
        "sincosf", "erff", "erfcf", "tgammaf", "lgammaf", "exp10f", "fmaf", "fma", "scalbnf", "copysignf", "finitef",
        "isnanf", "isnan"} | HOST_PRESENTATION
GAME_NEVER = MATH | {"qsort", "bsearch", "qsort_r", "qsort_s", "bsearch_s"}
NEVER = {"rand", "srand", "random", "srandom", "rand_r", "drand48", "srand48", "setlocale", "fesetround", "fesetenv",
         "_controlfp", "_control87", "_fpreset", "__control87_2", "_controlfp_s"}

BAD_INSN = [
    ("approximation", re.compile(r"^v?(rcp|rsqrt)(ss|ps|14ss|14ps|14sd|14pd|28ss|28ps|28sd|28pd)$")),
    ("fma", re.compile(r"^vf(n?m(add|sub)|maddsub|msubadd)")),
    ("x87 transcendental", re.compile(r"^f(sin|cos|sincos|ptan|patan|2xm1|yl2x|yl2xp1)$")),
    ("x87 arithmetic", re.compile(r"^(fi?(add|sub|subr|mul|div|divr)[psl]?|fsqrt|fprem1?|fscale|fxtract)$")),
]
FUNC_RE = re.compile(r"^([0-9a-f]+) <(.+)>:$")
INSN_RE = re.compile(r"^\s+[0-9a-f]+:\s+(?:[0-9a-f]{2} )*\s*([a-z][a-z0-9.]*)\b(.*)$")
RELOC_RE = re.compile(r"^\s+[0-9a-f]+:\s+(R_386_\w+|IMAGE_REL_I386_\w+)\s+(\S+)")
CALL_RE = re.compile(r"<([^>+]+)(?:\+0x[0-9a-f]+)?>")


def run(cmd):
    return subprocess.run(cmd, capture_output=True, text=True, errors="replace").stdout


def plain(name: str, target: str) -> str:
    """The C name of a symbol: COFF i386 decorates cdecl names with one leading '_' (and imports with __imp_)."""
    if target == "win32":
        if name.startswith("__imp_"):
            name = name[6:]
        if name.startswith("_"):
            name = name[1:]
    return name


def objects(out: Path, target: str) -> dict:
    """{object path: origin} for the target's objects of OUT."""
    res = {}
    if target == "linux":
        game, host, extra = out / "hc/obj", out / "host", [out / "hostdata/hostdata.o", out / "vutext.o"]
        mp = out / "mpeg2/linux"
        cr = out / "crypto/linux"
    else:
        game, host, extra = out / "win/obj", out / "win/host", [out / "win/hostdata_coff.o", out / "win/vutext_coff.o"]
        mp = out / "mpeg2/win32"
        cr = out / "crypto/win32"
    for o in sorted(game.glob("*.o")):
        res[o] = "game"
    for o in sorted(host.glob("*.o")):
        res[o] = "pc" if o.name.startswith("pc_") else "host"
    for o in sorted(mp.glob("*.o")):
        res[o] = "mpeg2"
    for o in sorted(cr.glob("*.o")):
        res[o] = "crypto"
    for o in extra:
        if o.exists():
            res[o] = "data"
    return res


def scan_object(o: Path):
    """-> (defined names, [(function, referenced name)]) of one object."""
    defined = {ln.split()[-1] for ln in run([NM, "--defined-only", str(o)]).splitlines() if len(ln.split()) >= 2}
    refs, func = [], "?"
    for ln in run([OBJDUMP, "-dr", "--no-show-raw-insn", str(o)]).splitlines():
        m = FUNC_RE.match(ln)
        if m:
            func = m.group(2)
            continue
        m = RELOC_RE.match(ln)
        if m:
            refs.append((func, m.group(2)))
    sect = None
    for ln in run([OBJDUMP, "-r", str(o)]).splitlines():
        if ln.startswith("RELOCATION RECORDS FOR ["):
            sect = ln[24:-2]
            continue
        parts = ln.split()
        if sect and len(parts) >= 3 and parts[0] != "OFFSET" and not sect.startswith(
                (".text", ".eh_frame", ".debug", ".pdata", ".xdata")):
            refs.append((f"(data {sect})", parts[2]))
    return defined, refs


def disassemble(exe: Path):
    """-> {function: [(category, mnemonic)]} of the binary's banned instructions, {function: set(callees)}."""
    bad, calls, func = collections.defaultdict(list), collections.defaultdict(set), "?"
    p = subprocess.Popen([OBJDUMP, "-d", "--no-show-raw-insn", str(exe)], stdout=subprocess.PIPE, text=True,
                         errors="replace")
    for ln in p.stdout:
        if ln[:1] in "0123456789abcdef" and ln.rstrip().endswith(">:"):
            m = FUNC_RE.match(ln.rstrip())
            if m:
                func = m.group(2)
            continue
        m = INSN_RE.match(ln)
        if not m:
            continue
        mn = m.group(1)
        if mn.startswith(("call", "jmp")):
            c = CALL_RE.search(m.group(2))
            if c:
                calls[func].add(c.group(1).split("@")[0])
        elif mn[0] in "fvr":
            for cat, rx in BAD_INSN:
                if rx.match(mn):
                    bad[func].append((cat, mn))
                    break
    p.wait()
    return bad, calls


def category(name: str) -> str:
    """never (no code of ours), allow (game code too), presentation (HOST_PRESENTATION: host/ and pc/ only), game-only
    (math or sorting no library may supply: the game brings its own), other (the OS side; host/ and pc/ only)."""
    if name in NEVER:
        return "never"
    if name in ALLOW:
        return "allow"
    if name in HOST_PRESENTATION:
        return "presentation"
    return "game-only" if name in GAME_NEVER else "other"


def allowed(origin: str, name: str, funcs: list) -> bool:
    """May ORIGIN's code (game / host / pc) take NAME from a library (FUNCS: its functions that do)?"""
    cat = category(name)
    if origin == "game":
        return cat == "allow" or all((name, f) in GAME_PRESENTATION for f in funcs)
    return cat in ("allow", "presentation", "other")


def audit(out: Path, target: str, jobs: int, log):
    """-> (findings, {lib name: {origin: [(object, function)]}}, imports) of one binary."""
    exe = out / ("ssx3_host" if target == "linux" else "ssx3_host.exe")
    if not exe.exists():
        return [f"{target}: no binary {exe}"], {}, set()
    objs = objects(out, target)
    with ThreadPoolExecutor(jobs) as ex:
        scanned = dict(zip(objs, ex.map(scan_object, objs)))
    ours, origin_of = set(), {}
    for o, (defined, _) in scanned.items():
        ours |= defined
        for d in defined:
            origin_of.setdefault(d, objs[o])
    aliases = out / "aliases.ld"
    if aliases.exists():
        ours |= set(re.findall(r"PROVIDE\((\S+) =", aliases.read_text()))
    uses = collections.defaultdict(lambda: collections.defaultdict(set))
    for o, (_, refs) in scanned.items():
        for func, sym in refs:
            if sym in ours or sym.startswith(".") or "$" in sym[:2]:
                continue
            uses[plain(sym, target)][objs[o]].add((o.name.split(".")[0], plain(func, target)))
    findings = []
    for name, by in sorted(uses.items()):
        cat = category(name)
        for origin, sites in by.items():
            if origin in ("data", "mpeg2"):
                continue
            fn = sorted({f for _, f in sites})
            if not allowed(origin, name, fn):
                findings.append(f"{target}: {origin} code uses {name} ({cat}): {', '.join(fn[:4])}"
                                + (f" +{len(fn) - 4}" if len(fn) > 4 else ""))
    bad, calls = disassemble(exe)
    game_lib = {plain(c, target) for f, cs in calls.items() if origin_of.get(f) == "game" for c in cs if c not in ours}
    for func, insns in sorted(bad.items()):
        org = origin_of.get(func)
        kinds = sorted({f"{c} {m}" for c, m in insns})
        if org in ("game", "host", "pc", "crypto"):
            findings.append(f"{target}: {org} function {plain(func, target)}: {', '.join(kinds[:4])}")
        elif org is None and plain(func, target) in game_lib:
            findings.append(f"{target}: library {plain(func, target)} (called by game code): {', '.join(kinds[:4])}")
    # online N3A: crypto stays out of the simulation (no game function calls Monocypher)
    for f, cs in sorted(calls.items()):
        if origin_of.get(f) == "game":
            for c in sorted({c for c in cs if origin_of.get(c) == "crypto"}):
                findings.append(f"{target}: game function {plain(f, target)} calls crypto {plain(c, target)}")
    if target == "linux":
        imports = {ln.split()[-1].split("@")[0] for ln in run([NM, "-D", "--undefined-only", str(exe)]).splitlines()
                   if ln.strip()}
    else:
        imports = set(re.findall(r"Symbol: (\S+)", run([str(DEPS / "llvm-mingw/bin/llvm-readobj"),
                                                       "--coff-imports", str(exe)])))
    for name in sorted(imports & (NEVER | (GAME_NEVER - HOST_PRESENTATION))):
        findings.append(f"{target}: the binary imports {name}")
    log(f"{target}: {len(objs)} objects, {len(uses)} library names used, {len(imports)} imports, "
        f"{sum(len(v) for k, v in bad.items() if origin_of.get(k) in ('game', 'host', 'pc', 'crypto'))} banned "
        f"instructions in our code, {len(findings)} findings")
    return findings, uses, imports


def report(path: Path, results: dict):
    names = sorted({n for _, uses, _ in results.values() for n in uses})
    lines = ["| Name | Category | " + " | ".join(f"{t} callers (origin: functions)" for t in results) + " |",
             "|---|---|" + "---|" * len(results)]
    for n in names:
        cells = []
        for t, (_, uses, _) in results.items():
            by = uses.get(n, {})
            cells.append("; ".join(f"{org}: " + ", ".join(sorted({f for _, f in s})[:6])
                                   + (f" +{len({f for _, f in s}) - 6}" if len({f for _, f in s}) > 6 else "")
                                   for org, s in sorted(by.items())) or "-")
        lines.append(f"| `{n}` | {category(n)} | " + " | ".join(cells) + " |")
    path.write_text("\n".join(lines) + "\n")


def main():
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("out", type=Path)
    ap.add_argument("--target", choices=("linux", "win32", "both"), default="both")
    ap.add_argument("--report", type=Path)
    ap.add_argument("--jobs", type=int, default=16)
    ap.add_argument("--quiet", action="store_true")
    a = ap.parse_args()
    log = (lambda s: None) if a.quiet else (lambda s: print(s, flush=True))
    targets = ("linux", "win32") if a.target == "both" else (a.target,)
    results = {t: audit(a.out, t, a.jobs, log) for t in targets}
    if a.report:
        report(a.report, results)
    findings = [f for fs, _, _ in results.values() for f in fs]
    for f in findings:
        print("FINDING: " + f)
    print(f"determinism audit: {'FAIL' if findings else 'OK'} ({', '.join(targets)}; {len(findings)} findings)")
    sys.exit(1 if findings else 0)


if __name__ == "__main__":
    main()
