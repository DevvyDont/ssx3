#!/usr/bin/env python3
"""Host build step 0 probe: compile every fork unit for the 32-bit x86 host and count what compiles (PLATFORM.md).

    python3 tools/pc/host_compile.py [--rev REV | --worktree] [--jobs N] [--out DIR] [--units PREFIX ...]

Unlike host_parse.py (libclang, parse only), this runs clang with code generation, so the x86 assembler also sees
the inline asm: MIPS instruction text with no operands passes the parser but not the assembler.

The sources come from a snapshot (`git archive REV`, default HEAD) so an agent's edits in progress don't mix in;
--worktree compiles the fork's working tree instead. Objects and per-unit .err files go to DIR (scratch).
Flags: clang -m32 -malign-double -msse2 -mfpmath=sse -ffp-contract=off -O0, -DSKIP_ASM -DHOST, gnu++98 / gnu89,
-fno-strict-aliasing -fwrapv. --opt 2 (docs/port/O2.md): -O2 instead of -O0, with -fno-delete-null-pointer-checks
(and the two above); --o0-units FILE keeps the units it lists (src-relative paths, '#' comments) at -O0. --cc pinned:
llvm-mingw's clang (tools/pc/fetch_deps.sh) for i386-pc-linux-gnu instead of the system clang.
Prints units OK / failing, the failing units that fail only in shared headers, and distinct errors by kind.
"""
import argparse
import collections
import os
import re
import shutil
import sys
import subprocess
import tempfile
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

sys.path.insert(0, str(Path(__file__).absolute().parent))
from paths import DEPS, FORK  # noqa: E402  (tools/pc/paths.py)
import retail_names as rn  # noqa: E402
SSX3 = FORK
# no include/gcc: those are the PS2 compiler's headers (a local stdint.h); the host uses clang's own
# SSE scalar float, no FMA contraction: IEEE single precision with no x87 80-bit intermediates, so results don't
# depend on register pressure (VU0_MICRO.md, PLATFORM.md item 4)
FLAGS = ["-m32", "-malign-double", "-msse2", "-mfpmath=sse", "-ffp-contract=off", "-fno-pic", "-O0", "-c",
         "-DSKIP_ASM", "-DHOST", "-Iinclude", "-isystem", "include/sdk/ee", "-w", "-ferror-limit=0",
         "-fno-strict-aliasing", "-fwrapv"]
BASE_FLAGS = FLAGS      # -O0: FLAGS before set_toolchain
# --cc (set_toolchain): the compiler. "system": the PATH's clang (Ubuntu 24.04: clang 18); "pinned": the clang of
# llvm-mingw (the Windows build's, one LLVM release for both targets), for i386 Linux with the system's 32-bit
# sysroot (gcc-multilib's crt files, libgcc, libstdc++ and glibc headers)
PINNED = DEPS / "llvm-mingw/bin/clang"
CLANG = ["clang"]
# clang 23 makes this warning an error in C; clang 18 warns (-w silences it): 3 C units pass a mistyped pointer, as
# host_win32.GAME_FLAGS has it
PINNED_FLAGS = ["-Wno-error=incompatible-pointer-types"]
# --opt 2: -O2 with the flags decompiled code needs (docs/port/O2.md): no type-based alias analysis (the game reads
# one object through pointers of several types), wrapping signed arithmetic, null checks kept; and no wcslen made of
# a 16-bit string loop (Windows' wchar_t): the C runtime under game code (determinism_audit)
OPT2 = ["-O2", "-fno-strict-aliasing", "-fwrapv", "-fno-delete-null-pointer-checks", "-fno-builtin-wcslen"]
# host_build --frame-pointers: added to OPT2 (-O0 keeps every frame pointer already): crash backtraces and the thread
# dump walk the frame-pointer chain (docs/port/O2.md section 8)
FRAME_POINTERS = ["-fno-omit-frame-pointer", "-DSSX3_FRAME_POINTERS=1"]
O0_UNITS = set()        # --o0-units: units compiled at -O0 in an -O2 build
# set_toolchain: True when the compiler does not extend small return values itself (clang 23, or -O2): the game
# units then go through LLVM IR and host_win32.widen_returns (widened)
WIDEN = False
WEAK = set()            # set_toolchain: the names `weaken` gives weak linkage at -O2
# the code generation flags the IR step of `widened` repeats (the IR keeps the target features, not the PIC model)
IR_FLAGS = {"-m32", "-msse2", "-mfpmath=sse", "-ffp-contract=off", "-fno-pic"}


def set_toolchain(cc: str = "system", opt: int = 0, o0_units: Path = None, weak: Path = None, extra: list = ()):
    """Selects the compiler (--cc) and the optimisation level (--opt) for compile_one, here and in host_build."""
    global CLANG, FLAGS, O0_UNITS, BASE_FLAGS, WIDEN, WEAK
    CLANG = ["clang"] if cc == "system" else [str(PINNED), "--target=i386-pc-linux-gnu"]
    if cc == "pinned" and PINNED_FLAGS[0] not in BASE_FLAGS:
        BASE_FLAGS = BASE_FLAGS + PINNED_FLAGS
    BASE_FLAGS = BASE_FLAGS + [f for f in extra if f not in BASE_FLAGS]
    FLAGS = opt_flags(BASE_FLAGS, opt)
    WIDEN = cc == "pinned" or opt != 0
    WEAK = set(weak.read_text().split()) if weak else set()
    O0_UNITS = set()
    for ln in (o0_units.read_text().splitlines() if o0_units else []):
        ln = ln.split("#")[0].strip()
        if ln:
            O0_UNITS.add(ln if ln.startswith("src/") else "src/" + ln)


def opt_flags(flags: list, opt: int) -> list:
    """FLAGS (with -O0) at --opt OPT: -O0 left as it is, or replaced by OPT2 (its flags not already in FLAGS)."""
    if opt == 0:
        return list(flags)
    i = flags.index("-O0")
    return flags[:i] + [f for f in OPT2 if f not in flags] + flags[i + 1:]


def unit_flags(unit: str) -> list:
    """FLAGS for UNIT: -O0 for the --o0-units of an -O2 build."""
    return BASE_FLAGS if unit in O0_UNITS else FLAGS


ERR = re.compile(r"^(.+?):(\d+):\d+: error: (.*)$")


def weaken(text: str, names: set) -> str:
    """-O2: the definitions of NAMES (link names) get weak linkage in the IR, before the optimiser runs, so no caller
    in the unit inlines them or optimises with their body: host/replaced_functions.txt's functions (replace_game
    weakens their objects only after the compile, and the link takes host/'s) and the sound seam's (the link wraps
    every call, pc/net/sndseam_table.inc). host_win32.ir_fix does the same for the Windows objects."""
    import host_win32 as hw
    out = []
    for ln in text.split("\n"):
        if ln.startswith("define "):
            k = hw._decl_kind(ln)
            if k and hw._unq(k[1]).lstrip("\x01") in names and ln.split()[1] not in hw._LINKAGE:
                ln = "define weak " + ln[len("define "):]
        out.append(ln)
    return "\n".join(out)


_EXTCONST = re.compile(r"^(@\S+ = external (?:[a-z_]+ )*?)constant ")


def unconst(text: str) -> str:
    """-O2 (docs/port/O2.md, "Writes to const objects"): the declarations of other units' objects as `constant` (C
    `extern const`) become plain globals. The decompiled code writes some objects it declares const, through a cast
    (the random generators' states BXrandom / AIrandom, cGFFinishlineState_update_kVelocityStopThresholdCPS) or in
    another unit (the const-with-dynamic-initializer pattern, set by a __sti__ function): writing a const object is
    undefined, and at -O2 the optimiser drops such stores (the AI's generator never advanced). The unit's own
    constants (string literals, tables it defines) stay constant."""
    return "\n".join(_EXTCONST.sub(r"\1global ", ln) if ln.startswith("@") else ln for ln in text.split("\n"))


_WEAKDEF = re.compile(r"^define (?:weak|weak_odr|linkonce|linkonce_odr) .*?(#\d+)")


def no_weak_jump_tables(text: str) -> str:
    """-O2 (docs/port/O2.md, "Jump tables in .text"): the functions a linker may replace (weak: the replaced and seam
    functions after `weaken`, the inline functions' linkonce_odr copies) get no jump tables. LLVM puts a weak
    function's jump table in the function's own section, .text, and determinism_audit then disassembles the table's
    addresses as instructions (an x87 `fidivs` in cSSXAudio::PlayScriptSpeechEvent). Their switches become compare
    trees; the other functions keep their tables in .rodata / .rdata."""
    out = []
    for ln in text.split("\n"):
        m = _WEAKDEF.match(ln) if ln.startswith("define ") else None
        out.append(ln[:m.end(1)] + ' "no-jump-tables"="true"' + ln[m.end(1):] if m else ln)
    return "\n".join(out)


_OVERALIGN = re.compile(r"\balign (16|32|64|128)\b")


def cap_align(text: str) -> str:
    """-O2 (docs/port/O2.md, "Over-aligned view types"): the alignment the optimiser may assume of an access is at
    most 8, the largest natural alignment of the i386 host (double, long long with -malign-double). The decompiled
    code declares ~200 types `__attribute__((aligned(16)))` (vectors, views of retail data) and some of their
    objects are not 16-aligned (a vector at an 8-aligned retail address, constructed in place): at -O0 clang
    accesses them a float at a time, at -O2 it merges the accesses into aligned SSE moves (movaps), which fault
    there. Capped: the `align` of loads, stores, pointer parameters and returns, call sites, memcpy / memset
    operands and external declarations. Kept: what this unit allocates (allocas, global definitions), so objects
    keep their alignment; only the assumption about other objects goes (unaligned moves: the same speed on aligned
    data)."""
    out = []
    for ln in text.split("\n"):
        s = ln.lstrip()
        keep = (" = alloca " in ln
                or (s.startswith("@") and " external " not in s.split(" = ", 1)[-1][:40]
                    and not s.split(" = ", 1)[-1].lstrip().startswith("extern")))
        out.append(ln if keep or "align " not in ln else _OVERALIGN.sub("align 8", ln))
    return "\n".join(out)


_ABI_DEF = re.compile(r'^define\s[^@]*?@("[^"]+"|[\w.$]+)\((.*)\)[^)]*\{')
_ABI_CALL = re.compile(r'(?:call|invoke)\s[^@]*?@("[^"]+"|[\w.$]+)\((.*?)\)(?:\s+#\d+|\s+to\s|$|\s*,\s*!)')
_ABI_ATTR = re.compile(r"\b(byval|sret|inalloca|preallocated|inreg)\b")
ABI_MARK = "-O2 ABI mismatch"         # widened's warning in a unit's .err; host_build.o2_gate refuses the build


def _ir_args(args: str) -> list:
    """The top-level comma-separated items of an IR parameter or argument list."""
    out, depth, cur = [], 0, ""
    for ch in args:
        depth += (ch in "([{<") - (ch in ")]}>")
        if ch == "," and depth == 0:
            out.append(cur.strip())
            cur = ""
        else:
            cur += ch
    return out + ([cur.strip()] if cur.strip() else [])


def abi_mismatches(text: str) -> list:
    """-O2 (docs/port/O2.md, "Two declarations of one function"): the calls in a module to a function the module
    defines, through the definition's IR types but with other ABI attributes (byval, sret, inalloca, preallocated,
    inreg). The PORT pattern of a second declaration under an asm label (a by-value record where the definition
    takes a pointer) does this: the IR types match (`ptr`), so the optimiser treats the call as direct and inlines
    the definition, which then reads the record's address as the value. A call whose IR types differ stays an
    opaque call (lowered as the caller declares it) and is not reported. Returns 'NAME: call ARGS / definition
    PARAMS' lines."""
    def sig(items):
        return [(x.split()[0] if x.split() else "", tuple(_ABI_ATTR.findall(x))) for x in items]
    defs, out = {}, []
    for ln in text.split("\n"):
        m = _ABI_DEF.match(ln)
        if m and "..." not in m.group(2):
            defs[m.group(1)] = sig(_ir_args(m.group(2)))
    for ln in text.split("\n"):
        if " call " not in ln and " invoke " not in ln:
            continue
        for m in _ABI_CALL.finditer(ln):
            d = defs.get(m.group(1))
            c = sig(_ir_args(m.group(2))) if d else None
            if d and [t for t, _ in c] == [t for t, _ in d] and c != d:
                line = f"{m.group(1).strip(chr(34))}: call {[a for _, a in c]} / definition {[a for _, a in d]}"
                out += [line] if line not in out else []
    return out


def widened(cmd: list, obj: Path, cwd=None, weak: set = frozenset()) -> subprocess.CompletedProcess:
    """Runs the compile CMD (... -c SRC -o OBJ) through LLVM IR with host_win32.widen_returns: the functions returning
    a bool, char or short extend it to 32 bits, as clang 18 does at -O0 and neither clang 23 nor clang 18 at -O2 do
    (host_win32's docstring, part 3; docs/port/O2.md). At -O2 the IR is made without the optimiser's passes, which
    then run on the widened IR, after cap_align and `weaken` (WEAK: game units only). The game's members get
    their retail names here (retail_names.py)."""
    import host_win32 as hw
    o2 = "-O2" in cmd
    ll = obj.with_suffix(".ll")
    emit = [x for x in cmd if x != "-c"] + ["-S", "-emit-llvm"] + (["-Xclang", "-disable-llvm-passes"] if o2 else [])
    emit[emit.index("-o") + 1] = str(ll)
    r = subprocess.run(emit, cwd=cwd, capture_output=True, text=True)
    if r.returncode:
        return r
    text = hw.widen_returns(rn.ir(ll.read_text()))
    bad = "".join(f"warning: {ABI_MARK}: {b}\n" for b in abi_mismatches(text)) if o2 else ""
    ll.write_text(no_weak_jump_tables(weaken(cap_align(unconst(text)), weak)) if o2 else text)
    mach = [x for x in cmd[1:] if x in IR_FLAGS or x.startswith("--target=")]
    r2 = subprocess.run(cmd[:1] + mach + ["-O2" if o2 else "-O0", "-c", "-x", "ir", str(ll), "-o", str(obj)],
                        capture_output=True, text=True)
    ll.unlink()
    r2.stderr = r.stderr + bad + r2.stderr
    return r2


def compile_one(tree: Path, out: Path, unit: str):
    lang = ["-x", "c++", "-std=gnu++98"] if unit.endswith(".cpp") else ["-x", "c", "-std=gnu89"]
    obj = out / (unit.replace("/", "_") + ".o")
    cmd = CLANG + unit_flags(unit) + lang + [f"-I{Path(unit).parent}", unit, "-o", str(obj)]
    if WIDEN:
        r = widened(cmd, obj, tree, WEAK)
    else:
        r = subprocess.run(cmd, cwd=tree, capture_output=True, text=True)
        if r.returncode == 0:
            rn.rename_object(obj)
    errs = [m.groups() for m in map(ERR.match, r.stderr.splitlines()) if m]
    (out / (obj.name + ".err")).write_text(r.stderr)
    return unit, r.returncode == 0, errs


def kind(msg: str) -> str:
    if re.search(r"asm|register name|mnemonic|constraint|clobber", msg):
        return "inline asm"
    if re.search(r"array size is negative|negative size", msg):
        return "layout check"
    return re.sub(r"'[^']*'", "'X'", msg)[:70]


def main():
    global OPT2
    ap = argparse.ArgumentParser()
    ap.add_argument("--rev", default="HEAD")
    ap.add_argument("--worktree", action="store_true")
    ap.add_argument("--jobs", type=int, default=8)
    ap.add_argument("--out", type=Path, default=Path(tempfile.gettempdir()) / "host_compile")
    ap.add_argument("--units", nargs="*")
    ap.add_argument("--cc", choices=("system", "pinned"), default="system")
    ap.add_argument("--opt", type=int, choices=(0, 2), default=0)
    ap.add_argument("--o0-units", type=Path)
    ap.add_argument("--weak", type=Path, help="--opt 2: a file of function names to weaken in the IR (weaken)")
    ap.add_argument("--cflag", action="append", default=[], help="an extra flag for every unit (a diagnosis)")
    ap.add_argument("--frame-pointers", action="store_true", help="--opt 2: -fno-omit-frame-pointer (FRAME_POINTERS)")
    a = ap.parse_args()
    if a.frame_pointers:
        OPT2 = OPT2 + FRAME_POINTERS
    set_toolchain(a.cc, a.opt, a.o0_units, a.weak, a.cflag)
    out = a.out.resolve()
    if out.exists():
        shutil.rmtree(out)
    (out / "obj").mkdir(parents=True)
    if a.worktree:
        tree = SSX3
    else:
        tree = out / "tree"
        tree.mkdir()
        arc = subprocess.run(["git", "archive", a.rev, "src", "include"], cwd=SSX3, capture_output=True, check=True)
        subprocess.run(["tar", "-x", "-C", str(tree)], input=arc.stdout, check=True)
    units = sorted(str(p.relative_to(tree)) for p in (tree / "src").rglob("*") if p.suffix in (".c", ".cpp"))
    if a.units:
        units = [u for u in units if any(u[len("src/"):].startswith(x) for x in a.units)]
    with ThreadPoolExecutor(a.jobs) as ex:
        res = list(ex.map(lambda u: compile_one(tree, out / "obj", u), units))
    ok = [u for u, good, _ in res if good]
    bad = [(u, e) for u, good, e in res if not good]
    header_only = [u for u, e in bad if e and all(f.startswith("include/") for f, _, _ in e)]
    distinct = {(f, l, m) for _, e in bad for f, l, m in e}
    tally = collections.Counter(kind(m) for _, _, m in distinct)
    headers = collections.Counter(f"{f}:{l}" for u, e in bad if u in header_only for f, l, _ in set(e))
    print(f"host compile ({'worktree' if a.worktree else a.rev}): {len(ok)} / {len(units)} units compile; "
          f"{len(bad)} fail, {len(header_only)} of them only in shared headers; {len(distinct)} distinct errors")
    for k, n in tally.most_common(12):
        print(f"  {n:5} {k}")
    if headers:
        print("  header lines blocking the most units:", ", ".join(f"{h} ({n})" for h, n in headers.most_common(6)))
    (out / "failing.txt").write_text("".join(f"{u}\t{len(e)}\n" for u, e in bad))
    print(f"objects, .err files and failing.txt in {out}")


if __name__ == "__main__":
    main()
