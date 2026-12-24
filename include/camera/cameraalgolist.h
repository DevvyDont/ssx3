#ifndef CAMERA_CAMERAALGOLIST_H
#define CAMERA_CAMERAALGOLIST_H

// cCameraAlgoList: the algorithms a camera controller is blending, newest first.
// Where the names and offsets come from: docs/classes/camera.md.

#include "layout.h"
#include "bx/memman.h" // the global operator delete
#include "camera/cameraalgorithms.h"

struct cCameraAlgoListNode {
    cCameraAlgorithm* Algorithm;        // 0x00
    float Weight;                       // 0x04 how far it is blended in, 0 to 1
    float BlendRate;                    // 0x08 what Weight gains a tick; 1 is a cut
    float SmoothWeight;                 // 0x0C Weight on an S curve
    cCameraAlgoListNode* Prev;          // 0x10
    cCameraAlgoListNode* Next;          // 0x14
    bool m_deleteAlgorithmOnDestruction; // 0x18

    cCameraAlgoListNode(bool deleteAlgorithmOnDestruction)
    {
        m_deleteAlgorithmOnDestruction = deleteAlgorithmOnDestruction;
    }
    ~cCameraAlgoListNode()
    {
        if (Algorithm != 0 && m_deleteAlgorithmOnDestruction)
            delete Algorithm;
        Algorithm = 0;
        m_deleteAlgorithmOnDestruction = false;
    }
};

CHECK_OFFSET(cCameraAlgoListNode, Algorithm, 0x00);
CHECK_OFFSET(cCameraAlgoListNode, Weight, 0x04);
CHECK_OFFSET(cCameraAlgoListNode, BlendRate, 0x08);
CHECK_OFFSET(cCameraAlgoListNode, SmoothWeight, 0x0C);
CHECK_OFFSET(cCameraAlgoListNode, Prev, 0x10);
CHECK_OFFSET(cCameraAlgoListNode, Next, 0x14);
CHECK_OFFSET(cCameraAlgoListNode, m_deleteAlgorithmOnDestruction, 0x18);
CHECK_SIZE(cCameraAlgoListNode, 0x1C);

struct cCameraAlgoList {
    cCameraAlgoListNode* Head;          // 0x0
    int Length;                         // 0x4

    cCameraAlgoList() __asm__("cCameraAlgoList_cCameraAlgoList__FPv");
    ~cCameraAlgoList();
    void insert(cCameraAlgorithm* algo, float blendRate, bool deleteAlgorithmOnDestruction)
        __asm__("cCameraAlgoList_insert");
    cCameraAlgoListNode* remove(cCameraAlgoListNode* node) __asm__("cCameraAlgoList_remove");
    void removeAll() __asm__("cCameraAlgoList_removeAll");
};

CHECK_OFFSET(cCameraAlgoList, Head, 0x0);
CHECK_OFFSET(cCameraAlgoList, Length, 0x4);
CHECK_SIZE(cCameraAlgoList, 0x8);

#endif /* CAMERA_CAMERAALGOLIST_H */
