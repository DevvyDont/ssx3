#ifndef AI_RIDERHANDLER_H
#define AI_RIDERHANDLER_H
#pragma interface

// cRiderHandler: the rider "brain" shared by cPlayer (ai/player.h) and cComputer (ai/computer.h), both of which start
// with it at offset 0. It is a composite of 31 rider parts - 6 motions (one per eMotionState), 14 controls (one per
// eControlState) and 11 visual FX - that each derive *virtually* from cRider, so every part holds its own g++ 2.95
// virtual-base pointer (_vb$6cRider) to the one cRider that follows the complete object (cPlayer + 0xE10, cComputer
// + 0xF50); code reaches the rider by converting (`cRider* r = handler;`, a null test) or through a part's own
// members (`this->cGroundMotion::m`). After the parts come a 32nd base, cPlayerLights (0xD30), then cRiderHandler's
// own members: MotionState, ControlState and its vptr. EA's source: d:/ssx/code/source/ai/riderhandler.cpp (preview
// assert path; the parts have their own files, ai/motion/<x>motion.cpp, ai/control/<x>control.cpp,
// visualfx/<x>fx.cpp, and could get their own headers).
//
// Size 0xDF0: [R] _vt$13cRiderHandler$6cRider (cRiderHandler_cRider_vtbl) has offset-to-top -0xDF0, and the constructor
// cRiderHandler_cRiderHandler constructs the cRider at this + 0xDF0 when in charge; cPlayer and cComputer put their
// own fields at 0xDF0. Part order and offsets: [R] that constructor (each part's vbptr store, the out-of-line part
// constructors with their in-charge vbase offsets, and the part vtables' offset-to-top), [R] the state dispatchers
// (cRiderHandler_loseMotionState / cRiderHandler_gainMotionState / cRiderHandler::stepMotion / cRiderHandler::resolveMotion call part N at this + offset for
// MotionState N; cRiderHandler_loseControlState / cRiderHandler_gainControlState / cRiderHandler::updateControl likewise for ControlState) and [R] the state name
// tables cRiderHandler_motionStateNames ("Ground" .. "Handplant") and ControlStateNames ("Cruise" .. "Void"). The class names are EA's: the
// preview's _vt$<n><Class>$6cRider vtables and On Tour's base list `class cRiderHandler : cRider, cAirMotion,
// cWipeoutMotion, ... cCheatFX` (same order). NOTE builds/x/v2/vtables_v2.tsv mislabels several retail part vtables
// (e.g. cResetControl_cRider_vtbl is cResetControl's, not cHandplantMotion's); src/ai/riderhandler.cpp's equates are
// right.
//
// Each motion/control part is [state][vbptr][pad]: g++ 2.95 lays a class out as non-virtual bases, then the vbase
// pointers, then its own members, and EA wrote `class cGroundMotion : public cGroundMotionState, virtual public
// cRider` (On Tour's DWARF has the c<Part>State classes and their enums, e.g. cWipeoutMotionState::eWMotionState).
// The state members are [O] On Tour's c<Part>State members, placed by retail use: retail's bools are words, and
// three classes differ from On Tour (cSpinControlState lacks CurrentUberVar, cWipeoutControlState has one
// BoardPrevPose, cCruiseControl has no state). The parts never declare new virtuals (their vtables live in the
// cRider), so they have no vptr of their own. The FX parts are [vbptr][data]: cBoardWakeFX, cBoardSparkFX,
// cSpeedBoostFX, cTrickBoostFX and cAirStreamerFX have On Tour's members placed by retail use (On Tour's
// cSpeedBoostFX / cTrickBoostFX / cAirStreamerFX no longer derive from cRider, so their members sit 4 bytes higher
// in retail, after the vbptr); the other FX parts are raw after the vbptr (their own units have views).
// Tags: [R] retail ctor/dtor/vtables/dispatch, [P] preview inline accessor, [U] retail use, [O] On Tour DWARF.

#include "eefpu.h"
#include "layout.h"
#include "units.h"
#include "vtable.h"
#include "ai/control/boardpresscontrol.h"
#include "ai/control/bumpcontrol.h"
#include "ai/control/cruisecontrol.h"
#include "ai/control/finishlinecontrol.h"
#include "ai/control/gatecontrol.h"
#include "ai/control/handplantcontrol.h"
#include "ai/control/naturalaircontrol.h"
#include "ai/control/prewindcontrol.h"
#include "ai/control/railslidecontrol.h"
#include "ai/control/resetcontrol.h"
#include "ai/control/spincontrol.h"
#include "ai/control/ubergrindcontrol.h"
#include "ai/control/voidcontrol.h"
#include "ai/control/wipeoutcontrol.h"
#include "ai/motion/airmotion.h"
#include "ai/motion/groundmotion.h"
#include "ai/motion/handplantmotion.h"
#include "ai/motion/railslidemotion.h"
#include "ai/motion/wipeoutmotion.h"
#include "ai/rider.h"
#include "bx/math3d.h"
// tPose: bx/math3d.h
#include "world/worldview.h" // tBoundBox
#include "render/playerlights.h" // cPlayerLights
#include "render/ps2graphicsman.h" // sDrawState (cBoardSparkFX)
#include "ui/uithing.h" // t3Vector, tARGB
#include "visualfx/boardwakefx.h" // cWakeParams (cBoardWakeFX)

struct cRiderSphereTree;
struct sXf;

struct cDynamicColourEmitter; // render/particle.h
struct tParticleData;         // render/particle.h
struct tParticleEmitter;      // render/particle.h
struct tBxVertex;             // render/2drender.h (cBoardTrailFX's strips)
struct cReplayFramePtr;

// On Tour struct tCheatState (4 chars). Retail reads m_misc with lbu only (it also holds the cheat input bits).
struct tCheatState {
    // m_state values (names ours).
    enum eCheatState { kCheat_Failed = -1, kCheat_Entering = 0, kCheat_On = 1 };
    // The code's length (name ours).
    enum { kCheatCodeSteps = 9 };
    char m_state;           // 0x0 eCheatState
    unsigned char m_index;  // 0x1 the step of the code
    char m_count;           // 0x2 boosts in this step
    unsigned char m_misc;   // 0x3 the inputs, and what is allowed (kCheatBit_...)
};

CHECK_OFFSET(tCheatState, m_state, 0x0);
CHECK_OFFSET(tCheatState, m_index, 0x1);
CHECK_OFFSET(tCheatState, m_count, 0x2);
CHECK_OFFSET(tCheatState, m_misc, 0x3);
CHECK_SIZE(tCheatState, 0x4);

// One board-wake ribbon vertex.
struct tBoardWakeVertex {
    float u;                             // 0x00
    float v;                             // 0x04
    float one;                           // 0x08 (name as tBxVertex::one)
    int w;                               // 0x0C
    int r;                               // 0x10
    int g;                               // 0x14
    int b;                               // 0x18
    int a;                               // 0x1C
    t4Vector p;                          // 0x20

    tBoardWakeVertex() {}
};

CHECK_OFFSET(tBoardWakeVertex, u, 0x00);
CHECK_OFFSET(tBoardWakeVertex, v, 0x04);
CHECK_OFFSET(tBoardWakeVertex, one, 0x08);
CHECK_OFFSET(tBoardWakeVertex, w, 0x0C);
CHECK_OFFSET(tBoardWakeVertex, r, 0x10);
CHECK_OFFSET(tBoardWakeVertex, g, 0x14);
CHECK_OFFSET(tBoardWakeVertex, b, 0x18);
CHECK_OFFSET(tBoardWakeVertex, a, 0x1C);
CHECK_OFFSET(tBoardWakeVertex, p, 0x20);
CHECK_SIZE(tBoardWakeVertex, 0x30);

// cBoardWakeFX (cRiderHandler + 0x3B0, 0xC0 bytes): FX part; ctor cBoardWakeFX_cBoardWakeFX (in charge: cRider at this
// + 0xC0); vtable cBoardWakeFX$6cRider cBoardWakeFX_cRider_vtbl.
struct tWakeLine {
    t4Vector mVel[5];                    // 0x00
    t4Vector mAngleCorrection;           // 0x50
    float mExtraInitalVelocityFactor;    // 0x60
    float mAge;                          // 0x64
    char unk_068[0x8];                   // 0x68 padding to the 16-aligned size

    tWakeLine() {}                       // [O]
};

CHECK_OFFSET(tWakeLine, mVel, 0x00);
CHECK_OFFSET(tWakeLine, mAngleCorrection, 0x50);
CHECK_OFFSET(tWakeLine, mExtraInitalVelocityFactor, 0x60);
CHECK_OFFSET(tWakeLine, mAge, 0x64);
CHECK_OFFSET(tWakeLine, unk_068, 0x68);
CHECK_SIZE(tWakeLine, 0x70);

class cBoardWakeFX : virtual public cRider {
public:
    int mNumWakeLines;                        // 0x04
    int mCurrentWakeLine;                     // 0x08
    enum { kMaxWakeNumLines = 32, kMaxWakeLineSegs = 5 };
    tWakeLine* mWakeLines;                    // 0x0C
    tBoardWakeVertex* mWakeVerts[5];          // 0x10
    float mPreCalculatedGravityMultiplier[5]; // 0x24
    float mWakeRandomnessSeed;                // 0x38
    int mWasSpraying;                         // 0x3C
    int mWakeLength;                          // 0x40
    char pad_44[0xC];                         // 0x44 (mLastWakePos is 16-aligned)
    t4Vector mLastWakePos;                    // 0x50
    cWakeParams mWakeParams;                  // 0x60
    tARGB mGroundColour;                      // 0xA0
    int mLeanPositive;                        // 0xB0
    int mWakeLineSegs;                        // 0xB4
    int mWakeMaxNumLines;                     // 0xB8
    float mWakeLife;                          // 0xBC

    // Methods bound to their retail symbols by asm labels.
    void reset();
    void readFromReplayFrame();
    void update();
    void render();
    void fillCurrentSeg(const t4Vector& pos, const t4Vector& forward, float width);
    void createSeg(const tSurfData* surface, const t4Vector& pos);
    bool IsWakeActive();
    t4Vector GetChunkySprayVelocity();

    // The retail label on the PS2 build only (a class with a virtual base: see cSndPlayOpts in sound/bankmonitor.h).
#if RETAIL_VTABLES
    cBoardWakeFX() __asm__("cBoardWakeFX_cBoardWakeFX");
#else
    cBoardWakeFX();
#endif /* RETAIL_VTABLES */
    ~cBoardWakeFX();
    static void writeToReplayFrame();
};

CHECK_OFFSET(cBoardWakeFX, mNumWakeLines, 0x04);
CHECK_OFFSET(cBoardWakeFX, mCurrentWakeLine, 0x08);
CHECK_OFFSET(cBoardWakeFX, mWakeLines, 0x0C);
CHECK_OFFSET(cBoardWakeFX, mWakeVerts, 0x10);
CHECK_OFFSET(cBoardWakeFX, mPreCalculatedGravityMultiplier, 0x24);
CHECK_OFFSET(cBoardWakeFX, mWakeRandomnessSeed, 0x38);
CHECK_OFFSET(cBoardWakeFX, mWasSpraying, 0x3C);
CHECK_OFFSET(cBoardWakeFX, mWakeLength, 0x40);
CHECK_OFFSET(cBoardWakeFX, pad_44, 0x44);
CHECK_OFFSET(cBoardWakeFX, mLastWakePos, 0x50);
CHECK_OFFSET(cBoardWakeFX, mWakeParams, 0x60);
CHECK_OFFSET(cBoardWakeFX, mGroundColour, 0xA0);
CHECK_OFFSET(cBoardWakeFX, mLeanPositive, 0xB0);
CHECK_OFFSET(cBoardWakeFX, mWakeLineSegs, 0xB4);
CHECK_OFFSET(cBoardWakeFX, mWakeMaxNumLines, 0xB8);
CHECK_OFFSET(cBoardWakeFX, mWakeLife, 0xBC);
CHECK_SIZE(cBoardWakeFX, 0xC0 + sizeof(cRider));
RETAIL_VTABLE_ALIAS("_vt$12cBoardWakeFX$6cRider", "cBoardWakeFX_cRider_vtbl")
RETAIL_VTABLE_ALIAS("_vt$12cBoardWakeFX$13cScriptObject", "cBoardWakeFX_cScriptObject_vtbl")
RETAIL_VTABLE_ALIAS("_vt$12cBoardWakeFX$15cScriptObjRider", "cRider_cScriptObjRider_vtbl")

// cBoardSparkFX (cRiderHandler + 0x470, 0xB0 bytes): FX part; ctor cBoardSparkFX_cBoardSparkFX (in charge: cRider at
// this + 0xB0); vtable cBoardSparkFX$6cRider cBoardSparkFX_cRider_vtbl.
class cBoardSparkFX : virtual public cRider {
public:
    char pad_04[0xC];                   // 0x04 (mFlashBasePosition is 16-aligned)
    t4Vector mFlashBasePosition;        // 0x10
    cDynamicColourEmitter* mEmitter;    // 0x20 the cAttachedEmitterFX's number for it
    tParticleData* mEmitterData;        // 0x24
    tParticleEmitter* mSparkEmitter;    // 0x28
    t4Vector mFlashPos[3];              // 0x30
    float mFlashSize[3];                // 0x60
    int mSetupEmitters;                 // 0x6C
    int mRenderSparks;                  // 0x70
    int mRenderSparkFlash;              // 0x74
    int mRenderChunks;                  // 0x78
    sDrawState mSparkDrawState;         // 0x7C
    sDrawState mSparkFlashDrawState;    // 0x90
    char pad_A4[0xC];                   // 0xA4 (the part is 16-byte aligned)

    // Methods bound to their retail symbols by asm labels.
    void update();
    void reset();
    void readFromReplayFrame();
    void render();

    // The retail label on the PS2 build only (a class with a virtual base: see cSndPlayOpts in sound/bankmonitor.h).
#if RETAIL_VTABLES
    cBoardSparkFX() __asm__("cBoardSparkFX_cBoardSparkFX");
#else
    cBoardSparkFX();
#endif /* RETAIL_VTABLES */
    ~cBoardSparkFX();
    static void writeToReplayFrame();
};

CHECK_OFFSET(cBoardSparkFX, pad_04, 0x04);
CHECK_OFFSET(cBoardSparkFX, mFlashBasePosition, 0x10);
CHECK_OFFSET(cBoardSparkFX, mEmitter, 0x20);
CHECK_OFFSET(cBoardSparkFX, mEmitterData, 0x24);
CHECK_OFFSET(cBoardSparkFX, mSparkEmitter, 0x28);
CHECK_OFFSET(cBoardSparkFX, mFlashPos, 0x30);
CHECK_OFFSET(cBoardSparkFX, mFlashSize, 0x60);
CHECK_OFFSET(cBoardSparkFX, mSetupEmitters, 0x6C);
CHECK_OFFSET(cBoardSparkFX, mRenderSparks, 0x70);
CHECK_OFFSET(cBoardSparkFX, mRenderSparkFlash, 0x74);
CHECK_OFFSET(cBoardSparkFX, mRenderChunks, 0x78);
CHECK_OFFSET(cBoardSparkFX, mSparkDrawState, 0x7C);
CHECK_OFFSET(cBoardSparkFX, mSparkFlashDrawState, 0x90);
CHECK_OFFSET(cBoardSparkFX, pad_A4, 0xA4);
CHECK_SIZE(cBoardSparkFX, 0xB0 + sizeof(cRider));
RETAIL_VTABLE_ALIAS("_vt$13cBoardSparkFX$6cRider", "cBoardSparkFX_cRider_vtbl")
RETAIL_VTABLE_ALIAS("_vt$13cBoardSparkFX$13cScriptObject", "cBoardSparkFX_cScriptObject_vtbl")
RETAIL_VTABLE_ALIAS("_vt$13cBoardSparkFX$15cScriptObjRider", "cRider_cScriptObjRider_vtbl")

// cBoardTrailFX (cRiderHandler + 0x520, 0xF0 bytes): FX part; ctor cBoardTrailFX_initialize (in charge: cRider at this
// + 0xF0); vtable cBoardTrailFX$6cRider cBoardTrailFX_cRider_vtbl. Members: On Tour class cBoardTrailFX (0x110) in the
// same order. Retail has the virtual-base pointer first (so the first four members sit 4 bytes later) and lacks On
// Tour's m_L2WOffset and the three index-buffer pointer pairs (0x24 bytes), so from CurSliceCap on every member sits
// 0x20 bytes before On Tour's.
class cBoardTrailFX : virtual public cRider {
public:
    float LeftRandWidth;            // 0x04
    float RightRandWidth;           // 0x08
    int BufId;                      // 0x0C
    enum {
        kInnerLeft = 0, kInnerRight = 1, kOuterLeft = 2, kBaseLeft = 3, kBaseRight = 4, kOuterRight = 5, kNumStrips = 6
    };
    enum { kTrailNumSeg = 54 };
    tBxVertex* BufVerts[6];         // 0x10
    int CurSliceCap;                // 0x28
    short SliceCaps[48];            // 0x2C
    int BufHead;                    // 0x8C
    int BufLen;                     // 0x90
    // State values.
    enum eBoardTrailState { eBTSInAir = 0, eBTSLand = 1, eBTSNormal = 2 };
    int State;                      // 0x94
    float CurAlpha;                 // 0x98
    float CurDepth;                 // 0x9C
    float CurHeight;                // 0xA0
    float LightSide;                // 0xA4
    char unk_0A8[0x8];              // 0xA8 padding to the 16-byte aligned LastCen
    t4Vector LastCen;               // 0xB0
    t4Vector LastVel;               // 0xC0
    t4Vector LastSide;              // 0xD0
    int DelaySampling;              // 0xE0
    char unk_0E4[0xC];              // 0xE4 tail padding to 0xF0

    // Methods bound to their retail symbols by asm labels.
    void update();
    void reset();
    void readFromReplayFrame();
    bool shouldSample(float dirDot);
    bool shouldPlow();
    void render();

    // The retail label on the PS2 build only (a class with a virtual base: see cSndPlayOpts in sound/bankmonitor.h).
#if RETAIL_VTABLES
    cBoardTrailFX() __asm__("cBoardTrailFX_initialize");
#else
    cBoardTrailFX();
#endif /* RETAIL_VTABLES */
    ~cBoardTrailFX();
    static void writeToReplayFrame();

    static float groundOffset __asm__("cBoardTrailFX_groundOffset");
    static float minStepLength __asm__("cBoardTrailFX_minStepLength");
};

// Draws the trails of all riders in one go (out of line, by its retail name).
extern "C" void renderBoardTrails(cBoardTrailFX** trails, int numTrails);

CHECK_OFFSET(cBoardTrailFX, LeftRandWidth, 0x04);
CHECK_OFFSET(cBoardTrailFX, RightRandWidth, 0x08);
CHECK_OFFSET(cBoardTrailFX, BufId, 0x0C);
CHECK_OFFSET(cBoardTrailFX, BufVerts, 0x10);
CHECK_OFFSET(cBoardTrailFX, CurSliceCap, 0x28);
CHECK_OFFSET(cBoardTrailFX, SliceCaps, 0x2C);
CHECK_OFFSET(cBoardTrailFX, BufHead, 0x8C);
CHECK_OFFSET(cBoardTrailFX, BufLen, 0x90);
CHECK_OFFSET(cBoardTrailFX, State, 0x94);
CHECK_OFFSET(cBoardTrailFX, CurAlpha, 0x98);
CHECK_OFFSET(cBoardTrailFX, CurDepth, 0x9C);
CHECK_OFFSET(cBoardTrailFX, CurHeight, 0xA0);
CHECK_OFFSET(cBoardTrailFX, LightSide, 0xA4);
CHECK_OFFSET(cBoardTrailFX, unk_0A8, 0xA8);
CHECK_OFFSET(cBoardTrailFX, LastCen, 0xB0);
CHECK_OFFSET(cBoardTrailFX, LastVel, 0xC0);
CHECK_OFFSET(cBoardTrailFX, LastSide, 0xD0);
CHECK_OFFSET(cBoardTrailFX, DelaySampling, 0xE0);
CHECK_OFFSET(cBoardTrailFX, unk_0E4, 0xE4);
CHECK_SIZE(cBoardTrailFX, 0xF0 + sizeof(cRider));
RETAIL_VTABLE_ALIAS("_vt$13cBoardTrailFX$6cRider", "cBoardTrailFX_cRider_vtbl")
RETAIL_VTABLE_ALIAS("_vt$13cBoardTrailFX$13cScriptObject", "cBoardTrailFX_cScriptObject_vtbl")
RETAIL_VTABLE_ALIAS("_vt$13cBoardTrailFX$15cScriptObjRider", "cRider_cScriptObjRider_vtbl")

// cSpeedBoostFX (cRiderHandler + 0x610, 0x3B0 bytes): FX part; ctor cSpeedBoostFX_cSpeedBoostFX (in charge: cRider at
// this + 0x3B0); vtable cSpeedBoostFX$6cRider cSpeedBoostFX_cRider_vtbl.
struct tSpeedBoostTrailSeg {
    float mLength;   // 0x00 [O]; [U] UpdateSpeedBoostTrail: the distance from the previous sample (summed into
                     //      mSpeedBoostTrailCurrentLength)
    t3Vector mLeft;  // 0x04 [O]; [U] UpdateSpeedBoostTrail: the first ground-projected corner
    t3Vector mRight; // 0x10 [O]; [U] the second corner
};

CHECK_OFFSET(tSpeedBoostTrailSeg, mLength, 0x00);
CHECK_OFFSET(tSpeedBoostTrailSeg, mLeft, 0x04);
CHECK_OFFSET(tSpeedBoostTrailSeg, mRight, 0x10);
CHECK_SIZE(tSpeedBoostTrailSeg, 0x1C);

// On Tour's tSpeedBoostStreamerSeg (0x20, same in retail): one streamer ribbon step.
struct tSpeedBoostStreamerSeg {
    t4Vector l; // 0x00 [O]; [U] cSpeedBoostFX::update, cSpeedBoostFX::render
    t4Vector r; // 0x10 [O]; [U] cSpeedBoostFX::update, cSpeedBoostFX::render

    tSpeedBoostStreamerSeg() {}     // [O]
};

CHECK_OFFSET(tSpeedBoostStreamerSeg, l, 0x00);
CHECK_OFFSET(tSpeedBoostStreamerSeg, r, 0x10);
CHECK_SIZE(tSpeedBoostStreamerSeg, 0x20);

class cSpeedBoostFX : virtual public cRider {
public:
    float mTrailLength;                      // 0x004
    float mAlpha;                            // 0x008
    float mWidth;                            // 0x00C
    float mVOffset;                          // 0x010
    // mSpeedBoostTrail's length (name ours).
    enum { kMaxTrailSegs = 30 };
    enum { kNumStreamerSegs = 20 }; // mStreamBuf's (name ours)
    int mSpeedBoostTrailNumSegs;             // 0x014
    float mSpeedBoostTrailCurrentLength;     // 0x018
    char pad_01C[0x4];                       // 0x01C (t4Vector alignment)
    t4Vector mSpeedBoostTrailLastPos;        // 0x020
    int mSpeedBoostTrailCurrentSeg;          // 0x030
    char pad_034[0xC];                       // 0x034 (t4Vector alignment)
    t4Vector mLastSide;                      // 0x040
    tSpeedBoostTrailSeg mSpeedBoostTrail[30]; // 0x050
    int mCurrentTexture;                     // 0x398
    int mStreamBufHead;                      // 0x39C
    int mStreamBufLen;                       // 0x3A0
    int mMaxStreamerSegments;                // 0x3A4
    int mWasInAir;                           // 0x3A8
    tSpeedBoostStreamerSeg* mStreamBuf;      // 0x3AC

    // Methods bound to their retail symbols by asm labels.
    void reset();
    void readFromReplayFrame();
    void update();
    void UpdateSpeedBoostTrail();
    void render();

    // The retail label on the PS2 build only (a class with a virtual base: see cSndPlayOpts in sound/bankmonitor.h).
#if RETAIL_VTABLES
    cSpeedBoostFX() __asm__("cSpeedBoostFX_cSpeedBoostFX");
#else
    cSpeedBoostFX();
#endif /* RETAIL_VTABLES */
    ~cSpeedBoostFX();
    static void writeToReplayFrame();
};

CHECK_OFFSET(cSpeedBoostFX, mTrailLength, 0x004);
CHECK_OFFSET(cSpeedBoostFX, mAlpha, 0x008);
CHECK_OFFSET(cSpeedBoostFX, mWidth, 0x00C);
CHECK_OFFSET(cSpeedBoostFX, mVOffset, 0x010);
CHECK_OFFSET(cSpeedBoostFX, mSpeedBoostTrailNumSegs, 0x014);
CHECK_OFFSET(cSpeedBoostFX, mSpeedBoostTrailCurrentLength, 0x018);
CHECK_OFFSET(cSpeedBoostFX, pad_01C, 0x01C);
CHECK_OFFSET(cSpeedBoostFX, mSpeedBoostTrailLastPos, 0x020);
CHECK_OFFSET(cSpeedBoostFX, mSpeedBoostTrailCurrentSeg, 0x030);
CHECK_OFFSET(cSpeedBoostFX, pad_034, 0x034);
CHECK_OFFSET(cSpeedBoostFX, mLastSide, 0x040);
CHECK_OFFSET(cSpeedBoostFX, mSpeedBoostTrail, 0x050);
CHECK_OFFSET(cSpeedBoostFX, mCurrentTexture, 0x398);
CHECK_OFFSET(cSpeedBoostFX, mStreamBufHead, 0x39C);
CHECK_OFFSET(cSpeedBoostFX, mStreamBufLen, 0x3A0);
CHECK_OFFSET(cSpeedBoostFX, mMaxStreamerSegments, 0x3A4);
CHECK_OFFSET(cSpeedBoostFX, mWasInAir, 0x3A8);
CHECK_OFFSET(cSpeedBoostFX, mStreamBuf, 0x3AC);
CHECK_SIZE(cSpeedBoostFX, 0x3B0 + sizeof(cRider));
RETAIL_VTABLE_ALIAS("_vt$13cSpeedBoostFX$6cRider", "cSpeedBoostFX_cRider_vtbl")
RETAIL_VTABLE_ALIAS("_vt$13cSpeedBoostFX$13cScriptObject", "cSpeedBoostFX_cScriptObject_vtbl")
RETAIL_VTABLE_ALIAS("_vt$13cSpeedBoostFX$15cScriptObjRider", "cRider_cScriptObjRider_vtbl")

// cTrickBoostFX (cRiderHandler + 0x9C0, 0x110 bytes): FX part; ctor cTrickBoostFX_cTrickBoostFX (in charge: cRider at
// this + 0x110); vtable cTrickBoostFX$6cRider cTrickBoostFX_cRider_vtbl.
class cTrickBoostFX : virtual public cRider {
public:
    char unk_004[0x8];              // 0x004 On Tour's mAttachedLeftSparkleID / mAttachedRightSparkleID would sit here;
                                    //       no retail access
    int mNumActiveBlurBuffers;      // 0x00C
    int mCurrentBlurBuffer;         // 0x010
    char pad_014[0xC];              // 0x014 (t4Vector alignment)
    enum { kNumBlurBuffers = 3 };   // (name ours)
    t4Vector mPositionBuffer[kNumBlurBuffers][4]; // 0x020
    t4Vector mConnectVertLeft;      // 0x0E0
    t4Vector mConnectVertRight;     // 0x0F0
    char unk_100[0x10];             // 0x100 On Tour's mVOffset (0xF0) by order; no retail access seen

    // Methods bound to their retail symbols by asm labels.
    void reset();
    void readFromReplayFrame();
    void update();
    void render();

    // The retail label on the PS2 build only (a class with a virtual base: see cSndPlayOpts in sound/bankmonitor.h).
#if RETAIL_VTABLES
    cTrickBoostFX() __asm__("cTrickBoostFX_cTrickBoostFX");
#else
    cTrickBoostFX();
#endif /* RETAIL_VTABLES */
    ~cTrickBoostFX();
    static void writeToReplayFrame();
};

CHECK_OFFSET(cTrickBoostFX, unk_004, 0x004);
CHECK_OFFSET(cTrickBoostFX, mNumActiveBlurBuffers, 0x00C);
CHECK_OFFSET(cTrickBoostFX, mCurrentBlurBuffer, 0x010);
CHECK_OFFSET(cTrickBoostFX, pad_014, 0x014);
CHECK_OFFSET(cTrickBoostFX, mPositionBuffer, 0x020);
CHECK_OFFSET(cTrickBoostFX, mConnectVertLeft, 0x0E0);
CHECK_OFFSET(cTrickBoostFX, mConnectVertRight, 0x0F0);
CHECK_OFFSET(cTrickBoostFX, unk_100, 0x100);
CHECK_SIZE(cTrickBoostFX, 0x110 + sizeof(cRider));
RETAIL_VTABLE_ALIAS("_vt$13cTrickBoostFX$6cRider", "cTrickBoostFX_cRider_vtbl")
RETAIL_VTABLE_ALIAS("_vt$13cTrickBoostFX$13cScriptObject", "cTrickBoostFX_cScriptObject_vtbl")
RETAIL_VTABLE_ALIAS("_vt$13cTrickBoostFX$15cScriptObjRider", "cRider_cScriptObjRider_vtbl")

// cAirStreamerFX (cRiderHandler + 0xAD0, 0x20 bytes): FX part; ctor cAirStreamerFX_cAirStreamerFX (in charge: cRider
// at this + 0x20); vtable cAirStreamerFX$6cRider cAirStreamerFX_cRider_vtbl.
// On Tour's tAirStreamerSeg (0x20, same in retail): one air-streamer ribbon step.
struct tAirStreamerSeg {
    t4Vector l; // 0x00 [O]; [U] cAirStreamerFX::update: board point + board axis * 90 (sRsSeg_EF6D0.p0)
    t4Vector r; // 0x10 [O]; [U] cAirStreamerFX::update: board point - board axis * 90 (p1)

    tAirStreamerSeg() {} // [O] tAirStreamerSeg::tAirStreamerSeg(); [R] cAirStreamerFX's ctor keeps the empty
                         //     construction loop of its new tAirStreamerSeg[25]
};

CHECK_OFFSET(tAirStreamerSeg, l, 0x00);
CHECK_OFFSET(tAirStreamerSeg, r, 0x10);
CHECK_SIZE(tAirStreamerSeg, 0x20);

class cAirStreamerFX : virtual public cRider {
public:
    enum { kNumStreamerSegs = 25 }; // the ring's size (name ours)
    tAirStreamerSeg* StreamBuf; // 0x04
    int StreamBufHead;         // 0x08
    int StreamBufLen;          // 0x0C
    float mVOffset;            // 0x10
    int mMaxStreamerSegments;  // 0x14
    char pad_18[0x8];          // 0x18 (the part is 16-byte aligned)

    // Methods bound to their retail symbols by asm labels.
    void reset();
    void readFromReplayFrame();
    void update();
    void render();

    // The retail label on the PS2 build only (a class with a virtual base: see cSndPlayOpts in sound/bankmonitor.h).
#if RETAIL_VTABLES
    cAirStreamerFX() __asm__("cAirStreamerFX_cAirStreamerFX");
#else
    cAirStreamerFX();
#endif /* RETAIL_VTABLES */
    ~cAirStreamerFX();
    static void writeToReplayFrame();

    static float glowTint __asm__("cAirStreamerFX_glowTint");
};

CHECK_OFFSET(cAirStreamerFX, StreamBuf, 0x04);
CHECK_OFFSET(cAirStreamerFX, StreamBufHead, 0x08);
CHECK_OFFSET(cAirStreamerFX, StreamBufLen, 0x0C);
CHECK_OFFSET(cAirStreamerFX, mVOffset, 0x10);
CHECK_OFFSET(cAirStreamerFX, mMaxStreamerSegments, 0x14);
CHECK_OFFSET(cAirStreamerFX, pad_18, 0x18);
CHECK_SIZE(cAirStreamerFX, 0x20 + sizeof(cRider));
RETAIL_VTABLE_ALIAS("_vt$14cAirStreamerFX$6cRider", "cAirStreamerFX_cRider_vtbl")
RETAIL_VTABLE_ALIAS("_vt$14cAirStreamerFX$13cScriptObject", "cAirStreamerFX_cScriptObject_vtbl")
RETAIL_VTABLE_ALIAS("_vt$14cAirStreamerFX$15cScriptObjRider", "cRider_cScriptObjRider_vtbl")

struct tAngerSign {
    float level;        // 0x00 0 hidden to 1 shown
    tARGB colour;       // 0x04
    float width;        // 0x14 1 is the sign's own size
    float height;       // 0x18
    int aggression;     // 0x1C how angry the rider is with this player (cBEAggressionInterface::getAggression)
    // The frame of each pulse (indices of the tables in cAngerFX); 0 when it is not running.
    int changePulse;    // 0x20
    int furyPulse;      // 0x24
    int risePulse;      // 0x28

    tAngerSign() {}
};

CHECK_SIZE(tAngerSign, 0x2C);

// cAngerFX (cRiderHandler + 0xAF0, 0x10 bytes): FX part; ctor cAngerFX_cAngerFX (in charge: cRider at this + 0x10);
// vtable cAngerFX$6cRider cAngerFX_cRider_vtbl.
class cAngerFX : virtual public cRider {
public:
    enum { kNumSigns = 2 }; // one for each player who may be looking
    tAngerSign* mSigns;     // 0x04
    char unk_008[0x8];      // 0x08 (the part is 16-byte aligned)

    // Methods bound to their retail symbols by asm labels.
    void update();
    void render();
    void clearViewState();
    void readFromReplayFrame();

    // The retail label on the PS2 build only (a class with a virtual base: see cSndPlayOpts in sound/bankmonitor.h).
#if RETAIL_VTABLES
    cAngerFX() __asm__("cAngerFX_cAngerFX");
#else
    cAngerFX();
#endif /* RETAIL_VTABLES */
    ~cAngerFX();
    static void writeToReplayFrame();

    static tARGB aggression2Colour __asm__("cAngerFX_aggression2Colour");
    static tARGB aggression3Colour __asm__("cAngerFX_aggression3Colour");
    static tARGB aggression4Colour __asm__("cAngerFX_aggression4Colour");
    static tARGB aggressionLowColour __asm__("cAngerFX_aggressionLowColour");

    // The sign's pulses, its size frame by frame (names ours): when the aggression changes, while it is at its highest,
    // and when it rises.
    enum { kChangeFrames = 41, kFuryFrames = 31, kRiseFrames = 24 };
    static const float kChangeWidth[] __asm__("cAngerFX_kChangeWidth");
    static const float kChangeHeight[] __asm__("cAngerFX_kChangeHeight");
    static const float kFuryWidth[] __asm__("cAngerFX_kFuryWidth");
    static const float kFuryHeight[] __asm__("cAngerFX_kFuryHeight");
    static const float kRiseWidth[] __asm__("cAngerFX_kRiseWidth");
    static const float kRiseHeight[] __asm__("cAngerFX_kRiseHeight");
};

CHECK_OFFSET(cAngerFX, mSigns, 0x04);
CHECK_OFFSET(cAngerFX, unk_008, 0x08);
CHECK_SIZE(cAngerFX, 0x10 + sizeof(cRider));
RETAIL_VTABLE_ALIAS("_vt$8cAngerFX$6cRider", "cAngerFX_cRider_vtbl")
RETAIL_VTABLE_ALIAS("_vt$8cAngerFX$13cScriptObject", "cAngerFX_cScriptObject_vtbl")
RETAIL_VTABLE_ALIAS("_vt$8cAngerFX$15cScriptObjRider", "cRider_cScriptObjRider_vtbl")

// cPlayerIndicatorFX (cRiderHandler + 0xB00, 0x40 bytes): FX part; ctor cPlayerIndicatorFX_cPlayerIndicatorFX (in charge: cRider at this +
// 0x40); vtable cPlayerIndicatorFX$6cRider cPlayerIndicatorFX_cRider_vtbl.
// Members from On Tour's DWARF (class cPlayerIndicatorFX : virtual cRider: PulseAng, MinColor, MaxColor, CurColor);
// retail's tARGB is only 4-aligned, so the colours sit at 0x08 / 0x18 / 0x28.
class cPlayerIndicatorFX : virtual public cRider {
public:
    float PulseAng;     // 0x04
    tARGB MinColor;     // 0x08
    tARGB MaxColor;     // 0x18
    tARGB CurColor;     // 0x28
    char unk_038[0x8];  // 0x38 no retail access seen (the cRider virtual base starts at 0x40)

    // Methods bound to their retail symbols by asm labels.
    void reset();
    void readFromReplayFrame();
    void update();
    void render();

    // The retail label on the PS2 build only (a class with a virtual base: see cSndPlayOpts in sound/bankmonitor.h).
#if RETAIL_VTABLES
    cPlayerIndicatorFX() __asm__("cPlayerIndicatorFX_cPlayerIndicatorFX");
#else
    cPlayerIndicatorFX();
#endif /* RETAIL_VTABLES */
    ~cPlayerIndicatorFX();
    static void writeToReplayFrame();
};

extern float kBeamPulseRate;     // the pulse of cPlayerIndicatorFX, radians a second

CHECK_OFFSET(cPlayerIndicatorFX, PulseAng, 0x04);
CHECK_OFFSET(cPlayerIndicatorFX, MinColor, 0x08);
CHECK_OFFSET(cPlayerIndicatorFX, MaxColor, 0x18);
CHECK_OFFSET(cPlayerIndicatorFX, CurColor, 0x28);
CHECK_OFFSET(cPlayerIndicatorFX, unk_038, 0x38);
CHECK_SIZE(cPlayerIndicatorFX, 0x40 + sizeof(cRider));
RETAIL_VTABLE_ALIAS("_vt$18cPlayerIndicatorFX$6cRider", "cPlayerIndicatorFX_cRider_vtbl")
RETAIL_VTABLE_ALIAS("_vt$18cPlayerIndicatorFX$13cScriptObject", "cPlayerIndicatorFX_cScriptObject_vtbl")
RETAIL_VTABLE_ALIAS("_vt$18cPlayerIndicatorFX$15cScriptObjRider", "cRider_cScriptObjRider_vtbl")

// cDynamicSprayFX (cRiderHandler + 0xB40, 0x130 bytes): FX part; ctor cDynamicSprayFX_cDynamicSprayFX (in charge: cRider at this +
// 0x130); vtable cDynamicSprayFX$6cRider cDynamicSprayFX_cRider_vtbl.
// Members: partly laid out (names ours); the gaps are still covered by the unit's local views (src/visualfx/
// boardwakefx.cpp: sSprayFxE4A8, ...).
struct tSprayData;      // an emitter's settings (visualfx/dynamicsprayfx.cpp)

class cDynamicSprayFX : virtual public cRider {
public:
    float mShedAmount;                  // 0x004 the snow on the rider's body
    float unk_008;                      // 0x008
    int unk_00C;                        // 0x00C
    float mPowderLevel;                 // 0x010 the snow on the board
    float mBreathAccum;               // 0x014 a puff each time it reaches 1
    int mBreathOut;                 // 0x018 breathing out
    float mExhaustion;                // 0x01C 1 after a wipeout, going down
    float mBreathTimer;               // 0x020 since the last breath began
    float mBreathPeriod;              // 0x024 how long it is
    // The emitters (names ours).
    enum eEmitter {
        kEmitter_Board = 0, kEmitter_LargeChunks = 1, kEmitter_SmallChunks = 2, kEmitter_Carve = 3, kEmitter_Breath = 4,
        kEmitter_BigBurst = 5, kEmitter_SmallBurst = 6, kEmitter_Cloud = 7, kEmitter_PowderTrail = 8,
        kEmitter_BodyShed = 9, kNumEmitters = 10
    };
    enum { kNumBones = 30 };
    cDynamicColourEmitter* mEmitters;   // 0x028
    tSprayData* mSprayData;             // 0x02C the emitters' settings
    t4Vector mBoardUp;                  // 0x030
    t4Vector mBoardSide;                // 0x040
    t4Vector mBoardForward;             // 0x050
    int mbReinitEmitters;               // 0x060 the settings have changed
    char unk_064[0x10];                 // 0x064
    float mLastSpeed;                   // 0x074
    int mShedBone;                      // 0x078 the next that sheds
    int* mBoneIndicies;                 // 0x07C
    int mBoneIndiciesValid;             // 0x080 0: mBoneIndicies is out of date
    char unk_084[0xC];                  // 0x084
    t4Vector mColour;                   // 0x090
    t4Vector mBoardPos;                 // 0x0A0
    int mbSprayOn;                      // 0x0B0 the board is in the snow
    float mEdgeLean;                    // 0x0B4 how far the board is on an edge, and which
    float mSpeed;                       // 0x0B8
    float mAbsSpeed;                    // 0x0BC
    t4Vector mVelocityDir;              // 0x0C0
    tSurfData* mpSurfData;              // 0x0D0
    int mMotionState;                   // 0x0D4
    char unk_0D8[0x8];                  // 0x0D8
    float mBurstStrength;               // 0x0E0 the impact's, dying down
    char unk_0E4[0xC];                  // 0x0E4
    t4Vector mBurstPos;                 // 0x0F0
    t4Vector mBurstDir;                 // 0x100
    int mBurstSurface;                  // 0x110
    int mbBurstIsSlowdown;              // 0x114 it was the board braking
    char unk_118[0x8];                  // 0x118
    float mBurstAlpha;                  // 0x120
    int mIsPlayer;                      // 0x124 someone watches this rider
    int mLOD;                           // 0x128
    float mLeanSide;                    // 0x12C which end of the board is pressed: 1 or -1, 0 for neither

    // Methods bound to their retail symbols by asm labels.
    void update();
    void render();
    void scatterEmitPosition(t4Vector* out);
    void reset();
    void lookUpBones();
    void selectEmittersForLOD();
    void tuneBurstEmitters();
    void reinitEmitters();
    void initBreath();
    void updateBoardSpray();
    void updateChunkSpray();        // (name ours)
    void updateCarveSpray();
    void updateBreath();
    void updateBodyShed();
    void updatePowderTrail();
    void updateCloud();
    void updateBurst();
    t4Vector& getRiderVelocity();
    void setColours(int emitter, float startAlpha, float endAlpha, float shade);
    void setThrow(int emitter, float velocityScale, float normalScale, float normalSpeedScale, float sideSpeedScale);
    void recordBurst(t4Vector* pos, t4Vector* dir, int surfaceType, int isSlowdown, float speed);

    // The retail label on the PS2 build only (a class with a virtual base: see cSndPlayOpts in sound/bankmonitor.h).
#if RETAIL_VTABLES
    cDynamicSprayFX() __asm__("cDynamicSprayFX_cDynamicSprayFX");
#else
    cDynamicSprayFX();
#endif /* RETAIL_VTABLES */
    ~cDynamicSprayFX();
    static void writeToReplayFrame();
    static void readFromReplayFrame();
};

CHECK_OFFSET(cDynamicSprayFX, mShedAmount, 0x004);
CHECK_OFFSET(cDynamicSprayFX, unk_008, 0x008);
CHECK_OFFSET(cDynamicSprayFX, unk_00C, 0x00C);
CHECK_OFFSET(cDynamicSprayFX, mPowderLevel, 0x010);
CHECK_OFFSET(cDynamicSprayFX, mBreathAccum, 0x014);
CHECK_OFFSET(cDynamicSprayFX, mBreathOut, 0x018);
CHECK_OFFSET(cDynamicSprayFX, mExhaustion, 0x01C);
CHECK_OFFSET(cDynamicSprayFX, mBreathTimer, 0x020);
CHECK_OFFSET(cDynamicSprayFX, mBreathPeriod, 0x024);
CHECK_OFFSET(cDynamicSprayFX, mEmitters, 0x028);
CHECK_OFFSET(cDynamicSprayFX, mSprayData, 0x02C);
CHECK_OFFSET(cDynamicSprayFX, mBoardUp, 0x030);
CHECK_OFFSET(cDynamicSprayFX, mBoardSide, 0x040);
CHECK_OFFSET(cDynamicSprayFX, mBoardForward, 0x050);
CHECK_OFFSET(cDynamicSprayFX, mbReinitEmitters, 0x060);
CHECK_OFFSET(cDynamicSprayFX, mLastSpeed, 0x074);
CHECK_OFFSET(cDynamicSprayFX, mShedBone, 0x078);
CHECK_OFFSET(cDynamicSprayFX, mBoneIndicies, 0x07C);
CHECK_OFFSET(cDynamicSprayFX, mBoneIndiciesValid, 0x080);
CHECK_OFFSET(cDynamicSprayFX, mColour, 0x090);
CHECK_OFFSET(cDynamicSprayFX, mBoardPos, 0x0A0);
CHECK_OFFSET(cDynamicSprayFX, mbSprayOn, 0x0B0);
CHECK_OFFSET(cDynamicSprayFX, mEdgeLean, 0x0B4);
CHECK_OFFSET(cDynamicSprayFX, mSpeed, 0x0B8);
CHECK_OFFSET(cDynamicSprayFX, mAbsSpeed, 0x0BC);
CHECK_OFFSET(cDynamicSprayFX, mVelocityDir, 0x0C0);
CHECK_OFFSET(cDynamicSprayFX, mpSurfData, 0x0D0);
CHECK_OFFSET(cDynamicSprayFX, mMotionState, 0x0D4);
CHECK_OFFSET(cDynamicSprayFX, mBurstStrength, 0x0E0);
CHECK_OFFSET(cDynamicSprayFX, mBurstPos, 0x0F0);
CHECK_OFFSET(cDynamicSprayFX, mBurstDir, 0x100);
CHECK_OFFSET(cDynamicSprayFX, mBurstSurface, 0x110);
CHECK_OFFSET(cDynamicSprayFX, mbBurstIsSlowdown, 0x114);
CHECK_OFFSET(cDynamicSprayFX, mBurstAlpha, 0x120);
CHECK_OFFSET(cDynamicSprayFX, mIsPlayer, 0x124);
CHECK_OFFSET(cDynamicSprayFX, mLOD, 0x128);
CHECK_OFFSET(cDynamicSprayFX, mLeanSide, 0x12C);
CHECK_SIZE(cDynamicSprayFX, 0x130 + sizeof(cRider));
RETAIL_VTABLE_ALIAS("_vt$15cDynamicSprayFX$6cRider", "cDynamicSprayFX_cRider_vtbl")
RETAIL_VTABLE_ALIAS("_vt$15cDynamicSprayFX$13cScriptObject", "cDynamicSprayFX_cScriptObject_vtbl")
RETAIL_VTABLE_ALIAS("_vt$15cDynamicSprayFX$15cScriptObjRider", "cRider_cScriptObjRider_vtbl")

// cPunchFX (cRiderHandler + 0xC70, 0xB0 bytes): FX part; ctor cPunchFX_cPunchFX (in charge: cRider at this + 0xB0); vtable
// _vt$8cPunchFX$6cRider cPunchFX_cRider_vtbl.
class cPunchFX : virtual public cRider {
public:
    char pad_04[0xC];   // 0x04 (mSpritePos is 16-aligned)
    t4Vector mSpritePos[4]; // 0x10
    tARGB mSpriteColour[4]; // 0x50
    float mSpriteSize[4];   // 0x90
    int mActive;        // 0xA0
    char unk_0A4[0xC];  // 0xA4

    // Methods bound to their retail symbols by asm labels.
    void reset();
    void readFromReplayFrame();
    void update();
    void render();

    // The retail label on the PS2 build only (a class with a virtual base: see cSndPlayOpts in sound/bankmonitor.h).
#if RETAIL_VTABLES
    cPunchFX() __asm__("cPunchFX_cPunchFX");
#else
    cPunchFX();
#endif /* RETAIL_VTABLES */
    ~cPunchFX();
    static void writeToReplayFrame();
};

CHECK_OFFSET(cPunchFX, mSpritePos, 0x10);
CHECK_OFFSET(cPunchFX, mSpriteColour, 0x50);
CHECK_OFFSET(cPunchFX, mSpriteSize, 0x90);
CHECK_OFFSET(cPunchFX, mActive, 0xA0);
CHECK_SIZE(cPunchFX, 0xB0 + sizeof(cRider));
RETAIL_VTABLE_ALIAS("_vt$8cPunchFX$6cRider", "cPunchFX_cRider_vtbl")
RETAIL_VTABLE_ALIAS("_vt$8cPunchFX$13cScriptObject", "cPunchFX_cScriptObject_vtbl")
RETAIL_VTABLE_ALIAS("_vt$8cPunchFX$15cScriptObjRider", "cRider_cScriptObjRider_vtbl")

class cCheatFX : virtual public cRider {
public:
    tCheatState m_cheatState; // 0x04
    char pad_08[0x8];         // 0x08 On Tour's m_input (0x8) is not in retail: setCheatInput/getInput use
                              //      m_cheatState.m_misc

    // Methods bound to their retail symbols by asm labels.
    void resetStates();
    void update();
    void updateState();
    // setCheatInput's inputs and the m_misc bits they set (names ours).
    enum eCheatInput { kCheatInput_Boost = 0, kCheatInput_Jump = 1, kCheatInput_Handplant = 2 };
    // m_misc's bits (names ours): the inputs seen since the last update, one was down in it, natural air is allowed.
    enum {
        kCheatBit_Held = 1, kCheatBit_NaturalAir = 2, kCheatBit_Boost = 0x10, kCheatBit_Jump = 0x20,
        kCheatBit_Handplant = 0x40, kCheatBit_Inputs = 0x70
    };
    void setCheatInput(int flag);
    void clearInput();
    int getInput();
    void reset();
    void render();
    void writeToReplayFrame(cReplayFramePtr* stream);
    void readFromReplayFrame(cReplayFramePtr* stream);

    // The retail label on the PS2 build only (a class with a virtual base: see cSndPlayOpts in sound/bankmonitor.h).
#if RETAIL_VTABLES
    cCheatFX() __asm__("__8cCheatFXi");
#else
    cCheatFX();
#endif /* RETAIL_VTABLES */
    ~cCheatFX();

    static int m_resetStates __asm__("cCheatFX_m_resetStates");
    static signed char m_cheatStateEnterCounts[] __asm__("cCheatFX_m_cheatStateEnterCounts");
};

CHECK_OFFSET(cCheatFX, m_cheatState, 0x04);
CHECK_OFFSET(cCheatFX, pad_08, 0x08);
CHECK_SIZE(cCheatFX, 0x10 + sizeof(cRider));
RETAIL_VTABLE_ALIAS("_vt$8cCheatFX$6cRider", "cCheatFX_cRider_vtbl")
RETAIL_VTABLE_ALIAS("_vt$8cCheatFX$13cScriptObject", "cCheatFX_cScriptObject_vtbl")
RETAIL_VTABLE_ALIAS("_vt$8cCheatFX$15cScriptObjRider", "cRider_cScriptObjRider_vtbl")

struct cBxReplayFrame;

union tControlCmd;

class cRiderHandler : public cGroundMotion, public cAirMotion, public cWipeoutMotion, public cStaticMotion,
                      public cRailslideMotion, public cHandplantMotion, public cCruiseControl,
                      public cBoardPressControl, public cPrewindControl, public cBumpControl, public cNaturalAirControl,
                      public cSpinControl, public cGateControl, public cRailslideControl, public cWipeoutControl,
                      public cResetControl, public cFinishLineControl, public cHandplantControl,
                      public cUberGrindControl, public cVoidControl, public cBoardWakeFX, public cBoardSparkFX,
                      public cBoardTrailFX, public cSpeedBoostFX, public cTrickBoostFX, public cAirStreamerFX,
                      public cAngerFX, public cPlayerIndicatorFX, public cDynamicSprayFX, public cPunchFX,
                      public cCheatFX, public cPlayerLights {
public:
    // 0x000-0xD30: the 31 parts above, in this order (GroundMotion 0x000, AirMotion 0x020, WipeoutMotion 0x030,
    // StaticMotion 0x0A0, RailslideMotion 0x0B0, HandplantMotion 0x110, CruiseControl 0x1C0, BoardPressControl 0x1D0,
    // PrewindControl 0x1F0, BumpControl 0x200, NaturalAirControl 0x210, SpinControl 0x230, GateControl 0x290,
    // RailslideControl 0x2B0, WipeoutControl 0x2C0, ResetControl 0x350, FinishLineControl 0x360, HandplantControl
    // 0x370, UberGrindControl 0x390, VoidControl 0x3A0, BoardWakeFX 0x3B0, BoardSparkFX 0x470, BoardTrailFX 0x520,
    // SpeedBoostFX 0x610, TrickBoostFX 0x9C0, AirStreamerFX 0xAD0, AngerFX 0xAF0, PlayerIndicatorFX 0xB00,
    // DynamicSprayFX 0xB40, PunchFX 0xC70, CheatFX 0xD20).
    // 0xD30-0xDE0: the cPlayerLights base (render/playerlights.h). A base, not a member: [R] the constructor runs
    //       its two array loops before the vtable set-up (members come after it), and cRider::updateSplit11
    //       null-tests the handler pointer it converts; [U] cRiderHandler::updateRiderFX clears it,
    //       cTrickBoostFX::update calls AddDirectional / BoardIsAdditive on it.
    eMotionState MotionState;               // 0xDE0 [P] _getMotionState (preview 0xDA0);
                                            //       ctor = MS_Num; [O] eMotionState
    // [P] _getControlState (preview 0xDA4); [R] cRiderHandler::_getControlState;
    eControlState ControlState;                       // 0xDE4
                                            //       ctor = CS_Num; [O] eControlState
    // 0xDE8: the vptr (no part has one, so g++ 2.95 puts it after the members): _vt$13cRiderHandler
    //       (cRiderHandler_vtbl); cPlayer and cComputer store their own here (cPlayer_vtbl, cComputer_vtbl).

    // [R] cRiderHandler_cRiderHandler (ai/riderhandler.cpp); cPlayer and cComputer run it not in charge. The destructor
    // is inline (written out: under `#pragma interface` g++ would call the implicit one out of line): cPlayer's and
    // cComputer's destructors expand it; retail's out-of-line copy cRiderHandler::~cRiderHandler is a view in
    // ai/all_in_one_ai_begin.cpp.
    // The retail label on the PS2 build only (a class with a virtual base: see cSndPlayOpts in sound/bankmonitor.h).
#if RETAIL_VTABLES
    cRiderHandler() __asm__("cRiderHandler_cRiderHandler");
#else
    cRiderHandler();
#endif /* RETAIL_VTABLES */
#if RETAIL_VTABLES
    ~cRiderHandler() {}
#else
    ~cRiderHandler(); // ai/control/handplantcontrol.cpp (the site of retail's out-of-line copy)
#endif /* RETAIL_VTABLES */
    // The virtuals of _vt$13cRiderHandler, in slot order ([O] cRiderHandler's virtual order): slot 1 is pure
    // (cPlayer::getControlCmd, cComputer::getControlCmd), slots 2 and 3 call every part's own writeToReplayFrame /
    // readFromReplayFrame (and reset the FX).
    virtual void getControlCmd(tControlCmd& cmd) = 0;
    virtual void writeToReplayFrame(cReplayFramePtr* data);
    virtual void readFromReplayFrame(cReplayFramePtr* data);

    // Methods bound to their retail symbols by asm labels.
    void loseMotionState(eMotionState next) __asm__("cRiderHandler_loseMotionState");
    void gainMotionState(eMotionState prev) __asm__("cRiderHandler_gainMotionState");
    void stepMotion();
    void resolveMotion();
    void loseControlState(eControlState next) __asm__("cRiderHandler_loseControlState");
    void gainControlState(eControlState prev) __asm__("cRiderHandler_gainControlState");
    void resetRiderFX();
    void renderRiderFX();
    void updateControl(const tControlCmd& cmd);
    void updateRiderFX();
    void recordSprayBurst(const void* pos, const void* dir, int surfaceType, float x);
    // The state switches and accessors (the preview's _setMotionState / _getMotionState ... names).
    void _setMotionState(eMotionState mstate) __asm__("cRiderHandler__setMotionState");
    void _setControlState(eControlState cstate) __asm__("cRiderHandler__setControlState");
    const char* _getMotionStateName();
    const char* _getControlStateName() const;
    int _getMotionState() const;
    int _getControlState() const;

    static const char* motionStateNames[] __asm__("cRiderHandler_motionStateNames");
};

CHECK_OFFSET(cRiderHandler, MotionState, 0xDE0);
CHECK_OFFSET(cRiderHandler, ControlState, 0xDE4);
CHECK_SIZE(cRiderHandler, 0xDF0 + sizeof(cRider));
RETAIL_VTABLE_ALIAS("_vt$13cRiderHandler", "cRiderHandler_vtbl")
RETAIL_VTABLE_ALIAS("_vt$13cRiderHandler$6cRider", "cRiderHandler_cRider_vtbl")
RETAIL_VTABLE_ALIAS("_vt$13cRiderHandler$13cScriptObject", "cRiderHandler_cScriptObject_vtbl")
RETAIL_VTABLE_ALIAS("_vt$13cRiderHandler$15cScriptObjRider", "cRider_cScriptObjRider_vtbl")

extern const char* ControlStateNames[];

#endif /* AI_RIDERHANDLER_H */
