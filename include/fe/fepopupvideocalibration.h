#ifndef FE_FEPOPUPVIDEOCALIBRATION_H
#define FE_FEPOPUPVIDEOCALIBRATION_H
#pragma interface

// cFEPopupVideoCalibration: a front-end state (a cUIState), 2 methods; allocated with cMemMan_alloc(76, "cFEPopupVideoCalibration").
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

struct cFEPopupVideoCalibration : public cUIState {
    // cUIState (ui/uistate.h, 0x48)
    // --- cFEPopupVideoCalibration
    char mImage;                    // 0x048 [O]
    char unk_049[0x3];              // 0x049 padding

    // Its state id (mHashName). [R] cFEStateOptionsGame_onWidgetEvent stores 27 after constructing it;
    // [U] cFEStateOptionsGame_onPopupEvent recognises the popup by it.
    enum { kStateID = 27 };

    // Methods bound to their retail symbols by asm labels.
#if !RETAIL_VTABLES
    // Host build: the constructor the options screens inline (retail has no out-of-line copy).
    cFEPopupVideoCalibration(cUIEngine* engine, cUIState* parent) : cUIState(engine, parent)
    {
        mHashName = kStateID;
    }
#endif
    virtual ~cFEPopupVideoCalibration();   // g++'s own symbol _$_24cFEPopupVideoCalibration (the retail label renamed)
    virtual void onCreateScreen() __asm__("cFEPopupVideoCalibration_onCreateScreen");
    virtual bool onInputBegin(cUIInput* in) __asm__("cFEPopupVideoCalibration_onInputBegin");
    // Overrides of base-class virtuals: the functions retail's vtable holds in their slots.
    virtual bool onGainTransition(bool bFirstTime) __asm__("cFEPopupVideoCalibration_onGainTransition");
    virtual bool onLoseTransition() __asm__("cFEPopupVideoCalibration_onLoseTransition");

    static char* widgetNames __asm__("cFEPopupVideoCalibration_widgetNames");
};

CHECK_OFFSET(cFEPopupVideoCalibration, mImage, 0x048);
CHECK_SIZE(cFEPopupVideoCalibration, 0x4C);
RETAIL_VTABLE_ALIAS("_vt$24cFEPopupVideoCalibration", "cFEPopupVideoCalibration_vtbl")

extern void* cFEPopupVideoCalibration_vtbl[];

#endif
