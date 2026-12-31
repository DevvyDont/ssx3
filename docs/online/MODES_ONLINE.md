<!-- Published copy of the working note online/MODES_ONLINE.md (privacy-scrubbed and regenerated): do not edit it here. -->

# Online Free Ride, Slopestyle, Big Air and Super Pipe for 2-6 humans: the design (round O1, 2026-12-06)

The user (2026-12-06): whether to start Free Ride and Slopestyle / Big Air online now or first make 2-6 player races robust

Main's answer: harden races first (round N11, running meanwhile), and design the modes now, in notes; implementation
after the user approves this design. This is that design: notes and measurements only, no code lands. Player-visible
text says "Slopestyle" (memory mode-name-slopestyle); identifiers keep "freestyle". Read with DESIGN.md (the model),
RACE.md (the descriptor), SESSION.md §20-25, RESIDENCY.md, docs/port/MODES.md, CAREER.md and docs/tracks/FREERIDE.md
/ FREESTYLE.md (the single-player versions on imported tracks). Evidence tags as elsewhere: [M] measured this round,
[C] read in the decomp (src/), [I] inferred.

## 0. The answer, in plain terms

- **The trick events are close.** SSX 3 already has an online version of Slopestyle, Big Air and Super Pipe: the
  2003 online game's and Multi Play's (game path 2, handler `cGMMPSlopeHandler`), two humans on the course at once,
  one shared clock, the best score wins. Our descriptor runs it today [M]: 2-human Big Air and Super Pipe run to the
  results with no fault, and a 6-human Super Pipe passes the rollback sync test with wrong predictions (0 failures).
- **Two two-player limits break 3-6 humans** [M]: (1) the results rank only riders 0 and 1
  (`sortScores(2)`): with 6 humans the best score placed 5th; (2) Slopestyle's checkpoint counter is a 2-entry array
  indexed by the rider: the first checkpoint a rider 2-5 takes writes past it, and the game hangs (3 humans) or
  crashes (6 humans). A scratch switch that ignores those riders' checkpoints lets 3 and 6 humans ride to the
  results. Both are small host-only fixes in the M1 slice below; the rest is lobby, HUD and results work.
- **Free Ride is a different job.** Retail SSX 3 has free ride only inside Conquer the Mountain, for one rider. Its
  world follows that one rider: world-script triggers that any human rides through load a new location and unload
  every section outside it, and one rider's station menu or event start stops or switches the whole session. Six riders
  spread over a peak therefore need a host-side section manager that keeps the union of the riders' locations, on
  the rollback timeline. Measured below (section 3); planned as M2 (one location) and M3 (the whole peak).
- **Recommendation:** M1 (the three trick events, 2-6 humans, humans only) right after N11; M2 (Free Ride on one
  location, e.g. a backcountry run, as a timed session) next; M3 (Free Ride across a peak) only after M2 has been
  played; whole-mountain and cross-peak free ride stay with online Conquer the Mountain (stretch).

## 1. How each mode works in SSX 3

### 1.1 The events and their locations [C: include/be/beintnewrace.h]

| Mode (game mode / event) | Locations (`eBELocationID`) | Peak 1 event (single event) |
|---|---|---|
| Slopestyle (`kGAMEMODE_SLOPESTYLE` 1 / `kGAMEEVENT_SLOPESTYLE` 1) | `ASS1` 5, `DSS2` 6, `ESS3` 7 | R&B |
| Big Air (2 / `kGAMEEVENT_BIGAIR` 3) | `ABA1` 8, `CBA2` 9, `EBA3` 10 | Crow's Nest |
| Super Pipe (`kGAMEMODE_HALFPIPE` 3 / `kGAMEEVENT_SUPERPIPE` 2) | `BHP1` 11, `CHP2` 12, `EHP3` 13 | The Junction |
| Free Ride (4 / `kGAMEEVENT_FREERIDE` 12) | the career's world (stations `HUB_A`-`HUB_E` 17-21, backcountry `ABC1`-`EBC3` 14-16) | none (career only) |

**Online's valid combinations (round HL2; HUB.md section 31).** An online event runs only on its own courses. The
table is the game's own: `cBENewRaceInterface::getLocationDefaultGameEvent` / `getLocationDefaultGameMode`
(src/be/beintnewrace.cpp, matched) give each location its event and mode, `getDefaultGameMode` and gameEventDB's
`iValidMode` each event its mode; the locations' file names say the same (`RA` race, `SS` Slopestyle, `BA` Big Air,
`HP` the half pipe, `BC` backcountry):

| Event (online name) | mode / event | Courses (`eBELocationID`) | Formats | Path |
|---|---|---|---|---|
| Race | 0 / 0 | 0-4 (`ARA1`-`ERA5`) | none | 2 |
| Slopestyle | 1 / 1 | 5-7 (`ASS1`, `DSS2`, `ESS3`) | Jam, Showoff | 2 |
| Big Air | 2 / 3 | 8-10 (`ABA1`, `CBA2`, `EBA3`: Much-2-Much is 10) | Jam, Showoff | 2 |
| Super Pipe | 3 / 2 | 11-13 (`BHP1`, `CHP2`, `EHP3`) | Jam, Showoff | 2 |
| Free Ride | 4 / 12 | 14-16 offered (`ABC1`-`EBC3`; the stations 17-21 are the game's too, not offered) | none | 0, `freeride 1` |

Location 22 (an imported track) takes any of them, and location 0 under `SSX3_DEV_TRACK` (the dev selector's imported
course). Track Packs tracks race online from round TN (release 0.7.0; SESSION.md section 38): the descriptor's
`track <pack> <ENGINE> <race|freestyle|freeride> <hash>` line names the pack, the course and the world, and every
machine checks the course's content hash before it loads anything (a machine without the pack, or with another
conversion, is refused with the reason). Race (with AI), Slopestyle as Jam and Showoff on a course with a freestyle
world and a Showoff clock, Free Ride in private lobbies, heats as on SSX 3's courses. The hub offers them from round
TO (section 23; HUB.md 47).

The fourth Peak 1 freestyle entry of Single Event, Happiness Jam, is the backcountry points event
(`cGMRivalPointHandler`, location 14; FREESTYLE.md §7.3); it is not part of this design.

### 1.2 The trick events: one handler per game path [C: src/main/gamemode.cpp]

`cGameModeMan::initGameMode` picks the handler by game path. All three trick events share each handler.

| | Career (path 0) | Single Event (path 1) | Multi Play and 2003 online (path 2) |
|---|---|---|---|
| Handler | `cGMBigAirHandler` (0x7C) | `cGMBigAirHandler` | `cGMMPSlopeHandler` (8 bytes: vptr + `short LastCheckpointHit[2]`) |
| Heats | 3: heat 1, heat 2 (a retry), the final heat 3 for a top-3 place; scores summed per heat (`uiScore[3][10]`) | the final heat only | the final heat only (`iHeatNum` 3, `bIsLastHeat`) |
| Riders on the course | the human + `iNumberAI - iSimAI` AI | the human + 1 AI rider in Slopestyle (`iNumberAI` 5, `iSimAI` 4); the human alone in Big Air and Super Pipe (`iSimAI` 5) | the humans only (`iNumberAI` 0, `iSimAI` 0) |
| The other scores | simulated: `fillScoreTable` asks `cBENewRaceInterface_getSimThreshold` for each simulated rider's score per heat | the same | none: every score is ridden |
| Clock | `getTimeLimit(race, heat)` x 60 (simDB per location and heat) | the same, heat 3 | `getTimeLimit(race, 3)` x 60, one clock for both riders |
| Slopestyle checkpoints | each adds its seconds to the clock (`riderCheckpointHit`) | the same | only the rider whose checkpoint count passes the other rider's adds them (the leader extends the shared clock) |
| Ranking | `sortScores(iNumberAI + 1)` | the same | `sortScores(2)` |
| Career effect | `recordDifficultyWin / Loss`, unlocks, points | none | none |

- **Scoring** is the rider's trick points, `cRiderMetrix::Totals.TotalPoints` (tricks, multipliers, the point
  icons); there is no judging. `raceFinish` stores it when the rider crosses the finish.
- **The clock running out** before the finish is a did-not-finish with score 0 (`cRider::updateFinishTest`,
  `cGameModeMan::bDidNotFinish`; FREESTYLE.md §11.2). In Big Air and Super Pipe the riders normally finish well inside
  it [M: section 4].
- **The end:** `cAI_isRaceFinished` once every rider has finished or timed out; then Finishline, PostEvent and the
  results (`cOVState_FINAL_STANDINGS`) over the replay, as for races (COVERAGE.md §2).
- **Medals:** gold / silver / bronze icons by the first three rows in a final heat; in Multi Play's trick events
  the better human's alone, none on a tie (round N7 applied it to every human of a descriptor race:
  `PcHook_net_results_medals`).
- **HUD:** one view per client online (`cOVStateHUD1P`). For events 1-3 its flags row has the standings panel (flag
  0x10): the local score slotted into the top three of `uiFinalScores`. Offline those are the simulated scores; in
  path 2 they are filled only as riders finish, so live opponents show 0 until then [C: host/drafts
  cOVStateHUD1P_onUpdate.cpp].
- **Contacts** between riders are the same simulation as in races (shoulder checks, knock-downs) [I]; the sync
  test covered Multi Play contact in races (COVERAGE.md §4).

### 1.3 Free ride [C: gamemode.cpp, game.cpp, seg_1FBE38.cpp; CAREER.md; FREERIDE.md]

- **Where it exists:** only in Conquer the Mountain (path 0). `cGMFreerideHandler::init`: one rider
  (`iCharacters[humanRider]`), no AI, no clock, no point target, results locked, `bIsTimedEvent` 0. The AI's
  state is `AIS_Freeride` (2); the gate is skipped (`cGFGateState::gainFocus`, modes 4-6). On path 2 the event
  falls to `cGMMPRaceHandler` (`initGameMode`'s default): Multi Play has no free ride.
- **Its world is one location at a time.** `cSectionMan` (one per game) holds a current location (`+0x1BC`); its
  `load` and `activate` unload every section outside the new location's list (the skies excepted). Locations change
  through the world scripts' `Section` command (load, activate, user select) and `SetGameMode` (an event start),
  run by whichever rider's script fires, **if that rider is not a computer** (`!isComputer()`: any human).
  Each change goes SectionLoad (11) -> TrackStart (10) -> Riding, the rider riding on through it (CAREER.md).
- **Riding into an event** (`SetGameMode` -> `cSectionMan::eventbegin`, path 0 and game mode 4 only) switches the
  whole game into that event: EventStart, PreEvent (waits for Cross), the event's rules.
- **Its end:** none; the career leaves through the pause menu's Transport or the lodge. Track Packs' standalone Free
  Ride (FR1, pc/tracks/freeride.cpp) gives an imported track an end (its finish line) and shows the points
  challenge's screens; a retail peak's standalone free ride is FREERIDE.md §4 item 4 (not built).
- **What is tracked:** the trick points (`Totals.TotalPoints`), and in the career collectibles and money (the HUD's
  free-ride row, event 12).

### 1.4 Every two-player (or one-player) limit met, for 3-6 humans

| # | Limit | Where [C] | Effect with 3-6 humans | Evidence |
|---|---|---|---|---|
| L1 | `sortScores(2)` | `cGMMPSlopeHandler::raceFinish` | only riders 0 and 1 are ranked; riders 2-5 keep places 3-6 by index, whatever their scores; the medal follows | [M] ba6, sp6, ss6cl |
| L2 | `short LastCheckpointHit[2]` in an 8-byte object, indexed by `cRider::getAIIndex()` (`cRiderMetrix::evCheckpoint` -> `riderCheckpointHit`) | `cGMMPSlopeHandler` | Slopestyle: riders 2-5 write past the handler's allocation at their first checkpoint: a hang (3 humans) or a crash (6) | [M] ss3, ss6 (exit 139), confirmed by the scratch switch |
| L3 | the leader rule compares a rider with "the other" of riders 0 and 1 only | `cGMMPSlopeHandler::riderCheckpointHit` | rider k extends the clock when it passes rider 0's count, not the field's | [C] |
| L4 | `iCharacters[0..1]` / `iCheatCharacters[0..1]` set, the rest -1 | `cGMMPSlopeHandler::init` | none seen: the descriptor gives each human its character (as for `cGMMPRaceHandler`, RACE.md §11.4) | [M] the worn lines |
| L5 | the standings panel shows `uiFinalScores` (finished riders only) | `cOVStateHUD1P::onUpdate` | live opponents' scores read 0 until they finish; closed in round UX2 (HUB.md 28.1: the live panel) | [C] |
| L6 | the bragging-rights records, the replay's input caches, the results' rows and medals | (rounds N7, N10) | already handled for 6 humans in races; the same code serves the trick events | [M] ba6, sp6 results |
| L7 | free ride: one rider; one `cSectionMan` location; any human's trigger moves it | `cGMFreerideHandler`, `cSectionMan::load / activate`, `SectionFunc` | other riders' sections unload under them | [C], [M] section 3 |
| L8 | free ride: no start position for riders 1-5 | the location's start (one point) | riders 1-5 spawn at unrelated points far off the course and are reset near the start after 2,500-3,000 ticks | [M] fr6i0 |
| L9 | free ride: a trigger's game state is global | `SectionFunc`'s UserSelect commands, `SetGameMode` -> `cSectionMan::eventbegin` | one human's station prompt (UserSelect) or event gate stops everyone's free ride | [M] UserSelect at AI 4,385 (fr1s, fr6s); [C] the event start |
| L10 | free ride: no intro, no countdown | the descriptor's `intro 1` release | `intro 1` crashes at the release (`cOVStateManager_gotoNextOverlay` on no overlay); `intro 0` runs | [M] fr1, fr6 |

Round N11 (hardening races) audits pc/net, pc/hub and the races' two-player limits; L1-L3 and L5 are in the trick
events' handler and HUD, outside that audit (STATE_n11: see section 7).

## 2. What online needs, per mode

### 2.1 The descriptor and the lobby

The descriptor already carries location, path, mode and event (RACE.md §2). Each mode online:

| | Slopestyle | Big Air | Super Pipe | Free Ride (M2 / M3) |
|---|---|---|---|---|
| path / mode / event | 2 / 1 / 1 | 2 / 2 / 3 | 2 / 3 / 2 | a new host-only online free ride on path 2 (not path 0: no career, no transport, no events) [I] |
| locations | 5-7 | 8-10 | 11-13 | M2: one location (e.g. a backcountry run, 14-16); M3: a peak |
| humans / AI | 2-6 / 0 | 2-6 / 0 | 2-6 / 0 | 2-6 / 0 |
| new fields | `runs` (1 by default; see D2), `clock` (the game's, or a lobby value) | `runs`, `clock` | `runs`, `clock` | `session` (seconds), `spawn` (start spread), `events` (0: event gates ignored) |

Lobby options (the hub's Quick Match has a "Slopestyle" tab waiting for this: pc/hub/hubpages.cpp): the event
(Slopestyle / Big Air / Super Pipe), the course, the run count, My Rules toggles that every rider shares (full boost,
no ubers ...: the game's `My Rules` list, MODES.md), and later the peak for Free Ride.

### 2.2 Authority, start and end

- **The server simulates, as for races** (DESIGN.md §0): inputs only, rollback on the clients. The trick events are
  the same `cAI` race loop with a different handler; nothing new on the wire. [M] the 6-human Super Pipe and the
  2-human Big Air pass the sync test (K = 8, wrong predictions) with 0 failures.
- **Start:** the countdown and the gate, as races (the barrier and the intro release work: [M] every trick probe).
- **End:** every rider finished or timed out (the game's rule). The finish -> results gate (`PcRollbackGateOnly`,
  finish + 32) applies unchanged [M: the sync runs end 32 ticks after the plain runs].
- **Several runs** (D2): the game's online event is one run. A best-of-N would restart the heat per run on every
  machine at the same tick (the restart path exists: the post-race menu's Restart, COVERAGE.md §5), keeping each
  rider's best (the career's per-heat `uiScore` table is the model). Host-only, in the handler.
- **Free Ride:** a timed session (D3) that ends for everyone at the same server tick; each rider's points shown as a
  results table at the end; or no end and a leave button (the hub's).

### 2.3 Results and rewards

- The trick events' results screen is the races' (`cOVState_FINAL_STANDINGS`): place, rider, score; DNF rows; the
  medal of the best human (the game's Multi Play rule) or of every human in the first three (D4).
- To the backend: per rider, score, DNF, and later the run scores (DESIGN.md §6 item 18).
- Career: none (the user's rule for standard play, HUB.md §13: maxed stats, no save effect). Career rewards belong
  to online Conquer the Mountain (D5).

### 2.4 Spectating, rejoin, bots, collisions, HUD

- **Spectating** after the finish: the races' (RACE.md §13.4), unchanged; in Free Ride, any rider at any time.
- **Rejoin:** the dropped rider continues under the server's input bot (DESIGN.md §4.6). A bot that rides forward
  scores little in a trick event; that is the game's fairness question (D6: the bot's score counts, or a DNF).
- **AI fill:** none in the trick events online (the game's Multi Play has none; Big Air and Super Pipe single events
  put no AI rider on the course either; their AI are simulated scores). Optional "ghost" targets: the simulated
  scores (`getSimThreshold`) shown as the medal thresholds (D1).
- **Collisions:** on, as in races and Multi Play (the game's own); a lobby option "no contact" would be a new rule
  (D7).
- **HUD for six:** the 1P HUD plus the nametags and slot colours (RACE.md §13); the standings panel needs live
  scores (L5): a host-only form that reads each rider's `Totals.TotalPoints` while riding. *Done in round UX2*
  (HUB.md 28.1: hook `net_hud_standings`, the top three by live score in place of the course place).

## 3. Free Ride's world: measured

### 3.1 What the game does with six riders

Runs fr1s / fr6s: the debug build d3 logs every `Section` command and `cSectionMan::load / activate`.

| AI tick | Rider | World script | Effect on everyone |
|---|---|---|---|
| 0 | - | `activate(14)` | Happiness (`ABC1`) current |
| 2,421 | 0 | `Section` Load, script location 18 -> `load(17)` (`HUB_A`, mode free ride) | location 17 queued; **every section outside its list unloaded at once**, Happiness's top among them |
| 2,998 | 3 | the same Load (rider 3 reached the trigger) | nothing new (6 humans only) |
| 3,061 | 0 | Activate -> `activate(17)` | SectionLoad -> TrackStart -> Riding; the descriptor's race tick restarts here |
| 3,818 | 3 | SkySwap | the sky swap flag (6 humans only) |
| 4,385 | 0 | UserSelect | the game enters UserSelect (the station's menu): every rider stops |

- **Riders 1-5** spawned off the course (L8), were reset onto Happiness's top from AI ~2,500, and after rider 0's
  Load fell through the void at the fall speed cap (3,333 units/s; 2-7 of 35 tick-log samples per rider after AI
  2,421) and were reset again, until from AI ~3,450 they sat stuck at the void's edge (x ~ -40,500, speed < 400):
  the endless out-of-bounds respawn MODES.md (C1) described for one rider, here caused by another rider's trigger.
- **Rider 0's ride is the same with 1 and 6 humans** (identical positions at every logged tick to AI 3,001): the
  simulation is otherwise unaffected, and deterministic (the hashes of two runs agree).
- **So:** a shared free ride cannot follow the game's one-location rule. M2 holds one location for the session and
  ignores the world's section triggers; M3 replaces the rule with a per-rider location and the union.

### 3.2 What must be resident, and the memory budget

Sizes from RESIDENCY.md §2 (decoded pages, round N0C) [M], the budget [I]:

| Case | Server and every client (simulation: sections) | Each client only (hull pages: textures, light maps) | PS2 limit |
|---|---|---|---|
| M1 trick events | the event's location: 4.6-6.3 MB, constant | 4-6 pages around its camera, 3-5 MB | fits (53 x 128 KB = 6.6 MB) |
| M2 one location | the same: one location, constant | the same | fits; nothing raised |
| M3 a peak, 6 riders in up to 6 locations | the union of the riders' locations: up to the whole area set, peak 1 (areas A + B) 26.8 MB, peak 2 (C + D) 27.3 MB, peak 3 (E) 19.8 MB | its own camera's pages (the presentation pool, RESIDENCY H1) | the section pool (6.6 MB) must be raised; the arena has ~29 MB free below 64 MB |
| Riders on two peaks | two peaks' unions plus a second sky (the sky pool holds two skies: 2 x 16 KB) | the same | not possible in the game (one location, one Transport); with online Conquer the Mountain |

- **The server** loads sections only, never hull pages (as for races). For M3 it holds the same union as the
  clients, since every machine re-simulates every rider.
- **Raising the PS2's limits (memory pc-raise-hardware-limits):** M3 raises the section pool's block count
  (`cWorldMemoryMan_m_BlockMemType`'s 0x35 blocks of 128 KB), host-only. A whole peak's union (up to 27.3 MB) and
  the 16 MB presentation pool proposed by RESIDENCY H1 do not both fit below 64 MB (the 24-bit address tags); M3
  therefore either caps the union (for example three locations at once, ~18 MB: a fourth rider's new location waits
  or that rider is reset) or first lifts the 24-bit limit on the host. Recommendation: the cap, measured in M3.
- **Not measured here:** six riders deliberately spread over Peak 1 at once (the scripted riders cannot be placed:
  L8 puts them off the course, and a debug warp per rider is M3's first test tool). The table's union is the bound.

## 4. Probes (the descriptor, offline lockstep, Linux -O2, fork a58a5e4f; scratch only, no fixes)

All runs: `SSX3_RACE` with a hand-written descriptor (path 2 unless noted), every slot from one ride file (forward,
a jump every 300 ticks, R1 and a spin in the air), state hashes every tick, the tick log every 60 ticks.

| Run | Event, humans | Result | Notes |
|---|---|---|---|
| ba2 | Big Air (Crow's Nest, location 8), 2 | to the results, race tick 4,152; 1,560 / 1,020 | clean |
| ba6 | Big Air, 6 | to the results, race tick 3,598; places 2, 1, 3, 4, **5 (3,138: the best)**, 6 | L1 |
| sp2 | Super Pipe (The Junction, 11), 2 | to the results, 4,422; 2,610 / 2,610 (a tie: the same inputs) | clean |
| sp6 | Super Pipe, 6 | to the results, 4,455; rider 1 first (4,410), then rider 0 (610) above rider 2 (1,020) | L1 |
| ss2 | Slopestyle (R&B, 5), 2 | to the results, 5,868: both DNF, score 0 (the scripted ride is slow; one checkpoint, +60 s) | the game's rule |
| ss3 | Slopestyle, 3 | **hangs** at AI tick 3,746 (rider 2's first checkpoint): race ticks stop, the frames go on | L2 |
| ss6, ss6c | Slopestyle, 6 | **crash** (SIGSEGV) at race tick ~3,550 (rider 4's checkpoint, AI 3,747), both runs: deterministic | L2 |
| ss6m | Slopestyle, 6, riders 0-1 scripted | crash at race tick ~3,180 | L2 |
| ss3c, ss6cl | 3 and 6, debug build with riders 2-5's checkpoints ignored (`O1_CLAMP`) | to the results (9,468; 13,068); riders 3-5 finished (3,420 / 14,571 ...) but placed behind riders 0-2's DNFs | L2 confirmed; L1 |
| sp6sync | Super Pipe, 6, sync test K = 8, wrong = 2 | **0 failures**, 1,358 wrong-prediction rollbacks, to the results | rollback covers the 6-human trick event |
| ba2sync | Big Air, 2, the same | 0 failures, to the results | |
| fr1, fr6 | Free Ride (Happiness, location 14, path 0), 1 and 6, `intro 1` | **crash** at the release: `cOVStateManager_gotoNextOverlay`, null + 0x98 | L10 |
| fr1i0, fr6i0, fr1s, fr6s | the same, `intro 0` (s: debug build d3) | ride to AI 4,385, where rider 0's station trigger stops the game in UserSelect; see section 3 | L7-L9 |

- **Hashes:** the same run twice gives identical simulation hashes at every tick (ba6 / ba6p; ss6 / ss6c up to the
  crash); only `rand.bx` (presentation) differs between runs.
- **A layout-sensitive side effect of L2:** with an LD_PRELOAD crash reporter the 6-human Slopestyle crashed earlier,
  in `cGame_activatePauseMenu` -> `cInputMap_getState` (a corrupted input map): the overrun's victim depends on the
  heap's layout.

## 5. The plan

Sizes as DESIGN.md §6 (S < 300 lines, M 300-1,500, L > 1,500) [I]. Each phase follows the layering rule: `src/`
faithful and byte-identical on the PS2, host-only forms and `PC_HOOK`s, behaviour in `pc/`; elf_check, the classic
gate, the sync test and the cross-host hashes as every N round.

### M1: Slopestyle, Big Air and Super Pipe for 2-6 humans (after N11)

| Step | What | Where | Size |
|---|---|---|---|
| M1a | `LastCheckpointHit[6]` (a host-only dual form of `cGMMPSlopeHandler`, 0x10 bytes; or a host table beside it) and the leader rule over every human: a rider extends the shared clock when its count passes every other rider's (the game's rule for two, generalised) | include/main/gamemodehandler.h, gamemode.cpp host-only forms | S |
| M1b | `sortScores(humans)` in `raceFinish` (the descriptor's human count; 2 in Multi Play as before) | a `PC_HOOK` in `cGMMPSlopeHandler::raceFinish` | S |
| M1c | `iCharacters` / `iCheatCharacters` for every human (from the back end's players, as `getPlayerCharID` does for two) | `cGMMPSlopeHandler::init` hook | S |
| M1d | Live scores in the standings panel (each rider's `Totals.TotalPoints` while riding), the nametags' score line | host/drafts cOVStateHUD1P, pc/net | S-M |
| M1e | The hub: Quick Match's Slopestyle tab and lobbies with the event, course and My Rules; the descriptor's mode / event / location from them; results to the backend (score, DNF) | pc/hub, tools/online/hub_stub.py, HUB.md | M |
| M1f | Runs (if D2 says best-of-N): a heat restart per run at a server tick, each rider's best kept | pc/net/race.cpp, the handler hook | M |

**Tests:** the nine locations (3 events x 3 peaks; peaks 2 and 3 need the locations only, not the unlock) with 2,
3 and 6 humans to the results; the sync test (K = 8, wrong predictions) on each event with 6 humans; loopback
sessions with 2 and 6 clients, lat 100 / jitter 10 / loss 2 %, 0 bad hashes, a drop and a rejoin mid-run; Windows
-O2 and the second PC; places and medals checked against the scores; N11's heap guard on (it would have caught L2).
**Risks:** low. The trick events are the races' loop; the game's own online mode exists; the two faults are
understood. Scoring under rollback (trick points re-simulated) passed the sync test. **Effort:** S-M game side, M hub.

### M2: Free Ride on one location (a run or a backcountry area), 2-6 humans

| Step | What | Size |
|---|---|---|
| M2a | An online free-ride event on path 2: the free-ride rules (no AI, no clock in the game's sense) with a session clock on the server's tick (D3), a results table of points at the end | M |
| M2b | Spawns for 6: start points spread along the location's start (or its race gates, where the location has them) instead of the one free-ride point (L8) | S-M |
| M2c | The world held: the location's sections fixed by the descriptor and loaded behind the load barrier, as races (RESIDENCY.md §4.1); world-script `Section` / `SetGameMode` commands ignored online (L7, L9): a rider who leaves the location's area is reset by the game's own out-of-bounds reset | S |
| M2d | The descriptor's `intro` for free ride: no intro release (L10); the pads live at the barrier's release | S |
| M2e | Collectibles off (they belong to the career's save) or per-session (D8) | S |

**Tests:** as M1 (sync test, loopback 2 and 6, both hosts) over 10-minute sessions; riders spread and rejoined.
**Risks:** medium-low: the world never changes during the session, so residency is the races' solved case.
**Effort:** M.

### M3: Free Ride across a peak

| Step | What | Size |
|---|---|---|
| M3a | A per-rider location: each human's `Section` triggers update that rider's location only (the script's being is known: `cWScriptMan::Being`) | M |
| M3b | The section set = the union of the riders' locations (each location's list, `cSectionMan_mLocationMap`); loads decided from confirmed state at tick D, staged off the rollback set, committed at D + L on every machine; a late machine holds its clock (RESIDENCY.md §4.8, DESIGN.md §6.1 item 7) | L |
| M3c | The section pool raised on the host (`cWorldMemoryMan_m_BlockMemType` 53 x 128 KB = 6.6 MB, PS2 sizing) to the union's peak (section 3), within the arena below 64 MB; the server too | S-M |
| M3d | Event gates as per-rider prompts (D9), or off; Transport per rider (a reset to a chosen point) | M |
| M3e | Hull pages per client (already a presentation stream, RESIDENCY.md §4.3): each client streams around its own camera | S |

**Tests:** riders on opposite ends of the peak for 20 minutes, each riding through transitions; identical hashes;
section commits at the same tick everywhere; memory high-water on server and clients; fps within DESIGN §4.2.1.
**Risks:** high: the section set changes during play under rollback (a section load cannot be undone cheaply), and
the union may exceed the arena on peaks 1 and 2 (section 3). **Effort:** L. Cross-peak free ride (riders on two
peaks at once) and the whole mountain go with online Conquer the Mountain (stretch).

## 6. Open decisions for the user, each with a recommendation

| # | Decision | Options | Recommendation |
|---|---|---|---|
| D1 | AI in the trick events | none; simulated scores as extra rows (single event's way); AI riders on the course | **none**: humans only, as the game's online mode; show the game's simulated scores as medal targets later if wanted |
| D2 | Runs per event | one run (the game's online rule); best of 2 or 3; total of N | **one run** in M1 (the game's), best-of-N as M1f after play tests |
| D3 | Session length (Free Ride) | open-ended with a leave button; timed (5 / 10 / 15 min, a lobby option) | **timed, 10 minutes by default**, a lobby option; points ranked at the end |
| D4 | Medals online | the game's Multi Play rule (the best human alone); everyone in the top three | **the top three**, as races (N7), since six humans share one event |
| D5 | Career effects | none; points into the career save | **none** in standard play (HUB.md §13); rewards with online Conquer the Mountain |
| D6 | A dropped rider's trick score | the bot's score counts; DNF; the score at the drop | **the score at the drop, marked AUTO**; the bot keeps riding so the replay and contacts stay whole |
| D7 | Contact between riders | on (the game's); a lobby toggle | **on** (the game's); a "no contact" toggle only if play tests ask |
| D8 | Free Ride's collectibles and money | off; per session | **off** (they belong to the career) |
| D9 | Free Ride's event gates (M3) | ignored; a per-rider prompt that starts a solo run for that rider only; the lobby moves everyone | **ignored** until online Conquer the Mountain |
| D10 | Order | M1 then M2; M2 first | **M1 first** (small, the game's own mode), then M2 |

### 6.1 The user's formats for the trick events (2026-12-07)

The user (2026-12-07) proposed two trick-event variants because a trick course's gate has room for two riders:
Slopestyle online (Jam): riders split evenly between the course's two gates, other riders ghosted, each with their own timer and checkpoint bonuses and Showoff (the OG / Tricky name): a 1v1 like SSX 3's career trick 1v1, knockdowns allowed, multipliers and gems shared, one shared time limit and checkpoint bonuses (first to a checkpoint takes it), a draw when neither finishes; meant as a ranked variant. Main's review: make it a format axis beside the event (the event follows the
course), not new modes. The user: the improved version accepted.

| Setting | Values |
|---|---|
| Event (the course's) | Race, Slopestyle, Big Air, Super Pipe |
| Format (trick events) | **Jam**: 2-6 humans, ghosted (no contact, drawn transparent, fading near the camera), each rider's own clock, checkpoints, score and pickups; riders split across the gate's two spots (they may overlap); best score wins; top three medalled. **Showoff**: 1v1, contact on, one shared clock, checkpoints and pickups (SSX 3's own two-player rules: `cGMMPSlopeHandler`, the leader extends the shared clock), DNF = 0; both DNF = a draw; meant for ranked play |

- **Names** (user): Jam and Showoff. "Showoff" is now a player-visible format
  name; the event stays "Slopestyle" (memory mode-name-slopestyle updated).
- **World objects in Jam** (user): shared world objects first; per-rider worlds a stretch goal. Breakables, balloons, moving kickers, doors stay one shared world; pickups on
  the Tricky courses (pc/tracks) are per rider. Stretch goal: per-rider worlds (a simulation per rider on the server,
  ghosts streamed), which would also allow ghost leaderboards.
- **A dropped Showoff rider** (user): a dropped player rides on autopilot until a reconnect; if none, the other wins easily and the match ends normally. Main's guard (D6): the autopilot never scores: the dropped rider's score is frozen at the drop (marked
  AUTO) and resumes on a rejoin, so a bot can never win a match for anyone and dropping is never a tactic; the bot
  keeps riding (the clock, the replay and the shared checkpoints stay whole). Its result counts as a finish with the
  frozen score.
  While on autopilot the rider is ghosted (no contact), so a bot never knocks the remaining human down; contact
  returns with a rejoin.
- **The plan:** M1 splits into **M1a Showoff** (1v1; the game's two-player rules run today; the lobby, results and the
  ranked hooks) and **M1b Jam** (2-6: contact off, per-rider clocks / checkpoints / pickups, ghost drawing, L1's
  ranking of every rider, L2's checkpoints for six).

### 6.2 The user's decisions D1-D10 (2026-12-07)

| # | The user's words | So |
|---|---|---|
| D1 | humans only: AI riders add nothing to trick events | no AI in trick events (Jam, Showoff) |
| D2 | Slopestyle one run (course length); Big Air and Super Pipe two heats | **heats** for every event (races too), a private-lobby setting (count, and for trick events best or total); Quick Match defaults: Slopestyle 1, Big Air and Super Pipe 2-3. The game's own heats are the base (career: heat 1, heat 2, the final; `uiScore[3][10]`, `getTimeLimit(race, heat)`) |
| D3 | Free Ride casual and private-lobby only: a host-set timer, finish zones switchable off for exploring, and a host command that ends the game and returns everyone to the lobby | Free Ride: private lobbies only, unranked; the host's settings: a timer (or none), finish zones on / off; **host controls**: end the session and bring everyone back to the lobby (for every private match, not only Free Ride) |
| D4 | the top three get medals as usual | the top three medalled |
| D5 | no career effects: unranked for fun, or ranked | no career effects; unranked or rated (Elo-like) |
| D6 | the score frozen, the rider on auto, reconnects allowed, the score live again after one | as 6.1 |
| D7 | contact a private-lobby setting for races and trick events; Quick Match fixed per format | contact: a private-lobby setting for every event; Quick Match: races on, Jam off, Showoff on |
| D8 | no collectibles or money in Free Ride, no objective | Free Ride: no collectibles, no money |
| D9 | no event triggers in Free Ride: pure exploration from a host-set start point, no objective or consequences | no event triggers; **the host picks the start point**; the whole mountain to explore |
| D10 | the order left to the implementation plan | 6.3 |

The user's aim beyond it: the hope that Free Ride's multiplayer exploration lays the groundwork for a 2-player online Conquer the Mountain So Free Ride's world is built as per-rider section sets across the mountain
(M3), not one shared location; M2 (one location) is only a step.

### 6.3 The order (main, D10)

1. **N11** (hardening 2-6 human races) lands first: the base every mode runs on.
2. **OF1, in parallel from now:** Free Ride's world, de-risked early because it is the long pole and the foundation for
   online Conquer the Mountain: per-rider section sets on the server and clients (the union of every rider's
   locations, staged on the rollback timeline), the section pool raised on the host (memory pc-raise-hardware-limits),
   six spawns at a host-chosen start point, section triggers and event gates ignored; offline first, behind a switch;
   built on the standalone Free Ride of rounds FR1 / FR2 (2026-12-05, docs/tracks/FREERIDE.md).
3. **OM1a: M1a Showoff** (1v1, the game's own two-player rules) after N11.
4. **OL1: lobby settings and host controls:** heats (count; best or total), contact, the timer, finish zones on / off,
   the start point, and the host's "end and return to the lobby"; the descriptor fields; Quick Match defaults (D2,
   D7). Every later mode uses it.
5. **OM1b: M1b Jam** (2-6, ghosted) on OL1.
6. **Free Ride online** (OF2: OF1's world in the hub's private lobbies with OL1's settings), then online Conquer the
   Mountain for 2 (its own design).

## 7. N11, and how this was measured

- **N11** (STATE_n11, read at the end of this round): an array-bounds sanitizer audit of 6-human and mixed races
  (offline and dedicated), a static audit of the `[2]` arrays (mostly per view; the boost bar's `Riders[0..1]` loop
  to fix), the replay of mixed races (SESSION §22.7), and a heap guard for `cMemMan` blocks. Its runs are races;
  the trick events' handler (L1-L3) and the free ride (L7-L10) are not in it. L2 writes through a `short*`, which the
  bounds sanitizer does not see; N11's heap guard (room and a trailer after each block) would.
- **Builds:** `host_build.py --opt 2` of fork a58a5e4f (Linux i386); two scratch debug builds with
  `--patch-dir` (never delivered): d2 logs `cGMMPSlopeHandler::riderCheckpointHit` and, with `O1_CLAMP=1`, ignores
  riders past 1; d3 logs the world scripts' `Section` command and `cSectionMan::load / activate`.
- **Runs:** offline lockstep (`SSX3_LOCKSTEP=1 SSX3_RACE=desc SSX3_LOCAL_PAD / SSX3_REMOTE_PAD=ride`), graphics and
  audio null, `SSX3_STATE_HASH=1`, `SSX3_TICK_LOG=60`, `SSX3_RACE_EXIT=1`; the sync test `SSX3_SYNCTEST=8
  SSX3_SYNCTEST_WRONG=2`. A crash's stack came from a scratch LD_PRELOAD reporter (EBP chain, llvm-symbolizer-18).
- **Scripts** (scratch, backed up to ~/ssx-scratch-backup/o1/modes): `gen.py` (descriptors and ride files),
  `race.sh`, `probe.sh`, `dprobe.sh`, `hcmp.py` (hash comparison without `rand.bx`).

## 8. Free Ride's world for 2-6 riders (round OF1, 2026-12-07: offline, behind the descriptor's switch)

The user (verbatim). D3: Free Ride casual and private-lobby only: a host-set timer, finish zones switchable off for exploring, and a host command that ends the game and returns everyone to the lobby
D8: no collectibles or money, no objective D9: no event triggers: pure exploration from a host-set start point And: the hope that Free Ride's multiplayer exploration lays the groundwork for a 2-player online Conquer the Mountain

### 8.1 What was built (pc/net/freeride.{h,cpp}; src only as host-only hooks)

- **The switch:** the descriptor's `freeride 1` (with `mode 4`, `ai 0`, `mission 0`), then `start N` (a start point
  of the location, cPathSys type 1; -1 the location's first), `session S` (seconds, 0 none), `finish 0|1`, `end T`
  (the host's end at race-relative AI tick T: a stand-in for the hub's command). The lines travel in the accept's
  descriptor, so protocol 8. Off, nothing changes (the hooks answer 0; the classic check is identical).
- **Per-rider locations (M3a):** the world scripts' `Section` command runs for the rider that touched the trigger
  (`cWScriptMan::Being`); hook `freeroam_section` keeps it per rider: Load sets that rider's next location, Activate its
  current one; UserSelect (the stations' menus, 3 / 4) is ignored, so no game state stops everyone; `SetGameMode`
  (cSectionMan::eventbegin, the event gates) is ignored (`freeroam_game_mode`).
- **The union, staged (M3b):** at each tick's end the wanted set is the union of the riders' locations (each
  location's list in `cSectionMan_mLocationMap`, its sky and its transport). A change is decided at tick D and
  committed after tick D + 32, before the next tick, on every machine (at `cGame::update`'s entry: race_hold;
  `cSectionMan::activateSection` for each new section). The game's own stream pause then holds the simulation until
  the data is in (2 ticks, 38-83 ms offline; 154 ms on the loopback server). Everything the decision reads is
  simulation state (the rollback keeps one page: the riders' locations, the committed / pending sets, the finish
  flags).
- **The rollback (DETERMINISM.md):** a commit fences the ring (`PcRollbackFence`): no point before it can be restored,
  and no point is taken until the sections have settled: the section map, the world view's state of every committed
  section and the stream pause (`PcNetFreeRideSettling`). Online, a client should make the commit only once tick
  D + 32 is confirmed, holding its clock until then. A first version did (`PcNetFreeRideHold`) and deadlocked the
  loopback: a held client neither sends nor receives (the net client runs at its ticks' ends), so the server's bot
  took both riders. Today every machine commits at once; a correction that reaches back past the commit is the ring's
  backstop (a rollback past the ring: the desync's recovery). None happened in the loopback runs (8.3).
- **Spawns (L8):** every rider at the host's start point, in a row of six 250 units apart across the point's
  direction (`freeroam_spawn` at `cRider::initPath`, `putAtStartpoint` and `putAtDropOffBC`). The location's points
  are logged at the session's start (the list the hub will offer; Happiness: 0-2 at the top, 3-8 down the peak, 9 near
  HUB_A).
- **The rules (D8, D9):** no money (`freeroam_cash`, `cRiderMetrix::evAddCash`), no collectibles
  (`freeroam_collectible`), no missions and no message center (`freeroam_mission`: their offers push pause state 3 or
  12, which stops every rider: a 6-rider run near HUB_A froze at AI 1,739 on the message center), finish zones on or
  off (`freeroam_finish`: with them on, a rider's first finish line ends that rider's run; all finished ends the
  session), the timer, the host's end; the end logs every rider's points and goes back to the menus (`PcRaceLeave`;
  the hub's lobby later).
- **The path system (a finding):** `gPaths` is one per game, and each newly loaded location's AIPath file replaces it
  and re-attaches every rider (`cAI::swaploadInjectedPathFile`: a rider was moved to z 510,349). OF1 keeps the start
  location's paths (`freeroam_paths` refuses the others); per-rider path systems are online Conquer the Mountain's
  first need (8.5).
- **The HUD:** the game's free-ride HUD. The standalone Free Ride's points-and-clock HUD (pc/tracks/freeride.cpp,
  the points challenge's HUD row) crashed the clients in slots 2-5 at their first picture (`cOVStateHUD1P_onRender2D`
  on a null at +0x198), so it stays the standalone mode's; a session clock for 6 is OF2's.

### 8.2 Memory (Linux -O2, offline lockstep; 128 KB blocks of the section pool)

| Riders' locations | Blocks used (estimate) | MB | Arena high-water |
|---|---|---|---|
| Happiness (14) alone | 40 | 5.0 | - |
| 14 + HUB_A (17) | 67 (77) | 8.4 | 47.9 MB; 44.1 MB with the rollback (hull pages in its pool) |
| 14 + hubs 17, 18 + 20, 21 (19 left out) | 90 (107) | 11.3 | 48.7 MB |
| 14 + Peak 1's 0, 8 (1 left out) | 109 (116) | 13.6 | 48.5 MB |
| 14 + the five hubs (pool raised to 224 for the test) | 170 | 21.3 | 63.6 MB: no room for the rollback |

- **Per location** (the estimate: each section's global page rounded up to blocks, plus 2; shared sky and transport
  sections counted in each): 0:55 1:41 2:55 3:54 4:50 5:47 6:38 7:36 8:27 9:25 10:27 11:22 12:25 13:22 14:42 15:43
  16:46 17:46 18:34 19:40 20:34 21:43. The estimate is above the use by 7-17 blocks.
- **The pool:** 120 blocks (15 MB) while a free ride is loaded (the PS2's 53, the host's 96 otherwise;
  `SSX3_FREEROAM_BLOCKS` for tests). 224 blocks and the rollback's 16 MB presentation pool do not fit below 64 MB:
  the sync test's load ran out (`cAIFwdDiffCache_Init` on a null block). With 120, the rollback's arena high-water is
  ~44 MB + its 16 MB pool.
- **The cap (decided):** the union is built from the riders' current locations first, by slot, then their next ones;
  a location that would take the estimate past the pool is left out and logged (its rider rides on what is resident;
  the game's own out-of-bounds reset catches a fall). Deterministic: the estimate reads the disc's data only. A peak's
  union fits (8.2's rows); the whole mountain (all hubs and peaks) does not.
- **No eviction yet:** OF1 never unloads. An unload committed with a load froze every rider: the unloading sections
  stayed in UnLoading (7) behind the queued load (4) under the stream pause. Eviction (an unload in a commit of its own,
  after the load settled, or EA's own location load) is the next step for riders on two peaks.

### 8.3 Tests (offline lockstep, Linux -O2; scratch descriptors fr2 / fr6 at Happiness, fr2s9 / fr6s9 at point 9)

| Run | Riders, ticks | Result |
|---|---|---|
| fr6s9 (point 9, near HUB_A) twice | 6, 8,000 | identical hashes; commit 1 (+17, 35, 37-39) at AI 558, settled in 2 ticks; riders cross into HUB_A, stations' menus (UserSelect 3 / 4) ignored, no menu opened |
| fr6s9 plain against the sync test (K = 8, WRONG = 2) | 6, 6,000 | sync test passed: 0 failures over 5,972 rollbacks, 2 fences; hashes identical to the plain run |
| fr2s9 plain against the sync test | 2, 6,000 | 0 failures over 5,981 rollbacks; identical |
| place2: riders 1-5 placed at hubs 17-21 at AI 600, then at Peak 1's 0, 1, 5 (`SSX3_FREEROAM_PLACE`, a test tool) | 6, 4,000 | the cap left 19 out; sync test 0 failures over 3,991 rollbacks; identical to the plain run |
| place1: riders 1-5 at Peak 1's 0, 1, 5, 8, 11 | 6, 4,000 | the cap left 1 out (116 of 120); sync test passed |
| classic check (features off) | -O2 and -O0 | identical: 3,000 race ticks |
| loopback, real time (a dedicated server, `lat=65`; lb2 / lb6: point 9, `session 75`) | 2 | server and both clients to the timer's end, the commit on all three; 149 hash checks a client, 0 bad; back to the menus |
| the same | 6 | all 7 to the end, 0 bad hashes, all 6 back to the menus; client 5 hit the ring's backstop at tick 614 (a rollback past the commit's fence: the missing hold, 8.4) and rode on after a recovery (18 s) |

- **Races unchanged (`freeride` absent):** fork 2b3efdb3 against it plus OF1, Linux -O2, offline lockstep, 3,600 AI
  ticks, the same pads: a 2-human race (4 AI) and a 6-human race, both in the sync test (0 failures over 3,771
  rollbacks each side), and a 2-human Slopestyle. Every tick's hash line and tick log is identical, except
  Slopestyle's `rand.bx` (the presentation's draws), which differs from AI ~234 between two runs of the base build
  too. The first comparison found the bug: a race's section pool was set to 0 (fixed before delivery).
- **Found on the way:** the message center (pause state 12) froze six riders at AI 1,739 (now hooked); the session's
  end crashed the clients on the menus' load screen until it said goodbye first (SESSION.md 27); an unload
  with a load froze everyone (8.2); a 224-block pool crashed the sync test's load (8.2); and a ring restarted on the
  section map's word alone made the sync-test run leave the plain one 100 ticks after a commit (DETERMINISM.md 7).
- **Not tested:** falls through the world were not seen in any run (riders on a non-resident location ride on what is
  resident: the cap's case is the only way to reach one), but no run rode deliberately off the resident set.

### 8.4 Not done in OF1

- **The client's hold** (8.1): the net layer must poll while a frame is held (receive the confirmations, send its
  inputs and heartbeats), then `PcNetFreeRideHold` can hold until D + 32 is confirmed. Until then a late correction
  costs a recovery.
- The Windows = Linux hashes (Linux only here; the code adds no float or platform path of its own).
- Eviction (8.2); riders on two peaks (Transport and the stations are ignored, so a rider reaches another peak only by
  riding); the hub's start point list, its end command and the lobby's return (round OF2).

### 8.5 What online Conquer the Mountain needs next

- **Per-rider path systems:** each rider's `gPaths` (its location's AIPath file, start points, race lines, the
  out-of-bounds reset's points), swapped in at the AI's per-rider update, instead of one per game.
- **Per-rider missions and events:** the world script's mission queue and the event gates per rider: a prompt for that
  rider only (today they push a pause state that stops the game), the event run for one rider while the other rides.
- **Per-rider career data:** collectibles and money into each player's own save (today the career save is one).
- **Stations and Transport per rider:** a teleport for one rider (UserSelect is a game state today), with the union
  rule above loading the target location.
- **Eviction**, so two riders on different peaks fit: each peak's union fits the 120-block pool alone (8.2).

## 9. Showoff, the 1v1 trick format (round OM1a, 2026-12-07: server and game side; the lobby's picker is OL1's)

The user (verbatim, 2026-12-07): Showoff (the OG / Tricky name): a 1v1 like SSX 3's career trick 1v1, knockdowns allowed, multipliers and gems shared, one shared time limit and checkpoint bonuses (first to a checkpoint takes it), a draw when neither finishes; meant as a ranked variant. On a dropped player: a dropped player rides on autopilot until a reconnect; if none, the other wins easily and the match ends normally. D1: humans only. D4: the top three medalled. D5: unranked for fun, or ranked. D6: the score frozen, the rider on auto, live again after a reconnect. D7: Showoff with contact on.

### 9.1 What was built (pc/net/format.{h,cpp}; src only as three host-only hooks; protocol 9)

- **The descriptor's `format` line** (RACE.md): `format showoff`; `format jam` is parsed and refused
  ("format jam is not available yet (online Jam comes with round OM1b)"; OM1b runs it: section 11); no line, or
  `format none`: nothing changes. Showoff's rules
  (`PcNetFormatCheck`), each refused with its reason: path 2; Slopestyle (mode 1, event 1) at 5-7, Big Air (2 / 3) at
  8-10 or Super Pipe (3 / 2) at 11-13 (or location 22, an imported track); exactly `humans 2`, `ai 0`, `mission 0`,
  `riders 2`; no `freeride`. The line travels in the accept's descriptor: protocol 9.
- **The game's own two-player rules run it, unchanged:** handler 9, `cGMMPSlopeHandler` (path 2's), one shared clock
  (`getTimeLimit(race, 3)`), `riderCheckpointHit`: the first rider to reach a checkpoint adds its seconds to the shared
  clock, the second gets nothing for it; contact between the riders as in races; pickups and every world object are
  the one world's (a gem taken is gone for both: [C] the pickups are world state, FREESTYLE.md 2).
- **A dropped rider (D6):** the server's bot rides the slot (SESSION.md 8.2) and the frames say so (`kNetSlotAuto`).
  In a Showoff that flag is simulation input on every machine: `PcNetFormatSetAuto` beside each `Feed` (the server's
  closed frame; a client's confirmed frame, else its prediction: the newest confirmed frame's flag), and a client
  re-simulates when a confirmed flag differs from the one it used (`PcNetClient::usedAuto`, `autoMatters`), as for a
  differing input. While a slot is on AUTO:
  - its score is **frozen** at the value it had when the bot took over: `cRiderMetrix::Totals.TotalPoints` is held at
    each tick's start and end (every source of points or losses: tricks, combos, the point icons, wipeouts), and a
    finish under the bot stores the frozen score (hook `net_trick_finish` in `cGMMPSlopeHandler::raceFinish`);
  - it is **ghosted**: no contact with the other rider (hook `net_contact_off` in `cRider::checkOpponentCollisions`:
    no push apart, no momentum, no shove), so the bot never knocks the remaining human down;
  - the nametag reads `NAME AUTO`.
  The handover (SESSION.md 8.2's T_r) unfreezes the score from the frozen value, and contact returns. Offline tests
  use `SSX3_SHOWOFF_AUTO=slot:from:to[,...]` (race ticks; `to` -1: to the end) for the same state.
- **The clock and the checkpoints during a drop follow the game's rules** (the brief: "the clock and the shared
  checkpoints run on as the game's rules say"): a checkpoint the bot reaches first extends the shared clock, as the
  dropped player's would have. This can only ever give both riders more time; the bot scores nothing and cannot touch
  the other rider. Freezing the bot's checkpoint count instead was considered and rejected: a rider who comes back
  ahead of the other would then extend nothing and could run out of time because of the bot's ride.
- **The result** (hook `net_trick_ranked`, after the game's `sortScores(2)`): a did-not-finish (the clock ran out)
  scores 0; both did not finish: a draw; one did not finish: the finisher wins (even with 0 points); otherwise the
  higher score wins and equal scores draw. A rider who never came back (finished or timed out under the bot) is a
  finish with the frozen score: for Showoff, the answer to DESIGN.md section 12's "whether bot-ridden finishes count
  for ranked" (D6; the brief's rule), marked `frozen` for the rating to weigh. The places follow the result: the winner
  first, a draw in slot order (the same on every host, whatever the host's `qsort` does with equal scores).
- **The results screen** (the game's, through `net_results_medals` / `net_results_name`): place, rider, score;
  both riders get their place's medal (gold, silver; none for a did-not-finish: D4); the help line under the table
  reads `asdfasdf wins` or `Draw` (the game's own two-player line names the winner and hides itself on a tie); a row of
  a rider who finished under the bot reads `NAME AUTO`.
- **To the hub / backend:** every machine logs `race N format showoff: event E, location L, outcome win|draw, winner
  S; 0: score X, dnf D, auto A, bot_ticks B, spells N; 1: ...` beside the standings. The stub
  (tools/online/hub_stub.py) reads the server's and adds to race.results: `format`, `event`, `match` (`result` win /
  draw, `winner_slot`, `winner_id`), and per rider `score`, `dnf`, `frozen` (the score was frozen: AUTO at the end),
  `bot_ticks`, `auto` (the bot rode it at all; since round VF: away at the event's end, not a rider who came back
  and finished: fork issue #8, SESSION.md 35): the fields an Elo-style rating reads (no rating maths here). The hub
  client (pc/hub/hub.h, hubhttp.cpp: the results' data path only) keeps them in `PcHubLastRace` (`format`,
  `matchResult`, `winnerSlot`) and `PcHubStanding` (`score`, `scoreFrozen`) for H7's pages.
- **Hub stub test switch:** `--showoff LOC` (5-13): every race is a Showoff there; Quick Match pairs two (no AI fill),
  a lobby starts with exactly two ("Showoff is a 1v1: exactly 2 riders."). The lobby's real format picker is OL1's.
- **The leaderboards (round LE, 2026-12-11; section 22):** a Showoff's runs count, on its event's Jam board, each row
  tagged "1v1". Before LE, Showoff had no board (its shared pickups).

### 9.2 The trick locations (offline, Linux -O2, `SSX3_RACE` with a Showoff descriptor, both slots human)

Rides: `ride2` (both slots forward, generated) or the input bot's recorded pads (`SSX3_TRACK_AUTOPILOT=1` at that
location) for one slot. `[showoff]` log lines give the clock, each checkpoint with the clock before and after, the
contacts, the wipeouts, the finishes and the result.

| Location | Clock | Checkpoints | Result |
|---|---|---|---|
| 5 Slopestyle | 90 s | P1 first at both: +60, +60 s; P2's later hits: no bonus | P2 timed out: asdfasdf wins (9,917 vs 0 DNF) |
| 6 Slopestyle | 75 s | P1 first: +90, +60 s; P2's: no bonus | both finished: asdfasdf wins 28,468 vs 10,063 |
| 7 Slopestyle | 60 s | P1 first: +70, +60 s; P2's: no bonus | P2 timed out: asdfasdf wins (8,390 vs 0 DNF) |
| 5 Slopestyle, `ride2` both | 90 s | none reached | both timed out: a draw |
| 8 / 9 / 10 Big Air | 60 / 60 / 60 s | none on the course | wins: 1,560-1,020, 960-410, 610-0 DNF |
| 11 / 12 / 13 Super Pipe | 120 (11, 12), 150 s (13) | none on the course | 11: 2,610 each: a draw (places in slot order); 12, 13: wins |

- **Contact (D7):** the riders bump (the game's push apart) on every course where they meet; a rear-end at speed
  knocked P1 down (location 5, P1 braking at race tick 1,000 in front of P2: P1's wipeout at 1,152, logged as a
  knock-down). The punch (`PunchTick`, "P1 shoves P2") never fired from the button sweeps tried; the log reports it
  when it does.
- **Pickups:** one world, so shared by construction (FREESTYLE.md 2); an imported course (location 22) in a trick
  event was not run in this round.

### 9.3 AUTO, the result, the results

`SSX3_SHOWOFF_AUTO` (offline; the same `PcNetFormatSetAuto` as the frames' flag online):

| Case | Run | Result |
|---|---|---|
| A rider who scores, dropped for good | location 6, P1 (bot pads) AUTO from race tick 200 | the score held at 0 to the line (3,850 points of the ride discarded); finished, 0 vs 8,260: Partner1 wins |
| The same, back at 3,000 | AUTO 200-3,000 | 1,330 points discarded; unfrozen at 0, then 2,520 by the line: Partner1 wins |
| Dropped late, never back | AUTO from 7,000 (P1 at 8,972) | finished under the bot with 8,972 (`AUTO`): asdfasdf wins |
| Dropped and back | AUTO 7,000-9,000 | unfrozen at 8,972; the same finish |
| The other rider dropped for good | P2 AUTO from 3,000 | P2 finished under the bot with its frozen 0 (`frozen`, a finish, not a DNF): asdfasdf wins |
| Ghosting | location 5's rear-end, P1 AUTO 900-1,300 | no contact while AUTO (5 bumps outside), no knock-down; the score held at 1,220 |
| Rollback | the rejoin case and the ghosting case under `SSX3_SYNCTEST=8 SSX3_SYNCTEST_WRONG=2` | 0 failures over 13,706 and 2,771 rollbacks; per-tick hashes equal to the plain runs (14,095 and 2,786 ticks, rand.bx aside) |
| Windows = Linux | the rejoin case (P1 AUTO 3,000-5,000) on `ssx3_host.exe` (hidden, lockstep) | identical per-tick hashes, 14,095 ticks (rand.bx aside); the same result |

- **Loopbacks** (Linux -O2, a dedicated server and two clients, `lat=65`, real time; both clients ride a recorded ride):

| Run | Result |
|---|---|
| Big Air, location 8 | 0 bad hashes (139 / 139 checked); every machine logs `outcome win, winner 0` (1,560 vs 1,020) |
| Super Pipe, location 11 | 0 bad hashes (148 / 148); `outcome draw, winner -1` (2,610 each) |
| Slopestyle 6, client 0 leaves at race tick 7,000 and rejoins | 0 bad hashes (179 + 470 / 470); the server's bot from 7,029; P1 frozen at 1,570, back at 7,771 (742 ticks), unfrozen at 1,570, 2,000 at the line: asdfasdf wins |
| Slopestyle 6, client 0 leaves at 7,000 for good | 0 bad hashes (179 / 470); frozen at 8,972 from 7,029; the bot rode it in (15,623 points of its riding discarded): a finish with 8,972, `frozen`: asdfasdf wins over Partner1's time-out |

  The runs differ before the drop (P1 at 1,570 or 8,972): 29 of client 0's inputs reached the server late in the
  first, and the server's substitute for a late input is part of the ride; every machine agreed in both. The stub's
  results test (tools/online/hub_stub.py's `finish()` on the servers' logs) gives `format`, `event`, `match` and the
  rows' `score` / `dnf` / `frozen` / `bot_ticks` as 9.1 says.
- **Refused descriptors:** `format jam` ("not available yet (online Jam comes with round OM1b)"), `format showoff`
  with `ai 4` ("a 1v1: exactly 2 humans and no AI") and at location 0 ("not a slopestyle course").

- **Races and trick events without a format are unchanged:** the base (c03b0a70) against this round, 3,600 race ticks
  each: a Multi Play race with 2 humans and 4 AI, a 6-human race under the sync test (0 failures in both builds),
  Slopestyle and Big Air with no `format` line: identical tick logs and per-tick hashes (rand.bx aside, which differs
  between two base runs too). The base refuses `format` ("unknown key").
- **Checks:** elf_check (the PS2 build byte-identical; the hybrid too), override_check (26 overrides, 125 hooks, 0
  findings), the ODR, trap, pun and determinism (Linux and Windows binaries) audits, all clean.
- **Not in this round:** the lobby's format picker and its settings (OL1), Jam (OM1b), the rating maths; a Showoff on
  an imported course; a Windows hub_check (`--showoff LOC` is there, run only through the stub's results test).

## 10. Private-lobby rules: heats, contact, the host's end (round OL1a, 2026-12-07; protocol 10)

The user's D2 / D3 / D7 (§6.2) on the game and server side; round OL1b's lobby writes the descriptor's lines (RACE.md
§2): `heats N` (1-3), `heat_score best|total` (trick events), `race_score points|time` (races), `contact 0|1`,
`host S`, and OF1's `end T` in any event. Without them nothing changes (the per-tick hashes match the base: §10.2).

### 10.1 What was built (pc/net/match.{h,cpp}; src only as four host-only hooks)

- **Heats, by the game's own restart.** A heat's end E is the first `kGFSM_Finishline` tick: the results gate (ROLLBACK
  §13) makes it the same tick on every machine. pc/net/match.cpp's tick_end records each rider's heat (place, score
  or time, DNF from `cGameModeMan`'s tables) at E; the heat's last tick E + 1 runs (an online client begins it only
  once confirmed: `PcNetClientMustHold`'s lockstep tick, so its frame takes every correction); then race_hold holds
  this machine, shows the card and restarts the event: `PcRaceHeatRestart` -> `cGame::restart` (COVERAGE.md's
  post-race Restart: `partialRestart` without a reload, the handler's `restartHeat`, every boost bar emptied, the
  event's start state), the race's streams seeded again from (seed, heat), a rollback fence, and the race back at its
  load barrier (PreEvent). The next heat's first race tick is E + 2: race ticks run on across heats, so the session's
  rings, acks and frames never see a tick twice.
  - **Why the restart and not the career's heat path:** path 2's two-player handler (`cGMMPSlopeHandler`, and
    Multi Play's race) is a single last heat; `cGFNextHeatState` on path 2 goes straight to EventStart, the same
    place `cGame::restart` reaches without the career's heat bookkeeping (`iNextHeat`, the AI's score tables), and
    the restart is the path the game's own Restart takes from the pause menu (no reload, no front end).
- **Scores outside the restart:** `sSim` (one page, in the rollback set: `PcNetMatchRollRange`) keeps `res[3][6]`
  (place, score, DNF) and the standings; the restart clears the game's tables, not this.
- **Standings** (the last heat's end; then the game's results screen shows them, `net_results_rows` and the rows'
  `timePoints%d` text): races by points 10 / 8 / 6 / 4 / 2 / 1 per place, DNF 0, ties by the best single heat then the
  last heat's place; races by time: the total, a DNF in any heat after every finisher of all heats ("DNF"); trick
  events: best or total. Showoff over heats: its result reads the match totals (`PcNetMatchSlotTotal`); a rider on
  AUTO stays frozen at 0 in each later heat (`PcNetFormatHeatRestart`).
- **The trick events' clock per heat:** the two-player handler runs the career's heat 3 on `getTimeLimit(race, 3)`;
  a match of N heats runs the career's last N, heat h on `getTimeLimit(race, 3 - N + h)` (its last heat is the
  event's own). At every trick location measured the three are equal (Big Air 60 / 60 / 60 s, Super Pipe 120 s), so
  each heat has the event's clock.
- **The between-heats card:** "HEAT h OF N" and the standings so far (place, name, points / time / score; the local
  rider in yellow) in the HUD's big text over the frozen picture. Round HT1 (section 10.5) replaced it: a card by the
  clock (`SSX3_HEAT_CARD_MS`, default 5000) that hides the restart's load and stays up to the next countdown.
- **Contact:** `contact 0` ghosts every pair (`net_contact_off`, OM1a's hook: no collision, knock-down or shove) in
  races and trick events; absent: the format's (races 1, Showoff 1, Jam 0).
- **The host's end:** the server ends the match for everyone: SSX3_CTL's `end` (the hub's command) or the private
  lobby's host's End match (its pause menu: a row only `host S`'s client sees, the game's yes / no dialog retitled
  "END THE MATCH FOR EVERYONE?"; Yes sends kNetMsgEndReq; another slot's request is refused). In a heat it ends at the
  server's newest closed tick + 32 on every machine (FRAME's end tick); between heats at once (a goodbye with
  kNetByeHostEnd). Every machine logs the results so far ("race N match: ... ended by the host") and leaves for the
  lobby / menus. The descriptor's `end T` is the offline stand-in; SSX3_NET_END_AT=T a client's (the host's Yes).
  Round FRC (12.8): a rollback that re-simulated the Yes ran the game's own Quit, the 0.8.1 crash; fixed.
- **Protocol 10:** START carries the heat and its first tick; READY the heat whose barrier the client is at (0: a
  keep-alive between heats); FRAME the end tick; kNetMsgEndReq; Bye's reason (SESSION.md §29).

### 10.2 Tests (Linux -O2 unless said; offline lockstep `SSX3_RACE`, scratch descriptors; card 120 frames)

| Run | Result |
|---|---|
| Race, 2 humans + 4 AI, `heats 2` / `heats 3` (points), `heats 3 race_score time` | heats end at race ticks 19,240 / 33,677 / 47,975; standings by the rules (points 4 .. 28; time totals); the standings line carries the match |
| Big Air `heats 2` best / total, `heats 3` (online), Super Pipe `heats 2` best / total | each heat on the event's clock (60 / 120 s at every heat); totals and places as the rules |
| Slopestyle `heats 1` | nothing on (no match state): as without the line |
| Showoff Big Air `heats 2 heat_score total`, P1 on AUTO for good from race tick 1,000 | heat 1 frozen at 610, heat 2 frozen at 0 from its start; P2 wins 1,630 to 610; the format's result reads the totals |
| Sync test (K 8, wrong 2): race6 (6 humans) `heats 2`; Super Pipe `heats 2 total` | 0 failures over 35,786 and 7,465 rollbacks, through both restarts |
| `contact 0` (race2) | first state difference from the base at race tick 2 (the start's bunch); `contact 1`: the base |
| The descriptor's `end 1500` in a 2-heat race | every rider left at race tick 1,500, "ended by the host", 0 heats complete |
| Races without the new lines (race2, race6 sync test, Slopestyle, Big Air, Showoff Big Air; 3,600 ticks) | no simulation difference from the base per tick (`rand.bx`, outside the simulation, aside) |
| Loopback, 2 humans, Super Pipe `heats 2 total` (lat 65) | 262 / 262 hashes, 0 bad; heat 2 at tick 4,050 everywhere; the same ends as offline (7,889) |
| Loopback, 2 humans, Super Pipe, `host 0`: slot 1's End match at 1,500, slot 0's at 2,500 | slot 1 refused; the match ends at 2,531 on all three machines, 0 bad |
| Loopback, 2 humans, Big Air `heats 3`, SSX3_CTL `end` between heats 1 and 2 | ended at once on all three (the server in its card, the clients at their barrier), "played 1", 0 bad |
| Loopback, 6 humans, Super Pipe `heats 2 total` | 423 hashes on each of the 6 clients, 0 bad; heat 2 at tick 7,416 everywhere; all 7 machines end at 12,702 with the same match line |
| Windows = Linux: Showoff Slopestyle (location 6) `heats 2`, P1 on AUTO from 3,000 | no simulation difference over 27,662 ticks |
| Gates | classic -O0 / -O2 identical; elf_check (retail checksum, hybrid byte-identical); trap 0; odr 0 outside the baseline; override 0 findings; cc 0 fatal; pun as the base (430 sites); determinism audit 0 findings (Linux, win32); layout 11.4 MB below the arena; net self-test and a 20 s fuzz pass |

- **A Windows crash found, not this round's:** the win32 exe faults in `cOVState_MULTI_PREEVENT::onCreateScreen`'s
  title `sprintf` (USTR_vsprintf reads 0xFFFFFF01) at Big Air (location 8), Super Pipe (11) and Slopestyle at
  location 5, with or without a format; the base (fork 48405f27) does the same on Big Air. Showoff Slopestyle at
  location 6 runs (OM1a's Windows check was there). Linux is unaffected.

### 10.3 Not done in OL1a

- Rejoin and spectators across heats: a rejoining client catches up within a heat; one that rejoins between heats or
  in a later heat is untested. AI riders in a race are recorded as the game has them at E (a timed-out AI rider is
  the game's DNF).
- The lobby's settings sheet and the hub's End button (OL1b); Jam's transparency (OM1b).

### 10.4 OL1b's part: the lobby, the service, Quick Match (round OL1b, 2026-12-07)

HUB.md section 25 has it whole. In short:
- **The host's rules sheet** in the private lobby (members read the rules on the race card): the format (Jam /
  Showoff) for trick events, heats 1-3 and how they count (best / total for trick events; points per place / total
  time for races), contact; Free Ride's location (OF1's location 14 for now), start point (OF1's ten, named), timer
  (5, 10, 15, 30 min, no limit) and finish zones. Rows that do not apply are hidden.
- **Carried to the race:** the lobby's `settings.rules` -> every member's descriptor: `format`, `heats`, `heat_score`
  / `race_score`, `contact`; Free Ride `freeride 1`, `start`, `session`, `finish` (with `path 0`, `mode 4`, `event
  12`, `ai 0`). Each client logs the rules its race took; hub_check compares them on every member.
- **Showoff locks the lobby to two** (the picker, the roster, Start, and the service's join).
- **End match:** the lobby's host button -> POST /v1/lobbies/{id}/end -> the race server's end command (OL1a's), the
  results' outcome "ended", every client back in the lobby with a toast (checked on OL1a's build).
- **Quick Match's defaults** (D2, D7): a race 1 heat, contact on; Slopestyle 1 heat; Big Air and Super Pipe 2 heats,
  the best counts; Jam contact off, Showoff on, two humans; Free Ride is not in Quick Match.
- The stub writes OL1a's `host S` (the host's slot) for private lobbies; against a server older than OL1a it holds
  the rules' keys back. Jam starts are refused until round OM1b (since OM1b: run, section 11).

### 10.5 Heats start clean; the between-heats card (round HT1, 2026-12-07; no protocol change)

The user's first two-PC match with heats (a Super Pipe Jam at Perpendiculous, location 13, 2 heats, total): after the first heat both games froze, a text flashed for the host, and the next heat started broken, spectating others mid-heat, and a loading sign stayed
in the bottom right. The logs (copied to scratch, never in git) and a loopback reproduction showed four causes:

1. **The spectating in heat 2.** Each PC showed "SPECTATE L1 / R1", then "SPECTATING TESTPC", while its rider rode
   (the main PC's log: `watching TESTPC` at race tick 8,344; its heat 2 began at 8,064). pc/net/spectate.cpp kept its
   state per race number, so heat 1's finish tick (8,029) stood: the prompt came 180 ticks after it, inside heat 2, and
   L1 / R1 (trick buttons) counted as spectate presses. **Fix:** the state is per race and heat (`Sync`), and
   `PcNetSpectateHeatRestart` clears it at the restart. It also puts a camera or HUD panel left on another rider back
   on the local one before `cCamera_onRestart` snaps it.
2. **The Loading sign** bottom right through heat 2. `cGFFinishlineState::gainFocus` shows the load indicator's reason
   4, and its `update` hides it once the results are in. A heat's end never gets that far (the hold stops the game at
   E + 1). **Fix:** `PcRaceHeatEndSign` (pc/net/race.cpp) hides reason 4 as the update would, as the card begins
   (logged).
3. **The freeze and the overlapping text.** The card counted 300 frames, so its length followed the frame rate (under
   a second at a high rate). It drew every line at one place: its offsets went through a view matrix that the native
   2D layout ignores. The restart's load then showed the frozen picture. **Fix:** the card below.
4. **No card on the second PC.** A client fast-forwarding at the heat's end kept its pictures dropped
   (`PcNetGlueDiscard`) and its tick rate for the whole gap. **Fix:** `ClientHeat` sets the rate to 1 and draws every
   picture once a gap begins.

Also per heat now: the client's `finished` (a desync in heat 2 would have been "watched on" as past the line instead of
recovered), `localFinish` (the resync's watch-on) and the server's finish-crossing log lines.

**The card** (pc/net/match.cpp `PcNetMatchRenderTop`, drawn by pc/net/notice.cpp's `PcNetCard*` in the HUD's 640 x 480
view, centred on any aspect, its backdrop a screen-wide fill):
- It begins when the heat's end is confirmed (E + 1; an online client's lockstep tick), fades in over the finish's
  picture in 0.6 s to an opaque dark backdrop, and the event restarts under it then (`kCardInMs`), so the restart's
  load is never seen. It stays through the load and the barrier and fades out (0.5 s) as the next heat's countdown
  begins.
- Its content: "HEAT h OF N" (the HUD's big text, gold), STANDINGS, a panel with a row per rider in the match's places
  after heat h (1ST .. 6TH, the player's name or a computer's character, the heat's result: a time, a score or DNF,
  the match's total: points, total time, the best or total score), the local rider in yellow; the foot "NEXT: HEAT
  h + 1 OF N" ("NEXT: THE FINAL HEAT" for the last) and what it waits for: LOADING..., GET READY, WAITING FOR
  PLAYERS (nothing while it fades out: the countdown follows). The game's own Loading sign is down for the card.
- Its shortest showing is `SSX3_HEAT_CARD_MS` (5000) from its start: the server's START is not earlier
  (`PcNetMatchCardDueNs`; every machine's card begins within a round trip of the server's), nor an offline race's
  release from the barrier. So the gap is a shown wait of about 5 s, longer only while someone still loads (then
  WAITING FOR PLAYERS, up to the 20 s heat wait of section 10.1). pc/net/prerace.cpp leaves its WAITING FOR PLAYERS
  and fade at the barrier to the card while it is up.
- Logs: `[match] heat h of N over (race tick E): the card, at least M ms; the restart under it in 600 ms`, `[match]
  the card: heat h of N's standings, next heat h + 1: STATE (T s)` per state, `[match] heat h + 1: the card is gone
  (T s shown)`, `[spectate] heat h + 1's restart: the spectating cleared (...)`, `[race] heat h over: the finish
  line's Loading sign hidden`, and on the server `heat h + 1: every player is at its barrier: it starts in M ms at race
  tick B (the card's shortest showing)`.

**Tests** (tools in scratch: a Linux loopback of the server and 2 clients with the descriptor's lines; a checker that
fails a client's `watching` line in a heat before that client's own finish in the heat):

- **Before** (fork 7ce394d1, a Super Pipe Jam at location 13, 2 heats): both clients log `watching` inside heat 2,
  before their own finish in it (the checker's FAIL), as on the test PCs.
- **After**, Linux -O2, 2 humans (asdfasdf, testpc) each pressing R1 every 1,000 ticks; per run: no `watching` line
  in a heat before the client's own finish in it, the card's states and its `gone` line per gap, the match line the
  same on the server and both clients and `ended complete`, 0 bad hashes:

  | Run | Heats, scoring | Hashes (bad) | Heats' starts (race ticks) |
  |---|---|---|---|
  | Super Pipe Jam, location 13 | 2, total | 288 (0) | 0, 4,034 |
  | Big Air Showoff, location 9 | 2, total, contact | 174 (0) | 0, 2,288 |
  | Slopestyle Jam, location 6 | 2, best | 904 (0) | 0, 13,139 |
  | Slopestyle Showoff, location 6 | 2, best, contact | 848 (0) | 0, 13,139 |
  | Slopestyle Jam, location 6 | 1 (no card; `watching` only after the finish) | 451 (0) | 0 |
  | Race, Snow Jam, 4 AI | 3, points, contact | 1,461 (0) | 0, 14,187, 29,672 |
  | Race, Snow Jam, 4 AI | 2, time | 1,038 (0) | 0, 15,361 |

- Windows -O2 (the user rendering with D3D11 at 1280 x 720, the partner at 960 x 720), Big Air Jam at location 9:
  2 heats (best) and 3 heats (total): PASS, 185 and 274 hashes, 0 bad. Each card 5.5 s on screen; the server's START
  4.3 s after the hold (the card's shortest showing). The frames (16:9 and 4:3, checked by eye, scratch only): the
  card with no overlap, heat 2's start with the clock at 1:00, no spectate prompt and no Loading sign.
- hub_check.sh `--lobby --rules loc=13/format=jam/heats=2/score=total --next "loc=0/heats=2" --end 60` (Windows -O2,
  fork ef7be3dc + HT1): PASS on both profiles (default, pc). Match 1 the user's case (a Super Pipe Jam at
  Perpendiculous, 2 heats, total): the card once on both members, heat 2 with no `watching` line, `ended complete`;
  match 2 a 2-heat Race, ended by the host after 60 s as before. Again on OL4 (1afb93bd + HT1, OL4's hub_check):
  PASS on both profiles, no `NOT DRAWN` line, the loopback Super Pipe Jam and Big Air Showoff runs PASS as above.
- Gates (fork ef7be3dc + HT1, then again on OL4's 1afb93bd + HT1): classic -O0 and -O2 identical (3,000 race
  ticks); elf_check (retail checksum, hybrid byte-identical); stop_check PASS (race, freeride); net_selftest Linux and
  win32 PASSED; hub_stub.py --self-test OK; trap_check 0; odr_check 0 outside the baseline; override_check 0 findings
  (149 hooks); cc_check 0 fatal; pun_check at the baseline (91 283 55 0 1); fmt_check 0 SHORT; layout_check OK.
- Not run: the two-PC match (the second PC's game was running).

### 10.6 Heat 2's start: a slow client's desync sent it to the lobby (round HD, 2026-12-08; no protocol change)

**The report:** the user's 2-heat Super Pipe Jam at The Junction (location 11) on the alpha VPS, release
0.2.1-alpha+1d4bda51, three clients: two on the main PC, one on the second PC over the internet (rtt up to 137 ms,
many late inputs). After heat 1 the second PC was back in the lobby; the main PC's two clients rode on. The race
server's log (round DC; the copies hold addresses and names and stay in scratch): heat 2 began at race tick 7,285 and
`slot 0 DESYNC 1 at tick 7287`; 7,287 is no hash tick, so the client's reason was a rollback past the ring. The
client's own log was not kept (the release wrote none: below).

**The cause** (read in the code, then reproduced by `tools/online/heat_start_check.sh`):
1. A heat ends at E, the results gate's release (the finish tick + 32, ROLLBACK section 13). OL1a put the client in
   lockstep from E + 1 (`PcNetMatchLockFrom`) so that its frame would take every correction. But E + 1's frame
   enters in the finish line's replay (game flow 5, replay state 13), where the ring ends at the frame's
   update_begin, before the rollback the frame asked for is served. A slow client has a correction due there.
2. The request stayed in pc/net/rollback's `s.request` through Deactivate, the restart's fence and Activate
   (netgame's own `pendingRollback` was cleared, rollback's was not). Heat 2's first ring frame (its AI tick 1, race
   tick 7,286) served it: "AI tick ... not in the ring", a TooDeep, and netgame's backstop (`onlineTooDeep` against
   `g.tooDeep`) called LostSync at confirmed + 1 = 7,287.
3. The consequence: a hub race with no snapshot to resynchronise from leaves for the lobby. A heat's first seconds
   had none: Activate drops every snapshot at the restart's fence, and the heat's first hash-confirmed one comes with
   its first checks.
4. Found on the way (the repro's first run): a slot on the server's bot from tick 0 (an absent player) in Jam or
   Showoff, whose AUTO flag is simulation input from tick 0, makes AI tick 0 a correction. AI tick 0 is the pre-race
   tick, before the ring's first point: "AI tick 0 not in the ring", a desync at the start of every race and heat.
   The user's run had no absent slot.
5. Latent: `onlineTooDeep` was never reset per race (netgame's `g.tooDeep` was): one TooDeep in an earlier race of the
   same process would have faked a desync at the next race's first tick.

**The fix** (fork commits: the test, the fixes, the log file):
- **The heat's lockstep from E** (netgame `HeatEndLock`, `PcRollbackGateTick`): for a heat with a next one, the
  client is in lockstep from the gate's release tick, the ring's last frame, which takes every correction of the heat.
  One lockstep tick earlier at a heat's end; the go, the barrier, the card and the restart are unchanged.
- **No rollback request crosses a ring:** a request still pending when a ring ends is dropped and logged
  (Deactivate: the state hashes check whatever it would have changed); Activate starts with none; an in-race ring
  restart (the high water, a fence) counts its lost request as a TooDeep (a desync, as before, never carried). The
  online counters are per race (`PcRollbackOnline`), and netgame re-bases `g.tooDeep` there.
- **A rollback to AI tick 0 is served from AI tick 1,** the ring's first point (the countdown's first frame): AI tick
  0's pads are neutral on every machine (the server closes it neutral). Only format counters outside the state hash
  (`sSim`'s AUTO bookkeeping) may differ by that one tick. Logged once a race.
- **A heat's start is a snapshot** (netgame `HeatSnap`, `PcRollbackSnapKeepWhy`): the state after a heat's first tick,
  kept once the heat's ring holds it. A desync before the heat's first hash-confirmed snapshot resynchronises in place
  (N4's SnapResync) instead of reloading, or, in a hub race, leaving for the lobby. A desync again before the next
  check drops it (N4's rule): then the reload or the lobby as before. A catching-up client (a rejoin) has no ring yet
  and logs "not kept".
- **Rejoin Race between or in heats** (section 10.3's open item) works: a second process with the slot's resume token
  catches up from tick 0 through heat 1, the restart and the barrier into heat 2, and takes its rider back.
- Test knobs (off by default): `SSX3_NET_FORCE_ROLLBACK=lock` (each tick of a heat's lockstep asks for a faithful
  one-tick rollback: the correction a slow client has due there) and `SSX3_NET_DESYNC=h+N` (N ticks after a later
  heat's start).

**Tests** (Linux -O2 loopback, the race server and one client at `lat=130,jit=30`, slot 1 on the server's bot;
`tools/online/heat_start_check.sh`; the default: a 2-heat Super Pipe Jam at location 11, best heat):

| Run | Result |
|---|---|
| The test alone on 0.2.1 (fork 90c1fb44): plain, forced | FAIL: heat 1's "AI tick 0 not in the ring" (the server: `DESYNC 1 at tick 0`), then heat 2's first frame "AI tick 3292 not in the ring" and a desync at 3,295: the user's case |
| The same on 0.2.2 (c507b9ba, SR's watching from the finish): plain, forced | FAIL, as on 0.2.1: the AI tick 0 desync at the start and heat 2's "AI tick 3292 not in the ring" (SR's confirmed ticks past the finish do not cover the lockstep's request) |
| Fixed, plain, forced (`SSX3_NET_FORCE_ROLLBACK=lock`) | PASS: heat 2 at 3,294; 249 hashes, 0 bad; the forced request at E + 1 dropped and logged; AI tick 0 served from AI tick 1 |
| Fixed, plain, not forced | PASS: 249 hashes, 0 bad; nothing dropped at a ring's end |
| Fixed, `--desync 4` (h+4) | PASS: the desync at 3,300 resynchronised from heat 2's start (3,294) in 35 ms; the server gave the slot back at 3,353; 1 bad hash (the desync's own) |
| Fixed, `--rejoin 3400` (a crash 106 ticks into heat 2, Rejoin Race) | PASS: the second process caught up from tick 0 through heat 1 and the restart to 4,034 in 4.1 s; the player from 4,081; 0 bad hashes |
| Super Pipe Jam, location 13, total | PASS: heat 2 at 4,251; 223 hashes, 0 bad |
| Big Air Showoff, location 9, total | PASS: heat 2 at 2,502; 176 hashes, 0 bad |
| Slopestyle Jam, location 6, best | PASS: heat 2 at 11,376; 725 hashes, 0 bad |
| Race, Snow Jam, 4 AI, 3 heats, points, contact | PASS: heats at 14,842 and 28,524 (each kept as a snapshot); 1,460 hashes, 0 bad |
| On 0.2.2: plain forced, `--desync 4`, `--rejoin 3400` | PASS, PASS, PASS (the same ticks and counts as above) |

Round LS's race-start desync (its HUB.md 35.6: a hub Jam with a rider on AUTO, "a rollback past the ring" at race
tick 0) is item 4 above, fixed by the rollback to AI tick 0 from AI tick 1: every run above starts clean.

**The log file** (ALPHA.md (private notes) 6.7; host/plat/logfile): everything written to stderr also goes, a line at a time, to
%LOCALAPPDATA%\SSX3\logs\ssx3-DATE-TIME.log (Linux: ~/.local/state/ssx3/logs; `SSX3_LOG_DIR`), the newest 5 kept. On
while stderr is a console (a release, a developer's run), off when it is a file or a pipe (the tests, the race server,
a .bat's redirect); `SSX3_LOG_FILE=1` / `0` forces it. Each line is scrubbed before it is written: the profile folder
becomes %USERPROFILE% (Linux: `~`), the disc image's path `<disc>` (registered by cdvd's open and discdata's
CheckImage). The Windows crash report's lines are scrubbed the same way and its copy ends with the log's last 200
lines; the exit, HostFatal and a crash drain the pipe first. The release README (section 10) now says where the logs
and the crash report are: the "next start asks to send" flow it promised is not built (ALPHA.md (private notes) 6.7).

Tests: Linux, 6 runs with `SSX3_LOG_FILE=1`: 5 files kept; the newest equals the console with the scrubbing
applied (95 lines); no $HOME and no disc path in any. Windows (win32 -O2, from WSL): the log file written, 8 lines with
%USERPROFILE%, 4 with `<disc>`, the profile's path in none. Not exercised: a Windows crash's report with the log's
tail (the test server never reached its load: no crash).

Gates (Linux -O2 unless said): the state hashes unchanged (every loopback above: the client's hashes equal the
server's); the sync test (SSX3_SYNCTEST=8, SSX3_SYNCTEST_WRONG=2) over the 2-heat Super Pipe Jam offline: 0 failures
over 8,927 rollbacks, heat 1 identical to the plain run over 4,310 ticks (rand.bx aside); heat 2 starts from a different
state, as the sync run's heat 1 ends 32 ticks later (the results gate, which the plain offline run has not); classic -O2
(0.2.2 + HD) and -O0 identical over 3,000 race ticks; net_selftest Linux and win32 PASSED; elf_check (retail checksum;
hybrid byte-identical); odr 0 outside the baseline, override_check 0 findings, trap_check 0, layout_check OK, fmt_check
0 SHORT, cc_check 0 fatal; builds Linux -O2 / -O0, win32 -O2, the server target. Not run (3 game processes, over this
round's cap of 2): hub_check.sh and loopback_race.sh.

## 11. Jam, the 2-6 human trick format (round OM1b, 2026-12-07: game and server side; the lobby offers it since OL1b)

The user (MODES_ONLINE 6.1, 6.2): riders split evenly between the two gates, the others ghosted. D1 humans only, D4 the top three medalled, D6 a drop freezes the score (AUTO), D7 contact off; world
objects stay shared (shared world objects first; per-rider worlds a stretch goal).

### 11.1 What was built (pc/net/format.{h,cpp}; src only as five host-only hooks; no protocol change)

- **The descriptor** (RACE.md section 2): `format jam` on path 2, Slopestyle (5-7), Big Air (8-10) or Super Pipe
  (11-13), location 22, or location 0 under the dev track selector (SSX3_DEV_TRACK: an imported course); 2-6 humans,
  `ai 0`, `mission 0`, riders = humans, no free ride; `contact 1` is refused ("the riders are ghosts, contact is always
  off"). The game's own handler runs it (path 2's `cGMMPSlopeHandler`), with these changes:
- **The start** (hook `freeroam_spawn`, OF1's, dispatching to `PcNetFormatJamSpawn` first): the gate's two spots are
  the course's type-1 start points 0 and 1; riders 0, 2, 4 take the first, 1, 3, 5 the second (they overlap: ghosts).
  Before, riders 2-5 took the course's third point or the first one's place.
- **Ghosts:** contact is off for every pair (`net_contact_off`); the other riders are drawn transparent, fading near the
  camera, the nametags kept (RENDERER3D.md "OM1b"; presentation only).
- **Each rider's own clock** (hooks `net_checkpoint` in `cGMMPSlopeHandler::riderCheckpointHit`, `net_rider_clock` in
  `cRider::updateFinishTest`): the event's clock (`uiTimeLimit`, the handler's, unchanged) plus the rider's own
  checkpoints' seconds (`sSim.ext`). A checkpoint adds its seconds to the rider who hit it unless that rider's clock
  had run out (the game's test against the AI tick), never to anyone else's; each rider times out alone (a
  did-not-finish, score 0: the game's rule). The HUD's clock and the countdown's beeps are the shown rider's
  (`net_hud_clock` in the HUD's draft, `net_sound_clock` in `cSSXAudio::UpdateTimedEvent`). Big Air and Super Pipe
  have no checkpoints: each rider's clock is the event's.
- **L1 and L2 for six** (section 1.4): `net_checkpoint` keeps each rider's count in the format's page (the handler's
  `short LastCheckpointHit[2]` is never indexed past 1), and `net_trick_ranked` (after the game's `sortScores(2)`)
  ranks every rider: the best score first, a finisher before a did-not-finish on equal scores, then slot order (a
  stable sort: the same on every host). **Without a format** a path-2 trick event with 3-6 riders gets the game's own
  rules over the whole field (L2's overrun and L3 gone: a rider extends the one clock when its count passes every
  other rider's) and every rider ranked (L1); with two riders the game's code runs untouched.
- **Pickups** (pc/tracks/race.cpp, `PickupsPerRider`, an early block in `Pickups`; main's coordination with T7D):
  on an imported course each rider takes each pickup once on its own (its multiplier or boost); the pickup stays live
  for the others, the rider's taken bit (the format's page: the rollback set) stops it taking it again in the heat,
  and the shown rider's taken pickups are not drawn (`PcTracksPickupHidden` in host/gfx's `RenderModel`). **SSX 3's
  own courses** *(corrected in round JP, section 13)*: OM1b said they had no pickups to instance. They do: the trick
  courses' multiplier and point icons and the career collectibles are world-script pickups (a magnet node each), and
  the first rider's take hid one for everyone. Since JP each rider has its own (section 13). The world's objects
  (breakables, moving parts) stay one shared world (the user's choice; per-rider worlds are the stretch goal).
- **An imported course's clock:** location 22 has no simDB row (the handler's `getTimeLimit` gave 71,582,787 s); in a
  Showoff or a Jam each heat's clock is the course's own Showoff clock from its data (`PcTracksShowoffClock`, as Track
  Packs' solo Freestyle; Garibaldi 120 s), set at the heat's first tick.
- **Results:** the places above; the top three get their place's medal (none for a did-not-finish); the help line
  reads `NAME wins` or `A tie for first`; a rider who finished under the bot reads `NAME AUTO`. Every machine logs
  `race N format jam: event E, location L, outcome win|draw, winner S; k: score X, dnf D, auto A, bot_ticks B, spells
  N, place P, checkpoints C, clock_ext E` (the stub's results parser reads Showoff's and Jam's lines alike: `format`,
  `event`, `match`).
- **Heats** (OL1a): each heat starts with fresh clocks, checkpoint counts and pickups; best or total as the match's.
- **A drop** (D6): Showoff's AUTO for any of the six slots (the score frozen at the drop, unfrozen on a rejoin; the
  bot is a ghost anyway). `SSX3_SHOWOFF_AUTO=slot:from:to` works for Jam too (offline tests).
- **State:** the format's page (AUTO, frozen scores, finishes, places, each rider's clock and count, the taken
  pickups) is in the rollback set in a Showoff, a Jam or a 3-6 rider event without a format; none in races.

### 11.2 Tests (scratch builds; offline runs are lockstep descriptor races with ride files)

The round's diff was built on fork 94acd3e7, then rebased onto T7D (d17deb7f) and QK1 (3b79d41c); on the last the
6-rider Jam and Garibaldi sync tests, Windows = Linux, classic, elf_check and the static checks were run again, with
the same results as below.

- **Unchanged per tick** against the base (94acd3e7, the same OM1b diff before its rebase onto T7D): a race of 2
  (3,600 ticks), a 6-rider race under the sync test (0 failures over 3,771 rollbacks), a format-less Slopestyle of 2
  to its results, a format-less Big Air, a Showoff Slopestyle to its results: no simulation difference (the hash
  groups; `rand.bx` aside, as every round).
- **Jam offline:** Slopestyle (location 6) with 2, 3 and 6 humans, Big Air (8) with 2, 3 and 6, Super Pipe (11) with 2,
  3 and 6, each to its results. Each rider's own checkpoints and clock: in the 6-rider Slopestyle P1 hit one
  checkpoint (75 -> 165 s) and timed out alone at race tick 10,080, the others riding on (their clocks 225 s). Places
  by score with DNFs last; medals (a 6-rider Big Air: P4 gold, P5 silver, P1 bronze, "Partner3 wins"; a 3-rider Super
  Pipe with one finisher: one gold). Heats 2 (total) over 2 heats; AUTO on two slots (`2:3000:-1, 4:2000:6000`: P3
  frozen at 2,520, P5 back at 6,000 with 1,510 of the bot's points dropped). Refused: `contact 1`, 7 humans, AI.
- **The sync test** (SSX3_SYNCTEST=8, a wrong guess every 2nd tick): a 6-rider Jam Slopestyle 0 failures over 13,706
  rollbacks, Big Air 3,806, both with the plain run's places.
- **An imported course** (Garibaldi, Tricky, through SSX3_DEV_TRACK at location 0 -> 22): a 6-rider Jam (the
  autopilot's recorded pads, slots offset 0-120 ticks): 12 takes, pickups 5, 9 and 48 each taken by 2-3 riders, the
  places 1. P2 4,220, 2. P5 3,320, 3. P3 1,910; under the sync test 0 failures over 18,195 rollbacks, the same places
  and takes (the taken bits in the rollback set). The heat's clock: the track's 120 s.
- **Windows = Linux:** a 3-rider Jam (local slot 2), 14,020 hash lines, no difference (rand.bx aside).
- **Loopback** (the race server and 2-3 clients on Linux): Slopestyle 2 humans 440 hashes / 0 bad, the results and a
  gold; Big Air 3 humans with a drop at 1,200 ticks (P3 on AUTO at race tick 1,229) 103 / 0 bad; Super Pipe 3 humans
  256 / 0 bad to its results. Six humans: the hub check (HUB.md section 26).
- **The ghosts** (frame crops in the round's scratch): D3D11 at 1920 x 1080 and the software back end, near ones
  faint (0.11-0.15 at 2.6-3.9 m) and further ones clearer, nametags drawn, the local rider solid.
- **Gates** (on the rebased branch): elf_check (asm-only checksum OK, hybrid byte-identical); classic -O0 and -O2
  identical (3,000 race ticks); trap_check 0; odr_check 0 outside the baseline; override_check 0 findings (134
  hooks); cc_check 0 fatal; pun_check at the baseline (55 / 0); fmt_check 0 SHORT; the determinism audit OK (Linux
  and Windows); layout_check OK.

### 11.3 Limits and open points

- **The HUD's standings** (L5) still show 0 for riders who have not finished (the game's live scores are the
  finish's): a live per-rider standings panel is the lobby / HUD round's. *Closed in round UX2* (HUB.md 28.1).
- **Far ghosts' alpha** (0.45) was checked by eye on a few frames only; `SSX3_JAM_GHOST` tunes it for the user's look.
- **Shared world objects** (the user's choice): a breakable hit by one rider is gone for all; per-rider worlds stay
  the stretch goal.
- **SSX 3's own courses** *(corrected in round JP)*: they have pickups (multipliers, point icons, collectibles), and
  one rider's take removed them for all; each rider's own since JP (section 13).

## 12. Free Ride online in the hub's private lobbies (round OF2, 2026-12-07; game, server and lobby side)

The user's D3, D8, D9 (§6.2, §8): Free Ride is private-lobby only, the host sets the location, the start point, the
timer and the finish zones, and can end the session for everyone; no money, collectibles, missions or events. OF1
(§8) built the world for 2-6 riders offline; this round runs it from the lobby to the race and back, and closes OF1's
open items (§8.4). No protocol change (protocol 10).

### 12.1 What was built (pc/net/freeride.cpp, pc/net/netgame.cpp, pc/net/race.cpp, pc/hub/; src untouched)

- **Hub to race:** the lobby's rules (HUB.md 25) start an online Free Ride with 2-6 humans and no AI: the sheet's
  Location row now offers Peak 1's, Peak 2's and Peak 3's backcountry (locations 14, 15, 16), each with its measured
  start points named for the player and listed top down (`PcHubStartStep`): 14 as OF1 (ten); 15: the top 1-3 (points
  0, 2, 8, height 278,000), down the peak 1-6 (1, 3-7); 16: the top 1-3 (0-2, height 740,000), down the peak 1-4
  (3-6). The stub offers the same (`FREERIDE_STARTS`). The hubs (17-21) are not offered: they have no start point of
  their own in their path files (the path system is the start location's, §8.1).
- **The client's hold (OF1's open item):** an online client begins a commit's tick C = D + 32 only once C is
  confirmed, through the net layer's own hold (OL1a's `lockFrom`: `PcNetFreeRideLockFrom`, the earlier of it and the
  match's). That hold polls, acknowledges and sends while it waits, so nothing deadlocks; C's frame takes every
  correction, so the commit after it (race_hold) follows a final state and no correction can reach back past it.
  While a commit's sections settle (no ring point is taken then) and for 8 AI ticks after (the new ring's first
  points: a tick begun unconfirmed beside the restart found no point to roll back to) the client begins confirmed
  ticks only. The cost: a
  hold of about one round trip per commit (2-human loopback at 65 ms: 21 holds, 843 ms over six commits) and the
  client's own inputs for the held ticks arrive late (the server's guess is used: 135 of 4,500 ticks).
- **Eviction (OF1's open item):** the needed set is the union of the riders' locations within the pool (current
  locations first, by slot, then next ones; the cap as OF1's). What no rider needs stays resident until the pool needs
  its room (lazy). A commit loads or unloads, never both: when the needed sections do not fit beside the resident ones,
  an unload commit comes first (its sections settle in about 8 frames, 10-22 ms, while the simulation runs; the
  rollback takes no point meanwhile) and the loads follow in the next commit (decided the tick after, committed 32
  later). Never evicted: any section of a rider's current or next location (even one the cap left out of the need)
  and the sections the game keeps (43-48). If no room can be made, the needed locations that fit are added.
- **The session HUD (OF1's crash found):** the game's free-ride HUD without the collectibles (0x80), the money
  (0x100) and the two-rider points comparison (0x8000000), plus the session's clock counting down when the host set a
  timer (hooks `freeroam_hud`, `freeroam_hud_clock` in host/drafts' `cOVStateHUD1P::onUpdate`). OF1's crash in slots
  2-5 was that comparison row: `cOVStateHUD1P::onRender2D` reads `Players[1 - rider]`, so a rider in slot 2-5 read
  before the array and dereferenced its `mMetrix->Totals.TotalPoints` (+0x198 = 0xFC + 0x9C) on a null. The standalone
  points HUD (pc/tracks) set that row for every slot; the multi-rider Free Ride now clears it.
- **The end:** the timer, every rider's finish (finish zones on) or the host's End match ends the session on every
  machine at one race tick. Each machine logs `race N free ride: WHY at race tick T; riders H; finished F...`; the
  race server then exits as at a race's end (`PcRaceSessionOver`: its goodbye at exit) and each client says its
  goodbye and goes back to the front end, which opens the lobby (hub_return). The host's End match is OL1a's path
  (the server's `end` command, `EndByHost`). The stub reads the free ride line (results `outcome` "finished", one row
  per rider with `free_ride` set, no place, time or score; "ended" for the host's end).
- **No intro skip in a free ride:** the race layer's skip of the pre-event overlay (a hub race's `intro 1`) asked the
  overlay manager for the next overlay of a null state (a free ride has none): both clients of the first lobby run
  crashed at the start (`cOVStateManager_gotoNextOverlay`, a read at +0x98).
- **What the lobby shows after it** (no results card: no objective): the last race panel says "Session over" (or
  "Ended by the host"), the track and "Free Ride", and the riders who rode, each with a dash for the place and no time
  or score.
- **Test options:** `SSX3_FREEROAM_SPAWN=i0,i1,...` (each slot at its own start point: riders apart); OF1's
  `SSX3_FREEROAM_PLACE` (location labels moved, riders not); `SSX3_FREEROAM_BLOCKS`.

### 12.2 Memory: the pool stays 120 blocks (measured)

- **Why OF1's 224-block pool crashed:** 224 x 128 KB = 28 MB, the whole game heap. The arena is 44 MB (20-64 MB);
  with rollback on, its top 16 MB is the presentation pool (hull pages, sound and file buffers), so the game heap is
  20-48 MB, and the section pool comes out of it: the first allocation after it (`cAIFwdDiffCache_Init`) got null.
- **The ceiling is 64 MB of address space:** the world cache stores stream data addresses as (address >> 2) in 24 bits
  (mem.c, RESIDENCY 4.3 H1), so the arena, the presentation pool and the image all live below 64 MB.
- **Measured at 120 blocks:** arena high-water 44.7 MB (offline sync test, 6 riders, pool on) and 41.5 MB (a 2-human
  online client), of 48 MB; the presentation pool's peak 5.4-5.7 MB of 16 MB; a dedicated server (no presentation pool)
  46.3 MB of 64. So 6 riders leave about 3 MB: about 16 more blocks with a thin margin, which buys no extra location
  in most combinations. Decision (best judgment): keep 120 and the cap.
- **What 120 holds:** two of the large locations (Peak 2 and Peak 3's backcountries: 85 estimated, 81 used) or a peak's
  backcountry with one or two of its hubs; six riders on six different locations (up to about 300 blocks) do not fit.
  A rider whose location the cap left out rides on what is resident (the game's out-of-bounds reset catches a fall).
- **Lifted (round MEM1, 12.6):** the arena reaches 128 MB and the pool is 384 blocks. Before it, **the way to the
  whole mountain for six (next):** lift the 64 MB ceiling: a host-only wider tag in the world cache
  (its (address >> 2) encode and the `(v >> 8) << 2` decoders in worldcache.cpp, worldview.cpp, world.cpp,
  wscriptcache.cpp, with 16-byte aligned stream data) and the arena moved above 64 MB; or shrink the presentation pool
  (its peak is a third of it; a full pool is fatal, so only with a measured margin on every location).

### 12.3 Tests (Linux -O0 builds unless said; offline runs are lockstep descriptor races)

| Run | Result |
|---|---|
| 6 riders, labels moved over 4 phases (hubs, Peak 1's courses, Peaks 2-3, back), 5,000 ticks | 7 commits (3 unloads); unloads settle in 8 frames (10-22 ms), loads in 2 (36-108 ms); sync test (K 8, wrong 2) 0 failures over 4,894 rollbacks; plain == sync; Windows == Linux (5,923 hash lines) |
| Riders apart (`SSX3_FREEROAM_SPAWN`): 6 riders over Peak 3 (points 0-6) and over Peak 1 (0-9), 20,000 ticks | no fall (the biggest drop after the spawn's settle 13,442 units/s; a fall through runs past 15,000); commits as riders reach HUB_E and course 4; the scripted pads do not cross a peak, so "the whole mountain" was not ridden |
| Peak 3, 6 riders apart, sync test, 8,000 ticks | 0 failures over 7,981 rollbacks |
| Loopback 2 humans (lat 65), labels moved (2 unloads, 4 loads), `session 75` | 3/3 exit 0; 149 / 0 bad hashes on both clients; 0 rollbacks out of the ring (OF1: a rollback past the ring on client 5); the timer at race tick 4,500 on all three; the server exits, both clients back to the menus |
| Loopback 6 humans, labels moved (first builds) | every client desynced at 1,560: the cap had left the riders' own location out of the need and an unload evicted it under them (fixed: never evict a rider's location); then one client's "AI tick 643 not in the ring" (a tick begun unconfirmed beside the ring's restart after a settle: fixed, the client stays confirmed-only for 8 ticks after a settle), and two clients crashed once at race tick about 150 in the music (12.4) |
| Loopback 6 humans, labels moved (fixed) | 7/7 exit 0; 149 / 0 bad hashes on all six; 0 desyncs; 0 requests out of the ring; 3 commits (1 unload); the timer at 4,500 on all; all six back to the menus; holds 28 (551 ms) on a client |
| Loopback 6 humans on Peak 3, riders apart (`SSX3_FREEROAM_SPAWN=0,3,4,5,6,1`), 9,000 ticks | 7/7 exit 0; 0 bad hashes; 0 desyncs; a load commit as riders reach HUB_E (5 sections, 67 of 120 blocks); one client one request out of the ring at AI 3,534 (12.4), recovered (the bot, the reconnect, the reload) and finished; all six back to the menus |
| hub_check, 2 humans, Peak 3 from the top, timer 5 min, the host's End match at 70 s (Windows) | first run: both clients crashed at the start (the intro skip, 12.1; fixed); then: the race, the host's end at race tick 2,919 on both members, both back in the lobby, the server ended by the host, the stub "race is over (ended)" |
| hub_check, 2 humans, Peak 2 from the top, timer 5 min, finish zones off (Windows) | the timer's end at race tick 18,000 on both members, both back in the lobby, the server "free ride: the timer at race tick 18000", the stub "race is over (finished)": PASS |
| hub_check, 6 humans, Peak 1 from point 9, the host's End match at 90 s (Windows; 7 processes alone) | the host's end at race tick 3,952 on all six members, all six back in the lobby, the server ended by the host, the stub "race is over (ended)"; no crash in slots 2-5: PASS |
| Windows == Linux (the final build, the eviction run above) | no sim difference over 5,923 hash lines; 7 commits on each |
| Races and trick events against the base (fork 2ecf5846's parent, c733b41f) | race2, race6, ss2, 3,600 ticks: no sim difference (4,201 / 4,201 / 3,786 lines) |

**Gates** (the rebased branch): elf_check (asm-only checksum OK, hybrid byte-identical); classic -O0 and -O2 identical
(3,000 race ticks); trap_check 0; odr_check 0 outside the baseline; override_check 0 findings (139 hooks); cc_check 0
fatal; pun_check at the baseline (91 283 55 0 1); fmt_check 0 SHORT; the determinism audit OK (Linux and Windows;
-O2 Linux); layout_check OK.

### 12.4 Limits and open points

- ~~**A section change the game makes itself**~~ (the 6-human Peak 3 run: a settle at AI tick 3,539 with no commit)
  **Closed (round FS1, 12.7):** no section changed. It was client 4's own stream pause (its camera waiting for
  streamed data), which the free ride counted as settling and which ended the ring.
- ~~**The music crash**~~ (`cSongInstance::GetStreamHandle` read a null Pathfinder player under
  `cMusicSys_UpdateSong`) **Closed (round FS1, 12.7):** the rollback restored the Pathfinder glue's player table,
  which was not a kept range, under the live PATH layer.
- **The whole mountain for six riders apart** needed the memory ceiling lifted (12.2; done in 12.6, round MEM1).
  The scripted pads do not cross a peak: the spread across peaks was tested with moved labels and start points, not
  with a ride across.
- **The session clock's draw** was not checked by eye this round (its value comes from the hooks; the hub runs had
  no frame dumps).
- **The hubs (17-21) as a lobby location:** no start point of their own (their own path systems are a Conquer the
  Mountain item, 12.5).

### 12.5 What online Conquer the Mountain needs next (2 humans; a list for its design)

The free ride's world carries over (per-rider locations, section commits and eviction, the client's hold, the end and
the lobby's return). What it does not have:
- **Per-rider paths and gates:** the path system and the event gates are the start location's (8.1); each rider needs
  its own (the AI, the gate triggers, the out-of-bounds reset), decided from simulation state as the commits are.
- **Missions and events per rider:** the game's mission and event state (`cGameEvent`, the event gates' menus, the
  mission ticks, the results) is one rider's. Needs a decision: both riders enter an event together (a vote at the
  gate, the event run as a 2-human race or trick event, the other rider waiting or ghosted), or each rider's own
  events with the other as a ghost; and what a rider who is not in the event sees.
- **Career data per player:** progress, money, unlocked peaks and gear, medals, the event list are one profile's
  (the career DB, cBE's interfaces). Two profiles pinned on the race server, each player's own saved on their own
  machine (P9's folder card), the server's word on what was earned; which player's mountain is unlocked (the host's,
  or each rider limited to their own) is the user's call.
- **Collectibles and money per rider:** the pickups' collected state is the world's (one bitfield); per-rider state in
  the simulation, each client drawing its own rider's (presentation only, as OM1b's per-rider pickups), and the HUD's
  money and collectible rows (0x100, 0x80) for the local rider.
- **Memory:** two riders on two peaks fit (two backcountries: 85 of 120 blocks); a backcountry with its hubs for each
  rider does not always: the 64 MB ceiling (12.2) is the limit to lift first. Lifted by round MEM1 (12.6): 384 blocks
  hold any six locations.
- **A partner's drop:** the free ride's bot takes the slot; in a career the partner's progress must not be earned by
  the bot (frozen, or the session ends to the lobby with what was saved).

### 12.6 The 64 MB ceiling lifted: six riders on six locations (round MEM1, 2026-12-07)

12.2's follow-up. The world cache's tags keep (address >> 2) in 24 bits; on the host an address at or above 64 MB is
now a "far" tag (the field a marker, the whole address in the tag word's shadow: include/world/wctag.h; the design,
why not a shift or a wider tag, and the rollback's side in docs/port/LIMITS.md). The arena is 0x01400000-0x08000000
(108 MB; 128 MB is MEMSYS_validaddress's main memory), the presentation pool its top 16 MB, the game heap 92 MB with
rollback on. The free ride's section pool is 384 blocks (48 MB; `kPoolBlocks`, OF1-OF2's 120). The PS2 build is
byte-identical; the classic run and races do not change (below).

**The sets** (each section's estimate from its global page, sky and transport sections counted once;
`SSX3_FREEROAM_SETS=1` logs the data):

| Set | Estimated blocks |
|---|---|
| The largest six-location union: locations 0, 2, 3, 4, 5, 16 | 287 (271 used) |
| The five hubs (17-21) | 181 |
| The five hubs and a run (the largest: 2) | 221 |
| The whole mountain (22 locations) | 640: does not fit beside the rest |

384 blocks hold any six locations and keep about 100 blocks of what riders left (lazy eviction, 12.1).

**The far form in use.** The game heap's high-water reaches 80.8 MB in the six-location set, and the presentation
pool lies at 0x07000000-0x08000000: tags past 64 MB are stored far in every free ride and race with rollback on (the
log's "the first world cache tag past 64 MB", e.g. 0x07180700, a presentation pool image). The oracle
`SSX3_WC_TAG_FAR=1` (every tag far) gives the same per-tick hashes as the base build in race 2, race 6 and a trick
event (ss2), at -O0 and -O2.

**The checks (fork 92cf28c1 + MEM1):**

| Check | Result |
|---|---|
| PS2 build (tools/elf_check.sh) | the checksum OK; the hybrid build byte-identical |
| Races and a trick event per tick against the base (race 2, race 6, ss2; Linux -O0, -O2 with the oracle) | identical (the sim hashes; rand.bx is presentation) |
| The six-location free ride offline (sync test; fr6: labels over the largest union, the hubs, a run, back) | 0 failures over 6,945 rollbacks; plain == sync over 7,923 lines; Windows == Linux |
| Rollback snapshot cost, 384 against 120 blocks (fr6) | per point 0.074 against 0.078 ms, restore 0.240 against 0.242 ms, pages written ~550 both; lean points 65.2 against 70.7 MB |
| Loopback, 6 humans, the same six sets (Linux, lat 65, 6,600 ticks) | 0 bad hashes, 0 desyncs on 5 clients; the sixth hit 12.4's music crash at race tick ~90 in both runs (so did one of the base's; the base's others: 4 desyncs at tick 4,650, the cap leaving 12 locations out) |
| hub_check, 6 humans, the same six sets (Windows, ended by the host at race tick 9,945) | PASS: 0 bad hashes, 0 desyncs; peak working set 289-290 MB a hidden client, 458.5 MB the rendered one |
| fmt / pun / override / cc / determinism audit / trap / odr | unchanged (pun 91 283 55 0 1; cc as the base) |
| Windows memory before / after: hub_check, 6 humans, riders apart, no labels moved (the same sim on both; ended by the host at race tick ~9,950) | peak working set 301.8 -> 323.3 MB the rendered client, ~201.6 -> ~232.4 MB a hidden one; peak private 409 -> 608 MB and ~271 -> ~473 MB (commit: the shadow's 108 MB and the larger `.arena`, mostly untouched); address space 1,251 -> 1,455 MB of the large-address-aware 4 GB |
| A free ride offline replayed from a hub race's descriptor, no labels moved (17,000 ticks, Linux) | the same hashes as the base over 17,091 lines, to the hub crash below on both |

**Found: the hub crash (pre-existing; closed by round FS1, 12.7).** A free ride crashed on every machine at once
when rider 0 entered a hub: in the 6-human hub run from Peak 3's backcountry (start 0, riders apart), rider 0
enters location 21 at AI tick
16,058 and the focus script it starts calls `MultiParticleInstFunc`, whose `cMultiParticleMan::addInst` reads a
multi-particle system (`Particles[Id]`) that was never created (null; Windows: read of 0x4). Riders 1 and 5 entering
location 21 earlier did not crash it (the focus follows rider 0). The base build crashes the same way at the same tick
(offline: the hub race's descriptor `race1_*.race.txt`, hub_check's ride, `SSX3_FREEROAM_SPAWN=0,3,4,5,6,1`; the
crash at tick ~16,170 in both, with the 120-block pool too). MEM1's suspect, the free ride's take-over of the world
scripts' Section Activate (`PcHook_freeroam_section`), was not the cause: the sections a commit loads never had their
global scripts run (12.7). The runs above end before it (the host's End match at 200 s).

### 12.7 Free Ride's stability: the hub crash, the music crash, the stream pause (round FS1, 2026-12-07)

12.4's and 12.6's three open crashes. Each was reproduced, its cause found and fixed on the host; the PS2 build is
byte-identical and races do not change. `tools/online/freeride_check.sh` (offline, Linux) has the checks that would
have caught the first and the third; the base build fails both.

**1. The hub crash: a commit's sections never ran their global world scripts.** The game runs a section's global
world scripts in one place, `cWScriptMan::runGlobalScripts`, for the sections loaded at a location's start
(`cGFTrackStartState::gainFocus`, `cGame::partialRestart` / `resetWorld`, the replay's start). They set the section up:
its multi-particle systems (the MultiParticle command: `cMultiParticleMan::addParticle`), avalanche nodes, emitters,
the collectibles' pool. A free ride's commit loads sections later (12.1), so a hub's or a run's systems were never
made. ERA5 (location 4, beside Peak 3's hub) has instances whose focus script adds itself to multi-particle system 0
(`MultiParticleInst` -> `cMultiParticleMan::addInst` on a null `Particles[0]`): the crash when rider 0 rode past them
(a debug build's log: `addParticle` never called in the free ride; ERA5's own global script makes `Particles[0]` once
run). **Fix** (pc/net/freeride.cpp `RunSectionScripts`): the sections a commit adds are marked in the simulation's
page (`Sim::scripts`); once the commit has settled, their global scripts run at the top of the frame, before its
rollback point and tick, as `runGlobalScripts` runs them (no rider, no instance or process context), so every machine
runs them at one AI tick. The collect pool is the game's one pool of 64 ids, unchecked: each location's scripts collect
about 30 into pool 0, and emptied once for a commit of five locations, 115 ids ran into `cWScriptMan::GlobalTables` and
ERA5's fifth script crashed in `cLunoTable`'s operator[] (the six-location run). It is now set aside, emptied before
each section's scripts and put back (a free ride has no collectibles, D8). The simulation after a hub's commit differs
from the base's from then on (the hub's systems exist): expected.

**2. The music crash: the rollback restored the Pathfinder glue's player table.** The sound subsystem is outside the
rollback set (ROLLBACK.md 3): its heap and EA's snd `.bss` / `.data` are kept ranges. Two pieces of it were not:
`sound/bankmonitor`'s own `.bss`, `pathxSND_players[24]` and `pathxSND_banks[24]` (0x420 bytes, apart from EA's), and
the sound units' `.sdata` (`gSSXAudio` .. `gMusicSys`: the subsystems' pointers, the mix scalings, Pathfinder's hooks;
`cSSXAudio`'s long-air flags were the only kept words). The music's stream players open in the render's
`cSSXAudio::Update` (`cSongInstance::Update`), outside the simulation; a restore across an open took the player table
back to before it while EA's PATH layer (`PATHI_players`, kept) still held the voice, and `cSongInstance::
GetStreamHandle` (`pathxSND_getPlayer(PATH_getVoiceMonitor(voice))`) read the null slot under `cMusicSys_UpdateSong`.
A client's song opens inside its ring (the loopback's clients at race tick ~90: MEM1's crash came on the frame after a
rollback re-simulated ticks 83-89); offline the first song opens before the ring starts, so the sync test never saw
it. **Fix** (pc/net/rollback.cpp `BuildRanges`): both ranges kept (put back right after the restore, like EA's).
The crash is a race between a client's rollbacks and its song's open (MEM1 saw it in both its 6-human loopbacks and a
base run, at race tick ~90 on one client; this round's two, base and fix, ran clean): the cause is the mechanism
above, read from the code and a debug build's log of the open (`cSongInstance::Update`), not a failing run of the
fixed build. The kept ranges follow ROLLBACK.md 6's rule (the sound subsystem outside the set, all of it).

**3. The section change the game made itself: a client's own stream pause.** A debug build's log of the settle
(the 6-human loopback's descriptor, the camera on rider 4, the sync test): at AI ticks 46 and 3,539 no section's state
changed (the section map's and the world view's states as before, no sky swap), and the game's stream pause was set:
rider 4's camera waiting for streamed data (`cGame::IsStreamPaused` from `cGameViewMan::isStreamReady`), per machine
and presentation. `PcNetFreeRideSettling` counted the stream pause and the world view's states at any time, so the
client ended its ring with no commit and no hold (12.4's event: client 4, AI 3,539; also at AI 46 in every run).
**Fix:** the world view's states and the stream pause count only while a commit's sections are on their way (a
machine-local flag set by the commit, cleared when they have settled); the section map's own transitional states
always count. A client's stream pause is now an ordinary paused frame of the ring (the race rollback copes with
those). That showed a rollback bug: a frame's record took its stream pause from `IsStreamPaused` at the next frame's
entry, which the render's readiness check (`cGame::render`'s `IsReady`) can set after an update that ticked, so the
re-simulation paused where the first run had ticked (the sync test: "the frame simulated 0 ticks; its first run 1").
The record now takes the update's own decision (`IsStreamPaused` at `update_end`).

**The checks (fork FS1 on db5b84f5):**

| Check | Result |
|---|---|
| PS2 build (tools/elf_check.sh) | the checksum OK; the hybrid build byte-identical |
| `tools/online/freeride_check.sh`, the base (fork db5b84f5's parent 4c7bc020) | hub FAIL (the crash at ~16,170); own FAIL (3 ring fences, 1 commit) |
| `tools/online/freeride_check.sh`, FS1 | hub PASS (no crash to 17,000); own PASS (1 fence, 1 commit, 0 failures); six PASS (3 / 3, 0 failures over 2,955 rollbacks; 17 sections' scripts twice) |
| The six-location free ride (fr6, 8,000 ticks, 384 blocks, Linux -O0) | sync test 0 failures over 7,945 rollbacks; plain == sync == Windows over 8,923 lines |
| Races and a trick event per tick against the base (race 2, race 6, ss2; Linux -O0 and -O2) | no sim difference (rand.bx is presentation) |
| Loopback, 6 humans, the six sets (lb6: 110 s, lat 65; the fix and the base) | both 0 bad hashes (219 a client), 0 desyncs, no crash |
| Loopback, 6 humans, the hub run (290 s: rider 0 past ERA5 at ~16,170; commits of 5, 1 and 2 sections) | 0 bad hashes (579 a client), 0 desyncs, no crash to race tick 17,400; 18 fences, 18 commits |
| hub_check, 6 humans (Windows -O0; riders apart, their locations over six sets: the hubs 17-21 at 2,400; no end) | PASS: to the 600 s timer (race tick 36,000), 0 bad hashes (1,199 a client); the commits' scripts at one AI tick on all 7 processes (635, 2,468, 4,235, 21,159) |
| fmt / pun / override / cc / determinism audit / trap / odr / classic -O0 and -O2 / layout | as the base (pun 91 283 55 0 1; cc 11764 159 142 12 7029 0 0, the base's sites); classic identical 3,000 ticks |

### 12.8 The host's End match after a rollback: the 0.8.1 crash (round FRC, 2026-12-15)

**The crash.** The user hosted a 3-rider Free Ride on a Track Packs course (0.8.1, Windows), opened the pause menu
after about 9 minutes and chose End match, Yes. The client crashed on the front end's loading screen:
`cOVStateManager_pauseOverlayActive` (it reads `SSXApp->Game->UI`, the game gone) < `PcNetUiFade`
(pc/net/pause.cpp) < `cUIStateStack_render2D` < `cFELoadScreen_render`, while `PcNetClientRacing()` was still 1.

**The cause: the dialog's Yes ran twice.** The log showed it: `game state 4 -> 6 in frame 153855 (re-simulated; not
in its first run)`. In the Yes's first run `net_end_yes` handled it (section 10's OL1a: the request to the server,
`sEndAsk` cleared, the dialog closed). A correction then rolled back to a frame before the Yes. The dialog is in the
rollback set and came back, and its re-simulated frame read the same recorded pad, so Yes was pressed again. But
`sEndAsk` is this process's own static, outside the rollback set, so it was still 0. The hook let the game's own Quit
run (`cOVTemplate_Dialog::onWidgetEvent`, type 1: `cGame_exit`). The game went to the front end behind the session's
back: no goodbye, no `PcRaceLeave`, the client still "racing". The loading screen's UI fade then asked the pause
menu through the game that was gone. It needs only the host's End match through the dialog and a rollback whose
re-simulation spans the Yes's frame (likely online: the user's client rolled back about 30 times in 600 ticks).
The course, the event, how long the ride lasted and the earlier menus don't matter.

**Why the checks missed it.** hub_check's End match (`--end S`, rounds OL1b / OF2) is the stub's `end` command,
and `SSX3_NET_END_AT` sends the request directly. Neither presses the dialog's Yes, so there was nothing for a
rollback to re-simulate.

**The fix (pc/net/pause.cpp only; src untouched):**
- `EndAsked`: in a re-simulated frame, a Quit dialog (type 1) while the host races is End match's. Online, the pause
  menu's Quit leaves at once (`pause_quit`, no dialog), so End match's is the only Quit dialog. `net_end_title` and
  `net_end_yes` answer as in the first run. The request goes only from first runs.
- `MenuOpen`: `PcNetUiFade` and `PcNetPauseNeutral` ask `cOVStateManager_pauseOverlayActive` only while
  `SSXApp->Game` and its UI exist. The other per-frame and render hooks that reach the game (`PcNetHudUnder`,
  `PcNetHudRender`, `PcNetSpectateRender`, `PcNetFreeRidePromptRender`, spectate's input) already check it;
  `PcNetUiFade` was the one hole.
- Should the client stop counting as racing once the game is torn down? Every leave the session knows of (Quit,
  the host's end, a free ride's end, the results) ends the session first (`PcNetClientQuit`: mode off). The game's
  own Quit in a re-simulated frame was the one way to the front end that skipped it, and it is gone now. Making
  `PcNetClientRacing` also need `SSXApp->Game` would be extra hardening, not needed for 0.8.2.

**The test knob.** `SSX3_PAUSE_KEYS` (with `SSX3_PAUSE_AT=T`; pc/net/pause.cpp) presses keys in the pause menu, 45
ticks apart, starting 120 ticks after the START (a press 60 ticks after it was lost while the menu opened): `U D L
R` the d-pad, `X` Cross and `O` Circle (held 8 samples). `B` asks for a rollback to the tick before the previous
key's press, 3 ticks after it. `DDXUXB` is the host's End match, the dialog's Yes (it preselects No), then a
re-simulation of the Yes. The client must be the descriptor's host (`host 0`). The runs below had no ride script,
so the rider stood still.

**Tests** (Linux -O2, the server and ONE client, the other human slot the server's bot, plain UDP, lat 40 / jit 10;
the client pauses at race tick 1200 and runs `DDXUXB`; "before" = fork main + the knob, "after" = + the fix):

| Run | Before | After |
| --- | --- | --- |
| Free Ride, the backcountry (location 14) | the Yes re-simulated, the game's Quit in it, crash at 0x48 (the user's stack) | the Yes re-simulated twice and handled, the match ends at the server's tick, back to the menus, both exit 0 |
| Free Ride, Track Packs' Tricky course TRK_PIPE (location 22, the user's) | the same crash; 2 `SYNC TEST FAILED` lines (the re-simulated frames' ticks), as in the play-test log | the same as the backcountry: handled, the end, the menus, exit 0 |
| Race, Snow Jam (location 0, 4 AI) | the same crash | the same: handled, the end, the menus |
| Slopestyle Jam, 2 heats (location 6; ended in heat 1) | the same crash | the same: handled, the end, the menus |
| Static and build gates (the fix's final builds: win32 target -O2 and -O0, server) | | all link; fmt 0 SHORT; override 0 findings (209 hooks); pun 91 283 55 0 1 and abi `0 0 0 0 0 0 540 50` (main's); trap 0; ODR 0 outside the baseline; determinism audit OK (linux, win32); elf_check byte-identical |
| classic_check -O2 and -O0, net_selftest (the fix's final builds) | | classic identical (3,000 race ticks, both); net_selftest PASSED (0 failed checks) |

## 13. Jam: each rider's own pickups on SSX 3's courses (round JP, 2026-12-08)

The user's 0.2.2 test: in a Jam, a pickup one rider took vanished for every rider. OM1b (11.1) had made the imported
courses' pickups per rider and said SSX 3's own courses had none to instance. They have.

### 13.1 SSX 3's trick-course pickups (recon; the 9 courses' world scripts, the game's code)

- **What they are:** world-script icons. An icon's focus script (`IsIconEnabled`: type 0 multiplier, 2 points, and
  the custom-rules bits) makes the instance a move node (`MakeObject`) with a UV scroll, a halo and a magnet
  (`AddMagnet`: radius 400, speed 10). The career's collectibles are the same with radius 200 and a type-5 halo.
- **The game's rule (one world):** `cMagnetModifier::runCollide` gives the magnet to the first human that touches it
  (its box: about 512 cm from the rider), `update` flies the icon to that rider (12-19 ticks) and, within 50 units,
  the rider's next collision with it runs the collide script: `AIEvent` 3 (a multiplier: `flagEventTrickMultiplier`,
  only in the air or on a rail) or 6 (points: `flagEventAddPoints`), the halo removed, a burst, and `MakeDebounce`
  (restore after 1 s: hidden, no collision). It comes back only when it has left every human's focus box. A
  collectible's script calls `Collect` (the career pool's bit, the chime, the cash: `cWScriptMan::collect`) and
  `MakeDead`. Everyone else touching it meanwhile is refused (the magnet is taken).
- **Where:** only Slopestyle has multipliers. Per course (icons; collectibles):

| Course | Multipliers x2 / x3 / x5 / x10 | Points (+2000 .. +10000) | Collectibles |
|---|---|---|---|
| Slopestyle 5 (ASS1) | 20 / 10 / 5 / 3 | 2 / 2 / 2 / 1 | 30 |
| Slopestyle 6 (DSS2) | 20 / 10 / 5 / 3 | 5 / 3 / 2 / 1 | 30 |
| Slopestyle 7 (ESS3) | 20 / 10 / 6 / 4 | 5 / 3 / 2 / 1 | 30 |
| Big Air 8 (ABA1) | - | 6 | 2 |
| Big Air 9 (CBA2) | - | 9 | 4 |
| Big Air 10 (EBA3) | - | 6 | 5 |
| Super Pipe 11 (BHP1) | - | 14 | 4 |
| Super Pipe 12 (CHP2) | - | 14 | 5 |
| Super Pipe 13 (EHP3) | - | 33 | 8 |

- **The proof (before JP):** a 3-rider Super Pipe Jam: rider 1 caught icon 0xb50f, riders 0 and 2 touched it a tick
  later and were refused; icon 0x1eb0f, taken by rider 1, was hidden when riders 0 and 2 passed 3 cm from it. The same
  on Big Air and Slopestyle.

### 13.2 What was built (pc/net/jampickups.{h,cpp}; src only as six host-only hooks; no protocol change)

Only in a Jam (`PcNetFormatJamPickups`: the format's page, null otherwise); Showoff, races, Free Ride, offline and
classic keep the game's shared pickups.
- **Touch** (`jam_pickup_touch` in `cMagnetModifier::runCollide`): the shared magnet never takes a rider, so the
  shared icon is never flown, taken or hidden. A human touching an icon it has neither taken in the heat nor in
  flight starts its own flight from the icon's place.
- **Flight** (`PcNetJamPickupsTick`, tick_end; re-simulated ticks too): `cMagnetModifier::update`'s step per rider;
  within 50 units the rider takes it.
- **Take:** the slot's taken bit, then the icon's own collide script runs as the game's does (the manager's `Being`
  and `Inst` set to that rider and icon) in a take mode: `wscript_callc` (luno's C call) answers `AIEvent`
  (`cRider::flagEventWorld` on the taker: the same points and multipliers) and `Collect` (the collectible's cash and
  add-collectible event: the same pay), lets the queries run (`CurrentInstance`, `IsIconEnabled`) and drops the rest
  (`MakeDebounce`, `RemoveModifier`, `AddParticle`, `MakeDead`, `MakeMeshAnim`): the shared object is unchanged.
  The collectible's career bit (`cCollectPool::collect`) is not set: a restart's `CollectInst` reads it and would
  leave it dead for everyone in the next heat; an online race keeps no career record anyway (13.3).
- **Collisions** (`jam_object_hits` in `cRider::objectIntersect`): a rider's own taken or in-flight icons leave its
  hits, as the game's hidden icon is not hit, so its one collision of the tick goes to whatever else it touches.
- **State** (the rollback set: the format's page, still one 4096-byte page): per icon (its resource id) the slots that
  took it (128 icons), and up to 24 flights. Cleared at the load and at each heat's restart.
- **Drawing** (presentation only; `jam_pickup_hidden`, `jam_pickup_flight`, `jam_pickup_xf` in `cMoveNode::render`):
  the shown rider's (the local rider, or the watched one while spectating) taken icons are not drawn; one in flight
  to it is drawn at its flight's place without its halo. **Sounds:** the game plays a local human's icon sound; a
  watched rider's take plays it here; the collectible's chime (the game's: for any taker) only for the shown rider.

### 13.3 Collectibles online (main's question)

Before JP, the first human to touch a collectible took it for everyone: the career pool's bit and count
(`cBEMissionInterface::setBit`), the cash (`cRiderMetrix::evAddCash` -> `cBERewardInterface::awardUserCash` ->
`cBEEconInterface::addMoney`: the profile's `mMoney`, for profile slots 0-1), maybe a trophy or unlock
(`awardUserCollectible`), the chime for all. **Career cash and the save are not touched online:** every one of these
writes `cBELibrary_profileLib`, which a descriptor race pins to the boot's copy and puts back at the leave
(pc/net/race.cpp `UnpinProfiles`, round N6 / H3), and a Jam run to its end wrote nothing to the memory-card folder.
The cached targets `gNextEarningsLimit` / `gNextCollectiblesLimit` move, but `clearUserAwards` recomputes them at
the next race's start. Since JP the cash and its pop-up are each taker's; the career bit is not set (13.2).

### 13.4 Tests (Linux -O2 unless said; offline runs are lockstep descriptor races)

- **The proof passes:** the 3-rider Super Pipe Jam (all three on the server's bot): icon 0x1eb0f taken by P2 at AI
  tick 2896 and by P1 and P3 at 2946 (before: P2 only); Big Air (location 8): icon 0x2bd05 by P2 at 1127, by P1 and P3
  at 1152 (before: refused). Each take hands its +2000 to its own rider (cRider::flagEventWorld). The rebased
  build (fork ecd3c147) gives the same takes at the same ticks.
- **Six riders on each kind of course** (one heat): Slopestyle 5 (ride files with jumps): 10 takes, the x2 icon
  0x5ee0b by all six (P5's x2 in the air at 785 raised its trick's multiplier); Super Pipe 11 (the bot): 9 takes, two
  icons by every rider; Big Air 8: 6 takes, one icon by all six. Places by score as before.
- **All nine courses** (6 riders; ride files on slots 0-2 and the bot on 3-5, and the bot on all six): takes on
  locations 5, 6, 7, 8, 9, 11 and 13 (53 in all); none on 10 and 12, where neither the ride files nor the bot pass
  an icon. **The one-collision-per-tick question:** a rider's own taken or in-flight icon was in its hits on 1,865
  ticks over these runs, and on none of them did the rider touch anything else (the hits filter, 13.2, keeps the
  rider's collision for whatever else it touches all the same).
- **The sync test** (SSX3_SYNCTEST=8, a wrong guess every 2nd tick): the 6-rider Slopestyle, 0 failures over 12,806
  rollbacks; the same 10 takes, the same places and scores, the per-tick hashes identical to the plain run's (rand.bx
  aside).
- **Heats:** a 2-heat Big Air Jam: every rider takes the icon again in heat 2.
- **Unchanged per tick** against the base (fork 97a7eed7, the same runs): a race of 2 + 4 AI (17,586 ticks), a
  Showoff Slopestyle (12,145), a format-less Slopestyle of 2 (12,042) and a format-less Super Pipe of 3: identical
  (rand.bx aside), the same results lines; no Jam take outside a Jam.
- **Spectating** (frame crops in review/jp/, the software back end): in a 3-rider Super Pipe Jam the local P1's view
  keeps icon 0xb50f at race ticks 1720-1741, while the view of the watched P2 shows it with its halo, then in flight to
  P2 without the halo (1729), then gone with P2's +2000 (1741).
- **Windows = Linux:** a 3-rider Super Pipe Jam on the server's bot, the win32 exe (under Windows) and the Linux one:
  the per-tick hashes identical over 5,350 ticks (rand.bx aside), the same 4 takes.
- **Loopback** (a race server and one client on this PC, 2 heats of Super Pipe: the client's P1 from a pad file, P2
  never connects and rides the server's bot): 249 hashes checked, 0 bad; the same 3 takes on the server and the
  client (P1's icons again in heat 2). Two and three clients over the hub: left to the full check and the playtest
  (PLAYTEST.md (private notes) section 46).
- **Gates:** classic identical at -O2 and -O0 (3,000 race ticks, up to 6 riders); the determinism audit OK (Linux,
  win32); elf_check: the plain build's checksum OK and the hybrid build byte-identical; trap 0, odr 4 (the baseline),
  layout OK; fmt_check 0 SHORT, override_check 0 findings (158 hooks), pun_check and offset_check at their baselines;
  the host builds (Linux -O2 / -O0, win32) link.

### 13.5 Limits and open points

- **The results' replay** does not replay the takes (none is logged during it; main's call: fine for now).
- **No burst** at a Jam take (the collide script's `AddParticle` is the shared world's; a per-rider presentation
  burst would be a host-memory emitter as imported tracks have). Round PM (fork issue #39) adds it: section 19.3.
- **Once per heat:** each rider takes an icon once per heat (the game brings one back only after it leaves every
  human's focus box, which on these one-way courses does not happen within a run).
- **A flight is drawn** only while the icon's home passes the visibility test (the flight is short: 12-19 ticks from
  about 5 m).
- **Bots** on dropped riders take icons too (their scores are frozen: main's call).
- **A mispredicted take** (a rollback undoes it) may have played its sound, as any sound of a mispredicted tick.
- **The collectibles** were not touched in any test run (they sit off the riders' lines); their take runs through
  the same code as the icons' (13.2).

## 14. Free Ride online: the 0.2.3 test's six issues (round FR, 2026-12-08; fork issues #7, #12-#16)

The user's test of release 0.2.3: a 3-player Free Ride in a hub lobby. A rider was sent to the lobby a few seconds
after a section change (#7, P1); the peak's introduction played at the start (#12); the career's collectibles were in
the world (#13, D8); the race's place showed top left (#14); the points were missing top right (#15); the music stayed
in its intro (#16). All six fixed; host-only (pc/, one PC_HOOK line in src); no protocol change; races, the trick
events, single-player Free Ride and classic unchanged (14.7).

### 14.1 The desync after a section change (#7): the cause

- **The signature (the play-test logs):** one client's own rider, and only it (its position, matrix, velocity, motion,
  ground and path groups; the others' relative groups), differed from the server's a few ticks after that rider's
  own section commit; "no snapshot to resynchronise from", so the race was reloaded, and a hub's Free Ride leaves for
  the lobby then.
- **How a commit runs (12.1):** decided at tick D, committed after C = D + 32 in race_hold, which runs after the net
  layer's frame. `PcRollbackFence` ends the ring there; the ring restarts after the sections settle. The client's
  lock (`PcNetFreeRideLockFrom`) makes it begin confirmed ticks only through C, the settle and 8 ticks after.
- **The gap [M]:** in the frame that runs C itself (the lock's `ahead` 0: the commit comes in that frame's
  race_hold), the lock returned the current tick, so the tick after C was begun on predicted inputs, outside any
  ring (the fence had ended it). A client held at C sends its own input for C + 1 late; the server, missing it, uses
  the newest earlier one (kNetSlotLate). The correction of C + 1 then found no ring: `PcRollbackRequest` answers
  `kPcRollbackInactive`, and netgame ignored that silently. So the client kept its own rider on its true input while
  the server rode it on the carried one, and the next hash check failed. A new ring drops its snapshots (Activate:
  another split's lean points), and the first hash-confirmed one comes 5 s later (`snapEvery`), hence the reload.
- **The repro [M]:** Linux loopback, the base build, the hub's backcountry, client slot 4 steering at random each
  tick (key 20) across its commit (a steady or period-2 steer hides it: the carried input is then the same as the
  true one): DESYNC at race tick 14310, only slot 4's groups, "no snapshot to resynchronise from".

### 14.2 The fix and the recovery (#7)

- **The cause (pc/net/freeride.cpp):** `PcNetFreeRideLockFrom` returns the tick after the current one when `ahead`
  is 0, so the tick after C also runs on confirmed inputs: it waits for the server's inputs, as the settle's ticks
  do. The cost: one more held tick per commit.
- **The recovery (pc/net/rollback.cpp, HD's heat-start pattern):** an online client's ring restarted after a fence
  keeps its first point as a snapshot (`FenceSnap`: `PcRollbackSnapKeepWhy`, "a free ride's ring after a section
  commit: its first point"). Its ticks ran on confirmed inputs (the lock), so it is the server's state; a desync
  before the next hash-confirmed snapshot resynchronises from it in place instead of reloading. A correction that
  reaches an inactive ring while a fence settles is now logged (`[rollback] online: a correction to AI tick N while a
  free ride's section commit settles`, the first 8).
- **Tests [M]** (Linux -O2 loopback, 6 humans, slot 4's random steer as 14.1, latency 40 ms, jitter 10): 0 bad of
  499 hashes through three commits; the restarted rings' snapshots kept at race ticks 2882, 14295 and 14812; the
  client's corrected timeline the same as the server's (`compare_runs.py --corrected --ignore rand.bx`) up to its last
  confirmed tick. The base build on the same run: DESYNC at 14310, "no snapshot to resynchronise from". With a forced
  desync (`SSX3_NET_DESYNC=14320`): found at 14340, resynchronised from the snapshot of race tick 14295 in place,
  RECONNECTED after 123 ms, no second desync.

### 14.3 The start (#12)

- A Free Ride's opening is the location's start (`kGFSM_TrackStart`: the peak's flyover, about 920 pre-race ticks),
  then EventStart's few ticks; the Cross skip of a race's intro (pc/net/prerace.cpp) only covered EventStart.
- **Now:** an online Free Ride skips it from the first pre-race tick, with no fade to black: the pre-race runs unseen
  at 32 times real time (every tick still runs: the server and the hashes see the same ticks). The hub's loading
  screen stays whole while those frames are discarded (pc/hub/hubload.cpp: the crossfade's hold starts again at each
  frame of the fast-forward, `PcPreRaceFastForward`; a rollback's re-simulated frame, discarded too, leaves it
  alone) and the skip's black is not drawn under it (`PcHubLoadCovering`): the loading screen dissolves into the
  start, WAITING FOR PLAYERS or the riders.
- **Measured [M]** (loopback, the rendering client in slot 2): the pre-race skipped at its first tick and
  run unseen in about 0.5 s; the barrier's wait 0.5-0.7 s (the base's 0.5 s); the loading screen whole until the
  barrier, then its dissolve into the riders; no flyover frame (review/fr/03 the base; 04 offline; 06-08 online).
  With the software renderer (tests only) the client then began about 11 ticks behind the server and caught up within
  24 ticks (the base: none), as the world's first frames and the dissolve now come at the start; with null graphics,
  no catch-up. To watch on D3D11 (PLAYTEST.md (private notes) section 48).

### 14.4 The collectibles (#13, D8)

- `cCollectPool_collectInst` (src/wscript/wscriptman.cpp) adds a section's collectibles to the pool and takes out of
  the world, on game path 0 (World Circuit), only those the career has collected, and all of them on any other path.
  A new hook, `freeroam_collect_inst` (one PC_HOOK line there), takes the other branch in an online Free Ride, client
  and server alike: every collectible out, on every section a commit loads too.
- [M] "44 collectibles out of the world" at the session's start, 5 and 30 at two commits; none in the frames.

### 14.5 The HUD (#14, #15)

- `freeroam_hud` (pc/net/freeride.cpp) also clears the place widget (0x1) and sets the points (0x2: hudfx 0x2B, as
  single-player Free Ride shows them). [M] frames: no place, the points top right (0, then 430 after a few grabs);
  slot 4 offline and slot 2 online render it with no fault (OF1 saw a crash in the standalone points row on slots
  2-5; this is event 12's row). Review frames: review/fr/01, 02, 05.

### 14.6 The music (#16)

- `freeride_start` (pc/tracks/freeride.cpp) started a standalone Free Ride's song; an online one stayed in the
  intro's state (36). It now runs for an online Free Ride too ([M] "the run starts: music state 0 (song playing)";
  the song's pick draws from the sound's random stream, outside the hashed state).

### 14.7 Gates [M]

- Builds: Linux -O2 and -O0, win32, server, at fork 55051450 (round VF) + the round's six commits.
- freeride_check (hub / own / six: the sync test with wrong predictions across commits): PASS on -O2 and -O0.
- heat_start_check: PASS (a heat's fence comes after its ring has already ended at the game flow's change, so no
  free-ride snapshot is kept there: HD's heat-start snapshot as before). nettest: PASSED. classic -O2 / -O0:
  identical, 3,000 race ticks.
- A race (Snow Jam, 2 humans + 4 AI) and a 2-heat Super Pipe Jam, each a Linux loopback whose client rides a
  neutral pad (the server's bot the other human from a script): the server's per-tick hashes the same as the base's
  (rand.bx, the presentation's stream, left out): 2,820 and 5,003 ticks, the Jam's through its next heat.
- Single-player Free Ride (Track Packs, the career's): not run; unchanged by construction: every change is gated on
  `PcNetFreeRideOn` (a descriptor Free Ride) and `freeride_start`'s standalone path is the code it was.
- Determinism audit (Linux -O2 and -O0, win32): 0 findings; trap_check 0; odr_check 0 outside the baselines;
  override_check 0 findings (26 overrides, 159 hooks); fmt_check 0 short; pun_check at the baseline; layout_check
  and cc_check pass. elf_check: the asm-only build passes its checksum, the hybrid build is byte-identical to retail.

### 14.8 Limits

- A desync whose cause came before a ring's restart (outside the fixed gap) resynchronises to the same point and
  fails again: then the race is reloaded, as before.
- The tick after a commit is held one round trip longer on the client (its own input reaches the server late a
  tick more often: the server's carried input is used, then corrected).
- If the session fails during the start's fast-forward (the net layer lifts the frame discard), the skip's black
  shows until the barrier; seen only when a test's server ended before a very slow client started.
- A heat's fence (`PcRollbackFence` at a match's next heat) would also keep its restarted ring's first point if it
  came while a ring is active; in the heats measured the ring had already ended (the game flow's change) and HD's
  heat-start snapshot covers that point anyway.

## 15. The game's own results online: every rider listed, no records screen (round RS, 2026-12-08)

The user's alpha test (0.2.3): (fork issue #10) a 3-rider trick event's in-game results (Multi Play Results, before
the player leaves the server) listed 2 riders, so third place's bronze medal stood by an empty row; (#11) after a
trick event the records screen (Top 5 Record Scores) offered the local player another rider's record to save.

### 15.1 Recon (the game's code)

- **The rows:** `cOVState_FINAL_STANDINGS::onGainTransition` (overlay 11) fills `count` of its six rows (`rider%d`,
  `timePoints%d`): a race every rider allocated, a two-player trick event (`players == 2`) 2. The six rows are the
  race's, and the panel the game raises in two-player games (`screenData`, y = 200) holds all six (checked by eye).
  The medals were already the top three's in a Jam (OM1b, section 11), set by place, so a third's bronze had no row.
  A format-less trick event of 3-6 riders (L1) had N7's medals: the best human's gold only. The game writes "DNF"
  only for its two players' rows (`pl0`, `pl1`).
- **The records screen:** at an event's end `cOVStateManager_gotoOverlay` (`kGFSM_PostEvent`) goes to
  `kOVSTATE_TOPTIMES` (15) when the score interface's `processEventRiderStats` put slot 0's or slot 1's result into
  the course's top-5 table (`mNewTrackHighScoreIndex[0|1] >= 0`; `cBELibrary_highScores`: 26 tables of 5 entries, the
  options save's), unless `bIsNetworkGame`: the 2003 network game went straight to the results. Online, slots 0 and
  1 are whoever rides them, so a remote rider's score was offered as "Congratulations, you've got a top score!" with
  Save Records, and the table kept it after the race (the next options save would have written it). Online races ride
  maxed stats and the lobby's rules, so their scores do not compare with the player's own records anyway.
- **The career save after an online race:** `UnpinProfiles` (pc/net/race.cpp) puts back the profiles, the stats and
  the rules. The six player records the descriptor writes (`cBELibrary_playerDB`: the career save's rider name, the
  options save's vibration and control map; `cBENewPlayerInterface_tempPlayers`, the front end's copy) were not put
  back: a career save after an online race took the hub name as the rider's. The 2003 network game kept them
  (`cBENetworkInterface::backupCharProfile` / `restoreCharProfile`). The finish overlay's "new_record" label is hidden
  online with its panel (frames: nothing shows).

### 15.2 What was built (host-only; online only, offline and classic unchanged)

- **#10, every rider:** the hook `net_results_rows` (pc/net/match.cpp) asks `PcNetFormatResultsRows`
  (pc/net/format.cpp): in a Jam or a format-less trick event of 3-6 riders the screen lists every rider (the event's
  riders, up to 6); any did-not-finish rider's row reads DNF (`MarkDnfRows`; a match's total over its heats keeps its
  sum). A format-less trick event of 3-6 riders now gets Jam's medals (the top three) and outcome line (`NAME wins`,
  `A tie for first`). Showoff (2 rows) and races are unchanged.
- **#11, no records screen:** a new hook `net_results_records` beside the game's `bIsNetworkGame` test in
  `cOVStateManager_gotoOverlay`: a descriptor race goes straight to its results, as the 2003 network game did. The
  top-5 tables are kept with the profiles at the race's first load and put back at the race's end (`UnpinProfiles`)
  and again at the leave (the results' replay); the six player records are kept at the first `Submit` and put back
  at the leave or an abort. An online race leaves the options save and the career save as they were.
- **Why skip, not filter:** a filtered screen (the local rider's own record only) would still save a score ridden on
  the online rules and maxed stats into the player's offline tables; the 2003 network game had no records screen; the
  online records belong to the hub (global leaderboards, fork issue #20, from the servers' results).
- **Logs:** `[jam] results: N rows, every rider (...)`, `results: medals ...; N DNF rows`, `[race] results: no records
  screen (online: the 2003 network game's way)`, `the records: N entries of the top-5 tables the race took put back`,
  `the player records put back (the leave): ...`. **Test knob:** `SSX3_RACE_RECORDS_TEST=1` empties the race's top-5
  table at the load, so the event's end takes a record (the records screen's case).
- **hub_check:** a trick event of 3 or more riders must log the rows line with its riders; any run fails on the
  records screen ("the results: overlay 15 on top").

### 15.3 Tests

- **Offline lockstep runs** (Linux -O2, the software back end's frames; base fork 2f8bb4be): a 3-rider Big Air Jam
  lists 3 rows (base 2, the bronze by no row), its DNF rider reads DNF; a 6-rider Jam 6 rows inside the panel; a
  format-less 3-rider Big Air 3 rows, the top three's medals and "Cyd wins" (base: 2 rows, one gold). A Showoff's
  in-game frames are pixel-identical to the base's. Crops: review/rs/.
- **The records screen:** with the test knob the base shows Top 5 Record Scores (the remote Bea's 4443 offered to
  the local Alex); RS goes straight to the results, puts the 5 entries back and the player records at the leave.
- **No simulation change:** the per-tick state hashes of six runs (3 and 6 riders, DNF, Showoff, format-less, the
  records knob) identical to the base's over each race (rand.bx included).
- **The hub** (hub_check, the win32 exe, the D3D11 back end): a 3-rider Big Air Jam (2 HTTP-only riders on AUTO)
  with the test knob: no records screen, 3 rows with the three medals, the tables and the player records put back,
  PASS; a 6-rider Big Air Jam (5 on AUTO): 6 rows inside the panel, PASS (review/rs/rs10_05, rs10_06). The sync
  test (8 ticks, wrong guesses) over a 3-rider Jam to its results with the knob: 3,592 rollbacks, 0 failures.
- **Gates** (rebased on fork add04b13): classic identical at -O2 and -O0 (3,000 race ticks); net_selftest PASSED;
  elf_check: the plain build's checksum OK, the hybrid build byte-identical; override_check 0 findings (161 hooks);
  trap 0, odr at its baselines, determinism audit OK (Linux, win32), fmt_check 0 SHORT, cc_check 0 fatal, pun_check
  and offset_check as fork main; the host builds (Linux -O2 / -O0, win32, server) link.

### 15.4 Open points

- **A tie** (OM1b's rule, unchanged): riders on the same score get the medals of their places (a three-way tie at 0:
  gold, silver, bronze) under "A tie for first". Shared medals for a tie would be a rule change (main's call).
- **Records online** are the hub's to keep (fork issue #20); the game keeps none.

## 16. More events: the backcountry's Race and trick event online, the peak runs planned (round EV, 2026-12-08)

The issue (P3): the backcountry's races and trick events (Happiness, Ruthless, The Throne: locations 14-16) and the
peak runs (Peak 1 / 2 / 3 races, the All Peaks race, their Jam variants) could not be started online. The user's
rule for the round: build what fits on the existing online handlers and streaming with small, clean changes; plan the
rest.

### 16.1 Survey: what the 2003 game has (the ELF's tables; the decomp)

The peak tables (`kPeakRaceLocations` 0x4781D0, `kPeakFreestyleLocations` 0x4786E0, `kPeakFreerideLocations`
0x478D38), `cBELibrary_peakDB` (0x440D18) and `gameEventDB` (0x43E978), read from the ELF; `disSE` is the entry's
"not in Single Event" flag (career only).

| Variant | Game path(s) | Mode / event | Handler (`cGameModeMan_aHandler`) | Location, path file | Online before EV |
|---|---|---|---|---|---|
| Backcountry race (rival race: Happiness, Ruthless, Throne) | career, Single Event, Multi Play (path 2: 2 humans) | 5 / 4 (Rival Time) | 5 `cGMRivalTimeHandler` | 14 / 15 / 16, `abc1path` / `dbc2path` / `ebc3path` | no (HL2's check: Free Ride only at 14-16) |
| Backcountry jam (Happiness Jam, Ruthless Jam, Throne Jam) | career, Single Event, Multi Play | 6 / 5 (Rival Points) | 6 `cGMRivalPointHandler` | 14 / 15 / 16, the same paths | no |
| Peak 1 / Peak 2 race (time challenge) | career only | 5 / 6, 5 / 7 | 4 `cGMTimeHandler` | 14 / 15, `peak1racepath` / `peak2racepath`: the peak from its top to its bottom, through its stations and courses | no |
| All Peaks race (Peak 3's time challenge) | career only | 5 / 8 | 4 `cGMTimeHandler` | 16, `peak3racepath`: the whole mountain, 5 splits | no |
| Peak 1 / Peak 2 Jam (points challenge) | career only | 6 / 9, 6 / 10 | 7 `cGMPointHandler` | 14 / 15, `peak1fspath` / `peak2fspath` | no |
| All Peaks Jam | career only | 6 / 11 | 7 `cGMPointHandler` | 16, `peak3fspath` | no |

- **The backcountry's two events** are a 1v1 against the peak's rival in the career and Single Event, and two humans
  in Multi Play (path 2). Rival Points (FREESTYLE.md 7.3): a 300 s clock (`getTimeLimit(1)`, simDB rows 14-16), no
  checkpoints, each finisher's points; at the end `sortScores(2)` ranks riders 0 and 1 only (O1's L1). The course is
  one location: no section streaming happens during a backcountry run (measured: a 6-rider path-2 run at 14 loads no
  section after the start).
- **The start:** the backcountry has two type-1 start points (args 0 and 1: the 1v1's two spots). The game puts
  riders 2-5 on the list's first entry: all on one spot (measured with 6 humans; in a race they knock each other down
  at the gate).
- **The online Race's handler** (`cGMMPRaceHandler`, mode 0 / event 0) on a backcountry location rides the
  backcountry's own track path to its finish, AI included (measured: 2 humans and 4 AI at 14 and 6 humans at 16, to
  the standings). So a backcountry Race needs no new handler.
- **The peak runs** are the career's (path 0) time and points challenges (`cBELibrary_peakDB`, 18 rows: tiers 1-3;
  tier 1's goals 800 / 1,140 / 1,800 for the races and 1,300 / 3,500 / 10,000 for the Jams, the Jams' time limits 720
  / 720 / 2,100; the units not checked). Their path files run across a whole peak (the All Peaks run: the mountain):
  the world streams the locations the run crosses (path 0's section manager, one rider's). Their handlers are one
  player's: a goal, a medal, the career's prize; no ranking of riders.

### 16.2 What was built (fork, round EV)

- **Backcountry Race** (the lobby's Race event, three more tiles: Happiness, Ruthless, The Throne): the online Race
  (path 2, mode 0, event 0, `cGMMPRaceHandler`) at 14-16, 2-6 humans and AI, heats, contact. `PcNetCourseCheck`
  takes a Race at 14-16 (`CourseRuns`). Riders 2-5 start on the gate's line beside the game's two spots
  (`PcNetGateSpawn` in hook freeroam_spawn): rider k beside spot k & 1, outward, 250 cm per pair, the spot's height
  and paths (the course's data only: the same on every machine).
- **Backcountry** (a new lobby event: its chip, three tiles; the loading screen reads "Backcountry Jam" or
  "Backcountry Showoff", as "Slopestyle Jam" does: the event named "Backcountry Jam" read "Backcountry Jam Jam" there
  and cut the tile's "Now"): the game's Rival Points event (path 2, mode 6, event 5, `cGMRivalPointHandler`) at 14-16
  with the trick formats: **Jam** (2-6, ghosted, the gate as Jam's: riders split over the two spots), **Showoff**
  (1v1), and 3-6 riders without a format (contact, the gate spread). Hook **net_event_finish** (one host-only line
  after the handler's `raceFinish` in `cGameModeMan::raceFinish`): a rider on AUTO finishes with its frozen score, and
  once the event is over every rider is ranked (`RankAll`: L1 fixed for this handler) or the 1v1 decided (`Decide`),
  with the winner's celebration. Heats: the format's (the handler's 300 s clock each heat). `match.cpp` counts mode 6
  as a trick event (points, the best heat or the total).
- **The hub:** `PcHubEventKind` 5 (`kPcHubEventBackcountryJam`, "Backcountry", key `bcjam`); a backcountry track's
  `mode` names its event (0 Race, 1 Backcountry, else Free Ride: old lobbies stay Free Ride). The stub:
  `EVENT_CODES["bcjam"] = (6, 5)`, the Race's locations include 14-16, `course_events`, `track_problem` (the track's
  mode must name the event), `descriptor_problem`, presets `bcrace`, `bcjam`, `bcjam-showoff`; a Race keeps its AI
  fill. *(Round HUI, fork issue #83: the backcountry's Race starts with its AI riders off, the host can turn them on:
  online/HUB.md 49.1.)* Quick Match unchanged (the backcountry is private lobbies only). `SSX3_HUB_TEST` rules take
  `event=race|bcjam|freeride` after `loc`.
- **Commits** (fork, local, on RJ's d7255329): dff4e911 the game side, b96b2a54 the lobby and the hub.

### 16.3 Tests

Linux -O2 unless said; offline runs are lockstep descriptor races (path 2, the scripted ride of earlier rounds).

| Run | Result |
|---|---|
| Race at 14, 2 humans + 4 AI; Race at 16, 6 humans | to the standings; riders 2-5 on the gate's line (250 / 500 cm beside each spot) |
| Backcountry Jam, no format, 6 humans (contact) | every rider ranked by score (before EV: riders 0 and 1 only, a 1,230 at sixth) |
| Backcountry Jam, Jam, 6 humans at 15; 3 humans at 14 over 2 heats (total) | each rider's 300 s clock, places by score, DNF on the clock; heat 2 from its own start; the match's totals |
| Showoff at 16 | the 1v1's result; with P2 on AUTO from tick 3,000: its frozen score (2,010 of the bot's points discarded) |
| Jam, 6 humans, two AUTO spells (one rider back after 4,000 ticks) | the frozen scores; places as the format's |
| Sync test (K 8, 2 wrong): Race at 15 (2 + 4 AI), Jam (3), Showoff, no format (4), whole events | 0 failures (20,667 / 14,893 / 18,027 / 18,026 rollbacks) |
| heat_start_check (Linux loopback, lat 130 jit 30, slot 1 on the server's bot, forced rollbacks): Race at 15 with 4 AI, 2 heats | PASS: 1,233 hashes, 0 bad, heat 2 kept as a snapshot |
| heat_start_check: Jam at 14 and Showoff at 16, 2 heats, before the ring fix | FAIL: a desync at the start (below) |
| heat_start_check: Jam at 14 and Showoff at 16 after the ring fix | PASS: 942 and 936 hashes, 0 bad; the request for AI tick 0 served from the ring's first point (AI tick 1, the pre-race); heat 2 kept as a snapshot |
| Path 1 (the Single Event's rival Jam at 14 by descriptor: 1 human + 1 AI) | to its end; EV's code inert (every part needs path 2 or a format); the scores the game's (rider 0's 0 beside the rival's 91,198: not compared with a build before EV) |
| hub_check (win32; a lobby of you and an HTTP rider on AUTO, `--bots 1`: 2 game processes) | PASS: Backcountry Jam at 15 and Showoff at 16 (the descriptor's mode 6 / event 5 and the rules on both machines; no local row, the outcome line, medals); Race at 14 (6 riders, AI fill, the local row marked); Slopestyle Jam at 5 unchanged |
| Rebased on RJ (fork d7255329) | Linux -O2, win32 and server full builds link; override_check 0 findings (163 hooks); fmt_check 0 SHORT; stub `--self-test` OK; the Backcountry Jam's sync test 0 failures (14,893 rollbacks, the ring from AI tick 1); heat_start_check on the Jam PASS (942 hashes, 0 bad; heat 2 from its snapshot) |
| Unchanged | classic_check identical at -O2 and -O0 (3,000 race ticks); elf_check (on b80a7d8d, before the rebase): asm-only and hybrid byte-identical; net_selftest PASSED; stub `--self-test` OK (8 new checks); override / fmt / odr / trap / pun / cc / determinism audit clean; Linux -O2 / -O0, win32 and server build |

**Found and fixed: the start of an event with no countdown.** Game modes 4-6 skip the countdown
(`cGFGateState::gainFocus`): the AI goes from `AIS_PreRace` to `AIS_Race`, so the rollback ring (from
`AIS_Countdown`, pc/net/rollback.cpp `Eligible`) began at AI tick 2. A correction to the race's first tick (a slot on
AUTO from the start: heat_start_check's slot 1) was a rollback past the ring: a desync and a 1.2 s reconnect at every
such start. Now the backcountry Jam's pre-race ticks are race frames (`PcNetFormatNoCountdown`): the ring starts at AI
tick 1 and round HD's rule serves AI tick 0 from it. The riders go without a countdown, as in the 2003 game's
backcountry events.

**Known (not fixed): an AI rider in a backcountry Race may miss the finish.** In 2 of 3 runs with AI, one AI rider
stood at the bottom without a finish; when the humans' finish ends the race the game's `cRider_estimateFinishTick`
gives it a time from its distance left (21-25 s here: past the track path's end), and its place follows the
game's sort (4th of 6 here, ahead of two later human finishers). The same before EV (the stacked start), only seen on
the backcountry; a fix (an AI past the path's end counted as finished, or the path's finish checked) is a next step.
*Fixed in round AF (16.5):* such a rider is placed after every finisher (DNF); the miss itself was not reproduced.

### 16.4 The peak runs: the plan (not built)

Not built in EV: no part of them runs on today's online handlers and streaming with a small change. What each
needs, in the order to build it:

| Step | What | Size | Risk |
|---|---|---|---|
| P1 | **A peak run from a descriptor, offline.** Path 0 (the career's world: the peak runs' path files and start points are path 0's), mode 5 / events 6-8 (time) and mode 6 / events 9-11 (points), 2-6 humans, no AI (the handlers have none; an AI over a whole peak needs AI paths across locations: not planned). The free ride's descriptor machinery (`freeride 1`: the career world without the career) is the base. | M | medium: path 0's event start (the peak's intro, the career's prize and goal screens) must be cut down as Free Ride's was (FR's intro and HUD work) |
| P2 | **Many riders in the one-player handlers.** `cGMTimeHandler` (4) and `cGMPointHandler` (7) end the event on the player's finish or clock and grade it against the peak's goal (`cBELibrary_peakDB`). Online: each rider's own finish (time) or own clock (points: peakDB's time limit), the event over when every rider is done, every rider ranked (net_event_finish extended to handlers 4 and 7: `RankAll` by time or points), no goal, no medal by goal, no prize. Showoff / Jam as the backcountry Jam's (AUTO freeze, ghosts). | M | medium: the handlers' career side effects (prizes, peak goals, the hype) must stay off online |
| P3 | **Streaming during the event.** A peak run crosses its peak's stations and courses; the All Peaks runs cross the mountain. Free Ride's per-rider union streaming (pc/net/freeride.cpp; MEM1's 384-block pool; FR's section commit on confirmed inputs) is what a 6-rider run needs, today on in a free ride only. Turn it on for a peak-run descriptor; measure the union for 6 riders spread over Peak 3 / the whole mountain (MODES_ONLINE 12.2: six locations about 300 blocks, under 384). | M-L | **high**: section loads inside a timed, scored run with contact (a stall or a late load is a fall or a lost run); the All Peaks run's spread; desyncs on section changes (FR fixed free ride's; a race has more state to roll back) |
| P4 | **The start and the HUD.** 6 riders at the peak's start (a row, as Free Ride's), each rider's splits (5 for All Peaks) and clock on the HUD, the results (times or points). | S-M | low |
| P5 | **The hub:** events "Peak Race" (Peak 1, Peak 2, All Peaks: race rules, heats probably 1) and "Peak Jam" (Peak 1 Jam, Peak 2 Jam, All Peaks Jam: Jam / Showoff); stub codes (5 / 6-8, 6 / 9-11, path 0); hub_check, sync test, loopback over a whole run. | S | low |

Total: about 2-3 rounds (L), P3 the long pole; the order P1 -> P2 -> P3 (Peak 1 race first: 3 locations), then P4 /
P5; the All Peaks runs last (memory, and the run's length: the whole mountain). A smaller step that
helps before P3: the peak runs on Peak 1 only, measured offline with the union streaming on.

**Not possible as asked (as the 2003 game made them):** the peak runs against the peak's goal in a lobby (the goal
and prize are the career's: online ranks the riders instead), and AI riders in a peak run (the game has none there).

### 16.5 A rider who never crosses the finish line (round AF, 2026-12-08; fork issue #25)

**The defect.** An online Race ends when every human has crossed (`cAI_isRaceFinished`). `cGMMPRaceHandler::raceFinish`
then gives each rider still out the game's estimate (`cRider_estimateFinishTick`: the clock plus its distance left at
its pace) and sorts every time together. A rider past the line without the finish line's path event has a negative
distance left: its estimate falls before the clock, and it was placed ahead of humans who crossed after it (16.3's
known issue: an AI 4th of 6, ahead of two later humans).

**The rule (host-only, online Race only: handler 8; offline and classic unchanged).** pc/net/race.cpp
`PcRaceEventFinish`, from hook net_event_finish (`cGameModeMan::raceFinish`, after the handler's sort), once the race
is over:
- A rider who crossed keeps its time.
- A rider who never crossed keeps the game's estimate when it is after every crossing: the 2003 game's projection for a
  rider still racing, placed after the finishers by the game's own sort.
- Otherwise it does not finish: 360,000 ticks (the handler's), `bDidNotFinish`.

The places, and the rider in each place, are rebuilt by (did not finish, time, rider), a stable sort: the same on
every machine. The race-ending rider's celebration follows its new place. The tables are untouched when the game's
places already hold.

What reads it:
- The results screen of a Race without heats reads "DNF" on each such row; the game wrote it on its two humans'
  rows only.
- The standings line gains " (did not finish)": the hub stub, the return screen (DNF) and a match's heats (0 place
  points, match.cpp) already read it.

The game-mode tables are not in the state hash: hashes are unchanged (identical in the reproduction below).

A test fault reproduces the miss: `SSX3_RACE_MISS_TEST=R` (hook freeroam_finish) makes race rider R's finish event not
count. It changes the simulation, so set it on every machine.

**Why the AI missed: not reproduced, so not fixed at its cause.** Every AI crossed in over 80 runs without the fault:
- 60 lockstep races at 14-16 (1-3 humans, 9 seeds), EV's runs included;
- 18 with the stacked start, before EV's gate;
- the sync test at 14 and 15;
- hub_check at 14;
- heat_start_check at 15.

Ruled out:
- EV's gate spawn: no miss with the stacked start either, and EV saw the miss before the gate too.
- Rollback: no miss in the sync tests either.
- The extra track paths that start at the bottom (path 5 at 14 and 16, path 0 at 15): a rider moved onto one is
  back on the finish path at the next check, because the game takes the nearest.

The finish test is the 2003 game's own (`cRider::checkTrackPathEvents`: an event counts once, as `MinDistanceLeft`
passes it), so a miss would come from it or from the course's path data. The rule above covers any cause.

| Run (Linux -O2; lockstep descriptor races, 2 humans + 4 AI, the scripted ride) | Result |
|---|---|
| Reproduction, the fault on rider 5 at 14, rider 2 at 15, rider 5 at 16: before AF (90733f00 + the fault) | the AI's estimate 14,472 / 20,268 / 13,762 placed 5th, ahead of human 0's crossing (14,559 / 20,462 / 14,037), who is 6th; the game's results "5 Elise 04:01, 6 PLAYER 1 04:02" |
| The same with AF | the AI 6th, DNF (360,000, "(did not finish)"); human 0 5th; the game's results and the return screen read "6 Elise DNF"; state hashes identical to before AF (15,153 / 21,056 / 14,631 ticks) |
| Without the fault (the runs above) | the "at the finish" line: every rider crossed, no change |
| Sync test (K 8, 2 wrong): Race at 14 and 15; at 15 and 16 with the fault | 0 failures (14,764 / 20,667 / 20,667 / 14,242 rollbacks); with the fault, the DNF as above |
| heat_start_check (Linux loopback, lat 130 jit 30, slot 1 on the server's bot, forced rollbacks): Race at 15 with 4 AI, 2 heats | PASS: 1,135 hashes, 0 bad; every rider crossed in both heats |
| The same at 14, the fault on rider 5 (server and client) | PASS: 913 hashes, 0 bad; in both heats rider 5's estimate (13,594 / 12,820) fell before human 0's crossing (13,681 / 12,907): DNF on the server and the client alike; the match: 6th, 0 points, "(did not finish)" |
| Unchanged | classic_check identical at -O2 and -O0 (3,000 race ticks); elf_check: asm-only and hybrid byte-identical; net_selftest PASSED; override_check 0 findings (163 hooks); fmt_check 0 SHORT; Linux -O2 / -O0, server and win32 builds link |

### 16.6 The helicopter's song; a drop-in start (rounds HB, HB2, HB3, HB4 and HB5, 2026-12-15; fork issues #81, #82)

**The helicopter's song (fork issue #81).** On Happiness the online Race and the Backcountry Jam / Showoff kept the
helicopter's song, a 1.6 s loop, to the finish: no event music. Cause and fix: AUDIO.md "The helicopter's song on
the backcountry events". Only Happiness (14) plays it; Ruthless and The Throne were right. The fix ends the loop at
the helicopter's end and starts the event's song as at every other event (a Race: the playlist's, the gate's drop
takes it to its event phase; a Jam: the overlay's own start). Online: Linux loopback races at Happiness (2 humans,
the client the autopilot, lat 40 jit 10): the Race 541 hashes, 0 bad, the client's `'Danse'` 36 -> 0 at the gate;
the Jam 475 hashes, 0 bad, `'Avalanche'` in 0 at race tick 1. Offline Single Event / Multi Play from the menus never
play the helicopter (its track start queues it on the career's first visit only, `preloadInit`, and hook
`track_intro` acts in descriptor races only): unchanged.

**A drop-in start (fork issue #82, an experiment; off by default).** The user's idea: run the 3-2-1 over the
helicopter's drop, so the race starts as the cutscene ends and the riders drop in: no gate line-up, the riders in the
air in the neutral riding pose when the race starts, falling at GO! (the user's words after HB's video). Built behind
a switch (pc/net/dropin.cpp); HB made it, HB2 made it rollback-safe and one cut:

- **The switch:** the descriptor's `dropin 1` (`PcRaceDesc::dropIn`; written only when on, so every other descriptor
  is byte-for-byte as before; a build before HB refuses the key: a lobby that sets it needs HB clients). On the race
  server or an offline run, `SSX3_NET_DROPIN=1` adds it to the descriptor the machine reads (the server's goes to
  every client). The hub could later set it per lobby (a lobby option -> the key).
- **Where it applies:** a Race (mode 0) on Happiness, Ruthless or The Throne with the helicopter's opening, not a free
  ride, its first heat. Everything else (other courses, the Backcountry Jam / Showoff, the Marathon, later heats)
  ignores the key.
- **The barrier** (race.cpp, `PcNetDropInBarrier`): not PreEvent but the track start once the helicopter's last script
  (NIS list 1's last entry) has `kLead` (175) updates left. Every machine waits there (a skip's fast-forward ends
  there too), then the rest of the drop plays on the race's ticks, the same on every machine. The ticks of the track
  start after the barrier are race ticks (`InRace`); the pads are neutral there and at the gate until it opens
  (`PreRaceFlow`); the countdown flag (`s.countdown`: the stats and points at the countdown) waits for the gate.
- **The countdown:** the gate opens at the barrier's release + 180 ticks. Each tick's end holds the game's countdown
  (`cAI::CountdownTicksLeft`, AIS_Countdown) to `release + 179 - tick` (`PcNetDropInTickEnd`, hook tick_end:
  re-simulated ticks too); the gate's first beep is left out (hook **countdown_beep**, one host-only line in
  `cGFGateState::gainFocus`); the 3-2-1 over the drop is the HUD's own countdown digits and beeps (presentation:
  `PcNetDrawCountdown` in notice.cpp, `PcNetDropInFrame`). The helicopter's "Press X to skip" is not shown after the
  barrier (hook **nis_skip_prompt**, host/drafts/cOVStateHUD1P_onUpdate.cpp: no skip is taken there).
- **The hold and the drop (round HB2):** from the helicopter's end (NIS list 1 no longer playing: race tick 174) to
  the gate's opening every rider is held 300 cm above the snow at its own start spot (where `cRider::initPath` stands
  it at the gate: its start point, type 1, moved by its gate offset), in the air as `cRider::initAlways` starts the
  career's backcountry drop-off: `cRider::putAt(spot, facing, 300, kAID_AirCycle)` (the neutral air pose), then
  `MS_Air`, `CS_NaturalAir`, a takeoff (`Hold`). It runs at each tick's end (`PcNetDropInTickEnd`) and, through hook
  **rider_reset** (one host-only line at the end of `cRider::initAlways`), at once whenever the event start's or the
  gate's restart (`cAI::restart`) stands a rider at the gate: the pre-event's restart comes in frames that run no
  tick, where HB's riders were drawn in the gate's stance. At the gate's opening (race tick 180) the hold ends and the
  riders fall: 34 ticks (0.57 s) to the snow at Happiness. The pads are live from that tick (the Riding flow).
- **As drawn** (presentation only: `PcNetDropInRenderViews` / `PcNetDropInRenderTop`, called from prerace.cpp's
  game_render_views / game_render_top): from the cut to GO! no UI is drawn, so the HUD comes with GO! and two things
  HB showed are gone: the cut's first frame (its clock still the helicopter's 00:00:15) and the pre-event's overlay
  (`40race_pre`'s dark backdrop for 2 frames, the HUD hidden). The pre-event's paused frames show the last frame's
  camera: the restart's `putAt` snaps the chase camera 45 units off and a paused frame does not move it back. The
  event start's "Loading..." mark (bit 2) is hidden at each tick's end. One cut: the helicopter, then the riders in
  the air behind the chase camera with the countdown's last digit fading, then GO! with the HUD.

**Measured** (round HB2, Happiness, Linux -O2 and a Windows client; race ticks from the barrier's release):

| | Race tick |
|---|---|
| the barrier: the helicopter's last script, 175 updates left | 0 (AI tick 742 on the server and the client) |
| 3, 2, 1 (the HUD's digits over the drop, the gate's beeps) | 0, 60, 120 |
| the helicopter's last update: the cut; the riders held 300 cm up from here (the course's first frame) | 174 |
| the event start (4 ticks); PreEvent (2 frames that run no tick); the gate (AIS_Countdown) | 175-178; 179 |
| the gate opens: GO! (the HUD's, with the HUD), the hold ends, the riders fall | 180 |
| the riders land (rider 0) | 214 |

**The countdown's timing** (each frame's time logged; a Windows server and client, both on Windows' clock; the same
offline on Linux): 3, 2, 1 last 1.001, 1.001 and 1.052 s (the last one holds the 3 frames that run no tick: the cut's
and the pre-event's); the gate start's digits 1.0 s each (the same build, the switch off). The "scuffed" 3-2-1 of
HB's video (2.7 s) was the test setup's: a Linux race server and a Windows client, and WSL's monotonic clock runs
about 8 % fast against Windows' on this PC (40.72 s against 37.70 s over the same 40 s), so the client always ran
behind and caught up (`CliRate` up to 2.7 at tick 0) while dumping frames; no resync (0 bad hashes), and the old gate
start ran as fast in that setup. A race of the alpha (server on the VPS, clients on Windows) has no such drift.

The old start for comparison (the same build, switch off): the helicopter ends, WAITING FOR PLAYERS until everyone
is there, then 3 s at the gate: GO! about 2.5 s after the cut at best. With the switch: 0.1 s after the cut (6
frames: the event start's 4 ticks, the pre-event's 2 frames, the gate's tick), the riders already in the air.

**Tests** (round HB2's code, Linux -O2 unless said):

| Run | Result |
|---|---|
| Rollback sync test (K 8), Race at 14 with the switch (offline, 2 humans + 4 AI, to the event timer's 1,500) | PASSED: 0 failures over 1,492 rollbacks, the round's last build and its WIP alike (HB: failed from the drop's tick) |
| Linux loopbacks with the switch (lat 40 jit 10): 2 humans; 6 humans; 2 humans + 4 AI over 2 heats | PASS: 632, 527 and 980 hashes, 0 bad (2 heats: heat 2 starts at the gate as before) |
| Windows server and client (both on Windows), Race at 14, 2 humans + 4 AI, frames dumped | 49 hashes, 0 bad, both exit 0; the hold from 174, the gate at 180, rider 0 lands at 214 |
| The same before HB2 (today's main, after HB's landing fix): sync test; loopbacks 2 / 6 humans / 2 heats; a Windows client of a Linux server | PASSED (0 failures over 1,492 rollbacks); 561 / 483 / 1,370 hashes, 0 bad; 55 hashes, 0 bad |
| Offline with the switch: Race at 15 (Ruthless) and 16 (The Throne) | the hold from 174, the gate at 180, 6 riders fall from 300 cm, rider 0 lands at 214; every rider lands riding (no wipeout: the riders' motion states logged to tick 600 at 14) |
| The switch off (Race at 14); on where it does not apply (Snow Jam, the Backcountry Jam at 14, the Marathon at 14) | `compare_runs.py --realtime` identical to today's main (2,580-3,500 ticks each), the same music lines, no drop-in line |
| Gates (the switch's code in, off) | classic_check identical at -O2 and -O0, net_selftest PASSED, elf_check byte-identical, determinism audit OK (Linux, win32; -O2, -O0), trap / ODR at baseline, pun_check and abi_check at baseline, fmt_check 0 SHORT, override_check 0 findings (209 hooks) |

**Why HB's drop parted and HB2's does not.** HB's cause was the one found at its landing: `Drop` called
`cRiderMetrix::evTakeoff` (it returns a float) through a `void` declaration, so on the 32-bit host its x87 result
stayed on the FPU stack and later float arithmetic in a re-simulated tick turned NaN (`mDistToFinish`). With the
declaration fixed, today's main already passed every test above. HB2's hold ends where the rollback's window begins
(the gate, race tick 180; every hold is in ticks before it, which no rollback re-simulates), and the drop itself is
the riders' own fall from the held state: nothing outside the simulation's state decides it.

**The verdict (round HB2).** Rollback-safe and one cut: the helicopter cuts straight to the riders in the air at their
start spots in the neutral air pose (the gate's stance and its close camera are never drawn), the HUD comes with GO!,
and the riders fall 0.57 s to the snow. The 3-2-1 keeps the gate's own 1 s digits and beeps. The riders' inputs are
neutral through the drop and live from GO! in the air: a grab or a spin from the first frame is possible and every
rider starts alike (the gate's rocking push is gone); that reads right for a drop-in. The digits stay the HUD's
countdown size (the gate's and GO!'s); bigger digits over the cutscene would be a separate choice. Videos: the
round's scratch backup, final/shots. Not tested: a rejoin or a late join into a drop-in race (round RJ's catch-up),
a two-PC race.

**Round HB3 (0.8.2): the riders leave the hold moving forward, each at its own spot; on for the backcountry Race.**
The user on HB2's video: nearly right; the riders should leave the hold with a little forward momentum, so the drop
reads as a jump out of the helicopter onto the slope, not a fall straight down.

- **The launch** (pc/net/dropin.cpp `Hold`, its `leave`): in the hold's last tick (race tick 179, its end) every
  rider gets the gate's own launch, as `cGateControl::doGateLaunch` gives it: its velocity along its front (its
  matrix's row 1 after `putAt`: the start direction, tilted to the snow below) at `kLaunch` = 555.6 cm/s, the gate's
  plain push (`cGateControl::doGateRock`'s floor, a launch without a timed rock: 20 km/h). For comparison, a gate
  start's riders run 470-620 cm/s 5 to 10 ticks after GO (measured at Happiness). The velocity alone does nothing in
  the air: `cAirMotion::step` moves a rider along its air predictor's path, not by `mVelocity`, so the flight starts
  from there as `cAirMotion::gainFocus` starts one (`cAirPredictor::startLaunchIntoAir` from its position and that
  velocity, terminal speed 3,333). Then the gate opens (180) and the riders fly forward and down. All of it is the
  simulation's state at a tick's end, a pure function of the race tick and the course's data, before the rollback's
  window.
- **Each rider at its own spot** (`Spot`): HB2 took each rider's start point straight from the path system (type 1,
  its AI index). The backcountry has two, and the path system gives riders 2-5 the list's first entry, so riders 1-5
  were held on one spot, inside each other, and bumped apart as they landed (`CS_Bump` for 30-100 ticks). Now the
  start point is the one `cRider::initPath` takes, through hook freeroam_spawn: riders 2-5 on the backcountry gate's
  row beside the two spots (`PcNetGateSpawn`, 250 cm apart), each held 300 cm above its own spot, the gate start's
  places.
- **Measured** (offline, 2 humans + 4 AI, every rider's motion and control state and position each tick from 170 to
  420; a scratch debug build of the same code):

| Course | Landing (race tick) | Forward from the spot | Speed at landing | At the landing |
|---|---|---|---|---|
| Happiness (14) | 213-217 | 248-309 cm | 785-886 cm/s | every rider on the ground riding; no wipeout, no bump |
| Ruthless (15) | 213-217 | 256-295 cm | 785-853 cm/s | the same |
| The Throne (16) | 212-215 | 254-278 cm | 668-825 cm/s | the same |
| HB2's code for comparison (Happiness) | 211-221 | 0-88 cm (pushed apart) | 387-541 cm/s | riders 1-5 inside each other, bumping apart from the landing (30-90 ticks); riders 0 and 1 knocked down at 320-330 |

  Later in those runs the AI riders, who all leave together at one speed (a gate start's leave one by one as each
  reacts), ride in a pack: rider contact bumps from about 1 s after the landing, and a knockdown or an AI rider's
  jump landing 2-3 s in (Happiness rider 2 at 320, The Throne riders 0 and 5 at 364-368). That is the race, not the
  drop: none comes from the landing.
- **Seen** (the videos: a Windows race server and client, Happiness and The Throne): the helicopter cuts to the
  riders in the air, each above its own place on the gate's row; at GO! they move off forward (the HUD's 13 MPH, the
  launch's 20 km/h, rising as they fall) and land riding about 0.55 s later in a spray of snow, then ride down the
  slope in a pack. HB2's untested rejoin and late join into a drop-in race: tested below.

**On for 0.8.2: the hub writes `dropin 1` where every machine of the race rides it** (tools/online/hub_stub.py,
`Race.dropin_lines`). Of HB2's two options (always, or a lobby rule), always for a backcountry Race (the user asked for it in 0.8.2), gated:

- **Where:** a Race (event race, mode 0: not a Showoff, a Jam or Free Ride; not the Marathon) on the backcountry
  (locations 14-16), not a Track Packs course. The race layer adds its own conditions (pc/net/race.cpp
  `PcRaceDropInWanted`): the helicopter's opening and the first heat (heat 2 and later start at the gate, as before).
- **Which machines:** the descriptor's key changes the simulation from tick 174, so a race must never mix machines
  that ride it differently: an HB / HB2 drop-in (0.8.1) parts from HB3's at the launch tick; a client before HB
  refuses the key. How the hub mixes builds: during a release's changeover it accepts two (release.env
  `SSX3_BUILDS=<new>,<old>`, today 0.8.1 and 0.8.0), and its queue and lobbies do not group players by build; but a
  race never mixes them, because the race server refuses a CONNECT whose build id is not its own (pc/net/session.cpp,
  its refusal for another build of the game): an old client in a new lobby fails to join the race whatever
  its start. The hub's gate adds two checks on top: the race server's exe has HB3's drop-in (`server_keys`:
  `DROPIN_MARK`, the drop-in's own log line, as for its other keys), and every human of the race
  sent the race server's own build id (`X-SSX3-Build`; `server_keys` reads the build ids the exe holds, host_build.py's
  `VERSION[.dev]+<fork8>[.local]`, leaving out net tests' `0.0.0-test+00000000`). Otherwise the hub logs the gate
  start with its reason and the race starts at the gate as before. The hub's bots (tools/online/hub_bots.py,
  build "bot") therefore race the gate start.
- **No switch to turn it off** (the user, 2026-12-15, after HB3's video: the default, no toggle). HB3's `--no-dropin`
  and `SSX3_DROPIN=0` were removed before 0.8.2 (fork, the commit after d7db4d2b); the build gate above stays (a race
  never mixes simulations). The race server's `SSX3_NET_DROPIN` still adds the key for tests.
- The hub's self-test (`--self-test`, auth part) checks the key on all three courses and its absence for a Jam, Free
  Ride, a front-country Race, the Marathon, a client of another build and a race server without the mark.

**Tests** (round HB3's code; Linux -O2 unless said):

| Run | Result |
|---|---|
| The hub's key on the real exes (`server_keys`) | HB3's Linux, win32 and server exes: the drop-in mark, their own build id; today's main (HB2): no mark (gate start) |
| Hub self-test (`hub_stub.py --self-test`) | OK: `dropin 1` for the Race at 14, 15, 16; none for a Jam, Free Ride, a front-country Race, the Marathon, a client of another build, a server without the mark |
| Rollback sync test (K 8), Race at 14 and at 16 with the key (offline, 2 humans + 4 AI, to the event timer's 1,500) | PASSED: 0 failures over 1,492 rollbacks each |
| Linux loopbacks with the key (lat 40 jit 10): 2 humans; 6 humans; 2 humans + 4 AI over 2 heats | PASS: 461, 554 and 1,000 hashes, 0 bad (heat 2 starts at the gate) |
| Rejoin (the client exits at race tick 100, inside the drop; and at 600) and rides on from its resume token | PASS: 504 and 527 hashes, 0 bad, no desync, standings equal to the server's; the rejoin's catch-up runs the hold and the launch |
| Late join (the client a slow loader, 40 s: the race starts on the bot at the load cap) | PASS: 489 hashes, 0 bad; caught up from tick 0 to 1,185 behind the loading screen, through the drop |
| Windows server and client (both on Windows), Race at 14 and at 16, 2 humans + 4 AI, frames dumped | 55 hashes, 0 bad each, both exit 0; videos: the round's scratch backup, final/shots |
| The key off (Race at 14) and where it does not apply (Snow Jam, the Backcountry Jam at 14, the Marathon at 14) | `compare_runs.py --realtime` identical to today's main (2,580-3,500 ticks each, to race tick 2,400), the same music lines, no drop-in line |
| Gates (the key's code in) | classic_check identical at -O2 and -O0, net_selftest PASSED, elf_check byte-identical, determinism audit OK (Linux, win32; -O2, -O0), trap / ODR at baseline, pun_check and abi_check equal to today's main, fmt_check 0 SHORT, override_check 0 findings (209 hooks) |

**Round HB4 (0.8.3): every heat drops in, and the Marathon runs too** (fork issue #82). On 0.8.2 heat 1 of a
backcountry Race dropped in, heats 2 and 3 started at the gate, and the Marathon kept its own start.

- **Why heats 2 and 3 fell back.** A later heat does not load the course again: the match restarts the event
  (match.cpp `HeatRestart` -> `PcRaceHeatRestart` -> `cGame::restart`, the game flow's event start). The track start,
  where the helicopter plays (`cGFTrackStartState::preloadUpdate` queues NIS list 1), never runs again, so the
  drop-in's barrier (inside the helicopter's last script) never came: the heat's barrier was the PreEvent one and
  `PcRaceHeatRestart` set the drop-in off (`PcRaceDropInWanted`: heat 1 only).
- **A later heat's drop-in** (pc/net/dropin.cpp, `PcRaceDropInLater`): the closest drop-in rather than heat 1's
  helicopter. From the restart on (the heat standings over black, the barrier's frozen picture) every rider is held
  300 cm above its own spot, the hold of heat 1 (hook **rider_reset** at the restart's `cRider::initAlways`, then
  each tick's end); the gate's own 3-2-1 runs (its digits, beeps and camera: 180 ticks from the barrier's release,
  as heat 1's); at GO the riders leave with heat 1's launch (556 cm/s along their fronts) and land riding. Replaying
  the helicopter instead would mean queueing NIS list 1 and its scripts again from the restart, and about 15 s more
  per heat (the helicopter's 742 updates to the barrier, then 175) of a cutscene the players saw before heat 1; the
  heat standings fill that time today.
- **The Marathon** (Peak 1, Peak 2, All Peak: the Race and the Jam / Showoff runs, game modes 5 and 6, path 0, one
  heat). Today: the helicopter's arrival (the career's first visit to a peak, round IS: every machine plays it), the
  barrier at PreEvent, then the run starts at once from the riders' start points, standing, with no countdown (modes
  4-6 have no gate: `cGFGateState::gainFocus` goes straight to riding). The PS2's peak run starts with that drop: the
  career's first visit opens with the helicopter's arrival and its rider's drop from it (helibcarrive, helibcunload).
  So the Marathon takes heat 1's drop-in: the barrier in the helicopter's last script, the drop-in's 3-2-1 over the
  drop, the riders held at their own start points (`cRider::initAlways` puts a Marathon rider there with no gate
  offset), and at race tick 180 the GO: the HUD's GO! as a gate's opening sends it (`MarathonGo`: the HUD's event 6)
  and the GO's beep, then the launch. The pads stay neutral to the GO whatever the flow (`PreRaceFlow`: a run is in
  the Riding flow from tick 179). New on the Marathon: a 3-2-1 (it had none).
- **The Backcountry Jam / Showoff** (path 2, mode 6, event 5) stays as it is: it has no gate and no countdown (it
  starts in place, the Jam's clock running), the PS2's Multi Play and Single Event play no helicopter there, and the
  drop-in's rule since HB3 is the Race (a drop-in there would invent a countdown).
- **The build gate.** The descriptor's key takes a new value, `dropin 2` (every heat and the Marathon); `dropin 1`
  keeps 0.8.2's drop-in (the Race's first heat), and a build before HB4 refuses `dropin 2` at the load. The hub writes
  `dropin 2` when the race server's exe has this round's drop-in (`server_keys`: `DROPIN_HEATS_MARK`, "every heat drops
  in", the later heat's log line) and every human's client is the race server's build; with a 0.8.2 race server
  (HB3's mark alone) `dropin 1` for the Race as before and nothing for the Marathon. `SSX3_NET_DROPIN=2` adds
  `dropin 2` on a race server or an offline run (tests). The self-test checks the key for the Race on 14 / 15 / 16
  (1-3 heats), each Marathon run (Race and Jam on each peak, a Showoff), none for a Jam, Free Ride, a front-country
  Race, the Marathon's Free Ride, a 0.8.2 client with a 0.8.3 server; a 0.8.2 server: `dropin 1` for the Race only.
- **Determinism.** A later heat's hold runs inside the rollback's window (its gate, AIS_Countdown, from race tick 0),
  so re-simulated ticks hold too: the hold is each tick's end's (hook tick_end, re-simulated ticks too) and a pure
  function of the heat, its race tick and the course; every human's pad is neutral to the GO on every machine. The
  sync test re-simulates every tick of all three heats (below).

**Measured** (offline, 2 humans + 4 AI unless said; every rider's state each tick, a scratch debug build of the code):

| Start | Held | Landing (race tick of the heat) | Forward from the spot | At the landing |
|---|---|---|---|---|
| Happiness (14), heats 2 and 3 | from the restart (game flow 1) to tick 179, each at its spot | 213-217 | 232-309 cm | every rider riding; no wipeout, no bump |
| The Throne (16), heats 2 and 3 | the same | 212-215 | 254-278 cm | the same |
| Peak 1's Marathon Race, 6 humans | 174-179, at the start points | 213-216 | 247-302 cm | the same; the GO at 180 |

  Heats 2 and 3 land as heat 1 (the same spots, the same launch). Later in the heats the pack's contacts are HB3's
  (The Throne's heat 2: rider 0 knocked down at 251 by rider 2, 38 ticks after the landing).

**Tests** (round HB4's code; Linux -O2 unless said):

| Run | Result |
|---|---|
| The hub's key on the real exes (`server_keys`) | HB4's Linux, win32 and server exes: both marks (dropin, dropin_heats), their own build id; 0.8.2's (today's main): the drop-in mark only |
| Hub self-test (`hub_stub.py --self-test`) | OK, with the HB4 check above (mutation: the hub always writing `dropin 1` fails it) |
| Rollback sync test (K 8, every 2nd tick mispredicted), offline, `dropin 2` | PASSED: Race at 14 and at 16, 2 humans + 4 AI, 3 heats to the match's end: 0 failures over 44,128 and 44,543 rollbacks; Peak 1's Race (6 humans) and Jam (2) to race tick 3,000: 0 over 2,992 each |
| Linux loopback, two clients (slot 0 the autopilot, slot 1 a pad script; lat 40 / 70), 2 humans + 4 AI, 3 heats at Happiness | every heat dropped in on the server and both clients alike (heat 2's and 3's marks, the gate at release + 180); 1,919 hashes each, 0 bad, no desync. Stopped in heat 3: the autopilot stuck on Happiness for 13,000 ticks without crossing (the test bot online; it finished heats 1 and 2) |
| Linux loopback, two clients, Peak 1's Marathon Race (slot 1 leaves at race tick 3,000: the server's bot rides on) | the GO at race tick 180 on the server and both clients; 1,439 and 59 hashes, 0 bad, no desync. Stopped at 41,000 ticks: the autopilot stuck on Happiness again (progress 213,4xx from tick 12,000 on), the bot's rider at Peak 1's last location |
| `heat_start_check.sh` (3-heat Race at 14 with `dropin 2`, forced rollbacks at each heat's lockstep) | PASS: 3 heats with the drop-in on both, forced rollbacks 4, 1,473 hashes, 0 bad, no desync; heat 2's and 3's starts kept as snapshots |
| Offline, the key absent or 1 (a Race at 14 and 16; `dropin 1` over 3 heats; the Snow Jam, the Backcountry Jam at 14 and the Marathon at 14 with `dropin 1`) | `compare_runs.py --realtime` identical to today's main (2,580-3,501 ticks to race tick 2,400; the 3 heats of `dropin 1`: 44,851 ticks), the same drop-in lines (`dropin 1`: heat 1 only) |
| The rebased tree (fork main with MST, MUS, ANN, MPD) | builds; the sync test passes again (3 heats at 14: 0 over 44,128; Peak 1, 6 humans: 0 over 2,992), every heat and the Marathon drop in |
| Gates | classic_check identical at -O2 and -O0, net_selftest PASSED, elf_check byte-identical, determinism audit OK (Linux, win32; -O2, -O0), trap / ODR at baseline, pun_check and abi_check equal to today's main, fmt_check 0 SHORT, override_check 0 findings |
| Videos (the round's scratch backup, final/shots; Linux, the software renderer, offline lockstep: the user's game ran on Windows) | heat 2's start before (the gate) and after (the riders in the air through the gate's 3-2-1, GO!, the drop); the Marathon's start before (the helicopter, then a standing start) and after (the 3-2-1 over the drop, GO! with the HUD) |

**Round HB5: a later heat's countdown looks as heat 1's** (after HB4; fork issue #100). With `dropin 2` heats 2 and 3
showed the gate's HUD (the clock, the place, the gauges, the speed) with its own 3-2-1 through the countdown, where
heat 1 shows no HUD until GO!. The user's call (2026-12-15): every heat looks the same. Presentation only
(pc/net/dropin.cpp, prerace.cpp):

- **No UI from the release to GO!** `PcNetDropInRenderViews` turns the UI pass off (the debug menu's HUD toggle, as
  heat 1's held frames) for a later heat from its barrier's release to its gate's opening, and the opening's own
  frame; the HUD comes back with GO! the frame after (the gate's opening sends it, as in heat 1). Not before the
  release: the heat standings and the between-heats card are up at the barrier, and they close at the release.
- **Heat 1's digits.** The gate's 3-2-1 digits were the HUD's, so they go with it: `PcNetDropInDraw` now draws heat
  1's (the HUD's countdown element, the same place, growth and fade) through a later heat's gate, timed to the
  release + 180 as the gate's counter is. prerace.cpp's game_render_top draws them also while the card or the
  transition's black fades out over the countdown's first frames (the HUD's digits showed through that fade before).
- **Unchanged:** the gate's beeps (all three, as HB4) and its camera (a later heat has no helicopter shot to cut from;
  the riders held in the air are in view), the hold and the launch, every tick of the simulation.
- **The Marathon** takes heat 1's path (one heat, the helicopter) and already matched it: the digits over the
  drop, no HUD through the hold, none in the GO's own frame (race tick 180), the HUD with GO! the frame after.
  HB5 leaves it as it was (its frames byte-identical before and after the round).

**Tests** (round HB5's code; Linux -O2 unless said):

| Run | Result |
|---|---|
| Frames, heat 2 at Happiness (offline lockstep, the Linux software renderer; the round's scratch backup, final/shots) | before: the HUD (the clock, the place, the gauges, MPH) and its digits through the 3-2-1, the HUD alone in the GO's frame; after: no UI, heat 1's digits 3-2-1, nothing in the GO's frame (race tick 180), the HUD with GO! at 181: that frame the same before and after |
| Frames, heat 1 and Peak 1's Marathon (the same) | heat 1 as before; the Marathon as heat 1 (above), its frames byte-identical before and after but for the online loading screen's wall-clock dissolve in its first 7 |
| The simulation: offline lockstep runs, today's main against HB5 (3-heat Race at 14 with `dropin 2` to the match's end; Peak 1's Marathon Race and a `dropin 1` Race at 14 to race tick 2,400) | the Marathon and `dropin 1`: identical (3,323 / 3,322 ticks, every field group); the 3 heats: identical over 44,644 ticks but for rand.bx from heat 2's countdown (the presentation's generator: the hidden HUD's render no longer draws it; the session's hash leaves it out, section 6 of DETERMINISM.md) |
| Rollback sync test (K 8, every 2nd tick mispredicted), offline, `dropin 2` | PASSED: 3 heats at 14 to the match's end, 0 failures over 44,128 rollbacks; Peak 1's Race (6 humans) to race tick 3,000, 0 over 2,992 |
| Linux loopback, two clients (slot 0 the autopilot, slot 1 a pad script; lat 40 / 70), 2 humans + 4 AI, 3 heats at Happiness | every heat dropped in on the server and both clients alike (the gate at 180, 14,832 and 28,860), 2,279 hashes each, 0 bad, no desync. Stopped by the run's timeout in heat 3: the autopilot stuck for 40,000 ticks (HB4's test-bot weakness online) |
| Gates | elf_check byte-identical; determinism audit OK (Linux, win32; -O2, -O0); trap 0, ODR at baseline; pun_check and abi_check equal to today's main; fmt_check 0 SHORT; override_check 0 findings; classic_check identical at -O2 and -O0; net_selftest PASSED |

### 16.7 The backcountry trick events drop in (round DT, 2026-12-17; fork issue #102; 0.9.2)

The user (2026-12-17, on 0.9.0): the trick events miss the backcountry Race's drop-in (16.6: the 3-2-1 over the
helicopter's drop, the riders dropping in at GO). Round DT gives it to the **Backcountry Jam and Showoff** (path 2,
game mode 6, event 5) on Happiness, Ruthless and The Throne (14-16), every heat, Quick Match and private lobbies
alike, behind the hub's build gate.

- **The key:** `dropin 3` (pc/net/race.cpp: 0-3; 0.9.1 refuses 3, 0.8.2 refuses 2). It is `dropin 2` (the Race's
  every heat, the Marathon) plus the trick event (`DropInTrick`: path 2, mode 6, event 5); `PcRaceDropInTrick()` is
  that event on 14-16 with the helicopter's opening, not a free ride. `SSX3_NET_DROPIN=3` adds it on the machine
  that makes the descriptor.
- **Heat 1** takes the Marathon's no-gate path (round HB4; `NoGate()` in pc/net/dropin.cpp): the barrier in the
  helicopter's last script (175 updates left), the HUD's 3-2-1 digits and our beeps over the drop (no gate beeps
  them: `PcNetDropInFrame` beeps 3, 2, 1 and the GO's), the cut at race tick 174 to the riders held 300 cm above
  their own start points (as `cRider::initAlways` stands a mode-6 rider: no gate offset), no UI from the cut to
  GO!, then at race tick 180 the HUD's GO! (event 6, `NoGateGo`), the launch and the drop. The game flow: the event
  start 175-178, the gate 179 (`cGFGateState::gainFocus` goes straight on for modes 4-6), Riding from 180.
- **Each rider at its own spot:** a Jam's riders 2-5 shared the backcountry's two start points (its ghosts never
  touch: `PcNetFormatJamSpawn`); with the key they go on the gate's row beside them (`PcNetGateRow`, 250 cm apart),
  as the Race's: no two riders held inside each other (6 humans measured below).
- **Later heats** take HB4/HB5's later-heat drop-in (`PcRaceDropInLaterWanted` now takes the trick event): held from
  the restart, heat 1's digits, our beeps, no UI until GO!, the GO at the restart + 180. With no gate a later heat
  rides (the game flow's Riding, the AI's AIS_Race) from the restart's next tick, 179 ticks before its GO, where a
  Race's later heat waits in its gate's countdown. Three things follow, each set back to heat 1's:
  - *the clock* (`cAI::EventTimerTick` against `cGameModeMan::uiTimeLimit`; `cRaceHandler::OnUpdate` counts it): held
    at 0 at each held tick's end (`PcNetDropInTickEnd`), so it counts from the GO;
  - *the landing:* `cGroundMotion::gainFocus` cuts a landing's speed to 0.7 when the rider left the ground 40 ticks
    ago or less (`AITickOnLoseFocus`). Heat 1's riders leave the ground at the GO (the first riding tick), so they
    land 33 ticks later at 0.7 of their speed; a later heat's left it at the restart, so they landed at their whole
    speed (1.43 times heat 1's at the landing). `Hold` sets that tick at the leave (the trick event's later heats
    only): heats 2 and 3 now land exactly as heat 1 (the same position and velocity, tick for tick to 80 ticks after
    the GO). Measured with a scratch debug build and rider dumps; the AI's state was not the cause;
  - *the song:* the pre-event overlay's close (`cOVState_MULTI_PREEVENT::onLoseFocus`:
    `cSSXAudio::StartEventWithNoStartGate`) starts the event's song; heat 1 closes it at its GO (after the
    helicopter), a later heat at its restart. New hook **event_music** (one host-only line there) leaves it out in a
    later trick heat before its GO, and `PcNetDropInFrame` starts it at the GO (presentation, as round MA's glue).
    Our beep 1 there picks no song: with the last heat's song ended (`mRaceMusicOn` set, pc/net/match.cpp)
    `cSSXAudio::CountdownBeep(1)` would start the next one paused for a gate drop that never comes (a first try
    showed the pick at GO - 59; by the code the GO's call then only sets the paused song's music state); the flag is
    cleared around that beep only.
- **The event's own rules from GO:** the clock its full length from GO (18,000 ticks, 300 s, in every heat), the
  pads neutral to GO on every machine (the pre-race rule), nothing scored in the hold (the riders in natural air,
  no input), the trick meter, the Showoff's shared view and the Jam's ghosts as before (they start with the riding
  flow).
- **The hub's gate** (tools/online/hub_stub.py): `DROPIN_TRICK_MARK` ("the trick event drops in", heat 1's hold log)
  -> `server_keys()["dropin_trick"]`; `Race.dropin_lines` writes `dropin 3` for the event `bcjam` (mode 6) on 14-16
  only when the race server's exe has the mark and every human sent its build; otherwise it logs the trick event's
  own start and writes nothing. The Race and the Marathon keep `dropin 2`; front-country trick events, Free Ride and
  Track Packs get nothing. 0.9.0 / 0.9.1 clients and servers keep today's start.

**The front-country trick events today (unchanged):** Slopestyle (5), Big Air (8) and Super Pipe (11) open as the
career's event start (the establishing shot, the approach, the start), the barrier at PreEvent; then the game's own
gate countdown (AIS_Countdown, race ticks 0-179, the riders standing at the start in the gate's stance, the HUD's
digits and the gate's beeps), GO at race tick 180, the clock from there (90, 60 and 120 s). No helicopter, no
drop: nothing to change.

**Measured** (offline lockstep, Linux -O2, 2 humans unless said; race ticks from the barrier's release):

| | Race tick |
|---|---|
| the barrier (AI tick 742); the HUD's 3, 2, 1 and our beeps | 0; 0, 60, 120 |
| the helicopter's end: the cut, the hold from here (the hold's log, the hub's mark) | 174 |
| the event start; the gate (passes straight on); Riding = GO: GO!, the launch, the pads live, the clock's tick 1 | 175-178; 179; 180 |
| the riders land riding (2 humans; 6 humans: each at its own spot, 250 cm apart) | 213 and 218; 213-220 |
| the helicopter's song stops; the event's song (`'Danse'`) starts | 178; 181 |
| a later heat: the restart (base); the GO; the landing (heat 1's spot, position and velocity) | base; base + 180; base + 213 |
| the Jam's clock: tick 1 at the GO; its end (a DNF: heat 2 and 3 at base + 18,180) | GO; GO + 18,000 |
| the first points (the input bot's first trick); today's no-key Jam | 2,278; 2,078 (its first riding tick is 1) |

**Tests** (round DT's final code, Linux -O2 unless said):

| Run | Result |
|---|---|
| The hub's key on the real exes (`server_keys`) | DT's Linux, win32 (-O2, -O0) and server exes: the three marks (dropin, dropin_heats, dropin_trick), their own build id; today's main: no dropin_trick |
| Hub self-test (`hub_stub.py --self-test`) | OK, with the DT check (Jam on 14 / 15 / 16 of 1-3 heats and Showoff on 14, 16: `dropin 3`; Race and Marathon `dropin 2`; none for 5 / 8 / 11, Free Ride, Track Packs, a 0.9.1 client or server); mutation (the hub ignoring the server's mark) fails it |
| Rollback sync test (K 8, every 2nd tick mispredicted), offline, `dropin 3` | PASSED to the match's end: Jam at 14, 2 heats, 0 failures over 29,916 rollbacks; Jam at 16, 2 heats, 0 over 29,292 (the song hook's code); before it (the landing fix in): Jam at 14, 3 heats, 0 over 43,918; Showoff at 16, 0 over 14,087 |
| Linux loopback, two clients (slot 0 the autopilot, slot 1 a pad script; lat 40 / 70), Backcountry Jam at 14, 2 heats (ghosted) | PASS: 1,142 hashes each, 0 bad; the GO at 180 and 18,396 on the server and both clients, the same heat ends, heat 2's song at its GO |
| Linux loopback, two clients, Showoff at 14 | PASS: 616 hashes each, 0 bad; GO 180, rider 0 lands at 213 on all three |
| `heat_start_check.sh` (Jam at 14, `dropin 3`, forced rollbacks at heat 2's lockstep) | PASS: heat 2 at 12,935, forced 2, 894 hashes, 0 bad; both heats dropped in on both (the code before the song hook) |
| `heat_start_check.sh --rejoin 100` (the client leaves inside the drop; a second process rejoins its slot) | PASS: the rejoin caught up through the drop, GO 180 and 13,688, 941 hashes, 0 bad |
| Offline, today's main against DT (`compare_runs.py --realtime`, to race tick 2,400) | identical: a Race at 14 with `dropin 2`, the Marathon's Jam (Peak 1, `dropin 2`), a Slopestyle Jam at 5, the Backcountry Jam and Showoff at 14 without the key, the Jam with `dropin 1` (2,580-3,322 ticks, 63 field groups each) |
| Gates | elf_check byte-identical; determinism audit OK (Linux, win32; -O2, -O0); trap 0, ODR at baseline; fmt_check 0 SHORT; override_check 0 findings (220 hooks); pun_check and abi_check equal to today's main; classic_check identical at -O2 and -O0; net_selftest PASSED |
| Videos (local only; Linux, the software renderer, offline lockstep) | heat 1 of a Backcountry Jam and a Showoff's start at Happiness: the digits over the drop, the riders held with no HUD, nothing in the GO's frame, the HUD with GO! at 181, the landing and the song's announcement. Heat 2's video: made in round DT2 (24.7: the run had found a stall of round HS's transition on a slow client, now fixed) |

## 17. Free Ride on every SSX 3 course (round FC, 2026-12-09; fork issue #27)

The lobby's track browser (round TB, #26) offers Free Ride on every track. Until FC an online Free Ride ran only on
the backcountry (14-16). FC runs it on the race courses (0-4) and the trick courses (Slopestyle 5-7, Big Air 8-10,
Super Pipe 11-13), 1-6 riders, with section 12 / 14's rules: the session timer, the host's end, no collectibles, the
points top right, the song from the start. A course's finish line starts the rider's next run from the gate (17.2:
the finish zones stay on at a course). MR (#24) works on Free Ride across a peak; FC is the single-course case only.

### 17.1 What it takes (the survey, measured on Linux lockstep runs at 0, 5, 8 and 11, 6 humans)

- **The load.** A course free ride is a path 0 descriptor at the course's location (mode 4, event 12, no AI), the
  backcountry's. The world loads the course's own section and the shared ones: 0 = 0, 37, 40, 43, 44; 5 = 5, 38, 43,
  44; 8 = 8, 39, 43, 44; 11 = 11, 42, 43, 45. That is about 22-55 of the pool's 384 blocks, where 6 riders across Peak
  3 need about 300 (12.2). The per-rider union streaming, the section commits and the rollback fence are FR's,
  unchanged. With the finish zones on, a course session made no commit: the riders never leave the course.
- **The race server's course check** (pc/net/format.cpp `CourseRuns`) refused event 12 at 0-13. It now takes it.
- **The flow: no barrier at a course.** On path 0, `cGFTrackStartState::gainFocus` goes on to the event start only
  at 14-16. At any other location it goes straight to Riding: the career's free roam, which has no event start. The
  race layer's barrier is at PreEvent, so an online course free ride never reached it. It had no race ticks, no
  inputs and no rollback, and the riders slid down without input. Fix: the hook `freeroam_track_start` (below).
- **The start points.** Race courses: type 1, args 0-5, one per rider (the race's grid), and type 2, args 1-7 (the
  career's session points down the course; arg 1 is the game's own free-ride start, behind the gate). Trick courses:
  type 1, args 0-2 (the gate's spots), and type 2, args 1-2 (3-7 on Slopestyle). The event gate (mode 1) of a trick
  course is ignored, as the backcountry's (12).
- **What ends a run.** In the 2003 game a single event's finish line ends the event: the finish overlay, then the
  results with Restart (docs/tracks/FREERIDE.md). Online the free ride takes the game's finish out (hook
  `freeroam_finish`) and records the first crossing. On the backcountry the session ended when every rider had
  crossed (FR). At Big Air and Super Pipe each run reaches the bottom in 30-80 s, so the session ended after about a
  minute.
- **The game's new run.** `cRider::initAlways` is the game's own reset of a rider for a run: the run's points
  (metrix), the path (`initPath(1)`), the timers, and the free ride's start (`putAtStartpoint(1, 2)` and
  `cleanupAfterPutAt(0)`). The Restart option runs it. `cleanupAfterPutAt(1)` also snaps view 0's chase camera when it
  follows that rider.
- **The finish zones off: where a course's bottom leads.** The finish line then counts for nothing, and a rider rides
  on past it. Measured with 2 scripted riders (forward held, a jump every 5 s) for 18,000 ticks on each of the 14
  courses: past Snow Jam's bottom they reach location 18 and past CRA3's location 20 (Peak stations, loaded by the
  union streaming: a commit; 68 of 384 blocks at Snow Jam). Past every trick course (5-13) and BRA2 they circle in the course's
  run-out with nowhere to go, until the session ends. DRA4 and ERA5 were not finished in that time.
- **The timer and the host's end** are the race layer's (10, 12), unchanged on a course.

### 17.2 Decisions

- **The flow:** a course free ride goes through the event start, as the backcountry's: the intro skipped, the barrier,
  the run.
- **The start:** the default (start -1) is the course's gate. Each rider takes the course's own spot when the course
  has one per rider (the race courses' grid: type 1, args 0 .. n - 1). Otherwise riders 1-2 take the gate's two spots
  and riders 3-6 take EV's gate row (16.2: beside the two spots, outward, 250 apart). The backcountry's named start
  points are unchanged. A course has no named starts in the lobby: its start is its gate.
- **Ride the course again.** A rider who crosses the finish line rides the course again from its own gate spot, 180
  ticks later (3 s: the game's own delay from the line to the finish overlay). This uses the game's own reset,
  `initAlways` and then `cleanupAfterPutAt(1)`. The points are per run, as in the game: the HUD's points start from 0
  at each new run. The session ends only by the timer or the host. There is no "every rider finished" end on a
  course.
- **The finish zones stay on at a course** (the lobby's rule; the stub's `rules_fit`). With them off a rider past the
  bottom of a trick course or BRA2 is stuck in the run-out for the rest of the session (17.1): the setting does not
  fit a course. Riding on from Snow Jam or CRA3 into the peak's stations is Free Ride across a peak (round MR, #24).
  The game still follows a descriptor's `finish 0` on a course (the line counts for nothing; tests use it), and the
  backcountry keeps both settings. If the setting is wanted on courses, a pause-menu "Back to the start" (below)
  would make it fit.
- **The backcountry is unchanged** (14-16: the session ends when every rider has finished, FR's).
- **Not built:** a pause-menu "Back to the start" (a rider's own restart mid-run). It would need an input bit (a
  restart is game state, so it must reach every machine as an input). Proposed as a follow-up.

### 17.3 What was built (fork, round FC)

| Part | Where | What |
|---|---|---|
| The course check | pc/net/format.cpp `CourseRuns` | event 12 (Free Ride) at 0-13 |
| The flow | hook `freeroam_track_start` (src/main/gamestate.cpp `cGFTrackStartState::gainFocus`, one host-only PC_HOOK line) | a multi-rider free ride on a course goes on to the event start, as 14-16's |
| The start | hook `freeroam_spawn` (pc/net/freeride.cpp `CourseSpawn`), `PcNetGateRow` (pc/net/format.cpp, EV's gate row shared with the race's) | the course's spots, else the gate row |
| Ride again | pc/net/freeride.cpp `TickEnd` / `Respawn` | 180 ticks after a rider's finish line: `initAlways` + `cleanupAfterPutAt(1)`; the log line "rides the course again from the gate (the run before: N points)" |
| The stub | tools/online/hub_stub.py | a course track with mode 4 is its Free Ride (as the backcountry's); `EVENT_LOCATIONS["freeride"]` 0-16; `rules_fit`: a course's start -1 (its gate) and the finish zones on; presets `freeride-race` (Snow Jam), `freeride-bigair` (Crow's Nest); 7 self-test checks |
| Test aids | `SSX3_FREEROAM_TRACE=N` | every N race ticks each rider's position, speed, motion state and distance left (the session line also gives the pool's size) |

**The lobby (not in FC):** TB had not landed when FC finished. The client's lobby rows come from TB's track table
(pc/hub/hubtracks.cpp, kFreeRide on the courses' rows) and its stub twin (`COURSES`). Main adds the bit to the 14
course rows when it merges TB and FC. The race side needs nothing more: the stub's descriptor for a course free ride
is path 0, mode 4, event 12, `start -1`, `finish 1`. For main with TB: the lobby's Rules sheet on a course's Free
Ride shows no start points (`PcHubStartPoints` 0, as now) and should hide the finish zones row or show it fixed on
(the client's `PcHubRulesFit`: finish 1 at 0-13, as the stub).

**Shared with MR (#24):** pc/net/freeride.cpp's spawn hook, `TickEnd` and `Respawn` (`Course()` is locations 0-13
only), and `PcNetGateRow` in pc/net/format.cpp.

### 17.4 Tests

| Run (Linux -O2 unless said; descriptors path 0, mode 4, event 12, start -1, the scripted ride) | Result |
|---|---|
| Before FC: lockstep, 6 humans at 0, 5, 8 and 11 | the course check refused event 12; with it allowed, no barrier: no race ticks, the riders slid without input |
| Lockstep, 6 humans at 0, 5, 8 and 11, 7,000 ticks, finish zones on | the barrier and race tick 0 at all four; Snow Jam's riders on the race's grid, Big Air's and The Junction's on the gate's two spots and the row; 12 and 11 new runs at 8 and 11; the song from the start; 30 / 30 / 2 / 4 collectibles out of the world |
| Sync test (K 8, 2 wrong), the same four | 0 failures (6,991-6,993 rollbacks each); the hashes equal to the plain runs' tick for tick (7,006 ticks, rand.bx aside) |
| Sync test, longer: Snow Jam 6 humans 16,000 ticks (6 new runs); R&B 4 humans 12,000 (2) | 0 failures |
| Sync test, the finish zones off: Snow Jam 16,000 (a rider past the bottom reaches location 18: a commit, 68 of 384 blocks); R&B 12,000; Big Air 3 humans and The Junction 2 humans, 6,000 | 0 failures |
| Sync test, every other course (1-4, 6, 7, 9, 10, 12, 13), 2-6 humans, 4,000 ticks; Big Air 9 with 1 human | 0 failures; new runs at 9, 10, 12, 13 and the solo 9 |
| Loopback (Linux: race server + 1 client, lat 65 jit 10; the server's bot rides the other slots): Big Air 6 humans, client slot 3, timer 120 s | 0 bad hashes (239 checked), 81 rollbacks; the client's corrected timeline equal to the server's to its last confirmed tick (7,193); the session's end at race tick 7,200 on both; 12 new runs |
| Loopback: Snow Jam 6 humans, slot 4, timer 120 s | 0 bad (239); equal to 7,193; the end at 7,200 on both |
| Loopback: R&B 3 humans, slot 2, the host's end at race tick 6,000 | 0 bad (199); equal to 5,993; the end at 6,000 on both |
| Loopback: The Junction 2 humans, slot 1, timer 120 s | 0 bad (239); equal to 7,193; the end at 7,200 on both; 5 new runs |
| The finish zones off, all 14 courses (2 humans, 18,000 ticks, plain) | where the bottom leads: 17.1 (Snow Jam to 18, CRA3 to 20; the trick courses and BRA2 nowhere) |
| Rendered (software back end, lockstep, 6 humans): Big Air and Snow Jam | ~/ssx/review/fc/: Big Air's gate row; the points top right at the finish (1,330); past the line; the next run at the gate with 0 points, the camera with the rider; Snow Jam's grid |
| freeride_check (the backcountry: hub / own / six; run 2 at a time, the third after) | PASS (own: 1 fence = 1 commit, 0 failures; six: 3 = 3, 0 failures) |
| Unchanged | classic_check identical at -O2 and -O0 (3,000 race ticks); elf_check: asm-only and hybrid byte-identical; net_selftest PASSED; override_check 0 findings (164 hooks); fmt_check 0 SHORT; trap_check 0; odr 0 outside the baseline; pun_check at the baseline; determinism audit 0 findings; layout_check OK; hub_stub --self-test OK |
| Builds | Linux -O2 and -O0, server, win32: link OK |
| Single-player Free Ride (Track Packs) | unchanged by construction: every FC path needs a descriptor free ride (`PcNetFreeRideOn`) at 0-13; a Track Packs course is location 22, outside it. Not run |
| Not run here (WSL interop down) | hub_check and the win32 exe's runs: main, after TB (17.5) |

### 17.5 Open

- The lobby rows (TB's table: kFreeRide on the 14 course rows, client and stub), the client's finish-zones fit at a
  course (17.3), and hub_check on a course: main, after TB and FC are merged (`hub_check --humans 3 --rules
  loc=0/event=freeride/session=120`, then `loc=8/...`; check_freeride checks the session's end).
- A pause-menu "Back to the start" (17.2): a rider's own restart mid-run, sent as an input bit.
- Riding on past a race course's bottom into the peak (Snow Jam, CRA3): Free Ride across a peak (MR, #24).
- The results list each rider's last run's points. The best run would need the run's points kept per rider: a
  follow-up if testers ask.

## 18. The Marathon runs online: Peak 1, Peak 2, All Peaks (round MR, 2026-12-09; fork issue #24)

The career's peak runs (16.4's plan, P1-P5) for 2-6 humans in a lobby: a Race (the time run, `cGMTimeHandler`,
mode 5, events 6 / 7 / 8) and a Jam or Showoff (the points run, `cGMPointHandler`, mode 6, events 9 / 10 / 11),
from the peak's backcountry top (14 / 15 / 16, path 0, no AI). Free Ride from the run's top is the backcountry's
Free Ride (14-16, unchanged). In the lobby's track browser they are the type "Marathon" (TB's track table, HUB.md
37): the cards Peak 1, Peak 2 and All Peaks, each under the peak it starts on.

### 18.1 What the game does (the decomp; measured offline)

- **The start:** `cGameModeMan::initGameMode(event)` as the game's restart of a peak event (`cOVTemplateDialog`):
  the handler's goal from the peak's tier (the profile's medals; the profiles are the boot's on every machine, so
  tier 0): Peak 1's clock 48,000 ticks (800 s), Peak 2's 68,400, All Peaks' 108,000; the Jams' limit 720 / 720 /
  2,100 s, their point targets unused online.
- **The route's path files:** `cAI::swaploadInjectedPathFile` takes, in the stations (17-21), UID 1 for a time run
  (and event 11) and UID 2 for a points run; elsewhere UID 0 (the course's own). The game keeps one path system
  (`gPaths`) and swaps it when its one rider's section loads. UID 2 exists only in stations A and D (the Jams' way to
  ASS1 and DSS2).
- **The finish:** `cRider::flagEventPathEvent` counts a finish line in modes 5 / 6 only at ASS1, DSS2, ESS3, ABA1,
  CBA2, EBA3, BHP1, CHP2, EHP3 or BRA2 (`bIsLastHeat` is 0 in both handlers; the path is 0). So Peak 1's Race ends at
  BRA2: ARA1's finish line counts for nothing and the rider rides on.
- **The route (measured, and the world scripts' gates):** Peak 1's Race 14 -> 17 (A) -> 0 (ARA1) -> 18 (B) -> 1
  (BRA2, the finish); Peak 1's Jam 14 -> 17 (UID 2) -> 5 (ASS1, the finish). Peak 2 and All Peaks: 15 -> 20 (D) -> 3
  (DRA4) and 16 -> 21 (E) -> 4 (ERA5) measured; past DRA4 and ERA5 the world's gate sections DRA4_A (to A) and
  ERA5_C (to C), CRA3_D (to D) lead on, so both Races end at BRA2 (the whole of Peak 1 after their own) [from the
  sections' names and their Section commands; not ridden].
- **The splits:** `cGMTimeHandler::riderCheckpointHit` splits for `Riders[0]` only, while the BE's location is a
  station (17-21). Online the BE's location stays at the start: no splits (18.4).

### 18.2 What was built (fork, round MR)

| Part | Where | What |
|---|---|---|
| The descriptor | pc/net/marathon.cpp `PcNetMarathonCheck` / `Submit` | path 0, mode 5 with events 6-8 or mode 6 with 9-11, the event's own start (14 + peak), ai 0, no mission, no `freeride`, heats 1; the handler from `initGameMode` |
| Each location's paths | hook `marathon_paths` (src/ai/ai.cpp, `swaploadInjectedPathFile`), `PcNetMarathonRider` (from hook `ai_rider`) | each file the game's rule accepts becomes its location's own path system; each rider rides its own location's (its approached location from its Section Load, as the game swaps on a load), re-attached with `initPath(0)` (the spawn hook bypassed); `gPaths` is the start's between riders |
| The unload | hook `marathon_paths_end` (src/main/gameload.cpp, `cGame::purge`) | the other systems purged, the game's own back in `gPaths` before its purge |
| The replay | hook `marathon_replay_paths` (src/ai/computer.cpp) | a frame's path ids carry the location: (location + 1) << 16 \| index |
| The world | pc/net/freeride.cpp `WorldOn` | Free Ride's per-rider union streaming, staged commits and fences, no missions / money / collectibles, for a Marathon run too; Free Ride's session (timer, finish zones, HUD) stays its own |
| The finish | hook `freeroam_finish` -> `PcNetMarathonFinish` | the game's rule on the rider's own location |
| The places | `PcNetMarathonEventFinish` (from `net_event_finish`) | when every rider is done (`cAI::isRaceFinished`): DNF last (AF's rule), then time ascending or points descending, by slot; Jam / Showoff through the format's `RankAll` (handler 7 joins handler 6 there) |
| The start | pc/net/format.cpp | riders 2-5 on EV's gate row beside the two spots; no countdown (the rollback ring from race tick 0, `PcNetFormatNoCountdown`) |
| Rollback | pc/net/rollback.cpp | the run's page (attachments, switches) rolled back; `kMaxRanges` 16 |
| The track table | pc/hub/hubtracks.cpp `kCourses` / `kTypes`, the stub's `COURSES` / `TYPE_EVENTS` | three Marathon rows (14 "Peak 1", 15 "Peak 2", 16 "All Peaks"; peaks 1-3) with Race, Jam, Showoff, Free Ride; the type's events: Race `peakrace`, Jam / Showoff `peakjam`, Free Ride the backcountry's `freeride` |
| The client | pc/hub/hub.h, hubrules.cpp, hublobby.cpp, hubload.cpp | `kPcHubEventMarathonRace` ("Marathon Race") and `kPcHubEventMarathonJam` ("Marathon", a trick event: "Marathon Jam" / "Marathon Showoff"); one heat (`PcHubRulesFit`; the Rules sheet hides Heats); the Rules' Location row lists each Free Ride location once (`FirstFreeRide`); the loading screen's label from the descriptor (mode 5; mode 6 with events 9-11) |
| The stub | tools/online/hub_stub.py | events `peakrace` / `peakjam` (EVENT_CODES; `event_codes`: the start's peak's event), path 0, heats 1, no `race_score`, the descriptor check (`descriptor_problem`, the server's own), presets `peak1race` `peak2race` `allpeaksrace` `peak1jam` `peak2jam` `allpeaksjam` `peak1showoff`; self-test checks (the tracks self-test: 20 rows agree) |
| Test aid | `SSX3_MARATHON_BOTS=1` (offline) | every other human slot rides the input bot |
| No career rewards | hook `marathon_rewards` (src/be/beintscore.cpp `cBEScoreInterface::processRiderRanking`, one host-only PC_HOOK line) | the career's grading of a human's place is skipped: no medal, prize, trophy or rival messages (a first place had been a gold, $5,000 and the career's rewards screen after the race, seen on the rendered run) |
| The results screen | hook `marathon_results` (src/fe/ovtemplatedialog.cpp `cOVStateManager_getResultsOverlay`, one host-only PC_HOOK line); pc/net/race.cpp `MarathonResults`, `PcHook_net_results_medals`; pc/net/format.cpp `PcNetFormatResultsRows` | the final standings (every rider, the network game's one choice, to the menus), not the career's peak challenge screen (one player's time against the goal; Transport, Restart and Quit, which an online race cannot take). The game fills modes 5 and 6 as a rival challenge: the race layer sets the network game's title, every rider's row, DNF rows, each human's medal in a time run (none for a did-not-finish) and hides the help line (as a 3-6 rider race's); a points run's rows, medals and outcome line are its format's (Jam, Showoff) |
| The results' names | hook `marathon_lineup` (src/main/gamemode.cpp `cGMTimeHandler::init`, `cGMPointHandler::init`, one host-only PC_HOOK line each) | the character table (`cGameModeMan::iCharacters`, `iCheatCharacters`) holds every rider's from the descriptor; the peak handlers write the one player's and leave the rest -1 (the results' other rows were blank). The hub's account names still replace the humans' (`net_results_name`) |
| The sky swap | pc/net/freeride.cpp (shared with Free Ride) | a world script's SkySwap (a station's gate) waits for the next section commit, made for it when none is pending: `cSectionMan::skySwap` unloaded the other skies at once, a fence at no commit, and a client's late correction from before it was past the ring (a desync at race tick 29,788 of a 6-rider loopback, at the gate into Peak 1's B station). Free Ride across the peaks had the same hole |

### 18.3 Tests

Linux -O2 unless said. Offline runs: lockstep, slot 0 the scripted ride (forward held, a jump every 5 s) or the
autopilot, every other human slot the input bot (`SSX3_MARATHON_BOTS=1`). Loopbacks: the race server and one client
(slot 0, the autopilot; SSX3_NET_SIM lat 130 jit 30), the server's bot on the other slots.

| Run | Result |
|---|---|
| Peak 1 Race, offline, 2 and 6 humans | route 14 -> 17 -> 0 -> 18 -> 1; 2 humans: rider 1 at BRA2's line at race tick 45,774, rider 0 DNF at the clock (48,000), places by time; 6: riders 4 and 3 at 44,946 and 46,716, the rest DNF last; ARA1's line logged "not the run's (the game's rule)" |
| Peak 1 Jam, offline, 6 humans, format jam | route 14 -> 17 (UID 2) -> 5 (ASS1's line ends the run); points 6,460 and 5,640, the rest DNF at 720 s; the Jam's pickups; places from the format's RankAll |
| Peak 2 and All Peaks Races, offline, 2 humans, to the clock (68,400 / 108,000) | 15 -> 20 -> 3 and 16 -> 21 -> 4 with their commits (101 / 106 blocks); then the test riders stay in DRA4's and ERA5's run-outs (the scripted one rides straight past the gate, the bot follows the course's own paths): both DNF, ranked. The rest of the route was not ridden (18.4) |
| Sync tests (K 8, every 2nd mispredicted), Peak 1 Race 2 and 6 humans (local slot 3), to 18,000 | 0 failures over 17,971 rollbacks, re-attachments inside rings included |
| Memory, 6 riders over the whole of Peak 1 | 161 of 384 blocks (estimate 176), the arena's high-water 84.3 MB; MEM1's largest six-location union (287) stays under 384 for runs spread over the mountain |
| Results shown (2 humans): the results 20 s, then the menus | no crash; "the run's path systems freed: 4 besides the game's own" |
| Loopback, Peak 1 Race, 6 humans (before the sky fix) | a desync at race tick 29,788 (the sky swap: 18.2); with `SSX3_NET_FORCE_ROLLBACK=lock` also at every commit (that test switch forces a rollback into a commit's lockstep, which a client never asks for: heats only) |
| Loopback, Peak 1 Race, 6 humans (the final build) | 0 bad hashes (1,610 checked), 12,339 rollbacks, none out of the ring, no desync; the sky swap at 29,786 committed at 29,819; the server's and the client's standings equal (rider 4 44,786, rider 3 46,484, 4 DNF); 5 commits, 161 of 384 blocks |
| Loopback, Peak 1 Jam, 2 humans, format jam | 0 bad hashes (1,108), 2,122 rollbacks, none out of the ring, no desync; route 14 -> 17 -> 5, the run's finish at ASS1's line (the server's bot at 25,083 with 0 points, the client's autopilot at 32,807 with 11,410); the standings equal on both |
| Loopback, Peak 1 Showoff, 2 humans | 0 bad hashes (1,108), no desync; the server's bot on AUTO (its score frozen at 0, no contact: the Showoff's rule), the client 11,410 at ASS1; the standings equal |
| Rendered, Peak 1 Race, 6 humans (software back end, a frame every 150; slot 0 the autopilot, the rest the input bot) | the loading screen's six players, the start, the HUD, the first section boundary (14 -> 17), the results: `~/ssx/review/mr/`. Seen there and fixed: the career's medal, $5,000 and rewards screen after the race (`marathon_rewards`), the peak challenge screen with Transport / Restart / Quit (`marathon_results`), the other rows' names blank (`marathon_lineup`). Now: "Multi Play Results", six named rows by time, 4 DNF, gold and silver by the first two, the one choice (Quit, to the menus) |
| Loopback, Peak 1 Jam, 2 humans, format jam (the final build) | PASS: 0 bad hashes (1,108), 2,112 rollbacks, none out of the ring, no desync; the standings equal; the line-up from the descriptor; event 9's results the final standings |
| Unchanged behaviour (final build) | classic_check identical at -O2 and -O0 (3,000 race ticks, 6 riders); freeride_check hub / own / six PASS (0 sync test failures); net_selftest; elf_check byte-identical; override_check (170 hooks), fmt_check, odr_check (baseline), trap_check 0 |

### 18.4 Open

- **Peak 2 and All Peaks end to end** (M, risk medium). **Closed (round MR2, 18.5):** both ridden to BRA2 by 6
  riders, offline and on loopback.
- **Splits** (S-M, low): the game splits for `Riders[0]` only, while the BE's location is a station; per-rider splits
  would need the stations' checkpoints per rider and a HUD line. Round MR2: not cheap, not done (18.5).
- **hub_check on Windows** (S): interop was down. Main: `hub_check --humans 2 --rules loc=14/event=peakrace` and
  `--rules loc=14/event=peakjam/format=jam` (the presets peak1race, peak1jam). Round MR2: the client's test rules
  (`--rules`) took the backcountry's row for these (its Free Ride); fixed (18.5). Main's Windows checks of Peak 1
  Race and Jam with 3 humans passed (2026-12-09).
- **The cards' names.** **Closed (round MR2, 18.5):** the game's own, "Peak 1", "Peak 2", "All Peak".
- **The results' track line.** **Closed (round MR2, 18.5):** "Peak 2 Race", "All Peak Jam", "Peak 1 Showoff".
- **The goal tier:** the clock is the career's easiest tier (the boot's profile on every machine); a lobby rule for
  the tier is a small follow-up. Round MR2: left (the test riders' margins: 18.5).

### 18.5 Peak 2 and All Peak end to end; the runs' names (round MR2, 2026-12-09; fork issue #24)

**Why the test riders stayed in DRA4's and ERA5's run-outs: the test bot.** Past a course's finish line that is not
the run's (DRA4, ERA5, CRA3, ARA1), the game stops switching the rider's AI and track paths
(`cRider::updateAIPath` / `updateTrackPath` switch only while `MinDistanceLeft` > 0), and the course's AI paths end at
the line: the input bot's target (`IntersectPos`, the AI paths' look-ahead) stayed in the finish area and the bot rode
circles there. Nothing blocks a human: each location's path file carries the run-out to the next station as a
track path (DRA4's track 10, ERA5's 8, CRA3's 7, the backcountries' gate paths), and the track paths chain end to
start (within 2,000 units) along both routes (measured from the path files). The bot now follows them (below).

**A real block, found on the way: the stations' Section gates are one-shot.** Each gate into a location is a pair
of instances that take turns (DBC2_D: instance 120's collide script hides itself, shows 148 and loads location 20;
148's hides itself, shows 120 and activates 20), made for the career's one rider. A rider close behind another
found the gate hidden and got no Load or Activate: in a Peak 2 run the second rider (350 ticks behind) kept the
backcountry as its location, rode station D on its paths and could never have its finish counted (Free Ride: its
sections left out of the union). Fixed for Free Ride and Marathon: the gate that ran a Section Load or Activate in a
collide script stays shown (its Hide node deleted, as ShowInstance does), so every rider gets its own Load and
Activate.

| Part | Where | What |
|---|---|---|
| The gates | pc/net/freeride.cpp `KeepGate` (from the Section hook) | a collide script's Section Load / Activate gate stays shown; logged once per rider and location ("stays shown for the other riders") |
| The bot past a line | pc/net/marathon.cpp `PcNetMarathonBotTarget`, pc/net/netglue.cpp `PcNetGlueBot` | in a Marathon run, past a line that is not the run's (`MinDistanceLeft` <= 0) or while stuck, the bot aims 2,500 units ahead on its location's nearest track path, on into the track path that starts at its end; a stuck bot (a hollow beside BRA2, a rail in DRA4) also jumps each second. The test autopilot, `SSX3_MARATHON_BOTS` and the race server's bot on an absent slot |
| The autopilot | pc/tracks/race.cpp `Autopilot` | drives the local slot's rider (`SSX3_RACE_SLOT`): it steered slot 3's rider by slot 0's position in a sync test |
| The names | pc/net/marathon.cpp `PcNetMarathonName` / `PcNetMarathonTitle`; pc/hub/hubtracks.cpp, the stub's `COURSES` | the game's own: its peak runs are "Peak 1 Race", "Peak 2 Race", "All Peak Race", "Peak 1 Jam" .. "All Peak Jam" (DATA/LOCALE kT_EventPk1Race .. kT_EventAllPeakJam; kT_Peak1name .. kT_Peak3name "Peak 1" .. "Peak 3"; no "All Peaks" string). The cards and the pop-out: "Peak 1", "Peak 2", "All Peak" (the table's titles) |
| The results | pc/net/race.cpp `MarathonResults` | the final standings' event line ("track_event") reads "Peak 2 Race", "All Peak Jam" or "Peak 1 Showoff" (it read "Happiness - Race") |
| The lobby's last match | pc/hub/hublobby.cpp | "Peak 2 Race" / "Peak 2 Jam" (Showoff keeps "title  -  Showoff: ...") |
| The loading and return screens | pc/hub/hubload.cpp `PcHubLoadTrackName`, hubreturn.cpp | the run's name without the hub's title (offline, a descriptor alone: it read "Happiness") |
| The test rules | pc/hub/hub.cpp `TestRules` | `event=` picks the location's row that runs the event: `loc=15/event=peakrace` took the backcountry's row (its Free Ride), as the stub's presets already did |

**The routes (measured, 6 riders).** Peak 2 Race 15 -> 20 (D) -> 3 (DRA4) -> 17 (A) -> 0 (ARA1) -> 18 (B) -> 1
(BRA2); All Peak Race 16 -> 21 (E) -> 4 (ERA5) -> 19 (C) -> 2 (CRA3) -> 20 -> 3 -> 17 -> 0 -> 18 -> 1. Peak 2 Jam
15 -> 20 (UID 2) -> 6 (Style Mile's line ends it); All Peak Jam (event 11, UID 1 as the game takes it) the Race's
route to BRA2.

**Splits: not done (not cheap).** `cGMTimeHandler::riderCheckpointHit` splits for `Riders[0]` while the BE's
location is a station: one checkpoint counter (`uiTrackProgress`) for the handler, the split the clock minus
`getPeakSplitTimePoints(event, tier, checkpoint)` on rider 0's metrix. Per-rider splits need a counter per rider in
the run's rolled-back page, the BE's location per rider and a HUD line per human: a round of its own.

**The goal tier: left.** The clocks (Peak 2 68,400 ticks, All Peak 108,000) end nobody's run early: the input bot
(no tricks, no shortcuts, its line the AI paths') finishes Peak 2 at 62,423-64,619 and All Peak at
96,258-103,385; a human who falls often can run out of clock, as in the career.

**Memory (6 riders, the whole route):** the section pool's high-water 326 of 384 blocks (estimate 366; lazy eviction
keeps what riders left) on All Peak, 223 (247) on Peak 2, 88 (97) on the Peak 2 Jam; the arena's high-water
87.5 MB.

**Tests** (Linux -O2, the final build unless said; offline runs as in 18.3: slot 0 the autopilot, the other human
slots the input bot):

| Run | Result |
|---|---|
| Peak 2 Race, offline, 2 riders (round MR's build + the gate fix and the bot) | both at BRA2's line: 62,423 and 62,781 of 68,400; before the gate fix rider 1 (350 ticks behind) stayed in station D on location 15 |
| Peak 2 Race, offline, 6 riders | 6 of 6 at BRA2, 62,772-64,619; before the stuck bot's jump one bot sat on a rail in DRA4 (motion state 4) to the clock |
| All Peak Race, offline, 6 riders | 6 of 6 at BRA2, 96,962-102,798 of 108,000 |
| Peak 2 Jam and All Peak Jam, offline, 6 riders, format jam (the -O0 build before the jump) | Peak 2: 15 -> 20 (UID 2) -> 6, all 6 at Style Mile's line by 25,448 (points 18,584-38,395); All Peak: the Race's route, all 6 at BRA2 by 109,763 of 126,000 |
| Sync tests (K 8, every 2nd mispredicted), Peak 2 and All Peak Race, 6 riders, local slot 3 (the autopilot), to the end | 0 failures over 64,553 and 102,645 rollbacks, across 8 and 15 section commits, 36 and 60 path switches; the places and times the same as the plain runs' to the tick |
| Loopback, Peak 2 Race, 6 humans (the race server, one client: slot 0, the autopilot, lat 130 jit 30; the server's bot on slots 1-5) | PASS: 0 bad hashes (2,290 checked), 21,527 rollbacks, none out of the ring, no desync; the server's and the client's standings equal; the server's 5 bots at BRA2 61,927-67,415; 8 commits, 223 of 384 blocks. The client's autopilot rode about 45% slower than offline from the start (the backcountry's own AI paths, before any of this round's code) and missed the clock at Snow Jam, as in round MR's Peak 1 loopback (4 DNF): see below |
| Loopback, All Peak Race, 6 humans (as above) | PASS: 0 bad hashes (3,610 checked), 31,487 rollbacks, none out of the ring, no desync; the standings equal; the server's 5 bots at BRA2 98,117-100,841; 15 commits, 326 of 384 blocks (estimate 366). The client's autopilot entered ERA5 at 20,356 and was still there at the clock |
| Loopback, Peak 2 Jam, 2 humans, format jam | PASS: 0 bad hashes (1,300 checked), 1,848 rollbacks, none out of the ring, no desync; the standings equal; route 15 -> 20 -> 6, both at Style Mile's line (the server's bot at 24,013 with 0 points, the client's autopilot at 38,579 with 11,831) |
| Loopback, Peak 1 Race, 6 humans (unchanged check) | PASS: 0 bad hashes (1,610 checked), 13,887 rollbacks, none out of the ring, no desync; the standings equal; the server's 5 bots at BRA2 42,722-43,329 (round MR's build: 2 finished); the client's autopilot DNF in station A |
| Rendered, Peak 2 and All Peak Race, 2 riders (software back end, a frame every 150) | the loading screen names the run ("Peak 2"), the start, a section boundary (DRA4 -> station A; ERA5 -> station C), the finish at BRA2 (17:20; 26:59), the results' line "Peak 2 Race" / "All Peak Race": `~/ssx/review/mr2/` |
| Unchanged behaviour (the final build) | classic_check identical at -O0 and -O2 (3,000 race ticks); freeride_check hub / own / six PASS (0 sync test failures; the gates kept for every rider); net_selftest PASSED; elf_check byte-identical; override_check (26 overrides, 170 hooks), fmt_check, trap_check, odr_check clean; hub_stub --self-test (the table, "All Peak"); Linux, server and win32 builds link |

**Open (round MR2):**
- **The client's autopilot over the network** (the dev switch `SSX3_TRACK_AUTOPILOT` on a loopback client) rides far
  slower than the same bot offline, in a sync test or as the server's bot: Peak 2 about 45% slower from the start, All
  Peak stalled in ERA5, Peak 1 short of the clock (round MR's Peak 1 loopback the same). The server and the client
  agree (0 bad hashes), and the sync tests' autopilot (rollbacks every frame, mispredictions) rides as fast as offline,
  so a likely cause is the pad's sample tick against the client's lead; not looked into. The friends' test (PLAYTEST
  55 item 3) shows whether a human client's rider is affected.
- **Windows hub_check for Peak 2 and All Peak** (main): the stub's presets peak2race and allpeaksrace, or
  `--rules loc=15/event=peakrace` and `--rules loc=16/event=peakrace` (the client's test rules: they need this round's
  TestRules fix, without which loc=N/event=peakrace set up the backcountry's Free Ride; the presets were right).
- Splits and a lobby rule for the goal tier (above).

### 18.6 The run's world as each player sees it (round MW, 2026-12-09; fork issues #28, #29, #31)

The user's first 3-player All Peak Race (2026-12-09) showed three faults: the career's peak 3 story movie at the load
(on the machines with movies on), Big Challenge gates, objects and their icons along the run, and one rider's sky
(and Intimidator's thunder) on every screen.

**What the game does (the decomp):**
- **The story movie (#28).** `cGFTrackStartState_preloadInit` sets `mPlayFirstTimeBCVideo` on the career's path (0)
  at a peak's top (14-16) when the profile has not been there (`cBENewPlayerInterface::isFirstTimeOnTrack`): online
  that is the boot profile, always. `preloadUpdate` then adds the peak's video (NIS video category 29, 30 or 31; peak
  3's is data/movies/EBC3ws.mpc) before the helicopter opening's scripts (script categories 0 and 1 at peak 1, 16
  and 17 at peaks 2 and 3), and `gainFocus` plays the list. Every Marathon run and Free Ride on the backcountry start
  there; races, trick events and Free Ride on a course (locations 0-13) never add a video (the only video adds).
- **The Big Challenges (#29).** Each mission record of a section (`tWScriptMissionData`) carries a world-update
  script (`MissionScriptId[3]`) that sets the mission's objects as the career stands. `cWScriptMan::updateWorld` runs
  them for every loaded section at a location's start (`setupMissions` from `cGFTrackStartState::loseFocus`, every
  game path and mode) and around a mission's start or end. With every mission query answering 0 (`freeroam_mission`)
  they hide the gates, the icons and the challenges' objects (ERA5's first mission: 44 objects and its icons). The
  multi-rider world loads the sections past the start by its commits, and round FS1 ran only their global scripts
  there: the Big Challenges of every section past the start stayed in the world.
- **The sky (#31).** A gate's world script SkySwap (Section command 5) triggers `cSectionMan::skySwap`: it unloads
  every sky section but the newest loaded and points the one sky box (`cGame::SkyBox`) at it. In the multi-rider
  world the newest loaded sky is any rider's: the first rider through a gate swapped every screen's sky (round MR's
  wait for a commit kept the machines in step, not their screens apart). Only the sky box's own render and `skySwap`
  read it.
- **Lightning (#31).** DRA4's (Intimidator) and EBA3's world scripts call Lightning after an `AIRandom` draw (below
  66): `LightningFunc` flashes the screen and brings the thunder (`DoLightningFlash`) for any human rider.
- **Already one per screen:** fog, the screen tint, the weather and the world painter's lighting (per camera:
  `cVisualEffectsMan::commonUpdate`), the camera shake (`CameraShakeFunc`: the local riders' cameras), world sounds
  (played at their instances, heard from the camera), the audio world painter (ambience, music triggers:
  `cSSXAudio::UpdateAudioWorldPainter`, views 0 and 1 only: another machine's rider has view -2).

**What was built (fork, round MW):**

| Part | Where | What |
|---|---|---|
| No story movie | hook `story_movie` (src/main/gamestate.cpp `cGFTrackStartState_preloadUpdate`, two host-only lines); pc/net/viewer.cpp | in a descriptor race the peak's video stays out of the intro's NIS list; the helicopter opening (its scripts) plays as before |
| The Big Challenges out | pc/net/freeride.cpp `RunMissionWorldScripts` (from `RunSectionScripts`) | after a commit's sections' global scripts, their missions' world-update scripts, as `updateWorld` runs them (a fresh 8-entry local table each, the local mission's skipped), for the commit's new sections only (the game's own updateWorld runs every loaded section's again); logged as "N missions' world updates" |
| Each rider's sky | pc/net/freeride.cpp `PcHook_freeroam_section`, `sSim.sky[]` | a rider's SkySwap sets that rider's sky: the command's location (the start's before one); simulation state in the rolled-back page; no commit for it (MR's wait removed) |
| No sky unload | hook `sky_swap` (src/main/game.cpp `cSectionMan::skySwap`, one host-only line) | in the multi-rider world the game's swap unloads no sky and sets no sky box (its flags clear as the game's); every sky stays loaded (the commits never evict one: `Kept`) |
| The shown rider's sky | hook `sky_view` (src/main/ssxapp.cpp `cGame::render`, before view 0's sky box) | the sky box points at the shown rider's sky (its location's sky section, once loaded; until then, or for a location with no sky, the last one stays); presentation only |
| The shown rider | pc/net/viewer.cpp `PcNetViewRider` | the watched rider while spectating, else the local slot's; -1 on the dedicated server |
| Lightning | hook `world_flash` (src/seg/seg_1FBE38.cpp `LightningFunc`, one host-only line) | in a descriptor race the flash and its thunder only where the script's rider is shown |
| Every rider's SkySwap | pc/net/freeride.cpp `KeepGate` (round MR2's) | a SkySwap gate's collide script hides the gate (one-shot, for the career's one rider): it stays shown, as a Load or Activate gate does, so every rider through it gets the sky (before, only the first rider's swap ran: Peak 1's B gate measured) |

**Tests** (Linux -O2 unless said; offline runs lockstep, slot 0 the autopilot, the other humans the input bot):

| Run | Result |
|---|---|
| All Peak Race, 3 humans, movies on, to race tick 24,000 (before / after) | before: data/movies/EBC3ws.mpc played (928 frames) before the loading screen; after: "location 16's career story movie left out of the intro (online)", the loading screen, then the helicopter opening (frames: ~/ssx/review/mw/movie_*) |
| The commits' missions (All Peak Race, 6 humans, whole run) | world updates run for ERA5 (4 missions), CRA3 (5), DRA4 (5), ARA1 (10), BRA2 (8); the stations' sections have none |
| Rendered, All Peak Race, 3 humans, ERA5 (before / after) | before: up to 10 of ERA5's mission objects drawn in a frame (a Big Challenge gate beside the course: two posts and a beam); after: 1-4 (those the scripts keep), the gate gone (~/ssx/review/mw/bc_*) |
| Peak 1 Race, 3 humans, to race tick 28,100 | the B station's SkySwap for each rider: rider 2 at AI tick 27,604, rider 0 27,746, rider 1 27,867 (before the KeepGate fix only rider 2's ran); rider 0's machine switched its sky at 27,746; the same run spectating rider 1 from 27,200 switched at 27,867. The two runs' simulations identical (every state-hash field but `rand.bx`, the presentation stream) |
| Rendered, All Peak Race, 6 humans, to race tick 33,100 | SkySwaps into station C's area between AI ticks 30,490 and 31,829, rider 4's at 34,396. At race tick 33,000 rider 0's machine draws station C's sunset sky (world section 26), the same run spectating rider 4 from 32,100 draws peak 3's night sky (section 47) (~/ssx/review/mw/sky_*) |
| Sync test (K 8, every 2nd mispredicted), All Peak Race, 6 humans, local slot 3, whole run | 0 failures over 102,872 rollbacks; every rider finished (94,031 to 102,962) |
| Peak 2 Race, 3 humans, to race tick 40,000 (the final build: the hook logs its decision) | Intimidator's lightning between AI ticks 26,291 and 28,262: rider 0's three shown on rider 0's machine, rider 2's five not shown there (rider 1's AIRandom draws gave none) |
| Loopback, All Peak Race, 3 humans (the race server and one client, SSX3_NET_SIM lat 130 jit 30; the server's bot on slots 1-2) | PASS: 0 bad hashes (3,610 checked), 14,564 rollbacks, none out of the ring, no desync; the standings equal on both (riders 1 and 2 at BRA2's line at 94,507 and 96,805; the client's autopilot DNF in station E: the test rider over the network, as in round MR2) |
| Unchanged behaviour | freeride_check hub / own / six PASS (0 sync test failures; six's commit of five locations ran 32 missions' world updates); classic_check identical at -O2 and -O0 (3,000 race ticks); net_selftest PASSED; elf_check byte-identical; override_check (174 hooks), fmt_check, trap_check 0, odr_check (baseline) |

**Open:**
- **The music and ambience while spectating** (S, risk low): the audio world painter and its music triggers follow
  the audio's focus rider, the local human (`cSSXAudio::GetFocusRider`), also while this machine watches another
  rider; following the watched one means moving the focus (round SP's area, spectating).
- **A rider that misses a SkySwap gate** keeps its last sky until the next one (the game's own rule for its one
  rider); the sky follows SkySwap, not the rider's location.
- **Lightning not rendered:** the flash is checked by the log (the hook's decisions), not by a frame.

### 18.7 The Marathon's HUD and results (round MH, 2026-12-09; fork issues #32-#36, #38)

The user's first All Peak Race with friends (0.4.0-alpha) showed six problems: the career's clock ended a run that
was going well, the HUD counted down instead of up, the places went wrong between courses, the career's progress bar
was missing, the return screen listed points, and the gaps past a minute read "95.40".

| Issue | Where | What |
|---|---|---|
| #32 the clocks | pc/net/marathon.cpp `PcHook_marathon_lineup`; tools/online/ssx3hub/courses.py `MARATHON_CLOCK`, `Race.limit_minutes` | a Race's clock is a server shutoff, not the career's goal: Peak 1 30 min, Peak 2 45, All Peak 60 (108,000 / 162,000 / 216,000 ticks; the career's easiest tier gave 13:20, 19:00, 30:00). The handler's `uiTimeToBeat` and `cGameModeMan::uiTimeLimit` both: a finish inside it is the event's, a rider still riding at it is DNF (the game's rule, `cRider::updateFinishTest`). Logged "the run's clock". Jam and Showoff keep their event's clock (12, 12, 35 min). The race server's limit is each run's clock + 10 min (Peak 1 Race 40, Peak 2 55, All Peak 70; the Jams 22, 22, 45), not a flat 45 |
| #33 the stopwatch | pc/net/marathon.cpp `PcNetMarathonHudClock` (from freeride.cpp's `freeroam_hud_clock`) | a Race's HUD clock is the race's own (`EventTimerTick`, the time since the start, as a course race shows it); the limit is not shown and the countdown's warning (the last 10 s flashing) is off. The countdown beeps stay the game's (`net_sound_clock`). Jam and Showoff: unchanged |
| #35 the return screen | pc/hub/hubreturn.cpp `Result` | a Marathon Race is a race: each rider's time (m:ss.cc), DNF for a rider who did not finish (it listed the finish ticks as points) |
| #38 Show gaps | pc/hub/hublobby.cpp (the last match's card) | a gap past a minute reads +m:ss.cc ("+1:37.36"), as the times; under a minute +s.cc as before. The only gaps the game and the hub show (the in-game results list times, no gaps) |
| #34 the places | pc/net/marathon.cpp `PcHook_marathon_rank` (hook `marathon_rank` in `cAI::UpdateRankingPlacement`, src/ai/computer.cpp) | a Race's places follow each rider's progress along the whole run (below), not its distance left on its own location's paths; the game's hysteresis kept (20 units a place); a rider past the run's finish ahead of everyone still riding, by finish tick; a DNF by its progress. The results' order stays the game's (by time, `RankAll`). Simulation state: the progress is in the run's rolled-back page (`Sim::progress`) |
| #36 the progress bar | pc/net/marathon.cpp `PcHook_marathon_radar` (hook `marathon_radar` in `cOVStateHUD1P::onUpdate`, after `updateRadarRiders`); `PcNetMarathonHud` sets the HUD's tracker flag (0x40) | the course-progress tracker on the left of a race's HUD (`cHUDRadar`, the career's bar: a 10,000-unit window around the viewer, the riders in it as markers, those beyond as arrows at its ends, tinted by slot; the viewer's "N%") over the whole run: a run's own course data (two nodes, the start and the finish markers, the run's length), each rider at its progress. Presentation only. Race, Jam and Showoff |

**Why the places went wrong.** The game ranks by `getDistanceLeft()` (`mDistToFinish`), which each location measures
on its own track paths: a station's run from 128,693 down to 0, a course's from about 400,000. A rider in a station
compared its station distance with another rider's course distance. Past a course's finish line that is not the
run's (Snow Jam, Intimidator, Gravitude, Ruthless Ridge), the game stops switching the rider's track path
(`MinDistanceLeft` <= 0): its distance froze at the finish track's end (negative) through the run-out, and after a
re-attachment it stayed the new location's start point's until the rider reached that track path. So a rider in a
run-out read as far ahead of everyone, and the order flipped at each section change.

**The measure (the run's progress, units from the top).** Made from the run's path files, a pure function of them
(the same on every machine; floats with + - * / and compares only):
- **Each run's locations in order** (18.5's routes; the Jams of Peak 1 and 2 end at ASS1 and DSS2 by the stations'
  UID 2).
- **Each location** (once its path system is here): the finish track (the one with `PE_FinishLine`), the run-out
  track (the one whose start is within 2,000 units of the finish track's end), and where the next location's paths
  begin: a course's finish track's end, a station's gate end (the track path ending lowest: distance 0).
- **A rider's distance left on a location:** the nearest point of the location's track paths (the run-out's and
  those with no distance, base -1, left out), BaseDistanceLeft less the distance along. No hint and no track path of
  the rider's: the same wherever it came from.
- **Offsets:** the first location's is its largest distance left (progress 0 at the top); each next one continues
  the one before at the point its paths begin (its distance left there). Made once both are here.
- **Progress** = the offset less the distance left; past a course's finish track's end (the run-out, before the next
  station's paths take the rider) plus the distance along the run-out's track path.
- The runs' lengths (the progress at the last line): Peak 1 Race 1,283,782, Peak 2 1,881,168, All Peak 2,845,331;
  Peak 1 Jam 682,972, Peak 2 Jam 702,628, All Peak Jam the Race's. The bar uses a table of them until the last
  location's offset is made (logged "the run's length: N (the progress bar's table: N)": they agree).

The offsets agree between the runs (Peak 2's DRA4 -> station A -> ARA1 steps equal All Peak's and Peak 1's), and at a
section change the switching rider's progress moves by -485 .. +321 units (the last places are up to 6 ticks old;
a station's paths begin about 300 units from the course's end). Logged at every section change: "rider R's section
change (its progress at the last places P): places and progress: 0: place N, location L, P; ...".

**Tests** (Linux -O2; offline runs as in 18.3: slot 0 the autopilot, the other human slots the input bot):

| Run | Result |
|---|---|
| Peak 1, Peak 2, All Peak Race, offline, 6 humans | Peak 1: route 14 -> 17 -> 0 -> 18 -> 1, all 6 at BRA2 42,671-45,352 of 108,000; Peak 2: 6 of 6 at BRA2 62,772-64,619 (36 section changes); All Peak: 6 of 6 at BRA2 96,962-102,798 (60). Each rider's progress never drops more than 500 units between section changes; at each change the places are the riders' progress order (a script checks both); the results by time as before (the finish order and places equal round MR2's runs) |
| Peak 1, Peak 2, All Peak Jam, offline, 6 humans | Peak 1 Jam 14 -> 17 -> 5, Peak 2 Jam 15 -> 20 -> 6, All Peak Jam the Race's route: all 6 at the last line; the clocks unchanged (the Jams' handler); the runs' lengths logged equal to the table |
| Sync tests (K 8, every 2nd mispredicted), Peak 2 and All Peak Race, 6 humans, local slot 3, whole runs | 0 failures over 64,553 and 102,645 rollbacks (whole runs, every rider at BRA2); the section-change lines (places and progress) and the finish ticks identical to the plain runs' |
| Loopback, Peak 2 Race, 6 humans (the race server and one client, slot 0, the autopilot; lat 130 jit 30) | PASS: 0 bad hashes (3,227 checked), 21,654 rollbacks, none out of the ring, no desync; the server's and the client's standings equal. The client's autopilot (round MR2's slow network autopilot) finished at 96,391: past the old clock (68,400), inside the new one; the server's 5 bots 61,927-67,415. 36 section changes on the server: progress never back more than 44 units between them, the places its order; the client's lines the same (35: one change came first in a re-simulation, not logged). The client rendered: the stopwatch and the bar online |
| Loopback, All Peak Race, 6 humans | PASS: 0 bad hashes (7,210 checked), 31,532 rollbacks, none out of the ring, no desync; the standings equal. The server's 5 bots at BRA2 98,117-100,841; the client's autopilot stalled in ERA5's finish area (round MR2's network autopilot) and rode to the clock: DNF at race tick 216,001 (60 min), last. 52 section changes, the same lines on both; progress never back more than 125 units. The client's frame at 00:39:06 (past the old 30:00) is in the review folder |
| The hub's JSON | The stub's standings rows (its race.results JSON, `Race.standings` on the race servers' logs): Peak 2 `time_ms` 1,033,148 .. 1,608,123 (17:13.14 .. 26:48.12), All Peak 1,636,918 .. 1,682,364 and the client's row `finished` false, `time_ms` -1 (DNF). The lobby's Show gaps for them: +40.19 .. +1:31.55, +9:34.97 (Peak 2), +10.41 .. +45.44 and DNF (All Peak). The return screen: times (frames) |
| Frames (`~/ssx/review/mh/`) | Peak 2 Race, 3 riders offline, rendered (software back end): the HUD's stopwatch (00:08:49 counting up) and the bar (50%, the riders ahead and behind as the tracker's arrows and tags), the place in DRA4's run-out (2nd of 3 at 47%: the rider ahead already in station A's paths), the game's results (times), the return screen's times (17:09.06, 17:35.17, 17:58.66: it listed points); the lobby's last match with Show gaps past a minute (+47.30, +1:34.60, +2:21.90, +3:09.20; the fake back end's made-up results, gap:47.3) |
| Unchanged behaviour | classic_check identical at -O0 and -O2 (3,000 race ticks); net_selftest PASSED; elf_check byte-identical (the one `PC_HOOK` line in src/ai/computer.cpp is `((void)0)` on the PS2); override_check (26 overrides, 172 hooks, 0 findings), fmt_check (0 SHORT), trap_check 0, odr_check (0 outside the baseline); hub_stub --self-test OK (the new check: Peak 2 Race 55 min, Peak 2 Jam 22, every run has its clock); Linux, server and win32 builds link |

**Open (round MH):**
- **Two clocks' rates** (S, low; not this round's): the game's results divide the finish ticks by 60 (17:08 on the
  frames' Peak 2 run), the hub, the return screen and the lobby multiply them by 1001/60 ms (17:09.06): about 1 s
  apart on Peak 2, 2 s on All Peak. The same for every race online; one rule for both would be a small change.
- **The bar is the game's tracker:** a 10,000-unit window around the viewer (riders further away are arrows at its
  ends, tinted by slot), with the whole run's percentage under it, as in the career. A strip of the whole run with
  every rider on it would be a change to `cHUDRadar_renderTracker` (asm today) or a pc/ui overlay.
- **Splits** (unchanged: 18.5) and a lobby rule for the clock (now the run's length is enough for anyone who keeps
  riding, the rule is less needed).
- **Windows hub_check** for Peak 2 and All Peak Race (main), and the friends' test (PLAYTEST 57).

### 18.8 The transitions: each view its rider's sections (round MST, 2026-12-15; fork issues #96, #63)

The user's 0.8.2 play: a neighbouring course's terrain showed where the courses overlap, worst on All Peaks' station
C before Ruthless Ridge (#96), and the transitions still stuttered (#63, measured by round MA: RESIDENCY.md 8). Both
come from the multi-rider world's commits (18.6). RESIDENCY.md 9 has the causes and measurements.
- **Each view its rider's sections (#96, fork).** View 0 draws the sections the shown rider's career would draw: its
  location's, and in a transition only what its location shares with the next (hooks `view_sections` /
  `view_sections_end` in `cGame::render`; presentation only, the state hashes identical).
- **The route at the start (#63): built, measured, withdrawn.** Loading a run's whole route at the load barrier
  removed every stall in the run (Peak 1, Peak 2, All Peaks: 0 gaps over 20 ms, from 4, 6 and 10), but resident
  sections collide whatever their state, and on Peak 1 Happiness's run-out overlaps station A's terrain before the
  career loads it: a rider got stuck there. Per-rider collision (the terrain queries skip sections outside the
  rider's career set) comes first; it would also close the same overlap for a rider trailing the leader today.

## 19. The pause menu at an event's end, rumble, Jam's take bursts (round PM, 2026-12-09; fork issues #46, #44, #39)

### 19.1 An event's end with the pause menu open (#46)

- **The bug** (reproduced: a 2-heat Big Air Jam loopback, `SSX3_PAUSE_AT=1500` presses START at race tick 1500, the
  menu stays open): heat 1 ended at 2575 under the menu; online the menu keeps the race running under it (its pause
  flags are the state's below), but the finish line's state left the menu's UI state, the PDA template and the pause
  stack in place, so heat 2 started with them: the client fell behind ("the server's bot drives our rider from tick
  2605 (we are at 2577)") and RECONNECTING.
- **The fix** (pc/net/pause.cpp; hook `net_finish_unpause`, the first line of cGFFinishlineState::gainFocus): online,
  at the finish line (an event's end or a heat's) an open pause menu is closed first as the game's Return closes it:
  its UI states popped (cUIStateStack::pop), the PDA template removed, the pause stack's menu entry popped and its
  flags reloaded (`PcNetPauseForceClose`, logged "[net] pause: a heat's end with the pause menu open: the menu closed
  first (UI states 1, PDA 1, pause stack 1 -> 0, flags 0; game state 5, race tick 2574)"). After the event's end no
  menu opens (pause_hold: "no menu after the event's end"; the results, the heat card and the next heat's load).
  The host's End Match and the server's end of a session leave the race the way the menu's own Quit does
  (PcRaceLeave -> cGame::exit purges the menu with the race).
- **Tests (Linux -O2 loopback, 2 processes):** the 2-heat Jam paused in heat 1: the menu closed at heat 1's end, heat
  2 rode to its end (5035), 181 hashes checked, 0 bad, both exits 0. A 1-heat Jam paused at 2000: the menu closed at
  the end (2554), the results 8 s, then the menus. The host's end (`end 2000`) with the menu open since 1500: back to
  the menus ("the match was ended by the host"), exits 0.

### 19.2 Rumble after a race (#44)

- **The bug:** the game sets the motors every tick while a player rides (cPlayer::vibrationUpdate ->
  updatePadVibration -> cPCPadDevice::setActuator); when the race ends or a menu takes over, nothing sets them again,
  so a match ended mid-vibration left the pad rumbling.
- **The fix** (host/plat/input.c, the platform layer; the game unchanged): a lease. The levels the game sets are kept;
  each of the player's pad samples (a vblank) ages them, and 12 samples (about 200 ms) without a set turn the motors
  off ("[input] rumble: player 1's motors stopped: the game has not driven them for 12 vblanks"). pc/controls.cpp's
  test buzz (Controller Settings) renews its level each update, so it lasts as long as before and stops when the menu
  is left. Every state change that stops the game driving the motors (an event's end, the host's end, the menus, the
  pause menu offline) is covered, online and offline; classic = 1 too (output only, no game state).

### 19.3 Jam's take bursts (#39)

- **The bug:** a pickup's collide script plays a particle burst (`AddParticle` on the pickup's move node: a
  cParticleModifier). Round JP's Jam takes run the script for the taker with only its effect and drop every other call
  (13.2), so a Jam take had no burst.
- **The fix** (pc/net/jampickups.cpp): during a take, `AddParticle` (gLunoCFunctions 25) builds AddParticleFunc's
  parameter block (its defaults, each argument stored by its field type, LifeR at most Life) and, for the shown
  rider's take only (the local rider, or the watched one while spectating), starts an emitter in host memory at the
  take's place (the flight's end), set up as cParticleModifier sets its cStaticEmitter up (with this file's seeds in
  place of BXrand's), stepped 1/60 s on first-run ticks and drawn after the game's particles (hook
  track_particles_render) with cStaticEmitter::render1 (the game's effect texture, blend and culling). Another
  rider's take draws nothing on this screen. Nothing of it is in the rollback set; a take re-simulated within 2 s of
  one already shown is not shown again, and a take first seen in a re-simulation (a remote rider's) is shown then.
- **Tests:** see 19.4.

### 19.4 Tests (Linux -O2 loopbacks: a race server and one client, slot 1 on the server's bot)

- **#46:** 19.1's three runs.
- **#39, Slopestyle 5 Jam** (the client's P1 from a pad file): 394 hashes checked, 0 bad, exits 0; P1's takes at AI
  ticks 520 (x2, in the air off a rail: 56 particles, texture 24, 0.5 s) and 1051 (46 particles) burst ("[jam] burst:
  slot 0's take of pickup 0x7810b at AI tick 520: 56 particles, texture 24, ..."); P2's three takes burst nothing on
  P1's screen ("bursts: 3 shown, 3 not"). Frames (the software back end, every 3rd): the green burst around P1 at the
  x2's take, gone 0.5 s later. The same ride with the game's own rule (a format-less Slopestyle of 2: the shared
  pickup, the game's AddParticle; 80 hashes, 0 bad): the same green burst at the same frames (the icon's flight,
  then the burst at the rider, 3 frames later than the Jam's, as the game's node reaches the rider after its flight).
- **#44:** the host's end (`end T`) of the Slopestyle 5 Jam, the client back at the menus: at T = 700 the motors
  were on at the leave: "[input] rumble: player 1's motors stopped: the game has not driven them for 12 vblanks"
  (the exit's count: 343 motor sets above 0, 1 lease ended); at T = 380 and 520 they were already off (0 leases).
- **#49:** a race descriptor as the stub writes it with AI riders off (`ai 0`, `riders 2`, `humans 2`; the stub's
  self-test checks it from the lobby's rules) at Race location 1: "race 1 line-up (rider: character): 0: 5; 1: 1; no
  AI riders", 79 hashes checked, 0 bad.
- **Gates:** classic identical at -O2 and -O0 (3,000 race ticks); net_selftest PASSED; elf_check: the plain build's
  checksum OK and the hybrid build byte-identical (src/ has one host-only PC_HOOK line more); trap 0 (-O2, -O0), odr 5
  (0 outside the baseline of 9); fmt_check 0 SHORT; override_check 0 findings (177 hooks); pun_check --count 91 283 55
  0 1 (the baseline); hub_stub --self-test OK; the host builds (Linux -O2 / -O0, win32 -O2) link.

## 20. The online events' openings (round IS, 2026-12-10; fork issue #48)

The user's ask: an in-engine opening (the camera sequence before the start, as the All Peak runs play the career's
helicopter arrival) for as many online events as possible, chiefly the trick events and the backcountry's. Host-only
(pc/net/intro.cpp, two PC_HOOK lines in src); no protocol or descriptor change; races, heats after the first, Free
Ride, the imported tracks (22) and classic unchanged.

### 20.1 What the game has (the disc's script tables; the decomp)

Each location's in-game scripts (NIS) are listed by category in its script filter table (`scfilter<location>.dat` in
the disc's SCRIPTS archive; `eSSXScriptCategory`, include/scripter/nislist.h). Read for every location (a script of
ours, run on the user's disc; no disc bytes kept):

| Locations | Start categories | Scripts | Online before this round |
|---|---|---|---|
| Races (0-4) | establish 2, entrance 3, gate 4, frame 5 | the course's establishing shot (ra_sga_<course>), eight approaches, the fly-by past the riders at the gate (ra_sgb_var1 / var2), the start's held shot (ra_sgb_static) | the fly-by and the start shot (the quick event's) |
| Trick courses (5-13) | establish 2, entrance 3, frame 5 (no gate) | the course's own establishing shot (ss_sga_ass1, ba_sga_cba2, hp_sga_ehp3, ...), the approach (sga_approach1-4 and their fast variants: one rider rides into the start), the start shot (sgb_static) | the start shot only: the network list asks for a gate script, which a trick course has none of |
| Backcountry (14-16) | none of 2-5; 16 helicopter arrival, 17 its unload (Peak 1 also 0 / 1, the first visit's pair) | <peak>_heli_arr, then heli_arrb_<character> (the character of the script's Player0 role: the drop) | path 2 (Race, Backcountry Jam / Showoff): nothing; path 0 (Free Ride, the Marathon): the helicopter (the boot profile's first visit), Free Ride's skipped by round FR (14.3) |

How the game queues them:
- **An event's start:** `cSSXScriptEngine::AppendStartSequence(InitEvent)` queues NIS list 0 from
  `kpFlyInScriptSequenceTable[game path]`: the career's {establish, entrance, frame}, Single Event's and Multi Play's
  {gate, frame}; the 2003 network game's {gate} (descriptor races are not the network game: path 2's list). Each entry's
  control bits: bit 0 skippable (the "Press X to skip" prompt), bit 1 a skip passes it. A category's script is the
  least played (play counts reset at each load by the race layer), then `BXrand` among equals (the cast on the race's
  own stream online, hook `script_cast`). The start's state (`kGFSM_EventStart`) waits until list 0 reaches its frame
  script.
- **The backcountry's arrival:** `cGFTrackStartState::preloadInit` sets `mPlayFirstTimeBCVideo` on path 0 at 14-16
  when the profile has not been to the peak; `preloadUpdate` then queues NIS list 1 (the career's video, kept out
  online by hook `story_movie`, then categories 16 / 17, at Peak 1 0 / 1) and holds the load about 180 ticks;
  `gainFocus` plays list 1. About 918 ticks; the rider of Player0's role (rider 0) drops; the event then starts from
  its own start (the restart puts the riders at the gate).
- **Heats:** a heat after the first starts through `RestartEvent` (`AppendStartSequence(RestartEvent)`: the start
  shot only).

### 20.2 What was built (fork, round IS)

| Part | Where | What |
|---|---|---|
| The trick events' opening | hook `start_sequence` (src/scripter/ssxscriptengine.cpp `AppendStartSequence`, one host-only PC_HOOK line); pc/net/intro.cpp `PcHook_start_sequence` | a descriptor race on path 2 at 5-13 (Slopestyle, Big Air, Super Pipe; Jam and Showoff; any number of riders), at its first start: the career's list with the establishing shot skippable too, {2 establish, 3 entrance, 5 frame} with control bits {3, 3, 0}: the course's establishing shot, the approach, the start shot with every rider at the gate. About 8.5 s (510 pre-race ticks; before, 4) |
| The backcountry's opening | hook `track_intro` (src/main/gamestate.cpp `cGFTrackStartState::preloadInit`, one host-only PC_HOOK line); `PcHook_track_intro` | a descriptor race at 14-16 but a free ride, any path: `mPlayFirstTimeBCVideo` set, so the helicopter's arrival plays on every machine from the descriptor alone (the Race and Backcountry Jam / Showoff on path 2 gain it; the Marathon had it from the boot profile). About 15 s (918 ticks of the track start), then the event's own start at its gate |
| The skip | pc/net/prerace.cpp `PcPreRaceLoadFrame` | Cross skips the opening while it plays: the event start's pre-race as before, and now the track start's NIS too (the helicopter: path 2's AI is not in its pre-race states there, so the pre-race tick count stays 0). Fade, then the rest unseen at up to 32 times real time; presentation only |
| Free Ride | pc/net/intro.cpp (`d.fr.on`) | unchanged: round FR's start (the helicopter runs unseen at its first pre-race tick, 14.3; fork issue #12): 20.4 |
| The log | pc/net/race.cpp | `opening: ...` at the load; the countdown's line adds the ticks since the load's first tick (the helicopter is not in the pre-race count): `countdown: after N ticks of the pre-race (M since the load's first tick)` |
| Test switch | `SSX3_NET_INTRO=0` | the game's own openings, as before |

### 20.3 Tests

Linux -O2. Rendered: offline lockstep descriptor races, the software renderer, a frame every 30 (`~/ssx/review/is/`,
README.txt there). Loopbacks: the race server and one client (slot 0, the autopilot; SSX3_NET_SIM lat 130 jit 30),
the server's bot on the other slots; the loopback script also compares the server's and the client's
`countdown: ...` line (the pre-race's ticks and the ticks since the load: the openings' length on each machine).

| Run | Result |
|---|---|
| Rendered: Slopestyle Jam at 5, Big Air Jam at 9, Super Pipe Jam at 12 (6 riders each) | the course's establishing shot, the approach (rider 0 rides in), the start shot with P1-P6 at the gate, "Press X to skip" from the first shot, then the countdown; 510 pre-race ticks (before: 4) |
| Rendered: backcountry Race at 15 (2 humans, 4 AI), Backcountry Jam at 14 (6), Backcountry Showoff at 16 (2), Free Ride at 16 (3) | the helicopter's arrival, rider 0's drop, then the event's own start (the Race's riders at the gate with the countdown; the Jams start riding as before); 922 ticks from the load to the countdown (before: 6); at 14 the game's Loading mark for a moment at the start (20.4) |
| Loopback, Slopestyle Jam at 5, 6 humans | PASS: 0 bad hashes (347), 2,716 rollbacks, none out of the ring; pre-race 510 / 512 on both |
| Loopback, Slopestyle Showoff at 5, 2 humans | PASS: 0 bad (347), 816 rollbacks; 510 / 512 on both |
| Loopback, Slopestyle Jam at 6, 2 humans, 2 heats | PASS: 0 bad (821), 1,221 rollbacks; heat 1 510 / 512 on both, heat 2 the game's restart (3 pre-race ticks) |
| Loopback, Big Air Jam at 9, 6 humans | PASS: 0 bad (97), 229 rollbacks; 510 / 512 on both |
| Loopback, Super Pipe Jam at 12, 6 humans | PASS: 0 bad (123), 433 rollbacks; 510 / 512 on both |
| Loopback, backcountry Race at 15, 2 humans + 4 AI | PASS: 0 bad (568), 1,058 rollbacks; 5 / 922 on both; the standings equal |
| Loopback, Backcountry Jam at 14, 6 humans | PASS: 0 bad (475), 3,230 rollbacks; 6 / 922 on both |
| Loopback, Backcountry Showoff at 16, 2 humans | PASS: 0 bad (462), 658 rollbacks; 6 / 922 on both |
| Loopback, Free Ride at 16, 3 humans, the helicopter played (first build) | FAIL: the hashes agreed through the helicopter (AI ticks 1-917) and parted at its last tick in rider 0's groups; DESYNC at race tick 30, the client reloaded |
| The same, final build (Free Ride as before: round FR's auto-skip) | FAIL the same way, the same hashes: not the opening's |
| The same with the client's autopilot off (`SSX3_TRACK_AUTOPILOT=0`) | 0 bad hashes (239), no desync, the session to its timer: the desync is the test autopilot's (its input reaches rider 0 at the drop's end, the pre-race's first controllable tick, on the client only); real pads are held neutral there |
| Slopestyle Jam at 5, 6 humans, offline, slot 0 the autopilot, openings on / off | both finish (4,490 / 12,980 points): the loopback's DNF of the client's autopilot with the opening (twice, the same) is that bot's line from a different start pose, not a stuck rider |
| Loopback, backcountry Race at 15, the client pressing Cross through the opening | PASS: 0 bad (678); skipped at its first tick, the rest unseen in 468 ms; 5 / 922 on both |
| Loopback, Slopestyle Showoff at 5, the client pressing Cross | PASS: 0 bad (436); skipped at pre-race tick 40, the rest unseen in 251 ms; 510 / 512 on both |
| Offline (lockstep), Cross pressed vs not: backcountry Race at 15; Slopestyle Jam at 5 | 15: every hash line the same (603). 5: the same through the pre-race, the barrier and race ticks 0-51; apart from race tick 52, after the pads went live, where the test's later presses (Cross until frame 1002) reach the rider |
| Final build: Slopestyle Jam at 5, 6 humans (again) | PASS: 0 bad (347); 510 / 512 |
| Loopback, Slopestyle Jam at 5, 6 humans, the openings off (`SSX3_NET_INTRO=0`) | PASS: 0 bad (408); 4 / 6 (the game's start shot only) |
| Unchanged behaviour and gates | classic_check identical at -O2 and -O0 (3,000 race ticks); net_selftest PASS; elf_check byte-identical; fmt_check 0 SHORT, override_check 0 findings, trap_check 0, odr_check -O0 within its baseline (-O2: the base's own two findings), pun_check 91 283 55 0 1; the win32 build links |

### 20.4 What was not possible, and open

- **The other riders in the openings.** The trick approach and the helicopter's drop each have one rider: the
  script's Player0 role, rider 0 (slot 0's character on every machine, not each player's own). The scripts move that
  rider in the simulation, so choosing each machine's own rider would make the machines' pre-races differ (a desync
  at the start); the others wait at the gate and show in the start shot (the trick courses) or at the start after the
  drop (the backcountry). Scripts with several riders exist for neither.
- **A fly-by for the trick courses** (the races' gate script): the disc has none for 5-13; the career's establishing
  shot and approach are what they have.
- **The races (0-4)** keep the quick event's fly-by and start shot (the user's rule: the career's race intros are not
  wanted). The establishing shots and approaches are there if that changes (hook `start_sequence`, one table).
- **Heats after the first** keep the game's restart (the start shot); the opening plays once per match.
- **Free Ride on 14-16** keeps round FR's start (fork issue #12: the helicopter runs unseen, 14.3). Played (as first
  built), its loopback desynced at race tick 30; the same loopback desyncs the same way with FR's start, and not at
  all with the client's test autopilot off (20.3): the opening itself is deterministic. It stays off because the
  user had it cut (#12); to play it, `PcHook_track_intro` drops its `d.fr.on` return and round FR's auto-skip
  (pc/net/prerace.cpp) must not fire for it. The test autopilot's input in the pre-race (a test switch) is left.
- **The offline Single Event / Multi Play trick events** (path 1, the game's own menus) are unchanged: a setting with
  the classic gate would be needed (TODO.md (private notes)).
- **The imported tracks (22)** keep their own (no scripts of these kinds on the disc for them).
- **After the drop at Peak 1** (Backcountry Jam, 14) the start area streams in during the first frames (the game's
  "Loading" mark at the bottom right for under a second: Peak 1's drop is the career's first-visit pair, 0 / 1,
  away from the start). Peaks 2 and 3 showed none.

## 21. A private lobby alone: every format with one human (round SJ, 2026-12-11)

The play-test report (the live 0.6.0): alone in a private lobby, a Slopestyle Jam (which should work) got only "Race
did not start". **The user's decision (2026-12-11, paraphrased):** in a private lobby a Race (with AI riders or
without), Free Ride and every Jam (Slopestyle, Big Air, Super Pipe, the backcountry's, the Marathon's) start with one
human, and their eligible runs count for the records under the existing rules: a Jam is a solo run anyway (its riders
are ghosts), and race records usually come from one human against five AI. Showoff (the 1v1) still needs two and is
refused before the start with a clear message. Quick Match keeps its minimums (a Jam waits for a second rider;
since round MF a Race too: every Quick Match takes two humans, TRACKVOTE.md 13). The
design's "2-6 humans" for the trick events (2.1, 6.1, 11) reads 1-6 in a private lobby since this round.

### 21.1 What happened with one human (0.6.0)
- **The hub and the race server disagreed:** the hub's lobby start refused only a Showoff of other than two; the
  race server's descriptor check (PcNetFormatCheck) refused a Jam of fewer than two. So a solo Jam's server started,
  refused its descriptor and exited; the hub sent race.results `failed`, and the game's popup said only that the race
  server did not start.
- **A race of one rider on path 2 crashed the race server at load** (also a client): cSSXAudio::UpdateBoostBar loops
  over riders 0 and 1 on path 2 (the split screen's two humans) and reads rider 1's `mIsHuman`; with one rider there
  is no rider 1 (a null rider: signal 11 at address 0x874). That was the private lobby's solo Race with the AI riders
  off on 0.6.0 [M: the hub's lobby of one, Snow Jam, AI off: the server's crash at load, the generic popup], and the
  solo Jam once the server took it. TODO.md (private notes)'s "Slopestyle with no format crashes in cSSXAudio_UpdateBoostBar" (T7T's
  one-rider loopback) was the same.
- Free Ride and the Marathon runs (path 0: the loop takes rider 0 only) started alone; Showoff was refused before the
  start (the hub's 409, the host's Start greyed).

### 21.2 What was built (fork, round SJ)
- **One line-up rule:** pc/net/format.cpp `kLineups` (format none 1-6 with AI as the event allows, Jam 1-6 no AI,
  Showoff exactly 2) and its twin in the hub (`LINEUPS`, with Quick Match's own fewest); the hub refuses a lobby's
  start the table would refuse, in the player's words (HUB.md 43).
- **The boost bar's rider 1** (hook boost_bar_rider, pc/net/race.cpp): when there is no rider 1, view 1 is a zeroed
  stand-in rider (no local human: the loop skips it), in any phase: the race server (no local slot) and a client,
  also at the leave after the results (path 2 for a frame more, pc/net idle again: the client's crash in the first
  solo Jam run). Only where the game would crash: an offline path 2 always has both riders. Presentation only (the
  boost meter's charge sound and the uber countdown's beeps); the simulation is untouched.
- **A Jam of one:** RankAll ranks one rider (place 1, no tie), and the heats and the standings run as for more
  riders. The results screen was the Jam's only from two riders (PcNetFormatResultsScreen), so a Jam of one took the
  race's rule: a did-not-finish got the gold, and its row no "DNF" [M: the first runs]. It is the Jam's from one
  rider now, and with one its outcome line reads "A solo run" (or "Did not finish") in place of "NAME wins".
- **Open:** the server's outcome for a Jam of one is still a win for its rider (`outcome win, winner 0`; race.results'
  `match.result` `win`, also after a did-not-finish). Nothing reads it today; a rating (ranked, later) must skip a
  Jam of one.
- **What the player sees:** HUB.md 43.3.

### 21.3 Tests (scratch builds of the round's last commit; the hub stub and headless Linux clients, a private lobby)
Each run: the local hub (`hub_stub.py`), one headless client creating, readying and starting a private lobby
(`SSX3_HUB_TEST`), the autopilot's ride (forward, a jump every 5 s), the race server the hub starts; 0 bad hashes and 0
desyncs in every race.
- **Solo Slopestyle Jam** (Style Mile, the report's course): rides to its end, the standings, the results screen and
  back in the lobby. The autopilot finished one run (9,683 points, #1 new best, the same score as P1 in the 2-human
  Jam below) and timed out in two (its own clock ran out at 225 s: the ride, seed-dependent after the second
  checkpoint; OM1b's autopilot timed out as well): those two read "DNF", no medal, "Did not finish", no record.
- **Solo Big Air Jam** (Crow's Nest, 2 heats) and **solo Super Pipe Jam** (The Junction, 2 heats): both heats, the heat
  standings and the card between them, the match's standings (best heat), a record (#1 new best).
- **Solo backcountry Jam** (Happiness): to its results ("A solo run", gold), a record.
- **Solo Race, AI riders off** (Snow Jam): to the finish, a record (#1 new best). With fork d0231a11 (before the
  boost bar's fix) the same lobby crashed the race server at load (0x874): 0.6.0's behaviour.
- **A 2-human Slopestyle Jam** (two headless clients): unchanged (both finished: 9,683 and 3,950; P1 gold, P2 silver,
  "NAME wins"; both runs recorded).
- **Solo Marathon Jam** (Peak 1): to its final standings (18,188 points), a record (#1 new best).
- **Solo Free Ride** (Happiness): starts, the host's end, "ended by the host", no board (as ever).
- **A solo Showoff:** refused by the hub before any race server; **the fallback** (a race server's refusal, forced):
  the popup with race.results' `reason` (HUB.md 43.6).
- **The race server alone** on a solo Jam's descriptor and on a format-less solo Slopestyle (TODO.md (private notes)'s crash): both
  load and listen, no crash.

## 22. Showoff on the leaderboards; every online run counts (round LE, 2026-12-11)

**The user's decision (2026-12-11, paraphrased; LEADERBOARDS.md 8):** every online run counts on its board, whatever
its lobby's rules (contact on or off, any humans / AI split, a private lobby or Quick Match). Jam and Showoff both
count: a high score in a 1v1 is at least as impressive as in a Jam. Showoff shares the course's board with Jam (still
one board per course and event, 26), and a Showoff's row carries a small "1v1" tag, in the game's Records tab and in
the API. A run the bot was riding at the finish (AUTO: for Showoff, the format's `auto`, away at the event's end, its
score frozen), a did-not-finish (in Showoff: the clock ran out, 0 points), a 0-point run, a test race and Free Ride
stay out; each heat of a match stays its own run.

- **What changed:** the hub's `board_of` (no Showoff exclusion, no default-rules checks); a Showoff's runs are read as
  a Jam's (its one heat from the standings and the per-slot `format showoff` line, a match's heats from the "heat H of
  N over" lines). The race server, the descriptor and the game's rules are unchanged. The build and the API field:
  LEADERBOARDS.md 13, HUB.md 44.
- **Tests:** LEADERBOARDS.md 13.6 (a 2-human Showoff on Style Mile to its results, both runs on the board tagged
  `showoff` in /v1; a race with contact off on the board).

## 23. The modes on Track Packs courses (round TO, 2026-12-12; alpha A7; HUB.md 47)

The hub offers a pack course's modes from its manifest (HUB.md 47.3): the worlds the converter built and the Showoff
clock it read from the course's IR (the manifest's `clock`, 1/100 s):

| Mode | Offered where | The descriptor (location 22, path 2, the `track` line's world) |
|---|---|---|
| Race | a race world (`<E>_R.BIG`): every course but Tricky's Untracked, Pipedream and Trick Tutorial, and SSX (2000)'s Warm Up, Pipe Dream and Untracked | mode 0, event 0, AI fill as SSX 3's; `race` |
| Slopestyle Jam / Showoff | a freestyle world (`<E>_S.BIG`) and a clock above 0: not Tricky's Untracked (no clock) or Trick Tutorial (Big Air only), not SSX (2000)'s Aloha Ice Jam (no freestyle world), Warm Up and Untracked | mode 1, event 1, the format, heats and score as SSX 3's; `freestyle` |
| Free Ride | a free ride world (`<E>_F.BIG`; every course), private lobbies only | mode 4, event 12, `freeride 1`, the session, start and finish rules as SSX 3's; `freeride` |

- Not offered: Big Air (Trick Tutorial: TP's manifest says `bigair`; the online Big Air needs SSX 3's Big Air rules
  for an imported world, not checked), the head-to-head `rival` world (Tricky's Untracked and Pipedream), Quick Match
  (SSX 3's courses only: a tester without the packs would never be matched).
  *(Round BC1, section 29: both Untracked now offer the backcountry's Race, Jam and Showoff, Trick Tutorial Big Air as
  Jam and Showoff.)*
- The Records: Race and Slopestyle boards per course and conversion (LEADERBOARDS.md 14); Free Ride none.

## 24. The transition between heats (round HS, 2026-12-12: a design for the user; nothing lands before the video)

The user's 0.7.0 play-test (paraphrased): after a heat's standings a black screen shows HT1's card (the heat's
name, GET READY) and the next heat starts; the scene freezes the moment the last rider finishes. Wanted: a sequence like the career's,
where the same widget stays on screen while the game moves from one heat to the next; the scene left running for about
2 s after the last finish, a fade to black, the next heat set up under it, a fade back in (never a cut) with the widget
still shown, the camera kept and the scene frozen while the widget counts down, as today; and music instead of today's
silence.

### 24.1 The sequence (each client; times from the hold's start H, the heat's confirmed end, as in section 10.5)

| Time | Picture | Simulation |
|---|---|---|
| last finish F .. H (0.53 s) | the scene, as before (the results gate's 32 ticks) | the heat's last ticks |
| H .. H + 1.5 s | the scene runs on: the riders past the line, the camera, effects and sounds | presentation ticks from a kept state (24.2) |
| H + 1.5 .. 2.5 s | the career's heat standings (round HR's widget) slide in; the scene fades to black under them | presentation ticks |
| H + 2.5 s | black; the standings stay | the kept state put back; the next heat's restart (as before) |
| load, barrier | black, then the next heat's start fades in under the standings (1 s, from the barrier's first frame + 0.25 s): the riders at the gate, the wait camera behind the local rider, frozen; the standings' row counts down ("Next heat in N", "Final heat in N", "Waiting for players") | held at the barrier, as before |
| the server's START (H + 9.6 s at the earliest, as before) | the standings close; the countdown | heat 2's first tick E + 2, as before |

The black is a screen-wide fill in the game's own fades' layer (8: cTransitionMan's), above the 3D and below every 2D
draw, so the standings (and the HUD) stay over it whatever the draw order. Every change of the 3D picture happens
under full black. The dedicated server shows nothing and keeps the same times (its restart at H + 2.5 s instead of
H + 7.6 s; the START rule is unchanged). `SSX3_HEAT_TRANSITION=0` gives round HR's sequence (the frozen picture,
then the card), `SSX3_HEAT_SCENE_MS` the scene's run (1500).

### 24.2 The scene's run: presentation ticks, put back (pc/net/rollback.cpp)

After a heat's end no machine may simulate a tick past E + 1 (section 10). The scene's run simulates ticks anyway, as
presentation, and throws them away:
- `PcRollbackPresentBegin` (at H, on a client whose online ring ran this race and has ended: the finish line's flow)
  copies the rollback set (the arena, the game's data, the per-module pages: 20.1 MB, about 6 ms).
- The frames simulate presentation ticks: `PcHook_tick_input` and `PcHook_tick_end` do nothing while
  `PcRollbackPresenting()` (no input taken or recorded, nothing sent, no state hash, no match, format or spectate
  tick), except Track Packs' presentation-only sounds and camera. The race tick stays E + 1, so the session sees no
  tick. The riders past the line ride on as the game rides them (their pads neutral, as at E + 1); the finish line's
  flow stays (its own delay is 180 frames; the run stops at 150 ticks, or if the flow leaves the finish line).
- `PcRollbackPresentEnd` (under black) puts the copy back as a snapshot's restore does (the kept ranges stay live:
  the sound, the streamer, the file layer; the pads and cAppMan's clocks too). The UI is in the set, so the standings
  opened during the run are opened again at once, replaying the UI updates they had had (`StandingsRunIn`; round
  HS2, 24.6): on screen they stay as they were. The restart then starts from exactly the state it started from before.

A process that cannot keep the state (the server, an offline match, a spectator, a rejoin catching up) holds the
picture for the 1.5 s instead, as before.

### 24.3 Through the restart: the standings stay

The restart's load purges the UI's normal states; a load frame opens the standings again (`PcNetMatchGapFrame`,
pc/net/race.cpp; in a load frame only, never at the barrier, so the pre-event's UI does not move on; at the barrier
only the standings' own screens update, round HS2). At the
release the standings close before the intro's skip (`PcNetMatchStandingsUp`): the skip's "next overlay" acts on the
UI's current state, and found the standings in the first build (their Next heat; the pre-event never ended and the
client stayed at its barrier while the server's bot took its rider). The skip waits until the UI has removed them
(a frame); no AI tick runs in the pre-event, so the race's ticks are the same.

### 24.4 The music through the break and while watching

The career's own rule (cSSXAudio::OnFinishEvent) holds the song's prepare phase between Big Air and Super Pipe heats
and ends the song at every other finish: Slopestyle's and races' breaks were silent until the next heat's countdown
picked a new song, and a player who finished first watched the others with no song. Hook `music_finish` (round HS;
the research and the options: docs/port/AUDIO.md, "Music while spectating") holds the prepare phase online at a
finish with a rider still riding or another heat to come; the next heat's gate drop takes the song on (state 37, the
career's Big Air path), the match's last results end it (10). The same song carries through the heats.

**Round MUS (2026-12-15; fork issue #99): the next song at each new heat, except Big Air and Super Pipe.** The user
asked for the career's rule: a Race or Slopestyle heat moves to the next song, Big Air and Super Pipe carry the song
on. `music_finish` now holds for another heat to come only in Big Air and Super Pipe (where `music_heats` already
gives the game's own hold); in a Race or Slopestyle heat it still holds while the player watches others ride, and
`PcNetMatchMusicFrame` ends the song at the heat's end (the finish line, the start of the heat's card; or the next
heat's restart if that came first) with `mRaceMusicOn` set again, so the next heat's countdown picks the next song
(`CountdownBeep(1)`), as the career's next heat does. The card has the song's ending, then quiet until the countdown,
as the career. Offline multi-heat events (the career) run the PS2's code unchanged. Tests and the music logs:
docs/port/AUDIO.md, "The song order, and the next song between heats".

### 24.5 Tests (round HS)

- tools/online/heat_start_check.sh (Linux, loopback, the server's bot in slot 1): Super Pipe Jam at location 11 and
  Big Air Jam at location 9, each heat 2 on the same race tick as the build before (E + 2), 0 bad hashes.
- tools/pc/classic_check.sh at -O0 and -O2: identical. tools/pc/net_selftest.sh: passed.
- tools/online/track_check.sh --event jam on an imported course (SSX Tricky's Garibaldi, converted for the run):
  both heats, heat 2 at E + 2, 1,166 hashes, 0 bad, "ended complete" (the presentation runs on Track Packs' worlds).
- The video for the user (a Windows client against the Linux race server in WSL, 1920x1080, the client's own WAV;
  frames from a scratch-only dump, never delivered): a 2-heat Slopestyle Jam at Style Mile; heat 2 at E + 2, 691
  hashes, 0 bad. The first build missed one thing: the next heat's intro skip moved the reopened standings on (their
  Next heat) and the pre-event never ended; section 24.3's wait fixed it.

### 24.6 Round HS2: what the user heard and saw in HS's video (2026-12-13)

The user approved the transition and heard or saw five faults in its video. Each is fixed (fork, after d1b2668b):

| Fault (HS's video) | Cause | Fix |
|---|---|---|
| Heat 2's countdown began at "2"; "2" and "1" two fast beeps | (a) At the release the client took the server's tick E + 1 as current *now*, but it releases a one-way trip + 2 ticks before the server starts, and the estimate adds the one-way trip again: it thought itself a round trip + 2 ticks behind, and over 6 ticks CliRate fast-forwards, frames undrawn (8 ticks at rate 3.9 in heat_start_check's 130 ms each way; 25 in the video, where (b) added more). (b) The START's local time was worked out once, 6.7 s ahead, from the clock offset of that moment. (c) The server's lead report still held the last heat's late inputs (a finished client runs on confirmed ticks, behind), so after the catch-up the client ran 20% fast for 91-116 ticks (heat_start_check, with the transition on or off). (d) The rollback ring's reach high-water mark was the last heat's, so the new ring's few points bound the prediction: a round trip's hold at the heat's 8th tick, a 2-tick catch-up, late inputs and the 20% again for about 80 ticks | session.cpp: the base is the server's own start of the heat in the client's clock (+ the one-way trip the estimate assumes); the START's local time is worked out again on each newer offset while it is ahead (as the go's, round LS); the lead report starts again at each heat's start (the server's window, the client's report). netgame.cpp: the reach's mark starts again at the release, as at the race's first start |
| A sound twice, louder, as the scene goes black | The standings' sound (cSSXAudio::MenuSound 14, a 0.47 s stereo pair) played at every focus: once at H + 1.5 s, then on top at each reopening (after the put back, after the load's purge): 6 pairs in 0.65 s | match.cpp: at the gap's first focus only |
| The standings' text moves outwards at the black | The online columns (StLayout) were laid out only after our own UI updates; the scene's presentation frames run the game's own, so the career's columns showed until the black | StLayout before every UI draw (`PcNetMatchStandingsDraw` from game_render_views) |
| The local row stops pulsing from the black on | No UI update runs at the barrier (on purpose: the pre-event's UI must not move on) | the barrier updates the standings' own screens (cUIState::updateScreens) |
| (seen in the frames) a finished rider's nametag over the black | the tags fade with the game's transitions only | they fade with the heat transition's black too (`PcNetMatchBlack`) |

A reopening also replays the UI updates the standings had had (it ran a fixed 90 before), and the row's pulse begins
at the gap's first focus only, replayed at the same update: the reopened state's own focus came later and restarted
it (it jumped from orange back to white at the black).

On this PC the Windows client's clock and WSL's run a few percent apart (the offset moved 217 ms in 3.4 s; 30.7 s
of WSL time against 29.4 s of Windows time), which is why (b) cost so much in the video; between two real machines
(a tester and the VPS) the drift is parts per million, but (a), (c) and (d) hit every client: a round trip's worth of
fast-forward, a round trip's hold and a 20% fast countdown at each later heat's start. With the four fixes heat 2's
first 240 ticks run as heat 1's (heat_start_check, 130 +- 30 ms each way: rate 1.00-1.02 throughout, no hold, no
catch-up; before HS2: 8 ticks fast-forwarded, then 107 at 1.20; with (a) to (c) alone: a 120 ms hold, 2 ticks
fast-forwarded, 84 at 1.20).

Proof (2-heat Slopestyle Jam at Style Mile, Windows client against the Linux server, the client's WAV; before: a
build of d1b2668b, after: HS2's; scratch-only logs of the SPU2's key-ons and the client's ticks):
- Countdown: the beeps' key-ons were 0.54, 0.83, 0.94 s apart (56 frames skipped at the release); now 1.00, 0.99,
  0.97 s, 60 frames apart, and "3" shows from the first frame after the standings close. Heat 2's first 150 ticks run
  at rate 1.00-1.02 (a few at 1.20, as heat 1's: this PC's clock drift), none fast-forwarded. Heat 2 still starts at
  E + 2 (heat_start_check: Super Pipe at 4817, Big Air at 2335, as before; 0 bad hashes).
- Sound: the standings' pair keyed on 6 times between H + 1.5 s and the barrier; now once. HS's video had the
  copies' bump (-9 to -12 dBFS over the -14 dBFS music for 0.3 s at 6.05-6.35 s); the new one has the one copy.
- Columns: the headers' x in every frame from the entrance to the release: before [452, 603, 814, 1050] (16 frames)
  then [425, 569, 913, 1116] from the put back on; now [425, 569, 913, 1116] in every frame (216 in the new video).
- Pulse: the local row's colour ramps white to orange and back every ~60 frames through the black and the barrier
  up to the release; at the put back it goes on (it had jumped back to white there).
- The new video for the user (19 s, made as HS's): the scripted rider ran out of time in heat 1 (the time-up message,
  DNF in the standings); 3, 2, 1, GO at 13.4, 14.4, 15.4, 16.4 s.
- Gates: heat_start_check Super Pipe and Big Air Jam as in 24.5 (same ticks and hash counts, 0 bad);
  classic_check -O0 and -O2 identical; net_selftest passed; track_check --event jam on SSX Tricky's Garibaldi
  (converted for the run) 1,271 hashes, 0 bad, "ended complete"; fmt, override, trap and ODR checks clean, pun_check
  91 283 55 0 1 (as before). No src/ or include/ change: the PS2 build is untouched.

### 24.7 Round DT2: a later heat's start stuck behind the heat standings (2026-12-17)

Round DT's heat-2 video run (16.7: an offline lockstep 2-heat Backcountry Jam at Happiness, the Linux software
renderer, every frame dumped from race tick 15,440) stalled in heat 2's pre-event after the intro's skip: frames
running, no ticks. DT's own script reproduces it (race tick 15,518); the same run with null graphics passes. Two
faults of round HS's transition (24.1), both on a client that draws few frames between the heats:

- **The standings' entrance.** The standings come in over the fade to black (H + 1.5 .. 2.5 s). Their overlay waits
  in its entrance (the UI state's kGAINTRANSITION) until its screen's entrance has played, about 30 UI updates, one a
  frame: that second's frames are all it gets. The video run dumped every held frame (about 90 ms each), so the
  restart came 11 frames in, the standings still entering. The restart's event start pushes its pre-event overlay
  (`cOVStateManager_triggerOverlay` -> `cUIStateStack::pushSpecial(state, 0, 0)`), which retires the current state
  only when it is in kUPDATE: the standings stayed current and the pre-event overlay waited behind them (kPENDINGNEXT,
  disabled). At the release the intro's skip ("next overlay", `cOVStateManager_gotoNextOverlay`) acted on the current
  state, the heat standings with nothing chosen: nothing happened and the pre-event never ended (24.3's stall, by
  another road). With enough frames the standings are in kUPDATE at the restart: the push retires them (kNOFOCUS), the
  load opens them again, the release closes them and the skip reaches the pre-event overlay.
- **The skip's wait.** `PcNetMatchStandingsUp` closes the standings at the release and holds the skip until the UI's
  update has removed them. It asked `findState(sStHash)`, and an overlay's hash name is 0, so the "gone" test was
  over after one call whatever the UI did. With the first fault fixed, a slowed online client (below) still stalled:
  no UI update ran between its release's close and the skip, so the skip came with the closed standings still the
  current state.
- **Seen with them, left:** `PcNetMatchGapFrame`'s purge check uses the same `findState(sStHash)`, so its
  `the standings were purged` means a hash-0 state (the pre-event overlay) now lies on top. Right in practice (that
  push is what retires them); in the first fault's stall it opened a second standings behind the first, which never
  came in.
- **Where it can happen:** on a client (online, or an offline descriptor match) that draws fewer than about 30 frames
  in the fade's second or is slow at its release (a slow PC, long frames), at any later heat of any event with the
  transition (`SSX3_HEAT_TRANSITION`, on by default): a Race (gate or drop-in), a Jam, a Showoff. Online the stuck
  client shows RECONNECTING (`the server's bot has our rider`) and the bot rides its heat; the other clients and the
  race server go on (0 bad hashes). Not round DT's code: fork main before DT (0f2452fe) stalls the same way. Not the
  race server (it opens no standings) and not the menus' Single Event / Multi Play (the career's own heats; no
  pc/net/match.cpp). A rejoin or a late joiner that reaches a heat's end meets the same transition as any client.
- **The fix** (fork, pc/net/match.cpp): `StandingsSettle` runs the standings' entrance to its end before the restart
  (UI updates until their state is in kUPDATE, at most 120), as `StandingsRunIn` replays a reopened one's; at 30 fps
  or more nothing is left to run. Its log line: `heat N: the standings' entrance ended before the restart (K more UI
  updates; mode 5)`. The skip's wait now holds while the closed standings (`sStClosed`, set by `StandingsClose`) are
  still the UI's current state, at most `kStGoneFrames`; its log line gives the frames (`the standings are gone (N
  frames)`). UI only: the held game takes no tick and nothing the simulation reads changes.
- **The harness** was not wrong: dumping every frame through the transition only made the client slow. A slow client
  without frame dumping (a scratch-only sleep of 90 ms in each frame between heats, `SSX3_DT2_SLOWMS`, null graphics)
  stalls the same.

**Tests** (round DT2's code on fork main cdf59a8e, Linux -O2 unless said; the slow runs sleep 90 ms a frame between
the heats):

| Run | Result |
|---|---|
| DT's video run (offline lockstep 2-heat Backcountry Jam at 14, `dropin 3`, the software renderer, every frame dumped from race tick 15,440), fork main | stalls at race tick 15,518 after heat 2's skip; null graphics: passes |
| Slow offline runs (null graphics): the Jam with `dropin 3` and a 2-heat backcountry Race with `dropin 2` on DT; the Jam without the key and the Race on 0f2452fe (before DT) | all four stall in heat 2's pre-event |
| The same with DT2 (the Jam with and without the key, the Race) | pass: `the standings' entrance ended before the restart (20 more UI updates; mode 5)`, heat 2's countdown and run |
| Slow online loopback (two clients, the second slowed; the 2-heat Jam with `dropin 3`): DT | FAIL: the slowed client stops at heat 2's start (RECONNECTING, the bot on its rider: 599 hashes); the other ends (1,123, 0 bad) |
| The same, the entrance's fix alone | FAIL the same way: the entrance ended (20 updates), the skip came with the closed standings still current |
| The same, DT2 (both fixes) | PASS: 1,142 hashes each, 0 bad; `the standings are gone (2 frames)`; heat 2's GO at 18,396 |
| Linux loopback, two clients, the 2-heat Jam with `dropin 3` | PASS: 1,142 hashes each, 0 bad; 3 later-heat holds |
| `heat_start_check.sh` (Jam at 14, `dropin 3`, forced rollbacks at heat 2's lockstep) | PASS: heat 2 at 12,935, forced 2, 894 hashes, 0 bad |
| Sync test (K 8, every 2nd mispredicted), the 2-heat Jam with `dropin 3` to its end | 0 failures over 29,916 rollbacks |
| Offline, today's main against DT2 (`compare_runs.py --realtime`, past heat 2's start) | identical: the Backcountry Jam without the key (34,406 ticks) and with `dropin 3` (29,726), the backcountry Race with `dropin 2` (29,341); no settle at full speed |
| Gates | elf_check byte-identical; determinism audit OK (Linux, win32; -O2, -O0); trap 0, ODR at baseline; fmt_check 0 SHORT; override_check 0 findings (220 hooks); pun_check and abi_check equal to today's main; classic_check identical at -O2 and -O0; net_selftest PASSED |
| Videos (local only; DT's video run with DT2) | heat 2 of the Backcountry Jam (`dropin 3`): the digits over the riders held in the air with no HUD, GO! with the HUD at 15,700, the drop and landing (15,732) and the song's box (the song from GO); the backcountry Race's heat 2 (`dropin 2`) the same with 6 riders (its song from its countdown, as heat 1's) |

## 25. The career's podium after online events; the trick openings' nametags (rounds PO, MP and PQ, 2026-12-14; MPD, 2026-12-15; fork issues #76, #75)

### 25.1 What the game has (the decomp; the disc's script filter tables `scfilter<course>.dat`)

- **The flow.** The finish line's state (`cGFFinishlineState::update`, sub-state 0, once every human has slowed
  down) queues the end-of-event sequence in NIS list 0 (`cSSXScriptEngine::AppendEndEventSequence`). With a script
  queued it goes on to the podium (`kGFSM_Podium`, 12) instead of the results (`kGFSM_PostEvent`, 7); sub-state 1
  waits for the script's load; the finish line's loseFocus plays the list. `cGFPodiumState` waits for the list to
  stop, then PostEvent shows the results. "Press X to skip" shows through it: any human's skip input (0x6F) skips the
  list (`cSSXScriptEngine::Update`; `DisallowNISListSkip(1)` blocks it for one frame only).
- **The career's rule** (`AppendEndEventSequence`): path 0 (Conquer the Mountain) only, not Free Ride, the last heat
  (`bIsLastHeat`), one view, and a human in the first three. The cast is the riders in places 1-3
  (`cGameModeMan::iCharRank`); the script: the champion's (category 9, `win_ps_<character>a/b/c`, the winner's own
  line; 10, `win_ps_cheat`, for a cheat character) when the human won, else `placeshow_2nd` / `placeshow_3rd` (7 / 8).
  The variant (a / b / c) is a draw of the script engine's (online: the race's cast stream, round IS's hook
  `script_cast`). Online (path 2) nothing was ever queued: the results came straight after the finish.
- **What it needs.** The rider order and the winner's character (above); the line is the script's own speech and the
  set (the stage with the SSX 3 logo, the lights) the script's own models, all in the course's script bank
  (`scdat_<course>.big`, bank 1), which the track start loads with the course's script tables (`preloadInit`,
  `AsyncLoadTrack`, by the back end's location): resident in every race on the course. No world streaming: the
  stage is drawn where the script puts it.
- **Which events have one** (the career's reference shot: HEATS_UI.md 1.2, `05_career_race_podium`):

| Courses (locations) | Online events | Podium scripts on the disc | The career | Online (round PO) |
|---|---|---|---|---|
| Snow Jam, Metro-City, Ruthless Ridge, Intimidator, Gravitude (0-4) | Race | 6 `placeshow_ps`, 7 `placeshow_2nd`, 8 `placeshow_3rd`, 9 the champion's (10 characters x 3 variants), 10 `win_ps_cheat` | after the final, a human in the first three | Race: the champion's |
| R&B, Style Mile, Kick Doubt (5-7); Crow's Nest, Launch Time, Much-2-Much (8-10); The Junction, Schizophrenia, Perpendiculous (11-13) | Jam, Showoff | the same five | the same | Jam, Showoff: the champion's |
| Happiness, Ruthless, The Throne (14-16) | Race, Jam, Showoff | none (the helicopter's, the transports', the rival challenges') | none | none |
| Marathon: Peak 1, Peak 2, All Peaks (from 14-16) | Race, Jam, Showoff | loaded: the start's (none); the finish's course has them | none (a peak run's handlers end with `bIsLastHeat` 0) | Race, Jam, Showoff: the champion's, on the finish course's stage (round MP, 25.6) |
| Any course, Free Ride | Free Ride | - | none | none |
| Track Packs (22) | Race, Jam, Showoff | none of the SSX 3 disc's | - | none (not in this round) |

- **The Marathon** always ends on a course with a podium (as the user said): true. `cRider::flagEventPathEvent` counts
  a peak run's finish line only at ASS1, DSS2, ESS3, ABA1, CBA2, EBA3, BHP1, CHP2, EHP3 and BRA2 (18.1): every one has
  the five podium categories. But the run's script tables are its start's backcountry (the back end's location stays
  at 14-16 online, 18.4), which has none, and the career plays no podium after a peak run. Round MP loads the finish
  course's (25.6).

### 25.2 What was built (fork, round PO)

| Part | Where | What |
|---|---|---|
| The podium's queue | hook `net_podium` (src/scripter/ssxscriptengine.cpp `AppendEndEventSequence`, one host-only PC_HOOK line at its top); pc/net/podium.cpp `PcHook_net_podium` | in a descriptor race: where the course has a podium (25.1's table), after the last heat, the champion's script (9; 10 for a cheat character) cast with the first three of the race's standings (`PcRaceStandingsNow`), did-not-finish riders left out (round MPD: cast in their places, as the career's rule, 25.8); nothing elsewhere. The career's rules are skipped online (path 0 offline is untouched: the hook answers 0 outside a descriptor race) |
| The standings | pc/net/race.cpp `StandingsNow` (KeepResults' rows, factored out), `PcRaceStandingsNow` | the game's places and scores with a format's result (`PcNetFormatSlotResult`) and a match's totals: the rows the race's end logs and the server reports to the hub |
| The podium's frames | pc/net/podium.cpp `PcNetPodiumFrame` (from race.cpp's race_hold, after the race) | the podium plays before the results (their time-out starts after it); logged (`[podium] race N: ...`); the cap; the watching-on skip |
| The nametags | pc/net/spectate.cpp `PcNetHudUnder` | on the podium (`PcNetPodiumOn`): a tag over every rider in the script (the figure's head), a computer's too, in white; in the trick openings: the local player's own tag (25.3) |
| The session's end | pc/net/netgame.cpp `PcNetEndUnchecked` | whether the client's session ended with a desync it did not recover (round N5's watching on) |
| Test switches | `SSX3_NET_PODIUM=0`; `SSX3_PODIUM_PRESS=S` | the game's own rule (no podium online), as before; Cross pressed S seconds into the podium |

How the brief's conditions are met:
- **The same sequence everywhere, from the agreed result.** The queue runs in the simulation's flow (the finish
  line's sub-state 0, after every rider has crossed and the results gate: ROLLBACK.md 13) on every machine, the race
  server included, from simulation state only: the confirmed standings (the hash checks run through it), the same
  script, the same three riders and the same variant everywhere (the draw on the race's cast stream). The server logs
  the same `[podium]` line as the clients (25.5); it does not play it (it exits at the race's end).
- **No simulation or rollback state touched.** Nothing is queued before the finish line's flow, where the ring has
  ended; the race's end tick is unchanged (25.5: the leave at the same race tick with and without the podium); the
  podium plays after the race (each client's session has ended at its leave: SESSION.md 18.3), as presentation.
- **Leaving together.** Every client plays the same script from the same leave, about 11 s (673 frames) at Snow Jam
  and R&B; then the results with their 30 s time-out, as before; a cap of 40 s ends a script that never stops.
  **The skip:** see 25.5 (the game's own "Press X to skip").
- **A lost end** (round DC2, SESSION.md 42): a finished client that misses the server's last frames and goodbyes
  (0.8.1's race 5: the player's client, no podium, "Lost the race server") plays the podium too: the server says its
  end four times over 0.45 s, and a client at the finish line of the last heat takes 1.5 s of silence as the goodbye.
- **Heats:** after the last heat only (`no podium after heat 1 of 2` in the log).
- **The tune** (round COFLOW): the game plays the podium's tune by rider 0's rank, so with rider 0 off the podium it was
  silent. `PodiumTune` (podium.cpp) starts it at the podium's first frame whoever stands there.
- **Teams** (round COFLOW; an event with a team table, pc/net/teams.h): the teams on the steps, a team's riders side by
  side on its own (CTM3_TECH.md 11, COFLOW's notes).
- **A client watching on** (its session ended with a desync it did not recover): its standings may not be the
  server's, so it skips the podium (to the results, as before).

### 25.3 The trick openings' nametags (fork issue #75)

**What players saw:** in a Slopestyle, Big Air or Super Pipe opening (Jam and Showoff; round IS, section 20), the
player in slot 0 (the lobby's host) saw every tag at the start shot, the others did not see their own (a two-player
Jam on R&B: slot 0's start shot "P1" and "P2", slot 1's "P1" only; the same in a loopback's slot 1 client). Races were
fine. **Why:** pc/net/spectate.cpp drew the local player's own tag only over a rider in the script (its head bone:
`mIsInNIS`), and never over the riding local rider (the HUD has its data). A race's gate fly-by casts every rider, so
everyone had their own tag there; the trick opening's approach casts one rider (the script's Player0 role, slot 0's
rider: 20.4), and its start shot shows the riders at the gate outside the script: slot 0's rider was still the
script's, the others were not. **Fix:** in the pre-race (`AIS_PreRace`) the local player's tag is drawn whether or not
its rider is in the script; from the countdown on, as before (never over the local rider). Proof (a loopback,
R&B Jam, 2 humans, the non-host client, `~/ssx-scratch-backup/po/final/shots/75_*`): before, "P1" only; after, "P1"
and "P2".

### 25.4 Not done, and open

- **The Marathon:** done in round MP (25.6).
- **Track Packs courses:** no podium (not in this round's brief): the imported courses have no SSX 3 scripts. Round
  MP's load would give them the script but not the stage, which is the SSX 3 course's world (25.6; TODO.md (private notes)).
- **The second and third places' scripts** (`placeshow_2nd`, `placeshow_3rd`: the career's, when the human came
  second or third) are not used online: the champion's plays whoever won, with the second and third beside the
  winner. A race of humans only shows the winning human's line; an AI winner's line is its character's.
- **The server** queues the podium (the same line in its log) but never plays it: it exits at the race's end.
- **The skip:** pressing Cross skips the podium on that machine only (the game's "Press X to skip"); that player sees
  the results and is back in the lobby about the podium's length before the others.
- **The results after the podium** (round MPD, 25.8): the podium's end reset its cast for a new run (a Marathon run's
  "restart", its winner's "Draw" past the clock); fixed.

### 25.5 Tests (round PO; Linux -O2 unless said)

Loopbacks: the race server (SSX3_NET_SIM lat 130 jit 30) and two clients (slots 0 and 1, the autopilot), the
podium and then the results (8 s); the script compares the standings, the pre-race, the race's end tick and the
`[podium]` queue line on the three machines. Rendered runs: the software renderer, a frame every 20-30. Frames:
`~/ssx-scratch-backup/po/final/shots/` (scratch only, never in git).

| Run | Result |
|---|---|
| Loopback, Race at Snow Jam, 2 humans + 4 AI, both clients rendered | PASS: 497 hashes, 0 bad; the end at race tick 14,940 on all three; the same queue everywhere: riders 2, 3, 4 (an AI winner, Psymon, with Griff and Viggo), the champion's script. Both clients: the stage with "PSYMON", "GRIFF" and "VIGGO" over the three (white: computers), Psymon's close-ups and line; 673 frames (11.2 s) on each, then the results |
| Loopback, Slopestyle Jam at R&B, 2 humans, both rendered | PASS: 320 hashes, 0 bad; the end at 9,620 on all three; a human winner (P1; P2 did not finish, so P1 stands alone; since round MPD P2 stands on block 2, 25.8): "P1" over the figure on both clients; 679 / 680 frames. The opening (25.3): the non-host's start shot shows "P1" and "P2" (before this round: "P1" only) |
| The same, `SSX3_NET_PODIUM=0` on the three | PASS: 320 hashes, 0 bad; the end at 9,620, as with the podium (its queue and load move nothing in the race) |
| Loopback, Slopestyle Showoff at R&B, 2 humans; client 1 presses Cross 3 s into the podium (`SSX3_PODIUM_PRESS=3`) | PASS: 440 hashes, 0 bad; the end at 13,220 on all three; client 1's podium ended 2 frames after the press (183 frames, 3.1 s), client 0's played whole (679) |
| Loopback, Big Air Jam at Launch Time, 2 humans | PASS: 97 hashes, 0 bad; the end at 2,947 on all three; riders 0 and 1 on the podium; 679 frames on each |
| Loopback, Super Pipe Jam at Schizophrenia, 2 humans, 2 heats | PASS: 226 hashes, 0 bad; after heat 1 the log's no-podium line (heat 1 of 2) on all three; after heat 2 riders 1, 0 (the match's totals: 2,090 and 830), the end at 6,796 on all three; 649 frames on each |
| Offline (lockstep), Slopestyle Jam at R&B, 2 humans, slot 1 local, rendered | the podium (P1's script, P1's tag), then PostEvent and the results' background replay (game flow 3: as without the podium), the results |
| Offline, Race at Snow Jam, 2 humans + 4 AI | an AI winner's podium (riders 2, 4, 3) |

Gates: elf_check byte-identical (the hook's line in src/ is host-only); the determinism audit 0 findings on both
binaries at -O2 and -O0; fmt_check 0 SHORT; override_check 0 findings (199 hooks); trap_check 0; odr_check within
its baselines (-O2 0 of 9 outside, -O0 0 of 4); pun_check 91 283 55 0 1 (as before); classic_check identical at
-O2 and -O0 (3,000 race ticks); net_selftest PASSED; win32 and Linux link at -O2 and -O0. Track Packs courses: the hook queues nothing there, as the game did on path 2 (no
track_check needed).

### 25.6 The Marathon's podium (round MP; fork issue #76)

**What was missing** (25.4). A Marathon run's script tables and bank are its start backcountry's: the track start
loads them by the back end's location (`AsyncLoadTrack`, 14-16), and the backcountries have no podium categories and
no `scdat_<course>.big` (bank 1 stays empty: its load fails). And the stage is not in the podium's script: the
script puts its cast and camera on the "current location's" anchors (object type 0, category 50:
`FillOrientationFromObjectOrientationInfo` -> `cSSXScriptEngine_locationSectionTable[location]` -> the anchors the
world registers for that section), and the stage (the blocks, the SSX 3 logo, the lights) is drawn with the course's
world there. The backcountry's section has no podium anchor: with the finish course's script alone, the riders stand
in the sky with no stage (the shot `mp_offline_p1jam_without_anchor_hook_sky.png`).

| Part | Where | What |
|---|---|---|
| The load | hook `net_podium_load` (src/scripter/ssxscriptengine.cpp `AsyncLoadTrack`: one host-only PC_HOOK line at its end); pc/net/podium.cpp | in an online Marathon run, at its track start, the run's finish course's tables and bank: `scfilter<course>.dat` into a 16 KB buffer of pc/net's (outside the game's heap; its offsets made pointers, as the game's load does), `scdat_<course>.big` into bank 1 through the game's `SyncLoadScriptBank` (the backcountry's pending load of a bank it does not have cancelled first: `PurgeScriptBank`). The course is where the run's finish lines are (18.1): ASS1 for Peak 1 Jam (event 9), DSS2 for Peak 2 Jam (10), BRA2 for the three Races and All Peaks Jam (6-8, 11) |
| The script | `PcHook_net_podium` (25.2) | the same rule, cast, category and draw as 25.2; in a Marathon the script is picked from the finish course's table (the engine's table pointers swapped for the call, then restored). Categories 6-10 are the same in every podium course's table (the disc's tables compared): the course never changes the script |
| The stage | hook `net_podium_anchor` (`cSSXScriptEngine_FillOrientationFromObjectOrientationInfo`: its "current location" section); `PcNetMarathonRiderLocation` (pc/net/marathon.cpp) | from the queue to the podium's end, the section is the course where the winner finished (the run's course the winner is on: resident, the riders and the camera are there), else the run's finish course |
| Test switch | `SSX3_PODIUM_ANCHOR=0` | the game's section (the podium in the sky) |

**When: at the track start, not at the finish** (the brief left the choice). The rollback ring restores the arena and
the game's data, but the file layer (its requests, the disc's reads) stays live across a restore (ROLLBACK.md 13). A
load between the finish and the results gate (32 ticks) runs inside the ring, so a restore could cut it in half on
one machine and not on another. At the track start the ring has not begun: every machine, the race server too, runs
the same synchronous load at the same point of the same flow, and the tables and the bank stay resident to the run's
end. Nothing has to fit in the results gate, and no gate is longer.

**Memory and time.** The filter table: 4,452 bytes (ASS1), 4,500 (DSS2), 5,316 (BRA2), in pc/net's buffer. Bank 1:
55,492 bytes (ASS1), 67,432 (DSS2), 55,924 (BRA2), in the game's arena (108 MB), beside the backcountry's bank 1,
which is empty; the arena's high-water at the race's end: 79.6 MB with it, 79.5 MB without (Peak 1 Jam). The load:
5.7-6.6 ms on Linux, 0.5 ms on Windows (-O2, the disc image cached). The champion's own script (`000000NN.big`,
120-170 KB) loads at the queue, as for every podium (25.2).

**Tests** (Linux -O2 unless said; frames: `~/ssx-scratch-backup/mp/final/shots/`, scratch only, never in git):

- **Offline** (lockstep, slot 0 the autopilot, slot 1 the Marathon's input bot): Peak 1 Jam to ASS1's stage (the
  shots `mp_offline_p1jam_ass1_*`): the stage, the winner (P2) on block 1 and P1 on block 2 with their nametags, the
  champion's close-up, 709 frames, then the results. The Windows exe (null graphics): the same lines, the same end
  tick (26,804) and standings. With `SSX3_PODIUM_ANCHOR=0`: the riders in the sky, no stage
  (`mp_offline_p1jam_without_anchor_hook_*`).
- **Podium on / off** (offline, the same run, `SSX3_NET_PODIUM=0`: no load, no queue): the race leaves the finish
  line at the same tick (26,804) with the same standings, and the state hashes are the same on every tick through
  AI tick 26,834 (27,755 ticks); then the podium poses the riders where the other run shows the results.
- **Loopbacks** (the race server with SSX3_NET_SIM lat 130 jit 30, two clients on the autopilot, rendered):
  - Peak 1 Jam, 2 humans (a human winner): the race over at the same race tick (33,326) on the server and both
    clients, the same standings and the same queue line on the three, both clients 1,110 hashes checked, 0 bad, no
    desync; both play the podium on ASS1's stage (709 frames, 11.9 s), then the results
    (`mp_loopback_p1jam_c{0,1}_*`).
  - Peak 1 Race, 4 humans (slots 2 and 3 the server's input bot, as an absent player's: a Marathon has no AI
    riders): the bots first and second, the humans third and fourth; over at 76,568 on the three, 2,551 hashes
    checked, 0 bad, on each client; the podium (riders 3, 2, 0: P4 on block 1, P3, P1) on BRA2's stage on both
    clients (749 frames) (`mp_loopback_p1race_botwinner_*`).
  - Podium off and on (the Peak 1 Jam loopback again, null graphics, `SSX3_NET_PODIUM=0` on the three, then on):
    the race over at race tick 33,326 on the server and both clients in both runs (and in the rendered run above),
    the same standings, 1,110 hashes checked, 0 bad, on each client; the queue line on the three with it on, none
    with it off. The load moves no machine's end.
- **Gates:** fmt_check 0 short; pun_check 91 283 55 0 1 (as before); override_check 0 findings (202 hooks);
  trap_check 0 at -O0 and -O2; odr_check within its baselines; the determinism audit OK on both binaries at -O0 and
  -O2 (0 findings); classic_check identical at -O0 and -O2 (3,000 race ticks); net_selftest PASSED; win32 and Linux
  link at -O0 and -O2; elf_check byte-identical (the plain and the hybrid build). Track Packs courses: the hooks do
  nothing there (no track_check needed).

**Track Packs** (not built): the same load would give an imported course the podium's script (a race course's tables
and bank), but not its stage: the stage is the SSX 3 course's world at its podium anchor, and an imported world has
neither. A Track Packs podium needs a stage (a model and its anchor) in the imported worlds: not free.

**Open** (at MP's delivery). The champion's own script file still loads at the queue, in the finish line's flow, where
the ring was thought to run (`Eligible` up to `kGFSM_Finishline`): round PO's podium does the same on every course.
Round PQ looked (25.7): the ring never ran there, by one frame; it now ends at the finish line by the game flow. The
skip and the server's part as 25.4.

### 25.7 The podium's script file and the rollback ring (round PQ)

**The question** (25.6's open item). The champion's script file (`data/scripts/000000NN.big`, 120-170 KB) loads at the
queue: the finish line's update readies NIS list 0, the script engine finds the script's data missing and starts an
asynchronous load (`OnDataUnavailable` -> `AsyncLoadScriptBank` -> `ASYNCFILE_load`; the request and its buffer live in
the presentation pool, outside the rollback set, the engine's handle inside it), and the finish line waits in its
sub-state 1 for the load. MP read the ring's `Eligible` as running up to `kGFSM_Finishline`, so a restore there could
put back the engine's state under a live request, or run the queue and its load twice.

**What the ring does at the finish line** (measured; the race server and two clients on loopback, 25.5's conditions).
The results gate releases the finish line in the frame entered at the finish tick + 32 (ROLLBACK.md 13); that frame's
entry is still riding, so it is a ring frame, and its update enters the finish line (`cGFFinishlineState::gainFocus`).
gainFocus ends the replay's recording (`cReplay::endReplay`), and `cReplay::update` in the same frame sets `kReplayEnd`;
at the next frame's entry `Eligible` is false and the ring ends there, before any restore (the entry checks it first).
The game's state machine runs a state's gainFocus in one frame and its update from the next, so the queue comes, at the
earliest, in that next frame, with no ring. Snow Jam, Race, 2 humans + 4 AI: the finish asked at AI tick 14,502, the
finish line entered in frame 14,533, the ring ended at frame 14,534's entry (game flow 5, replay state 13), the queue
in frame 14,534 (AI tick 14,535; the riders already slow), on both clients; the server queues at the same tick (it runs
no ring: the gate only). **So no restore can reach the queue today, by one frame**, held by the replay recorder's end
rather than by the ring's own rule.

**Forced late corrections** (both clients `SSX3_NET_FINISH_NEUTRAL=0`, a press of L3 every 6 pad frames, which the
autopilot's pad hides until the rider's finish and which the clients then send; `SSX3_NET_FINISH_WATCH=0`,
`SSX3_NET_COALESCE=0`: every correction at once, predicting past the local finish; client 1 frozen 300 ms at race tick
14,530, `SSX3_NET_HITCH`). The finished riders' inputs now differ from every prediction: 2,101 and 2,107 rollbacks, and
client 0's confirmed tick was 12 ticks behind at the finish line's frame. Today: 4 corrections reached client 0 after
the ring's end, to AI ticks 14,529-14,533 (the queue at 14,535), and one dropped as the ring ended: none rolled back
(the log's new no-ring correction line), and the state hashes vouch they changed nothing (a finished rider's pad is
neutral in the simulation, SESSION.md 40.1): 497 hashes, 0 bad, on each client; the race over at race tick 14,940 on the
three, as without the presses; one queue each; the podium played on both (673 frames).

**What a ring at the queue would do** (a scratch-only experiment, not in the fork: `Eligible` taking `kReplayEnd` as
recording in the finish line, so the ring ran on through it, the same forced run): client 0 restored to AI tick 14,521
from frame 14,535, past the queue (AI tick 14,535); the queue ran again in the re-simulated frame and the champion's
file was read twice (243 sector reads of `SCDAT.BIG` against 169; the first request's buffer left behind in the pool).
And the restore put the game flow back to riding while pc/net/race.cpp's finish-line flag (outside the set) stayed:
race.cpp read it as the flow leaving the finish line and ended client 0's race at race tick 14,535 ("game flow 4"), 405
ticks before the server's and client 1's (14,940; the run's check fails on it), so that client's session ended early
(484 hashes checked, not 497). The fear was right; only the ring's end, by one frame, kept it from happening.

**The fix** (fork, pc/net/rollback.cpp `Eligible`; pc/net/netglue.cpp `PcNetGlueInputsLive`, its twin): the finish line
is not a ring frame by the game flow itself (Gate and Riding only), whatever the replay does: the ring ends at the frame
after the one that enters the finish line, as before, and the queue and its load are never inside it. Chosen over the
others because it costs nothing and moves nothing: the race's result is agreed by then (the results gate releases only a
confirmed finish), a finished rider's pad is neutral in the simulation, so the ring has nothing left to correct there;
the frames, the ticks and the hashes are the ones of today. Loading the file ahead would mean every possible winner's
three variants (the variant is drawn at the queue: up to 18 files for six riders, 2-3 MB); keeping the load out of the
restored state would mean rebuilding the engine's bank and NIS list bookkeeping around a live request. The ring's other
users (the snapshots, round N4B; a desync past the finish line, N5) already took its end there as given.

**Tests** (Linux -O2 unless said). Loopbacks: the race server (`SSX3_NET_SIM` lat 130 jit 30) and two clients on the
autopilot, as 25.5; "forced": the late corrections above (client 1's 300 ms freeze at Snow Jam only). Frames:
`~/ssx-scratch-backup/pq/final/shots/` (scratch only, never in git).

| Run | Result |
|---|---|
| Snow Jam, Race, 2 humans + 4 AI, before the fix | the finish asked at AI tick 14,502; the finish line entered in frame 14,533, the ring ended at frame 14,534's entry; the queue in frame 14,534 (AI tick 14,535) with no ring, once, on both clients and the server; 0 rollbacks in the race; 497 hashes, 0 bad; over at race tick 14,940 on the three |
| The same, forced, before the fix | 2,101 / 2,107 rollbacks; client 0: 4 corrections after the ring's end (AI ticks 14,529-14,533) not rolled back, 1 dropped at the ring's end; one queue each; 497 hashes, 0 bad; over at 14,940 on the three; the podium on both (673 frames) |
| The same, forced, the ring kept through the finish line (the experiment, before the fix) | client 0: a restore to AI tick 14,521 from frame 14,535, past the queue; the queue twice; `SCDAT.BIG` read 243 times (169 in the runs above: the champion's file twice); client 0's race over at 14,535, the server's and client 1's at 14,940: FAIL |
| The same experiment on the fix (rendered) | the ring ended at frame 14,534's entry all the same; one queue each, the ring off; client 0: a correction to AI tick 14,527 after it, not rolled back, and one dropped; 2,120 / 2,123 rollbacks; 497 hashes, 0 bad; over at 14,940 on the three; `SCDAT.BIG` read 169 times; the podium on both (673 frames: the stage, Psymon, Griff and Viggo with their tags, then the results; `pq_B1_sj2_c{0,1}_sheet.png`) |
| R&B, Slopestyle Jam, 2 humans, forced, the fix (rendered) | the finish line entered in frame 9,213, the ring ended at 9,214's entry; the queue 19 frames later (AI tick 9,233: the riders slowing), the ring off; 3 corrections after the ring's end on each client, not rolled back; 1,246 / 1,248 rollbacks; 320 hashes, 0 bad; over at 9,620 on the three (as 25.5); the podium on both (679 / 680 frames; `pq_B2_rbjam_c{0,1}_sheet.png`) |
| The same, the podium off (`SSX3_NET_PODIUM=0` on the three) | no queue; 320 hashes, 0 bad; over at 9,620 on the three, the same standings: the queue and its load move nothing |
| Marathon, Peak 1 Jam, 2 humans, forced, the fix | the queue at AI tick 32,921 in the frame the ring ended at, the ring off; 1 and 2 corrections after the ring's end, not rolled back, 1 dropped; 5,267 / 5,275 rollbacks; 1,110 hashes, 0 bad; over at 33,326 on the three (as 25.6); the podium on both (709 frames) |
| Snow Jam, Race, forced, the final build (the commit) | the queue in frame 14,534 (AI tick 14,535), the ring off, once; client 0: 4 corrections after the ring's end (AI ticks 14,529-14,534), logged and not rolled back, 1 dropped; 2,101 / 2,107 rollbacks; 497 hashes, 0 bad; over at 14,940 on the three, the standings as before the fix; `SCDAT.BIG` read 169 times; the podium on both (673 frames) |
| The sync test (offline, Snow Jam, 1 human + 5 AI, K = 8, `SSX3_SYNCTEST_WRONG=2`) through the podium, before and after the fix | 0 failures over 11,005 rollbacks in both; one queue, the ring off; over at race tick 11,419 in both, the same standings; the hash files the same on all 12,339 ticks but `rand.bx` (the presentation generator, out of the session's hash: DETERMINISM.md; it parts at the pre-race's AI tick 79, as between two real-time runs) |

Gates: the ELF and the hybrid build byte-identical (elf_check); fmt (2,110 calls, 0 short), override (26 / 202, 0
findings), traps 0, ODR within the baselines; the determinism audit 0 findings on both binaries at -O0 and -O2;
pun_check 91 283 55 0 1; the classic race identical at -O0 and -O2 (3,000 race ticks); net_selftest passed; win32 and
Linux link at -O0 and -O2. The fork's change: one commit (pc/net/rollback.cpp, netglue.cpp, podium.cpp / .h).

### 25.8 The results after an online podium; a rider who did not finish on the podium (round MPD, 2026-12-15)

**What a play test showed** (0.8.2, an All Peak Showoff, 2 humans; the user's client log): the user finished (race tick
94,254, 5,574,584 points), the other rider ran out the clock (126,001: DNF), the hub counted the user's win. On the
client: the podium with the user alone (`riders 0, -1, -1`), then the results read `Draw` with both riders DNF, and
the event seemed to start over. The log after the podium: `rider 0 did not finish (the clock): points 0`, then the
Showoff's result again, `a draw`, and the results' `the outcome line "Draw"; 0 DNF rows` (0 is normal: a Showoff's
rows show no DNF tag; the winner's row read "DNF" in the score column: shot `2_before`).

**Why.** The podium's script ends with each cast rider's part in it: `cRider::OnEndObjectUse` calls
`cRider::initAlways`, the game's reset for a new run. It makes the rider unfinished (`mFinishTime` -1, the
did-not-finish and the finish tick cleared, the metrix's points too) and puts it at its start gate (`initPath(1)`),
and for the game's time and points challenges (modes 5 and 6: the Marathon's) at the run's own start, riding
(`putAtStartpoint`). In the career this follows a podium only after a course event, behind the results' replay. Online:
- **Behind a Marathon run's results there is no replay** (`cOVStateManager_gotoOverlay`: events 6-11 start none):
  the live view showed the reset riders at the run's start, riding it again. That is the start over: in a Peak 1
  Showoff where both finished (the real clock), both riders rode the run again behind the results and rider 0
  re-finished with new points (6,220 for 5,950) while the results were up.
- **The clock.** The event's timer (`EventTimerTick`) stops at the race's end (`cRaceHandler::OnUpdate` counts in
  the race only). A run that ended on the clock left it past the limit, so the reset rider, unfinished again, timed
  out at its next update (`cRider::updateFinishTest`): the handler's DNF, the Marathon's ranking and the Showoff's
  result again (both DNF: a draw). The results screen came after and read that.
- **Course events** reset the same way (the riders to the start gate, static) but the replay hides it, and no clock
  runs there. The server never plays the podium (it exits at the race's end), so the hub's result was right.

**Not new in 0.8.2.** The podium came with 0.8.0 (rounds PO and MP, a83547e8 and 2be586f2, both in release
a8f36800); 0.8.1 to 0.8.2 changed none of the paths above (the drop-in's `rider_reset` hook at `initAlways`'s end is
inert after the race). Every online event with a podium has had the reset since 0.8.0; a Marathon run that ended on
the clock has had the "Draw" since then.

**The fix** (fork: one commit, the test switch in another; hook `net_podium_reset`, host-only, around
`OnEndObjectUse`'s `initAlways`): once this
race's podium has begun (it plays whole, is skipped or capped), the end of a rider's part in the script does not
reset the rider: it keeps the race's finish and result and stays where the podium left it, static (`MS_Static`,
`CS_Gate`). Only in a descriptor race, on the clients (the only machines that play it); the PS2 build is unchanged
(elf_check). A first try kept the reset and skipped only its start placement: the riders were left unfinished at
the start gate (logged positions), so the hook moved up to skip the whole reset.

**The podium's cast** (question 3). The PS2's rule (`AppendEndEventSequence`): the riders in places 1-3
(`cGameModeMan::iCharRank`), leaving out only a place past the riders allocated (a one-rider event: the champion
alone), with no test of a did-not-finish. The career has no case of a DNF on a podium (only a human times out, in
the time and points challenges, which have no podium in the career), but its rule casts a two-rider event's both
riders. Round PO left DNF riders out (a Showoff's winner stood alone). Now the career's rule: places 1-3, a DNF too;
none when nobody finished (a first place that did not finish: there is no champion; the places put every finisher
before every DNF in every format).

Tests (Linux -O2; offline: lockstep descriptor runs, slot 0 on the autopilot, slot 1 idle unless said; the test
switch `SSX3_MARATHON_CLOCK=S`, fork, a Marathon run's clock in seconds, on every machine of a test; rendered runs: the
software renderer, a frame every 30; frames in `~/ssx-scratch-backup/mpd/final/shots/`, scratch only, never in git):

| Run | Before (0.8.2) | After |
|---|---|---|
| All Peak Showoff (the user's case), the real clock (2,100 s) | P1 finished at race tick 98,078 (20,140), P2 out at 126,001; the podium P1 alone; after it `rider 0 did not finish (the clock)`, `a draw`; the results `Draw; 0 DNF rows`: the play-test log | the podium P1 and P2 (`riders 0, 1, -1`); no reset; the results `medals P1 gold; the outcome line "P1 wins"` |
| Peak 1 Showoff, clock 450 s (P1 finishes at 25,433, P2 out at 27,001); rendered | the podium P1 alone; P1 out at 27,409 after it, a draw; the results "Draw", P1 "DNF", over P1 back at the run's start, riding (shots 1-3 `before`) | the podium P1 and P2 (P2 on block 2); no reset; the results "P1 wins", P1 gold, over the riders static on the stage (shots 1-3 `after`) |
| Peak 1 Showoff, the real clock, both finish | P2 wins (10,965 to 5,950); behind the results both riders rode the run again; P1 re-finished with 6,220 | the same result; no ride again, no second finish |
| Peak 1 Showoff, clock 300 s: nobody finishes | a draw, no podium | the same (no podium: no reset) |
| Peak 1 Jam of 2 / of 4, clock 450 s | P1 out after the podium: "A tie for first", every row DNF, no medal | the podium 0, 1 (0, 1, 2); "P1 wins", P1 gold, 1 (3) DNF rows |
| Peak 1 Race of 2 / of 4, clock 800 s | P1 out after the podium: the results' rows all DNF, no medal | the podium 0, 1 (0, 1, 2); P1 gold, 1 (3) DNF rows |
| Peak 1 Race of 2, both ride (slot 1 on the input bot), the real clock | P2 gold, P1 silver; after the podium P1 finished again (41,871 after 41,870) | the same result; no second finish |
| R&B Slopestyle Jam (a course event), slot 1 idle | the podium P1 alone; the results "P1 wins" (the replay behind them) | the podium P1 and P2; the same results |
| Peak 1 Showoff, clock 450 s, `SSX3_NET_PODIUM=0` (no podium) | no podium, no reset: the results `medals P1 gold; the outcome line "P1 wins"` (the podium's end was the trigger; before 0.8.0 there was none) | - |
| Loopback (the race server, SIM lat 130 jit 30, and 2 clients; client 0 on the autopilot, client 1 idle), Peak 1 Showoff, clock 540 s on the three (at 450 s neither finished online) | PASS (1,094 hashes, 0 bad on each client; the standings equal): P1 finished at 31,351 (16,396), P2 out at 32,401; the podium P1 alone; after it, on both clients, `rider 0 did not finish (the clock)` at 32,841, `a draw`, the results `the outcome line "Draw"`: the user's case | PASS (1,094 hashes, 0 bad on each client; the race's end at 32,841 and the standings as before): the podium P1 and P2 (`riders 0, 1, -1` on the three); no reset on either client; the results `medals P1 gold; the outcome line "P1 wins"` on both |
| The sync test (offline, K = 8, `SSX3_SYNCTEST_WRONG=2`), Peak 1 Showoff, clock 450 s, through the podium and the results | - | `sync test passed: 0 failures over 27011 rollbacks` (9,004 with a wrong prediction); the podium P1 and P2, no reset, the results `the outcome line "P1 wins"` |

Gates (the fork's commit on 0.8.2's main): the ELF and the hybrid build byte-identical (elf_check); fmt (2,050
calls, 0 short), override (26 overrides, 213 hooks, 0 findings), traps 0, ODR within the baselines; the determinism
audit 0 findings on both binaries at -O0 and -O2; pun_check 91 283 55 0 1; the classic race identical at -O0 and -O2
(3,000 race ticks); net_selftest passed; win32 and Linux link at -O0 and -O2. Not run: a Windows run of the case (the
change is in shared code; no platform branch).

**Left.** A two-PC Marathon on the box with the next deploy (one rider finishing, the other out on the clock). No
podium when nobody finished stays (round PO's rule; the career has no such case). The test switch
`SSX3_MARATHON_CLOCK=S` stays in the fork (pc/net/marathon.cpp): every machine of a test needs it, the server too.

## 26. Free Ride's finish zones on every course; the reset at a finish zone (round FZ, 2026-12-14; fork issue #80)

The user's 0.7.3 play test: the Finish zones setting could not be changed on SSX Tricky and SSX (2000) courses, and
with it on, a rider who reached a finish zone was sent back to the top at once. Now the setting is the host's on
every course, and a finish zone offers a reset that the player takes with the reset button.

### 26.1 Why the setting was fixed

- **The client** (pc/hub/hublobby.cpp, the Rules sheet): the Finish zones row was fixed (shown, not changeable) on
  every Free Ride whose track is not a backcountry one: SSX 3's 14 courses and every Track Packs course (type 6).
  Both fits also forced the setting on: the client's `PcHubRulesFit` (locations 0-13) and the stub's `rules_fit`
  (0-13 and 22).
- **Why:** round FC's decision (17.2), which TO kept for the packs (23). With the setting off, a rider past the
  bottom of a trick course circles in its run-out for the rest of the session. With it on, the old reset sent the
  rider back 180 ticks after the line, so nobody was stuck. The reset button below fits both cases, so the setting
  is now changeable everywhere.

### 26.2 Each course's finish zones (its own data)

- **SSX 3's courses:** the game's own finish event on the course's race line, as in the 2003 game.
- **The imported courses:** the finish events on the race lines the importer reads from the source game's own data
  (`race.json`'s `track_paths`, IR.md; Tricky's track code 9, SSX (2000)'s race-line code 10). The compiler writes
  them into the `_F` world's path file. A course with no race chunk would get compile.py's stand-in path, which has
  no events (`race_blocks`). That course would have no finish zone: with the setting on, no prompt and no reset (the
  setting changes nothing). None of today's 20 courses is like that. Each importer run (fork main, the user's discs)
  gave:

| Pack | Courses: race lines, finish events (the race line holding them) |
|---|---|
| SSX Tricky | Garibaldi 14, 4 (5); Snowdream 5, 2 (3); Elysium Alps 14, 1 (7); Mesablanca 9, 1 (4); Merqury City 12, 1 (6); Tokyo Megaplex 4, 1 (1); Aloha Ice Jam 8, 1 (3); Alaska 14, 1 (7); Untracked 6, 1 (4); Pipedream 2, 1 (1); Trick Tutorial 1, 1 (0) |
| SSX (2000) | Warm Up 5, 1 (4); Snow 8, 1 (2); Elysium 8, 1 (7); Mesa 11, 1 (4); Merqury 6, 1 (4); Megaplex 4, 1 (3); Pipe Dream 3, 1 (2); Aloha 4, 1 (2); Untracked 7, 1 (3) |

- **Tokyo Megaplex** counts its finish after the three laps (FR2's lap gate, which runs online too: Tricky's counter
  4 -> 3 -> 2 -> 1 in the run). **Trick Tutorial**'s finish line is the jump's landing, about 15 s from the gate.

### 26.3 The reset at a finish zone

- **The offer.** With the setting on, a rider who crosses a finish line (the game's `PE_FinishLine` path event, hook
  `freeroam_finish`, which also keeps the game's finish out) is offered a reset: `sSim.zone[r]` (rollback state, in the
  page `sSim`). The rider rides on. While the local rider has the offer, the HUD shows `Press <reset> to reset`
  (pc/net/frprompt.cpp). It uses the NIS skip prompt's text-and-picture line (Press, the `@skip` button token, to skip:
  its FE font, size, colour, layer and 2-pixel stroke) at the spectate prompt's place. The button is the button page's
  Select picture ("btsl"), which the host redraws for the device in use (INPUT.md "Button prompts"): the DualShock's
  Select, an Xbox pad's View, a PS4's Share, a PS5's Create, a Switch's Minus, or the key bound to Select (Tab by
  default). The line's picture table (`gTextPictDB`) has no Select, so the line is laid out with L1's tile (the same 28
  x 16) and that segment then draws the l1 record with Select's texture coordinates. The offer stays until the player
  presses or the session ends. Later crossings change nothing.
- **The press** is the game's own reset input (DATA/CONFIG/INPUT.MAP `ResetPath = Select.pressed;`, cInput state
  46). It is read at the tick's input (`PcNetFreeRideTickInput`, pc/hooks.cpp), after `PcRaceTickInput` has set every
  slot's pad from the networked sample, on re-simulated ticks too. So the server, every client and a rollback see the
  same press on the same tick: no client-only teleport. While a rider has the offer, the game's own reset for that
  rider (`cRider::checkForReset`: back to the last reset point) is swallowed (hook `freeroam_reset`, one host-only
  line in src/seg/seg_14B10.cpp), so one press does one thing. Away from a finish zone, or with the setting off,
  Select is the game's own reset, as before.
- **The reset** (`Respawn`, at the tick's end): FC's `initAlways` + `cleanupAfterPutAt(1)` at the session's start (a
  course's gate spot or row, a backcountry start point). The run's points start again from 0, and the path (a lap
  course's laps) from the start. On a course this happens on the next tick. A backcountry rider far from the start
  first brings the start's location back into the world: it becomes the rider's next location, ahead of the other
  riders' next locations when the pool is full (`Wanted`). The reset waits for that commit (32 ticks or more), so
  every machine resets the rider on the same tick.
- **Past the zone, with no press:** the rider rides on, as with the setting off (17.1). Past Snow Jam's bottom it
  reaches Peak 1's station (location 18), past CRA3's location 20. On the trick courses and BRA2 it circles in the
  run-out, and on the backcountry it rides on down the peak. Every imported course ends in a closed finish area,
  where the rider rides around until the player presses (offline, 2 scripted riders: on Snowdream, Mesablanca, Aloha
  Ice Jam, Untracked, Pipedream, Tokyo Megaplex and Trick Tutorial they stay on the area's flat, a few dozen metres
  across, for the 10,000-15,000 ticks after the line; Garibaldi's rider slows down in its run-out).
- **The session's end:** the timer or the host's End, on every course. The backcountry's old end (every rider has
  crossed a finish line, FR's) is removed: a rider who crossed may ride on or reset, so the session no longer ends
  under them. The server's line still says which riders finished (`finished 1 0`), and the session's last line
  counts the resets.
- **With the setting off:** no offer, no prompt and no reset. The line counts for nothing (17.1: where each bottom
  leads).

### 26.4 What was built (fork, round FZ)

| Part | Where | What |
|---|---|---|
| The setting | pc/hub/hublobby.cpp (the Rules sheet: the row is no longer fixed on a course; its help line), pc/hub/hubrules.cpp `PcHubRulesFit`, tools/online/ssx3hub/courses.py `rules_fit` | the host's choice on every course, SSX 3's and the packs'; the default stays on |
| The offer and the reset | pc/net/freeride.cpp `PcHook_freeroam_finish`, `PcNetFreeRideTickInput`, `PcNetFreeRideTickEnd`, `Respawn`, `Wanted`; `sSim.zone`, `startLoc`, `resets` | 26.3; FC's 180-tick reset and the backcountry's "every rider finished" end removed |
| The game's own reset | hook `freeroam_reset` (src/seg/seg_14B10.cpp `cRider::checkForReset`, one host-only PC_HOOK line) | swallowed for a rider with the offer, or after it pressed |
| The prompt | pc/net/frprompt.cpp `PcNetFreeRidePromptRender` (from host/gfx/uigroups.cpp, after the spectate prompt) | `Press <reset> to reset` for the local rider while it has the offer; the HUD state and one view only; not with the debug menu's HUD toggle off |
| Tests | tools/online/track_check.sh `--finish 0\|1`, `--reset-at T,...` | a free ride's finish zones off or on; the client's pad presses Select at those race ticks |

### 26.5 Tests (Linux -O2 unless noted)

| Run | Result |
|---|---|
| Loopback (track_check, a race server and one client; slot 1 on the server's bot), Snow Jam, finish zones on, 600 s, the client presses Select at race tick 17,000 | PASS: 1,199 hashes, 0 bad. Rider 1 offered at AI tick 10,801, never pressed (rides on); rider 0 offered at 14,101, presses at 17,000 on the server and the client alike, reset to the gate at 17,001 (3,460 points before, 0 after); offered again at 30,061 and not taken; the timer's end at 36,000 ("finished 1 1") |
| Loopback, Trick Tutorial (Tricky), on, 100 s, press at 2,000 | PASS: 199 hashes, 0 bad. Rider 0 offered at 952, presses at 2,000, reset at 2,001; offered again at 2,919, not taken; rider 1 offered at 972, never pressed; "1 resets at a finish zone" at the timer's end |
| Loopback, Aloha Ice Jam (Tricky), on, 450 s, press at 13,000 | PASS: 899 hashes, 0 bad. Rider 1 offered at 9,532, not taken. Online, rider 0's scripted ride did not reach the line before 13,000 (offline it crossed at 11,900), so its press was the game's own reset there, and it never crossed in the session ("finished 0 1") |
| Loopback, Snow Jam, finish zones off, 300 s, press at 16,000 | PASS: 599 hashes, 0 bad. No offer, no prompt; the line counts for nothing ("finished 0 0"); the press is the game's own reset (the points kept: 3,460); a rider rides on past the bottom (1 commit); "0 resets at a finish zone" |
| Loopback, Trick Tutorial, off, 100 s, press at 2,000 | PASS: 199 hashes, 0 bad; no offer ("finished 0 0", 0 resets) |
| Offline lockstep, Snow Jam, 2 humans, on: rider 0 presses at 15,000, rider 1 the game's own reset at 3,000 | rider 1's early press is the game's own (no offer yet: not swallowed); rider 0 offered at 14,461, presses at 15,000, reset at 15,001, offered again at 28,621 (not taken: on to location 18). The sync test (`SSX3_SYNCTEST=8`, a wrong input every 2nd rollback): 0 failures over 31,978 rollbacks; its per-tick hashes identical to the plain run's (rand.bx aside) |
| Offline, the backcountry (Peak 1, location 14, start 0), on, the pool cut to 80 blocks | the finish line at about 13,500 (the session used to end there once both had crossed). Rider 0 presses at 23,000 at location 8 with 14 evicted: the start becomes its next location, the commit loads 14 at 24,612, the reset at 24,613; rider 1's at 30,000 from location 17 the next tick. The sync test: 0 failures over 35,914 rollbacks, the hashes identical |
| The Windows exe (D3D11, hidden, lockstep), the Snow Jam run above | the same ticks as Linux (14,461, 14,761, 15,000, 15,001). Frames: "Press [Tab] to reset" (button_prompts keyboard), "Press [Share] to reset" (ps4); Linux's software back end: the DualShock's grey Select |
| The importers (fork main, the user's discs) | 26.2's table: every course of both packs has its finish events |
| Offline, the 11 Tricky courses, 2 humans, on, no presses, 30,000 ticks | every course but Elysium Alps crosses its line (Trick Tutorial at 907-952, Pipedream 8,202, Aloha 11,569, Snowdream 14,240, Mesablanca 15,413, Garibaldi 15,951, Untracked 16,354, Megaplex 21,657 after its three laps, Alaska 25,926, Merqury City 26,868 (one rider)); the riders ride on in the finish areas (26.3) |
| Offline, the 9 SSX (2000) courses, the same | every course but Elysium crosses its line (Pipe Dream 6,085, Snow 11,554, Aloha 12,834, Warm Up 16,068, Mesa 20,153, Untracked 20,523, Megaplex 22,225, Merqury 29,483 (one rider)) |
| Offline, Elysium Alps (Tricky) and Elysium (SSX 2000) with the input bot (`SSX3_TRACK_AUTOPILOT=1`; the scripted ride never reaches their lines) | offered at 20,148 and 19,611: all 20 imported courses' finish zones are reached |
| Offline, Tokyo Megaplex, rider 0 presses at 22,500 | offered at 21,657 after the three laps; reset at 22,501; the next run counts its laps again from the start (the marker 4 -> 3 at 417,145 cm left, as the first run's) |
| hub_stub --self-test | OK (the new check: the finish zones switch off on a course; `rules_fit` keeps 0 at 15 and 22, 1 at 8) |

Gates: elf_check byte-identical (the hook's line in src/ is host-only); the determinism audit 0 findings on both
binaries at -O2 and -O0; fmt_check 0 SHORT; override_check 0 findings (200 hooks); trap_check 0 (-O2, -O0);
odr_check within its baselines (-O2 0 of 9 outside, -O0 0 of 4); pun_check 91 283 55 0 1 (as before); classic_check
identical at -O2 and -O0 (3,000 race ticks); net_selftest PASSED; win32 and Linux link at -O2 and -O0. Frames
(game frames, kept in the round's scratch backup, never in git): the prompt with the keyboard's Tab, a PS4 pad's
Share and the DualShock's Select; the rider at the gate after the reset.

### 26.6 Open

- The user's verdict on the round's decisions (TODO.md (private notes)): the offer stays until the player presses (no time-out, no
  second prompt after another crossing); the backcountry's "every rider finished" end is gone; the default stays on.
- The prompt is English only, as the other pc/net prompts. In split screen (offline only) it is not drawn: online
  Free Ride has one view per machine.
- Online, a rider's scripted ride (forward, a jump every 5 s) did not reach Aloha Ice Jam's line in the loopback; a
  player steers. Not a fault of the course (offline the same ride crosses at 11,900).

## 27. Online Free Ride's sit-down start (round GS1, 2026-12-21; port/RIDER.md "The sit-down start")

Every online Free Ride's rider starts sitting (the career's Big Challenge idle) and gets up when its own player pushes
up: the game's doSit reads that rider's gate command from the tick's input, so each player goes when ready, the
server and the clients alike (a re-simulation reads the same inputs). No countdown, as before. A finish zone's reset
sits the rider again. The server's input bot for an absent human holds the stick up at the sit, so that rider gets up
at once and rides as before (pc/net/netglue.cpp PcNetGlueBot). The courses with the timed countdown start
(Tricky's Untracked and Trick Tutorial, SSX (2000)'s Untracked) offer no online event but Free Ride today.

Round GS1b: the start rides on the descriptor's `sit_start 1`, which the race server adds (port/RIDER.md "The
descriptor's sit_start 1", REPLAYS.md 19): a log made before (0.9.9 and earlier) has none and re-runs with the old
start, as it was raced. Measured on the 0.9.9 hub (the same rules as fork main's): the pack tracks offer Slopestyle
(Jam, Showoff) only with a Showoff clock, and Tricky's Untracked and Trick Tutorial have none (the Tutorial's worlds
are Big Air and Free Ride, Big Air is not offered on a pack track), SSX (2000)'s Untracked has a Free Ride world only;
the matchmaker's pool takes the same rows. So no online event with a board, a replay or a kept log has ever run on
these courses, and Free Ride, the one that has the sit-down start everywhere, has none of the three (`board_of`:
"Free Ride (no objective)"; `replay_reserve`: never Free Ride; the kept logs are top-10 runs only): only its server's
own log in the race's runs folder, which nothing re-runs unless asked.

Round GS1c (2026-12-22): the countdown start's riders now push off at their get-up's halfway (AI tick 131, every
rider on the same tick), roll on with no control and take their controls at GO (the cruise control reads the pad from
tick 181, GO!'s first frame); Free Ride's start is unchanged. It rides on the descriptor's `sit_start 2`, which the
race server writes since GS1c; a `sit_start 1` log (0.9.10's) keeps GS1's held get-up and re-runs as raced; a build
before GS1c refuses `sit_start 2`. Online it reaches only a descriptor-made event on those three courses (Jam on a
freestyle world, Race on a race world): the hub offers none of them, as above. Measured with a Windows D3D11 client and
a Linux client in one Jam on Tricky's Untracked: 0 bad hashes on both, the two clients' countdown traces identical tick
by tick; port/RIDER.md "The countdown start's roll", REPLAYS.md 19.

## 28. A solo event's Restart (round SR1, 2026-12-21; the user's bug list for 0.9.10)

The user: a solo online event (one human) is practice, so it should restart as quickly as offline; a restart vote for
events with 2+ humans may come later (leave a seam), but only the solo restart is built now.

### 28.1 What the player sees

- **The pause menu** of a solo event: Return, Restart, Options, Quit (a private lobby's host also has End Match
  before Quit). Restart keeps the game's own icon (rstarticon); End Match, which had borrowed it (round PM: no online
  menu had Restart), takes sessionicon (an S) in a menu that has Restart. Events with 2+ humans keep no Restart.
- **Restart** opens the game's own dialog. Its Yes closes the menu and asks the race server. A dark card ("RESTARTING",
  the heat card's backdrop and title) fades in at once (300 ms) over the race, which runs on under it until the
  server's restart tick (about half a second). The event then restarts under the card, and the card fades out as
  the countdown begins. On loopback the card was up 1.4 s from the attempt's end. No loading screen: the event
  restarts as the game's own Restart does offline (cGame::restart), and as a match's next heat does online.
- A request the server does not grant (the finish came first, the match is ending) lets the card fade out after
  2.5 s; the race goes on.

### 28.2 How the server restarts the event (the decision)

Two ways were weighed:
- **A new race on the same server and seed.** That means a new load (10-20 s with the loading screen), the hub's
  hand-off again and a second session.
- **A reset of the running race. Chosen.** It is the heat path (cGame::restart under the race's load and barrier;
  pc/net/race.cpp), which is deterministic, fenced against rollbacks, and already proven by every heats match.

The flow (every machine reaches the same result from the same inputs):
1. **Client.** The dialog's Yes (hook net_end_yes, type 0: the game's own restart never runs online, a re-simulated
   Yes included) sends RESTART (protocol 16, kNetMsgRestartReq: the stage the request is for), three datagrams as
   END's.
2. **Server.** Before closing its next tick C, ServerRestart (pc/net/netgame.cpp) grants it when the request is for
   the stage under way and PcNetMatchCanRestart says yes: a solo event (one human; not a Free Ride, a Marathon run or
   a career event), riding (not before the start, between heats or past the finish), no host's end due, no restart
   under way, fewer than 50 restarts. The grant is a frame flag, kNetSlotRestart, on the slot in frame C:
   simulation input, so FRAME, the input log, a rejoin's catch-up and a re-run all carry it with no new field. Each
   refusal is logged with its reason.
3. **Every machine** then restarts at R = C + 32 (kPcMatchCommitTicks, as the host's end):
   - the server right after closing C;
   - a client while reading its newly confirmed frames before it runs a tick (its prediction reaches at most 22 ticks
     past its confirmed tick, so no client has run R yet);
   - a re-run, and the replay viewer, from the log.
4. **At R**, if the game flow still rides, the attempt ends (sSim.endTick = R; "[match] restart N at race tick R").
   Otherwise the event's end came first and the restart is void.
5. **R and R + 1** run in lockstep on a client. Once R + 1 is confirmed, the card is up. Once it is opaque (a server
   at once), AttemptRestart (pc/net/match.cpp):
   - clears the match's heats, results and standings;
   - goes back to heat 1 with the load's seeds (not a heat's);
   - restarts the event (PcRaceEventRestart: cGame::restart, a rollback fence).
   The barrier and the server's START follow, no sooner than the card's 1 s showing, and the run's first race tick
   is R + 2.
6. **Race ticks run on** across the restart, as across heats. The session counts a stage per heat start, restarts
   included (PcNetMatchStage: START's and READY's heat byte, the per-heat keys). PcNetMatchHeat stays the match's
   heat. 50 restarts keep the stage under 255.

**The vote's seam.** The server keeps each human slot's newest request (PcNetServer.restartReq). RestartVotes(stage)
decides which request carries: today the one request of a solo event, since 2+ humans are refused in
PcNetMatchCanRestart. A vote would count those slots there (a majority, a time to answer), drop the 2+ humans
refusal, and grant through the same frame flag. No client or replay change is needed: every machine restarts on the
flag.

### 28.3 The other modes

| Event | Restart |
|---|---|
| Race (one heat) | From the countdown at the gate (a backcountry Race's first attempt drops in from the helicopter. A restart starts as a later heat does: `dropin 2` held in the air above the riders' spots, else at the gate) |
| Heats (2-3; races and trick events) | Always from heat 1, from any heat: the abandoned attempt's finished heats are dropped with it |
| Slopestyle, Big Air, Super Pipe (solo; a Jam of one) | As a Race. The heat clock starts again at the run's first tick (HeatClock), an imported course's clock is set again (keyed by the stage), the format's per-heat state is reset (PcNetFormatHeatRestart) |
| Free Ride | No Restart (no objective; its finish-zone reset is section 26's) |
| Marathon runs | No Restart (offline, the game reloads the peak for its Restart. Online the run is one clock) |
| Career events | No Restart (pc/ctm's own heats and Quit) |
| 2+ humans | No Restart row; a request is refused (<not a solo event (a restart vote is not built)>) |

### 28.4 The abandoned attempt: the hub, boards, replays and the check

- **The hub** (tools/online/hub_stub.py, HUB.md 79). The run's results come from the race server's log after its
  last "[match] restart" line (run_text): the heat lines, the finish crossings from R + 2 on, the riding lines
  (XP's ride time) and the standings' AUTO. An abandoned attempt has no board entry, no race_heats row and no ride
  time. A solo race's heats go into the records at the race's end, not live, so an attempt's finished heat never
  reaches a board before a restart drops it. The race's row and outcome are the run's. The server's time limit starts
  again at each restart (at most 180 min in all).
- **The input log** keeps every frame from tick 0, all attempts included: a re-run must simulate them. Its header
  describes the run: its heats line starts at R + 2 (heat 1's first tick) and its finish lines are the run's. At the
  restart's start the server resets the log's heats and crossings, and the finish lines' heat is the match's.
- **Replays.** The kept log and its replay are the whole log. The viewer fast-forwards the abandoned attempts at its
  start, as its skip does (the log's first heat starting after tick 0 marks them); its skip then goes to the run's
  heats.
- **inputlog_check** compares the re-run's crossings and heats after its last restart line with the log's (the
  state hashes over the whole log, as before).

### 28.5 Measured

| Run (Linux -O2, loopback: a race server and one headless client) | Result |
|---|---|
| Race (Snow Jam, 5 AI), restarts at race ticks 1,500 and 1,500 of two attempts (SSX3_NET_RESTART_AT) | R = 1,532 and 3,066; the runs start at 1,534 and 3,068; the card up 1.4 s each; the race finished (17,415 ticks); 580 hashes checked, 0 bad; the log's heats line 3,068, its finish line the run's |
| inputlog_check on that log | re-run 0 .. 17,415 in 21.9 s; 580 hashes, 0 differ; crossings equal: MATCH |
| A 2-heat trick event (best of 2), restarted in heat 2 at its tick 600 (2:600) | attempt 1's heat 1 (1,947) and heat 2 abandoned at 2,572; the run's heats from 2,574 and 4,566; ended complete; 258 hashes, 0 bad; inputlog_check MATCH (258 hashes, 2 crossings) |
| A request before the start | refused: <not riding (before the start, between heats or past the finish)> |
| 2 humans (slot 1 the server's bot) | refused: <not a solo event (a restart vote is not built)>; the race unchanged |
| The pause menu (SSX3_PAUSE_AT=1500, keys D X U X: Restart, Yes; software frames) | the request sent at 1,755, R = 1,786, the run from 1,788; frames: the menu with its Restart row, the game's dialog, the card over the race, the card over the gate, the countdown |
| Forced rollbacks at the lockstep (SSX3_NET_FORCE_ROLLBACK=lock, lat=130,jit=30) | R = 1,531: the lockstep ticks 1,531 and 1,532 each rolled back one tick; the run from 1,533; 203 hashes, 0 bad; the server: desyncs 0 |
| Windows (-O2 exe) through a local hub (hub_check, a 1-human lobby race, the pause keys) | the restart at 1,788 (run from 1,790); the hub: <restart 1: the run starts again>; the run's finish on the board (race-ara1 #1); 534 hashes, 0 bad; hub_check PASS |

**Is a restarted run a fresh run?** Not bit for bit. Measured from the per-tick rider positions of two re-runs, a
fresh race against a restarted one with the same (neutral) inputs:
- The fresh race and the restarted race's first attempt are identical.
- A restarted attempt starts with the riders a few centimetres from the fresh load's spots (13 cm for rider 0). The
  game's restart stands them at the gate after 3 ticks of pre-race; the load's pre-race runs 419.
- Two restarted attempts are identical for 226 ticks, then part by a float's last digit: cGame::restart leaves some
  state from the attempt before, as it does between heats and offline.

So a restart is the same kind of run as a match's later heat, which boards already take. It is deterministic,
server-authoritative and re-run exact: inputlog_check MATCH. Its AI is seeded as the load's, so nothing in it is
systematically faster. The finish times of the two runs above differ (13,727 against 15,029 for the human rider)
because with neutral input the human rider crashed more in one (more ticks in a crash's motion state); the AI
riders' times moved with the human rider's.

### 28.6 Open

- The vote (the seam above), for events with 2+ humans.
- End Match's icon beside Restart (sessionicon) is this round's choice; the user left it to our judgement
  (2026-12-22): it stays, since the other free icons (transport, map, messages, radio) each belong to a real pause
  option the career's menus show (pc/net/pause.cpp lists them; fork issue #45).
- A restart that comes after the human rider's finish is refused ("past the finish"), as offline's Restart is not in
  the results' menu online.

## 29. Both Untracked courses as backcountry courses, Trick Tutorial as a Big Air course (round BC1, 2026-12-22; 0.9.11)

The user's ask: SSX Tricky's and SSX (2000)'s Untracked are backcountry courses, as Happiness, Ruthless and The Throne
are, and SSX Tricky's Trick Tutorial is a Big Air course, as Crow's Nest, Launch Time and Much-2-Much are: the same
events by the same rules, online and in the Track Packs menu. The hub's half: HUB.md 88; the menu's: tracks/FE.md 4; the
SSX (2000) converter's: tracks/OG.md 37.

### 29.1 The kind of a course

- **One table** in the game, `kCourseKinds` (pc/tracks/packs.cpp): `TRK_UNTRACK` and `OG_UNTRACK` backcountry,
  `TRK_TRICK` Big Air; any other imported course is a race course (`PcPacksCourseKind`, by engine name). The hub's twin
  is `PACK_KINDS` (its self-test compares the two). It is a table and not data because neither source game offers these
  events there: Tricky's Untracked and SSX (2000)'s are Free Ride only, the Tutorial a lesson. A pack course's Jam and
  Showoff used to mean Slopestyle everywhere; now its event comes from its kind (`PcHubPackType`, `track_event`).
- **What asks the kind** (every place that tested 14-16, or that a pack's trick event is Slopestyle):

| Where | Before | Now |
|---|---|---|
| pc/net/track.cpp `PcNetTrackCheck` | the freestyle world runs Slopestyle | the kind's event: Slopestyle, the backcountry's trick event (mode 6, event 5), Big Air (2 / 3); no Race on a Big Air course |
| pc/net/format.cpp `ImportedClock` | the course's Showoff clock (0: untimed) | the event's clock (29.2) |
| pc/net/format.cpp, freeride.cpp (the start places) | the gate's row on 14-16 | also a row on both Untracked (29.3) |
| pc/net/announcer.cpp | no PA on 14-16 | `PcNetBackcountry`: both Untracked too (any event) |
| pc/hub/hubrules.cpp, hublobby.cpp, hubload.cpp, hubvote.cpp | "Backcountry" and the AI riders' default off on 14-16 | `PcHubBackcountry`, `PcNetBackcountry`: both Untracked too |
| pc/hub/hubtracks.cpp | every pack course of type Track Packs | its row's type is its kind's (the card's heading, its modes' events); the wire's stays `pack` |
| pc/tracks/music.cpp | a pack event's songs are Snow Jam's list | the backcountry's or Big Air's list (Free Ride: as before) |
| 14-16 only, unchanged | | the helicopter, the drop-in (dropin.cpp, race.cpp), the opening (intro.cpp), Free Ride's start points, the Marathon, CTM, Jam's pickups; no podium on either (podium.cpp) |

### 29.2 The rules: SSX 3's, and what the source games have

- **Race** (both Untracked): the online Race (mode 0, event 0), 2-6 humans, heats, contact, the AI riders off at first
  and the host may turn them on (HUB.md 49.1). It rides the course's race world.
- **The trick event** (both Untracked): SSX 3's Rival Points event (mode 6, event 5, `cGMRivalPointHandler`), as on
  14-16: Jam (1-6, ghosts) and Showoff (1v1); the hub offers no contact version without a format on 14-16 either. One
  clock of **300 s**, no checkpoints: simDB's value, the same in all three backcountry rows (14-16). *The source games' data:*
  Tricky's course table has 0 for Untracked (no Showoff clock); SSX (2000)'s table has 660 s (66,000) at Untracked,
  though its front end never offers Showoff there. Used: SSX 3's 300 s, as the user asked for SSX 3's rules.
- **Big Air** (Trick Tutorial): mode 2, event 3 as Jam and Showoff, 2 heats by default. One clock of **60 s**: simDB's
  value, the same in all three Big Air rows (8-10); Tricky's table has 0. A run ends at the finish or when the 60 s are
  up (did not finish, 0 points), as SSX 3's. No goal or medal: 29.4.
- **How the Tutorial feels against SSX 3's three:** about half as long. The autopilot reaches the finish 16 s after GO
  (one ramp and a landing) against 27, 30 and 39 s at Launch Time, Crow's Nest and Much-2-Much; the 60 s clock never
  matters there. A rider holding forward with a jump and a grab every 2.7 s scored 770-840 in a heat against 1,080-4,821
  on SSX 3's.
- **No drop-in** (`dropin` is never written for them): there is no helicopter. Every start is the sit-down countdown
  start (pc/sitstart.cpp's `kCountdownCourses` names all three courses).

### 29.3 The start places

- **1v1 and two riders:** the course's own lanes: Tricky's centred lanes 2 and 3 (113 cm apart), SSX (2000)'s lanes 0
  and 1 (214 cm).
- **3-6 riders on an Untracked** (`PcNetPackRowSpawn`, format.cpp `kPackRows`): the course's six lanes can't hold them
  (Tricky's stand as little as 21 cm apart, three of its freestyle lanes on one point; SSX (2000)'s lanes 2-5 hang
  outside the aircraft, two of them facing back). As on 14-16, riders 0 and 1 take the two 1v1 spots and riders 2-5
  places beside them, but not 250 cm outward: there is no room (the ground was measured on a 50-100 cm grid). Tricky's
  race starts in an aircraft's hold 8 m wide, its trick event on the slope under it: one row, 120 cm apart. SSX (2000)'s
  starts in a hold 5 m wide at its opening: two rows of three, 107 cm apart, the second 5 m behind the first (right
  behind it a rider sat in the front row's camera).
- **Trick Tutorial:** the course's own six lanes (180-187 cm apart).
- **SSX (2000)'s riders in game modes 5 and 6** both stood on lane 0: `cRider::initAlways` names each rider's own point
  on 14-16 only, one point for all anywhere else; Tricky's centred lanes hid it. `PcTracksStartLane` names them now.

**The starts under `sit_start 2`** (the riders sit, the push at AI tick 131, control at 180, GO! drawn from 181; offline
lockstep, `SSX3_SIT_TRACE`, no pad; every rider sits from the first frame, none lands before GO). *(Round BC1b: SSX
(2000)'s two rows are as BC1 built them; its riders 0, 2, 3 and 5 then landed bent over on their hands. 29.7 has the
cause, the fix and today's numbers.)*

| Start | At GO (tick 180) | Then |
|---|---|---|
| Trick Tutorial, Big Air, 2 and 6 riders | 54-55 km/h on the snow, 9.3 m rolled | on the snow; the nearest two 180 cm apart |
| Tricky's Untracked, the trick event, 2 and 6 | 46-48 km/h on the snow | on the snow; 99 cm (ghosts) |
| Tricky's Untracked, Race, 2 and 6 (and the rival race) | 43-44 km/h, in a hop off the hold's edge (0.2 s, 0.4 m) with control | down again at ticks 185-189 at 43 km/h, no bail; then the hold's end, a jump of its own |
| SSX (2000)'s Untracked, front row (2-6 riders) | 49-58 km/h, in the air with control | over the edge at ticks 132-139, landing at 197-206 (0.3-0.4 s after GO), a fall of 11 m along the slope |
| ... back row (4-6 riders) | 24 km/h, still in the hold with control | over the edge at 182-185, landing at 248-251, 0.8 s after the front row |

SSX (2000)'s Untracked so looks like SSX 3's own drop-in: out of an aircraft, GO! in the air. It keeps `sit_start 2`'s
ticks as every course, with a direction of its own (29.7); the user's to judge (the strips of the review folder).

**Every heat and a Restart start as heat 1** (pc/sitstart.cpp `FreshGround`): round GS1c had seen a later heat's push
leave the riders at 15.7 km/h, not 20.6. The rider's front was right; the ground motion's gain of focus took the push for
a landing within 40 ticks of leaving the ground (`cGroundMotion::gainFocus`: the speed times 0.7), because the tick a
rider last left the ground was still the last run's while the AI's tick starts at 0 again. The push clears that tick and
the three other things a run leaves that the first steps read (the section last ridden, the held jump, the smoothed
heading): heat 2 then rides heat 1's positions and speeds exactly to GO + 20. `sit_start 1` is unchanged: a whole
Untracked jam with it, before and after, 0 of 14,230 ticks differ.

### 29.4 Offline: the Track Packs menu

- **Backcountry Race** (the course's "rival" mode, until now listed and greyed): SSX 3's rival race (mode 5, event 4,
  `cGMRivalTimeHandler`): the player against Mac (Griff when the player rides Mac), retail's rules page, pre-event,
  results and gold for a win. Tricky's Pipedream lists the mode too (the user's list of 2026-12-05), so its Rival
  Challenge starts as well.
- **Backcountry Jam** (its freestyle mode): Happiness Jam's rules since round T5F4 (tracks/FREESTYLE.md 8.1) on
  Tricky's; now on SSX (2000)'s too.
- **Big Air** (Trick Tutorial): one run alone against the 60 s clock; the best score is kept (pc/freestyle.txt, rule
  `bigair`). SSX 3's single event ranks the rider against five simulated scores and gives the medals by them, from
  simDB's row of each course: there is no such row for this course and Tricky has no Showoff medals for it either, so
  there is no opponent, goal or medal (none was invented).
- **Multi Play:** the two-player Slopestyle and Big Air take the event's clock too (hook `freestyle_multi`): location 22
  has no row in simDB, so they had none.

### 29.5 Older clients and old logs

- **An older client never enters these events:** the hub lists them only for a client that says it has them, a start
  with an older member is refused by name, and an older race server or client refuses the descriptor itself
  (`PcNetTrackCheck`: a freestyle world takes a Slopestyle only) or its build (reason 2). HUB.md 88.2.
- **Old logs:** no kept log or replay is on these events (they did not exist; Free Ride keeps none). Every other
  course's events are untouched; SSX 3's backcountry is identical (29.6).

### 29.6 Tests

*(Linux -O2 unless said; the race through the hub: tools/online/hub_stub.py, its race server and headless clients on
loopback, 35-85 ms and 8 ms jitter, the autopilot, or a pad script with a jump and a grab where points are needed.)*

| Run | Result |
|---|---|
| Race, 2 humans, 2 heats | Tricky's: both heats home (13,515 / 14,273 and 27,774 / 28,184); SSX (2000)'s: 1,107 hashes each; 0 bad |
| Race, 6 humans | SSX (2000)'s: all six home (15,661-19,621), 668 hashes each, 0 bad; Tricky's: five home (13,219-16,267), the sixth's autopilot stuck to the run's time-out, 1,918 hashes each, 0 bad |
| Race, AI riders on | SSX (2000)'s, 1 human + 5 AI: 580 hashes, 0 bad; Tricky's, 2 + 4 AI: one human home, the other's autopilot stuck to the time-out |
| The trick event: Jam with 3, Showoff | both courses: 566-616 hashes each, 0 bad; the 300 s clock ends a rider who has not finished; points on both boards |
| Big Air: Jam with 3 and with 6, Showoff, 2 heats each | 105-133 hashes each, 0 bad; runs of both heats on the board |
| A solo Restart (heat 1; Big Air also in heat 2) | all three courses and Crow's Nest: the match rides to its end, 185-1,248 hashes, 0 bad |
| The boards | rows on all five (`race-tricky-62d32c80a8fb`: the kept hash's; `bcjam-tricky-...`, `race-ssx-0bf1275cef64`, `bcjam-ssx-...`, `bigair-tricky-6f5d7e077ea1`) |
| inputlog_check, every kept log | MATCH (11 logs, their scores and times too); the replay viewer on a Big Air Showoff: 105 hashes, 0 differ |
| Old logs | 0.9.9's Free Ride on both Untracked (SSX (2000)'s on its earlier conversion) and 0.9.10's on Tricky's: MATCH |
| Rollback sync test (K 8, every 2nd tick mispredicted) | 0 failures: Tricky's Race (2 + 4 AI, 16,171 rollbacks), SSX (2000)'s Race with 6, Tricky's Jam with 3, SSX (2000)'s Showoff (9,171 each), Big Air with 6 over 2 heats (4,102) |
| Windows -O2 = Linux -O2 | offline lockstep, 5 events on the 3 courses, 4,144-5,185 ticks: the simulation identical; a Windows client on the Linux race server (Big Air Showoff): PASS, 87 hashes, 120 rollbacks, 0 bad |
| Unchanged courses (compare_runs, main against the round) | identical: Happiness's, The Throne's Race and Ruthless's Jam, Happiness's Showoff with their drop-ins, Crow's Nest's Showoff (the simulation); Garibaldi's and Mesa Blanca's Race, Snow Dream's and Pipedream's Slopestyle, Tricky's Untracked Free Ride |
| The computers in the Race (1 human standing, 5 AI, seeds 1-4) | 5 of 5 finish on both: 13,560-25,380 race ticks on Tricky's, 15,960-23,700 on SSX (2000)'s. (Tricky's "3 of 6 finish", tracks/TRICKY.md, was a race that ended with its human.) The autopilot, a test bot, gets stuck on Tricky's now and then |
| Offline from Track Packs | to their results: both Untracked's Backcountry Race (gold for a win) and Jam, Big Air, Pipedream's Rival Challenge; in Multi Play Big Air (60 s), Tricky's Untracked's Jam (300 s) and Race |
| Gates | elf_check byte-identical; determinism audit, trap, ODR, ctor order (-O2, -O0) OK; pun, offset, abi, fmt, override at baseline; classic_check identical at -O2 and -O0; net_selftest PASSED, none skipped; the hub's self-test OK; the website's tests pass |

- **Found here, older than this round:** after a solo Restart in the first heat of a match of 2 or more heats, the
  player's game crashed at the next heat's load (a null screen in match.cpp `StPulse`) and the server's bot rode the
  heat; the same at Crow's Nest on main (0.9.10 has it). The heat standings, still the UI's current state there and
  being created again (mode 3), were not retired by the pre-event's push, so what lay over them never got a screen.
  `StandingsRetire` retires them. After it: both heats the player's, Crow's Nest and Trick Tutorial.

### 29.7 Round BC1b: SSX (2000)'s landing, the computer's first punch, the bot in the hollow (2026-12-22)

**The landing.** BC1's strips showed a rider of the front row land, bend over sideways onto the hands with the board on
edge and slide so for a second. BC1 had counted wipeouts only (none) and missed it. The game calls it a **medium
landing** (`kAID_LandMedium`, tAIAnimID 62): `cAirMotion::chooseLandAnim` grades a landing by its speed into the snow,
normal below 1,250 cm/s, medium from there, hard from 2,222. It is no wipeout and costs no speed of its own (a normal
landing takes the same share, about 15 %, and the player steers in both); it shows for 61 ticks (1.0 s) against 51.

| Slot (row) | BC1: into the snow, landing | Now |
|---|---|---|
| 0 (front, left) | 1,243-1,268, medium | 1,196-1,204, normal |
| 1 (front, right) | 1,086-1,099, normal | 1,071-1,079, normal |
| 2 (front, middle) | 1,259-1,268, medium | 1,125-1,133, normal |
| 3 (back, left) | 1,279-1,304, medium | 1,062-1,079, normal |
| 4 (back, right) | 1,200-1,223, normal | 1,049-1,067, normal |
| 5 (back, middle) | 1,249-1,275, medium | 1,038-1,053, normal |

*(cm/s; ten casts, every character in every slot, Race and Jam, no pad: 78 of 120 landings medium before, 0 of 120 now.
Stick up from the first tick: at most 1,212. With 5 computers: at most 1,215.)*

- **The cause** is the slope they land on, not the get-up, a yaw or the board (upright on the snow's normal, 0.99 and
  up; the front within 20 degrees of the travel). The hold is about 11 m over the landing; to its right the snow is
  steeper. Along the course's own lanes (lane 0 faces 20 degrees left, lane 1 12 right, the back row their mean, 4 left)
  slots 0, 2, 3 and 5 met 39-41 degrees of slope, just over the grade. The push's speed does not help: from 300 to 1,400
  cm/s the hardest of the six stays over 1,250.
- **The fix** (pc/sitstart.cpp `kFacings`, `PcSitStartFacing`): on this course, under `sit_start 2`, every rider faces
  14 degrees right of the hold's opening (0.25, 0.97) and lands on 41-52 degrees. The same push, the same ticks (131,
  180). It covers every start in the hold: the online Race, Jam and Showoff, Track Packs, Multi Play and Free Ride.
- **Free Ride** on the course had the same landing for rider 0 (1,255); now 1,203. `sit_start 1` had it too (riders 3 and
  5 of 6; rider 0 at 1,246) and keeps it, for 0.9.10's logs: 0.9.9's and 0.9.10's Free Ride logs MATCH.
- **The other starts:** Tricky's Untracked, Race: a hop of 0.3-0.4 m at the hold's edge, a normal landing (302-360) at
  ticks 185-189. *Its cliff further on, 50-55 m, lands at 1,393-1,565 (medium) at ticks 352-412: the course's own drop,
  which every ride down it takes, Free Ride too; not changed.* The trick event and Trick Tutorial start on the snow: no
  fall.

**The computer's first punch.** With computers in the race, Tricky's Untracked had riders knocked down half a second
after GO. A computer punches a rider it dislikes within 200 cm at its side, once 120 ticks have passed since its last
punch, and the game counts those from the start's reset: over before GO. SSX 3's backcountry gate stands its riders 250
cm apart; these stand 113-120 (107 on SSX (2000)'s). Under `sit_start 2` the wait now runs from GO.

| Race, 10 casts each | Knocked down within 3 s of GO, before | Now |
|---|---|---|
| Tricky's Untracked, 1 human + 5 AI / 2 + 4 | 20 / 14 | 2 / 1 |
| SSX (2000)'s Untracked, 1 + 5 / 2 + 4 | 8 / 5 | 1 / 0 |
| Happiness, Ruthless, The Throne; Garibaldi, Tokyo Megaplex | 0 | - |
| Mesa Blanca, Snow Dream (SSX (2000)'s); Snow Jam, Metro-City | 1, 2; 4, 3 | - |

**The bot in the hollow.** Tricky's Untracked dips a third of the way down (about x 81,000, y 15,000, z -70,700; 74 s
after GO) and climbs 8-10 m out. The input bot (`PcNetGlueBot`: the server's for a dropped player, and the tests'
autopilot) rides at its tuck's 80 km/h without boost; on some lines the climb's foot takes half its speed, it stops a
metre under the top and slides back. In the hollow it never has the run-up, and its way out, ten seconds along the fall
line, leads to the bottom again. *(BC1's stuck riders were these; its logs were gone, so the round reproduced them.)*

- **It matters:** a Race ends when every human's rider has crossed, a dropped player's too. Two 6-player races whose
  players 2-6 dropped at race tick 450: in each one bot-driven rider stayed in the hollow; in the first the one player
  left was home at 13,746 and the race was still open at 34,920, 5.9 minutes on (the hub ends a race server after 12
  minutes a heat).
- **The fix** (`PcNetGlueBot`): while the rider stays stuck (no 30 m down the course since), each further ten seconds
  try another way: to the right of its path ahead, the left, back, on. The hollow's way out is to the south. It is the
  bot's pad only: a kept log replays the pads it holds, and a player's client sees it as any input.
- *Two dropped-player races again with it:* one rider went into the hollow in each and came out after 73 s and 2 min;
  both races finished, at 18,943 and 21,258.
- *Offline, the bot on each slot in turn, 6 casts, to race tick 15,000:* before, 5 of 36 riders were still in the
  hollow; now none, the longest 70 s. Every rider that was never stuck rides the same to the tick, and so does the bot
  on slots 0 and 3 of 26 other courses (SSX 3's races and backcountry, both packs) but one: **on Tricky's Aloha Ice Jam
  slot 0's rider loops through resets near the top** (x 21,900, y -2,100, z 39,500, from race tick 1,560 to the end),
  with the old bot and the new. Not looked at further (TODO.md (private notes)).

**Tests** (Linux -O2 unless said):

| Run | Result |
|---|---|
| `sit_start 1` against BC1's build | identical, every state hash: SSX (2000)'s Race (6; 2 + 4 AI) and Free Ride, Tricky's Race (2 + 4 AI) and Jam (2 heats), 3,000-6,000 ticks |
| Other courses, and the other starts of `sit_start 2` | Garibaldi's, Mesa Blanca's and Happiness's Race identical; Tricky's Untracked and the Tutorial without computers: every position identical (the hash holds the punch's tick) |
| Old logs in the viewer | 0.9.9's Free Ride on both Untracked and 0.9.10's on Tricky's: MATCH |
| Rollback sync test (K 8, every 2nd tick mispredicted) | 0 failures: SSX (2000)'s Race (6; 1 + 5 AI), Tricky's (2 + 4 AI) 6,171 rollbacks each; its Free Ride 2,991; Big Air 1,671 |
| Windows -O2 = Linux -O2 | identical: SSX (2000)'s Race (6; 1 + 5 AI), Jam, Free Ride; Tricky's Race with AI |
| Matchmaking, 2 clients, Big Air ticked (the draw steered) | the pool: Crow's Nest, Launch Time, Much-2-Much, Trick Tutorial; the Tutorial's Jam and Showoff voted, ridden (2 heats) and rated, 130 and 127 hashes, 0 bad |
| Through the hub | SSX (2000)'s Race with 6 (594 hashes each) and with 2 + 4 AI (554), its Jam with 3 (616); Tricky's Race with 2 (478, 494) and with 6 (499); the two dropped-player races (631, 708): 0 bad, all to their results; the kept logs MATCH |
| Gates | determinism audit, trap, ODR, ctor order (-O2, -O0) OK; pun, offset, abi, fmt, override at baseline; classic identical at -O2 and -O0; net_selftest PASSED, none skipped; the hub's self-test OK |

## 30. An event doesn't wait for a player who left (round DR1, 2026-12-22; for 0.9.12)

A dropped player's rider rides on under the race server's input bot, and the game ends an event only when every human's
rider is home, the bot's too. On Tricky's courses a bot could get stuck, and one race stayed open 5.9 minutes after the
last player was home (29.7).

### 30.1 The rule

- **Once a player is home, the event waits only for riders whose player may still ride.** A player is **gone** after 10
  s away: no packet, a goodbye (Quit), or never there. (A client gives up on a silent server after 10 s too.) A player
  who is back, loading or catching up counts as there from the first packet, however long that takes.
- **A Race** then ends as it does with computers still out: the gone players' riders get the game's estimate
  (`cRider_estimateFinishTick`: the clock plus the distance left at the pace so far) and a place by it, never ahead of a
  rider who crossed (16.5). Their estimate stays as it was at the race's end; the computers' own change while the finish
  line's scene runs, as in the 2003 game (30.5).
- **Jam, Showoff and the Marathon** have no computers: the gone players' clocks run out at once, with the results a
  time-out under the bot had before: the score frozen at the drop; in a Marathon Race a did-not-finish.
- **With no player left to wait** (those home have left too), the riders still out have two minutes from the first
  finish on, SSX 3's own online rule (`cAI::onlineAICheck`: 7,200 ticks), so a crashed game can come back; then the
  event ends for those who finished. With no rider home it goes on as before, to the hub's limit.

| Case | Before | Now |
|---|---|---|
| A drop, a crash, a quit | the bot rides from 0.5 s (a quit: at once) to the finish; the event waits for it; Rejoin Race works while it runs | the same while another player still rides or loads; once those are home and the player is gone (10 s), the event ends |
| A cut of less than 10 s at the end | the client takes its rider back | the same: the event waits |
| Back in time (Rejoin Race, a late loader), or on AUTO but connected (catching up; watching after a second desync) | waited for | the same: its player is there |
| Every player gone | the bot rides them all home, or the hub ends the server after 12 minutes a heat: then no result counts, a home rider's neither | two minutes from the first finish; nobody home: as before |
| Heats | a gone player's rider lines up in every heat; the next heat doesn't wait for its player, who can come back in any | the same; the rule holds in each heat, and an out rider's estimate is that heat's time and place |
| Jam, Showoff | every rider has a clock (Big Air 60 s to the backcountry's 300 s and more), so the wait was bounded; the score frozen at the drop | the wait ends with the last player home |
| Marathon | the run's clock: 30, 45, 60 minutes | the same as Jam's |
| Ghosts (`contact 0`) | no part in it | no part in it |
| Free Ride, an online career | no end by the finish; its own parks and regroups | unchanged |
| Rating, XP, boards | a gone player is last in the rating, gets no XP, and the bot's time enters no board | the same (30.3) |

### 30.2 How it is built

- **pc/net/leaver.cpp.** Every machine decides alike: from who is home (simulation state) and from the frames' flags 32
  ticks before the tick (`kNetSlotAuto` with `kNetSlotAbsent`), which every client has confirmed by then. No protocol
  change (18): the flags were on the wire and in the input log already. The server now also flags a slot nobody ever
  came to as absent.
- **The descriptor's `leavers 1`**, which the race server adds as it adds `sit_start`: a kept log without it re-runs
  the race it recorded (REPLAYS.md 3.1). Never in a Free Ride's or a career's descriptor.
- **Hooks:** `net_leaver_out` (`cAI::isRaceFinished`), `net_leaver_finish` (`cGameModeMan::raceFinish`),
  `net_leaver_coasts` (`cGFFinishlineState::update`: the finish line's scene waits until every human is nearly still),
  and `net_rider_clock` (the clocks). The outcome sits in the race's page of the rollback set.
- **A rider the race ended without gets a neutral pad from the next tick on.** The rollback ring stops at the finish
  line because no pad of anyone's matters there; the bot's still did (a desync 33 ticks on, found by the first test).

### 30.3 The hub

The server's log says `slot K is out at race tick T: its player is gone, ...` in place of the crossing line. The hub
reads it as the bot's crossing (ssx3hub/races.py `OUT_RE`): AUTO in the results, no board run (the standings hold an
estimate there), no XP, last in the rating. A rider out in heat 1 who comes back in heat 2 has heat 2 as its own.

### 30.4 The bot, course by course

The bot on all six slots of a Race, as ghosts, to the finish or 12 minutes (`SSX3_RACE_BOTS=1`, offline).

Three casts, 18 rides a course, before and after this round's two fixes (seconds after GO, the fastest and the slowest
rider home):

| Course | Home after | Never home, before | Now |
|---|---|---|---|
| Snow Jam / Metro-City / Ruthless Ridge / Intimidator / Gravitude | 173-182 / 169-172 / 185-207 / 195-223 / 169-192 | 0 | 0 |
| Happiness / Ruthless / The Throne | 185-189 / 196-210 / 154-182 | 0 | 0 |
| The Marathon: Peak 1 / Peak 2 / All Peaks | 685-702 / 986-1,116 / 1,546-1,703 | 0 | 0 |
| Tricky's Garibaldi / Snow Dream / Mesa Blanca / Merqury City | 236-240 / 156-163 / 194-253 / 277-328 | 0 | 0 |
| Tricky's Megaplex / Alaska / Untracked | 271-322 / 307-330 / 215-264 | 0 | 0 |
| **Tricky's Aloha Ice Jam** | 149-170 | **5 of 18** | 0 |
| **Tricky's Elysium Alps** | 325-357 | **3 of 18** | 0 |
| SSX (2000)'s Snow Dream / Elysium Alps / Mesa Blanca / Merqury City | 138-178 / 315-362 / 200-226 / 219-262 | 0 | 0 |
| SSX (2000)'s Megaplex / Aloha / Untracked | 258-316 / 154-179 / 253-324 | 0 | 0 |

- **Aloha Ice Jam: the course's reset, not the bot** (tracks/TRICKY.md 52): a rider who falls beside the log near the
  top is reset under it, for good. A player is trapped there too. The third reset in one place now lands ahead (it also
  cut one rider's loops on SSX (2000)'s Merqury City: 246 to 238 s).
- **Elysium Alps: a cable's dip** (x 120,900, y 70,100, z -113,350, about 190 s after GO): the bot slid to and fro on
  it; it jumped only on the ground. Slow and stuck on a rail, it now jumps each second.
- **Slow spots left** (40 s to 105 s inside 100 m, then on): Tricky's Untracked's hollow (29.7), Mesa Blanca (82,000,
  37,800, -70,600), SSX (2000)'s Elysium Alps (52,000, 45,700, -40,750) and Merqury (800, 41,000, -13,600), All Peaks
  (-190,100, 37,700, 262,100) and Peak 2 / All Peaks (-31,000, 25,000, -196,600).
- *Not covered:* the bot taking over in mid-course (off the line, in the air, on a rail), contact, other starts.

### 30.5 Tests

*(Linux -O2 unless said. `0 bad`: the clients' hash checks. The players who leave are clients without a game: the
session's code alone.)*

| Run | Result |
|---|---|
| Race, a client and 3 computers; two players killed at 1,200 and 2,400 | the client home at race tick 10,691: over at that tick, the two by their estimates; 400 hashes, 0 bad, its results and medals |
| A quit at 11,000, after the client was home | over 632 ticks later (10.5 s); 402 hashes, 0 bad |
| A cut of 5 s at 11,000 (the client home); a quit at 11,300 | waits for the cut player, who rides home at 12,900; 444 hashes, 0 bad |
| A crash at 1,200 and back 15 s later | its rider again from 2,288, waited for |
| Two heats on Aloha Ice Jam, a quit in heat 1; two heats, back in heat 2 | heat 1 ends without the quitter, heat 2 lines it up again; the other rides heat 2 as its own; 676 hashes, 0 bad over both |
| A spectator over a leaver's end | 458 hashes, 0 bad |
| Everyone gone (offline, Aloha's trap on) | over 7,200 ticks after the first finish |
| Jam, Showoff over 2 heats, Super Pipe, the backcountry, the Marathon (offline) | the Showoff's heat over a tick after its player's finish, the frozen score as before; the Marathon's leaver a DNF; with everyone on the clock nothing changes |
| Rollback sync test (K 8, every 2nd tick mispredicted) to the end | 0 failures: the Race with two leavers (22,405 rollbacks), with a reset loop (14,421), the Showoff over 2 heats (6,297) |
| Logs | a log of the build before (a leaver home 83 ticks after the last player) re-runs as it was ridden: MATCH; four of this round's: MATCH |
| Unchanged | 11 races, Jams and Free Rides on both packs and Happiness against the build before: every state hash identical (Trick Tutorial's too but for the picture's own random stream) |
| Windows -O2 = Linux -O2 | identical, 14,809 ticks: a leaver's end and a reset loop in one race |
| Through the hub: a client and five players who never came, Aloha Ice Jam | over as the client came home, third (331 hashes, 0 bad); two bots home before it, three out: AUTO in the results, one run on the board (the client's), no XP for the others; the kept log: MATCH |
| Gates | elf_check byte-identical; determinism audit, trap, ODR, ctor order (-O2, -O0) OK; pun, offset, abi, fmt, override at baseline; classic identical at -O2 and -O0; net_selftest PASSED, none skipped; the hub's self-test OK (2 new checks) |

### 30.6 Open

- **An estimate can rise after the end (the 2003 game's own):** the race's clock stops at the end while the riders ride
  on, and each computer that crosses later has the others estimated again: one near the line then gets almost the
  winner's time (a computer 11,907 at the end read 11,391 in the standings). Computers only; not changed.
- ~~A connected player who doesn't ride (idle, stuck) still holds the event, to the hub's limit.~~ Round DR2: 31.
- The 10 s run from the last packet or the goodbye: a quit after everyone else is home still costs them 10 s. A frame
  flag of its own for a goodbye would end it at once (a protocol change: not made).

## 31. An event doesn't wait for a player who isn't racing (round DR2, 2026-12-22; for 0.10.0)

A connected player who was stuck, slow or idle held a Race to the hub's limit (12 minutes a heat). The hub then stopped
the server and called the race failed: no standings, board run, XP or rating, for the riders who had finished too
(OPS.md (private notes) 12.17: one rider home at 7:53, the other sliding to and fro in a hollow).

### 31.1 The rule

In a **Race** and a **Marathon Race**, once a player is home the others' time is limited. The user's design; its numbers
are named constants (`PcFinishClockNumber`, pc/net/race.h) and ride on the descriptor:

- **A rider who rides has 75 % of the winner's time** after the winner's finish, at least 60 s. The limit is the same
  for everyone still out, however many they are. Each heat counts on its own winner.
- **A rider who doesn't ride holds nobody.** While no rider still out is riding, the event ends in 30 s. *Riding*: in
  the last 15 s its pad was off neutral, and it came 10 m down the course. So an idle or stuck rider costs nothing while
  another one rides, and 30 s once it is the last. When it rides again, the 30 s are off and the 75 % count again.
- **The stopwatch shows it.** For the last 30 s of either, everyone's stopwatch (riders, those home and watching,
  spectators) is the countdown, in the game's own red for a low clock. It flashes and beeps for the first 3 s, stays
  red, and flashes again from 10 s with the beeps of a timed event's end (10, 8, 6, 4, 3, 2, 1). No text.
- **At 0: a did-not-finish** (the game shows TIME'S UP), behind everyone home and behind the computers' estimates. The
  race ends in that tick, as DR1's does (30.1).
- **A rider at the line isn't robbed by a tick.** A finish in the tick before 0 counts. At 0, a rider the game's own
  estimate brings home within 5 s still has those 5 s (the clock reads 0:00); its finish then counts in full.
- **A Race ends 15:03 after GO at the latest** (the 2003 game's), even with nobody home: everyone out did not finish.
- **Who starts it:** the first rider home whose player is still there. The bot of a player who left doesn't start it.

| Case | Before | Now |
|---|---|---|
| Idle from the start, never a button | rides on with a neutral pad (never AUTO: its packets come); on Metro-City it slides to the finish in about 4 minutes, elsewhere it can stop for good and hold everyone to the limit | the countdown when the last rider who rides is home |
| Stuck (a hollow, a wall), trying | the same | the countdown once it has been stuck for 15 s |
| Slow, riding | waited for | waited for up to 75 % of the winner's time |
| Two or more still out, one of them idle | waited for all | the riding one has its 75 %; the idle one then 30 s |
| Its player leaves meanwhile | DR1: 10 s, then the event ends without it, an estimated time | the same; still out when the clock runs out: a did-not-finish, AUTO |
| Heats | each waits | each heat has its own clock; a rider out in heat 1 lines up in heat 2 |
| Alone in the event | no wait | no clock; the 15:03 |
| Results of a rider out | none for anyone | as any did-not-finish: rated last, no board run, no finish XP, its riding minutes paid (idle ones not) |
| Free Ride, an online career | | unchanged |

**The other events can't hold anyone past their own clock**: Jam, Showoff, Super Pipe, the backcountry's and the
Marathon's points runs time each rider out from GO (`cRider::updateFinishTest`). Shown with a rider idle from the start
(31.5).

### 31.2 Why these numbers

- **The 2003 network game** (`cAI::onlineAICheck`): 7,200 ticks (2 minutes) from the first player's finish, 54,180 in
  all, then `mDidNotFinish` and the finish event. Two minutes are short on a long course: of the 20 one-heat races on
  the live records with two or more human finishers, 11 had the last one home within 2 minutes of the one before, 19
  within 75 % of the winner's time (few races, test accounts). Of the kept play-test races, the widest: Snow Jam 167 and
  243 s (46 % more), All Peaks 24:00 and 36:19 (51 % more).
- **75 % on the courses:** the bot's 81 races (3 casts, every course and Marathon run, 486 rides) have the last of six
  home at most 30 % after the first (Tricky's Mesa Blanca; SSX (2000)'s Untracked 28 %). No course needs more. What it
  gives after the bot's best: 2:07 on Metro-City, 4:04 on Tricky's Elysium Alps, 3:10 on SSX (2000)'s Untracked, 19:20
  on All Peaks.
- **The least, 60 s,** is twice the countdown, so a rider always has 30 s before it shows. It counts only when the
  winner took under 80 s: no course today (the fastest bot: 138 s), short custom tracks later.
- **15 s and 10 m:** the same 486 rides, all of which came home, by their longest time without 10 m of progress
  (wipeouts, resets and climbs included):

  | At least | 15 s | 20 s | 30 s | 45 s | 60 s |
  |---|---|---|---|---|---|
  | Times, in 486 rides | 89 | 39 | 18 | 8 | 4 |

  A did-not-finish needs 45 s (15 + 30) without 10 m. The bot had that in three places only: **the hollow of SSX
  (2000)'s Untracked** (48 to 63 s, 5 times), one on Peak 2 (94 s) and two on All Peaks (52 and 98 s). It got out each
  time; there a stuck last rider can be timed out while it still tries.
- **100 m** further from the finish than its best is another way down (a fork, the Marathon's next course), counted from
  there.

### 31.3 How it is built

- **pc/net/leaver.cpp** (DR1's file). Every machine decides alike: from the simulation (who is home, the pads as the
  tick reads them, the distance to the finish) and from the frames' flags 32 ticks back for who is there. No protocol
  change (18). The clock's state (`PcFinishClock`) is in the race's page of the rollback set, and the countdown also in
  `cAI::EndOfRaceTimer`, the 2003 game's field for it, so the state hashes cover it.
- **The descriptor's `finish_clock 75 60 30 15 10 903`**: percent, least, countdown, still, progress (m), a Race's end.
  The race server adds it to a Race or a Marathon Race, never to a Free Ride's or a career's. A log without it re-runs
  without it, and one with other numbers with those, so changing a number later breaks no kept race.
- **The time-out** is the 2003 game's: `mDidNotFinish` and `cRider::doFinishEvent`, before the tick's riders move.
- **Hooks:** `net_finish_clock` (the HUD's clock in `cOVStateHUD1P::onUpdate`: the value, the countdown's colour),
  `net_finish_clock_sound` (the countdown's beeps in an event without a time limit), and `net_sound_clock`.
- **The server's log** has each rider's own result on its finish's line (`...; time 10347`, `; score 52000`, `; did not
  finish`), `slot K ran out of time at race tick T`, the computers' crossings, and after each heat but the last `race N
  match so far: ...`.
- **Test switches:** `SSX3_RACE_IDLE=slot:from:to[,...]` (with `SSX3_RACE_BOTS`: that slot's pad neutral),
  `SSX3_FINISH_CLOCK=P:L:C:S:M:E` (other numbers; 0: off), `SSX3_FINISH_CLOCK_LOG=ticks` (times without progress).

### 31.4 The hub: riders who came home keep their results

- **Whenever a race stops with no standings** (the hub's limit, a server's crash), its results are what the server's own
  lines prove (`Race.cut_results`): each rider home has its finish's time or points, placed among the riders home (a
  Race: with the computers home). Whole heats count: the standings are the last ones logged, and the stopped heat's
  riders home keep that run.
- **They get** the board run, the XP (riding time to their finish, not to the stop) and the rating, against the riders
  home only; with one home there is nothing to rate and no win bonus.
- **A rider still out** is listed as not finished and gets nothing: no rating loss either.
- **As before:** nobody home, the bot alone home, a server before this round (its lines have no results), Free Ride.
- `race.results` says `cut`: `limit` or `crash`; its `outcome` is `finished`, so older clients show the results.
- **The hub's limit for a Race** is now its server's 15:03 a heat and 5 minutes (20 for one heat, 35 for two), so the
  server ends a slow Race itself; 12 a heat for a server before this round and for the trick events. The Marathon's
  limits are unchanged. A match whose riders are all idle keeps its server up to 8 minutes longer than before.

### 31.5 Tests

*(Linux -O2 unless said. `0 bad`: the client's hash checks. The other players are clients without a game: the
session's code with a neutral pad (idle) or a held tuck. Metro-City with computers unless said.)*

| Run | Result |
|---|---|
| A client, an idle player, one in a tuck without steering | the client home at 2:52. The tuck wanders 17 s at the foot of the course, so the countdown starts at 3:50; it comes home at 3:53, and at 4:20 the idle one did not finish; 541 hashes, 0 bad. The build before: the same race waits for the idle one to slide home, at 4:41 |
| Idle, wakes 9 s into the countdown | the countdown is off at once; it comes home 12 s inside the 75 %, in the limit's own countdown; 608 hashes, 0 bad |
| Two heats, idle in both | each heat ends 30 s after the client is home; lined up again in heat 2; 842 hashes, 0 bad |
| Idle, quits 12 s into the countdown | DR1's end 10.5 s later: an estimated time, AUTO; 415 hashes, 0 bad |
| Slower than 75 % while riding (offline) | did not finish at the limit |
| Nobody home at a Race's end (offline, the end set to 2:30) | everyone out did not finish, behind the computers |
| Marathon Race, Peak 1, idle (offline) | the first home at 11:34, the idle one timed out 30 s later (its clock: 30 minutes) |
| Jam, Showoff, Super Pipe, Big Air, the Marathon's points run, a rider idle from GO who never gets home (offline) | each ends on that rider's own clock (60 to 720 s): a did-not-finish |
| Rollback sync test (K 8, every 2nd tick mispredicted) to the end | 0 failures: idle (12,918 rollbacks), idle then awake (11,179), the 75 % limit, the Marathon Race (43,434) |
| Logs | of the build before and of 0.8.0 to 0.9.9, nine (Race, Jam, Showoff, Marathon, Mesa Blanca): MATCH; this round's four: MATCH. One of 0.9.10 (a Jam on Tricky's Untracked) is refused since round BC1 changed that event |
| Unchanged | 8 races, Jams and Free Rides on SSX 3's and both packs' courses against the build before: every state hash (but for the picture's own random stream, which differs between two runs of one build too) |
| Through the hub: the limit | the hub's limit set to 6 minutes, the rules off, the other a no-show who misses the line: the client, home at 2:52, is 1st with its board run (its log kept), 338 XP, not rated (nobody else home); 637 hashes, 0 bad. Before: failed, nothing |
| Through the hub: a crash | the server crashed 11 s after the client's finish: 1st, its board run and XP; the event's log and replay are lost with the server; 383 hashes, 0 bad |
| Windows -O2 = Linux -O2 (offline) | the idle rider's race to its time-out and the standings: 13,722 ticks, every state hash identical (but for the picture's own random stream) |
| Gates | elf_check byte-identical; determinism audit, trap, ODR, ctor order (-O2, -O0) OK; pun, offset, abi, fmt, override at baseline; classic identical at -O2 and -O0; net_selftest PASSED, none skipped; the hub's self-test OK (9 new checks) |
| The countdown seen and heard | D3D11 on Windows (the rider still out) and the software back end (that rider, and one who is home); the beep's sample starts in the ten seconds it should (30, 29, 28, 10, 8, 6, 4 to 1) and in no other |
| Not shown | a Windows client in a race over the network; the beeps by ear |

**Found and fixed on the way:** a wiped-out rider resting against an object could turn every rider's position into NaN
and crash the game, in an online race the server and every client (the host's division by a zero length; the PS2's VU0
has no NaN; include/vu0.h `Vec4Div`). It showed on Metro-City with a rider left without input for 40 s.

### 31.6 Open

- **SSX (2000)'s Untracked:** its hollow can hold a rider for a minute (31.2). A last rider stuck there is timed out
  while still trying. A longer time without progress (30 s) would cover most of it, for every course.
- **A neutral pad counts as not riding even when the rider slides on.** Any button within the 30 s takes it back.
- **The pause menu** leaves the pad neutral: a last rider who pauses for 15 s gets the countdown.
- **A quit in the countdown** takes it off for the 10 s DR1 waits for the player to come back; then the event ends.
- **An event where everyone is idle** runs to 15:03 (a Marathon to its own clock): nobody waits, but it holds a server.
- **Jam, Showoff and the points runs** still wait for a rider's own clock, up to 12 minutes (35 on All Peaks).
- A crash in the first heat leaves no input log, so a top-10 run from it has none to re-run.
- *Seen, not changed:* with the test fault SSX3_RACE_MISS_TEST on the backcountry's Jam, a rider past the finish line
  breaks the event's clock and the replay after it crashes; the build before does the same.
