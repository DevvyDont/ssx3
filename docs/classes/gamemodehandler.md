# The game-mode handlers (include/main/gamemodehandler.h): where the names and the layout come from

cGameModeMan::getGM creates one of each ("GM Handler" allocations) in the static table aHandler. EA's file:
d:/ssx/code/source/main/gamemodehandler.cpp (the July 2003 preview's asserts). Retail keeps the methods there (0x238C10 to
0x23C730) and the destructors in main/all_in_one_main.cpp.

**Classes.** The preview has 11 vtables: cGameModeHandler, cGMBigAirHandler, cGMRaceHandler, cGMMPRaceHandler,
cGMMPSlopeHandler, cGMFreerideHandler, cGMTimeHandler, cGMRivalTimeHandler, cGMRivalPointHandler, cGMPointHandler,
cGMDebugHandler. Retail has 11, 0x68 apart from 0x47D008 down to 0x47CBF8, in the same order; the preview's pairing tool maps
five of them by their init and destructor, and SSX On Tour's debug data confirms the others by the methods each overrides.
cGMDebugHandler's table lies inside the cMCOverlayManager_vtbl label; retail never creates one.

**Members.** On Tour's names, types and order. Its base has 0x2F4 bytes of results that retail does not have, so its members at
0x2F4 are at 0x4 here. On Tour's freestyle handler has uiScore by rider; retail has it by heat. cGMRaceHandler's mHeat2Ready,
mHeat3Ready and mLineup have no counterpart: names ours.

**Sizes** from getGM: BigAir 0x7C, Race 0xD0, Time and Point 0xC, MPRace 0x2C, MPSlope 8, the others 4.

**Retail quirks.** cGMBigAirHandler saves 160 bytes of its 120-byte table and reads them back over the next object. The
memsets with 9 leave 0x09090909 in each word. A platinum medal makes a peak's time challenge the easiest again.

## Members

**cGMBigAirHandler**

| Offset | Member | Evidence |
|---|---|---|
| 0x04 | `uiScore` | [R] init clears 0x78 bytes; [U] getHeatScore returns uiScore[heat][rider] (row stride 0x28), raceFinish / cGMBigAirHandler_fillScoreTable fill it. Quirk: the replay slots 10 / 11 write and read 0xA0 bytes from 0x04, 0x28 past the object |

**cGMRaceHandler**

| Offset | Member | Evidence |
|---|---|---|
| 0x04 | `unk_04` | no access seen (inside the replay copy only) |
| 0x08 | `mHeat2Ready` | [U] init: heat 2's set-up runs only while it is 0, then sets it; heat 1 clears it; raceFinish sets it (and mHeat3Ready) when the heat is repeated |
| 0x0C | `mHeat3Ready` | [U] init: heat 3's set-up runs only while it is 0; heats 1 and 2 clear it; raceFinish sets it on a repeat |
| 0x10 | `mLineup` | [U] per heat, six character ids (the player's first): cGMRaceHandler_buildHeatLineups fills heat 1 and the random slots of heats 2-3, init fills the rest, cGMRaceHandler_applyHeatLineup copies row iHeatNum - 1 into cGameModeMan's iCharacters |
| 0x58 | `uiTime` | [O] uiTime (On Tour [62][3], rider-major); [U] retail is heat-major: init fills rows with 9s, raceFinish stores tbl[heat][rider] (360000 = DNF) |

**cGMMPRaceHandler**

| Offset | Member | Evidence |
|---|---|---|
| 0x04 | `uiTime` | [O] uiTime (On Tour [62]); [U] init fills 9s (40 bytes), raceFinish stores each rider's finish tick (360000 = DNF) and copies it to cGameModeMan_uiFinalScores |

**cGMMPSlopeHandler**

| Offset | Member | Evidence |
|---|---|---|
| 0x04 | `LastCheckpointHit` | [O] short LastCheckpointHit[2]; [R] init clears both (sh 0x4 / 0x6); [U] riderCheckpointHit counts per player and compares with the other |

**cGMTimeHandler**

| Offset | Member | Evidence |
|---|---|---|
| 0x04 | `uiTimeToBeat` | [O]; [R] init: cBENewRaceInterface_getPeakGoal(..) * 60, also stored in cGameModeMan's uiTimeLimit / uiPointTarget; [U] raceFinish compares the time |
| 0x08 | `uiTrackProgress` | [O]; [R] init 0; [U] riderCheckpointHit passes it to cBENewRaceInterface_getPeakSplitTimePoints and increments it |
| 0x0A | `mCurrentDifficulty` | [O]; [R] init: 0 / 1 / 2 from the best medal won (the goal tier); [U] riderCheckpointHit |

**cGMPointHandler**

| Offset | Member | Evidence |
|---|---|---|
| 0x04 | `uiScoreToBeat` | [O] (int in On Tour); [R] init: cBENewRaceInterface_getPeakGoal(..) * 100, also cGameModeMan's uiPointTarget |
| 0x08 | `uiTrackProgress` | [O]; [R] init 0; [U] riderCheckpointHit passes it on and increments it |
| 0x0A | `mCurrentDifficulty` | [O]; [R] init: the goal tier from the best medal; [U] riderCheckpointHit |
