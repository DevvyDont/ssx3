# cGameModeMan (include/main/gamemode.h): where the names and the layout come from

One instance, built by the static getGM (`cMemMan_alloc(0xA0, "GameModeMan", 0, 0)`; no vtable, no base). EA's header is
../source/main/gamemode.h (the July 2003 preview's asserts, "iRider < kCHAR_NUM && iRider >= 0", "pGameModeManager").

**Sources.** *[O]* SSX On Tour's debug data: class cGameModeMan (0x22C: tables of 62 characters, byte bools), its members,
statics, methods and parameter names. *[R]* retail code whose On Tour counterpart stores the same values in the same order:
getGM, cGameModeHandler::purge, cGMFreerideHandler::init, restorePreviousHeat, initGameMode. *[U]* how retail uses the
field. Retail differs: iHeatNum is first, iLocation / iNextLocation follow the character tables, there is no
iCurrentMetaGame, the tables have 10 entries, the bools are words, and there are three words more (unk_80, unk_90, unk_94:
written by the handlers and saved with a replay, read by nothing we know).

**getGM** asks for some handlers three times: SSX 3 has three freestyle events, three peak times and three peak scores, and
every event asks for its handler.

**raceFinish, a retail bug.** isAwardReceived gets the profile's number for the character's too. The award is given again
if character 0 or 1 (the profile's number) has not had it yet.

## Members

**cGameModeMan**

| Offset | Member | Evidence |
|---|---|---|
| 0x00 | `iHeatNum` | [R] getGM = 0, purge = 0, freeride init = 1, big air init = iNextHeat; [U] the current heat (1..3); [O] On Tour getCurrentHeat |
| 0x04 | `iCurrModeHandler` | [R] indexes aHandler (initGameMode, restartHeat, riderCheckpointHit ...); purge = -1; [O] |
| 0x08 | `iCurrentGameEvent` | [R] initGameMode(iBEGameEvent) stores its argument; getGM/purge = -1; [O] |
| 0x0C | `iCurrentGamePath` | [R] initGameMode stores newRace.cGamePath (newRace.cGamePath; 2 = multiplayer, online included); [O] |
| 0x10 | `iNumberAI` | [O]; [U] preview assert `iRider < (pManager->iNumberAI+1)`; big air = 5 |
| 0x14 | `iSimAI` | [O]; [U] big air = 4 or 5, race = 0; gamestate sets newRace's AI count to iNumberAI - iSimAI (the AI riders that really ride; On Tour getNumberAIToSim) |
| 0x18 | `iCharacters` | [O] (On Tour [62]); [R] purge clears 0x28 bytes, freeride fills -1; [U] the AI riders' character IDs (cBENewPlayerInterface_setRiderCharID) |
| 0x40 | `iCheatCharacters` | [O]; [R] purge clears 0x28 bytes; [U] gamestate passes them to cBENewPlayerInterface_setRiderCheatCharID |
| 0x68 | `iLocation` | [R] purge = -1 (On Tour purge: iLocation = -1); [U] handlers read/write it |
| 0x6C | `iNextLocation` | [R] purge = -1, freeride init = -1 (On Tour: iNextLocation = -1) |
| 0x70 | `iNextHeat` | [R] restorePreviousHeat: iNextHeat = iRestoreHeat; freeride = 1 |
| 0x74 | `iRestoreHeat` | [R] restorePreviousHeat reads it; freeride = 1; not saved to replays |
| 0x78 | `uiTimeLimit` | [R] big air init = time limit of the heat * 60; [U] HUD, cRider_updateFinishTest |
| 0x7C | `uiPointTarget` | [R] purge / freeride / big air = 0; [U] HUD onRender2D |
| 0x80 | `unk_80` | [R] getGM = 0, purge = 0, freeride/big air = 0 (no On Tour counterpart) |
| 0x84 | `bIsEventDone` | [R] purge = 1 (as On Tour), freeride = 0 |
| 0x88 | `bIsTimedEvent` | [R] purge = 0; big air = 1 with a time limit, race = 0 with uiTimeLimit = 0; [U] read with uiTimeLimit by cRider_updateFinishTest, and by the trophy screens |
| 0x8C | `bHasPointTarget` | [R] cleared with uiPointTarget (big air init); [O] after bIsTimedEvent |
| 0x90 | `unk_90` | [R] purge = 0; cGMRaceHandler init (cGMRaceHandler_init) = 1 in heat 1, big air = 0 |
| 0x94 | `unk_94` | [R] purge = 0; big air: 1 unless iCurrentGameEvent == 2 |
| 0x98 | `bIsLastHeat` | [R] freeride init = 1 (On Tour: bIsLastHeat = 1), heat 3 = 1; [U] script engine |
| 0x9C | `bAreResultsLocked` | [R] freeride init = 1 (On Tour: bAreResultsLocked = 1); [U] raceFinish reads it |
