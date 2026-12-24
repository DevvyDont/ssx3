#ifndef FE_FEBLANKPOPUP_H
#define FE_FEBLANKPOPUP_H
#pragma interface

// cFEBlankPopup: an online popup state that shows only the blank "Blank" screen, a cFEStateNet (fe/festatenet.h);
// the base of the account memory-card popup cFEStateNetAccountMem (fe/festatenetconfig.h). Its methods are in the
// splat units fe/feblankpopup (the engine ctor, onCreateScreen) and main/all_in_one_main (the no-argument ctor, the
// destructor, slots 29 and 32).
//
// No members of its own: [R] its ctors run cFEStateNet's and store only the vptr (cUIState's, at 0x008)
// cFEBlankPopup_vtbl; the destructor ends in _$_11cFEStateNet. A real C++ class (`#pragma interface`: no unit emits
// its vtable; the equate after the class binds g++'s name to the retail table).

#include "layout.h"
#include "vtable.h"
#include "fe/festatenet.h"

struct cFEBlankPopup : public cFEStateNet {
    // Methods bound to their retail symbols by asm labels.
    cFEBlankPopup(cUIEngine* pEngine, cUIState* owner) __asm__("cFEBlankPopup_cFEBlankPopup");
    cFEBlankPopup() __asm__("cFEBlankPopup_cFEBlankPopup1");
    virtual ~cFEBlankPopup();   // g++'s own symbol _$_13cFEBlankPopup (the retail label renamed)
    virtual void onCreateScreen() __asm__("cFEBlankPopup_onCreateScreen");
    // Overrides of base-class virtuals: the functions retail's vtable holds in their slots.
    virtual int isOnlineState() __asm__("func_001DE908");
    virtual void publishPresence() __asm__("func_001DE910");
};

CHECK_SIZE(cFEBlankPopup, 0x6D0);

RETAIL_VTABLE_ALIAS("_vt$13cFEBlankPopup", "cFEBlankPopup_vtbl")

extern void* cFEBlankPopup_vtbl[];

#endif /* FE_FEBLANKPOPUP_H */
