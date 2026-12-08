<!-- Published copy of the working note online/DETERMINISM.md (privacy-scrubbed and regenerated): do not edit it here. -->

# Determinism gate, part 1 (round N0b, 2026-12-04)

The online design (DESIGN.md §4.7, §4.8, §10 N0b) needs every machine (the Linux server, Windows clients on
different CPUs) to simulate the same ticks to the same state. This round: an audit of what the game takes from the C
runtime, the game's own C runtime on the host instead, a binary audit in `tools/full_check.sh`, a named-field state
hash per tick, and a test kit for the test second PC. Fork base 6841b32c, workspace base 03474f1.

## 1. The audit (before)

`tools/port/determinism_audit.py OUT` reads both binaries of a `host_build.py --target win32` build: every
relocation of our objects that names a function no object of ours defines (a library call, attributed to the calling
function), and the disassembly of each binary attributed to functions (banned instructions; library functions game
code calls). Before this round (fork 6841b32c, `play/build`-equivalent build):

| Hazard | Linux (glibc) | Windows (UCRT + static mingw-w64) | Game callers |
|---|---|---|---|
| `expf` | glibc's expf | mingw's `(float)exp((double)x)` over the UCRT's `exp` (double rounding, x87 return) | the input-map VM (`cInputExec_execute`, `cInputMapParser_parseUnaryFunc`, `pow_4138`), `cLoadTimer_update`, `cRenderStateMan_calculateIrradianceBlend`, `cChunkResolve_calcMaxLightDistance` |
| `logf` | glibc | the same kind of wrapper over `log` | the input-map VM (3), `cCTVolume_getBoundaryPointClosestTo`, `prettyFloat`, the two lighting ones |
| `tanf` | glibc | mingw over `tan` | `cPS2GraphicsMan_SetViewportPerspective` |
| `fmodf` | glibc | mingw static, x87 `fprem` | `cSongInstance_GetTimeToNextBeat` |
| `sqrtf` | glibc (sqrtss) | mingw static, x87 `fsqrt` | 37 game functions (lengths, normalisation) |
| `log` (double) | glibc | UCRT | `cPS2GraphicsMan_AddTexture` (the GS texture LOD) |
| `qsort` | glibc 2.39 (merge sort: stable) | UCRT (introsort: ties in another order) | 15: `cGameModeMan_sortScores` / `sortTimes`, `cMenu_sortItems`, `cAnimModel_compile`, `cGameAnimMap_initMap`, `tAvalancheNode_calculate`, `cOcclusionMan_updateView`, `cFogParticleMan_render`, `CDVD_buildFileTable`, `cRider_addPart{Models,Textures}ToLoadList`, `cFEBoltFileManager_startDeferred{ModelPart,PartTexture}Loads`, `cFEStateCharEquip_buildItemList`, `gameLink_initPlatformFuncs` |
| `bsearch` | glibc | UCRT | `CDVD_findFileNumber`, `getstringidbyindex`, `gameLink_initPlatformFuncs` |
| float text (`sscanf` `%f`, `atof`, `fcvt`) | glibc | UCRT | the input-map parser (`cInputMapParser_readToken`), the sound `FileParser_GetFloat`, `gameLink_initPlatformFuncs`, `format_double` |
| `rand` / `srand`, `setlocale`, `malloc`, `time` | none in game code | none in game code | (the game has its own generators and heap) |
| rcp / rsqrt, FMA, x87 arithmetic in our code | none | none | |

Host and pc/ code (presentation: the renderer, the audio upsampler, the FOV options, the console) also used
`sinf cosf tanf atanf floorf ceilf exp2f log2f powf sqrtf`, `cos sin log sqrt lrintf lroundf`, `qsort` and `bsearch`.
The audit with the final policy reports 23 findings on Linux and 19 on Windows for that build (`audit_before` in
the round's scratch), among them mingw's static `fmodf` (`fprem`) and `sqrtf` (`fsqrt`) called by game code.

## 2. The fix: the game's own C runtime

The PS2 ELF carries its own C library (newlib 1.9, units the host build drops: `seg/seg_2FE810`, the libm part of
the Sony SDK area, and `seg/seg_316FB8`, newlib's libc), and the fork already has their C, matched (`//100%`). So
instead of a new libm (CORE-MATH was the first plan: MIT, checked, a commit pinned as a candidate, 660067dfd3e7;
not adopted) the host now runs the game's own algorithms, which are both deterministic and the PS2's:

- **`host/game_runtime.txt`** (fork): 22 functions of the dropped units, `SYMBOL UNIT REASON` per line: `expf`,
  `__ieee754_expf`, `logf`, `__ieee754_logf`, `tanf`, `__ieee754_rem_pio2f`, `__kernel_rem_pio2f`, `__kernel_tanf`,
  `fmodf`, `__ieee754_fmodf`, `log`, `__ieee754_log`, `isnan`, `matherr`, `fabsf`, `finitef`, `floorf`, `isnanf`,
  `scalbnf`, `copysignf` (fdlibm, Sun's notice) and `qsort`, `bsearch` (BSD, the Regents' notice).
- **`tools/port/host_build.py` step 2b** (`game_runtime`): cuts each one's `#ifdef SKIP_ASM` block out of its unit,
  in the unit's order and after the unit's preamble, into `OUT/hc/tree/src/hostrt/<unit>.c`, compiled as a game unit
  (the same flags; the win32 build compiles it from the tree like every unit). The C is the matched C, so it is the
  ELF's algorithm by construction (constants, the qsort's med3 and its insertion cutoff of 7). The wrappers' library
  mode comes from the game's data (`D_00499688` = 1, X/Open), `__errno` and the soft-float helpers from
  `host/runtime/shims.c`. A manifest change needs a full build (`--host-only` refuses: `runtime_key`).
  `shadow_check` expects these names to interpose libc / libm.
- **`host/runtime/sqrtf.c`**: the PS2 has no `sqrtf` (the compiler emits `sqrt.s`); the host's is SSE `sqrtss`, IEEE
  and correctly rounded on every x86 CPU.
- These names are global, so host/ and pc/ get them too (`tanf`, `floorf`, `qsort`, `bsearch`, `sqrtf`: the
  renderer's draw-list sort now orders ties as the PS2's qsort). The remaining presentation math (`sinf cosf atanf
  ceilf exp2f log2f powf`, `cos sin lrintf lroundf`, Windows `sqrt`) stays on the C runtime, allow-listed by name in
  the audit (`HOST_PRESENTATION`); none of it feeds the simulation.

Float text parsing stays on the host C runtime: glibc and the UCRT both round correctly (the same results on both),
while the PS2's `__svfscanf` reads `%f` as `(float)strtod` (a double rounding that can differ from both in rare
cases). That is a fidelity question for the input maps' constants, not a cross-PC one; noted for later.

Classic gate: **unchanged** (identical over its 3000 race ticks, no re-baseline): at the tick log's two decimals the
race is the same with the PS2's libm and qsort as with glibc's. The state hash below is the stricter measure.

## 3. The binary audit in full_check

`tools/full_check.sh` builds both targets when the Windows toolchain is present (`--target win32`; else Linux only)
and runs `determinism_audit.py` on the build; any finding fails the check. The policy (in the script's header):

- **Instructions**, in every function our objects define (game, host/, pc/): no `rcpss` / `rsqrtss` / `rcpps` /
  `rsqrtps` (and their AVX / AVX-512 forms), no FMA3 / FMA4, no x87 transcendental (`fsin fcos fsincos fptan fpatan
  f2xm1 fyl2x fyl2xp1`), no x87 arithmetic at all (`fadd ... fdiv`, `fsqrt`, `fprem`, `fscale`: the precision
  control differs, 64-bit on Linux, 53-bit on Windows). x87 loads, stores, conversions and compares are exact (i386
  returns floats in `st(0)`). Library functions game code calls are scanned too.
- **Library calls** from game code (src/, drafts, the game runtime): only `ALLOW` (memory and string functions,
  printf / scanf family, integer and float text parsing, the C++ runtime, compiler helpers). host/ and pc/: anything
  but math outside `HOST_PRESENTATION`, sorting, random numbers, the locale and the FP environment (`NEVER`).
- **Imports**: neither binary imports a `NEVER` name or a math or sort function outside `HOST_PRESENTATION`.

After this round: **0 findings** on both binaries (Linux: 528 objects, 149 library names, 147 imports; Windows: 527
objects, 272 names, 302 imports; 0 banned instructions in our code).

## 4. The state hash (pc/net/statehash.{h,cpp})

A new hook, `PC_HOOK(tick_end, this)` in `cGame::update` (after a simulated tick: `cAI::update`, the world script,
the crowds, the particles, the AI bucket merge; `pc/hooks.tsv`, `include/pc_hook.h`; the PS2 build byte-identical:
`tools/elf_check.sh` with the patch: plain checksum OK, hybrid byte-identical). `PcStateHash(ai, groups)` hashes
named numeric fields only (no raw bytes: pointers, padding and uninitialised host words stay out), in 64 groups (58
before round N3F's `rN.stats`), each a 32-bit FNV-1a over the fields' bit patterns, folded into a 64-bit FNV-1a:

| Group | Fields |
|---|---|
| `rN.pos` | `mPosition`, `mRotation` |
| `rN.mat` | `RiderRoot`, `mMatrix` |
| `rN.vel` | `mVelocity`, `GroundVelocity`, `mImpulse`, `mSpinRate`, `mFlipRate`, `mSmoothedHeading`, `VerticalJump` |
| `rN.slew` | `mSlewed[19]` (cur, rate, target) |
| `rN.motion` | `getMotionState()`, `mWasFlipped`, fakie / goofy / rail / handplant / press modes, `mBoostMode`, `mAllowNaturalAir`, `mUberLevel`, `ConsecutiveAirFrames`, `DidPop`, `RidingFlexRail`, `InTunnel`, `DangerLevel`, reaction tick and type |
| `rN.timers` | power-up and uber timers, `BoostPowerBar`, `mBoostStrength`, `mTimeScale`, `mBoostMaxSpeed`, `JumpHeldSec`, `ProximityActionDelay`, finish time / ticks, penalty ticks, DNF, end-of-world timer, punch tick / strength / vector |
| `rN.ground` | the ground normals (4), forward / side, half-pipe normal, contact point, material, surface types, snow offset, impact accumulators |
| `rN.path` | path / intersect / aim positions, path parameters, heading, distance to finish, `RaceRanking`, `PrevRanking`, rubber band, glue level, aggression state |
| `rN.rel` | `mRelations[6]` (the per-opponent collision / punch / taunt timing) |
| `rN.stats` | round N3F: the rider's profile and character, its row of `cBEStatInterface_currentStat`, the character's maxima, `mStatsIndex`, `isMissionMan` (SESSION.md §15.3) |
| `clock` | `CurrentAIState`, `AITick`, `EventTimerTick`, `EndOfRaceTimer`, `NumberOfRidersAllocated` |
| `rand.bx`, `rand.ai`, `rand.gm` | `BXrandom`, `AIrandom`, `GMrandom` (the three generators' 6-word states) |

N = 0..5 (`cAI::Riders`; an empty slot hashes as 0). Not yet covered: the trick score (`cRiderMetrix` has no header
yet), world objects (N0a's snapshot list will drive the next fields) and the riders' aggression toward each other,
which is back-end state in the profiles (`cBELibrary_profileLib[p][c].mRelations`: a bump raises it, `rN.rel`'s
`mAggressive` shows its effect every 6 ticks; the rollback's set holds it with the game's .data; round RP1, SESSION.md
26.5: the results' replay lost it). A results tick's line (round RP1) hashes the race's tables the tick ran on.

Options (environment; no effect on the game, so not behind `classic`): `SSX3_STATE_HASH=1` writes one line per tick,
to `SSX3_STATE_HASH_FILE` (a header naming the groups, then `AI tick, race tick, AI state, hash, 64 group hashes`) or
else to the log (`[hash]`); `SSX3_EXIT_TICK=N` ends the run cleanly (`exit(0)`) at the end of the first tick whose
race tick reaches N. And `SSX3_PAD_SCRIPT_FILE` (host/plat/input.c): the pad script from a file, since a Windows
batch file cannot set a variable of the route's 8,900 characters.

## 5. The test kit

`tools/online/make_test_bundle.sh [--build DIR]` writes `play/testbundle-<fork commit>-<exe sha1>/`: the exe,
`SDL3.dll`, `prompts/`, `licenses/` (SDL3 zlib, libmpeg2 GPL-2, AMD FSR 1 MIT, the newlib notices cut from the fork's
C; no DLSS files), `route.txt` (the classic gate's pad script), `determinism_test.bat` + `kit.ps1`, `compare_runs.py`,
`README.txt` and `SHA256SUMS`. The .bat (one click) asks once for the disc image (`iso_path.txt`), checks the files,
then runs the route hidden (null audio, no movies, the debug front end, the fixed RTC, `SSX3_CLASSIC=1`) twice to race
tick 3000: lockstep, then real time. It writes `results\<computer>\{lockstep,realtime}\{hashes,ticks,log}.txt` and
`sysinfo.txt` (CPU, Windows, the 32-bit `ucrtbase` version). The exe holds data from the user's disc: the kit is for
the test machines only (CLAUDE.md (private notes) hard rule 1's private-testing exception).

`tools/online/compare_runs.py A B` compares two runs tick by tick (in order: the AI tick restarts at the countdown) and
names the first differing tick and field groups, with both runs' `ticks.txt` line for that race tick; `--realtime`
(= `--from-state 4 --ignore rand.bx`) is for real-time runs (section 6).

## 6. Results

All on the main PC (Ryzen 9 9950X3D; Windows 11 Pro 10.0.26200, 32-bit ucrtbase 10.0.26100.9711; WSL Ubuntu
24.04, glibc 2.39), build 6841b32c + this round's patches, the route of the classic gate (Snow Jam, ridden, to race
tick 3000; 3337 simulated ticks with the pre-race intro and the countdown):

| Comparison | Result |
|---|---|
| classic gate (tick log, 2 decimals) vs the accepted reference | identical, 3000 race ticks: no re-baseline |
| Linux lockstep, run twice | identical: 3337 ticks, all 58 groups |
| **Linux lockstep vs Windows lockstep** (`determinism_test.bat`) | **identical in the 57 simulation groups over all 3337 ticks**; `rand.bx` alone parts at race tick 1255 |
| Linux real time vs Linux lockstep | the pre-race intro is 156 vs 143 ticks long (the pad script's frames meet it elsewhere); from the countdown on, identical but `rand.bx` |
| Linux real time, run twice | the same: only the intro's length and `rand.bx` |
| Linux real time vs Windows real time (`--realtime`) | **identical** from the countdown on (3180 ticks, 57 groups; `rand.bx` ignored), also against Linux lockstep |

So the simulation (every rider's state, the AI and game random streams, the clocks) computes the same on glibc /
Linux and on the UCRT / Windows, tick for tick, once the game's own libm and qsort replace the C runtime's. The one
stream that differs is `BXrandom`: the presentation draws from it once per rendered frame (crowds, particles, camera
jitter, HUD hints), and the two hosts render differently (the Linux null back end, the Windows D3D11 one) and, in
real time, a different number of frames per tick. In 1,745 race ticks with differing `BXrandom` no simulation group
changed, so on this route the simulation never draws from it; online play must keep it that way (DESIGN §4.4's
per-rider streams).

The bundle (`play/testbundle-6841b32c-<sha>/`, the exe built from this round's patches): 23 MB, 17 files (exe
18.2 MB, SDL3.dll, 7 prompt files, 4 licences, route, .bat, kit.ps1, compare_runs.py, README). `SHA256SUMS` has
sha256 `f71f8393ca045729...`, the exe `2b2a967256de5c72...`, and the kit's own check (`kit.ps1 check`) passes on
Windows. This PC's results are in the bundle's `results\<PC>\`, from a run of the same exe made before
`kit.ps1` replaced the .bat's inline PowerShell.

Speed: the Windows runs launched from WSL (the bundle on `\\wsl.localhost`, a hidden 1920x1080 D3D11 window) ran
the race at about 13 frames a second, in lockstep as in real time (lockstep: 44 host s per 600 race vblanks, against
3 s per 600 in the front end; Linux: the whole route in 10 s). Lockstep results do not depend on speed; the Windows
real-time run was therefore a slowed one (the game catching up several ticks per frame), and still agreed.

### Uninitialised stack words in the riders' contact cache (round N0A3)

The rollback sync test found host stack garbage in simulation state: `intersect_instanceIntersect`
(src/intersect/worldsphtree.cpp) fills a local `ii[64]` whose triangle tests leave the spline / face / segment / T /
u / v fields unset; `objectIntersect` and `checkObjectCollisions` (src/seg/seg_1218.cpp) copy the hits on, and they end
in `cRider::CollideIntersectInfo`. On the PS2 those words are whatever the EE stack held; on a host, whatever that
host's stack held, so they differ between machines, builds and compilers as well as between a first run and its
re-simulation. They are not in the hash and nothing found so far reads them, but they are state a rider carries. The
fix is a host-only `memset` of `ii` (`#ifdef HOST`; the PS2 build is byte-identical: elf_check), so every host starts
from zeros. Details: ROLLBACK.md §10.1.

## 7. Open items

- **Free Ride's section commits (round OF1, MODES_ONLINE.md 8.1):** the resident sections change during a session.
  A change is decided from simulation state at tick D and committed at D + 32 on every machine; a commit fences the
  rollback ring, and no point is taken until the section map, the world view's states and the game's stream pause
  have settled. Without the world view's states the ring restarted early, and a sync-test run (itself passing) left
  the plain run's hashes 100 ticks after the commit; with them, plain and sync-test runs are identical (6,000 ticks,
  6 riders). Online, a client should also hold its clock until the commit's tick is confirmed (not yet: a held frame
  runs no net client; MODES_ONLINE.md 8.4).
  - **Round OF2 (MODES_ONLINE.md 12, SESSION.md 31):** the client begins a commit's tick only once it is confirmed
    (the net layer's own hold) and begins confirmed ticks only while sections settle. Commits now also unload: an
    unload commit settles in about 8 frames under the same fence (no point taken until the map, the world view's
    states and the stream pause are settled), and a commit never loads and unloads at once. Measured: 6 riders, 7
    commits (3 unloads), sync test 0 failures over 4,894 rollbacks, plain == sync test, Windows == Linux.
  - **A rule found by the 6-human loopback:** an unload must never take a section a rider stands on or rides
    towards. When it ends is the machine's (streaming, wall clock), so a rider on it reads different collision on
    each machine: the first eviction left a capped rider's own location out of the need and every client desynced 30
    ticks after it. Every rider's current and next location are now never evicted.

- **The second PC's runs (2026-12-05, build b9ba0e2b; Ryzen 5 3600 VM, Windows 11 Home 26300 vs the main PC's
  Ryzen 9 9950X3D, Windows 11 Pro 26200):**
  - **Lockstep: byte-identical** to the main PC's over the whole route (the N0b cross-machine gate passes).
  - **Real time: not a valid comparison.** The pad script is indexed by rendered frames (vblanks), so on the slower
    machine its presses landed in different game states: the hashes part at AI tick 150, still in the pre-race state
    (race tick 0), and the race never started (419 hash lines, then the game sat until it was stopped; the main PC's
    race started at AI tick 181 and ran 3,000 ticks). This is the frame-indexed input noted below, not a determinism
    fault. Real-time cross-machine runs need tick-indexed input: the N1 session (descriptor races, inputs keyed by
    tick) is the test, over the internet in N1i.
  - **Round FP3 (2026-12-07), against a Linux reference of the same commit (b9ba0e2b):** the second PC's lockstep run
    has ticks.txt byte-identical (3,000 race ticks) and hashes identical in 57 groups over 3,337 ticks; `rand.bx`
    parts at race tick 1255 (AI tick 1435), as every Windows run against Linux (the back ends' presentation draws).
    Its real-time run was deterministic too: a Linux real-time run with the route's two Crosses taken out is
    identical to it in all 58 groups over its 419 lines and stops in the same state. The game sat at the pre-race
    prompt (game state 2, race tick 0) waiting for a Cross: the slow PC's race load (lower priority loaders starved
    while every picture was slower than a tick) ran past the route's Crosses. Fixed in the host's EE kernel (main
    draws without the baton) and the kit (the real-time run holds the route while a module loads; a 30-minute stop,
    since a lockstep run over ssh took 686 s on the second PC):
    port/FRAMERATE.md section 14. After: real-time runs with every picture at 30, 15 or 8 a second reach race tick
    3000, identical to lockstep from the countdown on but for the known `r3.ground` intro difference (COVERAGE.md 5).
- Real time: the pre-race intro's length follows the pad script's frames (vblanks), and the presentation draws
  `BXrand` once per rendered frame; online needs tick-indexed input (N0D's recorder as the replay source) and the
  per-rider streams of DESIGN §4.4 (no simulation draw from `BXrandom`; this route's race never did).
- The trick score and world objects in the hash; the input maps' float constants against the PS2's `(float)strtod`.
- Windows lockstep runs slowly with a hidden window (minutes instead of seconds); worth a look (N0E's host hygiene or
  the timer resolution of hidden processes, host/plat/wincrash.c).
