#ifndef AI_CONTROL_FINISHLINECONTROL_H
#define AI_CONTROL_FINISHLINECONTROL_H
#pragma interface

// cFinishLineControl: past the finish line (CS_FinishLine): brakes, stands and shows what he thinks of it.
// Where the names come from: docs/classes/ridercontrols.md.

#include "ai/rider.h"
#include "layout.h"
#include "vtable.h"

struct cReplayFramePtr;
struct tFinishLineCmd;

struct cFinishLineControlState {
    enum eFinishState { kFINISH_Brake = 0, kFINISH_IntoStance = 1, kFINISH_Reaction = 2, kFINISH_Done = 3 };

    eFinishState FinishState;   // 0x00
};

class cFinishLineControl : public cFinishLineControlState, virtual public cRider {
public:
    char pad_08[0x8];

    void gainFocus(eControlState prev) __asm__("cFinishLineControl_gainFocus");
    void update(const tFinishLineCmd& cmd) __asm__("cFinishLineControl_update");
    void writeToReplayFrame(cReplayFramePtr* data) __asm__("cFinishLineControl_writeToReplayFrame");
    void readFromReplayFrame(cReplayFramePtr* data) __asm__("cFinishLineControl_readFromReplayFrame");

    // Implicit on the PS2 (cRiderHandler's destructor expands it); the host has it in ai/all_in_one_ai_begin.cpp.
#if !RETAIL_VTABLES
    ~cFinishLineControl();
#endif
};

CHECK_OFFSET(cFinishLineControlState, FinishState, 0x00);
CHECK_SIZE(cFinishLineControlState, 0x04);
CHECK_SIZE(cFinishLineControl, 0x10 + sizeof(cRider));
RETAIL_VTABLE_ALIAS("_vt$18cFinishLineControl$6cRider", "cFinishLineControl_cRider_vtbl")
RETAIL_VTABLE_ALIAS("_vt$18cFinishLineControl$13cScriptObject", "cFinishLineControl_cScriptObject_vtbl")
RETAIL_VTABLE_ALIAS("_vt$18cFinishLineControl$15cScriptObjRider", "cRider_cScriptObjRider_vtbl")

// Slower than this (10 km/h) a rider past the finish line stands.
extern float nFinishLineControl_kFinishStopThreshCPS;

#endif // AI_CONTROL_FINISHLINECONTROL_H
