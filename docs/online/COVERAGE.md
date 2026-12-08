<!-- Published copy of the working note online/COVERAGE.md (privacy-scrubbed and regenerated): do not edit it here. -->

# Rollback coverage beyond the classic route: the finish, every event, two humans, the boot path (round N0F)

DESIGN.md §10's N0f row and §11 risks 1 and 3; ROLLBACK.md (the sync test), DETERMINISM.md, RESIDENCY.md. N0A1 / N0A2
ran the sync test over one route: Snow Jam, 1 human and 5 AI, race ticks 0-2999, never the finish. This round runs
it over the rest of what a race does: the finish line and the results, the other tracks and event kinds, two humans
in contact, a second race in one process, and the pre-race phase under two clocks.

Fork base: 4a07b57d (N0A2). Patch: `N0F_rollback.patch` (pc/net/rollback.{h,cpp} and host/plat/rollset.c, owned by
round N0A3: a separate patch for that reason). It adds the results gate, the wrong-prediction test mode, the
race-only eligibility and a game-flow log, and moves the async file request pool out of the restored set (the crash
at a second race's load, §5). Workspace: `N0F_ws.patch` (this file). No src/ change, so the PS2 build is untouched.

## 1. Results

Linux unless marked W (Windows, hidden D3D11). All runs lockstep (`SSX3_LOCKSTEP=1`), the classic route's setup
(debug FE unless "real FE"), audio null unless stated; "failures" is the sync test's count (`SYNC TEST FAILED`).

| Run | Mode | Ticks covered | Failures |
|---|---|---|---|
| Snow Jam Race to the finish, Finishline, PostEvent | K=8 | race ticks 0-14826 (finish at AI tick 15006) + 408 post-finish ticks | 0 |
| the same, W | K=8 | the same; 15,006 rollbacks | 0 |
| the same | K=8, `SSX3_SYNCTEST_WRONG=2` | to the finish and the Finishline phase | 0 |
| Snow Jam, 3000 race ticks | K=8, wrong=2, audio wav | 1057 wrong rollbacks | 0 |
| Debug FE Race tracks 1-4 (1 = Metro City), 3000 race ticks each | K=8 | 4 × 3000 | 0 |
| Metro City, W | K=8 | 3000 race ticks, 3171 rollbacks | 0 |
| R&B, Slopestyle (real FE, Single Event) | K=8 | 9001 race ticks to the event's end, then Finishline | 0 |
| Crow's Nest, Big Air | K=8 | 2011 race ticks, then Finishline | 0 |
| The Junction, Super Pipe | K=8 | 2309 race ticks, then Finishline | 0 |
| Happiness, Jam (no countdown: AI state 5 from the start) | K=8 | 16,570 race ticks, then Finishline | 0 |
| Multi Play, 2 humans (real FE), Snow Jam | K=8 | 5929 race ticks | 0 |
| Multi Play, bump and punch | K=8; K=8 + wrong=2 | 1500 race ticks; 4 collisions and a punch between the humans | 0; 0 |
| Second race after a first (restart from the post-race menu) | K=1, K=8 (plain for reference) | race 1, the restart, race 2: §5 | 0 after a fix (§5) |

No frame end was dropped and no rollback was deferred in any run. The classic gate with the patch (rollback off) is
identical; determinism audit 0, trap_check 0, odr_check 0 new, override_check 0, cc_check 0 fatal (§8).

## 2. The finish and the results transition

### Where the game starts the results

1. `cRaceHandler::OnUpdate` (src/seg/seg_14B10.cpp), a simulation tick in AI state 5: it raises `EventTimerTick`;
   when `cAI_isRaceFinished` says so, it sets AI state 6 (`AIS_EndRace`) and calls `cGame::setState(kGFSM_Finishline,
   0, 0)`, which only stores `mPendingStateID` (no refresh).
2. The next frame's `cGame::update` calls `cGame::updateState` before its AI tick; that enters
   `cGFFinishlineState`: `gainFocus` ends the replay recording (`cReplay_endReplay`), purges the UI's normal states,
   resets NIS list 0, shows load-indicator bit 4 and, online, calls `cGameComm::stopSyncInput` and sets
   `mAtFinishLine`: **the original online game stops syncing inputs at the finish line.**
3. `cGFFinishlineState::update` counts 180 frames, triggers the finish overlay, waits until every player's speed is
   below 277.78, plays the end-of-event NIS (`cSSXScriptEngine_AppendEndEventSequence`), then `gotoNextState`:
   PostEvent (7), whose results screens run over the post-race replay.

The freestyle events reach the same `kGFSM_Finishline` request from their own handlers (the event's timer); all four
went through it under the sync test.

### The sync test across the finish

Passed (table above) through the finish tick, the Finishline phase (the 180-frame delay, the overlay, the end NIS) and
PostEvent's first frame, on both hosts. Two things had to change for the rest of the post-race flow:

- **The post-race replay rewinds the AI.** It plays the recorded race again with the same `cAI`: in its first frame
  AI tick 1, race tick 0, AI state 4 (then the live AI's tick again). Part 1's ring did not notice (same `cAI`), so the
  next rollback re-simulated across the rewind: "the re-simulation ended on AI tick 15413, not 1", every frame. Now
  an AI tick lower than the newest frame's ends the ring (`PcHook_update_begin`), and a frame is eligible only while
  `cReplay::State` is `kGameRecording` or `kPreRace .. kStartRace1` (the playback states are presentation).
- **Only the race's game flow is eligible:** `kGFSM_Gate .. kGFSM_Finishline` (3-5). PostEvent's results and replay,
  End and the next heat's reload are presentation or teardown, and the ring would otherwise restore a race the game
  is unloading. (A part-1 run that went on through the restart with the ring still active ended in a segmentation
  fault; its log was lost to a scratch-script mishap. With both rules the runs still crashed at the restart, for
  another reason: §5, the async file requests.)

### The results gate (built, in the patch)

A predicted finish must not start the results. The gate holds a pending `kGFSM_Finishline` back while the AI tick
that asked for it is newer than the confirmed tick (round N3A: until AI tick finish + 32 in every run, first or
re-simulated, the confirmed tick only checked then: ROLLBACK.md §13; the rest of this section is the rule before):

- `PcHook_update_begin` (first run and re-simulation): if `mPendingStateID` is `kGFSM_Finishline` and the request's
  tick is above the confirmed tick, the pending state is cleared for this update (`updateState` does not see it);
  `PcHook_update_end` puts it back. The point at the next frame's entry therefore still has it pending: the hold never
  enters the rollback set.
- The request's tick is taken at `tick_end` (the first tick that leaves `mPendingStateID` at Finishline) and kept in
  each frame record, so a restore puts it back with the set.
- The confirmed tick: `PcRollbackConfirm(tick)` (rollback.h) for the online layer. Until it is called, a stand-in:
  the newest first-run AI tick minus `SSX3_ROLLBACK_GATE_LAG` (default K, the sync test's window: the ticks the next
  rollback re-simulates count as predicted). `SSX3_ROLLBACK_GATE=0` turns the gate off.

**Measured.** With `SSX3_ROLLBACK=1` and lag 30 (the transition deferred 30 frames) against lag 0, all 57 simulation
groups are identical through AI tick 15413, the whole Finishline phase; only `rand.bx` differs (from 2 ticks after the
finish: the post-race presentation draws it) and the replay starts 30 frames later. **The game-flow change is
presentation for the simulation,** so a per-client hold is safe: clients may enter the results at different frames
without diverging. With the sync test at K=8 the hold lasts 8 first-run frames; the rollback at the 8th re-simulates
from the frame after the finish tick, where the finish is now confirmed, so the re-simulation enters Finishline
exactly where an ungated run does, and the first frame drawn in Finishline is the finish tick + 8 (Linux and W:
"8 first-run frames held, released in 1 re-simulated frame").

**Correction (round N3C, SESSION.md §12.1).** The results are not presentation only. After N3B's cut, riders 1, 4 and
5's `PissedOffType` changed 6 ticks after the results began on the clients, and 32 ticks after on an early server.
The likely path: the results' first state waits while any human is faster than 277.78, then (race mode 0) regresses
the AI's aggression. Entering the results later changes nothing only while that wait is still running; when the last
finisher has slowed down inside the gap, the change moves. So every process enters the results at the same AI tick,
finish + 32, the server and spectators included (ROLLBACK.md §13.1).

For N1: the release must not wait for a rollback. If no misprediction forces one when the finish becomes confirmed,
the live frame applies it (the state is pending, so `updateState` takes it then); since the transition does not
change the simulation, no forced rollback is needed. If a later event type turns out to simulate differently in
Finishline (the measurement is per route: rerun the lag test for each event kind before relying on it), the fallback
is a forced rollback to the frame after the finish tick at release.

### Misprediction: the wrong-prediction test mode

`SSX3_SYNCTEST_WRONG=N`: every Nth sync-test rollback re-simulates with a wrong input, each pad held at its value from
the frame before the window (what a predictor that repeats the last confirmed input sends). The live frame after it
runs on from that state (a predicted frame, rendered), and the next rollback goes back to the same point with the
recorded input. Its re-simulated ticks must match their first runs; the predicted frame's record takes the corrected
hash. Wrong ticks are counted, not failures.

| Run (N=2) | Wrong rollbacks | Wrong ticks / with another hash | Predicted frames corrected | Failures |
|---|---|---|---|---|
| Snow Jam, 3000 race ticks | 1057 | 8456 / 1226 | 238 | 0 |
| Bump and punch, 1500 race ticks | 557 | 4456 / 118 | 17 | 0 |
| Snow Jam to the finish | (to the replay) | | | 0 |

- **The state comes back exactly.** Against the no-rollback run's per-tick hashes, the wrong-prediction run differs
  in the simulation groups at 237 isolated ticks, each a predicted frame's tick, and is identical again at the next
  tick, every time.
- **Nothing presentation-side fires twice or sticks.** Sound (`SSX3_AUDIO=wav`, voice key-ons from the software SPU2):
  252 with no rollback, 250 at K=8, 254 at K=8 with wrong predictions. The seam: 34 calls with no match in a
  re-simulation (they ran), 30 recorded calls undone (2 sounds stopped); the bump-and-punch run 103 / 87 / 5.
- **At the finish.** The finish tick is the same as without rollback (15006), the gate held each predicted frame, and
  the wrong re-simulations that entered Finishline (log: "a wrong re-simulation") were undone by the correction.
  The results started once.

## 3. Tracks and event kinds

Every track and event kind the debug FE and the real FE's Single Event reach passed (§1): Race on the 5 tracks of the
debug FE's Race list (Snow Jam to the finish, the other four for 3000 race ticks with a forward-and-jump ride, Metro
City with its recorded ride), and the four Peak 1 freestyle events (Slopestyle, Big Air, Super Pipe, the Jam) to their
Finishline. NIS met: the pre-race intro (before the countdown, outside the ring: §5) and the end-of-event NIS in
Finishline (inside: passed). Trick events: the freestyle events' scoring ran under the sync test. Not met on these
routes: avalanches, Conquer the Mountain, Peaks 2 and 3 (career only), Free Ride.

The Jam has no countdown (AI state 5 from its first tick), so its ring starts at AI tick 3: `SSX3_SYNCTEST_FROM`'s
default (4) works for it.

## 4. Two humans and contact

- **Route.** Multi Play through the real FE (MODES.md's route): `p2:0:0` connects pad 2, its menu entries carry
  `p2:`. The input layer already drives player 2 from `SSX3_PAD_SCRIPT` (`p2:` entries), so no per-pad file was
  needed. Relative entries (`+N`) count from the previous entry of either pad, so a two-pad ride is best written in
  absolute frames (scratch `padtool.py` converts one).
- **Players[1] "remote".** The sync test feeds both pads from the frame records, so each rollback re-simulates both
  humans from recorded input; the wrong-prediction mode replaces both with held values. Real remote input (N0A3) uses
  the same slots.
- **Bump and punch.** Both humans steer into each other from the gate (P1 left, P2 right, race ticks 30-330) with L1
  (P1) and R1 (P2) pulsed every 8 frames around the meeting: 4 collisions between riders 0 and 1 (AI ticks 264, 273,
  277, 281) and a punch landing at AI tick 265, both ways (`sRiderPair::CollideTick` / `PunchTick`, a scratch log).
  Circle / Square and Triangle / R3 pulses did not punch; L2 / R2 did. Sync test K=8 and K=8 + wrong=2: 0 failures,
  and the K=8 hashes equal the no-rollback run's (57 groups, 2100 ticks).

## 5. Boot-path independence

### The pre-race phase: lockstep against real time

The countdown's state differs between runs whose pre-race intro had a different length: lockstep 156 intro ticks,
real time 143 (the PreEvent Cross is a pad frame, a vblank, and in real time the intro's ticks per vblank vary while
it loads). From the countdown on, the only difference is group `r3.ground` at race ticks 0-12, then nothing. Two real
-time runs differ from each other the same way.

**The field:** `cRider::LastGroundNormal` of rider 3, x and y only (raw words `b867188e b70de746` against
`b866621a b70a32be`: about -5.5e-5, last bits). Rider 3's contact point moves during the intro (its rider slides
about 30 units at the gate), so the previous ground normal it keeps depends on where the intro left it. The countdown
resets the position and everything else; `LastGroundNormal` is refreshed from race tick 13, when the riders leave the
gate.

**What the server must pin.** Every client must enter the countdown with identical state. Options:

1. A snapshot taken after the intro, sent to every client: the whole set (16 MB) or a hand-made list of fields.
   Heavy, and a field list is what failed here.
2. **Skip the intro online, at a fixed tick (recommended).** The intro's end is the PreEvent Cross: make it a
   tick-indexed server event ("end the intro at pre-race tick N", N the same for everyone, 0 for no intro) issued
   after the load barrier (every client loaded and at pre-race tick 0). The pre-race then runs the same ticks with the
   same input everywhere, so the countdown starts identical by construction, and the per-tick hash (which already
   covers the pre-race ticks) checks it from pre-race tick 0. It also removes risk 3's dependence of the pre-race on
   stream progress: the intro's length no longer follows the loader.
3. Reset `LastGroundNormal` (and whatever else carries over) at the countdown: a host-only core change that fixes the
   one field this route shows; other events or tracks may carry others (fields outside the hash would not show).

Option 2 alone is enough; 3 is a cheap belt to add only if a hash difference ever shows at race tick 0 again.

### A second race after the first

Route: the classic route to the finish, the post-race menu's Restart (Cross, Cross, Up, Cross, Cross, Cross, Cross
from pad frame 18,400, 300 apart: RACE.md's restart), race 2's PreEvent Cross at pad frame 20,800 and the same ride
shifted to it. Lockstep: plain, `SSX3_ROLLBACK=1`, K=1 and K=8.

- **The flow.** PostEvent (7) -> End (6) -> NextHeat -> EventStart -> PreEvent (race 2's intro, AI state 3) -> the
  countdown. The ring ends at PostEvent (not eligible) and starts again at race 2's countdown ("race frames from
  frame ...").
- **A crash at race 2's load, under any rollback: fixed (in the patch).** Every sync-test run (K=1, K=8, K=8 with wrong
  predictions; 5 runs) crashed when race 2 loaded its riders: `cRider_loadRider` -> `cRider_parsePartsFromBuf` ->
  `cMdfArchive_linkArchive` read address 0x6 (a null archive). `SSX3_ROLLBACK=1` (the pool and the records, no restore)
  and the plain build went through race 2 and on into its replay loop, with identical hashes in both races (15,005 and
  16,683 ticks, rand.bx aside). The cause: `ASYNCFILE_load` returned 0, no request left. The async file layer's request
  pool (`ASYNCFILE_init`, a heap block named "ASYNCFILE", 0x30 bytes a request) was in the restored set while its free
  queue's head and tail (`freequeue`) are in the file layer's kept range (ROLLBACK.md §3): a restore put old `next`
  links back under a live head, and each restore over a window in which the sound or file threads took or returned a
  request lost nodes. The game issues no `ASYNCFILE_load` itself during a race (none in race ticks 0-2000, counted by a
  wrapper; all 128 come at the load), so the race runs on and the leak shows only at the next load. Fix: "ASYNCFILE"
  joins the presentation pool's sound I/O tags (host/plat/rollset.c, one line). With it: K=1 ran race 1, the restart,
  race 2 to its finish (15,071 race ticks) and on into the replay loop, K=8 race 1, the restart and race 2 for 6,400
  race ticks: 0 failures, no fault (each run's race 1 identical to the plain run's).
- **Race 2 against race 1, from the countdown: different from the first tick.** At the countdown's first tick the
  human rider's own groups are equal (position, velocity, motion, timers, ground; only `path` / `rel`, which hold the
  others' positions, differ), but `rand.ai` and `rand.gm` differ, and so do the AI riders' gate positions (riders 1,
  2, 3 and 5); from there the whole race differs (race 2 finished 1,678 ticks later). The cause: the race load seeds
  the game's generators from the presentation's (`GMsrand(BXrand())`, FRAMERATE.md "the drift S0c saw"), and
  `BXrand` has run on through race 1, its replay and the menus. `BXrand` is a presentation stream (the group
  `rand.bx`, the one the sync test leaves out), so race 2 even depends on the rollback depth: race 2 of the plain run,
  the K=1 run and the K=8 run all differ from race tick 0 (the AI riders' gate positions), while their race 1s are
  identical. (Race 2's intro was also longer, 419 ticks against 156: its Cross came later; that alone would give
  §5's `LastGroundNormal` difference.)
- **What the server must fix:** the race's seeds. At every race load (first race, restart, next event) the game's
  streams (`GMsrand`, the AI's, DESIGN §4.4's per-rider streams) are set from the server's race seed, never from
  `BXrand`; the original online game did the same (the host sent `AIRandSeed[6]` with the race blob). With the seeds
  and §5's intro rule pinned, a second race starts as a first one does. Not demonstrated here: it needs a seed hook at
  the load (a src-side change for N1), then this run's hashes from the countdown.

### Server-mode load against the FE

Not testable yet: there is no server-mode load path. The FE paths' difference that matters is the intro (above):
the debug FE's Quick Play and the real FE reach the same `cGFTrackStartState` load and the same pre-race, so with the
intro on a server tick the FE path should not matter. To check in N1: a server-mode load against the FE route, hashes
from pre-race tick 0.

## 6. The gates the online layer needs

1. **Results gate** (built): the results start only once the finish tick is confirmed. Every client applies it at
   its own frame; the simulation does not depend on it (§2).
2. **Race-only rollback** (built): the ring covers `kGFSM_Gate .. kGFSM_Finishline` and the recording replay states;
   it restarts on an AI-tick rewind. The post-race replay, the results screens and the restart are local.
3. **The race's end is the server's.** The original ends the race when the local humans finish
   (`cAI_isRaceFinished`), estimates the others (`cRider_estimateFinishTick`) and stops input sync at the line
   (`cGameComm::stopSyncInput`). With 6 humans the simulation must go on after a local finish (Finishline keeps
   simulating: AI state 6 ran 408 ticks here) until the server ends the race for everyone (all finished, or a timeout
   after the first finish); estimated times only for riders the server gives up on.
4. **File I/O outside the restored set** (§5, fixed for the async file requests): any structure the I/O threads or
   the kept file layer link into must be kept live with it. A second race in one process is the test (a leak shows
   only at the next load), so N1's soak runs should restart races.
5. **Pre-race on a server tick** (§5): load barrier, then the intro's end as a tick-indexed event.
6. **Race seeds from the server** (§5): every race load seeds the game's and the AI's streams from the server's race
   seed, never from `BXrand` (today `GMsrand(BXrand())`): a restart or the next event then starts like a first race.

## 7. How to rerun (scratch tools)

The runs use `run2.sh NAME EXE [VAR=VALUE...] [PAD=...] [MORE=...] [NODEBUGFE=1] [LIMIT=s]` (the classic route's
setup, hashes to `runs/NAME/hash.txt`), `padtool.py` (a pad script made absolute, shifted, prefixed with `p2:`),
`genride.py` (a forward ride with a jump every 300 frames), `gdiff.py` (per-tick group differences) and
tools/online/compare_runs.py. Routes: the classic route + `s0c_ride_race_ara1.txt` to the finish; post-race Cross,
Cross, Up, Cross, Cross, Cross, Cross from pad frame 18,400 (300 apart) restarts; tracks 2-4 insert 2-4 `+30-+6:right`
before the nav's 14th entry (Start / Cross / Cross 100 frames later); Single Event: MODES.md's route + k downs, Cross,
Cross, then Cross every 300 frames from 3400 to 4600; Multi Play: MODES.md's route.

## 8. Checks

With the patch (b5: fork 4a07b57d + `N0F_rollback.patch`): classic_check identical (3000 race ticks, rollback off);
determinism audit OK (Linux, win32: 0 findings); trap_check 0; odr_check 4 weak (0 outside the baseline);
override_check 0 findings; cc_check 0 fatal. No src/ change (no elf_check needed).
