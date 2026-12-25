#include "common.h"
#include "bx/memory.h"
#include "bx/memnew.h"
#include "camera/cameraalgolist.h"
#include "camera/cameraalgorithms.h"

//100%
INCLUDE_ASM("camera/cameraalgolist", __15cCameraAlgoList);
#ifdef SKIP_ASM
cCameraAlgoList::cCameraAlgoList()
{
    Head = 0;
    Length = 0;
}
#endif

//100%
INCLUDE_ASM("camera/cameraalgolist", _$_15cCameraAlgoList);
#ifdef SKIP_ASM
cCameraAlgoList::~cCameraAlgoList()
{
    removeAll();
}
#endif

//100%
INCLUDE_ASM("camera/cameraalgolist", insert__15cCameraAlgoListP16cCameraAlgorithmfb);
#ifdef SKIP_ASM
/** Puts an algorithm in front and snaps it. A blendRate of 1 cuts to it. */
void cCameraAlgoList::insert(cCameraAlgorithm* algo, float blendRate, bool deleteAlgorithmOnDestruction)
{
    algo->snapCurrent();
    cCameraAlgoListNode* node =
        new ("Algorithm List Node", 0x20000000, 0) cCameraAlgoListNode(deleteAlgorithmOnDestruction);
    node->Algorithm = algo;
    node->Prev = 0;
    node->Next = 0;
    node->Weight = blendRate == 1.0f ? 1.0f : 0.0f;
    node->BlendRate = blendRate;
    if (Head != 0)
        Head->Prev = node;
    node->Next = Head;
    Head = node;
    Length++;
}
#endif

//100%
INCLUDE_ASM("camera/cameraalgolist", remove__15cCameraAlgoListP19cCameraAlgoListNode);
#ifdef SKIP_ASM
/** Takes a node out, and its algorithm if the list owns it. Returns the node after it. */
cCameraAlgoListNode* cCameraAlgoList::remove(cCameraAlgoListNode* node)
{
    cCameraAlgoListNode* retNode = node->Next;
    if (node->Prev == 0)
        Head = node->Next;
    else
        node->Prev->Next = node->Next;
    if (node->Next != 0)
        node->Next->Prev = node->Prev;
    delete node;
    Length--;
    return retNode;
}
#endif

//100%
INCLUDE_ASM("camera/cameraalgolist", removeAll__15cCameraAlgoList);
#ifdef SKIP_ASM
void cCameraAlgoList::removeAll()
{
    cCameraAlgoListNode* node = Head;
    while (node != 0) {
        cCameraAlgoListNode* nextNode = node->Next;
        delete node;
        node = nextNode;
    }
    Length = 0;
    Head = 0;
}
#endif
