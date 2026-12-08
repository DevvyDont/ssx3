<!-- Published copy of the working note port/MODES.md (privacy-scrubbed and regenerated): do not edit it here. -->

# Game modes on the host: split screen, the freestyle events, peaks 2 and 3 (round S0g, 2026-12-03)

Round S0g checked the modes that S0-S0f had not reached. It ran on the i386 Linux host and the hidden Windows D3D11
host, from fork 076abb74 / ece85b04, with debug-only patches (prints and the autopilot; nothing to land). Read with
RACE.md (the race lifecycle), CAREER.md (the career flow) and INPUT.md (pad scripts).

**One crash, fixed:** Give Up in a career event (patch GP_01, landed as fork ece85b04; below). Nothing else faulted:
Multi Play, the four Peak 1 freestyle events, and races on Peaks 2 and 3 all ran to their results screens.

## Multi Play (2 players, split screen)

### Route

The route is scratch `gp/route_mp3.txt`. Pad frames are at 1x; the same frames work at 4x.

```
p2:0:0, 900 start, +120 down, +100 down, +100 cross        main menu > Multi Play (p2:0:0 connects pad 2)
1400 cross, 2100 cross                                      Player 1 Select Character (Zoe), Setup > Continue
p2: 2600 right, 2750 cross, 3300 cross                      Player 2 Select Character (Moby), Setup > Continue
3800 cross, 4100 cross, 4400 cross                          Select Peak (Peak 1), Select Mode (Race), Snow Jam
4800 cross, p2: 4900 cross                                  Bragging Rights: each player's Continue
6700 cross                                                  PreEvent "Snow Jam - Race / Multi Play"
```

- **Bragging Rights.** Each player can give the other an advantage: head start, full boost, fast recovery, no
  ubertricks, leaky adrenaline, or a level-1 character. Each player confirms with their own Cross.
- **The race.** It has 6 riders: Zoe (PLAYER 1), Moby (PLAYER 2) and 4 AI. The autopilot drives both human riders
  (`SSX3_AUTO=300`).
- **Linux, mp7 (4x).** Riding starts at pad frame 6,882. Player 2 finishes first, player 1 at 18,228. Then
  Finishline (5), PostEvent (7) with the top times (PLAYER 2 03:02, PLAYER 1 03:09), and the replay loop to pad frame
  49,000. No fault.
- **Windows, wmp1 (hidden, 4x).** The same states at the same frames, and a clean exit through `SSX3_CTL`.

### What the 2-player path does differently

- **Views.**
  - `cGameViewMan` (main/gameviewman.h) makes one `cCamera` per human. `m_uiNumView` is 2 in states 3-5 (Gate,
    Riding, Finishline) and 1 otherwise, so the PreEvent and PostEvent overlays are full screen.
  - The frame dump shows two views side by side, each 320 x 448: view 0 at x 0, view 1 at x 320. One player has one
    640 x 448 view.
  - Each view is drawn twice: the sky box with near 1, then the world with near 30. Far is 20,000 (Snow Jam).
  - The FOV is 0.7539 in both modes. The vertical FOV is therefore kept, and each half has half the horizontal view.
  - 706-801 draw records per frame, against 541 for one player.
- **HUD.** Each half draws its own HUD: place (3RD/6, 2ND/6), boost meter, speed and score. A single race clock sits
  at the top centre. `cOVStateHUD2P` is the 2-player HUD state.
- **Renderer** (RENDERER3D.md §1). `RenderModel` gets flags 0x400, not 0xC00, and only view 0 refreshes the patch
  cache. On the host both views render with no visible fault (gp/fr/mp7/frame_009600.png).
- **Streaming.** `cWorldView` keeps two viewer slots (docs/subsystems/streaming.md, "two viewers"), one per human.
  - mp7's world cache: 46 loads and 38 purges in one Snow Jam race, 8 pages active, no "no room", and the 128 KB
    pool low at 4 of 53.
  - A one-player Peak 2 race (p2r) had 29 loads and 21 purges.
- **Input.** Pad 2 drives Player 2's character screens and their Bragging Rights column. Pad 1 drives the rest (peak,
  mode, event, PreEvent). Pad scripts address pad 2 with `p2:` (INPUT.md). A `p2:0:0` entry connects pad 2 at boot,
  which enables Multi Play.
- **For online.** The game's split screen is 2 local riders, each with a camera and a streaming viewer. A client
  with one local human uses the 1-view path. The 6-rider race, the rider table and the results screens are the same
  in both modes.

## Freestyle events (Single Event, Peak 1)

Route: scratch `gp/route_se_free.txt`, then `k` downs on Select Event, Cross, and Cross on "My Rules". The PreEvent
Cross comes through `SSX3_REL="2,1,120,6,4000"` (see Debug aids).

Select Event, Freestyle, Peak 1: R&B (Slopestyle), Crow's Nest (Big Air), The Junction (Super Pipe), Happiness Jam.
"My Rules" is the toggle screen before the event: full boost, unlimited boost, no boost, no uber tricks, no uber
rails, no point icons, leaky adrenaline.

| Event | Run | Riding to Finishline (pad frames, 4x) | Zoe (autopilot) | AI scores |
|---|---|---|---|---|
| R&B - Slopestyle | se2 | 3,832-13,760 | 5,195 | 36,520-243,360 |
| Crow's Nest - Big Air | ev1 | 4,109-5,980 | 1,160 | 5,200-60,260 |
| The Junction - Super Pipe | ev2 | 4,100-5,196 | 0 | 20,800-160,720 |
| Happiness - Jam | ev3 | 3,941-15,697 | 2,810 | Mac 59,447 (a 2-rider jam) |

- Each event ends with Finishline, PostEvent ("Single Event Results", then Next event / Restart / Replay / Records /
  Quit) and the replay loop. No fault.
- The scores are non-negative and ranked. The autopilot does few tricks: no handplants, and none in the pipe. So
  these runs show the scoring path works, not that the values are right. RIDER.md has no trick-score numbers to
  compare against.

## Peaks 2 and 3

**The game's own unlock is the cheat `biggerthank7`.**

- Where it is entered: main menu > Options (Square) > Enter Cheat, on the on-screen keyboard.
- What it does: `applyCheatCode` (fe/festatelegal.cpp) lower-cases the text and compares `GetHashValue32` with a
  list. "biggerthank7" hashes to 0x4B1FF67, whose branch calls `cBEEconInterface_getPeakPass(gear, 0, i, 1, 1)` and
  `(.., 2, 1)` for characters 0-9: the passes for Peak 2 and Peak 3. 0x82DE683 is the same for peak index 1 only.
- What changes: Single Event's Select Peak then shows Peak 2 and Peak 3 with no locks. No save was edited.
- The other codes in the list (hashes we matched, without running them):
  - 0x61F9F02 = "djsuperstar" (songs)
  - 0x5B65653 = "postnobills" (posters)
  - 0xA0CF7C4 = "gotitgotitneedit" (trading cards)
  - 0xB5D8914 = "naturalconcept" (concept art)
  - 0xBCF3974 = "graphicdelight" (boards)

The keyboard is scripted with scratch `gp/kbd.py WORD START STEP`, which prints pad-script entries. The cursor starts
on `q`. It moves by key index: row 0 is `~ 1..0 - = Back`, row 1 `Tab q..p [ ] \`, row 2 `Caps a..l ; " Done`, row 3
`Shift z..m < > ? up`, and a column keeps its index between rows. `@` in WORD means Done. The full route is
`gp/route_cheat.txt`: Options at 1100, Enter Cheat (down x5, Cross at 1950), the typing from pad frame 2300 at 20
frames per key, and Done at 3460.

| Peak | Event (the first race) | Run | Riding to Finishline (4x) | Zoe | Result |
|---|---|---|---|---|---|
| Peak 2 | Ruthless Ridge - Race | p2r | 6,925-19,044 | 03:21 (5th of the top 5) | clean |
| Peak 3 | Gravitude - Race | p3r | 6,998-19,071 | 03:21 | clean |

## Give Up in a career event (the play-test crash): fixed

- **Repro (Linux, then Windows).** CTM, then Transport > Peak 1 > Race > Snow Jam. Ride into the race gate
  (`SSX3_GOTO=-129500,13600`). At the PreEvent "Snow Jam - Race / Qualifier", press Cross. Then pause > Give Up
  (`up` from the top) > Yes (`up`, Cross). The process takes SIGSEGV in `cRider::quitEvent`, called from
  `cOVTemplate_Dialog_onWidgetEvent`, case 5.
- **Cause.** The call `cRider_quitEvent(Rider_D5A8())` built the rider pointer from char-pad structs: Game->AI
  (+0xC), +0x40 (retail `cAI::Players[0]`), then +0x18 (g++ 2.95's pointer to cPlayer's virtual base, cRider). On the
  host, cAI's vptr at 0 moves Players to 0x44, and clang lays the virtual base out differently. The result was not a
  rider.
- **Fix: GP_01.** `SSXApp->Game->AI->Players[0]->quitEvent();`, a member call through the virtual base, written as
  case 4's `putAtStartpoint`. The pun structs and the C binding are gone.
  - The PS2 object is identical (hcmp1).
  - Readability is 4/5 before and after.
  - offset_check missed the site: char-pad structs reached from a char* Game.
- **After the fix.** Finishline, then PostEvent with "Qualifier Results", Zoe DNF and Transport / Restart / Replay /
  Records / Quit, then the replay loop. Linux gu9 and Windows wgu1 behave the same.
- **The career race pause menu** is Return, Restart, Messages, Audio, Options, Give Up. A Single Event race's has
  no Give Up: it is Return, Restart, Audio, Options, Quit.
  - Restart (rs1) gives EventStart (flag 2), PreEvent, then a ride to the finish.
  - Options (op1) shows HUD, cameras and volumes, with Save game greyed.
  - Messages (the Message Center folders) and Audio (Radio BIG, Mountain Ambience, playlists) open and close (ma1).
  - None of these faulted.

## Debug aids (scratch only, never landed)

- **host input.c.**
  - `DbgAuto` is per player: `gDbgAutoLx[2]` and the rest.
  - `SSX3_AUTO_LOG=1` logs the autopilot's changes.
  - `SSX3_REL="STATE,K,OFF,LEN,HEX[,LX];..."` gives player 1 the buttons HEX (and stick LX) for LEN frames, OFF
    frames after the game's K-th entry into STATE (`cGame::setState`, reported through `DbgOnState` by the
    zz_dbg_gstate hook). This makes in-game prompts independent of load times, which vary from run to run.
- **zz_dbg_rider_log.**
  - The autopilot drives every human rider (mAIIndex 0 / 1).
  - `SSX3_GOTO=x,y[,n]` steers rider 0 toward (x, y) after the n-th entry into Riding (default 2, after a Transport),
    until the next EventStart. The Snow Jam race gate after a Transport is (-129500, 13600).
  - `SSX3_AUTO_AFTER=STATE,K` keeps the autopilot off until then. Its stick would otherwise move the pause menus'
    cursors.
- **zz_dbg_wc.** `[wc16]` lines list each arena on the 16 KB pool: section, blocks, bytes used, padding.
- An open-loop steer (fixed stick frames after the Transport) reached the Snow Jam gate in 2 of 5 runs. The paths
  diverge after a jump about 400 frames in, so routes into the world need the closed-loop GOTO.

## Free roam on Peaks 2 and 3 (career)

The cheat also opens Peaks 2 and 3 in the career's Transport list (no lock icons).

**Route.** The runs start from S0f's loaded career save; a new career start hangs, see below. Then:
- `gp/route_cheat_ctm.txt`: the cheat, then Conquer the Mountain at 1x pad frames;
- `SSX3_REL` from `gp/rel_tp_peak2.txt` / `rel_tp_peak3.txt`: pause > Transport > Peak 2 (`up`) or Peak 3 (`up` x2) >
  Race > the first event > Yes;
- `SSX3_AUTO=300 SSX3_AUTO_AFTER=4,2`: the autopilot after the Transport.

**fp2 / fp3** (Linux, 4x, 400 s each):
- The Transport goes 14 -> 11 -> 10, then EventStart / PreEvent / Gate / Riding within 5 frames.
- Free roam then runs to pad frame ~80,000:
  - fp2 changes location twice (11 -> 10 -> 4 at 20,234 and 22,933);
  - fp3 changes location twice, then rides into an event (EventStart at 30,568).
- No fault. Peak 3 at night: gp/fr/fp3/frame_025200.png.
- World cache: 36-43 loads, 28-35 purges, no "no room".

## The 16 KB block pool (CAREER.md's watch item): the game's own sizing

**The pool is the game's own data.**
- The world memory manager's three pools come from retail data:
  `cWorldMemoryMan_m_BlockMemType = {0, 2, 0x4000}, {1, 0, 0x8000}, {2, 0x35, 0x20000}`.
- `cWorldView::update` hands pool 0 (2 x 16 KB) only to the sky sections (names ASKY..ESKY). Every other section
  gets pool 2.

**What the host uses** (`[wc16]` in fp2):
- Every sky arena takes 1 block, with 15,388 bytes used and 12 of padding: ASKY (section 10) and DSKY (section 34).
- The pool reaches 0 free exactly when two sky sections are resident at once, the old peak's sky and the new one
  (`cSectionMan::skySwap` unloads the others).
- So 2 blocks is one sky per peak transition, by design, with about 1 KB to spare per block.

**What is not proven.** Retail data loaded byte for byte would use the same 15,388 bytes on the PS2. The PS2 figure
was not measured.

## Hang: a new career with movies off (for M1)

- At fork ece85b04 (M1's movies), a new Conquer the Mountain with `SSX3_MOVIES=0` hangs at TrackStart.
- The backtrace: `cGFTrackStartState_gainFocus` -> `cSSXScriptEngine_PlayNISList` -> `tNISList_Play` ->
  `cVidEngine_PlayVideo` -> `cMoviePlayer_asyncPlay` -> `RCMP_AV_PLAYER_GetFirstFrame` -> ... -> `SYNCTASK_run`.
- Reported to the coordinator. M1 found an unrelocated file-name pointer in hostdata (M1_04).
- All S0g run scripts pin `SSX3_MOVIES=0`. With movies on, the boot movies push every FE pad-script route about
  4,800 frames later.

## Softlock: Transport from an event's results (the play-test report): fixed in a draft

- **Repro.** S0f's loaded career, then the Snow Jam race event. Give Up (or any finish), then Cross on "Transport" in
  the results. That gives UserSelect (14, flag 2), the forced Transport. Then Peak 1 > Freeride > Green Station > Yes.
- **Symptom.** The game stays in state 14, showing the Snow Jam gate with the free-roam HUD, and the pad does
  nothing. This is scratch `gp/rel_sl3.txt`.
- **What the debug log shows.** `[us]` (zz_dbg_us) shows `cGFUserSelectState` in US_WAITOVERLAY, mode 2 (Transport),
  with mOverlayDone 0 forever. mNextLocation does change, 23 -> 17.
- **Cause.** The host draft `cUITemplate_MAP_onWidgetEvent` wrote `*(int*)(st + 0x8) = 1`. 0x8 is retail
  cGameState::mOverlayDone. On the host the vptr is at 0, so mOverlayDone is at 0xC, and 0x8 is mStartupFlag.
  `st + 0x18` (mNextLocation) is the same on both builds, because the base is 0x10 on both.
- **Why only after an event.** A pause-menu Transport (mode 1) sets mOverlayDone itself in `gainFocus`, which hid
  the bug.
- **Fix.** The draft's four sites now go through `cGame` / `cGFUserSelectState` members, with `#include
  "main/game.h"`; the original is kept as `.s0g.orig`. After it, Yes runs the transport NIS, then SectionLoad,
  TrackStart and Riding at Green Station, on Linux (sl9) and Windows (wsl1).
- **Tool gap.** offset_check --drafts does not see `(char*)SSXApp + 0x84` chains.
- **TL_04** (popToState's mpNext, fork 12404ad4) is a separate fix. It did not clear this softlock.

## GP_03: the speed-boost x/0 (RIDER.md open item)

- **What changed.** eefpu.h gains `DIVF_EXPR(a, b)`. On the PS2 build it expands to the plain `((a) / (b))`
  expression, so the code cannot move. On the host it calls `DivF`.
- **Sites.** boardwakefx.cpp's three speed-boost divisions use it:
  - `invMaxD` in `cSpeedBoostFX_UpdateSpeedBoostTrail`;
  - `k = 1 / ((n-1)^2)` and `trailFrac = acc / len` in `cSpeedBoostFX_render`.
- **PS2 check.** hcmp1: boardwakefx.cpp and computer.cpp are identical. Readability is 5/5 for both functions.
- **Host check.** An `SSX3_FPTRAP=1` Snow Jam race with Square held has no cSpeedBoostFX sites (R1 had 4,278 traps).
- **What still traps** (25 sites): particle emitter setup and bound box, audio 3D pan (cSSXAudio_Calc3DPos,
  cCrowdInstance_Update, cBankMonitorInstance_Update3D), and a few in the gfx back ends (RenderIndexedTriList,
  drawTriangle, Edge, Vec4Sub, cHUDFX getAnimPercent).

## Not done

- **Big Challenges.** None run this round. S0f finished one (Brash Bash 1).
- **The AI reset loop near the finish** (RIDER.md): not investigated.
  - `cComputer::isFarAhead` compares a rival's distance with `mRubberBandAhead` (32,500-50,000 by difficulty;
    computer.cpp:54-140). That range is the same order as the gaps at which the loop was seen (44,000-78,000 units).
  - No caller of isFarAhead was found in the split, by name or by jal address. It may be reached through a vtable.
  - Next step: log `isFarAhead` and the reset reason in a far-behind race.
- **Audio 3D-pan 0/0 sites, handplants and rails.** Not reached.

## The play-test crash: backtracking into an unloaded section with spectral (C1 / C2: not reproduced; overrun guarded)

Happiness free ride to the bottom (past the streaming transition that unloads Happiness), then the console's
`spectral` (unlimited boost) to ride back up; off the map in the unloaded zone the game crashes: an access violation
executing address 0. The PS2 does not crash there: it soft-locks in an endless out-of-bounds respawn. It needs
spectral (impossible in normal play).

**The fault, decoded** (the play-test log: fork 16bfaa43, play's build; symbolized with a rebuild of that revision,
whose game code has the same addresses):
- The object of the failing virtual call is 0x00419BF4. That is a code address: the return address of
  `cAirPredictor_simStep`'s call to `cBXNash_staticObjectIntersect1` (airpredictor.cpp:300). The bytes there are
  `D9 5C 24 20` (`fstp [esp+0x20]`), which read as a vptr give 0x20245CD9: the user's eax. The slot read from that
  "vtable" went through the EE mirror emulation (`[hw] mirror page 0x20245000 1 / 0`, the real page 0x00245000) and
  gave 0, hence the call to 0.
- ebp was 0x01065100, an arena address. The game and host code are built -O0 with ebp frames, so either a stack frame
  was overwritten (the saved ebp / esi of a frame under `staticObjectIntersect1`, whose 128-hit array, 16 KB, sits on
  the stack), or the failing instruction is in an optimised library: its address in the user's build (0x0090DAD6, the
  mirror read; 0x0090DAE6 on the stack) lies past the game and host code, in the libraries. That build was a host-only
  build of a working tree we no longer have (play.sh), so those two addresses cannot be symbolized.
- The chain on the stack: cWipeoutControl_update -> cWipeoutMotion_stepAirMotion -> cWipeoutControl_updateAir ->
  cAirPredictor_updateFlightPath -> cAirPredictor_simStep. So the rider was tumbling (a wipeout) in the air, and the
  predictor was in its static-object stage: `updateFlightPath` switches to kSS_SimCheckObjects (state 2) only after
  60 s of predicted flight with no terrain hit, that is, over the void.

**What C1 ran** (Linux 4x and hidden Windows; debug FE free ride on Happiness with the S0g autopilot; scratch aids in
`c1/w/host/plat/cheats.cpp`: `warp`, `wipeout`, `uphill`, `ground`, `groundgrid`, `staticq`, `staticgrid`, `ptrs`):
- **The unload is real.** At about pad frame 6,370 the rider passes (-48476, 38136, -207265): SectionLoad (11), then
  TrackStart / Riding about 670 frames later. A terrain map (`groundgrid`, getGroundHeight on a 1,000-unit grid)
  before and after: the top of Happiness, about x > -36000 for y 24000-40000 (most of it x > -30000 near the start),
  has no terrain any more, so the void is there. New terrain appeared lower down, west of -62000.
- **Riding back up by script failed.** The autopilot with boost held circles on the steep slope above the lodge
  approach. `warp` (cRider::transport) to the start area triggers a SectionLoad within 15 frames, a world-script
  section trigger, so Happiness comes back. A warp into the void elsewhere does not.
- **The void with a wipeout reaches the crash's code path, without a crash.** `warp -28000 34000 -195000` then
  `wipeout` (cRider::flagEventWipeout) puts the rider in wipeout air motion over the void. The predictor reaches
  state 2 and `staticObjectIntersect1` runs, with two large instances of section 0x21 (loaded at the transition) in
  the query boxes. The game then resets the rider onto loaded terrain (-33111, 27676), so no respawn loop. Same on
  Windows. The PS2's endless respawn needs a reset point inside the void, which C1 did not find.
- **Static queries over the whole area** (`staticgrid`: vertical and sloped segments, 1,000-unit grid, before and
  after the unload): about 19,000 queries on Linux and 6,000 on Windows, at most 10 hits per query (the buffer holds
  128), no crash. The two instances met in the void's queries belong to a loaded section (resolved at the transition,
  never unresolved), so no stale nash node was seen there.
- **A build with every local pattern-initialised** (`-ftrivial-auto-var-init=pattern`, through a clang wrapper on
  PATH): the void, wipeout and grid runs, no crash. So no uninitialised pointer local is used on the paths ridden.
- **A real host / PS2 difference in the same function, probably not the crash** (SSX3_FPTRAP=1): `simStep`'s
  `vu0Normalize_3200(CurSimVel)` with a zero velocity divides by zero (airpredictor.cpp:82, the #else fallback). The
  host gets NaN and the sub-step loop's exit test (`speed * 0.99 > dot(uPrevVel, vel)`) is never true, so that step
  runs 270000 / TerminalVel ticks (81). The EE's `vrsqrt` gives +max, so the vector is 0 and the loop stops after one
  tick. It happens once per normal ride too (a launch from rest), so fixing it changes ordinary rides. Not done.

**Not explained:** which code read 0x00419BF4 as an object. The intersect path under `staticObjectIntersect1`
(StaticObjectCallback_intersectinstance, intersect_instanceIntersect) is matched C. It copies every mesh hit into the
caller's buffer with no cap (also on the PS2), so a hit overrun of the 128 records would write over the saved
registers and then the return address, as the user's registers suggest. The rides here never came close (10 hits).
Next steps: the user's exact route (a ride, not a warp: video or a save near the transition), or a hidden Windows
run with a guard page under `staticObjectIntersect1`'s hits; `SSX3_FPTRAP=1` on the user's route.

**Round C2 (second pass): the NaN lead tested, the hit writers guarded, crash dumps** (fork d2e1c80b; patches
C2_01-03; scratch aids in `c2/w/host/plat/cheats.cpp`: `nanq`, `nangrid`, `capgrid`, `stop`, `wipeout`, `crashtest`):
- **The NaN lead does not hold.** A probe called cBXNash::staticObjectIntersect with a 65,536-record heap buffer at
  7,566 points over the whole Happiness area, before and after the unload. Queries with NaN ends (both ends, or the end
  only) and queries with one end at -Inf got 0 hits; vertical drops got at most 9. Why:
  - The world-space overlap tests (StaticObjectCallback_intersectinstance, TerrainCallback, cOverlapList) accept an
    object only when the comparisons are true (`boxMax > min && ...`), so a NaN box meets nothing. With one NaN end,
    the host's min / max puts the box on the finite end.
  - simStep's zero-velocity normalise makes only `uPrevVel` NaN. The position and velocity stay finite (simOneTick
    adds gravity), so the query is finite too; only the sub-step count changes.
- **What can overflow, on the PS2 too:**
  - `cWorldIntersectType::IsMeshInt` writes one record per hit face and has no capacity: its two callers pass one as a
    fifth argument (On Tour's `num`), which it never reads.
  - `intersect_instanceIntersect` gives it a 64-record local array, then copies the hits into its caller's array
    without checking the room it was given.
  - The terrain patch writers (`TerrainCallback_intersectpatch`, `cOverlapList_terrainIntersect`) do not check either.
  - Bounded: IsBoxInt (at most 2 hits) and the IsSphTreeInt forms (at most 1).

  The callers' arrays hold 128 records in staticObjectIntersect1 (16 KB on the stack, then its saved registers, its
  return into simStep, and simStep's frame with the query object) and 64 in terrainIntersect1. That fits the user's
  registers: ebp held an arena address, the kind of pointer a hit record carries (Inst, Patch, SphTree).
- **The guard (C2_02, host only).** Each of the four writers stops at its caller's capacity (`#ifdef HOST`).
  IsMeshInt gets a host-only `cap` parameter: the value its callers already pass. HostHitArrayFull
  (host/plat/hostlog.c) logs `[guard] <writer>: the hit array is full ...` once per writer.
  - The forced test (`capgrid`): vertical static and terrain queries at 945 points, each with CAP records of room and a
    0xA5 pattern after them. HEAD wrote past the room in 35 static and 15 terrain queries at cap 1 (57 / 24 records),
    and in every query that hit (74 / 192) at cap 0. The guarded build wrote past it in none.
  - At cap 64 the hit counts match HEAD on Linux and Windows, so the new parameter arrives.
  - Ordinary play never triggers the guard: the largest count seen was 9.
- **The normalise (C2_01).** simStep's `vu0Normalize_3200` host branch is now vu0.h's Vec4Normalize: R1_02's form,
  where vrsqrt(0) is +max, so a zero vector gives 0.
  - It occurs once per launch from rest (the free ride's drop-in: vel0 0, SimState 0). The first step now takes 1
    sub-step instead of 81, as on the PS2. A rider falling straight at terminal velocity takes 81 on both.
  - The classic gate is identical (3,000 ticks): no re-baseline.
  - Happiness free ride, 8,434 logged ticks: two HEAD runs are byte-identical. The fix differs at 4 ticks, in the
    second decimal of the speed (tick 109: 3061.35 vs 3061.36), never in position or motion state.
- **The FPTRAP sweep** (SSX3_FPTRAP=1, Linux lockstep, HEAD, 420 s each): the real FE into Snow Jam, the debug FE's
  Race tracks 0-4 (k presses of right on the Track row; 0 Snow Jam, 1 Metro City; 2-4 ridden with Snow Jam's pad
  script), and the Happiness free ride.

  | site (caller) | traps | routes | what | status |
  |---|---|---|---|---|
  | vu0Normalize_3200 (cAirPredictor_simStep) | 10 | FE, free | sim: 81 sub-steps, not 1 | fixed (C2_01); 0 after |
  | cRigidBody_updateImplicit's Vec4Scale (a) | 2 | track 4 | sim: a roller's new momentum | open |
  | cRenderStateMan_calculatePatchColour (b) | 119,297 | all races | render: x / 0 | open: eefpu.h DivF? |
  | cHUDFX_C3F8::getAnimPercent (cOVStateHUD1P_onRender2D) | 17,752 | track 2 | HUD | open |
  | Trail_66B8 Vec4Add (cSpeedBoostFX), boardwakefx Vec4Sub | 6 | 0, 1, 2, 4 | FX | open |
  | tParticleEmitter_init / calcBoundBox | 8,792 / 2,000 | all | particle setup | open, harmless (R1) |
  | audio (c) | 2,071 | races | audio | open (R1) |
  | cNullGraphicsMan::GetOutCode (cLightHalo_Process) | 1 | track 4 | host renderer | open (host) |

  (a) cRollerModifier's ctor (AddRollerFunc, a world-script roller): a signalling NaN in the new body's momentum,
  probably a lane never written. (b) `lightmapfinalcolour = basefinalcolour / type1Sample` (cRider_updateSplit11): a
  black texel channel; the EE's div.s gives +-max (check with hcmp1: DivF changed boardwakefx's object). (c)
  cSSXAudio_Calc3DPos 992, cBankMonitorInstance_Update3D 498, cCrowdInstance_Update 359, TruncF in
  cSSXAudio_UpdateBoostBar 158, Atan2_5930 64.
- **Reproduction, not reached.** Linux, both builds: spectral on, then after the unload, warps into the void (-28000
  34000 -195000 and 3 more), each followed by `stop` (velocity 0 for 60-200 frames) and a wipeout. Neither build
  crashed, and the guard never triggered. With the fixes the crash's mechanism, an overrun of a hit array, can no
  longer happen on the host, whatever the query. The user's state that made so many hits stays unknown.
- **Crash reports (C2_03, tools).**
  - host_build.py compiles the fork commit into host/ (SSX3_BUILD_REV: 8 hex digits as play.sh names the .exe, plus
    "+local" when host/ or pc/ were not that commit's). Every log starts `[build] fork <commit>`, and the crash
    report adds `[crash] build: fork <commit>, <exe path>`.
  - The Windows crash handler writes a minidump (dbghelp MiniDumpWriteDump, loaded at start-up: the stacks of every
    thread, the memory they point at, the modules; not the image's data) and a copy of the report next to the .exe:
    `<exe name>.crash-<date>-<time>.dmp` and `.txt` (SSX3_CRASH_DIR: another folder). With play.sh that is play/,
    beside `ssx3_host-<commit>-<sum>.exe`.
  - play.sh keeps the 4 newest builds and every build with a crash beside it, and the 8 newest crashes.
  - Symbolize with `llvm-symbolizer-18 --obj=play/<that exe> ADDR...`, or open the dump with
    `refs/toolchains/llvm-mingw/bin/lldb play/<that exe> --core play/<dump>` (`bt`: source lines and arguments).
  - Tested with a scratch `crashtest` (a null write) in a hidden Windows run: the report, an 857 KB dump, and lldb's
    backtrace CmdCrashTest < RunLine < RunScriptEntry < PlatConsoleFrame < cNullGraphicsMan::DrawFrame < cGame_render
    < cAppMan_mainLoop.

**The "reverse" option (notes).** Riding a track backwards hits, in order:
- the streaming: SectionLoad / unload are world-script `Section` commands on trigger volumes along the downhill
  route (`SectionFunc`, cSectionMan_load). Riding up through them repeats the downhill command, so the section above
  stays unloaded and the terrain ends in the void (the map above). Reverse needs its own section triggers, for
  example the next uphill location's load when crossing each transition upward.
- the out-of-bounds reset: the reset point follows the AI path's progress. Over the void the PS2 resets into the
  void again (the user's soft-lock). Reverse needs the path walked backwards, and a reset to the last loaded point.
- the course data itself: gates, the finish, AI paths and the race clock are one-way.

**Idea for later (the user):** a "reverse" option: tracks, peak races or All Peaks backwards (spectral makes it
possible). It would need this path guarded and the streaming to load uphill sections ahead of the rider.
