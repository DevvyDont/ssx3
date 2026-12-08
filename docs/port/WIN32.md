<!-- Published copy of the working note port/WIN32.md (privacy-scrubbed and regenerated): do not edit it here. -->

# Windows host build (port round P1)

The i386 host build (BOOT.md) as a 32-bit Windows .exe: built in WSL with llvm-mingw, launched on the Windows
desktop through WSL interop, headless. Same game objects, same host/ layer plus Windows back ends.

## Milestone: the FE title on Windows (2026-12-03, fork b165e06f)

`ssx3_host.exe` boots to `cFEStateTitle` and idles there, as the Linux build does: the three logo movies are skipped
at 5.8 s, `intro.mpc` at 40.4 s and then every 30.1 s. Thread dump at the title: main (100) in
`cPS2ExecutionMan_wait`, CDVD reader (12), loader (101) and timer (99) idle. No DMA kick thread at this rev: the null
renderer (host/gfx) replaced cPS2GraphicsMan. Startup is ~2.3 s slower than on Linux (logos at 5.8 s, not 3.5 s).

**How to reproduce** (W = a scratch dir; the host/ copy carries `host-win32.patch` + `host-gfx-win32.patch` until
they land; the .exe, hostdata and run logs stay in scratch: they are built from the disc's ELF):
```
tools/port/fetch_deps.sh                                 # llvm-mingw 20261020 + SDL3 3.4.18 into refs/toolchains
python3 tools/port/host_build.py --out $W/b2 --rev HEAD --jobs 24 --draft-dir tools/.harness/results_host \
    --host-dir $W/host --target win32                    # Linux build, then win32 (418 units through IR)
python3 tools/port/host_build.py ... --target win32 --host-only     # host/ only and relink
cd $W/b2 && SSX3_ISO="/mnt/c/.../SSX 3 (USA).iso" SSX3_CTL=$W/b2/ctl WSLENV=SSX3_ISO/p:SSX3_CTL/p \
    ./ssx3_host.exe > /dev/null 2> run.err &              # echo dump > ctl: thread dump; echo exit > ctl: exit
```
WSLENV `/p` translates the paths for the Windows process. Other variables pass by name (`WSLENV=...:SSX3_PROF`).

## Toolchain

`tools/port/fetch_deps.sh` (idempotent, sha256-pinned, `--check`): llvm-mingw 20261020 (clang 23.1.4, ucrt,
x86_64 Linux host) and SDL3-devel 3.4.18-mingw (unused so far), the newest releases at least a month old. Into
`refs/toolchains/` (gitignored).

## How the build differs from Linux (tools/port/host_win32.py, host_build.py --target win32)

| Item | Linux i386 | Windows (decision) |
|---|---|---|
| Symbol names | ELF name | COFF adds `_`; asm labels (17,780) are verbatim and clang has no -fno-leading-underscore: game units go clang -> IR -> `ir_fix` (each `\01name` merged into plain `name`) -> object, so every symbol is `_` + its ELF name |
| Host C++ asm labels | - | host/ C++ goes through `ir_fix(host=True)` too (game headers bind names with asm labels; mingw's own labels start with `_` and stay). Without it the plat/movie replacements silently lost to the game's weak definitions (crash 4) |
| C++ members | cdecl (`this` on the stack) | i686 Windows makes non-variadic members `__thiscall` (`this` in ecx), with no flag to change it. 12,009 bindings mix members and free functions (cc_check.py). Decision: `--win32-members cdecl` (default) drops `x86_thiscallcc` in the IR, so members are cdecl as on Linux |
| bool / char / short results | clang 18 widens them to 32 bits in the callee | clang 23 sets only %al / %ax (any x86 target, same IR). `widen_returns` makes such definitions return an extended i32 (514 call sites read them as int: ret_check.py) |
| Bit-fields | GCC layout | MinGW defaults to MS layout: `-mno-ms-bitfields` (cBEPlayerDB's CHECK_OFFSETs caught it) |
| double / long long | `-malign-double`: align 8 | align 8 by default. long double 12 / align 4 and wchar_t 2 differ, but the game uses neither |
| Data imports | - | `-fno-auto-import` (no `.refptr` indirection), `--disable-auto-import` |
| Assembler text | GNU as, ELF | `coff_asm`: `_` prefixes, no .type / .size, `.rodata` -> `.rdata`; an equate to an undefined symbol becomes `.drectve -alternatename` (lld refuses the equate) |
| `__CTOR_LIST__` | hostdata's retail table | the MinGW linker defines its own (clang's ctors): hostdata's is renamed `ee_CTOR_LIST__` and the shim `__main` runs both (crash 2) |
| Link | ld.lld | lld, static, image base 0x400000, no ASLR, 8 MB stack; `-lpthread -lwinmm`; arena in `.arena` |

Flags (game): `-msse2 -mfpmath=sse -ffp-contract=off -fno-auto-import -mno-ms-bitfields -O0 -g -DSKIP_ASM -DHOST
-fno-strict-aliasing -fwrapv -Wno-error=incompatible-pointer-types` (clang 23 makes that warning an error in C).

## Platform layer (host-win32.patch: plat/, runtime/, stubs/)

- **mem.c**: the 44 MB arena at 0x01400000 (48 MB at 0x01000000 before round B1) is part of the image (an
  uninitialised `.arena` section, Memory layout).
  Image pages cannot be aliased, so all of 0x20000000-0x3FFFFFFF that is free is reserved PAGE_NOACCESS and the
  mirrors of the arena, .data / .bss and the thread stacks are emulated by hwmap.c. `LayoutCheck` stops at startup if
  the layout moves (both hosts).
- **hwmap.c**: the MMIO trap layer on a vectored exception handler plus the trap flag (OS-neutral `TrapFault` /
  `TrapStepDone`, shared with the Linux SIGSEGV / SIGTRAP path). Mirror emulation: on a fault in a reserved mirror,
  commit the page, copy the real page in, single-step, copy changed bytes back, re-protect (up to 4,096 pages counted).
- **eekernel.c**: winpthreads; Windows has no SIGUSR1/2 / TERM to send, so `SSX3_CTL` names a control file polled
  twice a second ("dump", "exit").
- **cdvd.c** (ReadFile + OVERLAPPED for pread), **scf.c** (`_mkgmtime`), **eesystem.c** (`__builtin_debugtrap`).
- **wincrash.c** (new, Windows only): headless setup (no error dialogs, 1 ms timer period), the crash report
  (exception, registers, EBP backtrace, trap counts), and two debug aids: `SSX3_PROF=START,SECONDS` (sampling
  profiler, all threads), `SSX3_BREAK=ADDR,...` with `SSX3_PEEK=ADDR` (int3 entry tracer: logs hits, stack words and
  eight words of memory; addresses from `llvm-nm ssx3_host.exe`).
- **runtime/shims.c**: `__main` runs both constructor lists. **stubs/**: `HOST_ASM_*` macros so the generated stub
  tables assemble for both ELF and COFF (gen_stubs.py emits them).
- `host-gfx-win32.patch` (host/gfx, P4a's): gfxslots.c's signal chaining is Linux-only; on Windows the slot table
  prints at exit.

**Do .data / .bss still need mirrors?** Yes. Before the null renderer (fork 93662a54) cPS2GraphicsMan_flipDisplayBuffers
wrote ~9,000 times a second into .bss through the +0x30000000 mirror (all emulated, and slow). At b165e06f only
SNDDRV_init's clear of D_00512B80 through +0x20000000 remains (11,264 bytes, once). A real renderer port that
keeps PS2-style uncached writes would need those objects moved into the arena or the code changed. **The arena's
mirrors** (emulated since W0) see no access at all at the title, in the FE main menu or through a race's load
(Memory layout).

## Memory layout (round W0, 2026-12-03)

| Range | What |
|---|---|
| 0x00010000-0x003FFFFF | the loader's early allocations (NLS tables, the 64-bit side of WOW64, small heaps) |
| 0x00400000-0x00A5DFFF | the image's code and data: .text, .rdata, .data with .bss at 0x912000-0xA5D3B4 (11 MB) |
| 0x00A5E000-0x0465DFFF | the image's `.arena` section (60 MB, no file bytes); the arena: 0x01000000-0x03FFFFFF |
| 0x0465E000-0x04F02FFF | the rest of the image: unwind tables, .tls, .reloc, DWARF |
| 0x04F10000-0x0570FFFF | the main thread's 8 MB stack; above: loader worker stacks, heaps, EE thread stacks |
| 0x10000000-, 0x70000000 | hwmap.c's hardware windows (EE registers, VU memory, GS registers, scratchpad) |
| 0x20000000-0x3FFFFFFF | the EE mirrors: reserved where free, every access emulated (hwmap.c) |

Round B1 (2026-12-06; BOOT.md "Memory layout"): the arena is now 0x01400000-0x03FFFFFF (44 MB), on Linux too, for
4 MB more room below it; the image's .data / .bss had grown to end at 0xF6C000 at -O0. The start-up line now gives
that room ("N KB below the arena"), and tools/port/layout_check.py (full_check) fails a build under 2 MB.

Round B2 (2026-12-06; BOOT.md "Memory layout"): the image base is 0x00100000, the PS2 executable's own address
(host_win32.IMAGE_BASE, the Linux link too; mem.c `IMAGE_BASE` sizes `.arena`, now 63 MB = 0x04000000 - the base),
for 3 MB more room. The loader's early allocations that lived in 0x10000-0x3FFFFF now take what is free below the
image and, the larger ones, the space after it. Measured with `SSX3_MEM_MAP=1` (MemMapRam's "[mem] map" lines: every
allocation below 0x10000000 when the arena is mapped), three hidden starts each of the -O0 and -O2 builds (fork
47fe02c8 + B2), all to the title, exit 0:

| Range (-O0; -O2) | What |
|---|---|
| 0x00010000-0x000F2FFF | 8 small allocations, the same in all six starts (below) |
| 0x00100000-0x055A5FFF; -0x0585DFFF | the image: code, .data / .bss (to 0xC21D94; 0xA9AD64), `.arena`, DWARF |
| 0x055B0000-0x057FFFFF; 0x05860000- | section views (68-80 KB) and a 2 MB private range |
| 0x05800000-0x05FFFFFF; 0x05C00000-0x063FFFFF | the main thread's 8 MB stack |
| up to 0x09630FFF; 0x09870FFF | the rest of the loader's allocations (below) |

- Below the image: section views of 68, 8, 168, 16, 68 and 12 KB, a 256 KB private reservation (44 KB committed) and
  8 KB private.
- After the main stack: a 1 MB heap, the loader's three worker threads (a 256 KB and an 8 MB stack each), the 2 MB
  and 20 MB section views; their order varies a little between starts.

So nothing the game needs moved: the arena is inside the image as before, .data / .bss end below 13 MB, the main stack
ends at 0x06000000 / 0x06400000 (LayoutCheck wants it below 0x10000000), and everything else stays under 0x0A000000, far
from the hardware windows at 0x10000000. Four more starts on fork 8c2bbe8d + B2 (-O0, -O2): the same 8 allocations below
the image, the main stack at 0x05800000 / 0x05A00000, the highest allocation ending at 0x09931000. A base under 0x100000
is not possible: the loader's small allocations sit there, and MEMSYS_validaddress wants game addresses from 0x00100000.

The startup line (round W0): `[mem] game arena 01000000 (48 MB) in the image's .arena section; image
0x400000..0x4f03000 (.data / .bss 0x912000..0xa5d3b4), main stack 0x4f10000..0x5710000: mirrors at +0x20000000 and
+0x30000000 emulated`.

Round MEM1 (2026-12-07; docs/port/LIMITS.md, "World cache tags"): the arena is 0x01400000-0x08000000 (108 MB) and
`.arena` 127 MB. Measured with `SSX3_MEM_MAP=1` (-O0, a six-location free ride): the image 0x00100000-0x0943E000 (its
DWARF after `.arena`), .data / .bss 0x7F4000-0xA60304, the main stack 0x09800000-0x0A000000, the highest of the
loader's allocations ending at 0x0DBC0000: all below the hardware windows at 0x10000000. The 64 MB constraint below is
lifted: a world cache address at or above 64 MB is stored far (include/world/wctag.h); 128 MB (MEMSYS_validaddress)
is the bound now.

**Constraints.** The game's memory must lie below 64 MB: the world cache stores a stream block's address as
(address >> 2) in 24 bits (RACE.md crash 3), and it stores the static `cStreamMan_NULLCHUNK` (.bss) the same way
(worldcache.cpp `addBxStreamDataSubmit`, compared in `removeBxStreamData`), so the image's .data / .bss must also be
below 64 MB, not only the arena. `MEMSYS_validaddress` (memstd's free-list check) wants 0x00100000-0x07FFFFFF. The
emulated mirrors need the real memory below 0x10000000 (hwmap.c finds the real page by clearing 0x30000000). So the
brief's proposed rebase of the image to 0x04000000 was not viable: it would put .data / .bss at 0x045xxxxx. The image
stays at 0x400000 and the arena goes above its code and data, as on Linux.

**Why the arena is inside the image.** Windows hands out address space bottom-up, and the loader allocates before the
image's first instruction (the TLS callbacks). Measured with probes and with `SSX3_NOLAUNCH`-style runs: the initial
thread's stack (the image's stack size, 8 MB), the process heap, the NLS mappings, three loader worker threads (each a
32-bit stack of the image's stack size and a 256 KB 64-bit stack) and unnamed section mappings of 2 MB and 20 MB. With
the image at 0x400000 they cover 0x01000000-0x02BA0000 in every run, even with a 1 MB stack size. Even in a process
created suspended the 8 MB initial stack already sits right after the image, across 0x01000000. Only the image itself
is mapped before all of that, so it holds the range: `.arena` (an asm `"bw"` section in mem.c), which lld places
right after .data. The section starts wherever .data ends (below 16 MB) and is 60 MB long, so it covers
0x01000000-0x04000000 from any start between the image base and 16 MB. The arena's pages are image pages (writecopy,
demand-zero; 60 MB of commit charge); its mirrors are emulated like .data / .bss's.

**Designs measured.**
- *A launcher* (tried first, then dropped): the image's TLS callback starts the image again suspended, reserves the
  range in the new process (a `VirtualAlloc2` placeholder), resumes it and waits. The game process maps a pagefile
  section over the placeholder (`MapViewOfFile3`) and runs on an 8 MB fiber (a `.drectve` gave the image a 1 MB stack
  and its own entry point). The in-process path, where the range is still free at the TLS callback, never won: 20 of
  20 runs needed the launcher (10 direct, 10 through `play/ssx3.bat`). The occupants were the loader's worker stacks
  and the 20 MB mapping. It worked: title, .bat, exit codes, stdio. But a suspended self-spawn plus a cross-process
  reservation is the shape antivirus heuristics flag as process hollowing, and it needs a second process (a debugger
  must attach to the child).
- *The image section* (kept): one process, no entry point or stack changes. Its cost is that the arena's mirrors are
  emulated, at two exceptions and a 4 KB copy per access. A measurement build that emulated the arena's mirrors
  counted **0 arena mirror accesses**: at the title (3,431 vblanks), in the FE main menu (3,425 vblanks, `900-+6:start`)
  and through the race recipe's load up to its current crash. The .data / .bss mirrors saw only SNDDRV_init's clear (4
  pages, ~11,300 writes, once). A one-off test wrote and read the arena's last page through both mirrors: all three
  values came back right.

**What assumed the old layout** (arena at 0x08000000, its mirrors real views):
- mem.c's Windows branch: the arena constants, the three `MapViewOfFileEx` views, and `ReserveMirrors` skipping the
  arena's mirror ranges. Now the arena is the section; all free mirror space is reserved for emulation.
- hwmap.c: mirror emulation now covers the arena too (no code change: `real = page & ~0x30000000` holds below
  0x10000000). The count table grew from 256 to 4,096 pages.
- Base-independent and unchanged: hostdata and vutext (linked as .data, relocated by lld), the crash handler's
  `InImage` (BaseOfCode / SizeOfCode from the header), `llvm-symbolizer --obj=ssx3_host.exe` and `llvm-nm` for
  `SSX3_BREAK` (link-time addresses). Nothing in host/ or tools/port compares against 0x400000.

**Checks.** At startup (both hosts), `LayoutCheck` in mem.c is fatal if the arena or .data / .bss reaches 64 MB or they
overlap, or if the main stack ends above 0x10000000 (Windows). On Windows `MemMapRam` also checks that `.arena` covers
the arena's range. At link time, `host_win32.check_layout` fails the win32 link (`win32 link FAILED: layout:`) if the
PE's `.arena` section does not cover the arena (0x01400000-0x04000000 since round B1), for example when the image base
moves or code and data pass 16 MB. Images without the section pass: they are host/ trees from before W0.

**Tests (hidden, 2026-12-03):** the title (intro.mpc, clean exit through `SSX3_CTL`), `play.sh --build-only` (a
scratch copy pointed at the W0 host/) plus 3 runs of `play/ssx3.bat` (stderr in ssx3.log, exit 0), and the race recipe
(`SSX3_DEBUGFE=1`, `SSX3_PAD_SCRIPT=1300-1306:8`). The race loads and runs `cGame_update` until it crashes in
`cScriptPlayerMain_Init` (replaycache.cpp:4236, the placement `new (owner + 8)` array) from
`cSSXScriptEngine_Update` -> `cInSeq_ReadyPlayer`. That is the same crash as the Linux host on the same tree, so it is
not Windows-only.

**Risks.**
- A future path that uses uncached arena pointers in bulk is very slow: a renderer or DMA emulation writing packets
  through +0x30000000, or a `memcpy` through a mirror, faults once per instruction (`rep movs` once per iteration). The
  hwmap counts at exit show it. The fix then is to change that code, or to bring back the launcher, whose sources are
  in the round's scratch.
- The image's code and data must stay below 16 MB. Today they end at 0xA5E000, which leaves 5.6 MB.
- Only the main thread's stack is checked against 0x10000000. An EE thread stack placed higher would make its mirror
  emulation hit the wrong page. Today all stacks are below 0x06000000.
- `FILESYS_addbig`'s byte-3 flag (RACE.md) now behaves as on Linux: byte 3 is 0 for .data / .bss and 1..3 in the arena.

## Crashes and stalls

| # | Symptom | Cause | Fix |
|---|---|---|---|
| 1 | access violation in cDynamicMemMan_allocAlign (systemInit) | thiscall member called through its `extern "C"` binding (memblockman.cpp:49): `this` in ecx vs on the stack | IR-level cdecl members |
| 2 | write to NULL+0x18 in cAppMan::run | MinGW's synthetic `__CTOR_LIST__` replaced the retail table: no static constructors ran | `ee_CTOR_LIST__` + both lists in `__main` |
| 3 | stall after SU_1.SSH: the start screen fades in and shows nothing | cListNode_isSentinel (bool) is called as int-returning by cUIStateStack_updateLoop; clang 23 left garbage above %al, so the list looked empty and the memory card state never ran (found with SSX3_BREAK) | `widen_returns` |
| 4 | exit 3 at the first movie: `host stub: movie: sceMpegInit` | host C++ asm-label names were not COFF-prefixed: plat/movie's replacements did not override the game's weak definitions | `ir_fix(host=True)` for host C++ |

Build-time failures fixed on the way: clang 23's `module asm` form, duplicate IR globals from asm labels, MS
bit-field layout, POSIX-only plat code, `.previous` in stub asm.

## Open

- Thiscall at the source: cc_check.py lists the 12,009 member / free-function bindings (11,699 direct calls to
  2,547 symbols in 188 files, 144 vtable slots, 12 member pointers). No stage patches yet: the cdecl IR pass makes
  the Windows build independent of them. If they are wanted (MSVC, or thiscall for interop), it is a round of its own.
- ret_check.py's 514 narrow-result puns are latent on Linux too: the Linux host works only because clang 18 widens
  bool / char / short results in the callee. A clang upgrade there breaks it the same way (crash 3).
- host/gfx's newer files (P4: SHPS decoder, PNG writer) are untested on Windows; SDL3 is fetched but unused.
- UCRT vs glibc behind the game's CRT imports (qsort is unstable on UCRT, fcvt, sscanf): no difference seen yet.
