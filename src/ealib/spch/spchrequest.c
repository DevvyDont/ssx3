#include "common.h"
#include "eevarargs.h"
#include "ealib/ealib.h"
#include "ealib/spch.h"

/* A speech key (SPCH_makeKey packs one): a bank entry's id and the ids of the bank it belongs to. */
typedef struct SPCHKEY {
    unsigned short entryId;         /* 0x0 the entry's id (its first halfword) */
    unsigned char subId;            /* 0x2 the bank's sub id (SPCHBANKHDR::subId) */
    unsigned char bankId;           /* 0x3 the bank's id (SPCHBANKHDR::bankId) */
} SPCHKEY;

/* A speech bank's fixed header (SPCHI_registerBank registers banks). entryCount halfword entry offsets follow it (entry i
   lies entryOffsets[i] * 4 bytes from the bank), padded to 4 bytes, then usageCount usage bytes (SPCHI_resetBankUsage). */
typedef struct SPCHBANKHDR {
    unsigned short magic;           /* 0x00 3075 (0xC03): SPCHI_registerBank registers only such data */
    unsigned char pad02[6];
    unsigned char bankId;           /* 0x08 SPCHI_getBankIds; a key's byte 3 */
    unsigned char subId;            /* 0x09 SPCHI_getBankIds; a key's byte 2 */
    unsigned char pad0A[6];
    unsigned short entryCount;      /* 0x10 the entry offsets' count */
    unsigned char usageCount;       /* 0x12 the usage bytes' count */
    unsigned char pad13;
    unsigned short value14;         /* 0x14 SPCHI_getBankLengthLimit returns it (its meaning is not known) */
    unsigned short minPriority;     /* 0x16 SPCHI_pickRequest: in channel mode 1 a request below it is held back */
    unsigned short entryOffsets[1]; /* 0x18 */
} SPCHBANKHDR;

/* One of the 8 bank slots SPCHI_bankSlots (SPCHI_registerBank fills them, SPCHI_clearBanks clears them). */
typedef struct SPCHBANKSLOT {
    unsigned char *data;            /* the bank (SPCHBANKHDR first), 0 when the slot is free */
    unsigned int key;               /* the key (channel) it was registered under */
} SPCHBANKSLOT;

/* An id list {count, ids} (SPCHI_clearIdList clears one; SPCHI_pickRequest / SPCHI_isInIdList search one). */
typedef struct SPCHIDLIST {
    int count;
    unsigned short *ids;
} SPCHIDLIST;

/* A bank entry: one speech event (the bank's entry offsets lead to it). variantCount halfword variant offsets follow
   the header (variant i lies variantOffsets[i] * 4 bytes from the entry), padded to 4 bytes; then tagCount 3-byte tag
   entries {tag id, argument index, type} and constraintCount 3-byte constraints, each list padded to 4 bytes. With
   flag 0x8 a further halfword table follows (SPCHI_pickNextRequest), and with flag 0x10 the follow-up list {count,
       ids}. */
typedef struct SPCHEVENT {
    unsigned short id;              /* 0x0 a key's entryId */
    unsigned short lifetime;        /* 0x2 ticks a queued request lives (0: no limit) */
    unsigned short priority;        /* 0x4 */
    unsigned char variantCount;     /* 0x6 */
    unsigned char counts;           /* 0x7 SPCH_TAG_COUNT / SPCH_CONSTRAINT_COUNT */
    signed char maxRepeat;          /* 0x8 plays in a row allowed (SPCHI_canRepeatEntry; 0 or less: no limit) */
    signed char mode;               /* 0x9 100: a newer request flags the channel's queue (SPCHI_pruneChannelQueue) */
    unsigned char flags;            /* 0xA 0x1 held below the bank's minimum, 0x4 never pruned, 0x8 / 0x10 above */
    unsigned char pad0B;
    unsigned short variantOffsets[1]; /* 0xC */
} SPCHEVENT;

/* SPCHEVENT::counts holds the tag count in its low nibble and the constraint count in its high one (signed). */
#define SPCH_TAG_COUNT(counts) ((counts) & 0xF)
#define SPCH_CONSTRAINT_COUNT(counts) ((signed char)(counts) >> 4)
/* A bank entry's follow-up list (flag 0x10): the ids that may follow it (SPCHI_pickNextRequest). */
typedef struct SPCHFOLLOWLIST {
    unsigned char count;
    unsigned char pad01;
    unsigned short ids[1];
} SPCHFOLLOWLIST;

/* A request's 20 argument words, as SPCH_postRequest posts them: word 0 is the request's key, words 1 to 19 its
   arguments (the tags' argument indices pick them). */
typedef union SPCHARGS {
    SPCHKEY key;
    int words[20];
} SPCHARGS;

/* A queued speech request, one of 16 in the request state SPCHI_requestState (from +0x64). A request can chain continuation
   records (next), which carry continuation != 0. */
typedef struct SPCHREQUEST {
    unsigned int time;              /* 0x00 the tick it was queued */
    unsigned short seq;             /* 0x04 its sequence number */
    unsigned char active;           /* 0x06 */
    unsigned char channel;          /* 0x07 */
    short continuation;             /* 0x08 */
    short next;                     /* 0x0A the next chained record, -1 for none */
    SPCHEVENT *event;               /* 0x0C the bank entry it plays */
    SPCHARGS args;                  /* 0x10 */
} SPCHREQUEST;

/* The request state SPCHI_requestState (SPCHI_resetRequests resets it). */
typedef struct SPCHREQSTATE {
    int queued[8];                  /* 0x000 the chain heads queued per channel */
    int head[8];                    /* 0x020 per channel: a request index, -1 for none (SPCH_playLatestRequest) */
    int latest[8];                  /* 0x040 per channel: the latest request's index, -1 for none */
    int newerFlagged;               /* 0x060 SPCHI_pruneChannelQueue: a newer mode-100 request waits on the channel */
    SPCHREQUEST requests[16];       /* 0x064 */
} SPCHREQSTATE;

/* A speech channel's current line, SPCHI_channelLines [8] (SPCHI_resetChannelLines resets it: entry id 0xFFFF, count 0). */
typedef struct SPCHCHANNEL {
    SPCHKEY line;                   /* 0x0 the line playing (entryId 0xFFFF: none) */
    int repeatCount;                /* 0x4 how many times in a row it played (SPCHI_playList; SPCHI_canRepeatEntry limits it) */
} SPCHCHANNEL;

#ifdef SKIP_ASM
struct E_69A8 { unsigned short h; int w; };

extern struct E_69A8 SPCHI_channelLines_69A8[] __asm__("SPCHI_channelLines");
void SPCHI_resetChannelLines(void);
extern SPCHBANKSLOT SPCHI_bankSlots_7110[] __asm__("SPCHI_bankSlots");
static __inline__ unsigned short *lookup_7110(unsigned char *base, unsigned short id) {
    unsigned short n = *(unsigned short *)(base + 0x10);
    int j;
    for (j = 0; j < n; j++) {
        unsigned short *r = (unsigned short *)(base + ((unsigned short *)(base + 0x18))[j] * 4);
        if (*r == id) {
            return r;
        }
    }
    return 0;
}

unsigned short *SPCHI_findBankEntry(SPCHKEY *eventKey);
#endif

//100%
INCLUDE_ASM("ealib/spch/spchrequest", SPCHI_resetRequests);
#ifdef SKIP_ASM
struct R_71D8 { int time; short h; char c; unsigned char d; int pad8; int fc; int arr[20]; };
struct G_71D8 { int z[8]; int a[8]; int b[8]; int n; struct R_71D8 r[16]; };
extern struct G_71D8 SPCHI_requestState_71D8 __asm__("SPCHI_requestState");
extern int D_004A4840;
extern short D_004A4844;

/**
 * Resets the speech driver's request state (SPCHI_requestState): the 8 channel words (0, -1, -1), the count, and 16 request
 * records (cleared, +0x7 = 0xFF, 20 data words zeroed); D_004A4840 and D_004A4844 are cleared too.
 */
void SPCHI_resetRequests(void) {
    int i, j;
    for (i = 0; i < 8; i++) {
        SPCHI_requestState_71D8.z[i] = 0;
        SPCHI_requestState_71D8.a[i] = -1;
        SPCHI_requestState_71D8.b[i] = -1;
    }
    SPCHI_requestState_71D8.n = 0;
    for (i = 0; i < 16; i++) {
        SPCHI_requestState_71D8.r[i].c = 0;
        SPCHI_requestState_71D8.r[i].h = 0;
        SPCHI_requestState_71D8.r[i].time = 0;
        SPCHI_requestState_71D8.r[i].fc = 0;
        SPCHI_requestState_71D8.r[i].d = 0xFF;
        for (j = 19; j >= 0; j--) {
            SPCHI_requestState_71D8.r[i].arr[j] = 0;
        }
    }
    D_004A4840 = 0;
    D_004A4844 = 0;
}
#endif

//100%
INCLUDE_ASM("ealib/spch/spchrequest", SPCHI_allocRequest);
#ifdef SKIP_ASM
struct H_72A0 { unsigned short h0; unsigned short lifetime; unsigned short priority; };   /* names ours, from use */
struct R_72A0 {
    unsigned int time;
    short h;
    unsigned char c;
    unsigned char d;
    short isContinuation;
    struct H_72A0 *p;
    int arr[20];
};
struct G_72A0 { int z[8]; int a[8]; int b[8]; int n; struct R_72A0 r[16]; };
extern struct G_72A0 SPCHI_requestState_72A0 __asm__("SPCHI_requestState");

/**
 * Finds a speech request record (SPCHI_requestState, 16 of 0x60 bytes from +0x64) for a new request: returns its index or -1.
 *
 * Takes a free record first. Otherwise it evicts (SPCHI_freeRequest) a chain-head record whose lifetime (header +0x2, when
 * not 0) has passed, then any chain-head record on channel @p channel whose priority (header +0x4) is not above
 * @p priority, which is freed in place. With @p keepLatest set the channel's latest request (+0x40 [channel]) is never taken.
 *
 * @param priority  the new request's priority
 * @param channel  the channel
 * @param keepLatest  nonzero to keep the channel's latest request
 * @return the record index, or -1
 */
int SPCHI_allocRequest(unsigned int priority, int channel, int keepLatest) {
    int i;
    int ret = -1;
    int skip = -1;
    unsigned int now;
    int reqChannel;
    unsigned int lifetime;

    for (i = 0; i < 16; i++) {
        if (SPCHI_requestState_72A0.r[i].c == 0) {
            ret = i;
            goto out;
        }
    }
    if (keepLatest != 0) {
        skip = SPCHI_requestState_72A0.b[channel];
    }
    i = 0;
    now = SPCHI_getClock();
    for (; i < 16; i++) {
        if (SPCHI_requestState_72A0.r[i].isContinuation == 0 && (lifetime = SPCHI_requestState_72A0.r[i].p->lifetime) != 0 &&
            lifetime < now - SPCHI_requestState_72A0.r[i].time && skip != i) {
            SPCHI_freeRequest(i);
            ret = i;
            goto out;
        }
    }
    for (i = 0; i < 16; i++) {
        if (SPCHI_requestState_72A0.r[i].isContinuation == 0) {
            reqChannel = SPCHI_requestState_72A0.r[i].d;
            if (priority >= SPCHI_requestState_72A0.r[i].p->priority && reqChannel == channel && i != skip) {
                SPCHI_requestState_72A0.r[i].c = 0;
                SPCHI_requestState_72A0.z[reqChannel]--;
                ret = i;
                break;
            }
        }
    }
out:
    return ret;
}
#endif

INCLUDE_ASM("ealib/spch/spchrequest", func_003D7418);

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/spch/spchrequest", SPCH_postRequest);
#ifdef SKIP_ASM
/**
 * Posts a speech request: copies the packed key @p speechKey (SPCH_makeKey) and @p n further int arguments into a 20-word
 * buffer and hands it to func_003D7418, the request queue. SPCH_initDriver installs it as SPCH_postRequestHook, the game's speech
 * post function.
 *
 * @param speechKey  the packed speech key
 * @param n  the number of extra arguments
 */
void SPCH_postRequest(int speechKey, int n, ...) {
    int buf[20];
    int *cursor;
    va_list ap;
    va_start(ap, n);
    buf[0] = speechKey;
    if (n > 0) {
        cursor = &buf[1];
        do {
            *cursor++ = va_arg(ap, int);
        } while (--n != 0);
    }
    va_end(ap);
    func_003D7418((unsigned char *)buf);
}
#endif

//100%
INCLUDE_ASM("ealib/spch/spchrequest", SPCHI_pickRequest);
#ifdef SKIP_ASM
// FAKEMATCH: `*&` read of the request's key (k = *&...args.key) forms its address first; plain form 97.60%.
// Byte-identical and behaves like the plain form; landed marked under the 2026-11-14 ruling (portable,
// behaviour-preserving steering only); replace it when an honest spelling matches.
// PORT: PS2-only inline asm; needs a C fallback off-PS2.
extern SPCHREQSTATE SPCHI_requestState_7760 __asm__("SPCHI_requestState");
extern SPCHBANKSLOT SPCHI_bankSlots_7760[] __asm__("SPCHI_bankSlots");
extern int SPCHI_channelModes_7760[] __asm__("SPCHI_channelModes");
extern int SPCHI_clockOffset;
int SPCHI_getClock(void);
void SPCHI_freeRequest(unsigned int);

static __inline__ int find_7760(SPCHKEY *key, SPCHBANKSLOT **pres) {
    int found = 0;
    int i = 0;
    do {
        unsigned char *q = SPCHI_bankSlots_7760[i].data;
        if (q != 0 && q[9] == key->subId && q[8] == key->bankId) {
            *pres = &SPCHI_bankSlots_7760[i];
            found = 1;
            goto done;
        }
        i++;
    } while (i < 8);
done:
    return found;
}

/**
 * Picks the queued speech request to play next on a channel: returns its record index or -1.
 *
 * Looks at the chain-head records (+0x6C == 0) in use on @p channel. Expired ones (age past the header's lifetime +0x2,
 * age measured from SPCHI_getClock + SPCHI_clockOffset) are dropped with SPCHI_freeRequest. With @p list only ids (header +0x0) in
 * it count. When the channel's mode (SPCHI_channelModes) is 1, a request with header flag 1 (+0xA) is skipped while its
 * priority is below its bank's threshold (+0x16). The best has the highest priority (+0x4), then the smallest age, then
 * the highest sequence number (+0x68).
 *
 * @param list  the allowed ids {count, ids}, or 0 for any
 * @param channel  the channel
 * @return the record index, or -1
 */
int SPCHI_pickRequest(SPCHIDLIST *list, int channel) {
    int best = -1;
    unsigned int bestAge = 0xFFFFFFFF;
    int maxPri = 0;
    unsigned short bestH = 0;
    unsigned int now;
    int i, j;
    SPCHEVENT *reqHeader;
    int expired, inList, blocked;
    unsigned int age;

    now = SPCHI_getClock() + SPCHI_clockOffset;
    for (i = 0; i < 16; i++) {
        if (SPCHI_requestState_7760.requests[i].active == 0) continue;
        if (SPCHI_requestState_7760.requests[i].channel != channel) continue;
        if (SPCHI_requestState_7760.requests[i].continuation != 0) continue;
        expired = 0;
        blocked = 0;
        inList = 1;
        reqHeader = SPCHI_requestState_7760.requests[i].event;
        if (list != 0) {
            unsigned short id = reqHeader->id;
            int idFound = 0;
            for (j = 0; j < list->count; j++) {
                if (list->ids[j] == id) {
                    idFound = 1;
                    break;
                }
            }
            inList = idFound;
        }
        age = now - SPCHI_requestState_7760.requests[i].time;
        if (reqHeader->lifetime != 0 && reqHeader->lifetime < age) {
            expired = 1;
        }
        if (SPCHI_channelModes_7760[channel] == 1 && (reqHeader->flags & 1)) {
            SPCHKEY k;
            SPCHBANKSLOT *res;
            int belowMin = 0;
            k = *&SPCHI_requestState_7760.requests[i].args.key; /* read through its address: retail forms it first */
            if (find_7760(&k, &res) && reqHeader->priority < ((SPCHBANKHDR *)res->data)->minPriority) {
                belowMin = 1;
            }
            blocked = belowMin;
        }
        if (expired) {
            SPCHI_freeRequest(i);
            continue;
        }
        if (!inList) continue;
        if (blocked) continue;
        if (maxPri < reqHeader->priority) {
            best = i;
            bestAge = age;
            maxPri = reqHeader->priority;
            bestH = SPCHI_requestState_7760.requests[best].seq;
        } else if (reqHeader->priority == maxPri &&
                   (age < bestAge || (age == bestAge && bestH < SPCHI_requestState_7760.requests[i].seq))) {
            best = i;
            bestAge = age;
            bestH = SPCHI_requestState_7760.requests[best].seq;
        }
    }
    return best;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/spch/spchrequest", SPCHI_pickNextRequest);
#ifdef SKIP_ASM
extern SPCHCHANNEL SPCHI_channelLines_7A50[] __asm__("SPCHI_channelLines");

/**
 * Picks the next speech request for a channel, preferring the follow-ups the channel's current line allows.
 *
 * When the channel's current line (SPCHI_channelLines [@p idx]) is set and its bank entry (SPCHI_findBankEntry) has flag 0x10 at
 * +0xA, the entry carries a follow-up id list (after its tables) and SPCHI_pickRequest is asked with that list first; with
 * no list, or when the list gives nothing, any request is taken.
 *
 * @param idx  the channel
 * @return the record index, or -1
 */
int SPCHI_pickNextRequest(int idx) {
    SPCHIDLIST list;
    int ok = 0;
    unsigned char *entryData;
    SPCHEVENT *bankEntry;
    unsigned char *followList;
    int reqIndex;

    list.count = 0;
    list.ids = 0;
    if (SPCHI_channelLines_7A50[idx].line.entryId != 0xFFFF) {
        entryData = (unsigned char *)SPCHI_findBankEntry(&SPCHI_channelLines_7A50[idx].line);
        bankEntry = (SPCHEVENT *)entryData;
        if (bankEntry != 0) {
            int hasList = 0;
            if (entryData[0xA] >> 4 & 1) {
                followList = entryData + (((bankEntry->variantCount * 2 + 3) & 0xFFFFFFFC) + 0xC) +
                             ((SPCH_TAG_COUNT(bankEntry->counts) * 3 + 3) & ~3) +
                             ((SPCH_CONSTRAINT_COUNT(bankEntry->counts) * 3 + 3) & ~3);
                hasList = 1;
                if (entryData[0xA] >> 3 & 1) {
                    followList += (bankEntry->variantCount * 2 + 7) & 0xFFFFFFFC;
                }
                list.count = ((SPCHFOLLOWLIST *)followList)->count;
                list.ids = ((SPCHFOLLOWLIST *)followList)->ids;
            }
            ok = hasList;
        }
    }
    if (ok) {
        reqIndex = SPCHI_pickRequest(&list, idx);
    } else {
        reqIndex = SPCHI_pickRequest(0, idx);
    }
    if (ok && reqIndex < 0) {
        reqIndex = SPCHI_pickRequest(0, idx);
    }
    return reqIndex;
}
#endif

//100%
INCLUDE_ASM("ealib/spch/spchrequest", SPCH_cancelAllRequests);
#ifdef SKIP_ASM
struct R_7B98 { unsigned int f0; unsigned short h; unsigned char c; unsigned char d; short s8; short next; void *p; int arr[20]; };
struct G_7B98 { int z[8]; int a[8]; int b[8]; int n; struct R_7B98 r[16]; };
extern struct G_7B98 SPCHI_requestState_7B98 __asm__("SPCHI_requestState");

/**
 * Cancels every queued speech request: frees the records in use, resets each channel's count (+0x0) and its two request
 * words (+0x20 and +0x40, -1), and the channel lines (SPCHI_resetChannelLines).
 */
void SPCH_cancelAllRequests(void) {
    int i;
    for (i = 0; i < 16; i++) {
        if (SPCHI_requestState_7B98.r[i].c != 0) {
            SPCHI_requestState_7B98.r[i].c = 0;
            SPCHI_requestState_7B98.z[SPCHI_requestState_7B98.r[i].d]--;
        }
    }
    for (i = 0; i < 8; i++) {
        SPCHI_requestState_7B98.b[i] = -1;
        SPCHI_requestState_7B98.a[i] = -1;
        if (SPCHI_requestState_7B98.z[i] != 0) {
            SPCHI_requestState_7B98.z[i] = 0;
        }
    }
    SPCHI_resetChannelLines();
}
#endif

//100%
INCLUDE_ASM("ealib/spch/spchrequest", SPCHI_freeRequest);
#ifdef SKIP_ASM
// From candidtheartist's fork (github.com/candidtheartist/ssx3), via its pull request to this repository.
struct R_7C38 {
    unsigned int time;
    unsigned short h;
    unsigned char c;
    unsigned char d;
    short isContinuation;
    short next;
    void *p;
    int arr[20];
};
struct G_7C38 { int z[8]; int a[8]; int b[8]; int n; struct R_7C38 r[16]; };
extern struct G_7C38 SPCHI_requestState_7C38 __asm__("SPCHI_requestState");

/**
 * Frees speech request @p reqIndex and the continuation records chained after it (+0x6E links, +0x6C set).
 *
 * Only a chain head (+0x6C == 0) below 16 is freed. The channel's request words (+0x20 and +0x40) pointing at it, or
 * the first at a continuation, become -1, and the channel's count drops by one (not below 0).
 *
 * @param reqIndex  the record index
 */
void SPCHI_freeRequest(unsigned int reqIndex) {
    int channel;
    int j = -1;
    if (reqIndex < 16 && SPCHI_requestState_7C38.r[reqIndex].isContinuation == 0) {
        channel = SPCHI_requestState_7C38.r[reqIndex].d;
        SPCHI_requestState_7C38.r[reqIndex].c = 0;
        if (reqIndex == SPCHI_requestState_7C38.b[channel]) {
            SPCHI_requestState_7C38.b[channel] = j;
        }
        if (reqIndex == SPCHI_requestState_7C38.a[channel]) {
            SPCHI_requestState_7C38.a[channel] = j;
        }
        j = SPCHI_requestState_7C38.r[reqIndex].next;
        while (j != -1) {
            if ((unsigned int)j >= 16) {
                break;
            }
            if (SPCHI_requestState_7C38.r[j].isContinuation != 0 && SPCHI_requestState_7C38.r[j].c != 0) {
                if (j == SPCHI_requestState_7C38.a[channel]) {
                    SPCHI_requestState_7C38.a[channel] = -1;
                }
                SPCHI_requestState_7C38.r[j].c = 0;
                j = SPCHI_requestState_7C38.r[j].next;
            } else {
                j = -1;
            }
        }
        if (SPCHI_requestState_7C38.r[reqIndex].isContinuation == 0) {
            SPCHI_requestState_7C38.z[channel]--;
        }
        if (SPCHI_requestState_7C38.z[channel] < 0) {
            SPCHI_requestState_7C38.z[channel] = 0;
        }
    }
}
#endif

//100%
INCLUDE_ASM("ealib/spch/spchrequest", SPCHI_pruneChannelQueue);
#ifdef SKIP_ASM
// From candidtheartist's fork (github.com/candidtheartist/ssx3), via its pull request to this repository.
struct P_7D58 { char pad[9]; signed char b9; unsigned char ba; };
struct R_7D58 {
    unsigned int time;
    unsigned short h;
    unsigned char c;
    unsigned char d;
    short isContinuation;
    short next;
    struct P_7D58 *p;
    int arr[20];
};
struct G_7D58 { int z[8]; int a[8]; int b[8]; int n; struct R_7D58 r[16]; };
extern struct G_7D58 SPCHI_requestState_7D58 __asm__("SPCHI_requestState");

/**
 * Prunes a channel's queue before speech request @p idx plays.
 *
 * Clears the flag SPCHI_requestState +0x60, then looks at the other chain-head requests on the same channel. Older ones
 * (earlier time +0x64, or the same time and a lower sequence number) are dropped (SPCHI_freeRequest) unless their header
 * has flag 4 (+0xA); a newer one whose header +0x9 is 100 sets the flag.
 *
 * @param idx  the record about to play
 */
void SPCHI_pruneChannelQueue(int idx) {
    int i;
    unsigned int otherTime;
    unsigned short otherSeq;
    int channel;
    unsigned int reqTime;
    unsigned short reqSeq;
    reqTime = SPCHI_requestState_7D58.r[idx].time;
    channel = SPCHI_requestState_7D58.r[idx].d;
    reqSeq = SPCHI_requestState_7D58.r[idx].h;
    SPCHI_requestState_7D58.n = 0;
    for (i = 0; i < 16; i++) {
        if (i == idx) {
            continue;
        }
        if (SPCHI_requestState_7D58.r[i].c == 0 || SPCHI_requestState_7D58.r[i].d != channel ||
            SPCHI_requestState_7D58.r[i].isContinuation != 0) {
            continue;
        }
        otherTime = SPCHI_requestState_7D58.r[i].time;
        otherSeq = SPCHI_requestState_7D58.r[i].h;
        if (otherTime < reqTime || (otherTime == reqTime && otherSeq < reqSeq)) {
            if (((SPCHI_requestState_7D58.r[i].p->ba >> 2) & 1) == 0) {
                SPCHI_freeRequest(i);
            }
        } else if (SPCHI_requestState_7D58.r[i].p->b9 == 100 && SPCHI_requestState_7D58.r[i].d == channel) {
            SPCHI_requestState_7D58.n = 1;
        }
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/spch/spchrequest", SPCH_startNextRequest);
#ifdef SKIP_ASM
struct K_7EC8 { unsigned char b[4]; };
struct R_7EC8 { unsigned int f0; unsigned short h; unsigned char c; unsigned char d; short s8; short next; void *p; int arr[20]; };
struct G_7EC8 { int z[8]; int a[8]; int b[8]; int n; struct R_7EC8 r[16]; };
extern struct G_7EC8 SPCHI_requestState_7EC8 __asm__("SPCHI_requestState");
struct S_7EC8 { int a; int b; int c; int (*fn)(struct K_7EC8 *); };
extern struct S_7EC8 SPCHI_hooks_7EC8 __asm__("SPCHI_hooks");

/**
 * Starts the next queued speech on channel @p channel; returns the build result (0 when nothing started).
 *
 * Does nothing when the channel has no requests. Requests are picked with SPCHI_pickNextRequest and offered to the approve hook
 * (SPCHI_hooks +0xC, given the packed key); a refused one is dropped and the next tried. The chosen request prunes the
 * queue (SPCHI_pruneChannelQueue), the play list is reset (SPCHI_resetPlayList) and SPCHI_buildRequest adds the request and its chained
 * continuations until one fails. The request is then freed.
 *
 * @param channel  the channel
 * @return the last SPCHI_buildRequest result, 0 when none
 */
int SPCH_startNextRequest(int channel) {
    int result = 0;
    int done = 0;
    int idx, approved, chainIdx;
    struct K_7EC8 k;
    if (SPCHI_requestState_7EC8.z[channel] != 0) {
        do {
            idx = SPCHI_pickNextRequest(channel);
            if (idx < 0) goto out;
            k = *(struct K_7EC8 *)SPCHI_requestState_7EC8.r[idx].arr;
            approved = 1;
            if (SPCHI_hooks_7EC8.fn != 0) {
                approved = SPCHI_hooks_7EC8.fn(&k);
            }
            if (approved == 1) {
                done = 1;
            } else {
                SPCHI_freeRequest(idx);
            }
        } while (done == 0);
        SPCHI_pruneChannelQueue(idx);
        chainIdx = idx;
        SPCHI_resetPlayList();
        do {
            result = SPCHI_buildRequest(chainIdx);
            chainIdx = SPCHI_requestState_7EC8.r[chainIdx].next;
        } while (chainIdx != -1 && result != 0);
        SPCHI_freeRequest(idx);
    }
out:
    return result;
}
#endif

//100%
INCLUDE_ASM("ealib/spch/spchrequest", SPCH_makeKey);
#ifdef SKIP_ASM
/**
 * Packs a speech key: @p bankId in byte 3, @p subId in byte 2 and @p entryId in the low halfword (the bank entry id). The two
 * bytes are matched against a bank's +0x8 and +0x9 ids (SPCHI_findBankEntry).
 *
 * @param bankId  the bank id
 * @param subId  the sub id
 * @param entryId  the entry id
 * @return the packed key
 */
int SPCH_makeKey(int bankId, int subId, int entryId) {
    SPCHKEY packed;
    packed.bankId = bankId;
    packed.subId = subId;
    packed.entryId = entryId;
    return *(int *)&packed;
}
#endif

//100%
INCLUDE_ASM("ealib/spch/spchrequest", SPCH_getQueuedCount);
#ifdef SKIP_ASM
/**
 * Returns the number of speech requests queued on a channel (SPCHI_requestState [@p channel]).
 *
 * @param channel  the channel
 * @return the count
 */
int SPCH_getQueuedCount(int channel) {
    return SPCHI_requestState[channel];
}
#endif

//100%
INCLUDE_ASM("ealib/spch/spchrequest", SPCH_updateChannel);
#ifdef SKIP_ASM
/**
 * Updates speech channel @p channel: when its play list still has lines (SPCHI_hasPlayList) or a new request starts
 * (SPCH_startNextRequest), plays the list (SPCHI_playList). Guarded against re-entry by SPCHI_inUpdateFlag.
 *
 * @param channel  the channel
 * @return SPCHI_playList's result, 0 when nothing played or re-entered
 */
int SPCH_updateChannel(int channel) {
    int result = 0;
    if (SPCHI_inUpdateFlag == 0) {
        SPCHI_inUpdateFlag = 1;
        if (SPCHI_hasPlayList(channel) != 0 || SPCH_startNextRequest(channel) != 0) {
            result = SPCHI_playList(channel);
        }
    }
    SPCHI_inUpdateFlag = 0;
    return result;
}
#endif

//100%
INCLUDE_ASM("ealib/spch/spchrequest", SPCH_playLatestRequest);
#ifdef SKIP_ASM
struct G_80B0 { int z[8]; unsigned int a[8]; unsigned int b[8]; };
extern struct G_80B0 SPCHI_requestState_80B0 __asm__("SPCHI_requestState");

/**
 * Plays channel @p x's latest speech request at once: when both of its request words (+0x20, +0x40) are valid, the play
 * list is reset (SPCHI_resetPlayList), filled from the latest request (SPCHI_buildRequest), the request freed, and the list played
 * (SPCHI_playList) when it was filled. Guarded against re-entry by SPCHI_inUpdateFlag.
 *
 * @param x  the channel
 */
void SPCH_playLatestRequest(int x) {
    if (SPCHI_inUpdateFlag == 0) {
        unsigned int headReq = SPCHI_requestState_80B0.a[x];
        unsigned int latestReq = SPCHI_requestState_80B0.b[x];
        int ok;
        SPCHI_inUpdateFlag = 1;
        ok = 1;
        if (headReq >= 16) ok = 0;
        if (latestReq >= 16) ok = 0;
        if (ok) {
            int built;
            SPCHI_resetPlayList();
            built = SPCHI_buildRequest(latestReq);
            SPCHI_freeRequest(latestReq);
            if (built != 0) {
                SPCHI_playList(x);
            }
        }
    }
    SPCHI_inUpdateFlag = 0;
}
#endif

//100%
INCLUDE_ASM("ealib/spch/spchrequest", SPCH_setChannelMode);
#ifdef SKIP_ASM
/**
 * Sets a speech channel's mode (SPCHI_channelModes [@p channel]); mode 1 makes SPCHI_pickRequest enforce the bank's priority threshold
 * for flagged requests.
 *
 * @param mode  the mode
 * @param channel  the channel
 */
void SPCH_setChannelMode(int mode, int channel) {
    SPCHI_channelModes[channel] = mode;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/spch/spchrequest", SPCH_startNextRequestChannel0);
#ifdef SKIP_ASM
/**
 * Starts the next queued speech on channel 0 (SPCH_startNextRequest(0)) and discards the result.
 */
void SPCH_startNextRequestChannel0(void) {
    SPCH_startNextRequest(0);
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/spch/spchrequest", SPCH_updateChannel0);
#ifdef SKIP_ASM
/**
 * Updates speech channel 0 (the body of SPCH_updateChannel for channel 0, without a result).
 */
void SPCH_updateChannel0(void) {
    if (SPCHI_inUpdateFlag == 0) {
        SPCHI_inUpdateFlag = 1;
        if (SPCHI_hasPlayList(0) != 0) {
            SPCHI_playList(0);
        } else if (SPCH_startNextRequest(0) != 0) {
            SPCHI_playList(0);
        }
    }
    SPCHI_inUpdateFlag = 0;
}
#endif
