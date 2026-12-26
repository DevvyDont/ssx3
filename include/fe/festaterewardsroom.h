#ifndef FE_FESTATEREWARDSROOM_H
#define FE_FESTATEREWARDSROOM_H
#pragma interface

// cFEStateRewardsRoom: a front-end state (a cFEState), 7 methods; allocated with cMemMan_alloc(80, "cFEStateRewardsRoom").
// Size 0x50 [R] (the retail allocation; On Tour's is the same). Derives from cFEState (fe/festate.h); member names,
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

struct cUIText;

struct cFEStateRewardsRoom : public cFEState {
    // cFEState (fe/festate.h, no data of its own; [R] the destructor stores cFEState_vtbl), on top of
    // cUIState (ui/uistate.h, 0x48)
    // --- cFEStateRewardsRoom
    int mCharID;                    // 0x048 [O]
    int mInStore;                   // 0x04C [O] bool

    cFEStateRewardsRoom(cUIEngine* pEngine, signed char userNum, int inStore);
    cFEStateRewardsRoom();
    int isInStore();
    void setRewardsWidgetText(int rewardType, cUIText* text);
    virtual ~cFEStateRewardsRoom();   // g++'s own symbol _$_19cFEStateRewardsRoom (the retail label renamed)
    virtual void onCreateScreen();
    virtual void onWidgetCreate(cUIThing* pWidget);
    virtual void onWidgetEvent(cUIThing* pWidget, unsigned int Event);
    virtual int onWidgetMenu(cUIMenu* pMenu, unsigned int key, unsigned int);
};

CHECK_OFFSET(cFEStateRewardsRoom, mCharID, 0x048);
CHECK_OFFSET(cFEStateRewardsRoom, mInStore, 0x04C);
CHECK_SIZE(cFEStateRewardsRoom, 0x50);
RETAIL_VTABLE_ALIAS("_vt$19cFEStateRewardsRoom", "cFEStateRewardsRoom_vtbl")

#endif
