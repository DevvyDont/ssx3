#include "vtable.h"
#include "common.h"
#include "ui/uiinput.h"
#include "util/locale.h"
#include "util/string16.h"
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
#include "online/eventlist.inl"

extern "C" void MEM_fill(void* dst, int c, int n);
#endif

//100%
INCLUDE_ASM("fe/festatenet", __11cFEStateNetP9cUIEngineP8cUIState);
#ifdef SKIP_ASM
extern char str_sp[];                   // " ": the literal doesn't match

cFEStateNet::cFEStateNet(cUIEngine* engine, cUIState* owner)
    : cUIState(engine, owner), mHasFocus(0), mLastPollFrame(0), mMessageHintFrame(0), mChallengeHintFrame(0),
      mBlockInput(0), mpKeyboard(0), mpPopup(0), mpKeyboardText(0), mNeedsLobby(1), mDisconnectPopupOpen(0),
      mLeavingOnline(0), mEventPending(0), mpPopupTextBuf(0), mPopupResult(2), mszTargetUser(str_sp), mUserPopupOpen(0)
{
    int unused[4];                      // gives retail's stack frame
    sEventList* events = &mMsgList;
    mMsgList.mpHead = (tEventListNode*)cMemMan_alloc(sizeof(tEventListNode), "StlBlock", 0x20000000, 0);
    events->mpHead->_M_next = mMsgList.mpHead;
    events->mpHead->_M_prev = mMsgList.mpHead;
    mUserNum = 0;
}
#endif

//100%
INCLUDE_ASM("fe/festatenet", _$_11cFEStateNet);
#ifdef SKIP_ASM
// Found by peak3project (github.com/peak3project/ssx3).
cFEStateNet::~cFEStateNet()
{
    while (mMsgList.first() != mMsgList.mpHead) {
        online_Event* event = mMsgList.front();
        mMsgList.pop_front();
        if (event != 0) {
            delete event;
        }
    }
    if (mpPopupTextBuf != 0) {
        cMemMan_free(mpPopupTextBuf);
        mpPopupTextBuf = 0;
    }
    sEventList* events = &mMsgList;
    events->clear();
    operator_delete((int*)events->mpHead);
}
#endif /* !RETAIL_VTABLES */

//100%
INCLUDE_ASM("fe/festatenet", setFEPath__11cFEStateNeti);
#ifdef SKIP_ASM
void cFEStateNet::setFEPath(int on)
{
    cFEStateNet::fePath = on;
    if (on == kFEPathOffline && BuddyMan_mBuddyMan != 0 && BuddyMan_mBuddyMan->isLoggedIn() != 0) {
        BuddyMan::getBuddyMan()->disconnect();
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatenet", onCreateScreen__11cFEStateNet);
#ifdef SKIP_ASM
void cFEStateNet::onCreateScreen()
{
}
#endif

//100%
INCLUDE_ASM("fe/festatenet", onUpdate__11cFEStateNet);
#ifdef SKIP_ASM
void cFEStateNet::onUpdate()
{
    pollPendingMessages();
    blinkPendingHints();
    cUIState::onUpdate();
    cFEStateNet::handleEvent(276, 0);
}
#endif

//100%
INCLUDE_ASM("fe/festatenet", onGainFocus__11cFEStateNetP8cUIState);
#ifdef SKIP_ASM
void cFEStateNet::onGainFocus(cUIState* pPrevState)
{
    publishPresence();
    cUIState::onGainFocus(pPrevState);
    mHasFocus = 1;
}
#endif

//100%
INCLUDE_ASM("fe/festatenet", onGainTransition__11cFEStateNetb);
#ifdef SKIP_ASM
bool cFEStateNet::onGainTransition(bool)
{
    return false;
}
#endif

//100%
INCLUDE_ASM("fe/festatenet", publishPresence__11cFEStateNet);
#ifdef SKIP_ASM
void cFEStateNet::publishPresence()
{
    if (isOnlineState() != 0) {
        BuddyMan::getBuddyMan()->setPresence(1, kPresence_Online, 0, 0, 0);
    } else {
        BuddyMan::getBuddyMan()->setPresence(0, kPresence_Offline, 0, 0, 0);
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatenet", onWidgetEvent__11cFEStateNetP8cUIThingUi);
#ifdef SKIP_ASM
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
INCLUDE_ASM("fe/festatenet", validatePushState__11cFEStateNetP8cUIState);
#ifdef SKIP_ASM
// Without the lobby only the states that lead to it may open; the player hears that the connection is gone.
void* cFEStateNet::validatePushState(cUIState* state)
{
    int id = state->mHashName;
    if (mNeedsLobby != 0 && id != kFESTATE_NETCONFIG && id != kFESTATE_LOGIN && id != kFESTATE_CREATEACCOUNT1
        && id != kFESTATE_CREATEACCOUNT2 && LobbyMan_mLobbyMan->mState == LobbyMan::disconnected) {
        delete state;
        showDisconnectPopup();
        return 0;
    }
    return state;
}
#endif

//100%
INCLUDE_ASM("fe/festatenet", pushState__11cFEStateNetP8cUIState);
#ifdef SKIP_ASM
bool cFEStateNet::pushState(cUIState* state)
{
    cFEStateNet* parent = (cFEStateNet*)mpParentState;
    if (parent != 0) {
        return parent->pushState(state);
    }
    cUIState* allowed = (cUIState*)validatePushState(state);
    if (allowed != 0) {
        int frame = mpScreen->getFrameByLabel(GetHashValue32("TransitionOut"));
        if (frame != cUIScreen::kNoFrame) {
            mpScreen->playFrame(frame, 1);
        }
        mpEngine->mStateStack.pushCheck(allowed);
        return true;
    }
    return false;
}
#endif

//100%
INCLUDE_ASM("fe/festatenet", queueEvent__11cFEStateNetPQ26online5Event);
#ifdef SKIP_ASM
void cFEStateNet::queueEvent(online_Event* event)
{
    if (event != 0) {
        online_Event* copy = event->clone();
        if (copy != 0) {
            mMsgList.push_back(copy);
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatenet", handleEvent__11cFEStateNetiPv);
#ifdef SKIP_ASM
// Net events (200..278) wait in mMsgList until the screen can take them; the others go straight to onNetEvent().
int cFEStateNet::handleEvent(int msg, void* pParam)
{
    online_Event* event = (online_Event*)pParam;
    if ((unsigned int)(msg - kNetEvent_Connecting) < 79) {
        if ((unsigned int)(msg - kNetEvent_ConnectionMsg) < 2 || mEventPending != 0) {
            if (msg == kNetEvent_ConnectionMsg && BuddyMan_mBuddyMan != 0) {
                BuddyMan_mBuddyMan->clearConnectSettings();
                BuddyMan_mBuddyMan->disconnect();
            }
            if (isProcessingEvents() != 0) {
                if ((unsigned int)(msg - kNetEvent_ConnectionMsg) < 2) {
                    onNetEvent(event->mType, event);
                } else {
                    onNetEvent(kNetEvent_ConnectionMsg, 0);
                }
                mEventPending = 0;
            } else {
                mEventPending = 1;
            }
            return 1;
        }
        if (msg != kNetEvent_Update) {
            queueEvent(event);
        }
        sEventList* events = &mMsgList;
        if (events->first() != mMsgList.mpHead) {
            if (isProcessingEvents() == 0) {
                return 0;
            }
            if (mAttrState & 6) {
                cScreenPopup* popup = mpPopup;
                if (popup != 0 && &popup->info != 0 && popup->info.mbDeferEventsFlag != 0) {
                    return 0;
                }
            }
            sEventList* list = &mMsgList;
            if (list->first() == mMsgList.mpHead) {
                return 0;
            }
            do {
                online_Event* next = list->front();
                list->pop_front();
                onNetEvent(next->mType, next);
                switch (next->mType) {
                case kNetEvent_ChallengeReceived:
                    cAudioInterface::bxAudio()->MenuSound(keMenuSoundType_FEChallenge);
                case kNetEvent_ChallengeDeclined:
                case kNetEvent_GameStarting:
                case 241:
                case kNetEvent_ChallengeTimeout:
                case kNetEvent_ConnectionLost:
                    pollPendingMessages();
                    break;
                case kNetEvent_MessageReceived:
                    cAudioInterface::bxAudio()->MenuSound(keMenuSoundType_FEMail);
                    pollPendingMessages();
                    break;
                }
                delete next;
            } while (list->first() != mMsgList.mpHead);
        }
        return 0;
    }
    onNetEvent(msg, event);
    return 0;
}
#endif

//100%
INCLUDE_ASM("fe/festatenet", onNetEvent__11cFEStateNetiPv);
#ifdef SKIP_ASM
// Found by peak3project (github.com/peak3project/ssx3).
int cFEStateNet::onNetEvent(int msg, void* data)
{
    switch (msg) {
    case kNetEvent_ConnectionMsg:
    case kNetEvent_NetError:
        showDisconnectPopup();
        break;
    case kNetEvent_RoomSelected:
        if (LobbyMan_mLobbyMan->getRoomName() == 0) {
            pushState(new ("cFEStateLobbyMenu", 0, 0) cFEStateLobbyMenu(mpEngine));
        }
        break;
    case kNetEvent_GameStarting:
        pushState(new ("cFEStateOnlineMainMenu", 0, 0) cFEStateOnlineMainMenu(mpEngine));
        break;
    case kNetEvent_Error:
        if (((online_ErrorEvent*)data)->mError == kLobbyErr_time) {
            showNetInterruptedAndLogOut();
        } else {
            void* popup = createPopup();
            buildErrorPopup(&popup, this, (online_ErrorEvent*)data);
            showPopup((cScreenPopup*)popup);
        }
        break;
    case 221:
    case kNetEvent_Chat:
    case kNetEvent_UserListUpdate:
    case kNetEvent_RankListUpdate: {
        cUIState* parent = mpParentState;
        if (parent != 0) {
            parent->handleEvent(msg, data);
        }
        break;
    }
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("fe/festatenet", showNetInterruptedAndLogOut__11cFEStateNet);
#ifdef SKIP_ASM
void cFEStateNet::showNetInterruptedAndLogOut()
{
    cScreenPopup* popup = createPopup();
    popup->info.meType = ePopupType_1Option;
    popup->info.setPopupOptionNames2(0, GetHashValue32("kT_BTNOK"));
    int textHash = GetHashValue32("kT_POPUPCMNNetInterrupted");
    popup->info.mtMessage.setID(textHash);
    popup->info.miMiscData = kNetPopup_NetInterrupted;
    popup->info.miLayerOffset = 6;
    showPopup(popup);
    BuddyMan::getBuddyMan()->disconnect();
    LobbyMan_mLobbyMan->disconnect();
    lobbyman_getConnMan()->disconnect(0);
}
#endif

//100%
INCLUDE_ASM("fe/festatenet", openKeyboardWithAsciiLabel__11cFEStateNetPvPCcPciii);
#ifdef SKIP_ASM
void cFEStateNet::openKeyboardWithAsciiLabel(void* textObj, const char* staticLabel, char* inputText, int password,
                                             int popupId, int maxChars)
{
    createKeyboard(textObj, password, popupId, maxChars);
    mpKeyboard->setStatic2(staticLabel);
    mpKeyboard->setInputText(inputText);
}
#endif

//100%
INCLUDE_ASM("fe/festatenet", openKeyboardWithUnicodeLabel__11cFEStateNetPviPciii);
#ifdef SKIP_ASM
extern "C" void setStatic__14cKeyboardPopupPCUs(void* popup, int a);

void cFEStateNet::openKeyboardWithUnicodeLabel(void* textObj, int staticText, char* inputText, int password,
                                               int popupId, int maxChars)
{
    createKeyboard(textObj, password, popupId, maxChars);
    setStatic__14cKeyboardPopupPCUs(mpKeyboard, staticText);
    mpKeyboard->setInputText(inputText);
}
#endif

//100%
INCLUDE_ASM("fe/festatenet", openKeyboardWithLabelID__11cFEStateNetPviPciii);
#ifdef SKIP_ASM
void cFEStateNet::openKeyboardWithLabelID(void* textObj, int staticText, char* inputText, int password, int popupId,
                                          int maxChars)
{
    createKeyboard(textObj, password, popupId, maxChars);
    mpKeyboard->setStatic1(staticText);
    mpKeyboard->setInputText(inputText);
}
#endif

//100%
INCLUDE_ASM("fe/festatenet", createKeyboard__11cFEStateNetPviii);
#ifdef SKIP_ASM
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

//100%
INCLUDE_ASM("fe/festatenet", onMessengerPopupEvent__11cFEStateNetP8cUIStatei);
#ifdef SKIP_ASM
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
INCLUDE_ASM("fe/festatenet", onNestedChallengePopupEvent__11cFEStateNetP8cUIStateUi);
#ifdef SKIP_ASM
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
INCLUDE_ASM("fe/festatenet", handleDefaultPopupEvent__11cFEStateNetP8cUIStatei);
#ifdef SKIP_ASM
// Found by peak3project (github.com/peak3project/ssx3).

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

//100%
INCLUDE_ASM("fe/festatenet", onAccountMemPopupEvent__11cFEStateNetP8cUIStatei);
#ifdef SKIP_ASM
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
void func_001A94D8(void* self)
{
}
#endif

//100%
INCLUDE_ASM("fe/festatenet", onKeyboardPopupEvent__11cFEStateNetP8cUIStatei);
#ifdef SKIP_ASM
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
INCLUDE_ASM("fe/festatenet", onChallengeLostPopupEvent__11cFEStateNetP8cUIStatei);
#ifdef SKIP_ASM
void cFEStateNet::onChallengeLostPopupEvent(cUIState* popup, int event)
{
    if (event == cUIState::kONSCREENPOPUPOPTION0 || event == cUIState::kONSCREENPOPUPPREV) {
        handleDefaultPopupEvent(popup, event);
        void* obj;
        if (LobbyMan_mLobbyMan->getRoomName() != 0 && cFEStateChallengePopup::raceSetup[0] == 0) {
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
INCLUDE_ASM("fe/festatenet", onWaitPlayerPopupEvent__11cFEStateNetP8cUIStatei);
#ifdef SKIP_ASM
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

//100%
INCLUDE_ASM("fe/festatenet", onDisconnectedPopupEvent__11cFEStateNetP8cUIStatei);
#ifdef SKIP_ASM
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

//100%
INCLUDE_ASM("fe/festatenet", onNetInterruptedPopupEvent__11cFEStateNetP8cUIStatei);
#ifdef SKIP_ASM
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
INCLUDE_ASM("fe/festatenet", onPopupEvent__11cFEStateNetP8cUIStateUi);
#ifdef SKIP_ASM
// Found by peak3project (github.com/peak3project/ssx3).

void cFEStateNet::onPopupEvent(cUIState* popup, unsigned int event)
{
    if (popup == mpKeyboard) {
        onKeyboardPopupEvent(popup, event);
        return;
    }
    switch (popup->miMiscData) {
    case kNetPopup_AccountMem:
        onAccountMemPopupEvent(popup, event);
        break;
    case kNetPopup_Messenger:
        onMessengerPopupEvent(popup, event);
        break;
    case kNetPopup_NestedChallenge:
        onNestedChallengePopupEvent(popup, event);
        break;
    case kNetPopup_ChallengeLost:
        onChallengeLostPopupEvent(popup, event);
        break;
    case kNetPopup_WaitPlayer:
        onWaitPlayerPopupEvent(popup, event);
        break;
    case kNetPopup_Disconnected:
        onDisconnectedPopupEvent(popup, event);
        break;
    case kNetPopup_NetInterrupted:
        onNetInterruptedPopupEvent(popup, event);
        break;
    default:
        handleDefaultPopupEvent(popup, event);
        break;
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatenet", setTargetUser__11cFEStateNetPCc);
#ifdef SKIP_ASM
void cFEStateNet::setTargetUser(const char* str)
{
    mszTargetUser = str;
}
#endif

//100%
INCLUDE_ASM("fe/festatenet", getTargetUser__11cFEStateNet);
#ifdef SKIP_ASM
char* cFEStateNet::getTargetUser()
{
    return mszTargetUser.Str;
}
#endif

//100%
INCLUDE_ASM("fe/festatenet", setMaskedText__11cFEStateNetPCc);
#ifdef SKIP_ASM
// A password as asterisks, for its text box.
void cFEStateNet::setMaskedText(const char* str)
{
    int len = strlen(str);
    int i;
    for (i = 0; i < len && i < 0x3F; i++) {
        mszMaskedText[i] = '*';
    }
    if (len == 0) {
        mszMaskedText[0] = ' ';
        len = 1;
    }
    mszMaskedText[len] = 0;
}
#endif

//100%
INCLUDE_ASM("fe/festatenet", showDisconnectPopup__11cFEStateNet);
#ifdef SKIP_ASM
void cFEStateNet::showDisconnectPopup()
{
    if (mDisconnectPopupOpen == 0) {
        int one = 1;
        mDisconnectPopupOpen = one;
        cUIStateStack_popToState(&mpEngine->mStateStack);
        cScreenPopup* popup = createPopup();
        cPopupInfo* info = &popup->info;
        popup->info.meType = one;
        info->setPopupOptionNames2(0, GetHashValue32("kT_BTNOK"));
        popup->info.mbDeferEventsFlag = one;
        popup->info.mbReceivePrev = 0;
        popup->info.miLayerOffset = 6;
        if (lobbyman_getConnMan()->mState == 0) {
            popup->info.miMiscData = kNetPopup_NetInterrupted;
            popup->info.mtMessage.setID(GetHashValue32("kT_POPUPCMNNetInterrupted"));
        } else {
            popup->info.miMiscData = kNetPopup_Disconnected;
            popup->info.mtMessage.setID(GetHashValue32("kT_POPUPCMNDisconnected"));
        }
        showPopup(popup);
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatenet", fillYesNoListBox__11cFEStateNetP10cUIListBoxi);
#ifdef SKIP_ASM
extern "C" int addEntryByStringID__10cUIListBoxUiPv(void* box, int id, int a2);

void cFEStateNet::fillYesNoListBox(cUIListBox* box, int value)
{
    box->mAttr.mOrientation = cUIThing::kORIENTATION_HORIZONTAL;
    box->mAttr.mWrap = true;
    addEntryByStringID__10cUIListBoxUiPv(box, GetHashValue32("kT_CMNYes"), 1);
    box->addEntryByStringID(GetHashValue32("kT_CMNNo"), 0);
    box->setCurrentEntryByIndex(value == 0);
    box->setVisible(1);
}
#endif

//100%
INCLUDE_ASM("fe/festatenet", fillOnOffListBox__11cFEStateNetP10cUIListBoxi);
#ifdef SKIP_ASM
void cFEStateNet::fillOnOffListBox(cUIListBox* box, int value)
{
    box->mAttr.mOrientation = cUIThing::kORIENTATION_HORIZONTAL;
    box->mAttr.mWrap = true;
    addEntryByStringID__10cUIListBoxUiPv(box, GetHashValue32("kT_CMNOn"), 1);
    box->addEntryByStringID(GetHashValue32("kT_CMNOff"), 0);
    box->setCurrentEntryByIndex(value == 0);
    box->setVisible(1);
}
#endif

//100%
INCLUDE_ASM("fe/festatenet", openMessenger__11cFEStateNet);
#ifdef SKIP_ASM
void cFEStateNet::openMessenger()
{
    cFEStateNetMessenger* messenger = new ("cFEStateNetMessenger", 0x100, 0) cFEStateNetMessenger(mpEngine, this);
    messenger->miMiscData = kNetPopup_Messenger;
    mpScreen->mpState->mpEngine->mStateStack.pushPopup(messenger);
}
#endif

//100%
INCLUDE_ASM("fe/festatenet", showPopup__11cFEStateNetP12cScreenPopup);
#ifdef SKIP_ASM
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
INCLUDE_ASM("fe/festatenet", createPopup__11cFEStateNet);
#ifdef SKIP_ASM
cScreenPopup* cFEStateNet::createPopup()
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
INCLUDE_ASM("fe/festatenet", buildErrorPopup__11cFEStateNetPPvPvPQ26online10ErrorEvent);
#ifdef SKIP_ASM
// Both do the same: retail's code tells whether a line had the popup or its info at hand.
static inline void setMessage(cPopupInfo* info, char* textId)
{
    info->mtMessage.setID(GetHashValue32(textId));
}

static inline void setMessage(cScreenPopup* popup, char* textId)
{
    popup->info.mtMessage.setID(GetHashValue32(textId));
}

// `popup` gets the popup for an error event; some errors also end the connection.
void cFEStateNet::buildErrorPopup(void** popup, void* owner, online_ErrorEvent* event)
{
    int netInterrupted = 0;
    int disconnected = 0;
    cScreenPopup* newPopup = createPopup();
    *popup = newPopup;
    cPopupInfo* info = &newPopup->info;
    newPopup->info.meType = ePopupType_1Option;
    info->setPopupOptionNames2(0, GetHashValue32("kT_BTNOK"));
    newPopup->info.miMiscData = kNetPopup_Error;
    switch (event->mError) {
    case kLobbyErr_imst:
        setMessage(info, "kT_POPUPTITLEInvalidAccount");
        break;
    case kLobbyErr_iper:
        setMessage(newPopup, "kT_POPUPCMNUserInvalid");
        break;
    case kLobbyErr_pass:
        setMessage(info, "kT_POPUPCMNPasswordInvalid");
        break;
    case kLobbyErr_dber:
        setMessage(info, "kT_POPUPCMNDatabaseError");
        break;
    case kLobbyErr_miss:
        setMessage(info, "kT_POPUPCMNMissingParameter");
        break;
    case kLobbyErr_invp:
        setMessage(newPopup, "kT_POPUPCMNInvalidParameters");
        break;
    case kLobbyErr_dupl:
        setMessage(info, "kT_POPUPCMNDuplicate");
        break;
    case kLobbyErr_maxp:
        setMessage(info, "kT_POPUPCMNMaxPersona");
        break;
    case kLobbyErr_defp:
        setMessage(newPopup, "kT_POPUPCMNDefaultPersona");
        break;
    case kLobbyErr_maut:
        setMessage(newPopup, "kT_POPUPCMNMasterAuth");
        newPopup->info.miMiscData = kNetPopup_Disconnected;
        break;
    case kLobbyErr_paut:
        setMessage(info, "kT_POPUPCMNPersonaAuth");
        break;
    case kLobbyErr_urom:
        setMessage(info, "kT_POPUPCMNUnknownRoom");
        break;
    case kLobbyErr_ulst:
        setMessage(newPopup, "kT_POPUPCMNUnknownRankingList");
        break;
    case kLobbyErr_uusr:
        setMessage(newPopup, "kT_POPUPCMNUnknownUser");
        break;
    case kLobbyErr_ugam:
        setMessage(info, "kT_POPUPCMNUnknownGame");
        break;
    case kLobbyErr_umac:
        setMessage(info, "kT_POPUPCMNUnknownMachine");
        break;
    case kLobbyErr_rang:
        setMessage(newPopup, "kT_POPUPCMNInvalidRange");
        break;
    case kLobbyErr_strt:
        setMessage(info, "kT_POPUPCMNInvalidStartPoint");
        break;
    case kLobbyErr_dete:
        setMessage(info, "kT_POPUPCMNUserDetention");
        break;
    case kLobbyErr_kick:
        setMessage(newPopup, "kT_POPUPCMNKicked");
        break;
    case kLobbyErr_host:
        setMessage(info, "kT_POPUPCMNHostNotExist");
        break;
    case kLobbyErr_ingm:
        setMessage(info, "kT_POPUPCMNUserInGame");
        break;
    case kLobbyErr_self:
        setMessage(info, "kT_POPUPCMNSelf");
        break;
    case kLobbyErr_npri:
        setMessage(newPopup, "kT_POPUPCMNRejectPrivate");
        break;
    case kLobbyErr_nrom:
        setMessage(info, "kT_POPUPCMNNoRoom");
        break;
    case kLobbyErr_ngam:
        setMessage(info, "kT_POPUPCMNNoGame");
        break;
    case kLobbyErr_room:
        setMessage(info, "kT_POPUPCMNInRoom");
        break;
    case kLobbyErr_auth:
        setMessage(info, "kT_POPUPCMNPrivileges");
        break;
    case kLobbyErr_new0:
        setMessage(newPopup, "kT_POPUPCMNNewsStartIndex");
        break;
    case kLobbyErr_pset:
        setMessage(info, "kT_POPUPCMNPersonaSet");
        break;
    case kLobbyErr_nown:
        setMessage(info, "kT_POPUPCMNNotOwner");
        break;
    case kLobbyErr_logn:
        setMessage(newPopup, "kT_POPUPCMNAlreadyLoggedIn");
        break;
    case kLobbyErr_filt:
        setMessage(info, "kT_POPUPCMNProfanity");
        break;
    case kLobbyErr_lock:
        {
            const char* format = "%s\\\\%S\\\\%S";
            const char* intro = ((online_AcctLockedEvent*)event)->mIntro.Str;
            cFELocale* locale = SSXApp->FELocale;
            const char* date = ((online_AcctLockedEvent*)event)->mDate.Str;
            unsigned short* text = locale->getStringByHash(GetHashValue32("kT_POPUPCMNLocked"));
            int len = USTR_length(text) + (int)strlen(intro) + (int)strlen(date) + 7;
            if (mpPopupTextBuf != 0) {
                cMemMan_free(mpPopupTextBuf);
                mpPopupTextBuf = 0;
            }
            unsigned short* message = (unsigned short*)operator_new(len * 2, "EC_LOCKED", 0, 0);
            mpPopupTextBuf = message;
            sprintf2(message, format, text, intro, date);
            info->mtMessage.pustr = (const unsigned short*)mpPopupTextBuf;
            info->mtMessage.eType = ePopupStringType_Unicode;
        }
        break;
    case kLobbyErr_rsrv:
        setMessage(info, "kT_POPUPCMNReserved");
        break;
    case kLobbyErr_tosa:
        setMessage(newPopup, "kT_POPUPCMNTOSA");
        break;
    case kLobbyErr_same:
        setMessage(newPopup, "kT_POPUPCMNSameHost");
        break;
    case kLobbyErr_igno:
        setMessage(info, "kT_POPUPCMNIgnore");
        break;
    case kLobbyErr_chal:
        setMessage(info, "kT_POPUPCMNAlreadyChallenge");
        break;
    case kLobbyErr_gpar:
        setMessage(newPopup, "kT_POPUPCMNNoGameParams");
        break;
    case kLobbyErr_full:
        setMessage(newPopup, "kT_POPUPCMNNoSpace");
        break;
    case kLobbyErr_disa:
        setMessage(info, "kT_POPUPCMNDisabled");
        break;
    case kLobbyErr_wolf:
        setMessage(info, "kT_POPUPCMNWolf");
        break;
    case kLobbyErr_kikh:
        setMessage(info, "kT_POPUPCMNKickHost");
        break;
    case kLobbyErr_rank:
        setMessage(info, "kT_POPUPCMNNotRanked");
        break;
    case kLobbyErr_bogu:
        setMessage(info, "kT_POPUPCMNBogus");
        break;
    case kLobbyErr_quit:
        setMessage(info, "kT_POPUPCMNGameQuit");
        break;
    case kLobbyErr_soon:
        setMessage(info, "kT_POPUPCMNGameFinishedEarly");
        break;
    case kLobbyErr_time:
        setMessage(newPopup, "kT_POPUPCMNTimeout");
        break;
    case kLobbyErr_over:
        setMessage(newPopup, "kT_POPUPCMNOverflow");
        break;
    case kLobbyErr_badc:
        setMessage(info, "kT_POPUPCMNBadCommandLine");
        break;
    case kLobbyErr_onln:
        setMessage(info, "kT_POPUPCMNUserOnline");
        break;
    case kLobbyErr_aunr:
        setMessage(newPopup, "kT_POPUPCMNUserUnranked");
        break;
    case kLobbyErr_nkik:
        setMessage(newPopup, "kT_POPUPCMNUserNotKicked");
        break;
    case kLobbyErr_blak:
        setMessage(newPopup, "kT_POPUPCMNBlackListed");
        break;
    case kLobbyErr_mail:
        setMessage(info, "kT_POPUPCMNInvalidEmail");
        break;
    case kLobbyErr_pmal:
        setMessage(newPopup, "kT_POPUP211InvalidParentalEmail");
        break;
    case kLobbyErr_born:
        setMessage(newPopup, "kT_POPUPCMNInvalidBirthdate");
        break;
    case kLobbyErr_gend:
        setMessage(info, "kT_POPUPCMNInvalidGender");
        break;
    case kLobbyErr_spam:
        setMessage(newPopup, "kT_POPUPCMNInvalidSpam");
        break;
    case kLobbyErr_raut:
        setMessage(newPopup, "kT_POPUPCMNRoomAuth");
        break;
    case kLobbyErr_neml:
        setMessage(info, "kT_POPUPCMNNoEmail");
        break;
    case kLobbyErr_many:
        setMessage(info, "kT_POPUPCMNTooMany");
        break;
    case kLobbyErr_econ:
        setMessage(newPopup, "kT_POPUPCMNClientNotConnected");
        break;
    case kLobbyErr_igam:
        setMessage(newPopup, "kT_POPUPCMNInvalidGame");
        break;
    case kLobbyErr_iadr:
        setMessage(info, "kT_POPUPCMNInvalidIPAddress");
        break;
    case kLobbyErr_npla:
        setMessage(info, "kT_POPUPCMNNotPlayer");
        break;
    case kLobbyErr_chet:
        setMessage(newPopup, "kT_POPUPCMNCheating");
        break;
    case kLobbyErr_tooy:
        setMessage(info, "kT_POPUPCMNTooYoung");
        break;
    case kLobbyErr_nsrv:
        setMessage(info, "kT_POPUPCMNNoServer");
        break;
    case kLobbyErr_ipas:
        setMessage(info, "kT_POPUP210AccountNameLength");
        break;
    case kLobbyErr_inam:
        setMessage(newPopup, "kT_POPUP210AccountNameLength");
        break;
    case kLobbyErr_elen:
        setMessage(info, "kT_POPUP210EmailLength");
        break;
    case kLobbyErr_itrn:
        setMessage(info, "kT_POPUPCMNInvalidTournamentLength");
        break;
    case kLobbyErr_join:
        setMessage(info, "kT_POPUPCMNNotJoined");
        break;
    case kLobbyErr_ajoi:
        setMessage(info, "kT_POPUPCMNAlreadyJoined");
        break;
    case kLobbyErr_nspc:
        setMessage(newPopup, "kT_POPUPCMNNoSpace");
        break;
    case kLobbyErr_nfnd:
        setMessage(info, "kT_POPUPCMNNotFound");
        break;
    case kLobbyErr_xist:
        setMessage(info, "kT_POPUPCMNAlreadyExists");
        break;
    case kLobbyErr_team:
        setMessage(info, "kT_POPUPCMNInvalidTeam");
        break;
    case kLobbyErr_maxt:
        setMessage(newPopup, "kT_POPUPCMNMaxTourn");
        break;
    case kLobbyErr_tsta:
        setMessage(info, "kT_POPUPCMNTournStarted");
        break;
    case kLobbyErr_inps:
        setMessage(info, "kT_POPUPCMNInvalidNewPass");
        break;
    case kLobbyErr_cdev:
        disconnected = 1;
        setMessage(info, "kT_POPUPCMNCheatDevice");
        break;
    case kLobbyErr_down:
        {
            cBXString str(((online_ServerDownEvent*)event)->mText);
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
            info->mtMessage.pustr = (const unsigned short*)str.Str;
            info->mtMessage.eType = 2;
            info->setPopupTitle2(GetHashValue32("kT_POPUP200Maintenance2"));
        }
        break;
    case kLobbyErr_dnsf:
        netInterrupted = 1;
        setMessage(newPopup, "kT_POPUPCMNNetInterrupted");
        break;
    default:
        netInterrupted = 1;
        setMessage(info, "kT_POPUPCMNUnknownServerError");
        break;
    }
    if (!netInterrupted) {
        if (!disconnected) {
            return;
        }
        info->miMiscData = kNetPopup_Disconnected;
    } else {
        cCommSystem_mCommSystem->netConnDisconnect();
        info->miMiscData = kNetPopup_NetInterrupted;
    }
    BuddyMan::getBuddyMan()->disconnect();
    LobbyMan_mLobbyMan->disconnect();
    lobbyman_getConnMan()->disconnect(0);
}
#endif

//100%
INCLUDE_ASM("fe/festatenet", blinkPendingHints__11cFEStateNet);
#ifdef SKIP_ASM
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
INCLUDE_ASM("fe/festatenet", pollPendingMessages__11cFEStateNet);
#ifdef SKIP_ASM
// Once a second: the hints of waiting messages and challenges, which blinkPendingHints() blinks.
void cFEStateNet::pollPendingMessages()
{
    char text[16];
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
    int numMessages = BuddyMan::getBuddyMan()->getNumMessages();
    if (mMessageHintFrame != 0) {
        if (numMessages <= 0) {
            mMessageHintFrame = 0;
        }
    } else {
        if (numMessages > 0) {
            mMessageHintFrame = now;
        }
    }
    int hasChallenge = BuddyMan::getBuddyMan()->mChallengers.size() != 0;
    if (mChallengeHintFrame != 0) {
        if (!hasChallenge) {
            mChallengeHintFrame = 0;
        }
    } else {
        if (hasChallenge) {
            mChallengeHintFrame = now;
        }
    }
    cUIText* countText = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32("TextMessageCount"));
    if (countText == 0) {
        return;
    }
    if (numMessages > 0) {
        countText->setVisible(1);
        sprintf(text, "%d", numMessages);
        countText->setAsciiString(text);
    } else {
        countText->setVisible(0);
        countText->setAsciiString(" ");
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatenet", showQualityMeter);
#ifdef SKIP_ASM
// One player's five bars in the lobby's list: the lower the ping, the more. 200, 300, 400 and 500 exactly fall
// between the ranges and get all five.
extern "C" void showQualityMeter(void* screen, int slot, int ping)
{
    if (screen == 0) {
        return;
    }
    tARGB colour(1.0f, 0.22f, 0.54f, 0.1f);
    int numBars = 5;
    char name[32];
    cUIText* bars[5];
    unsigned char i;
    for (i = 0; i < 5; i++) {
        sprintf(name, "quality%d%c", slot + 1, i + 'a');
        cUIText* bar = (cUIText*)((cUIScreen*)screen)->getObjectByHashName(GetHashValue32(name));
        if (bar != 0) {
            bars[i] = bar;
        }
    }
    if (ping > 200 && ping < 300) {
        colour = tARGB(1.0f, 0.22f, 0.54f, 0.1f);
        numBars = 4;
    } else if (ping > 300 && ping < 400) {
        colour = tARGB(1.0f, 0.95f, 0.82f, 0.2f);
        numBars = 3;
    } else if (ping > 400 && ping < 500) {
        colour = tARGB(1.0f, 0.95f, 0.82f, 0.2f);
        numBars = 2;
    } else if (ping > 500) {
        colour = tARGB(1.0f, 0.8f, 0.16f, 0.02f);
        numBars = 1;
    }
    int j;
    for (j = 0; j < 5; j++) {
        cUIText* bar = bars[j];
        if (j < numBars) {
            bar->setVisible(1);
            bar->setColour(colour);
        } else {
            bar->setVisible(0);
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatenet", getNetErrorText__11cFEStateNetPQ26online13NetErrorEvent);
#ifdef SKIP_ASM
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
INCLUDE_ASM("fe/festatenet", showWaitPlayerPopup__11cFEStateNet);
#ifdef SKIP_ASM
void cFEStateNet::showWaitPlayerPopup()
{
    cScreenPopup* popup = createPopup();
    popup->info.meType = ePopupType_NoButton;
    popup->info.mbDeferEventsFlag = 0;
    popup->info.miMiscData = kNetPopup_WaitPlayer;
    popup->info.miLayerOffset = 6;
    popup->info.mtMessage.setID(GetHashValue32("kT_OVRCMNWaitPlayer"));
    popup->info.mbReceivePrev = 0;
    showPopup(popup);
}
#endif

//100%
INCLUDE_ASM("fe/festatenet", showChallengeErrorPopup__11cFEStateNeti);
#ifdef SKIP_ASM
// Found by peak3project (github.com/peak3project/ssx3).
void cFEStateNet::showChallengeErrorPopup(int event)
{
    cScreenPopup* popup = createPopup();
    cPopupInfo* info = &popup->info;
    popup->info.meType = ePopupType_1Option;
    info->setPopupOptionNames2(0, GetHashValue32("kT_BTNOK"));
    popup->info.miMiscData = kNetPopup_ChallengeError;
    popup->info.miLayerOffset = 6;
    popup->info.mbDeferEventsFlag = 0;
    switch (event) {
    case kNetEvent_ChallengeBadVersion:
        info->setPopupMessage2(GetHashValue32("kT_POPUPCMNBadVersion"));
        break;
    case 241:
    case kNetEvent_ChallengeCancelled:
    case kNetEvent_ConnectionLost:
        info->setPopupMessage2(GetHashValue32("kT_POPUPCMNConnectionLost"));
        break;
    case kNetEvent_ChallengeTimeout:
        info->setPopupMessage2(GetHashValue32("kT_POPUPCMNNotEstablish"));
        break;
    case kNetEvent_ChallengeIgnored:
        info->setPopupMessage2(GetHashValue32("kT_POPUPCMNIgnore"));
        break;
    case kNetEvent_ChallengeDeclined:
        info->setPopupMessage2(GetHashValue32("kT_POPUP241DeclineChallenge"));
        break;
    case kNetEvent_ChallengeAborted:
        info->setPopupMessage2(GetHashValue32("kT_POPUPCMNExitedChallenge"));
        break;
    }
    showPopup(popup);
}
#endif

//100%
INCLUDE_ASM("fe/festatenet", showChallengeLostPopup__11cFEStateNeti);
#ifdef SKIP_ASM
// Found by peak3project (github.com/peak3project/ssx3).
void cFEStateNet::showChallengeLostPopup(int event)
{
    cScreenPopup* popup = createPopup();
    cPopupInfo* info = &popup->info;
    popup->info.meType = ePopupType_1Option;
    info->setPopupOptionNames2(0, GetHashValue32("kT_BTNOK"));
    popup->info.miMiscData = kNetPopup_ChallengeLost;
    popup->info.miLayerOffset = 6;
    popup->info.mbDeferEventsFlag = 0;
    switch (event) {
    case 241:
    case 250:
    case kNetEvent_ChallengeCancelled:
    case kNetEvent_ConnectionLost:
        info->setPopupMessage2(GetHashValue32("kT_POPUPCMNConnectionLost"));
        break;
    case kNetEvent_ChallengeTimeout:
        info->setPopupMessage2(GetHashValue32("kT_POPUPCMNNotEstablish"));
        break;
    case kNetEvent_ChallengeAborted:
    case kNetEvent_OpponentCancelledSetup:
        info->setPopupMessage2(GetHashValue32("kT_POPUPCMNExitedChallenge"));
        break;
    }
    showPopup(popup);
}
#endif

//100%
INCLUDE_ASM("fe/festatenet", openUserPopup__11cFEStateNetPCci);
#ifdef SKIP_ASM
void cFEStateNet::openUserPopup(const char* playerName, int fiveOptions)
{
    cScreenPopup* popup = createPopup();
    mUserPopupOpen = 1;
    fillUserPopup(popup, playerName, fiveOptions, 0);
}
#endif

//100%
INCLUDE_ASM("fe/festatenet", refreshUserPopup__11cFEStateNetPCci);
#ifdef SKIP_ASM
void cFEStateNet::refreshUserPopup(const char* playerName, int fiveOptions)
{
    if ((mAttrState & 6) != 0) {
        cScreenPopup* popup = mpPopup;
        if (popup != 0 && mUserPopupOpen != 0) {
            int id = popup->miMiscData;
            if (id != kNetPopup_UserChallenge) {
                if (id != kNetPopup_User) {
                    return;
                }
            }
#if RETAIL_VTABLES
            // the inline getMode reads the mode byte (lbu 0x1D); the bit-field read is one instruction longer
            if ((*(unsigned char*)((char*)popup + 0x1D) & 0x3F) < cUIState::kLOSETRANSITION) {
#else
            if (popup->mAttrBits.mMode < cUIState::kLOSETRANSITION) {
#endif /* RETAIL_VTABLES */
                fillUserPopup(mpPopup, playerName, fiveOptions, popup->getCurrentlySelected());
            }
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatenet", fillUserPopup__11cFEStateNetP12cScreenPopupPCcii);
#ifdef SKIP_ASM
static inline unsigned short* getText(char* name)
{
    cFELocale* locale = SSXApp->FELocale;
    return locale->getStringByHash(GetHashValue32(name));
}

// What can be done with one player: challenge, message, messenger list, block and (with fiveOptions) report.
void cFEStateNet::fillUserPopup(cScreenPopup* popup, const char* playerName, int fiveOptions, int selectedOption)
{
    if (popup == 0) {
        return;
    }
    const char* name = playerName;
    int inSameGame = BuddyMan::getBuddyMan()->isInSameGameByName(name);
    int online = BuddyMan::getBuddyMan()->isOnlineByName(name);
    int option = 0;
    cPopupInfo* info = &popup->info;
    LobbyMan* lobbyMan = LobbyMan_mLobbyMan;
    {
        cBXString opponent(name);
        lobbyMan->mOpponent = opponent;
    }
    popup->info.mtTitle.eType = ePopupStringType_Ascii;
    popup->info.miLayerOffset = 3;
    popup->info.mtTitle.psz = name;
    if (fiveOptions) {
        popup->info.meType = ePopupType_5Option;
        popup->info.miMiscData = kNetPopup_UserChallenge;
        info->clearPopupConfirmation(option);
        if (BuddyMan::getBuddyMan()->hasChallengeFrom(name)) {
            info->setPopupOptionNames2(option, GetHashValue32("kT_TITLEChallengeReceived"));
        } else {
            info->setPopupOptionNames2(option, GetHashValue32("kT_TITLEChallenge"));
        }
        option++;
    } else if (online != 0 && (inSameGame != 0 || BuddyMan::getBuddyMan()->hasChallengeFrom(name))) {
        info->meType = ePopupType_4Option;
        info->clearPopupConfirmation(option);
        if (BuddyMan::getBuddyMan()->hasChallengeFrom(name)) {
            info->setPopupOptionNames2(option, GetHashValue32("kT_TITLEChallengeReceived"));
        } else {
            info->setPopupOptionNames2(option, GetHashValue32("kT_TITLEChallenge"));
        }
        option++;
        info->miMiscData = kNetPopup_UserChallenge;
    } else {
        info->meType = ePopupType_3Option;
        info->miMiscData = kNetPopup_User;
    }
    if (BuddyMan::getBuddyMan()->hasMessageFrom(playerName)) {
        info->clearPopupConfirmation(option);
        info->setPopupOptionNames2(option++, GetHashValue32("kT_POPUP235ReadMessage"));
    } else {
        info->clearPopupConfirmation(option);
        info->setPopupOptionNames2(option++, GetHashValue32("kT_POPUP235SendMessage"));
    }
    if (BuddyMan::getBuddyMan()->isBuddyByName(name)) {
        unsigned short* confirm = mustrStatusLine1;
        sprintf1(confirm, getText("kT_POPUP279ConfirmRemoveMessenger"), name);
        info->setPopupConfirmation1(option, confirm, 0);
        info->setPopupOptionNames2(option, GetHashValue32("kT_POPUP235RemoveMessenger"));
        option++;
    } else {
        unsigned short* confirm = mustrStatusLine1;
        sprintf1(confirm, getText("kT_POPUP279ConfirmAddMessenger"), name);
        info->setPopupConfirmation1(option, confirm, 0);
        info->setPopupOptionNames2(option, GetHashValue32("kT_POPUP235AddMessenger"));
        option++;
    }
    if (BuddyMan::getBuddyMan()->isBlockedByName(name)) {
        unsigned short* confirm = mustrStatusLine2;
        sprintf1(confirm, getText("kT_POPUP235RemoveBlockConfirm"), name);
        info->setPopupConfirmation1(option, confirm, 0);
        info->setPopupOptionNames2(option, GetHashValue32("kT_POPUP235UnblockUser"));
        option++;
    } else {
        unsigned short* confirm = mustrStatusLine2;
        sprintf1(confirm, getText("kT_POPUP235BlockAllConfirm"), name);
        info->setPopupConfirmation1(option, confirm, 0);
        info->setPopupOptionNames2(option, GetHashValue32("kT_POPUP235BlockUser"));
        option++;
    }
    if (fiveOptions) {
        info->clearPopupConfirmation(option);
        info->setPopupOptionNames2(option, GetHashValue32("kT_235ReportAbuse"));
    }
    info->miDefaultOption = selectedOption;
    info->mbCenterOptions = 1;
    showPopup(popup);
}
#endif

//100%
INCLUDE_ASM("fe/festatenet", openPlayerMessages__11cFEStateNetPCcPvi);
#ifdef SKIP_ASM
void cFEStateNet::openPlayerMessages(const char* playerName, void* popup, int event)
{
    cFEStateNet* self = this;
    self->mUserPopupOpen = 0;
    if (BuddyMan::getBuddyMan()->hasMessageFrom(playerName) != 0) {
        cUIState* messages = new ("cFEStateReadMessagePopup", 0x100, 0)
            cFEStateReadMessagePopup(self->mpEngine, self, playerName);
        self->mpScreen->mpState->mpEngine->mStateStack.pushPopup(messages);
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
INCLUDE_ASM("fe/festatenet", toggleBlockPlayer__11cFEStateNetPCcP17eBuddyRosterError);
#ifdef SKIP_ASM
void cFEStateNet::toggleBlockPlayer(const char* playerName, eBuddyRosterError* outError)
{
    mUserPopupOpen = 0;
    BuddyMan::getBuddyMan()->moveToRosterList(playerName, kBuddyList_Blocked, outError);
}
#endif

//100%
INCLUDE_ASM("fe/festatenet", challengePlayer__11cFEStateNetPCcPvii);
#ifdef SKIP_ASM
// Answers the player's challenge if there is one, else sets one up. The user popup that asked for it closes first.
void cFEStateNet::challengePlayer(const char* playerName, void* popup, int event, int fromPopup)
{
    mUserPopupOpen = 0;
    cFEStateNet::onPopupEvent((cUIState*)popup, event);
    if (BuddyMan::getBuddyMan()->hasChallengeFrom(playerName)) {
        cUIState* received = new ("cFEStateChallengeReceivedPopup", 0x100, 0)
            cFEStateChallengeReceivedPopup(mpEngine, this, playerName);
        if (fromPopup) {
            received->miMiscData = kNetPopup_NestedChallenge;
        } else {
            received->miMiscData = kNetPopup_ChallengeReceived;
        }
        mpScreen->mpState->mpEngine->mStateStack.pushPopup(received);
    } else {
        MEM_fill(&cBERules_mRules, 0, 0x20);
        LobbyMan* lobbyMan = LobbyMan_mLobbyMan;
        cFEStateChallengePopup::raceSetup[1] = 4;
        {
            cBXString opponent(playerName);
            lobbyMan->mOpponent = opponent;
        }
        cUIState* challenge = new ("cFEStateChallengePopup", 0x100, 0) cFEStateChallengePopup(mpEngine, this);
        if (fromPopup) {
            challenge->miMiscData = kNetPopup_NestedChallenge;
        } else {
            challenge->miMiscData = kNetPopup_Challenge;
        }
        mpScreen->mpState->mpEngine->mStateStack.pushPopup(challenge);
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatenet", toggleBuddy__11cFEStateNetPCcP17eBuddyRosterError);
#ifdef SKIP_ASM
void cFEStateNet::toggleBuddy(const char* playerName, eBuddyRosterError* outError)
{
    mUserPopupOpen = 0;
    BuddyMan::getBuddyMan()->moveToRosterList(playerName, kBuddyList_Buddies, outError);
}
#endif

//100%
INCLUDE_ASM("fe/festatenet", showMaxBuddiesPopup__11cFEStateNet);
#ifdef SKIP_ASM
void cFEStateNet::showMaxBuddiesPopup()
{
    cScreenPopup* popup = createPopup();
    popup->info.meType = ePopupType_1Option;
    popup->info.setPopupOptionNames2(0, GetHashValue32("kT_BTNOK"));
    int textHash = GetHashValue32("kT_POPUP235MaxBuddiesExceeded");
    popup->info.mtMessage.setID(textHash);
    popup->info.miMiscData = kNetPopup_MaxBuddies;
    popup->info.miLayerOffset = 6;
    showPopup(popup);
}
#endif
