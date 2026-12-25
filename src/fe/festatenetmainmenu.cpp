#include "common.h"
#include "ui/uiinput.h"
#include "util/locale.h"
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
#include "online/gamecomm.h"
#include "main/ssxapp.h"
#include "ai/rider.h"
#include "fe/festatenetnews.h"
#include "fe/festateonlinemainmenu.h"
#include "fe/festatenetssxworld.h"
#include "util/bxmemcard.h"
#include "be/beintmission.h"
#include "be/beintstat.h"
#include "online/connman.h"
#include "bx/bxutil.h"
#include "bx/memnew.h"
#include "bx/memory.h"
#include "fe/festatecharselect.h"
#include "fe/festaterewards.h"
#include "fe/messagecenter.h"
#include "sound/audiointerface.h"
#include "util/bxps2memcard.h"
#include "fe/festatemainmenu.h"
#include "fe/festateruleselect.h"

#ifdef SKIP_ASM
extern "C" int BuddyMan_isLoggedIn(void* self);
extern "C" void* __22cFEStateOnlineMainMenuP9cUIEngine(cFEStateNet* mem, cUIEngine* a1);
extern "C" int* lobbyman_getConnMan();
extern int cFEStateChallengePopup_raceSetup;
struct cUIScreen;
#endif

//100%
INCLUDE_ASM("fe/festatenetmainmenu", __22cFEStateOnlineMainMenuP9cUIEngine);
#ifdef SKIP_ASM
/**
 * Constructs the online main-menu state: the cFEStateNet constructor with no parent, mHashName 0x3B and its vtable.
 *
 * @param pEngine  the UI engine (On Tour cUIState's pEngine)
 */
cFEStateOnlineMainMenu::cFEStateOnlineMainMenu(cUIEngine* pEngine) : cFEStateNet(pEngine, 0)
{
    mHashName = 59;
}
#endif

//100%
INCLUDE_ASM("fe/festatenetmainmenu", onCreateScreen__22cFEStateOnlineMainMenu);
#ifdef SKIP_ASM
/**
 * Creates the "230online_main_menu" screen and tidies up any previous online session.
 *
 * Adds and plays the screen, opens the disconnected popup (cFEStateNet::showDisconnectPopup) when LobbyMan's mState is 0, calls
 * cGameComm::destroy when a cGameComm exists, and calls cSSXAudio::SetFrontEndMusicMode(cAudioInterface::bxAudio(), 1).
 */
void cFEStateOnlineMainMenu::onCreateScreen()
{
    cUIEngine* engine = mpEngine;
    cUIScreen* screen = (cUIScreen*)engine->addScreenByHashName(this, GetHashValue32("230online_main_menu"), 0);
    mpScreen = screen;
    if (screen != 0) {
        screen->playFrame(0, 0);
    }
    if (LobbyMan_mLobbyMan->mState == 0) {
        showDisconnectPopup();
    }
    if (cGameComm_mGameComm != 0) {
        cGameComm::destroy();
    }
    cAudioInterface::bxAudio()->SetFrontEndMusicMode(1);
}
#endif

//100%
INCLUDE_ASM("fe/festatenetmainmenu", onUpdate__22cFEStateOnlineMainMenu);
#ifdef SKIP_ASM
/**
 * Updates the state: just the cFEStateNet update.
 */
void cFEStateOnlineMainMenu::onUpdate()
{
    cFEStateNet::onUpdate();
}
#endif

//100%
INCLUDE_ASM("fe/festatenetmainmenu", onWidgetCreate__22cFEStateOnlineMainMenuP8cUIThing);
#ifdef SKIP_ASM
static inline int IsHash1BFCC0(int id, char* name) { return id == GetHashValue32(name); }

/**
 * Numbers the online main-menu items as the screen creates them.
 *
 * Ids (+0x18): "TextSetupCharacter" 0, "TextQuickMatchup" 1, "TextLobby" 2, "TextStats" 3, "TextOnlineAgreement" 4,
 * "TextLogoff" 5.
 *
 * @param obj  the widget being created (On Tour pWidget)
 */
void cFEStateOnlineMainMenu::onWidgetCreate(cUIThing* obj)
{
    if (IsHash1BFCC0(obj->mHashName, "TextQuickMatchup")) {
        obj->mMiscData = 1;
    } else if (IsHash1BFCC0(obj->mHashName, "TextLobby")) {
        obj->mMiscData = 2;
    } else if (IsHash1BFCC0(obj->mHashName, "TextStats")) {
        obj->mMiscData = 3;
    } else if (IsHash1BFCC0(obj->mHashName, "TextSetupCharacter")) {
        obj->mMiscData = 0;
    } else if (IsHash1BFCC0(obj->mHashName, "TextOnlineAgreement")) {
        obj->mMiscData = 4;
    } else if (IsHash1BFCC0(obj->mHashName, "TextLogoff")) {
        obj->mMiscData = 5;
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatenetmainmenu", fillHelpPopup__22cFEStateOnlineMainMenuP20cFEStateNetHelpPopup);
#ifdef SKIP_ASM
/**
 * Fills the help popup for the online main menu (a cFEStateNet vtable's slot 25).
 *
 * Sets 4 help options (cFEStateNetHelpPopup::setNumHelpOptions), the title "kT_HELP230OnlineMainMenu" (popup + 0x54), the description
 * "kT_HELP230OnlineMainMenuMessage" and the options "Change highlight" (icon 3), "Select highlight" (0),
 * "kT_BTNEAMessenger" (2) and "kT_HELP230ReturnToMainMenu" (1) via cFEStateNetHelpPopup::setOption.
 *
 * @param popup  the help popup to fill
 */
void cFEStateOnlineMainMenu::fillHelpPopup(cFEStateNetHelpPopup* popup)
{
    popup->setNumHelpOptions(4);
    popup->muiScreenName = GetHashValue32("kT_HELP230OnlineMainMenu");
    popup->setDescription(0, GetHashValue32("kT_HELP230OnlineMainMenuMessage"));
    popup->setOption(0, GetHashValue32("kT_HELPCmnChangeHighlight"), 3);
    popup->setOption(1, GetHashValue32("kT_HELPCmnSelectHighlight"), 0);
    popup->setOption(2, GetHashValue32("kT_BTNEAMessenger"), 2);
    popup->setOption(3, GetHashValue32("kT_HELP230ReturnToMainMenu"), 1);
}
#endif

//100%
INCLUDE_ASM("fe/festatenetmainmenu", onWidgetEvent__22cFEStateOnlineMainMenuP8cUIThingUi);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).

/**
 * Handles the online main menu: opens the chosen online screen, or asks before logging off or disconnecting.
 *
 * A null widget is ignored. kONNEXT by id: 1 sets cFEStateChallengePopup_raceSetup and pushes a cFEStateNetQuickPlayPopup (miMiscData
 * 0x82E); 2, 3 and 4 switch (cFEStateNet::pushState) to a new cFEStateLobbyMenu, cFEStateStats or cFEStateNetSSXWorld (the
 * last from "TextOnlineAgreement"); 0 switches to the state the engine's custom interface gives as the next one
 * (getNextState with 0), when any; 5 asks
 * "kT_POPUP230WarningLeaving" (OK / Cancel, id 0x82D). kONPREV asks "kT_POPUPCMNDisconnectServer" (yes / no, id
 * 0x846). kONMISC calls cFEStateNet::openMessenger unless mAttrState bits 1-2 are set; the rest go to the cFEStateNet handler. The
 * comment above it ("memory-card async state") is stale.
 *
 * @param pWidget  the widget (On Tour pWidget); null is ignored
 * @param Event  the widget event (On Tour Event)
 */
void cFEStateOnlineMainMenu::onWidgetEvent(cUIThing* pWidget, unsigned int Event)
{
    if (pWidget == 0) {
        return;
    }
    switch (Event) {
    case cUIState::kONNEXT:
        switch ((unsigned int)pWidget->mMiscData) {
        case 1: {
            cFEStateChallengePopup_raceSetup = 1;
            cFEStateNetQuickPlayPopup* popup = new ("cFEStateNetQuickPlayPopup", 0, 0)
                    cFEStateNetQuickPlayPopup(mpEngine, this);
            popup->miMiscData = 2094;
            mpScreen->mpState->mpEngine->mStateStack.pushPopup(popup);
            break;
        }
        case 2:
            pushState(new ("cFEStateLobbyMenu", 0, 0) cFEStateLobbyMenu(mpEngine));
            break;
        case 3:
            pushState(new ("cFEStateStats", 0, 0) cFEStateStats(mpEngine));
            break;
        case 0: {
            cUIState* obj = mpEngine->mpCustom->getNextState(this, 0);
            if (obj == 0) {
                break;
            }
            pushState(obj);
            break;
        }
        case 4:
            pushState(new ("cFEStateNetSSXWorld", 0, 0) cFEStateNetSSXWorld(mpEngine));
            break;
        case 5: {
            cScreenPopup* popup = (cScreenPopup*)createPopup();
            cPopupInfo* sub = &popup->info;
            popup->info.meType = 2;
            popup->info.mtMessage.ui = GetHashValue32("kT_POPUP230WarningLeaving");
            popup->info.mtMessage.eType = 3;
            sub->setPopupOptionNames2(0, GetHashValue32("kT_BTNOK"));
            sub->setPopupOptionNames2(1, GetHashValue32("kT_BTNCancel"));
            popup->info.miMiscData = 2093;
            showPopup(popup);
            break;
        }
        }
        break;
    case cUIState::kONPREV: {
        cScreenPopup* popup = (cScreenPopup*)createPopup();
        cPopupInfo* sub = &popup->info;
        popup->info.meType = 2;
        popup->info.mtMessage.ui = GetHashValue32("kT_POPUPCMNDisconnectServer");
        popup->info.mtMessage.eType = 3;
        sub->setPopupOptionNames2(0, GetHashValue32("kT_CMNYes"));
        sub->setPopupOptionNames2(1, GetHashValue32("kT_CMNNo"));
        popup->info.miMiscData = 2118;
        showPopup(popup);
        break;
    }
    case cUIState::kONMISC:
        if ((mAttrState & 6) == 0) {
            openMessenger();
        }
        break;
    default:
        cFEStateNet::onWidgetEvent(pWidget, Event);
        break;
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatenetmainmenu", onLogOffPopupEvent__22cFEStateOnlineMainMenuP8cUIStatei);
#ifdef SKIP_ASM
static inline void* GetSession_001C0138()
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
 * Popup handler for the online main menu's 0x82D (log off) popup: option 1 returns to the offline main menu and logs
 * off.
 *
 * On kONSCREENPOPUPOPTION0 it runs cFEStateNet::onPopupEvent, sets mLeavingOnline and switches to a new
 * cFEStateMainMenu (cMemMan_alloc(0x58) + cFEStateMainMenu::cFEStateMainMenu, handed to cFEStateNet::pushState); when
 * the switch is accepted it makes sure BuddyMan exists and is started, logs it out (BuddyMan::disconnect), disconnects
 * the lobby (LobbyMan::disconnect) and calls cConnMan::disconnect(lobbyman_getConnMan(), 0). Other events only run
 * cFEStateNet::onPopupEvent.
 *
 * @param popup  the popup that sent the event
 * @param event  the popup event
 */
void cFEStateOnlineMainMenu::onLogOffPopupEvent(cUIState* popup, int event)
{
    if (event == cUIState::kONSCREENPOPUPOPTION0) {
        cFEStateNet::onPopupEvent(popup, cUIState::kONSCREENPOPUPOPTION0);
        mLeavingOnline = 1;
        if (pushState(new ("cFEStateMainMenu", 0, 0) cFEStateMainMenu(mpEngine))) {
            ((BuddyMan*)GetSession_001C0138())->disconnect();
            LobbyMan_mLobbyMan->disconnect();
            ((cConnMan*)lobbyman_getConnMan())->disconnect(0);
        }
    } else {
        cFEStateNet::onPopupEvent(popup, event);
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatenetmainmenu", swallowFirstOptionPopupEvent__11cFEStateNetPvi);
#ifdef SKIP_ASM
/**
 * Popup handler that swallows kONSCREENPOPUPOPTION0 (first option) and passes every other event to
 * cFEStateNet::onPopupEvent.
 *
 * Nothing in the source calls it directly.
 *
 * @param popup  the popup that sent the event
 * @param kind  the popup event
 */
void cFEStateNet::swallowFirstOptionPopupEvent(void* popup, int kind)
{
    if (kind != cUIState::kONSCREENPOPUPOPTION0) {
        cFEStateNet::onPopupEvent((cUIState*)popup, kind);
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatenetmainmenu", onDisconnectPopupEvent__22cFEStateOnlineMainMenuP8cUIStatei);
#ifdef SKIP_ASM
/**
 * Popup handler for the online main menu's 0x846 (disconnect) popup: option 1 shuts the online services down and opens
 * the account memory-card popup.
 *
 * On kONSCREENPOPUPOPTION0 it runs cFEStateNet::onPopupEvent, logs BuddyMan out (BuddyMan::disconnect), then calls
 * BuddyMan::deleteMessages and BuddyMan::clearConnectSettings on it, disconnects the lobby (LobbyMan::disconnect) and pushes a new cFEStateNetAccountMem
 * (mode 0, miMiscData 0x832) as a popup (cUIStateStack::pushPopup). BuddyMan is used without the null check other
 * handlers do. Other events only run cFEStateNet::onPopupEvent.
 *
 * @param popup  the popup that sent the event
 * @param event  the popup event
 */
void cFEStateOnlineMainMenu::onDisconnectPopupEvent(cUIState* popup, int event)
{
    if (event == cUIState::kONSCREENPOPUPOPTION0) {
        cFEStateNet::onPopupEvent(popup, cUIState::kONSCREENPOPUPOPTION0);
        BuddyMan_mBuddyMan->disconnect();
        BuddyMan_mBuddyMan->deleteMessages();
        BuddyMan_mBuddyMan->clearConnectSettings();
        LobbyMan_mLobbyMan->disconnect();
        cFEStateNetAccountMem* accountMem = new ("cFEStateNetAccountMem", 0, 0)
            cFEStateNetAccountMem(mpEngine, this, 0, 0, 0);
        accountMem->miMiscData = 2098;
        mpScreen->mpState->mpEngine->mStateStack.pushPopup(accountMem);
    } else {
        cFEStateNet::onPopupEvent(popup, event);
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("fe/festatenetmainmenu", onPopupEvent__22cFEStateOnlineMainMenuP8cUIStateUi);
#ifdef SKIP_ASM
/**
 * Hands a popup's event on the online main menu to the handler for that popup's id.
 *
 * 0x82D (log off) cFEStateOnlineMainMenu::onLogOffPopupEvent, 0x846 (disconnect) cFEStateOnlineMainMenu::onDisconnectPopupEvent, any other the cFEStateNet handler (cFEStateNet::onPopupEvent).
 *
 * @param pPopup  the popup state that sent the event (On Tour pPopup)
 * @param Event  the popup event (On Tour Event)
 */
void cFEStateOnlineMainMenu::onPopupEvent(cUIState* pPopup, unsigned int Event)
{
    switch (pPopup->miMiscData) {
    case 2093:
        onLogOffPopupEvent(pPopup, Event);
        break;
    case 2118:
        onDisconnectPopupEvent(pPopup, Event);
        break;
    default:
        cFEStateNet::onPopupEvent(pPopup, Event);
        break;
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("fe/festatenetmainmenu", onNetEvent__22cFEStateOnlineMainMenuiPv);
#ifdef SKIP_ASM
// PORT: unit declares cFEStateNet::onNetEvent with one arg; the handler passes (self, a1, a2) through

/**
 * Handles net events for a cFEStateNet vtable (slot 31): event 243 switches to the online character select.
 *
 * 243 switches to a new cFEStateOnlineCharacterSelect (cMemMan_alloc 0x6E4, cFEStateNet::pushState); 239 is ignored; anything
 * else returns cFEStateNet::onNetEvent's result.
 *
 * @param msgId  the net event id
 * @param data  the event's data
 * @return 0 for 243 and 239, else cFEStateNet::onNetEvent's result
 */
int cFEStateOnlineMainMenu::onNetEvent(int msgId, void* data)
{
    switch (msgId) {
    default:
        return cFEStateNet::onNetEvent(msgId, data);
    case 243:
        pushState(new ("cFEStateOnlineCharacterSelect", 0x100, 0) cFEStateOnlineCharacterSelect(mpEngine));
        break;
    case 239:
        break;
    }
    return 0;
}
#endif
