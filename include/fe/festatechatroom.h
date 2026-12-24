#ifndef FE_FESTATECHATROOM_H
#define FE_FESTATECHATROOM_H
#pragma interface

// cFEStateChatRoom: the online chat room (screen "235chat_room"): the room's player list (6 visible rows
// "PlayerListItem00".."05" with connection-quality icons), the selected player's stats, the chat history and the
// chat-message menu. A cFEStateNet state (fe/festatenet.h, 0x6D0). EA's name: the preview's __16cFEStateChatRoom,
// _$_16cFEStateChatRoom and onMenuGainFocus__16cFEStateChatRoomP8cUIGroup. EA's source file is not known: its code
// sits between cFEStateOnlineCharacterSelect and cFEStateNetConfig (festatenetconfig.cpp) in both builds, and no
// assert names it; the header is named after the class.
//
// Size 0x73C: cMemMan_alloc(0x73C, "cFEStateChatRoom") + cFEStateChatRoom_cFEStateChatRoom(mem, pEngine) at all 4 sites (cFEStateNet_onChallengeLostPopupEvent,
// cFEStateOnlineCharacterSelect_onNetEvent, cFEStateLobbyMenu_onNetEvent; fe/festateruleselect
// cFEStateBraggingRights_onNetEvent); the constructor's last store is the 16-byte
// mChatColour at 0x72C. Constructors cFEStateChatRoom_cFEStateChatRoom (cFEStateNet(pEngine, 0), vtable cFEStateChatRoom_vtbl, mHashName 0x3D) and
// the default cFEStateChatRoom_cFEStateChatRoom1 (fe/all_in_one_festate); destructor
// cFEStateChatRoom__cFEStateChatRoom (slot 1; the preview's _$_16cFEStateChatRoom).
// Retail vtable cFEStateChatRoom_vtbl (32 slots: 4 onCreateScreen cFEStateChatRoom_onCreateScreen, 6 onGainFocus cFEStateChatRoom_onGainFocus, 7 cFEStateChatRoom_onGainTransition,
// 8 cFEStateChatRoom_onInputBegin, 12 onUpdate cFEStateChatRoom_onUpdate, 13 cFEStateChatRoom_onMenuGainFocus, 17 onPopupEvent cFEStateChatRoom_onPopupEvent, 18 onWidgetCreate
// cFEStateChatRoom_onWidgetCreate, 19 onWidgetEvent cFEStateChatRoom_onWidgetEvent, 20 onWidgetMenu cFEStateChatRoom_onWidgetMenu, 25 cFEStateChatRoom_fillHelpPopup (help), 31
// cFEStateChatRoom_onNetEvent (net events), 32 cFEStateChatRoom_publishPresence). Methods: fe/festatechatroom
// 0x1B1F88-0x1B3D20.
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
#include "ui/uithing.h"
#include "ui/uiscrollbar.h"   // cUIScrollBar (mpSlider1 / mpSlider2)

struct cUIThing;
struct cUIMenu;
struct cUITextScroll;

struct cFEStateNetHelpPopup;
struct cUIState;
namespace online {
struct ChatEvent;                   // online/onlineevent.h
}
typedef online::ChatEvent online_ChatEvent;

struct cFEStateChatRoom : public cFEStateNet {
    // cUIState (ui/uistate.h, 0x48): the vptr at 0x008:
    //   [R] cFEStateChatRoom_vtbl (vtables.tsv; 32 slots), stored by cFEStateChatRoom_cFEStateChatRoom /
    //       cFEStateChatRoom_cFEStateChatRoom1 after the cFEStateNet ctor and by the destructor
    //       cFEStateChatRoom__cFEStateChatRoom
    // cFEStateChatRoom's notes on cUIState's fields:
    //   mHashName: [P] cUIState::getHashName (ui/uistate.h); [R] cFEStateChatRoom_cFEStateChatRoom stores 0x3D
    //   mpEngine: [R] the ctor's engine argument; [U] passed to every child state's ctor (cMemMan_alloc(..) +
    //       ctor(mem, mpEngine)); mpEngine + 0x18 = the state stack
    //   mpParentState: [U] cFEStateNet_onNestedChallengePopupEvent calls its slot 17 (onPopupEvent)
    //   mpScreen: [U] cUIEngine_addScreenByHashName result (onCreateScreen overrides),
    //       cUIScreen_getObjectByHashName(mpScreen, ...) everywhere
    //   mUserNum: [R] cUIState ctor -1, then cFEStateNet_cFEStateNet stores 0 (sb)
    // cFEStateNet (fe/festatenet.h, 0x6D0)
    // --- cFEStateChatRoom
    cUIThing* mpQualityIcon[6];     // 0x6D0 [U] onWidgetCreate cFEStateChatRoom_onWidgetCreate: widgets "quality1".."quality6" (sprintf
                                    //       "quality%d"); cFEStateChatRoom_updateQualityIcons shows / hides icon i for the visible player
                                    //       row i and sets its quality (showQualityMeter)
    cUIText* mpTextRoomName;        // 0x6E8 [U] onWidgetCreate: widget "TextRoomName"; cFEStateChatRoom_refreshPlayerList sets the room
                                    //       name text on it
    cUIScrollBar* mpSlider1;        // 0x6EC [R] 0; [U] onWidgetCreate: widget "slider1" (the player list's scroll
                                    //       bar; attr bit 0 set); onCreateScreen cFEStateChatRoom_onCreateScreen stores its
                                    //       mpUpArrow / mpDownArrow / mpHideOnEmpty (+ 0x7C/0x80/0x84) and meHideState = 2
                                    //       (+ 0x88) (ui/uiscrollbar.h); cFEStateChatRoom_highlightRow updates it from miMenuScroll[0]
                                    //       (cUIScrollBar_setValues); cFEStateChatRoom_onGainTransition hides it (cUIScrollBar_setScrollVisibile)
    cUITextScroll* mpTextScrollChat; // 0x6F0 [R] 0; [U] onWidgetCreate: widget "TextScrollChat" (the chat history);
                                    //       onCreateScreen gives it mChatColour (+ 0xA8) and mpSlider2 (+ 0xB8);
                                    //       cFEStateChatRoom_addChatLine appends "name: message" lines to it (cUITextScroll_addAsciiString,
                                    //       trimAndRestoreTextScroll)
    cUIScrollBar* mpSlider2;        // 0x6F4 [R] 0; [U] onWidgetCreate: widget "slider2" (the chat history's scroll
                                    //       bar); onCreateScreen sets it up like mpSlider1 and also copies the highlight
                                    //       names into its mszUpAnimation / mszDownAnimation (+ 0x8C / + 0xA5), then hands
                                    //       it to mpTextScrollChat's cUITextScroll::mpScrollBar (+ 0xB8)
    int mbExiting;                  // 0x6F8 [R] 0 (both ctors); [U] onWidgetEvent cFEStateChatRoom_onWidgetEvent (back) sets 1 and
                                    //       opens "kT_POPUP231ExitingRoom"; the net-event handler cFEStateChatRoom_onNetEvent drops
                                    //       chat messages (0xDE) while it is set
    cUIMenu* mpMenu[2];             // 0x6FC [R] 0 (cFEStateChatRoom_cFEStateChatRoom clears both in a loop with miMenuScroll); [U]
                                    //       onWidgetCreate: [0] = "PlayerListMenu", [1] = "MenuChat"; cFEStateChatRoom_onGainTransition
                                    //       enables both (slot 7); onWidgetMenu cFEStateChatRoom_onWidgetMenu compares the sender
                                    //       with them
    int miMenuScroll[2];            // 0x704 [R] 0; [U] onWidgetMenu cFEStateChatRoom_onWidgetMenu (event 4) stores the menu's scroll
                                    //       value: [0] = the first visible player row (cFEStateChatRoom_refreshPlayerList, cFEStateChatRoom_updateQualityIcons,
                                    //       cFEStateChatRoom_highlightRow read it; cFEStateChatRoom_refreshPlayerList clears it with fewer than 7
                                    //       players), [1] for "MenuChat"
    char mszPlayerName[0x20];       // 0x70C [R] strcpy of LobbyMan's mPersona; [U] cFEStateChatRoom_showSelectedPlayer copies the selected
                                    //       player's name here, cFEStateChatRoom_refreshPlayerList / cFEStateChatRoom_onNetEvent show that player's info
                                    //       again (cFEStateChatRoom_selectPlayerByName); extent: up to mChatColour
    tARGB mChatColour;              // 0x72C [R] 1.0, 1.0, 1.0, 1.0 (an unaligned 16-byte copy: sdl/sdr); [U]
                                    //       onCreateScreen copies it to mpTextScrollChat + 0xA8 (ldl/ldr)

    // Methods bound to their retail symbols by asm labels.
    cFEStateChatRoom(cUIEngine* pEngine) __asm__("cFEStateChatRoom_cFEStateChatRoom");
    virtual ~cFEStateChatRoom();   // g++'s own symbol _$_16cFEStateChatRoom (the retail label renamed)
    cFEStateChatRoom() __asm__("cFEStateChatRoom_cFEStateChatRoom1");
    virtual void onUpdate() __asm__("cFEStateChatRoom_onUpdate");
    virtual void onWidgetCreate(cUIThing* obj) __asm__("cFEStateChatRoom_onWidgetCreate");
    virtual bool onGainTransition(bool bFirstTime) __asm__("cFEStateChatRoom_onGainTransition");
    virtual bool onInputBegin(cUIInput* obj) __asm__("cFEStateChatRoom_onInputBegin");
    virtual void onWidgetEvent(cUIThing* msg, unsigned int ev) __asm__("cFEStateChatRoom_onWidgetEvent");
    virtual int onWidgetMenu(cUIMenu* sender, unsigned int event, unsigned int value)
        __asm__("cFEStateChatRoom_onWidgetMenu");
    virtual void onPopupEvent(cUIState* pPopup, unsigned int Event) __asm__("cFEStateChatRoom_onPopupEvent");
    virtual void onMenuGainFocus(cUIGroup*) __asm__("cFEStateChatRoom_onMenuGainFocus__FPv");
    void refreshPlayerList(int reselect) __asm__("cFEStateChatRoom_refreshPlayerList");
    void showSelectedPlayer(int idx) __asm__("cFEStateChatRoom_showSelectedPlayer");
    void addChatLine(online_ChatEvent* info) __asm__("cFEStateChatRoom_addChatLine");
    void fillHelpPopup(cFEStateNetHelpPopup* popup) __asm__("cFEStateChatRoom_fillHelpPopup");
    void handleKeyboardText() __asm__("cFEStateChatRoom_handleKeyboardText");
    void onUserActionsPopupEvent(cUIState* popup, int kind) __asm__("cFEStateChatRoom_onUserActionsPopupEvent");
    void onChallengeSetupPopupEvent(cUIState* popup, int event) __asm__("cFEStateChatRoom_onChallengeSetupPopupEvent");
    void onChallengeReceivedPopupEvent(cUIState* popup, int event)
        __asm__("cFEStateChatRoom_onChallengeReceivedPopupEvent");
    void selectPlayerByName(void* name) __asm__("cFEStateChatRoom_selectPlayerByName");
    int onNetEvent(int msgId, void* data) __asm__("cFEStateChatRoom_onNetEvent");
    void updateQualityIcons() __asm__("cFEStateChatRoom_updateQualityIcons");
    void highlightRow(int idx, int on) __asm__("cFEStateChatRoom_highlightRow");
    virtual void onGainFocus(cUIState* pPrevState) __asm__("cFEStateChatRoom_onGainFocus");
    virtual void onCreateScreen() __asm__("cFEStateChatRoom_onCreateScreen");
    // Overrides of base-class virtuals: the functions retail's vtable holds in their slots.
    virtual void publishPresence() __asm__("cFEStateChatRoom_publishPresence");

    static const char* disconnectsFormat __asm__("cFEStateChatRoom_disconnectsFormat");
    static const char* gamesPlayedFormat __asm__("cFEStateChatRoom_gamesPlayedFormat");
    static const char* overallRankingFormat __asm__("cFEStateChatRoom_overallRankingFormat");
    static const char* rankingFormat __asm__("cFEStateChatRoom_rankingFormat");
    static const char* winRatioFormat __asm__("cFEStateChatRoom_winRatioFormat");
};

CHECK_OFFSET(cFEStateChatRoom, mpQualityIcon, 0x6D0);
CHECK_OFFSET(cFEStateChatRoom, mpTextRoomName, 0x6E8);
CHECK_OFFSET(cFEStateChatRoom, mpSlider1, 0x6EC);
CHECK_OFFSET(cFEStateChatRoom, mpTextScrollChat, 0x6F0);
CHECK_OFFSET(cFEStateChatRoom, mpSlider2, 0x6F4);
CHECK_OFFSET(cFEStateChatRoom, mbExiting, 0x6F8);
CHECK_OFFSET(cFEStateChatRoom, mpMenu, 0x6FC);
CHECK_OFFSET(cFEStateChatRoom, miMenuScroll, 0x704);
CHECK_OFFSET(cFEStateChatRoom, mszPlayerName, 0x70C);
CHECK_OFFSET(cFEStateChatRoom, mChatColour, 0x72C);
CHECK_SIZE(cFEStateChatRoom, 0x73C);
RETAIL_VTABLE_ALIAS("_vt$16cFEStateChatRoom", "cFEStateChatRoom_vtbl")

#endif /* FE_FESTATECHATROOM_H */
