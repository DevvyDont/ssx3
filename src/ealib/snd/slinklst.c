#include "common.h"
#include "ealib/sballoc.h"
#include "ealib/sst.h"
#include "ealib/snd.h"

// Matched in part in peak3project's (github.com/peak3project/ssx3) and candidtheartist's
// (github.com/candidtheartist/ssx3) forks.

//100%
INCLUDE_ASM("ealib/snd/slinklst", SNDLINKI_init);
#ifdef SKIP_ASM
// Empties a linked list: clears its head, tail and count.
void SNDLINKI_init(SNDLINKLIST* list) {
    list->phead = 0;
    list->ptail = 0;
    list->items = 0;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/slinklst", SNDLINKI_push);
#ifdef SKIP_ASM
// Inserts a node at the head of a linked list.
void SNDLINKI_push(SNDLINKLIST* list, SNDLINKNODE* node) {
    SNDLINKNODE *link = (SNDLINKNODE *)node;
    SNDLINKNODE *head;

    link->pnext = list->phead;
    link->pprev = 0;
    head = list->phead;
    if (head != 0) {
        head->pprev = link;
    } else {
        list->ptail = link;
    }
    list->phead = link;
    list->items = list->items + 1;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/slinklst", SNDLINKI_pushtail);
#ifdef SKIP_ASM
// Appends a node at the tail of a linked list ({head, tail, count}; nodes {next, prev}), growing the count.
void SNDLINKI_pushtail(SNDLINKLIST* list, SNDLINKNODE* node) {
    SNDLINKNODE *temp_2;

    node->pnext = 0;
    node->pprev = list->ptail;
    temp_2 = list->ptail;
    if (temp_2 != 0) {
        temp_2->pnext = node;
    } else {
        list->phead = node;
    }
    list->ptail = node;
    list->items = list->items + 1;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/slinklst", SNDLINKI_pop);
#ifdef SKIP_ASM
// Removes the head node of a linked list and returns it.
SNDLINKNODE *SNDLINKI_pop(SNDLINKLIST* list) {
    SNDLINKNODE* temp_2;
    SNDLINKNODE *temp_3;

    temp_3 = list->phead;
    if (temp_3 != 0) {
        temp_2 = temp_3->pnext;
        list->phead = temp_2;
        if (temp_2 == 0) {
            list->ptail = 0;
        } else {
            temp_2->pprev = 0;
        }
        list->items = list->items - 1;
    }
    return temp_3;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/slinklst", SNDLINKI_remove);
#ifdef SKIP_ASM
// Unlinks a node from anywhere in a linked list, fixing the head, tail and both neighbours, and drops the count.
void SNDLINKI_remove(SNDLINKLIST* list, SNDLINKNODE* node) {
    SNDLINKNODE *prev;
    SNDLINKNODE *next;

    if (node == list->phead) {
        list->phead = node->pnext;
    }
    if (node == list->ptail) {
        list->ptail = node->pprev;
    }
    prev = node->pprev;
    if (prev != 0) {
        prev->pnext = node->pnext;
    }
    next = node->pnext;
    if (next != 0) {
        next->pprev = node->pprev;
    }
    list->items = list->items - 1;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/slinklst", SNDI_multiply64);
#ifdef SKIP_ASM
extern ulong umuldi3(ulong, ulong) __asm__("__muldi3");

// Multiplies two unsigned 32-bit values into a 64-bit result (low word, high word).
struct SNDINT64 SNDI_multiply64(unsigned int lhs, unsigned int rhs) {
    ulong al = lhs & 0xFFFF;
    ulong bl = rhs & 0xFFFF;
    ulong ah = (lhs >> 16) & 0xFFFF;
    ulong bh = (rhs >> 16) & 0xFFFF;
    ulong ll, lh, hl, hh, mid;
    struct SNDINT64 product;
    struct SNDINT64 result;
    ll = umuldi3(al, bl);
    lh = umuldi3(al, bh);
    hl = umuldi3(ah, bl);
    hh = umuldi3(ah, bh);
    mid = (ll >> 16) + (lh & 0xFFFF) + (hl & 0xFFFF);
    product.lo = ll + (lh << 16) + (hl << 16);
    product.hi = (lh >> 16) + (hl >> 16) + hh + (mid >> 16);
    result = product;
    return result;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/slinklst", SNDI_divide64);
#ifdef SKIP_ASM
// 64-bit by 32-bit unsigned shift-subtract divide; the dividend arrives as a by-value {lo, hi} pair.
// Divides a 64-bit unsigned value by a 32-bit one (shift and subtract) and returns the 32-bit quotient.
unsigned int SNDI_divide64(struct SNDINT64 x, unsigned int divisor) {
    unsigned int lo, hi, quotient;
    int i;
    lo = x.lo;
    hi = x.hi;
    quotient = 0;
    for (i = 31; i >= 0; i--) {
        hi <<= 1;
        hi += lo >> 31;
        quotient <<= 1;
        lo <<= 1;
        if (hi >= divisor) {
            hi -= divisor;
            quotient++;
        }
    }
    return quotient;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/slinklst", SNDBANKI_alloc);
#ifdef SKIP_ASM
// Returns the first free bank slot: the index of the first unused 16-byte entry of the bank table.
int SNDBANKI_alloc(void) {
    int i;
    for (i = 0; i < sndgs.sso.set.maxbanks; i++) {
        if ((sndgs.banklist[i].phdr) == 0) {
            return i;
        }
    }
    return -9;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/slinklst", SNDBANKI_getppatch);
#ifdef SKIP_ASM
// Returns a bank's patch by number.
TAGGEDPATCH *SNDBANKI_getppatch(BANKVER5* bank, int patchNum) {
    int patchOffset;

    if (patchNum >= bank->numpatches) {
        return 0;
    }
    patchOffset = (int)bank->patch[patchNum];
    if (patchOffset == 0) {
        return 0;
    }
    // ORIGINAL-PTR: a bank file blob: each patch table entry holds the patch's byte offset from the entry itself
    return (TAGGEDPATCH *)((char *)&bank->patch[patchNum] + patchOffset);
}
#endif
