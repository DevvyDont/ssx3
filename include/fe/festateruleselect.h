#ifndef FE_FESTATERULESELECT_H
#define FE_FESTATERULESELECT_H
#pragma interface

// cFEStateRuleSelect: the rule select screen (a cFEState); cFEReal creates it with cMemMan_alloc(156, "cFEStateRuleSelect").
// Size 0x9C [R] (the retail allocation; On Tour's is the same). Derives from cFEState (fe/festate.h); member names,
// order and offsets are EA's, from SSX On Tour's PSP DWARF ([O]), and every retail access in the methods
// falls on a member start. Enums and bools are words; members of class type are byte arrays (type in
// the comment).

#include "layout.h"
#include "vtable.h"
#include "ui/uistate.h"
#include "fe/festate.h"
#include "fe/festatenet.h" // tFEStateNetMsgList (cFEStateBraggingRights's cFEStateNet base)

struct cListNode;
struct cUIEngine;
struct cUIPair;
struct cUIScreen;
struct cUIState;

struct cFEStateRuleSelect : public cFEState {
    // cFEState (fe/festate.h, no data of its own; [R] the destructor stores cFEState_vtbl), on top of
    // cUIState (ui/uistate.h, 0x48)
    // --- cFEStateRuleSelect
    char* mpGameEventMapping;        // 0x048 [O]
    int mCurrentMenuEnableState;     // 0x04C [O]
    char mcArraySize;                // 0x050 [O]
    char mcRuleConflictRefTable[15]; // 0x051 [O]
    cUIPair* mpMenuItemTable[15];    // 0x060 [O]

    // Methods bound to their retail symbols by asm labels.
    cFEStateRuleSelect(cUIEngine* engine) __asm__("cFEStateRuleSelect_cFEStateRuleSelect");
    cFEStateRuleSelect() __asm__("cFEStateRuleSelect_cFEStateRuleSelect1");
    void setupMenu(signed char first) __asm__("cFEStateRuleSelect_setupMenu");
    void updateBE(int idx, int ruleValue) __asm__("cFEStateRuleSelect_updateBE");
    int getBEData(int rule) __asm__("cFEStateRuleSelect_getBEData");
    void checkConflictForMenu(cUIListBox* item) __asm__("cFEStateRuleSelect_checkConflictForMenu");
    void updateMenuColor() __asm__("cFEStateRuleSelect_updateMenuColor");
    virtual ~cFEStateRuleSelect();   // g++'s own symbol _$_18cFEStateRuleSelect (the retail label renamed)
    virtual void onCreateScreen() __asm__("cFEStateRuleSelect_onCreateScreen");
    virtual void onWidgetEvent(cUIThing* msg, unsigned int type) __asm__("cFEStateRuleSelect_onWidgetEvent");
    virtual int onWidgetPair(cUIPair* msg, unsigned int) __asm__("cFEStateRuleSelect_onWidgetPair");
    virtual int onWidgetMenu(cUIMenu* pMenu, unsigned int type, unsigned int idx)
        __asm__("cFEStateRuleSelect_onWidgetMenu");
    virtual void onGainFocus(cUIState*) __asm__("cFEStateRuleSelect_onGainFocus__FPv");

    static char bigAirRuleList[8] __asm__("cFEStateRuleSelect_bigAirRuleList");
    static char raceRuleList[11] __asm__("cFEStateRuleSelect_raceRuleList");
    static char rivalPointsRuleList[8] __asm__("cFEStateRuleSelect_rivalPointsRuleList");
    static char rivalTimeRuleList[11] __asm__("cFEStateRuleSelect_rivalTimeRuleList");
    static char slopestyleRuleList[10] __asm__("cFEStateRuleSelect_slopestyleRuleList");
    static char superpipeRuleList[8] __asm__("cFEStateRuleSelect_superpipeRuleList");
    static char* ruleHelpTextIDs[] __asm__("cFEStateRuleSelect_ruleHelpTextIDs");
    static char* ruleTextIDs[] __asm__("cFEStateRuleSelect_ruleTextIDs");
    static int ruleCompatMasks[] __asm__("cFEStateRuleSelect_ruleCompatMasks");
    static signed char ruleKindTable[] __asm__("cFEStateRuleSelect_ruleKindTable");
};

CHECK_OFFSET(cFEStateRuleSelect, mpGameEventMapping, 0x048);
CHECK_OFFSET(cFEStateRuleSelect, mCurrentMenuEnableState, 0x04C);
CHECK_OFFSET(cFEStateRuleSelect, mcArraySize, 0x050);
CHECK_OFFSET(cFEStateRuleSelect, mcRuleConflictRefTable, 0x051);
CHECK_OFFSET(cFEStateRuleSelect, mpMenuItemTable, 0x060);
CHECK_SIZE(cFEStateRuleSelect, 0x9C);
RETAIL_VTABLE_ALIAS("_vt$18cFEStateRuleSelect", "cFEStateRuleSelect_vtbl")

// ---------------------------------------------------------------------------------------------------------------------
// cBraggingRightsMenu: one player's column of the bragging-rights screen (a cUIMenu, its group and up to eight list
// boxes, one per rule). Embedded twice in cFEStateBraggingRights.
// Size 0x34: [R] cFEStateBraggingRights_cFEStateBraggingRights constructs mMenuCtrl[2] with a 0x34 stride (0x6D0, 0x704;
// cFEStateBraggingRights's next member is at 0x738); [O] On Tour's class is 0x34 too. It has virtuals (EA's
// ~cBraggingRightsMenu): g++ 2.95 puts the vptr after the data, at 0x30.
// [R] the ctor cBraggingRightsMenu_cBraggingRightsMenu (fe/festateruleselect 0x001926F0) stores its vtable
// _vt$19cBraggingRightsMenu = cBraggingRightsMenu_vtbl (1 slot: the destructor _$_19cBraggingRightsMenu, in
// fe/all_in_one_festate) at 0x30 and zeroes 0x0, 0x4, the eight list boxes, 0x28 and 0x2C.

struct cUIMenu;
struct cUIGroup;
struct cUIListBox;

class cBraggingRightsMenu {
public:
    cUIMenu* mpPlayerMenu;          // 0x000 [O]; [R] 0; [U] setMenuItemColor reads it
    cUIGroup* mpGroup;              // 0x004 [O]; [R] 0; [U] cFEStateBraggingRights_onWidgetCreate stores the player's
                                    //       group
    cUIListBox* mpListBox[8];       // 0x008 [O]; [R] all 0 (loop from 0x24 down); [U] setConfirmed / setMenuItemColor /
                                    //       setEnableItem walk them, findListBoxP searches them, onWidgetCreate stores them
    int mbConfirmed;                // 0x028 [O] (bool); [R] 0; [U] setConfirmed stores it; cFEStateBraggingRights's
                                    //       onGainFocus / onWidgetEvent / onWidgetMenu / updateConfirmedState test it
    int mcItemEnableFlag;           // 0x02C [O]; [R] 0; [U] setEnableFlag stores it, isItemEnable / setEnableItem test its
                                    //       bits
    // 0x030: the vptr. [R] _vt$19cBraggingRightsMenu cBraggingRightsMenu_vtbl (the ctor; the dtor stores it again):
    cBraggingRightsMenu() __asm__("cBraggingRightsMenu_cBraggingRightsMenu");
    virtual ~cBraggingRightsMenu();   // 1 g++'s own symbol _$_19cBraggingRightsMenu (fe/all_in_one_festate)

    // Methods bound to their retail symbols by asm labels.
    void setConfirmed(int enabled) __asm__("cBraggingRightsMenu_setConfirmed");
    void setMenuItemColor() __asm__("cBraggingRightsMenu_setMenuItemColor");
    int findListBoxP(cUIListBox* val) __asm__("cBraggingRightsMenu_findListBoxP");
    bool isItemEnable(int itemIndex) __asm__("cBraggingRightsMenu_isItemEnable");
    void setEnableFlag(int val) __asm__("cBraggingRightsMenu_setEnableFlag__FPvi");
    void setEnableItem(cUIScreen* screen) __asm__("cBraggingRightsMenu_setEnableItem");

    // findListBoxP's "not one of mine" result (names ours): [U] cBraggingRightsMenu_findListBoxP returns it when no
    // mpListBox entry matches.
    enum { kNotFound = -1 };
};

CHECK_OFFSET(cBraggingRightsMenu, mpPlayerMenu, 0x000);
CHECK_OFFSET(cBraggingRightsMenu, mpGroup, 0x004);
CHECK_OFFSET(cBraggingRightsMenu, mpListBox, 0x008);
CHECK_OFFSET(cBraggingRightsMenu, mbConfirmed, 0x028);
CHECK_OFFSET(cBraggingRightsMenu, mcItemEnableFlag, 0x02C);
CHECK_SIZE(cBraggingRightsMenu, 0x34);
RETAIL_VTABLE_ALIAS("_vt$19cBraggingRightsMenu", "cBraggingRightsMenu_vtbl")

// EA's eBRAGRIGHTs: one bragging-rights rule (cFEStateBraggingRights::updateBE's `which`, the rule ids of
// cFEStateBraggingRights::mpGameEventMapping). [O] On Tour's enum eBRAGRIGHTs, names and values; [U] retail fits:
// updateBE / cFEStateBraggingRights_getBEData write / read the other player's HeadStartSecs (0), StartFullBoost (1),
// FastRecovery (2) and StartingPoints (7) (tBEBraggingRights, be/beintoption.h) and the player's own NoUberTricks (3),
// LooseAdrenalin (4), Level1Character (5) and HalfPoints (6); onCreateScreen fills rule 0 with Off / 5s .. 20s,
// rule 7 with Off / 3000 / 5000 and the others with No / Yes.
enum eBRAGRIGHTs {
    kBRAGRIGHTS_GIVEHEADSTART = 0, kBRAGRIGHTS_GIVEFULLBOOST = 1, kBRAGRIGHTS_GIVEFASTRECOVERY = 2,
    kBRAGRIGHTS_TAKENOUBER = 3, kBRAGRIGHTS_TAKELEAKYAD = 4, kBRAGRIGHTS_TAKELV1CHAR = 5,
    kBRAGRIGHTS_TAKEHALFPOINTS = 6, kBRAGRIGHTS_STARTINHOLE = 7, kBRAGRIGHTS_NUM = 8
};

// ---------------------------------------------------------------------------------------------------------------------
// cFEStateBraggingRights: the online "bragging rights" screen (state id 20): two player columns of rule list boxes that
// both players confirm before an online race; the rule rows come from one of six game-event mapping tables.
// EA's source is fe/festateruleselect.cpp (+ fe/festateruleselect.h): builds/x/v2 file_hints for retail
// cFEStateBraggingRights_onCreateScreen (lines 887 ... 934, header line 182). Retail code: the ctor at the end of
// fe/festateruleselect (0x00192D00), the methods in fe/festateruleselect (0x00192D80 ... 0x001941B0) and the
// out-of-line
// inlines in fe/all_in_one_festate (0x001DF470 ... 0x001DF578).
//
// Size 0x73C:
//   [R] cMemMan_alloc(1852, "cFEStateBraggingRights") + cFEStateBraggingRights_cFEStateBraggingRights(mem, engine) in
//       cFECustom_getNextState (fe/fecustom) and fe/feasyncfile; the ctor writes mMenuCtrl at 0x6D0 / 0x704 and 0x738.
//   [O] On Tour 0xB4 = a 0x48 cFEState base + mMenuCtrl[2] (0x68) + mpGameEventMapping. Retail's base is cFEStateNet
//       (0x6D0; On Tour has no cFEStateNet), so the same two members sit at 0x6D0 and 0x738.
// Base: cFEStateNet (fe/festatenet.h, 0x6D0) : cUIState : cListNode (vptr at 0x8); see that header for the inherited
// fields' evidence. The ctor runs cFEStateNet_cFEStateNet(this, pEngine, 0), stores cFEStateBraggingRights_vtbl
// (0x0046AF68, 32 slots: 1 dtor, 4 onCreateScreen, 6 onGainFocus, 7 onGainTransition, 12 onUpdate, 13 onMenuGainFocus,
// 15 onRender2D, 17 onPopupEvent, 18 onWidgetCreate, 19 onWidgetEvent, 20 onWidgetMenu, 24 handleEvent, 25
// cFEStateBraggingRights_fillHelpPopup, 31 cFEStateBraggingRights_onNetEvent; the rest cFEStateNet's / cUIState's), constructs both menus and stores mHashName 20.
// Evidence tags: [R] retail's constructor / allocation size; [U] how retail code uses the field (C bodies in
// src/fe/festateruleselect.cpp, src/fe/fepopupmisc.cpp, and the asm); [O] SSX On Tour's
// DWARF (class cFEStateBraggingRights, cBraggingRightsMenu): names, types and order.

struct cFEStateNetHelpPopup;

struct cFEStateBraggingRights : public cFEStateNet {
    // cUIState (ui/uistate.h, 0x48): the vptr at 0x008:
    //   [R] _vt$11cFEStateNet cFEStateNet_vtbl, stored by cFEStateNet_cFEStateNet/cFEStateNet_cFEStateNet1; subclasses
    //       store theirs after calling it
    // cFEStateBraggingRights's notes on cUIState's fields:
    //   mpEngine: [R] the ctor's engine argument; [U] passed to every child state's ctor (cMemMan_alloc(..) +
    //       ctor(mem, mpEngine)); mpEngine + 0x18 = the state stack
    //   mpParentState: [U] cFEStateNet_onNestedChallengePopupEvent calls its slot 17 (onPopupEvent)
    //   mpScreen: [U] cUIEngine_addScreenByHashName result (onCreateScreen overrides),
    //       cUIScreen_getObjectByHashName(mpScreen, ...) everywhere
    //   mUserNum: [R] cUIState ctor -1, then cFEStateNet_cFEStateNet stores 0 (sb)
    // cFEStateNet (fe/festatenet.h, 0x6D0)
    // --- cFEStateBraggingRights
    cBraggingRightsMenu mMenuCtrl[2]; // 0x6D0 [O]; [R] cBraggingRightsMenu_cBraggingRightsMenu x2 (0x6D0, 0x704); [U]
                                    //       onWidgetCreate stores each column's group and list boxes; onGainFocus /
                                    //       onWidgetEvent / onWidgetMenu / updateConfirmedState test mbConfirmed
                                    //       (0x6F8 / 0x72C); onCreateScreen / cFEStateBraggingRights_onNetEvent index the list boxes
    char* mpGameEventMapping;       // 0x738 [O]; [R] 0; [U] onCreateScreen picks one of six rule-id byte tables
                                    //       (cFEStateBraggingRights_raceRuleList ... cFEStateBraggingRights_rivalPointsRuleList) by game mode; onCreateScreen / onWidgetEvent /
                                    //       cFEStateBraggingRights_onNetEvent read rule ids from it (lb; EE char is signed)

    // A row without a rule in mpGameEventMapping (names ours): [U] onWidgetEvent and cFEStateBraggingRights_onNetEvent skip
    // updateBE for it.
    enum { kNoRule = -1 };
    // The miMiscData of the "cancel challenge" popup (names ours): [U] onWidgetEvent tags the popup it opens with
    // kT_POPUPCMNCancelChallenge with it; onPopupEvent hands that popup's events to cFEStateBraggingRights_onCancelChallengePopupEvent.
    enum { kCancelChallengePopup = 2104 };

    // Methods bound to their retail symbols by asm labels.
    cFEStateBraggingRights(cUIEngine* engine) __asm__("cFEStateBraggingRights_cFEStateBraggingRights");
    cFEStateBraggingRights() __asm__("cFEStateBraggingRights_cFEStateBraggingRights1");
    void updateBE(int player, int which, int value) __asm__("cFEStateBraggingRights_updateBE");
    void updateConfirmedState() __asm__("cFEStateBraggingRights_updateConfirmedState");
    virtual ~cFEStateBraggingRights();   // g++'s own symbol _$_22cFEStateBraggingRights (the retail label renamed)
    virtual void onCreateScreen() __asm__("cFEStateBraggingRights_onCreateScreen");
    virtual void onUpdate() __asm__("cFEStateBraggingRights_onUpdate");
    int getBEData(int chan, int kind) __asm__("cFEStateBraggingRights_getBEData");
    virtual void onMenuGainFocus(cUIGroup*) __asm__("cFEStateBraggingRights_onMenuGainFocus__FPv");
    virtual int onWidgetMenu(cUIMenu* ctrl, unsigned int msg, unsigned int)
        __asm__("cFEStateBraggingRights_onWidgetMenu");
    virtual void onWidgetCreate(cUIThing* pWidget) __asm__("cFEStateBraggingRights_onWidgetCreate");
    void fillHelpPopup(cFEStateNetHelpPopup* popup) __asm__("cFEStateBraggingRights_fillHelpPopup");
    void onCancelChallengePopupEvent(cUIState* popup, int popupEvent)
        __asm__("cFEStateBraggingRights_onCancelChallengePopupEvent");
    virtual void onRender2D() __asm__("cFEStateBraggingRights_onRender2D__FPv");
    virtual int handleEvent(int msgId, void* data) __asm__("cFEStateBraggingRights_handleEvent");
    virtual bool onGainTransition(bool) __asm__("cFEStateBraggingRights_onGainTransition__FPv");
    virtual void onGainFocus(cUIState* pPrevState) __asm__("cFEStateBraggingRights_onGainFocus");
    virtual void onWidgetEvent(cUIThing* w, unsigned int event) __asm__("cFEStateBraggingRights_onWidgetEvent");
    virtual void onPopupEvent(cUIState* pPopup, unsigned int Event) __asm__("cFEStateBraggingRights_onPopupEvent");
    virtual int onNetEvent(int msg, void* baseData) __asm__("cFEStateBraggingRights_onNetEvent");

    static char* ruleTextIdTable[] __asm__("cFEStateBraggingRights_ruleTextIdTable");
    static signed char bigAirRuleList[7] __asm__("cFEStateBraggingRights_bigAirRuleList");
    static signed char raceRuleList[6] __asm__("cFEStateBraggingRights_raceRuleList");
    static signed char rivalPointsRuleList[7] __asm__("cFEStateBraggingRights_rivalPointsRuleList");
    static signed char rivalTimeRuleList[5] __asm__("cFEStateBraggingRights_rivalTimeRuleList");
    static signed char slopestyleRuleList[7] __asm__("cFEStateBraggingRights_slopestyleRuleList");
    static signed char superpipeRuleList[7] __asm__("cFEStateBraggingRights_superpipeRuleList");
};

CHECK_OFFSET(cFEStateBraggingRights, mMenuCtrl, 0x6D0);
CHECK_OFFSET(cFEStateBraggingRights, mpGameEventMapping, 0x738);
CHECK_SIZE(cFEStateBraggingRights, 0x73C);
RETAIL_VTABLE_ALIAS("_vt$22cFEStateBraggingRights", "cFEStateBraggingRights_vtbl")

#endif /* FE_FESTATERULESELECT_H */
