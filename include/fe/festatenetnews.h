#ifndef FE_FESTATENETNEWS_H
#define FE_FESTATENETNEWS_H
#pragma interface

// cFEStateNetNews: the online server-news state ("NetNews"), a cFEStateNet (fe/festatenet.h). Its methods are in the
// splat units fe/festatenetnews (both ctors, onCreateScreen ..) and fe/fepopupmisc (the destructor, onLoseTransition).
//
// No members of its own: [R] every creator allocates 0x6D0 bytes (cMemMan_alloc(1744, "cFEStateNetNews")),
// cFEStateNet's size. The vptr (cUIState's, at 0x008) is cFEStateNetNews_vtbl, stored by both ctors and the destructor;
// [R] the engine ctor stores mHashName 0x43. A real C++ class (`#pragma interface`: no unit emits its vtable; the
// equate after the class binds g++'s name to the retail table).

#include "layout.h"
#include "vtable.h"
#include "fe/festatenet.h"

struct cFEStateNetNews : public cFEStateNet {
    // Methods bound to their retail symbols by asm labels.
    cFEStateNetNews(cUIEngine* pEngine) __asm__("cFEStateNetNews_cFEStateNetNews");
    cFEStateNetNews() __asm__("cFEStateNetNews_cFEStateNetNews1");
    virtual ~cFEStateNetNews();   // g++'s own symbol _$_15cFEStateNetNews (the retail label renamed)
    virtual void onUpdate() __asm__("cFEStateNetNews_onUpdate__FPv");
    virtual bool onLoseTransition() __asm__("cFEStateNetNews_onLoseTransition__FPv");
    virtual void onCreateScreen() __asm__("cFEStateNetNews_onCreateScreen");
    virtual bool onGainTransition(bool on) __asm__("cFEStateNetNews_onGainTransition");
    virtual void onWidgetCreate(cUIThing* item) __asm__("cFEStateNetNews_onWidgetCreate");
    virtual void onWidgetEvent(cUIThing* pWidget, unsigned int msg) __asm__("cFEStateNetNews_onWidgetEvent");
    virtual int onNetEvent(int msg, void* data) __asm__("cFEStateNetNews_onNetEvent");
    virtual void fillHelpPopup(cFEStateNetHelpPopup* popup) __asm__("cFEStateNetNews_fillHelpPopup");
    virtual int onWidgetMenu(cUIMenu* pMenu, unsigned int Event, unsigned int) __asm__("cFEStateNetNews_onWidgetMenu");
    // Overrides of base-class virtuals: the functions retail's vtable holds in their slots.
    virtual void publishPresence() __asm__("cFEStateNetNews_publishPresence");
};

CHECK_SIZE(cFEStateNetNews, 0x6D0);

RETAIL_VTABLE_ALIAS("_vt$15cFEStateNetNews", "cFEStateNetNews_vtbl")

#endif /* FE_FESTATENETNEWS_H */
