# ai/rider: the rider

The code: include/ai/rider.h and src/ai/rider.cpp; more of cRider's functions are in src/ai/ridercontrol.cpp,
ridercollide.cpp, riderevent.cpp, riderpath.cpp, ridermetrix.cpp, topspeed.cpp and all_in_one_ai_begin.cpp. A race has
up to 8 riders (cAI: players, computers and actors).

**The class.** cRider : cRiderState, cBeing, cScriptObjRider. cRiderState holds the state from 0x000 on; cBeing's vptr
is at 0x6C0, and cScriptObjRider, the rider as a script's actor, at 0x6D0. The three vtables are the ones the destructor
installs; the preview build's `_vt$6cRider`, `$15cScriptObjRider` and `$13cScriptObject` name them. cRider is a virtual
base of the parts of cRiderHandler, and so of cPlayer (at 0xE10), cComputer (0xF50) and cMissionRider. It is abstract:
`scorePath` is pure.

**Sources**, in the tables below:

- [R] the body of a retail accessor (`cRider_getAIIndex` returns the word at 0x86C);
- [P] an accessor of the July 2003 preview build, carried over to retail by tools/layout_xlate.py; "seen": the pair of
  offsets occurs in aligned code of the two; "bracketed": it lies between two such pairs;
- [O] the debug data of SSX On Tour (PSP), whose cRider has most of these members in the same order;
- [U] how the matched code uses it;
- [X] andersfischernielsen/ssx3-decomp (MIT), docs/investigation/structs/rider.md: a field map of the same class, from
  Ghidra and a running game. Only its names of high and medium confidence are used.

A name that is a guess from use can be wrong. One is known to be: `mGroundMaterial` (0x434, [X]) is the number of the
mountain's section, as `getSectionID` and `updateSplit11` show.

**Differences from On Tour.** Retail's bools are words. On Tour has the pairs mPosition / mRotation,
mRootPoseOverridePos / mRootPoseOverrideRot and mBoundsMin / mBoundsMax as one member each (`tPose Orientation`, `tPose
BoardOrientation`, `tBoundBox BoundBox`); here `getOrientation()`, `getBoardOrientation()` and `getBoundBox()` stand for
them.

## Inline functions

The getters and setters stand in the class, as On Tour has them; so do cBeing's virtuals, `cRiderHandler`'s destructor and
the destructors of its motion and control states, which the compiler makes. Retail's copies lie together in
ai/all_in_one_ai_begin.cpp, in the headers' order, and nothing calls them: every caller has its own. That file names the
headers with `#pragma implementation`, and `HEADER_INCLUDE_ASM` marks each copy's place. (peak3project's fork,
github.com/peak3project/ssx3, first matched the destructors, by hand.)

`getSide`, `getFront`, `getUp` and `getBoundBox` are cRider's by the symbols' order; [O] agrees.

The unit's own code is `mergesort` of the focus box's instances (On Tour: `mergesort<tInstanceRecord *, InstanceCompare>`,
library code), the start-up constants and `cRiderState`'s constructor. Nine curves (`kUnreadCurve1` to `9`, names ours) are
built there and never read.

`cRiderSphereTree` (intersect/riderspheretree.h) and `cWorldIntersectType` have constructors of their own; `cWorldRider`'s
code shows them in that order.

## The compiler

rider.cpp is built with `-fforce-addr` (configure.py's UNIT_CFLAGS). The option makes the compiler put addresses into
registers early; what it then knows of an inlined method's `this` or of a reference argument is folded back into
`register + offset`, which is what retail has. Without it, `Lean.Set(0.0f)` for a member in the middle of the rider
first computes the member's address. How many of the unit's 100 functions match, same source:

| Source | without the flag | with it |
|---|---|---|
| before this round, each function shaped by hand to match without it | 99 | 98 (all but `updateSplit4`) |
| now, written with it | 86 | 99 |

The one that differs in every case, `updateFinishTest`, does so by the name of one data symbol only. The 13 that need
the flag as they are written now: `loadRider`, `putAt`, `putAtStartpoint`, `rotateOrientation`, `updateSkeleton`,
`alignRiderAxis`, `renderBody`, `getEventStartPos`, `transport`, `OnStartObjectUse`, `GetNISEndPosition`,
`DoInSeqAnimUpdate`, `DoInSeqSoundUpdate`. None needs it to be off: `updateSplit4` matches with it as 19 calls of
`cSlider::Update()`, and without it only by hand-ordered copies.

`tQuaternion::invert`, with the members set one by one as in On Tour, matches `loadRider` here and
`playWipeoutStuckAnim` in ai/control/wipeoutcontrol when that is built with the flag too; without the flag that function
wants the constructor's form, which bx/math3d has. That is why `inverse` exists.

Matching here means the same instructions, literals and relocations as retail's object.

A few forms are there for the code alone; each has a line in the source: `setUpright` (y before x), `inverse` (member by
member), `offsetOf` (a shift for an index), the `UPDATE_SECONDARY_ANIM` macro, and `drawEmptyHud2DPass`'s empty statement
and unused array.

## Types

| Type | Evidence |
|---|---|
| `sRiderPair` | One per rider in the race, indexed by the *other* rider's mAIIndex (cRider_checkOpponentCollisions: rider-vs-rider contact and shove timing). 6 of them fill cRider 0x000-0x0D8 exactly: a fixed 6-rider table (docs/subsystems/riders-cap.md). It is On Tour's struct tOpponentInfo (0x20: IsValid, IsHuman, XYDist, Theta, CollideTick, OverlapTick, PunchTick, ShouldTaunt, LastTauntTick; its two leading bools are words in retail, so retail is 0x24 with the same order). |
| `tPathEventType` | A path event's type (tPathEventNode::Type). [O] On Tour's enum tPathEventType, names and values. [U] cRider_flagEventPathEvent finishes the race on 1 and marks a replay chapter on 11 (cReplay_eventChapter); the computer's look-ahead finds 15, 16, 17 and 19 in cComputer_checkForRail, checkForJumpEvent, checkForSpeedZone and checkForBoardPress. |
| `tPathEventNode` | One path event in range (On Tour struct tPathEventNode, size 0x10; path/basepath.h only forward-declares it). cRider keeps 12 of them at 0x4DC (PathEventsCur). Layout [O]; [U] cPath_getEventsInRange copies these 16-byte entries out of cPath::Events, and cRider_updateTrackPath copies count << 4 bytes. |
| `tLegInfo` | cRider::tLegInfo (On Tour, nested in cRider; size 0x30). [P] the preview asserts "RightLeg.ThighSkelIndex >= 0", "RightLeg.CalfSkelIndex >= 0", "RightLeg.FootSkelIndex >= 0" (and the LeftLeg ones) name the members. |
| `tIntersectInfo` | A ray / sphere-tree hit (On Tour struct tIntersectInfo, size 0x80; wscript/wscriptman.h only forward-declares it). cRider keeps its last object hit at 0x9E0 (CollideIntersectInfo). Retail confirms Ipos / Inorm / Ivel / Inst / Mesh (sContact_5398 pos / normal / vel / surf / idx in cRider::checkObjectCollisions) and u / v (copied to cRider 0xAAC / 0xAB0 by cRider_SetNISGroundVectors); the rest is [O] only. |
| `tCollideInfo` | A collision response (On Tour struct tCollideInfo, size 0x40). [U] sInfo_5398 {pos, dir, normal, speed} (cRider::checkObjectCollisions builds it: contact pos, normalised velocity, contact normal, closing speed). |
| `tSurfData` | One snow surface's physics and effects settings (On Tour struct tSurfData, 0xB0). cGroundMotion_getSlipForce (On Tour getSlipForce(const tSurfData* snow, float v, float gforce)) reads SlipFriction at 0x90: four (x, y) points of a piecewise-linear curve (view sHpCfg_13CCF0 / sCurvePt_13CCF0 in src/ai/control/handplantcontrol.cpp). Retail 0x90 is On Tour's 0x90 (On Tour's one bool, IsResetSurface, is padded to a word there too), so the other members are placed at On Tour's offsets, [O] only until a retail use confirms them. |
| `tRiderLoader` | One file of the rider's model / texture load list (On Tour struct tRiderLoader, 0x20C: origFileName[256], FileName[256], FileOp, DataPtr, processingState). Retail's is 0x108, one name and the two words: [U] cRider_addPartModelsToLoadList / cRider_addPartTexturesToLoadList strcpy the name, store -1 and 0 and qsort the entries with a 264-byte stride; cRider_loadRider polls +0x100 and reads +0x104. |
| `tRiderLoadList` | The rider's load list (On Tour struct tRiderLoadList: tRiderLoader LoadList[40]; int MdlLoadNum; int TexLoadNum). [R] cRider_loadRider: cMemMan_alloc(0x2948, "LoadList") into cRider::mLoadList, zeroes 0x2940 / 0x2944, adds the model files (cRider_addPartModelsToLoadList, counting MdlLoadNum) and then the texture files after them (cRider_addPartTexturesToLoadList, counting TexLoadNum). |
| `eMotionState, eControlState` | How the rider moves, and what the player controls (cRiderHandler::MotionState, ControlState). On Tour's names; the retail game has them as strings (cRiderHandler_motionStateNames, cRiderHandler_ControlStateNames). |
| `eGlueStrengthLevel` | mGlueStrengthLevel: [O] enum eGlueStrengthLevel, names and values; [U] cComputer_setupWarp catches up for 2 / 3 and slows down for 1 / 3. |
| `eUberState` | mUberLevel: [O] On Tour's cRiderState::UberState, enum eUberState, names and values. [U] each landed uber trick raises it by one up to 10 (cUberGrindControl_update), where mUberTimer starts; cRider drops it back to 5 when the timer runs out; super-uber tricks start at 6 (ridermetrix); the cheat sets 11 (cCheatFX_update). |
| `eBoostMode` | mBoostMode: [O] enum eBoostMode, names and values. [U] the meter does not burn in 0 (cRider_setupBoostWarp) and gains nothing in 3 (cRider_flagEventBoostPowerUp). |
| `eBEAggLevel` | PissedOffType: [O] enum eBEAggLevel (On Tour's cBEAggressionInterface::getAggression returns it), names and values. [U] cAI_UpdateAggression starts a chase at 4; cComputer_checkForPunching punches from 3. |
| `eRailslideMode` | RailslideMode: [O] enum eRailslideMode, names and values. [U] changeFakieBoardPress swaps 1 and 2 (riding, fakie); 3 and 4 turn the rider 90 degrees one way or the other (cRider_flagEventWipeout). |
| `eReactionType` | ReactionEventType: [O] enum eReactionType (On Tour's cRiderState::ReactionEventType), names and values. [U] cRider_checkForReaction plays the cheer for 1 .. 3 (cSSXAudio_SpeakCheer for 1 and 2), the sulk for 4 and one animation for both 5 and 6, as On Tour's checkForReaction does. |
| `eAutoReset` | checkForReset's automatic-reset kind: [O] enum eAutoReset (On Tour's cRider::checkForReset(bool, eAutoReset)), names and values. [U] cRider_checkForReset records the auto-reset metric (cRiderMetrix_evAutoResetSurface) for 1 and 4, as On Tour's does. |
| `eHandplantMode` | HandplantMode: [O] enum eHandplantMode, names and values. [U] the first index of the handplant anim table (kHandplantAnim[7][2], riderhandler.h). |
| `ePressMode` | PressMode: [O] enum ePressMode, names and values (On Tour adds kPM_SkiPivot 3). [U] cRider_checkRailBoardCollisions lands with kAID_NoseLand for 1 and kAID_TailLand for 2. |
| `eSurfaceType` | mSurfaceType: [O] On Tour's cRiderState::SurfaceType, enum eSurfaceType, names and values. [P] eST_Num 19 rows in cSurfPropCache (util/surfprop.h); [U] ice (4) plays kAID_CruiseIce (cCruiseControl_update); a wipeout on rock (18) ends in a reset (cWipeoutControl_updateGround); the air predictor's give-up landing is 13. |
| `eWipeoutRecoveryMode` | mWipeoutRecoveryMode: [O] enum eWipeoutRecoveryMode, names and values. [U] cWipeoutControl_update fills the recovery meter at rate 8 for 0, 17 for 1 and 34 for 2; the ctor stores 1. |
| `eMissionQuery` | getMissionInt's query: [O] enum eMissionQuery, names and values (On Tour's cRider::getMissionInt(eMissionQuery)). [U] retail's cRider_getMissionInt answers them the same way: 0 motion state 2 (wipeout), 1 control state 9, 2 air, 3 ground, 4 rail, 5-7 grab / tweak / uber held, 8 TotalPoints, 9 / 10 PressMode 1 / 2, 11 mBoostStrength, 15-17 the metrix totals NumPerfectLandingBonus, NumLastSecondLandingBonus, TotalStylePoints; 12-14 give 0. |
| `eRiderLOD` | names ours. cRider::updateLOD picks them by the scaled depth in front of the camera (below 6, below 10, else); cDynamicSprayFX runs all its spray emitters at kLOD_Near, fewer at kLOD_Mid, two at kLOD_Far. |
| `eLoadStep` | names ours, after what loadRider does in each. |
| `tSecondaryAnim` | names ours; On Tour has none of it. The members HeadRel2nd, TorsoRel2nd and LegsRel2nd have the names of the sequencers that play them. |

## Members

### sRiderPair

| Offset | Member | Evidence |
|---|---|---|
| 0x04 | `IsHuman` | [O] tOpponentInfo::IsHuman (bool, a word in retail); [U] cAI_RefreshGroupAI fills it with that rider's isHuman(); cComputer_myOpponentIndex tests it with mValid (view sComputer_0010D8F8::b) |
| 0x20 | `LastTauntTick` | [O] tOpponentInfo::LastTauntTick (after ShouldTaunt = mAggressive, as here); [U] the tick of the last taunt glance, compared against now - 600 (cRider_checkForProximityAction) |

### tPathEventNode

| Offset | Member | Evidence |
|---|---|---|
| 0x0 | `Type` | [O] tPathEventType |
| 0x8 | `ParamStart` | [O]; [U] the event walks' range start |
| 0xC | `ParamEnd` | [O]; [U] the event walks' range end |

### tLegInfo

| Offset | Member | Evidence |
|---|---|---|
| 0x08 | `FootSkelIndex` | [O] [P]; [U] cRider_RenderShadow reads both legs' (unk_8E8 / unk_918) as bone indices |
| 0x10 | `BoardRelativePose` | [O]; [U] cRider_updateSkeleton combines it with the board bone for cRider_doLegIK |

### tSecondaryAnim

| Offset | Member | Evidence |
|---|---|---|
| 0x00 | `IsEnabled` | something is worn there that can blow about (loadRider) |
| 0x10 | `RestRot` | the inverse of the bone's rotation in the cruise pose |
| 0x20 | `RestRotFakie` | the same, riding fakie |

### tIntersectInfo

| Offset | Member | Evidence |
|---|---|---|
| 0x44 | `HitType` | [O] tHitType |
| 0x4C | `Stype` | [O] eSurfaceType |
| 0x50 | `Inst` | [O]; [P] assert "CollideIntersectInfo.Inst == 0"; [U] cRider_updateSplit10 (unk_A30) |
| 0x5C | `Mesh` | [O]; [U] the triangle index (sContact_5398.idx, TriFlags_5398) |
| 0x6C | `u` | [O]; [U] cRider_SetNISGroundVectors (hit f6C -> PatchUV.x) |
| 0x70 | `v` | [O]; [U] cRider_SetNISGroundVectors (hit f70 -> PatchUV.y) |

### tSurfData

| Offset | Member | Evidence |
|---|---|---|
| 0x90 | `SlipFriction` | [O] t2Vector SlipFriction[4] (float[2] each, like fe/heartbeat.h, until a shared header has t2Vector); [U] cGroundMotion_getSlipForce: [i][0] = the slip input, [i][1] = the force; below [0] -> [0][1], above [3] -> [3][1], linear in between |

### tRiderLoader

| Offset | Member | Evidence |
|---|---|---|
| 0x000 | `FileName` | [O] (On Tour's second name; retail keeps one); [U] the file to load |
| 0x100 | `FileOp` | [O]; [U] -1 until cRider_loadRider starts the async load |
| 0x104 | `DataPtr` | [O]; [U] 0, then the loaded data (cRider_loadRider) |

### tRiderLoadList

| Offset | Member | Evidence |
|---|---|---|
| 0x0000 | `LoadList` | [O]; [U] models first, then textures |
| 0x2940 | `MdlLoadNum` | [O]; [R] 0; [U] cRider_addPartModelsToLoadList counts the model files |
| 0x2944 | `TexLoadNum` | [O]; [R] 0; [U] cRider_addPartTexturesToLoadList counts the texture files (after the models) |

### cRiderState

| Offset | Member | Evidence |
|---|---|---|
| 0x000 | `mRelations` | [X] [U] per other rider, by its mAIIndex (cRider_checkOpponentCollisions) |
| 0x0D8 | `CheckID` | [O] cRiderState::CheckID (+0x80 there, after Opponents); [U] set to -1 just before cRiderMetrix_reset (cRider_initAlways), as On Tour's initAlways stores -1 to +0x80 there |
| 0x0DC | `mRubberBandBehind` | [X] cleared on reset (cRider_initAlways); rubber-band threshold, c.lt.s in cComputer_isFarBehind, cComputer_setupWarp |
| 0x0E0 | `mRubberBandAhead` | [X] cleared on reset (cRider_initAlways); rubber-band threshold, c.lt.s in cComputer_isFarAhead |
| 0x0E4 | `mGlueStrengthLevel` | [O] cRiderState::mGlueStrengthLevel (+0x8C there); [U] cComputer_setupWarp: 0 = no warp, 2/3 = catch-up, 1/3 = slow-down, as On Tour's setupWarp tests rider+0x8C |
| 0x0E8 | `PrevRanking` | [O] cRiderState::PrevRanking (+0x90); [R] cRider_setPreviousRanking / getPreviousRanking (On Tour setPreviousRanking: sw a1,0x90); cRider_flagEventPathCheckpoint copies RaceRanking (On Tour RaceRanking, +0x94) into it |
| 0x0EC | `RaceRanking` | [O] cRiderState::RaceRanking (+0x94, after PrevRanking); [U] copied into PrevRanking; the place 0..5: cSSXAudio_SpeakPAPlace switches it to 1,2,4,8,0x10,0x200; cSSXAudio_GetRiderPlaceBit compares it 0..4 |
| 0x0F0 | `PissedOff` | [O] cRiderState::PissedOff (bool at +0x98 there; a word here: cleared with sw on reset, cRider_initAlways); [U] cComputer_checkForAttack tests it before comparing PissedAIIndex |
| 0x0F4 | `LastPunchTick` | [O] cRiderState::LastPunchTick (+0x9C there); [U] cleared on reset; the shove check stores the AI tick here and waits 120 ticks |
| 0x0F8 | `PissedAIIndex` | [O] cRiderState::PissedAIIndex (+0xA0 there); [U] set to -1 on reset; indexes the AI's riders (the opponent this rider is after) |
| 0x0FC | `PissedOffType` | [O] cRiderState::PissedOffType (eBEAggLevel; +0xA4 there, right after PissedAIIndex); [U] cAI_UpdateAggression stores cBEAggressionInterface_getAggression's level here |
| 0x100 | `ShouldCelebrateAtFinish` | [O] cRiderState::ShouldCelebrateAtFinish (+0xA8 there, after PissedOffType); [U] set 1 on reset (cRider_initAlways, as On Tour's stores 1 to +0xA8), cleared when the rider quits (cRider_doFinishEvent) or loses a heat (gamemode.cpp); cFinishLineControl_update picks reaction 1 when it is 1, else 4 |
| 0x110 | `mPosition` | [R] getPosition (cRider_getPosition) |
| 0x120 | `mRotation` | [P] getRotation (unshifted); quaternion, normalised by updateOrientationImplicit |
| 0x130 | `mRootPoseOverridePos` | [X] moved by AddEq by the wall-hit displacement (cWipeoutMotion_resolveThrownBoard) |
| 0x140 | `mRootPoseOverrideRot` | [O] On Tour's BoardOrientation (tPose {P, Q}) sits where mRootPoseOverridePos / this field do (Q, the rotation quaternion; name ours, after [X]'s Pos); [U] cRider_updateSkeleton copies it into the board root bone's rotation when mUseRootPoseOverride is set |
| 0x160 | `RiderRoot` | [O] cRiderState::RiderRoot (+0x100, between BoardOrientation/UseBoardOrientation and Transform, as here); [U] cRider_updateSkeleton builds it from the pose (QuatToMat at +0x160; On Tour: tPose::matrix(this+0x100)); rows side/front/up/position read by cRider::reactToCollision and cRider_doOpponentCollision row[1] (front): dotted with mVelocity (rejected above 277.78) and the launch dir (cRider_isChangeFakieAir); row[2] (up): dotted with the wall / contact normal (cRider::doObjectCollision); its dot with the launch dir must be >= 0 (cRider_isChangeFakieAir) |
| 0x1A0 | `mMatrix` | [P] rows getSide/getFront/getUp (unshifted) + position; built from mRotation/mPosition |
| 0x1E0 | `mVelocity` | [R] getVelocity (cRider_getVelocity); [P] setVelocity |
| 0x2D4 | `SurfaceFlags` | [O] SurfaceFlags (placed by its neighbours); [U] = hit object +0xA (cRider_SetNISGroundVectors) |
| 0x2D8 | `mWasFlipped` | = 0x320 on reset (cRider_OnStartObjectUse) |
| 0x2DC | `mSpinRate` | [X] cleared on transport (cRider_putAt) |
| 0x2E0 | `mFlipRate` | [X] cleared on transport (cRider_putAt) |
| 0x2E4 | `TerminalVelocity` | 4th arg of cAirPredictor_startLaunchIntoAir after a bounce (cRider::doObjectCollision) |
| 0x2E8 | `mPowerUpBoostTimer` | [X] decays each frame (cRider_updateBoost) |
| 0x2F4 | `mUberLevel` | [X] a mode: 5, 10, >= 11 tested |
| 0x2FC | `mBoostStrength` | [X] scales the mass (cRider_getMass) |
| 0x300 | `mTimeScale` | [X] decay rate for 0x2E8-0x2F8 |
| 0x304 | `mBoostMode` | [X] 0..3 |
| 0x308 | `mAllowNaturalAir` | = 1 (ctor) |
| 0x30C | `mBoostMaxSpeed` | [X] = 4000.0 (ctor) |
| 0x310 | `mCheatSteerAlign` | [X] = 0.18 (ctor) |
| 0x314 | `mCheatSpeedLerp` | [X] = 0.015 (ctor) |
| 0x318 | `LegIK` | [O] LegIK (+0xF38); [U] the blend cRider_updateSkeleton passes to cRider_doLegIK |
| 0x31C | `ChatterMag` | cleared on transport (cRider_putAt); lwc1, compared > 0.0f, scales mGroundNormal (cRider_updateSkeleton) |
| 0x320 | `IsRidingFakie` | copied into mWasFlipped (cRider_OnStartObjectUse) |
| 0x324 | `IsGoofyStance` | [X] = cBECharacterInterface_getIsGoofyFoot(interface 2, mAIIndex) (cRider_initAlways) |
| 0x328 | `RailslideMode` | [X] landing state 1..4 from the board-vs-ground angle (cRider_checkRailBoardCollisions); 3/4 rotate the rider +-90 deg about mMatrix.row[2] (cRider_flagEventWipeout) |
| 0x32C | `HandplantMode` | cleared on transport (cRider_putAt) |
| 0x330 | `PressMode` | [X] landing kind: 0 handler path, 1 anim 0x1A, else anim 0x22 (cRider_checkRailBoardCollisions) |
| 0x340 | `PunchVect` | [X] zeroed on transport; dot with the direction to another rider must be > 0 to shove (cRider_checkOpponentCollisions) |
| 0x350 | `PunchStrength` | [X] shove-strength factor (cRider_checkOpponentCollisions) |
| 0x354 | `ReactionEventTick` | [X] = -1 on transport (cRider_putAt) |
| 0x358 | `ReactionEventType` | [X] cleared on transport (cRider_putAt) |
| 0x35C | `ProximityActionDelay` | cleared on transport (cRider_putAt); += 1/60 per frame, compared < 1.0f (cRider_checkForProximityAction) |
| 0x360 | `JumpHeldSec` | [O] cRiderState::JumpHeldSec (+0xF70, after ProximityActionDelay); [U] cRider_checkForPrewind tests it == 0 and sets it to 1.0 as On Tour's checkForPrewind does at +0xF70; the gainFocus of cBoardPressControl / cRailslideControl / cCruiseControl clear it |
| 0x364 | `mAnimFilter` | [U] cRider_loadRider stores one bit per character (1, 4, 0x20, ...; -1 otherwise), as cFERider_init does for cFERider::mAnimFilter; cRiderAnim_mapAIDToGAD passes it as the anim filter (name ours) |
| 0x370 | `mGroundNormal` | [P] getGroundNormal, preview 0x350 (+0x20 assumed); slope = atan2(/xy/, z) in cRider_updateSplit12 |
| 0x380 | `LastGroundNormal` | [O] LastGroundNormal; [U] copy of mGroundNormal taken before the ground probe (cRider_SetNISGroundVectors) |
| 0x390 | `DampGroundNormal` | [O] DampGroundNormal; [U] reference axis for lean rotation: Cross/Dot with the bone side vector (cRider_updateSkeleton) |
| 0x3A0 | `mGroundForward` | [X] Normalize(front minus its mGroundNormal component) (cRider_SetNISGroundVectors) |
| 0x3B0 | `mGroundSide` | [X] Cross(mGroundNormal, unk_3A0); scaled by lean (doLeanPoseAdjust, cRider_SetNISGroundVectors) |
| 0x3C0 | `HalfPipeNormal` | [O] cRiderState::HalfPipeNormal (+0xFD0, between DigDir = mGroundSide and GroundVelocity); [R] cRiderCameraTarget_getHalfPipeNormal returns &rider+0x3C0 (On Tour: cRiderState::getHalfPipeNormal) |
| 0x3D0 | `GroundVelocity` | [O] GroundVelocity (after HalfPipeNormal); [U] hit.v20, or t4vect_Zero on a miss (cRider_SetNISGroundVectors) |
| 0x3E0 | `mImpulse` | [X] damped by 0.98 per frame (cRider_updateSplit3) |
| 0x3F8 | `DigForce` | [O] (after AirBounceyFactor, before InTunnel); cGroundMotion::step stores the slip force here |
| 0x3FC | `InTunnel` | [O] (On Tour bool, +0x100C there) [U] set/isInTunnel; RiderInTunnelFunc sets it |
| 0x400 | `mBoundsMin` | [X] with 0x410: box tested against the view (cRider_renderClip) |
| 0x420 | `mBoundSphere` | [X] tested by the VU0 frustum program |
| 0x430 | `mGroundPolyId` | the terrain patch under the rider (On Tour: PatchRID) |
| 0x438 | `mSurfaceType` | [X] ground material from the hit, -1 mapped to 0 (cRider_SetNISGroundVectors) |
| 0x450 | `TestSurfaceType` | [O] cRiderState::TestSurfaceType (+0x1060, just before SnowOffset as here); [R] the ctor stores -1 right after mShadow, as On Tour's ctor does (sw -1 at +0x1060) |
| 0x454 | `SnowOffset` | Dot(probe - hit.pos, normal): height above ground (cRider_SetNISGroundVectors) |
| 0x460 | `mGroundContactPoint` | [X] [U] ground hit position (cRider_SetNISGroundVectors) |
| 0x470 | `mFinishTime` | [P] preview 0x440 (+0x30): <0 racing, >=0 seconds past the line (isPastFinishLine) |
| 0x474 | `mStartTick` | [P] getStartTick, preview 0x444 (+0x30) |
| 0x478 | `mFinishTick` | [P] getFinishTick, preview 0x448 (+0x30); = now + mPenaltyTicks (cRider_doFinishEvent) |
| 0x47C | `mPenaltyTicks` | [P] getPenaltyTicks, preview 0x44C (+0x30) |
| 0x480 | `mDidNotFinish` | [P] getDidNotFinish, preview 0x450 (+0x30); set by cRider_quitEvent |
| 0x484 | `mEndOfTheWorldTimer` | [O] cRiderState::mEndOfTheWorldTimer (+0x1094, after isDidNotFinish); [U] cComputer_getSpinCmd counts frames with > 15 s of air time in it and sets cmd bit 12 at 31, as On Tour's getSpinCmd does with rider+0x1094 |
| 0x490 | `PathPos` | [O] cRiderState::PathPos (+0x10A0); [U] the nearest AI-path point: cPath_intersectPath1's output in cRider_initPath / updateAIPath / checkAIPathSwitch / switchToResetPath (On Tour updateAIPath: intersectPath(.., this+0x10A0, this+0x10D8, ..)); the reset position (cResetControl_update) |
| 0x4A0 | `IntersectPos` | [O] cRiderState::IntersectPos (+0x10B0); [U] the look-ahead path point cPath_getPathPos(AIPath, PathParam + ahead) (On Tour updateAIPath stores getPathPos at +0x10B0); cRider_setAimTarget copies it to AimTargetPos |
| 0x4B0 | `AimTargetPos` | [O] cRiderState::AimTargetPos (+0x10C0); [U] cRider_setAimTarget writes it (On Tour setAimTarget) |
| 0x4C0 | `PrevPathParam` | [O] (+0x10D0); [U] cRider_updateAIPath: PrevPathParam = PathParam first (On Tour: lwc1 0x10D4 / swc1 0x10D0); the low end of the path-event queries (cComputer_checkForJumpEvent etc.) |
| 0x4C4 | `PathParam` | [O] (+0x10D4); [U] the AI-path position returned by cPath_intersectPath1 (cRider_updateAIPath, initPath, switchToResetPath) |
| 0x4C8 | `PathDistXY` | [O] (+0x10D8); [U] cPath_intersectPath1's distance output; > 500 starts a path switch (cRider_updateAIPath, On Tour kPathStrayDist vs +0x10D8) |
| 0x4CC | `PathHeading` | [O] (+0x10DC); [U] atan2 of IntersectPos - PathPos (cRider_updateAIPath; On Tour fATan2 -> swc1 0x10DC); read by cComputer_attackTargetCruise / avoidTargetCruise |
| 0x4D4 | `MinDistanceLeft` | [O] cRiderState::MinDistanceLeft (+0x10E4, after DistanceLeft = mDistToFinish); [U] the lowest track distance so far: cRider_checkTrackPathEvents fires checkpoints only below it and then lowers it; cRider_initPath sets it with mDistToFinish; > 0 gates the path switches (cRider_updateAIPath / updateTrackPath; On Tour updateAIPath: lwc1 0x10E4) |
| 0x4D8 | `TotalPathDistance` | [O] (+0x10E8); [R] cRider_getTotalPathDistance / cRider_setTotalPathDistance (On Tour getTotalPathDistance: lwc1 0x10E8) |
| 0x4DC | `PathEventsCur` | [O] (+0x10EC, tPathEventNode[12]); [U] cRider_checkTrackPathEvents has the path's getEventsInRange fill up to 0xC entries here and stores the count at 0x59C (NumPathEventsCur = On Tour NumPathEventsCur); cRider_updateTrackPath copies count << 4 bytes |
| 0x59C | `NumPathEventsCur` | [O] NumPathEventsCur, PathEventsCur's count (max 12); [U] set by cRider_checkTrackPathEvents, cleared on reset (cRider_initAlways) |
| 0x5A0 | `ConsecutiveAirFrames` | cleared on reset (cRider_initAlways) |
| 0x5A4 | `VerticalJump` | cleared on reset (cRider_initAlways); [U] read with lwc1 (cRider_getVerticalJump) |
| 0x5A8 | `DidPop` | cleared on reset (cRider_initAlways); [O] cCameraTarget::didPop returns it (bool) |
| 0x5AC | `RidingFlexRail` | cleared on reset (cRider_initAlways); [O] isRidingFlexRail returns it (bool) |
| 0x5B4 | `mSmoothedHeading` | [X] smoothed slope angle (cRider_updateSplit12) |
| 0x5B8 | `mVisitedIds` | [X] [U] the instance ids of the last static-object hits, ended by kInvalidRID (0xFFFFFFFF): the ctor (cRiderState_cRiderState) fills all 64, cRider_objectIntersect writes them (its end marker lands in unk_6B8 when all 64 hits differ), cRider_isIntersecting searches them |

### cRider

| Offset | Member | Evidence |
|---|---|---|
| 0x750 | `mAudioBraking` | [P] getAudioBraking_0_to_1 (bracketed +0x40); cRider_SetNISGroundVectors also writes it as int 0 |
| 0x754 | `mAudioEdging` | [P] getAudioEdging_0_to_1 |
| 0x758 | `mAudioPressure` | [P] getAudioPressure_0_to_1 |
| 0x75C | `mAudioSpeed` | [P] getAudioSpeed_0_to_1 |
| 0x760 | `LastMotionType` | [O] (On Tour cRider, the same order); [U] [0] = cRider_getMotionState(rider) when it changes (cSSXAudio_HandleAIGlide / HandleGlide), [1] written with it (cSSXAudio_BeginRiderSound) |
| 0x768 | `LastSnowType` | [O]; [U] [0] the surface sound id from cSSXAudio_Surface (HandleAIGlide / HandleGlide), [1] HandleCarve's (9 on one cSSXAudio_GetSurfaceProgramType result) |
| 0x770 | `LastLandSpeed` | fed to curve cSSXAudio_landVolumeCurve for the sound volume (cSSXAudio_Land) |
| 0x774 | `mWipeoutSlideHandle` | [P] GetWipeoutSlideHandle (bracketed +0x40) |
| 0x778 | `mWipeoutTumbleHandle` | [P] GetWipeoutTumbleHandle |
| 0x77C | `mRiderHandler` | [P] getRiderHandler (bracketed +0x40) |
| 0x780 | `mAnimModel` | [P] getAnimModel (seen); passed to cAnimModel_addModelPartLOD |
| 0x784 | `mRiderAnim` | [P] getRiderAnim (seen) |
| 0x788 | `mAirPredictor` | [P] getAirPredictor (seen); passed to cAirPredictor_startLaunchIntoAir |
| 0x78C | `mFocusBox` | [O]; [P] getFocusBox (seen); set by cRider_addFocusBox |
| 0x790 | `mMetrix` | [P] getMetrix (seen); set by cRider_addRiderMetrix |
| 0x794 | `ActiveLights` | the world lights that light the rider (updateActiveLights) |
| 0x7C0 | `PlayerIrradiance` | [O] cRider::PlayerIrradiance (tIrradianceInfo, right after ActiveLights[8] there too); [U] cRider_SetRiderLights builds it (one 0xA0-byte block), cRider_renderBody hands it to the graphics manager (slot 69) |
| 0x860 | `mOverlapList` | [O] cRider::OverlapList (cOverlapList*); [R] ctor: new ("OverlapList") cOverlapList; [U] cRider_updateSplit1 reads its deletecount (+0x4) |
| 0x864 | `mLineHint` | [O] cRider::LineHint (tIntHint*); [R] ctor: cMemMan_alloc(0x10, "Line Intersect Hint") |
| 0x868 | `mWallHint` | [O] cRider::WallHint (tIntHint*); [R] ctor: cMemMan_alloc(0x10, "Wall Intersect Hint") |
| 0x86C | `mAIIndex` | [R] getAIIndex (cRider_getAIIndex); also the character/stat lookup index |
| 0x870 | `mViewIndex` | [P] getViewIndex (bracketed +0x114); < 2 = has a split-screen view |
| 0x874 | `mIsHuman` | [R] isHuman (cRider_isHuman, no normalisation: a 4-byte bool); isComputer = !it |
| 0x878 | `mIsActor` | [P] isActor (bracketed +0x114) |
| 0x87C | `mIsLocal` | [P] isLocal (bracketed +0x114) |
| 0x880 | `mLoadStep` | eLoadStep |
| 0x884 | `mRenderFlag` | [P] getRenderFlag (bracketed +0x114) |
| 0x888 | `mSafeRenderTick` | [P] getSafeRenderTick (bracketed +0x114); kSafeRenderTickUnset (-1) = unset (cRider_isSafeToDelete) |
| 0x88C | `mAttachedEmitterFX` | [X] object with its vptr at +0xA4 |
| 0x890 | `mBoltOnFX` | [R] the ctor's new "cBoltOnFXInterface" (vptr at +0xC4) |
| 0x894 | `mLoadList` | the model and texture files while they load, else 0 |
| 0x898 | `mLOD` | [U] 0-2 from camera distance (cRider_updateLOD) |
| 0x89C | `mBoneHips` | [X] index into mAnimModel's 0x20-byte transform array |
| 0x8A0 | `mBoneBoardRoot` | [X] same array |
| 0x8A4 | `mBoneBoardChild` | [X] second bone index into mAnimModel localPos/localRot/bones, like unk_8A0 (cRider_updateSkeleton) |
| 0x8A8 | `mBoneHead` | [X] bone index into mAnimModel+0x30 (0x40-byte matrices, row 3 = position) (cPlayerIndicatorFX_render, cAngerFX_render) |
| 0x8AC | `MidSpineSkelIndex` | [O]; [R] loadRider looks up "middlespine" |
| 0x8B0 | `LHandSkelIndex` | [O] cRider::LHandSkelIndex (+0x1460; On Tour's Head, MidSpine, LHand, LForearm, RHand, RForearm follow BoardChild as here, minus its ski / pole indices); [U] bone index: cPunchFX_update (punching hand), cBoardTrailFX_update and cSpeedBoostFX_update read the bone's matrix through mAnimModel |
| 0x8B4 | `LForearmSkelIndex` | [O]; [R] loadRider looks up "forearmleft" |
| 0x8B8 | `RHandSkelIndex` | [O] cRider::RHandSkelIndex (+0x1468); [U] the other hand, same users as LHandSkelIndex |
| 0x8BC | `RForearmSkelIndex` | [O]; [R] loadRider looks up "forearmright" |
| 0x8C0 | `mUpperBodyBoneMask` | [X] 64-bit; copied to mRiderAnim+0x20 before each cRiderAnimBase_play, then reset to -1 (cRider_checkForPunch, cRider_checkForProximityAction) |
| 0x8C8 | `GraftFromUpperSpine` | [O] cRider::GraftFromUpperSpine (unsigned long long, +0x1478, between GraftFromLowerSpine = mUpperBodyBoneMask and GraftFromClavicles = mHeadBoneMask); [U] 64-bit mask copied to mRiderAnim+0x20 before cRiderAnimBase_play in cRider_checkForReaction, as On Tour's checkForReaction does with +0x1478 |
| 0x8D0 | `mHeadBoneMask` | [X] 64-bit; same use for the wide-glance anims (cRider_checkForProximityAction) |
| 0x8E0 | `RightLeg` | [O] cRider::RightLeg (+0x1490); [P] assert "RightLeg.FootSkelIndex >= 0"; [U] cRider_updateSkeleton: cRider_doLegIK(self, &RightLeg, board * RightLeg.BoardRelativePose (+0x8F0), LegIK), as On Tour's updateSkeleton (+0x1490 / +0x14A0, LegIK +0xF38) RightLeg.FootSkelIndex: a bone index (cRider_RenderShadow) |
| 0x910 | `LeftLeg` | [O] cRider::LeftLeg (+0x14C0); [P] assert "LeftLeg.FootSkelIndex >= 0"; [U] cRider_updateSkeleton: the second cRider_doLegIK (+0x910 / +0x920), as On Tour's (+0x14C0 / +0x14D0) LeftLeg.FootSkelIndex: a bone index (cRider_RenderShadow) |
| 0x9D0 | `mModelOffset` | [X] reset to t4vect_Zero each frame |
| 0x9E0 | `CollideIntersectInfo` | [O] cRider::CollideIntersectInfo (+0x1500, after ResolveOffset = mModelOffset); [P] assert "CollideIntersectInfo.Inst == 0"; [U] cRider::checkObjectCollisions stores the object hit here (On Tour: assert, then this+0x1500); cRider_updateSplit10 passes it to doOnCollideScript |
| 0xA60 | `CollideInfo` | [O] cRider::CollideInfo (+0x1580, before SphereTree = mSphereTree); [U] cRider::checkObjectCollisions stores the collision response here with the hit (On Tour: this+0x1580); cRider_updateSplit10 passes it to doOnCollideScript |
| 0xAA0 | `mSphereTree` | [P] getSphereTree (seen); [O] cRider::SphereTree (cRiderSphereTree*); [U] the motions set its sphMask (+0x28, kInAirSphereMask) |
| 0xAA4 | `mShadowRendered` | [U] the shadow texture was rendered this frame (name ours): cRider_RenderShadow renders it only while clear and sets it, cRider_updateSplit1 clears it each frame and the ctor clears it; On Tour has no member between SphereTree and mBoarderShadow |
| 0xAA8 | `mShadow` | [P] getShadow (seen); drawn by cRider_RenderShadow |
| 0xAAC | `PatchUV` | [O]; [U] cRider_getPatchUV returns its address; the hit's u / v (cRider_SetNISGroundVectors, the wipeout motion); the ctor copies t2vect_Zero |
| 0xAB4 | `TrackPath` | [R] cRider_getTrackPath returns it; [O] cRider::TrackPath (On Tour: TrackPath, AIPath, then the two intersect infos, as here); [U] the lowest track path wins |
| 0xAB8 | `AIPath` | [R] cRider_getAIPath returns it; [O] cRider::AIPath (getAIPath -> cAIPath*); [U] the AI intersects it with mAIPathHint; replay frames store its index |
| 0xABC | `mAIPathHint` | [O] cRider::AIPathIntersect (tPathIntersectInfo*, after AIPath); [R] ctor: cMemMan_alloc(0x20, "AI path intersect info"); [U] NodeID (+0x14) = -1 before cPath_intersectPath |
| 0xAC0 | `mTrackPathHint` | [O] cRider::TrackPathIntersect (tPathIntersectInfo*); [R] ctor: cMemMan_alloc(0x20, "Track path intersect info"); [U] NodeID (+0x14) = -1 |
| 0xAC4 | `mIsInNIS` | [P] IsInNIS (seen); most updates are skipped while set |
| 0xAC8 | `mHasTriggeredSpeechEvents` | set when an anim event fires |
| 0xAE0 | `mScriptCurrPosOffset` | start position (w = 1), zeroed in the ctor (cRider_OnStartObjectUse) |
| 0xAF0 | `mScriptCurrRotX` | start angle, degrees * pi/180 (cRider_OnStartObjectUse) |
| 0xAF4 | `mScriptCurrRotY` | start angle, degrees * pi/180 (cRider_OnStartObjectUse) |
| 0xAF8 | `mScriptCurrRotZ` | start angle, degrees * pi/180 (cRider_OnStartObjectUse) |
| 0xB04 | `mLastSpeed` | speed (cRider_SetNISGroundVectors), 0.0f (cRider_OnStartObjectUse) |
| 0xB08 | `mSoundHandles` | sound ids, -1 = none (cRider_OnEndObjectUse) |
| 0xB18 | `mIsOnScreen` | [P] IsRiderOnScreen, preview 0x9F8 (+0x120 assumed); [U] frustum test result (cRider_renderClip) |
| 0xB20 | `mWipeoutRecoveryMode` | = 1 (ctor); eWipeoutRecoveryMode |
| 0xB28 | `mBoostSourceMask` | [X] = 31 (ctor) |
| 0xB30 | `mStartHandicap` | [X] = 0 (ctor) |
| 0xB34 | `mStatsIndex` | [X] stat column for cBEStatInterface_getCollisionAttrib |
