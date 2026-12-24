#ifndef AI_CONTROL_RESETCONTROL_H
#define AI_CONTROL_RESETCONTROL_H
#pragma interface

// cResetControl: back on the track (CS_Reset), behind a fade to white.
// Where the names come from: docs/classes/ridercontrols.md.

#include "ai/rider.h"
#include "bool32.h"
#include "layout.h"
#include "vtable.h"

struct cReplayFramePtr;
struct tResetCmd;

struct cResetControlState {
    bool32 IsAutoReset;         // 0x00 the game puts him back, not the player
    float FadePercent;          // 0x04 0 to 1: to white and back
};

class cResetControl : public cResetControlState, virtual public cRider {
public:
    char pad_0C[0x4];

    void gainFocus(eControlState prev) __asm__("cResetControl_gainFocus");
    void update(const tResetCmd& cmd) __asm__("cResetControl_update");
    bool shouldTransition() __asm__("cResetControl_shouldTransition");
    void writeToReplayFrame(cReplayFramePtr* data) __asm__("cResetControl_writeToReplayFrame");
    void readFromReplayFrame(cReplayFramePtr* data) __asm__("cResetControl_readFromReplayFrame");

    // Implicit on the PS2 (cRiderHandler's destructor expands it); the host has it in ai/all_in_one_ai_begin.cpp.
#if !RETAIL_VTABLES
    ~cResetControl();
#endif
};

CHECK_OFFSET(cResetControlState, FadePercent, 0x04);
CHECK_SIZE(cResetControlState, 0x08);
CHECK_SIZE(cResetControl, 0x10 + sizeof(cRider));
RETAIL_VTABLE_ALIAS("_vt$13cResetControl$6cRider", "cResetControl_cRider_vtbl")
RETAIL_VTABLE_ALIAS("_vt$13cResetControl$13cScriptObject", "cResetControl_cScriptObject_vtbl")
RETAIL_VTABLE_ALIAS("_vt$13cResetControl$15cScriptObjRider", "cRider_cScriptObjRider_vtbl")

#endif // AI_CONTROL_RESETCONTROL_H
