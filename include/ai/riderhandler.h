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
// (cRiderHandler_loseMotionState / cRiderHandler_gainMotionState / cRiderHandler_stepMotion / cRiderHandler_resolveMotion call part N at this + offset for
// MotionState N; cRiderHandler_loseControlState / cRiderHandler_gainControlState / cRiderHandler_updateControl likewise for ControlState) and [R] the state name
// tables cRiderHandler_motionStateNames ("Ground" .. "Handplant") and ControlStateNames ("Cruise" .. "Void"). The class names are EA's: the
// preview's _vt$<n><Class>$6cRider vtables and On Tour's base list `class cRiderHandler : cRider, cAirMotion,
// cWipeoutMotion, ... cCheatFX` (same order). NOTE builds/x/v2/vtables_v2.tsv mislabels several retail part vtables
// (e.g. cResetControl_cRider_vtbl is cResetControl's, not cHandplantMotion's); src/ai/computer.cpp's equates are right.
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

#include "layout.h"
#include "vtable.h"
#include "ai/rider.h"
#include "bx/math3d.h"
// tPose: bx/math3d.h
#include "world/worldview.h" // tBoundBox
#include "world/worldcache.h" // tResourceID (cRailslideMotion)
#include "render/playerlights.h" // cPlayerLights
#include "render/ps2graphicsman.h" // sDrawState (cBoardSparkFX)
#include "ui/uithing.h" // t3Vector, tARGB
#include "visualfx/boardwakefx.h" // cWakeParams (cBoardWakeFX)

struct cRiderSphereTree;
struct sXf;

struct cDynamicColourEmitter; // render/particle.h
struct tParticleData;         // render/particle.h (On Tour 0xD8; retail copies 0xD8)
struct tParticleEmitter;      // render/particle.h
struct tBxVertex;             // render/2drender.h (cBoardTrailFX's strips)
struct cReplayFramePtr;

// On Tour struct tCheatState (4 chars). Retail reads m_misc with lbu only (it also holds the cheat input bits).
struct tCheatState {
    // m_state values (names ours). [U] cCheatFX_updateState: the reset state 0 counts the code's inputs, a wrong count
    // drops to -1 (a handplant input starts over), kCheatCodeSteps right counts reach 1; cCheatFX_update turns on
    // eUS_UltraUber with full boost while it is 1.
    enum eCheatState { kCheat_Failed = -1, kCheat_Entering = 0, kCheat_On = 1 };
    // The code's length (name ours). [O] On Tour's cCheatFX::m_cheatStateEnterCounts[9]; [U] updateState turns the
    // cheat on when m_index reaches it.
    enum { kCheatCodeSteps = 9 };
    char m_state;           // 0x0 [O] eCheatState; [U] lb/sb (cCheatFX_update, cCheatFX_updateState)
    unsigned char m_index;  // 0x1 [O] char; [U] lbu/sb, compared unsigned with kCheatCodeSteps (cCheatFX_updateState)
    char m_count;           // 0x2 [O]; [U] lb/lbu/sb
    unsigned char m_misc;   // 0x3 [O] char; [U] lbu/sb only (cCheatFX_setCheatInput, cCheatFX_clearInput,
                            //      cCheatFX_getInput, cCheatFX_update's srl)
};

CHECK_OFFSET(tCheatState, m_state, 0x0);
CHECK_OFFSET(tCheatState, m_index, 0x1);
CHECK_OFFSET(tCheatState, m_count, 0x2);
CHECK_OFFSET(tCheatState, m_misc, 0x3);
CHECK_SIZE(tCheatState, 0x4);

// eMotionState / eControlState ([O] enum names; [R] cRiderHandler_motionStateNames / ControlStateNames name tables; the ctor stores 6 / 14).
enum eMotionState {
    MS_Ground = 0, MS_Air = 1, MS_Wipeout = 2, MS_Static = 3, MS_Railslide = 4, MS_Handplant = 5, MS_Num = 6
};
enum eControlState {
    CS_Cruise = 0, CS_BoardPress = 1, CS_Prewind = 2, CS_Bump = 3, CS_NaturalAir = 4, CS_Spin = 5, CS_Gate = 6,
    CS_Railslide = 7, CS_Wipeout = 8, CS_Reset = 9, CS_FinishLine = 10, CS_Handplant = 11, CS_UberGrind = 12,
    CS_Void = 13, CS_Num = 14
};

// cGroundMotion (cRiderHandler + 0x000, 0x20 bytes): motion state 0 (MS_Ground). Base cGroundMotionState (0x00-0x18,
// [O] size 0x18).
struct tSurfData;

struct cBxReplayFrame;

struct cGroundMotionState {
    float ChatterTime;     // 0x00 [O] cGroundMotionState; [U] float (gainFocus, step cGroundMotion_step)
    float PowderDepth1G;   // 0x04 [O]; [U] float (gainFocus, cGroundMotion_getSnowForce, step)
    float PowderDepth3G;   // 0x08 [O]; [U] float (cGroundMotion_getSnowForce, cGroundMotion_getSlipForce, step)
    int ForceNaturalAir;   // 0x0C [O] bool (a word in retail); [U] lw/sw (gainFocus, step, resolve)
    int AITickOnGainFocus; // 0x10 [O]; [R] ctor cGroundMotion_cGroundMotion = 0; [U] gainFocus stores it
    int AITickOnLoseFocus; // 0x14 [O]; [R] ctor = 0; [U] loseFocus (cGroundMotion_loseFocus) stores it, gainFocus reads it
};

class cGroundMotion : public cGroundMotionState, virtual public cRider {
public:
    // 0x18: the virtual-base pointer to the shared cRider (g++ 2.95's _vb$6cRider);
    //      [R] ctor cGroundMotion_cGroundMotion (in charge: this + 0x20)
    char pad_1C[0x4];      // 0x1C the part is 16-byte aligned

    // Methods bound to their retail symbols by asm labels.
    void step() __asm__("cGroundMotion_step");
    void gainFocus() __asm__("cGroundMotion_gainFocus");
    float getSnowForce(float* snow, float height, float normalVel) __asm__("cGroundMotion_getSnowForce");
    float getBoostForce(const tSurfData* snow) __asm__("cGroundMotion_getBoostForce");
    float getSlipForce(tSurfData* cfg, float forwardVel) __asm__("cGroundMotion_getSlipForce");
    float getDigForce(float* snow, float dv, float sv, float lean) __asm__("cGroundMotion_getDigForce");
    bool setupGroundVectors(tIntersectInfo* out, float& dist) __asm__("cGroundMotion_setupGroundVectors");
    void resolve() __asm__("cGroundMotion_resolve");
    void loseFocus() __asm__("cGroundMotion_loseFocus");
    void checkWallCollisions() __asm__("cGroundMotion_checkWallCollisions");
    void writeToReplayFrame(cReplayFramePtr* obj) __asm__("cGroundMotion_writeToReplayFrame");
    void readFromReplayFrame(cReplayFramePtr* obj) __asm__("cGroundMotion_readFromReplayFrame");

    // The retail label on the PS2 build only (a class with a virtual base: see cSndPlayOpts in sound/bankmonitor.h).
#if RETAIL_VTABLES
    cGroundMotion() __asm__("cGroundMotion_cGroundMotion");
#else
    cGroundMotion();
#endif /* RETAIL_VTABLES */
    // ~cGroundMotion() is implicit (inline) on the PS2 build: cRiderHandler's destructor expands it; retail's
    // out-of-line copy cGroundMotion__cGroundMotion is a view in ai/control/handplantcontrol.cpp, where the host
    // defines it (the class's key function there).
#if !RETAIL_VTABLES
    ~cGroundMotion();
#endif /* !RETAIL_VTABLES */
};

CHECK_OFFSET(cGroundMotionState, ChatterTime, 0x00);
CHECK_OFFSET(cGroundMotionState, PowderDepth1G, 0x04);
CHECK_OFFSET(cGroundMotionState, PowderDepth3G, 0x08);
CHECK_OFFSET(cGroundMotionState, ForceNaturalAir, 0x0C);
CHECK_OFFSET(cGroundMotionState, AITickOnGainFocus, 0x10);
CHECK_OFFSET(cGroundMotionState, AITickOnLoseFocus, 0x14);
CHECK_OFFSET(cGroundMotion, pad_1C, 0x1C);
CHECK_SIZE(cGroundMotionState, 0x18);
CHECK_SIZE(cGroundMotion, 0x20 + sizeof(cRider));
RETAIL_VTABLE_ALIAS("_vt$13cGroundMotion$6cRider", "cGroundMotion_cRider_vtbl")
RETAIL_VTABLE_ALIAS("_vt$13cGroundMotion$13cScriptObject", "cGroundMotion_cScriptObject_vtbl")
RETAIL_VTABLE_ALIAS("_vt$13cGroundMotion$15cScriptObjRider", "cRider_cScriptObjRider_vtbl")

// cAirMotion (cRiderHandler + 0x020, 0x10 bytes): motion state 1 (MS_Air). Base cAirMotionState (0x00-0x04).
struct cBxReplayFrame;

struct cAirMotionState {
    int IsLandVelAlign; // 0x00 [O] cAirMotionState (bool; a word in retail); [U] gainFocus sw, step lw
};

class cAirMotion : public cAirMotionState, virtual public cRider {
public:
    // 0x04: the virtual-base pointer to the shared cRider (g++ 2.95's _vb$6cRider);
    //      [R] vtable offset-to-top -0x10 (cAirMotion_cRider_vtbl)
    char pad_08[0x8];   // 0x08

    // Methods bound to their retail symbols by asm labels.
    void step() __asm__("cAirMotion_step");
    void resolve() __asm__("cAirMotion_resolve");
    float intersectBoard(tIntersectInfo& hit) __asm__("cAirMotion_intersectBoard");
    void chooseFakieLandAnim(float normSpeed) __asm__("cAirMotion_chooseFakieLandAnim");
    void chooseLandAnim(float normSpeed) __asm__("cAirMotion_chooseLandAnim");
    bool checkTerrainCollisions(t4Vector& outp) __asm__("cAirMotion_checkTerrainCollisions");
    void loseFocus() __asm__("cAirMotion_loseFocus__FPv");
    void writeToReplayFrame(cReplayFramePtr* obj) __asm__("cAirMotion_writeToReplayFrame");
    void readFromReplayFrame(cReplayFramePtr* obj) __asm__("cAirMotion_readFromReplayFrame");
    void gainFocus(int state) __asm__("cAirMotion_gainFocus");

    // ~cAirMotion() is implicit (inline) on the PS2 build: cRiderHandler's destructor expands it; retail's out-of-line
    // copy cAirMotion__cAirMotion is a view in ai/control/handplantcontrol.cpp, where the host defines it (the class's
    // key function there).
#if !RETAIL_VTABLES
    ~cAirMotion();
#endif /* !RETAIL_VTABLES */
};

CHECK_OFFSET(cAirMotionState, IsLandVelAlign, 0x00);
CHECK_OFFSET(cAirMotion, pad_08, 0x08);
CHECK_SIZE(cAirMotionState, 0x04);
CHECK_SIZE(cAirMotion, 0x10 + sizeof(cRider));
RETAIL_VTABLE_ALIAS("_vt$10cAirMotion$6cRider", "cAirMotion_cRider_vtbl")
RETAIL_VTABLE_ALIAS("_vt$10cAirMotion$13cScriptObject", "cAirMotion_cScriptObject_vtbl")
RETAIL_VTABLE_ALIAS("_vt$10cAirMotion$15cScriptObjRider", "cRider_cScriptObjRider_vtbl")

// cWipeoutMotion (cRiderHandler + 0x030, 0x70 bytes): motion state 2 (MS_Wipeout). Base cWipeoutMotionState
// (0x00-0x40, [O] size 0x40).
struct t4Vector;
struct tPose;

struct cWipeoutMotionState {
    // [O] On Tour's enum cWipeoutMotionState::eWMotionState, names and values. [U] an airborne wipeout motion (1) sends
    // the wipeout control to its air state (cWipeoutControl_updateGround), a grounded one to the ground state.
    enum eWMotionState { kWMS_Ground = 0, kWMS_Air = 1 };

    int WipeoutMotionState;            // 0x00 [P] getWipeoutMotionState (retail cWipeoutMotion_getWipeoutMotionState lw 0x0); [O]
                                       //      eWMotionState (kWMS_Ground 0, kWMS_Air 1)
    int ForceNaturalAir;               // 0x04 [O] bool (word); [U] lw/sw
    char pad_08[0x8];                  // 0x08
    t4Vector BoardVelocity;            // 0x10 [O]; [U] lq/sq/lqc2 (cWipeoutMotion_throwItem, cWipeoutMotion_stepThrownBoard, cWipeoutMotion_resolveThrownBoard)
    t4Vector BoardAngVelocity;         // 0x20 [O]; [U] lq/sq/lqc2
    t4Vector RiderAngVelocity;         // 0x30 [P] getRiderAngVel (retail cWipeoutMotion_getRiderAngVel = this + 0x30); [O]
};

class cWipeoutMotion : public cWipeoutMotionState, virtual public cRider {
public:
    // 0x40: the virtual-base pointer to the shared cRider (g++ 2.95's _vb$6cRider);
    //      [R] ctor cWipeoutMotion_cWipeoutMotion (in charge: this + 0x70)
    cRiderSphereTree* BoardSphereTree; // 0x44 [P] getBoardSphereTree (retail cWipeoutMotion_getBoardSphereTree lw 0x44; preview 0x48); [O]
    char pad_48[0x8];                  // 0x48
    tBoundBox BoardIntersectBox;       // 0x50 [P] getBoardBoundBox (cWipeoutMotion_getBoardBoundBox = this + 0x50); [O]; [U] lq/sq

    // Methods bound to their retail symbols by asm labels.
    void step() __asm__("cWipeoutMotion_step");
    void resolve() __asm__("cWipeoutMotion_resolve");
    float intersectGround(tIntersectInfo& hit, const t4Vector& dir) __asm__("cWipeoutMotion_intersectGround");
    void stepAirMotion() __asm__("cWipeoutMotion_stepAirMotion");
    void stepGroundMotion() __asm__("cWipeoutMotion_stepGroundMotion");
    cRiderSphereTree* getBoardSphereTree() __asm__("cWipeoutMotion_getBoardSphereTree");
    void throwRider(const t4Vector& initVel, const t4Vector& initAngVel) __asm__("cWipeoutMotion_throwRider");
    void updateBoardSphereTree() __asm__("cWipeoutMotion_updateBoardSphereTree");
    void loseFocus() __asm__("cWipeoutMotion_loseFocus__FPv");
    void writeToReplayFrame(cReplayFramePtr* obj) __asm__("cWipeoutMotion_writeToReplayFrame");
    void readFromReplayFrame(cReplayFramePtr* obj) __asm__("cWipeoutMotion_readFromReplayFrame");
    int getWipeoutMotionState() __asm__("cWipeoutMotion_getWipeoutMotionState");
    const t4Vector& getRiderAngVel() __asm__("cWipeoutMotion_getRiderAngVel");
    void gainFocus(int prev) __asm__("cWipeoutMotion_gainFocus");
    void resolveAirMotion() __asm__("cWipeoutMotion_resolveAirMotion");
    void resolveGroundMotion() __asm__("cWipeoutMotion_resolveGroundMotion");
    void throwItem(t4Vector* initVel, t4Vector* initAngVel, tPose* itemBoneID) __asm__("cWipeoutMotion_throwItem");
    void stepThrownBoard() __asm__("cWipeoutMotion_stepThrownBoard");
    void resolveThrownBoard() __asm__("cWipeoutMotion_resolveThrownBoard");

    // The retail label on the PS2 build only (a class with a virtual base: see cSndPlayOpts in sound/bankmonitor.h).
#if RETAIL_VTABLES
    cWipeoutMotion() __asm__("cWipeoutMotion_cWipeoutMotion");
#else
    cWipeoutMotion();
#endif /* RETAIL_VTABLES */
    ~cWipeoutMotion();
};

CHECK_OFFSET(cWipeoutMotionState, WipeoutMotionState, 0x00);
CHECK_OFFSET(cWipeoutMotionState, ForceNaturalAir, 0x04);
CHECK_OFFSET(cWipeoutMotionState, pad_08, 0x08);
CHECK_OFFSET(cWipeoutMotionState, BoardVelocity, 0x10);
CHECK_OFFSET(cWipeoutMotionState, BoardAngVelocity, 0x20);
CHECK_OFFSET(cWipeoutMotionState, RiderAngVelocity, 0x30);
CHECK_OFFSET(cWipeoutMotion, BoardSphereTree, 0x44);
CHECK_OFFSET(cWipeoutMotion, pad_48, 0x48);
CHECK_OFFSET(cWipeoutMotion, BoardIntersectBox, 0x50);
CHECK_SIZE(cWipeoutMotionState, 0x40);
CHECK_SIZE(cWipeoutMotion, 0x70 + sizeof(cRider));
RETAIL_VTABLE_ALIAS("_vt$14cWipeoutMotion$6cRider", "cWipeoutMotion_cRider_vtbl")
RETAIL_VTABLE_ALIAS("_vt$14cWipeoutMotion$13cScriptObject", "cWipeoutMotion_cScriptObject_vtbl")
RETAIL_VTABLE_ALIAS("_vt$14cWipeoutMotion$15cScriptObjRider", "cRider_cScriptObjRider_vtbl")

// cStaticMotion (cRiderHandler + 0x0A0, 0x10 bytes): motion state 3 (MS_Static). No state base.
class cStaticMotion : virtual public cRider {
public:
    // 0x00: the virtual-base pointer to the shared cRider (g++ 2.95's _vb$6cRider);
    //      [R] vtable offset-to-top -0x10 (cStaticMotion_cRider_vtbl)
    char pad_04[0xC]; // 0x04

    // Methods bound to their retail symbols by asm labels.
    void step() __asm__("cStaticMotion_step");
    void resolve() __asm__("cStaticMotion_resolve__FPv");

    // ~cStaticMotion() is implicit (inline) on the PS2 build: cRiderHandler's destructor expands it; retail's
    // out-of-line copy cStaticMotion__cStaticMotion is a view in ai/control/handplantcontrol.cpp, where the host
    // defines it (the class's key function there).
#if !RETAIL_VTABLES
    ~cStaticMotion();
#endif /* !RETAIL_VTABLES */
};

CHECK_OFFSET(cStaticMotion, pad_04, 0x04);
CHECK_SIZE(cStaticMotion, 0x10 + sizeof(cRider));
RETAIL_VTABLE_ALIAS("_vt$13cStaticMotion$6cRider", "cStaticMotion_cRider_vtbl")
RETAIL_VTABLE_ALIAS("_vt$13cStaticMotion$13cScriptObject", "cStaticMotion_cScriptObject_vtbl")
RETAIL_VTABLE_ALIAS("_vt$13cStaticMotion$15cScriptObjRider", "cRider_cScriptObjRider_vtbl")

// cRailslideMotion (cRiderHandler + 0x0B0, 0x60 bytes): motion state 4 (MS_Railslide). Base cRailslideMotionState
// (0x00-0x50, [O] size 0x50).
struct t4Vector;

struct cRailslideMotionState {
    t4Vector RailNorm;       // 0x00 [O]; [R] cRiderHandler ctor = t4vect_ZAxis; [U] read via handler+0xB0 (getRailNorm)
    float RailLeanAngle;     // 0x10 [O]; [U] float
    float RailTime;          // 0x14 [O]; [U] float
    float RailOffCenter;     // 0x18 [O]; [R] cRiderHandler ctor = 0; [U] read via handler+0xC8 (getOffCenter)
    float CrookedSlideAngle; // 0x1C [O]; [U] float
    int ForceNaturalAir;     // 0x20 [O] bool (word); [U] lw/sw
    tResourceID SplineID;    // 0x24 [O]; [R] cRiderHandler ctor = Invalid() (-1) twice, see the constructor;
                             //      [U] read via handler+0xD4 (getSplineID)
    char pad_28[0x8];        // 0x28
    t4Vector PrevPos;        // 0x30 [O]; [U] lqc2/sq
    float StuckSec;          // 0x40 [O]; [U] float
    char pad_44[0xC];        // 0x44

    // [R] the cRiderHandler constructor stores -1 to SplineID while it builds this base (before the part's vtables),
    // and again in cRailslideMotion's constructor body.
    cRailslideMotionState() : SplineID(tResourceID::kInvalidRID) {}
};

class cRailslideMotion : public cRailslideMotionState, virtual public cRider {
public:
    // 0x50: the virtual-base pointer to the shared cRider (g++ 2.95's _vb$6cRider);
    //      [R] vtable offset-to-top -0x60 (cRailslideMotion_cRider_vtbl)
    char pad_54[0xC];        // 0x54

    // Methods bound to their retail symbols by asm labels.
    void gainFocus() __asm__("cRailslideMotion_gainFocus");
    void setCrookedAngle(const t4Vector& railnorm) __asm__("cRailslideMotion_setCrookedAngle");
    void step() __asm__("cRailslideMotion_step");
    void resolve() __asm__("cRailslideMotion_resolve");
    void checkTerrainCollisions() __asm__("cRailslideMotion_checkTerrainCollisions");
    void loseFocus() __asm__("cRailslideMotion_loseFocus");
    void writeToReplayFrame(cReplayFramePtr* obj) __asm__("cRailslideMotion_writeToReplayFrame");
    void readFromReplayFrame(cReplayFramePtr* obj) __asm__("cRailslideMotion_readFromReplayFrame");
    t4Vector getRailUpNorm(const t4Vector& n) __asm__("cRailslideMotion_getRailUpNorm");

    cRailslideMotion(); // inline: defined in ai/computer.cpp, the unit that builds cRiderHandler
    // ~cRailslideMotion() is implicit (inline) on the PS2 build: cRiderHandler's destructor expands it; retail's
    // out-of-line copy cRailslideMotion__cRailslideMotion is a view in ai/control/handplantcontrol.cpp, where the host
    // defines it (the class's key function there).
#if !RETAIL_VTABLES
    ~cRailslideMotion();
#endif /* !RETAIL_VTABLES */
};

CHECK_OFFSET(cRailslideMotionState, RailNorm, 0x00);
CHECK_OFFSET(cRailslideMotionState, RailLeanAngle, 0x10);
CHECK_OFFSET(cRailslideMotionState, RailTime, 0x14);
CHECK_OFFSET(cRailslideMotionState, RailOffCenter, 0x18);
CHECK_OFFSET(cRailslideMotionState, CrookedSlideAngle, 0x1C);
CHECK_OFFSET(cRailslideMotionState, ForceNaturalAir, 0x20);
CHECK_OFFSET(cRailslideMotionState, SplineID, 0x24);
CHECK_OFFSET(cRailslideMotionState, pad_28, 0x28);
CHECK_OFFSET(cRailslideMotionState, PrevPos, 0x30);
CHECK_OFFSET(cRailslideMotionState, StuckSec, 0x40);
CHECK_OFFSET(cRailslideMotionState, pad_44, 0x44);
CHECK_OFFSET(cRailslideMotion, pad_54, 0x54);
CHECK_SIZE(cRailslideMotionState, 0x50);
CHECK_SIZE(cRailslideMotion, 0x60 + sizeof(cRider));
RETAIL_VTABLE_ALIAS("_vt$16cRailslideMotion$6cRider", "cRailslideMotion_cRider_vtbl")
RETAIL_VTABLE_ALIAS("_vt$16cRailslideMotion$13cScriptObject", "cRailslideMotion_cScriptObject_vtbl")
RETAIL_VTABLE_ALIAS("_vt$16cRailslideMotion$15cScriptObjRider", "cRider_cScriptObjRider_vtbl")

// cHandplantMotion (cRiderHandler + 0x110, 0xB0 bytes): motion state 5 (MS_Handplant). Base cHandplantMotionState
// (0x00-0xA0, [O] size 0xA0).
struct tIntersectInfo;

struct cBxReplayFrame;

struct cHandplantMotionState {
    t4Vector InitPos;          // 0x00 [O]; [U] sq/lqc2 (cHandplantMotion_init)
    t4Vector ExitVel;          // 0x10 [O]; [U] vector and x/y/z/w reads (cHandplantMotion_calcExitVel calcExitVel)
    t4Vector SplineDir;        // 0x20 [O]; [U]
    t4Vector SplinePos;        // 0x30 [O]; [U] gainFocus: rider velocity = (SplinePos - pos) / EnterSec
    t4Vector ApproachDir;      // 0x40 [O]; [U]
    t4Vector AirPredictorPos;  // 0x50 [O]; [U] sq
    t4Vector AirPredictorVel;  // 0x60 [O]; [U] sq
    t4Vector SnapRotationAxis; // 0x70 [O]; [U] sq, x/y/z reads
    float SnapRotationRate;    // 0x80 [O]; [U] float
    float EnterSec;            // 0x84 [O]; [U] float (gainFocus divides by it)
    float ElapsedSec;          // 0x88 [O]; [U] float
    float InitTangentSpeed;    // 0x8C [O]; [U] float
    int IsRailSpline;          // 0x90 [O] bool (word); [U] lw/sw
    int IsToeside;             // 0x94 [O] bool (word); [U] lw/sw; read via handler+0x1A4 (isToeside)
    char pad_98[0x8];          // 0x98
};

class cHandplantMotion : public cHandplantMotionState, virtual public cRider {
public:
    // 0xA0: the virtual-base pointer to the shared cRider (g++ 2.95's _vb$6cRider);
    //      [R] ctor cHandplantMotion_cHandplantMotion (in charge: this + 0xB0)
    char pad_A4[0xC];          // 0xA4

    // Methods bound to their retail symbols by asm labels.
    void step() __asm__("cHandplantMotion_step");
    void gainFocus() __asm__("cHandplantMotion_gainFocus");
    void init(float dur, tIntersectInfo* hit) __asm__("cHandplantMotion_init"); // [O] init(float enterSec, ti)
    void loseFocus() __asm__("cHandplantMotion_loseFocus");
    void resolve() __asm__("cHandplantMotion_resolve__FPv");
    void writeToReplayFrame(cReplayFramePtr* obj) __asm__("cHandplantMotion_writeToReplayFrame");
    void readFromReplayFrame(cReplayFramePtr* obj) __asm__("cHandplantMotion_readFromReplayFrame");
    bool calcExitVel() __asm__("cHandplantMotion_calcExitVel");

    // The retail label on the PS2 build only (a class with a virtual base: see cSndPlayOpts in sound/bankmonitor.h).
#if RETAIL_VTABLES
    cHandplantMotion() __asm__("cHandplantMotion_cHandplantMotion");
#else
    cHandplantMotion();
#endif /* RETAIL_VTABLES */
    // ~cHandplantMotion() is implicit (inline) on the PS2 build: cRiderHandler's destructor expands it; retail's
    // out-of-line copy cHandplantMotion__cHandplantMotion is a view in ai/control/handplantcontrol.cpp, where the host
    // defines it (the class's key function there).
#if !RETAIL_VTABLES
    ~cHandplantMotion();
#endif /* !RETAIL_VTABLES */
};

CHECK_OFFSET(cHandplantMotionState, InitPos, 0x00);
CHECK_OFFSET(cHandplantMotionState, ExitVel, 0x10);
CHECK_OFFSET(cHandplantMotionState, SplineDir, 0x20);
CHECK_OFFSET(cHandplantMotionState, SplinePos, 0x30);
CHECK_OFFSET(cHandplantMotionState, ApproachDir, 0x40);
CHECK_OFFSET(cHandplantMotionState, AirPredictorPos, 0x50);
CHECK_OFFSET(cHandplantMotionState, AirPredictorVel, 0x60);
CHECK_OFFSET(cHandplantMotionState, SnapRotationAxis, 0x70);
CHECK_OFFSET(cHandplantMotionState, SnapRotationRate, 0x80);
CHECK_OFFSET(cHandplantMotionState, EnterSec, 0x84);
CHECK_OFFSET(cHandplantMotionState, ElapsedSec, 0x88);
CHECK_OFFSET(cHandplantMotionState, InitTangentSpeed, 0x8C);
CHECK_OFFSET(cHandplantMotionState, IsRailSpline, 0x90);
CHECK_OFFSET(cHandplantMotionState, IsToeside, 0x94);
CHECK_OFFSET(cHandplantMotionState, pad_98, 0x98);
CHECK_OFFSET(cHandplantMotion, pad_A4, 0xA4);
CHECK_SIZE(cHandplantMotionState, 0xA0);
CHECK_SIZE(cHandplantMotion, 0xB0 + sizeof(cRider));
RETAIL_VTABLE_ALIAS("_vt$16cHandplantMotion$6cRider", "cHandplantMotion_cRider_vtbl")
RETAIL_VTABLE_ALIAS("_vt$16cHandplantMotion$13cScriptObject", "cHandplantMotion_cScriptObject_vtbl")
RETAIL_VTABLE_ALIAS("_vt$16cHandplantMotion$15cScriptObjRider", "cRider_cScriptObjRider_vtbl")

// cCruiseControl (cRiderHandler + 0x1C0, 0x10 bytes): control state 0 (CS_Cruise). No state base in retail (On Tour
// added cCruiseControlState).
struct tCruiseCmd;

class cCruiseControl : virtual public cRider {
public:
    // 0x00: the virtual-base pointer to the shared cRider (g++ 2.95's _vb$6cRider);
    //      [R] vtable offset-to-top -0x10 (cCruiseControl_cRider_vtbl)
    char pad_04[0xC]; // 0x04

    // Methods bound to their retail symbols by asm labels.
    void gainFocus() __asm__("cCruiseControl_gainFocus__FPv");
    void update(const tCruiseCmd& in) __asm__("cCruiseControl_update");
    void loseFocus(int next) __asm__("cCruiseControl_loseFocus");
    bool checkAirMotion() __asm__("cCruiseControl_checkAirMotion");

    // ~cCruiseControl() is implicit (inline) on the PS2 build: cRiderHandler's destructor expands it; retail's
    // out-of-line copy cCruiseControl__cCruiseControl is a view in ai/control/handplantcontrol.cpp, where the host
    // defines it (the class's key function there).
#if !RETAIL_VTABLES
    ~cCruiseControl();
#endif /* !RETAIL_VTABLES */
};

CHECK_OFFSET(cCruiseControl, pad_04, 0x04);
CHECK_SIZE(cCruiseControl, 0x10 + sizeof(cRider));
RETAIL_VTABLE_ALIAS("_vt$14cCruiseControl$6cRider", "cCruiseControl_cRider_vtbl")
RETAIL_VTABLE_ALIAS("_vt$14cCruiseControl$13cScriptObject", "cCruiseControl_cScriptObject_vtbl")
RETAIL_VTABLE_ALIAS("_vt$14cCruiseControl$15cScriptObjRider", "cRider_cScriptObjRider_vtbl")

// cBoardPressControl (cRiderHandler + 0x1D0, 0x20 bytes): control state 1 (CS_BoardPress). Base
// cBoardPressControlState (0x00-0x14).
struct tBoardPressCmd;

struct cBxReplayFrame;

struct cBoardPressControlState {
    // [O] On Tour's enum cBoardPressControlState::eBoardPressState, names and values. [U] update runs handleIntoState
    // for 0, handleBalanceState for 1, handleIntoAirState for 2 and handleExitState for 3.
    enum eBoardPressState { kBP_Into = 0, kBP_Balance = 1, kBP_IntoAir = 2, kBP_Exit = 3 };

    int State;           // 0x00 [O] eBoardPressState (kBP_Into 0, kBP_Balance 1, kBP_IntoAir 2, kBP_Exit 3); [U] lw/sw
    float BalanceSec;    // 0x04 [O]; [U] float
    float OffBalanceSec; // 0x08 [O]; [U] float
    float PressTimer;    // 0x0C [O]; [U] float
    int IsOllieHeld;     // 0x10 [O] bool (word); [U] lw/sw
};

class cBoardPressControl : public cBoardPressControlState, virtual public cRider {
public:
    // 0x14: the virtual-base pointer to the shared cRider (g++ 2.95's _vb$6cRider);
    //      [R] vtable offset-to-top -0x20 (cBoardPressControl_cRider_vtbl)
    char pad_18[0x8];    // 0x18

    // Methods bound to their retail symbols by asm labels.
    void update(const tBoardPressCmd& in) __asm__("cBoardPressControl_update");
    void loseFocus() __asm__("cBoardPressControl_loseFocus");
    void changeFakieBoardPress() __asm__("cBoardPressControl_changeFakieBoardPress");
    bool checkForFakie() __asm__("cBoardPressControl_checkForFakie");
    bool checkForOllie(const tBoardPressCmd& cmd) __asm__("cBoardPressControl_checkForOllie");
    bool checkForPivot(const tBoardPressCmd& in) __asm__("cBoardPressControl_checkForPivot");
    bool checkForWipeout(const tBoardPressCmd& in) __asm__("cBoardPressControl_checkForWipeout");
    bool checkForExit(const tBoardPressCmd& cmd) __asm__("cBoardPressControl_checkForExit");
    void forceExit() __asm__("cBoardPressControl_forceExit");
    void autoCompletePivot() __asm__("cBoardPressControl_autoCompletePivot");
    void blendOutOfPivot() __asm__("cBoardPressControl_blendOutOfPivot");
    void writeToReplayFrame(cReplayFramePtr* obj) __asm__("cBoardPressControl_writeToReplayFrame");
    void readFromReplayFrame(cReplayFramePtr* obj) __asm__("cBoardPressControl_readFromReplayFrame");
    void gainFocus() __asm__("cBoardPressControl_gainFocus__FPv");
    bool checkAirMotion() __asm__("cBoardPressControl_checkAirMotion");
    void handleIntoState(const tBoardPressCmd& in) __asm__("cBoardPressControl_handleIntoState");
    void handleBalanceState(const tBoardPressCmd& cmd) __asm__("cBoardPressControl_handleBalanceState");
    void handleIntoAirState() __asm__("cBoardPressControl_handleIntoAirState__FPv");
    void handleExitState(const tBoardPressCmd& in) __asm__("cBoardPressControl_handleExitState");

    // ~cBoardPressControl() is implicit (inline) on the PS2 build: cRiderHandler's destructor expands it; retail's
    // out-of-line copy cBoardPressControl__cBoardPressControl is a view in ai/control/handplantcontrol.cpp, where the
    // host defines it (the class's key function there).
#if !RETAIL_VTABLES
    ~cBoardPressControl();
#endif /* !RETAIL_VTABLES */
};

CHECK_OFFSET(cBoardPressControlState, State, 0x00);
CHECK_OFFSET(cBoardPressControlState, BalanceSec, 0x04);
CHECK_OFFSET(cBoardPressControlState, OffBalanceSec, 0x08);
CHECK_OFFSET(cBoardPressControlState, PressTimer, 0x0C);
CHECK_OFFSET(cBoardPressControlState, IsOllieHeld, 0x10);
CHECK_OFFSET(cBoardPressControl, pad_18, 0x18);
CHECK_SIZE(cBoardPressControlState, 0x14);
CHECK_SIZE(cBoardPressControl, 0x20 + sizeof(cRider));
RETAIL_VTABLE_ALIAS("_vt$18cBoardPressControl$6cRider", "cBoardPressControl_cRider_vtbl")
RETAIL_VTABLE_ALIAS("_vt$18cBoardPressControl$13cScriptObject", "cBoardPressControl_cScriptObject_vtbl")
RETAIL_VTABLE_ALIAS("_vt$18cBoardPressControl$15cScriptObjRider", "cRider_cScriptObjRider_vtbl")

// cPrewindControl (cRiderHandler + 0x1F0, 0x10 bytes): control state 2 (CS_Prewind). No state base.
struct tPrewindCmd;

class cPrewindControl : virtual public cRider {
public:
    // 0x00: the virtual-base pointer to the shared cRider (g++ 2.95's _vb$6cRider);
    //      [R] vtable offset-to-top -0x10 (cPrewindControl_cRider_vtbl)
    char pad_04[0xC]; // 0x04

    // Methods bound to their retail symbols by asm labels.
    void gainFocus() __asm__("cPrewindControl_gainFocus");
    void update(const tPrewindCmd& in) __asm__("cPrewindControl_update");
    void playFromTable(int (*tbl)[5]) __asm__("cPrewindControl_playFromTable");
    float getFlipSpinInputAng(int* out) __asm__("cPrewindControl_getFlipSpinInputAng");
    void loseFocus() __asm__("cPrewindControl_loseFocus__FPv");

    // ~cPrewindControl() is implicit (inline) on the PS2 build: cRiderHandler's destructor expands it; retail's
    // out-of-line copy cPrewindControl__cPrewindControl is a view in ai/control/handplantcontrol.cpp, where the host
    // defines it (the class's key function there).
#if !RETAIL_VTABLES
    ~cPrewindControl();
#endif /* !RETAIL_VTABLES */
};

CHECK_OFFSET(cPrewindControl, pad_04, 0x04);
CHECK_SIZE(cPrewindControl, 0x10 + sizeof(cRider));
RETAIL_VTABLE_ALIAS("_vt$15cPrewindControl$6cRider", "cPrewindControl_cRider_vtbl")
RETAIL_VTABLE_ALIAS("_vt$15cPrewindControl$13cScriptObject", "cPrewindControl_cScriptObject_vtbl")
RETAIL_VTABLE_ALIAS("_vt$15cPrewindControl$15cScriptObjRider", "cRider_cScriptObjRider_vtbl")

// cBumpControl (cRiderHandler + 0x200, 0x10 bytes): control state 3 (CS_Bump). No state base.
struct tBumpCmd;

class cBumpControl : virtual public cRider {
public:
    // 0x00: the virtual-base pointer to the shared cRider (g++ 2.95's _vb$6cRider);
    //      [R] vtable offset-to-top -0x10 (cBumpControl_cRider_vtbl)
    char pad_04[0xC]; // 0x04

    // Methods bound to their retail symbols by asm labels.
    void update(const tBumpCmd& in) __asm__("cBumpControl_update");

    // ~cBumpControl() is implicit (inline) on the PS2 build: cRiderHandler's destructor expands it; retail's
    // out-of-line copy cBumpControl__cBumpControl is a view in ai/control/handplantcontrol.cpp, where the host defines
    // it (the class's key function there).
#if !RETAIL_VTABLES
    ~cBumpControl();
#endif /* !RETAIL_VTABLES */
};

CHECK_OFFSET(cBumpControl, pad_04, 0x04);
CHECK_SIZE(cBumpControl, 0x10 + sizeof(cRider));
RETAIL_VTABLE_ALIAS("_vt$12cBumpControl$6cRider", "cBumpControl_cRider_vtbl")
RETAIL_VTABLE_ALIAS("_vt$12cBumpControl$13cScriptObject", "cBumpControl_cScriptObject_vtbl")
RETAIL_VTABLE_ALIAS("_vt$12cBumpControl$15cScriptObjRider", "cRider_cScriptObjRider_vtbl")

// cNaturalAirControl (cRiderHandler + 0x210, 0x20 bytes): control state 4 (CS_NaturalAir). Base
// cNaturalAirControlState (0x00-0x14; On Tour 0x10 with byte bools).
struct tNaturalAirCmd;

struct cBxReplayFrame;

struct cNaturalAirControlState {
    float LimitAng;   // 0x00 [O]; [U] float (gainFocus cNaturalAirControl_gainFocus)
    float LimitMag;   // 0x04 [O]; [U] float
    int IsPunchHeld;  // 0x08 [O] bool (word); [U] lw/sw
    int IsGrabHeld;   // 0x0C [O] bool (word); [U] lw/sw
    // InitGrabHeld's "no grab" (name ours): [U] update latches a held grab only while it is -1 and treats a command
    // GrabID of -1 as released.
    enum { kNoGrab = -1 };
    int InitGrabHeld; // 0x10 [O]; [U] lw/sw; a grab id or kNoGrab
};

class cNaturalAirControl : public cNaturalAirControlState, virtual public cRider {
public:
    // 0x14: the virtual-base pointer to the shared cRider (g++ 2.95's _vb$6cRider);
    //      [R] vtable offset-to-top -0x20 (cNaturalAirControl_cRider_vtbl)
    char pad_18[0x8]; // 0x18

    // Methods bound to their retail symbols by asm labels.
    void gainFocus() __asm__("cNaturalAirControl_gainFocus");
    void update(const tNaturalAirCmd& in) __asm__("cNaturalAirControl_update");
    void loseFocus(int next) __asm__("cNaturalAirControl_loseFocus");
    void writeToReplayFrame(cReplayFramePtr* obj) __asm__("cNaturalAirControl_writeToReplayFrame");
    void readFromReplayFrame(cReplayFramePtr* obj) __asm__("cNaturalAirControl_readFromReplayFrame");

    // ~cNaturalAirControl() is implicit (inline) on the PS2 build: cRiderHandler's destructor expands it; retail's
    // out-of-line copy cNaturalAirControl__cNaturalAirControl is a view in ai/control/handplantcontrol.cpp, where the
    // host defines it (the class's key function there).
#if !RETAIL_VTABLES
    ~cNaturalAirControl();
#endif /* !RETAIL_VTABLES */
};

CHECK_OFFSET(cNaturalAirControlState, LimitAng, 0x00);
CHECK_OFFSET(cNaturalAirControlState, LimitMag, 0x04);
CHECK_OFFSET(cNaturalAirControlState, IsPunchHeld, 0x08);
CHECK_OFFSET(cNaturalAirControlState, IsGrabHeld, 0x0C);
CHECK_OFFSET(cNaturalAirControlState, InitGrabHeld, 0x10);
CHECK_OFFSET(cNaturalAirControl, pad_18, 0x18);
CHECK_SIZE(cNaturalAirControlState, 0x14);
CHECK_SIZE(cNaturalAirControl, 0x20 + sizeof(cRider));
RETAIL_VTABLE_ALIAS("_vt$18cNaturalAirControl$6cRider", "cNaturalAirControl_cRider_vtbl")
RETAIL_VTABLE_ALIAS("_vt$18cNaturalAirControl$13cScriptObject", "cNaturalAirControl_cScriptObject_vtbl")
RETAIL_VTABLE_ALIAS("_vt$18cNaturalAirControl$15cScriptObjRider", "cRider_cScriptObjRider_vtbl")

// cSpinControl (cRiderHandler + 0x230, 0x60 bytes): control state 5 (CS_Spin). Base cSpinControlState (0x00-0x58; On
// Tour 0x5C: it adds CurrentUberVar at 0xC).
struct cBxReplayFrame;
struct tSpinCmd;

struct cSpinControlState {
    // [O] On Tour's enums cSpinControlState::eAirAdjState, eGrabState and eSpinState, names and values. [U] isGrabHeld
    // tests kGS_Hold, isTweakHeld / isUberHeld kGS_TweakHold; update moves a spin kSS_Into -> kSS_Cycle -> kSS_OutOf ->
    // kSS_None as its anims play out (cSpinControl_update).
    enum eAirAdjState { kAS_AirAdj = 0, kAS_Spin = 1, kAS_LateSpin = 2, kAS_None = 3 };
    enum eGrabState {
        kGS_Start = 0, kGS_Locked = 1, kGS_Hold = 2, kGS_TweakLocked = 3, kGS_TweakHold = 4, kGS_Over = 5
    };
    enum eSpinState { kSS_Into = 0, kSS_Cycle = 1, kSS_OutOf = 2, kSS_None = 3 };

    int AirAdjState;            // 0x00 [O] eAirAdjState (kAS_AirAdj 0, kAS_Spin 1, kAS_LateSpin 2, kAS_None 3); [U]
                                //      lw/sw (update stores 3)
    int GrabState;              // 0x04 [O] eGrabState (kGS_Start 0 .. kGS_Over 5); [U] isGrabHeld/isTweakHeld/
                                //      isUberHeld (cSpinControl_isGrabHeld/EF0/F30) test 2 and 4
    // CurrentGrab's "no grab" (name ours): [U] gainFocus stores -1; isGrabPlaying takes a grab id of -1 as none and
    // stores -1 when a grab ends; cSpinControl_update passes -1 while an air adjust runs.
    enum { kNoGrab = -1 };
    int CurrentGrab;            // 0x08 [O]; [U] gainFocus = kNoGrab
    int SpinState;              // 0x0C [O] eSpinState (kSS_Into 0, kSS_Cycle 1, kSS_OutOf 2, kSS_None 3); [U] update
                                //      stores 1/2/3 (On Tour has CurrentUberVar here)
    float DesFlip;              // 0x10 [O]; [U] predictFlipSec (cSpinControl_predictFlipSec: DesFlip, CurFlip, MaxFlipAngVel)
    float DesSpin;              // 0x14 [O]; [U] predictSpinSec (cSpinControl_predictSpinSec: DesSpin, CurSpin, MaxSpinAngVel)
    float CurFlip;              // 0x18 [O]; [U] float
    float CurSpin;              // 0x1C [O]; [U] float
    float TrickSpin;            // 0x20 [O]; [U] float
    float TrickFlip;            // 0x24 [O]; [U] float
    float AirAdjSpin;           // 0x28 [O]; [U] float
    float AirAdjFlip;           // 0x2C [O]; [U] float
    float TotalSpinAng;         // 0x30 [O]; [U] float
    float TotalFlipAng;         // 0x34 [O]; [U] float
    float MaxSpinAngVel;        // 0x38 [O]; [U] predictSpinSec
    float MaxFlipAngVel;        // 0x3C [O]; [U] predictFlipSec
    float FlipAxisWeight;       // 0x40 [O]; [U] float
    int IsPartialLateSpin;      // 0x44 [O] bool (word); [U] lw/sw
    float DesSpinInputSec;      // 0x48 [O]; [U] float
    float DesFlipInputSec;      // 0x4C [O]; [U] float
    float FlipSpinInputAng;     // 0x50 [O]; [U] getFlipSpinInputAng (cSpinControl_getFlipSpinInputAng: 1e30 = none)
    float NullFlipSpinInputSec; // 0x54 [O]; [U] float
};

class cSpinControl : public cSpinControlState, virtual public cRider {
public:
    // 0x58: the virtual-base pointer to the shared cRider (g++ 2.95's _vb$6cRider);
    //      [R] vtable offset-to-top -0x60 (cSpinControl_cRider_vtbl)
    char pad_5C[0x4];           // 0x5C

    // Methods bound to their retail symbols by asm labels.
    void loseFocus() __asm__("cSpinControl_loseFocus");
    float calcFlipAxisWeight() __asm__("cSpinControl_calcFlipAxisWeight");
    bool isGrabPlaying(int trick, bool held) __asm__("cSpinControl_isGrabPlaying");
    void initDesSpin(float flip, float spin) __asm__("cSpinControl_initDesSpin");
    bool checkChangeFakieAir() __asm__("cSpinControl_checkChangeFakieAir");
    void predictSpinSec(float& cur, float& next) __asm__("cSpinControl_predictSpinSec");
    void predictFlipSec(float& cur, float& next) __asm__("cSpinControl_predictFlipSec");
    int isGrabHeld() const __asm__("cSpinControl_isGrabHeld");
    int isTweakHeld() const __asm__("cSpinControl_isTweakHeld");
    int isUberHeld() const __asm__("cSpinControl_isUberHeld");
    float getFlipSpinAng(int* out) const __asm__("cSpinControl_getFlipSpinAng");
    float getFlipSpinInputAng(int* out) __asm__("cSpinControl_getFlipSpinInputAng");
    float getInvertScale() const __asm__("cSpinControl_getInvertScale");
    float getOffAxisScale() const __asm__("cSpinControl_getOffAxisScale");
    void update(const tSpinCmd& input) __asm__("cSpinControl_update");
    void writeToReplayFrame(cReplayFramePtr* obj) __asm__("cSpinControl_writeToReplayFrame");
    void readFromReplayFrame(cReplayFramePtr* obj) __asm__("cSpinControl_readFromReplayFrame");
    void gainFocus() __asm__("cSpinControl_gainFocus");

    // ~cSpinControl() is implicit (inline) on the PS2 build: cRiderHandler's destructor expands it; retail's
    // out-of-line copy cSpinControl__cSpinControl is a view in ai/control/handplantcontrol.cpp, where the host defines
    // it (the class's key function there).
#if !RETAIL_VTABLES
    ~cSpinControl();
#endif /* !RETAIL_VTABLES */
};

CHECK_OFFSET(cSpinControlState, AirAdjState, 0x00);
CHECK_OFFSET(cSpinControlState, GrabState, 0x04);
CHECK_OFFSET(cSpinControlState, CurrentGrab, 0x08);
CHECK_OFFSET(cSpinControlState, SpinState, 0x0C);
CHECK_OFFSET(cSpinControlState, DesFlip, 0x10);
CHECK_OFFSET(cSpinControlState, DesSpin, 0x14);
CHECK_OFFSET(cSpinControlState, CurFlip, 0x18);
CHECK_OFFSET(cSpinControlState, CurSpin, 0x1C);
CHECK_OFFSET(cSpinControlState, TrickSpin, 0x20);
CHECK_OFFSET(cSpinControlState, TrickFlip, 0x24);
CHECK_OFFSET(cSpinControlState, AirAdjSpin, 0x28);
CHECK_OFFSET(cSpinControlState, AirAdjFlip, 0x2C);
CHECK_OFFSET(cSpinControlState, TotalSpinAng, 0x30);
CHECK_OFFSET(cSpinControlState, TotalFlipAng, 0x34);
CHECK_OFFSET(cSpinControlState, MaxSpinAngVel, 0x38);
CHECK_OFFSET(cSpinControlState, MaxFlipAngVel, 0x3C);
CHECK_OFFSET(cSpinControlState, FlipAxisWeight, 0x40);
CHECK_OFFSET(cSpinControlState, IsPartialLateSpin, 0x44);
CHECK_OFFSET(cSpinControlState, DesSpinInputSec, 0x48);
CHECK_OFFSET(cSpinControlState, DesFlipInputSec, 0x4C);
CHECK_OFFSET(cSpinControlState, FlipSpinInputAng, 0x50);
CHECK_OFFSET(cSpinControlState, NullFlipSpinInputSec, 0x54);
CHECK_OFFSET(cSpinControl, pad_5C, 0x5C);
CHECK_SIZE(cSpinControlState, 0x58);
CHECK_SIZE(cSpinControl, 0x60 + sizeof(cRider));
RETAIL_VTABLE_ALIAS("_vt$12cSpinControl$6cRider", "cSpinControl_cRider_vtbl")
RETAIL_VTABLE_ALIAS("_vt$12cSpinControl$13cScriptObject", "cSpinControl_cScriptObject_vtbl")
RETAIL_VTABLE_ALIAS("_vt$12cSpinControl$15cScriptObjRider", "cRider_cScriptObjRider_vtbl")

// cGateControl (cRiderHandler + 0x290, 0x20 bytes): control state 6 (CS_Gate). Base cGateControlState (0x00-0x14).
struct tGateCmd;

struct cBxReplayFrame;

struct cGateControlState {
    // [O] On Tour's enum cGateControlState::eGateState, names and values. [U] update runs doGateRock for 0,
    // doGateLaunch for 1, doSit for 2 and doGetupFromSit for 3.
    enum eGateState { kGS_GateRock = 0, kGS_GateLaunch = 1, kGS_Sit = 2, kGS_GetupFromSit = 3 };

    int GateState;          // 0x00 [O] eGateState (kGS_GateRock 0, kGS_GateLaunch 1, kGS_Sit 2, kGS_GetupFromSit
                            //      3); [R] cRiderHandler ctor = 0; [U] set via handler+0x290
    float HeldAtExtremeSec; // 0x04 [O]; [U] float
    float CurThrustMin;     // 0x08 [O]; [U] float
    float CurThrustMax;     // 0x0C [O]; [U] float
    float GateAnticipate;   // 0x10 [O]; [U] read via handler+0x2A0 (getGateAnticipate)
};

class cGateControl : public cGateControlState, virtual public cRider {
public:
    // 0x14: the virtual-base pointer to the shared cRider (g++ 2.95's _vb$6cRider);
    //      [R] vtable offset-to-top -0x20 (cGateControl_cRider_vtbl)
    char pad_18[0x8];       // 0x18

    // Methods bound to their retail symbols by asm labels.
    bool isForceLaunch() __asm__("cGateControl_isForceLaunch");
    void doGateLaunch(const tGateCmd& cmd) __asm__("cGateControl_doGateLaunch");
    void update(const tGateCmd& cmd) __asm__("cGateControl_update");
    int isLaunchAllowed() __asm__("cGateControl_isLaunchAllowed");
    void writeToReplayFrame(cReplayFramePtr* obj) __asm__("cGateControl_writeToReplayFrame");
    void readFromReplayFrame(cReplayFramePtr* obj) __asm__("cGateControl_readFromReplayFrame");
    void gainFocus() __asm__("cGateControl_gainFocus");
    void doSit(const tGateCmd& cmd) __asm__("cGateControl_doSit");
    void doGetupFromSit(const tGateCmd& cmd) __asm__("cGateControl_doGetupFromSit");
    void doGateRock(const tGateCmd& cmd) __asm__("cGateControl_doGateRock");

    cGateControl(); // inline: defined in ai/computer.cpp, the unit that builds cRiderHandler
    // ~cGateControl() is implicit (inline) on the PS2 build: cRiderHandler's destructor expands it; retail's
    // out-of-line copy cGateControl__cGateControl is a view in ai/control/handplantcontrol.cpp, where the host defines
    // it (the class's key function there).
#if !RETAIL_VTABLES
    ~cGateControl();
#endif /* !RETAIL_VTABLES */
};

CHECK_OFFSET(cGateControlState, GateState, 0x00);
CHECK_OFFSET(cGateControlState, HeldAtExtremeSec, 0x04);
CHECK_OFFSET(cGateControlState, CurThrustMin, 0x08);
CHECK_OFFSET(cGateControlState, CurThrustMax, 0x0C);
CHECK_OFFSET(cGateControlState, GateAnticipate, 0x10);
CHECK_OFFSET(cGateControl, pad_18, 0x18);
CHECK_SIZE(cGateControlState, 0x14);
CHECK_SIZE(cGateControl, 0x20 + sizeof(cRider));
RETAIL_VTABLE_ALIAS("_vt$12cGateControl$6cRider", "cGateControl_cRider_vtbl")
RETAIL_VTABLE_ALIAS("_vt$12cGateControl$13cScriptObject", "cGateControl_cScriptObject_vtbl")
RETAIL_VTABLE_ALIAS("_vt$12cGateControl$15cScriptObjRider", "cRider_cScriptObjRider_vtbl")

// cRailslideControl (cRiderHandler + 0x2B0, 0x10 bytes): control state 7 (CS_Railslide). Base cRailslideControlState
// (0x00-0x08).
struct tRailslideCmd;

struct cBxReplayFrame;

struct cRailslideControlState {
    float RSpinAngle;  // 0x00 [O]; [U] float
    // PrevGrindHeld's "no grind" (name ours): [U] gainFocus stores -1; checkForUberGrind gets -1 when no grind
    // button is held and then only remembers it.
    enum { kNoGrind = -1 };
    int PrevGrindHeld; // 0x04 [O]; [U] lw/sw; a grind id or kNoGrind
};

class cRailslideControl : public cRailslideControlState, virtual public cRider {
public:
    // 0x08: the virtual-base pointer to the shared cRider (g++ 2.95's _vb$6cRider);
    //      [R] vtable offset-to-top -0x10 (cRailslideControl_cRider_vtbl)
    char pad_0C[0x4];  // 0x0C

    // Methods bound to their retail symbols by asm labels.
    void gainFocus() __asm__("cRailslideControl_gainFocus");
    void update(const tRailslideCmd& in) __asm__("cRailslideControl_update");
    void loseFocus() __asm__("cRailslideControl_loseFocus");
    void chooseRailSpin(bool dir) __asm__("cRailslideControl_chooseRailSpin");
    bool checkForUberGrind(int id) __asm__("cRailslideControl_checkForUberGrind");
    void playGainFocusAnim(bool alt) __asm__("cRailslideControl_playGainFocusAnim");
    bool checkAirMotion(const tRailslideCmd& cmd) __asm__("cRailslideControl_checkAirMotion");
    void writeToReplayFrame(cReplayFramePtr* obj) __asm__("cRailslideControl_writeToReplayFrame");
    void readFromReplayFrame(cReplayFramePtr* obj) __asm__("cRailslideControl_readFromReplayFrame");

    // ~cRailslideControl() is implicit (inline) on the PS2 build: cRiderHandler's destructor expands it; retail's
    // out-of-line copy cRailslideControl__cRailslideControl is a view in ai/control/handplantcontrol.cpp, where the
    // host defines it (the class's key function there).
#if !RETAIL_VTABLES
    ~cRailslideControl();
#endif /* !RETAIL_VTABLES */
};

CHECK_OFFSET(cRailslideControlState, RSpinAngle, 0x00);
CHECK_OFFSET(cRailslideControlState, PrevGrindHeld, 0x04);
CHECK_OFFSET(cRailslideControl, pad_0C, 0x0C);
CHECK_SIZE(cRailslideControlState, 0x08);
CHECK_SIZE(cRailslideControl, 0x10 + sizeof(cRider));
RETAIL_VTABLE_ALIAS("_vt$17cRailslideControl$6cRider", "cRailslideControl_cRider_vtbl")
RETAIL_VTABLE_ALIAS("_vt$17cRailslideControl$13cScriptObject", "cRailslideControl_cScriptObject_vtbl")
RETAIL_VTABLE_ALIAS("_vt$17cRailslideControl$15cScriptObjRider", "cRider_cScriptObjRider_vtbl")

// cWipeoutControl (cRiderHandler + 0x2C0, 0x90 bytes): control state 8 (CS_Wipeout). Base cWipeoutControlState
// (0x00-0x80; On Tour 0xA0: BoardPrevPose[2]).
struct tWipeoutCmd;

struct cBxReplayFrame;

struct cWipeoutControlState {
    // [O] On Tour's enum cWipeoutControlState::eWRiderState, names and values. [U] update runs updateLaunch for 0,
    // updateAir for 1, updateGround for 2, updateRecover for 3 and updateStuck for 4.
    enum eWRiderState { kRS_Launch = 0, kRS_Air = 1, kRS_Ground = 2, kRS_Recover = 3, kRS_Stuck = 4 };

    int RiderState;         // 0x00 [O] eWRiderState (kRS_Launch 0, kRS_Air 1, kRS_Ground 2, kRS_Recover 3,
                            //      kRS_Stuck 4); [U] lw/sw
    char pad_04[0xC];       // 0x04
    tPose RiderPrevPose;    // 0x10 [O]; [U] lq/sq of both vectors
    tPose BoardPrevPose;    // 0x30 [O] (On Tour [2]: one per ski); [U] lq/sq at 0x30/0x40
    float PrevFramePercent; // 0x50 [O]; [U] float
    int IsNewImpact;        // 0x54 [O] bool (word); [U] lw/sw; set via handler+0x314 (impact)
    char pad_58[0x8];       // 0x58
    t4Vector LatestImpact;  // 0x60 [O]; [U] lqc2; stored via handler+0x320 (impact)
    float RecoverPercent;   // 0x70 [O]; [U] float; read via handler+0x330 (getRecoverPercent)
    char pad_74[0xC];       // 0x74
};

class cWipeoutControl : public cWipeoutControlState, virtual public cRider {
public:
    // 0x80: the virtual-base pointer to the shared cRider (g++ 2.95's _vb$6cRider);
    //      [R] ctor cWipeoutControl_cWipeoutControl (in charge: this + 0x90)
    char pad_84[0xC];       // 0x84

    // Methods bound to their retail symbols by asm labels.
    void gainFocus() __asm__("cWipeoutControl_gainFocus");
    void update(const tWipeoutCmd& input) __asm__("cWipeoutControl_update");
    void updateLaunch() __asm__("cWipeoutControl_updateLaunch");
    void updateRecover() __asm__("cWipeoutControl_updateRecover");
    void updateStuck() __asm__("cWipeoutControl_updateStuck");
    void playWipeoutHitTransitionAnim() __asm__("cWipeoutControl_playWipeoutHitTransitionAnim");
    void playWipeoutAirAnim() __asm__("cWipeoutControl_playWipeoutAirAnim");
    void playWipeoutGroundAnim() __asm__("cWipeoutControl_playWipeoutGroundAnim");
    void playWipeoutAirRecoverAnim() __asm__("cWipeoutControl_playWipeoutAirRecoverAnim");
    void playWipeoutGroundRecoverAnim() __asm__("cWipeoutControl_playWipeoutGroundRecoverAnim");
    void playWipeoutStuckAnim() __asm__("cWipeoutControl_playWipeoutStuckAnim");
    void playWipeoutGroundImpactAnim() __asm__("cWipeoutControl_playWipeoutGroundImpactAnim");
    float chooseTumbleAnimRate() __asm__("cWipeoutControl_chooseTumbleAnimRate");
    void loseFocus() __asm__("cWipeoutControl_loseFocus");
    void writeToReplayFrame(cReplayFramePtr* obj) __asm__("cWipeoutControl_writeToReplayFrame");
    void readFromReplayFrame(cReplayFramePtr* obj) __asm__("cWipeoutControl_readFromReplayFrame");
    void updateGround() __asm__("cWipeoutControl_updateGround");
    void updateAir() __asm__("cWipeoutControl_updateAir");

    // The retail label on the PS2 build only (a class with a virtual base: see cSndPlayOpts in sound/bankmonitor.h).
#if RETAIL_VTABLES
    cWipeoutControl() __asm__("cWipeoutControl_cWipeoutControl");
#else
    cWipeoutControl();
#endif /* RETAIL_VTABLES */
    // ~cWipeoutControl() is implicit (inline) on the PS2 build: cRiderHandler's destructor expands it; retail's
    // out-of-line copy cWipeoutControl__cWipeoutControl is a view in ai/control/handplantcontrol.cpp, where the host
    // defines it (the class's key function there).
#if !RETAIL_VTABLES
    ~cWipeoutControl();
#endif /* !RETAIL_VTABLES */
};

CHECK_OFFSET(cWipeoutControlState, RiderState, 0x00);
CHECK_OFFSET(cWipeoutControlState, pad_04, 0x04);
CHECK_OFFSET(cWipeoutControlState, RiderPrevPose, 0x10);
CHECK_OFFSET(cWipeoutControlState, BoardPrevPose, 0x30);
CHECK_OFFSET(cWipeoutControlState, PrevFramePercent, 0x50);
CHECK_OFFSET(cWipeoutControlState, IsNewImpact, 0x54);
CHECK_OFFSET(cWipeoutControlState, pad_58, 0x58);
CHECK_OFFSET(cWipeoutControlState, LatestImpact, 0x60);
CHECK_OFFSET(cWipeoutControlState, RecoverPercent, 0x70);
CHECK_OFFSET(cWipeoutControlState, pad_74, 0x74);
CHECK_OFFSET(cWipeoutControl, pad_84, 0x84);
CHECK_SIZE(cWipeoutControlState, 0x80);
CHECK_SIZE(cWipeoutControl, 0x90 + sizeof(cRider));
RETAIL_VTABLE_ALIAS("_vt$15cWipeoutControl$6cRider", "cWipeoutControl_cRider_vtbl")
RETAIL_VTABLE_ALIAS("_vt$15cWipeoutControl$13cScriptObject", "cWipeoutControl_cScriptObject_vtbl")
RETAIL_VTABLE_ALIAS("_vt$15cWipeoutControl$15cScriptObjRider", "cRider_cScriptObjRider_vtbl")

// cResetControl (cRiderHandler + 0x350, 0x10 bytes): control state 9 (CS_Reset). Base cResetControlState (0x00-0x08).
struct tResetCmd;

struct cBxReplayFrame;

struct cResetControlState {
    int IsAutoReset;   // 0x00 [O] bool (word); [U] lw; set via handler+0x350 (setIsAutoReset)
    float FadePercent; // 0x04 [O]; [U] float
};

class cResetControl : public cResetControlState, virtual public cRider {
public:
    // 0x08: the virtual-base pointer to the shared cRider (g++ 2.95's _vb$6cRider);
    //      [R] vtable offset-to-top -0x10 (cResetControl_cRider_vtbl)
    char pad_0C[0x4];  // 0x0C

    // Methods bound to their retail symbols by asm labels.
    void gainFocus() __asm__("cResetControl_gainFocus");
    void update(const tResetCmd& cmd) __asm__("cResetControl_update");
    bool shouldTransition() __asm__("cResetControl_shouldTransition");
    void writeToReplayFrame(cReplayFramePtr* obj) __asm__("cResetControl_writeToReplayFrame");
    void readFromReplayFrame(cReplayFramePtr* obj) __asm__("cResetControl_readFromReplayFrame");

    // ~cResetControl() is implicit (inline) on the PS2 build: cRiderHandler's destructor expands it; retail's
    // out-of-line copy cResetControl__cResetControl is a view in ai/control/handplantcontrol.cpp, where the host
    // defines it (the class's key function there).
#if !RETAIL_VTABLES
    ~cResetControl();
#endif /* !RETAIL_VTABLES */
};

CHECK_OFFSET(cResetControlState, IsAutoReset, 0x00);
CHECK_OFFSET(cResetControlState, FadePercent, 0x04);
CHECK_OFFSET(cResetControl, pad_0C, 0x0C);
CHECK_SIZE(cResetControlState, 0x08);
CHECK_SIZE(cResetControl, 0x10 + sizeof(cRider));
RETAIL_VTABLE_ALIAS("_vt$13cResetControl$6cRider", "cResetControl_cRider_vtbl")
RETAIL_VTABLE_ALIAS("_vt$13cResetControl$13cScriptObject", "cResetControl_cScriptObject_vtbl")
RETAIL_VTABLE_ALIAS("_vt$13cResetControl$15cScriptObjRider", "cRider_cScriptObjRider_vtbl")

// cFinishLineControl (cRiderHandler + 0x360, 0x10 bytes): control state 10 (CS_FinishLine). Base
// cFinishLineControlState (0x00-0x04).
struct tFinishLineCmd;

struct cBxReplayFrame;

struct cFinishLineControlState {
    // [O] On Tour's enum cFinishLineControlState::eFinishState, names and values. [U] update brakes in 0, plays the
    // stance anim in 1, the reaction in 2 and holds in 3 (cFinishLineControl_update).
    enum eFinishState { kFINISH_Brake = 0, kFINISH_IntoStance = 1, kFINISH_Reaction = 2, kFINISH_Done = 3 };

    int FinishState;  // 0x00 [O] eFinishState (kFINISH_Brake 0, kFINISH_IntoStance 1, kFINISH_Reaction 2,
                      //      kFINISH_Done 3); [U] lw/sw
};

class cFinishLineControl : public cFinishLineControlState, virtual public cRider {
public:
    // 0x04: the virtual-base pointer to the shared cRider (g++ 2.95's _vb$6cRider);
    //      [R] vtable offset-to-top -0x10 (cFinishLineControl_cRider_vtbl)
    char pad_08[0x8]; // 0x08

    // Methods bound to their retail symbols by asm labels.
    void gainFocus() __asm__("cFinishLineControl_gainFocus");
    void update(const tFinishLineCmd& cmd) __asm__("cFinishLineControl_update");
    void writeToReplayFrame(cReplayFramePtr* obj) __asm__("cFinishLineControl_writeToReplayFrame");
    void readFromReplayFrame(cReplayFramePtr* obj) __asm__("cFinishLineControl_readFromReplayFrame");

    // ~cFinishLineControl() is implicit (inline) on the PS2 build: cRiderHandler's destructor expands it; retail's
    // out-of-line copy cFinishLineControl__cFinishLineControl is a view in ai/control/handplantcontrol.cpp, where the
    // host defines it (the class's key function there).
#if !RETAIL_VTABLES
    ~cFinishLineControl();
#endif /* !RETAIL_VTABLES */
};

CHECK_OFFSET(cFinishLineControlState, FinishState, 0x00);
CHECK_OFFSET(cFinishLineControl, pad_08, 0x08);
CHECK_SIZE(cFinishLineControlState, 0x04);
CHECK_SIZE(cFinishLineControl, 0x10 + sizeof(cRider));
RETAIL_VTABLE_ALIAS("_vt$18cFinishLineControl$6cRider", "cFinishLineControl_cRider_vtbl")
RETAIL_VTABLE_ALIAS("_vt$18cFinishLineControl$13cScriptObject", "cFinishLineControl_cScriptObject_vtbl")
RETAIL_VTABLE_ALIAS("_vt$18cFinishLineControl$15cScriptObjRider", "cRider_cScriptObjRider_vtbl")

// cHandplantControl (cRiderHandler + 0x370, 0x20 bytes): control state 11 (CS_Handplant). Base cHandplantControlState
// (0x00-0x14; On Tour 0x10 with byte bools).
struct tHandplantCmd;

struct cBxReplayFrame;

struct cHandplantControlState {
    // [O] On Tour's enum cHandplantControlState::eHandplantType, names and values (heel side, toe side). [U] it is the
    // second index of the handplant anim table (kHandplantAnim[mode][type]), and update mirrors the balance for kHT_TS.
    enum eHandplantType { kHT_HS = 0, kHT_TS = 1, kHT_Num = 2 };

    float EnterSec;        // 0x00 [O]; [U] float
    float CurBalance;      // 0x04 [O]; [U] float
    int IsMissedHandplant; // 0x08 [O] bool (word); [U] lw/sw
    int IsRailSpline;      // 0x0C [O] bool (word); [U] lw/sw
    int HandplantType;     // 0x10 [O] eHandplantType (kHT_HS 0, kHT_TS 1); [U] lw/sw
};

class cHandplantControl : public cHandplantControlState, virtual public cRider {
public:
    // 0x14: the virtual-base pointer to the shared cRider (g++ 2.95's _vb$6cRider);
    //      [R] vtable offset-to-top -0x20 (cHandplantControl_cRider_vtbl)
    char pad_18[0x8];      // 0x18

    // Methods bound to their retail symbols by asm labels.
    void gainFocus() __asm__("cHandplantControl_gainFocus");
    // [O] init(float enterSec, const tIntersectInfo& ti, bool isToeside)
    void init(float enterSec, tIntersectInfo* intersectInfo, int flag) __asm__("cHandplantControl_init");
    void update(const tHandplantCmd& in) __asm__("cHandplantControl_update");
    void loseFocus() __asm__("cHandplantControl_loseFocus");
    void playHandplantAnim(int mode, int type) __asm__("cHandplantControl_playHandplantAnim");
    void writeToReplayFrame(cReplayFramePtr* obj) __asm__("cHandplantControl_writeToReplayFrame");
    void readFromReplayFrame(cReplayFramePtr* obj) __asm__("cHandplantControl_readFromReplayFrame");

    // ~cHandplantControl() is implicit (inline) on the PS2 build: cRiderHandler's destructor expands it; retail's
    // out-of-line copy cHandplantControl__cHandplantControl is a view in ai/control/handplantcontrol.cpp, where the
    // host defines it (the class's key function there).
#if !RETAIL_VTABLES
    ~cHandplantControl();
#endif /* !RETAIL_VTABLES */
};

CHECK_OFFSET(cHandplantControlState, EnterSec, 0x00);
CHECK_OFFSET(cHandplantControlState, CurBalance, 0x04);
CHECK_OFFSET(cHandplantControlState, IsMissedHandplant, 0x08);
CHECK_OFFSET(cHandplantControlState, IsRailSpline, 0x0C);
CHECK_OFFSET(cHandplantControlState, HandplantType, 0x10);
CHECK_OFFSET(cHandplantControl, pad_18, 0x18);
CHECK_SIZE(cHandplantControlState, 0x14);
CHECK_SIZE(cHandplantControl, 0x20 + sizeof(cRider));
RETAIL_VTABLE_ALIAS("_vt$17cHandplantControl$6cRider", "cHandplantControl_cRider_vtbl")
RETAIL_VTABLE_ALIAS("_vt$17cHandplantControl$13cScriptObject", "cHandplantControl_cScriptObject_vtbl")
RETAIL_VTABLE_ALIAS("_vt$17cHandplantControl$15cScriptObjRider", "cRider_cScriptObjRider_vtbl")

// One entry of the handplant anim table kHandplantAnim (On Tour struct tHandplantAnimInfo, size 0x8). Retail's table
// is [7][2] (0x70 bytes of .rodata), indexed [the rider's HandplantMode][HandplantType] (mode * 0x10 + type * 8);
// On Tour's is const tHandplantAnimInfo[2][7].
struct tHandplantAnimInfo {
    int TypeAnim;          // 0x0 [O] tAIAnimID; [U] cHandplantControl_gainFocus times it, playHandplantAnim plays it
    int IsRotate180;       // 0x4 [O] bool (a word: lw); [U] playHandplantAnim turns the rider round first when set
};

CHECK_OFFSET(tHandplantAnimInfo, TypeAnim, 0x0);
CHECK_OFFSET(tHandplantAnimInfo, IsRotate180, 0x4);
CHECK_SIZE(tHandplantAnimInfo, 0x8);

// cUberGrindControl (cRiderHandler + 0x390, 0x10 bytes): control state 12 (CS_UberGrind). Base cUberGrindControlState
// (0x00-0x08).
struct tUberGrindCmd;

struct cBxReplayFrame;

struct cUberGrindControlState {
    // [O] On Tour's enum cUberGrindControlState::eGrindState, names and values. [U] update (cUberGrindControl_update).
    enum eGrindState { kGS_Locked = 0, kGS_Hold = 1, kGS_Over = 2 };

    int GrindState;   // 0x00 [O] eGrindState (kGS_Locked 0, kGS_Hold 1, kGS_Over 2); [U] lw/sw
    int CurrentGrind; // 0x04 [O]; [U] lw; read/written via handler+0x394 (get/setCurrentGrind)
};

class cUberGrindControl : public cUberGrindControlState, virtual public cRider {
public:
    // 0x08: the virtual-base pointer to the shared cRider (g++ 2.95's _vb$6cRider);
    //      [R] vtable offset-to-top -0x10 (cUberGrindControl_cRider_vtbl)
    char pad_0C[0x4]; // 0x0C

    // Methods bound to their retail symbols by asm labels.
    void update(const tUberGrindCmd& in) __asm__("cUberGrindControl_update");
    void writeToReplayFrame(cReplayFramePtr* obj) __asm__("cUberGrindControl_writeToReplayFrame");
    void readFromReplayFrame(cReplayFramePtr* obj) __asm__("cUberGrindControl_readFromReplayFrame");
    void gainFocus() __asm__("cUberGrindControl_gainFocus");

    // ~cUberGrindControl() is implicit (inline) on the PS2 build: cRiderHandler's destructor expands it; retail's
    // out-of-line copy cUberGrindControl__cUberGrindControl is a view in ai/control/handplantcontrol.cpp, where the
    // host defines it (the class's key function there).
#if !RETAIL_VTABLES
    ~cUberGrindControl();
#endif /* !RETAIL_VTABLES */
};

CHECK_OFFSET(cUberGrindControlState, GrindState, 0x00);
CHECK_OFFSET(cUberGrindControlState, CurrentGrind, 0x04);
CHECK_OFFSET(cUberGrindControl, pad_0C, 0x0C);
CHECK_SIZE(cUberGrindControlState, 0x08);
CHECK_SIZE(cUberGrindControl, 0x10 + sizeof(cRider));
RETAIL_VTABLE_ALIAS("_vt$17cUberGrindControl$6cRider", "cUberGrindControl_cRider_vtbl")
RETAIL_VTABLE_ALIAS("_vt$17cUberGrindControl$13cScriptObject", "cUberGrindControl_cScriptObject_vtbl")
RETAIL_VTABLE_ALIAS("_vt$17cUberGrindControl$15cScriptObjRider", "cRider_cScriptObjRider_vtbl")

// cVoidControl (cRiderHandler + 0x3A0, 0x10 bytes): control state 13 (CS_Void). No state base.
class cVoidControl : virtual public cRider {
public:
    // 0x00: the virtual-base pointer to the shared cRider (g++ 2.95's _vb$6cRider);
    //      [R] vtable offset-to-top -0x10 (cVoidControl_cRider_vtbl)
    char pad_04[0xC]; // 0x04

    // ~cVoidControl() is implicit (inline) on the PS2 build: cRiderHandler's destructor expands it; retail's
    // out-of-line copy cVoidControl__cVoidControl is a view in ai/control/handplantcontrol.cpp, where the host defines
    // it (the class's key function there).
#if !RETAIL_VTABLES
    ~cVoidControl();
#endif /* !RETAIL_VTABLES */
};

CHECK_OFFSET(cVoidControl, pad_04, 0x04);
CHECK_SIZE(cVoidControl, 0x10 + sizeof(cRider));
RETAIL_VTABLE_ALIAS("_vt$12cVoidControl$6cRider", "cVoidControl_cRider_vtbl")
RETAIL_VTABLE_ALIAS("_vt$12cVoidControl$13cScriptObject", "cVoidControl_cScriptObject_vtbl")
RETAIL_VTABLE_ALIAS("_vt$12cVoidControl$15cScriptObjRider", "cRider_cScriptObjRider_vtbl")

// One board-wake ribbon vertex (On Tour struct tBoardWakeVertex, 0x20: a, r, g, b bytes, u, v, p). Retail's is 0x30 and
// laid out like tBxVertex (render/2drender.h): [U] cPS2GraphicsMan_sendWakeRibbon (under cPS2GraphicsMan_RenderBoardWake) copies each
// one into the VIF packet as a tBxVertex; [R] cBoardWakeFX_cBoardWakeFX allocates one block of 160 (5 rows x 32).
struct tBoardWakeVertex {
    float u;                             // 0x00 [O]; [U] createSeg: the wake length * 0.5 wrapped into -32..32; reset 0
    float v;                             // 0x04 [O]; [U] reset: the row's height factor
                                         //      (0.99 - row * 0.98 / (rows - 1))
    float one;                           // 0x08 (name as tBxVertex::one) [U] reset 1.0 (the Q coordinate)
    int w;                               // 0x0C (name ours; tBxVertex::pad) [U] reset 0 (the texture qword's 4th word)
    int r;                               // 0x10 [O]; [U] createSeg: the ground colour's R * 128
    int g;                               // 0x14 [O]; [U] createSeg: G * 128
    int b;                               // 0x18 [O]; [U] createSeg: B * 128
    int a;                               // 0x1C [O]; [U] fillCurrentSeg: the wake parameters' alpha * 128
    t4Vector p;                          // 0x20 [O]; [U] fillCurrentSeg sets the head entry's position;
                                         //      update drifts it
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
// Members: [O] On Tour's cBoardWakeFX (same order; retail has 5 vertex rows where On Tour has 4, so mWakeVerts and
// mPreCalculatedGravityMultiplier have 5 entries and the members after them sit 8 bytes higher until mLastWakePos;
// retail has no mWorldOffset). [P] the preview's IsWakeActive / GetChunkySprayVelocity and its asserts
// "mWakeLineSegs %d kMaxWakeLineSegs %d" / "mWakeMaxNumLines %d kMaxWakeNumLines %d" (d:/ssx/code/source/visualfx/
// boardwakefx.cpp). [U] cBoardWakeFX_reset, cBoardWakeFX_update, cBoardWakeFX_fillCurrentSeg, cBoardWakeFX_createSeg.
// One wake line of cBoardWakeFX (On Tour struct tWakeLine, 0x60 with mVel[4]; retail 0x70 with five rows, like
// mWakeVerts[5]). [R] cBoardWakeFX_cBoardWakeFX: operator new[](32 x 0x70, "WakeLines_cBoardWakeFX"); [P] the preview's
// GetChunkySprayVelocity__12cBoardWakeFX steps mWakeLines by 0x70 and returns mVel[mWakeLineSegs - 1] (retail
// cBoardWakeFX_GetChunkySprayVelocity); [U] cBoardWakeFX_fillCurrentSeg fills one, cBoardWakeFX_update ages and drifts them.
struct tWakeLine {
    t4Vector mVel[5];                    // 0x00 [O] mVel[4] (retail 5 rows); [P] GetChunkySprayVelocity returns row
                                         //      mWakeLineSegs - 1; [U] fillCurrentSeg: row i = (side * t * t * 0.75 + up
                                         //      * t) * the wake speed
    t4Vector mAngleCorrection;           // 0x50 [O] (On Tour 0x40, after mVel); [U] fillCurrentSeg: 0.85 * (mVelocity
                                         //      - forward * |mVelocity|); update drifts the line by it, fading with age
    float mExtraInitalVelocityFactor;    // 0x60 [O] (EA's spelling; On Tour 0x50); [U] fillCurrentSeg stores its last
                                         //      argument ([O] fillCurrentSeg(..., float extraInitialVelocity)); update
                                         //      scales a young line's growth by it
    float mAge;                          // 0x64 [O] (On Tour 0x54); [U] fillCurrentSeg zeroes it; update adds 1/60 a
                                         //      frame and drops the line once it passes mWakeLife
    char unk_068[0x8];                   // 0x68 padding to the 16-aligned size
};

CHECK_OFFSET(tWakeLine, mVel, 0x00);
CHECK_OFFSET(tWakeLine, mAngleCorrection, 0x50);
CHECK_OFFSET(tWakeLine, mExtraInitalVelocityFactor, 0x60);
CHECK_OFFSET(tWakeLine, mAge, 0x64);
CHECK_OFFSET(tWakeLine, unk_068, 0x68);
CHECK_SIZE(tWakeLine, 0x70);

class cBoardWakeFX : virtual public cRider {
public:
    // 0x00: the virtual-base pointer to the shared cRider (g++ 2.95's _vb$6cRider);
    //      [R] cBoardWakeFX_cBoardWakeFX
    int mNumWakeLines;                        // 0x04 [O]; [P] IsWakeActive (preview lw 0x4, > 0); [U] reset 0, createSeg
                                              //      counts it up to mWakeMaxNumLines, update cuts it at the first dead line
    int mCurrentWakeLine;                     // 0x08 [O]; [P] GetChunkySprayVelocity (preview lw 0x8, x 0x70); [U] reset 0,
                                              //      createSeg moves it back one place in the ring, update walks from it
    tWakeLine* mWakeLines;                    // 0x0C [O]; [P] GetChunkySprayVelocity (preview lw 0xC); [R] ctor operator
                                              //      new[](32 x 0x70, "WakeLines_cBoardWakeFX"); dtor frees it
    tBoardWakeVertex* mWakeVerts[5];          // 0x10 [O] (On Tour [4]); [R] ctor: one "WakeVerts_cBoardWakeFX" block of
                                              //      160 x 0x30, row i = row 0 + i * 32; dtor frees row 0; [U] reset, update
    float mPreCalculatedGravityMultiplier[5]; // 0x24 [O] (On Tour [4] at 0x20); [U] reset: row i = i / (mWakeLineSegs - 1)
                                              //      * -25; update adds row j's to its points' z each frame
    float mWakeRandomnessSeed;                // 0x38 [O] (On Tour 0x30); [U] reset 0; createSeg advances it by 1/30 (wraps
                                              //      at 4); fillCurrentSeg feeds it to perlinNoise
    int mWasSpraying;                         // 0x3C [O] bool (On Tour 0x34; a word in retail); [U] reset 0; update sets 1
                                              //      when a wake starts, 0 when it ends
    int mWakeLength;                          // 0x40 [O] (On Tour 0x38); [U] reset / update (wake start) 0; createSeg
                                              //      gives the new segment u = mWakeLength * 0.5, then increments it
    char pad_44[0xC];                         // 0x44 (mLastWakePos is 16-aligned)
    t4Vector mLastWakePos;                    // 0x50 [O] (On Tour 0x40; retail drops On Tour's mWorldOffset); [U] update:
                                              //      the wake start / last createSeg position (a new segment every 50 units)
    cWakeParams mWakeParams;                  // 0x60 [O]; [U] reset cWakeParams_Clear (this + 0x60); update blends it;
                                              //      fillCurrentSeg builds the ribbon from it (visualfx/boardwakefx.h)
    tARGB mGroundColour;                      // 0xA0 [O]; [U] reset white; createSeg the surface colour doubled, clamped
    int mLeanPositive;                        // 0xB0 [O] bool (a word in retail); [U] update: = (0 < lean) when the wake
                                              //      starts; the wake stops when the lean changes side
    int mWakeLineSegs;                        // 0xB4 [O]; [P] assert "mWakeLineSegs %d kMaxWakeLineSegs %d" and
                                              //      GetChunkySprayVelocity (lw 0xB4); [R] ctor -1; [U] reset 5 (a rider
                                              //      with a view) / 4: the rows used
    int mWakeMaxNumLines;                     // 0xB8 [O]; [P] assert "mWakeMaxNumLines %d kMaxWakeNumLines %d"; [U] reset
                                              //      32 / 22; update / createSeg: the ring size
    float mWakeLife;                          // 0xBC [O]; [U] reset 1.25f / 0.8f; update drops lines older than it

    // Methods bound to their retail symbols by asm labels.
    void reset() __asm__("cBoardWakeFX_reset");
    void readFromReplayFrame() __asm__("cBoardWakeFX_readFromReplayFrame");
    void update() __asm__("cBoardWakeFX_update");
    void render() __asm__("cBoardWakeFX_render");
    void fillCurrentSeg(const t4Vector& pos, const t4Vector& forward, float width)
        __asm__("cBoardWakeFX_fillCurrentSeg");
    void createSeg() __asm__("cBoardWakeFX_createSeg");
    bool IsWakeActive() __asm__("cBoardWakeFX_IsWakeActive");

    // The retail label on the PS2 build only (a class with a virtual base: see cSndPlayOpts in sound/bankmonitor.h).
#if RETAIL_VTABLES
    cBoardWakeFX() __asm__("cBoardWakeFX_cBoardWakeFX");
#else
    cBoardWakeFX();
#endif /* RETAIL_VTABLES */
    ~cBoardWakeFX();
    static void writeToReplayFrame() __asm__("cBoardWakeFX_writeToReplayFrame");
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
// Members: [O] On Tour's cBoardSparkFX (same order and, up to mSparkEmitter, the same offsets; retail keeps the three
// flash sprites as 3 positions + 3 sizes instead of On Tour's tSpriteBasic mFlashSprites[3], its bools are words and
// its sDrawState is 0x14 bytes). [R] the ctor's allocation tags ("mEmitter", "mEmitterData" are the member names).
// [U] the unit's views (cBoardSparkFX_reset, cBoardSparkFX_update, cBoardSparkFX_render).
class cBoardSparkFX : virtual public cRider {
public:
    // 0x00: the virtual-base pointer to the shared cRider (g++ 2.95's _vb$6cRider);
    //      [R] cBoardSparkFX_cBoardSparkFX
    char pad_04[0xC];                   // 0x04 (mFlashBasePosition is 16-aligned)
    t4Vector mFlashBasePosition;        // 0x10 [O]; [U] reset t4vect_Origin; update = board position + velocity * 0.01,
                                        //      the flash sprites are scattered +-4 around it
    cDynamicColourEmitter* mEmitter;    // 0x20 [O]; [R] ctor cDynamicColourEmitter_cDynamicColourEmitter(cMemMan_alloc(
                                        //      0x210, "mEmitter")); [U] update (cDynamicColourEmitter_update), render
    tParticleData* mEmitterData;        // 0x24 [O]; [R] cMemMan_alloc(0xD8, "mEmitterData"), filled by the ctor; [U]
                                        //      update hands it to mEmitter's setupEmitter (vtable slot 3)
    tParticleEmitter* mSparkEmitter;    // 0x28 [O]; [R] tParticleEmitter_tParticleEmitter(cMemMan_alloc(0x150, "Board
                                        //      Spark Emitter")); [U] update steps / colours it; render draws it (graphics
                                        //      vtable slot 82)
    char unk_02C[0x40];                 // 0x2C 0x30: the flash sprites' positions (t4Vector[3]), 0x60: their sizes
                                        //      (float[3]) (update / render); no name: On Tour's tSpriteBasic
                                        //      mFlashSprites[3] (pos, size, color) is laid out differently
    int mSetupEmitters;                 // 0x6C [O] bool (a word in retail); [R] ctor 1; [U] update: when set, re-runs
                                        //      mEmitter's setupEmitter with mEmitterData
    int mRenderSparks;                  // 0x70 [O] bool (word); [U] reset 0; update sets it on a glowing surface above
                                        //      ~278 speed; render draws mSparkEmitter with mSparkDrawState
    int mRenderSparkFlash;              // 0x74 [O] bool (word); [U] reset 0; update sets it while rail sliding; render
                                        //      draws the 3 flash sprites with mSparkFlashDrawState
    int mRenderChunks;                  // 0x78 [O] bool (word); [U] reset 0; update: throw grit through mEmitter
    sDrawState mSparkDrawState;         // 0x7C [O]; [U] reset: sDrawState_s_defaultDrawState + additive bits, effect
                                        //      texture 22; render pushes it
    sDrawState mSparkFlashDrawState;    // 0x90 [O]; [U] reset (the second state, word 0 |= 0xC); render pushes it
    char pad_A4[0xC];                   // 0xA4 (the part is 16-byte aligned)

    // Methods bound to their retail symbols by asm labels.
    void update() __asm__("cBoardSparkFX_update");
    void reset() __asm__("cBoardSparkFX_reset");
    void readFromReplayFrame() __asm__("cBoardSparkFX_readFromReplayFrame");
    void render() __asm__("cBoardSparkFX_render");

    // The retail label on the PS2 build only (a class with a virtual base: see cSndPlayOpts in sound/bankmonitor.h).
#if RETAIL_VTABLES
    cBoardSparkFX() __asm__("cBoardSparkFX_cBoardSparkFX");
#else
    cBoardSparkFX();
#endif /* RETAIL_VTABLES */
    ~cBoardSparkFX();
    static void writeToReplayFrame() __asm__("cBoardSparkFX_writeToReplayFrame");
};

CHECK_OFFSET(cBoardSparkFX, pad_04, 0x04);
CHECK_OFFSET(cBoardSparkFX, mFlashBasePosition, 0x10);
CHECK_OFFSET(cBoardSparkFX, mEmitter, 0x20);
CHECK_OFFSET(cBoardSparkFX, mEmitterData, 0x24);
CHECK_OFFSET(cBoardSparkFX, mSparkEmitter, 0x28);
CHECK_OFFSET(cBoardSparkFX, unk_02C, 0x2C);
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
// + 0xF0); vtable cBoardTrailFX$6cRider cBoardTrailFX_cRider_vtbl.
// Members: On Tour class cBoardTrailFX (0x110) in the same order. Retail has the virtual-base pointer first (so the
// first four members sit 4 bytes later) and lacks On Tour's m_L2WOffset and the three index-buffer pointer pairs
// (0x24 bytes), so from CurSliceCap on every member sits 0x20 bytes before On Tour's. Placed by [U]
// cBoardTrailFX_reset (State = 2 eBTSNormal, BufLen / BufHead / CurAlpha / CurDepth / CurHeight / LightSide = 0,
// LastCen = t4vect_Origin, LastVel / LastSide = t4vect_Zero, Left/RightRandWidth = 1.0, DelaySampling = 0),
// cBoardTrailFX_initialize (CurSliceCap = 0, SliceCaps[] = -1, BufVerts[0..5] = new [324] "BoardTrailVertices"),
// cBoardTrailFX_update and cBoardTrailFX_shouldSample (the views sBoardTrailFXView, sBTrail_8938, sBTrail_86F0).
class cBoardTrailFX : virtual public cRider {
public:
    // 0x00: the virtual-base pointer to the shared cRider (g++ 2.95's _vb$6cRider);
    //      [R] cBoardTrailFX_initialize
    float LeftRandWidth;            // 0x04 [O] (0x00); [U] reset 1.0; update: 1 + random spread, scales the inner edge
    float RightRandWidth;           // 0x08 [O] (0x04); [U] reset 1.0; update: the same for the outer edge
    int BufId;                      // 0x0C [O] (0x08); [U] update flips it (1 - BufId)
    tBxVertex* BufVerts[6];         // 0x10 [O] (0x0C; On Tour tColourUVVertex*, the PSP vertex); [R] initialize:
                                    //      new tBxVertex[324] each ("BoardTrailVertices", 0x30 bytes with the
                                    //      empty construction loop); [U] reset rewrites u / v / one of 54 per strip
    int CurSliceCap;                // 0x28 [O] (0x48); [R] initialize 0
    short SliceCaps[48];            // 0x2C [O] (0x4C); [R] initialize fills -1 (from the last)
    int BufHead;                    // 0x8C [O] (0xAC); [U] reset 0; update: the ring-buffer head
    int BufLen;                     // 0x90 [O] (0xB0); [U] reset 0; update counts up to the segment count
    // State values. [O] On Tour's enum eBoardTrailState, names and values; [U] update closes the trail into eBTSInAir,
    // restarts it in eBTSLand (shouldSample then samples at once) and runs it in eBTSNormal.
    enum eBoardTrailState { eBTSInAir = 0, eBTSLand = 1, eBTSNormal = 2 };
    int State;                      // 0x94 [O] eBoardTrailState (0xB4): 0 eBTSInAir, 1 eBTSLand, 2 eBTSNormal;
                                    //      [U] reset 2; update / shouldSample test 0 and 1
    float CurAlpha;                 // 0x98 [O] (0xB8); [U] reset 0
    float CurDepth;                 // 0x9C [O] (0xBC); [U] reset 0; update: CurHeight = a - CurDepth * b
    float CurHeight;                // 0xA0 [O] (0xC0); [U] reset 0; update scales the rider's up vector by it
    float LightSide;                // 0xA4 [O] (0xC4); [U] reset 0
    char unk_0A8[0x8];              // 0xA8 padding to the 16-byte aligned LastCen (On Tour 0xC8 likewise)
    t4Vector LastCen;               // 0xB0 [O] (0xD0); [U] reset t4vect_Origin; shouldSample: distance from it
    t4Vector LastVel;               // 0xC0 [O] (0xE0); [U] reset t4vect_Zero; update: the last direction
    t4Vector LastSide;              // 0xD0 [O] (0xF0); [U] reset t4vect_Zero; update: the last side vector
    int DelaySampling;              // 0xE0 [O] (0x100); [U] reset 0; shouldSample counts it down, sets 2 on landing
    char unk_0E4[0xC];              // 0xE4 tail padding to 0xF0 (On Tour 0x104 likewise)

    // Methods bound to their retail symbols by asm labels.
    void update() __asm__("cBoardTrailFX_update");
    void reset() __asm__("cBoardTrailFX_reset");
    void readFromReplayFrame() __asm__("cBoardTrailFX_readFromReplayFrame");
    bool shouldSample(float dirDot) __asm__("cBoardTrailFX_shouldSample");
    bool shouldPlow() __asm__("cBoardTrailFX_shouldPlow");
    void render() __asm__("cBoardTrailFX_render");

    // The retail label on the PS2 build only (a class with a virtual base: see cSndPlayOpts in sound/bankmonitor.h).
#if RETAIL_VTABLES
    cBoardTrailFX() __asm__("cBoardTrailFX_initialize");
#else
    cBoardTrailFX();
#endif /* RETAIL_VTABLES */
    ~cBoardTrailFX();
    static void writeToReplayFrame() __asm__("cBoardTrailFX_writeToReplayFrame");

    static float groundOffset __asm__("cBoardTrailFX_groundOffset");
    static float minStepLength __asm__("cBoardTrailFX_minStepLength");
};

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
// On Tour's tSpeedBoostTrailSeg (0x30 there: t4Vector ends); retail 0x1C: [U] cSpeedBoostFX_UpdateSpeedBoostTrail
// stores the two ends as 3-float values (t3Vector) at +0x4 / +0x10, the ctor's 30-entry loop strides 0x1C.
struct tSpeedBoostTrailSeg {
    float mLength;   // 0x00 [O]; [U] UpdateSpeedBoostTrail: the distance from the previous sample (summed into
                     //      mSpeedBoostTrailCurrentLength)
    t3Vector mLeft;  // 0x04 [O] (On Tour t4Vector at 0x10); [U] UpdateSpeedBoostTrail: the first ground-projected corner
    t3Vector mRight; // 0x10 [O] (On Tour t4Vector at 0x20); [U] the second corner
};

CHECK_OFFSET(tSpeedBoostTrailSeg, mLength, 0x00);
CHECK_OFFSET(tSpeedBoostTrailSeg, mLeft, 0x04);
CHECK_OFFSET(tSpeedBoostTrailSeg, mRight, 0x10);
CHECK_SIZE(tSpeedBoostTrailSeg, 0x1C);

// On Tour's tSpeedBoostStreamerSeg (0x20, same in retail): one streamer ribbon step.
struct tSpeedBoostStreamerSeg {
    t4Vector l; // 0x00 [O]; [U] cSpeedBoostFX_update, cSpeedBoostFX_render
    t4Vector r; // 0x10 [O]; [U] cSpeedBoostFX_update, cSpeedBoostFX_render
};

CHECK_OFFSET(tSpeedBoostStreamerSeg, l, 0x00);
CHECK_OFFSET(tSpeedBoostStreamerSeg, r, 0x10);
CHECK_SIZE(tSpeedBoostStreamerSeg, 0x20);

// Members: [O] On Tour's cSpeedBoostFX (same order; On Tour has no vbptr, so the members up to
// mSpeedBoostTrailCurrentLength sit 4 bytes higher in retail; tSpeedBoostTrailSeg is 0x1C here). [U]
// cSpeedBoostFX_reset, cSpeedBoostFX_update, cSpeedBoostFX_UpdateSpeedBoostTrail, cSpeedBoostFX_render.
class cSpeedBoostFX : virtual public cRider {
public:
    // 0x000: the virtual-base pointer to the shared cRider (g++ 2.95's _vb$6cRider);
    //      [R] cSpeedBoostFX_cSpeedBoostFX
    float mTrailLength;                      // 0x004 [O] (On Tour 0x0); [U] update: (boost * 400 + 400) * speed / 3333,
                                             //       else * 0.95; UpdateSpeedBoostTrail trims the trail to it
    float mAlpha;                            // 0x008 [O]; [U] reset 0; update 1.0 while boosting, else * 0.95; render
    float mWidth;                            // 0x00C [O]; [U] reset 0; update boost * 9 + 6 (50 at uber level 11), else
                                             //       * 0.95; render
    float mVOffset;                          // 0x010 [O]; [U] reset 0; update scrolls it with the speed (wraps 0..1);
                                             //       render: the texture v
    // mSpeedBoostTrail's length (name ours). [R] the ctor's 30-entry placement loop; [U] UpdateSpeedBoostTrail wraps
    // mSpeedBoostTrailCurrentSeg at it and stops adding segments there.
    enum { kMaxTrailSegs = 30 };
    int mSpeedBoostTrailNumSegs;             // 0x014 [O]; [U] reset 0; UpdateSpeedBoostTrail counts up to 30; update
                                             //       clears it on landing
    float mSpeedBoostTrailCurrentLength;     // 0x018 [O]; [U] reset 0; UpdateSpeedBoostTrail: the summed mLength
    char pad_01C[0x4];                       // 0x01C (t4Vector alignment)
    t4Vector mSpeedBoostTrailLastPos;        // 0x020 [O]; [U] UpdateSpeedBoostTrail: the previous sample's position
    int mSpeedBoostTrailCurrentSeg;          // 0x030 [O]; [U] reset 0; UpdateSpeedBoostTrail: the ring head (mod 30)
    char pad_034[0xC];                       // 0x034 (t4Vector alignment)
    t4Vector mLastSide;                      // 0x040 [O]; [U] reset (1, 0, 0, 1); UpdateSpeedBoostTrail keeps the side
                                             //       axis facing it and stores it back
    tSpeedBoostTrailSeg mSpeedBoostTrail[30]; // 0x050 [O]; [R] ctor's 30-entry placement loop; [U] UpdateSpeedBoostTrail
    int mCurrentTexture;                     // 0x398 [O]; [U] reset 57; update 57..61 by the uber level / boost
    int mStreamBufHead;                      // 0x39C [O]; [U] reset 0; update: the streamer ring head (mod 20)
    int mStreamBufLen;                       // 0x3A0 [O]; [U] reset 0; update counts up to mMaxStreamerSegments while
                                             //       boosting, clears it on landing
    int mMaxStreamerSegments;                // 0x3A4 [O]; [U] reset 20 for a rider with a view, else 18
    int mWasInAir;                           // 0x3A8 [O] bool (a word in retail); [U] reset 0; update stores
                                             //       (motion state == MS_Air)
    tSpeedBoostStreamerSeg* mStreamBuf;      // 0x3AC [O]; [R] ctor operator new[](20 x 0x20, "cSpeedBoostStreamerFX");
                                             //       dtor frees it; [U] update, render

    // Methods bound to their retail symbols by asm labels.
    void reset() __asm__("cSpeedBoostFX_reset");
    void readFromReplayFrame() __asm__("cSpeedBoostFX_readFromReplayFrame");
    void update() __asm__("cSpeedBoostFX_update");
    void UpdateSpeedBoostTrail() __asm__("cSpeedBoostFX_UpdateSpeedBoostTrail");
    void render() __asm__("cSpeedBoostFX_render");

    // The retail label on the PS2 build only (a class with a virtual base: see cSndPlayOpts in sound/bankmonitor.h).
#if RETAIL_VTABLES
    cSpeedBoostFX() __asm__("cSpeedBoostFX_cSpeedBoostFX");
#else
    cSpeedBoostFX();
#endif /* RETAIL_VTABLES */
    ~cSpeedBoostFX();
    static void writeToReplayFrame() __asm__("cSpeedBoostFX_writeToReplayFrame");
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

// cTrickBoostFX (cRiderHandler + 0x9C0, 0x110 bytes): FX part; ctor cTrickBoostFX_cTrickBoostFX (in charge: cRider at this + 0x110);
// vtable cTrickBoostFX$6cRider cTrickBoostFX_cRider_vtbl.
// Members: [O] On Tour's cTrickBoostFX (same order; no vbptr there, so retail's members sit 4 bytes higher, and 0x10
// higher from the 16-aligned mPositionBuffer on). [U] cTrickBoostFX_reset__FPv and the views of cTrickBoostFX_update /
// cTrickBoostFX_render (sTrail_2EADD0).
class cTrickBoostFX : virtual public cRider {
public:
    // 0x000: the virtual-base pointer to the shared cRider (g++ 2.95's _vb$6cRider);
    //      [R] cTrickBoostFX_cTrickBoostFX
    char unk_004[0x8];              // 0x004 On Tour's mAttachedLeftSparkleID / mAttachedRightSparkleID would sit here;
                                    //       no retail access
    int mNumActiveBlurBuffers;      // 0x00C [O] (On Tour 0x8); [U] reset 0; update: in the air min(n + 1, 3), else 0;
                                    //       render needs 2 or more
    int mCurrentBlurBuffer;         // 0x010 [O] (On Tour 0xC); [U] reset 0; update (n + 2) % 3; render walks from it
    char pad_014[0xC];              // 0x014 (t4Vector alignment)
    t4Vector mPositionBuffer[3][4]; // 0x020 [O] (On Tour declares t4Vector [4][3] at 0x10); [U] update stores the four
                                    //       board-quad corners in buffer mCurrentBlurBuffer; render draws strips through them
    t4Vector mConnectVertLeft;      // 0x0E0 [O] (On Tour 0xD0); [U] update: board position - side * 12; render
    t4Vector mConnectVertRight;     // 0x0F0 [O] (On Tour 0xE0); [U] update: board position + side * 12; render
    char unk_100[0x10];             // 0x100 On Tour's mVOffset (0xF0) by order; no retail access seen

    // Methods bound to their retail symbols by asm labels.
    void reset() __asm__("cTrickBoostFX_reset__FPv");
    void readFromReplayFrame() __asm__("cTrickBoostFX_readFromReplayFrame");
    void update() __asm__("cTrickBoostFX_update");
    void render() __asm__("cTrickBoostFX_render");

    // The retail label on the PS2 build only (a class with a virtual base: see cSndPlayOpts in sound/bankmonitor.h).
#if RETAIL_VTABLES
    cTrickBoostFX() __asm__("cTrickBoostFX_cTrickBoostFX");
#else
    cTrickBoostFX();
#endif /* RETAIL_VTABLES */
    ~cTrickBoostFX();
    static void writeToReplayFrame() __asm__("cTrickBoostFX_writeToReplayFrame");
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
    t4Vector l; // 0x00 [O]; [U] cAirStreamerFX_update: board point + board axis * 90 (sRsSeg_EF6D0.p0)
    t4Vector r; // 0x10 [O]; [U] cAirStreamerFX_update: board point - board axis * 90 (p1)

    tAirStreamerSeg() {} // [O] tAirStreamerSeg::tAirStreamerSeg(); [R] cAirStreamerFX's ctor keeps the empty
                         //     construction loop of its new tAirStreamerSeg[25]
};

CHECK_OFFSET(tAirStreamerSeg, l, 0x00);
CHECK_OFFSET(tAirStreamerSeg, r, 0x10);
CHECK_SIZE(tAirStreamerSeg, 0x20);

// Members: [O] On Tour's cAirStreamerFX (0x14 there, no vbptr: every member sits 4 bytes higher in retail). [U]
// cAirStreamerFX_reset and the views of cAirStreamerFX_update / cAirStreamerFX_render (sTrail_EF6D0 / sTrail_EF950).
class cAirStreamerFX : virtual public cRider {
public:
    // 0x00: the virtual-base pointer to the shared cRider (g++ 2.95's _vb$6cRider);
    //      [R] cAirStreamerFX_cAirStreamerFX
    tAirStreamerSeg* StreamBuf; // 0x04 [O] (On Tour 0x0); [R] ctor operator new[](25 x 0x20, "cAirStreamerFX"); dtor
                               //      frees it; [U] update writes StreamBuf[StreamBufHead]
    int StreamBufHead;         // 0x08 [O]; [U] reset 0; update (head + 1) % 25 on even AI ticks
    int StreamBufLen;          // 0x0C [O]; [U] reset 0; update counts up to mMaxStreamerSegments in the air, down by 2
                               //      otherwise
    float mVOffset;            // 0x10 [O]; [U] reset 0 (sw $0); update scrolls it by speed / 6000 (wraps 0..1)
    int mMaxStreamerSegments;  // 0x14 [O]; [U] reset 25 for a rider with a view, else 18
    char pad_18[0x8];          // 0x18 (the part is 16-byte aligned)

    // Methods bound to their retail symbols by asm labels.
    void reset() __asm__("cAirStreamerFX_reset");
    void readFromReplayFrame() __asm__("cAirStreamerFX_readFromReplayFrame");
    void update() __asm__("cAirStreamerFX_update");
    void render() __asm__("cAirStreamerFX_render");

    // The retail label on the PS2 build only (a class with a virtual base: see cSndPlayOpts in sound/bankmonitor.h).
#if RETAIL_VTABLES
    cAirStreamerFX() __asm__("cAirStreamerFX_cAirStreamerFX");
#else
    cAirStreamerFX();
#endif /* RETAIL_VTABLES */
    ~cAirStreamerFX();
    static void writeToReplayFrame() __asm__("cAirStreamerFX_writeToReplayFrame");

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

// One viewing player's anger indicator in a cAngerFX (0x2C bytes; [R] cAngerFX_update, cAngerFX_render; the unit's
// view is sAngerSlot_2D4C08).
struct tAngerSlot {
    float level;       // 0x00 the indicator level, moved toward 1 (aggression 2 or more) or 0 each frame
    float colour[4];   // 0x04 the aggression colour; the first float (drawn as the alpha) becomes level * 0.8
    float glowA;       // 0x14 glow scales: the level times the pulse tables
    float glowB;       // 0x18
    int aggression;    // 0x1C the aggression between the two riders (cBEAggressionInterface_getAggression)
    int pulse[3];      // 0x20 the three pulse counters (mod 41, 31 and 24)
};

CHECK_SIZE(tAngerSlot, 0x2C);

// cAngerFX (cRiderHandler + 0xAF0, 0x10 bytes): FX part; ctor cAngerFX_cAngerFX (in charge: cRider at this + 0x10);
// vtable cAngerFX$6cRider cAngerFX_cRider_vtbl.
class cAngerFX : virtual public cRider {
public:
    // 0x00: the virtual-base pointer to the shared cRider (g++ 2.95's _vb$6cRider);
    //      [R] cAngerFX_cAngerFX
    enum { kNumSlots = 2 }; // one slot per viewing player
    tAngerSlot* mSlots;     // 0x04 [R] the ctor allocates kNumSlots (tagged "cAngerFX"), clearViewState zeroes them,
                            //      the dtor frees them
    char unk_008[0x8];      // 0x08 not laid out yet (see the unit's local view)

    // Methods bound to their retail symbols by asm labels.
    void update() __asm__("cAngerFX_update");
    void render() __asm__("cAngerFX_render");
    void clearViewState() __asm__("cAngerFX_clearViewState");
    void readFromReplayFrame() __asm__("cAngerFX_readFromReplayFrame");

    // The retail label on the PS2 build only (a class with a virtual base: see cSndPlayOpts in sound/bankmonitor.h).
#if RETAIL_VTABLES
    cAngerFX() __asm__("cAngerFX_cAngerFX");
#else
    cAngerFX();
#endif /* RETAIL_VTABLES */
    ~cAngerFX();
    static void writeToReplayFrame() __asm__("cAngerFX_writeToReplayFrame");

    static float aggression2Colour[4] __asm__("cAngerFX_aggression2Colour");
    static float aggression3Colour[4] __asm__("cAngerFX_aggression3Colour");
    static float aggression4Colour[4] __asm__("cAngerFX_aggression4Colour");
    static float aggressionLowColour[4] __asm__("cAngerFX_aggressionLowColour");
};

CHECK_OFFSET(cAngerFX, mSlots, 0x04);
CHECK_OFFSET(cAngerFX, unk_008, 0x08);
CHECK_SIZE(cAngerFX, 0x10 + sizeof(cRider));
RETAIL_VTABLE_ALIAS("_vt$8cAngerFX$6cRider", "cAngerFX_cRider_vtbl")
RETAIL_VTABLE_ALIAS("_vt$8cAngerFX$13cScriptObject", "cAngerFX_cScriptObject_vtbl")
RETAIL_VTABLE_ALIAS("_vt$8cAngerFX$15cScriptObjRider", "cRider_cScriptObjRider_vtbl")

// cPlayerIndicatorFX (cRiderHandler + 0xB00, 0x40 bytes): FX part; ctor cPlayerIndicatorFX_cPlayerIndicatorFX (in charge: cRider at this +
// 0x40); vtable cPlayerIndicatorFX$6cRider cPlayerIndicatorFX_cRider_vtbl.
// Members from On Tour's DWARF (class cPlayerIndicatorFX : virtual cRider: PulseAng, MinColor, MaxColor, CurColor);
// retail's tARGB is only 4-aligned, so the colours sit at 0x08 / 0x18 / 0x28 (On Tour 0x10 / 0x20 / 0x30).
class cPlayerIndicatorFX : virtual public cRider {
public:
    // 0x00: the virtual-base pointer to the shared cRider (g++ 2.95's _vb$6cRider);
    //      [R] cPlayerIndicatorFX_cPlayerIndicatorFX
    float PulseAng;     // 0x04 [O]; [U] cPlayerIndicatorFX_reset zeroes it; cPlayerIndicatorFX_update advances it and
                        //      blends CurColor between MinColor and MaxColor by it
    tARGB MinColor;     // 0x08 [O]; [U] reset: (0.5, 1, 0, 0)
    tARGB MaxColor;     // 0x18 [O]; [U] reset: (0.7, 1, 0.7, 0.7)
    tARGB CurColor;     // 0x28 [O]; [U] reset copies MinColor; update stores the blend
    char unk_038[0x8];  // 0x38 no retail access seen (the cRider virtual base starts at 0x40)

    // Methods bound to their retail symbols by asm labels.
    void reset() __asm__("cPlayerIndicatorFX_reset");
    void readFromReplayFrame() __asm__("cPlayerIndicatorFX_readFromReplayFrame");
    void update() __asm__("cPlayerIndicatorFX_update");
    void render() __asm__("cPlayerIndicatorFX_render");

    // The retail label on the PS2 build only (a class with a virtual base: see cSndPlayOpts in sound/bankmonitor.h).
#if RETAIL_VTABLES
    cPlayerIndicatorFX() __asm__("cPlayerIndicatorFX_cPlayerIndicatorFX");
#else
    cPlayerIndicatorFX();
#endif /* RETAIL_VTABLES */
    ~cPlayerIndicatorFX();
    static void writeToReplayFrame() __asm__("cPlayerIndicatorFX_writeToReplayFrame");
};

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
struct sSprayParams;  // ours: one spray setting record (visualfx/boardwakefx.cpp)

class cDynamicSprayFX : virtual public cRider {
public:
    // 0x000: the virtual-base pointer to the shared cRider (g++ 2.95's _vb$6cRider);
    //      [R] cDynamicSprayFX_cDynamicSprayFX
    float mShedAmount;                  // 0x004 (name ours) [U] cDynamicSprayFX_reset clears it; cDynamicSprayFX_updateBurst raises it on an
                                        //       impact (at most 2); cDynamicSprayFX_updateBodyShed sheds snow from the body bones while
                                        //       it is positive (alpha = it * 1.5) and lowers it
    float unk_008;                      // 0x008 [R] the ctor stores 50.0 (no reader known)
    int unk_00C;                        // 0x00C [R] the ctor stores 1 (no reader known)
    float mPowderLevel;                 // 0x010 (name ours) [U] cDynamicSprayFX_reset clears it; cDynamicSprayFX_updatePowderTrail moves it towards
                                        //       the surface's SnowBuildupAmount and fades the powder trail with it
    float mHeadPuffAccum;               // 0x014 (name ours) [U] cDynamicSprayFX_updateHeadPuff: grows by 18 to 24 a second while the
                                        //       puffs blink on, each whole unit emits one puff; cleared above speed
                                        //       1111.1
    int mHeadPuffBlink;                 // 0x018 (name ours) [U] cDynamicSprayFX_initHeadPuff sets it; cDynamicSprayFX_updateHeadPuff toggles it every
                                        //       mHeadPuffPeriod (puffs only while it is set)
    float mHeadPuffGlow;                // 0x01C (name ours) [U] cDynamicSprayFX_reset clears it; cDynamicSprayFX_updateHeadPuff steps it towards
                                        //       the anim's target and derives the head puffs' period and alpha from it
    float mHeadPuffTimer;               // 0x020 (name ours) [U] cDynamicSprayFX_initHeadPuff clears it; cDynamicSprayFX_updateHeadPuff counts it up to
                                        //       mHeadPuffPeriod
    float mHeadPuffPeriod;              // 0x024 (name ours) [U] cDynamicSprayFX_initHeadPuff: 0.4 to 0.5 at random; cDynamicSprayFX_updateHeadPuff:
                                        //       0.4 on, 0.4 to 1.0 off (by the glow)
    // Emitter indices (names ours). [U] cDynamicSprayFX_updateBurst throws the slow-down burst from kEmitter_BigBurst on a surface
    // with ImpactLarge above strength 277.8 (it also reports the impact), else from kEmitter_SmallBurst (half the
    // level, a shorter throw).
    enum { kEmitter_BigBurst = 5, kEmitter_SmallBurst = 6 };
    cDynamicColourEmitter* mEmitters;   // 0x028 (name ours) [R] ctor new cDynamicColourEmitter[10]
                                        //       ("DynamicSprayEmitter"), dtor delete[]; [U] cDynamicSprayFX_selectEmittersForLOD sets their
                                        //       m_enabled, cDynamicSprayFX_tuneBurstEmitters re-runs emitters 5 and 6's setupEmitter
    sSprayParams* mSprayData;           // 0x02C (name ours) the 10 spray settings (0xE8 bytes each: a
                                        //       tParticleData and 4 velocity scales; ctor "DynamicSprayData"; local
                                        //       view sSprayParams)
    t4Vector mBoardUp;                  // 0x030 (name ours) [U] cDynamicSprayFX_update: row 1 of the board bone's matrix
                                        //       (across mBoardForward and mBoardSide); cDynamicSprayFX_updateCarveSpray / cDynamicSprayFX_updatePowderTrail
                                        //       spray along it
    t4Vector mBoardSide;                // 0x040 (name ours) [U] cDynamicSprayFX_update: row 2 of the board bone's
                                        //       (mBoneBoardChild) SkelMatrices (cBoardTrailFX_update steps across
                                        //       the board along it); cDynamicSprayFX_scatterEmitPosition scatters the emission point +-10
                                        //       along it
    t4Vector mBoardForward;             // 0x050 (name ours) [U] cDynamicSprayFX_update: row 0 of that matrix (the board's
                                        //       length); cDynamicSprayFX_scatterEmitPosition scatters the emission point along it by the lean
                                        //       side
    int mbReinitEmitters;               // 0x060 (name ours) [U] the ctor sets it; cDynamicSprayFX_update re-initialises the
                                        //       emitters (cDynamicSprayFX_reinitEmitters) while it is set; cDynamicSprayFX_reinitEmitters clears it
    char unk_064[0x10];                 // 0x064
    float mLastSpeed;                   // 0x074 (name ours) [U] cDynamicSprayFX_update: last frame's speed (the slow-down test);
                                        //       cDynamicSprayFX_reset clears it
    int mShedBone;                      // 0x078 (name ours) [U] cDynamicSprayFX_updateBodyShed walks mBoneIndicies with it (wraps at
                                        //       30); cDynamicSprayFX_reset clears it
    int* mBoneIndicies;                 // 0x07C (name ours, the allocation tag's spelling) [R] ctor: a 0x78-byte
                                        //       "BoneIndicies" block (30 ints), dtor frees it; [U] cDynamicSprayFX_lookUpBones fills
                                        //       it with cAnimModel_getBoneSkelIndex results
    int mBoneIndiciesValid;             // 0x080 (name ours) [U] cDynamicSprayFX_lookUpBones sets 1 after filling mBoneIndicies;
                                        //       cDynamicSprayFX_reset clears it; cDynamicSprayFX_update refills the table while 0
    char unk_084[0xC];                  // 0x084
    t4Vector mColour;                   // 0x090 (name ours) [U] cDynamicSprayFX_reset: white; cDynamicSprayFX_update: the rider's render
                                        //       state colour doubled, alpha 1 (the emitters' colour)
    t4Vector mBoardPos;                 // 0x0A0 (name ours) [U] cDynamicSprayFX_update: row 3 of the board bone's matrix (the
                                        //       emitters' source point)
    int mbSprayOn;                      // 0x0B0 (name ours) [U] cDynamicSprayFX_update: 1, cleared in the air, wiping out, on a
                                        //       rail, in control state CS_Reset or in a NIS without board FX; the
                                        //       emitters spray only while it is set
    float mEdgeLean;                    // 0x0B4 (name ours) [U] cDynamicSprayFX_update: -mSlewed[0].cur *
                                        //       (1 - |mSlewed[3].cur|), negated riding fakie; cDynamicSprayFX_updateCarveSpray picks the
                                        //       spray side by its sign
    float mSpeed;                       // 0x0B8 (name ours) [U] cDynamicSprayFX_update: the length of the rider's velocity
    float mAbsSpeed;                    // 0x0BC (name ours) [U] cDynamicSprayFX_update: |mSpeed|; the emitters scale with it
    t4Vector mVelocityDir;              // 0x0C0 (name ours) [U] cDynamicSprayFX_update: the rider's mVelocity normalised
    tSurfData* mpSurfData;              // 0x0D0 (name ours) [U] cDynamicSprayFX_update: the SurfPropCache record of the rider's
                                        //       mSurfaceType; the emitters test its Particle* / Impact* switches
    int mMotionState;                   // 0x0D4 (name ours) [U] cDynamicSprayFX_update: cRider_getMotionState; cDynamicSprayFX_updateBurst /
                                        //       cDynamicSprayFX_updateBodyShed test MS_Wipeout
    char unk_0D8[0x8];                  // 0x0D8
    float mBurstStrength;               // 0x0E0 (name ours) [U] cDynamicSprayFX_recordBurst keeps the strongest burst's strength;
                                        //       cDynamicSprayFX_updateBurst plays it and decays it; cDynamicSprayFX_reset clears it
    char unk_0E4[0xC];                  // 0x0E4
    t4Vector mBurstPos;                 // 0x0F0 (name ours) [U] cDynamicSprayFX_recordBurst stores the burst's point; cDynamicSprayFX_updateBurst
                                        //       sprays from it and reports the impact there
    t4Vector mBurstDir;                 // 0x100 (name ours) [U] cDynamicSprayFX_recordBurst: the burst's direction (surface normal)
    int mBurstSurface;                  // 0x110 (name ours) [U] cDynamicSprayFX_recordBurst: the burst's surface type
    int mbBurstIsSlowdown;              // 0x114 (name ours) [U] cDynamicSprayFX_recordBurst: 1 for a slow-down spray, 0 for an
                                        //       impact; cDynamicSprayFX_updateBurst throws an impact's spray harder
    char unk_118[0x8];                  // 0x118
    float mBurstAlpha;                  // 0x120 (name ours) [U] cDynamicSprayFX_reset 0.5; cDynamicSprayFX_updateBurst blends the burst
                                        //       colour's alpha with it
    int mIsPlayer;                      // 0x124 (name ours) [U] cDynamicSprayFX_tuneBurstEmitters: = (rider's
                                        //      mViewIndex >= 0);
                                        //       cDynamicSprayFX_reset re-tunes when it changes; cDynamicSprayFX_selectEmittersForLOD enables the
                                        //       player emitters with it
    int mLOD;                           // 0x128 (name ours) [U] cDynamicSprayFX_selectEmittersForLOD stores the rider's
                                        //      mLOD; cDynamicSprayFX_update
                                        //       re-chooses the emitters when it differs
    float mLeanSide;                    // 0x12C (name ours) [U] cDynamicSprayFX_update: +-1 from PressMode, the anim and
                                        //       IsRidingFakie, else 0; cDynamicSprayFX_reset clears it; cDynamicSprayFX_scatterEmitPosition biases
                                        //       the emission point with it

    // Methods bound to their retail symbols by asm labels.
    void update() __asm__("cDynamicSprayFX_update");
    void render() __asm__("cDynamicSprayFX_render");
    void scatterEmitPosition(t4Vector* out) __asm__("cDynamicSprayFX_scatterEmitPosition");
    void reset() __asm__("cDynamicSprayFX_reset");
    void lookUpBones() __asm__("cDynamicSprayFX_lookUpBones");
    void selectEmittersForLOD() __asm__("cDynamicSprayFX_selectEmittersForLOD");
    void tuneBurstEmitters() __asm__("cDynamicSprayFX_tuneBurstEmitters");
    void reinitEmitters() __asm__("cDynamicSprayFX_reinitEmitters");
    void initHeadPuff() __asm__("cDynamicSprayFX_initHeadPuff");
    void updateBoardSpray() __asm__("cDynamicSprayFX_updateBoardSpray");
    void updateCarveSpray() __asm__("cDynamicSprayFX_updateCarveSpray");
    void updateHeadPuff() __asm__("cDynamicSprayFX_updateHeadPuff");
    void updateBodyShed() __asm__("cDynamicSprayFX_updateBodyShed");
    void updatePowderTrail() __asm__("cDynamicSprayFX_updatePowderTrail");
    void updateSkidSpray() __asm__("cDynamicSprayFX_updateSkidSpray");
    void updateBurst() __asm__("cDynamicSprayFX_updateBurst");
    void recordBurst(t4Vector* pos, t4Vector* dir, int surfaceType, int isSlowdown, float speed)
        __asm__("cDynamicSprayFX_recordBurst");

    // The retail label on the PS2 build only (a class with a virtual base: see cSndPlayOpts in sound/bankmonitor.h).
#if RETAIL_VTABLES
    cDynamicSprayFX() __asm__("cDynamicSprayFX_cDynamicSprayFX");
#else
    cDynamicSprayFX();
#endif /* RETAIL_VTABLES */
    ~cDynamicSprayFX();
    static void writeToReplayFrame() __asm__("cDynamicSprayFX_writeToReplayFrame");
    static void readFromReplayFrame() __asm__("cDynamicSprayFX_readFromReplayFrame");
};

CHECK_OFFSET(cDynamicSprayFX, mShedAmount, 0x004);
CHECK_OFFSET(cDynamicSprayFX, unk_008, 0x008);
CHECK_OFFSET(cDynamicSprayFX, unk_00C, 0x00C);
CHECK_OFFSET(cDynamicSprayFX, mPowderLevel, 0x010);
CHECK_OFFSET(cDynamicSprayFX, mHeadPuffAccum, 0x014);
CHECK_OFFSET(cDynamicSprayFX, mHeadPuffBlink, 0x018);
CHECK_OFFSET(cDynamicSprayFX, mHeadPuffGlow, 0x01C);
CHECK_OFFSET(cDynamicSprayFX, mHeadPuffTimer, 0x020);
CHECK_OFFSET(cDynamicSprayFX, mHeadPuffPeriod, 0x024);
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
    // 0x00: the virtual-base pointer to the shared cRider (g++ 2.95's _vb$6cRider);
    //      [R] cPunchFX_cPunchFX
    char pad_04[0xC];   // 0x04 (mSpritePos is 16-aligned)
    t4Vector mSpritePos[4]; // 0x10 (name ours) [U] cPunchFX_update scatters them around the punching hand;
                            //      cPunchFX_render draws a sprite at each. On Tour keeps the four sprites as
                            //      tSpriteBasic mSprites[4] (pos, size, color); retail has three arrays.
    tARGB mSpriteColour[4]; // 0x50 (name ours) [U] update: opaque greys (A = 1); render passes them to DrawSprite
    float mSpriteSize[4];   // 0x90 (name ours) [U] update: 15 .. 15 + 15 x PunchStrength; render: the square size
    int mActive;        // 0xA0 [O] cPunchFX::mActive (bool, after mSprites[4]); [R] cPunchFX_reset clears it, as On Tour's
                        //      reset does (sb zero,0xD0); [U] cPunchFX_update sets it to rider PunchStrength > 0
    char unk_0A4[0xC];  // 0xA4

    // Methods bound to their retail symbols by asm labels.
    void reset() __asm__("cPunchFX_reset");
    void readFromReplayFrame() __asm__("cPunchFX_readFromReplayFrame");
    void update() __asm__("cPunchFX_update");
    void render() __asm__("cPunchFX_render");

    // The retail label on the PS2 build only (a class with a virtual base: see cSndPlayOpts in sound/bankmonitor.h).
#if RETAIL_VTABLES
    cPunchFX() __asm__("cPunchFX_cPunchFX");
#else
    cPunchFX();
#endif /* RETAIL_VTABLES */
    ~cPunchFX();
    static void writeToReplayFrame() __asm__("cPunchFX_writeToReplayFrame");
};

CHECK_OFFSET(cPunchFX, mSpritePos, 0x10);
CHECK_OFFSET(cPunchFX, mSpriteColour, 0x50);
CHECK_OFFSET(cPunchFX, mSpriteSize, 0x90);
CHECK_OFFSET(cPunchFX, mActive, 0xA0);
CHECK_SIZE(cPunchFX, 0xB0 + sizeof(cRider));
RETAIL_VTABLE_ALIAS("_vt$8cPunchFX$6cRider", "cPunchFX_cRider_vtbl")
RETAIL_VTABLE_ALIAS("_vt$8cPunchFX$13cScriptObject", "cPunchFX_cScriptObject_vtbl")
RETAIL_VTABLE_ALIAS("_vt$8cPunchFX$15cScriptObjRider", "cRider_cScriptObjRider_vtbl")

// cCheatFX (cRiderHandler + 0xD20, 0x10 bytes): FX part, new in retail (no preview vtable); [O] On Tour's last
// cRiderHandler base. ctor cCheatFX::cCheatFX (in charge: cRider at this + 0x10), vtables cCheatFX_cScriptObject_vtbl/cCheatFX_cRider_vtbl.
class cCheatFX : virtual public cRider {
public:
    // 0x00: the virtual-base pointer to the shared cRider (g++ 2.95's _vb$6cRider);
    //      [R] cCheatFX::cCheatFX
    tCheatState m_cheatState; // 0x04 [O]; [R] ctor -> resetStates (cCheatFX_resetStates: memset(this + 4, 0, 4)); [U]
                              //      update/updateState byte fields
    char pad_08[0x8];         // 0x08 On Tour's m_input (0x8) is not in retail: setCheatInput/getInput use
                              //      m_cheatState.m_misc

    // Methods bound to their retail symbols by asm labels.
    void* resetStates() __asm__("cCheatFX_resetStates__FPv");
    void update() __asm__("cCheatFX_update");
    void updateState() __asm__("cCheatFX_updateState");
    // setCheatInput's inputs and the m_misc bits they set (names ours). [U] the callers: cRider::setupBoostWarp sends
    // 0 on a boost press, cRider::checkForPrewind 1 on a jump press, cRider::checkHandplantCollisions 2.
    enum eCheatInput { kCheatInput_Boost = 0, kCheatInput_Jump = 1, kCheatInput_Handplant = 2 };
    enum { kCheatBit_Boost = 0x10, kCheatBit_Jump = 0x20, kCheatBit_Handplant = 0x40 };
    void setCheatInput(int type) __asm__("cCheatFX_setCheatInput");
    void clearInput() __asm__("cCheatFX_clearInput");
    int getInput() __asm__("cCheatFX_getInput");
    void reset() __asm__("cCheatFX_reset__FPv");
    void render() __asm__("cCheatFX_render__FPv");
    void writeToReplayFrame(cReplayFramePtr* stream) __asm__("cCheatFX_writeToReplayFrame");
    void readFromReplayFrame(cReplayFramePtr* stream) __asm__("cCheatFX_readFromReplayFrame");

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
    int MotionState;                        // 0xDE0 [P] _getMotionState (preview 0xDA0); [R] cRiderHandler__getMotionState;
                                            //       ctor = MS_Num; [O] eMotionState
    int ControlState;                       // 0xDE4 [P] _getControlState (preview 0xDA4); [R] cRiderHandler__getControlState;
                                            //       ctor = CS_Num; [O] eControlState
    // 0xDE8: the vptr (no part has one, so g++ 2.95 puts it after the members): _vt$13cRiderHandler
    //       (cRiderHandler_vtbl); cPlayer and cComputer store their own here (cPlayer_vtbl, cComputer_vtbl).

    // [R] cRiderHandler_cRiderHandler (ai/computer.cpp); cPlayer and cComputer run it not in charge. The destructor
    // is inline (written out: under `#pragma interface` g++ would call the implicit one out of line): cPlayer's and
    // cComputer's destructors expand it; retail's out-of-line copy cRiderHandler__cRiderHandler is a view in
    // ai/control/handplantcontrol.cpp.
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
    // (cPlayer_getControlCmd, cComputer_getControlCmd), slots 2 and 3 call every part's own writeToReplayFrame /
    // readFromReplayFrame (and reset the FX).
    virtual void getControlCmd(tControlCmd& cmd) = 0;
    virtual void writeToReplayFrame(cReplayFramePtr* data) __asm__("cRiderHandler_writeToReplayFrame");
    virtual void readFromReplayFrame(cReplayFramePtr* data) __asm__("cRiderHandler_readFromReplayFrame");

    // Methods bound to their retail symbols by asm labels.
    void loseMotionState(int a1) __asm__("cRiderHandler_loseMotionState");
    void gainMotionState(int prev) __asm__("cRiderHandler_gainMotionState");
    void stepMotion() __asm__("cRiderHandler_stepMotion");
    void resolveMotion() __asm__("cRiderHandler_resolveMotion");
    void loseControlState(int a1) __asm__("cRiderHandler_loseControlState");
    void gainControlState(int prev) __asm__("cRiderHandler_gainControlState");
    void resetRiderFX() __asm__("cRiderHandler_resetRiderFX");
    void renderRiderFX() __asm__("cRiderHandler_renderRiderFX");
    void updateControl(const tControlCmd& cmd) __asm__("cRiderHandler_updateControl");
    void updateRiderFX() __asm__("cRiderHandler_updateRiderFX");
    void recordSprayBurst(const void* pos, const void* dir, int surfaceType, float x)
        __asm__("cRiderHandler_recordSprayBurst__FPv");
    // The state switches and accessors (the preview's _setMotionState / _getMotionState ... names).
    void _setMotionState(int mstate) __asm__("cRiderHandler__setMotionState");
    void _setControlState(int cstate) __asm__("cRiderHandler__setControlState");
    const char* _getMotionStateName() __asm__("cRiderHandler__getMotionStateName");
    const char* _getControlStateName() const __asm__("cRiderHandler__getControlStateName");
    int _getMotionState() const __asm__("cRiderHandler__getMotionState");
    int _getControlState() const __asm__("cRiderHandler__getControlState");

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

extern "C" void cSpinControl_applyFlipSpinAngle(void* vself, sXf* xf);

#endif /* AI_RIDERHANDLER_H */
