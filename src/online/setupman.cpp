#include "common.h"
#include "online/setupman.h"
#include "online/onlineevent.h"
#include "online/buddyman.h"
#include "online/lobbyman.h"
#include "online/commsystem.h"
#include "be/be.h"
#include "be/beinterface.h"
#include "be/beintnetwork.h"
#include "be/beintplayer.h"
#include "be/beintstat.h"
#include "bx/memnew.h"
#include "bx/memory.h"
#include "ealib/mem.h"
#include "main/ssxapp.h"

extern "C" void MEM_fill(void* dst, int value, int size);

#ifdef SKIP_ASM
#include "online/eventlist.inl"
#endif

//100%
INCLUDE_ASM("online/setupman", createInstance__9cSetupManiii);
#ifdef SKIP_ASM
void cSetupMan::createInstance(int channel, int isHost, int ranked)
{
    mSetupMan = new ("cSetupMan", 0x20000000, 0) cSetupMan(channel, isHost, ranked);
}
#endif

//100%
INCLUDE_ASM("online/setupman", destroyInstance__9cSetupMan);
#ifdef SKIP_ASM
void cSetupMan::destroyInstance()
{
    if (mSetupMan != 0) {
        delete mSetupMan;
        mSetupMan = 0;
    }
}
#endif

//100%
INCLUDE_ASM("online/setupman", __9cSetupManiii);
#ifdef SKIP_ASM
cSetupMan::cSetupMan(int channel, int isHost, int ranked)
{
    mState = kState_Start;
    mChannel = channel;
    mIsHost = isHost;
    mPacketCache = 0;
    unk_118 = 0;
    unk_11C = 0;
    mReadQueue.mHead = 0;
    mReadQueue.mTail = 0;
    mRanked = ranked;
    MEM_fill(mReadQueue.mQueue, 0, sizeof(mReadQueue.mQueue));
    mWriteQueue.mHead = 0;
    mWriteQueue.mTail = 0;
    MEM_fill(mWriteQueue.mQueue, 0, sizeof(mWriteQueue.mQueue));
}
#endif

//100%
INCLUDE_ASM("online/setupman", _$_9cSetupMan);
#ifdef SKIP_ASM
cSetupMan::~cSetupMan()
{
    if (mPacketCache != 0) {
        freePacket(mPacketCache);
    }
    while (peekReadQueue() != 0) {
        freePacket(mReadQueue.pop());
    }
    while (peekWriteQueue() != 0) {
        freePacket(mWriteQueue.pop());
    }
    mState = kState_Start;
}
#endif

//100%
INCLUDE_ASM("online/setupman", update__9cSetupMan);
#ifdef SKIP_ASM
// The opponent has cancelled: their challenge is forgotten.
inline void cSetupMan::handleOpponentCancel()
{
    mState = kState_Cancelled;
    if (BuddyMan::getBuddyMan()->hasChallengeFrom(LobbyMan_mLobbyMan->mOpponent.Str)) {
        BuddyMan::getBuddyMan()->declineChallenge(LobbyMan_mLobbyMan->mOpponent.Str);
    }
}

void cSetupMan::update()
{
    tSetupMsg msg;
    receivePackets();
    flushSendQueue();
    int state = mState;
    if (state == kState_BothConfirmed || state == kState_BothLocked) {
        // A ranked game has no rules to agree on.
        if (mRanked != 0 || state == kState_BothLocked) {
            if (mIsHost != 0) {
                mState = kState_Starting;
                msg.mType = kSetupMsg_Start;
                msg.mArg1 = 0;
                msg.mArg2 = 0;
                sendMessage(&msg, sizeof(msg));
            }
        } else {
            mState = kState_Rules;
            LobbyMan_mLobbyMan->postEvent(kNetEvent_CharactersConfirmed);
        }
    }

    if (readMessage(&msg, sizeof(msg)) == 0) {
        return;
    }
    if (msg.mType == kSetupMsg_Start) {
        if (mIsHost == 0) {
            mState = kState_Starting;
            tSetupMsg reply;
            reply.mType = kSetupMsg_Start;
            reply.mArg1 = 0;
            reply.mArg2 = 0;
            sendMessage(&reply, sizeof(reply));
        }
        mState = kState_Started;
        return;
    }
    if (msg.mType == kSetupMsg_Rank) {
        tLobbyStats stats;      // retail bug: only the rank is set, the rest is what the stack held
        stats.mRank = msg.mArg1;
        LobbyMan_mLobbyMan->mOpponentStats = stats;
        cBENewPlayerInterface* players = (cBENewPlayerInterface*)SSXApp->BE->getInterface(kInt_Newplayer);
        highlightCharacter(players->getPlayerCharID(0));
        return;
    }
    if (mIsHost != 0) {
        if (mState < kState_Rules) {
            switch (msg.mType) {
            case kSetupMsg_ClientHighlight:
                handleOpponentHighlight(msg.mArg1, msg.mAttributes);
                break;
            case kSetupMsg_ClientConfirm:
                handleOpponentConfirm(msg.mArg1);
                break;
            case kSetupMsg_ClientWithdraw:
                handleOpponentUnconfirm();
                break;
            case kNetEvent_OpponentCancelledSetup:
            case 250:
                handleOpponentCancel();
                LobbyMan_mLobbyMan->leaveGame(msg.mType);
                break;
            }
        } else {
            switch (msg.mType) {
            case kSetupMsg_ClientRow:
                handleClientBragRow(msg.mArg1);
                break;
            case kSetupMsg_ClientRule:
                handleClientBragRule(msg.mArg1, msg.mArg2);
                break;
            case kSetupMsg_ClientLock:
                handleClientBragLock();
                break;
            case kSetupMsg_ClientUnlock:
                handleClientBragUnlock();
                break;
            case kNetEvent_OpponentCancelledSetup:
            case 250:
                handleOpponentCancel();
                LobbyMan_mLobbyMan->leaveGame(msg.mType);
                break;
            }
        }
    } else {
        // The host answers each of the client's messages with the same type and its own new state.
        if (mState < kState_Rules) {
            switch (msg.mType) {
            case kSetupMsg_ClientHighlight:
                handleCharPickEcho(msg.mArg1, msg.mArg2);
                break;
            case kSetupMsg_ClientConfirm:
                handleCharConfirmEcho(msg.mArg1, msg.mArg2);
                break;
            case kSetupMsg_ClientWithdraw:
                handleWithdrawEcho(msg.mArg2);
                break;
            case kSetupMsg_HostHighlight:
                handleHostCharPick(msg.mArg1, msg.mArg2, msg.mAttributes);
                break;
            case kSetupMsg_HostConfirm:
                handleHostCharConfirm(msg.mArg1, msg.mArg2);
                break;
            case kSetupMsg_HostWithdraw:
                handleHostWithdraw(msg.mArg2);
                break;
            case kNetEvent_OpponentCancelledSetup:
            case 250:
                handleOpponentCancel();
                LobbyMan_mLobbyMan->leaveGame(msg.mType);
                break;
            }
        } else {
            switch (msg.mType) {
            case kSetupMsg_HostRow:
                handleHostBragRow(msg.mArg1);
                break;
            case kSetupMsg_ClientRow:
                handleBragRowMessage(msg.mArg1);
                break;
            case kSetupMsg_HostRule:
                handleHostBragRule(msg.mArg1, msg.mArg2);
                break;
            case kSetupMsg_ClientRule:
                handleBragRuleMessage(msg.mArg1, msg.mArg2);
                break;
            case kSetupMsg_HostLock:
                handleHostBragLock(msg.mArg1);
                break;
            case kSetupMsg_ClientLock:
                handleBragLockAnswer(msg.mArg1);
                break;
            case kSetupMsg_HostUnlock:
                handleHostBragUnlock(msg.mArg1);
                break;
            case kSetupMsg_ClientUnlock:
                handleBragUnlockMessage(msg.mArg1);
                break;
            case kNetEvent_OpponentCancelledSetup:
            case 250:
                handleOpponentCancel();
                LobbyMan_mLobbyMan->leaveGame(msg.mType);
                break;
            }
        }
    }
}
#endif

//100%
INCLUDE_ASM("online/setupman", allocPacket__9cSetupMan);
#ifdef SKIP_ASM
tGameCommPacket* cSetupMan::allocPacket()
{
    return (tGameCommPacket*)cMemMan_alloc(sizeof(tGameCommPacket), "tGameCommPacket", 0x20000000, 0);
}
#endif

//100%
INCLUDE_ASM("online/setupman", freePacket__9cSetupManP15tGameCommPacket);
#ifdef SKIP_ASM
void cSetupMan::freePacket(tGameCommPacket* packet)
{
    delete packet;
}
#endif

//100%
INCLUDE_ASM("online/setupman", readMessage__9cSetupManPvi);
#ifdef SKIP_ASM
// Copies the oldest message received into dst and returns its size, 0 without one. size is not checked against it.
int cSetupMan::readMessage(void* dst, int size)
{
    receivePackets();
    int tail = mReadQueue.mTail;
    if (tail != mReadQueue.mHead) {
        mReadQueue.mTail = tail + 1;
        tGameCommPacket* packet = mReadQueue.mQueue[tail % 32];
        int len = packet->mSize - 4;
        MEM_copy(dst, packet->mData, len);
        freePacket(packet);
        return len;
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("online/setupman", receivePackets__9cSetupMan);
#ifdef SKIP_ASM
// Moves the channel's packets to mReadQueue. A packet read when the queue is full waits in mPacketCache.
void cSetupMan::receivePackets()
{
    while (mPacketCache != 0
           || cCommSystem_mCommSystem->readPacket(mChannel, mPacketCache = allocPacket(),
                                                       sizeof(tGameCommPacket)) != 0) {
        bool full = mReadQueue.mHead - mReadQueue.mTail >= 31;
        if (full) {
            return;
        }
        mReadQueue.push(mPacketCache);
        mPacketCache = 0;
    }
    delete mPacketCache;
    mPacketCache = 0;
}
#endif

//100%
INCLUDE_ASM("online/setupman", flushSendQueue__9cSetupMan);
#ifdef SKIP_ASM
// Sends what mWriteQueue holds, until the channel refuses a packet.
void cSetupMan::flushSendQueue()
{
    while (mWriteQueue.mTail != mWriteQueue.mHead) {
        tGameCommPacket* packet = peekWriteQueue();
        if (cCommSystem_mCommSystem->writePacket(mChannel, packet, packet->mSize) == 0) {
            return;
        }
        mWriteQueue.mTail++;
        freePacket(packet);
    }
}
#endif

//100%
INCLUDE_ASM("online/setupman", sendMessage__9cSetupManPCvi);
#ifdef SKIP_ASM
// Sends a message, or queues it when the channel is busy. Neither the queue nor len is checked for room, and a new
// message can overtake the ones still queued.
int cSetupMan::sendMessage(const void* src, int len)
{
    flushSendQueue();
    tGameCommPacket packet;
    packet.mType = 0;
    packet.mPlayerID = 0;
    packet.mSize = len + 4;
    MEM_copy(packet.mData, src, len);
    if (cCommSystem_mCommSystem->writePacket(mChannel, &packet, packet.mSize) != 0) {
        return 1;
    }
    tGameCommPacket* copy = allocPacket();
    MEM_copy(copy, &packet, packet.mSize);
    mWriteQueue.push(copy);
    return 1;
}
#endif

//100%
INCLUDE_ASM("online/setupman", sendRank__9cSetupMan);
#ifdef SKIP_ASM
void cSetupMan::sendRank()
{
    tSetupMsg msg;
    msg.mArg1 = LobbyMan_mLobbyMan->mStats.mRank;
    msg.mType = kSetupMsg_Rank;
    msg.mArg2 = 0;
    sendMessage(&msg, sizeof(msg));
}
#endif

//100%
INCLUDE_ASM("online/setupman", applyMyCharacter__9cSetupMani);
#ifdef SKIP_ASM
void cSetupMan::applyMyCharacter(int charID)
{
    cBENewPlayerInterface* players = (cBENewPlayerInterface*)cBE::getBE()->getInterface(kInt_Newplayer);
    players->setPlayerCharID(0, charID);
    players->submit();
    cBEInterface* network = SSXApp->BE->getInterface(kInt_Network);
    cBENetworkInterface_networkOpt.MyCharacterID = charID;
    network->submit();
}
#endif

//100%
INCLUDE_ASM("online/setupman", applyOpponentCharacter__9cSetupManiPCUc);
#ifdef SKIP_ASM
// attributes: the seven bytes of the message, or 0 when it has none.
void cSetupMan::applyOpponentCharacter(int charID, const unsigned char* attributes)
{
    cBENewPlayerInterface* players = (cBENewPlayerInterface*)cBE::getBE()->getInterface(kInt_Newplayer);
    players->setPlayerCharID(1, charID);
    players->submit();
    cBEInterface* network = SSXApp->BE->getInterface(kInt_Network);
    cBENetworkInterface_networkOpt.OpponentCharacterID = charID;
    if (attributes != 0) {
        __builtin_memcpy(cBENetworkInterface_networkOpt.oppCharacterAttributes, attributes, kNumAttributes);
    }
    network->submit();
}
#endif

//100%
INCLUDE_ASM("online/setupman", sendCharacterMessage__9cSetupManiii);
#ifdef SKIP_ASM
void cSetupMan::sendCharacterMessage(int type, int rider, int state)
{
    tSetupMsg msg;
    msg.mType = type;
    msg.mArg2 = state;
    msg.mArg1 = rider;
    cBEStatInterface* stats = (cBEStatInterface*)cBE::getBE()->getInterface(kInt_Stat);
    SSXApp->BE->getInterface(kInt_Network);
    if (mRanked != 0) {
        // In a ranked game every rider is equal.
        for (int i = 0; i < kNumAttributes; i++) {
            msg.mAttributes[i] = 40;
        }
    } else {
        msg.mAttributes[0] = stats->getHumanAccel(0, rider);
        msg.mAttributes[1] = stats->getHumanEdging(0, rider);
        msg.mAttributes[2] = stats->getHumanSpeed(0, rider);
        msg.mAttributes[3] = stats->getHumanSpin(0, rider);
        msg.mAttributes[4] = stats->getHumanStability(0, rider);
        msg.mAttributes[5] = stats->getHumanToughness(0, rider);
        msg.mAttributes[6] = stats->getHumanTrick(0, rider);
    }
    sendMessage(&msg, sizeof(msg));
}
#endif

//100%
INCLUDE_ASM("online/setupman", highlightCharacter__9cSetupMani);
#ifdef SKIP_ASM
void cSetupMan::highlightCharacter(int rider)
{
    if (mState == kState_Starting) {
        return;
    }
    if (mIsHost != 0) {
        if (mState == kState_Start) {
            mState = kState_Choosing;
        }
        applyMyCharacter(rider);
        sendCharacterMessage(kSetupMsg_HostHighlight, rider, mState);
    } else {
        sendCharacterMessage(kSetupMsg_ClientHighlight, rider, 0);
    }
}
#endif

//100%
INCLUDE_ASM("online/setupman", confirmCharacter__9cSetupMani);
#ifdef SKIP_ASM
void cSetupMan::confirmCharacter(int rider)
{
    if (mIsHost != 0) {
        switch (mState) {
        case kState_Start:
        case kState_Choosing:
            mState = kState_HostConfirmed;
            break;
        case kState_ClientConfirmed:
            mState = kState_BothConfirmed;
            break;
        }
        applyMyCharacter(rider);
        int event = kNetEvent_HostCharacterConfirmed;
        sendCharacterMessage(kSetupMsg_HostConfirm, rider, mState);
        LobbyMan_mLobbyMan->postEvent(event);
    } else {
        sendCharacterMessage(kSetupMsg_ClientConfirm, rider, mState);
    }
}
#endif

//100%
INCLUDE_ASM("online/setupman", unconfirmCharacter__9cSetupMan);
#ifdef SKIP_ASM
void cSetupMan::unconfirmCharacter()
{
    if (mState != kState_Starting) {
        int type;
        if (mIsHost != 0) {
            if (mState == kState_HostConfirmed) {
                mState = kState_Choosing;
            }
            type = kSetupMsg_HostWithdraw;
        } else {
            type = kSetupMsg_ClientWithdraw;
        }
        sendCharacterMessage(type, -1, mState);
    }
}
#endif

//100%
INCLUDE_ASM("online/setupman", handleOpponentHighlight__9cSetupManiPCUc);
#ifdef SKIP_ASM
void cSetupMan::handleOpponentHighlight(int rider, const unsigned char* attributes)
{
    // Retail makes all three tests.
    if (mState != kState_Choosing) {
        if (mState < kState_ClientConfirmed) {
            if (mState == kState_Start) {
                mState = kState_Choosing;
            }
        }
    }
    applyOpponentCharacter(rider, attributes);
    int event = kNetEvent_OpponentCharacter;
    sendCharacterMessage(kSetupMsg_ClientHighlight, rider, mState);
    LobbyMan_mLobbyMan->postEvent(event);
}
#endif

//100%
INCLUDE_ASM("online/setupman", handleOpponentConfirm__9cSetupMani);
#ifdef SKIP_ASM
void cSetupMan::handleOpponentConfirm(int rider)
{
    switch (mState) {
    case kState_Start:
    case kState_Choosing:
        mState = kState_ClientConfirmed;
        break;
    case kState_HostConfirmed:
        mState = kState_BothConfirmed;
        break;
    }
    int event = kNetEvent_ClientCharacterConfirmed;
    applyOpponentCharacter(rider, 0);
    sendCharacterMessage(kSetupMsg_ClientConfirm, rider, mState);
    LobbyMan_mLobbyMan->postEvent(event);
}
#endif

//100%
INCLUDE_ASM("online/setupman", handleOpponentUnconfirm__9cSetupMan);
#ifdef SKIP_ASM
// The one message of the client that the host does not echo.
void cSetupMan::handleOpponentUnconfirm()
{
    if (mState == kState_ClientConfirmed) {
        mState = kState_Choosing;
    }
    LobbyMan_mLobbyMan->postEvent(kNetEvent_CharacterWithdrawn);
}
#endif

//100%
INCLUDE_ASM("online/setupman", sendBraggingSelection__9cSetupMani);
#ifdef SKIP_ASM
void cSetupMan::sendBraggingSelection(int row)
{
    if (mState != kState_Starting) {
        int type;
        if (mIsHost != 0) {
            switch (mState) {
            case kState_BothConfirmed:
            case kState_RulesOpening:
                mState = kState_Rules;
                break;
            case kState_Rules:
                break;
            }
            type = kSetupMsg_HostRow;
        } else {
            type = kSetupMsg_ClientRow;
        }
        tSetupMsg msg;
        msg.mType = type;
        msg.mArg2 = mState;
        msg.mArg1 = row;
        sendMessage(&msg, sizeof(msg));
        LobbyMan_mLobbyMan->mEventList.push_back(new ("cSetupMan_Update", 0x20000000, 0) online_SetupRowEvent(0, row));
    }
}
#endif

//100%
INCLUDE_ASM("online/setupman", sendBraggingRule__9cSetupManii);
#ifdef SKIP_ASM
void cSetupMan::sendBraggingRule(int ruleSlot, int newValue)
{
    if (mState != kState_Starting) {
        int type;
        if (mIsHost != 0) {
            switch (mState) {
            case kState_BothConfirmed:
            case kState_RulesOpening:
                mState = kState_Rules;
                break;
            case kState_Rules:
                break;
            }
            type = kSetupMsg_HostRule;
        } else {
            type = kSetupMsg_ClientRule;
        }
        tSetupMsg msg;
        msg.mType = type;
        msg.mArg1 = ruleSlot;
        msg.mArg2 = newValue;
        sendMessage(&msg, sizeof(msg));
        LobbyMan_mLobbyMan->mEventList.push_back(
            new ("cSetupMan_Update", 0x20000000, 0) online_SetupRuleEvent(0, ruleSlot, newValue));
    }
}
#endif

//100%
INCLUDE_ASM("online/setupman", lockBragging__9cSetupMan);
#ifdef SKIP_ASM
void cSetupMan::lockBragging()
{
    tSetupMsg msg;
    int type;
    if (mIsHost != 0) {
        switch (mState) {
        case kState_BothConfirmed:
        case kState_RulesOpening:
        case kState_Rules:
            mState = kState_HostLocked;
            break;
        case kState_ClientLocked:
            mState = kState_BothLocked;
            break;
        }
        type = kSetupMsg_HostLock;
    } else {
        type = kSetupMsg_ClientLock;
    }
    msg.mType = type;
    msg.mArg1 = mState;
    msg.mArg2 = -1;
    sendMessage(&msg, sizeof(msg));
}
#endif

//100%
INCLUDE_ASM("online/setupman", unlockBragging__9cSetupMan);
#ifdef SKIP_ASM
void cSetupMan::unlockBragging()
{
    if (mState == kState_Starting) {
        return;
    }
    int type;
    if (mIsHost != 0) {
        if (mState == kState_HostLocked) {
            mState = kState_Rules;
        }
        type = kSetupMsg_HostUnlock;
    } else {
        type = kSetupMsg_ClientUnlock;
    }
    tSetupMsg msg;
    msg.mType = type;
    msg.mArg1 = mState;
    msg.mArg2 = -1;
    sendMessage(&msg, sizeof(msg));
}
#endif

//100%
INCLUDE_ASM("online/setupman", cancelSetup__9cSetupMani);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
void cSetupMan::cancelSetup(int event)
{
    if (mState != kState_BothLocked) {
        int type = event;
        if (event == kNetEvent_CancelledSetup) {
            type = kNetEvent_OpponentCancelledSetup;
            LobbyMan_mLobbyMan->postEvent(kNetEvent_ChallengeCancelled);
        }
        tSetupMsg msg;
        msg.mType = type;
        msg.mArg1 = -1;
        msg.mArg2 = 0;
        sendMessage(&msg, sizeof(msg));
        LobbyMan_mLobbyMan->leaveGame(event);
        mState = kState_Cancelled;
    }
}
#endif
