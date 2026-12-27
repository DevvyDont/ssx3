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

    void update(const tBumpCmd& cmd);
};

CHECK_SIZE(cBumpControl, 0x10 + sizeof(cRider));
RETAIL_VTABLE_ALIAS("_vt$12cBumpControl$6cRider", "cBumpControl_cRider_vtbl")
RETAIL_VTABLE_ALIAS("_vt$12cBumpControl$13cScriptObject", "cBumpControl_cScriptObject_vtbl")
RETAIL_VTABLE_ALIAS("_vt$12cBumpControl$15cScriptObjRider", "cRider_cScriptObjRider_vtbl")

#endif // AI_CONTROL_BUMPCONTROL_H
