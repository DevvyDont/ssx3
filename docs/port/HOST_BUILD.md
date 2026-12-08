<!-- Published copy of the working note port/HOST_BUILD.md (privacy-scrubbed and regenerated): do not edit it here. -->

# Host build skeleton (M8 step 4): plan and status

*Started 2026-12-01. The design is PLATFORM.md ("Stub order"); this file tracks the execution.*

**Decisions in force:**
- **Vtables:** option (a). Clang lays out polymorphic classes its own way and uses real virtual calls. Under `-DHOST`,
  `CHECK_OFFSET` / `CHECK_SIZE` accept a polymorphic class (fork ca096a14). Plain structs keep their retail-layout
  checks.
- **Target:** Linux i386 in WSL first (clang 18 + lld + the multilib libraries, installed 2026-12-01), Windows before
  graphics. Flags: `clang -m32 -malign-double`.
- **PS2 build:** stays byte-identical. Host changes sit behind `HOST` / `!__R5900__`, or in new files; every round
  is full_check-gated.

## Measuring
- `python3 tools/port/host_compile.py [--rev REV | --worktree]`: the step 0 number, i.e. units that compile for x86
  with code generation, so the assembler sees the inline asm too. It works from a `git archive` snapshot.
- `tools/.venv-clang/bin/python tools/port/host_parse.py`: parse-only error kinds for both targets
  (HOST_PARSE.md).

| date | fork | units compiling | distinct errors | inline asm | layout | other |
|---|---|---:|---:|---:|---:|---:|
| 2026-12-01 | ca096a14 | 290 / 429 | 1,349 | 1,074 | 55 | 220 |
| 2026-12-01 | b30b7651 (vu1a) | 293 / 429 | 1,193 | 910 | 55 | 228 |
| 2026-12-01 | b38720ad (vu1b) | 293 / 429 | 1,183 | | | |
| 2026-12-01 | 662aaf50 (vu1c) | 294 / 429 | 1,066 | | | |
| 2026-12-01 | c5ecaa8b (vu1d) | 295 / 429 | 1,032 | 761 | | |
| 2026-12-01 | 3dcc6963 (fpu1a) | 301 / 429 | 957 | 683 | | |
| 2026-12-01 | c7625c36 (fpu1b) | 303 / 429 | 988 | | | |
| 2026-12-01 | f02c5de0 (fpu1c) | 305 / 429 | 1,011 | | | |
| 2026-12-01 | 32cbb779 (hd2a) | 323 / 429 | 1,315 | 1,063 | 21 | |
| 2026-12-01 | 3787bba4 (hd2b) | 346 / 429 | 2,542 | 2,211 | 6 (frame_state, dropped unit) | |
| 2026-12-01 | e9cb9f76 (hd2c) | 357 / 429 | 2,673 | 2,443 | 6 | |
| 2026-12-01 | 8439e195 (asm2a) | 394 / 429 | 938 | 802 | 6 | 25 needed units left |
| 2026-12-01 | 1791f0e7 (asm2b) | 410 / 429 | 573 | 454 | 6 | 9 needed units left |
| 2026-12-01 | adb79ab8 (asm2c) | 411 / 429 | | | 6 | 8 needed units left (6 only on microprogram sites) |
| 2026-12-01 | b22419f1 (asm2d) | 412 / 429 | | | 6 | 7 needed units left (6 only on microprogram sites) |
| 2026-12-01 | 44416055, a73d2327, ac4794d6 (asm2e-g) | 413 / 429 | | | 6 | 6 needed units left, all only on VU0 microprogram sites |
| 2026-12-01 | 7f5af0ac (vu0p) | 419 / 429 | | | | step 0 done: every needed unit compiles |

Note: "distinct errors" grows as units get past their semantic errors, because clang reports a unit's asm errors
only at code generation. At hd2b, 83 units fail: 10 are SDK / runtime units the host drops, so 73 are needed; 11 of
those fail only on their inline asm.

**Host layout rules** (include/layout.h): polymorphic classes use clang's layout (vtable option (a));
`HOST_OWN_LAYOUT(T);` before a type's checks marks a runtime-only type (never read from disc or a save, never copied
raw) that may use clang's layout; everything else, including records copied raw (replays, saves), keeps the PS2
layout, with `bool32` for its flags (ee-gcc's bool is 4 bytes) and int64_t / ulong for the EE's 64-bit `long`.

## Steps
0. **It compiles** (done 2026-12-01, fork 7f5af0ac: 419 / 429, all but the 10 dropped units):
   - **vu1:** a shared VU0 helper header, include/vu0.h. Its PS2 branch is the existing asm, moved (full_check
     `--moved-asm`); the host branch is C. With an agent.
   - **hd2:** 64-bit `long`. On the EE `long` is 64 bits, on i386 32: `sAnimModelPart::mask`, `cAnimModel::mask`,
     tEventFlags / tRewardBits words, and ~960 `long` lines (most in the SDK / libc units, which the host drops).
     Retype the game's 64-bit `long`s to a common typedef (`ulong` exists in include/common.h) that is `long` on the
     PS2, so the type and mangling are unchanged, and `long long` under HOST. Plus the ~160 dialect errors left
     after hd1.
   - **Finding (vu1c):** clang reports a unit's asm errors only once the unit has no semantic errors, so a unit
     compiles only when its own asm is its last error. 25 units are in that state; most fail on the FPU helpers
     (`sqrt.s` / `abs.s` / cvt), so that round moves the units-compiling count more than further VU0 work.
   - **Then:** the FPU helpers (`sqrt.s`, `abs.s`, cvt), the 128-bit moves and the `syscall` / `sync` sites, then
     the units that remain.
1. **It links** (measured by tools/port/host_link.py; docs/port/HOST_LINK.md: at ac4794d6, 9,760 undefined, 0
   duplicate strong definitions). Order:
   1. Compile with `-fno-pic`, link with `-no-pie`; drop `seg/ctor_1218` with the SDK / runtime units and crt0.
   2. Fix the 433 binding mismatches (373 functions: C++ prototypes that relied on ee-gcc mangling, definitions
      without the asm label their callers use) with asm labels or real member definitions. Defining a key function
      as a member also makes clang emit the vtable for 18 classes.
      **Done 2026-12-01** (round bind, fork 71c6a4f2 .. 6da7fd61): ~1,000 calls became real member calls, binding
      mismatches 433 -> 101. (g) left: 334 = 190 prototype-class scaffolding (item 3), 90 for the vtable rounds
      (old-ABI dtor rows, virtual-base thunks, classes keyed on a C-only dtor), 24 classes keyed on a member with
      no retail function (a class-model round), 19 prototypes inside FAKEMATCH blocks and 6 one-offs (stage link1),
      1 key function without C (cMCOverlayManager::SetState). STATE: tools/.harness/flat/STATE_bind.txt.
      Free / member pairs left (Windows thiscall): ~3,160 symbols, ~13,800 calls; ~5,370 of those calls convert by
      bind's rules (a member-calls round of its own, later).
   3. Under HOST, real class definitions for the 24 prototype classes (`*_classes.h` scaffolding, 175 names); the 3
      interfaces with no retail table (cSoundManager, cCameraTarget, cBxReplayFrame) become pure.
   4. `gen_hostdata.py`: the 8,521 data-only labels (257 KB data + 437 KB .bss) from the user's splat output, never
      committed; drop the 2.95 typeinfo, `crt_ehFrameTable`, `.lit4` and jump tables; 409 labels hold pointers.
      **Done 2026-12-01** (tools/port/gen_hostdata.py, docs/port/HOSTDATA.md): 9,679 labels, 700 KB, 1,783 pointer
      relocations, all checked against the retail ELF; undefined 9,760 -> 1,487 (host_link.py --extra-obj). Open:
      22 zero-initialized objects whose host layout differs (a polymorphic singleton, the avalanche node array, 20
      that get a retail vptr at run time) need host storage of their host size; the 20 go with the VPTR_OF
      conversion.
   5. The 48 referenced no-C functions from their harness drafts (play-tested in the all-C PS2 build).
      Round hl (2026-12-01, tools/port/host_build.py, docs/port/HOST_LINK_STEP1.md): 54 referenced now; 44 compile
      for the host (fixed copies in tools/.harness/results_host); 10 left: 6 need a vu0.h helper call, 3 MMI
      (func_0030ECD8, func_0030F2B0, func_00374D00), func_003CB540 (the audio resampler) needs a C port.
      **Done** (same day): all 54 compile and link; each changed piece checked against an emulation of its asm
      (vu0_equiv / eqx, planted bugs). Link at fork 7cf36bce: 831 undefined = 583 bindings + 248 retail vtables.
   6. 16 runtime shims (soft-float `dp*` / `fp*` called by name, `__rtti_*`, `__errno`, `__main`, 2 newlib). Done (fork
      host/runtime/shims.c). The 9 fptodp / litodp caller declarations now say double (bind_f, fork 6da7fd61), and
      the shims follow fp-bit's NaN rules (85 / 86 cases bit-identical; a float NaN is quieted by x87 on return).
   7. Weak named-abort stubs only for the 156 SDK / hardware callees and the 6 Plat* functions. Done (fork host/: 186
      names incl. 43 absolute addresses; Plat* are real functions in host/plat/eesystem.c). Link at round hl: 882
      undefined = 624 bindings (round bind) + 248 retail vtable reads (VPTR_OF / VPTR_AT) + 10 drafts.
   8. The 6 VU0 units when round vu0p lands.
   - The retail vtable uses (VPTR_OF / VPTR_AT: 405 hand calls, 366 vptr stores, 174 raw references; the 248
     undefined `_vt$` names): docs/port/VTABLES_HOST.md, rounds vh0-vh5, user-approved `#if RETAIL_VTABLES` dual
     form. tools/port/vslot_check.py (in full_check) also found 215 overrides the fork's classes don't declare
     (a host virtual call there runs the base's function): stage vh0b.
   - **vh0-vh3 done 2026-12-02** (fork 6da7fd61 .. e8c5817a, 648 dual-form sites): no host object references a
     retail vtable label (248 -> 0), every C-name constructor call whose result is used is a new-expression
     (ctor_ret_check 355 used / 44 args -> 0 / 0), and the flat classes (cSSXScriptEngine, cScreenKeyboard,
     RCMP_SYSTEM, the online events, ...) are real C++. Link at e8c5817a: 9,160 undefined, 219 of them (g).
2. **And onward:** `main` → `systemInit` → `cAppMan_run` → `cSSXApp_init` → the main loop runs (PLATFORM.md steps
   2-5). Known prerequisites for the first boot, from the vtable rounds:
   - **Hand virtual calls: done** (vh4, fork 17fbb258): 405 -> 4, none on the boot path; host calls through view
     classes 320 -> 0 (VTABLES_HOST.md status).
   - **Virtual-base constructor labels: done** (vh3n): cRider is built once; full_check keeps the count at 0.
   - **Global new / delete:** tagged new reaches cMemMan_alloc, but the host's plain delete / delete[] (103 _ZdlPv,
     1 _ZdaPv) go to libstdc++. Bind the global operators to the game's allocator before boot.
   - **Static initialisers:** the host boot must run the __sti__ functions (RCMP_rcmp_sys is built in place by one).
   - cDynamicSprayFX__cDynamicSprayFX is still a host alias of the undefined `_$_15cVbDtor002DF1C8` (nothing
     relocates against it today).

## Landing a host / pc round (round X1, 2026-12-04)

**The build's inputs are all in the fork.** The drafts of the functions src/ keeps as asm are vendored in
`host/drafts/<sym>.cpp`, 69 files: the 66 the host link splices, plus 3 more (cBlockMan_init, func_003AF7F0,
func_003D8598) that `abi_check` / `offset_check` / `pun_check --drafts` splice (kept units, never referenced by the
link). `host_build.py`, the checkers and `play.sh` read them by default. `--draft-dir D` still puts an agent's fixed
copies first. `tools/.harness/results_host`, `allc` and `results` are no longer read by the host tools; the PS2
all-C build (`tools/gen/allc.py`) still reads them.
- **Vendoring** (`tools/port/vendor_drafts.py`) copies each draft from the harness in host_build's old lookup order.
  Its `#if EE_INLINE_ASM` PS2 branches are dropped, and the `#else` host branch is kept. That affected 7 drafts:
  func_003CB540 (a 400-line hand-written routine), the VU0 / MMI asm of func_0030ECD8 / func_0030F2B0 /
  func_00374D00, and the sqrt.s / cvt.w.s helpers of func_0031C128 / func_0031C228 / func_003BC0B0. The audit
  (`--audit`, a full_check step) fails on INCLUDE_ASM lines, EE_INLINE_ASM, asm statements (asm labels are fine),
  splat markers and initializers of 64 numbers or more. To fix a draft, edit `host/drafts/<sym>.cpp` in the fork.
  `vendor_drafts.py --only SYM` re-vendors one from the harness.
- **Proof** (fork e88ada73): the old tools with the harness dirs, and the new tools with host/drafts, built with the
  same paths. The Linux `ssx3_host` is byte-identical, and so are all 419 ELF game objects. drafts.tsv agrees on
  symbol / result / unit (66 ok). On win32, the COFF objects are identical once their TimeDateStamp is zeroed. The
  exceptions are the 4 units holding the 7 stripped drafts, which differ only in their `-g` line tables (the
  dropped lines shift them) and are identical after `--strip-debug`. The .exe then differs only in the PE
  timestamp and the CodeView build id. The abi / abi --drafts --fnptr / ctor_ret / pun / offset counts and
  cc_check (0 fatal) are unchanged.
- **`--host-only`** refuses ("rebuild fully") when the drafts differ from the full build's (a digest in state.json),
  as it does for src/ include/ config/. play.sh rebuilds fully then.
- **pc/** (ssx3/pc/README.md) compiles with host/'s flags on both targets (`--pc-dir`, default the fork's pc/;
  objects `pc_<path>.o`, linked as platform objects). cc_check (`--pc-dir`), abi_check and ctor_ret_check (and
  offset_check / pun_check through abi_check's units) cover pc/ too. host/drafts is in none of the host/ scans.

**full_check's host steps,** after the link, trap_check and odr_check:
1. `classic_check.sh`: the classic determinism gate (below). Its reference is `tools/.harness/baseline/classic.txt`;
   `--accept` promotes this run's ticks (`classic_last_check.txt`), as for the other baselines. The first run
   records "no baseline yet".
2. `vendor_drafts.py --audit` on the fork's host/drafts.
3. `override_check.py`: the originals of host/replaced_functions.txt's functions against `host/overrides.sha`, and
   the PC_HOOK registry. An intended change is accepted with `override_check.py --update` after re-reviewing the
   override, and `host/overrides.sha` is committed with the round. full_check --accept never does this.

**The ODR gate** (round B2, `tools/port/odr_check.py OUT`, under a second). It fails on an inline function, implicit
ctor / dtor or vtable that two host objects define differently. Many units declare a local view of a type (a helper
struct with EA's constructors), and two views with one name are one C++ symbol: at -O0 nothing is inlined, so every
caller runs the copy the linker kept. Round B2's case: src/object/instanceman.cpp's `t4VectorWXYZ(w, x, y, z)` and
bx/ps2main.cpp's `t4VectorWXYZ(x, y, z, w)` shared `_ZN12t4VectorWXYZC2Effff`, so cMeshAnimNode::update built
its step quaternion as (cos, s*ax, s*ay, s*az) in x, y, z, w and turned every broken-object piece by about 180 degrees
a tick (shards, gates, tree leaves flickering every other frame; PS2 unaffected, where g++ 2.95 inlined the right
copy). The check reads OUT/hc/obj, OUT/host and OUT/drafts/test as ELF, clears each copy's relocated fields and
compares the targets instead (a name, a string literal's text, a pool constant's value; the drafts' stale
`func_<addr>` names through OUT/renames.json). Harmless differences are in `tools/port/odr_baseline.txt` with the
reason (4 at B2: two dead vptr stores in menu dtors, a bit-field store order, two equal matrix copies). It does not
see two layouts of a type with no shared inline member (offset_check and CHECK_OFFSET cover those). The fix for a
real one: give the views distinct names (B2_01: `t4VectorFromWXYZ`).

**The classic gate** (`tools/port/classic_check.sh --exe EXE`, about 10 s of running plus the build, about 25 s with
every core busy) runs the debug-FE Snow Jam race with S0c's pad script on the Linux host. The settings are fresh and
default with `SSX3_CLASSIC=1` (round M2: every pc/ feature at its classic value, pc/classic.h), audio is null, movies
are off, and `SSX3_CLOCK=1070000000` fixes the RTC that seeds the random numbers. It
logs every rider at every race tick (`SSX3_TICK_LOG=1`) and stops at race tick 3,000. It fails on the first tick
where any rider's position, speed or motion state, or the AI tick, differs from the reference, and prints the tick
and the rider. It needs the disc: `SSX3_ISO`, or the path in `tools/.harness/iso_path` (gitignored). The run uses
lockstep time (`SSX3_LOCKSTEP=1`, below), so it goes as fast as the CPU allows. It fails as stalled when the log has
no new line for 120 s (`--stall S`); the game logs a line every 600th vblank. Its own watchdog also fails a run whose
virtual clock stands still for 60 s; the stalled thread's pc and frames are then resolved with addr2line.

**Lockstep time (round D1, host/plat/eekernel.c).** Before D1 the gate ran at `SSX3_SPEED=4` on the host clock, and
under CPU load it was not stable. full_check, run while another agent built and ran the Windows exe, twice gave
"DIFFERENT at race tick 7, rider r3"; of 3 runs with all 32 cores busy, 2 never reached race tick 3,000 and 1 differed
at race tick 0. The cause was wall time. The vblank (so the timer thread's pad lines, which index the pad script) came
from the host clock, while the game's loads and CPU work ran at host speed. An instrumented build logged the vblank
and pad frame at every disc read: idle and loaded runs read the same files in the same order, but the FE-to-race load
took pad frames 1791-1825 idle and 1862-1917 loaded. cAppMan_mainLoop's flush at the module swap then dropped 12 pad
lines instead of 1, so the script's presses landed at other points of the race intro.
`SSX3_LOCKSTEP=1` makes the EE clock virtual:
- it stands still while an EE thread runs, except for a fixed cost per kernel entry (1 us) and per clock reading
  (0.25 us: the cycle counter, the EE timers, the GS CSR, `HostEeNowNs`), so a thread polling a kernel call or a
  timer still sees time pass;
- when every EE thread waits, it jumps to the next vblank, timer match or alarm instead of sleeping;
- the sound driver's buffer requests (plat/audio.c's alarm chain) follow it instead of the host clock, and ignore
  the output device's queue.

Everything else that feeds the game already runs at fixed points of the EE threads' work:
- the interrupts are delivered by the baton holder at kernel entries;
- disc reads complete inside `sceCdRead`, their callback at the next scheduling point;
- the IOP stand-in is synchronous;
- the memory card is on the EE clock.

What reads the host clock (the F1 presenter, the input pump, plat/perf, movie decode statistics) does not write
game state. A hidden run has no live input. The cost is about 166 kernel entries and 14 clock readings per vblank on
this route, so a frame never spans a vblank. Pad lines are never lost (`SSX3_SYNC_LOG`: "lost" stays at the boot's
1), and the 12-update catch-up is not exercised. The mode is for scripted test runs only: the game runs as fast as
the CPU allows.

**TODO (user, 2026-12-07): lockstep still depends on load somewhere.**
The full check at fork a4b34777 (round OL3b, an online-only change) failed the classic gate once while other rounds
loaded the CPU: "DIFFERENT at race tick 2034, rider r0: (-172724.03 22753.72 -265141.94) v 2561.04 m0 (reference) vs
(-172724.05 22753.74 -265141.94) v 2562.24 m0". The same commit and its parent then passed 4 of 4 on a quieter machine,
and the full check passed on a rerun. So some input still races the virtual clock under load: a host thread (the IOP
stand-in, disc reads, audio, the render thread) or uninitialised stack words (DETERMINISM.md's contact cache). Round
FP3 started a 32-core load test and the user stopped it (it was in the way). What it saw: no flake. Under 32 busy
processes (load average 26-38) the gate passed 5 of 5 at a4b34777 -O0, 5 of 5 at -O2, and 2 of 2 with FP3's change
(-O0, before the stop); the kernel counters at every 600th vblank were identical in every run (the -O2 runs 4 and 5
only stopped before the vblank-5400 line). So the failure is rarer than 1 in 12 under that load, or needs load of
another kind (memory or disc bandwidth, the Windows host's timers, several game processes). Next: run the classic
gate repeatedly under load when the PC is free, find the input, and make it fixed. Online rollback needs the same
guarantee.

Proof (D1, fork 54782e19 + the D1 patches):
- 3 idle runs, and 3 runs with 32 busy loops on the 32 cores (load average 25-33), gave byte-identical tick logs
  (3,000 ticks, 6 riders). The kernel's own counters at every 600th vblank (kernel entries, clock readings, idle
  jumps) and the sync lines were identical too: the scheduling repeats, not only the race. Runs took 8-11 s idle and
  20-24 s loaded (the gate at `SSX3_SPEED=4` took 20 s idle). Through classic_check.sh: 2 idle and 3 loaded runs
  passed against the reference.
- The reference did not change: the lockstep tick log is byte-identical to X1's `classic.txt` (3,000 race ticks,
  968,512 bytes). The race starts (race tick 1) at pad frame 2,232 in both modes, a fixed time after the script's
  cross at pad frames 2050-2056. Only the race load before it got shorter (race tick 0 at pad frame 1,744 instead of
  1,825), and it ends long before that press.
- It catches a change: `GMsrand(BXrand() + 1)` in main/gameload.cpp (`--patch-dir`) is reported at race tick 1,
  rider r1.
- The watchdog works: a scratch build with a spin on a volatile in cGame_load (`--patch-dir`) stopped after 60 s.
  classic_check.sh then printed "stalled in: cGame_load cPS2ExecutionMan_runLoaderThread HostThreadMain".
- Without `SSX3_LOCKSTEP` nothing changes: every new path is behind the flag. trap_check is 0 on both targets and
  cc_check 0 fatal. The X1 route at `SSX3_SPEED=4` on an idle host still matches the reference (2 runs). The Windows
  exe boots and runs the hidden race, matching the reference too.
- Across hosts: the Windows exe in lockstep (the D3D11 back end) logs a byte-identical race (CRLF aside). Its kernel
  entry count drifts from the Linux one after vblank 3,600 (264 more by vblank 4,200; clock readings and idle jumps
  stay equal): the back ends make different kernel calls. So a lockstep run repeats exactly for one build and back
  end. The reference is the Linux software back end's.

Other scripted comparisons have the same weakness as the old gate: F1's real-FE route and cmp_sync.py, P1's pump
comparisons and S0c's routes. They should set `SSX3_LOCKSTEP=1` too, unless what they measure is the real-time path
itself (the fps setting's pacing, the input pump, latency).

## Clean builds (round CL, 2026-12-07)
`host_build.py --clean` (both targets, `--host-only` too: the full build records the choice) makes the alpha's build:
no disc bytes in it, filled at start from the player's own SLUS_207.72 (host/clean/discdata.c; notes/online/ALPHA.md (private notes)
section 2, HOSTDATA.md "Clean builds"). host/clean/ is compiled only then, so a default build's objects and image do
not change. Gates: `tools/port/clean_check.py --build OUT` (no disc bytes), its `--hashes` mode (the fill equals the
default build's data), the classic gate with the clean Linux exe, and full_check's `ctor_order` step.
`tools/port/release.sh` (round CL3) makes the alpha's zip from a committed fork and workspace: both clean builds at
-O2 with the id `aN-<fork8>-<ws8>` as the build id (`--build-id`), clean_check, the exe stripped (its symbols kept in
releases/<id>/symbols), licences, the GPL source offer and README.txt (tools/port/release_README.txt).
**Found on the way:** the host's `-malign-double` moves `struct stat`'s 64-bit fields on i386 glibc (st_size read at
the wrong offset: 17592186044416 for a 133 KB file), so plat/cdvd.c's `PlatCdImageSectors` (fstat) gives the Linux
host a wrong image size, which plat/overlay.c uses to place mounted files (Track Packs on the Linux server).
host/clean uses lseek; savefs.c's statx is unaffected. Not fixed in round CL (a default-build change).
