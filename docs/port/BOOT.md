<!-- Published copy of the working note port/BOOT.md (privacy-scrubbed and regenerated): do not edit it here. -->

# Host boot: crash by crash (round boot, 2026-12-02)

*Brief: tools/.harness/poly/BRIEF_BOOT.md. Design: PLATFORM.md ("Stub order" steps 2-5). Fork base 15ca3a72.*

## The loop
```
python3 tools/port/host_build.py --out DIR [--patch-dir PDIR]               # full: ~30 s with --jobs 24
python3 tools/port/host_build.py --out DIR --host-only [--patch-dir PDIR] [--run]   # host/ changed: ~1 s
```
- `--host-only` reuses DIR's game objects (drafts spliced, stale names renamed), stubs, hostdata and vutext.o
  (DIR/state.json), recompiles host/ and relinks with the same command. It refuses when the rev's src/, include/ or
  config/ trees moved (rebuild fully; a host/-only commit needs none). gen_hostdata (~18 s) reruns only when host/ changes what it reads: a name the host objects leave for
  hostdata (host library exports excluded), or a host definition of a name hostdata.s defines or points to.
- `--patch-dir` overlays proposed src/ / include/ fixes (`diff -u` with a/ b/ paths) on the snapshot after the
  drafts, and recompiles the units they change (headers: every including unit, by `clang -MM`). Removing a
  patch undoes it on the next run (pristine copies in DIR/hc/pristine). The fork is never touched.
- **Checked:** full build twice in one DIR: identical binary; `--host-only` with nothing changed: identical;
  `--host-only` dropping and re-adding the patch set gives the full build's binary with that set, byte for byte.
- **Crash reports without gdb:** scratch `boot/segv3.so` (LD_PRELOAD; syscall-only handler on an alternate stack;
  SIGSEGV / BUS / ILL / FPE / ABRT / TRAP; registers, an EBP-chain backtrace inside the executable's LOAD segment,
  else the stack words in it) and scratch `boot/run.sh DIR [timeout]` (runs it, symbolizes with llvm-symbolizer-18).

## Crashes

| # | Where | Cause | Fix | File |
|---|---|---|---|---|
| 1 | ctor 5 `__sti__all_in_one_render_cpp` -> `cPS2ScratchPad_setLayout` -> `dma_waitFromScratchpadIdle` | reads D8 CHCR 0x1000D000 (EE DMA register); nothing mapped there | hwmap: the EE register, VU memory, GS privileged and scratchpad windows as zeroed RW memory at their PS2 addresses (constructor 101, MAP_FIXED_NOREPLACE, abort if taken) | host/plat/hwmap.c |
| 2 | ctor `__sti__aivisualeffectsmenu_cpp` -> `cAvalancheMenu` ctor -> `cMenu_addItem` | **flat view of a polymorphic class** (site: src/util/menu.cpp `cMenu_addItem` / `cMenu_remItem`, struct `cMenuList`, count at 0); on the host cMenu has clang's layout (vptr at 0), so NumItems read the vptr and Items[vptr] faulted | src patch: both become real members (`cMenu::addItem`, `cMenu::remItem`, + the remItem declaration) | patch 01_menu_items |
| 3 | `systemInit` -> `bxIop_initIop` -> sifrpc init stub | the SIF library | plat/iop: RPC init / heap init no-ops, reboot and module loads succeed at once, no module resident | host/plat/iop.c |
| 4 | `bxIop_rebootWithDnasImage` -> `sceCdInit` stub | libcdvd | plat/fs: libcdvd over the user's ISO by sector (below) | host/plat/cdvd.c |
| 5 | `systemInit`: `malloc` probe + `EndOfHeap()` | systemInit takes the arena from just past a newlib malloc probe; on the host malloc is glibc's, so cMemMan would take over glibc's heap | src patch: under HOST the arena starts at `PlatHeapStart()` (new include/plat/eemem.h); plat/mem maps 64 MB at 0x08000000 | patch 02_systeminit_heap, host/plat/mem.c |
| 6 | `cMemMan_initialize` -> dlmalloc `sYSMALLOc` (arena at mmap's default 0xF3xxxxxx) | dlmalloc / cMemMan do int math on addresses: an arena above 0x80000000 is negative | the arena is MAP_FIXED_NOREPLACE at 0x08000000 (above the executable and brk, far below the libraries) | host/plat/mem.c |
| 7 | `cMemBlockMan_initialize` -> ... -> `sYSMALLOc` | abi_check ARGS-FEWER (cubicspline.cpp:1922 / :1942 / :1978): `cDynamicMemMan::allocAlign` / `allocAlignHdr` / `free` are 1-argument C relying on MIPS $a1-$a3 passing through; `cMemMan_internalAlloc` passes allocAlignHdr 3 of 4 (retail leaves `top` in $a3 as the offset) | src patch (not in round abi's stage 2) | patch 03_abi_dynamicmemman_args |
| 8 | `FILESYS_init` -> `MEM_alloc` -> ... -> `dlmemalignhdr` heap corruption | abi: `operator_new__FUi` took 1 argument (headersize = a return address) | round abi stage 2 (fork b5933d86) | - |
| 9 | `CDVD_initFileSystem` reads `gFileSysOpts.builtinFiles` (+0x20) | gen_hostdata sized `gFileSysOpts` to the next splat label (4 bytes: splat cut the struct at D_00450C14, a field another unit names) and dropped the unreferenced D_ labels after it, so +0x20 read another object | gen_hostdata: an emitted label pulls in the adjacent D_XXXXXXXX labels after it (a struct's tail; a named label ends it); the static destructor list it reaches zeroes crt0's `crt_deregisterFrameInfo` | tools/port/gen_hostdata.py |
| 10 | `CDVD_initFileSystem` -> `sceCdGetToc` stub | | TOC of zeros (read, never used) | host/plat/cdvd.c |
| 11 | `cSSXApp_init` -> `cPS2ConsoleConfig` -> `sceScfGetSpdif` stub | libscf | plat/misc: NTSC-U defaults (English, MM/DD/YYYY, 12 h, S/PDIF off); RTC in Japan time, converted with the host time zone | host/plat/scf.c |
| 12 | `cSSXApp_init` -> `cPS2GraphicsMan_Init` -> `sceDmaGetChan` stub; then polls of D1 / D2 CHCR.STR, VIF1_STAT and GS CSR.FIFO | libdma / libgraph / libdev; zeroed registers never change | plat/gfx scaffolding (SDK calls on the register blocks); the MMIO trap layer (below) | host/plat/sdkgraph.c, hwmap.c, eedevices.c |
| 13 | `cPS2GraphicsMan_Init` (a no-C draft) | its two hand slot calls (SetDTV, SetViewportWindow1) read the retail vptr at +0x10D8: 0 on the host | RETAIL_VTABLES dual form in a scratch draft copy (`--draft-dir` is repeatable); belongs in tools/.harness/results | boot/drafts (scratch) |
| 14 | hang: GS_CSR read 575,119 times in 10 s | a poll for the next field; FIELD / VSINT changed only at kernel calls, and the loop makes none | the CSR catches up with the host clock on every trapped access | host/plat/eedevices.c |
| 15 | `cPS2GraphicsMan_flipDisplayBuffers` writes 0x30A38114 | the EE's uncached-accelerated mirror (`p \| 0x30000000`); also `\| 0x20000000` elsewhere (decision 2) | the arena and .data / .bss are memfd mappings, also mapped at +0x20000000 and +0x30000000 | host/plat/mem.c |
| 16 | `cPS2PadDevice::sampleButtons` -> `func_003FF708` (scePadPortOpen) stub | libpad | a digital pad on port 0, no button pressed; other ports empty | host/plat/pad.c |
| 17 | first disc read after `cSSXApp_init`: LSN -412308 (different each run) | abi ARGS-FEWER that abi_check missed (the callee has only a draft): `FILEDEV_readreq` passes `func_003E4648` 1 of 4 args | src patch | patch 04_abi_filedev_readreq |
| 18 | main loop, frame 1: `cPreStartScreen_render` -> `cLoadIndicator_render` reads NULL + 0x10 | **flat view of a polymorphic class** (site: src/main/gameload.cpp, `cGfx_1FC0 { char pad[0xE84]; stateTop; }` over cGraphicsMan's m_pCurrentDrawState: 0xE88 on the host) | src patch: the real member, seen as the unit's bitfield type | patch 05_pun_loadindicator_render |
| 19 | `initOnline` -> `func_0040B130` (the msifrpc client init) stub | every IOP module "loaded", so the game saw a network adapter | the loads of DEV9 / SMAP / SPDUART fail: EnableOnline stays 0 (net offline) | host/plat/iop.c |
| 20 | `initOnline` -> `cUsbKeyboard` -> `sceUsbKbInit` stub | libusbkb | init fails: no USB keyboard | host/plat/pad.c |
| 21 | loader thread: `cSSXApp_initload` -> `FILESYS_addbigsync` -> `FILESYS_completeop` -> `freehandle(NULL)` | the archive name was garbage: splat left `cSSXApp_modelBigFileName` as `.word 0x0047A8A0` (its string has no label), so the host kept a PS2 address | gen_hostdata: a numeric word whose value lies inside a data label becomes label + offset (102 words; the 256 left point into .text and are integers) | tools/port/gen_hostdata.py |
| 22 | loader thread: `SNDSYSI_init` -> `SNDPLATFORM_init` -> `sceSifAllocIopHeap` stub | audio: the snd platform layer starts SNDDRV on the IOP | plat/audio null driver at EA's seam: `SNDPLATFORM_init` / `_restore` replaced (host/replaced_functions.txt; host_build weakens exactly those game definitions) | host/plat/audio.c, host/replaced_functions.txt |
| 23 | `SSXAUDIO_Init` -> `cStreamInstance` -> `operator new` -> dlmalloc NULL + 4 | abi (abi_check NOPROTO / ARGS-MORE): `SNDSTRM_overhead` took 1 arg and called `SNDSTRM_overheadtap()` on pass-through registers; it returned 413 MB | src patch | patch 06_abi_sndstrm_overhead |
| 24 | `SSXAUDIO_Init` -> `cSpeechSys_CreateInstance` -> `cSpeechInstance::LoadEventFile` -> `BIG_locate` -> `BIG_typeofheader` reads NULL | abi NOPROTO seg_2DCAE8.c:6218 (+ ARGS-MORE :6243 / :6292 / :6431, streamsys.cpp:573 / :598): `BIG_locateentry` was `void(void)` calling `BIG_locateentryz()` on pass-through registers | src patch 07 (landed c4ddc724) | - |
| 25 | main loop: `cPreStartScreen::~cPreStartScreen` -> glibc "double free or corruption" | clang's deleting destructors call `::operator delete(void*)` (`_ZdlPv`), which bound to libstdc++'s (glibc free) on a block of the game arena | the global operator delete / delete[] route arena blocks (and their mirrors) to the game's `operator_delete` (cMemMan), others to free; host_build's shadow check allows them (INTENDED_SHADOW) | host/runtime/shims_cpp.cpp |
| 26 | `cStartScreen_update` -> `cFEStateMemCard_onCreateScreen` -> `cUIScreen_setData` -> `unpack` -> `unpackz` | abi NOPROTO seg_2B4578.c:1143 / :1194: `unpack` / `unpacksize` were `void(void)` forwarders | src patch 08 (landed c4ddc724; streamman's 1-argument call fixed with it) | - |
| 27 | hang: `cUIMenu_setUIData` -> `cList_size` never ends | pun RAW-OFFSET util/list.cpp: `cList::clear` wrote `*(void**)&mEnd = this` and `*(void**)this = this` (retail: the mpPrev words; host: the vptrs), so `addToEnd` built a 2-node cycle; `cList::last` read the same way | src patch 09 (landed c4ddc724) | - |
| 28 | `cMCOverlayManager_ManagerStart` -> `cPS2MemCard_startGetInfo` -> `sceMcGetInfo` stub | libmc | plat/save: libmc itself. First an empty card that kept nothing; since P9 a folder card that persists (SAVE.md). Port 1 empty. "No card" would stop on a popup waiting for a button | host/plat/memcard.c |
| 29 | `cMCOverlayManager_updateDeviceStateMonitor` -> `getDeviceState` reads NULL | abi RET-SRET movieplayer.cpp:3546: declared `int (void*)`, defined returning the 4-byte record `sMovieFlags_1B20` (i386: hidden result pointer) | src patch 10 (HOST-only branch) | boot/patches/10_abi_mc_getdevicestate |
| 30 | first popup: `cScreenPopup_onGainTransition` -> ... -> `cScreenPopup_changePivot` reads NULL | short out-buffer: `cUIThing::getSize(t3Vector*)` stores 12 bytes into 8-byte locals (`t2Vector` / `sVec2_A6A0`) at fepopup.cpp:1712 / 2103 / 2296 / 2838; at -O0 the 4 extra bytes overwrote the next local | src patch 11, both builds: the four locals become `t3Vector size;` (getSize writes a whole t3Vector; the cast and the unused `sVec2_A6A0` go). PS2 object identical (hcmp). festatecredits.cpp (box / iconSize: tARGB) and feasyncfile.cpp (pos / box: tRect) are 16-byte records: safe | boot/patches/11_getsize_t3vector_locals.patch |
| 31 | memcard check shows "no free blocks" (popup 20, waits for a button) | pun VIEW-CAST movieplayer.cpp `cMCOverlayManager::GatherDeviceInfo1` (`sMP_20C8 { pad0[0x344]; slots[]; ... cur; }`): the device fields landed 4 bytes early, iFreeSpace stayed 0 | src patch 12: the real members | boot/patches/12_pun_mc_gatherdeviceinfo |
| 32 | the FE load stalls in `FILESYS_waitop` (loader thread), the file queue stuck behind a failed read | plat/fs: `pread` with i386's 32-bit `off_t`: LSN 1292851 (MOVIES\EABIG.MPC, past 2 GB) gave EINVAL; the reader retried, then left the op pending | `_FILE_OFFSET_BITS 64` | host/plat/cdvd.c |
| 33 | logo movie: `RCMP_AV_PLAYER_GetFirstFrame` -> `SYNCTASK_run` -> `SNDSYS_service` -> ... -> `SNDPLATFORM_packetplay` -> `MIX_playinit` reads NULL + 0x40 | the EE software mixer (`sndmix`) is created by the real `SNDPLATFORM_init` (MIX_create), which the null driver replaced | first a null `SNDPLATFORM_packetplay`; now (crash 37) the host init creates the mixer as the real one does and the game's packetplay runs | host/plat/audio.c |
| 34 | `RCMP_DECODER_ChooseCodec` -> `PS2_SONY_CODEC_INTERNAL_Init` -> `sceMpegInit` stub | libmpeg (plat/movie) | a null movie at EA's AV player / video driver seam (decision 5; see plat/movie below): no codec is created | host/plat/movie.cpp, host/replaced_functions.txt (fork d95f2cc2) |
| 35 | (the build without debug patches) the FE load stalls after CHAR\ANM.BIG: loader thread in `FILESYS_waitop`, CD reader idle; with trace patches `iFILESYS_ExecCommand` once took an op of type 0 (a freed slot) off the queue | **abi NOPROTO seg_2DCAE8.c:1770**: `iFILE_delbigclosecallback` called `FILESYS_completeop()` with no argument (declared `void ()`); retail passes its own `$a0` (the request) through. On i386 the callee read a stale stack word (0x139: op index 0, type 1) and completed and **freed slot 0**, which still held a queued delbig op, so a later open reused the slot while it was queued. Timing-dependent because the stale word depends on what the previous call left there. Not the CD callback context: `CDVD_wakeReader` only does `iSignalSema`, legal both as a host interrupt and on the PS2's callback thread, and the reader completes in thread context on both | patch 13 (`extern int FILESYS_completeop(int)`, called with `request`); PS2 object identical (hcmp); to round abi | boot/patches/13_abi_delbigclose_completeop.patch |
| 36 | after the null logo movies: `cRealFE_render` -> libc `memcpy` reads 0xC | **pun** src/fe/fereal.cpp: the unit's `sFeVE` / `sFeWorld` views read the graphics manager's draw-state top at retail +0xE84; the host's `cGraphicsMan::m_pCurrentDrawState` is at +0xE88 (clang puts the vptr at 0) | patch 14: `feDrawState(graphicsMan)` reads the member; the pushes and pops go through it. PS2 object identical (the third form; the first two changed regalloc / the GrMan CSE); to round pun | boot/patches/14_pun_fereal_drawstate.patch |
| 37 | with the host init creating the EE mixer (crash 33's real fix): `SNDPLATFORM_packetplay` -> `MIX_playinit` -> `SFILTER_unpackxapfinit` -> `CEAXABLKDecf_CEAXABLKDecf` writes through a bad pointer | **abi**, four layers of argument pass-through: `CEAXABLKDecf_operator_new` / `_delete` and `CMTBLKDecf_operator_new` / `_delete` call `CODANew[0]()` / `CODADelete[0]()` with no argument (function-pointer table: abi_check does not flag the call; it flags the callers' ARGS-MORE at seg_2B4578.c:19428 / :19595 / :19729), and `SNDI_New` / `SNDI_Delete` call `SNDMEMI_alloc()` / `SNDMEMI_free()` unprototyped (NOPROTO :17330 / :17345, marked "unused"). Retail passes `$a0` (the size, the block) through; on i386 SNDMEMI_alloc got a stale size | patch 15: each layer takes and forwards its argument. PS2 object identical (hcmp) | boot/patches/15_abi_coda_allocators.patch |

Static constructors: all 39 run (after crash 2). `systemInit` completes after crash 10, `cAppMan_run` starts the
execution manager (loader thread 101, timer thread 99, INTC 3 handler; CDVD reader thread 12). `cSSXApp_init`
completes after crash 16 and `cAppMan_mainLoop` runs frames (cPreStartScreen) while the loader thread mounts every
BIG archive (crash 21) and starts the null sound driver (22). SSXAUDIO_Init completes after crash 24; cStartScreen's
memory-card check (cFEStateMemCard) passes after crash 31, the FE load reads FE.LUI / FE_1.SSH / the locale files /
ANM.BIG / IRR.DAT / BANKS.INF, and the FE state stack gets cFEStateTransition, cFEStateBackground and
**cFEStateTitle** (crash 32). cRealFE::update then starts the EA logo movie (cRealFE_mMovieList bit 1,
MOVIES\EABIG.MPC); the run stopped in its codec init (crash 34). With the null movie (plat/movie) the three logo
movies finish at once, the FE settles in **cFEStateTitle**, the press-start screen (crash 36 on its first frame), and
every 1800 idle ticks (30 s) the title's attract timer starts MOVIES\INTRO.MPC, which also finishes at once. The
abi fix of crash 35 removed the timing-dependent FE load stall.

## Milestone: the FE title / press-start state (2026-12-03)

The headless host run boots to `cFEStateTitle` and stays there: the three logo movies are skipped (plat/movie), the
title idles, and its attract timer starts the intro movie every 30 s, which is skipped too. Nothing is drawn, heard
or read from a pad (no renderer, no audio output, pad 0 idle).

**How to reproduce** (re-checked at fork 79ea4075, 2026-12-03: every src/ fix the boot needed has landed, so no patch
overlay; `B` = the scratch `boot/` dir, whose `drafts/` holds the boot draft cPS2GraphicsMan_Init.cpp, also in
tools/.harness/results_host). The harness draft cOVStateHUD1P_onRender2D needed a host fix after pun5 moved the
unit's sRace_9AD0 view to the PS2 side: it reads cAI's Riders[] / Players[] / Computers[] / NumberOfPlayersAllocated.
```
python3 tools/port/host_build.py --out $B/hhead --rev HEAD --jobs 24 \
    --draft-dir $B/drafts --draft-dir tools/.harness/results_host                       # full: ~30 s
python3 tools/port/host_build.py --out $B/hhead --rev HEAD --host-only \
    --draft-dir $B/drafts --draft-dir tools/.harness/results_host                       # host/ only: ~1 s
cd $B/hhead && SSX3_ISO="/mnt/c/Users/<user>/Desktop/Development/Repositories/ssx-decomp-project/SSX 3 (USA).iso" \
    ./ssx3_host > /dev/null 2> run.err &       # kill -USR2: EE thread dump; kill -TERM: trap table, then exit
```
Expected stderr (seconds from start, WSL2, the ISO on the Windows side):
```
 0.6  [thread] CreateThread 2..5 (CDVD reader 12, loader 101, timer 99, dma kick 5)
 0.9  [audio] SNDPLATFORM_init: null driver (no sound); EE mixer: 36000 Hz, 16 voices, 2 channels
 3.5  [movie] data\movies\eabig.mpc: skipped (null movie: no decoder, no audio)
 3.55 [movie] data\movies\thx.mpc: skipped ...
 3.6  [movie] data\movies\intro_dj.mpc: skipped ...
38.7  [movie] data\movies\intro.mpc: skipped ...      then every 30.08 s (cFEStateTitle::onUpdate: 1800 idle ticks)
```
The thread dump at the title: thread 1 (main, 100) in `cPS2ExecutionMan_wait` (the frame wait), 2
`CDVD_readerThread` (12, idle), 3 the loader (101, idle), 4 the timer thread (99), 5 `dma_runKickThread` (5).

**Soak (10 min at the title, 2026-12-03; scratch `boot/soak/soak.py`: samples /proc and the shim / FILESYS tables
every 10 s, then USR2 / USR1 / TERM).** Nothing grows. All 60 samples: RSS 16384 kB (anon 256 kB), VSZ 218188 kB, 5
host threads, 4 fds; 5 EE threads, 14 semaphores (count sum 8, waiters 4-5: the frame wait flickers), 0 alarms, an
empty interrupt queue; file ops 0 / 32 busy and `opcount` 345 throughout (the title reads nothing). 22 movie lines (3
logos, then the intro 19 times, 30.08 s apart). The final thread dump matches the one above. The trap counters grow
with frames, not leaks: ~36,150 frames (D2_MADR writes, one per frame: 60.3 Hz), and ~47 M trapped accesses in
all (10.5 M reads, 36.5 M writes; ~78 k/s, each one a SIGSEGV + SIGTRAP pair), about 1,300 per frame, mostly the
scratchpad DMA (D8 CHCR / MADR / QWC / SADR, ~4.1-4.2 M each) and GIF / VIF1 FIFO packet writes (108 k each). That
is the cost the move to EA's gfx seams removes (the trap layer is scaffolding).

## Host-divergence risks (not yet fired)
- **`FILESYS_addbig`'s found path returns `(int)fileOp`** (a retail quirk, confirmed in the asm: the op's address,
  not a handle). A caller that decodes it as a handle takes the op index from byte 3: on the PS2 byte 3 of a
  main-RAM address is 0 or 1; an op record in the host arena (0x08000000) gives 8, another slot. It did not fire in
  the boot (traced). If it does, the faithful host fix is the arena placement or an index mask in the platform
  layer, not a game change. Report first.

## Platform pieces (host/plat)
- **hwmap.c + eedevices.c: the MMIO trap layer (boot scaffolding;** since round NOFAULT only a development build's
  net: WIN32.md, "Hardware registers"**).** The EE register, VU memory, GS privileged and
  scratchpad windows sit at their PS2 addresses. The 16 EE register pages and the 2 GS pages are PROT_NONE: an access
  faults, the handler unprotects the page and single-steps the instruction (EFLAGS.TF), and the SIGTRAP after it
  applies the register's behaviour and protects the page again. No instruction is decoded. Behaviours, each the
  minimum an init or a poll needs: DMA completes at once (STR clears, MADR / QWC advance, D_STAT.CIS, the channel's
  DMAC handlers when CIM is set), SPR channels copy, VIF / GIF / IPU / SIF data is dropped (headless); D_STAT /
  I_STAT write-1-to-clear, the mask halves write-1-to-toggle; timers 0-3 count from the host clock and raise INTC
  9-12 at compare; GS CSR reads FIFO-empty and gets FIELD / VSINT from the clock. No VIF / GIF / GS command is
  interpreted. Every trapped access is counted per register with the first instruction that made it, and the table
  is printed at exit, on SIGUSR1 / TERM / INT / ABRT and on a crash: the inventory of hardware the host still
  touches. Faults elsewhere go to the previous handler (never swallowed). The plan stays: the gfx and timer users
  move to EA's seams (a null or real cGraphicsMan, a host TIMER_), and the traps remain as a logging safety net.
  Windows can do the same with a vectored exception handler and the trap flag.
- **sdkgraph.c:** libdma / libgraph / libdev calls of cPS2GraphicsMan's setup, on the trapped registers.
- **eekernel.c (plat/thread):** EE threads are host threads; exactly one runs (the "EE baton"); strict priority,
  FIFO within a priority, preemption only when a higher priority becomes ready; semaphores (FIFO waiters), sleep /
  wakeup, alarms (H-sync ticks), INTC / DMAC handler tables. Interrupts are virtual and delivered at scheduling
  points (every kernel call, and the idle loop when every thread waits): vblank INTC 2 + 3 at 59.94 Hz, alarms, and
  device completions queued by other modules (`HostRaiseInterrupt`). `di` / `ei` mask delivery. A deadlock (every
  thread waits and no source can wake one) is fatal with a thread dump.
- **iop.c** (module loads succeed except DEV9 / SMAP / SPDUART: net offline), **cdvd.c** (`SSX3_TRACE_CD=1` logs
  every read), **mem.c** (arena and mirrors), **scf.c**, **pad.c** (libpad digital pad on port 0, no USB keyboard),
  **memcard.c**, **hostlog.c**.
- **The disc:** the game reads sectors (LSN) and parses ISO 9660 itself, so plat/fs serves libcdvd from the user's
  ISO, read-only, at the path in `SSX3_ISO` (here `/mnt/c/.../SSX 3 (USA).iso`); nothing is copied. The fork's
  `disc/` holds only the ELF, and an extracted directory could not serve sector reads.
- **The arena:** 64 MB at 0x08000000 (crash 6). It and the executable's .data / .bss are also mapped at
  +0x20000000 and +0x30000000, the EE's uncached views (crash 15); thread stacks and libraries are above 0xF0000000,
  where OR-ing those bits changes nothing.
- **Replaced game functions:** `host/replaced_functions.txt` (SYMBOL MODULE REASON per line) lists game functions
  host/ replaces at a platform seam (PLATFORM.md principle 3). host_build weakens exactly those in copies of their
  game objects (OUT/hc/replaced), logs them, keeps any other host / game collision a duplicate-symbol error, and
  warns about a same-object call to a replaced entry that has no relocation (it would still run the game's body).
  First use, SNDPLATFORM_init / _restore in seg_2B4578.c.o: no such call (all intra-object references relocate).
- **memcard.c (plat/save, round P9):** libmc over a folder card (SAVE.md): port 0 is `<save dir>/mc0`, always
  formatted, created empty on the first boot; port 1 empty unless `SSX3_MC1=1`. Every command finishes at once
  (sceMcSync 1, then -1 idle). Saves persist; the boot autoload finds them.
- **shims_cpp.cpp:** the global operator delete (crash 25).
- **audio.c (plat/audio, null driver):** replaces `SNDPLATFORM_init` / `_restore` (manifest). Its init does the
  EE half of the real one: `SNDDRV_buildIopCommandBuffer` (the SPU / IOP-CPU voice block that the game's voice bodies,
  `SNDPLATFORM_stop` / `_setpitch` / `_setfxlevel` / ..., write: kept, never sent) and `MIX_create` with the real
  init's configuration (36000 Hz, 16 voices, 2 channels at the title), so the game's `SNDPLATFORM_packetplay` runs
  (crash 37). Not started: the IOP modules / RPC, `SNDDRV_thread` and the vblank tick, so `MIX_audio` never runs,
  no voice sounds or ends, and `SNDSYSI_timerservice` (run per mixed buffer) never ticks. Open risks: an SPU voice
  needs its bank downloaded (`SNDPLATFORM_download`: SIF DMA to sound RAM) and never ends without the IOP's reply
  (`SNDDRV_getEndedVoices`); the title plays no effect, the FE's button sounds will be the first.
- **movie.cpp (plat/movie, null movie; fork d95f2cc2):** replaces EA's PS2 AV player at its seam (manifest:
  `RCMP_AV_PLAYER_Init` / `_GetFirstFrame` / `_GetFrame` / `_IsTimeForDecode` / `_SetSpeed` / `__AV_PLAYER`) and the
  video driver factory `SSX_VD_create` (a driver that draws nothing). `cMoviePlayer` and the player's other bodies
  (constructors, Pause, `IsAudioFinished`, SetVol, GetSubtitle) are the game's: with no frame and no audio object,
  `IsAudioFinished` says 1 and the movie finishes on its first update. Each movie logs `[movie] NAME: skipped`.
- **Diagnostics:** `SSX3_TRACE_CD=1` (every read) / `=2` (each change of file) names each read by its ISO 9660 file
  (the image's directory, walked once). `kill -USR2` dumps the EE threads with each one's last blocking call
  (`waitFrom`: the WaitSema / SleepThread caller and two frames above). Scratch: `boot/prof.so` + `prof.py` (SIGPROF
  sampler: EIP + EBP chain, `PROF_OUT=file`), `boot/patches_debug/9*_trace_*.patch` (allocation names in
  cMemMan_alloc, popups, the memcard state, FILESYS exec / queue / complete).
- **host_build:** a full build clears `drafts/orig` (the pristine unit copies drafts splice into): copies left from an
  older rev made 3 drafts fail after abi3.
- **Drafts:** `--draft-dir` is repeatable (tried in order, before allc/ and results/); the boot's fixed drafts are
  in the scratch `boot/drafts/` and go first: `--draft-dir boot/drafts --draft-dir tools/.harness/results_host`.

## Memory layout (rounds B1 and B2, 2026-12-06)

Everything the game addresses must lie below 64 MB: the world cache keeps addresses as (address >> 2) in 24 bits
(RACE.md crash 3, WIN32.md "Memory layout"). Below that line sit the executable and the game arena, on both hosts:

| Range (Linux) | What |
|---|---|
| 0x00100000- | the image (0x00400000 before B2): .rodata, .text, .data / .bss (the game's, host/, pc/ statics) |
| image end - 0x013FFFFF | the C library's brk heap (its start-up allocations), then free; malloc continues in mmap |
| 0x01400000-0x03FFFFFF | the game arena (44 MB; host/plat/mem.c ARENA_BASE, ARENA_SIZE) |

Windows: the image's .text, .rdata, .data with .bss, then its `.arena` section from the end of .bss to past 64 MB;
the arena is the part from ARENA_BASE up (WIN32.md).

**What broke.** The image grows with each PC feature, mostly in .bss (host statics), and every constructor before
`MemMapRam` allocated from the brk heap that starts right after it: about 400 KB. Round UX2 (768 KB
of static quad lists) and round R2E (22 KB of catch bits, the -O0 image then 388 KB below 0x01000000) put that heap
across the arena's start before it was mapped ("cannot map the game arena"; UX1.md 9.6, TRICKY.md 23.7).
- *Fix 1 (fork d80a6c19):* `ReserveArena` in mem.c's `.preinit_array` function holds the arena's range (PROT_NONE,
  MAP_FIXED_NOREPLACE) before any library or game constructor runs. The kernel refuses a brk that reaches a mapping,
  so the heap stops below the arena and glibc's malloc continues in mmap; `MemMapRam` maps the arena over the
  reservation. Only the image itself can now reach the arena.
- *Fix 2 (fork 47fe02c8):* the arena moved from 0x01000000 (48 MB) to 0x01400000 (44 MB), on both hosts
  (`host_win32.ARENA` too): 4 MB more room below it.
- *Fix 3 (round B2):* the image base at 0x00100000, the PS2 executable's own address, on both hosts (3 MB: Linux
  `-Wl,--image-base` in tools/port/host_build.py, Windows `host_win32.IMAGE_BASE`, both from that one constant; mem.c
  `IMAGE_BASE` sizes the Windows `.arena` section, now 63 MB, and layout_check fails when they disagree or an image
  is not there), and host/plat's three static buffers over 64 KB on the heap, allocated at first use: cdvd.c's
  `gTraceFiles` (416 KB, the disc trace's file table), console.c's `gScroll` (80 KB, the scrollback ring) and
  memcard.c's `GetDir` context (68 KB). The game never stores their addresses, and the rollback set (the game's own
  .data / .bss between host_build's data marks) never held them. host/ static data: 1,116 KB -> 552 KB at -O0.

**Measured** (fork b4a5bd9a; the image's end: the last writable LOAD segment, page aligned / the PE's `.arena` start):

| Build | Image end | Room below 0x01000000 (before) | Room below 0x01400000 (after) |
|---|---|---|---|
| Linux -O0 | 0xFAA000 | 344 KB | 4,440 KB |
| Linux -O2 | 0xDD1000 | 2,236 KB | 6,332 KB |
| Windows -O0 | 0xF76000 | 552 KB | 4,648 KB |
| Windows -O2 | 0xDF0000 | 2,112 KB | 6,208 KB |
| -O0 at fork 40d36cda (R2F) | Linux 0xFE4000, Windows 0xFAF000 | - | 4,208 KB, 4,420 KB |

Round B2 (fork 8c2bbe8d, round R2G, + B2's patch; the image from 0x100000; at 47fe02c8 the gain was the same,
3,636 KB on every build):

| Build | Image end | Room below 0x01400000 (at 8c2bbe8d) | Room (B2) |
|---|---|---|---|
| Linux -O0 | 0xBC2000 | 4,804 KB | 8,440 KB |
| Windows -O0 | 0xB8D000 | 5,016 KB | 8,652 KB |
| Linux -O2 | 0x9E8000 | 6,700 KB | 10,336 KB |
| Windows -O2 | 0xA06000 | 6,580 KB | 10,216 KB |

At fork a1a8abcf (N4 + N4B: pc/net/rollback.cpp 227 -> 259 KB) + B2, -O0: Linux 8,396 KB, Windows 8,604 KB.

The brk heap at -O0: from the image's end, 400 KB of constructor allocations when the arena is mapped, as before (at
47fe02c8 + B2: 0xC57000 to 0xCBB000), so it now has about 8 MB before the reservation. Windows: WIN32.md "Memory
layout", round B2 (the loader's early allocations below and above the image, measured with `SSX3_MEM_MAP=1`).

The brk heap: the image's end at start-up, then 400 KB of constructor allocations before `MemMapRam` at both levels
(-O0: 0xFAA000 to 0x100E000; -O2: 0xDD1000 to 0xE35000); at R2E's -O0 build (end 0xF9F000) it stopped at 0xFE2000,
under the reservation, and continued in mmap. Both hosts' builds start (LayoutCheck passes) and the classic race is
identical at -O0 and -O2 with the arena at 0x01400000 (and at -O0 on 40d36cda). With it, the imported Megaplex race
ends at race tick 18,201 as with the old arena, and the 6-human loopback race (Windows -O2) runs: 524 hashes checked
per client, 0 bad, 6 finishes, standings agree.

The arena's use: dlmalloc's high-water mark (`PlatArenaHighWater`: heap + max_sbrked_mem) sampled every 20 ms by a
scratch watcher thread and logged at each new megabyte, so each figure is within 1 MB below the true peak.

| Run | Arena used (high water) |
|---|---|
| The online hub (pc/ui, the rider pictures loaded, Riders and Profile tabs), Linux -O0 | 5.8 MB |
| A new career, Transport to Snow Jam's race, 420 s, Linux -O0 | 19.1 MB |
| Imported Megaplex race, 1 human (autopilot) + 5 AI to the end (18,201 ticks), Linux -O0 | 21.5 MB |
| 6-human loopback race (Windows -O2): the dedicated server (no presentation pool) | 24.2 MB |
| The same race's clients: game heap below the pool / the pool's peak | 20.3 MB / 4.4 MB |

So the 44 MB arena keeps 18 MB over the heaviest run (the server), and an online client's game heap (28 MB below
the 16 MB presentation pool, host/plat/rollset.c) keeps 6.7 MB over its 21.3 MB worst case. Earlier figures agree:
the career's "heap free low" of 30.5-33 MB of 48 (CAREER.md), the retail race's 18.8 MB (ROLLBACK_HOST.md).

**The gate.** `tools/port/layout_check.py` (tools/full_check.sh, the -O0 and -O2 legs) prints each image's span and
room below the arena and fails under 2 MB; it also prints the classic run's brk heap (`[mem]` start-up line: "the
image ends N KB below the arena; brk heap end X at start-up, Y now") and fails when `host_win32.ARENA` or
`IMAGE_BASE` and mem.c disagree, or when an image does not start at `IMAGE_BASE`. The Windows start-up line gives the
same room ("N KB below the arena"). Since round B2 it also prints the host/ and pc/ static data (.data + .bss of
OUT/host/*.o) with the five largest objects, so a round sees its own growth, and a WARNING (not a failure) for an
object that grew by more than 256 KB over tools/port/layout_baseline.txt (the accepted KB per object of 16 KB or more;
`--write-baseline` after an accepted growth, from an -O0 build). `SSX3_MEM_MAP=1` logs what occupies the address
space below 0x10000000 when the arena is mapped (both hosts: "[mem] map" lines).

**Growth, and the next levers.** The Windows -O0 image's .data / .bss was 0x912000-0xA5D3B4 at round W0 (12-03) and
is 0xAA8000-0xF6C000 at R2E (12-06): code +1.6 MB, static data +3.5 MB in three days. The 4 MB this round made is
days of growth at that pace, not weeks. In order of cost:
- *Large host statics on the heap.* Host-only buffers whose address the game never stores (the rollback set holds only
  the game's own .data / .bss, between host_build's data marks) belong in malloc'd memory (Linux: the brk heap below
  the arena, or mmap above 64 MB; Windows: the process heap, above the image). Round B2 moved host/plat's (cdvd.c,
  console.c, memcard.c: 564 KB); round R2G pc/tracks/race.cpp's and particles.cpp's (fork 8c2bbe8d). Left, in the
  rounds' own folders (pc/net, pc/tracks; a later round), at 8c2bbe8d: pc/net/race.cpp 899 KB (four 116 KB profile
  tables), pc/tracks/sounds.cpp 451 KB, pc/net/rollback.cpp 227 KB (259 at a1a8abcf), pc/tracks/hits.cpp 135 KB,
  pc/tracks/results.cpp 132 KB: about 1.8 MB. host/ objects of 50-100 KB stay (rollset.c 100 KB in 32 KB tables,
  settings.c, uigroups.cpp, pcgraphicsman.cpp).
- *The image base*: done in round B2 (0x100000, 3 MB on each host). It cannot go lower: below 0x100000 the Windows
  loader's early allocations (WIN32.md) and MEMSYS_validaddress's lower bound.
- *The arena* again: the pool's peak was 4.4 MB of 16 MB, so a smaller pool (rollset.c POOL_SIZE) would let the arena
  start higher with the clients' margin kept.
