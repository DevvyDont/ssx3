#ifndef AI_CONTROL_GATECONTROL_H
#define AI_CONTROL_GATECONTROL_H
#pragma interface

// cGateControl: in the start gate (CS_Gate): rocking to and fro for the launch, or sitting in the snow where a run
// begins without one.
// Where the names come from: docs/classes/ridercontrols.md.

#include "ai/rider.h"
#include "layout.h"
#include "vtable.h"

struct cReplayFramePtr;
struct tGateCmd;

struct cGateControlState {
    enum eGateState { kGS_GateRock = 0, kGS_GateLaunch = 1, kGS_Sit = 2, kGS_GetupFromSit = 3 };

    eGateState GateState;       // 0x00
    float HeldAtExtremeSec;     // 0x04 how long the rock has stood still
    float CurThrustMin;         // 0x08 how far back it last went
    float CurThrustMax;         // 0x0C and how far forward; on the way out of the gate, the speed
    float GateAnticipate;       // 0x10 where it is: 0 all the way back, 1 out of the gate
};

class cGateControl : public cGateControlState, virtual public cRider {
public:
    char pad_18[0x8];

    bool isForceLaunch() __asm__("cGateControl_isForceLaunch");
    void doGateLaunch(const tGateCmd& cmd) __asm__("cGateControl_doGateLaunch");
    void update(const tGateCmd& cmd) __asm__("cGateControl_update");
    bool isLaunchAllowed() __asm__("cGateControl_isLaunchAllowed");
    void writeToReplayFrame(cReplayFramePtr* data) __asm__("cGateControl_writeToReplayFrame");
    void readFromReplayFrame(cReplayFramePtr* data) __asm__("cGateControl_readFromReplayFrame");
    void gainFocus(eControlState prev) __asm__("cGateControl_gainFocus");
    void doSit(const tGateCmd& cmd) __asm__("cGateControl_doSit");
    void doGetupFromSit(const tGateCmd& cmd) __asm__("cGateControl_doGetupFromSit");
    void doGateRock(const tGateCmd& cmd) __asm__("cGateControl_doGateRock");

    cGateControl(); // inline: defined in ai/riderhandler.cpp, the unit that builds cRiderHandler
    // Implicit on the PS2 (cRiderHandler's destructor expands it); the host has it in ai/all_in_one_ai_begin.cpp.
#if !RETAIL_VTABLES
    ~cGateControl();
#endif
};

CHECK_OFFSET(cGateControlState, GateAnticipate, 0x10);
CHECK_SIZE(cGateControlState, 0x14);
CHECK_SIZE(cGateControl, 0x20 + sizeof(cRider));
RETAIL_VTABLE_ALIAS("_vt$12cGateControl$6cRider", "cGateControl_cRider_vtbl")
RETAIL_VTABLE_ALIAS("_vt$12cGateControl$13cScriptObject", "cGateControl_cScriptObject_vtbl")
RETAIL_VTABLE_ALIAS("_vt$12cGateControl$15cScriptObjRider", "cRider_cScriptObjRider_vtbl")

#endif // AI_CONTROL_GATECONTROL_H
