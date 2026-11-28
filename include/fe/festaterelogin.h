#ifndef FE_FESTATERELOGIN_H
#define FE_FESTATERELOGIN_H
#pragma interface

// cFEStateRelogin: the "reconnecting" screen, a cFEStateLogin (fe/festatelogin.h) that logs in again after the lobby
// connection dropped and returns to the online main menu. Its methods are in the splat units fe/festatetrophyroom (the
// engine ctor, onCreateScreen, the net and popup handlers) and fe/fepopupmisc (the no-argument ctor, the destructor,
// onLoseTransition).
//
// No members of its own: [R] cRealFE allocates 0x6D4 bytes (cMemMan_alloc(1748, "cFEStateRelogin")), cFEStateLogin's
// size. Its base is cFEStateLogin: [R] both ctors run cFEStateLogin's and the destructor ends in _$_13cFEStateLogin.
// The vptr (cUIState's, at 0x008) is cFEStateRelogin_vtbl; [R] the engine ctor stores mHashName 0x34. A real C++
// class (`#pragma interface`: no unit emits its vtable; the equate after the class binds g++'s name to the retail
// table).

#include "layout.h"
#include "fe/festatelogin.h"

struct cFEStateRelogin : public cFEStateLogin {
    // Methods bound to their retail symbols by asm labels.
    cFEStateRelogin(cUIEngine* pEngine) __asm__("cFEStateRelogin_cFEStateRelogin");
    cFEStateRelogin() __asm__("cFEStateRelogin_cFEStateRelogin1");
    virtual ~cFEStateRelogin();   // g++'s own symbol _$_15cFEStateRelogin (the retail label renamed)
    virtual bool onLoseTransition() __asm__("cFEStateRelogin_onLoseTransition__FPv");
    virtual void onCreateScreen() __asm__("cFEStateRelogin_onCreateScreen");
    virtual void onWidgetCreate(cUIThing* pWidget) __asm__("cFEStateRelogin_onWidgetCreate");
    virtual int onNetEvent(int msg, void* data) __asm__("cFEStateRelogin_onNetEvent");
    virtual void onPopupEvent(cUIState* popup, unsigned int event) __asm__("cFEStateRelogin_onPopupEvent");
    virtual void onVerifyPopupEvent(void* item, int msg) __asm__("cFEStateRelogin_onVerifyPopupEvent");
};

CHECK_SIZE(cFEStateRelogin, 0x6D4);

__asm__("_vt$15cFEStateRelogin = cFEStateRelogin_vtbl");   // g++'s name for the retail vtable

#endif /* FE_FESTATERELOGIN_H */
