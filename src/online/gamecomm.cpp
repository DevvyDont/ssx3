#include "common.h"
#include "minmax.h"
#include "ui/uistate.h"
#include "be/beinterface.h"
#include "online/commchannel.h"
#include "online/buddyman.h"
#include "online/lobbyman.h"
#include "online/event.h"
#include "be/beintnetwork.h"
#include "online/commsystem.h"
#include "online/gamecomm.h"
#include "scripter/ssxscriptengine.h"
#include "main/game.h"
#include "main/ssxapp.h"
#include "ai/ai.h"
#include "util/locale.h"
#include "fe/fereal.h"
#include "ui/uiengine.h"
#include "placementnew.h"
#include "be/be.h"
#include "be/beintplayer.h"
#include "be/beintbagt.h"
#include "bx/bxutil.h"
#include "bx/cubicspline.h"
#include "bx/memblockman.h"
#include "bx/memnew.h"
#include "bx/memory.h"
#include "ealib/mem.h"
#include "ealib/threads.h"
#include "fe/ovstate.h"
#include "fe/ovstatemanager.h"
#include "fe/ovstates.h"
#include "libc.h"
#include "main/ssxappdtor.h"
#include "seg/dirtynet.h"

//100%
INCLUDE_ASM("online/gamecomm", RpcAlloc);
#ifdef SKIP_ASM
/**
 * Allocates a buffer for the SIF RPC layer.
 *
 * Calls operator new with the name "RpcAlloc" and type 0x20000000.
 *
 * @param size  bytes to allocate
 * @return the new buffer
 */
extern "C" void *RpcAlloc(unsigned int size) {
    return operator_new(size, "RpcAlloc", 0x20000000, 0);
}
#endif

//100%
INCLUDE_ASM("online/gamecomm", RpcFree);
#ifdef SKIP_ASM
/**
 * Frees a buffer from RpcAlloc (cMemMan_free) unless it is null.
 *
 * The DirtySock code (NetGameLinkDestroy, PingRpc_destroy, NetSession_destroy and others) frees its blocks with it.
 *
 * @param buffer  the buffer, or 0
 */
extern "C" void RpcFree(void* buffer) {
    if (buffer != 0) {
        cMemMan_free(buffer);
    }
}
#endif

//100%
INCLUDE_ASM("online/gamecomm", cGameComm_construct);
#ifdef SKIP_ASM
/**
 * Creates the game comm singleton: 0x5F0 bytes tagged "cGameComm", constructed by cGameComm::cGameComm.
 *
 * Stores the result in cGameComm_mGameComm; cGameComm::destroy destroys it.
 *
 * @param channel  the cCommSystem channel index the game link uses (stored in mChannel)
 * @param isServer  nonzero to run the server side of the handshake (mServer)
 */
extern "C" void cGameComm_construct(int channel, int isServer) {
    cGameComm_mGameComm = new ("cGameComm", 0x20000000, 0) cGameComm(channel, isServer);
}
#endif

//100%
INCLUDE_ASM("online/gamecomm", destroy__9cGameComm);
#ifdef SKIP_ASM
/**
 * Destroys the online game link, if there is one.
 *
 * Deletes cGameComm_mGameComm (its destructor, then the free) and clears the pointer. The front-end
 * online screens and the lobby code call it.
 */
void cGameComm::destroy() {
    if (cGameComm_mGameComm != 0) {
        delete cGameComm_mGameComm;
        cGameComm_mGameComm = 0;
    }
}
#endif

//100%
INCLUDE_ASM("online/gamecomm", __9cGameCommii);
#ifdef SKIP_ASM
extern "C" void MEM_fill_6C78(void* p, int c, int n) __asm__("MEM_fill");

/**
 * Constructs the online game link: the handshake state, timers, counters and empty packet queues.
 *
 * Stores the cCommSystem channel index in mChannel and @p isServer in mServer, sets mState to kGameComm_Init through
 * cGameComm::setState, and sizes mBEBufferSize with cBENetworkInterface::getSyncDataSize (cBENetworkInterface::getSyncDataSize) on BE interface
 * 7. Then: mConnected 1, mSyncInput 1, mWaitingTimer 30, mPingResult 1, mLoading 1, mOverlayTimeout/mPauseTimeout -1,
 * mNumSamples 3, both mNetLatency entries and mLatency to the default frame time (SSXApp->TimerPeriod), mRaceStartTime
 * to the current time (TimerTick / TimerHz), and the other flags, counters and ping state to 0. The five 32-slot packet
 * queues (mReadQueue, mWriteQueue) and the two 0xF0-byte checksum buffers (mCheckSumBuffer) are cleared with MEM_fill,
 * and mPingSocket gets a DirtySock handle from PingRpc_create (the ping server's socket).
 *
 * Retail's arguments are (channel, server), not On Tour's (playerID, numPlayers): this build links two machines.
 *
 * @param port   the cCommSystem channel index the link uses
 * @param isServer      non-zero on the machine that hosts the race (stored in mServer)
 */
// cGameComm setup (called by cGameComm_construct on a fresh 0x5F0-byte block): clears the session state,
// the five packet queues and the two message buffers, and returns self.
cGameComm::cGameComm(int port, int isServer)
{
    mChannel = port;
    mServer = isServer;
    setState(kGameComm_Init);
    mBEBufferSize = ((cBENetworkInterface*)SSXApp->BE->getInterface(7))->getSyncDataSize();
    mWaitingTimer = 30;
    mConnected = 1;
    mBEBuffer = 0;
    mSyncInput = 1;
    mCheating[0] = 0;
    mCheating[1] = 0;
    mSyncInputDelay = 0;
    mLinkTimedOut = 0;
    mOverlayTimeout = -1;
    mAlone = 0;
    mGameStartGate = 0;
    mRaceInProgress = 0;
    mWaitingMessage = 0;
    mCommError = 0;
    mCommErrorWasSignificant = 0;
    mLinkTimeout = 0;
    mRemoteExitGame = 0;
    mRemoteEndGame = 0;
    mAtFinishLine = 0;
    mPingResult = 1;
    mPauseTimeout = -1;
    mLoading = 1;
    mLocalFinishedRace = 0;
    mRemoteFinishedRace = 0;
    mStallTimer = 0;
    mStallThreshold = 0;
    mMessageDisplay = 0;
    mPauseCount[0] = 0;
    mPauseCount[1] = 0;
    mLocalUnplugCount = 0;
    mRemoteUnplugCount = 0;
    mAsyncReadData = 0;
    mAsyncWriteData = 0;
    mAsyncReadSize = 0;
    mNetLatency[0] = SSXApp->TimerPeriod;
    mNetLatency[1] = SSXApp->TimerPeriod;
    mLatency = SSXApp->TimerPeriod;
    mNumSamples = 3;
    mError = 0;
    mDisplayError = 0;
    mLocalDisconnected = 0;
    mRemoteDisconnected = 0;
    mPacketCache = 0;
    mPauseMenu[0] = 0;
    mPauseMenu[1] = 0;
    mSyncWaitComplete = 0;
    mDesync = 0;
    mUnPauseFlag = 0;
    mUnPauseTimer = 0;
    mStallCount = 0;
    mPingCount = 0;
    mPingDelay = 0;
    mPingAddr = 0;
    for (int j = 3; j >= 0; j--) {
        mPingID[j] = 0;
    }
    mRaceStartTime = SSXApp->TimerTick / SSXApp->TimerHz;
    mLocalEndTime = 0;
    mRemoteEndTime = 0;
    mPingTimer = 0;
    mPingSocket = 0;
    mPingReceived = 0;
    for (int i = 0; i < 4; i++) {
        tGameCommQueue* queue = &mReadQueue[i];
        queue->mHead = 0;
        queue->mTail = 0;
        MEM_fill_6C78(queue->mQueue, 0, sizeof(queue->mQueue));
    }
    mWriteQueue.mHead = 0;
    mWriteQueue.mTail = 0;
    MEM_fill_6C78(mWriteQueue.mQueue, 0, sizeof(mWriteQueue.mQueue));
    mCheckSumSent = 0;
    mCheckSumReceived = 0;
    mAITick[0] = -1;
    mAITick[1] = -1;
    MEM_fill_6C78(mCheckSumBuffer[0], 0, sizeof(mCheckSumBuffer[0]));
    MEM_fill_6C78(mCheckSumBuffer[1], 0, sizeof(mCheckSumBuffer[1]));
    mPingSocket = PingRpc_create();
}
#endif

//100%
INCLUDE_ASM("online/gamecomm", _$_9cGameComm);
#ifdef SKIP_ASM
extern "C" void cGameComm_freePacket(cGameComm* arg0, int *arg1);

static inline tGameCommPacket* Peek_6EE0(tGameCommQueue* q)
{
    return q->mTail < q->mHead ? q->mQueue[q->mTail % 32] : 0;
}

static inline tGameCommPacket* Pop_6EE0(tGameCommQueue* q)
{
    return q->mQueue[q->mTail++ % 32];
}

/**
 * Destroys an online game link.
 *
 * Frees mBEBuffer, the packet being received (mPacketCache) and every packet left in the four read queues
 * (cGameComm_freePacket) and destroys the ping object (mPingSocket, PingRpc_destroy).
 */
cGameComm::~cGameComm()
{
    int i;
    if (mBEBuffer) cMemMan_free(mBEBuffer);
    if ((int*)mPacketCache) freePacket((int*)mPacketCache);
    for (i = 0; i < 4; i++) {
        while (Peek_6EE0(&mReadQueue[i])) {
            freePacket((int*)Pop_6EE0(&mReadQueue[i]));
        }
    }
    if (mPingSocket) {
        PingRpc_destroy(mPingSocket);
        mPingSocket = 0;
    }
}
#endif

//100%
INCLUDE_ASM("online/gamecomm", setState__9cGameComm9tGameComm);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
extern "C" void calcLatency__9cGameComm(cGameComm* arg0);
extern "C" void armLinkTimeout__9cGameCommii(cGameComm*, int, int);
/**
 * Switches the handshake and race state machine (mState) to a new tGameComm state.
 *
 * Entering GameActive (14) computes the latency (cGameComm::calcLatency), arms a 3600-frame link timeout and clears the
 * flag cd_discTrayOpenedFlag (clearDiscTrayOpened); GameOver (15) clears the waiting message and the peer's pause; the states 1, 3, ...,
 * 13 (each step's start, not its Wait) arm an 1800-frame timeout. cGameComm::armLinkTimeout skips arming while either side is
 * paused before the start gate.
 *
 * @param mode  the new tGameComm state
 */
// Switches the controller to a new mode, running per-mode setup first.
void cGameComm::setState(tGameComm mode)
{
    switch (mode) {
    case kGameComm_GameActive:
        calcLatency();
        this->armLinkTimeout(3600, 0);
        clearDiscTrayOpened();
        mState = mode;
        return;
    case kGameComm_GameOver:
        mWaitingMessage = 0;
        mPauseMenu[1] = 0;
        break;
    case kGameComm_SendSettings:
    case kGameComm_RecvSettings:
    case kGameComm_SendBE:
    case kGameComm_RecvBE:
    case kGameComm_SendLatency:
    case kGameComm_RecvLatency:
    case kGameComm_InitGameActive:
        this->armLinkTimeout(1800, 0);
        break;
    case kGameComm_SendSettingsWait:
    case kGameComm_RecvSettingsWait:
    case kGameComm_SendBEWait:
    case kGameComm_RecvBEWait:
    case kGameComm_SendLatencyWait:
    case kGameComm_RecvLatencyWait:
        break;
    }
    mState = mode;
}
#endif

//100%
INCLUDE_ASM("online/gamecomm", update__9cGameComm);
#ifdef SKIP_ASM
// PORT: several callees are defined later in the unit with their own parameter types; bind local views by asm label
extern "C" int PingRpc_request_70D8(void* sock, int a1, char* tag, int n) __asm__("PingRpc_request");
extern "C" int PingRpc_pollResponse_70D8(void* sock, char* buf, int* len, int* info) __asm__("PingRpc_pollResponse");

/**
 * Runs one frame of the online game link: ping replies, timers, the packet queues and the pre-race handshake.
 *
 * While the ping server is active (mPingTimer > 0) it counts it down, reads replies from mPingSocket (PingRpc_pollResponse)
 * and stops when one matches a sent ping id (mPingID), else sends up to 4 "SSXPingServer" pings (PingRpc_request), one
 * every 5 frames. Then mStallTimer drops by 0.15 (not below 0), mUnPauseTimer counts down, and it runs
 * cGameComm::updateMessageDisplay, cGameComm::updateTimeout (timeouts) and cGameComm::checkErrors (checkErrors; an
 * error returns), cGameComm::updateReadQueue (updateReadQueue), cGameComm::updateWriteQueue, cGameComm::asyncReadUpdate
 * / cGameComm::asyncWriteUpdate (async read / write updates) and cGameComm::updateCmdQueue (updateCmdQueue), and checks
 * errors again.
 *
 * Last comes the handshake on mState: the server sends its settings (mServerSettings, 0x2C bytes), receives the
 * client's (mClientBroadBand / mClientSignature, 0x14 bytes), sends then receives the BE sync data (mBEBuffer,
 * getSyncData/setSyncData on BE interface 7) and exchanges latencies (mNetLatency, measured with
 * cCommSystem::getLatency), moving through states 1..13 to kGameComm_GameActive (14), where cGameComm::checkActive runs
 * each frame. The client walks the same states with every send and receive swapped. Sends use cGameComm::asyncWrite /
 * cGameComm::asyncWriteComplete (asyncWrite / complete), receives cGameComm::asyncRead / cGameComm::asyncReadComplete.
 *
 * @param vs  the game link (this)
 */
// PORT: the unit declares cGameComm::update as (void*)
void cGameComm::update()
{
    if (mPingTimer > 0) {
        char msg[0x100];
        int info[4];
        int len;
        mPingTimer = mPingTimer - 1;
        for (;;) {
            len = 0x100;
            if (PingRpc_pollResponse_70D8(mPingSocket, msg, &len, info) == 0) {
                break;
            }
            if (strncmp(msg, "SSXPingServer", 13) != 0) {
                continue;
            }
            for (int i = 0; i < mPingCount; i++) {
                if (mPingID[i] == info[2]) {
                    mPingTimer = 0;
                    mPingReceived = 1;
                    break;
                }
            }
            if (mPingTimer <= 0) {
                break;
            }
        }
        if (mPingTimer > 0 && mPingCount < 4) {
            if (mPingDelay > 0) {
                mPingDelay = mPingDelay - 1;
            } else {
                int sock = PingRpc_request_70D8(mPingSocket, mPingAddr, "SSXPingServer", 0xE);
                int k = mPingCount;
                mPingID[k] = sock;
                mPingCount = k + 1;
                mPingDelay = 4;
            }
        }
    }
    mStallTimer = mStallTimer - 0.15f;
    if (mStallTimer < 0.0f) {
        mStallTimer = 0.0f;
    }
    if (mUnPauseTimer > 0) {
        mUnPauseTimer = mUnPauseTimer - 1;
    }
    updateMessageDisplay();
    updateTimeout();
    if (checkErrors() != 0) {
        return;
    }
    updateReadQueue();
    updateWriteQueue();
    asyncReadUpdate();
    asyncWriteUpdate();
    updateCmdQueue();
    if (checkErrors() != 0) {
        return;
    }
    cBENetworkInterface* iface = (cBENetworkInterface*)SSXApp->BE->getInterface(7);
    if (mServer != 0) {
        switch ((unsigned int)mState) {
        case kGameComm_Init:
            setState(kGameComm_SendSettings);
            break;
        case kGameComm_SendSettings:
            asyncWrite(&mServerSettings, 44);
            setState(kGameComm_SendSettingsWait);
            break;
        case kGameComm_SendSettingsWait:
            if (asyncWriteComplete() != 0) {
                setState(kGameComm_RecvSettings);
            }
            break;
        case kGameComm_RecvSettings:
            asyncRead(&mClientBroadBand, 20);
            setState(kGameComm_RecvSettingsWait);
            break;
        case kGameComm_RecvSettingsWait:
            if (asyncReadComplete() != 0) {
                setState(kGameComm_SendBE);
            }
            break;
        case kGameComm_SendBE:
            iface->getSyncData(0, mBEBuffer);
            asyncWrite(mBEBuffer, mBEBufferSize);
            setState(kGameComm_SendBEWait);
            break;
        case kGameComm_SendBEWait:
            if (asyncWriteComplete() != 0) {
                setState(kGameComm_RecvBE);
            }
            break;
        case kGameComm_RecvBE:
            asyncRead(mBEBuffer, mBEBufferSize);
            setState(kGameComm_RecvBEWait);
            break;
        case kGameComm_RecvBEWait:
            if (asyncReadComplete() != 0) {
                iface->setSyncData(1, mBEBuffer);
                setState(kGameComm_SendLatency);
            }
            break;
        case kGameComm_SendLatency:
            mNetLatency[0] = cCommSystem_mCommSystem->getLatency(mChannel);
            asyncWrite(&mNetLatency[0], 4);
            setState(kGameComm_SendLatencyWait);
            break;
        case kGameComm_SendLatencyWait:
            if (asyncWriteComplete() != 0) {
                setState(kGameComm_RecvLatency);
            }
            break;
        case kGameComm_RecvLatency:
            asyncRead(&mNetLatency[1], 4);
            setState(kGameComm_RecvLatencyWait);
            break;
        case kGameComm_RecvLatencyWait:
            if (asyncReadComplete() != 0) {
                setState(kGameComm_InitGameActive);
            }
            break;
        case kGameComm_InitGameActive:
            setState(kGameComm_GameActive);
            break;
        case kGameComm_GameActive:
            checkActive();
            break;
        case kGameComm_GameOver:
            break;
        }
    } else {
        switch ((unsigned int)mState) {
        case kGameComm_Init:
            setState(kGameComm_RecvSettings);
            break;
        case kGameComm_RecvSettings:
            asyncRead(&mServerSettings, 44);
            setState(kGameComm_RecvSettingsWait);
            break;
        case kGameComm_RecvSettingsWait:
            if (asyncReadComplete() != 0) {
                setState(kGameComm_SendSettings);
            }
            break;
        case kGameComm_SendSettings:
            asyncWrite(&mClientBroadBand, 20);
            setState(kGameComm_SendSettingsWait);
            break;
        case kGameComm_SendSettingsWait:
            if (asyncWriteComplete() != 0) {
                setState(kGameComm_RecvBE);
            }
            break;
        case kGameComm_RecvBE:
            asyncRead(mBEBuffer, mBEBufferSize);
            setState(kGameComm_RecvBEWait);
            break;
        case kGameComm_RecvBEWait:
            if (asyncReadComplete() != 0) {
                iface->setSyncData(0, mBEBuffer);
                setState(kGameComm_SendBE);
            }
            break;
        case kGameComm_SendBE:
            iface->getSyncData(1, mBEBuffer);
            asyncWrite(mBEBuffer, mBEBufferSize);
            setState(kGameComm_SendBEWait);
            break;
        case kGameComm_SendBEWait:
            if (asyncWriteComplete() != 0) {
                setState(kGameComm_RecvLatency);
            }
            break;
        case kGameComm_RecvLatency:
            asyncRead(&mNetLatency[0], 4);
            setState(kGameComm_RecvLatencyWait);
            break;
        case kGameComm_RecvLatencyWait:
            if (asyncReadComplete() != 0) {
                setState(kGameComm_SendLatency);
            }
            break;
        case kGameComm_SendLatency:
            mNetLatency[1] = cCommSystem_mCommSystem->getLatency(mChannel);
            asyncWrite(&mNetLatency[1], 4);
            setState(kGameComm_SendLatencyWait);
            break;
        case kGameComm_SendLatencyWait:
            if (asyncWriteComplete() != 0) {
                setState(kGameComm_InitGameActive);
            }
            break;
        case kGameComm_InitGameActive:
            setState(kGameComm_GameActive);
            break;
        case kGameComm_GameActive:
            checkActive();
            break;
        case kGameComm_GameOver:
            break;
        }
    }
}
#endif

//100%
INCLUDE_ASM("online/gamecomm", localDisconnected__9cGameCommb);
#ifdef SKIP_ASM
/**
 * Marks this machine as disconnected from the online game.
 *
 * If @p force is set, or there is no error (mError) and the race is not over (mState < kGameComm_GameOver), and this
 * machine's end time (mLocalEndTime) is not stamped yet, it stores the current time (SSXApp +0x18 / +0x10). Then clears
 * mConnected, mRaceInProgress and mPauseMenu[1] (the peer's pause) and sets mLocalDisconnected (reported as "DIDQUIT").
 *
 * @param force      non-zero to stamp the end time even after an error or the end of the race
 */
void cGameComm::localDisconnected(bool force)
{
    if (((force != 0) || ((mError == 0) && (mState < kGameComm_GameOver))) && (mLocalEndTime == 0)) {
        mLocalEndTime = (int) ((int) (SSXApp->TimerTick) / (int) (SSXApp->TimerHz));
    }
    mConnected = 0;
    mRaceInProgress = 0;
    mPauseMenu[1] = 0;
    mLocalDisconnected = 1;
}
#endif

//100%
INCLUDE_ASM("online/gamecomm", setCommError__9cGameComm);
#ifdef SKIP_ASM
/**
 * Records the first comm error of the session for the results report.
 *
 * Only the first call acts: sets mCommError, sets mCommErrorWasSignificant when the game was not over (mState
 * below GameOver) and not both riders had finished, packs 11 flags into mFlagsOnCommError (mLocalFinishedRace
 * in bit 0 ... mLoading in bit 10) and copies mState into mStateOnCommError.
 */
void cGameComm::setCommError()
{
    if (mCommError == 0) {
        mCommError = 1;
        int *significant = (int *)(&mCommErrorWasSignificant);
        int isSignificant = 0;
        if (mLocalFinishedRace == 0 || mRemoteFinishedRace == 0) {
            int lateState = mState >= kGameComm_GameOver;
            if (!lateState) isSignificant = 1;
        }
        *significant = isSignificant;
        mFlagsOnCommError = (unsigned int)(mLocalFinishedRace | (mRemoteFinishedRace << 1) | (mLocalDisconnected << 2) | (mRemoteDisconnected << 3)
            | (mGameStartGate << 4) | (mRaceInProgress << 5) | (mAlone << 6) | (mRemoteExitGame << 7)
            | (mRemoteEndGame << 8) | (mAtFinishLine << 9) | (mLoading << 10));
        mStateOnCommError = mState;
    }
}
#endif

//100%
INCLUDE_ASM("online/gamecomm", updateTimeout__9cGameComm);
#ifdef SKIP_ASM
/**
 * Counts down the game link's overlay and pause timeouts.
 *
 * Only without an error display, while not alone, and with no error or no race in progress: mOverlayTimeout counts down
 * when positive unless both players are in the pause menu, and mPauseTimeout counts down when positive.
 * cGameComm::update calls it.
 *
 */
void cGameComm::updateTimeout()
{
    if (mDisplayError == 0 && mAlone == 0 && (mError == 0 || mRaceInProgress == 0)) {
        int overlayTimeout = mOverlayTimeout;
        if (overlayTimeout > 0) {
            if (mPauseMenu[0] == 0 || mPauseMenu[1] == 0) {
                mOverlayTimeout = overlayTimeout - 1;
            }
        }
        int pauseTimeout = mPauseTimeout;
        if (pauseTimeout > 0) {
            mPauseTimeout = pauseTimeout - 1;
        }
    }
}
#endif

//100%
INCLUDE_ASM("online/gamecomm", checkErrors__9cGameComm);
#ifdef SKIP_ASM
extern "C" void displayError__9cGameComm(cGameComm* self);
extern "C" void updateDisplayError__9cGameComm(cGameComm* self);

/**
 * Checks the game link for errors and starts the error display; returns whether there is one.
 *
 * In order: a running error display is updated (cGameComm::updateDisplayError); an existing error returns true; a
 * remote end of game, a channel error (cCommSystem::getError, also cGameComm::setCommError), 3 or more of the local or
 * remote counts
 * +0x54 / +0x58 (mCheating 3), 6 or more pauses (mCheating 2), mStallTimer reaching 3600 or the link timeout +0x94
 * running out (+0x2C set, cGameComm::setCommError) each show the error (cGameComm::displayError) and return true.
 *
 * @return true when there is an error
 */
bool cGameComm::checkErrors()
{
    if (mDisplayError > 0) {
        updateDisplayError();
        return true;
    }
    if (mError != 0) return true;
    if (mRemoteEndGame != 0) {
        displayError();
        return true;
    }
    if (cCommSystem_mCommSystem->getError(mChannel) != 0) {
        setCommError();
        displayError();
        return true;
    }
    if (mLocalUnplugCount >= 3) {
        mCheating[0] = 3;
        displayError();
        return true;
    }
    if (mPauseCount[0] >= 6) {
        mCheating[0] = 2;
        displayError();
        return true;
    }
    if (mRemoteUnplugCount >= 3) {
        mCheating[1] = 3;
        displayError();
        return true;
    }
    if (mPauseCount[1] >= 6) {
        mCheating[1] = 2;
        displayError();
        return true;
    }
    if (mStallTimer >= 3600.0f) {
        setCommError();
        displayError();
        return true;
    }
    if (mLinkTimeout <= 0) return false;
    if (--mLinkTimeout > 0) return false;
    mLinkTimedOut = 1;
    setCommError();
    displayError();
    return true;
}
#endif

//100%
INCLUDE_ASM("online/gamecomm", displayError__9cGameComm);
#ifdef SKIP_ASM
extern "C" void cVoipMan_disconnect_78F8(int) __asm__("disconnect__8cVoipMan");
extern int VoipMan;

/**
 * Ends the online session on an error: stops input syncing and brings up the online-error overlay.
 *
 * Always clears the waiting message, the peer's pause and the unpause flag and timer. On the first error
 * only, it sets mCheating[0] to 4 if this machine's controller is unplugged mid-race with no other error,
 * closes the voice link (cVoipMan::disconnect on VoipMan, probably cVoipMan), lets the connection popup close,
 * clears mSyncInput and mConnected, sets mError and mDisplayError and runs updateDisplayError.
 */
void cGameComm::displayError()
{
    mWaitingMessage = 0;
    mPauseMenu[1] = 0;
    mUnPauseFlag = 0;
    mUnPauseTimer = 0;
    if (mError == 0) {
        if (mDesync == 0 && mCheating[0] == 0) {
            if ((mCommError == 0 || mRemoteExitGame != 0) && mLocalFinishedRace == 0 && mRaceInProgress != 0) {
                if (SSXApp->Game->ControllerUnplugged != 0) {
                    mCheating[0] = 4;
                }
            }
        }
        if (VoipMan != 0) {
            cVoipMan_disconnect_78F8(VoipMan);
        }
        updateMessageDisplay();
        mSyncInput = 0;
        mConnected = 0;
        mError = 1;
        mDisplayError = 1;
        updateDisplayError();
    }
}
#endif

//100%
INCLUDE_ASM("online/gamecomm", updateDisplayError__9cGameComm);
#ifdef SKIP_ASM
/**
 * Counts down a pending error display and then raises the online-error overlay.
 *
 * Waits while mLoading is set and until the UI stack's current state is empty or of kind 5. When
 * mDisplayError reaches 0 it triggers overlay 0x27 (cOVState_PAUSE_ONLINE_ERROR) and pushes 13 onto the stack
 * at cPauseState_Stack (cPauseState_Flags = cPauseState_FlagsTable[13]), which the overlays pop.
 */
void cGameComm::updateDisplayError()
{
    if (mLoading == 0 && mDisplayError > 0) {
        char *uiEngine = (char*)SSXApp->Game->UI;
        char *st;
        if (uiEngine != 0 && (uiEngine += 0x18) != 0 &&
            ((st = (char*)((cUIStateStack*)uiEngine)->getCurrentState(), st == 0) || (st[29] & 0x3F) == 5)) {
            int n = mDisplayError - 1;
            mDisplayError = n;
            if (n <= 0) {
                cOVStateManager_triggerOverlay(39);
                int idx = cPauseState_StackIdx + 1;
                cPauseState_Stack[idx] = 13;
                cPauseState_Flags = cPauseState_FlagsTable[13];
                cPauseState_StackIdx = idx;
            }
        }
    }
}
#endif

//100%
INCLUDE_ASM("online/gamecomm", checkActive__9cGameComm);
#ifdef SKIP_ASM
/**
 * Watches the game link for a stalled or silent peer.
 *
 * Without mCheating[0] and with the local player not in the pause menu: once the start gate is up and the peer is not
 * paused or unpausing, it counts mStallThreshold and +0x60; in AI states 4 and 5 mStallTimer grows once mStallThreshold
 * reaches 10 (mStallCount counts each time it reaches 10). At 60 for +0x60 mWaitingMessage is set. During a race a
 * desync, or 1800 frames of +0x5C (counted while the peer is not paused), raise the comm error and show it. Last, when
 * cd_discTrayOpenedFlag is set, mCheating[0] becomes 1 and the error is shown.
 *
 */
void cGameComm::checkActive()
{
    if (mCheating[0] != 0) return;
    if (mPauseMenu[0] == 0) {
        if (mGameStartGate != 0) {
            if (mPauseMenu[1] == 0 && mUnPauseTimer <= 0) {
                cSSXApp* appObj = SSXApp;
                int n = ++mStallThreshold;
                ++mWaitingTimer;
                unsigned int st = appObj->Game->AI->CurrentAIState - 4;
                if (st < 2) {
                    if (n >= 10) mStallTimer += 1.0f;
                    if (mStallThreshold == 10) ++mStallCount;
                }
            }
            if (mWaitingTimer == 60) mWaitingMessage = 1;
        }
        if (mRaceInProgress != 0) {
            if (mDesync != 0) {
                setCommError();
                displayError();
                return;
            }
            if (mPauseMenu[1] == 0) ++mSyncInputDelay;
            if (mSyncInputDelay >= 1800) {
                mLinkTimedOut = 1;
                setCommError();
                displayError();
                return;
            }
        }
    }
    if (cd_discTrayOpenedFlag != 0) {
        mCheating[0] = 1;
        displayError();
    }
}
#endif

//100%
INCLUDE_ASM("online/gamecomm", readPacket__9cGameCommiPvi);
#ifdef SKIP_ASM
extern "C" void updateReadQueue__9cGameComm(cGameComm* c);

/**
 * Pops the oldest received packet of one type and copies its payload out.
 *
 * Returns 0 after a link error. Otherwise it first queues newly received packets (cGameComm::updateReadQueue,
 * updateReadQueue), then copies and frees the oldest packet of type @p ch. An input packet (type 0) also
 * clears the silence counters and the waiting message, and an armed link timeout is re-armed to 1800 frames.
 *
 * @param ch      packet type, which picks the read queue: 0 input samples, 1 chat, 2 BE sync data, 3 commands
 * @param dst     buffer for the payload
 * @param maxsize  size of @p dst; never checked, so the whole payload (up to 236 bytes) is copied
 * @return the payload length (packet size minus the 4-byte header), or 0 when the queue is empty or after an
 *         error
 */
int cGameComm::readPacket(int ch, void* dst, int maxsize)
{
    cGameComm* gameComm = this;
    if (gameComm->mError != 0) return 0;
    gameComm->updateReadQueue();
    tGameCommQueue* queue = &gameComm->mReadQueue[ch];
    if (queue->mTail != queue->mHead) {
        tGameCommPacket* packet = queue->mQueue[queue->mTail++ % 32];
        int len = packet->mSize - 4;
        MEM_copy(dst, packet->mData, len);
        gameComm->freePacket((int*)packet);
        if (ch == 0) {
            gameComm->mSyncInputDelay = 0;
            gameComm->mWaitingTimer = 0;
            gameComm->mStallThreshold = 0;
            gameComm->mWaitingMessage = 0;
        }
        if (gameComm->mLinkTimeout > 0) gameComm->armLinkTimeout(1800, 0);
        return len;
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("online/gamecomm", updateReadQueue__9cGameComm);
#ifdef SKIP_ASM
// From candidtheartist's fork (github.com/candidtheartist/ssx3), via its pull request to this repository.


static inline int queueFull_7CD8(tGameCommQueue* q)
{
    return q->mHead - q->mTail >= 0x1F;
}

// Moves received packets into their channel queue. A packet that cannot be
// fetched is freed; the whole fetch sits in the loop condition, as in the original.
/**
 * Moves received packets into the game link's per-type queues.
 *
 * While the link has no error (mError): a packet already held (mPacketCache) or a new one (cGameComm::allocPacket,
 * filled by cCommSystem::readPacket from the link's channel mChannel, up to 0xF0 bytes) goes to the read queue of its
 * type byte (mReadQueue, 32 slots each); a packet that could not be filled is deleted and the loop ends. It also
 * stops, keeping the packet held, when that queue has 31 or more packets.
 *
 */
void cGameComm::updateReadQueue()
{
    while (mError == 0
           && (mPacketCache != 0
               || (mPacketCache = (tGameCommPacket*)allocPacket(),
                   cCommSystem_mCommSystem->readPacket(mChannel,
                                          mPacketCache, 0xF0) != 0)
               || (operator_delete((int*)mPacketCache), mPacketCache = 0, 0))) {
        tGameCommPacket* inPacket = mPacketCache;
        tGameCommQueue* typeQueue = &mReadQueue[inPacket->mType];
        if (queueFull_7CD8(typeQueue)) {
            return;
        }
        typeQueue->mQueue[typeQueue->mHead++ % 32] = inPacket;
        mPacketCache = 0;
    }
}
#endif

//100%
INCLUDE_ASM("online/gamecomm", updateWriteQueue__9cGameComm);
#ifdef SKIP_ASM
/**
 * Sends the packets waiting in the write queue, oldest first, until the channel refuses one.
 *
 * Each packet goes to the comm system's writePacket for this link's channel (cCommSystem::writePacket); a sent packet
 * is popped and freed (cGameComm_freePacket). It stops at once after a link error.
 */
void cGameComm::updateWriteQueue()
{
    if (mWriteQueue.mTail != mWriteQueue.mHead) {
        do {
            if (mError != 0) return;
            int idx = mWriteQueue.mTail;
            tGameCommPacket* item;
            if (idx < mWriteQueue.mHead) {
                item = mWriteQueue.mQueue[idx % 32];
            } else {
                item = 0;
            }
            if (cCommSystem_mCommSystem->writePacket(mChannel, item, item->mSize) == 0) return;
            mWriteQueue.mTail = mWriteQueue.mTail + 1;
            freePacket((int*)item);
        } while (mWriteQueue.mTail != mWriteQueue.mHead);
    }
}
#endif

//100%
INCLUDE_ASM("online/gamecomm", writePacket__9cGameCommiPCvi);
#ifdef SKIP_ASM
/**
 * Sends a packet to the peer, queueing it when it cannot go out now.
 *
 * Returns 0 after a link error (mError). Otherwise flushes the write queue (cGameComm::updateWriteQueue), builds the
 * packet: type byte, player id 0, size @p len + 4 and the data. When the write queue (mWriteQueue) is empty and the
 * channel (mChannel) takes it (cCommSystem::writePacket) it is sent at once; otherwise a copy (cGameComm::allocPacket)
 * is queued.
 *
 * @param type  the packet type
 * @param data  the data
 * @param len  the data size (at most 0xEC)
 * @return true when sent or queued, false when busy
 */
bool cGameComm::writePacket(int type, const void* data, int len)
{
    tGameCommPacket pkt;
    if (mError != 0) return false;
    updateWriteQueue();
    pkt.mType = type;
    pkt.mSize = len + 4;
    pkt.mPlayerID = 0;
    MEM_copy(pkt.mData, data, len);
    if (mWriteQueue.mTail == mWriteQueue.mHead) {
        if (cCommSystem_mCommSystem->writePacket(mChannel, &pkt, pkt.mSize)) return true;
    }
    {
        tGameCommPacket* queuedPacket = (tGameCommPacket*)allocPacket();
        MEM_copy(queuedPacket, &pkt, pkt.mSize);
        mWriteQueue.mQueue[(mWriteQueue.mHead)++ % 32] = queuedPacket;
    }
    return true;
}
#endif

//100%
INCLUDE_ASM("online/gamecomm", updateCmdQueue__9cGameComm);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
// PORT: the unit declares this as (void*, int, int, int); dst is the packet buffer
// PORT: defined later in the unit with a struct param; bind a void* view by asm label

/**
 * Handles the command packets received from the peer.
 *
 * Reads 12-byte packets of type 3 (cGameComm::readPacket) and by the command byte: 0 (pause) arms the link timeout
 * (cGameComm::armLinkTimeout, 3660, forced) unless locally paused, marks the peer paused and counts its pauses (mPauseCount[1]);
 * 1 (unpause) clears the peer's pause, resets the overlay timeout to 1200 when running and arms 1800 frames or
 * cGameComm::setUnPauseTimer; 2 counts mRemoteUnplugCount; 3 sets mSyncWaitComplete; 4 stores the peer's tick
 * (mAITick[1]) and checksum in its ring (mCheckSumBuffer[1]); 5 marks the peer as exited (mRemoteExitGame,
 * mRemoteDisconnected), records its end time (mRemoteEndTime) and may set mRemoteEndGame.
 */
void cGameComm::updateCmdQueue()
{
    tGameCmdPacket msg;
    while (readPacket(3, &msg, 0xC)) {
        switch (msg.Cmd) {
        case 0:
            if (mGameStartGate == 0) {
                this->armLinkTimeout(3660, 1);
            } else {
                mUnPauseFlag = 1;
            }
            mPauseMenu[1] = 1;
            mSyncInputDelay = 0;
            mPauseCount[1]++;
            mUnPauseTimer = 0;
            break;
        case 1:
            mSyncInputDelay = 0;
            mPauseMenu[1] = 0;
            if (mPauseMenu[0] != 0 && mOverlayTimeout > 0) {
                mOverlayTimeout = 1200;
            }
            mUnPauseFlag = 0;
            mWaitingTimer = 0;
            mWaitingMessage = 0;
            if (mGameStartGate == 0) {
                this->armLinkTimeout(1800, 0);
            } else {
                setUnPauseTimer();
            }
            break;
        case 3:
            mSyncWaitComplete = 1;
            break;
        case 5:
            mRemoteExitGame = 1;
            if (mRemoteEndTime == 0) {
                mRemoteEndTime = SSXApp->TimerTick / SSXApp->TimerHz;
            }
            mPauseMenu[1] = 0;
            mConnected = 0;
            mRemoteDisconnected = 1;
            if (mError == 0 && mState < kGameComm_GameOver) {
                mRemoteEndGame = 1;
            }
            break;
        case 2:
            mRemoteUnplugCount++;
            break;
        case 4:
            mCheckSumReceived = 1;
            mAITick[1] = msg.AITick;
            mCheckSumBuffer[1][msg.AITick / 60 % 60] = msg.CheckSum;
            break;
        }
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("online/gamecomm", cGameComm_getQueuedChat);
#ifdef SKIP_ASM
extern "C" int cGameComm_readPacket_8160(int, int, int, int) __asm__("readPacket__9cGameCommiPvi");

/**
 * Reads a text message from the peer (a packet of type 1, cGameComm::readPacket).
 *
 * The chat screens (cOVState::onUpdate_HandleIncomingChat and the trophy screen) call it with a 65-byte buffer.
 *
 * @param gameComm  the game link
 * @param data  the buffer
 * @param maxSize  its size
 * @return true when a message was read
 */
extern "C" bool cGameComm_getQueuedChat(int gameComm, int data, int maxSize) {
    return cGameComm_readPacket_8160(gameComm, 1, data, maxSize) > 0;
}
#endif

//100%
INCLUDE_ASM("online/gamecomm", allocPacket__9cGameComm);
#ifdef SKIP_ASM
/**
 * Allocates a 0xF0-byte game packet ("tGameCommPacket", cMemMan_alloc).
 *
 * The C declares no parameters; callers pass the game link, which is not used.
 *
 * @return the packet
 */
void* cGameComm::allocPacket() {
    return cMemMan_alloc(0xF0, "tGameCommPacket", 0x20000000, 0);
}
#endif

//100%
INCLUDE_ASM("online/gamecomm", cGameComm_freePacket);
#ifdef SKIP_ASM
/**
 * Frees a game packet (operator delete).
 *
 * @param packet  the packet
 */
void cGameComm::freePacket(int *packet)
{
    operator_delete(packet);
}
#endif

//100%
INCLUDE_ASM("online/gamecomm", asyncReadComplete__C9cGameComm);
#ifdef SKIP_ASM
/**
 * Tells whether the game link's large read has finished (mAsyncReadData is 0).
 *
 * @return true when no read is pending
 */
bool cGameComm::asyncReadComplete() const
{
    return mAsyncReadData == 0;
}
#endif

//100%
INCLUDE_ASM("online/gamecomm", asyncRead__9cGameCommPvi);
#ifdef SKIP_ASM
/**
 * Starts a large read into a buffer: stores @p data (mAsyncReadData) and @p size (mAsyncReadSize).
 *
 * cGameComm::asyncReadUpdate fills it piece by piece.
 *
 * @param data  the buffer
 * @param size  bytes to read
 */
void cGameComm::asyncRead(void* data, int size)
{
    mAsyncReadData = (char*)data;
    mAsyncReadSize = size;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("online/gamecomm", asyncReadUpdate__9cGameComm);
#ifdef SKIP_ASM
/**
 * Continues a large read: fills the pending buffer from packets of type 2.
 *
 * While a buffer is pending it reads pieces of at most 236 bytes (cGameComm::readPacket), advancing the buffer and
 * reducing the size, until no packet is waiting or the size reaches 0 (then the read is cleared).
 *
 */
void cGameComm::asyncReadUpdate()
{
    char* readData;
    while ((readData = mAsyncReadData) != 0) {
        int n = mAsyncReadSize;
        if (n >= 237) n = 236;
        if (readPacket(2, readData, n) == 0) break;
        mAsyncReadData += n;
        int rem = mAsyncReadSize - n;
        mAsyncReadSize = rem;
        if (rem <= 0) {
            mAsyncReadData = 0;
            mAsyncReadSize = 0;
        }
    }
}
#endif

//100%
INCLUDE_ASM("online/gamecomm", asyncWriteComplete__C9cGameComm);
#ifdef SKIP_ASM
/**
 * Tells whether the game link's large write has finished (mAsyncWriteData is 0).
 *
 * @return true when no write is pending
 */
bool cGameComm::asyncWriteComplete() const
{
    return mAsyncWriteData == 0;
}
#endif

//100%
INCLUDE_ASM("online/gamecomm", asyncWrite__9cGameCommPvi);
#ifdef SKIP_ASM
/**
 * Starts a large write from a buffer: stores @p data (mAsyncWriteData) and @p size (mAsyncWriteSize).
 *
 * cGameComm::asyncWriteUpdate sends it piece by piece.
 *
 * @param data  the buffer
 * @param size  bytes to send
 */
void cGameComm::asyncWrite(void* data, int size)
{
    mAsyncWriteData = (char*)data;
    mAsyncWriteSize = size;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("online/gamecomm", asyncWriteUpdate__9cGameComm);
#ifdef SKIP_ASM
/**
 * Continues a large write: sends the next piece of the pending buffer as a packet of type 2.
 *
 * Only when the write queue is empty: sends at most 236 bytes (cGameComm::writePacket) and, when that worked, advances the
 * buffer and reduces the size, clearing the write when it reaches 0.
 *
 */
void cGameComm::asyncWriteUpdate()
{
    char* writeData = mAsyncWriteData;
    if (writeData != 0 && mWriteQueue.mTail == mWriteQueue.mHead) {
        int n = mAsyncWriteSize;
        if (n >= 237) n = 236;
        if (writePacket(2, writeData, n) != 0) {
            mAsyncWriteData += n;
            int rem = mAsyncWriteSize - n;
            mAsyncWriteSize = rem;
            if (rem <= 0) {
                mAsyncWriteData = 0;
                mAsyncWriteSize = 0;
            }
        }
    }
}
#endif

//100%
INCLUDE_ASM("online/gamecomm", calcLatency__9cGameComm);
#ifdef SKIP_ASM
/**
 * Sets the game link's latency (mLatency) to the larger of the two measured latencies, at least one frame period
 * (SSXApp +0x14).
 *
 * cGameComm::setState calls it.
 *
 */
void cGameComm::calcLatency()
{
    cSSXApp* app = SSXApp;
    float latency1 = mNetLatency[1];
    float latency0 = mNetLatency[0];
    float maxLatency = MaxOf(latency1, latency0);
    mLatency = maxLatency;
    float frameTime = app->TimerPeriod;
    if (maxLatency < frameTime) {
        mLatency = frameTime;
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("online/gamecomm", getLatency__9cGameComm);
#ifdef SKIP_ASM
/**
 * Returns the game link's input latency: the channel's latency (cCommSystem::getLatency on channel +0x6C) plus mNumSamples frame
 * periods (SSXApp +0x14).
 *
 * cInputSync_preupdate divides it by the frame period.
 *
 * @return the latency
 */
float cGameComm::getLatency()
{
    return cCommSystem_mCommSystem->getLatency(mChannel)
           + ((float) (mNumSamples) * (SSXApp->TimerPeriod));
}
#endif

//100%
INCLUDE_ASM("online/gamecomm", startServerPing__9cGameCommii);
#ifdef SKIP_ASM
extern "C" int PingRpc_request_83A8(void *, int, char *, int) __asm__("PingRpc_request");

/**
 * Starts pinging a server through the game link's ping object.
 *
 * Only when no ping is running (+0x138 not positive): clears the ping count (+0xB8), stores the address (+0xC0), sends
 * the first ping "SSXPingServer" (PingRpc_request on the ping object +0x140, size 0xE) and keeps its id, sets +0xBC to 4,
 * the running time (+0x138) to @p durationSecs * 60 frames and clears +0x13C. +0x13C is set when the connection is not
 * broadband. The online-error pause screen calls it with the lobby server's address and 3.
 *
 * @param serverAddr  the server address
 * @param durationSecs  how long to ping, in seconds
 */
void cGameComm::startServerPing(int serverAddr, int durationSecs)
{
    if (mPingTimer <= 0) {
        mPingCount = 0;
        mPingAddr = serverAddr;
        mPingID[mPingCount++] =
            PingRpc_request_83A8(mPingSocket, serverAddr, "SSXPingServer", 0xE);
        mPingDelay = 4;
        mPingTimer = durationSecs * 0x3C;
        mPingReceived = 0;
    }
    if (cCommSystem_mCommSystem->mBroadBand == 0) {
        mPingReceived = 1;
    }
}
#endif

//100%
INCLUDE_ASM("online/gamecomm", syncGame__9cGameComm);
#ifdef SKIP_ASM
extern "C" void MEM_fill_8448(char* p, int c, int n) __asm__("MEM_fill");
extern "C" void GMsrand(unsigned int seed);

static inline int ggSynced_8448(cGameComm* gameComm) { return gameComm->mState == kGameComm_GameActive; }
static inline int ggDropped_8448(cGameComm* gameComm) { return gameComm->mError; }


/**
 * Runs the blocking pre-race handshake with the peer: exchanges back-end sync data and the AI random state.
 *
 * Packs this side's BE sync data into mBEBuffer (player 0 on the host; the client first swaps the option
 * records and gives player 1 player 0's controller), saves the AI random state and pumps update
 * (cGameComm::update) until GameActive or an error. Then it runs postInitBE, restores the AI random state from
 * mServerSettings, stores mLatency in networkOpt.fLatency, uses 2 input samples per packet when both sides
 * are broadband, and raises a comm error when the two build signatures differ.
 */
// Joins the game session: sets up the sync buffer and this side's name slot, then pumps
// messages until the sync state (0xE) is reached or the link drops.
void cGameComm::syncGame()
{
    cBENetworkInterface* iface = (cBENetworkInterface*)SSXApp->BE->getInterface(7);
    mBEBuffer = (char*)operator_new((unsigned int)mBEBufferSize, "bebuffer", 0x100, 0);
    iface->preInitBE();
    if (cBENetworkInterface_networkOpt.bIsHost != 0) {
        MEM_fill_8448(mServerSettings.mSignature, 0, 0x10);
        strncpy(mServerSettings.mSignature, "NA_R_F004", 0xF);
        mServerSettings.mBroadBand = cCommSystem_mCommSystem->mBroadBand;
        iface->getSyncData(0, mBEBuffer);
        iface->setSyncData(0, mBEBuffer);
    } else {
        cBERules_swap();
        MEM_fill_8448(mClientSignature, 0, 0x10);
        strncpy(mClientSignature, "NA_R_F004", 0xF);
        mClientBroadBand = cCommSystem_mCommSystem->mBroadBand;
        iface->getSyncData(1, mBEBuffer);
        iface->setSyncData(1, mBEBuffer);
        cBENewPlayerInterface* ui = (cBENewPlayerInterface*)cBE::getBE()->getInterface(1);
        ui->setPlayerCtrlID(1, ui->getPlayerCtrlID(0));
        ui->submit();
    }
    AIgetseed(&mServerSettings);
    while (!ggSynced_8448(this) && ggDropped_8448(this) == 0) {
        update();
        THREAD_yieldticks(1);
    }
    if (mBEBuffer) {
        cMemMan_free(mBEBuffer);
    }
    mNumSamples = 3;
    mBEBuffer = 0;
    if (mError == 0) {
        iface->postInitBE();
        AIsetseed(&mServerSettings);
        GMsrand(AIrand());
        cBENetworkInterface_networkOpt.fLatency = mLatency;
        if (mServerSettings.mBroadBand != 0 && mClientBroadBand != 0) {
            mNumSamples = 2;
        }
        if (mError == 0 && strncmp(mServerSettings.mSignature, mClientSignature, 9) != 0) {
            setCommError();
            displayError();
        }
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("online/gamecomm", syncWait__9cGameComm);
#ifdef SKIP_ASM
/**
 * Waits for the peer at the end of loading by exchanging the sync-wait command (3).
 *
 * The host sends command 3 first and then waits; the client waits for the host's and then answers. While
 * waiting it pumps update (cGameComm::update) with a 3600-frame link timeout armed, until mSyncWaitComplete or an
 * error. Afterwards it disarms the timeout (mLinkTimeout) and clears mLoading.
 */
void cGameComm::syncWait()
{
    char buf[12];
    SSXApp->BE->getInterface(7);
    if (cBENetworkInterface_networkOpt.bIsHost != 0) {
        buf[0] = 3;
        writePacket(3, buf, 0xC);
    }
    this->armLinkTimeout(3600, 0);
    while (mSyncWaitComplete == 0 && mError == 0) {
        update();
        THREAD_yieldticks(1);
    }
    mLinkTimeout = 0;
    if (mError == 0 && cBENetworkInterface_networkOpt.bIsHost == 0) {
        buf[0] = 3;
        writePacket(3, buf, 0xC);
    }
    mLoading = 0;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("online/gamecomm", sendPauseCmd__9cGameCommb);
#ifdef SKIP_ASM
/**
 * Tells the peer that this machine paused or unpaused, and updates the local pause bookkeeping.
 *
 * Needs a live link. Pausing sets mPauseMenu[0], counts mPauseCount[0] and force-arms a 3660-frame link
 * timeout before the start gate, or sets mUnPauseFlag after it. Unpausing clears those, the silence counters
 * and the waiting message, then arms an 1800-frame timeout or, after the gate, starts the unpause countdown.
 * Only the command byte (0 or 1) of the 12-byte payload is set; the rest is uninitialised stack.
 *
 * @param pause  nonzero to pause, 0 to unpause
 */
void cGameComm::sendPauseCmd(bool pause)
{
    char buf[12];
    if (mError == 0 && mConnected != 0) {
        if (pause != 0) {
            if (mGameStartGate == 0) {
                this->armLinkTimeout(3660, 1);
            } else {
                mUnPauseFlag = 1;
            }
            buf[0] = 0;
            mPauseMenu[0] = 1;
            mPauseCount[0] = mPauseCount[0] + 1;
            mUnPauseTimer = 0;
            mSyncInputDelay = 0;
        } else {
            buf[0] = 1;
            mPauseMenu[0] = 0;
            mUnPauseFlag = 0;
            mWaitingTimer = 0;
            mWaitingMessage = 0;
            mSyncInputDelay = 0;
            if (mGameStartGate == 0) {
                this->armLinkTimeout(1800, 0);
            } else {
                setUnPauseTimer();
            }
        }
        writePacket(3, buf, 0xC);
    }
}
#endif

//100%
INCLUDE_ASM("online/gamecomm", armLinkTimeout__9cGameCommii);
#ifdef SKIP_ASM
/**
 * Arms the game link's link timeout (+0x94, which cGameComm::checkErrors counts down).
 *
 * Stores @p timeoutFrames when @p forceArm is set, when neither player is in the pause menu, or once the start gate is up.
 *
 * @param timeoutFrames  the timeout in frames (1800, 3600 or 3660)
 * @param forceArm  nonzero to store it in any case
 */
void cGameComm::armLinkTimeout(int timeoutFrames, int forceArm)
{
    if ((forceArm != 0) || ((mPauseMenu[1] == 0) && (mPauseMenu[0] == 0)) || (mGameStartGate != 0)) {
        mLinkTimeout = timeoutFrames;
    }
}
#endif

//100%
INCLUDE_ASM("online/gamecomm", setUnPauseTimer__9cGameComm);
#ifdef SKIP_ASM
/**
 * Starts the 180-frame unpause countdown (mUnPauseTimer) when the race can resume, otherwise clears it.
 *
 * The countdown starts only outside game state 2, with a live link (no error, not alone, connected), before
 * GameOver, with neither side paused, the AI's EndOfRaceTimer at 0 or below, and not in AI state 4 with more
 * than 150 countdown ticks left.
 */
void cGameComm::setUnPauseTimer()
{
    cGame *game;
    cAI *gameAI;
    mUnPauseTimer = 0;
    game = ((SSXApp)->Game);
    if (game->mCurrentStateID != kGFSM_PreEvent && mError == 0 && mAlone == 0 && mConnected != 0
        && mState < kGameComm_GameOver
        && ((gameAI = game->AI, gameAI->CurrentAIState != AIS_Countdown) || gameAI->CountdownTicksLeft < 151)
        && gameAI->EndOfRaceTimer <= 0 && mPauseMenu[0] == 0 && mPauseMenu[1] == 0) {
        mUnPauseTimer = 180;
    }
}
#endif

//100%
INCLUDE_ASM("online/gamecomm", setFinishRaceAlone__9cGameComm);
#ifdef SKIP_ASM
/**
 * Lets the local player finish the race alone: clears mWaitingMessage and the peer's pause flag, sets mAlone.
 *
 * cAI::finishRemotePlayer calls it.
 *
 */
void cGameComm::setFinishRaceAlone()
{
    mWaitingMessage = 0;
    mAlone = 1;
    mPauseMenu[1] = 0;
}
#endif

//100%
INCLUDE_ASM("online/gamecomm", gameStartGate__9cGameComm);
#ifdef SKIP_ASM
/**
 * Notes that the race's start gate is up: arms the start-gate flag while the game is still running.
 *
 * Only while mState is below kGameComm_GameOver (15): clears the link timeout mLinkTimeout and sets mGameStartGate.
 * Called by cGFGateState::gainFocus. On Tour also clears mRaceInProgress and runs heatInit here.
 *
 */
void cGameComm::gameStartGate()
{
    if (mState < kGameComm_GameOver) {
        mLinkTimeout = 0;
        mGameStartGate = 1;
    }
}
#endif

//100%
INCLUDE_ASM("online/gamecomm", gameStartRace__9cGameComm);
#ifdef SKIP_ASM
extern "C" int BuddyMan_isLoggedIn_8988(BuddyMan *) __asm__("BuddyMan_isLoggedIn");

/**
 * Marks the online race as started and tells the buddy server that this player is racing.
 *
 * Does nothing once the game is over. Creates (BuddyMan::createInstance) and connects (BuddyMan::reconnect) BuddyMan
 * when needed, then sets its presence to LOCID 9 with the opponent (LobbyMan mOpponent) through BuddyMan::setPresence.
 * Stores the start time (SSXApp +0x18 / +0x10) in mRaceStartTime, sets mRaceInProgress and disarms the link timeout.
 */
void cGameComm::gameStartRace()
{
    if (mState < kGameComm_GameOver) {
        if (BuddyMan_mBuddyMan == 0) {
            BuddyMan::createInstance();
        }
        if (BuddyMan_isLoggedIn_8988(BuddyMan_mBuddyMan) == 0) {
            BuddyMan_mBuddyMan->reconnect();
        }
        if (BuddyMan_mBuddyMan == 0) {
            LobbyMan_mLobbyMan->disconnect();
        }
        BuddyMan* buddyMan = BuddyMan_mBuddyMan;
        if (buddyMan != 0) {
            buddyMan->setPresence(1, 9, LobbyMan_mLobbyMan->mOpponent.Str, 0, 0);
        }
        mRaceStartTime = SSXApp->TimerTick / SSXApp->TimerHz;
        mRaceInProgress = 1;
        mLinkTimeout = 0;
    }
}
#endif

//100%
INCLUDE_ASM("online/gamecomm", gameEnded__9cGameComm);
#ifdef SKIP_ASM
/**
 * Ends the online race: stops input sync, enters the game-over state and stamps both end times.
 *
 * Clears mRaceInProgress and mSyncInput, calls cGameComm::setState(kGameComm_GameOver) unless mState is already there,
 * and stamps this machine's (mLocalEndTime) and the peer's (mRemoteEndTime) end times with the current time (SSXApp
 * +0x18 / +0x10) if they are still 0. Called by cGameComm::gameExit and cEndRaceHandler::OnGainState (ai).
 *
 */
void cGameComm::gameEnded()
{
    mRaceInProgress = 0;
    mSyncInput = 0;
    if (mState < kGameComm_GameOver) {
        setState(kGameComm_GameOver);
    }
    if (mLocalEndTime == 0) {
        mLocalEndTime = (int) ((int) (SSXApp->TimerTick) / (int) (SSXApp->TimerHz));
    }
    if (mRemoteEndTime == 0) {
        mRemoteEndTime = (int) ((int) (SSXApp->TimerTick) / (int) (SSXApp->TimerHz));
    }
}
#endif

//100%
INCLUDE_ASM("online/gamecomm", gameExit__9cGameComm);
#ifdef SKIP_ASM
extern "C" int BuddyMan_isLoggedIn(BuddyMan*);
extern "C" void sendExitGame__9cGameComm(cGameComm*);
/**
 * Leaves the online game: resets the buddy presence, tells the peer and ends the game locally.
 *
 * Makes sure BuddyMan exists and is connected, as gameStartRace does, and sets presence LOCID 0. Sends the
 * exit-game command (cGameComm::sendExitGame) and runs gameEnded (cGameComm::gameEnded). On the client it then copies profile
 * 1 into profile 0 and reloads the Stat interface (BE interface 3, virtual discard).
 */
void cGameComm::gameExit()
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
    BuddyMan* buddyMan = BuddyMan_mBuddyMan;
    if (buddyMan != 0) {
        buddyMan->setPresence(1, 0, 0, 0, 0);
    }
    sendExitGame();
    gameEnded();
    cBENetworkInterface* i = (cBENetworkInterface*)SSXApp->BE->getInterface(7);
    if (cBENetworkInterface_networkOpt.bIsHost == 0) {
        i->copyProfile(1, 0);
        cBEInterface *beStat = (cBEInterface*)cBE::getBE()->getInterface(3);
        beStat->discard();
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("online/gamecomm", sendExitGame__9cGameComm);
#ifdef SKIP_ASM
/**
 * Tells the peer that this player has left the game: unless there is an error, sends command 5 (a 12-byte packet of
 * type 3, cGameComm::writePacket).
 *
 * cGameComm::gameExit calls it.
 *
 */
void cGameComm::sendExitGame()
{
    if (mError == 0) {
        char buf[12];
        buf[0] = 5;
        writePacket(3, buf, 0xC);
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("online/gamecomm", sendUnplugCmd__9cGameComm);
#ifdef SKIP_ASM
/**
 * Sends command 2 to the peer and counts it locally (+0x54).
 *
 * Only without an error and while connected. The peer counts these in +0x58 (cGameComm::updateCmdQueue); cGameComm::checkErrors treats 3 or
 * more on either side as cheating (mCheating 3). cOVStateManager_triggerPauseMenu calls it.
 *
 */
void cGameComm::sendUnplugCmd()
{
    if (mError == 0 && mConnected != 0) {
        char buf[12];
        buf[0] = 2;
        mLocalUnplugCount = mLocalUnplugCount + 1;
        writePacket(3, buf, 0xC);
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("online/gamecomm", sendChat__9cGameCommPCc);
#ifdef SKIP_ASM
/**
 * Sends a text message to the peer (a packet of type 1 with the terminating zero), when there is no error and the link
 * is connected.
 *
 * The trophy screen's chat sends with it; cGameComm_getQueuedChat reads these.
 *
 * @param message  the text
 */
void cGameComm::sendChat(const char* message)
{
    if ((mError == 0) && (mConnected != 0)) {
        writePacket(1, message, strlen(message) + 1);
    }
}
#endif

//100%
INCLUDE_ASM("online/gamecomm", updateMessageDisplay__9cGameComm);
#ifdef SKIP_ASM
extern "C" cUIState* findState__13cUIStateStackUi(void* mgr, int hash);
extern "C" void strcpy1(char* dst, const unsigned short* src);

// Whether no NIS cut-scene list is playing: mPlayingNISList is 2 when none is (the engine's constructor sets 2,
// and IsNISActive tests != 2). An earlier reading of this field as "online: connected" was wrong.
static inline int gcNoNISPlaying_8CB0()
{
    return ScriptEngine->mPlayingNISList == 2;
}

// The localised string for `name` (FELocale's getStringByHash, slot 4).
static inline unsigned short* gcString_8CB0(char* name)
{
    cFELocale* tbl = SSXApp->FELocale;
    return tbl->getStringByHash(GetHashValue32(name));
}

/**
 * Opens, retitles or closes the HUD's connection popup as the peer pauses or goes quiet.
 *
 * Sends the "hud" UI state message 0xE (open, with "kT_POPUPCMNOtherPauseMenu" if the peer paused, else
 * "kT_OVRCMNWaitPlayer") or 0xF (close), tracking it in mMessageDisplay (0 closed, 1 peer paused, 2 waiting).
 * The peer-paused popup opens only in AI state 4 or 5 or during an NIS; any popup closes when this machine
 * pauses. While mWaitingMessage is set, unk_060 is cleared on every call.
 */
// Drives the connection-status popup: picks its text, then opens (0xE) or closes (0xF) it as the
// link state changes (self+0x98: 0 closed, 1 shown while connected, 2 shown while waiting).
void cGameComm::updateMessageDisplay()
{
    char buf[0x100];
    if (mWaitingMessage != 0) {
        mWaitingTimer = 0;
    }
    char* ui = (char*)SSXApp->Game->UI;
    if (ui == 0) {
        return;
    }
    cUIState* item = findState__13cUIStateStackUi(ui + 0x18, GetHashValue32("hud"));
    if (item == 0) {
        return;
    }
    if (mPauseMenu[1] != 0) {
        strcpy1(buf, gcString_8CB0("kT_POPUPCMNOtherPauseMenu"));
    } else {
        strcpy1(buf, gcString_8CB0("kT_OVRCMNWaitPlayer"));
    }
    switch (mMessageDisplay) {
    case 0:
        if (mPauseMenu[0] == 0) {
            if (mPauseMenu[1] != 0) {
                int kind = SSXApp->Game->AI->CurrentAIState;
                if (kind == AIS_Countdown || kind == AIS_Race || !gcNoNISPlaying_8CB0()) {
                    item->handleEvent(0xE, buf);
                    mMessageDisplay = 1;
                }
            } else if (mWaitingMessage != 0) {
                item->handleEvent(0xE, buf);
                mMessageDisplay = 2;
            }
        }
        break;
    case 2:
        if (mPauseMenu[0] != 0) {
            item->handleEvent(0xF, 0);
            mMessageDisplay = 0;
        } else if (mPauseMenu[1] != 0) {
            item->handleEvent(0xE, buf);
            mMessageDisplay = 1;
        } else if (mWaitingMessage == 0) {
            item->handleEvent(0xF, 0);
            mMessageDisplay = 0;
        } else if (mUnPauseTimer > 0) {
            item->handleEvent(0xF, 0);
            mMessageDisplay = 0;
        }
        break;
    case 1:
        if (SSXApp->Game->mCurrentStateID == 2 && gcNoNISPlaying_8CB0()) {
            item->handleEvent(0xF, 0);
            mMessageDisplay = 0;
        } else if (mPauseMenu[1] == 0 || mPauseMenu[0] != 0) {
            item->handleEvent(0xF, 0);
            mMessageDisplay = 0;
        }
        break;
    default:
        item->handleEvent(0xF, 0);
        mMessageDisplay = 0;
        break;
    }
}
#endif

//100%
INCLUDE_ASM("online/gamecomm", updateSyncPacket__9cGameCommiUi);
#ifdef SKIP_ASM
static inline int& RingAt_8F20(cGameComm* r, int frame)
{
    return ((int*)&r->mConnected)[(frame / 60) % 60];
}

/**
 * Exchanges the race's sync checksum with the peer and flags a desync.
 *
 * Only in game state 5 (or 3 when +0x214 is 3), with input sync on, no error, connected and not yet desynced: stores
 * @p value in the local ring (+0x410, 60 slots, one per 60 frames) and @p frame as the local tick. Unless one is in
 * flight it sends the checksum as command 4 (cGameComm::writePacket); an answered one is cleared. Once both ticks are known it
 * compares the local and peer rings (+0x500) at the lower tick and sets mDesync when they differ.
 *
 * @param frame  the AI tick
 * @param value  the checksum
 */
void cGameComm::updateSyncPacket(int frame, unsigned int value)
{
    cGame* gs = SSXApp->Game;
    int st = gs->AI->CurrentAIState;
    if (st != AIS_Race) {
        if (st != AIS_PreRace) return;
        if (gs->mCurrentStateID != st) return;
    }
    if (mSyncInput == 0) return;
    if (mError != 0) return;
    if (mConnected == 0) return;
    if (mDesync != 0) return;
    RingAt_8F20((cGameComm*)(&mCheckSumBuffer[0]), frame) = value;
    mAITick[0] = frame;
    if (mCheckSumSent != 0) {
        if (mCheckSumReceived != 0) {
            mCheckSumReceived = 0;
            mCheckSumSent = 0;
        }
    } else {
        tGameCmdPacket msg;
        msg.AITick = frame;
        msg.CheckSum = value;
        msg.Cmd = 4;
        writePacket(3, &msg, 12);
        mCheckSumSent = 1;
    }
    {
        int localTick = mAITick[0];
        if (localTick < 0) return;
        int peerTick = mAITick[1];
        if (peerTick < 0) return;
        int minTick = peerTick < localTick ? peerTick : localTick;
        if (RingAt_8F20((cGameComm*)(&mCheckSumBuffer[0]), minTick) != RingAt_8F20((cGameComm*)(&mCheckSumBuffer[1]),
                minTick)) mDesync = 1;
    }
}
#endif
