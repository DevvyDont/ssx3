#ifndef AI_CONTROL_WIPEOUTCONTROL_H
#define AI_CONTROL_WIPEOUTCONTROL_H
#pragma interface

// cWipeoutControl: a fall (CS_Wipeout), from the hit until the rider is up again or is put back on the track.
// Where the names come from: docs/classes/ridercontrols.md.

#include "ai/rider.h"
#include "bx/math3d.h"
#include "bool32.h"
#include "layout.h"
#include "vtable.h"

struct cReplayFramePtr;
struct tWipeoutCmd;

struct cWipeoutControlState {
    enum eWRiderState { kRS_Launch = 0, kRS_Air = 1, kRS_Ground = 2, kRS_Recover = 3, kRS_Stuck = 4 };

    eWRiderState RiderState;    // 0x00
    char pad_04[0xC];
    // The hips and the board a frame ago, for the speed that the animation throws them with.
    tPose RiderPrevPose;        // 0x10
    tPose BoardPrevPose;        // 0x30
    float PrevFramePercent;     // 0x50
    bool32 IsNewImpact;         // 0x54 the wipeout motion has hit something since the last tick
    char pad_58[0x8];
    t4Vector LatestImpact;      // 0x60 and how hard
    float RecoverPercent;       // 0x70 the recovery meter, 0 to 1
    char pad_74[0xC];
};

class cWipeoutControl : public cWipeoutControlState, virtual public cRider {
public:
    char pad_84[0xC];

    // The rider hits something; update takes it from there.
    void impact(const t4Vector& impactVel) { IsNewImpact = true; LatestImpact = impactVel; }
    void gainFocus(eControlState prev) __asm__("cWipeoutControl_gainFocus");
    void update(const tWipeoutCmd& cmd) __asm__("cWipeoutControl_update");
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
    void loseFocus(eControlState next) __asm__("cWipeoutControl_loseFocus");
    void writeToReplayFrame(cReplayFramePtr* data) __asm__("cWipeoutControl_writeToReplayFrame");
    void readFromReplayFrame(cReplayFramePtr* data) __asm__("cWipeoutControl_readFromReplayFrame");
    void updateGround() __asm__("cWipeoutControl_updateGround");
    void updateAir() __asm__("cWipeoutControl_updateAir");
    bool canRecover() const { return RiderState != kRS_Recover; }
    // Without his board.
    bool isYardsale() const { return mUseRootPoseOverride == true; }
    // His time is taken: he needn't get up any more.
    bool isRaceOver() const { return mFinishTime >= 0.0f; }

    // The retail label on the PS2 build only (a class with a virtual base: see cSndPlayOpts in sound/bankmonitor.h).
#if RETAIL_VTABLES
    cWipeoutControl() __asm__("cWipeoutControl_cWipeoutControl");
#else
    cWipeoutControl();
#endif
    // Implicit on the PS2 (cRiderHandler's destructor expands it); the host has it in ai/all_in_one_ai_begin.cpp.
#if !RETAIL_VTABLES
    ~cWipeoutControl();
#endif
};

CHECK_OFFSET(cWipeoutControlState, pad_74, 0x74);
CHECK_SIZE(cWipeoutControlState, 0x80);
CHECK_SIZE(cWipeoutControl, 0x90 + sizeof(cRider));
RETAIL_VTABLE_ALIAS("_vt$15cWipeoutControl$6cRider", "cWipeoutControl_cRider_vtbl")
RETAIL_VTABLE_ALIAS("_vt$15cWipeoutControl$13cScriptObject", "cWipeoutControl_cScriptObject_vtbl")
RETAIL_VTABLE_ALIAS("_vt$15cWipeoutControl$15cScriptObjRider", "cRider_cScriptObjRider_vtbl")

#endif // AI_CONTROL_WIPEOUTCONTROL_H
