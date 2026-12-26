#include "common.h"
#include "ealib/sfilter.h"
#include "ealib/stream.h"

//100%
INCLUDE_ASM("ealib/snd/sfilter", SFILTER_add);
#ifdef SKIP_ASM
// Inserts a filter node into a chain, keeping the chain sorted by the node's order.
void SFILTER_add(SFILTERNODE **head, SFILTERNODE* node) {
    SFILTERNODE* cur;
    SFILTERNODE* prev;

    cur = *head;
    prev = 0;
    while (cur != 0 && cur->priority < node->priority) {
        prev = cur;
        cur = cur->pfnnext;
    }
    node->pfnnext = cur;
    if (cur != 0) {
        cur->pfnprev1 = node;
    }
    if (prev == 0) {
        *head = node;
    } else {
        prev->pfnnext = node;
        node->pfnprev1 = prev;
    }
}
#endif

//100%
INCLUDE_ASM("ealib/snd/sfilter", SFILTER_remove);
#ifdef SKIP_ASM
// Unlinks a filter node from a chain, without freeing it.
void SFILTER_remove(SFILTERNODE **head, SFILTERNODE *node) {
    SFILTERNODE *after;
    SFILTERNODE *cur;
    SFILTERNODE *prev;

    prev = *head;
    cur = prev->pfnnext;
    if (node == prev) {
        *head = cur;
        return;
    }
    while (cur != 0 && cur != node) {
        prev = cur;
        cur = prev->pfnnext;
    }
    if ((cur != 0) && (cur == node)) {
        after = node->pfnnext;
        if (after != 0) {
            after->pfnprev1 = prev;
        }
        prev->pfnnext = prev->pfnnext->pfnnext;
    }
}
#endif

//100%
INCLUDE_ASM("ealib/snd/sfilter", SFILTER_destroy);
#ifdef SKIP_ASM
// Runs a filter node's release function, if any, passing the node on. No callers.
int SFILTER_destroy(SFILTERNODE* node) {
    void (*restore)(void *);

    restore = node->restorefn;
    if (restore != 0) {
        restore(node);
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/sfilter", SFILTER_cleanup);
#ifdef SKIP_ASM
// Releases a filter graph: walks the nodes feeding this one (pfnnext, pfnnext2) depth first, then runs this node's
// release function (restorefn) and marks it done (clean), so shared nodes are released once.
void SFILTER_cleanup(SFILTERNODE* node) {
    void (*restore)(void *);
    SFILTERNODE *input;
    SFILTERNODE *input2;

    input = node->pfnnext;
    if ((input != 0) && (input->clean == 0)) {
        SFILTER_cleanup(input);
    }
    input2 = node->pfnnext2;
    if ((input2 != 0) && (input2->clean == 0)) {
        SFILTER_cleanup(input2);
    }
    restore = node->restorefn;
    if (restore != 0) {
        restore(node);
    }
    node->clean = 1;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/sfilter", SFILTER_connect);
#ifdef SKIP_ASM
// Connects an output of one filter node to an input of another.
int SFILTER_connect(SFILTERNODE* source, SFILTERNODE* dest, int outSlot, int inSlot) {
    if (outSlot == 1 && inSlot == 1 && dest->pfnnext == 0) {
        source->pfnprev1 = dest;
        dest->pfnnext = source;
        dest->requester = inSlot;
        return 0;
    }
    if (outSlot == 1 && inSlot == 2 && dest->pfnnext2 == 0) {
        source->pfnprev1 = dest;
        dest->pfnnext2 = source;
        dest->requester = outSlot;
        return 0;
    }
    if (outSlot == 2 && inSlot == 1 && dest->pfnnext == 0) {
        source->pfnprev2 = dest;
        dest->pfnnext = source;
        dest->requester = outSlot;
        return 0;
    }
    if (outSlot == 2 && inSlot == 2 && dest->pfnnext2 == 0) {
        source->pfnprev2 = dest;
        dest->pfnnext2 = source;
        dest->requester = inSlot;
        return 0;
    }
    return -1;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/sfilter", SFILTER_disconnect);
#ifdef SKIP_ASM
// Disconnects an output of one filter node from an input of another, if exactly that link exists (the reverse of
// SFILTER_connect). No callers.
int SFILTER_disconnect(SFILTERNODE *source, SFILTERNODE *dest, int outSlot, int inSlot) {
    if (outSlot == 1 && inSlot == 1 && source->pfnprev1 == dest && dest->pfnnext == source) {
        source->pfnprev1 = 0;
        dest->pfnnext = 0;
        return 0;
    }
    if (outSlot == 1 && inSlot == 2 && source->pfnprev1 == dest && dest->pfnnext2 == source) {
        source->pfnprev1 = 0;
        dest->pfnnext2 = 0;
        return 0;
    }
    if (outSlot == 2 && inSlot == 1 && source->pfnprev2 == dest && dest->pfnnext == source) {
        source->pfnprev2 = 0;
        dest->pfnnext = 0;
        return 0;
    }
    if (outSlot == 2 && inSlot == 2 && source->pfnprev2 == dest && dest->pfnnext2 == source) {
        source->pfnprev2 = 0;
        dest->pfnnext2 = 0;
        return 0;
    }
    return -1;
}
#endif
