#ifndef AI_CONTROL_NATURALAIRCONTROL_H
#define AI_CONTROL_NATURALAIRCONTROL_H
#pragma interface

// cNaturalAirControl: off an edge without a jump (CS_NaturalAir): the first new grab, spin or flip goes on to the spin
// control.
// Where the names come from: docs/classes/ridercontrols.md.

#include "ai/rider.h"
#include "bool32.h"
#include "layout.h"
#include "vtable.h"

struct cReplayFramePtr;
struct tNaturalAirCmd;

struct cNaturalAirControlState {
    enum { kNoGrab = -1 };

    // The stick and the grab he had when he came off the edge: they count only once he lets them go. LimitMag is
    // negative when they are.
    float LimitAng;             // 0x00
    float LimitMag;             // 0x04
    bool32 IsPunchHeld;         // 0x08
    bool32 IsGrabHeld;          // 0x0C
    int InitGrabHeld;           // 0x10 a grab, or kNoGrab
};

class cNaturalAirControl : public cNaturalAirControlState, virtual public cRider {
public:
    char pad_18[0x8];

    void gainFocus(eControlState prev) __asm__("cNaturalAirControl_gainFocus");
    void update(const tNaturalAirCmd& cmd) __asm__("cNaturalAirControl_update");
    void loseFocus(eControlState next) __asm__("cNaturalAirControl_loseFocus");
    void writeToReplayFrame(cReplayFramePtr* data) __asm__("cNaturalAirControl_writeToReplayFrame");
    void readFromReplayFrame(cReplayFramePtr* data) __asm__("cNaturalAirControl_readFromReplayFrame");

    // Implicit on the PS2 (cRiderHandler's destructor expands it); the host has it in ai/all_in_one_ai_begin.cpp.
#if !RETAIL_VTABLES
    ~cNaturalAirControl();
#endif
};

CHECK_OFFSET(cNaturalAirControlState, InitGrabHeld, 0x10);
CHECK_SIZE(cNaturalAirControlState, 0x14);
CHECK_SIZE(cNaturalAirControl, 0x20 + sizeof(cRider));
RETAIL_VTABLE_ALIAS("_vt$18cNaturalAirControl$6cRider", "cNaturalAirControl_cRider_vtbl")
RETAIL_VTABLE_ALIAS("_vt$18cNaturalAirControl$13cScriptObject", "cNaturalAirControl_cScriptObject_vtbl")
RETAIL_VTABLE_ALIAS("_vt$18cNaturalAirControl$15cScriptObjRider", "cRider_cScriptObjRider_vtbl")

#endif // AI_CONTROL_NATURALAIRCONTROL_H
