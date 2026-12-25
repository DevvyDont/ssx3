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
#include "ui/uitextscroll.h"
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
#include "be/beintmission.h"
#include "be/beintstat.h"
#include "online/connman.h"
#include "bx/bxutil.h"
#include "bx/memnew.h"
#include "bx/memory.h"
#include "dirtysock/tags.h"
#include "fe/festatecharselect.h"
#include "fe/festaterewards.h"
#include "fe/messagecenter.h"
#include "fe/ovstate.h"
#include "libc.h"
#include "util/bxps2memcard.h"
#include "fe/festatemainmenu.h"
#include "fe/festateruleselect.h"

#ifdef SKIP_ASM
extern "C" int BuddyMan_isLoggedIn(void* self);
#endif

//100%
INCLUDE_ASM("fe/festatereadmessagepopup", __24cFEStateReadMessagePopupP9cUIEngineP11cFEStateNetPCc);
#ifdef SKIP_ASM
/**
 * Constructs the private-message conversation popup for one sender.
 *
 * Runs the cFEStateNet constructor (cFEStateNet::cFEStateNet) with the engine and parent, stores cFEStateReadMessagePopup_vtbl,
 * builds mszSender from @p name, sets mbResetScroll 1, mHashName 0x49, mScrollIndex 0, empties mMessages and sets
 * mTextColour to white (1, 1, 1, 1).
 *
 * @param engine  the UI engine (On Tour cUIState's pEngine)
 * @param owner  the parent state, the messenger (On Tour pParentState)
 * @param name  the other player's name
 */
cFEStateReadMessagePopup::cFEStateReadMessagePopup(cUIEngine* engine, cFEStateNet* owner, const char* name)
    : cFEStateNet(engine, owner), mszSender(name)
{
    // An unused 16-byte local is needed to reproduce the 0x50-byte frame.
    int frameFiller[4];
    mbResetScroll = 1;
    mHashName = 73;
    mScrollIndex = 0;
    mMessages.mpStart = 0;
    mMessages.mpFinish = 0;
    mMessages.mpEndOfStorage = 0;
    tARGB white;
    white.A = 1.0f;
    white.R = 1.0f;
    white.G = 1.0f;
    white.B = 1.0f;
    mTextColour = white;
}
#endif

//100%
INCLUDE_ASM("fe/festatereadmessagepopup", _$_24cFEStateReadMessagePopup);
#ifdef SKIP_ASM
static inline void Dealloc1A7848(cPrivateMessage** p, int n)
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
 * Destroys the read-message popup: deletes every message in mMessages (through their virtual destructors, last first),
 * frees the vector's storage and destroys the sender string (mszSender); the cFEStateNet part does the rest and frees
 * it when asked.
 */
cFEStateReadMessagePopup::~cFEStateReadMessagePopup()
{
    for (;;) {
        if (mMessages.mpStart == mMessages.mpFinish) break;
        cPrivateMessage* message = mMessages.mpFinish[-1];
        mMessages.mpFinish--;
        delete message;
    }
    tFEPrivateMessageVector* messages = &mMessages;
    cPrivateMessage** first = mMessages.mpStart;
    cPrivateMessage** last = mMessages.mpFinish;
    func_0041610C(first, last, (messages->mpFinish - last) * sizeof(cPrivateMessage*));
    mMessages.mpFinish -= last - first;
    Dealloc1A7848(messages->mpStart, mMessages.mpEndOfStorage - mMessages.mpStart);
}
#endif

//100%
INCLUDE_ASM("fe/festatereadmessagepopup", onCreateScreen__24cFEStateReadMessagePopup);
#ifdef SKIP_ASM
struct cUIText;

/**
 * Creates the conversation screen "282ReadPrivateMessage" and wires its chat scroller.
 *
 * Adds and plays the screen, sets bit 0 of "AgreementSlider"'s attributes (+0x14) and links it to "ChatUpArrow",
 * "ChatDownArrow" and "slideroutline2" (+0x7C..+0x84, mode 2 at +0x88). "textScrollChat", when found, gets bit 0 of
 * +0x74 and bit 7 of +0x14, cUITextScroll::setInputMap(1), setVisible(1), setColour (1, 0, 0, 0), a copy of
 * mTextColour at +0xA8 and the slider at +0xB8.
 */
void cFEStateReadMessagePopup::onCreateScreen()
{
    cUIEngine* engine = mpEngine;
    cUIScreen* screen = (cUIScreen*)engine->addScreenByHashName(this, GetHashValue32("282ReadPrivateMessage"), 0);
    mpScreen = screen;
    if (screen != 0) {
        screen->playFrame(0, 0);
    }
    cUIScrollBar* scrollBar = static_cast<cUIScrollBar*>(mpScreen->getObjectByHashName(
            GetHashValue32("AgreementSlider")));
    scrollBar->mAttr.mOrientation = cUIThing::kORIENTATION_VERTICAL;
    void* upArrow = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32("ChatUpArrow"));
    void* downArrow = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32("ChatDownArrow"));
    void* sliderOutline = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32("slideroutline2"));
    *(void**)(float*)&scrollBar->mpUpArrow = upArrow;
    *(void**)(float*)&scrollBar->mpDownArrow = downArrow;
    *(void**)(float*)&scrollBar->mpHideOnEmpty = sliderOutline;
    scrollBar->meHideState = 2;
    cUITextScroll* textScroll = static_cast<cUITextScroll*>(mpScreen->getObjectByHashName(
            GetHashValue32("textScrollChat")));
    if (((char*)textScroll) != 0) {
        textScroll->mAttrTextScroll.mMode = 1;
        textScroll->setInputMap(1);
        textScroll->setVisible(1);
        textScroll->mAttr.mWrap = true;
        textScroll->setColour(tARGB(1.0f, 0.0f, 0.0f, 0.0f));
        *(tARGB*)(int*)&textScroll->mSelectedColour = *(&mTextColour);
        textScroll->mpScrollBar = (cUIThing*)scrollBar;
    }
}
#endif


//100%
INCLUDE_ASM("fe/festatereadmessagepopup", onUpdate__24cFEStateReadMessagePopup);
#ifdef SKIP_ASM
/**
 * Updates the private-message popup: just the cFEStateNet update (cFEStateNet::onUpdate).
 */
void cFEStateReadMessagePopup::onUpdate()
{
    cFEStateNet::onUpdate();
}
#endif

//100%
INCLUDE_ASM("fe/festatereadmessagepopup", publishPresence__24cFEStateReadMessagePopup);
#ifdef SKIP_ASM
/**
 * Publishes the player's buddy presence as "in the messenger" (cFEStateReadMessagePopup's vtable entry 32).
 *
 * Same body as cFEStateNetMessenger::publishPresence: takes the buddy manager (BuddyMan_mBuddyMan, created with BuddyMan::createInstance when missing and
 * reconnected with BuddyMan::reconnect when BuddyMan_isLoggedIn says it is not connected) and calls BuddyMan::setPresence(.., 1, 10, 0, 0,
 * 0).
 */
void cFEStateReadMessagePopup::publishPresence()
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
INCLUDE_ASM("fe/festatereadmessagepopup", onWidgetCreate__24cFEStateReadMessagePopupP8cUIThing);
#ifdef SKIP_ASM
/**
 * Widget-creation hook of the private-message popup: empty, the widgets are found in onCreateScreen instead.
 */
void cFEStateReadMessagePopup::onWidgetCreate(cUIThing*)
{
}
#endif

//100%
INCLUDE_ASM("fe/festatereadmessagepopup", onWidgetEvent__24cFEStateReadMessagePopupP8cUIThingUi);
#ifdef SKIP_ASM
extern "C" void redrawConversation__24cFEStateReadMessagePopup(cFEStateReadMessagePopup* self);
extern "C" void addOwnReply__24cFEStateReadMessagePopupPCc(cFEStateReadMessagePopup* self, const char* name);

/**
 * Handles the private-message popup's widget events: back, reply with the keyboard, and sending the typed reply.
 *
 * kONPREV tells the parent state (slot 17, onPopupEvent) the popup was backed out of (kONSCREENPOPUPPREV). kONNEXT
 * opens the
 * keyboard (cFEStateNet::openKeyboardWithAsciiLabel) titled with mszSender, empty, at most 63 characters, as a regular keyboard (meType 0) with
 * key 0x4B included and mbReferEventsToParent set. kONKEYBOARDEND (the keyboard finished) adds the typed text to the
 * conversation (cFEStateReadMessagePopup::addOwnReply), makes sure BuddyMan exists and is connected, sends the text to mszSender
 * (BuddyMan::sendMessage) and refreshes the list (cFEStateReadMessagePopup::redrawConversation). kONOPTION is ignored; the rest go to the cFEStateNet handler
 * (cFEStateNet::onWidgetEvent).
 *
 * @param pWidget  the widget (On Tour pWidget)
 * @param msg  the widget event (On Tour Event)
 */
void cFEStateReadMessagePopup::onWidgetEvent(cUIThing* pWidget, unsigned int msg)
{
    switch (msg) {
    case cUIState::kONPREV:
        mpParentState->onPopupEvent(this, cUIState::kONSCREENPOPUPPREV);
        break;
    case cUIState::kONNEXT:
        this->openKeyboardWithAsciiLabel(0, mszSender.Str, "", 0, 0, 0x3F);
        mpKeyboard->meType = 0;
        mpKeyboard->setIncludeKey(75, 1, eKeyStateType_Both);
        mpKeyboard->setIncludeQuickKeyRow(true);
        mpKeyboard->mbReferEventsToParent = 1;
        break;
    case cUIState::kONOPTION:
        break;
    case cUIState::kONKEYBOARDEND:
        this->addOwnReply(mpKeyboard->mszEditString);
        if (BuddyMan_mBuddyMan == 0) {
            BuddyMan::createInstance();
        }
        if (BuddyMan_isLoggedIn(BuddyMan_mBuddyMan) == 0) {
            BuddyMan_mBuddyMan->reconnect();
        }
        if (BuddyMan_mBuddyMan == 0) {
            LobbyMan_mLobbyMan->disconnect();
        }
        BuddyMan_mBuddyMan->sendMessage(mszSender.Str, mpKeyboard->mszEditString);
        this->redrawConversation();
        break;
    default:
        cFEStateNet::onWidgetEvent(pWidget, msg);
        break;
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatereadmessagepopup", onWidgetMenu__24cFEStateReadMessagePopupP7cUIMenuUiUi);
#ifdef SKIP_ASM
/**
 * Handles menu events on the private-message popup: kSCROLLUPDATE (the text scroller moved) stores the index and
 * refreshes.
 *
 * The index goes to mScrollIndex and cFEStateReadMessagePopup::redrawConversation rebuilds the conversation.
 *
 * @param pMenu  the menu (On Tour pMenu); unused
 * @param Event  the menu event (On Tour Event)
 * @param index  the new index (On Tour index)
 * @return 0 for kSCROLLUPDATE, else 0x101
 */
int cFEStateReadMessagePopup::onWidgetMenu(cUIMenu*pMenu, unsigned int Event, unsigned int index)
{
    if (Event == cUIMenu::kSCROLLUPDATE) {
        mScrollIndex = index;
        this->redrawConversation();
        return 0;
    }
    return 257;
}
#endif

//100%
INCLUDE_ASM("fe/festatereadmessagepopup", onNetEvent__24cFEStateReadMessagePopupiPv);
#ifdef SKIP_ASM
extern "C" void collectSenderMessages__24cFEStateReadMessagePopup(cFEStateReadMessagePopup* self);
/**
 * Handles online events in the read-message popup (cFEStateReadMessagePopup's vtable entry 31).
 *
 * Event 265 (new private messages) moves the sender's messages in (cFEStateReadMessagePopup::collectSenderMessages) and redraws the conversation
 * (cFEStateReadMessagePopup::redrawConversation); others go to cFEStateNet::onNetEvent.
 *
 * @param msg   event type
 * @param data  the event's data, passed on to cFEStateNet::onNetEvent
 * @return 0 for 265, else cFEStateNet::onNetEvent's result
 */
int cFEStateReadMessagePopup::onNetEvent(int msg, void* data)
{
    if (msg == 265) {
        collectSenderMessages();
        redrawConversation();
        return 0;
    }
    return cFEStateNet::onNetEvent(msg, data);
}
#endif

//100%
INCLUDE_ASM("fe/festatereadmessagepopup", onGainTransition__24cFEStateReadMessagePopupb);
#ifdef SKIP_ASM
/**
 * Prepares the private-message popup as it opens: refreshes BuddyMan, takes the sender's messages and lists them.
 *
 * Calls its slot 32 (cFEStateReadMessagePopup::publishPresence: BuddyMan get-or-create, reconnect, then BuddyMan::setPresence(1, 10)), moves BuddyMan's
 * messages from mszSender into mMessages (cFEStateReadMessagePopup::collectSenderMessages) and refreshes the list (cFEStateReadMessagePopup::redrawConversation).
 *
 * @return 1 (the transition is done)
 */
bool cFEStateReadMessagePopup::onGainTransition(bool)
{
    publishPresence();
    this->collectSenderMessages();
    this->redrawConversation();
    return true;
}
#endif

//100%
INCLUDE_ASM("fe/festatereadmessagepopup", addMessage__24cFEStateReadMessagePopupPv);
#ifdef SKIP_ASM
extern "C" void insertAux__23tFEPrivateMessageVectorPP15cPrivateMessageRCP15cPrivateMessage(tFEPrivateMessageVector* vec, cPrivateMessage** pos, cPrivateMessage* const* x);

static inline cPrivateMessage** Copy1A7DD8(cPrivateMessage** first, cPrivateMessage** last, cPrivateMessage** result)
{
    func_0041610C(result, first, (last - first) * sizeof(cPrivateMessage*));
    return result + (last - first);
}


/**
 * Appends a cPrivateMessage to mMessages, first deleting the oldest messages while 31 or more are kept.
 *
 * The oldest ones are deleted through their vtable entry 1 (destructor, flags 3). Grows the vector with tFEPrivateMessageVector::insertAux
 * when it is full.
 *
 * @param item  the cPrivateMessage to add
 */
void cFEStateReadMessagePopup::addMessage(void* item)
{
    cFEStateReadMessagePopup* self = this;
    cPrivateMessage* x = (cPrivateMessage*)item;
    for (;;) {
        if ((unsigned int)(self->mMessages.mpFinish - self->mMessages.mpStart) < 31) break;
        tFEPrivateMessageVector* messages = &self->mMessages;
        cPrivateMessage** pos = self->mMessages.mpStart;
        cPrivateMessage* oldest = *pos;
        if (oldest) {
            if (pos + 1 != self->mMessages.mpFinish) {
                Copy1A7DD8(pos + 1, messages->mpFinish, pos);
            }
            self->mMessages.mpFinish--;
            delete oldest;
        }
    }
    tFEPrivateMessageVector* messageVec = &self->mMessages;
    if (self->mMessages.mpFinish != self->mMessages.mpEndOfStorage) {
        cPrivateMessage** slot = messageVec->mpFinish;
        if (slot) *slot = x;
        self->mMessages.mpFinish++;
    } else {
        insertAux__23tFEPrivateMessageVectorPP15cPrivateMessageRCP15cPrivateMessage(messageVec, self->mMessages.mpFinish, &x);
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("fe/festatereadmessagepopup", addOwnReply__24cFEStateReadMessagePopupPCc);
#ifdef SKIP_ASM
/**
 * Adds the player's own reply to the conversation: a new cPrivateMessage (own persona, @p name, "").
 *
 * Allocates it (cMemMan_alloc(0x10, "cPrivateMessage")) from LobbyMan_mLobbyMan->mPersona, the text and an empty
 * string, and appends it with cFEStateReadMessagePopup::addMessage.
 *
 * @param name  the message text the player typed (the keyboard's mszEditString), not a name
 */
void cFEStateReadMessagePopup::addOwnReply(const char* name)
{
    addMessage(new ("cPrivateMessage", 0x20000000, 0)
                   cPrivateMessage(LobbyMan_mLobbyMan->mPersona.Str, name, ""));
}
#endif

//100%
INCLUDE_ASM("fe/festatereadmessagepopup", collectSenderMessages__24cFEStateReadMessagePopup);
#ifdef SKIP_ASM
static inline void* GetSession_001A7F78()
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
 * Moves BuddyMan's received messages from mszSender into the conversation.
 *
 * Copies each matching message (sender compared case-insensitively) into a new cPrivateMessage appended with
 * cFEStateReadMessagePopup::addMessage, then erases those messages from BuddyMan (BuddyMan::removeMessageAt), last
 * first.
 */
void cFEStateReadMessagePopup::collectSenderMessages()
{
    for (int i = 0; i < ((BuddyMan*)GetSession_001A7F78())->getNumMessages(); i++) {
        cPrivateMessage* item = (cPrivateMessage*)((BuddyMan*)GetSession_001A7F78())->getMessage(i);
        if (item != 0 && strcasecmp(item->mSender.Str, mszSender.Str) == 0) {
            addMessage(new ("cPrivateMessage", 0x20000000, 0) cPrivateMessage(*item));
        }
    }
    for (int i = ((BuddyMan*)GetSession_001A7F78())->getNumMessages() - 1; i >= 0; i--) {
        cPrivateMessage* item = (cPrivateMessage*)((BuddyMan*)GetSession_001A7F78())->getMessage(i);
        if (item != 0 && strcasecmp(item->mSender.Str, mszSender.Str) == 0) {
            ((BuddyMan*)GetSession_001A7F78())->removeMessageAt(i);
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatereadmessagepopup", redrawConversation__24cFEStateReadMessagePopup);
#ifdef SKIP_ASM
struct cUIText;
// PORT: sprintf1 is a varargs formatter (dst, fmt, ...); the unit declares a 3-arg view
extern "C" void sprintf1_1A81F0(void* str, const unsigned short* fmt, ...) __asm__("sprintf1");

static inline unsigned short* Loc1A81F0(char* name)
{
    cFELocale* obj = SSXApp->FELocale;
    return obj->getStringByHash(GetHashValue32(name));
}



static inline unsigned int Count1A81F0(cFEStateReadMessagePopup* feStateReadMessagePopup)
{
    return feStateReadMessagePopup->mMessages.mpFinish - feStateReadMessagePopup->mMessages.mpStart;
}

/**
 * Redraws the conversation: the "TextFromX" header and one "sender: text" line per message in "textScrollChat".
 *
 * The header is "kT_POPUP242PlayerID" formatted with mszSender and the first message's third string. The scroller is
 * cleared and refilled, then trimAndRestoreTextScroll restores its scroll (keep 40 lines, 8 visible) and mbResetScroll is cleared.
 */
void cFEStateReadMessagePopup::redrawConversation()
{
    char buf[0x100];
    if (mpScreen == 0) {
        return;
    }
    cUIText* text = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32("TextFromX"));
    if (text != 0 && Count1A81F0(this) != 0) {
        cPrivateMessage* msgEntry = mMessages.mpStart[0];
        char* who = mszSender.Str;
        sprintf1_1A81F0(buf, Loc1A81F0("kT_POPUP242PlayerID"), who, msgEntry->mDate.Str, "");
        text->setUnicodeString((const unsigned short*)buf);
        text->setVisible(1);
    }
    cUITextScroll* list = static_cast<cUITextScroll*>(mpScreen->getObjectByHashName(GetHashValue32("textScrollChat")));
    if (list == 0) {
        return;
    }
    unsigned short count = list->mLineSize;
    unsigned short top = list->mSelectedIndex;
    unsigned short sel = list->mLinesOffset;
    list->clearBuffer();
    unsigned int i;
    for (i = 0; i < Count1A81F0(this); i++) {
        // through a pointer to the entry: retail adds base first (mpStart[i] puts the index first)
        cPrivateMessage** entry = &mMessages.mpStart[i];
        cPrivateMessage* msgEntry = *entry;
        strcpy(buf, msgEntry->mSender.Str);
        strcat(buf, ": ");
        strcat(buf, msgEntry->mText.Str);
        list->addAsciiString(buf);
    }
    trimAndRestoreTextScroll(list, 40, 8, count, top, sel, mbResetScroll, 0);
    mbResetScroll = 0;
}
#endif

//100%
INCLUDE_ASM("fe/festatereadmessagepopup", trimAndRestoreTextScroll);
#ifdef SKIP_ASM
/**
 * Trims a text scroller and restores its scroll position after it was refilled.
 *
 * With @p trim it deletes lines from the top until @p keep remain. It then scrolls to the end when the previous
 * position was the last line (total == pos + 1) or @p scrollToEnd is set (sel = count - @p sel, top = last line), to
 * the top when pos was 0, else back to the old pos/selIndex minus the removed lines.
 *
 * @param list  the cUITextScroll
 * @param keep  lines to keep
 * @param sel  visible line count
 * @param total  line count before the refill
 * @param pos  top line before the refill
 * @param selIndex  selected line before the refill
 * @param scrollToEnd  non-zero to jump to the end
 * @param trim  non-zero to delete surplus lines
 */
extern "C" void trimAndRestoreTextScroll(cUITextScroll* list, int keep, unsigned int sel, int total, int pos, int selIndex, int scrollToEnd, int trim)
{
    if (list == 0) return;
    int toEnd = 0;
    if (total == pos + 1 || scrollToEnd != 0) toEnd = 1;
    int n = list->mLineSize - keep;
    int atStart = pos == 0;
    int removed = 0;
    if (n > 0 && trim != 0) {
        for (removed = 0; removed < n; removed++) {
            list->deleteLineByIndex(0);
        }
    }
    if (toEnd) {
        unsigned short lineCount = list->mLineSize;
        if (sel >= lineCount) {
            list->mLinesOffset = 0;
        } else {
            list->mLinesOffset = lineCount - sel;
        }
        list->mSelectedIndex = list->mLineSize - 1;
    } else if (atStart) {
        list->mLinesOffset = 0;
        list->mSelectedIndex = 0;
    } else {
        int newTop = pos - removed;
        if (newTop <= 0) {
            list->mSelectedIndex = 0;
            list->mLinesOffset = 0;
        } else {
            int newSel = selIndex - removed;
            if (newSel <= 0) {
                list->mLinesOffset = 0;
            } else {
                list->mLinesOffset = newSel;
            }
            list->mSelectedIndex = newTop;
        }
    }
}
#endif
