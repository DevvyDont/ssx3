#include "common.h"
#include "fe/fereal.h"
#include "be/bestate.h"
#include "camera/cameraalgolist.h"
#include "be/beintaggression.h"
#include "be/beintmission.h"
#include "be/beintbagt.h"
#include "be/beintoption.h"
#include "be/beintstat.h"
#include "be/beintplayer.h"
#include "be/beintscore.h"
#include "be/beintnewrace.h"
#include "be/beintnetwork.h"
#include "main/ssxapp.h"
#include "fe/ovstate.h"
#include "camera/cameraalgorithms.h"
#include "bx/memnew.h"
#include "bx/memory.h"

//100%
INCLUDE_ASM("camera/cameraalgolist", cCameraAlgoList_cCameraAlgoList__FPv);
#ifdef SKIP_ASM
/**
 * Constructs an empty camera algorithm list: Head and Length are 0.
 */
cCameraAlgoList::cCameraAlgoList()
{
    Head = 0;
    Length = 0;
}
#endif

//100%
INCLUDE_ASM("camera/cameraalgolist", _$_15cCameraAlgoList);
#ifdef SKIP_ASM
/**
 * Destroys a camera algorithm list: frees its nodes, then the object itself when asked to.
 *
 * cCameraAlgoList_removeAll() deletes every node and the algorithms the list owns.
 */
cCameraAlgoList::~cCameraAlgoList()
{
    removeAll();
}
#endif

//100%
INCLUDE_ASM("camera/cameraalgolist", cCameraAlgoList_insert);
#ifdef SKIP_ASM
/**
 * Adds a camera algorithm to the front of an algorithm list with a target blend weight.
 *
 * Calls the algorithm's virtual at slot 4 first (empty in cCameraAlgorithm, cLookAtChaseAlgorithm_snapCurrent in
 * cLookAtChaseAlgorithm). It then allocates an "Algorithm List Node" whose current weight is 1 when @p w is
 * exactly 1 and 0 otherwise, with @p w as its target weight, pushes it on the front and bumps the count.
 *
 * @param algo   algorithm to add
 * @param owned  nonzero if removing the node should also destroy the algorithm
 * @param w      target weight
 */
void cCameraAlgoList::insert(cCameraAlgorithm* algo, float w, bool owned)
{
    algo->snapCurrent();
    cCameraAlgoListNode* n = (cCameraAlgoListNode*)cMemMan_alloc(0x1C, "Algorithm List Node", 0x20000000, 0);
    n->m_deleteAlgorithmOnDestruction = owned;
    n->Algorithm = algo;
    n->Prev = 0;
    n->Next = 0;
    if (w == 1.0f)
        n->Weight = 1.0f;
    else
        n->Weight = 0.0f;
    cCameraAlgoListNode* oldHead = Head;
    n->BlendRate = w;
    if (oldHead != 0)
        oldHead->Prev = n;
    cCameraAlgoListNode* old = Head;
    Head = n;
    Length++;
    n->Next = old;
}
#endif

//100%
INCLUDE_ASM("camera/cameraalgolist", cCameraAlgoList_remove);
#ifdef SKIP_ASM
// A node's inline destructor: deletes the algorithm when the node owns it (its virtual destructor), then the node.
static inline void deleteNode_K2b(cCameraAlgoListNode* n)
{
    if (n != 0) {
        cCameraAlgorithm* algo = n->Algorithm;
        if (algo != 0 && n->m_deleteAlgorithmOnDestruction != 0) {
            delete algo;
        }
        n->Algorithm = 0;
        n->m_deleteAlgorithmOnDestruction = 0;
        operator_delete((int*)n);
    }
}

/**
 * Removes a node from a camera algorithm list and returns the node after it.
 *
 * Unlinks @p n (the head moves on when it has no previous node), deletes it: its algorithm too (delete, the
 * algorithm's virtual destructor) when the node owns it (m_deleteAlgorithmOnDestruction), then frees the node with
 * operator_delete, and decrements the list's count.
 *
 * @param n  the node to remove
 * @return the node that followed @p n (0 at the end)
 */
cCameraAlgoListNode* cCameraAlgoList::remove(cCameraAlgoListNode* n)
{
    cCameraAlgoListNode* next = n->Next;
    if (n->Prev == 0)
        Head = next;
    else
        n->Prev->Next = next;
    if (n->Next != 0)
        n->Next->Prev = n->Prev;
    deleteNode_K2b(n);
    Length--;
    return next;
}
#endif

//100%
INCLUDE_ASM("camera/cameraalgolist", cCameraAlgoList_removeAll);
#ifdef SKIP_ASM
// A node's inline destructor (see cCameraAlgoList_remove).
static inline void deleteNode_RA(cCameraAlgoListNode* n)
{
    if (n != 0) {
        cCameraAlgorithm* algo = n->Algorithm;
        if (algo != 0 && n->m_deleteAlgorithmOnDestruction != 0) {
            delete algo;
        }
        n->Algorithm = 0;
        n->m_deleteAlgorithmOnDestruction = 0;
        operator_delete((int*)n);
    }
}

/**
 * Empties an algorithm list: deletes every node and the algorithms the list owns.
 *
 * For each node (Next), deletes its Algorithm (its virtual destructor) when m_deleteAlgorithmOnDestruction is set,
 * clears both fields and frees the node with operator_delete. Finally zeroes Length and Head.
 *
 */
void cCameraAlgoList::removeAll()
{
    cCameraAlgoListNode* n = Head;
    while (n != 0) {
        cCameraAlgoListNode* next = n->Next;
        deleteNode_RA(n);
        n = next;
    }
    Length = 0;
    Head = 0;
}
#endif
