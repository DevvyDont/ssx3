<!-- Published copy of the working note online/ROLLBACK.md (privacy-scrubbed and regenerated): do not edit it here. -->

# Whole-state rollback: snapshots, restore, re-simulation, the sync test, the sound seam (rounds N0A1, N0A2)

DESIGN.md §4.2.3, §4.3, §4.3.1 and milestone N0a; RESIDENCY.md H1-H3; ROLLBACK_HOST.md (N0E). This round turns the
NP2 / NR2 / ST1 probes into `pc/net/rollback.{h,cpp}` plus the hooks and host pieces it needs. It is **off** unless a
mode turns it on (`SSX3_ROLLBACK=1` or `SSX3_SYNCTEST=K`): with both unset the classic gate is identical and no hook
does anything. Part 2 (misprediction-only rollback with remote inputs, sound reconciliation, the picture budget) is
listed in §9.

Fork base: b9ba0e2b (N0E). Patch: `N0A1_01_rollback.patch` (fork), `N0A1_ws.patch` (workspace: this file and
`tools/port/host_build.py`).

Part 2 (round N0A2, 2026-12-05; fork base 7c66f8e9): the sound subsystem out of the set behind a link-time seam (§6),
render-written presentation state kept live (§3), the part 2 results (§7) and costs (§8). Patches:
`N0A2_01_sndseam.patch` (fork), `N0A2_ws.patch` (workspace: this file, `tools/port/host_build.py`,
`tools/port/sndseam_gen.py`).

Part 4 (round N0A4, 2026-12-05, §11): a re-simulated tick's cost broken down and cut (the set's static part
write-protected until written, lean dropped renders: an 8-frame rollback 24.3 → 4.85 ms on Linux, 18.5 → 4.64 ms on
Windows), and the lens flares' depth answers replayed in dropped frames (the D3D11 pictures). For the session:
`PcRollbackRequest` answers out-of-ring requests (`kPcRollbackOutOfRing`), `PcRollbackRingTicks`, and
`PcRollbackCatchUp` for a reconnect's fast-forward.

Part 5 (round N0A5, 2026-12-05, §12): the "fallen tree" after a corrected wrong prediction was the presentation
generator `BXrandom`, kept live across rollbacks, not world state outside the set; `BXrandom` is in the set now.
Dropped frames ask for the lit instances' lights again (part 4's lean frames had left the game's light cache behind).
After a correction every word of the set is what a run without the wrong prediction has, and so are its pictures but
for depth-sampled effects (and a few pixels on one track, §12.6). A survey of the world objects riders change, and
re-simulations that take every second point (depth 8: Windows 3.95 ms, Linux 4.3-4.6 ms).

Round N1J (2026-12-05, §6.1): online clients ran without the sound seam (its installer looked only at
`SSX3_ROLLBACK` / `SSX3_SYNCTEST`). A re-simulation started a looped sound twice, and the orphaned copy decoded its
next bank's bytes into EA's sound heap, which crashed the mixer. The seam is now on for every client, and online
rollback refuses to start without it. Patches: `N1J_01_sndseam_clients.patch` (fork), `N1J_ws.patch` (workspace).

## 1. The pieces

| Piece | Where | What |
|---|---|---|
| Rollback, the sync test | `pc/net/rollback.{h,cpp}` | the ring of points, restore, re-simulation, the sync test, the costs |
| Hook `update_begin` | `cGame::update`'s first statement | the frame boundary: record the frame, close the point, run the sync test |
| Hooks `world_pages`, `stream_refresh` | `cWorldCache::update`, `cWorldView::update` | skip the hull-page work and the foci refresh in a re-simulated frame (RESIDENCY H3) |
| Hook `stream_pause` | `cGame::update`'s `updatePause_2306B8` (`#ifdef HOST`) | a re-simulated frame repeats its first run's stream-pause decision, without the streamer flush |
| `tick_input` / `tick_end` | `pc/hooks.cpp` | call the rollback first; the input recorder and the state hash only for ticks simulated the first time |
| The presentation pool | `host/plat/rollset.c`, `cMemMan_alloc` / `cMemMan_internalFree` (`#ifdef HOST`) | the top 16 MB of the arena: hull pages and the stream / sound / file I/O buffers, outside the game heap and the set |
| The game's data ranges | `host/plat/rollset.c`, four markers linked by `host_build.py` (`data_marks`, `with_marks`) | the game units' and hostdata's `.data` / `.bss`, on both hosts |
| Write tracking | `host/plat/rollset.c` `PlatWrittenPagesIn` / `PlatWrittenPagesReset` | soft-dirty over several ranges and the EE mirrors (Linux) |
| The sound hold | `host/plat/audio.c` `PlatAudioHold` | the driver tick asks for no buffer while held; a hold is taken only while `SNDDRV_thread` is idle |
| Frame counter | `host/gfx/nullgraphicsman.h` `setFrameCount` | the re-simulation replays the recorded counter |

The PS2 build is unchanged: `tools/elf_check.sh` with the patch applied, checksum OK and the hybrid build
byte-identical (the `stream_pause` change in `updatePause_2306B8` is `#ifdef HOST`, since the plain form changed
`cGame_update`'s code).

## 2. The rollback set

At the first race frame from `SSX3_SYNCTEST_FROM` (default: AI state 4, the countdown) the set is built once per race:

| Range | Size (Snow Jam) | Notes |
|---|---|---|
| The arena, base to the high-water mark + 1 MB | 17.0 MB (0x01000000..0x020E8000) | below the pool; if the heap passes the end, the ring restarts with a wider set |
| The game units' `.data` / `.bss`, hostdata's `.data` / `.bss` | 0.6 MB | the markers `GameMarkA..D` (link order: game units, the rest, hostdata) |
| The scratchpad | 16 KB | 0x70000000 |
| VU memory | 64 KB | 0x11000000 (VU0 / VU1 data and code) |

7 ranges, 17.6 MB. The journal tracks them page-rounded and restores only the bytes inside each range.

## 3. What stays live

Kept ranges are saved before the restore and put back afterwards. Their bytes are inside the set, so the restore
overwrites them first.

**Put back right after the restore** (the interrupts and the I/O threads write them at any time):

- the pad cache (`PadCache`, 0x2EFC bytes), `TIMER_ticks` and `libticks`;
- the file layer, `[pFileDeviceMem, hashcollision)` in hostdata's `.bss`: the async file requests, the STREAM / HLA
  counters, the CDVD driver, its file table and sector buffer, and **its callback thread's stack**;
- part 2 (round N0A2), the sound subsystem's globals, now outside the set like its heap (§6): EA's snd `.bss`
  `[sndss, gFileDevice)` and `.data` `[SNDSYS_getopts_ret, gFileSysOpts)`, the system task table
  (`systemtasksubs`) and `SYNCTASK_runTick`, `cSSXAudio`'s long-air flags, and the snd heap when it lies in the set;
- round FS1 (MODES_ONLINE.md 12.7): the sound units' small data `[gSSXAudio, gMusicSys]` (the ELF's `.sdata`: the
  subsystems' pointers, the mix scalings, the long-air flags, Pathfinder's hooks, the speech flags) and the Pathfinder
  glue's tables `pathxSND_players[24]` and `pathxSND_banks[24]` (sound/bankmonitor's `.bss`, 0x420 bytes, apart from
  EA's). The music's stream players open and close in the render's `cSSXAudio::Update`; restored, the table lost a
  player whose voice the live PATH layer (`PATHI_players`, in snd `.bss`) still held, and `cSongInstance::
  GetStreamHandle` read the null slot (the 6-human loopback's music crash, a client whose song opened inside its ring).

**Put back after the re-simulation** (presentation and sound, which the re-simulation must not change):

- `cWorldCache::m_StreamMan`, the hull page table (`m_uiNumHullPage` .. `m_iTouchStaleAge`), the stream foci;
- the tag arrays of the streamed images and light pages (type 9 / 10);
- `BXrandom` (parts 1-4; since part 5 it is in the set and re-simulated, §12.2);
- part 2: each rider's `LastMotionType[2]` / `LastSnowType[2]` (`cRider` 0x760..0x770). Only the sound code reads or
  writes them (src/sound/soundsys.cpp: `cSSXAudio::BeginRiderSound` 1146-1149, `HandleGlide` 1288-1300,
  `HandleAIGlide` 1345-1353, `HandleCarve` 1394-1405; declared in include/ai/rider.h 554 / 556; no offset access
  elsewhere). The render's `cSSXAudio::Update` runs those voice callbacks, so a restore restarted the glide loops
  (1,906 extra plays at any K);
- part 2: the ranges the render notes (`PlatPresNote`, host/plat/rollset.c): render-written presentation state inside
  game memory. Today the light halos' occlusion, `tHaloRecord::m_fOcclude[2]` in the world data, which
  `cLensFxMan_SampleLens` writes from the depth samples at draw time (`cNullLensFxMan::sampleZBuffer` notes each
  record). A restore reverted it, and the stadium lights' halos vanished after the countdown.

`cAppMan::TimerTick` / `FracTick` and the frame counter are read live before the restore, replayed during the
re-simulation and put back (plus any vblanks that arrived during it).

**Outside the set altogether: the presentation pool** (`PlatPresAlloc`, chosen by allocation name):

| Allocation | Owner, and why |
|---|---|
| `BxStream SHAREDMEM` (type 0x45000000), `cHullPage`, `cHullPage Entries` | the streamed hull pages (RESIDENCY H1) |
| `cStreamMan CDBUFFER`, `cStreamMan DECOMPRESS` | the stream manager's buffers; its STREAM state lives in the CD buffer (crash 1 below) |
| `Stream`, `StreamBuffer`, `StreamArray`, `PathfinderStream`, `PathfinderOverlay`, `CircFIFOBuff`, `AsyncSysBuffer`, `ASYNCFILEBUF`, `ASYNCFILE` (the async file request pool: N0F, COVERAGE.md §5) | the sound system's stream memory (`SNDSTRM_create`), its FIFOs and the async file buffers, which the sound thread and the file layer fill (crashes 2 and 3) |

The pool uses about 2.8 MB (peak 3.3 MB) of its 16 MB. Pool blocks have no stand-in block in the game heap, so with
the pool on the heap's layout differs from a run without it. Every peer of an online race runs with it on, and the
classic gate is identical either way (measured).

How each exclusion was found:

1. With only the hull pages pooled, K=1 crashed at race tick 2904 in
   `cStreamMan_processChunk` -> `cWorldCache_addBxStreamDataTest` (a null table, a garbage chunk type). The stream
   manager was live, but its CD buffer was restored.
2. In real time, K=1 crashed in `SNDSTRMI_releasecallback` (`SNDDRV_thread`). The hold had been taken while a driver
   tick was out, so the thread finished it on restored state. Fixed by taking the hold only when the thread is idle;
   otherwise the rollback waits for a later frame. No rollback was deferred in any run.
3. In real time, K=8 and K=30 crashed in `SNDSTRMI_parsedata` (main thread, `SNDSYS_service`) and
   `SNDSTRMI_framescallback` (the driver thread): a restore under a running read. Pooling the sound I/O tags fixed it
   on Linux (`ASYNCFILEBUF` and `PathfinderOverlay` were the last ones added). Windows real time at K=30 still crashes
   in `SNDSTRMI_framescallback` (§7): the list is not complete. Part 2 (the whole sound subsystem outside the set, §6):
   no crash at K=30 in real time on either host.

## 4. Points and restore

A **point** is the set's state at the entry of a game frame: `cGame::update`, after `cSSXApp::preUpdate` has fed the
pads. A frame normally simulates one tick, or none (a stream pause, the pause menu).

- **Journal** (`SSX3_ROLLBACK_SNAP=journal`, the default on Linux). At each point, the pages written since the last
  point (soft-dirty over the base view and the `+0x20000000` / `+0x30000000` mirrors) are journalled, each with its
  previous contents taken from a shadow copy of the set. The shadow then follows the live page. The ring holds 128
  entries.
- **Compare** (`=compare`). The same journal, but the written pages are found by `memcmp` against the shadow. This
  mode needs no OS support.
- **Copy** (`=copy`, the default on Windows). A full copy of the set at each point; the ring holds K + 10 copies.

A restore to point g, journal modes:
1. Pages written since the newest point go back to the shadow.
2. The entries are applied from g up to the newest, each page once (the oldest contents win), through a seen-bitmap.
3. The tracking is reset. The shadow already holds the restored pages.

In copy mode, a restore copies point g back.

## 5. Re-simulation: frames, not ticks (ST1, RESIDENCY H3)

Each frame record holds:
- the AI tick, the race tick and the AI state;
- `cAppMan::Tick` and `TimerTick`;
- the frame counter;
- `cGarbageMan::mCurCan`;
- `BXrandom` (since part 5, checked rather than set: §12.2);
- the two `cInputPad` objects (0x2A4 bytes each, as `preUpdate` left them);
- the ticks the frame simulated;
- its stream-pause decision (`IsStreamPaused` after it);
- its state hash and group hashes.

For each frame from g to the newest, the re-simulation:
1. sets the recorded `TimerTick` and frame counter (and, before part 5, `BXrandom`);
2. runs `cGame::update`. In it, `world_pages` / `stream_refresh` skip the page work, and `stream_pause` forces the
   recorded pause decision (a paused frame runs the pause branch without the streamer flush);
3. adds any vblank delivered meanwhile to the live timer;
4. rotates `cGarbageMan`'s can if the frame's render did;
5. writes the next frame's pads and `cAppMan::Tick`;
6. closes the point again (re-simulated frames are journalled too; since part 5 in copy mode every second one, §12.5).

It must simulate as many ticks per frame as the first run did, and it must end on the target AI tick. Otherwise the
sync test fails.

Inputs come from the per-frame records of the game's own pad objects. This is the local, recorded case. Part 2 feeds
remote pads into the same slots.

## 6. Sound: outside the set, reconciled at its seam (part 2, round N0A2)

Part 1 restored the sound state with the set and put EA's library back afterwards; the game objects' handles were
restored, so sounds started again after every rollback (7.3 times the key-ons). Part 2 takes the whole sound subsystem
out of the set and puts one seam between it and the simulation.

- **Outside.** The subsystem is the src/sound units (`cSSXAudio`, the music, speech and world sound systems) and EA's
  snd / Pathfinder / speech library. Every allocation made inside a seamed call (any thread: `PlatSeamDepth`) goes to
  the presentation pool, and its globals are kept ranges (§3). So a restore never takes it back.
- **The seam** (pc/net/sndseam.cpp, host/plat/seam.c). The functions of the subsystem that code outside it calls:
  171 of them, from the objects' undefined references (tools/port/sndseam_gen.py writes `sndseam_table.inc`; `--check`
  in a build tests it). tools/port/host_build.py links each with `--wrap` (GNU ld and LLD, both targets): a call goes
  to a stub (`PLAT_SEAM_WRAPPER`, pc/net/sndseam_wrap.c) whose first test is a flag. With rollback off the flag is 0
  and the stub jumps straight to the function: no code is patched, nothing else runs, and the rollback-off frames are
  identical to the build before the seam (measured, §7). Functions that return a structure through a hidden pointer
  cannot be replayed and are left out (none today).
- **Recording.** In a first-run race frame (the hooks `update_begin` .. `update_end`), each call the main EE thread
  makes from outside the subsystem runs and is recorded with the frame: the function, the argument words it reads
  (stack addresses masked, since a re-simulation runs deeper), its result (eax, edx, the x87 top), and the handles of
  the sounds it started (`SNDBANK_play`, an inner seam).
- **Re-simulation.** Calls are matched in order against the frame's record (a look-ahead of 8). A matched call does not
  run: its recorded result is returned, so the game objects end with the handles and flags they had and nothing plays
  twice. A call with no match (a misprediction changed the game) runs at once: its sound starts late, by the
  re-simulation's length. Recorded calls the re-simulation did not make are undone after the frame (their sounds stop,
  `SNDstop`). The frame's record then becomes the re-simulated one.
- **Elsewhere** (the front end, loading, the render's `cSSXAudio::Update` and its voice callbacks): calls run. Calls
  from inside the subsystem and from other threads always run.
- The driver tick is still held during a rollback (`PlatAudioHold`), so `SNDDRV_thread` never runs while the set is
  restored (the pooled stream buffers are read by the restored game objects until the re-simulation ends).
- `SSX3_SNDSEAM=0` leaves the seam out (the part 1 behaviour); `SSX3_SNDSEAM_TEST=N` treats every Nth matched call of
  a re-simulation as mispredicted (its sounds stopped, the call run again): the reconciliation's test.

### 6.1 Online clients rolled back without the seam (round N1J, 2026-12-05)

**The report.** Round N1I's cross-PC run A-a (fork 29fa9127): the bot client (slot 1, audio and graphics null)
crashed at race tick 15,127, executing 0x45997800. `MIX_audioslice` (`SNDDRV_thread` → `MIX_audio`) had called a
voice's `filterhead->filterfn`, which held a float (4911.0). Its hashes were 0 bad up to the crash.

**The cause.** The seam's installer (`sInstall`, pc/net/sndseam.cpp) tested `SSX3_ROLLBACK` and `SSX3_SYNCTEST`
only. An online client turns rollback on later, at the session's start (`PcRollbackOnline`), so every client since N1
ran with the seam off (its log: "sound seam off"). Two things followed. Its sound calls ran again in every
re-simulated frame. Its sound memory was in the game heap, inside the set: the banks' `StaticSoundMem`,
`mSoundHeap` and `PathfinderStream` (the pool takes the presentation names, and seamed calls only when the seam is
on). The crash's chain, from the debugging runs (this PC's loopback, the server's `SSX3_NET_SIM=lat=65`):

1. Tick 5971: the location's ambience starts, a looped MicroTalk sample (`SFILTER_unpackmtlf`, which never ends on
   its own): voice A. A rollback re-simulates that frame, and the call runs again: voice B starts at tick 5974. The
   restored game object takes B's handle.
2. Tick 6217: the game stops B. A plays on, and nothing refers to it any more.
3. Tick ~15,290: the next location's bank is loaded (`FILESYS_read` → `MEM_copy`) into the same `StaticSoundMem`
   block, under A.
4. A's decoder (`CMTBLKDecf_Decode`, codec version 1) reads the new bytes as a raw-PCM patch: offset 4615, 12,187
   samples. A decoded frame holds 432. It writes them from `data[4615]` on, past its 0xD68-byte decoder, over the
   next blocks of EA's sound heap. One of them is another voice's 64-byte resampler node (`MIX_setpitch`); its
   `filterfn` becomes a sample (25221.0 here, 4911.0 in A-a). The mixer calls it on the next slice.

**Evidence.**
- Hardware watchpoints (debug registers on every thread, on the node and on a word of the bank) caught the node's
  writer: `CMTBLKDecf_Decode` ← `SFILTER_unpackmtlf` ← `func_003CB540` ← `MIX_audioslice`. They caught the bank's
  writer too: the file reads at ticks ~5970 and ~15,290. No rollback restore wrote either.
- A check of every live voice's filter chain, before the driver tick and after the mix, put the corruption inside one
  tick: good before it, bad after the mix.
- A per-tick log of the looped voices showed A and B with the seam off (both runs). With it on there was one voice,
  ticks 5971..6216, its node in the pool.

**Ruled out.**
- (a) A restore racing the mixer: the driver tick is held while a rollback runs (`PlatAudioHold`), and no restore
  wrote the node or the bank.
- (c) The finish: it comes about 1900 ticks later.
- (d) A plain mixer bug: offline races, the sync test (seam on, K=8) and Linux slot-1 sync tests with the seam on and
  off (K=2) are clean.

**The fix.**
- pc/net/sndseam.cpp `RollsBack`: the seam is installed for an online client too (`SSX3_CONNECT` without
  `SSX3_SERVER`, read in the static constructor as pc/net/netgame.cpp's `Boot` reads them). Its sound memory then goes
  to the pool, and a re-simulation replays the recorded calls (§6).
- pc/net/rollback.cpp `PcRollbackOnline`: online rollback refuses to start (`HostFatal`) without the seam, unless
  `SSX3_SNDSEAM=0` asks for the comparison. That case logs it once.
- The server does not roll back and keeps no seam. A spectator gets the seam and never re-simulates.

**Results** (the same race; every bot took 95-97 online rollbacks by race tick 14,400. Whether it crashes depends on
which frames the re-simulations span. Bot crashes / sessions):

| bot build | crashes | hashes (both clients) |
|---|---|---|
| fork 29fa9127 (A-a's exe) | 2 / 5 (both at tick 15,127, as A-a) | 0 bad to the crash |
| debugging builds without the seam | 9 / 17 | 0 bad to the crash |
| the fix (5 runs, then 8 of `loopback_race.sh` on fork a4f85b1d) (¹) | 0 / 13 | 590 checked, 0 bad each |
| the fix with `SSX3_SNDSEAM=0` | 1 / 2 (at tick 15,127) | 0 bad to the crash |

(¹) The 8 `loopback_race.sh` sessions: server latency not applied (role.bat argument split, fixed in N3C: SESSION.md
§12.7); re-run with latency: 16 sessions (`--runs 2` at a time), 0 crashes, every client 591 checked, 0 bad (SESSION.md
§12.6).

Linux, with the fix: the same session over loopback (both clients 590 hashes, 0 bad, both finish), and the sync test
(K=8, the same race from slot 0: 0 failures over 17,307 rollbacks). Checks: trap_check 0 (both), cc_check 0 fatal,
override_check 0, odr_check 0 new, the determinism audit 0, classic_check identical (3000 ticks).

**Regression test.** `tools/online/loopback_race.sh --exe EXE --out DIR --runs N` runs N such sessions at once
(Windows, from WSL) and fails on any crash, non-zero exit or bad hash. `--bot-env SSX3_SNDSEAM=0` brings the crash
back.

## 7. The sync test

`SSX3_SYNCTEST=K` (1..60). At every frame entry, once K ticks are recorded, the test rolls back K ticks and
re-simulates to the present. Every re-simulated tick's state hash must equal its first run's in every group but
`rand.bx` (pc/net/statehash's 58 groups); a mismatch logs `SYNC TEST FAILED` with the tick and the groups
(`SSX3_SYNCTEST_FATAL=1` makes it fatal). The frame's simulated tick count and the final AI tick are checked too.

Test modes:
- `SSX3_ROLLBACK=1`: the machinery (pool, records, points) without rolling back. It is the reference for the costs
  and for rendered identity.
- `SSX3_SYNCTEST_PAUSE=N`: every Nth first-run frame pauses as a stream stall would. The classic route never stalls,
  so this is how paused frames get re-simulated.
- `SSX3_SYNCTEST_BX=scramble`: re-simulated frames start from a scrambled `BXrandom`. The hash must still match.

Other options: `SSX3_ROLLBACK_SNAP`, `SSX3_SYNCTEST_FROM`, and `SSX3_ROLLBACK_LOG=N` (a cost line every N frames).

### Results (the classic route, Snow Jam, 1 human + 5 AI, 3000 race ticks from the countdown)

The scripted route ends at race tick 3000 (`SSX3_EXIT_TICK`), before the finish line. The finish is N0f's coverage
item (NR2 R6). Every run that finished had 0 hash failures, 0 tick-count failures and 0 deferred rollbacks. "Classic" is
`classic_check.sh --compare` against the accepted reference.

| Host, pacing | Mode | Rollbacks | Ticks re-simulated | Classic |
|---|---|---|---|---|
| Linux, lockstep | K=1 / K=8 / K=30 (journal) | 3178 / 3171 / 3149 | 3178 / 25368 / 94470 | identical |
| Linux, lockstep | K=8, compare; K=8, copy | 3171 each | 25368 each | identical |
| Linux, lockstep | K=8, `SSX3_SYNCTEST_PAUSE=7`; K=30, `=13` | 3699 / 3411 | 29592 / 102330 (529 / 264 paused frames) | differs (the pauses move the race), as expected |
| Linux, lockstep | K=8, `SSX3_SYNCTEST_BX=scramble` | 3171 | 25368 | identical |
| Linux, real time | K=1 / K=8 | 3178 / 3171 | 3178 / 25368 | identical |
| Linux, real time | K=30 | 3149 | 94470 | differs from race tick 168: see below |
| Windows hidden, lockstep | K=1 / K=8 / K=30 (copy); K=8 with pauses | 3178 / 3171 / 3149 / 3699 | as on Linux | identical (pauses: differs, as expected) |
| Windows hidden, real time | K=1 / K=8 | 3178 / 3171 | 3178 / 25368 | identical |
| Windows hidden, real time | K=30 | - | - | **crash** at race tick 24: see below |

**Real time, K=30.** The -O0 build needs about 30 ms a frame at K=30 (28 ms of it re-simulation), so the game falls
behind real time (19 fps on average). The pad script is indexed by pad frames, which are vblanks, so the scripted
inputs land on other ticks and the race leaves the reference. Any run that drops below real time would do the same.
The sync test itself passed on every tick. At K=1 and K=8 the real-time runs held 59.9 fps and matched the
reference.

**Windows, real time, K=30: a crash (fixed in part 2, §6).** An access violation reading 0x1C in
`SNDSTRMI_framescallback` (`SNDPKTPLAYI_flushcallbackdata`, `SNDDRV_thread`) at race tick 24. Linux real time had this
same crash at K=8 and K=30 before `ASYNCFILEBUF` / `PathfinderOverlay` joined the pool. Some sound-stream object that
the driver thread reads through a callback is still in the restored game heap. The tag list (§3) is a hunt that is not
finished. Part 2 should move the whole sound subsystem's allocations (`cSSXAudio` and everything under it) out of the
set, and reconcile at `cSSXAudio`'s API (§9.1). That one change also covers the repeated sounds below.

**Rendered identity: not met (open).** Linux software back end, lockstep, a frame every 50:

| Pair | Frames that differ |
|---|---|
| plain vs `SSX3_ROLLBACK=1` | 1 of 105 (frame 3800: 7,057 pixels, at most 5 levels: the pool's different heap layout, or noise to check) |
| plain vs K=8 | 62 of 105, from frame 2100 (the first race frames) on: up to 52,000 pixels, up to 222 levels |

Windows, hidden D3D11, lockstep, a frame every 50: `SSX3_ROLLBACK=1` vs K=8 differ in 65 of 107 common frames, also
from frame 2100 on. That is the same picture on both back ends. No frame end was dropped: every sampled frame was
written in all runs, give or take the last one when the run stopped.

The simulation is identical (every hash group matches), so the difference is presentation state that a restore takes
back and the re-simulation does not redo. The suspects are state advanced by `cGame::render` rather than
`cGame::update`, inside arena objects: effects and particles (board wakes, spray, streamers), crowd animation, skin /
sway matrices, and per-render caches. The diff boxes cover the riders' lower screen and the crowd / sky band. Next
step, a cheap one: arena dumps at the same frame with and without K=8 (`SSX3_ARENA_DUMP`), with the differing words
mapped to allocations. Each such object then goes into the pool or kept range B (presentation, kept live), or the
re-simulation runs its render-side step.

**Real audio: sounds repeat (open, part 2).** Linux, lockstep, `SSX3_AUDIO=wav`, `SSX3_AUDIO_LOG=1`, 3000 race
ticks:
- With `SSX3_ROLLBACK=1`: 252 voice key-ons.
- With K=8: 1,844 key-ons.

Neither run crashed, and no hash failed. The driver is held during re-simulation, and the re-simulation's own requests
are dropped with the restored snd state, so the extra voices start **after** the rollbacks. The likely cause is a
restore reverting the game's handles and "playing" flags (the §9.1 list): `cSSXAudio`'s loop handles, the attached
sounds, the play history whose indices are restored while its array is live, and the riders' sound handles. The game
then sees a sound as not playing and starts it again. With a rollback every frame this compounds. Misprediction-only
rollback makes it rarer but does not remove it; §9.1's reconciliation does.

### Part 2 results (round N0A2; the same route, frames every 50 frames: 105 pictures)

| Check | Linux (sw back end) | Windows (hidden D3D11) |
|---|---|---|
| Rollback off (no `SSX3_ROLLBACK` / `SSX3_SYNCTEST` / `SSX3_PRES_POOL`) against b9ba0e2b, with the seam's stubs linked | 0 of 105 pictures differ | 0 of 105 |
| Sync test, lockstep, K=1 / 8 / 30 | 0 failures each | 0 failures each |
| Sync test, real time, K=30 | 0 failures | 0 failures, no crash (part 1 crashed in `SNDSTRMI_framescallback`) |
| Drawn pictures, K=8 against no rollback | 57 of 105 differ (part 1: 62) | 57 of 105 |
| Drawn pictures, `SSX3_ROLLBACK=1` against no rollback | 1 of 105 (frame 3800: 8,163 pixels, at most 5 levels) | |

The seam at K=8: 87,169 calls recorded, 695,631 replayed in re-simulations, 0 without a match, 0 undone; 26,719 calls
outside race frames. With `SSX3_SNDSEAM_TEST=50`, 13,912 matched calls were treated as mispredicted: all undone
(13 sounds stopped) and run again, and the sync test still passed. Pool use with the sound subsystem in it: 4.0 MB
(peak 4.5 MB).

Sound (`SSX3_AUDIO=wav`, key-ons counted by the software SPU2): no rollback 252, K=1 252, K=8 250 (part 1: 1,844 at
K=8). The remaining differences are small pitch offsets (±2-8 in the driver's units) from 41 s on.

**Drawn pictures.** Two causes found so far:

1. The light halos (fixed): render-written occlusion in the world records (§3, `PlatPresNote`). With it, the pictures
   match through frame 2350 (part 1: from frame 2100 on, the stadium lights' halos were missing).
2. Open: from frame 2400, the riders' board spray and the snow puffs differ. The state behind them
   (`cDynamicColourEmitter`, `cBaseClass_DynamicEmitter`, `cGMRaceHandler`, `cTrackPath`, `cHUDRadar` and a few
   unnamed chunks) ends a re-simulation different from the first run, but the render does not write it. What a
   picture's render writes into the set was measured (`SSX3_SYNCTEST_DIFF` with the set copied at `update_end` and
   compared at the next `update_begin`), and keeping all of it live does not change the count. Ruled out: the lockstep
   clock (re-simulation made free in virtual time: no change), the garbage cans' rotation, the graphics slots the
   re-simulation calls (`UpdateFullScreenEffects`, `DeleteGridMesh`) and the render's culling output (`gVu0Frustum`,
   `gVu0Occluders` replayed per frame: no change). The hashed simulation is unaffected (the sync test passes; these
   objects are not in the hash). Next: compare each re-simulated frame's set against the first run's state at the
   same point (not only after the last frame) to find the first diverging word, then watch it.
3. `SSX3_ROLLBACK=1`'s one picture: the pool moves heap blocks, so address-ordered drawing may differ (not
   investigated).

Part 3 (round N0A3, §10) found the causes: the objects named above were misattributed, and the rest is presentation
state the update and the render share. Re-simulated frames now run their render too: 1 picture of 105 differs at K=8.

## 8. Costs

Measured per point (one per frame), on the main thread, -O0 build, Snow Jam set of 17.6 MB. With `SSX3_ROLLBACK=1`,
points are taken every frame but nothing rolls back: this is the cost a race pays on every tick.

| Host, snapshot | Per point | Find | Reset | Bookkeeping | Copies | Pages a point |
|---|---|---|---|---|---|---|
| Linux, journal (soft-dirty) | 0.81 ms (max 2.6) | 0.11 (pagemap, 3 views) | 0.42 (`clear_refs` 4) | 0.005 | 0.27 (2 × 4 KB a page) | 227 (max 388) |
| Linux, compare | 1.25 ms (K=8) | 1.0 (memcmp of the set) | 0 | small | 0.2 | 172 |
| Linux, copy | 1.00 ms (max 4.3) | 0 | 0 | 0 | 1.00 (17.6 MB) | all |
| Windows, copy | 0.71 ms (max 1.8) | 0 | 0 | 0 | 0.71 (17.6 MB) | all |

Rollback costs. The restore is journal entries g..f on Linux, or one copy on Windows. Re-simulation includes the points
it closes.

| | Linux K=1 | Linux K=8 | Linux K=30 | Windows K=1 | Windows K=8 | Windows K=30 |
|---|---|---|---|---|---|---|
| Restore | 1.37 ms | 1.45 ms | 1.91 ms | 1.10 ms | 0.92 ms | 0.96 ms |
| Re-simulation, per rollback | 1.10 ms | 7.9 ms | 31.1 ms | 1.58 ms | 9.1 ms | 33.9 ms |
| Re-simulation, per tick | 1.10 ms | 0.99 ms | 1.04 ms | 1.58 ms | 1.14 ms | 1.13 ms |
| Whole frame (point + rollback) | 3.4 ms | 10.2 ms | 33.8 ms | 4.1 ms | 10.9 ms | 35.5 ms |

Real-time frame rates (`SSX3_PERF_LOG=10`), Linux: plain 60.0, `SSX3_ROLLBACK=1` 60.0, K=1 59.9, K=8 59.9, K=30 19.0
(min 2.5). Windows (hidden D3D11, `SSX3_PERF_LOG=10` averages that include the first, loading line): K=1 54.2, K=8 54.2.

### Part 2: frame times against offline (round N0A2)

DESIGN §4.2's target is a frame-time p99 within +1 ms of offline and at least 0.90 times its picture rate. Measured on
the route of §7 in real time, uncapped (`SSX3_LOCKSTEP=0 SSX3_FPS=uncapped`; the pictures between ticks are
interpolated), over the race's pictures (game frame 2200 on): `SSX3_PERF_TIMES=file` (host/plat/perf.c, new: each
picture's interval), percentiles from it. Two offline runs give the noise.

| Host | Run | Pictures/s | Mean | p99 | Per point (rollback log) |
|---|---|---|---|---|---|
| Linux (sw back end) | offline | 3,608 / 3,636 | 0.28 ms | 2.94 / 2.91 ms | |
| Linux | `SSX3_ROLLBACK=1`, journal (part 1's default) | 3,269 (0.90x) | 0.31 ms | 4.36 ms (+1.4) | 0.89 ms (max 2.4): reset 0.44 |
| Linux | `SSX3_ROLLBACK=1`, copy | 3,338 (0.92x) | 0.30 ms | 4.00 ms (+1.1) | 0.97-1.00 ms (max 1.9) |
| Windows (hidden D3D11) | offline | 230.2 / 229.9 | 4.34 ms | 7.39 / 7.41 ms | |
| Windows | `SSX3_ROLLBACK=1`, copy | 222.9 (0.97x) | 4.49 ms | 8.22 ms (+0.8) | 0.70 ms (max 2.2) |

The p99 falls on the pictures that run a tick (about 60 of 3,600 a second), so it is the tick's cost plus the point's.
The cheapest of the options below that keeps the sync test passing is option 1's third form, copy mode on Linux too:
it needs no new code, has no OS dependence, and its worst point is lower than the journal's (no `clear_refs` walk of
the whole process). It is now the default on both hosts (`SSX3_ROLLBACK_SNAP=journal` keeps the journal for
comparisons); the Linux sync test passes with it at K=1, 8 and 30 (lockstep). Windows meets both targets (+0.8 ms,
0.97x). Linux reaches the picture-rate target but is about 0.1 ms over the p99 one, at a picture rate (3,600 a second
from the software back end with nothing to show) where the tick frames are the whole p99; the next steps are options
3 and 4 below (the copy off the critical path, and a smaller set), not built in this round.

### What part 2 can cut from the per-tick cost

Against DESIGN §4.2's target (p99 within +1 ms of offline), the snapshot alone is 0.7-0.8 ms on average, with maxima
of 1.8-2.6 ms.

1. **The Linux reset (half of the journal's cost).** `clear_refs` walks every page table of the process, not just the
   set: the host heap, the three EE views of the arena, the graphics back end. Options:
   - `PAGEMAP_SCAN` with `PM_SCAN_WP_MATCHING` (Linux 6.7+; WSL's kernel is 6.6): read and clear only the set's
     ranges in one ioctl.
   - A userfaultfd write-protect journal: copy a page at its first write, so there is nothing to find and nothing to
     reset.
   - Copy mode on Linux too: 1.0 ms, no OS dependence, the same code as Windows.
2. **Points only where a rollback can land.** With remote inputs, a point is needed only at frames that still have a
   predicted input. Once every frame up to f is confirmed, older points are dropped and no new point is needed until
   the next prediction. With 1-2 frames of input delay on a LAN or a good link, most frames could skip the point.
   A sparser variant keeps a point every N frames and re-simulates up to N - 1 extra frames on a rollback. That
   trades the per-tick cost for rollback depth.
3. **Off the critical path.** At 60 fps the main thread idles until the next vblank after rendering. A point is the
   state at the next frame's entry, and nothing in the set changes between the render's end and that entry, except
   the interrupt-written ranges, which are kept. So the copy (or the journal's copies) can be taken in that idle time,
   on the main thread or a worker that the main thread waits for before the update. The cost then lands in the frame's
   slack, not its critical path.
4. **A smaller set.** Most of the 17.6 MB never changes during a race (models, textures, world data loaded at race
   start): 227 of about 4,500 pages change per tick. For the copy mode:
   - a race-start split into a "static" part, checked by a cheap hash at each rollback instead of copied;
   - or Windows write-watch on a `MEM_WRITE_WATCH` arena (ROLLBACK_HOST.md §5, deferred).
   This would bring Windows to the journal's 1.8 MB a point.
5. **-O2** (DESIGN §4.2): re-simulation is about 1 ms a tick at -O0, which limits the depth that fits a frame (about
   8-10 ticks at 60 fps today).

## 9. Open for part 2

### 9.1 Sound reconciliation (the spec; done in part 2 at the seam, §6)

Part 2 reconciles at the subsystem's boundary instead of object by object: the objects below now live outside the
set, and their handles come back from the seam's record, so none of the per-object steps in the table is needed. What
remains from this list: rumble during re-simulation; and the queries (below) are answered from the frame's record in
a re-simulation, but online they must still not feed the simulation (the determinism audit).

Objects whose sound handles a restore reverted (part 1), so that they disagreed with the live snd library:

| Object (where) | Handles / state | Reconciliation needed |
|---|---|---|
| `cSSXAudio` (game heap, "SSXAudioSystem") | `mTurboHandle`, `mPointsEventHandle`, `mCharLandHandle`, `mCharLiftHandle`, `mToneHandle`, `mThunderHandle`, `mUberSpinHandle`, `mAvalancheLoopHandle`, `mLoadingLoopHandle`; `AttachedSounds[30]` (`handle`, stopped through `BANKMONITOR_StopHandle`) | key each start by (tick, emitter, sound id). After a re-simulation, a live voice no request matches is stopped with a short fade; a request with no live voice starts late, at its offset; a handle field is rewritten to the live voice's handle |
| `cSSXAudio::mPlayHistory` | head / tail in the object (restored), the array in the pool (live) | moves wholly to one side. Kept live and keyed by tick, it is the natural place for the reconciliation's record |
| `cRider` (×6) | `mSoundHandles[4]` (`cRider_OnEndObjectUse`), `LastSnowType` (the surface loop), the `mAudio*` levels | the surface / board loops are continuous: after a re-simulation, re-aim them (volume, pitch) instead of restarting them |
| The music and speech systems (`cMusicSys` / `cBankMonitor`, `cSpeechSys`, `cSongInstance`, `cStreamInstance`) | stream handles, Pathfinder events, the DJ / speech queue | already outside in practice (the streams' memory is pooled and the library is live). The script's `HandleMusicEvent` / speech events made in a re-simulation are dropped today; part 2 dedupes them by (tick, event) |
| `cAsyncSys` | the request queues (`CircFIFOBuff`, pooled), the object (game heap) | split like the play history: move the object to the pool or key its requests |
| Script objects that call `BANKMONITOR_GetHandle` / `StopHandle` (`cSSXScriptEngine`) | handles stored in script state | same keying as `cSSXAudio` |

Queries that return sound state to game code (`cSSXAudio_isPeakIntroDone`, `GetSFXPaused`, `isFirstTimeOnPeak`,
`getPathfinderCanChangeVolume`, `SNDSTRM_status`) must not feed the simulation online, or they must be answered from
the tick-keyed record. The real-audio run (§7) did not crash, but sounds repeat after rollbacks (1,844 key-ons
against 252). Rumble during re-simulation is not handled yet.

### 9.2 The rest

- **Misprediction-only rollback.** Feed remote pads into the input records, roll back only to the first mispredicted
  frame, keep points only for frames that can still be rolled back to, and confirm (drop) the older ones.
- **Snapshot cost** (§8). Cut the per-tick reset, and on Windows, move from full copies to written-page tracking.
- **Drawn pictures** (§7, part 2): done in part 3 (§10: re-simulated frames run their render).
- **The picture budget**: re-simulation and the drawn frame within the frame time at the target depth (§8: about
  1 ms a re-simulated tick).
- **BXrand.** Every re-simulated frame draws it (crowds, particles). The scramble test shows the hashed simulation
  does not read it over 8 ticks. Online race seeds must still come from the race descriptor (N0E2).
- **The finish line.** The scripted route stops at race tick 3000. Extend it to the finish (NR2 R6).

## 10. Part 3 (round N0A3): the pictures, and the point off the critical path

### 10.1 What a re-simulation did not reproduce

The tool: `SSX3_SYNCTEST_DIFF=DIR` now compares the set after each re-simulated frame's update with the first run's
set at the same point. The first run's set is copied at every `update_end`. For each diverging word it gives the first
frame, its depth in the re-simulation and both values; it also counts the words each first-run render changed.
`DIR/words.txt` and `DIR/frames.txt` are mapped to allocations through an allocation log, a diagnostic kept out of the
patch.

| Part 2's name (§7) / what diverged | What it is | Kind | Fix |
|---|---|---|---|
| `cGMRaceHandler`, `cTrackPath`, `cHUDRadar`, `cTransitionMan`, `cGame` | Misattributed: part 2 named words after the nearest vptr in shared block-pool chunks. They are UI Font +0x28, `BoaderShadow` (the `TrackPaths` block sits next to it), `SnowBox`, GameModule +0xAC (`cGame::mUpdateTick`), `cOVStateHUD1P` +0x88 and the HUD's render statics. The real `cGMRaceHandler` (0xD0) and `TrackPaths` blocks do not diverge. | presentation, written by the render | the render re-run (§10.2) |
| The board spray and snow puffs (`DynEmitterData` Colours / Positions / Velocities) | `cSoundSys_SndRand` (src/sound/bankmanager.cpp) draws `BXrandom` inside seamed sound calls; a replayed call skipped those draws, so the particles that drew next got other numbers (part 2's frame 2400) | presentation | pc/net/sndseam.cpp: a call records `BXrandom` after it when it drew; a replay sets it |
| `cWorldSound` (+0x110; allocated by cGame's load) | written by the seamed `cWorldSound_TriggerWorldAudio` | sound | the presentation pool (by name, host/plat/rollset.c) |
| `cRider::mWipeoutSlideHandle` / `mWipeoutTumbleHandle` (rider.h) | stored by the seamed wipeout calls (soundsys.cpp); only the sound code reads them | sound | kept range B |
| EA speech `.data`, `SPCHI_initMagic` .. `SPCHI_randomHistoryPos` (seg_2D7498.c) | the speech library's globals, outside the kept sound `.data` range | sound | kept range A |
| `cRider::CollideIntersectInfo`: spline / face / segment / T / u / v | host stack words: `intersect_instanceIntersect`'s `ii[64]` (worldsphtree.cpp), copied by `objectIntersect` / `checkObjectCollisions` (seg_1218.cpp). Also a cross-machine difference (DETERMINISM.md) | simulation-held, not hashed | `#ifdef HOST` memset of `ii` (PS2 byte-identical) |
| The anim channel cache and its LRU, `SkelMatrices` / `SkelPoses` / `BoneQuaternion` / `MorphChannels`, the riders' FX parts (`cRiderHandler`: `cDynamicSprayFX` at 0xB40 ...), the emitters, `AnimObject`, the replay `Frame Block`s, `SnowFall` / `SnowBox`, `BoaderShadow`, the HUD | state the render advances (animation evaluated for drawing, LOD caches, particle spawns at draw time) that the next update reads or continues | presentation shared by update and render | the render re-run |
| `cCamera::bStreamIsReady` (camera.h 0xB4) | `cCamera::updateStreamFocus` (camera.cpp) sets it from the live streamer's focus distance, both in `cGame::update` and in `cGame::render`; the render's `cStreamPause::StreamFocusRender` reads it. A re-simulated render saw the live streamer and returned early, and its `setFocus` moved the live foci back | streaming (live) | hook `stream_focus`: a re-simulated frame keeps the foci and repeats its first run's readiness |

Keeping every word the render writes live (put back after the rollback) still left 54 of 105 pictures different:
the update reads them as well. Putting back the whole pre-rollback set after every rollback left 1 (frame 3800).
Every remaining difference was in the set's own presentation state, not in host state.

### 10.2 The general fix: a re-simulated frame runs its render

After each re-simulated frame's update, its render runs too, when the first run rendered after that update. The
counter for this is `cNullGraphicsMan::renderCount`, a count of `IsRenderReady`, the first call of every module's
render; it is recorded per frame. The game's render code runs in full, so its state advances as in the first run.
`cNullGraphicsMan::setDiscard(1)` drops the frame:

- `cPCGraphicsMan::DrawFrame` sorts the list and queues the shadows and passes, so the frame's queues end as they
  would. Then it resets the list. It skips the overlay classes, the trace, the frame dumps, the 3D statistics' frame,
  `PlatPerfGameFrame`, the back end (no draw, upload or present; the pacer sees nothing) and the caches' `EndFrame`.
  It empties the frame arena without turning it (`GfxFrameArenaDiscard`), so the pacer's kept ticks stay valid.
- `cNullGraphicsMan::DrawFrame` advances the frame counter, which the rollback sets per frame as before. It skips
  `GfxPaceSetGameplay` and the dev console.
- The render's sound calls (`cSSXAudio::Update` and the world triggers' calls) go through the seam's replay. A
  first-run frame's sound record now runs from its update's entry to the main wait (`MainWaits`) or to the next
  entry.
- `cAppMan::FracTick` is recorded per frame and set for the re-simulated frame. The garbage cans rotate in the render.
  The old manual rotation stays as a fallback.

`SSX3_ROLLBACK_RENDER=0` turns it off: the part 2 behaviour, with the sound record ending at `update_end`.


### 10.3 Results (the classic route as in §7; pictures every 50 frames, 105 of them)

| Check | Linux (sw back end) | Windows (hidden D3D11) |
|---|---|---|
| Sync test, lockstep, K=1 / 8 / 30 | 0 failures each | 0 failures each |
| Sync test, real time, K=1 / 8 / 30 | 0 failures each | 0 failures each |
| Drawn pictures, K=8 against no rollback | 1 of 105 (frame 3800; part 2: 57) | 8 of 105 (part 2: 57); all 105 draw lists identical but for addresses |
| `SSX3_SYNCTEST_WRONG=2` (N0F's misprediction stand-in, K=8) | 0 failures; 1,057 wrong rollbacks, 237 predicted frames corrected | 0 failures |
| The classic gate, the determinism audit, elf_check | identical / 0 findings / byte-identical | |

**Frame 3800.** `SSX3_PRES_POOL=1` alone (no rollback) gives the same frame-3800 difference against plain on both
hosts (Linux 7,057 pixels, at most 5 levels; Windows 39,342, at most 3). The frame's draw list is identical except
for the addresses of view 1's 16 character parts. Those addresses follow the heap layout, which the pool changes, and
the software back end's output depends on them by a few levels. That is a host renderer property (address-keyed
caches or ties), not game state. Not fixed.

**Windows' other 7 pictures (open).** At K=8 on D3D11, frames 2300-2400, 2950-3050 and 5200 also differ: most of the
screen by 3-21 levels, and frame 3050 by up to 89. Their draw lists match no rollback except for the same
character-part addresses, and the pool-only run, with the same address differences, draws them identically. So the
cause is D3D11 back-end state that differs, not game state. The likely suspect is something keyed by the frame arena
or the caches, which the dropped frames fill (§10.2) and the software back end never reads. Next step: K=8 with
`SSX3_ROLLBACK_RENDER=0` on Windows, then the D3D11 caches against `GfxFrameArenaDiscard`.

**Wrong predictions (open, not from this round).** With `SSX3_SYNCTEST_WRONG=2` a tree that a wrongly predicted rider
knocked over stays down after the correction. Frames 3050 and 3100 show the same 13 mesh records (one world object,
rid 0x3B08) fallen, where the run without rollback has the tree standing. The same happens with
`SSX3_ROLLBACK_RENDER=0`, so the render re-run did not cause it. The object's state sits outside the set or in a kept
range: streamed world data or the world triggers. Not yet located. The wrongly predicted frame itself (2900) differs,
as expected.

### 10.4 Costs

The point copy now runs on a worker thread while main waits for its next tick (`SSX3_ROLLBACK_ASYNC`, default on in copy
mode). It is started by the kernel's main-wait hook (host/plat/eekernel.c `HostSetMainWaitHook`) and finished at the
next entry, which puts in what the main loop wrote after the wait: the two pads, `cAppMan`, and the execution manager's
`mIsWaiting`. `SSX3_ROLLBACK_ASYNC_CHECK=1` compares each worker copy with the set at the entry. Over a K=1 run it found
29 differing words, all written by the file thread: 20 in `gFileDevice`'s control block (its running operation, `exec`)
and 9 in the file device's memory (the `File Sys` block, `FILESYS_initadr`). Both are file-layer state that a restore
must not revert under a running operation. So the kept file range now starts at `gFileDevice` instead of
`pFileDeviceMem`, and `File Sys` joins the pooled sound / file I/O blocks (host/plat/rollset.c). The check then finds 0
words over the same run.

Real time, uncapped (`SSX3_FPS=uncapped`), picture intervals of race frames (`SSX3_PERF_TIMES`), each run alone:

| | Linux fps | Linux p99 | Windows fps | Windows p99 |
|---|---|---|---|---|
| No rollback (two runs) | 3,509 / 3,443 | 3.15 / 3.27 ms | 230.6 / 230.2 | 8.83 / 8.82 ms |
| `SSX3_ROLLBACK=1`, copy on the worker | 3,432 (0.99x) | 3.31 ms (+0.10) | 225.1 (0.98x) | 9.29 ms (+0.47) |
| `SSX3_ROLLBACK=1`, copy on main (`SSX3_ROLLBACK_ASYNC=0`) | 3,138 (0.90x) | 4.43 ms (+1.22) | 222.8 (0.97x) | 9.74 ms (+0.91) |

The worker copies 17.6 MB in 1.08 ms (Linux) and 0.83 ms (Windows), and main pays about 0.01 ms a point. This meets
DESIGN §4.2's target (p99 within +1 ms, at least 0.90x).

The render re-run multiplies by the rollback depth. Linux, lockstep, K=8, run alone: a re-simulated tick costs 1.21 ms
without the render (`SSX3_ROLLBACK_RENDER=0`) and 2.79 ms with it. The render takes 1.48 ms of that (Windows: 1.42 ms),
and the point copy is included in both. So a rollback of 8 ticks takes 10.3 or 22.3 ms. The sync test at K=8 in real
time (a rollback of 8 frames every frame, far beyond online's case) runs at 36.6 fps on Linux and 23.4 on Windows. A
cheaper discard mode could skip the host's draw records, skinning and lit colours entirely; the game-side render code
itself is the part that must run.

## 11. Part 4 (round N0A4): the re-simulated tick's cost, the lens flares' depth answers

Fork base 1b55564c (N1D). Patches: `n0a4_fork.patch` (pc/net/rollback.{h,cpp}, host/plat/rollset.c, arena.h,
cdvd.c, host/gfx gfxdraw / fullscreen / pcgraphicsman / shadows), `n0a4_workspace.patch` (this file, DESIGN.md
§4.2). The measurements of §11.1-11.5 ran on 151433d7 + the patch; after the rebase on N1D (and the out-of-ring
answers and the catch-up) the sync test at K = 8 on both hosts, `SSX3_SYNCTEST_WRONG=2`, the K = 8 pictures (Linux:
1 of 105, frame 3800), the gates and the online race were run again with the same results.

### 11.1 Where a re-simulated tick's time went

Each rollback's parts are timed now (the cost lines' "per re-simulated frame" and "per rollback"). Lockstep, the sync
test at K = 8 (a rollback of 8 frames at every frame), -O0, run alone, ms:

| | Update (of it the state hash) | Render (dropped) | Point | Seam | Restore + kept ranges, per rollback | 8-frame rollback |
|---|---|---|---|---|---|---|
| Linux, part 3 | 0.289 (0.011) | 1.538 | 1.079 | 0.000 | 1.046 + 0.018 | 24.3 |
| Windows, part 3 | 0.205 (0.010) | 1.383 | 0.634 | 0.000 | 0.720 + 0.010 | 18.5 |
| Linux, part 4 | 0.190 (0.010) | 0.217 | 0.175 | 0.000 | 0.183 + 0.012 | 4.85 |
| Windows, part 4 | 0.200 (0.011) | 0.241 | 0.113 | 0.000 | 0.190 + 0.011 | 4.64 |

A sampling profile of the part 3 build (Linux, SIGPROF over the K = 8 run): 31% of all samples were the point copies'
`memcpy` in the re-simulation and 3% the restore's; 26% the host's character drawing (`cPCGraphicsMan::DrawCharModel`:
CPU skinning, and the irradiance lighting `Quadratic` alone 15%), 10% the board trails (`trailRibbon`, `addStrip`), 5%
each the character shadows and the world models' records, 2% the terrain records. The game's own render code
(frustum culling, animation, particles) was a small part, and the update was 0.2-0.3 ms.

### 11.2 Cut 1: the set's static part (write-protected until its first write)

Of the arena's 3,944 pages in the set (Snow Jam), 737 (2.9 MB) are written during the whole 3,000-tick race; the
rest (models, world data, tables loaded before the countdown) never are. So the set is split at run time:

- At the race's first point (`Activate`) the point is a whole copy; then `PlatSetProtectBegin` (host/plat/rollset.c)
  makes the arena range read-only on every view (Linux: `mprotect` of the base view and the two EE mirrors; Windows:
  `VirtualProtect` of the image's `.arena` pages, whose mirrors hwmap.c emulates on the real page).
  Round NOFAULT measured the ways without a fault (port/WIN32.md, "Hardware registers"): none is cheap enough yet.
- A page's first write faults once (Linux SIGSEGV with `SEGV_ACCERR`; Windows a first-chance access violation, a
  vectored handler first in the chain). The handler keeps the page's contents ("its image"), makes it writable on every
  view, sets its bit and logs it, under a spin lock (other signals blocked on Linux), and the write runs again. The
  page stays writable for the rest of the race: one fault a page, not one a tick (NP3's per-tick write protection cost
  1.5 ms a tick). About 740 faults per race, most in the first frames.
- A point copies the other ranges whole and the arena's written pages only (`PlatSetCopyDynamic`, which also lists
  the pages it copied); the worker copy (part 3) does the same. Pages first written after the worker started are
  copied at the entry (`AsyncFinish`, from the log), so a point is exact whichever thread wrote first.
- A restore puts back the written pages only: from the point when it copied the page, else from the page's image (a
  page the point did not copy had not been written then, so its image is its contents at the point). Pages never
  written are untouched: they are what they were at every point.
- A system call that writes game memory meets a read-only page as an error, not a fault (Linux `EFAULT`, Windows
  `ERROR_NOACCESS`). The one such writer during a race is the disc read (`sceCdRead`, host/plat/cdvd.c), which now
  converts its destination's pages first (`PlatSetWillWrite`). The other host reads (the memory card's files in
  savefs.c, the audio and texture-pack loaders, the race descriptor) read into host-heap buffers and copy from there,
  and the online transport receives into host buffers. A future system call that writes game memory during a race
  must call `PlatSetWillWrite` first.
- The check: `SSX3_ROLLBACK_SPLIT_CHECK=N` (default 16) rehashes N read-only pages a frame, round robin, against
  their hashes at the first point (0.013 ms a frame); with the sync test every read-only page is checked again at the
  race's end. A difference ("STATIC PAGE CHANGED", fatal with `SSX3_SYNCTEST_FATAL`) would be a write the protection
  missed. None in any run. `SSX3_ROLLBACK_SPLIT=0` copies the whole set (part 3).
- With rollback off nothing is protected and no handler is installed (it is installed at the first race's first point
  with rollback on); `PlatSetWillWrite` returns at once. The classic gate is identical.

Points: 1.08 → 0.18 ms (Linux, on main) and 0.63 → 0.11 ms (Windows); the worker's copy 1.04 → 0.22 ms (Linux) and
0.79 → 0.19 ms (Windows); a restore 1.05 → 0.18 ms. The update got cheaper too (0.29 → 0.19 ms on Linux): the
copies no longer push its data out of the caches.

Checks of the protection itself (scratch tests of rollset.c alone, both hosts, plus the game):
- four threads writing the same 256 protected pages at once: each page converted once, no write lost, the images
  right;
- `read()` / `ReadFile` into a protected page fails without `PlatSetWillWrite` (EFAULT / error 998) and works with it;
- a null write and a write to a read-only page outside the range reach the previous handler (Linux: hwmap.c's chain,
  then the default action; Windows: the next vectored handler). In the game, `SSX3_ROLLBACK=1` with a deliberate null
  write at a race frame: Linux dies with SIGSEGV and a core dump as without rollback; Windows writes wincrash.c's
  minidump and its `[crash]` report;
- the sync test's runs (§11.5), with the sound, file and CDVD threads writing, and the worker copy's check
  (`SSX3_ROLLBACK_ASYNC_CHECK=1`: 0 words).

**Debuggers.** Under rollback (`SSX3_ROLLBACK`, `SSX3_SYNCTEST` or an online race) the first write to each arena page
in a race raises an access violation (Windows, first chance) or SIGSEGV (Linux) that the handler resolves; this is
expected. Have the debugger pass them on: gdb `handle SIGSEGV nostop noprint pass`; lldb on Linux `process handle
SIGSEGV -s false -n false -p true`; WinDbg `sxd av` (break on second chance only); in Visual Studio, untick
0xC0000005 Access violation under Exception Settings, Win32 Exceptions, if it is ticked. A real fault is not resolved
by the handler, so it still stops there (Windows: second chance) and reaches the crash handlers.

### 11.3 Cut 2: lean dropped frames

A re-simulated frame's render (part 3) must run the game's render code, which advances presentation state the next
update reads, but its picture is dropped. `GfxSetLean(1)` (host/gfx/gfxdraw.h) around it makes the host's draw leaves
build no geometry while keeping their draw-state edits: `DrawCharModel` and `DrawCharShadowModel` (the CPU skinning
and lighting), the world models' `RenderModel`, the terrain's `PatchHook`, and everything `GfxEffectsEnabled` gates
(trails, wakes, particles, sparkles, lines, grid meshes, snow). `cNullGraphicsMan::ResolveCharModel` (game-visible
results) is not touched. `SSX3_ROLLBACK_LEAN=0` builds the records as part 3 did. Render: 1.54 → 0.22 ms (Linux),
1.38 → 0.24 ms (Windows). The pictures are unchanged by it (§11.5).

### 11.4 The D3D11 pictures: the lens flares' depth answers

Part 3's 7 extra Windows pictures (frames 2300-2400, 2950-3050, 5200) were the lens flares and light glows: a diff of
frame 3050 is the sun's starburst and halo, brighter or dimmer over most of the screen. A halo's visibility comes
from the back end's depth read of an earlier drawn frame (`cGfxBackend::ZSampleResult`, through
`cPCGraphicsMan::zSample` and `cLensFxMan_SampleLens`), and the flares integrate it over frames in game state. A
re-simulated frame's render asked the back end and got its newest answer, which belongs to a later frame than the one
its first run read. On the software back end the answers happened to be steady; on D3D11 they were not.

Fix (host/gfx/fullscreen.cpp `cPCGraphicsMan::zAnswer`): a drawn frame records each answer it reads by (frame
counter, halo), in a host-heap table of 32,768 entries; a dropped frame (the rollback replays its frame counter) reads
its first run's answer, and the back end's only when there is none. Windows K = 8 against no rollback: 1 picture of
105 differs (frame 3800, the pool's heap layout as in part 3; part 3: 8).

### 11.5 Results (the route of §7)

| Check | Linux (sw back end) | Windows (hidden D3D11) |
|---|---|---|
| Sync test, lockstep, K = 1 / 8 / 30 | 0 failures each | K = 8 / 30: 0 failures each |
| Sync test, real time, K = 30 | 0 failures | 0 failures |
| `SSX3_SYNCTEST_WRONG=2`, K = 8 | 0 failures | 0 failures |
| Drawn pictures, K = 8 against no rollback | 1 of 105 (frame 3800; part 3: 1) | 1 of 105 (frame 3800; part 3: 8) |
| The worker copy's check (K = 1) | 0 words | |
| `SSX3_ROLLBACK_SPLIT=0 SSX3_ROLLBACK_LEAN=0` (part 3's machinery), K = 8 | 0 failures | |
| The static part's check | 0 pages changed | 0 pages changed |
| The classic gate; trap / cc / override / odr checks; the determinism audit | identical; 0 / 0 fatal / 0 / 0 new; 0 findings (both binaries) | |

An 8-frame rollback in the last runs (lockstep, frames dumped every 50): restore 0.16 ms + re-simulation 4.43 ms =
4.59 ms on Linux (0.55 ms a re-simulated tick), 0.16 + 3.60 = 3.75 ms on Windows (0.45 ms a tick); the breakdown
runs of §11.1 gave 4.85 and 4.64 ms (run-to-run spread). At K = 30: 16.4 ms (Linux) and 13.5 ms (Windows) a rollback.

Real time, uncapped (`SSX3_LOCKSTEP=0 SSX3_FPS=uncapped`), the race's pictures (frame 2200 on, `SSX3_PERF_TIMES`),
each run alone. The sync test rolls back K frames at **every** frame, far more than online's misprediction-only
rollbacks; part 3's K = 8 ran at 36.6 (Linux) and 23.4 (Windows) game frames a second, below the 60 ticks a second.

| Run | Linux pictures/s | Linux p99 | Windows pictures/s | Windows p99 |
|---|---|---|---|---|
| No rollback (two runs) | 3,628 / 3,497 | 2.91 / 3.34 ms | 225.0 / 224.9 | 8.30 / 7.71 ms |
| `SSX3_ROLLBACK=1` (points only) | 3,453 (0.97x) | 3.50 ms | 226.8 (1.0x) | 7.79 ms |
| K = 1 | 3,394 (0.95x) | 3.85 ms | 203.0 (0.90x) | 9.74 ms |
| K = 4 | 2,801 (0.79x) | 6.23 ms | 171.2 (0.76x) | 12.47 ms |
| K = 8 | 2,199 (0.62x) | 8.74 ms | 148.8 (0.66x) | 14.99 ms |

Every run held the 60 ticks a second and ended on the reference race. The p99 falls on the pictures that run a tick,
so it is the tick plus its rollback: about +0.6 ms per frame of depth. Online, a rollback happens only on a
misprediction, to the first mispredicted frame (DESIGN §4.4: with remote humans' sticks, most ticks), so the K = 4 /
K = 8 rows bound the 50-100 ms round trips' case. Removing the remaining gap needs the render thread (DESIGN §4.2.5:
pictures drawn while main runs the tick) more than a cheaper tick.

Online (SESSION.md's loopback race: a server and 2 clients on Linux at once, `lat=100,jit=10,loss=2`, the whole
3,000-tick race to tick 15,819, on fork 151433d7 + the patch):

| | Hashes | Rollbacks (ticks; depth mean / max) | Rollback cost (restore + re-simulation) | Per re-simulated tick | Update p99 |
|---|---|---|---|---|---|
| c1 | 527 checked, **0 bad** | 104 (1,142; 11.0 / 12) | 0.45 + 9.81 ms (max 20.7) | update 0.27, render 0.27, point 0.35 ms | 1.20 ms |
| c2 | 527, **0 bad** | 12 (132; 11.0 / 11) | | | 1.11 ms |

- N1B's same race (SESSION.md: three races at once) had the rolling-back client's p99 at 3.42 ms (Windows, alone:
  1.75 ms). Rollbacks are 0.7% of the ticks, so the p99 is mostly ordinary ticks; the rollback cost column is the
  measure: about 0.9 ms a re-simulated tick, against 0.55 in the sync test alone, with three processes drawing at
  once and more pages written (930 of 4,257, 3.6 MB: a point copies every page written so far in the race).
- The static check found 0 changed pages in every process; 57-61 pages a point were copied on main (written while
  the worker copied).

**Requests out of the ring (round N0A4, for N1C).** The ring holds the session's depth + 10 points
(`PcRollbackOnline(24)`: 34), and a rollback reaches 32 frames back (a margin of 2). Against the prediction cap of 15
ticks plus a lead of about 2-3 ticks (SESSION.md: 2.00 + 0.8), that leaves about 14 ticks (0.23 s). But the cap is
soft (session.cpp `CliRate`: the client slows down by at most 10% past it), so confirmations missing for longer than
about half a second (a stall, a burst of loss) put the oldest unconfirmed tick out of reach; paused frames also take
points without ticks. Before N0A4 that request was logged at the next frame and dropped, and the client went on from
a wrong prediction (a desync). Now:
- `PcRollbackRequest(aiTick)` returns `kPcRollbackQueued` (0), `kPcRollbackOutOfRing` (-1: nothing is done; the
  session must resynchronise: N1C) or `kPcRollbackInactive` (-2: no online ring is running).
- `PcRollbackRingTicks()` gives the ticks the ring reaches back now (the newest frame's tick less the oldest
  reachable point's), for a session that wants to hold its prediction inside the ring (a hard cap at, say,
  `PcRollbackRingTicks() - 2`) rather than recover.
- The log names the ring's points, its reach and the session's depth, at the race's start and with each refused
  request; the end-of-race line counts the online rollbacks and the refusals.
- With the static split a deeper ring costs little time (a point copies the written pages), but each point's buffer
  is still the whole set's size (17.4 MB online; 34 points = 590 MB of a 32-bit host's address space). A deeper
  ring needs compact points (the written pages only) first.

On fork 1b55564c (N1D) with the patch, the same race: hashes 527 checked and 0 bad on both clients, c1 104
rollbacks (1,151 ticks, mean 11.1, max 13), p99 1.08 / 1.02 ms, and the log's ring line: "the ring holds 34 points:
rollbacks reach 32 frames back (the session's depth 24)", "0 requests out of the ring".

The conditioner does not reach the ring's end (at `lat=350` and `lat=550` the session held the depth at 25-30), so
the refusal was checked with a scratch-only diagnostic build (an online ring in the offline race, requests at AI
tick 600): before the race `PcRollbackRequest` gave -2 (inactive); at tick 600 `PcRollbackRingTicks()` gave 31
(ticks back from the newest simulated tick: 32 frames from the frame that rolls back), a request 40 ticks back gave
-1 with the log line "AI tick 560 not in the ring (the newest frame's tick 600, the oldest reachable 569: 34 points,
32 frames back; the session's depth 24)", and one 5 ticks back gave 0 and was done (5 frames re-simulated).

**A reconnect's fast-forward (round N0A4, for N1C).** A client that catches up runs ticks back to back; each frame
took a point, and its copy (on the worker, but main had no wait to hide it in) was most of a fast-forward tick: N1C
measured about 4 ms a tick, 2.2 ms of it the copy, on the part 3 tree. `PcRollbackCatchUp(untilAiTick)` tells the
ring the target: frames whose AI tick is more than the ring's reach (32 frames online) before it take no point and
are marked as no rollback's target; the points start again on their own 32 ticks before the target, so the ring is
full when the fast-forward ends. `SSX3_ROLLBACK_CATCHUP=T` does the same from the race's first frame (a test).

Measured as a stand-in fast-forward: the lockstep race (ticks back to back, drawn), Linux, two runs each, ms per
race tick over 3,000 ticks:

| | No rollback | `SSX3_ROLLBACK=1`, whole copies (part 3) | `SSX3_ROLLBACK=1`, the static split | + `SSX3_ROLLBACK_CATCHUP=3179` |
|---|---|---|---|---|
| Run 1 / run 2 | 2.88 / 3.08 | 3.47 / 3.89 | 3.02 / 3.13 | 3.07 / 3.24 |
| The worker's copy per point | | 1.28 | 0.23 | (9 points taken) |

- With the split a point adds about 0.1 ms to a fast-forward tick (part 3: 0.6-0.8 ms here, more with three
  processes drawing); skipping the points takes the rest, within the runs' noise (±0.2 ms). So the split alone gives
  most of N1C's gain; the catch-up is still worth calling (it costs nothing, and it keeps the worker idle).
- Correctness: `SSX3_SYNCTEST=8 SSX3_ROLLBACK_CATCHUP=1800` (no points to AI tick 1,783, then the sync test's
  rollbacks): 0 failures over 1,388 rollbacks. The skipped frames do not change the split's rule (a page a point did
  not copy has not been written since its image).

### 11.6 Open

- **The fallen tree** (part 3, `SSX3_SYNCTEST_WRONG=2`, frames 3050 / 3100): not located. Its records' "rid 0x3B08"
  is the mesh's id (`addMeshRecord`: `mesh->mId`), not the instance's `m_RID`: a world instance whose `m_RID` is
  0x3B08 lies in the game heap (inside the set) and draws identically in both runs, so it is not this tree. Next: find
  the instance that draws mesh 0x3B08 at frame 3050 (log `RenderModel`'s instance by its mesh ids), then where its
  pose lives (`tInstanceRecord` in streamed data, a `cMoveNode` / `cPhysicsModifier` / `AnimObject` in the heap, or
  host state), and watch it across the wrong rollback. *Found in part 5 (§12.1): the presentation generator
  `BXrandom`, kept live; it is in the set since §12.2.*
- Below 4.5 ms on both hosts at depth 8 needs about 0.04 ms more per re-simulated frame: options are fewer points in
  the re-simulation (a point every second re-simulated frame; a later rollback re-simulates at most one frame more),
  and -O2 (DESIGN §4.2.6). *Part 5 takes a point every second re-simulated frame (§12.5).*
- The update's 0.19-0.20 ms is now the largest part; it is the game's own code at -O0.

## 12. Part 5 (round N0A5): wrong predictions and world objects; fewer points in a re-simulation

Fork base 423e970d (N1C); the changes are in pc/net/rollback.cpp and host/gfx/pcgraphicsman.cpp (§12.4's light
queries).
The question (§10.3, §11.6): with `SSX3_SYNCTEST_WRONG=2` a tree stayed knocked over after the correction (frames
3050 / 3100) while the state hash stayed equal, so its state was either presentation or outside the hash.

### 12.1 The fallen tree

The instance was found by logging `cPCGraphicsMan::RenderModel`'s calls for model 0x3B08 by position (a scratch-only
diagnostic): it is a pine at (-156094, 12726, -240673), instance record 0x14CADB0 (`m_RID` 0x4CD08), one of many
instances of the 13-mesh model 0x3B08. In **both** runs, the run without rollback and the `WRONG=2` run, the human
rider hits it at frame 3036 and keeps going. `cRider::updateSplit10` runs the instance's collide script
(`cWScriptMan::doOnCollideScript`), which gives the instance a `cMeshAnimNode` (src/object/instanceman.cpp: the tree
shatters into its 13 meshes, each with its own spin and velocity, and `cMeshAnimNode::render` draws them with
`RenderModel` flags 0x420). The node (0x11D3000), the instance record and its flags lie in the game heap, inside the
set, and both runs show the same node at the same frames.

The pieces differ. `cMeshAnimNode::init` draws each mesh's spin axis, angle and velocity from `BXrand`, the
presentation's generator. Parts 1-4 kept `BXrandom` live across a rollback: each re-simulated frame started from its
first run's value, and the value from before the rollback was put back at its end. A predicted frame (the frame that
runs on from a wrong re-simulation, §7) draws from `BXrandom` like any frame: its particles and crowds, and here its
`BXrand` count differs from the correct timeline's. The correction restored the simulation, but `BXrandom` kept the
predicted frame's draws, so every later draw was shifted. The same rotations appear in both runs, assigned to other
meshes, and the pieces flew elsewhere: off screen in one run, across the camera in the other ("a tree left down").
The state hash was right: no simulation code reads the pieces (§12.3).

The same drift explains most of the `WRONG=2` pictures: 54 of 105 differed from the run without rollback (at fork
24afec2e, Linux), most in frames that were not predicted at all (snow spray, particles, the shattered tree).

### 12.2 The fix: `BXrandom` in the set

`BXrandom` (bx/bxrandom.cpp, 24 bytes of the game's `.bss`) is no longer a kept range: a restore takes it back to the
point's value, and the re-simulated frames draw from it as their first runs did. Their updates and, since part 3, their
renders (§10.2) run the same code; the sound seam's replayed calls set it to their recorded value after a call that
drew (§10.1). So a faithful re-simulation ends on the first run's value, and after a correction `BXrandom` is what a
run without the wrong prediction has.

- A check: each re-simulated frame of a faithful re-simulation must start from its first run's `BXrandom`, and the
  re-simulation must end on the next first-run frame's (`BxFrameStart`, `BxRollbackEnd`). A difference is logged
  ("BXrandom diverged") and counted in the cost lines ("starting from another BXrandom than their first runs"); it is
  not a sync-test failure (presentation). Wrong re-simulations are not checked; a correction (online, or the sync
  test's predicted frame) gives the frame's record the corrected value.
- `SSX3_SYNCTEST_BX=live` keeps parts 1-4's handling (for comparisons); `=scramble` (the test that the simulation never
  reads `BXrand`) is unchanged and keeps it live as before.
- With `SSX3_ROLLBACK_RENDER=0` (part 2's behaviour) the re-simulations skip the renders' draws, so `BXrandom` diverges
  there (counted): the render re-run is what makes this work.
- Online, each machine's `BXrandom` was and stays its own (its renders draw from it); the change makes a machine's
  presentation after a correction what it would have been with the right inputs, instead of carrying the predicted
  frames' draws. The cost is that a correction may now change particles spawned in the re-simulated frames (they
  re-spawn from the corrected sequence rather than repeating the first run's draws); §12.4 compares the frames after
  each correction with the run without rollback.

The classic route (§7), K = 8, `SSX3_SYNCTEST_WRONG=2`, against `SSX3_ROLLBACK=1` (the same pool, no rollback):

| | Linux (sw back end) | Windows (hidden D3D11) |
|---|---|---|
| Pictures every 50 frames differing, parts 1-4's `BXrandom` (`SSX3_SYNCTEST_BX=live`) | 54 of 105 | 54 of 105 |
| The same, `BXrandom` in the set | 5 of 105, all predicted frames (2900, 3200, 4100, 4550, 4850) | 5 of 105, the same frames |
| K = 8 without wrong predictions | 0 of 105 | 0 of 105 |
| Re-simulated frames starting from another `BXrandom` (K = 1 / 8 / 30, `SSX3_SYNCTEST_PAUSE=7`, `WRONG=2`, online) | 0 in each | 0 (K = 8, `WRONG=2`) |
| Sync test | 0 failures in each | 0 failures |

A predicted frame is the one frame drawn from a wrong re-simulation's state (with `WRONG=2` every third frame: a
normal rollback, a wrong one, the correction); it differs as expected, and the frame after it is corrected. The
dumped frame N is the frame whose record (at its update's entry) counts N + 1.

### 12.3 World objects riders change

Where the state of everything a rider can change lives (from the code: the allocation names of replay.cpp's node table
and the collide path of `cRider::checkObjectCollisions` / `updateSplit10`; and from the measurements of §12.4). The
state hash (pc/net/statehash) covers the riders, the clock and the generators, no world object: a world object that
differed would show in the hash only once it moved a rider.

| What riders change | Its state | In the set | How a correction undoes it |
|---|---|---|---|
| Objects with a collide script: shattering trees and signs (`cMeshAnimNode`), fences (`cFenceNode`, which pushes its neighbours), flex bridges, animated / teetering objects (`cAnimObjectNode`, `cAnimDeltaNode`, `cAnimComboNode`, `cAnimTeeterNode`), floating objects, removed / faded / hidden / restored objects (`cDeadNode`, `cDeadFadeNode`, `cHideNode`, `cRestoreNode`), counters, boosts, flags, conveyors, particle objects, moving objects (`cMoveNode` and its modifiers), rails that move (`cRailManNode`, `cFloatRailNode`, `cSpringRailNode`) | the node (`cMemMan_alloc`, its name: "MeshAnim", "Fence", ...) and the instance record's `m_iFlags`, `m_pActiveNode`, transform and space-hash links (the world's section data) | yes: the game heap | the restore; the node's random parts (`cMeshAnimNode::init`'s spin and velocity) come from `BXrandom`, in the set since §12.2 |
| The world scripts those hits run (`cWScriptMan`: collide, expire, frame-update scripts; the Luno VM's processes, tasks and tables) | `cWScriptMan`, the VM's allocations | yes: heap and the game's `.bss` | the restore |
| Collectibles, multipliers, mission events | the rider's `cRiderMetrix` (events from the scripts) | yes: heap | the restore |
| Avalanches (event triggered) | `cAvalanche`, its `tAvalanche` and animation nodes | yes: heap (not met on these routes, COVERAGE.md §3) | the restore |
| Camera triggers | `gCamTriggerMan` | yes: `.bss` | the restore |
| Particles and effects of hits (snow puffs, debris, sparkles) | the emitters in the heap, their draws from `BXrandom` | yes (`BXrandom` since §12.2) | the restore and the re-simulated renders |
| Collision and trigger sounds (`cSSXAudio_CollisionSound`, `cWorldSound`, the world trigger manager) | the sound system | no, by design (§6): the presentation pool and the sound seam | the seam: a call the correction does not repeat is undone (its sound stopped), one it adds runs |
| Light halos' occlusion and the lens flares | `tHaloRecord::m_fOcclude` (noted, kept live: §3), the flares' integration of the back end's depth answers (§11.4) | the halos' occlusion no (kept live); the flares' state yes, but fed by depth answers of drawn frames | not undone: they follow the pictures actually drawn, predicted frames included (§12.4) |
| Real-time lights of lit instances (instance flag 0x4000: signs, lamps) | `cWorldLightMan`'s light cache (`LightCacheArray`, 32 entries, advanced by each `getRealTimeLights` query of a drawn instance) | yes: the game's data | the restore, and the re-simulated renders' queries (in lean frames too since §12.4) |
| Host presentation keyed by objects: the model and character caches, the frame pacer's previous records (fps not native), the depth-answer table, the smoothing offsets | host memory | no | nothing to undo: rebuilt or overwritten by the next drawn frame |

Streamed world data (hull pages, images, light pages: the presentation pool, RESIDENCY.md) holds nothing a rider
changes.

### 12.4 Results

**Every frame after every correction.** A scratch diagnostic hashed each rasterized picture (Linux software back end)
and logged the predicted frames; the `WRONG=2` run is compared frame by frame with `SSX3_ROLLBACK=1`. Every third
frame is a predicted one, so every other frame is one or two frames after a correction. The draw lists (the frame
files' 3D records) were compared where the pictures differed.

| Route (lockstep, K = 8, `WRONG=2`) | Frames compared (predicted) | Predicted frames differing | Other frames differing |
|---|---|---|---|
| Snow Jam, the classic route, every frame, parts 1-4's `BXrandom` | 5,226 (1,057) | 908 | 1,808 |
| The same, `BXrandom` in the set | 5,226 (1,057) | 228 | 2: frames 5110, 5113 (the sun's lens flare, at most 24 of 255) |
| Debug FE Race track 2 (COVERAGE.md §7's route), every second frame, `BXrandom` in the set, before the light queries | 2,614 (529) | 124 | 231, all from frame 4468 on (a lit sign's shading, at most 16) |
| Track 2 to race tick 2,450, every frame, + the lean frames' light queries (below) | 4,677 (873) | 30 | 1: frame 2279 (a light halo, one frame) |
| Debug FE Race track 4, every second frame, + the light queries | 2,613 (528) | 57 | 76: 2278, 2854, 2860 (halos), 3460, and from 4942 on 2-11 pixels a frame differing by at most 5 |

In every differing frame the draw lists were identical: the riders, models, terrain and their matrices came back.
What differed was drawn from state the frames' pictures feed:

- **The lean frames' light queries (a part 4 regression, fixed).** Track 2's sign was a real-time lit instance (flag
  0x4000). `cPCGraphicsMan::RenderModel` asks the game for its lights (`cWorldLightMan::getRealTimeLights`), and that
  call advances the light manager's cache (`LightCacheArray`, an LRU of 32 entries keyed by instance, in the set).
  Part 4's lean dropped frames (§11.3) returned before the query, so after any rollback the cache held other entries
  than in the first run, and later drawn frames lit some instances differently. The lean path now still clips the
  instance and asks for its lights (host/gfx/pcgraphicsman.cpp); it builds no geometry. It is not specific to wrong
  predictions: any rollback over lit instances had it; the classic route's pictures every 50 frames did not show it.
- **Depth-sampled presentation.** The lens flares (Snow Jam 5110 / 5113) and the halos' occlusion (track 2's 2279)
  integrate the back end's depth answers of drawn frames (§3, §11.4). A drawn predicted frame gives its own answers,
  and a corrected frame's dropped render replays them, so these effects differ for a few frames after it, then
  converge. They follow what the screen showed; undoing them would need the corrected frame's depth (§12.6). A scratch
  diagnostic hashed the noted halo state (`PlatPresNote`) each frame: it differs only next to the frames listed as
  halos above (track 2: 2278; track 4: 2277-2278, 2573, 2853-2860; 2573 changed no picture) and nowhere else.
- **Not explained**: track 4 from frame 4942 on (2-11 pixels a frame, a difference of at most 5 of 255, the draw
  lists and the halo state identical) and its frame 3460. Too small to see; noted as open (§12.6).

**The whole set across corrections.** `SSX3_SYNCTEST_DIFF` now leaves the wrong re-simulations out and takes a
correction's state as the frame's reference; every re-simulated update is then compared word by word with its first
run's. `WRONG=2` (1,057 wrong rollbacks and their corrections): 5 words differ, in frames 1-7 of the race only (values
0x805 / 0x806, render-written), the same 5 words as K = 8 without wrong predictions. So after each correction every
word of the set (world objects, nodes, scripts, effects, `BXrandom`) equals the run that predicted right.

**Online** (SESSION.md's loopback race, `lat=100,jit=10,loss=2`, a server and two clients on Linux, the whole race):
hashes 527 checked and 0 bad on both clients; c1 104 rollbacks (940 ticks, mean 9.0, max 10), c2 12; 0 re-simulated
frames starting from another `BXrandom`; 312 points not taken, 0 rollbacks moved a frame back.

### 12.5 Fewer points in a re-simulation

§11.6's option. A re-simulation takes the points of its first two frames after the target (the likeliest next targets:
confirmations move on by a tick or two a frame, and the sync test's next rollback starts one frame later), then of
every second frame, and of its last frame (the live frame goes on from it). A point it skips is marked stale (its
ring slot holds an older timeline's state); a rollback whose target is stale starts one frame earlier (`TargetPoint`:
no re-simulation skips two points in a row with N = 2), and the ring's reach (`PcRollbackRingTicks`, the out-of-ring
answer) counts the oldest point only when it is not stale. `SSX3_ROLLBACK_RESIM_POINTS=N` sets the step (default 2;
1 takes every point; copy mode only, the journal modes take every point). At depth 8 a rollback takes 5 points
instead of 8.

Lockstep, the sync test at K = 8 (a rollback of 8 frames at every frame), -O0, ms per rollback (restore +
re-simulation), each run alone, interleaved:

| | Every point (`=1`) | Every second (`=2`, the default) | Points per re-simulated frame |
|---|---|---|---|
| Linux | 5.31, 5.33, 5.14, 5.00 | 4.63, 4.63, 4.33, 4.41, 4.32 (median 4.41) | 0.183-0.194 → 0.108-0.122 ms |
| Windows | 4.25, 4.16 | 3.95, 3.94 | 0.081-0.091 → 0.056-0.059 ms |

- About 0.7 ms (Linux) and 0.25 ms (Windows) less per 8-frame rollback; per re-simulated frame the update (0.19-0.21
  ms) and the lean render (0.22-0.23 ms, now with its light queries) are the rest. Linux is under 4.5 ms in three of
  five runs; the runs vary by ±0.15 ms (part 4's every-point breakdown gave 4.85 ms; the same parts measured 4-10%
  slower here). `SSX3_ROLLBACK_RESIM_POINTS=4` (points at 1, 2, 4 and the last) gave 4.17 ms on Linux in one run.
- Stale targets: 0 rollbacks moved a frame back in the sync test at K = 1 / 8 / 30, with `SSX3_SYNCTEST_PAUSE=7`
  (paused frames break the frame-tick alignment) and with `WRONG=2`, and in the online race (312 points not taken).
  A first version that took every second point from the target's own frame on moved 1,584 of `WRONG=2`'s 3,171
  rollbacks and 2,638 of the pause run's a frame back; taking the first two points removed that.

### 12.6 Open

- **World objects are not in the state hash.** The rollback set covers them (§12.3) and the whole-set comparison shows
  corrections restore them, but pc/net/statehash hashes riders only: two machines whose world objects differed (a tree
  shattered on one) would only see it once a rider's state moved. A world group would hash each instance's active
  node kind and the simulation bits of `m_iFlags`; which flag bits the render writes (the 0x200 bit toggles every 20
  frames on the hit tree) must be found first, and a node's kind must not be its vtable address (a Linux server and
  Windows clients differ).
- **Depth-sampled presentation follows the drawn pictures** (§12.4): the lens flares and halos integrate depth answers
  of drawn frames, so a drawn predicted frame leaves a small, decaying difference against a run without it. Undoing it
  would need the corrected frame's depth, which only drawing it gives; online it is the picture the player saw.
- Particles spawned in re-simulated frames now re-spawn from the corrected `BXrandom` sequence rather than repeating
  their first runs' draws (§12.2); online play-tests should watch for visible jumps of particles at corrections.
- A few pixels stay different on track 4 after frame 4942 (§12.4: at most 5 of 255, draw lists and halo state equal).
  A candidate is another render-time cache that the lean frames skip (as the light cache was): the lean path returns
  early from more `cPCGraphicsMan` calls than `RenderModel`.
- The wrong re-simulations hold the pads of the frame before; on these routes no object was hit in a wrong timeline
  only, so an undone hit (an object knocked over, then standing again a frame later) has not been seen. The whole-set
  comparison shows the state would be undone; how it looks (a re-spawned shatter, a sound stopped) is for the
  online play-tests.
- Avalanches and Conquer the Mountain's events were not met on these routes (COVERAGE.md §3).
- The other lever for the re-simulated frame's cost is -O2 (DESIGN §4.2.6): the update (0.19-0.21 ms) and the lean
  render (0.22-0.23 ms) are now most of it.

## 13. The results gate's release tick (round N3A)

**The finding (round T4A, docs/tracks/COMPILER.md §9).** The gate (COVERAGE.md "The results gate") released a pending
`kGFSM_Finishline` once the confirmed tick reached the finish tick. In the sync test the confirmed tick is a stand-in
(the newest AI tick - K), so a first run held the transition about K frames; the rollback that followed re-simulated
those frames with a newer confirmed tick and released it at once ("game state 4 -> 5 ... re-simulated; not in its
first run"). State 5's update and render draw `BXrandom` (outside the hash), so the re-simulated frames drew it where
their first runs had not: "BXrandom diverged" 7 times on retail Snow Jam and on Garibaldi with K=8; 0 hash failures.
Online the same rule released at a tick that depended on when inputs arrived, so each client's re-simulations could
enter the results at another frame than its first run.

**The fix (pc/net/rollback.cpp `GateBegin`).** The release tick depends on simulation state only: the transition is
released in the update entered at AI tick `finishTick + kGateDelay` (32), in a first run and in every re-simulation
alike, on every client (the finish tick is kept in each frame record, so a restore puts it back). The prediction cap
makes the finish tick confirmed long before: a client never simulates more than its cap past its confirmed tick
(15 fixed, adaptive up to 30: session.h), so at `finishTick + 32` the confirmed tick is at least `finishTick + 2`
(`+ 17` at 15; the sync test's stand-in: `+ 32 - K`). Should it still be unconfirmed then, the state is held on and
the frame counted under its own name (`gateLate`, "first-run frames unconfirmed at the release tick" in the exit
line). The results appear 32 frames (0.53 s) after the finish instead of about 8.

| Run (Linux, lockstep, K = 8; the autopilot race of COMPILER.md §8) | "BXrandom diverged" | Transitions | Sync test | gateLate |
|---|---|---|---|---|
| Retail Snow Jam, before (-O0) | 7 | 4 -> 5 in 7 re-simulated frames | 0 failures | (none) |
| Retail Snow Jam, after (-O0; -O2) | 0; 0 | one, in the first run at AI tick 11,338 (finish 11,306) | 0 failures over 11,330 rollbacks | 0 |
| Garibaldi (TRK_GARI_R through 22), before (-O0) | 7 | 4 -> 5 in re-simulated frames | 0 failures | (none) |
| Garibaldi, after (-O0; -O2) | 0; 0 | one, in the first run (finish 15,177) | 0 failures over 15,201 rollbacks | 0 |
| Online sessions (SESSION.md §11: 2 and 6 humans, the conditioner) | | | 0 bad hashes | 0 on every client |

-O2 exit line: "results gate: 32 first-run frames held, released in 1 first-run / 0 re-simulated frames (0 first-run
frames unconfirmed at the release tick)".

### 13.1 Addendum (round N3C): the server and spectators gate too

The gate ran only where the ring ran: on the players' clients. A dedicated server and a spectator never turn the ring
on (`PcRollbackOnline` is a player's call), so `PcHook_update_begin` returned at once and they entered the results
in the update after the finish was asked (finish + 1), 31 ticks before the clients. Every online race did this
(N3B's uncut S-a: the server's race over after race tick 17,713, the clients' after 17,745). Before N3A it was 1-3
ticks (the clients' release then waited for confirmation: fork fdcbad88 with the same cut, the server's race over at
18,338, the clients' at 18,339). The simulation saw it only when the results' first frames changed a hashed field
inside the gap: after N3B's 3 s cut, `PissedOffType` of riders 1, 4 and 5 (SESSION.md §12.1).

**The fix (`PcRollbackGateOnly`, rollback.h).** The server (pc/net/netgame.cpp, after the session opens) and a
spectator (instead of `PcRollbackOnline`) turn on the gate without a ring: at each frame's entry, in a race
(`Eligible`), the frame's AI tick counts as confirmed (a server's inputs are final; a spectator simulates only the
server's frames), the finish tick is taken at `tick_end` as on a client, and `GateBegin` / `GateEnd` hold and release
`kGFSM_Finishline` by the same rule: in the update entered at AI tick finish + 32. The finish tick is forgotten outside
a race and when the AI tick goes back (a reload). Nothing happens when a ring runs already (`SSX3_ROLLBACK`,
`SSX3_SYNCTEST`); `SSX3_ROLLBACK_GATE=0` turns it off (the test of §12.1). The server logs the release and the
transitions (`results gate (no ring): released at AI tick 17964 ...`, `game state 4 -> 5 (no ring; AI tick 17965
...)`). The rule above is unchanged for the clients, and the sync test (K = 8, `SSX3_SYNCTEST_WRONG=2`, retail Snow
Jam, Linux -O2) still passes: 0 failures over 11,330 rollbacks, no "BXrandom diverged", the release in the first run
(AI tick 11,339; finish 11,306).

COVERAGE.md "The results gate" measured that entering the results later changes no simulation group, and so a
per-client hold looked safe. That holds only while every human is still faster than the results' speed threshold
(SESSION.md §12.1): the results are simulation, and every process must enter them at the same tick.

## 14. Lean points and a large-address-aware exe (round N3D, 2026-12-05)

**The finding (PLAYTEST.md (private notes) §9).** A rendered 32-bit Windows client ran out of memory online: copy mode kept
`max(24, K) + 10` = 34 full copies of the 22.7 MB set (~770 MB), and the exe was not large-address-aware (2 GB of
address space, shared with the D3D11 driver, the textures and the game's fixed windows). The launcher's stop-gap was
an 18-frame ring and a 15-tick cap (SSX3_NET_RING / SSX3_NET_CAP); it is gone again.

**Lean points (pc/net/rollback.cpp, host/plat/rollset.c).** With the split (§11) the arena is write-protected from the
race's first point, and the first write to each page converts it (its image saved in `s.image`, its index appended to
the conversion log). Only those pages can differ from the image, so a lean point holds the set's other ranges
(~0.75 MB), then the arena's converted pages packed in conversion-log order. `pts[slot]` is how many log entries the
point holds; restoring takes each converted page from the point when its ordinal is below `pts`, else from the image
(a page converted after the point was taken still held its image's contents then). Each point's buffer grows on demand
(realloc, +25% + 64 pages, at most the arena). The worker copy (§10) copies the packed pages too
(`PlatSetCopyStartPages`, `PlatSetCopyPages`); `AsyncFinish` adds the late conversions. `SSX3_ROLLBACK_LEAN_POINTS=0`
keeps full copies. Snow Jam's race converts ~850 of 5,332 arena pages (3.3 MB), so a point is ~4 MB:

| Run | Points | Ring at most | Full copies would be |
|---|---|---|---|
| Sync test, Linux -O0, K = 8, `SSX3_SYNCTEST_WRONG=2`, `SSX3_ROLLBACK_ASYNC_CHECK=1` | 18 | 79.6 MB | 388.3 MB |
| Online client, Windows -O2, rendered (ring 24 + 10) | 34 | 142.8 MB | 737.6 MB |

The async check reports one word a point (0xe36c94 here, 0xde1fe4 in N3C's build: the worker's copy one below the
value at the frame's entry); N3C's build reports the same word with full copies, so it is not from lean points.

**Large-address-aware.** tools/port/host_win32.py links with `-Wl,--large-address-aware`: on 64-bit Windows the 32-bit
client has 4 GB of address space. The game's own memory stays where it was (the arena and .data in the image, the
mirror windows at +0x20000000 / +0x30000000, below 2 GB); only the host's later allocations (heap segments, large
blocks, the points, the driver, thread stacks) can land above 2 GB. `SSX3_ADDR_SOAK=MB` (host/plat/mem.c, a test)
reserves every free region below MB megabytes (default 2048) right after the arena is mapped, so all of that lands
above it.
Pointer-sign checks: the two pointer-to-int casts in host/ (a thread index, an IOP heap offset) carry no host pointer;
the determinism audit is clean; the classic route with `SSX3_ADDR_SOAK=3072` (2,363 MB reserved below 0xC0000000,
Windows -O2, hidden D3D11) is identical to the reference (3,000 race ticks); online pick 3 ran its rendered client
under the same soak (SESSION.md §13).

**Off after the race (`PcRollbackOff`).** An online client turns rollback off when its race is over (pc/net/netgame.cpp
`ClientDone`): the points, the image and the logs are freed ("off: the online race is over (142.8 MB of points freed;
a later race is offline)") and the confirmed tick and finish tick are cleared, so a later offline race is not held by
the results gate.

## 15. The hash-confirmed snapshot chain (round N4, 2026-12-06)

A desync used to reload the race and re-run it from tick 0 (SESSION.md §14.5: 21.8 s of RECONNECTING... at tick
6000, 31.8 s at 10800). Round N4 keeps snapshots of the rollback set and resynchronises from the newest one the
server's hash vouches for (SESSION.md §18 has the session's side and the measurements).

**What a snapshot is.** A copy of the ring's lean point (§14) of the frame entered right after a race tick T whose
state hash matched the server's: the set's other ranges, then the arena pages converted up to then (`pts`), so ~4 MB.
With it go the race's rebuilt pads of tick T (pc/net/race `PcRaceSnapGet`: the next tick's pads build on them, and the
race's 64-tick pad ring no longer holds T when the restore comes), the race tick's numbering (race.cpp's offsets and
the countdown's AI tick reset as then; a first version refused every tick it took for one before that reset, and kept
no snapshot in the loopback races), whether the game flow had reached the finish line (race.cpp's `atFinish`) and the
results gate's finish tick at that entry.

**When.** `PcRollbackSnapKeep(T, aiTick)`, from pc/net/netgame.cpp each time the session's newest matched hash tick
(`hashGood`, set in `CliCheckHashes`) moves on: when the newest snapshot is `SSX3_NET_SNAP_EVERY` seconds older
(default 5), the oldest frame in the ring whose entry AI tick is aiTick + 1 is found (the same frame a rollback to
T + 1 would restore) and its point copied, unless it is stale (§12.5: an older timeline's). A hash is compared only
once its tick is confirmed and no correction before it is pending, so the point is the confirmed state: the server's
hash is the arbiter, and a snapshot taken after a desync's cause is never kept (its hash does not match).
`SSX3_NET_SNAPS` snapshots are kept (default 3, at most 8; 0: none, a desync reloads as before); the oldest is
replaced. A new ring (`Activate`: a new split, so other lean pages) drops them all; `PcRollbackOff` frees them.

**The restore.** `PcRollbackSnapRestore(game, &tick)`, at a frame's entry (the race's frame hook, before
`cGame::update`), with the sound thread idle (`PlatAudioHold`; else at a later frame): a pending worker copy is
waited for and dropped; the kept ranges (§3: both lists, and the noted presentation ranges), the frame's pads and
cAppMan's clocks and the frame counter are saved; the snapshot goes back as a lean point does (`PackedPutFrom`: each
converted page from the snapshot when it held it, else from the image: a page first written after it had its image
then); the kept state is put back; the race's pads, tick and finish flag are the snapshot's (`PcRaceSnapPut`). The
ring forgets every frame (no frame of the abandoned timeline is a rollback's target; the next entry takes the first
point). The frames after it simulate the ticks from T + 1 as first runs, through the session's catch-up (fast, no
points for ticks far behind the server, `PcRollbackCatchUp`), exactly as a reload's fast-forward does from tick 0.
`PcRollbackSnapDrop(T)`: a resynchronisation from a snapshot that desynchronised again before passing the desync it
recovered from drops it (and newer), so the next try takes an older one, or the reload.

**Round N4B (2026-12-06).**
- *The abandoned timeline's sounds.* The sound system is outside the set (§6), so after a restore every sound the
  frames since the snapshot started played on, and the re-run started them again: a looped one would have been
  orphaned, the copy no game object knows, which is how N1J's crash began (§6.1: it decoded the next bank's bytes). The
  seam (pc/net/sndseam.cpp) now keeps a start log: each handle a recorded call started (first runs, and a
  re-simulation's unmatched calls), with its frame, 16,384 entries (128 KB, on the heap at the first start); a
  re-simulation's undone call takes its handle out. `PcSndSeamForget(frame)`, in the restore with the sound thread
  held, stops every logged sound from the snapshot's frame on, as a re-simulation's undo does; `PcSndSeamCovers`
  refuses a snapshot older than the log (the reload instead). The snapshot keeps its ring frame for this.
- *A watcher's snapshots.* A watcher simulates only confirmed ticks, so its hash of tick T is compared at the next
  frame's entry, before that frame (the one after T, the snapshot's point) is in the ring: N4 kept no snapshot once the
  client watched ("no point of AI tick + 1"). `PcRollbackSnapKeep` now answers -1 (not yet) and netgame.cpp asks
  again at the next frame.
- *The finish line.* The ring ends at the frame after the game flow enters Finishline (`Eligible`), so from there no
  snapshot can be restored (`PcRollbackSnapRestore` refuses: "the ring is off") and a desync reloads, as before N4.
  Between the local rider's finish and that frame (the results gate's 32 ticks) the ring runs and a restore from
  before the finish re-runs the finish (SESSION.md §18.3).
- Logged: why a restore is refused; where the ring ends while snapshots are held; the game flow state and the sounds
  stopped at each restore (`back to the snapshot of race tick T (...; game flow state F; N sounds of the frames after
  it stopped)`); the seam's summary counts the restores and their sounds.

**Round N5 (2026-12-06).**
- *Past the finish line no restore is tried.* Once the game flow is at Finishline (the ring ends at the next frame),
  pc/net/race.cpp `PcRaceAtFinishLine` says so and the session marks itself finished (`PcNetClientFinished`): a
  desync from there is reported and not recovered (SESSION.md §20: the client watches on, unchecked, to its own
  race's end), so the refusal above ("the ring is off") no longer leads to a reload. Between the local finish and
  that frame the restore from before the finish stays (§18.3's FL2 / FL3); if it is refused there, the client watches
  on as well (netgame.cpp: its rider has finished).
- *The frame records on the heap.* `sRollback::rec` (kRing = 128 records of 1,728 bytes: 216 KB) is calloc'd by
  `Init` when rollback turns on (the sync test, an online ring), not static: rollback.cpp's static data 259 KB -> 43 KB.
  The records are the ring's own bookkeeping (pc/ data, outside the set's data marks); nothing in the game holds
  their address. The snapshots' pads (8 x 4 KB) stay in `s`.

## 16. A cheaper re-simulated tick (round RX, 2026-12-13)

The user's three client logs of an internet race: the clients roll back on most ticks, each rollback re-simulates 4-11
ticks, and on a tester's PC a re-simulated tick costs 1.0-1.3 ms, over half of it the dropped render and the points.
Round RX cuts the three parts that were not simulation. Code: pc/net/rollback.cpp, pc/net/race.cpp, the hook
`frustum_walk` (src/main/ssxapp.cpp, host/gfx/frustumlists.cpp). No change to pc/net/netgame.cpp or session.cpp.

### 16.1 Where the time went (Linux, -O2, the sync test at K = 8, a sampling profile)

Restore 7 %, update 33 %, render 26 %, point 34 %. The render: `FrustumIntersector`'s constructor 45 % (VU0's box
tests, `Vu0ClipBox`, of the world's cells and instances), `cAI::render` 12.5 %, `renderBuckets` 12 %, the HUD 11 %.
The update: the simulation (`cAI::update` 62 %), the replay's frame room 10 % (`PcHook_replay_frame_room`: the heap's
lock, the EE kernel's `MUTEX_lock` / `MUTEX_unlock`, every tick), the rollback's own state hash 8 %.

### 16.2 Points only where a later rollback can start

A later rollback goes back to the first tick whose confirmed input differs from the prediction. That tick is after the
confirmed frontier, and the frontier is at or after this rollback's target (its tick's input has just been confirmed).
The frames from the restored point to the target (`TargetPoint` may start earlier, over stale points) are before the
frontier: never a target again. So a re-simulation takes (`ResimPoint`):

- the points of the 2 frames after the target (`SSX3_ROLLBACK_RESIM_AHEAD`): confirmations move on by a tick or two a
  frame, so these are the likeliest next targets;
- one point in 4 frames at least (`SSX3_ROLLBACK_RESIM_RUN`): a target between two points goes back 3 frames at most,
  and a stale run at the ring's old end, which `OldestFrame` skips, stays as short (the session's hold reads
  `PcRollbackRingTicks`, the ring's reach);
- the point of the frame entered after a hash check's tick (race tick T, a multiple of `kNetHashEvery`) when a
  snapshot is due (`SnapPointDue`: §15's `PcRollbackSnapKeep` copies exactly that point, unless it is stale).

The heat's snapshot and the fence take the ring's first point (a first run's), and the catch-up (`PcRollbackCatchUp`)
takes none: unchanged. `SSX3_ROLLBACK_RESIM_POINTS=N` gives §12.5's rule back (N = 1: every point). The summary counts
the points taken, those taken for a snapshot, the rollbacks that started before their target and how far back, and
the ring's reach once full (`online: the ring's reach (the session's hold) once full: N ticks at least, M on average`).

### 16.3 The dropped render's walk of the world

Why the render runs at all: §10.2 (the render advances state later frames and the sound seam read; part 2 kept every
word it writes and still had 54 of 105 pictures different). What it does not need is the visibility walk:
`FrustumIntersector` fills the view's lists of cells, instances, patches, fog volumes and light halos, and only the
render reads them (the models, patches, fog and halos it draws). Through the drawn models one thing reaches state that
later frames read: `cGraphicsMan::RenderModel` asks `cWorldLightMan::getRealTimeLights` for a lit instance (flag
0x4000), and the light cache (an LRU of 32 entries keyed by the instance, its 8 overlap nodes, the painter query) keeps
what it computed: §12.4 found that skipping these queries changed later pictures, so the lean render keeps them.

So a re-simulated frame's dropped render skips the walk (`PC_HOOK_HANDLED(frustum_walk)`, after the occlusion views
and VU0's matrices are set as before) and lists only the lit instances the first run's walk found for that view, in
the same order (`PcRollbackFrustumDone`, from `GfxFrustumListsDone`, records up to 32 per frame with their `m_RID`,
`m_iFlags` and `m_pActiveNode`; an entry whose record changed since is left out and counted). The lean render then
asks for the same lights in the same order, and draws nothing else. A view with more lit instances than 32, or one
the first run did not record, is walked. `SSX3_ROLLBACK_WALK=1` walks every view.

Checks (`SSX3_SYNCTEST_DIFF`, the classic route at K = 8, 3,171 rollbacks; lit instances are in view in most of its
frames: 30,700 listed over 25,368 skipped walks, none changed since): the set after each re-simulated update equals
its first run's in every word but one (an arena word, 8 times, all in frame 2024); after whole rollbacks 2 runs
differ (that word once, and 2 words of game data in 12 rollbacks). Without the list (the walk skipped, its lists
empty) the light cache's tick words differed after 35 updates, and its entries, the painter query and the overlap
lists after about 15 % of the rollbacks. The pictures then still matched on the classic route and at location 4
(every 10th frame; there only the intro's frames differed, as they do from run to run): a static instance's entry,
computed again, mostly comes out the same. But §12.4 saw a lit sign's colours change on another route, so the list
keeps the cache as the first run left it. The log line: `re-simulated frames: N views not walked (their lists: the
first run's M lit instances, K changed since ...), W walked (not recorded)`.

### 16.4 The rest of a re-simulated tick

- *The replay's frame room.* `PcHook_replay_frame_room` asked the heap for the replay block's usable size every tick,
  under the heap's lock (the EE kernel's mutex: a tenth of a re-simulated tick's update). Within the size
  `cReplay::init` gave the block there is room without asking. Same simulation (state hashes equal line for line);
  plain runs' pictures differ by 1-6 levels in about 50 frames of 4,600 at location 4 (fewer kernel calls change the
  host threads' interleaving: the intro's frames already differ from run to run this way); the classic check
  compares the simulation and is identical.
- *The rollback's own state hash.* The frame records' hashes are the sync test's (its checks, the wrong predictions'
  counts); online they only feed the hash file's corrected lines (`SSX3_STATE_HASH`). Without either, a tick is not
  hashed here (the session hashes every tick for its own checks, netgame.cpp `TickHash`): counted as `ticks not hashed
  here`.
- Left (measured, not cut): the HUD's 2D in a dropped render (skipping it changes 39 words of the set in every
  rollback); `cAI::render` and `renderBuckets` (presentation state later frames read, §10.2); the host's lean draw
  records (strips, sprites, strings: about 3 %); the session's own per-tick hash; VU0's box test (a SIMD version that
  stays bit-identical would need an include/ change).

### 16.5 Results (this PC, -O2)

The sync test, the classic route at K = 8 (a rollback of 8 frames every frame), the baseline (fork d228f9dc) and RX
run side by side, ms per re-simulated frame:

| | Update (of it the hash) | Render (dropped) | Point | A tick, points included | Restore, per rollback |
|---|---|---|---|---|---|
| Baseline | 0.085 (0.006) | 0.063 | 0.104 | 0.253 | 0.139 |
| RX | 0.073 (0.006) | 0.029 | 0.069 | 0.171 (-32 %) | 0.152 |

The sync test hashes every tick and takes 3 points per rollback here (the frames after its target, one in 4), 5
before. Online (a Linux loopback, the race server and one client, `lat=100,jit=10,loss=2`, the whole race, the
client without `SSX3_STATE_HASH` as a player's is):

| | Update (of it the hash) | Render (dropped) | Point | A tick, points included | Restore, per rollback | A frame, in all |
|---|---|---|---|---|---|---|
| Baseline | 0.137 (0.005) | 0.061 | 0.139 | 0.338 | 0.263 | 0.210 |
| RX | 0.110 (0) | 0.023 | 0.077 | 0.210 (-38 %) | 0.262 | 0.148 (-30 %) |

889 / 901 rollbacks, 8,318 / 8,776 frames re-simulated (9.4 / 9.7 a rollback: 240 rollbacks started before their
target, 1.7 frames back each), 5,363 / 2,873 points taken (32 for a snapshot), 534 hashes checked and 0 bad on both.
With the restore a re-simulated frame costs 0.366 / 0.237 ms (-35 %). The baseline missed 4 snapshots (their point
stale), RX none. The ring's reach once full: 28 ticks at least, 30.7 on average (the ring's 34 points: 32 frames
back). An earlier pair with `SSX3_STATE_HASH=1` on both clients (before the lit list): 0.356 -> 0.206 ms a tick
(-42 %). One point in 6 frames instead of 4 (`SSX3_ROLLBACK_RESIM_RUN=6`): 4 % fewer points but 3 % more frames
re-simulated (2.2 frames back each), the same 0.148 ms a frame, the reach down to 26: 4 stays.

Gates: the sync test at K = 4 and 8, with and without `SSX3_SYNCTEST_WRONG=2`, 0 failures (0 re-simulated frames
starting from another `BXrandom`); a loopback race of 3 clients (2 rolling back: 257 and 280 rollbacks) with 533
hashes checked and 0 bad on each, 0 desyncs; heat_start_check (lat=130), stop_check (race and Free Ride), track_check
on Tricky's Garibaldi (race: 607 hashes, 0 bad), net_selftest; the classic race identical at -O0 and -O2.

## 17. The finish line ends the ring by the game flow (round PQ, 2026-12-14)

**The finding** (MODES_ONLINE.md 25.7). `Eligible` let the game flow run up to `kGFSM_Finishline`, but no finish line
frame was ever a ring frame: `cGFFinishlineState::gainFocus` ends the replay's recording (`cReplay::endReplay`) and
`cReplay::update`, in the same frame, sets `kReplayEnd`, so the next frame's entry ends the ring (the line N4B and HD
describe). The finish line's own update, which queues the podium and starts its script file's asynchronous load,
runs from that next frame on: one frame after the ring's end, and only because of the recorder. With the ring kept
through the finish line (a scratch experiment), a correction from before the queue restored past it: the queue and
the file's read ran twice, and pc/net/race.cpp's finish-line flag (outside the set) ended that client's race 405
ticks early.

**The change.** `Eligible` takes the gate and riding only (`kGFSM_Gate` .. `kGFSM_Riding`); pc/net/netglue.cpp's
`PcNetGlueInputsLive` (the slots' inputs are live exactly where the ring runs) the same. The frame that enters the
finish line (its entry riding, the results gate's release) stays the ring's last, and every frame, tick and hash is as
before. A correction that comes after the ring's end is logged (a line with the correction's AI tick, the ring ended at
the finish line and the podium queue's tick; 8 a race at most) and changes nothing the simulation reads: the result was
agreed at the release (a confirmed finish), and a finished rider's pad is neutral in the simulation (SESSION.md 40.1);
the state hashes check it.

**Results:** MODES_ONLINE.md 25.7's tests (the forced late corrections on a Race, a Jam and a Marathon: 0 restores past
the queue, 0 bad hashes, the race's end tick unchanged); the sync test through the podium (offline, K = 8, a wrong guess
every 2 frames: 0 failures over 11,005 rollbacks, before and after; the same hashes but `rand.bx`).
