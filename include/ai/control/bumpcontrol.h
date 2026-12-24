#ifndef AI_CONTROL_BUMPCONTROL_H
#define AI_CONTROL_BUMPCONTROL_H
#pragma interface

// cBumpControl: knocked off balance by a bump (CS_Bump), until the animation is over.
// Where the names come from: docs/classes/ridercontrols.md.

#include "ai/rider.h"
#include "layout.h"
#include "vtable.h"

struct tBumpCmd;

class cBumpControl : virtual public cRider {
public:
    char pad_04[0xC];

    void update(const tBumpCmd& cmd) __asm__("cBumpControl_update");

    // Implicit on the PS2 (cRiderHandler's destructor expands it); the host has it in ai/all_in_one_ai_begin.cpp.
#if !RETAIL_VTABLES
    ~cBumpControl();
#endif
};

CHECK_SIZE(cBumpControl, 0x10 + sizeof(cRider));
RETAIL_VTABLE_ALIAS("_vt$12cBumpControl$6cRider", "cBumpControl_cRider_vtbl")
RETAIL_VTABLE_ALIAS("_vt$12cBumpControl$13cScriptObject", "cBumpControl_cScriptObject_vtbl")
RETAIL_VTABLE_ALIAS("_vt$12cBumpControl$15cScriptObjRider", "cRider_cScriptObjRider_vtbl")

#endif // AI_CONTROL_BUMPCONTROL_H
