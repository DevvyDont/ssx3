#ifndef AI_RIDER_H
#define AI_RIDER_H
#pragma interface

// cRider: one snowboarder (player, CPU or mission rider). EA's header was ../source/ai/rider.h
// (preview build assert path).
//
// cRider : cRiderState, cBeing, cScriptObjRider. cRiderState (On Tour) holds the state from 0x000 (On Tour's starts
// with the same opponent table, tOpponentInfo Opponents[4]; retail's has 6). cBeing (object/being.h) is the primary
// base, its vptr at 0x6C0, whose virtuals cRider overrides (rider->getAIIndex()). cScriptObjRider
// (scripter/scriptobjrider.h: cScriptEntity, cScriptObject) is the rider's NIS script object at 0x6D0, whose
// OnStart/OnEndObjectUse, OnInSeqKeyEvent / OnInSeqUpdate and GetAttachedRider cRider overrides. Source: the three
// vtables the destructor (_$_6cRider) installs, [P] the preview's _vt$6cRider / $15cScriptObjRider /
// $13cScriptObject. A real class (`#pragma interface`; the equates after it bind g++'s names to the retail tables);
// cRider's own members follow at their retail offsets, each pinned by CHECK_OFFSET. cBeing is not at offset 0: a
// cRider* converts to a cBeing* with a null test, so code calls the virtuals on the cRider* and reaches the vptr as
// VPTR_AT(rider, sizeof(cRiderState)) (the other two as RIDER_SCRIPTOBJRIDER_VPTR / RIDER_SCRIPTOBJECT_VPTR).
//
// cRider is a *virtual* base of the 31 rider parts of cRiderHandler (ai/riderhandler.h: cGroundMotion,
// cWipeoutMotion, ..., cCheatFX) and so of cPlayer (at +0xE10), cComputer (+0xF50) and cMissionRider; the preview names
// their tables _vt$<Part>$6cRider. It is abstract (slot 20, scorePath, is pure).
//
// Field names come from, in order of strength:
//   [R] a retail accessor body (e.g. cRider_getAIIndex = cRider::getAIIndex: lw v0,0x86C(a0));
//   [P] a preview-build accessor, carried to retail by tools/layout_xlate.py ("seen" = the offset pair
//       was observed in aligned preview/retail code; "bracketed" = between two observed pairs with the
//       same shift) and confirmed by how retail code uses the field;
//   [U] how the matched code uses it (comment says how);
//   [X] andersfischernielsen/ssx3-decomp (MIT), docs/investigation/structs/rider.md: a field map of the
//       same class built from Ghidra, live PCSX2 reads and RAM dumps, matched to ours by offset (their
//       Rider is our cRider: every named offset agrees). Only their high/med-confidence names are used.
// Everything else is unk_XXX. Rename only with evidence, and say which kind.

#include "common.h"
#include "layout.h"
#include "vtable.h"
#include "object/being.h"
#include "scripter/scriptobjrider.h"
#include "bx/math3d.h"
#include "animation/animmodel.h"
#include "render/irradiance.h"
#include "intersect/worldinttypes.h"   // tIntHint
#include "path/pathstarttype.h"

class cRiderAnim;
struct cAirPredictor;
struct sVec4;
struct sXf_LP;
struct tBoundBox;                    // world/worldview.h

struct cAttachedEmitterFX;          // visualfx/attachedemitterfx.h
struct cFocusBox;                   // ai/focusbox.h
struct cBoltOnFXInterface;          // visualfx/boltonfx.h
class cRiderMetrix;
class cRiderHandler;
struct cPlayerShadow;                // render/playershadow.h

// Virtual slots of cRider's primary vtable (_vt$6cRider, retail cRider_vtbl), as used by
// `vt[k].fn(sub + vt[k].delta)` with sub = &self->mVtbl. Names from the preview vtable.
enum {
    kRiderVt_delete = 1,          // deleting destructor (_$_6cRider)
    kRiderVt_getVelocity = 2,
    kRiderVt_isIntersecting = 3,
    kRiderVt_applyBoost = 4,      // (const t4Vector* impulse): cRider_applyBoost
    kRiderVt_getPosition = 5,
    kRiderVt_getTransform = 6,
    kRiderVt_getAIIndex = 7,
    kRiderVt_isHuman = 8,
    kRiderVt_isComputer = 9,
    kRiderVt_transport = 10,
    kRiderVt_resetToPath = 11,
    kRiderVt_vibrationReset = 16,
    kRiderVt_vibrationBump = 17,
    kRiderVt_vibrationRumble = 18,
    kRiderVt_vibrationUpdate = 19
};

// A value that slides towards a target by at most `rate` a frame.
struct cSlider {
    float cur;
    float rate;
    float target;

    // Jumps to v and stays there.
    void Set(float v) { target = v; cur = v; rate = 0.0f; }
    // Slides toward v by newRate a frame from now on.
    void RateSlide(float v, float newRate) { target = v; rate = newRate; }
};
typedef cSlider sRiderChannel; // the old name

// One per rider in the race, indexed by the *other* rider's mAIIndex (cRider_checkOpponentCollisions: rider-vs-rider contact and shove
// timing). 6 of them fill cRider 0x000-0x0D8 exactly: a fixed 6-rider table (docs/subsystems/riders-cap.md).
// It is On Tour's struct tOpponentInfo (0x20: IsValid, IsHuman, XYDist, Theta, CollideTick, OverlapTick, PunchTick,
// ShouldTaunt, LastTauntTick; its two leading bools are words in retail, so retail is 0x24 with the same order).
// [Views group A: IsHuman added at 0x4; the other On Tour names are noted per field, not applied.]
struct sRiderPair {
    int mValid;         // [X] tested as "active" (cRider_checkOpponentCollisions); On Tour IsValid
    int IsHuman;        // 0x04 [O] tOpponentInfo::IsHuman (bool, a word in retail); [U] cAI_RefreshGroupAI fills it with
                        //      that rider's isHuman(); cComputer_myOpponentIndex tests it with mValid (view
                        //      sComputer_0010D8F8::b)
    float mDistance;       // [X] distance to that rider, compared < 1000 (cRider_checkForProximityAction); On Tour XYDist
    float mAngle;       // [X] bearing to that rider; minus the heading, wrapped to +-pi (cRider_checkForProximityAction); On Tour Theta
    int CollideTick;         // a tick (cRider_checkOpponentCollisions); On Tour CollideTick
    int OverlapTick;         // a tick (cRider_checkOpponentCollisions); On Tour OverlapTick
    int PunchTick;         // a tick (cRider_checkOpponentCollisions); On Tour PunchTick
    int mAggressive;         // [X] tested nonzero (cRider_checkForProximityAction); On Tour ShouldTaunt
    int LastTauntTick;  // 0x20 [O] tOpponentInfo::LastTauntTick (after ShouldTaunt = mAggressive, as here); [U] the
                        //      tick of the last taunt glance, compared against now - 600
                        //      (cRider_checkForProximityAction)
};

CHECK_OFFSET(sRiderPair, mValid, 0x00);
CHECK_OFFSET(sRiderPair, IsHuman, 0x04);
CHECK_OFFSET(sRiderPair, mDistance, 0x08);
CHECK_OFFSET(sRiderPair, mAngle, 0x0C);
CHECK_OFFSET(sRiderPair, CollideTick, 0x10);
CHECK_OFFSET(sRiderPair, OverlapTick, 0x14);
CHECK_OFFSET(sRiderPair, PunchTick, 0x18);
CHECK_OFFSET(sRiderPair, mAggressive, 0x1C);
CHECK_OFFSET(sRiderPair, LastTauntTick, 0x20);
CHECK_SIZE(sRiderPair, 0x24);

struct cTrackPath;
struct cAIPath;
struct tInstanceRecord;
struct tPatchRecord;
struct tSplineRecord;
struct bxSphereTree;
struct cRiderSphereTree;      // intersect/riderspheretree.h
struct tPathIntersectInfo;    // path/basepath.h
struct cOverlapList;          // intersect/overlaplist.h
struct cScriptPlayerEntity;   // inseq/scriptplayerentity.h

// A path event's type (tPathEventNode::Type). [O] On Tour's enum tPathEventType, names and values. [U]
// cRider_flagEventPathEvent finishes the race on 1 and marks a replay chapter on 11 (cReplay_eventChapter); the
// computer's look-ahead finds 15, 16, 17 and 19 in cComputer_checkForRail, checkForJumpEvent, checkForSpeedZone and
// checkForBoardPress.
enum tPathEventType {
    PE_Null = 0, PE_FinishLine = 1, PE_Lap = 2, PE_Start = 3, PE_Shortcut = 4, PE_ShortcutOut = 5, PE_NearlyDone = 6,
    PE_OutOfGate = 7, PE_Tunnel = 8, PE_HalfWayPoint = 9, PE_End = 10, PE_Chapter = 11, PE_ResetZoneStart = 12,
    PE_DisableReset = 13, PE_ResetZoneEnd = 14, PE_Railslide = 15, PE_Jump = 16, PE_SpeedZone = 17, PE_UserFork = 18,
    PE_BoardPress = 19, PE_Fork = 20, PE_Num = 21
};

// One path event in range (On Tour struct tPathEventNode, size 0x10; path/basepath.h only forward-declares it). cRider
// keeps 12 of them at 0x4DC (PathEventsCur). Layout [O]; [U] cPath_getEventsInRange copies these 16-byte entries
// out of cPath::Events, and cRider_updateTrackPath copies count << 4 bytes.
struct tPathEventNode {
    int Type;           // 0x0 [O] tPathEventType
    int Arg;            // 0x4 [O]
    float ParamStart;   // 0x8 [O]; [U] the event walks' range start
    float ParamEnd;     // 0xC [O]; [U] the event walks' range end
};

// cRider::tLegInfo (On Tour, nested in cRider; size 0x30). [P] the preview asserts "RightLeg.ThighSkelIndex >= 0",
// "RightLeg.CalfSkelIndex >= 0", "RightLeg.FootSkelIndex >= 0" (and the LeftLeg ones) name the members.
struct tLegInfo {
    int ThighSkelIndex;     // 0x00 [O] [P]
    int CalfSkelIndex;      // 0x04 [O] [P]
    int FootSkelIndex;      // 0x08 [O] [P]; [U] cRider_RenderShadow reads both legs' (unk_8E8 / unk_918) as bone indices
    tPose BoardRelativePose; // 0x10 [O]; [U] cRider_updateSkeleton combines it with the board bone for cRider_doLegIK
};

// A ray / sphere-tree hit (On Tour struct tIntersectInfo, size 0x80; wscript/wscriptman.h only forward-declares it).
// cRider keeps its last object hit at 0x9E0 (CollideIntersectInfo). Retail confirms Ipos / Inorm / Ivel / Inst / Mesh
// (sContact_5398 pos / normal / vel / surf / idx in cRider_checkObjectCollisions) and u / v (copied to cRider 0xAAC /
// 0xAB0 by cRider_SetNISGroundVectors); the rest is [O] only.
struct tIntersectInfo {
    t4Vector Ipos;              // 0x00 [O] [U]
    t4Vector Inorm;             // 0x10 [O] [U]
    t4Vector Ivel;              // 0x20 [O] [U]
    t4Vector Iangvel;           // 0x30 [O]
    float Iparam;               // 0x40 [O]
    int HitType;                // 0x44 [O] tHitType
    bxSphereTree* SphTree;      // 0x48 [O]
    int Stype;                  // 0x4C [O] eSurfaceType
    tInstanceRecord* Inst;      // 0x50 [O]; [P] assert "CollideIntersectInfo.Inst == 0"; [U] cRider_updateSplit10 (unk_A30)
    tPatchRecord* Patch;        // 0x54 [O]
    tSplineRecord* Spline;      // 0x58 [O]
    int Mesh;                   // 0x5C [O]; [U] the triangle index (sContact_5398.idx, TriFlags_5398)
    int Face;                   // 0x60 [O]
    int Seg;                    // 0x64 [O]
    float T;                    // 0x68 [O]
    float u;                    // 0x6C [O]; [U] cRider_SetNISGroundVectors (hit f6C -> PatchUV.x)
    float v;                    // 0x70 [O]; [U] cRider_SetNISGroundVectors (hit f70 -> PatchUV.y)

    // A patch's m_sSurfaceFlags (EA's names, [O]; there they return bool).
    static int isPatchBoostSurface(short flags) { return flags & 0x10; }
    static int isPatchOrientableSurface(short flags) { return flags & 0x8; }
    static int isPatchResetSurface(short flags) { return flags & 0x2; }
};

// A collision response (On Tour struct tCollideInfo, size 0x40). [U] sInfo_5398 {pos, dir, normal, speed}
// (cRider_checkObjectCollisions builds it: contact pos, normalised velocity, contact normal, closing speed).
struct tCollideInfo {
    t4Vector Pos;               // 0x00 [O] [U]
    t4Vector Direct;            // 0x10 [O] [U]
    t4Vector Reflect;           // 0x20 [O] [U]
    float Vel;                  // 0x30 [O] [U]
};

// tIntHint (cRider's mLineHint / mWallHint): intersect/worldinttypes.h.

// One snow surface's physics and effects settings (On Tour struct tSurfData, 0xB0). [Staged by views group A.]
// cGroundMotion_getSlipForce (On Tour getSlipForce(const tSurfData* snow, float v, float gforce)) reads SlipFriction at
// 0x90: four (x, y) points of a piecewise-linear curve (view sHpCfg_13CCF0 / sCurvePt_13CCF0 in
// src/ai/control/handplantcontrol.cpp). Retail 0x90 is On Tour's 0x90 (On Tour's one bool, IsResetSurface, is padded
// to a word there too), so the other members are placed at On Tour's offsets, [O] only until a retail use confirms them.
struct tSurfData {
    float Gravity;                  // 0x00 [O]
    float TerminalVelocity;         // 0x04 [O]
    float Dig;                      // 0x08 [O]
    float MaxLeanAngle;             // 0x0C [O]
    float AirHeight;                // 0x10 [O]
    float PowderDepth1G;            // 0x14 [O]
    float PowderDepth3G;            // 0x18 [O]
    float PowderDamping;            // 0x1C [O]
    float AutoBoostSpeed;           // 0x20 [O]
    float AutoBoostFactor;          // 0x24 [O]
    float SlopeFactorHeadMult;      // 0x28 [O]
    float BackTurnHeadMult;         // 0x2C [O]
    float TurnKickFlare;            // 0x30 [O]
    float TurnHeadAdjustRate;       // 0x34 [O]
    float TurnAdjustRate;           // 0x38 [O]
    float LandingHardness;          // 0x3C [O]
    float MaxLandingPenetrationVel; // 0x40 [O]
    int IsResetSurface;             // 0x44 [O] bool
    float WakeAlpha;                // 0x48 [O]
    float WakeSpeed;                // 0x4C [O]
    int CloudySprayActive;          // 0x50 [O]
    float CloudySprayMaxHeight;     // 0x54 [O]
    int ParticleSnowTrailActive;    // 0x58 [O]
    float SnowBuildupAmount;        // 0x5C [O]
    int ImpactActive;               // 0x60 [O]
    int ImpactLarge;                // 0x64 [O]
    float ImpactMultiplier;         // 0x68 [O]
    float RockSprayChance;          // 0x6C [O]
    float SmallChunkySprayChanceScale; // 0x70 [O]
    float LargeChunkySprayChanceScale; // 0x74 [O]
    int ChunksUseWakeVelocity;      // 0x78 [O]
    float MinChunkWakeVelocityMult; // 0x7C [O]
    float MaxChunkWakeVelocityMult; // 0x80 [O]
    int HasVeryTightTurnWake;       // 0x84 [O]
    int GrindingParticles;          // 0x88 [O]
    int GrindingSparks;             // 0x8C [O]
    t2Vector SlipFriction[4];       // 0x90 [O] a curve (cfmGraphEval): km/h -> the share of the speed lost a second
};

CHECK_OFFSET(tSurfData, Gravity, 0x00);
CHECK_OFFSET(tSurfData, TerminalVelocity, 0x04);
CHECK_OFFSET(tSurfData, Dig, 0x08);
CHECK_OFFSET(tSurfData, MaxLeanAngle, 0x0C);
CHECK_OFFSET(tSurfData, AirHeight, 0x10);
CHECK_OFFSET(tSurfData, PowderDepth1G, 0x14);
CHECK_OFFSET(tSurfData, PowderDepth3G, 0x18);
CHECK_OFFSET(tSurfData, PowderDamping, 0x1C);
CHECK_OFFSET(tSurfData, AutoBoostSpeed, 0x20);
CHECK_OFFSET(tSurfData, AutoBoostFactor, 0x24);
CHECK_OFFSET(tSurfData, SlopeFactorHeadMult, 0x28);
CHECK_OFFSET(tSurfData, BackTurnHeadMult, 0x2C);
CHECK_OFFSET(tSurfData, TurnKickFlare, 0x30);
CHECK_OFFSET(tSurfData, TurnHeadAdjustRate, 0x34);
CHECK_OFFSET(tSurfData, TurnAdjustRate, 0x38);
CHECK_OFFSET(tSurfData, LandingHardness, 0x3C);
CHECK_OFFSET(tSurfData, MaxLandingPenetrationVel, 0x40);
CHECK_OFFSET(tSurfData, IsResetSurface, 0x44);
CHECK_OFFSET(tSurfData, WakeAlpha, 0x48);
CHECK_OFFSET(tSurfData, WakeSpeed, 0x4C);
CHECK_OFFSET(tSurfData, CloudySprayActive, 0x50);
CHECK_OFFSET(tSurfData, CloudySprayMaxHeight, 0x54);
CHECK_OFFSET(tSurfData, ParticleSnowTrailActive, 0x58);
CHECK_OFFSET(tSurfData, SnowBuildupAmount, 0x5C);
CHECK_OFFSET(tSurfData, ImpactActive, 0x60);
CHECK_OFFSET(tSurfData, ImpactLarge, 0x64);
CHECK_OFFSET(tSurfData, ImpactMultiplier, 0x68);
CHECK_OFFSET(tSurfData, RockSprayChance, 0x6C);
CHECK_OFFSET(tSurfData, SmallChunkySprayChanceScale, 0x70);
CHECK_OFFSET(tSurfData, LargeChunkySprayChanceScale, 0x74);
CHECK_OFFSET(tSurfData, ChunksUseWakeVelocity, 0x78);
CHECK_OFFSET(tSurfData, MinChunkWakeVelocityMult, 0x7C);
CHECK_OFFSET(tSurfData, MaxChunkWakeVelocityMult, 0x80);
CHECK_OFFSET(tSurfData, HasVeryTightTurnWake, 0x84);
CHECK_OFFSET(tSurfData, GrindingParticles, 0x88);
CHECK_OFFSET(tSurfData, GrindingSparks, 0x8C);
CHECK_OFFSET(tSurfData, SlipFriction, 0x90);
CHECK_SIZE(tSurfData, 0xB0);

// One file of the rider's model / texture load list (On Tour struct tRiderLoader, 0x20C: origFileName[256],
// FileName[256], FileOp, DataPtr, processingState). Retail's is 0x108, one name and the two words: [U] cRider_addPartModelsToLoadList /
// cRider_addPartTexturesToLoadList strcpy the name, store -1 and 0 and qsort the entries with a 264-byte stride; cRider_loadRider polls
// +0x100 and reads +0x104. [Staged by views2 group A.]
struct tRiderLoader {
    char FileName[256];             // 0x000 [O] (On Tour's second name; retail keeps one); [U] the file to load
    int FileOp;                     // 0x100 [O]; [U] -1 until cRider_loadRider starts the async load
    void* DataPtr;                  // 0x104 [O]; [U] 0, then the loaded data (cRider_loadRider)
};

CHECK_OFFSET(tRiderLoader, FileName, 0x000);
CHECK_OFFSET(tRiderLoader, FileOp, 0x100);
CHECK_OFFSET(tRiderLoader, DataPtr, 0x104);
CHECK_SIZE(tRiderLoader, 0x108);

// The rider's load list (On Tour struct tRiderLoadList: tRiderLoader LoadList[40]; int MdlLoadNum; int TexLoadNum).
// [R] cRider_loadRider: cMemMan_alloc(0x2948, "LoadList") into cRider::mLoadList, zeroes 0x2940 / 0x2944, adds the
// model files (cRider_addPartModelsToLoadList, counting MdlLoadNum) and then the texture files after them (cRider_addPartTexturesToLoadList, counting
// TexLoadNum). [Staged by views2 group A.]
struct tRiderLoadList {
    tRiderLoader LoadList[40];      // 0x0000 [O]; [U] models first, then textures
    int MdlLoadNum;                 // 0x2940 [O]; [R] 0; [U] cRider_addPartModelsToLoadList counts the model files
    int TexLoadNum;                 // 0x2944 [O]; [R] 0; [U] cRider_addPartTexturesToLoadList counts the texture files (after the models)
};

CHECK_OFFSET(tRiderLoadList, LoadList, 0x0000);
CHECK_OFFSET(tRiderLoadList, MdlLoadNum, 0x2940);
CHECK_OFFSET(tRiderLoadList, TexLoadNum, 0x2944);
CHECK_SIZE(tRiderLoadList, 0x2948);

// How the rider moves, and what the player controls (cRiderHandler::MotionState, ControlState). On Tour's names; the
// retail game has them as strings (cRiderHandler_motionStateNames, cRiderHandler_ControlStateNames).
enum eMotionState {
    MS_Ground = 0, MS_Air = 1, MS_Wipeout = 2, MS_Static = 3, MS_Railslide = 4, MS_Handplant = 5, MS_Num = 6
};
enum eControlState {
    CS_Cruise = 0, CS_BoardPress = 1, CS_Prewind = 2, CS_Bump = 3, CS_NaturalAir = 4, CS_Spin = 5, CS_Gate = 6,
    CS_Railslide = 7, CS_Wipeout = 8, CS_Reset = 9, CS_FinishLine = 10, CS_Handplant = 11, CS_UberGrind = 12,
    CS_Void = 13, CS_Num = 14
};

// The enums of cRiderState's members, from On Tour's cRiderState (the member's type there).
// mGlueStrengthLevel: [O] enum eGlueStrengthLevel, names and values; [U] cComputer_setupWarp catches up for 2 / 3 and
// slows down for 1 / 3.
enum eGlueStrengthLevel {
    AI_GLUE_NONE = 0, AI_GLUE_SLOWDOWN = 1, AI_GLUE_SPEEDUP = 2, AI_GLUE_ALL = 3, AI_GLUE_MaxNum = 4
};
// mUberLevel: [O] On Tour's cRiderState::UberState, enum eUberState, names and values. [U] each landed uber trick
// raises it by one up to 10 (cUberGrindControl_update), where mUberTimer starts; cRider drops it back to 5 when the
// timer runs out; super-uber tricks start at 6 (ridermetrix); the cheat sets 11 (cCheatFX_update).
enum eUberState {
    eUS_None = 0, eUS_UberCapable = 1, eUS_Uber = 2, eUS_UberTwo = 3, eUS_UberThree = 4, eUS_SuperUberCapable = 5,
    eUS_SuperUber = 6, eUS_SuperUberTwo = 7, eUS_SuperUberThree = 8, eUS_SuperUberFour = 9, eUS_SuperUberMax = 10,
    eUS_UltraUber = 11
};
// mBoostMode: [O] enum eBoostMode, names and values. [U] the meter does not burn in 0 (cRider_setupBoostWarp) and gains
// nothing in 3 (cRider_flagEventBoostPowerUp).
enum eBoostMode { kBOOST_Unlimited = 0, kBOOST_Normal = 1, kBOOST_ExtraLeaky = 2, kBOOST_Off = 3 };
// PissedOffType: [O] enum eBEAggLevel (On Tour's cBEAggressionInterface::getAggression returns it), names and values.
// [U] cAI_UpdateAggression starts a chase at 4; cComputer_checkForPunching punches from 3.
enum eBEAggLevel { kAGG_NONE = 0, kAGG_MILD = 1, kAGG_MOD = 2, kAGG_HARD = 3, kAGG_CHASE = 4, kAGG_NUMLEVELS = 5 };
// RailslideMode: [O] enum eRailslideMode, names and values. [U] changeFakieBoardPress swaps 1 and 2 (riding, fakie);
// 3 and 4 turn the rider 90 degrees one way or the other (cRider_flagEventWipeout).
enum eRailslideMode { kRSM_None = 0, kRSM_Riding = 1, kRSM_Fakie = 2, kRSM_FS = 3, kRSM_BS = 4, kRSM_Num = 5 };
// ReactionEventType: [O] enum eReactionType (On Tour's cRiderState::ReactionEventType), names and values. [U]
// cRider_checkForReaction plays the cheer for 1 .. 3 (cSSXAudio_SpeakCheer for 1 and 2), the sulk for 4 and one
// animation for both 5 and 6, as On Tour's checkForReaction does.
enum eReactionType {
    kREACT_None = 0, kREACT_Pos = 1, kREACT_UberPos = 2, kREACT_EarnComboPos = 3, kREACT_Neg = 4, kREACT_UberOn = 5,
    kREACT_UberOff = 6
};
// checkForReset's automatic-reset kind: [O] enum eAutoReset (On Tour's cRider::checkForReset(bool, eAutoReset)),
// names and values. [U] cRider_checkForReset records the auto-reset metric (cRiderMetrix_evAutoResetSurface) for 1 and
// 4, as On Tour's does.
enum eAutoReset { eAR_None = 0, eAR_ResetSurface = 1, eAR_Stuck = 2, eAR_UberWipeout = 3, eAR_Scripted = 4 };
// HandplantMode: [O] enum eHandplantMode, names and values. [U] the first index of the handplant anim table
// (kHandplantAnim[7][2], riderhandler.h).
enum eHandplantMode {
    kHM_None = 0, kHM_Enter = 1, kHM_Balance = 2, kHM_TransitionReflect = 3, kHM_ExitBalanceThrough = 4,
    kHM_ExitBalanceReflect = 5, kHM_ExitBalanceCenter = 6, kHM_Num = 7
};
// PressMode: [O] enum ePressMode, names and values (On Tour adds kPM_SkiPivot 3). [U] cRider_checkRailBoardCollisions
// lands with kAID_NoseLand for 1 and kAID_TailLand for 2.
enum ePressMode { kPM_None = 0, kPM_Nose = 1, kPM_Tail = 2 };
// mSurfaceType: [O] On Tour's cRiderState::SurfaceType, enum eSurfaceType, names and values. [P] eST_Num 19 rows in
// cSurfPropCache (util/surfprop.h); [U] ice (4) plays kAID_CruiseIce (cCruiseControl_update); a wipeout on rock (18)
// ends in a reset (cWipeoutControl_updateGround); the air predictor's give-up landing is 13.
enum eSurfaceType {
    eST_Undefined = -1, eST_Snow_Packed = 0, eST_Default = 0, eST_Snow_Loose = 1, eST_Snow_Powder = 2,
    eST_Snow_DeepPowder = 3, eST_Ice_Surface = 4, eST_Water_Surface = 5, eST_Slush_Surface = 6, eST_Rock_Surface = 7,
    eST_Gravel_Surface = 8, eST_Wood_Surface = 9, eST_Metal_Surface = 10, eST_Glass_Surface = 11,
    eST_Sand_Surface = 12, eST_Impassable = 13, eST_BlackIce = 14, eST_Grass = 15, eST_Pavement = 16,
    eST_Concrete = 17, eST_Rock_WipeOut = 18, eST_Num = 19
};

// cRiderState: the first 0x6C0 bytes of a cRider, its race and motion state. [O] On Tour's cRider : cRiderState
// (size 0x12D0 there, at +0x0), starting with tOpponentInfo Opponents[4] (here sRiderPair mRelations[6]).
struct cRiderState {
    cRiderState() __asm__("cRiderState_cRiderState");
    int getSurfaceType() const { return mSurfaceType; }
    /* 0x000 */ sRiderPair mRelations[6]; // [X] [U] per other rider, by its mAIIndex (cRider_checkOpponentCollisions)
    /* 0x0D8 */ int CheckID; // [O] cRiderState::CheckID (+0x80 there, after Opponents); [U] set to -1 just before
                // cRiderMetrix_reset (cRider_initAlways), as On Tour's initAlways stores -1 to +0x80 there
    /* 0x0DC */ float mRubberBandBehind; // [X] cleared on reset (cRider_initAlways); rubber-band threshold, c.lt.s in cComputer_isFarBehind, cComputer_setupWarp
    /* 0x0E0 */ float mRubberBandAhead; // [X] cleared on reset (cRider_initAlways); rubber-band threshold, c.lt.s in cComputer_isFarAhead
    /* 0x0E4 */ int mGlueStrengthLevel; // [O] cRiderState::mGlueStrengthLevel (+0x8C there); [U] cComputer_setupWarp: 0 = no warp, 2/3 = catch-up, 1/3 = slow-down, as On Tour's setupWarp tests rider+0x8C
    /* 0x0E8 */ int PrevRanking; // [O] cRiderState::PrevRanking (+0x90); [R] cRider_setPreviousRanking / getPreviousRanking (On Tour setPreviousRanking: sw a1,0x90); cRider_flagEventPathCheckpoint copies RaceRanking (On Tour RaceRanking, +0x94) into it
    /* 0x0EC */ int RaceRanking; // [O] cRiderState::RaceRanking (+0x94, after PrevRanking); [U] copied into PrevRanking; the place 0..5: cSSXAudio_SpeakPAPlace switches it to 1,2,4,8,0x10,0x200; cSSXAudio_GetRiderPlaceBit compares it 0..4
    /* 0x0F0 */ int PissedOff; // [O] cRiderState::PissedOff (bool at +0x98 there; a word here: cleared with sw on reset, cRider_initAlways); [U] cComputer_checkForAttack tests it before comparing PissedAIIndex
    /* 0x0F4 */ int LastPunchTick; // [O] cRiderState::LastPunchTick (+0x9C there); [U] cleared on reset; the shove check stores the AI tick here and waits 120 ticks
    /* 0x0F8 */ int PissedAIIndex; // [O] cRiderState::PissedAIIndex (+0xA0 there); [U] set to -1 on reset; indexes the AI's riders (the opponent this rider is after)
    /* 0x0FC */ int PissedOffType; // [O] cRiderState::PissedOffType (eBEAggLevel; +0xA4 there, right after PissedAIIndex); [U] cAI_UpdateAggression stores cBEAggressionInterface_getAggression's level here
    /* 0x100 */ int ShouldCelebrateAtFinish; // [O] cRiderState::ShouldCelebrateAtFinish (+0xA8 there, after
                // PissedOffType); [U] set 1 on reset (cRider_initAlways, as On Tour's stores 1 to +0xA8), cleared
                // when the rider quits (cRider_doFinishEvent) or loses a heat (gamemode.cpp); cFinishLineControl_update
                // picks reaction 1 when it is 1, else 4
    /* 0x104 */ char unk_104[0xC];
    /* 0x110 */ t4Vector mPosition; // [R] getPosition (cRider_getPosition)
    /* 0x120 */ t4Vector mRotation; // [P] getRotation (unshifted); quaternion, normalised by updateOrientationImplicit
    /* 0x130 */ t4Vector mRootPoseOverridePos; // [X] moved by AddEq by the wall-hit displacement (cWipeoutMotion_resolveThrownBoard)
    /* 0x140 */ t4Vector mRootPoseOverrideRot; // [O] On Tour's BoardOrientation (tPose {P, Q}) sits where
                // mRootPoseOverridePos / this field do (Q, the rotation quaternion; name ours, after [X]'s Pos);
                // [U] cRider_updateSkeleton copies it into the board root bone's rotation when
                // mUseRootPoseOverride is set
    /* 0x150 */ int mUseRootPoseOverride; // [X]
    /* 0x154 */ char unk_154[0xC];
    /* 0x160 */ t4Matrix RiderRoot; // [O] cRiderState::RiderRoot (+0x100, between BoardOrientation/UseBoardOrientation and Transform, as here);
                // [U] cRider_updateSkeleton builds it from the pose (QuatToMat at +0x160; On Tour: tPose::matrix(this+0x100));
                // rows side/front/up/position read by cRider_reactToCollision and cRider_doOpponentCollision
                // row[1] (front): dotted with mVelocity (rejected above 277.78) and the launch dir (cRider_isChangeFakieAir);
                // row[2] (up): dotted with the wall / contact normal (cRider_doObjectCollision); its dot with the launch dir
                // must be >= 0 (cRider_isChangeFakieAir)
    /* 0x1A0 */ t4Matrix mMatrix; // [P] rows getSide/getFront/getUp (unshifted) + position; built from mRotation/mPosition
    /* 0x1E0 */ t4Vector mVelocity; // [R] getVelocity (cRider_getVelocity); [P] setVelocity
    // The names are On Tour's, whose cRiderState has the same 19 in this order. mSlewed is the old way to say them.
    union {
        /* 0x1F0 */ cSlider mSlewed[19];
        struct {
            cSlider Lean;               // [0]
            cSlider AnimLean;           // [1]
            cSlider TiltBwd;            // [2]
            cSlider Brake;              // [3]
            cSlider Crouch;             // [4]
            cSlider RailBalance;        // [5]
            cSlider AnimRailBalance;    // [6]
            cSlider HandplantBalance;   // [7]
            cSlider HandplantTilt;      // [8]
            cSlider RailBoardTolScale;  // [9]
            cSlider BoardPressInto;     // [10]
            cSlider BoardPressBal;      // [11]
            cSlider BoardPressPivot;    // [12]
            cSlider AirAdjRotFB;        // [13]
            cSlider AirAdjRotLR;        // [14]
            cSlider PrewindSpin;        // [15]
            cSlider PrewindFlip;        // [16]
            cSlider BoardAlign;         // [17]
            cSlider KneeOffset;         // [18]
        };
    };
    /* 0x2D4 */ short SurfaceFlags; // [O]; the m_sSurfaceFlags of the patch the rider is on
    /* 0x2D6 */ char unk_2D6[0x2];
    /* 0x2D8 */ int mWasFlipped; // = 0x320 on reset (cRider_OnStartObjectUse)
    /* 0x2DC */ float mSpinRate; // [X] cleared on transport (cRider_putAt)
    /* 0x2E0 */ float mFlipRate; // [X] cleared on transport (cRider_putAt)
    /* 0x2E4 */ float TerminalVelocity; // 4th arg of cAirPredictor_startLaunchIntoAir after a bounce (cRider_doObjectCollision)
    /* 0x2E8 */ float mPowerUpBoostTimer; // [X] decays each frame (cRider_updateBoost)
    /* 0x2EC */ float mPowerUpTrickTimer; // [X]
    /* 0x2F0 */ float mUberTimer; // [X]
    /* 0x2F4 */ int mUberLevel; // [X] a mode: 5, 10, >= 11 tested
    /* 0x2F8 */ float BoostPowerBar;
    /* 0x2FC */ float mBoostStrength; // [X] scales the mass (cRider_getMass)
    /* 0x300 */ float mTimeScale; // [X] decay rate for 0x2E8-0x2F8
    /* 0x304 */ int mBoostMode; // [X] 0..3
    /* 0x308 */ int mAllowNaturalAir; // = 1 (ctor)
    /* 0x30C */ float mBoostMaxSpeed; // [X] = 4000.0 (ctor)
    /* 0x310 */ float mCheatSteerAlign; // [X] = 0.18 (ctor)
    /* 0x314 */ float mCheatSpeedLerp; // [X] = 0.015 (ctor)
    /* 0x318 */ float LegIK; // [O] LegIK (+0xF38); [U] the blend cRider_updateSkeleton passes to cRider_doLegIK
    /* 0x31C */ float ChatterMag; // cleared on transport (cRider_putAt); lwc1, compared > 0.0f, scales mGroundNormal (cRider_updateSkeleton)
    /* 0x320 */ int IsRidingFakie; // copied into mWasFlipped (cRider_OnStartObjectUse)
    /* 0x324 */ int IsGoofyStance; // [X] = cBECharacterInterface_getIsGoofyFoot(interface 2, mAIIndex) (cRider_initAlways)
    /* 0x328 */ int RailslideMode; // [X] landing state 1..4 from the board-vs-ground angle (cRider_checkRailBoardCollisions); 3/4 rotate the rider +-90 deg about mMatrix.row[2] (cRider_flagEventWipeout)
    /* 0x32C */ int HandplantMode; // cleared on transport (cRider_putAt)
    /* 0x330 */ int PressMode; // [X] landing kind: 0 handler path, 1 anim 0x1A, else anim 0x22 (cRider_checkRailBoardCollisions)
    /* 0x334 */ char unk_334[0xC];
    /* 0x340 */ t4Vector PunchVect; // [X] zeroed on transport; dot with the direction to another rider must be > 0 to shove (cRider_checkOpponentCollisions)
    /* 0x350 */ float PunchStrength; // [X] shove-strength factor (cRider_checkOpponentCollisions)
    /* 0x354 */ int ReactionEventTick; // [X] = -1 on transport (cRider_putAt)
    /* 0x358 */ int ReactionEventType; // [X] cleared on transport (cRider_putAt)
    /* 0x35C */ float ProximityActionDelay; // cleared on transport (cRider_putAt); += 1/60 per frame, compared < 1.0f (cRider_checkForProximityAction)
    /* 0x360 */ float JumpHeldSec; // [O] cRiderState::JumpHeldSec (+0xF70, after ProximityActionDelay); [U] cRider_checkForPrewind tests it == 0 and sets it to 1.0 as On Tour's checkForPrewind does at +0xF70; the gainFocus of cBoardPressControl / cRailslideControl / cCruiseControl clear it
    /* 0x364 */ unsigned int mAnimFilter; // [U] cRider_loadRider stores one bit per character (1, 4, 0x20, ...;
                                          //   -1 otherwise), as cFERider_init does for cFERider::mAnimFilter;
                                          //   cRiderAnim_mapAIDToGAD passes it as the anim filter (name ours)
    /* 0x368 */ char unk_368[0x8];
    /* 0x370 */ t4Vector mGroundNormal; // [P] getGroundNormal, preview 0x350 (+0x20 assumed); slope = atan2(|xy|, z) in cRider_updateSplit12
    /* 0x380 */ t4Vector LastGroundNormal; // [O] LastGroundNormal; [U] copy of mGroundNormal taken before the ground probe (cRider_SetNISGroundVectors)
    /* 0x390 */ t4Vector DampGroundNormal; // [O] DampGroundNormal; [U] reference axis for lean rotation: Cross/Dot with the bone side vector (cRider_updateSkeleton)
    /* 0x3A0 */ t4Vector mGroundForward; // [X] Normalize(front minus its mGroundNormal component) (cRider_SetNISGroundVectors)
    /* 0x3B0 */ t4Vector mGroundSide; // [X] Cross(mGroundNormal, unk_3A0); scaled by lean (doLeanPoseAdjust, cRider_SetNISGroundVectors)
    /* 0x3C0 */ t4Vector HalfPipeNormal; // [O] cRiderState::HalfPipeNormal (+0xFD0, between DigDir = mGroundSide and GroundVelocity); [R] cRiderCameraTarget_getHalfPipeNormal returns &rider+0x3C0 (On Tour: cRiderState::getHalfPipeNormal)
    /* 0x3D0 */ t4Vector GroundVelocity; // [O] GroundVelocity (after HalfPipeNormal); [U] hit.v20, or t4vect_Zero on a miss (cRider_SetNISGroundVectors)
    /* 0x3E0 */ t4Vector mImpulse; // [X] damped by 0.98 per frame (cRider_updateSplit3)
    /* 0x3F0 */ float mImpactAccum; // [X]
    /* 0x3F4 */ float mImpactAccum2; // [X]
    /* 0x3F8 */ float DigForce; // [O]; cGroundMotion::step stores the slip force here, as On Tour's does
    /* 0x3FC */ int InTunnel; // [O] (On Tour bool, +0x100C there) [U] set/isInTunnel; RiderInTunnelFunc sets it
    /* 0x400 */ t4Vector mBoundsMin; // [X] with 0x410: box tested against the view (cRider_renderClip)
    /* 0x410 */ t4Vector mBoundsMax; // [X]
    /* 0x420 */ t4Vector mBoundSphere; // [X] tested by the VU0 frustum program
    /* 0x430 */ unsigned int mGroundPolyId; // [X] built as 0xFFFFFFFF with lui/ori (unsigned) in the ctor and cRider_SetNISGroundVectors
    /* 0x434 */ int mGroundMaterial; // [X]
    /* 0x438 */ int mSurfaceType; // [X] ground material from the hit, -1 mapped to 0 (cRider_SetNISGroundVectors)
    /* 0x43C */ char unk_43C[0x14];
    /* 0x450 */ int TestSurfaceType; // [O] cRiderState::TestSurfaceType (+0x1060, just before SnowOffset as
                                     //     here); [R] the ctor stores -1 right after mShadow, as On Tour's ctor
                                     //     does (sw -1 at +0x1060)
    /* 0x454 */ float SnowOffset; // Dot(probe - hit.pos, normal): height above ground (cRider_SetNISGroundVectors)
    /* 0x458 */ char unk_458[0x8];
    /* 0x460 */ t4Vector mGroundContactPoint; // [X] [U] ground hit position (cRider_SetNISGroundVectors)
    /* 0x470 */ float mFinishTime; // [P] preview 0x440 (+0x30): <0 racing, >=0 seconds past the line (isPastFinishLine)
    /* 0x474 */ int mStartTick; // [P] getStartTick, preview 0x444 (+0x30)
    /* 0x478 */ int mFinishTick; // [P] getFinishTick, preview 0x448 (+0x30); = now + mPenaltyTicks (cRider_doFinishEvent)
    /* 0x47C */ int mPenaltyTicks; // [P] getPenaltyTicks, preview 0x44C (+0x30)
    /* 0x480 */ int mDidNotFinish; // [P] getDidNotFinish, preview 0x450 (+0x30); set by cRider_quitEvent
    /* 0x484 */ int mEndOfTheWorldTimer; // [O] cRiderState::mEndOfTheWorldTimer (+0x1094, after isDidNotFinish); [U] cComputer_getSpinCmd counts frames with > 15 s of air time in it and sets cmd bit 12 at 31, as On Tour's getSpinCmd does with rider+0x1094
    /* 0x488 */ char unk_488[0x8];
    /* 0x490 */ t4Vector PathPos; // [O] cRiderState::PathPos (+0x10A0); [U] the nearest AI-path point: cPath_intersectPath1's output in cRider_initPath / updateAIPath / checkAIPathSwitch / switchToResetPath (On Tour updateAIPath: intersectPath(.., this+0x10A0, this+0x10D8, ..)); the reset position (cResetControl_update)
    /* 0x4A0 */ t4Vector IntersectPos; // [O] cRiderState::IntersectPos (+0x10B0); [U] the look-ahead path point cPath_getPathPos(AIPath, PathParam + ahead) (On Tour updateAIPath stores getPathPos at +0x10B0); cRider_setAimTarget copies it to AimTargetPos
    /* 0x4B0 */ t4Vector AimTargetPos; // [O] cRiderState::AimTargetPos (+0x10C0); [U] cRider_setAimTarget writes it (On Tour setAimTarget)
    /* 0x4C0 */ float PrevPathParam; // [O] (+0x10D0); [U] cRider_updateAIPath: PrevPathParam = PathParam first (On Tour: lwc1 0x10D4 / swc1 0x10D0); the low end of the path-event queries (cComputer_checkForJumpEvent etc.)
    /* 0x4C4 */ float PathParam; // [O] (+0x10D4); [U] the AI-path position returned by cPath_intersectPath1 (cRider_updateAIPath, initPath, switchToResetPath)
    /* 0x4C8 */ float PathDistXY; // [O] (+0x10D8); [U] cPath_intersectPath1's distance output; > 500 starts a path switch (cRider_updateAIPath, On Tour kPathStrayDist vs +0x10D8)
    /* 0x4CC */ float PathHeading; // [O] (+0x10DC); [U] atan2 of IntersectPos - PathPos (cRider_updateAIPath; On Tour fATan2 -> swc1 0x10DC); read by cComputer_attackTargetCruise / avoidTargetCruise
    /* 0x4D0 */ float mDistToFinish; // [X]
    /* 0x4D4 */ float MinDistanceLeft; // [O] cRiderState::MinDistanceLeft (+0x10E4, after DistanceLeft = mDistToFinish); [U] the lowest track distance so far: cRider_checkTrackPathEvents fires checkpoints only below it and then lowers it; cRider_initPath sets it with mDistToFinish; > 0 gates the path switches (cRider_updateAIPath / updateTrackPath; On Tour updateAIPath: lwc1 0x10E4)
    /* 0x4D8 */ float TotalPathDistance; // [O] (+0x10E8); [R] cRider_getTotalPathDistance / cRider_setTotalPathDistance (On Tour getTotalPathDistance: lwc1 0x10E8)
    /* 0x4DC */ tPathEventNode PathEventsCur[12]; // [O] (+0x10EC, tPathEventNode[12]); [U] cRider_checkTrackPathEvents has the path's getEventsInRange fill up to 0xC entries here and stores the count at 0x59C (NumPathEventsCur = On Tour NumPathEventsCur); cRider_updateTrackPath copies count << 4 bytes
    /* 0x59C */ int NumPathEventsCur; // [O] NumPathEventsCur, PathEventsCur's count (max 12); [U] set by cRider_checkTrackPathEvents, cleared on reset (cRider_initAlways)
    /* 0x5A0 */ int ConsecutiveAirFrames; // cleared on reset (cRider_initAlways)
    /* 0x5A4 */ float VerticalJump; // cleared on reset (cRider_initAlways); [U] read with lwc1 (cRider_getVerticalJump)
    /* 0x5A8 */ bool DidPop; // cleared on reset (cRider_initAlways); [O] cCameraTarget::didPop returns it (bool)
    /* 0x5AC */ bool RidingFlexRail; // cleared on reset (cRider_initAlways); [O] isRidingFlexRail returns it (bool)
    /* 0x5B0 */ int DangerLevel;
    /* 0x5B4 */ float mSmoothedHeading; // [X] smoothed slope angle (cRider_updateSplit12)
    // The end marker of mVisitedIds (name ours): [O] the ids are instance tResourceIDs (tInstanceRecord::m_RID), and
    // tResourceID::Invalid() is 0xFFFFFFFF; [U] the ctor fills mVisitedIds with it, cRider_isIntersecting stops at it.
    enum { kInvalidRID = 0xFFFFFFFF };
    /* 0x5B8 */ unsigned int mVisitedIds[64]; // [X] [U] the instance ids of the last static-object hits, ended by
                                    //   kInvalidRID (0xFFFFFFFF): the ctor (cRiderState_cRiderState) fills all 64,
                                    //   cRider_objectIntersect writes them (its end marker lands in unk_6B8 when
                                    //   all 64 hits differ), cRider_isIntersecting searches them
    /* 0x6B8 */ char unk_6B8[0x8];

    // On Tour has these pairs as one member each: tPose Orientation, tPose BoardOrientation, tBoundBox BoundBox.
    tPose& getOrientation() { return *(tPose*)&mPosition; }
    tPose& getBoardOrientation() { return *(tPose*)&mRootPoseOverridePos; }
    tBoundBox& getBoundBox() { return *(tBoundBox*)&mBoundsMin; }
    t4Vector getSide() const { return mMatrix.row[0]; }
    t4Vector getFront() const { return mMatrix.row[1]; }
    t4Vector getUp() const { return mMatrix.row[2]; }
    t4Vector getPosedUp() const { return RiderRoot.row[2]; } // the pose's, not the ride's (name ours)

    // Riding with the other foot forward than the rider's own ([O]).
    bool getFakie() const { return IsRidingFakie != IsGoofyStance; }
};

HOST_OWN_LAYOUT(cRiderState); // runtime-only (cRider's base); adjacent bools DidPop / RidingFlexRail
CHECK_SIZE(cRiderState, 0x6C0);

struct tQuaternion;

struct t4Vector;

union tControlCmd;

struct cWorldIntersectType;

// mWipeoutRecoveryMode: [O] enum eWipeoutRecoveryMode, names and values. [U] cWipeoutControl_update fills the recovery
// meter at rate 8 for 0, 17 for 1 and 34 for 2; the ctor stores 1.
enum eWipeoutRecoveryMode { kWRM_Slower = 0, kWRM_Normal = 1, kWRM_Faster = 2 };

// getMissionInt's query: [O] enum eMissionQuery, names and values (On Tour's cRider::getMissionInt(eMissionQuery)).
// [U] retail's cRider_getMissionInt answers them the same way: 0 motion state 2 (wipeout), 1 control state 9, 2 air,
// 3 ground, 4 rail, 5-7 grab / tweak / uber held, 8 TotalPoints, 9 / 10 PressMode 1 / 2, 11 mBoostStrength,
// 15-17 the metrix totals NumPerfectLandingBonus, NumLastSecondLandingBonus, TotalStylePoints; 12-14 give 0.
enum eMissionQuery {
    kMQ_Wipeout = 0,
    kMQ_Reset = 1,
    kMQ_Air = 2,
    kMQ_Ground = 3,
    kMQ_Railslide = 4,
    kMQ_GrabHeld = 5,
    kMQ_TweakHeld = 6,
    kMQ_UberHeld = 7,
    kMQ_TotalPoints = 8,
    kMQ_NosePress = 9,
    kMQ_TailPress = 10,
    kMQ_Boosting = 11,
    kMQ_Stall = 12,
    kMQ_OffAxis = 13,
    kMQ_Inverted = 14,
    kMQ_NumPerfectLanding = 15,
    kMQ_NumLastSecondLanding = 16,
    kMQ_TotalStylePoints = 17,
    kMQ_Punching = 18,
    kMQ_Num = 19
};

struct tSSXFrameActor;

struct tBEBoltDef;

struct cRider : public cRiderState, public cBeing, public cScriptObjRider {
    // 0x6C0: cBeing's vptr (cRider vtable _vt$6cRider, retail cRider_vtbl; object/being.h has the slots)
    // 0x6C4-0x6CF: alignment padding: cScriptObjRider holds a t4Matrix, so it starts on a 16-byte boundary
    // 0x6D0: the cScriptObjRider base (scripter/scriptobjrider.h, 0x80):
    //   cScriptEntity: its vptr 0x6D0 (_vt$6cRider$15cScriptObjRider, retail cRider_cScriptObjRider_vtbl), mDBID,
    //     mpEntity 0x6D8;
    //   cScriptObject at 0x6DC: mObjType, mObjID, mInUse 0x6E4 ([U] <= 0 makes GetNISEndPosition return mPosition
    //     unchanged), its vptr 0x6E8 (_vt$6cRider$13cScriptObject, retail cRider_cScriptObject_vtbl);
    //   mpAnimBankInfo 0x6EC, mpSoundBankInfo 0x6F0, mBaseTransform 0x700 ([X] the start transform OnStartObjectUse's
    //     VU0 matrix*vector uses), mBaseRotX/Y/Z 0x740-0x748 ([U] added to mScriptCurrRotX/Y/Z by OnStartObjectUse).
    /* 0x750 */ float mAudioBraking; // [P] getAudioBraking_0_to_1 (bracketed +0x40); cRider_SetNISGroundVectors also writes it as int 0
    /* 0x754 */ float mAudioEdging; // [P] getAudioEdging_0_to_1
    /* 0x758 */ float mAudioPressure; // [P] getAudioPressure_0_to_1
    /* 0x75C */ float mAudioSpeed; // [P] getAudioSpeed_0_to_1
    /* 0x760 */ int LastMotionType[2]; // [O] (On Tour cRider, the same order); [U] [0] = cRider_getMotionState(rider) when it
                                    //   changes (cSSXAudio_HandleAIGlide / HandleGlide), [1] written with it (cSSXAudio_BeginRiderSound)
    /* 0x768 */ int LastSnowType[2]; // [O]; [U] [0] the surface sound id from cSSXAudio_Surface (HandleAIGlide / HandleGlide),
                                    //   [1] HandleCarve's (9 on one cSSXAudio_GetSurfaceProgramType result)
    /* 0x770 */ float LastLandSpeed; // fed to curve cSSXAudio_landVolumeCurve for the sound volume (cSSXAudio_Land)
    /* 0x774 */ int mWipeoutSlideHandle; // [P] GetWipeoutSlideHandle (bracketed +0x40)
    /* 0x778 */ int mWipeoutTumbleHandle; // [P] GetWipeoutTumbleHandle
    /* 0x77C */ cRiderHandler* mRiderHandler; // [P] getRiderHandler (bracketed +0x40)
    /* 0x780 */ cAnimModel* mAnimModel; // [P] getAnimModel (seen); passed to cAnimModel_addModelPartLOD
    /* 0x784 */ cRiderAnim* mRiderAnim; // [P] getRiderAnim (seen)
    /* 0x788 */ cAirPredictor* mAirPredictor; // [P] getAirPredictor (seen); passed to cAirPredictor_startLaunchIntoAir
    /* 0x78C */ cFocusBox* mFocusBox; // [O]; [P] getFocusBox (seen); set by cRider_addFocusBox
    /* 0x790 */ cRiderMetrix* mMetrix; // [P] getMetrix (seen); set by cRider_addRiderMetrix
    /* 0x794 */ void* ActiveLights[8]; // cleared as 0x20 bytes (cRider_flushActiveLights)
    /* 0x7B4 */ char unk_7B4[0xC];
    /* 0x7C0 */ tIrradianceInfo PlayerIrradiance; // [O] cRider::PlayerIrradiance (tIrradianceInfo, right after
                // ActiveLights[8] there too); [U] cRider_SetRiderLights builds it (one 0xA0-byte block),
                // cRider_renderBody hands it to the graphics manager (slot 69)
    /* 0x860 */ cOverlapList* mOverlapList; // [O] cRider::OverlapList (cOverlapList*); [R] ctor: new ("OverlapList")
                                            //      cOverlapList; [U] cRider_updateSplit1 reads its deletecount (+0x4)
    /* 0x864 */ tIntHint* mLineHint; // [O] cRider::LineHint (tIntHint*); [R] ctor: cMemMan_alloc(0x10, "Line Intersect Hint")
    /* 0x868 */ tIntHint* mWallHint; // [O] cRider::WallHint (tIntHint*); [R] ctor: cMemMan_alloc(0x10, "Wall Intersect Hint")
    /* 0x86C */ int mAIIndex; // [R] getAIIndex (cRider_getAIIndex); also the character/stat lookup index
    /* 0x870 */ int mViewIndex; // [P] getViewIndex (bracketed +0x114); < 2 = has a split-screen view
    /* 0x874 */ bool mIsHuman; // [R] isHuman (cRider_isHuman, no normalisation: a 4-byte bool); isComputer = !it
    /* 0x878 */ int mIsActor; // [P] isActor (bracketed +0x114)
    /* 0x87C */ int mIsLocal; // [P] isLocal (bracketed +0x114)
    // mLoadStep once cRider_loadRider has finished (name ours). [U] cRider_initOnce calls cRider_loadRider until
    // mLoadStep reaches 7; cRider_isLoaded, cRider_initAlways and cRider_renderClip test it.
    enum { kLoadStepDone = 7 };
    /* 0x880 */ int mLoadStep; // [X] init state; kLoadStepDone (7) = initialised (cRider_initOnce)
    /* 0x884 */ int mRenderFlag; // [P] getRenderFlag (bracketed +0x114)
    enum { kSafeRenderTickUnset = -1 }; // mSafeRenderTick's "unset" (name ours): [U] cRider_isSafeToDelete, cAI_render
    /* 0x888 */ int mSafeRenderTick; // [P] getSafeRenderTick (bracketed +0x114); kSafeRenderTickUnset (-1) = unset
                // (cRider_isSafeToDelete)
    /* 0x88C */ cAttachedEmitterFX* mAttachedEmitterFX; // [X] object with its vptr at +0xA4
    /* 0x890 */ cBoltOnFXInterface* mBoltOnFX; // [R] the ctor's new "cBoltOnFXInterface" (vptr at +0xC4)
    /* 0x894 */ void* mLoadList; // [X] anim name table; two different views in cRider_addPartModelsToLoadList / cRider_addPartTexturesToLoadList
    // mLOD values (names ours). [U] cRider_updateLOD picks them by the scaled depth in front of the camera (below 6, below
    // 10, else); cDynamicSprayFX_selectEmittersForLOD runs all spray emitters at kLOD_Near, fewer at kLOD_Mid, two at kLOD_Far.
    enum eRiderLOD { kLOD_Near = 0, kLOD_Mid = 1, kLOD_Far = 2 };
    /* 0x898 */ int mLOD; // [U] 0-2 from camera distance (cRider_updateLOD)
    /* 0x89C */ int mBoneHips; // [X] index into mAnimModel's 0x20-byte transform array
    /* 0x8A0 */ int mBoneBoardRoot; // [X] same array
    /* 0x8A4 */ int mBoneBoardChild; // [X] second bone index into mAnimModel localPos/localRot/bones, like unk_8A0 (cRider_updateSkeleton)
    /* 0x8A8 */ int mBoneHead; // [X] bone index into mAnimModel+0x30 (0x40-byte matrices, row 3 = position) (cPlayerIndicatorFX_render, cAngerFX_render)
    /* 0x8AC */ char unk_8AC[0x4];
    /* 0x8B0 */ int LHandSkelIndex; // [O] cRider::LHandSkelIndex (+0x1460; On Tour's Head, MidSpine, LHand, LForearm,
                                    //     RHand, RForearm follow BoardChild as here, minus its ski / pole indices); [U]
                                    //     bone index: cPunchFX_update (punching hand), cBoardTrailFX_update and
                                    //     cSpeedBoostFX_update read the bone's matrix through mAnimModel
    /* 0x8B4 */ char unk_8B4[0x4];
    /* 0x8B8 */ int RHandSkelIndex; // [O] cRider::RHandSkelIndex (+0x1468); [U] the other hand, same users as
                                    //     LHandSkelIndex
    /* 0x8BC */ char unk_8BC[0x4];
    /* 0x8C0 */ int64_t mUpperBodyBoneMask; // [X] 64-bit; copied to mRiderAnim+0x20 before each cRiderAnimBase_play,
                                            //     then reset to -1 (cRider_checkForPunch,
                                            //     cRider_checkForProximityAction)
    /* 0x8C8 */ int64_t GraftFromUpperSpine; // [O] cRider::GraftFromUpperSpine (unsigned long long, +0x1478, between
                                             //     GraftFromLowerSpine = mUpperBodyBoneMask and GraftFromClavicles =
                                             //     mHeadBoneMask); [U] 64-bit mask copied to mRiderAnim+0x20 before
                                             //     cRiderAnimBase_play in cRider_checkForReaction, as On Tour's
                                             //     checkForReaction does with +0x1478
    /* 0x8D0 */ int64_t mHeadBoneMask; // [X] 64-bit; same use for the wide-glance anims
                                       //     (cRider_checkForProximityAction)
    /* 0x8D8 */ char unk_8D8[0x8];
    /* 0x8E0 */ tLegInfo RightLeg; // [O] cRider::RightLeg (+0x1490); [P] assert "RightLeg.FootSkelIndex >= 0"; [U] cRider_updateSkeleton: cRider_doLegIK(self, &RightLeg, board * RightLeg.BoardRelativePose (+0x8F0), LegIK), as On Tour's updateSkeleton (+0x1490 / +0x14A0, LegIK +0xF38)
                // RightLeg.FootSkelIndex: a bone index (cRider_RenderShadow)
    /* 0x910 */ tLegInfo LeftLeg; // [O] cRider::LeftLeg (+0x14C0); [P] assert "LeftLeg.FootSkelIndex >= 0"; [U] cRider_updateSkeleton: the second cRider_doLegIK (+0x910 / +0x920), as On Tour's (+0x14C0 / +0x14D0)
                // LeftLeg.FootSkelIndex: a bone index (cRider_RenderShadow)
    /* 0x940 */ char unk_940[0x90];
    /* 0x9D0 */ t4Vector mModelOffset; // [X] reset to t4vect_Zero each frame
    /* 0x9E0 */ tIntersectInfo CollideIntersectInfo; // [O] cRider::CollideIntersectInfo (+0x1500, after ResolveOffset = mModelOffset); [P] assert "CollideIntersectInfo.Inst == 0";
                // [U] cRider_checkObjectCollisions stores the object hit here (On Tour: assert, then this+0x1500); cRider_updateSplit10 passes it to doOnCollideScript
    /* 0xA60 */ tCollideInfo CollideInfo; // [O] cRider::CollideInfo (+0x1580, before SphereTree = mSphereTree); [U] cRider_checkObjectCollisions stores the collision response here with the hit (On Tour: this+0x1580); cRider_updateSplit10 passes it to doOnCollideScript
    /* 0xAA0 */ cRiderSphereTree* mSphereTree; // [P] getSphereTree (seen); [O] cRider::SphereTree (cRiderSphereTree*); [U] the motions set its sphMask (+0x28, kInAirSphereMask)
    /* 0xAA4 */ int mShadowRendered; // [U] the shadow texture was rendered this frame (name ours): cRider_RenderShadow
                // renders it only while clear and sets it, cRider_updateSplit1 clears it each frame and the ctor
                // clears it; On Tour has no member between SphereTree and mBoarderShadow
    /* 0xAA8 */ cPlayerShadow* mShadow; // [P] getShadow (seen); drawn by cRider_RenderShadow
    /* 0xAAC */ t2Vector PatchUV; // [O]; [U] cRider_getPatchUV returns its address; the hit's u / v (cRider_SetNISGroundVectors,
                                 //   the wipeout motion); the ctor copies t2vect_Zero
    /* 0xAB4 */ cTrackPath* TrackPath; // [R] cRider_getTrackPath returns it; [O] cRider::TrackPath (On Tour: TrackPath,
                                     //     AIPath, then the two intersect infos, as here); [U] the lowest track path wins
    /* 0xAB8 */ cAIPath* AIPath;       // [R] cRider_getAIPath returns it; [O] cRider::AIPath (getAIPath -> cAIPath*);
                                     //     [U] the AI intersects it with mAIPathHint; replay frames store its index
    /* 0xABC */ tPathIntersectInfo* mAIPathHint; // [O] cRider::AIPathIntersect (tPathIntersectInfo*, after AIPath); [R] ctor: cMemMan_alloc(0x20, "AI path intersect info"); [U] NodeID (+0x14) = -1 before cPath_intersectPath
    /* 0xAC0 */ tPathIntersectInfo* mTrackPathHint; // [O] cRider::TrackPathIntersect (tPathIntersectInfo*); [R] ctor: cMemMan_alloc(0x20, "Track path intersect info"); [U] NodeID (+0x14) = -1
    /* 0xAC4 */ int mIsInNIS; // [P] IsInNIS (seen); most updates are skipped while set
    /* 0xAC8 */ int mHasTriggeredSpeechEvents; // set when an anim event fires
    /* 0xACC */ char unk_ACC[0x4];
    /* 0xAD0 */ int mHiddenNIS;
    /* 0xAD4 */ char unk_AD4[0xC];
    /* 0xAE0 */ t4Vector mScriptCurrPosOffset; // start position (w = 1), zeroed in the ctor (cRider_OnStartObjectUse)
    /* 0xAF0 */ float mScriptCurrRotX; // start angle, degrees * pi/180 (cRider_OnStartObjectUse)
    /* 0xAF4 */ float mScriptCurrRotY; // start angle, degrees * pi/180 (cRider_OnStartObjectUse)
    /* 0xAF8 */ float mScriptCurrRotZ; // start angle, degrees * pi/180 (cRider_OnStartObjectUse)
    /* 0xAFC */ int mNISShowBoardVisualFX;
    /* 0xB00 */ int mOnGroundNIS;
    /* 0xB04 */ float mLastSpeed; // speed (cRider_SetNISGroundVectors), 0.0f (cRider_OnStartObjectUse)
    /* 0xB08 */ int mSoundHandles[4]; // sound ids, -1 = none (cRider_OnEndObjectUse)
    /* 0xB18 */ int mIsOnScreen; // [P] IsRiderOnScreen, preview 0x9F8 (+0x120 assumed); [U] frustum test result (cRider_renderClip)
    /* 0xB1C */ int mUpdateMinAnimOnly;
    /* 0xB20 */ int mWipeoutRecoveryMode; // = 1 (ctor); eWipeoutRecoveryMode
    /* 0xB24 */ float mBoostMeterStart; // [X]
    /* 0xB28 */ int mBoostSourceMask; // [X] = 31 (ctor)
    /* 0xB2C */ int mUberFlags; // [X]
    /* 0xB30 */ int mStartHandicap; // [X] = 0 (ctor)
    /* 0xB34 */ int mStatsIndex; // [X] stat column for cBEStatInterface_getCollisionAttrib

    // Methods bound to their retail symbols by asm labels.
    int GetWipeoutSlideHandle() __asm__("cRider_GetWipeoutSlideHandle");
    void SetWipeoutSlideHandle(int slideHandle) __asm__("cRider_SetWipeoutSlideHandle");
    int GetWipeoutTumbleHandle() __asm__("cRider_GetWipeoutTumbleHandle");
    int GetRiderLOD() __asm__("cRider_GetRiderLOD");
    int DoForceBoardVisualFXForNIS() __asm__("cRider_DoForceBoardVisualFXForNIS");
    int IsOnGroundInNIS() __asm__("cRider_IsOnGroundInNIS");
    int IsInNIS() __asm__("cRider_IsInNIS");
    int IsRiderOnScreen() __asm__("cRider_IsRiderOnScreen");
    void EulerToQuat(tQuaternion& out, float rx, float ry, float rz) __asm__("cRider_EulerToQuat");
    void DoInSeqSoundUpdate(void* vobj, float when, float frameDelta, int flags) __asm__("cRider_DoInSeqSoundUpdate");
    void flagEventBoostPowerUp(int mask, float amt) __asm__("cRider_flagEventBoostPowerUp");
    void flagEventBump(cRider* attacker) __asm__("cRider_flagEventBump");
    void flagEventBumpKnockdown(cRider* attacker) __asm__("cRider_flagEventBumpKnockdown");
    void flagEventAddPoints(int points) __asm__("cRider_flagEventAddPoints");
    void flagEventLand(int isPipe, int rsm, int pressMode, tIntersectInfo* evt, float speed)
        __asm__("cRider_flagEventLand");
    float flagEventMissionStart() __asm__("cRider_flagEventMissionStart__FPv");
    void flagEventMissionSuccess(int peakID, int money) __asm__("cRider_flagEventMissionSuccess");
    void flagEventAddCollectible(int peakID, int money) __asm__("cRider_flagEventAddCollectible");
    float calculateAheadDist(int useNormalDistance) __asm__("cRider_calculateAheadDist");
    void checkAIPathSwitch(bool keep) __asm__("cRider_checkAIPathSwitch");
    void checkTrackPathEvents(float& pathDistXY, float& pathParam, t4Vector& pathPos)
        __asm__("cRider_checkTrackPathEvents");
    float getVerticalJump() __asm__("cRider_getVerticalJump");
    struct tEventStartPos;  // a t4Vector (ai/rider.cpp)
    tEventStartPos getEventStartPos() __asm__("cRider_getEventStartPos");
    int didPop() __asm__("cRider_didPop");
    float getAudioBraking_0_to_1() const __asm__("cRider_getAudioBraking_0_to_1");
    float getAudioEdging_0_to_1() const __asm__("cRider_getAudioEdging_0_to_1");
    float getAudioPressure_0_to_1() const __asm__("cRider_getAudioPressure_0_to_1");
    float getAudioSpeed_0_to_1() const __asm__("cRider_getAudioSpeed_0_to_1");
    cRiderSphereTree* getSphereTree() __asm__("cRider_getSphereTree");
    float getHeading() __asm__("cRider_getHeading");
    cAnimModel* getAnimModel() __asm__("cRider_getAnimModel");
    cRiderAnim* getRiderAnim() __asm__("cRider_getRiderAnim");
    cRiderHandler* getRiderHandler() __asm__("cRider_getRiderHandler");
    int getPatchRID() __asm__("cRider_getPatchRID");
    int getSectionID() __asm__("cRider_getSectionID");
    cTrackPath* getTrackPath() __asm__("cRider_getTrackPath");
    cAIPath* getAIPath() __asm__("cRider_getAIPath");
    int getPreviousRanking() __asm__("cRider_getPreviousRanking");
    int getStartTick() __asm__("cRider_getStartTick");
    int getFinishTick() __asm__("cRider_getFinishTick");
    int getPenaltyTicks() __asm__("cRider_getPenaltyTicks");
    int getDidNotFinish() __asm__("cRider_getDidNotFinish");
    int getViewIndex() const __asm__("cRider_getViewIndex");
    int getRenderFlag() const __asm__("cRider_getRenderFlag");
    int getSafeRenderTick() const __asm__("cRider_getSafeRenderTick");
    cRiderMetrix* getMetrix() __asm__("cRider_getMetrix");
    cAirPredictor* getAirPredictor() __asm__("cRider_getAirPredictor");
    void SetWipeoutTumbleHandle(int tumbleHandle) __asm__("cRider_SetWipeoutTumbleHandle");
    void* getFocusBox() __asm__("cRider_getFocusBox");
    void* getShadow() const __asm__("cRider_getShadow");
    int getBoostMode() __asm__("cRider_getBoostMode");
    int getWipeoutRecoveryMode() __asm__("cRider_getWipeoutRecoveryMode");
    int getLaunchDelaySecs() __asm__("cRider_getLaunchDelaySecs");
    int getNaturalAirMode() __asm__("cRider_getNaturalAirMode");
    void addFocusBox() __asm__("cRider_addFocusBox");
    void addRiderMetrix() __asm__("cRider_addRiderMetrix__FP6cRider");
    bool isSafeToDelete() __asm__("cRider_isSafeToDelete");
    void parsePartsFromBuf(int pData) __asm__("cRider_parsePartsFromBuf");
    void initOnce(bool immediate) __asm__("cRider_initOnce");
    bool isLoaded() __asm__("cRider_isLoaded");
    void putAtDropOffBC() __asm__("cRider_putAtDropOffBC");
    void putAtStartpoint(int StartpointID, tPathStartType StartpointType) __asm__("cRider_putAtStartpoint");
    void cleanupAfterPutAt(bool notify) __asm__("cRider_cleanupAfterPutAt");
    int getMotionState() __asm__("cRider_getMotionState__FPv");
    t4Vector getHipPosition() const __asm__("cRider_getHipPosition");    // [O]
    t4Vector getHeadPosition() const __asm__("cRider_getHeadPosition");  // [O]
    void getMotionStateName() __asm__("cRider_getMotionStateName");
    int getControlState() __asm__("cRider_getControlState__FPv");
    void getControlStateName() const __asm__("cRider_getControlStateName");
    void getControlCmd(tControlCmd* out) __asm__("cRider_getControlCmd");
    float getMass() const __asm__("cRider_getMass");
    float getGrabAnimSpeedScale() const __asm__("cRider_getGrabAnimSpeedScale");
    void initBoost() __asm__("cRider_initBoost");
    void SetRiderLights() __asm__("cRider_SetRiderLights");
    void renderBody() __asm__("cRider_renderBody");
    void flushActiveLights() __asm__("cRider_flushActiveLights");
    bool isInVertZone() __asm__("cRider_isInVertZone");
    int estimateFinishTick() __asm__("cRider_estimateFinishTick");
    int estimateFinishScore() __asm__("cRider_estimateFinishScore");
    int getMissionInt(eMissionQuery query) __asm__("cRider_getMissionInt");
    int getIdentity() const __asm__("cRider_getIdentity");
    int getCheatIdentity() __asm__("cRider_getCheatIdentity");
    int isGroundNormalValid() __asm__("cRider_isGroundNormalValid");
    // The overrides of the cScriptObjRider base's slots (cScriptObject 4 / 5, cScriptEntity 3 / 4 and 6):
    virtual void OnStartObjectUse(int playerID) __asm__("cRider_OnStartObjectUse");
    virtual void OnEndObjectUse(int playerID) __asm__("cRider_OnEndObjectUse");
    virtual void OnInSeqUpdate(cScriptPlayerEntity* pEntity, int type, float currFrame, float frameDelta,
                               int eventBits) __asm__("cRider_OnInSeqUpdate");
    virtual void OnInSeqKeyEvent(cScriptPlayerEntity* pEntity, int type, float currFrame, int eventBits)
        __asm__("cRider_OnInSeqKeyEvent");
    virtual cRider* GetAttachedRider() __asm__("cRider_GetAttachedRider__FPv");
    void cancelRiderTransitions() __asm__("cRider_cancelRiderTransitions");
    void doFinishEvent() __asm__("cRider_doFinishEvent");
    void quitEvent() __asm__("cRider_quitEvent");
    void flagEventReaction(eReactionType mode, float forceDelaySec) __asm__("cRider_flagEventReaction");
    void flagEventPunch(cRider* attacker) __asm__("cRider_flagEventPunch");
    void flagEventPunchKnockdown(cRider* attacker) __asm__("cRider_flagEventPunchKnockdown");
    void flagEventPathCheckpoint(int* checkpoint) __asm__("cRider_flagEventPathCheckpoint");
    void flagEventPathEvent(const tPathEventNode* pathEvent, bool isPrev, bool isCur)
        __asm__("cRider_flagEventPathEvent");
    void flagEventWipeout(int anim, int isPunch, int surf, tCollideInfo* evt) __asm__("cRider_flagEventWipeout");
    void flagEventWorld(int kind, float amt) __asm__("cRider_flagEventWorld");
    void flagEventWipeoutRecover(bool isUserRecover) __asm__("cRider_flagEventWipeoutRecover");
    void initPath(bool flag) __asm__("cRider_initPath");
    void updateTrackPath() __asm__("cRider_updateTrackPath");
    void switchToResetPath() __asm__("cRider_switchToResetPath");
    float getDistanceLeft() const __asm__("cRider_getDistanceLeft__FPv");
    float getTotalPathDistance() const __asm__("cRider_getTotalPathDistance__FPv");
    void setLocal(bool isLocal) __asm__("cRider_setLocal");
    int isLocal() __asm__("cRider_isLocal");
    int isRidingFlexRail() __asm__("cRider_isRidingFlexRail");
    void setVelocity(const t4Vector& velocity) __asm__("cRider_setVelocity");
    bool isOnRaceCourse() __asm__("cRider_isOnRaceCourse");
    bool isOnHalfPipeCourse() __asm__("cRider_isOnHalfPipeCourse");
    void setTrackPath(cTrackPath* value) __asm__("cRider_setTrackPath");
    void setAIPath(cAIPath* value) __asm__("cRider_setAIPath");
    void setTotalPathDistance(float fparg0) __asm__("cRider_setTotalPathDistance");
    void setPreviousRanking(int value) __asm__("cRider_setPreviousRanking");
    void setRaceUnfinished() __asm__("cRider_setRaceUnfinished");
    void setFinishedRace() __asm__("cRider_setFinishedRace");
    int isPastFinishLine() __asm__("cRider_isPastFinishLine");
    int isFinishedRace() __asm__("cRider_isFinishedRace");
    void setStartTick(int startTick) __asm__("cRider_setStartTick");
    void setFinishTick(int finishTick) __asm__("cRider_setFinishTick");
    void setPenaltyTicks(int penaltyTicks) __asm__("cRider_setPenaltyTicks");
    void setDidNotFinish(bool didNotFinish) __asm__("cRider_setDidNotFinish");
    void setAIIndex(int aiIndex) __asm__("cRider_setAIIndex");
    void setViewIndex(int viewIndex) __asm__("cRider_setViewIndex");
    void setHuman() __asm__("cRider_setHuman");
    void setActor() __asm__("cRider_setActor");
    int isActor() const __asm__("cRider_isActor");
    int isLocalHuman() const __asm__("cRider_isLocalHuman");
    void setRenderFlag(bool renderFlag) __asm__("cRider_setRenderFlag");
    void setSafeRenderTick(int safeRenderTick) __asm__("cRider_setSafeRenderTick");
    int isInTunnel() __asm__("cRider_isInTunnel");
    void setInTunnel(bool value) __asm__("cRider_setInTunnel");
    void setBoostMode(eBoostMode boostMode) __asm__("cRider_setBoostMode");
    void setWipeoutRecoveryMode(eWipeoutRecoveryMode value) __asm__("cRider_setWipeoutRecoveryMode");
    void setInitialBoost(float fparg0) __asm__("cRider_setInitialBoost");
    void setBoostPowerSource(int sourceMask) __asm__("cRider_setBoostPowerSource");
    void setLaunchDelaySecs(int handicap) __asm__("cRider_setLaunchDelaySecs");
    void setForcedAttribLevel(int statsIndex) __asm__("cRider_setForcedAttribLevel");
    void setNaturalAirMode(int value) __asm__("cRider_setNaturalAirMode");
    int isUberGrabAllowed() __asm__("cRider_isUberGrabAllowed");
    int isUberRailAllowed() __asm__("cRider_isUberRailAllowed");
    void rotateOrientation(const t4Vector& axis, float angle) __asm__("cRider_rotateOrientation");
    void updateOrientationImplicit() __asm__("cRider_updateOrientationImplicit");
    void alignRiderAxis(const t4Vector& up, const t4Vector& fwd, float rate, float maxRate)
        __asm__("cRider_alignRiderAxis");
    void updateAnimation(float value) __asm__("cRider_updateAnimation");
    void setMotionState(int motionState) __asm__("cRider_setMotionState__FPv");
    void setControlState(int controlState) __asm__("cRider_setControlState__FPv");
    void updateTimeWarp(float x) __asm__("cRider_updateTimeWarp");
    void updateBoost() __asm__("cRider_updateBoost");
    void updateLegIK() __asm__("cRider_updateLegIK");
    void updateFocus() __asm__("cRider_updateFocus");
    void updateOverlapList() __asm__("cRider_updateOverlapList");
    void updateSplitMiscFX() __asm__("cRider_updateSplitMiscFX");
    void updateSplitPaused() __asm__("cRider_updateSplitPaused");
    void updateSplit1() __asm__("cRider_updateSplit1");
    void updateSplit2() __asm__("cRider_updateSplit2");
    void updateSplit3() __asm__("cRider_updateSplit3");
    void updateSplit4() __asm__("cRider_updateSplit4");
    void updateSplit5() __asm__("cRider_updateSplit5__FPv");
    void updateSplit6() __asm__("cRider_updateSplit6");
    void updateSplit7() __asm__("cRider_updateSplit7");
    void updateSplit8() __asm__("cRider_updateSplit8");
    void updateSplit9() __asm__("cRider_updateSplit9__FPv");
    void updateSplit10() __asm__("cRider_updateSplit10");
    void updateSplit11() __asm__("cRider_updateSplit11");
    void updateSplit12() __asm__("cRider_updateSplit12");
    void updateActiveLights() __asm__("cRider_updateActiveLights");
    int renderClip() __asm__("cRider_renderClip");
    int renderLights() __asm__("cRider_renderLights");
    void renderShadow() __asm__("cRider_renderShadow");
    void renderFX() __asm__("cRider_renderFX");
    void updateDangerLevel() __asm__("cRider_updateDangerLevel");
    void resetForMission() __asm__("cRider_resetForMission");
    bool updateFinishTest() __asm__("cRider_updateFinishTest");
    void setUbersAllowed(int uberAllowedFlags) __asm__("cRider_setUbersAllowed");
    void updateWind() __asm__("cRider_updateWind");
    int syncCheckSum() __asm__("cRider_syncCheckSum");
    void updateTerminalVelocity() __asm__("cRider_updateTerminalVelocity");
    float objectIntersect(cWorldIntersectType& sc, tIntersectInfo& out) __asm__("cRider_objectIntersect");
    void doObjectCollision(tInstanceRecord* obj, tCollideInfo* info, tIntersectInfo* hit, float depth)
        __asm__("cRider_doObjectCollision");
    void updateCollideInfo() __asm__("cRider_updateCollideInfo");
    bool checkRailBoardCollisions() __asm__("cRider_checkRailBoardCollisions");
    bool checkHandplantCollisions() __asm__("cRider_checkHandplantCollisions");
    void checkOpponentCollisions() __asm__("cRider_checkOpponentCollisions");
    void doOpponentCollision(cRider* other, t4Vector* n, int flag, float speed) __asm__("cRider_doOpponentCollision");
    void doBump(tCollideInfo* info, int flag) __asm__("cRider_doBump");
    int isRailLandSuccess(tIntersectInfo& hit) __asm__("cRider_isRailLandSuccess");
    void setupLean(float desLean) __asm__("cRider_setupLean");
    void setupRailBalance(float desBal) __asm__("cRider_setupRailBalance");
    void setupCrouchBrake(float desCrouch, float desBrake) __asm__("cRider_setupCrouchBrake");
    void setupBoostWarp(bool isHeld, bool isPressed) __asm__("cRider_setupBoostWarp");
    void doChangeFakie() __asm__("cRider_doChangeFakie");
    void doRailslideModeOrientation() __asm__("cRider_doRailslideModeOrientation");
    void undoRailslideModeOrientation() __asm__("cRider_undoRailslideModeOrientation");
    void snapAxisIncrement(float& y, float& x, float step, float eps) __asm__("cRider_snapAxisIncrement");
    float getStartGateKneeOffset() __asm__("cRider_getStartGateKneeOffset");
    float getStartGateHorizOffset() __asm__("cRider_getStartGateHorizOffset");
    void checkForReaction() __asm__("cRider_checkForReaction");
    void checkForProximityAction() __asm__("cRider_checkForProximityAction");
    bool checkForReset(int isResetInput, eAutoReset forceAutoReset) __asm__("cRider_checkForReset");
    bool checkForBoardPress(float dir) __asm__("cRider_checkForBoardPress");
    bool checkForPrewind(bool isJumpHeld, bool isJumpPressed) __asm__("cRider_checkForPrewind");
    bool checkForFinishLine() __asm__("cRider_checkForFinishLine");
    bool checkForPunch(bool isLeft, bool isRight) __asm__("cRider_checkForPunch");
    // retail's destructor _$_6cRider (g++'s name, which the destructors of the classes deriving from it call) stays,
    // in the PS2 build, a C function bound to it by asm label (ai/rider.cpp: retail inlines ~cScriptObjRider and
    // ~cBeing; the host build defines the member there); declared first, it keeps the vtable out of the units
    // defining the overrides
    cRider() __asm__("cRider_cRider");
    virtual ~cRider();
    virtual void flagEventSpeedBoost(float amount) __asm__("cRider_flagEventSpeedBoost");
    virtual void flagEventTrickBoost(float amount) __asm__("cRider_flagEventTrickBoost");
    virtual void flagEventTrickMultiplier(float value) __asm__("cRider_flagEventTrickMultiplier");
    virtual int getAIIndex() const __asm__("cRider_getAIIndex__FPv");
    virtual void initForMission(const t4Matrix& mat) __asm__("cRider_initForMission");
    virtual void applyBoost(const t4Vector& impulse) __asm__("cRider_applyBoost");
    virtual bool isIntersecting(tInstanceRecord* instance) const __asm__("cRider_isIntersecting");
    virtual bool isHuman() const __asm__("cRider_isHuman__FPv");     // cBeing slot 8
    virtual bool isComputer() const __asm__("cRider_isComputer");    // cBeing slot 9
    void checkTrackPathSwitch(bool skipCur) __asm__("cRider_checkTrackPathSwitch");
    int isVertZoneApplicable() __asm__("cRider_isVertZoneApplicable__FPv");
    void updateTestSurface() __asm__("cRider_updateTestSurface__FPv");
    void initAlways() __asm__("cRider_initAlways");
    void putAt(const t4Vector& pos, const float* dir, float drop, int anim) __asm__("cRider_putAt");
    void updateSkeleton() __asm__("cRider_updateSkeleton");
    void SetNISGroundVectors(void* pRiderPos) __asm__("cRider_SetNISGroundVectors");
    void DoInSeqAnimUpdate(tSSXFrameActor* pFrameInfo, float currFrame, float frameDelta, int eventBits)
        __asm__("cRider_DoInSeqAnimUpdate");
    void reactToCollision(tCollideInfo* info, int id) __asm__("cRider_reactToCollision");
    void turnFromCollision(const tIntersectInfo& hitInfo) __asm__("cRider_turnFromCollision");
    bool checkRailBodyCollisions() __asm__("cRider_checkRailBodyCollisions");
    virtual void vibrationReset() __asm__("cRider_vibrationReset__FPv");
    virtual void transport(const t4Matrix& mat) __asm__("cRider_transport");
    int isPipeJump() __asm__("cRider_isPipeJump__FPv");
    void updateAIPath() __asm__("cRider_updateAIPath");
    virtual t4Vector* getPosition() __asm__("cRider_getPosition__FPv");
    virtual t4Vector* getVelocity() __asm__("cRider_getVelocity__FPv");
    // Slots 16-19, cRider's own (object/being.h: cBeing's table ends at 15): the vibration functions, empty here.
    virtual void vibrationBump(float) __asm__("cRider_vibrationBump__FPv");
    virtual void vibrationRumble(float) __asm__("cRider_vibrationRumble__FPv");
    virtual void vibrationUpdate() __asm__("cRider_vibrationUpdate__FPv");
    // Slot 20, pure ([R] __pure_virtual in cRider_vtbl; cPlayer_scorePath__FPv returns 0, cComputer_scorePath
    // scores the path; [O] cRider::scorePath() = 0, which retail's cComputer override gives a cAIPath* argument).
    virtual float scorePath(cAIPath* path) = 0;
    void RenderShadow() __asm__("cRider_RenderShadow");
    void applyJumpPop(float speedFactor) __asm__("cRider_applyJumpPop");
    void moveFromCollision(const t4Vector& offset) __asm__("cRider_moveFromCollision");
    bool isRailBoardIntersect(const t4Vector& tgt, const t4Vector& dir) __asm__("cRider_isRailBoardIntersect");
    float getSmoothedHeading() __asm__("cRider_getSmoothedHeading");
    int collectWornParts(tBEBoltDef** list) __asm__("cRider_collectWornParts");
    void addPartModelsToLoadList(void** list, int n) __asm__("cRider_addPartModelsToLoadList");
    void addPartTexturesToLoadList(void** list, int n) __asm__("cRider_addPartTexturesToLoadList");
    void updateBoundBox(t4Vector* pRiderPos) __asm__("cRider_updateBoundBox");
    void doLegIK(tLegInfo& leg, const tPose& targetFootPose, float frac) __asm__("cRider_doLegIK");
    void doLeanPoseAdjust(tPose& root) __asm__("cRider_doLeanPoseAdjust");
    void checkObjectCollisions(const t4Vector* grndNorm) __asm__("cRider_checkObjectCollisions");
    bool isChangeFakieGround() __asm__("cRider_isChangeFakieGround");
    bool isChangeFakieAir() __asm__("cRider_isChangeFakieAir");
    void updateLookAnims() __asm__("cRider_updateLookAnims");
    void updateHandlerFX() __asm__("cRider_updateHandlerFX");
    void updateLOD() __asm__("cRider_updateLOD");
    void renderAttachedEmitterFX() __asm__("cRider_renderAttachedEmitterFX__FPv");
    t4Vector GetNISEndPosition() __asm__("cRider_GetNISEndPosition");
    static float getVertDangerAngleMin() __asm__("cRider_getVertDangerAngleMin");
};

CHECK_OFFSET(cRiderState, CheckID, 0xD8);
CHECK_OFFSET(cRiderState, mRubberBandBehind, 0xDC);
CHECK_OFFSET(cRiderState, mRubberBandAhead, 0xE0);
CHECK_OFFSET(cRiderState, mGlueStrengthLevel, 0xE4);
CHECK_OFFSET(cRiderState, PrevRanking, 0xE8);
CHECK_OFFSET(cRiderState, RaceRanking, 0xEC);
CHECK_OFFSET(cRiderState, PissedOff, 0xF0);
CHECK_OFFSET(cRiderState, LastPunchTick, 0xF4);
CHECK_OFFSET(cRiderState, PissedAIIndex, 0xF8);
CHECK_OFFSET(cRiderState, PissedOffType, 0xFC);
CHECK_OFFSET(cRiderState, ShouldCelebrateAtFinish, 0x100);
CHECK_OFFSET(cRiderState, mPosition, 0x110);
CHECK_OFFSET(cRiderState, mRotation, 0x120);
CHECK_OFFSET(cRiderState, mUseRootPoseOverride, 0x150);
CHECK_OFFSET(cRiderState, RiderRoot, 0x160);
CHECK_OFFSET(cRiderState, mMatrix, 0x1A0);
CHECK_OFFSET(cRiderState, mVelocity, 0x1E0);
CHECK_OFFSET(cRiderState, mSlewed, 0x1F0);
CHECK_OFFSET(cRiderState, SurfaceFlags, 0x2D4);
CHECK_OFFSET(cRiderState, mWasFlipped, 0x2D8);
CHECK_OFFSET(cRiderState, mSpinRate, 0x2DC);
CHECK_OFFSET(cRiderState, mFlipRate, 0x2E0);
CHECK_OFFSET(cRiderState, TerminalVelocity, 0x2E4);
CHECK_OFFSET(cRiderState, mPowerUpBoostTimer, 0x2E8);
CHECK_OFFSET(cRiderState, mPowerUpTrickTimer, 0x2EC);
CHECK_OFFSET(cRiderState, mUberTimer, 0x2F0);
CHECK_OFFSET(cRiderState, mUberLevel, 0x2F4);
CHECK_OFFSET(cRiderState, BoostPowerBar, 0x2F8);
CHECK_OFFSET(cRiderState, mBoostStrength, 0x2FC);
CHECK_OFFSET(cRiderState, mTimeScale, 0x300);
CHECK_OFFSET(cRiderState, mBoostMode, 0x304);
CHECK_OFFSET(cRiderState, mAllowNaturalAir, 0x308);
CHECK_OFFSET(cRiderState, mBoostMaxSpeed, 0x30C);
CHECK_OFFSET(cRiderState, mCheatSteerAlign, 0x310);
CHECK_OFFSET(cRiderState, mCheatSpeedLerp, 0x314);
CHECK_OFFSET(cRiderState, LegIK, 0x318);
CHECK_OFFSET(cRiderState, ChatterMag, 0x31C);
CHECK_OFFSET(cRiderState, IsRidingFakie, 0x320);
CHECK_OFFSET(cRiderState, IsGoofyStance, 0x324);
CHECK_OFFSET(cRiderState, RailslideMode, 0x328);
CHECK_OFFSET(cRiderState, HandplantMode, 0x32C);
CHECK_OFFSET(cRiderState, PressMode, 0x330);
CHECK_OFFSET(cRiderState, PunchVect, 0x340);
CHECK_OFFSET(cRiderState, PunchStrength, 0x350);
CHECK_OFFSET(cRiderState, ReactionEventTick, 0x354);
CHECK_OFFSET(cRiderState, ReactionEventType, 0x358);
CHECK_OFFSET(cRiderState, ProximityActionDelay, 0x35C);
CHECK_OFFSET(cRiderState, JumpHeldSec, 0x360);
CHECK_OFFSET(cRiderState, mAnimFilter, 0x364);
CHECK_OFFSET(cRiderState, mGroundNormal, 0x370);
CHECK_OFFSET(cRiderState, LastGroundNormal, 0x380);
CHECK_OFFSET(cRiderState, mGroundForward, 0x3A0);
CHECK_OFFSET(cRiderState, mGroundSide, 0x3B0);
CHECK_OFFSET(cRiderState, HalfPipeNormal, 0x3C0);
CHECK_OFFSET(cRiderState, GroundVelocity, 0x3D0);
CHECK_OFFSET(cRiderState, mImpulse, 0x3E0);
CHECK_OFFSET(cRiderState, mImpactAccum, 0x3F0);
CHECK_OFFSET(cRiderState, mImpactAccum2, 0x3F4);
CHECK_OFFSET(cRiderState, InTunnel, 0x3FC);
CHECK_OFFSET(cRiderState, mBoundsMin, 0x400);
CHECK_OFFSET(cRiderState, mBoundsMax, 0x410);
CHECK_OFFSET(cRiderState, mBoundSphere, 0x420);
CHECK_OFFSET(cRiderState, mGroundPolyId, 0x430);
CHECK_OFFSET(cRiderState, mGroundMaterial, 0x434);
CHECK_OFFSET(cRiderState, mSurfaceType, 0x438);
CHECK_OFFSET(cRiderState, TestSurfaceType, 0x450);
CHECK_OFFSET(cRiderState, SnowOffset, 0x454);
CHECK_OFFSET(cRiderState, mGroundContactPoint, 0x460);
CHECK_OFFSET(cRiderState, mFinishTime, 0x470);
CHECK_OFFSET(cRiderState, mStartTick, 0x474);
CHECK_OFFSET(cRiderState, mFinishTick, 0x478);
CHECK_OFFSET(cRiderState, mPenaltyTicks, 0x47C);
CHECK_OFFSET(cRiderState, mDidNotFinish, 0x480);
CHECK_OFFSET(cRiderState, mEndOfTheWorldTimer, 0x484);
CHECK_OFFSET(cRiderState, PathPos, 0x490);
CHECK_OFFSET(cRiderState, IntersectPos, 0x4A0);
CHECK_OFFSET(cRiderState, AimTargetPos, 0x4B0);
CHECK_OFFSET(cRiderState, PrevPathParam, 0x4C0);
CHECK_OFFSET(cRiderState, PathParam, 0x4C4);
CHECK_OFFSET(cRiderState, PathDistXY, 0x4C8);
CHECK_OFFSET(cRiderState, PathHeading, 0x4CC);
CHECK_OFFSET(cRiderState, mDistToFinish, 0x4D0);
CHECK_OFFSET(cRiderState, MinDistanceLeft, 0x4D4);
CHECK_OFFSET(cRiderState, TotalPathDistance, 0x4D8);
CHECK_OFFSET(cRiderState, PathEventsCur, 0x4DC);
CHECK_OFFSET(cRiderState, NumPathEventsCur, 0x59C);
CHECK_OFFSET(cRiderState, ConsecutiveAirFrames, 0x5A0);
CHECK_OFFSET(cRiderState, VerticalJump, 0x5A4);
CHECK_OFFSET(cRiderState, DidPop, 0x5A8);
CHECK_OFFSET(cRiderState, RidingFlexRail, 0x5AC);
CHECK_OFFSET(cRiderState, DangerLevel, 0x5B0);
CHECK_OFFSET(cRiderState, mSmoothedHeading, 0x5B4);
CHECK_OFFSET(cRiderState, mVisitedIds, 0x5B8);
// The byte offsets of the vptrs of the cScriptObjRider base (its cScriptEntity's, at the base's start) and of that
// base's cScriptObject part (after cScriptObject's data): for the ctors / dtors written by hand as C, which store them.
#define RIDER_SCRIPTOBJRIDER_VPTR 0x6D0
#define RIDER_SCRIPTOBJECT_VPTR 0x6E8
CHECK_OFFSET(cRider, mAudioBraking, 0x750);   // right after the cScriptObjRider base (0x6D0 + 0x80)
RETAIL_VTABLE_ALIAS("_vt$6cRider", "cRider_vtbl")
RETAIL_VTABLE_ALIAS("_vt$6cRider$15cScriptObjRider", "cRider_cScriptObjRider_vtbl")
RETAIL_VTABLE_ALIAS("_vt$6cRider$13cScriptObject", "cRider_cScriptObject_vtbl")
CHECK_OFFSET(cRider, mAudioEdging, 0x754);
CHECK_OFFSET(cRider, mAudioPressure, 0x758);
CHECK_OFFSET(cRider, mAudioSpeed, 0x75C);
CHECK_OFFSET(cRider, LastMotionType, 0x760);
CHECK_OFFSET(cRider, LastSnowType, 0x768);
CHECK_OFFSET(cRider, LastLandSpeed, 0x770);
CHECK_OFFSET(cRider, mWipeoutSlideHandle, 0x774);
CHECK_OFFSET(cRider, mWipeoutTumbleHandle, 0x778);
CHECK_OFFSET(cRider, mRiderHandler, 0x77C);
CHECK_OFFSET(cRider, mAnimModel, 0x780);
CHECK_OFFSET(cRider, mRiderAnim, 0x784);
CHECK_OFFSET(cRider, mAirPredictor, 0x788);
CHECK_OFFSET(cRider, mFocusBox, 0x78C);
CHECK_OFFSET(cRider, mMetrix, 0x790);
CHECK_OFFSET(cRider, ActiveLights, 0x794);
CHECK_OFFSET(cRider, PlayerIrradiance, 0x7C0);
CHECK_OFFSET(cRider, mOverlapList, 0x860);
CHECK_OFFSET(cRider, mLineHint, 0x864);
CHECK_OFFSET(cRider, mWallHint, 0x868);
CHECK_OFFSET(cRider, mAIIndex, 0x86C);
CHECK_OFFSET(cRider, mViewIndex, 0x870);
CHECK_OFFSET(cRider, mIsHuman, 0x874);
CHECK_OFFSET(cRider, mIsActor, 0x878);
CHECK_OFFSET(cRider, mIsLocal, 0x87C);
CHECK_OFFSET(cRider, mLoadStep, 0x880);
CHECK_OFFSET(cRider, mRenderFlag, 0x884);
CHECK_OFFSET(cRider, mSafeRenderTick, 0x888);
CHECK_OFFSET(cRider, mAttachedEmitterFX, 0x88C);
CHECK_OFFSET(cRider, mBoltOnFX, 0x890);
CHECK_OFFSET(cRider, mLoadList, 0x894);
CHECK_OFFSET(cRider, mLOD, 0x898);
CHECK_OFFSET(cRider, mBoneHips, 0x89C);
CHECK_OFFSET(cRider, mBoneBoardRoot, 0x8A0);
CHECK_OFFSET(cRider, mBoneHead, 0x8A8);
CHECK_OFFSET(cRider, LHandSkelIndex, 0x8B0);
CHECK_OFFSET(cRider, RHandSkelIndex, 0x8B8);
CHECK_OFFSET(cRider, mUpperBodyBoneMask, 0x8C0);
CHECK_OFFSET(cRider, GraftFromUpperSpine, 0x8C8);
CHECK_OFFSET(cRider, mHeadBoneMask, 0x8D0);
CHECK_OFFSET(cRider, RightLeg, 0x8E0);
CHECK_OFFSET(cRider, LeftLeg, 0x910);
CHECK_OFFSET(cRider, mModelOffset, 0x9D0);
CHECK_OFFSET(cRider, CollideIntersectInfo, 0x9E0);
CHECK_OFFSET(cRider, CollideInfo, 0xA60);
CHECK_OFFSET(cRider, mSphereTree, 0xAA0);
CHECK_OFFSET(cRider, mShadowRendered, 0xAA4);
CHECK_OFFSET(cRider, mShadow, 0xAA8);
CHECK_OFFSET(cRider, PatchUV, 0xAAC);
CHECK_OFFSET(cRider, TrackPath, 0xAB4);
CHECK_OFFSET(cRider, AIPath, 0xAB8);
CHECK_OFFSET(cRider, mAIPathHint, 0xABC);
CHECK_OFFSET(cRider, mTrackPathHint, 0xAC0);
CHECK_OFFSET(cRider, mIsInNIS, 0xAC4);
CHECK_OFFSET(cRider, mHasTriggeredSpeechEvents, 0xAC8);
CHECK_OFFSET(cRider, mHiddenNIS, 0xAD0);
CHECK_OFFSET(cRider, mScriptCurrPosOffset, 0xAE0);
CHECK_OFFSET(cRider, mScriptCurrRotX, 0xAF0);
CHECK_OFFSET(cRider, mScriptCurrRotY, 0xAF4);
CHECK_OFFSET(cRider, mScriptCurrRotZ, 0xAF8);
CHECK_OFFSET(cRider, mNISShowBoardVisualFX, 0xAFC);
CHECK_OFFSET(cRider, mOnGroundNIS, 0xB00);
CHECK_OFFSET(cRider, mLastSpeed, 0xB04);
CHECK_OFFSET(cRider, mSoundHandles, 0xB08);
CHECK_OFFSET(cRider, mIsOnScreen, 0xB18);
CHECK_OFFSET(cRider, mUpdateMinAnimOnly, 0xB1C);
CHECK_OFFSET(cRider, mWipeoutRecoveryMode, 0xB20);
CHECK_OFFSET(cRider, mBoostMeterStart, 0xB24);
CHECK_OFFSET(cRider, mBoostSourceMask, 0xB28);
CHECK_OFFSET(cRider, mUberFlags, 0xB2C);
CHECK_OFFSET(cRider, mStartHandicap, 0xB30);
CHECK_OFFSET(cRider, mStatsIndex, 0xB34);

// EA's inline getters. ai/all_in_one_ai_begin.cpp has their out-of-line copies written out: it defines
// RIDER_GETTERS_WRITTEN_OUT, and nobody else emits a copy.
#ifndef RIDER_GETTERS_WRITTEN_OUT
#ifdef HOST
#define RIDER_GETTER inline __attribute__((gnu_inline))
#else
#define RIDER_GETTER inline
#endif
RIDER_GETTER float cRider::getAudioSpeed_0_to_1() const { return mAudioSpeed; }
RIDER_GETTER int cRider::getViewIndex() const { return mViewIndex; }
RIDER_GETTER int cRider::isLocal() { return mIsLocal; }
RIDER_GETTER int cRider::isLocalHuman() const { return mIsHuman && mIsLocal; }
RIDER_GETTER int cRider::isPastFinishLine() { return mFinishTime >= 0.0f; }
#undef RIDER_GETTER
#endif

extern char cRider_cScriptObjRider_vtbl[];
extern float kTerminalVelocityTable[2][3][4][2];
extern void* cRider_cScriptObject_vtbl[];
extern void* cRider_vtbl[];

extern "C" bool cRider_isChangeFakieGround(char* vrider);
extern "C" int cRider_isChangeFakieAir(cRider* rider);
extern "C" void cRider_checkObjectCollisions(cRider* self, t4Vector* norm);
extern "C" void cRider_doLeanPoseAdjust(cRider* self, sXf_LP* xf);
extern "C" void cRider_loadRider(void* vself);
extern "C" void cRider_updateBoundBox(cRider* self, sVec4* pin);
extern "C" void cRider_verifyRailslideModeDEBUG();
extern "C" void InitTerminalVelocityTable();
int compareLoadListNames(const void* firstEntry, const void* secondEntry) __asm__("compareLoadListNames__FPv");

#endif /* AI_RIDER_H */

