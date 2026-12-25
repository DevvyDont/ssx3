#ifndef FE_FESTATEONLINEMAINMENU_H
#define FE_FESTATEONLINEMAINMENU_H
#pragma interface

// cFEStateOnlineMainMenu: the online main menu, a cFEStateNet (fe/festatenet.h). Its methods are in the splat units
// fe/feasyncfile (the engine ctor, onCreateScreen ..) and fe/fepopupmisc (the no-argument ctor, the destructor).
//
// No members of its own: [R] every creator allocates 0x6D0 bytes (cMemMan_alloc(1744, "cFEStateOnlineMainMenu")),
// cFEStateNet's size. The vptr (cUIState's, at 0x008) is cFEStateOnlineMainMenu_vtbl, stored by both ctors and the
// destructor; [R] the engine ctor stores mHashName 0x3B. A real C++ class (`#pragma interface`: no unit emits its
// vtable; the equate after the class binds g++'s name to the retail table).

#include "layout.h"
#include "vtable.h"
#include "fe/festatenet.h"

struct cFEStateOnlineMainMenu : public cFEStateNet {
    // Methods bound to their retail symbols by asm labels.
    cFEStateOnlineMainMenu(cUIEngine* pEngine) __asm__("__22cFEStateOnlineMainMenuP9cUIEngine");
    cFEStateOnlineMainMenu();
    virtual ~cFEStateOnlineMainMenu();   // g++'s own symbol _$_22cFEStateOnlineMainMenu (the retail label renamed)
    virtual void onUpdate();
    virtual void onCreateScreen();
    virtual void onWidgetCreate(cUIThing* obj);
    virtual void fillHelpPopup(cFEStateNetHelpPopup* popup);
    virtual void onWidgetEvent(cUIThing* pWidget, unsigned int Event);
    void onLogOffPopupEvent(cUIState* popup, int event);
    void onDisconnectPopupEvent(cUIState* popup, int event);
    virtual int onNetEvent(int msgId, void* data);
    virtual void onPopupEvent(cUIState* pPopup, unsigned int Event);
};

CHECK_SIZE(cFEStateOnlineMainMenu, 0x6D0);

RETAIL_VTABLE_ALIAS("_vt$22cFEStateOnlineMainMenu", "cFEStateOnlineMainMenu_vtbl")

#endif /* FE_FESTATEONLINEMAINMENU_H */
