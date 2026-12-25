#include "common.h"
#include "ui/uistate.h"
#include "movie/mcoverlaymanager.h"
#include "sound/ssxaudio.h"
#include "fe/fereal.h"
#include "fe/festatelogin.h"
#include "fe/festaterelogin.h"
#include "fe/festatetrophyroom.h"
#include "ui/uithing.h"
#include "ui/uitext.h"
#include "ui/uiicon.h"
#include "fe/fememcard.h"
#include "ui/uiengine.h"
#include "fe/festaterewardsroom.h"
#include "online/lobbyman.h"
#include "online/onlineevent.h"
#include "be/beintnetwork.h"
#include "main/game.h"
#include "main/ssxapp.h"
#include "ui/uimenu.h"
#include "fe/festateoptionssound.h"
#include "be/be.h"
#include "fe/fecustom.h"
#include "replay/replay.h"
#include "ui/uiscreen.h"
#include "be/beintoption.h"
#include "bx/bxutil.h"
#include "bx/memnew.h"
#include "fe/festaterewards.h"
#include "ui/uistatestack.h"
#include "util/bxps2memcard.h"
#include "fe/festatenetconfig.h"
#include "fe/festateonlinemainmenu.h"

//100%
INCLUDE_ASM("fe/festaterelogin", __15cFEStateReloginP9cUIEngine);
#ifdef SKIP_ASM
/**
 * Constructs the relogin state: the cFEStateLogin constructor, cFEStateRelogin_vtbl and mHashName 52.
 *
 * @param pEngine  the UI engine (cRealFE passes its UI)
 */
cFEStateRelogin::cFEStateRelogin(cUIEngine* pEngine) : cFEStateLogin(pEngine)
{
    mHashName = 52;
}
#endif

//100%
INCLUDE_ASM("fe/festaterelogin", onCreateScreen__15cFEStateRelogin);
#ifdef SKIP_ASM
/**
 * Creates the relogin screen: adds the "248lobby_reconnect" screen to the engine (+0x10) with
 * cUIEngine_addScreenByHashName, stores it in the screen pointer (+0x40) and plays it from frame 0.
 */
void cFEStateRelogin::onCreateScreen()
{
    cUIEngine* engine = mpEngine;
    cUIScreen* screen = (cUIScreen*)engine->addScreenByHashName(this, GetHashValue32("248lobby_reconnect"), 0);
    mpScreen = screen;
    if (screen != 0) {
        screen->playFrame(0, 0);
    }
}
#endif

//100%
INCLUDE_ASM("fe/festaterelogin", onWidgetCreate__15cFEStateReloginP8cUIThing);
#ifdef SKIP_ASM
struct cUIText;

/**
 * Fills in the relogin screen's text: the widget named "TextReconnecting" (hash at +0x38) gets the localised
 * "kT_POPUPCMNReconnecting" string (cUIText::setUnicodeStringByID).
 *
 * @param pWidget  the widget being created
 */
void cFEStateRelogin::onWidgetCreate(cUIThing* pWidget)
{
    cUIText* item = (cUIText*)pWidget;
    int id = item->mHashName;
    if (id == GetHashValue32("TextReconnecting")) {
        item->setUnicodeStringByID(GetHashValue32("kT_POPUPCMNReconnecting"));
    }
}
#endif

//100%
INCLUDE_ASM("fe/festaterelogin", onNetEvent__15cFEStateReloginiPv);
#ifdef SKIP_ASM
/**
 * Handles lobby events on the reconnect screen: logs in again, re-selects the persona and returns to the online main
 * menu.
 *
 * kNetEvent_LobbyConnect sends the login request (LobbyMan::authenticate on LobbyMan_mLobbyMan); kNetEvent_Authentication
 * selects the current persona again (LobbyMan::selectPersona with mPersona); 257 pushes a new cFEStateOnlineMainMenu (1744 bytes)
 * through cFEStateNet::pushState; 273 calls LobbyMan::reportRaceResult with fields of cBENetworkInterface_networkOpt (+0x4, whether +0x8 is
 * 0, whether it is not, and the strings at +0x330 and +0x3DC). Other events go to cFEStateLogin's handler
 * cFEStateLogin::onNetEvent. Lobby event slot (+0xFC) of cFEStateRelogin_vtbl.
 *
 * @param msg  the lobby event id
 * @param data  the event's data, passed on to cFEStateLogin's handler
 * @return 0 for the handled events, else cFEStateLogin::onNetEvent's result
 */
int cFEStateRelogin::onNetEvent(int msg, void* data)
{
    switch (msg) {
    case kNetEvent_LobbyConnect:
        LobbyMan_mLobbyMan->authenticate();
        break;
    case kNetEvent_Authentication:
        LobbyMan_mLobbyMan->selectPersona((LobbyMan_mLobbyMan->mPersona.Str));
        break;
    case 257:
        pushState(new ("cFEStateOnlineMainMenu", 0, 0) cFEStateOnlineMainMenu(mpEngine));
        break;
    case 273: {
        SSXApp->BE->getInterface(7);
        tBENetworkDB* netOpt = &cBENetworkInterface_networkOpt;
        LobbyMan_mLobbyMan->reportRaceResult(netOpt->bIsRankedGame, netOpt->bIsHost == 0, netOpt->bIsHost != 0,
                                             &netOpt->MyStats, &netOpt->OpponentStats);
        break;
    }
    default:
        return cFEStateLogin::onNetEvent(msg, data);
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("fe/festaterelogin", onPopupEvent__15cFEStateReloginP8cUIStateUi);
#ifdef SKIP_ASM
/**
 * Handles a popup event: popup id 258 (+0x18) goes to cFEStateNet::onDisconnectedPopupEvent (close the popups and push a new login), every
 * other popup to the login state's handler (cFEStateLogin::onPopupEvent).
 *
 * @param popup  the popup state
 * @param event  the popup event
 */
void cFEStateRelogin::onPopupEvent(cUIState* popup, unsigned int event)
{
    if (popup->miMiscData == 258) {
        onDisconnectedPopupEvent(popup, event);
    } else {
        cFEStateLogin::onPopupEvent(popup, event);
    }
}
#endif

//100%
INCLUDE_ASM("fe/festaterelogin", onVerifyPopupEvent__15cFEStateReloginPvi);
#ifdef SKIP_ASM
extern "C" void* lobbyman_getConnMan();

/**
 * Handles the reconnect screen's popup: on its first option or back it gives up and opens the network configuration.
 *
 * Every event goes to cFEStateNet::onPopupEvent first. On 0xF (first option) or 20 (back) it then runs cUIStateStack_popToState on
 * the state stack (mpEngine + 0x18), sets bit 0x80 in the current state's mAttrState (+0x1C,
 * cUIStateStack::getCurrentState), logs out of the online services (cConnMan::disconnect on lobbyman_getConnMan(), no error) and
 * pushes a new cFEStateNetConfig (2332 bytes) through cFEStateNet::pushState. Popup handler slot (+0x10C) of
 * cFEStateRelogin_vtbl.
 *
 * @param item  the popup that sent the event
 * @param msg  the popup event
 */
void cFEStateRelogin::onVerifyPopupEvent(void* item, int msg)
{
    if (msg == cUIState::kONSCREENPOPUPOPTION0 || msg == cUIState::kONSCREENPOPUPPREV) {
        cFEStateNet::onPopupEvent((cUIState*)item, msg);
        cUIStateStack_popToState(&mpEngine->mStateStack);
        cUIState* state = (cUIState*)mpEngine->mStateStack.getCurrentState();
        state->mAttrState |= 0x80;
        ((cConnMan*)lobbyman_getConnMan())->disconnect(0);
        pushState(new ("cFEStateNetConfig", 0, 0) cFEStateNetConfig(mpEngine));
    } else {
        cFEStateNet::onPopupEvent((cUIState*)item, msg);
    }
}
#endif
