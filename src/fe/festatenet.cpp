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
#include "online/commsystem.h"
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
#include "ealib/ustr.h"
#include "fe/festatecharselect.h"
#include "fe/festaterewards.h"
#include "fe/messagecenter.h"
#include "libc.h"
#include "sound/audiointerface.h"
#include "ui/uistatestack.h"
#include "util/bxps2memcard.h"
#include "fe/festatemainmenu.h"
#include "fe/festateruleselect.h"

#ifdef SKIP_ASM
extern "C" int BuddyMan_isLoggedIn(void* self);
extern "C" void* cFEStateNet_onUpdate(cFEStateNet* self);
extern "C" void cFEStateNet_onWidgetEvent(cFEStateNet* self, cUIThing* a1, int msg);
extern "C" void cFEStateNet_openKeyboardWithLabelID(cFEStateNet* self, void* a1, int a2, char* a3, int a4, int a5,
    int a6);
extern "C" void* cBXString_operatorE1(void* self, const char* str);
extern "C" void* cFEStateNet_createPopup(cFEStateNet* self);
extern "C" void cFEStateNet_showPopup(cFEStateNet* self, cScreenPopup* popup);
extern "C" void cFEStateNet_setTargetUser(cFEStateNet* self, const char* str);
extern "C" void cFEStateNet_openUserPopup(cFEStateNet* self, const char* a1, int a2);
extern "C" int cFEStateNet_onPopupEvent(void* self, void* a1, int a2);
extern "C" void cFEStateNet_openPlayerMessages(cFEStateNet* self, const char* a1, void* a2, int a3);
extern "C" void cFEStateNet_showMaxBuddiesPopup(void* self);
extern "C" void cFEStateNet_challengePlayer(cFEStateNet* self, const char* a1, void* a2, int a3, int a4);
extern "C" void* cBXString_operatorE(void* self, void* other);
extern "C" void sprintf1(void* str, const unsigned short* fmt, char* buf);
extern "C" void cFEStateNet_refreshUserPopup(cFEStateNet* self, const char* a1, int a2);
extern "C" int BuddyMan_hasChallengeFrom(void* self, const char* name);
extern "C" void cFEStateNet_openKeyboardWithAsciiLabel(cFEStateNet* self, void* a1, const char* a2, char* a3, int a4,
    int a5,
        int a6);
struct cUIText;
#endif

//100%
INCLUDE_ASM("fe/festatenet", cFEStateNet_cFEStateNet);
#ifdef SKIP_ASM
extern char str_sp[];

/**
 * Constructs the cFEStateNet part of an online front-end state.
 *
 * Runs the cUIState constructor cUIState_cUIState1(engine, owner), zeroes mHasFocus..mBlockInput, mpKeyboard,
 * mpPopup, mpKeyboardText, mDisconnectPopupOpen..mpPopupTextBuf and mUserPopupOpen, sets mNeedsLobby to 1 and
 * mPopupResult to 2, stores the vtable cFEStateNet_vtbl, builds mszTargetUser as cBXString " ", allocates mMsgList's
 * sentinel node (cMemMan_alloc(0xC, "StlBlock")) linked to itself and sets mUserNum to 0. An unused 16-byte local keeps
 * the retail stack frame.
 *
 * @param engine  the UI engine (mpEngine)
 * @param owner   the parent state (mpParentState)
 */
cFEStateNet::cFEStateNet(cUIEngine* engine, cUIState* owner)
    : cUIState(engine, owner), mHasFocus(0), mLastPollFrame(0), mMessageHintFrame(0), mChallengeHintFrame(0),
      mBlockInput(0), mpKeyboard(0), mpPopup(0), mpKeyboardText(0), mNeedsLobby(1), mDisconnectPopupOpen(0),
      mLeavingOnline(0), mEventPending(0), mpPopupTextBuf(0), mPopupResult(2), mszTargetUser(str_sp), mUserPopupOpen(0)
{
    // An unused 16-byte local is needed to reproduce the 0x40-byte frame.
    int framePad[4];
    sEventList* msgList = &mMsgList;
    mMsgList.mpHead = (tEventListNode*)cMemMan_alloc(0xC, "StlBlock", 0x20000000, 0);
    msgList->mpHead->_M_next = mMsgList.mpHead;
    msgList->mpHead->_M_prev = mMsgList.mpHead;
    mUserNum = 0;
}
#endif

//100%
INCLUDE_ASM("fe/festatenet", _$_11cFEStateNet);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
extern "C" void cUIState__cUIState(void* self, int flags) __asm__("_$_8cUIState");

extern "C" void f_1A85D0(cFEStateNet* self, int flags) __asm__("_$_11cFEStateNet");
/**
 * Destroys the cFEStateNet part of an online front-end state.
 *
 * Restores the vtable cFEStateNet_vtbl, deletes every queued event in mMsgList (each through its virtual destructor),
 * frees the mpPopupTextBuf text buffer, clears the list (tLobbyEventList_clear) and frees its sentinel, destroys the
 * mszTargetUser string and runs the cUIState destructor cUIState__cUIState with @p flags.
 *
 * @param flags  g++ destructor flags, passed on to cUIState__cUIState (bit 0 frees the object)
 */
#if RETAIL_VTABLES
extern "C" void f_1A85D0(cFEStateNet* self, int flags)
{
    VPTR_OF(cListNode, self) = (void**)cFEStateNet_vtbl;
    while (self->mMsgList.first() != self->mMsgList.mpHead) {
        online_Event* queuedEvent = self->mMsgList.front();
        self->mMsgList.pop_front();
        if (queuedEvent) {
            delete queuedEvent;
        }
    }
    if (self->mpPopupTextBuf) {
        cMemMan_free(self->mpPopupTextBuf);
        self->mpPopupTextBuf = 0;
    }
    sEventList* msgList = &self->mMsgList;
    msgList->clear();
    operator_delete((int*)msgList->mpHead);
    self->mszTargetUser.~cBXString();
    cUIState__cUIState(self, flags);
}
#else
/**
 * Destroys the cFEStateNet part of an online front-end state: deletes every queued event in mMsgList (each through
 * its virtual destructor), frees the mpPopupTextBuf text buffer, then empties the list and frees its head node.
 * mszTargetUser and the cUIState base are then destroyed by their own destructors.
 */
cFEStateNet::~cFEStateNet()
{
    while (mMsgList.first() != mMsgList.mpHead) {
        online_Event* queuedEvent = mMsgList.front();
        mMsgList.pop_front();
        if (queuedEvent) {
            delete queuedEvent;
        }
    }
    if (mpPopupTextBuf) {
        cMemMan_free(mpPopupTextBuf);
        mpPopupTextBuf = 0;
    }
    mMsgList.clear();
    operator_delete((int*)mMsgList.mpHead);
}
#endif /* RETAIL_VTABLES */
#endif
#if !RETAIL_VTABLES
/**
 * Host build: retail's destructor under g++ 2.95's name, with its delete flag, for the C callers that name it (the
 * online states' destructors still written as C).
 *
 * @param flags  g++ destructor flags; bit 0 frees the object
 */
extern "C" void f_1A85D0(cFEStateNet* self, int flags)
{
    self->cFEStateNet::~cFEStateNet();
    if (flags & 1) {
        operator_delete((int*)self);
    }
}
#endif /* !RETAIL_VTABLES */

//100%
INCLUDE_ASM("fe/festatenet", cFEStateNet_setFEPath);
#ifdef SKIP_ASM
/**
 * Sets the "front-end path is online" flag cFEStateNet::fePath; leaving the online path logs out of the buddy server.
 *
 * When @p on is 0 and BuddyMan_mBuddyMan exists and is connected (BuddyMan_isLoggedIn), it disconnects it (BuddyMan_disconnect,
 * after the usual create-or-reconnect guard). The preview reads this global through
 * cFEStateNet::fePathIsOnline/getFEPath (fe/festatenet.h).
 *
 * @param on  non-zero when the front end enters the online path
 */
void cFEStateNet::setFEPath(int on)
{
    cFEStateNet::fePath = on;
    if (on == 0 && BuddyMan_mBuddyMan != 0 && BuddyMan_isLoggedIn(BuddyMan_mBuddyMan) != 0) {
        if (BuddyMan_mBuddyMan == 0) {
            BuddyMan::createInstance();
        }
        if (BuddyMan_isLoggedIn(BuddyMan_mBuddyMan) == 0) {
            BuddyMan_mBuddyMan->reconnect();
        }
        if (BuddyMan_mBuddyMan == 0) {
            LobbyMan_mLobbyMan->disconnect();
        }
        BuddyMan_mBuddyMan->disconnect();
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatenet", cFEStateNet_onCreateScreen__FPv);
#ifdef SKIP_ASM
/**
 * Does nothing: cFEStateNet's onCreateScreen (vtable entry 4), which subclasses call before creating their screen.
 */
void cFEStateNet::onCreateScreen()
{
}
#endif

//100%
INCLUDE_ASM("fe/festatenet", cFEStateNet_onUpdate);
#ifdef SKIP_ASM
extern "C" void* cFEStateNet_handleEvent(void* self, int size, int a2);

/**
 * Per-frame update shared by the online front-end states: polls the buddy session, blinks the hint icons, updates the
 * screens and delivers pending net events.
 *
 * Calls the state's own virtuals at vtable entries 27 (cFEStateNet_pollPendingMessages: polls the session for new messages and challenges
 * at most once per 60 frames) and 28 (cFEStateNet_blinkPendingHints: blinks "IconMessageHint" / "TextMessageCount" /
 * "IconChallengeHint"), then cUIState_onUpdate, and returns handleEvent cFEStateNet_handleEvent(this, 276, 0).
 */
void cFEStateNet::onUpdate()
{
    pollPendingMessages();
    blinkPendingHints();
    cUIState::onUpdate();
    cFEStateNet::handleEvent(276, 0);
}
#endif

//100%
INCLUDE_ASM("fe/festatenet", cFEStateNet_onGainFocus);
#ifdef SKIP_ASM
/**
 * Runs when an online front-end state gets the focus: refreshes the buddy presence and enables event processing.
 *
 * Calls the state's own virtual at vtable entry 32 (cFEStateNet's cFEStateNet_publishPresence unless overridden, which sets the
 * player's buddy presence through BuddyMan_setPresence), then cUIState_onGainFocus with @p pPrevState, and sets mHasFocus to 1
 * (cFEStateNet_isProcessingEvents reports the state as processing events only while it is set).
 *
 * @param pPrevState  the state that had the focus (On Tour: cUIState* pPrevState)
 */
void cFEStateNet::onGainFocus(cUIState* pPrevState)
{
    publishPresence();
    cUIState::onGainFocus(pPrevState);
    mHasFocus = 1;
}
#endif

//100%
INCLUDE_ASM("fe/festatenet", cFEStateNet_onGainTransition__FPv);
#ifdef SKIP_ASM
/**
 * Returns 0: the onGainTransition (vtable entry 7) of cFEStateNet and most online states, which plays no transition.
 *
 * @return 0
 */
bool cFEStateNet::onGainTransition(bool)
{
    return false;
}
#endif

//100%
INCLUDE_ASM("fe/festatenet", cFEStateNet_publishPresence);
#ifdef SKIP_ASM
static inline void* GetSession_001A8830()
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
 * Publishes the player's buddy presence: online when the state's vtable entry 29 says so, else offline.
 *
 * cFEStateNet's vtable entry 32, called by cFEStateNet_onGainFocus. Calls BuddyMan_setPresence on the buddy manager
 * (BuddyMan_mBuddyMan, created with BuddyMan_createInstance when missing and reconnected with BuddyMan_reconnect when BuddyMan_isLoggedIn
 * says it is not connected) with show 1 and LOCID 0 ("Online") when entry 29 (func_001DE870, returns 1 by default) is
 * non-zero, else show 0 and LOCID 1 ("Offline").
 */
void cFEStateNet::publishPresence()
{
    if (isOnlineState() != 0) {
        ((BuddyMan*)GetSession_001A8830())->setPresence(1, 0, 0, 0, 0);
    } else {
        ((BuddyMan*)GetSession_001A8830())->setPresence(0, 1, 0, 0, 0);
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatenet", cFEStateNet_onWidgetEvent);
#ifdef SKIP_ASM
/**
 * Default widget-event handling for the online front-end states: kONOPTION opens the help popup.
 *
 * When @p pWidget is set and @p msg is kONOPTION, allocates a cFEStateNetHelpPopup (cMemMan_alloc(320,
 * "cFEStateNetHelpPopup"), constructed by cFEStateNetHelpPopup_cFEStateNetHelpPopup with mpEngine and this state as
 * parent), sets its mbReferEventsToParent, lets the state fill it through its own virtual at vtable entry 25 (the
 * messenger's is cFEStateNetMessenger_fillHelpPopup) and pushes it on the engine's state stack (cUIStateStack_pushPopup on mpEngine + 0x18).
 * Other events are ignored.
 *
 * @param pWidget  the widget (On Tour: cUIThing* pWidget)
 * @param msg  the widget event
 */
void cFEStateNet::onWidgetEvent(cUIThing* pWidget, unsigned int msg)
{
    if (pWidget != 0 && msg == cUIState::kONOPTION) {
        cFEStateNetHelpPopup* helpPopup = new ("cFEStateNetHelpPopup", 0x100, 0) cFEStateNetHelpPopup(mpEngine, this);
        helpPopup->mbReferEventsToParent = 1;
        fillHelpPopup(helpPopup);
        mpEngine->mStateStack.pushPopup(helpPopup);
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatenet", cFEStateNet_validatePushState);
#ifdef SKIP_ASM
extern "C" void cFEStateNet_showDisconnectPopup(cFEStateNet* self);

/**
 * Vets a state about to be pushed: while offline it deletes it and shows the disconnect popup instead.
 *
 * cFEStateNet's vtable entry 26, called by cFEStateNet_pushState. When mNeedsLobby is set (the state needs the lobby),
 * LobbyMan_mLobbyMan->mState is 0 (disconnected) and the new state's mHashName is not one of the offline screens
 * 49 (cFEStateNetConfig), 51 (cFEStateLogin), 77 or 78 (account creation steps 1 and 2), the new state is deleted and
 * cFEStateNet_showDisconnectPopup opens the disconnect popup.
 *
 * @param msg  the state to be pushed
 * @return @p msg, or 0 when it was deleted
 */
void* cFEStateNet::validatePushState(cUIState* msg)
{
    int kind = msg->mHashName;
    if (mNeedsLobby != 0 && kind != 49 && kind != 51 && kind != 77 && kind != 78
        && LobbyMan_mLobbyMan->mState == 0) {
        delete msg;
        showDisconnectPopup();
        return 0;
    }
    return msg;
}
#endif

//100%
INCLUDE_ASM("fe/festatenet", cFEStateNet_pushState);
#ifdef SKIP_ASM
struct cUIScreen;

/**
 * Pushes a new front-end state from the root of this state's parent chain, after a TransitionOut.
 *
 * Recurses through mpParentState to the topmost state, which vets @p pState with validatePushState() (its vtable
 * entry 26); if the state survives, plays the root screen's "TransitionOut" frame (when it exists) and pushes the state
 * with cUIStateStack_pushCheck(&mpEngine->mStateStack, ..).
 *
 * @param pState  the new state
 * @return true when the state was pushed, false when it was refused
 */
bool cFEStateNet::pushState(cUIState* pState)
{
    cFEStateNet* parent = (cFEStateNet*)mpParentState;
    if (parent != 0) {
        return parent->pushState(pState);
    }
    void* item = validatePushState(pState);
    if (item != 0) {
        int frame = mpScreen->getFrameByLabel(GetHashValue32("TransitionOut"));
        if (frame != cUIScreen::kNoFrame) {
            mpScreen->playFrame(frame, 1);
        }
        mpEngine->mStateStack.pushCheck((cUIState*)item);
        return true;
    }
    return false;
}
#endif

//100%
INCLUDE_ASM("fe/festatenet", cFEStateNet_queueEvent);
#ifdef SKIP_ASM
// PORT: cMemMan_alloc is probably the game's overloaded operator new(size, tag, flags, align). Calling it as
// operator new gives gcc's malloc-like (REG_NOALIAS) aliasing that the target shows. On PC use a real operator new.

// The std::list<online::Event*>::insert(pos, x) that queueEvent inlines (SGI STL's code as g++ 2.95 ships it; the
// name is ours, as in bx/bxstringctor; the node and iterator: online/eventlist.h).
static inline tEventListIter EventList_insert(tEventListIter pos, online_Event* const& x)
{
    tEventListNode* tmp = (tEventListNode*)operator new(0xC, "StlBlock", 0x20000000, 0);
    online_Event** data = &tmp->_M_data;
    if (data != 0) {
        *data = x;
    }
    tmp->_M_next = pos.node;
    tmp->_M_prev = pos.node->_M_prev;
    ((tEventListNode*)pos.node->_M_prev)->_M_next = tmp;
    pos.node->_M_prev = tmp;
    return tmp;
}

/**
 * Queues a copy of an online event in mMsgList (the event's vtable entry 2, clone, makes the copy).
 *
 * Ignores a null event or a null copy; the copy is inserted before the list's sentinel (at the back).
 *
 * @param obj  the online::Event to copy
 */
void cFEStateNet::queueEvent(online_Event* obj)
{
    if (obj != 0) {
        online_Event* item = obj->clone();
        if (item != 0) {
            EventList_insert(mMsgList.mpHead, item);
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatenet", cFEStateNet_handleEvent);
#ifdef SKIP_ASM
/**
 * Receives an event for an online state: delivers network-error events at once and queues the others until the state
 * can process them.
 *
 * Events outside 200..278 go straight to the state's message handler (vtable entry 31). The network
 * errors kNetEvent_ConnectionMsg/kNetEvent_NetError are delivered at once when the state processes events (entry 30,
 * isProcessingEvents); kNetEvent_ConnectionMsg first resets and disconnects BuddyMan (BuddyMan_clearConnectSettings, BuddyMan_disconnect).
 * When the state cannot take it yet, mEventPending is set and the next online event re-delivers it as
 * (kNetEvent_ConnectionMsg, 0) instead of being handled; these paths return 1. Other online events except 276
 * (onUpdate's poll) are cloned into mMsgList (cFEStateNet_queueEvent). Then, unless the state is not processing events or its
 * popup defers events (mpPopup's mbDeferEventsFlag), it pops each queued event, passes it to entry 31, refreshes the
 * hints (entry 27) after 236/237/239/241/265/274/275 (menu sounds 7 for 236 and 8 for 265) and deletes it.
 *
 * @param msg  event type
 * @param pParam  the online::Event (or the poll's 0)
 * @return 1 for a network-error event, otherwise 0
 */
int cFEStateNet::handleEvent(int msg, void* pParam)
{
    online_Event* data = (online_Event*)pParam;
    if ((unsigned int)(msg - 200) < 79) {
        if ((unsigned int)(msg - 277) < 2 || mEventPending != 0) {
            if (msg == kNetEvent_ConnectionMsg && BuddyMan_mBuddyMan != 0) {
                BuddyMan_mBuddyMan->clearConnectSettings();
                BuddyMan_mBuddyMan->disconnect();
            }
            if (isProcessingEvents() != 0) {
                if ((unsigned int)(msg - 277) < 2) {
                    onNetEvent(data->mType, data);
                } else {
                    onNetEvent(277, 0);
                }
                mEventPending = 0;
            } else {
                mEventPending = 1;
            }
            return 1;
        }
        if (msg != 276) {
            queueEvent(data);
        }
        sEventList* first = &mMsgList;
        if (first->mpHead->_M_next != mMsgList.mpHead) {
            if (isProcessingEvents() == 0) {
                return 0;
            }
            if (mAttrState & 6) {
                cScreenPopup* popup = mpPopup;
                if (((char*)popup) != 0 && (char*)&popup->info != 0 && popup->info.mbDeferEventsFlag != 0) {
                    return 0;
                }
            }
            sEventList* list = &mMsgList;
            if (list->mpHead->_M_next == mMsgList.mpHead) {
                return 0;
            }
            do {
                online_Event* item = list->front();
                list->pop_front();
                onNetEvent(item->mType, item);
                switch (item->mType) {
                case 236:
                    cAudioInterface_bxAudio()->MenuSound(keMenuSoundType_FEChallenge);
                case 237:
                case 239:
                case 241:
                case 274:
                case 275:
                    pollPendingMessages();
                    break;
                case 265:
                    cAudioInterface_bxAudio()->MenuSound(keMenuSoundType_FEMail);
                    pollPendingMessages();
                    break;
                }
                delete item;
            } while (list->mpHead->_M_next != mMsgList.mpHead);
        }
        return 0;
    }
    onNetEvent(msg, data);
    return 0;
}
#endif

//100%
INCLUDE_ASM("fe/festatenet", cFEStateNet_onNetEvent);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
extern "C" int LobbyMan_getRoomName(void* self);
extern "C" void* cFEStateOnlineMainMenu_cFEStateOnlineMainMenu(cFEStateNet* mem, cUIEngine* a1);
extern "C" void cFEStateNet_showNetInterruptedAndLogOut(cFEStateNet* self);
extern "C" void cFEStateNet_buildErrorPopup(cFEStateNet* self, void** popup, void* owner, online_ErrorEvent* data);

/**
 * Default handler for online events delivered to a cFEStateNet (vtable entry 31).
 *
 * kNetEvent_ConnectionMsg/kNetEvent_NetError (network errors) open the disconnect popup (cFEStateNet_showDisconnectPopup).
 * kNetEvent_RoomSelected pushes a new cFEStateLobbyMenu (2948 bytes) unless the player is in a room (LobbyMan_getRoomName);
 * 239 pushes cFEStateOnlineMainMenu. kNetEvent_Error (an error event) with code 'time' shows cFEStateNet_showNetInterruptedAndLogOut, any other
 * code the error popup built by cFEStateNet_buildErrorPopup. 221, kNetEvent_Chat, 224 and kNetEvent_RankListUpdate are passed to
 * mpParentState's handleEvent (its vtable entry 24); the `//` comment above calls that state the child. Pushes go
 * through cFEStateNet_pushState.
 *
 * @param msg  event type
 * @param data  the event
 * @return 0
 */
int cFEStateNet::onNetEvent(int msg, void* data)
{
    cFEStateNet* obj = (cFEStateNet*)this;
    switch (msg) {
    case kNetEvent_ConnectionMsg:
    case kNetEvent_NetError:
        this->showDisconnectPopup();
        break;
    case kNetEvent_RoomSelected:
        if (LobbyMan_getRoomName(LobbyMan_mLobbyMan) == 0) {
            pushState(new ("cFEStateLobbyMenu", 0, 0) cFEStateLobbyMenu(obj->mpEngine));
        }
        break;
    case 239:
        pushState(new ("cFEStateOnlineMainMenu", 0, 0) cFEStateOnlineMainMenu(obj->mpEngine));
        break;
    case kNetEvent_Error:
        if (((online_ErrorEvent*)data)->mError == kLobbyErr_time) {
            this->showNetInterruptedAndLogOut();
        } else {
            void* popup = this->createPopup();
            this->buildErrorPopup(&popup, this, (online_ErrorEvent*)data);
            this->showPopup((cScreenPopup*)popup);
        }
        break;
    case 221:
    case kNetEvent_Chat:
    case 224:
    case kNetEvent_RankListUpdate: {
        cUIState* child = obj->mpParentState;
        if (child != 0) {
            child->handleEvent(msg, data);
        }
        break;
    }
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("fe/festatenet", cFEStateNet_showNetInterruptedAndLogOut);
#ifdef SKIP_ASM
extern "C" int* lobbyman_getConnMan();

static inline void* GetSession_001A8F98()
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
 * Shows the "network interrupted" popup and logs out of every online service.
 *
 * One OK button, message "kT_POPUPCMNNetInterrupted", layer 6, id 2110 (closing it opens cFEStateNetConfig,
 * cFEStateNet_onNetInterruptedPopupEvent); then disconnects BuddyMan (BuddyMan_disconnect) and the lobby (LobbyMan_disconnect, LobbyMan_mLobbyMan) and shuts
 * the online session down (cConnMan_disconnect(lobbyman_getConnMan(), 0)).
 */
void cFEStateNet::showNetInterruptedAndLogOut()
{
    cScreenPopup* popup = (cScreenPopup*)createPopup();
    popup->info.meType = 1;
    popup->info.setPopupOptionNames2(0, GetHashValue32("kT_BTNOK"));
    int textHash = GetHashValue32("kT_POPUPCMNNetInterrupted");
    popup->info.mtMessage.ui = textHash;
    popup->info.mtMessage.eType = 3;
    popup->info.miMiscData = 2110;
    popup->info.miLayerOffset = 6;
    showPopup(popup);
    ((BuddyMan*)GetSession_001A8F98())->disconnect();
    LobbyMan_mLobbyMan->disconnect();
    ((cConnMan*)lobbyman_getConnMan())->disconnect(0);
}
#endif

//100%
INCLUDE_ASM("fe/festatenet", cFEStateNet_openKeyboardWithAsciiLabel);
#ifdef SKIP_ASM
extern "C" void cFEStateNet_createKeyboard(cFEStateNet* self, void* a1, int a2, int a3, int a4);

/**
 * Opens the keyboard popup with an ASCII static label and an initial text.
 *
 * cFEStateNet_createKeyboard creates and pushes it; cKeyboardPopup_setStatic2 sets the static label from @p staticLabel, cKeyboardPopup_setInputText the
 * edit text.
 *
 * @param textObj  the text widget the keyboard edits (stored in mpKeyboardText), or 0
 * @param staticLabel  static label (ASCII string)
 * @param inputText  initial text
 * @param password  non-zero to mask the input
 * @param popupId  id stored in the keyboard's miMiscData
 * @param maxChars  length limit
 */
void cFEStateNet::openKeyboardWithAsciiLabel(void* textObj, const char* staticLabel, char* inputText, int password,
                                             int popupId, int maxChars)
{
    createKeyboard(textObj, password, popupId, maxChars);
    mpKeyboard->setStatic2(staticLabel);
    mpKeyboard->setInputText(inputText);
}
#endif

//100%
INCLUDE_ASM("fe/festatenet", cFEStateNet_openKeyboardWithUnicodeLabel);
#ifdef SKIP_ASM
extern "C" void cKeyboardPopup_setStatic(void* popup, int a);

/**
 * Opens the keyboard popup with a unicode static label and an initial text.
 *
 * Like cFEStateNet_openKeyboardWithAsciiLabel, with cKeyboardPopup_setStatic for the label.
 *
 * @param textObj  the text widget the keyboard edits, or 0
 * @param staticText  static label (unicode string)
 * @param inputText  initial text
 * @param password  non-zero to mask the input
 * @param popupId  id stored in the keyboard's miMiscData
 * @param maxChars  length limit
 */
void cFEStateNet::openKeyboardWithUnicodeLabel(void* textObj, int staticText, char* inputText, int password,
                                               int popupId, int maxChars)
{
    createKeyboard(textObj, password, popupId, maxChars);
    cKeyboardPopup_setStatic(mpKeyboard, staticText);
    mpKeyboard->setInputText(inputText);
}
#endif

//100%
INCLUDE_ASM("fe/festatenet", cFEStateNet_openKeyboardWithLabelID);
#ifdef SKIP_ASM
/**
 * Opens the keyboard popup with a localised static label and an initial text.
 *
 * Like cFEStateNet_openKeyboardWithAsciiLabel, with cKeyboardPopup_setStatic1 (string id) for the label.
 *
 * @param textObj  the text widget the keyboard edits, or 0
 * @param staticText  static label (string id hash)
 * @param inputText  initial text
 * @param password  non-zero to mask the input
 * @param popupId  id stored in the keyboard's miMiscData
 * @param maxChars  length limit
 */
void cFEStateNet::openKeyboardWithLabelID(void* textObj, int staticText, char* inputText, int password, int popupId,
                                          int maxChars)
{
    createKeyboard(textObj, password, popupId, maxChars);
    mpKeyboard->setStatic1(staticText);
    mpKeyboard->setInputText(inputText);
}
#endif

//100%
INCLUDE_ASM("fe/festatenet", cFEStateNet_createKeyboard);
#ifdef SKIP_ASM
/**
 * Creates and pushes the keyboard popup (mpKeyboard) for this state.
 *
 * Allocates a cKeyboardPopup (cMemMan_alloc(1092, "cKeyboardPopup")) with controller bits 0xF, pushes it as a popup on
 * the state stack of mpScreen's engine, stores @p popupId in its miMiscData, limits it to @p maxChars
 * (cKeyboardPopup_setMaxCharacters) and remembers @p textObj in mpKeyboardText.
 *
 * @param textObj  the text widget the keyboard edits, or 0
 * @param password  non-zero to mask the input
 * @param popupId  id reported with the keyboard's events
 * @param maxChars  length limit
 */
void cFEStateNet::createKeyboard(void* textObj, int password, int popupId, int maxChars)
{
    void* keyboard = new ("cKeyboardPopup", 0x100, 0) cKeyboardPopup(mpEngine, this, password, 0xF);
    mpKeyboard = (cKeyboardPopup*)keyboard;
    mpScreen->mpState->mpEngine->mStateStack.pushPopup((cUIState*)keyboard);
    mpKeyboard->miMiscData = popupId;
    mpKeyboard->setMaxCharacters(maxChars);
    mpKeyboardText = (cUIText*)textObj;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("fe/festatenet", cFEStateNet_onMessengerPopupEvent);
#ifdef SKIP_ASM
extern "C" void* cFEStateOnlineCharacterSelect_cFEStateOnlineCharacterSelect(cFEStateOnlineCharacterSelect* self,
        cUIEngine* a1);

/**
 * Handles popup id 2099 (the messenger pushed by cFEStateNet_openMessenger): kONSCREENPOPUPOPTION0 opens the online rider select.
 *
 * On kONSCREENPOPUPOPTION0 it runs the default handler cFEStateNet_handleDefaultPopupEvent and pushes a new cFEStateOnlineCharacterSelect
 * (1764 bytes) through cFEStateNet_pushState; other events only get the default handler.
 *
 * @param popup  the popup state
 * @param event  popup event (kONSCREENPOPUPOPTION0 + chosen option, kONSCREENPOPUPPREV back, kONPOPUPCREATE
 *               shown, kONPOPUPDESTROY gone)
 */
void cFEStateNet::onMessengerPopupEvent(cUIState* popup, int event)
{
    if (event == cUIState::kONSCREENPOPUPOPTION0) {
        handleDefaultPopupEvent(popup, cUIState::kONSCREENPOPUPOPTION0);
        pushState(new ("cFEStateOnlineCharacterSelect", 0x100, 0) cFEStateOnlineCharacterSelect(mpEngine));
    } else {
        handleDefaultPopupEvent(popup, event);
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatenet", cFEStateNet_onNestedChallengePopupEvent);
#ifdef SKIP_ASM
/**
 * Handles popup id 2100 (challenge popups opened from another popup): tells the parent when it closes without a reply.
 *
 * kONPOPUPCREATE sets mPopupResult to 2 and kONSCREENPOPUPOPTION0 sets it to 0. On kONPOPUPDESTROY it refreshes the
 * presence (vtable entry 32) and, when mPopupResult is 0, reports kONSCREENPOPUPOPTION0 to mpParentState's onPopupEvent
 * (entry 17). Every event then goes to cFEStateNet_handleDefaultPopupEvent.
 *
 * @param popup  the popup state
 * @param kind  popup event (kONSCREENPOPUPOPTION0 + chosen option, kONSCREENPOPUPPREV back, kONPOPUPCREATE
 *               shown, kONPOPUPDESTROY gone)
 */
void cFEStateNet::onNestedChallengePopupEvent(cUIState* popup, unsigned int kind)
{
    switch (kind) {
    case cUIState::kONPOPUPCREATE:
        mPopupResult = 2;
        handleDefaultPopupEvent(popup, cUIState::kONPOPUPCREATE);
        break;
    case cUIState::kONSCREENPOPUPOPTION0:
        mPopupResult = 0;
        handleDefaultPopupEvent(popup, cUIState::kONSCREENPOPUPOPTION0);
        break;
    case cUIState::kONPOPUPDESTROY: {
        publishPresence();
        if (mPopupResult == 0) {
            cUIState* obj = mpParentState;
            obj->onPopupEvent(this, cUIState::kONSCREENPOPUPOPTION0);
        }
        handleDefaultPopupEvent(popup, cUIState::kONPOPUPDESTROY);
        break;
    }
    default:
        handleDefaultPopupEvent(popup, kind);
        break;
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatenet", cFEStateNet_handleDefaultPopupEvent);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).

/**
 * Default popup-event handling of an online state: pops the popup on a choice and forgets mpPopup when it is gone.
 *
 * Options 0-3 (kONSCREENPOPUPOPTION0..3) and kONSCREENPOPUPPREV mark the top state of the engine's stack for removal
 * (cUIStateStack_pop(mpEngine + 0x18, 1)); kONPOPUPDESTROY clears mpPopup when it is @p popup;
 * kONSCREENPOPUPOPTION4 and kONPOPUPCREATE are ignored.
 *
 * @param popup  the popup state
 * @param event  popup event (kONSCREENPOPUPOPTION0 + chosen option, kONSCREENPOPUPPREV back, kONPOPUPCREATE
 *               shown, kONPOPUPDESTROY gone)
 */
void cFEStateNet::handleDefaultPopupEvent(cUIState* popup, int event)
{
    switch (event) {
    case cUIState::kONSCREENPOPUPOPTION0: case cUIState::kONSCREENPOPUPOPTION1:
    case cUIState::kONSCREENPOPUPOPTION2: case cUIState::kONSCREENPOPUPOPTION3: case cUIState::kONSCREENPOPUPPREV:
        mpEngine->mStateStack.pop(1);
        break;
    case cUIState::kONPOPUPDESTROY:
        if (popup == mpPopup) {
            mpPopup = 0;
        }
        break;
    case cUIState::kONSCREENPOPUPOPTION4:
    case cUIState::kONPOPUPCREATE:
        break;
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("fe/festatenet", cFEStateNet_onAccountMemPopupEvent);
#ifdef SKIP_ASM
extern "C" void* cFEStateLogin_cFEStateLogin(cFEStateLogin* mem, cUIEngine* a1);

/**
 * Handles popup id 2098: when it is gone, refreshes the presence and opens the login screen.
 *
 * On kONPOPUPDESTROY calls vtable entry 32 and pushes a new cFEStateLogin (allocation tag "cFEStateLogin_MemoryCard")
 * through cFEStateNet_pushState; every event also gets cFEStateNet_handleDefaultPopupEvent.
 *
 * @param popup  the popup state
 * @param event  popup event (kONSCREENPOPUPOPTION0 + chosen option, kONSCREENPOPUPPREV back, kONPOPUPCREATE
 *               shown, kONPOPUPDESTROY gone)
 */
void cFEStateNet::onAccountMemPopupEvent(cUIState* popup, int event)
{
    if (event == cUIState::kONPOPUPDESTROY) {
        publishPresence();
        pushState(new ("cFEStateLogin MemoryCard", 0, 0) cFEStateLogin(mpEngine));
        handleDefaultPopupEvent(popup, cUIState::kONPOPUPDESTROY);
    } else {
        handleDefaultPopupEvent(popup, event);
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatenet", func_001A94D8__FPv);
#ifdef SKIP_ASM
/**
 * Does nothing: the handler cFEStateOnlineCharacterSelect_onPopupEvent and cFEStateBraggingRights_onCancelChallengePopupEvent use for popup 2101 events.
 *
 * Popup 2101 is cFEStateNet_showChallengeErrorPopup's error popup; with this empty body those states never pop it through cFEStateNet_handleDefaultPopupEvent.
 */
void func_001A94D8(void* self)
{
}
#endif

//100%
INCLUDE_ASM("fe/festatenet", cFEStateNet_onKeyboardPopupEvent);
#ifdef SKIP_ASM
/**
 * Handles events from this state's keyboard popup: forgets mpKeyboard once it is gone.
 *
 * On kONPOPUPDESTROY it refreshes the presence (vtable entry 32) and clears mpKeyboard; every event also goes to
 * cFEStateNet_handleDefaultPopupEvent (which ignores kONPOPUPCREATE).
 *
 * @param popup  the keyboard popup
 * @param event  popup event (kONSCREENPOPUPOPTION0 + chosen option, kONSCREENPOPUPPREV back, kONPOPUPCREATE
 *               shown, kONPOPUPDESTROY gone)
 */
void cFEStateNet::onKeyboardPopupEvent(cUIState* popup, int event)
{
    switch (event) {
    case cUIState::kONPOPUPCREATE:
        handleDefaultPopupEvent(popup, cUIState::kONPOPUPCREATE);
        break;
    case cUIState::kONPOPUPDESTROY:
        {
            publishPresence();
        }
        mpKeyboard = 0;
        handleDefaultPopupEvent(popup, cUIState::kONPOPUPDESTROY);
        break;
    default:
        handleDefaultPopupEvent(popup, event);
        break;
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatenet", cFEStateNet_onChallengeLostPopupEvent);
#ifdef SKIP_ASM
extern "C" cFEStateChatRoom* cFEStateChatRoom_cFEStateChatRoom(cFEStateChatRoom* mem, cUIEngine* a1);
extern int cFEStateChallengePopup_raceSetup;

/**
 * Handles popup id 2103 (cFEStateNet_showChallengeLostPopup's errors): on OK or back returns to the chat room or the online main menu.
 *
 * On kONSCREENPOPUPOPTION0 or kONSCREENPOPUPPREV, after cFEStateNet_handleDefaultPopupEvent, pushes a new cFEStateChatRoom when the player is
 * in a room (LobbyMan_getRoomName) and cFEStateChallengePopup_raceSetup is 0, else a new cFEStateOnlineMainMenu, through cFEStateNet_pushState.
 *
 * @param popup  the popup state
 * @param event  popup event (kONSCREENPOPUPOPTION0 + chosen option, kONSCREENPOPUPPREV back, kONPOPUPCREATE
 *               shown, kONPOPUPDESTROY gone)
 */
void cFEStateNet::onChallengeLostPopupEvent(cUIState* popup, int event)
{
    if (event == cUIState::kONSCREENPOPUPOPTION0 || event == cUIState::kONSCREENPOPUPPREV) {
        handleDefaultPopupEvent(popup, event);
        void* obj;
        if (LobbyMan_getRoomName(LobbyMan_mLobbyMan) != 0 && cFEStateChallengePopup_raceSetup == 0) {
            obj = new ("cFEStateChatRoom", 0, 0) cFEStateChatRoom(mpEngine);
        } else {
            obj = new ("cFEStateOnlineMainMenu", 0, 0) cFEStateOnlineMainMenu(mpEngine);
        }
        pushState((cUIState*)obj);
    } else {
        handleDefaultPopupEvent(popup, event);
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatenet", cFEStateNet_onWaitPlayerPopupEvent);
#ifdef SKIP_ASM
/**
 * Handles popup id 2102 (the "waiting for player" popup): ignores OK and back, passes other events on.
 *
 * kONSCREENPOPUPOPTION0 and kONSCREENPOPUPPREV are dropped so the player cannot dismiss it; others go to
 * cFEStateNet_handleDefaultPopupEvent.
 *
 * @param popup  the popup state
 * @param event  popup event (kONSCREENPOPUPOPTION0 + chosen option, kONSCREENPOPUPPREV back, kONPOPUPCREATE
 *               shown, kONPOPUPDESTROY gone)
 */
void cFEStateNet::onWaitPlayerPopupEvent(cUIState* popup, int event)
{
    switch (event) {
    case cUIState::kONSCREENPOPUPOPTION0:
        break;
    case cUIState::kONSCREENPOPUPPREV:
        break;
    default:
        handleDefaultPopupEvent(popup, event);
        break;
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("fe/festatenet", cFEStateNet_onDisconnectedPopupEvent);
#ifdef SKIP_ASM
/**
 * Handles popup id 2109 (disconnected, account errors): on OK or back closes every popup and opens the login screen.
 *
 * On kONSCREENPOPUPOPTION0 or kONSCREENPOPUPPREV: cFEStateNet_handleDefaultPopupEvent, closes the stack's popups (cUIStateStack_popToState),
 * sets mBlockInput (the onInputBegin override then swallows input), sets bit 0x80 of the current state's mAttrState,
 * pushes a new cFEStateLogin (cFEStateNet_pushState) and clears mDisconnectPopupOpen. Also used by
 * cFEStateRelogin_onPopupEvent.
 *
 * @param popup  the popup state
 * @param event  popup event (kONSCREENPOPUPOPTION0 + chosen option, kONSCREENPOPUPPREV back, kONPOPUPCREATE
 *               shown, kONPOPUPDESTROY gone)
 */
void cFEStateNet::onDisconnectedPopupEvent(cUIState* popup, int event)
{
    if (event == cUIState::kONSCREENPOPUPOPTION0 || event == cUIState::kONSCREENPOPUPPREV) {
        handleDefaultPopupEvent(popup, event);
        cUIStateStack_popToState(&mpEngine->mStateStack);
        mBlockInput = 1;
        cUIState* st = (cUIState*)mpEngine->mStateStack.getCurrentState();
        st->mAttrState |= 0x80;
        pushState(new ("cFEStateLogin", 0, 0) cFEStateLogin(mpEngine));
        mDisconnectPopupOpen = 0;
    } else {
        handleDefaultPopupEvent(popup, event);
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("fe/festatenet", cFEStateNet_onNetInterruptedPopupEvent);
#ifdef SKIP_ASM
extern "C" void* cFEStateNetConfig_cFEStateNetConfig(cFEStateNetConfig* mem, cUIEngine* a1);

/**
 * Handles popup id 2110 (network interrupted): on OK or back closes every popup and opens the network configuration
 * screen.
 *
 * Same steps as cFEStateNet_onDisconnectedPopupEvent, but pushes a new cFEStateNetConfig (2332 bytes).
 *
 * @param popup  the popup state
 * @param event  popup event (kONSCREENPOPUPOPTION0 + chosen option, kONSCREENPOPUPPREV back, kONPOPUPCREATE
 *               shown, kONPOPUPDESTROY gone)
 */
void cFEStateNet::onNetInterruptedPopupEvent(cUIState* popup, int event)
{
    if (event == cUIState::kONSCREENPOPUPOPTION0 || event == cUIState::kONSCREENPOPUPPREV) {
        handleDefaultPopupEvent(popup, event);
        cUIStateStack_popToState(&mpEngine->mStateStack);
        mBlockInput = 1;
        cUIState* st = (cUIState*)mpEngine->mStateStack.getCurrentState();
        st->mAttrState |= 0x80;
        pushState(new ("cFEStateNetConfig", 0, 0) cFEStateNetConfig(mpEngine));
        mDisconnectPopupOpen = 0;
    } else {
        handleDefaultPopupEvent(popup, event);
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatenet", cFEStateNet_onPopupEvent);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).

/**
 * Routes a popup event to the handler for that popup: the keyboard, or by the popup's id (miMiscData).
 *
 * mpKeyboard goes to cFEStateNet_onKeyboardPopupEvent; ids 2098 cFEStateNet_onAccountMemPopupEvent, 2099 cFEStateNet_onMessengerPopupEvent, 2100 cFEStateNet_onNestedChallengePopupEvent, 2102 cFEStateNet_onWaitPlayerPopupEvent,
 * 2103 cFEStateNet_onChallengeLostPopupEvent, 2109 cFEStateNet_onDisconnectedPopupEvent, 2110 cFEStateNet_onNetInterruptedPopupEvent; any other id to cFEStateNet_handleDefaultPopupEvent. Entry 17 of
 * _vt$11cFEStateNet; the subclasses' onPopupEvent overrides fall back to it.
 *
 * @param popup  the popup state that sent the event
 * @param event  popup event (kONSCREENPOPUPOPTION0 + chosen option, kONSCREENPOPUPPREV back, kONPOPUPCREATE
 *               shown, kONPOPUPDESTROY gone)
 */
void cFEStateNet::onPopupEvent(cUIState* popup, unsigned int event)
{
    if (popup == mpKeyboard) {
        this->onKeyboardPopupEvent(popup, event);
        return;
    }
    switch (popup->miMiscData) {
    case 2098:
        this->onAccountMemPopupEvent(popup, event);
        break;
    case 2099:
        this->onMessengerPopupEvent(popup, event);
        break;
    case 2100:
        this->onNestedChallengePopupEvent(popup, event);
        break;
    case 2103:
        this->onChallengeLostPopupEvent(popup, event);
        break;
    case 2102:
        this->onWaitPlayerPopupEvent(popup, event);
        break;
    case 2109:
        this->onDisconnectedPopupEvent(popup, event);
        break;
    case 2110:
        this->onNetInterruptedPopupEvent(popup, event);
        break;
    default:
        handleDefaultPopupEvent(popup, event);
        break;
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatenet", cFEStateNet_setTargetUser);
#ifdef SKIP_ASM
/**
 * Sets the target user name mszTargetUser (cBXString_operatorE1 on the member).
 *
 * @param str  the user name
 */
void cFEStateNet::setTargetUser(const char* str)
{
    cBXString_operatorE1(&mszTargetUser, str);
}
#endif

//100%
INCLUDE_ASM("fe/festatenet", cFEStateNet_getTargetUser__FPv);
#ifdef SKIP_ASM
/**
 * Returns the target user name: the text pointer of the mszTargetUser cBXString.
 *
 * @return the name
 */
char* cFEStateNet::getTargetUser()
{
    return mszTargetUser.Str;
}
#endif

//100%
INCLUDE_ASM("fe/festatenet", cFEStateNet_setMaskedText);
#ifdef SKIP_ASM
/**
 * Fills mszMaskedText with one '*' per character of @p str (at most 63), or " " for an empty string.
 *
 * Likely bug: for strings longer than 63 characters the terminator is written at index strlen(str), past the 0x40-byte
 * buffer.
 *
 * @param str  the password to mask
 */
void cFEStateNet::setMaskedText(const char* str)
{
    cFEStateNet* feStateNet = this;
    int len = strlen(str);
    int i;
    for (i = 0; i < len && i < 0x3F; i++) {
        feStateNet->mszMaskedText[i] = '*';
    }
    if (len == 0) {
        feStateNet->mszMaskedText[0] = ' ';
        len = 1;
    }
    feStateNet->mszMaskedText[len] = 0;
}
#endif

//100%
INCLUDE_ASM("fe/festatenet", cFEStateNet_showDisconnectPopup);
#ifdef SKIP_ASM
/**
 * Shows the "disconnected" or "network interrupted" popup once, closing all other popups.
 *
 * Only while mDisconnectPopupOpen is clear; sets it, closes the stack's popups (cUIStateStack_popToState) and shows a
 * one-OK popup (mbDeferEventsFlag 1, mbReceivePrev 0, layer 6): "kT_POPUPCMNNetInterrupted" with id 2110 when the word
 * at lobbyman_getConnMan() is 0, else "kT_POPUPCMNDisconnected" with id 2109.
 */
void cFEStateNet::showDisconnectPopup()
{
    if (mDisconnectPopupOpen == 0) {
        int one = 1;
        mDisconnectPopupOpen = one;
        cUIStateStack_popToState(&mpEngine->mStateStack);
        cScreenPopup* popup = (cScreenPopup*)createPopup();
        cPopupInfo* sub = &popup->info;
        popup->info.meType = one;
        sub->setPopupOptionNames2(0, GetHashValue32("kT_BTNOK"));
        popup->info.mbDeferEventsFlag = one;
        popup->info.mbReceivePrev = 0;
        popup->info.miLayerOffset = 6;
        if (*lobbyman_getConnMan() == 0) {
            popup->info.miMiscData = 2110;
            popup->info.mtMessage.ui = GetHashValue32("kT_POPUPCMNNetInterrupted");
            popup->info.mtMessage.eType = 3;
        } else {
            popup->info.miMiscData = 2109;
            popup->info.mtMessage.ui = GetHashValue32("kT_POPUPCMNDisconnected");
            popup->info.mtMessage.eType = 3;
        }
        showPopup(popup);
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatenet", cFEStateNet_fillYesNoListBox);
#ifdef SKIP_ASM
extern "C" int cUIListBox_addEntryByStringID(void* box, int id, int a2);
extern "C" void cUIListBox_setCurrentEntryByIndex(void* self, int a1);

/**
 * Fills a list box with Yes (1) and No (0) and selects the entry for @p value.
 *
 * Clears bit 0 (mOrientation) and sets bit 0x80 (mWrap) of the box's mAttr, adds "kT_CMNYes"/"kT_CMNNo", selects index
 * 0 for a non-zero value, 1 otherwise, and shows the box.
 *
 * @param box  the cUIListBox
 * @param value  the current setting
 */
void cFEStateNet::fillYesNoListBox(cUIListBox* box, int value)
{
    box->mAttr.mOrientation = cUIThing::kORIENTATION_HORIZONTAL;
    box->mAttr.mWrap = true;
    cUIListBox_addEntryByStringID(box, GetHashValue32("kT_CMNYes"), 1);
    box->addEntryByStringID(GetHashValue32("kT_CMNNo"), 0);
    box->setCurrentEntryByIndex(value == 0);
    box->setVisible(1);
}
#endif

//100%
INCLUDE_ASM("fe/festatenet", cFEStateNet_fillOnOffListBox);
#ifdef SKIP_ASM
/**
 * Fills a list box with On (1) and Off (0) and selects the entry for @p value.
 *
 * Same as cFEStateNet_fillYesNoListBox with "kT_CMNOn"/"kT_CMNOff".
 *
 * @param box  the cUIListBox
 * @param value  the current setting
 */
void cFEStateNet::fillOnOffListBox(cUIListBox* box, int value)
{
    box->mAttr.mOrientation = cUIThing::kORIENTATION_HORIZONTAL;
    box->mAttr.mWrap = true;
    cUIListBox_addEntryByStringID(box, GetHashValue32("kT_CMNOn"), 1);
    box->addEntryByStringID(GetHashValue32("kT_CMNOff"), 0);
    box->setCurrentEntryByIndex(value == 0);
    box->setVisible(1);
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("fe/festatenet", cFEStateNet_openMessenger);
#ifdef SKIP_ASM
/**
 * Opens the messenger (cFEStateNetMessenger) as a popup over this state, with popup id 2099.
 *
 * cMemMan_alloc(1788, "cFEStateNetMessenger") + cFEStateNetMessenger_cFEStateNetMessenger(mem, mpEngine, self), pushed
 * on mpScreen's engine stack; its events come back through cFEStateNet_onMessengerPopupEvent.
 */
void cFEStateNet::openMessenger()
{
    cFEStateNetMessenger* messenger = new ("cFEStateNetMessenger", 0x100, 0) cFEStateNetMessenger(mpEngine, this);
    messenger->miMiscData = 2099;
    mpScreen->mpState->mpEngine->mStateStack.pushPopup(messenger);
}
#endif

//100%
INCLUDE_ASM("fe/festatenet", cFEStateNet_showPopup);
#ifdef SKIP_ASM
/**
 * Shows a popup: pushes it when it is not on the stack yet, or redraws it when it is already shown.
 *
 * When the popup's mbShowing (+0x2B8) is 0 it is pushed unless it is already the top state; otherwise its mAttrState
 * mode bits (0x3F00) are set to 5 and mpPopup is redrawn (cScreenPopup_redrawPopup).
 *
 * @param popup  the cScreenPopup, normally mpPopup
 */
void cFEStateNet::showPopup(cScreenPopup* popup)
{
    void* top = mpScreen->mpState->mpEngine->mStateStack.getTopState();
    if (popup->mbShowing == 0) {
        if (((void*)popup) != top) {
            mpScreen->mpState->mpEngine->mStateStack.pushPopup(popup);
        }
    } else {
        popup->mAttrState = (popup->mAttrState & ~0x3F00) | 0x500;
        mpPopup->redrawPopup();
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatenet", cFEStateNet_createPopup);
#ifdef SKIP_ASM
extern "C" void cPopupInfo_clear(cPopupInfo* self);

/**
 * Returns this state's popup (mpPopup) ready to be filled: creates it the first time, else clears its info.
 *
 * A new one is cMemMan_alloc(864, "createPopup") + cScreenPopup_cScreenPopup(mem, mpEngine, self); an existing one gets
 * cPopupInfo_clear. Either way info.mbCenterText (+0x178) is set to 0.
 *
 * @return mpPopup
 */
void* cFEStateNet::createPopup()
{
    cScreenPopup* popup;
    cScreenPopup* cur = mpPopup;
    if (cur == 0) {
        popup = new ("createPopup", 0x100, 0) cScreenPopup(mpEngine, this);
        mpPopup = popup;
        popup->info.mbCenterText = 0;
    } else {
        cur->info.clear();
        mpPopup->info.mbCenterText = 0;
    }
    return mpPopup;
}
#endif

//100%
INCLUDE_ASM("fe/festatenet", cFEStateNet_buildErrorPopup);
#ifdef SKIP_ASM
struct cBXString;
// PORT: operator_new__FUi really takes (size, tag, flags, d)
// PORT: sprintf2 is a printf-style formatter; the unit declares it with four args
extern "C" void sprintf2_1A9CC0(void* dst, const char* fmt, void* a, const char* b, const char* c) __asm__("sprintf2");


// Popup message line: type 3 = string id.
static inline void SetMsg_1A9CC0(char* vvmsg, char* id)
{
    cPopupInfo* vmsg = (cPopupInfo*)vvmsg;
    cPopupInfo* msg = (cPopupInfo*)vmsg;
    msg->mtMessage.ui = GetHashValue32(id);
    msg->mtMessage.eType = 3;
}

static inline void SetText_1A9CC0(char* vvpopup, char* id)
{
    cScreenPopup* vpopup = (cScreenPopup*)vvpopup;
    cScreenPopup* popup = (cScreenPopup*)vpopup;
    popup->info.mtMessage.ui = GetHashValue32(id);
    popup->info.mtMessage.eType = 3;
}

static inline void* GetSession_1A9CC0()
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
 * Fills mpPopup with the message for an online error event (its four-character code @p data->mError).
 *
 * One OK button, id 258, and a message chosen from about 100 codes ('imst' invalid account, 'pass', 'dupl', 'kick',
 * 'full', 'cdev' cheat device, ...; unknown codes "kT_POPUPCMNUnknownServerError"). 'lock' builds "kT_POPUPCMNLocked"
 * with the event's two strings (online_AcctLockedEvent mIntro, mDate) into a new mpPopupTextBuf buffer (tag
 * "EC_LOCKED"); 'down' shows the server's text (newlines turned into spaces, double ones into "\r\r") titled
 * "kT_POPUP200Maintenance2". 'maut' only changes the id to 2109. Unknown codes and 'dnsf' also reset cCommSystem
 * (cCommSystem_netConnDisconnect) and get id 2110, 'cdev' id 2109; for these three cases it then disconnects BuddyMan
 * (BuddyMan_disconnect) and the lobby (LobbyMan_disconnect, LobbyMan_mLobbyMan) and shuts the online session down
 * (cConnMan_disconnect(lobbyman_getConnMan(), 0)). Quirk: 'ipas' (invalid password) and 'inam' both show
 * "kT_POPUP210AccountNameLength".
 *
 * @param popup  receives mpPopup
 * @param owner  unused
 * @param data  the error event (type 258)
 */
void cFEStateNet::buildErrorPopup(void** popup, void* owner, online_ErrorEvent* data)
{
    int resetNetwork = 0;
    int flag = 0;
    cScreenPopup* newPopup = (cScreenPopup*)createPopup();
    *popup = ((char*)newPopup);
    cPopupInfo* sub = &newPopup->info;
    newPopup->info.meType = 1;
    sub->setPopupOptionNames2(0, GetHashValue32("kT_BTNOK"));
    newPopup->info.miMiscData = 258;
    switch (data->mError) {
    case kLobbyErr_imst: // 'imst'
        SetMsg_1A9CC0(((char*)sub), "kT_POPUPTITLEInvalidAccount");
        break;
    case kLobbyErr_iper: // 'iper'
        SetText_1A9CC0(((char*)newPopup), "kT_POPUPCMNUserInvalid");
        break;
    case kLobbyErr_pass: // 'pass'
        SetMsg_1A9CC0(((char*)sub), "kT_POPUPCMNPasswordInvalid");
        break;
    case kLobbyErr_dber: // 'dber'
        SetMsg_1A9CC0(((char*)sub), "kT_POPUPCMNDatabaseError");
        break;
    case kLobbyErr_miss: // 'miss'
        SetMsg_1A9CC0(((char*)sub), "kT_POPUPCMNMissingParameter");
        break;
    case kLobbyErr_invp: // 'invp'
        SetText_1A9CC0(((char*)newPopup), "kT_POPUPCMNInvalidParameters");
        break;
    case kLobbyErr_dupl: // 'dupl'
        SetMsg_1A9CC0(((char*)sub), "kT_POPUPCMNDuplicate");
        break;
    case kLobbyErr_maxp: // 'maxp'
        SetMsg_1A9CC0(((char*)sub), "kT_POPUPCMNMaxPersona");
        break;
    case kLobbyErr_defp: // 'defp'
        SetText_1A9CC0(((char*)newPopup), "kT_POPUPCMNDefaultPersona");
        break;
    case kLobbyErr_maut: // 'maut'
        SetText_1A9CC0(((char*)newPopup), "kT_POPUPCMNMasterAuth");
        newPopup->info.miMiscData = 2109;
        break;
    case kLobbyErr_paut: // 'paut'
        SetMsg_1A9CC0(((char*)sub), "kT_POPUPCMNPersonaAuth");
        break;
    case kLobbyErr_urom: // 'urom'
        SetMsg_1A9CC0(((char*)sub), "kT_POPUPCMNUnknownRoom");
        break;
    case kLobbyErr_ulst: // 'ulst'
        SetText_1A9CC0(((char*)newPopup), "kT_POPUPCMNUnknownRankingList");
        break;
    case kLobbyErr_uusr: // 'uusr'
        SetText_1A9CC0(((char*)newPopup), "kT_POPUPCMNUnknownUser");
        break;
    case kLobbyErr_ugam: // 'ugam'
        SetMsg_1A9CC0(((char*)sub), "kT_POPUPCMNUnknownGame");
        break;
    case kLobbyErr_umac: // 'umac'
        SetMsg_1A9CC0(((char*)sub), "kT_POPUPCMNUnknownMachine");
        break;
    case kLobbyErr_rang: // 'rang'
        SetText_1A9CC0(((char*)newPopup), "kT_POPUPCMNInvalidRange");
        break;
    case kLobbyErr_strt: // 'strt'
        SetMsg_1A9CC0(((char*)sub), "kT_POPUPCMNInvalidStartPoint");
        break;
    case kLobbyErr_dete: // 'dete'
        SetMsg_1A9CC0(((char*)sub), "kT_POPUPCMNUserDetention");
        break;
    case kLobbyErr_kick: // 'kick'
        SetText_1A9CC0(((char*)newPopup), "kT_POPUPCMNKicked");
        break;
    case kLobbyErr_host: // 'host'
        SetMsg_1A9CC0(((char*)sub), "kT_POPUPCMNHostNotExist");
        break;
    case kLobbyErr_ingm: // 'ingm'
        SetMsg_1A9CC0(((char*)sub), "kT_POPUPCMNUserInGame");
        break;
    case kLobbyErr_self: // 'this'
        SetMsg_1A9CC0(((char*)sub), "kT_POPUPCMNSelf");
        break;
    case kLobbyErr_npri: // 'npri'
        SetText_1A9CC0(((char*)newPopup), "kT_POPUPCMNRejectPrivate");
        break;
    case kLobbyErr_nrom: // 'nrom'
        SetMsg_1A9CC0(((char*)sub), "kT_POPUPCMNNoRoom");
        break;
    case kLobbyErr_ngam: // 'ngam'
        SetMsg_1A9CC0(((char*)sub), "kT_POPUPCMNNoGame");
        break;
    case kLobbyErr_room: // 'room'
        SetMsg_1A9CC0(((char*)sub), "kT_POPUPCMNInRoom");
        break;
    case kLobbyErr_auth: // 'auth'
        SetMsg_1A9CC0(((char*)sub), "kT_POPUPCMNPrivileges");
        break;
    case kLobbyErr_new0: // 'new0'
        SetText_1A9CC0(((char*)newPopup), "kT_POPUPCMNNewsStartIndex");
        break;
    case kLobbyErr_pset: // 'pset'
        SetMsg_1A9CC0(((char*)sub), "kT_POPUPCMNPersonaSet");
        break;
    case kLobbyErr_nown: // 'nown'
        SetMsg_1A9CC0(((char*)sub), "kT_POPUPCMNNotOwner");
        break;
    case kLobbyErr_logn: // 'logn'
        SetText_1A9CC0(((char*)newPopup), "kT_POPUPCMNAlreadyLoggedIn");
        break;
    case kLobbyErr_filt: // 'filt'
        SetMsg_1A9CC0(((char*)sub), "kT_POPUPCMNProfanity");
        break;
    case kLobbyErr_lock: // 'lock'
        {
            const char* fmt = "%s\\\\%S\\\\%S";
            const char* intro = ((online_AcctLockedEvent*)data)->mIntro.Str;
            cFELocale* obj = SSXApp->FELocale;
            const char* date = ((online_AcctLockedEvent*)data)->mDate.Str;
            void* text = obj->getStringByHash(GetHashValue32("kT_POPUPCMNLocked"));
            int len = USTR_length((const unsigned short*)text) + (int)strlen(intro) + (int)strlen(date) + 7;
            if (mpPopupTextBuf != 0) {
                cMemMan_free(mpPopupTextBuf);
                mpPopupTextBuf = 0;
            }
            void* buf = operator_new(len * 2, "EC_LOCKED", 0, 0);
            mpPopupTextBuf = buf;
            sprintf2_1A9CC0(buf, fmt, text, intro, date);
            sub->mtMessage.pustr = (const unsigned short*)mpPopupTextBuf;
            sub->mtMessage.eType = 1;
        }
        break;
    case kLobbyErr_rsrv: // 'rsrv'
        SetMsg_1A9CC0(((char*)sub), "kT_POPUPCMNReserved");
        break;
    case kLobbyErr_tosa: // 'tosa'
        SetText_1A9CC0(((char*)newPopup), "kT_POPUPCMNTOSA");
        break;
    case kLobbyErr_same: // 'same'
        SetText_1A9CC0(((char*)newPopup), "kT_POPUPCMNSameHost");
        break;
    case kLobbyErr_igno: // 'igno'
        SetMsg_1A9CC0(((char*)sub), "kT_POPUPCMNIgnore");
        break;
    case kLobbyErr_chal: // 'chal'
        SetMsg_1A9CC0(((char*)sub), "kT_POPUPCMNAlreadyChallenge");
        break;
    case kLobbyErr_gpar: // 'gpar'
        SetText_1A9CC0(((char*)newPopup), "kT_POPUPCMNNoGameParams");
        break;
    case kLobbyErr_full: // 'full'
        SetText_1A9CC0(((char*)newPopup), "kT_POPUPCMNNoSpace");
        break;
    case kLobbyErr_disa: // 'disa'
        SetMsg_1A9CC0(((char*)sub), "kT_POPUPCMNDisabled");
        break;
    case kLobbyErr_wolf: // 'wolf'
        SetMsg_1A9CC0(((char*)sub), "kT_POPUPCMNWolf");
        break;
    case kLobbyErr_kikh: // 'kikh'
        SetMsg_1A9CC0(((char*)sub), "kT_POPUPCMNKickHost");
        break;
    case kLobbyErr_rank: // 'rank'
        SetMsg_1A9CC0(((char*)sub), "kT_POPUPCMNNotRanked");
        break;
    case kLobbyErr_bogu: // 'bogu'
        SetMsg_1A9CC0(((char*)sub), "kT_POPUPCMNBogus");
        break;
    case kLobbyErr_quit: // 'quit'
        SetMsg_1A9CC0(((char*)sub), "kT_POPUPCMNGameQuit");
        break;
    case kLobbyErr_soon: // 'soon'
        SetMsg_1A9CC0(((char*)sub), "kT_POPUPCMNGameFinishedEarly");
        break;
    case kLobbyErr_time: // 'time'
        SetText_1A9CC0(((char*)newPopup), "kT_POPUPCMNTimeout");
        break;
    case kLobbyErr_over: // 'over'
        SetText_1A9CC0(((char*)newPopup), "kT_POPUPCMNOverflow");
        break;
    case kLobbyErr_badc: // 'badc'
        SetMsg_1A9CC0(((char*)sub), "kT_POPUPCMNBadCommandLine");
        break;
    case kLobbyErr_onln: // 'onln'
        SetMsg_1A9CC0(((char*)sub), "kT_POPUPCMNUserOnline");
        break;
    case kLobbyErr_aunr: // 'aunr'
        SetText_1A9CC0(((char*)newPopup), "kT_POPUPCMNUserUnranked");
        break;
    case kLobbyErr_nkik: // 'nkik'
        SetText_1A9CC0(((char*)newPopup), "kT_POPUPCMNUserNotKicked");
        break;
    case kLobbyErr_blak: // 'blak'
        SetText_1A9CC0(((char*)newPopup), "kT_POPUPCMNBlackListed");
        break;
    case kLobbyErr_mail: // 'mail'
        SetMsg_1A9CC0(((char*)sub), "kT_POPUPCMNInvalidEmail");
        break;
    case kLobbyErr_pmal: // 'pmal'
        SetText_1A9CC0(((char*)newPopup), "kT_POPUP211InvalidParentalEmail");
        break;
    case kLobbyErr_born: // 'born'
        SetText_1A9CC0(((char*)newPopup), "kT_POPUPCMNInvalidBirthdate");
        break;
    case kLobbyErr_gend: // 'gend'
        SetMsg_1A9CC0(((char*)sub), "kT_POPUPCMNInvalidGender");
        break;
    case kLobbyErr_spam: // 'spam'
        SetText_1A9CC0(((char*)newPopup), "kT_POPUPCMNInvalidSpam");
        break;
    case kLobbyErr_raut: // 'raut'
        SetText_1A9CC0(((char*)newPopup), "kT_POPUPCMNRoomAuth");
        break;
    case kLobbyErr_neml: // 'neml'
        SetMsg_1A9CC0(((char*)sub), "kT_POPUPCMNNoEmail");
        break;
    case kLobbyErr_many: // 'many'
        SetMsg_1A9CC0(((char*)sub), "kT_POPUPCMNTooMany");
        break;
    case kLobbyErr_econ: // 'econ'
        SetText_1A9CC0(((char*)newPopup), "kT_POPUPCMNClientNotConnected");
        break;
    case kLobbyErr_igam: // 'igam'
        SetText_1A9CC0(((char*)newPopup), "kT_POPUPCMNInvalidGame");
        break;
    case kLobbyErr_iadr: // 'iadr'
        SetMsg_1A9CC0(((char*)sub), "kT_POPUPCMNInvalidIPAddress");
        break;
    case kLobbyErr_npla: // 'npla'
        SetMsg_1A9CC0(((char*)sub), "kT_POPUPCMNNotPlayer");
        break;
    case kLobbyErr_chet: // 'chet'
        SetText_1A9CC0(((char*)newPopup), "kT_POPUPCMNCheating");
        break;
    case kLobbyErr_tooy: // 'tooy'
        SetMsg_1A9CC0(((char*)sub), "kT_POPUPCMNTooYoung");
        break;
    case kLobbyErr_nsrv: // 'nsrv'
        SetMsg_1A9CC0(((char*)sub), "kT_POPUPCMNNoServer");
        break;
    case kLobbyErr_ipas: // 'ipas'
        SetMsg_1A9CC0(((char*)sub), "kT_POPUP210AccountNameLength");
        break;
    case kLobbyErr_inam: // 'inam'
        SetText_1A9CC0(((char*)newPopup), "kT_POPUP210AccountNameLength");
        break;
    case kLobbyErr_elen: // 'elen'
        SetMsg_1A9CC0(((char*)sub), "kT_POPUP210EmailLength");
        break;
    case kLobbyErr_itrn: // 'itrn'
        SetMsg_1A9CC0(((char*)sub), "kT_POPUPCMNInvalidTournamentLength");
        break;
    case kLobbyErr_join: // 'join'
        SetMsg_1A9CC0(((char*)sub), "kT_POPUPCMNNotJoined");
        break;
    case kLobbyErr_ajoi: // 'ajoi'
        SetMsg_1A9CC0(((char*)sub), "kT_POPUPCMNAlreadyJoined");
        break;
    case kLobbyErr_nspc: // 'nspc'
        SetText_1A9CC0(((char*)newPopup), "kT_POPUPCMNNoSpace");
        break;
    case kLobbyErr_nfnd: // 'nfnd'
        SetMsg_1A9CC0(((char*)sub), "kT_POPUPCMNNotFound");
        break;
    case kLobbyErr_xist: // 'xist'
        SetMsg_1A9CC0(((char*)sub), "kT_POPUPCMNAlreadyExists");
        break;
    case kLobbyErr_team: // 'team'
        SetMsg_1A9CC0(((char*)sub), "kT_POPUPCMNInvalidTeam");
        break;
    case kLobbyErr_maxt: // 'maxt'
        SetText_1A9CC0(((char*)newPopup), "kT_POPUPCMNMaxTourn");
        break;
    case kLobbyErr_tsta: // 'tsta'
        SetMsg_1A9CC0(((char*)sub), "kT_POPUPCMNTournStarted");
        break;
    case kLobbyErr_inps: // 'inps'
        SetMsg_1A9CC0(((char*)sub), "kT_POPUPCMNInvalidNewPass");
        break;
    case kLobbyErr_cdev: // 'cdev'
        flag = 1;
        SetMsg_1A9CC0(((char*)sub), "kT_POPUPCMNCheatDevice");
        break;
    case kLobbyErr_down: // 'down'
        {
            cBXString str(static_cast<online_ServerDownEvent*>(data)->mText);
            int pos;
            while ((pos = str.find('\n', 0)) != -1) {
                int next = pos + 1;
                if (str.Str[next] == '\n') {
                    str.setAt(pos, '\r');
                    str.setAt(next, '\r');
                } else {
                    str.setAt(pos, ' ');
                }
            }
            sub->mtMessage.pustr = (const unsigned short*)str.Str;
            sub->mtMessage.eType = 2;
            sub->mtTitle.ui = GetHashValue32("kT_POPUP200Maintenance2");
            sub->mtTitle.eType = 3;
        }
        break;
    case kLobbyErr_dnsf: // 'dnsf'
        resetNetwork = 1;
        SetText_1A9CC0(((char*)newPopup), "kT_POPUPCMNNetInterrupted");
        break;
    default:
        resetNetwork = 1;
        SetMsg_1A9CC0(((char*)sub), "kT_POPUPCMNUnknownServerError");
        break;
    }
    if (!resetNetwork) {
        if (!flag) {
            return;
        }
        sub->miMiscData = 2109;
    } else {
        cCommSystem_mCommSystem->netConnDisconnect();
        sub->miMiscData = 2110;
    }
    ((BuddyMan*)GetSession_1A9CC0())->disconnect();
    LobbyMan_mLobbyMan->disconnect();
    ((cConnMan*)lobbyman_getConnMan())->disconnect(0);
}
#endif

//100%
INCLUDE_ASM("fe/festatenet", cFEStateNet_blinkPendingHints);
#ifdef SKIP_ASM
/**
 * Blinks the challenge and message hint widgets while something is pending (cFEStateNet's vtable entry 28).
 *
 * "IconChallengeHint" is visible while (frame - mChallengeHintFrame) % 60 > 30, "IconMessageHint" and
 * "TextMessageCount" likewise with mMessageHintFrame; a zero frame hides them. The frame counter is cAppMan_TheAppMan +
 * 0x18.
 */
void cFEStateNet::blinkPendingHints()
{
    unsigned int now = (unsigned int)cAppMan_TheAppMan->TimerTick;
    cUIThing* hintIcon = (cUIThing*)mpScreen->getObjectByHashName(GetHashValue32("IconChallengeHint"));
    if (hintIcon != 0) {
        if (mChallengeHintFrame != 0) {
            hintIcon->setVisible((now - mChallengeHintFrame) % 60 > 30);
        } else {
            hintIcon->setVisible(0);
        }
    }
    cUIThing* countText = (cUIThing*)mpScreen->getObjectByHashName(GetHashValue32("TextMessageCount"));
    hintIcon = (cUIThing*)mpScreen->getObjectByHashName(GetHashValue32("IconMessageHint"));
    if (hintIcon != 0) {
        if (mMessageHintFrame != 0) {
            hintIcon->setVisible((now - mMessageHintFrame) % 60 > 30);
            if (countText != 0) {
                countText->setVisible((now - mMessageHintFrame) % 60 > 30);
            }
        } else {
            hintIcon->setVisible(0);
            if (countText != 0) {
                countText->setVisible(0);
            }
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatenet", cFEStateNet_pollPendingMessages);
#ifdef SKIP_ASM
struct cUIText;


static inline int Count1AAB68(BuddyMan* s) { return s->mChallengers._M_finish - s->mChallengers._M_start; }

static inline void* GetSession_001AAB68()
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
 * Polls BuddyMan for messages and challenges at most once a second (cFEStateNet's vtable entry 27).
 *
 * Only with a screen and when vtable entry 29 is non-zero. When 1..59 frames have passed since mLastPollFrame it
 * returns; otherwise it stores the frame, starts or stops mMessageHintFrame from the message count (BuddyMan_getNumMessages) and
 * mChallengeHintFrame from the challenger list, and shows the count in "TextMessageCount" (" " and hidden when there
 * are none).
 */
void cFEStateNet::pollPendingMessages()
{
    char buf[16];
    if (mpScreen == 0) {
        return;
    }
    if (isOnlineState() == 0) {
        return;
    }
    unsigned int now = (unsigned int)cAppMan_TheAppMan->TimerTick;
    unsigned int elapsed = now - mLastPollFrame;
    if (elapsed > 0 && elapsed < 60) {
        return;
    }
    mLastPollFrame = now;
    int n = ((BuddyMan*)GetSession_001AAB68())->getNumMessages();
    if (mMessageHintFrame != 0) {
        if (n <= 0) {
            mMessageHintFrame = 0;
        }
    } else {
        if (n > 0) {
            mMessageHintFrame = now;
        }
    }
    int has = Count1AAB68((BuddyMan*)GetSession_001AAB68()) != 0;
    if (mChallengeHintFrame != 0) {
        if (!has) {
            mChallengeHintFrame = 0;
        }
    } else {
        if (has) {
            mChallengeHintFrame = now;
        }
    }
    cUIText* text = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32("TextMessageCount"));
    if (text == 0) {
        return;
    }
    if (n > 0) {
        text->setVisible(1);
        sprintf(buf, "%d", n);
        text->setAsciiString(buf);
    } else {
        text->setVisible(0);
        text->setAsciiString(" ");
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatenet", showQualityMeter);
#ifdef SKIP_ASM
struct cUIText;

/**
 * Shows a connection-quality meter: 1 to 5 coloured bars "quality<slot+1><a..e>" chosen from a ping time.
 *
 * Up to 200 ms (and outside the ranges below): 5 green bars; 200-300: 4 green; 300-400: 3 yellow; 400-500: 2 yellow;
 * over 500: 1 red. The ranges are exclusive, so exactly 300, 400 or 500 shows 5 green bars. Likely bug: a missing
 * widget leaves its slot of the local pointer array uninitialised, which is then used.
 *
 * @param screen  the cUIScreen holding the bars
 * @param slot  meter number (0-based)
 * @param ping  ping time in ms
 */
extern "C" void showQualityMeter(void* screen, int slot, int ping)
{
    if (screen == 0) {
        return;
    }
    tARGB col(1.0f, 0.22f, 0.54f, 0.1f);
    int bars = 5;
    char name[32];
    cUIText* objs[5];
    unsigned char i;
    for (i = 0; i < 5; i++) {
        sprintf(name, "quality%d%c", slot + 1, i + 'a');
        cUIText* barObj = (cUIText*)((cUIScreen*)screen)->getObjectByHashName(GetHashValue32(name));
        if (barObj != 0) {
            objs[i] = barObj;
        }
    }
    if (ping > 200 && ping < 300) {
        col = tARGB(1.0f, 0.22f, 0.54f, 0.1f);
        bars = 4;
    } else if (ping > 300 && ping < 400) {
        col = tARGB(1.0f, 0.95f, 0.82f, 0.2f);
        bars = 3;
    } else if (ping > 400 && ping < 500) {
        col = tARGB(1.0f, 0.95f, 0.82f, 0.2f);
        bars = 2;
    } else if (ping > 500) {
        col = tARGB(1.0f, 0.8f, 0.16f, 0.02f);
        bars = 1;
    }
    int j;
    for (j = 0; j < 5; j++) {
        cUIText* barObj = objs[j];
        if (j < bars) {
            barObj->setVisible(1);
            barObj->setColour(col);
        } else {
            barObj->setVisible(0);
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatenet", cFEStateNet_getNetErrorText);
#ifdef SKIP_ASM
/**
 * Returns the localised text for a network-connection error code (a '-xxx' code at @p msg +0x8).
 *
 * '-dif' DifferentPS2, '-dev' Locate, '-cfg' NetConfig, '-ini' HardwareInit, '-ton' Dialtone, '-bsy' Busy, '-con'
 * Connect, '-ath' PPP, and '-???', '-dns', 'time' ISPFail (kT_POPUP200*), looked up through SSXApp->FELocale's vtable
 * entry 4.
 *
 * @param msg  the error event
 * @return the unicode text, or 0 for an unknown code
 */
unsigned short* cFEStateNet::getNetErrorText(online_NetErrorEvent* msg)
{
    int textId;
    switch ((unsigned int)msg->mError) {
    case kNetErr_dif:
        textId = GetHashValue32("kT_POPUP200DifferentPS2");
        break;
    case kNetErr_dev:
        textId = GetHashValue32("kT_POPUP200Locate");
        break;
    case kNetErr_cfg:
        textId = GetHashValue32("kT_POPUP200NetConfig");
        break;
    case kNetErr_ini:
        textId = GetHashValue32("kT_POPUP200HardwareInit");
        break;
    case kNetErr_ton:
        textId = GetHashValue32("kT_POPUP200Dialtone");
        break;
    case kNetErr_bsy:
        textId = GetHashValue32("kT_POPUP200Busy");
        break;
    case kNetErr_con:
        textId = GetHashValue32("kT_POPUP200Connect");
        break;
    case kNetErr_unknown:
        textId = GetHashValue32("kT_POPUP200ISPFail");
        break;
    case kNetErr_ath:
        textId = GetHashValue32("kT_POPUP200PPP");
        break;
    case kNetErr_dns:
        textId = GetHashValue32("kT_POPUP200ISPFail");
        break;
    case kLobbyErr_time:
        textId = GetHashValue32("kT_POPUP200ISPFail");
        break;
    default:
        return 0;
    }
    return SSXApp->FELocale->getStringByHash(textId);
}
#endif

//100%
INCLUDE_ASM("fe/festatenet", cFEStateNet_showWaitPlayerPopup);
#ifdef SKIP_ASM
/**
 * Shows the button-less "kT_OVRCMNWaitPlayer" popup (id 2102, layer 6, no back).
 *
 * Its events go to cFEStateNet_onWaitPlayerPopupEvent, which ignores OK and back.
 */
void cFEStateNet::showWaitPlayerPopup()
{
    cScreenPopup* popup = (cScreenPopup*)createPopup();
    popup->info.meType = 0;
    popup->info.mbDeferEventsFlag = 0;
    popup->info.miMiscData = 2102;
    popup->info.miLayerOffset = 6;
    popup->info.mtMessage.ui = GetHashValue32("kT_OVRCMNWaitPlayer");
    popup->info.mtMessage.eType = 3;
    popup->info.mbReceivePrev = 0;
    showPopup(popup);
}
#endif

//100%
INCLUDE_ASM("fe/festatenet", cFEStateNet_showChallengeErrorPopup);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
/**
 * Shows a one-OK popup (id 2101) for a challenge or connection error event.
 *
 * 242 BadVersion; 241, 268, 275 ConnectionLost; 274 NotEstablish; 240 Ignore; 237 kT_POPUP241DeclineChallenge; 238
 * ExitedChallenge. Other codes leave the message empty.
 *
 * @param err  the event type
 */
void cFEStateNet::showChallengeErrorPopup(int err)
{
    cScreenPopup* popup = (cScreenPopup*)createPopup();
    cPopupInfo* sub = &popup->info;
    popup->info.meType = 1;
    sub->setPopupOptionNames2(0, GetHashValue32("kT_BTNOK"));
    popup->info.miMiscData = 2101;
    popup->info.miLayerOffset = 6;
    popup->info.mbDeferEventsFlag = 0;
    switch (err) {
    case 242:
        sub->mtMessage.ui = GetHashValue32("kT_POPUPCMNBadVersion");
        sub->mtMessage.eType = 3;
        break;
    case 241: case 268: case 275:
        sub->mtMessage.ui = GetHashValue32("kT_POPUPCMNConnectionLost");
        sub->mtMessage.eType = 3;
        break;
    case 274:
        sub->mtMessage.ui = GetHashValue32("kT_POPUPCMNNotEstablish");
        sub->mtMessage.eType = 3;
        break;
    case 0xF0:
        sub->mtMessage.ui = GetHashValue32("kT_POPUPCMNIgnore");
        sub->mtMessage.eType = 3;
        break;
    case 237:
        sub->mtMessage.ui = GetHashValue32("kT_POPUP241DeclineChallenge");
        sub->mtMessage.eType = 3;
        break;
    case 238:
        sub->mtMessage.ui = GetHashValue32("kT_POPUPCMNExitedChallenge");
        sub->mtMessage.eType = 3;
        break;
    }
    showPopup(popup);
}
#endif

//100%
INCLUDE_ASM("fe/festatenet", cFEStateNet_showChallengeLostPopup);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
/**
 * Shows a one-OK popup (id 2103) for a lost challenge connection; closing it leaves for the room or main menu.
 *
 * 241, 250, 268, 275 ConnectionLost; 274 NotEstablish; 238, 248 ExitedChallenge; other codes leave the message empty.
 * Its events go to cFEStateNet_onChallengeLostPopupEvent.
 *
 * @param err  the event type
 */
void cFEStateNet::showChallengeLostPopup(int err)
{
    cScreenPopup* popup = (cScreenPopup*)createPopup();
    cPopupInfo* sub = &popup->info;
    popup->info.meType = 1;
    sub->setPopupOptionNames2(0, GetHashValue32("kT_BTNOK"));
    popup->info.miMiscData = 2103;
    popup->info.miLayerOffset = 6;
    popup->info.mbDeferEventsFlag = 0;
    switch (err) {
    case 241: case 250: case 268: case 275:
        sub->mtMessage.ui = GetHashValue32("kT_POPUPCMNConnectionLost");
        sub->mtMessage.eType = 3;
        break;
    case 274:
        sub->mtMessage.ui = GetHashValue32("kT_POPUPCMNNotEstablish");
        sub->mtMessage.eType = 3;
        break;
    case 238: case 0xF8:
        sub->mtMessage.ui = GetHashValue32("kT_POPUPCMNExitedChallenge");
        sub->mtMessage.eType = 3;
        break;
    }
    showPopup(popup);
}
#endif

//100%
INCLUDE_ASM("fe/festatenet", cFEStateNet_openUserPopup);
#ifdef SKIP_ASM
extern "C" void cFEStateNet_fillUserPopup(cFEStateNet* self, cScreenPopup* popup, const char* a1, int a2, int a3);

/**
 * Opens the user-actions popup for a player (challenge, message, messenger, block) and marks it open (mUserPopupOpen).
 *
 * Fills mpPopup with cFEStateNet_fillUserPopup(self, popup, name, @p fiveOptions, 0).
 *
 * @param playerName  the player's name
 * @param fiveOptions  non-zero for the 5-option version
 */
void cFEStateNet::openUserPopup(const char* playerName, int fiveOptions)
{
    cScreenPopup* popup = (cScreenPopup*)createPopup();
    mUserPopupOpen = 1;
    fillUserPopup(popup, playerName, fiveOptions, 0);
}
#endif

//100%
INCLUDE_ASM("fe/festatenet", cFEStateNet_refreshUserPopup);
#ifdef SKIP_ASM
/**
 * Rebuilds the open user-actions popup (id 2059/2060) so it reflects the player's new status.
 *
 * Only while the state shows a popup, mpPopup and mUserPopupOpen are set and the popup's mode is below 6; keeps the
 * selected option (cScreenPopup_getCurrentlySelected).
 *
 * @param playerName  the player's name
 * @param fiveOptions  non-zero for the 5-option version
 */
void cFEStateNet::refreshUserPopup(const char* playerName, int fiveOptions)
{
    if ((mAttrState & 6) != 0) {
        cScreenPopup* popup = mpPopup;
        if (popup != 0 && mUserPopupOpen != 0) {
            int id = popup->miMiscData;
            if (id != 2059) {
                if (id != 2060) {
                    return;
                }
            }
#if RETAIL_VTABLES
            // the inline getMode reads the mode byte (lbu 0x1D); the bit-field read is one instruction longer
            if ((*(unsigned char*)((char*)popup + 0x1D) & 0x3F) < 6) {
#else
            if (popup->mAttrBits.mMode < 6) {
#endif /* RETAIL_VTABLES */
                fillUserPopup(mpPopup, playerName, fiveOptions, popup->getCurrentlySelected());
            }
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatenet", cFEStateNet_fillUserPopup);
#ifdef SKIP_ASM
extern "C" int func_002633C8(void* self, const char* name);
extern "C" void cPopupInfo_clearPopupConfirmation(cPopupInfo* self, int a1);
extern "C" void cPopupInfo_setPopupConfirmation1(cPopupInfo* self, int a1, const unsigned short* a2, int a3);

static inline void* GetSession_001AB478()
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

static inline unsigned short* Text_001AB478(char* name)
{
    cFELocale* obj = SSXApp->FELocale;
    return obj->getStringByHash(GetHashValue32(name));
}

/**
 * Fills a user-actions popup for a player: challenge, read/send message, messenger add/remove, block/unblock.
 *
 * Stores the name in LobbyMan_mLobbyMan->mOpponent and as the ASCII title (layer 3). With @p fiveOptions: 5 options, id
 * 2059, the last being "kT_235ReportAbuse". Else a player online (func_002633C8) who is in SSX 3 (BuddyMan_isInSameGameByName) or has
 * challenged gets 4 options, id 2059; anyone else 3 options, id 2060 (no challenge). The challenge option reads
 * ChallengeReceived when a challenge is pending (BuddyMan_hasChallengeFrom); the message option Read or Send (BuddyMan_hasMessageFrom); the
 * messenger and block options carry confirmation texts built in mustrStatusLine1 / mustrStatusLine2 (BuddyMan_isBuddyByName and
 * BuddyMan_isBlockedByName pick Remove/Unblock). Sets miDefaultOption to @p selectedOption and mbCenterOptions, then shows the
 * popup (cFEStateNet_showPopup).
 *
 * @param popup  the popup to fill
 * @param namePtr  the player's name
 * @param fiveOptions  non-zero for the 5-option version
 * @param selectedOption  option to select
 */
// Fills the popup message for one file: a status header, then one line per check.
void cFEStateNet::fillUserPopup(cScreenPopup* popup, const char* namePtr, int fiveOptions, int selectedOption)
{
    if (((void*)popup) == 0) {
        return;
    }
    const char* name = namePtr;
    cScreenPopup* popupData = (cScreenPopup*)popup;
    int stateA = ((BuddyMan*)GetSession_001AB478())->isInSameGameByName(name);
    int stateB = ((BuddyMan*)GetSession_001AB478())->func_002633C8(name);
    int n = 0;
    cPopupInfo* sub = (cPopupInfo*)(&popupData->info);
    LobbyMan* lobbyMan = LobbyMan_mLobbyMan;
    {
        cBXString nameStr(name);
        cBXString_operatorE(&lobbyMan->mOpponent, &nameStr);
    }
    popupData->info.mtTitle.eType = 2;
    popupData->info.miLayerOffset = 3;
    popupData->info.mtTitle.psz = name;
    if (fiveOptions) {
        popupData->info.meType = 5;
        popupData->info.miMiscData = 2059;
        sub->clearPopupConfirmation(n);
        if (((BuddyMan*)GetSession_001AB478())->hasChallengeFrom((char*)name)) {
            sub->setPopupOptionNames2(n, GetHashValue32("kT_TITLEChallengeReceived"));
        } else {
            sub->setPopupOptionNames2(n, GetHashValue32("kT_TITLEChallenge"));
        }
        n++;
    } else if (stateB != 0 && (stateA != 0 || ((BuddyMan*)GetSession_001AB478())->hasChallengeFrom((char*)name))) {
        sub->meType = ePopupType_4Option;
        sub->clearPopupConfirmation(n);
        if (((BuddyMan*)GetSession_001AB478())->hasChallengeFrom((char*)name)) {
            sub->setPopupOptionNames2(n, GetHashValue32("kT_TITLEChallengeReceived"));
        } else {
            sub->setPopupOptionNames2(n, GetHashValue32("kT_TITLEChallenge"));
        }
        n++;
        sub->miMiscData = 2059;
    } else {
        sub->meType = ePopupType_3Option;
        sub->miMiscData = 2060;
    }
    if (((BuddyMan*)GetSession_001AB478())->hasMessageFrom(namePtr)) {
        sub->clearPopupConfirmation(n);
        sub->setPopupOptionNames2(n++, GetHashValue32("kT_POPUP235ReadMessage"));
    } else {
        sub->clearPopupConfirmation(n);
        sub->setPopupOptionNames2(n++, GetHashValue32("kT_POPUP235SendMessage"));
    }
    if (((BuddyMan*)GetSession_001AB478())->isBuddyByName(name)) {
        unsigned short* buf = mustrStatusLine1;
        sprintf1(buf, Text_001AB478("kT_POPUP279ConfirmRemoveMessenger"), (char*)name);
        sub->setPopupConfirmation1(n, buf, 0);
        sub->setPopupOptionNames2(n, GetHashValue32("kT_POPUP235RemoveMessenger"));
        n++;
    } else {
        unsigned short* buf = mustrStatusLine1;
        sprintf1(buf, Text_001AB478("kT_POPUP279ConfirmAddMessenger"), (char*)name);
        sub->setPopupConfirmation1(n, buf, 0);
        sub->setPopupOptionNames2(n, GetHashValue32("kT_POPUP235AddMessenger"));
        n++;
    }
    if (((BuddyMan*)GetSession_001AB478())->isBlockedByName(name)) {
        unsigned short* buf = mustrStatusLine2;
        sprintf1(buf, Text_001AB478("kT_POPUP235RemoveBlockConfirm"), (char*)name);
        sub->setPopupConfirmation1(n, buf, 0);
        sub->setPopupOptionNames2(n, GetHashValue32("kT_POPUP235UnblockUser"));
        n++;
    } else {
        unsigned short* buf = mustrStatusLine2;
        sprintf1(buf, Text_001AB478("kT_POPUP235BlockAllConfirm"), (char*)name);
        sub->setPopupConfirmation1(n, buf, 0);
        sub->setPopupOptionNames2(n, GetHashValue32("kT_POPUP235BlockUser"));
        n++;
    }
    if (fiveOptions) {
        sub->clearPopupConfirmation(n);
        sub->setPopupOptionNames2(n, GetHashValue32("kT_235ReportAbuse"));
    }
    sub->miDefaultOption = selectedOption;
    sub->mbCenterOptions = 1;
    showPopup((cScreenPopup*)popupData);
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("fe/festatenet", cFEStateNet_openPlayerMessages);
#ifdef SKIP_ASM
/**
 * Reads or writes private messages with a player: opens the conversation popup or the reply keyboard.
 *
 * Clears mUserPopupOpen. When BuddyMan has messages from @p playerName (BuddyMan_hasMessageFrom) it pushes a new
 * cFEStateReadMessagePopup (1788 bytes) for that sender; otherwise it opens the keyboard (cFEStateNet_openKeyboardWithAsciiLabel, labelled with
 * the name, id 2, up to 63 characters), enables key 75, sets keys 0..13 (cKeyboardPopup_setIncludeQuickKeyRow) and
 * mbReferEventsToParent; cFEStateNetMessenger_handleKeyboardText sends the typed text.
 *
 * @param playerName  the player's name
 * @param popup  unused (the popup)
 * @param event  unused (the popup event)
 */
void cFEStateNet::openPlayerMessages(const char* playerName, void* popup, int event)
{
    cFEStateNet* self = this;
    self->mUserPopupOpen = 0;
    if (BuddyMan_mBuddyMan == 0) {
        BuddyMan::createInstance();
    }
    if (BuddyMan_isLoggedIn(BuddyMan_mBuddyMan) == 0) {
        BuddyMan_mBuddyMan->reconnect();
    }
    if (BuddyMan_mBuddyMan == 0) {
        LobbyMan_mLobbyMan->disconnect();
    }
    if (BuddyMan_mBuddyMan->hasMessageFrom(playerName) != 0) {
        void* obj = new ("cFEStateReadMessagePopup", 0x100, 0)
            cFEStateReadMessagePopup((self->mpEngine), self, playerName);
        self->mpScreen->mpState->mpEngine->mStateStack.pushPopup((cUIState*)obj);
    } else {
        self->openKeyboardWithAsciiLabel(0, playerName, "", 0, 2, 0x3F);
        self->mpKeyboard->meType = 0;
        self->mpKeyboard->setIncludeKey(75, 1, eKeyStateType_Both);
        self->mpKeyboard->setIncludeQuickKeyRow(true);
        self->mpKeyboard->mbReferEventsToParent = 1;
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatenet", cFEStateNet_toggleBlockPlayer);
#ifdef SKIP_ASM
/**
 * Blocks or unblocks a player through BuddyMan (BuddyMan_moveToRosterList with kind 1).
 *
 * Clears mUserPopupOpen and takes the buddy manager (BuddyMan_mBuddyMan, created with BuddyMan_createInstance when missing and
 * reconnected with BuddyMan_reconnect when BuddyMan_isLoggedIn says it is not connected).
 *
 * @param playerName  the player's name
 * @param outError  int* receiving BuddyMan's error code
 */
void cFEStateNet::toggleBlockPlayer(const char* playerName, int* outError)
{
    mUserPopupOpen = 0;
    if (BuddyMan_mBuddyMan == 0) {
        BuddyMan::createInstance();
    }
    if (BuddyMan_isLoggedIn(BuddyMan_mBuddyMan) == 0) {
        BuddyMan_mBuddyMan->reconnect();
    }
    if (BuddyMan_mBuddyMan == 0) {
        LobbyMan_mLobbyMan->disconnect();
    }
    BuddyMan_mBuddyMan->moveToRosterList(playerName, 1, outError);
}
#endif

//100%
INCLUDE_ASM("fe/festatenet", cFEStateNet_challengePlayer);
#ifdef SKIP_ASM
extern "C" void* cFEStateChallengeReceivedPopup_cFEStateChallengeReceivedPopup(cFEStateChallengeReceivedPopup* self,
        cUIEngine* a1, cFEStateNet* a2, const char* name);
extern "C" void MEM_fill(void* dst, int c, int n);
extern int cFEStateChallengePopup_raceSetup_v[2] __asm__("cFEStateChallengePopup_raceSetup");

/**
 * Challenges a player: answers a pending challenge from him, or opens the challenge setup popup.
 *
 * Clears mUserPopupOpen and closes the popup (cFEStateNet_onPopupEvent). With a pending challenge from @p playerName
 * (BuddyMan_hasChallengeFrom) it pushes a cFEStateChallengeReceivedPopup for him; otherwise it clears cBERules_mRules (0x20 bytes),
 * sets cFEStateChallengePopup_raceSetup[1] to 4, stores the name in LobbyMan_mLobbyMan->mOpponent and pushes a cFEStateChallengePopup. The
 * pushed popup's id is 2100 when @p a4 is set, else 2049 (received) or 2048 (setup).
 *
 * @param playerName  the player's name
 * @param popup  the popup that was used
 * @param event  its popup event
 * @param fromPopup  non-zero to give the new popup id 2100 (handled by cFEStateNet_onNestedChallengePopupEvent)
 */
void cFEStateNet::challengePlayer(const char* playerName, void* popup, int event, int fromPopup)
{
    mUserPopupOpen = 0;
    cFEStateNet::onPopupEvent((cUIState*)popup, event);
    if (BuddyMan_mBuddyMan == 0) {
        BuddyMan::createInstance();
    }
    if (BuddyMan_isLoggedIn(BuddyMan_mBuddyMan) == 0) {
        BuddyMan_mBuddyMan->reconnect();
    }
    if (BuddyMan_mBuddyMan == 0) {
        LobbyMan_mLobbyMan->disconnect();
    }
    if (BuddyMan_hasChallengeFrom(BuddyMan_mBuddyMan, playerName)) {
        cUIState* newPopup = new ("cFEStateChallengeReceivedPopup", 0x100, 0)
            cFEStateChallengeReceivedPopup(mpEngine, this, playerName);
        if (fromPopup) {
            newPopup->miMiscData = 2100;
        } else {
            newPopup->miMiscData = 2049;
        }
        mpScreen->mpState->mpEngine->mStateStack.pushPopup(newPopup);
    } else {
        MEM_fill(((char*)&cBERules_mRules), 0, 0x20);
        LobbyMan* lobbyMan = LobbyMan_mLobbyMan;
        cFEStateChallengePopup_raceSetup_v[1] = 4;
        {
            cBXString opponentName(playerName);
            cBXString_operatorE(&lobbyMan->mOpponent, &opponentName);
        }
        cUIState* newPopup = new ("cFEStateChallengePopup", 0x100, 0) cFEStateChallengePopup(mpEngine, this);
        if (fromPopup) {
            newPopup->miMiscData = 2100;
        } else {
            newPopup->miMiscData = 0x800;
        }
        mpScreen->mpState->mpEngine->mStateStack.pushPopup(newPopup);
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatenet", cFEStateNet_toggleBuddy);
#ifdef SKIP_ASM
/**
 * Adds a player to or removes him from the messenger through BuddyMan (BuddyMan_moveToRosterList with kind 0).
 *
 * Clears mUserPopupOpen and takes the buddy manager (BuddyMan_mBuddyMan, created with BuddyMan_createInstance when missing and
 * reconnected with BuddyMan_reconnect when BuddyMan_isLoggedIn says it is not connected). Callers show cFEStateNet_showMaxBuddiesPopup when the
 * error is 1.
 *
 * @param playerName  the player's name
 * @param outError  int* receiving BuddyMan's error code
 */
void cFEStateNet::toggleBuddy(const char* playerName, int* outError)
{
    mUserPopupOpen = 0;
    if (BuddyMan_mBuddyMan == 0) {
        BuddyMan::createInstance();
    }
    if (BuddyMan_isLoggedIn(BuddyMan_mBuddyMan) == 0) {
        BuddyMan_mBuddyMan->reconnect();
    }
    if (BuddyMan_mBuddyMan == 0) {
        LobbyMan_mLobbyMan->disconnect();
    }
    BuddyMan_mBuddyMan->moveToRosterList(playerName, 0, outError);
}
#endif

//100%
INCLUDE_ASM("fe/festatenet", cFEStateNet_showMaxBuddiesPopup);
#ifdef SKIP_ASM
/**
 * Shows the "kT_POPUP235MaxBuddiesExceeded" popup (one OK, id 2117, layer 6).
 */
void cFEStateNet::showMaxBuddiesPopup()
{
    cScreenPopup* popup = (cScreenPopup*)this->createPopup();
    popup->info.meType = 1;
    popup->info.setPopupOptionNames2(0, GetHashValue32("kT_BTNOK"));
    int textHash = GetHashValue32("kT_POPUP235MaxBuddiesExceeded");
    //S
    popup->info.mtMessage.ui = textHash;
    popup->info.mtMessage.eType = 3;
    popup->info.miMiscData = 2117;
    popup->info.miLayerOffset = 6;
    //E
    this->showPopup(popup);
}
#endif
