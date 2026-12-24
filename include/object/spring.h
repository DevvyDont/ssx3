#ifndef OBJECT_SPRING_H
#define OBJECT_SPRING_H
#pragma interface

// The spring chain under a flexible bridge (cFlexBridgeNode's Mesh) and its parameters. No vtables: a world-script
// unit can include it for tSpringData without the bridge node's vtable.

#include "layout.h"
#include "bx/math3d.h"
#include "bx/memory.h"

struct cBxReplayFrame;

// A spring's parameters (On Tour struct tSpringData, 0x20; same offsets): the head of the world script's
// tMakeFlexBridgeData (seg_1FBE38 derives it from this). [O] On Tour's cSpring::setupSpring(const tSpringData& sdata,
// float len); [U] cSpring_setupSpring (view sSpringDesc_3E08) copies LSpring .. ForceScale into cSpring's members of
// the same names, TorqueScale * 1e-6 into TorqueScale, LengthScale into Length and Width into Width.
struct tSpringData {
    float LSpring;                  // 0x00 [O]; [U] -> LSpring
    float LDamp;                    // 0x04 [O]; [U] -> LDamp
    float ASpring;                  // 0x08 [O]; [U] -> ASpring
    float ADamp;                    // 0x0C [O]; [U] -> ADamp
    float ForceScale;               // 0x10 [O]; [U] -> ForceScale
    float TorqueScale;              // 0x14 [O]; [U] * 1e-6 -> TorqueScale
    float LengthScale;              // 0x18 [O]; [U] -> Length
    int Width;                      // 0x1C [O]; [U] -> Width (the node count)

    tSpringData() {}
    tSpringData(float _LSpring, float _LDamp, float _ASpring, float _ADamp, float _ForceScale,
                float _TorqueScale, float _LengthScale, int _Width)
        : LSpring(_LSpring), LDamp(_LDamp), ASpring(_ASpring), ADamp(_ADamp), ForceScale(_ForceScale),
          TorqueScale(_TorqueScale), LengthScale(_LengthScale), Width(_Width)
    {
    }
};

CHECK_OFFSET(tSpringData, LSpring, 0x00);
CHECK_OFFSET(tSpringData, LDamp, 0x04);
CHECK_OFFSET(tSpringData, ASpring, 0x08);
CHECK_OFFSET(tSpringData, ADamp, 0x0C);
CHECK_OFFSET(tSpringData, ForceScale, 0x10);
CHECK_OFFSET(tSpringData, TorqueScale, 0x14);
CHECK_OFFSET(tSpringData, LengthScale, 0x18);
CHECK_OFFSET(tSpringData, Width, 0x1C);
CHECK_SIZE(tSpringData, 0x20);

// A chain of damped linear + angular springs (On Tour cSpring = cSpringState 0x24 + Nodes; no vptr). EA's
// object/spring.cpp (src/object/spring.cpp: cSpring_cSpring__FPv, cSpring_cSpring1 (replay), cSpring::~cSpring,
// cSpring_setupSpring, cSpring_setupNodes, cSpring_update, cSpring_writeToReplayFrame). [U] cSpring_setupSpring
// stores 0x0..0x24; writeToReplayFrame writes the 0x24-byte state, then Width * 0x50 bytes of Nodes.
// One node of a cSpring (On Tour struct tSpringNode, 0x50). [R] cSpring's setupSpring allocates Width x 0x50
// ("SpringNodes"); [U] cFlexBridgeNode_applyForce adds into F / T (view sSeg_6E38: force 0x30, torque 0x40),
// cFlexBridgeNode_updateGrid reads P / O (view sFlexNode_75D8: pos 0x00, angle 0x20).
struct tSpringNode {
    t4Vector P;                     // 0x00 [O]
    t4Vector V;                     // 0x10 [O]
    float O;                        // 0x20 [O]; [U] updateGrid
    float W;                        // 0x24 [O]
    char unk_028[0x8];              // 0x28 padding (F is 16-byte aligned)
    t4Vector F;                     // 0x30 [O]; [U] applyForce
    float T;                        // 0x40 [O]; [U] applyForce
    char unk_044[0xC];              // 0x44 padding
};

CHECK_OFFSET(tSpringNode, P, 0x00);
CHECK_OFFSET(tSpringNode, V, 0x10);
CHECK_OFFSET(tSpringNode, O, 0x20);
CHECK_OFFSET(tSpringNode, W, 0x24);
CHECK_OFFSET(tSpringNode, F, 0x30);
CHECK_OFFSET(tSpringNode, T, 0x40);
CHECK_SIZE(tSpringNode, 0x50);


struct cSpring {
    int Width;                      // 0x00 [O]; [U] setupSpring (sw), setupNodes / update loop bounds (lw);
                                    //      cFlexBridgeNode grid size (lw 0x50)
    float LSpring;                  // 0x04 [O]; [U] setupSpring, update (lwc1)
    float LDamp;                    // 0x08 [O]; [U] setupSpring, update
    float ASpring;                  // 0x0C [O]; [U] setupSpring, update
    float ADamp;                    // 0x10 [O]; [U] setupSpring, update
    float ForceScale;               // 0x14 [O]; [U] setupSpring; cFlexBridgeNode_applyForce (lwc1 0x64)
    float TorqueScale;              // 0x18 [O]; [U] setupSpring; cFlexBridgeNode_applyForce (lwc1 0x68)
    float Length;                   // 0x1C [O]; [U] setupSpring, update
    float SegLen;                   // 0x20 [O]; [U] setupSpring, update
    tSpringNode* Nodes;             // 0x24 [O]; [U] setupSpring allocates Width 0x50-byte nodes ("SpringNodes"),
                                    //      setupNodes / update walk them; the cFlexBridgeNode methods read +0x74

    // Methods bound to their retail symbols by asm labels.
    cSpring() __asm__("cSpring_cSpring__FPv");
    cSpring(cBxReplayFrame* stream) __asm__("cSpring_cSpring1");
    void setupSpring(tSpringData* sdata, float len) __asm__("cSpring_setupSpring");
    void setupNodes() __asm__("cSpring_setupNodes");
    void update() __asm__("cSpring_update");
    void writeToReplayFrame(cBxReplayFrame* stream) __asm__("cSpring_writeToReplayFrame");

    // Destructor: g++ 2.95 names its symbol itself (_$_<n>cX).
    ~cSpring();
    static void operator delete(void* p) { operator_delete((int*)p); }
};

CHECK_OFFSET(cSpring, Width, 0x00);
CHECK_OFFSET(cSpring, LSpring, 0x04);
CHECK_OFFSET(cSpring, LDamp, 0x08);
CHECK_OFFSET(cSpring, ASpring, 0x0C);
CHECK_OFFSET(cSpring, ADamp, 0x10);
CHECK_OFFSET(cSpring, ForceScale, 0x14);
CHECK_OFFSET(cSpring, TorqueScale, 0x18);
CHECK_OFFSET(cSpring, Length, 0x1C);
CHECK_OFFSET(cSpring, SegLen, 0x20);
CHECK_OFFSET(cSpring, Nodes, 0x24);
CHECK_SIZE(cSpring, 0x28);

#endif /* OBJECT_SPRING_H */
