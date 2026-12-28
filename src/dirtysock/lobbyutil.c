#include "common.h"
#include "dirtysock/sortlist.h"
#include "dirtysock/tags.h"
#include "ealib/lobbyapi.h"

/* A sorted list's node: one word, the item's value while in use and the free-list link while free. Nodes come in
   chunks (SortList_grow): a chunk's first word links the chunks and a -1 word ends it. */
typedef union SortListNodeT {
    union SortListNodeT *pNext;
    int value;
} SortListNodeT;

typedef int (*SortListFilterT)(int context, int param, int value);

typedef int (*SortListSortT)(int context, int param, int lhs, int rhs);

/* A sorted list: 68 bytes (SortList_create). Items that pass the filter come first in pItems, sorted (SortList_update). */
typedef struct SortListT {
    int growCount;                  /* 0x00 nodes per grow (with growPercent, averaged with it) */
    int growPercent;                /* 0x04 when positive, a grow adds items * 100 / growPercent nodes */
    int resort;                     /* 0x08 nonzero: filter and sort again (SortList_update) */
    int changed;                    /* 0x0C */
    int freeCount;                  /* 0x10 */
    int passCount;                  /* 0x14 the items that pass the filter */
    int itemCount;                  /* 0x18 */
    int filterParam;                /* 0x1C */
    int filterContext;              /* 0x20 */
    SortListFilterT filterFn;       /* 0x24 */
    int sortParam;                  /* 0x28 */
    int sortContext;                /* 0x2C */
    SortListSortT sortFn;           /* 0x30 */
    int user;                       /* 0x34 a word for the owner (SortList_setUserWord) */
    SortListNodeT *pFree;           /* 0x38 */
    SortListNodeT *pChunks;         /* 0x3C */
    SortListNodeT **pItems;         /* 0x40 */
} SortListT;

#ifdef SKIP_ASM
extern int* lobbyman_alloc(int);
extern void lobbyman_free(void*);
#endif

//100%
INCLUDE_ASM("dirtysock/lobbyutil", LobbyUtil_getCurrentTime);
#ifdef SKIP_ASM
/**
 * Returns 0.
 *
 * cDirtysock_tag_TagFieldGetTime and cDirtysock_tag_TagFieldSetEpoch call it.
 *
 * @return 0
 */
// From peak3project's fork (github.com/peak3project/ssx3).
int LobbyUtil_getCurrentTime(void) {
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
// From peak3project's fork (github.com/peak3project/ssx3).
/* The Sony SDK's real-time clock record (libcdvd.h), BCD fields. */
typedef struct sceCdCLOCK {
    unsigned char stat;
    unsigned char second;
    unsigned char minute;
    unsigned char hour;
    unsigned char pad;
    unsigned char day;
    unsigned char month;
    unsigned char year;
} sceCdCLOCK;
extern int LobbyUtil_timeZoneOffset;
extern void sceScfGetGMTfromRTC(void*);
extern void sceScfGetLocalTimefromRTC(void*);
#define BCD(x) (((x) >> 4) * 10 + ((x) & 0xF))
/**
 * Returns, computed once, the difference in seconds between two clock conversions of the same date.
 *
 * On the first call (LobbyUtil_timeZoneOffset is -1) it fills an 8-byte clock record (BCD seconds, minutes, hours, day 2, month 1,
 * year 1), converts it with sceScfGetGMTfromRTC and with sceScfGetLocalTimefromRTC, turns each result into seconds (day * 86400 + hours *
 * 3600 + minutes * 60 + seconds) and caches the second minus the first in LobbyUtil_timeZoneOffset (in effect a time-zone offset). No
 * retail code calls it.
 *
 * @return the cached difference in seconds
 */
int LobbyUtil_getTimeZoneOffset(void) {
    union {
        sceCdCLOCK clock;
        long bits;                  /* the 8 bytes at once, to clear them */
    } c;
    int firstSecs;
    int secondSecs;
    if (LobbyUtil_timeZoneOffset == -1) {
        *&c.bits = 0;
        c.clock.day = 2;
        c.clock.month = 1;
        c.clock.year = 1;
        sceScfGetGMTfromRTC(&c.clock);
        firstSecs = BCD(c.clock.day) * 86400 + BCD(c.clock.hour) * 3600 + BCD(c.clock.minute) * 60 +
                    BCD(c.clock.second);
        *&c.bits = 0;
        c.clock.day = 2;
        c.clock.month = 1;
        c.clock.year = 1;
        sceScfGetLocalTimefromRTC(&c.clock);
        secondSecs = BCD(c.clock.day) * 86400 + BCD(c.clock.hour) * 3600 + BCD(c.clock.minute) * 60 +
                     BCD(c.clock.second);
        LobbyUtil_timeZoneOffset = secondSecs - firstSecs;
    }
    return LobbyUtil_timeZoneOffset;
}

#endif

//100%
INCLUDE_ASM("dirtysock/lobbyutil", LobbyUtil_mergeSort);
#ifdef SKIP_ASM
/* memcpy with its own return type: this unit's declaration returns void, which changes the code. */
extern void *sortMemcpy(void *, const void *, int) __asm__("func_0041605C");
#define SORT_LOCAL_ITEMS 512
#define SORT_LOCAL_ITEM_SIZE 1024
/**
 * Sorts an array of items: a natural merge sort over pointers, then the items are moved into place.
 *
 * First pass: the lengths of the runs that are in order already. Then pairs of runs are merged from one of two pointer
 * arrays into the other until one run is left; equal items keep their order. At the end each cycle of the permutation
 * is walked once with one item held in a buffer. Up to 511 items of 1024 bytes work on the stack, more allocate their
 * arrays. SortList_update calls it.
 *
 * @param list      passed to the compare function
 * @param items     the array (of SortListNodeT pointers here; the size decides)
 * @param n         the number of items
 * @param size      the size of an item in bytes
 * @param compare   compares two items by address: above 0 when the first goes behind the second
 */
void LobbyUtil_mergeSort(struct SortListT *list, union SortListNodeT **items, int n, int size,
                         int (*compare)(struct SortListT *, union SortListNodeT **, union SortListNodeT **)) {
    int localRuns[SORT_LOCAL_ITEMS];
    char **order[2];
    char *localOrder0[SORT_LOCAL_ITEMS];
    char *localOrder1[SORT_LOCAL_ITEMS];
    char localItem[SORT_LOCAL_ITEM_SIZE];
    char *base = (char *)items;
    int *runs;
    char *heldItem;
    char **from;
    char *cur;
    char *end;
    int *out;               /* the merged runs' lengths, written over runs */
    int *in;
    char **to;
    int leftLen;
    int rightLen;
    char **left;
    char **leftEnd;
    char **right;
    char **rightEnd;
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
        runs = (int *)lobbyman_alloc(n * sizeof(int));
        order[0] = (char **)lobbyman_alloc(n * sizeof(char *));
        order[1] = (char **)lobbyman_alloc(n * sizeof(char *));
    }
    if (size <= SORT_LOCAL_ITEM_SIZE) {
        heldItem = localItem;
    } else {
        heldItem = (char *)lobbyman_alloc(size);
    }

    from = order[0];
    cur = base + size;
    *from = base;
    end = base + n * size;
    out = runs;
    *out = 1;
    while (cur != end) {
        if (compare(list, (union SortListNodeT **)*from, (union SortListNodeT **)cur) <= 0) {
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
                } else if (compare(list, (union SortListNodeT **)*left, (union SortListNodeT **)*right) <= 0) {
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

    if (pass != 0) {
        from = order[pass & 1];
        for (i = 0; i < n; i++) {
            if (from[i]) {
                sortMemcpy(heldItem, from[i], size);
                k = i;
                while ((j = (from[k] - base) / size) != i) {
                    sortMemcpy(from[k], from[j], size);
                    from[k] = 0;
                    k = j;
                }
                sortMemcpy(from[k], heldItem, size);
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
