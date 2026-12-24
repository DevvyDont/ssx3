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
#include "fe/festatemainmenu.h"
#include "fe/festateruleselect.h"

//100%
INCLUDE_ASM("fe/festatenetmessenger", cFEStateNetMessenger_cFEStateNetMessenger);
#ifdef SKIP_ASM
/**
 * Constructs the online messenger (buddy list) screen state.
 *
 * Runs the cFEStateNet constructor cFEStateNet_cFEStateNet with @p pEngine and @p pParentState, then stores the
 * messenger vtable cFEStateNetMessenger_vtbl and sets mHashName to 70 (0x46). The cBXString members mszFoundName,
 * mszSearchName and mszShownName start as the shared empty string (cBXString_EmptyString), miSelectedIndex is -1, and
 * mLastRefreshFrame, the mNames vector's three pointers and miScrollOffset are zeroed. Its only caller, cFEStateNet_openMessenger,
 * allocates the object with cMemMan_alloc(0x6FC, "cFEStateNetMessenger").
 *
 * @param pEngine  the UI engine (stored in mpEngine by the base constructor)
 * @param pParentState  the parent state (mpParentState)
 */
cFEStateNetMessenger::cFEStateNetMessenger(cUIEngine* pEngine, cFEStateNet* pParentState)
    : cFEStateNet(pEngine, pParentState)
{
    // An unused 16-byte local is needed to reproduce the 0x30-byte frame.
    int framePad[4];
    miSelectedIndex = -1;
    mHashName = 70;
    mLastRefreshFrame = 0;
    mNames.mpStart = 0;
    mNames.mpFinish = 0;
    mNames.mpEndOfStorage = 0;
    miScrollOffset = 0;
}
#endif

//100%
INCLUDE_ASM("fe/festatenetmessenger", cFEStateNetMessenger_publishPresence);
#ifdef SKIP_ASM
extern "C" int BuddyMan_isLoggedIn(void* self);
extern "C" void BuddyMan_setPresence(void* self, int a1, int a2, int a3, int a4, int a5);

/**
 * Publishes the player's buddy presence as "in the messenger" (cFEStateNetMessenger's vtable entry 32).
 *
 * Overrides cFEStateNet's cFEStateNet_publishPresence, which cFEStateNet_onGainFocus calls. Takes the buddy manager
 * (BuddyMan_mBuddyMan, created with BuddyMan_createInstance when missing and reconnected with BuddyMan_reconnect when BuddyMan_isLoggedIn
 * says it is not connected; disconnects the lobby with LobbyMan_disconnect if it is still missing) and calls
 * BuddyMan_setPresence(.., 1, 10, 0, 0, 0): show state 1, LOCID 10, which other players' messengers print as
 * "kT_279PresenceMessenger" (cFEStateNet_showBuddyPresence). Declared without parameters although the vtable passes the state.
 */
void cFEStateNetMessenger::publishPresence()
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
    BuddyMan_mBuddyMan->setPresence(1, 10, 0, 0, 0);
}
#endif

//100%
INCLUDE_ASM("fe/festatenetmessenger", _$_20cFEStateNetMessenger);
#ifdef SKIP_ASM
extern "C" void cFEStateNetMessenger_clearNames(cFEStateNetMessenger* self);

static inline void Dealloc1A3EA0(void** p, int n)
{
    if (p != 0) {
        if (n == 1) {
            operator_delete((int*)p);
        } else {
            cMemMan_free(p);
        }
    }
}

/**
 * Destroys the messenger state: tells its parent state (mpParentState, virtual slot 32) that it is going away, clears
 * and frees its name list (mNames) and destroys its shown, searched and found name strings; the cFEStateNet part does
 * the rest and frees it when asked.
 */
cFEStateNetMessenger::~cFEStateNetMessenger()
{
    cFEStateNet* parent = (cFEStateNet*)mpParentState;
    parent->publishPresence();
    clearNames();
    tFEStringPtrVector* feStringPtrVector = &(*(&mNames));
    Dealloc1A3EA0((void**)feStringPtrVector->mpStart, mNames.mpEndOfStorage - mNames.mpStart);
}
#endif

//100%
INCLUDE_ASM("fe/festatenetmessenger", cFEStateNetMessenger_onCreateScreen);
#ifdef SKIP_ASM
extern "C" void cFEStateNetMessenger_rebuildNameList(cFEStateNetMessenger* self);
extern "C" void cFEStateNetMessenger_redrawList(cFEStateNetMessenger* self);

/**
 * Creates the messenger's UI screen and fills it.
 *
 * Adds the screen "279EAMessenger" (GetHashValue32 of str_279EAMessenger) through cUIEngine_addScreenByHashName with
 * this state as owner and stores it in mpScreen. When it exists, plays frame 0, loads the buddy names (cFEStateNetMessenger_rebuildNameList)
 * and draws the list (cFEStateNetMessenger_redrawList).
 */
void cFEStateNetMessenger::onCreateScreen()
{
    cUIEngine* engine = mpEngine;
    cUIScreen* screen = (cUIScreen*)engine->addScreenByHashName(this, GetHashValue32("279EAMessenger"), 0);
    mpScreen = screen;
    if (screen != 0) {
        screen->playFrame(0, 0);
        this->rebuildNameList();
        this->redrawList();
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatenetmessenger", cFEStateNetMessenger_onUpdate);
#ifdef SKIP_ASM
extern "C" void* cFEStateNet_onUpdate(cFEStateNet* self);

/**
 * Per-frame update of the messenger screen; redraws the buddy list about once a second.
 *
 * Reads the frame counter (cAppMan_TheAppMan + 0x18). When 1 to 59 frames have passed since mLastRefreshFrame it only
 * runs cFEStateNet's update (cFEStateNet_onUpdate); otherwise it stores the frame in mLastRefreshFrame, redraws the list
 * (cFEStateNetMessenger_redrawList) and then runs cFEStateNet_onUpdate.
 */
void cFEStateNetMessenger::onUpdate()
{
    int now = cAppMan_TheAppMan->TimerTick;
    int elapsed = now - mLastRefreshFrame;
    if (elapsed >= 1 && elapsed <= 59) {
        cFEStateNet::onUpdate();
    } else {
        mLastRefreshFrame = now;
        this->redrawList();
        cFEStateNet::onUpdate();
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatenetmessenger", cFEStateNetMessenger_fillHelpPopup);
#ifdef SKIP_ASM
/**
 * Fills the messenger's help popup: its title, three description lines and five button hints.
 *
 * cFEStateNetMessenger's vtable entry 25, called by cFEStateNet_onWidgetEvent (widget event 7) on the new
 * cFEStateNetHelpPopup before it is pushed. Sets 5 options (cFEStateNetHelpPopup_setNumHelpOptions__FPvi), the title id (muiScreenName)
 * ("kT_BTNEAMessenger"), the descriptions kT_HELP279BuddiesOnline / ReadMessages / StoreBuddies (cFEStateNetHelpPopup_setDescription__FPvii) and the
 * options (cFEStateNetHelpPopup_setOption__FPviii, text and icon): ChangeHighlight 3, SelectBuddy 0, FindUser 2, Previous 1,
 * kT_POPUPCMNNextChallenge 6.
 *
 * @param popup  the cFEStateNetHelpPopup to fill
 */
void cFEStateNetMessenger::fillHelpPopup(cFEStateNetHelpPopup* popup)
{
    popup->setNumHelpOptions(5);
    popup->muiScreenName = GetHashValue32("kT_BTNEAMessenger");
    popup->setDescription(0, GetHashValue32("kT_HELP279BuddiesOnline"));
    popup->setDescription(1, GetHashValue32("kT_HELP279ReadMessages"));
    popup->setDescription(2, GetHashValue32("kT_HELP279StoreBuddies"));
    popup->setOption(0, GetHashValue32("kT_HELPCmnChangeHighlight"), 3);
    popup->setOption(1, GetHashValue32("kT_HELP279SelectBuddy"), 0);
    popup->setOption(2, GetHashValue32("kT_HELP279FindUser"), 2);
    popup->setOption(3, GetHashValue32("kT_HELPCmnPrevious"), 1);
    popup->setOption(4, GetHashValue32("kT_POPUPCMNNextChallenge"), 6);
}
#endif

//100%
INCLUDE_ASM("fe/festatenetmessenger", cFEStateNetMessenger_onInputBegin);
#ifdef SKIP_ASM
extern "C" void cFEStateNetMessenger_selectMenuItem(cFEStateNetMessenger* self, int a1);

/**
 * Handles the start of an input on the messenger screen: L1 jumps to the buddy with something pending.
 *
 * Calls @p obj's virtual at vtable entry 27 (cFEInput_isLShift1 for a cFEInput). When it is set, selects entry
 * miSelectedIndex (set by cFEStateNetMessenger_selectPendingBuddy to the buddy whose challenge or message waits first) in the "playerMenu" menu
 * (cFEStateNetMessenger_selectMenuItem) and reports the input handled.
 *
 * @param obj  the input (On Tour: cUIInput* pInput)
 * @return 1 when L1 was pressed, otherwise 0
 */
bool cFEStateNetMessenger::onInputBegin(cUIInput* obj)
{
    int handled;
    if (obj->isLShift1() == 0) {
        handled = 0;
    } else {
        this->selectMenuItem(miSelectedIndex);
        handled = 1;
    }
    return handled;
}
#endif

//100%
INCLUDE_ASM("fe/festatenetmessenger", cFEStateNetMessenger_onWidgetCreate);
#ifdef SKIP_ASM
struct cUIText;

static inline int IsHash1A41C0(int id, char* name) { return id == GetHashValue32(name); }

/**
 * Sets up the messenger screen's widgets as the screen creates them.
 *
 * By the widget's hash name (+0x38): "TextTitle" gets the string kT_BTNEAMessenger and is shown (virtual setVisible,
 * entry 9); "TextFindUser" gets kT_231FindPlayer and is shown; "TextBuddyLocation" is shown and gets flag 0x80 in its
 * word +0x14; "TextEqGoToNext" is hidden and gets kT_279GoToNext; "playerMenu" gets flag 1 in +0x14.
 *
 * @param pWidget  the widget being created (On Tour: cUIThing* pWidget)
 */
void cFEStateNetMessenger::onWidgetCreate(cUIThing* pWidget)
{
    cUIText* text = (cUIText*)pWidget;
    if (IsHash1A41C0(text->mHashName, "TextTitle")) {
        text->setUnicodeStringByID(GetHashValue32("kT_BTNEAMessenger"));
        text->setVisible(1);
    } else if (IsHash1A41C0(text->mHashName, "TextFindUser")) {
        text->setUnicodeStringByID(GetHashValue32("kT_231FindPlayer"));
        text->setVisible(1);
    } else if (IsHash1A41C0(text->mHashName, "TextBuddyLocation")) {
        text->setVisible(1);
        text->mAttr.mWrap = true;
    } else if (IsHash1A41C0(text->mHashName, "TextEqGoToNext")) {
        text->setVisible(0);
        text->setUnicodeStringByID(GetHashValue32("kT_279GoToNext"));
    } else if (IsHash1A41C0(text->mHashName, "playerMenu")) {
        text->mAttr.mOrientation = cUIThing::kORIENTATION_VERTICAL;
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatenetmessenger", cFEStateNetMessenger_onWidgetMenu);
#ifdef SKIP_ASM
/**
 * Tracks the buddy list's scrolling: a menu scroll event stores the new top row and redraws the list.
 *
 * On @p event kSCROLLUPDATE, stores @p value in miScrollOffset, redraws the list (cFEStateNetMessenger_redrawList) and returns 0. Any
 * other event returns 257 (0x101, kDODEFAULT) and changes nothing.
 *
 * @param pMenu  the menu widget (unused)
 * @param event  the menu event
 * @param value  the event's value: the new first visible row for kSCROLLUPDATE
 * @return 0 for kSCROLLUPDATE, otherwise 257
 */
int cFEStateNetMessenger::onWidgetMenu(cUIMenu* pMenu, unsigned int event, unsigned int value)
{
    if (event == cUIMenu::kSCROLLUPDATE) {
        miScrollOffset = value;
        this->redrawList();
        return 0;
    }
    return 257;
}
#endif

//100%
INCLUDE_ASM("fe/festatenetmessenger", cFEStateNetMessenger_onWidgetEvent);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
extern "C" void cFEStateNet_onWidgetEvent(cFEStateNet* self, cUIThing* a1, int msg);
extern "C" void cFEStateNet_openKeyboardWithLabelID(cFEStateNet* self, void* a1, int a2, char* a3, int a4, int a5, int a6);





/**
 * Handles the messenger screen's widget events: the buddy rows, the find-user keyboard and going back.
 *
 * By @p msg:
 * - kONGAINFOCUS: for the row "persona%02d" i (0..14) that @p pWidget is, selects buddy i + miScrollOffset
 *   (cFEStateNetMessenger_showBuddyDetails, cFEStateNetMessenger_showRowSelectIcon, cFEStateNetMessenger_placeScrollThumb) and highlights the row (cFEStateNetMessenger_colourRow(.., i, 1)), then runs
 *   cFEStateNet's handler cFEStateNet_onWidgetEvent.
 * - kONLOSEFOCUS: hides that row's "ps2X%02d" icon, sets @p pWidget's colour (virtual setColour) to (1, 0, 0, 0) and
 *   recolours the row by the buddy's state (cFEStateNetMessenger_colourRow(.., i, 0)), then cFEStateNet_onWidgetEvent.
 * - kONNEXT (a row picked): takes the buddy at index @p pWidget's mMiscData from the BuddyMan session (created and
 *   connected on demand), makes that name the current user (cFEStateNet_setTargetUser) and opens the user popup (cFEStateNet_openUserPopup).
 * - kONPREV: reports kONSCREENPOPUPPREV to the parent state (its onPopupEvent, vtable entry 17).
 * - kONMISC: opens the keyboard popup (cFEStateNet_openKeyboardWithLabelID: title kT_231FindPlayer, id kKeyboardFindUser, at most 16
 *   characters), sets its words +0x438 and +0x58 to 1 and changes two keys (cKeyboardPopup_setIncludeKey 75 on, 53
 *   off).
 * - kONKEYBOARDEND: cFEStateNetMessenger_handleKeyboardText (find the typed user, or send to the current one).
 * - anything else: cFEStateNet_onWidgetEvent.
 *
 * @param pWidget  the widget (On Tour: cUIThing* pWidget)
 * @param msg  the widget event
 */
void cFEStateNetMessenger::onWidgetEvent(cUIThing* pWidget, unsigned int msg)
{
    char buf[0x20];
    switch (msg) {
    case cUIState::kONPREV: {
        cUIState* parentState = mpParentState;
        parentState->onPopupEvent((cUIState*)this, cUIState::kONSCREENPOPUPPREV);
        break;
    }
    case cUIState::kONMISC:
        this->openKeyboardWithLabelID(0, GetHashValue32("kT_231FindPlayer"), "", 0,
                cFEStateNetMessenger::kKeyboardFindUser, 0x10);
        mpKeyboard->mbReferEventsToParent = 1;
        mpKeyboard->mbDisableForFirst = 1;
        mpKeyboard->setIncludeKey(75, 1, eKeyStateType_Both);
        mpKeyboard->setIncludeKey(53, 0, eKeyStateType_Both);
        break;
    case cUIState::kONNEXT: {
        int idx = pWidget->mMiscData;
        if (idx < 0) {
            break;
        }
        if (BuddyMan_mBuddyMan == 0) {
            BuddyMan::createInstance();
        }
        if (BuddyMan_isLoggedIn(BuddyMan_mBuddyMan) == 0) {
            BuddyMan_mBuddyMan->reconnect();
        }
        if (BuddyMan_mBuddyMan == 0) {
            LobbyMan_mLobbyMan->disconnect();
        }
        void* rosterEntry = BuddyMan_mBuddyMan->getRosterEntry(idx);
        if (rosterEntry == 0) {
            break;
        }
        setTargetUser((const char*)rosterEntry);
        openUserPopup(getTargetUser(), 0);
        break;
    }
    case cUIState::kONKEYBOARDEND:
        handleKeyboardText();
        break;
    case cUIState::kONGAINFOCUS:
        for (int i = 0; i < 15; i++) {
            sprintf(buf, "persona%02d", i);
            int id = pWidget->mHashName;
            if (id == GetHashValue32(buf)) {
                showBuddyDetails(i + miScrollOffset);
                showRowSelectIcon(i);
                placeScrollThumb(i + miScrollOffset, mNames.mpFinish - mNames.mpStart);
                colourRow(i, 1);
                break;
            }
        }
        cFEStateNet::onWidgetEvent(pWidget, msg);
        break;
    case cUIState::kONLOSEFOCUS: {
        for (int i = 0; i < 15; i++) {
            sprintf(buf, "persona%02d", i);
            int id = pWidget->mHashName;
            if (id == GetHashValue32(buf)) {
                sprintf(buf, "ps2X%02d", i);
                cUIThing* xIcon = mpScreen->getObjectByHashName(GetHashValue32(buf));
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
INCLUDE_ASM("fe/festatenetmessenger", cFEStateNetMessenger_getBuddyStatus);
#ifdef SKIP_ASM
extern "C" int func_00263338(void* self, int a1);

static inline void* GetSession_001A4670()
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
 * Classifies a roster entry for the buddy list's row colour: flagged, online or offline.
 *
 * Returns kBuddyFlagged when the BuddyMan roster entry has flag 0x100000 (BuddyMan_isTempEntry), kBuddyOnline when
 * func_00263338 reports it online, else kBuddyOffline. cFEStateNetMessenger_colourRow colours them light blue, grey and dark blue.
 *
 * @param idx  BuddyMan roster index
 * @return kBuddyFlagged, kBuddyOffline or kBuddyOnline as above
 */
int cFEStateNetMessenger::getBuddyStatus(int idx)
{
    if (((BuddyMan*)GetSession_001A4670())->isTempEntry(idx) != 0) {
        return cFEStateNetMessenger::kBuddyFlagged;
    }
    if (((BuddyMan*)GetSession_001A4670())->func_00263338(idx) != 0) {
        return cFEStateNetMessenger::kBuddyOnline;
    }
    return cFEStateNetMessenger::kBuddyOffline;
}
#endif

//100%
INCLUDE_ASM("fe/festatenetmessenger", cFEStateNetMessenger_getNameIndexForRow);
#ifdef SKIP_ASM
/**
 * Returns the mNames index shown in a visible buddy-list row: miScrollOffset + @p row.
 *
 * @param row  visible row (0..14)
 * @return the list index
 */
int cFEStateNetMessenger::getNameIndexForRow(int row)
{
    return miScrollOffset + row;
}
#endif

//100%
INCLUDE_ASM("fe/festatenetmessenger", cFEStateNetMessenger_handleKeyboardText);
#ifdef SKIP_ASM
extern "C" void cFEStateNetMessenger_startFindUser(cFEStateNetMessenger* self, void* a1);

static inline void* GetSession_001A4750()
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
 * Handles the text typed in the messenger's keyboard popup, by the keyboard's id (its miMiscData).
 *
 * kKeyboardFindUser (find user, opened by cFEStateNetMessenger_onWidgetEvent): cFEStateNetMessenger_startFindUser with the keyboard's
 * mszEditString (+0x74). kKeyboardMessage (opened by cFEStateNet_openPlayerMessages): sends the text as a private message to the current
 * user (BuddyMan_sendMessage with cFEStateNet_getTargetUser's name). Other ids are ignored.
 */
void cFEStateNetMessenger::handleKeyboardText()
{
    cKeyboardPopup* keyboard = mpKeyboard;
    switch (keyboard->miMiscData) {
    case cFEStateNetMessenger::kKeyboardFindUser:
        startFindUser(keyboard->mszEditString);
        break;
    case cFEStateNetMessenger::kKeyboardMessage:
        ((BuddyMan*)GetSession_001A4750())->sendMessage(this->getTargetUser(), mpKeyboard->mszEditString);
        break;
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatenetmessenger", cFEStateNetMessenger_startFindUser);
#ifdef SKIP_ASM
extern "C" void* cBXString_operatorE1(void* self, const char* str);
extern "C" void* cFEStateNet_createPopup(cFEStateNet* self);
extern "C" void cFEStateNet_showPopup(cFEStateNet* self, cScreenPopup* popup);

/**
 * Starts a find-user search for a typed name, or rejects a name shorter than 3 characters.
 *
 * Short names get a one-button popup (cFEStateNet_createPopup (createPopup)): "kT_POPUP220PersonaNameLength", OK, layer 3, id
 * 2054. Otherwise it shows a button-less "kT_POPUP231SubmittingFind" popup (id 2055, mbReceivePrev 0), stores the name
 * in mszSearchName (cBXString_operatorE1) and sends the lobby's find request LobbyMan_findPlayer(LobbyMan_mLobbyMan, name);
 * the reply arrives as event 227 (cFEStateNetMessenger_showUserFoundPopup) or an error 258 (cFEStateNetMessenger_handleErrorEvent).
 *
 * @param text  the typed name (C string)
 */
void cFEStateNetMessenger::startFindUser(void* text)
{
    const char* name = (const char*)text;
    if ((int)strlen(name) < 3) {
        cScreenPopup* popup = (cScreenPopup*)this->createPopup();
        int three = 3;
        cPopupInfo* sub = &popup->info;
        popup->info.meType = 1;
        popup->info.mtMessage.ui = GetHashValue32("kT_POPUP220PersonaNameLength");
        popup->info.mtMessage.eType = three;
        sub->setPopupOptionNames2(0, GetHashValue32("kT_BTNOK"));
        popup->info.miLayerOffset = three;
        popup->info.miMiscData = 2054;
        this->showPopup(popup);
    } else {
        cScreenPopup* popup = (cScreenPopup*)this->createPopup();
        popup->info.meType = 0;
        popup->info.mtMessage.ui = GetHashValue32("kT_POPUP231SubmittingFind");
        popup->info.mtMessage.eType = 3;
        popup->info.miMiscData = 2055;
        popup->info.miLayerOffset = 3;
        popup->info.mbReceivePrev = 0;
        this->showPopup(popup);
        cBXString_operatorE1(&mszSearchName, name);
        LobbyMan_mLobbyMan->findPlayer(name);
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatenetmessenger", cFEStateNetMessenger_onFoundUserPopupEvent);
#ifdef SKIP_ASM
extern "C" void cFEStateNet_setTargetUser(cFEStateNet* self, const char* str);
extern "C" void cFEStateNet_openUserPopup(cFEStateNet* self, const char* a1, int a2);
extern "C" int cFEStateNet_onPopupEvent(void* self, void* a1, int a2);

/**
 * Handles the "user found" popup (id 2057): the first option opens the user-actions popup for the found player.
 *
 * cFEStateNetMessenger's vtable entry 33 (cFEStateNetMessenger_onPopupEvent routes popup 2057 here). On
 * kONSCREENPOPUPOPTION0, unless mszFoundName is the player's own persona (strcasecmp with
 * LobbyMan_mLobbyMan->mPersona), it makes that name the current user (cFEStateNet_setTargetUser) and opens the user popup
 * cFEStateNet_openUserPopup. Other events go to cFEStateNet's popup handler cFEStateNet_onPopupEvent. kONSCREENPOPUPOPTION0 is not
 * passed to cFEStateNet_onPopupEvent.
 *
 * @param popup  the popup that sent the event
 * @param event  popup event (kONSCREENPOPUPOPTION0 + option, kONSCREENPOPUPPREV back, kONPOPUPDESTROY closed)
 */
void cFEStateNetMessenger::onFoundUserPopupEvent(void* popup, int event)
{
    if (event == cUIState::kONSCREENPOPUPOPTION0) {
        if (strcasecmp((LobbyMan_mLobbyMan->mPersona.Str), mszFoundName.Str) != 0) {
            this->setTargetUser(mszFoundName.Str);
            this->openUserPopup(getTargetUser(), 0);
        }
    } else {
        cFEStateNet::onPopupEvent((cUIState*)popup, event);
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatenetmessenger", cFEStateNetMessenger_onUserActionsPopupEvent);
#ifdef SKIP_ASM
extern "C" void cFEStateNet_openPlayerMessages(cFEStateNet* self, const char* a1, void* a2, int a3);
extern "C" void cFEStateNet_showMaxBuddiesPopup(void* self);
extern "C" void cFEStateNet_challengePlayer(cFEStateNet* self, const char* a1, void* a2, int a3, int a4);

/**
 * Handles the 4/5-option user-actions popup (id 2059) for the current user: challenge, message, messenger, block.
 *
 * cFEStateNetMessenger's vtable entry 34. Option events: kONSCREENPOPUPOPTION0 challenge (cFEStateNet_challengePlayer(.., 1));
 * OPTION1 closes the popup and reads or sends a message (cFEStateNet_openPlayerMessages); OPTION2 adds or removes the user from the
 * messenger (cFEStateNet_toggleBuddy: kBuddyRosterFull shows "MaxBuddiesExceeded" via cFEStateNet_showMaxBuddiesPopup, else the popup is closed),
 * then rebuilds (cFEStateNetMessenger_rebuildNameList) and redraws (cFEStateNetMessenger_redrawList) the list; OPTION3 blocks or unblocks (cFEStateNet_toggleBlockPlayer, same
 * error check), then rebuilds the list without redrawing. Anything else goes to cFEStateNet_onPopupEvent. The current
 * user is cFEStateNet_getTargetUser's name.
 *
 * @param popup  the popup that sent the event
 * @param kind  popup event
 */
void cFEStateNetMessenger::onUserActionsPopupEvent(void* popup, unsigned int kind)
{
    int buddyErr;
    int buddyErr2;
    switch (kind) {
    case cUIState::kONSCREENPOPUPOPTION0:
        this->challengePlayer(getTargetUser(), popup, cUIState::kONSCREENPOPUPOPTION0, 1);
        break;
    case cUIState::kONSCREENPOPUPOPTION1:
        cFEStateNet::onPopupEvent((cUIState*)popup, cUIState::kONSCREENPOPUPOPTION1);
        this->openPlayerMessages(getTargetUser(), popup, cUIState::kONSCREENPOPUPOPTION1);
        break;
    case cUIState::kONSCREENPOPUPOPTION2:
        toggleBuddy(getTargetUser(), &buddyErr);
        if (buddyErr == kBuddyRosterFull) {
            showMaxBuddiesPopup();
        } else {
            cFEStateNet::onPopupEvent((cUIState*)popup, cUIState::kONSCREENPOPUPOPTION2);
        }
        rebuildNameList();
        redrawList();
        break;
    case cUIState::kONSCREENPOPUPOPTION3:
        toggleBlockPlayer(getTargetUser(), &buddyErr2);
        if (buddyErr2 == kBuddyRosterFull) {
            showMaxBuddiesPopup();
        } else {
            cFEStateNet::onPopupEvent((cUIState*)popup, cUIState::kONSCREENPOPUPOPTION3);
        }
        rebuildNameList();
        break;
    default:
        cFEStateNet::onPopupEvent((cUIState*)popup, kind);
        break;
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatenetmessenger", cFEStateNetMessenger_onOfflineUserActionsPopupEvent);
#ifdef SKIP_ASM
/**
 * Handles the 3-option user-actions popup (id 2060, offline users): message, messenger add/remove, block.
 *
 * cFEStateNetMessenger's vtable entry 35. kONSCREENPOPUPOPTION0 closes the popup and reads or sends a message
 * (cFEStateNet_openPlayerMessages); OPTION1 adds or removes the messenger entry (cFEStateNet_toggleBuddy) and OPTION2 blocks or unblocks
 * (cFEStateNet_toggleBlockPlayer); both show "MaxBuddiesExceeded" (cFEStateNet_showMaxBuddiesPopup) on kBuddyRosterFull, else close the popup, then
 * rebuild and redraw the list (cFEStateNetMessenger_rebuildNameList, cFEStateNetMessenger_redrawList). Anything else goes to cFEStateNet_onPopupEvent.
 *
 * @param popup  the popup that sent the event
 * @param kind  popup event
 */
void cFEStateNetMessenger::onOfflineUserActionsPopupEvent(void* popup, unsigned int kind)
{
    int buddyErr;
    int buddyErr2;
    switch (kind) {
    case cUIState::kONSCREENPOPUPOPTION0:
        cFEStateNet::onPopupEvent((cUIState*)popup, cUIState::kONSCREENPOPUPOPTION0);
        this->openPlayerMessages(getTargetUser(), popup, cUIState::kONSCREENPOPUPOPTION0);
        break;
    case cUIState::kONSCREENPOPUPOPTION1:
        toggleBuddy(getTargetUser(), &buddyErr);
        if (buddyErr == kBuddyRosterFull) {
            showMaxBuddiesPopup();
        } else {
            cFEStateNet::onPopupEvent((cUIState*)popup, cUIState::kONSCREENPOPUPOPTION1);
        }
        rebuildNameList();
        redrawList();
        break;
    case cUIState::kONSCREENPOPUPOPTION2:
        toggleBlockPlayer(getTargetUser(), &buddyErr2);
        if (buddyErr2 == kBuddyRosterFull) {
            showMaxBuddiesPopup();
        } else {
            cFEStateNet::onPopupEvent((cUIState*)popup, cUIState::kONSCREENPOPUPOPTION2);
        }
        rebuildNameList();
        redrawList();
        break;
    default:
        cFEStateNet::onPopupEvent((cUIState*)popup, kind);
        break;
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatenetmessenger", cFEStateNetMessenger_onPopupEvent);
#ifdef SKIP_ASM
/**
 * Routes an event from one of the messenger's popups to the handler for that popup.
 *
 * Switches on the popup's miMiscData (the id its creator gave it): 2057 goes to the messenger's own
 * virtual at vtable entry 33 (cFEStateNetMessenger_onFoundUserPopupEvent), 2059 to entry 34 (cFEStateNetMessenger_onUserActionsPopupEvent) and 2060 to entry 35 (cFEStateNetMessenger_onOfflineUserActionsPopupEvent),
 * each with (@p pPopup, @p popupEvent); any other popup goes to cFEStateNet's handler cFEStateNet_onPopupEvent.
 *
 * @param pPopup  the popup (On Tour: cUIState* pPopup)
 * @param popupEvent  the popup event
 */
void cFEStateNetMessenger::onPopupEvent(cUIState* pPopup, unsigned int popupEvent)
{
    switch ((unsigned int)pPopup->miMiscData) {
    case 2057:
        {
            onFoundUserPopupEvent(pPopup, popupEvent);
        }
        break;
    case 2059:
        {
            onUserActionsPopupEvent(pPopup, popupEvent);
        }
        break;
    case 2060:
        {
            onOfflineUserActionsPopupEvent(pPopup, popupEvent);
        }
        break;
    default:
        cFEStateNet::onPopupEvent(pPopup, popupEvent);
        break;
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatenetmessenger", cFEStateNetMessenger_showUserFoundPopup);
#ifdef SKIP_ASM
extern "C" void* cBXString_operatorE(void* self, void* other);

/**
 * Shows the "user found" popup for a find-player result event (type 227).
 *
 * Copies the event's persona name (+0x8) into mszFoundName and its online flag (+0x10) into mbFoundOnline, then shows a
 * one-option popup titled "kT_POPUP279UserFound" whose option is the found name (layer 3, id 2057, handled by
 * cFEStateNetMessenger_onFoundUserPopupEvent).
 *
 * @param src  the find-player event
 */
void cFEStateNetMessenger::showUserFoundPopup(online_FindPlayerEvent* src)
{
    cBXString_operatorE(&mszFoundName, &src->mName);
    mbFoundOnline = src->mOnline;
    cScreenPopup* popup = (cScreenPopup*)this->createPopup();
    int three = 3;
    cPopupInfo* sub = &popup->info;
    popup->info.meType = 1;
    popup->info.mtTitle.ui = GetHashValue32("kT_POPUP279UserFound");
    popup->info.mtTitle.eType = three;
    sub->setPopupOptionNames(0, mszFoundName.Str);
    popup->info.miLayerOffset = three;
    popup->info.miMiscData = 2057;
    this->showPopup(popup);
}
#endif

//100%
INCLUDE_ASM("fe/festatenetmessenger", cFEStateNetMessenger_showLookingForSelfPopup);
#ifdef SKIP_ASM
/**
 * Shows the "you are looking for yourself" popup ("kT_279LookingForSelf", one OK button, id 2056).
 *
 * Called by the messenger's message handler cFEStateNetMessenger_onNetEvent on event 270. The text goes in the popup's title slot
 * (mtTitle), not the message.
 */
void cFEStateNetMessenger::showLookingForSelfPopup()
{
    cScreenPopup* popup = (cScreenPopup*)this->createPopup();
    popup->info.meType = 1;
    popup->info.mtTitle.ui = GetHashValue32("kT_279LookingForSelf");
    popup->info.mtTitle.eType = 3;
    popup->info.setPopupOptionNames2(0, GetHashValue32("kT_BTNOK"));
    popup->info.miLayerOffset = 3;
    popup->info.miMiscData = 2056;
    this->showPopup(popup);
}
#endif

//100%
INCLUDE_ASM("fe/festatenetmessenger", cFEStateNetMessenger_showFindUserError);
#ifdef SKIP_ASM
extern "C" void sprintf1(void* str, const unsigned short* fmt, char* buf);


/**
 * Shows the popup for a failed find-user request, by the error code @p msg->mError.
 *
 * 'iper' (0x69706572): prints mszSearchName into "kT_POPUP279InvalidName" (sprintf1 into mustrMessage) and shows it as
 * a unicode message titled "kT_POPUP279UserNotFound" with OK (id 2058). 'inam' (0x696E616D): the
 * "kT_POPUP220PersonaNameLength" popup (id 2054). Other codes go to cFEStateNet's message handler cFEStateNet_onNetEvent with
 * the event's type.
 *
 * @param msg  the error event (type 258)
 */
void cFEStateNetMessenger::showFindUserError(online_ErrorEvent* msg)
{
    switch (msg->mError) {
    case kLobbyErr_iper: {
        char* buf = (char*)&mustrMessage;
        int one = 1;
        int three = 3;
        cFELocale* obj = SSXApp->FELocale;
        sprintf1(buf, obj->getStringByHash(GetHashValue32("kT_POPUP279InvalidName")), mszSearchName.Str);
        cScreenPopup* popup = (cScreenPopup*)this->createPopup();
        popup->info.meType = one;
        cPopupInfo* sub = &popup->info;
        int textHash = GetHashValue32("kT_POPUP279UserNotFound");
        popup->info.mtMessage.pustr = (const unsigned short*)buf;
        popup->info.mtMessage.eType = one;
        popup->info.mtTitle.eType = three;
        popup->info.mtTitle.ui = textHash;
        sub->setPopupOptionNames2(0, GetHashValue32("kT_BTNOK"));
        popup->info.miLayerOffset = three;
        popup->info.miMiscData = 2058;
        this->showPopup(popup);
        break;
    }
    case kLobbyErr_inam: {
        cScreenPopup* popup = (cScreenPopup*)this->createPopup();
        int three = 3;
        cPopupInfo* sub = &popup->info;
        popup->info.meType = 1;
        popup->info.mtMessage.ui = GetHashValue32("kT_POPUP220PersonaNameLength");
        popup->info.mtMessage.eType = three;
        sub->setPopupOptionNames2(0, GetHashValue32("kT_BTNOK"));
        popup->info.miLayerOffset = three;
        popup->info.miMiscData = 2054;
        this->showPopup(popup);
        break;
    }
    default:
        cFEStateNet::onNetEvent(msg->mType, msg);
        break;
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatenetmessenger", cFEStateNetMessenger_handleErrorEvent);
#ifdef SKIP_ASM
/**
 * Routes an error event to cFEStateNetMessenger_showFindUserError while the find-user popup (id 2055) is up, else to cFEStateNet's handler.
 *
 * Checks that the state shows a popup (mAttrState & 6) and that mpPopup's miMiscData is 2055; otherwise calls
 * cFEStateNet_onNetEvent.
 *
 * @param msgId  event type
 * @param data  the event
 */
void cFEStateNetMessenger::handleErrorEvent(int msgId, void* data)
{
    if (mAttrState & 6) {
        if (mpPopup->miMiscData == 2055) {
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
INCLUDE_ASM("fe/festatenetmessenger", cFEStateNetMessenger_onNetEvent);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
extern "C" void cFEStateNetMessenger_appendFlaggedNames(cFEStateNetMessenger* self);
extern "C" void cFEStateNetMessenger_selectPendingBuddy(cFEStateNetMessenger* self);
extern "C" void cFEStateNet_refreshUserPopup(cFEStateNet* self, const char* a1, int a2);

/**
 * Handles the online events delivered to the messenger (cFEStateNetMessenger's vtable entry 31).
 *
 * 263 rebuilds the name list (cFEStateNetMessenger_rebuildNameList) and then, like
 * 234/236/237/239/241/kNetEvent_BuddyRosterUpdate/265/kNetEvent_BuddyAdd/kNetEvent_BuddyDelete/274/275, unless the
 * disconnect popup is up (mDisconnectPopupOpen), adds new roster names (cFEStateNetMessenger_appendFlaggedNames), re-picks the pending buddy
 * (cFEStateNetMessenger_selectPendingBuddy), redraws the list (cFEStateNetMessenger_redrawList) and refreshes the open user popup (cFEStateNet_refreshUserPopup). 270 shows
 * cFEStateNetMessenger_showLookingForSelfPopup, 227 the find result (cFEStateNetMessenger_showUserFoundPopup), kNetEvent_Error errors go to cFEStateNetMessenger_handleErrorEvent. Anything else
 * refreshes the user popup and goes to cFEStateNet's handler cFEStateNet_onNetEvent, whose result is returned.
 *
 * @param eventType  event type
 * @param eventData  the event
 * @return 0, or cFEStateNet_onNetEvent's result for unhandled events
 */
int cFEStateNetMessenger::onNetEvent(int eventType, void* eventData)
{
    switch (eventType) {
    case 263:
        rebuildNameList();
    case 234: case 236: case 237: case 239: case 241: case kNetEvent_BuddyRosterUpdate:
    case 265: case kNetEvent_BuddyAdd: case kNetEvent_BuddyDelete: case 274: case 275:
        if (mDisconnectPopupOpen != 0) {
            break;
        }
        appendFlaggedNames();
        selectPendingBuddy();
        redrawList();
        this->refreshUserPopup(this->getTargetUser(), 0);
        break;
    case 270:
        showLookingForSelfPopup();
        break;
    case 227:
        showUserFoundPopup((online_FindPlayerEvent*)((void*)eventData));
        break;
    case kNetEvent_Error:
        handleErrorEvent(eventType, eventData);
        break;
    default:
        this->refreshUserPopup(this->getTargetUser(), 0);
        return cFEStateNet::onNetEvent(eventType, eventData);
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("fe/festatenetmessenger", cFEStateNetMessenger_placeScrollThumb);
#ifdef SKIP_ASM
struct cUIText;


/**
 * Moves the buddy list's scroll thumb to show position @p pos of @p count entries.
 *
 * Needs mpScreen and 0 <= pos <= count, count > 0. Reads the track "ScrollVector" (its size through vtable entry 20,
 * getSize) and places "ScrollButton" at the track's mPosition plus x -2 and y pos * (height - 15) / (count - 1
 * when count >= 2), then makes both visible.
 *
 * @param pos  selected index
 * @param count  number of entries
 */
void cFEStateNetMessenger::placeScrollThumb(int pos, int count)
{
    if (mpScreen == 0) return;
    if (pos < 0) return;
    if (count < pos) return;
    if (count <= 0) return;
    cUIThing* track = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32("ScrollVector"));
    cUIThing* thumb = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32("ScrollButton"));
    if (thumb == 0) return;
    if (track == 0) return;
    t3Vector size;
    track->getSize(&size);
    t3Vector trackPos = track->mPosition;
    float fpos = (float)pos;
    if (count >= 2) count--;
    float step = (size.y + -15.0f) / (float)count;
    t3Vector np = trackPos;
    np.y += fpos * step;
    np.x += -2.0f;
    thumb->mPosition = np;
    thumb->setVisible(1);
    track->setVisible(1);
}
#endif

//100%
INCLUDE_ASM("fe/festatenetmessenger", cFEStateNetMessenger_selectPendingBuddy);
#ifdef SKIP_ASM
extern "C" int cFEStateNetMessenger_findNameIndexByString(cFEStateNetMessenger* self, char** name);


static inline int Count1A52B0(BuddyMan* s) { return s->mChallengers._M_finish - s->mChallengers._M_start; }

static inline void* GetSession_001A52B0()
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
 * Sets miSelectedIndex to the list index of the first player with a pending challenge, else of the first message.
 *
 * Takes the first BuddyMan challenger (BuddyMan_getChallenge(.., 0)) when there is one, otherwise the first private message
 * (BuddyMan_getMessage) when BuddyMan_getNumMessages counts any; looks the name up in mNames (cFEStateNetMessenger_findNameIndexByString). -1 when there is neither.
 */
void cFEStateNetMessenger::selectPendingBuddy()
{
    void* name;
    if ((Count1A52B0((BuddyMan*)GetSession_001A52B0()) != 0
         && (name = ((BuddyMan*)GetSession_001A52B0())->getChallenge(0)) != 0)
        || (((BuddyMan*)GetSession_001A52B0())->getNumMessages() > 0
            && (name = ((BuddyMan*)GetSession_001A52B0())->getMessage(0)) != 0)) {
        cBXString nameStr(*(cBXString*)name);
        miSelectedIndex = findNameIndexByString(&nameStr.Str);
    } else {
        miSelectedIndex = -1;
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatenetmessenger", cFEStateNetMessenger_clearNames);
#ifdef SKIP_ASM
/**
 * Empties mNames: deletes every cBXString in it.
 *
 * Pops from the back until the vector is empty; the trailing func_0041610C move and size adjustment are no-ops left
 * over from an inlined erase(begin, end).
 */
void cFEStateNetMessenger::clearNames()
{
    for (;;) {
        if (mNames.mpStart == mNames.mpFinish) break;
        cBXString* nameStr = mNames.mpFinish[-1];
        mNames.mpFinish--;
        delete nameStr;
    }
    cBXString** first = mNames.mpStart;
    cBXString** last = mNames.mpFinish;
    cBXString** finish = last;
    func_0041610C(first, last, (finish - last) * sizeof(cBXString*));
    mNames.mpFinish -= last - first;
}
#endif

//100%
INCLUDE_ASM("fe/festatenetmessenger", cFEStateNetMessenger_appendFlaggedNames);
#ifdef SKIP_ASM
extern "C" bool cFEStateNetMessenger_hasName(cFEStateNetMessenger* self, const char* name);
extern "C" void tFEStringPtrVector_insertAux(void* vec, void** pos, void* const* val);

static inline BuddyMan* GetSession_001A54D8()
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

struct sElem1A54D8 {
    void* v;
    sElem1A54D8(void* const& x) : v(x) {}
    void* operator new(unsigned int, void* p) throw() { return p; }
};

static inline void Construct1A54D8(sElem1A54D8* p, void* const& x) { new (p) sElem1A54D8(x); }



static inline void PushBack1A54D8(cFEStateNetMessenger* feStateNetMessenger, void* x)
{
    tFEStringPtrVector* feStringPtrVector = &(*(&feStateNetMessenger->mNames));
    if (((sElem1A54D8*)(*(&feStateNetMessenger->mNames)).mpFinish) != ((sElem1A54D8*)(*(&feStateNetMessenger->mNames)).mpEndOfStorage)) {
        Construct1A54D8(((sElem1A54D8*)feStringPtrVector->mpFinish), x);
        ++(*(sElem1A54D8**)&(*(&feStateNetMessenger->mNames)).mpFinish);
    } else {
        tFEStringPtrVector_insertAux(feStringPtrVector, (void**)((sElem1A54D8*)(*(&feStateNetMessenger->mNames)).mpFinish), &x);
    }
}

/**
 * Appends to mNames every roster name with flag 0x100000 (BuddyMan_isTempEntryByName) that is not listed yet.
 *
 * Only once the roster is complete (BuddyMan mbRosterDone, +0xE8). New names are heap cBXStrings (cMemMan_alloc(4,
 * "cBXString")); cFEStateNetMessenger_hasName skips names already present.
 */
void cFEStateNetMessenger::appendFlaggedNames()
{
    if (GetSession_001A54D8()->mbRosterDone != 0) {
        int i;
        for (i = 0; i < GetSession_001A54D8()->getNumRosterEntries(); i++) {
            const char* name = (const char*)GetSession_001A54D8()->getRosterEntry(i);
            if (name != 0 && GetSession_001A54D8()->isTempEntryByName(name) != 0 && hasName(name) == 0) {
                void* nameStr = new ("cBXString", 0x20000000, 0) cBXString(name);
                PushBack1A54D8(this, nameStr);
            }
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatenetmessenger", cFEStateNetMessenger_hasName);
#ifdef SKIP_ASM
static inline unsigned int Count1A56D0(cFEStateNetMessenger* feStateNetMessenger)
{
    return feStateNetMessenger->mNames.mpFinish - feStateNetMessenger->mNames.mpStart;
}

/**
 * Tells whether mNames already holds @p name (case-insensitive).
 *
 * @param name  the name to look for
 * @return true when found, else false
 */
bool cFEStateNetMessenger::hasName(const char* name)
{
    unsigned int i;
    for (i = 0; i < Count1A56D0((this)); i++) {
        // through a pointer to the entry: retail adds base first (mpStart[i]->Str puts the index first)
        cBXString** entry = &mNames.mpStart[i];
        if (strcasecmp((*entry)->Str, name) == 0) {
            return true;
        }
    }
    return false;
}
#endif

//100%
INCLUDE_ASM("fe/festatenetmessenger", cFEStateNetMessenger_findNameIndex);
#ifdef SKIP_ASM
static inline unsigned int Count1A5768(cFEStateNetMessenger* feStateNetMessenger)
{
    return feStateNetMessenger->mNames.mpFinish - feStateNetMessenger->mNames.mpStart;
}

/**
 * Returns the index of @p name in mNames (case-insensitive), or -1.
 *
 * @param name  the name to look for
 * @return the index, or -1 when absent
 */
int cFEStateNetMessenger::findNameIndex(const char* name)
{
    unsigned int i;
    for (i = 0; i < Count1A5768((this)); i++) {
        // through a pointer to the entry: retail adds base first (mpStart[i]->Str puts the index first)
        cBXString** entry = &mNames.mpStart[i];
        if (strcasecmp((*entry)->Str, name) == 0) {
            return i;
        }
    }
    return -1;
}
#endif

//100%
INCLUDE_ASM("fe/festatenetmessenger", cFEStateNetMessenger_findNameIndexByString);
#ifdef SKIP_ASM
static inline unsigned int Count1A5800(cFEStateNetMessenger* feStateNetMessenger)
{
    return feStateNetMessenger->mNames.mpFinish - feStateNetMessenger->mNames.mpStart;
}

/**
 * Returns the index in mNames of the name a cBXString holds (case-insensitive), or -1.
 *
 * Same as cFEStateNetMessenger_findNameIndex, but takes a cBXString (pointer to its char pointer).
 *
 * @param name  the cBXString to look for
 * @return the index, or -1 when absent
 */
int cFEStateNetMessenger::findNameIndexByString(char** name)
{
    unsigned int i;
    for (i = 0; i < Count1A5800((this)); i++) {
        // through a pointer to the entry: retail adds base first (mpStart[i]->Str puts the index first)
        cBXString** entry = &mNames.mpStart[i];
        if (strcasecmp((*entry)->Str, *name) == 0) {
            return i;
        }
    }
    return -1;
}
#endif

//100%
INCLUDE_ASM("fe/festatenetmessenger", cFEStateNetMessenger_rebuildNameList);
#ifdef SKIP_ASM
extern "C" int BuddyMan_hasChallengeFrom(void* self, const char* name);

static inline void* GetSession_001A5898()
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


static inline int Count1A5898(BuddyMan* s) { return s->mChallengers._M_finish - s->mChallengers._M_start; }

struct sElem1A5898 {
    void* v;
    sElem1A5898(void* const& x) : v(x) {}
    void* operator new(unsigned int, void* p) throw() { return p; }
};

static inline void Construct1A5898(sElem1A5898* p, void* const& x) { new (p) sElem1A5898(x); }



static inline void PushBack1A5898(cFEStateNetMessenger* feStateNetMessenger, void* x)
{
    tFEStringPtrVector* feStringPtrVector = &(*(&feStateNetMessenger->mNames));
    void* const* px = &x;
    if (((sElem1A5898*)(*(&feStateNetMessenger->mNames)).mpFinish) != ((sElem1A5898*)(*(&feStateNetMessenger->mNames)).mpEndOfStorage)) {
        Construct1A5898(((sElem1A5898*)feStringPtrVector->mpFinish), x);
        ++(*(sElem1A5898**)&(*(&feStateNetMessenger->mNames)).mpFinish);
    } else {
        tFEStringPtrVector_insertAux(feStringPtrVector, (void**)((sElem1A5898*)(*(&feStateNetMessenger->mNames)).mpFinish), px);
    }
}

/**
 * Rebuilds mNames from the BuddyMan roster in display order: challengers, online, flagged, then offline buddies.
 *
 * Only once the roster is complete (mbRosterDone). After emptying the list (cFEStateNetMessenger_clearNames) it appends copies of: each
 * pending challenger's name that is in the roster (BuddyMan_getChallenge, BuddyMan_findRosterEntry); the roster names with no challenge
 * (BuddyMan_hasChallengeFrom) and no flag 0x100000 (BuddyMan_isTempEntry) whose byte +0xA7 is non-zero; those with flag 0x100000; and the
 * rest with byte +0xA7 zero. Finally resizes "playerMenu" (cUIMenu_setScrollableMenu) when its item count (+0x96)
 * differs. Returns early when the roster is empty.
 *
 */
void cFEStateNetMessenger::rebuildNameList()
{
    cFEStateNetMessenger* self = this;
    if (((BuddyMan*)GetSession_001A5898())->mbRosterDone == 0) {
        return;
    }
    self->clearNames();
    int count = ((BuddyMan*)GetSession_001A5898())->getNumRosterEntries();
    if (count == 0) {
        return;
    }
    int j;
    for (j = 0; j < Count1A5898((BuddyMan*)GetSession_001A5898()); j++) {
        cChallenger* challenger = (cChallenger*)((BuddyMan*)GetSession_001A5898())->getChallenge(j);
        if (challenger != 0 && ((BuddyMan*)GetSession_001A5898())->findRosterEntry(challenger->mName.Str) >= 0) {
            PushBack1A5898(self, new ("cBXString", 0x20000000, 0) cBXString(challenger->mName));
        }
    }
    int i;
    for (i = 0; i < count; i++) {
        const char* name = (const char*)((BuddyMan*)GetSession_001A5898())->getRosterEntry(i);
        if (name != 0 && name[167] != 0 && ((BuddyMan*)GetSession_001A5898())->hasChallengeFrom((char*)name) == 0
            && ((BuddyMan*)GetSession_001A5898())->isTempEntry(i) == 0) {
            PushBack1A5898(self, new ("cBXString", 0x20000000, 0) cBXString(name));
        }
    }
    for (i = 0; i < count; i++) {
        const char* name = (const char*)((BuddyMan*)GetSession_001A5898())->getRosterEntry(i);
        if (name != 0 && ((BuddyMan*)GetSession_001A5898())->isTempEntry(i) != 0
            && ((BuddyMan*)GetSession_001A5898())->hasChallengeFrom((char*)name) == 0) {
            PushBack1A5898(self, new ("cBXString", 0x20000000, 0) cBXString(name));
        }
    }
    for (i = 0; i < count; i++) {
        const char* name = (const char*)((BuddyMan*)GetSession_001A5898())->getRosterEntry(i);
        if (name != 0 && name[167] == 0 && ((BuddyMan*)GetSession_001A5898())->hasChallengeFrom((char*)name) == 0
            && ((BuddyMan*)GetSession_001A5898())->isTempEntry(i) == 0) {
            PushBack1A5898(self, new ("cBXString", 0x20000000, 0) cBXString(name));
        }
    }
    if (((void*)self->mpScreen) != 0) {
        cUIMenu* list = static_cast<cUIMenu*>(self->mpScreen->getObjectByHashName(GetHashValue32("playerMenu")));
        int n = self->mNames.mpFinish - self->mNames.mpStart;
        if (list->mScrollItemNum != n) {
            list->setScrollableMenu(n);
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatenetmessenger", cFEStateNetMessenger_showRowSelectIcon);
#ifdef SKIP_ASM
struct cUIText;
extern "C" void cFEStateNetMessenger_colourRow(cFEStateNetMessenger* self, unsigned int index, int flag);

/**
 * Shows the "ps2X%02d" button icon on the selected buddy row only and repaints all 15 rows.
 *
 * For each row 0..14 it sets the icon's visibility (vtable entry 9, setVisible) to row == @p sel and calls
 * cFEStateNetMessenger_colourRow(self, sel, row == sel). Likely bug: it passes @p sel, not the loop's row, to cFEStateNetMessenger_colourRow, so only the
 * selected row is repainted (15 times, ending highlighted only for row 14); the callers re-highlight it afterwards.
 *
 * @param sel  selected visible row, or -1 for none
 */
void cFEStateNetMessenger::showRowSelectIcon(int sel)
{
    char buf[32];
    int i;
    for (i = 0; i < 15; i++) {
        sprintf(buf, "ps2X%02d", i);
        cUIText* obj = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32(buf));
        if (((void*)obj) != 0) {
            obj->setVisible(i == sel);
        }
        colourRow(sel, i == sel);
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatenetmessenger", cFEStateNetMessenger_showBuddyDetails);
#ifdef SKIP_ASM
struct cUIText;
extern "C" void cFEStateNet_showBuddyPresence(cFEStateNet* self, const char* str, int a2);

static inline BuddyMan* GetSession_001A6070()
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
 * Shows a buddy's name and location in "TextBuddyName" / "TextBuddyLocation".
 *
 * With an empty mNames it blanks the name and shows "kT_279NoBuddies" (roster complete) or "kT_CMNUpdateEAMsgr".
 * Otherwise it finds entry @p idx in the roster (BuddyMan_findRosterEntryNoCase), copies the name into mszShownName, shows it, and shows
 * the location (cFEStateNet_showBuddyPresence) when the buddy is online (func_00263338), else "kT_279PresenceOffline".
 *
 * @param idx  index into mNames
 * @return true when a buddy was shown, false otherwise
 */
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
    int n = mNames.mpFinish - mNames.mpStart;
    if (n == 0) {
        name->setAsciiString(" ");
        if (GetSession_001A6070()->mbRosterDone != 0) {
            status->setUnicodeStringByID(GetHashValue32("kT_279NoBuddies"));
        } else {
            status->setUnicodeStringByID(GetHashValue32("kT_CMNUpdateEAMsgr"));
            GetSession_001A6070();
        }
        return false;
    }
    if (idx >= n) {
        return false;
    }
    // through a pointer to the entry: retail adds base first (mpStart[idx] puts the index first)
    cBXString** entry = &mNames.mpStart[idx];
    cBXString* buddyName = *entry;
    int id = GetSession_001A6070()->findRosterEntryNoCase((void**)buddyName);
    const char* str = (const char*)GetSession_001A6070()->getRosterEntry(id);
    if (str == 0) {
        return false;
    }
    cBXString_operatorE1(&mszShownName, str);
    name->setAsciiString(str);
    name->setVisible(1);
    status->setVisible(1);
    if (GetSession_001A6070()->func_00263338(id) != 0) {
        this->showBuddyPresence(str, GetSession_001A6070()->isInSameGame(id));
    } else {
        status->setUnicodeStringByID(GetHashValue32("kT_279PresenceOffline"));
    }
    return true;
}
#endif

//100%
INCLUDE_ASM("fe/festatenetmessenger", cFEStateNetMessenger_setRowStatusIcon);
#ifdef SKIP_ASM
/**
 * Shows one of a buddy row's status icons: kRowIconBlocked, kRowIconMessage, kRowIconChallenge; other values none.
 *
 * Toggles "IconMessage%02d", "IconBlocked%02d" and "IconChallenge%02d" for row @p index (0..14) through vtable entry 9
 * (setVisible).
 *
 * @param index  visible row
 * @param state  icon to show
 */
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
    cUIThing* messageIcon = (cUIThing*)mpScreen->getObjectByHashName(GetHashValue32(name));
    sprintf(name, "IconBlocked%02d", index);
    cUIThing* blockedIcon = (cUIThing*)mpScreen->getObjectByHashName(GetHashValue32(name));
    sprintf(name, "IconChallenge%02d", index);
    cUIThing* challengeIcon = (cUIThing*)mpScreen->getObjectByHashName(GetHashValue32(name));
    switch (state) {
    case cFEStateNetMessenger::kRowIconBlocked:
        if (messageIcon) messageIcon->setVisible(0);
        if (blockedIcon) blockedIcon->setVisible(1);
        if (challengeIcon) challengeIcon->setVisible(0);
        break;
    case cFEStateNetMessenger::kRowIconMessage:
        if (messageIcon) messageIcon->setVisible(1);
        if (blockedIcon) blockedIcon->setVisible(0);
        if (challengeIcon) challengeIcon->setVisible(0);
        break;
    case cFEStateNetMessenger::kRowIconChallenge:
        if (messageIcon) messageIcon->setVisible(0);
        if (blockedIcon) blockedIcon->setVisible(0);
        if (challengeIcon) challengeIcon->setVisible(1);
        break;
    default:
        if (messageIcon) messageIcon->setVisible(0);
        if (blockedIcon) blockedIcon->setVisible(0);
        if (challengeIcon) challengeIcon->setVisible(0);
        break;
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatenetmessenger", cFEStateNetMessenger_setRowName);
#ifdef SKIP_ASM
struct cUIText;

/**
 * Writes a name into buddy row @p index ("persona%02d") and stores @p rosterIndex in the text's miMiscData.
 *
 * cFEStateNetMessenger_onWidgetEvent reads that word back (+0x18) as the roster index when the row is picked.
 *
 * @param index  visible row (0..14)
 * @param str  the name to show
 * @param rosterIndex  roster index, or -1 for an empty row
 */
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
INCLUDE_ASM("fe/festatenetmessenger", cFEStateNetMessenger_colourRow);
#ifdef SKIP_ASM
struct cUIText;

static inline void* GetSession_001A66A8()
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
 * Colours a buddy row: orange when highlighted, otherwise by the buddy's status.
 *
 * Highlighted (@p flag): "overlay%02d" (1, 0.61, 0.24, 0) and "persona%02d" white. Otherwise rows past the list get a
 * cleared overlay; listed rows get a white name and an overlay by cFEStateNetMessenger_getBuddyStatus: kBuddyOnline light blue, kBuddyFlagged
 * grey, kBuddyOffline dark blue (vtable entry 11, setColour).
 *
 * @param index  visible row (0..14)
 * @param flag  non-zero for the highlighted row
 */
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
    if (idx >= (unsigned int)(mNames.mpFinish - mNames.mpStart)) {
        overlay->setColour(tARGB(0.0f, 0.0f, 0.0f, 0.0f));
        return;
    }
    persona->setColour(tARGB(1.0f, 0.0f, 0.0f, 0.0f));
    switch (getBuddyStatus(((BuddyMan*)GetSession_001A66A8())->findRosterEntryNoCase((void**)mNames[idx]))) {
    case cFEStateNetMessenger::kBuddyOnline:
        overlay->setColour(tARGB(1.0f, 0.5372549f, 0.7411765f, 0.8745099f));
        break;
    case cFEStateNetMessenger::kBuddyFlagged:
        overlay->setColour(tARGB(1.0f, 128.0f / 255.0f, 128.0f / 255.0f, 128.0f / 255.0f));
        break;
    case cFEStateNetMessenger::kBuddyOffline:
    default:
        overlay->setColour(tARGB(1.0f, 78.0f / 255.0f, 139.0f / 255.0f, 179.0f / 255.0f));
        break;
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatenetmessenger", cFEStateNetMessenger_redrawList);
#ifdef SKIP_ASM
extern "C" void cFEStateNetMessenger_updatePendingHints(cFEStateNetMessenger* self);
extern "C" void cFEStateNetMessenger_removeStaleNames(cFEStateNetMessenger* self);
extern "C" void cFEStateNetMessenger_fillRow(cFEStateNetMessenger* self, unsigned int index, const char* name, int a3);

static inline void* GetSession_001A6978()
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



static inline unsigned int Size_001A6978(cFEStateNetMessenger* feStateNetMessenger)
{
    return feStateNetMessenger->mNames.mpFinish - feStateNetMessenger->mNames.mpStart;
}

/**
 * Redraws the buddy list: drops stale names, fills the 15 rows from miScrollOffset and updates the selection.
 *
 * Removes names that left the roster (cFEStateNetMessenger_removeStaleNames), refreshes the next-pending hints (cFEStateNetMessenger_updatePendingHints), clamps the
 * first row so the last 15 entries fill the view, fills each row (cFEStateNetMessenger_fillRow, cFEStateNetMessenger_colourRow), resizes "playerMenu"
 * (at least 1 item), shows the selected buddy's details (cFEStateNetMessenger_showBuddyDetails) and icon (cFEStateNetMessenger_showRowSelectIcon, cFEStateNetMessenger_colourRow), then
 * blanks the rows after the filled ones.
 *
 */
void cFEStateNetMessenger::redrawList()
{
    cFEStateNetMessenger* self = this;
    if (((void*)self->mpScreen) == 0) {
        return;
    }
    self->removeStaleNames();
    self->updatePendingHints();
    unsigned int n = Size_001A6978(self);
    unsigned int first = ((unsigned int)self->miScrollOffset);
    if (n >= 16) {
        if (n - first < 15) {
            int top = n - 15;
            first = top;
        }
    }
    int count = 0;
    int row = 0;
    while (row < 15 && first < Size_001A6978(self)) {
        // through a pointer to the entry: retail adds base first (mpStart[first] puts the index first)
        cBXString** entry = &self->mNames.mpStart[first];
        cBXString* name = *entry;
        int idx = ((BuddyMan*)GetSession_001A6978())->findRosterEntryNoCase((void**)name);
        if (idx < 0) {
            self->fillRow(row, 0, -1);
        } else {
            count++;
            self->fillRow(row, (const char*)((BuddyMan*)GetSession_001A6978())->getRosterEntry(idx), idx);
            self->colourRow(row, 0);
        }
        row++;
        first++;
    }
    cUIMenu* menu = static_cast<cUIMenu*>(self->mpScreen->getObjectByHashName(GetHashValue32("playerMenu")));
    if (menu != 0) {
        if (menu->mScrollItemNum != Size_001A6978(self)) {
            menu->setScrollableMenu(Size_001A6978(self));
            if (Size_001A6978(self) == 0) {
                menu->setScrollableMenu(1);
            }
        }
        if (self->showBuddyDetails(menu->mScrollItemCurrent) != 0 && Size_001A6978(self) != 0) {
            self->showRowSelectIcon(menu->mScrollItemCurrent - menu->mScrollItemOffset);
            self->colourRow(menu->mScrollItemCurrent - menu->mScrollItemOffset, 1);
        } else {
            self->showRowSelectIcon(-1);
        }
    }
    for (row = count; row < 15; row++) {
        self->fillRow(row, 0, -1);
        self->colourRow(row, 0);
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatenetmessenger", cFEStateNetMessenger_selectMenuItem);
#ifdef SKIP_ASM
/**
 * Selects entry @p idx of the "playerMenu" menu (cUIMenu_setSelectedByIndex) when the screen exists.
 *
 * @param idx  menu index; negative values are ignored
 */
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
INCLUDE_ASM("fe/festatenetmessenger", cFEStateNetMessenger_updatePendingHints);
#ifdef SKIP_ASM
static inline int Count1A6CA0(BuddyMan* s) { return s->mChallengers._M_finish - s->mChallengers._M_start; }

static inline void* GetSession_001A6CA0()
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
 * Updates the "next challenge / next message" hints from the first pending buddy (cFEStateNetMessenger_selectPendingBuddy).
 *
 * Shows "ps2L1" and "TextEqGoToNext" when miSelectedIndex >= 0, and then "IconNextChallenge" when BuddyMan has
 * challengers, else "IconNextMessage"; both icons are hidden when nothing is pending.
 */
void cFEStateNetMessenger::updatePendingHints()
{
    if (mpScreen == 0) {
        return;
    }
    selectPendingBuddy();
    int has = miSelectedIndex >= 0;
    cUIThing* hintObj = (cUIThing*)mpScreen->getObjectByHashName(GetHashValue32("ps2L1"));
    if (hintObj != 0) {
        hintObj->setVisible(has);
    }
    hintObj = (cUIThing*)mpScreen->getObjectByHashName(GetHashValue32("TextEqGoToNext"));
    if (hintObj != 0) {
        hintObj->setVisible(has);
    }
    cUIThing* challengeIcon = (cUIThing*)mpScreen->getObjectByHashName(GetHashValue32("IconNextChallenge"));
    cUIThing* messageIcon = (cUIThing*)mpScreen->getObjectByHashName(GetHashValue32("IconNextMessage"));
    if (challengeIcon != 0 && messageIcon != 0) {
        if (!has) {
            challengeIcon->setVisible(0);
            messageIcon->setVisible(0);
        } else if (Count1A6CA0((BuddyMan*)GetSession_001A6CA0()) != 0) {
            challengeIcon->setVisible(has);
            messageIcon->setVisible(0);
        } else {
            messageIcon->setVisible(has);
            challengeIcon->setVisible(0);
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatenetmessenger", cFEStateNetMessenger_removeStaleNames);
#ifdef SKIP_ASM
static inline void* GetSession_001A6E70()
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


static inline cBXString** Copy1A6E70(cBXString** first, cBXString** last, cBXString** result)
{
    func_0041610C(result, first, (last - first) * sizeof(cBXString*));
    return result + (last - first);
}


// mNames.erase(pos): closes the gap at pos. names is &self->mNames (retail reads the end through both). Passing pos
// to an inline function keeps retail's index-first address add.
static inline void Erase1A6E70(cFEStateNetMessenger* self, tFEStringPtrVector* names, cBXString** pos)
{
    if (pos + 1 != self->mNames.mpFinish) {
        Copy1A6E70(pos + 1, names->mpFinish, pos);
    }
    self->mNames.mpFinish--;
}


/**
 * Removes from mNames every name the BuddyMan roster no longer has (BuddyMan_findRosterEntryNoCase < 0).
 *
 * Walks backwards and closes each gap with Erase1A6E70 (Copy1A6E70). The removed cBXStrings are neither destroyed nor
 * freed (likely leak).
 */
void cFEStateNetMessenger::removeStaleNames()
{
    int i;
    for (i = (mNames.mpFinish - mNames.mpStart) - 1; i >= 0; i--) {
        tFEStringPtrVector* feStringPtrVector = &mNames;
        // through a pointer to the entry: retail adds base first (mpStart[i] puts the index first)
        cBXString** entry = &mNames.mpStart[i];
        cBXString* name = *entry;
        if (((BuddyMan*)GetSession_001A6E70())->findRosterEntryNoCase((void**)name) < 0) {
            Erase1A6E70(this, feStringPtrVector, &mNames.mpStart[i]);
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatenetmessenger", func_001A6F70);
#ifdef SKIP_ASM
static inline void* GetSession_001A6F70()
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
 * Calls BuddyMan_moveToRosterList(name, 2) for each roster entry with flag 0x100000 that has no challenge and no message.
 *
 * Walks the BuddyMan roster (BuddyMan_getNumRosterEntries, BuddyMan_getRosterEntry); the challenge and message checks are BuddyMan_hasChallengeFrom and
 * BuddyMan_hasMessageFrom. No caller or vtable reference was found.
 */
extern "C" void func_001A6F70(void)
{
    char buf[0x10];
    int n = ((BuddyMan*)GetSession_001A6F70())->getNumRosterEntries();
    for (int i = 0; i < n; i++) {
        const char* name = (const char*)((BuddyMan*)GetSession_001A6F70())->getRosterEntry(i);
        if (name != 0 && ((BuddyMan*)GetSession_001A6F70())->isTempEntry(i) != 0) {
            int hasEntry = ((BuddyMan*)GetSession_001A6F70())->hasChallengeFrom((char*)name);
            int hasMessages = ((BuddyMan*)GetSession_001A6F70())->hasMessageFrom(name);
            if (hasEntry == 0 && hasMessages == 0)
                ((BuddyMan*)GetSession_001A6F70())->moveToRosterList(name, 2, buf);
        }
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("fe/festatenetmessenger", cFEStateNetMessenger_fillRow);
#ifdef SKIP_ASM
static inline void* GetSession_001A71B0()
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
 * Fills one buddy row: status icon (cFEStateNetMessenger_setRowStatusIcon) and name (cFEStateNetMessenger_setRowName), or a blank highlighted row.
 *
 * A null @p name blanks the row (no icon, name " ", highlighted colour). Otherwise the icon is 2 for a pending
 * challenge (BuddyMan_hasChallengeFrom), 0 for a blocked user (BuddyMan_isBlockedByName), 1 for unread messages (BuddyMan_hasMessageFrom), else none.
 *
 * @param index  visible row (0..14)
 * @param name  roster entry (its name first), or 0
 * @param rosterIndex  roster index stored in the row's text
 */
void cFEStateNetMessenger::fillRow(unsigned int index, const char* name, int rosterIndex)
{
    if (index >= 15) {
        return;
    }
    if (name == 0) {
        setRowStatusIcon(index, 3);
        setRowName(index, " ", rosterIndex);
        colourRow(index, 1);
        return;
    }
    if (((BuddyMan*)GetSession_001A71B0())->hasChallengeFrom((char*)name)) {
        setRowStatusIcon(index, 2);
    } else if (((BuddyMan*)GetSession_001A71B0())->isBlockedByName(name)) {
        setRowStatusIcon(index, 0);
    } else if (((BuddyMan*)GetSession_001A71B0())->hasMessageFrom(name)) {
        setRowStatusIcon(index, 1);
    } else {
        setRowStatusIcon(index, 3);
    }
    setRowName(index, name, rosterIndex);
}
#endif

//100%
INCLUDE_ASM("fe/festatenetmessenger", cFEStateNet_showBuddyPresence);
#ifdef SKIP_ASM
struct cUIText;
extern "C" const char* cDirtysock_tag_TagFieldFind(const char* record, const char* name);
extern "C" void strcpy1(void* str, const unsigned short* src);
// PORT: sprintf1 is a varargs formatter (dst, fmt, ...); the unit declares a 3-arg view
extern "C" void sprintf1_1A7390(void* str, const unsigned short* fmt, ...) __asm__("sprintf1");

static inline unsigned short* Loc1A7390(char* name)
{
    cFELocale* obj = SSXApp->FELocale;
    return obj->getStringByHash(GetHashValue32(name));
}

/**
 * Shows a buddy's presence in "TextBuddyLocation" from the roster entry's LOCID/SZ1 presence tags.
 *
 * Reads LOCID, SSX3ID and SZ1..SZ3 from the entry's tag text (+0x54). With @p mode 0 it shows "name tags" wrapped over
 * the name and location texts (cFont_textSmartLimit1). Otherwise LOCID selects the text: 0 Online, 1 Offline, 2 Lobby, 3 Room
 * ("kT_279PresenceRoom" + room name from SZ1, buildRoomDisplayName), 4 News, 5 Stats, 6 Selecting, 7 Challenging %s, 8
 * BeingChallenged %s, 9 Racing %s (SZ1), 10 Messenger. Other values leave the text unchanged.
 *
 * @param name  BuddyMan roster entry (name first, tag text at +0x54)
 * @param mode  0 for the raw dump, else the localised presence (cFEStateNetMessenger_showBuddyDetails passes BuddyMan_isInSameGame's result)
 */
void cFEStateNet::showBuddyPresence(const char* name, int mode)
{
    unsigned short out[80];
    char detail1[0x20];
    char detail2[0x20];
    char detail3[0x20];
    void* screen = mpScreen;
    if (screen == 0 || name == 0) {
        return;
    }
    cUIText* uiText = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32("TextBuddyName"));
    cUIText* locationText = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32("TextBuddyLocation"));
    if (locationText == 0) {
        return;
    }
    const char* tags = name + 0x54;
    unsigned int state = cDirtysock_tag_TagFieldGetNumber(cDirtysock_tag_TagFieldFind(tags, "LOCID"), -1);
    cDirtysock_tag_TagFieldGetNumber(cDirtysock_tag_TagFieldFind(tags, "SSX3ID"), -1);
    cDirtysock_tag_TagFieldGetString(cDirtysock_tag_TagFieldFind(tags, "SZ1"), detail1, 0x20, "");
    cDirtysock_tag_TagFieldGetString(cDirtysock_tag_TagFieldFind(tags, "SZ2"), detail2, 0x20, "");
    cDirtysock_tag_TagFieldGetString(cDirtysock_tag_TagFieldFind(tags, "SZ3"), detail3, 0x20, "");
    if (mode == 0) {
        char buf[0x60];
        unsigned short wide[0x60];
        unsigned short wrapped[0x60];
        float size[4];
        strcpy(buf, name);
        strcat(buf, " ");
        strcat(buf, tags);
        _Utf8DecodeStringToUCS2(wide, 0x60, buf);
#if RETAIL_VTABLES
        sVEntry<int(void*, float*)>* vt = (sVEntry<int(void*, float*)>*)VPTR_OF(cListNode, uiText);
        vt[20].fn(vthis(uiText, vt[20]), size);
#else
        t3Vector textSize;
        uiText->getSize(&textSize);
        size[0] = textSize.x;
#endif /* RETAIL_VTABLES */
        t3Vector scale = *(&uiText->mScale);
        unsigned short* rest = uiText->getFont()->textSmartLimit1(scale.x, size[0], wide, wrapped, 0x30);
        uiText->setUnicodeString(wrapped);
        if (rest != 0) {
            locationText->setUnicodeString(rest);
        } else {
            locationText->setAsciiString(" ");
        }
        return;
    }
    switch (state) {
    case 1:
        locationText->setUnicodeStringByID(GetHashValue32("kT_279PresenceOffline"));
        break;
    case 0:
        locationText->setUnicodeStringByID(GetHashValue32("kT_279PresenceOnline"));
        break;
    case 2:
        locationText->setUnicodeStringByID(GetHashValue32("kT_279PresenceLobby"));
        break;
    case 4:
        locationText->setUnicodeStringByID(GetHashValue32("kT_279PresenceNews"));
        break;
    case 5:
        locationText->setUnicodeStringByID(GetHashValue32("kT_279PresenceStats"));
        break;
    case 10:
        locationText->setUnicodeStringByID(GetHashValue32("kT_279PresenceMessenger"));
        break;
    case 6:
        locationText->setUnicodeStringByID(GetHashValue32("kT_279PresenceSelecting"));
        break;
    case 3: {
        unsigned short w1[0x40];
        unsigned short* str = Loc1A7390("kT_279PresenceRoom");
        char sp[] = " ";
        unsigned short wsp[8];
        UIAsciiToUnicode(wsp, sp);
        buildRoomDisplayName(detail1, w1);
        strcpy1(out, str);
        strcat1(out, wsp);
        strcat1(out, w1);
        locationText->setUnicodeString(out);
        break;
    }
    case 8:
        sprintf1_1A7390(out, Loc1A7390("kT_279PresenceBeingChallenged"), detail1);
        locationText->setUnicodeString(out);
        break;
    case 7:
        sprintf1_1A7390(out, Loc1A7390("kT_279PresenceChallenging"), detail1);
        locationText->setUnicodeString(out);
        break;
    case 9:
        sprintf1_1A7390(out, Loc1A7390("kT_279PresenceRacing"), detail1);
        locationText->setUnicodeString(out);
        break;
    }
}
#endif
