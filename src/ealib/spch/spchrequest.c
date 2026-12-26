#include "common.h"
#include "eevarargs.h"
#include "ealib/ealib.h"
#include "ealib/spch.h"
#include "ealib/spchi.h"

// The requests that wait to be spoken: up to 16, of 8 channels.
// Matched in part in candidtheartist's (github.com/candidtheartist/ssx3) fork.

//100%
INCLUDE_ASM("ealib/spch/spchrequest", SPCHI_resetRequests);
#ifdef SKIP_ASM
extern int SPCHI_lastPostTime;           // the time of the last request
extern short SPCHI_lastPostSeq;         // how many it had already

void SPCHI_resetRequests(void) {
    int i, j;
    for (i = 0; i < kSPCH_MAXCHANNELS; i++) {
        SPCHI_requestState.queued[i] = 0;
        SPCHI_requestState.head[i] = -1;
        SPCHI_requestState.latest[i] = -1;
    }
    SPCHI_requestState.newerWaits = 0;
    for (i = 0; i < kSPCH_MAXREQUESTS; i++) {
        SPCHI_requestState.requests[i].active = 0;
        SPCHI_requestState.requests[i].seq = 0;
        SPCHI_requestState.requests[i].time = 0;
        SPCHI_requestState.requests[i].event = 0;
        SPCHI_requestState.requests[i].channel = 0xFF;
        for (j = 19; j >= 0; j--) {
            SPCHI_requestState.requests[i].args.words[j] = 0;
        }
    }
    SPCHI_lastPostTime = 0;
    SPCHI_lastPostSeq = 0;
}
#endif

//100%
INCLUDE_ASM("ealib/spch/spchrequest", SPCHI_allocRequest);
#ifdef SKIP_ASM
// Finds a speech request record for a new request: returns its index or -1. With keepLatest set the channel's latest
// request is never taken.
int SPCHI_allocRequest(unsigned int priority, int channel, int keepLatest) {
    int i;
    int ret = -1;
    int skip = -1;
    unsigned int now;
    int reqChannel;
    unsigned int lifetime;

    for (i = 0; i < kSPCH_MAXREQUESTS; i++) {
        if (SPCHI_requestState.requests[i].active == 0) {
            ret = i;
            goto out;
        }
    }
    if (keepLatest != 0) {
        skip = SPCHI_requestState.latest[channel];
    }
    i = 0;
    now = SPCHI_getClock();
    for (; i < kSPCH_MAXREQUESTS; i++) {
        if (SPCHI_requestState.requests[i].continuation == 0
            && (lifetime = SPCHI_requestState.requests[i].event->lifetime) != 0 &&
            lifetime < now - SPCHI_requestState.requests[i].time && skip != i) {
            SPCHI_freeRequest(i);
            ret = i;
            goto out;
        }
    }
    for (i = 0; i < kSPCH_MAXREQUESTS; i++) {
        if (SPCHI_requestState.requests[i].continuation == 0) {
            reqChannel = SPCHI_requestState.requests[i].channel;
            if (priority >= SPCHI_requestState.requests[i].event->priority && reqChannel == channel && i != skip) {
                SPCHI_requestState.requests[i].active = 0;
                SPCHI_requestState.queued[reqChannel]--;
                ret = i;
                break;
            }
        }
    }
out:
    return ret;
}
#endif

INCLUDE_ASM("ealib/spch/spchrequest", SPCHI_queueRequest);

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/spch/spchrequest", SPCH_postRequest);
#ifdef SKIP_ASM
// Posts a speech request: copies the packed key speechKey (SPCH_makeKey) and n further int arguments into a 20-word
// buffer and hands it to SPCHI_queueRequest, the request queue.
void SPCH_postRequest(int speechKey, int n, ...) {
    SPCHARGS args;
    int *cursor;
    va_list ap;
    va_start(ap, n);
    args.words[0] = speechKey;
    if (n > 0) {
        cursor = &args.words[1];
        do {
            *cursor++ = va_arg(ap, int);
        } while (--n != 0);
    }
    va_end(ap);
    SPCHI_queueRequest(&args);
}
#endif

//100%
INCLUDE_ASM("ealib/spch/spchrequest", SPCHI_pickRequest);
#ifdef SKIP_ASM
// FAKEMATCH: `*&` read of the request's key (k = *&...args.key) forms its address first; plain form 97.60%.

static __inline__ int findBankSlot(SPCHKEY *key, SPCHBANKSLOT **pres) {
    int found = 0;
    int i = 0;
    do {
        SPCHBANKHDR *q = SPCHI_bankSlots[i].data;
        if (q != 0 && q->subId == key->subId && q->bankId == key->bankId) {
            *pres = &SPCHI_bankSlots[i];
            found = 1;
            goto done;
        }
        i++;
    } while (i < 8);
done:
    return found;
}

// Picks the queued speech request to play next on a channel: returns its record index or -1.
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
    for (i = 0; i < kSPCH_MAXREQUESTS; i++) {
        if (SPCHI_requestState.requests[i].active == 0) continue;
        if (SPCHI_requestState.requests[i].channel != channel) continue;
        if (SPCHI_requestState.requests[i].continuation != 0) continue;
        expired = 0;
        blocked = 0;
        inList = 1;
        reqHeader = SPCHI_requestState.requests[i].event;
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
        age = now - SPCHI_requestState.requests[i].time;
        if (reqHeader->lifetime != 0 && reqHeader->lifetime < age) {
            expired = 1;
        }
        if (SPCHI_channelModes[channel] == 1 && (reqHeader->flags & kSPCHEVENT_HELD)) {
            SPCHKEY k;
            SPCHBANKSLOT *res;
            int belowMin = 0;
            k = *&SPCHI_requestState.requests[i].args.key; // read through its address: retail forms it first
            if (findBankSlot(&k, &res) && reqHeader->priority < res->data->minPriority) {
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
            bestH = SPCHI_requestState.requests[best].seq;
        } else if (reqHeader->priority == maxPri &&
                   (age < bestAge || (age == bestAge && bestH < SPCHI_requestState.requests[i].seq))) {
            best = i;
            bestAge = age;
            bestH = SPCHI_requestState.requests[best].seq;
        }
    }
    return best;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/spch/spchrequest", SPCHI_pickNextRequest);
#ifdef SKIP_ASM
// Picks the next speech request for a channel, preferring the follow-ups the channel's current line allows.
int SPCHI_pickNextRequest(int channel) {
    SPCHIDLIST list;
    int ok = 0;
    SPCHEVENT *bankEntry;
    unsigned char *followList;
    int reqIndex;

    list.count = 0;
    list.ids = 0;
    if (SPCHI_channelLines[channel].line.entryId != 0xFFFF) {
        bankEntry = SPCHI_findBankEntry(&SPCHI_channelLines[channel].line);
        if (bankEntry != 0) {
            int hasList = 0;
            if (bankEntry->flags >> 4 & 1) {
                followList = (unsigned char *)bankEntry + (((bankEntry->variantCount * 2 + 3) & 0xFFFFFFFC) + 0xC) +
                             ((SPCH_TAG_COUNT(bankEntry->counts) * 3 + 3) & ~3) +
                             ((SPCH_CONSTRAINT_COUNT(bankEntry->counts) * 3 + 3) & ~3);
                hasList = 1;
                if (bankEntry->flags >> 3 & 1) {
                    followList += (bankEntry->variantCount * 2 + 7) & 0xFFFFFFFC;
                }
                list.count = ((SPCHFOLLOWLIST *)followList)->count;
                list.ids = ((SPCHFOLLOWLIST *)followList)->ids;
            }
            ok = hasList;
        }
    }
    if (ok) {
        reqIndex = SPCHI_pickRequest(&list, channel);
    } else {
        reqIndex = SPCHI_pickRequest(0, channel);
    }
    if (ok && reqIndex < 0) {
        reqIndex = SPCHI_pickRequest(0, channel);
    }
    return reqIndex;
}
#endif

//100%
INCLUDE_ASM("ealib/spch/spchrequest", SPCH_cancelAllRequests);
#ifdef SKIP_ASM
// Cancels every queued speech request: frees the records in use, resets each channel's count and its two request
// words, and the channel lines (SPCHI_resetChannelLines).
void SPCH_cancelAllRequests(void) {
    int i;
    for (i = 0; i < kSPCH_MAXREQUESTS; i++) {
        if (SPCHI_requestState.requests[i].active != 0) {
            SPCHI_requestState.requests[i].active = 0;
            SPCHI_requestState.queued[SPCHI_requestState.requests[i].channel]--;
        }
    }
    for (i = 0; i < kSPCH_MAXCHANNELS; i++) {
        SPCHI_requestState.latest[i] = -1;
        SPCHI_requestState.head[i] = -1;
        if (SPCHI_requestState.queued[i] != 0) {
            SPCHI_requestState.queued[i] = 0;
        }
    }
    SPCHI_resetChannelLines();
}
#endif

//100%
INCLUDE_ASM("ealib/spch/spchrequest", SPCHI_freeRequest);
#ifdef SKIP_ASM
// Frees speech request reqIndex and the continuation records chained after it.
void SPCHI_freeRequest(unsigned int reqIndex) {
    int channel;
    int j = -1;
    if (reqIndex < kSPCH_MAXREQUESTS && SPCHI_requestState.requests[reqIndex].continuation == 0) {
        channel = SPCHI_requestState.requests[reqIndex].channel;
        SPCHI_requestState.requests[reqIndex].active = 0;
        if (reqIndex == SPCHI_requestState.latest[channel]) {
            SPCHI_requestState.latest[channel] = j;
        }
        if (reqIndex == SPCHI_requestState.head[channel]) {
            SPCHI_requestState.head[channel] = j;
        }
        j = SPCHI_requestState.requests[reqIndex].next;
        while (j != -1) {
            if ((unsigned int)j >= kSPCH_MAXREQUESTS) {
                break;
            }
            if (SPCHI_requestState.requests[j].continuation != 0 && SPCHI_requestState.requests[j].active != 0) {
                if (j == SPCHI_requestState.head[channel]) {
                    SPCHI_requestState.head[channel] = -1;
                }
                SPCHI_requestState.requests[j].active = 0;
                j = SPCHI_requestState.requests[j].next;
            } else {
                j = -1;
            }
        }
        if (SPCHI_requestState.requests[reqIndex].continuation == 0) {
            SPCHI_requestState.queued[channel]--;
        }
        if (SPCHI_requestState.queued[channel] < 0) {
            SPCHI_requestState.queued[channel] = 0;
        }
    }
}
#endif

//100%
INCLUDE_ASM("ealib/spch/spchrequest", SPCHI_pruneChannelQueue);
#ifdef SKIP_ASM
// Prunes a channel's queue before speech request idx plays.
void SPCHI_pruneChannelQueue(int idx) {
    int i;
    unsigned int otherTime;
    unsigned short otherSeq;
    int channel;
    unsigned int reqTime;
    unsigned short reqSeq;
    reqTime = SPCHI_requestState.requests[idx].time;
    channel = SPCHI_requestState.requests[idx].channel;
    reqSeq = SPCHI_requestState.requests[idx].seq;
    SPCHI_requestState.newerWaits = 0;
    for (i = 0; i < kSPCH_MAXREQUESTS; i++) {
        if (i == idx) {
            continue;
        }
        if (SPCHI_requestState.requests[i].active == 0 || SPCHI_requestState.requests[i].channel != channel ||
            SPCHI_requestState.requests[i].continuation != 0) {
            continue;
        }
        otherTime = SPCHI_requestState.requests[i].time;
        otherSeq = SPCHI_requestState.requests[i].seq;
        if (otherTime < reqTime || (otherTime == reqTime && otherSeq < reqSeq)) {
            if (((SPCHI_requestState.requests[i].event->flags >> 2) & 1) == 0) {
                SPCHI_freeRequest(i);
            }
        } else if (SPCHI_requestState.requests[i].event->mode == 100
                       && SPCHI_requestState.requests[i].channel == channel) {
            SPCHI_requestState.newerWaits = 1;
        }
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/spch/spchrequest", SPCH_startNextRequest);
#ifdef SKIP_ASM
// Starts the next queued speech on channel channel; returns the build result (0 when nothing started).
int SPCH_startNextRequest(int channel) {
    int result = 0;
    int done = 0;
    int idx, approved, chainIdx;
    SPCHKEY key;
    if (SPCHI_requestState.queued[channel] != 0) {
        do {
            idx = SPCHI_pickNextRequest(channel);
            if (idx < 0) goto out;
            key = *(SPCHKEY *)SPCHI_requestState.requests[idx].args.words;
            approved = 1;
            if (SPCHI_hooks.approve != 0) {
                approved = SPCHI_hooks.approve(&key);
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
            chainIdx = SPCHI_requestState.requests[chainIdx].next;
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
// Packs a speech key: bankId in byte 3, subId in byte 2 and entryId in the low halfword (the bank entry id).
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
// Returns the number of speech requests queued on a channel (SPCHI_requestState [channel]).
int SPCH_getQueuedCount(int channel) {
    return SPCHI_requestState.queued[channel];
}
#endif

//100%
INCLUDE_ASM("ealib/spch/spchrequest", SPCH_updateChannel);
#ifdef SKIP_ASM
// Updates speech channel channel: when its play list still has lines (SPCHI_hasPlayList) or a new request starts
// (SPCH_startNextRequest), plays the list (SPCHI_playList).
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
// Plays channel x's latest speech request at once: when both of its request words are valid, the play list is reset
// (SPCHI_resetPlayList), filled from the latest request (SPCHI_buildRequest), the request freed, and the list played
// (SPCHI_playList) when it was filled.
void SPCH_playLatestRequest(int channel) {
    if (SPCHI_inUpdateFlag == 0) {
        unsigned int headReq = SPCHI_requestState.head[channel];
        unsigned int latestReq = SPCHI_requestState.latest[channel];
        int ok;
        SPCHI_inUpdateFlag = 1;
        ok = 1;
        if (headReq >= kSPCH_MAXREQUESTS) ok = 0;
        if (latestReq >= kSPCH_MAXREQUESTS) ok = 0;
        if (ok) {
            int built;
            SPCHI_resetPlayList();
            built = SPCHI_buildRequest(latestReq);
            SPCHI_freeRequest(latestReq);
            if (built != 0) {
                SPCHI_playList(channel);
            }
        }
    }
    SPCHI_inUpdateFlag = 0;
}
#endif

//100%
INCLUDE_ASM("ealib/spch/spchrequest", SPCH_setChannelMode);
#ifdef SKIP_ASM
// Sets a speech channel's mode (SPCHI_channelModes [channel]); mode 1 makes SPCHI_pickRequest enforce the bank's
// priority threshold for flagged requests.
void SPCH_setChannelMode(int mode, int channel) {
    SPCHI_channelModes[channel] = mode;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/spch/spchrequest", SPCH_startNextRequestChannel0);
#ifdef SKIP_ASM
// Starts the next queued speech on channel 0 (SPCH_startNextRequest(0)) and discards the result.
void SPCH_startNextRequestChannel0(void) {
    SPCH_startNextRequest(0);
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/spch/spchrequest", SPCH_updateChannel0);
#ifdef SKIP_ASM
// Updates speech channel 0 (the body of SPCH_updateChannel for channel 0, without a result).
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
