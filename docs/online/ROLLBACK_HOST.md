<!-- Published copy of the working note online/ROLLBACK_HOST.md (privacy-scrubbed and regenerated): do not edit it here. -->

# Host hygiene for whole-state rollback (rounds N0E, N0E2, 2026-12-04)

DESIGN.md §4.2.3, §4.2.5, §4.3 and milestone N0e. The rollback set is the game arena up to its high-water mark plus the
game's `.data` / `.bss`. This round makes the arena hold only game state, exposes the high-water mark, adds an FP
control-state guard, and adds a scan that proves the arena is clean. It also measures write tracking on Linux. The
Windows write-watch arena is **not done**: see "The arena as a write-watched region" for why and what is left.

Fork base: 6841b32c (N0D). Patches, in this order: `N0E_01_host_objects_arena.patch` (the arena API, the host
objects, the dump and the test hooks, round N0E2's `SSX3_ALLOC_FILL`), `N0E_02_fp_guard.patch` (the FP guard) and
`N0E_03_emitter_seed.patch` (round N0E2: a particle emitter's seed defined on the host, §8; it also applies alone).
Workspace: `tools/port/arena_scan.py` and this file.

## 1. What left the arena, and what stayed

**Rule** (the coordinator's ruling, from milestone 1). An object leaves the arena if it holds host resources whose
lifetime must not follow a rollback (D3D / SDL handles, host-heap buffers it owns, threads, files), or if it is a
host singleton. Pure game data stays where the game put it. Where an object leaves, the game heap keeps a **stand-in
block of the PS2 object's size**, allocated and freed at the same points. So the arena's allocation sequence is the
PS2's and does not depend on the back end.

`PlatHostObjectAlloc(size, ps2Size, tag, flags)` (host/plat/hostobj.cpp, arena.h) allocates the host object in the host
heap (64-byte aligned, zeroed, registered for the dump) and the stand-in through `cMemMan_alloc`. The global
`operator delete` (runtime/shims_cpp.cpp) routes a registered object to `PlatHostObjectFree`, which also frees its
stand-in.

| Object (factory) | Host size | Stand-in (PS2) | Why it left |
|---|---|---|---|
| cPCGraphicsMan / cNullGraphicsMan (`cGraphicsMan_construct`) | 0x22300 | 0x75E0 "PS2GraphicsMan" | singleton; 8 host-heap pointers (frame / vertex buffers, caches) |
| cPCBezierMan / cNullBezierMan (`cBezierMan_construct`) | 0x84 | 0x9C90 "PS2BezierMan" | singleton; 3 host-heap pointers |
| cPCPadDevice × 2 (`cPadDevice::construct`) | 0x8 | 0x180 "PS2Pad", flags 0x4000000 | host input state |
| cPCChunkResolve (`cChunkResolve_construct`) | 0x14 | 0x14 "cPS2ChunkResolve" | singleton |
| cNullLensFxMan (`cLensFxMan_construct`, per race load) | 0x64B0 | 0x6820 "LensFX" | host renderer hook |
| cNullFogParticleMan (`cFogParticleMan_construct`, per race load) | 0x8 | 0x3010 "cPS2FogParticleMan" | host renderer hook |

**Stayed: cPCGridMesh** (flags, flexible bridges). It holds the game's vertices, which the simulation writes, and the
graphics singleton's address. The PS2's cPS2GridMesh lived in the game heap too, so a restore brings it back together
with the game, and its lifetime (cGarbageMan) rolls back with the heap. Moving it out would cause leaks and dangling
pointers across a rollback: a host-heap object deleted after a snapshot would come back to life with its vptr already
reset by the destructor. Its render step copies the data into the frame (`GfxFrameAlloc`), so a render thread never
reads arena memory. `cNullGraphicsMan::CreateGridMesh` now allocates the PC mesh's size (`GfxGridMeshBytes`), so the
null renderer (the server) and the PC renderer (the clients) build the same heap.

**NP3's `dlfree` crash** after restores came from restoring the arena but not `.data` / `.bss`.
`TheDynamicMemMan` (its `CoreTop`) and the block manager's state are in `.bss`. The mesh was only the first object
cGarbageMan freed. Exact restores (arena and game data) do not crash, which NP3's own exact run shows.

**What the arena keeps from the host** (after a race, both hosts): pointers to the 7 registered host singletons (8
words at tick 2900, 14 at tick 3000: cGame's fog / lens managers, the pad devices in cPlayer, each grid mesh's graphics
manager, the chunk resolver). These are persistent host objects. **Exclude these words from state hashes**: they differ
between machines and runs. `arena_scan.py` lists their addresses.

## 2. The check: `SSX3_ARENA_DUMP` + `tools/port/arena_scan.py`

- `SSX3_ARENA_DUMP=TICK:DIR` (host/plat/cheats.cpp, `PlatArenaDump` in mem.c) dumps the arena once, at the first race
  frame end at or after TICK. It writes `DIR/arena.bin` (base to the core top) and `DIR/arena.txt` (the heap's numbers,
  the registered host objects, `/proc/self/maps` or a `VirtualQuery` walk). Keep dumps in scratch: they hold game
  memory.
- `SSX3_HEAPSHIFT=KB` (mem.c, before the game's constructors) moves the host heap and the mmap / VirtualAlloc area by
  KB. In lockstep the game's bytes stay identical, so **a word that differs between a run with it and one without it
  depends on host memory**.
- `arena_scan.py --dump A --dump2 B --exe EXE --objs BUILD` walks dlmalloc's allocated chunks (skipping free and
  fastbin chunks) and reports these categories:
  - **host vtable**: an object of a host/ or pc/ class.
  - **host resource handle**: a word that differs between the runs and is not a stack address: a host-heap buffer, or
    a D3D, SDL, thread or file object. N0a gates on this category.
  - allowed game-data host classes (`--allow`, default cPCGridMesh,cNullGridMesh).
  - registered host object pointers.
  - stack addresses the game stores itself.
  - host data / code pointers (static; informational, and noisy for PE).

  Exit 0 when the first two categories are empty.

| Run (classic Snow Jam race, lockstep) | Host vtables | Host resource handles | Words differing between the 2 runs |
|---|---|---|---|
| **Before**, Linux, fork 02be6bf0, tick 3000 | 14: cPCGridMesh ×7, cPCPadDevice ×2, cPCGraphicsMan, cPCBezierMan, cPCChunkResolve, cNullFogParticleMan, cNullLensFxMan | 11: cPCGraphicsMan 8, cPCBezierMan 3 | 32 bytes in 19.7 MB |
| After, Linux, tick 3000 | 0 (cPCGridMesh ×7 allowed) | 0 | 20 words: 14 singleton pointers + 6 game-stored stack addresses* |
| After, Linux, tick 2900 | 0 (1 allowed) | 0 | 8 (all singleton pointers) |
| After, **Windows D3D11** (hidden), tick 2900 | 0 (1 allowed) | 0 | 8 (all singleton pointers) |

\* The "before" run and the first "after" run used an LD_PRELOAD shift. That shift also moved the main stack, by the
size of the environment, which is where the 6 stack addresses come from. `SSX3_HEAPSHIFT` replaced the LD_PRELOAD.

The arena's high-water mark is 0x022C4000 on both Linux and Windows. Before this change it was 0x022D2000; the PC
renderer's 0x22300 bytes left the arena.

## 3. The high-water mark (arena.h)

- `PlatArenaRange`: the fixed range 0x01000000..0x04000000.
- `PlatArenaTop`: TheDynamicMemMan's `CoreTop`, dlmalloc's sbrk point. The whole arena is that one heap, and nothing
  above the top holds data.
- `PlatArenaHighWater`: `Heap + malloc_state.max_sbrked_mem`, the highest the core top has been. The game's own
  allocator keeps it. Every snapshot so far lies below it; it is the end of the "simple form" copy. In the race it
  equals the core top (0x022C4000; `sbrked == maxsbrked`).

## 4. Write tracking

`PlatArenaWrittenPages(lo, hi, pages, max)` returns the pages written since the last call and resets their tracking.
- **Linux**: soft-dirty bits through `/proc/self/pagemap`, then `clear_refs 4`. The arena is already a fixed shared
  mapping at 0x01000000 with its mirrors (mem.c), and soft-dirty works on it.
- **Windows**: `GetWriteWatch(WRITE_WATCH_FLAG_RESET)`. Until the arena is a `MEM_WRITE_WATCH` allocation, it returns
  -1 (`gArenaWatched` stays 0).

`SSX3_WW_TRACE=1` measures it once per race frame end over [base, high water], 4,804 pages:

| Host | Pages written per tick (avg / max) | Cost per tick, incl. reset (avg / max) |
|---|---|---|
| Linux (WSL2, 9950X3D), 3,000 ticks | 203.7-212.4 / 379-386 | 0.188-0.210 ms / 0.655 ms |
| Windows | not available (the arena is still an image section) | NP3's standalone benchmark: 0.021 ms |

## 5. The arena as a write-watched region on Windows: not done

What blocks it, from W0's measurements (WIN32.md, "Memory layout") and this round's reading:
- Only the exe's image is mapped before the loader's allocations. Those are the initial thread's stack (the image's
  stack size), the process heap, the NLS tables, three loader worker threads (each with a 32-bit stack of the image's
  stack size), and the 20 MB and 2 MB mappings.
  - The 20 MB mapping is most likely user32's desktop heap view: 20480 KB is the interactive desktop heap's default.
  - These take 16-64 MB in every run, and an image section cannot be released or watched. That is why the arena is the
    image's `.arena` section.
- **The initial stack as a placeholder** fails on the worker threads. A stack reserve large enough to cover the arena
  range (~51 MB after a DWARF-less image ending near 0x00D00000) also becomes each loader worker's stack (3 × 51 MB).
  Those are created before any of our code runs, so they push the later allocations, and the main fiber's 8 MB stack,
  against 0x10000000 (hwmap's fixed windows and LayoutCheck's limit).
  - Patching the in-memory header's `SizeOfStackReserve` would fix threads created afterwards, but not those workers.
  - It also needs the 8.3 MB of DWARF out of the image: .text through .reloc end near 0x00CF3000 without it, near
    0x01300000 with it.
- **W0's launcher** (a suspended self-spawn that reserves the range in the child) worked, but was dropped for its
  process-hollowing shape.
- **The most promising untried in-process route**:
  1. Strip DWARF into a separate file (`--only-keep-debug` / `--add-gnu-debuglink`; check llvm-symbolizer and lldb
     on it).
  2. Give the image a 1 MB stack.
  3. Delay-load SDL3, d3d11, dxgi and winmm, so user32's 20 MB desktop heap is mapped only at SDL init.
  4. In the TLS callback, VirtualAlloc(0x01000000, 48 MB, `MEM_RESERVE | MEM_COMMIT | MEM_WRITE_WATCH`), fatal if
     taken.
  5. Run main on an 8 MB fiber, as W0's launcher did.

  Whether the low holes (below 0x400000 and 0x00D00000-0x01000000, about 7 MB) absorb the remaining early
  allocations has to be measured on the test PC. It is an M-sized round of its own, with Windows-side probes.
- **Deferred** (coordinator, round N0E2): the first rollback version copies the arena up to its high-water mark on
  Windows (NP3's copies: 0.8 ms). The write-watched layout above stays the plan for a later round; Linux can use
  soft-dirty tracking (§4) from the start.

## 6. The FP control-state guard (host/plat/fpguard.c)

`FpGuardCheck` runs whenever an EE thread takes the baton (eekernel.c: both resume points of `Reschedule`, and the
thread's start). So every simulation tick starts with a check, including right after main presents pictures while
waiting. It compares two values:
- MXCSR's control bits against 0x1F80: all exceptions masked, round to nearest, no FTZ / DAZ, minus SSX3_FPTRAP's
  deliberate unmasks (`FpTrapUnmasked`).
- The x87 control word against 0x037F: 64-bit precision, round to nearest, all masked.

On a difference it restores both (the sticky flags stay) and logs once per thread and value, up to 16 lines.

- **Normal runs**: no log on Linux or Windows. Every EE thread already runs with 0x1F80 / 0x037F on both hosts, so the
  guard changes nothing.
- **Injection test**: `SSX3_FPGUARD_TEST=1000` sets FTZ + DAZ and 24-bit precision at race tick 1000. On both hosts
  the guard logged `MXCSR 0x9fc0 (expected 0x1f80), x87 0x007f (expected 0x037f): restored`, and the race stayed
  identical to the reference over 3,000 ticks.
- SSX3_FPTRAP=1 runs as before: 10 trap sites, and no guard line.

## 7. Evidence and gates

- **Classic gate**: identical (3,000 ticks) on Linux with every step, the injection test included. The Windows exe's
  hidden D3D11 runs give the same tick log as the Linux reference (3 runs, one with `SSX3_HEAPSHIFT`).
- **trap_check**: 0 / 0. **cc_check**: 0 fatal. **override_check**: 0 findings. **odr_check**: 0 new. No src/
  change, so `elf_check` is not needed. Added lines are at most 120 characters.
- **Frames** (round N0E, before N0E_03): boot and FE equal; from the race load on, every sampled picture differed
  (72 of 107 PNGs on a 3,000-tick race; with the frame-dump `.txt` files, 141 of 176 "frames"). §8 has the cause and
  the result with N0E_03.
- **Round N0E2's gates** (all three patches): trap_check 0 (Linux and Windows), cc_check 0 fatal, override_check 0
  findings, odr_check 0 new (4 of the baseline's 4), `elf_check` OK (asm-only and hybrid byte-identical: N0E_01 and
  N0E_03 touch src/ in host-only branches), added lines at most 120 characters. The classic gate: §8.

## 8. Frame identity (round N0E2): the emitter seed

**Result.** With `N0E_03`, the host-object move changes no frame and no tick. Each pair below is HEAD + N0E_03 against
all three patches, on the classic Snow Jam race (3,000 ticks, lockstep, one frame per 50):
- Linux software back end, classic: 107 of 107 PNGs byte-identical; tick logs identical.
- Linux, default settings (`SSX3_CLASSIC=0`): 105 of 105 identical (a 106th PNG, written while the run was stopped,
  was cut short).
- Windows D3D11, hidden (`SSX3_FRAME_DIR`, GPU read-back): 106 of 106 identical; tick logs identical, and identical to
  Linux's.

Against HEAD itself, the race's pictures differ from the race load on (72 of 107), all from N0E_03's fix of one game
defect. Before / after crops (HEAD | fixed | the differing pixels) are kept in scratch, never committed.

**How it was found.** The PNG differences were not in the renderer.
- The frame-dump `.txt` files differed only in object addresses; with the addresses masked they were equal. That was
  the "other half" N0E could not explain.
- Filling the lens-fx and fog managers (and then every host object) with 0xFF instead of zeros changed nothing. So no
  host object's unset member reached a picture.
- Lockstep's kernel-entry counts first differed at vblank 1776: one more disc read per vblank. The song was another one
  (MUSIC2.BIG instead of MUSIC.BIG). A different stream makes different kernel calls, which move lockstep's virtual
  clock, so every time-driven effect after it differed: 2D animations, the sun's glare, the crowd.
- cSSXAudio::PickRandomSong draws from BXrand, the game's non-simulation random stream. Traced, BXrand gave the same
  values in the same order, but to different callers from vblank 1756 on, inside cDynamicSprayFX::reinitEmitters.

**The defect (EA's, on the PS2 too).** tParticleEmitter's constructor sets nothing. Three first setups pass the new
emitter's own `SeedX0` as the seed to setupEmitter:
- cDynamicSprayFX::reinitEmitters, from its constructor (10 emitters per rider);
- cBoardSparkFX's constructor;
- cAttachedEmitterFX::createEmitter.

setupEmitter randomises a negative seed: 9 BXrand draws. Any other value is kept, and the other 8 seeds stay unset.
So the heap's leftovers decide, per emitter, how many draws are taken, and every later BXrand pick moves:
- the race's intro NIS: GetScriptFromCategory's `BXrand() % 2` picked script 1 at HEAD and 0 with the fix;
- the song;
- the particles;
- a later race's simulation seed, `GMsrand(BXrand())` in cGame_load. The first race's seed is drawn before the
  emitters, so this run's is the same.

The leftovers depend on the heap's layout and history. Moving objects out changed the layout at race load, and putting
the lens-fx and fog managers back restored HEAD's (N0E's "half"). The leftovers can also hold host-written words, so
they differ between back ends and machines.

**The fix** (`N0E_03`, src/visualfx/worldlightman.cpp, a host-only branch): the constructor sets `SeedX0 = -1`, "no
seed yet", so each of those first setups randomises. That is what every other fresh emitter gets (the effect
modifiers' `setupEmitter(-1)`, cBoardSparkFX's own randomize). The PS2 build is unchanged (`#ifdef HOST`; elf_check).

**The classic gate.** The fixed run differs from the recorded reference (tools/.harness/baseline/classic.txt) in one
value: rider r3's speed at race tick 0 (0.00 → 0.43, the other intro NIS's last frame). Ticks 1-2999 are identical for
every rider. The reference was recorded on HEAD's leftovers, so it needs re-recording (`classic_check.sh --accept`)
when N0E_03 lands. N0E's own move kept it only by luck: its leftovers made the intro pick 1 too.

**The check: `SSX3_ALLOC_FILL=HH`** (a test option, off by default; arena.h). It fills each new cMemMan_alloc block that
the game did not ask zeroed (bit 31 of its flags), and each host object before its constructor, with the byte HH. A run
whose frames or ticks change with HH reads memory that nothing set.
- Without N0E_03, 0xA5 changes 72 of 107 frames: 0xA5A5A5A5 is a negative float, so every emitter randomises.
- With N0E_03, 0xA5 and 0x00 give the same 107 frames and the same 3,000 ticks as no fill. Nothing else in this race
  reads unset heap memory that reaches a picture or the simulation.

The rollback work should keep it in its determinism checks: a garbage read makes a resimulated frame depend on what
the heap held before the restore.
