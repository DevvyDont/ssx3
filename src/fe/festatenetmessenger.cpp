#include "vtable.h"
#include "common.h"
#include "ui/uiinput.h"
#include "util/locale.h"
#include "bx/bxstring.h"
#include "fe/festateload.h"
#include "fe/festateoptions.h"
#include "render/font.h"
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
#include "bx/appman.h"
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
#include "fe/popupinfo.h"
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
#include "be/beintmission.h"
#include "be/beintstat.h"
#include "online/connman.h"
#include "bx/bxutil.h"
#include "bx/memnew.h"
#include "bx/memory.h"
#include "dirtysock/sortlist.h"
#include "dirtysock/tags.h"
#include "fe/festatecharselect.h"
#include "fe/festaterewards.h"
#include "fe/messagecenter.h"
#include "fe/ovstate.h"
#include "libc.h"
#include "util/bxps2memcard.h"
#include "util/string16.h"
#include "fe/festatemainmenu.h"
#include "fe/festateruleselect.h"

//100%
INCLUDE_ASM("fe/festatenetmessenger", __20cFEStateNetMessengerP9cUIEngineP11cFEStateNet);
#ifdef SKIP_ASM
cFEStateNetMessenger::cFEStateNetMessenger(cUIEngine* pEngine, cFEStateNet* pParentState)
    : cFEStateNet(pEngine, pParentState), mLastRefreshFrame(0)
{
    int unused[4];                      // gives retail's stack frame
    miSelectedIndex = -1;
    mHashName = kFESTATE_NETMESSENGER;
    miScrollOffset = 0;
}
#endif

//100%
INCLUDE_ASM("fe/festatenetmessenger", publishPresence__20cFEStateNetMessenger);
#ifdef SKIP_ASM
void cFEStateNetMessenger::publishPresence()
{
    BuddyMan::getBuddyMan()->setPresence(1, kPresence_Messenger, 0, 0, 0);
}
#endif

//100%
INCLUDE_ASM("fe/festatenetmessenger", _$_20cFEStateNetMessenger);
#ifdef SKIP_ASM
cFEStateNetMessenger::~cFEStateNetMessenger()
{
    ((cFEStateNet*)mpParentState)->publishPresence();
    clearNames();
}
#endif

//100%
INCLUDE_ASM("fe/festatenetmessenger", onCreateScreen__20cFEStateNetMessenger);
#ifdef SKIP_ASM
void cFEStateNetMessenger::onCreateScreen()
{
    cUIEngine* engine = mpEngine;
    cUIScreen* screen = engine->addScreenByHashName(this, GetHashValue32("279EAMessenger"), 0);
    mpScreen = screen;
    if (screen != 0) {
        screen->playFrame(0, 0);
        rebuildNameList();
        redrawList();
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatenetmessenger", onUpdate__20cFEStateNetMessenger);
#ifdef SKIP_ASM
void cFEStateNetMessenger::onUpdate()
{
    int now = cAppMan_TheAppMan->TimerTick;
    int elapsed = now - mLastRefreshFrame;
    if (elapsed >= 1 && elapsed <= 59) {
        cFEStateNet::onUpdate();
    } else {
        mLastRefreshFrame = now;
        redrawList();
        cFEStateNet::onUpdate();
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatenetmessenger", fillHelpPopup__20cFEStateNetMessengerP20cFEStateNetHelpPopup);
#ifdef SKIP_ASM
void cFEStateNetMessenger::fillHelpPopup(cFEStateNetHelpPopup* popup)
{
    popup->setNumHelpOptions(5);
    popup->muiScreenName = GetHashValue32("kT_BTNEAMessenger");
    popup->setDescription(0, GetHashValue32("kT_HELP279BuddiesOnline"));
    popup->setDescription(1, GetHashValue32("kT_HELP279ReadMessages"));
    popup->setDescription(2, GetHashValue32("kT_HELP279StoreBuddies"));
    popup->setOption(0, GetHashValue32("kT_HELPCmnChangeHighlight"), kHelpObject_UpDown);
    popup->setOption(1, GetHashValue32("kT_HELP279SelectBuddy"), kHelpObject_Cross);
    popup->setOption(2, GetHashValue32("kT_HELP279FindUser"), kHelpObject_Circle);
    popup->setOption(3, GetHashValue32("kT_HELPCmnPrevious"), kHelpObject_Triangle);
    popup->setOption(4, GetHashValue32("kT_POPUPCMNNextChallenge"), kHelpObject_L1);
}
#endif

//100%
INCLUDE_ASM("fe/festatenetmessenger", onInputBegin__20cFEStateNetMessengerP8cUIInput);
#ifdef SKIP_ASM
// L1 goes to the next player with a challenge or a message.
bool cFEStateNetMessenger::onInputBegin(cUIInput* input)
{
    int handled;
    if (input->isLShift1() == 0) {
        handled = 0;
    } else {
        selectMenuItem(miSelectedIndex);
        handled = 1;
    }
    return handled;
}
#endif

//100%
INCLUDE_ASM("fe/festatenetmessenger", onWidgetCreate__20cFEStateNetMessengerP8cUIThing);
#ifdef SKIP_ASM
static inline int isNamed(int id, char* name)
{
    return id == GetHashValue32(name);
}

void cFEStateNetMessenger::onWidgetCreate(cUIThing* pWidget)
{
    cUIText* text = (cUIText*)pWidget;
    if (isNamed(text->mHashName, "TextTitle")) {
        text->setUnicodeStringByID(GetHashValue32("kT_BTNEAMessenger"));
        text->setVisible(1);
    } else if (isNamed(text->mHashName, "TextFindUser")) {
        text->setUnicodeStringByID(GetHashValue32("kT_231FindPlayer"));
        text->setVisible(1);
    } else if (isNamed(text->mHashName, "TextBuddyLocation")) {
        text->setVisible(1);
        text->mAttr.mWrap = true;
    } else if (isNamed(text->mHashName, "TextEqGoToNext")) {
        text->setVisible(0);
        text->setUnicodeStringByID(GetHashValue32("kT_279GoToNext"));
    } else if (isNamed(text->mHashName, "playerMenu")) {
        text->mAttr.mOrientation = cUIThing::kORIENTATION_VERTICAL;
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatenetmessenger", onWidgetMenu__20cFEStateNetMessengerP7cUIMenuUiUi);
#ifdef SKIP_ASM
int cFEStateNetMessenger::onWidgetMenu(cUIMenu* pMenu, unsigned int event, unsigned int value)
{
    if (event == cUIMenu::kSCROLLUPDATE) {
        miScrollOffset = value;
        redrawList();
        return 0;
    }
    return 257;
}
#endif

//100%
INCLUDE_ASM("fe/festatenetmessenger", onWidgetEvent__20cFEStateNetMessengerP8cUIThingUi);
#ifdef SKIP_ASM
// Found by peak3project (github.com/peak3project/ssx3).

void cFEStateNetMessenger::onWidgetEvent(cUIThing* pWidget, unsigned int msg)
{
    char name[32];
    switch (msg) {
    case cUIState::kONPREV: {
        cUIState* parentState = mpParentState;
        parentState->onPopupEvent(this, cUIState::kONSCREENPOPUPPREV);
        break;
    }
    case cUIState::kONMISC:
        openKeyboardWithLabelID(0, GetHashValue32("kT_231FindPlayer"), "", 0,
                kKeyboardFindUser, 0x10);
        mpKeyboard->mbReferEventsToParent = 1;
        mpKeyboard->mbDisableForFirst = 1;
        mpKeyboard->setIncludeKey(75, 1, eKeyStateType_Both);
        mpKeyboard->setIncludeKey(53, 0, eKeyStateType_Both);
        break;
    case cUIState::kONNEXT: {
        int rosterIndex = pWidget->mMiscData;
        if (rosterIndex < 0) {
            break;
        }
        tBuddyRosterEntry* entry = BuddyMan::getBuddyMan()->getRosterEntry(rosterIndex);
        if (entry == 0) {
            break;
        }
        setTargetUser(entry->mName);
        openUserPopup(getTargetUser(), 0);
        break;
    }
    case cUIState::kONKEYBOARDEND:
        handleKeyboardText();
        break;
    case cUIState::kONGAINFOCUS:
        for (int i = 0; i < 15; i++) {
            sprintf(name, "persona%02d", i);
            int id = pWidget->mHashName;
            if (id == GetHashValue32(name)) {
                showBuddyDetails(i + miScrollOffset);
                showRowSelectIcon(i);
                placeScrollThumb(i + miScrollOffset, mNames.size());
                colourRow(i, 1);
                break;
            }
        }
        cFEStateNet::onWidgetEvent(pWidget, msg);
        break;
    case cUIState::kONLOSEFOCUS: {
        for (int i = 0; i < 15; i++) {
            sprintf(name, "persona%02d", i);
            int id = pWidget->mHashName;
            if (id == GetHashValue32(name)) {
                sprintf(name, "ps2X%02d", i);
                cUIThing* xIcon = mpScreen->getObjectByHashName(GetHashValue32(name));
                if (xIcon != 0) {
                    xIcon->setVisible(0);
                }
                pWidget->setColour(tARGB(1.0f, 0.0f, 0.0f, 0.0f));
                colourRow(i, 0);
                break;
            }
        }
        cFEStateNet::onWidgetEvent(pWidget, msg);
        break;
    }
    default:
        cFEStateNet::onWidgetEvent(pWidget, msg);
        break;
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatenetmessenger", getBuddyStatus__20cFEStateNetMessengeri);
#ifdef SKIP_ASM
int cFEStateNetMessenger::getBuddyStatus(int rosterIndex)
{
    if (BuddyMan::getBuddyMan()->isTempEntry(rosterIndex) != 0) {
        return kBuddyFlagged;
    }
    if (BuddyMan::getBuddyMan()->isOnline(rosterIndex) != 0) {
        return kBuddyOnline;
    }
    return kBuddyOffline;
}
#endif

//100%
INCLUDE_ASM("fe/festatenetmessenger", getNameIndexForRow__20cFEStateNetMessengeri);
#ifdef SKIP_ASM
int cFEStateNetMessenger::getNameIndexForRow(int row)
{
    return miScrollOffset + row;
}
#endif

//100%
INCLUDE_ASM("fe/festatenetmessenger", handleKeyboardText__20cFEStateNetMessenger);
#ifdef SKIP_ASM
void cFEStateNetMessenger::handleKeyboardText()
{
    cKeyboardPopup* keyboard = mpKeyboard;
    switch (keyboard->miMiscData) {
    case kKeyboardFindUser:
        startFindUser(keyboard->mszEditString);
        break;
    case kKeyboardMessage:
        BuddyMan::getBuddyMan()->sendMessage(getTargetUser(), mpKeyboard->mszEditString);
        break;
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatenetmessenger", startFindUser__20cFEStateNetMessengerPCc);
#ifdef SKIP_ASM
void cFEStateNetMessenger::startFindUser(const char* name)
{
    if ((int)strlen(name) < 3) {
        cScreenPopup* popup = createPopup();
        cPopupInfo* info = &popup->info;
        popup->info.meType = ePopupType_1Option;
        popup->info.mtMessage.setID(GetHashValue32("kT_POPUP220PersonaNameLength"));
        info->setPopupOptionNames2(0, GetHashValue32("kT_BTNOK"));
        popup->info.miLayerOffset = 3;
        popup->info.miMiscData = kNetPopup_NameLength;
        showPopup(popup);
    } else {
        cScreenPopup* popup = createPopup();
        popup->info.meType = ePopupType_NoButton;
        popup->info.mtMessage.setID(GetHashValue32("kT_POPUP231SubmittingFind"));
        popup->info.miMiscData = kNetPopup_SubmittingFind;
        popup->info.miLayerOffset = 3;
        popup->info.mbReceivePrev = 0;
        showPopup(popup);
        mszSearchName = name;
        LobbyMan_mLobbyMan->findPlayer(name);
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatenetmessenger", onFoundUserPopupEvent__20cFEStateNetMessengerPvi);
#ifdef SKIP_ASM
void cFEStateNetMessenger::onFoundUserPopupEvent(void* popup, int event)
{
    if (event == cUIState::kONSCREENPOPUPOPTION0) {
        if (strcasecmp((LobbyMan_mLobbyMan->mPersona.Str), mszFoundName.Str) != 0) {
            setTargetUser(mszFoundName.Str);
            openUserPopup(getTargetUser(), 0);
        }
    } else {
        cFEStateNet::onPopupEvent((cUIState*)popup, event);
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatenetmessenger", onUserActionsPopupEvent__20cFEStateNetMessengerPvUi);
#ifdef SKIP_ASM
void cFEStateNetMessenger::onUserActionsPopupEvent(void* popup, unsigned int event)
{
    eBuddyRosterError buddyError;
    eBuddyRosterError blockError;
    switch (event) {
    case cUIState::kONSCREENPOPUPOPTION0:
        challengePlayer(getTargetUser(), popup, cUIState::kONSCREENPOPUPOPTION0, 1);
        break;
    case cUIState::kONSCREENPOPUPOPTION1:
        cFEStateNet::onPopupEvent((cUIState*)popup, cUIState::kONSCREENPOPUPOPTION1);
        openPlayerMessages(getTargetUser(), popup, cUIState::kONSCREENPOPUPOPTION1);
        break;
    case cUIState::kONSCREENPOPUPOPTION2:
        toggleBuddy(getTargetUser(), &buddyError);
        if (buddyError == kBuddyRosterFull) {
            showMaxBuddiesPopup();
        } else {
            cFEStateNet::onPopupEvent((cUIState*)popup, cUIState::kONSCREENPOPUPOPTION2);
        }
        rebuildNameList();
        redrawList();
        break;
    case cUIState::kONSCREENPOPUPOPTION3:
        toggleBlockPlayer(getTargetUser(), &blockError);
        if (blockError == kBuddyRosterFull) {
            showMaxBuddiesPopup();
        } else {
            cFEStateNet::onPopupEvent((cUIState*)popup, cUIState::kONSCREENPOPUPOPTION3);
        }
        rebuildNameList();
        break;
    default:
        cFEStateNet::onPopupEvent((cUIState*)popup, event);
        break;
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatenetmessenger", onOfflineUserActionsPopupEvent__20cFEStateNetMessengerPvUi);
#ifdef SKIP_ASM
void cFEStateNetMessenger::onOfflineUserActionsPopupEvent(void* popup, unsigned int event)
{
    eBuddyRosterError buddyError;
    eBuddyRosterError blockError;
    switch (event) {
    case cUIState::kONSCREENPOPUPOPTION0:
        cFEStateNet::onPopupEvent((cUIState*)popup, cUIState::kONSCREENPOPUPOPTION0);
        openPlayerMessages(getTargetUser(), popup, cUIState::kONSCREENPOPUPOPTION0);
        break;
    case cUIState::kONSCREENPOPUPOPTION1:
        toggleBuddy(getTargetUser(), &buddyError);
        if (buddyError == kBuddyRosterFull) {
            showMaxBuddiesPopup();
        } else {
            cFEStateNet::onPopupEvent((cUIState*)popup, cUIState::kONSCREENPOPUPOPTION1);
        }
        rebuildNameList();
        redrawList();
        break;
    case cUIState::kONSCREENPOPUPOPTION2:
        toggleBlockPlayer(getTargetUser(), &blockError);
        if (blockError == kBuddyRosterFull) {
            showMaxBuddiesPopup();
        } else {
            cFEStateNet::onPopupEvent((cUIState*)popup, cUIState::kONSCREENPOPUPOPTION2);
        }
        rebuildNameList();
        redrawList();
        break;
    default:
        cFEStateNet::onPopupEvent((cUIState*)popup, event);
        break;
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatenetmessenger", onPopupEvent__20cFEStateNetMessengerP8cUIStateUi);
#ifdef SKIP_ASM
void cFEStateNetMessenger::onPopupEvent(cUIState* pPopup, unsigned int popupEvent)
{
    switch ((unsigned int)pPopup->miMiscData) {
    case kNetPopup_UserFound:
        onFoundUserPopupEvent(pPopup, popupEvent);
        break;
    case kNetPopup_UserChallenge:
        onUserActionsPopupEvent(pPopup, popupEvent);
        break;
    case kNetPopup_User:
        onOfflineUserActionsPopupEvent(pPopup, popupEvent);
        break;
    default:
        cFEStateNet::onPopupEvent(pPopup, popupEvent);
        break;
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatenetmessenger", showUserFoundPopup__20cFEStateNetMessengerPQ26online15FindPlayerEvent);
#ifdef SKIP_ASM
void cFEStateNetMessenger::showUserFoundPopup(online_FindPlayerEvent* event)
{
    mszFoundName = event->mName;
    mbFoundOnline = event->mOnline;
    cScreenPopup* popup = createPopup();
    cPopupInfo* info = &popup->info;
    popup->info.meType = ePopupType_1Option;
    popup->info.mtTitle.setID(GetHashValue32("kT_POPUP279UserFound"));
    info->setPopupOptionNames(0, mszFoundName.Str);
    popup->info.miLayerOffset = 3;
    popup->info.miMiscData = kNetPopup_UserFound;
    showPopup(popup);
}
#endif

//100%
INCLUDE_ASM("fe/festatenetmessenger", showLookingForSelfPopup__20cFEStateNetMessenger);
#ifdef SKIP_ASM
void cFEStateNetMessenger::showLookingForSelfPopup()
{
    cScreenPopup* popup = createPopup();
    popup->info.meType = ePopupType_1Option;
    popup->info.mtTitle.setID(GetHashValue32("kT_279LookingForSelf"));
    popup->info.setPopupOptionNames2(0, GetHashValue32("kT_BTNOK"));
    popup->info.miLayerOffset = 3;
    popup->info.miMiscData = kNetPopup_LookingForSelf;
    showPopup(popup);
}
#endif

//100%
INCLUDE_ASM("fe/festatenetmessenger", showFindUserError__20cFEStateNetMessengerPQ26online10ErrorEvent);
#ifdef SKIP_ASM
void cFEStateNetMessenger::showFindUserError(online_ErrorEvent* event)
{
    switch (event->mError) {
    case kLobbyErr_iper: {
        unsigned short* message = mustrMessage;
        int one = 1;
        cFELocale* locale = SSXApp->FELocale;
        sprintf1(message, locale->getStringByHash(GetHashValue32("kT_POPUP279InvalidName")), mszSearchName.Str);
        cScreenPopup* popup = createPopup();
        popup->info.meType = one;
        cPopupInfo* info = &popup->info;
        int titleId = GetHashValue32("kT_POPUP279UserNotFound");
        popup->info.mtMessage.pustr = message;
        popup->info.mtMessage.eType = one;
        popup->info.mtTitle.eType = ePopupStringType_ID;
        popup->info.mtTitle.ui = titleId;
        info->setPopupOptionNames2(0, GetHashValue32("kT_BTNOK"));
        popup->info.miLayerOffset = 3;
        popup->info.miMiscData = kNetPopup_UserNotFound;
        showPopup(popup);
        break;
    }
    case kLobbyErr_inam: {
        cScreenPopup* popup = createPopup();
        cPopupInfo* info = &popup->info;
        popup->info.meType = ePopupType_1Option;
        popup->info.mtMessage.setID(GetHashValue32("kT_POPUP220PersonaNameLength"));
        info->setPopupOptionNames2(0, GetHashValue32("kT_BTNOK"));
        popup->info.miLayerOffset = 3;
        popup->info.miMiscData = kNetPopup_NameLength;
        showPopup(popup);
        break;
    }
    default:
        cFEStateNet::onNetEvent(event->mType, event);
        break;
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatenetmessenger", handleErrorEvent__20cFEStateNetMessengeriPv);
#ifdef SKIP_ASM
void cFEStateNetMessenger::handleErrorEvent(int msgId, void* data)
{
    if (mAttrState & 6) {
        if (mpPopup->miMiscData == kNetPopup_SubmittingFind) {
            showFindUserError((online_ErrorEvent*)data);
        } else {
            cFEStateNet::onNetEvent(msgId, data);
        }
    } else {
        cFEStateNet::onNetEvent(msgId, data);
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatenetmessenger", onNetEvent__20cFEStateNetMessengeriPv);
#ifdef SKIP_ASM
// Found by peak3project (github.com/peak3project/ssx3).
int cFEStateNetMessenger::onNetEvent(int eventType, void* eventData)
{
    switch (eventType) {
    case kNetEvent_BuddyRosterDone:
        rebuildNameList();
    case 234:
    case kNetEvent_ChallengeReceived:
    case kNetEvent_ChallengeDeclined:
    case kNetEvent_GameStarting:
    case 241:
    case kNetEvent_BuddyRosterUpdate:
    case kNetEvent_MessageReceived:
    case kNetEvent_BuddyAdd:
    case kNetEvent_BuddyDelete:
    case kNetEvent_ChallengeTimeout:
    case kNetEvent_ConnectionLost:
        if (mDisconnectPopupOpen != 0) {
            break;
        }
        appendFlaggedNames();
        selectPendingBuddy();
        redrawList();
        refreshUserPopup(getTargetUser(), 0);
        break;
    case kNetEvent_FoundSelf:
        showLookingForSelfPopup();
        break;
    case kNetEvent_PlayerFound:
        showUserFoundPopup((online_FindPlayerEvent*)eventData);
        break;
    case kNetEvent_Error:
        handleErrorEvent(eventType, eventData);
        break;
    default:
        refreshUserPopup(getTargetUser(), 0);
        return cFEStateNet::onNetEvent(eventType, eventData);
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("fe/festatenetmessenger", placeScrollThumb__20cFEStateNetMessengerii);
#ifdef SKIP_ASM
void cFEStateNetMessenger::placeScrollThumb(int pos, int count)
{
    if (mpScreen == 0) {
        return;
    }
    if (pos < 0) {
        return;
    }
    if (count < pos) {
        return;
    }
    if (count <= 0) {
        return;
    }
    cUIThing* track = mpScreen->getObjectByHashName(GetHashValue32("ScrollVector"));
    cUIThing* thumb = mpScreen->getObjectByHashName(GetHashValue32("ScrollButton"));
    if (thumb == 0) {
        return;
    }
    if (track == 0) {
        return;
    }
    t3Vector size;
    track->getSize(&size);
    t3Vector trackPos = track->mPosition;
    float row = (float)pos;
    if (count >= 2) {
        count--;
    }
    float step = (size.y + -15.0f) / (float)count;
    t3Vector thumbPos = trackPos;
    thumbPos.y += row * step;
    thumbPos.x += -2.0f;
    thumb->mPosition = thumbPos;
    thumb->setVisible(1);
    track->setVisible(1);
}
#endif

//100%
INCLUDE_ASM("fe/festatenetmessenger", selectPendingBuddy__20cFEStateNetMessenger);
#ifdef SKIP_ASM
// miSelectedIndex: the player who sent the first challenge, else the first message (both classes begin with the name).
void cFEStateNetMessenger::selectPendingBuddy()
{
    void* pending;
    if ((BuddyMan::getBuddyMan()->mChallengers.size() != 0
         && (pending = BuddyMan::getBuddyMan()->getChallenge(0)) != 0)
        || (BuddyMan::getBuddyMan()->getNumMessages() > 0
            && (pending = BuddyMan::getBuddyMan()->getMessage(0)) != 0)) {
        cBXString name(*(cBXString*)pending);
        miSelectedIndex = findNameIndexByString(&name);
    } else {
        miSelectedIndex = -1;
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatenetmessenger", clearNames__20cFEStateNetMessenger);
#ifdef SKIP_ASM
void cFEStateNetMessenger::clearNames()
{
    while (mNames.begin() != mNames.end()) {
        cBXString* name = mNames.back();
        mNames.pop_back();
        delete name;
    }
    mNames.erase(mNames.begin(), mNames.end());
}
#endif

//100%
INCLUDE_ASM("fe/festatenetmessenger", appendFlaggedNames__20cFEStateNetMessenger);
#ifdef SKIP_ASM
void cFEStateNetMessenger::appendFlaggedNames()
{
    if (BuddyMan::getBuddyMan()->mbRosterDone != 0) {
        int i;
        for (i = 0; i < BuddyMan::getBuddyMan()->getNumRosterEntries(); i++) {
            const char* name = (const char*)BuddyMan::getBuddyMan()->getRosterEntry(i);
            if (name != 0 && BuddyMan::getBuddyMan()->isTempEntryByName(name) != 0 && hasName(name) == 0) {
                mNames.push_back(new ("cBXString", 0x20000000, 0) cBXString(name));
            }
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatenetmessenger", hasName__20cFEStateNetMessengerPCc);
#ifdef SKIP_ASM
bool cFEStateNetMessenger::hasName(const char* name)
{
    unsigned int i;
    for (i = 0; i < mNames.size(); i++) {
        if (strcasecmp(mNames[i]->Str, name) == 0) {
            return true;
        }
    }
    return false;
}
#endif

//100%
INCLUDE_ASM("fe/festatenetmessenger", findNameIndex__20cFEStateNetMessengerPCc);
#ifdef SKIP_ASM
int cFEStateNetMessenger::findNameIndex(const char* name)
{
    unsigned int i;
    for (i = 0; i < mNames.size(); i++) {
        if (strcasecmp(mNames[i]->Str, name) == 0) {
            return i;
        }
    }
    return -1;
}
#endif

//100%
INCLUDE_ASM("fe/festatenetmessenger", findNameIndexByString__20cFEStateNetMessengerP9cBXString);
#ifdef SKIP_ASM
int cFEStateNetMessenger::findNameIndexByString(cBXString* name)
{
    unsigned int i;
    for (i = 0; i < mNames.size(); i++) {
        if (strcasecmp(mNames[i]->Str, name->Str) == 0) {
            return i;
        }
    }
    return -1;
}
#endif

//100%
INCLUDE_ASM("fe/festatenetmessenger", rebuildNameList__20cFEStateNetMessenger);
#ifdef SKIP_ASM
// Who sent a challenge comes first, then the players online, the strangers who wrote, and who isn't online.
void cFEStateNetMessenger::rebuildNameList()
{
    if (BuddyMan::getBuddyMan()->mbRosterDone == 0) {
        return;
    }
    clearNames();
    int count = BuddyMan::getBuddyMan()->getNumRosterEntries();
    if (count == 0) {
        return;
    }
    int j;
    for (j = 0; j < (int)BuddyMan::getBuddyMan()->mChallengers.size(); j++) {
        cChallenger* challenger = BuddyMan::getBuddyMan()->getChallenge(j);
        if (challenger != 0 && BuddyMan::getBuddyMan()->findRosterEntry(challenger->mName.Str) >= 0) {
            mNames.push_back(new ("cBXString", 0x20000000, 0) cBXString(challenger->mName));
        }
    }
    int i;
    for (i = 0; i < count; i++) {
        tBuddyRosterEntry* entry = BuddyMan::getBuddyMan()->getRosterEntry(i);
        if (entry != 0 && entry->mShow != 0 && BuddyMan::getBuddyMan()->hasChallengeFrom(entry->mName) == 0
            && BuddyMan::getBuddyMan()->isTempEntry(i) == 0) {
            mNames.push_back(new ("cBXString", 0x20000000, 0) cBXString(entry->mName));
        }
    }
    for (i = 0; i < count; i++) {
        tBuddyRosterEntry* entry = BuddyMan::getBuddyMan()->getRosterEntry(i);
        if (entry != 0 && BuddyMan::getBuddyMan()->isTempEntry(i) != 0
            && BuddyMan::getBuddyMan()->hasChallengeFrom(entry->mName) == 0) {
            mNames.push_back(new ("cBXString", 0x20000000, 0) cBXString(entry->mName));
        }
    }
    for (i = 0; i < count; i++) {
        tBuddyRosterEntry* entry = BuddyMan::getBuddyMan()->getRosterEntry(i);
        if (entry != 0 && entry->mShow == 0 && BuddyMan::getBuddyMan()->hasChallengeFrom(entry->mName) == 0
            && BuddyMan::getBuddyMan()->isTempEntry(i) == 0) {
            mNames.push_back(new ("cBXString", 0x20000000, 0) cBXString(entry->mName));
        }
    }
    if (mpScreen != 0) {
        cUIMenu* menu = static_cast<cUIMenu*>(mpScreen->getObjectByHashName(GetHashValue32("playerMenu")));
        int numNames = mNames.size();
        if (menu->mScrollItemNum != numNames) {
            menu->setScrollableMenu(numNames);
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatenetmessenger", showRowSelectIcon__20cFEStateNetMessengeri);
#ifdef SKIP_ASM
void cFEStateNetMessenger::showRowSelectIcon(int row)
{
    char name[32];
    int i;
    for (i = 0; i < 15; i++) {
        sprintf(name, "ps2X%02d", i);
        cUIThing* icon = mpScreen->getObjectByHashName(GetHashValue32(name));
        if (icon != 0) {
            icon->setVisible(i == row);
        }
        colourRow(row, i == row);
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatenetmessenger", showBuddyDetails__20cFEStateNetMessengeri);
#ifdef SKIP_ASM
bool cFEStateNetMessenger::showBuddyDetails(int idx)
{
    if (mpScreen == 0) {
        return false;
    }
    cUIText* name = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32("TextBuddyName"));
    cUIText* status = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32("TextBuddyLocation"));
    if (status == 0 || name == 0) {
        return false;
    }
    int numNames = mNames.size();
    if (numNames == 0) {
        name->setAsciiString(" ");
        if (BuddyMan::getBuddyMan()->mbRosterDone != 0) {
            status->setUnicodeStringByID(GetHashValue32("kT_279NoBuddies"));
        } else {
            status->setUnicodeStringByID(GetHashValue32("kT_CMNUpdateEAMsgr"));
            BuddyMan::getBuddyMan();
        }
        return false;
    }
    if (idx >= numNames) {
        return false;
    }
    cBXString* wanted = mNames[idx];
    int rosterIndex = BuddyMan::getBuddyMan()->findRosterEntryNoCase(wanted);
    const char* buddyName = (const char*)BuddyMan::getBuddyMan()->getRosterEntry(rosterIndex);
    if (buddyName == 0) {
        return false;
    }
    mszShownName = buddyName;
    name->setAsciiString(buddyName);
    name->setVisible(1);
    status->setVisible(1);
    if (BuddyMan::getBuddyMan()->isOnline(rosterIndex) != 0) {
        showBuddyPresence(buddyName, BuddyMan::getBuddyMan()->isInSameGame(rosterIndex));
    } else {
        status->setUnicodeStringByID(GetHashValue32("kT_279PresenceOffline"));
    }
    return true;
}
#endif

//100%
INCLUDE_ASM("fe/festatenetmessenger", setRowStatusIcon__20cFEStateNetMessengerUii);
#ifdef SKIP_ASM
void cFEStateNetMessenger::setRowStatusIcon(unsigned int index, int state)
{
    char name[32];
    if (mpScreen == 0) {
        return;
    }
    if (index >= 15) {
        return;
    }
    sprintf(name, "IconMessage%02d", index);
    cUIThing* messageIcon = mpScreen->getObjectByHashName(GetHashValue32(name));
    sprintf(name, "IconBlocked%02d", index);
    cUIThing* blockedIcon = mpScreen->getObjectByHashName(GetHashValue32(name));
    sprintf(name, "IconChallenge%02d", index);
    cUIThing* challengeIcon = mpScreen->getObjectByHashName(GetHashValue32(name));
    switch (state) {
    case kRowIconBlocked:
        if (messageIcon) {
            messageIcon->setVisible(0);
        }
        if (blockedIcon) {
            blockedIcon->setVisible(1);
        }
        if (challengeIcon) {
            challengeIcon->setVisible(0);
        }
        break;
    case kRowIconMessage:
        if (messageIcon) {
            messageIcon->setVisible(1);
        }
        if (blockedIcon) {
            blockedIcon->setVisible(0);
        }
        if (challengeIcon) {
            challengeIcon->setVisible(0);
        }
        break;
    case kRowIconChallenge:
        if (messageIcon) {
            messageIcon->setVisible(0);
        }
        if (blockedIcon) {
            blockedIcon->setVisible(0);
        }
        if (challengeIcon) {
            challengeIcon->setVisible(1);
        }
        break;
    default:
        if (messageIcon) {
            messageIcon->setVisible(0);
        }
        if (blockedIcon) {
            blockedIcon->setVisible(0);
        }
        if (challengeIcon) {
            challengeIcon->setVisible(0);
        }
        break;
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatenetmessenger", setRowName__20cFEStateNetMessengerUiPCci);
#ifdef SKIP_ASM
void cFEStateNetMessenger::setRowName(unsigned int index, const char* str, int rosterIndex)
{
    char buf[32];
    if (mpScreen != 0 && index < 0xF) {
        sprintf(buf, "persona%02d", index);
        cUIText* text = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32(buf));
        if (text != 0) {
            text->setAsciiString(str);
            text->mMiscData = rosterIndex;
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatenetmessenger", colourRow__20cFEStateNetMessengerUii);
#ifdef SKIP_ASM
void cFEStateNetMessenger::colourRow(unsigned int index, int flag)
{
    char name[32];
    if (mpScreen == 0 || index >= 15) {
        return;
    }
    sprintf(name, "persona%02d", index);
    cUIText* persona = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32(name));
    sprintf(name, "overlay%02d", index);
    cUIText* overlay = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32(name));
    if (flag != 0) {
        overlay->setColour(tARGB(1.0f, 0.60784316f, 0.24313727f, 0.0f));
        persona->setColour(tARGB(1.0f, 1.0f, 1.0f, 1.0f));
        return;
    }
    unsigned int idx = getNameIndexForRow(index);
    if (idx >= mNames.size()) {
        overlay->setColour(tARGB(0.0f, 0.0f, 0.0f, 0.0f));
        return;
    }
    persona->setColour(tARGB(1.0f, 0.0f, 0.0f, 0.0f));
    switch (getBuddyStatus(BuddyMan::getBuddyMan()->findRosterEntryNoCase(mNames[idx]))) {
    case kBuddyOnline:
        overlay->setColour(tARGB(1.0f, 0.5372549f, 0.7411765f, 0.8745099f));
        break;
    case kBuddyFlagged:
        overlay->setColour(tARGB(1.0f, 128.0f / 255.0f, 128.0f / 255.0f, 128.0f / 255.0f));
        break;
    case kBuddyOffline:
    default:
        overlay->setColour(tARGB(1.0f, 78.0f / 255.0f, 139.0f / 255.0f, 179.0f / 255.0f));
        break;
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatenetmessenger", redrawList__20cFEStateNetMessenger);
#ifdef SKIP_ASM
void cFEStateNetMessenger::redrawList()
{
    if (mpScreen == 0) {
        return;
    }
    removeStaleNames();
    updatePendingHints();
    unsigned int numNames = mNames.size();
    unsigned int first = miScrollOffset;
    if (numNames >= 16) {
        if (numNames - first < 15) {
            int top = numNames - 15;
            first = top;
        }
    }
    int count = 0;
    int row = 0;
    while (row < 15 && first < mNames.size()) {
        cBXString* name = mNames[first];
        int rosterIndex = BuddyMan::getBuddyMan()->findRosterEntryNoCase(name);
        if (rosterIndex < 0) {
            fillRow(row, 0, -1);
        } else {
            count++;
            fillRow(row, (const char*)BuddyMan::getBuddyMan()->getRosterEntry(rosterIndex), rosterIndex);
            colourRow(row, 0);
        }
        row++;
        first++;
    }
    cUIMenu* menu = static_cast<cUIMenu*>(mpScreen->getObjectByHashName(GetHashValue32("playerMenu")));
    if (menu != 0) {
        if (menu->mScrollItemNum != mNames.size()) {
            menu->setScrollableMenu(mNames.size());
            if (mNames.size() == 0) {
                menu->setScrollableMenu(1);
            }
        }
        if (showBuddyDetails(menu->mScrollItemCurrent) != 0 && mNames.size() != 0) {
            showRowSelectIcon(menu->mScrollItemCurrent - menu->mScrollItemOffset);
            colourRow(menu->mScrollItemCurrent - menu->mScrollItemOffset, 1);
        } else {
            showRowSelectIcon(-1);
        }
    }
    for (row = count; row < 15; row++) {
        fillRow(row, 0, -1);
        colourRow(row, 0);
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatenetmessenger", selectMenuItem__20cFEStateNetMessengeri);
#ifdef SKIP_ASM
void cFEStateNetMessenger::selectMenuItem(int idx)
{
    if (mpScreen != 0 && idx >= 0) {
        cUIMenu* menu = (cUIMenu*)mpScreen->getObjectByHashName(GetHashValue32("playerMenu"));
        if (menu != 0) {
            menu->setSelectedByIndex(idx);
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatenetmessenger", updatePendingHints__20cFEStateNetMessenger);
#ifdef SKIP_ASM
void cFEStateNetMessenger::updatePendingHints()
{
    if (mpScreen == 0) {
        return;
    }
    selectPendingBuddy();
    int pending = miSelectedIndex >= 0;
    cUIThing* hint = mpScreen->getObjectByHashName(GetHashValue32("ps2L1"));
    if (hint != 0) {
        hint->setVisible(pending);
    }
    hint = mpScreen->getObjectByHashName(GetHashValue32("TextEqGoToNext"));
    if (hint != 0) {
        hint->setVisible(pending);
    }
    cUIThing* challengeIcon = mpScreen->getObjectByHashName(GetHashValue32("IconNextChallenge"));
    cUIThing* messageIcon = mpScreen->getObjectByHashName(GetHashValue32("IconNextMessage"));
    if (challengeIcon != 0 && messageIcon != 0) {
        if (!pending) {
            challengeIcon->setVisible(0);
            messageIcon->setVisible(0);
        } else if (BuddyMan::getBuddyMan()->mChallengers.size() != 0) {
            challengeIcon->setVisible(pending);
            messageIcon->setVisible(0);
        } else {
            messageIcon->setVisible(pending);
            challengeIcon->setVisible(0);
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatenetmessenger", removeStaleNames__20cFEStateNetMessenger);
#ifdef SKIP_ASM
void cFEStateNetMessenger::removeStaleNames()
{
    int i;
    for (i = mNames.size() - 1; i >= 0; i--) {
        cBXString* name = mNames[i];
        if (BuddyMan::getBuddyMan()->findRosterEntryNoCase(name) < 0) {
            mNames.erase(mNames.begin() + i);
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatenetmessenger", func_001A6F70);
#ifdef SKIP_ASM
// Nothing calls it: the strangers without a challenge or a message leave the roster.
extern "C" void func_001A6F70()
{
    char error[0x10];
    int count = BuddyMan::getBuddyMan()->getNumRosterEntries();
    for (int i = 0; i < count; i++) {
        const char* name = (const char*)BuddyMan::getBuddyMan()->getRosterEntry(i);
        if (name != 0 && BuddyMan::getBuddyMan()->isTempEntry(i) != 0) {
            int hasChallenge = BuddyMan::getBuddyMan()->hasChallengeFrom(name);
            int hasMessage = BuddyMan::getBuddyMan()->hasMessageFrom(name);
            if (hasChallenge == 0 && hasMessage == 0) {
                BuddyMan::getBuddyMan()->moveToRosterList(name, kBuddyList_Temp, (eBuddyRosterError*)error);
            }
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatenetmessenger", fillRow__20cFEStateNetMessengerUiPCci);
#ifdef SKIP_ASM
void cFEStateNetMessenger::fillRow(unsigned int row, const char* name, int rosterIndex)
{
    if (row >= 15) {
        return;
    }
    if (name == 0) {
        setRowStatusIcon(row, kRowIconNone);
        setRowName(row, " ", rosterIndex);
        colourRow(row, 1);
        return;
    }
    if (BuddyMan::getBuddyMan()->hasChallengeFrom(name)) {
        setRowStatusIcon(row, kRowIconChallenge);
    } else if (BuddyMan::getBuddyMan()->isBlockedByName(name)) {
        setRowStatusIcon(row, kRowIconBlocked);
    } else if (BuddyMan::getBuddyMan()->hasMessageFrom(name)) {
        setRowStatusIcon(row, kRowIconMessage);
    } else {
        setRowStatusIcon(row, kRowIconNone);
    }
    setRowName(row, name, rosterIndex);
}
#endif

//100%
INCLUDE_ASM("fe/festatenetmessenger", showBuddyPresence__11cFEStateNetPCci);
#ifdef SKIP_ASM
extern "C" const char* cDirtysock_tag_TagFieldFind(const char* record, const char* name);

static inline unsigned short* getText(char* name)
{
    cFELocale* locale = SSXApp->FELocale;
    return locale->getStringByHash(GetHashValue32(name));
}

// What a buddy is doing, from the presence text its game sent (BuddyMan::setPresence): `name` is its roster entry. In
// another EA game the text itself is shown, on two lines.
void cFEStateNet::showBuddyPresence(const char* name, int sameGame)
{
    unsigned short text[80];
    char detail1[0x20];
    char detail2[0x20];
    char detail3[0x20];
    cUIScreen* screen = mpScreen;
    if (screen == 0 || name == 0) {
        return;
    }
    cUIText* nameText = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32("TextBuddyName"));
    cUIText* locationText = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32("TextBuddyLocation"));
    if (locationText == 0) {
        return;
    }
    const char* presence = name + 0x54;
    unsigned int location = cDirtysock_tag_TagFieldGetNumber(cDirtysock_tag_TagFieldFind(presence, "LOCID"), -1);
    cDirtysock_tag_TagFieldGetNumber(cDirtysock_tag_TagFieldFind(presence, "SSX3ID"), -1);
    cDirtysock_tag_TagFieldGetString(cDirtysock_tag_TagFieldFind(presence, "SZ1"), detail1, 0x20, "");
    cDirtysock_tag_TagFieldGetString(cDirtysock_tag_TagFieldFind(presence, "SZ2"), detail2, 0x20, "");
    cDirtysock_tag_TagFieldGetString(cDirtysock_tag_TagFieldFind(presence, "SZ3"), detail3, 0x20, "");
    if (sameGame == 0) {
        char line[0x60];
        unsigned short wide[0x60];
        unsigned short wrapped[0x60];
        float size[4];
        strcpy(line, name);
        strcat(line, " ");
        strcat(line, presence);
        _Utf8DecodeStringToUCS2(wide, 0x60, line);
#if RETAIL_VTABLES
        sVEntry<int(void*, float*)>* vt = (sVEntry<int(void*, float*)>*)VPTR_OF(cListNode, nameText);
        vt[20].fn(vthis(nameText, vt[20]), size);
#else
        t3Vector textSize;
        nameText->getSize(&textSize);
        size[0] = textSize.x;
#endif /* RETAIL_VTABLES */
        t3Vector scale = *(&nameText->mScale);
        unsigned short* rest = nameText->getFont()->textSmartLimit1(scale.x, size[0], wide, wrapped, 0x30);
        nameText->setUnicodeString(wrapped);
        if (rest != 0) {
            locationText->setUnicodeString(rest);
        } else {
            locationText->setAsciiString(" ");
        }
        return;
    }
    switch (location) {
    case kPresence_Offline:
        locationText->setUnicodeStringByID(GetHashValue32("kT_279PresenceOffline"));
        break;
    case kPresence_Online:
        locationText->setUnicodeStringByID(GetHashValue32("kT_279PresenceOnline"));
        break;
    case kPresence_Lobby:
        locationText->setUnicodeStringByID(GetHashValue32("kT_279PresenceLobby"));
        break;
    case kPresence_News:
        locationText->setUnicodeStringByID(GetHashValue32("kT_279PresenceNews"));
        break;
    case kPresence_Stats:
        locationText->setUnicodeStringByID(GetHashValue32("kT_279PresenceStats"));
        break;
    case kPresence_Messenger:
        locationText->setUnicodeStringByID(GetHashValue32("kT_279PresenceMessenger"));
        break;
    case kPresence_Selecting:
        locationText->setUnicodeStringByID(GetHashValue32("kT_279PresenceSelecting"));
        break;
    case kPresence_Room: {
        unsigned short roomName[0x40];
        unsigned short* prefix = getText("kT_279PresenceRoom");
        char space[] = " ";
        unsigned short wideSpace[8];
        UIAsciiToUnicode(wideSpace, space);
        buildRoomDisplayName(detail1, roomName);
        strcpy1(text, prefix);
        strcat1(text, wideSpace);
        strcat1(text, roomName);
        locationText->setUnicodeString(text);
        break;
    }
    case kPresence_BeingChallenged:
        sprintf1(text, getText("kT_279PresenceBeingChallenged"), detail1);
        locationText->setUnicodeString(text);
        break;
    case kPresence_Challenging:
        sprintf1(text, getText("kT_279PresenceChallenging"), detail1);
        locationText->setUnicodeString(text);
        break;
    case kPresence_Racing:
        sprintf1(text, getText("kT_279PresenceRacing"), detail1);
        locationText->setUnicodeString(text);
        break;
    }
}
#endif
