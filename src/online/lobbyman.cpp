#include "common.h"
#include "ui/uistate.h"
#include "online/commchannel.h"
#include "vtable.h"
#include "online/buddyman.h"
#include "online/lobbyman.h"
#include "online/event.h"
#include "be/beintnetwork.h"
#include "online/commsystem.h"
#include "online/gamecomm.h"
#include "ealib/netgamelink.h"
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
#include "bx/memnew.h"
#include "bx/memory.h"
#include "fe/ovstate.h"
#include "libc.h"
#include "seg/dirtynet.h"
#include "online/privatemessage.h"
#include "util/bxps2memcard.h"
#include "seg/buddyapi.h"
#include "ealib/lobbyapi.h"
#include "bx/bxstring.h"
#include "be/beintoption.h"
#include "online/onlineevent.h"
#include "online/voipman.h"
#include "online/usbkeyboard.h"
#include "online/connman.h"
#include "ai/ridermetrix.h"
#include "be/beintnewrace.h"
#include "main/loadscreens.h"
#include "main/gamemode.h"
#include "be/beintstat.h"
#include "bx/bxstringctor.h"
#include "dirtysock/sortlist.h"
#include "dirtysock/tags.h"
#include "dirtysock/tagsunk.h"
#include "fe/debugfe.h"
#include "seg/libgcc.h"

#ifdef SKIP_ASM
#include "online/eventlist.inl"
#include "fakematch.h"

// The library's functions whose headers don't declare them for C++.
extern "C" char* cDirtysock_tag_TagFieldFind(const char* record, const char* name);
extern "C" int cDirtysock_tag_TagFieldSetString(char* record, int size, const char* name, const char* value);
extern "C" void cDirtysock_tag_TagFieldGetUnk(const char* tag, char* dst, int size, const char* defval);
extern "C" void* SortList_getAt(SortListT* list, int i);
extern "C" void SortList_setSort(SortListT* list, int param, int flags, void* compare);
extern "C" void LobbyUtil_hashMemoryRanges(const char* text, int len, void* out, int size);

extern "C" LobbyApiRefT* LobbyApi_create(const char* tags, void* debugData, void* debugProc);
extern "C" void LobbyApi_destroy(LobbyApiRefT* lobby);
extern "C" void LobbyApi_connect(LobbyApiRefT* lobby, int addr, int port, LobbyApiProcT proc, void* context);
extern "C" void LobbyApi_disconnect(LobbyApiRefT* lobby);
extern "C" void LobbyApi_update(LobbyApiRefT* lobby);
extern "C" void LobbyApi_setEventRoutine(LobbyApiRefT* lobby, int kind, LobbyApiProcT proc, void* context);
extern "C" SortListT* LobbyApi_openList(LobbyApiRefT* lobby, int list, LobbyApiProcT proc, void* context);
extern "C" void LobbyApi_closeList(LobbyApiRefT* lobby, int list, SortListT* items);
extern "C" int LobbyApi_sendCommand(LobbyApiRefT* lobby, int tag, const char* record, LobbyApiProcT proc,
                                    void* context);
extern "C" int LobbyApi_ping(LobbyApiRefT* lobby, const char* name, int addr, int timeout, LobbyApiProcT proc,
                             void* context);
extern "C" char* LobbyApi_getText(LobbyApiRefT* lobby, int what);
extern "C" void* LobbyApi_getStatus(LobbyApiRefT* lobby, int what);

typedef void BuddyApiProcT(BuddyApiRefT* buddy, BuddyApiMsgT* msg, void* data);
extern "C" void BuddyApi_configure(BuddyApiRefT* buddy, const char* product, int productKey, const char* languages,
                                   int allowDottedNames);
extern "C" void BuddyApi_connect(BuddyApiRefT* buddy, const char* server, int port, int timeout, const char* login,
                                 const char* path, BuddyApiProcT* proc, void* data);
extern "C" void BuddyApi_setReceiveCallback(BuddyApiRefT* buddy, BuddyApiProcT* proc, void* data);
extern "C" SortListT* BuddyApi_requestRoster(BuddyApiRefT* buddy, BuddyApiProcT* proc, void* data);
extern "C" void BuddyApi_update(BuddyApiRefT* buddy);
extern "C" int BuddyApi_addUser(BuddyApiRefT* buddy, tBuddyRosterEntry* user, BuddyApiProcT* proc, void* data,
                                int timeout);
extern "C" void BuddyApi_removeUser(BuddyApiRefT* buddy, tBuddyRosterEntry* user, BuddyApiProcT* proc, void* data,
                                    int timeout);
extern "C" void BuddyApi_sendMessage(BuddyApiRefT* buddy, const char* tags, BuddyApiProcT* proc, void* data,
                                     int timeout);
extern "C" void BuddyApi_setPresence(BuddyApiRefT* buddy, const char* resource, int show, int delay);

// Two calls leave an argument in the register it came in; naming it changes the PS2 code. The host passes it.
#ifdef HOST
extern "C" tBuddyRosterEntry* BuddyApi_findRosterEntry(BuddyApiRefT* buddy, const char* name);
#else
extern "C" tBuddyRosterEntry* BuddyApi_findRosterEntry(BuddyApiRefT* buddy);
extern "C" int BuddyMan_getNumRosterEntries_noarg() __asm__("getNumRosterEntries__8BuddyMan");
#endif /* HOST */

// A tag of a LobbyApi message.
static inline void getTagText(LobbyApiMsgT* msg, const char* tag, char* out, int size)
{
    cDirtysock_tag_TagFieldGetString(cDirtysock_tag_TagFieldFind(msg->mpTagText, tag), out, size, "");
}

static inline int getTagNumber(LobbyApiMsgT* msg, const char* tag, int def)
{
    return cDirtysock_tag_TagFieldGetNumber(cDirtysock_tag_TagFieldFind(msg->mpTagText, tag), def);
}
#endif

//100%
INCLUDE_ASM("online/lobbyman", lobbyman_startRaceConnection);
#ifdef SKIP_ASM
extern "C" void lobbyman_startRaceConnection(cGameConnMan* conn, int ctrlId, int cancelFlag)
{
    LobbyMan* lobbyMan = LobbyMan_mLobbyMan;
    int peerAddr;
    if (lobbyMan->mIsHost) {
        peerAddr = lobbyMan->mOppoAddr;
    } else {
        peerAddr = lobbyMan->mHostAddr;
    }
    cBENewPlayerInterface* playerInterface = (cBENewPlayerInterface*)cBE::getBE()->getInterface(1);
    cBENetworkInterface* networkInterface = (cBENetworkInterface*)SSXApp->BE->getInterface(7);
    cBENetworkInterface_networkOpt.MyCharacterID = playerInterface->getPlayerCharID(0);
    networkInterface->setOpponentName(LobbyMan_mLobbyMan->mOpponent.Str);
    networkInterface->setMyName(LobbyMan_mLobbyMan->mPersona.Str);
    networkInterface->submit();
    conn->connect(peerAddr, lobbyMan->mIsHost, ctrlId, cancelFlag);
}
#endif

//100%
INCLUDE_ASM("online/lobbyman", lobbyman_getLanguageCode);
#ifdef SKIP_ASM
extern "C" char* lobbyman_getLanguageCode()
{
    return "en";
}
#endif

//100%
INCLUDE_ASM("online/lobbyman", lobbyman_getCountryCode);
#ifdef SKIP_ASM
extern "C" char* lobbyman_getCountryCode()
{
    return "US";
}
#endif

//100%
INCLUDE_ASM("online/lobbyman", lobbyman_getConnMan);
#ifdef SKIP_ASM
extern "C" cConnMan* lobbyman_getConnMan()
{
    return &((cRealFE*)SSXApp->RealFE)->mConnMan;
}
#endif

//100%
INCLUDE_ASM("online/lobbyman", lobbyman_getGameConnMan);
#ifdef SKIP_ASM
extern "C" cGameConnMan* lobbyman_getGameConnMan()
{
    return &((cRealFE*)SSXApp->RealFE)->mGameConnMan;
}
#endif

//100%
INCLUDE_ASM("online/lobbyman", lobbyman_alloc);
#ifdef SKIP_ASM
// What the game gives DirtySock for its memory.
extern "C" void* lobbyman_alloc(unsigned int size)
{
    return operator_new(size, "Lobby", 0x20000000, 0);
}
#endif

//100%
INCLUDE_ASM("online/lobbyman", lobbyman_free);
#ifdef SKIP_ASM
extern "C" void lobbyman_free(void* block)
{
    if (block != 0) {
        cMemMan_free(block);
    }
}
#endif

//100%
INCLUDE_ASM("online/lobbyman", lobbyman_postEventToTopScreen);
#ifdef SKIP_ASM
extern "C" void lobbyman_postEventToTopScreen(online::Event* event)
{
    cFE* fe = SSXApp->RealFE;
    if (fe != 0) {
        cUIState* topState = (cUIState*)fe->mpUI->mStateStack.getTopState();
        topState->handleEvent(event->mType, event);
    }
}
#endif

//100%
INCLUDE_ASM("online/lobbyman", cDirtysock_tag_TagFieldSetUnk);
#ifdef SKIP_ASM
// A tag whose text starts with ' would be read as something else, so such text goes with a `.
extern "C" int cDirtysock_tag_TagFieldSetUnk(char* buf, int size, const char* key, const char* value)
{
    char escaped[256];
    int result;
    if (*value == '\'') {
        escaped[0] = '`';
        strcpy(escaped + 1, value);
        result = cDirtysock_tag_TagFieldSetString(buf, size, key, escaped);
    } else {
        result = cDirtysock_tag_TagFieldSetString(buf, size, key, value);
    }
    return result;
}
#endif

//100%
INCLUDE_ASM("online/lobbyman", cDirtysock_tag_TagFieldGetUnk);
#ifdef SKIP_ASM
// SetUnk's other end. A text that really starts with ` loses it.
extern "C" void cDirtysock_tag_TagFieldGetUnk(const char* tag, char* dst, int size, const char* defval)
{
    char text[size + 1];
    cDirtysock_tag_TagFieldGetString(tag, text, size + 1, defval);
    if (text[0] == '`') {
        strcpy(dst, text + 1);
    } else {
        strcpy(dst, text);
    }
}
#endif

//100%
INCLUDE_ASM("online/lobbyman", func_00259390__FPv);
#ifdef SKIP_ASM
// Where LobbyApi's debug text goes: nowhere.
void func_00259390(void* data)
{
}
#endif


//100%
INCLUDE_ASM("online/lobbyman", lobbyman_compareRoomNames__FPviT0T0);
#ifdef SKIP_ASM
// The orders of the lists (SortList_setSort's functions).
int lobbyman_compareRoomNames(void* list, int sortParam, void* lhs, void* rhs)
{
    return strcasecmp(((LobbyApiRoomT*)lhs)->strName, ((LobbyApiRoomT*)rhs)->strName);
}
#endif

//100%
INCLUDE_ASM("online/lobbyman", lobbyman_compareUserNames__FPviT0T0);
#ifdef SKIP_ASM
int lobbyman_compareUserNames(void* list, int sortParam, void* lhs, void* rhs)
{
    return strcasecmp(((LobbyApiUserT*)lhs)->strName, ((LobbyApiUserT*)rhs)->strName);
}
#endif

//100%
INCLUDE_ASM("online/lobbyman", lobbyman_isEntryBit21Clear);
#ifdef SKIP_ASM
// Is it another player? Nothing found that calls it, nor the three below.
extern "C" int lobbyman_isEntryBit21Clear(void* list, void* filterParam, LobbyApiUserT* user)
{
    return (user->iFlags & kLOBBYUSER_SELF) == 0;
}
#endif
//100%
INCLUDE_ASM("online/lobbyman", lobbyman_compareFirstWordDescending);
#ifdef SKIP_ASM
extern "C" int lobbyman_compareFirstWordDescending(void* list, void* sortParam, LobbyApiRankT* lhs, LobbyApiRankT* rhs)
{
    return rhs->iPoints - lhs->iPoints;
}
#endif
//100%
INCLUDE_ASM("online/lobbyman", lobbyman_compareStatsDescending);
#ifdef SKIP_ASM
extern "C" int lobbyman_compareStatsDescending(void* list, int sortParam, LobbyApiRankT* lhs, LobbyApiRankT* rhs)
{
    int lhsStats[2];
    int rhsStats[2];
    cDirtysock_tag_TagFieldGetStructure(lhs->strStat, lhsStats, sizeof(lhsStats), "l*");
    cDirtysock_tag_TagFieldGetStructure(rhs->strStat, rhsStats, sizeof(rhsStats), "l*");
    return rhsStats[0] - lhsStats[0];
}
#endif
//100%
INCLUDE_ASM("online/lobbyman", lobbyman_compareStatsAscending);
#ifdef SKIP_ASM
extern "C" int lobbyman_compareStatsAscending(void* list, int sortParam, LobbyApiRankT* lhs, LobbyApiRankT* rhs)
{
    int lhsStats[2];
    int rhsStats[2];
    cDirtysock_tag_TagFieldGetStructure(lhs->strStat, lhsStats, sizeof(lhsStats), "l*");
    cDirtysock_tag_TagFieldGetStructure(rhs->strStat, rhsStats, sizeof(rhsStats), "l*");
    return lhsStats[0] - rhsStats[0];
}
#endif

//100%
INCLUDE_ASM("online/lobbyman", __8LobbyMan);
#ifdef SKIP_ASM
// The list's constructor: a ring of one node, its end.
inline tLobbyEventList::tLobbyEventList()
{
    tEventListNode*& end = mpHead;
    end = (tEventListNode*)cMemMan_alloc(sizeof(tEventListNode), "StlBlock", 0x20000000, 0);
    mpHead->_M_next = end;
    mpHead->_M_prev = end;
}

LobbyMan::LobbyMan()
    : mState(disconnected), mServerAddr(0), mAuthenticated(0), mLoggedIn(0), mDisconnected(0), mbUseCachedAddr(0),
      mHaveCPAT(0), mFindingPlayer(0), mpLobbyApi(0), mpHostLookup(0), mpRoomList(0), mpUserList(0), mpRankList(0),
      mNumPersonas(0), mServerName("ps2ssx04.ea.com"), mpConfig(0), mRankSlot(0), unk_0FC(0), mpSlotTag(0)
{
    int unused[4];                      // gives retail's stack frame
    for (int i = kRankSlot_Count - 1; i >= 0; i--) {
        mRankSnapshot[i] = 0;
    }
    resetNewAccount();
}
#endif

//100%
INCLUDE_ASM("online/lobbyman", _$_8LobbyMan);
#ifdef SKIP_ASM
inline tLobbyEventList::~tLobbyEventList()
{
    clear();
    operator_delete((int*)mpHead);
}

LobbyMan::~LobbyMan()
{
    disconnect();
}
#endif


//100%
INCLUDE_ASM("online/lobbyman", onincomingmsg__8LobbyManP12LobbyApiMsgT);
#ifdef SKIP_ASM
void LobbyMan::onincomingmsg(LobbyApiMsgT* msg)
{
    LobbyApi_printMessage(mpLobbyApi, msg);
}
#endif

//100%
INCLUDE_ASM("online/lobbyman", onconnectionmsg__8LobbyManP12LobbyApiMsgT);
#ifdef SKIP_ASM
void LobbyMan::onconnectionmsg(LobbyApiMsgT* msg)
{
    if (msg->mKind == kLobbyMsg_disc) {
        mEventList.push_back(new ("NetEvent", 0x20000000, 0) online_Event(kNetEvent_ConnectionMsg));
        mDisconnected = 1;
        if (lobbyman_getGameConnMan()->mState != 0) {
            lobbyman_getGameConnMan()->shutdown(2);
        }
    }
}
#endif

//100%
INCLUDE_ASM("online/lobbyman", onuserlistupdate__8LobbyManP12LobbyApiMsgT);
#ifdef SKIP_ASM
void LobbyMan::onuserlistupdate(LobbyApiMsgT* msg)
{
    mEventList.push_back(new ("NetEvent", 0x20000000, 0) online_Event(kNetEvent_UserListUpdate));
}
#endif

//100%
INCLUDE_ASM("online/lobbyman", onranklistupdate__8LobbyManP12LobbyApiMsgT);
#ifdef SKIP_ASM
void LobbyMan::onranklistupdate(LobbyApiMsgT* msg)
{
    mEventList.push_back(new ("NetEvent", 0x20000000, 0) online_Event(kNetEvent_RankListUpdate));
}
#endif

//100%
INCLUDE_ASM("online/lobbyman", onchatmsg__8LobbyManP12LobbyApiMsgT);
#ifdef SKIP_ASM
// Retail holds these twice: once for the comparisons here, once for the messages sent.
extern char str_abortChal[];
extern char str_ignore[];
extern char str_badversion[];

// Two players' games agree on a match with private messages: "challenge" and its race, then "lockChal" from the one
// who accepts, or "decline", "abortChal", "ignore" (blocked) or "badversion" (another build). The signature in the
// challenge tells the builds apart.
void LobbyMan::onchatmsg(LobbyApiMsgT* msg)
{
    char name[0x100];
    char text[0x100];
    cDirtysock_tag_TagFieldGetString(cDirtysock_tag_TagFieldFind(msg->mpTagText, "N"), name, 0x100, "");
    cDirtysock_tag_TagFieldGetUnk(cDirtysock_tag_TagFieldFind(msg->mpTagText, "T"), text, 0x100, "");
    switch (msg->mKind) {
    case kLobbyMsg_priv: {
        int flags = msg->mStatus;
        if (flags & kLOBBYUSER_SELF) {
            break;
        }
        if (!(flags & 0x40000000)) {    // sendPrivateMessage's ATTR
            break;
        }
        char command[0x100];
        char signature[0x40];
        int locationId, gameMode, gameEvent, ranked, noMultipliers, noPowerUps, numberAI, noPointIcons;
        int wins, gamesPlayed, disconnects, rank;
        sscanf(text, "%s %d %d %d %d %d %d %d %d %s %d %d %d %d", command, &locationId, &gameMode, &gameEvent, &ranked,
               &noMultipliers, &noPowerUps, &numberAI, &noPointIcons, signature, &wins, &gamesPlayed,
               &disconnects, &rank);
        if (strcmp(command, "challenge") == 0) {
            if (strcmp(signature, cCommSystem_mCommSystem->getSignature()) != 0) {
                sendPrivateMessage(name, "badversion");
            } else if (BuddyMan::getBuddyMan()->isBlockedByName(name) != 0) {
                sendPrivateMessage(name, "ignore");
            } else if (mState == awaiting_game && strcmp(mOpponent.Str, name) == 0) {
                cancelChallenge(1, 1);
            } else {
                BuddyMan::getBuddyMan()->addChallenge(name, locationId, gameMode, gameEvent, ranked != 0,
                                                      noMultipliers != 0, noPowerUps != 0, numberAI, noPointIcons != 0,
                                                      text, wins, gamesPlayed, disconnects, rank);
            }
        } else if (strcmp(command, "lockChal") == 0) {
            if (mState == awaiting_game && strcmp(mOpponent.Str, name) == 0) {
                sendHostChallenge(name);
            } else if (mState == locking_challenge) {
                sendGuestChallenge(name);
            } else {
                sendPrivateMessage(name, "abortChal");
            }
        } else if (strcmp(command, "decline") == 0) {
            if (mState == awaiting_game) {
                mState = idle;
            }
            mEventList.push_back(new ("NetEvent", 0x20000000, 0) online_Event(kNetEvent_ChallengeDeclined));
        } else if (strcmp(command, str_abortChal) == 0) {
            if (BuddyMan::getBuddyMan()->hasChallengeFrom(name) != 0) {
                BuddyMan::getBuddyMan()->declineChallenge(name);
            }
            int isOpponent = strcasecmp(mOpponent.Str, name) == 0;
            int aborted = 0;
            if (mState == awaiting_play) {
                if (isOpponent) {
                    clearChallenge();
                    aborted = 1;
                }
            } else if (mState == awaiting_game || mState == locking_challenge) {
                if (isOpponent) {
                    mState = idle;
                    aborted = 1;
                }
            } else {
                aborted = 1;
            }
            if (aborted) {
                mEventList.push_back(new ("NetEvent", 0x20000000, 0) online_Event(kNetEvent_ChallengeAborted));
            }
        } else if (strcmp(command, str_ignore) == 0) {
            if (mState == awaiting_game) {
                mState = idle;
            }
            mEventList.push_back(new ("NetEvent", 0x20000000, 0) online_Event(kNetEvent_ChallengeIgnored));
        } else if (strcmp(command, str_badversion) == 0) {
            if (mState == awaiting_game) {
                mState = idle;
            }
            mEventList.push_back(new ("NetEvent", 0x20000000, 0) online_Event(kNetEvent_ChallengeBadVersion));
        }
        break;
    }
    case 'chat':
        if (BuddyMan::getBuddyMan()->isBlockedByName(name) == 0) {
            postChatEvent(name, text);
        }
        break;
    case 'cast': {
        cBXString line = cBXString("*broadcast* ") + text;
        postChatEvent(name, line.Str);
        break;
    }
    }
}
#endif

//100%
INCLUDE_ASM("online/lobbyman", onplaymsg__8LobbyManP12LobbyApiMsgT);
#ifdef SKIP_ASM
// The server has made the game: with P1 and P2, a quick match's track and event, set the race, then connect the
// players.
void LobbyMan::onplaymsg(LobbyApiMsgT* msg)
{
    char name[0x100];
    char selfName[0x100];
    char hostName[0x100];
    char oppoName[0x100];
    char auth[0x100];
    char quickMatch[0x100];
    cDirtysock_tag_TagFieldGetString(cDirtysock_tag_TagFieldFind(msg->mpTagText, "NAME"), name, 0x100, "");
    cDirtysock_tag_TagFieldGetString(cDirtysock_tag_TagFieldFind(msg->mpTagText, "SELF"), selfName, 0x100, "");
    cDirtysock_tag_TagFieldGetString(cDirtysock_tag_TagFieldFind(msg->mpTagText, "HOST"), hostName, 0x100, "");
    cDirtysock_tag_TagFieldGetString(cDirtysock_tag_TagFieldFind(msg->mpTagText, "OPPO"), oppoName, 0x100, "");
    cDirtysock_tag_TagFieldGetString(cDirtysock_tag_TagFieldFind(msg->mpTagText, "AUTH"), auth, 0x100, "");
    mWhen = cDirtysock_tag_TagFieldGetTime(cDirtysock_tag_TagFieldFind(msg->mpTagText, "WHEN"), 0);
    int location = cDirtysock_tag_TagFieldGetNumber(cDirtysock_tag_TagFieldFind(msg->mpTagText, "P1"), -1);
    int event = cDirtysock_tag_TagFieldGetNumber(cDirtysock_tag_TagFieldFind(msg->mpTagText, "P2"), -1);
    cDirtysock_tag_TagFieldGetString(cDirtysock_tag_TagFieldFind(msg->mpTagText, "P1"), quickMatch, 0x100, "");
    mHostAddr = getConfigValue(
            hostName, cDirtysock_tag_TagFieldGetAddr(cDirtysock_tag_TagFieldFind(msg->mpTagText, "FROM"), 0));
    mOppoAddr = getConfigValue(
            oppoName, cDirtysock_tag_TagFieldGetAddr(cDirtysock_tag_TagFieldFind(msg->mpTagText, "ADDR"), 0));
    mMatch.mGameName = name;
    mMatch.mHostName = hostName;
    mMatch.mOppoName = oppoName;
    mAuth = auth;
    int isHost = strcmp(selfName, hostName) == 0;
    mIsHost = isHost;
    mOpponent = isHost ? oppoName : hostName;
    mSeed = cDirtysock_tag_TagFieldGetNumber(cDirtysock_tag_TagFieldFind(msg->mpTagText, "SEED"), 0);
    if (mState != awaiting_play && mState != awaiting_quickmatch) {
        mState = in_game;
        lobbyman_getGameConnMan()->shutdown(0);
        return;
    }
    mState = in_game;
    if (strlen(quickMatch)) {
        cBENewRaceInterface* raceInterface = (cBENewRaceInterface*)cBE::getBE()->getInterface(0);
        int mode = kGAMEMODE_RACE;
        switch (event) {
        case kGAMEEVENT_RACE:
            if (location >= kLOCATION_ABC1 && location <= kLOCATION_EBC3) {
                mode = kGAMEMODE_TIMECHALLENGE;
                event = kGAMEEVENT_RIVALTIME;
            } else {
                mode = kGAMEMODE_RACE;
            }
            break;
        case kGAMEEVENT_SLOPESTYLE:
            if (location >= kLOCATION_ABC1 && location <= kLOCATION_EBC3) {
                mode = kGAMEMODE_PNTSCHALLENGE;
                event = kGAMEEVENT_RIVALPOINTS;
            } else {
                mode = kGAMEMODE_SLOPESTYLE;
            }
            break;
        case kGAMEEVENT_SUPERPIPE:
            mode = kGAMEMODE_HALFPIPE;
            break;
        case kGAMEEVENT_BIGAIR:
            mode = kGAMEMODE_BIGAIR;
            break;
        }
        raceInterface->setGameMode(mode);
        raceInterface->setGameEvent(event);
        cBENewRaceInterface_newRace.iLocationIdx = location;
        cBENewRaceInterface::bIsBamLocation = 1;
        SSXApp->BE->getInterface(7);
        if (cBENetworkInterface_networkOpt.bIsRankedGame != 0) {
            tBERuleOptionDB* rules = &cBERules_mRules;
            rules->MyRules.Flags |= 0x1C0;  // no multiplier, point or power-up icons
            raceInterface->setNumberAI(0);
            raceInterface->submit();
        }
    }
    lobbyman_startRaceConnection(lobbyman_getGameConnMan(), mCtrlId, 0);
    postEvent(kNetEvent_GameStarting);
}
#endif

//100%
INCLUDE_ASM("online/lobbyman", createConfig__8LobbyMan);
#ifdef SKIP_ASM
// Once signed in: tells the local network who plays here, so that two players in one house find each other directly.
void LobbyMan::createConfig()
{
    if (mLoggedIn == 0) {
        return;
    }
    if (mpConfig != 0) {
        return;
    }
    if (LobbyApi_getText(mpLobbyApi, 'pers') == 0) {
        return;
    }
    if (*LobbyApi_getText(mpLobbyApi, 'pers') == 0) {
        return;
    }
    mpConfig = NetGameUtilCreate();
    if (mpConfig == 0) {
        return;
    }
    NetGameUtil_advertise(mpConfig, "SSX-PS2-2004", LobbyApi_getText(mpLobbyApi, 'pers'));
}
#endif

//100%
INCLUDE_ASM("online/lobbyman", destroyConfig__8LobbyMan);
#ifdef SKIP_ASM
void LobbyMan::destroyConfig()
{
    NetGameUtilRefT* config = mpConfig;
    if (config != 0) {
        NetGameUtilDestroy(config);
        mpConfig = 0;
    }
}
#endif

//100%
INCLUDE_ASM("online/lobbyman", getConfigValue__8LobbyManPCci);
#ifdef SKIP_ASM
int LobbyMan::getConfigValue(const char* player, int def)
{
    NetGameUtilRefT* config = mpConfig;
    if (config != 0) {
        int addr = NetGameUtil_locate(config, "SSX-PS2-2004", player);
        if (addr != 0) {
            def = addr;
        }
    }
    return def;
}
#endif

//100%
INCLUDE_ASM("online/lobbyman", openLists__8LobbyMan);
#ifdef SKIP_ASM
void LobbyMan::openLists()
{
    int i;
    mpRoomList = LobbyApi_openList(mpLobbyApi, kLOBBYLIST_ROOMS, LobbyFunctor_onroomlistupdate_invoke, this);
    SortList_setSort(mpRoomList, 0, 0, (void*)lobbyman_compareRoomNames);
    mpUserList = LobbyApi_openList(mpLobbyApi, kLOBBYLIST_USERS, LobbyFunctor_onuserlistupdate_invoke, this);
    SortList_setSort(mpUserList, 0, 0, (void*)lobbyman_compareUserNames);
    mpRankList = LobbyApi_openList(mpLobbyApi, kLOBBYLIST_RANKS, LobbyFunctor_onranklistupdate_invoke, this);
    for (i = 0; i < kRankSlot_Count; i++) {
        mRankCount[i] = 0xFFFFFFFF;
        mRankRequest[i] = 0xFFFFFFFF;
    }
}
#endif

//100%
INCLUDE_ASM("online/lobbyman", releaseRankSnapshots__8LobbyMan);
#ifdef SKIP_ASM
void LobbyMan::releaseRankSnapshots()
{
    int i;
    SortListT** snapshots = mRankSnapshot;
    for (i = 0; i < kRankSlot_Count; i++) {
        if (snapshots[i] != 0) {
            LobbyApi_closeList(mpLobbyApi, kLOBBYLIST_SNAPSHOT0, snapshots[i]);
            snapshots[i] = 0;
        }
    }
}
#endif

//100%
INCLUDE_ASM("online/lobbyman", closeLists__8LobbyMan);
#ifdef SKIP_ASM
void LobbyMan::closeLists()
{
    if (mpRoomList != 0) {
        LobbyApi_closeList(mpLobbyApi, kLOBBYLIST_ROOMS, mpRoomList);
        mpRoomList = 0;
    }
    if (mpUserList != 0) {
        LobbyApi_closeList(mpLobbyApi, kLOBBYLIST_USERS, mpUserList);
        mpUserList = 0;
    }
    if (mpRankList != 0) {
        LobbyApi_closeList(mpLobbyApi, kLOBBYLIST_RANKS, mpRankList);
        mpRankList = 0;
    }
    releaseRankSnapshots();
    HostentT* lookup = mpHostLookup;
    if (lookup != 0) {
        lookup->Free(lookup);
        mpHostLookup = 0;
    }
}
#endif

//100%
INCLUDE_ASM("online/lobbyman", createLobbyApi__8LobbyMan);
#ifdef SKIP_ASM
void LobbyMan::createLobbyApi()
{
    char version[0x40];
    char tags[0x100];
    tags[0] = 0;
    cDirtysock_tag_TagFieldSetString(tags, 0x100, "PROD", "SSX-PS2-2004");
    sprintf(version, "%s/%s-%s", "PS2", "Beta 1.04", "Sep 17 2003");
    cDirtysock_tag_TagFieldSetString(tags, 0x100, "VERS", version);
    const char* languageTag = "LANG";
    cDirtysock_tag_TagFieldSetString(tags, 0x100, languageTag, lobbyman_getLanguageCode());
    cDirtysock_tag_TagFieldSetString(tags, 0x100, "SLUS", "SLUS_20772");
    LobbyApiRefT* lobby = LobbyApi_create(tags, 0, (void*)func_00259390);
    mpLobbyApi = lobby;
    LobbyApi_setEventRoutine(lobby, kLOBBYPROC_ALL, LobbyFunctor_onincomingmsg_invoke, this);
    LobbyApi_setEventRoutine(mpLobbyApi, kLOBBYPROC_CHAT, LobbyFunctor_onchatmsg_invoke, this);
    LobbyApi_setEventRoutine(mpLobbyApi, kLOBBYPROC_CONNECTION, LobbyFunctor_onconnectionmsg_invoke, this);
    LobbyApi_setEventRoutine(mpLobbyApi, kLOBBYPROC_PLAY, LobbyFunctor_onplaymsg_invoke, this);
    openLists();
}
#endif

//100%
INCLUDE_ASM("online/lobbyman", destroyLobbyApi__8LobbyMan);
#ifdef SKIP_ASM
void LobbyMan::destroyLobbyApi()
{
    closeLists();
    if (mpLobbyApi != 0) {
        LobbyApi_disconnect(mpLobbyApi);
        LobbyApi_destroy(mpLobbyApi);
        mpLobbyApi = 0;
    }
}
#endif

//100%
INCLUDE_ASM("online/lobbyman", sendChatMessage__8LobbyManPCc);
#ifdef SKIP_ASM
void LobbyMan::sendChatMessage(const char* text)
{
    char tags[0x200];
    if (mState != disconnected) {
        tags[0] = 0;
        cDirtysock_tag_TagFieldSetUnk(tags, 0x200, "TEXT", text);
        LobbyApi_sendCommand(mpLobbyApi, 'mesg', tags, 0, 0);
    }
}
#endif

//100%
INCLUDE_ASM("online/lobbyman", postChatEvent__8LobbyManPCcT1);
#ifdef SKIP_ASM
void LobbyMan::postChatEvent(const char* sender, const char* text)
{
    mEventList.push_back(new ("ChatEvent", 0x20000000, 0) online_ChatEvent(cBXString(sender), cBXString(text)));
}
#endif

//100%
INCLUDE_ASM("online/lobbyman", update__8LobbyMan);
#ifdef SKIP_ASM
static inline int isExpired(float timeout)
{
    return timeout < 0.0f;
}

static inline int isTimedOut(LobbyMan* lobbyMan)
{
    return isExpired(lobbyMan->mTimeout);
}

static inline void freeHostLookup(LobbyMan* lobbyMan)
{
    HostentT* lookup = lobbyMan->mpHostLookup;
    if (lookup != 0) {
        lookup->Free(lookup);
        lobbyMan->mpHostLookup = 0;
    }
}

void LobbyMan::update()
{
    if (mpLobbyApi != 0) {
        LobbyApi_update(mpLobbyApi);
        int lobbyEvent = LobbyApi_takeEvent(mpLobbyApi);
        createConfig();
        if (mDisconnected != 0) {
            mDisconnected = 0;
            disconnect();
            mEventList.push_back(new ("NetEvent", 0x20000000, 0) online_Event(kNetEvent_ConnectionMsg));
        } else {
            int state = mState;
            if (state == looking_up_server) {
                HostentT* lookup = mpHostLookup;
                int found = lookup->Done(lookup);
                if (found > 0) {
                    LobbyMan* lobbyMan = this;
                    int serverAddr = lobbyMan->mpHostLookup->addr;
                    lobbyMan->mServerAddr = serverAddr;
                    LobbyMan::cachedServerAddr = serverAddr;
                    lobbyMan->mState = connecting;
                    lobbyMan->mTimeout = 30.0f;
                    LobbyApi_connect(lobbyMan->mpLobbyApi, serverAddr, 11000, LobbyFunctor_onlobbyconnect_invoke, this);
                } else if (found < 0) {
                    disconnect();
                    mEventList.push_back(new ("NetEvent", 0x20000000, 0) online_ErrorEvent(kLobbyErr_dnsf));
                }
                if (found != 0) {
                    freeHostLookup(this);
                }
            } else if (state == connecting) {
                if (lobbyEvent == kLOBBYEVENT_DOWN) {
                    char* reason = LobbyApi_getText(mpLobbyApi, 'down');
                    mEventList.push_back(new ("NetEvent", 0x20000000, 0) online_ServerDownEvent(reason));
                    disconnect();
                } else if (isTimedOut(this)) {
                    disconnect();
                    mEventList.push_back(new ("NetEvent", 0x20000000, 0) online_ErrorEvent(kLobbyErr_time));
                    freeHostLookup(this);
                }
            } else if (state == connecting_buddies) {
                if (BuddyMan_mBuddyMan->miError != 0) {
                    BuddyMan_mBuddyMan->disconnect();
                    mEventList.push_back(new ("NetEvent", 0x20000000, 0)
                                                 online_BuddyErrorEvent(BuddyMan_mBuddyMan->miError));
                } else if (BuddyMan_mBuddyMan->isLoggedIn() != 0) {
                    mState = idle;
                    mEventList.push_back(new ("NetEvent", 0x20000000, 0) online_Event(kNetEvent_PersonaSelected));
                }
            } else if (state == awaiting_game) {
            } else if (state == locking_challenge) {
                float timeout = mTimeout;
                if (timeout < LobbyMan::challengeCountdown - 1.0f) {
                    LobbyMan::challengeCountdown = timeout;
                }
                if (isExpired(timeout)) {
                    if (BuddyMan::getBuddyMan()->hasChallengeFrom(mOpponent.Str) != 0) {
                        BuddyMan::getBuddyMan()->declineChallenge(mOpponent.Str);
                    }
                    postEvent(kNetEvent_ChallengeTimeout);
                    mState = idle;
                }
            } else if (state == awaiting_play) {
                float timeout = mTimeout;
                if (timeout < LobbyMan::challengeCountdown - 1.0f) {
                    LobbyMan::challengeCountdown = timeout;
                }
                if (isExpired(timeout)) {
                    postEvent(kNetEvent_ChallengeTimeout);
                    cancelChallenge(0, 1);
                }
            } else if (state == awaiting_quickmatch) {
                if (isTimedOut(this)) {
                    mEventList.push_back(new ("NetEvent", 0x20000000, 0) online_Event(kNetEvent_QuickMatchTimeout));
                    cancelQuickMatch();
                }
            } else if (state != in_game) {
                int busy = state != idle;
                int waiting = busy || mFindingPlayer != 0;
                if (waiting && isTimedOut(this)) {
                    disconnect();
                    mEventList.push_back(new ("NetEvent", 0x20000000, 0) online_ErrorEvent(kLobbyErr_time));
                    mFindingPlayer = 0;
                    freeHostLookup(this);
                }
            }
        }
        int noGame = mState != in_game;
        if (noGame) {
            if (lobbyman_getGameConnMan()->mState != 0) {
                lobbyman_getGameConnMan()->shutdown(0);
            } else if (cCommSystem_mCommSystem->isChannelOpen(0) != 0) {
                cCommSystem_mCommSystem->closeChannel(0);
            }
        }
        if (mLoggedIn != 0) {
            SortList_update(mpRoomList);
            SortList_update(mpUserList);
        }
        cSSXApp* app = SSXApp;
        mTimeout -= app->TimerPeriod;
        mCountdown -= app->TimerPeriod;
    }
    BuddyMan_mBuddyMan->update();
    while (mEventList.first() != mEventList.mpHead) {
        online_Event* event = mEventList.front();
        mEventList.pop_front();
        dispatchLobbyEvent(this, event);
        delete event;
    }
}
#endif

//100%
INCLUDE_ASM("online/lobbyman", sendRequest__8LobbyManiiPCcPFP12LobbyApiRefTP12LobbyApiMsgTPv_vf);
#ifdef SKIP_ASM
// Sends the server a command (its four letters) with the tags in `record`; proc gets the answer, which update() awaits
// for `timeout` seconds.
void LobbyMan::sendRequest(int newState, int tag, const char* record, LobbyApiProcT proc, float timeout)
{
    mState = newState;
    mTimeout = timeout;
    mRequestId = LobbyApi_sendCommand(mpLobbyApi, tag, record, proc, this);
}
#endif

//100%
INCLUDE_ASM("online/lobbyman", createInstance__8LobbyMan);
#ifdef SKIP_ASM
void LobbyMan::createInstance()
{
    LobbyMan_mLobbyMan = new ("LobbyMan", 0x20000000, 0) LobbyMan;
}
#endif

//100%
INCLUDE_ASM("online/lobbyman", destroyInstance__8LobbyMan);
#ifdef SKIP_ASM
void LobbyMan::destroyInstance()
{
    if (LobbyMan_mLobbyMan != 0) {
        LobbyMan_mLobbyMan->disconnect();
        delete LobbyMan_mLobbyMan;
        LobbyMan_mLobbyMan = 0;
    }
    if (cGameComm_mGameComm != 0) {
        cGameComm::destroy();
    }
}
#endif

//100%
INCLUDE_ASM("online/lobbyman", connect__8LobbyMani);
#ifdef SKIP_ASM
void LobbyMan::connect(int useCachedAddr)
{
    if (mpLobbyApi == 0) {
        createLobbyApi();
    }
    mbUseCachedAddr = useCachedAddr;
    if (useCachedAddr != 0) {
        int serverAddr = LobbyMan::cachedServerAddr;
        mState = connecting;
        mTimeout = 30.0f;
        mServerAddr = serverAddr;
        LobbyApi_connect(mpLobbyApi, serverAddr, 11000, LobbyFunctor_onlobbyconnect_invoke, this);
    } else {
        mState = looking_up_server;
        mpHostLookup = SocketLookup(mServerName.Str, 0);
    }
    postEvent(kNetEvent_Connecting);
}
#endif

//100%
INCLUDE_ASM("online/lobbyman", disconnect__8LobbyMan);
#ifdef SKIP_ASM
void LobbyMan::disconnect()
{
    destroyConfig();
    if (mpLobbyApi != 0) {
        destroyLobbyApi();
    }
    mAuthenticated = 0;
    mLoggedIn = 0;
    mState = disconnected;
}
#endif

//100%
INCLUDE_ASM("online/lobbyman", onlobbyconnect__8LobbyManP12LobbyApiMsgT);
#ifdef SKIP_ASM
void LobbyMan::onlobbyconnect(LobbyApiMsgT* msg)
{
    mState = idle;
    if (msg->mStatus == 0) {
        LobbyApi_sendCommand(mpLobbyApi, 'sele', "ROOMS=1 USERS=1 RANKS=0 MESGS=1 GAMES=1", 0, 0);
        mEventList.push_back(new ("NetEvent", 0x20000000, 0) online_Event(kNetEvent_LobbyConnect));
    } else {
        mEventList.push_back(new ("NetEvent", 0x20000000, 0) online_ErrorEvent(msg->mStatus));
        mDisconnected = 1;
    }
}
#endif

//100%
INCLUDE_ASM("online/lobbyman", createAccount__8LobbyManP13tLobbyAccount);
#ifdef SKIP_ASM
void LobbyMan::createAccount(tLobbyAccount* account)
{
    char tags[0x200];
    char spam[16];
    char gender[16];
    char born[16];
    sprintf(spam, "%c%c", account->mSpam[0] ? 'Y' : 'N', account->mSpam[1] ? 'Y' : 'N');
    sprintf(gender, "%c", account->mGender ? 'F' : 'M');
    sprintf(born, "%4d%02d%02d", account->mBornYear, account->mBornMonth, account->mBornDay);
    tags[0] = 0;
    cDirtysock_tag_TagFieldSetString(tags, 0x200, "NAME", account->mName.Str);
    cDirtysock_tag_TagFieldSetString(tags, 0x200, "PASS", account->mPassword.Str);
    cDirtysock_tag_TagFieldSetString(tags, 0x200, "SPAM", spam);
    cDirtysock_tag_TagFieldSetString(tags, 0x200, "MAIL", account->mMail.Str);
    const char* parentMail = account->mParentMail.Str;
    if (account->mParentMail.getData()->DataLength != 0) {
        cDirtysock_tag_TagFieldSetString(tags, 0x200, "PMAIL", parentMail);
    }
    cDirtysock_tag_TagFieldSetString(tags, 0x200, "GEND", gender);
    cDirtysock_tag_TagFieldSetString(tags, 0x200, "BORN", born);
    cDirtysock_tag_TagFieldSetNumber(tags, 0x200, "DEFPER", 0);
    cDirtysock_tag_TagFieldSetNumber(tags, 0x200, "ALTS", 4);
    cDirtysock_tag_TagFieldSetNumber(tags, 0x200, "MINAGE", 13);
    cDirtysock_tag_TagFieldSetString(tags, 0x200, "LANG", lobbyman_getLanguageCode());
    sendRequest(creating_account, 'acct', tags, LobbyFunctor_onaccountcreated_invoke, 20.0f);
    postEvent(kNetEvent_CreatingAccount);
}
#endif

//100%
INCLUDE_ASM("online/lobbyman", readNameOptions__8LobbyManP12LobbyApiMsgT);
#ifdef SKIP_ASM
void LobbyMan::readNameOptions(LobbyApiMsgT* msg)
{
    char names[256];
    char* cursor;
    char* start;
    getTagText(msg, "OPTS", names, 256);
    mNewAccount.mNumNameOptions = 0;
    cursor = names;
    while (*cursor != 0 && mNewAccount.mNumNameOptions < 4) {
        start = cursor;
        while (*cursor != 0 && *cursor != ',') {
            cursor++;
        }
        if (*cursor != 0) {
            *cursor++ = 0;
        }
        mNewAccount.mNameOptions[mNewAccount.mNumNameOptions++] = start;
    }
}
#endif

//100%
INCLUDE_ASM("online/lobbyman", onaccountcreated__8LobbyManP12LobbyApiMsgT);
#ifdef SKIP_ASM
void LobbyMan::onaccountcreated(LobbyApiMsgT* msg)
{
    mState = idle;
    int error = msg->mStatus;
    if (error == 0) {
        mEventList.push_back(new ("NetEvent", 0x20000000, 0) online_Event(kNetEvent_AccountCreated));
    } else if (error == kLobbyErr_tooy) {
        int age = getTagNumber(msg, "AGE", 0);
        mEventList.push_back(new ("NetEvent", 0x20000000, 0) online_AcctTooYoungEvent(age));
    } else {
        if (error == kLobbyErr_dupl) {
            readNameOptions(msg);
        }
        mEventList.push_back(new ("NetEvent", 0x20000000, 0) online_ErrorEvent(msg->mStatus));
    }
}
#endif

//100%
INCLUDE_ASM("online/lobbyman", editAccount__8LobbyManP13tLobbyAccount);
#ifdef SKIP_ASM
void LobbyMan::editAccount(tLobbyAccount* account)
{
    char tags[0x200];
    char spam[16];
    tags[0] = 0;
    cDirtysock_tag_TagFieldSetString(tags, 0x200, "NAME", mUserName.Str);
    if (account->mChangePassword != 0) {
        cDirtysock_tag_TagFieldSetString(tags, 0x200, "PASS", mPassword.Str);
        cDirtysock_tag_TagFieldSetString(tags, 0x200, "CHNG", account->mPassword.Str);
    }
    if (account->mChangeSpam != 0) {
        sprintf(spam, "%c%c", account->mSpam[0] ? 'Y' : 'N', account->mSpam[1] ? 'Y' : 'N');
        cDirtysock_tag_TagFieldSetString(tags, 0x200, "SPAM", spam);
    }
    if (account->mChangeMail != 0) {
        cDirtysock_tag_TagFieldSetString(tags, 0x200, "MAIL", account->mMail.Str);
    }
    sendRequest(editing_account, 'edit', tags, LobbyFunctor_onaccountedited_invoke, 20.0f);
    postEvent(kNetEvent_EditingAccount);
}
#endif

//100%
INCLUDE_ASM("online/lobbyman", onaccountedited__8LobbyManP12LobbyApiMsgT);
#ifdef SKIP_ASM
void LobbyMan::onaccountedited(LobbyApiMsgT* msg)
{
    mState = idle;
    if (msg->mStatus == 0) {
        mEventList.push_back(new ("NetEvent", 0x20000000, 0) online_Event(kNetEvent_AccountEdited));
    } else {
        mEventList.push_back(new ("NetEvent", 0x20000000, 0) online_ErrorEvent(msg->mStatus));
    }
}
#endif

//100%
INCLUDE_ASM("online/lobbyman", requestLostAccount__8LobbyManPCc);
#ifdef SKIP_ASM
void LobbyMan::requestLostAccount(const char* mail)
{
    char tags[0x200];
    tags[0] = 0;
    cDirtysock_tag_TagFieldSetString(tags, 0x200, "MAIL", mail);
    sendRequest(requesting_lost_account, 'lost', tags, LobbyFunctor_onlostaccountrequestsent_invoke, 20.0f);
    postEvent(kNetEvent_RequestingLostAccount);
}
#endif

//100%
INCLUDE_ASM("online/lobbyman", onlostaccountrequestsent__8LobbyManP12LobbyApiMsgT);
#ifdef SKIP_ASM
void LobbyMan::onlostaccountrequestsent(LobbyApiMsgT* msg)
{
    mState = idle;
    if (msg->mStatus == 0) {
        mEventList.push_back(new ("NetEvent", 0x20000000, 0) online_Event(kNetEvent_LostAccountRequestSent));
    } else {
        mEventList.push_back(new ("NetEvent", 0x20000000, 0) online_ErrorEvent(msg->mStatus));
    }
}
#endif

//100%
INCLUDE_ASM("online/lobbyman", requestLostPassword__8LobbyManPCc);
#ifdef SKIP_ASM
void LobbyMan::requestLostPassword(const char* name)
{
    char tags[0x200];
    tags[0] = 0;
    cDirtysock_tag_TagFieldSetString(tags, 0x200, "NAME", name);
    sendRequest(requesting_lost_password, 'lost', tags, LobbyFunctor_onlostpasswordrequestsent_invoke, 20.0f);
    postEvent(kNetEvent_RequestingLostPassword);
}
#endif

//100%
INCLUDE_ASM("online/lobbyman", onlostpasswordrequestsent__8LobbyManP12LobbyApiMsgT);
#ifdef SKIP_ASM
void LobbyMan::onlostpasswordrequestsent(LobbyApiMsgT* msg)
{
    mState = idle;
    if (msg->mStatus == 0) {
        mEventList.push_back(new ("NetEvent", 0x20000000, 0) online_Event(kNetEvent_LostPasswordRequestSent));
    } else {
        mEventList.push_back(new ("NetEvent", 0x20000000, 0) online_ErrorEvent(msg->mStatus));
    }
}
#endif

//100%
INCLUDE_ASM("online/lobbyman", authenticate__8LobbyMan);
#ifdef SKIP_ASM
extern char str_TOS[];               // str_TOS: the literal doesn't match

// HWFLAG tells the server what hardware there is, HWMASK which of its bits were looked at.
void LobbyMan::authenticate()
{
    char tags[0x200];
    int hardware = 0;
    int checked = 0;
    tags[0] = 0;
    cDirtysock_tag_TagFieldSetString(tags, 0x200, "NAME", mUserName.Str);
    cDirtysock_tag_TagFieldSetString(tags, 0x200, "PASS", mPassword.Str);
    cDirtysock_tag_TagFieldSetNumber(tags, 0x200, str_TOS, 1);
    cDirtysock_tag_TagFieldSetString(tags, 0x200, "MID", NetConnMAC());
    cDirtysock_tag_TagFieldSetString(tags, 0x200, "PID", "SSX-PS2-2004");
    int interfaceType = cCommSystem_mCommSystem->mInterfaceType;
    if (interfaceType != 1) {
        hardware = interfaceType & 4;
        checked = 0x10024;
        if (interfaceType & 0x10) {
            hardware |= 0x10000;
        }
        if (interfaceType & 8) {
            hardware |= 0x20;
        }
    }
    checked |= 0x800;
    int i = 0;
    cVoipMan* voipMan = VoipMan;
    for (; i < 8; i++) {
        if (Keyboard->mSlots[i].mFlags & 1) {
            hardware |= 0x800;
            break;
        }
    }
    checked |= 0x100;
    if ((int)voipMan->getVoiceStatus() & 0x10) {
        hardware |= 0x100;
    }
    cDirtysock_tag_TagFieldSetNumber(tags, 0x200, "HWFLAG", hardware);
    cDirtysock_tag_TagFieldSetNumber(tags, 0x200, "HWMASK", checked);
    sendRequest(authenticating, 'auth', tags, LobbyFunctor_onauthentication_invoke, 20.0f);
    postEvent(kNetEvent_Authenticating);
}
#endif

//100%
INCLUDE_ASM("online/lobbyman", cancelAuthentication__8LobbyMan);
#ifdef SKIP_ASM
void LobbyMan::cancelAuthentication()
{
    if (mState == authenticating) {
        LobbyApi_cancelCallbacks(mpLobbyApi, mRequestId);
    }
}
#endif

//100%
INCLUDE_ASM("online/lobbyman", onauthentication__8LobbyManP12LobbyApiMsgT);
#ifdef SKIP_ASM
void LobbyMan::onauthentication(LobbyApiMsgT* msg)
{
    mState = idle;
    int status = msg->mStatus;
    if (status == 0) {
        char personas[0x100];
        char mail[0x100];
        char spam[0x10];
        cDirtysock_tag_TagFieldGetString(cDirtysock_tag_TagFieldFind(msg->mpTagText, "PERSONAS"), personas, 0x100, "");
        char* cursor = personas;
        mNumPersonas = 0;
        while (*cursor != 0 && mNumPersonas < 4) {
            char* start = cursor;
            while (*cursor != 0 && *cursor != ',') {
                cursor++;
            }
            if (*cursor != 0) {
                *cursor = 0;
                cursor++;
            }
            mPersonas[mNumPersonas++] = start;
        }
        cDirtysock_tag_TagFieldGetString(cDirtysock_tag_TagFieldFind(msg->mpTagText, "MAIL"), mail, 0x100, "");
        mAccount.mMail = mail;
        cDirtysock_tag_TagFieldGetString(cDirtysock_tag_TagFieldFind(msg->mpTagText, "SPAM"), spam, 3, "");
        mAccount.mSpam[0] = spam[0] == 'Y';
        mAccount.mSpam[1] = spam[1] == 'Y';
        mAccount.mName = mUserName;
        mAccount.mPassword = mPassword;
        mAccount.mConfirmPassword = mPassword;
        const char* cpatField = cDirtysock_tag_TagFieldFind(msg->mpTagText, "CPAT");
        if (cpatField != 0) {
            char cpat[0x100];
            cDirtysock_tag_TagFieldGetString(cpatField, cpat, 0x100, "");
            LobbyUtil_hashMemoryRanges(cpat, strlen(cpat), mCPAT, 33);
            mHaveCPAT = 1;
        } else {
            mHaveCPAT = 0;
        }
        mAuthenticated = 1;
        mEventList.push_back(new ("NetEvent", 0x20000000, 0) online_Event(kNetEvent_Authentication));
    } else if (status == kLobbyErr_lock) {
        char date[0x100];
        char intro[0x100];
        cDirtysock_tag_TagFieldGetString(cDirtysock_tag_TagFieldFind(msg->mpTagText, "DATE"), date, 0x100, "");
        cDirtysock_tag_TagFieldGetString(cDirtysock_tag_TagFieldFind(msg->mpTagText, "INTRO"), intro, 0x100, "");
        mEventList.push_back(new ("NetEvent", 0x20000000, 0) online_AcctLockedEvent(date, intro));
    } else {
        mEventList.push_back(new ("NetEvent", 0x20000000, 0) online_ErrorEvent(msg->mStatus));
    }
}
#endif

//100%
INCLUDE_ASM("online/lobbyman", selectPersonaAt__8LobbyMani);
#ifdef SKIP_ASM
void LobbyMan::selectPersonaAt(int personaIndex)
{
    selectPersona((mPersonas + personaIndex)->Str);
}
#endif

//100%
INCLUDE_ASM("online/lobbyman", selectPersona__8LobbyManPCc);
#ifdef SKIP_ASM
void LobbyMan::selectPersona(const char* name)
{
    mPersona = name;
    char tags[0x200];
    tags[0] = 0;
    cDirtysock_tag_TagFieldSetString(tags, 0x200, "PERS", name);
    const char* machineTag = "MID";
    cDirtysock_tag_TagFieldSetString(tags, 0x200, machineTag, NetConnMAC());
    cDirtysock_tag_TagFieldSetString(tags, 0x200, "PID", "SSX-PS2-2004");
    if (mHaveCPAT != 0) {
        cDirtysock_tag_TagFieldSetString(tags, 0x200, "CDEV", mCPAT);
    }
    sendRequest(selecting_persona, 'pers', tags, LobbyFunctor_onpersonaselected_invoke, 20.0f);
    postEvent(kNetEvent_SelectingPersona);
}
#endif

//100%
INCLUDE_ASM("online/lobbyman", onpersonaselected__8LobbyManP12LobbyApiMsgT);
#ifdef SKIP_ASM
void LobbyMan::onpersonaselected(LobbyApiMsgT* msg)
{
    mState = idle;
    if (msg->mStatus == 0) {
        requestStats();
        mEventList.push_back(new ("NetEvent", 0x20000000, 0) online_Event(kNetEvent_PersonaSelected));
    } else {
        mEventList.push_back(new ("NetEvent", 0x20000000, 0) online_ErrorEvent(msg->mStatus));
    }
}
#endif

//100%
INCLUDE_ASM("online/lobbyman", requestStats__8LobbyMan);
#ifdef SKIP_ASM
void LobbyMan::requestStats()
{
    char tags[0x200];
    tags[0] = 0;
    cDirtysock_tag_TagFieldSetString(tags, 0x200, "PERS", mPersona.Str);
    sendRequest(requesting_stats, 'onln', tags, LobbyFunctor_handleStatsReply_invoke, 20.0f);
}
#endif

//100%
INCLUDE_ASM("online/lobbyman", handleStatsReply__8LobbyManP12LobbyApiMsgT);
#ifdef SKIP_ASM
void LobbyMan::handleStatsReply(LobbyApiMsgT* msg)
{
    mState = idle;
    if (msg->mStatus == 0) {
        char text[0x100];
        int stats[16];                  // [2] won, [3] and [4] the other games, [6] disconnects
        getTagText(msg, "STAT", text, 0x100);
        cDirtysock_tag_TagFieldGetStructure(text, stats, sizeof(stats), "l*");
        mStats.mWins = stats[2];
        mStats.mGamesPlayed = stats[2] + stats[3] + stats[4];
        mStats.mDisconnects = stats[6];
        mStats.mRank = getTagNumber(msg, "R", 0);
        mStats.mPing = -1;
        requestNews(0);
    } else {
        mEventList.push_back(new ("NetEvent", 0x20000000, 0) online_ErrorEvent(msg->mStatus));
    }
}
#endif

//100%
INCLUDE_ASM("online/lobbyman", createPersona__8LobbyManPCc);
#ifdef SKIP_ASM
// Retail bug: with four personas the new name is written past the array, over mPersona.
void LobbyMan::createPersona(const char* name)
{
    if (mState != disconnected) {
        char tags[0x200];
        tags[0] = 0;
        cDirtysock_tag_TagFieldSetString(tags, 0x200, "PERS", name);
        sendRequest(creating_persona, 'cper', tags, LobbyFunctor_onpersonacreated_invoke, 20.0f);
        LobbyMan* lobbyMan = this;
        lobbyMan->mPersonas[lobbyMan->mNumPersonas] = name;
        postEvent(kNetEvent_CreatingPersona);
    }
}
#endif

//100%
INCLUDE_ASM("online/lobbyman", onpersonacreated__8LobbyManP12LobbyApiMsgT);
#ifdef SKIP_ASM
void LobbyMan::onpersonacreated(LobbyApiMsgT* msg)
{
    mState = idle;
    if (msg->mStatus == 0) {
        mNumPersonas++;
        mEventList.push_back(new ("NetEvent", 0x20000000, 0) online_Event(kNetEvent_PersonaCreated));
    } else {
        if (msg->mStatus == kLobbyErr_dupl) {
            readNameOptions(msg);
        }
        mEventList.push_back(new ("NetEvent", 0x20000000, 0) online_ErrorEvent(msg->mStatus));
    }
}
#endif

//100%
INCLUDE_ASM("online/lobbyman", deletePersona__8LobbyMani);
#ifdef SKIP_ASM
void LobbyMan::deletePersona(int idx)
{
    if (mState != disconnected) {
        char tags[0x200];
        tags[0] = 0;
        cDirtysock_tag_TagFieldSetString(tags, 0x200, "PERS", (mPersonas + idx)->Str);
        sendRequest(deleting_persona, 'dper', tags, LobbyFunctor_onpersonadeleted_invoke, 20.0f);
        mDeletePersonaIdx = idx;
        postEvent(kNetEvent_DeletingPersona);
    }
}
#endif

//100%
INCLUDE_ASM("online/lobbyman", onpersonadeleted__8LobbyManP12LobbyApiMsgT);
#ifdef SKIP_ASM
void LobbyMan::onpersonadeleted(LobbyApiMsgT* msg)
{
    mState = idle;
    if (msg->mStatus == 0) {
        LobbyMan* lobbyMan = this;
        lobbyMan->mNumPersonas--;
        for (int i = lobbyMan->mDeletePersonaIdx; i < lobbyMan->mNumPersonas; i++) {
            lobbyMan->mPersonas[i] = lobbyMan->mPersonas[i + 1];
        }
        mEventList.push_back(new ("NetEvent", 0x20000000, 0) online_Event(kNetEvent_PersonaDeleted));
    } else {
        mEventList.push_back(new ("NetEvent", 0x20000000, 0) online_ErrorEvent(msg->mStatus));
    }
}
#endif

//100%
INCLUDE_ASM("online/lobbyman", onroomlistupdate__8LobbyManP12LobbyApiMsgT);
#ifdef SKIP_ASM
void LobbyMan::onroomlistupdate(LobbyApiMsgT* msg)
{
    postEvent(kNetEvent_RoomListUpdate);
}
#endif

//100%
INCLUDE_ASM("online/lobbyman", peekRoom__8LobbyMani);
#ifdef SKIP_ASM
void LobbyMan::peekRoom(int idx)
{
    char tags[256];
    if (mState != disconnected) {
        const char* tag = "NAME";
        const char* name;
        tags[0] = 0;
        if (idx != kRoomIndex_None) {
            name = getRoomNameAt(idx);
        } else {
            name = "";
        }
        cDirtysock_tag_TagFieldSetString(tags, 0x100, tag, name);
        LobbyApi_sendCommand(mpLobbyApi, 'peek', tags, 0, 0);
    }
}
#endif

//100%
INCLUDE_ASM("online/lobbyman", joinRoomAt__8LobbyManiPCc);
#ifdef SKIP_ASM
void LobbyMan::joinRoomAt(int idx, const char* password)
{
    const char* name;
    if (idx != kRoomIndex_None) {
        name = getRoomNameAt(idx);
    } else {
        name = "";
    }
    joinRoom(name, password);
}
#endif

//100%
INCLUDE_ASM("online/lobbyman", joinRoom__8LobbyManPCcT1);
#ifdef SKIP_ASM
void LobbyMan::joinRoom(const char* name, const char* password)
{
    if (mState != disconnected) {
        char tags[0x100];
        tags[0] = 0;
        cDirtysock_tag_TagFieldSetString(tags, 0x100, "NAME", name);
        if (password != 0) {
            cDirtysock_tag_TagFieldSetString(tags, 0x100, "PASS", password);
        }
        sendRequest(selecting_room, 'move', tags, LobbyFunctor_onroomselected_invoke, 20.0f);
    }
}
#endif

//100%
INCLUDE_ASM("online/lobbyman", onroomselected__8LobbyManP12LobbyApiMsgT);
#ifdef SKIP_ASM
void LobbyMan::onroomselected(LobbyApiMsgT* msg)
{
    mState = idle;
    if (msg->mStatus == 0) {
        char name[0x100];
        getTagText(msg, "NAME", name, 0x100);
        mRoomName = name;
        mEventList.push_back(new ("NetEvent", 0x20000000, 0) online_Event(kNetEvent_RoomSelected));
    } else {
        mRoomName.Reset();
        mEventList.push_back(new ("NetEvent", 0x20000000, 0) online_ErrorEvent(msg->mStatus));
    }
}
#endif

//100%
INCLUDE_ASM("online/lobbyman", getRoomName__8LobbyMan);
#ifdef SKIP_ASM
char* LobbyMan::getRoomName()
{
    char* roomName;
    if (mpLobbyApi == 0) {
        return 0;
    }
    roomName = mRoomName.Str;
    if (roomName != 0) {
        if (*roomName != 0) {
            return roomName;
        }
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("online/lobbyman", createRoom__8LobbyManPCcN21);
#ifdef SKIP_ASM
void LobbyMan::createRoom(const char* channel, const char* name, const char* password)
{
    if (mState != disconnected) {
        char tags[0x100];
        char fullName[0x100];
        sprintf(fullName, "%s.%s", channel, name);
        tags[0] = 0;
        cDirtysock_tag_TagFieldSetString(tags, 0x100, "NAME", fullName);
        if (password != 0) {
            cDirtysock_tag_TagFieldSetString(tags, 0x100, "PASS", password);
        }
        sendRequest(creating_room, 'room', tags, LobbyFunctor_onRoomCreated_invoke, 20.0f);
    }
}
#endif

//100%
INCLUDE_ASM("online/lobbyman", onRoomCreated__8LobbyManP12LobbyApiMsgT);
#ifdef SKIP_ASM
void LobbyMan::onRoomCreated(LobbyApiMsgT* msg)
{
    mState = idle;
    int error = msg->mStatus;
    if (error == 0) {
        char name[0x100];
        getTagText(msg, "NAME", name, 0x100);
        mRoomName = name;
        postEvent(kNetEvent_RoomCreated);
    } else {
        mEventList.push_back(new ("NetEvent", 0x20000000, 0) online_ErrorEvent(error));
    }
}
#endif

//100%
INCLUDE_ASM("online/lobbyman", pingPlayer__8LobbyManPCci);
#ifdef SKIP_ASM
void LobbyMan::pingPlayer(const char* name, int addr)
{
    if (mState != disconnected) {
        LobbyApi_ping(mpLobbyApi, name, getConfigValue(name, addr), 5000, LobbyFunctor_onPingReceived_invoke, this);
    }
}
#endif

//100%
INCLUDE_ASM("online/lobbyman", pingUser__8LobbyMani);
#ifdef SKIP_ASM
void LobbyMan::pingUser(int userIndex)
{
    if (mState != disconnected) {
        LobbyApiUserT* user = (LobbyApiUserT*)SortList_getAt(mpUserList, userIndex);
        if (user != 0) {
            const char* name = user->strName;
            LobbyApi_ping(mpLobbyApi, name, getConfigValue(name, user->iAddr), 5000,
                          LobbyFunctor_onPingReceived_invoke, this);
        }
    }
}
#endif

//100%
INCLUDE_ASM("online/lobbyman", onPingReceived__8LobbyManP12LobbyApiMsgT);
#ifdef SKIP_ASM
void LobbyMan::onPingReceived(LobbyApiMsgT* msg)
{
    char name[0x20];
    getTagText(msg, "NAME", name, 0x20);
    int ping;
    if (msg->mStatus != 0) {
        ping = 32656;
    } else {
        ping = getTagNumber(msg, "PING", 0);
    }
    mEventList.push_back(new ("NetEvent", 0x20000000, 0) online_PingEvent(name, ping));
}
#endif

//100%
INCLUDE_ASM("online/lobbyman", reportAbuse__8LobbyManPCc);
#ifdef SKIP_ASM
void LobbyMan::reportAbuse(const char* name)
{
    if (mState != disconnected) {
        char tags[0x100];
        tags[0] = 0;
        cDirtysock_tag_TagFieldSetString(tags, 0x100, "PERS", name);
        const char* languageTag = "LANG";
        cDirtysock_tag_TagFieldSetString(tags, 0x100, languageTag, lobbyman_getLanguageCode());
        sendRequest(reporting_abuse, 'rept', tags, LobbyFunctor_onAbuseReportReceived_invoke, 20.0f);
    }
}
#endif

//100%
INCLUDE_ASM("online/lobbyman", onAbuseReportReceived__8LobbyManP12LobbyApiMsgT);
#ifdef SKIP_ASM
void LobbyMan::onAbuseReportReceived(LobbyApiMsgT* msg)
{
    mState = idle;
    int error = msg->mStatus;
    if (error == 0) {
        postEvent(kNetEvent_AbuseReported);
    } else {
        mEventList.push_back(new ("NetEvent", 0x20000000, 0) online_ErrorEvent(error));
    }
}
#endif

//100%
INCLUDE_ASM("online/lobbyman", requestNews__8LobbyMani);
#ifdef SKIP_ASM
void LobbyMan::requestNews(int which)
{
    if (mState != disconnected) {
        char tags[0x100];
        tags[0] = 0;
        cDirtysock_tag_TagFieldSetNumber(tags, 0x100, "NAME", which);
        sendRequest(retrieving_news, 'news', tags, LobbyFunctor_onNewsRetrieved_invoke, 20.0f);
    }
}
#endif

//100%
INCLUDE_ASM("online/lobbyman", onNewsRetrieved__8LobbyManP12LobbyApiMsgT);
#ifdef SKIP_ASM
void LobbyMan::onNewsRetrieved(LobbyApiMsgT* msg)
{
    LobbyMan* lobbyMan = this;
    lobbyMan->mState = idle;
    int kind = msg->mStatus;
    if (kind == kLobbyMsg_new1) {
        mEventList.push_back(new ("NetEvent", 0x20000000, 0) online_NewsEvent(msg->mpTagText));
    } else if (kind == kLobbyMsg_new0) {
        lobbyMan->mLoggedIn = 1;
        if (BuddyMan_mBuddyMan->isLoggedIn() == 0) {
            char server[0x100];
            char resource[0x100];
            cDirtysock_tag_TagFieldGetString(cDirtysock_tag_TagFieldFind(msg->mpTagText, "BUDDYSERVERNAME"), server,
                                             0x100, "");
            int port =
                cDirtysock_tag_TagFieldGetNumber(cDirtysock_tag_TagFieldFind(msg->mpTagText, "BUDDYPORT"), 13505);
            cDirtysock_tag_TagFieldGetString(cDirtysock_tag_TagFieldFind(msg->mpTagText, "BUDDYRESOURCE"), resource,
                                             0x100, "SSX-PS2-2004");
            BuddyMan_mBuddyMan->miMsgTimeout = cDirtysock_tag_TagFieldGetNumber(
                cDirtysock_tag_TagFieldFind(msg->mpTagText, "BUDDYMSGTIMEOUT"), 10 * 24 * 60 * 60);
            BuddyMan_mBuddyMan->connect(server, port, mPersona.Str, mPassword.Str, resource);
        }
        mEventList.push_back(new ("NetEvent", 0x20000000, 0) online_Event(kNetEvent_LoggedIn));
    }
}
#endif

//100%
INCLUDE_ASM("online/lobbyman", selectRankList__8LobbyMani);
#ifdef SKIP_ASM
void LobbyMan::selectRankList(int slot)
{
    if (mState != disconnected) {
        int oldSlot = mRankSlot;
        mRankSlot = slot;
        mpSlotTag = LobbyApi_getStatus(mpLobbyApi, 'slot');
        if (getNumRankRows() < mRankCount[slot]) {
            if (mRankSnapshot[mRankSlot] != 0) {
                LobbyApi_closeList(mpLobbyApi, kLOBBYLIST_SNAPSHOT0, mRankSnapshot[mRankSlot]);
                mRankSnapshot[mRankSlot] = 0;
            }
            requestRankRows(0, 100, oldSlot);
        } else {
            onranklistupdate(0);
        }
    }
}
#endif

//100%
INCLUDE_ASM("online/lobbyman", requestRankRows__8LobbyManiii);
#ifdef SKIP_ASM
void LobbyMan::requestRankRows(int start, int range, int prevSlot)
{
    LobbyMan* lobbyMan = this;
    if (lobbyMan->mState == disconnected) {
        return;
    }
    if (lobbyMan->mRankSnapshot[lobbyMan->mRankSlot] == 0) {
        lobbyMan->mRankSnapshot[lobbyMan->mRankSlot] = LobbyApi_openList(
                lobbyMan->mpLobbyApi, kLOBBYLIST_SNAPSHOT0, LobbyFunctor_onranklistupdate_invoke, lobbyMan);
    }
    char tags[0x100];
    tags[0] = 0;
    cDirtysock_tag_TagFieldSetNumber(tags, 0x100, "INDEX", lobbyMan->mRankSlot);
    cDirtysock_tag_TagFieldSetNumber(tags, 0x100, "CHAN", LobbyMan::rankChannelBase + kLOBBYLIST_SNAPSHOT0);
    cDirtysock_tag_TagFieldSetNumber(tags, 0x100, "START", start);
    cDirtysock_tag_TagFieldSetNumber(tags, 0x100, "RANGE", range);
    cDirtysock_tag_TagFieldSetNumber(tags, 0x100, "SEQN", lobbyMan->mRankSlot);
    LobbyApi_cancelCallbacks(lobbyMan->mpLobbyApi, lobbyMan->mRankRequest[prevSlot]);
    lobbyMan->sendRequest(lobbyMan->mState, 'snap', tags, LobbyFunctor_onRanklistRetrieved_invoke, 20.0f);
    lobbyMan->mRankRequest[lobbyMan->mRankSlot] = lobbyMan->mRequestId;
}
#endif

//100%
INCLUDE_ASM("online/lobbyman", onRanklistRetrieved__8LobbyManP12LobbyApiMsgT);
#ifdef SKIP_ASM
void LobbyMan::onRanklistRetrieved(LobbyApiMsgT* msg)
{
    int error = msg->mStatus;
    if (error == 0) {
        int start = getTagNumber(msg, "START", 0);
        int slot = getTagNumber(msg, "SEQN", 0);
        int range = getTagNumber(msg, "RANGE", 0);
        mRankCount[slot] = start + range;
    } else {
        mEventList.push_back(new ("NetEvent", 0x20000000, 0) online_ErrorEvent(error));
    }
}
#endif

//100%
INCLUDE_ASM("online/lobbyman", findPlayer__8LobbyManPCc);
#ifdef SKIP_ASM
void LobbyMan::findPlayer(const char* name)
{
    if (mState != disconnected) {
        if (strcasecmp(mPersona.Str, name) == 0) {
            postEvent(kNetEvent_FoundSelf);
        } else {
            char tags[0x100];
            tags[0] = 0;
            cDirtysock_tag_TagFieldSetString(tags, 0x100, "PERS", name);
            mFindingPlayer = 1;
            sendRequest(mState, 'user', tags, LobbyFunctor_onPlayerFound_invoke, 20.0f);
        }
    }
}
#endif

//100%
INCLUDE_ASM("online/lobbyman", onPlayerFound__8LobbyManP12LobbyApiMsgT);
#ifdef SKIP_ASM
void LobbyMan::onPlayerFound(LobbyApiMsgT* msg)
{
    mFindingPlayer = 0;
    int error = msg->mStatus;
    if (error == 0) {
        char name[0x100];
        char room[0x100];
        tLobbyStats playerStats;
        char text[0x100];
        int stats[16];
        cDirtysock_tag_TagFieldGetString(cDirtysock_tag_TagFieldFind(msg->mpTagText, "PERS"), name, 0x100, "");
        cDirtysock_tag_TagFieldGetString(cDirtysock_tag_TagFieldFind(msg->mpTagText, "STAT"), text, 0x100, "");
        cDirtysock_tag_TagFieldGetStructure(text, stats, sizeof(stats), "l*");
        playerStats.mWins = stats[2];
        playerStats.mGamesPlayed = stats[2] + stats[3] + stats[4];
        playerStats.mDisconnects = stats[6];
        playerStats.mRank = cDirtysock_tag_TagFieldGetNumber(cDirtysock_tag_TagFieldFind(msg->mpTagText, "RANK"), -1);
        playerStats.mPing = -1;
        int addr = cDirtysock_tag_TagFieldGetNumber(cDirtysock_tag_TagFieldFind(msg->mpTagText, "ADDR"), 0);
        int online = addr > 0;
        cDirtysock_tag_TagFieldGetString(cDirtysock_tag_TagFieldFind(msg->mpTagText, "ROOM"), room, 0x100, "");
        online_FindPlayerEvent* event =
            new ("NetEvent", 0x20000000, 0) online_FindPlayerEvent(name, room, online, addr);
        event->mStats = playerStats;
        postEvent(event);
    } else {
        postEvent(new ("NetEvent", 0x20000000, 0) online_ErrorEvent(error));
    }
}
#endif

//100%
INCLUDE_ASM("online/lobbyman", requestPlayerInfo__8LobbyManPCc);
#ifdef SKIP_ASM
void LobbyMan::requestPlayerInfo(const char* name)
{
    char tags[0x100];
    tags[0] = 0;
    cDirtysock_tag_TagFieldSetString(tags, 0x100, "PERS", name);
    LobbyApi_sendCommand(mpLobbyApi, 'onln', tags, LobbyFunctor_handlePlayerInfoReply_invoke, this);
}
#endif
//100%
INCLUDE_ASM("online/lobbyman", handlePlayerInfoReply__8LobbyManP12LobbyApiMsgT);
#ifdef SKIP_ASM
// Found by candidtheartist (github.com/candidtheartist/ssx3). A player who isn't online ('uusr') gets no event.
void LobbyMan::handlePlayerInfoReply(LobbyApiMsgT* msg)
{
    int error = msg->mStatus;
    if (error == 0) {
        char tagM[0x100];
        char tagN[0x100];
        char tagA[0x100];
        char text[0x20];
        int stats[16];
        cDirtysock_tag_TagFieldGetString(cDirtysock_tag_TagFieldFind(msg->mpTagText, "M"), tagM, 0x100, "");
        cDirtysock_tag_TagFieldGetString(cDirtysock_tag_TagFieldFind(msg->mpTagText, "N"), tagN, 0x100, "");
        cDirtysock_tag_TagFieldGetString(cDirtysock_tag_TagFieldFind(msg->mpTagText, "A"), tagA, 0x100, "");
        int tagF = cDirtysock_tag_TagFieldGetNumber(cDirtysock_tag_TagFieldFind(msg->mpTagText, "F"), -1);
        int tagP = cDirtysock_tag_TagFieldGetNumber(cDirtysock_tag_TagFieldFind(msg->mpTagText, "P"), -1);
        cDirtysock_tag_TagFieldGetString(cDirtysock_tag_TagFieldFind(msg->mpTagText, "S"), text, 20, "");
        int rank = cDirtysock_tag_TagFieldGetNumber(cDirtysock_tag_TagFieldFind(msg->mpTagText, "R"), 0);
        cDirtysock_tag_TagFieldGetStructure(text, stats, sizeof(stats), "l*");
        tLobbyStats playerStats;
        playerStats.mRank = rank;
        playerStats.mWins = stats[2];
        playerStats.mGamesPlayed = stats[2] + stats[3] + stats[4];
        playerStats.mDisconnects = stats[6];
        playerStats.mPing = tagF;
        online_PlayerInfoEvent* event =
            new ("NetEvent", 0x20000000, 0) online_PlayerInfoEvent(tagM, tagN, tagA, tagP, tagF);
        event->mStats = playerStats;
        postEvent(event);
    } else if (error != kLobbyErr_uusr) {
        postEvent(new ("NetEvent", 0x20000000, 0) online_ErrorEvent(error));
    }
}
#endif

//100%
INCLUDE_ASM("online/lobbyman", startQuickMatch__8LobbyManPCvi);
#ifdef SKIP_ASM
// `wishes`: five numbers, what kind of race the player looks for (cFEStateNetQuickPlayPopup).
void LobbyMan::startQuickMatch(const void* wishes, int ctrlId)
{
    int state = mState;
    if (state != disconnected) {
        bool isIdle = state == idle;
        if (isIdle) {
            char tags[0x100];
            mCtrlId = ctrlId;
            tags[0] = 0;
            cDirtysock_tag_TagFieldSetString(tags, 0x100, "KIND", "DeathRace");
            cDirtysock_tag_TagFieldSetStructure(tags, 0x100, "QMFP", (const char*)wishes, 20, "l*");
            sendRequest(requesting_quickmatch, 'quik', tags, LobbyFunctor_onQuickMatchResponse_invoke, 20.0f);
        }
    }
}
#endif

//100%
INCLUDE_ASM("online/lobbyman", cancelQuickMatch__8LobbyMan);
#ifdef SKIP_ASM
void LobbyMan::cancelQuickMatch()
{
    int state = mState;
    if (state == disconnected) {
        return;
    }
    if (state == in_game) {
        if (lobbyman_getGameConnMan()->mState != 0) {
            lobbyman_getGameConnMan()->shutdown(2);
        }
    } else if (state != idle) {
        char tags[0x100];
        tags[0] = 0;
        cDirtysock_tag_TagFieldSetString(tags, 0x100, "KIND", "*");
        mTimeout = 20.0f;
        mRequestId = LobbyApi_sendCommand(mpLobbyApi, 'quik', tags, LobbyFunctor_onQuickMatchResponse_invoke, this);
    }
    mState = idle;
    postEvent(kNetEvent_QuickMatchCancelled);
}
#endif

//100%
INCLUDE_ASM("online/lobbyman", onQuickMatchResponse__8LobbyManP12LobbyApiMsgT);
#ifdef SKIP_ASM
void LobbyMan::onQuickMatchResponse(LobbyApiMsgT* msg)
{
    if (msg->mStatus == 0) {
        if (mState == requesting_quickmatch) {
            mState = awaiting_quickmatch;
        }
    } else {
        mState = idle;
        int error = msg->mStatus;
        mEventList.push_back(new ("NetEvent", 0x20000000, 0) online_ErrorEvent(error));
    }
}
#endif

//100%
INCLUDE_ASM("online/lobbyman", getnumrooms__8LobbyMan);
#ifdef SKIP_ASM
int LobbyMan::getnumrooms()
{
    if (mState == disconnected) {
        return 0;
    }
    return SortList_getPassCount(mpRoomList);
}
#endif

//100%
INCLUDE_ASM("online/lobbyman", getRoomNameAt__8LobbyMani);
#ifdef SKIP_ASM
char* LobbyMan::getRoomNameAt(int roomIndex)
{
    if (mState == disconnected) {
        return 0;
    }
    return ((LobbyApiRoomT*)SortList_getAt(mpRoomList, roomIndex))->strName;
}
#endif

//100%
INCLUDE_ASM("online/lobbyman", isRoomLocked__8LobbyMani);
#ifdef SKIP_ASM
int LobbyMan::isRoomLocked(int roomIndex)
{
    if (mState == disconnected) {
        return 0;
    }
    return (((LobbyApiRoomT*)SortList_getAt(mpRoomList, roomIndex))->iFlags & kLOBBYROOM_LOCKED) != 0;
}
#endif

//100%
INCLUDE_ASM("online/lobbyman", getNumUsers__8LobbyMan);
#ifdef SKIP_ASM
int LobbyMan::getNumUsers()
{
    if (mState == disconnected) {
        return 0;
    }
    return SortList_getPassCount(mpUserList);
}
#endif

//100%
INCLUDE_ASM("online/lobbyman", getUserName__8LobbyManiPi);
#ifdef SKIP_ASM
char* LobbyMan::getUserName(int idx, int* outIsSelf)
{
    if (mState == disconnected) {
        return 0;
    }
    LobbyApiUserT* user = (LobbyApiUserT*)SortList_getAt(mpUserList, idx);
    if (user != 0) {
        if (outIsSelf != 0) {
            *outIsSelf = (user->iFlags & kLOBBYUSER_SELF) != 0;
        }
        return user->strName;
    }
    return " ";
}
#endif

//100%
INCLUDE_ASM("online/lobbyman", getUserFlag__8LobbyMani);
#ifdef SKIP_ASM
int LobbyMan::getUserFlag(int userIndex)
{
    LobbyApiUserT* user;
    if (mState == disconnected) {
        return 0;
    }
    user = (LobbyApiUserT*)SortList_getAt(mpUserList, userIndex);
    if (user != 0) {
        return (user->iFlags & kLOBBYUSER_SELF) != 0;
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("online/lobbyman", getUserInfo__8LobbyManiP11tLobbyStats);
#ifdef SKIP_ASM
void LobbyMan::getUserInfo(int userIndex, tLobbyStats* out)
{
    if (mState != disconnected) {
        int stats[16];
        const char* text;
        LobbyApiUserT* user = (LobbyApiUserT*)SortList_getAt(mpUserList, userIndex);
        if (user != 0 && user->strStat != 0) {
            text = user->strStat;
            out->mRank = user->iRank;
            out->mPing = atoi(user->strPing);
        } else {
            out->mRank = 0;
            text = 0;
            out->mPing = 0;
        }
        cDirtysock_tag_TagFieldGetStructure(text, stats, sizeof(stats), "l*");
        out->mWins = stats[2];
        out->mGamesPlayed = stats[2] + stats[3] + stats[4];
        out->mDisconnects = stats[6];
    }
}
#endif

//100%
INCLUDE_ASM("online/lobbyman", getNumRankRows__8LobbyMan);
#ifdef SKIP_ASM
// Found by peak3project (github.com/peak3project/ssx3).
static inline int getListCount(SortListT* list)
{
    return list ? SortList_getCount(list) : 0;
}

unsigned int LobbyMan::getNumRankRows()
{
    LobbyMan* lobbyMan = this;
    if (lobbyMan->mState == disconnected) {
        return 0;
    }
    return getListCount(lobbyMan->mRankSnapshot[lobbyMan->mRankSlot]);
}
#endif

//100%
INCLUDE_ASM("online/lobbyman", getRankRow__8LobbyManiPiT2);
#ifdef SKIP_ASM
// The first ranking goes by the points, the others by the first number of the player's results there.
LobbyApiRankT* LobbyMan::getRankRow(int rowIndex, int* outValue, int* outSecond)
{
    if (mState == disconnected) {
        return 0;
    }
    LobbyApiRankT* rank = (LobbyApiRankT*)SortList_getAt(mRankSnapshot[mRankSlot], rowIndex);
    if (rank != 0) {
        int stats[2];
        cDirtysock_tag_TagFieldGetStructure(rank->strStat, stats, sizeof(stats), "l*");
        *outSecond = stats[1];
        if (mRankSlot != 0) {
            *outValue = stats[0];
        } else {
            *outValue = rank->iPoints;
        }
    }
    return rank;
}
#endif

//100%
INCLUDE_ASM("online/lobbyman", isInRoom__8LobbyMan);
#ifdef SKIP_ASM
bool LobbyMan::isInRoom()
{
    char* room;
    if (mState == disconnected) {
        return false;
    }
    room = LobbyApi_getText(mpLobbyApi, 'room');
    return room != 0 && *room != 0;
}
#endif

//100%
INCLUDE_ASM("online/lobbyman", challengeUser__8LobbyManii);
#ifdef SKIP_ASM
void LobbyMan::challengeUser(int idx, int ctrlId)
{
    challengePlayer(getUserName(idx, 0), ctrlId);
}
#endif

//100%
INCLUDE_ASM("online/lobbyman", challengePlayer__8LobbyManPCci);
#ifdef SKIP_ASM
// Sends the "challenge" message with the race as it is set up now and this player's results: onchatmsg() reads it.
void LobbyMan::challengePlayer(const char* name, int ctrlId)
{
    if (mState == disconnected) {
        return;
    }
    mIsHost = 1;
    mOpponent = name;
    mCtrlId = ctrlId;
    SSXApp->BE->getInterface(7);
    int locationId = ((cBENewRaceInterface*)cBE::getBE()->getInterface(0))->getLocationID();
    int rules = cBERules_mRules.MyRules.Flags;
    int gameMode = cBENewRaceInterface_newRace.cGameMode;
    int gameEvent = cBENewRaceInterface_newRace.cGameEvent;
    int ranked = cBENetworkInterface_networkOpt.bIsRankedGame;
    int numberAI = cBENewRaceInterface_newRace.iNumberAI;
    bool noMultipliers = (rules & 0x40) != 0;
    bool noPowerUps = (rules & 0x100) != 0;
    bool noPointIcons = (rules & 0x80) != 0;
    char text[0x40];
    sprintf(text, "%s %d %d %d %d %d %d %d %d %s %d %d %d %d", "challenge", locationId, gameMode, gameEvent, ranked,
            noMultipliers, noPowerUps, numberAI, noPointIcons, cCommSystem_mCommSystem->getSignature(), mStats.mWins,
            mStats.mGamesPlayed, mStats.mDisconnects, mStats.mRank);
    sendPrivateMessage(mOpponent.Str, text);
    mState = awaiting_game;
}
#endif

//100%
INCLUDE_ASM("online/lobbyman", cancelChallenge__8LobbyManii);
#ifdef SKIP_ASM
void LobbyMan::cancelChallenge(int notify, int tellOpponent)
{
    int state = mState;
    if (state != disconnected) {
        if (state == sending_challenge || state == awaiting_game || state == awaiting_play) {
            if (tellOpponent) {
                sendAbortChallenge();
            }
            LobbyApi_cancelCallbacks(mpLobbyApi, mRequestId);
            clearChallenge();
        } else if (state == in_game) {
            leaveGame(0);
        }
        if (notify) {
            postEvent(kNetEvent_ChallengeAborted);
        }
    }
}
#endif

//100%
INCLUDE_ASM("online/lobbyman", leaveGame__8LobbyMani);
#ifdef SKIP_ASM
void LobbyMan::leaveGame(int event)
{
    if (mState != disconnected) {
        if (mState == in_game) {
            char tags[0x100];
            mTimeout = 20.0f;
            tags[0] = 0;
            cDirtysock_tag_TagFieldSetString(tags, 0x100, "PERS", "*");
            LobbyApi_sendCommand(mpLobbyApi, 'chal', tags, 0, 0);
            mState = idle;
        }
        if (event != 0) {
            postEvent(event);
        }
    }
}
#endif

//100%
INCLUDE_ASM("online/lobbyman", clearChallenge__8LobbyMan);
#ifdef SKIP_ASM
void LobbyMan::clearChallenge()
{
    LobbyApi_sendCommand(mpLobbyApi, 'chal', "", 0, 0);
    mState = idle;
}
#endif

//100%
INCLUDE_ASM("online/lobbyman", onchallengeresponse__8LobbyManP12LobbyApiMsgT);
#ifdef SKIP_ASM
void LobbyMan::onchallengeresponse(LobbyApiMsgT* msg)
{
    char mode[16];
    getTagText(msg, "MODE", mode, 0x10);
    if (msg->mStatus != 0) {
        if (mState == sending_challenge) {
            mState = idle;
            sendAbortChallenge();
            mEventList.push_back(new ("NetEvent", 0x20000000, 0) online_ErrorEvent(msg->mStatus));
        }
    } else if (strcmp(mode, "chal") == 0) {
        if (mState == sending_challenge) {
            sendLockChallenge(mOpponent.Str, awaiting_play);
        }
    } else if (strcmp(mode, "idle") == 0) {
    } else if (strcmp(mode, "play") == 0) {
        if (mState == sending_challenge) {
            mState = awaiting_play;
            mTimeout = 20.0f;
            LobbyMan::challengeCountdown = 20.0f;
        }
    }
}
#endif

//100%
INCLUDE_ASM("online/lobbyman", sendHostChallenge__8LobbyManPCc);
#ifdef SKIP_ASM
void LobbyMan::sendHostChallenge(const char* name)
{
    char tags[0x100];
    tags[0] = 0;
    cDirtysock_tag_TagFieldSetString(tags, 0x100, "PERS", name);
    cDirtysock_tag_TagFieldSetString(tags, 0x100, "HOST", "1");
    mState = idle;
    sendRequest(sending_challenge, 'chal', tags, LobbyFunctor_onchallengeresponse_invoke, 20.0f);
}
#endif

//100%
INCLUDE_ASM("online/lobbyman", sendGuestChallenge__8LobbyManPCc);
#ifdef SKIP_ASM
void LobbyMan::sendGuestChallenge(const char* name)
{
    char tags[0x100];
    tags[0] = 0;
    cDirtysock_tag_TagFieldSetString(tags, 0x100, "PERS", name);
    cDirtysock_tag_TagFieldSetString(tags, 0x100, "HOST", "0");
    mState = idle;
    sendRequest(awaiting_play, 'chal', tags, LobbyFunctor_onchallengeresponse_invoke, 20.0f);
}
#endif

//100%
INCLUDE_ASM("online/lobbyman", lockChallenge__8LobbyManPCci);
#ifdef SKIP_ASM
void LobbyMan::lockChallenge(const char* name, int ctrlId)
{
    if (mState != disconnected) {
        mCtrlId = ctrlId;
        sendLockChallenge(name, locking_challenge);
    }
}
#endif

//100%
INCLUDE_ASM("online/lobbyman", sendPrivateMessage__8LobbyManPCcT1);
#ifdef SKIP_ASM
void LobbyMan::sendPrivateMessage(const char* recipient, const char* text)
{
    char tags[0x100];
    tags[0] = 0;
    cDirtysock_tag_TagFieldSetString(tags, 0x100, "PRIV", recipient);
    cDirtysock_tag_TagFieldSetString(tags, 0x100, "TEXT", text);
    cDirtysock_tag_TagFieldSetFlags(tags, 0x100, "ATTR", 0x40004000);
    LobbyApi_sendCommand(mpLobbyApi, 'mesg', tags, LobbyFunctor_onmessagesent_invoke, this);
}
#endif

//100%
INCLUDE_ASM("online/lobbyman", onmessagesent__8LobbyManP12LobbyApiMsgT);
#ifdef SKIP_ASM
void LobbyMan::onmessagesent(LobbyApiMsgT* msg)
{
}
#endif

//100%
INCLUDE_ASM("online/lobbyman", sendDecline__8LobbyManPCc);
#ifdef SKIP_ASM
void LobbyMan::sendDecline(const char* playerName)
{
    sendPrivateMessage(playerName, "decline");
}
#endif

//100%
INCLUDE_ASM("online/lobbyman", sendAbortChallenge__8LobbyMan);
#ifdef SKIP_ASM
void LobbyMan::sendAbortChallenge()
{
    sendPrivateMessage(mOpponent.Str, "abortChal");
}
#endif

//100%
INCLUDE_ASM("online/lobbyman", sendLockChallenge__8LobbyManPCci);
#ifdef SKIP_ASM
void LobbyMan::sendLockChallenge(const char* playerName, int newState)
{
    sendPrivateMessage(playerName, "lockChal");
    mState = newState;
    postEvent(kNetEvent_ChallengeLocked);
    mTimeout = 20.0f;
    LobbyMan::challengeCountdown = 21.0f;
}
#endif

//100%
INCLUDE_ASM("online/lobbyman", reportRaceResult__8LobbyManiiiPC11tRiderStatsT4);
#ifdef SKIP_ASM
// Found by peak3project (github.com/peak3project/ssx3).
static inline cGameComm* getGameComm()
{
    return cGameComm_mGameComm;
}

static inline int isSet(int value)
{
    int set = 0;
    if (value != 0) {
        set = 1;
    }
    return set;
}

// A time since the start of the race; 0 stays 0.
static inline int getRaceTime(int time)
{
    int raceTime = 0;
    if (time != 0) {
        raceTime = time - getGameComm()->mRaceStartTime;
    }
    return raceTime;
}

// Both players' games report the race: rider A and its stats are this player's, B the opponent's. In the report, 0
// is the host's and 1 the other's. Retail bug: CHARACTER0 is always this player's character, so the guest reports
// its own for both.
void LobbyMan::reportRaceResult(int sendAuth, int riderA, int riderB, const tRiderStats* statsA,
                                const tRiderStats* statsB)
{
    char tags[0x800];
    if (mState == disconnected) {
        return;
    }
    cBENewRaceInterface* raceInterface = (cBENewRaceInterface*)cBE::getBE()->getInterface(0);
    SSXApp->BE->getInterface(7);
    cGameModeMan* modeMan = SSXApp->GameModeMan;
    int localLost = 0;                  // whose connection broke
    int remoteLost = 0;
    if (getGameComm()->mCommErrorWasSignificant != 0) {
        if (getGameComm()->mPingResult == 0) {
            localLost = 1;
        } else {
            remoteLost = 1;
        }
    }
    int localUnfinished = 0;
    int remoteUnfinished = 0;
    if (getGameComm()->mLocalFinishedRace == 0) {
        localUnfinished = 1;
    }
    if (getGameComm()->mRemoteFinishedRace == 0) {
        remoteUnfinished = 1;
    }
    int rider0;
    char* reporter;
    int quitTime0;
    int lostTime0;
    int didQuit0;
    int finished0;
    const tRiderStats* stats0;
    int cheated0;
    int rider1;
    int character1;
    int quitTime1;
    int lostTime1;
    int finished1;
    int didQuit1;
    const tRiderStats* stats1;
    int cheated1;
    if (cBENetworkInterface_networkOpt.bIsHost != 0) {
        rider0 = riderA;
        reporter = mMatch.mHostName.Str;
        quitTime0 = localUnfinished ? getRaceTime(getGameComm()->mLocalEndTime) : 0;
        lostTime0 = localLost ? getRaceTime(getGameComm()->mLocalEndTime) : 0;
        didQuit0 = 0;
        if (getGameComm()->mLocalDisconnected != 0) {
            didQuit0 = 1;
        }
        finished0 = 0;
        if (getGameComm()->mLocalFinishedRace != 0) {
            finished0 = 1;
        }
        stats0 = statsA;
        cheated0 = getGameComm()->mCheating[0];
        rider1 = riderB;
        character1 = cBENetworkInterface_networkOpt.OpponentCharacterID;
        quitTime1 = remoteUnfinished ? getRaceTime(getGameComm()->mRemoteEndTime) : 0;
        lostTime1 = remoteLost ? getRaceTime(getGameComm()->mRemoteEndTime) : 0;
        didQuit1 = 0;
        if (getGameComm()->mRemoteDisconnected != 0) {
            didQuit1 = 1;
        }
        stats1 = statsB;
        cheated1 = getGameComm()->mCheating[1];
        finished1 = 0;
        if (getGameComm()->mRemoteFinishedRace != 0) {
            finished1 = 1;
        }
    } else {
        rider0 = riderB;
        reporter = mMatch.mOppoName.Str;
        quitTime0 = remoteUnfinished ? getRaceTime(getGameComm()->mRemoteEndTime) : 0;
        lostTime0 = remoteLost ? getRaceTime(getGameComm()->mRemoteEndTime) : 0;
        didQuit0 = 0;
        if (getGameComm()->mRemoteDisconnected != 0) {
            didQuit0 = 1;
        }
        finished0 = 0;
        if (getGameComm()->mRemoteFinishedRace != 0) {
            finished0 = 1;
        }
        stats0 = statsB;
        cheated0 = getGameComm()->mCheating[1];
        rider1 = riderA;
        character1 = cBENetworkInterface_networkOpt.MyCharacterID;
        quitTime1 = localUnfinished ? getRaceTime(getGameComm()->mLocalEndTime) : 0;
        lostTime1 = localLost ? getRaceTime(getGameComm()->mLocalEndTime) : 0;
        didQuit1 = 0;
        if (getGameComm()->mLocalDisconnected != 0) {
            didQuit1 = 1;
        }
        stats1 = statsA;
        cheated1 = getGameComm()->mCheating[0];
        finished1 = 0;
        if (getGameComm()->mLocalFinishedRace != 0) {
            finished1 = 1;
        }
    }
    tags[0] = 0;
    cDirtysock_tag_TagFieldSetEpoch(tags, 0x800, "WHEN", mWhen);
    cDirtysock_tag_TagFieldSetString(tags, 0x800, "REPT", reporter);
    if (sendAuth != 0) {
        cDirtysock_tag_TagFieldSetString(tags, 0x800, "AUTH", mAuth.Str);
    }
    cDirtysock_tag_TagFieldSetNumber(tags, 0x800, "COMMERR", getGameComm()->mCommError);
    cDirtysock_tag_TagFieldSetNumber(tags, 0x800, "SCOMERR", getGameComm()->mCommErrorWasSignificant);
    cDirtysock_tag_TagFieldSetNumber(tags, 0x800, "PINGRSLT", getGameComm()->mPingResult);
    cDirtysock_tag_TagFieldSetNumber(tags, 0x800, "STALLCNT", getGameComm()->mStallCount);
    cDirtysock_tag_TagFieldSetNumber(tags, 0x800, "CERRSTAT", getGameComm()->mStateOnCommError);
    cDirtysock_tag_TagFieldSetNumber(tags, 0x800, "CERRFLGS", (int)getGameComm()->mFlagsOnCommError);
    cDirtysock_tag_TagFieldSetNumber(tags, 0x800, "DIDQUIT0", didQuit0);
    cDirtysock_tag_TagFieldSetNumber(tags, 0x800, "DIDQUIT1", didQuit1);
    cDirtysock_tag_TagFieldSetNumber(tags, 0x800, "FINISH0", finished0);
    cDirtysock_tag_TagFieldSetNumber(tags, 0x800, "FINISH1", finished1);
    cDirtysock_tag_TagFieldSetNumber(tags, 0x800, "DNF0", isSet(cGameModeMan::bDidNotFinish[rider0]));
    cDirtysock_tag_TagFieldSetNumber(tags, 0x800, "DNF1", isSet(cGameModeMan::bDidNotFinish[rider1]));
    cDirtysock_tag_TagFieldSetNumber(tags, 0x800, "RSLTSLCK", isSet(modeMan->bAreResultsLocked));
    int locationId = raceInterface->getLocationID();
    cDirtysock_tag_TagFieldSetNumber(tags, 0x800, "RACETRA0", locationId);
    int event = cBENewRaceInterface_newRace.cGameEvent;
    if (locationId >= kLOCATION_ABC1 && locationId <= kLOCATION_EBC3) {
        if (event == kGAMEEVENT_RIVALTIME) {
            event = 0;
        } else {
            event = 1;
        }
    }
    cDirtysock_tag_TagFieldSetNumber(tags, 0x800, "RACEEVE0", event);
    cDirtysock_tag_TagFieldSetNumber(tags, 0x800, "DESYNC", getGameComm()->mDesync);
    cDirtysock_tag_TagFieldSetString(tags, 0x800, "NAME0", mMatch.mHostName.Str);
    cDirtysock_tag_TagFieldSetNumber(tags, 0x800, "QUIT0", quitTime0);
    cDirtysock_tag_TagFieldSetNumber(tags, 0x800, "CHEAT0", cheated0);
    cDirtysock_tag_TagFieldSetNumber(tags, 0x800, "DISC0", lostTime0);
    cDirtysock_tag_TagFieldSetNumber(tags, 0x800, "CHARACTER0", cBENetworkInterface_networkOpt.MyCharacterID);
    if (event == 0) {
        cDirtysock_tag_TagFieldSetNumber(tags, 0x800, "RACETIM0", cGameModeMan::uiFinalScores[rider0]);
    } else {
        cDirtysock_tag_TagFieldSetNumber(tags, 0x800, "SCORE0", cGameModeMan::uiFinalScores[rider0]);
    }
    cDirtysock_tag_TagFieldSetNumber(tags, 0x800, "SPINDEG0", stats0->SpinDegs);
    cDirtysock_tag_TagFieldSetNumber(tags, 0x800, "FLIPDEG0", stats0->FlipDegs);
    cDirtysock_tag_TagFieldSetNumber(tags, 0x800, "NUMGRAB0", stats0->NumGrabs);
    cDirtysock_tag_TagFieldSetNumber(tags, 0x800, "NUMRAIL0", stats0->NumRails);
    cDirtysock_tag_TagFieldSetNumber(tags, 0x800, "NUMTLAN0", stats0->NumTricksLanded);
    cDirtysock_tag_TagFieldSetNumber(tags, 0x800, "NUMUTRI0", stats0->NumUberTricks);
    cDirtysock_tag_TagFieldSetNumber(tags, 0x800, "NUMRESE0", stats0->NumResets);
    cDirtysock_tag_TagFieldSetNumber(tags, 0x800, "NUMWIPE0", stats0->NumWipeouts);
    cDirtysock_tag_TagFieldSetNumber(tags, 0x800, "NUMFRAG0", stats0->NumFrags);
    cDirtysock_tag_TagFieldSetNumber(tags, 0x800, "NUMDEAD0", stats0->NumDeaths);
    cDirtysock_tag_TagFieldSetNumber(tags, 0x800, "NUMPLAY0", stats0->NumMultipliers);
    cDirtysock_tag_TagFieldSetNumber(tags, 0x800, "NUMCCHL0", stats0->NumComboChainLinks);
    cDirtysock_tag_TagFieldSetNumber(tags, 0x800, "NUMPLAB0", stats0->NumPerfectLandingBonus);
    cDirtysock_tag_TagFieldSetNumber(tags, 0x800, "NUMSLAB0", stats0->NumLastSecondLandingBonus);
    cDirtysock_tag_TagFieldSetNumber(tags, 0x800, "AIRTIME0", fptoui(stats0->AirTime));
    cDirtysock_tag_TagFieldSetNumber(tags, 0x800, "GRABTIM0", fptoui(stats0->GrabTime));
    cDirtysock_tag_TagFieldSetNumber(tags, 0x800, "RAILDIS0", fptoui(stats0->RailDist));
    cDirtysock_tag_TagFieldSetNumber(tags, 0x800, "BAIRTIM0", fptoui(stats0->BiggestAirTime));
    cDirtysock_tag_TagFieldSetNumber(tags, 0x800, "BGRABTI0", fptoui(stats0->BiggestGrabTime));
    cDirtysock_tag_TagFieldSetNumber(tags, 0x800, "BRAILDI0", fptoui(stats0->BiggestRailDist));
    cDirtysock_tag_TagFieldSetNumber(tags, 0x800, "MAXSPEE0", fptoui(stats0->MaxSpeedCPS));
    cDirtysock_tag_TagFieldSetNumber(tags, 0x800, "MAXAVSP0", fptoui(stats0->MaxAvgSpeedCPS));
    cDirtysock_tag_TagFieldSetNumber(tags, 0x800, "SUMSPEE0", fptoui(stats0->SumSpeedCPS));
    cDirtysock_tag_TagFieldSetNumber(tags, 0x800, "SUMTICK0", fptoui(stats0->SumTick));
    cDirtysock_tag_TagFieldSetNumber(tags, 0x800, "TRICKL10", stats0->TricksAtLevel[0]);
    cDirtysock_tag_TagFieldSetNumber(tags, 0x800, "TRICKL20", stats0->TricksAtLevel[1]);
    cDirtysock_tag_TagFieldSetNumber(tags, 0x800, "TRICKL30", stats0->TricksAtLevel[2]);
    cDirtysock_tag_TagFieldSetNumber(tags, 0x800, "TRICKL40", stats0->TricksAtLevel[3]);
    cDirtysock_tag_TagFieldSetNumber(tags, 0x800, "TRICKL50", stats0->TricksAtLevel[4]);
    cDirtysock_tag_TagFieldSetNumber(tags, 0x800, "TRICKL60", stats0->TricksAtLevel[5]);
    cDirtysock_tag_TagFieldSetNumber(tags, 0x800, "BESTRPO0", stats0->BestTrickPoints);
    cDirtysock_tag_TagFieldSetNumber(tags, 0x800, "POINTS0", stats0->TotalPoints);
    cDirtysock_tag_TagFieldSetNumber(tags, 0x800, "PLOSTWI0", stats0->TotalPointsLostToWipeouts);
    cDirtysock_tag_TagFieldSetNumber(tags, 0x800, "PLOSTRE0", stats0->TotalPointsLostToResets);
    cDirtysock_tag_TagFieldSetNumber(tags, 0x800, "CHARACTER1", character1);
    if (event == 0) {
        cDirtysock_tag_TagFieldSetNumber(tags, 0x800, "RACETIM1", cGameModeMan::uiFinalScores[rider1]);
    } else {
        cDirtysock_tag_TagFieldSetNumber(tags, 0x800, "SCORE1", cGameModeMan::uiFinalScores[rider1]);
    }
    cDirtysock_tag_TagFieldSetString(tags, 0x800, "NAME1", mMatch.mOppoName.Str);
    cDirtysock_tag_TagFieldSetNumber(tags, 0x800, "QUIT1", quitTime1);
    cDirtysock_tag_TagFieldSetNumber(tags, 0x800, "CHEAT1", cheated1);
    cDirtysock_tag_TagFieldSetNumber(tags, 0x800, "DISC1", lostTime1);
    cDirtysock_tag_TagFieldSetNumber(tags, 0x800, "SPINDEG1", stats1->SpinDegs);
    cDirtysock_tag_TagFieldSetNumber(tags, 0x800, "FLIPDEG1", stats1->FlipDegs);
    cDirtysock_tag_TagFieldSetNumber(tags, 0x800, "NUMGRAB1", stats1->NumGrabs);
    cDirtysock_tag_TagFieldSetNumber(tags, 0x800, "NUMRAIL1", stats1->NumRails);
    cDirtysock_tag_TagFieldSetNumber(tags, 0x800, "NUMTLAN1", stats1->NumTricksLanded);
    cDirtysock_tag_TagFieldSetNumber(tags, 0x800, "NUMUTRI1", stats1->NumUberTricks);
    cDirtysock_tag_TagFieldSetNumber(tags, 0x800, "NUMRESE1", stats1->NumResets);
    cDirtysock_tag_TagFieldSetNumber(tags, 0x800, "NUMWIPE1", stats1->NumWipeouts);
    cDirtysock_tag_TagFieldSetNumber(tags, 0x800, "NUMFRAG1", stats1->NumFrags);
    cDirtysock_tag_TagFieldSetNumber(tags, 0x800, "NUMDEAD1", stats1->NumDeaths);
    cDirtysock_tag_TagFieldSetNumber(tags, 0x800, "NUMPLAY1", stats1->NumMultipliers);
    cDirtysock_tag_TagFieldSetNumber(tags, 0x800, "NUMCCHL1", stats1->NumComboChainLinks);
    cDirtysock_tag_TagFieldSetNumber(tags, 0x800, "NUMPLAB1", stats1->NumPerfectLandingBonus);
    cDirtysock_tag_TagFieldSetNumber(tags, 0x800, "NUMSLAB1", stats1->NumLastSecondLandingBonus);
    cDirtysock_tag_TagFieldSetNumber(tags, 0x800, "AIRTIME1", fptoui(stats1->AirTime));
    cDirtysock_tag_TagFieldSetNumber(tags, 0x800, "GRABTIM1", fptoui(stats1->GrabTime));
    cDirtysock_tag_TagFieldSetNumber(tags, 0x800, "RAILDIS1", fptoui(stats1->RailDist));
    cDirtysock_tag_TagFieldSetNumber(tags, 0x800, "BAIRTIM1", fptoui(stats1->BiggestAirTime));
    cDirtysock_tag_TagFieldSetNumber(tags, 0x800, "BGRABTI1", fptoui(stats1->BiggestGrabTime));
    cDirtysock_tag_TagFieldSetNumber(tags, 0x800, "BRAILDI1", fptoui(stats1->BiggestRailDist));
    cDirtysock_tag_TagFieldSetNumber(tags, 0x800, "MAXSPEE1", fptoui(stats1->MaxSpeedCPS));
    cDirtysock_tag_TagFieldSetNumber(tags, 0x800, "MAXAVSP1", fptoui(stats1->MaxAvgSpeedCPS));
    cDirtysock_tag_TagFieldSetNumber(tags, 0x800, "SUMSPEE1", fptoui(stats1->SumSpeedCPS));
    cDirtysock_tag_TagFieldSetNumber(tags, 0x800, "SUMTICK1", fptoui(stats1->SumTick));
    cDirtysock_tag_TagFieldSetNumber(tags, 0x800, "TRICKL11", stats1->TricksAtLevel[0]);
    cDirtysock_tag_TagFieldSetNumber(tags, 0x800, "TRICKL21", stats1->TricksAtLevel[1]);
    cDirtysock_tag_TagFieldSetNumber(tags, 0x800, "TRICKL31", stats1->TricksAtLevel[2]);
    cDirtysock_tag_TagFieldSetNumber(tags, 0x800, "TRICKL41", stats1->TricksAtLevel[3]);
    cDirtysock_tag_TagFieldSetNumber(tags, 0x800, "TRICKL51", stats1->TricksAtLevel[4]);
    cDirtysock_tag_TagFieldSetNumber(tags, 0x800, "TRICKL61", stats1->TricksAtLevel[5]);
    cDirtysock_tag_TagFieldSetNumber(tags, 0x800, "BESTRPO1", stats1->BestTrickPoints);
    cDirtysock_tag_TagFieldSetNumber(tags, 0x800, "POINTS1", stats1->TotalPoints);
    cDirtysock_tag_TagFieldSetNumber(tags, 0x800, "PLOSTWI1", stats1->TotalPointsLostToWipeouts);
    cDirtysock_tag_TagFieldSetNumber(tags, 0x800, "PLOSTRE1", stats1->TotalPointsLostToResets);
    sendRequest(mState, 'rank', tags, LobbyFunctor_onresultsreportresponse_invoke, 20.0f);
    postEvent(kNetEvent_ReportingResults);
}
#endif

//100%
INCLUDE_ASM("online/lobbyman", onresultsreportresponse__8LobbyManP12LobbyApiMsgT);
#ifdef SKIP_ASM
// The server refuses the results of an unranked game with 'rank': no error then.
void LobbyMan::onresultsreportresponse(LobbyApiMsgT* msg)
{
    SSXApp->BE->getInterface(7);
    if (msg->mStatus == 0
        || (msg->mStatus == kLobbyErr_rank && cBENetworkInterface_networkOpt.bIsRankedGame == 0)) {
        postEvent(kNetEvent_ResultsReported);
    } else {
        int error = msg->mStatus;
        mEventList.push_back(new ("NetEvent", 0x20000000, 0) online_ErrorEvent(error));
        postEvent(kNetEvent_ResultsReported);
    }
}
#endif

//100%
INCLUDE_ASM("online/lobbyman", getErrorText__8LobbyManUi);
#ifdef SKIP_ASM
cBXString LobbyMan::getErrorText(unsigned int code)
{
    switch (code) {
    case kLobbyErr_dupl:
        return cBXString("Duplicate");
    case kLobbyErr_time:
        return cBXString("Timeout");
    default: {
        cBXString text;
        cBXString_printf(&text, "Unknown Error Code %08x '%c%c%c%c'\n", code, code >> 24, (code >> 16) & 0xFF,
                         (code >> 8) & 0xFF, code & 0xFF);
        return text;
    }
    }
}
#endif

//100%
INCLUDE_ASM("online/lobbyman", resetNewAccount__8LobbyMan);
#ifdef SKIP_ASM
void LobbyMan::resetNewAccount()
{
    mNewAccount.mName.Reset();
    mNewAccount.mPassword.Reset();
    mNewAccount.mConfirmPassword.Reset();
    mNewAccount.mMail.Reset();
    mNewAccount.mParentMail.Reset();
    mNewAccount.mSpam[0] = 1;
    mNewAccount.mSpam[1] = 1;
    mNewAccount.mBornMonth = 1;
    mNewAccount.mGender = 0;
    mNewAccount.mBornDay = 1;
    mNewAccount.mBornYear = 1985;
    mNewAccount.mLegalAccepted = 0;
}
#endif

//100%
INCLUDE_ASM("online/lobbyman", createInstance__8BuddyMan);
#ifdef SKIP_ASM
inline BuddyMan::BuddyMan()
    : miPort(-1), miMsgTimeout(24 * 60 * 60)
{
    mpBuddyApi = 0;
    mpRoster = 0;
    miError = 0;
    mState = 0;
    mbDisconnected = 0;
    mbLoggedIn = 0;
    unk_0E4 = 0;
    mbRosterDone = 0;
}

void BuddyMan::createInstance()
{
    int unused[8];                      // gives retail's stack frame
    BuddyMan_mBuddyMan = new ("BuddyMan", 0x20000000, 0) BuddyMan;
}
#endif

//100%
INCLUDE_ASM("online/lobbyman", destroyInstance__8BuddyMan);
#ifdef SKIP_ASM
void BuddyMan::destroyInstance()
{
    if (BuddyMan_mBuddyMan != 0) {
        BuddyMan_mBuddyMan->clearConnectSettings();
        BuddyMan_mBuddyMan->deleteMessages();
        BuddyMan_mBuddyMan->disconnect();
        delete BuddyMan_mBuddyMan;
        BuddyMan_mBuddyMan = 0;
    }
}
#endif

//100%
INCLUDE_ASM("online/lobbyman", clearConnectSettings__8BuddyMan);
#ifdef SKIP_ASM
void BuddyMan::clearConnectSettings()
{
    mServerName[0] = 0;
    miPort = -1;
    mUserName[0] = 0;
    mPassword[0] = 0;
}
#endif

//100%
INCLUDE_ASM("online/lobbyman", deleteMessages__8BuddyMan);
#ifdef SKIP_ASM
void BuddyMan::deleteMessages()
{
    while (mMessages.begin() != mMessages.end()) {
        cPrivateMessage* message = mMessages.back();
        mMessages.pop_back();
        delete message;
    }
}
#endif

//100%
INCLUDE_ASM("online/lobbyman", addMessageSendersToRoster__8BuddyMan);
#ifdef SKIP_ASM
// Messages can come before the roster: once it is there, their senders go into it.
void BuddyMan::addMessageSendersToRoster()
{
    for (int i = 0; i < getBuddyMan()->getNumMessages(); i++) {
        cPrivateMessage* message = getBuddyMan()->getMessage(i);
        if (getBuddyMan()->findRosterEntry(message->mSender.Str) < 0) {
            eBuddyRosterError error;
            getBuddyMan()->moveToRosterList(message->mSender.Str, kBuddyList_Temp, &error);
        }
    }
}
#endif

//100%
INCLUDE_ASM("online/lobbyman", connect__8BuddyManPCciT1N21);
#ifdef SKIP_ASM
void BuddyMan::connect(const char* serverName, int port, const char* userName, const char* password,
                       const char* resource)
{
    if (mpBuddyApi == 0) {
        createBuddyApi(resource);
        BuddyApi_configure(mpBuddyApi, resource, 'ssx3', lobbyman_getLanguageCode(), 0);
    }
    strcpy(mServerName, serverName);
    miPort = port;
    strcpy(mUserName, userName);
    strcpy(mPassword, password);
    miError = 0;
    mfTimeout = 30.0f;
    mState = 1;
    mbDisconnected = 0;
    mbLoggedIn = 0;

    cBXString login;
    login = userName;
    login.Concat(":");
    login.Concat(password);
    cBXString path;
    path = "/cso/";
    path.Concat(resource);
    mResource = resource;
    BuddyApi_connect(mpBuddyApi, serverName, port, 30, login.Str, path.Str, BuddyFunctor_onconnect_invoke, this);
}
#endif

//100%
INCLUDE_ASM("online/lobbyman", reconnect__8BuddyMan);
#ifdef SKIP_ASM
void BuddyMan::reconnect()
{
    int port = miPort;
    if (port >= 0) {
        bool idle = !*(bool*)&mState;       // retail reads the state's low byte
        if (idle) {
            connect(mServerName, port, mUserName, mPassword, mResource.Str);
        }
    }
}
#endif

//100%
INCLUDE_ASM("online/lobbyman", disconnect__8BuddyMan);
#ifdef SKIP_ASM
void BuddyMan::disconnect()
{
    setPresence(0, kPresence_Offline, 0, 0, 0);
    destroyBuddyApi();
    mState = 0;
    miError = 0;
    mbDisconnected = 0;
    mbLoggedIn = 0;
    mbRosterDone = 0;
}
#endif

//100%
INCLUDE_ASM("online/lobbyman", BuddyMan_isLoggedIn);
#ifdef SKIP_ASM
// The method isLoggedIn, found by peak3project (github.com/peak3project/ssx3). It is a C function here because retail
// computes the flag in 64 bits, which a method returning int doesn't; the host returns the int that the callers read.
#ifdef HOST
typedef int tLoggedInFlag;
#else
typedef int64_t tLoggedInFlag;
#endif /* HOST */
extern "C" tLoggedInFlag buddyMan_isLoggedIn(BuddyMan* self) __asm__("BuddyMan_isLoggedIn");
extern "C" tLoggedInFlag buddyMan_isLoggedIn(BuddyMan* self)
{
    return self->mpBuddyApi != 0 && (self->mState ^ 1) != 0 && self->mbLoggedIn != 0;
}
#endif

//100%
INCLUDE_ASM("online/lobbyman", update__8BuddyMan);
#ifdef SKIP_ASM
void BuddyMan::update()
{
    BuddyApiRefT* buddyApi = mpBuddyApi;
    if (buddyApi != 0) {
        BuddyApi_update(buddyApi);
        if (mbDisconnected != 0) {
            disconnect();
            mbDisconnected = 0;
        }
    }
}
#endif

//100%
INCLUDE_ASM("online/lobbyman", func_002614E0);
#ifdef SKIP_ASM
// Empty in retail; nothing found that calls it.
extern "C" void func_002614E0()
{
}
#endif

//100%
INCLUDE_ASM("online/lobbyman", createBuddyApi__8BuddyManPCc);
#ifdef SKIP_ASM
void BuddyMan::createBuddyApi(const char* resourceName)
{
    BuddyApiRefT* buddyApi = (BuddyApiRefT*)BuddyApi_create(resourceName, "2003-10-20");
    mpBuddyApi = buddyApi;
    BuddyApi_setReceiveCallback(buddyApi, BuddyFunctor_onReceiveMessage_invoke, this);
}
#endif

//100%
INCLUDE_ASM("online/lobbyman", destroyBuddyApi__8BuddyMan);
#ifdef SKIP_ASM
void BuddyMan::destroyBuddyApi()
{
    if (mpBuddyApi != 0) {
        while (mChallengers.begin() != mChallengers.end()) {
            cChallenger* challenger = mChallengers.back();
            LobbyMan_mLobbyMan->sendDecline(challenger->mName.Str);
            mChallengers.pop_back();
            delete challenger;
        }
        BuddyApi_freeRoster(mpBuddyApi);
        BuddyApi_destroy(mpBuddyApi);
        mpBuddyApi = 0;
        mpRoster = 0;
    }
}
#endif

//100%
INCLUDE_ASM("online/lobbyman", onconnect__8BuddyManP12BuddyApiMsgT);
#ifdef SKIP_ASM
void BuddyMan::onconnect(BuddyApiMsgT* msg)
{
    switch (msg->mKind) {
    case kBuddyMsg_conn: {
        int state = msg->unk_04;
        if (state == 2) {               // no such server
            mbDisconnected = 1;
            if (miError == 0) {
                miError = 1;
            }
        } else if (state == 6) {        // dropped
            mbRosterDone = 0;
            mbDisconnected = 1;
            if (miError == 0) {
                miError = 1;
            }
        } else if (state == 4) {
            mbDisconnected = 1;
            if (miError == 0) {
                miError = 1;
            }
        } else if (state == 3) {        // timed out
            mbDisconnected = 1;
            if (miError == 0) {
                miError = 1;
            }
        }
        break;
    }
    case kBuddyMsg_auth:
        if (msg->unk_08 == 0) {
            mpRoster = BuddyApi_requestRoster(mpBuddyApi, BuddyFunctor_onrosterupdate_invoke, this);
            SortList_setSort(mpRoster, 0, 0, (void*)lobbyman_compareRosterNames);
            setPresence(1, kPresence_Online, 0, 0, 0);
            mState = 0;
            mbLoggedIn = 1;
        } else {
            LobbyMan_mLobbyMan->postEvent(kNetEvent_BuddyConnect);
            int error = msg->unk_08;
            mbDisconnected = 1;
            miError = error;
        }
        break;
    }
}
#endif

//100%
INCLUDE_ASM("online/lobbyman", onrosterupdate__8BuddyManP12BuddyApiMsgT);
#ifdef SKIP_ASM
// FAKEMATCH: `type` pinned to the register retail has it in; a plain postEvent() gives 99.43%, the same behaviour.
void BuddyMan::onrosterupdate(BuddyApiMsgT* msg)
{
    if (msg->mKind == 'endr' && mbRosterDone == 0) {
        addMessageSendersToRoster();
        register int type FM_REG("$17") = kNetEvent_BuddyRosterDone;
        mbRosterDone = 1;
        LobbyMan_mLobbyMan->postEvent(type);
    } else {
        LobbyMan_mLobbyMan->postEvent(kNetEvent_BuddyRosterUpdate);
    }
}
#endif

//100%
INCLUDE_ASM("online/lobbyman", onBuddyAdd__8BuddyManP12BuddyApiMsgT);
#ifdef SKIP_ASM
void BuddyMan::onBuddyAdd(BuddyApiMsgT* msg)
{
    LobbyMan_mLobbyMan->postEvent(kNetEvent_BuddyAdd);
}
#endif

//100%
INCLUDE_ASM("online/lobbyman", onBuddyDelete__8BuddyManP12BuddyApiMsgT);
#ifdef SKIP_ASM
void BuddyMan::onBuddyDelete(BuddyApiMsgT* msg)
{
    LobbyMan_mLobbyMan->postEvent(kNetEvent_BuddyDelete);
}
#endif

//100%
INCLUDE_ASM("online/lobbyman", onBuddySend__8BuddyManP12BuddyApiMsgT);
#ifdef SKIP_ASM
void BuddyMan::onBuddySend(BuddyApiMsgT* msg)
{
}
#endif

//100%
INCLUDE_ASM("online/lobbyman", onReceiveMessage__8BuddyManP12BuddyApiMsgT);
#ifdef SKIP_ASM
static inline void removeFirstMessageFrom(BuddyMan* buddyMan, const char* name)
{
    for (unsigned int i = 0; i < buddyMan->mMessages.size(); i++) {
        cPrivateMessage* message = buddyMan->getMessage(i);
        if (message != 0 && strcmp(message->mSender.Str, name) == 0) {
            buddyMan->removeMessageAt(i);
            return;
        }
    }
}

// Found by candidtheartist (github.com/candidtheartist/ssx3). Of the 31st message of a sender on, the oldest goes.
void BuddyMan::onReceiveMessage(BuddyApiMsgT* msg)
{
    char body[0x800];
    char text[2256];
    char name[0x40];
    char date[0x40];
    char type[0x10];
    int year, month, day, hour, minute, second;

    cDirtysock_tag_TagFieldGetString(cDirtysock_tag_TagFieldFind(msg->mpTagText, "TYPE"), type, 2, "Not Present");
    cDirtysock_tag_TagFieldGetString(cDirtysock_tag_TagFieldFind(msg->mpTagText, "USER"), name, 0x40, "Not Present");
    if (isBlockedByName(name)) {
        return;
    }
    cDirtysock_tag_TagFieldGetString(cDirtysock_tag_TagFieldFind(msg->mpTagText, "SUBJ"), text, 2255, " ");
    cDirtysock_tag_TagFieldGetUnk(cDirtysock_tag_TagFieldFind(msg->mpTagText, "BODY"), body, 0x800, "Not Present");
    strcat(text, body);
    cDirtysock_tag_TagFieldGetDateTime(cDirtysock_tag_TagFieldFind(msg->mpTagText, "TIME"), &year, &month, &day,
                                       &hour, &minute, &second, 0);
    sprintf(date, "%02d/%02d/%02d, %02d:%02d GMT", month, day, year, hour, minute);
    storeMessage(name, text, date);
    if (countMessagesFromName(name) >= 31) {
        removeFirstMessageFrom(this, name);
    }
    LobbyMan_mLobbyMan->postEvent(kNetEvent_MessageReceived);
}
#endif

//100%
INCLUDE_ASM("online/lobbyman", storeMessage__8BuddyManPCcN21);
#ifdef SKIP_ASM
void BuddyMan::storeMessage(const char* name, const char* text, const char* date)
{
    if (isBuddyByName(name) == 0 && isBlockedByName(name) == 0 && isTempEntryByName(name) == 0) {
        eBuddyRosterError error;
        addRosterEntry(name, kBuddyList_Temp, &error, 0);
        if (error == kBuddyRosterTempFull) {
            for (int i = 0; i < getNumRosterEntries(); i++) {
                if (isTempEntry(i)) {
                    removeTempEntry(i);
                    break;
                }
            }
            addRosterEntry(name, kBuddyList_Temp, &error, 0);
            LobbyMan_mLobbyMan->postEvent(kNetEvent_BuddyTempReplaced);
        }
    }
    mMessages.push_back(new ("cPrivateMessage", 0x20000000, 0) cPrivateMessage(name, text, date));
}
#endif

//100%
INCLUDE_ASM("online/lobbyman", moveToRosterList__8BuddyManPCc16eBuddyRosterListP17eBuddyRosterError);
#ifdef SKIP_ASM
// Moves a player to one of the lists: off the roster, then on it again with the other flag. A challenge from a
// player who was blocked or became a stranger is declined.
void BuddyMan::moveToRosterList(const char* name, eBuddyRosterList list, eBuddyRosterError* error)
{
#ifdef HOST
    tBuddyRosterEntry* entry = BuddyApi_findRosterEntry(mpBuddyApi, name);
#else
    tBuddyRosterEntry* entry = BuddyApi_findRosterEntry(mpBuddyApi);    // the name is still in $a1
#endif /* HOST */
    if (entry == 0) {
        addRosterEntry(name, list, error, 0);
        if (*error == kBuddyRosterOk) {
            *error = kBuddyRosterOk;
        }
        return;
    }
    int oldFlags = entry->mFlags;
    BuddyApi_removeUser(mpBuddyApi, entry, BuddyFunctor_onBuddyDelete_invoke, this, 600);
    int decline = hasChallengeFrom(name);
    switch (list) {
    case kBuddyList_Buddies:
        if (!(oldFlags & kRosterFlag_Buddy)) {
            addRosterEntry(name, kBuddyList_Buddies, error, entry);
            if (*error != kBuddyRosterOk) {
                if (oldFlags & kRosterFlag_Temp) {
                    eBuddyRosterError unused;
                    addRosterEntry(name, kBuddyList_Temp, &unused, entry);
                }
                return;
            }
            if (oldFlags & kRosterFlag_Temp) {
                decline = 0;
            }
        }
        break;
    case kBuddyList_Blocked:
        if (oldFlags & kRosterFlag_Blocked) {
            goto toTemp;
        }
        addRosterEntry(name, kBuddyList_Blocked, error, entry);
        if (*error != kBuddyRosterOk) {
            if (decline) {
                declineChallenge(name);
            }
            return;
        }
        break;
    case kBuddyList_Temp:
        if (!(oldFlags & kRosterFlag_Temp)) {
        toTemp:
            addRosterEntry(name, kBuddyList_Temp, error, entry);
            if (*error != kBuddyRosterOk) {
                return;
            }
        }
        break;
    }
    if (decline) {
        declineChallenge(name);
    }
    *error = kBuddyRosterOk;
}
#endif

//100%
INCLUDE_ASM("online/lobbyman", addRosterEntry__8BuddyManPCc16eBuddyRosterListP17eBuddyRosterErrorP17tBuddyRosterEntry);
#ifdef SKIP_ASM
// Asks the server for a new entry. `old` is the player's entry until now: its place on its list counts as free. The
// flags are added to whatever is on the stack (retail bug), so an entry can start with more of them.
int BuddyMan::addRosterEntry(const char* name, eBuddyRosterList list, eBuddyRosterError* error, tBuddyRosterEntry* old)
{
    tBuddyRosterEntry entry;
    if (strcasecmp(LobbyMan_mLobbyMan->mPersona.Str, name) == 0) {
        *error = kBuddyRosterSelf;
        return 0;
    }
    int newNonTemp = 0;
    int newTemp = 0;
    if (old == 0) {
        newNonTemp = 1;
        newTemp = 1;
    } else if (old->mFlags & kRosterFlag_Temp) {
        newNonTemp = 1;
    } else {
        newTemp = 1;
    }
    strcpy(entry.mName, name);
    strcpy(entry.mProduct, mResource.Str);
    entry.mGroup[0] = 0;
    switch (list) {
    case kBuddyList_Buddies:
        if (countNonTempEntries() + newNonTemp >= 41) {
            *error = kBuddyRosterFull;
            return 0;
        }
        entry.mFlags |= kRosterFlag_Buddy;
        break;
    case kBuddyList_Blocked:
        if (countNonTempEntries() + newNonTemp >= 41) {
            *error = kBuddyRosterFull;
            return 0;
        }
        entry.mFlags |= kRosterFlag_Blocked;
        break;
    case kBuddyList_Temp:
        if (countTempEntries() + newTemp >= 11) {
            *error = kBuddyRosterTempFull;
            return 0;
        }
        entry.mFlags |= kRosterFlag_Temp;
        entry.mFlags |= kRosterFlag_WatchPresence;
        break;
    }
    *error = kBuddyRosterOk;
    return BuddyApi_addUser(mpBuddyApi, &entry, BuddyFunctor_onBuddyAdd_invoke, this, 600);
}
#endif

//100%
INCLUDE_ASM("online/lobbyman", countNonTempEntries__8BuddyMan);
#ifdef SKIP_ASM
int BuddyMan::countNonTempEntries()
{
    int count = 0;
    for (int i = 0; i < getNumRosterEntries(); i++) {
        if (isTempEntry(i) == 0) {
            count++;
        }
    }
    return count;
}
#endif

//100%
INCLUDE_ASM("online/lobbyman", countTempEntries__8BuddyMan);
#ifdef SKIP_ASM
int BuddyMan::countTempEntries()
{
    int count = 0;
    for (int i = 0; i < getNumRosterEntries(); i++) {
        if (isTempEntry(i) != 0) {
            count++;
        }
    }
    return count;
}
#endif

//100%
INCLUDE_ASM("online/lobbyman", isBuddyByName__8BuddyManPCc);
#ifdef SKIP_ASM
int BuddyMan::isBuddyByName(const char* name)
{
    return isBuddy(findRosterEntry(name));
}
#endif

//100%
INCLUDE_ASM("online/lobbyman", isBuddy__8BuddyMani);
#ifdef SKIP_ASM
bool BuddyMan::isBuddy(int rosterIndex)
{
    return getBuddyEntry(rosterIndex) != 0;
}
#endif

//100%
INCLUDE_ASM("online/lobbyman", isBlockedByName__8BuddyManPCc);
#ifdef SKIP_ASM
int BuddyMan::isBlockedByName(const char* name)
{
    return isBlocked(findRosterEntry(name));
}
#endif

//100%
INCLUDE_ASM("online/lobbyman", isBlocked__8BuddyMani);
#ifdef SKIP_ASM
bool BuddyMan::isBlocked(int rosterIndex)
{
    return getBlockedEntry(rosterIndex) != 0;
}
#endif

//100%
INCLUDE_ASM("online/lobbyman", isTempEntry__8BuddyMani);
#ifdef SKIP_ASM
int BuddyMan::isTempEntry(int rosterIndex)
{
    tBuddyRosterEntry* entry = getRosterEntry(rosterIndex);
    if (entry != 0) {
        return (entry->mFlags & kRosterFlag_Temp) != 0;
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("online/lobbyman", isTempEntryByName__8BuddyManPCc);
#ifdef SKIP_ASM
int BuddyMan::isTempEntryByName(const char* name)
{
    return isTempEntry(findRosterEntry(name));
}
#endif

//100%
INCLUDE_ASM("online/lobbyman", findRosterEntry__8BuddyManPCc);
#ifdef SKIP_ASM
int BuddyMan::findRosterEntry(const char* name)
{
    int i;
    int count = getNumRosterEntries();
    for (i = 0; i < count; i++) {
        tBuddyRosterEntry* entry = getRosterEntry(i);
        if (entry != 0 && strcmp(entry->mName, name) == 0) {
            return i;
        }
    }
    return -1;
}
#endif

//100%
INCLUDE_ASM("online/lobbyman", findRosterEntryNoCase__8BuddyManP9cBXString);
#ifdef SKIP_ASM
int BuddyMan::findRosterEntryNoCase(cBXString* name)
{
    int i;
    int count;
    if (name == 0) {
        return -1;
    }
    count = getNumRosterEntries();
    for (i = 0; i < count; i++) {
        tBuddyRosterEntry* entry = getRosterEntry(i);
        if (entry != 0 && strcasecmp(name->Str, entry->mName) == 0) {
            return i;
        }
    }
    return -1;
}
#endif

//100%
INCLUDE_ASM("online/lobbyman", getNumRosterEntries__8BuddyMan);
#ifdef SKIP_ASM
int BuddyMan::getNumRosterEntries()
{
    SortListT* roster = mpRoster;
    if (roster == 0) {
        return 0;
    }
    return SortList_getCount(roster);
}
#endif

//100%
INCLUDE_ASM("online/lobbyman", getRosterEntry__8BuddyMani);
#ifdef SKIP_ASM
// An index equal to the count gets past the test, in retail too; SortList answers 0 for it.
tBuddyRosterEntry* BuddyMan::getRosterEntry(int idx)
{
    tBuddyRosterEntry* entry;
    if (idx < 0 || getNumRosterEntries() < idx) {
        entry = 0;
    } else {
        entry = (tBuddyRosterEntry*)SortList_getAt(mpRoster, idx);
    }
    return entry;
}
#endif

//100%
INCLUDE_ASM("online/lobbyman", getBuddyEntry__8BuddyMani);
#ifdef SKIP_ASM
tBuddyRosterEntry* BuddyMan::getBuddyEntry(int idx)
{
    tBuddyRosterEntry* entry = getRosterEntry(idx);
    if (entry != 0 && (entry->mFlags & kRosterFlag_Buddy)) {
        return entry;
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("online/lobbyman", getBlockedEntry__8BuddyMani);
#ifdef SKIP_ASM
tBuddyRosterEntry* BuddyMan::getBlockedEntry(int idx)
{
    tBuddyRosterEntry* entry = getRosterEntry(idx);
    if (entry != 0 && (entry->mFlags & kRosterFlag_Blocked)) {
        return entry;
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("online/lobbyman", sendMessage__8BuddyManPCcT1);
#ifdef SKIP_ASM
void BuddyMan::sendMessage(const char* name, const char* messageText)
{
    char tags[0x1000];
    tags[0] = 0;
    cDirtysock_tag_TagFieldSetString(tags, 0x1000, "TYPE", "C");
    cDirtysock_tag_TagFieldSetString(tags, 0x1000, "SUBJ", "");
    cDirtysock_tag_TagFieldSetString(tags, 0x1000, "USER", name);
    cDirtysock_tag_TagFieldSetUnk(tags, 0x1000, "BODY", messageText);
    cDirtysock_tag_TagFieldSetNumber(tags, 0x1000, "SECS", miMsgTimeout);
    BuddyApi_sendMessage(mpBuddyApi, tags, BuddyFunctor_onBuddySend_invoke, this, miMsgTimeout);
}
#endif

//100%
INCLUDE_ASM("online/lobbyman", setPresence__8BuddyManiiPCcN23);
#ifdef SKIP_ASM
// `show` as tBuddyRosterEntry::mShow. The buddies' cFEStateNet::showBuddyPresence makes a sentence of the location and
// its details.
void BuddyMan::setPresence(int show, int locationId, const char* detail1, const char* detail2, const char* detail3)
{
    if (mpBuddyApi == 0) {
        return;
    }
    char tags[80];
    tags[0] = 0;
    cDirtysock_tag_TagFieldSetString(tags, 80, "S", mResource.Str);
    cDirtysock_tag_TagFieldSetNumber(tags, 80, "SSXID", 3);
    cDirtysock_tag_TagFieldSetNumber(tags, 80, "LOCID", locationId);
    if (detail1 != 0) {
        cDirtysock_tag_TagFieldSetString(tags, 80, "SZ1", detail1);
        if (detail2 != 0) {
            cDirtysock_tag_TagFieldSetString(tags, 80, "SZ2", detail2);
            if (detail3 != 0) {
                cDirtysock_tag_TagFieldSetString(tags, 80, "SZ3", detail3);
            }
        }
    }
    BuddyApi_clearPresenceTexts((char*)mpBuddyApi);
    BuddyApi_setProductText((char*)mpBuddyApi, tags);
    BuddyApi_setStatusText((char*)mpBuddyApi, "is playing SSX 3", "en");
    const char* resource = mResource.Str;
    BuddyApi_setPresence(mpBuddyApi, resource, checkPresenceState(show), 2000);
}
#endif

//100%
INCLUDE_ASM("online/lobbyman", checkPresenceState__8BuddyMani);
#ifdef SKIP_ASM
int BuddyMan::checkPresenceState(int show)
{
    if (mpBuddyApi == 0) {
        return -1;
    }
    switch (show) {
    case 0:
        return 0;
    case 1:
        return 1;
    case 2:
        return 2;
    case 3:
        return 3;
    }
    return -1;
}
#endif

//100%
INCLUDE_ASM("online/lobbyman", getNumMessages__8BuddyMan);
#ifdef SKIP_ASM
int BuddyMan::getNumMessages()
{
    return mMessages.size();
}
#endif

//100%
INCLUDE_ASM("online/lobbyman", countMessagesFrom__8BuddyMani);
#ifdef SKIP_ASM
int BuddyMan::countMessagesFrom(int rosterIndex)
{
    tBuddyRosterEntry* entry = getRosterEntry(rosterIndex);
    if (entry == 0) {
        return -1;
    }
    int count = 0;
    for (unsigned int i = 0; i < mMessages.size(); i++) {
        cPrivateMessage* message = getMessage(i);
        if (message != 0) {
            if (strcmp(message->mSender.Str, entry->mName) == 0) {
                count++;
            }
        }
    }
    return count;
}
#endif

//100%
INCLUDE_ASM("online/lobbyman", countMessagesFromName__8BuddyManPCc);
#ifdef SKIP_ASM
int BuddyMan::countMessagesFromName(const char* name)
{
    return countMessagesFrom(findRosterEntry(name));
}
#endif

//100%
INCLUDE_ASM("online/lobbyman", hasMessageFrom__8BuddyManPCc);
#ifdef SKIP_ASM
bool BuddyMan::hasMessageFrom(const char* name)
{
    for (cPrivateMessage** it = mMessages.begin(); it != mMessages.end(); it++) {
        if (strcmp((*it)->mSender.Str, name) == 0) {
            return true;
        }
    }
    return false;
}
#endif

//100%
INCLUDE_ASM("online/lobbyman", hasAnyMessage__8BuddyManP9cBXString);
#ifdef SKIP_ASM
// Retail bug: the names are compared and the answer is thrown away, so any message will do.
bool BuddyMan::hasAnyMessage(cBXString* name)
{
    cPrivateMessage** it = mMessages.begin();
    if (it != mMessages.end()) {
        strcmp((*it)->mSender.Str, name->Str);
        return true;
    }
    return false;
}
#endif

//100%
INCLUDE_ASM("online/lobbyman", addChallenge__8BuddyManPCciiiiiiiiT1iiii);
#ifdef SKIP_ASM
// Keeps a challenge, instead of any other from the same player.
void BuddyMan::addChallenge(const char* name, int locationId, int gameMode, int gameEvent, int ranked,
                            int noMultipliers, int noPowerUps, int numberAI, int noPointIcons,
                            const char* messageText, int wins, int gamesPlayed, int disconnects, int rank)
{
    if (strcasecmp(LobbyMan_mLobbyMan->mPersona.Str, name) == 0) {
        return;
    }
    while (hasChallengeFrom(name)) {
        declineChallenge(name);
    }
    int rosterIndex = findRosterEntry(name);
    if (rosterIndex < 0) {
        eBuddyRosterError error;
        addRosterEntry(name, kBuddyList_Temp, &error, 0);
        if (error == kBuddyRosterTempFull) {
            for (int i = 0; i < getNumRosterEntries(); i++) {
                if (isTempEntry(i)) {
                    removeTempEntry(i);
                    break;
                }
            }
            addRosterEntry(name, kBuddyList_Temp, &error, 0);
            LobbyMan_mLobbyMan->postEvent(kNetEvent_BuddyTempReplaced);
        }
    } else if (isBlocked(rosterIndex)) {
        return;
    }
    cChallenger* challenger = new ("cChallenger", 0x20000000, 0) cChallenger(
            name, locationId, gameMode, gameEvent, ranked, noMultipliers, noPowerUps, numberAI, noPointIcons,
            messageText,
            wins, gamesPlayed, disconnects, rank);
    cChallenger* added = challenger;
    mChallengers.push_back(added);
    LobbyMan_mLobbyMan->postEvent(kNetEvent_ChallengeReceived);
}
#endif

//100%
INCLUDE_ASM("online/lobbyman", findChallenge__8BuddyManPCc);
#ifdef SKIP_ASM
int BuddyMan::findChallenge(const char* name)
{
    for (unsigned int i = 0; i < mChallengers.size(); i++) {
        cChallenger* challenger = mChallengers[i];
        if (challenger != 0 && strcasecmp(challenger->mName.Str, name) == 0) {
            return i;
        }
    }
    return -1;
}
#endif

//100%
INCLUDE_ASM("online/lobbyman", removeTempEntry__8BuddyMani);
#ifdef SKIP_ASM
// A stranger leaves the roster, with the messages and the challenge (whose cChallenger is not deleted: a leak in
// retail).
void BuddyMan::removeTempEntry(int idx)
{
    if (isTempEntry(idx) == 0) {
        return;
    }
    tBuddyRosterEntry* entry = getRosterEntry(idx);
    if (entry == 0) {
        return;
    }
    cBXString name(entry->mName);
    BuddyApi_removeUser(mpBuddyApi, entry, BuddyFunctor_onBuddyDelete_invoke, this, 600);
    if (hasMessageFrom(name.Str)) {
        for (int i = getNumMessages() - 1; i >= 0; i--) {
            cPrivateMessage* message = getMessage(i);
            if (message != 0 && strcasecmp(message->mSender.Str, name.Str) == 0) {
                removeMessageAt(i);
            }
        }
    }
    if (hasChallengeFrom(name.Str)) {
        LobbyMan_mLobbyMan->sendDecline(name.Str);
        int i = findChallenge(name.Str);
        mChallengers.erase(mChallengers.begin() + i);
    }
}
#endif

//100%
INCLUDE_ASM("online/lobbyman", declineChallenge__8BuddyManPCc);
#ifdef SKIP_ASM
void BuddyMan::declineChallenge(const char* name)
{
    int i = findChallenge(name);
    if (i >= 0) {
        LobbyMan_mLobbyMan->sendDecline(name);
        cChallenger** it = mChallengers.begin() + i;
        cChallenger* challenger = *it;
        mChallengers.erase(it);
        delete challenger;
        if (isTempEntryByName(name)) {
            if (hasMessageFrom(name) == 0) {
                tBuddyRosterEntry* entry = getRosterEntry(findRosterEntry(name));
                if (entry != 0) {
                    BuddyApi_removeUser(mpBuddyApi, entry, BuddyFunctor_onBuddyDelete_invoke, this, 600);
                }
            }
        }
    }
}
#endif

//100%
INCLUDE_ASM("online/lobbyman", hasChallengeFrom__8BuddyManPCc);
#ifdef SKIP_ASM
bool BuddyMan::hasChallengeFrom(const char* name)
{
    if (mChallengers.size() == 0) {
        return false;
    }
    for (cChallenger** it = mChallengers.begin(); it != mChallengers.end(); it++) {
        cChallenger* challenger = *it;
        cBXString unusedCopy(name);
        if (strcmp(challenger->mName.Str, name) == 0) {
            return true;
        }
    }
    return false;
}
#endif

//100%
INCLUDE_ASM("online/lobbyman", hasChallengeFromString__8BuddyManP9cBXString);
#ifdef SKIP_ASM
bool BuddyMan::hasChallengeFromString(cBXString* name)
{
    if (mChallengers.size() == 0) {
        return false;
    }
    for (cChallenger** it = mChallengers.begin(); it != mChallengers.end(); it++) {
        cChallenger* challenger = *it;
        if (strcmp(challenger->mName.Str, name->Str) == 0) {
            return true;
        }
    }
    return false;
}
#endif

//100%
INCLUDE_ASM("online/lobbyman", getChallengeFrom__8BuddyManPCc);
#ifdef SKIP_ASM
cChallenger* BuddyMan::getChallengeFrom(const char* name)
{
    if (mChallengers.size() == 0) {
        return 0;
    }
    for (cChallenger** it = mChallengers.begin(); it != mChallengers.end(); it++) {
        cChallenger* challenger = *it;
        if (strcmp(challenger->mName.Str, name) == 0) {
            return challenger;
        }
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("online/lobbyman", getChallenge__8BuddyManUi);
#ifdef SKIP_ASM
cChallenger* BuddyMan::getChallenge(unsigned int i)
{
    if (i >= mChallengers.size()) {
        return 0;
    }
    return mChallengers[i];
}
#endif

//100%
INCLUDE_ASM("online/lobbyman", isOnline__8BuddyMani);
#ifdef SKIP_ASM
int BuddyMan::isOnline(int idx)
{
    if (idx < 0) {
        return 0;
    }
#ifdef HOST
    if (getNumRosterEntries() < idx) {
#else
    if (BuddyMan_getNumRosterEntries_noarg() < idx) {
#endif /* HOST */
        return 0;
    }
    tBuddyRosterEntry* entry = getRosterEntry(idx);
    if (entry == 0) {
        return 0;
    }
    int online = 0;
    if ((entry->mShow & 1) || (entry->mFlags & kRosterFlag_Temp)) {
        online = 1;
    }
    return online;
}
#endif

//100%
INCLUDE_ASM("online/lobbyman", isOnlineByName__8BuddyManPCc);
#ifdef SKIP_ASM
int BuddyMan::isOnlineByName(const char* name)
{
    return isOnline(findRosterEntry(name));
}
#endif

//100%
INCLUDE_ASM("online/lobbyman", isInSameGame__8BuddyMani);
#ifdef SKIP_ASM
bool BuddyMan::isInSameGame(int idx)
{
    if (idx < 0) {
        return false;
    }
#ifdef HOST
    if (getNumRosterEntries() < idx) {
#else
    if (BuddyMan_getNumRosterEntries_noarg() < idx) {
#endif /* HOST */
        return false;
    }
    tBuddyRosterEntry* entry = getRosterEntry(idx);
    if (entry == 0) {
        return false;
    }
    char resource[16];
    cDirtysock_tag_TagFieldGetString(cDirtysock_tag_TagFieldFind(entry->mPresence, "S"), resource, 16, "");
    return strcmp(mResource.Str, resource) == 0;
}
#endif

//100%
INCLUDE_ASM("online/lobbyman", isInSameGameByName__8BuddyManPCc);
#ifdef SKIP_ASM
int BuddyMan::isInSameGameByName(const char* name)
{
    return isInSameGame(findRosterEntry(name));
}
#endif

//100%
INCLUDE_ASM("online/lobbyman", lobbyman_compareRosterNames);
#ifdef SKIP_ASM
// The roster's order.
extern "C" int lobbyman_compareRosterNames(void* list, int sortParam, void* lhs, void* rhs)
{
    if (lhs == 0) {
        return rhs != 0;
    }
    if (rhs == 0) {
        return -1;
    }
    return strcasecmp(((tBuddyRosterEntry*)lhs)->mName, ((tBuddyRosterEntry*)rhs)->mName);
}
#endif

//100%
INCLUDE_ASM("online/lobbyman", removeMessage__8BuddyManP15cPrivateMessage);
#ifdef SKIP_ASM
// Retail bug: the walk goes from one past the last message down to the second, so the first is never removed.
void BuddyMan::removeMessage(cPrivateMessage* message)
{
    for (cPrivateMessage** it = mMessages.end(); it != mMessages.begin(); it--) {
        cPrivateMessage* found = *it;
        if (found == message) {
            mMessages.erase(it);
            delete found;
            break;
        }
    }
}
#endif

//100%
INCLUDE_ASM("online/lobbyman", removeMessageAt__8BuddyMani);
#ifdef SKIP_ASM
void BuddyMan::removeMessageAt(int idx)
{
    cPrivateMessage** it = mMessages.begin() + idx;
    cPrivateMessage* message = *it;
    mMessages.erase(it);
    delete message;
}
#endif

//100%
INCLUDE_ASM("online/lobbyman", getMessage__8BuddyManUi);
#ifdef SKIP_ASM
cPrivateMessage* BuddyMan::getMessage(unsigned int i)
{
    if (i >= mMessages.size()) {
        return 0;
    }
    return mMessages[i];
}
#endif
