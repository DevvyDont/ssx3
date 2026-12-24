#ifndef AI_MOTION_HANDPLANTMOTION_H
#define AI_MOTION_HANDPLANTMOTION_H
#pragma interface

// cHandplantMotion: a handplant on the lip of a pipe or a rail (MS_Handplant): the way there, the time on the hand, and
// the speed it ends with.
// Where the names and offsets come from: docs/classes/motions.md.

#include "ai/rider.h"
#include "bool32.h"
#include "bx/math3d.h"
#include "layout.h"
#include "vtable.h"

struct cReplayFramePtr;

struct cHandplantMotionState {  // what a replay frame keeps
    t4Vector InitPos;           // 0x00 where the rider was when it started
    t4Vector ExitVel;           // 0x10 zero until the player has chosen the exit
    t4Vector SplineDir;         // 0x20 along the lip, the way the rider moves
    t4Vector SplinePos;         // 0x30 where the hand goes
    t4Vector ApproachDir;       // 0x40 from the rider's head to there, at the start
    t4Vector AirPredictorPos;   // 0x50 the flight after it, as far as it has been predicted
    t4Vector AirPredictorVel;   // 0x60
    t4Vector SnapRotationAxis;  // 0x70 the turn into the handplant
    float SnapRotationRate;     // 0x80 radians a second
    float EnterSec;             // 0x84 how long the way to SplinePos takes
    float ElapsedSec;           // 0x88
    float InitTangentSpeed;     // 0x8C the speed along the lip at the start
    int IsRailSpline;           // 0x90
    bool32 IsToeside;           // 0x94
    char pad_98[0x8];
};

class cHandplantMotion : public cHandplantMotionState, virtual public cRider {
public:
    char pad_A4[0xC];

    // The retail label on the PS2 build only (a class with a virtual base: see cSndPlayOpts in sound/bankmonitor.h).
#if RETAIL_VTABLES
    cHandplantMotion() __asm__("cHandplantMotion_cHandplantMotion");
#else
    cHandplantMotion();
#endif
    // Implicit on the PS2, where cRiderHandler's destructor expands it; the host's is in ai/all_in_one_ai_begin.cpp.
#if !RETAIL_VTABLES
    ~cHandplantMotion();
#endif

    void init(float enterSec, const tIntersectInfo& ti) __asm__("cHandplantMotion_init");
    void gainFocus(eMotionState prev) __asm__("cHandplantMotion_gainFocus");
    void step() __asm__("cHandplantMotion_step");
    void resolve() __asm__("cHandplantMotion_resolve__FPv");
    void loseFocus(eMotionState next) __asm__("cHandplantMotion_loseFocus");

    bool calcExitVel() __asm__("cHandplantMotion_calcExitVel");
    void writeToReplayFrame(cReplayFramePtr* data) __asm__("cHandplantMotion_writeToReplayFrame");
    void readFromReplayFrame(cReplayFramePtr* data) __asm__("cHandplantMotion_readFromReplayFrame");
};

CHECK_OFFSET(cHandplantMotionState, SnapRotationRate, 0x80);
CHECK_SIZE(cHandplantMotionState, 0xA0);
CHECK_SIZE(cHandplantMotion, 0xB0 + sizeof(cRider));
RETAIL_VTABLE_ALIAS("_vt$16cHandplantMotion$6cRider", "cHandplantMotion_cRider_vtbl")
RETAIL_VTABLE_ALIAS("_vt$16cHandplantMotion$13cScriptObject", "cHandplantMotion_cScriptObject_vtbl")
RETAIL_VTABLE_ALIAS("_vt$16cHandplantMotion$15cScriptObjRider", "cRider_cScriptObjRider_vtbl")

#endif // AI_MOTION_HANDPLANTMOTION_H
