#!/usr/bin/env python3
"""The Windows host target (port layer P1, docs/port/WIN32.md): helpers for host_build.py --target win32.

The target is i686-w64-mingw32 with llvm-mingw (tools/pc/fetch_deps.sh). Two things differ from the Linux i386
host build at the object level, and this module handles both:

1. Symbol names. i686 COFF prefixes every C / C++ name with '_' (C `foo` -> `_foo`, Itanium `_Z...` -> `__Z...`),
   but an asm label (`f() __asm__("name")`, 17,780 in the game) is taken verbatim, and clang has no
   -fno-leading-underscore. So the game units go through LLVM IR: `ir_fix` turns each asm-label global
   (`@"\\01name"`) into the plain global `name`, merging it with a same-named C global of the unit (a declaration of
   one and the definition of the other, as the ELF assembler merges them), so every game symbol is '_' + its ELF
   name. The same pass applies host_build's stale-name renames and weakens the replaced functions
   (host/replaced_functions.txt). Host code (host/) is compiled directly: it includes the mingw headers, whose own
   asm labels already carry the prefix.
2. Member functions. On i686 Windows a non-variadic C++ member is __thiscall (`this` in ecx, the callee pops), and
   ~2,500 game symbols are bound both as members and as `extern "C" f(cX* self, ...)` free functions (cc_check.py:
   11,694 direct calls, vtable slots, member pointers). Until the source has real member calls everywhere,
   `cdecl_members` gives the game's (and host/'s game-facing C++) members the cdecl convention in the IR: `this` is the
   first stack argument, as on the Linux i386 host, so both bindings of a symbol agree. Code that calls C++ members
   compiled elsewhere (libc++, COM) must not go through it: cc_check --residual lists any such call.
3. Small return values. A `bool` / `char` / `short` result is `zeroext` / `signext` i1 / i8 / i16 in the IR; clang 18
   (the Linux host build's) widens it to 32 bits in the callee (movzbl %al, %eax), clang 23 (llvm-mingw's) sets only
   %al / %ax, on every x86 target. ~500 game call sites read such a result as `int` (sigcheck: def i1, call i32: a
   bool function bound as int-returning), and with clang 23 they see the garbage upper bits: cListNode::isSentinel
   read that way stopped cUIStateStack::updateLoop from ever running the start screen's memory card state.
   `widen_returns` restores clang 18's behaviour: such definitions return i32, extended (zext / sext) before `ret`.
4. Assembler dialect. `coff_asm` rewrites the GNU-as text host_build and gen_hostdata generate for ELF (hostdata.s,
   vutext.s, the PROVIDE aliases) for COFF: '_' on every symbol, no .type / .size / .note.GNU-stack, .rodata ->
   .rdata.
5. The memory layout (docs/port/WIN32.md, "Memory layout"). The game arena lies at 0x01400000-0x08000000 as on Linux
   (round MEM1; 0x04000000 before, round B1; 0x01000000 before that), inside the image: host/plat/mem.c defines a
   zero-filled array, gArenaImage (127 MB, no file bytes), the last of the image's .bss (round AV3: the section
   `.bss$~arena`, which lld merges into .data after every other .bss; until then a section `.arena` of its own), so
   the image (IMAGE_BASE) holds the range from process creation, before the loader's stacks and heaps can take it,
   and the game's .data / .bss stay below the arena (MEMSYS_validaddress wants game memory below 128 MB).
   `check_layout` fails the link when the array no longer covers the range or is not the end of its section;
   tools/pc/layout_check.py (full_check) when it starts less than 2 MB below the arena.
"""
import re
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).absolute().parent))
from paths import DEPS  # noqa: E402  (tools/pc/paths.py)
MINGW = DEPS / "llvm-mingw/bin"
TRIPLE = "i686-w64-mingw32"
CC = str(MINGW / f"{TRIPLE}-clang")
CXX = str(MINGW / f"{TRIPLE}-clang++")
NM = str(MINGW / "llvm-nm")
OBJDUMP = str(MINGW / "llvm-objdump")
# The Linux host's flags (host_compile.FLAGS) for i686-w64-mingw32:
# - no -m32 (the triple), no -malign-double: the target already 8-aligns double and int64 in records, as the EE does;
#   -malign-double would only raise long double (unused by the game) to 8 and part it from the mingw CRT's ABI.
# - -fno-pic dropped: COFF code has no PIC model (absolute addresses, base relocations).
# - -fno-auto-import: no .refptr indirection for external data (everything links statically into one image).
# - wchar_t is 2 bytes (the target's; the game's only wchar_t is newlib's, a dropped unit) and long double 12 / 4.
# - -mno-ms-bitfields: the driver defaults to MS bit-field layout on windows-gnu (a bit-field's whole unit is taken,
#   so `unsigned x:1; ...; char c` puts c 3 bytes later); the EE's (and Linux's) GCC layout is the game's, and 15 units'
#   CHECK_OFFSETs fail without it (cBEPlayerDB). Host code too: it shares the game's headers.
# - -Wno-error=incompatible-pointer-types: clang 23 makes it an error in C; clang 18 (the Linux host) warns, and -w
#   silences it there (3 C units pass a mistyped pointer).
GAME_FLAGS = ["-msse2", "-mfpmath=sse", "-ffp-contract=off", "-fno-auto-import", "-mno-ms-bitfields", "-O0", "-g",
              "-DSKIP_ASM", "-DHOST", "-Iinclude", "-w", "-Wno-error=incompatible-pointer-types",
              "-fno-strict-aliasing", "-fwrapv"]
GAME_FLAGS_O0 = GAME_FLAGS      # host_build --opt 2 changes GAME_FLAGS; its --o0-units keep these
# SDL3 (tools/pc/fetch_deps.sh; PORT_LAYER.md decision 3): plat/window's window and events. Linked through its
# import library: SDL3.dll goes next to the .exe (host_build copies it into OUT; never into git).
SDL3 = DEPS / "SDL3" / TRIPLE
SDL3_DLL = SDL3 / "bin/SDL3.dll"
# libmpeg2 0.5.1 (tools/pc/fetch_deps.sh; docs/port/MOVIES.md): the movies' MPEG-2 decoder, compiled from its pinned
# source for each target (host_build.mpeg2_objects, at -O2: the game's -O0 would slow the decode). host/ sees its
# header and HOST_MPEG2; without it, plat/movie builds as the null movie.
MPEG2 = DEPS / "libmpeg2"
MPEG2_SRCS = ["alloc", "cpu_accel", "cpu_state", "decode", "header", "idct", "motion_comp", "slice"]
MPEG2_FLAGS = ["-isystem", str(MPEG2 / "include"), "-DHOST_MPEG2=1"] if (MPEG2 / "include/mpeg2.h").exists() else []
# Round D2 (docs/port/AA.md; tools/pc/fetch_deps.sh): AMD's FSR 1 shader headers, compiled into host/gfx/fsr1.cpp
# (#embed; HOST_FSR1); without them FSR 1 and sharpening are unavailable. The DLSS SDK: host_build.win32_dlss links
# NVIDIA's NGX static library into ssx3_dlss.exe (x86_64: NGX is 64-bit only), never into the game.
# Monocypher 4.0.3 (tools/pc/fetch_deps.sh; docs/online/TOKENS.md): online round N3A's connect tokens and sealed
# packets, compiled from its pinned source for each target at -O2 (host_build.crypto_objects). pc/net sees its header
# and HOST_MONOCYPHER; without it the online session has no secure mode (a key file or a token is refused).
MONO = DEPS / "monocypher"
MONO_FLAGS = ["-isystem", str(MONO / "src"), "-DHOST_MONOCYPHER=1"] if (MONO / "src/monocypher.h").exists() else []
FSR1 = DEPS / "fsr1"
FSR1_FLAGS = [f"--embed-dir={FSR1 / 'ffx-fsr'}", "-DHOST_FSR1=1"] if (FSR1 / "ffx-fsr/ffx_fsr1.h").exists() else []
DLSS = DEPS / "dlss"
CC64 = str(MINGW / "x86_64-w64-mingw32-clang")
CXX64 = str(MINGW / "x86_64-w64-mingw32-clang++")
AR = str(MINGW / "llvm-ar")
HOST_FLAGS = ["-msse2", "-mfpmath=sse", "-ffp-contract=off", "-fno-auto-import", "-mno-ms-bitfields", "-O0", "-g",
              "-Wall", "-Wno-unused-function", "-isystem", str(SDL3 / "include")] + MPEG2_FLAGS + FSR1_FLAGS \
    + MONO_FLAGS
# The image: a fixed base (no ASLR: hostdata holds absolute pointers, the trap layer reserves fixed windows, and the
# image holds the game arena: part 5), 8 MB for the main thread's stack as on Linux, libc++ / libunwind / winpthreads
# linked in (a lone .exe). Large-address-aware (round N3D, docs/online/ROLLBACK.md section 14): on 64-bit Windows the
# 32-bit process has 4 GB of address space, not 2 (the host's own memory above 2 GB: the 3 GB address soak,
# SSX3_ADDR_SOAK). The base (both hosts; the Linux link takes it too): 0x100000, the PS2 executable's own address, 3 MB
# below the linkers' default 0x400000, for room below the game arena (round B2; host/plat/mem.c IMAGE_BASE, which sizes
# .arena; the loader's early allocations then take the free space below the image and after it: WIN32.md, "Memory
# layout").
IMAGE_BASE = 0x100000
ARENA = (0x01400000, 0x08000000)    # host/plat/mem.c's ARENA_BASE, ARENA_BASE + ARENA_SIZE
ARENA_SPAN = ARENA[1] - IMAGE_BASE  # host/plat/mem.c's ARENA_SPAN: gArenaImage's size
LINK = [CXX, "-fuse-ld=lld", "-static", "-Wl,--disable-dynamicbase", f"-Wl,--image-base,{IMAGE_BASE:#x}",
        "-Wl,--stack,0x800000", "-Wl,--large-address-aware", "-Wl,--error-limit=0", "-Wl,--disable-auto-import"]
# timeBeginPeriod (plat/wincrash.c), SDL3 (plat/window.c), D3D11 / DXGI (gfx/d3d11backend.cpp). Round AV
# (docs/port/ANTIVIRUS.md): no winpthreads (-lpthread): host/plat/winthread.c implements the POSIX threads the port
# uses on Win32's primitives; winpthreads' thread and scheduling objects imported SuspendThread, Get/SetThreadContext,
# OpenProcess and SetSystemTime with them (a new pthread function: add it there). Round DF (WIN32.md, "Imports"): the
# system DLLs the port used to load at run time (LoadLibrary + GetProcAddress, which weighs with antivirus
# heuristics) are linked: d3dcompiler_47 (gfx/: the shaders), dbghelp (plat/wincrash.c: the minidump; round AV3:
# development builds only, host_build.py leaves it out of a release, whose crash report is text only), gdi32
# (gfx/perfoverlay.cpp), winhttp (pc/hub/hubhttp.cpp), ole32 and shell32 (pc/hub/hubstore.cpp). SDL3.dll imports
# gdi32, ole32 and shell32 already; all are in every Windows 10. Round LT (docs/port/ANTIVIRUS.md 4): no crypt32 (the
# sign-in moved from DPAPI to Credential Manager: advapi32's Cred* calls).
# Round AV2 (docs/port/ANTIVIRUS.md 3): a release (host_build.py --build-id / --clean) is a GUI program: no console
# window, no console of its own when the SSX3+ launcher or Explorer starts it (mingw's CRT still calls main; the log
# tee gives stderr a descriptor first: host/plat/logfile.c). Development builds stay console programs (play.sh).
RELEASE_LINK = ["-Wl,--subsystem,windows"]
LIBS = ["-lwinmm", "-lws2_32", "-lbcrypt", str(SDL3 / "lib/libSDL3.dll.a"), "-ld3d11", "-ldxgi",
        "-ld3dcompiler_47", "-ldbghelp", "-lgdi32", "-lwinhttp", "-ladvapi32", "-lole32", "-lshell32"]
# Round DF (WIN32.md, "Resources"): the port's name (the user's choice, 2026-12-14), the one place to rename it: the
# exe's version information (ProductName, FileDescription, CompanyName) and, through host_build.py's SSX3_PRODUCT, the
# game window's title (host/plat/window.c). The icon is the logo in tools/pc/brand (its README). Where a "+"
# cannot go (identifiers, file names) the name is "SSX3Plus", in lowercase slugs "ssx3-plus"; the files and folders
# keep their names (ssx3.exe, %APPDATA%\SSX3).
PRODUCT = "SSX3+"
RC = str(MINGW / "llvm-rc")
# The application manifest: asInvoker (no elevation; no UAC file and registry virtualization), Windows 10's
# supportedOS. No DPI awareness: SDL3 sets per-monitor v2 itself when its video starts (WIN32.md, "Resources").
MANIFEST = """<?xml version="1.0" encoding="UTF-8" standalone="yes"?>
<assembly xmlns="urn:schemas-microsoft-com:asm.v1" manifestVersion="1.0">
  <trustInfo xmlns="urn:schemas-microsoft-com:asm.v3">
    <security>
      <requestedPrivileges>
        <requestedExecutionLevel level="asInvoker" uiAccess="false"/>
      </requestedPrivileges>
    </security>
  </trustInfo>
  <compatibility xmlns="urn:schemas-microsoft-com:compatibility.v1">
    <application>
      <supportedOS Id="{8e0f7a12-bfb3-4fe8-b9a5-48fd50a15a9a}"/>
    </application>
  </compatibility>
</assembly>
"""


def arena_start(exe: Path):
    """Round AV3: a PE image -> (its ImageBase, where its arena array starts, what is wrong or None). The arena is the
    end of the writable section that covers ARENA[0] (.data, with .bss merged in; `.arena` in images before round
    AV3), so it starts ARENA_SPAN before that section's end; with a COFF symbol table (an unstripped build) its
    `_gArenaImage` must be that address, or data follows the arena. (None, None, None): no section covers the arena
    (host/ trees before round W0, whose arena was a mapping at 0x08000000)."""
    import struct
    b = exe.read_bytes()
    pe, = struct.unpack_from("<I", b, 0x3C)
    nsec, = struct.unpack_from("<H", b, pe + 6)
    symtab, nsym = struct.unpack_from("<II", b, pe + 12)
    opt, = struct.unpack_from("<H", b, pe + 20)
    base, = struct.unpack_from("<I", b, pe + 24 + 28)
    secs = []
    for i in range(nsec):
        h = pe + 24 + opt + 40 * i
        name = b[h:h + 8].rstrip(b"\0")
        vsize, va = struct.unpack_from("<II", b, h + 8)
        chars, = struct.unpack_from("<I", b, h + 36)
        secs.append((name, base + va, base + va + vsize, chars))
        if name == b".arena":                               # before round AV3: the arena's own section
            return base, base + va, None
    for name, lo, hi, chars in secs:
        if lo <= ARENA[0] < hi and chars & 0x80000000:      # IMAGE_SCN_MEM_WRITE
            start = hi - ARENA_SPAN
            for k in range(nsym if symtab else 0):
                s = symtab + 18 * k
                if b[s:s + 4] == b"\0\0\0\0":
                    off, = struct.unpack_from("<I", b, s + 4)
                    sname = b[symtab + 18 * nsym + off:].split(b"\0", 1)[0]
                else:
                    sname = b[s:s + 8].rstrip(b"\0")
                if sname == b"_gArenaImage":
                    value, sec = struct.unpack_from("<Ih", b, s + 8)
                    at = secs[sec - 1][1] + value if 0 < sec <= len(secs) else None
                    if at != start:
                        return base, start, (f"the arena array _gArenaImage at {at:#x} is not the end of "
                                             f"{name.decode()} ({hi:#x}): data follows it (WIN32.md)")
                    break
            return base, start, None
    return base, None, None


def check_layout(exe: Path):
    """-> None when the PE image holds the game arena in its arena array (part 5), else what is wrong. An image
    without one (host/ trees before round W0, whose arena was a mapping at 0x08000000) passes."""
    base, lo, bad = arena_start(exe)
    if bad:
        return bad
    if lo is None:
        return None
    hi = lo + ARENA_SPAN
    if lo > ARENA[0] or hi < ARENA[1]:
        return (f"the image's arena {lo:#x}..{hi:#x} does not cover the game arena "
                f"{ARENA[0]:#x}..{ARENA[1]:#x} (image base, or code and data past the arena: WIN32.md)")
    return None


def resources(rdir: Path, version: str, build_id: str) -> tuple:
    """Round DF (WIN32.md, "Resources"): the exe's resources in RDIR: the icon (win_icon.py from the logo in
    tools/pc/brand, packed again when the script or the art changes), the manifest (MANIFEST) and the version
    information (PRODUCT; FILEVERSION from tools/pc/VERSION's MAJOR.MINOR.PATCH, the strings' FileVersion /
    ProductVersion the build's id), compiled by llvm-rc into RDIR/ssx3.res, which lld links.
    -> (the .res, None) or (None, what failed)"""
    import hashlib
    import subprocess
    rdir.mkdir(parents=True, exist_ok=True)
    here = Path(__file__).absolute().parent
    icon_py, art = here / "win_icon.py", here / "brand"
    h = hashlib.sha1(icon_py.read_bytes())
    for f in sorted(art.glob("ssx3plus_*.png")):
        h.update(f.name.encode() + b"\0" + f.read_bytes())
    stamp = h.hexdigest()
    ico, mark = rdir / "ssx3.ico", rdir / "ssx3.ico.sha1"
    if not ico.exists() or not mark.exists() or mark.read_text() != stamp:
        r = subprocess.run([sys.executable, "-I", str(icon_py), str(art), str(ico)], capture_output=True, text=True)
        if r.returncode:
            return None, f"win_icon.py: {r.stderr.strip()[-300:]}"
        mark.write_text(stamp)
    (rdir / "ssx3.manifest").write_text(MANIFEST)
    m = re.match(r"(\d+)\.(\d+)\.(\d+)", version)
    nums = ",".join(m.groups()) + ",0"
    prerelease = 0x2 if "-" in version else 0      # VS_FF_PRERELEASE: an alpha / beta
    strings = {
        "CompanyName": f"{PRODUCT} fan project",
        "FileDescription": f"{PRODUCT} (a fan-made PC port of SSX 3)",
        "FileVersion": build_id,
        "InternalName": "ssx3",
        "OriginalFilename": "ssx3.exe",
        "ProductName": PRODUCT,
        "ProductVersion": build_id,
        "Comments": f"{PRODUCT} plays SSX 3 from the player's own disc. A fan project, not affiliated with or "
                    "endorsed by Electronic Arts.",
    }
    for k, v in strings.items():
        if not re.fullmatch(r"[ -~]*", v) or '"' in v:
            return None, f"version information {k}: printable ASCII without quotes only ({v!r})"
    values = "".join(f'      VALUE "{k}", "{v}"\n' for k, v in strings.items())
    (rdir / "ssx3.rc").write_text(f"""// host_build.py (host_win32.resources): the exe's resources, round DF
LANGUAGE 9, 1
1 ICON "ssx3.ico"
1 24 "ssx3.manifest"
1 VERSIONINFO
FILEVERSION {nums}
PRODUCTVERSION {nums}
FILEFLAGSMASK 0x3F
FILEFLAGS {prerelease:#x}
FILEOS 0x40004
FILETYPE 0x1
FILESUBTYPE 0x0
BEGIN
  BLOCK "StringFileInfo"
  BEGIN
    BLOCK "040904B0"
    BEGIN
{values}    END
  END
  BLOCK "VarFileInfo"
  BEGIN
    VALUE "Translation", 0x409, 1200
  END
END
""")
    res = rdir / "ssx3.res"
    res.unlink(missing_ok=True)
    r = subprocess.run([RC, "/no-preprocess", "/FO", str(res), str(rdir / "ssx3.rc")], cwd=rdir, capture_output=True,
                       text=True)
    if r.returncode or not res.exists():
        return None, f"llvm-rc: {(r.stderr or r.stdout).strip()[-300:]}"
    return res, None


def lang(unit: str) -> list:
    return ["-x", "c++", "-std=gnu++98"] if unit.endswith(".cpp") else ["-x", "c", "-std=gnu89"]


# ---- IR: asm labels -> plain names ---------------------------------------------------------------------------------

_TOK = re.compile(r'([@$])("(?:[^"\\]|\\.)*"|[-a-zA-Z$._][-a-zA-Z$._0-9]*)')
_LINKAGE = {"private", "internal", "available_externally", "linkonce", "weak", "common", "appending", "extern_weak",
            "linkonce_odr", "weak_odr", "external"}


def _unq(tok: str) -> str:
    """An IR global's token (no sigil) -> its name, with the asm-label marker \\01 kept as chr(1)."""
    if not tok.startswith('"'):
        return tok
    return re.sub(r"\\([0-9A-Fa-f]{2}|\\)", lambda m: "\\" if m.group(1) == "\\" else chr(int(m.group(1), 16)),
                  tok[1:-1])


def _q(name: str) -> str:
    if re.fullmatch(r"[-a-zA-Z$._][-a-zA-Z$._0-9]*", name):
        return name
    return '"' + "".join(c if 32 <= ord(c) < 127 and c not in '"\\' else f"\\{ord(c):02X}" for c in name) + '"'


def _decl_kind(line: str):
    """-> ('def' | 'decl', name token) for a function / global variable definition or declaration line, else None."""
    m = re.match(r'(define|declare)\b[^@]*@("(?:[^"\\]|\\.)*"|[-a-zA-Z$._][-a-zA-Z$._0-9]*)\(', line)
    if m:
        return ("def" if m.group(1) == "define" else "decl"), m.group(2)
    m = re.match(r'@("(?:[^"\\]|\\.)*"|[-a-zA-Z$._][-a-zA-Z$._0-9]*) = (.*)', line)
    if m:
        rest = m.group(2).split()
        return ("decl" if rest and rest[0] in ("external", "extern_weak") else "def"), m.group(1)
    return None


def cdecl_members(text: str) -> str:
    """Drops x86_thiscallcc from every definition, declaration and call of the module: those functions take the
    default C convention (cdecl), `this` first on the stack. clang adds no `inreg` to thiscall parameters (the backend
    assigns ecx), so nothing else carries the convention."""
    return text.replace(" x86_thiscallcc ", " ")


_WIDE_DEF = re.compile(r'^(define [^@]*?)(zeroext|signext) (i1|i8|i16) @')
_WIDE_RET = re.compile(r'^(\s+)ret (i1|i8|i16) ([^,]+)(,.*)?$')


def widen_returns(text: str) -> str:
    """Every definition returning `zeroext` / `signext` i1, i8 or i16 returns i32 instead, its value zero- or
    sign-extended before each `ret` (clang 18's codegen: see the module docstring, part 3). Callers are untouched:
    those that read the narrow type read the same low bits, those that read an int now get the extended value."""
    out, ext, n = [], None, 0
    for line in text.split("\n"):
        if ext is None:
            m = _WIDE_DEF.match(line)
            if m:
                ext = "zext" if m.group(2) == "zeroext" else "sext"
                line = _WIDE_DEF.sub(lambda m: m.group(1) + "i32 @", line, count=1)
        else:
            m = _WIDE_RET.match(line)
            if m:
                ind, ty, val, tail = m.group(1), m.group(2), m.group(3).strip(), m.group(4) or ""
                n += 1
                out.append(f"{ind}%__wr.{n} = {ext} {ty} {val} to i32")
                line = f"{ind}ret i32 %__wr.{n}{tail}"
            elif line.startswith("}"):
                ext = None
        out.append(line)
    return "\n".join(out)


# A g++ 2.9 constructor or destructor label (`__12cInstanceManii`, `__Q24luno7cLunoVM`, `_$_12cInstanceMan`): a game name
# that starts with '_', never a mingw header's, so ir_fix's host mode fixes it as it does in the game's units (round T7Q: pc/
# calls cInstanceMan's constructor).
_GXX_LABEL = re.compile(r"__Q?\d|_\$_\d")


def ir_fix(text: str, renames: dict, weak: set, host: bool = False) -> tuple:
    """-> (fixed IR text, notes). Every global whose link name differs from its IR name (an asm label `\\01name`, or
    a stale name in `renames`, ELF name -> ELF name) is renamed to the plain name; when that name is already a global
    of the module, the two merge: the declaration goes and its uses take the other (opaque pointers: a call keeps
    its own function type, as the ELF symbol merge does). Definitions named in `weak` (ELF names) get weak linkage.
    `host`: for host/ C++, which also includes the mingw headers: their asm labels already carry the COFF '_'
    (`\01_printf`) and stay verbatim, so only labels that do not start with '_' (the game's names) are fixed."""
    lines = text.split("\n")
    decls = {}                  # IR token -> [(kind, line index)]
    for i, ln in enumerate(lines):
        k = _decl_kind(ln)
        if k:
            decls.setdefault(k[1], []).append((k[0], i))
    toks = set(decls) | {m.group(2) for m in _TOK.finditer(text) if m.group(1) == "@" and
                         (m.group(2).startswith('"\\01') or m.group(2) in renames)}
    if host:
        toks = {t for t in toks if not _unq(t).startswith("\x01_") or _GXX_LABEL.match(_unq(t)[1:])}
    target = {}                 # IR token -> link name (ELF)
    for t in toks:
        n = _unq(t)
        ln = n[1:] if n.startswith("\x01") else n
        ln = renames.get(ln, ln)
        target[t] = ln
    groups = {}
    for t, n in target.items():
        groups.setdefault(n, []).append(t)
    repl, drop, notes = {}, set(), []
    for n, ts in groups.items():
        changed = [t for t in ts if _unq(t) != n]
        if not changed:
            continue
        defs = [t for t in ts if any(k == "def" for k, _ in decls.get(t, []))]
        if len(defs) > 1:
            notes.append(f"two definitions of {n}: {defs}")
            continue
        keep = defs[0] if defs else next((t for t in ts if _unq(t) == n), ts[0])
        for t in ts:
            if t != keep:
                drop |= {i for k, i in decls.get(t, []) if k == "decl"}
                repl[t] = _q(n)
        if _unq(keep) != n:
            repl[keep] = _q(n)
    weak_done = set()
    out = []
    for i, ln in enumerate(lines):
        if i in drop:
            continue
        if repl and ("@" in ln or "$" in ln):
            ln = _TOK.sub(lambda m: m.group(1) + repl.get(m.group(2), m.group(2)), ln)
        if weak and ln.startswith("define "):
            k = _decl_kind(ln)
            if k and _unq(k[1]) in weak:
                head = ln.split()[1]
                if head not in _LINKAGE:
                    ln = "define weak " + ln[len("define "):]
                    weak_done.add(_unq(k[1]))
        out.append(ln)
    if any(ln.startswith("module asm") for ln in out):
        out = _module_asm(out)
    return "\n".join(out), notes, weak_done


def _module_asm(lines: list) -> list:
    """Module-level asm (`module asm "text"`, or clang 23's `module asm(...)` header with one indented string per
    line after it) rewritten for COFF."""
    res, inblock = [], False
    for ln in lines:
        m = re.match(r'module asm "(.*)"$', ln)
        if m:
            res.append(f"module asm {_q_asm(coff_asm(_unq(chr(34) + m.group(1) + chr(34))))}")
            inblock = False
            continue
        if ln.startswith("module asm("):
            inblock = True
            res.append(ln)
            continue
        m = re.match(r'(\s+)"(.*)"$', ln) if inblock else None
        if m:
            res.append(m.group(1) + _q_asm(coff_asm(_unq(chr(34) + m.group(2) + chr(34)))))
            continue
        inblock = False
        res.append(ln)
    return res


def _q_asm(s: str) -> str:
    return '"' + "".join(c if 32 <= ord(c) < 127 and c not in '"\\' else f"\\{ord(c):02X}" for c in s) + '"'


# ---- GNU as: ELF dialect -> COFF -----------------------------------------------------------------------------------

_SYM = r'(?:"[^"]+"|[A-Za-z_.$][\w.$]*)'


# Game data names the MinGW linker defines itself: the retail constructor table takes another name (host/runtime
# shims.c's __main walks both lists).
COFF_RESERVED = {"__CTOR_LIST__": "ee_CTOR_LIST__", "__DTOR_LIST__": "ee_DTOR_LIST__"}


def _p(sym: str) -> str:
    """The COFF name of an ELF symbol: '_' + name (quoted names stay quoted)."""
    sym = COFF_RESERVED.get(sym, sym)
    if sym.startswith('"'):
        return '"_' + sym[1:]
    if sym.startswith(".L") or re.fullmatch(r"\d+[fb]?", sym):
        return sym
    return "_" + sym


def _expr(e: str) -> str:
    """Prefixes the symbols of an expression (`sym`, `sym+off`, `sym - 4`), leaving numbers and comments."""
    code, sep, com = e.partition("#")
    code = re.sub(r'(?<![\w.$"])(' + _SYM + r')', lambda m: m.group(1) if re.fullmatch(r"0[xX][0-9A-Fa-f]+|\d+",
                                                                                   m.group(1)) else _p(m.group(1)),
                  code)
    return code + sep + com


def coff_asm(text: str) -> str:
    """GNU-as text written for i386 ELF -> the same for i386 COFF (llvm-mc): every symbol gets the '_' prefix,
    .type / .size / .note.GNU-stack go, .rodata becomes .rdata and .bss / .data stay. Handles the forms host_build
    and gen_hostdata emit: labels, .globl / .weak, .set / `=`, .long / .byte / .zero / .p2align, sections."""
    out = []
    for raw in text.split("\n"):
        ln = raw.strip()
        if not ln or ln.startswith("#"):
            out.append(raw)
            continue
        if re.match(r"\.(type|size)\b", ln) or ".note.GNU-stack" in ln:
            continue
        m = re.match(r"\.section\s+([.\w]+)", ln)
        if m:
            sec = m.group(1)
            out.append('.section .rdata,"dr"' if sec.startswith(".rodata") else
                       ".bss" if sec.startswith(".bss") else ".data" if sec.startswith(".data") else
                       f'.section {sec},"dr"')
            continue
        if ln in (".data", ".bss", ".text", ".previous"):
            out.append(ln)
            continue
        m = re.match(r"(\.(?:globl|global|weak))\s+(" + _SYM + r")\s*$", ln)
        if m:
            out.append(f"{m.group(1)} {_p(m.group(2))}")
            continue
        m = re.match(r"(" + _SYM + r"):\s*(.*)$", ln)
        if m and not ln.startswith("."):
            out.append(f"{_p(m.group(1))}:" + (" " + m.group(2) if m.group(2) else ""))
            continue
        m = re.match(r"\.set\s+(" + _SYM + r")\s*,\s*(.*)$", ln) or re.match(r"(" + _SYM + r")\s*=\s*(.*)$", ln)
        if m and re.fullmatch(r"[A-Za-z_.$][\w.$]*", m.group(2).strip()):
            # an alias of a bare symbol, which may be another object's: COFF cannot equate to an undefined symbol
            # (lld: "should not refer to special section 0"), so it becomes a linker directive (if X is still
            # undefined at the end of the link, it is Y)
            out.append(f'.section .drectve,"yn"\n.ascii " -alternatename:{_p(m.group(1))}={_p(m.group(2).strip())}"'
                       "\n.text")
            continue
        if m:
            out.append(f".set {_p(m.group(1))}, {_expr(m.group(2))}")
            continue
        m = re.match(r"\.(long|int|4byte)\s+(.*)$", ln)
        if m:
            out.append(f".long {_expr(m.group(2))}")
            continue
        if re.match(r"\.(byte|zero|p2align|align|balign|space|short|ascii|asciz|string)\b", ln):
            out.append(ln)
            continue
        raise ValueError(f"coff_asm: unhandled line: {ln[:120]}")
    return "\n".join(out)
