<!-- Published copy of the working note port/RACE.md (privacy-scrubbed and regenerated): do not edit it here. -->

# Host race boot: crash by crash (round S0, 2026-12-03)

Stage 1 of RENDERER3D.md: take the i386 Linux headless host from the debug FE into a race and keep it running.
**Status (round S0b):** a Free Ride on ARA1 runs. The race begins about 50 frames after the Start press and renders
frame-locked at 60 frames per second through the null 3D renderer. It held for 660 s on Linux, with no crash and no
memory growth after the first 5 minutes, and for 130 s on Windows (hidden run). Crashes 13-29 are fixed below. Still
open: the stub implementations (GenerateBlendedMatrices, GetMeshQuad, ClipBoundBox, GetTexel; see "The four renderer
stubs") and a soak in which the rider moves (with no input after Start, the rider stays at the start).

## Recipe

The build is BOOT.md's, plus the race patches. Build and run in scratch only: the binary, hostdata and logs come
from the user's disc.

```
python3 tools/port/host_build.py --out $OUT --host-dir $HOST --patch-dir $PATCHES \
    --draft-dir tools/.harness/results_host
cd $OUT && SSX3_DEBUGFE=1 SSX3_PAD_SCRIPT=1300-1306:8 SSX3_ISO=".../SSX 3 (USA).iso" ./ssx3_host
```

- `SSX3_DEBUGFE=1` sets `UseRealFE = 0` in `cSSXApp::startFELoad` (a HOST branch, patch 01). The debug FE starts
  World Circuit / Free Ride on Happiness (BAM-ABC1), not ARA1 (round S0c). Snow Jam (BAM-ARA1) is the debug FE's
  Quick Play / Race (see "Riding" below).
- `SSX3_PAD_SCRIPT=1300-1306:8` presses Start for frames 1300 to 1306 (plat/input.c, P5's syntax). One press starts
  the race.
- The game arena now sits at 0x01000000 (48 MB), and the process re-execs itself once without ASLR (crash 3). Set
  `SSX3_ASLR=1` to keep randomisation on.
- `SSX3_SPEED=N` (2..16, fork 28b5f6ce) runs the EE clock N times faster: the vblank, alarms, timers and the cycle
  counter all read it. A Snow Jam race to the finish takes about 50 s at 4x on Linux (the null renderer keeps up).
  Windows presents with vsync, so a hidden run there stays at 60 fps.
- Only a full host build re-splices the drafts. `--host-only` keeps the spliced units from the last full build.

The expected log, after BOOT.md's boot lines:

```
[mem] game arena 0x1000000 (48 MB) and .data / .bss 0x9c7000..0xaef000, mirrored at +0x20000000 and +0x30000000
[input] SSX3_PAD_SCRIPT: 1 entries, frames 1300..1306
[audio] SNDPLATFORM_init: null driver (no sound); EE mixer: 36000 Hz, 16 voices, 2 channels
[movie] (null): skipped (null movie: no decoder, no audio)
```

Then the loader thread loads the world, the track and the riders, and the main thread enters `cGame_update`.

Soak and Windows runs (round S0b):

- `SSX3_PAD_LOG=1` logs `pad frame N (vblank V)` every 600 frames. `SSX3_GFX_LOG=1` prints the slot counts at exit,
  and on SIGTERM, so `timeout -s TERM` works.
- Memory: sample `/proc/PID/status` (VmRSS, VmHWM), the `Rss:` of the arena mapping in `/proc/PID/smaps` (the
  0x01000000 range) and utime + stime from `/proc/PID/stat`.
- Windows, hidden, from WSL: build with `--target win32`. Run `ssx3_host.exe` with `SSX3_HIDDEN=1 SSX3_CTL=ctl.txt`
  and pass the variables through `WSLENV` (`SSX3_ISO/p`). Writing `exit` into ctl.txt ends the run through exit(),
  so the slot dump runs.

## Crashes

| # | Where | Cause | Fix | File |
|---|---|---|---|---|
| 1 | `cGame_load` -> `cSSXScriptEngine_Load` -> `SyncLoadScriptBank` -> `cDataManager_AttachData`, fault 0x110 | pun: `&mMaxDataInstances` and `&mpPlayer` (each base's first data member) were passed as the cDataManager / cVidEngine base object. The host puts the vptr at 0, so the object was 4 bytes off | real member calls (`AttachData(...)`, `DetachAll()`, `mpNISEngine->PlayVideo()`, ...) | src/scripter/ssxscriptengine.cpp, datamanager.cpp (patch 02) |
| 2 | `cWorld_load` -> `cWorldCache_init`: NULL .sdb header | the world name became `data/worlds/b??.big`. gen_hostdata read the locationDB's text word "BAM\0" (0x004D4142) as a pointer | a numeric word is a pointer only when its target starts a label or follows a NUL | tools/port/gen_hostdata.py `_numeric_pointers` |
| 3 | `cWorld_update` -> `cStreamMan` -> `cPS2ChunkResolve_resolveInstance` | world-cache tags store stream addresses as (addr >> 2) in 24 bits, so stream data must lie below 64 MB. With the arena at 0x08000000, bit 27 was lost | Linux arena at 0x01000000, 48 MB, plus a `.preinit_array` re-exec with `ADDR_NO_RANDOMIZE` | host/plat/mem.c |
| 4 | `cGame_loadTrack` -> `cCameraTriggerMan_streamIn`, fault 0x20 | `readAction` read Type and BoundObj at retail offsets of the polymorphic cCTAction | typed `static_cast`s to cCTActionBoundedCam / cCTActionSpline | src/seg/seg_6D428.cpp (patch 03) |
| 5 | `cAI_init` -> `cRider_addPart*ToLoadList` -> `qsort` -> `strcasecmp` | ABI: the 1-argument comparator relied on the second argument reaching `strcasecmp` in $a1 | a real two-argument comparator | src/ai/ridermetrix.cpp, rider.cpp (patch 04) |
| 6 | `cRider_loadRider` -> `cAnimModel_compile` | host draft: called slots 109 / 110 through the retail vptr at GrMan + 0x10D8 | real `ResolveCharModel` / `InitCharModelPart` calls and members. Same fix in cOVStateHUD1P_onRender2D, func_002204A0, func_002EB938 | tools/.harness/results_host (`.s0.orig` kept) |
| 7 | `cRider_initAlways` -> `setMotionState` -> `cAirMotion_gainFocus`, fault 0xfffffff4 | `*(int*)this = ...` overwrote the host vptr (cRider is a virtual base) | write the member `IsLandVelAlign` | src/ai/control/handplantcontrol.cpp (patch 05) |
| 8 | `cRiderHandler_resetRiderFX` -> `cWorldPainterMan_reset` -> `cWorldPainterQuery_reset` | a retail-layout view of the polymorphic cWorldPainterQuery wrote into the host vtable | walk `m_next` and write `m_data->m_wpTravelDistance` | src/worldpainter/worldpainterquery.cpp (patch 06) |
| 9 | `cAI_commonInit` -> `cPlaybackMan` ctor -> `sprintf(NULL)` | gen_hostdata dropped the strings that follow `cAIPath_vtbl` together with the retail vtable | split each dropped vtable's tail into its own `D_<addr>` label (22 labels) | tools/port/gen_hostdata.py `_vtable_tails` |
| 10 | `cCamera_init` -> ... -> `cLookAtChaseAlgorithm_snap`, jump to 0x40 | ABI: the cRiderCameraTarget getFront / Side / Up / Normal / LastGroundNormal / Rotation slots were `extern "C" T* f(T* result, target)` sret emulations. i386 passes the hidden pointer differently, and the callee pops it | real const members returning by value | src/camera/camera.cpp (patch 07) |
| 11 | `cSSXAudio_InGameLoad` -> `BANK_SyncLoad` -> `SNDbankadd` -> `SNDPLATFORM_memalloc`: abort | `sceSifAllocIopHeap` was a stub. Kind-8 memory also had no segment table or range (the null init skipped that part of the real init) | IOP heap is host memory. The null init keeps the SPU2 segment table and range. Downloads copy into an SPU2 RAM image or the IOP block at once | host/plat/iop.c, audio.c, replaced_functions.txt |
| 12 | `cGame_update` -> `updateState_2306B8` -> `cGame_activatePauseMenu`, NULL rider | `char*` views read cAI's Players / NumberOfPlayersAllocated at retail offsets. cAI is polymorphic: host offset 0x44, retail 0x40 | typed helpers `NumPlayers_1840` / `Player_1840`. PS2 output identical | src/main/gameload.cpp (patch 08) |
| 13 | `cUIEngine_update` -> `cOVStateHUD1P_onUpdate`, fault 0x790 | the allc draft viewed cAI, cRider (+0x790 metrix, +0x470, +0x480, +0xEC, cBeing at +0x6C0) and SSXApp at retail offsets | a host copy that reads members (`SSXApp->Game->AI`, `GameModeMan`, cRider / cWScriptMan members, typed audio getters) | tools/.harness/results_host/cOVStateHUD1P_onUpdate.cpp |
| 14 | `cScriptPlayerMain_Init`: arrays built over the cScriptHeap | clang takes `operator new[](size_t, void*)` for the reserved placement form and never calls it | the heap argument is typed `cScriptHeap*` (same symbol) | src/replay/replaycache.cpp |
| 15 | `cAnimFrame` update / getDeriv | `(int*)this` read the host vptr as the first segment word | the `Seg` member | src/object/instanceman.cpp |
| 16 | `cBoardSparkFX` update | g++ 2.95 stores a virtual-base pointer to the cRider at word 0 of every cRiderHandler part; the host has the vptr there | `RIDER_ABC8(self)`: the word on the PS2, `static_cast<cRider&>` elsewhere (`#if RETAIL_VTABLES`) | src/visualfx/boardsparkfx.cpp |
| 17 | `cAngerFX` update | the same virtual-base word, and the camera target read through views | `RIDER_2D4C08`; the real `ViewMan->PlayerCamera[i]->ChaseController->Target->Rider` chain | src/visualfx/angerfx.cpp |
| 18 | `func_002E02B8` (board wake) | host draft: rider via the virtual-base word; emitters at the retail stride 0x210 (host 0x220) | the cRider conversion, `getVelocity()`, `mRiderHandler`, `cDynamicColourEmitter` indexing | results_host/func_002E02B8.cpp (`.s0b.orig`) |
| 19 | `cTransitionMan`: NULL transition record | `tNISList_GetVideoDBRecord` indexes D_004823DC / D_0048247C (the video tables less 29 records) past their ends into later labels; gen_hostdata dropped a retail vtable in between, so the labels were no longer contiguous | `LAYOUT_SPANS`: emit the retail range 0x4823DC..0x482820 as one block, dropped objects kept as zero pads | tools/port/gen_hostdata.py |
| 20 | GrMan draw-state views (wake, render state, seg_1DCD10) | views of cGraphicsMan at retail offsets: the host vptr at 0 moves every member up 4 (`m_pCurrentDrawState` 0xE88 on the host) | a `hostVptr` pad under `#if !RETAIL_VTABLES` plus an offset check against the member | boardwakefx.cpp, renderstateman.cpp, seg_1DCD10.cpp, angerfx.cpp |
| 21 | `cWorldTriggerInstance_Update` -> `func_0029B818` (swap bank) | host draft: cSSXAudio's cBankManager through the virtual-base words at +0x118 | a host copy with members (`mUsedBank`, `mSwapBasePath`, `cBankManager::mBank`, `BANK_UnLoad` / `BANK_AsyncLoad`) | results_host/func_0029B818.cpp |
| 22 | `luno_cLunoVM_execute`: jump to 0 after a native call | ABI: 28 natives in seg_1FBE38.cpp take the result as an explicit first parameter (g++ 2.95's MIPS struct return written out). The VM calls every native as `cLunoVar f(int, cLunoArg*)`, and on i386 Linux the caller then expects the callee to pop the hidden pointer | under HOST, a table of those 28 (`TakesResultArg`) and a call through their own type; the other 83 return by value | src/luno/lunovm.cpp (race3) |
| 23 | `cBoardTrailFX_update` | the virtual-base word (as 16) | `RIDER_8938` | src/visualfx/boardtrailfx.cpp |
| 24 | `cRider_doLeanPoseAdjust`: SIGILL | clang traps (ud2) when control flows off the end of a value-returning function; `operator*=` had no return (g++ 2.95 just returns) | `#ifdef HOST` returns. The binary scan for ud2 also found Rotate_1AA0, avalanche `operator*=` and `cComputer::getSpinCmd` (now tools/port/trap_check.py) | rider.cpp, avalanche.cpp, seg_1218.cpp |
| 25 | `cRider_updateSplit10` -> `cWScriptMan_doOnCollideScript` | `&VPTR_AT(this, sizeof(cRiderState))` passed as the cBeing: the retail position of the cBeing base | `cBeing& being = *this` | src/ai/rider.cpp |
| 26 | `cRider_alignRiderAxis` -> `Rotate_1AA0` | as 24 | as 24 | src/ai/rider.cpp |
| 27 | `cSSXAudio_UpdateAudioWorldPainter` -> `func_0028D988` -> `cMonitor_MONITOR_Create` | host draft: the music-trigger fields, the cMusicSys vtable and the bank monitor at retail offsets; it passed a thunk address as the cMonitor | a host copy with members: `SetMusicState` / `SendMusicEvent` through the cMusicSys base, `MONITOR_Create` on the cBankManager's cMonitor | results_host/func_0028D988.cpp (`.s0b.orig`) |
| 28 | `cWorldCache_purgePage` -> `cSSXAudio_UnAttachAudioBank` -> `BANK_UnAttach` | `*(void**)static_cast<cStreamSys*>(this)` read the virtual-base word as the cBankManager | `cBankManager& banks = *static_cast<cStreamSys*>(this)` | src/sound/ssxAudio.cpp |
| 29 | `cSSXAudio_PostMusicRequest`: EBP = -1 | `cSongInstance_GetPathStatus` passed `int buf[10]` to `PATH_status`, which writes 11 words: the host's saved EBP was overwritten (the retail frame has the room) | `int buf[11]` (PS2 code identical) | src/sound/bankmonitor.cpp (race3) |
| 30 | `cGame_render` -> `FrustumCallback_operatorCall`: cells overflow | the camera view (sCam_22B008) read the host vptr as camera data | S1's hostVptr pad under `#if !RETAIL_VTABLES` (fork b8093fc3) | src/main/ssxapp.cpp |
| 31 | `cRider_checkOpponentCollisions` (6 riders) | the sRiders view (sRace_7888/sGame_7888/sApp_7888 over `__asm__("SSXApp")`) read cAI::Riders at 0x28; on the host they sit at 0x2C | `SSXApp->Game->AI->Riders[i]` | src/seg/seg_1218.cpp (patch 22) |
| 32 | `cComputer_getCruiseCmd`: call to a PS2 address | `cComputer_mCruiseLogic[4]` is retail data holding g++ 2.95 member pointers ({delta, index, pfn}). A host member pointer has its own layout | under `#if RETAIL_VTABLES` / `#else` the host defines the table from the four functions. getCruiseCmd becomes a member (no cObj_A960 view) | include/ai/computer.h, src/seg/seg_1218.cpp (patch 23) |
| 33 | `cDynamicParticleModifier` copy: movaps fault | the in-place t4Vector (V4_EE98) had no 16-byte alignment. The PS2 copies it with lq, the host with an aligned SSE load | `__attribute__((aligned(16)))` on V4_EE98 | src/seg/seg_1FBE38.cpp (patch 24) |
| 34 | AI uber grab: `cAIAnimEventMap_mapAIDToGAD` SIGFPE / garbage id | splat wrote kGrabDB's `tBEGrabDB::ubers` pointers as `.short` pairs (0x0045B058 = .short 0xB058, .short 0x0045), so they stayed PS2 addresses | gen_hostdata: a 4-aligned .short pair whose value is exactly a .data / .rodata label start becomes a relocation (7 in kGrabDB; no other change in hostdata.s) | tools/port/gen_hostdata.py |
| 35 | `cGMRaceHandler_raceFinish` at the finish line | the sRace / sGame / sApp views read riders at 0x28 and players at 0x40 | `Race_239230()->Riders[idx]` / `->Players[0]` (the cAI accessor the unit already has) | src/main/gamemode.cpp (patch 25) |
| 36 | Real FE, Select Peak -> Select Event: call to 0x00260052 | the allc draft of `cUITemplate_MAP_onWidgetEvent` called the UI sound through a view numbering g++ slots (`snd->v02`). A host vtable has two destructor entries, so v02 ran cFESound's deleting destructor and freed the FE's sound object | a host copy calls `playSound`, `cBEInterface::submit` and `cUIThing::setColour` (its v11 view would have run setUIData) | tools/.harness/results_host/cUITemplate_MAP_onWidgetEvent.cpp |
| 37 | post-race replay, `cReplay_startReplay` -> `cRiderAnim_readFromReplayFrame`: MEM_copy to 0 | `cFlagSet`'s replay copy (0x60 bytes) started at `this`. The host puts cFlagSet's vptr first, so mCurrentNumInstances fell outside the copy and the read looped over the live count. The stream then ran 60 bytes off, and a sequencer count read 438 | copy from the `tFlagSetState` base (`static_cast`) | src/object/flagset.cpp (patch 27) |
| 38 | replay, `cReplay_restoreBucket` -> `cBucketMan_mergeBucket`: call through a vptr that is a heap address | raw-`this` replay copies in the multiple-inheritance object nodes: cAnimNode / cAnimObjectNode / cAnimTeeterNode / cAnimComboNode put their `*State` base first in retail; the host puts the polymorphic base (vptr, cObjNode Next / Prev) there, so the replay constructor read a recorded node's state over a new node's vptr and links (a loop in bucket 1's add list) | `static_cast<cXxxState*>(this)`; the same for the 15 cRiderHandler parts (state at host +4 / +16: the copy missed 4 or 16 bytes) | flagset.cpp, worldsphtree.cpp, multiparticle.cpp, ai.cpp, handplantcontrol.cpp, wipeoutmotion.cpp (fork 2e099d1f) |
| 39 | four of the five Race tracks: `AddChildFunc` (world script) -> `cMoveNode_addParent` -> `cPositionModifier` ctor, movaps fault | the in-place offset structs V4_DC60 / V4_D9F8 had no 16-byte alignment (as 33) | `__attribute__((aligned(16)))` on both | src/seg/seg_1FBE38.cpp (patch 28) |
| 40 | open: Race tracks 1 and 3 (debug FE order): `cGame_render` -> `FrustumIntersector` -> `visUsable_A5A0` reads a garbage node (0xbecefdd8) | seen with round S0c's stale host/ (175e1a17 + a local GetNetMatrix) on src HEAD 29389ae5; S1 landed the real views and culling since. Recheck with HEAD's host/ first | not reproduced in round S0e: about 25 runs, 13 with Griff forced (SSX3_OPP), 1x to pad frame 19,500 on tracks 1 / 3, 4x on all 5 tracks, restarts, the real-FE route; 15 of them after the draft layout fixes (see Round S0e). The nash / instance-list traps (zz_dbg_nash, zz_dbg_typed) stay armed | src/main/ssxapp.cpp |
| 41 | restart / quit -> `cGame_purge` -> `~cAvalanche` -> `cBaseClass_DynamicEmitter_purge` -> dlfree of garbage | tActiveAvalancheNode is HOST_OWN_LAYOUT (0x300 on the host, 0x2F0 in retail): hostdata kept the retail 48,128-byte .bss label and worldlightman's static initializer built the 64 nodes through the retail sWlFx view (0x2F0 stride) | host storage of the label (raw aligned bytes, `#if !RETAIL_VTABLES`) and a typed construct / destroy in the sti's `#else` | avalanche.cpp, worldlightman.cpp (fork 6b7cf799) |
| 42 | quit -> `cGame_purge` -> `cBucketMan_purge`: a sentinel dtor follows a link into freed memory (0xb0a0b0a0) | the purge read g++ 2.95's 16-byte new[] cookie (`((int*)Buckets)[-4]`) and freed `Buckets - 0x10`; clang's cookie is 4 bytes | tBucketHeaderNew's user destructor (the cookie's only reason) under `#if RETAIL_VTABLES`; the host destroys NumBuckets headers and frees Buckets | bucketman.cpp (patch 33) |
| 43 | intermittent: `cGame_render` -> `FrustumIntersector_AddAllTypedInside` reads a garbage typed node (seen once after a restart) | probably crash 40's: round S4 saw crash 40 only with Griff among the opponents | not reproduced in round S0e: about 25 runs, 13 with Griff forced (SSX3_OPP), 1x to pad frame 19,500 on tracks 1 / 3, 4x on all 5 tracks, restarts, the real-FE route; 15 of them after the draft layout fixes (see Round S0e). The nash / instance-list traps (zz_dbg_nash, zz_dbg_typed) stay armed | src/main/ssxapp.cpp |
| 44 | quit -> `cGame_purge` -> `cSSXAudio_InGamePurge` -> `cAsyncSys_DoCancel`, fault 0x2b30 | `*(void**)static_cast<cStreamSys*>(this)` read the virtual-base word as the cBankManager (as 28), 6 sites | `bankManagerOf(*this)` (a reference conversion, reloaded per use as retail does) and crash 28's local reference | ssxAudio.cpp (patch 34) |
| 45 | sweep track 3 (avalanche): `tActiveAvalancheNode_getFrameData` faults at 0x100 | the views sAvAct_5778 (data at retail 0x2E0) and `tActiveAvalanche::update`'s sAvNode_7EF8 (next at 0x2E4) read the HOST_OWN_LAYOUT node (0x300 on the host) by the retail offsets | patch 35: the view embeds the real cDynamicColourEmitter, with a size check against tActiveAvalancheNode; update walks m_next. Track 3 rides 150 s | src/visualfx/avalanche.cpp |

All src patches pass hcmp1 (sections and symbols identical). Patches 03 and 06 differ only in the symbol table: the
headers add undefined vtable-alias references.

Round S0b (crashes 13-29): the src fixes 09-13 and 15-18 landed in fork 9f2e3aac with patch 08. Patches 14 (crash 22)
and 19 (crash 29) are the next batch (race3). All pass hcmp1: sections identical; angerfx's symbol table gains the
camera-controller vtable aliases its new headers reference.

## Riding and the real FE (round S0c, fork b8093fc3 + patches 22-27)

- **Riding script.** The debug FE's Quick Play / Race / Snow Jam (BAM-ARA1, 6 riders) goes from the race start to
  the finish line: tools/.harness/flat/s0c_nav_race_ara1.txt, then `1700-1706:start,1900-1906:cross,2050-2056:cross`,
  then s0c_ride_race_ara1.txt. Race t=0 falls at pad frame 2052, the ride starts at 2255, and the finish comes at
  about pad frame 17460. The ride was recorded from a local autopilot (a scratch debug patch that steers toward the AI
  path) and turned into pad-script entries by s0c_auto2script.py.
- **Determinism.** The player's path replays exactly until about pad frame 4630. After that it drifts, because the
  AI riders' start positions differ by a few units from run to run. It still reaches the finish.
- **Real FE.** With no SSX3_DEBUGFE, s0c_realfe_route_ara1.txt runs Start, then crosses through Select Character,
  Setup Character, Select Peak (Peak 1), Select Event (Race / Snow Jam) and the event intro. Race t=0 falls at pad
  frame ~2911. s0c_ride_realfe_ara1.txt (from pad frame 3520) rides to the finish. This needed crash 36's draft fix.
- **After the finish.** Both routes reach the post-race replay. Crash 37 is fixed; crash 38 is open.
- **Track sweep** (Quick Play / Race / 5 AI, autopilot, 150 s each; the debug FE's Race mode offers 5 tracks):
  tracks 0 (Snow Jam), 2 and 4 ride 100 s with no fault. Track 1 crashed at t=0 in one run and rode 70 s in another.
  Track 3 crashed after 60 s of riding (both crash 40). Crash 39 hit tracks 1-4 until patch 28. GetMeshQuad was not
  reached. Windows (hidden, audio null): the Snow Jam race with autopilot ran 202 s (160 s riding), no fault.

## The race lifecycle (round S0d, Linux, SSX3_SPEED=4, debug FE Snow Jam, autopilot)

- **Replay.** After crash 38's fix the post-race replay plays the whole race and loops (two restores of 126 / 145
  objects in 150 s), with no fault.
- **States after the finish** (`cGame::setState`, overlay pushes): Finishline (5), RACE_FINISHOV, PostEvent (7) with
  TOPTIMES, then Riding (4) while the replay plays behind the overlays. Cross on TOPTIMES gives FINAL_STANDINGS, or
  SAVEOPTIONS when the race set a record. A save then needs the memory card's write calls (round P9; S0d used local
  no-op stubs). Cross on FINAL_STANDINGS opens the post-race menu. From the top it runs Restart, ..., Quit, Transport
  (`up` once reaches Transport, twice reaches Quit). The RESTART and QUIT confirmations default to No: `up`, then cross.
- **A second race in one process** (restart): NextHeat (13) -> EventStart (1) -> PreEvent (2, HEAT_PREEVENT) -> cross
  -> Gate (3) -> Riding (4). Race 2 rode to the finish and its replay played (no fault in 150 s). One restart run
  crashed at race 2's start (crash 43, intermittent).
- **Quit to the FE**: End (6) -> TrackStart (10) -> `cGame_purge` (crashes 41, 42, 44 fixed in order) -> cFELoadState.
  No fault for the rest of the run (about 45 s at 4x).
- Scripts (pad frames, scratch race4): lc_restart2.txt and lc_quit.txt are the nav script plus `1700 start, 1900
  cross, 2050 cross`, then 15000 cross (FINAL_STANDINGS), then for a restart 15300 cross, 15600 up, 15900 cross,
  16200 cross; for a quit 15300 up, 15450 up, 15600 cross, 15800 up, 16000 cross. The autopilot must stop at the
  finish, or its steering moves the menu cursor (zz_dbg_rider_log latches it off when rider 0 finishes).
- Not yet measured: arena high-water and RSS across 3 races, the next-event route (Transport), another event after
  the FE, and the track sweep.

## Round S0e: layout puns in the drafts and src (Linux, SSX3_SPEED=4)

The host build keeps clang's layout for polymorphic classes (the vptr at 0), so a class derived from or holding one
moves on the host: cRider's state part +16, cRiderAnim +16, cWScriptMan +4, cSSXAudio -16, tActiveAvalancheNode's
tail +16. Code that reaches such a member by its retail offset reads other bytes on the host only.
`tools/port/offset_check.py` lists these sites. It maps each literal offset through the retail CHECK_OFFSETs to the
member there and that member's host offset, from a libclang `__builtin_offsetof` probe. It scans every host unit and,
with `--drafts`, the drafts as host_build splices them. `--map TYPE:OFF` and `--classes` answer single questions.
full_check gates `--drafts --count`.

- **Drafts** (tools/.harness/results_host; each edited one keeps a `.s0e.orig`):
  - cRider_loadRider: mAnimFilter (retail 0x364, host 0x374) and cRiderAnim IsFlipped / OrientationOffset (+16).
    GraftFromUpperSpine was written as a 32-bit `long`. Wrong animation filter bits: the SIGFPE in
    cAIAnimEventMap_mapAIDToGAD (crash 34's function) after the finish with SSX3_GFX_CHARS=0. Gone: a CHARS=0 run
    passes two finishes.
  - func_0030F2B0 and cAnimModel_compile: `unsigned long` bone / part masks are 32 bits on i386 (shifts of 32-63 are
    undefined), so they are now `ulong`.
  - cOVStateHUD1P_onRender2D: the cWScriptMan mission members.
  - func_0028F108: cSSXAudio::mMusicRampCounter (host 0x627C). The retail offset 0x628C wrote 16 bytes past it on
    every wipeout cheer.
- **src**, patches 35-41 (hcmp1 identical; readability unchanged or up):
  - 35: crash 45 (avalanche views).
  - 36: BIGCHALLENGE_FAIL's MissionMenuQueue.
  - 37: the locale interface's mTextNumChar / mTextBox flags, which the PS2 reads as bits 27 / 26 of word 0. On
    Linux that word is the vptr, whose bit 27 is set, so every FE text became a row of 'W's. Dual form.
  - 38: the bragging-rights menu's mpPlayerMenu.
  - 39: cGameConnMan::shutdown's mState / mChannel.
  - 40: SpeakPAResult reads the reward interface's mLastEventMedal (same offset on both builds; a member now).
  - 41: cFERiderManager::render sets the cGraphicsMan members (dual form).
  - Left for round R1: camera/script/scriptcontroller.cpp:1178 / 1180 (cRider mMatrix rows).
- **Runs**: 18 races clean on the fixed drafts: the 5 Race tracks, restarts and the real-FE route, Griff forced
  in 6. 3 of them ran on patches 35-41: the real FE, a restart and track 3. Crash 40 / 43 did not recur.
- **Memory across a restart** (lc_restart2, 4x, VmRSS / VmHWM sampled every 5 s from pad frame 20,102): flat at
  62,944 kB through race 2, its finish (27,582) and its replay (to 47,728). VmHWM equals VmRSS, so race 2 never
  passed race 1's peak. The game's own arena high-water mark and quit -> new event are not measured yet.
- **The 4 one-line V4 structs** (V4_ED48 (unused), V4_F9B0, V4_0AD0 in all_in_one_fe.cpp, sVec4_1FBE38): no
  aligned(16). They are plain float locals / globals. On the host no inline asm reads them, and clang copies
  4-aligned structs with unaligned-safe moves. The VU0 lqc2 in all_in_one_fe.cpp is PS2-only and reads
  t4Vector. On the PS2 an alignment change would move stack slots, which breaks byte identity.

### offset_check's rules (rounds T1 and T2, 2026-12-03)

A site is a raw offset into an object: `(char*)p + N`, `((T*)p)[i]`, `*(T*)p`, or a member read through a view
struct laid over the object (`((sPad_D5A8*)game)->f0C`, `self->icons[25]` for a view's array member). The tool
judges a site when it knows the object's class.

**Binding** (the `how` column):
- `type`: the pointer's own class. A conversion to a probed class on the way counts, so `(char*)static_cast<cRider*>(x)`
  is a cRider.
- `name`: parameter 0 of a free function named `T_..` (the splat naming).
- `helper`: the parameter of a static or inline helper, when every call in the unit passes one class.
- `global` / `gvar`: a byte or view pointer global. It takes the type that some unit declares for its symbol, so `extern
  sMgr_20DF38* SSXApp_20DF38 __asm__("SSXApp")` is a cSSXApp. Static data members count, and the typed declaration wins
  over the name, so `cGameState_mpGame` is a cGame*. With no typed declaration, the name prefix decides.
- `call`: a void* / char* getter, from phase A's getter table (3 hops; `--getters` prints it).
- `getname`: a body-less `T_get..` or `X_getY` call.
- `chain`: a pointer loaded from a pointer member of a known class.
- `view`: a member of a view struct over a known object.
- `local`: a local initialised from any of these. When the local is reassigned, it binds only if every store holds the
  same class.
- `derived<..`: the variable's other uses in the function name a class derived from the bound one (a cast to D*, a D*
  parameter, argument 0 of `D_..`).

**Members:** the CHECK_OFFSETs of the class and its first-base chain, plus the first data member. Every other member
of a probed class is placed from a checked member of the same declaring class, the nearest at or before it on the
host, else the first after it: retail = host - that member's delta. A class's own members are contiguous in both
layouts, since g++ 2.95 puts the vptr after the first polymorphic class's own data, before a derived class's.
- This is what lets chains run through unchecked pointer members: `SSXApp` -> Game (+0x84) -> `cGame::mCurrentState`
  (+0x200, no CHECK_OFFSET) -> `cGameState::mOverlayDone` (+0x8, host 0xC).
- That chain was the transport map's Yes softlock in the cUITemplate_MAP_onWidgetEvent draft, fixed by round S0g.

**Status:**
- `same` / `wrong`: the member at the retail offset has the same / another host offset. A trailing `~` means the offset
  is past that member's end.
- Past the class's CHECK_SIZE the object is a derived one:
  - the `derived<..` class above, if the uses name one;
  - else, when every candidate reaching the offset agrees, `{N derived}` (or `D::f` when there is one candidate).
    Candidates are the derived classes from `class D : public B` lines, plus the records whose first member is a B.
- `<tail>`: data after a header, or a later array element, of a class that does not move and whose host size is the
  retail one. Same.
- `<array>`: the element just before (`nd - 0x50`), for elements over 0x10 bytes. Same. A smaller step back may be a
  new[] cookie.
- `<head>`: an offset below the first probed member of a plain class whose first member does not move. Same.
- `<vbase ptr>`: word 0 of a class whose layout starts with g++ 2.95's virtual-base pointer (cMusicSys, cStreamSys,
  cSndPlayOpts, cSSXAudio, the FX classes; 27 classes). Wrong: the host has the vptr there.
- `?`: none of these. That covers negative offsets other than `<array>` (container_of, cookies, a global's neighbours)
  and a polymorphic class below its first member.
- After T2: 6 `?` sites with --drafts, all checked by hand:
  - the cUIAnimation cookie ×2, which its constructor writes by hand;
  - PS2_SONY_FRAME's link (wsUnlink_09A0) and sndgs labels (SNDSYS_setopts);
  - a SyncDCache range end;
  - the cBankManager cookie, fixed by patch T2_02 (it leaves with that patch).

**Options:**
- `--selftest`: 12 cases, all of which must hold.
  - The pre-fix sources of the missed crashes must show as wrong:
    - CA_01 / CA_02: cMCOverlayManager +0x440 / +0x428 at d7c5c7f9^;
    - GP_01: cAI +0x40 at ece85b04^;
    - PA_01: cAI +0x28 at ece85b04;
    - the transport map: cGameState +0x8, from `results_host/cUITemplate_MAP_onWidgetEvent.cpp.s0g.orig` spliced as the
      draft.
  - One `same` case per T2 pattern at fork 4038e359:
    - mpGenTexElem+0x40: a view's array member;
    - cUIProgress mNumValues: derived from uses;
    - `{11 derived}`;
    - tPatchRecord::m_fvMin: starts with nash_Node;
    - cQuadTree `<tail>`;
    - cCubicSplineInterpolant `<head>`;
    - tSpringNode `<array>`.
- `--unbound`: lists the raw offsets whose object the tool cannot name. There were 4449, mostly plain C in ealib and
  integer arithmetic. It is a reading list, not a gate.
- pun_check `--offsets` (plus `--drafts`) judges each RAW-OFFSET site with this machinery. In round T2, of the 62 src
  sites, 43 were same and 12 benign (false `name` bindings or dead values). The 7 wrong were cSongInstance_ApplyDelay
  ×6, fixed by T2_01, and the dead cBoltOnFXInterface_BoltOnsHaveBeenUpdated. All 63 draft sites were same.

**Gate baseline: `--drafts --count` = 55 0 ...** The 55 wrong sites are all in PS2-only code the host never runs. A
new wrong site in live code raises the count.
- 53 in src/render/bezierman.cpp: Render_B370 / SetTexture_B370 through the sGfx_B370 view of cGraphicsMan (`top` 0xE84
  = m_pCurrentDrawState, host 0xE88; `view` 0x274 = mViewIndex, host 0x278). Dead because they are
  cPS2BezierMan::DrawPatches'. The host's `_Z20cBezierMan_constructv` builds cPCBezierMan (host/replaced_functions.txt).
- 1 at render/particle.cpp:9563, lineStripPacket_close (m_pCurrentDrawState). Dead because it is reached only from
  cPS2GraphicsMan::RenderLineStrip, a cPS2GraphicsMan virtual. The host's GrMan is cNullGraphicsMan / cPCGraphicsMan
  (cGraphicsMan_construct).
- 1 at seg/seg_1DCD10.cpp:698, cPS2FogParticleMan_platformrender (m_pCurrentDrawState). Dead because the host's
  cFogParticleMan_construct (host/gfx/nullfactories.cpp) makes cNullFogParticleMan, whose fog sprites draw through
  cPCGraphicsMan's FogRenderHook.

### Sweep (round S0e, partial): Quick Play / Race, track k = k presses of right on the Track row, 5 AI, autopilot

The tracks are numbered by their position on the Track row; their names are still to be read from the FE.

| k | Runs (speed, opponents via SSX3_OPP) | Pad frames | Rider 0 finished | Result |
|---|---|---|---|---|
| 1 | 1x Griff Psymon Viggo Nate Elise (330 s); 4x default (150 s) | 19,528; 35,344 | yes; not yet at 150 s | clean |
| 2 | 4x Griff Psymon Viggo Nate Elise (200 s) | 47,704 | yes | clean |
| 3 | 1x Griff Kaori Allegra Mac Zoe (330 s); 4x default x3 (150 s, avalanche) | 19,185; 35,519 | yes | clean (35) |
| 4 | 4x Griff Moby Kaori Allegra Mac (200 s) | 47,594 | yes | clean |
| 5 | 4x Griff Elise Nate Psymon Viggo (200 s) | 47,761 | yes | clean |

Not yet run: Slopestyle and Big Air on Peak 1, a Free Ride on each peak, the next-event route (Transport).

## Soak (round S0b, Linux, fork 9f2e3aac + race3)

The run: Free Ride on ARA1, Start pressed at pad frames 1300-1306 and no input after that, 660 s under `timeout`.

| Time (s) | VmRSS (kB) | VmHWM (kB) | Arena resident (kB) | CPU (s, all threads) |
|---|---|---|---|---|
| 57 | 34,448 | 34,848 | 14,208 | 2.45 |
| 116 | 36,240 | 36,240 | 14,476 | 5.11 |
| 230 | 37,520 | 37,520 | 14,608 | 10.19 |
| 287 | 38,544 | 38,544 | 15,984 | 12.44 |
| 574 | 38,544 | 38,544 | 15,984 | 23.31 |

- No crash and no signal: the run exited 124, from the timeout.
- 38,174 race frames, frame-locked. The pad log shows 600 frames per 600 vblanks throughout (pad frame 39,000 at
  vblank 39,038).
- Frame time is 16.7 ms, set by the vblank wait. Compute is about 0.65 ms of CPU per frame, all threads included (the
  sound driver too), with the null renderer.
- Memory high-water: 38.5 MB RSS. The arena's touched pages reach 16.0 MB of 48 MB. Both are flat from 287 s to the
  end, so nothing leaks.
- Windows (hidden, 130 s): 5,960 race frames, frame-locked (7,200 pad frames per 7,238 vblanks), and a clean exit
  through `SSX3_CTL`.

### Slot counts per race frame (RENDERER3D.md §1)

Calls per race frame, from the difference between the 660 s soak and a 120 s run (32,370 race frames).
`SetAIUpdatesPerRender` marks a race frame: it is called once per race render. The rider stands at the start, so
these are the rates of one static view.

| Slot | Per frame | Slot | Per frame |
|---|---|---|---|
| RenderLineStrip | 25.56 | SetViewportZBias | 2.07 |
| GetNetMatrix | 18.81 | SetViewportWindow / GetViewportWindow | 2.00 each |
| DrawString3D1 | 18.07 | SetViewportPerspective | 2.00 |
| ClipBoundBox | 14.81 | RenderFullScreenEffects | 2.00 |
| RenderModel | 11.56 | DrawSprite | 1.84 |
| DrawCharModel | 11.41 | RenderDynamicParticleEmitter1 | 1.45 |
| RenderTriStrip | 8.72 | GenerateBlendedMatrices | 1.31 |
| GetView | 8.07 | SetIrradiance / GetViewportFOV / AddProjectiveTexture | 1.03 each |
| RenderIndexedTriList | 6.77 | cBezierMan DrawPatches / ClearPatches / GetNearLOD / GetFarLOD | 1.00 each |
| getCurrentFrameCount | 6.00 | RenderMultipleBoardTrails / GetScreenCoord / DrawFrame | 1.00 each |
| GetOutCode | 5.16 | GetTexel | 0.52 |
| SetView1 | 5.00 | LockFrameToTexture / RestoreFrameLock / SetShadowCharMatrices | 0.28 each |
| SetViewportOrthographic | 4.00 | RenderParticleEmitter | 0.06 |
| DrawRotatedSprite | 3.90 | RenderModel(instance) | 0.06 |
| DrawString3D | 3.82 | cBezierMan::AddPatch | 0.01 |
| Push / PopView | 3.29 | DrawCharShadowModel | 3.04 |

`cBezierMan::AddPatch` is almost never called (0.01 per frame), while `DrawPatches` is called once per frame. At a
standstill the terrain patch list barely changes, so S1 should measure AddPatch with the rider moving.

## The four renderer stubs in the race (null 3D, S0b)

Rates are calls per race frame in a Free Ride on ARA1 (SSX3_GFX_LOG=1; see the slot counts below).

- **ClipBoundBox** (14.8 per frame) returns `GM_CLIPCODE_INSIDE`. Everything counts as on screen, so the culling
  callers do all their work: object animation in movenode.cpp / debouncenode.cpp, flags (flagset.cpp), projected
  shadows (particle.cpp), `cOcclusionMan` (movieplayer.cpp) and the instance draw in graphicsman.cpp. Game logic
  reads it in one place: `cRider::mIsOnScreen` (rider.cpp, test_122278), which gates the board-wake render
  (boardwakefx.cpp) and `cRider::IsRiderOnScreen`, which has no direct caller in the C. Safe for S0. S1 makes it
  real together with GetOutCode (5.2 per frame) and GetScreenCoord (1.0 per frame).
- **GenerateBlendedMatrices** (1.3 per frame: the focus rider's model and its shadow, from `cAnimModel::render` /
  `rendershadow`) writes nothing. Only the skinning render reads its output, so game logic is unaffected. S1+ needs
  the real blend so that rider meshes skin.
- **GetTexel** (0.5 per frame) returns opaque white. lensfx.cpp's `Sample_DB20` samples the base and lightmap layers
  of the terrain patch under a point (`cRenderStateMan_update`, `tAvalancheNode_calculate`) and derives the rider's and
  the avalanche's light colours. With white everywhere, the base colour is 0 and the lightmap colour is 0 / 1. This is
  visual only. S2+ needs a CPU texel lookup in the converted texture.
- **GetMeshQuad** was not called in the first ten minutes. Its callers read a mesh's first quad:
  - the `cFlexBridgeNode` constructor (effectlink.cpp) derives the rest length of the bridge spring from it. That is
    rideable-object physics: with the stub, the outputs stay uninitialised;
  - `cFlagSet` sizes the flag grid (flagset.cpp);
  - ssxapp.cpp places the crowd quads.

  It needs the converted mesh before a track with flex bridges is soaked.

## Host-divergence risks (seen, not yet fired)

**Round S0c scan** (fork b8093fc3 + patches 22-27):
- `__asm__("SSXApp")` alias views (a global seen through a retail-offset struct; pun_check does not see them): 12 sites
  in 9 files before S0c, 9 in 8 files after patches 22 and 25 (worldview, frameptr, gameload, loadscreens, computer,
  ovstatereplay, gamestate x2, seg_1218 x2). Each is safe only while its offsets avoid polymorphic members (cAI's
  Riders and Players are host +4).
- Raw `this` copies in replay read/write: 70 sites in 19 files. A copy that starts at `this` in a class whose retail
  vptr follows base data (cFlagSet, crash 37) misses its last word on the host. Four-byte copies of `this` in
  polymorphic classes (cGameState, cGameModeMan in festateloadscreen.cpp / gamemode.cpp) save the host vptr instead
  of the retail first member. Self-consistent, but that member is not restored.
- Retail-slot vtable views in drafts (`virtual void vNN()` classes): after crash 36's host copy, 1 of the 66 drafts in
  use (results/func_003905E8, unreachable GrMan). A host vtable has two destructor entries, so every g++ slot past
  the destructor is off by one.
- ovstateenterlodge.cpp's raw cWScriptMan offsets (+0x1C4 / +0x2A0, host +4): fixed by patch 26 before they fired.
- Replay: crash 38 (above) is the next blocker. Playback (`cReplay_startReplay`) runs after every finished race.


- Replay code copies the raw `this` of polymorphic classes to and from replay frames: `cAirMotion` read/write
  `ToReplayFrame`, handplantcontrol.cpp 738/755, 1897/1914, 3065/3082, and wipeoutmotion.cpp 986/1004. For example,
  `obj->write((const char*)this, 160)`. Recording only reads, so the soak never fired it. Playback
  (`readFromReplayFrame`) writes the same 160 bytes back. On the host those bytes start at the vptr and the members
  sit 4 bytes later, so the copy misses the last member word and overwrites 4 bytes of whatever follows. Test it with
  a replay.
- More views at retail offsets that the null renderer does not reach: GrMan views in bezierman.cpp (sGfx_B370,
  sGfx_CA70, sGfx_CE20), particle.cpp (sPtGfx_4E50) and seg_1DCD10.cpp (sGfx_C7B0). Unused ones are in font.cpp,
  uitext.cpp, all_in_one_fe.cpp, seg_1BA100.cpp and modifierblock.cpp. src/fe/ovstateenterlodge.cpp reads
  `cWScriptMan_TheWScriptMan` + 0x2A0 / + 0x1C4 raw.
- Every cRiderHandler part (31) carries g++ 2.95's virtual-base word at 0. Three crashed (16, 17, 23), and their uses
  now go through RIDER_xxxx macros. Any other part that reads its own word 0 as the rider fails the same way.
- In the race, the `[movie]` log line prints a garbage source name. `RCMP_AV_PLAYER::Init` gets a non-string source
  pointer when sourceType != 2. This is harmless with the null movie player.
- `func_0042AD08` (the IOP heap free) was a 0-argument forwarder that relied on $a0 passing through. Race3 patch 20
  gives it its `blockAddr` parameter (PS2 code identical). The host does not run it yet: the current host build links
  a stub for it.
- `func_0036B158` and `func_003905E8` (drafts in results/) use the retail vptr at +0x10D8 and cPS2GraphicsMan's retail
  fields. They are unreachable while GrMan is cPCGraphicsMan.
- pun_check misses two patterns: a member's address passed as the base object (crash 1), and writes through `this` in
  classes with a virtual base (crash 7, classified "same").
- *Resolved (round W0, fork cd809efb):* the Windows arena sits at 0x01000000 like Linux, inside the image's
  `.arena` section (WIN32.md, "Memory layout"); the Windows race reaches the same point as Linux.
- `FILESYS_addbig` keeps byte 3 of the address as a flag. Arena addresses now give 1..3 there; PS2 addresses give 0..1.
