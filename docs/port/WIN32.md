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
| Link | ld.lld | lld, static, image base 0x400000, no ASLR, 8 MB stack; `-lpthread -lwinmm`; arena in `.arena` (round AV3: the tail of `.data`, Memory layout) |

Flags (game): `-msse2 -mfpmath=sse -ffp-contract=off -fno-auto-import -mno-ms-bitfields -O0 -g -DSKIP_ASM -DHOST
-fno-strict-aliasing -fwrapv -Wno-error=incompatible-pointer-types` (clang 23 makes that warning an error in C).

## Platform layer (host-win32.patch: plat/, runtime/, stubs/)

- **mem.c**: the 44 MB arena at 0x01400000 (48 MB at 0x01000000 before round B1) is part of the image (an
  uninitialised `.arena` section, Memory layout).
  Image pages cannot be aliased, so all of 0x20000000-0x3FFFFFFF that is free is reserved PAGE_NOACCESS and the
  mirrors of the arena, .data / .bss and the thread stacks have no memory: nothing uses them since round NOFAULT
  ("Hardware registers" below; hwmap.c emulated them before, and a development build still does, as a net). `LayoutCheck` stops at startup if
  the layout moves (both hosts).
- **hwmap.c** (as it was up to 0.10.3; now "Hardware registers" below): the MMIO trap layer on a vectored exception handler plus the trap flag (OS-neutral `TrapFault` /
  `TrapStepDone`, shared with the Linux SIGSEGV / SIGTRAP path). Mirror emulation: on a fault in a reserved mirror,
  commit the page, copy the real page in, single-step, copy changed bytes back, re-protect (up to 4,096 pages counted).
- **eekernel.c**: winpthreads; Windows has no SIGUSR1/2 / TERM to send, so `SSX3_CTL` names a control file polled
  twice a second ("dump", "exit").
- **cdvd.c** (ReadFile + OVERLAPPED for pread), **scf.c** (`_mkgmtime`), **eesystem.c** (`__builtin_debugtrap`).
- **wincrash.c** (new, Windows only): headless setup (no error dialogs, 1 ms timer period), the crash report
  (exception, registers, EBP backtrace, trap counts), and two debug aids: `SSX3_PROF=START,SECONDS` (sampling
  profiler, all threads), `SSX3_BREAK=ADDR,...` with `SSX3_PEEK=ADDR` (int3 entry tracer: logs hits, stack words and
  eight words of memory; addresses from `llvm-nm ssx3_host.exe`). Since round DF both are in development builds only
  (not with `--build-id` or `--clean`: below, "Imports").
- **runtime/shims.c**: `__main` runs both constructor lists. **stubs/**: `HOST_ASM_*` macros so the generated stub
  tables assemble for both ELF and COFF (gen_stubs.py emits them).
- `host-gfx-win32.patch` (host/gfx, P4a's): gfxslots.c's signal chaining is Linux-only; on Windows the slot table
  prints at exit.

**Do .data / .bss still need mirrors?** Not since round NOFAULT ("Hardware registers" below). Up to then: yes. Before the null renderer (fork 93662a54) cPS2GraphicsMan_flipDisplayBuffers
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

Round AV3 (2026-12-21; port/ANTIVIRUS.md 8): no `.arena` section any more. mem.c puts the arena in
`.bss$~arena`: the linker merges `.bss` into `.data` and sorts `$` groups by suffix (`~` last), so the arena is the
tail of `.data` (its virtual size; no file bytes). The addresses are unchanged: the build's check
(host_win32.arena_start: the writable section covering ARENA_BASE, `start = its end - ARENA_SPAN`, the COFF symbol
`_gArenaImage` exactly there, `start <= ARENA_BASE`) and MemMapRam's (the section holding the arena must end at the
arena's end) keep it so; the startup line says "in the image's .bss". Where this file says `.arena` below, read the
tail of `.data`.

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

## Resources, child processes and imports (round DF, 2026-12-14)

Why: Microsoft Defender sometimes quarantined 0.7.x on a tester's PC as a trojan (notes/launcher/DESIGN.md 6.2: the
table of what heuristics can see in our files). This round makes the game's exe look like what it is. No Defender
scan was run and nothing was uploaded (a scan can send samples to Microsoft): the user scans before a release if they
choose (DESIGN.md 6.2). The fixed image base and the `.arena` section stay (the memory layout above).

### Resources

`host_build.py --target win32` compiles `OUT/win/res/ssx3.rc` with llvm-mingw's `llvm-rc` (the pinned toolchain;
`host_win32.resources`) and links the `.res` into every Windows exe, dev builds and releases alike (`release.sh` strips
symbols only; `.rsrc` stays). The link log says `version information, manifest and icon: SSX3+ <id>`.

- **The name, in one place:** `host_win32.PRODUCT = "SSX3+"` (the user's choice, 2026-12-14). It fills ProductName,
  FileDescription ("SSX3+ (a fan-made PC port of SSX 3)") and CompanyName ("SSX3+ fan project"), and host_build
  passes it to host/ as `SSX3_PRODUCT`: the game window's title (host/plat/window.c; nothing looks a window up by its
  title). Where a "+" cannot go: `SSX3Plus` (identifiers), `ssx3-plus` (slugs). Files and folders keep their names
  (ssx3.exe, %APPDATA%\SSX3, %LOCALAPPDATA%\SSX3\TrackPacks). host/clean's message boxes still say "SSX 3".
- **VERSIONINFO:** FILEVERSION / PRODUCTVERSION from tools/pc/VERSION (0.7.3-alpha -> the four numbers 0, 7, 3, 0;
  VS_FF_PRERELEASE with a tag); the strings FileVersion / ProductVersion are the build's id (`0.7.3-alpha+<fork8>`, a
  dev build's `0.7.3-alpha.dev+<fork8>[.local]`); InternalName ssx3, OriginalFilename ssx3.exe; Comments: "SSX3+ plays
  SSX 3 from the player's own disc. A fan project, not affiliated with or endorsed by Electronic Arts." No
  LegalCopyright or LegalTrademarks (no claims), no EA name as the company.
- **The manifest:** `asInvoker` and Windows 10's supportedOS GUID, nothing else (no common-controls 6 dependency: the
  clean exe's file dialog keeps its look). What changes for the process [C: the measures below]:
  - **DPI:** none declared. SDL3 3.4.18 declares per-monitor v2 itself when its video starts (its internal
    `SDL_WINDOWS_DPI_AWARENESS`, default `permonitorv2` [M: the strings and code of the pinned SDL3.dll]); a manifest
    entry would also make the windows before that (host/clean's disc dialog and message boxes) DPI-aware, a visible
    change.
  - **supportedOS:** `VerifyVersionInfoW` / `GetVersionEx` now tell the truth above Windows 8. The exe calls neither
    [M: its imports]; SDL3.dll's only check that changes is `WIN_IsWindows81OrGreater`, and its one caller (WASAPI's
    `mgmtthrtask_PrepDevice`) then reads the hint `SDL_AUDIO_DEVICE_RAW_STREAM`, which the game never sets: the same
    stream options as before [M: SDL3.dll disassembled]. `WIN_IsWindows11OrGreater` reads RtlGetVersion (unchanged).
    The Program Compatibility Assistant stops watching the exe.
  - **asInvoker:** UAC's file and registry virtualization (applied to 32-bit programs without a manifest) is off. The
    game writes to %APPDATA% and %LOCALAPPDATA% only, except the crash report and minidump beside the exe: in a
    protected folder (Program Files) those now fail with access denied instead of landing in VirtualStore (TODO).
- **The icon:** SSX3+'s logo (logo B, the user's choice; our own art, fonts under the SIL OFL; no game art), from the
  fork's brand folder `tools/pc/brand/` (its README; the launcher and the website are to reuse it):
  `ssx3plus_{16,24,32,48}.png` (the simplified badge) and `ssx3plus_{64,256}.png` (the full logo), exact renderings
  with transparent corners. `tools/pc/win_icon.py` (standard library only) packs them into the .ico (32-bit BMP
  entries, the 256 PNG as it is); the build packs it again only when the script or the art changes. Changing the icon
  = replacing those PNGs.

### Child processes

**Since round AV2 (2026-12-21; ANTIVIRUS.md 7)** a release starts none and is a GUI program: the converter went to
the SSX3+ launcher in round TPC, the thumbnails' run in AV2 (packman.cpp's ChildStart, StartThumbRun gone), and a
release has no DLSS helper (D6), so winchild.c compiles to nothing under `SSX3_RELEASE_BUILD`; development builds keep
it for the helper. The history:

The game starts three children, each in a job object of its own with `JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE` (the game's
end, a crash included, ends them): the Track Packs converter (`converter\python\python.exe -I`) and the thumbnails'
run (the game's own exe, hidden), both from pc/tracks/packman.cpp `ChildStart`, and the DLSS helper (ssx3_dlss.exe,
host/gfx/dlssbridge.cpp; never in a release, D6). Until round DF each was created with `CREATE_SUSPENDED`, assigned to
its job and resumed (`ResumeThread`): the order a job given after creation needs, and the shape heuristics associate
with process hollowing. Now `PlatWinStartChild` (host/plat/winchild.c) gives the job at creation
(`PROC_THREAD_ATTRIBUTE_JOB_LIST` beside `PROC_THREAD_ATTRIBUTE_HANDLE_LIST`, Windows 10 and later; mingw's winbase.h
defines the attribute from `_WIN32_WINNT` 0x0A00 only, so winchild.c spells it out): the child is in the job from its
first instruction and is never suspended or resumed. Only the listed handles are inherited, as before. Flags: only
`CREATE_NO_WINDOW` (all three are console programs: python.exe, ssx3.exe and ssx3_dlss.exe are CUI images) and
`CREATE_UNICODE_ENVIRONMENT` with an environment. A system that refuses the job at creation (none known on Windows 10
and 11) fails the start: ChildStart then starts the converter outside the job and logs it, as it did when
AssignProcessToJobObject failed; the DLSS helper fails its start, as it did then.

### Imports

| Import (kernel32 unless named) | Who | Kept? |
|---|---|---|
| LoadLibraryA / LoadLibraryW / FreeLibrary (+ GetProcAddress) of winhttp, crypt32, ole32, shell32, gdi32, dbghelp, d3dcompiler_47 | pc/hub/hubhttp.cpp, hubstore.cpp; host/gfx/perfoverlay.cpp, d3d11backend.cpp, uipass.cpp, screenpanel.cpp; host/plat/wincrash.c | **removed:** all seven linked normally (host_win32.LIBS). SDL3.dll imports gdi32, ole32 and shell32 already, every Windows 10 has the others, and each was loaded at start-up or at its first use anyway: no measured reason to keep the dynamic load |
| GetProcAddress, GetModuleHandleA / W | mingw's CRT, winpthreads, libc++ (optional APIs: GetSystemTimePreciseAsFileTime and others); wincrash.c's SetProcessInformation (Windows 8 and later) | kept: the runtime's own, no LoadLibrary beside it |
| CreateToolhelp32Snapshot, Thread32First / Next, OpenThread | wincrash.c's sampling profiler (`SSX3_PROF`) | **removed from releases:** a development aid (`--build-id` and `--clean` builds define `SSX3_RELEASE_BUILD`; the variable then logs that it works in development builds only; launcher REVIEW.md R-13) |
| FlushInstructionCache (and VirtualProtect to PAGE_EXECUTE_READWRITE) | wincrash.c's int3 tracer (`SSX3_BREAK`) | **removed from releases**, as above |
| AssignProcessToJobObject; ResumeThread by our code | the children | **removed** (the job at creation) |
| GetThreadContext, SetThreadContext, SuspendThread, ResumeThread | winpthreads' `pthread_cancel` (its asynchronous cancel stops the thread and moves its EIP); it shares one object (thread.o, no function sections) with `pthread_create`, which the EE kernel's threads use (host/plat/eekernel.c) | kept by DF; **removed by round AV**: host/plat/winthread.c replaces winpthreads (ANTIVIRUS.md) |
| OpenProcess | winpthreads' sched.o (`sched_*` with a pid) | kept by DF; **removed by round AV** (as above) |
| VirtualAlloc, VirtualProtect, MapViewOfFile, AddVectoredExceptionHandler | the trap layer (hwmap.c), rollset.c's write protection, host/clean's fill, mingw's pseudo-relocations; the crash handler | kept: the port's design |
| CreateProcessW | the children | kept |

Before / after (llvm-readobj on the release-style exe: `host_build.py --target win32 --opt 2 --clean --build-id
0.7.3-alpha+<fork8> --service https://hub.example.invalid`, stripped as release.sh strips it):

| | 0.7.3 (e6f318ae) | round DF (on 6c02fee3, round TL's) |
|---|---|---|
| Size | 7,636,992 bytes | 7,696,896 bytes (+59 KB: mostly the icon) |
| Sections | .text .rdata .buildid .data .arena .eh_fram .gcc_exc .tls .reloc | the same and `.rsrc` |
| Resources | none | ICON x 6 (16 to 256), GROUP_ICON, VERSIONINFO, MANIFEST |
| Imported DLLs / functions | 20 / 379 | 26 / 396 (+crypt32, d3dcompiler_47, dbghelp, gdi32, shell32, winhttp) |
| Of the table's watch list | CreateProcessW, ResumeThread, SuspendThread, Get/SetThreadContext, VirtualAlloc, VirtualProtect, MapViewOfFile, LoadLibraryA, LoadLibraryW, GetProcAddress, OpenProcess, CreateToolhelp32Snapshot, Thread32First / Next, OpenThread, FlushInstructionCache, AddVectoredExceptionHandler | CreateProcessW, ResumeThread, SuspendThread, Get/SetThreadContext (winpthreads), VirtualAlloc, VirtualProtect, MapViewOfFile, GetProcAddress, OpenProcess, AddVectoredExceptionHandler |
| Characteristics | 32-bit, large-address-aware, NX, no ASLR (fixed base 0x100000), console subsystem | unchanged |

A development build (no `--build-id`, no `--clean`) keeps the profiler and the tracer: against the release-style exe
it also imports CreateToolhelp32Snapshot, Thread32First / Next, OpenThread and FlushInstructionCache, and carries the
tracer's `[bp]` strings (none in the release) [M].

Tests (round DF, Windows 11, hidden runs with their own save and packs folders; no Defender scan):
- The classic race (tools/pc/classic_check.sh's set-up, D3D11) with 0.7.3's release-style exe and DF's: race ticks
  0 to 3000 identical.
- Track Packs, Update for SSX (2000) with DF's release-style exe (on round TL): the thumbnails' run started, TL's
  stop for the packs' files, the converter's exit 0 (9 courses in place), the next thumbnails' run's exit 0 (15
  made); the log never reported a child outside the game's job.
- Kill-on-close with the job given at creation: the game ended (Stop-Process) while the converter ran (two
  python.exe) and while the thumbnails' run ran (a second ssx3_host.exe): no child left 3 s later.
- Online: tools/online/hub_check.sh --no-race (a dev exe) against hub_stub.py on loopback: "WinHTTP ready", the
  sign-in, the name typed, the hub; the sign-in stored (CryptProtectData; no refusal logged).
- Windows reads the version information (PowerShell's VersionInfo: SSX3+, 0.7.3-alpha+<fork8>, IsPreRelease) and
  the icon (System.Drawing's ExtractAssociatedIcon).
- Not exercised: ShellExecuteW (a hidden run opens no browser), reading a stored sign-in back (CryptUnprotectData),
  the DLSS helper (not in releases; its start goes through the same PlatWinStartChild).

**Round AV (2026-12-20; ANTIVIRUS.md):** winpthreads is gone from the Windows link: host/plat/winthread.c implements
the POSIX threads the port uses (threads, mutexes, condition variables, once, clock_gettime, nanosleep) on SRW locks,
condition variables and `_beginthreadex`, against mingw's own `<pthread.h>`; with it went SuspendThread,
Get/SetThreadContext, ResumeThread, DuplicateHandle, OpenProcess, SetSystemTime, the affinity calls,
OutputDebugStringA and winpthreads' TLS callback. A release also leaves out the DLSS bridge's helper code
(CreateFileMappingW, MapViewOfFile, DuplicateHandle; decision D6: no helper ships), the frame pacer's heap walks
(HeapValidate) and the `.gnu_debuglink` section (release.sh); wincrash.c calls SetProcessInformation directly. A
release-style exe: 390 imports -> 355 [M]. The table above is DF's; ANTIVIRUS.md section 2 is the current one.

**Round LT (2026-12-20; ANTIVIRUS.md 4, online/HUB.md 16.3):** the hub's sign-in moved from DPAPI to Windows
Credential Manager: crypt32 is no longer linked (host_win32.LIBS: `-ladvapi32` in its place). A release-style exe
(`--opt 2 --clean --build-id`, stripped) against the same tree before: crypt32.dll gone (CryptProtectData,
CryptUnprotectData), advapi32.dll CredDeleteW, CredFree, CredReadW and CredWriteW new; 26 DLLs either way, 354 -> 356
functions, 8,066,048 -> 8,066,560 bytes [M]. The Windows check: tools/pc/hubstore_check/hubstore_check.sh windows.

## Hardware registers (round NOFAULT, 2026-12-29)

**What was.** The game's library timer (`tmrint`, src/ealib/realsystem/inittmr.c) reads and writes the EE's timer registers at
their PS2 addresses. Those pages had no access, so each of the five accesses a library tick was a fault that a vectored
handler (Linux: SIGSEGV) resolved: page opened, one instruction single-stepped (trap flag), the register's behaviour
applied, page closed. The sound driver's start wrote its command buffer through its uncached address
(+0x20000000), 2,840 writes, each emulated the same way. It was scaffolding from the port's first boot (BOOT.md), when
hundreds of the renderer's accesses a frame needed it; by 0.10.3 these two were all that was left.

**What is.** The registers are ordinary arrays in eedevices.c, and the code that uses them calls it:
- host/plat/libtimer.c holds the host's `TIMER_init`, `TIMER_restore` and `tmrint` (host/replaced_functions.txt), with
  the same accesses in the same order, so the clock is read as often as before (in lockstep each reading costs virtual
  time: one more or fewer would move every tick). `dma_waitFromScratchpadIdle` / `ToScratchpadIdle` do nothing: a
  transfer is complete when it starts.
- `PC_HOOK(snd_command_buffer, ...)` in snddrv.c gives the driver its command buffer's plain address (audio.c).
- The register windows (0x10000000, 0x12000000) and, on Windows, the mirrors stay reserved without access. **A release
  installs no handler for them**: an access that nobody has replaced ends in the crash report, which names the register
  (`HwDescribe`: "the EE hardware register 0x10000810 T1_MODE, which has no host version").
- **The watch:** a development build keeps the old handler as the net that finds such an access: it works, is counted,
  and is listed at exit. "[hw] watched accesses: 0 faults, 0 single steps" is the normal line; classic_check.sh fails on any other.
  `SSX3_HW_WATCH=0` runs a development build as a release does. `tools/pc/hw_selftest.sh [--wine]` proves that the watch
  counts and that a call and a watched access behave alike.

**A new access** (the watch lists it, or a crash report names it): give the function a host version that calls
`EeRegRead32` / `EeRegWrite32` (hwmap.h), or the plain address for a mirror. Never a new handler.

**Counts** (clean `--build-id` exes under Wine, its exception trace; the same scripted route: start, menus, a classic
race of about 3,400 ticks, exit; the 3,380 ticks both runs reached are identical) [M]:

| | 0.10.3's code | now |
|---|---|---|
| access violations | 34,410 | 0 |
| single steps | 34,410 | 0 |

The three exceptions left are 0x406D1388, the way a thread tells a debugger its name.

A co-op mountain session with a lodge visit and return (development exe, Wine, the watch on): 0 watched accesses in both
clients. On real Windows the clean exe ran start to race (5,212 race ticks, two minutes, no picture shown): exit 0, no
event in Defender's log. Nothing counted exceptions there; the counts are Wine's.

**What is left: rollback's static part** (rollset.c, online/ROLLBACK.md 11.2). In an online race the first write to
each arena page is still one access violation, once a race and without a single step: 849 and 850 in the two clients of
a 22,700-tick race with 409 and 433 rollbacks, each a write inside the arena, as many as the log's "arena pages
written". A co-op mountain ride starts its ring again at each section, so it has more (about 1,770 in seven minutes).
The game installs that handler at the first such race's start. The ordinary ways, measured in the same race [M]:

| | per point | an 8-frame rollback | the ring's memory |
|---|---|---|---|
| read-only until written (kept) | 0.18 ms | 6.1 ms | 146 MB |
| no split: the whole set copied (`SSX3_ROLLBACK_SPLIT=0`) | 1.7 ms, 4.4 on the worker | 21.8 ms, over a frame | 735 MB |
| the static pages (4,498) compared with a copy | +3.0 to 3.2 ms a scan, at least one a frame and one a rollback | not built | +21 MB |

Windows' own write tracking (`MEM_WRITE_WATCH`, `GetWriteWatch`) exists only for VirtualAlloc memory, and the arena is
part of the image ("Memory layout": the loader fills its range first), so it needs another memory layout. Not measured:
Wine makes it from faults, so only Windows could say. That is a round of its own.

**The library tick in real time.** `tmrint` loses the time between its read of COUNT and its write of 0, and the
faults lay in between. Two Linux builds side by side for 31 minutes against the wall clock: before 58.7 ticks a second, now
59.5 (nominal 60; the rest is lost in stalls longer than a tick, the machine was busy for part of the run; the quiet first five
minutes: 59.1 and 59.8) [M]. The music's transitions, speech callouts and system tasks run on this clock, so they are about 1.3 %
faster and nearer the PS2's. The simulation doesn't read it (rollback keeps it out of its state), and in lockstep
nothing moves. The same two processes used 17 % less CPU time (377 -> 313 s, no picture drawn).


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
