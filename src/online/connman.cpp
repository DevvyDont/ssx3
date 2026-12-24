#include "common.h"
#include "be/beinterface.h"
#include "online/privatemessage.h"
#include "util/bxps2memcard.h"
#include "be/beintoption.h"
#include "online/commchannel.h"
#include "online/onlineevent.h"
#include "online/voipman.h"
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
#include "fe/debugfe.h"
#include "fe/fereal.h"
#include "fe/ovstate.h"
#include "libc.h"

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

extern "C" void cGameConnMan_shutdown(cGameConnMan* p, int arg);
extern "C" int BuddyMan_isLoggedIn(void* p);
#endif

//100%
INCLUDE_ASM("online/connman", cConnMan_cConnMan__FPv);
#ifdef SKIP_ASM
/**
 * Constructs the front end's connection manager: clears its state word (idle).
 *
 * cRealFE's constructor (cRealFE_cRealFE) builds it at +0xB5AB0; cConnMan_connect() starts a connection and
 * cConnMan_update() updates it.
 */
cConnMan::cConnMan()
{
    mState = 0;
}
#endif

//100%
INCLUDE_ASM("online/connman", _$_8cConnMan);
#ifdef SKIP_ASM
/**
 * Destroys the connection manager: nothing of its own to release.
 *
 * cRealFE's destructor destroys its member at +0xB5AB0 (in-charge flags 2: not freed).
 */
cConnMan::~cConnMan()
{
}
#endif

//100%
INCLUDE_ASM("online/connman", cConnMan_connect);
#ifdef SKIP_ASM
/**
 * Starts connecting to the network: calls cCommSystem_netConnConnect (cCommSystem's netConnConnect) and arms a timeout.
 *
 * The connection manager is cRealFE + 0xB5AB0 (lobbyman_getConnMan returns it). Sets the timeout at +0x4 to 60.0
 * seconds on broadband (mBroadBand set) or 180.0 otherwise, and the state at +0x0 to 1; cConnMan_update() then watches
 * mNetConnState.
 *
 * @param configIndex  the network configuration (cFEStateNetConfig_connectWithSelectedConfig's choice)
 */
void cConnMan::connect(int configIndex)
{
    cCommSystem_mCommSystem->netConnConnect(configIndex);
    float timeout;
    if (cCommSystem_mCommSystem->mBroadBand != 0) {
        timeout = cConnMan::broadbandConnectTimeout;
    } else {
        timeout = cConnMan::dialupConnectTimeout;
    }
    mTimeout = timeout;
    mState = 1;
}
#endif

//100%
INCLUDE_ASM("online/connman", cConnMan_disconnect);
#ifdef SKIP_ASM
static inline bool isState_36F0(int st)
{
    return cCommSystem_mCommSystem->mNetConnState == st;
}

/**
 * Logs out of the online services and drops the network connection, optionally reporting an error.
 *
 * Makes sure BuddyMan_mBuddyMan exists and is connected (BuddyMan_createInstance / BuddyMan_reconnect, LobbyMan_disconnect if it still does
 * not exist), then disconnects it (BuddyMan_disconnect()) and the lobby (LobbyMan_disconnect). Unless mNetConnState is 1 (idle) it
 * also calls cCommSystem_netConnDisconnect (netConnDisconnect), posts an online::Event of type 278 (tag
 * "NetErrorEvent", vtable online_NetErrorEvent_vtbl, @p val at +0x8) to LobbyMan's mEventList when @p val is non-zero,
 * and sets the connection manager's state (mState) to 0. Quirk: it may create and reconnect BuddyMan only to
 * disconnect it. The connection manager is cRealFE + 0xB5AB0 (lobbyman_getConnMan returns it).
 *
 * @param errorCode  error code for the event (mNetConnError, or 0x2D3F3F3F '-???' on a timeout), or 0 for none
 */
void cConnMan::disconnect(int errorCode)
{
    if (BuddyMan_mBuddyMan == 0)
        BuddyMan::createInstance();
    if (BuddyMan_isLoggedIn(BuddyMan_mBuddyMan) == 0)
        BuddyMan_mBuddyMan->reconnect();
    if (BuddyMan_mBuddyMan == 0)
        LobbyMan_mLobbyMan->disconnect();
    BuddyMan_mBuddyMan->disconnect();
    LobbyMan_mLobbyMan->disconnect();
    if (!isState_36F0(1)) {
        cCommSystem_mCommSystem->netConnDisconnect();
        if (errorCode != 0) {
            LobbyMan* lobbyMan = LobbyMan_mLobbyMan;
            online_NetErrorEvent* errorEvent = new ("NetErrorEvent", 0x20000000, 0) online_NetErrorEvent(errorCode);
            online_Event* mp = errorEvent;
            EventList_insert(((tEventListNode*)lobbyMan->mEventList.mpHead), mp);
        }
        mState = 0;
    }
}
#endif

//100%
INCLUDE_ASM("online/connman", cConnMan_update);
#ifdef SKIP_ASM
// PORT: cMemMan_alloc called as the game's operator new(size, tag, flags, align): gcc then treats the
// result as malloc-like (no aliasing), as the target shows. On PC use a real operator new.
void* operator new(unsigned int size, const char* tag, unsigned int flags, int d) __asm__("cMemMan_alloc");

static inline bool isState_3828(int st)
{
    return cCommSystem_mCommSystem->mNetConnState == st;
}

static inline void post_3828(LobbyMan* self, online_Event* msg)
{
    online_Event* mp = msg;
    EventList_insert(self->mEventList.mpHead, mp);
}


/**
 * Updates the connection manager started by cConnMan_connect(), once per front-end frame (cRealFE_update).
 *
 * State 1 (connecting): when mNetConnState reaches 5 it moves to state 2 and posts an online::Event of type 261 to
 * LobbyMan's mEventList; at 6 (failed) it calls cConnMan_disconnect() with mNetConnError; otherwise it counts the timeout at
 * +0x4 down by the frame time (SSXApp + 0x14) and calls cConnMan_disconnect() with 0x2D3F3F3F once it is negative. State 2
 * (connected): a later mNetConnState of 6 calls cConnMan_disconnect() with mNetConnError. State 0 does nothing.
 */
void cConnMan::update()
{
    switch (mState)
    {
    case 0:
        break;
    case 1:
        if (isState_3828(5)) {
            mState = 2;
            LobbyMan* lobbyMan = LobbyMan_mLobbyMan;
            online_Event* netEvent = new ("NetEvent", 0x20000000, 0) online_Event(261);
            post_3828(lobbyMan, netEvent);
        } else if (isState_3828(6)) {
            disconnect(cCommSystem_mCommSystem->mNetConnError);
        } else {
            int expired = mTimeout < 0.0f;
            if (expired)
                disconnect(0x2D3F3F3F);
            else
                mTimeout -= SSXApp->TimerPeriod;
        }
        break;
    case 2:
        if (isState_3828(6))
            disconnect(cCommSystem_mCommSystem->mNetConnError);
        break;
    }
}
#endif

//100%
INCLUDE_ASM("online/connman", cGameConnMan_cGameConnMan__FPv);
#ifdef SKIP_ASM
/**
 * Constructs the front end's game-connection manager: clears its state word (idle).
 *
 * cRealFE's constructor (cRealFE_cRealFE) builds it at +0xB5ABC; cGameConnMan_connect() starts it,
 * cGameConnMan_update() updates it and cGameConnMan_shutdown() shuts it down.
 */
cGameConnMan::cGameConnMan()
{
    mState = 0;
}
#endif

//100%
INCLUDE_ASM("online/connman", _$_12cGameConnMan);
#ifdef SKIP_ASM
/**
 * Destroys the game-connection manager: nothing of its own to release.
 *
 * cRealFE's destructor destroys its member at +0xB5ABC (in-charge flags 2: not freed).
 */
cGameConnMan::~cGameConnMan()
{
}
#endif

//100%
INCLUDE_ASM("online/connman", cGameConnMan_connect);
#ifdef SKIP_ASM
extern "C" int cCommSystem_openDSockChannel(void* comm, const char* addr, unsigned short port, int a3);
extern "C" void cVoipMan_connect(cVoipMan* self, unsigned int ip);
extern "C" void cVoipMan_turnVoiceOn(cVoipMan* self);
extern int cBEOptionInterface_mOption[];

/**
 * Sets up a two-player online race and opens the peer-to-peer channel to the opponent.
 *
 * Sets the new-race interface to 2 humans, player 0's controller to @p ctrlId and player 1's to 0 (each interface's
 * slot-1 virtual applies it), and writes the network options: bIsNetworkGame 1, fLatency 1/60, iPort 3658, bIsHost @p
 * isHost (the network interface's slot-1 virtual runs twice). Formats @p ip as dotted decimal and opens a DirtySock
 * channel to it with cCommSystem_openDSockChannel(), keeping the channel at +0x4. When bit 18 of
 * cBEOptionInterface_mOption is set it also passes @p ip to the voice manager VoipMan (tag "cVoipMan"): cVoipMan_connect,
 * then cVoipMan_turnVoiceOn. Finally sets the timeout at +0x10 to 60.0 and the state at +0x0 to 1 for cGameConnMan_update().
 * lobbyman_startRaceConnection calls it with the opponent's lobby address once LobbyMan has a game.
 *
 * @param ip      the opponent's IPv4 address, most significant byte first
 * @param isHost  non-zero when this console hosts the race; stored at +0x8
 * @param ctrlId      controller id for player 0
 * @param cancel      stored at +0xC; when non-zero cGameConnMan_update() shuts the connection down (event 268) as soon as it
 *                connects
 */
void cGameConnMan::connect(unsigned int ip, int isHost, int ctrlId, int cancel)
{
    char buf[256];
    int one = 1;
    mCancel = cancel;
    cBENewPlayerInterface* playerInterface = (cBENewPlayerInterface*)cBE::getBE()->getInterface(1);
    cBENewRaceInterface* raceInterface = (cBENewRaceInterface*)cBE::getBE()->getInterface(0);
    raceInterface->setNumberHumans(2);
    raceInterface->submit();
    playerInterface->setPlayerCtrlID(0, ctrlId);
    playerInterface->setPlayerCtrlID(1, 0);
    playerInterface->submit();
    cBEInterface* networkInterface = SSXApp->BE->getInterface(7);
    cBENetworkInterface_networkOpt.bIsNetworkGame = one;
    cBENetworkInterface_networkOpt.fLatency = 1.0f / 60.0f;
    cBENetworkInterface_networkOpt.iPort = 3658;
    cBENetworkInterface_networkOpt.bIsHost = isHost;
    networkInterface->submit();
    networkInterface->submit();
    mIsHost = isHost;
    sprintf(buf, "%d.%d.%d.%d", ip >> 24, (ip >> 16) & 0xFF, (ip >> 8) & 0xFF, ip & 0xFF);
    mChannel = cCommSystem_openDSockChannel(cCommSystem_mCommSystem, buf, cBENetworkInterface_networkOpt.iPort, isHost);
    cBE::getBE()->getInterface(4);
    if ((cBEOptionInterface_mOption[0] >> 18) & 1) {
        ((cVoipMan*)VoipMan)->connect(ip);
        ((cVoipMan*)VoipMan)->turnVoiceOn();
    }
    mTimeout = cGameConnMan::connectTimeout;
    mState = one;
}
#endif

//100%
INCLUDE_ASM("online/connman", cGameConnMan_shutdown);
#ifdef SKIP_ASM
// PORT: cMemMan_alloc called as the game's operator new(size, tag, flags, align): gcc then treats the
// result as malloc-like (no aliasing), as the target shows. On PC use a real operator new.
void* operator new(unsigned int size, const char* tag, unsigned int flags, int d) __asm__("cMemMan_alloc");
extern "C" void cSetupMan_destroyInstance(void);
extern "C" void cVoipMan_disconnect(cVoipMan* self);
extern "C" void cVoipMan_turnVoiceOff(cVoipMan* self);

static inline void post_3BA8(LobbyMan* self, online_Event* msg)
{
    online_Event* mp = msg;
    EventList_insert(self->mEventList.mpHead, mp);
}

/**
 * Shuts the game-connection manager down and tells the front end why.
 *
 * When it is active and its channel is open (cCommSystem_isChannelOpen) it closes the channel
 * (cCommSystem_closeChannel) and calls cVoipMan_turnVoiceOff and cVoipMan_disconnect on the voice manager VoipMan. It destroys the
 * setup manager if there is one (cSetupMan_destroyInstance()), calls LobbyMan_leaveGame(LobbyMan, 0), clears the state and posts an
 * online::Event to LobbyMan's mEventList: type 268 for @p reason 1, type 274 for @p reason 0, none otherwise (callers
 * pass 2).
 *
 * @param reason  reason: 0 connect failure or timeout, 1 cancelled after connecting, other values post nothing
 */
void cGameConnMan::shutdown(int reason)
{
    if (mState != 0 && cCommSystem_mCommSystem->isChannelOpen(mChannel) != 0)
    {
        cCommSystem_mCommSystem->closeChannel(mChannel);
        ((cVoipMan*)VoipMan)->turnVoiceOff();
        ((cVoipMan*)VoipMan)->disconnect();
    }
    if (cSetupMan::mSetupMan != 0)
        cSetupMan::destroyInstance();
    LobbyMan_mLobbyMan->leaveGame(0);
    mState = 0;
    if (reason == 1) {
        LobbyMan* lobbyMan = LobbyMan_mLobbyMan;
        online_Event* netEvent = new ("NetEvent", 0x20000000, 0) online_Event(268);
        post_3BA8(lobbyMan, netEvent);
    } else if (reason == 0) {
        LobbyMan* lobbyMan = LobbyMan_mLobbyMan;
        online_Event* netEvent = new ("NetEvent", 0x20000000, 0) online_Event(274);
        post_3BA8(lobbyMan, netEvent);
    }
}
#endif

//100%
INCLUDE_ASM("online/connman", cGameConnMan_update);
#ifdef SKIP_ASM
extern "C" void cSetupMan_createInstance(int a1, int a2, int a3);
extern "C" void cSetupMan_update(cSetupMan* self);
// PORT: cSetupMan_sendRank is defined with one parameter; this caller passes a second in $a1.
extern "C" void cSetupMan_sendRank_2(void* self, const char* unused) __asm__("cSetupMan_sendRank");

static inline bool tsTimedOut_263CF0(cGameConnMan* conn)
{
    return conn->mTimeout < 0.0f;
}

static inline bool tsIsState_263CF0(int st)
{
    return *(int*)cSetupMan::mSetupMan == st;
}

static inline void* Mgr_263CF0()
{
    if (BuddyMan_mBuddyMan == 0)
        BuddyMan::createInstance();
    if (BuddyMan_isLoggedIn(BuddyMan_mBuddyMan) == 0)
        BuddyMan_mBuddyMan->reconnect();
    if (BuddyMan_mBuddyMan == 0)
        LobbyMan_mLobbyMan->disconnect();
    return BuddyMan_mBuddyMan;
}

/**
 * Updates the game-connection manager once per front-end frame (cRealFE_update) and starts the race when both sides are
 * set up.
 *
 * State 1 (connecting): once the channel is connected (cCommSystem_isChannelConnected) it either shuts down with reason
 * 1 (cancel flag +0xC set) or creates the setup manager (cSetupMan_createInstance() with the channel, host flag and
 * bIsRankedGame), sends our rank to the peer (cSetupMan_sendRank()) and moves to state 2; a channel error
 * (cCommSystem_getError) or an expired timeout (+0x10, counted down by the frame time) shuts down with reason 0. State
 * 2: a channel error posts event 275 (unless the setup manager is in state 11) and shuts down with reason 2; otherwise
 * it updates the setup manager (cSetupMan_update()). Setup state 11 shuts down with reason 2; state 13 starts the race:
 * destroys the setup manager, disconnects the lobby (LobbyMan_disconnect), sets cRealFE::mStartState to 52, publishes
 * buddy presence (state 1, location 9, the opponent's name), applies MyCharacterID to rider 0, backs up the character
 * profile, replaces any old cGameComm (cGameComm_destroy, cGameComm_construct with the channel and host flag), queues a
 * cPreGameLoadScreen as the next module and returns to state 0.
 */
void cGameConnMan::update()
{
    switch (mState)
    {
    case 0:
        break;
    case 1:
        if (cCommSystem_mCommSystem->isChannelConnected(mChannel))
        {
            if (mCancel != 0)
            {
                shutdown(1);
                return;
            }
            SSXApp->BE->getInterface(7);
            cSetupMan::createInstance(mChannel, mIsHost, cBENetworkInterface_networkOpt.bIsRankedGame);
            cSetupMan_sendRank_2(cSetupMan::mSetupMan, LobbyMan_mLobbyMan->mMatch.mChallengeMessage.Str);
            mState = 2;
            return;
        }
        if (cCommSystem_mCommSystem->getError(mChannel) || tsTimedOut_263CF0(this))
        {
            shutdown(0);
            return;
        }
        mTimeout = mTimeout - SSXApp->TimerPeriod;
        return;
    case 2:
        if (cCommSystem_mCommSystem->getError(mChannel))
        {
            if (!tsIsState_263CF0(11))
            {
                LobbyMan* lobbyMan = LobbyMan_mLobbyMan;
                online_Event* netEvent = new ("NetEvent", 0x20000000, 0) online_Event(275);
                post_3BA8(lobbyMan, netEvent);
            }
            shutdown(2);
            return;
        }
        {
            ((cSetupMan*)cSetupMan::mSetupMan)->update();
            int go = 0;
            int st = *(int*)cSetupMan::mSetupMan;
            if (st == 13)
                go = 1;
            else if (st == 11)
                shutdown(2);
            if (go == 0)
                return;
            cSetupMan::destroyInstance();
            LobbyMan_mLobbyMan->disconnect();
            cRealFE::mStartState = 52;
            ((BuddyMan*)Mgr_263CF0())->setPresence(1, 9, LobbyMan_mLobbyMan->mOpponent.Str, 0, 0);
            cBENetworkInterface* bi7 = (cBENetworkInterface*)SSXApp->BE->getInterface(7);
            cBENewPlayerInterface* bi1 = (cBENewPlayerInterface*)SSXApp->BE->getInterface(1);
            bi1->setRiderCharID(0, cBENetworkInterface_networkOpt.MyCharacterID);
            bi1->submit();
            bi7->backupCharProfile(0);
            if (cGameComm_mGameComm != 0)
                cGameComm::destroy();
            cGameComm_construct(mChannel, mIsHost);
            SSXApp->setNextModule(new ("cPreGameLoadScreen", 0x100, 0) cPreGameLoadScreen);
            mState = 0;
        }
        return;
    }
}
#endif
