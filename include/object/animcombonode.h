#ifndef OBJECT_ANIMCOMBONODE_H
#define OBJECT_ANIMCOMBONODE_H
#pragma interface

// cAnimComboNode: an animated world object (cAnimObjectNode) that, on signal 130, freezes its current mesh matrices
// (ComboXform) and plays a second time range on top of them (FromTime2..ToTime2 at AnimSpeed2), optionally stopping
// there. Built by the world script's MakeAnimComboFunc (src/seg/seg_1FBE38.cpp) and the replay loader. No EA source
// path in the preview's asserts (its siblings are in object/animnode.cpp); retail methods are in the
// object/multiparticle splat unit (0x358C80..0x359224) plus getNodeState/getAnimDir in object/railmodifier
// (0x361D88, 0x361D90).
// Size 0x88: retail cMemMan_alloc(0x88, "AnimCombo") in MakeAnimComboFunc and cReplay_restoreObject; On Tour 0x88.
//
// EA's node classes put each class's state block (cXxxNodeState, a base listed before the node base) in front of the
// node, so the chain cAnimComboNode -> cAnimObjectNode -> cAnimNode -> cMoveNode lays out as:
//   0x00 cAnimComboNodeState (0x18)   0x18 cAnimObjectNode = cAnimObjectNodeState (0x1C) + cAnimNode
//   0x34 cAnimNode = cAnimNodeState (0x14) + cMoveNode   0x48 cMoveNode (0x2C, object/movenode.h)
//   0x74 cAnimNode's own members      0x84 cAnimComboNode's own member
// [R] the ctors build cAnimObjectNode on +0x18, store the vtable at +0x54 (ANIMCOMBONODE_VPTR), the replay ctor and
// writeToReplayFrame move 0x18 bytes at +0x0, cacheFrame calls cAnimNode's on +0x34, updateIntersectInfo/loseFocus call
// cMoveNode/cInstanceNode methods on +0x48; the vtable cAnimComboNode_vtbl (g++'s _vt$14cAnimComboNode, the preview's
// name, equated to it) gives cAnimComboNode's slots delta -0x48, cAnimObjectNode's -0x30 and cAnimNode's -0x14 (from
// the cMoveNode part). getNodeState returns this (the state block). Retail bools are words except
// cAnimComboNodeState's chars, so cAnimObjectNodeState is 0x1C (On Tour 0x14) and cObjNode has its extra leading word:
// cAnimNode starts at 0x34 (On Tour 0x2C), cMoveNode at 0x48 (0x40), cAnimNode's own members at 0x74 (0x68) and
// ComboXform at 0x84 (0x80; On Tour pads cAnimObjectNode from 0x64 to 0x68, retail has no gap). Every retail offset is
// placed by [R]/[U] evidence.
// Evidence tags:
//   [R] retail ctors cAnimComboNode_cAnimComboNode1 (bucket, record, tMakeAnimComboData*; it stays C, a FAKEMATCH) and
//       cAnimComboNode_cAnimComboNode (replay), destructor _$_14cAnimComboNode (the retail label renamed), the 0x88
//       allocation;
//   [P] preview offsets via tools/layout_xlate.py: preview == retail up to 0x5A, preview 0x78/0x80 -> retail 0x7C/0x84
//       (no accessors);
//   [U] how retail code uses the field (src/object/multiparticle.cpp, railmodifier.cpp and the retail asm; for the base
//       parts also cAnimObjectNode_* (this = +0x18) and cAnimNode_* (this = +0x34));
//   [O] SSX On Tour's DWARF (cAnimComboNodeState, cAnimObjectNodeState, cAnimNodeState, cAnimNode, cAnimComboNode).

#include "layout.h"
#include "wscript/wscriptnull.h"
#include "bx/math3d.h"
#include "object/animobject.h"

struct cObjNode;
struct tInstanceRecord;
struct tModifierBlock;
struct cMeshAnimFrame;
struct tMeshVelocity;

// World-script data that makes an animation combo node (On Tour tMakeAnimComboData, 0x3C; same offsets): On Tour's
// tMakeAnimObjectData fields (0x00..0x27) followed by the second phase. [O] On Tour's cAnimComboNode(cBucketList*,
// tInstanceRecord*, const tMakeAnimComboData*); [U] cAnimComboNode_cAnimComboNode1 (view sMPDesc8C80) passes it to
// cAnimObjectNode_cAnimObjectNode1, which reads Type .. ForceVisible (object/animobject.h), then sets FromTime2 /
// ToTime2 / AnimSpeed2 / Stop / StopInPlace from the second-phase fields.
struct tMakeAnimComboData {
    unsigned int InstId;            // 0x00 [O] tResourceID; [U] MakeAnimComboFunc's instance lookup (-1: the script's
                                    //      current instance)
    int Type;                       // 0x04 [O]; [U] cAnimObjectNode ctor: -> AnimType
    int Dir;                        // 0x08 [O]; [U] cAnimObjectNode ctor: 1 negates AnimSpeed
    float FromTime;                 // 0x0C [O]; [U] cAnimObjectNode ctor: / 30 -> FromTime
    float ToTime;                   // 0x10 [O]; [U] cAnimObjectNode ctor: / 30 -> ToTime; combo ctor: FromTime2's
                                    //      fallback
    float Speed;                    // 0x14 [O]; [U] cAnimObjectNode ctor: AnimSpeed
    float SpeedRange;               // 0x18 [O]; [U] cAnimObjectNode ctor: AnimSpeed's random range
    float StartTime;                // 0x1C [O]; [U] cAnimObjectNode ctor: CurrTime
    int RandomStart;                // 0x20 [O]; [U] cAnimObjectNode ctor: CurrTime = AIrandf(From, To)
    int ForceVisible;               // 0x24 [O]; [U] cAnimObjectNode ctor: passed to cAnimNode_cAnimNode
    float FromTime2;                // 0x28 [O]; [U] / 30 -> FromTime2 (< 0: ToTime / 30)
    float ToTime2;                  // 0x2C [O]; [U] / 30 -> ToTime2 (< 0: the model's m_fAnimTime)
    float Speed2;                   // 0x30 [O]; [U] / 30 / TimerHz -> AnimSpeed2
    int Stop;                       // 0x34 [O]; [U] != 0 -> Stop, < 0 -> StopInPlace
    WScriptNullType null;           // 0x38 [O]
    char unk_039[0x3];              // 0x39 padding
};

CHECK_OFFSET(tMakeAnimComboData, InstId, 0x00);
CHECK_OFFSET(tMakeAnimComboData, Type, 0x04);
CHECK_OFFSET(tMakeAnimComboData, Dir, 0x08);
CHECK_OFFSET(tMakeAnimComboData, FromTime, 0x0C);
CHECK_OFFSET(tMakeAnimComboData, ToTime, 0x10);
CHECK_OFFSET(tMakeAnimComboData, Speed, 0x14);
CHECK_OFFSET(tMakeAnimComboData, SpeedRange, 0x18);
CHECK_OFFSET(tMakeAnimComboData, StartTime, 0x1C);
CHECK_OFFSET(tMakeAnimComboData, RandomStart, 0x20);
CHECK_OFFSET(tMakeAnimComboData, ForceVisible, 0x24);
CHECK_OFFSET(tMakeAnimComboData, FromTime2, 0x28);
CHECK_OFFSET(tMakeAnimComboData, ToTime2, 0x2C);
CHECK_OFFSET(tMakeAnimComboData, Speed2, 0x30);
CHECK_OFFSET(tMakeAnimComboData, Stop, 0x34);
CHECK_OFFSET(tMakeAnimComboData, null, 0x38);
CHECK_SIZE(tMakeAnimComboData, 0x3C);

struct cBxReplayFrame;
struct tIntersectInfo;

// The combo's second-range state, in front of its cAnimObjectNode (On Tour class cAnimComboNodeState, 0x18; the
// replay ctor / writeToReplayFrame move these 0x18 bytes, getNodeState returns them).
struct cAnimComboNodeState {
    float AnimSpeed2;               // 0x00 [O]; [R] ctor: Speed2 / 30 / frame rate; [U] updateNode adds it to
                                    //       CurrTime2, getAnimDir tests its sign while AnimActive2
    float CurrTime2;                // 0x04 [O]; [R] ctor 0 (sw $0); [U] updateNode advances/clamps it, signal sets it
                                    //       to FromTime2
    float FromTime2;                // 0x08 [O]; [R] ctor: FromTime2 / 30 (or ToTime when negative); [U] signal reads it
    float ToTime2;                  // 0x0C [O]; [R] ctor: ToTime2 / 30 (or the animation length); [U] updateNode: end
                                    //       of the range
    float ComboTime;                // 0x10 [O]; [U] signal stores cAnimNodeState::CacheTime (+0x38) into it
    char AnimActive2;               // 0x14 [O] char; [R] ctor 0 (sb); [U] signal sets 1, updateNode clears it at the
                                    //       end; cacheFrame/getAnimDir/updateNode test it (lb)
    char AnimComplete2;             // 0x15 [O] char; [R] ctor 0; [U] updateNode sets it when Stop; loseFocus/cacheFrame
                                    //       test it
    char Stop;                      // 0x16 [O] char; [R] ctor: Stop != 0; [U] updateNode
    char StopInPlace;               // 0x17 [O] char; [R] ctor: Stop < 0; [U] cacheFrame
};

CHECK_OFFSET(cAnimComboNodeState, AnimSpeed2, 0x00);
CHECK_OFFSET(cAnimComboNodeState, CurrTime2, 0x04);
CHECK_OFFSET(cAnimComboNodeState, FromTime2, 0x08);
CHECK_OFFSET(cAnimComboNodeState, ToTime2, 0x0C);
CHECK_OFFSET(cAnimComboNodeState, ComboTime, 0x10);
CHECK_OFFSET(cAnimComboNodeState, AnimActive2, 0x14);
CHECK_OFFSET(cAnimComboNodeState, AnimComplete2, 0x15);
CHECK_OFFSET(cAnimComboNodeState, Stop, 0x16);
CHECK_OFFSET(cAnimComboNodeState, StopInPlace, 0x17);
CHECK_SIZE(cAnimComboNodeState, 0x18);

struct cAnimComboNode : public cAnimComboNodeState, public cAnimObjectNode {
    // cAnimObjectNode (object/animobject.h, 0x6C) at +0x18: cAnimObjectNodeState 0x18, cAnimNode 0x34 (cMoveNode at
    // 0x48), its vptr at 0x54 holds [R] cAnimComboNode_vtbl (both ctors and the dtor). Notes on the bases' fields:
    //   AnimType: [U] cAnimObjectNode's ctor / signal sh, updateNode lh
    //   Delay: [U] updateNode counts it down (lw/sw)
    //   AnimSpeed: [U] getAnimDir tests its sign
    //   CurrTime: [U] updateNode copies it to FrameStart / FrameEnd
    //   CacheTime: [U] signal copies it to ComboTime
    //   FrameStart / FrameEnd: [U] updateNode stores 1e10 / CurrTime
    //   ObjNodeType: [P] getType (lh 0x58); [R] node type 3 (passed to cAnimObjectNode)
    //   Flags: [U] updateNode sets bit 0 (lhu/sh 0x5A)
    //   SortIndex: [P] getSortIndex (0x5C)
    //   Instance: [P] getInstance (0x60); [U] setComboXform/cacheFrame read its model (+0x80)
    //   NumAnimMeshes: [U] ctors size ComboXform by it (n << 6), setComboXform returns when <= 0
    //   AnimFrames: [U] cacheFrame tests it and transforms each frame (0xD0 each); setComboXform copies each frame's
    //       matrix (+0x90)
    // The signal that starts the second time range (name ours): [U] signal handles it and passes any other signal to
    // cAnimObjectNode_signal.
    enum { kAnimComboSignal_Start2 = 130 };
    // --- cAnimComboNode
    t4Matrix* ComboXform;           // 0x84 [O]; [R] ctors: operator new(NumAnimMeshes * 0x40, "ComboXform"); dtor frees
                                    //       it; [U] setComboXform fills it, cacheFrame applies it
                                    //       (cMeshAnimFrame_transform)

    // Methods bound to their retail symbols by asm labels; overrides take the base virtuals' signatures.
    cAnimComboNode(int bucket, tInstanceRecord* pInstance, const tMakeAnimComboData* adata)
        __asm__("cAnimComboNode_cAnimComboNode1");   // its definition stays C (a FAKEMATCH)
    cAnimComboNode(int bucket, cBxReplayFrame* data) __asm__("cAnimComboNode_cAnimComboNode");
    virtual ~cAnimComboNode();   // 1; g++'s own symbol _$_14cAnimComboNode (the retail label renamed)
    virtual void writeToReplayFrame(cBxReplayFrame* data) __asm__("cAnimComboNode_writeToReplayFrame");     // 12
    virtual bool updateNode() __asm__("cAnimComboNode_updateNode");                                        // 15
    virtual void* getNodeState() __asm__("cAnimComboNode_getNodeState__FPv");                              // 19
    virtual int getAnimDir() const __asm__("cAnimComboNode_getAnimDir");                                   // 31
    virtual void loseFocus() __asm__("cAnimComboNode_loseFocus");                                          // 35
    virtual void signal(int msg, float value) __asm__("cAnimComboNode_signal");                            // 36
    virtual void updateIntersectInfo(tIntersectInfo& intInfo) __asm__("cAnimComboNode_updateIntersectInfo");  // 42
    virtual void cacheFrame() __asm__("cAnimComboNode_cacheFrame");                                        // 52
    void setComboXform() __asm__("cAnimComboNode_setComboXform");
};

CHECK_OFFSET(cAnimComboNode, ComboXform, 0x84);
CHECK_SIZE(cAnimComboNode, 0x88);
__asm__("_vt$14cAnimComboNode = cAnimComboNode_vtbl");   // g++'s name for the retail vtable
#define ANIMCOMBONODE_VPTR (0x18 + ANIMOBJECTNODE_VPTR)   // where cAnimComboNode's vptr sits (0x54)

#endif /* OBJECT_ANIMCOMBONODE_H */
