#include "common.h"
#include "online/privatemessage.h"
#include "util/bxps2memcard.h"
#include "seg/buddyapi.h"
#include "ealib/lobbyapi.h"
#include "bx/bxstring.h"
#include "vtable.h"
#include "be/beintoption.h"
#include "online/commchannel.h"
#include "online/onlineevent.h"
#include "online/setupman.h"
#include "online/connman.h"
#include "online/buddyman.h"
#include "online/lobbyman.h"
#include "be/beintnewrace.h"
#include "be/beintnetwork.h"
#include "online/dsockchannel.h"
#include "main/ssxapp.h"
#include "main/loadscreens.h"
#include "placementnew.h"
#include "util/cfm_sav.h"
#include "worldpainter/regiontypes.h"
#include "be/beintstat.h"
#include "bx/bxstringctor.h"
#include "bx/memnew.h"
#include "bx/memory.h"
#include "dirtysock/tagsunk.h"
#include "fe/debugfe.h"
#include "fe/fereal.h"
#include "fe/ovstate.h"
#include "ai/rider.h"
#include "path/trackpath.h"
#include "path/aipath.h"
#include "path/pathsys.h"

#ifdef SKIP_ASM
extern void* online_Event_vtbl[];
void* operator new(unsigned int size, const char* tag, unsigned int flags, int d) __asm__("cMemMan_alloc");
#endif

//100%
INCLUDE_ASM("online/all_in_one_network", __sti__all_in_one_network_cpp);
#ifdef SKIP_ASM
// Static data of this unit: the 56-entry colour table (the same table is built in
// camera/race/directionchasealgo func_00177650 and animation/all_in_one_animation func_003150F8)
// and the handle constants (bank, 24-bit index) D_004A50D8..kWPR_Danger_online.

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

/**
 * Constructs the unit's static constants: 56 colours and 16 handle words.
 *
 * Runs only for @p initialize non-zero and @p priority 0xFFFF (func_00269EA0 passes 1, 0xFFFF). The colours
 * (cfm_sav_*, four floats each) are the table also built in cameratriggerfactory and gameanimmap; the
 * handles are D_004A50D8 = (-1, 0xFFFFFF) and kWPR_* = (n, n) for n = 0..13, each an 8-bit bank plus a
 * 24-bit index; kNullNameField_online is zeroed.
 *
 * @param initialize  non-zero to construct
 * @param priority    the init priority; only DEFAULT_INIT_PRIORITY does anything
 */
// Static initializer (initialize, priority).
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
/**
 * Tells whether a comm channel is open: returns mChannelOpen (+0x0).
 *
 * @return mChannelOpen
 */
int cCommChannel::isChannelOpen() const
{
    return mChannelOpen;
}
#endif
//100%
INCLUDE_ASM("online/all_in_one_network", setError__12cCommChannel);
#ifdef SKIP_ASM
/**
 * Flags an error on a comm channel: sets mError (+0x4) to 1.
 *
 */
void cCommChannel::setError()
{
    mError = 1;
}
#endif
//100%
INCLUDE_ASM("online/all_in_one_network", getError__C12cCommChannel);
#ifdef SKIP_ASM
/**
 * Tells whether a comm channel has an error: returns mError (+0x4).
 *
 * @return mError
 */
int cCommChannel::getError() const
{
    return (mError);
}
#endif

//100%
INCLUDE_ASM("online/all_in_one_network", disconnect__12cCommChannel);
#ifdef SKIP_ASM
/**
 * Disconnects the channel by clearing its first two words, if the first is set (cCommChannel::channelClose).
 *
 */
void cCommChannel::disconnect()
{
    channelClose();
}
#endif

//100%
INCLUDE_ASM("online/all_in_one_network", update__12cCommChannel);
#ifdef SKIP_ASM
/**
 * Does nothing: the base comm channel's update has an empty body.
 */
void cCommChannel::update()
{
}
#endif

//100%
INCLUDE_ASM("online/all_in_one_network", isConnected__C12cCommChannel);
#ifdef SKIP_ASM
/**
 * Reports the base comm channel as never connected.
 *
 * @return always false
 */
bool cCommChannel::isConnected() const
{
    return false;
}
#endif

//100%
INCLUDE_ASM("online/all_in_one_network", getLatency__C12cCommChannel);
#ifdef SKIP_ASM
/**
 * Returns a fixed latency of one 60 Hz frame.
 *
 * @return 1/60 (about 0.0167)
 */
float cCommChannel::getLatency() const
{
    return 1.0f / 60.0f;
}
#endif

//100%
INCLUDE_ASM("online/all_in_one_network", getChannelType__C12cCommChannel);
#ifdef SKIP_ASM
/**
 * Returns the base comm channel's type id.
 *
 * @return always 0 (cDSockChannel returns 1)
 */
int cCommChannel::getChannelType() const
{
    return 0;   // the base channel type (cDSockChannel: 1)
}
#endif

//100%
INCLUDE_ASM("online/all_in_one_network", readPacket__12cCommChannelPvi);
#ifdef SKIP_ASM
/**
 * Reads no packet: the base comm channel always reports nothing read.
 *
 * @param data     buffer for the payload (unused)
 * @param maxSize  size of @p data in bytes (unused)
 * @return always 0 (the payload length)
 */
int cCommChannel::readPacket(void* data, int maxSize)
{
    return 0;   // nothing read
}
#endif

//100%
INCLUDE_ASM("online/all_in_one_network", writePacket__12cCommChannelPCvi);
#ifdef SKIP_ASM
/**
 * Writes no packet: the base comm channel always reports nothing written.
 *
 * @param data  payload to send (unused)
 * @param size  payload size in bytes (unused)
 * @return always false
 */
bool cCommChannel::writePacket(const void* data, int size)
{
    return false;
}
#endif

//100%
INCLUDE_ASM("online/all_in_one_network", isConnected__C13cDSockChannel);
#ifdef SKIP_ASM
/**
 * Tells whether the DirtySock channel is connected.
 *
 * @return true when mState is kState_Connected
 */
bool cDSockChannel::isConnected() const
{
    return mState == kState_Connected;
}
#endif

//100%
INCLUDE_ASM("online/all_in_one_network", getChannelType__C13cDSockChannel);
#ifdef SKIP_ASM
/**
 * Returns the DirtySock channel's type id.
 *
 * @return always 1 (the base cCommChannel returns 0)
 */
int cDSockChannel::getChannelType() const
{
    return 0x1;
}
#endif

//100%
INCLUDE_ASM("online/all_in_one_network", _$_Q26online5Event);
#ifdef SKIP_ASM
extern "C" void online_Event__Event(online_Event* self, int flags) __asm__("_$_Q26online5Event");

/**
 * Destroys a plain online event: restores the event vtable online_Event_vtbl at +0x4 and frees the object when bit 0 of
 * @p flags is set.
 *
 * Slot 1 of online_Event_vtbl, the vtable of the 8-byte kind-only events (kind at +0x0, tag "NetEvent") posted on
 * LobbyMan's mEventList. The out-of-line copy of the inline online::Event::~Event (g++'s symbol
 * _$_Q26online5Event): a C function, since the destructor is inline in online/onlineevent.h (every derived destructor
 * inlines it) and `#pragma interface` emits no copy.
 *
 * @param flags  g++ destructor flags; bit 0 set frees the object's memory
 */
extern "C" void online_Event__Event(online_Event* self, int flags)
{
    self->online::Event::~Event();
    if (flags & 1) {
        operator_delete((int*)self);
    }
}
#endif

//100%
INCLUDE_ASM("online/all_in_one_network", clone__CQ26online5Event);
#ifdef SKIP_ASM
/**
 * Copies a plain online event: a new 8-byte event tagged "NetEvent" with the same type.
 *
 * @return the new event
 */
online_Event* online::Event::clone() const
{
    return new ("NetEvent", 0x20000000, 0) online_Event(mType);
}
#endif

//100%
INCLUDE_ASM("online/all_in_one_network", _$_Q26online10ErrorEvent);
#ifdef SKIP_ASM
extern "C" void online_ErrorEvent__ErrorEvent(online_ErrorEvent* self, int flags) __asm__("_$_Q26online10ErrorEvent");

/**
 * Destroys an error event (vtable online_ErrorEvent_vtbl): restores the base event vtable online_Event_vtbl at +0x4 and
 * frees the object when bit 0 of @p flags is set.
 *
 * Slot 1 of online_ErrorEvent_vtbl, the vtable of the 0xC-byte kind-258 events that carry an error code at +0x8
 * (LobbyMan posts them with codes such as 'time'). The out-of-line copy of the inline online::ErrorEvent::~ErrorEvent
 * (g++'s symbol _$_Q26online10ErrorEvent): a C function, since online::AcctTooYoungEvent's destructor inlines it.
 *
 * @param flags  g++ destructor flags; bit 0 set frees the object's memory
 */
extern "C" void online_ErrorEvent__ErrorEvent(online_ErrorEvent* self, int flags)
{
    self->online::ErrorEvent::~ErrorEvent();
    if (flags & 1) {
        operator_delete((int*)self);
    }
}
#endif

//100%
INCLUDE_ASM("online/all_in_one_network", clone__CQ26online10ErrorEvent);
#ifdef SKIP_ASM
/**
 * Copies an error event: a new error event tagged "NetEvent" with this event's code.
 *
 * @return the new event
 */
online_Event* online::ErrorEvent::clone() const
{
    return new ("NetEvent", 0x20000000, 0) online_ErrorEvent(mError);
}
#endif

//100%
INCLUDE_ASM("online/all_in_one_network", _$_Q26online15BuddyErrorEvent);
#ifdef SKIP_ASM
/**
 * Destroys a buddy error event, the type-259 events LobbyMan's update (LobbyMan::update) posts with BuddyMan's miError
 * at +0x8 when the buddy login fails.
 */
online::BuddyErrorEvent::~BuddyErrorEvent()
{
}
#endif

//100%
INCLUDE_ASM("online/all_in_one_network", clone__CQ26online15BuddyErrorEvent);
#ifdef SKIP_ASM
/**
 * Copies a buddy error event, but as a plain error event: a new online::ErrorEvent tagged "NetEvent" with this event's
 * code.
 *
 * Quirk: the copy is an ErrorEvent (type 258, vtable online_ErrorEvent_vtbl), not a BuddyErrorEvent (type 259); the
 * body is identical to online::ErrorEvent::clone (the July 2003 preview's copy does the same).
 *
 * @return the new event
 */
online_Event* online::BuddyErrorEvent::clone() const
{
    return new ("NetEvent", 0x20000000, 0) online_ErrorEvent(mError);
}
#endif

//100%
INCLUDE_ASM("online/all_in_one_network", _$_Q26online13NetErrorEvent);
#ifdef SKIP_ASM
/**
 * Destroys a network error event, the type-278 events (error value at +0x8) that cConnMan::disconnect allocates with
 * the tag "NetErrorEvent".
 */
online::NetErrorEvent::~NetErrorEvent()
{
}
#endif

//100%
INCLUDE_ASM("online/all_in_one_network", clone__CQ26online13NetErrorEvent);
#ifdef SKIP_ASM
/**
 * Copies a network error event: a new network error event tagged "NetEvent" with this event's value.
 *
 * @return the new event
 */
online_Event* online::NetErrorEvent::clone() const
{
    return new ("NetEvent", 0x20000000, 0) online_NetErrorEvent(mError);
}
#endif

//100%
INCLUDE_ASM("online/all_in_one_network", _$_Q26online9ChatEvent);
#ifdef SKIP_ASM
extern "C" void online_ChatEvent__ChatEvent(online_ChatEvent* self, int flags)
    __asm__("_$_Q26online9ChatEvent");

/**
 * Destroys a chat event: destroys its two strings (mText, then mSender), restores the online::Event base vtable
 * online_Event_vtbl and calls operator_delete when bit 0 of flags is set. LobbyMan::postChatEvent builds these events.
 * g++'s symbol _$_Q26online9ChatEvent; a C function, as online_NewsEvent__NewsEvent.
 *
 * @param flags  g++ destructor flags; bit 0 set frees the object
 */
#if RETAIL_VTABLES
extern "C" void online_ChatEvent__ChatEvent(online_ChatEvent* self, int flags)
{
    self->mText.~cBXString();
    self->mSender.~cBXString();
    VPTR_OF(online_Event, self) = online_Event_vtbl;
    if (flags & 1) {
        operator_delete((int*)self);
    }
}
#else
/**
 * Destroys a chat event: its strings (mText, then mSender), then the Event part.
 */
online::ChatEvent::~ChatEvent()
{
}
#endif /* RETAIL_VTABLES */
#endif

//100%
INCLUDE_ASM("online/all_in_one_network", clone__CQ26online9ChatEvent);
#ifdef SKIP_ASM
/**
 * Returns a heap copy of this chat event (tag "ChatEvent", type 222) with copies of the sender and the text.
 *
 * The constructor takes the two strings by value: they are copied into temporaries, then into the new event's
 * members, and the temporaries are destroyed.
 *
 * @return the new event
 */
online_Event* online::ChatEvent::clone() const
{
    return new ("ChatEvent", 0x20000000, 0) online_ChatEvent(mSender, mText);
}
#endif

//100%
INCLUDE_ASM("online/all_in_one_network", _$_Q26online9NewsEvent);
#ifdef SKIP_ASM
extern "C" void online_NewsEvent__NewsEvent(online_NewsEvent* self, int flags)
    __asm__("_$_Q26online9NewsEvent");

/**
 * Destroys a news event: destroys its text (mText), restores the online::Event base vtable online_Event_vtbl and
 * calls operator_delete when bit 0 of flags is set. g++'s symbol _$_Q26online9NewsEvent; a C function because retail's
 * is g++'s implicit destructor, which does not store this class's vptr (a declared one, even `{}`, stores it first).
 *
 * @param flags  g++ destructor flags; bit 0 set frees the object
 */
#if RETAIL_VTABLES
extern "C" void online_NewsEvent__NewsEvent(online_NewsEvent* self, int flags)
{
    self->mText.~cBXString();
    VPTR_OF(online_Event, self) = online_Event_vtbl;
    if (flags & 1) {
        operator_delete((int*)self);
    }
}
#else
/**
 * Destroys a news event: its text (mText), then the Event part.
 */
online::NewsEvent::~NewsEvent()
{
}
#endif /* RETAIL_VTABLES */
#endif

//100%
INCLUDE_ASM("online/all_in_one_network", clone__CQ26online9NewsEvent);
#ifdef SKIP_ASM
/**
 * Returns a heap copy of this news event: a new one tagged "NetEvent" with the same text.
 *
 * @return the new event
 */
online_Event* online::NewsEvent::clone() const
{
    return new ("NetEvent", 0x20000000, 0) online_NewsEvent(mText.Str);
}
#endif

//100%
INCLUDE_ASM("online/all_in_one_network", _$_Q26online17AcctTooYoungEvent);
#ifdef SKIP_ASM
/**
 * Destroys an account-too-young event, the 0x10-byte error event for the 'tooy' account error with the reply's "AGE"
 * number at +0xC.
 */
online::AcctTooYoungEvent::~AcctTooYoungEvent()
{
}
#endif

//100%
INCLUDE_ASM("online/all_in_one_network", clone__CQ26online17AcctTooYoungEvent);
#ifdef SKIP_ASM
/**
 * Copies an account-too-young event: a new one tagged "NetEvent" with this event's age (the code 'tooy' comes from the
 * constructor, not from this event).
 *
 * @return the new event
 */
online_Event* online::AcctTooYoungEvent::clone() const
{
    return new ("NetEvent", 0x20000000, 0) online_AcctTooYoungEvent(mAge);
}
#endif

//100%
INCLUDE_ASM("online/all_in_one_network", _$_Q26online15AcctLockedEvent);
#ifdef SKIP_ASM
extern "C" void online_AcctLockedEvent__AcctLockedEvent(online_AcctLockedEvent* self, int flags)
    __asm__("_$_Q26online15AcctLockedEvent");

/**
 * Destroys the account-locked error event (an online::ErrorEvent with the code 'lock').
 *
 * Destroys the two cBXStrings mIntro (the reply's INTRO text) and mDate (its DATE text), restores the online::Event
 * base vtable online_Event_vtbl and calls operator_delete when bit 0 of flags is set. LobbyMan's
 * onauthentication__8LobbyManP12LobbyApiMsgT posts this event when the login reply's status is 'lock'. g++'s symbol
 * _$_Q26online15AcctLockedEvent; a C function, as online_NewsEvent__NewsEvent (retail's is g++'s implicit destructor).
 *
 * @param flags  g++ destructor flags; bit 0 set frees the object
 */
#if RETAIL_VTABLES
extern "C" void online_AcctLockedEvent__AcctLockedEvent(online_AcctLockedEvent* self, int flags)
{
    self->mIntro.~cBXString();
    self->mDate.~cBXString();
    VPTR_OF(online_Event, self) = online_Event_vtbl;
    if (flags & 1) {
        operator_delete((int*)self);
    }
}
#else
/**
 * Destroys an account-locked error event: its strings (mIntro, then mDate), then the ErrorEvent part.
 */
online::AcctLockedEvent::~AcctLockedEvent()
{
}
#endif /* RETAIL_VTABLES */
#endif

//100%
INCLUDE_ASM("online/all_in_one_network", clone__CQ26online15AcctLockedEvent);
#ifdef SKIP_ASM
/**
 * Returns a heap copy of this account-locked error event: a new one tagged "NetEvent" with copies of the two strings
 * (DATE, INTRO); the code 'lock' comes from the constructor.
 *
 * @return the new event
 */
online_Event* online::AcctLockedEvent::clone() const
{
    return new ("NetEvent", 0x20000000, 0) online_AcctLockedEvent(mDate.Str, mIntro.Str);
}
#endif

//100%
INCLUDE_ASM("online/all_in_one_network", _$_Q26online15ServerDownEvent);
#ifdef SKIP_ASM
extern "C" void cBXString__cBXString(void* self, int flags) __asm__("_$_9cBXString");

/**
 * Destroys the server-down error event (an online::Event of type 258 with the code 'down').
 *
 * Destroys the cBXString at +0xC (the server's message text), restores the online::Event base vtable online_Event_vtbl
 * at +0x4 and calls operator_delete when bit 0 of flags is set. LobbyMan's update LobbyMan::update posts this event
 * when the lobby server reports 'down' while connecting.
 *
 * @param flags  g++ destructor flags; bit 0 set frees the object
 */
#if RETAIL_VTABLES
extern "C" void _$_Q26online15ServerDownEvent(void* self, int flags)
{
    cBXString__cBXString((char*)self + 0xC, 2);
    *(void***)((char*)self + 0x4) = online_Event_vtbl;
    if (flags & 1) {
        operator_delete((int*)self);
    }
}
#else
/**
 * Destroys a server-down event: its text (mText), then the ErrorEvent part.
 */
online::ServerDownEvent::~ServerDownEvent()
{
}
#endif /* RETAIL_VTABLES */
#endif

//100%
INCLUDE_ASM("online/all_in_one_network", clone__CQ26online15ServerDownEvent);
#ifdef SKIP_ASM
/**
 * Returns a heap copy of this server-down error event (type 258, code 'down').
 *
 * Allocates 0x10 bytes with the "NetEvent" tag, stores type 258, code 'down' (0x646F776E) at +0x8 and vtable online_ServerDownEvent_vtbl
 * at +0x4, and copies the message string at +0xC with cBXString_cBXString2.
 *
 * @return the new event
 */
/**
 * Returns a heap copy of this server-down event: a new one tagged "NetEvent" with the same text (the code 'down' comes
 * from the constructor).
 *
 * @return the new event
 */
online_Event* online::ServerDownEvent::clone() const
{
    return new ("NetEvent", 0x20000000, 0) online_ServerDownEvent(mText.Str);
}
#endif

//100%
INCLUDE_ASM("online/all_in_one_network", _$_Q26online15FindPlayerEvent);
#ifdef SKIP_ASM
extern "C" void online_FindPlayerEvent__FindPlayerEvent(online_FindPlayerEvent* self, int flags)
    __asm__("_$_Q26online15FindPlayerEvent");

/**
 * Destroys a find-player event: destroys its two strings (mRoom, then mName), restores the online::Event base vtable
 * online_Event_vtbl and calls operator_delete when bit 0 of flags is set. LobbyMan::onPlayerFound posts these events.
 * g++'s symbol _$_Q26online15FindPlayerEvent; a C function, as online_NewsEvent__NewsEvent.
 *
 * @param flags  g++ destructor flags; bit 0 set frees the object
 */
#if RETAIL_VTABLES
extern "C" void online_FindPlayerEvent__FindPlayerEvent(online_FindPlayerEvent* self, int flags)
{
    self->mRoom.~cBXString();
    self->mName.~cBXString();
    VPTR_OF(online_Event, self) = online_Event_vtbl;
    if (flags & 1) {
        operator_delete((int*)self);
    }
}
#else
/**
 * Destroys a find-player event: its strings (mRoom, then mName), then the Event part.
 */
online::FindPlayerEvent::~FindPlayerEvent()
{
}
#endif /* RETAIL_VTABLES */
#endif

//100%
INCLUDE_ASM("online/all_in_one_network", clone__CQ26online15FindPlayerEvent);
#ifdef SKIP_ASM
/**
 * Returns a heap copy of this find-player event: a new one tagged "NetEvent" with the same persona, room, online flag
 * and address count, then the same stats block.
 *
 * @return the new event
 */
online_Event* online::FindPlayerEvent::clone() const
{
    online_FindPlayerEvent* copy =
        new ("NetEvent", 0x20000000, 0) online_FindPlayerEvent(mName.Str, mRoom.Str, mOnline, mAddr);
    copy->mStats = mStats;
    return copy;
}
#endif

//100%
INCLUDE_ASM("online/all_in_one_network", _$_Q26online9PingEvent);
#ifdef SKIP_ASM
extern "C" void online_PingEvent__PingEvent(online_PingEvent* self, int flags)
    __asm__("_$_Q26online9PingEvent");

/**
 * Destroys a ping event: destroys its player name (mName), restores the online::Event base vtable online_Event_vtbl
 * and calls operator_delete when bit 0 of flags is set. LobbyMan::onPingReceived posts these events. g++'s symbol
 * _$_Q26online9PingEvent; a C function, as online_NewsEvent__NewsEvent.
 *
 * @param flags  g++ destructor flags; bit 0 set frees the object
 */
#if RETAIL_VTABLES
extern "C" void online_PingEvent__PingEvent(online_PingEvent* self, int flags)
{
    self->mName.~cBXString();
    VPTR_OF(online_Event, self) = online_Event_vtbl;
    if (flags & 1) {
        operator_delete((int*)self);
    }
}
#else
/**
 * Destroys a ping event: its name (mName), then the Event part.
 */
online::PingEvent::~PingEvent()
{
}
#endif /* RETAIL_VTABLES */
#endif

//100%
INCLUDE_ASM("online/all_in_one_network", clone__CQ26online9PingEvent);
#ifdef SKIP_ASM
/**
 * Returns a heap copy of this ping event: a new one tagged "NetEvent" with the same player name and ping.
 *
 * @return the new event
 */
online_Event* online::PingEvent::clone() const
{
    return new ("NetEvent", 0x20000000, 0) online_PingEvent(mName.Str, mPing);
}
#endif

//100%
INCLUDE_ASM("online/all_in_one_network", _$_Q26online13SetupRowEvent);
#ifdef SKIP_ASM
/**
 * Destroys a bragging-rights row event (type 251). The setup manager posts these events
 * (cSetupMan::sendBraggingSelection; the senders in online/all_in_one_network.cpp such as
 * cSetupMan::handleClientBragRow).
 */
online::SetupRowEvent::~SetupRowEvent()
{
}
#endif

//100%
INCLUDE_ASM("online/all_in_one_network", clone__CQ26online13SetupRowEvent);
#ifdef SKIP_ASM
/**
 * Returns a heap copy of this bragging-rights row event: a new one tagged "NetEvent" with the same flag and row.
 *
 * @return the new event
 */
online_Event* online::SetupRowEvent::clone() const
{
    return new ("NetEvent", 0x20000000, 0) online_SetupRowEvent(mFlag, mRow);
}
#endif

//100%
INCLUDE_ASM("online/all_in_one_network", _$_Q26online14SetupRuleEvent);
#ifdef SKIP_ASM
/**
 * Destroys a race-rule event (type 252). The setup manager's cSetupMan::sendBraggingRule and the bx/bxstringctor.cpp
 * senders post these events.
 */
online::SetupRuleEvent::~SetupRuleEvent()
{
}
#endif

//100%
INCLUDE_ASM("online/all_in_one_network", clone__CQ26online14SetupRuleEvent);
#ifdef SKIP_ASM
/**
 * Returns a heap copy of this race-rule event: a new one tagged "NetEvent" with the same flag, rule slot and value.
 *
 * @return the new event
 */
online_Event* online::SetupRuleEvent::clone() const
{
    return new ("NetEvent", 0x20000000, 0) online_SetupRuleEvent(mFlag, mRuleSlot, mRuleValue);
}
#endif

//100%
INCLUDE_ASM("online/all_in_one_network", _$_Q26online15PlayerInfoEvent);
#ifdef SKIP_ASM
/**
 * Destroys the user-record event (an online::Event of type 269, vtable online_PlayerInfoEvent_vtbl).
 *
 * Its names are inline char arrays, not cBXStrings, so this only restores the online::Event base vtable
 * online_Event_vtbl at +0x4 and calls operator_delete when bit 0 of flags is set. LobbyMan's reply handler
 * LobbyMan::handlePlayerInfoReply posts this event.
 *
 * @param flags  g++ destructor flags; bit 0 set frees the object
 */
// deleting destructor: reset the vtable, free when bit 0 of flags is set
#if RETAIL_VTABLES
extern "C" void _$_Q26online15PlayerInfoEvent(online_Event* self, int flags)
{
    VPTR_OF(online_Event, self) = online_Event_vtbl;
    if (flags & 1) {
        operator_delete((int*)self);
    }
}
#else
/**
 * Destroys a player-info event: nothing of its own (its texts are inline arrays), then the Event part.
 */
online::PlayerInfoEvent::~PlayerInfoEvent()
{
}
#endif /* RETAIL_VTABLES */
#endif

//100%
INCLUDE_ASM("online/all_in_one_network", clone__CQ26online15PlayerInfoEvent);
#ifdef SKIP_ASM
#if RETAIL_VTABLES
struct sDsBlob14K2b {
    int v[5];
};

/**
 * Returns a heap copy of this user-record event (type 269, 356 bytes).
 *
 * Allocates 356 bytes with the "NetEvent" tag, stores type 269 and vtable online_PlayerInfoEvent_vtbl, strcpy's the three name fields
 * (+0x8 and +0x28, 0x20 bytes each; +0x48, 0x100 bytes: the reply's "M", "N" and "A" tags in LobbyMan::handlePlayerInfoReply), copies the
 * numbers at +0x148/+0x14C and the 20-byte stats record at +0x150.
 *
 * @return the new event
 */
// Clone of a message of type 0x10D (three names, two ints, a 20-byte blob).
extern "C" void* clone__CQ26online15PlayerInfoEvent(char* self)
{
    char* eventCopy = (char*)cMemMan_alloc(356, "NetEvent", 0x20000000, 0);
    const char* tagN = self + 0x28;
    int x = *(int*)(self + 0x148);
    int y = *(int*)(self + 0x14C);
    const char* tagA;
    *(void***)(eventCopy + 0x4) = online_PlayerInfoEvent_vtbl;
    *(int*)eventCopy = 269;
    tagA = self + 0x48;
    *(int*)(eventCopy + 0x148) = x;
    *(int*)(eventCopy + 0x14C) = y;
    strcpy(eventCopy + 0x8, self + 0x8);
    strcpy(eventCopy + 0x28, tagN);
    strcpy(eventCopy + 0x48, tagA);
    *(sDsBlob14K2b*)(eventCopy + 0x150) = *(sDsBlob14K2b*)(self + 0x150);
    return eventCopy;
}
#else
/**
 * Constructs a player-info event (type 269): the two numbers, then the three texts (copied with no length check).
 * mStats is left to the caller.
 */
online::PlayerInfoEvent::PlayerInfoEvent(const char* tagM, const char* tagN, const char* tagA, int tagP, int tagF)
    : Event(kNetEvent_PlayerInfo), mTagP(tagP), mTagF(tagF)
{
    strcpy(mTagM, tagM);
    strcpy(mTagN, tagN);
    strcpy(mTagA, tagA);
}

/**
 * Returns a heap copy of this player-info event (tag "NetEvent"): the texts, the numbers, then the stats.
 *
 * @return the new event
 */
online_Event* online::PlayerInfoEvent::clone() const
{
    online_PlayerInfoEvent* copy =
        new ("NetEvent", 0x20000000, 0) online_PlayerInfoEvent(mTagM, mTagN, mTagA, mTagP, mTagF);
    copy->mStats = mStats;
    return copy;
}
#endif /* RETAIL_VTABLES */
#endif

//100%
INCLUDE_ASM("online/all_in_one_network", __13tLobbyAccount);
#ifdef SKIP_ASM
/**
 * Constructs an account form: its five strings and the four mNameOptions start as the shared empty string (the
 * member constructors); the ints are left unset. The lobby manager's constructor runs it on mNewAccount and mAccount.
 */
tLobbyAccount::tLobbyAccount()
{
}
#endif

//100%
INCLUDE_ASM("online/all_in_one_network", cPrivateMessage__cPrivateMessage1);
#ifdef SKIP_ASM
/**
 * Destroys a private message: restores the vtable cPrivateMessage_vtbl, destroys its three cBXStrings and frees it
 * when asked.
 *
 * An out-of-line copy of cPrivateMessage's destructor (_$_15cPrivateMessage is the destructor slot of
 * cPrivateMessage_vtbl); this copy is referenced by nothing, so it stays C.
 *
 * @param flags  g++ destructor flags; bit 0 set frees the object's memory
 */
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
/**
 * Destroys a pending challenge. The body is empty: the member destructors destroy its message text (mMessage), then
 * the challenger's name (mName).
 */
cChallenger::~cChallenger()
{
}
#endif

//100%
INCLUDE_ASM("online/all_in_one_network", _$_8BuddyMan);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).

static inline void Dealloc89B8(void* p, int n)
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
 * Destroys the buddy manager: its resource string, then the storage of its two pointer vectors, and frees it when
 * asked.
 *
 * Destroys the cBXString mResource (+0xEC), then releases the buffers of mChallengers (+0xB8) and mMessages (+0xA8): a
 * one-element buffer goes to operator_delete, a larger one to cMemMan_free. The pointed-to objects are not destroyed
 * here. The teardown in tagsunk calls it on BuddyMan_mBuddyMan with flags 3.
 *
 * @param flags  g++ destructor flags; bit 0 set frees the object's memory
 */
extern "C" void _$_8BuddyMan(BuddyMan* self, int flags)
{
    self->mResource.~cBXString();
    vector<cChallenger*>* challengers = &self->mChallengers;
    Dealloc89B8(challengers->_M_start, self->mChallengers._M_end_of_storage - self->mChallengers._M_start);
    vector<cPrivateMessage*>* messages = &self->mMessages;
    Dealloc89B8(messages->_M_start, self->mMessages._M_end_of_storage - self->mMessages._M_start);
    if (flags & 1) {
        operator_delete((int*)self);
    }
}
#endif

//100%
INCLUDE_ASM("online/all_in_one_network", func_00268A80);
#ifdef SKIP_ASM
/**
 * Returns the first word at @p wordPtr.
 *
 * Nothing references it.
 *
 * @param wordPtr  the pointer to read
 * @return the word at @p wordPtr
 */
extern "C" int func_00268A80(int *wordPtr) {
    return *wordPtr;
}
#endif
//100%
INCLUDE_ASM("online/all_in_one_network", func_00268A88);
#ifdef SKIP_ASM
/**
 * Returns the first word at @p wordPtr.
 *
 * Nothing references it. Same body as func_00268A80.
 *
 * @param wordPtr  the pointer to read
 * @return the word at @p wordPtr
 */
extern "C" int func_00268A88(int *wordPtr) {
    return *wordPtr;
}
#endif

//100%
INCLUDE_ASM("online/all_in_one_network", LobbyFunctor_onroomlistupdate_invoke__8LobbyManP12LobbyApiRefTP12LobbyApiMsgTPv);
#ifdef SKIP_ASM
/**
 * Calls LobbyMan::onroomlistupdate on the lobby manager passed as the third argument (callback thunk).
 *
 * A functor thunk: the third argument is the object registered with the callback; the handler is called through the
 * member pointer &LobbyMan::onroomlistupdate (g++ adds its this-adjustment, 0). The second argument passes through
 * untouched in its register as the handler's second argument, and the first is not used. LobbyMan::openLists registers
 * it as the callback of list 0 (rooms).
 *
 * @param message  the callback's message, passed through to the handler
 * @param lobbyMan  the lobby manager the callback was registered with
 */
void LobbyMan::LobbyFunctor_onroomlistupdate_invoke(void* message, LobbyMan* lobbyMan)
{
    (lobbyMan->*(&LobbyMan::onroomlistupdate))();
}
#endif

//100%
INCLUDE_ASM("online/all_in_one_network", LobbyFunctor_onuserlistupdate_invoke__8LobbyManP12LobbyApiRefTP12LobbyApiMsgTPv);
#ifdef SKIP_ASM
/**
 * Calls LobbyMan::onuserlistupdate on the lobby manager passed as the third argument (callback thunk).
 *
 * A functor thunk: the third argument is the object registered with the callback; the handler is called through the
 * member pointer &LobbyMan::onuserlistupdate (g++ adds its this-adjustment, 0). The second argument passes through
 * untouched in its register as the handler's second argument, and the first is not used. LobbyMan::openLists registers
 * it as the callback of list 1 (users).
 *
 * @param message  the callback's message, passed through to the handler
 * @param lobbyMan  the lobby manager the callback was registered with
 */
void LobbyMan::LobbyFunctor_onuserlistupdate_invoke(void* message, LobbyMan* lobbyMan)
{
    (lobbyMan->*(&LobbyMan::onuserlistupdate))();
}
#endif

//100%
INCLUDE_ASM("online/all_in_one_network", LobbyFunctor_onranklistupdate_invoke__8LobbyManP12LobbyApiRefTP12LobbyApiMsgTPv);
#ifdef SKIP_ASM
/**
 * Calls LobbyMan::onranklistupdate on the lobby manager passed as the third argument (callback thunk).
 *
 * A functor thunk: the third argument is the object registered with the callback; the handler is called through the
 * member pointer &LobbyMan::onranklistupdate (g++ adds its this-adjustment, 0). The second argument passes through
 * untouched in its register as the handler's second argument, and the first is not used. LobbyMan::openLists (list 2,
 * ranks) and LobbyMan::selectRankList register it.
 *
 * @param message  the callback's message, passed through to the handler
 * @param lobbyMan  the lobby manager the callback was registered with
 */
void LobbyMan::LobbyFunctor_onranklistupdate_invoke(int message, LobbyMan* lobbyMan)
{
    (lobbyMan->*(&LobbyMan::onranklistupdate))(message);
}
#endif

//100%
INCLUDE_ASM("online/all_in_one_network", LobbyFunctor_onincomingmsg_invoke__8LobbyManP12LobbyApiRefTP12LobbyApiMsgTPv);
#ifdef SKIP_ASM
/**
 * Calls LobbyMan::onincomingmsg on the lobby manager passed as the third argument (callback thunk).
 *
 * A functor thunk: the third argument is the object registered with the callback; the handler is called through the
 * member pointer &LobbyMan::onincomingmsg (g++ adds its this-adjustment, 0). The message is passed on as the
 * handler's argument, and the first argument is not used. LobbyMan::createLobbyApi registers it as LobbyApi message
 * callback 0.
 *
 * @param message  the callback's message, passed through to the handler
 * @param lobbyMan  the lobby manager the callback was registered with
 */
void LobbyMan::LobbyFunctor_onincomingmsg_invoke(LobbyApiMsgT* message, LobbyMan* lobbyMan)
{
    (lobbyMan->*(&LobbyMan::onincomingmsg))(message);
}
#endif

//100%
INCLUDE_ASM("online/all_in_one_network", LobbyFunctor_onchatmsg_invoke__8LobbyManP12LobbyApiRefTP12LobbyApiMsgTPv);
#ifdef SKIP_ASM
/**
 * Calls LobbyMan::onchatmsg on the lobby manager passed as the third argument (callback thunk).
 *
 * A functor thunk: the third argument is the object registered with the callback; the handler is called through the
 * member pointer &LobbyMan::onchatmsg (g++ adds its this-adjustment, 0). The second argument passes through untouched
 * in its register as the handler's second argument, and the first is not used. LobbyMan::createLobbyApi registers it as
 * LobbyApi message callback 1.
 *
 * @param message  the callback's message, passed through to the handler
 * @param lobbyMan  the lobby manager the callback was registered with
 */
void LobbyMan::LobbyFunctor_onchatmsg_invoke(LobbyApiMsgT* message, LobbyMan* lobbyMan)
{
    (lobbyMan->*(&LobbyMan::onchatmsg))(message);
}
#endif

//100%
INCLUDE_ASM("online/all_in_one_network", LobbyFunctor_onconnectionmsg_invoke__8LobbyManP12LobbyApiRefTP12LobbyApiMsgTPv);
#ifdef SKIP_ASM
/**
 * Calls LobbyMan::onconnectionmsg on the lobby manager passed as the third argument (callback thunk).
 *
 * A functor thunk: the third argument is the object registered with the callback; the handler is called through the
 * member pointer &LobbyMan::onconnectionmsg (g++ adds its this-adjustment, 0). The second argument passes through
 * untouched in its register as the handler's second argument, and the first is not used. LobbyMan::createLobbyApi
 * registers it as LobbyApi message callback 3.
 *
 * @param message  the callback's message, passed through to the handler
 * @param lobbyMan  the lobby manager the callback was registered with
 */
void LobbyMan::LobbyFunctor_onconnectionmsg_invoke(int* message, LobbyMan* lobbyMan)
{
    (lobbyMan->*(&LobbyMan::onconnectionmsg))(message);
}
#endif

//100%
INCLUDE_ASM("online/all_in_one_network", LobbyFunctor_onplaymsg_invoke__8LobbyManP12LobbyApiRefTP12LobbyApiMsgTPv);
#ifdef SKIP_ASM
/**
 * Calls LobbyMan::onplaymsg on the lobby manager passed as the third argument (callback thunk).
 *
 * A functor thunk: the third argument is the object registered with the callback; the handler is called through the
 * member pointer &LobbyMan::onplaymsg (g++ adds its this-adjustment, 0). The second argument passes through untouched
 * in its register as the handler's second argument, and the first is not used. LobbyMan::createLobbyApi registers it as
 * LobbyApi message callback 4.
 *
 * @param message  the callback's message, passed through to the handler
 * @param lobbyMan  the lobby manager the callback was registered with
 */
void LobbyMan::LobbyFunctor_onplaymsg_invoke(LobbyApiMsgT* message, LobbyMan* lobbyMan)
{
    (lobbyMan->*(&LobbyMan::onplaymsg))(message);
}
#endif

//100%
INCLUDE_ASM("online/all_in_one_network", LobbyFunctor_onlobbyconnect_invoke__8LobbyManP12LobbyApiRefTP12LobbyApiMsgTPv);
#ifdef SKIP_ASM
/**
 * Calls LobbyMan::onlobbyconnect on the lobby manager passed as the third argument (callback thunk).
 *
 * A functor thunk: the third argument is the object registered with the callback; the handler is called through the
 * member pointer &LobbyMan::onlobbyconnect (g++ adds its this-adjustment, 0). The second argument passes through
 * untouched in its register as the handler's second argument, and the first is not used. The lobby connect code passes
 * it as the reply callback of LobbyApi_connect (port 11000).
 *
 * @param message  the callback's message, passed through to the handler
 * @param lobbyMan  the lobby manager the callback was registered with
 */
void LobbyMan::LobbyFunctor_onlobbyconnect_invoke(LobbyApiMsgT* message, LobbyMan* lobbyMan)
{
    (lobbyMan->*(&LobbyMan::onlobbyconnect))(message);
}
#endif

//100%
INCLUDE_ASM("online/all_in_one_network", LobbyFunctor_onaccountcreated_invoke__8LobbyManP12LobbyApiRefTP12LobbyApiMsgTPv);
#ifdef SKIP_ASM
/**
 * Calls LobbyMan::onaccountcreated on the lobby manager passed as the third argument (callback thunk).
 *
 * A functor thunk: the third argument is the object registered with the callback; the handler is called through the
 * member pointer &LobbyMan::onaccountcreated (g++ adds its this-adjustment, 0). The second argument passes through
 * untouched in its register as the handler's second argument, and the first is not used. The account-create request
 * passes it to LobbyMan::sendRequest as its reply callback.
 *
 * @param message  the callback's message, passed through to the handler
 * @param lobbyMan  the lobby manager the callback was registered with
 */
void LobbyMan::LobbyFunctor_onaccountcreated_invoke(LobbyApiMsgT* message, LobbyMan* lobbyMan)
{
    (lobbyMan->*(&LobbyMan::onaccountcreated))(message);
}
#endif

//100%
INCLUDE_ASM("online/all_in_one_network", LobbyFunctor_onaccountedited_invoke__8LobbyManP12LobbyApiRefTP12LobbyApiMsgTPv);
#ifdef SKIP_ASM
/**
 * Calls LobbyMan::onaccountedited on the lobby manager passed as the third argument (callback thunk).
 *
 * A functor thunk: the third argument is the object registered with the callback; the handler is called through the
 * member pointer &LobbyMan::onaccountedited (g++ adds its this-adjustment, 0). The second argument passes through
 * untouched in its register as the handler's second argument, and the first is not used. The account-edit request
 * passes it to LobbyMan::sendRequest as its reply callback.
 *
 * @param message  the callback's message, passed through to the handler
 * @param lobbyMan  the lobby manager the callback was registered with
 */
void LobbyMan::LobbyFunctor_onaccountedited_invoke(LobbyApiMsgT* message, LobbyMan* lobbyMan)
{
    (lobbyMan->*(&LobbyMan::onaccountedited))(message);
}
#endif

//100%
INCLUDE_ASM("online/all_in_one_network", LobbyFunctor_onlostaccountrequestsent_invoke__8LobbyManP12LobbyApiRefTP12LobbyApiMsgTPv);
#ifdef SKIP_ASM
/**
 * Calls LobbyMan::onlostaccountrequestsent on the lobby manager passed as the third argument (callback thunk).
 *
 * A functor thunk: the third argument is the object registered with the callback; the handler is called through the
 * member pointer &LobbyMan::onlostaccountrequestsent (g++ adds its this-adjustment, 0). The second argument passes
 * through untouched in its register as the handler's second argument, and the first is not used. The lost-account
 * request passes it to LobbyMan::sendRequest as its reply callback.
 *
 * @param message  the callback's message, passed through to the handler
 * @param lobbyMan  the lobby manager the callback was registered with
 */
void LobbyMan::LobbyFunctor_onlostaccountrequestsent_invoke(LobbyApiMsgT* message, LobbyMan* lobbyMan)
{
    (lobbyMan->*(&LobbyMan::onlostaccountrequestsent))(message);
}
#endif

//100%
INCLUDE_ASM("online/all_in_one_network", LobbyFunctor_onlostpasswordrequestsent_invoke__8LobbyManP12LobbyApiRefTP12LobbyApiMsgTPv);
#ifdef SKIP_ASM
/**
 * Calls LobbyMan::onlostpasswordrequestsent on the lobby manager passed as the third argument (callback thunk).
 *
 * A functor thunk: the third argument is the object registered with the callback; the handler is called through the
 * member pointer &LobbyMan::onlostpasswordrequestsent (g++ adds its this-adjustment, 0). The second argument passes
 * through untouched in its register as the handler's second argument, and the first is not used.
 *
 * @param message  the callback's message, passed through to the handler
 * @param lobbyMan  the lobby manager the callback was registered with
 */
void LobbyMan::LobbyFunctor_onlostpasswordrequestsent_invoke(LobbyApiMsgT* message, LobbyMan* lobbyMan)
{
    (lobbyMan->*(&LobbyMan::onlostpasswordrequestsent))(message);
}
#endif

//100%
INCLUDE_ASM("online/all_in_one_network", LobbyFunctor_onauthentication_invoke__8LobbyManP12LobbyApiRefTP12LobbyApiMsgTPv);
#ifdef SKIP_ASM
/**
 * Calls onauthentication__8LobbyManP12LobbyApiMsgT on the lobby manager passed as the third argument (callback thunk).
 *
 * A functor thunk: the third argument is the object registered with the callback; the handler is called through the
 * member pointer &LobbyMan::onauthentication (g++ adds its this-adjustment, 0). The second argument passes through
 * untouched in its register as the handler's second argument, and the first is not used. The login request passes it to
 * LobbyMan::sendRequest as its reply callback.
 *
 * @param message  the callback's message, passed through to the handler
 * @param lobbyMan  the lobby manager the callback was registered with
 */
void LobbyMan::LobbyFunctor_onauthentication_invoke(LobbyApiMsgT* message, LobbyMan* lobbyMan)
{
    (lobbyMan->*(&LobbyMan::onauthentication))(message);
}
#endif

//100%
INCLUDE_ASM("online/all_in_one_network", LobbyFunctor_onpersonaselected_invoke__8LobbyManP12LobbyApiRefTP12LobbyApiMsgTPv);
#ifdef SKIP_ASM
/**
 * Calls LobbyMan::onpersonaselected on the lobby manager passed as the third argument (callback thunk).
 *
 * A functor thunk: the third argument is the object registered with the callback; the handler is called through the
 * member pointer &LobbyMan::onpersonaselected (g++ adds its this-adjustment, 0). The second argument passes through
 * untouched in its register as the handler's second argument, and the first is not used.
 *
 * @param message  the callback's message, passed through to the handler
 * @param lobbyMan  the lobby manager the callback was registered with
 */
void LobbyMan::LobbyFunctor_onpersonaselected_invoke(LobbyApiMsgT* message, LobbyMan* lobbyMan)
{
    (lobbyMan->*(&LobbyMan::onpersonaselected))(message);
}
#endif

//100%
INCLUDE_ASM("online/all_in_one_network", LobbyFunctor_handleStatsReply_invoke__8LobbyManP12LobbyApiRefTP12LobbyApiMsgTPv);
#ifdef SKIP_ASM
/**
 * Calls LobbyMan::handleStatsReply on the lobby manager passed as the third argument (callback thunk).
 *
 * A functor thunk: the third argument is the object registered with the callback; the handler is called through the
 * member pointer &LobbyMan::handleStatsReply (g++ adds its this-adjustment, 0). The second argument passes through
 * untouched in its register as the handler's second argument, and the first is not used. LobbyMan::handleStatsReply
 * handles the reply to the persona's 'onln' stats request.
 *
 * @param message  the callback's message, passed through to the handler
 * @param lobbyMan  the lobby manager the callback was registered with
 */
extern "C" void LobbyFunctor_handleStatsReply_invoke__8LobbyManP12LobbyApiRefTP12LobbyApiMsgTPv(void* self,
        LobbyApiMsgT* message, LobbyMan* lobbyMan)
{
    (lobbyMan->*(&LobbyMan::handleStatsReply))(message);
}
#endif

//100%
INCLUDE_ASM("online/all_in_one_network", LobbyFunctor_onpersonacreated_invoke__8LobbyManP12LobbyApiRefTP12LobbyApiMsgTPv);
#ifdef SKIP_ASM
/**
 * Calls LobbyMan::onpersonacreated on the lobby manager passed as the third argument (callback thunk).
 *
 * A functor thunk: the third argument is the object registered with the callback; the handler is called through the
 * member pointer &LobbyMan::onpersonacreated (g++ adds its this-adjustment, 0). The second argument passes through
 * untouched in its register as the handler's second argument, and the first is not used.
 *
 * @param message  the callback's message, passed through to the handler
 * @param lobbyMan  the lobby manager the callback was registered with
 */
void LobbyMan::LobbyFunctor_onpersonacreated_invoke(LobbyApiMsgT* message, LobbyMan* lobbyMan)
{
    (lobbyMan->*(&LobbyMan::onpersonacreated))(message);
}
#endif

//100%
INCLUDE_ASM("online/all_in_one_network", LobbyFunctor_onpersonadeleted_invoke__8LobbyManP12LobbyApiRefTP12LobbyApiMsgTPv);
#ifdef SKIP_ASM
/**
 * Calls LobbyMan::onpersonadeleted on the lobby manager passed as the third argument (callback thunk).
 *
 * A functor thunk: the third argument is the object registered with the callback; the handler is called through the
 * member pointer &LobbyMan::onpersonadeleted (g++ adds its this-adjustment, 0). The second argument passes through
 * untouched in its register as the handler's second argument, and the first is not used.
 *
 * @param message  the callback's message, passed through to the handler
 * @param lobbyMan  the lobby manager the callback was registered with
 */
void LobbyMan::LobbyFunctor_onpersonadeleted_invoke(LobbyApiMsgT* message, LobbyMan* lobbyMan)
{
    (lobbyMan->*(&LobbyMan::onpersonadeleted))(message);
}
#endif

//100%
INCLUDE_ASM("online/all_in_one_network", LobbyFunctor_onroomselected_invoke__8LobbyManP12LobbyApiRefTP12LobbyApiMsgTPv);
#ifdef SKIP_ASM
/**
 * Calls LobbyMan::onroomselected on the lobby manager passed as the third argument (callback thunk).
 *
 * A functor thunk: the third argument is the object registered with the callback; the handler is called through the
 * member pointer &LobbyMan::onroomselected (g++ adds its this-adjustment, 0). The second argument passes through
 * untouched in its register as the handler's second argument, and the first is not used.
 *
 * @param message  the callback's message, passed through to the handler
 * @param lobbyMan  the lobby manager the callback was registered with
 */
void LobbyMan::LobbyFunctor_onroomselected_invoke(LobbyApiMsgT* message, LobbyMan* lobbyMan)
{
    (lobbyMan->*(&LobbyMan::onroomselected))(message);
}
#endif

//100%
INCLUDE_ASM("online/all_in_one_network", LobbyFunctor_onRoomCreated_invoke__8LobbyManP12LobbyApiRefTP12LobbyApiMsgTPv);
#ifdef SKIP_ASM
/**
 * Calls LobbyMan::onRoomCreated on the lobby manager passed as the third argument (callback thunk).
 *
 * A functor thunk: the third argument is the object registered with the callback; the handler is called through the
 * member pointer &LobbyMan::onRoomCreated (g++ adds its this-adjustment, 0). The second argument passes through
 * untouched in its register as the handler's second argument, and the first is not used.
 *
 * @param message  the callback's message, passed through to the handler
 * @param lobbyMan  the lobby manager the callback was registered with
 */
void LobbyMan::LobbyFunctor_onRoomCreated_invoke(LobbyApiMsgT* message, LobbyMan* lobbyMan)
{
    (lobbyMan->*(&LobbyMan::onRoomCreated))(message);
}
#endif

//100%
INCLUDE_ASM("online/all_in_one_network", LobbyFunctor_onPingReceived_invoke__8LobbyManP12LobbyApiRefTP12LobbyApiMsgTPv);
#ifdef SKIP_ASM
/**
 * Calls LobbyMan::onPingReceived on the lobby manager passed as the third argument (callback thunk).
 *
 * A functor thunk: the third argument is the object registered with the callback; the handler is called through the
 * member pointer &LobbyMan::onPingReceived (g++ adds its this-adjustment, 0). The second argument passes through
 * untouched in its register as the handler's second argument, and the first is not used.
 *
 * @param message  the callback's message, passed through to the handler
 * @param lobbyMan  the lobby manager the callback was registered with
 */
void LobbyMan::LobbyFunctor_onPingReceived_invoke(LobbyApiMsgT* message, LobbyMan* lobbyMan)
{
    (lobbyMan->*(&LobbyMan::onPingReceived))(message);
}
#endif

//100%
INCLUDE_ASM("online/all_in_one_network", LobbyFunctor_onAbuseReportReceived_invoke__8LobbyManP12LobbyApiRefTP12LobbyApiMsgTPv);
#ifdef SKIP_ASM
/**
 * Calls LobbyMan::onAbuseReportReceived on the lobby manager passed as the third argument (callback thunk).
 *
 * A functor thunk: the third argument is the object registered with the callback; the handler is called through the
 * member pointer &LobbyMan::onAbuseReportReceived (g++ adds its this-adjustment, 0). The second argument passes through
 * untouched in its register as the handler's second argument, and the first is not used.
 *
 * @param message  the callback's message, passed through to the handler
 * @param lobbyMan  the lobby manager the callback was registered with
 */
void LobbyMan::LobbyFunctor_onAbuseReportReceived_invoke(LobbyApiMsgT* message, LobbyMan* lobbyMan)
{
    (lobbyMan->*(&LobbyMan::onAbuseReportReceived))(message);
}
#endif

//100%
INCLUDE_ASM("online/all_in_one_network", LobbyFunctor_onNewsRetrieved_invoke__8LobbyManP12LobbyApiRefTP12LobbyApiMsgTPv);
#ifdef SKIP_ASM
/**
 * Calls LobbyMan::onNewsRetrieved on the lobby manager passed as the third argument (callback thunk).
 *
 * A functor thunk: the third argument is the object registered with the callback; the handler is called through the
 * member pointer &LobbyMan::onNewsRetrieved (g++ adds its this-adjustment, 0). The second argument passes through
 * untouched in its register as the handler's second argument, and the first is not used. The news request passes it to
 * LobbyMan::sendRequest as its reply callback.
 *
 * @param message  the callback's message, passed through to the handler
 * @param lobbyMan  the lobby manager the callback was registered with
 */
void LobbyMan::LobbyFunctor_onNewsRetrieved_invoke(LobbyApiMsgT* message, LobbyMan* lobbyMan)
{
    (lobbyMan->*(&LobbyMan::onNewsRetrieved))(message);
}
#endif

//100%
INCLUDE_ASM("online/all_in_one_network", LobbyFunctor_onRanklistRetrieved_invoke__8LobbyManP12LobbyApiRefTP12LobbyApiMsgTPv);
#ifdef SKIP_ASM
/**
 * Calls LobbyMan::onRanklistRetrieved on the lobby manager passed as the third argument (callback thunk).
 *
 * A functor thunk: the third argument is the object registered with the callback; the handler is called through the
 * member pointer &LobbyMan::onRanklistRetrieved (g++ adds its this-adjustment, 0). The second argument passes through
 * untouched in its register as the handler's second argument, and the first is not used.
 *
 * @param message  the callback's message, passed through to the handler
 * @param lobbyMan  the lobby manager the callback was registered with
 */
void LobbyMan::LobbyFunctor_onRanklistRetrieved_invoke(LobbyApiMsgT* message, LobbyMan* lobbyMan)
{
    (lobbyMan->*(&LobbyMan::onRanklistRetrieved))(message);
}
#endif

//100%
INCLUDE_ASM("online/all_in_one_network", LobbyFunctor_onPlayerFound_invoke__8LobbyManP12LobbyApiRefTP12LobbyApiMsgTPv);
#ifdef SKIP_ASM
/**
 * Calls LobbyMan::onPlayerFound on the lobby manager passed as the third argument (callback thunk).
 *
 * A functor thunk: the third argument is the object registered with the callback; the handler is called through the
 * member pointer &LobbyMan::onPlayerFound (g++ adds its this-adjustment, 0). The second argument passes through
 * untouched in its register as the handler's second argument, and the first is not used.
 *
 * @param message  the callback's message, passed through to the handler
 * @param lobbyMan  the lobby manager the callback was registered with
 */
void LobbyMan::LobbyFunctor_onPlayerFound_invoke(LobbyApiMsgT* message, LobbyMan* lobbyMan)
{
    (lobbyMan->*(&LobbyMan::onPlayerFound))(message);
}
#endif

//100%
INCLUDE_ASM("online/all_in_one_network", LobbyFunctor_handlePlayerInfoReply_invoke__8LobbyManP12LobbyApiRefTP12LobbyApiMsgTPv);
#ifdef SKIP_ASM
/**
 * Calls LobbyMan::handlePlayerInfoReply on the lobby manager passed as the third argument (callback thunk).
 *
 * A functor thunk: the third argument is the object registered with the callback; the handler is called through the
 * member pointer &LobbyMan::handlePlayerInfoReply (g++ adds its this-adjustment, 0). The second argument passes through
 * untouched in its register as the handler's second argument, and the first is not used.
 * LobbyMan::handlePlayerInfoReply handles the reply to another player's 'onln' info request.
 *
 * @param message  the callback's message, passed through to the handler
 * @param lobbyMan  the lobby manager the callback was registered with
 */
extern "C" void LobbyFunctor_handlePlayerInfoReply_invoke__8LobbyManP12LobbyApiRefTP12LobbyApiMsgTPv(void* self,
        LobbyApiMsgT* message, LobbyMan* lobbyMan)
{
    (lobbyMan->*(&LobbyMan::handlePlayerInfoReply))(message);
}
#endif

//100%
INCLUDE_ASM("online/all_in_one_network", LobbyFunctor_onQuickMatchResponse_invoke__8LobbyManP12LobbyApiRefTP12LobbyApiMsgTPv);
#ifdef SKIP_ASM
/**
 * Calls LobbyMan::onQuickMatchResponse on the lobby manager passed as the third argument (callback thunk).
 *
 * A functor thunk: the third argument is the object registered with the callback; the handler is called through the
 * member pointer &LobbyMan::onQuickMatchResponse (g++ adds its this-adjustment, 0). The second argument passes through
 * untouched in its register as the handler's second argument, and the first is not used.
 *
 * @param message  the callback's message, passed through to the handler
 * @param lobbyMan  the lobby manager the callback was registered with
 */
void LobbyMan::LobbyFunctor_onQuickMatchResponse_invoke(LobbyApiMsgT* message, LobbyMan* lobbyMan)
{
    (lobbyMan->*(&LobbyMan::onQuickMatchResponse))(message);
}
#endif

//100%
INCLUDE_ASM("online/all_in_one_network", LobbyFunctor_onchallengeresponse_invoke__8LobbyManP12LobbyApiRefTP12LobbyApiMsgTPv);
#ifdef SKIP_ASM
/**
 * Calls LobbyMan::onchallengeresponse on the lobby manager passed as the third argument (callback thunk).
 *
 * A functor thunk: the third argument is the object registered with the callback; the handler is called through the
 * member pointer &LobbyMan::onchallengeresponse (g++ adds its this-adjustment, 0). The second argument passes through
 * untouched in its register as the handler's second argument, and the first is not used.
 *
 * @param message  the callback's message, passed through to the handler
 * @param lobbyMan  the lobby manager the callback was registered with
 */
void LobbyMan::LobbyFunctor_onchallengeresponse_invoke(LobbyApiMsgT* message, LobbyMan* lobbyMan)
{
    (lobbyMan->*(&LobbyMan::onchallengeresponse))(message);
}
#endif

//100%
INCLUDE_ASM("online/all_in_one_network", LobbyFunctor_onmessagesent_invoke__8LobbyManP12LobbyApiRefTP12LobbyApiMsgTPv);
#ifdef SKIP_ASM
// The member pointer's constant, read through a view: its target func_0025FC20 is not a member. The view is padded
// past the 8-byte gp-relative threshold so the compiler emits absolute lui/lo addressing like the target.
struct sShortPad16 { short v; int pad[3]; };
extern sShortPad16 D_004A3268;

/**
 * Calls func_0025FC20 on the lobby manager passed as the third argument (callback thunk).
 *
 * A functor thunk: the third argument is the object registered with the callback; D_004A3268 holds the short
 * this-adjustment added to it. The second argument passes through untouched in its register as the handler's second
 * argument, and the first is not used. The private 'mesg' request passes it to LobbyApi_sendCommand as its reply callback;
 * func_0025FC20 is empty.
 *
 * @param message  the callback's message, passed through to the handler
 * @param lobbyMan  the lobby manager the callback was registered with
 */
extern "C" void LobbyFunctor_onmessagesent_invoke__8LobbyManP12LobbyApiRefTP12LobbyApiMsgTPv(void* self, void* message,
        LobbyMan* lobbyMan)
{
    func_0025FC20(((char*)lobbyMan) + D_004A3268.v);
}
#endif

//100%
INCLUDE_ASM("online/all_in_one_network", LobbyFunctor_onresultsreportresponse_invoke__8LobbyManP12LobbyApiRefTP12LobbyApiMsgTPv);
#ifdef SKIP_ASM
/**
 * Calls LobbyMan::onresultsreportresponse on the lobby manager passed as the third argument (callback thunk).
 *
 * A functor thunk: the third argument is the object registered with the callback; the handler is called through the
 * member pointer &LobbyMan::onresultsreportresponse (g++ adds its this-adjustment, 0). The second argument passes
 * through untouched in its register as the handler's second argument, and the first is not used.
 *
 * @param message  the callback's message, passed through to the handler
 * @param lobbyMan  the lobby manager the callback was registered with
 */
void LobbyMan::LobbyFunctor_onresultsreportresponse_invoke(LobbyApiMsgT* message, LobbyMan* lobbyMan)
{
    (lobbyMan->*(&LobbyMan::onresultsreportresponse))(message);
}
#endif

//100%
INCLUDE_ASM("online/all_in_one_network", BuddyFunctor_onconnect_invoke__8BuddyManP12BuddyApiRefTP12BuddyApiMsgTPv);
#ifdef SKIP_ASM
/**
 * Calls BuddyMan::onconnect on the buddy manager passed as the third argument (callback thunk).
 *
 * A functor thunk: the third argument is the object registered with the callback; the handler is called through the
 * member pointer &BuddyMan::onconnect (g++ adds its this-adjustment, 0). The second argument passes through untouched
 * in its register as the handler's second argument, and the first is not used. BuddyMan::connect (the buddy connect)
 * registers it.
 *
 * @param message  the callback's message, passed through to the handler
 * @param buddyMan  the buddy manager the callback was registered with
 */
void BuddyMan::BuddyFunctor_onconnect_invoke(int* message, BuddyMan* buddyMan)
{
    (buddyMan->*(&BuddyMan::onconnect))(message);
}
#endif

//100%
INCLUDE_ASM("online/all_in_one_network", BuddyFunctor_onReceiveMessage_invoke__8BuddyManP12BuddyApiRefTP12BuddyApiMsgTPv);
#ifdef SKIP_ASM
/**
 * Calls BuddyMan::onReceiveMessage on the buddy manager passed as the third argument (callback thunk).
 *
 * A functor thunk: the third argument is the object registered with the callback; the handler is called through the
 * member pointer &BuddyMan::onReceiveMessage (g++ adds its this-adjustment, 0). The second argument passes through
 * untouched in its register as the handler's second argument, and the first is not used. Registered when the BuddyApi
 * handle is created (mpBuddyApi).
 *
 * @param message  the callback's message, passed through to the handler
 * @param buddyMan  the buddy manager the callback was registered with
 */
void BuddyMan::BuddyFunctor_onReceiveMessage_invoke(BuddyApiMsgT* message, BuddyMan* buddyMan)
{
    (buddyMan->*(&BuddyMan::onReceiveMessage))(message);
}
#endif

//100%
INCLUDE_ASM("online/all_in_one_network", BuddyFunctor_onrosterupdate_invoke__8BuddyManP12BuddyApiRefTP12BuddyApiMsgTPv);
#ifdef SKIP_ASM
/**
 * Calls onrosterupdate__8BuddyManP12BuddyApiMsgT on the buddy manager passed as the third argument (callback thunk).
 *
 * A functor thunk: the third argument is the object registered with the callback; the handler is called through the
 * member pointer &BuddyMan::onrosterupdate (g++ adds its this-adjustment, 0). The second argument passes through
 * untouched in its register as the handler's second argument, and the first is not used. BuddyMan::onconnect registers
 * it on the roster it creates.
 *
 * @param message  the callback's message, passed through to the handler
 * @param buddyMan  the buddy manager the callback was registered with
 */
void BuddyMan::BuddyFunctor_onrosterupdate_invoke(int* message, BuddyMan* buddyMan)
{
    (buddyMan->*(&BuddyMan::onrosterupdate))(message);
}
#endif

//100%
INCLUDE_ASM("online/all_in_one_network", BuddyFunctor_onBuddyDelete_invoke__8BuddyManP12BuddyApiRefTP12BuddyApiMsgTPv);
#ifdef SKIP_ASM
/**
 * Calls BuddyMan::onBuddyDelete on the buddy manager passed as the third argument (callback thunk).
 *
 * A functor thunk: the third argument is the object registered with the callback; the handler is called through the
 * member pointer &BuddyMan::onBuddyDelete (g++ adds its this-adjustment, 0). The second argument passes through
 * untouched in its register as the handler's second argument, and the first is not used. BuddyMan::moveToRosterList and
 * two other BuddyMan functions register it with the delete call.
 *
 * @param message  the callback's message, passed through to the handler
 * @param buddyMan  the buddy manager the callback was registered with
 */
void BuddyMan::BuddyFunctor_onBuddyDelete_invoke(void* message, BuddyMan* buddyMan)
{
    (buddyMan->*(&BuddyMan::onBuddyDelete))();
}
#endif

//100%
INCLUDE_ASM("online/all_in_one_network", BuddyFunctor_onBuddyAdd_invoke__8BuddyManP12BuddyApiRefTP12BuddyApiMsgTPv);
#ifdef SKIP_ASM
/**
 * Calls BuddyMan::onBuddyAdd on the buddy manager passed as the third argument (callback thunk).
 *
 * A functor thunk: the third argument is the object registered with the callback; the handler is called through the
 * member pointer &BuddyMan::onBuddyAdd (g++ adds its this-adjustment, 0). The second argument passes through untouched
 * in its register as the handler's second argument, and the first is not used. BuddyMan::addRosterEntry registers it
 * with the add call BuddyApi_addUser.
 *
 * @param message  the callback's message, passed through to the handler
 * @param buddyMan  the buddy manager the callback was registered with
 */
void BuddyMan::BuddyFunctor_onBuddyAdd_invoke(void* message, BuddyMan* buddyMan)
{
    (buddyMan->*(&BuddyMan::onBuddyAdd))();
}
#endif

//100%
INCLUDE_ASM("online/all_in_one_network", BuddyFunctor_onBuddySend_invoke__8BuddyManP12BuddyApiRefTP12BuddyApiMsgTPv);
#ifdef SKIP_ASM
/**
 * Calls BuddyMan::onBuddySend on the buddy manager passed as the third argument (callback thunk).
 *
 * A functor thunk: the third argument is the object registered with the callback; the handler is called through the
 * member pointer &BuddyMan::onBuddySend (g++ adds its this-adjustment, 0). The second argument passes through untouched
 * in its register as the handler's second argument, and the first is not used.
 *
 * @param message  the callback's message, passed through to the handler
 * @param buddyMan  the buddy manager the callback was registered with
 */
void BuddyMan::BuddyFunctor_onBuddySend_invoke(void* message, BuddyMan* buddyMan)
{
    (buddyMan->*(&BuddyMan::onBuddySend))();
}
#endif

//100%
INCLUDE_ASM("online/all_in_one_network", handleCharPickEcho__9cSetupManii);
#ifdef SKIP_ASM
// PORT: cMemMan_alloc called as the game's operator new(size, tag, flags, align): gcc then treats the
// result as malloc-like (no aliasing), as the target shows. On PC use a real operator new.

// The std::list<online::Event*>::insert(pos, x) that the event-posting functions below inline on LobbyMan's
// mEventList (SGI STL's code as g++ 2.95 ships it; the name is ours; the node and iterator: online/lobbyman.h).

static inline tEventListIter EventList_insert(tEventListIter pos, online_Event* const& x)
{
    tEventListNode* tmp = (tEventListNode*)operator new(0xC, "StlBlock", 0x20000000, 0);
    online_Event** data = &tmp->_M_data;
    if (data != 0)
        *data = x;
    tmp->_M_next = pos.node;
    tmp->_M_prev = pos.node->_M_prev;
    ((tEventListNode*)pos.node->_M_prev)->_M_next = tmp;
    pos.node->_M_prev = tmp;
    return tmp;
}

/**
 * Handles the host echoing the client's character pick: takes the host's state, applies the character and posts an
 * event.
 *
 * Stores @p hostState as the setup state (+0x0), applies @p riderId as this player's character (cSetupMan::applyMyCharacter) and pushes an 8-byte
 * online event of kind 243 (vtable online_Event_vtbl, tag "NetEvent") onto LobbyMan's mEventList. cSetupMan::update calls
 * it on the client's setup manager (cSetupMan_mSetupMan) for a type-1 message while the state is below 7.
 *
 * @param riderId  the character id from the message
 * @param hostState  the host's setup state from the message
 */
void cSetupMan::handleCharPickEcho(int riderId, int hostState)
{
    int kind = 243;
    mState = hostState;
    applyMyCharacter(riderId);
    LobbyMan* lobbyMan = LobbyMan_mLobbyMan;
    online_Event* netEvent = new ("NetEvent", 0x20000000, 0) online_Event(kind);
    online_Event* mp = netEvent;
    EventList_insert(((tEventListNode*)lobbyMan->mEventList.mpHead), mp);
}
#endif

//100%
INCLUDE_ASM("online/all_in_one_network", handleCharConfirmEcho__9cSetupManii);
#ifdef SKIP_ASM
// PORT: cMemMan_alloc called as the game's operator new(size, tag, flags, align): gcc then treats the
// result as malloc-like (no aliasing), as the target shows. On PC use a real operator new.

/**
 * Handles the host echoing the client's character confirmation: takes the host's state, applies the character and posts
 * an event.
 *
 * Stores @p hostState as the setup state (+0x0), applies @p riderId as this player's character (cSetupMan::applyMyCharacter) and pushes an 8-byte
 * online event of kind 244 (vtable online_Event_vtbl, tag "NetEvent") onto LobbyMan's mEventList. cSetupMan::update calls
 * it on the client's setup manager (cSetupMan_mSetupMan) for a type-3 message while the state is below 7.
 *
 * @param riderId  the character id from the message
 * @param hostState  the host's setup state from the message
 */
void cSetupMan::handleCharConfirmEcho(int riderId, int hostState)
{
    int kind = 244;
    mState = hostState;
    applyMyCharacter(riderId);
    LobbyMan* lobbyMan = LobbyMan_mLobbyMan;
    online_Event* netEvent = new ("NetEvent", 0x20000000, 0) online_Event(kind);
    online_Event* mp = netEvent;
    EventList_insert(((tEventListNode*)lobbyMan->mEventList.mpHead), mp);
}
#endif

//100%
INCLUDE_ASM("online/all_in_one_network", handleWithdrawEcho__9cSetupMani);
#ifdef SKIP_ASM
// PORT: cMemMan_alloc called as the game's operator new(size, tag, flags, align): gcc then treats the
// result as malloc-like (no aliasing), as the target shows. On PC use a real operator new.


/**
 * Handles the host echoing the client's withdrawn confirmation: takes the host's state and posts an event.
 *
 * Stores @p hostState as the setup state (+0x0) and pushes an 8-byte online event of kind 247 (vtable online_Event_vtbl, tag
 * "NetEvent") onto LobbyMan's mEventList. cSetupMan::update calls it on the client's setup manager (cSetupMan_mSetupMan) for a
 * type-5 message while the state is below 7.
 *
 * @param hostState  the host's setup state (the message's second word)
 */
void cSetupMan::handleWithdrawEcho(int hostState)
{
    int kind = 247;
    mState = hostState;
    LobbyMan* lobbyMan = LobbyMan_mLobbyMan;
    online_Event* netEvent = new ("NetEvent", 0x20000000, 0) online_Event(kind);
    online_Event* mp = netEvent;
    EventList_insert(((tEventListNode*)lobbyMan->mEventList.mpHead), mp);
}
#endif

//100%
INCLUDE_ASM("online/all_in_one_network", handleHostCharPick__9cSetupManiiPCUc);
#ifdef SKIP_ASM
// PORT: cMemMan_alloc called as the game's operator new(size, tag, flags, align): gcc then treats the
// result as malloc-like (no aliasing), as the target shows. On PC use a real operator new.

/**
 * Handles the host's character pick on the client: takes the host's state, records the opponent's character and posts
 * an event.
 *
 * Stores @p hostState as the setup state (+0x0), applies @p riderId and the attribute bytes @p riderStats as the opponent's character
 * (cSetupMan::applyOpponentCharacter) and pushes an 8-byte online event of kind 243 (vtable online_Event_vtbl, tag "NetEvent") onto
 * LobbyMan's mEventList. cSetupMan::update calls it on the client's setup manager (cSetupMan_mSetupMan) for a type-0 message while
 * the state is below 7.
 *
 * @param riderId  the host's character id
 * @param hostState  the host's setup state
 * @param riderStats  the host rider's 7 attribute bytes from the message
 */
void cSetupMan::handleHostCharPick(int riderId, int hostState, void* riderStats)
{
    int kind = 243;
    mState = hostState;
    applyOpponentCharacter(riderId, (const unsigned char*)riderStats);
    LobbyMan* lobbyMan = LobbyMan_mLobbyMan;
    online_Event* netEvent = new ("NetEvent", 0x20000000, 0) online_Event(kind);
    online_Event* mp = netEvent;
    EventList_insert(((tEventListNode*)lobbyMan->mEventList.mpHead), mp);
}
#endif

//100%
INCLUDE_ASM("online/all_in_one_network", handleHostCharConfirm__9cSetupManii);
#ifdef SKIP_ASM
// PORT: cMemMan_alloc called as the game's operator new(size, tag, flags, align): gcc then treats the
// result as malloc-like (no aliasing), as the target shows. On PC use a real operator new.

/**
 * Handles the host's character confirmation on the client: takes the host's state, records the opponent's character and
 * posts an event.
 *
 * Stores @p hostState as the setup state (+0x0), applies @p riderId as the opponent's character without attribute bytes
 * (cSetupMan::applyOpponentCharacter) and pushes an 8-byte online event of kind 245 (vtable online_Event_vtbl, tag "NetEvent") onto
 * LobbyMan's mEventList. cSetupMan::update calls it on the client's setup manager (cSetupMan_mSetupMan) for a type-2 message while
 * the state is below 7.
 *
 * @param riderId  the host's character id
 * @param hostState  the host's setup state
 */
void cSetupMan::handleHostCharConfirm(int riderId, int hostState)
{
    int kind = 245;
    mState = hostState;
    applyOpponentCharacter(riderId, 0);
    LobbyMan* lobbyMan = LobbyMan_mLobbyMan;
    online_Event* netEvent = new ("NetEvent", 0x20000000, 0) online_Event(kind);
    online_Event* mp = netEvent;
    EventList_insert(((tEventListNode*)lobbyMan->mEventList.mpHead), mp);
}
#endif

//100%
INCLUDE_ASM("online/all_in_one_network", handleHostWithdraw__9cSetupMani);
#ifdef SKIP_ASM
// PORT: cMemMan_alloc called as the game's operator new(size, tag, flags, align): gcc then treats the
// result as malloc-like (no aliasing), as the target shows. On PC use a real operator new.


/**
 * Handles the host withdrawing its confirmation on the client: takes the host's state and posts an event.
 *
 * Stores @p hostState as the setup state (+0x0) and pushes an 8-byte online event of kind 247 (vtable online_Event_vtbl, tag
 * "NetEvent") onto LobbyMan's mEventList. cSetupMan::update calls it on the client's setup manager (cSetupMan_mSetupMan) for a
 * type-4 message while the state is below 7.
 *
 * @param hostState  the host's setup state (the message's second word)
 */
void cSetupMan::handleHostWithdraw(int hostState)
{
    int kind = 247;
    mState = hostState;
    LobbyMan* lobbyMan = LobbyMan_mLobbyMan;
    online_Event* netEvent = new ("NetEvent", 0x20000000, 0) online_Event(kind);
    online_Event* mp = netEvent;
    EventList_insert(((tEventListNode*)lobbyMan->mEventList.mpHead), mp);
}
#endif

//100%
INCLUDE_ASM("online/all_in_one_network", handleClientBragRow__9cSetupMani);
#ifdef SKIP_ASM
// PORT: cMemMan_alloc called as the game's operator new(size, tag, flags, align): gcc then treats the
// result as malloc-like (no aliasing), as the target shows. On PC use a real operator new.

/**
 * Handles the client's highlighted bragging-rights row on the host: posts it as a lobby event.
 *
 * Pushes an online::SetupRowEvent (kind 251, tag "cSetupMan::Update") with the row and flag 1 onto LobbyMan's
 * mEventList. The local senders (cSetupMan::sendBraggingSelection, cSetupMan::sendBraggingRule) post the same event
 * with flag 0. cSetupMan::update calls it on the host's setup manager (cSetupMan_mSetupMan) for a type-7 message in the
 * bragging-rights phase (state 7 or more).
 *
 * @param rowIndex  the highlighted row from the message
 */
void cSetupMan::handleClientBragRow(int rowIndex)
{
    online_SetupRowEvent* netEvent = new ("cSetupMan_Update", 0x20000000, 0) online_SetupRowEvent(1, rowIndex);
    online_Event* mp = netEvent;
    EventList_insert(((tEventListNode*)LobbyMan_mLobbyMan->mEventList.mpHead), mp);
}
#endif

//100%
INCLUDE_ASM("online/all_in_one_network", handleClientBragRule__9cSetupManii);
#ifdef SKIP_ASM
// PORT: cMemMan_alloc called as the game's operator new(size, tag, flags, align): gcc then treats the
// result as malloc-like (no aliasing), as the target shows. On PC use a real operator new.

/**
 * Handles a bragging-rights rule change from the client on the host: posts it as a lobby event.
 *
 * Pushes an online::SetupRuleEvent (kind 252, tag "cSetupMan::Update") with the rule slot, the value and flag 1 onto
 * LobbyMan's mEventList. The local senders (cSetupMan::sendBraggingSelection, cSetupMan::sendBraggingRule) post the
 * same event with flag 0. cSetupMan::update calls it on the host's setup manager (cSetupMan_mSetupMan) for a type-9
 * message in the bragging-rights phase (state 7 or more).
 *
 * @param ruleSlot  the rule slot
 * @param ruleValue  the new value
 */
void cSetupMan::handleClientBragRule(int ruleSlot, int ruleValue)
{
    online_SetupRuleEvent* netEvent =
        new ("cSetupMan_Update", 0x20000000, 0) online_SetupRuleEvent(1, ruleSlot, ruleValue);
    online_Event* mp = netEvent;
    EventList_insert(((tEventListNode*)LobbyMan_mLobbyMan->mEventList.mpHead), mp);
}
#endif

//100%
INCLUDE_ASM("online/all_in_one_network", handleClientBragLock__9cSetupMan);
#ifdef SKIP_ASM
// PORT: cMemMan_alloc called as the game's operator new(size, tag, flags, align): gcc then treats the
// result as malloc-like (no aliasing), as the target shows. On PC use a real operator new.

/**
 * Handles the client locking its bragging-rights panel on the host: advances the state, answers and posts an event.
 *
 * Moves the state word from 6 or 7 to 8, or from 9 to 10, sends a type-11 message carrying the new state
 * (cSetupMan::sendCharacterMessage) and pushes an online::SetupLockEvent (kind 253, tag "cSetupMan::Update") with flag
 * 1 onto LobbyMan's mEventList. cSetupMan::update calls it on the host's setup manager (cSetupMan_mSetupMan) for a
 * type-11 message in the bragging-rights phase (state 7 or more).
 */
void cSetupMan::handleClientBragLock()
{
    switch (mState)
    {
    case 6:
    case 7:
        mState = 8;
        break;
    case 9:
        mState = 10;
        break;
    }
    sendCharacterMessage(11, mState, 0);
    online_SetupLockEvent* netEvent = new ("cSetupMan_Update", 0x20000000, 0) online_SetupLockEvent(1);
    online_Event* mp = netEvent;
    EventList_insert(((tEventListNode*)LobbyMan_mLobbyMan->mEventList.mpHead), mp);
}
#endif

//100%
INCLUDE_ASM("online/all_in_one_network", handleClientBragUnlock__9cSetupMan);
#ifdef SKIP_ASM
// PORT: cMemMan_alloc called as the game's operator new(size, tag, flags, align): gcc then treats the
// result as malloc-like (no aliasing), as the target shows. On PC use a real operator new.

/**
 * Handles the client unlocking its bragging-rights panel on the host: steps the state back, answers and posts an event.
 *
 * Moves the state word from 8 back to 7, sends a type-12 message carrying the state (cSetupMan::sendCharacterMessage)
 * and pushes an online::SetupUnlockEvent (kind 254, tag "cSetupMan::Update") with flag 1 onto LobbyMan's mEventList.
 * cSetupMan::update calls it on the host's setup manager (cSetupMan_mSetupMan) for a type-13 message in the
 * bragging-rights phase (state 7 or more).
 */
void cSetupMan::handleClientBragUnlock()
{
    if (mState == 8)
        mState = 7;
    sendCharacterMessage(0xC, mState, 0);
    online_SetupUnlockEvent* netEvent = new ("cSetupMan_Update", 0x20000000, 0) online_SetupUnlockEvent(1);
    online_Event* mp = netEvent;
    EventList_insert(((tEventListNode*)LobbyMan_mLobbyMan->mEventList.mpHead), mp);
}
#endif

//100%
INCLUDE_ASM("online/all_in_one_network", handleHostBragRow__9cSetupMani);
#ifdef SKIP_ASM
// PORT: cMemMan_alloc called as the game's operator new(size, tag, flags, align): gcc then treats the
// result as malloc-like (no aliasing), as the target shows. On PC use a real operator new.

/**
 * Handles the host's highlighted bragging-rights row on the client: posts it as a lobby event.
 *
 * Pushes an online::SetupRowEvent (kind 251, tag "cSetupMan::Update") with the row and flag 1 onto LobbyMan's
 * mEventList. The local senders (cSetupMan::sendBraggingSelection, cSetupMan::sendBraggingRule) post the same event
 * with flag 0. cSetupMan::update calls it on the client's setup manager (cSetupMan_mSetupMan) for a type-6 message in
 * the bragging-rights phase (state 7 or more).
 *
 * @param rowIndex  the highlighted row from the message
 */
void cSetupMan::handleHostBragRow(int rowIndex)
{
    online_SetupRowEvent* netEvent = new ("cSetupMan_Update", 0x20000000, 0) online_SetupRowEvent(1, rowIndex);
    online_Event* mp = netEvent;
    EventList_insert(((tEventListNode*)LobbyMan_mLobbyMan->mEventList.mpHead), mp);
}
#endif

//100%
INCLUDE_ASM("online/all_in_one_network", handleBragRowMessage__9cSetupMani);
#ifdef SKIP_ASM
// PORT: cMemMan_alloc called as the game's operator new(size, tag, flags, align): gcc then treats the
// result as malloc-like (no aliasing), as the target shows. On PC use a real operator new.

/**
 * Handles a type-7 highlighted-row message on the client: posts it as a lobby event with flag 0.
 *
 * Pushes an online::SetupRowEvent (kind 251, tag "cSetupMan::Update") with the row and flag 0 onto LobbyMan's
 * mEventList, like the local sender cSetupMan::sendBraggingSelection. cSetupMan::update calls it on the client's setup
 * manager (cSetupMan_mSetupMan) for a type-7 message in the bragging-rights phase (state 7 or more).
 *
 * @param rowIndex  the highlighted row from the message
 */
void cSetupMan::handleBragRowMessage(int rowIndex)
{
    online_SetupRowEvent* netEvent = new ("cSetupMan_Update", 0x20000000, 0) online_SetupRowEvent(0, rowIndex);
    online_Event* mp = netEvent;
    EventList_insert(((tEventListNode*)LobbyMan_mLobbyMan->mEventList.mpHead), mp);
}
#endif

//100%
INCLUDE_ASM("online/all_in_one_network", handleHostBragRule__9cSetupManii);
#ifdef SKIP_ASM
// PORT: cMemMan_alloc called as the game's operator new(size, tag, flags, align): gcc then treats the
// result as malloc-like (no aliasing), as the target shows. On PC use a real operator new.

/**
 * Handles a bragging-rights rule change from the host on the client: posts it as a lobby event.
 *
 * Pushes an online::SetupRuleEvent (kind 252, tag "cSetupMan::Update") with the rule slot, the value and flag 1 onto
 * LobbyMan's mEventList. The local senders (cSetupMan::sendBraggingSelection, cSetupMan::sendBraggingRule) post the
 * same event with flag 0. cSetupMan::update calls it on the client's setup manager (cSetupMan_mSetupMan) for a type-8
 * message in the bragging-rights phase (state 7 or more).
 *
 * @param ruleSlot  the rule slot
 * @param ruleValue  the new value
 */
void cSetupMan::handleHostBragRule(int ruleSlot, int ruleValue)
{
    online_SetupRuleEvent* netEvent =
        new ("cSetupMan_Update", 0x20000000, 0) online_SetupRuleEvent(1, ruleSlot, ruleValue);
    online_Event* mp = netEvent;
    EventList_insert(((tEventListNode*)LobbyMan_mLobbyMan->mEventList.mpHead), mp);
}
#endif

//100%
INCLUDE_ASM("online/all_in_one_network", handleBragRuleMessage__9cSetupManii);
#ifdef SKIP_ASM
// PORT: cMemMan_alloc called as the game's operator new(size, tag, flags, align): gcc then treats the
// result as malloc-like (no aliasing), as the target shows. On PC use a real operator new.

/**
 * Handles a type-9 rule-change message on the client: posts it as a lobby event with flag 0.
 *
 * Pushes an online::SetupRuleEvent (kind 252, tag "cSetupMan::Update") with the rule slot, the value and flag 0 onto
 * LobbyMan's mEventList, like the local sender cSetupMan::sendBraggingRule. cSetupMan::update calls it on the client's
 * setup manager (cSetupMan_mSetupMan) for a type-9 message in the bragging-rights phase (state 7 or more).
 *
 * @param ruleSlot  the rule slot
 * @param ruleValue  the new value
 */
void cSetupMan::handleBragRuleMessage(int ruleSlot, int ruleValue)
{
    online_SetupRuleEvent* netEvent =
        new ("cSetupMan_Update", 0x20000000, 0) online_SetupRuleEvent(0, ruleSlot, ruleValue);
    online_Event* mp = netEvent;
    EventList_insert(((tEventListNode*)LobbyMan_mLobbyMan->mEventList.mpHead), mp);
}
#endif

//100%
INCLUDE_ASM("online/all_in_one_network", handleHostBragLock__9cSetupMani);
#ifdef SKIP_ASM
// PORT: cMemMan_alloc called as the game's operator new(size, tag, flags, align): gcc then treats the
// result as malloc-like (no aliasing), as the target shows. On PC use a real operator new.

/**
 * Handles the host locking its bragging-rights panel on the client: takes the host's state and posts an event.
 *
 * Stores @p hostState as the setup state (+0x0) and pushes an online::SetupLockEvent (kind 253, tag
 * "cSetupMan::Update") with flag 1 onto LobbyMan's mEventList. cSetupMan::update calls it on the client's setup manager
 * (cSetupMan_mSetupMan) for a type-10 message in the bragging-rights phase (state 7 or more).
 *
 * @param hostState  the host's setup state from the message
 */
void cSetupMan::handleHostBragLock(int hostState)
{
    mState = hostState;
    online_SetupLockEvent* netEvent = new ("cSetupMan_Update", 0x20000000, 0) online_SetupLockEvent(1);
    online_Event* mp = netEvent;
    EventList_insert(((tEventListNode*)LobbyMan_mLobbyMan->mEventList.mpHead), mp);
}
#endif

//100%
INCLUDE_ASM("online/all_in_one_network", handleBragLockAnswer__9cSetupMani);
#ifdef SKIP_ASM
// PORT: cMemMan_alloc called as the game's operator new(size, tag, flags, align): gcc then treats the
// result as malloc-like (no aliasing), as the target shows. On PC use a real operator new.

/**
 * Handles the host's answer to the client's lock (type 11, sent by cSetupMan::handleClientBragLock): takes the host's state and posts an
 * event.
 *
 * Stores @p hostState as the setup state (+0x0) and pushes an online::SetupLockEvent (kind 253, tag
 * "cSetupMan::Update") with flag 0 onto LobbyMan's mEventList. cSetupMan::update calls it on the client's setup manager
 * (cSetupMan_mSetupMan) for a type-11 message in the bragging-rights phase (state 7 or more).
 *
 * @param hostState  the host's setup state from the message
 */
void cSetupMan::handleBragLockAnswer(int hostState)
{
    mState = hostState;
    online_SetupLockEvent* netEvent = new ("cSetupMan_Update", 0x20000000, 0) online_SetupLockEvent(0);
    online_Event* mp = netEvent;
    EventList_insert(((tEventListNode*)LobbyMan_mLobbyMan->mEventList.mpHead), mp);
}
#endif

//100%
INCLUDE_ASM("online/all_in_one_network", handleHostBragUnlock__9cSetupMani);
#ifdef SKIP_ASM
// PORT: cMemMan_alloc called as the game's operator new(size, tag, flags, align): gcc then treats the
// result as malloc-like (no aliasing), as the target shows. On PC use a real operator new.

/**
 * Handles a type-12 unlock message from the host on the client: takes the host's state and posts an event.
 *
 * Type 12 comes from the host unlocking its own panel (cSetupMan::unlockBragging) or answering the client's unlock
 * (cSetupMan::handleClientBragUnlock). Stores @p hostState as the setup state (+0x0) and pushes an
 * online::SetupUnlockEvent (kind 254, tag "cSetupMan::Update") with flag 1 onto LobbyMan's mEventList.
 * cSetupMan::update calls it on the client's setup manager (cSetupMan_mSetupMan) for a type-12 message in the
 * bragging-rights phase (state 7 or more).
 *
 * @param hostState  the host's setup state from the message
 */
void cSetupMan::handleHostBragUnlock(int hostState)
{
    mState = hostState;
    online_SetupUnlockEvent* netEvent = new ("cSetupMan_Update", 0x20000000, 0) online_SetupUnlockEvent(1);
    online_Event* mp = netEvent;
    EventList_insert(((tEventListNode*)LobbyMan_mLobbyMan->mEventList.mpHead), mp);
}
#endif

//100%
INCLUDE_ASM("online/all_in_one_network", handleBragUnlockMessage__9cSetupMani);
#ifdef SKIP_ASM
// PORT: cMemMan_alloc called as the game's operator new(size, tag, flags, align): gcc then treats the
// result as malloc-like (no aliasing), as the target shows. On PC use a real operator new.

/**
 * Handles a type-13 unlock message on the client: takes the state from it and posts an event with flag 0.
 *
 * Stores @p hostState as the setup state (+0x0) and pushes an online::SetupUnlockEvent (kind 254, tag
 * "cSetupMan::Update") with flag 0 onto LobbyMan's mEventList. cSetupMan::update calls it on the client's setup manager
 * (cSetupMan_mSetupMan) for a type-13 message in the bragging-rights phase (state 7 or more).
 *
 * @param hostState  the setup state from the message
 */
void cSetupMan::handleBragUnlockMessage(int hostState)
{
    mState = hostState;
    online_SetupUnlockEvent* netEvent = new ("cSetupMan_Update", 0x20000000, 0) online_SetupUnlockEvent(0);
    online_Event* mp = netEvent;
    EventList_insert(((tEventListNode*)LobbyMan_mLobbyMan->mEventList.mpHead), mp);
}
#endif

//100%
INCLUDE_ASM("online/all_in_one_network", _$_Q26online14SetupLockEvent);
#ifdef SKIP_ASM
extern "C" void online_Event__Event(online_Event* self, int flags) __asm__("_$_Q26online5Event");


/**
 * Destroys a bragging-rights lock event (type 253) through the base event destructor online_Event__Event.
 *
 * Slot 1 of online_SetupLockEvent_vtbl: g++'s implicit destructor of online::SetupLockEvent (symbol
 * _$_Q26online14SetupLockEvent), compiled where ~Event was out of line, so it only calls it with the destructor flags
 * untouched. A C function: under `#pragma interface` g++ emits no implicit destructor.
 *
 * @param flags  g++ destructor flags, passed on (bit 0 set frees the object)
 */
extern "C" void _$_Q26online14SetupLockEvent(online_SetupLockEvent* self, int flags)
{
    online_Event__Event(self, flags);
}
#endif

//100%
INCLUDE_ASM("online/all_in_one_network", clone__CQ26online14SetupLockEvent);
#ifdef SKIP_ASM
/**
 * Returns a heap copy of a bragging-rights lock event: a new one tagged "NetEvent" with the same flag.
 *
 * @return the new event
 */
online_Event* online::SetupLockEvent::clone() const
{
    return new ("NetEvent", 0x20000000, 0) online_SetupLockEvent(mFlag);
}
#endif

//100%
INCLUDE_ASM("online/all_in_one_network", _$_Q26online16SetupUnlockEvent);
#ifdef SKIP_ASM
/**
 * Destroys a bragging-rights unlock event (type 254) through the base event destructor online_Event__Event.
 *
 * Slot 1 of online_SetupUnlockEvent_vtbl: g++'s implicit destructor of online::SetupUnlockEvent (symbol
 * _$_Q26online16SetupUnlockEvent), as _$_Q26online14SetupLockEvent.
 *
 * @param flags  g++ destructor flags, passed on (bit 0 set frees the object)
 */
extern "C" void _$_Q26online16SetupUnlockEvent(online_SetupUnlockEvent* self, int flags)
{
    online_Event__Event(self, flags);
}
#endif

//100%
INCLUDE_ASM("online/all_in_one_network", clone__CQ26online16SetupUnlockEvent);
#ifdef SKIP_ASM
/**
 * Returns a heap copy of a bragging-rights unlock event: a new one tagged "NetEvent" with the same flag.
 *
 * @return the new event
 */
online_Event* online::SetupUnlockEvent::clone() const
{
    return new ("NetEvent", 0x20000000, 0) online_SetupUnlockEvent(mFlag);
}
#endif


//100%
INCLUDE_ASM("online/all_in_one_network", func_00269EA0__FPv);
#ifdef SKIP_ASM
/**
 * Runs the unit's static constructor __sti__all_in_one_network_cpp (initialize 1, priority 0xFFFF).
 *
 * The argument is not read.
 */
void func_00269EA0(void* self)
{
    __sti__all_in_one_network_cpp(1, 0xffff);
}
#endif
