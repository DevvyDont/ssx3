#ifndef FE_FESTATEONLINECHARACTERSELECT_H
#define FE_FESTATEONLINECHARACTERSELECT_H
#pragma interface

// cFEStateOnlineCharacterSelect: screen "245online_char_select": each player of an online game picks a rider
// ("LBChallengerSelect", 10 riders) and confirms; the screen shows the other players' picks. A cFEStateNet state
// (fe/festatenet.h, 0x6D0). EA's name: the preview's __29cFEStateOnlineCharacterSelect /
// _$_29cFEStateOnlineCharacterSelect. EA's source file is not known (its code follows
// cFEStateChallengeReceivedPopup's, fe/festatenetchallenge.h, in both builds; no assert names it).
//
// Size 0x6E4: cMemMan_alloc(0x6E4, "cFEStateOnlineCharacterSelect") + cFEStateOnlineCharacterSelect::cFEStateOnlineCharacterSelect(mem, pEngine) at all 7 sites
// (cFEStateNet::onMessengerPopupEvent, cFEStateChallengePopup::onNetEvent, cFEStateChallengeReceivedPopup::onNetEvent, cFEStateChatRoom::onChallengeSetupPopupEvent, cFEStateChatRoom::onChallengeReceivedPopupEvent, cFEStateOnlineMainMenu::onNetEvent, cFEStateNetQuickPlayPopup::onNetEvent).
// Constructors cFEStateOnlineCharacterSelect::cFEStateOnlineCharacterSelect (cFEStateNet(pEngine, 0), vtable cFEStateOnlineCharacterSelect_vtbl, mHashName 0x41) and the default
// cFEStateOnlineCharacterSelect::cFEStateOnlineCharacterSelect (fe/all_in_one_festate); destructor
// cFEStateOnlineCharacterSelect__cFEStateOnlineCharacterSelect (fe/all_in_one_festate; slot 1; the preview's
// _$_29cFEStateOnlineCharacterSelect). Retail vtable cFEStateOnlineCharacterSelect_vtbl (32 slots: 4 onCreateScreen cFEStateOnlineCharacterSelect::onCreateScreen, 7
// cFEStateOnlineCharacterSelect::onGainTransition, 8 cFEStateOnlineCharacterSelect::onInputBegin (input filter), 12 onUpdate cFEStateOnlineCharacterSelect::onUpdate, 17 onPopupEvent cFEStateOnlineCharacterSelect::onPopupEvent,
// 18 onWidgetCreate cFEStateOnlineCharacterSelect::onWidgetCreate, 19 onWidgetEvent cFEStateOnlineCharacterSelect::onWidgetEvent, 25 cFEStateOnlineCharacterSelect::fillHelpPopup (help), 31 cFEStateOnlineCharacterSelect::onNetEvent (net
// events)). Methods: fe/festateonlinecharacterselect 0x1B0F60-0x1B1F18. The online game object cSetupMan_mSetupMan
// (cSetupMan::highlightCharacter /
// cSetupMan::confirmCharacter / cSetupMan::unconfirmCharacter) receives the picks.
//
// Derives from cFEStateNet (fe/festatenet.h); its own members at their retail offsets. There is no On Tour DWARF for
// these classes (On Tour has no online FE), so the own fields are named from their retail use unless noted.
// Evidence tags:
//   [R] retail's constructors / destructors named above (and cFEStateNet's, see fe/festatenet.h);
//   [P] the July 2003 preview (its default constructors, destructors and inline accessors, see fe/festatenet.h);
//   [U] how retail code uses the field;
//   [O] SSX On Tour's DWARF for the cListNode/cUIState base only.
// Popup events (onPopupEvent / the cFEStateNet popup handlers): 0xF + i = option i chosen, 0x14 = back, 0x16 = the
// popup closed (fe/screenpopup.h). The popup id is the cScreenPopup's miMiscData (+ 0x18), set to 0x8xx by its
// creator.

#include "layout.h"
#include "vtable.h"
#include "ui/uistate.h"
#include "fe/festatenet.h"

struct cUIListBox;

struct cFEStateNetHelpPopup;
struct cUIState;

struct cFEStateOnlineCharacterSelect : public cFEStateNet {
    // cUIState (ui/uistate.h, 0x48): the vptr at 0x008:
    //   [R] cFEStateOnlineCharacterSelect_vtbl (vtables.tsv; 32 slots), stored by
    //       cFEStateOnlineCharacterSelect::cFEStateOnlineCharacterSelect /
    //       cFEStateOnlineCharacterSelect::cFEStateOnlineCharacterSelect after the cFEStateNet ctor and by the
    //       destructor cFEStateOnlineCharacterSelect__cFEStateOnlineCharacterSelect
    // cFEStateOnlineCharacterSelect's notes on cUIState's fields:
    //   mHashName: [P] cUIState::getHashName (ui/uistate.h); [R]
    //       cFEStateOnlineCharacterSelect::cFEStateOnlineCharacterSelect stores 0x41
    //   mpEngine: [R] the ctor's engine argument; [U] passed to every child state's ctor (cMemMan_alloc(..) +
    //       ctor(mem, mpEngine)); mpEngine + 0x18 = the state stack
    //   mpParentState: [U] cFEStateNet::onNestedChallengePopupEvent calls its slot 17 (onPopupEvent)
    //   mpScreen: [U] cUIEngine_addScreenByHashName result (onCreateScreen overrides),
    //       cUIScreen::getObjectByHashName(mpScreen, ...) everywhere
    //   mUserNum: [R] cUIState ctor -1, then cFEStateNet::cFEStateNet stores 0 (sb)
    // cFEStateNet (fe/festatenet.h, 0x6D0)
    // --- cFEStateOnlineCharacterSelect
    cUIListBox* mpLBChallengerSelect; // 0x6D0 [U] onWidgetCreate cFEStateOnlineCharacterSelect::onWidgetCreate: widget "LBChallengerSelect" (10 rider
                                    //       names from cFEStateCharSelect_characterOrder), preset to the current rider; its value
                                    //       (cUIListBox::getCurrentEntryData) is the picked rider in cFEStateOnlineCharacterSelect::onGainTransition / onWidgetEvent
                                    //       cFEStateOnlineCharacterSelect::onWidgetEvent
    int unk_6D4;                    // 0x6D4 no access seen
    int miConfirmCtrl;              // 0x6D8 [R] 0 (cFEStateOnlineCharacterSelect::cFEStateOnlineCharacterSelect); [U] onWidgetEvent cFEStateOnlineCharacterSelect::onWidgetEvent stores
                                    //       mCurrentCtrl (lb 0x14) when the pick is confirmed; no read seen
    int mbConfirmed;                // 0x6DC [R] 1 (cFEStateOnlineCharacterSelect::cFEStateOnlineCharacterSelect), 0 (cFEStateOnlineCharacterSelect::cFEStateOnlineCharacterSelect); [U] cFEStateOnlineCharacterSelect::onGainTransition (slot 7)
                                    //       clears it; onWidgetEvent sets 1 when the pick is sent (cSetupMan::confirmCharacter) and
                                    //       clears it on "back" (cSetupMan::unconfirmCharacter), or asks "kT_POPUPCMNCancelChallenge"
                                    //       when clear; the input filter cFEStateOnlineCharacterSelect::onInputBegin blocks input while it is set
    int miCharID;                   // 0x6E0 [U] onCreateScreen cFEStateOnlineCharacterSelect::onCreateScreen clears it; onWidgetCreate stores the
                                    //       player's rider (cBENewPlayerInterface::getPlayerCharID); onWidgetEvent
                                    //       resets the player interface (cBENewPlayerInterface::setPlayerCheatCharID) when the pick differs from it

    // Methods bound to their retail symbols by asm labels.
    cFEStateOnlineCharacterSelect(cUIEngine* pEngine)
        __asm__("__29cFEStateOnlineCharacterSelectP9cUIEngine");
    cFEStateOnlineCharacterSelect();
    // g++'s own symbol _$_29cFEStateOnlineCharacterSelect (the retail label renamed)
    virtual ~cFEStateOnlineCharacterSelect();
    virtual void onPopupEvent(cUIState*pPopup, unsigned int Event);
    virtual void onCreateScreen();
    virtual bool onGainTransition(bool bFirstTime);
    virtual bool onInputBegin(cUIInput* obj);
    virtual void onWidgetEvent(cUIThing* pWidget, unsigned int msg);
    virtual void onUpdate();
    virtual void onWidgetCreate(cUIThing* pWidget);
    void fillHelpPopup(cFEStateNetHelpPopup* popup);
    int onNetEvent(int eventType, void* eventData);
    void showOpponentRiderName(int player);
    void showPlayerNamesAndRanks();
    void moveFrameLayer(int up, int highlight);
    void showOnlyRiderStats(int sel, int flag);
    void setRiderStatsPanel(int index, int opponentSide, int show);
    void onCancelChallengePopupEvent(cUIState* popup, int event);

    static char* riderNameTable[] __asm__("cFEStateOnlineCharacterSelect_riderNameTable");
};

CHECK_OFFSET(cFEStateOnlineCharacterSelect, mpLBChallengerSelect, 0x6D0);
CHECK_OFFSET(cFEStateOnlineCharacterSelect, unk_6D4, 0x6D4);
CHECK_OFFSET(cFEStateOnlineCharacterSelect, miConfirmCtrl, 0x6D8);
CHECK_OFFSET(cFEStateOnlineCharacterSelect, mbConfirmed, 0x6DC);
CHECK_OFFSET(cFEStateOnlineCharacterSelect, miCharID, 0x6E0);
CHECK_SIZE(cFEStateOnlineCharacterSelect, 0x6E4);
// g++'s name for the retail vtable
RETAIL_VTABLE_ALIAS("_vt$29cFEStateOnlineCharacterSelect", "cFEStateOnlineCharacterSelect_vtbl")

#endif /* FE_FESTATEONLINECHARACTERSELECT_H */
