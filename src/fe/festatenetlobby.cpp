#include "vtable.h"
#include "common.h"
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
#include "libc.h"
#include "util/bxps2memcard.h"
#include "fe/festatemainmenu.h"
#include "fe/festateruleselect.h"

#ifdef SKIP_ASM
extern "C" int BuddyMan_isLoggedIn(void* self);
extern "C" void* cBXString_operatorE1(void* self, const char* str);
extern "C" void sprintf1(void* str, const unsigned short* fmt, char* buf);
extern "C" cFEStateLobbyMenu* __17cFEStateLobbyMenuP9cUIEngine(cFEStateLobbyMenu* self, cUIEngine* a1);
struct cBXString;
struct cUIScreen;
extern "C" void sprintf1_v(void* dst, const unsigned short* fmt, ...) __asm__("sprintf1");
#endif

//100%
INCLUDE_ASM("fe/festatenetlobby", __17cFEStateLobbyMenuP9cUIEngine);
#ifdef SKIP_ASM
// PORT: cFEStateNet::cFEStateNet takes (self, a1, a2); the unit declares it with one arg

/**
 * Constructs the online lobby screen state ("231lobby_menu"): empty names and no widgets bound yet.
 *
 * Runs the cFEStateNet constructor (cFEStateNet::cFEStateNet, no parent), stores cFEStateLobbyMenu_vtbl and mHashName 0x3C,
 * points mszRoomName and mszChannelName at the empty string cBXString_EmptyString, and zeroes miFirstPlayer, both menus, the
 * ten player texts, mpText3InRoom, the four channel lists, pairs, arrows, locks and rows, and the player up / down
 * arrows.
 *
 * @param pEngine  the UI engine (On Tour cUIState ctor pEngine)
 */
cFEStateLobbyMenu::cFEStateLobbyMenu(cUIEngine* pEngine) : cFEStateNet(pEngine, 0)
{
    mHashName = 0x3C;
    miFirstPlayer = 0;
    mpMenuPlayers = 0;
    mpMenuRoomMenus = 0;
    for (int i = 9; i >= 0; i--) {
        mpTextPlayer[i] = 0;
    }
    mpText3InRoom = 0;
    for (int j = 0; j < 4; j++) {
        mpChannelList[j] = 0;
        mpChannelPair[j] = 0;
        mpChannelArrow[j] = 0;
        mpChannelLock[j] = 0;
        miChannelRow[j] = 0;
    }
    mpPlayerUp = 0;
    mpPlayerDown = 0;
}
#endif

//100%
INCLUDE_ASM("fe/festatenetlobby", onCreateScreen__17cFEStateLobbyMenu);
#ifdef SKIP_ASM
/**
 * Opens the "231lobby_menu" screen and, once it exists, calls the state's virtual slot 28.
 */
void cFEStateLobbyMenu::onCreateScreen()
{
    cUIEngine* engine = mpEngine;
    cUIScreen* screen = (cUIScreen*)engine->addScreenByHashName(this, GetHashValue32("231lobby_menu"), 0);
    mpScreen = screen;
    if (screen != 0) {
        screen->playFrame(0, 0);
        blinkPendingHints();
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatenetlobby", publishPresence__17cFEStateLobbyMenu);
#ifdef SKIP_ASM
/**
 * Makes sure BuddyMan exists and is started, then sets the player's buddy presence for the lobby.
 *
 * Creates BuddyMan when missing (BuddyMan::createInstance), starts it when BuddyMan_isLoggedIn says it is not running (BuddyMan::reconnect),
 * disconnects the lobby (LobbyMan::disconnect) if BuddyMan is still missing, and calls BuddyMan::setPresence(BuddyMan, 1, 2, 0, 0, 0)
 * (presence status 1, LOCID 2, no extra strings). cFEStateLobbyMenu's virtual slot 32, called on the first
 * onGainTransition.
 */
void cFEStateLobbyMenu::publishPresence()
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
    BuddyMan_mBuddyMan->setPresence(1, 2, 0, 0, 0);
}
#endif

//100%
INCLUDE_ASM("fe/festatenetlobby", onGainTransition__17cFEStateLobbyMenub);
#ifdef SKIP_ASM
extern "C" void rebuildChannelLists__17cFEStateLobbyMenu(cFEStateLobbyMenu* self);
extern "C" void selectChannelRoom__17cFEStateLobbyMenuP8cUIThing(cFEStateLobbyMenu* self, cUIThing* id);
extern "C" void updatePlayerScrollArrows__17cFEStateLobbyMenu(cFEStateLobbyMenu*);


/**
 * Refreshes the lobby's channel lists and player list when the screen gains focus.
 *
 * On the first time it calls virtual slot 32 (cFEStateLobbyMenu::publishPresence), clears mbRoomChanged and refreshes the channel lists
 * (cFEStateLobbyMenu::rebuildChannelLists), the player arrows (cFEStateLobbyMenu::updatePlayerScrollArrows) and channel 0's pair (cFEStateLobbyMenu::selectChannelRoom). Otherwise, after a room
 * change, it refreshes the lists, clamps miSelectedRoom to the selected channel's row count, reselects it, the
 * channel in MenuRoomMenus and its pair, and the player list (cFEStateLobbyMenu::showChannelArrow).
 *
 * @param reset  nonzero on the first transition (On Tour bFirstTime)
 * @return always 0
 */
bool cFEStateLobbyMenu::onGainTransition(bool reset)
{
    if (reset != 0) {
        publishPresence();
        mbRoomChanged = 0;
        this->rebuildChannelLists();
        this->updatePlayerScrollArrows();
        this->selectChannelRoom(mpChannelPair[0]);
    } else if (mbRoomChanged != 0) {
        this->rebuildChannelLists();
        int cur = miSelectedChannel;
        if (cur < 4) {
            cUIListBox* list = mpChannelList[cur];
            int n = list->mNumEntries;
            if (miSelectedRoom >= n) {
                miSelectedRoom = n - 1;
            }
            list->setCurrentEntryByIndex((unsigned char)miSelectedRoom);
        }
        mpMenuRoomMenus->setSelectedByIndex(miSelectedChannel);
        this->selectChannelRoom(mpChannelPair[miSelectedChannel]);
        this->updatePlayerScrollArrows();
        showChannelArrow(mpChannelPair[miSelectedChannel]);
    }
    return false;
}
#endif

//100%
INCLUDE_ASM("fe/festatenetlobby", onUpdate__17cFEStateLobbyMenu);
#ifdef SKIP_ASM
/**
 * Runs one frame of the lobby screen: only the cFEStateNet update (cFEStateNet::onUpdate).
 */
void cFEStateLobbyMenu::onUpdate()
{
    cFEStateNet::onUpdate();
}
#endif

//100%
INCLUDE_ASM("fe/festatenetlobby", onWidgetCreate__17cFEStateLobbyMenuP8cUIThing);
#ifdef SKIP_ASM
struct cUIText;

/**
 * Binds the lobby screen's widgets as the screen creates them.
 *
 * By hash name: "MenuRoomMenus", "MenuPlayers" (input map 1, scrollable, attribute bit 0x80 cleared and bit 0 set),
 * "TextVoiceChannel" (shows "kT_231VoiceChannel"), "3inroom", "TextCreateRoom" (id 4), the four channel pairs
 * ("PairBeginner" ..; ids 0-3), arrows ("ArrowBeginner" ..; only the first shown), "player up" / "player down",
 * channel list boxes ("ListBoxBeginnerChannel" ..; attribute bit 0 cleared) and locks ("LockBeginner" ..; hidden).
 * Any other widget named "TextPlayer%d" (0-9) goes to mpTextPlayer[i] with id i. The id is the widget's mMiscData
 * (+0x18).
 *
 * @param obj  the widget being created (On Tour pWidget)
 */
void cFEStateLobbyMenu::onWidgetCreate(cUIThing* obj)
{
    char buf[16];
    int id = obj->mHashName;
    if (id == GetHashValue32("MenuRoomMenus")) {
        mpMenuRoomMenus = (cUIMenu*)obj;
    } else if (id == GetHashValue32("MenuPlayers")) {
        mpMenuPlayers = (cUIMenu*)obj;
        ((cUIMenu*)obj)->setInputMap(1);
        mpMenuPlayers->setFocus(1);
        mpMenuPlayers->setScrollableMenu(1);
        mpMenuPlayers->mAttr.mWrap = false;
        mpMenuPlayers->mAttr.mOrientation = cUIThing::kORIENTATION_VERTICAL;
    } else if (id == GetHashValue32("TextVoiceChannel")) {
        ((cUIText*)obj)->setUnicodeStringByID(GetHashValue32("kT_231VoiceChannel"));
    } else if (id == GetHashValue32("3inroom")) {
        mpText3InRoom = (cUIText*)obj;
    } else if (id == GetHashValue32("TextCreateRoom")) {
        mpTextCreateRoom = (cUIText*)obj;
        obj->mMiscData = 4;
    } else if (id == GetHashValue32("PairBeginner")) {
        mpChannelPair[0] = obj;
        obj->mMiscData = 0;
    } else if (id == GetHashValue32("PairVoice")) {
        mpChannelPair[1] = obj;
        obj->mMiscData = 1;
    } else if (id == GetHashValue32("PairAdvanced")) {
        mpChannelPair[2] = obj;
        obj->mMiscData = 2;
    } else if (id == GetHashValue32("PairExpert")) {
        mpChannelPair[3] = obj;
        obj->mMiscData = 3;
    } else if (id == GetHashValue32("ArrowBeginner")) {
        mpChannelArrow[0] = obj;
        obj->setVisible(1);
    } else if (id == GetHashValue32("ArrowVoice")) {
        mpChannelArrow[1] = obj;
        obj->setVisible(0);
    } else if (id == GetHashValue32("ArrowAdvanced")) {
        mpChannelArrow[2] = obj;
        obj->setVisible(0);
    } else if (id == GetHashValue32("ArrowElite")) {
        mpChannelArrow[3] = obj;
        obj->setVisible(0);
    } else if (id == GetHashValue32("player up")) {
        mpPlayerUp = obj;
    } else if (id == GetHashValue32("player down")) {
        mpPlayerDown = obj;
    } else if (id == GetHashValue32("ListBoxBeginnerChannel")) {
        mpChannelList[0] = (cUIListBox*)obj;
        obj->mAttr.mOrientation = cUIThing::kORIENTATION_HORIZONTAL;
    } else if (id == GetHashValue32("ListBoxVoiceChannel")) {
        mpChannelList[1] = (cUIListBox*)obj;
        obj->mAttr.mOrientation = cUIThing::kORIENTATION_HORIZONTAL;
    } else if (id == GetHashValue32("ListBoxAdvancedChannel")) {
        mpChannelList[2] = (cUIListBox*)obj;
        obj->mAttr.mOrientation = cUIThing::kORIENTATION_HORIZONTAL;
    } else if (id == GetHashValue32("ListBoxExpertChannel")) {
        mpChannelList[3] = (cUIListBox*)obj;
        obj->mAttr.mOrientation = cUIThing::kORIENTATION_HORIZONTAL;
    } else if (id == GetHashValue32("LockBeginner")) {
        mpChannelLock[0] = obj;
        obj->setVisible(0);
    } else if (id == GetHashValue32("LockVoice")) {
        mpChannelLock[1] = obj;
        obj->setVisible(0);
    } else if (id == GetHashValue32("LockAdvanced")) {
        mpChannelLock[2] = obj;
        obj->setVisible(0);
    } else if (id == GetHashValue32("LockElite")) {
        mpChannelLock[3] = obj;
        obj->setVisible(0);
    } else {
        void** playerTextSlot = (void**)(&mpTextPlayer[0]);
        int i;
        for (i = 0; ; playerTextSlot++, i++) {
            if (i >= 10) {
                return;
            }
            sprintf(buf, "TextPlayer%d", i);
            if (id == GetHashValue32(buf)) {
                break;
            }
        }
        *playerTextSlot = obj;
        obj->mMiscData = i;
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatenetlobby", onWidgetEvent__17cFEStateLobbyMenuP8cUIThingUi);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).

/**
 * Handles the lobby's widget events: room selection, create room, entering a room, channel changes and back.
 *
 * kONCHANGE on channel list i stores its row in miChannelRow[i], resets miFirstPlayer, makes the row's id miRoomId,
 * shows lock i from LobbyMan::isRoomLocked(LobbyMan, id) and asks LobbyMan for the room (LobbyMan::peekRoom). kONNEXT
 * on "TextCreateRoom" pushes a cFEStateNetCreateRoomPopup (id 0x823); on channel pair i it enters that list's selected
 * room (cFEStateLobbyMenu::joinRoomById) when its id is not -1. kONPREV returns to cFEStateOnlineMainMenu; kONOPTION sets mbRoomChanged
 * with the RoomMenus channel (its selected item's mMiscData) and that channel list's row; kONMISC calls cFEStateNet::openMessenger
 * unless mAttrState bits 1-2 are set; kONKEYBOARDEND cFEStateLobbyMenu::handleKeyboardText; the rest go to the cFEStateNet handler.
 *
 * @param pWidget  the widget (On Tour pWidget)
 * @param msg  the widget event (On Tour Event)
 */
void cFEStateLobbyMenu::onWidgetEvent(cUIThing* pWidget, unsigned int msg)
{
    switch (msg) {
    case cUIState::kONCHANGE:
        for (int i = 0; i < 4; i++) {
            if (pWidget == mpChannelList[i]) {
                miChannelRow[i] = ((cUIListBox*)pWidget)->mCurrentEntry;
                miFirstPlayer = 0;
                int id = ((cUIListBox*)pWidget)->getCurrentEntryData();
                miRoomId = id;
                int lockState = LobbyMan_mLobbyMan->isRoomLocked(id);
                cUIThing* lockIcon = mpChannelLock[i];
                lockIcon->setVisible(lockState);
                LobbyMan_mLobbyMan->peekRoom(miRoomId);
                return;
            }
        }
        break;
    case cUIState::kONNEXT: {
        cUIListBox* item = 0;
        if (pWidget == mpTextCreateRoom) {
            cFEStateNetCreateRoomPopup* popup = new ("cFEStateNetCreateRoomPopup", 0, 0)
                    cFEStateNetCreateRoomPopup(mpEngine, this);
            popup->miMiscData = 2083;
            mpScreen->mpState->mpEngine->mStateStack.pushPopup(popup);
        }
        for (int i = 0; i < 4; i++) {
            if (pWidget == mpChannelPair[i]) {
                item = mpChannelList[i];
                break;
            }
        }
        if (item == 0) {
            break;
        }
        if (item->getCurrentEntryData() == -1) {
            break;
        }
        joinRoomById(item->getCurrentEntryData(), 0);
        break;
    }
    case cUIState::kONPREV:
        pushState(new ("cFEStateOnlineMainMenu", 0, 0) cFEStateOnlineMainMenu(mpEngine));
        break;
    case cUIState::kONOPTION: {
        mbRoomChanged = 1;
        int n = mpMenuRoomMenus->mpSelected->mMiscData;
        miSelectedChannel = n;
        if (n < 4) {
            miSelectedRoom = mpChannelList[n]->mCurrentEntry;
        }
        cFEStateNet::onWidgetEvent(pWidget, msg);
        break;
    }
    case cUIState::kONMISC:
        if ((mAttrState & 6) == 0) {
            this->openMessenger();
        }
        break;
    case cUIState::kONKEYBOARDEND:
        handleKeyboardText();
        break;
    default:
        cFEStateNet::onWidgetEvent(pWidget, msg);
        break;
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatenetlobby", handleKeyboardText__17cFEStateLobbyMenu);
#ifdef SKIP_ASM
extern "C" void joinRoomByName__17cFEStateLobbyMenuPCcPv(cFEStateLobbyMenu* self, const char* a1, void* a2);

/**
 * Enters the pending password-protected room once the password keyboard closes.
 *
 * Acts only when the keyboard popup's miMiscData (mpKeyboard + 0x18) is 8, the id cFEStateLobbyMenu::onRoomPasswordPopupEvent opens it with: then
 * calls cFEStateLobbyMenu::joinRoomByName with mszRoomName and the typed text (mpKeyboard + 0x74). cFEStateLobbyMenu::onWidgetEvent calls it
 * on event 13 (keyboard done).
 */
void cFEStateLobbyMenu::handleKeyboardText()
{
    cKeyboardPopup* keyboard = mpKeyboard;
    if (keyboard->miMiscData == 8) {
        joinRoomByName(mszRoomName.Str, keyboard->mszEditString);
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatenetlobby", joinRoomById__17cFEStateLobbyMenuiPCc);
#ifdef SKIP_ASM
/**
 * Shows the "entering room" popup and asks the lobby server to join a room by id.
 *
 * The buttonless popup says "kT_POPUP231EnteringRoom" (miMiscData 0x829, mbReceivePrev 0). With no password (@p str
 * null or empty) it clears mbRoomHasPassword and calls LobbyMan::joinRoomAt(LobbyMan, roomId, 0); otherwise it sets
 * mbRoomHasPassword and passes the password. mszRoomName is then set to the room's name from LobbyMan::getRoomNameAt.
 *
 * @param roomId  the room's id in LobbyMan's room list
 * @param str  the room password, or null / empty for none
 */
void cFEStateLobbyMenu::joinRoomById(int roomId, const char* str)
{
    cScreenPopup* popup = (cScreenPopup*)this->createPopup();
    popup->info.meType = 0;
    popup->info.mtMessage.ui = GetHashValue32("kT_POPUP231EnteringRoom");
    popup->info.mbReceivePrev = 0;
    popup->info.mtMessage.eType = 3;
    popup->info.miMiscData = 2089;
    this->showPopup(popup);
    if (str == 0 || strlen(str) == 0) {
        mbRoomHasPassword = 0;
        LobbyMan_mLobbyMan->joinRoomAt(roomId, 0);
    } else {
        mbRoomHasPassword = 1;
        LobbyMan_mLobbyMan->joinRoomAt(roomId, str);
    }
    cBXString* roomName = &mszRoomName;
    cBXString_operatorE1(roomName, LobbyMan_mLobbyMan->getRoomNameAt(roomId));
}
#endif

//100%
INCLUDE_ASM("fe/festatenetlobby", joinRoomByName__17cFEStateLobbyMenuPCcPv);
#ifdef SKIP_ASM
/**
 * Shows the "entering room" popup and asks the lobby server to join a room by name.
 *
 * Like cFEStateLobbyMenu::joinRoomById, but the room is given by name: LobbyMan::joinRoom(LobbyMan, name, password or 0), with
 * mbRoomHasPassword set when a non-empty password is passed. mszRoomName is set to the name.
 *
 * @param roomName  the room's name
 * @param password  the room password, or null / empty for none
 */
void cFEStateLobbyMenu::joinRoomByName(const char* roomName, void* password)
{
    cScreenPopup* popup = (cScreenPopup*)this->createPopup();
    popup->info.meType = 0;
    popup->info.mtMessage.ui = GetHashValue32("kT_POPUP231EnteringRoom");
    popup->info.mbReceivePrev = 0;
    popup->info.mtMessage.eType = 3;
    popup->info.miMiscData = 2089;
    this->showPopup(popup);
    if (password == 0 || strlen((const char*)password) == 0) {
        mbRoomHasPassword = 0;
        LobbyMan_mLobbyMan->joinRoom(roomName, 0);
    } else {
        mbRoomHasPassword = 1;
        LobbyMan_mLobbyMan->joinRoom(roomName, (const char*)password);
    }
    cBXString_operatorE1(&mszRoomName, roomName);
}
#endif

//100%
INCLUDE_ASM("fe/festatenetlobby", createRoom__17cFEStateLobbyMenuPCcPcT1);
#ifdef SKIP_ASM
extern "C" void createRoom__8LobbyManiiPCc(void* self, char* a1, const char* a2, const char* a3);

/**
 * Asks the lobby server to create a room, or reports that the room name is empty.
 *
 * An empty name shows "kT_POPUP231UniqueRoom" with one "kT_BTNOK" option (miMiscData 0x824). Otherwise a buttonless
 * "kT_POPUP231SubmittingCreateRoom" popup (miMiscData 0x828, mbReceivePrev 0) is shown and LobbyMan::createRoom sends the
 * 'room' request with the channel name, the room name and the password (0 when empty). Called by cFEStateLobbyMenu::onCreateRoomPopupEvent with the
 * create-room popup's mszRoomName, mszChannelName and mszPassword.
 *
 * @param namePtr  the room name
 * @param channelName  the channel name, passed to LobbyMan::createRoom first
 * @param extraPtr  the password; empty means none
 */
void cFEStateLobbyMenu::createRoom(const char* namePtr, char* channelName, const char* extraPtr)
{
    const char* name = namePtr;
    const char* extra = extraPtr;
    if (strlen(name) == 0) {
        cScreenPopup* popup = (cScreenPopup*)this->createPopup();
        cPopupInfo* sub = &popup->info;
        popup->info.meType = 1;
        popup->info.mtMessage.ui = GetHashValue32("kT_POPUP231UniqueRoom");
        popup->info.mtMessage.eType = 3;
        sub->setPopupOptionNames2(0, GetHashValue32("kT_BTNOK"));
        popup->info.miMiscData = 2084;
        this->showPopup(popup);
    } else {
        cScreenPopup* popup = (cScreenPopup*)this->createPopup();
        popup->info.meType = 0;
        popup->info.mtMessage.ui = GetHashValue32("kT_POPUP231SubmittingCreateRoom");
        popup->info.mtMessage.eType = 3;
        popup->info.miMiscData = 2088;
        popup->info.mbReceivePrev = 0;
        this->showPopup(popup);
        LobbyMan* lobbyMan = LobbyMan_mLobbyMan;
        createRoom__8LobbyManiiPCc(lobbyMan, channelName, name, (int)strlen(extra) != 0 ? extra : 0);
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatenetlobby", onNetEvent__17cFEStateLobbyMenuiPv);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
extern "C" const char* getCurrentAsciiText__10cUIListBox(void* a);
extern "C" void handleErrorEvent__17cFEStateLobbyMenuiPv(cFEStateLobbyMenu* self, int a1, void* a2);

/**
 * Handles the lobby events of the lobby menu (cFEStateLobbyMenu's vtable slot 31).
 *
 * 0xE0 calls cFEStateLobbyMenu::redrawPlayerList with miRoomId. 0xDF sets miSelectedChannel from the selected row of mpMenuRoomMenus and, for
 * a channel below 4, copies that channel list's current text into mszChannelName, then refreshes the lists
 * (cFEStateLobbyMenu::rebuildChannelLists, cFEStateLobbyMenu::restoreChannelSelections). 0xDC and 0xE4 switch to a new cFEStateChatRoom (cMemMan_alloc 0x73C, cFEStateNet::pushState).
 * kNetEvent_Error (a lobby error reply) goes to cFEStateLobbyMenu::handleErrorEvent. Any other id returns cFEStateNet::onNetEvent's result.
 *
 * @param msgId  the net event id
 * @param data  the event's message
 * @return 0 for the handled ids, else cFEStateNet::onNetEvent's result
 */
int cFEStateLobbyMenu::onNetEvent(int msgId, void* data)
{
    switch (msgId) {
    case 0xE0:
        redrawPlayerList(miRoomId);
        break;
    case kNetEvent_RoomListUpdate: {
        int n = mpMenuRoomMenus->mpSelected->mMiscData;
        miSelectedChannel = n;
        if (n < 4) {
            cBXString_operatorE1(&mszChannelName, getCurrentAsciiText__10cUIListBox(mpChannelList[n]));
        }
        rebuildChannelLists();
        restoreChannelSelections();
        break;
    }
    case kNetEvent_RoomSelected: case 228:
        pushState(new ("cFEStateChatRoom", 0, 0) cFEStateChatRoom(mpEngine));
        break;
    case kNetEvent_Error:
        handleErrorEvent(msgId, data);
        break;
    default:
        return cFEStateNet::onNetEvent(msgId, data);
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("fe/festatenetlobby", handleErrorEvent__17cFEStateLobbyMenuiPv);
#ifdef SKIP_ASM
extern "C" void handleCreateRoomError__17cFEStateLobbyMenuPv(cFEStateLobbyMenu* self, void* a2);
extern "C" void handleJoinRoomError__17cFEStateLobbyMenuPv(cFEStateLobbyMenu* self, void* a2);

/**
 * Routes a lobby error reply (event 258) by the popup that is waiting for it.
 *
 * When mAttrState has bit 1 or 2 set and the open popup's miMiscData is 0x828 (creating a room) it calls cFEStateLobbyMenu::handleCreateRoomError;
 * for 0x829 (entering a room) cFEStateLobbyMenu::handleJoinRoomError. In every other case the event goes to cFEStateNet::onNetEvent.
 *
 * @param msgId  the net event id (258)
 * @param data  the error message
 */
void cFEStateLobbyMenu::handleErrorEvent(int msgId, void* data)
{
    if (mAttrState & 6) {
        switch (mpPopup->miMiscData) {
        case 2088:
            handleCreateRoomError(data);
            break;
        case 2089:
            handleJoinRoomError(data);
            break;
        default:
            cFEStateNet::onNetEvent(msgId, data);
            break;
        }
    } else {
        cFEStateNet::onNetEvent(msgId, data);
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatenetlobby", handleJoinRoomError__17cFEStateLobbyMenuPv);
#ifdef SKIP_ASM
/**
 * Handles the lobby's refusal to let the player into a room.
 *
 * Status 'full' or 'urom' shows "kT_POPUP231InvalidRoom" with one "kT_BTNOK" option (miMiscData 0x82B). Status 'pass'
 * (a password is needed), when none was given (mbRoomHasPassword 0), formats the localised "kT_POPUP231RoomPassword"
 * with mszRoomName into mustrPopupText (sprintf1; the string comes from SSXApp->FELocale's virtual slot 4) and shows it
 * as a unicode message with the options "kT_POPUP231EnterPassword" and "kT_BTNCancel" (miMiscData 0x82A). Every other
 * case, including a wrong password, goes to cFEStateNet::onNetEvent.
 *
 * @param msgPtr  the error event (an online_ErrorEvent)
 */
void cFEStateLobbyMenu::handleJoinRoomError(void* msgPtr)
{
    online_ErrorEvent* msg = (online_ErrorEvent*)msgPtr;
    switch ((unsigned int)msg->mError) {
    case kLobbyErr_full:
    case kLobbyErr_urom: {
        cScreenPopup* popup = (cScreenPopup*)this->createPopup();
        popup->info.meType = 1;
        cPopupInfo* sub = &popup->info;
        popup->info.mtMessage.ui = GetHashValue32("kT_POPUP231InvalidRoom");
        popup->info.mtMessage.eType = 3;
        sub->setPopupOptionNames2(0, GetHashValue32("kT_BTNOK"));
        popup->info.miMiscData = 2091;
        this->showPopup(popup);
        break;
    }
    case kLobbyErr_pass:
        if (mbRoomHasPassword == 0) {
            char* buf = (char*)&mustrPopupText;
            char* name = mszRoomName.Str;
            cFELocale* obj = SSXApp->FELocale;
            sprintf1(buf, obj->getStringByHash(GetHashValue32("kT_POPUP231RoomPassword")), name);
            cScreenPopup* popup = (cScreenPopup*)this->createPopup();
            popup->info.mtMessage.pustr = (const unsigned short*)buf;
            popup->info.meType = 2;
            popup->info.mtMessage.eType = 1;
            cPopupInfo* sub = &popup->info;
            sub->setPopupOptionNames2(0, GetHashValue32("kT_POPUP231EnterPassword"));
            sub->setPopupOptionNames2(1, GetHashValue32("kT_BTNCancel"));
            popup->info.miMiscData = 2090;
            this->showPopup(popup);
        } else {
            cFEStateNet::onNetEvent(msg->mType, msg);
        }
        break;
    default:
        cFEStateNet::onNetEvent(msg->mType, msg);
        break;
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatenetlobby", handleCreateRoomError__17cFEStateLobbyMenuPv);
#ifdef SKIP_ASM
/**
 * Handles the lobby's refusal to create a room.
 *
 * Status 'full' shows "kT_POPUP231MaxRooms" (miMiscData 0x825), 'dupl' "kT_POPUP231AlreadyExists" (0x826) and 'filt'
 * "kT_POPUPCMNProfanityRoom" (0x827), each with one "kT_BTNOK" option. Other codes go to cFEStateNet::onNetEvent.
 *
 * @param msgPtr  the error message (status code at +8)
 */
void cFEStateLobbyMenu::handleCreateRoomError(void* msgPtr)
{
    online_ErrorEvent* msg = (online_ErrorEvent*)((void*)msgPtr);
    switch ((unsigned int)msg->mError) {
    case kLobbyErr_full:
        {
            cScreenPopup* popup = (cScreenPopup*)this->createPopup();
            popup->info.meType = 1;
            cPopupInfo* sub = &popup->info;
            popup->info.mtMessage.ui = GetHashValue32("kT_POPUP231MaxRooms");
            popup->info.mtMessage.eType = 3;
            sub->setPopupOptionNames2(0, GetHashValue32("kT_BTNOK"));
            popup->info.miMiscData = 2085;
            this->showPopup(popup);
        }
        break;
    case kLobbyErr_dupl:
        {
            cScreenPopup* popup = (cScreenPopup*)this->createPopup();
            popup->info.meType = 1;
            cPopupInfo* sub = &popup->info;
            popup->info.mtMessage.ui = GetHashValue32("kT_POPUP231AlreadyExists");
            popup->info.mtMessage.eType = 3;
            sub->setPopupOptionNames2(0, GetHashValue32("kT_BTNOK"));
            popup->info.miMiscData = 2086;
            this->showPopup(popup);
        }
        break;
    case kLobbyErr_filt:
        {
            cScreenPopup* popup = (cScreenPopup*)this->createPopup();
            popup->info.meType = 1;
            cPopupInfo* sub = &popup->info;
            popup->info.mtMessage.ui = GetHashValue32("kT_POPUPCMNProfanityRoom");
            popup->info.mtMessage.eType = 3;
            sub->setPopupOptionNames2(0, GetHashValue32("kT_BTNOK"));
            popup->info.miMiscData = 2087;
            this->showPopup(popup);
        }
        break;
    default:
        cFEStateNet::onNetEvent(msg->mType, msg);
        break;
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatenetlobby", onWidgetMenu__17cFEStateLobbyMenuP7cUIMenuUiUi);
#ifdef SKIP_ASM
/**
 * Handles the lobby's menu events: a channel change in MenuRoomMenus and scrolling in MenuPlayers.
 *
 * kSCROLLCHANGE on MenuRoomMenus refreshes the player list and pair for its selected item (+0xA0) (cFEStateLobbyMenu::showChannelArrow,
 * cFEStateLobbyMenu::selectChannelRoom); kSCROLLUPDATE on MenuPlayers stores @p index as miFirstPlayer and redraws the players of miRoomId
 * (cFEStateLobbyMenu::redrawPlayerList).
 *
 * @param obj  the menu (On Tour pMenu)
 * @param msg  the menu event (On Tour Event)
 * @param index  the menu's new index (On Tour index): the first player row shown
 * @return always 0x101
 */
int cFEStateLobbyMenu::onWidgetMenu(cUIMenu* obj, unsigned int msg, unsigned int index)
{
    if (((void*)obj) == (void*)mpMenuRoomMenus) {
        if (msg == cUIMenu::kSCROLLCHANGE) {
            showChannelArrow(obj->mpSelected);
            this->selectChannelRoom(obj->mpSelected);
            return 257;
        }
        return 257;
    }
    if (((void*)obj) == (void*)mpMenuPlayers) {
        if (msg == cUIMenu::kSCROLLUPDATE) {
            miFirstPlayer = index;
            redrawPlayerList(miRoomId);
            return 257;
        }
    }
    return 257;
}
#endif

//100%
INCLUDE_ASM("fe/festatenetlobby", cFEStateLobbyMenu_onWidgetPair);
#ifdef SKIP_ASM
#include "fakematch.h"

struct sListBox_BDCA0 {
    char pad0[0x318];
    unsigned char f318;
};

struct sState_BDCA0 {
    char pad0[0x708];
    sListBox_BDCA0* boxes[4];   // 0x708
    int ids[4];                 // 0x718
};

/**
 * Answers a pair widget's event on the lobby screen: always 0x101.
 *
 * For event 0 it looks for @p id among mpChannelPair[4] and reads that channel list's row count (+0x318) without
 * using it (a dead read kept by the FAKEMATCH spelling).
 *
 * @param self_  the lobby screen state (this)
 * @param id  the pair widget, as an int (On Tour pPair)
 * @param msg  the pair event (On Tour Event)
 * @return always 0x101
 */
// FAKEMATCH: do-while(0) wrapper around the if/else, per-function volatile view of the dead boxes[i]->f318 read, and
// FM_BARRIER() after it (the wrapper keeps loop.c from moving the found arm out of the loop, so jump2 cross-jumps the
// msg==1 return into it); plain form 42.05%.
// Byte-identical and behaves like the plain form; replace it when an honest spelling matches.
extern "C" int cFEStateLobbyMenu_onWidgetPair(cFEStateLobbyMenu* self_, int id, int msg)
{
#if RETAIL_VTABLES
    sState_BDCA0* self = (sState_BDCA0*)self_;
    do {
        if (msg != 1) {
            if (msg == 0) {
                for (int i = 0; i < 4; i++) {
                    if (id == self->ids[i]) {
                        *(volatile unsigned char*)&self->boxes[i]->f318;
                        FM_BARRIER();
                        return 257;
                    }
                }
            }
        } else {
            return 257;
        }
    } while (0);
    return 257;
#else
    // Every path answers 0x101; the PS2 side's only other effect is the dead read of the matching channel list's
    // mNumEntries (mpChannelPair[i] == id selects mpChannelList[i]).
    return 257;
#endif /* RETAIL_VTABLES */
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("fe/festatenetlobby", onCreateRoomPopupEvent__17cFEStateLobbyMenuP26cFEStateNetCreateRoomPopupi);
#ifdef SKIP_ASM
/**
 * Popup handler for the 0x823 popup (cFEStateNetCreateRoomPopup): on done, creates the room it describes.
 *
 * Always runs the default handler cFEStateNet::onPopupEvent; on kONSCREENPOPUPOPTION0 it then calls cFEStateLobbyMenu::createRoom with
 * the popup's mszRoomName, mszChannelName and mszPassword (+0x6DC, +0x6E0, +0x6E4).
 *
 * @param popup  the create-room popup
 * @param event  the popup event
 */
void cFEStateLobbyMenu::onCreateRoomPopupEvent(cFEStateNetCreateRoomPopup* popup, int event)
{
    if (event == cUIState::kONSCREENPOPUPOPTION0) {
        cFEStateNet::onPopupEvent(popup, event);
        createRoom(popup->mszRoomName.Str, popup->mszChannelName.Str, popup->mszPassword.Str);
    } else {
        cFEStateNet::onPopupEvent(popup, event);
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatenetlobby", onRoomPasswordPopupEvent__17cFEStateLobbyMenuP8cUIStatei);
#ifdef SKIP_ASM
/**
 * Popup handler for the 0x82A popup (room needs a password): on "enter password" opens the keyboard for it.
 *
 * On kONSCREENPOPUPOPTION0 it runs cFEStateNet::onPopupEvent and opens the keyboard (cFEStateNet::openKeyboardWithLabelID) titled
 * "kT_POPUP231EnterPassword", starting empty, keyboard id 8, at most 63 characters, with key 53 excluded from both key
 * sets (cKeyboardPopup::setIncludeKey). cFEStateLobbyMenu::handleKeyboardText picks up the result. Other events only
 * run
 * cFEStateNet::onPopupEvent.
 *
 * @param popup  the popup that sent the event
 * @param event  the popup event
 */
void cFEStateLobbyMenu::onRoomPasswordPopupEvent(cUIState* popup, int event)
{
    if (event == cUIState::kONSCREENPOPUPOPTION0) {
        cFEStateNet::onPopupEvent(popup, cUIState::kONSCREENPOPUPOPTION0);
        this->openKeyboardWithLabelID(0, GetHashValue32("kT_POPUP231EnterPassword"), "", 0, 8, 0x3F);
        mpKeyboard->setIncludeKey(53, 0, eKeyStateType_Both);
    } else {
        cFEStateNet::onPopupEvent(popup, event);
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("fe/festatenetlobby", onPopupEvent__17cFEStateLobbyMenuP8cUIStateUi);
#ifdef SKIP_ASM
/**
 * Hands a popup's event on the lobby screen to the handler for that popup's message id.
 *
 * The id is the popup's miMiscData (+0x18): 0x823 (the create-room popup) cFEStateLobbyMenu::onCreateRoomPopupEvent, 0x82A cFEStateLobbyMenu::onRoomPasswordPopupEvent; any
 * other the cFEStateNet handler (cFEStateNet::onPopupEvent).
 *
 * @param pPopup  the popup state that sent the event (On Tour pPopup)
 * @param Event  the popup event (On Tour Event)
 */
void cFEStateLobbyMenu::onPopupEvent(cUIState*pPopup, unsigned int Event)
{
    switch (pPopup->miMiscData) {
    case 2083:
        this->onCreateRoomPopupEvent((cFEStateNetCreateRoomPopup*)pPopup, Event);
        break;
    case 2090:
        this->onRoomPasswordPopupEvent(pPopup, Event);
        break;
    default:
        cFEStateNet::onPopupEvent(pPopup, Event);
        break;
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatenetlobby", fillHelpPopup__17cFEStateLobbyMenuP20cFEStateNetHelpPopup);
#ifdef SKIP_ASM
/**
 * Fills the help popup for the lobby screen (cFEStateLobbyMenu's vtable slot 25).
 *
 * Sets 6 help options (cFEStateNetHelpPopup::setNumHelpOptions), the title "kT_HELP231MainLobby" (muiScreenName), one description line
 * "kT_HELP231LobbyMessage" (cFEStateNetHelpPopup::setDescription) and the options "kT_HELPCmnChangeHighlight" (icon 3),
 * "kT_HELPCmnToggleHighlight" (4), "kT_HELP231ScrollUserList" (8), "kT_HELP231EnterRoom" (0), "kT_BTNEAMessenger" (2)
 * and "kT_HELPCmnPrevious" (1) via cFEStateNetHelpPopup::setOption.
 *
 * @param popup  the help popup to fill
 */
void cFEStateLobbyMenu::fillHelpPopup(cFEStateNetHelpPopup* popup)
{
    popup->setNumHelpOptions(6);
    popup->muiScreenName = GetHashValue32("kT_HELP231MainLobby");
    popup->setDescription(0, GetHashValue32("kT_HELP231LobbyMessage"));
    popup->setOption(0, GetHashValue32("kT_HELPCmnChangeHighlight"), 3);
    popup->setOption(1, GetHashValue32("kT_HELPCmnToggleHighlight"), 4);
    popup->setOption(2, GetHashValue32("kT_HELP231ScrollUserList"), 8);
    popup->setOption(3, GetHashValue32("kT_HELP231EnterRoom"), 0);
    popup->setOption(4, GetHashValue32("kT_BTNEAMessenger"), 2);
    popup->setOption(5, GetHashValue32("kT_HELPCmnPrevious"), 1);
}
#endif

//100%
INCLUDE_ASM("fe/festatenetlobby", showChannelArrow__17cFEStateLobbyMenuP8cUIThing);
#ifdef SKIP_ASM
extern "C" void hideChannelArrows__17cFEStateLobbyMenu(cFEStateLobbyMenu* self);

/**
 * Shows the arrow of the channel whose pair widget matches @p id, after hiding all four.
 *
 * Calls cFEStateLobbyMenu::hideChannelArrows to hide the arrows, then finds @p id among the four channel pair widgets (mpChannelPair, +0x718)
 * and calls that channel's arrow (mpChannelArrow, +0x730) virtual slot 9 with 1.
 *
 * @param pair  a channel pair widget, as stored in mpChannelPair
 */
void cFEStateLobbyMenu::showChannelArrow(cUIThing* pair)
{
    hideChannelArrows();
    for (int i = 0; i < 4; i++) {
        if (pair == mpChannelPair[i]) {
            mpChannelArrow[i]->setVisible(1);
            return;
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatenetlobby", hideChannelArrows__17cFEStateLobbyMenu);
#ifdef SKIP_ASM
/**
 * Hides the four channel arrows: calls setVisible (virtual slot 9) with 0 on each mpChannelArrow widget.
 */
void cFEStateLobbyMenu::hideChannelArrows()
{
    int i;
    for (i = 0; i < 4; i++) {
        mpChannelArrow[i]->setVisible(0);
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatenetlobby", restoreChannelSelections__17cFEStateLobbyMenu);
#ifdef SKIP_ASM
/**
 * Re-applies each channel list's remembered selection, clamped to the list's length.
 *
 * For each of the four mpChannelList boxes, miChannelRow[i] is lowered to count - 1 when it is past the end (count is
 * the box's entry count byte at +0x318); when the box has entries, that row is made current. With an empty list the
 * unsigned row becomes 0xFFFFFFFF.
 */
void cFEStateLobbyMenu::restoreChannelSelections()
{
    for (unsigned int i = 0; i < 4; i++) {
        if (miChannelRow[i] >= mpChannelList[i]->mNumEntries) {
            miChannelRow[i] = mpChannelList[i]->mNumEntries - 1;
        }
        if (mpChannelList[i]->mNumEntries != 0) {
            mpChannelList[i]->setCurrentEntryByIndex((unsigned char)miChannelRow[i]);
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatenetlobby", rebuildChannelLists__17cFEStateLobbyMenu);
#ifdef SKIP_ASM
// PORT: the data argument is an unsigned/handle value here (-1 as 0xFFFFFFFF)
extern "C" int cUIListBox_addEntryByStringID_u(void* box, int id, unsigned int a2) __asm__("addEntryByStringID__10cUIListBoxUiPv");

/**
 * Rebuilds the four channel room lists from LobbyMan's room list.
 *
 * Clears the four mpChannelList boxes (cUIListBox::deleteAllEntries). For each of LobbyMan's rooms (count LobbyMan::getnumrooms, name
 * LobbyMan::getRoomNameAt) the name is split at its last '.': the part before it picks the channel by comparing
 * (strcmp) with cFEStateLobbyMenu::beginnerChannelName (list 0, beginner), cFEStateLobbyMenu::intermediateChannelName
 * (1, voice), cFEStateLobbyMenu::advancedChannelName (2, advanced) and cFEStateLobbyMenu::eliteChannelName (3, expert);
 * rooms matching none are skipped. The part after the dot is added to that list with the room index as data, and the
 * list's virtual slot 8 is called with 0. A channel with no rooms gets one "kT_231NoAvailableRooms" entry (data -1)
 * and slot 8 with 1. Finally cFEStateLobbyMenu::restoreChannelSelections restores the selections. Likely bug (retail
 * too): the per-channel counters are never initialised, and the "first room of the channel" test that sets the
 * channel's lock icon (mpChannelLock slot 9 with LobbyMan::isRoomLocked's result) runs after the increment, so both it
 * and the "no rooms" test depend on stack garbage.
 */
void cFEStateLobbyMenu::rebuildChannelLists()
{
    LobbyMan* mgr = LobbyMan_mLobbyMan;
    cUIThing** lists = (cUIThing**)(&mpChannelList[0]);
    int n = mgr->getnumrooms();
    cBXString name;
    cBXString base;
    cBXString ext;
    int counts[4];
    for (int k = 0; k < 4; k++) {
        ((cUIListBox*)lists[k])->deleteAllEntries();
    }
    for (int i = 0; i < n; i++) {
        name = mgr->getRoomNameAt(i);
        int dot = name.find('.', 0);
        base = name.left(dot);
        int len = name.getData()->DataLength - 1;
        ext = name.right(len - dot);
        cUIListBox* list;
        int type;
        if (strcmp(base.Str, cFEStateLobbyMenu::beginnerChannelName) == 0) {
            type = 0;
            list = mpChannelList[0];
            counts[0]++;
        } else if (strcmp(base.Str, cFEStateLobbyMenu::intermediateChannelName) == 0) {
            type = 1;
            list = mpChannelList[1];
            counts[1]++;
        } else if (strcmp(base.Str, cFEStateLobbyMenu::advancedChannelName) == 0) {
            type = 2;
            list = mpChannelList[2];
            counts[2]++;
        } else if (strcmp(base.Str, cFEStateLobbyMenu::eliteChannelName) == 0) {
            type = 3;
            list = mpChannelList[3];
            counts[3]++;
        } else {
            continue;
        }
        if (counts[type] == 0) {
            int on = LobbyMan_mLobbyMan->isRoomLocked(i);
            mpChannelLock[type]->setVisible(on);
        }
        list->addEntryByAsciiString(ext.Str, i);
        list->setStatic(0);
    }
    for (int k = 0; k < 4; k++) {
        if (counts[k] == 0) {
            cUIListBox_addEntryByStringID_u(lists[k], GetHashValue32("kT_231NoAvailableRooms"), 0xFFFFFFFF);
            lists[k]->setStatic(1);
        }
    }
    restoreChannelSelections();
}
#endif

//100%
INCLUDE_ASM("fe/festatenetlobby", selectChannelRoom__17cFEStateLobbyMenuP8cUIThing);
#ifdef SKIP_ASM
/**
 * Selects the room of the channel whose pair widget matches @p id and shows its players.
 *
 * For the matching channel with a non-empty list it reads the current entry's data (the room index), calls the
 * channel's lock icon (mpChannelLock) setVisible (slot 9) with LobbyMan::isRoomLocked for that room; every other channel's lock
 * icon gets setVisible(0). With a room found it stores it in miRoomId, zeroes miFirstPlayer, redraws the player list
 * (cFEStateLobbyMenu::redrawPlayerList) and selects the room in LobbyMan (LobbyMan::peekRoom). Without one it writes the localised
 * "kT_231PlayersInRoom" (formatted with 0) into mpText3InRoom and passes -1 to both.
 *
 * @param id  a channel pair widget, as stored in mpChannelPair
 */
void cFEStateLobbyMenu::selectChannelRoom(cUIThing* id)
{
    int sel = -1;
    int i;
    for (i = 0; i < 4; i++) {
        if (id == mpChannelPair[i]) {
            cUIListBox* box = mpChannelList[i];
            if (box->mNumEntries != 0) {
                sel = box->getCurrentEntryData();
                int on = LobbyMan_mLobbyMan->isRoomLocked(sel);
                mpChannelLock[i]->setVisible(on);
            }
        } else {
            mpChannelLock[i]->setVisible(0);
        }
    }
    if (sel != -1) {
        miRoomId = sel;
        miFirstPlayer = 0;
        redrawPlayerList(sel);
        LobbyMan_mLobbyMan->peekRoom(sel);
    } else {
        char buf[80];
        cFELocale* feLocale = SSXApp->FELocale;
        sprintf1(buf, feLocale->getStringByHash(GetHashValue32("kT_231PlayersInRoom")), 0);
        mpText3InRoom->setUnicodeString((const unsigned short*)buf);
        redrawPlayerList(-1);
        LobbyMan_mLobbyMan->peekRoom(-1);
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatenetlobby", redrawPlayerList__17cFEStateLobbyMenui);
#ifdef SKIP_ASM
/**
 * Redraws the lobby's player list and its scroll arrows: cFEStateLobbyMenu::fillPlayerRows then
 * cFEStateLobbyMenu::updatePlayerScrollArrows.
 *
 * @param room  the room index, or -1 for none
 */
void cFEStateLobbyMenu::redrawPlayerList(int room)
{
    fillPlayerRows(room);
    updatePlayerScrollArrows();
}
#endif

//100%
INCLUDE_ASM("fe/festatenetlobby", fillPlayerRows__17cFEStateLobbyMenui);
#ifdef SKIP_ASM
static inline unsigned short* Loc1BE540(char* name)
{
    cFELocale* obj = SSXApp->FELocale;
    return obj->getStringByHash(GetHashValue32(name));
}


/**
 * Fills the ten player rows of the lobby with the players of the selected room, from miFirstPlayer on.
 *
 * The real signature is (self, page) (cFEStateLobbyMenu::redrawPlayerList passes the room index through a1). With page != -1 it stores
 * LobbyMan's player count (LobbyMan::getNumUsers) in miNumPlayers, prints the localised "kT_231PlayersInRoom" with it into
 * mpText3InRoom, stores the count in mpMenuPlayers->mScrollItemNum and, for each row i, shows player miFirstPlayer + i
 * (name from LobbyMan::getUserName, the index in the text's mMiscData, setVisible(1), setStatic(0)) or hides the row
 * (setVisible(0), setStatic(1)) past the end. With page == -1 it sets miNumPlayers to 0 and hides all ten rows.
 *
 * @param page  the room index, or -1 for none
 */
void cFEStateLobbyMenu::fillPlayerRows(int page)
{
    int i;
    if (page != -1) {
        LobbyMan* mgr = LobbyMan_mLobbyMan;
        miNumPlayers = mgr->getNumUsers();
        char buf[80];
        sprintf1_v(buf, Loc1BE540("kT_231PlayersInRoom"), miNumPlayers);
        mpText3InRoom->setUnicodeString((const unsigned short*)buf);
        unsigned char n = miNumPlayers;
        mpMenuPlayers->mScrollItemNum = n;
        for (i = 0; i < 10; i++) {
            int idx = miFirstPlayer + i;
            if (idx < miNumPlayers) {
                mpTextPlayer[i]->setAsciiString(mgr->getUserName(idx, 0));
                mpTextPlayer[i]->mMiscData = idx;
                mpTextPlayer[i]->setVisible(1);
                mpTextPlayer[i]->setStatic(0);
            } else {
                mpTextPlayer[i]->setVisible(0);
                mpTextPlayer[i]->setStatic(1);
            }
        }
    } else {
        miNumPlayers = 0;
        for (int j = 0; j < 10; j++) {
            mpTextPlayer[j]->setVisible(0);
            mpTextPlayer[j]->setStatic(1);
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatenetlobby", updatePlayerScrollArrows__17cFEStateLobbyMenu);
#ifdef SKIP_ASM
/**
 * Shows or hides the lobby player list's scroll arrows.
 *
 * mpPlayerUp is shown (virtual slot 9 with 1) when miFirstPlayer > 0; mpPlayerDown when miFirstPlayer + 10 <
 * miNumPlayers.
 */
void cFEStateLobbyMenu::updatePlayerScrollArrows()
{
    if (miFirstPlayer == 0) {
        mpPlayerUp->setVisible(0);
    } else {
        mpPlayerUp->setVisible(1);
    }
    if (miFirstPlayer + 10 >= miNumPlayers) {
        mpPlayerDown->setVisible(0);
    } else {
        mpPlayerDown->setVisible(1);
    }
}
#endif
