#include "common.h"
#include "ealib/sballoc.h"
#include "ealib/sst.h"
#include "ealib/snd.h"

#ifdef SKIP_ASM
extern void SNDLINKI_push(SNDLINKLIST*, void *);
#endif

//100%
INCLUDE_ASM("ealib/snd/slinklst", SNDLINKI_init);
#ifdef SKIP_ASM
/**
 * Empties a linked list: clears its head (+0x00), tail (+0x04) and count (+0x08). Called by SNDSTRMI_create.
 *
 * @param list  the list
 */
void SNDLINKI_init(SNDLINKLIST* list) {
    list->phead = 0;
    list->ptail = 0;
    list->items = 0;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/slinklst", SNDLINKI_push);
#ifdef SKIP_ASM
/**
 * Inserts a node at the head of a linked list.
 *
 * Lists are {head, tail, count}, nodes {next, prev}; the old head's prev (or the tail of an empty list) becomes the
 * node and the count grows. Called by SNDSTRMI_create, SNDSTRMI_removerequest and SNDSTRM_purge.
 *
 * @param list  the list
 * @param node  the node
 */
void SNDLINKI_push(SNDLINKLIST* list, void *node) {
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
    list->items = (int) (list->items + 1);
}
#endif

//100%
INCLUDE_ASM("ealib/snd/slinklst", SNDLINKI_pushtail);
#ifdef SKIP_ASM
/**
 * Appends a node at the tail of a linked list ({head, tail, count}; nodes {next, prev}), growing the count.
 *
 * Called by SNDSTRMI_queue.
 *
 * @param list  the list
 * @param node  the node
 */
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
    list->items = (int) (list->items + 1);
}
#endif

//100%
INCLUDE_ASM("ealib/snd/slinklst", SNDLINKI_pop);
#ifdef SKIP_ASM
/**
 * Removes the head node of a linked list and returns it.
 *
 * The new head's prev is cleared (or the tail, when the list empties) and the count drops. Called by SNDSTRMI_queue and
 * SNDSTRM_purge.
 *
 * @param list  the list
 * @return the node, or 0 when the list is empty
 */
void *SNDLINKI_pop(SNDLINKLIST* list) {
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
        list->items = (int) (list->items - 1);
    }
    return temp_3;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/slinklst", SNDLINKI_remove);
#ifdef SKIP_ASM
/**
 * Unlinks a node from anywhere in a linked list, fixing the head, tail and both neighbours, and drops the count.
 *
 * The node's own links are left as they were. Called by SNDSTRMI_removerequest.
 *
 * @param list  the list
 * @param node  the node, which must be in it
 */
void SNDLINKI_remove(SNDLINKLIST* list, SNDLINKNODE* node) {
    void **temp_3;
    SNDLINKNODE* temp_3_2;

    if (((void*)node) == ((void*)list->phead)) {
        list->phead = node->pnext;
    }
    if (((void*)node) == ((void**)list->ptail)) {
        list->ptail = node->pprev;
    }
    temp_3 = ((void**)node->pprev);
    if (temp_3 != 0) {
        *temp_3 = ((void*)node->pnext);
    }
    temp_3_2 = node->pnext;
    if (temp_3_2 != 0) {
        temp_3_2->pprev = node->pprev;
    }
    list->items = (int) (list->items - 1);
}
#endif

//100%
INCLUDE_ASM("ealib/snd/slinklst", SNDI_multiply64);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
typedef struct { unsigned int lo, hi; } L64_6380;
extern ulong f14D0_6380(ulong, ulong) __asm__("__muldi3");

/**
 * Multiplies two unsigned 32-bit values into a 64-bit result (low word, high word).
 *
 * Builds it from the four 16 x 16-bit partial products (__muldi3). SNDSTRM_requeststatus uses it with
 * SNDI_divide64 to scale a position without overflow.
 *
 * @param lhs  the first factor
 * @param rhs  the second factor
 * @return the product as {low, high}
 */
L64_6380 SNDI_multiply64(unsigned int lhs, unsigned int rhs) {
    ulong al = lhs & 0xFFFF;
    ulong bl = rhs & 0xFFFF;
    ulong ah = (lhs >> 16) & 0xFFFF;
    ulong bh = (rhs >> 16) & 0xFFFF;
    ulong ll, lh, hl, hh, mid;
    L64_6380 product;
    L64_6380 result;
    ll = f14D0_6380(al, bl);
    lh = f14D0_6380(al, bh);
    hl = f14D0_6380(ah, bl);
    hh = f14D0_6380(ah, bh);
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
// From candidtheartist's fork (github.com/candidtheartist/ssx3), via its pull request to this repository.
// 64-bit by 32-bit unsigned shift-subtract divide; the dividend arrives as a by-value {lo, hi} pair.
typedef struct { unsigned int lo, hi; } U64_64A8;

/**
 * Divides a 64-bit unsigned value by a 32-bit one (shift and subtract) and returns the 32-bit quotient.
 *
 * Only the low 32 bits of the quotient survive; the remainder is dropped. Used by SNDSTRM_requeststatus with
 * SNDI_multiply64.
 *
 * @param x  the dividend as {low, high}
 * @param divisor  the divisor
 * @return the quotient
 */
unsigned int SNDI_divide64(U64_64A8 x, unsigned int divisor) {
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
/**
 * Returns the first free bank slot: the index of the first unused 16-byte entry of the bank table (+0x1F4 of
 * sndgs, +0x28 entries).
 *
 * Called by SNDbankadd.
 *
 * @return the slot index, or -9 when all are in use
 */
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
/**
 * Returns a bank's patch by number.
 *
 * The bank holds numpatches patches and a table of 32-bit offsets (patch[]), each relative to its own entry. Called by
 * SNDBANK_play, SNDbankremove and SNDBANK_readPatchHeader.
 *
 * @param bank  the bank
 * @param patchNum  the patch number
 * @return the patch, or 0 when the number is out of range or the entry is empty
 */
void *SNDBANKI_getppatch(BANKVER5* bank, int patchNum) {
    int patchOffset;

    if (patchNum >= bank->numpatches) {
        return 0;
    }
    patchOffset = (int)bank->patch[patchNum];
    if (patchOffset == 0) {
        return 0;
    }
    // ORIGINAL-PTR: a bank file blob: each patch table entry holds the patch's byte offset from the entry itself
    return (char*)&bank->patch[patchNum] + patchOffset;
}
#endif
