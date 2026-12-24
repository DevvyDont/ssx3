#ifndef AI_MOTION_AIRMOTION_H
#define AI_MOTION_AIRMOTION_H
#pragma interface

// cAirMotion: how a rider flies (MS_Air): along the path cAirPredictor has worked out, turning to the landing it has
// found. resolve lands the rider, or wipes them out.
// Where the names and offsets come from: docs/classes/motions.md.

#include "ai/rider.h"
#include "layout.h"
#include "vtable.h"

struct cReplayFramePtr;

struct cAirMotionState {        // what a replay frame keeps
    int IsLandVelAlign;         // 0x00 the rider also turns along the landing's velocity
};

class cAirMotion : public cAirMotionState, virtual public cRider {
public:
    char pad_08[0x8];

    // Implicit on the PS2, where cRiderHandler's destructor expands it; the host's is in ai/all_in_one_ai_begin.cpp.
#if !RETAIL_VTABLES
    ~cAirMotion();
#endif

    void gainFocus(eMotionState prev) __asm__("cAirMotion_gainFocus");
    void step() __asm__("cAirMotion_step");
    void resolve() __asm__("cAirMotion_resolve");
    void loseFocus(eMotionState next) __asm__("cAirMotion_loseFocus__FPv");

    float intersectBoard(tIntersectInfo& ti) __asm__("cAirMotion_intersectBoard");
    void chooseFakieLandAnim(float normSpeed) __asm__("cAirMotion_chooseFakieLandAnim");
    void chooseLandAnim(float normSpeed) __asm__("cAirMotion_chooseLandAnim");
    bool checkTerrainCollisions(t4Vector& terrainNorm) __asm__("cAirMotion_checkTerrainCollisions");
    void writeToReplayFrame(cReplayFramePtr* data) __asm__("cAirMotion_writeToReplayFrame");
    void readFromReplayFrame(cReplayFramePtr* data) __asm__("cAirMotion_readFromReplayFrame");
};

CHECK_SIZE(cAirMotionState, 0x04);
CHECK_SIZE(cAirMotion, 0x10 + sizeof(cRider));
RETAIL_VTABLE_ALIAS("_vt$10cAirMotion$6cRider", "cAirMotion_cRider_vtbl")
RETAIL_VTABLE_ALIAS("_vt$10cAirMotion$13cScriptObject", "cAirMotion_cScriptObject_vtbl")
RETAIL_VTABLE_ALIAS("_vt$10cAirMotion$15cScriptObjRider", "cRider_cScriptObjRider_vtbl")

extern int kInAirSphereMask;    // the rider's collision spheres that meet the terrain in the air

#endif // AI_MOTION_AIRMOTION_H
