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
#include "util/string16.h"
#include "fe/festatemainmenu.h"
#include "fe/festateruleselect.h"

#ifdef SKIP_ASM
extern "C" void showQualityMeter(void* screen, int slot, int ping);
extern "C" void MEM_fill(void* dst, int c, int n);
#endif

// The rows of the two popups (their mMiscData).
enum {
    kItemSelectEvent = 7,
    kItemSubmit = 9,
    kItemCancel = 10,
    kItemAccept = 11,
    kItemDecline = 12
};

//100%
INCLUDE_ASM("fe/festatenetchallenge", __22cFEStateChallengePopupP9cUIEngineP8cUIState);
#ifdef SKIP_ASM
cFEStateChallengePopup::cFEStateChallengePopup(cUIEngine* engine, cUIState* owner) : cFEStateNet(engine, owner)
{
    mpEventOptions = &defaultEventOptions;
    mHashName = kFESTATE_CHALLENGE;
    mbChallengeSent = 0;
    mpLBRankedGame = 0;
    raceSetup[0] = 0;
    cBENewRaceInterface* race = (cBENewRaceInterface*)cBE::getBE()->getInterface(kInt_Newrace);
    cBENewRaceInterface::bIsBamLocation = 1;
    cBENewRaceInterface_newRace.iLocationIdx = 0;
    race->setGameMode(kGAMEMODE_RACE);
    race->setGameEvent(kGAMEEVENT_RACE);
    race->submit();
    mbFirstCreate = 1;
}
#endif

//100%
INCLUDE_ASM("fe/festatenetchallenge", onCreateScreen__22cFEStateChallengePopup);
#ifdef SKIP_ASM
void cFEStateChallengePopup::onCreateScreen()
{
    publishPresence();
    cUIEngine* engine = mpEngine;
    cUIScreen* screen = engine->addScreenByHashName(this, GetHashValue32("240challenge_popup"), 0);
    mpScreen = screen;
    if (screen != 0) {
        screen->playFrame(0, 0);
        cBENewRaceInterface* race = (cBENewRaceInterface*)cBE::getBE()->getInterface(kInt_Newrace);
        race->setNumberAI(raceSetup[1]);
        race->submit();
        fillRaceTexts(race, mpScreen);
        clearChallengeSent();
        LobbyMan_mLobbyMan->findPlayer(LobbyMan_mLobbyMan->mOpponent.Str);
        clearOpponentStats(mpScreen);
        if (mbFirstCreate == 0) {
            ((cUIMenu*)mpScreen->getObjectByHashName(GetHashValue32("MenuChallenge")))->setSelectedByIndex(6);
        } else {
            mbFirstCreate = 0;
        }
    }
    if (LobbyMan_mLobbyMan->mState == 0) {
        showDisconnectPopup();
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatenetchallenge", onGainTransition__22cFEStateChallengePopupb);
#ifdef SKIP_ASM
bool cFEStateChallengePopup::onGainTransition(bool)
{
    publishPresence();
    return true;
}
#endif

//100%
INCLUDE_ASM("fe/festatenetchallenge", onGainFocus__22cFEStateChallengePopupP8cUIState);
#ifdef SKIP_ASM
// Found by peak3project (github.com/peak3project/ssx3).

void cFEStateChallengePopup::onGainFocus(cUIState* pPrevState)
{
    cFEStateNet::onGainFocus(pPrevState);
    SSXApp->BE->getInterface(kInt_Network);
    mpLBRankedGame->setCurrentEntryByIndex(cBENetworkInterface_networkOpt.bIsRankedGame ^ 1);
    cBE::getBE()->getInterface(kInt_Newrace);
    switch (cBENewRaceInterface_newRace.cGameEvent) {
    case kGAMEEVENT_BIGAIR:
        mpEventOptions = &bigAirEventOptions;
        break;
    case kGAMEEVENT_SLOPESTYLE:
        mpEventOptions = &slopestyleEventOptions;
        break;
    case kGAMEEVENT_SUPERPIPE:
        mpEventOptions = &superpipeEventOptions;
        break;
    case kGAMEEVENT_RIVALPOINTS:
        mpEventOptions = &rivalPointsEventOptions;
        break;
    case kGAMEEVENT_RIVALTIME:
        mpEventOptions = &rivalTimeEventOptions;
        break;
    case kGAMEEVENT_RACE:
    default:
        mpEventOptions = &defaultEventOptions;
        break;
    }
    setOptionListBoxes(cBENetworkInterface_networkOpt.bIsRankedGame);
    setOptionsLocked(mbChallengeSent);
}
#endif

//100%
INCLUDE_ASM("fe/festatenetchallenge", onUpdate__22cFEStateChallengePopup);
#ifdef SKIP_ASM
void cFEStateChallengePopup::onUpdate()
{
    cFEStateNet::onUpdate();
}
#endif

//100%
INCLUDE_ASM("fe/festatenetchallenge", onWidgetMenu__22cFEStateChallengePopupP7cUIMenuUiUi);
#ifdef SKIP_ASM
int cFEStateChallengePopup::onWidgetMenu(cUIMenu* pMenu, unsigned int key, unsigned int)
{
    int reply = cUIMenu::kREPLY_DEFAULT;
    if (key <= cUIMenu::kONMISC) {
        if (key < cUIMenu::kONOPTION) {
            reply = cUIMenu::kREPLY_DEFAULT;    // (a plain test for the two keys compiles differently)
        } else {
            return cUIMenu::kREPLY_PLAYEVENT;
        }
    }
    return reply;
}
#endif

//100%
INCLUDE_ASM("fe/festatenetchallenge", onWidgetCreate__22cFEStateChallengePopupP8cUIThing);
#ifdef SKIP_ASM
static inline int isNamed(int id, char* name)
{
    return id == GetHashValue32(name);
}

void cFEStateChallengePopup::onWidgetCreate(cUIThing* pWidget)
{
    cUIText* item = (cUIText*)pWidget;
    cUIListBox* box = (cUIListBox*)pWidget;
    if (isNamed(item->mHashName, "TextTitle")) {
        item->setVisible(1);
    } else if (isNamed(item->mHashName, "TextPlayerName")) {
        item->setAsciiString(LobbyMan_mLobbyMan->mOpponent.Str);
        item->setVisible(1);
    } else if (isNamed(item->mHashName, "TextSelectPeakEvent")) {
        item->setVisible(1);
    } else if (isNamed(item->mHashName, "Textselectevent")) {
        item->mMiscData = kItemSelectEvent;
        item->setUseStaticColour(1);
    } else if (isNamed(item->mHashName, "PeakLabel")) {
        item->setUnicodeStringByID(GetHashValue32("kT_OVRCMNPeakColon"));
        item->setVisible(1);
    } else if (isNamed(item->mHashName, "CourseLabel")) {
        item->setUnicodeStringByID(GetHashValue32("kT_OVRCMNCourseColon"));
        item->setVisible(1);
    } else if (isNamed(item->mHashName, "EventLabel")) {
        item->setUnicodeStringByID(GetHashValue32("kT_OVRCMNEventColon"));
        item->setVisible(1);
    } else if (isNamed(item->mHashName, "TextRankedGame")) {
        item->setVisible(1);
    } else if (isNamed(item->mHashName, "TextSubmit")) {
        item->setUnicodeStringByID(GetHashValue32("kT_CMNSubmit"));
        item->mMiscData = kItemSubmit;
        item->setUseStaticColour(1);
        item->setVisible(1);
        item->setUseStaticColour(1);
    } else if (isNamed(item->mHashName, "TextCancel")) {
        item->setUnicodeStringByID(GetHashValue32("kT_BTNCancel"));
        item->mMiscData = kItemCancel;
        item->setVisible(1);
    } else if (isNamed(item->mHashName, "ListBoxRankedGame")) {
        box->addEntryByStringID(GetHashValue32("kT_CMNYes"), (void*)1);
        box->addEntryByStringID(GetHashValue32("kT_CMNNo"), (void*)0);
        item->setVisible(1);
        box->setUseStaticColour(true);
        mpLBRankedGame = box;
    } else if (isNamed(item->mHashName, "ListBoxCPURiders")) {
        box->addEntryByStringID(GetHashValue32("kT_CMNHUDNone"), (void*)0);
        box->addEntryByAsciiString("1", 1);
        box->addEntryByAsciiString("2", 2);
        box->addEntryByAsciiString("3", 3);
        box->addEntryByAsciiString("4", 4);
        item->setVisible(1);
        box->setUseStaticColour(true);
        mpLBCPURiders = box;
        box->setCurrentEntryByIndex((unsigned char)raceSetup[1]);
    } else if (isNamed(item->mHashName, "ListBoxPowerUps")) {
        box->addEntryByStringID(GetHashValue32("kT_CMNYes"), (void*)0);
        box->addEntryByStringID(GetHashValue32("kT_CMNNo"), (void*)1);
        item->setVisible(1);
        box->setUseStaticColour(true);
        mpLBPowerUps = box;
    } else if (isNamed(item->mHashName, "ListBoxMultipliers")) {
        box->addEntryByStringID(GetHashValue32("kT_CMNYes"), (void*)0);
        box->addEntryByStringID(GetHashValue32("kT_CMNNo"), (void*)1);
        item->setVisible(1);
        box->setUseStaticColour(true);
        mpLBMultipliers = box;
    } else if (isNamed(item->mHashName, "ListBoxPointicons")) {
        box->addEntryByStringID(GetHashValue32("kT_CMNYes"), (void*)0);
        box->addEntryByStringID(GetHashValue32("kT_CMNNo"), (void*)1);
        item->setVisible(1);
        box->setUseStaticColour(true);
        mpLBPointIcons = box;
    } else if (isNamed(item->mHashName, "MenuChallenge")) {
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
void cFEStateChallengePopup::applyRaceOptions()
{
    if (mpScreen != 0) {
        cBEInterface* iface = SSXApp->BE->getInterface(kInt_Network);
        cBENetworkInterface_networkOpt.bIsRankedGame = mpLBRankedGame->getCurrentEntryData() != 0;
        iface->submit();
        int multipliers = mpLBMultipliers->getCurrentEntryData();
        tBERuleOptionDB* rules = &cBERules_mRules;
        rules->MyRules.NoIconMultiplier = multipliers;
        rules->MyRules.NoIconPowerUp = mpLBPowerUps->getCurrentEntryData();
        rules->MyRules.NoIconPoints = mpLBPointIcons->getCurrentEntryData();
        cBENewRaceInterface* nr = (cBENewRaceInterface*)cBE::getBE()->getInterface(kInt_Newrace);
        nr->setNumberAI(mpLBCPURiders->getCurrentEntryData());
        nr->submit();
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatenetchallenge", onWidgetEvent__22cFEStateChallengePopupP8cUIThingUi);
#ifdef SKIP_ASM
extern "C" void* cFEStateEventSelect_construct(void* mem, cUIEngine* engine, int)
    __asm__("__19cFEStateEventSelectP9cUIEngine");

// Found by peak3project (github.com/peak3project/ssx3).

void cFEStateChallengePopup::onWidgetEvent(cUIThing* pWidget, unsigned int msg)
{
    if (pWidget == 0) {
        return;
    }
    switch (msg) {
    case cUIState::kONNEXT:
        switch (pWidget->mMiscData) {
        case kItemSelectEvent: {
            applyRaceOptions();
            cUITemplate_MAP::mPeak = 1;
            cUITemplate_MAP::mMapStyle = 0;
            cUITemplate_MAP::mMapFEStart = 0;
#if RETAIL_VTABLES
            // Retail passes a second argument, which the constructor doesn't take.
            cFEStateEventSelect* popup = (cFEStateEventSelect*)cFEStateEventSelect_construct(
                    cMemMan_alloc(sizeof(cFEStateEventSelect), "cFEStateEventSelect", 0x100, 0), mpEngine, 1);
#else
            cFEStateEventSelect* popup = new ("cFEStateEventSelect", 0x100, 0) cFEStateEventSelect(mpEngine);
#endif /* RETAIL_VTABLES */
            popup->mAttrState = (popup->mAttrState & ~0x3F00) | 0x100;
            mpEngine->mStateStack.pushSpecial(popup, false, false);
            break;
        }
        case kItemSubmit: {
            if (mbChallengeSent) {
                break;
            }
            applyRaceOptions();
            setChallengeSent();
            cBEInterface* network = SSXApp->BE->getInterface(kInt_Network);
            cBENetworkInterface_networkOpt.bIsRankedGame = mpLBRankedGame->getCurrentEntryData() != 0;
            network->submit();
            if (mpLBRankedGame->getCurrentEntryData()) {
                cBERules_mRules.MyRules.NoIconMultiplier = 1;
                cBERules_mRules.MyRules.NoIconPoints = 1;
                cBERules_mRules.MyRules.NoIconPowerUp = 1;
                cBENewRaceInterface* race = (cBENewRaceInterface*)cBE::getBE()->getInterface(kInt_Newrace);
                race->setNumberAI(0);
                race->submit();
            } else {
                cBERules_mRules.MyRules.NoIconMultiplier = mpLBMultipliers->getCurrentEntryData();
                cBERules_mRules.MyRules.NoIconPowerUp = mpLBPowerUps->getCurrentEntryData();
                cBERules_mRules.MyRules.NoIconPoints = mpLBPointIcons->getCurrentEntryData();
                cBENewRaceInterface* race = (cBENewRaceInterface*)cBE::getBE()->getInterface(kInt_Newrace);
                race->setNumberAI(mpLBCPURiders->getCurrentEntryData());
                race->submit();
            }
            LobbyMan_mLobbyMan->challengePlayer(LobbyMan_mLobbyMan->mOpponent.Str, mCurrentCtrl);
            break;
        }
        case kItemCancel:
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
        if (pWidget == mpLBRankedGame) {
            cBEInterface* network = SSXApp->BE->getInterface(kInt_Network);
            cBENetworkInterface_networkOpt.bIsRankedGame = mpLBRankedGame->getCurrentEntryData() != 0;
            network->submit();
            setOptionListBoxes(mpLBRankedGame->getCurrentEntryData() != 0);
            setOptionsLocked(mbChallengeSent);
        } else if (pWidget == mpLBMultipliers) {
            cBERules_mRules.MyRules.NoIconMultiplier = ((cUIListBox*)pWidget)->getCurrentEntryData();
        } else if (pWidget == mpLBPowerUps) {
            cBERules_mRules.MyRules.NoIconPowerUp = ((cUIListBox*)pWidget)->getCurrentEntryData();
        } else if (pWidget == mpLBPointIcons) {
            cBERules_mRules.MyRules.NoIconPoints = ((cUIListBox*)pWidget)->getCurrentEntryData();
        } else if (pWidget == mpLBCPURiders) {
            cBENewRaceInterface* race = (cBENewRaceInterface*)cBE::getBE()->getInterface(kInt_Newrace);
            race->setNumberAI(mpLBCPURiders->getCurrentEntryData());
            raceSetup[1] = mpLBCPURiders->getCurrentEntryData();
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
void cFEStateChallengePopup::publishPresence()
{
    BuddyMan::getBuddyMan()->setPresence(1, kPresence_Challenging, LobbyMan_mLobbyMan->mOpponent.Str, 0, 0);
}
#endif

//100%
INCLUDE_ASM("fe/festatenetchallenge", setOptionsLocked__22cFEStateChallengePopupi);
#ifdef SKIP_ASM
void cFEStateChallengePopup::setOptionsLocked(int locked)
{
    if (mpScreen == 0) {
        return;
    }
    SSXApp->BE->getInterface(kInt_Network);
    int ranked = cBENetworkInterface_networkOpt.bIsRankedGame;
    cUIThing* widget = mpScreen->getObjectByHashName(GetHashValue32("PairRankedGame"));
    if (widget != 0) {
        widget->setStatic(locked);
    }
    widget = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32("PairNumCPURiders"));
    if (widget != 0) {
        mpLBCPURiders->setStatic(locked);
        widget->setStatic(locked);
        if (locked == 0) {
            widget->setStatic(mpEventOptions->mCPURiders == 0 || ranked != 0);
            mpLBCPURiders->setStatic(mpEventOptions->mCPURiders == 0 || ranked != 0);
        }
    }
    widget = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32("PairPowerUps"));
    if (widget != 0) {
        widget->setStatic(locked);
        mpLBPowerUps->setStatic(locked);
        if (locked == 0) {
            mpLBPowerUps->setStatic(mpEventOptions->mPowerUps == 0 || ranked != 0);
            widget->setStatic(mpEventOptions->mPowerUps == 0 || ranked != 0);
        }
    }
    widget = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32("PairMultipliers"));
    if (widget != 0) {
        widget->setStatic(locked);
        mpLBMultipliers->setStatic(locked);
        if (locked == 0) {
            mpLBMultipliers->setStatic(mpEventOptions->mMultipliers == 0 || ranked != 0);
            widget->setStatic(mpEventOptions->mMultipliers == 0 || ranked != 0);
        }
    }
    widget = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32("PairPointIcons"));
    if (widget != 0) {
        widget->setStatic(locked);
        mpLBPointIcons->setStatic(locked);
        if (locked == 0) {
            mpLBPointIcons->setStatic(mpEventOptions->mPointIcons == 0 || ranked != 0);
            widget->setStatic(mpEventOptions->mPointIcons == 0 || ranked != 0);
        }
    }
    widget = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32("Textselectevent"));
    if (widget != 0) {
        widget->setStatic(locked);
    }
    mpLBRankedGame->setStatic(locked);
}
#endif

//100%
INCLUDE_ASM("fe/festatenetchallenge", setOptionListBoxes__22cFEStateChallengePopupi);
#ifdef SKIP_ASM
// Found by candidtheartist (github.com/candidtheartist/ssx3).

// The yes / no lists show the rule bits of cBERules_mRules (No is row 1); an option this event hasn't, or a ranked
// game, shows No.
void cFEStateChallengePopup::setOptionListBoxes(int ranked)
{
    cBENewRaceInterface* race = (cBENewRaceInterface*)cBE::getBE()->getInterface(kInt_Newrace);
    if (ranked) {
        mpLBPowerUps->setCurrentEntryByIndex(1);
        mpLBMultipliers->setCurrentEntryByIndex(1);
        mpLBPointIcons->setCurrentEntryByIndex(1);
        mpLBCPURiders->setCurrentEntryByIndex(0);
        return;
    }
    if (mpEventOptions->mPowerUps != 0) {
        mpLBPowerUps->setCurrentEntryByIndex((cBERules_mRules.MyRules.Flags >> 8) & 1);
    } else {
        mpLBPowerUps->setCurrentEntryByIndex(1);
    }
    if (mpEventOptions->mMultipliers != 0) {
        mpLBMultipliers->setCurrentEntryByIndex((cBERules_mRules.MyRules.Flags >> 6) & 1);
    } else {
        mpLBMultipliers->setCurrentEntryByIndex(1);
    }
    if (mpEventOptions->mPointIcons != 0) {
        int pointIconsBits = cBERules_mRules.MyRules.Flags >> 7;
        mpLBPointIcons->setCurrentEntryByIndex(pointIconsBits & 1);
    } else {
        mpLBPointIcons->setCurrentEntryByIndex(1);
    }
    if (cBENewRaceInterface_newRace.cGameEvent != kGAMEEVENT_RACE) {
        race->setNumberAI(0);
        race->submit();
        mpLBCPURiders->setCurrentEntryByIndex(0);
    } else {
        mpLBCPURiders->setCurrentEntryByIndex((unsigned char)raceSetup[1]);
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatenetchallenge", showListBoxArrows__22cFEStateChallengePopupP7cUITexti);
#ifdef SKIP_ASM
void cFEStateChallengePopup::showListBoxArrows(cUIText* item, int visible)
{
    if (item == 0) {
        return;
    }
    cUIThing* rightArrow = 0;
    cUIThing* leftArrow = 0;
    if (isNamed(item->mHashName, "ListBoxRankedGame")) {
        rightArrow = mpScreen->getObjectByHashName(GetHashValue32("InformRight1"));
        leftArrow = mpScreen->getObjectByHashName(GetHashValue32("InformLeft1"));
    } else if (isNamed(item->mHashName, "ListBoxCPURiders")) {
        rightArrow = mpScreen->getObjectByHashName(GetHashValue32("InformRight2"));
        leftArrow = mpScreen->getObjectByHashName(GetHashValue32("InformLeft2"));
    } else if (isNamed(item->mHashName, "ListBoxPowerUps")) {
        rightArrow = mpScreen->getObjectByHashName(GetHashValue32("InformRight3"));
        leftArrow = mpScreen->getObjectByHashName(GetHashValue32("InformLeft3"));
    } else if (isNamed(item->mHashName, "ListBoxMultipliers")) {
        rightArrow = mpScreen->getObjectByHashName(GetHashValue32("InformRight4"));
        leftArrow = mpScreen->getObjectByHashName(GetHashValue32("InformLeft4"));
    } else if (isNamed(item->mHashName, "ListBoxPointicons")) {
        rightArrow = mpScreen->getObjectByHashName(GetHashValue32("InformRight5"));
        leftArrow = mpScreen->getObjectByHashName(GetHashValue32("InformLeft5"));
    }
    if (rightArrow != 0) {
        rightArrow->setVisible(visible);
    }
    if (leftArrow != 0) {
        leftArrow->setVisible(visible);
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatenetchallenge", onErrorPopupEvent__22cFEStateChallengePopupP8cUIStatei);
#ifdef SKIP_ASM
void cFEStateChallengePopup::onErrorPopupEvent(cUIState* popup, int event)
{
    if (event == cUIState::kONSCREENPOPUPOPTION0 || event == cUIState::kONSCREENPOPUPPREV) {
        cUIStateStack_popToState(&mpEngine->mStateStack);
        return;
    }
    cFEStateNet::onPopupEvent(popup, event);
}
#endif

//100%
INCLUDE_ASM("fe/festatenetchallenge", onPopupEvent__22cFEStateChallengePopupP8cUIStateUi);
#ifdef SKIP_ASM
void cFEStateChallengePopup::onPopupEvent(cUIState*pPopup, unsigned int Event)
{
    if (pPopup->miMiscData == kNetPopup_ChallengeError) {
        onErrorPopupEvent(pPopup, Event);
    } else {
        cFEStateNet::onPopupEvent(pPopup, Event);
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatenetchallenge", onNetEvent__22cFEStateChallengePopupiPv);
#ifdef SKIP_ASM
// Found by peak3project (github.com/peak3project/ssx3).

int cFEStateChallengePopup::onNetEvent(int eventType, void* data)
{
    switch (eventType) {
    case kNetEvent_OpponentCharacter:
        pushState(new ("cFEStateOnlineCharacterSelect", 0x100, 0) cFEStateOnlineCharacterSelect(mpEngine));
        break;
    case kNetEvent_ChallengeDeclined:
    case kNetEvent_ChallengeAborted:
    case kNetEvent_ChallengeIgnored:
    case 241:
    case kNetEvent_ChallengeBadVersion:
    case kNetEvent_ChallengeCancelled:
    case kNetEvent_ChallengeTimeout:
    case kNetEvent_ConnectionLost:
        clearChallengeSent();
        showChallengeErrorPopup(eventType);
        break;
    case kNetEvent_ChallengeLocked:
        showWaitPlayerPopup();
        break;
    case kNetEvent_PlayerFound:
        showOpponentStats(mpScreen, (online_FindPlayerEvent*)data);
        break;
    case kNetEvent_Ping:
        showOpponentConnection(mpScreen, (online_PingEvent*)data);
        break;
    default:
        return cFEStateNet::onNetEvent(eventType, data);
    case kNetEvent_GameStarting:
        break;
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("fe/festatenetchallenge", setChallengeSent__22cFEStateChallengePopup);
#ifdef SKIP_ASM
void cFEStateChallengePopup::setChallengeSent()
{
    unsigned short message[512];
    mbChallengeSent = 1;
    cUIText* text = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32("staticTextSetchallenge"));
    if (text != 0) {
        char* name = LobbyMan_mLobbyMan->mOpponent.Str;
        cFELocale* locale = SSXApp->FELocale;
        sprintf1(message, locale->getStringByHash(GetHashValue32("kT_240WaitingChallenge")), name);
        text->setUnicodeString(message);
        cUIThing* submit = mpScreen->getObjectByHashName(GetHashValue32("TextSubmit"));
        submit->setStatic(1);
        ((cUIMenu*)mpScreen->getObjectByHashName(GetHashValue32("MenuChallenge")))->setSelectedByIndex(7);
        setOptionsLocked(1);
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatenetchallenge", clearChallengeSent__22cFEStateChallengePopup);
#ifdef SKIP_ASM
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
void cFEStateChallengePopup::fillRaceTexts(cBENewRaceInterface* race, cUIScreen* screen)
{
    if (screen == 0) {
        return;
    }
    cUIText* uiText = (cUIText*)screen->getObjectByHashName(GetHashValue32("TextPeak"));
    if (race == 0) {
        uiText->setAsciiString(" ");
    } else {
        switch (race->getLocationPeak()) {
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
    if (race == 0) {
        uiText->setAsciiString(" ");
    } else {
        if (cBENewRaceInterface_newRace.cGameEvent != kGAMEEVENT_RACE) {
            cBENewRaceInterface* newRace = (cBENewRaceInterface*)cBE::getBE()->getInterface(kInt_Newrace);
            newRace->setNumberAI(0);
            newRace->submit();
            mpLBCPURiders->setCurrentEntryByIndex(0);
            mpLBCPURiders->setStatic(1);
        }
        uiText->setAsciiString((const char*)race->getEventName());
    }
    uiText = (cUIText*)screen->getObjectByHashName(GetHashValue32("TextCourse"));
    if (race == 0) {
        uiText->setAsciiString(" ");
    } else {
        uiText->setAsciiString(race->getLocationName());
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatenetchallenge", clearOpponentStats);
#ifdef SKIP_ASM
static inline void clearText(cUIScreen* screen, char* name)
{
    cUIText* uiText = (cUIText*)screen->getObjectByHashName(GetHashValue32(name));
    if (uiText != 0) {
        uiText->setAsciiString(" ");
    }
}

extern "C" void clearOpponentStats(cUIScreen* screen)
{
    if (screen != 0) {
        clearText(screen, "TextPlayerName");
        clearText(screen, "TextPlayerRank");
        clearText(screen, "TextNumGames");
        clearText(screen, "TextPlayerWinsRatio");
        clearText(screen, "TextPlayerDisconnects");
        clearText(screen, "TextPlayerConQuality");
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatenetchallenge", showOpponentStats);
#ifdef SKIP_ASM
static inline unsigned short* getText(char* name)
{
    cFELocale* locale = SSXApp->FELocale;
    return locale->getStringByHash(GetHashValue32(name));
}

extern "C" void showOpponentStats(cUIScreen* screen, online_FindPlayerEvent* event)
{
    cBXString opponent(LobbyMan_mLobbyMan->mOpponent);
    unsigned short text[128];
    tLobbyStats* stats = &event->mStats;
    LobbyMan_mLobbyMan->mOpponentStats = event->mStats;
    LobbyMan_mLobbyMan->pingPlayer(opponent.Str, event->mAddr);
    cUIText* uiText = (cUIText*)screen->getObjectByHashName(GetHashValue32("TextPlayerName"));
    if (uiText != 0) {
        uiText->setAsciiString(opponent.Str);
    }
    uiText = (cUIText*)screen->getObjectByHashName(GetHashValue32("TextPlayerRank"));
    if (uiText != 0) {
        unsigned short* label = getText("kT_OVRCMNRanking");
        usprintf(text, "%s %d", label, event->mStats.mRank);
        uiText->setUnicodeString(text);
    }
    uiText = (cUIText*)screen->getObjectByHashName(GetHashValue32("TextNumGames"));
    if (uiText != 0) {
        unsigned short* label = getText("kT_CMNGamesPlayed");
        usprintf(text, "%s %d", label, event->mStats.mGamesPlayed);
        uiText->setUnicodeString(text);
    }
    uiText = (cUIText*)screen->getObjectByHashName(GetHashValue32("TextPlayerWinsRatio"));
    if (uiText != 0) {
        int gamesPlayed = event->mStats.mGamesPlayed;
        int wins = event->mStats.mWins;
        float pct = 0.0f;
        if (wins < gamesPlayed) {
            pct = (float)wins / (float)gamesPlayed * 100.0f;
        } else if (wins != 0) {
            pct = 100.0f;
        }
        unsigned short* label = getText("kT_CMNWinRatio");
        usprintf(text, "%s %d / %d     %02.2f%%", label, stats->mWins, stats->mGamesPlayed, fptodp(pct));
        uiText->setUnicodeString(text);
    }
    uiText = (cUIText*)screen->getObjectByHashName(GetHashValue32("TextPlayerDisconnects"));
    if (uiText != 0) {
        unsigned short* label = getText("kT_CMNDisconnects");
        usprintf(text, "%s %d", label, stats->mDisconnects);
        uiText->setUnicodeString(text);
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatenetchallenge", showOpponentConnection);
#ifdef SKIP_ASM
extern "C" void showOpponentConnection(cUIScreen* screen, online_PingEvent* event)
{
    cUIText* text = (cUIText*)screen->getObjectByHashName(GetHashValue32("TextPlayerConQuality"));
    if (text != 0) {
        text->setUnicodeStringByID(GetHashValue32("kT_CMNConnection"));
        showQualityMeter(screen, 0, event->mPing);
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatenetchallenge", __30cFEStateChallengeReceivedPopupP9cUIEngineP11cFEStateNetPCc);
#ifdef SKIP_ASM
cFEStateChallengeReceivedPopup::cFEStateChallengeReceivedPopup(cUIEngine* pEngine, cFEStateNet* pParentState,
    const char* name)
    : cFEStateNet(pEngine, pParentState), mszChallenger(name)
{
    mbAccepted = 0;
    mHashName = kFESTATE_CHALLENGERECEIVED;
    cFEStateChallengePopup::raceSetup[0] = 0;
}
#endif

//100%
INCLUDE_ASM("fe/festatenetchallenge", onCreateScreen__30cFEStateChallengeReceivedPopup);
#ifdef SKIP_ASM
// The race submit called through an inline function: called on `race` itself, g++ swaps the two registers it loads
// the slot into.
static inline void submitRace(cBEInterface* race)
{
    race->submit();
}

// Sets the race up as the challenger described it.
void cFEStateChallengeReceivedPopup::onCreateScreen()
{
    publishPresence();
    cUIEngine* engine = mpEngine;
    cUIScreen* screen = engine->addScreenByHashName(this, GetHashValue32("241challenge_received_popup"), 0);
    mpScreen = screen;
    if (screen == 0) {
        return;
    }
    screen->playFrame(0, 0);
    BuddyMan* buddyMan = BuddyMan::getBuddyMan();
    cBXString* name = &mszChallenger;
    cChallenger* challenge = buddyMan->getChallengeFrom(mszChallenger.Str);
    LobbyMan_mLobbyMan->mOpponent = *name;
    LobbyMan_mLobbyMan->mOpponentStats = challenge->mStats;
    if (challenge == 0) {
        return;
    }
    LobbyMan_mLobbyMan->mMatch.mChallengeMessage = challenge->mMessage.Str;
    MEM_fill(&cBERules_mRules, 0, sizeof(cBERules_mRules));
    cBERules_mRules.MyRules.NoIconMultiplier = challenge->mbNoMultipliers;
    cBERules_mRules.MyRules.NoIconPoints = challenge->mbNoPointIcons;
    cBERules_mRules.MyRules.NoIconPowerUp = challenge->mbNoPowerUps;
    cBENewRaceInterface* race = (cBENewRaceInterface*)cBE::getBE()->getInterface(kInt_Newrace);
    cBENewRaceInterface_newRace.iLocationIdx = challenge->miLocation;
    cBENewRaceInterface::bIsBamLocation = 1;
    race->setGameMode(challenge->miGameMode);
    race->setGameEvent(challenge->miGameEvent);
    race->setNumberAI(challenge->miNumberAI);
    submitRace(race);
    cBEInterface* network = SSXApp->BE->getInterface(kInt_Network);
    cBENetworkInterface_networkOpt.bIsRankedGame = challenge->mbRanked;
    network->submit();
    fillRaceTexts(race, mpScreen);
    LobbyMan_mLobbyMan->findPlayer(LobbyMan_mLobbyMan->mOpponent.Str);
    clearOpponentStats(mpScreen);
}
#endif

//100%
INCLUDE_ASM("fe/festatenetchallenge", publishPresence__30cFEStateChallengeReceivedPopup);
#ifdef SKIP_ASM
void cFEStateChallengeReceivedPopup::publishPresence()
{
    BuddyMan::getBuddyMan()->setPresence(1, kPresence_BeingChallenged, mszChallenger.Str, 0, 0);
}
#endif

//100%
INCLUDE_ASM("fe/festatenetchallenge", onUpdate__30cFEStateChallengeReceivedPopup);
#ifdef SKIP_ASM
void cFEStateChallengeReceivedPopup::onUpdate()
{
    cFEStateNet::onUpdate();
}
#endif

//100%
INCLUDE_ASM("fe/festatenetchallenge", onWidgetCreate__30cFEStateChallengeReceivedPopupP8cUIThing);
#ifdef SKIP_ASM
void cFEStateChallengeReceivedPopup::onWidgetCreate(cUIThing* pWidget)
{
    char number[16];
    cUIText* text = (cUIText*)pWidget;
    if (isNamed(pWidget->mHashName, "TextTitle")) {
        pWidget->setVisible(1);
    } else if (isNamed(pWidget->mHashName, "TextAccept")) {
        text->setUnicodeStringByID(GetHashValue32("kT_BTNAccept"));
        pWidget->mMiscData = kItemAccept;
        pWidget->setVisible(1);
    } else if (isNamed(pWidget->mHashName, "TextDecline")) {
        pWidget->mMiscData = kItemDecline;
        pWidget->setVisible(1);
    } else if (isNamed(pWidget->mHashName, "TextPlayerName")) {
        text->setAsciiString(LobbyMan_mLobbyMan->mOpponent.Str);
        pWidget->setVisible(1);
    } else if (isNamed(pWidget->mHashName, "TextSelectPeakEvent")) {
        pWidget->mMiscData = kItemSelectEvent;
        pWidget->setVisible(1);
    } else if (isNamed(pWidget->mHashName, "PeakLabel")) {
        text->setUnicodeStringByID(GetHashValue32("kT_OVRCMNPeakColon"));
        pWidget->setVisible(1);
    } else if (isNamed(pWidget->mHashName, "CourseLabel")) {
        text->setUnicodeStringByID(GetHashValue32("kT_OVRCMNCourseColon"));
        pWidget->setVisible(1);
    } else if (isNamed(pWidget->mHashName, "EventLabel")) {
        text->setUnicodeStringByID(GetHashValue32("kT_OVRCMNEventColon"));
        pWidget->setVisible(1);
    } else if (isNamed(pWidget->mHashName, "TextRankedGame")) {
        pWidget->setVisible(1);
    } else if (isNamed(pWidget->mHashName, "TextRankedGameResult")) {
        text->setAsciiString("True");
        pWidget->setVisible(1);
    } else if (isNamed(pWidget->mHashName, "TextCPURidersResult")) {
        cBE::getBE()->getInterface(kInt_Newrace);
        int numRiders = cBENewRaceInterface_newRace.iNumberAI;
        if (numRiders == 0) {
            text->setUnicodeStringByID(GetHashValue32("kT_CMNHUDNone"));
        } else {
            sprintf(number, "%d", numRiders);
            text->setAsciiString(number);
        }
    } else if (isNamed(pWidget->mHashName, "TextPowerUpsResult")) {
        if ((cBERules_mRules.MyRules.Flags >> 8) & 1) {
            text->setUnicodeStringByID(GetHashValue32("kT_CMNNo"));
        } else {
            text->setUnicodeStringByID(GetHashValue32("kT_CMNYes"));
        }
        text->setAsciiString("True");
    } else if (isNamed(pWidget->mHashName, "TextMultipliersResult")) {
        if ((cBERules_mRules.MyRules.Flags >> 6) & 1) {
            text->setUnicodeStringByID(GetHashValue32("kT_CMNNo"));
        } else {
            text->setUnicodeStringByID(GetHashValue32("kT_CMNYes"));
        }
    } else if (isNamed(pWidget->mHashName, "TextPointiconsResult")) {
        int pointIconsBit = cBERules_mRules.MyRules.Flags >> 7;
        if (pointIconsBit & 1) {
            text->setUnicodeStringByID(GetHashValue32("kT_CMNNo"));
        } else {
            text->setUnicodeStringByID(GetHashValue32("kT_CMNYes"));
        }
    } else if (isNamed(pWidget->mHashName, "TextEventResult")) {
        pWidget->setVisible(1);
    } else if (isNamed(pWidget->mHashName, "TextCourseResult")) {
        pWidget->setVisible(1);
    } else if (isNamed(pWidget->mHashName, "TextRankedGameResult")) {
        pWidget->setVisible(1);
    } else if (isNamed(pWidget->mHashName, "TextCPURidersResult")) {
        pWidget->setVisible(1);
    } else if (isNamed(pWidget->mHashName, "MenuChallenge")) {
        pWidget->mAttr.mWrap = true;
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatenetchallenge", onWidgetEvent__30cFEStateChallengeReceivedPopupP8cUIThingUi);
#ifdef SKIP_ASM
void cFEStateChallengeReceivedPopup::onWidgetEvent(cUIThing* pWidget, unsigned int msg)
{
    if (pWidget == 0) {
        return;
    }
    switch (msg) {
    case cUIState::kONNEXT:
        switch (pWidget->mMiscData) {
        case kItemAccept:
            if (mbAccepted == 0) {
                setAccepted();
                LobbyMan_mLobbyMan->lockChallenge(LobbyMan_mLobbyMan->mOpponent.Str, mCurrentCtrl);
            }
            break;
        case kItemDecline:
            declineChallenge();
            break;
        }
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
INCLUDE_ASM("fe/festatenetchallenge", onPopupEvent__30cFEStateChallengeReceivedPopupP8cUIStateUi);
#ifdef SKIP_ASM
void cFEStateChallengeReceivedPopup::onPopupEvent(cUIState* pPopup, unsigned int Event)
{
    if (pPopup->miMiscData == kNetPopup_ChallengeError) {
        onErrorPopupEvent(pPopup, Event);
    } else {
        cFEStateNet::onPopupEvent(pPopup, Event);
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatenetchallenge", onErrorPopupEvent__30cFEStateChallengeReceivedPopupP8cUIStatei);
#ifdef SKIP_ASM
void cFEStateChallengeReceivedPopup::onErrorPopupEvent(cUIState* popup, int event)
{
    if (event == cUIState::kONSCREENPOPUPOPTION0 || event == cUIState::kONSCREENPOPUPPREV) {
        cUIStateStack_popToState(&mpEngine->mStateStack);
        return;
    }
    cFEStateNet::onPopupEvent(popup, event);
}
#endif

//100%
INCLUDE_ASM("fe/festatenetchallenge", onGainTransition__30cFEStateChallengeReceivedPopupb);
#ifdef SKIP_ASM
bool cFEStateChallengeReceivedPopup::onGainTransition(bool bFirstTime)
{
    publishPresence();
    if (bFirstTime) {
        fillRaceTexts((cBENewRaceInterface*)cBE::getBE()->getInterface(kInt_Newrace), mpScreen);
    }
    return true;
}
#endif

//100%
INCLUDE_ASM("fe/festatenetchallenge", onWidgetMenu__30cFEStateChallengeReceivedPopupP7cUIMenuUiUi);
#ifdef SKIP_ASM
int cFEStateChallengeReceivedPopup::onWidgetMenu(cUIMenu* pMenu, unsigned int key, unsigned int)
{
    int reply = cUIMenu::kREPLY_DEFAULT;
    if (key <= cUIMenu::kONMISC) {
        if (key < cUIMenu::kONOPTION) {
            reply = cUIMenu::kREPLY_DEFAULT;    // (a plain test for the two keys compiles differently)
        } else {
            return cUIMenu::kREPLY_PLAYEVENT;
        }
    }
    return reply;
}
#endif

//100%
INCLUDE_ASM("fe/festatenetchallenge", onNetEvent__30cFEStateChallengeReceivedPopupiPv);
#ifdef SKIP_ASM
// Found by peak3project (github.com/peak3project/ssx3).

int cFEStateChallengeReceivedPopup::onNetEvent(int eventType, void* data)
{
    switch (eventType) {
    case kNetEvent_GameStarting:
        BuddyMan::getBuddyMan()->declineChallenge(mszChallenger.Str);
        break;
    case kNetEvent_ChallengeLocked:
        showWaitPlayerPopup();
        break;
    case kNetEvent_ChallengeDeclined:
    case kNetEvent_ChallengeAborted:
    case kNetEvent_ChallengeIgnored:
    case 241:
    case kNetEvent_ChallengeCancelled:
    case kNetEvent_ChallengeTimeout:
    case kNetEvent_ConnectionLost:
        setAccepted();
        showChallengeErrorPopup(eventType);
        break;
    case kNetEvent_OpponentCharacter:
        pushState(new ("cFEStateOnlineCharacterSelect", 0x100, 0) cFEStateOnlineCharacterSelect(mpEngine));
        break;
    case kNetEvent_PlayerFound:
        showOpponentStats(mpScreen, (online_FindPlayerEvent*)data);
        break;
    case kNetEvent_Ping:
        showOpponentConnection(mpScreen, (online_PingEvent*)data);
        break;
    default:
        return cFEStateNet::onNetEvent(eventType, data);
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("fe/festatenetchallenge", fillRaceTexts__30cFEStateChallengeReceivedPopupP19cBENewRaceInterfaceP9cUIScreen);
#ifdef SKIP_ASM
void cFEStateChallengeReceivedPopup::fillRaceTexts(cBENewRaceInterface* race, cUIScreen* screen)
{
    char number[16];
    if (screen == 0) {
        return;
    }
    cUIText* uiText = (cUIText*)screen->getObjectByHashName(GetHashValue32("TextEventResult"));
    if (uiText != 0) {
        if (race == 0) {
            uiText->setAsciiString(" ");
        } else {
            uiText->setAsciiString((const char*)race->getEventName());
        }
    }
    uiText = (cUIText*)screen->getObjectByHashName(GetHashValue32("TextCourseResult"));
    if (uiText != 0) {
        if (race == 0) {
            uiText->setAsciiString(" ");
        } else {
            uiText->setAsciiString(race->getLocationName());
        }
    }
    uiText = (cUIText*)screen->getObjectByHashName(GetHashValue32("TextRankedGameResult"));
    if (uiText != 0) {
        if (race == 0) {
            uiText->setAsciiString(" ");
        } else {
            SSXApp->BE->getInterface(kInt_Network);
            if (cBENetworkInterface_networkOpt.bIsRankedGame != 0) {
                uiText->setUnicodeStringByID(GetHashValue32("kT_CMNYes"));
            } else {
                uiText->setUnicodeStringByID(GetHashValue32("kT_CMNNo"));
            }
        }
    }
    uiText = (cUIText*)screen->getObjectByHashName(GetHashValue32("TextPowerupsResult"));
    if (uiText != 0) {
        if (race == 0) {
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
        if (race == 0) {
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
        if (race == 0) {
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
        if (race == 0) {
            uiText->setAsciiString(" ");
        } else {
            cBE::getBE()->getInterface(kInt_Newrace);
            int numRiders = cBENewRaceInterface_newRace.iNumberAI;
            if (numRiders <= 0) {
                uiText->setUnicodeStringByID(GetHashValue32("kT_CMNHUDNone"));
            } else {
                sprintf(number, "%d", numRiders);
                uiText->setAsciiString(number);
            }
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatenetchallenge", setAccepted__30cFEStateChallengeReceivedPopup);
#ifdef SKIP_ASM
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
void cFEStateChallengeReceivedPopup::declineChallenge()
{
    setAccepted();
    if (mbAccepted != 0) {
        LobbyMan_mLobbyMan->leaveGame(0);
        BuddyMan::getBuddyMan()->declineChallenge(LobbyMan_mLobbyMan->mOpponent.Str);
        lobbyman_getGameConnMan()->shutdown(2);
    } else {
        BuddyMan::getBuddyMan()->declineChallenge(LobbyMan_mLobbyMan->mOpponent.Str);
    }
    mpParentState->onPopupEvent(this, kONSCREENPOPUPPREV);
}
#endif
