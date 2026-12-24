#ifndef OBJECT_ANIMOBJECT_H
#define OBJECT_ANIMOBJECT_H
#pragma interface

// cAnimObjectNode: a world object that plays its mesh animation between FromTime and ToTime at AnimSpeed, once,
// cycling or oscillating (AnimType 0/1/2), after a start delay; world-script signals 101..104 set the time, speed,
// upper and lower limit. Node type 1 (3 as cAnimComboNode). Built by the world script's MakeAnimObjectFunc
// (tMakeAnimObjectData) and the replay loader (also tActiveAvalanche_update); base of cAnimComboNode
// (object/animcombonode.h) and cAnimDeltaNode. EA's source: d:/ssx/code/source/object/animobject.cpp (preview assert
// path). Retail methods: the object/animobject splat unit (0x00341AA0..0x00342150) and the one-liners in
// object/all_in_one_object (0x00361150..0x00361198).
// Size 0x6C: [R] cMemMan_alloc(0x6C, ...) in MakeAnimObjectFunc and cReplay_restoreObject ("AnimObject"); its last base
// member (cAnimNode::MeshVelocity) is at 0x68; [O] On Tour 0x68 (its cAnimObjectNodeState is 0x14 with byte bools and
// its cObjNode 4 bytes smaller; it pads the end to 0x68, retail has no tail gap).
// Bases (state first, as in every EA node): cAnimObjectNodeState (On Tour 0x14, retail 0x1C: the two bools are words)
// at 0x00, then cAnimNode (0x50, object/animnode.h) at 0x1C. The vptr is cMoveNode's: 0x1C + 0x20 = 0x3C
// (ANIMOBJECTNODE_VPTR); g++'s table _vt$15cAnimObjectNode (the preview's name) is equated to cAnimObjectNode_vtbl.
// Constructors (bound by asm labels): (bucket, type, record, tMakeAnimObjectData*: cAnimNode's with ForceVisible,
// AnimType = data Type, FromTime/ToTime from the data (/ 30; negative = the animation's start time / length),
// CurrTime = data StartTime or AIrandf(From, To) when RandomStart, AnimSpeed from Speed/SpeedRange / 30 / frame rate
// (negated for Dir == 1), CacheTime = CurrTime, AnimActive = true, Delay = 0, AnimComplete = false, Flags |=
// RootTransformDirty) and (bucket, cBxReplayFrame*: cAnimNode's, then the 0x1C-byte state). Destructor
// _$_15cAnimObjectNode (the retail label renamed). Vtable cAnimObjectNode_vtbl (53 slots): delta -0x30 (whole object)
// on 1 dtor, 12 writeToReplayFrame, 15 updateNode, 17 isComplete, 19 getNodeState, 31 getAnimDir, 34 expire, 36 signal
// and on 53 getAnimSpeed (delta -0x1C from the cAnimNode part); delta -0x14 on the inherited cAnimNode slots; the rest
// are cMoveNode's.
//
// Evidence tags:
//   [R] retail ctors/dtor (src/object/animobject.cpp) and the 0x6C allocation;
//   [P] the July 2003 preview via tools/layout_xlate.py (no accessors observed for this class);
//   [U] how retail code uses the field (src/object/animobject.cpp, src/object/railmodifier.cpp, the retail asm;
//       for the cAnimNode part also cAnimNode_* with this = +0x1C);
//   [O] SSX On Tour's DWARF (cAnimObjectNodeState, cAnimNodeState, cAnimNode, cMoveNode chain, tMakeAnimObjectData).

#include "common.h"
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

struct tMakeAnimObjectBase;

// The animated object's play state, in front of its cAnimNode (On Tour class cAnimObjectNodeState: 0x14 with byte
// bools; retail 0x1C, its bools are words). [R] the replay ctor reads these 0x1C bytes, getNodeState returns them.
// The replay stream copies them raw (and replays can be saved), so its bools are bool32: the PS2 layout on the host.
struct cAnimObjectNodeState {
    short AnimType;                 // 0x00 [O]; [R] ctor1 sh the make-data Type (lhu +0x4); [U] updateNode switches on
                                    //      it (lh: 1 cycle, 2 oscillate, else once)
    char unk_002[0x2];              // 0x02 padding (On Tour keeps its two byte bools here)
    bool32 AnimActive;              // 0x04 [O] bool (a word here); [R] ctor1 true (sw); [U] updateNode tests it (lw)
    bool32 AnimComplete;            // 0x08 [O] bool (a word here); [R] ctor1 false (sw $0); [U] isComplete returns it,
                                    //      getAnimSpeed / updateNode test it, updateOnce sets it at the end
    int Delay;                      // 0x0C [O]; [R] ctor1 0; [U] updateNode counts it down (lw/sw); signal 100 stores
                                    //      (int)(arg * frame rate) (cvt.w.s + swc1: an int through the FPU)
    float AnimSpeed;                // 0x10 [O]; [R] ctor1 (speed / 30 / frame rate, negated for Dir 1); [U]
                                    //      getAnimSpeed/getAnimDir/update*, signal 102 sets it
    float FromTime;                 // 0x14 [O]; [R] ctor1; [U] update* (lwc1), signal 104 sets it
    float ToTime;                   // 0x18 [O]; [R] ctor1; [U] update* (lwc1), signal 103 sets it
};

CHECK_OFFSET(cAnimObjectNodeState, AnimType, 0x00);
CHECK_OFFSET(cAnimObjectNodeState, unk_002, 0x02);
CHECK_OFFSET(cAnimObjectNodeState, AnimActive, 0x04);
CHECK_OFFSET(cAnimObjectNodeState, AnimComplete, 0x08);
CHECK_OFFSET(cAnimObjectNodeState, Delay, 0x0C);
CHECK_OFFSET(cAnimObjectNodeState, AnimSpeed, 0x10);
CHECK_OFFSET(cAnimObjectNodeState, FromTime, 0x14);
CHECK_OFFSET(cAnimObjectNodeState, ToTime, 0x18);
CHECK_SIZE(cAnimObjectNodeState, 0x1C);

struct cAnimObjectNode : public cAnimObjectNodeState, public cAnimNode {
    // cAnimNode (object/animnode.h, 0x50) at +0x1C: cAnimNodeState at 0x1C, cMoveNode at 0x30, its vptr at 0x3C holds
    // [R] cAnimObjectNode_vtbl or a subclass's. cAnimObjectNode's notes on its bases' fields:
    //   CurrTime: [R] ctor1 swc1; [U] update* advance it, signal 101 sets it
    //   CacheTime: [R] ctor1 = CurrTime; [U] updateNode (swc1)
    //   FrameStart / FrameEnd: [U] updateNode (swc1); update* store the previous time in FrameEnd
    //   ObjNodeType: [R] the type arg passed to cAnimNode's ctor (1; 3 from cAnimComboNode)
    //   Flags: [R] ctor1 sets bit 0 (lhu/sh); [U] updateNode sets bit 0
    //   Instance: [U] signal 103/104 clamp to its model's (+0x80) animation length (+0x14)
    //   AnimFrames: [U] ctor1 tests it and reads the first frame's start time (cAnimFrame_getStartTime)

    // AnimType values (names ours): [U] updateNode steps kAnimType_Cycle with updateCycle (wraps at the limits),
    // kAnimType_Oscillate with updateOscillate (bounces) and anything else with updateOnce (clamps and completes);
    // signal kAnimSignal_PlayOnce sets kAnimType_Once.
    enum eAnimType { kAnimType_Once = 0, kAnimType_Cycle = 1, kAnimType_Oscillate = 2 };
    // The world-script signals signal handles (names ours): [U] cAnimObjectNode_signal sets the start delay (seconds),
    // the frame (kept inside FromTime..ToTime), the speed, ToTime, FromTime, and the play type kAnimType_Once; it
    // passes any other signal to cMoveNode_signal.
    enum eAnimSignal {
        kAnimSignal_SetDelay = 100, kAnimSignal_SetTime = 101, kAnimSignal_SetSpeed = 102, kAnimSignal_SetToTime = 103,
        kAnimSignal_SetFromTime = 104, kAnimSignal_PlayOnce = 105
    };

    // Methods bound to their retail symbols by asm labels; overrides take the base virtuals' signatures.
    cAnimObjectNode(int bucket, tObjNodeType type, tInstanceRecord* pInstance, const tMakeAnimObjectBase* adata)
        __asm__("cAnimObjectNode_cAnimObjectNode1");
    cAnimObjectNode(int bucket, cBxReplayFrame* data) __asm__("cAnimObjectNode_cAnimObjectNode");
    virtual ~cAnimObjectNode();   // 1; g++'s own symbol _$_15cAnimObjectNode (the retail label renamed)
    virtual void writeToReplayFrame(cBxReplayFrame* data) __asm__("cAnimObjectNode_writeToReplayFrame");    // 12
    virtual bool updateNode() __asm__("cAnimObjectNode_updateNode");                                       // 15
    virtual bool isComplete() __asm__("cAnimObjectNode_isComplete__FPv");                                  // 17
    virtual void* getNodeState() __asm__("cAnimObjectNode_getNodeState__FPv");                             // 19
    virtual int getAnimDir() const __asm__("cAnimObjectNode_getAnimDir");                                  // 31
    virtual void expire(bool runscript) __asm__("cAnimObjectNode_expire");                                  // 34
    virtual void signal(int msg, float msgValue) __asm__("cAnimObjectNode_signal");                        // 36
    virtual float getAnimSpeed() __asm__("cAnimObjectNode_getAnimSpeed");                                  // 53
    void updateCycle() __asm__("cAnimObjectNode_updateCycle");
    void updateOscillate() __asm__("cAnimObjectNode_updateOscillate");
    void updateOnce() __asm__("cAnimObjectNode_updateOnce");
};

CHECK_SIZE(cAnimObjectNode, 0x6C);
RETAIL_VTABLE_ALIAS("_vt$15cAnimObjectNode", "cAnimObjectNode_vtbl")
#define ANIMOBJECTNODE_VPTR (0x1C + ANIMNODE_VPTR)   // where cAnimObjectNode's vptr sits (0x3C)

// The fields the animated-object make-data records share, at the same offsets (name ours: On Tour repeats them in
// tMakeAnimObjectData and tMakeAnimComboData, object/animcombonode.h, with the same names): what the cAnimObjectNode
// constructor reads. [U] cAnimObjectNode_cAnimObjectNode1 reads Type .. ForceVisible.
struct tMakeAnimObjectBase {
    tResourceID InstId;             // 0x00 [O] tResourceID; [U] MakeAnimObjectFunc's instance lookup (-1: the script's
                                    //      current instance)
    int Type;                       // 0x04 [O]; [U] cAnimObjectNode ctor: -> AnimType (lhu)
    int Dir;                        // 0x08 [O]; [U] cAnimObjectNode ctor: kDir_Reverse negates AnimSpeed
    float FromTime;                 // 0x0C [O]; [U] cAnimObjectNode ctor: / 30 -> FromTime
    float ToTime;                   // 0x10 [O]; [U] cAnimObjectNode ctor: / 30 -> ToTime
    float Speed;                    // 0x14 [O]; [U] cAnimObjectNode ctor: AnimSpeed
    float SpeedRange;               // 0x18 [O]; [U] cAnimObjectNode ctor: AnimSpeed's random range
    float StartTime;                // 0x1C [O]; [U] cAnimObjectNode ctor: CurrTime
    int RandomStart;                // 0x20 [O]; [U] cAnimObjectNode ctor: CurrTime = AIrandf(From, To)
    int ForceVisible;               // 0x24 [O]; [U] cAnimObjectNode ctor: passed to cAnimNode_cAnimNode

    // The Dir that plays backwards (name ours): [U] the cAnimObjectNode ctor negates AnimSpeed for it.
    enum { kDir_Reverse = 1 };

    tMakeAnimObjectBase() {}
    tMakeAnimObjectBase(tResourceID _InstId, int _Type, int _Dir, float _FromTime, float _ToTime, float _Speed,
                        float _SpeedRange, float _StartTime, int _RandomStart, int _ForceVisible)
        : InstId(_InstId), Type(_Type), Dir(_Dir), FromTime(_FromTime), ToTime(_ToTime), Speed(_Speed),
          SpeedRange(_SpeedRange), StartTime(_StartTime), RandomStart(_RandomStart), ForceVisible(_ForceVisible)
    {
    }
};

CHECK_SIZE(tMakeAnimObjectBase, 0x28);

// World-script data that makes an animated object node (On Tour tMakeAnimObjectData): the shared fields, then the
// script's null-type byte. [R] MakeAnimObjectFunc (wscript/wscriptfunc) fills a 44-byte block of it from its static
// defaults and the script arguments.
struct tMakeAnimObjectData : public tMakeAnimObjectBase {
    WScriptNullType null;           // 0x28 [O]

    tMakeAnimObjectData() {}
    tMakeAnimObjectData(tResourceID _InstId, int _Type, int _Dir, float _FromTime, float _ToTime, float _Speed,
                        float _SpeedRange, float _StartTime, int _RandomStart, int _ForceVisible,
                        const WScriptNullType& _null = WScriptNullType())
        : tMakeAnimObjectBase(_InstId, _Type, _Dir, _FromTime, _ToTime, _Speed, _SpeedRange, _StartTime,
          _RandomStart, _ForceVisible), null(_null)
    {
    }
};

CHECK_OFFSET(tMakeAnimObjectData, null, 0x28);
CHECK_SIZE(tMakeAnimObjectData, 0x2C);

#endif /* OBJECT_ANIMOBJECT_H */
