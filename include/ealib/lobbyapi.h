#ifndef EALIB_LOBBYAPI_H
#define EALIB_LOBBYAPI_H

// LobbyApiRefT: the state of DirtySock's LobbyApi (C), the client for EA's online lobby server: the login / account /
// persona commands, the room / user / rank lists, the request queue, server pings and the event routines LobbyMan
// installs. LobbyMan (online/lobbyman.h) owns one as mpLobbyApi: LobbyMan::createLobbyApi creates it with LobbyApi_create (0x550
// bytes from lobbyman_alloc, zero-filled) and registers its handlers with LobbyApi_setEventRoutine. Retail code: unit
// dirtysock/lobbyapi, NetGameUtil_queryStatus .. LobbyApi_secondsToCalendar (the LobbyApi part of the unit). EA
// source: DirtySock lobbyapi.c
// (retail's "lobbyapi" label); no On Tour / preview layout.
//
// Name: DirtySock's LobbyApiRefT, from the July 2003 preview's mangled LobbyMan callbacks (on*__8LobbyManP12LobbyApiMsgT
// P12LobbyApiRefTP12LobbyApiMsgTPv: the callbacks receive the LobbyApiRefT*) together with retail's data flow:
// LobbyMan::createLobbyApi stores LobbyApi_create's result at LobbyMan +0x54, the member include/online/lobbyman.h types as
// LobbyApiRefT* mpLobbyApi, and the LobbyApi functions all take it first. Member names are ours, from retail use
// (the DirtySock tag / FourCC each field carries is quoted); the records of its lists carry the names of the tags
// they are read from.
//
// C struct, flat. Evidence tags: [R] the create function LobbyApi_create; [U] retail use.

#include "layout.h"
#include "common.h"

struct Md5Ctx;
struct sCipherState;

// C units (dirtysock/lobbyapi.c) name the type without the struct keyword (the CHECK lines below need it too).
#ifndef __cplusplus
typedef struct LobbyApiRefT LobbyApiRefT;
#endif

struct LobbyApiMsgT;
struct LobbyApiRefT;
struct HashTableT;
struct SortListT;
struct sSess;
struct PingRpcT;

#ifndef __cplusplus
typedef struct LobbyApiPlayT LobbyApiPlayT;
typedef struct LobbyApiListT LobbyApiListT;
typedef struct LobbyApiCallbackT LobbyApiCallbackT;
typedef struct LobbyApiRequestT LobbyApiRequestT;
typedef struct LobbyApiRoomT LobbyApiRoomT;
typedef struct LobbyApiUserT LobbyApiUserT;
typedef struct LobbyApiRankT LobbyApiRankT;
#endif

typedef void (*LobbyApiProcT)(struct LobbyApiRefT* lobby, struct LobbyApiMsgT* msg, void* context);

// The lists a lobby keeps (names ours). The snapshots are of the ranking, asked for with 'snap'.
enum eLobbyApiList { kLOBBYLIST_ROOMS = 0, kLOBBYLIST_USERS = 1, kLOBBYLIST_RANKS = 2, kLOBBYLIST_NAMES = 3,
                     kLOBBYLIST_SNAPSHOT0 = 4, kLOBBYLIST_COUNT = 8 };

// LobbyApiRefT::mEventProcs (names ours).
enum eLobbyApiProc { kLOBBYPROC_ALL = 0, kLOBBYPROC_CHAT = 1, kLOBBYPROC_LIST = 2, kLOBBYPROC_CONNECTION = 3,
                     kLOBBYPROC_PLAY = 4 };

// LobbyApiRefT::mEventFlags: what has changed since LobbyApi_takeEvent last took it (names ours).
enum eLobbyApiEvent {
    kLOBBYEVENT_CONNECTED = 0x1, kLOBBYEVENT_LOGIN = 0x2, kLOBBYEVENT_ROOM = 0x8, kLOBBYEVENT_ROOMS = 0x20,
    kLOBBYEVENT_USERS = 0x40, kLOBBYEVENT_RANKS = 0x80, kLOBBYEVENT_PLAY = 0x200, kLOBBYEVENT_DOWN = 0x400,
    kLOBBYEVENT_DISCONNECTED = 0x800
};

enum { kLOBBY_MAXPOINTS = 0x2000 };         // the ranking counts below this

// Flags the server sends with a room, a user or a message (names ours).
enum { kLOBBYROOM_LOCKED = 0x10000, kLOBBYUSER_SELF = 0x200000, kLOBBYMSG_BROADCAST = 0x4,
        kLOBBYMSG_PRIVATE = 0x10000 };

struct LobbyApiListT {
    struct HashTableT* pIndex;          // 0x00 the items of pList by id or name; 0: closed
    struct SortListT* pList;            // 0x04
    LobbyApiProcT pProc;                // 0x08 told when the list has changed
    void* pContext;                     // 0x0C
    int unk_10;                         // 0x10
};

struct LobbyApiCallbackT {
    LobbyApiProcT pProc;                // 0x0
    void* pContext;                     // 0x4
};

// A command or a ping that waits for its answer.
struct LobbyApiRequestT {
    int iId;                            // 0x00
    int iKind;                          // 0x04 the command, or 'ping'
    int iAddr;                          // 0x08 a ping's: whom it went to
    int iTimeout;                       // 0x0C a ping's: NetSession_getTick's time
    int unk_10[2];                      // 0x10
    char strName[0x20];                 // 0x18 a ping's
    LobbyApiCallbackT Callback;         // 0x38
    LobbyApiRequestT* pNext;            // 0x40
};

CHECK_OFFSET(LobbyApiRequestT, strName, 0x18);
CHECK_OFFSET(LobbyApiRequestT, Callback, 0x38);
CHECK_SIZE(LobbyApiRequestT, 0x44);

// The game session the server has made ('+ses').
struct LobbyApiPlayT {
    char strName[0x20];                 // 0x00 NAME
    char strSelf[0x20];                 // 0x20 SELF
    char strHost[0x20];                 // 0x40 HOST
    char strOppo[0x20];                 // 0x60 OPPO
    char strP1[0x10];                   // 0x80 P1 .. P4
    char strP2[0x10];                   // 0x90
    char strP3[0x10];                   // 0xA0
    char strP4[0x10];                   // 0xB0
    int iAddr;                          // 0xC0 ADDR
    int iFrom;                          // 0xC4 FROM
    int iSeed;                          // 0xC8 SEED
    int iWhen;                          // 0xCC WHEN; 0: no session
    char strAuth[0x40];                 // 0xD0 AUTH
};

CHECK_OFFSET(LobbyApiPlayT, iAddr, 0xC0);
CHECK_SIZE(LobbyApiPlayT, 0x110);

// An entry of the room list.
struct LobbyApiRoomT {
    int iId;                            // 0x00 I
    int unk_04;                         // 0x04
    int iFlags;                         // 0x08 F
    int iLimit;                         // 0x0C L
    int iCount;                         // 0x10 T
    char strCount[4];                   // 0x14 iCount as text
    char strLocked[4];                  // 0x18 "No" or "Yes"
    char strName[0x20];                 // 0x1C N
    char strHost[0x20];                 // 0x3C H
    char strPing[8];                    // 0x5C "~20ms" as the server says, "20ms" once measured
    int iAddr;                          // 0x64 A
};

CHECK_OFFSET(LobbyApiRoomT, strPing, 0x5C);
CHECK_SIZE(LobbyApiRoomT, 0x68);

// An entry of the user list.
struct LobbyApiUserT {
    int iId;                            // 0x00 I
    int iFlags;                         // 0x04 F
    char strName[0x20];                 // 0x08 N
    char strPing[8];                    // 0x28 P
    int iAddr;                          // 0x30 A
    int iRank;                          // 0x34 R
    char strStat[0x80];                 // 0x38 S
    char strAux[0x80];                  // 0xB8 X
};

CHECK_SIZE(LobbyApiUserT, 0x138);

// An entry of the ranking or of a snapshot of it.
struct LobbyApiRankT {
    int iPoints;                        // 0x00 1..8191; 0: to be dropped
    int iRank;                          // 0x04
    char strName[0x20];                 // 0x08 N
    char strStat[0x80];                 // 0x28 S
};

CHECK_SIZE(LobbyApiRankT, 0xA8);

struct LobbyApiRefT {
    struct sSess* mpSession;            // 0x000 [R] create: NetSession_create(0x8000) (the packet session, as in
                                        //       BuddyApiRefT); [U] LobbyApi_disconnect and LobbyApi_connect disconnect it
                                        //       (NetSession_disconnect), LobbyApi_connect connects it (NetSession_connect),
                                        //       LobbyApi_sendCommand / LobbyApi_ping send on it (NetSession_send); LobbyApi_handlePings
                                        //       reads it
    struct PingRpcT* mpPing;            // 0x004 (name ours) [R] create: PingRpc_create() (the ping block,
                                        //       PingRpc_pollResponse's view); [U] LobbyApi_handlePings / LobbyApi_ping read it
    int mEventFlags;                    // 0x008 [U] LobbyApi_dropConnection ORs its flags in; LobbyApi_takeEvent reads and updates
                                        //       them; LobbyApi_update
    int mState;                         // 0x00C [U] FourCC state: 'offl' (LobbyApi_disconnect), 'rdir' (LobbyApi_connect),
                                        //       'term' (LobbyApi_dropConnection); LobbyApi_sendCommand / LobbyApi_ping test it; 'stat'
                                        //       query (LobbyApi_getStatus)
    int mTimeout;                       // 0x010 [U] LobbyApi_connect: now + 120000; LobbyApi_update tests and updates it
    int mStateTime;                     // 0x014 [U] LobbyApi_connect: now; LobbyApi_update
    int mNextPingTime;                  // 0x018 [U] LobbyApi_resetServerPing 0, LobbyApi_onServerPing schedules it; LobbyApi_update
    unsigned int mLastPing;             // 0x01C [U] LobbyApi_resetServerPing -1 (none), LobbyApi_onServerPing stores a
                                        //       ping result (sent
                                        //       in '~png' replies)
    int mPingFailures;                  // 0x020 [U] LobbyApi_resetServerPing 0, LobbyApi_onServerPing counts server ping timeouts
    char mSessionKey[0x10];             // 0x024 [U] LobbyApi_sendCommand: empty = no session key (lb of the first byte)
    char mTags[0x100];                  // 0x034 [R] create: the default tags (TagFieldDupl / TagFieldSetString of its
                                        //       tag string); [U] LobbyApi_connect sends them with '@dir', LobbyApi_sendCommand
                                        //       merges them into commands
    char mAccount[0x40];                // 0x134 [U] the account name from the login reply ('user' / 'acct' query,
                                        //       LobbyApi_getText)
    char mPersona[0x40];                // 0x174 [U] the persona ('pers' query, LobbyApi_getText)
    int mUserFlags;                     // 0x1B4 (name ours) [U] LobbyApi_update: the '+who' reply's F flags, or the flags
                                        //       of the own '+usr' record (bit 0x200000)
    int mRoomId;                        // 0x1B8 (name ours) [U] LobbyApi_update: the room id ('+who' RI, 'move' IDENT);
                                        //       a change calls LobbyApi_setRoomPopulation
    int mRoomFlags;                     // 0x1BC [U] the room flags ('rflg' query, LobbyApi_getStatus); LobbyApi_update stores
                                        //       them
    char mRoomName[0x40];               // 0x1C0 [U] the room name ('room' query, LobbyApi_getText)
    LobbyApiPlayT mPlay;                // 0x200 [U] the game session ('play' query, LobbyApi_getText), from the '+ses'
                                        //      push
    LobbyApiListT mLists[8];            // 0x310 [U] eLobbyApiList
    int mPort;                          // 0x3B0 [U] LobbyApi_connect stores the port; LobbyApi_update / LobbyApi_pingServer
    int mAddress;                       // 0x3B4 [U] LobbyApi_connect stores the server address; LobbyApi_pingServer pings it
    char mDownText[0x100];              // 0x3B8 [U] the server-down message: LobbyApi_connect clears it, LobbyApi_getText
                                        //       ('down') returns it
    int mSess;                          // 0x4B8 [U] the SESS number of the '@dir' reply (LobbyApi_update); LobbyApi_sendCommand
                                        //       sends it as MASK
    char mMask[0x40];                   // 0x4BC [U] the MASK text of the '@dir' reply (LobbyApi_sendCommand encrypts PASS with
                                        //       it)
    int mExternalAddr;                  // 0x4FC [U] 'extn' query (LobbyApi_getStatus); LobbyApi_update
    int mLocalAddr;                     // 0x500 [U] 'locl' query (LobbyApi_getStatus); LobbyApi_update
    int mMore;                          // 0x504 [U] 'more' query (LobbyApi_getStatus): the 'sele' reply's MORE
    int mChannel;                       // 0x508 (name ours) [U] LobbyApi_sendCommand clears it; LobbyApi_update stores the
                                        //       'snap' reply's CHAN, the list slot (4..7) its '+snp' ranks go to
    int mPendingSnapshots;              // 0x50C [U] LobbyApi_connect 0, LobbyApi_sendCommand counts; LobbyApi_update
    int mSlots;                         // 0x510 [U] 'slot' query (LobbyApi_getStatus): the 'sele' reply's SLOTS
    LobbyApiCallbackT mEventProcs[5];   // 0x514 [U] eLobbyApiProc; set by LobbyApi_setEventRoutine
    LobbyApiRequestT* mpRequests;       // 0x53C [U] the commands and pings that wait for an answer, commands first
    int mPingsOutstanding;              // 0x540 [U] LobbyApi_disconnect 0; LobbyApi_ping counts; LobbyApi_takePing decrements
    void* mpDebugData;                  // 0x544 [R] create's 2nd argument; [U] LobbyApi_debugPrintf passes it to mpDebugProc
    void (*mpDebugProc)(void*, const char*);// 0x548 [R] create's 3rd argument; [U] LobbyApi_debugPrintf calls it with the
                                        //       formatted text
    int mRequestId;                     // 0x54C [U] LobbyApi_queueRequest numbers request records from it; LobbyApi_disconnect 0
};

CHECK_OFFSET(LobbyApiRefT, mpSession, 0x000);
CHECK_OFFSET(LobbyApiRefT, mpPing, 0x004);
CHECK_OFFSET(LobbyApiRefT, mEventFlags, 0x008);
CHECK_OFFSET(LobbyApiRefT, mState, 0x00C);
CHECK_OFFSET(LobbyApiRefT, mTimeout, 0x010);
CHECK_OFFSET(LobbyApiRefT, mStateTime, 0x014);
CHECK_OFFSET(LobbyApiRefT, mNextPingTime, 0x018);
CHECK_OFFSET(LobbyApiRefT, mLastPing, 0x01C);
CHECK_OFFSET(LobbyApiRefT, mPingFailures, 0x020);
CHECK_OFFSET(LobbyApiRefT, mSessionKey, 0x024);
CHECK_OFFSET(LobbyApiRefT, mTags, 0x034);
CHECK_OFFSET(LobbyApiRefT, mAccount, 0x134);
CHECK_OFFSET(LobbyApiRefT, mPersona, 0x174);
CHECK_OFFSET(LobbyApiRefT, mUserFlags, 0x1B4);
CHECK_OFFSET(LobbyApiRefT, mRoomId, 0x1B8);
CHECK_OFFSET(LobbyApiRefT, mRoomFlags, 0x1BC);
CHECK_OFFSET(LobbyApiRefT, mRoomName, 0x1C0);
CHECK_OFFSET(LobbyApiRefT, mPlay, 0x200);
CHECK_OFFSET(LobbyApiRefT, mLists, 0x310);
CHECK_OFFSET(LobbyApiRefT, mPort, 0x3B0);
CHECK_OFFSET(LobbyApiRefT, mAddress, 0x3B4);
CHECK_OFFSET(LobbyApiRefT, mDownText, 0x3B8);
CHECK_OFFSET(LobbyApiRefT, mSess, 0x4B8);
CHECK_OFFSET(LobbyApiRefT, mMask, 0x4BC);
CHECK_OFFSET(LobbyApiRefT, mExternalAddr, 0x4FC);
CHECK_OFFSET(LobbyApiRefT, mLocalAddr, 0x500);
CHECK_OFFSET(LobbyApiRefT, mMore, 0x504);
CHECK_OFFSET(LobbyApiRefT, mChannel, 0x508);
CHECK_OFFSET(LobbyApiRefT, mPendingSnapshots, 0x50C);
CHECK_OFFSET(LobbyApiRefT, mSlots, 0x510);
CHECK_OFFSET(LobbyApiRefT, mEventProcs, 0x514);
CHECK_OFFSET(LobbyApiRefT, mpRequests, 0x53C);
CHECK_OFFSET(LobbyApiRefT, mPingsOutstanding, 0x540);
CHECK_OFFSET(LobbyApiRefT, mpDebugData, 0x544);
CHECK_OFFSET(LobbyApiRefT, mpDebugProc, 0x548);
CHECK_OFFSET(LobbyApiRefT, mRequestId, 0x54C);
CHECK_SIZE(LobbyApiRefT, 0x550);

// LobbyApiMsgT (0x10): the event LobbyApi hands to the routines LobbyMan installs (LobbyApi_setEventRoutine): the routine is
// called as (LobbyApiRefT*, LobbyApiMsgT*, context). Name: DirtySock's, from the July 2003 preview's mangled LobbyMan
// callbacks (on*__8LobbyManP12LobbyApiMsgT, e.g. onauthentication / onchatmsg / onplaymsg / onPingReceived, and
// LobbyFunctor's invoke(LobbyApiRefT*, LobbyApiMsgT*, void*)); [R] LobbyApi builds it as four words on the stack
// (LobbyApi_dropConnection: {3, 'disc', reason, 0}); [U] every LobbyMan handler reads the reply's tag text at 0xC (TagFieldFind),
// onchatmsg switches on 0x4, most handlers test the status at 0x8. Member names are not known (no DirtySock source or
// On Tour LobbyApi here).
#ifndef __cplusplus
typedef struct LobbyApiMsgT LobbyApiMsgT;
#endif

struct LobbyApiMsgT {
    int mType;                          // 0x0 [R] LobbyApi_dropConnection: 3 (the event type); LobbyApi_handlePings's ping events 0
                                        //     (name ours)
    int mKind;                          // 0x4 [R] the event kind, a FourCC ('disc'); [U] onchatmsg switches on it
                                        //     (name ours)
    int mStatus;                        // 0x8 [R] LobbyApi_dropConnection: the reason code; [U] the handlers' status test (0 =
                                        //     success) (name ours)
    char* mpTagText;                    // 0xC [U] the reply's tag text (cDirtysock_tag_TagFieldFind's source); 0 in
                                        //     LobbyApi_dropConnection's event (name ours)
};

CHECK_OFFSET(LobbyApiMsgT, mType, 0x0);
CHECK_OFFSET(LobbyApiMsgT, mKind, 0x4);
CHECK_OFFSET(LobbyApiMsgT, mStatus, 0x8);
CHECK_OFFSET(LobbyApiMsgT, mpTagText, 0xC);
CHECK_SIZE(LobbyApiMsgT, 0x10);

#ifdef __cplusplus
extern "C" {
#endif
extern char* LobbyMd5_hexDigits;
extern int LobbyApi_monthDaysTable[];
extern int LobbyCrypt_sharedStateKeyedFlag;
extern int LobbyUtil_timeZoneOffset;
extern unsigned int LobbyCrypt_crcTable[];
extern unsigned int LobbyUtil_hashRangeHigh;
extern unsigned int LobbyUtil_hashRangeLow;

int LobbyApi_cancelCallbacks(struct LobbyApiRefT* lobby, int id);
int LobbyApi_pickRoom(struct LobbyApiRefT* lobby, int limit, unsigned int mask, unsigned int val, char* name, int def);
int LobbyApi_takeEvent(struct LobbyApiRefT* lobby);
int LobbyCrypt_encodeText(
        char* out, int n, unsigned char* in, unsigned char* cipherKey, int cipherKeyLen, int cipherRounds);
short LobbyUtil_findCodeName(void* self, int key, short* list, int n, char* x, int y);
ulong LobbyApi_calendarToSeconds(int* key);
void LobbyApi_debugPrintf(struct LobbyApiRefT* lobby, const char* fmt, ...);
void LobbyApi_dropConnection(struct LobbyApiRefT* lobby, int reason, int flags);
void LobbyApi_handlePings(struct LobbyApiRefT* lobby);
void LobbyApi_onServerPing(struct LobbyApiRefT* lobby, struct LobbyApiMsgT* msg, void* context);
void LobbyApi_pingServer(struct LobbyApiRefT* lobby);
void LobbyApi_printMessage(struct LobbyApiRefT* lobby, struct LobbyApiMsgT* msg);
void LobbyApi_resetServerPing(struct LobbyApiRefT* lobby);
void LobbyApi_setRoomPopulation(struct LobbyApiRefT* lobby, int roomId, int population);
void LobbyCrypt_apply(struct sCipherState* cipherState, unsigned char* buf, int n);
void LobbyCrypt_setKey(struct sCipherState* cipherState, unsigned char* key, int klen, int rounds);
void LobbyMd5_init(unsigned int* md5Ctx);
void LobbyMd5_transform(struct Md5Ctx* ctx);
struct LobbyApiRequestT* LobbyApi_queueRequest(struct LobbyApiRefT* lobby, int kind, LobbyApiProcT pProc,
                                               void* context);
#ifdef __cplusplus
}
#endif

#ifndef __cplusplus
int LobbyApi_ping(LobbyApiRefT* lobby, char* name, int addr, int timeout, LobbyApiProcT pProc, void* context);
int LobbyApi_takeRequest(LobbyApiRefT* lobby, LobbyApiRequestT* request, int kind);
void LobbyApi_disconnect(LobbyApiRefT* lobby);
#endif

#endif /* EALIB_LOBBYAPI_H */
