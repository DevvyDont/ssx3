<!-- Published copy of the working note port/CAREER.md (privacy-scrubbed and regenerated): do not edit it here. -->

# Conquer the Mountain on the host (round S0f, 2026-12-03)

The career mode (World Circuit internally, `kGAMEPATH_WORLDCIRCUIT`) on the i386 Linux host, fork c5c2b4a7 plus
debug-only patches (prints and the autopilot; nothing to land). **No crash in the career path: no src fix was
needed.** Free roam on Peak 1 streams the open mountain, events start from the world, the lodge opens and closes,
and the career save writes, loads at boot and resumes where it was made.

## Routes (real FE, pad frames; tools/.harness/flat/s0f_ctm_*.txt)

| Script | What it does |
|---|---|
| `s0f_ctm_route.txt` | `900 start, +120 down, +100 cross, +300 cross`: the main menu (Single Event, **Conquer The Mountain**, Multi Play, Previews, Online), then Select Character (Zoe). A new career loads (cGameLoadStateConquer) and rides from about pad frame 1,750 (1x) or 2,460 (4x, more load frames). No profile or lodge screen comes before the world. |
| `s0f_ctm_save.txt` | the route, Triangle twice for the first-time Message Center FAQ (pf ~5,560-6,080), then pause, Options, `up` (Save game, the last item), slot 1, the keyboard's default "PLAYER1" and Done: "Save complete." |
| `s0f_ctm_lodge.txt` | **with a loaded career** (see below): the route, then Cross on the lodge prompt (2,400), Return to Game (8,700), "Save progress?" No (`down`, Cross). |
| `s0f_ctm_transport_snowjam.txt` | pause, Transport, Peak 1, Race, Snow Jam, "Transport to this area now?" Yes. |
| `s0f_ctm_quit.txt` | pause, `up` (Quit), Yes, "Save progress before quitting?" No: the title screen. |

Menus seen: the pause menu is Return, Transport, Session, Messages, Audio, Options, Quit. Transport: Select Peak
(Peak 3 and 2 locked, Peak 1, All Mountain = the completion stats), then Select Peak Goal (Race, Freestyle, Freeride,
Earnings), then the goal's events (Race: Snow Jam, Metro-City, Happiness, Peak 1 Race). Session: Top of run, Session
points 2-6, Bottom of run, each with "Session this area?". Options: HUD, Camera 1 / 2, three volumes, DJ speech,
Arcade SFX, Save game. The lodge (Lodge - Peak 1): Return to Game, Equip Gear, Buy Gear, Buy Attributes, Rider
Details, Music, Save Game, Quit.

## The game flow in the career (`cGame::setState`, [gstate] log)

- Start: TrackStart (10) -> EventStart (1) -> PreEvent (2) -> Gate (3) -> Riding (4). A loaded career goes
  TrackStart -> Riding.
- **A new location while riding** (the mountain's runs: the mid station, Metro-City, the bottom): SectionLoad (11)
  -> TrackStart (10) -> Riding (4), from `cSectionMan::preLoadMode` (`setPreloadState(10)`). The rider keeps riding
  through it (1,300 pad frames at most, about 22 s): this is the no-loading-screen streaming.
- **An event from the world**: riding into a start gate (The Junction, Super Pipe heat 1) gives EventStart ->
  PreEvent (cOVState_HEAT_PREEVENT, Cross to continue). A Big Challenge offer (cOVState_BIGCHALLENGE_START, "Brash
  Bash 1" in Metro-City) was accepted and ridden: Finishline (5) -> PostEvent (7) -> UserSelect (14, flag 2), which
  forces the Transport overlay (no Previous).
- **Transport** (pause): UserSelect (14) -> SectionLoad -> TrackStart -> Riding at the chosen area.
- **The lodge**: a loaded career starts at the Peak 1 lodge door, (-65782, 33404, -212604). With no input the rider
  stops (motion state 3), the game enters UserSelect (14) and opens cOVState_ENTERLODGE ("Would you like to enter
  the lodge?", Yes default). Yes: End (6) -> TrackStart (10), the FE lodge state (`cRealFE_mStartState` 0x27,
  `gInLodge`). Return to Game -> "Save progress?" -> cGameLoadStateOutLodge -> TrackStart -> Riding at the door
  (about 30 frames). The same stop at the door then offers the lodge again. A new career starts at the top of the
  peak, (-30429, 27501, -197320), away from the lodge.
- **Quit** (pause): End (6), cGame_purge, the title screen.

## World streaming counters (debug patch zz_dbg_wc, every 600 `cWorldCache::updatePages` calls)

Peak 1 has 159 hull pages. The world cache's block pools are 2 x 16 KB, 0 x 32 KB and 53 x 128 KB
(`cWorldBlockAllocator`; `getFreeBlock` has no empty check, so a pool that runs dry is a crash). The heap is 48 MB.

| Run | Pad frames | Loads | Purges | Submits | No room | 128 KB low | 16 KB low | Heap free low |
|---|---|---|---|---|---|---|---|---|
| f4 (new career, free roam top to bottom, 4x) | 2,460-53,120 | 53 | 47 | 22,737 | 0 | 4 of 53 | 0 of 2 | 32.5 MB |
| f7 (loaded career, 4x) | 1,527-77,366 | 43 | 37 | 16,597 | 0 | 4 of 53 | 0 of 2 | 33.0 MB |
| f8 (loaded career, an event, 4x) | 1,528-57,903 | 32 | 24 | 12,087 | 0 | 4 of 53 | 1 of 2 | 30.5 MB |

- At any moment 6 to 14 pages are active and 4 to 8 section arenas exist; nothing stays Queued or Loading.
- "No room" (`addBxStreamDataTest` returning kStreamNoRoom) never happened.
- The 16 KB pool reaches 0 free in every long run but is never asked for a block while empty (no "OUT OF" line).
  On a PS2 it is the same pool: a watch item, not a host bug.
- The heap's free low settles at 30.5-33 MB; after the first few minutes it does not fall further.

## Runs (all Linux, no crash in any)

- m3 (1x): the first free-roam frame (scratch career/fr/m3/frame_002000.png: HUD 0/44 flakes, $0), then the mid
  station location change at pf 3,046 while riding, to pf 6,000.
- f4 (new career, autopilot, triangle on idle): 7.7 min of free roam (pf 2,460-30,115), 5 location changes, the peak
  bottom, Metro-City at night; then rode into The Junction (Super Pipe) and stopped at its PreEvent (the idle press
  was Triangle).
- f5: the same to a Big Challenge, accepted and finished; then the forced Transport overlay.
- f7 (loaded career, Cross on idle): 6.8 min of free roam, then a Big Challenge that the autopilot never starts
  (the rider waits in motion state 3), failing every 2,881 frames for 14 min of game time; no fault.
- s1 / s2: the save and its load (above); lodge runs l2-l6; quit q3; transport p6.
- f9 (loaded career, Triangle on idle): 6.9 min of free roam (pf 1,522-26,274), 3 location changes, then rode into
  The Junction again.
- Not reached by the autopilot: one continuous 10-minute free roam. The mountain is dense with event gates and Big
  Challenge triggers, so after 6-8 minutes the autopilot always enters one. The pad-script teleports (Session, every
  7,000 frames) went wrong when an overlay was already open.

## Career persistence (P9's folder card, SSX3_SAVE_DIR in scratch)

- The career save is `BASLUS-20772-GAM0001` (39,777 bytes, with icon.sys and ssx1.ico), as P9's profile save.
- The FE autoloads it at boot ([mc] reads of GAM0001 before the title).
- A loaded career resumes at the lodge door with no intro events, and the first-time FAQ popup is gone. Two saves
  made 4,500 frames apart differ in 4 bytes: 15,916 (1 -> 0), 18,682 (0 -> 2) and the checksum.

## Collectibles' counts (2026-12-20)

The HUD's and the Mountain map's collectibles counts read each location's collect record count (cTotalCollected,
be/beintmission.cpp's getCurrentCollect*), which `cBEMissionInterface::setBit` sets from the record's 64 found bits.
PC builds up to 0.9.6 never stored it (clang -O2 deleted the counting loop: O2.md 3.6b), so every count read 0
while the bits worked (a found collectible stays gone). Fixed with EE_SLLV (include/eeasm.h); older saves get their
counts back when the profile loads (pc/quirks.cpp `save_collect_recount`, logged as "[quirk] profile N: ...").

## Debug aids (scratch only, never landed)

- `zz_dbg_wc` (worldcache.cpp): the [wc] line above.
- The autopilot (zz_dbg_rider_log + host input.c, S0c's): adds a stuck escape (when z has not dropped 400 units
  in 600 ticks, steer down the fall line, the ground normal's heading, for 600 ticks), `SSX3_AUTO_X=hex` (press that
  button every 120 frames while the rider has not updated for 180 frames), `SSX3_AUTO_X2` (alternate button), and
  `SSX3_LODGE_AT=frame` (opens overlay 31 once). The autopilot's stick moves menu cursors under in-world prompts, so
  prompt routes run without it.

## Corrupt-save hang (SAVE.md's open item): fixed, patch CA_01

Repro: SAVE.md's partial card (SET0001 with only icon.sys), boot, Cross at pad frame 700. The popup is the
manager's kPOP_CORRUPT (type 12). Continue (button 0) runs `cFEMemCard::onPopupEvent`: cancel, state kCHECKING,
then `notifyK1D8700`, which on an auto-load screen acknowledges the device state to the manager with
`*(int*)(mp + 0x440) = mAutoLoadOn` and exits. 0x440 is cMCOverlayManager::mCurrDeviceStateAck in retail; the host
puts the vptr at 0, so the member sits at 0x444 and the write hit the member before it. The manager kept waiting for
the ack (state 37) and the FE showed the "!" load animation forever. offset_check missed it: `mp` is a `char*` from
`cSSXApp_getMCManager` (a `void*`), so no class binds.

- **CA_01_hang_mcmanager_ack_offset.patch** (src/fe/fememcardcallbacks.cpp): `((cMCOverlayManager*)mp)->
  mCurrDeviceStateAck = self->mAutoLoadOn;`. After it, Continue goes on to the title and the main menu.
- **CA_02_pun_mcmanager_selected_device.patch** (src/fe/fememcard.cpp): the same pun on mSelectedDevice
  (retail 0x428, host 0x42C) in `cFEStateMemCard_callbackConfirmFormat` (an unformatted card's popup text; the folder
  card never reaches it).
- Both: hcmp1 identical (sections and symbols), readability unchanged (4/5 and 4/5), offset_check on the two files
  1 -> 0 sites.
- The pattern: `char*` / `void*` results of `cSSXApp_getMCManager` indexed by retail offsets. A grep of the units that
  call it found only these two.

## Open

- Round GS1 (2026-12-21) reuses the Big Challenge's sit (cRider::initForMission: kGS_Sit, the get-up
  kAID_SitToCruiseFwd) for the sit-down start of every Free Ride and of Tricky's / SSX (2000)'s Untracked and the
  Trick Tutorial (RIDER.md "The sit-down start"); the career's own starts, offline and online, are unchanged.
- Peaks 2 and 3: locked in a new career (a pass per peak goal). No debug unlock looked for yet.
- One continuous 10-minute free roam (see Runs): needs an autopilot that handles PreEvent / Big Challenge prompts,
  or a way to keep it off event gates.
- offset_check misses raw offsets on a static helper's `char*` parameter (CA_01's site) and did not visit
  cFEStateMemCard_callbackConfirmFormat's body (CA_02's site): reported to the coordinator.

## Windows (hidden D3D11, SSX3_AUDIO=null, win32 build of the same tree)

- w1: the save route (s0f_ctm_save.txt) to "Save complete": GAM0001, 39,777 bytes; clean exit through SSX3_CTL.
- w2: that card loaded at boot; CTM resumes at the lodge door (TrackStart -> Riding at pf 1,486), stops, UserSelect
  (14) and the lodge prompt at pf 2,116, as on Linux.
