#include "common.h"
#include "eevarargs.h"
#include "ealib/hlafile.h"
#include "ealib/filesys.h"
#include "ealib/lobbyapi.h"
#include "ealib/netgamelink.h"
#include "dirtysock/tags.h"
#include "ealib/cdvd.h"
#include "seg/dirtynet.h"
#include "libc.h"

#ifdef SKIP_ASM
char *strcpy(char *, const char *);
#endif

//100%
INCLUDE_ASM("dirtysock/lobbyapi", LobbyApi_debugPrintf);
#ifdef SKIP_ASM
/**
 * Formats a debug message for the lobby and hands it to the lobby's debug routine.
 *
 * Formats @p fmt and the variable arguments into a 4 KB buffer (vsprintf, vsprintf-style) and, when a routine is
 * set at +0x548, calls it with the data word +0x544 and the text (both given to LobbyApi_create). Used for the
 * "connecting to %08x:%d" note, the incoming-message dump LobbyApi_printMessage and the server ping timeout.
 *
 * @param fmt  printf-style format; the arguments follow
 */
void LobbyApi_debugPrintf(char *self, const char *fmt, ...) {
    char buf[0x1000];
    va_list ap;
    void (*cb)(int, char *);
    va_start(ap, fmt);
    vsprintf(buf, fmt, ap);
    va_end(ap);
    cb = *(void (**)(int, char *))(self + 0x548);
    if (cb != 0) {
        cb(*(int *)(self + 0x544), buf);
    }
}
#endif

//100%
INCLUDE_ASM("dirtysock/lobbyapi", LobbyApi_queueRequest);
#ifdef SKIP_ASM
extern void *lobbyman_alloc_7718(int) __asm__("lobbyman_alloc");

/**
 * Queues a pending-request record on the lobby and returns it.
 *
 * Allocates a 68-byte record (lobbyman_alloc): +0 a request id taken from the counter +0x54C (which then advances, kept
 * below 2^31), +4 the command @p tag, +0x38 / +0x3C the completion routine and its context. It is linked into the
 * request list +0x53C in front of the first 'ping' record, so command requests stay ahead of pings. The lobby's command
 * (LobbyApi_sendCommand), connect (LobbyApi_connect) and ping (LobbyApi_ping) routines use it.
 *
 * @param lobby  the lobby
 * @param tag  the command FourCC ('auth', 'skey', 'ping', ...)
 * @param callback  the routine to call when the reply arrives
 * @param context  the context passed to it
 * @return the record, or 0 when the allocation failed
 */
void *LobbyApi_queueRequest(char *lobby, int tag, int callback, int context) {
    char **pp;
    char *n;
    char *cur;
    char *nx;
    char *head;

    n = lobbyman_alloc_7718(68);
    if (n != 0) {
        *(int*)(n + 4) = tag;
        *(int*)(n + 0x38) = callback;
        *(int*)(n + 0x3C) = context;
        pp = (char**)(lobby + 0x53C);
        *(char**)(n + 0x40) = 0;
        *(int*)n = *(int*)(lobby + 0x54C);
        head = *(char**)(lobby + 0x53C);
        *(int*)(lobby + 0x54C) = (*(int*)(lobby + 0x54C) + 1) & 0x7FFFFFFF;
        if (head != 0 && *(int*)(head + 4) != 'ping') {
            do {
                cur = *pp;
                nx = *(char**)(cur + 0x40);
                pp = (char**)(cur + 0x40);
            } while (nx != 0 && *(int*)(nx + 4) != 'ping');
        }
        cur = *pp;
        *pp = n;
        *(char**)(n + 0x40) = cur;
    }
    return n;
}
#endif

//100%
INCLUDE_ASM("dirtysock/lobbyapi", LobbyApi_takeRequest);
#ifdef SKIP_ASM
typedef struct N_77F0 { int pad0; int key; int w[14]; struct N_77F0 *next; } N_77F0;
extern void lobbyman_free_77F0(void *) __asm__("lobbyman_free");
/**
 * Takes the first pending-request record off the lobby's list when it matches a command.
 *
 * Clears @p dst (68 bytes) and, when the head of the request list +0x53C has the command @p key (or @p key is 'DQUE',
 * which takes any), unlinks it, copies it into @p dst and frees it (lobbyman_free). LobbyApi_update uses it to find the
 * completion routine of each reply; LobbyApi_dropRequests drains the list with 'DQUE'.
 *
 * @param dst  receives the record (all zero when none was taken)
 * @param key  the reply's command FourCC, or 'DQUE' for any
 * @return nonzero while records remain on the list
 */
int LobbyApi_takeRequest(char *self, N_77F0 *dst, int key) {
    N_77F0 *n;
    memset(dst, 0, 68);
    n = *(N_77F0 **)(self + 0x53C);
    if (n != 0 && (n->key == key || key == 'DQUE')) {
        *(N_77F0 **)(self + 0x53C) = n->next;
        *dst = *n;
        lobbyman_free_77F0(n);
    }
    return *(int *)(self + 0x53C) != 0;
}
#endif

//100%
INCLUDE_ASM("dirtysock/lobbyapi", LobbyApi_takePing);
#ifdef SKIP_ASM
struct N_7918 { int f0; int tag; int id; int fC; int f10; int f14; char name[0x28]; struct N_7918 *next; };
struct L_7918 { char pad[0x53C]; struct N_7918 *head; int cnt; };
extern void lobbyman_free_7918(void *) __asm__("lobbyman_free");

/**
 * Takes a matching ping record off the lobby's request list.
 *
 * Walks the list +0x53C for a 'ping' record that either has address @p id and the name @p name (strcmp), or,
 * when @p id is -1, a deadline (+0xC) before @p cutoff. The first match is unlinked, copied into @p out, freed and the
 * outstanding-ping count +0x540 decremented. Used by LobbyApi_handlePings for replies and for timeouts.
 *
 * @param list  the lobby
 * @param out  receives the record
 * @param name  the pinged name (ignored when @p id is -1)
 * @param id  the pinged address, or -1 to look for an expired ping
 * @param cutoff  the current time, for expired pings
 * @return 1 when a record was taken, 0 otherwise
 */
int LobbyApi_takePing(struct L_7918 *list, struct N_7918 *out, char *name, int id, int cutoff) {
    struct N_7918 **pp = &list->head;
    struct N_7918 *n;

    while (*pp != 0) {
        n = *pp;
        if (n->tag == 'ping' &&
            ((n->id == id && strcmp(name, n->name) == 0) || (id == -1 && n->fC < cutoff))) {
            *pp = n->next;
            *out = *n;
            lobbyman_free_7918(n);
            list->cnt--;
            return 1;
        }
        pp = &(*pp)->next;
    }
    return 0;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("dirtysock/lobbyapi", LobbyApi_dropRequests);
#ifdef SKIP_ASM
int LobbyApi_takeRequest_7AC0(int, void *, int) __asm__("LobbyApi_takeRequest");

/**
 * Drops every pending request record of the lobby (LobbyApi_takeRequest with 'DQUE' until the list is empty).
 *
 * @param lobby  the lobby
 */
void LobbyApi_dropRequests(int lobby) {
    char buf[80];
    while (LobbyApi_takeRequest_7AC0(lobby, buf, 0x44515545) != 0) {
    }
}
#endif

//100%
INCLUDE_ASM("dirtysock/lobbyapi", LobbyApi_setRoomPopulation);
#ifdef SKIP_ASM
extern void SortList_setValue(int, int, void *);
extern void *SortList_getValue(int, int);

/**
 * Updates a room's user count in the lobby's room list.
 *
 * When the room list (slot 0: index +0x310, list +0x314) exists, finds room @p roomId (HashTable_findInt, SortList_getValue) and,
 * if its count (+0x10) differs from @p population, stores the count, writes it as text at +0x14 ("%d") and puts the record
 * back (SortList_setValue). LobbyApi_update calls it for "+who", "+pop", "+usr" and move / room replies.
 *
 * @param lobby  the lobby
 * @param roomId  the room id
 * @param population  the room's user count
 */
void LobbyApi_setRoomPopulation(void *lobby, int roomId, int population) {
    int temp_2;
    int temp_4;
    void *temp_2_2;

    temp_4 = (*(int *)((char*)(lobby) + (0x310)));
    if (temp_4 != 0) {
        temp_2 = HashTable_findInt((void *)temp_4, roomId);
        if (temp_2 != 0) {
            temp_2_2 = SortList_getValue((*(int *)((char*)(lobby) + (0x314))), temp_2);
            if ((temp_2_2 != 0) && (population != (*(int *)((char*)(temp_2_2) + (0x10))))) {
                (*(int *)((char*)(temp_2_2) + (0x10))) = population;
                sprintf(temp_2_2 + 0x14, "%d", population);
                SortList_setValue((*(int *)((char*)(lobby) + (0x314))), temp_2, temp_2_2);
            }
        }
    }
}
#endif

//100%
INCLUDE_ASM("dirtysock/lobbyapi", LobbyApi_notifyListChanges);
#ifdef SKIP_ASM
extern int SortList_update_7BA0(int) __asm__("SortList_update");

struct M_7BA0 { int type; int idx; int zero; int h; };
/* A list slot of LobbyApiRefT::mLists: {index, list, routine, context, ?} (names ours, as the header's). */
struct S_7BA0 { int h; int list; void (*fn)(void *, struct M_7BA0 *, int); int context; int pad; };
struct O_7BA0 { char pad[0x310]; struct S_7BA0 s[8]; };

void LobbyApi_notifyListChanges_impl(struct O_7BA0 *self) __asm__("LobbyApi_notifyListChanges");
/**
 * Notifies the owners of the lobby's lists that changed.
 *
 * For each of the 8 list slots (+0x310, 0x14 bytes each: index, list, routine, context) that is open and has a routine,
 * when SortList_update reports changes on its list (> 0) it calls the routine with the lobby, an event (type 2, the slot
 * number, 0, the list) and the slot's context. Called from LobbyApi_update.
 */
void LobbyApi_notifyListChanges_impl(struct O_7BA0 *self) {
    int i;
    for (i = 0; i < 8; i++) {
        struct S_7BA0 *listSlot = &self->s[i];
        if (listSlot->h != 0 && listSlot->fn != 0) {
            if (SortList_update_7BA0(listSlot->list) > 0) {
                struct M_7BA0 changeEvent;
                changeEvent.h = listSlot->list;
                changeEvent.type = 2;
                changeEvent.idx = i;
                changeEvent.zero = 0;
                listSlot->fn(self, &changeEvent, listSlot->context);
            }
        }
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("dirtysock/lobbyapi", LobbyApi_handlePings);
#ifdef SKIP_ASM
extern int cDirtysock_tag_TagFieldFind_7C40(char *, char *) __asm__("cDirtysock_tag_TagFieldFind");
extern unsigned int cDirtysock_tag_TagFieldGetAddr_7C40(int, unsigned int) __asm__("cDirtysock_tag_TagFieldGetAddr");
extern int cDirtysock_tag_TagFieldGetString_7C40(int, char *, int, char *) __asm__("cDirtysock_tag_TagFieldGetString");
extern void cDirtysock_tag_TagFieldSetString_7C40(char *, int, char *, char *) __asm__("cDirtysock_tag_TagFieldSetString");
extern int PingRpc_pollResponse_7C40(int, char *, int *, int *) __asm__("PingRpc_pollResponse");
extern int SortList_getPassCount_7C40(int) __asm__("SortList_getPassCount");
extern char *SortList_getAt_7C40(int, int) __asm__("SortList_getAt");
extern void SortList_bumpChanged_7C40(int, int) __asm__("SortList_bumpChanged");
extern int NetSession_getTick_7C40(int) __asm__("NetSession_getTick");

struct Rec_7C40 {
    int f0;
    int tag;
    int id;
    int fC;
    int f10;
    int f14;
    char name[0x20];
    void (*fn)(char *, struct LobbyApiMsgT *, int);
    int ctx;
    struct Rec_7C40 *next;
};

extern int LobbyApi_takePing_7C40(char *, struct Rec_7C40 *, char *, int, int) __asm__("LobbyApi_takePing");

/**
 * Handles ping replies and expired pings for the lobby.
 *
 * For every reply PingRpc_pollResponse delivers on the lobby's ping object (+4) it reads the reply's "ORIG" address and
 * "NAME"; the matching pending ping (LobbyApi_takePing) gets its routine called with a 'ping' event whose tags carry NAME,
 * ADDR and PING (the round-trip time). The time is also written as "%dms" into the room-list entry with that address
 * (slot 0, +0x64 / +0x5C) and the user-list entry with that name (slot 1, +8 / +0x28), each followed by
 * SortList_bumpChanged(list, 1). Then every ping whose deadline has passed (protocol time from NetSession_getTick) is completed
 * with code -1 and PING 0.
 */
void LobbyApi_handlePings(char *self) {
    int info[2];
    char buf[0x100];
    char name[0x20];
    struct Rec_7C40 rec;
    struct LobbyApiMsgT ev;
    char evbuf[0x200];
    int len;
    unsigned int addr;
    int currentTick;

    for (;;) {
        len = 0x100;
        if (PingRpc_pollResponse_7C40(*(int *)(self + 4), buf, &len, info) == 0) {
            break;
        }
        addr = cDirtysock_tag_TagFieldGetAddr_7C40(cDirtysock_tag_TagFieldFind_7C40(buf, "ORIG"), info[1]);
        cDirtysock_tag_TagFieldGetString_7C40(cDirtysock_tag_TagFieldFind_7C40(buf, "NAME"), name, 0x20, "");
        if (LobbyApi_takePing_7C40(self, &rec, name, addr, 0) != 0 && rec.fn != 0) {
            ev.mType = 0;
            ev.mKind = 'ping';
            ev.mStatus = 0;
            ev.mpTagText = evbuf;
            evbuf[0] = 0;
            cDirtysock_tag_TagFieldSetString_7C40(evbuf, 0x200, "NAME", name);
            cDirtysock_tag_TagFieldSetNumber(evbuf, 0x200, "ADDR", rec.id);
            cDirtysock_tag_TagFieldSetNumber(evbuf, 0x200, "PING", info[0]);
            rec.fn(self, &ev, rec.ctx);
        }
        if (*(int *)(self + 0x310) != 0) {
            char *listEntry;

            for (len = 0; (listEntry = SortList_getAt_7C40(*(int *)(self + 0x314), len)) != 0; len++) {
                if (*(unsigned int *)(listEntry + 0x64) == addr) {
                    sprintf(listEntry + 0x5C, "%dms", info[0]);
                    if (len < SortList_getPassCount_7C40(*(int *)(self + 0x314))) {
                        SortList_bumpChanged_7C40(*(int *)(self + 0x314), 1);
                    }
                }
            }
        }
        if (*(int *)(self + 0x324) != 0) {
            char *listEntry;

            for (len = 0; (listEntry = SortList_getAt_7C40(*(int *)(self + 0x328), len)) != 0; len++) {
                if (strcasecmp(listEntry + 8, name) == 0) {
                    sprintf(listEntry + 0x28, "%dms", info[0]);
                    SortList_bumpChanged_7C40(*(int *)(self + 0x328), 1);
                }
            }
        }
    }
    currentTick = NetSession_getTick_7C40(*(int *)self);
    while (LobbyApi_takePing_7C40(self, &rec, name, -1, currentTick) != 0) {
        if (rec.fn != 0) {
            ev.mType = 0;
            ev.mKind = 'ping';
            ev.mStatus = -1;
            ev.mpTagText = evbuf;
            evbuf[0] = 0;
            cDirtysock_tag_TagFieldSetString_7C40(evbuf, 0x200, "NAME", rec.name);
            cDirtysock_tag_TagFieldSetNumber(evbuf, 0x200, "ADDR", rec.id);
            cDirtysock_tag_TagFieldSetNumber(evbuf, 0x200, "PING", 0);
            rec.fn(self, &ev, rec.ctx);
        }
    }
}
#endif

//100%
INCLUDE_ASM("dirtysock/lobbyapi", LobbyApi_resetServerPing);
#ifdef SKIP_ASM
/**
 * Resets the lobby's server-ping state.
 *
 * Clears the failure count +0x20 and the next-ping time +0x18, and sets the last ping result +0x1C to -1 (none). See
 * LobbyApi_onServerPing.
 *
 * @param lobby  the lobby
 */
void LobbyApi_resetServerPing(LobbyApiRefT* lobby) {
    lobby->mPingFailures = 0;
    lobby->mNextPingTime = 0;
    *(unsigned *)&lobby->mLastPing = 0xFFFFFFFF;
}
#endif

//100%
INCLUDE_ASM("dirtysock/lobbyapi", LobbyApi_dropConnection);
#ifdef SKIP_ASM
/**
 * Drops the lobby connection with a reason and reports it.
 *
 * Sets the state +0xC to 'term', ORs @p flags into the event flags +8, resets the server-ping state (LobbyApi_resetServerPing) and
 * calls the connection routine (+0x52C, context +0x530) with an event of type 3, kind 'disc' and code @p reason.
 * LobbyApi_update calls it on timeouts ('time', 0x800), lost connections and failed logins ('auth', 2).
 *
 * @param lobby  the lobby
 * @param reason  the code passed in the 'disc' event
 * @param flags  the event flags to raise
 */
void LobbyApi_dropConnection(LobbyApiRefT* lobby, int reason, int flags) {
    int sp[4];
    int (*fn)(char *, int *, int);

    lobby->mState = 'term';
    lobby->mEventFlags |= flags;
    LobbyApi_resetServerPing((struct LobbyApiRefT *)lobby);
    fn = (int (*)(char*, int*, int))lobby->mEventProcs[3][0];
    if (fn != 0) {
        sp[0] = 3; sp[1] = 'disc'; sp[2] = reason; sp[3] = 0;
        fn(((char*)lobby), sp, lobby->mEventProcs[3][1]);
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("dirtysock/lobbyapi", LobbyApi_create);
#ifdef SKIP_ASM
extern void *lobbyman_alloc_7FF0(int) __asm__("lobbyman_alloc");
extern void cDirtysock_tag_TagFieldSetString_7FF0(void *, int, char *, char *) __asm__("cDirtysock_tag_TagFieldSetString");
extern int NetSession_create_7FF0(int) __asm__("NetSession_create");
extern int PingRpc_create_7FF0(void) __asm__("PingRpc_create");
extern void LobbyApi_disconnect_7FF0(void *) __asm__("LobbyApi_disconnect");

/**
 * Creates a lobby client object (1360 bytes) and returns it.
 *
 * Zeroes the block and stores the default tags (+0x34, 256 bytes): @p tagString is duplicated as tags when it contains '=',
 * otherwise stored as the "VERS" tag. Creates the lobby protocol (NetSession_create(0x8000), +0) and a ping object
 * (PingRpc_create, +4), stores the debug routine and its data (+0x548, +0x544; see LobbyApi_debugPrintf) and resets everything
 * with LobbyApi_disconnect. LobbyMan (LobbyMan::createLobbyApi) creates its mpLobbyApi with it.
 *
 * @param tagString  the default tags, or a version string, or 0
 * @param debugData  data passed to the debug routine
 * @param debugProc  the debug output routine, or 0
 * @return the lobby, or 0 when the allocation failed
 */
void *LobbyApi_create(char *tagString, int debugData, int debugProc) {
    LobbyApiRefT* lobbyRef;
    int pingRef;

    lobbyRef = (LobbyApiRefT*)lobbyman_alloc_7FF0(1360);
    if (((char*)lobbyRef) != 0) {
        memset(lobbyRef, 0, 1360);
        if (tagString != 0) {
            if (strchr(tagString, 61) != 0) {
                cDirtysock_tag_TagFieldDupl(lobbyRef->mTags, 0x100, tagString);
            } else {
                cDirtysock_tag_TagFieldSetString_7FF0(lobbyRef->mTags, 0x100, "VERS", tagString);
            }
        }
        *(int*)lobbyRef = NetSession_create_7FF0(0x8000);
        pingRef = PingRpc_create_7FF0();
        lobbyRef->mpDebugData = (void*)debugData;
        lobbyRef->mpDebugProc = (void (*)(void*, const char*))debugProc;
        lobbyRef->mpPing = (void*)pingRef;
        LobbyApi_disconnect_7FF0(lobbyRef);
    }
    return ((char*)lobbyRef);
}
#endif

//100%
INCLUDE_ASM("dirtysock/lobbyapi", LobbyApi_disconnect);
#ifdef SKIP_ASM
extern void lobbyman_free_80C0(void *) __asm__("lobbyman_free");
extern void *SortList_remove_80C0(int, int) __asm__("SortList_remove");
extern int HashTable_takeAny_80C0(int) __asm__("HashTable_takeAny");
extern void NetSession_disconnect_80C0(int) __asm__("NetSession_disconnect");

struct E_80C0 { int a, b, c, d, e; };
/* LobbyApiRefT (ealib/lobbyapi.h): its member names at these offsets. */
struct S_80C0 {
    int mpSession, mpPing, mEventFlags, mState;
    char pad[0x310 - 0x10];
    struct E_80C0 e[8];
    char pad2[0x53C - 0x3B0];
    char *mpRequests;
    int mPingsOutstanding;
    char pad3[0x54C - 0x544];
    int mRequestId;
};

/**
 * Disconnects the lobby and clears its state.
 *
 * Sets the state +0xC to 'offl', disconnects the protocol (NetSession_disconnect), empties and frees the entries of every open
 * list slot (+0x310), frees all pending request records (+0x53C), resets the server-ping state (LobbyApi_resetServerPing) and
 * clears the outstanding-ping count +0x540 and the request id counter +0x54C. Used by LobbyApi_create, LobbyApi_destroy and
 * LobbyMan's disconnect.
 *
 * @param lobby  the lobby
 */
void LobbyApi_disconnect(struct S_80C0 *lobby) {
    int i, entryRef;
    char *request;
    lobby->mState = 'offl';
    NetSession_disconnect_80C0(lobby->mpSession);
    for (i = 0; i < 8; i++) {
        if (lobby->e[i].a != 0) {
            while ((entryRef = HashTable_takeAny_80C0(lobby->e[i].a)) != 0) {
                lobbyman_free_80C0(SortList_remove_80C0(lobby->e[i].b, entryRef));
            }
        }
    }
    while (lobby->mpRequests != 0) {
        request = lobby->mpRequests;
        lobby->mpRequests = *(char **)(request + 0x40);
        lobbyman_free_80C0(request);
    }
    LobbyApi_resetServerPing(lobby);
    lobby->mPingsOutstanding = 0;
    lobby->mRequestId = 0;
}
#endif

//100%
INCLUDE_ASM("dirtysock/lobbyapi", LobbyApi_destroy);
#ifdef SKIP_ASM
extern void LobbyApi_disconnect_81C8(void *) __asm__("LobbyApi_disconnect");
extern void HashTable_destroy_81C8(int) __asm__("HashTable_destroy");
extern void SortList_destroy_81C8(int) __asm__("SortList_destroy");
extern void PingRpc_destroy_81C8(int) __asm__("PingRpc_destroy");
extern void NetSession_destroy_81C8(int) __asm__("NetSession_destroy");
extern void lobbyman_free_81C8(void *) __asm__("lobbyman_free");

struct S_81C8 { int h; int list; int pad[3]; };
/* LobbyApiRefT's member names at these offsets. */
struct O_81C8 { int mpSession; int mpPing; char pad[0x310 - 8]; struct S_81C8 s[8]; };

void LobbyApi_destroy_impl(struct O_81C8 *self) __asm__("LobbyApi_destroy");
/**
 * Destroys a lobby made by LobbyApi_create.
 *
 * Disconnects it (LobbyApi_disconnect), destroys every open list slot's index and list (HashTable_destroy, SortList_destroy), the
 * ping object (PingRpc_destroy) and the protocol (NetSession_destroy), then frees the lobby (lobbyman_free).
 */
void LobbyApi_destroy_impl(struct O_81C8 *self) {
    int i;
    LobbyApi_disconnect_81C8(self);
    for (i = 0; i < 8; i++) {
        if (self->s[i].h != 0) {
            HashTable_destroy_81C8(self->s[i].h);
            SortList_destroy_81C8(self->s[i].list);
        }
    }
    PingRpc_destroy_81C8(self->mpPing);
    NetSession_destroy_81C8(self->mpSession);
    lobbyman_free_81C8(self);
}
#endif

//100%
INCLUDE_ASM("dirtysock/lobbyapi", LobbyApi_setEventRoutine);
#ifdef SKIP_ASM
typedef struct { int a; int b; } E8248_pair;
typedef struct { char pad[0x514]; E8248_pair e[1]; } E8248_S;

/**
 * Sets one of the lobby's five event routines (+0x514 + 8 * @p i: routine, context).
 *
 * Slot 0 receives every message, 1 chat messages, 3 connection events and 4 game-session ("play") events
 * (LobbyApi_update); LobbyMan (LobbyMan::createLobbyApi) installs 0, 1, 3 and 4.
 *
 * @param table  the lobby
 * @param i  the routine slot (0-4)
 * @param callback  the routine
 * @param context  its context
 */
void LobbyApi_setEventRoutine(E8248_S *table, int i, int callback, int context) {
    table->e[i].a = callback;
    table->e[i].b = context;
}
#endif

//100%
INCLUDE_ASM("dirtysock/lobbyapi", LobbyApi_connect);
#ifdef SKIP_ASM
extern int LobbyApi_queueRequest_8260(void *, int, int, int) __asm__("LobbyApi_queueRequest");
extern void LobbyApi_dropRequests_8260(void *lobby) __asm__("LobbyApi_dropRequests");
extern void NetSession_connect_8260(int, int, int) __asm__("NetSession_connect");
extern void NetSession_disconnect_8260(int) __asm__("NetSession_disconnect");
extern int NetSession_send_8260(int, int, int, void *, int) __asm__("NetSession_send");
extern int NetSession_getTick_8260(int) __asm__("NetSession_getTick");
extern int str_connecting_to_pct_08x_pct_d_8260[] __asm__("str_connecting_to_pct_08x_pct_d");

/* LobbyApiRefT (ealib/lobbyapi.h): its member names at these offsets. */
struct S_8260 {
    int mpSession, mpPing, mEventFlags, mState, mTimeout, mStateTime;
    char pad[0x34 - 0x18];
    char mTags[0x3B0 - 0x34];
    int mPort, mAddress;
    char mDownText;
    char pad2[0x50C - 0x3B9];
    int mPendingSnapshots;
};

/**
 * Starts connecting the lobby to a server.
 *
 * Stores the address (+0x3B4) and port (+0x3B0), drops pending requests (LobbyApi_dropRequests), clears the snapshot counter
 * +0x50C, resets the server-ping state and queues an 'skey' request record with the routine and context (returns -1
 * when that fails). Then reconnects the protocol (NetSession_disconnect, NetSession_connect), prints "connecting to %08x:%d" through
 * LobbyApi_debugPrintf, sends '@dir' with the default tags (+0x34), sets the state +0xC to 'rdir', the timeout +0x10 to now +
 * 120000 and +0x14 to now, and clears the server-down text +0x3B8. LobbyMan calls it with port 11000.
 *
 * @param lobby  the lobby
 * @param serverAddr  the server address
 * @param serverPort  the server port
 * @param callback  the routine to call when the session key exchange completes
 * @param context  its context
 * @return 0, or -1 when the request record could not be made
 */
int LobbyApi_connect(struct S_8260 *lobby, int serverAddr, int serverPort, int callback, int context) {
    char buf[0x100];
    lobby->mAddress = serverAddr;
    lobby->mPort = serverPort;
    LobbyApi_dropRequests_8260(lobby);
    lobby->mPendingSnapshots = 0;
    LobbyApi_resetServerPing(lobby);
    if (LobbyApi_queueRequest_8260(lobby, 'skey', callback, context) == 0) {
        return -1;
    }
    NetSession_disconnect_8260(lobby->mpSession);
    NetSession_connect_8260(lobby->mpSession, lobby->mAddress, lobby->mPort);
    LobbyApi_debugPrintf(lobby, str_connecting_to_pct_08x_pct_d_8260, lobby->mAddress, lobby->mPort);
    cDirtysock_tag_TagFieldDupl(buf, 0x100, lobby->mTags);
    NetSession_send_8260(lobby->mpSession, 0x40646972, 0, buf, -1);
    lobby->mState = 'rdir';
    lobby->mTimeout = NetSession_getTick_8260(lobby->mpSession) + 0x1D4C0;
    lobby->mStateTime = NetSession_getTick_8260(lobby->mpSession);
    lobby->mDownText = 0;
    return 0;
}
#endif

//100%
INCLUDE_ASM("dirtysock/lobbyapi", LobbyApi_setListEnabled);
#ifdef SKIP_ASM
extern void lobbyman_free_8368(void *) __asm__("lobbyman_free");
extern int SortList_create_8368(int, int, int) __asm__("SortList_create");
extern void SortList_destroy_8368(int) __asm__("SortList_destroy");
extern void *SortList_remove_8368(int, int) __asm__("SortList_remove");
extern int HashTable_create_8368(int, int) __asm__("HashTable_create");
extern void HashTable_destroy_8368(int) __asm__("HashTable_destroy");
extern int HashTable_takeAny_8368(int) __asm__("HashTable_takeAny");
extern void NetSession_send_8368(int, int, int, char *, int) __asm__("NetSession_send");
extern void strcat_8368(char *, char *) __asm__("strcat");

/* "ROOMS=", "RANKS=", "USERS=", "1", "0" (in .sdata, 8-aligned); the original used string literals */
extern char D_004A48C8[];
extern char D_004A48D0[];

struct S_8368 { int h; int list; int a; int b; int pad; };
struct O_8368 { int lobby; char pad[0x8]; int state; char pad2[0x300]; struct S_8368 s[8]; };

/**
 * Opens or closes one of the lobby's list slots and returns the slot's list.
 *
 * Opening (@p on nonzero) a closed slot creates its index (HashTable_create(1000, 2000)) and list (SortList_create(100, 100,
 * 0)); closing an open one frees its entries and destroys both. For slots 0 (rooms), 1 (users) and 2 (ranks), when the
 * lobby is connected (state not 'offl', 'rdir' or 'conn') it tells the server with a 'sele' command "ROOMS=1",
 * "USERS=1" or "RANKS=1" ("=0" when closing). Nothing in the build calls it.
 *
 * @param i  the list slot (0-7)
 * @param on  nonzero to open, 0 to close
 * @return the slot's list (0 when closed or @p i is out of range)
 */
int LobbyApi_setListEnabled(struct O_8368 *self, unsigned int i, int on) {
    char buf[256];
    int entryRef;

    if (i >= 8) {
        return 0;
    }
    if (i == 0) {
        __builtin_memcpy(buf, "ROOMS=", 7);
    } else if (i == 2) {
        __builtin_memcpy(buf, "RANKS=", 7);
    } else if (i == 1) {
        __builtin_memcpy(buf, "USERS=", 7);
    } else {
        buf[0] = 0;
    }
    if (on) {
        if (self->s[i].h == 0) {
            int state;

            self->s[i].h = HashTable_create_8368(1000, 2000);
            self->s[i].list = SortList_create_8368(100, 100, 0);
            state = self->state;
            if (state != 'offl' && state != 'rdir' && state != 'conn' && buf[0] != 0) {
                strcat_8368(buf, D_004A48C8);
                NetSession_send_8368(self->lobby, 'sele', 0, buf, -1);
            }
        }
    }
    if (!on) {
        if (self->s[i].h != 0) {
            int state;

            while ((entryRef = HashTable_takeAny_8368(self->s[i].h)) != 0) {
                lobbyman_free_8368(SortList_remove_8368(self->s[i].list, entryRef));
            }
            HashTable_destroy_8368(self->s[i].h);
            self->s[i].h = 0;
            SortList_destroy_8368(self->s[i].list);
            self->s[i].list = 0;
            state = self->state;
            if (state != 'offl' && state != 'rdir' && state != 'conn' && buf[0] != 0) {
                strcat_8368(buf, D_004A48D0);
                NetSession_send_8368(self->lobby, 'sele', 0, buf, -1);
            }
        }
    }
    return self->s[i].list;
}
#endif

//100%
INCLUDE_ASM("dirtysock/lobbyapi", LobbyApi_openList);
#ifdef SKIP_ASM
extern int HashTable_create_85B0(int, int) __asm__("HashTable_create");
extern int SortList_create_85B0(int, int, int) __asm__("SortList_create");
extern void SortList_setUserWord_85B0(int, int) __asm__("SortList_setUserWord");

struct S_85B0 { int h; int list; int a; int b; int pad; };
struct O_85B0 { char pad[0x310]; struct S_85B0 s[8]; };

int LobbyApi_openList_impl(struct O_85B0 *self, unsigned int i, int a, int b) __asm__("LobbyApi_openList");
/**
 * Opens one of the lobby's list slots with a change routine and returns its list.
 *
 * Stores the routine and context in the slot (+0x310 + 0x14 * @p i, +8 / +0xC), creates the index (HashTable_create(1000,
 * 2000)) and the list (SortList_create(100, 100, 0)) and links them (SortList_setUserWord). Does not check whether the slot was
 * already open. LobbyMan opens the room, user and rank lists (slots 0-2) and rank snapshots (slot 4) with it.
 *
 * @param i  the list slot (0-7)
 * @param callback  the routine LobbyApi_notifyListChanges calls when the list changes
 * @param context  its context
 * @return the new list, or 0 when @p i is out of range
 */
int LobbyApi_openList_impl(struct O_85B0 *self, unsigned int i, int callback, int context) {
    int listRef = 0;
    if (i < 8) {
    self->s[i].a = callback;
    self->s[i].b = context;
    self->s[i].h = HashTable_create_85B0(1000, 2000);
    self->s[i].list = SortList_create_85B0(100, 100, 0);
    SortList_setUserWord_85B0(self->s[i].list, self->s[i].h);
    listRef = self->s[i].list;
    }
    return listRef;
}
#endif

//100%
INCLUDE_ASM("dirtysock/lobbyapi", LobbyApi_setListRoutine);
#ifdef SKIP_ASM
typedef struct { int a, b, c, d, e; } Q_8650;
typedef struct { char pad[0x314]; Q_8650 q[8]; } S_8650;

/**
 * Changes a lobby list slot's change routine and context, and returns its list.
 *
 * @param table  the lobby
 * @param i  the list slot (0-7)
 * @param callback  the new routine
 * @param context  its context
 * @return the slot's list, or 0 when @p i is out of range
 */
int LobbyApi_setListRoutine(S_8650 *table, unsigned int i, int callback, int context) {
    int listRef = 0;
    if (i < 8U) {
        table->q[i].b = callback;
        table->q[i].c = context;
        listRef = table->q[i].a;
    }
    return listRef;
}
#endif

//100%
INCLUDE_ASM("dirtysock/lobbyapi", LobbyApi_closeList);
#ifdef SKIP_ASM
// From candidtheartist's fork (github.com/candidtheartist/ssx3), via its pull request to this repository.
typedef struct { int a; int b; int x; int y; int d; } E_8688;
typedef struct { char pad[0x310]; E_8688 e[8]; } T_8688;
extern int SortList_getUserWord_8688(int) __asm__("SortList_getUserWord");
extern int HashTable_takeAny_8688(int) __asm__("HashTable_takeAny");
extern void *SortList_remove_8688(int, int) __asm__("SortList_remove");
extern void lobbyman_free_8688(void *) __asm__("lobbyman_free");
extern void HashTable_destroy_8688(int) __asm__("HashTable_destroy");
extern void SortList_destroy_8688(int) __asm__("SortList_destroy");

/**
 * Destroys a list opened with LobbyApi_openList.
 *
 * Frees every entry (through the index SortList_getUserWord returns for the list), destroys the index and the list; when the
 * slot still refers to this list its index and list words are cleared. The slot's routine and context are cleared in
 * any case. LobbyMan closes its room, user, rank and snapshot lists with it.
 *
 * @param i  the list slot (0-7)
 * @param listRef  the list
 */
void LobbyApi_closeList(T_8688 *self, unsigned int i, int listRef) {
    int iter;
    int item;
    if (i < 8 && listRef != 0) {
        iter = SortList_getUserWord_8688(listRef);
        while ((item = HashTable_takeAny_8688(iter)) != 0) {
            lobbyman_free_8688(SortList_remove_8688(listRef, item));
        }
        HashTable_destroy_8688(iter);
        SortList_destroy_8688(listRef);
        if (self->e[i].b == listRef) {
            self->e[i].a = 0;
            self->e[i].b = 0;
        }
        self->e[i].x = 0;
        self->e[i].y = 0;
    }
}
#endif

//100%
INCLUDE_ASM("dirtysock/lobbyapi", LobbyApi_addListEntry);
#ifdef SKIP_ASM
extern void *lobbyman_alloc_8778(int) __asm__("lobbyman_alloc");
extern int HashTable_findString_8778(int, char *) __asm__("HashTable_findString");
extern int SortList_add_8778(int, void *) __asm__("SortList_add");
extern int HashTable_addString_8778(int, char *, int) __asm__("HashTable_addString");

struct S_8778 { int h; int list; int a; int b; int pad; };
struct O_8778 { char pad[0x310]; struct S_8778 s[8]; };
struct B_8778 { char b[0xA8]; };

int LobbyApi_addListEntry_impl(struct O_8778 *self, unsigned int i, char *arg) __asm__("LobbyApi_addListEntry");
/**
 * Adds an entry to one of the lobby's keyed lists (slots 3-7), unless its name is already there.
 *
 * Slot 3 takes a name: a zeroed 312-byte record is made with the name at +8. Slots 4-7 take a 168-byte record, copied,
 * keyed by its name at +8. The record is added to the slot's list (SortList_add) and indexed by name (HashTable_addString).
 * Nothing in the build calls it.
 *
 * @param i  the list slot (3-7)
 * @param record  the name (slot 3) or the record to copy (slots 4-7)
 * @return 1 when added, 0 when the name was present, -1 when @p i is invalid or the slot is closed
 */
int LobbyApi_addListEntry_impl(struct O_8778 *self, unsigned int i, char *record) {
    if (i < 8) {
        if (self->s[i].h == 0) {
            return -1;
        }
        if (i == 3) {
            char *newRecord;
            int entryRef;
            if (HashTable_findString_8778(self->s[3].h, record) != 0) {
                return 0;
            }
            newRecord = lobbyman_alloc_8778(312);
            memset(newRecord, 0, 312);
            strcpy(newRecord + 8, record);
            entryRef = SortList_add_8778(self->s[3].list, newRecord);
            HashTable_addString_8778(self->s[3].h, newRecord + 8, entryRef);
            return 1;
        }
        if (i - 4 < 4) {
            char *newRecord;
            int entryRef;
            if (HashTable_findString_8778(self->s[i].h, record + 8) != 0) {
                return 0;
            }
            newRecord = lobbyman_alloc_8778(168);
            *(struct B_8778 *)newRecord = *(struct B_8778 *)record;
            entryRef = SortList_add_8778(self->s[i].list, newRecord);
            HashTable_addString_8778(self->s[i].h, newRecord + 8, entryRef);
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
extern int HashTable_findString_8968(int, int) __asm__("HashTable_findString");
extern int HashTable_removeString_8968(int, int) __asm__("HashTable_removeString");
extern void *SortList_remove_8968(int, int) __asm__("SortList_remove");
extern void lobbyman_free_8968(void *) __asm__("lobbyman_free");

struct S_8968 { int h; int list; int a; int b; int pad; };
struct O_8968 { char pad[0x310]; struct S_8968 s[8]; };

int LobbyApi_removeListEntry_impl(struct O_8968 *self, unsigned int i, int arg) __asm__("LobbyApi_removeListEntry");
/**
 * Removes a named entry from one of the lobby's keyed lists (slots 3-7).
 *
 * Looks the name up in the slot's index (HashTable_findString), removes it (HashTable_removeString) and frees the entry taken from the
 * list (SortList_remove). Nothing in the build calls it.
 *
 * @param i  the list slot (3-7)
 * @param entryName  the entry's name
 * @return 1 when removed, 0 when not found, -1 when @p i is invalid or the slot is closed
 */
int LobbyApi_removeListEntry_impl(struct O_8968 *self, unsigned int i, int entryName) {
    int entryRef;
    if (i < 8) {
        if (self->s[i].h == 0) {
            return -1;
        }
        if (i - 3 >= 5) {
            return -1;
        }
        entryRef = HashTable_findString_8968(self->s[i].h, entryName);
        if (entryRef == 0) {
            return 0;
        }
        HashTable_removeString_8968(self->s[i].h, entryName);
        lobbyman_free_8968(SortList_remove_8968(self->s[i].list, entryRef));
        return 1;
    }
    return -1;
}
#endif

//100%
INCLUDE_ASM("dirtysock/lobbyapi", LobbyApi_hasListEntry);
#ifdef SKIP_ASM
extern int HashTable_findString(int, int);

/**
 * Tells whether a lobby list slot's index holds a name.
 *
 * @param lobby  the lobby
 * @param slot  the list slot (0-7)
 * @param entryName  the name or key to look up (HashTable_findString)
 * @return 1 when present, 0 when not, -1 when @p slot is invalid or closed
 */
int LobbyApi_hasListEntry(struct LobbyApiRefT *lobby, unsigned int slot, int entryName) {
    int temp_4;

    if (slot < 8U) {
        temp_4 = lobby->mLists[slot][0];
        if (temp_4 != 0) {
            return HashTable_findString(temp_4, entryName) != 0;
        }
    }
    return -1;
}
#endif

//100%
INCLUDE_ASM("dirtysock/lobbyapi", LobbyApi_getText);
#ifdef SKIP_ASM
/**
 * Returns one of the lobby's text fields by FourCC.
 *
 * 'user' or 'acct': the account name from the login reply (+0x134); 'pers': the persona (+0x174); 'room': the room name
 * (+0x1C0); 'play': the game-session record (+0x200) when its WHEN time (+0x2CC) is set; 'down': the server-down
 * message (+0x3B8) when not empty.
 *
 * @param lobby  the lobby
 * @param k  the field FourCC
 * @return the field, or 0 when unknown or empty
 */
char *LobbyApi_getText(LobbyApiRefT* lobby, int k) {
    if (k == 'user' || k == 'acct') return lobby->mAccount;
    if (k == 'pers') return lobby->mPersona;
    if (k == 'room') return lobby->mRoomName;
    if (k == 'play') return (lobby->mGameWhen == 0) ? 0 : lobby->mGameSession;
    if (k == 'down') return (lobby->mDownText[0] == 0) ? 0 : lobby->mDownText;
    return 0;
}
#endif

//100%
INCLUDE_ASM("dirtysock/lobbyapi", LobbyApi_clearField);
#ifdef SKIP_ASM
/**
 * Clears a lobby field by FourCC: for 'play' it zeroes the game session's WHEN time (+0x2CC), so LobbyApi_getText stops
 * returning the session. Other keys do nothing.
 *
 * @param lobby  the lobby
 * @param key  the field FourCC
 */
void LobbyApi_clearField(LobbyApiRefT* lobby, int key) {
    if (key == 'play') {
        lobby->mGameWhen = 0;
    }
}
#endif

//100%
INCLUDE_ASM("dirtysock/lobbyapi", LobbyApi_sendCommand);
#ifdef SKIP_ASM
extern int cDirtysock_tag_TagFieldFind_8B10(char *, char *) __asm__("cDirtysock_tag_TagFieldFind");
extern int cDirtysock_tag_TagFieldGetNumber_8B10(int, int) __asm__("cDirtysock_tag_TagFieldGetNumber");
extern int cDirtysock_tag_TagFieldGetString_8B10(int, char *, int, char *) __asm__("cDirtysock_tag_TagFieldGetString");
extern void cDirtysock_tag_TagFieldSetString_8B10(char *, int, char *, char *) __asm__("cDirtysock_tag_TagFieldSetString");
extern void lobbyman_free_8B10(void *) __asm__("lobbyman_free");
extern void *SortList_remove_8B10(int, int) __asm__("SortList_remove");
extern int HashTable_takeAny_8B10(int) __asm__("HashTable_takeAny");
extern void NetSession_send_8B10(int, int, int, char *, int) __asm__("NetSession_send");

extern char str_empty_k[];
extern char str_PASS_b[];
extern char str_MASK[];
extern char str_CHAN_b[];

struct S_8B10 { int h; int list; int a; int b; int pad; };
/* LobbyApiRefT (ealib/lobbyapi.h): its member names at these offsets. */
struct O_8B10 {
    int mpSession, mpPing, mEventFlags, mState;
    char pad10[0x24 - 0x10];
    char mSessionKey[0x10];
    char mTags[0x310 - 0x34];
    struct S_8B10 s[8];
    char pad3B0[0x4B8 - 0x3B0];
    int mSess;
    char mMask[0x508 - 0x4BC];
    int mChannel;
    int mPendingSnapshots;
};

/**
 * Sends a command to the lobby server and returns its request id.
 *
 * Allowed only in the states 'idle', 'auth', 'acct' and 'skey' (else -1). Queues a request record with the routine and
 * context (LobbyApi_queueRequest; -2 when that fails). For 'auth', 'acct' and 'pass' the tags are copied, the lobby's default
 * tags (+0x34) merged in (cDirtysock_tag_TagFieldMerge) and PASS replaced: without a session key (+0x24 empty) by TagFieldSetCrypt
 * with the MASK text from the '@dir' reply (+0x4BC) plus a MASK tag holding its SESS number (+0x4B8); with one by '~'
 * and the password encrypted with it (LobbyCrypt_encodeText). A 'snap' command empties the list slot named by its CHAN tag
 * (4-7), clears +0x508 and counts a pending snapshot (+0x50C). The command goes out with NetSession_send. LobbyMan's
 * requests (LobbyMan::sendRequest and others) use it.
 *
 * @param cmd  the command FourCC
 * @param tags  the command's tag text
 * @param callback  the routine for the reply, or 0
 * @param context  its context
 * @return the request id, -1 in the wrong state, -2 when the record could not be made
 */
int LobbyApi_sendCommand(struct O_8B10 *self, int cmd, char *tags, int callback, int context) {
    char buf[0x200];
    char str[0x20];
    int *n;
    int st;
    int k;
    int entryRef;

    st = self->mState;
    if (st != 'idle' && st != 'auth' && st != 'acct' && st != 'skey') {
        return -1;
    }
    n = LobbyApi_queueRequest(self, cmd, callback, context);
    if (n == 0) {
        return -2;
    }
    if (cmd == 'auth' || cmd == 'acct' || cmd == 'pass') {
        cDirtysock_tag_TagFieldDupl(buf, 0x200, tags);
        cDirtysock_tag_TagFieldMerge(buf, 0x200, self->mTags);
        cDirtysock_tag_TagFieldGetString_8B10(cDirtysock_tag_TagFieldFind_8B10(buf, str_PASS_b), str + 1, 0x1F,
                                              str_empty_k);
        if (self->mSessionKey[0] == 0) {
            cDirtysock_tag_TagFieldSetCrypt(buf, 0x200, str_PASS_b, self->mMask, str + 1);
            cDirtysock_tag_TagFieldSetNumber(buf, 0x200, str_MASK, self->mSess);
        } else {
            str[0] = '~';
            LobbyCrypt_encodeText(str + 1, 0x1F, str + 1, self->mSessionKey, 0x10, 0x10);
            cDirtysock_tag_TagFieldSetString_8B10(buf, 0x200, str_PASS_b, str);
        }
        tags = buf;
    }
    if (cmd == 'snap') {
        k = cDirtysock_tag_TagFieldGetNumber_8B10(cDirtysock_tag_TagFieldFind_8B10(tags, str_CHAN_b), 0);
        if (k >= 4 && k < 8 && self->s[k].h != 0) {
            while ((entryRef = HashTable_takeAny_8B10(self->s[k].h)) != 0) {
                lobbyman_free_8B10(SortList_remove_8B10(self->s[k].list, entryRef));
            }
        }
        self->mChannel = 0;
        self->mPendingSnapshots++;
    }
    NetSession_send_8B10(self->mpSession, cmd, 0, tags, -1);
    return *n;
}
#endif

//100%
INCLUDE_ASM("dirtysock/lobbyapi", LobbyApi_cancelCallbacks);
#ifdef SKIP_ASM
/**
 * Cancels the reply routine of pending lobby requests.
 *
 * Clears the routine (+0x38) of every queued request record with id @p entryId, or of all of them for -1; the records
 * stay queued. LobbyMan uses it to abandon requests it timed out.
 *
 * @param lobby  the lobby
 * @param entryId  the request id, or -1 for all
 * @return 1 when at least one record matched, 0 otherwise
 */
int LobbyApi_cancelCallbacks(void *lobby, int entryId) {
    int var_6;
    void **var_4;
    void *temp_2;
    void *temp_3;

    var_6 = 0;
    var_4 = lobby + 0x53C;
    if ((*(int *)((char*)(lobby) + (0x53C))) != 0) {
        do {
            temp_3 = *var_4;
            if (((*(int *)((char*)(temp_3) + (0))) == entryId) || (entryId == -1)) {
                (*(int *)((char*)(temp_3) + (0x38))) = 0;
                var_6 = 1;
            }
            temp_2 = *var_4;
            var_4 = temp_2 + 0x40;
        } while ((*(int *)((char*)(temp_2) + (0x40))) != 0);
    }
    return var_6;
}
#endif

//100%
INCLUDE_ASM("dirtysock/lobbyapi", LobbyApi_ping);
#ifdef SKIP_ASM
// From candidtheartist's fork (github.com/candidtheartist/ssx3), via its pull request to this repository.
/* LobbyApiRefT (ealib/lobbyapi.h): its member names at these offsets. */
typedef struct {
    int mpSession; int mpPing; int mEventFlags; int mState; char pad[0x530]; int mPingsOutstanding;
} S_8DC0;
typedef struct { int id; int f4; int addr; int t; char pad[8]; char name[0x20]; } N_8DC0;
extern int NetSession_getTick_8DC0(int) __asm__("NetSession_getTick");
extern int TagFieldSetString_8DC0(char *, int, char *, char *) __asm__("cDirtysock_tag_TagFieldSetString");
extern int PingRpc_request_8DC0(int, int, char *, int) __asm__("PingRpc_request");

/**
 * Pings a host through the lobby's ping object and returns the ping's request id.
 *
 * Only in the states 'conn', 'idle', 'auth' and 'acct' (-1 otherwise), with a ping object (+4; -2) and fewer than 64
 * pings outstanding (+0x540; -3). Queues a 'ping' record (LobbyApi_queueRequest; -4 when that fails) with the address, the
 * deadline (protocol time + @p x) and the name, then sends the ping with NAME and ADDR tags (PingRpc_request) and counts
 * it. The routine gets the 'ping' event built by LobbyApi_handlePings. LobbyMan pings players with a 5000 timeout;
 * LobbyApi_pingServer pings the server.
 *
 * @param name  the host's name
 * @param addr  the host's address
 * @param x  the timeout, in protocol time units
 * @param callback  the routine for the result
 * @param context  its context
 * @return the ping's request id, or a negative error
 */
int LobbyApi_ping(S_8DC0 *self, char *name, int addr, int x, int callback, int context) {
    char buf[0x100];
    N_8DC0 *n;
    int st = self->mState;
    if (st != 'conn' && st != 'idle' && st != 'auth' && st != 'acct') return -1;
    if (self->mpPing == 0) return -2;
    if (self->mPingsOutstanding >= 0x40) return -3;
    n = LobbyApi_queueRequest(self, 'ping', callback, context);
    if (n == 0) return -4;
    n->addr = addr;
    n->t = NetSession_getTick_8DC0(self->mpSession) + x;
    strncpy(n->name, name, 0x1F);
    buf[0] = 0;
    TagFieldSetString_8DC0(buf, 0x100, "NAME", name);
    cDirtysock_tag_TagFieldSetAddress(buf, 0x100, "ADDR", addr);
    PingRpc_request_8DC0(self->mpPing, addr, buf, 0x100);
    self->mPingsOutstanding++;
    return n->id;
}
#endif

//100%
INCLUDE_ASM("dirtysock/lobbyapi", LobbyApi_getStatus);
#ifdef SKIP_ASM
/**
 * Returns one of the lobby's status values by FourCC.
 *
 * 'stat': the state +0xC; 'rflg': the room flags +0x1BC; 'extn': the external address +0x4FC; 'locl': the local address
 * +0x500; 'inat': 1 when both addresses are known and differ (behind NAT); 'more': +0x504 (from the 'sele' reply's
 * MORE); 'slot': +0x510 (its SLOTS).
 *
 * @param lobby  the lobby
 * @param key  the value FourCC
 * @return the value, or 0 for an unknown key
 */
int LobbyApi_getStatus(LobbyApiRefT* lobby, unsigned key) {
    int extAddr, localAddr;
    if (key == 'stat') return lobby->mState;
    if (key == 'rflg') return lobby->mRoomFlags;
    if (key == 'extn') return lobby->mExternalAddr;
    if (key == 'locl') return lobby->mLocalAddr;
    if (key == 'inat') {
        extAddr = lobby->mExternalAddr;
        if (extAddr != 0) {
            localAddr = lobby->mLocalAddr;
            if (localAddr != 0)
                return extAddr != localAddr;
        }
        return 0;
    }
    if (key == 'more') return lobby->mMore;
    if (key == 'slot') return lobby->mSlots;
    return 0;
}
#endif

//100%
INCLUDE_ASM("dirtysock/lobbyapi", LobbyApi_takeEvent);
#ifdef SKIP_ASM
/**
 * Takes the lowest pending event flag off the lobby and returns it.
 *
 * Clears the lowest set bit of the event flags +8 (set by LobbyApi_update and LobbyApi_dropConnection) and returns that bit, 0 when
 * none is set. LobbyMan's update polls it.
 *
 * @param lobby  the lobby
 * @return the event bit taken, or 0
 */
int LobbyApi_takeEvent(LobbyApiRefT* lobby) {
    int temp_2;
    int temp_3;

    temp_2 = lobby->mEventFlags;
    temp_3 = temp_2 & (temp_2 - 1);
    lobby->mEventFlags = temp_3;
    return temp_2 ^ temp_3;
}
#endif

//100%
INCLUDE_ASM("dirtysock/lobbyapi", LobbyApi_printMessage);
#ifdef SKIP_ASM
// From candidtheartist's fork (github.com/candidtheartist/ssx3), via its pull request to this repository.
extern char str_recv_pct_cpct_cpct_cpct_c_pct_cpct_cpct_8FD0[] __asm__("str_recv_pct_cpct_cpct_cpct_c_pct_cpct_cpct");
extern char str_null_data_8FD0[] __asm__("str_null_data");
extern char str_binary_data_8FD0[] __asm__("str_binary_data");
extern char str_long_data_8FD0[] __asm__("str_long_data");

/**
 * Prints an incoming lobby message for debugging.
 *
 * Prints "recv: %c%c%c%c/%c%c%c%c" through LobbyApi_debugPrintf with the event's kind and code FourCCs (kind -1 shows as
 * '****' with code 'conn', 'disc' or '----'; a 0 code shows as '----'), then the text: " [null data]" when empty, "
 * [binary data]" when it has control characters other than tab, newline and return, " [long data]" when over 240
 * characters, otherwise the text itself. LobbyMan::onincomingmsg calls it.
 *
 * @param out  the lobby (for its debug routine)
 * @param event  the event (+4 kind, +8 code, +0xC text)
 */
void LobbyApi_printMessage(void *out, int *event) {
    int eventKind = event[1];
    int eventCode = event[2];
    char *eventText = (char *)event[3];
    int n;
    int bad;

    if (eventCode == 0) eventCode = 0x2D2D2D2D;
    if (eventKind == -1) {
        eventKind = 0x2A2A2A2A;
        if (eventCode == -1) {
            eventCode = 'conn';
        } else if (eventCode == (int)0xFEFEFEFE) {
            eventCode = 'disc';
        } else {
            eventCode = 0x2D2D2D2D;
        }
    }
    LobbyApi_debugPrintf(out, str_recv_pct_cpct_cpct_cpct_c_pct_cpct_cpct_8FD0, eventKind >> 24, eventKind >> 16,
                         eventKind >> 8, eventKind, eventCode >> 24, eventCode >> 16, eventCode >> 8, eventCode);
    n = 0;
    bad = 0;
    for (; eventText[n] != 0 && eventText[n] < 0x7F; n++) {
        if (eventText[n] < 0x20 && !(eventText[n] == '\t' || eventText[n] == '\n') && eventText[n] != '\r') {
            bad = 1;
            break;
        }
    }
    if (n == 0) {
        LobbyApi_debugPrintf(out, str_null_data_8FD0);
    } else if (bad == 1) {
        LobbyApi_debugPrintf(out, str_binary_data_8FD0);
    } else if (n > 0xF0) {
        LobbyApi_debugPrintf(out, str_long_data_8FD0);
    } else {
        LobbyApi_debugPrintf(out, "%s\n", eventText);
    }
}
#endif

//100%
INCLUDE_ASM("dirtysock/lobbyapi", LobbyApi_rankList);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
extern void *lobbyman_alloc_9160(int) __asm__("lobbyman_alloc");
extern void lobbyman_free_9160(void *) __asm__("lobbyman_free");
extern int *SortList_getAt_9160(int, int) __asm__("SortList_getAt");
extern int SortList_getCount_9160(int) __asm__("SortList_getCount");
extern int HashTable_removeString_9160(int, void *) __asm__("HashTable_removeString");
extern void *SortList_remove_9160(int, int) __asm__("SortList_remove");
extern char str_bogus_9160[] __asm__("str_bogus") __attribute__((aligned(8)));

/**
 * Ranks the entries of the lobby's rank list and drops those below a cut-off.
 *
 * Works on list slot 2 (+0x338 index, +0x33C list; -1 when not open). Builds a histogram of the scores (8192 shorts);
 * entries with a score outside 1-8191 get 500 and the name "bogus". Turning the counts into ranks from the top, once
 * more than @p limit entries are counted the lower scores are zeroed (when the list holds that many). Every remaining
 * entry gets its rank at +4; the zeroed ones are removed from the index and the list. Nothing in the build calls it.
 *
 * @param limit  how many top entries to keep
 * @return the number of ranked entries kept
 */
int LobbyApi_rankList(LobbyApiRefT* self, int limit) {
    int rankList = self->mLists[2][1];
    int rankIndex = self->mLists[2][0];
    int k, sum, res;
    short *hist;
    short *histSlot;
    int *rankEntry;
    if (rankIndex == 0 || rankList == 0) {
        return -1;
    }
    k = 0;
    hist = (short *)lobbyman_alloc_9160(0x4000);
    memset(hist, 0, 0x4000);
    while ((rankEntry = SortList_getAt_9160(rankList, k)) != 0) {
        if ((unsigned)(rankEntry[0] - 1) >= 0x1FFF) {
            rankEntry[0] = 500;
            __builtin_memcpy(rankEntry + 2, str_bogus_9160, 6);
        }
        k++;
        hist[rankEntry[0]]++;
    }
    sum = 1;
    k = 0x1FFF;
    histSlot = hist + 0x1FFF;
    do {
        res = *histSlot;
        *histSlot = sum;
        sum += res;
        if (sum > limit) {
            int cnt = SortList_getCount_9160(rankList);
            if (cnt >= sum) {
                int i = 0;
                while ((rankEntry = SortList_getAt_9160(rankList, i)) != 0) {
                    if (rankEntry[0] <= k) {
                        rankEntry[0] = 0;
                    }
                    i++;
                }
            }
            break;
        }
        k--;
        histSlot--;
    } while (k >= 0);
    res = 0;
    k = 0;
    while ((rankEntry = SortList_getAt_9160(rankList, k)) != 0) {
        if (rankEntry[0] > 0) {
            res++;
            rankEntry[1] = hist[rankEntry[0]];
        }
        k++;
    }
    k = 0;
    while ((rankEntry = SortList_getAt_9160(rankList, k)) != 0) {
        if (rankEntry[0] == 0) {
            lobbyman_free_9160(SortList_remove_9160(rankList, HashTable_removeString_9160(rankIndex, rankEntry + 2)));
        } else {
            k++;
        }
    }
    lobbyman_free_9160(hist);
    return res;
}
#endif

//100%
INCLUDE_ASM("dirtysock/lobbyapi", LobbyApi_pickRoom);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
/* A room record (LobbyApi_update's Room_95C8; names ours, from the tags). */
struct N_9378 { int id; int f4; unsigned int flags; int userLimit; int userCount; int userCountText; int flagText;
    char name[1]; };
extern int SortList_update_9378(int) __asm__("SortList_update");
extern int SortList_bumpChanged(int, int);
extern int SortList_getPassCount_9378(int) __asm__("SortList_getPassCount");
extern struct N_9378 *SortList_getAt_9378(int, int) __asm__("SortList_getAt");
extern int strncmp_view(const char *, const char *, int) __asm__("strncmp");

/**
 * Picks a room in the lobby's room list for joining.
 *
 * Among the room-list entries (slot 0) whose flags (+8) masked with @p mask equal @p val and whose name begins with
 * @p name, prefers the fullest room below @p limit percent full (users T at +0x10 * 100 / limit L at +0xC), otherwise
 * the emptiest. It first calls SortList_bumpChanged on the room list with SortList_update's result. Nothing in the build calls
 * it.
 *
 * @param limit  the fullness limit in percent
 * @param mask  the flag bits to test
 * @param val  the value they must have
 * @param name  the room-name prefix, or 0 for any
 * @param def  the index returned when no room matches
 * @return the chosen room's index in the list, or @p def
 */
int LobbyApi_pickRoom(char *self, int limit, unsigned int mask, unsigned int val, char *name, int def) {
    int i;
    int best = -1;
    int minv = 999;
    int mini = def;

    if (name == 0) {
        name = "";
    }
    if (*(int *)(self + 0x310) != 0) {
    i = 0;
    SortList_bumpChanged(*(int *)(self + 0x314), SortList_update_9378(*(int *)(self + 0x314)));
    for (; i < SortList_getPassCount_9378(*(int *)(self + 0x314)); i++) {
        struct N_9378 *n = SortList_getAt_9378(*(int *)(self + 0x314), i);
        int fullness;
        if ((n->flags & mask) != val) continue;
        if (strncmp_view(n->name, name, strlen(name)) != 0) continue;
        fullness = n->userCount * 100 / n->userLimit;
        if (fullness < limit) {
            if (best < fullness) {
                def = i;
                best = fullness;
            }
        }
        if (fullness < minv) {
            minv = fullness;
            mini = i;
        }
    }
    if (best < 0) {
        best = minv;
        def = mini;
    }
    }
    return def;
}
#endif

//100%
INCLUDE_ASM("dirtysock/lobbyapi", LobbyApi_onServerPing);
#ifdef SKIP_ASM
extern int cDirtysock_tag_TagFieldFind_94F0(int, char *) __asm__("cDirtysock_tag_TagFieldFind");
extern int cDirtysock_tag_TagFieldGetNumber_94F0(int, int) __asm__("cDirtysock_tag_TagFieldGetNumber");
extern char str_server_ICMP_timeout_94F0[] __asm__("str_server_ICMP_timeout");

/**
 * Ping routine for the lobby's server pings (installed by LobbyApi_pingServer).
 *
 * Handles 'ping' events only. A PING of 0 (timeout) prints "server ICMP timeout" and counts a failure (+0x20): after 3
 * the count restarts at 0, otherwise the next ping is due at once (+0x18 = func_003F4330()). A nonzero PING is stored
 * (+0x1C, later reported to the server in '~png' replies) and the next ping is scheduled 30000 later with the failure
 * count cleared.
 *
 * @param lobby  the lobby
 * @param event  the event (+4 kind, +0xC tag text)
 */
void LobbyApi_onServerPing(void *lobby, void *event) {
    int n;
    if (*(int *)((char *)event + 4) == 'ping') {
        n = cDirtysock_tag_TagFieldGetNumber_94F0(
                cDirtysock_tag_TagFieldFind_94F0(*(int *)((char *)event + 0xC), "PING"), 0);
        if (n == 0) {
            LobbyApi_debugPrintf(lobby, str_server_ICMP_timeout_94F0);
            *(int *)((char *)lobby + 0x20) += 1;
            if (*(int *)((char *)lobby + 0x20) == 3) {
                *(int *)((char *)lobby + 0x20) = 0;
            } else {
                *(int *)((char *)lobby + 0x18) = func_003F4330();
            }
        } else {
            *(int *)((char *)lobby + 0x1C) = n;
            *(int *)((char *)lobby + 0x18) = func_003F4330() + 30000;
            *(int *)((char *)lobby + 0x20) = 0;
        }
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("dirtysock/lobbyapi", LobbyApi_pingServer);
#ifdef SKIP_ASM
extern void LobbyApi_ping_9590(void *, void *, int, int, void *, int) __asm__("LobbyApi_ping");
extern char LobbyApi_onServerPing_9590[] __asm__("LobbyApi_onServerPing");

/**
 * Pings the lobby server: LobbyApi_ping with the name "@server", the server address (+0x3B4), a 3000 timeout and
 * LobbyApi_onServerPing as the routine. Called by LobbyApi_update after the redirect.
 *
 * @param lobby  the lobby
 */
void LobbyApi_pingServer(LobbyApiRefT* lobby) {
    LobbyApi_ping_9590(lobby, "@server", lobby->mAddress, 3000, LobbyApi_onServerPing_9590, 0);
}
#endif

//100%
INCLUDE_ASM("dirtysock/lobbyapi", LobbyApi_update);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
struct Ev_95C8 { int type; int kind; int code; char *data; };
struct Rec_95C8 {
    int f0;
    int tag;
    int f8[12];
    void (*fn)(void *, struct Ev_95C8 *, int);
    int ctx;
    struct Rec_95C8 *next;
};
struct Slot_95C8 { int h; int list; int routine; int context; int spare; };
struct Cb_95C8 { void (*fn)(void *, struct Ev_95C8 *, int); int ctx; };
struct Sess_95C8 {                  /* 0x110 */
    char name[0x20];
    char self[0x20];
    char host[0x20];
    char oppo[0x20];
    char player1[0x10];             /* the P1 .. P4 tags */
    char player2[0x10];
    char player3[0x10];
    char player4[0x10];
    int addr;
    int from;
    int seed;
    int when;
    char auth[0x40];
};
struct Room_95C8 {                  /* 0x68 */
    int id;
    int f04;
    int flags;
    int userLimit;                  /* the L tag (names ours, from the tags) */
    int userCount;                  /* the T tag */
    char userCountText[4];          /* userCount printed */
    char flagText[4];               /* "No" / "Yes" from flags bit 0x10000 */
    char name[0x20];
    char host[0x20];
    char ping[8];
    int addr;
};
struct User_95C8 {                  /* 0x138 */
    int id;
    int flags;
    char name[0x20];
    char ping[8];                   /* the P tag (names ours, from the tags) */
    int addr;
    int rank;                       /* the R tag (as Rank_95C8's; LobbyMan::getUserInfo reads it as the rank) */
    char stats[0x80];               /* the S tag */
    char extra[0x80];               /* the X tag */
};
struct Rank_95C8 {                  /* 0xA8 */
    int score;
    int rank;                       /* the R tag of a '+snp' entry, 0 for '+rnk' (names ours) */
    char name[0x20];
    char stats[0x80];               /* the S tag */
};
struct Lob_95C8 {
    int mpSession;
    int mpPing;
    unsigned int mEventFlags;
    int mState;
    int mTimeout;
    int mStateTime;
    unsigned int mNextPingTime;
    unsigned int mLastPing;
    int mPingFailures;
    char mSessionKey[0x10];
    char mTags[0x100];
    char mAccount[0x40];
    char mPersona[0x40];
    int mUserFlags;
    int mRoomId;
    int mRoomFlags;
    char mRoomName[0x40];
    struct Sess_95C8 sess;
    struct Slot_95C8 s[8];
    int mPort;
    int mAddress;
    char mDownText[0x100];
    int mSess;
    char mMask[0x40];
    int mExternalAddr;
    int mLocalAddr;
    int mMore;
    int mChannel;
    int mPendingSnapshots;
    int mSlots;
    struct Cb_95C8 cb[5];
};

extern int TagFind_95C8(char *, char *) __asm__("cDirtysock_tag_TagFieldFind");
extern int TagGetNumber_95C8(int, int) __asm__("cDirtysock_tag_TagFieldGetNumber");
extern int TagGetAddr_95C8(int, int) __asm__("cDirtysock_tag_TagFieldGetAddr");
extern int TagGetFlags_95C8(int, int) __asm__("cDirtysock_tag_TagFieldGetFlags");
extern int TagGetTime_95C8(int, int) __asm__("cDirtysock_tag_TagFieldGetTime");
extern int TagGetString_95C8(int, char *, int, char *) __asm__("cDirtysock_tag_TagFieldGetString");
extern int TagGetBinary_95C8(int, void *, int) __asm__("cDirtysock_tag_TagFieldGetBinary");
extern void *lobbyman_alloc_95C8(int) __asm__("lobbyman_alloc");
extern void lobbyman_free_95C8(void *) __asm__("lobbyman_free");
extern int LobbyApi_takeRequest_95C8(void *, struct Rec_95C8 *, int) __asm__("LobbyApi_takeRequest");
extern void LobbyApi_notifyListChanges_95C8(void *) __asm__("LobbyApi_notifyListChanges");
extern int SortList_add_95C8(int, void *) __asm__("SortList_add");
extern void SortList_setValue_95C8(int, int, void *) __asm__("SortList_setValue");
extern void *SortList_getValue_95C8(int, int) __asm__("SortList_getValue");
extern void *SortList_remove_95C8(int, int) __asm__("SortList_remove");
extern int HashTable_takeAny_95C8(int) __asm__("HashTable_takeAny");
extern void HashTable_addString_95C8(int, char *, int) __asm__("HashTable_addString");
extern int HashTable_findString_95C8(int, char *) __asm__("HashTable_findString");
extern int HashTable_removeString_95C8(int, char *) __asm__("HashTable_removeString");
extern void HashTable_addInt_95C8(int, int, int) __asm__("HashTable_addInt");
extern int HashTable_findInt_95C8(int, int) __asm__("HashTable_findInt");
extern void HashTable_removeInt_95C8(int, int) __asm__("HashTable_removeInt");
extern void NetSession_connect_95C8(int, int, int) __asm__("NetSession_connect");
extern int NetSession_disconnect_95C8(int) __asm__("NetSession_disconnect");
extern int NetSession_getStatus_95C8(int, int) __asm__("NetSession_getStatus");
extern int NetSession_send_95C8(int, int, int, char *, int) __asm__("NetSession_send");
extern int NetSession_peek_95C8(int, int *, int *, char **) __asm__("NetSession_peek");
extern void NetSession_recv_95C8(int, int, int, int, int) __asm__("NetSession_recv");
extern unsigned int NetSession_getTick_95C8(int) __asm__("NetSession_getTick");

extern char str_connecting_to_pct_08x_pct_d_95C8[] __asm__("str_connecting_to_pct_08x_pct_d");
extern char D_00495FB0_95C8[] __asm__("D_00495FB0");
extern char D_004A4968_95C8[] __asm__("D_004A4968");
extern char D_004A4970_95C8[] __asm__("D_004A4970");
extern char D_004A4978_95C8[] __asm__("D_004A4978");
extern char D_004A4980_95C8[] __asm__("D_004A4980");
extern char D_004A49A8_95C8[] __asm__("D_004A49A8");
extern char D_004A49B0_95C8[] __asm__("D_004A49B0");
extern char D_004A49B8_95C8[] __asm__("D_004A49B8");
extern char D_004A49C0_95C8[] __asm__("D_004A49C0");
extern char D_004A49C8_95C8[] __asm__("D_004A49C8");
extern char D_004A49D0_95C8[] __asm__("D_004A49D0");
extern char D_004A49D8_95C8[] __asm__("D_004A49D8");
extern char D_004A49E0_95C8[] __asm__("D_004A49E0");
extern char D_004A49E8_95C8[] __asm__("D_004A49E8");
extern char D_004A49F0_95C8[] __asm__("D_004A49F0");
extern char D_004A49F8_95C8[] __asm__("D_004A49F8");
extern char D_004A4A00_95C8[] __asm__("D_004A4A00");
extern char D_004A4A08_95C8[] __asm__("D_004A4A08");
extern char D_004A4A10_95C8[] __asm__("D_004A4A10");
extern char D_004A4A18_95C8[] __asm__("D_004A4A18") __attribute__((aligned(8)));
extern char D_004A4A28_95C8[] __asm__("D_004A4A28");
extern char D_004A4A30_95C8[] __asm__("D_004A4A30");
extern char D_004A4A38_95C8[] __asm__("D_004A4A38");
extern char D_004A4A40_95C8[] __asm__("D_004A4A40");

/**
 * Runs the lobby client: timeouts, pings and every message from the server.
 *
 * Does nothing without a protocol (+0). Unless offline it tracks the inactivity timeout (+0x10; 60 s after each
 * message, a gap over 5000 extends it) and disconnects with 'time' (LobbyApi_dropConnection) when it passes; stops in the 'term'
 * and 'offl' states. Handles ping replies (LobbyApi_handlePings), then reads each message (NetSession_peek): '~png' keep-alives
 * are answered (with the last server ping as TIME), anything else goes to event routine 0 and to the matching request
 * record's routine (LobbyApi_takeRequest). The protocol flow: in 'rdir' the '@dir' reply gives the real server (ADDR, PORT,
 * SESS, MASK; or the DOWN text and flag 0x400) and moves to 'conn' with a server ping (LobbyApi_pingServer); the connection
 * sends 'skey' with "Public Key"; the 'skey' / 'sele' reply stores the session key and enters 'idle' (flag 1,
 * connection routine 3); 'auth' / 'acct' replies store the account name and external address (flag 2); 'sele' stores
 * MORE and SLOTS; 'pers' the persona. Server pushes: "+ses" fills the game session and calls routine 4; "+msg" calls
 * routine 1 with 'chat', 'cast' or 'priv'; "+who", "+rom", "+pop", "+usr", "+rnk" and "+snp" maintain the room, user,
 * rank and snapshot lists (flags 8, 0x20, 0x40, 0x80); 'move' / 'room' replies update the current room. Finally
 * notifies changed lists (LobbyApi_notifyListChanges). LobbyMan's update calls it.
 */
void LobbyApi_update(struct Lob_95C8 *self)
{
    char buf[0x100];
    struct Ev_95C8 ev;
    struct Rec_95C8 rec;
    char pop[0x200];
    int kind;
    int code;
    char *data;
    unsigned int now;
    int len;
    int entryRef;
    int id;

    if (self->mpSession == 0) {
        return;
    }
    now = NetSession_getTick_95C8(self->mpSession);
    if (self->mState != 'offl') {
        int diff = now - self->mStateTime;
        if (self->mStateTime != 0 && diff > 5000) {
            self->mTimeout += diff;
        }
        if ((int)(self->mTimeout - now) < 0) {
            LobbyApi_dropConnection(self, 'time', 0x800);
        }
    }
    self->mStateTime = now;
    if (self->mState == 'term' || self->mState == 'offl') {
        return;
    }
    LobbyApi_handlePings(self);
    while ((len = NetSession_peek_95C8(self->mpSession, &kind, &code, &data)) >= 0) {
        self->mTimeout = now + 60000;
        if (kind == 0x7E706E67) {
            if (self->mLastPing != 0xFFFFFFFF) {
                cDirtysock_tag_TagFieldDupl(buf, 0x100, data);
                cDirtysock_tag_TagFieldSetNumber(buf, 0x100, "TIME", self->mLastPing);
                data = buf;
                len = -1;
            }
            NetSession_send_95C8(self->mpSession, kind, code, data, len);
        } else {
            ev.kind = kind;
            ev.code = code;
            ev.data = data;
            ev.type = 0;
            if (self->cb[0].fn != 0) {
                self->cb[0].fn(self, &ev, self->cb[0].ctx);
            }
            LobbyApi_takeRequest_95C8(self, &rec, kind);
            if (rec.fn != 0) {
                rec.fn(self, &ev, rec.ctx);
            }
            if (self->mState == 'rdir') {
                if (kind == 0x40646972) {
                    int port = NetSession_getStatus_95C8(self->mpSession, 'lprt');
                    self->mLocalAddr = NetSession_getStatus_95C8(self->mpSession, 'ladr');
                    if (TagFind_95C8(data, "DIRECT") == 0) {
                        self->mAddress = TagGetAddr_95C8(TagFind_95C8(data, "ADDR"), 0);
                        self->mPort = TagGetNumber_95C8(TagFind_95C8(data, "PORT"), 0);
                    }
                    self->mSess = TagGetNumber_95C8(TagFind_95C8(data, "SESS"), 0);
                    TagGetString_95C8(TagFind_95C8(data, "MASK"), self->mMask, 0x40, "");
                    NetSession_disconnect_95C8(self->mpSession);
                    if (self->mAddress != 0) {
                        self->mState = 'conn';
                        LobbyApi_pingServer(self);
                        LobbyApi_debugPrintf(self, str_connecting_to_pct_08x_pct_d_95C8, self->mAddress, self->mPort);
                        NetSession_connect_95C8(self->mpSession, self->mAddress, self->mPort);
                        buf[0] = 0;
                        cDirtysock_tag_TagFieldSetAddress(buf, 0x100, "ADDR", self->mLocalAddr);
                        cDirtysock_tag_TagFieldSetNumber(buf, 0x100, "PORT", port);
                        NetSession_send_95C8(self->mpSession, 'addr', 0, buf, -1);
                        break;
                    }
                    TagGetString_95C8(TagFind_95C8(data, "DOWN"), self->mDownText, 0x100, "");
                    self->mEventFlags |= 0x400;
                }
                kind = 0;
            }
            if (kind == -1 && code == -1) {
                buf[0] = 0;
                cDirtysock_tag_TagFieldSetBinary(buf, 0x100, "SKEY", D_00495FB0_95C8, 10);
                NetSession_send_95C8(self->mpSession, 'skey', 0, buf, -1);
                self->mMore = 1;
                self->mState = 'skey';
                kind = 'conn';
                code = 0;
            }
            if (self->mState == 'skey' && (kind == 'skey' || kind == 'sele') && code == 0) {
                if (kind == 'skey') {
                    TagGetBinary_95C8(TagFind_95C8(data, "SKEY"), self->mSessionKey, 0x10);
                }
                self->mEventFlags |= 1;
                self->mState = 'idle';
                kind = 'conn';
                code = 0;
                self->mNextPingTime = now;
                if (self->cb[3].fn != 0) {
                    ev.type = 3;
                    ev.kind = 'conn';
                    ev.code = 0;
                    ev.data = 0;
                    self->cb[3].fn(self, &ev, self->cb[3].ctx);
                }
            }
            if (kind == -1 && code == (int)0xFEFEFEFE && self->mState != 'conn') {
                LobbyApi_dropConnection(self, 0xFEFEFEFE, 0x800);
            }
            if (code == 'auth') {
                LobbyApi_dropConnection(self, 'auth', 2);
            }
            if (kind == 'auth' && code == 0) {
                self->mState = 'auth';
                self->mEventFlags |= 2;
                TagGetString_95C8(TagFind_95C8(data, "NAME"), self->mAccount, 0x40, "");
                self->mExternalAddr = TagGetAddr_95C8(TagFind_95C8(data, "ADDR"), 0);
            }
            if (kind == 'acct' && code == 0) {
                self->mState = 'acct';
                self->mEventFlags |= 2;
            }
            if (kind == 'snap' && --self->mPendingSnapshots == 0 && code == 0) {
                self->mChannel = TagGetNumber_95C8(TagFind_95C8(data, "CHAN"), 0);
            }
            if (kind == 'sele' && code == 0) {
                self->mMore = TagGetNumber_95C8(TagFind_95C8(data, "MORE"), 0);
                self->mSlots = TagGetNumber_95C8(TagFind_95C8(data, "SLOTS"), 0);
            }
            if (kind == 'pers' && code == 0) {
                TagGetString_95C8(TagFind_95C8(data, "PERS"), self->mPersona, 0x40, "");
                self->mNextPingTime = now;
            }
            if (kind == 0x2B736573) {
                memset(&self->sess, 0, sizeof(self->sess));
                TagGetString_95C8(TagFind_95C8(data, "NAME"), self->sess.name, 0x20, "");
                TagGetString_95C8(TagFind_95C8(data, "SELF"), self->sess.self, 0x20, "");
                TagGetString_95C8(TagFind_95C8(data, "HOST"), self->sess.host, 0x20, "");
                TagGetString_95C8(TagFind_95C8(data, "OPPO"), self->sess.oppo, 0x20, "");
                TagGetString_95C8(TagFind_95C8(data, D_004A4968_95C8), self->sess.player1, 0x10, "");
                TagGetString_95C8(TagFind_95C8(data, D_004A4970_95C8), self->sess.player2, 0x10, "");
                TagGetString_95C8(TagFind_95C8(data, D_004A4978_95C8), self->sess.player3, 0x10, "");
                TagGetString_95C8(TagFind_95C8(data, D_004A4980_95C8), self->sess.player4, 0x10, "");
                TagGetString_95C8(TagFind_95C8(data, "AUTH"), self->sess.auth, 0x40, "");
                self->sess.addr = TagGetAddr_95C8(TagFind_95C8(data, "ADDR"), 0);
                self->sess.from = TagGetAddr_95C8(TagFind_95C8(data, "FROM"), 0);
                self->sess.seed = TagGetNumber_95C8(TagFind_95C8(data, "SEED"), 0);
                self->sess.when = TagGetTime_95C8(TagFind_95C8(data, "WHEN"), 0);
                self->mEventFlags |= 0x200;
                if (self->cb[4].fn != 0) {
                    ev.type = 4;
                    ev.kind = 'play';
                    ev.data = data;
                    ev.code = 0;
                    self->cb[4].fn(self, &ev, self->cb[4].ctx);
                }
            }
            if (kind == 0x2B6D7367) {
                struct Cb_95C8 *cb = &self->cb[1];
                if (cb->fn != 0) {
                    ev.type = 1;
                    ev.kind = 'chat';
                    ev.code = 0;
                    ev.data = data;
                    ev.code = TagGetFlags_95C8(TagFind_95C8(data, D_004A49A8_95C8), 0);
                    if (ev.code & 4) {
                        ev.kind = 'cast';
                    }
                    if (ev.code & 0x10000) {
                        ev.kind = 'priv';
                    }
                    cb->fn(self, &ev, cb->ctx);
                }
            }
            if (kind == 0x2B77686F) {
                int room;
                int count;
                TagGetString_95C8(TagFind_95C8(data, D_004A49B0_95C8), self->mPersona, 0x40, "");
                self->mUserFlags = TagGetFlags_95C8(TagFind_95C8(data, D_004A49A8_95C8), 0);
                room = TagGetNumber_95C8(TagFind_95C8(data, D_004A49B8_95C8), 0);
                count = TagGetNumber_95C8(TagFind_95C8(data, D_004A49C0_95C8), 0);
                if (room != self->mRoomId) {
                    self->mRoomId = room;
                    LobbyApi_setRoomPopulation(self, room, count);
                    TagGetString_95C8(TagFind_95C8(data, D_004A49C8_95C8), self->mRoomName, 0x40, "");
                    self->mRoomFlags = TagGetFlags_95C8(TagFind_95C8(data, D_004A49D0_95C8), 0);
                    self->mEventFlags |= 8;
                    if (self->s[1].h != 0) {
                        while ((entryRef = HashTable_takeAny_95C8(self->s[1].h)) != 0) {
                            lobbyman_free_95C8(SortList_remove_95C8(self->s[1].list, entryRef));
                        }
                        self->mEventFlags |= 0x40;
                    }
                }
            }
            if (kind == 0x2B726F6D && self->s[0].h != 0) {
                id = TagGetNumber_95C8(TagFind_95C8(data, D_004A49D8_95C8), -1);
                if (id >= 0) {
                    if (TagFind_95C8(data, D_004A49B0_95C8) != 0) {
                        struct Room_95C8 *roomRecord = lobbyman_alloc_95C8(sizeof(struct Room_95C8));
                        memset(roomRecord, 0, sizeof(struct Room_95C8));
                        roomRecord->id = id;
                        TagGetString_95C8(TagFind_95C8(data, D_004A49B0_95C8), roomRecord->name, 0x20, "");
                        TagGetString_95C8(TagFind_95C8(data, D_004A49E0_95C8), roomRecord->host, 0x20, "");
                        roomRecord->flags = TagGetFlags_95C8(TagFind_95C8(data, D_004A49A8_95C8), -1);
                        roomRecord->addr = TagGetAddr_95C8(TagFind_95C8(data, D_004A49E8_95C8), 0);
                        roomRecord->userCount = TagGetNumber_95C8(TagFind_95C8(data, D_004A49F0_95C8), 0);
                        roomRecord->userLimit = TagGetNumber_95C8(TagFind_95C8(data, D_004A49F8_95C8), 0);
                        sprintf(roomRecord->userCountText, "%d", roomRecord->userCount);
                        strcpy(roomRecord->flagText, (roomRecord->flags & 0x10000) ? D_004A4A00_95C8 : D_004A4A08_95C8);
                        roomRecord->ping[0] = 0;
                        len = TagGetNumber_95C8(TagFind_95C8(data, D_004A4A10_95C8), -1);
                        if (len == 0) {
                            __builtin_memcpy(roomRecord->ping, D_004A4A18_95C8, 4);
                        } else if (len > 0) {
                            sprintf(roomRecord->ping, "~%dms", len);
                        }
                        entryRef = HashTable_findInt_95C8(self->s[0].h, roomRecord->id);
                        if (entryRef != 0) {
                            struct Room_95C8 *old = SortList_getValue_95C8(self->s[0].list, entryRef);
                            if (old != 0 && old->ping[0] >= '0' && old->ping[0] <= '9') {
                                strcpy(roomRecord->ping, old->ping);
                            }
                            lobbyman_free_95C8(old);
                            SortList_setValue_95C8(self->s[0].list, entryRef, roomRecord);
                        } else {
                            HashTable_addInt_95C8(self->s[0].h, roomRecord->id, SortList_add_95C8(self->s[0].list,
                                    roomRecord));
                        }
                    } else {
                        entryRef = HashTable_findInt_95C8(self->s[0].h, id);
                        if (entryRef != 0) {
                            HashTable_removeInt_95C8(self->s[0].h, id);
                            lobbyman_free_95C8(SortList_remove_95C8(self->s[0].list, entryRef));
                            self->mEventFlags |= 0x20;
                        }
                    }
                    self->mEventFlags |= 0x20;
                }
            }
            if (kind == 0x2B706F70 && self->s[0].h != 0) {
                char *popCursor;
                TagGetString_95C8(TagFind_95C8(data, D_004A4A28_95C8), pop, sizeof(pop), "");
                popCursor = pop;
                while (*popCursor != 0) {
                    int count;
                    {
                        unsigned int digitChar;
                        for (id = 0; (digitChar = (unsigned char)*popCursor) - '0' < 10; popCursor++) {
                            id = id * 10 + (digitChar & 0xF);
                        }
                    }
                    if (id == 0) {
                        break;
                    }
                    if (*popCursor != 0) {
                        popCursor++;
                    }
                    {
                        unsigned int digitChar;
                        for (count = 0; (digitChar = (unsigned char)*popCursor) - '0' < 10; popCursor++) {
                            count = count * 10 + (digitChar & 0xF);
                        }
                    }
                    if (*popCursor != 0) {
                        popCursor++;
                    }
                    if (id != self->mRoomId) {
                        LobbyApi_setRoomPopulation(self, id, count);
                    }
                }
            }
            if (kind == 0x2B757372 && self->s[1].h != 0) {
                id = TagGetNumber_95C8(TagFind_95C8(data, D_004A49D8_95C8), -1);
                if (id >= 0) {
                    if (TagFind_95C8(data, D_004A49B0_95C8) != 0) {
                        struct User_95C8 *userRecord = lobbyman_alloc_95C8(sizeof(struct User_95C8));
                        memset(userRecord, 0, sizeof(struct User_95C8));
                        userRecord->id = id;
                        TagGetString_95C8(TagFind_95C8(data, D_004A49B0_95C8), userRecord->name, 0x20, "");
                        userRecord->addr = TagGetAddr_95C8(TagFind_95C8(data, D_004A49E8_95C8), 0);
                        TagGetString_95C8(TagFind_95C8(data, D_004A4A10_95C8), userRecord->ping, 8, "");
                        userRecord->flags = TagGetFlags_95C8(TagFind_95C8(data, D_004A49A8_95C8), 0);
                        TagGetString_95C8(TagFind_95C8(data, D_004A4A30_95C8), userRecord->stats, 0x80, "");
                        userRecord->rank = TagGetNumber_95C8(TagFind_95C8(data, D_004A49C8_95C8), 0);
                        TagGetString_95C8(TagFind_95C8(data, D_004A4A38_95C8), userRecord->extra, 0x80, "");
                        entryRef = HashTable_findInt_95C8(self->s[1].h, userRecord->id);
                        if (entryRef != 0) {
                            struct User_95C8 *old = SortList_getValue_95C8(self->s[1].list, entryRef);
                            __builtin_memcpy(old, userRecord, sizeof(struct User_95C8));
                            SortList_setValue_95C8(self->s[1].list, entryRef, old);
                            lobbyman_free_95C8(userRecord);
                            userRecord = old;
                        } else {
                            HashTable_addInt_95C8(self->s[1].h, userRecord->id, SortList_add_95C8(self->s[1].list,
                                    userRecord));
                        }
                        if (userRecord->flags & 0x200000) {
                            self->mUserFlags = userRecord->flags;
                        }
                    } else {
                        entryRef = HashTable_findInt_95C8(self->s[1].h, id);
                        if (entryRef != 0) {
                            HashTable_removeInt_95C8(self->s[1].h, id);
                            lobbyman_free_95C8(SortList_remove_95C8(self->s[1].list, entryRef));
                        }
                    }
                    LobbyApi_setRoomPopulation(self, self->mRoomId,
                                               TagGetNumber_95C8(TagFind_95C8(data, D_004A49F0_95C8), 0));
                    self->mEventFlags |= 0x40;
                }
            }
            if (kind == 0x2B726E6B && self->s[2].h != 0) {
                if (TagGetNumber_95C8(TagFind_95C8(data, D_004A4A40_95C8), 0) == -2) {
                    while ((entryRef = HashTable_takeAny_95C8(self->s[2].h)) != 0) {
                        lobbyman_free_95C8(SortList_remove_95C8(self->s[2].list, entryRef));
                    }
                } else {
                    struct Rank_95C8 *k = lobbyman_alloc_95C8(sizeof(struct Rank_95C8));
                    k->rank = 0;
                    k->score = TagGetNumber_95C8(TagFind_95C8(data, D_004A49E8_95C8), 0);
                    TagGetString_95C8(TagFind_95C8(data, D_004A49B0_95C8), k->name, 0x20, "");
                    TagGetString_95C8(TagFind_95C8(data, D_004A4A30_95C8), k->stats, 0x80, "");
                    if (k->score >= 0x2000) {
                        k->score = 0x1FFF;
                    }
                    entryRef = HashTable_findString_95C8(self->s[2].h, k->name);
                    if (entryRef == 0 && k->score > 0) {
                        HashTable_addString_95C8(self->s[2].h, k->name, SortList_add_95C8(self->s[2].list, k));
                    } else if (entryRef != 0) {
                        if (k->score > 0) {
                            struct Rank_95C8 *old = SortList_getValue_95C8(self->s[2].list, entryRef);
                            __builtin_memcpy(old, k, sizeof(struct Rank_95C8));
                            SortList_setValue_95C8(self->s[2].list, entryRef, old);
                        } else {
                            lobbyman_free_95C8(SortList_remove_95C8(self->s[2].list, HashTable_removeString_95C8(self->s[2].h,
                                    k->name)));
                        }
                        lobbyman_free_95C8(k);
                    } else {
                        lobbyman_free_95C8(k);
                    }
                }
                self->mEventFlags |= 0x80;
            }
            if (kind == 0x2B736E70 && self->mChannel >= 4 && self->mChannel < 8 && self->s[self->mChannel].h != 0) {
                struct Rank_95C8 *k = lobbyman_alloc_95C8(sizeof(struct Rank_95C8));
                k->rank = TagGetNumber_95C8(TagFind_95C8(data, D_004A49C8_95C8), 0);
                k->score = TagGetNumber_95C8(TagFind_95C8(data, D_004A4A10_95C8), 0);
                TagGetString_95C8(TagFind_95C8(data, D_004A49B0_95C8), k->name, 0x20, "");
                TagGetString_95C8(TagFind_95C8(data, D_004A4A30_95C8), k->stats, 0x80, "");
                if (k->score >= 0x2000) {
                    k->score = 0x1FFF;
                }
                entryRef = HashTable_findString_95C8(self->s[self->mChannel].h, k->name);
                if (entryRef == 0) {
                    int ref = SortList_add_95C8(self->s[self->mChannel].list, k);
                    HashTable_addString_95C8(self->s[self->mChannel].h, k->name, ref);
                } else {
                    struct Rank_95C8 *old = SortList_getValue_95C8(self->s[self->mChannel].list, entryRef);
                    __builtin_memcpy(old, k, sizeof(struct Rank_95C8));
                    SortList_setValue_95C8(self->s[self->mChannel].list, entryRef, old);
                    lobbyman_free_95C8(k);
                }
                self->mEventFlags |= 0x80;
            }
            if ((kind == 'move' || kind == 'room') && code == 0) {
                int ident = TagGetNumber_95C8(TagFind_95C8(data, "LIDENT"), -1);
                if (ident >= 0) {
                    LobbyApi_setRoomPopulation(self, ident, TagGetNumber_95C8(TagFind_95C8(data, "LCOUNT"), 0));
                }
            }
            if (kind == 'move') {
                int room = TagGetNumber_95C8(TagFind_95C8(data, "IDENT"), 0);
                int count = TagGetNumber_95C8(TagFind_95C8(data, "COUNT"), 0);
                if (room != self->mRoomId) {
                    self->mRoomId = room;
                    LobbyApi_setRoomPopulation(self, room, count);
                    TagGetString_95C8(TagFind_95C8(data, "NAME"), self->mRoomName, 0x40, "");
                    self->mRoomFlags = TagGetFlags_95C8(TagFind_95C8(data, "FLAGS"), 0);
                    self->mEventFlags |= 8;
                    if (self->s[1].h != 0) {
                        while ((entryRef = HashTable_takeAny_95C8(self->s[1].h)) != 0) {
                            lobbyman_free_95C8(SortList_remove_95C8(self->s[1].list, entryRef));
                        }
                        self->mEventFlags |= 0x40;
                    }
                }
            }
        }
        NetSession_recv_95C8(self->mpSession, 0, 0, 0, 0);
    }
    LobbyApi_notifyListChanges_95C8(self);
    if (self->mNextPingTime != 0 && self->mNextPingTime <= now) {
        LobbyApi_pingServer(self);
        self->mNextPingTime = now + 30000;
    }
}
#endif

//100%
INCLUDE_ASM("dirtysock/lobbyapi", LobbyApi_parseDecimal);
#ifdef SKIP_ASM
/**
 * Reads an unsigned decimal number from the start of a string.
 *
 * Accumulates the leading digits into *@p out (0 when there are none) and returns the position after them. The tag time
 * parser (cDirtysock_tag_TagFieldGetTime) reads its date fields with it.
 *
 * @param str  the text
 * @param out  receives the number
 * @return the first character after the digits
 */
unsigned char *LobbyApi_parseDecimal(unsigned char *str, int *out) {
    unsigned int chr;

    *out = 0;
    chr = *str;
    if (chr - 0x30 < 10) {
        do {
            str++;
            *out = *out * 10 + (chr & 0xF);
            chr = *str;
        } while (chr - 0x30 < 10);
    }
    return str;
}
#endif

//100%
INCLUDE_ASM("dirtysock/lobbyapi", LobbyApi_secondsToCalendar);
#ifdef SKIP_ASM
struct sTm_3EAEB8 {
    int sec;
    int min;
    int hour;
    int mday;
    int mon;
    int year;
    int wday;
    int yday;
    int isdst;
};

/**
 * Converts seconds since 1970 into calendar fields (UTC) and returns @p tm.
 *
 * Fills seconds, minutes, hours, day of the month (1-based), month (0-based), year since 1900 and day of the year; the
 * weekday is not set and isdst is 0. Leap years follow the Gregorian rules; the month lengths come from LobbyApi_monthDaysTable.
 * Used by the tag time routines (TagFieldSetEpoch and others) and by LobbyApi_calendarToSeconds.
 *
 * @param tm  the 9-word time structure to fill
 * @param seconds  seconds since 1970-01-01 (unsigned)
 * @return @p tm
 */
// Seconds since 1970 -> broken-down time (no wday). LobbyApi_monthDaysTable holds two rows of month
// lengths: row 0 is picked for a 366-day year, row 1 for a 365-day year.
struct sTm_3EAEB8* LobbyApi_secondsToCalendar(struct sTm_3EAEB8* tm, int64_t seconds)
{
    int days;
    int rem;
    int y = 1970;
    int ylen;
    int* ip;
    days = (unsigned int)seconds / 86400;
    rem = (unsigned int)seconds % 86400;
    tm->sec = rem % 60;
    rem /= 60;
    tm->min = rem % 60;
    tm->hour = rem / 60;
    for (;;) {
        ylen = ((y & 3) == 0 && (y % 100 != 0 || y % 400 == 0)) ? 366 : 365;
        if (days < ylen) {
            break;
        }
        {
            int yg = y + days / 366;
            if (yg == y) {
                yg++;
            }
            days -= (yg - y) * 365;
            days += ((y - 1) / 4 - (y - 1) / 100 + (y - 1) / 400);
            days -= ((yg - 1) / 4 - (yg - 1) / 100 + (yg - 1) / 400);
            y = yg;
        }
    }
    tm->year = y - 1900;
    tm->yday = days;
    tm->mon = 0;
    ip = LobbyApi_monthDaysTable + (ylen & 1) * 12;
    while (days >= *ip) {
        days -= *ip;
        ip++;
        tm->mon++;
    }
    tm->mday = days + 1;
    tm->isdst = 0;
    return tm;
}
#endif

//100%
INCLUDE_ASM("dirtysock/lobbyapi", LobbyApi_calendarToSeconds);
#ifdef SKIP_ASM
// From candidtheartist's fork (github.com/candidtheartist/ssx3), via its pull request to this repository.
extern void LobbyApi_secondsToCalendar_B090(int *, ulong) __asm__("LobbyApi_secondsToCalendar");
/**
 * Converts calendar fields back into seconds since 1970 by binary search.
 *
 * Searches 0 to 0xFFFFFFFF with LobbyApi_secondsToCalendar, comparing year, month, day, hour, minute and second in that order. Used
 * by cDirtysock_tag_TagFieldGetTime and two other tag time helpers.
 *
 * @param key  the time fields (as LobbyApi_secondsToCalendar fills them)
 * @return the matching seconds, or 0 when the fields name no exact time
 */
ulong LobbyApi_calendarToSeconds(int *key) {
    int buf[12];
    unsigned int lo = 0;
    unsigned int hi = 0xFFFFFFFF;
    unsigned int mid;
    int diff;
    while (lo <= hi) {
        mid = (lo + hi) >> 1;
        LobbyApi_secondsToCalendar_B090(buf, mid);
        if ((diff = buf[5] - key[5]) != 0 || (diff = buf[4] - key[4]) != 0 ||
            (diff = buf[3] - key[3]) != 0 || (diff = buf[2] - key[2]) != 0 ||
            (diff = buf[1] - key[1]) != 0 || (diff = buf[0] - key[0]) != 0) {
            if (diff > 0) hi = mid - 1;
            else lo = mid + 1;
        } else {
            break;
        }
    }
    if (diff != 0) return 0;
    return mid;
}
#endif

//100%
INCLUDE_ASM("dirtysock/lobbyapi", func_003EB190);
#ifdef SKIP_ASM
/**
 * Returns 0. Nothing in the build references it.
 *
 * @return 0
 */
int func_003EB190(void) {
    return 0;
}
#endif
