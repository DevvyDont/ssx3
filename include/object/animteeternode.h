#ifndef OBJECT_ANIMTEETERNODE_H
#define OBJECT_ANIMTEETERNODE_H
#pragma interface

// cAnimTeeterNode: an animated instance driven like a damped spring (a see-saw / teeter): riders pushing on its meshes
// (applyForce, slot 43) add torque about each mesh's up axis to TorqueSum; updateNode turns TorqueSum * TorqueScale,
// the spring towards PivotTime and the damping into the angular velocity W, moves the animation time CurrTime by
// AnimSpeed = W * dt (clamped to MaxAnimSpeed) and bounces it off FromTime / ToTime by BounceFactor, then runs
// cAnimNode's frame update. Node type 4. Made by MakeAnimTeeterFunc (wscript/wscriptfunc) and the replay loader. No EA
// source
// path in the preview asserts; retail methods: the object/animteeternode splat unit (0x003421A0..0x00342764) and the
// dtor / getNodeState / getAnimDir in object/all_in_one_object (0x00361400..0x00361484).
// Size 0x80: [R] cMemMan_alloc(0x80, "AnimTeeter") in cReplay_restoreObject (src/replay/frame.cpp) and
// cMemMan_alloc(0x80) in MakeAnimTeeterFunc; the ctors run cAnimNode's ctor on +0x30 and cAnimNode is 0x50
// (object/animnode.h); the replay ctor reads the 0x30-byte state into +0x0 (writeToReplayFrame writes it);
// [O] On Tour 0x84 (cAnimTeeterNodeState 0x30 at 0x00 with the same offsets; the rest is not listed); [P] preview ==
// retail for 0x0-0x3C, 0x50, 0x56.
// Bases (state first, as in every EA node): cAnimTeeterNodeState (On Tour 0x30) at 0x00, then cAnimNode (0x50,
// object/animnode.h) at 0x30. The vptr is cMoveNode's: 0x30 + 0x20 = 0x50 (ANIMTEETERNODE_VPTR); g++'s table
// _vt$15cAnimTeeterNode (the preview's name) is equated to cAnimTeeterNode_vtbl.
// Constructors (bound by asm labels): (bucket, record, tMakeAnimTeeterData*: cAnimNode's with node type 4 and no forced
// visibility - directly, no cAnimObjectNode - then the state from the data, Flags |= RootTransformDirty) and (bucket,
// cBxReplayFrame*: cAnimNode's, the 0x30-byte state, Flags |= 1). Destructor _$_15cAnimTeeterNode (the retail label
// renamed). Vtable cAnimTeeterNode_vtbl (53 slots): delta -0x44 (whole object) on 1 dtor, 12 writeToReplayFrame, 15
// updateNode, 19 getNodeState, 31 getAnimDir, 43 applyForce; 53 getAnimSpeed delta -0x30 (from the cAnimNode part);
// delta -0x14 on cAnimNode's slots (26, 27, 29, 30, 32, 33, 42, 51); the rest are cMoveNode's / cInstanceNode's.
//
// Evidence tags:
//   [R] retail ctors/dtor (src/object/animteeternode.cpp, src/object/railmodifier.cpp) and the 0x80 allocations;
//   [P] the July 2003 preview via tools/layout_xlate.py: 5 paired methods, 17 offsets, all equal to retail;
//   [U] how retail code uses the field (src/object/animteeternode.cpp and the retail asm; for the cAnimNode part also
//       cAnimNode_* with this = +0x30);
//   [O] SSX On Tour's DWARF (cAnimTeeterNodeState, tMakeAnimTeeterData, cAnimNodeState, cAnimNode, cMoveNode chain).

#include "layout.h"
#include "vtable.h"
#include "wscript/wscriptnull.h"
#include "bx/math3d.h"
#include "object/animnode.h"

struct cObjNode;
struct tInstanceRecord;
struct tModifierBlock;
struct cMeshAnimFrame;
struct tMeshVelocity;

// World-script data that makes an animated teeter (On Tour tMakeAnimTeeterData, 0x2C; same layout). [O] On Tour's
// cAnimTeeterNode(bucket, tInstanceRecord* pInstance, const tMakeAnimTeeterData* adata); [U]
// cAnimTeeterNode_cAnimTeeterNode1 (src/object/animteeternode.cpp) reads every member from TorqueScale to ToTime into
// the node members of the same
// names (MaxSpeed into MaxAnimSpeed).
struct tMakeAnimTeeterData {
    tResourceID InstId;             // 0x00 [O] tResourceID; [U] MakeAnimTeeterFunc's instance lookup (-1: the script's
                                    //      current instance)
    float TorqueScale;              // 0x04 [O]; [U] -> TorqueScale (x 1e-6)
    float BounceFactor;             // 0x08 [O]; [U] -> BounceFactor
    float MaxSpeed;                 // 0x0C [O]; [U] -> MaxAnimSpeed (/ 30 / TimerHz)
    float Spring;                   // 0x10 [O]; [U] -> Spring
    float PivotTime;                // 0x14 [O]; [U] -> PivotTime (/ 30)
    float Damp;                     // 0x18 [O]; [U] -> Damp
    int AnimSign;                   // 0x1C [O]; [U] -> AnimSign
    float FromTime;                 // 0x20 [O]; [U] FromTime's rate setup
    float ToTime;                   // 0x24 [O]; [U] ToTime's rate setup
    WScriptNullType null;           // 0x28 [O]

    tMakeAnimTeeterData() {}
    tMakeAnimTeeterData(tResourceID _InstId, float _TorqueScale, float _BounceFactor, float _MaxSpeed,
                        float _Spring, float _PivotTime, float _Damp, int _AnimSign, float _FromTime,
                        float _ToTime, const WScriptNullType& _null = WScriptNullType())
        : InstId(_InstId), TorqueScale(_TorqueScale), BounceFactor(_BounceFactor), MaxSpeed(_MaxSpeed),
          Spring(_Spring), PivotTime(_PivotTime), Damp(_Damp), AnimSign(_AnimSign), FromTime(_FromTime),
          ToTime(_ToTime), null(_null)
    {
    }
};

CHECK_OFFSET(tMakeAnimTeeterData, InstId, 0x00);
CHECK_OFFSET(tMakeAnimTeeterData, TorqueScale, 0x04);
CHECK_OFFSET(tMakeAnimTeeterData, BounceFactor, 0x08);
CHECK_OFFSET(tMakeAnimTeeterData, MaxSpeed, 0x0C);
CHECK_OFFSET(tMakeAnimTeeterData, Spring, 0x10);
CHECK_OFFSET(tMakeAnimTeeterData, PivotTime, 0x14);
CHECK_OFFSET(tMakeAnimTeeterData, Damp, 0x18);
CHECK_OFFSET(tMakeAnimTeeterData, AnimSign, 0x1C);
CHECK_OFFSET(tMakeAnimTeeterData, FromTime, 0x20);
CHECK_OFFSET(tMakeAnimTeeterData, ToTime, 0x24);
CHECK_OFFSET(tMakeAnimTeeterData, null, 0x28);
CHECK_SIZE(tMakeAnimTeeterData, 0x2C);

struct t4Vector;
struct tIntersectInfo;

// The teeter's spring state, in front of its cAnimNode (On Tour class cAnimTeeterNodeState, 0x30, same offsets; [R]
// the replay ctor reads these 0x30 bytes, writeToReplayFrame writes them, getNodeState returns them).
struct cAnimTeeterNodeState {
    float TorqueSum;                // 0x00 [O]; [P]; [R] ctor1 0 (sw $0); [U] applyForce adds each push's torque,
                                    //      updateNode uses it and clears it (lwc1/swc1)
    float AnimSpeed;                // 0x04 [O]; [P]; [R] ctor1 0; [U] updateNode = W * dt clamped to MaxAnimSpeed;
                                    //      getAnimSpeed / getAnimDir read it (lwc1)
    float TorqueScale;              // 0x08 [O]; [P]; [R] ctor1 data TorqueScale (+0x4) * 1e-6; [U] updateNode, its sign
                                    //      flips the lever arm in applyForce (lwc1)
    float BounceFactor;             // 0x0C [O]; [P]; [R] ctor1 data BounceFactor (+0x8); [U] updateNode scales W at the
                                    //      limits
    float FromTime;                 // 0x10 [O]; [P]; [R] ctor1 data FromTime (+0x20) / 30, or the animation's start
                                    //      time when negative; [U] updateNode lower limit, getAnimSpeed
    float ToTime;                   // 0x14 [O]; [P]; [R] ctor1 data ToTime (+0x24) / 30, or the model's animation
                                    //      length (+0x14) when negative; [U] updateNode upper limit, getAnimSpeed
    float MaxAnimSpeed;             // 0x18 [O]; [P]; [R] ctor1 data MaxSpeed (+0xC) / 30 / frame rate; [U] updateNode
                                    //      clamps AnimSpeed
    float Damp;                     // 0x1C [O]; [P]; [R] ctor1 data Damp (+0x18); [U] updateNode
    float Spring;                   // 0x20 [O]; [P]; [R] ctor1 data Spring (+0x10); [U] updateNode
    float PivotTime;                // 0x24 [O]; [P]; [R] ctor1 data PivotTime (+0x14) / 30; [U] updateNode (spring
                                    //      rest)
    float W;                        // 0x28 [O]; [P]; [R] ctor1 0 (sw $0); [U] updateNode integrates it (lwc1/swc1)
    int AnimSign;                   // 0x2C [O]; [R] ctor1 data AnimSign (+0x1C) (sw); [U] applyForce: bit i flips the
                                    //      lever arm of mesh i ((AnimSign >> mesh) & 1, lw)
};

CHECK_OFFSET(cAnimTeeterNodeState, TorqueSum, 0x00);
CHECK_OFFSET(cAnimTeeterNodeState, AnimSpeed, 0x04);
CHECK_OFFSET(cAnimTeeterNodeState, TorqueScale, 0x08);
CHECK_OFFSET(cAnimTeeterNodeState, BounceFactor, 0x0C);
CHECK_OFFSET(cAnimTeeterNodeState, FromTime, 0x10);
CHECK_OFFSET(cAnimTeeterNodeState, ToTime, 0x14);
CHECK_OFFSET(cAnimTeeterNodeState, MaxAnimSpeed, 0x18);
CHECK_OFFSET(cAnimTeeterNodeState, Damp, 0x1C);
CHECK_OFFSET(cAnimTeeterNodeState, Spring, 0x20);
CHECK_OFFSET(cAnimTeeterNodeState, PivotTime, 0x24);
CHECK_OFFSET(cAnimTeeterNodeState, W, 0x28);
CHECK_OFFSET(cAnimTeeterNodeState, AnimSign, 0x2C);
CHECK_SIZE(cAnimTeeterNodeState, 0x30);

struct cAnimTeeterNode : public cAnimTeeterNodeState, public cAnimNode {
    // cAnimNode (object/animnode.h, 0x50) at +0x30: cAnimNodeState 0x30, cMoveNode 0x44, its vptr at 0x50 holds [R]
    // cAnimTeeterNode_vtbl (both ctors, the dtor); [P] 0x50. Notes on the bases' fields:
    //   CurrTime: [P] 0x30; [U] updateNode advances and clamps it, getAnimSpeed reads it
    //   CacheTime / FrameStart / FrameEnd: [U] updateNode = CurrTime / the previous CurrTime / the new one (swc1)
    //   ObjNodeType: [R] node type 4 (cAnimNode's ctor)
    //   Flags: [P] 0x56 bit 0 = RootTransformDirty; [R] both ctors set bit 0; [U] updateNode sets bit 0 (lhu/sh)
    //   Instance: [U] applyForce reads its model's (+0x80) mesh table
    //   AnimFrames: [U] ctor1 tests it and reads the first frame's start time (cAnimFrame_getStartTime, lw 0x78)

    // Methods bound to their retail symbols by asm labels; overrides take the base virtuals' signatures.
    cAnimTeeterNode(int bucket, tInstanceRecord* pInstance, const tMakeAnimTeeterData* adata)
        __asm__("cAnimTeeterNode_cAnimTeeterNode1");
    cAnimTeeterNode(int bucket, cBxReplayFrame* data) __asm__("cAnimTeeterNode_cAnimTeeterNode");
    virtual ~cAnimTeeterNode();   // 1; g++'s own symbol _$_15cAnimTeeterNode (the retail label renamed)
    virtual void writeToReplayFrame(cBxReplayFrame* data) __asm__("cAnimTeeterNode_writeToReplayFrame");    // 12
    virtual bool updateNode() __asm__("cAnimTeeterNode_updateNode");                                       // 15
    virtual void* getNodeState() __asm__("cAnimTeeterNode_getNodeState__FPv");                             // 19
    virtual int getAnimDir() const __asm__("cAnimTeeterNode_getAnimDir");                                  // 31
    virtual void applyForce(const tIntersectInfo& intInfo, const t4Vector& force)
        __asm__("cAnimTeeterNode_applyForce");                                                             // 43
    virtual float getAnimSpeed() __asm__("cAnimTeeterNode_getAnimSpeed");                                  // 53
};

CHECK_SIZE(cAnimTeeterNode, 0x80);
RETAIL_VTABLE_ALIAS("_vt$15cAnimTeeterNode", "cAnimTeeterNode_vtbl")
#define ANIMTEETERNODE_VPTR (0x30 + ANIMNODE_VPTR)   // where cAnimTeeterNode's vptr sits (0x50)

#endif /* OBJECT_ANIMTEETERNODE_H */
