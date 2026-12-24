#ifndef AI_CONTROL_PREWINDCONTROL_H
#define AI_CONTROL_PREWINDCONTROL_H
#pragma interface

// cPrewindControl: crouched with the jump held (CS_Prewind): the stick winds up the spin or flip that the jump starts
// with.
// Where the names come from: docs/classes/ridercontrols.md.

#include "ai/rider.h"
#include "layout.h"
#include "vtable.h"

struct tPrewindCmd;

class cPrewindControl : virtual public cRider {
public:
    char pad_04[0xC];

    void gainFocus(eControlState prev) __asm__("cPrewindControl_gainFocus");
    void update(const tPrewindCmd& cmd) __asm__("cPrewindControl_update");
    void playFromTable(int (*animTable)[5]) __asm__("cPrewindControl_playFromTable");
    float getFlipSpinInputAng(bool& isNull) const __asm__("cPrewindControl_getFlipSpinInputAng");
    void loseFocus(eControlState next) __asm__("cPrewindControl_loseFocus__FPv");

    // Implicit on the PS2 (cRiderHandler's destructor expands it); the host has it in ai/all_in_one_ai_begin.cpp.
#if !RETAIL_VTABLES
    ~cPrewindControl();
#endif
};

CHECK_SIZE(cPrewindControl, 0x10 + sizeof(cRider));
RETAIL_VTABLE_ALIAS("_vt$15cPrewindControl$6cRider", "cPrewindControl_cRider_vtbl")
RETAIL_VTABLE_ALIAS("_vt$15cPrewindControl$13cScriptObject", "cPrewindControl_cScriptObject_vtbl")
RETAIL_VTABLE_ALIAS("_vt$15cPrewindControl$15cScriptObjRider", "cRider_cScriptObjRider_vtbl")

extern int kAnimIntoAirTable[9][5];
extern int kAnimPrewindTable[9][5];

#endif // AI_CONTROL_PREWINDCONTROL_H
