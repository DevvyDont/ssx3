#ifndef FE_FEPOPUPSELECTMULTIPLAYERMODE_H
#define FE_FEPOPUPSELECTMULTIPLAYERMODE_H
#pragma interface

// cFEPopupSelectMultiplayerMode: a front-end state (a cUIState), 4 methods; allocated with cMemMan_alloc(76, "cFEPopupSelectMultiplayerMode").
// Size 0x4C [R] (the retail allocation; On Tour's is the same). Derives from cUIState (ui/uistate.h); member names,
// order and offsets are EA's, from SSX On Tour's PSP DWARF ([O]), and every retail access in the methods
// falls on a member start. Enums and bools are words; members of class type are byte arrays (type in
// the comment).

#include "layout.h"
#include "vtable.h"
#include "ui/uistate.h"

struct cListNode;
struct cUIEngine;
struct cUIScreen;
struct cUIState;

struct cFEPopupSelectMultiplayerMode : public cUIState {
    // cUIState (ui/uistate.h, 0x48)
    // --- cFEPopupSelectMultiplayerMode
    char mMultiMode;                // 0x048 [O]
    char unk_049[0x3];              // 0x049 padding

    // Methods bound to their retail symbols by asm labels.
    // g++'s own symbol _$_29cFEPopupSelectMultiplayerMode (the retail label renamed)
#if !RETAIL_VTABLES
    // Host build: the constructor the main menu inlines (retail has no out-of-line copy).
    cFEPopupSelectMultiplayerMode(cUIEngine* engine, cUIState* parent) : cUIState(engine, parent), mMultiMode(0)
    {
    }
#endif
    virtual ~cFEPopupSelectMultiplayerMode();
    virtual void onCreateScreen() __asm__("cFEPopupSelectMultiplayerMode_onCreateScreen");
    virtual void onWidgetCreate(cUIThing* item) __asm__("cFEPopupSelectMultiplayerMode_onWidgetCreate");
    virtual bool onLoseTransition() __asm__("cFEPopupSelectMultiplayerMode_onLoseTransition__FPv");
    virtual void onWidgetEvent(cUIThing* pWidget, unsigned int Event)
        __asm__("cFEPopupSelectMultiplayerMode_onWidgetEvent");
    virtual int onWidgetMenu(cUIMenu* menu, unsigned int key, unsigned int idx)
        __asm__("cFEPopupSelectMultiplayerMode_onWidgetMenu");
    virtual bool onGainTransition(bool) __asm__("cFEPopupSelectMultiplayerMode_onGainTransition__FPv");
    // Overrides of base-class virtuals: the functions retail's vtable holds in their slots.
    virtual void* getData(int msg) __asm__("cFEPopupSelectMultiplayerMode_getData__FPv");

    static int selectedMode __asm__("cFEPopupSelectMultiplayerMode_selectedMode");
};

CHECK_OFFSET(cFEPopupSelectMultiplayerMode, mMultiMode, 0x048);
CHECK_SIZE(cFEPopupSelectMultiplayerMode, 0x4C);
// g++'s name for the retail vtable
RETAIL_VTABLE_ALIAS("_vt$29cFEPopupSelectMultiplayerMode", "cFEPopupSelectMultiplayerMode_vtbl")

extern void* cFEPopupSelectMultiplayerMode_vtbl[];

#endif
