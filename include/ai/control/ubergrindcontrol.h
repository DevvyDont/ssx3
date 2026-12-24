#ifndef AI_CONTROL_UBERGRINDCONTROL_H
#define AI_CONTROL_UBERGRINDCONTROL_H
#pragma interface

// cUberGrindControl: an uber grind (CS_UberGrind): a trick on the rail.
// Where the names come from: docs/classes/ridercontrols.md.

#include "ai/rider.h"
#include "layout.h"
#include "vtable.h"

struct cReplayFramePtr;
struct tUberGrindCmd;

struct cUberGrindControlState {
    enum eGrindState { kGS_Locked = 0, kGS_Hold = 1, kGS_Over = 2 };

    eGrindState GrindState;     // 0x00
    int CurrentGrind;           // 0x04
};

class cUberGrindControl : public cUberGrindControlState, virtual public cRider {
public:
    char pad_0C[0x4];

    void update(const tUberGrindCmd& cmd) __asm__("cUberGrindControl_update");
    void writeToReplayFrame(cReplayFramePtr* data) __asm__("cUberGrindControl_writeToReplayFrame");
    void readFromReplayFrame(cReplayFramePtr* data) __asm__("cUberGrindControl_readFromReplayFrame");
    void gainFocus(eControlState prev) __asm__("cUberGrindControl_gainFocus");

    // Implicit on the PS2 (cRiderHandler's destructor expands it); the host has it in ai/all_in_one_ai_begin.cpp.
#if !RETAIL_VTABLES
    ~cUberGrindControl();
#endif
};

CHECK_OFFSET(cUberGrindControlState, CurrentGrind, 0x04);
CHECK_SIZE(cUberGrindControlState, 0x08);
CHECK_SIZE(cUberGrindControl, 0x10 + sizeof(cRider));
RETAIL_VTABLE_ALIAS("_vt$17cUberGrindControl$6cRider", "cUberGrindControl_cRider_vtbl")
RETAIL_VTABLE_ALIAS("_vt$17cUberGrindControl$13cScriptObject", "cUberGrindControl_cScriptObject_vtbl")
RETAIL_VTABLE_ALIAS("_vt$17cUberGrindControl$15cScriptObjRider", "cRider_cScriptObjRider_vtbl")

#endif // AI_CONTROL_UBERGRINDCONTROL_H
