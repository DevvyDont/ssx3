<!-- Published copy of the working note online/RACE.md (privacy-scrubbed and regenerated): do not edit it here. -->

# A race from a descriptor: server boot, seeds, slots, the server target (round N1A)

DESIGN.md §5 and §6 changes 11, 13 and 15 (per-rider streams); COVERAGE.md §5-6 (what the server must pin). This
round adds everything a networked race needs from the game, apart from the networking (round N1B's net session):
- a **race descriptor** and a boot that loads it with no front end;
- a **load barrier**, then the pre-race intro skipped at a fixed point;
- **every random stream seeded** from the descriptor, plus per-rider AI streams;
- **two humans, one per machine**, each with its own full-screen view;
- a **headless server target**.

Code: `pc/net/race.{h,cpp}` (new), seven `PC_HOOK`s, one override (`AIrand`), two host input calls and one host-only
boot line. Fork base ce086919 (N0A3). Patches:
- `N1A_fork.patch`: src / include / host / pc, without pc/net/rollback.cpp.
- `N1A_rollback.patch`: one `AddRange` in pc/net/rollback.cpp, round N0A3's file.
- `N1A_ws.patch`: this file and `host_build.py --target server`.

The PS2 build is byte-identical (tools/elf_check.sh on the patched tree).

## 1. Results

Scenario: Multi Play, Snow Jam race, 2 humans and 4 AI, seed 1. Slot 0 rides S0c's recorded ride and slot 1 a
generated one (forward, a jump every 300 ticks), both from one tick-indexed input file. Each run starts with
`SSX3_RACE` and ends at the race's end. Hashes: pc/net/statehash.cpp's per-tick state hash (58 groups), compared
with tools/online/compare_runs.py from **the load's first tick** (AI state 2, about 420 ticks before the countdown)
to the last tick.

| Check | Runs | Result |
|---|---|---|
| (a) two Linux processes, one descriptor | 2 × lockstep, local slot 0 | identical: 16,114 ticks, all 58 groups |
| (b) Linux server against Windows client | `ssx3_server` (real time, null back ends) vs `ssx3_host.exe` (real time, hidden D3D11) | identical: 16,114 ticks, 57 groups (rand.bx equal to race tick 3,501, then the client's renderer draws it) |
| (c) lockstep against real time | Linux, the software back end, real time vs lockstep | identical: 16,114 ticks, all 58 groups |
| (c') the server against a client | `ssx3_server` (real time, no local slot) vs lockstep client slot 0 | identical: 16,114 ticks, all 58 groups |
| (d) a second race in one process | `SSX3_RACE=seed2,seed1` vs a fresh seed-1 run | identical: 16,114 ticks, 57 groups (rand.bx aside) |
| (d') a reload after an abort (N1E) | `SSX3_RACE=d,d SSX3_RACE_ABORT=T` (T = 1,000, 5,000, 12,000) vs a fresh run | identical to the end: 18,134 ticks, 57 groups (rand.bx parts at AI tick 14) |
| a different seed | seed 0x2c0ffee5 vs seed 1 | different from the load's first tick (riders, rand.ai, rand.gm) |
| local / remote swap | local slot 0 vs local slot 1, same inputs | identical: 16,114 ticks, 57 groups (rand.bx aside) |
| rollback sync test | `SSX3_SYNCTEST=8` on the descriptor race, race ticks 0-2999 | 0 failures over 3,171 rollbacks |
| (e) `BXrand` scrambled (N1F) | `SSX3_RACE_BX_SCRAMBLE=1` vs an unscrambled run, Linux, real time | identical to the end: 18,134 ticks, 57 groups (§10) |
| (e') its control | the same, with the cast's stream off (`SSX3_RACE_CAST=0`) | different from AI tick 1: `r2.ground r3.vel r3.ground` (N1E's signature) |
| (d'') a fourth load (N1F) | `SSX3_RACE=d,d,d,d SSX3_RACE_ABORT=30,30,30` (also scrambled) vs a fresh run | identical to the end: 18,134 ticks, 57 groups |

- **Frames of the swap** (Linux software back end, every 1,000th frame, scratch only): machine A shows rider 0
  full-screen with its HUD (1st/6, 53 mph), machine B rider 1 with its own (6th/6, 55 mph), at the same race clock.
- **rand.bx** is the presentation's stream: it is seeded at the load (§3), but the view draws it (camera, particles
  of what is on screen), so it follows the view after the load. Since N1F the simulation never reads it at all: the
  scripts' cast, its one reader, has a stream of its own (§10). So 57 groups is the bar between machines with
  different views.

## 2. The descriptor

`PcRaceDesc` (race.h) is what the back end's two records hold for a race: `cBERaceDB` (newRace) and the six
`cBEPlayerDB`s (tempPlayers), plus the seed and two switches. Its text form (`PcRaceFormat` / `PcRaceParse`, at most
`kPcRaceTextMax` = 1,024 bytes; about 900 in practice) is one key per line:

```
ssx3race 1                      the format's version
location 0                      cBERaceDB::iLocationIdx (eBELocationID: 0 Snow Jam ...)
path 2                          cGamePath (0 world circuit, 1 quick play, 2 multiplayer)
mode 0                          cGameMode (0 race ...)      event 0       cGameEvent
difficulty 0 / race_time 0 / bam 1
humans 2                        iNumberHumans: slots 0 .. humans-1 are human (1 to 6, §11)
mission 0 / ai 4 / riders 6
gates 0 1 2 3 4 5               cBERaceDB::playerID (each player's gate)
players 0 1 2 3 4 5             cBERaceDB::riderID
seed 0x00000001                 the race seed (§3)
intro 1                         1: the pre-race intro is skipped at the release (online); 0: it plays (tests)
rider_streams 1                 per-rider AIrand streams (§3)
stats_max 1                     1: every rider at its character's maximum attributes (round N3F; the default when
                                absent); 0: the profiles' own (§3 "The attributes")
slot 0 ctrl 0 char 4 cheat 0 map 0 flags 0x02 camera 0 aux 0 name <24 hex digits>
...                             one line per slot: cBEPlayerDB's controller, character, cheat character, input
                                map, flag byte (bit 0: human id), camera, +0x18, user name
name 0 Alex                     optional (round N3J): slot 0's name as text, over its hex field (the rest of the line,
                                12 characters at most, printable ASCII; play\ssx3_online.bat writes these)
format showoff                  optional (round OM1a, protocol 9): the trick events' format beside the event; showoff:
                                the 1v1 (path 2, a trick event, humans 2, ai 0; MODES_ONLINE.md §9); jam (round
                                OM1b, section 11): 2-6 humans, ai 0, ghosts (`contact 1` refused), each rider's own
                                clock, checkpoints, score and pickups; location 0 too when SSX3_DEV_TRACK is set (an
                                imported course); none or absent: the event's own rules
heats 2                         optional (round OL1a, protocol 10; MODES_ONLINE.md §10): 1-3 heats back to back in
                                the session (absent: 1; none in a free ride)
heat_score best                 optional (OL1a): a trick event's heats: best (the best heat; absent) or total
race_score points               optional (OL1a): a race's heats: points (10 8 6 4 2 1 per place; absent) or time
                                (the total; a DNF in any heat after every finisher)
contact 0                       optional (OL1a): 0 ghosts every pair of riders; absent: the format's (races 1,
                                Showoff 1, Jam 0)
host 0                          optional (OL1a): the private lobby's host's slot (a human): its pause menu's End match
end 1500                        optional (OF1; OL1a: any event): the host's end at this race tick (a test stand-in)
sit_start 2                     optional (round GS1b; port/RIDER.md "The sit-down start"): the sit-down start (every
                                Free Ride; Untracked's and the Trick Tutorial's countdown); the race server and an
                                SSX3_RACE run add it themselves (not with SSX3_SIT_START=0, never a kept log's
                                re-run); absent: the old starts, so a log made before re-runs as it was raced.
                                1: GS1's countdown start (held to GO; 0.9.10's logs); 2 (round GS1c, written since):
                                its riders pushed off at their get-up's halfway, controls at GO; a build before GS1c
                                refuses 2
leavers 1                       optional (round DR1; MODES_ONLINE.md 30): the event doesn't wait for a rider whose
                                player is gone; added and refused as sit_start (SSX3_LEAVERS=0; never in a Free Ride's
                                or an online career's); absent: it waits for the bot
reset_loops 1                   optional (round DR1; tracks/TRICKY.md 52): on an imported course a reset that leads back
                                to itself lands ahead; added the same way beside a track line (SSX3_RESET_LOOPS=0)
finish_clock 75 60 30 15 10 903 optional (round DR2; MODES_ONLINE.md 31): the finish clock of a Race or a Marathon Race:
                                the percent of the winner's time the riders still out have, its least (s), the
                                countdown (s), how long without input or progress is not riding (s), the progress (m),
                                a Race's end after GO (s); added and refused as leavers (SSX3_FINISH_CLOCK=0;
                                =75:60:30:15:10:903 other numbers, a test); absent: no clock
```

- `PcRaceDescribe` fills one from the race the back end holds (the offline selection). `SSX3_RACE_DUMP=file` writes
  the descriptor of every race the game loads; that is how the test descriptor was made, from N0F's Multi Play route.
- **Not in the descriptor, and why that is enough:**
  - The AI riders' characters. The game mode builds the line-up at the load (`buildRaceCharacterLineup`, shuffled
    with the seeded game stream), so the AI slots are placeholders and the line-up is the same everywhere.
  - The character profiles (stats, gear, the riders' relations). They are pinned (§3).
- **Input maps.** `map` is the shipped map index. DESIGN §5's whitelist is the server's job; a remap would need its
  own field.

## 3. The boot, the barrier, the seeds

**Boot.**
- `SSX3_RACE=file[,file...]` starts the debug front end; `SSX3_CONNECT` (N1B's client) does too
  (src/main/ssxapp.cpp, host-only).
- At its first frame the `race_fe` hook (cDebugMenuScreen::update) writes the descriptor into newRace, tempPlayers,
  `cBELibrary_raceDB` and `cBELibrary_playerDB`. It then starts the game as the menu's Start does, so the load is
  the game's own (TrackStart, EventStart, PreEvent).
- The races of a list run in turn: each race's end goes back to the debug front end (`cGame_exit`), and the next
  race loads from there.
- `SSX3_RACE_SLOT=k` sets the local slot. `SSX3_DEDICATED` (the server target's default) means no local slot (-1).
- A session uses `PcRaceLoad(desc, slot)` instead: the next debug front-end frame loads that race.

**Load barrier.**
- The barrier is the first `cGame::update` that starts in PreEvent. EventStart has run by then: the AI riders are
  loaded, and about 420 pre-race ticks (AI state 3) were simulated, the same on every machine (they depend on the
  load only, §1 (c)).
- From there the `race_hold` hook (cGame::update's entry) skips each frame whole until `PcRaceStart`: no simulation,
  no game-flow step. `PcRaceManualStart` makes the SSX3_RACE races wait too; PcRaceLoad's races always wait.
- The frame hook (`PcRaceSetFrameHook`) runs at each of those frames, and at every debug front-end frame with game =
  0, for the session's poll.
- **Round HB (fork issue #82, an experiment): a drop-in start's barrier.** With the descriptor's `dropin 1` a Race on
  the backcountry (14-16) with the helicopter's opening, in its first heat, has its barrier in the track start: the
  first frame where the helicopter's last script has 175 updates left (pc/net/dropin.cpp). The track start's ticks
  after it are race ticks (`InRace`), their pads neutral; the countdown runs over the rest of the drop and the gate
  opens at the release + 180. Round HB2: from the helicopter's end the riders are held in the air above their spots
  and fall from the gate's opening; round HB3: launched forward at the gate's plain push, each at its own spot, and
  on for the backcountry Race from 0.8.2 (the hub's `dropin 1`). MODES_ONLINE.md 16.6.

**Pads during the load (round N3F).**
- The pre-race ticks above depend on the load only as long as no pad reaches them: a press there (Cross, the skip of
  the event's opening) cuts the pre-race short on that machine alone, and its riders reach the barrier less settled,
  with other ground contacts: the user's desync at tick 30 (SESSION.md §15.1).
- So with `intro 1` every pad of the machine is held neutral (`PlatInputSetNeutral`, race.cpp's `SetPadHold`) from
  `race_fe` to the countdown's first frame, and every human slot's sample is neutral until the countdown. Every
  machine logs "countdown: after N ticks of the pre-race" (419 on Snow Jam); tools/online/loopback_race.sh's
  `--intro-presses` is the regression test.

**The attributes (round N3F, HUB.md §13).**
- The race reads cBEStatInterface's working table (`cBEStatInterface_currentStat[profile][character]`), not the
  profiles' `statDB`. With `stats_max 1` the `race_fe` hook sets every row to its character's maximum
  (`cBELibrary_statDefault`'s `cMax*`, 5 points a level), pinning this process's own table with the profiles; the
  barrier and the countdown set each rider's row again (the load's `cComputer::setAttributeLevels` wrote the
  computers') and clear `cRider::mStatsIndex`. The hash's `rN.stats` group covers it (SESSION.md §15.3).

**Intro.**
- The game runs **no AI tick in PreEvent**: the intro is presentation (the overlay and the NIS). So the tick-indexed
  "end the intro at pre-race tick N" that COVERAGE §5 proposed reduces to N = 0.
- At the release's frame, `cOVStateManager_mStatus = 1` ("next overlay", what the 2003 online overlay's timeout did)
  ends it before any tick runs. The countdown (Gate, AI state 4) follows on every machine at the same tick.
- `PcRaceTick` 0 is the first tick after the release. It follows the AI tick through the countdown's reset of the AI
  tick, and `PcRaceAiTick` maps a race tick back to its AI tick.

**Seeds.**
- The `race_seed` hook in cGame::load runs right after the offline `GMsrand(BXrand())`:
  - `cBxPseudoRng_Seed(AIRandSeed, seed)` and `AIsetseed(AIRandSeed)`, then `GMsrand(AIrand())`, as the 2003 online
    game seeded from the host's `AIRandSeed[6]`.
  - **`BXsrand(seed ^ 0xB5297A4D)`**: the presentation stream too, so the load's effects are the same on every
    machine. Until N1F the load's script cast drew it, and that reached the simulation (the AI riders' ground contact
    and velocity from the load's first tick). Now the cast has its own stream (next item), and nothing the
    simulation reads comes from `BXrand` (§10, the scramble test).
  - **The cast's stream** (N1F): `cBxPseudoRng_Seed(cast, seed ^ 0x6A09E667)`. The hook `script_cast` brackets the
    cast's draws (`GetScriptFromCategory`'s pick, `OnStartScript`'s actor variations) and swaps this stream into
    `BXrandom` for them, and out again. It lives in the per-rider streams' page, so the rollback restores it.
    Offline, and in classic, the hook does nothing.
- **Per-rider streams** (DESIGN §4.4, `rider_streams 1`):
  - The six `cBxPseudoRng` states are seeded with `seed ^ 0x9E3779B9 × (k + 1)`.
  - The `ai_rider` hook in each of cAI::update's 25 per-rider passes names the rider being updated, and the hook with
    0 after the passes resets it.
  - The `AIrand` override (host/replaced_functions.txt) draws from that rider's stream while a rider is set, else from
    the shared `AIrandom`.
  - So one rider's extra draw no longer shifts the others'. With `rider_streams 0`, and in every offline game, AIrand
    is the PS2's.
  - The six states live in one page-aligned block that the rollback must restore: `PcRaceRollRange`, added to the set
    by N1A_rollback.patch.
- **The profiles.**
  - `cBELibrary_profileLib` holds the characters' stats, gear and relations (the aggression `cAI::UpdateAggression`
    reads at the countdown). A race changes the relations (`applyAggression`, `regressAggression` at the finish), and
    a career changes the stats.
  - A descriptor race rides **the boot's profiles**, copied at the first front-end frame, so it does not depend on
    what an earlier race or a save did. The player's own profiles go back when the race ends.
  - Found by (d): race 1's relations gave rider 5 another chase target at race 2's countdown.
- **The scripts' play counts** (N1E). The game casts its animation scripts from a category: the pre-race poses
  during the load, and others in the race. `cSSXScriptEngine::GetScriptFromCategory` keeps only the least-played
  scripts whose cast fits, then draws one with `BXrand() % n`. `OnStartScript` counts each play in the master table
  (`numTimesPlayed`), which lives as long as the process.
  - So the second load of a descriptor saw script 89 played once and cast script 96, the other of Snow Jam's two
    pre-race scripts. Its 6-anim bank (script anim slot 241) poses the riders differently in the load's first ticks.
    AI riders 2 and 3's board probes then touched the snow elsewhere: `r2.ground r3.vel r3.ground` from AI tick 1.
  - Loads 1 and 3 matched, and so did loads 2 and 4: with both counts equal again, the seeded `BXrand` cast 89.
    N1C's scrub race worked only because it made the real load the third.
  - `race_seed` now sets every count to 0, as a fresh process has them (a fresh process has played no script before
    its first load). Only descriptor races are touched.
  - Ruled out on the way (N1E): fresh heap blocks (`SSX3_ALLOC_FILL` 00 / 55), the animation channel cache (purged,
    no stale slot bytes), the AI tessellation cache's lazy cells (cleared every load frame), the overlap lists, the
    intersect hints, the sequencer state, the game anim map and the frame counter (pinned at both loads).

**The finish.**
- From `Finishline` on, every human's input is **neutral**, as the original's `cGameComm::stopSyncInput`. Multi Play's
  finish overlay otherwise took a pad press as Restart: Finishline went straight back to the Gate, which crashed in
  the restarted race.
- Finishline keeps simulating (about 406 ticks: the riders slow down, the end NIS), the same everywhere.
- `PcRaceFinished` turns 1 when the flow leaves Finishline. The game then goes back to the front end (SSX3_DEDICATED,
  SSX3_RACE_EXIT: the process exits).
- The race ends when every human has finished (`cAI::isRaceFinished` reads all Players, not only local ones), so it
  ends at the same tick everywhere.
- COVERAGE §6's server-decided end (a timeout after the first finish) is N1B's.

**Input.**
- `PcRaceTickInput` (tick_input, before cAI::update, every tick including re-simulated ones) rebuilds each human
  slot's `cInputPad` from its state of the previous tick plus the tick's sample (`cInputPad::update`, the game's own
  edge logic), so a rider's pad is a function of its samples only.
- Samples come from:
  - `PcRaceSetInput`: an existing tick is overwritten (a correction);
  - else a file (`SSX3_LOCAL_PAD` / `SSX3_REMOTE_PAD`: lines `TICK SLOT k=v ...`, the values that change);
  - else the newest earlier sample (prediction).
- The local slot's first run takes this machine's pad (`SSXApp->InputPads[0]`) unless a sample is already set for
  that tick (N1B sets its quantised one first).
- Start (value 1) is always cleared: no pause menu online. `SSX3_RACE_INPUT_LOG=file` writes every slot's samples in
  the same format.

## 4. Two humans, one per machine: the view model and the "Players[0] means local" audit

**Model: the 2003 online game's.**
- One `cGameViewMan` view (`race_views`). Its chase camera targets the local slot's rider (`race_camera`, the guest's
  `switchChaseControllerTargetRider`, through the cRider virtual base).
- In `InitPlayers`, every human rider is created as offline: input, focus box, HUD metrix, `mViewIndex = slot`. So
  the heap is the same on every machine. Then `race_players` marks the other machines' humans remote:
  `mIsLocal 0, mViewIndex -2`. The local one gets view 0.
- The server takes slot 0's view (it draws nothing).
- Rumble goes to this machine's pad only (`PlatInputRouteRumble`).
- The other humans' pad ports count as connected (`PlatInputSetConnected`), so no "controller unplugged" pause.
- One view means 60 fps everywhere: the split screen's 30 fps lock (gameload.cpp:1602) is off, the same on all
  machines.

| Site (fork ce086919) | Reads | Online effect | Status |
|---|---|---|---|
| gameload.cpp:448 | `bIsNetworkGame` → one view | one full-screen view | `race_views` |
| gameload.cpp:452 | guest camera → Players[1] | camera on the local slot | `race_camera` |
| ai.cpp:718-725 | the 2003 remote marking (host / guest) | slot-indexed | `race_players` |
| ridermetrix.cpp:49 (`linkToRider`) | HUD fx for `mViewIndex >= 0` | allocated before the marking: same heap everywhere | ok (as 2003) |
| ridermetrix.cpp:1426, ovstatehud.cpp:918 | HUD for local humans | the local rider's HUD only | ok |
| ssxAudio.cpp:2817 (`GetClosestCamera1`) | local human → its view, else 1 view → 0 | sound on view 0 | ok (was the crash at slot 1, §5) |
| ssxAudio.cpp:939 (`GetFocusRider`, replay) | Players[0] in a replay | the post-race replay focuses slot 0 | open (presentation) |
| soundsys.cpp (≈60 sites) | `mIsHuman && mIsLocal` | the local rider's sounds and speech | ok (presentation) |
| ai.cpp:3162, seg_1FBE38.cpp:8044/8052 | camera shake for local riders | the local view only | ok (presentation) |
| ai.cpp:4716 (`cResetControl::shouldTransition`) | the reset's white fade for local riders | the fade is presentation; FadePercent steps per tick; the fade objects are allocated on the local machine only | ok: swap identical; heap note §6 |
| cameratriggerman.cpp:687, boardwakefx.cpp:4481, seg_1218.cpp:1569 | local-only camera triggers, wake, anim sounds | presentation | ok |
| gameload.cpp:2347/2367 (`activatePauseMenu`) | unplugged pads of local riders | local pad only; Start stripped from samples | open: a pause must not stop the simulation (session) |
| host/plat/input.c (`PlatInputSetActuator`) | rumble by player | routed to this machine's pad | fixed (`PlatInputRouteRumble`) |
| festateloadscreen.cpp:542 (`stopSyncInput`) | `cGameComm_mGameComm` | none exists; our feed does not read `mSyncInput` | ok; neutral input from Finishline instead |
| ai.cpp:1798 (`finishRemotePlayer`), rider.cpp:6178 | `cGameComm` online only | not reached | ok |
| beintscore.cpp:225/775 | `iNumberHumans >= 2` results | both humans in the results | ok |
| ai.cpp:319/327/449 | mission riders: Players[0] | missions only | n/a |
| gamestate.cpp:348/991/1113/1561 | world circuit: Players[0] | career only | n/a |
| replaycache.cpp:487, playbackman.cpp:63 | Players[0] in replays | post-race replay | open (presentation) |
| seg_1BA100.cpp:2579 | Players[0] in the world painter | a debug draw | n/a |
| m_uiNumView readers (camera.cpp:738, ssxscriptengine.cpp:2357, festateloadscreen.cpp:1066, gamestate.cpp:804, boardwakefx.cpp:4475/5943, seg_1F1548.cpp) | 1 view | the one-view forms, the same on every machine | ok |

The swap test (§1) is the check of the whole table: machine A (local 0) and B (local 1) hash identically, and each
sees its own rider. That covers the reset fade's machine-dependent allocations; the route has resets.

## 5. The bugs this round met

- **Slot 1 crashed at the load.** Two causes:
  - `race_players` read `NumberOfPlayersAllocated`, which InitPlayers sets only after the hook, so nothing was marked
    remote. The second human kept view 1 in a one-view game, and the audio's `Calc3DPos` read `PlayerCamera[1]`
    (null).
  - `race_camera` passed a `cPlayer*` where the camera expects a `cRider*`. cRider is a virtual base, so the pointer
    needs the upcast.
- **The finish restarted the race** (§3, the finish).
- **A second race differed from a first** (§3, seeds and profiles).
- **A second load of the same race differed from a first** (N1E, §3, the scripts' play counts). (d) probably passed
  because its race 1 (seed 2) cast script 96, which left 89 (a fresh seed-1 load's choice) the least played.
- **A rollback taken for the countdown's reset** (found by N1B): with the intro skipped, the AI tick does not go
  down after the release. The first rollback's earlier AI tick was taken for the reset, which shifted every later
  race tick. Now a backward AI tick during a re-simulation (`PcRollbackResimulating`) is never the reset.
- **Profile copies.** `cBECharProfileDB` has a destructor, so the copies are byte arrays: an array of the class would
  run it at exit.

## 6. The server target

- `python3 tools/port/host_build.py --out OUT --target server`: the Linux build, with host/ and pc/ compiled with
  `SSX3_DEDICATED`, linked as `OUT/ssx3_server`.
- A static constructor in race.cpp sets the defaults (each overridable):
  - `SSX3_GFX=null` (`cNullGraphicsMan`, no window), `SSX3_AUDIO=null`, `SSX3_MOVIES=0`, `SSX3_INTRO_MOVIES=0`,
    `SSX3_HIDDEN=1`;
  - `SSX3_DEDICATED=1`: no local slot, exit at the race's end;
  - without `SSX3_RACE` it exits with status 2.
- **Rendering: the null renderer every frame**, the cheapest render that still runs the game's render pass. Some
  update state is advanced in render code (the riders' animation in `cRider::render`), so skipping render would
  change the simulation. The null renderer's cost is in the measured frame.
- **Clock:** real time at 60 Hz (the game's own vblank pacing); lockstep is a test option.
- **Cost**, Snow Jam race, 2 humans + 4 AI, 15,694 ticks, the main PC: the update (cGame::update's entry to the
  tick's end) mean 0.40 ms, p50 0.38, **p99 0.75 ms**, max 4.8 ms. A second run, with other jobs on the machine:
  p99 0.99 ms, max 8.0 ms. No missed deadline: at p99 a 16.7 ms frame has more than 15× headroom. Peak RSS 34.5 MB.
- **Round DP:** the cost line also counts the ticks of 8 ms or more and of a whole vblank period or more, and a race
  logs its first 32 ticks of 8 ms or more (`[race] slow tick: race tick T took X ms`), so a max can be placed. The
  alpha VPS's measurements are in ALPHA.md (private notes) 3.2.
- **Missing for the fleet** (DESIGN §5): the control channel to the agent, the input bot, results upload. The session
  (N1B) owns the network side: `SSX3_SERVER=[host:]port`.

## 7. The API (race.h), for the session

`PcRaceDescribe`, `PcRaceParse`, `PcRaceFormat`, `PcRaceLoad(desc, localSlot)` (non-blocking), `PcRaceAtBarrier`,
`PcRaceManualStart`, `PcRaceStart`, `PcRaceLocalSlot`, `PcRaceTick`, `PcRaceAiTick`, `PcRaceActive`,
`PcRaceFinished`, `PcRaceSetInput` (overwrites), `PcRaceGetInput`, `PcRaceSetFrameHook`, `PcRaceRollRange`. Rules
N1B relies on:
- a sample already set for the local slot's tick wins over the pad;
- a tick with no sample repeats the newest earlier one;
- session slot k = race slot k;
- humans are slots 0 .. humans-1.

## 8. Open items

1. **The post-race replay** reseeds only `AIrandom` (its own `AIsetseed`), not the per-rider streams, so with
   `rider_streams 1` the replay's AI may differ from the race it shows. That is presentation; a replay hook would
   restore the six states.
2. **The pause menu online:** `activatePauseMenu` still pauses for an unplugged local pad, and a pause stops this
   machine's simulation. The session needs a non-pausing overlay (or to treat it as a disconnect).
3. **The reset fade's allocations** exist on the local machine only, so heap layouts differ between machines after a
   human's reset. Hashes are equal (nothing reads addresses), but a heap-wide rollback restore must not assume equal
   layouts.
4. **Careers online:** the boot's profiles are used, so upgraded stats are not. If they should count, the descriptor
   must carry each human's stats (and the server validate them).
5. **More than 2 humans:** `kHumans` is 2 (`Players[2]`). DESIGN change 10 (`Players[6]`) extends race_players,
   race_camera and the input feed's loop; the descriptor already has 6 slots.
6. **Windows client against the server in real time with a visible window:** checked hidden (§1 (b)). A visible
   window draws more presentation (rand.bx); the 57-group bar is the same.

7. **The presentation stream after a reload** (N1E; done in N1F). On a reload `rand.bx` still parts from a fresh
   load's at AI tick 3, but since N1F no simulation draw comes from it (§10): the cast has its own stream.
   - The fourth load of `d,d,d,d` (aborts 30, 30, 30) matches a fresh run to the race's end, plain and scrambled.
   - N1E's part at race tick 6,390 (`n1e/runs/fxq`, race 4) moved riders 4 and 5 at the same tick (`r4.mat .. r4.rel`,
     `r5.pos`, `r5.mat`, ...): a contact between the two, with no group different before it. It was not `BXrand`:
     the scramble test changes every `BXrand` value and parts nowhere. N1E's own code with the same aborts matched
     to the end in a rerun, and so did six four-load runs with N1F (two alone, four at once under load). It is open
     as an intermittent real-time effect at a rider contact, not reproduced.

## 9. How to rerun (scratch tools)

- `SSX3_RACE_BX_SCRAMBLE=1` (N1F, a test): `BXrandom` reseeded from the clock at the race's seeding, at every frame's
  entry and at every tick's input. Compare with an unscrambled run (`--ignore rand.bx`): identical, or a draw that
  reaches the simulation was found. `SSX3_RACE_CAST=0` turns the cast's stream off (the control).

- `ride2in.py OUT SLOT:SHIFT:FILE|gen ...`: a race input file from pad scripts (S0c's ride shifted to race tick 0)
  or a generated ride.
- `run.sh NAME EXE VAR=VALUE ...`: a hidden run with state hashes. Windows paths go through WSLENV.
- `split.py HASH PREFIX`: one hash file per race of a list.
- Descriptor: `SSX3_RACE_DUMP` on N0F's Multi Play route (COVERAGE §4), then the seed line edited.
- Compare: `compare_runs.py A B`, with `--ignore rand.bx` between different views.
- Reloads (N1E): `SSX3_RACE_ABORT=T[,T2...]` (pc/net/race.cpp, a test fault) leaves race k of an `SSX3_RACE` list
  after race tick T_k, as `PcRaceAbort` does; the list then goes on.

## 10. Who draws `BXrand`, and what reaches the simulation (round N1F)

`BXrand` is the presentation's generator (`BXrandom`). DETERMINISM.md found the simulation never reads it after the
load; N1E found the load's script cast does. N1F logged every draw's caller for a whole race (a debug override of
`BXrand` with `__builtin_return_address`, scratch only): Snow Jam, N1A's descriptor, the same inputs, once with the
local slot 0 and once with slot 1 (two views). "Tick" draws are made between `tick_input` and `tick_end` (inside the
AI tick), "view" draws in `cGame::update` outside the tick (the view's update), "load" draws in the load's frames.

| Caller (file) | Where | Draws, view 0 / view 1 | What it picks | Reaches the simulation? |
|---|---|---|---|---|
| `cSSXScriptEngine::GetScriptFromCategory` (ssxscriptengine.cpp) | load | 2 / 2 | the cast: which pre-race script | **yes** (N1E: the poses, the board probes, ground contact). **Routed** |
| `cSSXScriptEngine::OnStartScript` (ssxscriptengine.cpp) | load (when a script starts) | 0 / 0 on Snow Jam | an actor's variation | **yes** by the same path. **Routed** |
| `cGame::load` (gameload.cpp) | load | 1 / 1 | the offline `GMsrand(BXrand())` | no: `race_seed` reseeds GMrandom after it |
| `tParticleEmitter::randomize` (graphicsman.cpp) | load, tick, view | 657 + 558 + 549, equal | particle seeds | no: particles |
| particle flip, unit vectors (particle.cpp) | load, tick, view | 24; 33,847 / 35,712; 1,767 | particle frames, directions | no: differ by view |
| `cSnowBox` (constructor) | load | 36 / 36 | snowfall | no |
| `cCrowdMan2d::resetSlots`, `spawnMarkers`, crowd timers (ssxapp.cpp) | load, tick, results | 2,700 / 2,942 and 5,002 / 5,486 | the 2D crowd | no: differ by view |
| `tCrowdEventData::GetRandomSample` | tick | 1 / 1 | a crowd sound | no |
| `cOVStateHUD1P::onCreateScreen` | load | 1 / 1 | the HUD's Uber text | no |
| `cSoundSys::SndRand` (bankmanager) | load, tick | 93 / 87 | sound variations (the local rider's) | no: inside the sound seam, by view |
| `cLightMan` flicker (lightman.cpp) | tick | 17,307 / 17,307 (one a tick) | light flicker | no: lighting (the light cache, ROLLBACK §12) |
| `cSplashManager::update` (seg_1F1548.cpp) | tick | 18,134 / 18,134 | snow splashes on the screen | no |
| `cFlagSet` (flagset.cpp) | tick, results | 446 / 446 | flags waving | no |
| `cMeshAnimNode::init` (instanceman.cpp) | tick (ticks 2,955-5,808) | 306 / 306 | a shattered tree's pieces: spin, velocity | no: `cMeshAnimNode::render` draws them (ROLLBACK §12.1) |
| camera shake (camera.cpp, two helpers) | view | 3,356 / 2,416 | the chase camera's shake | no: differ by view |
| the render (`cGame::render`, outside `cGame::update`) | — | 0 / 0 | — | — |

Not drawn on this route, from the source: `cRailModifier` (texture flips: presentation), `cBoardWakeFX` /
`cBoardTrailFX` (presentation), the front end and rewards (`fepopupmisc.cpp`, `beintreward.cpp`: not in a race),
`cBankMonitor` (sound), the model slots' animation phase (`func_00343C60`: presentation), and
`tAvalancheNode::calculate` (an avalanche's nodes). An avalanche event would reach the simulation; no online event
has one. If one is added, its draws need the cast's treatment.

**The fix.** The two simulation draws get a stream of their own in a descriptor race (§3, the cast's stream): the
hook `script_cast` (src/scripter/ssxscriptengine.cpp: one pair around `GetScriptFromCategory`'s pick, one around
`OnStartScript`'s variations; compiled to nothing on the PS2) swaps it into `BXrandom` and out again. It needs no
`BXrand` override and no change to the rollback: the stream lives in the per-rider streams' page.

**The evidence** (Linux, real time, whole races of 18,134 ticks, 57 groups compared, `rand.bx` aside):
- scrambled (`SSX3_RACE_BX_SCRAMBLE=1`: `BXrandom` reseeded from the clock every frame and every tick, the load
  included) = unscrambled, to the race's end;
- the control, scrambled with the cast's stream off (`SSX3_RACE_CAST=0`), parts at AI tick 1: `r2.ground r3.vel
  r3.ground`, N1E's signature;
- a fourth load in one process (`d,d,d,d`, aborts 30, 30, 30) = a fresh run, plain and scrambled.

## 11. Six humans (round N2A, 2026-12-05)

DESIGN.md §6 change 10: an online race seats N humans, one per machine, and 6 - N AI, with N from 1 to 6. A
descriptor must now add up: `humans + mission + ai = riders <= 6` (PcRaceLoad refuses it otherwise). The session was
already 6-slot generic (`kNetMaxSlots`); the game was not. Every fix is host-only. The PS2 build is byte-identical
(tools/elf_check.sh: checksum OK, hybrid byte-identical).

### 11.1 The limits raised on the host (the user's rule on PS2-era limits, 2026-12-05)

| Limit | PS2 | Host | Why | Where |
|---|---|---|---|---|
| `cAI::Players` (`cAI::kMaxPlayers`) | 2 | 6 | one entry per human rider | include/ai/ai.h, dual form; the fields after it move 16 bytes |
| `cFocusMan::Boxes` (`cFocusMan::kMaxBoxes`) | 6 | 12 | a box per human or mission rider (6 at most) and one per script camera in use (one per human) | include/ai/focusbox.h (`HOST_OWN_LAYOUT`); seg_1218.cpp's `sFocusBoxes` view and `cFocusMan_update`'s box array follow it |
| `cReplay::Highlight`, `cReplay::Chapters` | 2 | 2 (kept) | the replay's highlights stay with the first two humans: `findPlayerId` returns -1 past them on the host | src/replay/replaycache.cpp |
| `cReplay::InputCache` | 2 | 2 (kept) | humans 2-5 get their own `cReplayCache` beside it, moved with it at each seek (round N7, SESSION §22.4): the results' replay rides every human's commands | pc/net/race.cpp (`AddReplayCaches`) |

- **Players[6].** `cAI` is polymorphic, so its host layout is clang's anyway (include/layout.h): a dual form needs no
  `CHECK_OFFSET` change. NR1's guards: classic_check identical at -O0 and -O2 (guard 1); tools/port/offset_check.py
  finds no literal offset into `cAI` (guard 2: 55 findings, the baseline, none in `cAI`, `cFocusMan` or `cReplay`).
  `new cAI` allocates `sizeof(cAI)`; every reader of the fields after `Players` uses them by name, apart from
  hand-written views of `cAI`: gamestate.cpp's `cRace` (fixed: `players[cAI::kMaxPlayers + 10]`, with host `offsetof`
  checks against `cAI`); ovstatehud's `sRace_9AD0` (PS2 only, `RETAIL_VTABLES`); computer.cpp's `sAiRiderList`,
  seg_1218's `sGame_1B60.race`, ai.cpp's `sAiObj12A250` / `sAi12B788` (no field past `Players` used).
- **Boxes[12].** On the PS2 a race has at most 5 boxes: 2 humans, a mission rider and 2 cameras. A 6-human race had
  7: six riders and a camera. The 7th overwrote `LastUpdateTick` (the PS2 layout's next field), and the next pass read
  garbage. `addbox` has no capacity check, so the host has room for six riders and six cameras. `cFocusMan` is
  runtime-only, never on disc or in a save; the replay frames store its boxes' positions one by one.
- **Highlight[2], kept, with a guard.** The highlights also live in the replay frames: `cReplayFrame::Ranking[2]`
  and `HighlightEndTick[2]`, carried in a saved replay's frame header (0x20-0x2C), and in `cReplay::Chapters[2]`. A
  6-entry `Highlight` would change the frame and the save format, and no 6-human race plays a replay today. The instant
  replay is for one player only (`endMarkInstantReplay`), and a descriptor race returns to the front end at its finish
  (§3). With the guard, slots 2-5 get no highlights. If an online results screen ever plays the race back, the local
  human's highlights need either a mapping (the local slot into highlight 0) or that wider frame.

### 11.2 What a 6-human race broke

1. **Ten riders.** `cGMMPRaceHandler::init` (the Multi Play game mode) sets `iNumberAI = 4` and takes the back end's
   count only when `bIsNetworkGame` is set. A descriptor race leaves `bIsNetworkGame` 0 (§4), so the load created 4
   computers after the N humans. `Riders[6..9]` then ran over `Players[]`, and `assignPlayer(6..9)` over
   `newRace`. The new hook `race_mp_rules` makes a descriptor race take `newRace.iNumberAI`, as the 2003 network game
   did; with 2 humans both values are 4. Its `raceFinish` estimated the unfinished riders over `iNumberAI + 2`; on
   the host that is now `iNumberAI + NumberOfPlayersAllocated`.
2. **The `cRace` view** in gamestate.cpp (`cGFTrackStartState_preloadUpdate`) read `numPlayers` at the old offset.
3. **Focus boxes** (11.1).
4. **Highlights** (11.1). Found with a hardware write watchpoint (perf_event_open, `HW_BREAKPOINT_W`, on the
   overwritten word; the debug code in scratch): `cReplay::beginMarkHighlight` with player 2..5.
5. **Views.** `cRiderHandler_resetRiderFX` (from `cRider_initOnce`) indexes `cGame::SplashManager[2]` by
   `mViewIndex`. The input hook gives slots 2-5 view 1 until `race_players` sets the views (§4).

### 11.3 The inputs of slots 2-5

`cSSXApp` has two inputs, pads and maps (`Inputs[2]`, `InputPads[2]`, `InputMaps[2]`; `cPadDevice_construct`'s two
ports). A new hook in `cAI::InitPlayers`, `race_player_input`, gives each descriptor human past those two a
`cInputPad` and a `cInput` of its own (pc/net/race.cpp `SlotInput`: host memory, the same on every machine,
rebuilt from the slot's samples each tick by `PcRaceTickInput`, so a rollback never needs it). The map is the
descriptor's (`InputMaps[map]`). Slots 2-5 have no pad device: no rumble, and `PlatInputSetConnected` covers ports
0-1 only.

### 11.4 The audit (N humans)

- `bIsNetworkGame` is 0 in a descriptor race, so the ~38 `bIsHost` and ~52 `bIsNetworkGame` sites take their offline
  branch for every N. Nothing there counts the humans.
- Loops over `Players` are bounded by `NumberOfPlayersAllocated` (ai.cpp, replaycache.cpp, the HUD). ovstatehud's
  `mRiderInfo` counts local players only.
- The script engine's NIS skip reads every player's `Input->Pad`: every slot needs an `Input` (11.3).
- `gamemode`'s boost-bar rule at the race's end reads `Players[0]`: presentation, as before.
- `buildRaceCharacterLineup` gives AI slot k `iCharacters[k]`, so an AI can share a human's character, as with 2
  humans. `cGMMPRaceHandler::init` sets `iCharacters[0..1]` only; the humans' characters come from the descriptor.
- `cDebugMenuScreen_getMaxAIRiders` (the max-AI table) serves the debug front end's menu only. A descriptor sets the
  count directly.
- The §4 table holds for slots 2-5: `race_views` and `race_camera` put the one view on the local slot, whatever it is.

### 11.5 Results

| Test | Result |
|---|---|
| 6 humans, lockstep, the local view at slots 0, 3 and 5 (gen.py pads: forward, jumps, random steering for 2,400 ticks) | identical except `rand.bx` (as in any slot swap, §1): 19,198 ticks; everyone finishes (race tick 18,777); 36 MB, 22 s each |
| 2 humans (the N1A descriptor), unpatched against patched | identical: 16,658 ticks, all 58 groups |
| Offline routes, unpatched against patched (O2.md 8.1): Multi Play bump and punch; Conquer the Mountain free roam; Multi Play to the finish and on through the post-race replay loop | identical: 2,100 / 11,742 / 133,066 ticks, all 58 groups |
| classic_check -O0 and -O2 | identical: 3,000 race ticks |
| Linux loopback sessions, real time: N = 3, 4, 6 | 0 bad hashes (603 / 591 / 579 checked a client); every human finishes; rollbacks: 364 / 526 / 838 a client (mean depth 2.0, max 2-3) |
| The sync test, K=8, WRONG=2, 6 humans (5 remote) | 0 failures over 18,371 rollbacks (6,124 wrong predictions); 2 humans: 0 over 15,831 |
| A 6-human race with hardware watchpoints on `Chapters[2]`, `Chapters[3]` and `Highlight[2].Frame` (the words past the arrays) | the only writers were `cReplay_update` / `_reset` / `_rewind` (their own fields, by name); none from the event or highlight code |
| Linux loopback sessions with a client's link cut for 3 s (N = 3, 6) and a spectator | 0 bad hashes (the spectator too); the server's bot drove the slot for 189 / 194 ticks, then 1 handover; everyone finishes (SESSION.md §10) |
| Linux -O2 session, 6 humans | 0 bad hashes (579 a client); everyone finishes |
| Windows -O2, `tools/online/loopback_race.sh --humans 6` and `--humans 3` (`lat=65`; server latency not applied (role.bat argument split, fixed in N3C: SESSION.md §12.7); re-run with latency: 6 humans 585 checked, 0 bad; 3 humans 566 checked, 0 bad; every process exits 0, all finish: SESSION.md §12.6) | every process exits 0; 0 bad hashes (584 / 565 a client); 6 / 3 finishes |

**Rollback cost with 5 remote humans** (the sync test above, Linux -O0, the last cost line): update 0.221 ms per
re-simulated frame (2 humans: 0.189), point 0.232 ms (0.152), restore 0.464 ms per rollback (0.302). The rollback set
grows with the humans' state: 864 arena pages written in the race. **CPU and memory per race** (the N = 6 session,
280 s): each client 50-53 s of user CPU at -O0, 27 s at -O2, and 228-229 MB at its peak; the server 48.5 s at -O0,
21 s at -O2, and 73 MB. With N = 3 at -O0, a client takes 35-37 s and 227 MB.

### 11.6 Open

1. **Highlights for slots 2-5** (11.1): none today. They matter only if an online race ever plays its replay.
2. **The crash-and-restart reconnection** (`SSX3_NET_RESUME`) was not rerun with more than 2 humans. The link cut
   above exercises the same slot path: absent, the bot, the handover.
3. **`ssx3_online.bat`** still races one scripted rider (PLAYTEST.md (private notes) §7).
4. **Characters:** an AI can ride a human's character (`buildRaceCharacterLineup`, as with 2 humans). The descriptor
   could carry the AI line-up if that should change.
5. **A wrong write past a PS2-sized array** shows up only when something reads the overwritten word. To find the
   writer, put a hardware write watchpoint on that word from inside the process: `perf_event_open` with
   `PERF_TYPE_BREAKPOINT` / `HW_BREAKPOINT_W`, `sample_period` 1 and `F_SETSIG` to a handler that prints the EIP and a
   backtrace. x86 has 4 such watchpoints, and gdb is not installed here. That is how 11.2's highlight write was found.

## 12. The results, then the menus; one view's sound (round N3D, 2026-12-05)

**The results (pc/net/race.cpp `ResultsFrame`, `LeaveToMenus`).** A descriptor race used to leave for the front end
as its flow left the finish line (`PcRaceFinished`); the launcher's client exited there (`SSX3_RACE_EXIT=1`). Now the
results show: `race_hold` runs `ResultsFrame` each frame once the race is over. It logs the overlays as they come
("the results: overlay 12 on top", RACE_FINISHOV, then 11, FINAL_STANDINGS; 15, TOPTIMES, when a top time is set) and
leaves after `SSX3_RACE_RESULTS` seconds (default 30; 0: at once, as before), not while a save overlay (18, 19, 37,
38) is up. `LeaveToMenus` calls `cGame_exit` as the original network game's choice did, disconnects the extra input
ports, routes rumble to port 0 and sets the race idle, so the next race is the menu's. The menu is the debug front end
the client booted into: the real one would risk the user's save with a profile the client never loaded. `SSX3_RACE_EXIT`
and `SSX3_DEDICATED` still exit at the race's end (servers, bots, the tests).

- **The menu (`net_results_menu`, cOVState_FINAL_STANDINGS::onGainTransition).** In a descriptor race FINAL_STANDINGS
  has the original network game's one choice (8, leave) instead of Next Event / Replay / Go To Map / Top Times / Quit.
- **The choice (`net_results_leave`, cOVStateManager_gotoNextOverlay case 8).** It leaves through `LeaveToMenus`
  ("back to the menus (the player's choice, ...)") instead of `cGameComm_localDisconnected` + `cGame_exit`.
- **Standings.** Every process logs them at the race's end ("race 1 standings (rider: place, final score): 0: place
  P, score S; ..." from `cGameModeMan_iRanking` and `uiFinalScores`; "(did not finish)" when set). loopback_race.sh
  compares them with the server's.
- **The replay behind the results (fixed in round G2, below).** With the dev autopilot (`SSX3_TRACK_AUTOPILOT`,
  pc/tracks/race.cpp) the autopilot keeps writing the device pad during the results: the results' cross never
  reaches the menu, the replay
  leaves the first run's path (Snow Jam: every rider apart by race tick 2,000) and rider 0 leaves the course; the
  game faulted 69 s (4,141 frames) into the results of an offline lockstep test. Online clients do not run the
  autopilot and leave after 30 s; whether the replay of a descriptor race follows its first run without the autopilot
  is not measured yet.
  - *Round FR1 (pc/tracks/race.cpp):* the autopilot now lets go of the pad once rider 0 has finished, the race is
    over or a replay plays or has played, and logs each take and let-go; a scripted Cross leaves the results (1.8 s).
    Measured (Snow Jam, 1 human + 5 AI, `SSX3_TICK_LOG=30`, Linux lockstep): the replay still leaves the race's path,
    with or without the autopilot (rider 0: 13 units at replay tick 0, 726 at 1,200, 12,608 at 2,400; HEAD's and
    FR1's tick logs identical; a race with no autopilot at all drifts as much). So the drift is the replay's own.
    Both autopilot runs faulted in the second replay loop (replay tick 2,250); the run with no autopilot played three
    loops with no fault. Still open: tracks/FREERIDE.md §3, §4.
  - *Round G2 (2026-12-06; pc/net/race.cpp, hooks `replay_frame_save` / `replay_frame_restore`): fixed.* The "second
    race" that crashed in `cSpinControl_isGrabPlaying` (R2C2 / R2D: Megaplex at race tick 1,798, Pipedream at 2,290)
    is this replay: the post-race replay restarts the race tick counter. The replay re-simulates the race from its
    frames (every 60 ticks; the first at the countdown's start) with the humans' recorded commands. It left the
    race's path from race tick 2 for two reasons, both the port's:
    1. **The attributes.** The race's end (`race_hold`, "the flow left the finish line") ran `UnpinProfiles`, so the
       replay read the player's own `cBEStatInterface_currentStat` instead of the race's pinned rows:
       `cRider::updateTerminalVelocity`'s speed attribute differed (each rider's terminal velocity tends to 2,777.78
       in the race and to 2,651.5 in the replay; the arena dumps at AI ticks 2-181 differ in that one cRider word).
    2. **The per-rider AIrand streams** (`sRoll`, DESIGN §4.4) are host state: the frame keeps `AIrandom`
       (`AIgetseed` / `AIsetseed`), not them, so the computers drew other gate launches and jumps (Megaplex: rider 4
       left the gate at tick 22 in the race, later in the replay).
    Once off the path, `cReplayCache::updateControlCmd` replays an 8-byte command packed for the control state the
    human had in the race into the one the replay has (it is a union per state: `cPlayer::getControlCmd`), so
    `cSpinControl::update` read a cruise command's byte 2 as a grab id: 16, past `kGrabDB`'s 15 records. Its "cycle
    anim" (the next table's bytes on the host) is anim 0, played on sequencer 0, and the `TimeScale` write to
    sequencer 1's newest sequence wrote through a null pointer (+0x90). The PS2 game has the same unchecked index and
    null write but never reaches them: its replay follows the race (the offline replay on the host does too, below).
    **The fix:** the race's profiles and attributes are kept at its end (`KeepRaceTables`, before `UnpinProfiles`)
    and swapped in for each tick from then to the leave (`PcRaceTickInput` .. `PcRaceTickPadsBack`), the player's own
    in place between the ticks (the results' overlays and any save see them); the per-rider streams and the cast's
    stream are kept with each replay frame (`replay_frame_save`, after `AIgetseed`'s write, by the frame) and put
    back with it (`replay_frame_restore`, after `AIsetseed`). Inert offline (no pinned profiles, `sRoll` off).
    Checks (Linux lockstep, `SSX3_TICK_LOG=1`, 1 human + 5 AI, the autopilot): Snow Jam's replay equals the race at
    every tick of both loops (10,518 ticks; before: apart at tick 2), Megaplex's to the replay's end (17,582 ticks;
    before: apart at 2, the fault at 1,798), -O0 and -O2; back to the menus at the 30 s time-out, no fault. The
    offline debug-FE Snow Jam race's replay equals its race (14,825 ticks, two loops) with and without the fix, and a
    Track Packs Megaplex race's (front end, the autopilot) in 13 loops of 18,135 ticks: offline play never drifted.
    classic_check -O0 / -O2 identical; elf_check byte-identical; override_check 0 findings.
  - *Round RP1 (2026-12-07; SESSION.md 26.5):* the race's tables were a copy of its end put back before every tick,
    but the profiles hold the riders' aggression (`mRelations`: a bump raises it), so each replay tick's bumps were
    undone and the frame's restore of them went to the player's own profiles: a 6-human dense replay left the race at
    race tick 11,187. Now `RaceTablesOut` keeps the tick's tables in the race's set, a frame restores into it
    (`replay_frame_restore`), and the swap back runs after the tick's hash (`PcRaceTickTablesOut`; update_end too).

**One view's sound (`snd_speaker`, `snd_one_view`; src/sound/ssxAudio.cpp).** A descriptor race is Multi Play with
one full-screen view on each machine (race_views), but the game still set the two-player side pan: `PlayPositional`
(Multi Play, a human, no replay) and `BeginChatter` mark the voice, and `Calc3DPos` puts it at azimuth 0xC000 (left,
view 0) or 0x4000 (right). The user heard every voice line and rider sound in the left ear.
- `snd_one_view` (Calc3DPos): in a descriptor race the side pan is skipped; the voice is placed by its position, as
  in single player.
- `snd_speaker` (PlayPositional): a human with no view on this machine (`mViewIndex` -2: another machine's rider,
  race_players) is an AI speaker (its radius, no side pan), so other humans sound as AI riders do in single player.
- Split screen (no descriptor) is unchanged: the Multi Play route (S0g's route_mp3, Linux -O2, lockstep, null output,
  `SSX3_AUDIO_LOG=1`) logs the same 675 SPU2 key-ons with the same volumes before and after (140 hard left or right).

## 13. Player colours, overhead nametags, spectating after the finish (round N3H, 2026-12-06)

The user's test after N3F (PLAYTEST.md (private notes) §13) asked for these. All three are presentation only, host build only and
inert outside a descriptor race. No machine's simulation and no state hash changes (the gates below).

| Piece | Where |
|---|---|
| The colour table | `pc/net/colours.{h,cpp}` (`PcNetSlotColour`) |
| The course-progress widget | hook `net_radar`: three host-only `PC_HOOK` lines in `cHUDRadar::renderTracker` (`src/fe/ovstatetrophy.cpp`) |
| Nametags, spectating | `pc/net/spectate.{h,cpp}` |
| Spectating's input and choice | `pc/hooks.cpp` `tick_input`: `PcNetSpectateInput` before `PcRaceTickInput`, `PcNetSpectateTick` after |
| Drawing | `host/gfx/uigroups.cpp` `render2D`: `PcNetHudUnder` before the HUD state draws, `PcNetSpectateRender` after |
| The drawn view, names | `pc/net/smooth.cpp` (the view follows the watched rider; `PcSmoothDrawnOffset`), `pc/net/race.cpp` (`PcRaceSlotName`) |
| Setting | `net_nametags` (`host/plat/settings.c`, `[online]`, default 1) |

### 13.1 The slot colours

| Slot | Colour | RGB |
|---|---|---|
| P1 | blue | 70, 160, 255 |
| P2 | green: the game's own colour for another human (the widget's human icon) | 80, 224, 16 |
| P3 | orange | 255, 150, 0 |
| P4 | pink | 235, 110, 200 |
| P5 | yellow | 245, 230, 60 |
| P6 | cyan | 0, 215, 215 |

- The same table on every machine: a player has one colour wherever it is shown.
- No slot is red: red is the widget's "you" icon.
- The hues follow the Okabe-Ito set, brightened to read on snow and at night. They are always drawn stroked or
  outlined in black, so lightness and the name tell them apart too.
- The game has no per-player colour. Its split screen draws the other human green on both halves.
- The HUD font's texture draws a colour at about 0.8 of its value, so P3's text shows as (204, 120, 0) on frames.

### 13.2 The course-progress widget

`cHUDRadar::renderTracker`'s icons are textures with their colours baked in:

| Icon | Look |
|---|---|
| 1 | the viewer: a red chevron |
| 2 | a computer: a black chevron, white outline |
| 3 | another human: a green chevron |
| 4 | the arrow for a rider beyond the strip's window: a white triangle |

Their vertex colours cannot recolour them. In a descriptor race, `net_radar` handles another human (any slot, not the
viewer):

- **Phase 1:** its icon becomes the computers' (3 -> 2).
- **Phase 2:** after the icon is drawn, an untextured polygon in the slot colour is drawn over the chevron's black fill.
  `kFill` holds the fill's corners as fractions of the quad: bottom left, notch, apex, bottom right; inset, so the
  white outline stays whole.
- **Phase 0:** its arrow is drawn again over the white one, the vertex colour set to the slot colour times 128/255
  (0x80 is the texture's own).

An icon cut at the strip's end (its height and uvs shortened) keeps the computers' black. Its shape is no longer the
whole chevron's, and the hook tells it from a whole one by its height-to-width ratio. The viewer's red icon and the
computers' black-and-white icons stay the game's. Frames: `review/n3h/` (§13.5).

### 13.3 Overhead nametags

- **Whose:** every other human of the race. Never the local player, never the rider being watched (its data is on the
  HUD), never an AI.
- **Text and colour:** the player's name from the descriptor (12 characters, upper-cased; empty: "P<n>"), in the slot
  colour. The font is the HUD's big stroked one: the mission texts' pop-out element (`D_004768B0[0x3A]`, the font of
  KNOCKOUT, TIMES UP and MONSTER TRICK), drawn with `cOVStateHUD1P::renderText2` (centred, bottom pivot).
- **Position:** projected from the drawn rider's position (with `pc/net/smooth`'s offset) plus `kHeadUp` (150 world
  z units), through the riding camera as `cGame::render` projects the world, into the HUD's 4:3 layout:
  - x = 320 + k·c.x/c.z
  - y = (224 − 0.9333·k·c.y/c.z)·480/448
  - k = 320 / tan(View) · `PcFovScale`
  - Hor+ needs no factor: the native 2D layout maps the 4:3 layout centred, the same part of the picture.
- **Size and fade:** 100% of `kTagScale` (0.42 of the element) up to 2,500 units, then shrinking with distance to a floor
  of 55%. Fully opaque to 6,000 units, faded out by 14,000.
- **Hidden:** behind the camera (z < 100), off screen, before the countdown (`AIS_PreRace`'s rider close-ups), and with
  `net_nametags` = 0 (logged once: `[spectate] nametags on`).
- **Layer:** drawn before the HUD state draws, outside its UI tag (so the native 2D layout keeps them with the world,
  not anchored like a HUD element), in a low 2D layer: under the HUD.

### 13.4 Spectating after the finish

**The flow.**
- Past the line, the local rider gets the game's finish as before: its end-of-race camera and the HUD's finish message.
- 180 race ticks (3 s) later, a prompt appears low in the middle, in the HUD's tag: "SPECTATE", then "L1 / R1".
- Each L1 / R1 press watches the previous / next rider still racing. "Racing" means not finished and not DNF; humans
  and computers alike, in race order (`RaceRanking`). The first press picks the leader (R1) or the last rider (L1).
- While watching, the prompt reads "SPECTATING <NAME>": a human's in its slot colour, a computer's (its character's
  name) in white.
- A watched rider that finishes passes the view on to the next one still racing. When none is left, the view goes back
  to the local rider's end-of-race camera. The race then ends as before, with the results.

**What follows the watched rider.**
- The camera: `cCamera::switchChaseControllerTargetRider`, then `switchCamera_EndPostRace` (the player's riding
  camera). Going back uses `switchCamera_EndRace`.
- The HUD's panel, for a watched human: `cOVStateHUD1P::mRiderInfo[0].rider`. The boost meter, place, points, trick
  texts and the course-progress widget all read their rider through that index.
  - A watched computer leaves the panel on the local rider. The panel reads the rider's `cRiderMetrix` (points, trick
    texts, effects), and only players get one (`cRider::addRiderMetrix`).
  - The first try set an AI's index and crashed in `cOVStateHUD1P_onRender2D` (`getHUDFX_C3F8` on a null metrix).
  - Open: a computer's panel would need a host-side stand-in metrix lent for the HUD's draw only.
- The listener: the game hears from the closest camera (`cSSXAudio_GetClosestCamera1`). Not checked by ear: the tests
  run with null audio.
- `pc/net/smooth`'s drawn view. The world's streamed pages follow the camera (RESIDENCY.md §4.3).

**Unchanged:** pause, the RECONNECTING overlay and the results run as before. Nothing goes on the wire.

**Input.**
- L1 / R1 are read from `SSXApp->InputPads[0]` (the device pad as `cSSXApp::preUpdate` left it), in `tick_input`
  before `PcRaceTickInput` rebuilds the pads. That is once per frame, on a tick's first run, and ignored while the pause
  overlay is up.
- Values 12 and 13 are L1 and R1; a press is a rising edge past 0.5.
- N3G saves and restores the device pads around the rebuild (PLAYTEST.md (private notes) §13, the pause menu's input). Until that
  lands, a held button repeats here as it does in the pause menu.

**Determinism.**
- The simulation reads none of these: every machine already follows its own rider.
- The camera and the HUD are inside the rollback set, so a restore puts back the rider they followed at that point.
- The choice is therefore kept by race tick. A first run notes a press or a pass-on at its tick (a 256-entry history).
  Every run of a tick, re-simulated ones included, sets the camera and the HUD to the rider noted for that tick. A
  re-simulation thus repeats its first run's presentation, including its `BXrandom` draws, which the sync test
  compares.
- `PcRollbackResimulating()` tells the runs apart.

**Test switches.**
- `SSX3_NET_SPECTATE_TEST="T:b,..."` presses `l1` / `r1` on this machine's pad (`PlatInputTestPress`, 6 frames) at
  race tick T, or with `f+N:b` N ticks after the local finish.
- `SSX3_NET_SPECTATE_FROM=T` spectates from race tick T as if the local rider had finished there. Its rider rides on,
  which gives frames and hashes of mid-race targets.
- `tools/online/loopback_race.sh --names A,B` names the descriptor's slots.

### 13.5 Results (fork 76a3eb0b + the N3H patch)

**Windows loopback, race tick 6000 on** (`loopback_race.sh --names HUMAN,BOTTY --keep-hashes --rendered user`, rideB,
`SSX3_NET_SPECTATE_FROM=6000` plus eight scripted L1 / R1 presses):
- The race itself: hashes 503 / 503 checked, 0 bad on each client. Standings agree, and the session ends together.
- The watching order: KAORI, ALLEGRA, MAC, ALLEGRA, MAC, ALLEGRA, BOTTY (the HUD switched: 6TH, 71%, BOTTY's 0
  points), then ALLEGRA. When ALLEGRA finished, the view passed on to BOTTY. When BOTTY finished, it went back to the
  local finish. No crash.
- **The finish window (round N3I): a harness false positive, not a leak.** N3H's check showed the user's file
  differing from the server's in `r1.timers` (and `r1.mat`) at the race-over tick (race tick 14504), BOTTY, the watched
  human, having just finished.
  - It was 4 ticks, identical again after (`compare_runs.py --all --from-state 6`). Over the whole race the same file
    differed in 261 first-run ticks, all in rider 1's groups (`r1.timers` / `slew` / `mat` / `pos`, runs of 4-9 ticks):
    BOTTY is the user client's remote human, and a client's hash file held each tick's first run, so its predicted
    ticks that a rollback later corrected differ from the server's. The window's 4 ticks were one more such
    misprediction, at the window's start; N3F's pick 5 (SESSION.md §15.4) had the same 4-tick run without spectating.
  - No field was changed by spectating, so no reader to fix: N3H's in-race claim holds (the camera, the HUD and the
    listener never reach the simulation).
  - **The fix is the harness's.** A client's hash file now also gets a line for each tick an online rollback
    re-simulated, marked `c ` (pc/net/statehash.cpp `PcStateHashCorrected`, from pc/net/rollback.cpp's online
    correction); `compare_runs.py --corrected` lets the last such line replace the tick's first run, and
    loopback_race.sh's finish window uses it.
  - **Proof** (Windows -O2, fork f4bcd813 + N3I, the same loopback and presses; the user watched ALLEGRA, a computer,
    when it finished at race tick 13566, then BOTTY, a human, when it finished at 14683; the race ends at 14504 on the
    AI's clock, 15,123 ticks): 503 / 503 hashes, 0 bad on each client; standings (place, final score = the finish
    tick) agree; finish window `user identical bot identical` (657 corrected lines in the user's file). With
    `--corrected --from-state 4`, the user's whole race is identical to the server's (rand.bx aside), and so is the
    bot's. The user's first runs differ in 487 ticks, the last run at race ticks 14498-14504: inside the finish window,
    as in N3H's report, and gone once the corrected lines are read. (Fork de7c84b9 + N3I: the same, 460 first-run
    ticks, none in the window.)

**Not reproduced at the real finish.** In the first run without `_FROM` the local rider finished after every
computer, so nobody was left to watch. The prompt and the "past the line" path ran; nothing switched.

**Frames** in `review/n3h/`:
- spectating a computer and a human (HUD switched)
- the prompt
- the tinted arrow
- the widget with 3 humans
- two far nametags

**The first try** set a computer's index on the HUD. It crashed on the null metrix (13.4).

## 14. The spectator's finish message (round CF, 2026-12-12)

**The garbage time** (0.7.0, the user's race video). The player finished, then spectated another rider. On the
switch's frame (under the far switch's black, 13.4's fade), "FINISH! 701:47:31" showed for one frame.
- 701:47:31 is 0x09090909 ticks (2,526,451 s). That is `cGameModeMan::uiFinalScores`' "no time yet": the table's own
  `memset(..., 9, 40)` (gamemode.cpp, the score tables' reset). It is not unset memory, and the index (the rider's
  AI index, 0-5, of 10 entries) is in range.
- `cOVStateHUD1P::onUpdate` sets each panel's centre message (`tHUDRiderInfo::renderCenterAreaDisplay`: 1 the finish
  message, 2 out of time, 3-6 trick and event messages) from the panel's rider. For a rider past the line it also
  sets the filter `0xFFEFFFFF`, the message alone.
- The spectate switch (`Apply`, hook `tick_input`) runs after the UI's update. It moved the panel to the watched
  human, and `onRender2D` then drew the local rider's finish message with the new rider's final score.
- The next `onUpdate` cleared it, so it lasted one frame.
- A watched computer keeps the local rider's panel (13.4: it has no `cRiderMetrix`). So the local rider's FINISH and
  time stayed over the computer's view.

**The wanted behaviour** (the user): while spectating another rider, computer or human, the finish message shows
only if that rider has finished, with their time.

**The fix** (pc/net/spectate.cpp `PanelFinish`, from `Apply` every tick while watching and on the tick it ends):
- the rider shown has finished and the panel is its own: its message (1, or 2 out of time) and the finish filter, as
  `onUpdate` makes them;
- otherwise no finish message, and a panel that just switched starts with no centre message. The next `onUpdate`
  makes the new rider's. On the switch's frame the panel draws nothing: its filter is still the finished rider's.
- Back on the local rider's finish (no rider left, or the watched one finished), its message comes back on that
  tick.
- A fade-out towards another rider (13.4's far switch) holds the local rider's view under the other one's label:
  no finish message there either.
- A watched rider is always one still racing (13.4), so in practice the finish message shows only on the local
  rider's own view.
- One side effect: the race clock (element 0x1A) is drawn after the panels with no layer of its own, so it takes the
  last element's. Under the finish filter that was the finish message's (above 13.4's black); with the message gone,
  the clock now fades with the picture during a far switch's black, then comes back.

A log line marks each case (first runs): `[spectate] race tick T: the HUD's finish message (a time or score) not
shown over rider R (the panel switched to / kept on rider P, its final score 0x09090909)`.

**Proof** (round CF; the Windows client (win32 -O2, D3D11), an offline lockstep descriptor race on Garibaldi (SSX
Tricky): 2 humans + 4 AI, slot 1 a second human on an idle pad, the local rider on the dev autopilot; the spectate test
`f+200:1,f+500:5,f+800:1`). Lockstep makes both builds' frames the same: the switch to the human at frame 15434, to
the computer at 15733, back to the local finish at 19523. Frames in `review/cf/`:

| Frames | 0.7.0's code (fork 265d69c4 + the results' test switch) | The fix |
|---|---|---|
| 15430-15436, the far switch to the human | the local rider's FINISH 00:04:05 through the fade-out, then on the switch's frame (15434) "FINISH! 701:47:31": the play-test frame | no finish message; the human's HUD from 15435 |
| 15734-15790, watching the computer | the local rider's FINISH 00:04:05 over the computer's view, all along | no finish message |
| 19520-19526, back to the local rider's finish | (the same) | FINISH 00:04:05, the local rider's own time |

The log of the fix's run: `the HUD's finish message (a time or score) not shown over rider 1 (the panel switched to
rider 1, its final score 0x09090909)` at each switch to the human, and `... over rider 5 (the panel kept on rider 0,
its final score 0x0000399c)` for the computer (14,748 ticks: the local rider's 4:05).

## 15. The spectator's HUD (round SU, 2026-12-13; fork issues #57, #61, #62)

From the user's 0.7.2 play-test. Three presentation fixes, host build only. Nothing the simulation reads changes.

**Fork issue #62: the course-progress strip at 100% while watching a computer.**
- Cause: a watched computer leaves the HUD's panel on the local rider (13.4: a computer has no `cRiderMetrix`).
  `cOVStateHUD1P::onRender2D` draws the strip (`cHUDRadar::renderTracker`) for the panel's rider, so it showed the
  local rider, past the line: 100%. A watched human's panel is its own, so its strip was right.
- Fix: hook `net_tracker_rider` (in the draft `host/drafts/cOVStateHUD1P_onRender2D.cpp`, before the strip draws;
  `pc/net/spectate.cpp`). While this machine watches a rider, the strip shows that rider:
  - its percentage;
  - the strip's window around it;
  - its mark as the viewer's red chevron. The local rider then shows as another human, in its slot colour, as when
    watching a human.
- `onUpdate` updates the strip's slots (every rider's distance) for all riders either way.
- The rest of a computer's panel (place, speed, boost meter, points) still does not show (TODO.md (private notes)).

**Fork issue #61: the race clock drawn stretched while watching a computer.**
- Cause: `cOVStateHUD1P::renderTime1` sets no draw layer. The clock (element 0x1A, drawn after the panels) takes the
  last element's layer.
  - Watching a human, that is one of the human's panel elements (a 2D layer: the table's are 10 and up).
  - Watching a computer, the local rider's finished panel draws nothing. `onUpdate`'s finish filter (0xFFEFFFFF)
    leaves only the centre message, and round CF's `PanelFinish` (14) clears that. The clock is then drawn in the
    reset draw state's layer, under 9.
  - The native 2D layout (`host/gfx/overlay.cpp`, round S10) takes a draw below layer 9 for the world's: no group, no
    anchoring, stretched to the picture's width like the 3D. At 4:3 nothing shows. At 16:9 the glyphs and gaps were
    4/3 as wide (the play-test screenshots 08 and 09); at 21:9, 7/4.
  - It came with CF (0.7.1). Before, the local rider's FINISH message stayed over a watched computer, and the clock
    took its banner's layer (element 66: 11).
- Fix (host, in the draft): when the layer in force is under the 2D layers, the clock takes its own element's layer
  from the HUD's table (10). Every other case keeps the PS2's way (the last element's layer).

**Fork issue #57: the prompt over the trick's name and the recover meter.**
- The prompt (13.4) sat at 402 (the label's bottom) and 418 (the buttons' middle) of the 640 x 480 layout. That is
  inside the watched rider's panel. Measured on frames:

| Element | Place (640 x 480 layout) |
|---|---|
| The trick's name (0x1D) | bottom at 450, a line about 16 high, wrapping upwards: two lines reach 418 |
| The recover meter's help line, "RECOVER =" and the Square glyph (0x37) | about 416-435 |
| The recover meter (0x36) | 442-454 |

- The buttons covered the help line and touched a one-line trick name.
- Now 368 and 384 (34 higher; `kPromptY`, `kButtonsY`): 22 above the help line, 24 above a two-line name.
- Nothing else of a race's HUD is there. The boost meter and the strip are at the sides (anchored to the edges on a
  wider picture), the place and points at the top.
- The same at 4:3, 16:9 and 21:9: the native 2D layout keeps the centred elements' 4:3 relations at every width.

**Proof** (fork ac32bab6, 0.7.2's code, against the three commits; the Windows client, win32 -O2, D3D11, hidden).
- The race: an offline lockstep descriptor race on Snow Jam, 2 humans + 4 AI.
  - The local rider rides on the dev autopilot (`SSX3_TRACK_AUTOPILOT=1`, which also drives a retail course).
  - Slot 1, the second human, rides a pad script: forward, a jump every 4 s with an R1 grab, every third grab held to
    the landing (wipeouts: the recover meter).
  - The spectate test `f+200:r1,f+400:1`: the local rider finishes 1st at race tick 10756; R1 watches NATE (a computer)
    from frame 11672; NATE finishes, and the test watches P2 (the human) from frame 11901.
- Both builds at 1280 x 720 (16:9) and 1680 x 720 (21:9), and 960 x 720 (4:3) for the layout. Lockstep gives
  them the same frames.

| Frame | 0.7.2 | The fix |
|---|---|---|
| 11700, watching NATE | the clock stretched (4/3 at 16:9, 7/4 at 21:9); the strip at 100% | the clock as wide as a watched human's; the strip at NATE's 98%, NATE the red mark |
| 12060, watching P2 after "Switch 50/50 Rail" | the buttons touch the trick's name | 24 clear above it |
| 12140, P2 wiped out | the buttons over the recover help line | clear above the help line |

- The shots are kept out of git (game frames), with the round's backup.
- The clock watching a human is the same in both builds (its layer comes from the human's panel).

**Gates.**
- The PS2 build: elf_check byte-identical (the plain build's checksum, and the hybrid build).
- Static checks: fmt 0 SHORT; override 0 findings (196 hooks); pun_check at its baseline (91 283 55 0 1); trap 0;
  ODR 5 (the baseline's).
- The Linux, win32 and server builds link.
- The simulation reads none of it: the hook returns at once outside a spectating descriptor race, and the clock's
  layer is a draw state's. net_selftest PASSED.
- A Windows loopback race (`loopback_race.sh --keep-hashes --rendered user`; the user client spectating from race
  tick 6000 with six presses, watching KAORI and MAC, two computers, for most of race ticks 6211-10400, its HUD
  drawn): 515 / 515 hashes, 0 bad on each client; the finish window identical; standings agree.

## 16. The PA while spectating (round ANN, 2026-12-15)

The user's 0.8.2 report: flipping through the riders after the finish made the PA call out the player's own rider as in 1st place
and on Snow Jam over and over. The PA's spots (world audio trigger 77) fire where the
view camera is, and spectating (13.4) puts the camera on the watched rider; the line speaks of the view's focus
rider, the local one. Since round ANN the PA (speech identity 11) says nothing on this machine from its first switch
to the race's end (`PcNetSpectateStarted`, pc/net/spectate.cpp, by the choices noted by tick; hook `speech_request`,
pc/net/announcer.cpp). The riders' own lines, the DJ and the arcade voice stay. Causes, the PS2's rules and the proof:
port/AUDIO.md, "The PA online".

## 17. The watched rider's own sounds (round SS, 2026-12-17; fork issue #105)

The play-test report: spectating after the finish, and in the replay viewer, you hear your own rider's sounds (the trick
points ticking, the boost, monster tricks, the recover taps, uber landings) and never the watched rider's.

**Why.** Those are the player's own sounds: non-positional, played only for a local human (`mIsHuman && mIsLocal`, the
test inside each sound function, src/sound/soundsys.cpp), with their per-view state indexed by the rider's
`mViewIndex`. Spectating (13.4) moves the camera and the listener, so the positional sounds (the board, the riders'
voices) already followed the watched rider by distance, but these stayed the local rider's. In the replay viewer the
viewer's slot rides on, so all of its sounds played over the rider shown. The game's own replay mutes them
(`cSSXAudio::ReplayMode`); the port's viewer re-simulates, so it is not that replay.

**Since round SS** (pc/net/watchsound.cpp): while this machine's view is on another rider (the spectate choice of the
simulated tick, the replay viewer's too), that rider is the audio's player, as a local player would be:
- three host-only hooks at the sound subsystem's own tests: `snd_player` (24 functions: the turbo, the points, the
  recover hits, uber and monster landings, max power, tweaks, walls, icons, handplants...), `snd_player_view` (the five
  per-view sites: the watched rider is view 0, the local rider view 1, a view a descriptor race never shows) and
  `snd_focus_rider` (the arcade voice's boost / result / checkpoint lines, the 1st place chime, the super-uber line);
- the boost bar's rising ticks and the uber countdown's beeps (round N11's `boost_bar_rider`) follow the watched
  rider when it has a HUD bar;
- at each switch (L1 / R1, a watched rider's finish, the view back home), the old player's loops stop (the turbo, the
  uber spin) and the new one's state is taken up, so the switch itself makes no tick, beep or line; a boost under
  way starts its loop.

**Limitations (the engine's, not hacked around):**
- A computer's `cRiderMetrix` has no HUD effects (they are made only for a rider with a view,
  `cRiderMetrix::linkToRider`), and the game ties the points ticks, max power, the uber spin and the boost bar's
  ticks to them: a watched computer plays its boosts, tweaks, uber landings, recover taps, walls and icons, but none
  of those (the same cause as its HUD panel, 13.4).
- A watched remote human is predicted online, as its pose is: a press's sound comes late by the rollback (once); a
  held input predicted past its release can start a sound the corrected ticks do not make (the sound seam stops it
  if still playing). The replay viewer has no prediction. Option if the user hears it: remote riders' player sounds
  from confirmed ticks only (always late by the input latency, never wrong): TODO.md (private notes).
- The riders' voices, the board and body loops, the crowd, the music, the finish and the PA stay as before (the local
  player's, or positional at the camera: rounds HS, MUS, ANN). Moving them to the watched rider is a later round's
  (TODO.md (private notes)).

Offline games and the PS2 build keep the game's rule (no spectating; the hooks compile to nothing on the PS2).
`SSX3_NET_WATCH_SOUND=0` keeps the game's rule (comparisons); `SSX3_SND_PLAYER_TRACE=1` logs each call while
watching. Design, measurements and proof: port/AUDIO.md, "The watched rider's sounds".

## 18. A live spectator (round SV1, 2026-12-18; 0.9.6)

The game's half of lobby spectators: SPECTATORS.md section 10 (the session's half: SESSION.md 43). In short:
- A client the race server accepts as a spectator (a hub token's slot 0xFF; `PcNetHubConnect` slot 0xFF or -1)
  loads the race with a human slot presented (slot 0), every slot's inputs from the server's frames, and
  `PcRaceSetSpectator(1)`: `PcRaceSpectator()` holds to the next load, `PcRaceOwnSlot()` is -1 (the presented slot is
  not its own).
- spectate.cpp treats it as the replay viewer (`Viewer()`): L1 / R1 from the first tick, `SPECTATING <NAME>`, the
  leader shown from the race's start.
- The presented slot's leaks closed: a watched computer's panel hidden (hook `net_panel_flags`, the clock and the
  course strip stay), no rumble, no own row in the results, the heat card and the standings, no Free Ride reset
  prompt, the PA silent, no "you" on the loading screen.
- The pause menu's Quit reads `Stop Watching`; a spectator host's End Match goes through the hub.
- A rider's HUD shows the eye count (the spectators watching it, from the race server's WATCHERS): an eye chip
  right of the race clock, hidden at 0.
