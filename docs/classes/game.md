# cGame (include/main/game.h): where the names and the layout come from

The in-game module: one instance, `new (0x22C, "GameModule") cGame` in main/ssxapp.cpp. Retail's code is in main/game.cpp,
main/gamerender.cpp and, for the inline functions' copies, main/all_in_one_main.cpp.

**Sources.** *[O]* the debug data of SSX On Tour (PSP): class cGame, its member names, types and order, the functions'
signatures and locals. *[P]* the July 2003 preview's inline accessors (getAI = lw 0x18 ... getMenuSys = lw 0xA4), which
retail moved by a constant per block (-0xC up to CrowdMan3d, -0x8 from SurfPropCache to SnowFall, -0xC from SectionMan,
+0x40 in the tail). *[R]* retail's own code: the constructor and cGame::load, which names most allocations ("AI", "World",
"Nash", ...). *[U]* how retail uses the field. Retail differs from On Tour around UI (it has CrowdMan2d / 3d and no
m_pInGameUI), keeps the two stream flags as words and has 0x10 more bytes of states.

**The constructor** clears AI, DebugFont, UI, InputSync and ViewMan in the order of the members, with the pause state's
constructor (`StackIdx = 0`, `set(kPauseState_Init)`) between InputSync and ViewMan: a member initialiser list. That is
why PauseState is a cPauseState (4 bytes for an empty class and its padding).

**The steps of a frame.** On Tour's cGame::update (debug build, not inlined) is preUpdateOnline, UpdateLoad,
updateScreenFade, updateStreamLoading, updateUI, updateAI, updateVibration, postUpdateOnline. Retail has them inlined in
cGame::update and cGame::render, and their copies in main/all_in_one_main.cpp; here they are in src/main/game.inl.

**An oddity.** cGame::update runs vibrationUpdate only when the UI lets the game run, but postupdate of the input
synchronisation in any case.

## Members

**cGame**

| Offset | Member | Evidence |
|---|---|---|
| 0x00C | `AI` | [P] getAI; [R] "AI" |
| 0x010 | `World` | [P] getWorld; [R] "World" |
| 0x014 | `SkyBox` | [P] getSkyBox |
| 0x018 | `FogMan` | [O] (On Tour: same offset) |
| 0x01C | `LensFxMan` | [O] (On Tour: same offset) |
| 0x020 | `BXNash` | [P] getNash; [R] "Nash"; [U] ray queries |
| 0x024 | `DebugFont` | [P] getDebugFont; [R] "DebugFont" |
| 0x028 | `Replay` | [P] getReplay; [R] "Replay"; [U] cReplay_* functions |
| 0x02C | `FXLoader` | [P] getFXLoader; [R] "FXLoader" |
| 0x030 | `WScriptMan` | [R] "WScriptMan" |
| 0x034 | `PlaybackMan` | [P] getPlaybackMan; [R] "PlaybackMan" |
| 0x038 | `CrowdMan2d` | [P] getCrowdMan2d; [R] "CrowdMan2d" |
| 0x03C | `CrowdMan3d` | [P] getCrowdMan3d; [R] "CrowdMan3d" |
| 0x040 | `MultiParticleMan` | [R] "MultiParticleMan" |
| 0x044 | `SurfPropCache` | [P] getSurfPropCache; [U] 0xB0-byte records by surface type |
| 0x048 | `UI` | [P] getUI; [R] "UIEngine"; [U] cUIStateStack_findState |
| 0x04C | `WorldSound` | [P] getWorldSound |
| 0x050 | `AIVisualEffectsMan` | [P] getAIVisualEffectsObjNode; [R] "AIVisualEffectsMan" |
| 0x054 | `VisualEffectsMan` | [P] getVisualEffectsObjNode; [R] "VisualEffectsMan" |
| 0x058 | `SSXStatsMan` | [R] "SSXStatsMan" |
| 0x05C | `TransitionMan` | [R] "cTransitionMan", one per player |
| 0x064 | `CutSceneTransitionMan` | [P] getCutSceneTransitionman; [R] "cCutSceneTransitionMan" |
| 0x068 | `SplashManager` | [R] "cSplashManager", one per player |
| 0x070 | `FlagManager` | [P] getFlagManager; [R] "cFlagManager" |
| 0x074 | `SnowFall` | [P] getSnowFall; [R] "SnowFall" |
| 0x078 | `SectionMan` | [P] getSectionMan |
| 0x07C | `InputSync` | [P] getInputSync; [R] "InputSync" |
| 0x080 | `PauseState` | [O] On Tour: cPauseState (4 bytes) |
| 0x084 | `ViewMan` | [P] getViewMan; [R] "GameViewMan"; [U] cGameViewMan_updateAll |
| 0x088 | `InstanceMan` | [P] getInstanceMan; [R] "InstancesMan" |
| 0x08C | `OcclusionMan` | [P] getOcclusionMan; [R] "OcclusionMan" |
| 0x090 | `WorldLightMan` | [P] getWorldLightMan; [R] "WorldLightMan" |
| 0x094 | `LoadIndicator` | [R] "LoadIndicator"; [U] cBXLoadIndicator_Hide |
| 0x098 | `StreamPause` | [R] cStreamPause_construct() |
| 0x09C | `IsStreamPaused` | [O] (On Tour: a bool); zeroed by cGame_load |
| 0x0A0 | `m_bFlushStreamer` | [O] (On Tour: a bool); zeroed by cGame_load |
| 0x0A4 | `MenuSys` | [P] getMenuSys; [R] "MenuSys" |
| 0x0A8 | `mpTrackBigFile` | [R] "BigFile" |
| 0x0AC | `mUpdateTick` | [O]; zeroed by cGame_load |
| 0x0B0 | `mEventStartState` | [O] game-flow states in On Tour's order; [R] retail offsets from cGame_cGame, which builds each in place |
| 0x0D0 | `mPreEventState` | [O] |
| 0x0E0 | `mGateState` | [O] |
| 0x0F0 | `mRidingState` | [O] |
| 0x100 | `mFinishlineState` | [O] |
| 0x118 | `mEndState` | [O] |
| 0x128 | `mPostEventState` | [O] |
| 0x138 | `mEndWaitState` | [O] |
| 0x148 | `mTransportWaitState` | [O] |
| 0x158 | `mTrackStartState` | [O] |
| 0x178 | `mSectionLoadState` | [O] |
| 0x18C | `mPodiumState` | [O] |
| 0x19C | `mNextHeatState` | [O] |
| 0x1B8 | `mUserSelectState` | [O] |
| 0x1DC | `mSessionTeleportState` | [O] |
| 0x1EC | `mReplayStartState` | [O] |
| 0x1FC | `mPrevState` | [O] |
| 0x200 | `mCurrentState` | [P] getCurrentStateInstance |
| 0x204 | `mPreloadingState` | [O] |
| 0x208 | `mPendingPreloadStateID` | [O] |
| 0x20C | `mPreloadStateID` | [O] |
| 0x210 | `mPendingStateID` | [O] |
| 0x214 | `mCurrentStateID` | [P] getCurrentState; [U] compared with game-state ids (eGFState, main/gamestate.h) |
| 0x218 | `mPrevStateID` | [P] getPreviousState |
| 0x21C | `mPendingStateStartupFlag` | [O] |
| 0x220 | `mBoxTextureID` | [O]; [R] cGame_load loads a texture from data/fonts/menu.ssh |
| 0x224 | `ControllerUnplugged` | [P] getControllerUnplugged |
| 0x228 | `PauseOwner` | [O]; [R] the constructor sets it to -1 |
