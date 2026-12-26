#include "common.h"
#include "be/beinterface.h"
#include "online/privatemessage.h"
#include "util/bxps2memcard.h"
#include "be/beintoption.h"
#include "online/commchannel.h"
#include "online/onlineevent.h"
#include "online/setupman.h"
#include "online/connman.h"
#include "online/buddyman.h"
#include "online/lobbyman.h"
#include "be/beintnewrace.h"
#include "be/beintnetwork.h"
#include "online/commsystem.h"
#include "online/gamecomm.h"
#include "main/ssxapp.h"
#include "main/loadscreens.h"
#include "placementnew.h"
#include "be/be.h"
#include "be/beintplayer.h"
#include "be/beintstat.h"
#include "bx/memnew.h"
#include "bx/memory.h"
#include "ealib/mem.h"
#include "fe/debugfe.h"
#include "fe/fereal.h"
#include "fe/ovstate.h"

#ifdef SKIP_ASM
void* operator new(unsigned int size, const char* tag, unsigned int flags, int d) __asm__("cMemMan_alloc");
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

extern "C" int BuddyMan_isLoggedIn(void* p);
// Queue a simple tag message {type, online_Event_vtbl vtable} on the session's list.
static inline void postMsg(LobbyMan* self, int type)
{
    online_Event* m = new ("NetEvent", 0x20000000, 0) online_Event(type);
    online_Event* mp = m;
    EventList_insert(self->mEventList.mpHead, mp);
}

extern "C" void destroyInstance__9cSetupMan(void);
extern "C" void createInstance__9cSetupManiii(int a1, int a2, int a3);
extern "C" void update__9cSetupMan(cSetupMan* self);
#endif

//100%
INCLUDE_ASM("online/setupman", createInstance__9cSetupManiii);
#ifdef SKIP_ASM
extern "C" void* __9cSetupManiii(cSetupMan* self, int a1, int a2, int a3);

/**
 * Creates the online setup manager cSetupMan::mSetupMan: allocates 300 bytes (tag "cSetupMan") and constructs it with
 * cSetupMan::cSetupMan().
 *
 * @param channel  comm channel index (from the game-connection manager)
 * @param isHost  non-zero on the host
 * @param ranked  bIsRankedGame from the network options
 */
void cSetupMan::createInstance(int channel, int isHost, int ranked)
{
    cSetupMan::mSetupMan = new ("cSetupMan", 0x20000000, 0) cSetupMan(channel, isHost, ranked);
}
#endif

//100%
INCLUDE_ASM("online/setupman", destroyInstance__9cSetupMan);
#ifdef SKIP_ASM
extern "C" void _$_9cSetupMan(cSetupMan* self, int flags);

/**
 * Destroys the online setup manager cSetupMan::mSetupMan, if any (cSetupMan::~cSetupMan() with flags 3), and clears the
 * pointer.
 */
void cSetupMan::destroyInstance()
{
    if (cSetupMan::mSetupMan != 0) {
        delete (cSetupMan*)cSetupMan::mSetupMan;
        cSetupMan::mSetupMan = 0;
    }
}
#endif

//100%
INCLUDE_ASM("online/setupman", __9cSetupManiii);
#ifdef SKIP_ASM
extern "C" void* MEM_fill(void* dst, int value, int size);

/**
 * Constructs the online setup manager (the 300-byte "cSetupMan" object cSetupMan::createInstance allocates).
 *
 * Sets the state (+0x0) to 1, clears the pending receive buffer (+0x4), both 32-slot packet queues (receive: counts at
 * +0x8/+0xC, slots at +0x10; send: counts at +0x90/+0x94, slots at +0x98) and the words at +0x118/+0x11C, and stores
 * the arguments.
 *
 * @param channel  comm channel index; stored at +0x120
 * @param isHost   non-zero on the host; stored at +0x124
 * @param ranked       bIsRankedGame; stored at +0x128 (cSetupMan::sendCharacterMessage() then sends flat attributes)
 */
cSetupMan::cSetupMan(int channel, int isHost, int ranked)
{
    mState = 1;
    mChannel = channel;
    mIsHost = isHost;
    mPacketCache = 0;
    unk_118 = 0;
    unk_11C = 0;
    mReadQueue.mHead = 0;
    mReadQueue.mTail = 0;
    mRanked = ranked;
    MEM_fill(&mReadQueue.mQueue[0], 0, 0x80);
    mWriteQueue.mHead = 0;
    mWriteQueue.mTail = 0;
    MEM_fill(&mWriteQueue.mQueue[0], 0, 0x80);
}
#endif

//100%
INCLUDE_ASM("online/setupman", _$_9cSetupMan);
#ifdef SKIP_ASM
extern "C" void freePacket__9cSetupManP15tGameCommPacket(cSetupMan* self, int* p);

struct sRing_264138
{
    int end;
    int head;
    int* q[32];
};


static inline int* PeekA_264138(cSetupMan* o)
{
    if ((*(sRing_264138*)&o->mReadQueue).head < (*(sRing_264138*)&o->mReadQueue).end)
        return (*(sRing_264138*)&o->mReadQueue).q[(*(sRing_264138*)&o->mReadQueue).head % 32];
    return 0;
}

static inline int* PopA_264138(cSetupMan* o)
{
    int h = (*(sRing_264138*)&o->mReadQueue).head++;
    return (*(sRing_264138*)&o->mReadQueue).q[h % 32];
}

static inline int* PeekB_264138(cSetupMan* o)
{
    if ((*(sRing_264138*)&o->mWriteQueue).head < (*(sRing_264138*)&o->mWriteQueue).end)
        return (*(sRing_264138*)&o->mWriteQueue).q[(*(sRing_264138*)&o->mWriteQueue).head % 32];
    return 0;
}

static inline int* PopB_264138(cSetupMan* o)
{
    int h = (*(sRing_264138*)&o->mWriteQueue).head++;
    return (*(sRing_264138*)&o->mWriteQueue).q[h % 32];
}

/**
 * Destroys the online setup manager: frees the pending receive buffer and every packet still in its two queues.
 *
 * Each packet goes to cSetupMan::freePacket(); the state is then set to 1 and the object freed when bit 0 of g++'s delete flag is set.
 */
cSetupMan::~cSetupMan()
{
    cSetupMan* self = this;
    if (((int*)self->mPacketCache) != 0)
        self->freePacket(((int*)self->mPacketCache));
    while (PeekA_264138(self) != 0)
        self->freePacket(PopA_264138(self));
    while (PeekB_264138(self) != 0)
        self->freePacket(PopB_264138(self));
    self->mState = 1;
}
#endif

//100%
INCLUDE_ASM("online/setupman", update__9cSetupMan);
#ifdef SKIP_ASM
extern "C" void receivePackets__9cSetupMan(cSetupMan* self);
extern "C" void flushSendQueue__9cSetupMan(cSetupMan* p);
extern "C" void highlightCharacter__9cSetupMani(cSetupMan* self, int a1);
int cBENewPlayerInterface_getPlayerCharID(void* self, int i) __asm__("getPlayerCharID__C21cBENewPlayerInterfacei");
extern "C" void handleOpponentConfirm__9cSetupMani(cSetupMan* self, int rider);

static inline void* Mgr_42B8()
{
    if (BuddyMan_mBuddyMan == 0)
        BuddyMan::createInstance();
    if (BuddyMan_isLoggedIn(BuddyMan_mBuddyMan) == 0)
        BuddyMan_mBuddyMan->reconnect();
    if (BuddyMan_mBuddyMan == 0)
        LobbyMan_mLobbyMan->disconnect();
    return BuddyMan_mBuddyMan;
}

// 0x14-byte session packet.
struct sMsg42B8 {
    unsigned int type;  // 0x0
    int a;              // 0x4
    int b;              // 0x8
    int c;              // 0xC
    int d;              // 0x10
};


static inline void post_42B8(LobbyMan* g, online_Event* msg)
{
    online_Event* mp = msg;
    EventList_insert(g->mEventList.mpHead, mp);
}


/**
 * Updates the online setup manager (cSetupMan::mSetupMan): pumps its packet queues and handles one message from the
 * peer.
 *
 * Pumps both queues (cSetupMan::receivePackets(), cSetupMan::flushSendQueue()). In state 5 or 10: when the game is ranked (+0x128) or the state
 * is 10, the host moves to state 12 and sends message 0xF; an unranked state 5 moves to 7 and posts an online::Event of
 * type 246. Then it pops one 20-byte message (cSetupMan::readMessage()): 0xF moves to state 13 (the client first answers 0xF and
 * sets 12); 0x10 stores the peer's rank as LobbyMan's mOpponentStats and sends our character pick (cSetupMan::highlightCharacter()).
 * Other types go by role and phase (state below 7 or not) to per-type handlers: host 1/3/5 (cSetupMan::handleOpponentHighlight,
 * cSetupMan::handleOpponentConfirm, cSetupMan::handleOpponentUnconfirm) or 7/9/11/13 (cSetupMan::handleClientBragRow .. cSetupMan::handleClientBragUnlock); client 0..5 (cSetupMan::handleHostCharPick,
 * cSetupMan::handleCharPickEcho ..) or 6..13 (cSetupMan::handleHostBragRow .. cSetupMan::handleBragUnlockMessage). 0xF8 and 250 (abort) set state 11, remove a pending
 * challenge from mOpponent (BuddyMan::declineChallenge()) and pass the type to LobbyMan::leaveGame. Likely bug: the 0x10 case block-copies
 * a tLobbyStats of which only mRank is set, so the other four fields get stack garbage.
 *
 */
void cSetupMan::update()
{
    cSetupMan* self = this;
    sMsg42B8 msg;
    self->receivePackets();
    self->flushSendQueue();
    int st = self->mState;
    if (st == 5 || st == 10) {
        if (self->mRanked != 0 || st == 10) {
            if (self->mIsHost != 0) {
                self->mState = 12;
                msg.type = 0xF;
                msg.a = 0;
                msg.b = 0;
                sendMessage__9cSetupManPCvi(self, &msg, 20);
            }
        } else {
            self->mState = 7;
            LobbyMan* lobbyMan = LobbyMan_mLobbyMan;
            online_Event* netEvent = new ("NetEvent", 0x20000000, 0) online_Event(246);
            post_42B8(lobbyMan, netEvent);
        }
    }
    if (self->readMessage(&msg, 20) == 0)
        return;
    if (msg.type == 0xF) {
        if (self->mIsHost == 0) {
            self->mState = 0xC;
            sMsg42B8 reply;
            reply.type = 0xF;
            reply.a = 0;
            reply.b = 0;
            sendMessage__9cSetupManPCvi(self, &reply, 20);
        }
        self->mState = 13;
        return;
    }
    if (msg.type == 0x10) {
        tLobbyStats info;
        ((int*)&info.mRank)[0] = msg.a;
        (*(&LobbyMan_mLobbyMan->mOpponentStats)) = info;
        self->highlightCharacter(cBENewPlayerInterface_getPlayerCharID(SSXApp->BE->getInterface(1), 0));
        return;
    }
    if (self->mIsHost != 0) {
        if (self->mState < 7) {
            switch (msg.type) {
            case 1: self->handleOpponentHighlight(msg.a, (const unsigned char*)&msg.c); break;
            case 3: self->handleOpponentConfirm(msg.a); break;
            case 5: self->handleOpponentUnconfirm(); break;
            case 0xF8:
            case 250: {
                self->mState = 11;
                if (((BuddyMan*)Mgr_42B8())->hasChallengeFrom(LobbyMan_mLobbyMan->mOpponent.Str) != 0)
                    ((BuddyMan*)Mgr_42B8())->declineChallenge(LobbyMan_mLobbyMan->mOpponent.Str);
                LobbyMan_mLobbyMan->leaveGame(msg.type);
                break;
            }
            }
        } else {
            switch (msg.type) {
            case 7: self->handleClientBragRow(msg.a); break;
            case 9: self->handleClientBragRule(msg.a, msg.b); break;
            case 11: self->handleClientBragLock(); break;
            case 13: self->handleClientBragUnlock(); break;
            case 0xF8:
            case 250: {
                self->mState = 11;
                if (((BuddyMan*)Mgr_42B8())->hasChallengeFrom(LobbyMan_mLobbyMan->mOpponent.Str) != 0)
                    ((BuddyMan*)Mgr_42B8())->declineChallenge(LobbyMan_mLobbyMan->mOpponent.Str);
                LobbyMan_mLobbyMan->leaveGame(msg.type);
                break;
            }
            }
        }
    } else {
        if (self->mState < 7) {
            switch (msg.type) {
            case 1: self->handleCharPickEcho(msg.a, msg.b); break;
            case 3: self->handleCharConfirmEcho(msg.a, msg.b); break;
            case 5: self->handleWithdrawEcho(msg.b); break;
            case 0: self->handleHostCharPick(msg.a, msg.b, &msg.c); break;
            case 2: self->handleHostCharConfirm(msg.a, msg.b); break;
            case 4: self->handleHostWithdraw(msg.b); break;
            case 0xF8:
            case 250: {
                self->mState = 11;
                if (((BuddyMan*)Mgr_42B8())->hasChallengeFrom(LobbyMan_mLobbyMan->mOpponent.Str) != 0)
                    ((BuddyMan*)Mgr_42B8())->declineChallenge(LobbyMan_mLobbyMan->mOpponent.Str);
                LobbyMan_mLobbyMan->leaveGame(msg.type);
                break;
            }
            }
        } else {
            switch (msg.type) {
            case 6: self->handleHostBragRow(msg.a); break;
            case 7: self->handleBragRowMessage(msg.a); break;
            case 8: self->handleHostBragRule(msg.a, msg.b); break;
            case 9: self->handleBragRuleMessage(msg.a, msg.b); break;
            case 10: self->handleHostBragLock(msg.a); break;
            case 11: self->handleBragLockAnswer(msg.a); break;
            case 0xC: self->handleHostBragUnlock(msg.a); break;
            case 13: self->handleBragUnlockMessage(msg.a); break;
            case 0xF8:
            case 250: {
                self->mState = 11;
                if (((BuddyMan*)Mgr_42B8())->hasChallengeFrom(LobbyMan_mLobbyMan->mOpponent.Str) != 0)
                    ((BuddyMan*)Mgr_42B8())->declineChallenge(LobbyMan_mLobbyMan->mOpponent.Str);
                LobbyMan_mLobbyMan->leaveGame(msg.type);
                break;
            }
            }
        }
    }
}
#endif

//100%
INCLUDE_ASM("online/setupman", allocPacket__9cSetupMan);
#ifdef SKIP_ASM
/**
 * Allocates a 0xF0-byte buffer for one setup packet (tag "tGameCommPacket").
 *
 * The C declares no parameters; callers pass the setup manager in the first argument register, which is ignored.
 *
 * @return the new buffer
 */
void* cSetupMan::allocPacket()
{
    return cMemMan_alloc(0xF0, "tGameCommPacket", 0x20000000, 0);
}
#endif


//100%
INCLUDE_ASM("online/setupman", freePacket__9cSetupManP15tGameCommPacket);
#ifdef SKIP_ASM
/**
 * Frees a setup packet buffer (operator delete).
 *
 * @param packet  the buffer to free
 */
void cSetupMan::freePacket(int* packet)
{
    operator_delete(packet);
}
#endif

//100%
INCLUDE_ASM("online/setupman", readMessage__9cSetupManPvi);
#ifdef SKIP_ASM
/**
 * Pops the oldest received packet of the setup manager and copies its payload out.
 *
 * Receive queue mReadQueue (pushed at mHead, popped at mTail). First pumps the channel (receivePackets). Copies the
 * packet's mSize (header included) minus 4 bytes from mData into @p dst, then frees the packet. Quirk: @p size is
 * never checked (update passes 20), so a larger packet would overrun the buffer.
 *
 * @param dst   receives the payload
 * @param size  the size of @p dst (unused)
 * @return the payload size, or 0 when the queue is empty
 */
int cSetupMan::readMessage(void* dst, int size)
{
    receivePackets();
    int tail = mReadQueue.mTail;
    if (tail != mReadQueue.mHead) {
        mReadQueue.mTail = tail + 1;
        tGameCommPacket* packet = mReadQueue.mQueue[tail % 32];
        int len = packet->mSize - 4;
        MEM_copy(dst, packet->mData, len);
        freePacket((int*)packet);
        return len;
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("online/setupman", receivePackets__9cSetupMan);
#ifdef SKIP_ASM
// PORT: cSetupMan::allocPacket is defined as f(void); this caller passes self in $a0.
void* cSetupMan_allocPacket_self(void* self) __asm__("allocPacket__9cSetupMan");

/**
 * Reads every pending packet from the setup manager's comm channel into its 32-slot receive queue.
 *
 * Allocates a 0xF0-byte buffer (cSetupMan::allocPacket()) as the pending one at +0x4 and fills it with cCommSystem::readPacket on
 * the channel (+0x120); each packet read is queued. It stops when the read returns nothing (freeing the unused buffer)
 * or when 31 packets are queued (keeping the filled buffer pending for the next call).
 *
 * @param setupMan  the setup manager (receive queue: tail +0x8, head +0xC, slots +0x10)
 */
// Fills the 32-entry receive queue until it is full or no packet is pending.
void cSetupMan::receivePackets()
{
    cSetupMan* self = this;
    tGameCommPacket* buf;
    while (self->mPacketCache != 0
           || (buf = (tGameCommPacket*)cSetupMan_allocPacket_self(self), self->mPacketCache = buf,
               cCommSystem_mCommSystem->readPacket(self->mChannel, buf, 0xF0) != 0))
    {
        bool full = self->mReadQueue.mHead - self->mReadQueue.mTail >= 0x1F;
        if (full)
            return;
        self->mReadQueue.mQueue[self->mReadQueue.mHead++ % 32] = self->mPacketCache;
        self->mPacketCache = 0;
    }
    operator_delete((int*)self->mPacketCache);
    self->mPacketCache = 0;
}
#endif

//100%
INCLUDE_ASM("online/setupman", flushSendQueue__9cSetupMan);
#ifdef SKIP_ASM
/**
 * Sends the setup manager's queued outgoing packets until the queue is empty or the channel refuses one.
 *
 * Each packet goes to cCommSystem::writePacket on the channel (+0x120) with its size (u16 at +0x2); a sent packet is
 * freed with cSetupMan::freePacket().
 *
 * @param setupMan  the setup manager (send queue: tail +0x90, head +0x94, slots +0x98)
 */
// Sends queued packets until the queue is empty or the channel refuses one.
void cSetupMan::flushSendQueue()
{
    cSetupMan* self = this;
    while (self->mWriteQueue.mTail != self->mWriteQueue.mHead)
    {
        tGameCommPacket* pkt;
        int head = self->mWriteQueue.mTail;
        if (head < self->mWriteQueue.mHead)
            pkt = self->mWriteQueue.mQueue[head % 32];
        else
            pkt = 0;
        if (cCommSystem_mCommSystem->writePacket(self->mChannel, pkt, pkt->mSize) == 0)
            return;
        self->mWriteQueue.mTail++;
        self->freePacket((int*)pkt);
    }
}
#endif

//100%
INCLUDE_ASM("online/setupman", sendMessage__9cSetupManPCvi);
#ifdef SKIP_ASM
/**
 * Sends a message to the peer through the setup manager's channel, queueing it when the channel is busy.
 *
 * Flushes the send queue first (cSetupMan::flushSendQueue()), then wraps @p src in a packet with a 4-byte header (kind 0, flags 0,
 * u16 size = @p len + 4) and offers it to cCommSystem::writePacket; when that refuses, a copy goes into a new 0xF0-byte
 * buffer at the tail of the send queue. Quirks: there is no check that the queue has room or that @p len fits 0xEC
 * bytes, and a new message can go out ahead of older ones still queued.
 *
 * @param setupMan  the setup manager (send queue: tail +0x90, slots +0x98; channel +0x120)
 * @param src       the message
 * @param len       message size in bytes
 * @return always 1
 */
// Flushes the send queue, then sends `len` bytes now or queues a copy for later.
int sendMessage__9cSetupManPCvi(void* setupMan, const void* src, int len)
{
    cSetupMan* self = (cSetupMan*)setupMan;
    self->flushSendQueue();
    tGameCommPacket pkt;
    pkt.mType = 0;
    pkt.mPlayerID = 0;
    pkt.mSize = len + 4;
    MEM_copy(pkt.mData, src, len);
    if (cCommSystem_mCommSystem->writePacket(self->mChannel, &pkt, pkt.mSize) != 0)
        return 1;
    tGameCommPacket* buf = (tGameCommPacket*)cSetupMan_allocPacket_self(self);
    MEM_copy(buf, &pkt, pkt.mSize);
    self->mWriteQueue.mQueue[self->mWriteQueue.mHead++ % 32] = buf;
    return 1;
}
#endif

//100%
INCLUDE_ASM("online/setupman", sendRank__9cSetupMan);
#ifdef SKIP_ASM
struct sTagMsg264CB8 {
    int type;          // 0x0
    int state;         // 0x4
    unsigned int id;   // 0x8
    int pad[2];
};

/**
 * Sends this player's lobby rank to the peer as setup message 0x10 (LobbyMan mStats.mRank in the first word).
 *
 * cGameConnMan::update calls it right after creating the setup manager, passing LobbyMan's mChallengeMessage in the second
 * argument register, which is ignored. cSetupMan::update() stores the peer's rank when the message arrives.
 */
void cSetupMan::sendRank()
{
    sTagMsg264CB8 msg;
    msg.state = LobbyMan_mLobbyMan->mStats.mRank;
    msg.type = 16;
    msg.id = 0;
    sendMessage__9cSetupManPCvi(this, &msg, sizeof(msg));
}
#endif

//100%
INCLUDE_ASM("online/setupman", applyMyCharacter__9cSetupMani);
#ifdef SKIP_ASM
/**
 * Applies this player's character choice: player 0's character in the player interface and MyCharacterID.
 *
 * Calls cBENewPlayerInterface::setPlayerCharID(0, @p charID) and the player interface's slot-1 virtual, stores @p
 * charID in the network options' MyCharacterID and calls the network interface's slot-1 virtual.
 *
 * @param charID  the chosen character
 */
void cSetupMan::applyMyCharacter(int charID)
{
    cBENewPlayerInterface* playerInterface = (cBENewPlayerInterface*)cBE::getBE()->getInterface(1);
    playerInterface->setPlayerCharID(0, charID);
    playerInterface->submit();
    cBEInterface* networkInterface = SSXApp->BE->getInterface(7);
    cBENetworkInterface_networkOpt.MyCharacterID = charID;
    networkInterface->submit();
}
#endif

//100%
INCLUDE_ASM("online/setupman", applyOpponentCharacter__9cSetupManiPCUc);
#ifdef SKIP_ASM
/**
 * Applies the opponent's character choice: player 1's character, OpponentCharacterID and its attributes.
 *
 * Calls cBENewPlayerInterface::setPlayerCharID(1, @p charID) and the player interface's slot-1 virtual, stores @p
 * charID in cBENetworkInterface_networkOpt.OpponentCharacterID and, when @p name is given, copies its 7 bytes into
 * oppCharacterAttributes (+0x4A8), then calls the network interface's slot-1 virtual.
 *
 * @param charID  the opponent's character
 * @param name    the opponent's 7 attribute bytes from the setup message, or 0
 */
void cSetupMan::applyOpponentCharacter(int charID, const unsigned char* name)
{
    cBENewPlayerInterface* playerIface = (cBENewPlayerInterface*)cBE::getBE()->getInterface(1);
    playerIface->setPlayerCharID(1, charID);
    playerIface->submit();
    cBEInterface* networkIface = SSXApp->BE->getInterface(7);
    cBENetworkInterface_networkOpt.OpponentCharacterID = charID;
    if (name != 0)
        __builtin_memcpy(cBENetworkInterface_networkOpt.oppCharacterAttributes, name, 7);
    networkIface->submit();
}
#endif

//100%
INCLUDE_ASM("online/setupman", sendCharacterMessage__9cSetupManiii);
#ifdef SKIP_ASM
struct sTagMsg264E50 {
    int type;                   // 0x0
    int rider;                  // 0x4
    int state;                  // 0x8
    unsigned char stats[7];     // 0xC
};

/**
 * Sends a character-select message to the peer with the rider's 7 attribute values.
 *
 * Builds a 20-byte message {@p type, @p rider, @p state, 7 bytes}: on a ranked game (+0x128 set) every attribute is 40,
 * otherwise they come from interface 3's getters cBEStatInterface::getHumanAccel, cBEStatInterface::getHumanEdging,
 * cBEStatInterface::getHumanSpeed, cBEStatInterface::getHumanSpin, cBEStatInterface::getHumanStability,
 * cBEStatInterface::getHumanToughness and cBEStatInterface::getHumanTrick (player 0, @p rider); then sends it with
 * sendMessage__9cSetupManPCvi().
 *
 * @param type   message type (cSetupMan::highlightCharacter, cSetupMan::confirmCharacter and cSetupMan::unconfirmCharacter send 0..5: pick, confirm and withdraw,
 *               host then client)
 * @param rider  the character id, or -1
 * @param state  the sender's setup state (0 for a client pick)
 */
void cSetupMan::sendCharacterMessage(int type, int rider, int state)
{
    sTagMsg264E50 msg;
    msg.type = type;
    msg.state = state;
    msg.rider = rider;
    cBEStatInterface* iface = (cBEStatInterface*)cBE::getBE()->getInterface(3);
    SSXApp->BE->getInterface(7);
    if (mRanked != 0) {
        int i;
        for (i = 0; i < 7; i++)
            msg.stats[i] = 40;
    } else {
        msg.stats[0] = iface->getHumanAccel(0, rider);
        msg.stats[1] = iface->getHumanEdging(0, rider);
        msg.stats[2] = iface->getHumanSpeed(0, rider);
        msg.stats[3] = iface->getHumanSpin(0, rider);
        msg.stats[4] = iface->getHumanStability(0, rider);
        msg.stats[5] = iface->getHumanToughness(0, rider);
        msg.stats[6] = iface->getHumanTrick(0, rider);
    }
    sendMessage__9cSetupManPCvi(this, &msg, sizeof(msg));
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("online/setupman", highlightCharacter__9cSetupMani);
#ifdef SKIP_ASM
/**
 * Sends this player's highlighted character to the peer during online character select.
 *
 * Ignored in state 12. The host moves state 1 to 2, applies the pick (cSetupMan::applyMyCharacter()) and sends message 0; a client
 * only sends message 1. cFEStateOnlineCharacterSelect::onWidgetEvent calls it, and cSetupMan::update when the peer's
 * rank arrives.
 *
 * @param rider  the character id
 */
void cSetupMan::highlightCharacter(int rider)
{
    int state = *(int*)this;
    if (state == 0xC) {
        return;
    }
    if (mIsHost != 0) {
        if (state == 1) {
            *(int*)this = 2;
        }
        applyMyCharacter(rider);
        sendCharacterMessage(0, rider, *(int*)this);
    } else {
        sendCharacterMessage(1, rider, 0);
    }
}
#endif

//100%
INCLUDE_ASM("online/setupman", confirmCharacter__9cSetupMani);
#ifdef SKIP_ASM
/**
 * Confirms this player's character pick and tells the peer.
 *
 * The host advances its state (1..2 to 4, 3 to 5), applies the pick (cSetupMan::applyMyCharacter()), sends message 2 with the new
 * state and posts an online::Event of type 244 to LobbyMan's mEventList; a client sends message 3 with its state.
 * cFEStateOnlineCharacterSelect::onWidgetEvent calls it.
 *
 * @param rider  the chosen character
 */
void cSetupMan::confirmCharacter(int rider)
{
    if (mIsHost != 0) {
        int st = *(int*)this;
        if (st > 0) {
            if (st < 3)
                *(int*)this = 4;
            else if (st == 3)
                *(int*)this = 5;
        }
        applyMyCharacter(rider);
        int type = 244;
        sendCharacterMessage(2, rider, *(int*)this);
        LobbyMan* lobbyMan = LobbyMan_mLobbyMan;
        online_Event* netEvent = new ("NetEvent", 0x20000000, 0) online_Event(type);
        online_Event* mp = netEvent;
        EventList_insert(((tEventListNode*)lobbyMan->mEventList.mpHead), mp);
    } else {
        sendCharacterMessage(3, rider, *(int*)this);
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("online/setupman", unconfirmCharacter__9cSetupMan);
#ifdef SKIP_ASM
/**
 * Withdraws this player's confirmed character pick ("back" in online character select).
 *
 * Ignored in state 12. The host returns state 4 to 2 and sends message 4; a client sends message 5 (rider -1, its
 * current state).
 */
void cSetupMan::unconfirmCharacter()
{
    int event;
    if (mState != 0xC) {
        if (mIsHost != 0) {
            if (mState == 4) {
                mState = 2;
            }
            event = 4;
        } else {
            event = 5;
        }
        sendCharacterMessage(event, -1, mState);
    }
}
#endif

//100%
INCLUDE_ASM("online/setupman", handleOpponentHighlight__9cSetupManiPCUc);
#ifdef SKIP_ASM
/**
 * Handles the opponent's character choice on the host's setup manager: records it, echoes it back and posts an event.
 *
 * The setup manager (cSetupMan::mSetupMan, built by cSetupMan::cSetupMan) moves its state word (+0x0) from 1 to 2,
 * stores the opponent's character and name in the back end (cSetupMan::applyOpponentCharacter), sends a type-1 message
 * with that character and the new state (cSetupMan::sendCharacterMessage) and pushes an 8-byte online event of kind 243
 * (vtable online_Event_vtbl, tag "NetEvent") onto LobbyMan's mEventList. cSetupMan::update calls it for a type-1
 * message while the host is in a state below 7.
 *
 * @param rider  the opponent's character id from the message
 * @param name   the opponent's name block from the message, copied into the back end
 */
void cSetupMan::handleOpponentHighlight(int rider, const unsigned char* name)
{
    int st = mState;
    if (st != 2) {
        if (st < 3) {
            if (st == 1)
                mState = 2;
        }
    }
    applyOpponentCharacter(rider, name);
    int type = 243;
    sendCharacterMessage(1, rider, mState);
    {
        LobbyMan* lobbyMan = LobbyMan_mLobbyMan;
        online_Event* netEvent = new ("NetEvent", 0x20000000, 0) online_Event(type);
        online_Event* mp = netEvent;
        EventList_insert(((tEventListNode*)lobbyMan->mEventList.mpHead), mp);
    }
}
#endif

//100%
INCLUDE_ASM("online/setupman", handleOpponentConfirm__9cSetupMani);
#ifdef SKIP_ASM
/**
 * Handles the opponent confirming a character on the host's setup manager.
 *
 * Moves the state word (+0x0) from 1 or 2 to 3, or from 4 to 5, stores the character in the back end (cSetupMan::applyOpponentCharacter, no
 * name), sends a type-3 message with it and the new state (cSetupMan::sendCharacterMessage) and pushes an online event of kind 245 onto
 * LobbyMan's mEventList. cSetupMan::update calls it for a type-3 message while the host is in a state below 7.
 *
 * @param rider  the opponent's character id from the message
 */
void cSetupMan::handleOpponentConfirm(int rider)
{
    int st = *(int*)this;
    if (st > 0) {
        if (st < 3)
            *(int*)this = 3;
        else if (st == 4)
            *(int*)this = 5;
    }
    int type = 245;
    applyOpponentCharacter(rider, 0);
    sendCharacterMessage(3, rider, *(int*)this);
    {
        LobbyMan* lobbyMan = LobbyMan_mLobbyMan;
        online_Event* netEvent = new ("NetEvent", 0x20000000, 0) online_Event(type);
        online_Event* mp = netEvent;
        EventList_insert(((tEventListNode*)lobbyMan->mEventList.mpHead), mp);
    }
}
#endif

//100%
INCLUDE_ASM("online/setupman", handleOpponentUnconfirm__9cSetupMan);
#ifdef SKIP_ASM
// PORT: cMemMan_alloc called as the game's operator new(size, tag, flags, align): gcc then treats the
// result as malloc-like (no aliasing), as the target shows. On PC use a real operator new.
void* operator new(unsigned int size, const char* tag, unsigned int flags, int d) __asm__("cMemMan_alloc");

/**
 * Handles the opponent withdrawing a character confirmation on the host's setup manager.
 *
 * Moves the state word (+0x0) from 3 back to 2 and pushes an online event of kind 247 onto LobbyMan's mEventList; no
 * message is sent. cSetupMan::update calls it for a type-5 message while the host is in a state below 7.
 */
void cSetupMan::handleOpponentUnconfirm()
{
    if (mState == 3)
        mState = 2;
    LobbyMan* lobbyMan = LobbyMan_mLobbyMan;
    online_Event* netEvent = new ("NetEvent", 0x20000000, 0) online_Event(247);
    online_Event* mp = netEvent;
    EventList_insert(((tEventListNode*)lobbyMan->mEventList.mpHead), mp);
}
#endif

//100%
INCLUDE_ASM("online/setupman", sendBraggingSelection__9cSetupMani);
#ifdef SKIP_ASM
struct sTagMsg5458 {
    int type;   // 0x0
    int id;     // 0x4
    int state;  // 0x8
    int pad[2];
};

/**
 * Sends the row highlighted on the bragging-rights screen to the peer and posts it as a lobby event.
 *
 * Does nothing in state 12. On the host (+0x124 set, cSetupMan::cSetupMan's isHost) the state word moves from 5 or 6 to
 * 7 and the message type is 6; a client sends type 7. The {type, id, state} message goes out through
 * sendMessage__9cSetupManPCvi, and an online::SetupRowEvent (kind 251, tag "cSetupMan::Update", flag 0) carrying @p
 * id is
 * pushed onto LobbyMan's mEventList. cFEStateBraggingRights::onWidgetMenu calls it with the menu's current row.
 *
 * @param id  the highlighted row (the menu's byte at +0x95)
 */
void cSetupMan::sendBraggingSelection(int id)
{
    int st = *(int*)this;
    if (st != 12) {
        int type;
        if (mIsHost != 0) {
            if (st >= 5) {
                if (st < 7)
                    *(int*)this = 7;
            }
            type = 6;
        } else
            type = 7;
        sTagMsg5458 msg;
        msg.type = type;
        msg.state = *(int*)this;
        msg.id = id;
        sendMessage__9cSetupManPCvi(this, &msg, sizeof(msg));
        online_SetupRowEvent* updateEvent = new ("cSetupMan_Update", 0x20000000, 0) online_SetupRowEvent(0, id);
        online_Event* mp = updateEvent;
        EventList_insert(((tEventListNode*)LobbyMan_mLobbyMan->mEventList.mpHead), mp);
    }
}
#endif

//100%
INCLUDE_ASM("online/setupman", sendBraggingRule__9cSetupManii);
#ifdef SKIP_ASM
struct sTagMsg5568 {
    int type;   // 0x0
    int a;      // 0x4
    int b;      // 0x8
    int pad[2];
};

/**
 * Sends a changed bragging-rights rule value to the peer and posts it as a lobby event.
 *
 * Does nothing in state 12. On the host (+0x124 set) the state word moves from 5 or 6 to 7 and the message type is 8; a
 * client sends type 9. The {type, a, b} message goes out through sendMessage__9cSetupManPCvi, and an
 * online::SetupRuleEvent
 * (kind 252, tag "cSetupMan::Update", flag 0) carrying both values is pushed onto LobbyMan's mEventList.
 * cFEStateBraggingRights::onWidgetEvent calls it with the rule slot and the list box's new value.
 *
 * @param ruleSlot  the rule slot
 * @param newValue  the new value
 */
void cSetupMan::sendBraggingRule(int ruleSlot, int newValue)
{
    int st = *(int*)this;
    if (st != 12) {
        int type;
        if (mIsHost != 0) {
            if (st >= 5) {
                if (st < 7)
                    *(int*)this = 7;
            }
            type = 8;
        } else
            type = 9;
        sTagMsg5568 msg;
        msg.type = type;
        msg.a = ruleSlot;
        msg.b = newValue;
        sendMessage__9cSetupManPCvi(this, &msg, sizeof(msg));
        online_SetupRuleEvent* updateEvent =
            new ("cSetupMan_Update", 0x20000000, 0) online_SetupRuleEvent(0, ruleSlot, newValue);
        online_Event* mp = updateEvent;
        EventList_insert(((tEventListNode*)LobbyMan_mLobbyMan->mEventList.mpHead), mp);
    }
}
#endif

//100%
INCLUDE_ASM("online/setupman", lockBragging__9cSetupMan);
#ifdef SKIP_ASM
// PORT: really returns int (the unit declares it void); the int return keeps the target's store scheduling.
struct sMsg_5688 {
    int code;
    int state;
    unsigned int arg;
    int pad[2];
};

/**
 * Tells the peer that the local bragging-rights panel was locked in.
 *
 * On the host (+0x124 set) the message code is 10 and the state word moves from 5..7 to 9, or from 8 to 10; a client
 * sends code 11 and keeps its state. The {code, state, -1} message goes out through sendMessage__9cSetupManPCvi.
 * cFEStateBraggingRights::onWidgetEvent calls it when panel 0 is locked online.
 */
// Advances the connection state (5..7 -> 9, 8 -> 10) and posts a status message.
void cSetupMan::lockBragging()
{
    sMsg_5688 statusMsg;
    int code = 11;
    if (mIsHost != 0) {
        code = 10;
        int st = mState;
        if (st >= 5) {
            int nst;
            if (st < 8)
                nst = 9;
            else if (st == 8)
                nst = 10;
            else
                goto send;
            mState = nst;
            code = 10;
        }
    }
send:
    statusMsg.code = code;
    statusMsg.state = mState;
    statusMsg.arg = 0xFFFFFFFF;
    sendMessage__9cSetupManPCvi(this, &statusMsg, 20);
}
#endif

//100%
INCLUDE_ASM("online/setupman", unlockBragging__9cSetupMan);
#ifdef SKIP_ASM
struct sTagMsg265700 {
    int type;          // 0x0
    int state;         // 0x4
    unsigned int id;   // 0x8
    int pad[2];
};


/**
 * Tells the peer that the local bragging-rights panel was unlocked again.
 *
 * Does nothing in state 12. On the host (+0x124 set) the state word moves from 9 back to 7 and the message type is 12;
 * a client sends type 13. The {type, state, -1} message goes out through sendMessage__9cSetupManPCvi.
 * cFEStateBraggingRights::onUpdate
 * calls it when Back unlocks a locked panel online.
 */
void cSetupMan::unlockBragging()
{
    sTagMsg265700 msg;
    int type;
    int state = *(int*)this;
    if (state == 12)
        return;
    if (mIsHost != 0) {
        if (state == 9)
            *(int*)this = 7;
        type = 12;
    } else {
        type = 13;
    }
    msg.type = type;
    msg.state = *(int*)this;
    msg.id = 0xFFFFFFFF;
    sendMessage__9cSetupManPCvi(this, &msg, sizeof(msg));
}
#endif

//100%
INCLUDE_ASM("online/setupman", cancelSetup__9cSetupMani);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
struct sTagMsg5768 {
    int type;           // 0x0
    unsigned int state; // 0x4
    int id;             // 0x8
    int pad[2];
};
/**
 * Cancels the online race setup: tells the peer, leaves the lobby game and sets the state word to 11.
 *
 * Does nothing in state 10. Event 249 is sent to the peer as code 0xF8 and also pushes an online event of kind 268 onto
 * LobbyMan's mEventList; any other @p ev is sent unchanged. The {code, -1, 0} message goes out through
 * sendMessage__9cSetupManPCvi,
 * then LobbyMan::leaveGame(LobbyMan_mLobbyMan, @p ev) leaves the game and posts @p ev. cSetupMan::update treats codes 0xF8 and
 * 250 from the peer as the same cancel. The bragging-rights screen (cFEStateBraggingRights::onCancelChallengePopupEvent) and cFEStateOnlineCharacterSelect::onCancelChallengePopupEvent call it with 249.
 *
 * @param ev  the cancel reason (249 when the player cancels)
 */
void cSetupMan::cancelSetup(int ev)
{
    if (mState != 10) {
        int code = ev;
        if (ev == 249) {
            code = 0xF8;
            postMsg(LobbyMan_mLobbyMan, 268);
        }
        sTagMsg5768 msg;
        msg.type = code;
        msg.state = 0xFFFFFFFF;
        msg.id = 0;
        sendMessage__9cSetupManPCvi(this, &msg, sizeof(msg));
        LobbyMan_mLobbyMan->leaveGame(ev);
        mState = 11;
    }
}
#endif
