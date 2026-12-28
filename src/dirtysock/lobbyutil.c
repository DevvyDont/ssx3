#include "common.h"
#include "dirtysock/dirtymem.h"
#include "dirtysock/lobbyutil.h"
#include "libc.h"
#include "sce/libcdvd.h"
#include "sce/libscf.h"

// Helpers of DirtySock's lobby and buddy clients (dirtysock/lobbyutil.h). The first two functions were matched in
// peak3project's fork (github.com/peak3project/ssx3).

//100%
INCLUDE_ASM("dirtysock/lobbyutil", LobbyUtil_getCurrentTime);
#ifdef SKIP_ASM
// The PS2 doesn't say.
unsigned int LobbyUtil_getCurrentTime(void) {
    return 0;
}
#endif

//100%
INCLUDE_ASM("dirtysock/lobbyutil", LobbyUtil_getTimeZoneOffset);
#ifdef SKIP_ASM
// FAKEMATCH: `*&c.bits = 0` clears the 8-byte clock through its address; plain form 73.79%.
// Byte-identical and behaves like the plain form; landed marked under the 2026-11-14 ruling (portable,
// behaviour-preserving steering only); replace it when an honest spelling matches.
// PORT: 64-bit `long` (8 bytes on EE, 4 on Windows); use int64_t/uint64_t off-PS2.
#define BCD(x) (((x) >> 4) * 10 + ((x) & 0xF))
#define CLOCK_SECONDS(clock) \
    (BCD((clock).day) * 86400 + BCD((clock).hour) * 3600 + BCD((clock).minute) * 60 + BCD((clock).second))

// Local time minus GMT in seconds: what the console makes of the same moment, 2 January 2001, in each of the two.
int LobbyUtil_getTimeZoneOffset(void) {
    union {
        sceCdCLOCK clock;
        long bits;                  // the 8 bytes at once, to clear them
    } c;
    int gmtSecs;
    int localSecs;

    if (LobbyUtil_timeZoneOffset == -1) {
        *&c.bits = 0;
        c.clock.day = 2;
        c.clock.month = 1;
        c.clock.year = 1;
        sceScfGetGMTfromRTC(&c.clock);
        gmtSecs = CLOCK_SECONDS(c.clock);
        *&c.bits = 0;
        c.clock.day = 2;
        c.clock.month = 1;
        c.clock.year = 1;
        sceScfGetLocalTimefromRTC(&c.clock);
        localSecs = CLOCK_SECONDS(c.clock);
        LobbyUtil_timeZoneOffset = localSecs - gmtSecs;
    }
    return LobbyUtil_timeZoneOffset;
}

#endif

//100%
INCLUDE_ASM("dirtysock/lobbyutil", LobbyUtil_mergeSort);
#ifdef SKIP_ASM
#define SORT_LOCAL_ITEMS 512
#define SORT_LOCAL_ITEM_SIZE 1024

// A natural merge sort: it works on pointers to the items and moves these once, at the end.
void LobbyUtil_mergeSort(void* context, void* items, int n, int size, LobbySortT compare) {
    int localRuns[SORT_LOCAL_ITEMS];
    char** order[2];
    char* localOrder0[SORT_LOCAL_ITEMS];
    char* localOrder1[SORT_LOCAL_ITEMS];
    char localItem[SORT_LOCAL_ITEM_SIZE];
    char* base = items;
    int* runs;
    char* heldItem;
    char** from;
    char* cur;
    char* end;
    int* out;               // the merged runs' lengths, written over runs
    int* in;
    char** to;
    int leftLen;
    int rightLen;
    char** left;
    char** leftEnd;
    char** right;
    char** rightEnd;
    int i;
    int j;
    int k;
    int pass;

    if (n < 2) {
        return;
    }
    if (n < SORT_LOCAL_ITEMS) {
        runs = localRuns;
        order[0] = localOrder0;
        order[1] = localOrder1;
    } else {
        runs = lobbyman_alloc(n * sizeof(int));
        order[0] = lobbyman_alloc(n * sizeof(char *));
        order[1] = lobbyman_alloc(n * sizeof(char *));
    }
    if (size <= SORT_LOCAL_ITEM_SIZE) {
        heldItem = localItem;
    } else {
        heldItem = lobbyman_alloc(size);
    }

    // The lengths of the runs that are in order already.
    from = order[0];
    cur = base + size;
    *from = base;
    end = base + n * size;
    out = runs;
    *out = 1;
    while (cur != end) {
        if (compare(context, *from, cur) <= 0) {
            (*out)++;
        } else {
            *++out = 1;
        }
        *++from = cur;
        cur += size;
    }
    out++;
    out[0] = 0;
    out[1] = 0;

    // Merges them in pairs, from one order into the other, until there is one.
    pass = 0;
    while (runs[1] != 0) {
        from = order[pass & 1];
        to = order[(pass & 1) ^ 1];
        out = runs;
        in = runs;
        for (;;) {
            leftLen = *in++;
            rightLen = *in++;
            left = from;
            right = from + leftLen;
            leftEnd = right;
            rightEnd = right + rightLen;
            if (leftLen == 0) {
                break;
            }
            for (;;) {
                if (left == leftEnd) {
                    if (right == rightEnd) {
                        break;
                    }
                    *to++ = *right++;
                } else if (right == rightEnd) {
                    *to++ = *left++;
                } else if (compare(context, *left, *right) <= 0) {
                    *to++ = *left++;
                } else {
                    *to++ = *right++;
                }
            }
            *out++ = leftLen + rightLen;
            from = rightEnd;
        }
        pass++;
        *out++ = 0;
        *out = 0;
    }

    // Moves the items round each cycle of the permutation, with one of them held.
    if (pass != 0) {
        from = order[pass & 1];
        for (i = 0; i < n; i++) {
            if (from[i]) {
                memcopy(heldItem, from[i], size);
                k = i;
                while ((j = (from[k] - base) / size) != i) {
                    memcopy(from[k], from[j], size);
                    from[k] = 0;
                    k = j;
                }
                memcopy(from[k], heldItem, size);
                from[k] = 0;
            }
        }
    }

    if (runs != localRuns) {
        lobbyman_free(runs);
        lobbyman_free(order[0]);
        lobbyman_free(order[1]);
    }
    if (heldItem != localItem) {
        lobbyman_free(heldItem);
    }
}
#endif
