#ifndef ONLINE_SETUPMAN_H
#define ONLINE_SETUPMAN_H

// cSetupMan: the online race setup manager. After the lobby has matched two players (cGameConnMan's channel is open),
// it runs the pre-race handshake with the peer over that comm channel: character select (pick / confirm / withdraw,
// with the 7 rider attributes), the bragging-rights rules screen (row, rule values, lock / unlock) and the start or
// cancel of the race; each step is echoed to the front end as an online::Event on LobbyMan's mEventList. The host
// (mIsHost) owns the state machine; the client mirrors it.
// EA's source: d:/ssx/code/source/online/setupman.cpp (the July 2003 preview's assert strings, with "!mSetupMan" and
// the allocation tag "cSetupMan" in the same function). Retail code: online/setupman 0x00264030..0x00265768, plus
// the per-message handlers cSetupMan::handleCharPickEcho .. cSetupMan::handleBragUnlockMessage in
// online/all_in_one_network (see the methods file).
// One instance, cSetupMan_mSetupMan (EA: the static cSetupMan::mSetupMan, preview assert "!mSetupMan"): cSetupMan::createInstance creates
// it, cSetupMan::destroyInstance destroys it. No On Tour counterpart (On Tour has no online code).
//
// Size 0x12C: [R] cSetupMan::createInstance: cMemMan_alloc(300, "cSetupMan", 0x20000000) + the constructor cSetupMan::cSetupMan, which
// stores every word except the queue slots (cleared with MEM_fill) up to 0x128. No vtable, no base class (the
// destructor cSetupMan::~cSetupMan is called directly with flags 3).
// The two packet queues are the same 32-slot ring of tGameCommPacket* that cGameComm uses (online/gamecomm.h
// tGameCommQueue: mHead push count, mTail pop count, mQueue[32]); packets are 0xF0-byte "tGameCommPacket" buffers
// (cSetupMan::allocPacket). Field names for them follow cGameComm's (On Tour names); the rest are named from retail
// use.
//
// A FLAT layout, like main/game.h. Evidence tags:
//   [R] the constructor cSetupMan::cSetupMan, the destructor cSetupMan::~cSetupMan, the allocation in cSetupMan::createInstance;
//   [U] how retail code uses the field (src/online/setupman.cpp views sRingOwner_264138, sNetSession42B8,
//       sDsRecvQueue_00264A58, sDsSendQueue_00264B20 / _00264BE8, and the asm).
// mState values (retail use): 1 start (ctor, dtor); 2 the host has a pick; 3 the peer confirmed; 4 / 5 this host
// confirmed (5: both confirmed); 6..10 bragging-rights phase (7 rules being edited, 9 / 10 panels locked); 11 cancelled
// (cSetupMan::cancelSetup, peer codes 0xF8 / 250); 12 the host sent "start" (0xF); 13 the race starts.

#include "layout.h"
#include "online/gamecomm.h"            // tGameCommQueue, tGameCommPacket
#include "bx/memory.h"


struct cSetupMan {
    int mState;                     // 0x000 [R] ctor 1, dtor 1; [U] values above; cGameConnMan's cGameConnMan::update reads
                                    //       it through cSetupMan_mSetupMan (12 / 13: start the race)
    tGameCommPacket* mPacketCache;  // 0x004 [R] ctor 0; [U] the buffer being read into (cSetupMan::receivePackets allocates it,
                                    //       cCommSystem::readPacket fills it, queued or freed); the dtor frees it
                                    //       (cGameComm::mPacketCache's role)
    tGameCommQueue mReadQueue;      // 0x008 [R] ctor: mHead/mTail 0, slots cleared (MEM_fill 0x80 at 0x10);
                                    //       [U] cSetupMan::receivePackets pushes (mHead++), cSetupMan::readMessage pops (mTail++), the dtor
                                    //       frees what is left
    tGameCommQueue mWriteQueue;     // 0x090 [R] ctor: counts 0, slots cleared (0x98); [U] sendMessage__9cSetupManPCvi
                                    // pushes a copy
                                    //       when the channel refuses a packet, cSetupMan::flushSendQueue sends and pops
    int unk_118;                    // 0x118 [R] ctor 0; no other access seen
    int unk_11C;                    // 0x11C [R] ctor 0; no other access seen
    int mChannel;                   // 0x120 [R] ctor argument 1 (cSetupMan::createInstance's channel, from cGameConnMan); [U] the
                                    //       cCommSystem::readPacket / writePacket channel
    int mIsHost;                    // 0x124 [R] ctor argument 2; [U] every step branches on it (host vs client
                                    //       message codes)
    int mRanked;                    // 0x128 [R] ctor argument 3 (cBENetworkInterface_networkOpt.bIsRankedGame);
                                    //       [U] cSetupMan::sendCharacterMessage sends flat attributes (40) when set; cSetupMan::update skips
                                    //       the bragging-rights phase

    // Methods bound to their retail symbols by asm labels.
    void handleCharPickEcho(int riderId, int hostState);
    void handleCharConfirmEcho(int riderId, int hostState);
    void handleWithdrawEcho(int hostState);
    void handleHostCharPick(int riderId, int hostState, void* riderStats)
        __asm__("handleHostCharPick__9cSetupManiiPCUc");
    void handleHostCharConfirm(int riderId, int hostState);
    void handleHostWithdraw(int hostState);
    void handleClientBragRow(int rowIndex);
    void handleClientBragRule(int ruleSlot, int ruleValue);
    void handleClientBragLock();
    void handleClientBragUnlock();
    void handleHostBragRow(int rowIndex);
    void handleBragRowMessage(int rowIndex);
    void handleHostBragRule(int ruleSlot, int ruleValue);
    void handleBragRuleMessage(int ruleSlot, int ruleValue);
    void handleHostBragLock(int hostState);
    void handleBragLockAnswer(int hostState);
    void handleHostBragUnlock(int hostState);
    void handleBragUnlockMessage(int hostState);
    void update();
    void freePacket(int* packet)
        __asm__("freePacket__9cSetupManP15tGameCommPacket");
    void receivePackets();
    int readMessage(void* dst, int size);
    void flushSendQueue();
    void sendRank();
    void applyMyCharacter(int charID);
    void applyOpponentCharacter(int charID, const unsigned char* attributes);
    void handleOpponentHighlight(int rider, const unsigned char* attributes);
    void sendCharacterMessage(int type, int rider, int state);
    void highlightCharacter(int rider);
    void confirmCharacter(int rider);
    void unconfirmCharacter();
    void handleOpponentConfirm(int rider);
    void sendBraggingSelection(int id);
    void sendBraggingRule(int ruleSlot, int newValue);
    void unlockBragging();
    void handleOpponentUnconfirm();
    void lockBragging();
    void cancelSetup(int ev);

    // Constructor / destructor: g++ 2.95 names their symbols itself (__<n>cX, _$_<n>cX).
    cSetupMan(int channel, int isHost, int ranked);
    ~cSetupMan();
    static void operator delete(void* p) { operator_delete((int*)p); }
    static void createInstance(int channel, int isHost, int ranked);
    static void destroyInstance();
    static void* allocPacket();

    static void* mSetupMan __asm__("cSetupMan_mSetupMan");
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

extern "C" int sendMessage__9cSetupManPCvi(void* setupMan, const void* src, int len);

#endif /* ONLINE_SETUPMAN_H */
