<!-- Published copy of the working note online/CTM.md (privacy-scrubbed and regenerated): do not edit it here. -->

# Online Conquer the Mountain for 2 players: the design, v2 (rounds CTM0, CTMR, CTM0B; 2026-12-07)

The user (2026-12-07): the hope that Free Ride's multiplayer exploration lays the groundwork for a 2-player online Conquer the Mountain, two remote players exploring the mountain together or apart, clearing challenges and collecting at once CLAUDE.md (private notes)'s vision: "a 2-player online career mode (Conquer the Mountain)".

This is a design: notes only, no code. It builds on online Free Ride (MODES_ONLINE.md 8 and 12, rounds OF2, MEM1 and
FS1; SESSION.md 31, RESIDENCY.md 6, HUB.md 27; fork 75301d42). Read with DESIGN.md (the netcode), RACE.md (the
descriptor), docs/port/CAREER.md and SAVE.md (the career offline), and CTM_REVIEW.md (private notes) (the independent review).
Tags: **[V]** read in the decomp (fork 75301d42), **[M]** measured (the round named; CTM0B is this round), **[A]**
assumed, to be confirmed by the probe named. v1's [C] are [V] here and its [I] are [A]. Player-visible text says
"Slopestyle" (memory mode-name-slopestyle). The user has not answered Q-CTM1..10: section 4 keeps them open.

## v2 changes (round CTM0B)

- **B1 found and fixed in scratch** (1.3, 6.1): two humans in a career race overflow the game's six rider slots,
  because the path-0 race handler always asks for 5 AI. One host-only line set (the AI count, 6 - humans) runs the
  race; two more (rank every rider; medal the human who finished first) let both records earn [M].
- **B2** (2.7): Transport and Session points are a host travel routine; the game's travel states reset everyone.
- **B3** (2.5): one Big Challenge at a time first (CTM4a), both at once later (CTM4b). New [V]: the game itself turns
  Big Challenges off with two players (S23), and hides every challenge icon while one runs (S24).
- **F1-F8** folded in: the record's heap pointer and the stat table (2.8), the offline game reloads the career after
  a session (F2, 2.8), the save facts corrected and P5 dropped (F3, 1.7), sites S16-S22 plus S23-S25 and the audit
  table (F4, 1.9, 6.6), rank among the AI only (F5, 2.6), the joiner's challenge (F6), P2b and memory (F7), the
  server's bolt checks in CTM6 (F8). The minor items N1-N6 are in place.
- **The probes' results** (section 6): P6 (B1), P1, P2 / P2b, P3 / P3b, P4 and the site audit.
- **The rounds** (section 5): CTM4 split into 4a / 4b; CTM5 split into 5 (races), 5t (trick events), 5r (rival and
  peak challenges); model B is CTM8 (was CTM5b). Each round has a test of its own.
- **Q-CTM** (section 4): still open; the recommendations for Q-CTM2, 3, 4, 5 and 7 carry the review's refinements.

## 0. The answer, in plain terms

- **The game's back end already knows two human careers.** Every career record is
  `cBELibrary_profileLib[profile][character]`; a human rider's profile is its human id, 0 or 1 (2 is the
  computer's). Money, medals, trophies, peak passes and rewards are written per (profile, character) [V]; the AI
  difficulty is not (S16). Measured this round: in a two-human career race, both records take their own money,
  score stats and best stats [M CTM0B].
- **What is one-rider is the world and the event code around it:** the path-0 event handlers assume one human (B1,
  S25); Big Challenges exist only with one player (S23); flake bits go to rider 0's record through one pool at one
  location; one active Big Challenge, one mission HUD, one session point, one path system, one event state machine;
  the prompts pause the game. Section 1.9 lists each site.
- **The world carries over from Free Ride:** per-rider locations, the union of the riders' sections committed on the
  tick, lazy eviction, the client's hold, the end and the lobby's return; FS1's section scripts; MEM1's 384-block pool,
  which holds any six locations [M MEM1], so two riders' locations and an event fit.
- **The design, in one line each:**
  - a private lobby of two, on the dedicated race server; each player brings their own save and career character;
  - each rider explores, collects and earns money on their own, anywhere, at the same time;
  - Big Challenges per rider: one at a time in the session first, both at once later;
  - gate events run one at a time, both riders in them (model A); optional joining (model B) is a later round;
  - Transport and Session points move one rider by a host routine, never through the game's restarting states;
  - every decision (accept, join, Transport, Session) travels as simulation input; menus never pause the world;
  - each player's own save, written on their own machine from the server's record bytes at "career commits";
  - a drop parks the rider; a reconnect regroups both riders after a short reload.
- **Plan:** CTM1-CTM8 (section 5), offline first behind a descriptor switch, then online; each testable alone. The
  offline career, the classic gate and the PS2 build stay as they are.

## 1. Conquer the Mountain as the game builds it

### 1.1 The flow (docs/port/CAREER.md, run on the host in round S0f)

- **The path:** Conquer the Mountain is game path 0 (`kGAMEPATH_WORLDCIRCUIT`). Free roam is game mode 4 / event 12
  (`cGMFreerideHandler`: one human, no AI, no clock) [V]. Online Free Ride runs on path 0, mode 4, event 12.
- **The states** (`cGame::setState`): TrackStart (10) -> Riding (4) in free roam; a new location while riding:
  SectionLoad (11) -> TrackStart -> Riding; an event: EventStart (1) -> PreEvent (2) -> Gate (3) -> Riding ->
  Finishline (5) -> PostEvent (7) -> UserSelect (14, the forced Transport overlay); the next heat: NextHeat (13);
  Transport and Session: UserSelect -> SectionLoad or SessionTeleport (15); the lodge: UserSelect -> End (6) -> the
  FE's lodge -> TrackStart [M S0f].
- **A descriptor race on path 0** (the test harness, not the career) starts TrackStart -> Riding with no PreEvent, so
  the harness's barrier never came and its pads never ran; the riders coasted, the human placed 4th or worse and the
  heat repeated (the review's "40 restarts") [M CTM0B]. The probes start such a race at Riding (6.1).
- **The places:** 23 locations (`eBELocationID`): 17 courses (0-4 races, 5-7 Slopestyle, 8-10 Big Air, 11-13 Super
  Pipe, 14-16 the peaks' backcountries) and five hubs (17-21), each on a peak 0-2, with session points [V].
- **The pause menu** (career): Return, Transport, Session, Messages, Audio, Options, Quit. **The lodge:** Equip Gear,
  Buy Gear, Buy Attributes, Rider Details, Music, Save Game [M S0f].

### 1.2 The career record (`cBECharProfileDB`, include/be/bedbprofile.h, 0xF88 bytes) [V]

| Member | What it holds |
|---|---|
| `bFirstTimeWorldCircuit` (+0x0) | 1 for a new career; cleared in a first event (heat 1's runs) [M CTM0B] |
| `mCollectibles[23]` | per location: a count and 64 found bits |
| `mMissions[88]` | per Big Challenge: locked, ready, available, completed, show-icon bits |
| the peak flags (+0x278) | rival challenges played; the challenges' locks; Peak 2 locked, Peak 3 locked |
| `mDifficulty`, `mFreestyleDifficulty` | the AI's difficulty for races and for scored events |
| `mpBoltsMap` (+0x288) | **a heap pointer** (the bolt map `buildBoltList` allocates): never hashed or sent (F1) |
| `mBolts[525]` | gear owned, visible, equipped |
| `mMoney`, `mTotalMoneyEarned` | cash, and the lifetime total the earnings trophies count |
| `mScoreStats[26]` | per event and location: played, best medal, golds, high score |
| `mPeakMainEventMedals[3]`, `mCareerHighlights[8]` | per-peak medal counts; highlight levels |
| `mRelations[10]`, `statDB` | feelings toward each rider; the seven attributes bought at the lodge |
| `mRiderBest`, `mMessages`, `mAwardsReceived`, `mRewards` | best stats; the Message Center; awards and rewards |

- **Profiles:** `cBELibrary_profileLib[3][10]` (0x9B50 bytes per profile). `getProfileIndex(rider)` is the rider's
  `iHumanID` (0 or 1) for a human, 2 for a computer; `getCharacterID(rider)` its character [V].
- **The race reads the attributes** from `cBEStatInterface_currentStat[3][10]`, not from `statDB` (N3F); the
  records' load must fill both humans' rows (F1).

### 1.3 Gate events and their handlers [V gamemode.cpp, game.cpp, seg_1FBE38.cpp; M CTM0B]

- **How an event starts:** a world-script trigger at the start gate runs `SetGameModeFunc` for the rider that touched
  it (humans only). It fails the active Big Challenge and calls `cSectionMan::eventbegin(mode)`: only on path 0 in
  free ride, outside the backcountries (14-16), and only while Riding (it calls `cBE_setState(0)` before that check:
  N2). It sets the back end's mode and event, resets every rider's stat totals, `initGameMode` and
  `setState(EventStart)` for the whole game. Online Free Ride's hook `freeroam_game_mode` ignores it today.
- **The handlers on path 0:**

| Event | Handler | AI (`iNumberAI` / simulated `iSimAI`) | Rewards |
|---|---|---|---|
| Race (0) | `cGMRaceHandler`, three heats | 5 / 0 in every heat | place -> medal; money; `mDifficulty` moves |
| Slopestyle, Pipe, Big Air | `cGMBigAirHandler` | 5 / 5: scores drawn, no AI riders | score -> place -> medal |
| Rival time / points (4, 5) | `cGMRivalTimeHandler` / `cGMRivalPointHandler` | 1 (the rival) | gold for a win |
| Peak challenges (6-11) | `cGMTimeHandler` / `cGMPointHandler` | 0 | time / score targets |
| Free Ride (12) | `cGMFreerideHandler` | 0 | (free roam) |
| Multi Play race, path 2 | `cGMMPRaceHandler` | 4 (two humans) | none |

- **The rider count** (B1, [M CTM0B]): TrackStart's preload, EventStart and NextHeat each call
  `setNumberAI(iNumberAI - iSimAI)` and create the computers after the humans. A race's 5 AI plus 2 humans make 7
  riders: the seventh is written to `cAI::Riders[6]`, one past the end, which is `Players[0]` in memory. The update's
  rider list then reads a computer as player 0 (a wrong base-class offset) and crashes on its overlap list. A trick
  event's AI are simulated (`iSimAI` = `iNumberAI`), so it loads none and cannot overflow [V].
- **The heats** (`cGMRaceHandler::raceFinish`) [V]: the ranking runs when every human has finished
  (`cAI::isRaceFinished`); it ranks riders 0 .. `iNumberAI` (the sixth rider is left out with 2 humans: its score
  stays 0x09090909 [M]); the first human's place alone decides the next heat (top 3) or a repeat, and the difficulty
  move. A heat repeat is normal play: the career races heat 1 again until the player places top 3.
- **After the finish** (`cGameModeMan::raceFinish`, per rider as it crosses): its stats go to its own record
  (`processEventRiderStats`, profile 0 / 1 [V]); in the final heat, once the results lock, `processRiderRanking`
  turns the rank into a medal and the rewards (`calculateUserTrackMedalRewards(profile, character, ...)`). The lock
  comes at the last human's finish, so the human who finished first never gets a medal (S25) [V, M CTM0B 6.1].
  The mountain-conquered award is checked only for rider 0 (S18).

### 1.4 Big Challenges (missions) [V wscriptman.cpp, wscriptprocess.cpp, seg_1FBE38.cpp, beintmission.cpp]

- **Who runs them:** the world script manager `cWScriptMan`. A Big Challenge is a `cWScriptMission` process; the
  offer queues `kMissionCmd_MenuStart` in `tMissionMenuQueue` (overlay 29); `missionPass` / `missionFail` end it.
- **Only with one player** (S23, new): `cWScriptMan::setupMissions` creates the mission processes only when the mode
  is free ride and `NumberOfPlayersAllocated == 1`, and `doMissionCmd` answers every command except IsCompleted and
  IsLast with 0 otherwise. With two humans the game has no Big Challenges and no icons at all.
- **One at a time:** `LocalMissionId`, `LocalMissionCmd`, `cWScriptManState` (points, count, ticks, the 32-event list,
  the menu queue), `cAI::MissionRiders[1]` and the playback data (`cPlaybackMan_initLocation`, one location).
- **The icons are global** (S24, new): `kMissionCmd_IsShowIcon` answers 0 for every mission while any local mission
  starts or runs; the world scripts show or hide the icons from it, so one rider's challenge hides the other's.
- **updateWorld** runs the world-update script of every mission whose id differs from `LocalMissionId`, at a pass,
  a start, a cancel, a quit and a preview; the mission processes tick every frame (timers, counts, the HUD state);
  `missionPass` pays `Riders[Manager->Being]` (B3).
- **The flags** `isMission*` / `setIs*` read and write `profileLib[0][character of rider 0]` (S1).
- **The preview** (`kLocalMissionCmd_Preview`) rewinds the world: `startPreview` saves a whole-world frame, reseeds
  `AIrand`, sets `AITick` and restores the frame at the end (S21).

### 1.5 Collectibles and money [V wscriptman.cpp, seg_1FBE38.cpp, beintmission.cpp; M FS1]

- **The pool:** `cWScriptMan::CollectPools[1]`: one slot. `collectPool(id)` takes the first id and ignores any other;
  every location's scripts declare pool 0 and add about 30 instances each [M FS1]; the 64 ids are not checked
  (115 overflowed into `GlobalTables` in FS1's six-location run).
- **The bits:** an instance's bit is its position in the pool; the record is `mCollectibles[raceDB.iLocationIdx +
  PoolId]` (S3). A second location's instances appended to the same pool would land at the wrong positions of the
  wrong location's record.
- **At load:** `collectInst` registers each instance; on path 0 one whose bit is set in rider 0's record is replaced
  by a `cDeadNode` (S5).
- **A pickup:** `CollectFunc` (human riders only) -> `cWScriptMan::collect(rider, pool, instance)`: the bit through
  `setBit(0, ...)` (rider 0, S2), the pickup sound (every machine), then `flagEventAddCollectible(peak, cash)` for the
  rider that took it, with the peak and cash from `newRace.iLocationIdx` (S17). `CollectFunc` removes nothing and
  returns 1 when it marked the bit; what happens to the instance is the script's own (P2b).
- **Money** from collectibles, Big Challenges, events (tricks and places) and the earnings trophies goes to the
  rider's own (profile, character) [V; M CTM0B: both humans' money moved in one race].

### 1.6 Rewards, medals and the peaks' progression [V beintreward.cpp]

- Each peak has four trophies (race, freestyle, explore, earnings); a peak 1 trophy awards the Peak 2 pass, a peak 2
  trophy the Peak 3 pass; the mountain conquered awards a cheat character.
- **Random rewards draw `BXrand()`** in three places (`getRandomLockedRewardIndex`, the random bolts): online,
  `BXrand` is the presentation's stream (DESIGN 4.3), so a reward drawn with it could differ between machines (S12).
- The awards just won go into one log, `cBELibrary_userAwards`; the next earnings level is one global (S13).

### 1.7 Saves [V beintsavefile.cpp; M P9, S0f]

- A career save is a card directory `BASLUS-20772-GAMnnnn` holding one **profile**: 0x9B61 bytes from
  `generateSaveProfile(idx)`: the 12-byte name, the ten records, one flag byte (`playerDB +0x11`) and a CRC16
  (`MEM_crc16`, seed 0xFBEA); `loadSaveProfile(buf, idx)` loads it, keeps each record's `mpBoltsMap`, and rewrites
  `playerDB[idx]`'s name and flag byte (N1).
- **The buffers:** `cBESaveInterface::buffer` and `replayBuffer` (0x80000) are separate. The generator frees `buffer`,
  allocates a fresh 0x9B61 block on the game heap and calls `discard()` on five interfaces (F3). The game heap is in
  the rollback set, so neither the generator nor the loader may run on one machine during a session.
- Offline the career saves from the lodge, the pause menu's Options and Quit, and autoloads at boot; P9 serves the
  card from a folder. Online races pin the boot's profiles (`race_save_load`, SESSION 21) and restore the player's
  own at the end (`UnpinProfiles`).

### 1.8 What carries over from Free Ride (OF2, MEM1, FS1)

Per-rider locations (`freeroam_section`), the union of sections committed at D + 32 with the client's hold, lazy
eviction, the start points and spawns, the end at one race tick and the lobby's return; MEM1's arena past 64 MB and
the 384-block section pool; FS1's global world scripts run for a commit's sections, with the collect pool set aside
and emptied per section. Hooks that Free Ride turns off and this design turns back on, per rider:
`freeroam_collectible`, `freeroam_cash`, `freeroam_mission`, `freeroam_game_mode`, `freeroam_hud` (rows 0x80 and
0x100), `freeroam_paths`.

### 1.9 What is one-rider, site by site

Each item: the site [V], what it assumes, and what happens with two riders. S16-S22 are the review's; S23-S25 this
round's. Section 6.6 has the grep-driven counts behind them.
- **S1** `isMission*` / `setIs*`: profile 0, rider 0's character. The guest's challenges use the host's record.
- **S2** `cCollectPool::collect` -> `setBit(0, ...)`: rider 0. The guest's flakes go into the host's record.
- **S3** the bits at `raceDB.iLocationIdx` + the pool: one location. The wrong record when the riders are apart.
- **S4** `CollectPools[1]`, pool 0 for every location, unchecked: a second location's instances land at wrong bit
  positions; three locations overflow (FS1).
- **S5** `collectInst` removes found instances by rider 0's bits: a flake the host took is gone for the guest too.
- **S6** `cWScriptManState`, `LocalMissionId`, `MissionRiders[1]`, the playback location: one Big Challenge.
- **S7** mission offers, the Message Center, the FAQ popups (pause states 3, 12): a local pause stops both riders.
- **S8** `SetGameModeFunc` -> `eventbegin` -> `setState`: the whole game enters the event.
- **S9** `gamestate.cpp`'s `Players[0]` sites (the session teleport, the boost bar, a re-init): rider 0.
- **S10** `cBEMissionInterface::nextSessionID`: one pending session point.
- **S11** `gPaths`, one per game: one location's paths for resets and the AI.
- **S12** `BXrand` in the rewards: one machine's stream.
- **S13** `cBELibrary_userAwards`, `gNextEarningsLimit`: one awards log.
- **S14** (v2) the save generator and loader change the game heap, five interfaces and `playerDB`: no in-session use.
- **S15** `cOVStateHUD1P`'s rows read `Players[1 - rider]`: fine for slots 0-1; the career rows need a check.
- **S16** the difficulty get / set / difference: profile 0, rider 0 (beintplayer.cpp). The guest's results move the
  host's AI difficulty. Seen this round: the test switch `SSX3_TRACK_AI_DIFFICULTY` set profile 0's only [M].
- **S17** the race's location in `cWScriptMan::collect` (cash and peak) and `missionPass` (the peak); two copies,
  `newRace` and `raceDB`.
- **S18** mountain conquered only for rider 0 (`cGameModeMan::raceFinish`); career highlights from profile 0.
- **S19** `cCollectPool_collectCount`: a script's flake count reads rider 0's bits.
- **S20** `cBEMissionInterface::write/readFromReplayFrame`: profile 0's words only.
- **S21** the Big Challenge preview: a world rewind (1.4).
- **S22** the FE's career menus read rider 0's record (the map, the pause menu, the lodge stores).
- **S23** (new) `setupMissions` / `doMissionCmd`: Big Challenges only with `NumberOfPlayersAllocated == 1`.
- **S24** (new) `kMissionCmd_IsShowIcon`: every icon hidden while any local mission runs.
- **S25** (new) the path-0 event handlers: `iNumberAI = 5` whatever the humans (the race's three heats; Big Air's
  `iSimAI` hides it), score loops over `iNumberAI + 1` riders with the human at 0, `getHumanRider(.., 0)` for the
  heat's decision and the line-ups (26 lines in gamemode.cpp), `BoostPowerBar` on `Players[0]`, the medal only for
  the last human to finish.

## 2. The design

### 2.1 The session

- **Where it runs:** the dedicated race server, as every online mode (DESIGN 5): 60 Hz, clients send inputs and
  predict. No peer-to-peer.
- **Who hosts:** the player who opens a private lobby of two (HUB.md 25) and invites a friend; the lobby's host
  starts and can end the session. Private lobby only (Q-CTM6).
- **Joining:** each player picks a career save on their own machine and a character; the lobby shows each rider's
  summary (peaks open, percent complete, money). The lobby uploads the character's record (0xF88 bytes less the
  pointer, plus the save's CRC) to the service, which hands both to the race server; the server sends both records
  to both clients after the accept (a new message; the 1 KB descriptor carries only their hashes).
- **The descriptor:** Free Ride's `freeride 1` on path 0, mode 4, event 12, plus `career 1`, the records' hashes and
  the start. Two human slots, `ai 0` while exploring (events bring their AI, 2.6).
- **The start:** both riders at the host's last hub (`locLastHub`), side by side (Q-CTM9).
- **The end:** the host's End match, either player's Quit, or the lobby's timer (default none). Each end is a career
  commit (2.8), then the lobby, whose last race panel shows each rider's session.

### 2.2 The world

- Free Ride's world as it is: each rider's current and next locations, the union committed on the tick, lazy
  eviction, never a rider's own location evicted, the hold. A gate event adds its course to both riders' needs.
- **Memory:** two riders, each with a location and the next, plus an event's course: at most about 4 locations,
  under 6 [M MEM1: the 384-block pool held six locations, 271 blocks used; the game heap's high-water at 80.8 MB,
  its end at 112 MB, with six riders and rollback on]. An event's 4 AI make six riders, as online races run [M].
- **One shared world:** breakables, moving parts and the weather are one world for both. What is per rider is the
  career's view of it: collectibles and Big Challenge objects (2.4, 2.5).

### 2.3 Per-rider state: the career context

A host-only page (pc/ctm, in the rollback set) holds per rider:
- the profile slot (0 or 1: `iHumanID`) and the character;
- its location for its career and its pending teleport;
- its Big Challenge state: a copy of `cWScriptManState`, `LocalMissionId` / `LocalMissionCmd`, its mission rider;
- its session point (`nextSessionID`), its prompts' answers, its role in a gate event, its seeded reward stream.

**The context switch:** before the world script runs for rider k (`Being`), and around each mission process's update
(B3: the processes tick every frame, not only on a touch), the context swaps rider k's (the owner's) mission state
into the manager and sets "the career rider" to k. The back end's mission and collect calls read the career rider
instead of rider 0 (host-only `PC_HOOK`s in `cBEMissionInterface`'s getters and setters, `cCollectPool::collect`,
`collectInst` and `collectCount`, the difficulty calls of S16). With `career 1` absent every hook answers "not
handled", so the offline career runs the decomp's code.

### 2.4 Collectibles and money

- **Each rider collects for their own career:** the bit goes into that rider's record at that rider's location
  (S2, S3, S19); the cash and the peak come from the rider's location, not `newRace`'s (S17).
- **One pool per resident location** (S4), keyed by location, each with its own bit positions (an instance's index
  in its own location's list), raised on the host to the locations resident (memory pc-raise-hardware-limits), the
  64 ids checked. FS1's per-section set-aside becomes this.
- **The flakes stay in the world for both** (S5), if P2b allows: `collectInst` removes nothing in a career session; a
  rider's own found flakes are ignored for that rider and not drawn on its machine (presentation, as OM1b's
  `PcTracksPickupHidden`). `CollectFunc` removes nothing itself; if the world script hides a taken flake for the
  world (P2b), the hook answers the script for the taker only, and the flake stays for the partner.
- **The pickup sound** plays only for the local rider (presentation; F7).
- **The HUD:** the free-ride rows come back for the local rider; the points comparison row stays off.

### 2.5 Big Challenges

- **The goal** (Q-CTM4): per rider, both at the same time. **The path** (B3): first one at a time per session
  (CTM4a): either rider may start one; the partner's offers wait until it ends; then both at once (CTM4b) after
  P3b's log.
- **The one-player gates** (S23) open in a career session: the processes are created and the commands answered for
  two players (host-only, `career 1`).
- **Locks and completion from the rider's own record** (S1): a challenge locked in the guest's career is not offered
  to the guest.
- **Ownership:** a mission's tasks count only events from the rider who runs it; each process's update runs in its
  owner's context with `Being` set to the owner, so a timer-driven pass pays the owner (B3).
- **updateWorld** skips every active mission, not only `LocalMissionId` (CTM4b).
- **Icons and triggers:** the shared world's icons are drawn per local rider (presentation), from that rider's flags
  and its own running challenge (S24); the offer is gated per rider in the trigger path.
- **The offer** opens on that rider's machine only and does not pause anything (S7); Accept / Decline is a career
  command (2.9). **No Preview** in a session (S21): the offer card has no Preview line (or a client-side video later).
- **The mission rider:** one per running challenge, ghosted with the other rider; two in CTM4b.
- **Pass and fail:** pay and flag the owner's record; the replay restart is skipped in a career session.

### 2.6 Gate events

Three models (Q-CTM1): **(A) together only:** the rider at the gate opens a ready card for both; the partner answers
Join or Not now (10 s); Join teleports them to the start; Not now cancels the start for both. **(B) one event at a
time, joining optional:** Not now lets the starter ride alone while the partner explores. **(C) parallel events:** not
recommended (a per-rider game state machine and handler, two AI fields in six slots).

**Recommended: A first (CTM5, 5t, 5r), then B (CTM8) once P4b shows the outside rider can ride through the event's
states; not C.**

How a shared event runs:
- **The field:** two humans and 4 AI (Q-CTM2): the handlers' `iNumberAI` becomes 6 - humans in a career session
  (S25; measured: this alone ends the crash, 6.1). A solo event with the partner outside (B) also has 4 AI.
- **The heats** (race): both humans ride every heat; the next heat runs when either human placed top 3 among the AI,
  the heat repeats only if neither did (my call; the game's rule reads the first human only). The difficulty moves
  each record by its own result (S16).
- **The ranking:** every rider ranked (S25); each human's medal, money and difficulty move from its rank among the AI
  only, 1 + the AI ahead of it (F5): a partner never costs a medal. The podium and the HUD show the full order.
- **The medals at the lock:** when the last human finishes the final heat, every human is ranked and medalled, not
  only the last finisher (S25; 6.1). The mountain conquered is checked for each human (S18).
- **The start:** the starter's gate becomes a barrier: the event's course settles for both, then EventStart ->
  PreEvent -> Gate -> Riding run; the PreEvent card's Cross is each joined rider's career command.
- **Join and Big Challenges** (F6): the Join card warns "Your Big Challenge will end"; Join fails the joiner's
  challenge explicitly (SetGameModeFunc fails only the swapped-in one).
- **The results:** each human's results go to their own record; the awards log is per profile (S13); each machine
  shows its own rider's results.
- **The end:** each rider's PostEvent is local; when both have dismissed the results (or 30 s), the game returns to
  free roam at the event's end area. The forced Transport (UserSelect flag 2) does not run (B2); the travel menu is a
  local, optional one.
- **Ghosting:** contact off between the two humans by default (a lobby toggle); in B the outside partner is a ghost
  to the event riders, out of the AI's targets and out of the finish check (`isRaceFinished` waits for every human:
  P4).
- **Rival challenges** (1 AI): the rival is the starter's (their relations).
- **Locked for one:** an event locked in a rider's career can be ridden "along": raced, shown, not recorded for that
  rider (Q-CTM3); with F5's ranking it cannot cost the partner a medal.

### 2.7 Travel: Transport, Session points, the lodge (B2)

- **The game's travel states reset the whole game** [V]: `cGFSessionTeleportState::gainFocus` runs
  `initGameMode(12)` and `cGame::partialRestart` (every rider, the avalanche, the map, the replay, the script engine,
  the crowds, the missions' init, the global scripts, the audio); UserSelect fails the mission and sets the AI state
  for all, and restarts when the target is the current location; TransportWait's exit runs `AI->restart(PreRace)`.
- **So travel is a host routine** that never enters states 11, 14 or 15: the menu is local, the choice a career
  command; the rider is parked (frozen, ghosted, invisible to triggers) while the union commit loads the target and
  its sections settle; then only that rider is placed (`putAtStartpoint` and `cleanupAfterPutAt` on rider k) at the
  target's session or start point, and only that rider's Big Challenge fails (S9, S10 through the context).
- **Peaks:** a rider may Transport to any peak either player has open (Q-CTM3); credit only by its own locks.
- **The lodge:** not in a session in v1 (Q-CTM8): its exit is a load state (B2's reset). The lodge door's prompt is
  off; the pause menu keeps Save (a career commit).
- **The Message Center:** a local overlay over the running world, reading the local rider's record (S22).

### 2.8 Career data, commits and saves

- **The records in:** at the session's start every machine loads the host's record into `profileLib[0][c0]` and the
  guest's into `profileLib[1][c1]`, after the boot pin and with the hashes checked; each machine keeps its own
  `mpBoltsMap` pointer and builds the bolt map for (1, c1) (F1); both humans' rows of `currentStat` are filled from
  the records' `statDB`; `restoreVisibleFlags` and the interface discards run as `loadSaveProfile` runs them, all
  at one tick on every machine.
- **The server's word:** what a player earned is what the confirmed simulation wrote into their record.
- **Career commits:** at each event's end, each Big Challenge's end, every 5 minutes, the pause menu's Save and any
  end of the session, a commit tick C is decided from simulation state; the client begins C only once confirmed.
- **The server sends the record bytes** at C (N4): 4 KB, a few times an hour; the client writes the server's bytes
  with its own pointer kept, and compares its own hash only as a desync alarm. A lagging or rejoined client needs no
  confirmed copy of its own.
- **The write:** a host routine (pc/ctm) builds the profile from the player's own save file as loaded, with the
  played character's record replaced, the name and flag byte kept from the file, the CRC recomputed, and P9's
  crash-safe write. It never calls the game's generator or loader (S14, F3); the commit changes no state-hash group on
  the writing machine. Session statistics go to a PC-only file beside it.
- **The offline copy** (F2): after a session, the race's `UnpinProfiles` would put back the pre-session record of a
  career the boot autoloaded, and the offline game's next save would erase the online progress. **The offline game
  reloads the career from the card after a session** (the FE's load path, before the menus), so memory holds the
  committed save. (The alternative, patching the kept copy at each commit, depends on which slot the player rode.)
- **A CTM save stays an offline save:** the same format; the offline career loads it and resumes at its last hub.
- **Whose mountain** (Q-CTM3): travel opens what either has open; events and Big Challenges credit only a rider who
  has them unlocked; collectibles and money count anywhere.
- **The awards' randomness** (S12): a per-profile stream seeded from the session seed and the profile's award count
  covers all three `BXrand` draws, in the rollback set.

### 2.9 Decisions as simulation input

Every career decision is a small command in the rider's input (a new input field, as Showoff's AUTO flag, SESSION
28): accept / decline a Big Challenge, join / not now, PreEvent ready, Transport (target), Session (point), Save,
dismiss results. The server stamps it at the frame it closes; every machine applies it at that tick. The menus that
produce them are local UI over the running world (pc/net/pause.cpp's model). The protocol number is the next free
one when CTM6 starts (N3; OL1a is 10).

### 2.10 Drops and reconnects

- **A drop parks the rider:** frozen, a ghost, invisible to triggers and collectibles, earning nothing, out of any
  event (a DNF). No bot rides it. The session goes on for the partner; the parked rider's location stays resident for
  2 minutes, then its need is released (N6).
- **A reconnect regroups** (Q-CTM7): the server picks a regroup tick, makes a career commit for both, ends the session
  and starts a new one from the confirmed records, each rider at the session point nearest where it was. The regroup
  waits until the staying rider has no running Big Challenge or event, at most 60 s (F6). Both see a short load.
- **Not back in 2 minutes:** the parked player's save is written up to the last commit when they return to the menus
  (the server's bytes kept with the lobby); the session continues for one.
- **A desync:** the existing recovery (SESSION 18), failing it a regroup.

### 2.11 Anti-cheat basics (casual co-op between friends)

- Inputs only: positions, scores and pickups come from the server's simulation.
- **The server checks each uploaded record at CTM6** (F8), and refuses the session on a failure: the CRC, ranges
  (money and totals within what the game can earn, bits only where the tables have entries, attributes 5-55) and
  **the gear** (`mBolts` against the character's bolt list: every machine loads both riders' models from it, so a bad
  item could crash both). +0x288 is skipped.
- A modified client desyncs itself; it cannot write the partner's save. Nothing is ranked.

### 2.12 Determinism, the rollback set

- **Already in the set:** `cBELibrary_profileLib` (game `.bss`), `currentStat`, the world script manager and missions
  (arena), the riders, Free Ride's page.
- **Added:** the career context page, the per-location collect pools, the event roster; all decided from simulation
  state and inputs.
- **Hash:** the named-field hash adds each human's record (less +0x288) and its `currentStat` row every 60 ticks.
- **Commits** are not fences; a teleport's load is Free Ride's commit and fence.

### 2.13 Presentation

- Each machine draws its own rider's HUD, prompts, music (the location-driven song for the local rider), icons and
  pickup sounds, and the partner's marker on the map and as a nametag (N3H).
- Notices for the partner's milestones: "Partner completed Brash Bash 1", "Partner unlocked Peak 2".

## 3. Open decisions and recommendations (best judgment unless the user decides otherwise)

| Decision | Options | Recommendation |
|---|---|---|
| Event model | A together only; B optional join; C parallel | A first, then B; not C (Q-CTM1) |
| AI in events | 4 AI; 7 riders; 2 AI per rider | 4 AI, each human ranked among the AI (Q-CTM2) |
| Whose mountain | host's; each own; union travel + own credit | union travel, own credit (Q-CTM3) |
| Big Challenges | per rider at once; shared; one for both | per rider; one at a time first (Q-CTM4) |
| Saves | local from the server's bytes; cloud | local, the server's bytes (Q-CTM5) |
| Lobby | private only; matchmaking | private only (Q-CTM6) |
| Drop | park + regroup; bot rides; end | park + regroup, waiting for a running challenge (Q-CTM7) |
| Lodge | between sessions; in session | between sessions (Q-CTM8) |
| Start | host's hub together; each own hub | host's hub together (Q-CTM9) |
| Same character | allowed; not | allowed (Q-CTM10) |
| Contact between the two | off + toggle; on | off by default, a lobby toggle (my call) |
| Heats with two humans | first human decides; either; both | the next heat if either qualifies (my call) |
| Reward randomness | seeded career stream; BXrand | seeded stream, all three draws (my call) |
| Save writer | host routine; the game's generator | host routine (my call: S14, F3) |
| The offline copy after a session | FE reloads the card; patch the kept copy | FE reloads (my call: F2) |
| Commit times | event end, challenge end, 5 min, Save, end | all of these (my call) |
| Hash coverage | records less +0x288, stat rows, every 60 ticks | yes (my call) |

## 4. The user's decisions (Q-CTM): superseded by CTM3.md (private notes) (2026-12-20)

None of these is decided; each recommendation stands until the user answers.
- **Q-CTM1 - Event model.** Recommended: together-only events first, then "one event at a time, joining optional".
  Trade-off: together-only keeps the game's global event states; optional joining needs the outside rider out of the
  finish check and the start placement (P4). Two-human events now run in scratch (6.1).
- **Q-CTM2 - The AI field.** Recommended: 4 AI in every gate event (two humans + 4, or one + 4 with the partner
  outside), each human's medal from its rank among the AI only. Trade-off: one AI fewer than offline; 7 riders would
  grow the rider arrays past 6 (the overflow of B1).
- **Q-CTM3 - Whose mountain.** Recommended: travel to any peak either player has open; events and Big Challenges count
  only for a rider who has them unlocked (else "ride along", which cannot cost the partner a medal); collectibles and
  money count everywhere. Trade-off: a newcomer rides anywhere with a friend but cannot skip their own peak passes.
- **Q-CTM4 - Big Challenges.** Recommended: per rider, both at once as the goal; one at a time in the first build.
  Trade-off: the first build makes a partner wait for the other's challenge; simultaneous ones need the game's
  one-player gates opened and the mission state per rider (S23, S24, B3).
- **Q-CTM5 - Saves.** Recommended: each player's own local save, written at career commits from the record bytes the
  server sends; the offline game reloads the card after a session. Trade-off: progress lives on the player's PC; a
  cloud copy is a hub feature for later.
- **Q-CTM6 - Lobby.** Recommended: a private lobby of two, each picking their save and character; no matchmaking.
- **Q-CTM7 - Drops.** Recommended: park the dropped rider; on return both reload in a regroup at nearby session
  points, which waits (up to 60 s) for the staying rider's challenge or event to end; after 2 minutes the partner
  continues alone. Trade-off: a short load instead of a minutes-long catch-up; a bot never earns a partner's progress.
- **Q-CTM8 - The lodge.** Recommended: shop in the offline career between sessions; no lodge in a session in v1.
- **Q-CTM9 - Where a session starts.** Recommended: both riders together at the host's last hub.
- **Q-CTM10 - The same character twice.** Recommended: allowed, told apart by colours and nametags (online races
  already run duplicates with different looks: N8, N9). Measured: two Psymons (profiles 0 and 1) rode a career race,
  each record its own (6.1).

## 5. The implementation plan

Every round: offline first behind the descriptor's `career 1` (inert without it), src only as host-only `PC_HOOK`
lines, new code in pc/ctm. Each round's gates: elf_check (PS2 byte-identical), the classic gate -O0 and -O2
identical, races, trick events and Free Ride identical per tick against the base, the sync test (K 8, wrong 2)
0 failures, Windows = Linux hashes, trap / odr / override / cc / pun / fmt_check, the determinism audit, layout_check,
**the offline career check** (an existing save loads, resumes at the lodge door and saves again byte-for-byte, +0x288
skipped) and **the offline career route** (CAREER.md's s0f: free roam, a flake, a Big Challenge, an event) compared
per tick against the base with `career 1` absent.

- **CTM0B - probes (done, this round).** Section 6.
- **CTM1 - the career context, collectibles and money.** The site table (6.6) checked in as the round's first output;
  the context page; two records pinned in profiles 0 and 1 (F1: pointer kept, bolt map for (1, c1), `currentStat`
  rows); per-location pools and per-rider bits (S2-S5, S17, S19); money; the HUD rows; the seeded reward stream; the
  records in the hash; P2b first. *Test:* offline lockstep, two riders apart on Peak 1, scripted pads through flakes:
  each record's bits, counts and money as each rider took them; a flake A took still takeable by B (only if P2b
  allows); two Zoes with different gear (N5); the sync test.
- **CTM2 - career commits and saves.** The commit tick, the hold, the record bytes, the host writer, the PC-only
  statistics, the FE's reload after a session (F2). *Test:* a commit's save loads offline (Linux and Windows) and
  resumes at its hub; it equals the offline career's save of the same record (+0x288 skipped); a crash mid-write
  leaves the old save; the commit changes no state-hash group; a CTM session, then the offline career in the same
  process, then a save: the CTM progress is still there.
- **CTM3 - paths and travel per rider.** Each location's paths per rider (S11); the host travel routine (B2): parked
  rider, union commit, `putAtStartpoint` on rider k only; S9, S10. *Test:* B transports to Peak 2 while A rides Peak
  1; both reset correctly; A's rider, map and mission hash groups equal a run without B's teleport, tick by tick.
- **CTM4a - one Big Challenge at a time.** The one-player gates opened (S23); flags per rider (S1); the owner filter;
  per-owner process updates; local offers without a pause and without Preview (S7, S21); icons per local rider
  (S24); career commands. *Test:* B runs and passes a challenge while A rides through its targets: the flags and the
  money in B's record only, A's unchanged; A's offer waits until B's ends; the sync test.
- **CTM4b - two Big Challenges at once,** after P3b: per-rider mission state, `updateWorld` skipping every active
  mission, two mission riders. *Test:* A passes while B's runs: B's mission objects and HUD state unchanged by A's
  pass (hash groups); one passes and one fails; a timer-driven pass pays its owner.
- **CTM5 - races, together only (model A).** The handlers' AI count, the full ranking, every human medalled at the
  lock (S25, 6.1), rank among the AI (F5), the heats' rule, the difficulty per record (S16), S18; the invite, the
  barrier, a local PostEvent, no forced Transport. *Test:* both race Snow Jam from Peak 1 through all three heats:
  medals, money and difficulty in each record (the 6.1 probe as a check); an event locked for one rides along
  unrecorded; the sync test.
- **CTM5t - trick events** (Slopestyle, Big Air, Super Pipe): the simulated AI's score table with two human rows.
  *Test:* both ride a Slopestyle: each record's score stats and medal; the AI's drawn scores unchanged.
- **CTM5r - rival and peak challenges** (one rival or none; started in a backcountry, which `eventbegin` skips).
  *Test:* A starts a rival race with B joined: the rival is A's; each record as its own result.
- **CTM6 - online.** The records through the lobby, the service and the server; the server's checks (F8); career
  commands, the records' messages; drops (park) and the regroup. *Test:* loopback, 2 humans at 65 ms: a 20-minute
  scripted session with flakes, a Big Challenge, a shared race, a drop during the partner's Big Challenge and a
  regroup; hub_check with 2 humans on Windows; both saves load offline; a save with a foreign bolt is refused.
- **CTM8 - optional joining (model B),** after P4b: the outside rider (a ghost, out of the ranking, the finish check
  and the AI's targets), the gates closed while an event runs, the partner's status line. *Test:* A races alone while
  B collects flakes and finishes a Big Challenge; both records right; the sync test.
- **CTM7 - polish.** The map marker, the partner's notices, the Message Center online, the lobby's summaries.
  *Test:* by eye with frame dumps.

Order: CTM1, CTM2, CTM3 and CTM4a in either order, CTM5, CTM5t, CTM5r, CTM6, CTM4b, CTM8, CTM7. Each round updates
this file.

## 6. The probes, their results, and the risks

### 6.1 P6: two humans in a career race (B1) [M CTM0B]

Setup: a Linux -O0 build of fork 75301d42 in scratch with env-switched host-only probes (nothing lands); offline
lockstep descriptor runs (null graphics and audio), Snow Jam (location 0), path 0, mode 0, event 0, 2 humans + 4 AI
(OF2's `race2.txt` with `path 0`); the input bot (`PcNetGlueBot`) driving both humans; the harness starting a path-0
event at Riding and riding through its heats.

- **The cause:** a log of the update's rider list at the first tick: 2 players, 5 computers, 7 riders allocated;
  `Players[0]` held the fifth computer (written as `Riders[6]`), whose overlap list read as null: the crash.
- **Fix 1, the AI count** (`cGMRaceHandler::init`'s three `iNumberAI = 5` become 6 - humans when two humans ride):
  the race runs to the finish line, no crash. The sixth rider was unranked (its score 0x09090909, place 7).
- **Fix 2, rank every rider** (`raceFinish`'s loop over `iNumberAI + humans`): all six ranked.
- **Fix 3, medal every human at the lock** (`cGameModeMan::raceFinish`: when the results lock, the humans who finished
  earlier are ranked too). Run on the final heat (the probe starts the event there; the harness cannot pass the
  transport scene between heats, below): rider 1 won, rider 0 came 2nd and finished last. Without fix 3 the winner's
  record took 1,000 (its riding money) and no medal; with it 11,000, the race's score entry with its gold, a peak
  medal, a highlight, a reward and an item (`mBolts`). The runner-up took its silver and 5,000 either way.
- **Records** (each human's record against the race's start, +0x288 skipped), both humans earning, each in its own
  bytes: heat 1: money and lifetime earnings (1,500 and 500; with the characters swapped 0 and 1,000),
  `mScoreStats`, `mRiderBest`, `mCareerHighlights`, `bFirstTimeWorldCircuit` cleared. The final heat (all fixes):
  5,000 and 11,000 (swapped: 5,000 and 10,500), `mScoreStats`, `mPeakMainEventMedals[0]`, `mCareerHighlights`, the
  rewards; the race ended at the podium (flow 12) and the harness exited cleanly. Rider 0's record also took
  collectible bits at Snow Jam (`mCollectibles[0]`), rider 1's none: S2 writes every pickup to rider 0, so who took
  them is not told apart here (CTM1's test). Two Psymons (profiles 0 and 1) rode heat 1, each record its own.
- **The heats:** heat 1 -> the standings' Continue -> NextHeat -> EventStart ran; EventStart then waited for the
  scene after the transport sequence (NIS list 1) in the descriptor harness, which starts a path-0 event at Riding
  rather than from free roam. A harness limit, not the game's: the career's own start (`eventbegin`) is CTM5's test.
- **The minimal set** for a two-human career race: the three fixes above, in gamemode.cpp only, host-only and behind
  `career 1`; plus, for the heats, the rule in 2.6 (the game's next heat follows the first human's place).
- **Trick events:** a path-0 Slopestyle (location 5) with two humans rode 6,000 ticks with no fix and no crash: two
  riders, no AI loaded [M]; its score table's two human rows are CTM5t's.
- **Not covered:** rival and peak challenges (CTM5r), the real gate start from free roam (`eventbegin`, CTM5).

### 6.2 P1: memory [M MEM1, OF2; A]

The 384-block pool held six riders on six locations (271 blocks used, the largest union estimated at 287), the
game heap's high-water at 80.8 MB (the heap ends at 112 MB), rollback on [M MEM1]. Two riders' current and next
locations plus an event's course are at most four locations, so they fit; an event's 4 AI make six riders, as every
online race. Not measured: a second mission rider (CTM4b's test adds the heap's high-water).

### 6.3 P2 and P2b: collect pools [V; M FS1]

- **P2:** one pool slot; every location declares pool 0 (about 30 instances each) [M FS1]; bits by position in the
  pool; the record at the race's location + the pool id; 64 ids unchecked. Two resident locations in one pool would
  write wrong positions of the wrong record (S3, S4). The design's per-location pools stand (2.4).
- **P2b (open, CTM1's first step):** what the world script does to a taken flake (`CollectFunc` removes nothing and
  returns 1). Run: two riders take the same flake offline; log the instance's active node and visibility after each
  take. If the script kills it for the world, the career hook answers `CollectFunc` with 0 for a rider who has the
  bit and keeps the instance for the other (2.4).

### 6.4 P3 and P3b: missions [V]

- **P3:** the mission units' rider reads are S1 (profile 0, rider 0), S6, S19-S21; and the game creates no mission
  process and answers no command with two players (S23): with two humans today there is nothing to own. Ownership by
  `Being` is the design's (2.5).
- **P3b (open, before CTM4b):** `updateWorld` runs every non-local mission's world-update script; `IsShowIcon` hides
  every icon while one runs (S24). Still to log: what each world-update and pass script shows, hides or arms, and
  which rider's flags it reads (a log of `doMissionCmd`'s commands and the instances they touch, per script).

### 6.5 P4: the outside rider [V]

- EventStart sets the AI state for every rider (pre-race), resets the replay and loads the event's AI; Gate resets
  and starts the replay and the countdown for all; Riding starts every rider; Finishline ends the recording.
- `cAI::isRaceFinished` waits for every human, so an outside rider would hold the race's end forever: model B needs
  the outside rider out of it (and out of the ranking and the AI's targets).
- A backcountry's peak challenge: `eventbegin` maps 14-16 to free ride, so those challenges start another way
  (CTM5r reads their trigger).
- **P4b (open, before CTM8):** the measured run: two riders in free roam, one touches a gate with
  `freeroam_game_mode` off; a log of the other rider's position, AI state and inputs through the event's states.

### 6.6 The one-rider site audit (F4) [V]

`git grep` over src/*.cpp at fork 75301d42, comment lines excluded (the lines CTM1 turns into its site table):

| Pattern | Lines | Files (lines) |
|---|---|---|
| `getCharacterID(0)` | 38 | beintmission 12, uitemplatemap 9, ovstatepause 6, beintplayer 5, 4 more |
| `getProfileIndex(0)` | 1 | gamemode 1 |
| `Players[0]` | 28 | gamestate 7, gamemode 6, ai 5, ovtemplatedialog 3, beintplayer 3, 4 more |
| `Riders[0]` | 36 | soundsys 17, ssxAudio 3, scriptcontroller 3, ai 3, bankmanager 2, playbackman 2, 4 more |
| `profileLib[0]` | 21 | beintplayer 10, beintmission 10, beintscore 1 |
| `getHumanRider(.., 0)` | 46 | gamemode 26, fepopupmisc 10, festatebuyattrib 4, ovstatepause 2, 4 more |
| `NumberOfPlayersAllocated == / != 1` | 2 | wscriptman 1 (`doMissionCmd`), wscriptprocess 1 (`setupMissions`) |

In gamemode.cpp the one-human lines sit in the race handler (init 5, raceFinish 5, the line-ups 2), the Big Air
handler (init 10, raceFinish 13), the rival handlers (init 6, raceFinish 2 each), the time and point handlers, and
`cGameModeMan::raceFinish` (3). The sound sites (`Riders[0]`) are presentation; the FE sites are local menus (S22).

### 6.7 The risks

- **R1 The event state machine is global (S8).** Model A does not depend on the outside rider; B needs P4b.
- **R2 One collect pool, one race location (S3, S4).** Per-location pools (CTM1); P2b decides the flakes' sharing.
- **R3 Mission code assumes one player (S23, S24, B3).** CTM4a opens the gates for one challenge; P3b before 4b.
- **R4 Career code draws `BXrand`** (S12): the seeded stream; the determinism audit lists `BXrand` callers in src/be
  and the mission units, and the world scripts' `AIRandomFunc` (already a simulation stream).
- **R5 The save code changes simulation memory (S14).** The host writer never calls it.
- **R6 Memory:** retired for two riders and an event by MEM1 (6.2).
- **R7 The regroup** starts a session from records and places: built offline first in CTM6.
- **R8 Retail event code meets a second human** (S25, S16, S18): the race's set is measured (6.1); trick, rival and
  peak events are CTM5t / 5r's.
- **R9 The lodge mid-session** (only if Q-CTM8 is answered "in session"): a round of its own.
- **R10 A partner's hacked save:** the server's checks, gear included (CTM6).
- **R11 Long sessions:** CTM6's 20-minute loopback, then a 60-minute soak with CAREER.md's autopilot.
- **R12 The game's travel restarts everyone (B2):** the host routine; CTM3's per-group hash test.

## 7. Sources read

- Rounds CTM0 and CTMR: DESIGN.md, MODES_ONLINE.md (8, 11, 12.2-12.7), SESSION.md (18-21, 28-31), RESIDENCY.md,
  HUB.md (25, 27), RACE.md, DETERMINISM.md, docs/port/CAREER.md, SAVE.md, MODES.md, CTM_REVIEW.md (private notes).
- Round CTM0B, fork 75301d42: src/main (gamemode, gamestate, game, gameload), src/fe/festateloadscreen.cpp
  (EventStart, Finishline), src/ai (ai, rider), src/wscript (wscriptman, wscriptprocess), src/seg/seg_1FBE38.cpp
  (CollectFunc, SetGameModeFunc), src/be (beintmission, beintscore), include/be/bedbprofile.h, include/ai/ai.h,
  pc/net (race, netglue, freeride), pc/tracks/race.cpp (the autopilot).
- Runs: section 6.1; the scripts and the probe patches are kept in the workspace's scratch backup (ctm0b), not here.
