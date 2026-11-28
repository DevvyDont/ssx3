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
#include "fe/festatenet.h"

struct cFEStateOnlineMainMenu : public cFEStateNet {
    // Methods bound to their retail symbols by asm labels.
    cFEStateOnlineMainMenu(cUIEngine* pEngine) __asm__("cFEStateOnlineMainMenu_cFEStateOnlineMainMenu");
    cFEStateOnlineMainMenu() __asm__("cFEStateOnlineMainMenu_cFEStateOnlineMainMenu1");
    virtual ~cFEStateOnlineMainMenu();   // g++'s own symbol _$_22cFEStateOnlineMainMenu (the retail label renamed)
    virtual void onUpdate() __asm__("cFEStateOnlineMainMenu_onUpdate__FPv");
    virtual void onCreateScreen() __asm__("cFEStateOnlineMainMenu_onCreateScreen");
    virtual void onWidgetCreate(cUIThing* obj) __asm__("cFEStateOnlineMainMenu_onWidgetCreate");
    virtual void fillHelpPopup(cFEStateNetHelpPopup* popup) __asm__("cFEStateOnlineMainMenu_fillHelpPopup");
    virtual void onWidgetEvent(cUIThing* pWidget, unsigned int Event) __asm__("cFEStateOnlineMainMenu_onWidgetEvent");
    void onLogOffPopupEvent(cUIState* popup, int event) __asm__("cFEStateOnlineMainMenu_onLogOffPopupEvent");
    void onDisconnectPopupEvent(cUIState* popup, int event) __asm__("cFEStateOnlineMainMenu_onDisconnectPopupEvent");
    virtual int onNetEvent(int msgId, void* data) __asm__("cFEStateOnlineMainMenu_onNetEvent");
    virtual void onPopupEvent(cUIState* pPopup, unsigned int Event) __asm__("cFEStateOnlineMainMenu_onPopupEvent");
};

CHECK_SIZE(cFEStateOnlineMainMenu, 0x6D0);

__asm__("_vt$22cFEStateOnlineMainMenu = cFEStateOnlineMainMenu_vtbl");   // g++'s name for the retail vtable

#endif /* FE_FESTATEONLINEMAINMENU_H */
