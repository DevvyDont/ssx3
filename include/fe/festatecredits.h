#ifndef FE_FESTATECREDITS_H
#define FE_FESTATECREDITS_H
#pragma interface

// cFEStateCredits: the credits screen (a cFEState): a scrolling text widget (mpTextScroll) with the Dolby icon, moved
// by mPixelDelta per frame. Methods in fe/festatecredits: constructors, onCreateScreen, onGainFocus, onUpdate,
// onRender2D, onInputBegin.
// Size 0x68 [R] (the retail allocation; On Tour's is the same). Derives from cFEState (fe/festate.h); member names,
// order and offsets are EA's, from SSX On Tour's PSP DWARF ([O]), and every retail access in the methods
// falls on a member start. Enums and bools are words; members of class type are byte arrays (type in
// the comment).

#include "layout.h"
#include "vtable.h"
#include "ui/uistate.h"
#include "fe/festate.h"

struct cListNode;
struct cUIEngine;
struct cUIIcon;
struct cUIScreen;
struct cUIState;
struct cUITextScroll;
struct cUIThing;

struct cFEStateCredits : public cFEState {
    // cFEState (fe/festate.h, no data of its own; [R] the destructor stores cFEState_vtbl), on top of
    // cUIState (ui/uistate.h, 0x48)
    // --- cFEStateCredits
    cUIThing* mpWidget;             // 0x048 [O]
    float mYpos;                    // 0x04C [O]
    float mDeltaY;                  // 0x050 [O]
    int mMaxLines;                  // 0x054 [O]
    cUIIcon* mpDolbyIcon;           // 0x058 [O]
    cUITextScroll* mpTextScroll;    // 0x05C [O]
    int mPixelOffset;               // 0x060 [O]
    int mPixelDelta;                // 0x064 [O]

    cFEStateCredits() : cFEState(0) {}
    cFEStateCredits(cUIEngine* engine);
    // onCreateScreen stays a C function (cFEStateCredits::onCreateScreen): declared first, it is the vtable's key
    // function, which keeps the vtable out of the units defining the other overrides
    virtual void onCreateScreen();
    virtual void onGainFocus(cUIState* pPrevState);
    virtual void onRender2D();
    virtual void onUpdate();
    virtual bool onInputBegin(cUIInput* pInput);
    virtual int onWidgetMenu(cUIMenu* pMenu, unsigned int Event, unsigned int);
    virtual void onWidgetEvent(cUIThing* item, unsigned int msg);
    virtual ~cFEStateCredits();   // g++'s own symbol _$_15cFEStateCredits (the retail label renamed)
};

CHECK_OFFSET(cFEStateCredits, mpWidget, 0x048);
CHECK_OFFSET(cFEStateCredits, mYpos, 0x04C);
CHECK_OFFSET(cFEStateCredits, mDeltaY, 0x050);
CHECK_OFFSET(cFEStateCredits, mMaxLines, 0x054);
CHECK_OFFSET(cFEStateCredits, mpDolbyIcon, 0x058);
CHECK_OFFSET(cFEStateCredits, mpTextScroll, 0x05C);
CHECK_OFFSET(cFEStateCredits, mPixelOffset, 0x060);
CHECK_OFFSET(cFEStateCredits, mPixelDelta, 0x064);
CHECK_SIZE(cFEStateCredits, 0x68);
RETAIL_VTABLE_ALIAS("_vt$15cFEStateCredits", "cFEStateCredits_vtbl")

#endif
