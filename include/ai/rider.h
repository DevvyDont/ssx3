#ifndef AI_RIDER_H
#define AI_RIDER_H
#pragma interface

// cRider: one snowboarder, a player's, the computer's or a mission's.
//
// It is the rider itself: where it is and how it moves (cRiderState), what the world sees of it (cBeing), its use as an
// actor by a script (cScriptObjRider), and its model, animation, sounds and path. What it does is in its parts, which
// share it as a virtual base: cRiderHandler's motions, controls and effects (ai/riderhandler.h), and through it
// cPlayer, cComputer and cMissionRider. The game runs updateSplit1 .. updateSplit12 in turn, each for all riders.
//
// Names are On Tour's where it has them. Where each member's name and meaning come from: docs/classes/rider.md.

#include "ai/surfacetype.h"
#include "ai/motionstate.h"
#include "common.h"
#include "layout.h"
#include "vtable.h"
#include "object/being.h"
#include "scripter/scriptobjrider.h"
#include "bx/math3d.h"
#include "animation/animmodel.h"
#include "render/irradiance.h"
#include "intersect/intersectinfo.h"
#include "intersect/worldinttypes.h"   // tIntHint
#include "path/pathstarttype.h"
#include "world/worldcache.h"   // tResourceID

class cRiderAnim;
struct cAirPredictor;
struct tBoundBox;                    // world/worldview.h
struct tLightRecord;                 // render/irradiance.h

struct cAttachedEmitterFX;          // visualfx/attachedemitterfx.h
struct cFocusBox;                   // ai/focusbox.h
struct cBoltOnFXInterface;          // visualfx/boltonfx.h
class cRiderMetrix;
class cRiderHandler;
struct cPlayerShadow;                // render/playershadow.h

// A value that slides towards a target by at most `rate` a frame.
struct cSlider {
    float cur;
    float rate;
    float target;

    void Update();      // a frame's slide
    // Jumps to v and stays there.
    void Set(float v) { target = v; cur = v; rate = 0.0f; }
    // Slides toward v by newRate a frame from now on.
    void RateSlide(float v, float newRate) { target = v; rate = newRate; }
};
typedef cSlider sRiderChannel; // the old name

// What a rider knows of another one (On Tour: tOpponentInfo). The three ticks: when they last ran into each other,
// overlapped, and when this one last punched the other.
struct sRiderPair {
    int mValid;
    int IsHuman;                            // 0x04
    float mDistance;
    float mAngle;                           // its bearing
    int CollideTick;
    int OverlapTick;
    int PunchTick;
    int mAggressive;
    int LastTauntTick;                      // 0x20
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

// What a stretch of a path is for (tPathEventNode::Type).
enum tPathEventType {
    PE_Null = 0, PE_FinishLine = 1, PE_Lap = 2, PE_Start = 3, PE_Shortcut = 4, PE_ShortcutOut = 5, PE_NearlyDone = 6,
    PE_OutOfGate = 7, PE_Tunnel = 8, PE_HalfWayPoint = 9, PE_End = 10, PE_Chapter = 11, PE_ResetZoneStart = 12,
    PE_DisableReset = 13, PE_ResetZoneEnd = 14, PE_Railslide = 15, PE_Jump = 16, PE_SpeedZone = 17, PE_UserFork = 18,
    PE_BoardPress = 19, PE_Fork = 20, PE_Num = 21
};

// A stretch of a path that means something to who comes along.
struct tPathEventNode {
    int Type;                               // 0x0 tPathEventType
    int Arg;                                // 0x4
    float ParamStart;                       // 0x8 where on the path
    float ParamEnd;                         // 0xC
};

struct tLegInfo {
    int ThighSkelIndex;                     // 0x00
    int CalfSkelIndex;                      // 0x04
    int FootSkelIndex;                      // 0x08
    tPose BoardRelativePose;                // 0x10 the foot on the board
};

// The rider's clothes and hair blow about in the wind: a secondary animation for the head, the torso and the legs each,
// played by the sequencers HeadRel2nd, TorsoRel2nd and LegsRel2nd. (Names ours; On Tour's cRider has none of it.)
struct tSecondaryAnim {
    int IsEnabled;                          // 0x00 something is worn there that can blow about
    tQuaternion RestRot;                    // 0x10 the inverse of the bone's rotation in the cruise pose
    tQuaternion RestRotFakie;               // 0x20 the same, riding fakie
};

// How a rider ran into something.
struct tCollideInfo {
    t4Vector Pos;                           // 0x00
    t4Vector Direct;                        // 0x10 where the rider was going
    t4Vector Reflect;                       // 0x20 the normal of what it hit
    float Vel;                              // 0x30 how fast they closed
};

// How one kind of ground rides and looks, by eSurfaceType.
struct tSurfData {
    float Gravity;                          // 0x00
    float TerminalVelocity;                 // 0x04
    float Dig;                              // 0x08
    float MaxLeanAngle;                     // 0x0C
    float AirHeight;                        // 0x10
    float PowderDepth1G;                    // 0x14
    float PowderDepth3G;                    // 0x18
    float PowderDamping;                    // 0x1C
    float AutoBoostSpeed;                   // 0x20
    float AutoBoostFactor;                  // 0x24
    float SlopeFactorHeadMult;              // 0x28
    float BackTurnHeadMult;                 // 0x2C
    float TurnKickFlare;                    // 0x30
    float TurnHeadAdjustRate;               // 0x34
    float TurnAdjustRate;                   // 0x38
    float LandingHardness;                  // 0x3C
    float MaxLandingPenetrationVel;         // 0x40
    int IsResetSurface;                     // 0x44
    float WakeAlpha;                        // 0x48
    float WakeSpeed;                        // 0x4C
    int CloudySprayActive;                  // 0x50
    float CloudySprayMaxHeight;             // 0x54
    int ParticleSnowTrailActive;            // 0x58
    float SnowBuildupAmount;                // 0x5C
    int ImpactActive;                       // 0x60
    int ImpactLarge;                        // 0x64
    float ImpactMultiplier;                 // 0x68
    float RockSprayChance;                  // 0x6C
    float SmallChunkySprayChanceScale;      // 0x70
    float LargeChunkySprayChanceScale;      // 0x74
    int ChunksUseWakeVelocity;              // 0x78
    float MinChunkWakeVelocityMult;         // 0x7C
    float MaxChunkWakeVelocityMult;         // 0x80
    int HasVeryTightTurnWake;               // 0x84
    int GrindingParticles;                  // 0x88
    int GrindingSparks;                     // 0x8C
    t2Vector SlipFriction[4];               // 0x90 a curve (cfmGraphEval): km/h -> the share of the speed lost a second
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

// A file of the rider's model or its textures, being loaded.
struct tRiderLoader {
    char FileName[256];                     // 0x000
    int FileOp;                             // 0x100 the load under way, or -1
    void* DataPtr;                          // 0x104

    bool isLoaded() const { return FileOp < 0 && DataPtr != 0; }
};

CHECK_OFFSET(tRiderLoader, FileName, 0x000);
CHECK_OFFSET(tRiderLoader, FileOp, 0x100);
CHECK_OFFSET(tRiderLoader, DataPtr, 0x104);
CHECK_SIZE(tRiderLoader, 0x108);

struct tRiderLoadList {
    tRiderLoader LoadList[40];              // 0x0000 the models, then the textures
    int MdlLoadNum;                         // 0x2940
    int TexLoadNum;                         // 0x2944
};

CHECK_OFFSET(tRiderLoadList, LoadList, 0x0000);
CHECK_OFFSET(tRiderLoadList, MdlLoadNum, 0x2940);
CHECK_OFFSET(tRiderLoadList, TexLoadNum, 0x2944);
CHECK_SIZE(tRiderLoadList, 0x2948);

// What is in control of the rider. How it moves: ai/motionstate.h.
enum eControlState {
    CS_Cruise = 0, CS_BoardPress = 1, CS_Prewind = 2, CS_Bump = 3, CS_NaturalAir = 4, CS_Spin = 5, CS_Gate = 6,
    CS_Railslide = 7, CS_Wipeout = 8, CS_Reset = 9, CS_FinishLine = 10, CS_Handplant = 11, CS_UberGrind = 12,
    CS_Void = 13, CS_Num = 14
};

// Whether the computer slows down for those behind and speeds up after those ahead.
enum eGlueStrengthLevel {
    AI_GLUE_NONE = 0, AI_GLUE_SLOWDOWN = 1, AI_GLUE_SPEEDUP = 2, AI_GLUE_ALL = 3, AI_GLUE_MaxNum = 4
};
// How far the rider has got with uber tricks: each one landed raises it.
enum eUberState {
    eUS_None = 0, eUS_UberCapable = 1, eUS_Uber = 2, eUS_UberTwo = 3, eUS_UberThree = 4, eUS_SuperUberCapable = 5,
    eUS_SuperUber = 6, eUS_SuperUberTwo = 7, eUS_SuperUberThree = 8, eUS_SuperUberFour = 9, eUS_SuperUberMax = 10,
    eUS_UltraUber = 11
};
enum eBoostMode { kBOOST_Unlimited = 0, kBOOST_Normal = 1, kBOOST_ExtraLeaky = 2, kBOOST_Off = 3 };
enum eBEAggLevel { kAGG_NONE = 0, kAGG_MILD = 1, kAGG_MOD = 2, kAGG_HARD = 3, kAGG_CHASE = 4, kAGG_NUMLEVELS = 5 };
// How the board lies on the rail: along it either way, or across it, front or back first.
enum eRailslideMode { kRSM_None = 0, kRSM_Riding = 1, kRSM_Fakie = 2, kRSM_FS = 3, kRSM_BS = 4, kRSM_Num = 5 };
// What the rider cheers or sulks about.
enum eReactionType {
    kREACT_None = 0, kREACT_Pos = 1, kREACT_UberPos = 2, kREACT_EarnComboPos = 3, kREACT_Neg = 4, kREACT_UberOn = 5,
    kREACT_UberOff = 6
};
// Why the game puts the rider back on the course by itself.
enum eAutoReset { eAR_None = 0, eAR_ResetSurface = 1, eAR_Stuck = 2, eAR_UberWipeout = 3, eAR_Scripted = 4 };
enum eHandplantMode {
    kHM_None = 0, kHM_Enter = 1, kHM_Balance = 2, kHM_TransitionReflect = 3, kHM_ExitBalanceThrough = 4,
    kHM_ExitBalanceReflect = 5, kHM_ExitBalanceCenter = 6, kHM_Num = 7
};
enum ePressMode { kPM_None = 0, kPM_Nose = 1, kPM_Tail = 2 };

// Where a rider is, how it moves and how its race goes.
struct cRiderState {
    cRiderState();
    int getSurfaceType() const { return mSurfaceType; }

    sRiderPair mRelations[6];               // 0x000 the other riders, by their mAIIndex
    int CheckID;                            // 0x0D8 -1 from the start on; nothing reads it
    float mRubberBandBehind;                // 0x0DC how far behind counts as far, for the computer (cm)
    float mRubberBandAhead;                 // 0x0E0 and how far ahead
    int mGlueStrengthLevel;                 // 0x0E4 eGlueStrengthLevel
    int PrevRanking;                        // 0x0E8 the place at the last checkpoint
    int RaceRanking;                        // 0x0EC the place, from 0
    int PissedOff;                          // 0x0F0 angry with another rider
    int LastPunchTick;                      // 0x0F4
    int PissedAIIndex;                      // 0x0F8 with whom, -1 for nobody
    int PissedOffType;                      // 0x0FC and how much, eBEAggLevel
    int ShouldCelebrateAtFinish;            // 0x100
    char unk_104[0xC];                      // 0x104
    t4Vector mPosition;                     // 0x110 with mRotation: getOrientation()
    t4Vector mRotation;                     // 0x120 a rotation, brought back to unit length each time it changes
    t4Vector mRootPoseOverridePos;          // 0x130 where the board is when it has come off: getBoardOrientation()
    t4Vector mRootPoseOverrideRot;          // 0x140
    int mUseRootPoseOverride;               // 0x150
    char unk_154[0xC];                      // 0x154
    t4Matrix RiderRoot;                     // 0x160 the pose's root: mMatrix with the lean and the landing in it
    t4Matrix mMatrix;                       // 0x1A0 mRotation and mPosition; rows: side, front, up, position
    t4Vector mVelocity;                     // 0x1E0 cm a second
    // By name; mSlewed is the old way to say them.
    union {
        cSlider mSlewed[19];                // 0x1F0
        struct {
            cSlider Lean;                   // to a side, into a turn
            cSlider AnimLean;               // the same for the animation
            cSlider TiltBwd;
            cSlider Brake;
            cSlider Crouch;
            cSlider RailBalance;
            cSlider AnimRailBalance;
            cSlider HandplantBalance;
            cSlider HandplantTilt;
            cSlider RailBoardTolScale;      // how far off a rail the board may come down on it
            cSlider BoardPressInto;
            cSlider BoardPressBal;
            cSlider BoardPressPivot;
            cSlider AirAdjRotFB;            // turning in the air: forward and back
            cSlider AirAdjRotLR;            // and to the sides
            cSlider PrewindSpin;
            cSlider PrewindFlip;
            cSlider BoardAlign;             // how far the board is laid on the snow, or chatters on it
            cSlider KneeOffset;             // at the start gate
        };
    };
    short SurfaceFlags;                     // 0x2D4 of the patch under the rider (isPatch...Surface)
    char unk_2D6[0x2];                      // 0x2D6
    int mWasFlipped;                        // 0x2D8 IsRidingFakie when a script took the rider
    float mSpinRate;                        // 0x2DC
    float mFlipRate;                        // 0x2E0
    float TerminalVelocity;                 // 0x2E4
    float mPowerUpBoostTimer;               // 0x2E8 seconds left, as the next two
    float mPowerUpTrickTimer;               // 0x2EC
    float mUberTimer;                       // 0x2F0
    int mUberLevel;                         // 0x2F4 eUberState
    float BoostPowerBar;                    // 0x2F8 the boost meter, 0 to 1
    float mBoostStrength;                   // 0x2FC how hard the rider boosts now
    float mTimeScale;                       // 0x300 1, or less in slow motion
    int mBoostMode;                         // 0x304 eBoostMode
    int mAllowNaturalAir;                   // 0x308
    float mBoostMaxSpeed;                   // 0x30C cm a second
    float mCheatSteerAlign;                 // 0x310 a cheat: how fast the ride turns to where the board points
    float mCheatSpeedLerp;                  // 0x314 and how fast it gets to mBoostMaxSpeed
    float LegIK;                            // 0x318 how far the legs follow the board: 0 the animation's, 1 the board's
    float ChatterMag;                       // 0x31C the board's chatter on rough snow
    int IsRidingFakie;                      // 0x320
    int IsGoofyStance;                      // 0x324
    int RailslideMode;                      // 0x328 eRailslideMode
    int HandplantMode;                      // 0x32C eHandplantMode
    int PressMode;                          // 0x330 ePressMode
    char unk_334[0xC];                      // 0x334
    t4Vector PunchVect;                     // 0x340 where the punch goes
    float PunchStrength;                    // 0x350
    int ReactionEventTick;                  // 0x354 when to play the reaction, -1 for none
    int ReactionEventType;                  // 0x358 eReactionType
    float ProximityActionDelay;             // 0x35C seconds since the last look at another rider
    float JumpHeldSec;                      // 0x360
    unsigned int mAnimFilter;               // 0x364 the character's bit: which of the animations are its own
    char unk_368[0x8];                      // 0x368
    t4Vector mGroundNormal;                 // 0x370
    t4Vector LastGroundNormal;              // 0x380
    t4Vector DampGroundNormal;              // 0x390 mGroundNormal, following slowly
    t4Vector mGroundForward;                // 0x3A0 the front, along the ground
    t4Vector mGroundSide;                   // 0x3B0
    t4Vector HalfPipeNormal;                // 0x3C0
    t4Vector GroundVelocity;                // 0x3D0 of what the rider stands on
    t4Vector mImpulse;                      // 0x3E0 what a collision pushes the rider by; dies down
    float mImpactAccum;                     // 0x3F0 how much it has been beaten about lately; too much and it is reset
    float mImpactAccum2;                    // 0x3F4 the same, dying down slower: for a rider in the air
    float DigForce;                         // 0x3F8
    int InTunnel;                           // 0x3FC
    t4Vector mBoundsMin;                    // 0x400 with mBoundsMax: getBoundBox()
    t4Vector mBoundsMax;                    // 0x410
    t4Vector mBoundSphere;                  // 0x420 w is the radius
    tResourceID mGroundPolyId;              // 0x430 the terrain patch under the rider
    int mGroundMaterial;                    // 0x434 the number of the mountain's section, not a material (getSectionID)
    int mSurfaceType;                       // 0x438 eSurfaceType
    char unk_43C[0x14];                     // 0x43C
    int TestSurfaceType;                    // 0x450
    float SnowOffset;                       // 0x454 the height above the ground
    char unk_458[0x8];                      // 0x458
    t4Vector mGroundContactPoint;           // 0x460
    float mFinishTime;                      // 0x470 below 0 while racing, then the seconds since the line
    int mStartTick;                         // 0x474
    int mFinishTick;                        // 0x478 with the penalty in it
    int mPenaltyTicks;                      // 0x47C
    int mDidNotFinish;                      // 0x480
    int mEndOfTheWorldTimer;                // 0x484 frames with a fall ahead that never ends
    char unk_488[0x8];                      // 0x488
    t4Vector PathPos;                       // 0x490 the nearest point of the AI path
    t4Vector IntersectPos;                  // 0x4A0 a point of it further on
    t4Vector AimTargetPos;                  // 0x4B0 what the computer steers for
    float PrevPathParam;                    // 0x4C0 PathParam a frame before
    float PathParam;                        // 0x4C4 how far along the AI path
    float PathDistXY;                       // 0x4C8 and how far from it
    float PathHeading;                      // 0x4CC
    float mDistToFinish;                    // 0x4D0
    float MinDistanceLeft;                  // 0x4D4 the least so far: a checkpoint counts once
    float TotalPathDistance;                // 0x4D8
    tPathEventNode PathEventsCur[12];       // 0x4DC the track path's events the rider is in
    int NumPathEventsCur;                   // 0x59C
    int ConsecutiveAirFrames;               // 0x5A0
    float VerticalJump;                     // 0x5A4
    bool DidPop;                            // 0x5A8
    bool RidingFlexRail;                    // 0x5AC
    int DangerLevel;                        // 0x5B0
    float mSmoothedHeading;                 // 0x5B4 the slope's angle, smoothed
    enum { kInvalidRID = 0xFFFFFFFF };
    unsigned int mVisitedIds[64];           // 0x5B8 the objects hit last, kInvalidRID after the last one
    char unk_6B8[0x8];                      // 0x6B8

    // On Tour has each of these pairs as one member.
    tPose& getOrientation() { return *(tPose*)&mPosition; }
    tPose& getBoardOrientation() { return *(tPose*)&mRootPoseOverridePos; }
    // Riding with the other foot forward than the rider's own.
    bool getFakie() const { return IsRidingFakie != IsGoofyStance; }

    // The pose's, not the ride's.
    t4Vector getPosedSide() const { return RiderRoot.row[0]; }
    t4Vector getPosedFront() const { return RiderRoot.row[1]; }
    t4Vector getPosedUp() const { return RiderRoot.row[2]; }
    t4Vector getPosedPosition() const { return RiderRoot.row[3]; }
    // Every slider at rest: the landing tolerance's scale at 1, the others at 0.
    void resetSliders()
    {
        Lean.Set(0.0f);
        AnimLean.Set(0.0f);
        TiltBwd.Set(0.0f);
        Brake.Set(0.0f);
        Crouch.Set(0.0f);
        RailBalance.Set(0.0f);
        AnimRailBalance.Set(0.0f);
        HandplantBalance.Set(0.0f);
        HandplantTilt.Set(0.0f);
        RailBoardTolScale.Set(1.0f);
        BoardPressInto.Set(0.0f);
        BoardPressBal.Set(0.0f);
        BoardPressPivot.Set(0.0f);
        AirAdjRotFB.Set(0.0f);
        AirAdjRotLR.Set(0.0f);
        PrewindSpin.Set(0.0f);
        PrewindFlip.Set(0.0f);
        BoardAlign.Set(0.0f);
        KneeOffset.Set(0.0f);
    }
};

HOST_OWN_LAYOUT(cRiderState); // runtime-only (cRider's base); adjacent bools DidPop / RidingFlexRail
CHECK_SIZE(cRiderState, 0x6C0);

union tControlCmd;
struct cWorldIntersectType;
struct tSSXFrameActor;
struct tBEBoltDef;

enum eWipeoutRecoveryMode { kWRM_Slower = 0, kWRM_Normal = 1, kWRM_Faster = 2 };

// What a mission can ask of a rider (getMissionInt). Stall, OffAxis and Inverted are answered with 0.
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

struct cRider : public cRiderState, public cBeing, public cScriptObjRider {
    // The bases, cRiderState, cBeing and cScriptObjRider (ai/rider, object/being, scripter/scriptobjrider), come first.
    float mAudioBraking;                    // 0x750 these four 0 to 1, for the sounds of the ride
    float mAudioEdging;                     // 0x754
    float mAudioPressure;                   // 0x758
    float mAudioSpeed;                      // 0x75C
    int LastMotionType[2];                  // 0x760
    int LastSnowType[2];                    // 0x768
    float LastLandSpeed;                    // 0x770 how loud the landing is
    int mWipeoutSlideHandle;                // 0x774 sounds, -1 for none
    int mWipeoutTumbleHandle;               // 0x778
    cRiderHandler* mRiderHandler;           // 0x77C
    cAnimModel* mAnimModel;                 // 0x780
    cRiderAnim* mRiderAnim;                 // 0x784
    cAirPredictor* mAirPredictor;           // 0x788
    cFocusBox* mFocusBox;                   // 0x78C
    cRiderMetrix* mMetrix;                  // 0x790
    enum { kMaxActiveLights = 8 };
    tLightRecord* ActiveLights[kMaxActiveLights];  // 0x794 the world lights that light the rider
    char unk_7B4[0xC];                      // 0x7B4
    tIrradianceInfo PlayerIrradiance;       // 0x7C0
    cOverlapList* mOverlapList;             // 0x860 what is near enough to hit
    tIntHint* mLineHint;                    // 0x864 what the last test for ground hit, to try first
    tIntHint* mWallHint;                    // 0x868
    int mAIIndex;                           // 0x86C the rider's number
    int mViewIndex;                         // 0x870 the split screen's half; more than 1 for a rider without a view
    bool mIsHuman;                          // 0x874
    int mIsActor;                           // 0x878
    int mIsLocal;                           // 0x87C
    // How far loadRider has got.
    enum eLoadStep {
        kLoadStepNone = 0, kLoadStepListFiles = 1, kLoadStepLoadFiles = 2, kLoadStepAddTextures = 3,
        kLoadStepFreeFiles = 4, kLoadStepCompile = 5, kLoadStepSetUp = 6, kLoadStepDone = 7
    };
    int mLoadStep;                          // 0x880 eLoadStep
    int mRenderFlag;                        // 0x884
    enum { kSafeRenderTickUnset = -1 };
    int mSafeRenderTick;                    // 0x888
    cAttachedEmitterFX* mAttachedEmitterFX;  // 0x88C
    cBoltOnFXInterface* mBoltOnFX;          // 0x890
    tRiderLoadList* mLoadList;              // 0x894 the model and texture files while they load, else 0
    // By the rider's size on the screen.
    enum eRiderLOD { kLOD_Near = 0, kLOD_Mid = 1, kLOD_Far = 2 };
    int mLOD;                               // 0x898 eRiderLOD
    int mBoneHips;                          // 0x89C the model's bones, by index
    int mBoneBoardRoot;                     // 0x8A0
    int mBoneBoardChild;                    // 0x8A4
    int mBoneHead;                          // 0x8A8
    int MidSpineSkelIndex;                  // 0x8AC
    int LHandSkelIndex;                     // 0x8B0
    int LForearmSkelIndex;                  // 0x8B4
    int RHandSkelIndex;                     // 0x8B8
    int RForearmSkelIndex;                  // 0x8BC
    int64_t mUpperBodyBoneMask;             // 0x8C0 the bones an animation played over the ride moves, a bit each
    int64_t GraftFromUpperSpine;            // 0x8C8
    int64_t mHeadBoneMask;                  // 0x8D0
    char unk_8D8[0x8];                      // 0x8D8
    tLegInfo RightLeg;                      // 0x8E0
    tLegInfo LeftLeg;                       // 0x910
    tSecondaryAnim HeadRel2nd;              // 0x940
    tSecondaryAnim TorsoRel2nd;             // 0x970
    tSecondaryAnim LegsRel2nd;              // 0x9A0
    t4Vector mModelOffset;                  // 0x9D0
    tIntersectInfo CollideIntersectInfo;    // 0x9E0 the object the rider has run into this frame
    tCollideInfo CollideInfo;               // 0xA60 and how
    cRiderSphereTree* mSphereTree;          // 0xAA0
    int mShadowRendered;                    // 0xAA4 the shadow's texture is drawn once a frame
    cPlayerShadow* mShadow;                 // 0xAA8
    t2Vector PatchUV;                       // 0xAAC where in the terrain patch
    cTrackPath* TrackPath;                  // 0xAB4
    cAIPath* AIPath;                        // 0xAB8
    tPathIntersectInfo* mAIPathHint;        // 0xABC where the paths were met last, to search on from
    tPathIntersectInfo* mTrackPathHint;     // 0xAC0
    int mIsInNIS;                           // 0xAC4 a script has the rider
    int mHasTriggeredSpeechEvents;          // 0xAC8
    char unk_ACC[0x4];                      // 0xACC
    int mHiddenNIS;                         // 0xAD0
    char unk_AD4[0xC];                      // 0xAD4
    t4Vector mScriptCurrPosOffset;          // 0xAE0 where the script's animation started from
    float mScriptCurrRotX;                  // 0xAF0
    float mScriptCurrRotY;                  // 0xAF4
    float mScriptCurrRotZ;                  // 0xAF8
    int mNISShowBoardVisualFX;              // 0xAFC
    int mOnGroundNIS;                       // 0xB00
    float mLastSpeed;                       // 0xB04
    int mSoundHandles[4];                   // 0xB08 a script's sounds, -1 for none
    int mIsOnScreen;                        // 0xB18
    int mUpdateMinAnimOnly;                 // 0xB1C not seen, or too far off for more than the least of its animation
    int mWipeoutRecoveryMode;               // 0xB20 eWipeoutRecoveryMode
    float mBoostMeterStart;                 // 0xB24 the boost meter at the start
    int mBoostSourceMask;                   // 0xB28 what fills the boost meter
    int mUberFlags;                         // 0xB2C 1: uber grabs, 2: uber rails
    int mStartHandicap;                     // 0xB30 seconds held at the gate
    int mStatsIndex;                        // 0xB34 the level the stats are forced to (setForcedAttribLevel)

    // One of the (at most two) riders whose view is on the screen.
    bool hasView() const { return (unsigned int)mViewIndex < 2; }
    bool isPastLine() const { return mFinishTime >= 0.0f; }

    cRider();
    virtual ~cRider();

    // Setting it up. loadRider is called each frame until isLoaded.
    void initOnce(bool LoadAsync);
    void initAlways();
    void addFocusBox();
    void addRiderMetrix();
    void loadRider();
    bool isLoaded();
    bool isSafeToDelete();
    int collectWornParts(tBEBoltDef** list);
    void parsePartsFromBuf(void* pData) __asm__("cRider_parsePartsFromBuf");
    void addPartModelsToLoadList(tBEBoltDef** list, int n);
    void addPartTexturesToLoadList(tBEBoltDef** list, int n);

    // Putting it somewhere.
    void putAt(const t4Vector& pos, const t4Vector& desFront, float height, int initAnim) __asm__("cRider_putAt");
    void putAtStartpoint(int StartpointID, tPathStartType StartpointType);
    void putAtDropOffBC();
    void cleanupAfterPutAt(bool resetCamera);
    virtual void transport(const t4Matrix& mat);
    virtual void initForMission(const t4Matrix& mat);
    void resetForMission();
    t4Vector getEventStartPos();
    float getStartGateKneeOffset();
    float getStartGateHorizOffset();

    // The frame, in this order (cAI::update). updateSplitPaused instead while the game is paused.
    void updateSplitPaused();
    void updateSplit1();
    void updateSplit2();
    void updateSplit3();
    void updateSplit4();
    void updateSplit5();
    void updateSplit6();
    void updateSplit7();
    void updateSplit8();
    void updateSplit9();
    void updateSplit10();
    void updateSplit11();
    void updateSplit12();
    void updateSplitMiscFX();

    // Its steps.
    void updateBoost();
    void updateOverlapList();
    void updateTimeWarp(float DesiredTimeWarp);
    void updateAnimation(float timescale);
    void updateLegIK();
    void updateSkeleton();
    void updateSecondaryAnims();
    void doLegIK(tLegInfo& leg, const tPose& targetFootPose, float frac);
    void doLeanPoseAdjust(tPose& root);
    void updateBoundBox(t4Vector* pRiderPos);
    void updateFocus();
    void updateHandlerFX();
    void updateDangerLevel();
    void updateTerminalVelocity();
    void updateTestSurface();
    void updateWind();
    void updateActiveLights();
    void updateLOD();
    bool updateFinishTest();
    int syncCheckSum();

    // Drawing it.
    int renderClip();
    int renderLights();
    void renderBody();
    void renderShadow();
    void RenderShadow();
    void renderFX();
    void renderAttachedEmitterFX();
    void SetRiderLights();
    void flushActiveLights();
    void setRenderFlag(bool renderFlag) { mRenderFlag = renderFlag; mSafeRenderTick = -1; }
    int getRenderFlag() const { return mRenderFlag; }
    void setSafeRenderTick(int safeRenderTick) { mSafeRenderTick = safeRenderTick; }
    int getSafeRenderTick() const { return mSafeRenderTick; }
    int GetRiderLOD() { return mLOD; }
    int IsRiderOnScreen() { return mIsOnScreen; }

    // Who it is.
    virtual int getAIIndex() const { return mAIIndex; }
    void setAIIndex(int aiIndex) { mAIIndex = aiIndex; }
    int getViewIndex() const { return mViewIndex; }
    void setViewIndex(int viewIndex) { mViewIndex = viewIndex; }
    virtual bool isHuman() const { return mIsHuman; }
    void setHuman() { mIsHuman = true; }
    virtual bool isComputer() const { return !mIsHuman; }
    int isActor() const { return mIsActor; }
    void setActor() { mIsActor = true; }
    int isLocal() { return mIsLocal; }
    void setLocal(bool isLocal) { mIsLocal = isLocal; }
    int isLocalHuman() const { return mIsHuman && mIsLocal; }
    int getIdentity() const;
    int getCheatIdentity();

    // Where it is and how it moves.
    virtual t4Vector* getPosition() { return &mPosition; }
    virtual t4Vector* getVelocity() { return &mVelocity; }
    const t4Vector* getPositionPointer() const { return &mPosition; }
    t4Vector getRotation() const { return mRotation; }
    t4Vector getSide() const { return mMatrix.row[0]; }
    t4Vector getFront() const { return mMatrix.row[1]; }
    t4Vector getUp() const { return mMatrix.row[2]; }
    t4Vector getGroundNormal() const { return mGroundNormal; }
    tBoundBox& getBoundBox() { return *(tBoundBox*)&mBoundsMin; }
    t2Vector& getPatchUV() { return PatchUV; }
    void setVelocity(const t4Vector& velocity) { mVelocity = velocity; }
    t4Vector getHipPosition() const;
    t4Vector getHeadPosition() const;
    float getHeading() { return ATan2F(getFront().y, getFront().x); }
    float getSmoothedHeading() { return mSmoothedHeading; }
    float getMass() const;
    float getVerticalJump() { return VerticalJump; }
    int didPop() { return DidPop; }
    int isPipeJump();
    bool isInVertZone();
    int isVertZoneApplicable();
    static float getVertDangerAngleMin();
    int isGroundNormalValid();
    int isRidingFlexRail() { return RidingFlexRail; }
    int isInTunnel() { return InTunnel; }
    void setInTunnel(bool value) { InTunnel = value; }
    int getPatchRID() { return mGroundPolyId.m_uiRID; }
    int getSectionID() { return mGroundMaterial; }
    void EulerToQuat(tQuaternion& quat, float heading, float pitch, float roll);
    void rotateOrientation(const t4Vector& axis, float angle);
    void updateOrientationImplicit();
    void alignRiderAxis(const t4Vector& desUp, const t4Vector& desFront, float rateFactor, float maxRate);
    void snapAxisIncrement(float& y, float& x, float rad, float deadZone);
    virtual void applyBoost(const t4Vector& f);
    void applyJumpPop(float jumpPower);

    // What it does.
    eMotionState getMotionState();
    void setMotionState(int motionState);
    const char* getMotionStateName() const;
    eControlState getControlState() __asm__("cRider_getControlState__FPv");
    void setControlState(int controlState);
    const char* getControlStateName() const;
    void getControlCmd(tControlCmd& cmd);
    void setupLean(float desLean);
    void setupRailBalance(float desBal);
    void setupCrouchBrake(float desCrouch, float desBrake);
    void setupBoostWarp(bool isHeld, bool isPressed);
    void doChangeFakie();
    bool isChangeFakieGround();
    bool isChangeFakieAir();
    void doRailslideModeOrientation();
    void undoRailslideModeOrientation();
    void verifyRailslideModeDEBUG();
    float getGrabAnimSpeedScale() const;
    int isUberGrabAllowed() { return mUberFlags & 1; }
    int isUberRailAllowed() { return (mUberFlags >> 1) & 1; }
    int getMissionInt(eMissionQuery query) __asm__("cRider_getMissionInt");

    // Whether it is time to start something. true: it has.
    void checkForReaction();
    void checkForProximityAction();
    bool checkForReset(bool isResetInput, eAutoReset forceAutoReset) __asm__("cRider_checkForReset");
    bool checkForBoardPress(float boardPress);
    bool checkForPrewind(bool isJumpHeld, bool isJumpPressed);
    bool checkForFinishLine();
    bool checkForPunch(bool isLeft, bool isRight);

    // Running into things.
    float objectIntersect(cWorldIntersectType& w, tIntersectInfo& ti);
    virtual bool isIntersecting(tInstanceRecord* instance) const;
    void checkObjectCollisions(const t4Vector* grndNorm);
    void doObjectCollision(tInstanceRecord* inst, const tCollideInfo& tc, const tIntersectInfo& ti, float param);
    void updateCollideInfo();
    void reactToCollision(const tCollideInfo& tc, int surfaceType);
    void turnFromCollision(const tIntersectInfo& ti);
    void moveFromCollision(const t4Vector& offset);
    bool checkRailBoardCollisions();
    bool checkRailBodyCollisions();
    bool isRailBoardIntersect(const t4Vector& railPos, const t4Vector& railDir);
    bool isRailLandSuccess(tIntersectInfo& ti);
    bool checkHandplantCollisions(bool isTransThrough);
    void checkOpponentCollisions();
    void doOpponentCollision(cRider* other, float delVel, t4Vector& norm, bool isPunch);
    void doBump(const tCollideInfo& tc, bool isSpeak);

    // What has happened: the points, the boost, the sounds and the replay's chapters follow from it.
    void flagEventBoostPowerUp(int mask, float amt);
    virtual void flagEventSpeedBoost(float amount);
    virtual void flagEventTrickBoost(float amount);
    virtual void flagEventTrickMultiplier(float value);
    void flagEventBump(cRider* attacker);
    void flagEventBumpKnockdown(cRider* attacker);
    void flagEventPunch(cRider* attacker);
    void flagEventPunchKnockdown(cRider* attacker);
    void flagEventAddPoints(int points);
    void flagEventLand(bool isPipe, int rsm, int pressMode, const tIntersectInfo* evt, float speed)
        __asm__("cRider_flagEventLand");
    void flagEventWipeout(int anim, bool isPunch, int surf, const tCollideInfo* evt) __asm__("cRider_flagEventWipeout");
    void flagEventWipeoutRecover(bool isUserRecover);
    void flagEventReaction(eReactionType mode, float forceDelaySec);
    void flagEventWorld(int kind, float amt);
    void flagEventPathCheckpoint(int* checkpoint) __asm__("cRider_flagEventPathCheckpoint");
    void flagEventPathEvent(const tPathEventNode* pathEvent, bool isPrev, bool isCur);
    float flagEventMissionStart();
    void flagEventMissionSuccess(int peakID, int money);
    void flagEventAddCollectible(int peakID, int money);

    // The race.
    void doFinishEvent();
    void quitEvent();
    void setStartTick(int startTick) { mStartTick = startTick; }
    int getStartTick() { return mStartTick; }
    void setFinishTick(int finishTick) { mFinishTick = finishTick; }
    int getFinishTick() { return mFinishTick; }
    void setPenaltyTicks(int penaltyTicks) { mPenaltyTicks = penaltyTicks; }
    int getPenaltyTicks() { return mPenaltyTicks; }
    void setDidNotFinish(bool didNotFinish) { mDidNotFinish = didNotFinish; }
    int getDidNotFinish() { return mDidNotFinish; }
    void setRaceUnfinished() { mFinishTime = -1.0f; }
    void setFinishedRace() { if (mFinishTime < 0.0f) mFinishTime = 0.0f; }
    int isPastFinishLine() { return mFinishTime >= 0.0f; }
    int isFinishedRace() { return mFinishTime >= 10.0f; }
    int estimateFinishTick();
    int estimateFinishScore();
    void setPreviousRanking(int value) { PrevRanking = value; }
    int getPreviousRanking() { return PrevRanking; }
    bool isOnRaceCourse() { return mGroundMaterial < 17; }
    bool isOnHalfPipeCourse() { return mGroundMaterial >= 11 && mGroundMaterial <= 13; }

    // The paths.
    void initPath(bool flag);
    void updateTrackPath();
    void updateAIPath();
    void checkAIPathSwitch(bool keep);
    void checkTrackPathSwitch(bool skipCur);
    void checkTrackPathEvents(float& pathDistXY, float& pathParam, t4Vector& pathPos)
        __asm__("cRider_checkTrackPathEvents");
    void switchToResetPath();
    float calculateAheadDist(int useNormalDistance);
    float getDistanceLeft() const;
    float getTotalPathDistance() const;
    void setTotalPathDistance(float fparg0) { TotalPathDistance = fparg0; }
    t4Vector& getPathPos() { return PathPos; }
    t4Vector& getIntersectPos() { return IntersectPos; }
    cTrackPath* getTrackPath() { return TrackPath; }
    void setTrackPath(cTrackPath* value) { TrackPath = value; }
    cAIPath* getAIPath() { return AIPath; }
    void setAIPath(cAIPath* value) { AIPath = value; }

    // What the race's rules set.
    void initBoost();
    void setInitialBoost(float fparg0) { mBoostMeterStart = fparg0; }
    void setBoostMode(eBoostMode boostMode) { mBoostMode = boostMode; initBoost(); }
    int getBoostMode() { return mBoostMode; }
    void setBoostPowerSource(int sourceMask) { mBoostSourceMask = sourceMask; }
    void setUbersAllowed(int uberAllowedFlags);
    void setWipeoutRecoveryMode(eWipeoutRecoveryMode value) { mWipeoutRecoveryMode = value; }
    int getWipeoutRecoveryMode() { return mWipeoutRecoveryMode; }
    void setLaunchDelaySecs(int handicap) { mStartHandicap = handicap; }
    int getLaunchDelaySecs() { return mStartHandicap; }
    void setNaturalAirMode(int value) { mAllowNaturalAir = value; }
    int getNaturalAirMode() { return mAllowNaturalAir; }
    void setForcedAttribLevel(int statsIndex) { mStatsIndex = statsIndex; }

    // Its parts.
    cAnimModel* getAnimModel() { return mAnimModel; }
    cRiderAnim* getRiderAnim() { return mRiderAnim; }
    cRiderHandler* getRiderHandler() { return mRiderHandler; }
    cRiderMetrix* getMetrix() { return mMetrix; }
    cAirPredictor* getAirPredictor() { return mAirPredictor; }
    cRiderSphereTree* getSphereTree() { return mSphereTree; }
    void* getFocusBox() { return mFocusBox; }
    void* getShadow() const { return mShadow; }

    // As an actor in a script.
    virtual void OnStartObjectUse(int playerID);
    virtual void OnEndObjectUse(int playerID);
    virtual void OnInSeqUpdate(cScriptPlayerEntity* pEntity, int type, float currFrame, float frameDelta,
                               int eventBits);
    virtual void OnInSeqKeyEvent(cScriptPlayerEntity* pEntity, int type, float currFrame, int eventBits);
    virtual cRider* GetAttachedRider() { return this; }
    void DoInSeqAnimUpdate(tSSXFrameActor* pFrameInfo, float currFrame, float frameDelta, int eventBits);
    void DoInSeqSoundUpdate(tSSXFrameActor* pFrameInfo, float currFrame, float frameDelta, int eventBits)
        __asm__("cRider_DoInSeqSoundUpdate");
    void SetNISGroundVectors(t4Vector* pRiderPos) __asm__("cRider_SetNISGroundVectors");
    t4Vector GetNISEndPosition();
    int IsInNIS() { return mIsInNIS; }
    int IsOnGroundInNIS() { return mOnGroundNIS; }
    int DoForceBoardVisualFXForNIS() { return mIsInNIS && !mHiddenNIS && mNISShowBoardVisualFX; }
    void cancelRiderTransitions();

    // Its sounds.
    int GetWipeoutSlideHandle() { return mWipeoutSlideHandle; }
    void SetWipeoutSlideHandle(int slideHandle) { mWipeoutSlideHandle = slideHandle; }
    int GetWipeoutTumbleHandle() { return mWipeoutTumbleHandle; }
    void SetWipeoutTumbleHandle(int tumbleHandle) { mWipeoutTumbleHandle = tumbleHandle; }
    float getAudioBraking_0_to_1() const { return mAudioBraking; }
    float getAudioEdging_0_to_1() const { return mAudioEdging; }
    float getAudioPressure_0_to_1() const { return mAudioPressure; }
    float getAudioSpeed_0_to_1() const { return mAudioSpeed; }

    // The player's controller shakes; nothing for the others.
    virtual void vibrationReset() {}
    virtual void vibrationBump(float) {}
    virtual void vibrationRumble(float) {}
    virtual void vibrationUpdate() {}

    // How well a path suits the computer.
    virtual float scorePath(cAIPath* path) = 0;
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
CHECK_OFFSET(cRider, MidSpineSkelIndex, 0x8AC);
CHECK_OFFSET(cRider, LHandSkelIndex, 0x8B0);
CHECK_OFFSET(cRider, LForearmSkelIndex, 0x8B4);
CHECK_OFFSET(cRider, RHandSkelIndex, 0x8B8);
CHECK_OFFSET(cRider, RForearmSkelIndex, 0x8BC);
CHECK_OFFSET(cRider, mUpperBodyBoneMask, 0x8C0);
CHECK_OFFSET(cRider, GraftFromUpperSpine, 0x8C8);
CHECK_OFFSET(cRider, mHeadBoneMask, 0x8D0);
CHECK_OFFSET(cRider, RightLeg, 0x8E0);
CHECK_OFFSET(cRider, LeftLeg, 0x910);
CHECK_OFFSET(cRider, HeadRel2nd, 0x940);
CHECK_OFFSET(cRider, TorsoRel2nd, 0x970);
CHECK_OFFSET(cRider, LegsRel2nd, 0x9A0);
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

extern char cRider_cScriptObjRider_vtbl[];
extern float kTerminalVelocityTable[2][3][4][2];
extern void* cRider_cScriptObject_vtbl[];
extern void* cRider_vtbl[];

extern "C" bool isChangeFakieGround__6cRider(char* vrider);
extern "C" void InitTerminalVelocityTable();
int riderLoaderCmp(const void* p0, const void* p1) __asm__("compareLoadListNames__FPv");

#endif /* AI_RIDER_H */

