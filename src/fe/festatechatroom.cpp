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
#include "ui/uitextscroll.h"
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
#include "fe/festatecharselect.h"
#include "fe/festaterewards.h"
#include "fe/messagecenter.h"
#include "fe/ovstate.h"
#include "libc.h"
#include "seg/libgcc.h"
#include "util/bxps2memcard.h"
#include "fe/festatemainmenu.h"
#include "fe/festateruleselect.h"

#ifdef SKIP_ASM
extern "C" int BuddyMan_isLoggedIn(void* self);
extern "C" void setPresence__8BuddyManiiPCcN23(void* self, int a1, int a2, int a3, int a4, int a5);
extern "C" void strcpy1(void* str, const unsigned short* src);
extern "C" void trimAndRestoreTextScroll(cUITextScroll* list, int keep, unsigned int sel, int total, int pos,
    int selIndex, int scrollToEnd,
        int trim);
struct cUIScreen;
extern "C" int getRoomName__8LobbyMan(void* self);
extern "C" cFEStateChatRoom* __16cFEStateChatRoomP9cUIEngine(cFEStateChatRoom* mem, cUIEngine* a1);
struct cBXString;
extern "C" void showQualityMeter(void* screen, int slot, int ping);
#endif

//100%
INCLUDE_ASM("fe/festatechatroom", __16cFEStateChatRoomP9cUIEngine);
#ifdef SKIP_ASM
// PORT: cFEStateNet::cFEStateNet takes (self, a1, a2); the unit declares it with one arg



/**
 * Constructs the chat-room state.
 *
 * Runs the cFEStateNet constructor (cFEStateNet::cFEStateNet) with no parent, stores cFEStateChatRoom_vtbl and mHashName 0x3D,
 * clears mbExiting, both mpMenu and miMenuScroll entries, mpSlider1, mpTextScrollChat and mpSlider2, sets mChatColour
 * to white and copies LobbyMan's mPersona into mszPlayerName.
 *
 * @param pEngine  the UI engine (On Tour cUIState's pEngine)
 */
cFEStateChatRoom::cFEStateChatRoom(cUIEngine* pEngine) : cFEStateNet(pEngine, 0)
{
    mHashName = 61;
    mbExiting = 0;
    for (int i = 0; i < 2; i++) {
        mpMenu[i] = 0;
        miMenuScroll[i] = 0;
    }
    mpSlider1 = 0;
    mpTextScrollChat = 0;
    mpSlider2 = 0;
    tARGB colour;
    colour.A = 1.0f;
    colour.R = 1.0f;
    colour.G = 1.0f;
    colour.B = 1.0f;
    *(&mChatColour) = colour;
    strcpy(mszPlayerName, (LobbyMan_mLobbyMan->mPersona.Str));
}
#endif

//100%
INCLUDE_ASM("fe/festatechatroom", _$_16cFEStateChatRoom);
#ifdef SKIP_ASM
/**
 * Destroys the online chat room state; it owns nothing of its own, so its cFEStateNet part does the work and frees it
 * when asked.
 */
cFEStateChatRoom::~cFEStateChatRoom()
{
}
#endif

//100%
INCLUDE_ASM("fe/festatechatroom", onCreateScreen__16cFEStateChatRoom);
#ifdef SKIP_ASM
struct cUIText;
extern "C" void refreshPlayerList__16cFEStateChatRoomi(cFEStateChatRoom* self, int a1);
extern "C" void selectPlayerByName__16cFEStateChatRoomPv(cFEStateChatRoom* self, void* a1);
extern char str_235chat_room[];
extern char str_ChatUpArrow[];
extern char str_ChatDownArrow[];
extern char str_slideroutline2[];
extern char str_hlu2[];
extern char str_hld2[];
extern char str_UpArrow[];
extern char str_DownArrow[];
extern char str_slideroutline1[];

/**
 * Creates the "235chat_room" screen, fills the player list and wires the two scroll bars.
 *
 * Returns when the screen cannot be added. Otherwise plays it, fills the player list (cFEStateChatRoom::refreshPlayerList(this, 1)), shows
 * the player's own info (cFEStateChatRoom::selectPlayerByName with LobbyMan's mPersona), and gives mpTextScrollChat bit 0 of +0x74,
 * cUITextScroll::setInputMap(1), mChatColour (+0xA8) and mpSlider2 (+0xB8). mpSlider2 gets "ChatUpArrow", "ChatDownArrow",
 * "slideroutline2", the highlight names "hlu2" / "hld2" (+0x8C / +0xA5, copied when at most 24 characters) and mode
 * 2; mpSlider1 gets "UpArrow", "DownArrow", "slideroutline1" and mode 2.
 */
void cFEStateChatRoom::onCreateScreen()
{
    cUIEngine* engine = mpEngine;
    cUIScreen* screen = engine->addScreenByHashName(this, GetHashValue32(str_235chat_room), 0);
    mpScreen = screen;
    if (screen == 0) {
        return;
    }
    screen->playFrame(0, 0);
    refreshPlayerList(1);
    selectPlayerByName(LobbyMan_mLobbyMan->mPersona.Str);
    mpTextScrollChat->mAttrTextScroll.mMode = 1;
    mpTextScrollChat->setInputMap(1);
    mpTextScrollChat->mSelectedColour = mChatColour;
    mpTextScrollChat->mpScrollBar = (cUIThing*)mpSlider2;
    cUIText* uiText = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32(str_ChatUpArrow));
    cUIText* downArrow = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32(str_ChatDownArrow));
    cUIText* hideOnEmpty = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32(str_slideroutline2));
    mpSlider2->mpUpArrow = (cUIThing*)uiText;
    mpSlider2->mpDownArrow = (cUIThing*)downArrow;
    {
        cUIScrollBar* slider2 = mpSlider2;
        if ((unsigned int)strlen(str_hlu2) > 24) {
            slider2->mszUpAnimation[0] = 0;
        } else {
            strcpy(slider2->mszUpAnimation, str_hlu2);
        }
    }
    {
        cUIScrollBar* slider2 = mpSlider2;
        if ((unsigned int)strlen(str_hld2) > 24) {
            slider2->mszDownAnimation[0] = 0;
        } else {
            strcpy(slider2->mszDownAnimation, str_hld2);
        }
    }
    int two = 2;
    mpSlider2->mpHideOnEmpty = (cUIThing*)hideOnEmpty;
    mpSlider2->meHideState = two;
    cUIText* upArrow1 = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32(str_UpArrow));
    cUIText* downArrow1 = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32(str_DownArrow));
    cUIText* outline1 = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32(str_slideroutline1));
    mpSlider1->mpUpArrow = (cUIThing*)upArrow1;
    mpSlider1->mpDownArrow = (cUIThing*)downArrow1;
    mpSlider1->mpHideOnEmpty = (cUIThing*)outline1;
    mpSlider1->meHideState = two;
}
#endif

//100%
INCLUDE_ASM("fe/festatechatroom", publishPresence__16cFEStateChatRoom);
#ifdef SKIP_ASM
static inline void* GetSession_001B22A0()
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
 * Sets the player's EA Messenger presence to "in room <name>" (the current lobby room).
 *
 * cFEStateChatRoom's vtable entry 32 (cFEStateNet's presence refresh): BuddyMan::setPresence(BuddyMan, 1, 3, the room name from
 * LobbyMan::getRoomName, 0, 0), with BuddyMan created or reconnected on demand.
 */
void cFEStateChatRoom::publishPresence()
{
    setPresence__8BuddyManiiPCcN23(GetSession_001B22A0(), 1, 3, getRoomName__8LobbyMan(LobbyMan_mLobbyMan), 0, 0);
}
#endif

//100%
INCLUDE_ASM("fe/festatechatroom", onUpdate__16cFEStateChatRoom);
#ifdef SKIP_ASM
extern "C" void updateQualityIcons__16cFEStateChatRoom(cFEStateChatRoom* self);

/**
 * Updates the chat room: refreshes the players' connection-quality icons (cFEStateChatRoom::updateQualityIcons) every 10000th frame.
 *
 * The frame counter is cAppMan_TheAppMan's word at +0x18; then the cFEStateNet update (cFEStateNet::onUpdate) runs.
 */
void cFEStateChatRoom::onUpdate()
{
    if (cAppMan_TheAppMan->TimerTick % 10000 == 0) {
        updateQualityIcons();
    }
    cFEStateNet::onUpdate();
}
#endif

//100%
INCLUDE_ASM("fe/festatechatroom", refreshPlayerList__16cFEStateChatRoomi);
#ifdef SKIP_ASM
struct cUIText;
extern "C" void highlightRow__16cFEStateChatRoomii(cFEStateChatRoom* self, int idx, int on);

/**
 * Refreshes the chat room's player list: 6 visible rows from the room's player list, plus the room name.
 *
 * Only with a screen. Takes the player count (LobbyMan::getNumUsers), resets the stats panel (cFEStateChatRoom::highlightRow(.., -1, 0)),
 * re-sizes "PlayerListMenu" (cUIMenu::setScrollableMenu) when the count changed and clears miMenuScroll[0] below 7
 * players. Each row "PlayerListItem%02d" gets its colour reset, the player's name (LobbyMan::getUserName) or " ", and the
 * player index in miMiscData. A row whose player has the user-list flag (bit 21) set also writes the room's display
 * name (buildRoomDisplayName) to mpTextRoomName. When not in a room (LobbyMan::getRoomName is 0) it also pushes a cFEStateLobbyMenu,
 * and buildRoomDisplayName, given a null name, leaves the buffer unset, which is still shown (likely bug). With @p reselect
 * re-selects mszPlayerName (cFEStateChatRoom::selectPlayerByName); then updates the quality icons (cFEStateChatRoom::updateQualityIcons). Each row constructs a new
 * cBXString over the last one, and only the final one is destroyed (likely leak).
 *
 * @param reselect  non-zero to re-select the previously selected player
 */
void cFEStateChatRoom::refreshPlayerList(int reselect)
{
    if (mpScreen == 0) {
        return;
    }
    int n = LobbyMan_mLobbyMan->getNumUsers();
    highlightRow(-1, 0);
    cUIMenu* menu = static_cast<cUIMenu*>(mpScreen->getObjectByHashName(GetHashValue32("PlayerListMenu")));
    if (menu->mScrollItemNum != n) {
        menu->setScrollableMenu(n);
    }
    if (n < 7) {
        miMenuScroll[0] = 0;
    }
    char name[] = "PlayerListItem00";
    cBXString rowText;
    int flag = 0;
    for (int i = 5; i >= 0; i--) {
        int idx = miMenuScroll[0] + i;
        sprintf(name, "PlayerListItem%02d", i);
        cUIText* rowItem = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32(name));
        rowItem->setColour(tARGB(1.0f, 0.0f, 0.0f, 0.0f));
        if (idx < n) {
            rowText = LobbyMan_mLobbyMan->getUserName(idx, &flag);
            if (flag != 0) {
                char buf[256];
                buildRoomDisplayName(LobbyMan_mLobbyMan->getRoomName(), buf);
                if (getRoomName__8LobbyMan(LobbyMan_mLobbyMan) == 0) {
                    pushState(new ("cFEStateLobbyMenu", 0, 0) cFEStateLobbyMenu(mpEngine));
                }
                mpTextRoomName->setUnicodeString((const unsigned short*)buf);
            }
        } else {
            rowText = " ";
        }
        rowItem->setAsciiString(rowText.Str);
        rowItem->mMiscData = idx;
    }
    if (reselect != 0) {
        selectPlayerByName(mszPlayerName);
    }
    updateQualityIcons();
}
#endif

//100%
INCLUDE_ASM("fe/festatechatroom", buildRoomDisplayName);
#ifdef SKIP_ASM
static inline unsigned short* Loc1B25E0(char* name)
{
    cFELocale* obj = SSXApp->FELocale;
    return obj->getStringByHash(GetHashValue32(name));
}

/**
 * Builds a room's display name: its localised skill level for a known prefix, then the rest of the name.
 *
 * Splits @p src at the first '.' (at most 127 characters before it). A prefix of "Elite", "Advanced", "Intermediate" or
 * "Beginner" becomes "kT_POPUP232Elite", "Advanced", "Voice" (for "Intermediate") or "Beginner"; any other prefix is
 * copied as is. Then " " plus the text after the dot is appended. A null @p src leaves @p out untouched.
 *
 * @param src  the room name ("Prefix.rest")
 * @param out  16-bit-character output buffer
 */
extern "C" void buildRoomDisplayName(const char* src, void* out)
{
    char name[128];
    char ext[128];
    unsigned short wext[128];
    if (src == 0) {
        return;
    }
    int i;
    for (i = 0; src[i] != '.' && i < 127; i++) {
        name[i] = src[i];
    }
    name[i] = 0;
    i++;
    ext[0] = ' ';
    int j;
    for (j = 1; src[i] != 0 && j < 128; i++, j++) {
        ext[j] = src[i];
    }
    ext[j] = 0;
    if (strcmp(name, cFEStateLobbyMenu::eliteChannelName) == 0) {
        strcpy1(out, Loc1B25E0("kT_POPUP232Elite"));
    } else if (strcmp(name, cFEStateLobbyMenu::advancedChannelName) == 0) {
        strcpy1(out, Loc1B25E0("kT_POPUP232Advanced"));
    } else if (strcmp(name, cFEStateLobbyMenu::intermediateChannelName) == 0) {
        strcpy1(out, Loc1B25E0("kT_POPUP232Voice"));
    } else if (strcmp(name, cFEStateLobbyMenu::beginnerChannelName) == 0) {
        strcpy1(out, Loc1B25E0("kT_POPUP232Beginner"));
    } else {
        strcpy3((unsigned short*)out, name);
    }
    UIAsciiToUnicode(wext, ext);
    strcat1((unsigned short*)out, wext);
}
#endif

//100%
INCLUDE_ASM("fe/festatechatroom", showSelectedPlayer__16cFEStateChatRoomi);
#ifdef SKIP_ASM
struct cUIText;
// PORT: sprintf2 is a varargs formatter (buf, fmt, ...); the unit declares a 4-arg view later
extern "C" void sprintf2_v(char* buf, const char* fmt, ...) __asm__("sprintf2");
// PORT: SN soft-float float->double helper called by name


/**
 * Shows the chat room's selected player: name, stats and whether the select button applies.
 *
 * Copies player @p idx's name (LobbyMan::getUserName) into mszPlayerName (strcpy). With a screen: "Txt_Select" and "ps2X" are
 * hidden when the player's user-list flag (bit 21) is set, else shown; "TextPlayerName" gets the name when @p idx is a
 * valid row and the name is not empty, else " ". Then reads the player's record (LobbyMan::getUserInfo) into "TextRanking"
 * ("kT_CMNRaceRanking"), "TextGamesPlayed", "TextWinRatio" (wins / games and the percentage, as in showOpponentStats),
 * "TextDisconnects" and "TextOverallRanking" ("kT_235OverallRanking"); the two ranking texts show the same word of the
 * record. Invalid rows get empty texts.
 *
 * @param idx  the player's index in the room list
 */
void cFEStateChatRoom::showSelectedPlayer(int idx)
{
    int flag = 0;
    cBXString playerName(LobbyMan_mLobbyMan->getUserName(idx, &flag));
    char buf[0x400];
    tLobbyStats info;
    strcpy(mszPlayerName, playerName.Str);
    if (mpScreen == 0) {
        return;
    }
    int valid = 0;
    if (LobbyMan_mLobbyMan->getNumUsers() > 0) {
        valid = idx < LobbyMan_mLobbyMan->getNumUsers();
    }
    cUIText* title = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32("TextPlayerName"));
    if (title != 0) {
        cUIText* selectText = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32("Txt_Select"));
        cUIText* selectIcon = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32("ps2X"));
        if (selectText != 0 && selectIcon != 0) {
            if (flag != 0) {
                selectIcon->setVisible(0);
                selectText->setVisible(0);
            } else {
                selectIcon->setVisible(1);
                selectText->setVisible(1);
            }
        }
        if (valid && playerName.getData()->DataLength > 0) {
            title->setAsciiString(playerName.Str);
        } else {
            title->setAsciiString(" ");
        }
    }
    LobbyMan_mLobbyMan->getUserInfo(idx, &info);
    cUIText* uiText = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32("TextRanking"));
    if (uiText != 0) {
        if (valid) {
            sprintf2_v(buf, cFEStateChatRoom::rankingFormat, Loc1B25E0("kT_CMNRaceRanking"), info.mRank);
            uiText->setUnicodeString((const unsigned short*)buf);
        } else {
            uiText->setAsciiString("");
        }
    }
    uiText = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32("TextGamesPlayed"));
    if (uiText != 0) {
        if (valid) {
            sprintf2_v(buf, cFEStateChatRoom::gamesPlayedFormat, Loc1B25E0("kT_CMNGamesPlayed"), info.mGamesPlayed);
            uiText->setUnicodeString((const unsigned short*)buf);
        } else {
            uiText->setAsciiString("");
        }
    }
    uiText = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32("TextWinRatio"));
    if (uiText != 0) {
        if (valid) {
            int done = info.mWins;
            int total = info.mGamesPlayed;
            float pct = 0.0f;
            if (done < total) {
                pct = (float)done / (float)total * 100.0f;
            } else if (done != 0) {
                pct = 100.0f;
            }
            sprintf2_v(
                    buf, cFEStateChatRoom::winRatioFormat, Loc1B25E0("kT_CMNWinRatio"), info.mWins, info.mGamesPlayed,
                       fptodp(pct));
            uiText->setUnicodeString((const unsigned short*)buf);
        } else {
            uiText->setAsciiString("");
        }
    }
    uiText = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32("TextDisconnects"));
    if (uiText != 0) {
        if (valid) {
            sprintf2_v(buf, cFEStateChatRoom::disconnectsFormat, Loc1B25E0("kT_CMNDisconnects"), info.mDisconnects);
            uiText->setUnicodeString((const unsigned short*)buf);
        } else {
            uiText->setAsciiString("");
        }
    }
    uiText = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32("TextOverallRanking"));
    if (uiText != 0) {
        if (valid) {
            sprintf2_v(buf, cFEStateChatRoom::overallRankingFormat, Loc1B25E0("kT_235OverallRanking"), info.mRank);
            uiText->setUnicodeString((const unsigned short*)buf);
        } else {
            uiText->setAsciiString("");
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatechatroom", addChatLine__16cFEStateChatRoomPQ26online9ChatEvent);
#ifdef SKIP_ASM
struct cBXString;



/**
 * Appends a chat message ("name: text") to the chat history mpTextScrollChat.
 *
 * Only with a screen and the text box. Joins the event's mSender and mText with ": ", adds it
 * (cUITextScroll::addAsciiString) and keeps the last 64 lines with 6 visible (trimAndRestoreTextScroll), scrolling to the end when
 * the box was empty.
 *
 * @param info  the chat event
 */
// Shows the item's name and value text in the list and refreshes it.
void cFEStateChatRoom::addChatLine(online_ChatEvent* info)
{
    if (mpScreen == 0) {
        return;
    }
    cUITextScroll* list = mpTextScrollChat;
    if (list == 0) {
        return;
    }
    int lineCount = list->mLineSize;
    int first = lineCount == 0;
    int pos = list->mSelectedIndex;
    int lineOffset = list->mLinesOffset;
    cBXString text(info->mSender);
    text.Concat(": ");
    text.operatorPlusE1(&info->mText);
    mpTextScrollChat->addAsciiString(text.Str);
    trimAndRestoreTextScroll(mpTextScrollChat, 0x40, 6, lineCount, pos, lineOffset, first, 1);
}
#endif

//100%
INCLUDE_ASM("fe/festatechatroom", fillHelpPopup__16cFEStateChatRoomP20cFEStateNetHelpPopup);
#ifdef SKIP_ASM
/**
 * Fills the chat room's help popup (cFEStateChatRoom's vtable entry 25).
 *
 * 6 options; title "kT_HELP235ChatRoom", description InitiateChallenge, options ChangePlayer (3), PlayerOptions (0),
 * TypeMessages (6), "kT_BTNEAMessenger" (2), Previous (1) and ScrollChat (8).
 *
 * @param popup  the cFEStateNetHelpPopup to fill
 */
void cFEStateChatRoom::fillHelpPopup(cFEStateNetHelpPopup* popup)
{
    popup->setNumHelpOptions(6);
    popup->muiScreenName = GetHashValue32("kT_HELP235ChatRoom");
    popup->setDescription(0, GetHashValue32("kT_HELP235InitiateChallenge"));
    popup->setOption(0, GetHashValue32("kT_HELP235ChangePlayer"), 3);
    popup->setOption(1, GetHashValue32("kT_HELP235PlayerOptions"), 0);
    popup->setOption(2, GetHashValue32("kT_HELP235TypeMessages"), 6);
    popup->setOption(3, GetHashValue32("kT_BTNEAMessenger"), 2);
    popup->setOption(4, GetHashValue32("kT_HELPCmnPrevious"), 1);
    popup->setOption(5, GetHashValue32("kT_HELP235ScrollChat"), 8);
}
#endif

//100%
INCLUDE_ASM("fe/festatechatroom", onWidgetCreate__16cFEStateChatRoomP8cUIThing);
#ifdef SKIP_ASM
struct cUIText;

/**
 * Binds the chat-room widgets as the screen creates them.
 *
 * "TextRoomName" becomes mpTextRoomName; the chat-window and available-players titles get "kT_235MessageHistory" and
 * "kT_235AvailablePlayers"; "TextPlayerName" starts empty; "PlayerListMenu" (bit 7, focus, scrollable by the LobbyMan
 * player count or 6) and "MenuChat" (focus) become mpMenu[0] and [1]; the button labels get "kT_BTNSelect",
 * "kT_BTNOptions", "kT_BTNPrevious" and "kT_BTNBuddies"; "slider1" and "slider2" (attribute bit 0) become mpSlider1 /
 * mpSlider2 and "TextScrollChat" mpTextScrollChat. Every widget is also checked against "quality1".."quality6" and
 * stored in mpQualityIcon.
 *
 * @param obj  the widget being created (On Tour pWidget)
 */
void cFEStateChatRoom::onWidgetCreate(cUIThing* obj)
{
    char buf[32];
    int id = obj->mHashName;
    if (id == GetHashValue32("TextRoomName")) {
        mpTextRoomName = (cUIText*)obj;
        obj->setVisible(1);
    } else if (id == GetHashValue32("TextChatWindowTitle")) {
        ((cUIText*)obj)->setUnicodeStringByID(GetHashValue32("kT_235MessageHistory"));
        obj->setVisible(1);
    } else if (id == GetHashValue32("TextPlayerName")) {
        obj->setVisible(1);
        ((cUIText*)obj)->setAsciiString("");
    } else if (id == GetHashValue32("TextAvailablePlayersTitle")) {
        obj->setVisible(1);
        ((cUIText*)obj)->setUnicodeStringByID(GetHashValue32("kT_235AvailablePlayers"));
    } else if (id == GetHashValue32("PlayerListMenu")) {
        obj->mAttr.mWrap = true;
        obj->setFocus(1);
        int n = LobbyMan_mLobbyMan->getNumUsers();
        if (n <= 0) {
            ((cUIMenu*)obj)->setScrollableMenu(6);
        } else {
            ((cUIMenu*)obj)->setScrollableMenu(n);
        }
        mpMenu[0] = (cUIMenu*)obj;
    } else if (id == GetHashValue32("MenuChat")) {
        obj->setFocus(1);
        mpMenu[1] = (cUIMenu*)obj;
    } else if (id == GetHashValue32("Txt_Select")) {
        ((cUIText*)obj)->setUnicodeStringByID(GetHashValue32("kT_BTNSelect"));
    } else if (id == GetHashValue32("Txt_Options")) {
        ((cUIText*)obj)->setUnicodeStringByID(GetHashValue32("kT_BTNOptions"));
    } else if (id == GetHashValue32("Txt_Previous")) {
        ((cUIText*)obj)->setUnicodeStringByID(GetHashValue32("kT_BTNPrevious"));
    } else if (id == GetHashValue32("Txt_Buddies")) {
        ((cUIText*)obj)->setUnicodeStringByID(GetHashValue32("kT_BTNBuddies"));
    } else if (id == GetHashValue32("slider1")) {
        mpSlider1 = (cUIScrollBar*)obj;
        obj->mAttr.mOrientation = cUIThing::kORIENTATION_VERTICAL;
    } else if (id == GetHashValue32("TextScrollChat")) {
        mpTextScrollChat = (cUITextScroll*)obj;
    } else if (id == GetHashValue32("slider2")) {
        mpSlider2 = (cUIScrollBar*)obj;
        obj->mAttr.mOrientation = cUIThing::kORIENTATION_VERTICAL;
    }
    for (int i = 0; i < 6; i++) {
        sprintf(buf, "quality%d", i + 1);
        if (id == GetHashValue32(buf)) {
            mpQualityIcon[i] = obj;
            break;
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatechatroom", onWidgetEvent__16cFEStateChatRoomP8cUIThingUi);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
extern "C" void handleKeyboardText__16cFEStateChatRoom(cFEStateChatRoom* self);

/**
 * Handles the chat-room widgets: picking a player, scrolling the list, leaving the room and sending chat.
 *
 * kONNEXT on a player row (id = the row's player) does nothing for LobbyMan::getUserFlag's players; otherwise makes
 * that player's name the selected user (cFEStateNet::setTargetUser) and opens their options
 * (cFEStateNet::openUserPopup(.., 1)). kONGAINFOCUS / kONLOSEFOCUS on a "PlayerListItem%02d" row scroll the list
 * (cFEStateChatRoom::highlightRow with 1 / 0). kONPREV sets mbExiting, shows "kT_POPUP231ExitingRoom" (no buttons, id
 * 0x802) and leaves the room (LobbyMan::joinRoomAt(-1, 0)). kONMISC calls cFEStateNet::openMessenger unless mAttrState
 * bits 1-2 are set; kONKEYBOARDEND (keyboard done) sends the typed chat (cFEStateChatRoom::handleKeyboardText); the
 * rest go to the cFEStateNet handler. The parameter names are off: @p msg is the widget and @p ev the event.
 *
 * @param msg  the widget (On Tour pWidget)
 * @param ev  the widget event (On Tour Event)
 */
void cFEStateChatRoom::onWidgetEvent(cUIThing* msg, unsigned int ev)
{
    char buf[32];
    int i;
    switch (ev) {
    case cUIState::kONNEXT: {
        int id = msg->mMiscData;
        if (LobbyMan_mLobbyMan->getUserFlag(id) != 0) {
            return;
        }
        this->setTargetUser(LobbyMan_mLobbyMan->getUserName(id, 0));
        this->openUserPopup(getTargetUser(), 1);
        return;
    }
    case cUIState::kONGAINFOCUS:
        for (i = 0; i < 6; i++) {
            sprintf(buf, "PlayerListItem%02d", i);
            int hash = msg->mHashName;
            if (hash == GetHashValue32(buf)) {
                this->highlightRow(i, 1);
                return;
            }
        }
        cFEStateNet::onWidgetEvent(msg, ev);
        return;
    case cUIState::kONLOSEFOCUS:
        for (i = 0; i < 6; i++) {
            sprintf(buf, "PlayerListItem%02d", i);
            int hash = msg->mHashName;
            if (hash == GetHashValue32(buf)) {
                this->highlightRow(i, 0);
                return;
            }
        }
        cFEStateNet::onWidgetEvent(msg, ev);
        return;
    case cUIState::kONPREV: {
        mbExiting = 1;
        cScreenPopup* popup = (cScreenPopup*)this->createPopup();
        popup->info.meType = 0;
        int hash = GetHashValue32("kT_POPUP231ExitingRoom");
        popup->info.mbReceivePrev = 0;
        popup->info.mtMessage.ui = hash;
        popup->info.mtMessage.eType = 3;
        popup->info.miMiscData = 2050;
        this->showPopup((cScreenPopup*)popup);
        LobbyMan_mLobbyMan->joinRoomAt(-1, 0);
        return;
    }
    case cUIState::kONMISC:
        if ((mAttrState & 6) == 0) {
            this->openMessenger();
        }
        return;
    case cUIState::kONKEYBOARDEND:
        this->handleKeyboardText();
        return;
    }
    cFEStateNet::onWidgetEvent(msg, ev);
}
#endif

//100%
INCLUDE_ASM("fe/festatechatroom", handleKeyboardText__16cFEStateChatRoom);
#ifdef SKIP_ASM
static inline void* GetSession_001B33D8()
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
 * Sends what was typed in the chat room's keyboard: a chat line (keyboard id 4) or a private message (id 2).
 *
 * 4: LobbyMan::sendChatMessage(LobbyMan, the keyboard's mszEditString). 2: BuddyMan::sendMessage(BuddyMan, the name from cFEStateNet::getTargetUser
 * (mszTargetUser), the text), BuddyMan created or reconnected on demand.
 */
void cFEStateChatRoom::handleKeyboardText()
{
    cKeyboardPopup* keyboard = mpKeyboard;
    switch (keyboard->miMiscData) {
    case 4:
        LobbyMan_mLobbyMan->sendChatMessage(keyboard->mszEditString);
        break;
    case 2:
        ((BuddyMan*)GetSession_001B33D8())->sendMessage(this->getTargetUser(), mpKeyboard->mszEditString);
        break;
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatechatroom", onGainTransition__16cFEStateChatRoomb);
#ifdef SKIP_ASM
/**
 * Prepares the chat room the first time it opens: hides both scroll bars, focuses both menus, shows own info.
 *
 * The info is cFEStateChatRoom::selectPlayerByName with LobbyMan's mPersona.
 *
 * @param bFirstTime  nonzero the first time the state opens (On Tour bFirstTime)
 * @return 0
 */
bool cFEStateChatRoom::onGainTransition(bool bFirstTime)
{
    if (bFirstTime != 0) {
        int i;
        mpSlider1->setScrollVisibile(false);
        mpSlider2->setScrollVisibile(false);
        for (i = 0; i < 2; i++) {
            if (mpMenu[i] != 0) {
                mpMenu[i]->setFocus(1);
            }
        }
        this->selectPlayerByName(LobbyMan_mLobbyMan->mPersona.Str);
    }
    return false;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("fe/festatechatroom", onGainFocus__16cFEStateChatRoomP8cUIState);
#ifdef SKIP_ASM
/**
 * Refreshes the connection-quality icons (cFEStateChatRoom::updateQualityIcons), then runs the cFEStateNet onGainFocus (cFEStateNet::onGainFocus).
 *
 * @param pPrevState  the state that had focus before (On Tour pPrevState)
 */
void cFEStateChatRoom::onGainFocus(cUIState* pPrevState)
{
    updateQualityIcons();
    cFEStateNet::onGainFocus(pPrevState);
}
#endif

//100%
INCLUDE_ASM("fe/festatechatroom", onWidgetMenu__16cFEStateChatRoomP7cUIMenuUiUi);
#ifdef SKIP_ASM
/**
 * Tracks the chat room's menu scrolling: kSCROLLUPDATE stores the new first row of the player list or the chat menu.
 *
 * For mpMenu[0] the value goes to miMenuScroll[0] and the player list is refilled (cFEStateChatRoom::refreshPlayerList(this, 0)); for
 * mpMenu[1] it goes to miMenuScroll[1].
 *
 * @param sender  the menu (On Tour pMenu)
 * @param event  the menu event (On Tour Event)
 * @param value  the new scroll index (On Tour index)
 * @return always 0x101
 */
int cFEStateChatRoom::onWidgetMenu(cUIMenu* sender, unsigned int event, unsigned int value)
{
    if (event == cUIMenu::kSCROLLUPDATE) {
        if (sender == (void*)mpMenu[0]) {
            miMenuScroll[0] = value;
            this->refreshPlayerList(0);
            return 257;
        }
        if (sender == (void*)mpMenu[1]) {
            miMenuScroll[1] = value;
        }
    }
    return 257;
}
#endif

//100%
INCLUDE_ASM("fe/festatechatroom", onUserActionsPopupEvent__16cFEStateChatRoomP8cUIStatei);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).

/**
 * Handles the chat room's 5-option user-actions popup (id 2059): challenge, message, messenger, block, report.
 *
 * The player is mszTargetUser (cFEStateNet::getTargetUser). kONSCREENPOPUPOPTION0 challenges him (cFEStateNet::challengePlayer); OPTION1 closes
 * the popup and reads or sends messages (cFEStateNet::openPlayerMessages); OPTION2 adds/removes him in the messenger (cFEStateNet::toggleBuddy)
 * and OPTION3 blocks/unblocks (cFEStateNet::toggleBlockPlayer), both showing "MaxBuddiesExceeded" (cFEStateNet::showMaxBuddiesPopup) on
 * kBuddyRosterFull, else closing the popup; OPTION4 clears mUserPopupOpen, reports him for abuse (LobbyMan::reportAbuse) and
 * shows the button-less "kT_POPUP235SubmittingAbuse" popup (id 2053, no back), then also reaches
 * cFEStateNet::onPopupEvent. The existing comment calls this a memory-card result
 * handler.
 *
 * @param popup  the popup state
 * @param kind  popup event (kONSCREENPOPUPOPTION0 + chosen option, kONSCREENPOPUPPREV back, kONPOPUPDESTROY gone)
 */
void cFEStateChatRoom::onUserActionsPopupEvent(cUIState* popup, int kind)
{
    eBuddyRosterError messengerErr;
    eBuddyRosterError blockErr;
    switch (kind) {
    case cUIState::kONSCREENPOPUPOPTION0:
        this->challengePlayer(this->getTargetUser(), popup, kind, 0);
        break;
    case cUIState::kONSCREENPOPUPOPTION1:
        cFEStateNet::onPopupEvent(popup, kind);
        this->openPlayerMessages(this->getTargetUser(), popup, kind);
        break;
    case cUIState::kONSCREENPOPUPOPTION2:
        toggleBuddy(this->getTargetUser(), &messengerErr);
        if (messengerErr == kBuddyRosterFull) {
            this->showMaxBuddiesPopup();
        } else {
            cFEStateNet::onPopupEvent(popup, kind);
        }
        break;
    case cUIState::kONSCREENPOPUPOPTION3:
        toggleBlockPlayer(this->getTargetUser(), &blockErr);
        if (blockErr == kBuddyRosterFull) {
            this->showMaxBuddiesPopup();
        } else {
            cFEStateNet::onPopupEvent(popup, kind);
        }
        break;
    case cUIState::kONSCREENPOPUPOPTION4: {
        mUserPopupOpen = 0;
        LobbyMan* mc = LobbyMan_mLobbyMan;
        mc->reportAbuse(this->getTargetUser());
        cScreenPopup* abusePopup = (cScreenPopup*)this->createPopup();
        abusePopup->info.meType = 0;
        abusePopup->info.mtMessage.ui = GetHashValue32("kT_POPUP235SubmittingAbuse");
        abusePopup->info.mtMessage.eType = 3;
        abusePopup->info.miMiscData = 2053;
        abusePopup->info.mbReceivePrev = 0;
        this->showPopup((cScreenPopup*)abusePopup);
    }
    default:
        cFEStateNet::onPopupEvent(popup, kind);
        break;
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("fe/festatechatroom", onChallengeSetupPopupEvent__16cFEStateChatRoomP8cUIStatei);
#ifdef SKIP_ASM
/**
 * Handles events from the challenge setup popup (id 2048) in the chat room: kONSCREENPOPUPOPTION0 opens rider select.
 *
 * On kONSCREENPOPUPOPTION0 marks the popups on the engine's state stack for removal (cUIStateStack::popToFloor,
 * stopping at a state with bit 15 of mAttrState set) and pushes a new cFEStateOnlineCharacterSelect; other events go to
 * cFEStateNet::onPopupEvent. cFEStateChatRoom::onChallengeReceivedPopupEvent has the same body.
 *
 * @param popup  the popup state
 * @param event  popup event (kONSCREENPOPUPOPTION0 + chosen option, kONSCREENPOPUPPREV back, kONPOPUPDESTROY gone)
 */
void cFEStateChatRoom::onChallengeSetupPopupEvent(cUIState* popup, int event)
{
    if (event == cUIState::kONSCREENPOPUPOPTION0) {
        mpEngine->mStateStack.popToFloor();
        pushState(new ("cFEStateOnlineCharacterSelect", 0x100, 0) cFEStateOnlineCharacterSelect(mpEngine));
    } else {
        cFEStateNet::onPopupEvent(popup, event);
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("fe/festatechatroom", onChallengeReceivedPopupEvent__16cFEStateChatRoomP8cUIStatei);
#ifdef SKIP_ASM
/**
 * Handles events from the received-challenge popup (id 2049) in the chat room: kONSCREENPOPUPOPTION0 opens rider
 * select.
 *
 * Same body as cFEStateChatRoom::onChallengeSetupPopupEvent: on kONSCREENPOPUPOPTION0 cUIStateStack::popToFloor on the engine's state stack and a new
 * cFEStateOnlineCharacterSelect; other events go to cFEStateNet::onPopupEvent.
 *
 * @param popup  the popup state
 * @param event  popup event (kONSCREENPOPUPOPTION0 + chosen option, kONSCREENPOPUPPREV back, kONPOPUPDESTROY gone)
 */
void cFEStateChatRoom::onChallengeReceivedPopupEvent(cUIState* popup, int event)
{
    if (event == cUIState::kONSCREENPOPUPOPTION0) {
        mpEngine->mStateStack.popToFloor();
        pushState(new ("cFEStateOnlineCharacterSelect", 0x100, 0) cFEStateOnlineCharacterSelect(mpEngine));
    } else {
        cFEStateNet::onPopupEvent(popup, event);
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("fe/festatechatroom", onPopupEvent__16cFEStateChatRoomP8cUIStateUi);
#ifdef SKIP_ASM
/**
 * Hands a popup's event in the chat room to the handler for that popup's id.
 *
 * 0x80B cFEStateChatRoom::onUserActionsPopupEvent, 0x800 cFEStateChatRoom::onChallengeSetupPopupEvent, 0x801 cFEStateChatRoom::onChallengeReceivedPopupEvent, any other the cFEStateNet handler (cFEStateNet::onPopupEvent).
 *
 * @param pPopup  the popup state that sent the event (On Tour pPopup)
 * @param Event  the popup event (On Tour Event)
 */
void cFEStateChatRoom::onPopupEvent(cUIState* pPopup, unsigned int Event)
{
    switch ((unsigned int)pPopup->miMiscData) {
    case 2059:
        this->onUserActionsPopupEvent(pPopup, Event);
        break;
    case 0x800:
        this->onChallengeSetupPopupEvent(pPopup, Event);
        break;
    case 2049:
        this->onChallengeReceivedPopupEvent(pPopup, Event);
        break;
    default:
        cFEStateNet::onPopupEvent(pPopup, Event);
        break;
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatechatroom", onInputBegin__16cFEStateChatRoomP8cUIInput);
#ifdef SKIP_ASM
/**
 * Opens the chat keyboard when L1 is pressed in the chat room.
 *
 * When the input's slot 27 (isLShift1) is set, opens the keyboard (cFEStateNet::openKeyboardWithLabelID) titled "kT_POPUP235Chat", empty, at
 * most 63 characters, as a regular keyboard (meType 0) with key 0x4B included and mbReferEventsToParent set.
 *
 * @param obj  the input (On Tour cUIInput* pInput)
 * @return true when the keyboard was opened (input consumed), else false
 */
bool cFEStateChatRoom::onInputBegin(cUIInput* obj)
{
    if (obj->isLShift1() != 0) {
        this->openKeyboardWithLabelID(0, GetHashValue32("kT_POPUP235Chat"), "", 0, 4, 0x3F);
        mpKeyboard->meType = 0;
        mpKeyboard->setIncludeQuickKeyRow(true);
        mpKeyboard->setIncludeKey(75, 1, eKeyStateType_Both);
        mpKeyboard->mbReferEventsToParent = 1;
        return true;
    }
    return false;
}
#endif

//100%
INCLUDE_ASM("fe/festatechatroom", selectPlayerByName__16cFEStateChatRoomPv);
#ifdef SKIP_ASM
/**
 * Selects the named player in the chat room's "PlayerListMenu".
 *
 * Only with a screen; compares @p name with each room player's name (LobbyMan::getUserName) exactly (strcmp) and does
 * nothing when none matches.
 *
 * @param name  the player name
 */
void cFEStateChatRoom::selectPlayerByName(void* name)
{
    if (mpScreen != 0) {
        int sel = -1;
        int i = 0;
        int n = LobbyMan_mLobbyMan->getNumUsers();
        for (; i < n; i++) {
            if (strcmp(LobbyMan_mLobbyMan->getUserName(i, 0), (const char*)name) == 0) {
                sel = i;
                break;
            }
        }
        if (sel >= 0) {
            ((cUIMenu*)mpScreen->getObjectByHashName(GetHashValue32("PlayerListMenu")))->setSelectedByIndex(sel);
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatechatroom", onNetEvent__16cFEStateChatRoomiPv);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).

/**
 * Handles online events in the chat room (cFEStateChatRoom's vtable entry 31).
 *
 * 224 (player list changed) and kNetEvent_RankListUpdate rebuild the player list and re-select mszPlayerName
 * (cFEStateChatRoom::refreshPlayerList(.., 1); 224 selects a saved copy again with cFEStateChatRoom::selectPlayerByName). kNetEvent_RoomSelected pushes a
 * cFEStateLobbyMenu when not in a room (LobbyMan::getRoomName), else rebuilds the list. 232 shows "kT_POPUP235Abuse" (OK, id
 * 2052). kNetEvent_Chat adds a chat line (cFEStateChatRoom::addChatLine) unless mbExiting. 234-240, kNetEvent_BuddyRosterUpdate,
 * kNetEvent_BuddyAdd and kNetEvent_BuddyDelete refresh the user-actions popup (cFEStateNet::refreshUserPopup(.., mszTargetUser, 1));
 * anything else does that and goes to cFEStateNet::onNetEvent.
 *
 * @param msgId  event type
 * @param data  the event
 * @return 0, or cFEStateNet::onNetEvent's result
 */
int cFEStateChatRoom::onNetEvent(int msgId, void* data)
{
    switch (msgId) {
    case 0xE0: {
        char buf[32];
        strcpy(buf, (char*)&mszPlayerName);
        refreshPlayerList(1);
        selectPlayerByName(buf);
        break;
    }
    case kNetEvent_RoomSelected:
        if (getRoomName__8LobbyMan(LobbyMan_mLobbyMan) == 0) {
            pushState(new ("cFEStateLobbyMenu", 0, 0) cFEStateLobbyMenu(mpEngine));
            break;
        }
        refreshPlayerList(1);
        break;
    case 232: {
        cScreenPopup* popup = (cScreenPopup*)this->createPopup();
        cPopupInfo* sub = &popup->info;
        popup->info.meType = 1;
        popup->info.mtMessage.ui = GetHashValue32("kT_POPUP235Abuse");
        popup->info.mtMessage.eType = 3;
        sub->setPopupOptionNames2(0, GetHashValue32("kT_BTNOK"));
        popup->info.miMiscData = 2052;
        this->showPopup(popup);
        break;
    }
    case kNetEvent_Chat:
        if (mbExiting == 0) {
            addChatLine((online_ChatEvent*)data);
        }
        break;
    case kNetEvent_RankListUpdate:
        refreshPlayerList(1);
        break;
    case 234: case 235: case 236: case 237: case 238: case 239: case 0xF0:
    case kNetEvent_BuddyRosterUpdate: case kNetEvent_BuddyAdd: case kNetEvent_BuddyDelete:
        this->refreshUserPopup(getTargetUser(), 1);
        break;
    default:
        this->refreshUserPopup(getTargetUser(), 1);
        return cFEStateNet::onNetEvent(msgId, data);
    }
    return 0;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("fe/festatechatroom", updateQualityIcons__16cFEStateChatRoom);
#ifdef SKIP_ASM
// tLobbyStats (online/lobbyman.h) with room to spare: its member names.
/**
 * Updates the chat room's 6 connection-quality icons for the visible player rows.
 *
 * Row i shows player miMenuScroll[0] + i. Its mpQualityIcon[i] is hidden past the end of the list or when the player's
 * user-list flag (bit 21, LobbyMan::getUserFlag) is set; otherwise it is shown and drawn as meter i (showQualityMeter) from the
 * player's mPing (LobbyMan::getUserInfo). The "PlayerListItem%02d" name it formats for each row is not
 * used.
 *
 */
void cFEStateChatRoom::updateQualityIcons()
{
    char buf[32];
    tLobbyStats info;
    int n = LobbyMan_mLobbyMan->getNumUsers();
    int i;
    for (i = 0; i < 6; i++) {
        int idx = miMenuScroll[0] + i;
        sprintf(buf, "PlayerListItem%02d", i);
        if (idx < n) {
            int userListFlag = LobbyMan_mLobbyMan->getUserFlag(idx);
            mpQualityIcon[i]->setVisible(1);
            if (userListFlag != 0) {
                mpQualityIcon[i]->setVisible(0);
            } else {
                LobbyMan_mLobbyMan->getUserInfo(idx, &info);
                showQualityMeter(mpScreen, i, info.mPing);
            }
        } else {
            mpQualityIcon[i]->setVisible(0);
        }
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("fe/festatechatroom", highlightRow__16cFEStateChatRoomii);
#ifdef SKIP_ASM
struct cUIText;

static inline cUIText* Get1B3D20(cUIState* self, char* name)
{
    return (cUIText*)self->mpScreen->getObjectByHashName(GetHashValue32(name));
}

/**
 * Highlights a row of the chat room's player list and shows that player's info.
 *
 * Only with a screen. First updates the list's scroll bar (cUIScrollBar::setValues on mpSlider1 with miMenuScroll[0], 6
 * rows and the player count). Returns when row "PlayerListItem%02d" is missing for an index 0-5. Otherwise colours the
 * 6 rows black (vtable entry 11, setColour) and, when "hl" exists, hides it (@p on 0) or moves it to row
 * "whitebar%02d"'s absolute position plus (2, 3) (cUIThing::getAbsPosition), shows it, shows the row's player (cFEStateChatRoom::showSelectedPlayer with
 * the row's miMiscData) and colours the row white.
 *
 * @param idx  the visible row (0-5; -1 for none)
 * @param on  non-zero to show the highlight
 */
void cFEStateChatRoom::highlightRow(int idx, int on)
{
    char name[32];
    if (mpScreen == 0) {
        return;
    }
    sprintf(name, "PlayerListItem%02d", idx);
    cUIText* sel = Get1B3D20(this, name);
    mpSlider1->setValues(miMenuScroll[0], 6, LobbyMan_mLobbyMan->getNumUsers());
    if (sel == 0) {
        if (idx >= 0) {
            if (idx < 6) {
                return;
            }
        }
    }
    int i;
    for (i = 0; i < 6; i++) {
        sprintf(name, "PlayerListItem%02d", i);
        Get1B3D20(this, name)->setColour(tARGB(1.0f, 0.0f, 0.0f, 0.0f));
    }
    cUIText* hl = Get1B3D20(this, "hl");
    if (hl == 0) {
        return;
    }
    if (on == 0) {
        hl->setVisible(0);
        return;
    }
    sprintf(name, "whitebar%02d", idx);
    cUIText* whiteBar = Get1B3D20(this, name);
    if (whiteBar == 0) {
        return;
    }
    t3Vector pos;
    whiteBar->getAbsPosition(&pos);
    pos.x += 2.0f;
    pos.y += 3.0f;
    hl->mPosition = pos;
    hl->setVisible(1);
    showSelectedPlayer(sel->mMiscData);
    sel->setColour(tARGB(1.0f, 1.0f, 1.0f, 1.0f));
}
#endif
