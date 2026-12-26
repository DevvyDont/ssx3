#ifndef FE_OVSTATEPREEVENT_H
#define FE_OVSTATEPREEVENT_H
#pragma interface

// The overlays before an event. cOVState_HEAT_PREEVENT (overlay id 8) is a race's, cOVState_FREESTYLE_PREEVENT (9) a
// scored event's, cOVState_CHALLENGE_PREEVENT (20) a rival's or a peak challenge's, cOVState_MULTI_PREEVENT (21) that
// of
// two players. None has members: 0x9C bytes each. The names are from their retail vtables; three of the vtables reuse
// cOVTemplate_Simple's onWidgetEvent and onWidgetMenu, so they derive from it. The code: src/fe/ovstatepreevent.cpp.
//
// Its own members are at their retail offsets. Evidence tags:
//   [R] retail's constructors (the cOVState part is inlined: mOVID, mDoneTransition, mAllowPauseMenu, mRemovePDA,
//       mszChatBuff, vptr), destructors and the cMemMan_alloc(size, "cOVStateOverlay") sizes in
//       cOVStateManager_triggerOverlay / cOVStateManager_triggerPopup (fe/ovstates.cpp);
//   [P] the July 2003 preview's inline accessors (inherited cUIState/cOVState fields only; see ui/uistate.h);
//   [U] how retail code uses the field (C in src/fe/ovstatepause.cpp, and the asm);
//   [O] SSX On Tour's DWARF (builds/x/ontour_kor/dwarf/types.h): member names and order. On Tour's cOVState is
//       0x90 (retail 0x9C) and its bools are 1 byte (retail's are words), so its offsets are not used.

#include "layout.h"
#include "vtable.h"
#include "ui/uistate.h"
#include "fe/ovstate.h"
#include "fe/ovtemplatedialog.h"

struct cListNode;
struct cUIEngine;
struct cUIState;
struct cUIScreen;

struct cOVState_HEAT_PREEVENT : public cOVTemplate_Simple {
    // cUIState (ui/uistate.h, 0x48): the vptr at 0x008:
    //   [R] cOVState_HEAT_PREEVENT_vtbl, stored after cOVState_vtbl by the constructor
    // cOVState_HEAT_PREEVENT's notes on cUIState's fields:
    //   mpEngine: [U] cUIEngine_addScreenByHashName(mpEngine, ...)
    //   mpScreen: [U] onCreateScreen stores the screen; widget lookups go through it
    // cOVState (fe/ovstate.h, 0x9C)
    // --- cOVTemplate_Simple (vtable 0x474D30; On Tour 0x90): no members

    // Methods bound to their retail symbols by asm labels.
    cOVState_HEAT_PREEVENT(cUIEngine* engine, tOVStateEnum overlayId) : cOVTemplate_Simple(engine, overlayId) {}
    virtual ~cOVState_HEAT_PREEVENT() {}
    virtual void onUpdate();
    virtual void onGainFocus(cUIState*);
    virtual void onCreateScreen();
    virtual void onLoseFocus(cUIState* pNextState);
};

CHECK_SIZE(cOVState_HEAT_PREEVENT, 0x9C);
RETAIL_VTABLE_ALIAS("_vt$22cOVState_HEAT_PREEVENT", "cOVState_HEAT_PREEVENT_vtbl")

// cOVState_FREESTYLE_PREEVENT: overlay id 9, the freestyle pre-event screen (onCreateScreen adds "41freestyle_pre").
struct cOVState_FREESTYLE_PREEVENT : public cOVTemplate_Simple {
    // the vptr: [R] cOVState_FREESTYLE_PREEVENT_vtbl, stored after cOVState_vtbl by the constructors
    cOVState_FREESTYLE_PREEVENT(cUIEngine* engine, tOVStateEnum overlayId) : cOVTemplate_Simple(engine, overlayId) {}
    virtual ~cOVState_FREESTYLE_PREEVENT() {}
    virtual void onCreateScreen();
    virtual void onGainFocus(cUIState* pPrevState);
};

CHECK_SIZE(cOVState_FREESTYLE_PREEVENT, 0x9C);
RETAIL_VTABLE_ALIAS("_vt$27cOVState_FREESTYLE_PREEVENT", "cOVState_FREESTYLE_PREEVENT_vtbl")

// cOVState_CHALLENGE_PREEVENT: overlay id 20, the rival / peak challenge pre-event screen ("68rival_pre").
struct cOVState_CHALLENGE_PREEVENT : public cOVState {
    // the vptr: [R] cOVState_CHALLENGE_PREEVENT_vtbl, stored after cOVState_vtbl by the constructors
    cOVState_CHALLENGE_PREEVENT(cUIEngine* engine, tOVStateEnum overlayId) : cOVState(engine, overlayId) {}
    virtual ~cOVState_CHALLENGE_PREEVENT() {}
    virtual bool onGainTransition(bool firstTime);
    virtual void onWidgetEvent(cUIThing* widget, unsigned int event);
    // Overrides of base-class virtuals: the functions retail's vtable holds in their slots.
    virtual void onCreateScreen();
    virtual int onWidgetMenu(cUIMenu* pMenu, unsigned int Event, unsigned int index);
};

CHECK_SIZE(cOVState_CHALLENGE_PREEVENT, 0x9C);
RETAIL_VTABLE_ALIAS("_vt$27cOVState_CHALLENGE_PREEVENT", "cOVState_CHALLENGE_PREEVENT_vtbl")

// cOVState_MULTI_PREEVENT: overlay id 21, the multiplayer pre-event screen (onCreateScreen adds "50multifs_pre").
struct cOVState_MULTI_PREEVENT : public cOVTemplate_Simple {
    // the vptr: [R] cOVState_MULTI_PREEVENT_vtbl, stored after cOVState_vtbl by the constructors
    cOVState_MULTI_PREEVENT(cUIEngine* engine, tOVStateEnum overlayId) : cOVTemplate_Simple(engine, overlayId) {}
    virtual ~cOVState_MULTI_PREEVENT() {}
    virtual void onCreateScreen();
    virtual void onGainFocus(cUIState* pPrevState);
    virtual bool onGainTransition(bool bFirstTime);
    virtual void onLoseFocus(cUIState* pNextState);
    virtual void onUpdate();
};

CHECK_SIZE(cOVState_MULTI_PREEVENT, 0x9C);
RETAIL_VTABLE_ALIAS("_vt$23cOVState_MULTI_PREEVENT", "cOVState_MULTI_PREEVENT_vtbl")

extern char cOVState_CHALLENGE_PREEVENT_vtbl[];
extern char cOVState_FREESTYLE_PREEVENT_vtbl[];
extern char cOVState_HEAT_PREEVENT_vtbl[];
extern char cOVState_MULTI_PREEVENT_vtbl[];

#endif /* FE_OVSTATEPREEVENT_H */
