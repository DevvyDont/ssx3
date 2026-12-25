#include "vtable.h"
#include "common.h"
#include "bx/appman.h"
#include "object/flexbridgenode.h"
#include "object/objnode.h"
#include "replay/bxreplayframe.h"
#include "object/bucketman.h"
#include "pc_hook.h"
#include "bx/memory.h"
#include "object/movenode.h"
#include "placementnew.h"

//100%
INCLUDE_ASM("object/objnode", __8cObjNodei);
#ifdef SKIP_ASM
/**
 * Constructs an object node and adds it to a render bucket.
 *
 * Stores cObjNode's vtable and calls cBucketMan::add(&gBucketMan, self, param2), which appends the node to one
 * of that bucket's two lists depending on the bucket's flags.
 *
 * @param bucket  bucket index (callers pass 3, 4, 6 and others)
 */
cObjNode::cObjNode(int bucket)
{
    gBucketMan.add(this, bucket);
}
#endif

//99.94%
INCLUDE_ASM("object/objnode", __8cObjNodeiP14cBxReplayFrame);
#ifdef SKIP_ASM
/**
 * Constructs a scene object node and adds it to a bucket of the global bucket manager (gBucketMan).
 *
 * @param bucket  the bucket to add the node to (On Tour: const int bucket)
 * @param frame  the replay frame; unused here (the derived constructors read their state from it)
 */
cObjNode::cObjNode(int bucket, cBxReplayFrame* frame)
{
    gBucketMan.add(this, bucket);
}
#endif

//100%
INCLUDE_ASM("object/objnode", _$_8cObjNode);
#ifdef SKIP_ASM
/**
 * Destroys a scene object node: removes it from its bucket of the global bucket manager (gBucketMan); g++ frees it when
 * asked to.
 */
cObjNode::~cObjNode()
{
    PC_HOOK(objnode_life, (struct cObjNode*)this, 0);
    gBucketMan.remove(this);
}
#endif
#if !RETAIL_VTABLES
/**
 * Host build: retail's destructor under g++ 2.95's name, with its delete flag, for the C callers that name it.
 *
 * @param flags  g++ destructor flags; bit 0 set frees the object's memory
 */
extern "C" void cObjNode__cObjNode(cObjNode* self, int flags) __asm__("_$_8cObjNode");
extern "C" void cObjNode__cObjNode(cObjNode* self, int flags)
{
    self->cObjNode::~cObjNode();
    if (flags & 1) {
        operator_delete((int*)self);
    }
}
#endif /* !RETAIL_VTABLES */

//100%
INCLUDE_ASM("object/objnode", __12cTypeObjNodei12tObjNodeType);
#ifdef SKIP_ASM
/**
 * Constructs the typed object-node base of a node.
 *
 * Runs cObjNode::cObjNode with the bucket, installs cTypeObjNode_vtbl, stores type at +0x10, clears the flags (+0x12)
 * and increments the live count for that type (cTypeObjNode::ObjNodeCount[type]).
 *
 * @param bucket  update bucket
 * @param type  node type (tObjNodeType)
 */
cTypeObjNode::cTypeObjNode(int bucket, tObjNodeType type) : cObjNode(bucket)
{
    ObjNodeType = type;
    Flags = 0;
    cTypeObjNode::ObjNodeCount[ObjNodeType]++;
}
#endif

//100%
INCLUDE_ASM("object/objnode", __12cTypeObjNodeiP14cBxReplayFrame);
#ifdef SKIP_ASM
/**
 * Recreates a typed object node from a replay frame and counts it in the per-type live counts
 * (cTypeObjNode::ObjNodeCount).
 *
 * @param bucket  the bucket the node belongs to (On Tour const int bucket)
 * @param stream  the replay frame (On Tour cBxReplayFrame* data)
 */
cTypeObjNode::cTypeObjNode(int bucket, cBxReplayFrame* stream) : cObjNode(bucket, stream)
{
    stream->read((char*)&ObjNodeType, 4);
    cTypeObjNode::ObjNodeCount[ObjNodeType]++;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("object/objnode", _$_12cTypeObjNode);
#ifdef SKIP_ASM
/**
 * Destroys a typed object node: takes it off its type's live count (cTypeObjNode::ObjNodeCount); the cObjNode part does
 * the rest and frees it when asked.
 */
cTypeObjNode::~cTypeObjNode()
{
    cTypeObjNode::ObjNodeCount[ObjNodeType]--;
}
#endif

//100%
INCLUDE_ASM("object/objnode", __12cSortObjNodei12tObjNodeType);
#ifdef SKIP_ASM
static inline int objNextId_4850(int* c)
{
    return (*c)++;
}

/**
 * Constructs the sorted object-node base of a node.
 *
 * Runs cTypeObjNode::cTypeObjNode, installs cSortObjNode_vtbl and takes SortIndex (+0x14) from
 * cSortObjNode::ObjNodeNoSortIndex for ATYPE_DEAD or cSortObjNode::ObjNodeSortIndex otherwise, post-incrementing the
 * counter.
 *
 * @param bucket  update bucket
 * @param type  node type
 */
cSortObjNode::cSortObjNode(int bucket, tObjNodeType type) : cTypeObjNode(bucket, type)
{
    int id;
    if (type == ATYPE_DEAD) {
        id = objNextId_4850(&cSortObjNode::ObjNodeNoSortIndex);
    } else {
        id = objNextId_4850(&cSortObjNode::ObjNodeSortIndex);
    }
    SortIndex = (unsigned int)id;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("object/objnode", __12cSortObjNodeiP14cBxReplayFrame);
#ifdef SKIP_ASM
/**
 * Recreates a sorted object node from a replay frame: the typed-node part and its sort index.
 *
 * @param bucket  the bucket the node belongs to (On Tour const int bucket)
 * @param stream  the replay frame (On Tour cBxReplayFrame* data)
 */
cSortObjNode::cSortObjNode(int bucket, cBxReplayFrame* stream) : cTypeObjNode(bucket, stream)
{
    stream->read((char*)&SortIndex, 4);
}
#endif

//99.5%
INCLUDE_ASM("object/objnode", _$_12cSortObjNode);
#ifdef SKIP_ASM
/**
 * Destroys a sort object node; it owns nothing of its own, so its cTypeObjNode part does the work and frees it when
 * asked.
 */
cSortObjNode::~cSortObjNode()
{
}
#endif

//100%
INCLUDE_ASM("object/objnode", writeToReplayFrame__12cTypeObjNodeP14cBxReplayFrame);
#ifdef SKIP_ASM
/**
 * Writes a typed object node's type and flags to a replay frame.
 *
 * @param obj  the replay frame (On Tour cBxReplayFrame* data)
 */
void cTypeObjNode::writeToReplayFrame(cBxReplayFrame* obj)
{
    obj->write((const char*)&ObjNodeType, 4);
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("object/objnode", writeToReplayFrame__12cSortObjNodeP14cBxReplayFrame);
#ifdef SKIP_ASM
/**
 * Writes a sorted object node to a replay frame: its type and flags, then its sort index.
 *
 * @param obj  the replay frame (On Tour cBxReplayFrame* data)
 */
void cSortObjNode::writeToReplayFrame(cBxReplayFrame* obj)
{
    cTypeObjNode::writeToReplayFrame(obj);
    obj->write((const char*)&SortIndex, 4);
}
#endif

//100%
INCLUDE_ASM("object/objnode", __10cBucketMan);
#ifdef SKIP_ASM
/**
 * Constructs the bucket manager by zeroing its first two words.
 */
cBucketMan::cBucketMan()
{
    Buckets = 0;
    NumBuckets = 0;
}
#endif

//100%
INCLUDE_ASM("object/objnode", init__10cBucketMani);
#ifdef SKIP_ASM
// PORT: operator_new__FUi really takes (size, tag, flags, d); bound by asm label
void* operator new[](unsigned int size, const char* tag, unsigned int flags, int d) __asm__("operator_new__FUi");

// A bucket as new[] builds it: tBucketHeader's storage with the constructor retail inlines, which gives each cObjNode
// sentinel cObjNode_vtbl and clears its links. Same layout as tBucketHeader (its bytes, read through it); not derived
// from it, since the implicit cObjNode constructor would store the compiler's own vtable symbol instead.
struct tBucketHeaderNew {
    int Storage[sizeof(tBucketHeader) / sizeof(int)];
    tBucketHeaderNew()
    {
#if RETAIL_VTABLES
        tBucketHeader* bucket = (tBucketHeader*)Storage;
        VPTR_OF(cObjNode, &bucket->Head) = (void**)cObjNode_vtbl;
        bucket->Head.Next = 0;
        bucket->Head.Prev = 0;
        VPTR_OF(cObjNode, &bucket->Tail) = (void**)cObjNode_vtbl;
        bucket->Tail.Next = 0;
        bucket->Tail.Prev = 0;
        VPTR_OF(cObjNode, &bucket->AddHead) = (void**)cObjNode_vtbl;
        bucket->AddHead.Next = 0;
        bucket->AddHead.Prev = 0;
        VPTR_OF(cObjNode, &bucket->AddTail) = (void**)cObjNode_vtbl;
        bucket->AddTail.Next = 0;
        bucket->AddTail.Prev = 0;
#else
        new (Storage) tBucketHeader;
#endif /* RETAIL_VTABLES */
    }
#if RETAIL_VTABLES
    // A user destructor makes g++ 2.95 put its 16-byte new[] cookie (the count at -0x10) before the array: purge
    // reads it. The host's array needs none (purge uses NumBuckets), so clang's 4-byte cookie is not there either.
    ~tBucketHeaderNew() {}
#else
    // (no user destructor: purge destroys NumBuckets headers and frees Buckets itself)
#endif /* RETAIL_VTABLES */
};

/**
 * Allocates the manager's buckets and gives each an empty node list and an empty pending-add list.
 *
 * Allocates @p n 0x44-byte buckets ("Buckets"), each a Flags word and four cObjNode sentinels (On Tour
 * tBucketHeader Head, Tail, AddHead, AddTail) with cObjNode's vtable. Stores @p n in NumBuckets (+0x0), links
 * each Head/Tail and AddHead/AddTail pair to each other and clears Flags.
 *
 * @param n  number of buckets (On Tour numBuckets)
 */
void cBucketMan::init(int n)
{
    tBucketHeader** slot = &Buckets;
    *slot = (tBucketHeader*)new ("Buckets", 0, 0) tBucketHeaderNew[n];
    NumBuckets = n;
    for (int i = 0; i < NumBuckets; i++) {
        Buckets[i].Head.Next = &Buckets[i].Tail;
        Buckets[i].Head.Prev = 0;
        Buckets[i].Tail.Next = 0;
        Buckets[i].Tail.Prev = &Buckets[i].Head;
        Buckets[i].AddHead.Next = &Buckets[i].AddTail;
        Buckets[i].AddHead.Prev = 0;
        Buckets[i].AddTail.Next = 0;
        Buckets[i].AddTail.Prev = &Buckets[i].AddHead;
        Buckets[i].Flags = 0;
    }
}
#endif

//100%
INCLUDE_ASM("object/objnode", purge__10cBucketMan);
#ifdef SKIP_ASM
extern "C" void purgeBucket__10cBucketMani(cBucketMan* self, int index);
extern "C" void cObjNode__cObjNode_2(void* self, int flags) __asm__("_$_8cObjNode");

/**
 * Empties every bucket and frees the bucket array.
 *
 * Purges buckets 0 .. count - 1 (cBucketMan::purgeBucket), then destroys the 0x44-byte buckets in reverse (their four
 * cObjNode list heads), frees the array (with its new[] header) and clears mBuckets and the count.
 */
void cBucketMan::purge()
{
    int i;
    for (i = 0; i < NumBuckets; i++) {
        purgeBucket(i);
    }
    // ORIGINAL-PTR: delete[] Buckets as g++ 2.95 inlines it: the element count sits in the 16-byte new[] cookie
    // before the array (a heap block header), and the block itself starts at the cookie
    tBucketHeader* buckets = Buckets;
    if (buckets != 0) {
#if RETAIL_VTABLES
        tBucketHeader* bucket = buckets + ((int*)buckets)[-4];
        while (Buckets != bucket) {
            bucket--;
            cObjNode__cObjNode_2(&bucket->AddTail, 2);
            cObjNode__cObjNode_2(&bucket->AddHead, 2);
            cObjNode__cObjNode_2(&bucket->Tail, 2);
            cObjNode__cObjNode_2(&bucket->Head, 2);
        }
        cMemMan_free((char*)Buckets - 0x10);
#else
        // init's array has no cookie on the host (tBucketHeaderNew is trivially destructible there): NumBuckets
        // buckets, destroyed in reverse (each its AddTail, AddHead, Tail, Head), and the block starts at Buckets.
        for (i = NumBuckets; i > 0; i--) {
            buckets[i - 1].~tBucketHeader();
        }
        cMemMan_free(Buckets);
#endif /* RETAIL_VTABLES */
    }
    Buckets = 0;
    NumBuckets = 0;
}
#endif

//100%
INCLUDE_ASM("object/objnode", add__10cBucketManP8cObjNodei);
#ifdef SKIP_ASM
/**
 * Links a scene node into one of a bucket's two node lists, right after the list's head sentinel.
 *
 * Each bucket is a 0x44-byte record; bit 0 of its flags picks the add list (AddHead, +0x24), otherwise the main list
 * (Head, +0x4) is used.
 *
 * @param node   the node to add
 * @param index  the bucket index
 */
void cBucketMan::add(cObjNode* node, int index)
{
    PC_HOOK(objnode_life, (struct cObjNode*)node, 1);
    if (Buckets[index].Flags & 1) {
        node->Next = Buckets[index].AddHead.Next;
        Buckets[index].AddHead.Next->Prev = node;
        node->Prev = &Buckets[index].AddHead;
        Buckets[index].AddHead.Next = node;
    } else {
        node->Next = Buckets[index].Head.Next;
        Buckets[index].Head.Next->Prev = node;
        node->Prev = &Buckets[index].Head;
        Buckets[index].Head.Next = node;
    }
}
#endif

//100%
INCLUDE_ASM("object/objnode", mergeBucket__10cBucketMani);
#ifdef SKIP_ASM
extern "C" void* last__10cBucketMani(cBucketMan* self, int index);
extern "C" void* prev__10cBucketManP8cObjNodei(cBucketMan* self, cObjNode* node, int index);
extern "C" void* addnext__10cBucketManP8cObjNodei(cBucketMan* self, cObjNode* node, int index);





/**
 * Moves every node of a bucket's pending-add list into its main list, kept in decreasing sort-index order.
 *
 * Each pending node is unlinked and, searching from the tail with its virtual compare (slot 6), placed after
 * the last node whose sort index is at least its own, or at the front when there is none. A node with an
 * equal sort index (virtual equal, slot 7) takes the old node's place; the old one is deleted (slot 1, flags
 * 3).
 *
 * @param index  bucket index
 */
// Moves every node of the bucket's pending list into its sorted list.
void cBucketMan::mergeBucket(int index)
{
    cObjNode* n = (cObjNode*)addfirst(index);
    while (n) {
        cObjNode* nextN = (cObjNode*)addnext((cObjNode*)n, index);
        n->Prev->Next = n->Next;
        n->Next->Prev = n->Prev;
        cObjNode* other;
        for (other = (cObjNode*)last(index); other;
             other = (cObjNode*)prev((cObjNode*)other, index)) {
            if (n->compare(other)) {
                if (n->equal(other)) {
                    n->Next = other->Next;
                    other->Next->Prev = n;
                    n->Prev = other->Prev;
                    other->Prev->Next = n;
                    other->Next = 0;
                    other->Prev = 0;
                    delete other;
                } else {
                    n->Next = other->Next;
                    other->Next->Prev = n;
                    n->Prev = other;
                    other->Next = n;
                }
                break;
            }
        }
        if (other == 0) {
            n->Next = Buckets[index].Head.Next;
            Buckets[index].Head.Next->Prev = n;
            n->Prev = &Buckets[index].Head;
            Buckets[index].Head.Next = n;
        }
        n = nextN;
    }
}
#endif

//100%
INCLUDE_ASM("object/objnode", remove__10cBucketManP8cObjNode);
#ifdef SKIP_ASM
/**
 * Unlinks a node from its bucket list.
 *
 * Only a node with both a previous and a next neighbour is unlinked; a node at either end stays linked. The
 * node's own links are not cleared, and the manager itself is not used.
 *
 * @param node  node to remove
 */
void cBucketMan::remove(cObjNode* node)
{
    if (node->Next != 0 && node->Prev != 0) {
        node->Prev->Next = node->Next;
        node->Next->Prev = node->Prev;
    }
}
#endif

//100%
INCLUDE_ASM("object/objnode", unlink__10cBucketManP8cObjNode);
#ifdef SKIP_ASM
/**
 * Removes @p node from its bucket with remove() and then clears the node's Next and Prev links.
 *
 * @param node  the scene node to unlink
 */
void cBucketMan::unlink(cObjNode* node)
{
    remove(node);
    node->Next = 0;
    node->Prev = 0;
}
#endif

//100%
INCLUDE_ASM("object/objnode", first__10cBucketMani);
#ifdef SKIP_ASM
/**
 * Returns the first node of a bucket's main list, or 0 when the list is empty.
 *
 * Reads Head's Next link (bucket +0x8) and compares it with the Tail sentinel (bucket +0x14).
 *
 * @param index  bucket index
 * @return the first node, or 0
 */
void* cBucketMan::first(int index)
{
    cObjNode* head = Buckets[index].Head.Next;
    return (head == &Buckets[index].Tail) ? 0 : head;
}
#endif

//100%
INCLUDE_ASM("object/objnode", last__10cBucketMani);
#ifdef SKIP_ASM
/**
 * Returns the last node of one bucket's list, or 0 when the bucket is empty.
 *
 * Buckets are 0x44-byte headers (Head sentinel at +0x4, Tail at +0x14); the tail's previous link (+0x1C) pointing
 * back at Head means empty.
 *
 * @param index  the bucket (On Tour bucket)
 * @return the last node (On Tour cObjNode*), or 0
 */
void* cBucketMan::last(int index)
{
    cObjNode* tail = Buckets[index].Tail.Prev;
    return (tail == &Buckets[index].Head) ? 0 : tail;
}
#endif

//100%
INCLUDE_ASM("object/objnode", next__10cBucketManP8cObjNodei);
#ifdef SKIP_ASM
/**
 * Returns the node after @p node in a bucket's main list, or 0 at the end of the list.
 *
 * Follows the node's Next link (+0x4) and stops at the bucket's Tail sentinel (bucket +0x14).
 *
 * @param vnode  the current node
 * @param index  bucket index
 * @return the next node, or 0
 */
void* cBucketMan::next(cObjNode* vnode, int index)
{
    cObjNode* node = vnode;
    tBucketHeader* bucket = &Buckets[index];
    void* nextNode = node->Next;
    return (nextNode == (void*)(&bucket->Tail)) ? 0 : nextNode;
}
#endif

//100%
INCLUDE_ASM("object/objnode", prev__10cBucketManP8cObjNodei);
#ifdef SKIP_ASM
/**
 * Returns the node before @p node in a bucket's list, or 0 at the start.
 *
 * @param node  the current node (On Tour cObjNode*); its previous link is at +0x8
 * @param index  the bucket (On Tour bucket)
 * @return the previous node, or 0 when it is the bucket's Head sentinel
 */
void* cBucketMan::prev(cObjNode* node, int index)
{
    void* next = node->Prev;
    return (next == (void*)&Buckets[index].Head) ? 0 : next;
}
#endif

//100%
INCLUDE_ASM("object/objnode", addfirst__10cBucketMani);
#ifdef SKIP_ASM
/**
 * Returns the first node of a bucket's pending-add list, or 0 when that list is empty.
 *
 * Reads AddHead's Next link (bucket +0x28) and compares it with the AddTail sentinel (bucket +0x34).
 *
 * @param index  bucket index
 * @return the first pending node, or 0
 */
void* cBucketMan::addfirst(int index)
{
    cObjNode* head = Buckets[index].AddHead.Next;
    return (head == &Buckets[index].AddTail) ? 0 : head;
}
#endif

//100%
INCLUDE_ASM("object/objnode", addnext__10cBucketManP8cObjNodei);
#ifdef SKIP_ASM
/**
 * Returns the node after @p node in a bucket's pending-add list, or 0 at its end.
 *
 * @param node  the current node (On Tour cObjNode*); its next link is at +0x4
 * @param index  the bucket (On Tour bucket)
 * @return the next node, or 0 when it is the add list's tail sentinel (bucket + 0x34)
 */
void* cBucketMan::addnext(cObjNode* node, int index)
{
    void* next = node->Next;
    return (next == (void*)&Buckets[index].AddTail) ? 0 : next;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("object/objnode", updateBucket__10cBucketMani);
#ifdef SKIP_ASM
/**
 * Runs the update virtual (slot 2) of every node in one bucket, reading each node's successor first so a node may
 * unlink itself.
 *
 * A final cBucketMan::first() call's result is unused.
 *
 * @param index  the bucket (On Tour bucket)
 */
void cBucketMan::updateBucket(int index)
{
    cObjNode* node = (cObjNode*)first(index);
    while (((void*)node) != 0) {
        void* next = this->next(node, index);
        if (!PC_HOOK_HANDLED(bucket_update, (struct cObjNode*)node, next, index))
            node->update();
        node = (cObjNode*)next;
    }
    first(index);
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("object/objnode", applyBucket__10cBucketMani);
#ifdef SKIP_ASM
/**
 * Runs the apply virtual (slot 3) of every node in one bucket, in list order.
 *
 * @param index  the bucket (On Tour bucket)
 */
void cBucketMan::applyBucket(int index)
{
    cObjNode* node = (cObjNode*)first(index);
    while (((void*)node) != 0) {
        node->apply();
        node = (cObjNode*)this->next(node, index);
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("object/objnode", renderBucket__10cBucketMani);
#ifdef SKIP_ASM
/**
 * Renders every node in one bucket: calls slot 4 (render) of each node from cBucketMan::first / cBucketMan::next.
 *
 * @param index  the bucket (On Tour const int bucket)
 */
void cBucketMan::renderBucket(int index)
{
    cObjNode* node = (cObjNode*)first(index);
    while (((void*)node) != 0) {
        node->render();
        node = (cObjNode*)this->next(node, index);
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("object/objnode", purgeBucket__10cBucketMani);
#ifdef SKIP_ASM
/**
 * Deletes every node in a bucket through each node's virtual destructor (flags 3).
 *
 * @param index  the bucket index
 */
void cBucketMan::purgeBucket(int index)
{
    cObjNode* node = (cObjNode*)first(index);
    while (((void*)node) != 0) {
        void* next = this->next(node, index);
        delete node;
        node = (cObjNode*)next;
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("object/objnode", purgeBucket1__10cBucketManiUi);
#ifdef SKIP_ASM
/**
 * Deletes every node in bucket @p index whose section id equals @p key.
 *
 * Walks the bucket with cBucketMan::first / cBucketMan::next (fetching the next node before acting), calls each node's
 * virtual slot 11 (getSectionId; cObjNode_vtbl word 23) and, on a match, calls virtual slot 1 (the destructor) with
 * flags 3 to destroy and free the node. The game loader purges buckets 1 and 8 this way when a world section is
 * unloaded.
 *
 * @param index  the bucket number
 * @param key  the section id whose nodes are deleted
 */
void cBucketMan::purgeBucket1(int index, unsigned int key)
{
    cObjNode* node = (cObjNode*)first(index);
    while (((void*)node) != 0) {
        void* next = this->next(node, index);
        if (node->getSectionId() == key) {
            delete node;
        }
        node = (cObjNode*)next;
    }
}
#endif

//100%
INCLUDE_ASM("object/objnode", setsortflag__10cBucketMani);
#ifdef SKIP_ASM
/**
 * Sets one bucket's sort flag: bit 0 of its header's flags.
 *
 * The bucket headers are the array at +0x4 (On Tour Buckets); cGame::load sets the flag on bucket 1 right after
 * cBucketMan::init(). On Tour asserts the index is in range; retail does not check it.
 *
 * @param bucket  the bucket index
 */
void cBucketMan::setsortflag(int bucket)
{
    tBucketHeader* buckets = Buckets;
    buckets[bucket].Flags |= 1;
}
#endif
