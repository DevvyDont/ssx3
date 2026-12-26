#include "common.h"
#include "ui/uistate.h"
#include "online/commchannel.h"
#include "online/buddyman.h"
#include "be/beintnetwork.h"
#include "online/commsystem.h"
#include "online/dsockchannel.h"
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
#include "ealib/threads.h"
#include "fe/ovstate.h"
#include "seg/dirtynet.h"

//100%
INCLUDE_ASM("online/commsystem", cCommSystem_construct);
#ifdef SKIP_ASM
// PORT: the game's operator new is cMemMan_alloc(size, tag, flags, 0); bound by asm label

/**
 * Creates the comm system singleton: allocates 0x34 bytes tagged "cCommSystem" and constructs it.
 *
 * Stores the result in cCommSystem_mCommSystem without checking for an existing one; cCommSystem::destroy destroys
 * it.
 */
extern "C" void cCommSystem_construct(void) {
    cCommSystem_mCommSystem = new ("cCommSystem", 0x20000000, 0) cCommSystem;
}
#endif

//100%
INCLUDE_ASM("online/commsystem", destroy__11cCommSystem);
#ifdef SKIP_ASM
/**
 * Destroys the online connection manager, if there is one.
 *
 * Deletes cCommSystem_mCommSystem (its destructor, then the free) and clears the pointer.
 * cFEStateMainMenu::onCreateScreen and the debug menu screen call it.
 */
void cCommSystem::destroy() {
    if (cCommSystem_mCommSystem != 0) {
        delete cCommSystem_mCommSystem;
        cCommSystem_mCommSystem = 0;
    }
}
#endif

//100%
INCLUDE_ASM("online/commsystem", __11cCommSystem);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
extern "C" void ccs_6448(void *, int, int) __asm__("MEM_fill");
extern "C" void ccs_3B18(void *) __asm__("NetConnStartup");
extern char str_www_ea_com[];
/**
 * Constructs the comm system: its message-element pool, the channel slot and an idle net connection.
 *
 * Creates the pool mutex, allocates the zeroed 0xFC00-byte "Comm pool" and links its 256 tCommMsgElem entries
 * into the free list, clears the channel slot and cCommSystem_mNumNetConn, sets mActiveNetConn to -1 and
 * mNetConnState and mInterfaceType to 1, then sends the IOP's 'netw'/'crea' request
 * (NetConnStartup("www.ea.com")).
 */
cCommSystem::cCommSystem()
{
    int k;
    int i;
    MUTEX_create(mCommMsgAllocMutex);
    ccs_6448(mChannels, 0, 4);
    mPool = (tCommMsgElem *)operator_new(0xFC00, "Comm pool", 0x20000000, 0);
    ccs_6448(mPool, 0, 0xFC00);
    mFree = mPool;
    for (k = 0; k < 255; k++) {
        mPool[k].mNext = &mPool[k + 1];
    }
    for (i = 0; i < 1; i++) {
        mChannels[i] = 0;
    }
    cCommSystem_mNumNetConn = 0;
    mActiveNetConn = -1;
    mNetConnTimeOut = 0;
    mNetConnError = 0;
    mBroadBand = 0;
    mInterfaceType = 1;
    mNetConnState = kNetConn_Idle;
    ccs_3B18(str_www_ea_com);
}
#endif

//100%
INCLUDE_ASM("online/commsystem", _$_11cCommSystem);
#ifdef SKIP_ASM
/**
 * Destroys the comm system: deletes its pool mutex and frees the message-element pool.
 *
 * Clears mPool and mFree; it does not close the channel.
 */
cCommSystem::~cCommSystem()
{
    MUTEX_destroy(&mCommMsgAllocMutex[0]);
    void *blockPool = mPool;
    if (blockPool != 0) {
        cMemMan_free(blockPool);
    }
    mPool = 0;
    mFree = 0;
}
#endif

//100%
INCLUDE_ASM("online/commsystem", getSignature__11cCommSystem);
#ifdef SKIP_ASM
/**
 * Returns the build signature that online peers compare.
 *
 * The lobby code rejects another player whose message carries a different signature.
 *
 * @return the string "NA_R_F004" (str_NA_R_F004_b)
 */
char* cCommSystem::getSignature() {
    return "NA_R_F004";
}
#endif

//100%
INCLUDE_ASM("online/commsystem", update__11cCommSystem);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
extern "C" int NetConnConnect(void* params, int a);
extern "C" void netConnFailed__11cCommSystemi(cCommSystem* self, int reason);
extern "C" void cCommSystem_netConnLocalAddr(cCommSystem* self, int* out);
// cCommSystem::mNetConns: the 'netw'/'list' reply buffer (cCommSystem_netConnQuery), 10 entries of 0x100 bytes; +0x80
// is an entry's name field

/**
 * Runs the online connection manager: brings the network interface up and updates the channels.
 *
 * Calls NetConnIdle, then by the state (+0x20): in 2 (connect requested), once the 'onln' status is 0 it starts the
 * selected configuration (NetConnConnect with the name at +0x80 of its cCommSystem::mNetConns entry) and moves to 3. In
 * 3, once 'onln' and 'host' are set it moves to 4 with an 1800-frame timeout and stores the 'type' status (+0x30) and a
 * 'bbnd' answer of 1 (+0x2C); a 'conn' status starting with '-' fails the connection (cCommSystem::netConnFailed). In 4 it moves to
 * 5 once cCommSystem_netConnLocalAddr reports a local address. In 5 each channel gets its virtual update. The timeout (+0x24) counts
 * down every call and fails the connection with 'time' when it runs out.
 */
void cCommSystem::update()
{
    int i;
    NetConnIdle();
    switch (mNetConnState) {
    case kNetConn_None:
    case kNetConn_Idle:
    case kNetConn_Failed:
        break;
    case kNetConn_ConnectRequested:
        if (NetConnStatus('onln', 0, 0) == 0) {
            NetConnConnect(cCommSystem::mNetConns + 0x80 + (mActiveNetConn << 8), 0);
            mNetConnState = kNetConn_Starting;
        }
        break;
    case kNetConn_Starting: {
        if (NetConnStatus('onln', 0, 0) != 0 && NetConnStatus('host', 0, 0) != 0) {
            mNetConnState = kNetConn_WaitingForAddress;
            mNetConnTimeOut = 1800;
            mInterfaceType = NetConnStatus('type', 0, 0);
            int bb = NetConnStatus('bbnd', 0, 0);
            if (bb == 1) {
                mBroadBand = bb;
            }
        }
        int conn = NetConnStatus('conn', 0, 0);
        if ((conn >> 24) == '-') {
            netConnFailed(conn);
            mNetConnTimeOut = 0;
        }
        break;
    }
    case kNetConn_WaitingForAddress: {
        int addr;
        netConnLocalAddr(&addr);
        if (addr != 0) {
            mNetConnTimeOut = 0;
            mNetConnState = kNetConn_Connected;
        }
        break;
    }
    case kNetConn_Connected:
        for (i = 0; i < 1; i++) {
            cCommChannel* channel = mChannels[i];
            if (channel != 0) {
                channel->update();
            }
        }
        break;
    }
    if (mNetConnTimeOut > 0) {
        mNetConnTimeOut--;
        if (mNetConnTimeOut <= 0) {
            netConnFailed('time');
            mNetConnTimeOut = 0;
        }
    }
}
#endif

//100%
INCLUDE_ASM("online/commsystem", cCommSystem_openDSockChannel);
#ifdef SKIP_ASM
/**
 * Creates and opens a DirtySock channel in the comm system's single channel slot.
 *
 * If the slot is free, allocates a 0x20-byte "cDSockChannel", constructs it and opens it on the address
 * "<a1>:<port>:<port>" with type 0x102 (cDSockChannel_connect) when @p isListener is set, or 0x101 (cDSockChannel_listen) otherwise.
 *
 * @param slots  the comm system's channel slots (only the first is used)
 * @param addr     peer address string
 * @param port     port; only the low 16 bits are used
 * @param isListener     the lobby's host flag (nonzero when this machine hosts)
 * @return the slot index (0), or -1 when the slot is already taken
 */
extern "C" int cCommSystem_openDSockChannel(void* self, const char* addr, unsigned short port, int isListener) {
    void** slots = (void**)self;
    int i;
    for (i = 0; i < 1; i++) {
        if (slots[i] == 0) {
            cDSockChannel* obj = (cDSockChannel*)cDSockChannel_cDSockChannel((cDSockChannel*)cMemMan_alloc(0x20,
                    "cDSockChannel", 0x20000000, 0));
            if (isListener != 0) {
                obj->connect((int)addr, port);
            } else {
                obj->listen((int)addr, port);
            }
            slots[i] = obj;
            return i;
        }
    }
    return -1;
}
#endif

//100%
INCLUDE_ASM("online/commsystem", closeChannel__11cCommSystemi);
#ifdef SKIP_ASM
/**
 * Closes and deletes one of the connection manager's channels.
 *
 * When the channel is open (mChannelOpen nonzero) it calls its virtual disconnect (cDSockChannel_vtbl slot 2), then
 * its virtual destructor with flags 3, and clears the slot. cRealFE::loadStartState and the game-connection code call
 * it.
 *
 * @param channelIndex  the channel slot
 */
void cCommSystem::closeChannel(int channelIndex)
{
    cCommChannel **slot = &mChannels[channelIndex];
    cCommChannel *channel = *slot;
    if (channel->mChannelOpen != 0) {
        channel->disconnect();
    }
    delete *slot;
    *slot = 0;
}
#endif

//100%
INCLUDE_ASM("online/commsystem", isChannelOpen__11cCommSystemi);
#ifdef SKIP_ASM
/**
 * Tells whether a channel slot of the connection manager holds a channel.
 *
 * @param channelIndex  the channel slot
 * @return true when the slot is set
 */
bool cCommSystem::isChannelOpen(int channelIndex)
{
    return mChannels[channelIndex] != 0;
}
#endif

//100%
INCLUDE_ASM("online/commsystem", isChannelConnected__C11cCommSystemi);
#ifdef SKIP_ASM
/**
 * Returns whether a channel is connected (the channel's virtual isConnected, slot 4 of cDSockChannel_vtbl).
 *
 * The channel slot is not checked for null. The debug lobby screens and the game-connection update call it.
 *
 * @param channelIndex  the channel slot
 * @return the channel's answer
 */
int cCommSystem::isChannelConnected(int channelIndex) const
{
    cCommChannel* obj = mChannels[channelIndex];
    return obj->isConnected();
}
#endif

//100%
INCLUDE_ASM("online/commsystem", getLatency__C11cCommSystemi);
#ifdef SKIP_ASM
/**
 * Returns a channel's latency (the channel's virtual getLatency, slot 5 of cDSockChannel_vtbl).
 *
 * cGameComm::update and cGameComm::getLatency use it.
 *
 * @param channelIndex  the channel slot
 * @return the latency
 */
float cCommSystem::getLatency(int channelIndex) const
{
    cCommChannel* obj = mChannels[channelIndex];
    return obj->getLatency();
}
#endif

//100%
INCLUDE_ASM("online/commsystem", readPacket__11cCommSystemiPvi);
#ifdef SKIP_ASM
/**
 * Reads a packet from a channel (the channel's virtual readPacket, slot 7 of cDSockChannel_vtbl).
 *
 * cGameComm::updateReadQueue reads the game packets with it.
 *
 * @param channelIndex  the channel slot
 * @param data  the buffer
 * @param maxSize  the buffer size
 * @return the channel's result: nonzero when a packet was read
 */
int cCommSystem::readPacket(int channelIndex, void *data, int maxSize)
{
    cCommChannel* obj = mChannels[channelIndex];
    return obj->readPacket(data, maxSize);
}
#endif

//100%
INCLUDE_ASM("online/commsystem", writePacket__11cCommSystemiPCvi);
#ifdef SKIP_ASM
/**
 * Writes a packet to a channel (the channel's virtual writePacket, slot 8 of cDSockChannel_vtbl).
 *
 * cGameComm::writePacket, cGameComm::updateWriteQueue and the game-connection code send with it.
 *
 * @param channelIndex  the channel slot
 * @param data  the packet
 * @param size  its size in bytes
 * @return the channel's result: nonzero when the packet was taken
 */
int cCommSystem::writePacket(int channelIndex, const void *data, int size)
{
    cCommChannel* obj = mChannels[channelIndex];
    return obj->writePacket(data, size);
}
#endif

//100%
INCLUDE_ASM("online/commsystem", getError__C11cCommSystemi);
#ifdef SKIP_ASM
/**
 * Tells whether the connection or a channel has failed.
 *
 * Returns 1 when the connection error (+0x28, set by cCommSystem::netConnFailed) is set, otherwise the channel's error word (+4).
 *
 * @param channelIndex  the channel slot
 * @return nonzero on an error
 */
int cCommSystem::getError(int channelIndex) const
{
    if (mNetConnError != 0) {
        return 1;
    }
    return mChannels[channelIndex]->mError;
}
#endif

//100%
INCLUDE_ASM("online/commsystem", allocCommMsgElem__11cCommSystem);
#ifdef SKIP_ASM
/**
 * Takes a message element from the connection manager's pool.
 *
 * Pops the head of the free list (+0x18) with the mutex at +4 held and clears the element's link word. There is no
 * check for an empty list. Nothing in the build calls it.
 *
 * @return the element
 */
tCommMsgElem * cCommSystem::allocCommMsgElem()
{
    void *mutex = &mCommMsgAllocMutex;
    MUTEX_lock(mutex);
    tCommMsgElem *node = mFree;
    mFree = node->mNext;
    MUTEX_unlock(mutex);
    node->mNext = 0;
    return node;
}
#endif

//100%
INCLUDE_ASM("online/commsystem", freeCommMsgElem__11cCommSystemP12tCommMsgElem);
#ifdef SKIP_ASM
/**
 * Returns a message element to the connection manager's pool.
 *
 * With the mutex at +4 held it clears the element's size (+4) and offset (+8) and pushes it onto the free list (+0x18).
 * Nothing in the build calls it.
 *
 * @param node  the element
 */
void cCommSystem::freeCommMsgElem(tCommMsgElem* node)
{
    void *mutex = (char*)&mCommMsgAllocMutex;
    MUTEX_lock(mutex);
    void *head = mFree;
    node->mSize = 0;
    node->mNext = (tCommMsgElem*)head;
    node->mOffset = 0;
    mFree = (tCommMsgElem*)node;
    MUTEX_unlock(mutex);
}
#endif

//100%
INCLUDE_ASM("online/commsystem", cCommSystem_netConnQuery);
#ifdef SKIP_ASM
extern "C" int NetConnQuery_5F20(const char *, void *, int) __asm__("NetConnQuery");

/**
 * Reads the list of network configurations into cCommSystem::mNetConns.
 *
 * Asks for up to 10 entries (NetConnQuery with @p listParam and the 0x100-byte records of cCommSystem::mNetConns) and
 * stores the count in cCommSystem_mNumNetConn. The debug menu screen and cFEStateNetConfig::loadConfigs call it.
 *
 * @param commSystem  the connection manager (not used)
 * @param listParam  passed to NetConnQuery first
 * @return 1
 */
extern "C" int cCommSystem_netConnQuery(void *commSystem, const char* listParam) {
    cCommSystem_mNumNetConn = NetConnQuery_5F20(listParam, cCommSystem::mNetConns, 10);
    return 1;
}
#endif

//100%
INCLUDE_ASM("online/commsystem", netConnConnect__11cCommSystemi);
#ifdef SKIP_ASM
extern "C" void netConnDisconnect__11cCommSystem(cCommSystem*);

/**
 * Starts bringing the network interface up with one of the listed configurations.
 *
 * Disconnects first (cCommSystem::netConnDisconnect), stores the configuration index (+0x1C), sets the interface type (+0x30) to 1, the
 * timeout (+0x24) to 9000 frames, the state (+0x20) to 2 (connect requested, see cCommSystem::update) and clears the
 * broadband flag (+0x2C).
 *
 * @param configIndex  the cCommSystem::mNetConns entry
 */
void cCommSystem::netConnConnect(int configIndex)
{
    netConnDisconnect();
    mActiveNetConn = configIndex;
    mInterfaceType = 1;
    mNetConnTimeOut = 9000;
    mNetConnState = kNetConn_ConnectRequested;
    mBroadBand = 0;
}
#endif

//100%
INCLUDE_ASM("online/commsystem", netConnDisconnect__11cCommSystem);
#ifdef SKIP_ASM
/**
 * Takes the network interface down.
 *
 * When a configuration is active (+0x1C not negative) it clears it to -1 and stops it (NetConnDisconnect). Then it
 * clears the timeout (+0x24) and the error (+0x28) and sets the state (+0x20) to 1, idle.
 *
 */
void cCommSystem::netConnDisconnect()
{
    if (mActiveNetConn >= 0) {
        mActiveNetConn = -1;
        NetConnDisconnect();
    }
    mNetConnTimeOut = 0;
    mNetConnState = kNetConn_Idle;
    mNetConnError = 0;
}
#endif

//100%
INCLUDE_ASM("online/commsystem", netConnFailed__11cCommSystemi);
#ifdef SKIP_ASM
/**
 * Records a failed connection.
 *
 * Stops the active configuration as cCommSystem::netConnDisconnect does, stores @p errorCode (+0x28), sets the state (+0x20) to 6 and
 * clears the timeout. cCommSystem::update calls it with the 'conn' status or 'time'.
 *
 * @param errorCode  the error ('time' or a status starting with '-')
 */
void cCommSystem::netConnFailed(int errorCode)
{
    if (mActiveNetConn >= 0) {
        mActiveNetConn = -1;
        NetConnDisconnect();
    }
    mNetConnError = errorCode;
    mNetConnState = kNetConn_Failed;
    mNetConnTimeOut = 0;
}
#endif

//100%
INCLUDE_ASM("online/commsystem", cCommSystem_netConnLocalAddr);
#ifdef SKIP_ASM
/**
 * Reads the console's local network address.
 *
 * Stores the 'addr' status (NetConnStatus) in @p localAddr when any of its upper 24 bits is set, otherwise 0.
 *
 * @param localAddr  receives the address, or 0
 */
void cCommSystem::netConnLocalAddr(int *localAddr)
{
    int temp_2;

    *localAddr = 0;
    temp_2 = NetConnStatus('addr', 0, 0);
    if (temp_2 & 0xFFFFFF00) {
        *localAddr = temp_2;
    }
}
#endif
