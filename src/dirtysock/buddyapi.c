#include "common.h"
#include "eevarargs.h"
#include "dirtysock/buddyapi.h"
#include "dirtysock/dirtymem.h"
#include "dirtysock/dirtynet.h"
#include "dirtysock/hashtable.h"
#include "dirtysock/lobbyutil.h"
#include "dirtysock/netsession.h"
#include "dirtysock/sortlist.h"
#include "dirtysock/tags.h"
#include "libc.h"

// DirtySock's client for EA's buddy server (dirtysock/buddyapi.h). Most of these functions were matched in
// peak3project's fork (github.com/peak3project/ssx3).

// The session's own packets have the kind -1: the connection is there, or it is gone.
#define PACKET_SESSION (-1)
#define SESSION_CONNECTED (-1)
#define SESSION_CLOSED ((int)0xFEFEFEFE)

// The two lists have these numbers in RGET and ROST.
#define LIST_BUDDIES 1
#define LIST_BLOCKED 2

//100%
INCLUDE_ASM("dirtysock/buddyapi", LobbyUtil_findCodeName);
#ifdef SKIP_ASM
// A product's name in the first of its languages that is among ours. Returns that language, 0 when there is none.
short LobbyUtil_findCodeName(void* self, int key, short* languages, int numLanguages, char* name, int size) {
    int i, j;

    if (LobbyUtil_codeNameTable[0].iKey) {
        for (i = 0; LobbyUtil_codeNameTable[i].iKey; i++) {
            if (LobbyUtil_codeNameTable[i].iKey == key) {
                for (j = 0; j < numLanguages; j++) {
                    if (languages[j] == LobbyUtil_codeNameTable[i].iLanguage) {
                        cDirtysock_tag_TagFieldDupl(name, size, LobbyUtil_codeNameTable[i].pName);
                        return LobbyUtil_codeNameTable[i].iLanguage;
                    }
                }
            }
        }
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("dirtysock/buddyapi", BuddyApi_debugPrintf);
#ifdef SKIP_ASM
void BuddyApi_debugPrintf(BuddyApiRefT* buddy, const char* fmt, ...) {
    char text[0x1000];
    va_list args;

    va_start(args, fmt);
    vsprintf(text, fmt, args);
    va_end(args);
    if (buddy->mpDebugProc) {
        buddy->mpDebugProc(buddy->mpDebugData, text);
    }
}
#endif

//100%
INCLUDE_ASM("dirtysock/buddyapi", BuddyApi_logPacket);
#ifdef SKIP_ASM
void BuddyApi_logPacket(BuddyApiRefT* buddy, const char* prefix, BuddyApiMsgT* msg) {
    int type, code;
    int len, isBinary;
    int cr;
    char* p;
    char* tags = msg->mpTagText;

    code = msg->mCode;
    if (code == 0) code = '----';
    type = msg->mType;
    if (type == PACKET_SESSION) {
        type = '****';
        if (code == SESSION_CONNECTED) {
            code = 'conn';
        } else if (code == SESSION_CLOSED) {
            code = 'disc';
        } else {
            code = '----';
        }
    }
    BuddyApi_debugPrintf(buddy, "%s%c%c%c%c/%c%c%c%c\n", prefix, type >> 24, type >> 16, type >> 8, type, code >> 24,
                         code >> 16, code >> 8, code);
    len = 0;
    isBinary = 0;
    if (*tags != 0 && *tags < 0x7F) {
        cr = '\r';
        p = tags;
        do {
            unsigned char byte = *p;
            char c = *p;
            if (c < ' ') {
                if ((unsigned)(byte - '\t') < 2) continue;      // a tab or a line feed
                if (c != cr) {
                    isBinary = 1;
                    break;
                }
            }
        } while (p++, len++, *p != 0 && *p < 0x7F);
    }
    if (len == 0) {
        BuddyApi_debugPrintf(buddy, " [null data]\n");
    } else if (isBinary == 1) {
        BuddyApi_debugPrintf(buddy, " [binary data]\n");
    } else if (len >= 513) {
        BuddyApi_debugPrintf(buddy, " [long data]\n");
    } else {
        BuddyApi_debugPrintf(buddy, "%s\n", tags);
    }
}
#endif

//100%
INCLUDE_ASM("dirtysock/buddyapi", BuddyApi_sendCommand);
#ifdef SKIP_ASM
void BuddyApi_sendCommand(BuddyApiRefT* buddy, int kind, const char* tags) {
    BuddyApiMsgT msg;

    NetSession_send(buddy->mpSession, kind, 0, tags, -1);
    if (buddy->mpDebugProc) {
        msg.mType = kind;
        msg.mpTagText = (char*)tags;
        msg.mCode = 0;
        msg.mKind = 0;
        BuddyApi_logPacket(buddy, "send: ", &msg);
    }
}
#endif

//100%
INCLUDE_ASM("dirtysock/buddyapi", BuddyApi_stripNameSuffix);
#ifdef SKIP_ASM
// Leaves the player's name of "player@domain/resource".
void BuddyApi_stripNameSuffix(char* name) {
    char* sep = strchr(name, '@');

    if (sep) *sep = 0;
    sep = strchr(name, '/');
    if (sep) *sep = 0;
}
#endif

//100%
INCLUDE_ASM("dirtysock/buddyapi", BuddyApi_deliverChatMessage);
#ifdef SKIP_ASM
// Gives a message to the receiver with its sender "player@domain/resource" in three tags: USER, DOMN and RSRC.
void BuddyApi_deliverChatMessage(BuddyApiRefT* buddy, BuddyApiMsgT* msg) {
    char tags[0x800];
    char from[0x100];
    char* part;
    char* domainSep;
    char* resourceSep;

    cDirtysock_tag_TagFieldDupl(tags, sizeof(tags), msg->mpTagText);
    cDirtysock_tag_TagFieldGetString(cDirtysock_tag_TagFieldFind(tags, "USER"), from, sizeof(from), "");
    part = from;
    cDirtysock_tag_TagFieldDelete((unsigned char*)tags, "USER");
    domainSep = strchr(part, '@');
    if (domainSep) *domainSep = 0;
    cDirtysock_tag_TagFieldSetString(tags, sizeof(tags), "USER", part);
    if (domainSep) {
        part = domainSep + 1;
        resourceSep = strchr(part, '/');
        if (resourceSep) *resourceSep = 0;
        cDirtysock_tag_TagFieldSetString(tags, sizeof(tags), "DOMN", part);
        if (resourceSep) {
            cDirtysock_tag_TagFieldSetString(tags, sizeof(tags), "RSRC", resourceSep + 1);
        }
    }
    msg->mpTagText = tags;
    msg->mKind = 'chat';
    buddy->mpRecvProc(buddy, msg, buddy->mpRecvData);
}
#endif

//100%
INCLUDE_ASM("dirtysock/buddyapi", BuddyApi_parsePresence);
#ifdef SKIP_ASM
// Puts someone's presence into the entry: what the game says (PROD), or else the text of STAT in the first of our
// languages it has.
void BuddyApi_parsePresence(BuddyApiRefT* buddy, BuddyApiMsgT* msg, tBuddyRosterEntry* entry) {
    char language[3];
    char text[0x100];
    short code;
    int ours;
    int i = 0;
    int productKey;
    char* field;

    entry->mShow = 0;
    entry->mLanguage[0] = 0;
    entry->mPresence[0] = 0;
    entry->mProduct[0] = 0;
    cDirtysock_tag_TagFieldGetString(cDirtysock_tag_TagFieldFind(msg->mpTagText, "SHOW"), text, sizeof(text), "");
    while (i < 6) {
        if (strcmp(BuddyApi_showNameTable[i], text) == 0) {
            entry->mShow = i;
            break;
        }
        i++;
    }
    field = cDirtysock_tag_TagFieldFind(msg->mpTagText, "PROD");
    if (field) {
        entry->mFlags |= kRosterFlag_HasProduct;
    }
    cDirtysock_tag_TagFieldGetString(field, entry->mPresence, sizeof(entry->mPresence), "");
    if (entry->mPresence[0] != 0) {
        LobbyUtil_findCodeName(buddy, buddy->mProductKey, buddy->mLangs, 1, entry->mProduct, sizeof(entry->mProduct));
        entry->mLanguage[0] = (unsigned short)buddy->mLangs[0] >> 8;
        ours = buddy->mLangs[0];
        entry->mLanguage[2] = 0;
        entry->mLanguage[1] = ours;
    } else {
        i = 0;
        cDirtysock_tag_TagFieldGetString(cDirtysock_tag_TagFieldFind(msg->mpTagText, "STAT"), text, sizeof(text), "");
        productKey = cDirtysock_tag_TagFieldGetFourCC(cDirtysock_tag_TagFieldFind(text, "P"), 0);
        for (; i < buddy->mNumLangs; i++) {
            short wanted = buddy->mLangs[i];
            language[0] = wanted >> 8;
            language[1] = wanted;
            language[2] = 0;
            field = cDirtysock_tag_TagFieldFind(text, language);
            if (field) {
                cDirtysock_tag_TagFieldGetString(field, entry->mPresence, sizeof(entry->mPresence), "");
                entry->mLanguage[0] = language[0];
                entry->mLanguage[1] = language[1];
                entry->mLanguage[2] = 0;
                code = (language[0] << 8) | language[1];
                LobbyUtil_findCodeName(buddy, productKey, &code, 1, entry->mProduct, sizeof(entry->mProduct));
                break;
            }
        }
        if (entry->mLanguage[0] == 0) {
            int result = LobbyUtil_findCodeName(buddy, productKey, buddy->mLangs, buddy->mNumLangs, entry->mProduct,
                                                sizeof(entry->mProduct));
            short found = result;
            entry->mLanguage[2] = 0;
            code = result;
            entry->mLanguage[0] = found >> 8;
            entry->mLanguage[1] = found;
        }
    }
}
#endif

//100%
INCLUDE_ASM("dirtysock/buddyapi", BuddyApi_sendPresence);
#ifdef SKIP_ASM
void BuddyApi_sendPresence(BuddyApiRefT* buddy) {
    char tags[0x200];

    if (buddy->mProductKey) {
        cDirtysock_tag_TagFieldSetFourCC(buddy->mStatText, sizeof(buddy->mStatText), "P", buddy->mProductKey);
    }
    cDirtysock_tag_TagFieldDupl(tags, sizeof(tags), buddy->mPresence);
    if (buddy->mStatText[0]) {
        cDirtysock_tag_TagFieldSetString(tags, sizeof(tags), "STAT", buddy->mStatText);
    }
    if (buddy->mProdText[0]) {
        cDirtysock_tag_TagFieldSetString(tags, sizeof(tags), "PROD", buddy->mProdText);
    }
    BuddyApi_sendCommand(buddy, 'PSET', tags);
    buddy->mPresenceSendTime = 0;
}
#endif

//100%
INCLUDE_ASM("dirtysock/buddyapi", BuddyApi_setState);
#ifdef SKIP_ASM
void BuddyApi_setState(BuddyApiRefT* buddy, int state) {
    BuddyApiMsgT msg;

    buddy->mState = state;
    if (buddy->mpConnectProc) {
        msg.mKind = 'conn';
        msg.mType = state;
        msg.mCode = 0;
        msg.mpTagText = 0;
        buddy->mpConnectProc(buddy, &msg, buddy->mpConnectData);
    }
}
#endif

//100%
INCLUDE_ASM("dirtysock/buddyapi", BuddyApi_armRequest);
#ifdef SKIP_ASM
// Waits for a request's answer; BuddyApi_update gives up the connection when none has come in time.
void BuddyApi_armRequest(BuddyApiRefT* buddy, int request, BuddyApiProcT* proc, void* data, int timeout) {
    int deadline = 0;

    if (timeout > 0) {
        deadline = NetSession_getTick(buddy->mpSession) + timeout * 1000;
    }
    buddy->mRequests[request].mKind = BuddyApi_requestKindTable[request];
    buddy->mRequestSeq++;
    buddy->mRequests[request].mSeq = buddy->mRequestSeq;
    buddy->mRequests[request].mpData = data;
    buddy->mRequests[request].mpProc = proc;
    buddy->mRequests[request].mDeadline = deadline;
}
#endif

//100%
INCLUDE_ASM("dirtysock/buddyapi", BuddyApi_create);
#ifdef SKIP_ASM
BuddyApiRefT* BuddyApi_create(const char* product, const char* version) {
    BuddyApiRefT* buddy = lobbyman_alloc(sizeof(BuddyApiRefT));

    if (buddy) {
        memset(buddy, 0, sizeof(BuddyApiRefT));
        cDirtysock_tag_TagFieldDupl(buddy->mProduct, sizeof(buddy->mProduct), product);
        cDirtysock_tag_TagFieldDupl(buddy->mVersion, sizeof(buddy->mVersion), version);
        buddy->mpSession = NetSession_create(0x8000);
        buddy->mRequestSeq = 100;
    }
    return buddy;
}
#endif

//100%
INCLUDE_ASM("dirtysock/buddyapi", BuddyApi_destroy);
#ifdef SKIP_ASM
void BuddyApi_destroy(BuddyApiRefT* buddy) {
    if (buddy->mpHostLookup) {
        buddy->mpHostLookup->Free(buddy->mpHostLookup);
        buddy->mpHostLookup = 0;
    }
    BuddyApi_disconnect(buddy);
    BuddyApi_freeRoster(buddy);
    NetSession_destroy(buddy->mpSession);
    lobbyman_free(buddy);
}
#endif

//100%
INCLUDE_ASM("dirtysock/buddyapi", BuddyApi_getState);
#ifdef SKIP_ASM
int BuddyApi_getState(BuddyApiRefT* buddy) {
    return buddy->mState;
}
#endif

//100%
INCLUDE_ASM("dirtysock/buddyapi", BuddyApi_setDebugHook);
#ifdef SKIP_ASM
void BuddyApi_setDebugHook(BuddyApiRefT* buddy, void* data, BuddyApiDebugT* proc) {
    buddy->mpDebugData = data;
    buddy->mpDebugProc = proc;
}
#endif

//100%
INCLUDE_ASM("dirtysock/buddyapi", BuddyApi_configure);
#ifdef SKIP_ASM
int BuddyApi_configure(BuddyApiRefT* buddy, const char* presText, int productKey, const char* languages,
                       int allowDottedNames) {
    short* code;
    int n;

    cDirtysock_tag_TagFieldDupl(buddy->mPresText, sizeof(buddy->mPresText), presText);
    buddy->mProductKey = productKey;
    n = 0;
    code = buddy->mLangs;
    do {
        if (languages[0] < 'a' || languages[1] < 'a') {
            break;
        }
        *code = 0;
        n++;
        *code = languages[0] << 8;
        *code |= languages[1];
        languages += 2;
        code++;
    } while (n < 4);
    buddy->mAllowDottedNames = allowDottedNames;
    buddy->mNumLangs = n;
    return 0;
}
#endif

//100%
INCLUDE_ASM("dirtysock/buddyapi", BuddyApi_connect);
#ifdef SKIP_ASM
// Makes the login ready and looks the server up; BuddyApi_update does the rest.
int BuddyApi_connect(BuddyApiRefT* buddy, const char* server, int port, int timeout, const char* login,
                     const char* resource, BuddyApiProcT* proc, void* data) {
    char user[0x100];
    char loginCopy[0x100];
    char* sep;
    char* tags = buddy->mAuthText;
    char* ourResource;

    BuddyApi_disconnect(buddy);
    buddy->mpConnectData = data;
    buddy->mpConnectProc = proc;
    buddy->mPort = port;
    *tags = 0;
    cDirtysock_tag_TagFieldSetString(tags, sizeof(buddy->mAuthText), "PROD", buddy->mProduct);
    cDirtysock_tag_TagFieldSetString(tags, sizeof(buddy->mAuthText), "VERS", buddy->mVersion);
    cDirtysock_tag_TagFieldSetString(tags, sizeof(buddy->mAuthText), "PRES", buddy->mPresText);
    if (strchr(login, ':') == 0) {
        cDirtysock_tag_TagFieldSetString(tags, sizeof(buddy->mAuthText), "USER", resource);
        cDirtysock_tag_TagFieldSetString(tags, sizeof(buddy->mAuthText), "LKEY", login);
    } else {
        strncpy(loginCopy, login, sizeof(loginCopy) - 1);
        loginCopy[sizeof(loginCopy) - 1] = 0;
        sep = strchr(loginCopy, ':');
        if (sep) {
            *sep = 0;
            cDirtysock_tag_TagFieldDupl(user, sizeof(user), loginCopy);
            sep++;
            if ((unsigned int)(strlen(user) + strlen(resource)) < sizeof(user)) {
                strcat(user, resource);
            }
            cDirtysock_tag_TagFieldSetString(tags, sizeof(buddy->mAuthText), "USER", user);
            if (*sep == '$') {
                cDirtysock_tag_TagFieldSetString(tags, sizeof(buddy->mAuthText), "LKEY", sep + 1);
            } else {
                cDirtysock_tag_TagFieldSetString(tags, sizeof(buddy->mAuthText), "PASS", sep);
            }
        }
    }
    // "/cso/name" is the resource "cso".
    ourResource = buddy->mResource;
    cDirtysock_tag_TagFieldDupl(ourResource, sizeof(buddy->mResource), resource);
    if (*ourResource == '/') {
        strcpy(ourResource, &buddy->mResource[1]);
    }
    sep = strchr(ourResource, '/');
    if (sep) *sep = 0;
    buddy->mpHostLookup = SocketLookup(server, timeout * 1000);
    BuddyApi_setState(buddy, kBUDDY_CONNECTING);
    buddy->mConnectDeadline = NetSession_getTick(buddy->mpSession) + timeout * 1000;
    buddy->mLastShow = -1;
    return 0;
}
#endif

//100%
INCLUDE_ASM("dirtysock/buddyapi", BuddyApi_disconnect);
#ifdef SKIP_ASM
int BuddyApi_disconnect(BuddyApiRefT* buddy) {
    if (buddy->mpHostLookup) {
        buddy->mpHostLookup->Free(buddy->mpHostLookup);
        buddy->mpHostLookup = 0;
    }
    BuddyApi_sendCommand(buddy, 'DISC', "");
    NetSession_disconnect(buddy->mpSession);
    if (buddy->mState == kBUDDY_ONLINE) {
        BuddyApi_setState(buddy, kBUDDY_LOST);
    }
    BuddyApi_setState(buddy, kBUDDY_IDLE);
    buddy->mpConnectProc = 0;
    BuddyApi_freeRoster(buddy);
    return 0;
}
#endif

//100%
INCLUDE_ASM("dirtysock/buddyapi", BuddyApi_freeRoster);
#ifdef SKIP_ASM
// The roster's callback gets the empty list a last time.
void BuddyApi_freeRoster(BuddyApiRefT* buddy) {
    BuddyApiMsgT msg;
    int item;

    if (buddy->mpRoster) {
        while ((item = HashTable_takeAny(buddy->mpNameTable))) {
            lobbyman_free(SortList_remove(buddy->mpRoster, item));
        }
        if (buddy->mpRosterProc) {
            msg.mKind = 'rost';
            msg.mType = 0;
            msg.mCode = 0;
            msg.mpTagText = (char*)buddy->mpRoster;
            buddy->mpRosterProc(buddy, &msg, buddy->mpRosterData);
        }
        HashTable_destroy(buddy->mpNameTable);
        buddy->mpNameTable = 0;
        SortList_destroy(buddy->mpRoster);
        buddy->mpRoster = 0;
        buddy->mpRoster = 0;
        buddy->mpRosterData = 0;
        buddy->mpRosterProc = 0;
    }
}
#endif

//100%
INCLUDE_ASM("dirtysock/buddyapi", BuddyApi_requestRoster);
#ifdef SKIP_ASM
// The roster is empty at first: the server sends its entries one by one, and then the blocked players.
SortListT* BuddyApi_requestRoster(BuddyApiRefT* buddy, BuddyApiProcT* proc, void* data) {
    char tags[0x100];

    if (buddy->mpRoster == 0) {
        char* resource = buddy->mResource;
        buddy->mpRosterProc = proc;
        buddy->mpRosterData = data;
        buddy->mpNameTable = HashTable_create(1000, 2000);
        buddy->mpRoster = SortList_create(100, 100, 0);
        tags[0] = 0;
        cDirtysock_tag_TagFieldSetString(tags, sizeof(tags), "LRSC", resource);
        cDirtysock_tag_TagFieldSetString(tags, sizeof(tags), "LIST", "B");
        cDirtysock_tag_TagFieldSetString(tags, sizeof(tags), "PRES", "Y");
        cDirtysock_tag_TagFieldSetNumber(tags, sizeof(tags), "ID", LIST_BUDDIES);
        BuddyApi_sendCommand(buddy, 'RGET', tags);
        tags[0] = 0;
        cDirtysock_tag_TagFieldSetString(tags, sizeof(tags), "LRSC", resource);
        cDirtysock_tag_TagFieldSetString(tags, sizeof(tags), "LIST", "I");
        cDirtysock_tag_TagFieldSetString(tags, sizeof(tags), "PRES", "Y");
        cDirtysock_tag_TagFieldSetNumber(tags, sizeof(tags), "ID", LIST_BLOCKED);
        BuddyApi_sendCommand(buddy, 'RGET', tags);
        SortList_bumpChanged(buddy->mpRoster, 1);
    }
    return buddy->mpRoster;
}
#endif

//100%
INCLUDE_ASM("dirtysock/buddyapi", BuddyApi_getRoster);
#ifdef SKIP_ASM
SortListT* BuddyApi_getRoster(BuddyApiRefT* buddy) {
    return buddy->mpRoster;
}
#endif

//100%
INCLUDE_ASM("dirtysock/buddyapi", BuddyApi_addUser);
#ifdef SKIP_ASM
// Puts the player in the roster at once; the server's answer to a RADD takes the pending mark away.
int BuddyApi_addUser(BuddyApiRefT* buddy, tBuddyRosterEntry* user, BuddyApiProcT* proc, void* data, int timeout) {
    char tags[0x100];
    tBuddyRosterEntry* entry;
    int item;

    if (user == 0 || user->mFlags == 0 || user->mName[0] == 0 || strchr(user->mName, '/') != 0)
        return BUDDY_ERR_REFUSED;
    if (strchr(user->mName, '@') != 0)
        return BUDDY_ERR_REFUSED;
    if (buddy->mAllowDottedNames == 0) {
        if (strchr(user->mName, '.') != 0)
            return BUDDY_ERR_REFUSED;
    }
    BuddyApi_armRequest(buddy, kBUDDYREQ_ADD, proc, data, timeout);
    if (buddy->mpRoster == 0)
        return 0;
    item = HashTable_findString(buddy->mpNameTable, user->mName);
    if (item == 0) {
        entry = lobbyman_alloc(sizeof(tBuddyRosterEntry));
        *entry = *user;
        HashTable_addString(buddy->mpNameTable, entry->mName, SortList_add(buddy->mpRoster, entry));
    } else {
        entry = SortList_getValue(buddy->mpRoster, item);
        entry->mFlags |= user->mFlags;
    }
    entry->mAddSeq = 0;
    if (user->mFlags & kRosterFlag_Buddy) {
        tags[0] = 0;
        cDirtysock_tag_TagFieldSetString(tags, sizeof(tags), "LRSC", buddy->mResource);
        cDirtysock_tag_TagFieldSetNumber(tags, sizeof(tags), "ID", buddy->mRequests[kBUDDYREQ_ADD].mSeq);
        cDirtysock_tag_TagFieldSetString(tags, sizeof(tags), "LIST", "B");
        cDirtysock_tag_TagFieldSetString(tags, sizeof(tags), "PRES", "Y");
        cDirtysock_tag_TagFieldSetString(tags, sizeof(tags), "USER", user->mName);
        cDirtysock_tag_TagFieldSetString(tags, sizeof(tags), "GROUP", user->mGroup);
        BuddyApi_sendCommand(buddy, 'RADD', tags);
        entry->mFlags |= kRosterFlag_AddPending;
        entry->mAddSeq = buddy->mRequestSeq;
    }
    if (user->mFlags & kRosterFlag_Blocked) {
        tags[0] = 0;
        cDirtysock_tag_TagFieldSetString(tags, sizeof(tags), "LRSC", buddy->mResource);
        cDirtysock_tag_TagFieldSetNumber(tags, sizeof(tags), "ID", buddy->mRequests[kBUDDYREQ_ADD].mSeq);
        cDirtysock_tag_TagFieldSetString(tags, sizeof(tags), "LIST", "I");
        cDirtysock_tag_TagFieldSetString(tags, sizeof(tags), "USER", user->mName);
        BuddyApi_sendCommand(buddy, 'RADD', tags);
        entry->mFlags |= kRosterFlag_AddPending;
        entry->mAddSeq = buddy->mRequestSeq;
    }
    if (user->mFlags & kRosterFlag_WatchPresence) {
        tags[0] = 0;
        cDirtysock_tag_TagFieldSetString(tags, sizeof(tags), "USER", user->mName);
        BuddyApi_sendCommand(buddy, 'PADD', tags);
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("dirtysock/buddyapi", BuddyApi_removeUser);
#ifdef SKIP_ASM
// The entry goes when the player is on none of the lists any more.
int BuddyApi_removeUser(BuddyApiRefT* buddy, tBuddyRosterEntry* user, BuddyApiProcT* proc, void* data, int timeout) {
    char tags[0x100];
    int result = BUDDY_ERR_NOTFOUND;
    int item;
    tBuddyRosterEntry* entry;
    int removed;

    if (user) {
        if (buddy->mpRoster != 0) {
            if (strchr(user->mName, '/')) return BUDDY_ERR_REFUSED;
            if (strchr(user->mName, '@')) return BUDDY_ERR_REFUSED;
            if (buddy->mAllowDottedNames == 0) {
                if (strchr(user->mName, '.')) return BUDDY_ERR_REFUSED;
            }
            BuddyApi_armRequest(buddy, kBUDDYREQ_DELETE, proc, data, timeout);
            item = HashTable_findString(buddy->mpNameTable, user->mName);
            if (item != 0) {
                entry = SortList_getValue(buddy->mpRoster, item);
                removed = entry->mFlags & user->mFlags;
                entry->mFlags ^= removed;
                if (removed & kRosterFlag_Buddy) {
                    tags[0] = 0;
                    cDirtysock_tag_TagFieldSetNumber(tags, sizeof(tags), "ID", buddy->mRequests[kBUDDYREQ_DELETE].mSeq);
                    cDirtysock_tag_TagFieldSetString(tags, sizeof(tags), "LRSC", buddy->mResource);
                    cDirtysock_tag_TagFieldSetString(tags, sizeof(tags), "LIST", "B");
                    cDirtysock_tag_TagFieldSetString(tags, sizeof(tags), "PRES", "Y");
                    cDirtysock_tag_TagFieldSetString(tags, sizeof(tags), "USER", user->mName);
                    cDirtysock_tag_TagFieldSetString(tags, sizeof(tags), "GROUP", user->mGroup);
                    BuddyApi_sendCommand(buddy, 'RDEL', tags);
                }
                if (removed & kRosterFlag_Blocked) {
                    tags[0] = 0;
                    cDirtysock_tag_TagFieldSetNumber(tags, sizeof(tags), "ID", buddy->mRequests[kBUDDYREQ_DELETE].mSeq);
                    cDirtysock_tag_TagFieldSetString(tags, sizeof(tags), "LRSC", buddy->mResource);
                    cDirtysock_tag_TagFieldSetString(tags, sizeof(tags), "LIST", "I");
                    cDirtysock_tag_TagFieldSetString(tags, sizeof(tags), "USER", user->mName);
                    BuddyApi_sendCommand(buddy, 'RDEL', tags);
                }
                if (removed & kRosterFlag_WatchPresence) {
                    tags[0] = 0;
                    cDirtysock_tag_TagFieldSetString(tags, sizeof(tags), "LRSC", buddy->mResource);
                    cDirtysock_tag_TagFieldSetString(tags, sizeof(tags), "USER", user->mName);
                    BuddyApi_sendCommand(buddy, 'PDEL', tags);
                }
                if ((entry->mFlags & (kRosterFlag_Buddy | kRosterFlag_Blocked | kRosterFlag_Temp)) == 0) {
                    HashTable_removeString(buddy->mpNameTable, user->mName);
                    lobbyman_free(SortList_remove(buddy->mpRoster, item));
                }
                result = 0;
            }
        }
    }
    return result;
}
#endif

//100%
INCLUDE_ASM("dirtysock/buddyapi", BuddyApi_findRosterEntry);
#ifdef SKIP_ASM
tBuddyRosterEntry* BuddyApi_findRosterEntry(BuddyApiRefT* buddy, const char* name) {
    tBuddyRosterEntry* entry = 0;

    if (buddy->mpNameTable && name) {
        int item = HashTable_findString(buddy->mpNameTable, name);
        if (item) {
            entry = SortList_getValue(buddy->mpRoster, item);
        }
    }
    return entry;
}
#endif

//100%
INCLUDE_ASM("dirtysock/buddyapi", BuddyApi_clearPresenceTexts);
#ifdef SKIP_ASM
void BuddyApi_clearPresenceTexts(BuddyApiRefT* buddy) {
    buddy->mProdText[0] = 0;
    buddy->mStatText[0] = 0;
}
#endif

//100%
INCLUDE_ASM("dirtysock/buddyapi", BuddyApi_setProductText);
#ifdef SKIP_ASM
void BuddyApi_setProductText(BuddyApiRefT* buddy, const char* text) {
    if (buddy->mPresText[0]) {
        cDirtysock_tag_TagFieldDupl(buddy->mProdText, sizeof(buddy->mProdText), text);
    }
}
#endif

//100%
INCLUDE_ASM("dirtysock/buddyapi", BuddyApi_setStatusText);
#ifdef SKIP_ASM
void BuddyApi_setStatusText(BuddyApiRefT* buddy, const char* text, const char* language) {
    if (language[0] && language[1] && !language[2] && text[0]) {
        cDirtysock_tag_TagFieldSetString(buddy->mStatText, sizeof(buddy->mStatText), language, text);
    }
}
#endif

//100%
INCLUDE_ASM("dirtysock/buddyapi", BuddyApi_setPresence);
#ifdef SKIP_ASM
int BuddyApi_setPresence(BuddyApiRefT* buddy, const char* resource, int show, int delay) {
    unsigned int now = NetSession_getTick(buddy->mpSession);
    char* showName;
    char* tags;

    if ((unsigned int)(show - 1) < 5) {
        showName = BuddyApi_showNameTable[show];
    } else {
        showName = BuddyApi_showNameTable[0];
    }
    tags = buddy->mPresence;
    *tags = 0;
    cDirtysock_tag_TagFieldSetString(tags, sizeof(buddy->mPresence), "RSRC", resource);
    cDirtysock_tag_TagFieldSetString(tags, sizeof(buddy->mPresence), "SHOW", showName);
    if (buddy->mPresenceSendTime == 0) {
        buddy->mPresenceSendTime = now + delay;
    }
    if (buddy->mLastShow != show) {
        buddy->mLastShow = show;
        buddy->mPresenceSendTime = now;
    }
    if (now >= buddy->mPresenceSendTime) {
        BuddyApi_sendPresence(buddy);
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("dirtysock/buddyapi", BuddyApi_sendMessage);
#ifdef SKIP_ASM
// Refuses a BODY of 64 characters or more, and any SUBJ.
int BuddyApi_sendMessage(BuddyApiRefT* buddy, const char* tags, BuddyApiProcT* proc, void* data, int timeout) {
    if (cDirtysock_tag_TagFieldGetString(cDirtysock_tag_TagFieldFind(tags, "BODY"), 0, 0, "") < 64) {
        if (cDirtysock_tag_TagFieldGetString(cDirtysock_tag_TagFieldFind(tags, "SUBJ"), 0, 0, "") <= 0) {
            BuddyApi_armRequest(buddy, kBUDDYREQ_SEND, proc, data, timeout);
            BuddyApi_sendCommand(buddy, 'SEND', tags);
            return 0;
        }
    }
    return BUDDY_ERR_REFUSED;
}
#endif

//100%
INCLUDE_ASM("dirtysock/buddyapi", BuddyApi_setReceiveCallback);
#ifdef SKIP_ASM
void BuddyApi_setReceiveCallback(BuddyApiRefT* buddy, BuddyApiProcT* proc, void* data) {
    buddy->mpRecvProc = proc;
    buddy->mpRecvData = data;
}
#endif

//100%
INCLUDE_ASM("dirtysock/buddyapi", BuddyApi_update);
#ifdef SKIP_ASM
void BuddyApi_update(BuddyApiRefT* buddy) {
    char name[0x20];
    BuddyApiMsgT msg;
    tBuddyRosterEntry old;
    char* data;
    int isRosterDone;
    unsigned int now;
    int i;
    int flags;
    int id;
    tBuddyRosterEntry* entry;

    now = NetSession_getTick(buddy->mpSession);
    NetSession_update(buddy->mpSession);
    memset(&msg, 0, sizeof(msg));
    if (buddy->mpConnectProc != 0 && buddy->mpHostLookup != 0) {
        i = buddy->mpHostLookup->Done(buddy->mpHostLookup);
        if (i != 0) {
            if (i > 0) {
                NetSession_connect(buddy->mpSession, buddy->mpHostLookup->addr, buddy->mPort);
                BuddyApi_debugPrintf(buddy, "connecting to %08x:%d\n", buddy->mpHostLookup->addr, buddy->mPort);
                BuddyApi_sendCommand(buddy, 'AUTH', buddy->mAuthText);
            }
            if (i < 0) {
                BuddyApi_setState(buddy, kBUDDY_NOSERVER);
                buddy->mpConnectProc = 0;
            }
            buddy->mpHostLookup->Free(buddy->mpHostLookup);
            buddy->mpHostLookup = 0;
        }
    }
    if (buddy->mConnectDeadline != 0 && buddy->mConnectDeadline < now) {
        BuddyApi_setState(buddy, kBUDDY_TIMEDOUT);
        buddy->mpConnectProc = 0;
    }
    if (buddy->mState == kBUDDY_ONLINE) {
        if (buddy->mPresenceSendTime != 0 && now >= buddy->mPresenceSendTime) {
            BuddyApi_sendPresence(buddy);
        }
    }

    // A request that isn't answered in time ends the connection, and that all the others.
    if (buddy->mState == kBUDDY_ONLINE) {
        for (i = 0; i < kBUDDYREQ_COUNT; i++) {
            if (buddy->mRequests[i].mpProc != 0 && buddy->mRequests[i].mDeadline != 0 &&
                buddy->mRequests[i].mDeadline < now) {
                NetSession_disconnect(buddy->mpSession);
                BuddyApi_setState(buddy, kBUDDY_LOST);
                break;
            }
        }
    }
    if (buddy->mState == kBUDDY_LOST || buddy->mState == kBUDDY_TIMEDOUT) {
        for (i = 0; i < kBUDDYREQ_COUNT; i++) {
            if (buddy->mRequests[i].mpProc != 0) {
                msg.mKind = buddy->mRequests[i].mKind;
                msg.mCode = BUDDY_ERR_TIMEOUT;
                buddy->mRequests[i].mpProc(buddy, &msg, buddy->mRequests[i].mpData);
                buddy->mRequests[i].mpProc = 0;
            }
        }
    }

    while (NetSession_peek(buddy->mpSession, &msg.mType, &msg.mCode, &data) >= 0) {
        isRosterDone = 0;
        msg.mpTagText = data;
        if (buddy->mpDebugProc != 0) {
            BuddyApi_logPacket(buddy, "recv: ", &msg);
        }
        if (msg.mType == PACKET_SESSION) {
            if (msg.mCode == SESSION_CONNECTED) {
                BuddyApi_setState(buddy, kBUDDY_ONLINE);
            }
            if (msg.mType == PACKET_SESSION && msg.mCode == SESSION_CLOSED) {
                BuddyApi_setState(buddy, kBUDDY_LOST);
            }
        }
        if (msg.mType == 'PING') {
            NetSession_send(buddy->mpSession, 'PING', msg.mCode, msg.mpTagText, -1);
        }
        if (msg.mType == 'AUTH') {
            msg.mKind = 'auth';
            buddy->mpConnectProc(buddy, &msg, buddy->mpConnectData);
            buddy->mConnectDeadline = 0;
            if (msg.mCode != 0) {
                BuddyApi_disconnect(buddy);
            }
        }
        if (msg.mType == 'RECV' && buddy->mpRecvProc != 0) {
            BuddyApi_deliverChatMessage(buddy, &msg);
        }
        if (msg.mType == 'SEND' && buddy->mRequests[kBUDDYREQ_SEND].mpProc != 0) {
            msg.mKind = 'send';
            buddy->mRequests[kBUDDYREQ_SEND].mpProc(buddy, &msg, buddy->mRequests[kBUDDYREQ_SEND].mpData);
            buddy->mRequests[kBUDDYREQ_SEND].mpProc = 0;
        }
        if (msg.mType == 'ADMN' && buddy->mpRecvProc != 0) {
            msg.mKind = 'admn';
            buddy->mpRecvProc(buddy, &msg, buddy->mpRecvData);
        }
        if (msg.mType == 'RGET') {
            if (cDirtysock_tag_TagFieldGetNumber(cDirtysock_tag_TagFieldFind(msg.mpTagText, "ID"), 0) == LIST_BLOCKED) {
                buddy->mBlockedLeft =
                    cDirtysock_tag_TagFieldGetNumber(cDirtysock_tag_TagFieldFind(msg.mpTagText, "SIZE"), 0);
                isRosterDone = buddy->mBlockedLeft == 0;
            }
        }
        if (msg.mType == 'ROST' && buddy->mpRoster != 0) {
            flags = kRosterFlag_Buddy;
            id = cDirtysock_tag_TagFieldGetNumber(cDirtysock_tag_TagFieldFind(msg.mpTagText, "ID"), 0);
            if (id != LIST_BUDDIES) flags = 0;
            if (id == LIST_BLOCKED) flags = kRosterFlag_Blocked;
            if (flags == kRosterFlag_Blocked) {
                if (--buddy->mBlockedLeft == 0) isRosterDone = 1;
            }
            cDirtysock_tag_TagFieldGetString(cDirtysock_tag_TagFieldFind(msg.mpTagText, "USER"), name, sizeof(name),
                                             "");
            BuddyApi_stripNameSuffix(name);
            if (buddy->mAllowDottedNames != 0 || strchr(name, '.') == 0) {
                id = HashTable_findString(buddy->mpNameTable, name);
                if (id == 0) {
                    if ((unsigned int)strlen(name) < sizeof(entry->mName)) {
                        entry = lobbyman_alloc(sizeof(tBuddyRosterEntry));
                        memset(entry, 0, sizeof(tBuddyRosterEntry));
                        strcpy(entry->mName, name);
                        id = SortList_add(buddy->mpRoster, entry);
                        HashTable_addString(buddy->mpNameTable, entry->mName, id);
                    }
                }
                if (id != 0) {
                    entry = SortList_getValue(buddy->mpRoster, id);
                    if (entry != 0) {
                        cDirtysock_tag_TagFieldGetString(cDirtysock_tag_TagFieldFind(msg.mpTagText, "GROUP"),
                                                         entry->mGroup, sizeof(entry->mGroup), "");
                        if (flags != 0) {
                            entry->mFlags = (entry->mFlags | flags) & ~kRosterFlag_Temp;
                        }
                    }
                }
            }
        }
        if (msg.mType == 'PGET' && buddy->mpRoster != 0) {
            cDirtysock_tag_TagFieldGetString(cDirtysock_tag_TagFieldFind(msg.mpTagText, "USER"), name, sizeof(name),
                                             "");
            BuddyApi_stripNameSuffix(name);
            id = HashTable_findString(buddy->mpNameTable, name);
            if (id != 0) {
                entry = SortList_getValue(buddy->mpRoster, id);
                old = *entry;
                BuddyApi_parsePresence(buddy, &msg, entry);
                if (memcmp(&old, entry, sizeof(tBuddyRosterEntry)) != 0) {
                    SortList_bumpChanged(buddy->mpRoster, 1);
                    BuddyApi_debugPrintf(buddy, "PRES: buddy=%s, show=%d, prod=%s, pres=%s, lang=%s\n", entry->mName,
                                         entry->mShow, entry->mProduct, entry->mPresence, entry->mLanguage);
                }
            }
        }
        if (msg.mType == 'RADD' && buddy->mpRoster != 0) {
            msg.mKind = 'addu';
            id = cDirtysock_tag_TagFieldGetNumber(cDirtysock_tag_TagFieldFind(msg.mpTagText, "ID"), 0);
            for (i = 0; (entry = SortList_getAt(buddy->mpRoster, i)) != 0; i++) {
                if ((entry->mFlags & kRosterFlag_AddPending) && entry->mAddSeq == id) {
                    if (msg.mCode != 0) {
                        if (buddy->mRequests[kBUDDYREQ_ADD].mpProc != 0) {
                            msg.mCode = BUDDY_ERR_NOTFOUND;
                            msg.mpTagText = (char*)entry;
                            buddy->mRequests[kBUDDYREQ_ADD].mpProc(buddy, &msg, buddy->mRequests[kBUDDYREQ_ADD].mpData);
                        }
                        SortList_remove(buddy->mpRoster, HashTable_removeString(buddy->mpNameTable, entry->mName));
                        lobbyman_free(entry);
                    } else {
                        // The server may know the player by another name.
                        cDirtysock_tag_TagFieldGetString(cDirtysock_tag_TagFieldFind(msg.mpTagText, "FUSR"), name,
                                                         sizeof(name), "");
                        BuddyApi_stripNameSuffix(name);
                        if (name[0] != 0 && (unsigned int)strlen(name) < sizeof(entry->mName)) {
                            int item = HashTable_removeString(buddy->mpNameTable, entry->mName);
                            cDirtysock_tag_TagFieldDupl(entry->mName, sizeof(entry->mName), name);
                            HashTable_addString(buddy->mpNameTable, entry->mName, item);
                        }
                        if (buddy->mRequests[kBUDDYREQ_ADD].mpProc != 0) {
                            msg.mCode = 0;
                            msg.mpTagText = (char*)entry;
                            buddy->mRequests[kBUDDYREQ_ADD].mpProc(buddy, &msg, buddy->mRequests[kBUDDYREQ_ADD].mpData);
                        }
                        entry->mAddSeq = 0;
                        entry->mFlags ^= kRosterFlag_AddPending;
                    }
                    break;
                }
            }
            SortList_bumpChanged(buddy->mpRoster, 1);
        }
        if (msg.mType == 'RDEL' && buddy->mRequests[kBUDDYREQ_DELETE].mpProc != 0) {
            if (cDirtysock_tag_TagFieldGetNumber(cDirtysock_tag_TagFieldFind(msg.mpTagText, "ID"), 0) ==
                buddy->mRequests[kBUDDYREQ_DELETE].mSeq) {
                msg.mKind = 'delu';
                buddy->mRequests[kBUDDYREQ_DELETE].mpProc(buddy, &msg, buddy->mRequests[kBUDDYREQ_DELETE].mpData);
                buddy->mRequests[kBUDDYREQ_DELETE].mpProc = 0;
            }
        }
        if (isRosterDone != 0) {
            if (buddy->mpRosterProc != 0) {
                msg.mKind = 'endr';
                msg.mType = 0;
                msg.mCode = 0;
                msg.mpTagText = 0;
                buddy->mpRosterProc(buddy, &msg, buddy->mpRosterData);
            }
        }
        NetSession_recv(buddy->mpSession, 0, 0, 0, 0);
    }
    if (buddy->mpRosterProc != 0 && SortList_update(buddy->mpRoster) > 0) {
        msg.mKind = 'rost';
        msg.mType = 0;
        msg.mCode = 0;
        msg.mpTagText = (char*)buddy->mpRoster;
        buddy->mpRosterProc(buddy, &msg, buddy->mpRosterData);
    }
}
#endif
