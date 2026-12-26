#include "common.h"
#include "ealib/sfilter.h"
#include "ealib/stream.h"

//100%
INCLUDE_ASM("ealib/snd/sfilter", SFILTER_add);
#ifdef SKIP_ASM
/**
 * Inserts a filter node into a chain, keeping the chain sorted by the node's order (+0x18, ascending).
 *
 * Nodes link forward at +0x08 and back at +0x10. Used by every mixer function that adds a filter (MIX_create,
 * MIX_playinit, MIX_setpitch, MIX_setClipFilter, MIX_sethighpass, MIX_filteradd).
 *
 * @param head  the chain's head pointer
 * @param node  the node
 */
void SFILTER_add(char **head, SFILTERNODE* node) {
    SFILTERNODE* cur;
    SFILTERNODE* prev;

    cur = (SFILTERNODE*)(*head);
    prev = 0;
    while (((char*)cur) != 0 && cur->priority < node->priority) {
        prev = cur;
        cur = (SFILTERNODE*)cur->pfnnext;
    }
    node->pfnnext = (SFILTERNODE*)cur;
    if (((char*)cur) != 0) {
        cur->pfnprev1 = (SFILTERNODE*)node;
    }
    if (prev == 0) {
        *head = ((char*)node);
    } else {
        prev->pfnnext = node;
        node->pfnprev1 = prev;
    }
}
#endif

//100%
INCLUDE_ASM("ealib/snd/sfilter", SFILTER_remove);
#ifdef SKIP_ASM
typedef struct N_8FB0 { char pad0[8]; struct N_8FB0 *next; int pad1; struct N_8FB0 *prev; } N_8FB0;

/**
 * Unlinks a filter node from a chain (forward link +0x08, back link +0x10), without freeing it.
 *
 * Does nothing when the node is not in the chain. Called by MIX_setClipFilter, MIX_sethighpass and MIX_filterremove.
 *
 * @param head  the chain's head pointer
 * @param node  the node
 */
void SFILTER_remove(N_8FB0 **head, N_8FB0 *node) {
    N_8FB0 *temp_5;
    N_8FB0 *var_2;
    N_8FB0 *var_6;

    var_6 = *head;
    var_2 = var_6->next;
    if (node == var_6) {
        *head = var_2;
        return;
    }
    while (var_2 != 0 && var_2 != node) {
        var_6 = var_2;
        var_2 = var_6->next;
    }
    if ((var_2 != 0) && (var_2 == node)) {
        temp_5 = node->next;
        if (temp_5 != 0) {
            temp_5->prev = var_6;
        }
        var_6->next = var_6->next->next;
    }
}
#endif

//100%
INCLUDE_ASM("ealib/snd/sfilter", SFILTER_destroy);
#ifdef SKIP_ASM
/**
 * Runs a filter node's release function (+0x04), if any, passing the node on. No callers.
 *
 * @param node  the node
 * @return 0
 */
int SFILTER_destroy(SFILTERNODE* node) {
    void (*temp_2)(void*);

    temp_2 = node->restorefn;
    if (temp_2 != 0) {
        temp_2(node);
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/sfilter", SFILTER_cleanup);
#ifdef SKIP_ASM
/**
 * Releases a filter graph: walks the nodes feeding this one (pfnnext, pfnnext2) depth first, then runs this node's
 * release function (restorefn) and marks it done (clean), so shared nodes are released once.
 *
 * Calls itself; no other callers.
 *
 * @param node  the node to start from
 */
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
/**
 * Connects an output of one filter node to an input of another.
 *
 * Output slot 1 or 2 is the source's +0x10 or +0x14, input slot 1 or 2 the destination's +0x08 or +0x0C; the input must
 * be free. The destination also records the output slot (+0x1A). Called by SNDMIXI_buildFxGraph when building an effect graph.
 *
 * @param source  the node whose output is used
 * @param dest  the node that receives it
 * @param outSlot  the output slot (1 or 2)
 * @param inSlot  the input slot (1 or 2)
 * @return 0, or -1 for a bad slot or a used input
 */
int SFILTER_connect(SFILTERNODE* source, SFILTERNODE* dest, int outSlot, int inSlot) {
    if (outSlot == 1 && inSlot == 1 && dest->pfnnext == 0) {
        source->pfnprev1 = (SFILTERNODE*)((int)dest);
        dest->pfnnext = (SFILTERNODE*)((int)source);
        dest->requester = inSlot;
        return 0;
    }
    if (outSlot == 1 && inSlot == 2 && dest->pfnnext2 == 0) {
        source->pfnprev1 = (SFILTERNODE*)((int)dest);
        dest->pfnnext2 = (SFILTERNODE*)((int)source);
        dest->requester = outSlot;
        return 0;
    }
    if (outSlot == 2 && inSlot == 1 && dest->pfnnext == 0) {
        source->pfnprev2 = (SFILTERNODE*)((int)dest);
        dest->pfnnext = (SFILTERNODE*)((int)source);
        dest->requester = outSlot;
        return 0;
    }
    if (outSlot == 2 && inSlot == 2 && dest->pfnnext2 == 0) {
        source->pfnprev2 = (SFILTERNODE*)((int)dest);
        dest->pfnnext2 = (SFILTERNODE*)((int)source);
        dest->requester = inSlot;
        return 0;
    }
    return -1;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/sfilter", SFILTER_disconnect);
#ifdef SKIP_ASM
/**
 * Disconnects an output of one filter node from an input of another, if exactly that link exists (the reverse of
 * SFILTER_connect). No callers.
 *
 * @param source  the node whose output was used
 * @param dest  the node that received it
 * @param x  the output slot (1 or 2)
 * @param y  the input slot (1 or 2)
 * @return 0, or -1 when they are not linked that way
 */
int SFILTER_disconnect(int *source, int *dest, int x, int y) {
    if (x == 1 && y == 1 && source[4] == (int)dest && dest[2] == (int)source) {
        source[4] = 0;
        dest[2] = 0;
        return 0;
    }
    if (x == 1 && y == 2 && source[4] == (int)dest && dest[3] == (int)source) {
        source[4] = 0;
        dest[3] = 0;
        return 0;
    }
    if (x == 2 && y == 1 && source[5] == (int)dest && dest[2] == (int)source) {
        source[5] = 0;
        dest[2] = 0;
        return 0;
    }
    if (x == 2 && y == 2 && source[5] == (int)dest && dest[3] == (int)source) {
        source[5] = 0;
        dest[3] = 0;
        return 0;
    }
    return -1;
}
#endif
