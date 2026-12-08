<!-- Published copy of the working note tracks/FREESTYLE.md (privacy-scrubbed and regenerated): do not edit it here. -->

# Slopestyle (Tricky's Showoff) on imported tracks (round T5F, 2026-12-05)

*Retitled 2026-12-07: the event reads "Slopestyle" everywhere (the user, 2026-12-06; section 10). "Freestyle" below is
the port's earlier working name; it stays in code identifiers (`kPcModeFreestyle`, `race_freestyle.json`) and in this
file's name, which other notes link to.*

Track Packs' Freestyle starts SSX 3's slopestyle, `kGAMEMODE_SLOPESTYLE` / `kGAMEEVENT_SLOPESTYLE` (game mode 1,
event 1), on the single-event game path (1) on an imported track's `_S` world. Before T5F the row was listed but
disabled ("Not available yet on imported tracks"). Round T5F makes it a runnable, solo event with Tricky's Showoff
rules where they differ from SSX 3's, on the game's own screens. Fork 7cf0a8a8 + the T5F patch; importer 15,
compiler 15, IR 1.10, behaviour member version 6. Frames for the user: play/review/t5f/.

## 1. Recon: Tricky's Showoff [verified: SLUS_203.26 sha256 checked by the importer, its data]

"Showoff" in Tricky's code is game mode 3 or 5 (RECON_MODES.md (private notes) §2).

| Rule | Tricky (evidence) | SSX 3's slopestyle | The port (T5F) |
|---|---|---|---|
| Riders | the Showoff run is solo (the user, D11) | single event: 1 computer (`iNumberAI` 5 - `iSimAI` 4: gamestate.cpp) ranked with 4 simulated scores | solo: `iNumberAI` = `iSimAI` = 0 |
| Clock | the course table (0x332f28, 28-byte rows) word +12, 1/100 s: Garibaldi 12,000, Alaska 13,500, Untracked and the tutorial 0, every other course 9,000. 0x113784 stores it / 100 into the race manager's +20 in modes 3 / 5; 0x1138b0 counts it down 1/60 a frame | location 0's slopestyle limit (`cBENewRaceInterface_getTimeLimit` x 60) | Showoff's clock (the behaviour member's header): `uiTimeLimit` = clock x 60 / 100 ticks |
| The clock at 0 | 0x1138b0 runs the finish (0x11da40) for every rider and shows its message (0x234058); the points stand | cRider::updateFinishTest: did-not-finish, score 0 | T5F-T5F4: a finish with its points (hook `freestyle_timeout`). **Since T5F5: SSX 3's rule, DNF** (the user's decision; §11.2) |
| No clock (0) | Untracked and the tutorial (`trick`). 0x1138b0 has no test for 0 (the clock less 1/60, at or below 0 the finish), so a 0 clock would end the run on its first frame; how Tricky runs Showoff on Untracked (if it does) was not found | - | T5F: untimed. **Since T5F4: SSX 3's Happiness Jam** (the user's decision 2; §8.1) |
| Time gates | SOP race-line event 11 (the handler's code 12 at 0x11a348: handler = file code + 1) adds its argument in seconds (0x11e6f8) in Showoff, once per pass | checkpoints (cPathSys `CheckpointList[6]`, slopestyle only): `cGMBigAirHandler::riderCheckpointHit` adds seconds x 60, HUD fx 41 | SSX 3's checkpoints, one per gate and pass |
| Paths | the world loader (0x25F0B4) reads `<world>.sop` in modes 3 / 5, `<world>.aip` otherwise (same format) | - | `race_freestyle.json` from the SOP: paths, AI paths, lanes, gates |
| Gems | effect record 14 (0x11e660): in modes 3 / 5, with the rider's state +0x424 in {1, 3}, 0x155cd0 sets the trick multiplier (+40) to max(itself, value); the trick reset (0x157008) puts it back to 1.0. The gem's chain: the pickup, 2 particle records, a State node arg 2 (dead) | `cRider::flagEventTrickMultiplier`: in MS_Air or MS_Railslide, `cRiderMetrix::evCollectMultiplier` (max(CurTrickPointMult, value), HUD fx 4) and the icon sound 2 | the pickup behaviour: SSX 3's own `flagEventTrickMultiplier`; the gem dies on the hit |
| Laps | Megaplex: the start section plus three laps in every mode but the tutorial (FREERIDE.md §5) | - | `LapsOn` includes a standalone Freestyle |
| Medals | T5F: not located; **found by T5F3**: the table at 0x335370 and Pipedream's constants (§7.2) | rank 1 / 2 / 3 against the field | T5F: none. **Since T5F4: Tricky's thresholds** (found by T5F3 at 0x335370, §7.2; the user's decision 1; §8.2) |

The gates per course (SOP event 11, seconds): Garibaldi +75 / +75 / +45; Megaplex +150 on the start line, +120 on the
two lines that re-enter from the tube's top (alternative routes); Pipedream +90 / +90; Snowdream +60 / +90; Untracked
none. Effect record 16 (0x11E8A0) also adds to the clock [I: no course's data uses it; not imported]. Alaska's and
Untracked's SOP lanes differ from their AIPs'.

## 2. Design

**Importer 15** (tools/tracks/importers/tricky): `showoff_race` decodes the SOP as the AIP (`race.build(...,
member="SOP")`), takes its six lanes, its lap marker and its time gates (`race.time_gates`: a gate is an event at
its line's base distance minus its position; parallel lines' gates within 500 cm are one checkpoint, at the greatest
distance left, with the largest bonus: Megaplex's 120 s lines are reported as unsupported, the checkpoint gives
150 s), and the clock (`worldconf.showoff_clocks`: the course table, the ELF's sha256 checked). `behaviours.py`
turns a hit effect with record 14 into a `pickup` (the multiplier, `dead` from the State node, the object's box plus
`FORCE_MARGIN`). IR 1.10 (IR.md §21). Compiler 15 (COMPILER.md §18): the `_S` world's view of the chunk, the
checkpoints repeated per pass on a lap course, behaviour member version 6 (pickups, the clock).

**pc/tracks/freestyle.cpp** (hooks; host only, PC_HOOK lines in src):

| Hook | Where | What |
|---|---|---|
| `freestyle_rules` | the end of `cGMBigAirHandler::init` (each heat's start, a restart's too) | solo (`iNumberAI`, `iSimAI` 0; `uiFinalScores` cleared, `sortScores`), the time limit from the clock, untimed when 0 |
| `freestyle_timeout` | `cRider::updateFinishTest`, after `mDidNotFinish = 1` | the time-out is a finish: `mDidNotFinish` cleared, the points kept. **Removed by T5F5** (§11.2) |
| `freestyle_hud` | `cOVStateHUD1P::onUpdate` (the host draft), the flags from the event's row | no standings panel (flag 0x10: places against the other scores; there are none) |
| `freestyle_results` | `cOVState_FINAL_STANDINGS::onGainTransition`, the rows' count | the rider alone |
| `freestyle_results_medal` | the same, after the medals and the help text | T5F: no medal. Since T5F4: the medal by points (Tricky's thresholds), the bests file (§8.2) |
| `freestyle_jam` (T5F4) | the end of `cGMRivalPointHandler::init` | Untracked's jam: the time limit from simDB row 14, 300 s (§8.1) |
| `freestyle_preevent` (T5F4) | the end of `cOVState_FREESTYLE_PREEVENT::onCreateScreen` | the goal (the thresholds), the clock, no standings (§8.3) |

`PcFreestyleStandalone`: slopestyle off the career's path while a Track Packs Freestyle pick holds location 22.
`PcFreestyleTick` logs the checkpoints' bonuses (the log only). pc/tracks/race.cpp: `Pickups` (each AI tick after
the toggles: the first rider in AI order, not resetting or finished, inside a drawn gem's box takes it: SSX 3's
`flagEventTrickMultiplier(value)`; a `dead` gem's instance loses its drawn and collide flags, in game memory, so a
rollback restores it, as the toggles' state); `LapsOn` gains the standalone Freestyle (FREERIDE.md §6).
pc/fe/trackpacks.cpp: Quit after a Freestyle opens Track Packs on the track's modes, as after a free ride.
pc/tracks/packs.cpp: the `freestyle` row is ported.

## 3. The user's decisions (2026-12-05)

1. **Medals: by score** (built by round T5F4, §8.2). Gold / silver / bronze from per-course score thresholds, from Tricky's own Showoff data if it
   has them (not located by T5F: look in the course table near 0x332f28, the .sop, the FE's results code), else
   SSX 3's own slopestyle / freestyle thresholds; the best medal and score saved per track (pc/ save data, its own
   file). No invented thresholds (memory track-mechanics-from-data): if neither source exists, report it.
2. **Untracked: Happiness's rules** (built by round T5F4, §8.1). The user: Untracked is essentially the developers' test run of a
   Happiness-like track for SSX 3, a backcountry course, so it gets the logic of Happiness's freestyle version: no
   checkpoints, a 1v1 to win against an AI rider. So Untracked's Freestyle runs SSX 3's backcountry
   freestyle rule as SSX 3's own Happiness event does (its event / game-mode setup read from the decomp: the 1v1
   against one computer rider, no checkpoints, the score decides; its time limit is Happiness Jam's own: 300 s from
   simDB row 14, T5F3 §7.3; main's first paraphrase said "no clock", which the user's words do not), not the solo
   Showoff run.
3. **The gem particles: later**, with one particles round (gems, Pipedream's fire, prop effects) once Tricky's particle
   system is decoded.
4. **The name: "Slopestyle" everywhere the player reads it** (the user, 2026-12-06: every place that says
   freestyle or showoff should say "Slopestyle"). The mode's labels: the track packs'
   mode row, the hub's Quick Match tab and its help line, the solo results title ("<track> - SLOPESTYLE", §10), the
   bests file's header. The code's and the formats' identifiers keep "freestyle" (kPcModeFreestyle, the manifests'
   "modes", the IR's race_freestyle.json, pc/freestyle.txt and its "showoff" rule key), so no format or save
   changes; "Showoff" stays in notes and logs only where it names Tricky's own mode, code or data.

## 4. Checks

Linux lockstep -O2 (`SSX3_CLOCK` fixed), the autopilot (`SSX3_TRACK_AUTOPILOT=1`), worlds imported and compiled by
importer / compiler 15 (HEAD's worlds by HEAD's tools for the comparisons). Test builds only: the host drafts compile
before `--patch-dir` adds the new `pc_hook.h` declarations, so the test builds declare `PcHook_freestyle_hud` for the
draft (a forced include on Linux, a copied host dir on win32); a build from a tree with the patch needs neither.

| Check | Result |
|---|---|
| Garibaldi Freestyle | solo (`iNumberAI`, `iSimAI` 0), time limit 120 s; checkpoints at race ticks 3,992 / 8,509 / 12,531: +75 / +75 / +45 s; the finish line at race tick ~14,700, 2,260 points; results: the rider alone, no medal, Restart / Replay / Records / Quit |
| Snowdream Freestyle | 90 s; +60 s at race tick 3,537, +90 s at 5,960; the finish, the results |
| Megaplex Freestyle (laps) | 90 s; the lap marker 4 -> 3 -> 2 (428,418 / 286,792 cm left), +150 s at race ticks 3,190 and 9,071 (passes 1 and 2); on lap 2 the autopilot is caught in a tube's forces (instances 1212-1216, at (-21,346, 24,070)) and the clock runs out at race tick 23,401: the run ends as a finish with its points (`freestyle_timeout`), the results (§5) |
| Pipedream Freestyle | 90 s; +90 s at race tick 1,682; the clock runs out at race tick 10,801 (the autopilot reaches neither the second gate nor the end): a finish with its 3,470 points, the results |
| Untracked | clock 0, no gates, no gems: untimed (§3) |
| The gems (a Snowdream fixture: three gems' boxes moved onto the autopilot's line, a scratch IR) | rider 0 took the x2 gem in the air (motion state 1) at AI tick 1,890: multiplier 2; the x5 in the air at 4,371: 5; the x3 on the ground at 6,762: 1 (SSX 3 takes a multiplier in the air or on a rail only); each gem hidden after its hit; the results' replay takes them again at the same ticks (the instances' flags restored with the replay's start) |
| The gems on the real worlds | 79 / 43 / 38 / 62 gems (Garibaldi / Snowdream / Megaplex / Pipedream), all drawn at AI tick 0; the autopilot's lines pass none (closest about 3 m from a centre: its paths are the race lines) |
| The other courses | all 11 import and compile F / R / S: Elysium +90 / +110 / +100 s, Mesa +90 / +90 / +60, Merqury +90 / +75 / +150, Aloha +120 / +45, Alaska (135 s) +150 / +110 / +30; Trick Tutorial clock 0. Alaska's free-ride start took an AIP path index (99) that the SOP does not have: a freestyle world's non-lane starts take lane 0's SOP paths |
| Race and Free Ride unchanged (HEAD's build and worlds vs the patch's, tick logs) | identical: Race on Garibaldi (to race tick 14,940), Snowdream (10,200), Megaplex (18,120), each with the results' replays; Free Ride on Garibaldi (14,640), Megaplex (18,720, the laps), Snowdream (9,960), Pipedream (3,960). The `_R` / `_F` worlds hold no pickup (the gems are `_S` only) |
| Restart / Quit from the results | verified by round T5F2 (§6.1): Restart -> a second run -> its results -> Quit -> Track Packs on all five courses |
| Garibaldi after the start fix (the free-ride start on lane 0's SOP paths) | the same run: identical at every 600th race tick to the finish |
| classic_check -O0 / -O2 | identical, 3,000 race ticks |
| elf_check (the src patch applied) | asm-only build checksum OK; the hybrid build byte-identical to retail |
| trap / odr / override / cc | 0 traps (-O0, -O2); odr: -O0 0 outside the baseline, -O2 the same 2 outside the baseline as HEAD's build; override_check 26 overrides, 68 hooks, 0 findings; cc_check (win32) 0 fatal |
| Determinism audit | 0 findings (Linux -O0, -O2; win32) |
| Sync test (`SSX3_SYNCTEST=8`, `SSX3_SYNCTEST_WRONG=2`), the Snowdream fixture | the three pickups at the plain run's AI ticks (1,890, 4,371, 6,762) with no failure in their windows (the gem's state is in game memory). **20 failures in one window, AI ticks 8,124-8,131** (race tick ~7,944, the rider slow on the ground at (88,909, -73,312, -92,483); groups r0.pos / mat / vel / slew / timers / ground), and the run then leaves the plain run's line. **The same window fails with no pickup taken** (the unmodified `_S` world: 20 failures, the same ticks), and no `behaviours.json` entry is within 47 m: not the gems; the cause is not found (§5) |

## 5. Open

- Restart, Quit and the sync test's window: settled by round T5F2 (§6). **Megaplex's air-shaft corner: found, not
  fixed** (§6.3).
- A second Freestyle after Quit stopping at My Rules: **fixed by round T5F3** (§7.1).
- The user's decisions 1 (medals) and 2 (Untracked's Happiness treatment), §3: the source data found by round T5F3
  (§7.2, §7.3), **built by round T5F4** (§8).
- **Pipedream: the autopilot's line** leaves its path at the basin's rim (§6.3). The autopilot only; not fixed.
- The pickups' boxes have the same square 150-cm margin as the forces (§6.3); Tricky tests a sphere there too.
  **Done by round R2G** (TRICKY.md 25.3): Tricky's sphere against the gem's box. That round also found that no gem
  had been taken since round R2A2A: the gems' spin node cleared the drawn bit the test asked for.
- The pre-event screen (`cOVState_FREESTYLE_PREEVENT`, before the run and after a Restart) still shows SSX 3's text
  "Place in the top three to earn a medal" and a "Current standings" list of three simulated riders (Allegra 0, Elise
  -1, Griff -1, "Up next" the rider): its rows are filled before `freestyle_rules` makes the event solo. **Done by
  round T5F4** (§8.3: the goal, the clock, no standings).
- The results' replay re-runs the checkpoints with the time limit that grew in the run (the replay frame does not
  restore `uiTimeLimit` on a replay's start: retail slopestyle behaves the same) and calls `track_finish` again (the
  free ride's open item: the records file gets the replay's rows). **Done by round T5F5** (§11.3: the frame's limit
  comes back with it; the replay writes no record).
- The results title reads SSX 3's "Slopestyle". **Done by round R2H** (§9): "<track> - SHOWOFF".

## 6. Round T5F2 (2026-12-06): Restart / Quit, the sync window, the stalls

Fork 5965386a (rebased: 10006fd7) + the T5F2 patch (pc/tracks/race.cpp: the autopilot only). Linux lockstep -O2, `SSX3_CLOCK` fixed, T5F's worlds
(importer 15 / compiler 15, unchanged), the autopilot. The driver re-runs from boot per phase and presses 300-900
pad frames after each logged step (a scratch tool).

### 6.1 Restart and Quit from the results [verified]

Both are the game's own options with a confirmation whose focus starts on **No** ("Restart / Are you sure?",
"Quit Game": Up, then Cross for Yes). After a Restart the pre-event screen comes back and waits for Continue (Cross),
as before the first run; T5F's scripted presses chose No, so they never left the results.

| Course | First results (pad frame) | Restart: second run's results | Quit: Track Packs (the track's modes, Freestyle focused) | Next course's Freestyle |
|---|---|---|---|---|
| Garibaldi | 18,600 | 34,800 | 36,031 | Snowdream picked; **stuck on My Rules** (below) |
| Snowdream | 15,600 | 28,200 | 29,431 | Megaplex picked; **stuck on My Rules** |
| Megaplex | 27,600 | 43,800 | 45,031 | Untracked picked, its run starts (`solo, heat 3`) |
| Untracked | 21,000 | 36,000 | 37,231 | not run (Pipedream) |
| Pipedream | 15,600 | 21,600 | 22,831 | not run (Garibaldi) |

A Restart re-runs `freestyle_rules`: the clock starts at the course's again (Garibaldi 120 s, the others 90 s) and
each gate adds its bonus once per pass of the new run (Garibaldi +75 / +75 / +45 s at race ticks 4,026 / 8,411 /
12,480, then the finish, 2,277 points). Frames: play/review/t5f2/.

**Open (found here): a second Freestyle after Quit stops at My Rules.** Back in Track Packs, a Freestyle on Snowdream
(after Garibaldi's Quit) or on Megaplex (after Snowdream's) reaches My Rules, and its Continue (Cross, twice, 300 and
600 frames after the screen was up) does nothing: no load, the screen stays (2 million frames). Megaplex's Quit ->
Untracked's Freestyle started its run. FR1's free ride after a Quit skips My Rules (`cPCStateTrackPacks::start`), so
this path was new. Not investigated (pc/fe/trackpacks.cpp, `PcPacksEnded` / `PcPacksStart`, My Rules' accept).

### 6.2 The sync window on Snowdream's freestyle world: the autopilot, not the world [verified]

`SSX3_SYNCTEST_DIFF` put the first difference at frame 8,122, **depth 0**: the first re-simulated frame of every
rollback whose window holds it, so the frame's update read something the rollback does not restore. Nothing of the
`_S` world's own lies there: no instance within 60 m of the rider and no bit-31 patch within 15 m (every patch near
it is modes 7, i.e. in all three worlds). The reader is the test switch itself: the autopilot (`SSX3_TRACK_AUTOPILOT`,
pc/tracks/race.cpp `Autopilot`, in hook `tick_input`, re-simulated ticks too) asks the server's input bot
(pc/net/netglue.cpp `PcNetGlueBot`), whose counters are host memory by design (the server never rolls back): "a
jump after two seconds slow on the ground" counted again in each re-simulation, so the Cross fell in another tick.
The rider is slow on the ground at AI tick 8,124: the bot's jump rule.

The fix (race.cpp): the autopilot keeps its pad per AI tick in a ring (256 ticks, deeper than any rollback: checked
each tick, as hits.cpp's); a re-simulated tick replays its first run's pad, as a recorded human pad is replayed. A
human's pad never went through the bot, so play is not affected; the passive-human sync tests of COMPILER.md 11
never ran the bot.

| Check | Result |
|---|---|
| Snowdream Freestyle, K=8, `WRONG=2`, the fix (on 10006fd7) | **0 failures** to the finish (finish asked at AI tick 11,526); the run equals the plain run at every 600th race tick (19 of 19) |
| The same at HEAD (5965386a) | 20 failures at AI ticks 8,124-8,131 (T5F's window, reproduced) |

### 6.3 The autopilot's stalls

**Megaplex, lap 2: the port's force test; fixed in round R2E (TRICKY.md 23).** The rider hung in the
air beside the green twin air shaft, outside
its walls, at (-21,346, 24,070), x and y fixed and z bobbing between -12,058 and -10,825, until the clock ran out
(the frame: the rider next to the shaft's outer wall). The box is `Mdl_twinAirShaft_BOOST_0` (instance 1212), a
ZBoost (target height -12,000, 20 m/s up, flat). Tricky's ZBoost (SLUS_203.26 0x141cd8, its vtable at 0x36d128):
the node's collision list marks a rider caught (a per-rider byte) when the rider's sphere touches the object; a caught
rider below the target height has its horizontal velocity zeroed and the boost applied; the byte clears once z
reaches the target. The rider sat 607 / 586 cm from the box's centre: inside the port's box, which the importer grows
by 150 cm as a **square** (`FORCE_MARGIN`), but 1.94 m from the object's own box (half 460 cm), out of a 1.5 m
sphere's reach. The axis-aligned box's corners stand out of the rotated shaft (`BOOST_4`, the outward push above,
is turned 40 degrees), so a rider caught there rose straight up beside the shaft and never met the push: a human
landing on that corner would hang there the same way.

A tried fix (not in the patch): `InsideForce`, a force box counting a rider within the reach (150 cm, the
importer's margin) of the object's box, its edges and corners rounded as Tricky's sphere test has them. Megaplex
Freestyle then rode all four passes (lap marker 4 -> 3 -> 2 -> 1 -> 0, LapBoost lifting three times, +150 s at race
ticks 2,935 / 8,635 / 14,041) to the finish (AI tick 18,025, 4,180 points; the clock had ended it at race tick
23,401). But a Megaplex Race left HEAD's line at race tick 4,380 (the first tube) and its riders looped in the tube
(1,206 LapBoost lifts against HEAD's 15; with LapBoost and TubeEndBoost kept square, still 432 by race tick 8,000):
the tube's other boxes are tuned on the square test too.

**Round R2E's fix: Tricky's own test.** Tricky's sphere reaches a box through its faces only, so a rider beyond an edge
or a corner is never caught: the stalled rider's corner is out of `BOOST_0`'s reach, whatever the radius (TRICKY.md
23.3, 23.5). The port now pairs the rider's body box with the object's world box, then tests the rider's sphere
(100 x the character's scale, centred on the rider's sphere tree) against the object's own box or mesh, with no margin
and no column; LapBoost takes the box overlap alone. ZBoost holds its catch until the target height, in the rollback
ring, and a caught rider in a wipeout is put back in the air first, as Tricky's 0x11cae8 call does (without it SSX 3's
wipeout ignored the lift). A scratch fixture (a warp of rider 0) checked the corner: dropped at the stalled spot, the
rider is not caught there, falls, wipes out against the shaft, drifts into `BOOST_0`'s face reach, is taken out of the
wipeout, rises to -12,000, is let go and `BOOST_4` pushes it out (2,850 cm/s); dropped inside the box it rises and is
pushed out the same way. Megaplex Freestyle rides the four passes (lap marker 4 -> 0, three lifts, through at 0) to
the results (13,380 points, the autopilot). The tube is unchanged: one LapBoost lift per rider and pass in the race.

**Pipedream: the autopilot's line, not the track.** Pipedream has no force, boost or reset volume. The SOP's AI
paths equal the AIP's there; the Freestyle autopilot took path 1 (the west branch through the pipe: down to the
floor at z -115 m, out to the north rim at -97 m), rode east along the rim and, at the path's sharp turn north at
(-38, 598 m), slid south back down into the 80 m wide, 18 m deep basin, where it rode wall to wall at 10-17 m/s
without the speed to climb out (about 18 m/s needed). The free ride's autopilot (another path) passes the same rim
point northward at 18 m/s, and the Restart's second run (another path choice) reached both gates and the finish in
under 5,000 race ticks. A human steers that turn; SSX 3's reset (Select) is there for a rider who drops into the basin.

## 7. Round T5F3 (2026-12-06): the My Rules blocker fixed; the medal and Happiness data found

Fork 810a8412 + the T5F3 patch (pc/fe/trackpacks.cpp only). Linux lockstep -O2, `SSX3_CLOCK` fixed, the autopilot,
the five worlds imported and compiled by HEAD's tools (importer / compiler 16). Items 2-4 of the round (the Happiness
treatment, medals, the pre-event text) are **not implemented**: their source data is found and recorded here (§7.2,
§7.3), with the design (§7.4), for the next round.

### 7.1 A second Freestyle after Quit stopped at My Rules: player 1's controller mask [verified]

**Cause.** A state reads its pads only through its controller mask (`cUIState::onUpdate`: a pad's key counts when
`getKeyReady()`, or when it is pressed and its bit is in `mCtrlBits`), and each retail front-end state copies player
1's mask, `cFECustom::mCtrlMask[0]` (+0x8), into `mCtrlBits` when it is built. The front end is built anew after
every game module, its mask 0, until the title's Press Start sets it (`cFEState::setControllerMask`). After a
Freestyle's Quit,
`track_packs_return` opens the browser in place of the title, so nothing set the mask: the browser (the PC's option-page
base, mask 15) took the pads, but My Rules (`cFEStateRuleSelect`) was built with mask 0 and took none: Continue, Up and
Down did nothing. A logged build showed it: after Garibaldi's Quit, My Rules' pad presses arrived with mask 0 and no
widget event (the first visit, from boot: mask 1, `kONNEXT`, `getNextState` 20, the load). A free ride after a Quit
never met it: it skips My Rules (FR1). T5F2's Megaplex -> Untracked start (§6.1) is not explained by this (a key the
input object held "ready" at that moment would pass the mask); not chased further.

**Fix** (pc/fe/trackpacks.cpp, `PcHook_track_packs_return`): before pushing the browser, player 1's mask is set from
the back end's player 1 controller (`cBENewPlayerInterface_getPlayerCtrlID(player interface, 0)`, the bit `1 << id`), as
the lodge, retail's other start state after a game module, does in its constructor (`cFEStateLodge::cFEStateLodge`).
The log line names the controller.

**Checks** (the chain: 31cdd8cc + the fix, worlds by importer / compiler 16; the patch applies unchanged on
3e258d2f, 76a3eb0b and 810a8412):

| Check | Result |
|---|---|
| Before the fix (HEAD, no Restart needed) | Garibaldi results -> Quit -> Track Packs -> Snowdream's Freestyle: stuck on My Rules (pad frame 467,700 when stopped) |
| The chain, one process from boot: G S M U P G M P S U G, each Freestyle -> results -> Restart (Yes, the pre-event Continue) -> results -> Quit (Yes) -> Track Packs -> the next course's Freestyle (step 1, the track, Freestyle, My Rules' Continue, the pre-event Continue) | **all 10 course pairs, 0 stuck screens**: 34 events to pad frame 346,200, 22 results; Track Packs after each Quit at pad frames 36,031 / 63,031 / 99,631 / 133,231 / 147,631 / 181,831 / 233,431 / 247,831 / 273,631 / 309,631 / 343,831; the log names controller 0 each time |
| Free Ride after a Freestyle's Quit | the chain's end: Garibaldi's Free Ride (`_F`) picked from the browser, its run to race tick 1,800 |
| Race after a Freestyle's Quit (810a8412 + the patch, the worlds by HEAD's tools: compiler 17) | Snowdream's Freestyle -> results -> Quit -> Track Packs (pad frame 16,831) -> Race on Snowdream: My Rules' race page takes Continue, the race runs (race tick 1,800 at pad frame 19,800) |
| The same base: Garibaldi -> Snowdream -> Megaplex Freestyles, each after the last's Quit (no Restart) | each next Freestyle starts and finishes: Track Packs at pad frames 19,831 / 34,231 / 51,631, results at 18,600 / 33,000 / 50,400 |
| Static checks (3e258d2f + the patch, -O2, Linux and win32) | trap 0; override_check 26 overrides, 70 hooks, 0 findings; cc_check 0 fatal; determinism audit 0 findings (Linux, win32); odr: one entry outside the -O2 baseline, `cExpandMenuItem::~cExpandMenuItem` (src/main/debugmenu, src/util/menu: not this patch's units) |
| classic / elf_check / tick logs / sync test | classic_check -O2 (810a8412 + the patch): identical, 3,000 race ticks; -O0 not run; elf_check, Race / Free Ride tick logs and the sync test not run: the change is one front-end hook that runs only when the title is replaced after a Track Packs Quit (no src, no game-tick code) |

### 7.2 Medals: Tricky's Showoff thresholds exist [verified: SLUS_203.26, the user's disc]

Tricky gives a Showoff medal by points. The medal routine 0x16BAA8 (score, course) -> 0 gold, 1 silver, 2 bronze, 3
none: for course 6 (Pipedream) constants in the code, score > 799,999 gold, > 499,999 silver, > 249,999 bronze; for
the others the row of the table at **0x335370** (8 rows of 4 words: course id, gold, silver, bronze; 0x16BA60 finds the
row by id, and a course not in it gets the last row, Alaska's), the first column the score reaches (score >= value).
Its caller 0x114024 runs it when the mode (+800) is 3 or 5 (Showoff), with the rider's score (+22800) and the course
(+11000). The table beside it at 0x3352F0 (the same 8 courses, 1 / 2 / 3) is Race's medal by place.

| Course (id) | Gold | Silver | Bronze |
|---|---|---|---|
| Garibaldi (0) | 55,000 | 40,000 | 25,000 |
| Snowdream (1) | 95,000 | 65,000 | 35,000 |
| Elysium (2) | 225,000 | 150,000 | 75,000 |
| Mesablanca (3) | 225,000 | 150,000 | 75,000 |
| Merqury City (4) | 275,000 | 175,000 | 125,000 |
| Aloha Ice Jam (5) | 175,000 | 115,000 | 75,000 |
| Pipedream (6, code) | 800,000 | 500,000 | 250,000 |
| Tokyo Megaplex (8) | 350,000 | 225,000 | 100,000 |
| Alaska (11) | 500,000 | 300,000 | 150,000 |

Untracked (7) and the Trick Tutorial (10) have no row (they would get Alaska's); Untracked gets SSX 3's jam rule
instead (§3.2, §7.3). These are Tricky's points: the port scores with SSX 3's trick points (the autopilot's runs:
2,260 on Garibaldi, 3,470 on Pipedream), so a human's scores, not the autopilot's, will tell whether they suit; the
user's decision (§3.1) takes them as they are. Data path (next round): `worldconf` reads the table and Pipedream's
constants from the ELF (sha256 checked, as the clock), the IR's `race_freestyle` rules carry them, and the behaviour
header carries three words: importer / compiler 18, IR 1.13, behaviour member version 7 (the numbers main reserved).

### 7.3 Happiness's freestyle event: SSX 3's backcountry jam [verified: the decomp and its data]

Peak 1's Freestyle list (`kPeakFreestyleLocations[0]`, 0x6C-byte entries) holds "Happiness Jam" as location 14
(`kLOCATION_ABC1`), game mode 6 (`kGAMEMODE_PNTSCHALLENGE`), game event 5 (`kGAMEEVENT_RIVALPOINTS`); the map's
accept sets exactly these. Its rules:

- `cGameModeMan::initGameMode`: event 5 -> `kHANDLER_RIVALPOINT`. `cGMRivalPointHandler::init`: one heat, the last
  (`bIsLastHeat`), **one computer rider** (`iNumberAI` 1, `iSimAI` 0) playing `cBENewRaceInterface::getRival()` (by the
  location's peak: Mac on peak 1, Griff when the player is Mac), no point target, **timed**: `uiTimeLimit` =
  `getTimeLimit(1)` x 60, `bIsTimedEvent` 1. `cBELibrary_simDB`'s rows for 14, 15 and 16 (the three backcountry
  locations): no simulated scores, **300 s**. So Happiness Jam has a 5-minute limit, not none (the brief's "no
  clock"); location 22 has no simDB row and would fall back to `mNextLocation`'s, so the port must take row 14's.
- No checkpoints: only `cGMBigAirHandler` (slopestyle) and the time / points challenges' handlers read them.
- `cGMRivalPointHandler::raceFinish`: each finisher's score (0 for did-not-finish); when the race is over, unfinished
  riders get `cRider_estimateFinishScore`, `sortScores(2)`; the player first and finished ends the event.
- Medal: `cBEScoreInterface::processRiderRanking`: events 4 and 5 give **gold for first, none otherwise** (platinum when
  the score reaches `getPlatinumGoal`, on the career path only); the results (`cOVState_FINAL_STANDINGS`) show it for
  game modes 5 / 6 by the player's rank alone. On location 22 `track_save` returns before any medal is recorded, so
  the port must record its own.

### 7.4 Design for the next round (items 2-4)

- **Untracked (2):** Track Packs' Freestyle on a course whose Showoff clock is 0 (Untracked; the tutorial is not
  imported) picks Happiness Jam's game mode and event (6 / 5) in `PcPacksStart`, after `PcTracksRaceLoad` (it reads the
  clock); a hook at the end of `cGMRivalPointHandler::init` sets the time limit from simDB row 14 (300 s). The rival,
  the 1v1 finish, the results' gold-or-nothing and My Rules' rival-points page are retail's. To check: the rival
  rider on the `_S` world's SOP lanes, the jam's pre-event overlay on location 22, the sync test with the rider.
- **Medals (3):** `freestyle_results_medal` shows the medal by score (§7.2) for a solo course; the best medal and score
  per track in their own file, `<save folder>/pc/freestyle.txt` (atomic, as pc/tracks.txt); the jam's from its rank.
- **Pre-event (4):** a hook at the end of `cOVState_FREESTYLE_PREEVENT::onCreateScreen`: a solo course hides the
  standings rows (`rider1`-`rider3`, their runs) and states the goal (the three thresholds) and the clock; the jam
  uses retail's own pre-event screen for its event.

## 8. Round T5F4 (2026-12-06): Untracked as Happiness Jam, medals by Tricky's thresholds, the pre-event screen

Fork f4bcd813 + the T5F4 patch (applies on fe2b73bf); importer 18, compiler 18, IR 1.13 (IR.md §24), behaviour member
version 7 (COMPILER.md §21). The §7.4 design, built. Linux lockstep -O2 (`SSX3_CLOCK` fixed), the autopilot, the five
worlds imported and compiled by the patch's tools. Frames: play/review/t5f4/.

### 8.1 Untracked: SSX 3's Happiness Jam (the user's decision 2)

`PcPacksStart` (pc/tracks/packs.cpp) now loads the world's behaviour member first (`PcTracksRaceLoad`: it reads the
clock) and then sets the race up: a Freestyle on a course with no Showoff clock (Untracked; the tutorial is not
imported) gets Happiness Jam's game mode and event, 6 / 5 (`kGAMEMODE_PNTSCHALLENGE` / `kGAMEEVENT_RIVALPOINTS`), on
the `_S` world. Everything else is retail's: `cGMRivalPointHandler` (one heat, one computer rider, no checkpoints, the
score decides), the rival (`getRival` by location 22's peak, the track row's 0: Mac, Griff when the player rides
Mac), My Rules' rival-points page, the pre-event screen ("Rival Challenge / Untracked - Jam: Face off against Mac in
a Rival Challenge! Get to the bottom of Backcountry with more points than your rival."), the HUD (place of 2, the
opponent's lead, the clock counting down from 5:00), the results (gold for a win, "Congratulations! You have won this
challenge."; nothing for a loss). Hook `freestyle_jam` (the end of `cGMRivalPointHandler::init`, each start and
restart) sets the time limit from simDB's row for location 14 (`kLOCATION_ABC1`, round 1: 300 s); location 22 has no
row, so `getTimeLimit` fell back to another location's. `PcFreestyleJam` names the case (game mode 6, event 5, off
the career's path, a Track Packs Freestyle pick); none of the solo hooks act there.

### 8.2 Medals by Tricky's Showoff thresholds (the user's decision 1)

Data: `worldconf.showoff_medals` reads SLUS_203.26's table at 0x335370 (8 rows: course, gold, silver, bronze; the
sha256 checked) and Pipedream's three constants from the medal routine's code (0x16bac4-0x16baf8: `lui` / `ori` pairs,
score > 799,999 / 499,999 / 249,999; their opcodes and the routine's `li v0, 6` course test checked), the importer
writes them as `race_freestyle`'s `rules.medals` ([gold, silver, bronze], the least score of each), the compiler as
three words of the behaviour member's header (version 7: the `_S` world; 0 0 0 elsewhere), pc/tracks/race.cpp reads
them (`PcTracksShowoffMedals`). Untracked and the tutorial have no row (Tricky's lookup would fall back to Alaska's
row); Untracked runs the jam. The thresholds are §7.2's table.

Hook `freestyle_results_medal` (results): a solo course's medal is the first of gold, silver and bronze whose value
the run's points reach (Tricky's rule, 0x16baa8): the medal's icon and SSX 3's own text ("Congratulations! You've
received a Gold medal.", kT_OVRCongratulationsGold / Silver / Bronze); below bronze, no icon and no help text. The
jam keeps retail's medal (gold for first). Both keep the track's bests in `<save folder>/pc/freestyle.txt`, written
whole and atomically (SaveFsWriteAtomic, as pc/tracks.txt) when a result beats them:

    # SSX 3 PC: Freestyle bests on imported tracks (pc/tracks/freestyle.cpp)
    version 1
    best dev.TRK_GARI showoff gold 55000
    best dev.TRK_UNTRACK jam gold 101260

One line per track and rule ("showoff": the medal by points; "jam": by place): the best medal and, apart from it, the
best score. The slug is "dev.<engine>" until packages bring theirs (as pc/tracks.txt's).

**The scale.** Tricky's thresholds are Tricky's points; the port scores with SSX 3's trick points. The autopilot
rides without tricks: 2,260 points on Garibaldi (bronze 25,000), 3,470 on Pipedream (bronze 250,000), 1,260 on
Untracked. SSX 3's own computer rider in the jam (Mac, retail's AI, tricks included) scored 23,210 and 30,406 on
Untracked in two runs (about 3:40 of riding). SSX 3's slopestyle fields are simDB rows x 100 (getSimThreshold):
Snow Jam's winning score 250,000-300,000 and fifth 20,000-25,000, the third slopestyle course's winner 650,000-750,000.
So a trick-heavy human run at SSX 3's scale reaches Tricky's lower thresholds (Garibaldi, Snowdream) and the upper ones
(Pipedream 800,000, Alaska 500,000) only at SSX 3's top competitive level. No scripted trick run was made (the
autopilot holds the pad and does no tricks): the play-test judges it (PLAYTEST_USER_1 T5F4).

### 8.3 The pre-event screen of a solo course

Hook `freestyle_preevent` (the end of `cOVState_FREESTYLE_PREEVENT::onCreateScreen`, before the run and after a
Restart): the goal line (objText1) reads "Medals: gold 55,000, silver 40,000, bronze 25,000 points.", the second
(objText2) "Time limit 2:00. Each checkpoint adds time." (the checkpoint clause only when the world has checkpoints:
cPathSys' list), the record score is the track's best from pc/freestyle.txt; the standings are hidden: their title,
the rank / riders / score heads and the three rows. The screen's object names were found from its object hashes (a
scratch listing of "41freestyle_pre"'s 48 objects; GetHashValue32 is a shifted-xor hash of the name):
"currentStandings", "rank", "riders", "heat1", "rank_1".."rank_3", and the code's "rider%d", "run_1_%d", "run_2_%d",
"total_%d". "Up next <rider> - - -" and the title ("<track> - Slopestyle", "Single Event") stay. The jam has retail's
rival pre-event screen (§8.1).

### 8.4 Checks

| Check | Result |
|---|---|
| Untracked's jam (autopilot) | `[packs]` game mode 6, event 5, game path 1, world `_S`; `freestyle_jam`: characters 4 (Zoe) vs 3 (Mac), 1 computer, 300 s; the rival rides from its SOP lane down the course (rider 1's logged positions follow the player's route to the end; one reset, race tick 4,200); the player finishes first and the event ends (AI tick 13,273, retail: the player's finish ends it); results: place 2, 1,260 against 23,210: a loss, no medal |
| The jam: a win (the scratch build's points switch: +100,000 at race tick 600) | place 1, 101,260 against 23,210: gold icon, "You have won this challenge", bests `jam gold 101260` |
| The jam: a passive human | the rider drifts to the finish with 0 points; Mac 30,406: a loss. The 300 s limit: the HUD counts down from 5:00 (4:32 at 28 s); no run reached it (the course is ridden in about 3:40), so the time-out itself was not exercised on the jam (retail's `updateFinishTest`) |
| Medals on Garibaldi (the points switch: the autopilot's 2,260 + N) | 55,000 gold; 54,999 silver; 40,000 silver; 39,999 bronze; 25,000 bronze; 24,999 none (no icon, no text); 2,260 none |
| Bests across a restart | a fresh boot with the saved freestyle.txt: "2 track best(s)", the pre-event's record score 55,000 (frame 1) |
| Sync test K=8, WRONG=2, Untracked's jam (autopilot, the rival in play) | 0 failures in every 600-frame block to the finish; the run equals the plain run at every 600th race tick (31 of 31); the same results |
| Race / Free Ride tick logs (HEAD's build and worlds vs the patch's) | identical: Garibaldi Race (autopilot) to race tick 13,200, Megaplex Free Ride 13,200; passive Races (the AI-only gate) on Garibaldi 12,600 and Megaplex 12,000 |
| Windows -O2 = Linux | Garibaldi Freestyle (autopilot): identical at every logged tick (26 of 26), the same results (2,260, none) |
| classic_check | -O2 and -O0 identical, 3,000 race ticks |
| elf_check (the src patch applied in a scratch copy) | asm-only build checksum OK; the hybrid build byte-identical to retail |
| trap / odr / override / cc | trap 0 (-O2, -O0); odr: -O2 5 within the baseline of 9, -O0 4 within 4; override_check 26 overrides, 82 hooks, 0 findings (on fe2b73bf + the patch); cc_check (win32) 0 fatal |
| pun_check / determinism audit | pun_check: the same 430 sites as HEAD, none in the patch's files; determinism audit 0 findings (Linux, win32) |

Frames (play/review/t5f4/): 1 the solo pre-event (Garibaldi, the best 55,000); 2-5 the results at 55,000 / 54,999 /
25,000 / 24,999 (gold, silver, bronze, none); 6-8 the jam's My Rules, pre-event and HUD; 9 the jam won; 10 the jam
lost. Frames 2-5 and 9 come from the scratch build with the points switch (never delivered); 6-8 from a build of item
1 alone.

### 8.5 Open

- The results title still reads "Slopestyle" on a solo course (§5; **done by round R2H**, §9); the jam's pre-event
  names "Backcountry" (retail's text for every backcountry jam).
- The jam's time-out (300 s) was not reached in a run (§8.4).
- The scale of Tricky's thresholds against SSX 3's scoring (§8.2): the play-test.

## 9. Round R2H (2026-12-06): the solo results title

- SSX 3's results overlay (`cOVState_FINAL_STANDINGS`, src/fe/fepopupmisc.cpp) writes `track_event` as "<location> -
  <event>", the event kT_cmnSlopeCaps ("SLOPESTYLE") for a Freestyle. Tricky calls the mode Showoff (its text bank,
  DATA/LANG/AMERICAN.LOC: "SHOWOFF", "Showoff Results").
- `freestyle_results_medal` (pc/tracks/freestyle.cpp) runs after the line is set; on a solo course it now writes
  "<track> - SHOWOFF". The jam keeps retail's screen ("Backcountry" on its pre-event, §8.5).

## 10. The label fix (2026-12-06): Slopestyle

- The user's decision §3.4. The solo results title is back to SSX 3's word: "<track> - SLOPESTYLE" (R2H's
  "SHOWOFF", §9, retired); the track packs' mode row and the hub's Quick Match tab read "Slopestyle"; logs and the
  bests file's header follow. No identifier, format, save or protocol change.

## 11. Round T5F5 (2026-12-06): the crash on Quit, DNF on time-out, the replay's clock

The user's Slopestyle run on Pipedream (PLAYTEST_USER_1 K). Fork f389ba47 + the T5F5 patch; worlds by HEAD's tools
(importer / compiler 29, unchanged). Linux lockstep -O2 and the Windows build (hidden, lockstep), `SSX3_CLOCK` fixed,
the autopilot, every run started from the Track Packs menu (PcPacksStart: `[packs] picked ...`).

### 11.1 The crash on Quit [verified: the user's dumps, a Windows reproduction]

- **The trace** (llvm-symbolizer on the user's build, play/ssx3_host-2d587247-O2-658e45.exe; both dumps, Megaplex
  07:34 and Pipedream 07:50, the same): cDynamicMemMan::dlfree <- cMemMan::internalFree <- cMemMan::free <- MEM_free
  <- cBankInstance::Unload <- cBankManager::BANK_UnLoad <- cSSXAudio::InGamePurge <- cGame::purge <-
  cAppMan::mainLoop. esi was the game arena's base.
- **The cause.** pc/tracks/sounds.cpp attaches Tricky's course bank (slot 8) and crowd bank (slot 9) from host memory
  (malloc) with BANK_Attach, which does not set the slot's `mAllocLocation`; a slot that AllocMem never gave memory
  holds 0, `keSoundMemLocation_Dynamic`. On Quit, cGame::purge runs InGamePurge, whose BANK_UnLoad of slots 0-16
  calls cBankInstance::Unload, and Unload frees a used Dynamic slot's image with MEM_free: the game heap's dlfree on
  a host pointer. The banks were detached only at fe_start (PcTracksLeave), after the purge. Retail's track banks in
  those slots are stream data, detached (cSSXAudio::UnAttachAudioBank) when their world section goes, before.
  It needs a sound to have attached the bank: the user's first Pipedream run played none (no attach) and quit
  cleanly; the second attached slot 8 at AI tick ~10,000 and crashed on Quit. Megaplex attaches 8, 9 and 27 at once.
- **The fix:** hook `game_purge` (cGame::purge, before cSSXAudio::InGameDeInit / InGamePurge) ->
  PcTracksSoundsPurge: the course voices stopped, the three banks detached; the loaded members stay.
- **The checks.** A diagnostic build logged the slots at the hook: slot 8 and 9 used, `mAllocLocation` 0, the data
  ours, on both hosts. Windows with the detach skipped (a diagnostic switch): Megaplex Slopestyle -> results -> Quit
  crashed in dlfree (0xC0000005 reading next to the course bank's address), the play-test crash. With the fix: "3
  bank(s) detached", back to Track Packs, on Linux and Windows. Linux did not crash without the fix (glibc's heap
  header read as a dlmalloc chunk: a silent corruption, not a fault).
- The replay's repeated checkpoints of the play-test log are 11.3; they were not the crash.

### 11.2 DNF when the clock runs out (the user's decision, SSX 3's rule) [verified: the decomp]

- SSX 3: cRider::updateFinishTest marks a human whose clock ran out did-not-finish, runs its finish event and the
  arcade result speech; cGMBigAirHandler::raceFinish gives a did-not-finish heat score 0 and sets
  cGameModeMan::bDidNotFinish; cOVState_FINAL_STANDINGS writes DNF in its score column; in a single event the 0 ranks
  below the five simulated scores: no medal, the help text kT_OVRHELPSorryLose. The retail stats are skipped for
  location 17 and up anyway.
- The port: hook freestyle_timeout (T5F: the time-out as a finish) is gone, so SSX 3's rule runs. The solo results
  (freestyle_results_medal): a did-not-finish shows no medal icon, SSX 3's help text for a rider outside the medals,
  and keeps no best (pc/freestyle.txt). pc/tracks/results.cpp: a did-not-finish writes no record (pc/tracks.txt);
  this also covers a race given up (cRider::quitEvent) and a standalone free ride's DNF.
- PcFreestyleTick logs "the clock ran out at race tick N (limit L s): did not finish".

### 11.3 The results' replay keeps the run's clock [verified: the runs]

- cReplay::restoreFrame does not restore cGameModeMan::uiTimeLimit, which the checkpoints raise: the replay added
  every gate's bonus again (the play-test log: 270 -> 360 -> 450 s) and a run the clock ended ran on in its replay.
- The port keeps each replay frame's limit (hooks replay_frame_save / replay_frame_restore, through pc/net/race.cpp
  to PcFreestyleFrameSave / Restore; a standalone Slopestyle only, keyed by the frame as pc/net keeps its streams).
- results.cpp: the results' replay finishing again writes no record (retail's raceFinish keeps no stats while the
  replay plays, cReplay::State 1-9). The free ride's open item (FREERIDE.md, the replay's rows) is closed by it.

### 11.4 Checks (fork f389ba47 + the patch; Linux -O2 / -O0, Windows -O2)

| Check | Result |
|---|---|
| Megaplex Slopestyle -> results -> Quit (Linux, Windows) | banks 8, 9, 27 attached; "3 bank(s) detached"; back to Track Packs, no crash on either host |
| The same on Windows with the detach skipped (a diagnostic switch, not in the patch) | the play-test crash: 0xC0000005 in dlfree, from BANK_UnLoad in InGamePurge |
| Pipedream Slopestyle, the autopilot (it stays in the basin: §6.3) | +90 s at race tick 1,682; the clock runs out at race tick 10,801: did not finish, "no record", the results DNF, no medal, no best; Quit -> Track Packs |
| The DNF run's results replay | the checkpoint at race tick 1,682 again: +90 s, limit 180 s (the run's), the replay's finish writes nothing; the replay loops the same way |
| Restart after the DNF | the pre-event again (best 0, none: the DNF kept nothing), the clock back at 90 s, +90 s at race tick 1,844: limit 180 s (not the old run's) |
| Sync test (`SSX3_SYNCTEST=8`, `WRONG=2`), Pipedream Slopestyle to its DNF results | 0 failures (600 rollbacks per log window) |
| The dev selector and Track Packs | both call PcTracksRaceLoad (behaviours, sounds, crowds, particles, screens) and PcTracksSkyLoad at f389ba47: the same members; every run here started from Track Packs |
| The worlds | the patch leaves tools/ alone (no importer / compiler / IR / behaviour version); the runs mount the worlds f389ba47's tools built |
| classic_check -O2 / -O0 | identical, 3,000 race ticks |
| elf_check (the src patch applied) | asm-only build checksum OK; the hybrid build byte-identical to retail |
| trap / odr / override / cc | 0 traps (-O2, -O0, win32); odr 0 outside the baselines; override_check 26 overrides, 92 hooks, 0 findings; cc 0 fatal |
| pun_check / determinism / layout | pun: the same counts as HEAD; determinism audit OK (Linux, win32); layout: pc/ static 1,325 KB, the new table 2 KB |

### 11.5 Not in the first patch: the snowflakes, handplants, the glass and poles (findings)

- **The snowflakes' size.** Tricky's gem rule (0x11e660) takes the multiplier in motion state 1 or 3 (rider +1060): the
  air and a rail (state 3's update is the rail step 0x10b0d0; the rail's end sets motion 1 with control 16, the
  take-off), as SSX 3's flagEventTrickMultiplier: unchanged. (Motion 2 is the ground: its update 0x10a0d8 calls the
  ground's push 0x109950; TRICKY.md 23.4's [I] reading of motion 2 as the air does not hold.) The size: every gem model
  has two objects, object 1 spinning about z (rz 0 -> 359.6 degrees in 2 s, a cycle; Pipedream's models 175 / 177). The
  port tests the rest pose's box (Pipedream's x2 gem: half 80 x 610 x 545 cm, thin in x) while the snowflake turns, and
  Pipedream's line runs along y, in the box's thin plane: the catch is a 3.3 m strip under a 12 m wide spinning
  snowflake. Tricky's per-object test (0x25bf48) moves the rider into each collision node's frame from the instance's
  part matrices (0x1998d0: part k's matrix, which the animation update 0x199440 rewrites each frame), so its box turns
  with the snowflake. Open before porting: whether Tricky's broad-phase world box (object +204 / +216) follows the spin
  (the PBD's instance box is the rest pose's); the port would then test the spinning object's box at the node's time.
- **Handplants:** built by round T5F5b (11.6).
- **The glass, the cut-outs and the poles:** findings in 11.7.

### 11.6 Handplants on Tricky's rails (round T5F5b) [verified: SSX 3's data, the compiled worlds; not yet ridden]

- **SSX 3's condition:** cRider::checkHandplantCollisions (src/seg/seg_1218.cpp), run while handplant (Circle, not jump:
  12.7) is held in the air (the control word's bit 13, cSpinControl_update), probes 300 cm ahead with
  cOverlapList::splineIntersect, mask 2: a static spline segment counts when its spline's m_iFlags has bit 1 (bit 0,
  mask 1, is the grind rail). The hit must be steep (|normal z| <= 0.9), within 300 cm and ahead. The world carries the
  bit as the rail's `handplant` (IR.md; objmap.py packs grind | handplant << 1 next to the surface).
- **SSX 3's own rails** (the bam importer on the user's disc, sections ARA1, ASS1, DRA4, ERA5; grind rails by
  surface): metal 419 of 419 take handplants, ice 16 of 16, rock 1 of 1, wood 155 of 183, snow_packed 0 of 2.
- **Tricky has no handplant flag** (its rail words are the grind and the surface), and the importer wrote `false`.
- **The rule (importer 30):** a grind rail takes handplants when its SSX 3 surface is one whose own grind rails carry
  the bit: metal, wood, ice (`HANDPLANT_SURFACES`, world_objects.py). Tricky's rail surfaces 13 / 12 / 5 map to
  metal / wood / ice, so every grind rail of the 11 worlds qualifies except Mesablanca's two snow_packed ones (surface
  1). Pipedream's 108 rails, the candy canes among them, are metal. No per-spot list.
- **Checks:** the 11 worlds import, compile and validate. Rails with handplants: Pipedream 108, Garibaldi 169,
  Snowdream 290, Megaplex 102, Untracked 77, Alaska 84, Aloha 133, Elysium 289, Merqury 166, Mesablanca 98 (2 without),
  Trick 9. The compiled TRK_PIPE_S.BIG differs from importer 28's in 108 words, each rail's flags 1 -> 3. Pipedream
  Slopestyle on the new worlds: the run to its DNF, the sync test (K=8, WRONG=2: 0 failures), Restart, and on
  Windows the DNF -> Quit to Track Packs; Megaplex Slopestyle -> results -> Quit to Track Packs (Linux). The
  binaries are 88ac9752's (no src / pc change). Rebased onto b54c3137 (R2I, importer 29): the 11 worlds import
  (importer 30), compile and validate again with the same rail counts.
- **Not seen yet:** a handplant on a candy cane. The autopilot pulsing jump on Pipedream rail-slid but never met a
  steep rail ahead in the air (no motion state 5 in a per-tick log). The user retries it (PLAYTEST_USER_1 K4).

### 11.7 The glass, the cut-outs and the poles (findings, not built)

- **The poles** are `Mdl_Target_Stands` x2 (Pipedream instances 441 / 552 at y 97,601 and 103,071). Their SSF record
  (0 / 55) is a solid mesh (flags 0xa1: drawn, hit-reporting, solid), one 54-face piece 33.9 m wide, 61 m tall and 44 cm
  thick: the two posts and the top bar. Its slot 0 makes the Counter and its slot 4 runs sound 82 and the fire emitters.
  So Tricky's data gives them collision. Open: whether Tricky's own test skips this record. The sphere test 0x25bf48
  and the record's hit-reporting bit 0x20 are the candidates. "If Tricky gives them none, none here" needs that
  answer first.
- **The cut-out panes** are `Mdl_Crotch_Target` x2 (390 / 430) with `_Break` twins (391 / 431). Their chain is the same
  as `Mdl_Target_Glass`'s: slot 1 makes the node and swaps in the break model; the glass also signals the stands. They
  stand upright across the course: 6.0 x 8.2 m, 12 cm thick along y, the riding direction. TouchBoxes (pc/tracks/
  hits.cpp) wants the rider's collide point inside the box's x / z footprint, with no reach on those axes. A point on
  the board under a pane whose lower edge stands above the ground misses it. Tricky's sphere body would reach it.
  To measure: the ground under (-2,568, 90,702) and (1,984, 90,683) against the box's bottom (z -21,541 / -21,544).
  The autopilot never gets there (its furthest y is 58,434).
- **The glass's z-fighting:** not measured. The intact `Mdl_Target_Glass` (model 14) and its `_Break` twin share a
  matrix, but the twin's SSF record is neither drawn nor solid (flags 0), so the importer does not emit it. The
  flicker is then within model 14, or between the pane and a surface it lies flush on: 23 of the 24 targets lie on
  the Showoff area's floor (TRICKY.md 22.5).

## 12. Round T5F6 (2026-12-06): snowflakes, cut-out panes, poles; SSX3_CTL on Linux

Importer / compiler 31, IR 1.24, behaviour member 15 (IR.md 34, COMPILER.md 31, TRICKY.md 32). Part 1 of the round.
Part 2 (round T5F6B: importer / compiler 32, no schema or member change; COMPILER.md 32, TRICKY.md 33) ends the glass
flicker (12.6) and rides a handplant (12.7).

### 12.1 The snowflakes turn their box [verified: Linux lockstep runs]
- Tricky tests a snowflake with its turning part's live box, and pairs riders with it by a cube that covers every
  pose (TRICKY.md 32.1). The importer writes the part, its box and the cube (IR 1.24); pc/tracks/race.cpp
  (`SpinWhere`) moves the box with SSX 3's node matrix (cInstanceNode::getAnimMat) each tick, and the log marks a take
  `(spinning box)`.
- **A / B:** ten warps 2 m beside Pipedream's floor snowflake 50 (-8,936, 98,903), outside its rest box (68 cm half
  width along x): the old build (rest box) took it at none of the ten; the new build took it at the first (`took pickup
  50 (x3) ... (spinning box)`; play/review/t5f6/snowflake_grab_*.png).
- Reach the spots: `SSX3_CONSOLE_SCRIPT=4800:warp X Y Z` after the Track Packs route to Pipedream Slopestyle (the race
  starts at pad frame ~4786) with `SSX3_TRACK_AUTOPILOT=0`; a warp lands on the ground under the point (the game's
  transport), so the air snowflakes (2.5 to 4 m over the ground) need a jump.

### 12.2 The cut-out panes break [verified: Linux lockstep runs, frames]
- Riders stopped about 90 cm before `Mdl_Crotch_Target` at any x across it (x -2,626 / -2,390, y 90,607), with no hit
  in cRider::objectIntersect. An A/B with the pane's box record removed let the rider through: the record itself was
  solid. Cause: the compiled trigger had one surface while SSX 3 reads a box's surface by model node (COMPILER.md 31).
- With one surface per node the rider passes, SSX 3's flag-2 hit runs the pane's collide script and the pane breaks
  (its shards fly: play/review/t5f6/pane_break_*.png; `warp -2400 89900 -21200`). Rail 435 runs through the left
  cut-out: a warp onto its line (x -2,626) meets the rail first.
- The 24 glass targets use the same record form: they no longer hold the rider up (before, a rider could stand on
  one at z -20,003); Tricky's records are not solid either (TRICKY.md 32.3).

### 12.3 The poles keep their collision [verified: the ELF]
- Tricky's record for `Mdl_Target_Stands` is solid (0xa1: query + solid, a wall's bounce), its faces one-sided and
  facing out (TRICKY.md 32.2). Tricky's rider is knocked off them too when it meets them from outside; no change.
  The port's rider is SSX 3's (its 20-sphere body, its wall reaction), so a glancing touch may read harder than
  Tricky's one body sphere. For the user to judge (PLAYTEST_USER_1 K7).

### 12.4 SSX3_CTL on Linux
- host/plat/eekernel.c's control-file thread now runs on both hosts (host-only; the classic gate unchanged):
  `echo exit > $SSX3_CTL` ends a Linux run as on Windows.

### 12.5 Checks (round T5F6B: fork 82f41495 + the patch; Linux and Windows -O2, lockstep)

| Check | Result |
|---|---|
| Sync test (`SSX3_SYNCTEST=8`, `WRONG=2`), Pipedream Slopestyle to its DNF results | 0 failures (18 windows of 600 rollbacks); the tick log equals the plain run's (12,193 race-tick lines). The snowflakes turn through the run (their node time and matrices are arena state the snapshots restore). The autopilot takes no snowflake there, and the dev warp is not rollback-safe (a re-simulation from before it undoes it), so a take under the sync test needs a ridden line [open] |
| Windows -O2 = Linux | Pipedream Slopestyle to its DNF results: 10,850 tick lines identical; Megaplex Slopestyle to its results (13,380 points): 16,567 identical |
| Restart (the results' first row, Yes, then Continue) | Pipedream on Linux and on Windows alike: the DNF results, the pre-event again (best 0, none), a second run, its results (1,420 points) |
| Quit Game (the fourth row, Yes) | Megaplex on Linux (3 banks detached before the purge) and Pipedream on Windows (0 banks: none attached there): back to the course's modes in Track Packs, no fault |
| The 11 worlds' autopilot races (`SSX3_RACE` quick race, `SSX3_DEV_TRACK`) | each race ends at R2I's race tick with R2I's places and finish ticks (Alaska 18,763 P1 ... Trick 955 P3); 0 faults |
| Earlier (round T5F6, on ca1af99f + the patch) | the 11 worlds import, compile, validate; classic_check -O2 / -O0 identical; trap / odr / override / cc / pun / determinism / layout as HEAD; elf_check OK |

### 12.6 The glass flicker: the shatter twins were drawn [verified: frames, Windows D3D11]

- **The cause.** Each of Pipedream's 24 glass targets (model 14: one sheet at z 0, two frame bars) has its shatter
  twin at the same place (model 15: 24 shard meshes, most at z 0): a hidden instance (IR 1.9) that Tricky leaves
  undrawn until the target's MeshAnim node draws it (TRICKY.md 20). The compiler dropped SSX 3's drawn bit (InitFlags
  bit 16) only from box triggers: a twin's none record kept it (the none default is 0x10000), so SSX 3's world view
  drew the shards over every intact sheet, in its plane. Two coplanar translucent surfaces: the depth test kept one or
  the other pixel by pixel, and the pattern (the shards' jagged edges) changed from frame to frame.
- **The fix (compiler 32).** A none record that only hidden instances with a model use drops bit 16, and a hidden
  instance without a record (its collision carried) takes a none record without it (`hidden_none_handle`). Records
  with collision keep their bits (a carrier's). SSX 3's cMeshAnimNode::render draws its instance whatever m_iFlags
  holds, so a twin still flies when its pane breaks. The same twins drew over their intact objects on Megaplex (20),
  Merqury (35) and Mesa (39); Megaplex's 7 and Merqury's 1 undrawn hit meshes (`Mdl_Glass_SurfaceBottom`) were drawn
  too and no longer are.
- **Tricky's draw lists (importer 32).** Tricky files a mesh by its PBD material's flags (+64) at 0x1e2660: 0x40000
  into list 2 (drawn last, depth-sorted), else 0x20000 into list 1 (alpha-tested), else list 0 (TRICKY.md 33). The
  importer had both bits as `cutout`; a 0x40000 material is now `translucent` (SSX 3's sorted 0x40000 list), as the
  glass's sheet and shards are. This alone did not end the flicker (frames before the compiler fix): the twin did.

### 12.7 A ridden handplant [verified: Linux lockstep runs]

- **The button.** SSX 3's handplant is input state 25 (`Handplant`), which the disc's INPUT.MAP binds to Circle
  (INPUT2.MAP, the other controller config: Triangle), not jump: cRider fills NaturalAirCmd.Handplant from it, and
  cNaturalAirControl / cCruiseControl call cRider::checkHandplantCollisions while it is held (command bit 0x2000). The
  probe reaches 300 cm ahead and takes a hit whose normal has |z| <= 0.9: the rider enters MS_Handplant (5). An
  imported rail needs nothing more than its handplant surface (11.6). 11.6 and K4 said jump: corrected.
- **The run** (Pipedream Slopestyle, `SSX3_CONSOLE_SCRIPT=4800:warp 4500 39500 -2000`, `SSX3_TRACK_AUTOPILOT=0`):
  stick forward from pad frame 4810, Cross 4876-4893 (a jump), Circle held 4898-4980. Motion state 5 from race tick
  112 to 196 on rail 100 (the arch's low end, y 40,694), then off at (4,551.7, 40,686.8, -2,370). From x 3,900 the
  rider plants at race tick 114. Holding Cross instead grinds (x 4,500) or wipes out (x 3,900).

### 12.8 Checks (part 2: fork 17839ad0 + the patch; Linux and Windows -O2, lockstep)

| Check | Result |
|---|---|
| The 11 worlds, importer / compiler 32 | import, compile and validate; materials as TRICKY.md 33.1 |
| The 11 autopilot races (`SSX3_RACE`, `SSX3_DEV_TRACK`) | tick logs identical to part 1's over their common length; race-over ticks and places as R2I's; 0 faults (the change only draws) |
| Pipedream's glass targets, 4 warps over them (Windows D3D11, 51 frames from each) | compiler 31: the shard pattern over the sheets, changing from frame to frame; importer 32 alone: the same; compiler 32: clean sheets. Frames 4860-4912 (26 pairs, the targets' rows, half size): pixels that jump between frames in one run only: 21,035 before, 3,091 after |
| A cut-out pane (Windows, `warp -2400 89900 -21200`) | the intact pane draws clean; after the hit its shards fly (the MeshAnim node draws the twin) |
| The handplant run on Windows | motion state 5 from race tick 112; the tick log equals Linux's over 1,055 lines |

Frames in play/review/t5f6/: `glass_before_*` / `glass_after_*` (frames 4878 and 4880, the same warp), `poles_4860`
(the stands holding the targets), `handplant_4964` / `_4980` (on the cane; "Handplant" scored), `pane_intact_4840` /
`pane_shards_4856`.

### 12.9 Open
- **The sync test with a snowflake taken** (12.5): done in round T5F7 (13.1).
- **The sorted translucent list on the other worlds** (K10): checked on all 11 in round T5F7 (13.2, TRICKY.md 35).
- **The poles' feel** (12.3, K7): the user's call.

## 13. Round T5F7 (2026-12-06): a snowflake taken under rollback; the sorted list on every world

No code change (fork 777764ca; importer / compiler 32).

### 13.1 A snowflake taken under the sync test [verified: Linux -O2 lockstep runs]
- **The line.** Pipedream Slopestyle through the Track Packs route (base_pipe: the race starts at pad frame ~4786),
  `SSX3_TRACK_AUTOPILOT=0`, no warp, one pad entry: `4790-6400:ly=-1` (stick forward, then nothing). The rider takes
  snowflake 47 (x3, (4,294, 83,651, -16,839)) at AI tick 4099 (race tick 3919), motion state 1, `(spinning box)`;
  1,410 points, no medal.
- **The sync test** (`SSX3_SYNCTEST=8`, `SSX3_SYNCTEST_WRONG=2`, the same script) to the results: 0 failures (11
  windows, 6,592 rollbacks); the take logged once, at AI tick 4099 as in the plain run; the tick log (every tick)
  equal to the plain run's over 8,195 lines; the same 1,410 points. The take's burst and log run only in a tick's
  first simulation (pc/tracks/race.cpp `Pickups`); the instance record and its node are restored state.

### 13.2 The sorted list on the 11 worlds [verified: frames, both back ends; the ELF]
- TRICKY.md 35: the before / after frames of the 11 autopilot races, per world, on Linux (software) and Windows (D3D11).
  Intended: the glass now blends over what is behind it; the twins and hidden hit meshes are gone (Megaplex, Merqury,
  Mesa, Pipedream). Found: Alaska's ice curtain shows straight-edged holes (TRICKY.md 35.2), and the sun's flare hides
  behind Pipedream's glass towers, Megaplex's green glass and Elysium's roof (35.3). Both follow from depth writes in
  the sorted list, which Tricky's own list 2 does too (35.4: each draw keeps the state it was filed with; the course's
  is depth writes on, alpha test GREATER 0x0A), so neither was changed.

### 13.3 Open
- The user's look at Tricky's ice cave and the flare behind glass (PLAYTEST_USER_1 O1, O2). Tricky's thresholds (one
  state for all lists: AREF 0x0A, AFAIL KEEP) against the port's SSX 3 states (TRICKY.md 35.4): a compiled state per
  list if the user wants Tricky's exact look.
- The poles' feel (12.3, K7): the user's call.
