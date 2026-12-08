<!-- Published copy of the working note port/FRAMERATE.md (privacy-scrubbed and regenerated): do not edit it here. -->

# Frame rate: the logic tick, and pictures between ticks (round F1, 2026-12-03)

The user asked (2026-12-03): a request to investigate uncapped frame rates and to decouple game logic from the frame rate (rider speed must not depend on fps).

**Short answer.** Every system that changes the game advances one fixed step per tick: 60 steps per game second, with
one tick per vblank (59.94 Hz). Rider speed is therefore tied to the tick, not to the pictures. Leave the tick alone
and decouple the pictures from it: the PC draws as many pictures as it likes, interpolated between the last two ticks
(option A below). The prototype is the settings key `fps` (default `native`, today's behaviour). With a fixed RNG seed,
the same pad script gives the same race at every rider's position, tick for tick, at `native`, `144`, and `uncapped`
(Linux and Windows).

## 1. The native tick

| What | Where | Value |
|---|---|---|
| Tick source | `cPS2ExecutionMan_init` (src/bx/memblockman.cpp) installs `cPS2ExecutionMan_signalTimer` on INTC 3 (vblank end). That signals the timer thread (`runTimerThread`), which calls `cExecutionMan_timerFunction` -> `cAppMan_timerFunction` (src/bx/appman.cpp) | one per vblank: 59.94 Hz (NTSC). The host emulates it: host/plat/eekernel.c `VBLANK_NS` |
| Accumulator | `cAppMan_timerFunction`: `FracTick += GameRate`; one `timerCallback()` per whole tick (`cSSXApp::timerCallback` = `cPadCache_cacheInput`: one pad line into a 30-entry ring), then `ExecutionMan->sync()` wakes the main loop | `GameRate` = 1.0 (`cAppMan::setGameRate` has no caller) |
| Update | `cAppMan_mainLoop`: `while (preUpdate())` (`cSSXApp::preUpdate` takes the next cached pad line) `{ Tick++; ActiveModule->update(); }`, at most `MaxUpdateSteps` = 12, then `flush()` drops the backlog | one update per cached pad line |
| Render | after the updates: `ActiveModule->render()` when updates ran, or when two ran with `mLock30Fps`; else `ExecutionMan->wait()` (WaitSema on the sync semaphore) | one picture per tick; every other tick when locked to 30 |
| 30 fps lock | `cGame::update` (src/main/gameload.cpp): `mLock30Fps = 1` with 2 views (split screen), else `cRenderStateMan_SkyBoxRotation(6) > 0.9` (a painted "heavy area" flag: §7) | the PS2 itself renders at 30 there; the logic stays at 60. The PC lifts it by default (§7, `ps2_30fps_lock`) |
| Time step | `cAppMan::run`: `TimerHz = 60`, `TimerPeriod = 1/60`. Both constants: nothing measures the frame time | game time runs 0.1% slower than wall time (60 game ticks per 1.001 s) |

So the engine is already a fixed-timestep design: a vblank-driven accumulator, render decoupled by design (the 30 fps
lock shows it: two ticks, one picture), and no variable dt anywhere.

## 2. Inventory: what advances per tick

Evidence: `grep` for `0.01666666753590107f` / `0.03333333507180214f` / `TimerHz` / `TimerPeriod` over src/ (about 260
literal sites in 42 files), plus the functions named.

| Subsystem | How it advances | Would a different dt work? |
|---|---|---|
| Rider physics | `cGroundMotion::step`: `dt = mTimeScale * (1/60)` literal; `cWipeoutMotion::stepGroundMotion` gravity -1800 and friction per step; per-tick rules with no dt (40% of the normal velocity removed per tick off powder, "at most 10 per frame" lift-outs, terminal-velocity clamp per step) | No: the literal is in every motion; the per-tick rules would change the feel; collision and landing behaviour depends on the step size |
| Rider timers, boost, uber | `cRider::updateBoost`: `step = mTimeScale / 60`; `updateTimeWarp` slews `mTimeScale` by 1/1200 per call | Partly (the dt-shaped ones) |
| Slow motion | per-rider `mTimeScale` (the time warp), scales the 1/60 literals. No global game-rate use | A per-rider multiplier, not a frame-rate knob |
| AI | src/ai/ai.cpp 42 literals (slewed channels `rate = ... * (1/60)`, `HeldAtExtremeSec += 1/60`), `AITick` counters (taunts every 600 ticks, `AITickOnLoseFocus - 500`) | No |
| Race clock | `cAI::EventTimerTick++` once per AI update (src/seg/seg_14B10.cpp); time = ticks / 60 (`soundsys.cpp`, `rider.cpp` time limits) | No: it counts ticks |
| Camera | src/camera/camera.cpp 26 literals; camera triggers | No |
| Rider animation | anim frames x 1/60 (`rider.cpp` `currObjectFrame * (1/60)`), sequencer per update | No |
| Particles, board FX | `tParticleEmitter::step(1 / TimerHz)` (graphicsman.cpp), board wake / trail / spark clocks `+= 1 / TimerHz`, snowfall `kTimeDiff = 1 / TimerHz`, springs | Yes, the only real dt users, but `TimerHz` is the constant 60 |
| Scripts, NIS, transitions | frame counts x 1/60 (datamanager.cpp), the script engine per update | No |
| UI | HUD anims `+= 1/60` (ovstatehud.cpp), FE states per update | No |
| Audio | the sound driver runs on its own 94 Hz timer (SNDDRV, EE alarms; plat/audio.c), streamed music in real time; the game's mix and duck steps per tick (`ssxAudio.cpp` x 1/60) | Already independent of pictures |
| Streaming | `cStreamMan` ticks per chunk = `TimerHz / rate` | Gameplay-neutral |
| Pad | one pad line per tick (timer thread), edge detection per update | No (input sampled per tick) |
| Online | `cInputSync_preupdate` (gamestate.cpp): per-tick lockstep input samples; the send window = latency / `TimerPeriod` | No: lockstep needs the same tick on every machine |
| Replays, playbacks | mission playbacks (`cPlaybackMan`) are per-tick input recordings replayed through the simulation; the post-race replay restores buckets per frame | No: they rely on the per-tick simulation being the same |

## 3. Options

| | A. Fixed tick + interpolated pictures | B. Variable dt | C. Higher fixed tick (120 Hz) |
|---|---|---|---|
| Gameplay as on the PS2 (speeds, jumps, tricks, AI) | Identical: the logic is untouched | No: ~260 literals plus the per-tick rules; collision and landing change with the step | No: the same rewrite, and double-rate counters (taunt timers, slews, decays) |
| Replays, mission playbacks | Unchanged | Broken | Broken (recorded at 60) |
| Online determinism | Unchanged: lockstep per tick | Lost (dt differs per machine) | Possible only if every peer runs 120 |
| Input latency | +up to 1 tick of display delay (the interpolation shows the tick before), offset by a fresher event pump (one per picture) | Lowest | Lower |
| Work | Host only: gfx and the kernel's wait | src-wide, unbounded | src-wide |
| src changes | None | Hundreds | Hundreds |

**Recommendation: A.** It is the standard fixed-timestep-plus-interpolation design, and it is what the engine already
half does with its 30 fps lock. B and C would each be a rewrite of the game's feel, and B / C would break the disc's
mission playbacks and online lockstep. A side benefit of A: the PS2's own 30 fps cases (split screen, painted areas)
are drawn smoothly too (the pacer interpolates over the two-tick gap).

## 4. The prototype (host only; the PS2 build is untouched)

### The setting

`fps` in settings.ini (`SSX3_FPS`):

- `native` (the default): one picture per tick, exactly the code path before F1 (no pacer, no kernel hook, single
  frame arena, the caches free as before).
- `uncapped`: pictures between the ticks, interpolated. With `vsync = 1`, one per display refresh (round R2: the
  swap chain's frame-latency waitable object times them, §8); with `vsync = 0`, as fast as the PC draws (at most 5000
  per second; tearing allowed).
- `10` .. `1000`: interpolated, at most that many per second (and at most one per refresh with vsync). The matrix of
  `vsync` x `fps` is in §8.3.

### How it works

- **The pacer** (host/gfx/framepace.cpp) is a back end in front of the real one (`GfxPaceWrap` in
  `cPCGraphicsMan`'s constructor). `cPCGraphicsMan::DrawFrame` is unchanged. The game's frame of each tick arrives at
  `EndFrame` and is copied (its vertices, draws, records, views, passes; ~1.1 MB per race tick). The pacer keeps the
  last two (A, the older; B, the newer).
- **Matching** (once per tick): the 3D views by index (a view whose eye moved more than 600 units per tick or turned
  more than ~25 degrees is a cut: it snaps). Records that can move are matched by their owner (new
  `sGfxRecord::mOwner`: the `tInstanceRecord` for models and their meshes, the rider's model data for characters),
  what they draw (source, indices, chunk, pass), and their order among equal keys. Static records (the same object
  matrix in both) are skipped.
- **A picture** at time t: `alpha = (t - submit(B)) / (ticks between A and B x 16.68 ms)`, clamped to 0..1. The views'
  clip matrices and the models' object matrices are lerped element-wise; the characters' skinned vertices (world
  space: position, UV, normal) are lerped into the pacer's own buffer. Then the real back end draws B with those
  values (`mSubFrame` k: the k-th picture since B; dumps are named `frame_NNNNNN_KK.png`).
- **When** (host/plat/eekernel.c `sHostPresenter`): the main thread (EE thread 1, the window's owner) presents while it
  waits for the game's next tick, and only then: its wait on the tick semaphore (`cAppMan_mainLoop`'s
  `ExecutionMan->wait()`, `cPS2ExecutionMan::mSyncSema`, signalled by the timer thread once per tick;
  `sHostPresenter::tickSema`). Not in the waits inside a tick's update or render (see 5.4). It presents in its idle
  sleep until the next vblank or alarm (nothing else runs then), and while it waits for the baton with the kernel lock
  released (the other EE threads run on: the pacer locks the back end against their texture uploads and gives way to
  them). A picture starts only if its measured cost fits before the next vblank, so it never delays the tick. When the
  game used the whole tick (no wait), the tick's own picture is drawn at once (the native behaviour). Other idle
  threads wait with the kernel lock released, so main can present during their idle time. **Round R1 (§11):** with
  `render_thread = 1` (the default) a host thread of its own draws the pictures instead and main only hands each tick
  over; this paragraph is then the `render_thread = 0` path.
- **Lifetimes:** the kept ticks point into the frame arena (skinned vertices, lit colours, shadow meshes) and the
  caches' meshes and grids. With `fps` not native there are three frame arenas in rotation, and the model, character
  and terrain caches free their retired entries two frames later. A cache freed whole (`~cPCBezierMan`) drops the kept
  ticks (`GfxPaceDrop`).

### Interpolated, and not yet

| Interpolated | Drawn as the newer tick (not yet interpolated) |
|---|---|
| The camera: every 3D view's clip matrix (terrain, models, characters follow it) | The 2D (HUD, menus): tick B's (a design first: §7 "Next"; but online nametags: N8) |
| Characters (riders): skinned vertices | The halos' and flares' visibility: tick B's depth answers (VISUAL_GAPS.md #10; §12) |
| Moving models (object matrices: gates, flags, props, the boards) | |
| Round FX1 (§9): immediate draws re-projected to the picture's camera; particles regenerated at the picture's time; the board trails' newest pair; rider shadows (silhouettes and projector UVs) | |
| Round J1 (§10): the sky composed at its eye in double; shadow projector passes (UVs only); RenderTriStrip ribbons (the air streamer, the speed and trick boosts) paired row by row | |
| Round N8 (docs/online/SESSION.md §23): online nametags, 2D draws marked with a world point (`GfxWorldMarkBegin`), moved with their rider and the camera | |
| Round F2 (§12): the snow box regenerated at the picture's camera turn and travel; the sun's lens flares moved with the sun's screen point; the full-screen passes' settings (the depth fog's colour and table, the tint, the glow) and the display copy lerped | |

### Debug variables

- `SSX3_PACE_LOG=N`: every N ticks, pictures per second and per tick (min..max), the longest gap, what was interpolated
  per tick, the copy size, pictures skipped for lack of time.
- `SSX3_PACE_TRACE=file`: one line per tick (`T submit-ns frame vblank ticks-between views records last-vblank-ns`)
  and per picture (`P ns frame k alpha cost-ns`).
- `SSX3_TICK_LOG=N` (plat/cheats.cpp): every N race ticks, each rider's position, speed and motion state.
- `SSX3_IDLE_LOG=1`: a histogram of the kernel's idle waits every 10 s.
- `SSX3_CLOCK=N`: the RTC reads N (seconds since 1970); see 5.1.
- `SSX3_SYNC_LOG=1` (plat/cheats.cpp, F1_05): a line at each frame end where something changes. It logs the update
  tick (`cAppMan::Tick`), the pad lines cached (one per vblank) and still unread in the pad cache, and the lines lost
  (cached but never updated with: the main loop's flushes, or the 30-line ring overwritten). It also logs the module
  load state (`cAppMan::LoadState`) and the FE's top state ids (`cUIState::mHashName` of the state stack and of the
  popup stack). Compare two runs with the scratch script `cmp_sync.py`.
- `SSX3_PACE_STRIPS=0` (round J1, §10.4): the RenderTriStrip ribbons as FX1 drew them (tick B's, re-projected).
- `SSX3_PACE_STRIP=F:N`: at ticks F, F+1, F+2, draw N pictures at alpha 1/N .. 1 at once (with `SSX3_FRAME_DIR` and
  `SSX3_FRAME_RANGES=F-F+2/1` they are dumped as `frame_F_01..N.png`), and no other pictures for those ticks.
- `SSX3_PACE_SNOW=0`, `SSX3_PACE_FLARES=0`, `SSX3_PACE_PASSES=0` (round F2, §12): the snow boxes, the sun's flare,
  the full-screen passes as tick B's (`SSX3_PACE_FX=0` turns the first two off as well).

## 5. Results

Build: patches F1_01..03 on fork 543a0661 (`host_build.py --target win32`); trap_check 0 on both binaries, cc_check
0 fatal (11,941 bindings). Runs: the debug-FE Snow Jam race with S0c's ride script (`tools/.harness/flat/s0c_*`),
Linux software back end and hidden Windows D3D11 (240 Hz display), audio null, movies off.

### 5.1 Determinism: the frame rate does not change the race

- **The drift S0c saw is the random seed, not timing.** `ps2main.cpp` seeds `BXsrand` from the RTC
  (`sceCdReadClock`: `clock[0] ^ (clock[1] << 3)`, to the second), and the AI draws from it (`GMsrand(BXrand())` at
  load). Two runs started in the same second played the same race; others had different AI riders from the first
  second on, and the player drifted once it met them. `SSX3_CLOCK=N` (host/plat/cdvd.c, a test option) fixes the RTC.
- With `SSX3_CLOCK=1070000000`, every rider's position at every 30th race tick (`SSX3_TICK_LOG=30`, 2 decimals),
  through race tick ~3,250 (54 s of racing):

| Run A | Run B | Result |
|---|---|---|
| Linux native | Linux `fps = 144` | identical, all 6 riders |
| Linux native | Linux `fps = uncapped` | identical |
| Linux native | Linux `fps = 240` | identical (to tick 3,390) |
| Windows native | Windows `fps = uncapped` (vsync, 240 Hz) | identical |
| Windows native | Windows native (after the timer change) | identical |
| Linux native | Windows native | identical: the two hosts play the same race |

- One run diverged, at race tick 960: a run that dumped every picture of ticks 3000-3001 (110 pictures, 80-90 ms
  each). The cause was the presenter bug in 5.4: the pictures ran inside main's waits within a tick, the game stalled
  for 9 s, and the pad ring overflowed. With F1_05, the same run (`SSX3_FRAME_RANGES=3000-3001/1`, uncapped) is
  identical to native through race tick 3,210 (2 pictures dumped per tick).

### 5.2 Smoothness

| Host, setting | Pictures / s | Per tick | Picture gap p50 / p95 / max | Notes |
|---|---|---|---|---|
| Windows native | 59.94 | 1 | 16.7 | Present 0.08 ms, Draw 0.76 ms CPU |
| Windows `uncapped`, vsync 1 (240 Hz) | 157 | 2.6 (1..4) | 5.5 / 10.8 / 17.9 ms | picture cost 0.9 ms CPU (p95 1.4) |
| Windows `fps = 1000`, vsync 0 | ~340 | 5.7 | 2.1 / 7.2 / 15.5 ms | an earlier build of the prototype; cost 0.76 ms |
| Linux `fps = 240` (no display) | 209 | 3.5 (3..4) | max 8.2 ms | |
| Linux `fps = 144` | 124 | 2.1 (2..3) | 7.6 / 10.4 / 15.0 ms | the software back end's present is cheap (0.06 ms) |

- The tick stays on time: vblank interval p50 16.61 ms (p5 15.4, p95 18.0) and vblank -> DrawFrame 3.5 ms (p95 4.7),
  the same as native.
- Pictures are fewer than the cap because one starts only if its measured cost (plus 25%) fits before the next
  vblank, and Windows timed waits round to ~1 ms. The picture times are not aligned to the display's refresh (see 6).
- **Strip** (`SSX3_PACE_STRIP=3000:4`: tick 3000-3002, 4 pictures each at alpha 0.25 .. 1; Windows, PS2 grid): the
  camera pitches and the rider moves in even steps. Mean image change per step: 7.2, 7.6, 7.8 within a tick, 10.3 and
  11.1 across a tick boundary. Most of the motion is interpolated. The jump at the boundary is what is not interpolated
  yet (particles, board trails, the shadow, the glow pass). With no interpolation, all of it would land in one step of
  four.

### 5.3 Windows: hidden windows ran the tick in 15.6 ms steps

Windows 11 ignores `timeBeginPeriod(1)` for a process with no visible window (hidden, minimized, occluded). The
kernel's vblank waits then round to the 15.6 ms system tick, so the 59.94 Hz tick arrived in 15.6 / 31.2 ms steps
(vblank interval p5 4.6, p50 15.5, p95 30.3 ms), at `native` too (the D3D11 stats still averaged 60). host/plat/
wincrash.c now asks for the resolution to be kept (`SetProcessInformation(ProcessPowerThrottling,
PROCESS_POWER_THROTTLING_IGNORE_TIMER_RESOLUTION)`); hidden runs now tick at 16.6 ms (p5 15.2, p95 18.1). A minimized
game window behaves the same way.

### 5.4 The real-FE route, and pictures inside a tick (F1_05)

**The bug.** The coordinator ran the real-FE route (`s0c_realfe_route_ara1` + `s0c_ride_realfe_ara1`, pad lines 900
.. 3,520, then the ride) with `fps = uncapped` and a frame dump every 100 ticks (`SSX3_FRAME_EVERY=100`). It ended
in My Rules toggling options, with no race. `SSX3_SYNC_LOG` showed why: **575 pad lines lost**, in steps of 122-136
(the 30-line ring overwritten, then the main loop's flush after 12 updates). A dumped tick got up to 149 pictures.
The presenter ran in *every* wait of main (EE thread 1), including those inside a tick's update, such as a
synchronous load's I/O waits. Each such wait drew a picture. A dumped picture costs 80-90 ms, so a load with a few
dozen waits stalled the game for seconds, while the timer thread kept caching pad lines.
Without dumps the same bug only made loads a little longer in wall time (no line was lost).

**The fix (F1_05).** Pictures are drawn only while main waits on the tick semaphore (4, "When"). Inside a tick, main
waits as at `native`.

**Results** (all with `SSX3_CLOCK=1070000000`, hidden Windows D3D11 unless noted):

| Runs | Pad lines lost | FE state sequence | Race (every rider, every 30th race tick) |
|---|---|---|---|
| native vs uncapped + dumps every 100 (the coordinator's case) | 2 / 2 | same | identical to race tick 2,460 |
| native vs uncapped | 2 / 2 | same | identical to 2,790 |
| native vs native + dumps every 100 | 2 / 2 | same | identical to 2,490 |
| native vs native (a second run) | 2 / 3 | same | identical to 2,790 |
| Linux native vs Linux uncapped | 1 / 2 | same | identical to 3,180 |
| Linux native vs Windows native | 1 / 2 | same | identical to 2,790 |

- **No pad line is lost after the first update.** The 1-3 lost lines are those cached before `cAppMan_mainLoop`'s
  first `flush()` at boot. The count never changes after that, in any mode. That includes the module swaps (the cache
  is empty when they flush) and the >12-update flush, which never fired.
- **Every FE state change after the first input happens at the same pad line in every run**: pad lines 901, 936,
  1,026, 1,036, 1,331, 1,341, 1,636, 1,646, 2,551, 2,562, 2,857, 2,870, 2,871 and 2,874. Inputs are indexed by
  pad line (one per vblank), not by update tick. `cAppMan::Tick` can sit 1-2 below the pad line because of the boot
  flush.
- **Load completions may legitimately differ by 1-2 ticks**: the boot loads (pad lines 17-34 and 261-277) and the
  race load (2,888-2,907). They differ by the same amount between two native runs. A load finishes when the disc
  reads, decompression and loader threads are done, which is wall-clock time, not ticks. The route has slack there
  (no input during a load), so the sequence is the same.
- Smoothness is unchanged: Windows uncapped 169-172 pictures per second (2.8-2.9 per tick, longest gap 13-16 ms);
  Linux uncapped 743 per second (no display, 1 ms floor).

### Known issues

- **Frame dumps with `fps` not native:** a dumped tick still draws 1-2 pictures at 80-90 ms each, so the tick after it
  is late by about 5 vblanks (the game catches up; no line is lost). A dump at `native` costs the same once.
- **Slow pictures:** a picture is started only if the cost estimate (at most 4 ms counted) fits before the next
  vblank. A driver hitch longer than that delays the next tick, as a slow frame would at `native`. The pad cache holds
  30 lines (0.5 s); the main loop drops a backlog over 12 ticks (0.2 s). Both are PS2 behaviour.
- **The 30-line ring is silent when it overflows** (`cPadCache::cacheInput` does not check the read position).
  `SSX3_SYNC_LOG` is the way to see lost input.

## 6. What is left

- **Immediate draws** and **shadows:** done in round FX1 (§9). Left: lens flares (re-project the sun's sample
  point), the snow box, and the 2D HUD (§7 "Next").
- **Display sync** and **timer precision on Windows:** done in round R2 (§8): a waitable swap chain times the
  pictures to the refreshes with vsync, and high-resolution waitable timers replaced the millisecond waits.
- **Latency:** interpolation shows the previous tick, so up to one tick (16.7 ms) of display delay. The event pump now
  runs once per picture, so input reaches the next tick sooner. An `fps_extrapolate` option (alpha past 1 by the time
  since the newer tick, without its delay) could be tried and judged by feel.
- **Matching edge cases:** a record matched to another instance of the same owner key (a culled one) is caught only
  by the 600-unit step limit. Riders' cuts (resets, wipeout respawns) snap by the same limit. The camera's cut test
  is 600 units or ~25 degrees per tick.
- **Copy cost:** the tick's list is copied (~1.1 MB per race tick). Swapping three lists in `cPCGraphicsMan` instead
  would make it free.
- **Split screen and the 30 fps zones:** lifted by default since round M2 (§7). With `ps2_30fps_lock = classic` the
  pacer interpolates over the two-tick gap (`ticks between` = 2); split screen is not tested yet (MODES.md's
  two-player route).
- **60 vs 59.94:** the game counts 60 ticks per game second at 59.94 ticks per real second (0.1% slow, as on the PS2).
  A PC option could run the tick at 60.000 Hz (`VBLANK_NS`): the race clock would then match real seconds. Gameplay is
  unchanged, but it is no longer the PS2's timing.
- **Online (roadmap 4):** the lockstep tick plus a fixed seed gives the same race on Linux and Windows (5.1). That is
  the property dedicated servers need. Streaming timing (a long hitch) is the one suspected source of divergence.

## 7. The PS2's 30 fps lock (round M2, 2026-12-04)

The play-test report: about 20% into Metro City, a section the PS2 caps at 30 fps still drew the UI and world effects at 30 fps on the PC

**The cause.** `cGame::update` sets `cAppMan::mLock30Fps` every tick: 1 with two views (split screen), else
`cRenderStateMan_SkyBoxRotation(6) > 0.9`. Render state 6 is view 0's camera: `cCamera::updateCamMat` calls
`cRenderStateMan_update(ViewIndex + 6, camera x, y)`, which queries the world painter there. The value is the SkyBox
query's float (vtable slot 26; "SkyBoxRotation" is On Tour's name), painted into the level as a region flag.
`cAppMan_mainLoop` then calls `render()` only after two updates: the logic keeps 60 ticks per second, while the
pictures (the 3D, the effects, the HUD, all drawn by `render()`) drop to 30. F1's pacer interpolated the 3D across the
two-tick gap, so only the HUD and the effects showed it.

**Metro City** (the debug FE's Race, track 1; route `tools/.harness/flat/m2_nav_race_bra2.txt`, then
`1700-1706:start,1900-1906:cross,2050-2056:cross`, then `m2_ride_race_bra2.txt`, recorded from a scratch autopilot).
- The value is 0.0 along the route except exactly 1.0 inside one region: no blend. A scratch print of it changes
  only at pad frames 3441 and 4783.
- The lock holds from race tick 1209 to 2550 (race time 20.2 to 42.5 s; the course gauge about 11% to 22%): the
  purple-lit tunnel, then the rooftops of the city. The player's position is (-220910, 101179) at entry and
  (-210109, 72772) at exit.
- It is the race's only lock region. The post-race replay passes through it again and locks again. Snow Jam (the
  classic gate's race) never locks.

**What `render()` does besides drawing** (cGame::render, main/ssxapp.cpp):
- `cSSXAudio_Update(mUpdateTick / 60)`: the game's audio step, weighted by the ticks since the last render, so the
  same audio time either way;
- `cWorldTriggerManager_Update` (the world's audio triggers);
- `cGameViewMan_updateStreamFocus` (in the stream-pause test) and `cGarbageMan_Update`;
- `cAppMan::FrameRate` (written, never read).

None of these reaches the race (below). The left HUD gauge's rider markers are smoothed per render: at the same tick
they sit a few pixels apart with the lock on and off.

**The setting.** `ps2_30fps_lock` (pc/framerate.cpp, hook `game_lock30fps` after the PS2's decision):
- `off`, the default (the user's request): a picture every tick there too;
- `classic`: the PS2's lock.

Split screen follows the same setting. The master switch `classic = 1` (pc/classic.h) forces `classic`. The hook
logs each change of the PS2's decision, as `[pc] pad frame N: the PS2's 30 fps lock on (a painted area): lifted`.

**Evidence.** Lockstep runs, `SSX3_CLOCK=1070000000`, the route above.

| Runs | Pictures per 60 ticks, ticks 1209-2550 | Race (every rider, every tick both logged) |
|---|---|---|
| Linux `classic` vs `off` | 30 vs 60 (60 vs 60 elsewhere) | identical, ticks 0..3199 (2,529 shared; `off` adds the zone's 671 odd ticks) |
| Windows D3D11 `classic` vs `off` | the same | identical through the finish and beyond: ticks 0..11593 (10,923 shared) |
| Linux vs Windows (each setting) | the same | identical |

- **Pictures** (Windows, 1920 x 1080, matched by content): `classic`'s consecutive pictures 3730..3739 are `off`'s
  4024, 4026, ..., 4042. They match to within 0.04 per byte on average, and differ only in the gauge's markers. So
  `classic` shows every second picture of `off`, and `off` draws the HUD and the effects of every tick.
- **Gates:** the PS2 objects are identical (hcmp1: main/gameload.cpp, fe/festateoptions.cpp). trap_check gives 0 on
  both targets, cc_check 0 fatal, override_check 0 findings (3 hooks). The classic gate is identical with
  `SSX3_CLASSIC=1`. In Metro City, `SSX3_CLASSIC=1` keeps the lock even with `SSX3_PS2_30FPS_LOCK=off`.

**Next (phase 2, design only): effects and HUD at the display's rate** with `fps` not native.
- **Immediate draws.** Particles, ribbons, lines, sprites and 3D text are projected at submit with tick B's
  `mScreenWorld`.
  - Step 1: tag each with the projection it used (a per-frame table of screen-world matrices,
    `sGfxDraw::mProj`). The pacer then re-projects its vertices by clip(t) x inv(clip B). This is exact for points
    and approximately right for w-scaled sprite corners, and it removes the camera's share of the judder.
  - Step 2: their own motion. RenderParticleEmitter particles are closed-form in the emitter's `EndTime` (age =
    EndTime - i TimeStep), so keep the emitter's parameters per tick and evaluate them at lerp(EndTime A, B, alpha).
    Dynamic emitters: lerp the particles by slot. Ribbons: re-project, and move the newest ring vertex between A's
    and B's.
- **Shadows.** Give the shadow records an owner (the rider) and lerp the projector matrix and the silhouette's skinned
  vertices as characters are lerped. Lens flares: re-project the sun's sample point.
- **The 2D HUD.** Match the 2D draws of A and B by (`mUiTag`, texture, order within the tag), and lerp the positions,
  colour and alpha where both have the same quads and UVs. Changed digits and text snap. Q1's flyout flights carry
  their progress (`mOverlayMix`), which is lerped too. Everything else snaps (B's), as today.

## 8. Presentation: an honest uncapped frame rate (round R2, 2026-12-04)

The play-test report: the frame rate looked capped at about 180 fps while the overlay's CPU / GPU times read 0.6-1.1 ms,
which should allow 500+ fps (RTX 5080, a 240 Hz monitor, windowed; `vsync = 1`, `fps = uncapped`).
Host only (host/plat, host/gfx); the PS2 build is untouched.

### 8.1 Where a picture's time went

A scratch-only trace (each sleep's asked and actual length, each picture's due time, start, draw and Present() time,
each skip), the real-FE route (P1's: a race at Alaska, frames 3,700 to 4,900 = 20 s of racing), hidden Windows
D3D11 at 1920 x 1080, on the test machine (the WSL host).

| HEAD a5e538d3 | vsync 1, uncapped | vsync 0, uncapped |
|---|---|---|
| Pictures per second | 161 (perf log 166-178) | 345 |
| Gap between pictures p50 / p95 | 5.54 / 10.3 ms | 2.26 / 7.0 ms |
| A picture: draw (CPU) + Present() | 0.91 + 0.20 ms | 0.79 + 0.15 ms |
| Sleeps: asked, overshoot | nanosleep 1.74 ms, +0.86; timed waits 2.17 ms, +0.47 | 0.41 ms, +1.08; 0.22 ms, +1.15 |
| Picture start after its due time | 2.05 ms (p50 1.37, p95 6.1) | 1.90 ms |
| Skipped (would not end before the next vblank or alarm) | 94 / s | 191 / s |
| The game's tick on main (vblank to submit) | 2.14 ms | 2.11 ms |

The causes, in order of weight:

1. **Windows' timed waits count whole milliseconds.** winpthreads' `nanosleep` and timed condition waits end up to a
   millisecond (and more) after their time even with `timeBeginPeriod(1)`: a 0.3 ms sleep lasted 1.3 ms.
2. **The pacer scheduled each picture from the last one's start** (`mLastPresentNs + interval`), so every overshoot
   pushed every later picture back: 4.17 ms (240 Hz) + 1.37 ms = 5.54 ms, the measured p50 gap, about 180 a second.
3. **The vblank itself came late:** the EE thread that delivers it idles in a timed condition wait, so the tick
   arrived ~1 ms late (vblank interval p95 18.1 ms) and main sat idle meanwhile.
4. **Pictures had to end before the next vblank or alarm.** The sound driver's alarm chain fires ~100 times a second
   (more while a buffer request is pending), so main's idle time came in short pieces.
5. With vsync, the pacer kept to the refresh rate by its own clock, not the display's: pictures were not aligned to
   the refreshes, so one could miss a refresh and leave the last picture on screen for two.

Present() was cheap in these hidden runs (0.15-0.2 ms): the compositor holding one of two buffers was not the
ceiling there. The visible window is measured by the user's test (8.5).

### 8.2 What changed

- **Precise sleeps** (plat/hostsleep.c, `HostSleepNs`): a high-resolution waitable timer
  (`CREATE_WAITABLE_TIMER_HIGH_RESOLUTION`, Windows 10 1803 and later; a classic timer before) set 0.3 ms before the
  end, then a spin with a pause instruction for the rest. Overshoot over 15,700 sleeps: p50 0, p90 56 us, p99 273 us.
  Every kernel wait that is a sleep uses it: main's idle wait and its wait for the baton while it presents (the lock
  released, until the picture or the vblank), the other EE threads' idle waits (they were timed waits on a condition
  nobody signals), and the plain idle sleep at `fps = native`. Linux keeps `nanosleep`.
- **Cadence** (framepace.cpp `scheduleNext`): the next picture is due one interval after the last due time, not after
  the last start. After a hitch longer than an interval, a new cadence from that picture: no burst of catch-up
  pictures. The least interval at `uncapped` is 0.2 ms (it was 1 ms, which bound at ~1000 per second).
- **The swap chain** (d3d11backend.cpp): with `fps` not native, 3 buffers (one on screen, one queued, one drawn into).
  `vsync = 0`: `DXGI_SWAP_CHAIN_FLAG_ALLOW_TEARING` when `IDXGIFactory5::CheckFeatureSupport(
  DXGI_FEATURE_PRESENT_ALLOW_TEARING)` says so (also in every ResizeBuffers) and `Present(0,
  DXGI_PRESENT_ALLOW_TEARING)`; without it, sync interval 0 and the compositor drops pictures. `vsync = 1` with `fps`
  not native: `DXGI_SWAP_CHAIN_FLAG_FRAME_LATENCY_WAITABLE_OBJECT`, maximum frame latency 1 (`IDXGISwapChain2`), and
  `Present(1, 0)`. At `fps = native` the swap chain is as before (2 buffers, `Present(1)` with vsync), plus tearing
  with `vsync = 0`. The log line names the mode (`[gfx] D3D11: swap chain ... 3 buffers, vsync, waitable`).
- **Pictures timed by the display** (vsync, fps not native): `cGfxBackend::DisplayPaced` / `WaitDisplay`. The pacer
  waits on the waitable object (with the same timer, `HostWaitHandleNs`) before it draws, so Present never blocks
  and each picture starts right after a refresh. The wait never passes the picture's latest start, so the game's tick
  is not held back by it.
- **The deadlines** (sHostPresenter::present(until, deadline, mayRunLate)): a picture must end before the next vblank
  (the game's tick), but may now run past an alarm: the alarm is delivered after it, at most a picture (~1 ms) late (the
  sound queue holds 2 buffers or more). With vsync, the waitable object and a cap above the refresh rate (uncapped),
  while main waits for the baton (another thread delivers the vblank and its pad sample on time), a picture whose
  refresh has come may start up to the vblank itself: main's tick then starts up to a picture late, where a skipped
  picture would leave the last one on screen for a second refresh, a stutter 60 times a second. The vblank waits for
  such a picture (at most 1.5 ms, P1's bound) and then for main's input pump, so its pad sample still has every input
  from before it (TELEMETRY.md). Below the refresh rate (`fps = 120` at 240 Hz) such a picture is skipped instead and
  the next one comes right after the tick (with it, the cadence settled just before the vblank: the first picture of a
  tick 1.5 ms later).
- **The overlay** shows FRAME TIME by default (TELEMETRY.md, round R2); `SSX3_PERF_LOG` adds Present()'s time, the
  wait for the display and the process's CPU use.

### 8.3 vsync x fps

| | `fps = native` | `fps = uncapped` | `fps = N` (10..1000) |
|---|---|---|---|
| `vsync = 1` | One picture per tick (59.94 Hz), `Present(1)`, 2 buffers: as before R2 | One picture per display refresh: the waitable object times them (240 a second at 240 Hz); `Present(1)`, 3 buffers, no tearing | N a second (the pacer's cadence), each shown at the next refresh; at most one per refresh (above the refresh rate: as uncapped) |
| `vsync = 0` | One picture per tick, shown at once (tearing where DXGI can) | As many as the PC draws (at most 5000 a second); tearing where DXGI can, else the compositor shows the newest at each refresh | N a second (the cadence on the high-resolution timer); tearing where DXGI can |

The game's logic keeps its 59.94 Hz tick in every cell (§1); only the pictures change.

- **Variable refresh** (G-Sync / FreeSync): `vsync = 0` with `fps` a few below the display's top rate (237 at 240 Hz)
  is the usual low-latency recipe: the tearing path is what VRR needs in a window or borderless fullscreen.
- **Defaults.** `vsync = 1` and `fps = native` stay: native is the PS2's picture rate and the gate's mode. For a high
  refresh display, `fps = uncapped` with `vsync = 1` is the better choice now (smooth at the refresh rate, no tearing,
  half a core: 8.4). It could become the default once the immediate draws (particles, trails) and the shadows are
  interpolated too (§6); until then they move in 60 Hz steps among the 240 Hz camera and riders.

### 8.4 Results (hidden)

Hidden Windows D3D11 runs on the test machine (240 Hz display), the P1 route, the race window (18 s of racing:
`[perf]` lines 32 to 40, `SSX3_PACE_TRACE` frames 3,700 to 4,900). Before: HEAD with R2's perf log line only (the
process CPU); after: R2 (vsync 1 uncapped: the mean of two runs, 240 and 237). "First picture": the end of the first
picture after each vblank (its tick's pad sample).

| | fps before / after | gap p50 / p95 ms, before / after | process CPU (cores) | latency model ms | first picture ms |
|---|---|---|---|---|---|
| vsync 1, uncapped | 168 / 238 | 5.51 / 10.0 -> 4.17 / 5.9 | 0.44 / 0.50 | 16.9 / 17.7 | 3.87 / 3.45 |
| vsync 0, uncapped | 390 / 748 | 1.71 / 7.5 -> 1.11 / 4.8 | 0.81 / 1.24 | 17.9 / 17.8 | 4.50 / 3.62 |
| vsync 1, fps 120 | 94 / 120 | 9.73 / 15.1 -> 8.34 / 11.4 | 0.36 / 0.38 | 17.2 / 17.3 | 5.82 / 5.44 |
| vsync 0, fps 120 | 94 / 120 | 10.0 / 15.2 -> 8.33 / 11.1 | 0.35 / 0.37 | 17.3 / 17.7 | 5.88 / 5.48 |
| vsync 1, native | 59.9 / 59.9 | (one per tick) | 0.25 / 0.27 | 11.3 / 11.1 | (the tick's own) |

- **The ceiling is gone:** with vsync, one picture per refresh (gap p50 4.17 ms = 240 Hz; the display wait, 2.7 ms a
  picture, is the time to the next refresh); without, 750 a second at ~1 ms of CPU and 0.8 ms of GPU a picture. A cap
  of 120 gives 120.
- **CPU use:** the bounded spin (0.3 ms at most at the end of a sleep, with a pause instruction) costs 0.02 cores at
  `fps = native`. With vsync the process uses about half a core at 240 pictures a second. `vsync = 0` uncapped uses
  what it draws (1.2 cores at 750 a second); a cap (`fps = N`) is the way to spend less.
- **Latency:** the model (TELEMETRY.md) is a per-picture mean: drawing the pictures late in a tick that used to be
  skipped raises its sample-to-present part a little (vsync 1 uncapped +0.8 ms) though each picture is newer. The
  per-tick measure, the first picture showing a new pad sample, is earlier in every mode (0.2 to 0.9 ms).
- **Interpolation (F1):** unchanged code: the same alpha per picture from the same two ticks; pictures are only drawn at
  other times. The scripted race rides the same (classic_check passes; the gate is `fps = native`).
- The vblank's own timing (other threads' sleeps were millisecond waits): interval p95 18.1 -> 16.9 ms.
- **The sleeps:** `HostSleepNs` overshoot over 15,700 sleeps: p50 0, p90 56 us, p99 273 us (it was +0.5 to +1.1 ms).

### 8.5 The visible window

The hidden window shows what the pacer and the swap chain do, but not the compositor's work on a visible window (the
play-test report was from one). `play/ssx3_fpstest.bat` (gitignored, round R2) runs the comparison visibly with no input
needed: four phases of 80 s each (R2 with vsync 1, R2 with vsync 0, HEAD with vsync 1, HEAD with vsync 0; HEAD built
with R2's perf log so both print the same lines), each the classic gate's route (s0c: the debug FE to the Snow Jam race,
ridden by the pad script), `fps = uncapped`, the overlay on, its own settings file and save folder in
`play/fpstest/` (the user's settings.ini is not read), audio on. Each phase quits by itself through `SSX3_CTL`; the
logs are `play/fpstest/{r2,head}_vsync{1,0}.log` (`[perf]` lines every 2 s; the race from about 40 s).
Results (the test machine: RTX 5080, a 240 Hz 2560-wide monitor, 2026-12-04): with R2 and vsync 1 the visible
window ran at 240.2 fps (the monitor's rate), Present 0.041 ms, the wait for the display 3.33 ms a picture, 0.35 of a
CPU core. With vsync 0 and `fps = uncapped` a play test showed 700 to 1,316 fps on the overlay in races (was ~180 before
R2): the cap was the pacer's sleep overshoot (8.1), not the compositor.

## 9. Effects between ticks (round FX1, 2026-12-04)

§7 "Next" steps 1, 2 and the shadows: with `fps` not native, the pictures between two ticks also move what the game
draws as immediate triangles and the rider shadows. Native and classic pictures are unchanged (nothing is tagged
there). The 2D HUD is not in this round.

### 9.1 How

- **Tags** (host/gfx, only with GfxPaceKeep): `sGfxDraw::mProj` names the screen-world matrix the draw's vertices
  went through (`sGfxDrawList::mProjs`, interned per frame: `cPCGraphicsMan::tagProj`). Tagged: `addStrip` (board
  trails, the wake, grid meshes, RenderTriStrip), RenderIndexedTriList, DrawSprite / DrawRotatedSprite, 3D text in a
  perspective viewport, lines (lift cables), static and dynamic particles, the fog sprites. `sGfxDraw::mFx` names an
  `sGfxFx` entry (kind, key, state in `sGfxDrawList::mFxData`): particle emitters (the tParticleEmitter, and a dynamic
  emitter's ring of sub-emitter positions, velocities and colours), a trail's newest batch, a shadow silhouette.
- **Step 1, the camera.** At each tick the pacer pairs every projection of tick B that changed with the nearest one of
  tick A (the views' cut test: 600 units or ~25 degrees a tick). A picture lerps the pair element-wise, as the views,
  and re-projects the draw's clip vertices by inv(SW_B x ToClip) x (SW(t) x ToClip) (double, `framepace.cpp`
  `Reprojection`). Exact for points and strips; a sprite's corners (offset on the screen at B's depth) stay a
  sprite of B's world size, which is near-exact over a tick. Vertices at the far plane (a trail's depth pass) stay
  there. The pictures draw from a per-tick copy of B's vertices (`mPic`), B's own list untouched.
- **Step 2, their own motion.** RenderParticleEmitter and dynamicParticles keep their arithmetic in `StaticLoop` /
  `DynamicLoop` (particles.cpp), which `GfxFxEval` also runs for a picture, projected with the picture's matrix:
  - static emitters: closed-form in EndTime, so EndTime (and the position X0) at lerp(A, B, alpha), the rest B's. A
    restart (EndTime back, another seed or count) is drawn as B's, re-projected;
  - dynamic emitters: the ring gains d entries a tick (m_subEmitterId steps down; d = 1 a tick in the logs), so B's
    ring at ages less (1 - alpha) x d x step x TimeStep; the particles not born yet (age < 0) are left out, and the
    entry A had as its newest must be B's entry d (else B's, re-projected);
  - board trails (renderBoardTrails: the strip ends at the ring's head): the last batch's last pair moves from A's
    (re-projected) to B's. A trail whose head moved more than 600 units (a restart) snaps.
- **Shadows.** A silhouette draw (into its target) is lerped vertex by vertex with A's of the same target and size;
  each projector pass record gets the shadow target as its owner and `sGfxRecord::mPaceVertices`, so F1's character
  path lerps its vertices (the UVs, the projector's (p, 1) x projMat, are linear in the matrix).
- **Debug:** `SSX3_PACE_FX=0` turns all of it off (F1's pictures). `SSX3_PACE_TRACE` adds a line per picture, `F frame
  k alpha` then the screen centre and vertex count of the first trail head (`h`) and the first three particle draws
  (`p`). `SSX3_FX_LOG=1` logs the first 20 emitter pairs (EndTime / ring steps).

### 9.2 Results

Hidden Windows D3D11, the classic gate's route (debug FE, Snow Jam, ridden), `SSX3_LOCKSTEP=1`, `fps = uncapped`.

- **Strips** (`SSX3_PACE_STRIP=3600:6`, race time 0:22, the rider on a bank with spray and a trail), traced:

  | picture (tick 3601) | trail head, off | trail head, FX1 | spray emitter, off | spray emitter, FX1 |
  |---|---|---|---|---|
  | alpha 1/6 | 306.53, 205.67 | 307.41, 206.84 | 320.34, 187.34 (480) | 320.74, 184.70 (504) |
  | 1/2 | 306.53, 205.67 | 307.04, 206.35 | 320.34, 187.34 (480) | 320.69, 185.71 (492) |
  | 1 | 306.53, 205.67 | 306.53, 205.67 | 320.34, 187.34 (480) | 320.34, 187.34 (480) |

  Off (`SSX3_PACE_FX=0`): constant within the tick, then a jump. FX1: even steps, and alpha 1 is the tick's own
  picture. The dynamic emitter's vertex count steps too (particles dying and being born between the ticks).
- **The camera's share** (`SSX3_PACE_STRIP=3000:4`, the start jump; a smoke trail in the sky tracked by patch
  matching): before, 0, 0, 0 px within a tick and a 12+ px jump; after, -5, +1 px every picture (with the trees).
- **Native**: frame dumps every 100 frames, 0 .. 4000, 41 of 41 byte-identical with the 41226ca9 build. Classic gate
  identical (3000 race ticks). trap_check 0 (both targets), cc_check 0 fatal (11,947 bindings), override_check 0.
- **Cost** (vsync 0, uncapped, real time, the race's 5 s `[pace]` lines): 997 -> 867 pictures a second (about
  +0.15 ms a picture: the re-projection and the regenerated particles); process CPU 1.3 cores both. With vsync at
  240 Hz that is well inside the budget.

### 9.3 Not done

- Lens flares: their sprites are 2D at the sun's screen point and the depth samples are B's; re-projecting the sun's
  sample point would move them.
- The snow box (its flakes are placed in a cell around the camera; re-projected they would slide).
- Dynamic emitters whose ring gains more than two entries a tick, and static emitters whose EndTime steps more than
  half a second, snap (drawn as B's, re-projected).
- The 2D HUD (§7 "Next", step 3: a design for the user first).

## 10. Jitter at uncapped: the sky, rider shadows, ribbons (round J1, 2026-12-04)

The user's 120 fps recording (fps = uncapped, vsync 0) showed three faults frame by frame: the sky jitters in a still
shot at the race start; rider shadows flicker; the board's slipstream trail in the air, and the boost effect on the
ground, jump every other frame "as if still 60 fps".

### 10.1 Causes

- **The sky.** `cSkyBox::render` draws a unit mesh scaled 150 with its translation at the camera (RenderModel flags
  0x5420, its only user). The back ends compose world x view in float. At the courses' coordinates (Metro's start:
  -2.3e5, 1.2e5, -4.6e5; ulp 0.03) the sky's translation and the view's cancel only to a few ulps, and with the camera
  lerped every picture the rounding changes every picture: the sky's x at the race start went 1816.00, 1817.38,
  1815.92, 1816.67 ... within one tick (up to 1.4 px). At native (one camera a tick) it stays put.
- **Shadows.** FX1 gave the projector passes `sGfxRecord::mPaceVertices`, so F1's record lerp moved their positions
  too: p x (1 - a) + p x a is not always p in float. The pass is drawn with Z GEQUAL against its patch; where a
  vertex moved by an ulp the depth test failed and the shadow was partly or wholly gone from that picture. The record
  path is F1's, so `SSX3_PACE_FX=0` did not turn it off. The play-test video at 36.5 s: frames 49, 57 and 65 have no
  shadow.
- **Ribbons.** The effects that draw with RenderTriStrip build their strips in world space every tick:
  `cAirStreamerFX` (the slipstream: a ring of 25 rows, a new row every second tick, each row plus 0.7 x the hips now),
  `cSpeedBoostFX` (a ring of 20 rows, one a tick, spread wider each tick; and its ground trail, a ring of 30 samples),
  `cTrickBoostFX` (blur quads, a new one a tick). FX1 re-projected them from tick B (the camera's share), but their own
  motion was still B's: within a tick a ribbon sat still, then jumped a row at the tick (a sawtooth: the streamer's
  head moved 6 px a tick inside the ticks and 16 px at the boundary, uncapped).

### 10.2 Fixes (host/gfx)

- **Sky:** `sGfxRecord::mAtEye` (RenderModel with flags 0x5420 and fps not native); both back ends compose such a
  record with `GfxAtEyeClip` (gfxdraw.cpp): the eye solved from the view in double (Cramer), the world's translation
  taken relative to it, so the two cancel exactly. A singular or orthographic view falls back to the float product.
- **Shadows:** `sRecordLerp::mUvOnly` (framepace.cpp): a projector pass keeps B's positions (its patch's, which do not
  move) and lerps only its UVs, which follow the projector.
- **Ribbons:** RenderTriStrip tags its strip (`GfxStripTag`, ribbons.cpp: the tBxVertex data and the texture's clamp
  modes, keyed by the call site; fx kind `kGfxFxStrip`). The pacer pairs each strip of B with the unused strip of A
  from the same call site that fits best (`GfxStripPairCost`): same lead parity, head within the trail-restart
  distance, and the row shift (0 to 3) under which A's rows move most alike to B's (the spread of their
  displacements; a ribbon moves with its rider). A picture (`GfxStripEval`, through `GfxFxEval`):
  - B's row j comes from A's row j - shift: rows are paired by age, not index; the head row comes from A's head, so a
    new row grows out of the head;
  - A's rows that B no longer has are drawn after B's, moved with the ribbon's mean displacement and faded out
    (alpha x (1 - a));
  - U and V are lerped the short way round under REPEAT (a scroll from 0.95 to 0.05 goes forward), and snap under
    CLAMP; colours are lerped;
  - different row counts are normal. Only a strip with no partner, over 128 vertices, or identical in A and B is
    drawn as before (B's, re-projected). Alpha 1 is B exactly.

### 10.3 Results

Hidden Windows D3D11, the Metro route (m2), `SSX3_LOCKSTEP=1`, `fps = uncapped`, `vsync = 0`, strips of 6 or 7
pictures a tick over 3 ticks; before = fork 49d94049 (or `SSX3_PACE_STRIPS=0`), after = with J1.

- **Sky** (`SSX3_PACE_STRIP=2100:6`, the race start, still camera), the sky's screen x per picture of tick 2100:
  before 1816.00, 1817.38, 1815.92, 1816.67, 1816.21, 1815.98; after 1816.61, .51, .41, .31, .21, .11 (y the same).
  The pictures differ from before only in the sky.
- **Shadow** (`SSX3_PACE_STRIP=2600:7`, the rider's shadow: its summed darkness against a run without shadows):

  | tick | before (7 pictures) | after |
  |---|---|---|
  | 2600 | 155 1396 1978 1761 2049 1821 2161 | 2149 2139 2132 2152 2149 2150 2161 |
  | 2601 | 1411 335 1833 1579 1415 707 2215 | 2162 2168 2184 2187 2193 2210 2215 |
  | 2602 | 1095 86 487 1519 2025 2125 2279 | 2228 2231 2248 2256 2265 2271 2279 |

- **Ribbons, strips.** The air streamer (`SSX3_PACE_STRIP=2450:6`, airborne, spinning), its head's y per picture:
  before 319.4, 318.1, 316.8, 315.4, 313.9, 312.4 | 319.0 ... 312.2 | 318.7 ... 311.9 (a 7 px sawtooth); after
  312.8, 312.7, 312.7, 312.6, 312.5, 312.4 | 312.4 ... 312.2 | 312.2 ... 311.9. The trick boost's head the same (an
  8 px sawtooth before, 0.1 px steps after). Picture-to-picture change in the rider's box (mean abs, x10): before 42
  to 46 inside a tick and 64 / 67 at the tick; after 44 to 51 everywhere. The speed boost's trail (2540:6): its head
  before 186.2 ... 187.4 | 186.0 ... (a 1.4 px sawtooth), after 187.5 ... 187.2, even.
- **Ribbons, real time** (not lockstep, Metro to tick 2500): the median head speed of each call site's strip nearest
  the screen centre, inside a tick / across the tick boundary, px a tick:

  | run | air streamer | trick boost | speed boost | speed boost trail |
  |---|---|---|---|---|
  | uncapped, vsync 0, before | 6.0 / 15.9 | 7.6 / 21.8 | 2.5 / 5.5 | 2.7 / 5.2 |
  | uncapped, vsync 0, after | 1.3 / 0.9 | 0.9 / 0.6 | 1.4 / 1.5 | 1.3 / 1.4 |
  | uncapped, vsync 1, before | 5.9 / 14.6 | | 2.5 / 6.4 | 2.7 / 5.6 |
  | uncapped, vsync 1, after | 0.7 / 0.8 | | 1.5 / 1.5 | 1.4 / 1.4 |
  | fps 120, before | 5.5 / 2.9 | 7.3 / 4.0 | 2.5 / 1.6 | 2.7 / 1.4 |
  | fps 120, after | 0.7 / 0.7 | 0.6 / 0.5 | 1.5 / 1.5 | 1.4 / 1.4 |

  Before, the in-tick and boundary speeds disagree (the sawtooth); after, they agree. The trick boost was forced on
  for these runs with a scratch-only toggle (`cPowerUpFXToggles_m_TestTrickBoost`), not in the patches.
- **Gates** (fork 49d94049 + J1): native frame dumps every 100 frames byte-identical with the base build (Metro 43 of
  43, Snow Jam 44 of 44); classic gate identical (3000 race ticks); trap_check 0 (both targets), cc_check 0 fatal,
  override_check 0, odr_check 0 new.

### 10.4 Debug

- `SSX3_PACE_STRIPS=0`: the ribbons as FX1 drew them.
- `SSX3_PACE_TRACE` adds, per picture, for each RenderTriStrip call site (up to 8) its strip whose head is nearest the
  screen centre: ` sKEY x0 y0 x2 y2 x8 y8 n` (KEY: the call site's low 20 bits; strip vertices 0, 2 and 8 in GS
  pixels; the triangle-list vertex count). Only the low 16 bits matched the exe's symbols (ASLR moves the image in
  64 KB steps): match them against `llvm-nm` of the exe (the streamer's two at cAirStreamerFX_render +0x9c0 / +0x9f1).

### 10.5 Not done

- Every RenderTriStrip user takes this path (also `cAngerFX_render`'s 4-vertex strip); none is excluded.
- The trick boost was seen only with the scratch toggle (no route of ours earns one).
- A tracked vertex index is not a tracked row: rows are paired by age, so a fixed index changes rows at the tick (the
  trace's x2 / x8 step back by a row there; the head and the pictures do not).

### 10.6 Round J2 (2026-12-04): board trails gone or off the ground at fov not 0

The play-test report (fork d20c7b80, fps uncapped, vsync 0): board snow trails sometimes missing for the player, and
offset from the ground and drifting for the other riders. The pacer was not the cause: the user's settings.ini had
`fov = 5` (round O2), and the fault shows at `fps = native` too; `SSX3_PACE_STRIPS`, `SSX3_PACE_FX` and
`frame_smoothing` change nothing.

- **Cause** (O2, f7777f42). `setPerspectiveProjection` scaled the records' matrices (mProj: mScreenMatrix, mViewProj,
  the guard view; hence mScreenWorld and mNetMatrix) by `PcFovScale`, but `SetViewportPerspective` built
  `mViewport.mScreen` without it. Every immediate draw projects through that matrix (`screenWorld`: addStrip's board
  trails, wake and ribbons, particles and their focal size, sprites, 3D text, lines, the snow box, the glimmer), so at
  fov +5 they sat 9 % further from the screen centre than the scene (tan 40 / tan 42.5 = 0.915). The trails are drawn
  with Z GEQUAL and the mask plane against the terrain's depth: the player's failed the test and vanished, and the
  other riders' (further from the centre) floated beside their tracks and slid with the camera, as did their spray.
- **Fix** (host/gfx/nullgraphicsman.cpp): `SetViewportPerspective` applies the same factor (`mFovRace ?
  PcFovScale(fov) : 1`) to mScreen's x and y scales. At fov 0 the factor is 1.0f exactly: pictures unchanged.
  Round W1: mFovRace is gone; `SetViewportPerspective` takes one `PcFovScale(fov)` per call (riding cameras only,
  RENDERER3D.md "W1 results") and passes it to setPerspectiveProjection, so the records and the immediate draws
  still take the same factor.
- **Results** (hidden Windows D3D11, Metro (m2), `SSX3_LOCKSTEP=1`, `fps = uncapped`, `SSX3_PACE_STRIP=2600:4`; the
  trail's pixels = |trails on - trails off| > 6 with a scratch switch that skips RenderMultipleBoardTrails; the head
  offset = each trail's newest vertex through screenWorld vs mScreenWorld, PS2 pixels, 6 riders):

  | fov | trail pixels per picture (thousands, 12 pictures) | head offset |
  |---|---|---|
  | 0 (unchanged) | 82 74 70 70 63 58 55 47 38 34 29 24 | 0.06 .. 0.19 (float) |
  | +5, before | 4 in every picture | 4.5 .. 13.7 (147 off screen) |
  | +5, after | 84 75 73 73 68 64 62 55 45 42 36 30 | 0.02 .. 0.10 |
  | +30, before | 8 in every picture | 23 .. 68 (736 off screen) |
  | +30, after | 76 71 72 78 77 78 80 78 73 70 66 60 | 0.01 .. 0.10 |

  The software back end (native, fov +5, tick 2600): 1,478 trail pixels before, 24,869 after.
- **Other projections checked at fov +5 / +30.** Through the records' matrices, so they already agreed: the lens
  halos and the sun (GetOutCode / GetScreenCoord) and their depth samples, the sky (GfxAtEyeClip takes the record's
  clip; the eye it solves does not change when the x and y columns are scaled), the shadow projector passes (records;
  the silhouettes come from the game's SetShadowCharMatrices), the game's culling (ClipBoundBox, GetNetMatrix
  frustums). The score flyouts are 2D. `cRider::updateLOD` reads GetViewportFOV (the PS2's angle): at a wider view it
  picks a finer LOD than the picture needs, as Hor+ does. The front end's 3D (Setup Character's rider, the peak) keeps
  the PS2's view: the real-FE route at fov 0 and +30, frames every 50, identical up to the race. The race's intro NIS
  and the pause (cGame::render frames) are race views and take the setting.
- **Gates** (fork d20c7b80 + J2): native frame dumps every 100 frames byte-identical with d20c7b80 (Metro 43 of 43,
  Snow Jam 43 of 43); J1's strips (2100:6, 2450:6) and 2600:4 at fov 0 identical; classic gate identical (3000 race
  ticks); trap_check 0 (both targets), cc_check 0 fatal, override_check 0, odr_check 0 new.

## 11. The render thread (round R1, 2026-12-05)

DESIGN §4.2.5 step 2; the design, every shared object and the full results are in RENDERTHREAD.md. Setting
`render_thread` (default 1, read at start; `SSX3_RENDER_THREAD`). With `fps` not native a host thread draws and
presents the pictures from the pacer's kept ticks; main copies each tick (as before) into the one of three slots the
render thread cannot hold and publishes it, and pumps the window's events. The frame arenas rotate in fours and the
caches free retired entries three drawn frames later (`GfxPaceKeepFrames`); main waits for the render thread only if
it has not taken the previous tick yet (0 waits in the online race). `fps = native` is unchanged (main draws).

| Hidden, the s0c race, 18 s (run 1 / run 2) | `render_thread = 0` | `render_thread = 1` |
|---|---|---|
| Windows D3D11, uncapped, vsync 0: fps, gap p99 | 391 / 523, 10.6 / 9.3 ms | 531 / 865, 4.8 / 2.5 ms |
| Windows, fps = 120: gap p99 | 14.7 / 13.4 ms | 9.0 / 8.9 ms (the 8.33 ms cadence) |
| Windows, vsync 1 at 240 Hz (3 quiet runs): fps, p99 | 228 / 226 / 225, 7.5 / 8.2 / 8.3 ms | 239 / 239 / 239, 4.4 / 6.2 / 4.3 ms |
| Windows, a rollback on every tick (K = 8): fps, p99 | 344 / 333, 12.6 / 32.7 ms | 530 / 811, 5.7 / 2.6 ms |
| Linux software, uncapped: fps, p99 | 3,314 / 3,219, 3.3 / 3.3 ms | 3,937 / 4,190, 0.47 / 0.47 ms |

The offline gap per tick (§5.4, DESIGN §4.2.2: one gap over 4 ms a tick) is gone: 0.1 a second in run 2. The pictures
at the same tick and alpha (`SSX3_PACE_STRIP`) are byte-identical with the setting on and off, and the race is
unchanged (tick logs, classic gate).

Round FP1 (2026-12-07, RENDERTHREAD.md §14): an `exit()` on another thread (`SSX3_CTL`) stopped the render thread
while main still drew; main then copied a tick past `mTicks` (0xC0000374 in `copyTick`) or restarted the thread.
The stopped pacer now ends main's `EndFrame` at once; test switches `SSX3_PACE_STRESS` and `SSX3_PACE_GUARD`.

## 12. The last gaps: the snow box, the lens flares, the full-screen passes (round F2, 2026-12-07)

With `fps` above native these three were still drawn as the newer tick B (VISUAL_GAPS.md #8). Each is now drawn at
the picture's time, presentation only: the game's state, the rollback set and `fps = native` are unchanged, and each
has a switch (`SSX3_PACE_SNOW=0`, `SSX3_PACE_FLARES=0`, `SSX3_PACE_PASSES=0`: that item as tick B's, read once).

- **The snow box** (particles.cpp `snowBox`; `cSnowFall::render` / `cSnowBox::render`, VU1 chain 5): the flakes fill a
  box around the camera. The box's matrix is its scale times the view with the translation zeroed, and its offset
  (box units, kept in min - 2 .. min) moves against the camera's travel (`updateForCameraPosition`), so a flake stays
  put in the world while the box follows the eye. Tick B's flakes so jumped at each tick while the camera glided. Each
  box is now tagged (`kGfxFxSnow`, `sSnowState`: the box and screen matrices, offset, cell, colour, seeds) and the
  pacer regenerates it per picture (`GfxSnowAt`, `GfxSnowDraw`): the box matrix (the camera's turn) and the cell
  lerped, the offset stepped back by 1 - alpha of its tick step (modulo 1: the wrap), then the native per-flake loop
  (`SnowLoop`, its arithmetic unchanged). Alpha 1 is B's own. A cut (the view turned more than about 25 degrees, the
  box moved over 600 units a tick) or other seeds or box scale draws B's.
- **The lens flares** (`cSunHalo`, visualfx/lensfx): the sun's sprite and its lens elements are 2D sprites at the
  sun's screen point and along the line to the screen centre (`centre + (sun - centre) * mPosition`). Two host-only
  hooks (pc/framerate.cpp): `sun_place` (`cSunHalo_Process`, after `GetScreenCoord`) makes the sun's world point a
  world mark as N8's nametags have (the PS2's screen map: `mScreenScale` / `mScreenOffset`, 640 x 448), and
  `sun_flare` (`cSunHalo::Render`, around the sun's `DrawSprite` and `RenderLens`) tags each sprite (`kGfxFxFlare`)
  with the mark and its factor (1 for the sun, `mPosition` for a lens element). The pacer pairs the sprites by key and
  order and moves each by the sun's shift in the picture times its factor (`MarkShift`).
- **The full-screen passes** (`sGfxPass`): the depth fog's colour and 256-entry table, the screen tint, the light
  glow's settings and the display copy's multiplier (`mPresent`) are per-tick values (the world painter's blend along
  the course). The pacer lerps each pass paired with tick A's (the same kind and rect, in order) at the picture's
  alpha, rounded to GS levels (`LerpPass`); the glow's size stays B's. Their per-pixel work already ran on the
  interpolated picture.
- **The depth samples** (#10): not touched. The flares now move with the picture, but their visibility (the depth
  answers that fade a halo or a flare) is still tick B's, and under `render_thread = 1` timing-dependent: a
  deterministic answer per picture needs a depth read of a picture at alpha 1 for every tick (one that is never
  shown), a change of its own.
- **Debug:** `SSX3_PACE_TRACE` adds to each picture's `F` line the passes as drawn (` qKIND:LEVEL`, the sum of a
  pass's settings, then ` PR,G,B`), the first snow box's flakes 0-7 (` wKEY`, per flake its centre and where its world
  point at tick B shows through the picture's camera) and the first flare sprite (` fKEY x y` and the sun's point
  through the picture's mark); the `[pace]` log line counts the passes lerped per tick. `SSX3_FX_LOG=1` logs the first
  20 suns placed and flares tagged. The scratch scripts `motion.py` (the per-picture steps) and `ftimes.py`
  (`SSX3_PERF_TIMES` percentiles) read them.

### 12.1 Results

Linux lockstep, the classic route (Snow Jam, s0c pads), 6 pictures a tick (`SSX3_PACE_STRIP`); a step is a tracked
object's move from one picture to the next, the median over the strip, within a tick and across one, with its
reference: the object's world point at tick B through the picture's camera.

| Item (frames) | On: step within / across a tick, px (reference) | Switch off |
|---|---|---|
| Snow box (`SSX3_SNOW_TEST=1,1`, 3000-3002), flakes 0-7 | 0.9 / 0.8 (0.8), 1.8 / 1.9 (1.7), 7.5 / 7.7 (7.9), ... : as the camera | 0 within; 5-52 at the tick |
| Natural snow (race 2:20, 12000-12002) | 1.4 / 1.4 (1.6), 2.1 / 2.1 (1.5), 2.3 / 2.3 (2.0) | 0 within; 9-33 at the tick |
| The sun's flare (3000-3002; on screen 2279-3112) | 0.63 / 0.62 (the sun 0.62 / 0.61) | 0 within; 3.64 at the tick |
| Full-screen passes (6371-7292) | each fog entry's step and the tint's at the picture's alpha | at the tick |

On Snow Jam the passes change slowly: the fog table moves at most 171 levels a tick over its 256 entries (about one
level an entry), the tint at most 3; the display copy stays 128. So the lerp moves those one-level steps into the
tick rather than smoothing them. The snow box's flakes that wrap (cross the box's edge) jump to its other side, as on
the PS2 and at native fps (flakes 0 and 3 at 12000).

- **Native fps unchanged:** frame dumps every 100 frames with `fps = native`, fork 1aa78658 against F2: byte-identical
  on the classic route with the snow test (52 of 52) and without it (the sun on screen; 52 of 52).
- **The cost** (Windows D3D11, hidden, the pc profile: uncapped, vsync 0, render thread; the classic route in real
  time with the snow test, race ticks 300-1200 with the sun on screen; base and F2 alternated, 3 runs each; pictures
  a second, p50 / p99 of the picture interval): base 830 / 868 / 1,142, 1.14 / 1.03 / 0.81 ms, 3.84 / 5.12 / 1.60 ms;
  F2 1,170 / 820 / 1,152, 0.77 / 1.20 / 0.79 ms, 2.05 / 2.54 / 1.68 ms. Run-to-run noise dominates; no cost shows.
- **Gates:** classic gate identical at -O0 and -O2 (3,000 race ticks); elf_check checksum OK, hybrid byte-identical;
  trap_check 0; odr_check 5 (the base's, 0 new); override_check 0 findings; cc_check 0 fatal (as the base); pun_check
  the baseline; fmt_check 0 SHORT; layout_check OK; the determinism audit OK (`GfxSnowAt` uses `roundf`, a listed
  presentation call, not `rintf`); a loopback race (Snow Jam, 2 humans, the server's 65 ms, the user client rendered
  with the pc profile and the snow test; 8,914 ticks): 296 hashes checked a client, 0 bad, 0 desyncs, all exits 0.

## 13. Below 60 fps: the game's speed, and the sky in the air (round FP2, 2026-12-07)

A play test on a PC that cannot hold 60 fps: the rider animations on the character select screen and the UI
animations (the menu's snowflakes) run slower below 60 fps; the pre-race cutscene depends on the frame rate (slower
animations and camera moves); high frame rates are fine; the skybox jitters on a jump.

### 13.1 The cause: vblanks lost while main held the baton

Every one of those runs per tick (the UI's `cUIAnimation::updateFrame` from `cUIThing::update`, the FE riders from
`cFERiderManager_update`, the intro's camera and AI states per update): nothing advanced per picture. What slowed was
the tick itself. The host's EE kernel delivers interrupts only at kernel entries (`Deliver` in `KEnter`, and when every
EE thread waits). Main holds the baton, with no kernel entry, while it presents a picture at `fps = native` (a slow
GPU's `Present` blocks) and while it waits for the render thread to take the last tick at `fps` above native (the
fence in `cGfxPaceBackend::publish`: the render thread takes a tick between two pictures). `Deliver` gave one vblank
per entry and dropped the others once it was more than a field late ("don't replay every field"). So every frame
slower than a tick lost ticks: the game ran at the picture rate. On the PS2 the vblank interrupt preempts, the timer
thread caches a pad line per field, and `cAppMan_mainLoop` catches up (one update per cached line, up to
`MaxUpdateSteps` = 12): 60 ticks a second whatever the picture rate. Online races hid it: the net clock's time
dilation (`HostSetVblankRate`) catches the client up once the race has started; the intro (before the start) and the
menus have no such clock.

**The fix** (host/plat/eekernel.c): `Deliver` delivers each field that fell due meanwhile, in turn (INTC 2 then 3, a pad
line each), up to `VBLANK_CATCH_UP` = 8 a delivery (133 ms: pictures down to 7.5 a second keep the game's speed; under
the main loop's 12, so a catch-up plus a line already cached never makes it drop its backlog). Beyond that the rest is
dropped as before (a breakpoint, a long hitch). The timer thread's semaphore counts (max 0x400), so two signals are two
pad lines. Ticks stay fixed-step: only whole vblanks, each one pad line and one update. A PC that holds 60 never has a
field two late, so nothing changes there; lockstep runs (the classic gate) never fall behind their virtual clock.
`HostVblankCaughtUp()` counts the fields delivered late.

**Online, the intro** (round OL3 starts it on the server's go on every client): its clock is the game's ticks, so its
length is 406 ticks (Snow Jam: EventStart 250 + PreEvent 156) on every machine. Before the fix a client below 60 fps
ran it at its picture rate and reached the barrier late; now every client runs it in 6.7 s from the go, whatever it
draws. After the start the net clock's dilation works as before (it has less to catch up).

### 13.2 Test switches

- `SSX3_TEST_PICTURE_MS=MS[:F]` (host/gfx/framepace.cpp `SlowPicture`): from pad frame F (default 0) every picture the
  real back end draws takes at least MS ms (a sleep after its `EndFrame`, under the back end's lock, as a slow
  `Present`): a slow GPU on any PC. Main (native) or the render thread. Not while a module loads (`PlatAppLoading`:
  a loading screen, cheap on a real PC): main holds the baton in the sleep, and when every picture is slower than a
  tick main never waits for one, so the lower priority loaders never run (with the throttle on loading screens too
  the boot's load never ended, before and after the fix).
- `SSX3_RATE_LOG=1` (host/plat/cheats.cpp): once a wall second, the ticks, vblanks (and how many were caught up) and the
  game's frames (renders) in that second, with the FE's top state or the race's game / AI state; and a line at each
  game state change (the intro: game states 1 and 2; the countdown: 3).

### 13.3 Results

Linux, real time, the software back end, hidden; the real-FE route (`s0c_realfe_route_ara1` + `s0c_ride_realfe_ara1`:
title and main menu (FE top state 0), Select Character (9, 12), Select Peak / Event (19, 20), Snow Jam's intro, the
race to race tick 600). Ticks per wall second per state (the game's speed is 59.94); before = fork 1af74c67 + the test
switches, after = + FP2 (2, 3). `n30` / `n45`: `fps = native` with `SSX3_TEST_PICTURE_MS` 33.3 / 22.2 (the user's
default settings: native, and `menu_fps = monitor` on a 60 Hz display is native too); `p45`: `fps` and `menu_fps =
uncapped` (the render thread) with 22.2 ms pictures; `n60`, `p144`, `pun`: native, 144, uncapped, no throttle.

| Run | renders / s | main menu | character select | event select | intro (wall s / ticks) | countdown | race |
|---|---|---|---|---|---|---|---|
| n30 before | 28 | 28.5 | 27.8 / 28.6 | 29.0 / 29.5 | 15.03 / 406 | 6.81 s | 27.6 |
| n30 after | 27-32 | 59.9 | 60.0 / 59.8 | 60.0 / 60.3 | 6.69 / 401 | 3.01 s | 59.9 |
| n45 before | 39-43 | 45.2 | 42.0 / 41.7 | 44.3 / 43.7 | 9.75 / 403 | 4.31 s | 40.8 |
| n45 after | 40-43 | 60.0 | 59.9 / 59.8 | 59.9 / 59.9 | 6.69 / 402 | 3.02 s | 59.9 |
| p45 before | 42-44 (FE) | 43.4 | 44.3 / 42.1 | 43.1 / 43.6 | 6.73 / 403 | 3.00 s | 59.8 |
| p45 after | 43-44 (FE) | 60.0 | 60.0 / 59.8 | 59.9 / 60.0 | 6.66 / 399 | 3.00 s | 59.8 |
| n60, p144, pun before | 60 | 59.9 | 59.9 | 59.9 / 60.0 | 6.77-6.78 / 406 | 3.00 s | 59.9-60.0 |
| n60, p144, pun after | 60 | 59.9 | 59.9 / 60.0 | 59.9 | 6.72-6.76 / 403-405 | 3.00 s | 59.9 |

- The intro's wall length is its ticks / 59.94 at every rate after the fix (6.69 s = 401 ticks); its tick count moves
  by a few with where the route's press lands. The FE's snowflakes and character select's idle loop are UI and model
  animations stepped per update, so their period is their ticks / 59.94: the tick rate above is their speed.
- `p45` before: the race kept 60 ticks (main never waited long at the fence there) but the FE lost a quarter.
- Vblanks caught up over the run (about 160 s): n30 2,070, n45 1,140, p45 729, n60 4 and p144 4 (the loads' hitches),
  pun 0.
- Below 60 at `fps = native` a picture shows every 1-2 ticks (uneven steps, as on any fixed-step game without
  interpolation); `fps = uncapped` (or `monitor`) interpolates between the ticks (§4) and is the smoother choice there.

### 13.4 The sky in the air

At `fps` above native the sky has been composed at the view's eye since round J1 (§10). At `fps = native` (the user's
default on the second PC) it was still the float product of its translation (the camera's position, -1.3e5 .. -2.5e5
on Snow Jam) and the view, which cancel only to a few ulps. A scratch trace (each tick, the sky's vertex 0 through
both products; the classic route, lockstep, native): the sky drawn off its eye by p50 0.04, p90 0.11, max 0.61 PS2
pixels, changing from tick to tick by p50 0.06, p90 0.16, max 0.61 (x3 at 1080p); per second of riding 0.05-0.07 px a
tick on the slope and 0.09-0.16 in the start jump's air (frames 3060-3360, the camera turning). Fix (pcgraphicsman.cpp):
`mRecordAtEye` for the sky at every fps; native pictures change in the sky only. Frames 3150-3189 (the slope after the
start jump), native, lockstep, before / after (crops in the round's scratch): the same race (tick logs identical), and
the top band (the sky's mountains) differs by 0 to 0.89 levels mean per frame (p50 0.25, 3 frames of 40 exact): the
float product's offset, which changes every tick; after, the sky sits at the eye in every picture. Above native it is
unchanged (J1's path).

### 13.5 Not done

- The Windows runs (D3D11 at 45 fps and uncapped in a jump, Windows = Linux on a race, the loopback race with one
  client at 40 fps): queued while WSL's Windows interop was down (2026-12-07); see the round's report.
- Starvation: while every picture is slower than a tick, main never waits for a vblank, so the lower priority EE
  threads (the loaders, the streaming) run only in main's own kernel waits. The test switch shows it on loading
  screens; a real PC's loading screens are cheap. Letting main give the baton up while a picture blocks (as the PS2's
  GS draws while the EE waits) is the fix if a slow PC shows long loads. *Done in round FP3 (section 14): a slow
  PC's loads did stall the determinism kit.*

## 14. A slow PC's loads: main draws without the baton (round FP3, 2026-12-07)

The determinism kit on the second PC (Ryzen 5 3600, bundle of fork b9ba0e2b): the lockstep run passed, the real-time
run sat at race tick 0 for 59 hours until it was stopped.

### 14.1 What the stall was

- **Not a hang, not a desync.** A Linux real-time run of b9ba0e2b along the kit's route with its two Crosses taken out
  has hashes identical to the second PC's in all 58 groups (`rand.bx` too) over all 419 lines, and stops in the same
  place: game state 2 (the pre-race "press X" prompt), AI state 3, race tick 0. The game waits for Cross there and the
  AI does not tick, so no more hashes. A thread dump in that state: every EE thread waits on a semaphore, main runs.
- **Why the Crosses missed:** the route is indexed by pad frames (vblanks). Its Crosses at pad frames 1900 (skip the
  fly-by) and 2050 (answer the prompt) came while that PC still loaded the race, about 300 vblanks later than at 60
  fps: the fly-by played whole (419 ticks) and nobody answered the prompt. A Cross moved to pad frame 2400 goes on.
- **Why the load was long:** section 13.5's starvation. The loader (thread 3, `cPS2ExecutionMan_runLoaderThread`,
  priority 101) is below main (100); while every picture is slower than a tick main never waits for a vblank, so the
  loader runs only in main's own kernel waits. With slow pictures on the loading screens too (66.7 ms, the test switch
  below) the race's load never ended; a dump: thread 3 READY, main RUN. And the slow picture held the back end's lock
  through `Present`, so the loader's texture uploads (`CreateTexture`, the same lock) went one per picture: with the
  picture's sleep moved outside the lock (an experiment) a load at 15 fps took as long as at 60.

### 14.2 The fix

- **Main draws without the baton** (host/plat/eekernel.c `HostGsWaitBegin` / `HostGsWaitEnd`, called by
  host/gfx/framepace.cpp around a native picture, a paced own picture and the render thread's fence). Main waits
  (`WAIT_GS`), the best ready EE thread takes the baton, and with none ready an idler host thread (`IdlerMain`) keeps
  the interrupts on time (vblanks, the alarms of `THREAD_yieldticks` that pace the loader, the sound) until a thread is
  ready. At the picture's end main is ready again; it outranks the loader and takes the baton back at the loader's
  next kernel entry, as every preemption here. Faithful: on the PS2 main waits for the GS in a kernel wait while the
  lower threads run. Main draws only from the draw list under the back end's lock; `Drop` takes that lock too (an EE
  thread may now free what main's picture points into: `~cPCBezierMan` -> `GfxPaceDrop`).
- **Uploads first** (`cGfxPaceBackend::giveWay`): before a picture slower than a tick, main lets the EE threads'
  back-end calls go first (one waits for the lock, or one ran in the last 2 ms), up to half the last picture.
- **Not in lockstep** (a picture costs no virtual time: the classic gate's scheduling is unchanged), nor off main,
  nested or in a handler. Ticks stay fixed-step (section 13's catch-up); with the fix the idler delivers the vblanks
  on time, so the race's catch-ups drop (8 fps: 2,543 fields caught up in a 47 s race before, 1 after).
- **The kit** (tools/online/make_test_bundle.sh): the real-time run sets `SSX3_PAD_SCRIPT_HOLD=loads`, and kit.ps1
  stops a run after 30 minutes. Module swaps step once per main-loop pass, so a race load at 8 fps still takes about 160
  vblanks more than at 60 (faithful: the PS2 steps them per pass too); the hold keeps the route's presses in the same
  game states anyway. The lockstep run is unchanged.

Test switches: `SSX3_TEST_PICTURE_LOADS=1` (with `SSX3_TEST_PICTURE_MS`: loading screens slow too, as a slow GPU's
are); `SSX3_PAD_SCRIPT_HOLD=loads` (host/plat/input.c: the pad script's frame stands still while a module loads and
no scripted input is under way); `SSX3_GS_WAIT=0` (main keeps the baton while it draws: the old behaviour);
`SSX3_RATE_LOG=1` now adds the pictures drawn without the baton, the pad frame of each game state change, each load
state change, and the race's frames with the stream paused or not ready.

### 14.3 Results (Linux -O0, the kit's route, real time, slow pictures on every screen, the hold on)

| pictures | race load (wall) | race: ticks/s | frames/s | caught up | stream paused / not ready | to tick 3000 |
|---|---|---|---|---|---|---|
| 60 fps | 0.94 s | 59.85 | 59.7 | 7 | 0 / 0 | yes |
| 30 (33.3 ms) | 1.80 s | 59.95 | 25.7 | 1 | 0 / 0 | yes |
| 15 (66.7 ms) | 2.74 s | 59.95 | 13.3 | 2 | 0 / 0 | yes |
| 8 (125 ms) | 4.48 s | 59.94 | 7.4 | 1 | 0 / 0 | yes |

Before the fix (`SSX3_GS_WAIT=0`) at 15: the race's load never ended. Without the hold the route still passes at 15
and 30 (the fix's load ends in time: Crosses at the right states); at 8 the module swaps alone overrun the route's
Crosses. Each run against the same build's lockstep run (`compare_runs.py --realtime --all`): identical from the
countdown on but for `r3.ground` at race ticks 0-12, the known intro-length difference (online/COVERAGE.md 5; the
same at 60 fps on b9ba0e2b). Two real-time runs at 60 identical in every group; two at 30 identical but `rand.bx`
(presentation draws per picture).

Gates: lockstep hashes of the fix byte-identical to the base's (3,337 ticks; the build line aside); classic gate -O0 and
-O2 identical; Windows -O2 lockstep = Linux -O0 (ticks.txt identical; hashes but `rand.bx` from race tick 1255, as
before); elf_check OK; trap 0, odr 4 (baseline), override 0 findings, fmt 0 SHORT, pun and cc counts as the base's;
layout OK (Linux 9.5 MB, Windows 11.4 MB below the arena).

### 14.4 Not done

- The loopback online race with a client at 15 fps: it takes three game processes (a server, two clients) and the
  round's cap was two. Online goes through the same picture path (not lockstep), so it gets the fix.
- Lockstep under CPU load (the classic gate failed once at race tick 2034 while other rounds loaded the CPU): five runs
  each of -O0 and -O2 under 32 burners were identical, and so were the kernel counters; stopped by the user, a todo.
