#ifndef FE_FESTATENETLOBBY_H
#define FE_FESTATENETLOBBY_H
#pragma interface

// cFEStateLobbyMenu: the online lobby screen (four room channels - beginner, voice, advanced, expert - each a list
// box of rooms, and the list of players in the selected room). A cFEStateNet (fe/festatenet.h, 0x6D0). EA's name
// from the preview's linkonce sections (__17cFEStateLobbyMenu, _$_17cFEStateLobbyMenu,
// onGainTransition__17cFEStateLobbyMenub); EA's source d:/ssx/code/source/fe/festatenetlobby.cpp (the preview's
// assert at line 518 sits between the methods paired with retail cFEStateLobbyMenu::onNetEvent and cFEStateLobbyMenu::handleJoinRoomError).
//
// Size 0xB84: cMemMan_alloc(0xB84, "cFEStateLobbyMenu") + cFEStateLobbyMenu::cFEStateLobbyMenu(mem, pEngine) (cFEStateNet::onNetEvent,
// cFEStateChatRoom::refreshPlayerList, cFEStateChatRoom::onNetEvent, cFEStateOnlineMainMenu::onWidgetEvent); its last member, the cBXString at 0xB80, ends there. Constructors
// cFEStateLobbyMenu::cFEStateLobbyMenu and the default cFEStateLobbyMenu::cFEStateLobbyMenu (fe/all_in_one_festate),
// destructor cFEStateLobbyMenu__cFEStateLobbyMenu (fe/all_in_one_festate; the
// preview's _$_17cFEStateLobbyMenu). Retail vtable cFEStateLobbyMenu_vtbl (32 slots: 1 dtor, 4 onCreateScreen cFEStateLobbyMenu::onCreateScreen,
// 7 onGainTransition cFEStateLobbyMenu::onGainTransition, 12 onUpdate cFEStateLobbyMenu::onUpdate, 17 onPopupEvent cFEStateLobbyMenu::onPopupEvent, 18 onWidgetCreate
// cFEStateLobbyMenu::onWidgetCreate, 19 onWidgetEvent cFEStateLobbyMenu::onWidgetEvent, 20 onWidgetMenu cFEStateLobbyMenu::onWidgetMenu, 21 cFEStateLobbyMenu_onWidgetPair, 25
// cFEStateLobbyMenu::fillHelpPopup (help), 31 cFEStateLobbyMenu::onNetEvent (net events), 32
// cFEStateLobbyMenu::publishPresence). Methods: fe/festatenetlobby
// 0x1BCB58-0x1BE720. tools/layout_xlate.py: preview 0xAC..0x128 = retail 0x6D0..0x74C (+0x624), preview 0x12C =
// retail 0x760.
//
// Derives from cFEStateNet (fe/festatenet.h); its own members at their retail offsets. No On Tour DWARF exists for this
// class and the preview keeps no accessors for it: widget pointers are named after the UI object onWidgetCreate
// (cFEStateLobbyMenu::onWidgetCreate) binds to them, the rest from retail use. Channel arrays are indexed by the
// channel (0 beginner, 1 voice, 2 advanced, 3 expert/elite: the RoomMenus row). Evidence tags:
//   [R] retail's constructors cFEStateLobbyMenu::cFEStateLobbyMenu / cFEStateLobbyMenu::cFEStateLobbyMenu and destructor cFEStateLobbyMenu__cFEStateLobbyMenu (and cFEStateNet's);
//   [P] the July 2003 preview (see fe/festatenet.h);
//   [U] how retail code uses the field;
//   [O] SSX On Tour's DWARF for the cListNode/cUIState base only.

#include "layout.h"
#include "vtable.h"
#include "ui/uistate.h"
#include "fe/festatenet.h"
#include "bx/bxstring.h"

struct cUIThing;
struct cUIMenu;
struct cUIListBox;

struct cFEStateNetCreateRoomPopup;
struct cFEStateNetHelpPopup;
struct cUIState;

struct cFEStateLobbyMenu : public cFEStateNet {
    // cUIState (ui/uistate.h, 0x48): the vptr at 0x008:
    //   [R] cFEStateLobbyMenu_vtbl (32 slots), stored by cFEStateLobbyMenu::cFEStateLobbyMenu /
    //       cFEStateLobbyMenu::cFEStateLobbyMenu after the cFEStateNet ctor and by the destructor
    //       cFEStateLobbyMenu__cFEStateLobbyMenu
    // cFEStateLobbyMenu's notes on cUIState's fields:
    //   mHashName: [P] cUIState::getHashName (ui/uistate.h); [R] cFEStateLobbyMenu::cFEStateLobbyMenu stores 0x3C
    //   mpEngine: [R] the ctor's engine argument; [U] passed to every child state's ctor (cMemMan_alloc(..) +
    //       ctor(mem, mpEngine)); mpEngine + 0x18 = the state stack
    //   mpParentState: [U] cFEStateNet::onNestedChallengePopupEvent calls its slot 17 (onPopupEvent)
    //   mpScreen: [U] cUIEngine_addScreenByHashName result (onCreateScreen overrides),
    //       cUIScreen::getObjectByHashName(mpScreen, ...) everywhere
    //   mUserNum: [R] cUIState ctor -1, then cFEStateNet::cFEStateNet stores 0 (sb)
    // cFEStateNet (fe/festatenet.h, 0x6D0)
    // --- cFEStateLobbyMenu
    cUIMenu* mpMenuPlayers;         // 0x6D0 [R] 0; [U] onWidgetCreate: widget "MenuPlayers" (input map 1, scrollable); cFEStateLobbyMenu::fillPlayerRows
                                    //       stores the player count into it (+ 0x96)
    cUIMenu* mpMenuRoomMenus;       // 0x6D4 [R] 0; [U] widget "MenuRoomMenus"; its selected item's + 0x18 picks the channel
                                    //       (cFEStateLobbyMenu::onNetEvent event 0xDF); onGainTransition cUIMenu::setSelectedByIndex(.., miSelectedChannel)
    cUIText* mpTextPlayer[10];      // 0x6D8 [R] 0; [U] widgets "TextPlayer%d" (their + 0x18 = the index); cFEStateLobbyMenu::fillPlayerRows writes the
                                    //       player names from miFirstPlayer on
    cUIText* mpTextCreateRoom;      // 0x700 [U] widget "TextCreateRoom" (its + 0x18 = 4)
    cUIText* mpText3InRoom;         // 0x704 [R] 0; [U] widget "3inroom"; cFEStateLobbyMenu::fillPlayerRows prints "kT_231PlayersInRoom" into it
    cUIListBox* mpChannelList[4];   // 0x708 [R] 0; [U] widgets "ListBoxBeginnerChannel", "ListBoxVoiceChannel",
                                    //       "ListBoxAdvancedChannel", "ListBoxExpertChannel"; cFEStateLobbyMenu::rebuildChannelLists fills them, cFEStateLobbyMenu::restoreChannelSelections / onGainTransition
                                    //       select rows (count byte + 0x318)
    cUIThing* mpChannelPair[4];     // 0x718 [R] 0; [U] widgets "PairBeginner", "PairVoice", "PairAdvanced", "PairExpert"
                                    //       (their + 0x18 = 0..3); onGainTransition passes mpChannelPair[miSelectedChannel] to cFEStateLobbyMenu::selectChannelRoom
    cUIThing* mpPlayerUp;           // 0x728 [R] 0; [U] widget "player up"; cFEStateLobbyMenu::updatePlayerScrollArrows shows it while miFirstPlayer > 0
    cUIThing* mpPlayerDown;         // 0x72C [R] 0; [U] widget "player down";
                                    //       cFEStateLobbyMenu::updatePlayerScrollArrows
    cUIThing* mpChannelArrow[4];    // 0x730 [R] 0; [U] widgets "ArrowBeginner", "ArrowVoice", "ArrowAdvanced", "ArrowElite";
                                    //       cFEStateLobbyMenu::showChannelArrow / cFEStateLobbyMenu::hideChannelArrows show the selected channel's
    cUIThing* mpChannelLock[4];     // 0x740 [R] 0; [U] widgets "LockBeginner", "LockVoice", "LockAdvanced", "LockElite";
                                    //       cFEStateLobbyMenu::selectChannelRoom
    unsigned int miChannelRow[4];   // 0x750 [R] 0; [U] cFEStateLobbyMenu::restoreChannelSelections: the selected row of each channel list, clamped to
                                    //       its count and selected again (cUIListBox::setCurrentEntryByIndex)
    int mbRoomChanged;              // 0x760 [U] onWidgetEvent cFEStateLobbyMenu::onWidgetEvent sets it with miSelectedChannel / miSelectedRoom;
                                    //       onGainTransition cFEStateLobbyMenu::onGainTransition reselects them when set and clears it
    int miSelectedChannel;          // 0x764 [U] cFEStateLobbyMenu::onWidgetEvent / cFEStateLobbyMenu::onNetEvent (event 0xDF: the RoomMenus row); < 4 indexes the
                                    //       channel arrays
    int miSelectedRoom;             // 0x768 [U] cFEStateLobbyMenu::onWidgetEvent stores the room list's selected row (list + 0x319); onGainTransition
                                    //       clamps it to the list count and selects it
    cBXString mszChannelName;       // 0x76C [R] cBXString (empty rep cBXString_EmptyString; destroyed by cFEStateLobbyMenu__cFEStateLobbyMenu); [U] cFEStateLobbyMenu::onNetEvent
                                    //       assigns the selected list entry's text (cUIListBox::getCurrentAsciiText)
    int mbRoomHasPassword;          // 0x770 [U] cFEStateLobbyMenu::joinRoomById / cFEStateLobbyMenu::joinRoomByName: 1 when a password was given when entering the room;
                                    //       cFEStateLobbyMenu::handleJoinRoomError asks for the password ("kT_POPUP231RoomPassword") only when it is 0
    int miRoomId;                   // 0x774 [U] onWidgetEvent cFEStateLobbyMenu::onWidgetEvent stores the chosen room id and asks LobbyMan for it
                                    //       (LobbyMan::peekRoom); cFEStateLobbyMenu::onNetEvent event 0xE0 / onWidgetMenu cFEStateLobbyMenu::onWidgetMenu pass it on
    int miFirstPlayer;              // 0x778 [R] 0; [U] the players list's scroll offset: cFEStateLobbyMenu::fillPlayerRows shows players
                                    //       miFirstPlayer..+9, cFEStateLobbyMenu::updatePlayerScrollArrows the up/down arrows; cFEStateLobbyMenu::onWidgetEvent / cFEStateLobbyMenu::selectChannelRoom reset it
    int miNumPlayers;               // 0x77C [U] cFEStateLobbyMenu::fillPlayerRows: LobbyMan's player count in the room (LobbyMan::getNumUsers); cFEStateLobbyMenu::updatePlayerScrollArrows
    unsigned short mustrPopupText[0x200]; // 0x780 [U] cFEStateLobbyMenu::handleJoinRoomError: sprintf1 (unicode) of "kT_POPUP231RoomPassword" with
                                    //       mszRoomName, the popup's message (+ 0xC4); extent: up to 0xB80
    cBXString mszRoomName;          // 0xB80 [R] cBXString (empty rep cBXString_EmptyString; destroyed by cFEStateLobbyMenu__cFEStateLobbyMenu); [U] cFEStateLobbyMenu::joinRoomById /
                                    //       cFEStateLobbyMenu::joinRoomByName assign the room being entered; cFEStateLobbyMenu::handleKeyboardText passes it to cFEStateLobbyMenu::joinRoomByName

    // Methods bound to their retail symbols by asm labels.
    cFEStateLobbyMenu(cUIEngine* pEngine) __asm__("__17cFEStateLobbyMenuP9cUIEngine");
    cFEStateLobbyMenu();
    virtual ~cFEStateLobbyMenu();   // g++'s own symbol _$_17cFEStateLobbyMenu (the retail label renamed)
    virtual void onPopupEvent(cUIState*pPopup, unsigned int Event);
    virtual void onCreateScreen();
    virtual bool onGainTransition(bool reset);
    virtual void onWidgetCreate(cUIThing* obj);
    virtual void onUpdate();
    virtual void onWidgetEvent(cUIThing* pWidget, unsigned int msg);
    virtual int onWidgetMenu(cUIMenu* obj, unsigned int msg, unsigned int index);
    void handleKeyboardText();
    void joinRoomById(int roomId, const char* str);
    void joinRoomByName(const char* roomName, void* password);
    void createRoom(const char* namePtr, char* channelName, const char* extraPtr);
    int onNetEvent(int msgId, void* data);
    void handleErrorEvent(int msgId, void* data);
    void handleJoinRoomError(void* msgPtr);
    void handleCreateRoomError(void* msgPtr);
    void onCreateRoomPopupEvent(cFEStateNetCreateRoomPopup* popup, int event);
    void onRoomPasswordPopupEvent(cUIState* popup, int event);
    void fillHelpPopup(cFEStateNetHelpPopup* popup);
    void hideChannelArrows();
    void rebuildChannelLists();
    void showChannelArrow(cUIThing* pair);
    void restoreChannelSelections();
    void redrawPlayerList(int room);
    void fillPlayerRows(int page);
    void updatePlayerScrollArrows();
    void selectChannelRoom(cUIThing* id);
    // Overrides of base-class virtuals: the functions retail's vtable holds in their slots.
    virtual int onWidgetPair(cUIPair* pPair, unsigned int Event) __asm__("cFEStateLobbyMenu_onWidgetPair");
    virtual void publishPresence();

    static const char* advancedChannelName __asm__("cFEStateLobbyMenu_advancedChannelName");
    static const char* beginnerChannelName __asm__("cFEStateLobbyMenu_beginnerChannelName");
    static const char* eliteChannelName __asm__("cFEStateLobbyMenu_eliteChannelName");
    static const char* intermediateChannelName __asm__("cFEStateLobbyMenu_intermediateChannelName");
};

CHECK_OFFSET(cFEStateLobbyMenu, mpMenuPlayers, 0x6D0);
CHECK_OFFSET(cFEStateLobbyMenu, mpMenuRoomMenus, 0x6D4);
CHECK_OFFSET(cFEStateLobbyMenu, mpTextPlayer, 0x6D8);
CHECK_OFFSET(cFEStateLobbyMenu, mpTextCreateRoom, 0x700);
CHECK_OFFSET(cFEStateLobbyMenu, mpText3InRoom, 0x704);
CHECK_OFFSET(cFEStateLobbyMenu, mpChannelList, 0x708);
CHECK_OFFSET(cFEStateLobbyMenu, mpChannelPair, 0x718);
CHECK_OFFSET(cFEStateLobbyMenu, mpPlayerUp, 0x728);
CHECK_OFFSET(cFEStateLobbyMenu, mpPlayerDown, 0x72C);
CHECK_OFFSET(cFEStateLobbyMenu, mpChannelArrow, 0x730);
CHECK_OFFSET(cFEStateLobbyMenu, mpChannelLock, 0x740);
CHECK_OFFSET(cFEStateLobbyMenu, miChannelRow, 0x750);
CHECK_OFFSET(cFEStateLobbyMenu, mbRoomChanged, 0x760);
CHECK_OFFSET(cFEStateLobbyMenu, miSelectedChannel, 0x764);
CHECK_OFFSET(cFEStateLobbyMenu, miSelectedRoom, 0x768);
CHECK_OFFSET(cFEStateLobbyMenu, mszChannelName, 0x76C);
CHECK_OFFSET(cFEStateLobbyMenu, mbRoomHasPassword, 0x770);
CHECK_OFFSET(cFEStateLobbyMenu, miRoomId, 0x774);
CHECK_OFFSET(cFEStateLobbyMenu, miFirstPlayer, 0x778);
CHECK_OFFSET(cFEStateLobbyMenu, miNumPlayers, 0x77C);
CHECK_OFFSET(cFEStateLobbyMenu, mustrPopupText, 0x780);
CHECK_OFFSET(cFEStateLobbyMenu, mszRoomName, 0xB80);
CHECK_SIZE(cFEStateLobbyMenu, 0xB84);
RETAIL_VTABLE_ALIAS("_vt$17cFEStateLobbyMenu", "cFEStateLobbyMenu_vtbl")

#endif /* FE_FESTATENETLOBBY_H */
