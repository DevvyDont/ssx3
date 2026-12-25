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
#include "be/be.h"
#include "be/beintcharacter.h"
#include "be/beintmission.h"
#include "be/beintplayer.h"
#include "be/beintstat.h"
#include "online/connman.h"
#include "online/setupman.h"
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
struct cUIScreen;
extern "C" int getRoomName__8LobbyMan(void* self);
extern "C" void* __29cFEStateOnlineCharacterSelectP9cUIEngine(cFEStateOnlineCharacterSelect* self,
        cUIEngine* a1);
void func_001A94D8(void* self);
extern int cFEStateChallengePopup_raceSetup;
extern "C" void setCurrentEntryByIndex__10cUIListBoxi(void* self, int a1);
extern "C" unsigned char cUIListBox_addEntryByAsciiString(void* self, const char* text, int data);
#endif

//100%
INCLUDE_ASM("fe/festateonlinecharacterselect", findOnlineCharacterRow);
#ifdef SKIP_ASM
/**
 * Returns the row of a character id in the online rider list (the 10-entry table cFEStateCharSelect::characterOrder).
 *
 * cFEStateCharSelect::characterOrder holds the character ids in list order: 4, 0, 8, 5, 9, 6, 7, 3, 2, 1.
 * cFEStateOnlineCharacterSelect::onWidgetCreate uses it to select the player's rider in "LBChallengerSelect".
 *
 * @param characterId  the character id
 * @return the row, or -1 when the id is not in the table
 */
extern "C" int findOnlineCharacterRow(int characterId)
{
    int i;
    for (i = 0; i < 10; i++) {
        if (characterId == cFEStateCharSelect::characterOrder[i]) {
            return i;
        }
    }
    return -1;
}
#endif

//100%
INCLUDE_ASM("fe/festateonlinecharacterselect", __29cFEStateOnlineCharacterSelectP9cUIEngine);
#ifdef SKIP_ASM
// PORT: cFEStateNet::cFEStateNet takes (self, a1, a2); the unit declares it with one arg

/**
 * Constructs the online rider-select state.
 *
 * Runs the cFEStateNet constructor (cFEStateNet::cFEStateNet) with no parent, stores cFEStateOnlineCharacterSelect_vtbl, sets
 * mbConfirmed (input blocked until the screen opens), mHashName 0x41 and clears miConfirmCtrl.
 *
 * @param pEngine  the UI engine (On Tour cUIState's pEngine)
 */
cFEStateOnlineCharacterSelect::cFEStateOnlineCharacterSelect(cUIEngine* pEngine) : cFEStateNet(pEngine, 0)
{
    mbConfirmed = 1;
    mHashName = 65;
    miConfirmCtrl = 0;
}
#endif

//100%
INCLUDE_ASM("fe/festateonlinecharacterselect", onCreateScreen__29cFEStateOnlineCharacterSelect);
#ifdef SKIP_ASM
extern "C" void setRiderStatsPanel__29cFEStateOnlineCharacterSelectiii(cFEStateOnlineCharacterSelect* self, int index, int a2, int a3);

/**
 * Creates the "245online_char_select" screen: clears miCharID, adds and plays the screen and resets all 30 rows.
 *
 * Each row i is reset with cFEStateOnlineCharacterSelect::setRiderStatsPanel(self, i, 1, 0).
 */
void cFEStateOnlineCharacterSelect::onCreateScreen()
{
    int i;
    miCharID = 0;
    cUIEngine* engine = mpEngine;
    cUIScreen* screen = (cUIScreen*)engine->addScreenByHashName(this, GetHashValue32("245online_char_select"), 0);
    mpScreen = screen;
    if (screen != 0) {
        screen->playFrame(0, 0);
    }
    for (i = 0; i < 30; i++) {
        this->setRiderStatsPanel(i, 1, 0);
    }
}
#endif

//100%
INCLUDE_ASM("fe/festateonlinecharacterselect", onUpdate__29cFEStateOnlineCharacterSelect);
#ifdef SKIP_ASM
/**
 * Updates the online rider-select state: just the cFEStateNet update (cFEStateNet::onUpdate).
 */
void cFEStateOnlineCharacterSelect::onUpdate()
{
    cFEStateNet::onUpdate();
}
#endif

//100%
INCLUDE_ASM("fe/festateonlinecharacterselect", onGainTransition__29cFEStateOnlineCharacterSelectb);
#ifdef SKIP_ASM
extern "C" void showOnlyRiderStats__29cFEStateOnlineCharacterSelectii(cFEStateOnlineCharacterSelect* self, int sel, int flag);
extern "C" void showOpponentRiderName__29cFEStateOnlineCharacterSelecti(cFEStateOnlineCharacterSelect* self, int index);
extern "C" void showPlayerNamesAndRanks__29cFEStateOnlineCharacterSelect(cFEStateOnlineCharacterSelect* self);

/**
 * Prepares the rider-select screen the first time it opens: shows the current pick and unlocks input.
 *
 * Shows the rider picked in "LBChallengerSelect" (cFEStateOnlineCharacterSelect::showOnlyRiderStats(.., 0)); when the network options' word at +0x32C is
 * not negative, also applies and shows that rider (cFEStateOnlineCharacterSelect::showOpponentRiderName, cFEStateOnlineCharacterSelect::showOnlyRiderStats(.., 1)); then cFEStateOnlineCharacterSelect::showPlayerNamesAndRanks and
 * clears mbConfirmed.
 *
 * @param bFirstTime  nonzero the first time the state opens (On Tour bFirstTime)
 * @return 0
 */
bool cFEStateOnlineCharacterSelect::onGainTransition(bool bFirstTime)
{
    if (bFirstTime != 0) {
        this->showOnlyRiderStats(mpLBChallengerSelect->getCurrentEntryData(), 0);
        SSXApp->BE->getInterface(7);
        tBENetworkDB* net = &cBENetworkInterface_networkOpt;
        if (net->OpponentCharacterID >= 0) {
            this->showOpponentRiderName(net->OpponentCharacterID);
            this->showOnlyRiderStats(net->OpponentCharacterID, 1);
        }
        this->showPlayerNamesAndRanks();
        mbConfirmed = 0;
    }
    return false;
}
#endif

//100%
INCLUDE_ASM("fe/festateonlinecharacterselect", onWidgetCreate__29cFEStateOnlineCharacterSelectP8cUIThing);
#ifdef SKIP_ASM
struct cUIText;

static inline int IsHash_001B10F8(int id, char* name) { return id == GetHashValue32(name); }

/**
 * Sets up the rider-select widgets as the screen creates them.
 *
 * "LBChallengerSelect" loses attribute bit 0, gets the ten riders' names (cBECharacterInterface::getShortNameByCharacter on the character interface
 * for each id in cFEStateCharSelect::characterOrder), becomes visible, is preset to the player's current rider (stored
 * in miCharID) and is kept in mpLBChallengerSelect (then slot 24 with 1). "TextOpponentSelect" gets the str_sp text
 * and colour (1, 0, 0, 0).
 *
 * @param pWidget  the widget being created (On Tour pWidget)
 */
void cFEStateOnlineCharacterSelect::onWidgetCreate(cUIThing* pWidget)
{
    cUIText* text = (cUIText*)pWidget;
    cUIListBox* box = static_cast<cUIListBox*>(pWidget);
    if (IsHash_001B10F8(text->mHashName, "LBChallengerSelect")) {
        text->mAttr.mOrientation = cUIThing::kORIENTATION_HORIZONTAL;
        int i;
        for (i = 0; i < 10; i++) {
            cUIListBox_addEntryByAsciiString(text,
                                             (const char*)((cBECharacterInterface*)cBE::getBE()->getInterface(
                    2))->getShortNameByCharacter(cFEStateCharSelect::characterOrder[i], 0),
                                             cFEStateCharSelect::characterOrder[i]);
        }
        text->mAttr.mOrientation = cUIThing::kORIENTATION_HORIZONTAL;
        box->setVisible(1);
        int id = ((cBENewPlayerInterface*)SSXApp->BE->getInterface(1))->getPlayerCharID(0);
        miCharID = id;
        setCurrentEntryByIndex__10cUIListBoxi(text, (unsigned char)findOnlineCharacterRow(id));
        mpLBChallengerSelect = box;
        box->setUseStaticColour(true);
    } else if (IsHash_001B10F8(text->mHashName, "TextOpponentSelect")) {
        text->setAsciiString(" ");
        text->setColour(tARGB(1.0f, 0.0f, 0.0f, 0.0f));
    }
}
#endif

//100%
INCLUDE_ASM("fe/festateonlinecharacterselect", onWidgetEvent__29cFEStateOnlineCharacterSelectP8cUIThingUi);
#ifdef SKIP_ASM
extern "C" void moveFrameLayer__29cFEStateOnlineCharacterSelectii(cFEStateOnlineCharacterSelect* self, int on, int a2);


static inline int IsHash1B1280(int id, char* name) { return id == GetHashValue32(name); }

/**
 * Handles the rider-select widgets: confirm the pick, back out or cancel, and preview a changed pick.
 *
 * A null widget is ignored. kONNEXT, unless already confirmed or without the online game cSetupMan::mSetupMan: resets
 * the player interface (cBENewPlayerInterface::setPlayerCheatCharID, then its slot 1) when the pick differs from
 * miCharID, sends the pick (cSetupMan::confirmCharacter), records mCurrentCtrl in miConfirmCtrl, makes the widget static, locks the
 * screen (cFEStateOnlineCharacterSelect::moveFrameLayer(1, 0)) and sets mbConfirmed. kONPREV asks "kT_POPUPCMNCancelChallenge" (yes / no, id 0x838)
 * before a pick is confirmed, else withdraws it (cSetupMan::unconfirmCharacter), unlocks and clears mbConfirmed. kONCHANGE on
 * "LBChallengerSelect" previews the pick (cSetupMan::highlightCharacter, cFEStateOnlineCharacterSelect::showOnlyRiderStats) and then also falls through to the cFEStateNet
 * handler like every other event.
 *
 * @param pWidget  the widget (On Tour pWidget); null is ignored
 * @param msg  the widget event (On Tour Event)
 */
void cFEStateOnlineCharacterSelect::onWidgetEvent(cUIThing* pWidget, unsigned int msg)
{
    cUIThing* obj = pWidget;
    if (obj == 0) {
        return;
    }
    switch (msg) {
    case cUIState::kONNEXT:
        if (mbConfirmed != 0) {
            return;
        }
        if (cSetupMan::mSetupMan == 0) {
            return;
        }
        if (miCharID != mpLBChallengerSelect->getCurrentEntryData()) {
            cBENewPlayerInterface* iface = (cBENewPlayerInterface*)SSXApp->BE->getInterface(1);
            iface->setPlayerCheatCharID(0, 0);
            iface->submit();
        }
        {
            cSetupMan* mgr = (cSetupMan*)cSetupMan::mSetupMan;
            mgr->confirmCharacter(mpLBChallengerSelect->getCurrentEntryData());
        }
        miConfirmCtrl = mCurrentCtrl;
        obj->setStatic(1);
        this->moveFrameLayer(1, 0);
        mbConfirmed = 1;
        break;
    case cUIState::kONPREV:
        if (mbConfirmed == 0) {
            cScreenPopup* popup = (cScreenPopup*)this->createPopup();
            popup->info.meType = 2;
            cPopupInfo* sub = &popup->info;
            popup->info.mtMessage.ui = GetHashValue32("kT_POPUPCMNCancelChallenge");
            popup->info.mtMessage.eType = 3;
            sub->setPopupOptionNames2(0, GetHashValue32("kT_CMNYes"));
            sub->setPopupOptionNames2(1, GetHashValue32("kT_CMNNo"));
            popup->info.miMiscData = 2104;
            popup->info.miDefaultOption = 1;
            this->showPopup(popup);
        } else {
            ((cSetupMan*)cSetupMan::mSetupMan)->unconfirmCharacter();
            obj->setStatic(0);
            this->moveFrameLayer(0, 0);
            mbConfirmed = 0;
        }
        break;
    case cUIState::kONCHANGE:
        if (IsHash1B1280(obj->mHashName, "LBChallengerSelect")) {
            cSetupMan* mgr = (cSetupMan*)cSetupMan::mSetupMan;
            mgr->highlightCharacter(mpLBChallengerSelect->getCurrentEntryData());
            this->showOnlyRiderStats(mpLBChallengerSelect->getCurrentEntryData(), 0);
        }
    default:
        cFEStateNet::onWidgetEvent(pWidget, msg);
        break;
    }
}
#endif

//100%
INCLUDE_ASM("fe/festateonlinecharacterselect", fillHelpPopup__29cFEStateOnlineCharacterSelectP20cFEStateNetHelpPopup);
#ifdef SKIP_ASM
/**
 * Fills the online rider-select screen's help popup (cFEStateOnlineCharacterSelect's vtable entry 25).
 *
 * 3 options; title "kT_HELP245SelectCharacter", one description line, options ChangeCharacter (4),
 * SelectCharacterButton (0) and Previous (1).
 *
 * @param popup  the cFEStateNetHelpPopup to fill
 */
void cFEStateOnlineCharacterSelect::fillHelpPopup(cFEStateNetHelpPopup* popup)
{
    popup->setNumHelpOptions(3);
    popup->muiScreenName = GetHashValue32("kT_HELP245SelectCharacter");
    popup->setDescription(0, GetHashValue32("kT_HELP245SelectCharacterMessage"));
    popup->setOption(0, GetHashValue32("kT_HELP245ChangeCharacter"), 4);
    popup->setOption(1, GetHashValue32("kT_HELP245SelectCharacterButton"), 0);
    popup->setOption(2, GetHashValue32("kT_HELPCmnPrevious"), 1);
}
#endif

//100%
INCLUDE_ASM("fe/festateonlinecharacterselect", onInputBegin__29cFEStateOnlineCharacterSelectP8cUIInput);
#ifdef SKIP_ASM
/**
 * Filters input on the rider-select screen: once the pick is confirmed (or with no online game) only "previous"
 * passes.
 *
 * @param obj  the input (On Tour cUIInput* pInput)
 * @return 1 to swallow the input (confirmed or no cSetupMan::mSetupMan, and not isPrevious, slot 6), else 0
 */
bool cFEStateOnlineCharacterSelect::onInputBegin(cUIInput* obj)
{
    if (mbConfirmed != 0 || cSetupMan::mSetupMan == 0) {
        return !obj->isPrevious();
    }
    return false;
}
#endif

//100%
INCLUDE_ASM("fe/festateonlinecharacterselect", onNetEvent__29cFEStateOnlineCharacterSelectiPv);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).

/**
 * Handles online events on the rider-select screen (cFEStateOnlineCharacterSelect's vtable entry 31).
 *
 * 243: when the opponent's rider is known (cBENetworkInterface_networkOpt.OpponentCharacterID >= 0) shows its name
 * (cFEStateOnlineCharacterSelect::showOpponentRiderName) and stats panel (cFEStateOnlineCharacterSelect::showOnlyRiderStats(.., 1)). 245 raises and 247 lowers the challenger's frame
 * (cFEStateOnlineCharacterSelect::moveFrameLayer(.., 1 / 0, 1)). 238, 241, 248, 250, 274 and 275 show cFEStateNet::showChallengeLostPopup's error popup. 246 pushes a new
 * cFEStateBraggingRights (cFEStateBraggingRights::cFEStateBraggingRights). 268 pushes a new cFEStateChatRoom when in a room (LobbyMan::getRoomName) and
 * cFEStateChallengePopup_raceSetup is 0, else a cFEStateOnlineMainMenu. 224 is ignored; anything else goes to cFEStateNet::onNetEvent. The existing
 * comment's "profile list" does not match the body.
 *
 * @param eventType  event type
 * @param eventData  the event
 * @return 0, or cFEStateNet::onNetEvent's result
 */
int cFEStateOnlineCharacterSelect::onNetEvent(int eventType, void* eventData)
{
    void* obj;
    switch (eventType) {
    case 243:
        SSXApp->BE->getInterface(7);
        if (cBENetworkInterface_networkOpt.OpponentCharacterID >= 0) {
            showOpponentRiderName(cBENetworkInterface_networkOpt.OpponentCharacterID);
            showOnlyRiderStats(cBENetworkInterface_networkOpt.OpponentCharacterID, 1);
        }
        break;
    case 245:
        moveFrameLayer(1, 1);
        break;
    case 247:
        moveFrameLayer(0, 1);
        break;
    case 238: case 241: case 0xF8: case 250: case 274: case 275:
        this->showChallengeLostPopup(eventType);
        break;
    case 246:
        pushState(new ("cFEStateBraggingRights", 0, 0)
            cFEStateBraggingRights(mpEngine));
        break;
    case 268:
        if (getRoomName__8LobbyMan(LobbyMan_mLobbyMan) != 0 && cFEStateChallengePopup_raceSetup == 0) {
            obj = new ("cFEStateChatRoom", 0, 0) cFEStateChatRoom(mpEngine);
        } else {
            obj = new ("cFEStateOnlineMainMenu", 0, 0) cFEStateOnlineMainMenu(mpEngine);
        }
        pushState((cUIState*)obj);
        break;
    default:
        return cFEStateNet::onNetEvent(eventType, eventData);
    case 0xE0:
        break;
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("fe/festateonlinecharacterselect", showOpponentRiderName__29cFEStateOnlineCharacterSelecti);
#ifdef SKIP_ASM
struct cUIText;

/**
 * Shows the opponent's rider name in "TextOpponentSelect".
 *
 * Only with a screen. Makes the text visible (not null-checked) and sets it to the name cBECharacterInterface::getShortNameByCharacter returns for the
 * character id (back-end interface 2).
 *
 * @param player  the opponent's character id
 */
void cFEStateOnlineCharacterSelect::showOpponentRiderName(int player)
{
    if (mpScreen != 0) {
        const char* str = (const char*)((cBECharacterInterface*)cBE::getBE()->getInterface(
                2))->getShortNameByCharacter(player, 0);
        cUIText* text = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32("TextOpponentSelect"));
        ((cUIThing*)text)->setVisible(1);
        text->setAsciiString(str);
    }
}
#endif

//100%
INCLUDE_ASM("fe/festateonlinecharacterselect", showPlayerNamesAndRanks__29cFEStateOnlineCharacterSelect);
#ifdef SKIP_ASM
struct cUIText;
// PORT: usprintf is a varargs formatter (buf, fmt, ...); the unit declares a 3-arg view
extern "C" void usprintf_1B1808(char* buf, const char* fmt, ...) __asm__("usprintf");

static inline unsigned short* Loc1B1808(char* name)
{
    cFELocale* obj = SSXApp->FELocale;
    return obj->getStringByHash(GetHashValue32(name));
}

/**
 * Shows both players' names and rankings on the rider-select screen.
 *
 * Only with a screen. "TextPlayerName" gets LobbyMan_mLobbyMan->mPersona, "TextChallengerName" mOpponent,
 * "TextPlayerRank" and "TextChallengerRank" "kT_OVRCMNRanking %d" with mStats.mRank and mOpponentStats.mRank; each text
 * found is made visible.
 */
void cFEStateOnlineCharacterSelect::showPlayerNamesAndRanks()
{
    char buf[0x100];
    if (mpScreen == 0) {
        return;
    }
    cUIText* textObj = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32("TextPlayerName"));
    if (textObj != 0) {
        textObj->setAsciiString((LobbyMan_mLobbyMan->mPersona.Str));
        textObj->setVisible(1);
    }
    textObj = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32("TextChallengerName"));
    if (textObj != 0) {
        textObj->setAsciiString((LobbyMan_mLobbyMan->mOpponent.Str));
        textObj->setVisible(1);
    }
    textObj = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32("TextPlayerRank"));
    if (textObj != 0) {
        LobbyMan* mgr = LobbyMan_mLobbyMan;
        unsigned short* name = Loc1B1808("kT_OVRCMNRanking");
        usprintf_1B1808(buf, "%s %d", name, mgr->mStats.mRank);
        textObj->setUnicodeString((const unsigned short*)buf);
        textObj->setVisible(1);
    }
    textObj = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32("TextChallengerRank"));
    if (textObj != 0) {
        LobbyMan* mgr = LobbyMan_mLobbyMan;
        unsigned short* name = Loc1B1808("kT_OVRCMNRanking");
        usprintf_1B1808(buf, "%s %d", name, mgr->mOpponentStats.mRank);
        textObj->setUnicodeString((const unsigned short*)buf);
        textObj->setVisible(1);
    }
}
#endif

//100%
INCLUDE_ASM("fe/festateonlinecharacterselect", moveFrameLayer__29cFEStateOnlineCharacterSelectii);
#ifdef SKIP_ASM
struct cUIText;

/**
 * Moves the player's or the challenger's frame two draw layers up or down.
 *
 * Picks "frameChallenger" when @p highlight is set (and then also sets "TextOpponentSelect"'s colour, vtable entry 11,
 * without a null check) or "framePlayer" otherwise, and adds or subtracts 2 from its draw layer (mLayer, bits 8-12 of
 * mAttr, through getDrawLayer / setDrawLayer; wraps within the 5 bits).
 *
 * @param up  non-zero to move up, 0 to move down
 * @param highlight  non-zero for the challenger's frame
 */
void cFEStateOnlineCharacterSelect::moveFrameLayer(int up, int highlight)
{
    if (mpScreen != 0) {
        cUIText* frame;
        if (highlight != 0) {
            frame = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32("frameChallenger"));
            cUIText* opponentText = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32("TextOpponentSelect"));
            opponentText->setColour(tARGB(1.0f, 0.0f, 0.0f, 0.0f));
        } else {
            frame = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32("framePlayer"));
        }
        // Step the frame's draw layer (5 bits) up or down by 2 (wraps within the field).
        if (frame != 0) {
            int oldLayer = frame->getDrawLayer();
            if (up != 0) {
                frame->setDrawLayer(oldLayer + 2);
            } else {
                frame->setDrawLayer(oldLayer - 2);
            }
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/festateonlinecharacterselect", showOnlyRiderStats__29cFEStateOnlineCharacterSelectii);
#ifdef SKIP_ASM
/**
 * Shows the stats panel of one rider on one side and hides the other 29 riders' panels there.
 *
 * Calls cFEStateOnlineCharacterSelect::setRiderStatsPanel for rider ids 0..29 with "visible" only for @p sel; with @p flag (the opponent's side) it also
 * shows that rider's name (cFEStateOnlineCharacterSelect::showOpponentRiderName).
 *
 * @param sel  the rider id to show
 * @param flag  1 for the opponent's (right) side, 0 for the player's (left)
 */
void cFEStateOnlineCharacterSelect::showOnlyRiderStats(int sel, int flag)
{
    int i;
    for (i = 0; i < 30; i++) {
        if (i == sel && flag) {
            showOpponentRiderName(i);
        }
        setRiderStatsPanel(i, flag, i == sel);
    }
}
#endif

//100%
INCLUDE_ASM("fe/festateonlinecharacterselect", setRiderStatsPanel__29cFEStateOnlineCharacterSelectiii);
#ifdef SKIP_ASM
struct cUIText;
extern char str_0LeftValue[];
extern char str_0RightValue[];
extern char str_0LeftAttribute[];
extern char str_0RightAttribute[];

/**
 * Shows or hides one rider's stats panel and, when showing, fills its 7 attribute values and bars.
 *
 * Returns for ids of 31 or more (the name table cFEStateOnlineCharacterSelect::riderNameTable has 30 names, so id 30
 * would format a null pointer). The panel is the widget named after the rider plus "R" or "L" ("mobyR"); it gets
 * setVisible (@p show). When shown, the right side reads the opponent's 7 attributes (oppCharacterAttributes,
 * cBENetworkInterface_networkOpt.oppCharacterAttributes); the left side uses 40 for each in
 * a ranked game (cBENetworkInterface_networkOpt.bIsRankedGame), else player 0's attributes for this rider (cBEStatInterface::getHumanSpeed .. cBEStatInterface::getHumanStability). Attribute i
 * goes to "<i>RightValue" / "<i>LeftValue" as value / 5 (made visible) and to the progress bar "<i>RightAttribute" /
 * "<i>LeftAttribute" (mNumValues 55, cUIProgress::setValue). The widget names are built by writing the digit into those
 * shared string globals.
 *
 * @param index  the rider id (0-29)
 * @param opponentSide  non-zero for the opponent's (right) side
 * @param show  non-zero to show the panel and fill it
 */
void cFEStateOnlineCharacterSelect::setRiderStatsPanel(int index, int opponentSide, int show)
{
    char buf[0x30];
    int stats[7];
    char num[0x10];
    char* name1;
    char* name2;
    if ((unsigned int)index >= 31) {
        return;
    }
    if (opponentSide != 0) {
        sprintf(buf, "%s%s", cFEStateOnlineCharacterSelect::riderNameTable[index], "R");
    } else {
        sprintf(buf, "%s%s", cFEStateOnlineCharacterSelect::riderNameTable[index], "L");
    }
    cUIThing* panel = (cUIThing*)mpScreen->getObjectByHashName(GetHashValue32(buf));
    if (panel != 0) {
        panel->setVisible(show);
    }
    if (show == 0) {
        return;
    }
    cBEStatInterface* iface = (cBEStatInterface*)cBE::getBE()->getInterface(3);
    SSXApp->BE->getInterface(7);
    if (opponentSide != 0) {
        name1 = str_0RightValue;
        name2 = str_0RightAttribute;
        unsigned char* src = cBENetworkInterface_networkOpt.oppCharacterAttributes;
        for (int j = 0; j < 7; j++) {
            stats[j] = src[j];
        }
    } else {
        name1 = str_0LeftValue;
        name2 = str_0LeftAttribute;
        if (cBENetworkInterface_networkOpt.bIsRankedGame != 0) {
            int attrValue = 40;
            for (int j = 6; j >= 0; j--) {
                stats[j] = attrValue;
            }
        } else {
            stats[0] = iface->getHumanAccel(0, index);
            stats[1] = iface->getHumanEdging(0, index);
            stats[2] = iface->getHumanSpeed(0, index);
            stats[3] = iface->getHumanSpin(0, index);
            stats[4] = iface->getHumanStability(0, index);
            stats[5] = iface->getHumanToughness(0, index);
            stats[6] = iface->getHumanTrick(0, index);
        }
    }
    for (int i = 0; i < 7; i++) {
        name1[0] = '0' + i;
        cUIText* valueText = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32(name1));
        name2[0] = '0' + i;
        cUIProgress* attrBar = static_cast<cUIProgress*>(mpScreen->getObjectByHashName(GetHashValue32(name2)));
        if (valueText != 0 && ((void*)attrBar) != 0) {
            int attrValue = stats[i];
            int displayValue = attrValue / 5;
            sprintf(num, "%d", displayValue);
            valueText->setVisible(1);
            valueText->setAsciiString(num);
            *(int*)(float*)&attrBar->mNumValues = 55;
            attrBar->setValue(attrValue);
        }
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("fe/festateonlinecharacterselect", onPopupEvent__29cFEStateOnlineCharacterSelectP8cUIStateUi);
#ifdef SKIP_ASM
extern "C" void onCancelChallengePopupEvent__29cFEStateOnlineCharacterSelectP8cUIStatei(cFEStateOnlineCharacterSelect* self, cUIState* a1, int a2);

/**
 * Hands a popup's event on the rider-select screen to the handler for that popup's id.
 *
 * 0x838 (cancel challenge) goes to cFEStateOnlineCharacterSelect::onCancelChallengePopupEvent, 0x835 to func_001A94D8, any other to the cFEStateNet handler
 * (cFEStateNet::onPopupEvent).
 *
 * @param pPopup  the popup state that sent the event (On Tour pPopup)
 * @param Event  the popup event (On Tour Event)
 */
void cFEStateOnlineCharacterSelect::onPopupEvent(cUIState*pPopup, unsigned int Event)
{
    switch (pPopup->miMiscData) {
    case 2104:
        this->onCancelChallengePopupEvent(pPopup, Event);
        break;
    case 2101:
        func_001A94D8(this);
        break;
    default:
        cFEStateNet::onPopupEvent(pPopup, Event);
        break;
    }
}
#endif

//100%
INCLUDE_ASM("fe/festateonlinecharacterselect", onCancelChallengePopupEvent__29cFEStateOnlineCharacterSelectP8cUIStatei);
#ifdef SKIP_ASM
/**
 * Handles the "kT_POPUPCMNCancelChallenge" popup (id 2104): Yes quits the online game.
 *
 * On kONSCREENPOPUPOPTION0 tells the online game object cSetupMan::mSetupMan (when there is one) to quit with
 * cSetupMan::cancelSetup(.., 249), which posts event 268 to LobbyMan; every event then goes to
 * cFEStateNet::onPopupEvent.
 *
 * @param popup  the popup state
 * @param event  popup event (kONSCREENPOPUPOPTION0 + chosen option, kONSCREENPOPUPPREV back, kONPOPUPDESTROY gone)
 */
void cFEStateOnlineCharacterSelect::onCancelChallengePopupEvent(cUIState* popup, int event)
{
    if (event == cUIState::kONSCREENPOPUPOPTION0) {
        if (cSetupMan::mSetupMan != 0) {
            ((cSetupMan*)cSetupMan::mSetupMan)->cancelSetup(249);
        }
        cFEStateNet::onPopupEvent(popup, cUIState::kONSCREENPOPUPOPTION0);
    } else {
        cFEStateNet::onPopupEvent(popup, event);
    }
}
#endif
