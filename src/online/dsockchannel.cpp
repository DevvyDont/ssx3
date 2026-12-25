#include "common.h"
#include "ui/uistate.h"
#include "online/commchannel.h"
#include "vtable.h"
#include "online/buddyman.h"
#include "be/beintnetwork.h"
#include "online/dsockchannel.h"
#include "ealib/netgamelink.h"
#include "scripter/ssxscriptengine.h"
#include "main/game.h"
#include "main/ssxapp.h"
#include "ai/ai.h"
#include "util/locale.h"
#include "fe/fereal.h"
#include "ui/uiengine.h"
#include "placementnew.h"
#include "be/beintbagt.h"
#include "bx/memnew.h"
#include "bx/memory.h"
#include "ealib/mem.h"
#include "fe/ovstate.h"
#include "libc.h"

//100%
INCLUDE_ASM("online/dsockchannel", cDSockChannel_cDSockChannel);
#ifdef SKIP_ASM
#if RETAIL_VTABLES
/**
 * Constructs a DirtySock channel.
 *
 * Runs the cCommChannel constructor, stores cDSockChannel_vtbl (+8), sets the float at +0x10 to 0.1 and clears the
 * state (+0xC) and the words +0x14, +0x18 and +0x1C.
 *
 * @param channel  the channel
 * @return @p channel
 */
extern "C" void *cDSockChannel_cDSockChannel(cDSockChannel* channel) {
    cCommChannel_cCommChannel(channel);
    VPTR_OF(cCommChannel, channel) = (void**)cDSockChannel_vtbl;
    channel->mLatency = 0.1f;
    channel->mState = cDSockChannel::kState_Closed;
    channel->mGameUtil = 0;
    channel->mGameLink = 0;
    channel->mPacketError = 0;
    return ((void*)channel);
}
#else
/**
 * Constructs a DirtySock channel: a latency of 0.1 s, closed, with no NetGameUtil, NetGameLink or packet error.
 */
cDSockChannel::cDSockChannel()
{
    mLatency = 0.1f;
    mState = kState_Closed;
    mGameUtil = 0;
    mGameLink = 0;
    mPacketError = 0;
}
#endif /* RETAIL_VTABLES */
#endif
#if !RETAIL_VTABLES
/**
 * Host build: retail's constructor under its C name, for the C caller (cCommSystem_openDSockChannel).
 *
 * @param channel  the channel's memory
 * @return the channel (@p channel)
 */
extern "C" void* cDSockChannel_cDSockChannel(cDSockChannel* channel)
{
    return new (channel) cDSockChannel;
}
#endif /* !RETAIL_VTABLES */

//100%
INCLUDE_ASM("online/dsockchannel", cDSockChannel__cDSockChannel);
#ifdef SKIP_ASM
extern "C" void disconnect__13cDSockChannel(cDSockChannel*);

#if RETAIL_VTABLES
/**
 * Destroys a DirtySock comm channel: closes its link, then destroys the cCommChannel base.
 *
 * Stores cDSockChannel_vtbl in the vptr (+0x08), calls cDSockChannel::disconnect (disconnect: closes the channel and
 * destroys its NetGameLink and NetGameUtil), then cCommChannel__cCommChannel, which frees the object when bit 0 of
 * @p flags is set. It is the destructor slot (1) of the channel's vtable.
 *
 * @param dSockChannel  the channel (this)
 * @param flags          g++ destructor flags; bit 0 set frees the object's memory
 */
extern "C" void cDSockChannel__cDSockChannel(cDSockChannel* dSockChannel, int flags) {
    VPTR_OF(cCommChannel, dSockChannel) = (void**)cDSockChannel_vtbl;
    dSockChannel->cDSockChannel::disconnect();
    cCommChannel__cCommChannel(dSockChannel, flags);
}
#else
/**
 * Destroys a DirtySock comm channel: closes its link (disconnect: closes the channel and destroys its NetGameLink and
 * NetGameUtil); the cCommChannel base's destructor follows.
 */
cDSockChannel::~cDSockChannel()
{
    disconnect();
}
#endif /* RETAIL_VTABLES */
#endif

//100%
INCLUDE_ASM("online/dsockchannel", readPacket__13cDSockChannelPvi);
#ifdef SKIP_ASM
/**
 * Receives the next game packet from the channel's NetGameLink and copies its payload out.
 *
 * Only while connected (mState 2). It pulls packets one at a time (NetGameLinkRecv, probably NetGameLinkRecv):
 * a kind-5 packet (byte 2) whose length (byte 3) is nonzero and fits is copied, other kind-5 packets are
 * dropped, and any other kind sets mPacketError (state 4 on the next updateConnected).
 *
 * @param data     buffer for the payload
 * @param maxSize  size of @p data in bytes
 * @return the payload length (1-255), or 0 when not connected, when nothing usable arrived or on a bad packet
 */
int cDSockChannel::readPacket(void* data, int maxSize)
{
    unsigned char buf[264];
    if (mState == kState_Connected) {
        while (NetGameLinkRecv((char*)mGameLink, (short*)((char *)buf), 1) > 0) {
            if (buf[2] == 5) {
                if (buf[3] != 0 && maxSize >= (int)buf[3]) {
                    unsigned char n = buf[3];
                    MEM_copy(data, buf + 4, n);
                    return buf[3];
                }
            } else {
                mPacketError = 1;
                return 0;
            }
        }
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("online/dsockchannel", writePacket__13cDSockChannelPCvi);
#ifdef SKIP_ASM
extern "C" int NetGameLinkSend(NetGameLinkRefT *, void *, int);

/**
 * Sends one game packet over the channel's NetGameLink.
 *
 * Only while connected (mState 2) with no channel error: wraps the payload in a kind-5 packet whose length
 * byte (byte 3) holds the low 8 bits of @p size. Nothing checks that @p size fits the 0x104 bytes after the
 * header of the stack packet.
 *
 * @param data  payload to send
 * @param size  payload size in bytes; 0 or less sends nothing
 * @return true when NetGameLinkSend reports a positive result
 */
bool cDSockChannel::writePacket(const void* data, int size)
{
    char buf[264];
    if (mState != kState_Connected) return false;
    int error = mError;
    if (error != 0) return false;
    if (size > 0) {
        buf[2] = 5;
        buf[3] = size;
        MEM_copy(buf + 4, data, size);
        return error < NetGameLinkSend(mGameLink, buf, 1);
    }
    return false;
}
#endif

//100%
INCLUDE_ASM("online/dsockchannel", cDSockChannel_listen);
#ifdef SKIP_ASM
extern "C" NetGameUtilRefT *NetGameUtilCreate_6860() __asm__("NetGameUtilCreate");
extern "C" int NetGameUtilConnect_6860(NetGameUtilRefT *, int, void *) __asm__("NetGameUtilConnect");

/**
 * Starts listening for the peer's game connection on "addr:port:port".
 *
 * Disconnects first (virtual slot 2), opens the channel (cCommChannel::channelOpen, channelOpen), creates a NetGameUtil
 * (NetGameUtilCreate) into mGameUtil and, if that worked, starts it in mode 0x101 (On Tour's listen) on the
 * formatted address and sets mState to 1 (connecting). Unlike connect, it leaves mError as it was.
 *
 * @param addr  peer address (dotted-decimal string)
 * @param port  port; only the low 16 bits are used, written twice into the address
 */
void cDSockChannel::listen(int addr, int port)
{
    int n = port & 0xFFFF;
    char buf[0x100];
    disconnect();
    channelOpen();
    NetGameUtilRefT *gameUtil = NetGameUtilCreate_6860();
    mGameUtil = gameUtil;
    if (gameUtil != 0) {
        sprintf(buf, "%s:%d:%d", addr, n, n);
        NetGameUtilConnect_6860(mGameUtil, 257, buf);
        mState = kState_Connecting;
    }
}
#endif

//100%
INCLUDE_ASM("online/dsockchannel", cDSockChannel_connect);
#ifdef SKIP_ASM
extern "C" NetGameUtilRefT *NetGameUtilCreate_68F8() __asm__("NetGameUtilCreate");
extern "C" int NetGameUtilConnect_68F8(NetGameUtilRefT *, int, void *) __asm__("NetGameUtilConnect");

/**
 * Starts connecting to the peer's game link at "addr:port:port".
 *
 * Clears mError, disconnects (virtual slot 2), opens the channel (cCommChannel::channelOpen, channelOpen), creates a
 * NetGameUtil (NetGameUtilCreate) into mGameUtil and, if that worked, starts it in mode 0x102 (On Tour's connect)
 * on the formatted address and sets mState to 1 (connecting).
 *
 * @param addr  peer address (dotted-decimal string)
 * @param port  port; only the low 16 bits are used, written twice into the address
 */
void cDSockChannel::connect(int addr, int port)
{
    int n = port & 0xFFFF;
    char buf[0x100];
    mError = 0;
    disconnect();
    channelOpen();
    NetGameUtilRefT *gameUtil = NetGameUtilCreate_68F8();
    mGameUtil = gameUtil;
    if (gameUtil != 0) {
        sprintf(buf, "%s:%d:%d", addr, n, n);
        NetGameUtilConnect_68F8(mGameUtil, 258, buf);
        mState = kState_Connecting;
    }
}
#endif

//100%
INCLUDE_ASM("online/dsockchannel", disconnect__13cDSockChannel);
#ifdef SKIP_ASM
extern "C" void NetGameUtilDestroy(NetGameUtilRefT *);

/**
 * Disconnects a DirtySock comm channel: closes it and destroys its game link and game util.
 *
 * Does nothing unless mState (+0x0C) is non-zero (connecting, connected or failed). Then cCommChannel::channelClose
 * clears mChannelOpen, mGameLink (+0x1C) is destroyed with NetGameLinkDestroy (NetGameLinkDestroy) and mGameUtil (+0x18)
 * with NetGameUtilDestroy (NetGameUtilDestroy), each set to 0 if present, and mState returns to 0 (closed). The disconnect
 * slot (2) of the channel's vtable.
 *
 */
void cDSockChannel::disconnect()
{
    if (mState != kState_Closed) {
        channelClose();
        NetGameLinkRefT *gameLink = mGameLink;
        if (gameLink != 0) {
            NetGameLinkDestroy((int*)gameLink);
            mGameLink = 0;
        }
        NetGameUtilRefT *gameUtil = mGameUtil;
        if (gameUtil != 0) {
            NetGameUtilDestroy(gameUtil);
            mGameUtil = 0;
        }
        mState = kState_Closed;
    }
}
#endif

//100%
INCLUDE_ASM("online/dsockchannel", update__13cDSockChannel);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
extern "C" void updateConnecting__13cDSockChannel(cDSockChannel* self);
extern "C" void updateConnected__13cDSockChannel(cDSockChannel* self);

/**
 * Advances the channel's connection state machine.
 *
 * State 1 (connecting) runs cDSockChannel::updateConnecting (updateConnecting) and state 2 (connected) runs
 * cDSockChannel::updateConnected(); the closed, timed-out and packet-error states (0, 3, 4) do nothing.
 */
void cDSockChannel::update()
{
    switch (mState) {
    case kState_Connecting:
        updateConnecting();
        break;
    case kState_Connected:
        updateConnected();
        break;
    case kState_Closed:
    case kState_TimedOut:
    case kState_PacketError:
        break;
    }
}
#endif

//100%
INCLUDE_ASM("online/dsockchannel", updateConnecting__13cDSockChannel);
#ifdef SKIP_ASM
extern "C" NetGameLinkRefT *NetGameLinkCreate(void *, int, int);
extern "C" void *NetGameUtilComplete(NetGameUtilRefT *);

/**
 * Checks whether a DirtySock channel's pending connection has completed.
 *
 * When NetGameUtilComplete (on the utility object at +0x18) returns a connection, it creates a game link on it (NetGameLinkCreate
 * with 0 and 9084) at +0x1C and, when that worked, sets the state (+0xC) to 2.
 *
 */
void cDSockChannel::updateConnecting()
{
    void *commRef = NetGameUtilComplete(mGameUtil);
    if (commRef != 0) {
        NetGameLinkRefT *gameLink = NetGameLinkCreate(commRef, 0, 9084);
        mGameLink = gameLink;
        if (gameLink != 0) {
            mState = kState_Connected;
        }
    }
}
#endif

//100%
INCLUDE_ASM("online/dsockchannel", updateConnected__13cDSockChannel);
#ifdef SKIP_ASM
extern "C" NetGameLinkStatT* NetGameLinkStatus(NetGameLinkRefT* link);

/**
 * Checks a connected channel's link health and smooths its latency.
 *
 * Reads the NetGameLink status (NetGameLinkStatus): a gap over 30000 between its tick and rcvdlast (probably
 * ms since the last receive) sets state 3, isopen 0 (link lost) disconnects; both set mError.
 * Otherwise mLatency = (4 * mLatency + late) / 5, the link latency (late, ms) in seconds capped at 1, and a pending
 * mPacketError then sets state 4 and mError.
 *
 */
void cDSockChannel::updateConnected()
{
    NetGameLinkStatT* st = NetGameLinkStatus(mGameLink);
    if (st) {
        if ((int)(st->tick - st->rcvdlast) > 30000) {
            mState = kState_TimedOut;
            mError = 1;
            return;
        }
        if (st->isopen == 0) {
            disconnect();
            mError = 1;
            return;
        }
        float latency = (float)st->late * 0.001f;
        if (latency > 1.0f) latency = 1.0f;
        mLatency = (mLatency * 4.0f + latency) * 0.2f;
    }
    if (mPacketError) {
        mState = kState_PacketError;
        mError = 1;
    }
}
#endif

//100%
INCLUDE_ASM("online/dsockchannel", getLatency__C13cDSockChannel);
#ifdef SKIP_ASM
/**
 * Returns the channel's smoothed link latency.
 *
 * Reads mLatency (+0x10), which cDSockChannel::updateConnected averages from the link's ping ((4 * old + new) / 5,
 * capped at 1 s; 0.1 after construction). The getLatency slot (5) of the channel's vtable.
 *
 * @return the latency in seconds
 */
float cDSockChannel::getLatency() const
{
    return (mLatency);
}
#endif
