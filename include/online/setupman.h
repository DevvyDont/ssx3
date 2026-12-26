#ifndef ONLINE_SETUPMAN_H
#define ONLINE_SETUPMAN_H

// cSetupMan: agrees on a race with the opponent. Once the lobby has paired two players and cGameConnMan has a channel
// between them, each picks a rider, then both edit and lock the bragging rights rules, and the race starts. The host
// owns the state; a client only asks, and the host's answer (the same message with the host's new state) is what
// changes its own. Each step goes to the front end as an online::Event.
// Layout evidence: docs/classes/setupman.md.

#include "layout.h"
#include "bx/memory.h"
#include "online/gamecomm.h"            // tGameCommQueue, tGameCommPacket

// tSetupMsg::mType (names ours). A cancel message carries an event number instead (kNetEvent_OpponentCancelledSetup).
enum eSetupMsg {
    kSetupMsg_HostHighlight = 0,        // rider, state, attributes
    kSetupMsg_ClientHighlight = 1,
    kSetupMsg_HostConfirm = 2,
    kSetupMsg_ClientConfirm = 3,
    kSetupMsg_HostWithdraw = 4,
    kSetupMsg_ClientWithdraw = 5,
    kSetupMsg_HostRow = 6,              // row, state
    kSetupMsg_ClientRow = 7,
    kSetupMsg_HostRule = 8,             // rule slot, value
    kSetupMsg_ClientRule = 9,
    kSetupMsg_HostLock = 10,            // state
    kSetupMsg_ClientLock = 11,
    kSetupMsg_HostUnlock = 12,          // state
    kSetupMsg_ClientUnlock = 13,
    kSetupMsg_Start = 15,
    kSetupMsg_Rank = 16                 // the sender's lobby rank
};

struct tSetupMsg {
    unsigned int mType;                 // 0x0 eSetupMsg
    unsigned int mArg1;                          // 0x4
    unsigned int mArg2;                          // 0x8
    unsigned char mAttributes[7];       // 0xC accel, edging, speed, spin, stability, toughness, trick
};

CHECK_OFFSET(tSetupMsg, mAttributes, 0xC);
CHECK_SIZE(tSetupMsg, 0x14);

struct cSetupMan {
    enum tState {
        kState_Start = 1,
        kState_Choosing = 2,            // a rider is highlighted
        kState_ClientConfirmed = 3,
        kState_HostConfirmed = 4,
        kState_BothConfirmed = 5,
        kState_RulesOpening = 6,        // tested, never set
        kState_Rules = 7,               // the rules are being edited
        kState_ClientLocked = 8,
        kState_HostLocked = 9,
        kState_BothLocked = 10,
        kState_Cancelled = 11,
        kState_Starting = 12,           // kSetupMsg_Start is on its way
        kState_Started = 13             // cGameConnMan starts the race
    };
    enum { kNumAttributes = 7 };

    int mState;                         // 0x000 tState
    tGameCommPacket* mPacketCache;      // 0x004 the packet being read into, or read and waiting for room
    tGameCommQueue mReadQueue;          // 0x008
    tGameCommQueue mWriteQueue;         // 0x090 what the channel refused
    int unk_118;                        // 0x118 0, never read
    int unk_11C;                        // 0x11C 0, never read
    int mChannel;                       // 0x120 cCommSystem's channel to the opponent
    int mIsHost;                        // 0x124
    int mRanked;                        // 0x128 every rider's attributes are equal, and there are no rules to agree on

    cSetupMan(int channel, int isHost, int ranked);
    ~cSetupMan();
    static void operator delete(void* p) { operator_delete((int*)p); }
    static void createInstance(int channel, int isHost, int ranked);
    static void destroyInstance();

    void update();
    void sendRank();

    // This player's choices, from cFEStateOnlineCharacterSelect and cFEStateBraggingRights.
    void highlightCharacter(int rider);
    void confirmCharacter(int rider);
    void unconfirmCharacter();
    void sendBraggingSelection(int row);
    void sendBraggingRule(int ruleSlot, int newValue);
    void lockBragging();
    void unlockBragging();
    void cancelSetup(int event);        // event: kNetEvent_CancelledSetup when the player cancels

    // The host: the client's messages.
    void handleOpponentHighlight(int rider, const unsigned char* attributes);
    void handleOpponentConfirm(int rider);
    void handleOpponentUnconfirm();
    void handleClientBragRow(int row);
    void handleClientBragRule(int ruleSlot, int value);
    void handleClientBragLock();
    void handleClientBragUnlock();

    // The client: the host's messages, and the host's answers to its own (Echo, and the bragging ...Message,
    // ...Answer).
    void handleHostCharPick(int rider, int hostState, const unsigned char* attributes);
    void handleHostCharConfirm(int rider, int hostState);
    void handleHostWithdraw(int hostState);
    void handleHostBragRow(int row);
    void handleHostBragRule(int ruleSlot, int value);
    void handleHostBragLock(int hostState);
    void handleHostBragUnlock(int hostState);
    void handleCharPickEcho(int rider, int hostState);
    void handleCharConfirmEcho(int rider, int hostState);
    void handleWithdrawEcho(int hostState);
    void handleBragRowMessage(int row);
    void handleBragRuleMessage(int ruleSlot, int value);
    void handleBragLockAnswer(int hostState);
    void handleBragUnlockMessage(int hostState);

    void handleOpponentCancel();
    void applyMyCharacter(int charID);
    void applyOpponentCharacter(int charID, const unsigned char* attributes);
    void sendCharacterMessage(int type, int rider, int state);

    // The oldest packet of a queue, 0 when it is empty.
    tGameCommPacket* peekReadQueue()
    {
        return mReadQueue.mTail < mReadQueue.mHead ? mReadQueue.mQueue[mReadQueue.mTail % 32] : 0;
    }
    tGameCommPacket* peekWriteQueue()
    {
        return mWriteQueue.mTail < mWriteQueue.mHead ? mWriteQueue.mQueue[mWriteQueue.mTail % 32] : 0;
    }

    tGameCommPacket* allocPacket();
    void freePacket(tGameCommPacket* packet);
    int readMessage(void* dst, int size);
    void receivePackets();
    void flushSendQueue();
    int sendMessage(const void* src, int len);

    static cSetupMan* mSetupMan __asm__("cSetupMan_mSetupMan");
};

CHECK_OFFSET(cSetupMan, mState, 0x000);
CHECK_OFFSET(cSetupMan, mPacketCache, 0x004);
CHECK_OFFSET(cSetupMan, mReadQueue, 0x008);
CHECK_OFFSET(cSetupMan, mWriteQueue, 0x090);
CHECK_OFFSET(cSetupMan, unk_118, 0x118);
CHECK_OFFSET(cSetupMan, unk_11C, 0x11C);
CHECK_OFFSET(cSetupMan, mChannel, 0x120);
CHECK_OFFSET(cSetupMan, mIsHost, 0x124);
CHECK_OFFSET(cSetupMan, mRanked, 0x128);
CHECK_SIZE(cSetupMan, 0x12C);

#endif /* ONLINE_SETUPMAN_H */
