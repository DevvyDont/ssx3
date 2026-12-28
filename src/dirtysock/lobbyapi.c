#include "common.h"
#include "eevarargs.h"
#include "ealib/lobbyapi.h"
#include "dirtysock/pingrpc.h"
#include "dirtysock/dirtymem.h"
#include "dirtysock/hashtable.h"
#include "dirtysock/lobbycrypt.h"
#include "dirtysock/lobbyutil.h"
#include "dirtysock/netlib.h"
#include "dirtysock/netsession.h"
#include "dirtysock/sortlist.h"
#include "dirtysock/tags.h"
#include "libc.h"

// DirtySock's client for EA's lobby server (ealib/lobbyapi.h). Several functions were matched in peak3project's
// (github.com/peak3project/ssx3) and candidtheartist's (github.com/candidtheartist/ssx3) forks.

//100%
INCLUDE_ASM("dirtysock/lobbyapi", LobbyApi_debugPrintf);
#ifdef SKIP_ASM
void LobbyApi_debugPrintf(LobbyApiRefT *lobby, const char *fmt, ...) {
    char text[0x1000];
    va_list args;
    void (*debugProc)(void *, const char *);

    va_start(args, fmt);
    vsprintf(text, fmt, args);
    va_end(args);
    debugProc = lobby->mpDebugProc;
    if (debugProc != 0) {
        debugProc(lobby->mpDebugData, text);
    }
}
#endif

//100%
INCLUDE_ASM("dirtysock/lobbyapi", LobbyApi_queueRequest);
#ifdef SKIP_ASM
// Notes that a command or a ping waits for its answer. Commands stand before the pings, in the order they were sent.
LobbyApiRequestT *LobbyApi_queueRequest(LobbyApiRefT *lobby, int kind, LobbyApiProcT pProc, void *context) {
    LobbyApiRequestT **link;
    LobbyApiRequestT *request;
    LobbyApiRequestT *next;

    request = lobbyman_alloc(sizeof(LobbyApiRequestT));
    if (request != 0) {
        request->iKind = kind;
        request->Callback.pProc = pProc;
        request->Callback.pContext = context;
        request->pNext = 0;
        request->iId = lobby->mRequestId;
        lobby->mRequestId = (lobby->mRequestId + 1) & 0x7FFFFFFF;
        for (link = &lobby->mpRequests; *link != 0 && (*link)->iKind != 'ping'; link = &(*link)->pNext) {
        }
        next = *link;
        *link = request;
        request->pNext = next;
    }
    return request;
}
#endif

//100%
INCLUDE_ASM("dirtysock/lobbyapi", LobbyApi_takeRequest);
#ifdef SKIP_ASM
// Takes the oldest request if it is of this kind, or whatever its kind for 'DQUE'; request is all zero without one.
// Returns whether more are waiting.
int LobbyApi_takeRequest(LobbyApiRefT *lobby, LobbyApiRequestT *request, int kind) {
    LobbyApiRequestT *first;

    memset(request, 0, sizeof(*request));
    first = lobby->mpRequests;
    if (first != 0 && (first->iKind == kind || kind == 'DQUE')) {
        lobby->mpRequests = first->pNext;
        *request = *first;
        lobbyman_free(first);
    }
    return lobby->mpRequests != 0;
}
#endif

//100%
INCLUDE_ASM("dirtysock/lobbyapi", LobbyApi_takePing);
#ifdef SKIP_ASM
// Takes the ping that went to this address and name; for address -1 one that has waited too long. 0: there is none.
int LobbyApi_takePing(LobbyApiRefT *lobby, LobbyApiRequestT *request, char *name, int addr, int now) {
    LobbyApiRequestT **link = &lobby->mpRequests;
    LobbyApiRequestT *ping;

    while (*link != 0) {
        ping = *link;
        if (ping->iKind == 'ping' &&
            ((ping->iAddr == addr && strcmp(name, ping->strName) == 0) || (addr == -1 && ping->iTimeout < now))) {
            *link = ping->pNext;
            *request = *ping;
            lobbyman_free(ping);
            lobby->mPingsOutstanding--;
            return 1;
        }
        link = &(*link)->pNext;
    }
    return 0;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("dirtysock/lobbyapi", LobbyApi_dropRequests);
#ifdef SKIP_ASM
void LobbyApi_dropRequests(LobbyApiRefT *lobby) {
    LobbyApiRequestT request;

    while (LobbyApi_takeRequest(lobby, &request, 'DQUE') != 0) {
    }
}
#endif

//100%
INCLUDE_ASM("dirtysock/lobbyapi", LobbyApi_setRoomPopulation);
#ifdef SKIP_ASM
void LobbyApi_setRoomPopulation(LobbyApiRefT *lobby, int roomId, int population) {
    int item;
    LobbyApiRoomT *room;

    if (lobby->mLists[kLOBBYLIST_ROOMS].pIndex != 0) {
        item = HashTable_findInt(lobby->mLists[kLOBBYLIST_ROOMS].pIndex, roomId);
        if (item != 0) {
            room = SortList_getValue(lobby->mLists[kLOBBYLIST_ROOMS].pList, item);
            if (room != 0 && population != room->iCount) {
                room->iCount = population;
                sprintf(room->strCount, "%d", population);
                SortList_setValue(lobby->mLists[kLOBBYLIST_ROOMS].pList, item, room);
            }
        }
    }
}
#endif

//100%
INCLUDE_ASM("dirtysock/lobbyapi", LobbyApi_notifyListChanges);
#ifdef SKIP_ASM
void LobbyApi_notifyListChanges(LobbyApiRefT *lobby) {
    int i;

    for (i = 0; i < kLOBBYLIST_COUNT; i++) {
        LobbyApiListT *list = &lobby->mLists[i];
        if (list->pIndex != 0 && list->pProc != 0) {
            if (SortList_update(list->pList) > 0) {
                LobbyApiMsgT msg;
                msg.mpTagText = (char *)list->pList;
                msg.mType = kLOBBYPROC_LIST;
                msg.mKind = i;
                msg.mStatus = 0;
                list->pProc(lobby, &msg, list->pContext);
            }
        }
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("dirtysock/lobbyapi", LobbyApi_handlePings);
#ifdef SKIP_ASM
// Passes on the pings' answers: to whoever sent the ping, and into the room and user lists. Then those that have waited
// too long are answered with status -1.
void LobbyApi_handlePings(LobbyApiRefT *lobby) {
    int answer[2];                  // the time it took in ms, the address
    char text[0x100];
    char name[0x20];
    LobbyApiRequestT ping;
    LobbyApiMsgT msg;
    char tags[0x200];
    int len;
    unsigned int addr;
    int now;

    for (;;) {
        len = sizeof(text);
        if (PingRpc_pollResponse(lobby->mpPing, text, &len, answer) == 0) {
            break;
        }
        addr = cDirtysock_tag_TagFieldGetAddr(cDirtysock_tag_TagFieldFind(text, "ORIG"), answer[1]);
        cDirtysock_tag_TagFieldGetString(cDirtysock_tag_TagFieldFind(text, "NAME"), name, sizeof(name), "");
        if (LobbyApi_takePing(lobby, &ping, name, addr, 0) != 0 && ping.Callback.pProc != 0) {
            msg.mType = kLOBBYPROC_ALL;
            msg.mKind = 'ping';
            msg.mStatus = 0;
            msg.mpTagText = tags;
            tags[0] = 0;
            cDirtysock_tag_TagFieldSetString(tags, sizeof(tags), "NAME", name);
            cDirtysock_tag_TagFieldSetNumber(tags, sizeof(tags), "ADDR", ping.iAddr);
            cDirtysock_tag_TagFieldSetNumber(tags, sizeof(tags), "PING", answer[0]);
            ping.Callback.pProc(lobby, &msg, ping.Callback.pContext);
        }
        if (lobby->mLists[kLOBBYLIST_ROOMS].pIndex != 0) {
            LobbyApiRoomT *room;

            for (len = 0; (room = SortList_getAt(lobby->mLists[kLOBBYLIST_ROOMS].pList, len)) != 0; len++) {
                if ((unsigned int)room->iAddr == addr) {
                    sprintf(room->strPing, "%dms", answer[0]);
                    if (len < SortList_getPassCount(lobby->mLists[kLOBBYLIST_ROOMS].pList)) {
                        SortList_bumpChanged(lobby->mLists[kLOBBYLIST_ROOMS].pList, 1);
                    }
                }
            }
        }
        if (lobby->mLists[kLOBBYLIST_USERS].pIndex != 0) {
            LobbyApiUserT *user;

            for (len = 0; (user = SortList_getAt(lobby->mLists[kLOBBYLIST_USERS].pList, len)) != 0; len++) {
                if (strcasecmp(user->strName, name) == 0) {
                    sprintf(user->strPing, "%dms", answer[0]);
                    SortList_bumpChanged(lobby->mLists[kLOBBYLIST_USERS].pList, 1);
                }
            }
        }
    }
    now = NetSession_getTick(lobby->mpSession);
    while (LobbyApi_takePing(lobby, &ping, name, -1, now) != 0) {
        if (ping.Callback.pProc != 0) {
            msg.mType = kLOBBYPROC_ALL;
            msg.mKind = 'ping';
            msg.mStatus = -1;
            msg.mpTagText = tags;
            tags[0] = 0;
            cDirtysock_tag_TagFieldSetString(tags, sizeof(tags), "NAME", ping.strName);
            cDirtysock_tag_TagFieldSetNumber(tags, sizeof(tags), "ADDR", ping.iAddr);
            cDirtysock_tag_TagFieldSetNumber(tags, sizeof(tags), "PING", 0);
            ping.Callback.pProc(lobby, &msg, ping.Callback.pContext);
        }
    }
}
#endif

//100%
INCLUDE_ASM("dirtysock/lobbyapi", LobbyApi_resetServerPing);
#ifdef SKIP_ASM
void LobbyApi_resetServerPing(LobbyApiRefT *lobby) {
    lobby->mPingFailures = 0;
    lobby->mNextPingTime = 0;
    lobby->mLastPing = 0xFFFFFFFF;
}
#endif

//100%
INCLUDE_ASM("dirtysock/lobbyapi", LobbyApi_dropConnection);
#ifdef SKIP_ASM
// Gives the connection up. LobbyApi_update does nothing more until the next LobbyApi_connect.
void LobbyApi_dropConnection(LobbyApiRefT *lobby, int reason, int events) {
    LobbyApiMsgT msg;

    lobby->mState = 'term';
    lobby->mEventFlags |= events;
    LobbyApi_resetServerPing(lobby);
    if (lobby->mEventProcs[kLOBBYPROC_CONNECTION].pProc != 0) {
        msg.mType = kLOBBYPROC_CONNECTION;
        msg.mKind = 'disc';
        msg.mStatus = reason;
        msg.mpTagText = 0;
        lobby->mEventProcs[kLOBBYPROC_CONNECTION].pProc(lobby, &msg,
                                                        lobby->mEventProcs[kLOBBYPROC_CONNECTION].pContext);
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("dirtysock/lobbyapi", LobbyApi_create);
#ifdef SKIP_ASM
// tags: what goes to the server with '@dir' and each login; without a '=' in it, the version.
LobbyApiRefT *LobbyApi_create(char *tags, void *debugData, void (*debugProc)(void *, const char *)) {
    LobbyApiRefT *lobby;
    struct PingRpcT *ping;

    lobby = lobbyman_alloc(sizeof(LobbyApiRefT));
    if (lobby != 0) {
        memset(lobby, 0, sizeof(LobbyApiRefT));
        if (tags != 0) {
            if (strchr(tags, '=') != 0) {
                cDirtysock_tag_TagFieldDupl(lobby->mTags, sizeof(lobby->mTags), tags);
            } else {
                cDirtysock_tag_TagFieldSetString(lobby->mTags, sizeof(lobby->mTags), "VERS", tags);
            }
        }
        lobby->mpSession = NetSession_create(0x8000);
        ping = PingRpc_create();
        lobby->mpDebugData = debugData;
        lobby->mpDebugProc = debugProc;
        lobby->mpPing = ping;
        LobbyApi_disconnect(lobby);
    }
    return lobby;
}
#endif

//100%
INCLUDE_ASM("dirtysock/lobbyapi", LobbyApi_disconnect);
#ifdef SKIP_ASM
void LobbyApi_disconnect(LobbyApiRefT *lobby) {
    int i;
    int item;
    LobbyApiRequestT *request;

    lobby->mState = 'offl';
    NetSession_disconnect(lobby->mpSession);
    for (i = 0; i < kLOBBYLIST_COUNT; i++) {
        if (lobby->mLists[i].pIndex != 0) {
            while ((item = HashTable_takeAny(lobby->mLists[i].pIndex)) != 0) {
                lobbyman_free(SortList_remove(lobby->mLists[i].pList, item));
            }
        }
    }
    while (lobby->mpRequests != 0) {
        request = lobby->mpRequests;
        lobby->mpRequests = request->pNext;
        lobbyman_free(request);
    }
    LobbyApi_resetServerPing(lobby);
    lobby->mPingsOutstanding = 0;
    lobby->mRequestId = 0;
}
#endif

//100%
INCLUDE_ASM("dirtysock/lobbyapi", LobbyApi_destroy);
#ifdef SKIP_ASM
void LobbyApi_destroy(LobbyApiRefT *lobby) {
    int i;

    LobbyApi_disconnect(lobby);
    for (i = 0; i < kLOBBYLIST_COUNT; i++) {
        if (lobby->mLists[i].pIndex != 0) {
            HashTable_destroy(lobby->mLists[i].pIndex);
            SortList_destroy(lobby->mLists[i].pList);
        }
    }
    PingRpc_destroy(lobby->mpPing);
    NetSession_destroy(lobby->mpSession);
    lobbyman_free(lobby);
}
#endif

//100%
INCLUDE_ASM("dirtysock/lobbyapi", LobbyApi_setEventRoutine);
#ifdef SKIP_ASM
void LobbyApi_setEventRoutine(LobbyApiRefT *lobby, int which, LobbyApiProcT pProc, void *context) {
    lobby->mEventProcs[which].pProc = pProc;
    lobby->mEventProcs[which].pContext = context;
}
#endif

//100%
INCLUDE_ASM("dirtysock/lobbyapi", LobbyApi_connect);
#ifdef SKIP_ASM
// Asks the server at this address which one to go on with ('@dir'); LobbyApi_update does the rest and calls pProc once
// the session key has come.
int LobbyApi_connect(LobbyApiRefT *lobby, int serverAddr, int serverPort, LobbyApiProcT pProc, void *context) {
    char tags[0x100];

    lobby->mAddress = serverAddr;
    lobby->mPort = serverPort;
    LobbyApi_dropRequests(lobby);
    lobby->mPendingSnapshots = 0;
    LobbyApi_resetServerPing(lobby);
    if (LobbyApi_queueRequest(lobby, 'skey', pProc, context) == 0) {
        return -1;
    }
    NetSession_disconnect(lobby->mpSession);
    NetSession_connect(lobby->mpSession, lobby->mAddress, lobby->mPort);
    LobbyApi_debugPrintf(lobby, "connecting to %08x:%d\n", lobby->mAddress, lobby->mPort);
    cDirtysock_tag_TagFieldDupl(tags, sizeof(tags), lobby->mTags);
    NetSession_send(lobby->mpSession, '@dir', 0, tags, -1);
    lobby->mState = 'rdir';
    lobby->mTimeout = NetSession_getTick(lobby->mpSession) + 120000;
    lobby->mStateTime = NetSession_getTick(lobby->mpSession);
    lobby->mDownText[0] = 0;
    return 0;
}
#endif

//100%
INCLUDE_ASM("dirtysock/lobbyapi", LobbyApi_setListEnabled);
#ifdef SKIP_ASM
// Opens or closes a list and tells the server whether to send its entries. Nothing calls it: LobbyMan uses
// LobbyApi_openList and sends its own 'sele'.
struct SortListT *LobbyApi_setListEnabled(LobbyApiRefT *lobby, unsigned int i, int on) {
    char text[0x100];
    int item;

    if (i >= kLOBBYLIST_COUNT) {
        return 0;
    }
    if (i == kLOBBYLIST_ROOMS) {
        strcpy(text, "ROOMS=");
    } else if (i == kLOBBYLIST_RANKS) {
        strcpy(text, "RANKS=");
    } else if (i == kLOBBYLIST_USERS) {
        strcpy(text, "USERS=");
    } else {
        text[0] = 0;
    }
    if (on) {
        if (lobby->mLists[i].pIndex == 0) {
            int state;

            lobby->mLists[i].pIndex = HashTable_create(1000, 2000);
            lobby->mLists[i].pList = SortList_create(100, 100, 0);
            state = lobby->mState;
            if (state != 'offl' && state != 'rdir' && state != 'conn' && text[0] != 0) {
                strcat(text, "1");
                NetSession_send(lobby->mpSession, 'sele', 0, text, -1);
            }
        }
    }
    if (!on) {
        if (lobby->mLists[i].pIndex != 0) {
            int state;

            while ((item = HashTable_takeAny(lobby->mLists[i].pIndex)) != 0) {
                lobbyman_free(SortList_remove(lobby->mLists[i].pList, item));
            }
            HashTable_destroy(lobby->mLists[i].pIndex);
            lobby->mLists[i].pIndex = 0;
            SortList_destroy(lobby->mLists[i].pList);
            lobby->mLists[i].pList = 0;
            state = lobby->mState;
            if (state != 'offl' && state != 'rdir' && state != 'conn' && text[0] != 0) {
                strcat(text, "0");
                NetSession_send(lobby->mpSession, 'sele', 0, text, -1);
            }
        }
    }
    return lobby->mLists[i].pList;
}
#endif

//100%
INCLUDE_ASM("dirtysock/lobbyapi", LobbyApi_openList);
#ifdef SKIP_ASM
struct SortListT *LobbyApi_openList(LobbyApiRefT *lobby, unsigned int i, LobbyApiProcT pProc, void *context) {
    struct SortListT *list = 0;

    if (i < kLOBBYLIST_COUNT) {
        lobby->mLists[i].pProc = pProc;
        lobby->mLists[i].pContext = context;
        lobby->mLists[i].pIndex = HashTable_create(1000, 2000);
        lobby->mLists[i].pList = SortList_create(100, 100, 0);
        SortList_setUserWord(lobby->mLists[i].pList, (int)lobby->mLists[i].pIndex);
        list = lobby->mLists[i].pList;
    }
    return list;
}
#endif

//100%
INCLUDE_ASM("dirtysock/lobbyapi", LobbyApi_setListRoutine);
#ifdef SKIP_ASM
struct SortListT *LobbyApi_setListRoutine(LobbyApiRefT *lobby, unsigned int i, LobbyApiProcT pProc, void *context) {
    struct SortListT *list = 0;

    if (i < kLOBBYLIST_COUNT) {
        lobby->mLists[i].pProc = pProc;
        lobby->mLists[i].pContext = context;
        list = lobby->mLists[i].pList;
    }
    return list;
}
#endif

//100%
INCLUDE_ASM("dirtysock/lobbyapi", LobbyApi_closeList);
#ifdef SKIP_ASM
// The list may be an older one of slot i (LobbyMan's rank snapshots): the slot forgets it only if it is its own.
void LobbyApi_closeList(LobbyApiRefT *lobby, unsigned int i, struct SortListT *list) {
    struct HashTableT *index;
    int item;

    if (i < kLOBBYLIST_COUNT && list != 0) {
        index = (struct HashTableT *)SortList_getUserWord(list);
        while ((item = HashTable_takeAny(index)) != 0) {
            lobbyman_free(SortList_remove(list, item));
        }
        HashTable_destroy(index);
        SortList_destroy(list);
        if (lobby->mLists[i].pList == list) {
            lobby->mLists[i].pIndex = 0;
            lobby->mLists[i].pList = 0;
        }
        lobby->mLists[i].pProc = 0;
        lobby->mLists[i].pContext = 0;
    }
}
#endif

//100%
INCLUDE_ASM("dirtysock/lobbyapi", LobbyApi_addListEntry);
#ifdef SKIP_ASM
// Adds a name to the list of names, or a copy of a rank entry to a snapshot: 1, or 0 if the name is there already.
// Nothing calls it, nor the two below.
int LobbyApi_addListEntry(LobbyApiRefT *lobby, unsigned int i, void *entry) {
    if (i < kLOBBYLIST_COUNT) {
        if (lobby->mLists[i].pIndex == 0) {
            return -1;
        }
        if (i == kLOBBYLIST_NAMES) {
            LobbyApiUserT *user;
            int item;
            if (HashTable_findString(lobby->mLists[kLOBBYLIST_NAMES].pIndex, entry) != 0) {
                return 0;
            }
            user = lobbyman_alloc(sizeof(LobbyApiUserT));
            memset(user, 0, sizeof(LobbyApiUserT));
            strcpy(user->strName, entry);
            item = SortList_add(lobby->mLists[kLOBBYLIST_NAMES].pList, user);
            HashTable_addString(lobby->mLists[kLOBBYLIST_NAMES].pIndex, user->strName, item);
            return 1;
        }
        if (i - kLOBBYLIST_SNAPSHOT0 < 4) {
            LobbyApiRankT *rank;
            int item;
            if (HashTable_findString(lobby->mLists[i].pIndex, ((LobbyApiRankT *)entry)->strName) != 0) {
                return 0;
            }
            rank = lobbyman_alloc(sizeof(LobbyApiRankT));
            *rank = *(LobbyApiRankT *)entry;
            item = SortList_add(lobby->mLists[i].pList, rank);
            HashTable_addString(lobby->mLists[i].pIndex, rank->strName, item);
            return 1;
        }
        return -1;
    }
    return -1;
}
#endif

//100%
INCLUDE_ASM("dirtysock/lobbyapi", LobbyApi_removeListEntry);
#ifdef SKIP_ASM
int LobbyApi_removeListEntry(LobbyApiRefT *lobby, unsigned int i, char *name) {
    int item;

    if (i < kLOBBYLIST_COUNT) {
        if (lobby->mLists[i].pIndex == 0) {
            return -1;
        }
        if (i - kLOBBYLIST_NAMES >= 5) {
            return -1;
        }
        item = HashTable_findString(lobby->mLists[i].pIndex, name);
        if (item == 0) {
            return 0;
        }
        HashTable_removeString(lobby->mLists[i].pIndex, name);
        lobbyman_free(SortList_remove(lobby->mLists[i].pList, item));
        return 1;
    }
    return -1;
}
#endif

//100%
INCLUDE_ASM("dirtysock/lobbyapi", LobbyApi_hasListEntry);
#ifdef SKIP_ASM
int LobbyApi_hasListEntry(LobbyApiRefT *lobby, unsigned int i, char *name) {
    if (i < kLOBBYLIST_COUNT && lobby->mLists[i].pIndex != 0) {
        return HashTable_findString(lobby->mLists[i].pIndex, name) != 0;
    }
    return -1;
}
#endif

//100%
INCLUDE_ASM("dirtysock/lobbyapi", LobbyApi_getText);
#ifdef SKIP_ASM
char *LobbyApi_getText(LobbyApiRefT *lobby, int which) {
    if (which == 'user' || which == 'acct') return lobby->mAccount;
    if (which == 'pers') return lobby->mPersona;
    if (which == 'room') return lobby->mRoomName;
    if (which == 'play') return (lobby->mPlay.iWhen == 0) ? 0 : (char *)&lobby->mPlay;
    if (which == 'down') return (lobby->mDownText[0] == 0) ? 0 : lobby->mDownText;
    return 0;
}
#endif

//100%
INCLUDE_ASM("dirtysock/lobbyapi", LobbyApi_clearField);
#ifdef SKIP_ASM
void LobbyApi_clearField(LobbyApiRefT *lobby, int which) {
    if (which == 'play') {
        lobby->mPlay.iWhen = 0;
    }
}
#endif

//100%
INCLUDE_ASM("dirtysock/lobbyapi", LobbyApi_sendCommand);
#ifdef SKIP_ASM
// Sends a command and returns its request's id: -1 when not connected, -2 without memory. A login carries the lobby's
// own tags too, and its password is encrypted: with the session key once there is one ('~' marks that), else with the
// mask from the '@dir' answer.
int LobbyApi_sendCommand(LobbyApiRefT *lobby, int kind, char *tags, LobbyApiProcT pProc, void *context) {
    char login[0x200];
    char password[0x20];
    LobbyApiRequestT *request;
    int state;
    int list;
    int item;

    state = lobby->mState;
    if (state != 'idle' && state != 'auth' && state != 'acct' && state != 'skey') {
        return -1;
    }
    request = LobbyApi_queueRequest(lobby, kind, pProc, context);
    if (request == 0) {
        return -2;
    }
    if (kind == 'auth' || kind == 'acct' || kind == 'pass') {
        cDirtysock_tag_TagFieldDupl(login, sizeof(login), tags);
        cDirtysock_tag_TagFieldMerge(login, sizeof(login), lobby->mTags);
        cDirtysock_tag_TagFieldGetString(cDirtysock_tag_TagFieldFind(login, "PASS"), password + 1,
                                         sizeof(password) - 1, "");
        if (lobby->mSessionKey[0] == 0) {
            cDirtysock_tag_TagFieldSetCrypt(login, sizeof(login), "PASS", lobby->mMask, password + 1);
            cDirtysock_tag_TagFieldSetNumber(login, sizeof(login), "MASK", lobby->mSess);
        } else {
            password[0] = '~';
            LobbyCrypt_encodeText(password + 1, sizeof(password) - 1, password + 1, lobby->mSessionKey,
                                  sizeof(lobby->mSessionKey), 16);
            cDirtysock_tag_TagFieldSetString(login, sizeof(login), "PASS", password);
        }
        tags = login;
    }
    if (kind == 'snap') {
        list = cDirtysock_tag_TagFieldGetNumber(cDirtysock_tag_TagFieldFind(tags, "CHAN"), 0);
        if (list >= kLOBBYLIST_SNAPSHOT0 && list < kLOBBYLIST_COUNT && lobby->mLists[list].pIndex != 0) {
            while ((item = HashTable_takeAny(lobby->mLists[list].pIndex)) != 0) {
                lobbyman_free(SortList_remove(lobby->mLists[list].pList, item));
            }
        }
        lobby->mChannel = 0;
        lobby->mPendingSnapshots++;
    }
    NetSession_send(lobby->mpSession, kind, 0, tags, -1);
    return request->iId;
}
#endif

//100%
INCLUDE_ASM("dirtysock/lobbyapi", LobbyApi_cancelCallbacks);
#ifdef SKIP_ASM
// Nobody will be told of this request's answer (-1: of any). Returns whether it was waiting.
int LobbyApi_cancelCallbacks(LobbyApiRefT *lobby, int id) {
    int found = 0;
    LobbyApiRequestT **link;

    for (link = &lobby->mpRequests; *link != 0; link = &(*link)->pNext) {
        if ((*link)->iId == id || id == -1) {
            (*link)->Callback.pProc = 0;
            found = 1;
        }
    }
    return found;
}
#endif

//100%
INCLUDE_ASM("dirtysock/lobbyapi", LobbyApi_ping);
#ifdef SKIP_ASM
// Pings a host; pProc gets a 'ping' message with the time it took, or status -1 after timeout ms. Returns the request's
// id, or what is wrong as a negative number.
int LobbyApi_ping(LobbyApiRefT *lobby, char *name, int addr, int timeout, LobbyApiProcT pProc, void *context) {
    char tags[0x100];
    LobbyApiRequestT *request;
    int state = lobby->mState;

    if (state != 'conn' && state != 'idle' && state != 'auth' && state != 'acct') return -1;
    if (lobby->mpPing == 0) return -2;
    if (lobby->mPingsOutstanding >= 64) return -3;
    request = LobbyApi_queueRequest(lobby, 'ping', pProc, context);
    if (request == 0) return -4;
    request->iAddr = addr;
    request->iTimeout = NetSession_getTick(lobby->mpSession) + timeout;
    strncpy(request->strName, name, sizeof(request->strName) - 1);
    tags[0] = 0;
    cDirtysock_tag_TagFieldSetString(tags, sizeof(tags), "NAME", name);
    cDirtysock_tag_TagFieldSetAddress(tags, sizeof(tags), "ADDR", addr);
    PingRpc_request(lobby->mpPing, addr, tags, sizeof(tags));
    lobby->mPingsOutstanding++;
    return request->iId;
}
#endif

//100%
INCLUDE_ASM("dirtysock/lobbyapi", LobbyApi_getStatus);
#ifdef SKIP_ASM
int LobbyApi_getStatus(LobbyApiRefT *lobby, unsigned int which) {
    if (which == 'stat') return lobby->mState;
    if (which == 'rflg') return lobby->mRoomFlags;
    if (which == 'extn') return lobby->mExternalAddr;
    if (which == 'locl') return lobby->mLocalAddr;
    if (which == 'inat') {              // behind a router
        if (lobby->mExternalAddr != 0 && lobby->mLocalAddr != 0) {
            return lobby->mExternalAddr != lobby->mLocalAddr;
        }
        return 0;
    }
    if (which == 'more') return lobby->mMore;
    if (which == 'slot') return lobby->mSlots;
    return 0;
}
#endif

//100%
INCLUDE_ASM("dirtysock/lobbyapi", LobbyApi_takeEvent);
#ifdef SKIP_ASM
// Takes one of the event flags, the lowest first; 0 when there is none.
int LobbyApi_takeEvent(LobbyApiRefT *lobby) {
    int events = lobby->mEventFlags;

    lobby->mEventFlags = events & (events - 1);
    return events ^ lobby->mEventFlags;
}
#endif

//100%
INCLUDE_ASM("dirtysock/lobbyapi", LobbyApi_printMessage);
#ifdef SKIP_ASM
#define NETSESSION_DISCONNECTED ((int)0xFEFEFEFE)

void LobbyApi_printMessage(LobbyApiRefT *lobby, LobbyApiMsgT *msg) {
    int kind = msg->mKind;
    int status = msg->mStatus;
    char *text = msg->mpTagText;
    int n;
    int binary;

    if (status == 0) {
        status = '----';
    }
    if (kind == -1) {                   // the connection's own news
        kind = '****';
        if (status == -1) {
            status = 'conn';
        } else if (status == NETSESSION_DISCONNECTED) {
            status = 'disc';
        } else {
            status = '----';
        }
    }
    LobbyApi_debugPrintf(lobby, "recv: %c%c%c%c/%c%c%c%c\n", kind >> 24, kind >> 16, kind >> 8, kind, status >> 24,
                         status >> 16, status >> 8, status);
    n = 0;
    binary = 0;
    for (; text[n] != 0 && text[n] < 0x7F; n++) {
        if (text[n] < ' ' && !(text[n] == '\t' || text[n] == '\n') && text[n] != '\r') {
            binary = 1;
            break;
        }
    }
    if (n == 0) {
        LobbyApi_debugPrintf(lobby, " [null data]\n");
    } else if (binary == 1) {
        LobbyApi_debugPrintf(lobby, " [binary data]\n");
    } else if (n > 240) {
        LobbyApi_debugPrintf(lobby, " [long data]\n");
    } else {
        LobbyApi_debugPrintf(lobby, "%s\n", text);
    }
}
#endif

//100%
INCLUDE_ASM("dirtysock/lobbyapi", LobbyApi_rankList);
#ifdef SKIP_ASM
// Gives the ranking's entries their ranks, equal points the same one, and drops those below the first limit. Counts how
// many have each number of points, then turns the counts into ranks from the top. Nothing calls it.
int LobbyApi_rankList(LobbyApiRefT *lobby, int limit) {
    struct SortListT *list = lobby->mLists[kLOBBYLIST_RANKS].pList;
    struct HashTableT *index = lobby->mLists[kLOBBYLIST_RANKS].pIndex;
    int i, next, count;
    short *ranks;
    short *slot;
    LobbyApiRankT *entry;

    if (index == 0 || list == 0) {
        return -1;
    }
    i = 0;
    ranks = lobbyman_alloc(kLOBBY_MAXPOINTS * sizeof(short));
    memset(ranks, 0, kLOBBY_MAXPOINTS * sizeof(short));
    while ((entry = SortList_getAt(list, i)) != 0) {
        if ((unsigned int)(entry->iPoints - 1) >= kLOBBY_MAXPOINTS - 1) {
            entry->iPoints = 500;
            strcpy(entry->strName, "bogus");
        }
        i++;
        ranks[entry->iPoints]++;
    }
    next = 1;
    i = kLOBBY_MAXPOINTS - 1;
    slot = ranks + (kLOBBY_MAXPOINTS - 1);
    do {
        count = *slot;
        *slot = next;
        next += count;
        if (next > limit) {
            int entries = SortList_getCount(list);
            if (entries >= next) {
                int j = 0;
                while ((entry = SortList_getAt(list, j)) != 0) {
                    if (entry->iPoints <= i) {
                        entry->iPoints = 0;
                    }
                    j++;
                }
            }
            break;
        }
        i--;
        slot--;
    } while (i >= 0);
    count = 0;
    i = 0;
    while ((entry = SortList_getAt(list, i)) != 0) {
        if (entry->iPoints > 0) {
            count++;
            entry->iRank = ranks[entry->iPoints];
        }
        i++;
    }
    i = 0;
    while ((entry = SortList_getAt(list, i)) != 0) {
        if (entry->iPoints == 0) {
            lobbyman_free(SortList_remove(list, HashTable_removeString(index, entry->strName)));
        } else {
            i++;
        }
    }
    lobbyman_free(ranks);
    return count;
}
#endif

//100%
INCLUDE_ASM("dirtysock/lobbyapi", LobbyApi_pickRoom);
#ifdef SKIP_ASM
// Picks a room to join, by its flags and the start of its name: the fullest that is less than limit percent full, else
// the emptiest. Returns its place in the list, or def. Nothing calls it.
int LobbyApi_pickRoom(LobbyApiRefT *lobby, int limit, unsigned int flagMask, unsigned int flags, char *name, int def) {
    int i;
    int fullest = -1;
    int emptiest = 999;
    int emptiestRoom = def;

    if (name == 0) {
        name = "";
    }
    if (lobby->mLists[kLOBBYLIST_ROOMS].pIndex != 0) {
        i = 0;
        SortList_bumpChanged(lobby->mLists[kLOBBYLIST_ROOMS].pList,
                             SortList_update(lobby->mLists[kLOBBYLIST_ROOMS].pList));
        for (; i < SortList_getPassCount(lobby->mLists[kLOBBYLIST_ROOMS].pList); i++) {
            LobbyApiRoomT *room = SortList_getAt(lobby->mLists[kLOBBYLIST_ROOMS].pList, i);
            int percent;

            if ((room->iFlags & flagMask) != flags) continue;
            if (strncmp(room->strName, name, strlen(name)) != 0) continue;
            percent = room->iCount * 100 / room->iLimit;
            if (percent < limit) {
                if (fullest < percent) {
                    def = i;
                    fullest = percent;
                }
            }
            if (percent < emptiest) {
                emptiest = percent;
                emptiestRoom = i;
            }
        }
        if (fullest < 0) {
            fullest = emptiest;
            def = emptiestRoom;
        }
    }
    return def;
}
#endif

//100%
INCLUDE_ASM("dirtysock/lobbyapi", LobbyApi_onServerPing);
#ifdef SKIP_ASM
// The answer to LobbyApi_pingServer. The time it took goes to the server with the next '~png'; without an answer it
// asks again at once, three times.
void LobbyApi_onServerPing(LobbyApiRefT *lobby, LobbyApiMsgT *msg, void *context) {
    int time;

    if (msg->mKind == 'ping') {
        time = cDirtysock_tag_TagFieldGetNumber(cDirtysock_tag_TagFieldFind(msg->mpTagText, "PING"), 0);
        if (time == 0) {
            LobbyApi_debugPrintf(lobby, "server ICMP timeout\n");
            lobby->mPingFailures++;
            if (lobby->mPingFailures == 3) {
                lobby->mPingFailures = 0;
            } else {
                lobby->mNextPingTime = NetLib_getTick();         // the time in ms
            }
        } else {
            lobby->mLastPing = time;
            lobby->mNextPingTime = NetLib_getTick() + 30000;
            lobby->mPingFailures = 0;
        }
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("dirtysock/lobbyapi", LobbyApi_pingServer);
#ifdef SKIP_ASM
void LobbyApi_pingServer(LobbyApiRefT *lobby) {
    LobbyApi_ping(lobby, "@server", lobby->mAddress, 3000, LobbyApi_onServerPing, 0);
}
#endif

//100%
INCLUDE_ASM("dirtysock/lobbyapi", LobbyApi_update);
#ifdef SKIP_ASM
#define TagFind cDirtysock_tag_TagFieldFind
#define TagNumber cDirtysock_tag_TagFieldGetNumber
#define TagFlags cDirtysock_tag_TagFieldGetFlags
#define TagAddr cDirtysock_tag_TagFieldGetAddr
#define TagString(tag, buffer) cDirtysock_tag_TagFieldGetString(tag, buffer, sizeof(buffer), "")

// Runs the client: timeouts, pings, and each message from the server.
//
// The state goes from 'rdir' (asked which server: '@dir') over 'conn' and 'skey' (waiting for the session key) to
// 'idle', then with the logins to 'acct' and 'auth'. Messages that start with '+' come unasked and keep the lists up
// to date; the one-letter tags are those of the lists' records.
void LobbyApi_update(LobbyApiRefT *lobby) {
    char text[0x100];
    LobbyApiMsgT msg;
    LobbyApiRequestT request;
    char population[0x200];
    int kind;
    int status;
    char *data;
    unsigned int now;
    int len;
    int item;
    int id;

    if (lobby->mpSession == 0) {
        return;
    }
    now = NetSession_getTick(lobby->mpSession);
    if (lobby->mState != 'offl') {
        int late = now - lobby->mStateTime;
        if (lobby->mStateTime != 0 && late > 5000) {        // the game stood still: not the server's fault
            lobby->mTimeout += late;
        }
        if ((int)(lobby->mTimeout - now) < 0) {
            LobbyApi_dropConnection(lobby, 'time', kLOBBYEVENT_DISCONNECTED);
        }
    }
    lobby->mStateTime = now;
    if (lobby->mState == 'term' || lobby->mState == 'offl') {
        return;
    }
    LobbyApi_handlePings(lobby);
    while ((len = NetSession_peek(lobby->mpSession, &kind, &status, &data)) >= 0) {
        lobby->mTimeout = now + 60000;
        if (kind == '~png') {
            if (lobby->mLastPing != 0xFFFFFFFF) {
                cDirtysock_tag_TagFieldDupl(text, sizeof(text), data);
                cDirtysock_tag_TagFieldSetNumber(text, sizeof(text), "TIME", lobby->mLastPing);
                data = text;
                len = -1;
            }
            NetSession_send(lobby->mpSession, kind, status, data, len);
        } else {
            msg.mKind = kind;
            msg.mStatus = status;
            msg.mpTagText = data;
            msg.mType = kLOBBYPROC_ALL;
            if (lobby->mEventProcs[kLOBBYPROC_ALL].pProc != 0) {
                lobby->mEventProcs[kLOBBYPROC_ALL].pProc(lobby, &msg, lobby->mEventProcs[kLOBBYPROC_ALL].pContext);
            }
            LobbyApi_takeRequest(lobby, &request, kind);
            if (request.Callback.pProc != 0) {
                request.Callback.pProc(lobby, &msg, request.Callback.pContext);
            }

            if (lobby->mState == 'rdir') {
                if (kind == '@dir') {
                    int port = NetSession_getStatus(lobby->mpSession, 'lprt');
                    lobby->mLocalAddr = NetSession_getStatus(lobby->mpSession, 'ladr');
                    if (TagFind(data, "DIRECT") == 0) {
                        lobby->mAddress = TagAddr(TagFind(data, "ADDR"), 0);
                        lobby->mPort = TagNumber(TagFind(data, "PORT"), 0);
                    }
                    lobby->mSess = TagNumber(TagFind(data, "SESS"), 0);
                    TagString(TagFind(data, "MASK"), lobby->mMask);
                    NetSession_disconnect(lobby->mpSession);
                    if (lobby->mAddress != 0) {
                        lobby->mState = 'conn';
                        LobbyApi_pingServer(lobby);
                        LobbyApi_debugPrintf(lobby, "connecting to %08x:%d\n", lobby->mAddress, lobby->mPort);
                        NetSession_connect(lobby->mpSession, lobby->mAddress, lobby->mPort);
                        text[0] = 0;
                        cDirtysock_tag_TagFieldSetAddress(text, sizeof(text), "ADDR", lobby->mLocalAddr);
                        cDirtysock_tag_TagFieldSetNumber(text, sizeof(text), "PORT", port);
                        NetSession_send(lobby->mpSession, 'addr', 0, text, -1);
                        break;
                    }
                    TagString(TagFind(data, "DOWN"), lobby->mDownText);
                    lobby->mEventFlags |= kLOBBYEVENT_DOWN;
                }
                kind = 0;
            }

            if (kind == -1 && status == -1) {               // connected
                text[0] = 0;
                cDirtysock_tag_TagFieldSetBinary(text, sizeof(text), "SKEY", "Public Key", 10);
                NetSession_send(lobby->mpSession, 'skey', 0, text, -1);
                lobby->mMore = 1;
                lobby->mState = 'skey';
                kind = 'conn';
                status = 0;
            }
            if (lobby->mState == 'skey' && (kind == 'skey' || kind == 'sele') && status == 0) {
                if (kind == 'skey') {
                    cDirtysock_tag_TagFieldGetBinary(TagFind(data, "SKEY"), lobby->mSessionKey,
                                                     sizeof(lobby->mSessionKey));
                }
                lobby->mEventFlags |= kLOBBYEVENT_CONNECTED;
                lobby->mState = 'idle';
                kind = 'conn';
                status = 0;
                lobby->mNextPingTime = now;
                if (lobby->mEventProcs[kLOBBYPROC_CONNECTION].pProc != 0) {
                    msg.mType = kLOBBYPROC_CONNECTION;
                    msg.mKind = 'conn';
                    msg.mStatus = 0;
                    msg.mpTagText = 0;
                    lobby->mEventProcs[kLOBBYPROC_CONNECTION].pProc(lobby, &msg,
                                                                    lobby->mEventProcs[kLOBBYPROC_CONNECTION].pContext);
                }
            }
            if (kind == -1 && status == NETSESSION_DISCONNECTED && lobby->mState != 'conn') {
                LobbyApi_dropConnection(lobby, NETSESSION_DISCONNECTED, kLOBBYEVENT_DISCONNECTED);
            }

            if (status == 'auth') {                         // not logged in (any more)
                LobbyApi_dropConnection(lobby, 'auth', kLOBBYEVENT_LOGIN);
            }
            if (kind == 'auth' && status == 0) {
                lobby->mState = 'auth';
                lobby->mEventFlags |= kLOBBYEVENT_LOGIN;
                TagString(TagFind(data, "NAME"), lobby->mAccount);
                lobby->mExternalAddr = TagAddr(TagFind(data, "ADDR"), 0);
            }
            if (kind == 'acct' && status == 0) {
                lobby->mState = 'acct';
                lobby->mEventFlags |= kLOBBYEVENT_LOGIN;
            }
            if (kind == 'snap' && --lobby->mPendingSnapshots == 0 && status == 0) {
                lobby->mChannel = TagNumber(TagFind(data, "CHAN"), 0);
            }
            if (kind == 'sele' && status == 0) {
                lobby->mMore = TagNumber(TagFind(data, "MORE"), 0);
                lobby->mSlots = TagNumber(TagFind(data, "SLOTS"), 0);
            }
            if (kind == 'pers' && status == 0) {
                TagString(TagFind(data, "PERS"), lobby->mPersona);
                lobby->mNextPingTime = now;
            }

            if (kind == '+ses') {                           // a game is about to start
                memset(&lobby->mPlay, 0, sizeof(lobby->mPlay));
                TagString(TagFind(data, "NAME"), lobby->mPlay.strName);
                TagString(TagFind(data, "SELF"), lobby->mPlay.strSelf);
                TagString(TagFind(data, "HOST"), lobby->mPlay.strHost);
                TagString(TagFind(data, "OPPO"), lobby->mPlay.strOppo);
                TagString(TagFind(data, "P1"), lobby->mPlay.strP1);
                TagString(TagFind(data, "P2"), lobby->mPlay.strP2);
                TagString(TagFind(data, "P3"), lobby->mPlay.strP3);
                TagString(TagFind(data, "P4"), lobby->mPlay.strP4);
                TagString(TagFind(data, "AUTH"), lobby->mPlay.strAuth);
                lobby->mPlay.iAddr = TagAddr(TagFind(data, "ADDR"), 0);
                lobby->mPlay.iFrom = TagAddr(TagFind(data, "FROM"), 0);
                lobby->mPlay.iSeed = TagNumber(TagFind(data, "SEED"), 0);
                lobby->mPlay.iWhen = cDirtysock_tag_TagFieldGetTime(TagFind(data, "WHEN"), 0);
                lobby->mEventFlags |= kLOBBYEVENT_PLAY;
                if (lobby->mEventProcs[kLOBBYPROC_PLAY].pProc != 0) {
                    msg.mType = kLOBBYPROC_PLAY;
                    msg.mKind = 'play';
                    msg.mpTagText = data;
                    msg.mStatus = 0;
                    lobby->mEventProcs[kLOBBYPROC_PLAY].pProc(lobby, &msg,
                                                              lobby->mEventProcs[kLOBBYPROC_PLAY].pContext);
                }
            }

            if (kind == '+msg') {
                LobbyApiCallbackT *chat = &lobby->mEventProcs[kLOBBYPROC_CHAT];
                if (chat->pProc != 0) {
                    msg.mType = kLOBBYPROC_CHAT;
                    msg.mKind = 'chat';
                    msg.mStatus = 0;
                    msg.mpTagText = data;
                    msg.mStatus = TagFlags(TagFind(data, "F"), 0);
                    if (msg.mStatus & kLOBBYMSG_BROADCAST) {
                        msg.mKind = 'cast';
                    }
                    if (msg.mStatus & kLOBBYMSG_PRIVATE) {
                        msg.mKind = 'priv';
                    }
                    chat->pProc(lobby, &msg, chat->pContext);
                }
            }

            if (kind == '+who') {                           // the player's own persona and room
                int room;
                int count;
                TagString(TagFind(data, "N"), lobby->mPersona);
                lobby->mUserFlags = TagFlags(TagFind(data, "F"), 0);
                room = TagNumber(TagFind(data, "RI"), 0);
                count = TagNumber(TagFind(data, "RT"), 0);
                if (room != lobby->mRoomId) {
                    lobby->mRoomId = room;
                    LobbyApi_setRoomPopulation(lobby, room, count);
                    TagString(TagFind(data, "R"), lobby->mRoomName);
                    lobby->mRoomFlags = TagFlags(TagFind(data, "RF"), 0);
                    lobby->mEventFlags |= kLOBBYEVENT_ROOM;
                    if (lobby->mLists[kLOBBYLIST_USERS].pIndex != 0) {
                        while ((item = HashTable_takeAny(lobby->mLists[kLOBBYLIST_USERS].pIndex)) != 0) {
                            lobbyman_free(SortList_remove(lobby->mLists[kLOBBYLIST_USERS].pList, item));
                        }
                        lobby->mEventFlags |= kLOBBYEVENT_USERS;
                    }
                }
            }

            // a room; without a name it is gone
            if (kind == '+rom' && lobby->mLists[kLOBBYLIST_ROOMS].pIndex != 0) {
                id = TagNumber(TagFind(data, "I"), -1);
                if (id >= 0) {
                    if (TagFind(data, "N") != 0) {
                        LobbyApiRoomT *room = lobbyman_alloc(sizeof(LobbyApiRoomT));
                        memset(room, 0, sizeof(LobbyApiRoomT));
                        room->iId = id;
                        TagString(TagFind(data, "N"), room->strName);
                        TagString(TagFind(data, "H"), room->strHost);
                        room->iFlags = TagFlags(TagFind(data, "F"), -1);
                        room->iAddr = TagAddr(TagFind(data, "A"), 0);
                        room->iCount = TagNumber(TagFind(data, "T"), 0);
                        room->iLimit = TagNumber(TagFind(data, "L"), 0);
                        sprintf(room->strCount, "%d", room->iCount);
                        strcpy(room->strLocked, (room->iFlags & kLOBBYROOM_LOCKED) ? "No" : "Yes");
                        room->strPing[0] = 0;
                        len = TagNumber(TagFind(data, "P"), -1);
                        if (len == 0) {
                            strcpy(room->strPing, "---");
                        } else if (len > 0) {
                            sprintf(room->strPing, "~%dms", len);
                        }
                        item = HashTable_findInt(lobby->mLists[kLOBBYLIST_ROOMS].pIndex, room->iId);
                        if (item != 0) {
                            LobbyApiRoomT *old = SortList_getValue(lobby->mLists[kLOBBYLIST_ROOMS].pList, item);
                            if (old != 0 && old->strPing[0] >= '0' && old->strPing[0] <= '9') {     // measured
                                strcpy(room->strPing, old->strPing);
                            }
                            lobbyman_free(old);
                            SortList_setValue(lobby->mLists[kLOBBYLIST_ROOMS].pList, item, room);
                        } else {
                            HashTable_addInt(lobby->mLists[kLOBBYLIST_ROOMS].pIndex, room->iId,
                                             SortList_add(lobby->mLists[kLOBBYLIST_ROOMS].pList, room));
                        }
                    } else {
                        item = HashTable_findInt(lobby->mLists[kLOBBYLIST_ROOMS].pIndex, id);
                        if (item != 0) {
                            HashTable_removeInt(lobby->mLists[kLOBBYLIST_ROOMS].pIndex, id);
                            lobbyman_free(SortList_remove(lobby->mLists[kLOBBYLIST_ROOMS].pList, item));
                            lobby->mEventFlags |= kLOBBYEVENT_ROOMS;
                        }
                    }
                    lobby->mEventFlags |= kLOBBYEVENT_ROOMS;
                }
            }

            if (kind == '+pop' && lobby->mLists[kLOBBYLIST_ROOMS].pIndex != 0) {        // "room:users room:users ..."
                char *cursor;
                TagString(TagFind(data, "Z"), population);
                cursor = population;
                while (*cursor != 0) {
                    int count;
                    {
                        unsigned int digit;
                        for (id = 0; (digit = (unsigned char)*cursor) - '0' < 10; cursor++) {
                            id = id * 10 + (digit & 0xF);
                        }
                    }
                    if (id == 0) {
                        break;
                    }
                    if (*cursor != 0) {
                        cursor++;
                    }
                    {
                        unsigned int digit;
                        for (count = 0; (digit = (unsigned char)*cursor) - '0' < 10; cursor++) {
                            count = count * 10 + (digit & 0xF);
                        }
                    }
                    if (*cursor != 0) {
                        cursor++;
                    }
                    if (id != lobby->mRoomId) {             // that one '+usr' keeps
                        LobbyApi_setRoomPopulation(lobby, id, count);
                    }
                }
            }

            // a user; without a name they left
            if (kind == '+usr' && lobby->mLists[kLOBBYLIST_USERS].pIndex != 0) {
                id = TagNumber(TagFind(data, "I"), -1);
                if (id >= 0) {
                    if (TagFind(data, "N") != 0) {
                        LobbyApiUserT *user = lobbyman_alloc(sizeof(LobbyApiUserT));
                        memset(user, 0, sizeof(LobbyApiUserT));
                        user->iId = id;
                        TagString(TagFind(data, "N"), user->strName);
                        user->iAddr = TagAddr(TagFind(data, "A"), 0);
                        TagString(TagFind(data, "P"), user->strPing);
                        user->iFlags = TagFlags(TagFind(data, "F"), 0);
                        TagString(TagFind(data, "S"), user->strStat);
                        user->iRank = TagNumber(TagFind(data, "R"), 0);
                        TagString(TagFind(data, "X"), user->strAux);
                        item = HashTable_findInt(lobby->mLists[kLOBBYLIST_USERS].pIndex, user->iId);
                        if (item != 0) {
                            LobbyApiUserT *old = SortList_getValue(lobby->mLists[kLOBBYLIST_USERS].pList, item);
                            *old = *user;
                            SortList_setValue(lobby->mLists[kLOBBYLIST_USERS].pList, item, old);
                            lobbyman_free(user);
                            user = old;
                        } else {
                            HashTable_addInt(lobby->mLists[kLOBBYLIST_USERS].pIndex, user->iId,
                                             SortList_add(lobby->mLists[kLOBBYLIST_USERS].pList, user));
                        }
                        if (user->iFlags & kLOBBYUSER_SELF) {
                            lobby->mUserFlags = user->iFlags;
                        }
                    } else {
                        item = HashTable_findInt(lobby->mLists[kLOBBYLIST_USERS].pIndex, id);
                        if (item != 0) {
                            HashTable_removeInt(lobby->mLists[kLOBBYLIST_USERS].pIndex, id);
                            lobbyman_free(SortList_remove(lobby->mLists[kLOBBYLIST_USERS].pList, item));
                        }
                    }
                    LobbyApi_setRoomPopulation(lobby, lobby->mRoomId, TagNumber(TagFind(data, "T"), 0));
                    lobby->mEventFlags |= kLOBBYEVENT_USERS;
                }
            }

            if (kind == '+rnk' && lobby->mLists[kLOBBYLIST_RANKS].pIndex != 0) {        // no points: off the ranking
                if (TagNumber(TagFind(data, "D"), 0) == -2) {                           // it starts anew
                    while ((item = HashTable_takeAny(lobby->mLists[kLOBBYLIST_RANKS].pIndex)) != 0) {
                        lobbyman_free(SortList_remove(lobby->mLists[kLOBBYLIST_RANKS].pList, item));
                    }
                } else {
                    LobbyApiRankT *rank = lobbyman_alloc(sizeof(LobbyApiRankT));
                    rank->iRank = 0;
                    rank->iPoints = TagNumber(TagFind(data, "A"), 0);
                    TagString(TagFind(data, "N"), rank->strName);
                    TagString(TagFind(data, "S"), rank->strStat);
                    if (rank->iPoints >= kLOBBY_MAXPOINTS) {
                        rank->iPoints = kLOBBY_MAXPOINTS - 1;
                    }
                    item = HashTable_findString(lobby->mLists[kLOBBYLIST_RANKS].pIndex, rank->strName);
                    if (item == 0 && rank->iPoints > 0) {
                        HashTable_addString(lobby->mLists[kLOBBYLIST_RANKS].pIndex, rank->strName,
                                            SortList_add(lobby->mLists[kLOBBYLIST_RANKS].pList, rank));
                    } else if (item != 0) {
                        if (rank->iPoints > 0) {
                            LobbyApiRankT *old = SortList_getValue(lobby->mLists[kLOBBYLIST_RANKS].pList, item);
                            *old = *rank;
                            SortList_setValue(lobby->mLists[kLOBBYLIST_RANKS].pList, item, old);
                        } else {
                            lobbyman_free(SortList_remove(lobby->mLists[kLOBBYLIST_RANKS].pList,
                                    HashTable_removeString(lobby->mLists[kLOBBYLIST_RANKS].pIndex, rank->strName)));
                        }
                        lobbyman_free(rank);
                    } else {
                        lobbyman_free(rank);
                    }
                }
                lobby->mEventFlags |= kLOBBYEVENT_RANKS;
            }
            if (kind == '+snp' && lobby->mChannel >= kLOBBYLIST_SNAPSHOT0 && lobby->mChannel < kLOBBYLIST_COUNT &&
                lobby->mLists[lobby->mChannel].pIndex != 0) {
                LobbyApiRankT *rank = lobbyman_alloc(sizeof(LobbyApiRankT));
                rank->iRank = TagNumber(TagFind(data, "R"), 0);
                rank->iPoints = TagNumber(TagFind(data, "P"), 0);
                TagString(TagFind(data, "N"), rank->strName);
                TagString(TagFind(data, "S"), rank->strStat);
                if (rank->iPoints >= kLOBBY_MAXPOINTS) {
                    rank->iPoints = kLOBBY_MAXPOINTS - 1;
                }
                item = HashTable_findString(lobby->mLists[lobby->mChannel].pIndex, rank->strName);
                if (item == 0) {
                    int added = SortList_add(lobby->mLists[lobby->mChannel].pList, rank);
                    HashTable_addString(lobby->mLists[lobby->mChannel].pIndex, rank->strName, added);
                } else {
                    LobbyApiRankT *old = SortList_getValue(lobby->mLists[lobby->mChannel].pList, item);
                    *old = *rank;
                    SortList_setValue(lobby->mLists[lobby->mChannel].pList, item, old);
                    lobbyman_free(rank);
                }
                lobby->mEventFlags |= kLOBBYEVENT_RANKS;
            }

            if ((kind == 'move' || kind == 'room') && status == 0) {                    // the room that was left
                int left = TagNumber(TagFind(data, "LIDENT"), -1);
                if (left >= 0) {
                    LobbyApi_setRoomPopulation(lobby, left, TagNumber(TagFind(data, "LCOUNT"), 0));
                }
            }
            if (kind == 'move') {
                int room = TagNumber(TagFind(data, "IDENT"), 0);
                int count = TagNumber(TagFind(data, "COUNT"), 0);
                if (room != lobby->mRoomId) {
                    lobby->mRoomId = room;
                    LobbyApi_setRoomPopulation(lobby, room, count);
                    TagString(TagFind(data, "NAME"), lobby->mRoomName);
                    lobby->mRoomFlags = TagFlags(TagFind(data, "FLAGS"), 0);
                    lobby->mEventFlags |= kLOBBYEVENT_ROOM;
                    if (lobby->mLists[kLOBBYLIST_USERS].pIndex != 0) {
                        while ((item = HashTable_takeAny(lobby->mLists[kLOBBYLIST_USERS].pIndex)) != 0) {
                            lobbyman_free(SortList_remove(lobby->mLists[kLOBBYLIST_USERS].pList, item));
                        }
                        lobby->mEventFlags |= kLOBBYEVENT_USERS;
                    }
                }
            }
        }
        NetSession_recv(lobby->mpSession, 0, 0, 0, 0);
    }
    LobbyApi_notifyListChanges(lobby);
    if (lobby->mNextPingTime != 0 && lobby->mNextPingTime <= now) {
        LobbyApi_pingServer(lobby);
        lobby->mNextPingTime = now + 30000;
    }
}
#endif

//100%
INCLUDE_ASM("dirtysock/lobbyapi", LobbyApi_parseDecimal);
#ifdef SKIP_ASM
// Returns the first character behind the number.
unsigned char *LobbyApi_parseDecimal(unsigned char *str, int *value) {
    unsigned int digit;

    *value = 0;
    while ((digit = *str) - '0' < 10) {
        str++;
        *value = *value * 10 + (digit & 0xF);
    }
    return str;
}
#endif

//100%
INCLUDE_ASM("dirtysock/lobbyapi", LobbyApi_secondsToCalendar);
#ifdef SKIP_ASM
// The C library's struct tm.
struct DirtyTimeT {
    int sec;
    int min;
    int hour;
    int mday;
    int mon;                            // from 0
    int year;                           // from 1900
    int wday;                           // not set here
    int yday;
    int isdst;
};

// Seconds since 1970 to a date (gmtime).
struct DirtyTimeT *LobbyApi_secondsToCalendar(struct DirtyTimeT *date, int64_t seconds) {
    int days;
    int rest;
    int year = 1970;
    int yearDays;
    int *monthDays;

    days = (unsigned int)seconds / 86400;
    rest = (unsigned int)seconds % 86400;
    date->sec = rest % 60;
    rest /= 60;
    date->min = rest % 60;
    date->hour = rest / 60;
    for (;;) {
        int guess;

        yearDays = ((year & 3) == 0 && (year % 100 != 0 || year % 400 == 0)) ? 366 : 365;
        if (days < yearDays) {
            break;
        }
        guess = year + days / 366;      // never too late
        if (guess == year) {
            guess++;
        }
        days -= (guess - year) * 365;
        days += ((year - 1) / 4 - (year - 1) / 100 + (year - 1) / 400);
        days -= ((guess - 1) / 4 - (guess - 1) / 100 + (guess - 1) / 400);
        year = guess;
    }
    date->year = year - 1900;
    date->yday = days;
    date->mon = 0;
    monthDays = LobbyApi_monthDaysTable + (yearDays & 1) * 12;      // the leap years' come first
    while (days >= *monthDays) {
        days -= *monthDays;
        monthDays++;
        date->mon++;
    }
    date->mday = days + 1;
    date->isdst = 0;
    return date;
}
#endif

//100%
INCLUDE_ASM("dirtysock/lobbyapi", LobbyApi_calendarToSeconds);
#ifdef SKIP_ASM
// A date to seconds since 1970: looks for the second that has it. 0 for a date that is none.
ulong LobbyApi_calendarToSeconds(int *key) {
    struct DirtyTimeT *wanted = (struct DirtyTimeT *)key;
    struct DirtyTimeT date;
    unsigned int low = 0;
    unsigned int high = 0xFFFFFFFF;
    unsigned int middle;
    int diff;

    while (low <= high) {
        middle = (low + high) >> 1;
        LobbyApi_secondsToCalendar(&date, middle);
        if ((diff = date.year - wanted->year) != 0 || (diff = date.mon - wanted->mon) != 0 ||
            (diff = date.mday - wanted->mday) != 0 || (diff = date.hour - wanted->hour) != 0 ||
            (diff = date.min - wanted->min) != 0 || (diff = date.sec - wanted->sec) != 0) {
            if (diff > 0) {
                high = middle - 1;
            } else {
                low = middle + 1;
            }
        } else {
            break;
        }
    }
    if (diff != 0) {
        return 0;
    }
    return middle;
}
#endif

//100%
INCLUDE_ASM("dirtysock/lobbyapi", func_003EB190);
#ifdef SKIP_ASM
// Nothing calls it.
int func_003EB190(void) {
    return 0;
}
#endif
