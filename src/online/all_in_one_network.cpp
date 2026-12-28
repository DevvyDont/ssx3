#include "common.h"
// The inline functions whose copies the HEADER_INCLUDE_ASM lines ask for.
#ifdef SKIP_ASM
#pragma implementation "event.h"
#pragma implementation "onlineevent.h"
#endif
#include "libc.h"
#include "online/event.h"
#include "online/onlineevent.h"
#include "online/commchannel.h"
#include "online/dsockchannel.h"
#include "online/privatemessage.h"
#include "online/buddyman.h"
#include "online/lobbyman.h"
#include "online/setupman.h"
#include "bx/bxstring.h"
#include "bx/memnew.h"
#include "bx/memory.h"
#include "ealib/lobbyapi.h"
#include "dirtysock/buddyapi.h"
#include "placementnew.h"
#include "util/cfm_sav.h"
#include "vtable.h"
#include "worldpainter/regiontypes.h"

#ifdef SKIP_ASM
#include "online/eventlist.inl"
#endif

//100%
INCLUDE_ASM("online/all_in_one_network", __sti__all_in_one_network_cpp);
#ifdef SKIP_ASM
struct sHandle_267468 {
    char bank;
    unsigned int index : 24;
    sHandle_267468(int abank, unsigned int aindex) : bank(abank), index(aindex) {}
};

struct sPair_267468 {
    int a;
    int b;
    sPair_267468() { b = 0; a = 0; }
};

CFM_SAV_DECLARE(online)
extern sHandle_267468 D_004A50D8;
extern sPair_267468 kNullNameField_online;
WPR_DECLARE(online)

// The headers' colours and handles, which every unit has a copy of.
extern "C" void __sti__all_in_one_network_cpp(int initialize, int priority)
{
    if (priority == DEFAULT_INIT_PRIORITY && initialize != 0) {
        CFM_SAV_CONSTRUCT(online);
        new (&D_004A50D8) sHandle_267468(-1, 0xFFFFFF);
        new (&kNullNameField_online) sPair_267468();
        WPR_CONSTRUCT(online);
    }
}
#endif

//100%
INCLUDE_ASM("online/all_in_one_network", isChannelOpen__C12cCommChannel);
#ifdef SKIP_ASM
int cCommChannel::isChannelOpen() const
{
    return mChannelOpen;
}
#endif

//100%
INCLUDE_ASM("online/all_in_one_network", setError__12cCommChannel);
#ifdef SKIP_ASM
void cCommChannel::setError()
{
    mError = 1;
}
#endif

//100%
INCLUDE_ASM("online/all_in_one_network", getError__C12cCommChannel);
#ifdef SKIP_ASM
int cCommChannel::getError() const
{
    return (mError);
}
#endif

//100%
INCLUDE_ASM("online/all_in_one_network", disconnect__12cCommChannel);
#ifdef SKIP_ASM
void cCommChannel::disconnect()
{
    channelClose();
}
#endif

//100%
INCLUDE_ASM("online/all_in_one_network", update__12cCommChannel);
#ifdef SKIP_ASM
void cCommChannel::update()
{
}
#endif

//100%
INCLUDE_ASM("online/all_in_one_network", isConnected__C12cCommChannel);
#ifdef SKIP_ASM
bool cCommChannel::isConnected() const
{
    return false;
}
#endif

//100%
INCLUDE_ASM("online/all_in_one_network", getLatency__C12cCommChannel);
#ifdef SKIP_ASM
float cCommChannel::getLatency() const
{
    return 1.0f / 60.0f;
}
#endif

//100%
INCLUDE_ASM("online/all_in_one_network", getChannelType__C12cCommChannel);
#ifdef SKIP_ASM
int cCommChannel::getChannelType() const
{
    return 0;   // the base channel type (cDSockChannel: 1)
}
#endif

//100%
INCLUDE_ASM("online/all_in_one_network", readPacket__12cCommChannelPvi);
#ifdef SKIP_ASM
int cCommChannel::readPacket(void* data, int maxSize)
{
    return 0;   // nothing read
}
#endif

//100%
INCLUDE_ASM("online/all_in_one_network", writePacket__12cCommChannelPCvi);
#ifdef SKIP_ASM
bool cCommChannel::writePacket(const void* data, int size)
{
    return false;
}
#endif

//100%
INCLUDE_ASM("online/all_in_one_network", isConnected__C13cDSockChannel);
#ifdef SKIP_ASM
bool cDSockChannel::isConnected() const
{
    return mState == kState_Connected;
}
#endif

//100%
INCLUDE_ASM("online/all_in_one_network", getChannelType__C13cDSockChannel);
#ifdef SKIP_ASM
int cDSockChannel::getChannelType() const
{
    return 0x1;
}
#endif

HEADER_INCLUDE_ASM("online/all_in_one_network", _$_Q26online5Event);

//100%
INCLUDE_ASM("online/all_in_one_network", clone__CQ26online5Event);
#ifdef SKIP_ASM
online_Event* online::Event::clone() const
{
    return new ("NetEvent", 0x20000000, 0) online_Event(mType);
}
#endif

HEADER_INCLUDE_ASM("online/all_in_one_network", _$_Q26online10ErrorEvent);

//100%
INCLUDE_ASM("online/all_in_one_network", clone__CQ26online10ErrorEvent);
#ifdef SKIP_ASM
online_Event* online::ErrorEvent::clone() const
{
    return new ("NetEvent", 0x20000000, 0) online_ErrorEvent(mError);
}
#endif

HEADER_INCLUDE_ASM("online/all_in_one_network", _$_Q26online15BuddyErrorEvent);

//100%
INCLUDE_ASM("online/all_in_one_network", clone__CQ26online15BuddyErrorEvent);
#ifdef SKIP_ASM
// Retail bug: the copy is an ErrorEvent, so its type is no longer kNetEvent_BuddyError.
online_Event* online::BuddyErrorEvent::clone() const
{
    return new ("NetEvent", 0x20000000, 0) online_ErrorEvent(mError);
}
#endif

HEADER_INCLUDE_ASM("online/all_in_one_network", _$_Q26online13NetErrorEvent);

//100%
INCLUDE_ASM("online/all_in_one_network", clone__CQ26online13NetErrorEvent);
#ifdef SKIP_ASM
online_Event* online::NetErrorEvent::clone() const
{
    return new ("NetEvent", 0x20000000, 0) online_NetErrorEvent(mError);
}
#endif

HEADER_INCLUDE_ASM("online/all_in_one_network", _$_Q26online9ChatEvent);

//100%
INCLUDE_ASM("online/all_in_one_network", clone__CQ26online9ChatEvent);
#ifdef SKIP_ASM
online_Event* online::ChatEvent::clone() const
{
    return new ("ChatEvent", 0x20000000, 0) online_ChatEvent(mSender, mText);
}
#endif

HEADER_INCLUDE_ASM("online/all_in_one_network", _$_Q26online9NewsEvent);

//100%
INCLUDE_ASM("online/all_in_one_network", clone__CQ26online9NewsEvent);
#ifdef SKIP_ASM
online_Event* online::NewsEvent::clone() const
{
    return new ("NetEvent", 0x20000000, 0) online_NewsEvent(mText.Str);
}
#endif

HEADER_INCLUDE_ASM("online/all_in_one_network", _$_Q26online17AcctTooYoungEvent);

//100%
INCLUDE_ASM("online/all_in_one_network", clone__CQ26online17AcctTooYoungEvent);
#ifdef SKIP_ASM
online_Event* online::AcctTooYoungEvent::clone() const
{
    return new ("NetEvent", 0x20000000, 0) online_AcctTooYoungEvent(mAge);
}
#endif

HEADER_INCLUDE_ASM("online/all_in_one_network", _$_Q26online15AcctLockedEvent);

//100%
INCLUDE_ASM("online/all_in_one_network", clone__CQ26online15AcctLockedEvent);
#ifdef SKIP_ASM
online_Event* online::AcctLockedEvent::clone() const
{
    return new ("NetEvent", 0x20000000, 0) online_AcctLockedEvent(mDate.Str, mIntro.Str);
}
#endif

HEADER_INCLUDE_ASM("online/all_in_one_network", _$_Q26online15ServerDownEvent);

//100%
INCLUDE_ASM("online/all_in_one_network", clone__CQ26online15ServerDownEvent);
#ifdef SKIP_ASM
online_Event* online::ServerDownEvent::clone() const
{
    return new ("NetEvent", 0x20000000, 0) online_ServerDownEvent(mText.Str);
}
#endif

HEADER_INCLUDE_ASM("online/all_in_one_network", _$_Q26online15FindPlayerEvent);

//100%
INCLUDE_ASM("online/all_in_one_network", clone__CQ26online15FindPlayerEvent);
#ifdef SKIP_ASM
online_Event* online::FindPlayerEvent::clone() const
{
    online_FindPlayerEvent* copy =
        new ("NetEvent", 0x20000000, 0) online_FindPlayerEvent(mName.Str, mRoom.Str, mOnline, mAddr);
    copy->mStats = mStats;
    return copy;
}
#endif

HEADER_INCLUDE_ASM("online/all_in_one_network", _$_Q26online9PingEvent);

//100%
INCLUDE_ASM("online/all_in_one_network", clone__CQ26online9PingEvent);
#ifdef SKIP_ASM
online_Event* online::PingEvent::clone() const
{
    return new ("NetEvent", 0x20000000, 0) online_PingEvent(mName.Str, mPing);
}
#endif

HEADER_INCLUDE_ASM("online/all_in_one_network", _$_Q26online13SetupRowEvent);

//100%
INCLUDE_ASM("online/all_in_one_network", clone__CQ26online13SetupRowEvent);
#ifdef SKIP_ASM
online_Event* online::SetupRowEvent::clone() const
{
    return new ("NetEvent", 0x20000000, 0) online_SetupRowEvent(mFlag, mRow);
}
#endif

HEADER_INCLUDE_ASM("online/all_in_one_network", _$_Q26online14SetupRuleEvent);

//100%
INCLUDE_ASM("online/all_in_one_network", clone__CQ26online14SetupRuleEvent);
#ifdef SKIP_ASM
online_Event* online::SetupRuleEvent::clone() const
{
    return new ("NetEvent", 0x20000000, 0) online_SetupRuleEvent(mFlag, mRuleSlot, mRuleValue);
}
#endif

HEADER_INCLUDE_ASM("online/all_in_one_network", _$_Q26online15PlayerInfoEvent);

//100%
INCLUDE_ASM("online/all_in_one_network", clone__CQ26online15PlayerInfoEvent);
#ifdef SKIP_ASM
online_Event* online::PlayerInfoEvent::clone() const
{
    online_PlayerInfoEvent* copy =
        new ("NetEvent", 0x20000000, 0) online_PlayerInfoEvent(mTagM, mTagN, mTagA, mTagP, mTagF);
    copy->mStats = mStats;
    return copy;
}
#endif

//100%
INCLUDE_ASM("online/all_in_one_network", __13tLobbyAccount);
#ifdef SKIP_ASM
tLobbyAccount::tLobbyAccount()
{
}
#endif

//100%
INCLUDE_ASM("online/all_in_one_network", cPrivateMessage__cPrivateMessage1);
#ifdef SKIP_ASM
extern "C" void cPrivateMessage__cPrivateMessage1(cPrivateMessage* self, int flags)
{
#if RETAIL_VTABLES
    VPTR_OF(cPrivateMessage, self) = (void**)cPrivateMessage_vtbl;
    self->mDate.~cBXString();
    self->mText.~cBXString();
    self->mSender.~cBXString();
#else
    self->cPrivateMessage::~cPrivateMessage();
#endif /* RETAIL_VTABLES */
    if (flags & 1)
    {
        operator_delete((int*)self);
    }
}
#endif

//100%
INCLUDE_ASM("online/all_in_one_network", _$_11cChallenger);
#ifdef SKIP_ASM
cChallenger::~cChallenger()
{
}
#endif

//100%
INCLUDE_ASM("online/all_in_one_network", _$_8BuddyMan);
#ifdef SKIP_ASM
// Found by peak3project (github.com/peak3project/ssx3).
BuddyMan::~BuddyMan()
{
}
#endif

//100%
INCLUDE_ASM("online/all_in_one_network", func_00268A80);
#ifdef SKIP_ASM
extern "C" int func_00268A80(int *wordPtr) {
    return *wordPtr;
}
#endif

//100%
INCLUDE_ASM("online/all_in_one_network", func_00268A88);
#ifdef SKIP_ASM
extern "C" int func_00268A88(int *wordPtr) {
    return *wordPtr;
}
#endif

// The LobbyApi and BuddyApi callbacks: each hands its message to a method of the manager registered with it. EA made
// them from two templates, LobbyFunctor and BuddyFunctor, with the method as the parameter.

//100%
INCLUDE_ASM("online/all_in_one_network", LobbyFunctor_onroomlistupdate_invoke__8LobbyManP12LobbyApiRefTP12LobbyApiMsgTPv);
#ifdef SKIP_ASM
void LobbyMan::LobbyFunctor_onroomlistupdate_invoke(LobbyApiRefT*, LobbyApiMsgT* msg, void* lobbyMan)
{
    (((LobbyMan*)lobbyMan)->*(&LobbyMan::onroomlistupdate))(msg);
}
#endif

//100%
INCLUDE_ASM("online/all_in_one_network", LobbyFunctor_onuserlistupdate_invoke__8LobbyManP12LobbyApiRefTP12LobbyApiMsgTPv);
#ifdef SKIP_ASM
void LobbyMan::LobbyFunctor_onuserlistupdate_invoke(LobbyApiRefT*, LobbyApiMsgT* msg, void* lobbyMan)
{
    (((LobbyMan*)lobbyMan)->*(&LobbyMan::onuserlistupdate))(msg);
}
#endif

//100%
INCLUDE_ASM("online/all_in_one_network", LobbyFunctor_onranklistupdate_invoke__8LobbyManP12LobbyApiRefTP12LobbyApiMsgTPv);
#ifdef SKIP_ASM
void LobbyMan::LobbyFunctor_onranklistupdate_invoke(LobbyApiRefT*, LobbyApiMsgT* msg, void* lobbyMan)
{
    (((LobbyMan*)lobbyMan)->*(&LobbyMan::onranklistupdate))(msg);
}
#endif

//100%
INCLUDE_ASM("online/all_in_one_network", LobbyFunctor_onincomingmsg_invoke__8LobbyManP12LobbyApiRefTP12LobbyApiMsgTPv);
#ifdef SKIP_ASM
void LobbyMan::LobbyFunctor_onincomingmsg_invoke(LobbyApiRefT*, LobbyApiMsgT* msg, void* lobbyMan)
{
    (((LobbyMan*)lobbyMan)->*(&LobbyMan::onincomingmsg))(msg);
}
#endif

//100%
INCLUDE_ASM("online/all_in_one_network", LobbyFunctor_onchatmsg_invoke__8LobbyManP12LobbyApiRefTP12LobbyApiMsgTPv);
#ifdef SKIP_ASM
void LobbyMan::LobbyFunctor_onchatmsg_invoke(LobbyApiRefT*, LobbyApiMsgT* msg, void* lobbyMan)
{
    (((LobbyMan*)lobbyMan)->*(&LobbyMan::onchatmsg))(msg);
}
#endif

//100%
INCLUDE_ASM("online/all_in_one_network", LobbyFunctor_onconnectionmsg_invoke__8LobbyManP12LobbyApiRefTP12LobbyApiMsgTPv);
#ifdef SKIP_ASM
void LobbyMan::LobbyFunctor_onconnectionmsg_invoke(LobbyApiRefT*, LobbyApiMsgT* msg, void* lobbyMan)
{
    (((LobbyMan*)lobbyMan)->*(&LobbyMan::onconnectionmsg))(msg);
}
#endif

//100%
INCLUDE_ASM("online/all_in_one_network", LobbyFunctor_onplaymsg_invoke__8LobbyManP12LobbyApiRefTP12LobbyApiMsgTPv);
#ifdef SKIP_ASM
void LobbyMan::LobbyFunctor_onplaymsg_invoke(LobbyApiRefT*, LobbyApiMsgT* msg, void* lobbyMan)
{
    (((LobbyMan*)lobbyMan)->*(&LobbyMan::onplaymsg))(msg);
}
#endif

//100%
INCLUDE_ASM("online/all_in_one_network", LobbyFunctor_onlobbyconnect_invoke__8LobbyManP12LobbyApiRefTP12LobbyApiMsgTPv);
#ifdef SKIP_ASM
void LobbyMan::LobbyFunctor_onlobbyconnect_invoke(LobbyApiRefT*, LobbyApiMsgT* msg, void* lobbyMan)
{
    (((LobbyMan*)lobbyMan)->*(&LobbyMan::onlobbyconnect))(msg);
}
#endif

//100%
INCLUDE_ASM("online/all_in_one_network", LobbyFunctor_onaccountcreated_invoke__8LobbyManP12LobbyApiRefTP12LobbyApiMsgTPv);
#ifdef SKIP_ASM
void LobbyMan::LobbyFunctor_onaccountcreated_invoke(LobbyApiRefT*, LobbyApiMsgT* msg, void* lobbyMan)
{
    (((LobbyMan*)lobbyMan)->*(&LobbyMan::onaccountcreated))(msg);
}
#endif

//100%
INCLUDE_ASM("online/all_in_one_network", LobbyFunctor_onaccountedited_invoke__8LobbyManP12LobbyApiRefTP12LobbyApiMsgTPv);
#ifdef SKIP_ASM
void LobbyMan::LobbyFunctor_onaccountedited_invoke(LobbyApiRefT*, LobbyApiMsgT* msg, void* lobbyMan)
{
    (((LobbyMan*)lobbyMan)->*(&LobbyMan::onaccountedited))(msg);
}
#endif

//100%
INCLUDE_ASM("online/all_in_one_network", LobbyFunctor_onlostaccountrequestsent_invoke__8LobbyManP12LobbyApiRefTP12LobbyApiMsgTPv);
#ifdef SKIP_ASM
void LobbyMan::LobbyFunctor_onlostaccountrequestsent_invoke(LobbyApiRefT*, LobbyApiMsgT* msg, void* lobbyMan)
{
    (((LobbyMan*)lobbyMan)->*(&LobbyMan::onlostaccountrequestsent))(msg);
}
#endif

//100%
INCLUDE_ASM("online/all_in_one_network", LobbyFunctor_onlostpasswordrequestsent_invoke__8LobbyManP12LobbyApiRefTP12LobbyApiMsgTPv);
#ifdef SKIP_ASM
void LobbyMan::LobbyFunctor_onlostpasswordrequestsent_invoke(LobbyApiRefT*, LobbyApiMsgT* msg, void* lobbyMan)
{
    (((LobbyMan*)lobbyMan)->*(&LobbyMan::onlostpasswordrequestsent))(msg);
}
#endif

//100%
INCLUDE_ASM("online/all_in_one_network", LobbyFunctor_onauthentication_invoke__8LobbyManP12LobbyApiRefTP12LobbyApiMsgTPv);
#ifdef SKIP_ASM
void LobbyMan::LobbyFunctor_onauthentication_invoke(LobbyApiRefT*, LobbyApiMsgT* msg, void* lobbyMan)
{
    (((LobbyMan*)lobbyMan)->*(&LobbyMan::onauthentication))(msg);
}
#endif

//100%
INCLUDE_ASM("online/all_in_one_network", LobbyFunctor_onpersonaselected_invoke__8LobbyManP12LobbyApiRefTP12LobbyApiMsgTPv);
#ifdef SKIP_ASM
void LobbyMan::LobbyFunctor_onpersonaselected_invoke(LobbyApiRefT*, LobbyApiMsgT* msg, void* lobbyMan)
{
    (((LobbyMan*)lobbyMan)->*(&LobbyMan::onpersonaselected))(msg);
}
#endif

//100%
INCLUDE_ASM("online/all_in_one_network", LobbyFunctor_handleStatsReply_invoke__8LobbyManP12LobbyApiRefTP12LobbyApiMsgTPv);
#ifdef SKIP_ASM
void LobbyMan::LobbyFunctor_handleStatsReply_invoke(LobbyApiRefT*, LobbyApiMsgT* msg, void* lobbyMan)
{
    (((LobbyMan*)lobbyMan)->*(&LobbyMan::handleStatsReply))(msg);
}
#endif

//100%
INCLUDE_ASM("online/all_in_one_network", LobbyFunctor_onpersonacreated_invoke__8LobbyManP12LobbyApiRefTP12LobbyApiMsgTPv);
#ifdef SKIP_ASM
void LobbyMan::LobbyFunctor_onpersonacreated_invoke(LobbyApiRefT*, LobbyApiMsgT* msg, void* lobbyMan)
{
    (((LobbyMan*)lobbyMan)->*(&LobbyMan::onpersonacreated))(msg);
}
#endif

//100%
INCLUDE_ASM("online/all_in_one_network", LobbyFunctor_onpersonadeleted_invoke__8LobbyManP12LobbyApiRefTP12LobbyApiMsgTPv);
#ifdef SKIP_ASM
void LobbyMan::LobbyFunctor_onpersonadeleted_invoke(LobbyApiRefT*, LobbyApiMsgT* msg, void* lobbyMan)
{
    (((LobbyMan*)lobbyMan)->*(&LobbyMan::onpersonadeleted))(msg);
}
#endif

//100%
INCLUDE_ASM("online/all_in_one_network", LobbyFunctor_onroomselected_invoke__8LobbyManP12LobbyApiRefTP12LobbyApiMsgTPv);
#ifdef SKIP_ASM
void LobbyMan::LobbyFunctor_onroomselected_invoke(LobbyApiRefT*, LobbyApiMsgT* msg, void* lobbyMan)
{
    (((LobbyMan*)lobbyMan)->*(&LobbyMan::onroomselected))(msg);
}
#endif

//100%
INCLUDE_ASM("online/all_in_one_network", LobbyFunctor_onRoomCreated_invoke__8LobbyManP12LobbyApiRefTP12LobbyApiMsgTPv);
#ifdef SKIP_ASM
void LobbyMan::LobbyFunctor_onRoomCreated_invoke(LobbyApiRefT*, LobbyApiMsgT* msg, void* lobbyMan)
{
    (((LobbyMan*)lobbyMan)->*(&LobbyMan::onRoomCreated))(msg);
}
#endif

//100%
INCLUDE_ASM("online/all_in_one_network", LobbyFunctor_onPingReceived_invoke__8LobbyManP12LobbyApiRefTP12LobbyApiMsgTPv);
#ifdef SKIP_ASM
void LobbyMan::LobbyFunctor_onPingReceived_invoke(LobbyApiRefT*, LobbyApiMsgT* msg, void* lobbyMan)
{
    (((LobbyMan*)lobbyMan)->*(&LobbyMan::onPingReceived))(msg);
}
#endif

//100%
INCLUDE_ASM("online/all_in_one_network", LobbyFunctor_onAbuseReportReceived_invoke__8LobbyManP12LobbyApiRefTP12LobbyApiMsgTPv);
#ifdef SKIP_ASM
void LobbyMan::LobbyFunctor_onAbuseReportReceived_invoke(LobbyApiRefT*, LobbyApiMsgT* msg, void* lobbyMan)
{
    (((LobbyMan*)lobbyMan)->*(&LobbyMan::onAbuseReportReceived))(msg);
}
#endif

//100%
INCLUDE_ASM("online/all_in_one_network", LobbyFunctor_onNewsRetrieved_invoke__8LobbyManP12LobbyApiRefTP12LobbyApiMsgTPv);
#ifdef SKIP_ASM
void LobbyMan::LobbyFunctor_onNewsRetrieved_invoke(LobbyApiRefT*, LobbyApiMsgT* msg, void* lobbyMan)
{
    (((LobbyMan*)lobbyMan)->*(&LobbyMan::onNewsRetrieved))(msg);
}
#endif

//100%
INCLUDE_ASM("online/all_in_one_network", LobbyFunctor_onRanklistRetrieved_invoke__8LobbyManP12LobbyApiRefTP12LobbyApiMsgTPv);
#ifdef SKIP_ASM
void LobbyMan::LobbyFunctor_onRanklistRetrieved_invoke(LobbyApiRefT*, LobbyApiMsgT* msg, void* lobbyMan)
{
    (((LobbyMan*)lobbyMan)->*(&LobbyMan::onRanklistRetrieved))(msg);
}
#endif

//100%
INCLUDE_ASM("online/all_in_one_network", LobbyFunctor_onPlayerFound_invoke__8LobbyManP12LobbyApiRefTP12LobbyApiMsgTPv);
#ifdef SKIP_ASM
void LobbyMan::LobbyFunctor_onPlayerFound_invoke(LobbyApiRefT*, LobbyApiMsgT* msg, void* lobbyMan)
{
    (((LobbyMan*)lobbyMan)->*(&LobbyMan::onPlayerFound))(msg);
}
#endif

//100%
INCLUDE_ASM("online/all_in_one_network", LobbyFunctor_handlePlayerInfoReply_invoke__8LobbyManP12LobbyApiRefTP12LobbyApiMsgTPv);
#ifdef SKIP_ASM
void LobbyMan::LobbyFunctor_handlePlayerInfoReply_invoke(LobbyApiRefT*, LobbyApiMsgT* msg, void* lobbyMan)
{
    (((LobbyMan*)lobbyMan)->*(&LobbyMan::handlePlayerInfoReply))(msg);
}
#endif

//100%
INCLUDE_ASM("online/all_in_one_network", LobbyFunctor_onQuickMatchResponse_invoke__8LobbyManP12LobbyApiRefTP12LobbyApiMsgTPv);
#ifdef SKIP_ASM
void LobbyMan::LobbyFunctor_onQuickMatchResponse_invoke(LobbyApiRefT*, LobbyApiMsgT* msg, void* lobbyMan)
{
    (((LobbyMan*)lobbyMan)->*(&LobbyMan::onQuickMatchResponse))(msg);
}
#endif

//100%
INCLUDE_ASM("online/all_in_one_network", LobbyFunctor_onchallengeresponse_invoke__8LobbyManP12LobbyApiRefTP12LobbyApiMsgTPv);
#ifdef SKIP_ASM
void LobbyMan::LobbyFunctor_onchallengeresponse_invoke(LobbyApiRefT*, LobbyApiMsgT* msg, void* lobbyMan)
{
    (((LobbyMan*)lobbyMan)->*(&LobbyMan::onchallengeresponse))(msg);
}
#endif

//100%
INCLUDE_ASM("online/all_in_one_network", LobbyFunctor_onmessagesent_invoke__8LobbyManP12LobbyApiRefTP12LobbyApiMsgTPv);
#ifdef SKIP_ASM
void LobbyMan::LobbyFunctor_onmessagesent_invoke(LobbyApiRefT*, LobbyApiMsgT* msg, void* lobbyMan)
{
    (((LobbyMan*)lobbyMan)->*(&LobbyMan::onmessagesent))(msg);
}
#endif

//100%
INCLUDE_ASM("online/all_in_one_network", LobbyFunctor_onresultsreportresponse_invoke__8LobbyManP12LobbyApiRefTP12LobbyApiMsgTPv);
#ifdef SKIP_ASM
void LobbyMan::LobbyFunctor_onresultsreportresponse_invoke(LobbyApiRefT*, LobbyApiMsgT* msg, void* lobbyMan)
{
    (((LobbyMan*)lobbyMan)->*(&LobbyMan::onresultsreportresponse))(msg);
}
#endif

//100%
INCLUDE_ASM("online/all_in_one_network", BuddyFunctor_onconnect_invoke__8BuddyManP12BuddyApiRefTP12BuddyApiMsgTPv);
#ifdef SKIP_ASM
void BuddyMan::BuddyFunctor_onconnect_invoke(BuddyApiRefT*, BuddyApiMsgT* msg, void* buddyMan)
{
    (((BuddyMan*)buddyMan)->*(&BuddyMan::onconnect))(msg);
}
#endif

//100%
INCLUDE_ASM("online/all_in_one_network", BuddyFunctor_onReceiveMessage_invoke__8BuddyManP12BuddyApiRefTP12BuddyApiMsgTPv);
#ifdef SKIP_ASM
void BuddyMan::BuddyFunctor_onReceiveMessage_invoke(BuddyApiRefT*, BuddyApiMsgT* msg, void* buddyMan)
{
    (((BuddyMan*)buddyMan)->*(&BuddyMan::onReceiveMessage))(msg);
}
#endif

//100%
INCLUDE_ASM("online/all_in_one_network", BuddyFunctor_onrosterupdate_invoke__8BuddyManP12BuddyApiRefTP12BuddyApiMsgTPv);
#ifdef SKIP_ASM
void BuddyMan::BuddyFunctor_onrosterupdate_invoke(BuddyApiRefT*, BuddyApiMsgT* msg, void* buddyMan)
{
    (((BuddyMan*)buddyMan)->*(&BuddyMan::onrosterupdate))(msg);
}
#endif

//100%
INCLUDE_ASM("online/all_in_one_network", BuddyFunctor_onBuddyDelete_invoke__8BuddyManP12BuddyApiRefTP12BuddyApiMsgTPv);
#ifdef SKIP_ASM
void BuddyMan::BuddyFunctor_onBuddyDelete_invoke(BuddyApiRefT*, BuddyApiMsgT* msg, void* buddyMan)
{
    (((BuddyMan*)buddyMan)->*(&BuddyMan::onBuddyDelete))(msg);
}
#endif

//100%
INCLUDE_ASM("online/all_in_one_network", BuddyFunctor_onBuddyAdd_invoke__8BuddyManP12BuddyApiRefTP12BuddyApiMsgTPv);
#ifdef SKIP_ASM
void BuddyMan::BuddyFunctor_onBuddyAdd_invoke(BuddyApiRefT*, BuddyApiMsgT* msg, void* buddyMan)
{
    (((BuddyMan*)buddyMan)->*(&BuddyMan::onBuddyAdd))(msg);
}
#endif

//100%
INCLUDE_ASM("online/all_in_one_network", BuddyFunctor_onBuddySend_invoke__8BuddyManP12BuddyApiRefTP12BuddyApiMsgTPv);
#ifdef SKIP_ASM
void BuddyMan::BuddyFunctor_onBuddySend_invoke(BuddyApiRefT*, BuddyApiMsgT* msg, void* buddyMan)
{
    (((BuddyMan*)buddyMan)->*(&BuddyMan::onBuddySend))(msg);
}
#endif

// The setup manager's messages from the opponent (cSetupMan::update).

//100%
INCLUDE_ASM("online/all_in_one_network", handleCharPickEcho__9cSetupManii);
#ifdef SKIP_ASM
void cSetupMan::handleCharPickEcho(int rider, int hostState)
{
    int event = kNetEvent_OpponentCharacter;
    mState = hostState;
    applyMyCharacter(rider);
    LobbyMan_mLobbyMan->postEvent(event);
}
#endif

//100%
INCLUDE_ASM("online/all_in_one_network", handleCharConfirmEcho__9cSetupManii);
#ifdef SKIP_ASM
void cSetupMan::handleCharConfirmEcho(int rider, int hostState)
{
    int event = kNetEvent_HostCharacterConfirmed;
    mState = hostState;
    applyMyCharacter(rider);
    LobbyMan_mLobbyMan->postEvent(event);
}
#endif

//100%
INCLUDE_ASM("online/all_in_one_network", handleWithdrawEcho__9cSetupMani);
#ifdef SKIP_ASM
void cSetupMan::handleWithdrawEcho(int hostState)
{
    int event = kNetEvent_CharacterWithdrawn;
    mState = hostState;
    LobbyMan_mLobbyMan->postEvent(event);
}
#endif

//100%
INCLUDE_ASM("online/all_in_one_network", handleHostCharPick__9cSetupManiiPCUc);
#ifdef SKIP_ASM
void cSetupMan::handleHostCharPick(int rider, int hostState, const unsigned char* attributes)
{
    int event = kNetEvent_OpponentCharacter;
    mState = hostState;
    applyOpponentCharacter(rider, attributes);
    LobbyMan_mLobbyMan->postEvent(event);
}
#endif

//100%
INCLUDE_ASM("online/all_in_one_network", handleHostCharConfirm__9cSetupManii);
#ifdef SKIP_ASM
void cSetupMan::handleHostCharConfirm(int rider, int hostState)
{
    int event = kNetEvent_ClientCharacterConfirmed;
    mState = hostState;
    applyOpponentCharacter(rider, 0);
    LobbyMan_mLobbyMan->postEvent(event);
}
#endif

//100%
INCLUDE_ASM("online/all_in_one_network", handleHostWithdraw__9cSetupMani);
#ifdef SKIP_ASM
void cSetupMan::handleHostWithdraw(int hostState)
{
    int event = kNetEvent_CharacterWithdrawn;
    mState = hostState;
    LobbyMan_mLobbyMan->postEvent(event);
}
#endif

//100%
INCLUDE_ASM("online/all_in_one_network", handleClientBragRow__9cSetupMani);
#ifdef SKIP_ASM
void cSetupMan::handleClientBragRow(int row)
{
    LobbyMan_mLobbyMan->mEventList.push_back(new ("cSetupMan_Update", 0x20000000, 0) online_SetupRowEvent(1, row));
}
#endif

//100%
INCLUDE_ASM("online/all_in_one_network", handleClientBragRule__9cSetupManii);
#ifdef SKIP_ASM
void cSetupMan::handleClientBragRule(int ruleSlot, int value)
{
    LobbyMan_mLobbyMan->mEventList.push_back(
        new ("cSetupMan_Update", 0x20000000, 0) online_SetupRuleEvent(1, ruleSlot, value));
}
#endif

//100%
INCLUDE_ASM("online/all_in_one_network", handleClientBragLock__9cSetupMan);
#ifdef SKIP_ASM
void cSetupMan::handleClientBragLock()
{
    switch (mState) {
    case kState_RulesOpening:
    case kState_Rules:
        mState = kState_ClientLocked;
        break;
    case kState_HostLocked:
        mState = kState_BothLocked;
        break;
    }
    sendCharacterMessage(kSetupMsg_ClientLock, mState, 0);
    LobbyMan_mLobbyMan->mEventList.push_back(new ("cSetupMan_Update", 0x20000000, 0) online_SetupLockEvent(1));
}
#endif

//100%
INCLUDE_ASM("online/all_in_one_network", handleClientBragUnlock__9cSetupMan);
#ifdef SKIP_ASM
// Retail bug: the answer is the host's unlock, not the client's, so the client shows the host's panel unlocked.
void cSetupMan::handleClientBragUnlock()
{
    if (mState == kState_ClientLocked) {
        mState = kState_Rules;
    }
    sendCharacterMessage(kSetupMsg_HostUnlock, mState, 0);
    LobbyMan_mLobbyMan->mEventList.push_back(new ("cSetupMan_Update", 0x20000000, 0) online_SetupUnlockEvent(1));
}
#endif

//100%
INCLUDE_ASM("online/all_in_one_network", handleHostBragRow__9cSetupMani);
#ifdef SKIP_ASM
void cSetupMan::handleHostBragRow(int row)
{
    LobbyMan_mLobbyMan->mEventList.push_back(new ("cSetupMan_Update", 0x20000000, 0) online_SetupRowEvent(1, row));
}
#endif

//100%
INCLUDE_ASM("online/all_in_one_network", handleBragRowMessage__9cSetupMani);
#ifdef SKIP_ASM
void cSetupMan::handleBragRowMessage(int row)
{
    LobbyMan_mLobbyMan->mEventList.push_back(new ("cSetupMan_Update", 0x20000000, 0) online_SetupRowEvent(0, row));
}
#endif

//100%
INCLUDE_ASM("online/all_in_one_network", handleHostBragRule__9cSetupManii);
#ifdef SKIP_ASM
void cSetupMan::handleHostBragRule(int ruleSlot, int value)
{
    LobbyMan_mLobbyMan->mEventList.push_back(
        new ("cSetupMan_Update", 0x20000000, 0) online_SetupRuleEvent(1, ruleSlot, value));
}
#endif

//100%
INCLUDE_ASM("online/all_in_one_network", handleBragRuleMessage__9cSetupManii);
#ifdef SKIP_ASM
void cSetupMan::handleBragRuleMessage(int ruleSlot, int value)
{
    LobbyMan_mLobbyMan->mEventList.push_back(
        new ("cSetupMan_Update", 0x20000000, 0) online_SetupRuleEvent(0, ruleSlot, value));
}
#endif

//100%
INCLUDE_ASM("online/all_in_one_network", handleHostBragLock__9cSetupMani);
#ifdef SKIP_ASM
void cSetupMan::handleHostBragLock(int hostState)
{
    mState = hostState;
    LobbyMan_mLobbyMan->mEventList.push_back(new ("cSetupMan_Update", 0x20000000, 0) online_SetupLockEvent(1));
}
#endif

//100%
INCLUDE_ASM("online/all_in_one_network", handleBragLockAnswer__9cSetupMani);
#ifdef SKIP_ASM
void cSetupMan::handleBragLockAnswer(int hostState)
{
    mState = hostState;
    LobbyMan_mLobbyMan->mEventList.push_back(new ("cSetupMan_Update", 0x20000000, 0) online_SetupLockEvent(0));
}
#endif

//100%
INCLUDE_ASM("online/all_in_one_network", handleHostBragUnlock__9cSetupMani);
#ifdef SKIP_ASM
void cSetupMan::handleHostBragUnlock(int hostState)
{
    mState = hostState;
    LobbyMan_mLobbyMan->mEventList.push_back(new ("cSetupMan_Update", 0x20000000, 0) online_SetupUnlockEvent(1));
}
#endif

//100%
INCLUDE_ASM("online/all_in_one_network", handleBragUnlockMessage__9cSetupMani);
#ifdef SKIP_ASM
void cSetupMan::handleBragUnlockMessage(int hostState)
{
    mState = hostState;
    LobbyMan_mLobbyMan->mEventList.push_back(new ("cSetupMan_Update", 0x20000000, 0) online_SetupUnlockEvent(0));
}
#endif

//100%
INCLUDE_ASM("online/all_in_one_network", _$_Q26online14SetupLockEvent);
#ifdef SKIP_ASM
#ifndef HOST
// g++'s implicit destructors of the two events. In retail's unit ~Event had been put out by then, so they call it.
extern "C" void _$_Q26online5Event(online_Event* self, int flags);

extern "C" void _$_Q26online14SetupLockEvent(online_SetupLockEvent* self, int flags)
{
    _$_Q26online5Event(self, flags);
}
#endif // HOST
#endif

//100%
INCLUDE_ASM("online/all_in_one_network", clone__CQ26online14SetupLockEvent);
#ifdef SKIP_ASM
online_Event* online::SetupLockEvent::clone() const
{
    return new ("NetEvent", 0x20000000, 0) online_SetupLockEvent(mFlag);
}
#endif

//100%
INCLUDE_ASM("online/all_in_one_network", _$_Q26online16SetupUnlockEvent);
#ifdef SKIP_ASM
#ifndef HOST
extern "C" void _$_Q26online16SetupUnlockEvent(online_SetupUnlockEvent* self, int flags)
{
    _$_Q26online5Event(self, flags);
}
#endif // HOST
#endif

//100%
INCLUDE_ASM("online/all_in_one_network", clone__CQ26online16SetupUnlockEvent);
#ifdef SKIP_ASM
online_Event* online::SetupUnlockEvent::clone() const
{
    return new ("NetEvent", 0x20000000, 0) online_SetupUnlockEvent(mFlag);
}
#endif

//100%
INCLUDE_ASM("online/all_in_one_network", func_00269EA0__FPv);
#ifdef SKIP_ASM
void func_00269EA0(void* self)
{
    __sti__all_in_one_network_cpp(1, 0xffff);
}
#endif
