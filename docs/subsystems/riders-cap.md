<!-- Published copy of the working note subsystems/riders-cap.md (privacy-scrubbed and regenerated): do not edit it here. -->

# Rider / player count: where 6 (2 humans + 4 AI) is baked in

*M7 reconnaissance, 2026-10-02. Read-only survey of the retail split (`ssx3/`, branch base `AI-Split-ID`). Addresses are VRAM. "Verified" = read in matched C or in the disassembly; "inferred" = my reading of surrounding code or names.*

*2026-12-07: the stub race-and-riders.md (the 2026-10-01 seed: `cBENewRaceInterface_setNumberHumans` and its two
6-entry arrays) was merged here; section 1 covers it in full.*

## Summary

The rider cap is not one constant. The game caps riders at **6 slots total** in at least five independent places, and the online/split-screen split of those slots (**2 humans + 4 AI** for a race, **1 human + 5 AI** otherwise) is chosen in one function, `cBENewRaceInterface_setGameMode`. The 6 shows up as:

1. a per-race global in the back end (`D_00535BC8`, `sRaceInterfaceGlobal`): two 6-entry slot maps plus the human/AI/mission counts;
2. a 6-entry per-rider character/control table (`D_00535B20`, 0x1C bytes each) and its working copy (`D_00534FE0`), used by every "which character is rider N" lookup;
3. fixed pointer arrays inside the `cAI` object: `riders[6]`, `players[2]`, `computers[5]`, `actors[5]`, `missionRider[1]`;
4. 6-entry copies on the network side (`D_00534A88`) and 2-slot swap logic for online host/guest (`D_005308B8`, `D_00535B3C`);
5. the online results report, whose tag names are hard-wired for exactly two players (`FINISH0`/`FINISH1`, `SCORE0`/`SCORE1`, …).

**Goal (user, 2026-10-17): 6-player online races**, i.e. up to 6 humans in the existing 6-rider race. The rider cap of 6 stays, so items 1 and 2 (and the network copy in 4) are already the right size. What has to change is the **human** cap of 2: the `setGameMode` policy, `cAI::players[2]`, the two-slot host/guest logic in 4, and the two-player online layer in 5. See "Change points for 6 humans online" below. More than 6 riders is not a goal, not even a stretch goal; the 8-rider table at the end is kept for reference only.

The game-side code mostly loops on *counts* (`+0x78` numRiders etc.), so the fixed arrays are the hard part, not the loops.

## Findings

### 1. Back-end race setup: `D_00535BC8` (`be/beintnewrace`) — verified

`sRaceInterfaceGlobal` (name is the decomp's; the preview build calls the class `cBENewRaceInterface`, with `getNumberHumans/getNumberMission/getNumberRiders/getAIRiders_Num` inlines):

| Offset | Meaning | Evidence |
|---|---|---|
| `+0x00` `arr1[6]` | rider index -> slot | `cBENewRaceInterface_setNumberHumans` (0x144AA8) fills both arrays with 0..5; `func_00144D70(self, a, b)` (0x144D70) writes `arr1[a]=b; arr2[b]=a` |
| `+0x18` `arr2[6]` | slot -> rider index | same |
| `+0x30` | total riders = humans + mission + AI | recomputed by `setNumberHumans`, `setNumberMission` (0x144AF8), `setNumberAI` (0x144D98) |
| `+0x34` | humans | `setNumberHumans`; read by `cAI_InitPlayers` as the loop bound |
| `+0x38` | mission riders | `setNumberMission` |
| `+0x3C` (`D_00535C04`) | AI riders | `setNumberAI`; `cAI_initComputerRiders` spawns `D_00535C04 - numComputers` computers |
| `+0x40` (`D_00535C08`) | current track/race index | `func_00144BC0`, `func_00144C98` (0x64-byte race table rows in `D_0043D950`) |
| `+0x48` | event kind (signed char) | `setGameMode` stores its argument here |
| `+0x49` | game type (signed char) | `func_00145108` (0x145108) stores its argument; 0, 1, 2 |
| `+0x4A` | sub-event (byte) | `setGameEvent` (0x1451E8) |

Both `D_00535BC8` and `D_00535B20` are saved/restored wholesale (0x4C bytes to `D_005305B0`, `func_00144928`/`func_001449E8`), so growing either struct also changes those copies.

**The 2+4 rule lives in `cBENewRaceInterface_setGameMode` (0x144DF0, unmatched).** Verified from the disassembly: it loads `+0x49` (game type), sets `(humans, AI) = (1, 5)`, and if game type == 2 sets `(2, 4)`. For event kind 0 (race) it then calls `setNumberHumans(humans)`, `setNumberAI(AI)`, `setNumberMission(0)`. Other kinds: kind 1 gets `(humans, 0 AI)`; kind 4 (a mission) gets `(1, 0, mission=1)` and resets the player interface "mission man"; kinds 3/5/6 get `humans` plus AI 1 or 0 depending on `+0x4A`; kind 5 also calls `setGameEvent(self, 4)`. The function also copies a 0x43-byte per-game-type record from `D_0043E700[gameType]` to the stack and stores its first three bytes elsewhere (inferred: per-mode defaults).

`func_00145108` (matched) is a simpler mode setter: mode 0 -> 1 human 0 AI; mode 1 -> 1 human and AI clamped to 0..5 (if `+0x3C >= 6` it writes 5); mode 2 -> 2 humans 0 AI. So **two "set the mode" paths exist** and both encode 6.

**Max-AI validity table `D_0043D8F8`** (`asm/data/33DE00.data.s`, 3 rows x 7 unsigned ints, indexed `[gameType][eventKind]`): rows 0 and 1 allow 5 AI for kind 0, 0 for kinds 1–4, 1 for kinds 5–6; row 2 (game type 2) allows 0 everywhere. `setNumberAI` returns `count <= table[gameType][eventKind]`, but `setGameMode` ignores that return (it sets 4 AI in game type 2, which the table calls invalid). Inferred: the return value feeds the front end's option validation, not the race itself.

### 2. Per-rider character/control table (`be/beintplayer`, `be/belibrary`) — verified

- `D_00535B20`: 6 entries x 0x1C bytes. Entry layout from `func_00145A98`/`cBENewPlayerInterface_defaultCtrl`: `name[0xC]` at +0x00, an int at +0x0C, bitflags at +0x10 (bit0, bit1, bit2), a control byte at +0x13, two ints at +0x14. Also read as `charID` (signed char) at +0x11 by `func_0014EBF8` in beintnetwork.
- `D_00534FE0`: the working copy (same 6 x 0x1C); `func_00145B20` copies the whole table, `func_00145A98` copies names and one flag per entry (loop bound 6).
- `cBENewPlayerInterface_defaultCtrl` (0x145BD8): loops 6.
- `func_00146E98` (0x146E98): loops 6 over `cBENewPlayerInterface_getPlayerID(i)` to find the first/second active human (`D_00534FEC[id].state >= 0`).
- `cBELibrary_getRiderIndex(flag)` (0x14A130): walks `D_005305B0` (the saved race global's slot map) for up to 6 entries, indexing `D_00535B20` by 0x1C.
- `func_00147290` / `func_00147618` (beintplayer, unmatched): `getPlayerID(i) * 0x1C` into `D_00534FE0`; the latter reads the control byte at +0x13 (inferred: "getRiderCtrlID"; `cBENewPlayerInterface_setRiderCtrlID` is 0x147220, `setRiderCharID` 0x147338, `getRiderCharID` 0x147398).
- Per-rider stats/profile blocks: `D_004A6CA8` is indexed `[profile * 0x9B50 + character * 0xF88]` (10 characters per profile, beintplayer casts to `(*)[10]`). This is per *character*, not per rider slot, so it doesn't depend on the rider or human count.

### 3. The `cAI` object (`ai/ai`) — verified from `cAI_InitPlayers` (0x1298E0), `cAI_initComputerRiders` (0x129E20), `cAI_initComputerActors` (0x129FF8), `cAI_initMissionRiders` (0x129C00), `func_00128A48`

| Offset | Field | Size evidence |
|---|---|---|
| `+0x28` | `cRider* riders[]` | written at `+0x28 + riderIdx*4` by all three init functions; players start at +0x40 so **6 entries** |
| `+0x40` | `cPlayer* players[]` | `InitPlayers` zeroes +0x44 and +0x40 (2 iterations) and later reads `+0x40`/`+0x44` by name: **2 entries** |
| `+0x48` | `cComputer* computers[]` | written at `+0x48 + numComputers*4`; actors start at +0x5C: **5 entries** |
| `+0x5C` | `cComputer* actors[]` | written at `+0x5C + numActors*4`; mission rider at +0x70: **5 entries** |
| `+0x70` | mission rider | `initMissionRiders` returns early if `+0x88 > 0`: **1 entry** |
| `+0x74` | mode (`func_00128A48`) | |
| `+0x78` | numRiders (total) | every init function reads it as the next rider index and writes it back |
| `+0x7C` | numPlayers | |
| `+0x80` | numComputers | |
| `+0x84` | numActors | |
| `+0x88` | numMissionRiders | |
| `+0x94` | requested actor count (`func_00128998`) | |

Notes:
- Actors (podium/lodge riders, `getPodiumActor__3cAIi` in the preview names) **also occupy `riders[]` slots**, so a race with 2 + 4 riders leaves no room for actors; `func_00128998` only creates actors when `D_00535C11 == 0` (inferred: not in a race).
- `func_00128A48` (matched) declares `mRiders[19]` at +0x28; that is a decomp convenience spanning +0x28..+0x74, not a real 19-entry array.
- `cAI_cAI` (0x1286A0) does not size these arrays at runtime; they are inline in the object. The constructor allocates two helpers (0x8E0 bytes tagged `D_00457F00` at +0xA4, 0xB60 bytes at +0xA8 built by `func_00101310`).
- Per-rider objects: `cPlayer` is 0x1950 bytes (ctor `func_00125C70` in `ai/rider`), `cComputer` 0x1A90 (ctor `func_00108C80`, still in catch-all `asm/1218.s`), mission rider 0x1950 with the `cRider` embedded at +0xE10 and a pointer to it at +0x18. The `cRider*` is read from `+0x18` of each.
- `cRider` fields the AI layer sets per slot: `+0x86C` = rider index, `+0x870` = control source (0 = local pad, -1 = computer, **-2 = remote network player**), `+0x87C` (checked with `+0x870 >= 0` in `func_0012F588`, i.e. "is a locally controlled human").
- Online host/guest assignment is in `InitPlayers`: if `D_00534B30` (network active) and `D_00534B30+0x8` (host flag), player 0 is local and player 1 remote; otherwise reversed. Hard-coded for two players.
- `InitPlayers` binds controllers from `D_004A28A8 + 0xB0 + ctrlID*4` (game object) and clones replay/input state via `func_00237140`/`func_00237280` (`main/gamestate`) when a pad is assigned.

### 4. Network-side copies (`be/beintnetwork`) — verified

- `D_00534B30`: 0x4B0-byte net state, saved/restored to `D_00535088` (`func_0014E130`/`func_0014E1F8`). `+0x0` = network game active, `+0x8` (`D_00534B38`) = is host (inferred from the `InitPlayers` use).
- `func_0014EBF8` (0x14EBF8): copies `D_00535B20[0..5]` into `D_00534A88[0..5]` (loop bound 6, 0x18-byte stride as declared there).
- `func_0014EB08`: swaps two 12-byte slots in `D_005308B8` (slots 0 and 1 only).
- `func_0014E9F8`: if not host, copies rider entry 1 over entry 0 in `D_00535B3C` and swaps the two player-data blocks. All two-player.
- `cGameComm_syncGame` (0x258448, catch-all `asm/156860.s`) calls these and `func_0014E2C8`/`func_0014E5C8` to push the race setup to the peer.

### 5. Online results report — verified strings, inferred semantics

`func_0025FD50` (`dirtysock/tagsunk`, 0xF14 bytes) builds the post-race report with `TagFieldSet*` on tag names `WHEN`, `AUTH`, `REPT`, `COMMERR`, `SCOMERR`, `PINGRSLT`, `STALLCNT`, `CERRSTAT`, `CERRFLGS`, `DIDQUIT0/1`, `RSLTSLCK`, `RACETRA0`, `RACEEVE0`, `FINISH0/1`, `DNF0/1`, `NAME0/1`, `QUIT0/1`, `CHEAT0/1`, `DISC0/1`, `SCORE0/1`, `POINTS0/1`, then ~35 per-player stat tags suffixed `0` and `1` (`CHARACTER0`, `RACETIM0`, `SPINDEG0`, …, `PLOSTRE1`). Two players, by name, on the wire and presumably in the server's schema.

### 6. Front end / HUD — inferred

- Only `cOVStateHUD1P` exists as a class string; `tHUDRiderInfo` and `tRadarRiderInfo` (preview names) carry per-rider HUD state. No split-screen "HUD2P" string was found, so the 2-human local mode probably reuses HUD1P per viewport. Not checked further.
- `cFEStateSelectMultiplayerMode` / `cFEPopupSelectMultiplayerMode` (0x1A3090, 0x1E02F8) choose game type; `cFEStateNetCreateRoomPopup`, `cFEStateNetQuickPlayPopup` are the online entry points (see online-network.md).

## Change points for 6 humans online (the goal)

Derived from the findings above (same evidence; nothing new was read for this table).

| # | Change | Where | Confidence | Why |
|---|---|---|---|---|
| 1 | Human-count policy: `setGameMode`'s `(2 humans, 4 AI)` for game type 2 -> `(n, 6 - n)`; `func_00145108` mode 2 (2 humans, 0 AI); the max-AI table `D_0043D8F8` | `be/beintnewrace` | High | The actual policy constants |
| 2 | Grow `cAI::players[2]` -> 6 and shift the fields after it (`computers`, `actors`, `missionRider`) | `ai/ai`: `cAI_cAI`, `cAI_InitPlayers`, the getters | High (verified layout) | One entry per human |
| 3 | Host/guest logic -> N remote humans: `func_0014E9F8`, `func_0014EB08` (`+0x870 = -2` marks a remote rider), the 2-slot swaps in `D_005308B8` / `D_00535B3C` | `be/beintnetwork`, `ai/ai` | High that it exists | Decides which riders are local, remote, AI |
| 4 | Online results/report schema (`FINISH0`/`FINISH1`, `SCORE0`/`SCORE1`, …), `cBENetworkInterface`'s single "opponent" API, and `cGameComm_syncGame`'s race setup | `dirtysock/tagsunk` `func_0025FD50`, `asm/156860.s`, `be/beintnetwork` | High that it exists; server side unknown | Wire format and API assume two humans |
| 5 | Lobby/session slots: the parser reads `P1`..`P4` today (online-network.md) | EE DirtySock `func_003E95C8`, tagsunk `func_0025A1D0` (`slti …, 2`) | Medium (tag names) | Needs 6 slots, or a new protocol on our dedicated server |
| 6 | HUD/radar per-rider info and FE results screens for 6 humans | `fe/` (`tRadarRiderInfo`, `tHUDRiderInfo`) | Low (names only) | Probably sized for 6 riders already; human-specific UI may assume 2 |

Already sized for 6 riders, no change expected: `cAI::riders[6]`, `sRaceInterfaceGlobal.arr1/arr2[6]`, `D_00535B20`/`D_00534FE0` (6 x 0x1C), `D_00534A88`. `computers[5]`/`actors[5]` are fine (at most 5 AI, fewer as humans are added). Also `cRider` 0x000: `sRiderPair[6]` (0x24 each), one per rider indexed by the *other* rider's `mAIIndex` (rider-vs-rider contact/shove timing, func_00107888; `include/ai/rider.h`, 2026-10-17). Fine for 6; any count above 6 grows every cRider and shifts its whole layout. Streaming (streaming.md item 5): each client streams around its one local human.

## Appendix: change points for 8 riders (not a goal; user, 2026-10-17)

Kept from the 2026-10-02 survey in case the goal changes. Don't plan work from it.

| # | Change | Where | Confidence | Why |
|---|---|---|---|---|
| 1 | Grow `cAI::riders[6]` -> 8 and the dependent offsets (+0x40…+0x94 shift) | `ai/ai`: `cAI_cAI`, `cAI_InitPlayers`, `cAI_initComputerRiders`, `cAI_initComputerActors`, `cAI_initMissionRiders`, every getter at +0x28/+0x78 | High (verified layout) | Hard array; everything in the AI/race loop indexes it |
| 2 | Grow `sRaceInterfaceGlobal.arr1/arr2[6]` -> 8 and move `+0x30..+0x4A`; update the 0x4C-byte save copy | `be/beintnewrace` (11 users), plus ~20 other units that read `D_00535BC8` fields (`main/gamestate`, `fe/ovstatepause`, `fe/fepopupmisc`, `sound/ssxAudio`, `ai/ridermetrix`, …) | High | Second hard array; offsets are baked into many units |
| 3 | `cBENewRaceInterface_setGameMode`: `(2 humans, 4 AI)` -> e.g. `(2, 6)` or `(8, 0)`; also `func_00145108`'s clamp at 5 and the `D_0043D8F8` table | `be/beintnewrace` | High | The actual policy constant |
| 4 | Grow `D_00535B20` / `D_00534FE0` (6 x 0x1C) and every loop bound of 6 | `be/beintplayer` (`func_00145A98`, `func_00145B20`, `defaultCtrl`, `func_00146E98`), `be/belibrary` (`getRiderIndex`), `be/beintnetwork` (`func_0014EBF8`, `D_00534A88`) | High | Character/control per slot |
| 5 | `cAI::players[2]` and the host/guest logic in `InitPlayers`, `func_0014E9F8`, `func_0014EB08` (`+0x870 = -2` for remote) | `ai/ai`, `be/beintnetwork` | High | Needed for >2 humans; also decides which riders are remote |
| 6 | Online results/report schema (`…0`/`…1` tags) and the `cGameComm` sync of race setup | `dirtysock/tagsunk` `func_0025FD50`, `asm/156860.s` `cGameComm_syncGame` | High that it exists; server side unknown | Wire format assumes two humans |
| 7 | `cComputer* computers[5]` / `actors[5]` | `ai/ai` | Medium | 4 AI fits today; 6 AI would not |
| 8 | Memory: each `cPlayer`/`cComputer` is ~6.5 KB, cheap; but per-rider render/anim/shadow/VU budgets are elsewhere (not surveyed) | render/, animation/ | Low (not examined) | Possible hidden caps |
| 9 | HUD/radar per-rider arrays (`tRadarRiderInfo`, `tHUDRiderInfo`), FE results screens that enumerate riders | fe/ | Low (names only) | Likely fixed-size too |

## Open questions

- Where do the race-results and post-race UI (`cOVState_ONLINE_RACE_RESULTS`, `cBEPostRaceState`) size their rider arrays? Not checked.
- `D_0043E700[gameType]` 0x43-byte records and the `D_0043D950` 0x64-byte race rows: what are the three bytes `setGameMode` copies out?
- Does anything else write `+0x3C` (AI count) directly, e.g. the FE "AI riders" option? `D_00535BC8` has ~60 users across 20 units; only beintnewrace was read closely.
- Is there a per-rider cap in `cGame`/`cGameModeMan` (`main/gamemode`, 3 users of `D_00535BC8`) for score tables (`cmpScores/cmpTimes/cmpRanks` exist)?
- Rendering budget: shadow/VU/animation pools per rider were not examined.

## 2026-11-16 addendum (pairs_b agent, unverified by me)
- `cDebugMenuScreen_getMaxAIRiders` (func_0017D1B8, named in the names2 round) allows 5 AI riders, or 4 when the game path is 2. Another cap site to check when raising human-rider counts.

## 2026-12-05: six humans on the host (online round N2A; docs/online/RACE.md §11)

The PC build seats up to 6 humans in an online race (N humans + 6 - N AI); the PS2 build is unchanged
(byte-identical). The host's layout, and every PS2-era limit raised for it:

| Limit | PS2 | Host | Why |
|---|---|---|---|
| `cAI::Players` (`cAI::kMaxPlayers`, ai/ai.h) | 2 | 6 | one entry per human (change point 2 above); `Computers`, `Actors`, `MissionRiders` and the fields after them move 16 bytes on the host. `cAI` is polymorphic, so its host layout is clang's anyway; every user reads them by name (tools/port/offset_check.py), and gamestate.cpp's hand-written `cRace` view follows `kMaxPlayers` |
| `cFocusMan::Boxes` (`cFocusMan::kMaxBoxes`, ai/focusbox.h) | 6 | 12 | a box per human or mission rider and one per script camera in use: 6 humans made 7 boxes, and the 7th overwrote `LastUpdateTick` |
| `cReplay::Highlight[2]`, `Chapters[2]` | 2 | 2 | kept: `findPlayerId` gives the players past 2 no highlights on the host (the replay frames and the replay save format hold 2 too) |

- Change point 1 (the human-count policy): an online race takes its counts from the race descriptor. The Multi Play
  game mode's `iNumberAI = 4` (`cGMMPRaceHandler::init`) now gives way to the back end's count in a descriptor race
  (hook `race_mp_rules`), as it did for the 2003 network game. `cDebugMenuScreen_getMaxAIRiders` serves the debug
  front end only.
- Change point 3 (host / guest): unused online. A descriptor race keeps `bIsNetworkGame` 0, so the host / guest
  sites take their offline branch, and pc/net/race.cpp marks the local and remote riders (`race_players`). Slots 2-5
  get their inputs from the `race_player_input` hook (the app has two pads).
- `Riders[6]`, `Computers[5]`, `Actors[5]` stay: 6 riders at most, 5 AI at most.
