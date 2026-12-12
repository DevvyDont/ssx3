// pc/objwalk.cpp: a bucket walk's node destroyed under it (round TN, 2026-12-11). Host build only.
//
// cBucketMan::updateBucket reads a node's successor before it runs the node's update, so a node may unlink itself; but
// an update may destroy the node AFTER it: a debounce node's expire script (MakeDead) deletes the object node that
// follows it in bucket 1 (an imported Merqury City's Slopestyle, two riders, race tick about 1,270). On the PS2 the
// walk then calls the dead node's update through the base vtable ~cObjNode stored (cObjNode::update: an empty body) and
// goes on through its Next, which ~cObjNode's remove and the free leave alone (the free's link goes in the block's
// first word, the PS2 node's unk_00). The host's node keeps its vptr in that first word: the walk called through the
// free list's link and crashed. Here the walk watches the node it read (bucket_update); ~cObjNode marks it destroyed
// and cBucketMan::add clears the mark (a node built in the freed block, linked into a bucket; the PS2 runs its update);
// a destroyed one's update is left out, the PS2's empty body. Deterministic: the watch lives inside one walk.
#define HOST 1
#include "pc_hook.h"

namespace {

enum { kBuckets = 32 };         // gBucketMan's buckets (cGame uses 0-7); a higher index is not watched

struct Watch {
    void* node;                 // the node the walk of this bucket reads next (0: none)
    int dead;                   // 1: destroyed since the walk read it
};

Watch sWatch[kBuckets];

} // namespace

/**
 * cBucketMan::updateBucket, before @p node's update: whether @p node was destroyed since the walk read it (the
 * previous node's update killed it), and the watch moves to @p next.
 * @param node  the node the walk is at
 * @param next  the node after it (read before the update, as the walk goes on to it)
 * @param index the bucket
 * @return nonzero: @p node is dead; its update is left out (the PS2's base update is empty)
 */
extern "C" int PcHook_bucket_update(struct cObjNode* node, void* next, int index)
{
    if (index < 0 || index >= kBuckets)
        return 0;
    Watch& w = sWatch[index];
    const int dead = w.dead && w.node == (void*)node;
    w.node = next;
    w.dead = 0;
    return dead;
}

/**
 * ~cObjNode (@p alive 0) and cBucketMan::add (@p alive 1): marks a watched node destroyed, or alive again when a node
 * at its address is linked into a bucket.
 * @param node  the node
 * @param alive 0: destroyed; 1: linked into a bucket
 */
extern "C" void PcHook_objnode_life(struct cObjNode* node, int alive)
{
    for (int i = 0; i < kBuckets; i++)
        if (sWatch[i].node == (void*)node)
            sWatch[i].dead = !alive;
}
