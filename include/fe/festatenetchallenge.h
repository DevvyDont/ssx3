#ifndef FE_FESTATENETCHALLENGE_H
#define FE_FESTATENETCHALLENGE_H
#pragma interface

// The online challenge popups (EA's d:/ssx/code/source/fe/festatenetchallenge.cpp: the preview's assert sits in
// cFEStateChallengePopup's onWidgetEvent, retail cFEStateChallengePopup::onWidgetEvent;
// cFEStateChallengeReceivedPopup's code follows it in
// both builds, so it is placed here too). Both are cFEStateNet states (fe/festatenet.h, 0x6D0) pushed by the
// cFEStateNet method cFEStateNet::challengePlayer (a challenge from / to LobbyMan's mOpponent):
//
// cFEStateChallengePopup: screen "240challenge_popup": sets up the race options of a challenge (ranked game, CPU
// riders, power-ups, multipliers, point icons, event) and sends it. EA's name: the preview's
// __22cFEStateChallengePopup,
// _$_22cFEStateChallengePopup and onLoseTransition__22cFEStateChallengePopup. Size 0x6F0: cMemMan_alloc(0x6F0,
// "cFEStateChallengePopup") + cFEStateChallengePopup::cFEStateChallengePopup(mem, pEngine, pParent) (cFEStateNet::challengePlayer, the
// only site). Constructors
// cFEStateChallengePopup::cFEStateChallengePopup (cFEStateNet(pEngine, pParent), vtable cFEStateChallengePopup_vtbl,
// mHashName 0x3F; resets the new-race interface) and
// the default cFEStateChallengePopup::cFEStateChallengePopup (fe/all_in_one_festate); destructor
// cFEStateChallengePopup__cFEStateChallengePopup (fe/all_in_one_festate; slot 1: calls mpParentState's
// slot 32, then cFEStateNet's cFEStateNet__cFEStateNet). Retail vtable cFEStateChallengePopup_vtbl (33 slots;
// vtables.tsv lists 24: 4
// onCreateScreen cFEStateChallengePopup::onCreateScreen,
// 6 onGainFocus cFEStateChallengePopup::onGainFocus, 7 cFEStateChallengePopup::onGainTransition, 10
// cFEStateChallengePopup::onLoseTransition, 12 onUpdate cFEStateChallengePopup::onUpdate, 17 onPopupEvent
// cFEStateChallengePopup::onPopupEvent, 18 onWidgetCreate cFEStateChallengePopup::onWidgetCreate, 19 onWidgetEvent
// cFEStateChallengePopup::onWidgetEvent, 20 cFEStateChallengePopup::onWidgetMenu, 31 cFEStateChallengePopup::onNetEvent
// (net events), 32 cFEStateChallengePopup::publishPresence, 33 cFEStateChallengePopup::onErrorPopupEvent).
// Methods: fe/festatenetchallenge 0x1ADDD0-0x1AFD88.
//
// cFEStateChallengeReceivedPopup: screen "241challenge_received_popup": shows a received challenge's options and
// accepts / declines it. EA's name: the preview's __30cFEStateChallengeReceivedPopup, _$_30...,
// onGainTransition__30...
// and onLoseTransition__30.... Size 0x6D8: cMemMan_alloc(0x6D8, "cFEStateChallengeReceivedPopup") +
// cFEStateChallengeReceivedPopup::cFEStateChallengeReceivedPopup(mem,
// pEngine, pParent, szChallenger) (cFEStateNet::challengePlayer, the only site). Constructors
// cFEStateChallengeReceivedPopup::cFEStateChallengeReceivedPopup (vtable cFEStateChallengeReceivedPopup_vtbl,
// mHashName 0x40) and the default cFEStateChallengeReceivedPopup::cFEStateChallengeReceivedPopup
// (fe/all_in_one_festate);
// destructor cFEStateChallengeReceivedPopup__cFEStateChallengeReceivedPopup (fe/all_in_one_festate; slot 1:
// mpParentState's slot 32, destroys mszChallenger, cFEStateNet's dtor). Retail vtable
// cFEStateChallengeReceivedPopup_vtbl (33 slots;
// vtables.tsv lists 24: 4
// onCreateScreen cFEStateChallengeReceivedPopup::onCreateScreen, 7 cFEStateChallengeReceivedPopup::onGainTransition, 10
// cFEStateChallengeReceivedPopup::onLoseTransition, 12 onUpdate cFEStateChallengeReceivedPopup::onUpdate, 17
// onPopupEvent cFEStateChallengeReceivedPopup::onPopupEvent, 18 onWidgetCreate
// cFEStateChallengeReceivedPopup::onWidgetCreate, 19 onWidgetEvent cFEStateChallengeReceivedPopup::onWidgetEvent, 20
// cFEStateChallengeReceivedPopup::onWidgetMenu, 24 handleEvent
// cFEStateNet::handleEvent, 31 cFEStateChallengeReceivedPopup::onNetEvent (net events), 32
// cFEStateChallengeReceivedPopup::publishPresence, 33 cFEStateChallengeReceivedPopup::onErrorPopupEvent). Methods:
// fe/festatenetchallenge
// 0x1AFE08-0x1B0F28.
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
#include "bx/bxstring.h"

struct cUIListBox;

struct cBENewRaceInterface;
struct cUIScreen;
struct cUIText;

struct cFEStateChallengePopup : public cFEStateNet {
    // cUIState (ui/uistate.h, 0x48): the vptr at 0x008:
    //   [R] cFEStateChallengePopup_vtbl (33 slots), stored by cFEStateChallengePopup::cFEStateChallengePopup /
    //       cFEStateChallengePopup::cFEStateChallengePopup after the cFEStateNet ctor and by the destructor
    //       cFEStateChallengePopup__cFEStateChallengePopup
    // cFEStateChallengePopup's notes on cUIState's fields:
    //   mHashName: [P] cUIState::getHashName (ui/uistate.h); [R] cFEStateChallengePopup::cFEStateChallengePopup stores
    //       0x3F
    //   mpEngine: [R] the ctor's engine argument; [U] passed to every child state's ctor (cMemMan_alloc(..) +
    //       ctor(mem, mpEngine)); mpEngine + 0x18 = the state stack
    //   mpParentState: [U] cFEStateNet::onNestedChallengePopupEvent calls its slot 17 (onPopupEvent)
    //   mpScreen: [U] cUIEngine_addScreenByHashName result (onCreateScreen overrides),
    //       cUIScreen::getObjectByHashName(mpScreen, ...) everywhere
    //   mUserNum: [R] cUIState ctor -1, then cFEStateNet::cFEStateNet stores 0 (sb)
    // cFEStateNet (fe/festatenet.h, 0x6D0)
    // --- cFEStateChallengePopup
    int mbChallengeSent;            // 0x6D0 [R] 0 (both ctors); [U] cFEStateChallengePopup::setChallengeSent sets 1 when the challenge goes out
                                    //       ("staticTextSetchallenge" = "kT_240WaitingChallenge", options locked:
                                    //       cFEStateChallengePopup::setOptionsLocked(self, 1)), cFEStateChallengePopup::clearChallengeSent sets 0
                                    //       ("kT_241SetChallengeOptions"); onWidgetEvent
                                    //       cFEStateChallengePopup::onWidgetEvent ignores
                                    //       "submit" (9) while it is set and passes it to LobbyMan::cancelChallenge (cancel);
                                    //       onGainFocus cFEStateChallengePopup::onGainFocus re-locks the options with
                                    //       it
    int mbFirstCreate;              // 0x6D4 [R] 1 (cFEStateChallengePopup::cFEStateChallengePopup, after resetting the
                                    //       race interface); [U]
                                    //       onCreateScreen cFEStateChallengePopup::onCreateScreen clears it on the
                                    //       first screen, and selects
                                    //       "MenuChallenge" row 6 when it is already 0
    int* mpEventOptions;            // 0x6D8 [R] cFEStateChallengePopup_defaultEventOptions (both ctors); [U] onGainFocus
                                    //       cFEStateChallengePopup::onGainFocus points it at
                                    //       one of six 4-word tables (cFEStateChallengePopup_defaultEventOptions .. cFEStateChallengePopup_rivalTimeEventOptions) by the event kind
                                    //       newRace.cGameEvent: [0] CPU riders, [1] power-ups, [2] point icons, [3]
                                    //       multipliers allowed (cFEStateChallengePopup::setOptionsLocked, cFEStateChallengePopup::setOptionListBoxes)
    cUIListBox* mpLBRankedGame;     // 0x6DC [R] 0 (cFEStateChallengePopup::cFEStateChallengePopup); [U] onWidgetCreate
                                    //       cFEStateChallengePopup::onWidgetCreate: widget
                                    //       "ListBoxRankedGame" (yes / no); cFEStateChallengePopup::applyRaceOptions / onWidgetEvent read its
                                    //       value (cUIListBox::getCurrentEntryData) into D_00534B34; onGainFocus sets
                                    //       it (cUIListBox::setCurrentEntryByIndex)
    cUIListBox* mpLBCPURiders;      // 0x6E0 [U] onWidgetCreate: widget "ListBoxCPURiders" (none, 1-4); its value is
                                    //       the new-race interface's number of AI riders
                                    //       (cBENewRaceInterface::setNumberAI); cFEStateChallengePopup::fillRaceTexts reads its slot 8
    cUIListBox* mpLBPowerUps;       // 0x6E4 [U] onWidgetCreate: widget "ListBoxPowerUps"; its value is race-option
                                    //       bit 8 of cBERules_mRules (cFEStateChallengePopup::applyRaceOptions, onWidgetEvent)
    cUIListBox* mpLBMultipliers;    // 0x6E8 [U] onWidgetCreate: widget "ListBoxMultipliers"; race-option bit 6 of
                                    //       cBERules_mRules
    cUIListBox* mpLBPointIcons;     // 0x6EC [U] onWidgetCreate: widget "ListBoxPointicons"; race-option bit 7 of
                                    //       cBERules_mRules

    // Methods bound to their retail symbols by asm labels.
    cFEStateChallengePopup(cUIEngine* engine, cUIState* owner);
    cFEStateChallengePopup() : cFEStateNet(0, 0)
    {
        mpEventOptions = cFEStateChallengePopup::defaultEventOptions;
        mbChallengeSent = 0;
    }
    virtual ~cFEStateChallengePopup()
    {
        cFEStateNet* parent = (cFEStateNet*)mpParentState;
        parent->publishPresence();
    }
    virtual void onPopupEvent(cUIState*pPopup, unsigned int Event);
    virtual void onCreateScreen();
    virtual bool onLoseTransition() { return true; }
    virtual bool onGainTransition(bool);
    virtual void onUpdate();
    virtual int onWidgetMenu(cUIMenu* pMenu, unsigned int key, unsigned int);
    virtual void onWidgetEvent(cUIThing* pWidget, unsigned int msg);
    virtual void onWidgetCreate(cUIThing* pWidget);
    void applyRaceOptions();
    void setOptionsLocked(int on);
    void setOptionListBoxes(int all);
    void showListBoxArrows(cUIText* item, int on);
    virtual void onErrorPopupEvent(void* popup, int event)
        __asm__("onErrorPopupEvent__22cFEStateChallengePopupP8cUIStatei");                   // 33 (its own virtual)
    int onNetEvent(int msgId, void* data);
    void clearChallengeSent();
    void fillRaceTexts(cBENewRaceInterface* iface, cUIScreen* screen);
    virtual void onGainFocus(cUIState* pPrevState);
    void setChallengeSent();
    // Overrides of base-class virtuals: the functions retail's vtable holds in their slots.
    virtual void publishPresence();

    static char bigAirEventOptions[] __asm__("cFEStateChallengePopup_bigAirEventOptions");
    static char rivalPointsEventOptions[] __asm__("cFEStateChallengePopup_rivalPointsEventOptions");
    static char rivalTimeEventOptions[] __asm__("cFEStateChallengePopup_rivalTimeEventOptions");
    static char slopestyleEventOptions[] __asm__("cFEStateChallengePopup_slopestyleEventOptions");
    static char superpipeEventOptions[] __asm__("cFEStateChallengePopup_superpipeEventOptions");
    static int defaultEventOptions[] __asm__("cFEStateChallengePopup_defaultEventOptions");
    static int raceSetup[2] __asm__("cFEStateChallengePopup_raceSetup");
};

CHECK_OFFSET(cFEStateChallengePopup, mbChallengeSent, 0x6D0);
CHECK_OFFSET(cFEStateChallengePopup, mbFirstCreate, 0x6D4);
CHECK_OFFSET(cFEStateChallengePopup, mpEventOptions, 0x6D8);
CHECK_OFFSET(cFEStateChallengePopup, mpLBRankedGame, 0x6DC);
CHECK_OFFSET(cFEStateChallengePopup, mpLBCPURiders, 0x6E0);
CHECK_OFFSET(cFEStateChallengePopup, mpLBPowerUps, 0x6E4);
CHECK_OFFSET(cFEStateChallengePopup, mpLBMultipliers, 0x6E8);
CHECK_OFFSET(cFEStateChallengePopup, mpLBPointIcons, 0x6EC);
CHECK_SIZE(cFEStateChallengePopup, 0x6F0);
RETAIL_VTABLE_ALIAS("_vt$22cFEStateChallengePopup", "cFEStateChallengePopup_vtbl")

struct cUIScreen;

struct cFEStateChallengeReceivedPopup : public cFEStateNet {
    // cUIState (ui/uistate.h, 0x48): the vptr at 0x008:
    //   [R] cFEStateChallengeReceivedPopup_vtbl (33 slots), stored by
    //       cFEStateChallengeReceivedPopup::cFEStateChallengeReceivedPopup /
    //       cFEStateChallengeReceivedPopup::cFEStateChallengeReceivedPopup after the cFEStateNet ctor and by the
    //       destructor cFEStateChallengeReceivedPopup__cFEStateChallengeReceivedPopup
    // cFEStateChallengeReceivedPopup's notes on cUIState's fields:
    //   mHashName: [P] cUIState::getHashName (ui/uistate.h); [R]
    //       cFEStateChallengeReceivedPopup::cFEStateChallengeReceivedPopup stores 0x40
    //   mpEngine: [R] the ctor's engine argument; [U] passed to every child state's ctor (cMemMan_alloc(..) +
    //       ctor(mem, mpEngine)); mpEngine + 0x18 = the state stack
    //   mpParentState: [U] cFEStateNet::onNestedChallengePopupEvent calls its slot 17 (onPopupEvent)
    //   mpScreen: [U] cUIEngine_addScreenByHashName result (onCreateScreen overrides),
    //       cUIScreen::getObjectByHashName(mpScreen, ...) everywhere
    //   mUserNum: [R] cUIState ctor -1, then cFEStateNet::cFEStateNet stores 0 (sb)
    // cFEStateNet (fe/festatenet.h, 0x6D0)
    // --- cFEStateChallengeReceivedPopup
    cBXString mszChallenger;        // 0x6D0 [R] cBXString: built from the ctor's 4th argument (cBXString_cBXString2),
                                    //       the empty rep cBXString_EmptyString in the default ctor, destroyed by
                                    //       cFEStateChallengeReceivedPopup__cFEStateChallengeReceivedPopup;
                                    //       [U] onCreateScreen cFEStateChallengeReceivedPopup::onCreateScreen looks the
                                    //       challenge up by it
                                    //       (BuddyMan::getChallengeFrom(BuddyMan, ..)) and copies it to LobbyMan (+ 0x98);
                                    //       cFEStateChallengeReceivedPopup::publishPresence (BuddyMan::setPresence) and cFEStateChallengeReceivedPopup::onNetEvent (net event 0xEF,
                                    //       BuddyMan::declineChallenge) pass its text
    int mbAccepted;                 // 0x6D4 [R] 0 (cFEStateChallengeReceivedPopup::cFEStateChallengeReceivedPopup; not
                                    //       set by the default ctor); [U] cFEStateChallengeReceivedPopup::setAccepted
                                    //       sets 1 when the challenge is accepted ("TextAccept" enabled,
                                    //       "kT_OVRCMNWaitPlayer"), cFEStateChallengeReceivedPopup::clearAccepted sets 0; onWidgetEvent
                                    //       cFEStateChallengeReceivedPopup::onWidgetEvent
                                    //       accepts (row 0xB) only while it is 0; cFEStateChallengeReceivedPopup::declineChallenge (decline) cancels the
                                    //       accepted game (LobbyMan::leaveGame) when it is set

    // Methods bound to their retail symbols by asm labels.
    cFEStateChallengeReceivedPopup(cUIEngine* pEngine, cFEStateNet* pParentState, const char* name)
        __asm__("__30cFEStateChallengeReceivedPopupP9cUIEngineP11cFEStateNetPCc");
    cFEStateChallengeReceivedPopup() : cFEStateNet(0, 0) {}
    virtual ~cFEStateChallengeReceivedPopup()
    {
        cFEStateNet* parent = (cFEStateNet*)mpParentState;
        parent->publishPresence();
    }
    virtual bool onGainTransition(bool bFirstTime);
    virtual void onCreateScreen();
    virtual void onWidgetCreate(cUIThing* obj);
    virtual bool onLoseTransition() { return true; }
    virtual void onUpdate();
    virtual void onWidgetEvent(cUIThing* obj, unsigned int msg);
    virtual void onPopupEvent(cUIState* pPopup, unsigned int Event);
    virtual int onWidgetMenu(cUIMenu* pMenu, unsigned int key, unsigned int);
    void publishPresence();
    virtual void onErrorPopupEvent(void* popup, int event)
        __asm__("onErrorPopupEvent__30cFEStateChallengeReceivedPopupP8cUIStatei");           // 33 (its own virtual)
    int onNetEvent(int msgId, void* data);
    void fillRaceTexts(void* iface, cUIScreen* screen)
        __asm__("fillRaceTexts__30cFEStateChallengeReceivedPopupP19cBENewRaceInterfaceP9cUIScreen");
    void setAccepted();
    void clearAccepted();
    void declineChallenge();
};

CHECK_OFFSET(cFEStateChallengeReceivedPopup, mszChallenger, 0x6D0);
CHECK_OFFSET(cFEStateChallengeReceivedPopup, mbAccepted, 0x6D4);
CHECK_SIZE(cFEStateChallengeReceivedPopup, 0x6D8);
// g++'s name for the retail vtable
RETAIL_VTABLE_ALIAS("_vt$30cFEStateChallengeReceivedPopup", "cFEStateChallengeReceivedPopup_vtbl")

#endif /* FE_FESTATENETCHALLENGE_H */
