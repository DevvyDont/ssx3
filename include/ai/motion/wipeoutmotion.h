#ifndef AI_MOTION_WIPEOUTMOTION_H
#define AI_MOTION_WIPEOUTMOTION_H
#pragma interface

// cWipeoutMotion: how a rider tumbles (MS_Wipeout), through the air or over the ground, and the board after it has come
// off. cStaticMotion: a rider who stands still (MS_Static).
// Where the names and offsets come from: docs/classes/motions.md.

#include "ai/rider.h"
#include "bx/math3d.h"
#include "layout.h"
#include "vtable.h"
#include "world/worldview.h"    // tBoundBox

struct cReplayFramePtr;

struct cWipeoutMotionState {    // what a replay frame keeps
    enum eWMotionState { kWMS_Ground = 0, kWMS_Air = 1 };

    int WipeoutMotionState;     // 0x00 eWMotionState
    int ForceNaturalAir;        // 0x04 the ground has gone: resolve switches to kWMS_Air
    char pad_08[0x8];
    t4Vector BoardVelocity;     // 0x10 of the lost board (cRider::mUseRootPoseOverride)
    t4Vector BoardAngVelocity;  // 0x20
    t4Vector RiderAngVelocity;  // 0x30
};

class cWipeoutMotion : public cWipeoutMotionState, virtual public cRider {
public:
    cRiderSphereTree* BoardSphereTree;  // 0x44 the lost board's collision spheres
    char pad_48[0x8];
    tBoundBox BoardIntersectBox;        // 0x50 and the box around them

    // The retail label on the PS2 build only (a class with a virtual base: see cSndPlayOpts in sound/bankmonitor.h).
#if RETAIL_VTABLES
    cWipeoutMotion() __asm__("cWipeoutMotion_cWipeoutMotion");
#else
    cWipeoutMotion();
#endif
    ~cWipeoutMotion();

    void gainFocus(eMotionState prev) __asm__("cWipeoutMotion_gainFocus");
    void step() __asm__("cWipeoutMotion_step");
    void resolve() __asm__("cWipeoutMotion_resolve");
    void loseFocus(eMotionState next) __asm__("cWipeoutMotion_loseFocus__FPv");

    void throwItem(const t4Vector& initVel, const t4Vector& initAngVel, const tPose& initPose)
        __asm__("cWipeoutMotion_throwItem");
    void throwRider(const t4Vector& initVel, const t4Vector& initAngVel) __asm__("cWipeoutMotion_throwRider");
    void stepThrownBoard() __asm__("cWipeoutMotion_stepThrownBoard");
    void resolveThrownBoard() __asm__("cWipeoutMotion_resolveThrownBoard");
    void updateBoardSphereTree() __asm__("cWipeoutMotion_updateBoardSphereTree");
    void stepAirMotion() __asm__("cWipeoutMotion_stepAirMotion");
    void resolveAirMotion() __asm__("cWipeoutMotion_resolveAirMotion");
    void stepGroundMotion() __asm__("cWipeoutMotion_stepGroundMotion");
    void resolveGroundMotion() __asm__("cWipeoutMotion_resolveGroundMotion");
    float intersectGround(tIntersectInfo& ti, const t4Vector& groundNorm) __asm__("cWipeoutMotion_intersectGround");
    void writeToReplayFrame(cReplayFramePtr* data) __asm__("cWipeoutMotion_writeToReplayFrame");
    void readFromReplayFrame(cReplayFramePtr* data) __asm__("cWipeoutMotion_readFromReplayFrame");

    cRiderSphereTree* getBoardSphereTree() __asm__("cWipeoutMotion_getBoardSphereTree");
    int getWipeoutMotionState() __asm__("cWipeoutMotion_getWipeoutMotionState");
    const t4Vector& getRiderAngVel() __asm__("cWipeoutMotion_getRiderAngVel");
};

CHECK_OFFSET(cWipeoutMotionState, BoardVelocity, 0x10);
CHECK_SIZE(cWipeoutMotionState, 0x40);
CHECK_OFFSET(cWipeoutMotion, BoardSphereTree, 0x44);
CHECK_OFFSET(cWipeoutMotion, BoardIntersectBox, 0x50);
CHECK_SIZE(cWipeoutMotion, 0x70 + sizeof(cRider));
RETAIL_VTABLE_ALIAS("_vt$14cWipeoutMotion$6cRider", "cWipeoutMotion_cRider_vtbl")
RETAIL_VTABLE_ALIAS("_vt$14cWipeoutMotion$13cScriptObject", "cWipeoutMotion_cScriptObject_vtbl")
RETAIL_VTABLE_ALIAS("_vt$14cWipeoutMotion$15cScriptObjRider", "cRider_cScriptObjRider_vtbl")

class cStaticMotion : virtual public cRider {
public:
    char pad_04[0xC];

    // Implicit on the PS2, where cRiderHandler's destructor expands it; the host's is in ai/all_in_one_ai_begin.cpp.
#if !RETAIL_VTABLES
    ~cStaticMotion();
#endif

    void step() __asm__("cStaticMotion_step");
    void resolve() __asm__("cStaticMotion_resolve__FPv");
};

CHECK_SIZE(cStaticMotion, 0x10 + sizeof(cRider));
RETAIL_VTABLE_ALIAS("_vt$13cStaticMotion$6cRider", "cStaticMotion_cRider_vtbl")
RETAIL_VTABLE_ALIAS("_vt$13cStaticMotion$13cScriptObject", "cStaticMotion_cScriptObject_vtbl")
RETAIL_VTABLE_ALIAS("_vt$13cStaticMotion$15cScriptObjRider", "cRider_cScriptObjRider_vtbl")

#endif // AI_MOTION_WIPEOUTMOTION_H
