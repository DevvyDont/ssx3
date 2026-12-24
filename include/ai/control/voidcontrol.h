#ifndef AI_CONTROL_VOIDCONTROL_H
#define AI_CONTROL_VOIDCONTROL_H
#pragma interface

// cVoidControl does nothing: something else moves the rider (CS_Void).
// Where the names come from: docs/classes/ridercontrols.md.

#include "ai/rider.h"
#include "layout.h"
#include "vtable.h"

class cVoidControl : virtual public cRider {
public:
    char pad_04[0xC];

    // Implicit on the PS2 (cRiderHandler's destructor expands it); the host has it in ai/all_in_one_ai_begin.cpp.
#if !RETAIL_VTABLES
    ~cVoidControl();
#endif
};

CHECK_SIZE(cVoidControl, 0x10 + sizeof(cRider));
RETAIL_VTABLE_ALIAS("_vt$12cVoidControl$6cRider", "cVoidControl_cRider_vtbl")
RETAIL_VTABLE_ALIAS("_vt$12cVoidControl$13cScriptObject", "cVoidControl_cScriptObject_vtbl")
RETAIL_VTABLE_ALIAS("_vt$12cVoidControl$15cScriptObjRider", "cRider_cScriptObjRider_vtbl")

#endif // AI_CONTROL_VOIDCONTROL_H
