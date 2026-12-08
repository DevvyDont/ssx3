<!-- Published copy of the working note port/RENDERTHREAD.md (privacy-scrubbed and regenerated): do not edit it here. -->

# The render thread: pictures never wait for the simulation (round R1, 2026-12-05)

DESIGN.md §4.2.5 step 2. Host only (host/gfx, host/plat); the PS2 build and `src/` are untouched. The setting:
`render_thread` in settings.ini (`SSX3_RENDER_THREAD`), read once at start.

## 1. What changes

Before (FRAMERATE.md §4, §8): with `fps` not native, the pacer (host/gfx/framepace.cpp) copies each tick's frame at
`EndFrame` and the **main thread** (EE thread 1, the window's owner) draws the interpolated pictures while it waits for
the next tick (`sHostPresenter`, eekernel.c `IdleWait` / `Reschedule`). A picture starts only if it ends before the
next vblank, so the tick itself (update + the game's render, 2-4 ms) and any rollback or load on main are stretches
with no picture: about 60 gaps over 4 ms a second offline, longer with rollbacks (DESIGN §4.2.2).

With `render_thread = 1`: a host thread (not an EE thread: it never runs game code, never takes the baton or the
kernel lock) draws and presents the pictures. Main only copies the tick's frame and hands it over. Pictures continue
while main runs the tick, a rollback's re-simulation or a load. `fps = native` keeps today's path whatever the setting
(one picture per tick, drawn by main at the tick's end): the classic gate's mode is unchanged by construction.

| | `render_thread = 0` (today) | `render_thread = 1` |
|---|---|---|
| `fps = native` | main draws each tick's frame | the same (the render thread idles) |
| `fps` not native | main draws pictures in its waits (`sHostPresenter`) | the render thread draws them; main installs no presenter |
| SDL event pump | main (the back end's `EndFrame`, the vblank pump) | main (the pacer's `EndFrame`, the vblank pump); the render thread never pumps |

## 2. The hand-over per tick

Main, in the pacer's `EndFrame(n)` (the end of `cPCGraphicsMan::DrawFrame` for drawn frame n):

1. **Fence**: wait until the render thread has taken publication n-1 (normally already true: it takes each one
   within a picture; main waits only in lockstep fast-forward or when the render thread was blocked a whole tick).
2. Copy the frame (vertices, draws, records, views, passes, depth reads, projections, effects; ~1.1 MB) into the one
   slot of three that is neither of the two latest publications. Nobody reads that slot.
3. Under the hand-over lock: the slot's tick data (submit time, vblank count, the vblank period, the pacing values of
   this tick: interval, vsync, smoothing), then publication n = (that slot, the previous newest). Signal the thread.
4. Pump the window's events (`PlatWindowPump`: the back end's `EndFrame` now runs on the render thread, where the pump
   does nothing).

The render thread, at its next loop turn (between pictures, or woken from its wait by the signal): **takes** the
publication (restores its old newer tick's own values, then `match()` pairs the two ticks: views, records, the
immediate draws' partners), then draws pictures from that pair on its cadence until the next one comes.

What is not handed over: textures (uploaded by the EE threads straight into the back end under its lock, §4), the
depth answers (§5), the settings (read where they are used).

## 3. Lifetimes: three slots, four frame arenas, three retire lists

The kept ticks point into host memory the game's render fills and frees: the frame arena (skinned vertices, lit
colours, patch grids, shadow meshes: `GfxFrameAlloc`), the model / character caches' meshes and colours, the Bezier
cache's grids. Single-threaded (F1), the pair shown after `EndFrame(n)` is (n-1, n): three arenas in rotation and the
caches freeing what was retired two drawn frames earlier are enough.

With the render thread, main publishes n and moves on while the render thread may still draw from (n-2, n-1) until it
takes n. So each lifetime is one drawn frame longer when `render_thread = 1` (and the pacer has paced):

| Object | Owner | Freed / reused | Rule |
|---|---|---|---|
| Tick slots `mTicks[3]` | the pacer | main writes only the slot outside the two latest publications | with the fence, the render thread's pair is the latest two publications or older-by-one, never the written slot |
| Frame arenas | charcache.cpp `gArenas[4]` | `GfxFrameArenaReset` after drawn frame n turns to the arena of frame n-3 | the fence at `EndFrame(n)` guarantees the render thread holds (n-2, n-1) or newer |
| Model / colour cache entries | modelcache.cpp, a third old list | retired in frame period r, freed at `EndFrame` of drawn frame r+3 | as above |
| Character cache parts | charcache.cpp, likewise | r+3 | as above |
| Bezier grids | bezierman.cpp, likewise | r+3 | as above |
| A cache freed whole (`~cPCBezierMan`) | `GfxPaceDrop` | at once | the drop is synchronous: main asks, the render thread finishes its picture, forgets its pair, answers |
| Re-simulated (discarded) renders | `GfxFrameArenaDiscard` | the current arena, not turned | never one of the kept frames' arenas (4 in rotation) |

The game heap and the rollback set are never read by the render thread: records hold only host pointers (the frame
arena, the caches) and ids (`mSource` is for logs only; `cPCGridMesh` copies its vertices into the frame arena, N0E).
A restore therefore cannot move memory under a picture.

## 4. The back end: one lock, the render thread gives way

The real back end (D3D11 or software, or the tee) is one object used from two sides: the render thread (`BeginFrame` /
`Draw` / `EndFrame` of each picture) and the EE threads (`CreateTexture`, `DestroyTexture`, `CreateTarget`,
`CreateReplacement`: the loader and main). Every call holds the pacer's back-end lock (`cGfxPaceBackend::Lock`, as
F1). The render thread gives way as main did: it starts no picture while an EE thread waits for the lock or has used
the back end in the last ~2 ms, except that each newly taken tick gets at least one picture (as F1's "the tick's own
picture" when main never waited), so a load's stream of uploads cannot freeze the window. An upload waits at most one
picture (~1 ms) for the lock.

Textures destroyed while a kept tick still names them: as before (the back end draws a missing id untextured for a
picture or two; an id reused at once shows the new texture), unchanged by the thread.

## 5. Depth answers (lens flares, halos)

`ZSampleResult` is called by the game's render (main) for each halo. It no longer takes the back-end lock: both back
ends keep their answer table under a small lock of its own (`mZLock`), written by the picture that read the depth
(render thread) and read by main. So main never waits for a picture to ask. Which picture's answer the game reads
depends on picture timing with either setting (presentation only, outside the state hash; ROLLBACK.md §12.4).

## 6. The window: SDL pump, size, fullscreen, minimise, device lost

- **SDL**: every SDL window call stays on the window's thread (main): the event pump, `ApplyWindow`, Alt+Enter,
  scripted resize / focus / fullscreen (`SSX3_WINDOW_RESIZE` etc.). The render thread reads the window's pixel size and
  refresh rate from values main caches at each pump (window.c `PlatWindowPixelSize` / `PlatWindowRefreshRate` off the
  owner thread).
- **Resize / fullscreen**: the back end sees the new size at its next picture and resizes the swap chain itself
  (`ResizeBuffers` on the render thread, which owns the device context). SDL's fullscreen is a window style or a
  display mode change (not DXGI's exclusive mode: `DXGI_MWA_NO_ALT_ENTER`), so no DXGI call sends the window a message
  while main waits for the render thread.
- **Minimised**: the size is 0 x 0; `present` returns before drawing to the window (as before) and the cadence goes
  on; the pacer keeps taking ticks.
- **Device lost**: as before (Present's failure logged once; no recovery). Unchanged by the thread.
- **Swap chain changes** (the pacer starting, `vsync` changes): on the render thread at its next picture, as before.

## 7. Overlay, dev console, perf overlay, frame dumps

- The 2D overlay state (`sGfxDrawList::mOverlayState`) is computed by main and copied with the tick.
- The dev console is drawn by the back end from `PlatConsoleView`, a copy taken under the console's own lock (main
  edits it in the pump, any thread logs into it).
- The perf overlay reads `PlatPerfView` (a copy). `PlatPerfPresented` / `PlatPerfGpuTime` / `PlatPerfDisplayWait`
  (render thread) and `PlatPerfGameFrame` (main) share the measuring window: they take perf.c's window lock. The
  render thread's pictures count as presenter time (`PlatPerfPresenterBegin` / `End`), so CPU TIME stays the work per
  picture of both threads together.
- Frame dumps (`SSX3_FRAME_DIR`) are written by the back end on the render thread, named as before by the tick and
  the picture since it (`frame_NNNNNN_KK.png`); `SSX3_PACE_STRIP=F:N` draws its N pictures at alpha 1/N .. 1 right
  after taking ticks F..F+2, so the same instants can be compared with the setting on and off.

## 8. Rollbacks, loads, live changes

- **Rollback**: re-simulated frames drop their render (no back-end call, no publication, the arena not turned). The
  render thread keeps drawing the last two published ticks, interpolated by the time since the newer one came
  (clamped at alpha 1: it holds the newer tick once the next is late). After the rollback main publishes the corrected
  tick as usual.
- **Loads**: main may not publish for seconds; the render thread draws the newest tick (alpha 1), at its cadence,
  giving way to uploads (§4).
- **`fps` changed live** (round O2): to native, main asks the render thread to drop its pair (synchronous) and draws
  each tick itself; back to paced, publications resume. `render_thread` itself is read once at start (changing it
  needs a restart: the lifetimes in §3 are fixed when the caches first keep).
- **Focus lost** (`background_fps`): the tick's pacing values carry the interval; the render thread keeps to it.

## 9. Shutdown

`exit()` (the window closed, `SSX3_CTL` exit, a race-over exit) runs the atexit handler registered when the thread
starts (so it runs before the earlier ones: the log's, the window's gap report): it asks the thread to stop, waits for
its current picture to end (at most 0.5 s) and joins it. A fatal error on the render thread itself exits without
joining.

Round FP1 (§14): the pacer then stays stopped. `exit()` may run on another thread (`SSX3_CTL`'s exit runs on the
CTL thread) while main still runs the game; main's next `EndFrame` returns at once (no copy, no picture, no pump)
instead of taking the single-threaded path with the render thread's slots.

## 10. Every shared object

| Object | Written by | Read by | Rule |
|---|---|---|---|
| `mTicks[3]` (tick copies) | main (the free slot); render thread (its newer slot's lerped views / matrices, restored at take) | render thread | §3 |
| Publication (`mPubNewer`, `mPubOlder`, `mPubSeq`), the tick's pacing values | main | render thread | the hand-over lock `mHand` |
| `mTakenSeq`, `mDropReq`, `mStop` | render thread / main | both | `mHand` + its condition variable |
| Lerp state (`mRecords`, `mViews`, `mOut`, the FX pairing, `mPic`, `mSaves`, the hash), `mHave`, the cadence, the cost estimate, the trace / log counters | render thread | render thread | owned (checked with `SSX3_RT_CHECK=1`) |
| The real back end | render thread (pictures), EE threads (uploads) | | the back-end lock `mMutex`; give way (§4) |
| Depth answers | render thread | main | the back end's `mZLock` (§5) |
| Frame arenas, cache retire lists | main | render thread | §3 (fence + one more frame) |
| Window size / refresh rate | main (cached at each pump) | render thread | single words, read relaxed |
| Settings (`PlatSetting`) | main (console, options menu) | both | fixed arrays: a reader sees the old or the new value |
| Perf window (`gWin`, `gFrames`) | both | both | perf.c's window lock (§7) |
| Console lines | any thread | render thread (a copy) | the console's lock |

## 11. Checks: `SSX3_RT_CHECK=1`

- The render-side state is used by the render thread only, the copy by the EE main thread only (thread ids).
- Main's write slot is never in the render thread's pair (checked under `mHand`).
- The older tick of the pair does not change while it is held: its arrays' hash at take is checked after every
  picture.
- Released memory is poisoned (the frame arena at reset, the caches' retired entries at free: bytes 0xDB), and after
  every picture the render thread checks that no record of its pair points at poisoned memory (mesh vertices,
  colours, patch grids).

A violation is fatal (`HostFatal` with the rule's name).

## 12. Where it is

| Piece | Where |
|---|---|
| The setting | host/plat/settings.c `render_thread` (default 1), framepace.cpp `RenderThreadWanted` |
| The thread, the hand-over, the fence, the drop, the stop | host/gfx/framepace.cpp `startThread`, `publish`, `take`, `picture`, `RenderLoop`, `dropSync`, `StopThread` |
| Lifetimes | framepace.h `GfxPaceKeepFrames` (0 / 2 / 3); charcache.cpp (4 frame arenas, the character cache), modelcache.cpp, bezierman.cpp (`~cPCBezierMan` drops the pacer's ticks first now) |
| Checks | framepace.cpp `checkRender`, `checkPicture`, `CheckFree`; `GfxPacePoison` in the caches and the arena |
| Test switches (FP1, §14.4) | framepace.cpp `Stress`; `GuardCheck`, `GuardList`, `guardRender`, `GuardHeaps` |
| Depth answers | d3d11backend.cpp `storeZResult` / `ZSampleResult`, swpasses.cpp: `gZLock` |
| Window values | host/plat/window.c `PlatWindowPixelSize` / `PlatWindowRefreshRate` (cached at each pump for other threads) |
| Perf window | host/plat/perf.c `gWinLock` |

## 13. Results (fork d1e6b272 + R1; hidden runs on the test PC, 2026-12-05)

The route: the classic gate's (s0c: the debug front end to the Snow Jam race, ridden by the pad script), real time,
`SSX3_PACE_TRACE`; statistics over 1,100 race ticks (18 s, race ticks 250-1,350). Windows: D3D11 at 1280 x 720
(hidden), the defaults (MSAA 4); Linux: the software back end (it rasterizes only the frames it dumps, so a picture
there is the pacer's own work). Two runs per cell (run 1 / run 2); run 1 of Windows went while other rounds' builds and
races ran on the same PC (its fps is lower in every cell), run 2 on a quieter machine. "Off" = `render_thread = 0`
(today's path), "on" = 1.

### 13.1 Offline

| Windows D3D11 | fps off -> on | gap p99 ms off -> on | p99.9 | gaps > 4 ms per s |
|---|---|---|---|---|
| uncapped, vsync 0 | 391 / 523 -> 531 / 865 | 10.63 / 9.26 -> 4.79 / 2.52 | 12.1 / 13.6 -> 6.2 / 3.8 | 64 / 62 -> 16 / 0.1 |
| fps = 120, vsync 0 | 120 / 120 -> 120 / 120 | 14.68 / 13.35 -> 8.96 / 8.93 | 15.5 / 14.7 -> 9.5 / 9.8 | (every gap is 8.3 ms) |
| uncapped, vsync 1 (240 Hz), 3 runs on a quiet PC | 228 / 226 / 225 -> 239 / 239 / 239 | 7.53 / 8.23 / 8.32 -> 4.40 / 6.15 / 4.28 | 8.3 / 10.5 / 10.3 -> 8.3 / 8.3 / 8.4 | |

| Linux software | fps off -> on | gap p99 ms off -> on | p99.9 | gaps > 4 ms per s |
|---|---|---|---|---|
| uncapped | 3,314 / 3,219 -> 3,937 / 4,190 | 3.30 / 3.30 -> 0.47 / 0.47 | 5.3 / 6.9 -> 0.70 / 0.64 | 17 / 16 -> 0 / 0 |
| fps = 120 | 118 / 120 -> 120 / 120 | 16.12 / 13.07 -> 8.57 / 8.54 | 26.9 / 14.9 -> 8.7 / 8.6 | |

- **The per-tick gap is gone.** Off, about 60 gaps a second over 4 ms (one per tick: the tick on main, 2-3 ms, plus
  the picture that could not start before it). On, the remaining long gaps are pictures that themselves took long
  (on Windows a picture costs 1.6 ms p50, 2.8 ms p90 of CPU at -O0: every gap over 4 ms in the run-1 trace began with
  a picture over 2.4 ms); in run 2, 0.1 a second.
- **vsync 1**: one picture per refresh (240 a second, p99 one refresh but now and then two) where off missed a refresh
  whenever the tick fell on it. The matrix's first vsync run (196 -> 183 fps, p99 8.9 -> 12.5 ms) went while the PC was
  loaded; the three quiet reruns above show no regression (fence waits 0, 1 of 0.14 ms, 0).
- **At a cap** the pictures keep the cadence exactly (8.33 ms; p99 8.9 against 13-15 ms off, where a picture due
  during the tick waited for it).

### 13.2 A rollback on every tick (`SSX3_SYNCTEST`, real time, uncapped, vsync 0)

| Windows D3D11 | fps off -> on | ratio to offline (same run) off -> on | gap p99 ms off -> on | p99.9 | gaps > 25 ms |
|---|---|---|---|---|---|
| K = 4 | 327 / 604 -> 560 / 858 | 0.84 / 1.15 -> 1.05 / 0.99 | 12.30 / 8.54 -> 4.88 / 2.67 | 16.4 / 10.6 -> 9.2 / 3.6 | 0 / 0 -> 0 / 0 |
| K = 8 | 344 / 333 -> 530 / 811 | 0.88 / 0.64 -> 1.00 / 0.94 | 12.61 / 32.70 -> 5.74 / 2.56 | 15.4 / 50.2 -> 8.2 / 3.5 | 1 / 124 -> 0 / 0 |

| Linux software | fps off -> on | ratio off -> on | gap p99 ms off -> on | p99.9 | gaps > 25 ms |
|---|---|---|---|---|---|
| K = 4 | 2,138 / 2,138 -> 3,796 / 4,031 | 0.65 / 0.66 -> 0.96 / 0.96 | 7.93 / 7.96 -> 0.56 / 0.50 | 12.7 / 11.9 -> 0.92 / 0.68 | 3 / 0 -> 0 / 0 |
| K = 8 | 2,112 / 1,779 -> 3,992 / 3,900 | 0.64 / 0.55 -> 1.01 / 0.93 | 8.82 / 9.81 -> 0.46 / 0.52 | 13.3 / 15.6 -> 0.65 / 0.72 | 0 / 19 -> 0 / 0 |

DESIGN §4.2.1's targets (online >= 0.90x offline fps, p99 within +1 ms) hold under a rollback on every tick with the
render thread: K = 8 run 2, 0.94x and p99 +0.04 ms; K = 4, 0.99x and +0.15 ms. Off, K = 8 run 2 fell to 0.64x with p99
+23 ms (the rollback's work in one block on main, DESIGN §4.2.2).

### 13.3 The online loopback race (lat 100, jit 10, loss 2; `ssx3_online.bat` pick 3, hidden, scripted)

The user's client (slot 0) against the hidden server and the scripted second rider, Snow Jam (2 humans + 4 AI),
`fps = uncapped`, `vsync = 0`, no perf log (with `SSX3_PERF_LOG` the client's log lines, written through cmd.exe to a
file on the WSL disk, take ~120 ms each: on the render thread they stall the pictures, off they stall main). Two runs
each, alternating. "Race": 1,100 ticks round the middle of the race; "whole": the front end at `menu_fps`, the connect,
the load and the race (~290 s).

| Client, run 1 / run 2 | fps off -> on | gap p99 ms off -> on | gaps > 4 ms per s | gaps > 25 ms (max ms) |
|---|---|---|---|---|
| Race | 741 / 804 -> 889 / 965 | 5.88 / 5.54 -> 2.90 / 2.38 | 52 / 46 -> 1.7 / 0.6 | 0 / 0 -> 0 / 0 |
| Whole | 641 / 646 -> 807 / 841 | 7.26 / 7.08 -> 4.17 / 4.17 | 57 / 57 -> 12 / 12 | 21 (408) / 29 (402) -> 2 (72) / 1 (26) |

- Fence waits (main waiting for the render thread to take the previous tick): 0 and 1 (0.30 ms) in ~16,000 ticks.
- The loopback's rollbacks are modest (run 2: 197 rollbacks in 1,522 ticks of the slot's input, mean depth 7.7): the
  sync test (§13.2) is the heavy case.
- The remaining long gaps "on" are in the front end and the load (the render thread gives way to the loader's
  uploads, §4) and one long picture in the race (52 ms, run 1).

### 13.4 Identity and gates

- **Pictures**: Linux, lockstep, `fps = uncapped`, `SSX3_PACE_STRIP=3000:4` (frame 3000's four pictures at alpha 1/4 ..
  1): the four PNGs are byte-identical with `render_thread` 0 and 1, and so is the frame record (`frame_003000.txt`).
  Windows D3D11, the same runs: two `render_thread = 0` runs give byte-identical pictures (in lockstep main draws
  only at fixed points), but `render_thread = 1` differs from them and between its own two runs, by at most 7 levels per
  channel over most of the picture. The cause is upstream of the back end: the software rasterizer fed the very same
  draw lists (`SSX3_FRAME_DIR_SW`) differs too, while the frame's records (`frame_003000.txt`) are identical. The
  likely cause (not yet proven): the lights' halos and lens flares integrate the depth answers of the pictures drawn before (§5; ROLLBACK.md §12.4), and
  the render thread draws its in-between pictures at real-time instants, so the halos (and the light glow spread from
  them) depend on timing. That is presentation only, as with `render_thread = 0` in real time; on Linux, where the
  software back end answers depth reads only from the dumped frames, the pictures are byte-identical.
- **The race**: the tick logs of those two runs are identical (1,000 race ticks). `classic_check` (the gate's setup:
  `fps = native`, so the thread never starts) identical, 3,000 race ticks. The gate's route at `fps = uncapped` (lockstep,
  classic) with `render_thread` 0 and 1: both identical to the gate's reference.
- Gates (the final build, fork d1e6b272 + the patch): `classic_check` identical (3,000 race ticks); the determinism
  audit OK (Linux, win32: 0 findings); trap_check 0 (both targets); cc_check 0 fatal; override_check 0 findings;
  odr_check 0 new (4, the baseline's).

### 13.5 Stress with the checks on (`SSX3_RT_CHECK=1`)

The final build, whole races (4,400 race ticks, ~110 s each, real time, uncapped unless said; the front end, the
load and the race), every check of §11 on: the thread-ownership asserts, the write-slot check, the older tick's hash
after every picture, poisoned frees with the records' pointers scanned after every picture, and `CheckFree`.

| Run | Where | Check failures | Fence waits |
|---|---|---|---|
| a resize to 800 x 450 mid-race (`SSX3_WINDOW_RESIZE=2600:800x450`) | Windows D3D11 | 0 | 0 in 6,623 ticks |
| focus lost mid-race (`SSX3_WINDOW_FOCUS=2700:0`: `background_fps`, main draws from there, the thread idles) | Windows | 0 | 0 |
| `SSX3_SYNCTEST=8` + a resize to 1600 x 900 | Windows | 0 | 0 |
| vsync 1 | Windows | 0 | 0 |
| `SSX3_SYNCTEST=8` | Linux software | 0 | 0 in 4,723 ticks |
| `SSX3_SYNCTEST=4`, a frame dumped every 200 ticks (61 PNGs) | Linux software | 0 | 24 (4.1 s; at most 407 ms) |

All six ended with the race's last tick, 0 sync-test failures and the thread joined at exit. The 24 waits of the last
row are the frame dumps: the software back end rasterizes and encodes a 1920 x 1080 PNG (~170-400 ms at -O0) inside the
picture, and main waits for the next hand-over. With `render_thread = 0` main does the same work itself; it is a debug
path. The online runs of §13.3 are the long-race case with loads between the menus and the race (0 and 1 fence waits).
Not covered: a real minimise / alt-tab on a visible window (the runs are hidden; `SSX3_WINDOW_FOCUS` simulates the focus
change), and a second race after the first (the scripted routes ride one).

## 14. Round FP1 (2026-12-07): the heap corruption at exit (0xC0000374 in `copyTick`)

### 14.1 Seen

Round QK1, Windows -O2, `hub_check.sh --profile pc --showoff 11` (an online Showoff at Super Pipe; the pc profile:
`fps = uncapped`, `render_thread = 1`): the rendered client wrote a crash report, `exception 0xC0000374`
(STATUS_HEAP_CORRUPTION) in `cGfxPaceBackend::copyTick` (`CopyArray`'s realloc). Its log puts it at the run's end, not
in the race: `SSX3_CTL: exit` (hub_check's stop, 5 s into race 2), `render thread: stopped`, then the crash; the
process still exited 0 (the CTL thread's `exit(0)` ended it). The same settings on the base exe were clean once: the
crash depends on timing and on the slot the render thread held (below).

### 14.2 The cause: main runs on after the render thread's stop

- `SSX3_CTL`'s `exit` calls `exit(0)` on the CTL thread (eekernel.c `CtlThread`); main goes on running the game while
  the atexit handlers run. `StopAtExit` (§9) stopped the render thread and set `mThreadOn = 0`.
- Main's next `EndFrame` (within a tick) therefore took the single-threaded path, `render_thread = 0`'s: `mOlder =
  mNewer; mNewer ^= 1` toggles two slots, 0 and 1, but the render thread rotates three (§2, §3).
- **Newer tick in slot 2:** main copied the tick into `mTicks[3]`, one past the array. Its "arrays" are the members
  after `mTicks` (`mVertices` reads `mNewer`, now 3; `mMaxVertices` reads `mHave`), and `CopyArray` grew them:
  `realloc((void*)3, ...)`. Windows' heap reports a corruption (0xC0000374, the crash of 14.1, `esi` 2 in its
  registers); on Linux glibc faults in realloc (SIGSEGV; backtrace `realloc <- Reserve <- EndFrame <- cGame_render <-
  cAppMan_mainLoop`).
- **Newer tick in slot 0 or 1:** main copied the tick, drew a picture itself and restarted the render thread
  (`startThread`, which registered another `StopAtExit`, which stopped it again): an exit that loops. One Linux run
  logged 595 stops and restarts in 400 s, until its timeout.
- So: not a race on the tick copies' arrays during play, and not an overrun elsewhere that `copyTick` only noticed
  (the brief's suspects 1-3; the stress runs of 14.4 found none). Only an `exit()` on a thread other than main reaches
  it: `SSX3_CTL` (every hub_check and scripted run ends this way), a SIGTERM handler on Linux. The window close, the
  race-over exit and `SSX3_EXIT_TICK` call `exit()` on main, which then draws no more.
- Earlier sightings, likely the same (not checked: their logs are gone): hub_check's "a crash report without a
  minidump (an exception at exit?)" notes (online/SESSION.md 26.6).

### 14.3 The fix (host/gfx/framepace.cpp)

- `StopThread` leaves `mThreadOn` at 1 (main stays on the hand-over's slots; a second call returns at once).
- `EndFrame` returns at once once the pacer is stopped (`mStop`): no copy, no picture, no pump while the process
  exits. A main thread waiting in the fence or a drop is released by `mStopped` as before.
- `~cGfxPaceBackend` clears `gPacer` (`StopAtExit` and `GfxPaceDrop` never reach a freed pacer).

### 14.4 How to reproduce, and the results

Test switches (off by default; host/gfx/framepace.cpp, read when the pacer is made):
- `SSX3_PACE_STRESS=US`: a random pause of up to US microseconds on about half the calls at the hand-over's windows
  (main: before the fence, between the fence and its copy, after the copy; the render thread: after taking a tick,
  before a picture, before the back-end lock, between loop turns), and at exit a 100 ms hold after the stop, so a main
  thread still drawing meets the stopped pacer every time.
- `SSX3_PACE_GUARD=1`: 32 guard bytes (0xA7) after every array the pacer grows (the three slots' nine arrays, the
  render side's fifteen), checked by main on the slot it writes (before and after its copy) and by the drawing thread
  on its pair and its own arrays after each picture; main's slot index past `mTicks` is fatal with a message. `=2`
  (Windows): every heap of the process walked (`HeapValidate`) at each of those points; a damaged heap is fatal and
  names the last walk that passed (the damage was done in between).
- The `render thread: stopped` line names the slot of the newer tick.

The runs: the scratch runners of round FP1 (not in tools/): the pc profile's settings (a copy of hub_check.sh's, in
a scratch settings.ini), hidden, real time, audio null, the Showoff at Super Pipe offline (its race descriptor from
the hub's race, `SSX3_RACE`, both slots from hub_check's forward ride), `SSX3_CTL` exit 2-20 s into the race. Linux:
the software back end; Windows: D3D11. -O2; "before" = the fork with the test switches only, "after" = with the fix.

| Runs (`SSX3_PACE_STRESS=300` in each) | Before | After |
|---|---|---|
| Linux, 9 runs | 4 SIGSEGV in realloc (slot 2 each); 5 exits loop 166-169 s (slot 0, 1) | 9 clean, exits 8-23 s |
| Linux, `GUARD=1` (after: + `RT_CHECK`), 6 runs | 6 exits loop (slot 0, 1; to 1,734 restarts); 0 guard hits | 6 clean |
| Windows, 9 runs | 5 x 0xC0000374 in `copyTick` (slot 2 each: QK1's crash); 4 restarts at exit | 9 clean |
| Windows, `SSX3_PACE_GUARD=2`, `SSX3_RT_CHECK=1`, 9 runs | | 9 clean: no guard, heap or check failure (1 in slot 2) |
| hub_check pc profile, Showoff 11 | PASS; slot 0: restarted at exit | PASS (+ `GUARD=2`, `RT_CHECK`); slot 2 |

- **Suspects 1-3 (a race on the tick copies, an overrun earlier in the frame, a count past its array):** none found.
  With the stress pauses widening every hand-over window, the guard bytes checked after every picture and at each
  copy, the process heap walked at the same points (Windows) and `SSX3_RT_CHECK`'s ownership checks, 34 runs after
  the fix (Linux 15, Windows 18, hub_check 1) and 25 before it (up to their exit) report nothing; every failure
  before the fix came after `render thread: stopped`.
- `SSX3_PACE_GUARD=2` first walked every heap of the process (`GetProcessHeaps`): 4 of 9 runs then failed inside
  `HeapValidate` itself during the race (heap 4 of 5, a driver's: walking an unserialized heap while its owner uses it
  is not safe). It walks the process heap only (malloc's, where `copyTick`'s arrays live); 9 of 9 then clean.
- **The pictures are unchanged:** the classic gate's route (debug FE, lockstep) at `fps = uncapped`,
  `render_thread = 1`, `SSX3_PACE_STRIP=3000:4`, Linux software back end: the frame records (`frame_002000.txt`,
  `frame_003000.txt`) are byte-identical before and after (and between two runs before); the PNGs differ by 45-57
  pixels of 286,720 before / after, as much as two runs before differ from each other (20-72: presentation timing
  in lockstep, unchanged by this round). The race's tick logs are identical (1,200 race ticks).
- Gates (fork 3b79d41c + this round's tree; OM1b, landed since, does not touch the pacer): classic -O0 / -O2
  identical (3,000 race ticks); elf_check asm checksum OK, hybrid byte-identical; trap_check 0 (both levels);
  odr_check -O0 4 (the baseline), -O2 5 (as the base build; 0 outside its baseline); override_check 0 findings;
  cc_check as the base build (11762 159 201 12 8711 0 0); pun_check the baseline (91 283 55 0 1); layout_check OK
  (-O0, -O2).
