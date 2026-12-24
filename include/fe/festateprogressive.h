#ifndef FE_FESTATEPROGRESSIVE_H
#define FE_FESTATEPROGRESSIVE_H
#pragma interface

// The start screen's progressive-scan question and the display-mode popup its answer pushes: two cUIState
// subclasses with no On Tour or preview counterpart, so both class names are the retail vtable labels' and the member
// names are ours.
//   [R] cStartScreen_load (main/loadscreens_prestart) allocates 72 bytes "cFEStateProgressive", runs
//       cUIState_cUIState and stores cFEStateProgressive_vtbl; cFEStateProgressive_onWidgetEvent (main/ssxappdtor)
//       allocates 0x50 bytes, runs cUIState_cUIState, stores cUIStateDisplayModePopup_vtbl and the flag at 0x48.
//   [U] the methods (main/ssxappdtor, fe/festateloadhint).
// Both vtables have cUIState's 24 slots; the destructors are C functions on the PS2 (they tail-call the cUIState
// destructor _$_8cUIState with the flags passed through, with no store of their own vptr).

#include "layout.h"
#include "vtable.h"
#include "ui/uistate.h"

struct cUIEngine;
struct cUIMenu;
struct cUIThing;

// cFEStateProgressive: asks whether to display the game in progressive scan. Size 0x48 = cUIState ([R] the
// allocation); no data of its own.
struct cFEStateProgressive : public cUIState {
    // The PS2 builds it inline (cStartScreen_load); the host's start screen uses this.
    cFEStateProgressive(cUIEngine* engine) : cUIState(engine) {}
    // The cUIState virtuals it overrides (cFEStateProgressive_vtbl slots 1, 4, 19 and 20).
    virtual ~cFEStateProgressive();  // 1 cFEStateProgressive__cFEStateProgressive__FPv (a C function on the PS2)
    virtual void onCreateScreen() __asm__("cFEStateProgressive_onCreateScreen");
    virtual void onWidgetEvent(cUIThing* pWidget, unsigned int Event) __asm__("cFEStateProgressive_onWidgetEvent");
    virtual int onWidgetMenu(cUIMenu* pMenu, unsigned int Event, unsigned int index)
        __asm__("cFEStateProgressive_onWidgetMenu");
};

CHECK_SIZE(cFEStateProgressive, 0x48);
RETAIL_VTABLE_ALIAS("_vt$19cFEStateProgressive", "cFEStateProgressive_vtbl")

// cUIStateDisplayModePopup: tells the player which display mode is now set. Size 0x50 ([R] the allocation).
struct cUIStateDisplayModePopup : public cUIState {
    signed char mInterlaced;        // 0x48 [R] cFEStateProgressive_onWidgetEvent: 0 for "yes" (progressive), else 1;
                                    //      [U] onCreateScreen picks the message by it, onUpdate sets it when the
                                    //      confirmation times out
    int mConfirmTimer;              // 0x4C [U] onCreateScreen starts it at 300; onUpdate counts it down and falls back
                                    //      to interlaced at 0

    // The PS2 builds it inline (cFEStateProgressive_onWidgetEvent); the host uses this. mConfirmTimer is set by
    // onCreateScreen.
    cUIStateDisplayModePopup(cUIEngine* engine, signed char interlaced) : cUIState(engine), mInterlaced(interlaced) {}
    // The cUIState virtuals it overrides (cUIStateDisplayModePopup_vtbl slots 1, 4, 12, 19 and 20).
    virtual ~cUIStateDisplayModePopup();    // 1 cUIStateDisplayModePopup__cUIStateDisplayModePopup__FPv (C, PS2)
    virtual void onCreateScreen() __asm__("cUIStateDisplayModePopup_onCreateScreen");
    virtual void onUpdate() __asm__("cUIStateDisplayModePopup_onUpdate");
    virtual void onWidgetEvent(cUIThing* pWidget, unsigned int Event) __asm__("cUIStateDisplayModePopup_onWidgetEvent");
    virtual int onWidgetMenu(cUIMenu* pMenu, unsigned int Event, unsigned int index)
        __asm__("cUIStateDisplayModePopup_onWidgetMenu");
};

CHECK_OFFSET(cUIStateDisplayModePopup, mInterlaced, 0x48);
CHECK_OFFSET(cUIStateDisplayModePopup, mConfirmTimer, 0x4C);
CHECK_SIZE(cUIStateDisplayModePopup, 0x50);
RETAIL_VTABLE_ALIAS("_vt$24cUIStateDisplayModePopup", "cUIStateDisplayModePopup_vtbl")

extern void* cFEStateProgressive_vtbl[];
extern void* cUIStateDisplayModePopup_vtbl[];

#endif
