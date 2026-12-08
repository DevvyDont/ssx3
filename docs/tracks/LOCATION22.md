<!-- Published copy of the working note tracks/LOCATION22.md (privacy-scrubbed and regenerated): do not edit it here. -->

# Location 22: the virtual location and the audit of its readers

*Round T0B, 2026-12-05: step T0b of PLAN.md v2 (§2.3, §2.5, §9), on fork c5019f9d (T0a). This table lives with the
track-import notes and is updated whenever a retail-side feature touches the location (PLAN.md §2.3).*

**Tags:** **[verified]** read in the fork's code, in the ELF's data, or measured this round; **[I]** inference.
**Decisions:** **inherit** (the retail behaviour for 22 is right for an imported track); **pc/ hook** (a PC_HOOK
changes it while a track holds 22); **package data** (pc/tracks writes a value the package supplies, restored on
leaving); **n/a** (never reached with an imported track: debug, online, career FE).

## 1. What pc/tracks owns (pc/tracks/location.cpp)

While a track is selected, pc/tracks fills these at the game module's start (hook `game_start`,
`cSSXApp::startGameLoad`) and restores them when the front end is built again (hook `fe_start`,
`cSSXApp::startFELoad`) [verified: the race's log, `[tracks] location 22 ... restored`]:

| Item | Retail value (ELF) | Filled with |
|---|---|---|
| `cBELibrary_locationDB[22]` | 22, "Debug Track", "DEBUG", "dbg", "DBG", peak 0, type 0, script id -1, difficulty 0 | `locationID` stays 22 (loadTrack activates the map row by it); fileName = bigfileName = the engine name; locationName = the title; short name, peak, type, script id, difficulty |
| `cSectionMan_mLocationMap[22]` | 1 section (BE 49 `dbg`), sky -1 (none), transport -1 | the course sections (1-6), the sky BE id, the transport id |
| `cSectionMan_mLocationModeMap[22]` | 1 (free ride) | the event's section-manager mode |
| the scripts' anchor section (`cSSXScriptEngine_locationSectionTable[22]`) | 49 | the first course section (hook `track_anchor`; the table is `.rodata` on the host) |
| the race's location (`newRace` / `raceDB.iLocationIdx`) | the event's (0 for the dev selector) | 22, back to the event's on leaving |

The section-name binding stays the game's own: `cSectionMan`'s constructor binds BE 49 to world section 0, then to a
world section named `dbg` if there is one (game.cpp:690-697) [verified].

**The dev selector** (pc/tracks/devtrack.cpp): `SSX3_DEV_TRACK=<engine name>` runs every Snow Jam event (location 0)
through 22. `SSX3_DEV_TRACK_ROW` = `host` (Snow Jam's row: BE 0, 37, 40, sky 44, transport 43; the default), `dbg`
(PLAN's v1 form: BE 49, Snow Jam's sky, no transport) or `S1,S2,.../SKY/TRANSPORT`. `SSX3_DEV_TRACK_TITLE` names it.
`SSX3_DEV_TRACK_FILE=<name>` is a diagnostic: location 22's fileName names a retail location's event data.

## 2. Q3: the audit table

The readers: REVIEW.md (private notes) Appendix A plus the greps of PLAN §2.3 (`iLocationIdx`, `getLocation*`, `mBELocationID`,
`locationDB[`, `cSectionMan_mLocation*`, `kLOCATION_*`, `getTimeLimit`, `getSimThreshold`, `getRival`,
`bIsBamLocation`, `LastHub`, tables of 17 or 23) over `src/` and `host/drafts`: 455 sites in about 140 functions
[verified: a scratch scanner]. Rows group sites that do the same thing; line numbers are fork c5019f9d's.

### 2.1 Event loading and the world

| Reader (file:line) | What it does with 22 | Decision | Evidence |
|---|---|---|---|
| cGame::loadTrack (main/gameload.cpp:700-703) | `data/worlds/` + bigfileName (bIsBamLocation) or fileName | package data (both = the engine name) | the race loads `T0B.BIG` [verified: file log] |
| cGame::loadTrack .cam (gameload.cpp:725, 732) | `|` + fileName + `.cam`, only when not streaming | inherit (stream type 17 carries cameras; none is fine) | REVIEW R2; F3 |
| cGame::loadTrack activate (gameload.cpp:726-727) | `cSectionMan_activate(locationID)`: the map row by record field 0 | package data (the row); locationID must stay 22 | [verified] |
| cSectionMan::init (main/game.cpp:704) | `mBELocationID = 22` as "no location yet" | inherit: every reader of mBELocationID below runs after loadTrack's activate, and none tests `== 22` | grep: no `== 22` / `kLOCATION_DEBUG` test of mBELocationID [verified] |
| cSectionMan::load / activate / isLoaded (game.cpp:759-912) | the row's sections, sky (-1: 49, none), transport | package data | identical tick log with the host row (§3) |
| cSectionMan::getWorldSectionIDFromBELocationID (game.cpp:1565), callers gamestate.cpp:122, ssxscriptengine.cpp:5553, host/drafts/cRenderStateMan_update.cpp:134 | world section of the row's first section | package data (the row) | [verified] |
| cSectionMan::setSky (main/sectionman.cpp:33) | the rider irradiance bank by location: 22 falls to `default` = peak A (APBR1) | inherit for v1; pc/ hook if a package wants another peak's bank (T6 polish) | [verified] |
| cSectionMan::eventbegin (game.cpp:1166-1177), gamestate.cpp:345, 504, 698, boardwakefx.cpp:4486 | backcountry tests (14-16) | inherit (22 is not backcountry) | [verified] |
| cSectionMan::preLoadMode (game.cpp:1491) | in-game event change: `iLocationIdx = mBELocationID`, bIsBamLocation = 1 | see §5 (Next Event) | [verified] |
| world scripts' SectionFunc (seg/seg_1FBE38.cpp:5685) | script location id → `getLocationIDFromScript` (unknown ids give 22) → `cSectionMan::load / activate` | inherit: an imported world has none of BAM's triggers; the BAM copy keeps them (script id 0 still names Snow Jam) | [verified: a diagnostic mapping id 0 to 22 changed nothing] |
| cPathSys_getNearestSessionPoint (path/pathsys.cpp:278) | `isSessionPoint(id, mBELocationID)`: hub sessions | inherit (no session points at 22) | [I] |
| cTrackFileMan::scanLocations (camera/trigger/cameratriggerfactory.cpp:5459) | the debug FE's scan of the 22 retail location files in `"BAM"` | inherit (debug FE; T0.md §4) | [verified] |
| cTrackFileMan::scanTrackIndex / legalTrackMode / setDebugLocationFile (cameratriggerfactory.cpp:5325, 5238; be/beintnewrace.cpp:134) | EA's own route to 22: a track index file adds entries of location 22, legal in Free Ride only; setDebugLocationFile copies one name into all three names | n/a (dead in retail; pc/tracks writes the record itself) | [verified] |

### 2.2 Event data keyed by fileName

| Reader | With 22 | Decision | Evidence |
|---|---|---|---|
| cSSXScriptEngine::AsyncLoadTrack (scripter/ssxscriptengine.cpp:453) | `scdat.big|scfilter<fileName>.dat` and `scdat.big|scdat_<fileName>.big`: missing for an engine name, so no filter table and no bank 1 | package data later (`event_scripts`: none / native bank / behaviours); v1 none | Q4 (§4); the T0b tick log's first difference (§3, row 1) |
| cAvalanche_SaveData1 / cAvalanche_LoadData (visualfx/avalanche.cpp:1130, 1209) | `<fileName>.xav / .sav / .gav` | n/a: only from cAvalanche_calculate, the debug recalculation (`cAvalanche_m_Recalc`, avalanche.cpp:1277) | Q4 (§4) |
| cBENewRaceInterface::getLocationFile / getLocationBigFile (be/beintnewrace.cpp:217, 232) | the record's names | package data | [verified] |

### 2.3 Scripts

| Reader | With 22 | Decision | Evidence |
|---|---|---|---|
| cSSXScriptEngine_FillOrientationFromObjectOrientationInfo (ssxscriptengine.cpp:3041) | "current location" anchors: `locationSectionTable[22]` = 49 | **pc/ hook `track_anchor`**: the first course section | §3, row 3 |
| cSSXScriptEngine::AppendEndEventSequence (ssxscriptengine.cpp:2401) | the record's peak for the rival-challenge end sequence | package data (peak) | [verified] |
| cScriptObjEvent::OnInSeqKeyEvent (ssxscriptengine.cpp:5553) | world section of the row's first section | package data (the row) | [verified] |
| cBENewRaceInterface::getLocationIDFromScript (beintnewrace.cpp:309) | searches all 23 records' script ids; unknown ids give 22 | package data: script id -1 (no script names an imported track) | [verified] |
| cWScriptMission::missionPass (seg/seg_1FBE38.cpp:9732) | the peak | inherit (missions: hubs) | [verified] |

### 2.4 Race rules and AI

| Reader | With 22 | Decision | Evidence |
|---|---|---|---|
| cGameModeMan::raceFinish (main/gamemode.cpp:405) | locationID >= 17: no stats, ranking, rewards | inherit, plus **pc/ hook `track_finish`**: the track's own records (§6) | [verified] |
| getTimeLimit / getSimThreshold (beintnewrace.cpp:665, 714; callers gamemode.cpp:832, 1191, 1321, 2600) | `cBELibrary_simDB` rows keyed by location: none for 22, so big air / slopestyle / rival points fall back to `mNextLocation`'s row or -1; getSimThreshold also skips its `GMrand()` | package data (T3 rules: time limit, sim scores); race mode never reads them | [verified] |
| cGMTimeHandler / cGMPointHandler::riderCheckpointHit (gamemode.cpp:2351, 2920), cGMBigAirHandler (1118) | location-specific checkpoint rules; getRival by peak | inherit for v1 (race); T3 rules | [I] |
| getRival (beintnewrace.cpp:878) | the rival by the record's peak | package data (peak) | [verified] |
| cComputer::updateRiderDifficulty / setAttributeLevels (ai/computer.cpp:252, 287) | ERA5 / CRA3 / DRA4 trick bonus; stat level by peak | inherit / package data (peak) | [verified] |
| cRider::flagEventPathEvent (computer.cpp:1430) | the finish line triggers in race / slopestyle / pipe / big air whatever the location; free ride at 22 has none | inherit | [verified] |
| cRider::initAlways (ai/rider.cpp:697-717) | free ride / time / points challenge: start by hub or backcountry location; 22 takes the default | inherit; Q10 (free-ride start) is F1 / T1's | [verified] |
| cRider::GetNISEndPosition (rider.cpp:5463) | NIS end by mBELocationID: hubs, backcountry, else start point (2, 1) | inherit | [verified] |
| cComputer::shouldRiderUber (seg/seg_1218.cpp:6020), cGroundMotion::getBoostForce (ai/control/handplantcontrol.cpp:2126) | location 14 and pipe tests | inherit | [verified] |
| cBEAggressionInterface (be/beintaggression.cpp:97, 129) | aggression by location | inherit [I] | grep |

### 2.5 Sound and music

| Reader | With 22 | Decision | Evidence |
|---|---|---|---|
| cSSXAudio::StartLocationMusic (sound/bankmanager.cpp:1307-1326) | locationID >= 17 counts as a hub: the peak theme / ambience | **pc/ hook (T6, world audio v1)**: music by the event's mode | §3, row 2 |
| cSSXAudio::GetSongCategory (bankmanager.cpp:1602), HandleMusicRequest / HandleMusicChangeEvent (1856-2015) | category by location range: 22 gives 4 (not race songs) | pc/ hook (T6) | §3, row 2 |
| cSSXAudio::WorldSound / AttachSound (sound/soundsys.cpp:3446, 3563, 3624) | Snow Jam (0) and location 8 special cases | inherit | [verified] |
| Speak* (soundsys.cpp:7234-7381, 8932, 9171), GetLocationPeakBit (8291) | announcer lines by peak bit and location | pc/ hook (T6): 22 has no location speech | §3, row 2 (speech reads differ) |
| IsAtHub / IsInBackCountry / IsRaceEvent ... (soundsys.cpp:9874-10097), AddHeatResult (10443), HasTransportTrackChanged (10468), SetTransportTrack (bankmanager.cpp:2577) | location ranges; IsRaceEvent also accepts the race mode | inherit | [verified] |
| `cSSXAudio.mFirstTimeOnTrack[23]` (include/sound/ssxaudio.h:338) | entry 22 exists (23 entries) | inherit | [verified] |

### 2.6 Results and the save (§6)

| Reader | With 22 | Decision | Evidence |
|---|---|---|---|
| cBEScoreInterface::processEventRiderStats (be/beintscore.cpp:202) | aliases 22 to ARA1: the top-5 table, score stats | **pc/ hook `track_save` (site 1)**; unreachable by game flow (raceFinish's guard) | [verified: forced, T0.md §7] |
| cBEScoreInterface::processRiderRanking (beintscore.cpp:297) | aliases 22 to ARA1: medal, platinum, rewards | **`track_save` (site 2)**; unreachable by game flow | [verified: forced, T0.md §7] |
| cBEScoreInterface_processRiderBest (beintscore.cpp:651) | aliases 22 to ARA1: the character's ten rider bests; reached from cAI's processRiderStats (ai/ai.cpp:593, 1662, 1697), World Circuit only (`cGamePath` 0) | **`track_save` (site 0)** | [verified: forced, T0.md §7] |
| cGFTrackStartState::loseFocus (main/gamestate.cpp:790-793) | setFirstTimeOnTrack: the profile's visited bit 22, World Circuit only | **`track_save` (site 3)** (not exercised: a game-state method) | [verified: code] |
| getCurrentHighScore* (beintscore.cpp:376-429), cBELibrary_getScoreType (be/belibrary.cpp:278) | location > 16: no table | inherit (TOPTIMES shows none) | [verified] |
| cBENewPlayerInterface::setLastHub (gamestate.cpp:710-712) | written only for type 1 (hub) | package data: **type must be 0** (validator rule) | [verified] |
| cCollectPool::collect → cBEMissionInterface_setBit / setBits (wscript/wscriptman.cpp:2652; be/beintmission.cpp:395-441) | collect bits in `mCollectibles[iLocationIdx + pool]`: for 22, pool 0 is entry 22, pools above 0 run past the 23 entries into `mMissions` | **`track_save` (site 4)**, round T0B2. Not reached on the BAM copy's races: no `cWScriptMan::collect` call in ARA1 or 22 races (about 15,000 ticks each); collect pools come from world scripts (free ride) | [verified: forced, T0.md §7] |
| beintmission getters (beintmission.cpp:85-369), bedbprofile updateMedalStats (bedbprofile.cpp:178), beintreward (getTrackPeakID 3169, medal stats 2631) | reads; updateMedalStats only after processRiderRanking | inherit | [verified] |
| `tBECharProfileDB.mCollectibles[23]` (include/be/bedbprofile.h:316) | entry 22 exists | inherit | [verified] |

### 2.7 Front end and overlays

| Reader | With 22 | Decision |
|---|---|---|
| festateloadhint (fe/festateloadhint.cpp:662, 689, 804, 835) | loading hints show `getLocationName1` | package data (the title); the FE's own load screen runs before `game_start` and shows the host event (D6) |
| ovstatepause PREEVENT / HEAT / MULTI / CHALLENGE (fe/ovstatepause.cpp:1221-2325), fepopupmisc standings (8029, 8500), ovstateenterlodge TOPTIMES (640) | the title; challenge texts by location | package data (title); challenges n/a |
| debugfe (fe/debugfe.cpp:162), loadscreens debug menu (main/loadscreens.cpp:328-755) | prints / picks locations | n/a (debug FE) |
| cOVTemplate_PauseMenu::onCreateScreen (fe/ovtemplatepausemenu.cpp): Map (10), Transport (11), in the free-ride menu only | the map: other locations of the world | **pc/ hook `track_pause_menu`**: dropped while a track holds 22 (T0B2) |
| cOVState_FINAL_STANDINGS::onGainTransition (fe/fepopupmisc.cpp): Go To Map (2), Next Event (3) | `kOVSTATUS_GOTOMAP`, then `kGFSM_UserSelect`, then TRANSPORT (33) | **pc/ hook `track_results_option`**: hidden; the cursor skips them [verified: up from Restart gives Quit at 22, TRANSPORT in retail] |
| map screens: ovstatemap (fe/ovstatemap.cpp:152-867), uitemplatemap (fe/uitemplatemap.cpp:193-2668), host/drafts/cUITemplate_MAP_onWidgetEvent.cpp:218, 304 | per-location pictures, peaks, goals | D6 (FE rows) |
| career FE: festatebuyattrib (1221-1638), festatecharequipdetail (180, 294), feasyncfile stats / challenges (7722-24379), fereal (386, 665), ovstateprofile (870), festateprofile (626), ovtemplatedialog (2141-2154), seg_CF758 (130, 369), util/menu (5403), festatelodge (123), ovstaterewardslist (127) | career lists over locations 0-21 | n/a (career stays out, D6) |
| getLocationDefaultGameMode / Event (beintnewrace.cpp:905, 947) | tables by location; 22 falls through | package data at T3 (the event's mode) [I] |

### 2.8 Online

| Reader | With 22 | Decision |
|---|---|---|
| dirtysock LobbyMan (dirtysock/tagsunk.cpp:747, 3861, 4523), cBENetworkInterface sync data (be/beintnetwork.cpp:163, 215), debugfe startOnlineRace (1065) | the 2003 online game's location ids | n/a (the PC online design carries its own descriptor: pc/net/race.cpp; an imported track needs its identity there, PLAN §6) |

## 3. The tick-log gate: every difference explained

The classic route (debug FE, Quick Play / Race / Snow Jam, 6 riders, lockstep, 3,000 race ticks) on the dev track T0B
(`t0_devcopy.py --name T0B`) through location 22, against T0A's run (T0A through Snow Jam's record; identical to
classic.txt) [verified, fork c5019f9d + this round]:

| Run | Tick log vs T0A | File-access log vs T0A (T0A / T0B read as BAM) |
|---|---|---|
| T0B through 22 | differs from race tick 0 (2,998 of 3,000 ticks) | differs |
| + `SSX3_DEV_TRACK_FILE=ARA1` (scripts and filter table of ARA1) | identical to tick 274, differs from 275 | identical for 1,003 lines, then music |
| + a scratch alias of the sound system's location reads to 0 (bankmanager.cpp, soundsys.cpp) | identical to tick 274 | identical for 1,126 lines (music, speech); then world pages re-read |
| + the anchor section (hook `track_anchor`, the delivered code) | **identical: 3,000 ticks, 6 riders; also identical to classic.txt** | **identical** |

So the three rows that explain every difference are §2.2 AsyncLoadTrack (fileName-keyed scripts), §2.5 the music and
speech choices (they change the disc's read schedule, and under lockstep the world pages arrive at other frames), and
§2.3 the anchor section (now hooked).

## 4. Q4 and Q8

- **Q4, scripts:** a race with no filter table and no script bank 1 runs: the T0B race rode 3,000 ticks with 6
  riders and no fault [verified]. The race starts differently (tick 0's positions are the pre-intro ones: no bank-1
  intro), as §3 shows. Whether an imported event needs bank-1 scripts (intro, end sequence) is T3's (`event_scripts`).
- **Q4, avalanche:** the `<fileName>` avalanche files are an editor path (cAvalanche_calculate, from the debug
  recalc flag only); play never opens them [verified: avalanche.cpp:1270-1277, 1730-1737]. With no avalanche data the
  list stays empty and nothing runs [I].
- **Q8 (part):** on the BAM copy, the row `0/44/-1` (ARA1's course section only, ASKY, no transport section, no
  connector sections A_ARA1 / ARA1_B) rode 3,000 race ticks with 6 riders and no fault [verified]: a race needs neither
  the transport section nor the connectors. No `.cam` file is opened in either run (cameras come in the stream).
  **The `dbg` row** (BE 49 alone, bound to BAM's world section 0 because BAM has no section named `dbg`) faults
  during the load, before race tick 0 [verified, diagnosed in T0B2]. `cRider_initPath` reads a null start point
  (`cPathSys_getStartpoint(gPaths, 1, rider)`): that section carries no race start points. A standalone world names
  its course section `dbg` (T0c), and the validator requires a start point per rider.

## 5. Leaving, restarts, Next Event

- Leaving: `fe_start` restores the record, the row, the mode entry and the race's location (`[tracks] location 22
  restored`). A restart stays in the game module, so 22 stays filled. Verified in T0B2: restart, finish, quit; at
  every `fe_start` the record, row and mode entry equal boot's (T0.md §7).
- **Next Event / Transport** (`cSectionMan::preLoadMode`, game.cpp:1491): the game moves to another location inside
  the same world. With the BAM copy that works as in retail; with a standalone world (T0c on) the other locations'
  sections are not in the world. **Decided in T0B2: hidden for imported tracks.** The routes there are the results'
  Go To Map / Next Event and the free-ride pause menu's Transport / Map; hooks `track_results_option` and
  `track_pause_menu` remove them (§2.7). Riding into another event's trigger (world scripts) stays: BAM copy only.

## 6. Save isolation (PLAN §2.5)

- Hook `track_save(site, location)` returns nonzero (skip the write) at the five sites of §2.6 while a track holds 22;
  retail locations, and EA's own debug track, keep the PS2's behaviour (22 aliased to ARA1).
- Hook `track_finish(rider, score)` (raceFinish, after the retail results): a human rider's result becomes a record
  in `<save folder>/pc/tracks.txt`, version 1, `record <slug> <ruleset> <sim id> <event> <mode> <character> <score>
  <name>`, the best five per key, written atomically (pc/tracks/results.cpp). The dev track's slug is `dev.<name>`,
  ruleset 0, sim id 0 until T1's identity.
