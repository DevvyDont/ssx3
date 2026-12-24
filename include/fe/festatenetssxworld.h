#ifndef FE_FESTATENETSSXWORLD_H
#define FE_FESTATENETSSXWORLD_H
#pragma interface

// cFEStateNetSSXWorld: the "SSX World" online hub state, a cFEStateNet (fe/festatenet.h). Its methods are in the splat
// units fe/festatenetssxworld (the engine ctor, onCreateScreen ..) and fe/fepopupmisc (the no-argument ctor, the
// destructor).
//
// No members of its own: [R] every creator allocates 0x6D0 bytes (cMemMan_alloc(1744, "cFEStateNetSSXWorld")),
// cFEStateNet's size. The vptr (cUIState's, at 0x008) is cFEStateNetSSXWorld_vtbl, stored by both ctors and the
// destructor; [R] the engine ctor stores mHashName 0x4A. A real C++ class (`#pragma interface`: no unit emits its
// vtable; the equate after the class binds g++'s name to the retail table).

#include "layout.h"
#include "vtable.h"
#include "fe/festatenet.h"

struct cFEStateNetSSXWorld : public cFEStateNet {
    // Methods bound to their retail symbols by asm labels.
    cFEStateNetSSXWorld(cUIEngine* pEngine) __asm__("cFEStateNetSSXWorld_cFEStateNetSSXWorld");
    cFEStateNetSSXWorld() __asm__("cFEStateNetSSXWorld_cFEStateNetSSXWorld1");
    virtual ~cFEStateNetSSXWorld();   // g++'s own symbol _$_19cFEStateNetSSXWorld (the retail label renamed)
    virtual void onUpdate() __asm__("cFEStateNetSSXWorld_onUpdate__FPv");
    virtual void onCreateScreen() __asm__("cFEStateNetSSXWorld_onCreateScreen");
    virtual void fillHelpPopup(cFEStateNetHelpPopup* popup) __asm__("cFEStateNetSSXWorld_fillHelpPopup");
    virtual void onWidgetCreate(cUIThing* obj) __asm__("cFEStateNetSSXWorld_onWidgetCreate");
    virtual void onWidgetEvent(cUIThing* msg, unsigned int ev) __asm__("cFEStateNetSSXWorld_onWidgetEvent");
};

CHECK_SIZE(cFEStateNetSSXWorld, 0x6D0);

RETAIL_VTABLE_ALIAS("_vt$19cFEStateNetSSXWorld", "cFEStateNetSSXWorld_vtbl")

#endif /* FE_FESTATENETSSXWORLD_H */
