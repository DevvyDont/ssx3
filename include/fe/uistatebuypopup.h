#ifndef FE_UISTATEBUYPOPUP_H
#define FE_UISTATEBUYPOPUP_H
#pragma interface

// cUIStateBuyPopup: the "buy this item?" popup of the shops and the message center (screen "139buy_popup": item
// type / name, question, cost or remaining credits, yes / no). EA's name from the preview's linkonce sections
// (__16cUIStateBuyPopup, _$_16cUIStateBuyPopup, getPopupInfo__16cUIStateBuyPopup, isAccept__16cUIStateBuyPopup,
// initBuySong__16cUIStateBuyPopupPCcii ...) and SSX On Tour's DWARF (class cUIStateBuyPopup, size 0x70: mInfo at
// 0x48, bool mAccept at 0x6C). EA's source: all_in_one_fe.cpp in On Tour; retail fe/fepopup 0x1CAC30-0x1CAFC0 and
// fe/all_in_one_festate 0x1DDC48-0x1DDD08.
//
// Size 0x70: cMemMan_alloc(0x70, "cUIStateBuyPopup" / "UITRICKBUY") + cUIStateBuyPopup_cUIStateBuyPopup(mem, pEngine, pParent,
// userNum) at all 5 sites (fe/messagecenter, fe/festatecharequipdetail, fe/festatebuyattrib, fe/festatestore).
// Constructors cUIStateBuyPopup_cUIStateBuyPopup (cUIState(pEngine, pParent) cUIState_cUIState1, vtable, mInfo.clear() twice, mUserNum,
// mHashName 7, mCtrlBits) and the default cUIStateBuyPopup_cUIStateBuyPopup1; destructor _$_16cUIStateBuyPopup (stores
// cFEState_vtbl, then cUIState's cUIState__cUIState). Retail vtable cUIStateBuyPopup_vtbl = D_0046CB08 (24 slots: 1 dtor,
// 4 onCreateScreen, 6 cFEState_onGainFocus, 18 onWidgetCreate, 19 onWidgetEvent, 20 onWidgetMenu).
// Bases: cFEState (no members; On Tour size 0x48: its vtable cFEState_vtbl is the one ~20 FE destructors restore, and
// slot 6 is cFEState_onGainFocus), then cUIState (ui/uistate.h) and cListNode, written out flat below.
//
// Derives from cFEState (fe/festate.h); its own members at their retail offsets. Evidence tags:
//   [O] On Tour's DWARF (cUIState / cUIStateBuyPopup);
//   [P] the July 2003 preview's inline accessors (cUIState: see ui/uistate.h; isAccept lw 0x68 at the preview's
//       offset, tools/layout_xlate.py: preview 0x58/0x5C = retail 0x5C/0x60);
//   [R] retail's constructors cUIStateBuyPopup_cUIStateBuyPopup / cUIStateBuyPopup_cUIStateBuyPopup1 and the destructor;
//   [U] how retail code uses the field.

#include "layout.h"
#include "vtable.h"
#include "ui/uistate.h"
#include "fe/festate.h"
#include "fe/buypopupinfo.h"

struct cListNode;
struct cUIEngine;
struct cUIState;
struct cUIScreen;

struct cUIStateBuyPopup : public cFEState {
    // cFEState (fe/festate.h, no data of its own; [R] the destructor stores cFEState_vtbl), on top of
    // cUIState (ui/uistate.h, 0x48): the vptr at 0x008:
    //   [R] cUIStateBuyPopup_vtbl D_0046CB08, stored by cUIStateBuyPopup_cUIStateBuyPopup /
    //       cUIStateBuyPopup_cUIStateBuyPopup1; the destructor stores cFEState's cFEState_vtbl
    // cUIStateBuyPopup's notes on cUIState's fields:
    //   mHashName: [P] cUIState::getHashName; [R] cUIStateBuyPopup_cUIStateBuyPopup stores 7
    //   mpEngine: [R] the ctor's engine argument; [U] cUIEngine_addScreenByHashName (onCreateScreen);
    //       cUIStateBuyPopup_cUIStateBuyPopup reads *mpEngine for the controller bits
    //   mCtrlBits: [R] cUIState ctor 0xF, then cUIStateBuyPopup_cUIStateBuyPopup stores
    //       cFECustom_getPlayerCtrlMask(*mpEngine, userNum) when there is an input object
    //   mpScreen: [U] onCreateScreen stores the "139buy_popup" screen
    //   mUserNum: [R] cUIStateBuyPopup_cUIStateBuyPopup stores its userNum argument (sb)
    // --- cUIStateBuyPopup
    cBuyPopupInfo mInfo;            // 0x048 [O]; [R] clear (cBuyPopupInfo_clear) in both ctors; [U] getPopupInfo cUIStateBuyPopup_getPopupInfo
                                    //       returns &mInfo; initBuyTrick / initBuyAttributes (cUIStateBuyPopup_initBuyAttributes) and the
                                    //       inline initBuySong* (cUIStateBuyPopup_initBuySongByCredit/DCE8/DD08) fill it; onWidgetCreate shows it
    int mbAccept;                   // 0x06C [O] bool mAccept (1 byte in On Tour; retail lw/sw the word);
                                    //       [U] onWidgetEvent stores 1 for "yes", else 0; isAccept cUIStateBuyPopup_isAccept returns it

    // The state id this popup keeps in mHashName (name ours): [R] cUIStateBuyPopup_cUIStateBuyPopup stores 7; [U] the
    // shops' onPopupEvent handlers (cFEStateCharEquip, cFEStateRewards, the message center) test it to find their buy
    // popup.
    enum { kStateID = 7 };

    // Methods bound to their retail symbols by asm labels.
    cUIStateBuyPopup(cUIEngine* engine, cUIState* owner, signed char idx) __asm__("cUIStateBuyPopup_cUIStateBuyPopup");
    void initBuyTrick(int trick, int cost, int money) __asm__("cUIStateBuyPopup_initBuyTrick");
    void initBuyAttributes(int pAttrName, int cost, int money) __asm__("cUIStateBuyPopup_initBuyAttributes");
    void initBuySongByCredit(int song, int credit) __asm__("cUIStateBuyPopup_initBuySongByCredit");
    void initBuySong(int songName, int cost, int money) __asm__("cUIStateBuyPopup_initBuySong");
    void initBuyReward(int kind, int rewardName, int cost, int money) __asm__("cUIStateBuyPopup_initBuyReward");
    cUIStateBuyPopup() __asm__("cUIStateBuyPopup_cUIStateBuyPopup1");
    int isAccept() __asm__("cUIStateBuyPopup_isAccept");
    virtual ~cUIStateBuyPopup();   // g++'s own symbol _$_16cUIStateBuyPopup (the retail label renamed)
    virtual void onCreateScreen() __asm__("cUIStateBuyPopup_onCreateScreen");
    virtual void onWidgetCreate(cUIThing* widget) __asm__("cUIStateBuyPopup_onWidgetCreate");
    virtual int onWidgetMenu(cUIMenu* pMenu, unsigned int key, unsigned int) __asm__("cUIStateBuyPopup_onWidgetMenu");
    virtual void onWidgetEvent(cUIThing* item, unsigned int event) __asm__("cUIStateBuyPopup_onWidgetEvent");
};

CHECK_OFFSET(cUIStateBuyPopup, mInfo, 0x048);
CHECK_OFFSET(cUIStateBuyPopup, mbAccept, 0x06C);
CHECK_SIZE(cUIStateBuyPopup, 0x70);
RETAIL_VTABLE_ALIAS("_vt$16cUIStateBuyPopup", "cUIStateBuyPopup_vtbl")

#endif /* FE_UISTATEBUYPOPUP_H */
