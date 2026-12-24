#ifndef OBJECT_ANIMDELTANODE_H
#define OBJECT_ANIMDELTANODE_H
#pragma interface

// cAnimDeltaNode: a cAnimObjectNode that only plays as far as a time budget allows: world-script signal 140 adds
// arg / 30 seconds to Delta, and while Delta > 0 (and the start Delay is over) updateNode runs cAnimObjectNode's update
// and spends |AnimSpeed| of Delta per frame; AnimActive follows Delta > 0. Other signals go to cAnimObjectNode::signal.
// Node type 2. Made by MakeAnimDeltaFunc (wscript/wscriptfunc; tMakeAnimDeltaData has tMakeAnimObjectData's layout)
// and the
// replay loader. No EA source path in the preview asserts; retail methods: the object/animdeltanode splat unit
// (0x00359228..0x0035945C) and the dtor / getNodeState in object/all_in_one_object (0x00361DE0, 0x00361E08).
// Size 0x70: [R] cMemMan_alloc(0x70, "AnimDelta") in cReplay_restoreObject (src/replay/frame.cpp) and
// cMemMan_alloc(0x70) in MakeAnimDeltaFunc; cAnimObjectNode is 0x6C (object/animobject.h) and Delta follows at 0x6C
// (the replay ctor reads 4 bytes there after cAnimObjectNode's; writeToReplayFrame writes them);
// [O] On Tour 0x6C (Delta 0x68: its cAnimObjectNode is 0x68); [P] the preview has Delta at 0x68 (+ 4 in retail,
// tools/layout_xlate.py, 6 votes), its other offsets equal retail.
// Base: cAnimObjectNode (0x00-0x6C, object/animobject.h). The vptr is its (cMoveNode's) at 0x3C; g++'s table
// _vt$14cAnimDeltaNode (the preview's name) is equated to cAnimDeltaNode_vtbl.
// Constructors (bound by asm labels): (bucket, record, tMakeAnimDeltaData*: cAnimObjectNode's with node type 2, Delta =
// 0, AnimActive = false) and (bucket, cBxReplayFrame*: cAnimObjectNode's, then Delta). Destructor _$_14cAnimDeltaNode
// (the retail label renamed; it passes its flags on to cAnimObjectNode's). Vtable cAnimDeltaNode_vtbl (53 slots): delta
// -0x30 (whole object) on 1 dtor, 12 writeToReplayFrame, 15 updateNode, 19 getNodeState, 36 signal and on the
// inherited cAnimObjectNode slots 17 isComplete, 31 getAnimDir, 34 expire; 53 getAnimSpeed delta -0x1C (from the
// cAnimNode part); delta -0x14 on cAnimNode's slots; the rest are cMoveNode's.
//
// Evidence tags:
//   [R] retail ctors/dtor (src/object/animdeltanode.cpp, src/object/railmodifier.cpp) and the 0x70 allocations;
//   [P] the July 2003 preview via tools/layout_xlate.py: 5 paired methods (0x4-0x42 equal, Delta 0x68 -> 0x6C);
//   [U] how retail code uses the field (src/object/animdeltanode.cpp and the retail asm);
//   [O] SSX On Tour's DWARF (cAnimDeltaNode : cAnimObjectNode { float Delta; }, the cAnimObjectNode chain).

#include "layout.h"
#include "vtable.h"
#include "bx/math3d.h"
#include "wscript/wscriptnull.h"
#include "object/animobject.h"

struct cObjNode;
struct tInstanceRecord;
struct tModifierBlock;
struct cMeshAnimFrame;
struct tMeshVelocity;

struct cBxReplayFrame;

// World-script data that makes an anim delta node (On Tour tMakeAnimDeltaData, 0x2C: tMakeAnimObjectData's fields,
// object/animobject.h). [R] MakeAnimDeltaFunc (wscript/wscriptfunc) builds its static defaults (InstId -1, Type 1,
// FromTime
// -1, ToTime -1, Speed 30, StartTime -1) and copies them into the block the script arguments fill; [U]
// cAnimDeltaNode_cAnimDeltaNode1 passes it to cAnimObjectNode_cAnimObjectNode1.
struct tMakeAnimDeltaData {
    tResourceID InstId;             // 0x00 [O] tResourceID; [R] -1 = the script's current instance
    int Type;                       // 0x04 [O]
    int Dir;                        // 0x08 [O]
    float FromTime;                 // 0x0C [O]
    float ToTime;                   // 0x10 [O]
    float Speed;                    // 0x14 [O]
    float SpeedRange;               // 0x18 [O]
    float StartTime;                // 0x1C [O]
    int RandomStart;                // 0x20 [O]
    int ForceVisible;               // 0x24 [O]
    WScriptNullType null;           // 0x28 [O]

    tMakeAnimDeltaData() {}
    tMakeAnimDeltaData(tResourceID _InstId, int _Type, int _Dir, float _FromTime, float _ToTime, float _Speed,
                       float _SpeedRange, float _StartTime, int _RandomStart, int _ForceVisible,
                       const WScriptNullType& _null = WScriptNullType())
        : InstId(_InstId), Type(_Type), Dir(_Dir), FromTime(_FromTime), ToTime(_ToTime), Speed(_Speed),
          SpeedRange(_SpeedRange), StartTime(_StartTime), RandomStart(_RandomStart), ForceVisible(_ForceVisible),
          null(_null)
    {
    }
};

CHECK_OFFSET(tMakeAnimDeltaData, InstId, 0x00);
CHECK_OFFSET(tMakeAnimDeltaData, Type, 0x04);
CHECK_OFFSET(tMakeAnimDeltaData, Dir, 0x08);
CHECK_OFFSET(tMakeAnimDeltaData, FromTime, 0x0C);
CHECK_OFFSET(tMakeAnimDeltaData, ToTime, 0x10);
CHECK_OFFSET(tMakeAnimDeltaData, Speed, 0x14);
CHECK_OFFSET(tMakeAnimDeltaData, SpeedRange, 0x18);
CHECK_OFFSET(tMakeAnimDeltaData, StartTime, 0x1C);
CHECK_OFFSET(tMakeAnimDeltaData, RandomStart, 0x20);
CHECK_OFFSET(tMakeAnimDeltaData, ForceVisible, 0x24);
CHECK_OFFSET(tMakeAnimDeltaData, null, 0x28);
CHECK_SIZE(tMakeAnimDeltaData, 0x2C);

struct cAnimDeltaNode : public cAnimObjectNode {
    // cAnimObjectNode (object/animobject.h, 0x6C) at 0x00: its vptr at 0x3C holds [R] cAnimDeltaNode_vtbl (both ctors,
    // the dtor). cAnimDeltaNode's notes on its bases' fields:
    //   AnimActive: [P] 0x4; [R] ctor1 false (sw $0); [U] updateNode = Delta > 0 (sw 1 / sw $0)
    //   AnimComplete / Delay: [P] 0x8 / 0xC; [U] updateNode tests AnimComplete and counts Delay down while Delta <= 0
    //   AnimSpeed: [P] 0x10; [U] updateNode spends |AnimSpeed| of Delta (lwc1, abs.s)
    //   FrameStart / FrameEnd: [P] 0x24 / 0x28; [U] updateNode 1e10 (swc1)
    //   Flags: [P] 0x42 bit 0 = RootTransformDirty; [U] updateNode sets bit 0 (lhu/sh)
    // The signal that adds to Delta (name ours): [U] signal adds its argument / 30 to Delta and passes any other signal
    // to cAnimObjectNode_signal.
    enum { kAnimDeltaSignal_AddDelta = 140 };
    // --- cAnimDeltaNode (On Tour 0x68, + 4 here)
    float Delta;                    // 0x6C [O]; [P] preview 0x68; [R] ctor1 0 (sw $0); the replay ctor reads 4 bytes;
                                    //      [U] updateNode spends it (lwc1/swc1, clamps at 0), signal 140 adds arg / 30

    // Methods bound to their retail symbols by asm labels; overrides take the base virtuals' signatures.
    cAnimDeltaNode(int bucket, tInstanceRecord* pInstance, const tMakeAnimDeltaData* adata)
        __asm__("cAnimDeltaNode_cAnimDeltaNode1");
    cAnimDeltaNode(int bucket, cBxReplayFrame* data) __asm__("cAnimDeltaNode_cAnimDeltaNode");
    virtual ~cAnimDeltaNode();   // 1; g++'s own symbol _$_14cAnimDeltaNode (the retail label renamed)
    virtual void writeToReplayFrame(cBxReplayFrame* data) __asm__("cAnimDeltaNode_writeToReplayFrame");     // 12
    virtual bool updateNode() __asm__("cAnimDeltaNode_updateNode");                                        // 15
    virtual void* getNodeState() __asm__("cAnimDeltaNode_getNodeState__FPv");                              // 19
    virtual void signal(int id, float signalArg) __asm__("cAnimDeltaNode_signal");                         // 36
};

CHECK_OFFSET(cAnimDeltaNode, Delta, 0x6C);
CHECK_SIZE(cAnimDeltaNode, 0x70);
RETAIL_VTABLE_ALIAS("_vt$14cAnimDeltaNode", "cAnimDeltaNode_vtbl")

#endif /* OBJECT_ANIMDELTANODE_H */
