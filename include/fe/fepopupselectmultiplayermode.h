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
#include "bx/hashvalue.h"
#include "ui/uiengine.h"
#include "ui/uiscreen.h"
#include "ui/uimenu.h"
#include "ui/uithing.h"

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
#if !RETAIL_VTABLES
    // Host build: the constructor the main menu inlines (retail has no out-of-line copy).
    cFEPopupSelectMultiplayerMode(cUIEngine* engine, cUIState* parent) : cUIState(engine, parent), mMultiMode(0)
    {
    }
#endif
    virtual ~cFEPopupSelectMultiplayerMode() {}
    virtual void onCreateScreen()
    {
        int hash = GetHashValue32("86multiplayermode");
        mHashName = hash;
        cUIScreen* screen = mpEngine->addScreenByHashName(this, hash, 0);
        mpScreen = screen;
        if (screen != 0) {
            screen->playFrame(0, 0);
        }
    }
    virtual void onWidgetCreate(cUIThing* item)
    {
        int itemHash = item->mHashName;
        if (itemHash == GetHashValue32("menu0000")) {
            item->mAttr.mOrientation = cUIThing::kORIENTATION_VERTICAL;
            ((cUIMenu*)item)->setScrollableMenu(2);
            item->mAttr.mWrap = true;
            return;
        }
        int itemHash2 = item->mHashName;
        if (itemHash2 == GetHashValue32("0")) {
            item->mMiscData = 0;
            return;
        }
        int itemHash3 = item->mHashName;
        if (itemHash3 == GetHashValue32("1")) {
            item->mMiscData = 1;
        }
    }
    virtual bool onLoseTransition() { return true; }
    virtual void onWidgetEvent(cUIThing* pWidget, unsigned int Event)
    {
        switch (Event) {
        case cUIState::kONNEXT: {
            cUIEngine* engine = mpEngine;
            mMultiMode = 1;
            cFEPopupSelectMultiplayerMode::selectedMode = pWidget->mMiscData != 0;
            engine->mStateStack.pop(1);
            break;
        }
        case cUIState::kONPREV: {
            cUIEngine* engine = mpEngine;
            mMultiMode = 0;
            engine->mStateStack.pop(1);
            break;
        }
        }
    }
    virtual int onWidgetMenu(cUIMenu* menu, unsigned int key, unsigned int idx)
    {
        switch (key) {
        default:
            break;
        case cUIMenu::kSCROLLUPDATE:
        case cUIMenu::kSCROLLCHANGE:
        case cUIMenu::kONNEXT:
        case cUIMenu::kONPREVIOUS:
            if (key < cUIMenu::kONNEXT) {
                return 257;
            }
            break;
        case cUIMenu::kSCROLLUP:
            menu->setSelectedByIndex(idx - 1);
        case cUIMenu::kSCROLLDOWN:
            menu->setSelectedByIndex(idx + 1);
            break;
        }
        return 257;
    }
    virtual bool onGainTransition(bool) { return true; }
    // Overrides of base-class virtuals: the functions retail's vtable holds in their slots.
    virtual void* getData(int msg) __asm__("cFEPopupSelectMultiplayerMode_getData__FPv");

    static int selectedMode __asm__("cFEPopupSelectMultiplayerMode_selectedMode");
};

inline void* cFEPopupSelectMultiplayerMode::getData(int) { return (void*)mMultiMode; }

CHECK_OFFSET(cFEPopupSelectMultiplayerMode, mMultiMode, 0x048);
CHECK_SIZE(cFEPopupSelectMultiplayerMode, 0x4C);
// g++'s name for the retail vtable
RETAIL_VTABLE_ALIAS("_vt$29cFEPopupSelectMultiplayerMode", "cFEPopupSelectMultiplayerMode_vtbl")

extern void* cFEPopupSelectMultiplayerMode_vtbl[];

#endif
