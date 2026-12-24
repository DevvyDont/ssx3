#ifndef AI_MOTION_RAILSLIDEMOTION_H
#define AI_MOTION_RAILSLIDEMOTION_H
#pragma interface

// cRailslideMotion: how a rider slides on a rail (MS_Railslide): held to it, slipping off to the side unless the player
// balances.
// Where the names and offsets come from: docs/classes/motions.md.

#include "ai/rider.h"
#include "bx/math3d.h"
#include "layout.h"
#include "vtable.h"
#include "world/worldcache.h"   // tResourceID

struct cReplayFramePtr;

struct cRailslideMotionState {  // what a replay frame keeps
    t4Vector RailNorm;          // 0x00 the rail's direction, the way the rider goes
    float RailLeanAngle;        // 0x10
    float RailTime;             // 0x14 seconds on this rail
    float RailOffCenter;        // 0x18 how far the rider has slipped to the side, -1 to 1
    float CrookedSlideAngle;    // 0x1C how far the board is turned out of the rail's direction
    int ForceNaturalAir;        // 0x20 the board is not on the rail any more: resolve switches to MS_Air
    tResourceID SplineID;       // 0x24 the rail
    char pad_28[0x8];
    t4Vector PrevPos;           // 0x30 at the last hit with the terrain
    float StuckSec;             // 0x40 how long the rider has been stuck there
    char pad_44[0xC];

    cRailslideMotionState() : SplineID(tResourceID::kInvalidRID) {}
};

class cRailslideMotion : public cRailslideMotionState, virtual public cRider {
public:
    char pad_54[0xC];

    cRailslideMotion(); // inline: defined in ai/riderhandler.cpp, the unit that builds cRiderHandler
    // Implicit on the PS2, where cRiderHandler's destructor expands it; the host's is in ai/all_in_one_ai_begin.cpp.
#if !RETAIL_VTABLES
    ~cRailslideMotion();
#endif

    void gainFocus(eMotionState prev) __asm__("cRailslideMotion_gainFocus");
    void step() __asm__("cRailslideMotion_step");
    void resolve() __asm__("cRailslideMotion_resolve");
    void loseFocus(eMotionState next) __asm__("cRailslideMotion_loseFocus");

    void setCrookedAngle(const t4Vector& railnorm) __asm__("cRailslideMotion_setCrookedAngle");
    t4Vector getRailUpNorm(const t4Vector& railnorm) __asm__("cRailslideMotion_getRailUpNorm");
    void checkTerrainCollisions() __asm__("cRailslideMotion_checkTerrainCollisions");
    void writeToReplayFrame(cReplayFramePtr* data) __asm__("cRailslideMotion_writeToReplayFrame");
    void readFromReplayFrame(cReplayFramePtr* data) __asm__("cRailslideMotion_readFromReplayFrame");
};

CHECK_OFFSET(cRailslideMotionState, SplineID, 0x24);
CHECK_OFFSET(cRailslideMotionState, PrevPos, 0x30);
CHECK_SIZE(cRailslideMotionState, 0x50);
CHECK_SIZE(cRailslideMotion, 0x60 + sizeof(cRider));
RETAIL_VTABLE_ALIAS("_vt$16cRailslideMotion$6cRider", "cRailslideMotion_cRider_vtbl")
RETAIL_VTABLE_ALIAS("_vt$16cRailslideMotion$13cScriptObject", "cRailslideMotion_cScriptObject_vtbl")
RETAIL_VTABLE_ALIAS("_vt$16cRailslideMotion$15cScriptObjRider", "cRider_cScriptObjRider_vtbl")

#endif // AI_MOTION_RAILSLIDEMOTION_H
