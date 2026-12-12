#include "vtable.h"
#include "common.h"
#include "object/bucketman.h"
#include "object/objnode.h"
#include "replay/bxreplayframe.h"
#include "pc_hook.h"

extern void* cObjNode_vtbl[16];
extern cBucketMan gBucketMan;


//99.94%
INCLUDE_ASM("object/objnode", cObjNode_cObjNode__FP8cObjNodePv);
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
void operator_delete(int* ptr);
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
INCLUDE_ASM("object/objnode", cTypeObjNode_cTypeObjNode1);
#ifdef SKIP_ASM
extern int cTypeObjNode_ObjNodeCount[];

/**
 * Constructs the typed object-node base of a node.
 *
 * Runs cObjNode_cObjNode1 with the bucket, installs cTypeObjNode_vtbl, stores type at +0x10, clears the flags (+0x12)
 * and increments the live count for that type (cTypeObjNode_ObjNodeCount[type]).
 *
 * @param bucket  update bucket
 * @param type  node type (tObjNodeType)
 */
cTypeObjNode::cTypeObjNode(int bucket, tObjNodeType type) : cObjNode(bucket)
{
    ObjNodeType = type;
    Flags = 0;
    cTypeObjNode_ObjNodeCount[ObjNodeType]++;
}
#endif

//100%
INCLUDE_ASM("object/objnode", cTypeObjNode_cTypeObjNode);
#ifdef SKIP_ASM

extern int cTypeObjNode_ObjNodeCount[];

/**
 * Recreates a typed object node from a replay frame and counts it in the per-type live counts (cTypeObjNode_ObjNodeCount).
 *
 * @param bucket  the bucket the node belongs to (On Tour const int bucket)
 * @param stream  the replay frame (On Tour cBxReplayFrame* data)
 */
cTypeObjNode::cTypeObjNode(int bucket, cBxReplayFrame* stream) : cObjNode(bucket, stream)
{
    stream->read((char*)&ObjNodeType, 4);
    cTypeObjNode_ObjNodeCount[ObjNodeType]++;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("object/objnode", _$_12cTypeObjNode);
#ifdef SKIP_ASM
extern int cTypeObjNode_ObjNodeCount[];

/**
 * Destroys a typed object node: takes it off its type's live count (cTypeObjNode_ObjNodeCount); the cObjNode part does
 * the rest and frees it when asked.
 */
cTypeObjNode::~cTypeObjNode()
{
    cTypeObjNode_ObjNodeCount[ObjNodeType]--;
}
#endif

//100%
INCLUDE_ASM("object/objnode", cSortObjNode_cSortObjNode1);
#ifdef SKIP_ASM
extern int cSortObjNode_ObjNodeSortIndex;
extern int cSortObjNode_ObjNodeNoSortIndex;

static inline int objNextId_4850(int* c)
{
    return (*c)++;
}

/**
 * Constructs the sorted object-node base of a node.
 *
 * Runs cTypeObjNode_cTypeObjNode1, installs cSortObjNode_vtbl and takes SortIndex (+0x14) from
 * cSortObjNode_ObjNodeNoSortIndex for ATYPE_DEAD or cSortObjNode_ObjNodeSortIndex otherwise, post-incrementing the
 * counter.
 *
 * @param bucket  update bucket
 * @param type  node type
 */
cSortObjNode::cSortObjNode(int bucket, tObjNodeType type) : cTypeObjNode(bucket, type)
{
    int id;
    if (type == ATYPE_DEAD) {
        id = objNextId_4850(&cSortObjNode_ObjNodeNoSortIndex);
    } else {
        id = objNextId_4850(&cSortObjNode_ObjNodeSortIndex);
    }
    SortIndex = (unsigned int)id;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("object/objnode", cSortObjNode_cSortObjNode);
#ifdef SKIP_ASM
struct sVEntryCSortObjNode {
    short delta;
    short index;
    void (*fn)(void*, void*, int);
};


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

extern void* cSortObjNode_vtbl[];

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
INCLUDE_ASM("object/objnode", cTypeObjNode_writeToReplayFrame);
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
INCLUDE_ASM("object/objnode", cSortObjNode_writeToReplayFrame);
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
INCLUDE_ASM("object/objnode", cBucketMan_cBucketMan__FPv);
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

