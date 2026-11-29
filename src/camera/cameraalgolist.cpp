#include "common.h"
#include "vtable.h"
#include "camera/cameraalgolist.h"
#include "camera/cameraalgorithms.h"

//100%
INCLUDE_ASM("camera/cameraalgolist", cCameraAlgoList_insert);
#ifdef SKIP_ASM
extern "C" void* cMemMan_alloc(int size, const char* tag, unsigned int flags, int d);
extern char str_Algorithm_List_Node[];

class cCamAlgoK2 {
public:
    char pad_0x00[0x10];
    // vptr at 0x10
    virtual void v01();
    virtual void v02();
    virtual void v03();
    virtual int snapCurrent();
};

struct sAlgoNodeK2 {
    cCamAlgoK2* algo;   // 0x0
    float weight;       // 0x4
    float target;       // 0x8
    int pad_0C;
    sAlgoNodeK2* prev;  // 0x10
    sAlgoNodeK2* next;  // 0x14
    int owned;          // 0x18
};

struct sAlgoListK2 {
    sAlgoNodeK2* head;
    int count;
};

/**
 * Adds a camera algorithm to the front of an algorithm list with a target blend weight.
 *
 * Calls the algorithm's virtual at slot 4 first (empty in cCameraAlgorithm, cLookAtChaseAlgorithm_snapCurrent in
 * cLookAtChaseAlgorithm). It then allocates an "Algorithm List Node" whose current weight is 1 when @p w is
 * exactly 1 and 0 otherwise, with @p w as its target weight, pushes it on the front and bumps the count.
 *
 * @param list   the algorithm list
 * @param algo   algorithm to add
 * @param owned  nonzero if removing the node should also destroy the algorithm
 * @param w      target weight
 */
extern "C" void cCameraAlgoList_insert(cCameraAlgoList* list, cCamAlgoK2* algo, int owned, float w)
{
    algo->snapCurrent();
    sAlgoNodeK2* n = (sAlgoNodeK2*)cMemMan_alloc(0x1C, str_Algorithm_List_Node, 0x20000000, 0);
    n->owned = owned;
    n->algo = algo;
    n->prev = 0;
    n->next = 0;
    if (w == 1.0f)
        n->weight = 1.0f;
    else
        n->weight = 0.0f;
    sAlgoNodeK2* oldHead = (sAlgoNodeK2*)list->Head;
    n->target = w;
    if (oldHead != 0)
        oldHead->prev = n;
    sAlgoNodeK2* old = (sAlgoNodeK2*)list->Head;
    list->Head = (cCameraAlgoListNode*)n;
    list->Length++;
    n->next = old;
}
#endif

//100%
INCLUDE_ASM("camera/cameraalgolist", cCameraAlgoList_remove);
#ifdef SKIP_ASM
void operator_delete(int* ptr);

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
void operator_delete(int* ptr);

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

