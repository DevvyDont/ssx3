#ifndef FE_FESTATE_H
#define FE_FESTATE_H
#pragma interface

// cFEState: the base of most front-end menu states (cFEStateOptions*, cFEStateCharSelect, cFEStateProfileSelect,
// cFEStateSelectMultiplayerMode, ...): a cUIState that keeps each menu's selected entry in the front end's flow state
// (onGainFocus restores the "Menu" widget's selection from cFEFlowState entry (signed char)mHashName, onLoseFocus saves
// it) and sets the controller filter / mask through the front end's custom interface. It adds no data.
// EA's source file is not known (On Tour: fe/all_in_one_fe). Retail code: cFEState::onGainFocus / cFEState::onLoseFocus
// in fe/festatestore (0x00186518, 0x001865A8); the ctors cFEState_cFEState (engine 0), cFEState_cFEState1 (pEngine) and
// cFEState_cFEState2 (pEngine, pParent: cUIState_cUIState1), the dtor cFEState::~cFEState and setControllerFilter /
// setControllerMask in fe/all_in_one_festate (0x001DD6A8 ... 0x001DD800).
//
// Size 0x48:
//   [O] On Tour's class is 0x48 (no members of its own);
//   [R] the ctors write only the cUIState part and the vptr; every subclass's own members start at 0x48 (e.g.
//       cFEStateOptions' mbToSaveOptionScreen, fe/festateoptions.h). Retail never allocates a plain cFEState.
// Base: cUIState (ui/uistate.h, 0x48) : cListNode (vptr at 0x8). Vtable cFEState_vtbl (0x0046D0D0, 24 slots: 1 dtor
// cFEState::~cFEState, 6 onGainFocus, 11 onLoseFocus; the rest cUIState's / cListNode's). The ctors run a cUIState ctor
// and store cFEState_vtbl; the dtor stores it again and runs cUIState__cUIState. Subclass dtors (e.g.
// cFEStateProfileSelect's) store cFEState_vtbl before cUIState__cUIState: that is how a subclass shows this base.
//
// Derives from cUIState (ui/uistate.h); its own members at their retail offsets. Evidence tags: [R] retail's
// constructors / destructor / allocation; [U] how retail code uses the field (the C bodies
// named above and the asm); [O] SSX On Tour's DWARF (builds/x/ontour_kor/dwarf/types.h): names, types and order.

#include "layout.h"
#include "vtable.h"
#include "ui/uistate.h"
#include "util/list.h"

struct cListNode;
struct cUIEngine;
struct cUIState;
struct cUIScreen;

// A front-end state's id: its mHashName, and what an options menu row's mMiscData names (names ours, after the classes
// cFECustom::getNextState makes for them). Only the ids used by name are listed.
enum eFEStateID {
    kFESTATE_VIDEOPLAYER = 6,
    kFESTATE_CHAREQUIP = 14,
    kFESTATE_OPTIONS = 24,
    kFESTATE_OPTIONS_GAME = 28,
    kFESTATE_OPTIONS_SOUND = 29,
    kFESTATE_OPTIONS_HUD = 30,
    kFESTATE_OPTIONS_CONTROLLER = 31,
    kFESTATE_OPTIONS_SAVELOAD = 32,
    kFESTATE_OPTIONS_DEVICESELECT = 33,
    kFESTATE_OPTIONS_SAVE = 34,         // the device select screen, opened to save
    kFESTATE_CREDITS = 36,
    kFESTATE_MOUNTAINROOM = 43,
    kFESTATE_PEAKROOM = 44,
    kFESTATE_TROPHYROOM = 45,
    kFESTATE_REWARDSROOM = 46,
    kFESTATE_REWARDGALLERY = 47,
    kFESTATE_PREVIEWREWARD = 48,
    kFESTATE_NETCONFIG = 49,
    kFESTATE_LOGIN = 51,
    kFESTATE_CHALLENGE = 63,
    kFESTATE_CHALLENGERECEIVED = 64,
    kFESTATE_AUTHENTICATION = 68,
    kFESTATE_IPSETTINGS = 69,
    kFESTATE_NETMESSENGER = 70,
    kFESTATE_CREATEACCOUNT1 = 77,
    kFESTATE_CREATEACCOUNT2 = 78,
    kFESTATE_CREATEACCOUNT3 = 79,
    kFESTATE_EDITACCOUNT = 80
};

struct cUIThing;

struct cFEState : public cUIState {
    // cUIState (ui/uistate.h, 0x48): the vptr at 0x008:
    //   [R] cFEState_vtbl (ctors, dtor)
    // cFEState's notes on cUIState's fields:
    //   mHashName: [U] onGainFocus / onLoseFocus read its low byte (lb 0xC, = (signed char)mHashName) as the
    //       flow-state index
    //   mpEngine: [U] setControllerFilter / setControllerMask call the engine's custom interface (its first word, a
    //       cFECustom)
    //   mCtrlBits: [U] setControllerFilter stores the mask of the controllers not taken by users 0 .. n-1 (sb)
    //   mScreens: [U] onGainFocus / onLoseFocus look "Menu" up on cList::first(&mScreens)

    cFEState() RETAIL_CTOR_NAME("cFEState_cFEState");
    cFEState(cUIEngine* engine) RETAIL_CTOR_NAME("cFEState_cFEState1");
    cFEState(cUIEngine* engine, cUIState* parent) RETAIL_CTOR_NAME("cFEState_cFEState2");

    void setControllerFilter(signed char n);
    void setControllerMask(signed char userNum, signed char controllerNum);
    virtual ~cFEState() {}
    virtual void onGainFocus(cUIState* pPrevState);
    virtual void onLoseFocus(cUIState*);
};

inline cFEState::cFEState() : cUIState(0) {}
inline cFEState::cFEState(cUIEngine* engine) : cUIState(engine) {}
inline cFEState::cFEState(cUIEngine* engine, cUIState* parent) : cUIState(engine, parent) {}

CHECK_SIZE(cFEState, 0x48);

// Greys a row out and makes it unselectable (fe/festateruleselect).
extern "C" void DisableTextWidget(cUIThing* widget);
RETAIL_VTABLE_ALIAS("_vt$8cFEState", "cFEState_vtbl")

extern void* cFEState_vtbl[];

#endif /* FE_FESTATE_H */
