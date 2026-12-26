#include "vtable.h"
#include "common.h"
#include "be/beinterface.h"
#include "ui/uiinput.h"
#include "util/locale.h"
#include "bx/bxstring.h"
#include "fe/festateload.h"
#include "fe/festateoptions.h"
#include "ui/uilistbox.h"
#include "online/onlineevent.h"
#include "ui/uistate.h"
#include "be/beintoption.h"
#include "online/privatemessage.h"
#include "sound/ssxaudio.h"
#include "ui/uiengine.h"
#include "ui/uiscreen.h"
#include "ui/uiprogress.h"
#include "ui/uiscrollbar.h"
#include "util/menu.h"
#include "ui/uithing.h"
#include "fe/festatenethelppopup.h"
#include "ui/uimenu.h"
#include "fe/screenpopup.h"
#include "fe/keyboardpopup.h"
#include "be/beintnewrace.h"
#include "ui/uitext.h"
#include "fe/festatelogin.h"
#include "fe/festatenetcreateroompopup.h"
#include "fe/festateauthdnas.h"
#include "fe/festatenetquickmessages.h"
#include "fe/festateonlineagreement.h"
#include "fe/festatereadmessagepopup.h"
#include "fe/festatenetquickplaypopup.h"
#include "fe/festateonlinecharacterselect.h"
#include "fe/festatecreateduplicate.h"
#include "fe/festatechatroom.h"
#include "fe/festatenetchallenge.h"
#include "fe/festatenetaccount.h"
#include "fe/festatestats.h"
#include "fe/festatenetlobby.h"
#include "fe/festatenetcreate.h"
#include "fe/festatenetconfig.h"
#include "fe/festatenetmessenger.h"
#include "fe/festatenet.h"
#include "online/buddyman.h"
#include "online/lobbyman.h"
#include "be/beintnetwork.h"
#include "main/ssxapp.h"
#include "ai/rider.h"
#include "fe/festatenetnews.h"
#include "fe/festateonlinemainmenu.h"
#include "fe/festatenetssxworld.h"
#include "util/bxmemcard.h"
#include "be/be.h"
#include "be/beintmission.h"
#include "be/beintstat.h"
#include "online/connman.h"
#include "bx/bxutil.h"
#include "bx/memnew.h"
#include "bx/memory.h"
#include "fe/festatecharselect.h"
#include "fe/festaterewards.h"
#include "fe/messagecenter.h"
#include "fe/uitemplatemap.h"
#include "libc.h"
#include "seg/libgcc.h"
#include "ui/uistatestack.h"
#include "util/bxps2memcard.h"
#include "fe/festatemainmenu.h"
#include "fe/festateruleselect.h"

#ifdef SKIP_ASM
extern "C" int BuddyMan_isLoggedIn(void* self);
extern "C" void* cBXString_operatorE1(void* self, const char* str);
extern "C" void* cBXString_operatorE(void* self, void* other);
extern "C" void sprintf1(void* str, const unsigned short* fmt, char* buf);
struct cUIScreen;
extern int cFEStateChallengePopup_raceSetup;
extern "C" int addEntryByStringID__10cUIListBoxUiPv(void* box, int id, int a2);
extern "C" void setCurrentEntryByIndex__10cUIListBoxi(void* self, int a1);
struct cBXString;
extern "C" void showQualityMeter(void* screen, int slot, int ping);
extern "C" void* __30cFEStateChallengeReceivedPopupP9cUIEngineP11cFEStateNetPCc(cFEStateChallengeReceivedPopup* self,
        cUIEngine* a1, cFEStateNet* a2, const char* name);
extern "C" void MEM_fill(void* dst, int c, int n);
#endif

//100%
INCLUDE_ASM("fe/festatenetchallenge", __22cFEStateChallengePopupP9cUIEngineP8cUIState);
#ifdef SKIP_ASM
/**
 * Constructs the "send a challenge" popup state and resets the new-race interface for it.
 *
 * Runs the cFEStateNet constructor (cFEStateNet::cFEStateNet) with @p engine and @p owner, stores cFEStateChallengePopup_vtbl,
 * points mpEventOptions at cFEStateChallengePopup::defaultEventOptions, sets mHashName 0x3F, clears mbChallengeSent,
 * mpLBRankedGame and cFEStateChallengePopup_raceSetup. On the new-race interface (cBE interface 0) it sets
 * cBENewRaceInterface::bIsBamLocation to 1, clears cBENewRaceInterface_newRace.iLocationIdx, sets game mode 0 and event
 * 0 and resets it; finally sets mbFirstCreate.
 *
 * @param engine  the UI engine (On Tour cUIState's pEngine)
 * @param owner  the parent state (On Tour pParentState)
 */
cFEStateChallengePopup::cFEStateChallengePopup(cUIEngine* engine, cUIState* owner) : cFEStateNet(engine, owner)
{
    mpEventOptions = (int*)cFEStateChallengePopup::defaultEventOptions;
    mHashName = 0x3F;
    mbChallengeSent = 0;
    mpLBRankedGame = 0;
    cFEStateChallengePopup_raceSetup = 0;
    cBENewRaceInterface* race = (cBENewRaceInterface*)cBE::getBE()->getInterface(0);
    cBENewRaceInterface::bIsBamLocation = 1;
    cBENewRaceInterface_newRace.iLocationIdx = 0;
    race->setGameMode(0);
    race->setGameEvent(0);
    race->submit();
    mbFirstCreate = 1;
}
#endif

//100%
INCLUDE_ASM("fe/festatenetchallenge", onCreateScreen__22cFEStateChallengePopup);
#ifdef SKIP_ASM
extern "C" void fillRaceTexts__22cFEStateChallengePopupP19cBENewRaceInterfaceP9cUIScreen(cFEStateChallengePopup* self, cBENewRaceInterface* iface, cUIScreen* screen);
extern "C" void clearChallengeSent__22cFEStateChallengePopup(cFEStateChallengePopup* self);
// cFEStateChallengePopup_raceSetup is 8 bytes (config/symbol_addrs.txt); its second word was the separate symbol D_004A4E8C.
extern int cFEStateChallengePopup_raceSetup_w[2] __asm__("cFEStateChallengePopup_raceSetup");



/**
 * Creates the "240challenge_popup" screen and fills it from the current race setup.
 *
 * Calls its slot 32 (cFEStateChallengePopup::publishPresence) first. When the screen is created: plays it, sets the new-race interface's AI
 * count to cFEStateChallengePopup_raceSetup's second word and calls that interface's slot 1, fills the race texts (cFEStateChallengePopup::fillRaceTexts), resets
 * the challenge state (cFEStateChallengePopup::clearChallengeSent), asks LobbyMan about mOpponent (LobbyMan::findPlayer) and runs clearOpponentStats on the
 * screen. Re-selects "MenuChallenge" row 6 except on the first creation (mbFirstCreate, then cleared). Opens the
 * disconnected popup (cFEStateNet::showDisconnectPopup) when LobbyMan's mState is 0.
 */
void cFEStateChallengePopup::onCreateScreen()
{
    publishPresence();
    cUIEngine* engine = mpEngine;
    cUIScreen* screen = engine->addScreenByHashName(this, GetHashValue32("240challenge_popup"), 0);
    mpScreen = screen;
    if (screen != 0) {
        screen->playFrame(0, 0);
        cBENewRaceInterface* iface = (cBENewRaceInterface*)((char*)cBE::getBE()->getInterface(0));
        iface->setNumberAI(cFEStateChallengePopup_raceSetup_w[1]);
        iface->submit();
        this->fillRaceTexts(iface, mpScreen);
        this->clearChallengeSent();
        LobbyMan_mLobbyMan->findPlayer((LobbyMan_mLobbyMan->mOpponent.Str));
        clearOpponentStats(mpScreen);
        if (mbFirstCreate == 0) {
            ((cUIMenu*)mpScreen->getObjectByHashName(GetHashValue32("MenuChallenge")))->setSelectedByIndex(6);
        } else {
            mbFirstCreate = 0;
        }
    }
    if (LobbyMan_mLobbyMan->mState == 0) {
        this->showDisconnectPopup();
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatenetchallenge", onGainTransition__22cFEStateChallengePopupb);
#ifdef SKIP_ASM
/**
 * Prepares the challenge popup as it opens: calls its slot 32 (cFEStateChallengePopup::publishPresence).
 *
 * @return 1 (the transition is done)
 */
bool cFEStateChallengePopup::onGainTransition(bool)
{
    publishPresence();
    return true;
}
#endif

//100%
INCLUDE_ASM("fe/festatenetchallenge", onGainFocus__22cFEStateChallengePopupP8cUIState);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
extern "C" void setOptionListBoxes__22cFEStateChallengePopupi(cFEStateChallengePopup* self, int a1);
extern "C" void setOptionsLocked__22cFEStateChallengePopupi(cFEStateChallengePopup* self, int a1);

/**
 * Refreshes the challenge options when the popup regains focus.
 *
 * Runs the cFEStateNet onGainFocus (cFEStateNet::onGainFocus), shows the network interface's bIsRankedGame in
 * "ListBoxRankedGame" (row ranked ^ 1), picks the event's allowed-options table for mpEventOptions by the event kind
 * newRace.cGameEvent (1 cFEStateChallengePopup::slopestyleEventOptions, 2
 * cFEStateChallengePopup::superpipeEventOptions, 3 cFEStateChallengePopup::bigAirEventOptions, 4
 * cFEStateChallengePopup::rivalTimeEventOptions, 5 cFEStateChallengePopup::rivalPointsEventOptions, else
 * cFEStateChallengePopup::defaultEventOptions), then updates the option widgets for ranked play
 * (cFEStateChallengePopup::setOptionListBoxes) and locks them while mbChallengeSent
 * (cFEStateChallengePopup::setOptionsLocked). The comment above it ("picks the mode title") does not match the code.
 *
 * @param pPrevState  the state that had focus before (On Tour pPrevState)
 */
void cFEStateChallengePopup::onGainFocus(cUIState* pPrevState)
{
    cFEStateNet::onGainFocus(pPrevState);
    SSXApp->BE->getInterface(7);
    mpLBRankedGame->setCurrentEntryByIndex(cBENetworkInterface_networkOpt.bIsRankedGame ^ 1);
    cBE::getBE()->getInterface(0);
    switch (cBENewRaceInterface_newRace.cGameEvent) {
    case kGAMEEVENT_BIGAIR:
        mpEventOptions = (int*)cFEStateChallengePopup::bigAirEventOptions;
        break;
    case kGAMEEVENT_SLOPESTYLE:
        mpEventOptions = (int*)cFEStateChallengePopup::slopestyleEventOptions;
        break;
    case kGAMEEVENT_SUPERPIPE:
        mpEventOptions = (int*)cFEStateChallengePopup::superpipeEventOptions;
        break;
    case kGAMEEVENT_RIVALPOINTS:
        mpEventOptions = (int*)cFEStateChallengePopup::rivalPointsEventOptions;
        break;
    case kGAMEEVENT_RIVALTIME:
        mpEventOptions = (int*)cFEStateChallengePopup::rivalTimeEventOptions;
        break;
    case kGAMEEVENT_RACE:
    default:
        mpEventOptions = (int*)cFEStateChallengePopup::defaultEventOptions;
        break;
    }
    setOptionListBoxes(cBENetworkInterface_networkOpt.bIsRankedGame);
    setOptionsLocked(mbChallengeSent);
}
#endif

//100%
INCLUDE_ASM("fe/festatenetchallenge", onUpdate__22cFEStateChallengePopup);
#ifdef SKIP_ASM
/**
 * Updates the challenge popup: just the cFEStateNet update (cFEStateNet::onUpdate).
 */
void cFEStateChallengePopup::onUpdate()
{
    cFEStateNet::onUpdate();
}
#endif

//100%
INCLUDE_ASM("fe/festatenetchallenge", onWidgetMenu__22cFEStateChallengePopupP7cUIMenuUiUi);
#ifdef SKIP_ASM
/**
 * Menu events on the challenge popup: reports kONOPTION and kONMISC as handled (0x100), every other as not (0x101).
 *
 * @param pMenu  the menu (On Tour pMenu); unused
 * @param key  the menu event (On Tour Event)
 * @return 0x100 for kONOPTION and kONMISC, else 0x101
 */
int cFEStateChallengePopup::onWidgetMenu(cUIMenu* pMenu, unsigned int key, unsigned int)
{
    int result = 257;
    if (key < 10) {
        if (key < 8) {
            result = 257;
        } else {
            return 0x100;
        }
    }
    return result;
}
#endif

//100%
INCLUDE_ASM("fe/festatenetchallenge", onWidgetCreate__22cFEStateChallengePopupP8cUIThing);
#ifdef SKIP_ASM
struct cUIText;
extern "C" unsigned char cUIListBox_addEntryByAsciiString(void* self, const char* text, int data);
extern unsigned char cFEStateChallengePopup_raceSetup_E128[8] __asm__("cFEStateChallengePopup_raceSetup");

static inline int IsHash1AE128(int id, char* name) { return id == GetHashValue32(name); }

/**
 * Sets up the challenge popup's widgets as the screen creates them.
 *
 * "TextTitle", "TextSelectPeakEvent" and "TextRankedGame" are made visible (slot 9, setVisible); "TextPlayerName"
 * shows LobbyMan's mOpponent; "Textselectevent" gets id 7 (setUseStaticColour(1)); the peak, course and event labels
 * get their "kT_OVRCMN..." texts. "TextSubmit" ("kT_CMNSubmit") gets id 9 and "TextCancel" ("kT_BTNCancel") id 10.
 * The list boxes are filled and kept: "ListBoxRankedGame" (yes 1 / no 0) mpLBRankedGame, "ListBoxCPURiders" (none,
 * 1-4, set to cFEStateChallengePopup_raceSetup's fifth byte) mpLBCPURiders, "ListBoxPowerUps", "ListBoxMultipliers" and "ListBoxPointicons"
 * (yes 0 / no 1) in their members. "MenuChallenge" gets attribute bit 7.
 *
 * @param pWidget  the widget being created (On Tour pWidget)
 */
void cFEStateChallengePopup::onWidgetCreate(cUIThing* pWidget)
{
    cUIText* item = (cUIText*)pWidget;
    if (IsHash1AE128(item->mHashName, "TextTitle")) {
        item->setVisible(1);
    } else if (IsHash1AE128(item->mHashName, "TextPlayerName")) {
        item->setAsciiString((LobbyMan_mLobbyMan->mOpponent.Str));
        item->setVisible(1);
    } else if (IsHash1AE128(item->mHashName, "TextSelectPeakEvent")) {
        item->setVisible(1);
    } else if (IsHash1AE128(item->mHashName, "Textselectevent")) {
        item->mMiscData = 7;
        item->setUseStaticColour(1);
    } else if (IsHash1AE128(item->mHashName, "PeakLabel")) {
        item->setUnicodeStringByID(GetHashValue32("kT_OVRCMNPeakColon"));
        item->setVisible(1);
    } else if (IsHash1AE128(item->mHashName, "CourseLabel")) {
        item->setUnicodeStringByID(GetHashValue32("kT_OVRCMNCourseColon"));
        item->setVisible(1);
    } else if (IsHash1AE128(item->mHashName, "EventLabel")) {
        item->setUnicodeStringByID(GetHashValue32("kT_OVRCMNEventColon"));
        item->setVisible(1);
    } else if (IsHash1AE128(item->mHashName, "TextRankedGame")) {
        item->setVisible(1);
    } else if (IsHash1AE128(item->mHashName, "TextSubmit")) {
        item->setUnicodeStringByID(GetHashValue32("kT_CMNSubmit"));
        item->mMiscData = 9;
        item->setUseStaticColour(1);
        item->setVisible(1);
        item->setUseStaticColour(1);
    } else if (IsHash1AE128(item->mHashName, "TextCancel")) {
        item->setUnicodeStringByID(GetHashValue32("kT_BTNCancel"));
        item->mMiscData = 10;
        item->setVisible(1);
    } else if (IsHash1AE128(item->mHashName, "ListBoxRankedGame")) {
        addEntryByStringID__10cUIListBoxUiPv(item, GetHashValue32("kT_CMNYes"), 1);
        addEntryByStringID__10cUIListBoxUiPv(item, GetHashValue32("kT_CMNNo"), 0);
        item->setVisible(1);
        static_cast<cUIListBox*>(pWidget)->setUseStaticColour(true);
        mpLBRankedGame = static_cast<cUIListBox*>(pWidget);
    } else if (IsHash1AE128(item->mHashName, "ListBoxCPURiders")) {
        addEntryByStringID__10cUIListBoxUiPv(item, GetHashValue32("kT_CMNHUDNone"), 0);
        cUIListBox_addEntryByAsciiString(item, "1", 1);
        cUIListBox_addEntryByAsciiString(item, "2", 2);
        cUIListBox_addEntryByAsciiString(item, "3", 3);
        cUIListBox_addEntryByAsciiString(item, "4", 4);
        item->setVisible(1);
        static_cast<cUIListBox*>(pWidget)->setUseStaticColour(true);
        mpLBCPURiders = static_cast<cUIListBox*>(pWidget);
        setCurrentEntryByIndex__10cUIListBoxi(item, cFEStateChallengePopup_raceSetup_E128[4]);
    } else if (IsHash1AE128(item->mHashName, "ListBoxPowerUps")) {
        addEntryByStringID__10cUIListBoxUiPv(item, GetHashValue32("kT_CMNYes"), 0);
        addEntryByStringID__10cUIListBoxUiPv(item, GetHashValue32("kT_CMNNo"), 1);
        item->setVisible(1);
        static_cast<cUIListBox*>(pWidget)->setUseStaticColour(true);
        mpLBPowerUps = static_cast<cUIListBox*>(pWidget);
    } else if (IsHash1AE128(item->mHashName, "ListBoxMultipliers")) {
        addEntryByStringID__10cUIListBoxUiPv(item, GetHashValue32("kT_CMNYes"), 0);
        addEntryByStringID__10cUIListBoxUiPv(item, GetHashValue32("kT_CMNNo"), 1);
        item->setVisible(1);
        static_cast<cUIListBox*>(pWidget)->setUseStaticColour(true);
        mpLBMultipliers = static_cast<cUIListBox*>(pWidget);
    } else if (IsHash1AE128(item->mHashName, "ListBoxPointicons")) {
        addEntryByStringID__10cUIListBoxUiPv(item, GetHashValue32("kT_CMNYes"), 0);
        addEntryByStringID__10cUIListBoxUiPv(item, GetHashValue32("kT_CMNNo"), 1);
        item->setVisible(1);
        static_cast<cUIListBox*>(pWidget)->setUseStaticColour(true);
        mpLBPointIcons = static_cast<cUIListBox*>(pWidget);
    } else if (IsHash1AE128(item->mHashName, "MenuChallenge")) {
        item->mAttr.mWrap = true;
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatenetchallenge", applyRaceOptions__22cFEStateChallengePopup);
#ifdef SKIP_ASM
// The race-option word 6 of cBERules_mRules: bits 6-8 are the challenge's "no icon" rules (the popup's yes/no lists
// store 0 for yes). Names ours, after On Tour's cBERules accessors [O] getNoIconMultiplier / getNoIconPoints /
// getNoIconPowerUp.
/**
 * Copies the challenge popup's option list boxes into the race setup.
 *
 * Only with a screen. mpLBRankedGame's value (non-zero) goes to the network interface's ranked flag (cBENetworkInterface_networkOpt.bIsRankedGame,
 * bIsRankedGame), followed by that interface's vtable entry 1. mpLBMultipliers, mpLBPointIcons and mpLBPowerUps go to
 * bits 6, 7 and 8 of the race-option word at cBERules_mRules + 0x18; mpLBCPURiders becomes the new-race interface's AI count
 * (cBENewRaceInterface::setNumberAI), followed by its vtable entry 1. Called from
 * cFEStateChallengePopup::onWidgetEvent.
 */
void cFEStateChallengePopup::applyRaceOptions()
{
    if (mpScreen != 0) {
        cBEInterface* iface = SSXApp->BE->getInterface(7);
        cBENetworkInterface_networkOpt.bIsRankedGame = mpLBRankedGame->getCurrentEntryData() != 0;
        iface->submit();
        int multipliers = mpLBMultipliers->getCurrentEntryData();
        tBERuleOptionDB* rules = &cBERules_mRules;
        rules->MyRules.NoIconMultiplier = multipliers;
        rules->MyRules.NoIconPowerUp = mpLBPowerUps->getCurrentEntryData();
        rules->MyRules.NoIconPoints = mpLBPointIcons->getCurrentEntryData();
        cBENewRaceInterface* nr = (cBENewRaceInterface*)cBE::getBE()->getInterface(0);
        nr->setNumberAI(mpLBCPURiders->getCurrentEntryData());
        nr->submit();
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatenetchallenge", onWidgetEvent__22cFEStateChallengePopupP8cUIThingUi);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
extern "C" void* cFEStateEventSelect_cFEStateEventSelect1_E7A0(void* mem, cUIEngine* a1,
        int a2) __asm__("__19cFEStateEventSelectP9cUIEngine");




/**
 * Handles the challenge popup's widgets: event selection, sending or cancelling the challenge and the option boxes.
 *
 * A null widget is ignored. kONNEXT by id: 7 saves the options (cFEStateChallengePopup::applyRaceOptions), sets
 * cUITemplate_MAP::mPeak, clears cUITemplate_MAP::mMapStyle / cUITemplate_MAP::mMapFEStart and pushes a
 * cFEStateEventSelect (mode 1); 9 (submit), unless mbChallengeSent, saves the
 * options, marks the challenge sent (cFEStateChallengePopup::setChallengeSent), stores the ranked flag in the network options, sets the race
 * options (all on with no AI riders when ranked, else from the multiplier, power-up, point-icon and CPU-rider boxes)
 * and sends the challenge to mOpponent (LobbyMan::challengePlayer); 10 cancels a sent challenge (LobbyMan::cancelChallenge(0, 1)) and pops
 * the popup (cUIStateStack::popToFloor). kONPREV cancels (LobbyMan::cancelChallenge(0, mbChallengeSent)) and pops. kONCHANGE (a list
 * box changed) applies that box's value at once; kONGAINFOCUS and kONLOSEFOCUS call cFEStateChallengePopup::showListBoxArrows with 1 / 0; kONOPTION
 * is ignored; the rest go to the cFEStateNet handler.
 *
 * @param pWidget  the widget (On Tour pWidget); null is ignored
 * @param msg  the widget event (On Tour Event)
 */
void cFEStateChallengePopup::onWidgetEvent(cUIThing* pWidget, unsigned int msg)
{
    if (((void*)pWidget) == 0) {
        return;
    }
    switch (msg) {
    case cUIState::kONNEXT:
        switch (pWidget->mMiscData) {
        case 7: {
            applyRaceOptions();
            cUITemplate_MAP::mPeak = 1;
            cUITemplate_MAP::mMapStyle = 0;
            cUITemplate_MAP::mMapFEStart = 0;
#if RETAIL_VTABLES
            cFEStateEventSelect* popup = (cFEStateEventSelect*)cFEStateEventSelect_cFEStateEventSelect1_E7A0(
                    cMemMan_alloc(828, "cFEStateEventSelect", 0x100, 0), mpEngine, 1);
#else
            cFEStateEventSelect* popup = new ("cFEStateEventSelect", 0x100, 0) cFEStateEventSelect(mpEngine);
#endif /* RETAIL_VTABLES */
            popup->mAttrState = (popup->mAttrState & ~0x3F00) | 0x100;
            mpEngine->mStateStack.pushSpecial(popup, false, false);
            break;
        }
        case 9: {
            if (mbChallengeSent) {
                break;
            }
            applyRaceOptions();
            setChallengeSent();
            cBEInterface* opts = SSXApp->BE->getInterface(7);
            cBENetworkInterface_networkOpt.bIsRankedGame = mpLBRankedGame->getCurrentEntryData() != 0;
            opts->submit();
            if (mpLBRankedGame->getCurrentEntryData()) {
                cBERules_mRules.MyRules.NoIconMultiplier = 1;
                cBERules_mRules.MyRules.NoIconPoints = 1;
                cBERules_mRules.MyRules.NoIconPowerUp = 1;
                cBENewRaceInterface* race = (cBENewRaceInterface*)cBE::getBE()->getInterface(0);
                race->setNumberAI(0);
                race->submit();
            } else {
                cBERules_mRules.MyRules.NoIconMultiplier = mpLBMultipliers->getCurrentEntryData();
                cBERules_mRules.MyRules.NoIconPowerUp = mpLBPowerUps->getCurrentEntryData();
                cBERules_mRules.MyRules.NoIconPoints = mpLBPointIcons->getCurrentEntryData();
                cBENewRaceInterface* race = (cBENewRaceInterface*)cBE::getBE()->getInterface(0);
                race->setNumberAI(mpLBCPURiders->getCurrentEntryData());
                race->submit();
            }
            LobbyMan_mLobbyMan->challengePlayer((LobbyMan_mLobbyMan->mOpponent.Str), mCurrentCtrl);
            break;
        }
        case 10:
            if (mbChallengeSent) {
                LobbyMan_mLobbyMan->cancelChallenge(0, 1);
            }
            mpEngine->mStateStack.popToFloor();
            break;
        }
        break;
    case cUIState::kONPREV:
        LobbyMan_mLobbyMan->cancelChallenge(0, mbChallengeSent);
        mpEngine->mStateStack.popToFloor();
        break;
    case cUIState::kONCHANGE:
        if (((void*)pWidget) == (void*)mpLBRankedGame) {
            cBEInterface* opts = SSXApp->BE->getInterface(7);
            cBENetworkInterface_networkOpt.bIsRankedGame = mpLBRankedGame->getCurrentEntryData() != 0;
            opts->submit();
            setOptionListBoxes(mpLBRankedGame->getCurrentEntryData() != 0);
            setOptionsLocked(mbChallengeSent);
        } else if (((void*)pWidget) == (void*)mpLBMultipliers) {
            cBERules_mRules.MyRules.NoIconMultiplier = ((cUIListBox*)pWidget)->getCurrentEntryData();
        } else if (((void*)pWidget) == (void*)mpLBPowerUps) {
            cBERules_mRules.MyRules.NoIconPowerUp = ((cUIListBox*)pWidget)->getCurrentEntryData();
        } else if (((void*)pWidget) == (void*)mpLBPointIcons) {
            cBERules_mRules.MyRules.NoIconPoints = ((cUIListBox*)pWidget)->getCurrentEntryData();
        } else if (((void*)pWidget) == (void*)mpLBCPURiders) {
            cBENewRaceInterface* race = (cBENewRaceInterface*)cBE::getBE()->getInterface(0);
            race->setNumberAI(mpLBCPURiders->getCurrentEntryData());
            cFEStateChallengePopup_raceSetup_w[1] = mpLBCPURiders->getCurrentEntryData();
            race->submit();
        }
        break;
    case cUIState::kONGAINFOCUS:
        showListBoxArrows((cUIText*)pWidget, 1);
        break;
    case cUIState::kONLOSEFOCUS:
        showListBoxArrows((cUIText*)pWidget, 0);
        break;
    case cUIState::kONOPTION:
        break;
    default:
        cFEStateNet::onWidgetEvent(pWidget, msg);
        break;
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatenetchallenge", publishPresence__22cFEStateChallengePopup);
#ifdef SKIP_ASM
/**
 * Sets the player's EA Messenger presence to "Challenging" LobbyMan's mOpponent.
 *
 * cFEStateChallengePopup's vtable entry 32 (cFEStateNet's presence refresh). Gets BuddyMan (created or reconnected on
 * demand) and calls BuddyMan::setPresence(BuddyMan, 1, 7, mOpponent, 0, 0).
 */
void cFEStateChallengePopup::publishPresence()
{
    if (BuddyMan_mBuddyMan == 0) {
        BuddyMan::createInstance();
    }
    if (BuddyMan_isLoggedIn(BuddyMan_mBuddyMan) == 0) {
        BuddyMan_mBuddyMan->reconnect();
    }
    if (BuddyMan_mBuddyMan == 0) {
        LobbyMan_mLobbyMan->disconnect();
    }
    BuddyMan_mBuddyMan->setPresence(1, 7, LobbyMan_mLobbyMan->mOpponent.Str, 0, 0);
}
#endif

//100%
INCLUDE_ASM("fe/festatenetchallenge", setOptionsLocked__22cFEStateChallengePopupi);
#ifdef SKIP_ASM
struct cUIText;



/**
 * Locks or unlocks the challenge option widgets (vtable entry 8, setStatic) while a challenge is pending.
 *
 * Only with a screen. Sets the static flag to @p on for "PairRankedGame", mpLBRankedGame, "Textselectevent" and each
 * option's pair and list box ("PairNumCPURiders"/mpLBCPURiders, "PairPowerUps"/mpLBPowerUps,
 * "PairMultipliers"/mpLBMultipliers, "PairPointIcons"/mpLBPointIcons). When unlocking, an option the event does not
 * allow (mpEventOptions [0] CPU riders, [1] power-ups, [3] multipliers, [2] point icons is 0), or any of them in a
 * ranked game (cBENetworkInterface_networkOpt.bIsRankedGame), is set static again right away.
 *
 * @param on  1 to lock (challenge sent), 0 to unlock
 */
void cFEStateChallengePopup::setOptionsLocked(int on)
{
    if (mpScreen == 0) {
        return;
    }
    SSXApp->BE->getInterface(7);
    int locked = cBENetworkInterface_networkOpt.bIsRankedGame;
    cUIThing* widget = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32("PairRankedGame"));
    if (widget != 0) {
        widget->setStatic(on);
    }
    widget = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32("PairNumCPURiders"));
    if (widget != 0) {
        mpLBCPURiders->setStatic(on);
        widget->setStatic(on);
        if (on == 0) {
            {
            widget->setStatic(mpEventOptions[0] == 0 || locked != 0);
        }
            {
            mpLBCPURiders->setStatic(mpEventOptions[0] == 0 || locked != 0);
        }
        }
    }
    widget = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32("PairPowerUps"));
    if (widget != 0) {
        widget->setStatic(on);
        mpLBPowerUps->setStatic(on);
        if (on == 0) {
            {
            mpLBPowerUps->setStatic(mpEventOptions[1] == 0 || locked != 0);
        }
            {
            widget->setStatic(mpEventOptions[1] == 0 || locked != 0);
        }
        }
    }
    widget = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32("PairMultipliers"));
    if (widget != 0) {
        widget->setStatic(on);
        mpLBMultipliers->setStatic(on);
        if (on == 0) {
            {
            mpLBMultipliers->setStatic(mpEventOptions[3] == 0 || locked != 0);
        }
            {
            widget->setStatic(mpEventOptions[3] == 0 || locked != 0);
        }
        }
    }
    widget = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32("PairPointIcons"));
    if (widget != 0) {
        widget->setStatic(on);
        mpLBPointIcons->setStatic(on);
        if (on == 0) {
            {
            mpLBPointIcons->setStatic(mpEventOptions[2] == 0 || locked != 0);
        }
            {
            widget->setStatic(mpEventOptions[2] == 0 || locked != 0);
        }
        }
    }
    widget = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32("Textselectevent"));
    if (widget != 0) {
        widget->setStatic(on);
    }
    mpLBRankedGame->setStatic(on);
}
#endif

//100%
INCLUDE_ASM("fe/festatenetchallenge", setOptionListBoxes__22cFEStateChallengePopupi);
#ifdef SKIP_ASM
// From candidtheartist's fork (github.com/candidtheartist/ssx3), via its pull request to this repository.
// cFEStateChallengePopup_raceSetup is 8 bytes; the byte read is its second word's low byte (+4).
extern unsigned char cFEStateChallengePopup_raceSetup_AF098[8] __asm__("cFEStateChallengePopup_raceSetup");

/**
 * Sets the challenge option list boxes from the current race options, or to their defaults.
 *
 * With @p all: power-ups, multipliers and point icons to entry 1 and CPU riders to entry 0. Otherwise each of
 * power-ups, multipliers and point icons shows its bit (8, 6, 7) of the race-option word D_005308D0 when mpEventOptions
 * allows it ([1], [3], [2]), else entry 1. CPU riders: when an event is set (newRace.cGameEvent) the new-race AI
 * count is set to 0 (then the interface's vtable entry 1) and the list shows 0; otherwise it shows the count saved in
 * cFEStateChallengePopup_raceSetup's second word (its low byte).
 *
 * @param all  non-zero to reset to the defaults
 */
void cFEStateChallengePopup::setOptionListBoxes(int all)
{
    cBENewRaceInterface* iface = (cBENewRaceInterface*)cBE::getBE()->getInterface(0);
    if (all) {
        mpLBPowerUps->setCurrentEntryByIndex(1);
        mpLBMultipliers->setCurrentEntryByIndex(1);
        mpLBPointIcons->setCurrentEntryByIndex(1);
        mpLBCPURiders->setCurrentEntryByIndex(0);
        return;
    }
    if (mpEventOptions[1] != 0) {
        mpLBPowerUps->setCurrentEntryByIndex((cBERules_mRules.MyRules.Flags >> 8) & 1);
    } else {
        mpLBPowerUps->setCurrentEntryByIndex(1);
    }
    if (mpEventOptions[3] != 0) {
        mpLBMultipliers->setCurrentEntryByIndex((cBERules_mRules.MyRules.Flags >> 6) & 1);
    } else {
        mpLBMultipliers->setCurrentEntryByIndex(1);
    }
    if (mpEventOptions[2] != 0) {
        int pointIconsBits = cBERules_mRules.MyRules.Flags >> 7;
        mpLBPointIcons->setCurrentEntryByIndex(pointIconsBits & 1);
    } else {
        mpLBPointIcons->setCurrentEntryByIndex(1);
    }
    if (cBENewRaceInterface_newRace.cGameEvent != 0) {
        iface->setNumberAI(0);
        iface->submit();
        mpLBCPURiders->setCurrentEntryByIndex(0);
    } else {
        mpLBCPURiders->setCurrentEntryByIndex(cFEStateChallengePopup_raceSetup_AF098[4]);
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatenetchallenge", showListBoxArrows__22cFEStateChallengePopupP7cUITexti);
#ifdef SKIP_ASM
struct cUIText;

static inline int IsHash1AF208(int id, char* name) { return id == GetHashValue32(name); }

static inline cUIThing* Get1AF208(cUIState* self, char* name)
{
    return (cUIThing*)self->mpScreen->getObjectByHashName(GetHashValue32(name));
}

/**
 * Shows or hides the left/right arrows ("InformLeftN" / "InformRightN") beside a challenge option list box.
 *
 * Picks N from the list box's hash name: ListBoxRankedGame 1, ListBoxCPURiders 2, ListBoxPowerUps 3, ListBoxMultipliers
 * 4, ListBoxPointicons 5; other widgets do nothing. Uses vtable entry 9 (setVisible) on each arrow found.
 *
 * @param item  the list box (null is ignored)
 * @param on  1 to show, 0 to hide
 */
void cFEStateChallengePopup::showListBoxArrows(cUIText* item, int on)
{
    if (item == 0) {
        return;
    }
    cUIThing* rightArrow = 0;
    cUIThing* leftArrow = 0;
    if (IsHash1AF208(item->mHashName, "ListBoxRankedGame")) {
        rightArrow = Get1AF208(this, "InformRight1");
        leftArrow = Get1AF208(this, "InformLeft1");
    } else if (IsHash1AF208(item->mHashName, "ListBoxCPURiders")) {
        rightArrow = Get1AF208(this, "InformRight2");
        leftArrow = Get1AF208(this, "InformLeft2");
    } else if (IsHash1AF208(item->mHashName, "ListBoxPowerUps")) {
        rightArrow = Get1AF208(this, "InformRight3");
        leftArrow = Get1AF208(this, "InformLeft3");
    } else if (IsHash1AF208(item->mHashName, "ListBoxMultipliers")) {
        rightArrow = Get1AF208(this, "InformRight4");
        leftArrow = Get1AF208(this, "InformLeft4");
    } else if (IsHash1AF208(item->mHashName, "ListBoxPointicons")) {
        rightArrow = Get1AF208(this, "InformRight5");
        leftArrow = Get1AF208(this, "InformLeft5");
    }
    if (rightArrow != 0) {
        rightArrow->setVisible(on);
    }
    if (leftArrow != 0) {
        leftArrow->setVisible(on);
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatenetchallenge", onErrorPopupEvent__22cFEStateChallengePopupP8cUIStatei);
#ifdef SKIP_ASM
/**
 * Handles the challenge popup's error popup (id 2101): OK or back closes every popup on the state stack.
 *
 * cFEStateChallengePopup's own virtual, slot 33 (cFEStateChallengePopup::onPopupEvent sends it popup 2101,
 * cFEStateNet::showChallengeErrorPopup's error popup). On kONSCREENPOPUPOPTION0 or kONSCREENPOPUPPREV it calls
 * cUIStateStack_popToState on the engine's state stack, which marks the stack's popups for removal (this state
 * included); other events go to cFEStateNet::onPopupEvent.
 *
 * @param popup  the popup state
 * @param event  popup event (kONSCREENPOPUPOPTION0 + chosen option, kONSCREENPOPUPPREV back, kONPOPUPDESTROY gone)
 */
void cFEStateChallengePopup::onErrorPopupEvent(void* popup, int event)
{
    if (event == cUIState::kONSCREENPOPUPOPTION0 || event == cUIState::kONSCREENPOPUPPREV) {
        cUIStateStack_popToState(&mpEngine->mStateStack);
        return;
    }
    cFEStateNet::onPopupEvent((cUIState*)popup, event);
}
#endif

//100%
INCLUDE_ASM("fe/festatenetchallenge", onPopupEvent__22cFEStateChallengePopupP8cUIStateUi);
#ifdef SKIP_ASM
/**
 * Hands a popup's event on the challenge popup to its slot 33 (cFEStateChallengePopup::onErrorPopupEvent) for popup id 0x835.
 *
 * Any other popup goes to the cFEStateNet handler (cFEStateNet::onPopupEvent).
 *
 * @param pPopup  the popup state that sent the event (On Tour pPopup)
 * @param Event  the popup event (On Tour Event)
 */
void cFEStateChallengePopup::onPopupEvent(cUIState*pPopup, unsigned int Event)
{
    if (pPopup->miMiscData == 2101) {
        onErrorPopupEvent(pPopup, Event);
    } else {
        cFEStateNet::onPopupEvent(pPopup, Event);
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatenetchallenge", onNetEvent__22cFEStateChallengePopupiPv);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).

/**
 * Handles online events on the challenge popup (cFEStateChallengePopup's vtable entry 31).
 *
 * 243 (challenge accepted) pushes a new cFEStateOnlineCharacterSelect. 237, 238, 240, 241, 242, 268, 274 and 275 unlock
 * the options (cFEStateChallengePopup::clearChallengeSent) and show the error popup cFEStateNet::showChallengeErrorPopup. 272 shows the wait-for-player popup
 * (cFEStateNet::showWaitPlayerPopup). 227 fills the opponent's stats (showOpponentStats) and kNetEvent_Ping the connection meter
 * (showOpponentConnection). 239 is ignored; anything else goes to cFEStateNet::onNetEvent.
 *
 * @param msgId  event type
 * @param data  the event
 * @return 0, or cFEStateNet::onNetEvent's result
 */
int cFEStateChallengePopup::onNetEvent(int msgId, void* data)
{
    switch (msgId) {
    case 243:
        pushState(new ("cFEStateOnlineCharacterSelect", 0x100, 0) cFEStateOnlineCharacterSelect(mpEngine));
        break;
    case 237: case 238: case 0xF0: case 241: case 242: case 268: case 274: case 275:
        clearChallengeSent();
        this->showChallengeErrorPopup(msgId);
        break;
    case 272:
        this->showWaitPlayerPopup();
        break;
    case 227:
        showOpponentStats(mpScreen, (online_FindPlayerEvent*)data);
        break;
    case kNetEvent_Ping:
        showOpponentConnection(mpScreen, (online_PingEvent*)((void*)data));
        break;
    default:
        return cFEStateNet::onNetEvent(msgId, data);
    case 239:
        break;
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("fe/festatenetchallenge", setChallengeSent__22cFEStateChallengePopup);
#ifdef SKIP_ASM
struct cUIText;



/**
 * Marks the challenge as sent: sets mbChallengeSent, shows "waiting for <opponent>" and locks the options.
 *
 * When "staticTextSetchallenge" exists: formats "kT_240WaitingChallenge" (looked up through SSXApp->FELocale's vtable
 * entry 4) with LobbyMan_mLobbyMan->mOpponent into it, sets "TextSubmit" static (not null-checked), selects row 7 of
 * "MenuChallenge" and locks the options (setOptionsLocked(1)).
 */
void cFEStateChallengePopup::setChallengeSent()
{
    char buf[0x400];
    mbChallengeSent = 1;
    cUIText* text = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32("staticTextSetchallenge"));
    if (text != 0) {
        char* name = LobbyMan_mLobbyMan->mOpponent.Str;
        cFELocale* locale = SSXApp->FELocale;
        sprintf1(buf, locale->getStringByHash(GetHashValue32("kT_240WaitingChallenge")), name);
        text->setUnicodeString((const unsigned short*)buf);
        cUIText* submitText = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32("TextSubmit"));
        submitText->setStatic(1);
        ((cUIMenu*)mpScreen->getObjectByHashName(GetHashValue32("MenuChallenge")))->setSelectedByIndex(7);
        setOptionsLocked(1);
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatenetchallenge", clearChallengeSent__22cFEStateChallengePopup);
#ifdef SKIP_ASM
struct cUIText;

/**
 * Resets the challenge to not sent: clears mbChallengeSent, restores the prompt and unlocks the options.
 *
 * When "staticTextSetchallenge" exists: shows "kT_241SetChallengeOptions" in it, clears "TextSubmit"'s static flag (not
 * null-checked) and unlocks the options (cFEStateChallengePopup::setOptionsLocked(self, 0)).
 */
void cFEStateChallengePopup::clearChallengeSent()
{
    mbChallengeSent = 0;
    cUIText* text = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32("staticTextSetchallenge"));
    if (text != 0) {
        text->setUnicodeStringByID(GetHashValue32("kT_241SetChallengeOptions"));
        mpScreen->getObjectByHashName(GetHashValue32("TextSubmit"))->setStatic(0);
        setOptionsLocked(0);
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatenetchallenge", fillRaceTexts__22cFEStateChallengePopupP19cBENewRaceInterfaceP9cUIScreen);
#ifdef SKIP_ASM
struct cUIText;
extern "C" int cBENewRaceInterface_getLocationPeak1(void* track);
extern "C" const char* cBENewRaceInterface_getLocationName1(void* track);

/**
 * Fills the challenge popup's race texts: peak number, event name and course name.
 *
 * Each is " " when @p iface is null. "TextPeak" shows "1".."3" from cBENewRaceInterface_getLocationPeak1 (the course's location record);
 * "TextEvent" shows cBENewRaceInterface::getEventName (the cGameEvent record), and when an event is set it first forces the AI count to 0
 * (setNumberAI, vtable entry 1), selects entry 0 of mpLBCPURiders and makes it static; "TextCourse" shows
 * cBENewRaceInterface_getLocationName1. The three callees ignore their argument and read the new-race interface's globals. The widgets are not
 * null-checked.
 *
 * @param iface  the new-race interface (only tested for null)
 * @param screen  the screen to fill (null: nothing)
 */
void cFEStateChallengePopup::fillRaceTexts(cBENewRaceInterface* iface, cUIScreen* screen)
{
    if (((void*)screen) == 0) {
        return;
    }
    cUIText* uiText = (cUIText*)screen->getObjectByHashName(GetHashValue32("TextPeak"));
    if (((void*)iface) == 0) {
        uiText->setAsciiString(" ");
    } else {
        switch (cBENewRaceInterface_getLocationPeak1(iface)) {
        case kPEAK_1:
            uiText->setAsciiString("1");
            break;
        case kPEAK_2:
            uiText->setAsciiString("2");
            break;
        case kPEAK_3:
            uiText->setAsciiString("3");
            break;
        }
    }
    uiText = (cUIText*)screen->getObjectByHashName(GetHashValue32("TextEvent"));
    if (((void*)iface) == 0) {
        uiText->setAsciiString(" ");
    } else {
        if (cBENewRaceInterface_newRace.cGameEvent != 0) {
            cBENewRaceInterface* iface = (cBENewRaceInterface*)cBE::getBE()->getInterface(0);
            iface->setNumberAI(0);
            iface->submit();
            mpLBCPURiders->setCurrentEntryByIndex(0);
            ((cUIThing*)mpLBCPURiders)->setStatic(1);
        }
        uiText->setAsciiString((const char*)iface->getEventName());
    }
    uiText = (cUIText*)screen->getObjectByHashName(GetHashValue32("TextCourse"));
    if (((void*)iface) == 0) {
        uiText->setAsciiString(" ");
    } else {
        uiText->setAsciiString(cBENewRaceInterface_getLocationName1(iface));
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatenetchallenge", clearOpponentStats);
#ifdef SKIP_ASM
struct cUIText;

static inline void Clear1AF930(void* screen, char* name)
{
    cUIText* uiText = (cUIText*)((cUIScreen*)screen)->getObjectByHashName(GetHashValue32(name));
    if (uiText != 0) {
        uiText->setAsciiString(" ");
    }
}

/**
 * Blanks the opponent stats texts on a challenge screen.
 *
 * Sets "TextPlayerName", "TextPlayerRank", "TextNumGames", "TextPlayerWinsRatio", "TextPlayerDisconnects" and
 * "TextPlayerConQuality" to " " (those that exist).
 *
 * @param screen  the screen (null: nothing)
 */
extern "C" void clearOpponentStats(cUIScreen* screen)
{
    if (((void*)screen) != 0) {
        Clear1AF930(screen, "TextPlayerName");
        Clear1AF930(screen, "TextPlayerRank");
        Clear1AF930(screen, "TextNumGames");
        Clear1AF930(screen, "TextPlayerWinsRatio");
        Clear1AF930(screen, "TextPlayerDisconnects");
        Clear1AF930(screen, "TextPlayerConQuality");
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatenetchallenge", showOpponentStats);
#ifdef SKIP_ASM
struct cUIText;
// PORT: usprintf is a varargs formatter (buf, fmt, ...); the unit declares a 3-arg view
extern "C" void usprintf_1AFA60(char* buf, const char* fmt, ...) __asm__("usprintf");
// PORT: SN soft-float float->double helper called by name

static inline unsigned short* Loc1AFA60(char* name)
{
    cFELocale* obj = SSXApp->FELocale;
    return obj->getStringByHash(GetHashValue32(name));
}



/**
 * Shows the opponent's stats from a find-player event (type 227) and pings the opponent.
 *
 * Copies the event's 20-byte stats record (+0x18) into LobbyMan_mLobbyMan->mOpponentStats and calls LobbyMan::pingPlayer with
 * LobbyMan's mOpponent and the event's address (+0x14). Then fills "TextPlayerName" (mOpponent, not the event's name),
 * "TextPlayerRank" ("kT_OVRCMNRanking" + rank, +0x18), "TextNumGames" ("kT_CMNGamesPlayed" + games, +0x20),
 * "TextPlayerWinsRatio" ("kT_CMNWinRatio" "%d / %d %02.2f%%": wins (+0x1C), games and wins / games * 100, 100 when wins
 * are not below games and non-zero) and "TextPlayerDisconnects" ("kT_CMNDisconnects" + the count, +0x24).
 *
 * @param screen  the screen to fill
 * @param msg  the find-player event
 */
extern "C" void showOpponentStats(cUIScreen* screen, online_FindPlayerEvent* msg)
{
    cBXString nameStr(LobbyMan_mLobbyMan->mOpponent);
    char buf[0x100];
    tLobbyStats* st = (tLobbyStats*)(&msg->mStats);
    (*(&LobbyMan_mLobbyMan->mOpponentStats)) = msg->mStats;
    LobbyMan_mLobbyMan->pingPlayer(nameStr.Str, msg->mAddr);
    cUIText* uiText = (cUIText*)screen->getObjectByHashName(GetHashValue32("TextPlayerName"));
    if (uiText != 0) {
        uiText->setAsciiString(nameStr.Str);
    }
    uiText = (cUIText*)screen->getObjectByHashName(GetHashValue32("TextPlayerRank"));
    if (uiText != 0) {
        unsigned short* name = Loc1AFA60("kT_OVRCMNRanking");
        usprintf_1AFA60(buf, "%s %d", name, msg->mStats.mRank);
        uiText->setUnicodeString((const unsigned short*)buf);
    }
    uiText = (cUIText*)screen->getObjectByHashName(GetHashValue32("TextNumGames"));
    if (uiText != 0) {
        unsigned short* name = Loc1AFA60("kT_CMNGamesPlayed");
        usprintf_1AFA60(buf, "%s %d", name, msg->mStats.mGamesPlayed);
        uiText->setUnicodeString((const unsigned short*)buf);
    }
    uiText = (cUIText*)screen->getObjectByHashName(GetHashValue32("TextPlayerWinsRatio"));
    if (uiText != 0) {
        int gamesPlayed = msg->mStats.mGamesPlayed;
        int wins = msg->mStats.mWins;
        float pct = 0.0f;
        if (wins < gamesPlayed) {
            pct = (float)wins / (float)gamesPlayed * 100.0f;
        } else if (wins != 0) {
            pct = 100.0f;
        }
        unsigned short* name = Loc1AFA60("kT_CMNWinRatio");
        usprintf_1AFA60(buf, "%s %d / %d     %02.2f%%", name, st->mWins, st->mGamesPlayed, fptodp(pct));
        uiText->setUnicodeString((const unsigned short*)buf);
    }
    uiText = (cUIText*)screen->getObjectByHashName(GetHashValue32("TextPlayerDisconnects"));
    if (uiText != 0) {
        unsigned short* name = Loc1AFA60("kT_CMNDisconnects");
        usprintf_1AFA60(buf, "%s %d", name, st->mDisconnects);
        uiText->setUnicodeString((const unsigned short*)buf);
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("fe/festatenetchallenge", showOpponentConnection);
#ifdef SKIP_ASM
struct cUIText;

/**
 * Shows the opponent's connection quality from a ping event (type 229).
 *
 * Its first parameter, self, is the screen. When "TextPlayerConQuality" exists: sets it to "kT_CMNConnection" and draws
 * meter 0 from the event's ping (+0xC) with showQualityMeter.
 *
 * @param msg  the ping event
 */
extern "C" void showOpponentConnection(cUIScreen* self, online_PingEvent* msg)
{
    cUIText* text = (cUIText*)self->getObjectByHashName(GetHashValue32("TextPlayerConQuality"));
    if (text != 0) {
        text->setUnicodeStringByID(GetHashValue32("kT_CMNConnection"));
        showQualityMeter(self, 0, msg->mPing);
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatenetchallenge", __30cFEStateChallengeReceivedPopupP9cUIEngineP11cFEStateNetPCc);
#ifdef SKIP_ASM
// PORT: cFEStateNet::cFEStateNet takes (self, a1, a2); the unit declares it with one arg

/**
 * Constructs the "challenge received" popup state for one challenger.
 *
 * Runs the cFEStateNet constructor (cFEStateNet::cFEStateNet) with the engine and parent, stores
 * cFEStateChallengeReceivedPopup_vtbl, builds mszChallenger from @p name, clears mbAccepted, sets mHashName 0x40 and
 * clears cFEStateChallengePopup_raceSetup.
 *
 * @param pEngine  the UI engine (On Tour cUIState's pEngine)
 * @param pParentState  the parent state (On Tour pParentState)
 * @param name  the challenger's name
 */
cFEStateChallengeReceivedPopup::cFEStateChallengeReceivedPopup(cUIEngine* pEngine, cFEStateNet* pParentState,
    const char* name)
    : cFEStateNet(pEngine, pParentState), mszChallenger(name)
{
    mbAccepted = 0;
    mHashName = 0x40;
    cFEStateChallengePopup_raceSetup = 0;
}
#endif

//100%
INCLUDE_ASM("fe/festatenetchallenge", onCreateScreen__30cFEStateChallengeReceivedPopup);
#ifdef SKIP_ASM
extern "C" void fillRaceTexts__30cFEStateChallengeReceivedPopupP19cBENewRaceInterfaceP9cUIScreen(
        cFEStateChallengeReceivedPopup* self, void* iface, cUIScreen* screen);


// The new-race interface's submit (slot 1) called through an int-returning slot type: as the real void virtual call
// g++ swaps the two registers it loads the slot into ($2 / $3), so this one call stays written out.
static inline void submit_FE68(cBEInterface* iface)
{
    iface->submit();
}

/**
 * Creates the "241challenge_received_popup" screen and loads the received challenge's race settings.
 *
 * Calls publishPresence() (its slot 32), adds and plays the screen (returns if none), makes sure BuddyMan exists and is
 * connected and looks the challenge up by mszChallenger (BuddyMan::getChallengeFrom). Copies the name to LobbyMan
 * (+0x98) and the record's stats to LobbyMan's mOpponentStats before checking the record for null, so a missing
 * challenge is read through a null pointer. Then copies the record's name to LobbyMan (+0x8C), rebuilds the race-option
 * bits (cBERules_mRules, cleared first), the race flag cBENewRaceInterface_newRace.iLocationIdx, game mode, event and
 * AI count on the new-race interface and the ranked flag on the network interface (committing both), and fills the
 * screen (cFEStateChallengeReceivedPopup::fillRaceTexts, LobbyMan::findPlayer, clearOpponentStats). The comment above
 * it ("race-setup screen") is loose.
 */
void cFEStateChallengeReceivedPopup::onCreateScreen()
{
    publishPresence();
    cUIEngine* engine = mpEngine;
    cUIScreen* screen = engine->addScreenByHashName(this, GetHashValue32("241challenge_received_popup"), 0);
    mpScreen = screen;
    if (screen == 0)
        return;
    screen->playFrame(0, 0);
    if (BuddyMan_mBuddyMan == 0)
        BuddyMan::createInstance();
    if (BuddyMan_isLoggedIn(BuddyMan_mBuddyMan) == 0)
        BuddyMan_mBuddyMan->reconnect();
    if (BuddyMan_mBuddyMan == 0)
        LobbyMan_mLobbyMan->disconnect();
    cBXString* name = &mszChallenger;
    cChallenger* challenge = (cChallenger*)BuddyMan_mBuddyMan->getChallengeFrom(mszChallenger.Str);
    cBXString_operatorE(&LobbyMan_mLobbyMan->mOpponent, name);
    LobbyMan_mLobbyMan->mOpponentStats = challenge->mStats;
    if (challenge == 0)
        return;
    cBXString_operatorE1(&LobbyMan_mLobbyMan->mMatch.mChallengeMessage, challenge->mMessage.Str);
    MEM_fill(&cBERules_mRules, 0, 0x20);
    cBERules_mRules.MyRules.NoIconMultiplier = challenge->mbMultipliers;
    cBERules_mRules.MyRules.NoIconPoints = challenge->mbPointIcons;
    cBERules_mRules.MyRules.NoIconPowerUp = challenge->mbPowerUps;
    cBENewRaceInterface* be = (cBENewRaceInterface*)cBE::getBE()->getInterface(0);
    cBENewRaceInterface_newRace.iLocationIdx = challenge->miLocation;
    cBENewRaceInterface::bIsBamLocation = 1;
    be->setGameMode(challenge->miGameMode);
    be->setGameEvent(challenge->miGameEvent);
    be->setNumberAI(challenge->miNumberAI);
    submit_FE68(be);
    cBEInterface* net = SSXApp->BE->getInterface(7);
    cBENetworkInterface_networkOpt.bIsRankedGame = challenge->mbRanked;
    net->submit();
    this->fillRaceTexts(be, mpScreen);
    LobbyMan_mLobbyMan->findPlayer(LobbyMan_mLobbyMan->mOpponent.Str);
    clearOpponentStats(mpScreen);
}
#endif

//100%
INCLUDE_ASM("fe/festatenetchallenge", publishPresence__30cFEStateChallengeReceivedPopup);
#ifdef SKIP_ASM
/**
 * Sets the player's EA Messenger presence to "Being challenged" by mszChallenger.
 *
 * cFEStateChallengeReceivedPopup's vtable entry 32 (cFEStateNet's presence refresh). Gets BuddyMan (created or
 * reconnected on demand) and calls BuddyMan::setPresence(BuddyMan, 1, 8, mszChallenger, 0, 0).
 */
void cFEStateChallengeReceivedPopup::publishPresence()
{
    if (BuddyMan_mBuddyMan == 0) {
        BuddyMan::createInstance();
    }
    if (BuddyMan_isLoggedIn(BuddyMan_mBuddyMan) == 0) {
        BuddyMan_mBuddyMan->reconnect();
    }
    if (BuddyMan_mBuddyMan == 0) {
        LobbyMan_mLobbyMan->disconnect();
    }
    BuddyMan_mBuddyMan->setPresence(1, 8, mszChallenger.Str, 0, 0);
}
#endif

//100%
INCLUDE_ASM("fe/festatenetchallenge", onUpdate__30cFEStateChallengeReceivedPopup);
#ifdef SKIP_ASM
/**
 * Updates the challenge-received popup: just the cFEStateNet update (cFEStateNet::onUpdate).
 */
void cFEStateChallengeReceivedPopup::onUpdate()
{
    cFEStateNet::onUpdate();
}
#endif

//100%
INCLUDE_ASM("fe/festatenetchallenge", onWidgetCreate__30cFEStateChallengeReceivedPopupP8cUIThing);
#ifdef SKIP_ASM
struct cUIText;

static inline int IsHash_001B0150(int id, char* name) { return id == GetHashValue32(name); }

/**
 * Sets up the challenge-received widgets as the screen creates them.
 *
 * "TextAccept" ("kT_BTNAccept") gets id 0xB, "TextDecline" id 0xC, "TextSelectPeakEvent" id 7; "TextPlayerName" shows
 * mOpponent; the peak, course and event labels get their texts. The result texts: "TextRankedGameResult" always shows
 * "True"; "TextCPURidersResult" the AI count (newRace.iNumberAI, "%d" or "kT_CMNHUDNone"); "TextMultipliers Result" and
 * "TextPointiconsResult" No / Yes from bits 6 / 7 of D_005308D0. "TextPowerUpsResult" gets No / Yes from bit 8 and is
 * then overwritten with "True". The last branches for "TextRankedGameResult" and "TextCPURidersResult" can never run
 * (they are matched earlier). "MenuChallenge" gets attribute bit 7.
 *
 * @param obj  the widget being created (On Tour pWidget)
 */
void cFEStateChallengeReceivedPopup::onWidgetCreate(cUIThing* obj)
{
    char buf[16];
    cUIThing* widget = (cUIThing*)obj;
    cUIText* uiText = (cUIText*)obj;
    if (IsHash_001B0150(widget->mHashName, "TextTitle")) {
        obj->setVisible(1);
    } else if (IsHash_001B0150(widget->mHashName, "TextAccept")) {
        uiText->setUnicodeStringByID(GetHashValue32("kT_BTNAccept"));
        widget->mMiscData = 11;
        obj->setVisible(1);
    } else if (IsHash_001B0150(widget->mHashName, "TextDecline")) {
        widget->mMiscData = 0xC;
        obj->setVisible(1);
    } else if (IsHash_001B0150(widget->mHashName, "TextPlayerName")) {
        uiText->setAsciiString((LobbyMan_mLobbyMan->mOpponent.Str));
        obj->setVisible(1);
    } else if (IsHash_001B0150(widget->mHashName, "TextSelectPeakEvent")) {
        widget->mMiscData = 7;
        obj->setVisible(1);
    } else if (IsHash_001B0150(widget->mHashName, "PeakLabel")) {
        uiText->setUnicodeStringByID(GetHashValue32("kT_OVRCMNPeakColon"));
        obj->setVisible(1);
    } else if (IsHash_001B0150(widget->mHashName, "CourseLabel")) {
        uiText->setUnicodeStringByID(GetHashValue32("kT_OVRCMNCourseColon"));
        obj->setVisible(1);
    } else if (IsHash_001B0150(widget->mHashName, "EventLabel")) {
        uiText->setUnicodeStringByID(GetHashValue32("kT_OVRCMNEventColon"));
        obj->setVisible(1);
    } else if (IsHash_001B0150(widget->mHashName, "TextRankedGame")) {
        obj->setVisible(1);
    } else if (IsHash_001B0150(widget->mHashName, "TextRankedGameResult")) {
        uiText->setAsciiString("True");
        obj->setVisible(1);
    } else if (IsHash_001B0150(widget->mHashName, "TextCPURidersResult")) {
        cBE::getBE()->getInterface(0);
        int n = cBENewRaceInterface_newRace.iNumberAI;
        if (n == 0) {
            uiText->setUnicodeStringByID(GetHashValue32("kT_CMNHUDNone"));
        } else {
            sprintf(buf, "%d", n);
            uiText->setAsciiString(buf);
        }
    } else if (IsHash_001B0150(widget->mHashName, "TextPowerUpsResult")) {
        if ((cBERules_mRules.MyRules.Flags >> 8) & 1) {
            uiText->setUnicodeStringByID(GetHashValue32("kT_CMNNo"));
        } else {
            uiText->setUnicodeStringByID(GetHashValue32("kT_CMNYes"));
        }
        uiText->setAsciiString("True");
    } else if (IsHash_001B0150(widget->mHashName, "TextMultipliersResult")) {
        if ((cBERules_mRules.MyRules.Flags >> 6) & 1) {
            uiText->setUnicodeStringByID(GetHashValue32("kT_CMNNo"));
        } else {
            uiText->setUnicodeStringByID(GetHashValue32("kT_CMNYes"));
        }
    } else if (IsHash_001B0150(widget->mHashName, "TextPointiconsResult")) {
        int pointIconsBit = cBERules_mRules.MyRules.Flags >> 7;
        if (pointIconsBit & 1) {
            uiText->setUnicodeStringByID(GetHashValue32("kT_CMNNo"));
        } else {
            uiText->setUnicodeStringByID(GetHashValue32("kT_CMNYes"));
        }
    } else if (IsHash_001B0150(widget->mHashName, "TextEventResult")) {
        obj->setVisible(1);
    } else if (IsHash_001B0150(widget->mHashName, "TextCourseResult")) {
        obj->setVisible(1);
    } else if (IsHash_001B0150(widget->mHashName, "TextRankedGameResult")) {
        obj->setVisible(1);
    } else if (IsHash_001B0150(widget->mHashName, "TextCPURidersResult")) {
        obj->setVisible(1);
    } else if (IsHash_001B0150(widget->mHashName, "MenuChallenge")) {
        widget->mAttr.mWrap = true;
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatenetchallenge", onWidgetEvent__30cFEStateChallengeReceivedPopupP8cUIThingUi);
#ifdef SKIP_ASM
extern "C" void setAccepted__30cFEStateChallengeReceivedPopup(cFEStateChallengeReceivedPopup* self);
extern "C" void declineChallenge__30cFEStateChallengeReceivedPopup(cFEStateChallengeReceivedPopup* self);

/**
 * Handles the challenge-received widgets: accept or decline the challenge.
 *
 * A null widget is ignored. kONNEXT on id 0xB, while mbAccepted is 0, accepts (cFEStateChallengeReceivedPopup::setAccepted) and tells LobbyMan
 * (LobbyMan::lockChallenge with mOpponent and mCurrentCtrl); on id 0xC declines (cFEStateChallengeReceivedPopup::declineChallenge). kONOPTION is ignored; the rest
 * go to the cFEStateNet handler.
 *
 * @param obj  the widget (On Tour pWidget); null is ignored
 * @param msg  the widget event (On Tour Event)
 */
void cFEStateChallengeReceivedPopup::onWidgetEvent(cUIThing* obj, unsigned int msg)
{
    if (((void*)obj) == 0) {
        return;
    }
    switch (msg) {
    case cUIState::kONNEXT:
        switch (obj->mMiscData) {
        case 11:
            if (mbAccepted == 0) {
                this->setAccepted();
                LobbyMan_mLobbyMan->lockChallenge((LobbyMan_mLobbyMan->mOpponent.Str), mCurrentCtrl);
            }
            break;
        case 0xC:
            this->declineChallenge();
            break;
        }
        break;
    case cUIState::kONOPTION:
        break;
    default:
        cFEStateNet::onWidgetEvent(obj, msg);
        break;
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatenetchallenge", onPopupEvent__30cFEStateChallengeReceivedPopupP8cUIStateUi);
#ifdef SKIP_ASM
/**
 * Hands a popup's event on the challenge-received popup to its slot 33 for popup id 0x835.
 *
 * Any other popup goes to the cFEStateNet handler (cFEStateNet::onPopupEvent).
 *
 * @param pPopup  the popup state that sent the event (On Tour pPopup)
 * @param Event  the popup event (On Tour Event)
 */
void cFEStateChallengeReceivedPopup::onPopupEvent(cUIState* pPopup, unsigned int Event)
{
    if (pPopup->miMiscData == 2101) {
        onErrorPopupEvent(pPopup, Event);
    } else {
        cFEStateNet::onPopupEvent(pPopup, Event);
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatenetchallenge", onErrorPopupEvent__30cFEStateChallengeReceivedPopupP8cUIStatei);
#ifdef SKIP_ASM
/**
 * Handles the received-challenge popup's error popup (id 2101): OK or back closes every popup on the stack.
 *
 * cFEStateChallengeReceivedPopup's own virtual, slot 33, the same body as cFEStateChallengePopup::onErrorPopupEvent:
 * on kONSCREENPOPUPOPTION0 or kONSCREENPOPUPPREV it calls cUIStateStack_popToState on the engine's state stack,
 * otherwise cFEStateNet::onPopupEvent.
 *
 * @param popup  the popup state
 * @param event  popup event (kONSCREENPOPUPOPTION0 + chosen option, kONSCREENPOPUPPREV back, kONPOPUPDESTROY gone)
 */
void cFEStateChallengeReceivedPopup::onErrorPopupEvent(void* popup, int event)
{
    if (event == cUIState::kONSCREENPOPUPOPTION0 || event == cUIState::kONSCREENPOPUPPREV) {
        cUIStateStack_popToState(&mpEngine->mStateStack);
        return;
    }
    cFEStateNet::onPopupEvent((cUIState*)popup, event);
}
#endif

//100%
INCLUDE_ASM("fe/festatenetchallenge", onGainTransition__30cFEStateChallengeReceivedPopupb);
#ifdef SKIP_ASM
/**
 * Prepares the challenge-received popup as it opens: calls its slot 32 and, the first time, fills the screen.
 *
 * The fill is cFEStateChallengeReceivedPopup::fillRaceTexts with the new-race interface and mpScreen.
 *
 * @param bFirstTime  nonzero the first time the state opens (On Tour bFirstTime)
 * @return 1 (the transition is done)
 */
bool cFEStateChallengeReceivedPopup::onGainTransition(bool bFirstTime)
{
    publishPresence();
    if (bFirstTime != 0) {
        this->fillRaceTexts(cBE::getBE()->getInterface(0), mpScreen);
    }
    return true;
}
#endif

//100%
INCLUDE_ASM("fe/festatenetchallenge", onWidgetMenu__30cFEStateChallengeReceivedPopupP7cUIMenuUiUi);
#ifdef SKIP_ASM
/**
 * Menu events on the challenge-received popup: reports kONOPTION and kONMISC as handled (0x100), every other as not
 * (0x101).
 *
 * @param pMenu  the menu (On Tour pMenu); unused
 * @param key  the menu event (On Tour Event)
 * @return 0x100 for kONOPTION and kONMISC, else 0x101
 */
int cFEStateChallengeReceivedPopup::onWidgetMenu(cUIMenu* pMenu, unsigned int key, unsigned int)
{
    int result = 257;
    if (key < 10) {
        if (key < 8) {
            result = 257;
        } else {
            return 0x100;
        }
    }
    return result;
}
#endif

//100%
INCLUDE_ASM("fe/festatenetchallenge", onNetEvent__30cFEStateChallengeReceivedPopupiPv);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).

/**
 * Handles online events on the received-challenge popup (cFEStateChallengeReceivedPopup's vtable entry 31).
 *
 * 239 removes mszChallenger's challenge from BuddyMan (BuddyMan::declineChallenge). 272 shows the wait-for-player popup
 * (cFEStateNet::showWaitPlayerPopup). 243 pushes a new cFEStateOnlineCharacterSelect. 227 / kNetEvent_Ping fill the challenger's stats
 * (showOpponentStats) and connection meter (showOpponentConnection). 237, 238, 240, 241, 268, 274 and 275 call cFEStateChallengeReceivedPopup::setAccepted, which
 * puts the screen in the accepted / waiting state (where the challenge popup's handler resets with cFEStateChallengePopup::clearChallengeSent), and
 * show the error popup cFEStateNet::showChallengeErrorPopup. Anything else goes to cFEStateNet::onNetEvent.
 *
 * @param msgId  event type
 * @param data  the event
 * @return 0, or cFEStateNet::onNetEvent's result
 */
int cFEStateChallengeReceivedPopup::onNetEvent(int msgId, void* data)
{
    switch (msgId) {
    case 239:
        if (BuddyMan_mBuddyMan == 0) {
            BuddyMan::createInstance();
        }
        if (BuddyMan_isLoggedIn(BuddyMan_mBuddyMan) == 0) {
            BuddyMan_mBuddyMan->reconnect();
        }
        if (BuddyMan_mBuddyMan == 0) {
            LobbyMan_mLobbyMan->disconnect();
        }
        BuddyMan_mBuddyMan->declineChallenge(mszChallenger.Str);
        break;
    case 272:
        this->showWaitPlayerPopup();
        break;
    case 237: case 238: case 0xF0: case 241: case 268: case 274: case 275:
        setAccepted();
        this->showChallengeErrorPopup(msgId);
        break;
    case 243:
        pushState(new ("cFEStateOnlineCharacterSelect", 0x100, 0) cFEStateOnlineCharacterSelect(mpEngine));
        break;
    case 227:
        showOpponentStats(mpScreen, (online_FindPlayerEvent*)data);
        break;
    case kNetEvent_Ping:
        showOpponentConnection(mpScreen, (online_PingEvent*)((void*)data));
        break;
    default:
        return cFEStateNet::onNetEvent(msgId, data);
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("fe/festatenetchallenge", fillRaceTexts__30cFEStateChallengeReceivedPopupP19cBENewRaceInterfaceP9cUIScreen);
#ifdef SKIP_ASM
struct cUIText;

/**
 * Fills the received-challenge screen's option texts from the race setup.
 *
 * Each is " " when @p iface is null. "TextEventResult" cBENewRaceInterface::getEventName, "TextCourseResult" cBENewRaceInterface_getLocationName1,
 * "TextRankedGameResult" Yes/No from cBENetworkInterface_networkOpt.bIsRankedGame; "TextPowerupsResult", "TextMultipliersResult" and
 * "TextPointiconsResult" show "kT_CMNNo" when bit 8, 6 or 7 of D_005308D0 is set, else "kT_CMNYes";
 * "TextCPURidersResult" shows the AI count (newRace.iNumberAI) or "kT_CMNHUDNone" when it is 0 or less.
 *
 * @param iface  the new-race interface (only tested for null)
 * @param screen  the screen (null: nothing)
 */
void cFEStateChallengeReceivedPopup::fillRaceTexts(void* iface, cUIScreen* screen)
{
    char buf[16];
    if (((void*)screen) == 0) {
        return;
    }
    cUIText* uiText = (cUIText*)screen->getObjectByHashName(GetHashValue32("TextEventResult"));
    if (uiText != 0) {
        if (iface == 0) {
            uiText->setAsciiString(" ");
        } else {
            uiText->setAsciiString((const char*)((cBENewRaceInterface*)iface)->getEventName());
        }
    }
    uiText = (cUIText*)screen->getObjectByHashName(GetHashValue32("TextCourseResult"));
    if (uiText != 0) {
        if (iface == 0) {
            uiText->setAsciiString(" ");
        } else {
            uiText->setAsciiString(cBENewRaceInterface_getLocationName1(iface));
        }
    }
    uiText = (cUIText*)screen->getObjectByHashName(GetHashValue32("TextRankedGameResult"));
    if (uiText != 0) {
        if (iface == 0) {
            uiText->setAsciiString(" ");
        } else {
            SSXApp->BE->getInterface(7);
            if (cBENetworkInterface_networkOpt.bIsRankedGame != 0) {
                uiText->setUnicodeStringByID(GetHashValue32("kT_CMNYes"));
            } else {
                uiText->setUnicodeStringByID(GetHashValue32("kT_CMNNo"));
            }
        }
    }
    uiText = (cUIText*)screen->getObjectByHashName(GetHashValue32("TextPowerupsResult"));
    if (uiText != 0) {
        if (iface == 0) {
            uiText->setAsciiString(" ");
        } else {
            if ((cBERules_mRules.MyRules.Flags >> 8) & 1) {
                uiText->setUnicodeStringByID(GetHashValue32("kT_CMNNo"));
            } else {
                uiText->setUnicodeStringByID(GetHashValue32("kT_CMNYes"));
            }
        }
    }
    uiText = (cUIText*)screen->getObjectByHashName(GetHashValue32("TextMultipliersResult"));
    if (uiText != 0) {
        if (iface == 0) {
            uiText->setAsciiString(" ");
        } else {
            if ((cBERules_mRules.MyRules.Flags >> 6) & 1) {
                uiText->setUnicodeStringByID(GetHashValue32("kT_CMNNo"));
            } else {
                uiText->setUnicodeStringByID(GetHashValue32("kT_CMNYes"));
            }
        }
    }
    uiText = (cUIText*)screen->getObjectByHashName(GetHashValue32("TextPointiconsResult"));
    if (uiText != 0) {
        if (iface == 0) {
            uiText->setAsciiString(" ");
        } else {
            int pointIconsBits = cBERules_mRules.MyRules.Flags >> 7;
            if (pointIconsBits & 1) {
                uiText->setUnicodeStringByID(GetHashValue32("kT_CMNNo"));
            } else {
                uiText->setUnicodeStringByID(GetHashValue32("kT_CMNYes"));
            }
        }
    }
    uiText = (cUIText*)screen->getObjectByHashName(GetHashValue32("TextCPURidersResult"));
    if (uiText != 0) {
        if (iface == 0) {
            uiText->setAsciiString(" ");
        } else {
            cBE::getBE()->getInterface(0);
            int n = cBENewRaceInterface_newRace.iNumberAI;
            if (n <= 0) {
                uiText->setUnicodeStringByID(GetHashValue32("kT_CMNHUDNone"));
            } else {
                sprintf(buf, "%d", n);
                uiText->setAsciiString(buf);
            }
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatenetchallenge", setAccepted__30cFEStateChallengeReceivedPopup);
#ifdef SKIP_ASM
struct cUIText;

/**
 * Puts the received-challenge screen in the accepted state: sets mbAccepted and shows "kT_OVRCMNWaitPlayer".
 *
 * With a screen: focuses "TextDecline" (vtable entry 7), selects row 1 of "MenuChallenge", makes
 * "staticTextSetchallenge" visible with "kT_OVRCMNWaitPlayer" and sets "TextAccept" static.
 */
void cFEStateChallengeReceivedPopup::setAccepted()
{
    mbAccepted = 1;
    if (mpScreen != 0) {
        cUIText* widget = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32("TextDecline"));
        if (widget != 0) {
            widget->setFocus(1);
        }
        cUIMenu* menu = static_cast<cUIMenu*>(mpScreen->getObjectByHashName(GetHashValue32("MenuChallenge")));
        if (menu != 0) {
            menu->setSelectedByIndex(1);
        }
        widget = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32("staticTextSetchallenge"));
        if (widget != 0) {
            widget->setVisible(1);
            widget->setUnicodeStringByID(GetHashValue32("kT_OVRCMNWaitPlayer"));
        }
        widget = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32("TextAccept"));
        if (widget != 0) {
            widget->setStatic(1);
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatenetchallenge", clearAccepted__30cFEStateChallengeReceivedPopup);
#ifdef SKIP_ASM
/**
 * Puts the received-challenge screen back in the undecided state: clears mbAccepted.
 *
 * With a screen: clears "TextAccept"'s static flag, hides "staticTextSetchallenge" and sets "TextDecline" to
 * "kT_BTNDecline". Nothing in retail calls it (no call or pointer to it).
 */
void cFEStateChallengeReceivedPopup::clearAccepted()
{
    mbAccepted = 0;
    if (mpScreen != 0) {
        cUIText* widget = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32("TextAccept"));
        if (widget != 0) {
            widget->setStatic(0);
        }
        widget = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32("staticTextSetchallenge"));
        if (widget != 0) {
            widget->setVisible(0);
        }
        widget = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32("TextDecline"));
        if (widget != 0) {
            widget->setUnicodeStringByID(GetHashValue32("kT_BTNDecline"));
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatenetchallenge", declineChallenge__30cFEStateChallengeReceivedPopup);
#ifdef SKIP_ASM
extern "C" void* lobbyman_getGameConnMan();

static inline void* GetSession_001B0E10()
{
    if (BuddyMan_mBuddyMan == 0) {
        BuddyMan::createInstance();
    }
    if (BuddyMan_isLoggedIn(BuddyMan_mBuddyMan) == 0) {
        BuddyMan_mBuddyMan->reconnect();
    }
    if (BuddyMan_mBuddyMan == 0) {
        LobbyMan_mLobbyMan->disconnect();
    }
    return BuddyMan_mBuddyMan;
}


/**
 * Declines (or withdraws from) the received challenge and tells the parent state the popup is done (event 20).
 *
 * Calls cFEStateChallengeReceivedPopup::setAccepted first, which sets mbAccepted, so the test that follows is always true (likely bug; the else
 * branch is dead): it cancels the accepted game (LobbyMan::leaveGame(LobbyMan, 0)), removes LobbyMan's mOpponent's challenge
 * from BuddyMan (BuddyMan::declineChallenge) and calls cGameConnMan::shutdown(lobbyman_getGameConnMan(), 2). Then calls mpParentState's onPopupEvent
 * (vtable entry 17) with this state and 20.
 */
void cFEStateChallengeReceivedPopup::declineChallenge()
{
    setAccepted();
    if (mbAccepted != 0) {
        LobbyMan_mLobbyMan->leaveGame(0);
        ((BuddyMan*)GetSession_001B0E10())->declineChallenge(LobbyMan_mLobbyMan->mOpponent.Str);
        ((cGameConnMan*)lobbyman_getGameConnMan())->shutdown(2);
    } else {
        ((BuddyMan*)GetSession_001B0E10())->declineChallenge(LobbyMan_mLobbyMan->mOpponent.Str);
    }
    cUIState* obj = mpParentState;
    obj->onPopupEvent((cUIState*)this, 20);
}
#endif
