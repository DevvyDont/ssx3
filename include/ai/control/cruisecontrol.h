#ifndef AI_CONTROL_CRUISECONTROL_H
#define AI_CONTROL_CRUISECONTROL_H
#pragma interface

// cCruiseControl: riding along: steering, crouching, braking and jumping (CS_Cruise). The other controls come back to
// it.
// Where the names come from: docs/classes/ridercontrols.md.

#include "ai/rider.h"
#include "layout.h"
#include "vtable.h"

struct tCruiseCmd;

class cCruiseControl : virtual public cRider {
public:
    char pad_04[0xC];

    void gainFocus(eControlState prev) __asm__("cCruiseControl_gainFocus__FPv");
    void update(const tCruiseCmd& cmd) __asm__("cCruiseControl_update");
    void loseFocus(eControlState next) __asm__("cCruiseControl_loseFocus");
    bool checkAirMotion() __asm__("cCruiseControl_checkAirMotion");

    // Implicit on the PS2 (cRiderHandler's destructor expands it); the host has it in ai/all_in_one_ai_begin.cpp.
#if !RETAIL_VTABLES
    ~cCruiseControl();
#endif
};

CHECK_SIZE(cCruiseControl, 0x10 + sizeof(cRider));
RETAIL_VTABLE_ALIAS("_vt$14cCruiseControl$6cRider", "cCruiseControl_cRider_vtbl")
RETAIL_VTABLE_ALIAS("_vt$14cCruiseControl$13cScriptObject", "cCruiseControl_cScriptObject_vtbl")
RETAIL_VTABLE_ALIAS("_vt$14cCruiseControl$15cScriptObjRider", "cRider_cScriptObjRider_vtbl")

#endif // AI_CONTROL_CRUISECONTROL_H
