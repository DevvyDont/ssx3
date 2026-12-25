#ifndef FE_FESTATEMPCIRCUIT_H
#define FE_FESTATEMPCIRCUIT_H
#pragma interface

// cFEStateMPCircuit: a front-end state (a cFEState), 5 methods; allocated with cMemMan_alloc(72, "cFEStateMPCircuit").
// Size 0x48 [R] (the retail allocation; On Tour's is the same). Derives from cFEState (fe/festate.h); member names,
// order and offsets are EA's, from SSX On Tour's PSP DWARF ([O]), and every retail access in the methods
// falls on a member start. Enums and bools are words; members of class type are byte arrays (type in
// the comment).

#include "layout.h"
#include "vtable.h"
#include "ui/uistate.h"
#include "fe/festate.h"

struct cListNode;
struct cUIEngine;
struct cUIScreen;
struct cUIState;

struct cFEStateMPCircuit : public cFEState {
    // cFEState (fe/festate.h, no data of its own; [R] the destructor stores cFEState_vtbl), on top of
    // cUIState (ui/uistate.h, 0x48)
    // --- cFEStateMPCircuit

    cFEStateMPCircuit(cUIEngine* engine);
    cFEStateMPCircuit();
    virtual ~cFEStateMPCircuit();   // g++'s own symbol _$_17cFEStateMPCircuit (the retail label renamed)
    virtual void onCreateScreen();
    virtual void onWidgetEvent(cUIThing* item, unsigned int msg);
    void initCircuitList();
    void updateWidget();
    virtual void onWidgetCreate(cUIThing*);
    virtual void onGainFocus(cUIState* pPreSt);
    static int getCircuitEvent();
    static unsigned int getTopUnlockedPeakNum();
};

CHECK_SIZE(cFEStateMPCircuit, 0x48);
RETAIL_VTABLE_ALIAS("_vt$17cFEStateMPCircuit", "cFEStateMPCircuit_vtbl")

#endif
