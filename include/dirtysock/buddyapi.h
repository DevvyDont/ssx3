#ifndef DIRTYSOCK_BUDDYAPI_H
#define DIRTYSOCK_BUDDYAPI_H

// DirtySock's client for EA's buddy server: the login, the player's presence (what the others are told), the roster of
// buddies and blocked players, and messages. BuddyMan (online/buddyman.h) owns one. The type names are DirtySock's,
// from the July 2003 preview's symbols; most member names are ours, from use.
//
// A packet is a kind of four letters, a code and tags (dirtysock/tags.h):
//   AUTH the login, DISC goodbye, PING, PSET our presence, PGET someone's, PADD / PDEL ask for someone's or stop,
//   RGET ask for a list, ROST an entry of it, RADD / RDEL add to a list or take away, SEND a message, RECV one for us,
//   ADMN one from the server's people.

#include "layout.h"

struct BuddyApiMsgT;
struct BuddyApiRefT;
struct HashTableT;
struct HostentT;
struct NetSessionT;
struct SortListT;
struct tBuddyRosterEntry;

#ifndef __cplusplus
typedef struct BuddyApiMsgT BuddyApiMsgT;
typedef struct BuddyApiRefT BuddyApiRefT;
typedef struct BuddyApiRequestT BuddyApiRequestT;
typedef struct tBuddyRosterEntry tBuddyRosterEntry;
#endif

typedef void BuddyApiProcT(struct BuddyApiRefT* buddy, struct BuddyApiMsgT* msg, void* data);
typedef void BuddyApiDebugT(void* data, const char* text);

enum {
    kBUDDY_IDLE = 0,
    kBUDDY_CONNECTING = 1,
    kBUDDY_NOSERVER = 2,            // the server's name isn't known
    kBUDDY_TIMEDOUT = 3,
    kBUDDY_ONLINE = 5,
    kBUDDY_LOST = 6
};

enum { kBUDDYREQ_ADD, kBUDDYREQ_DELETE, kBUDDYREQ_SEND, kBUDDYREQ_COUNT };

#define BUDDY_ERR_NOTFOUND (-2)
#define BUDDY_ERR_REFUSED (-3)
#define BUDDY_ERR_TIMEOUT (-4)

// What a callback gets.
struct BuddyApiMsgT {
    int mKind;                      // 0x0 'conn', 'auth', 'rost', 'endr', 'addu', 'delu', 'send', 'chat' or 'admn'
    int mType;                      // 0x4 the packet's kind; for 'conn' the state (kBUDDY_*)
    int mCode;                      // 0x8 the packet's code: 0, or what went wrong
    char* mpTagText;                // 0xC the packet's tags; for 'rost' the list, for 'addu' the entry
};

CHECK_SIZE(BuddyApiMsgT, 0x10);

struct BuddyApiRequestT {
    int mKind;                      // 'addu', 'delu' or 'send'
    int mSeq;                       // the packet's ID; the answer has the same one
    unsigned int mDeadline;         // 0: none
    void* mpData;
    BuddyApiProcT* mpProc;          // 0: nothing is waited for
};

// tBuddyRosterEntry::mFlags (names ours).
enum {
    kRosterFlag_Buddy = 0x4,
    kRosterFlag_Blocked = 0x200,
    kRosterFlag_HasProduct = 0x2000,        // the presence came with a PROD tag
    kRosterFlag_AddPending = 0x10000,       // the server hasn't answered the RADD yet
    kRosterFlag_Temp = 0x100000,
    kRosterFlag_WatchPresence = 0x800000    // the server is asked for the player's presence
};

// An entry of the roster (names ours).
struct tBuddyRosterEntry {
    char mName[0x20];                   // 0x00
    char mGroup[0x20];                  // 0x20
    char mProduct[0x14];                // 0x40 the game the player is in
    char mPresence[0x50];               // 0x54 what that game says about it: tags, as BuddyMan::setPresence writes them
    char mLanguage[3];                  // 0xA4
    char mShow;                         // 0xA7 0 offline, 1 online, 2 away, 3 away for long, 4 busy, 5 passive
    int mFlags;                         // 0xA8 kRosterFlag_*
    int mAddSeq;                        // 0xAC the mSeq of the request that adds it
    int unk_B0[2];
};

CHECK_OFFSET(tBuddyRosterEntry, mPresence, 0x54);
CHECK_OFFSET(tBuddyRosterEntry, mFlags, 0xA8);
CHECK_SIZE(tBuddyRosterEntry, 0xB8);

struct BuddyApiRefT {
    struct HostentT* mpHostLookup;      // 0x000 while the server's name is looked up
    struct NetSessionT* mpSession;      // 0x004
    int mState;                         // 0x008 kBUDDY_*
    unsigned int mConnectDeadline;      // 0x00C 0: none
    int mPort;                          // 0x010
    int mRequestSeq;                    // 0x014 the last request's
    int mAllowDottedNames;              // 0x018 0: names with a '.' are refused
    int mProductKey;                    // 0x01C 'ssx3'
    char unk_020[0x20];                 // 0x020
    char mProdText[0x100];              // 0x040 the presence's PROD
    char mStatText[0x100];              // 0x140 its STAT: a text for each language
    char mPresence[0x80];               // 0x240 its other tags, RSRC and SHOW
    unsigned int mPresenceSendTime;     // 0x2C0 0: the server has it
    int mLastShow;                      // 0x2C4
    char mPresText[0x40];               // 0x2C8 the login's PRES
    int mNumLangs;                      // 0x308
    short mLangs[4];                    // 0x30C two letters each
    char mProduct[0x40];                // 0x314
    char mVersion[0x40];                // 0x354
    char mAuthText[0x100];              // 0x394 the login, until there is a connection
    char mResource[0x10];               // 0x494 our game's name on the server
    struct HashTableT* mpNameTable;     // 0x4A4 the roster's items by name
    struct SortListT* mpRoster;         // 0x4A8 of tBuddyRosterEntry
    void* mpRecvData;                   // 0x4AC
    BuddyApiProcT* mpRecvProc;          // 0x4B0
    void* mpRosterData;                 // 0x4B4
    BuddyApiProcT* mpRosterProc;        // 0x4B8
    int mBlockedLeft;                   // 0x4BC the entries of the blocked players' list that are still to come
    void* mpConnectData;                // 0x4C0
    BuddyApiProcT* mpConnectProc;       // 0x4C4
    struct BuddyApiRequestT mRequests[kBUDDYREQ_COUNT];     // 0x4C8
    void* mpDebugData;                  // 0x504
    BuddyApiDebugT* mpDebugProc;        // 0x508
};

CHECK_OFFSET(BuddyApiRefT, mProdText, 0x040);
CHECK_OFFSET(BuddyApiRefT, mPresText, 0x2C8);
CHECK_OFFSET(BuddyApiRefT, mpNameTable, 0x4A4);
CHECK_OFFSET(BuddyApiRefT, mRequests, 0x4C8);
CHECK_OFFSET(BuddyApiRefT, mpDebugData, 0x504);
CHECK_SIZE(BuddyApiRefT, 0x50C);

#ifdef __cplusplus
extern "C" {
#endif
extern int BuddyApi_requestKindTable[];     // by kBUDDYREQ_*
extern char* BuddyApi_showNameTable[];      // by tBuddyRosterEntry::mShow

struct BuddyApiRefT* BuddyApi_create(const char* product, const char* version);
void BuddyApi_destroy(struct BuddyApiRefT* buddy);
void BuddyApi_setDebugHook(struct BuddyApiRefT* buddy, void* data, BuddyApiDebugT* proc);
// languages: up to four, "enfr".
int BuddyApi_configure(struct BuddyApiRefT* buddy, const char* presText, int productKey, const char* languages,
                       int allowDottedNames);
// login: "user:password", "user:$key" or a key. The times are in seconds. proc gets 'conn' and 'auth'.
int BuddyApi_connect(struct BuddyApiRefT* buddy, const char* server, int port, int timeout, const char* login,
                     const char* resource, BuddyApiProcT* proc, void* data);
int BuddyApi_disconnect(struct BuddyApiRefT* buddy);
int BuddyApi_getState(struct BuddyApiRefT* buddy);
void BuddyApi_update(struct BuddyApiRefT* buddy);

// The roster. proc gets 'rost' when it has changed and 'endr' when it is complete.
struct SortListT* BuddyApi_requestRoster(struct BuddyApiRefT* buddy, BuddyApiProcT* proc, void* data);
struct SortListT* BuddyApi_getRoster(struct BuddyApiRefT* buddy);
void BuddyApi_freeRoster(struct BuddyApiRefT* buddy);
struct tBuddyRosterEntry* BuddyApi_findRosterEntry(struct BuddyApiRefT* buddy, const char* name);
// user's mFlags are the lists to put the player on, or to take the player off.
int BuddyApi_addUser(struct BuddyApiRefT* buddy, struct tBuddyRosterEntry* user, BuddyApiProcT* proc, void* data,
                     int timeout);
int BuddyApi_removeUser(struct BuddyApiRefT* buddy, struct tBuddyRosterEntry* user, BuddyApiProcT* proc, void* data,
                        int timeout);

int BuddyApi_sendMessage(struct BuddyApiRefT* buddy, const char* tags, BuddyApiProcT* proc, void* data, int timeout);
void BuddyApi_setReceiveCallback(struct BuddyApiRefT* buddy, BuddyApiProcT* proc, void* data);     // 'chat', 'admn'

// Our presence: first the texts, then setPresence, which sends them after delay ms, or now when show is another one.
void BuddyApi_clearPresenceTexts(struct BuddyApiRefT* buddy);
void BuddyApi_setProductText(struct BuddyApiRefT* buddy, const char* text);
void BuddyApi_setStatusText(struct BuddyApiRefT* buddy, const char* text, const char* language);
int BuddyApi_setPresence(struct BuddyApiRefT* buddy, const char* resource, int show, int delay);

// buddyapi.c's own.
void BuddyApi_debugPrintf(struct BuddyApiRefT* buddy, const char* fmt, ...);
void BuddyApi_logPacket(struct BuddyApiRefT* buddy, const char* prefix, struct BuddyApiMsgT* msg);
void BuddyApi_sendCommand(struct BuddyApiRefT* buddy, int kind, const char* tags);
void BuddyApi_stripNameSuffix(char* name);
void BuddyApi_deliverChatMessage(struct BuddyApiRefT* buddy, struct BuddyApiMsgT* msg);
void BuddyApi_parsePresence(struct BuddyApiRefT* buddy, struct BuddyApiMsgT* msg, struct tBuddyRosterEntry* entry);
void BuddyApi_sendPresence(struct BuddyApiRefT* buddy);
void BuddyApi_setState(struct BuddyApiRefT* buddy, int state);
void BuddyApi_armRequest(struct BuddyApiRefT* buddy, int request, BuddyApiProcT* proc, void* data, int timeout);
#ifdef __cplusplus
}
#endif

#endif // DIRTYSOCK_BUDDYAPI_H
