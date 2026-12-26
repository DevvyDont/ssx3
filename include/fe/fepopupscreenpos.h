#ifndef FE_FEPOPUPSCREENPOS_H
#define FE_FEPOPUPSCREENPOS_H
#pragma interface

// cFEPopupScreenPos: a front-end state (a cUIState), 3 methods; allocated with cMemMan_alloc(84, "cFEPopupScreenPos").
// Size 0x54 [R] (the retail allocation; On Tour's is the same). Derives from cUIState (ui/uistate.h); member names,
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

struct cFEPopupScreenPos : public cUIState {
    // cUIState (ui/uistate.h, 0x48)
    // --- cFEPopupScreenPos
    int mX;                         // 0x048 [O]
    int mY;                         // 0x04C [O]
    char mAccept;                   // 0x050 [O]
    char unk_051[0x3];              // 0x051 padding

    // Methods bound to their retail symbols by asm labels.
    // Inline: retail has no copy of it.
    cFEPopupScreenPos(cUIEngine* engine, cUIState* parent) : cUIState(engine, parent)
    {
        mX = mY = 0;
        mAccept = 0;
    }
    virtual ~cFEPopupScreenPos() {}
    virtual void onCreateScreen();
    virtual void onUpdate();
    virtual bool onLoseTransition() { return true; }
    // Overrides of base-class virtuals: the functions retail's vtable holds in their slots.
    virtual void* getData(int msg) __asm__("cFEPopupScreenPos_getData");
};

inline void* cFEPopupScreenPos::getData(int msg)
{
    switch (msg) {
    case 0:
        return (void*)mX;
    case 1:
        return (void*)mY;
    }
    return (void*)mAccept;
}

CHECK_OFFSET(cFEPopupScreenPos, mX, 0x048);
CHECK_OFFSET(cFEPopupScreenPos, mY, 0x04C);
CHECK_OFFSET(cFEPopupScreenPos, mAccept, 0x050);
CHECK_SIZE(cFEPopupScreenPos, 0x54);
RETAIL_VTABLE_ALIAS("_vt$17cFEPopupScreenPos", "cFEPopupScreenPos_vtbl")

extern void* cFEPopupScreenPos_vtbl[];

#endif
