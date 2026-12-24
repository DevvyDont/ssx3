#ifndef OBJECT_ANIMNODE_H
#define OBJECT_ANIMNODE_H
#pragma interface

// cAnimNode: a cMoveNode whose instance model plays a mesh animation: one cMeshAnimFrame (0xD0) per animated mesh, the
// per-mesh animation matrices and per-mesh velocities (for riders standing on it), a current/cached time and a
// frame-event window. Base of cAnimObjectNode (-> cAnimComboNode, cAnimDeltaNode) and cAnimTeeterNode. EA's source:
// d:/ssx/code/source/object/animnode.cpp (preview assert path). Retail methods: object/animnode (0x0034E448..
// 0x0034EBE0), object/animnode (ctors, dtor, cacheFrame, makeAnimMats, ... 0x0034D9B0..0x0034E3D8) and the one-liners
// in object/all_in_one_object (0x00361060..0x00361140).
// Size 0x50: [R] cAnimObjectNode (cMemMan_alloc(0x6C, "AnimObject") in cReplay_restoreObject) is its 0x1C-byte state
// block + cAnimNode at +0x1C (cAnimObjectNode_cAnimObjectNode1 runs cAnimNode_cAnimNode on +0x1C); cAnimNode's last
// member MeshVelocity is at 0x4C (setAnimMeshCache sw 0x4C; dtor frees it); [O] On Tour 0x50 (its members are 4 bytes
// earlier and end at 0x4C; it pads to 0x50). No allocation of the class itself.
// Bases (EA lists the state first, like every node class): cAnimNodeState (On Tour 0x14) at 0x00, then cMoveNode
// (0x2C, object/movenode.h) at 0x14. The vptr is cMoveNode's (0x14 + 0xC = 0x20, ANIMNODE_VPTR); g++ 2.95 names the
// table _vt$9cAnimNode (the preview's name), equated to the retail label cAnimNode_vtbl below.
// Constructors (bound by asm labels): (bucket, type, record, forceVisible: cMoveNode's, AnimMats = new tAnimMat[model
// mesh count] ("AnimMats"), setAnimMeshCache, CurrTime = CacheTime = start time, FrameStart = FrameEnd = 1e10,
// MeshVelocityDirty = 1, cacheFrame) and (bucket, cBxReplayFrame*: cMoveNode's, reads the 0x14-byte state and skips
// one word). Destructor _$_9cAnimNode (the retail label renamed). Vtable cAnimNode_vtbl (53 slots; delta -0x14 on the
// overrides: 1 dtor, 12 writeToReplayFrame, 15 updateNode, 26 hasAnimMats, 27 getAnimMats, 29 getAnimMat, 30
// getAnimFrame, 32 frameUpdateEvent, 33 makeAnimMats, 42 updateIntersectInfo, 51 updateRootTransform; the new virtuals
// 52 cacheFrame and 53 getAnimSpeed carry delta 0, relative to the cAnimNode subobject - cAnimObjectNode's table gives
// slot 53 delta -0x1C). Retail often computes the cMoveNode part's address before a test (EA's inline accessors);
// those methods read the base through a `cMoveNode* obj = this;` local or call through VPTR_AT(this, ANIMNODE_VPTR).
//
// Evidence tags:
//   [R] retail ctors/dtor (src/object/animnode.cpp) and the 0x6C cAnimObjectNode allocation;
//   [P] the July 2003 preview via tools/layout_xlate.py (no accessors observed for this class);
//   [U] how retail code uses the field (src/object/animnode.cpp, flagset.cpp, railmodifier.cpp, the retail asm; also
//       cAnimObjectNode_* / cAnimComboNode_* through their cAnimNode part);
//   [O] SSX On Tour's DWARF (cAnimNodeState, cAnimNode, cMoveNode chain).

#include "layout.h"
#include "vtable.h"
#include "bx/math3d.h"
#include "bx/memman.h"
#include "object/movenode.h"

struct cObjNode;
struct tInstanceRecord;
struct tModifierBlock;
struct cMeshAnimFrame;

// One mesh's velocity (On Tour struct tMeshVelocity, 0x20: t4Vector Vel, AngVel; a user-declared empty constructor
// tMeshVelocity()). [R] cAnimNode_setAnimMeshCache new[]s m_iNumMeshes of them ("MeshVelocity", element ctor empty:
// view sMeshRef_E448) into MeshVelocity; [U] cAnimNode_updateMeshVelocity / updateIntersectInfo read [bone].Vel and
// .AngVel (views sDelta_E698 / sDelta_E798: pos, rot).
struct tMeshVelocity {
    t4Vector Vel;                   // 0x00 [O]; [U] the mesh's linear velocity (added to the body's)
    t4Vector AngVel;                // 0x10 [O]; [U] the angular velocity (crossed with the contact offset)
#ifdef __cplusplus
    tMeshVelocity() {}              // [O]; [R] the empty element ctor of setAnimMeshCache's new[]
#endif
};

CHECK_OFFSET(tMeshVelocity, Vel, 0x00);
CHECK_OFFSET(tMeshVelocity, AngVel, 0x10);
CHECK_SIZE(tMeshVelocity, 0x20);

struct t4Vector;
struct tIntersectInfo;

struct cBxReplayFrame;

struct t4Matrix;

// The animation state EA keeps in front of the node (On Tour class cAnimNodeState, 0x14). [R] the replay ctor reads
// these 0x14 bytes, writeToReplayFrame writes them; getAnimFrame / frameUpdateEvent / cacheFrame read them.
struct cAnimNodeState {
    float CurrTime;                 // 0x00 [O]; [R] ctor: the first frame's start time; [U] getAnimFrame returns it *
                                    //      30
    float CacheTime;                // 0x04 [O]; [R] ctor = CurrTime; [U] cacheFrame / updateMeshVelocity pass it to the
                                    //      cMeshAnimFrame calls (lwc1 0x4)
    float FrameStart;               // 0x08 [O]; [R] ctor 1e10; [U] clearFrameEvent 1e10, frameUpdateEvent (lwc1 0x8)
    float FrameEnd;                 // 0x0C [O]; [R] ctor 1e10; [U] clearFrameEvent 1e10, frameUpdateEvent (lwc1 0xC)
    int MeshVelocityDirty;          // 0x10 [O] bool (word); [R] ctor 1; [U] cacheFrame sets 1, updateMeshVelocity
                                    //      clears it, updateIntersectInfo tests it (lw/sw 0x10)
};

CHECK_OFFSET(cAnimNodeState, CurrTime, 0x00);
CHECK_OFFSET(cAnimNodeState, CacheTime, 0x04);
CHECK_OFFSET(cAnimNodeState, FrameStart, 0x08);
CHECK_OFFSET(cAnimNodeState, FrameEnd, 0x0C);
CHECK_OFFSET(cAnimNodeState, MeshVelocityDirty, 0x10);
CHECK_SIZE(cAnimNodeState, 0x14);

struct cAnimNode : public cAnimNodeState, public cMoveNode {
    // cMoveNode (object/movenode.h, 0x2C) at +0x14: its vptr at 0x20 holds [R] cAnimNode_vtbl or a subclass's (each
    // ctor stores its own). New slots: 52 cacheFrame, 53 getAnimSpeed.
    // --- cAnimNode (On Tour 0x3C..0x4C, + 4 here)
    int NumAnimMeshes;              // 0x40 [O]; [U] setAnimMeshCache counts the model's animated meshes into it (sw /
                                    //      lw 0x40); cacheFrame loops over it
    t4Matrix* AnimMats;             // 0x44 [O]; [R] ctors: operator new(model mesh count * 0x40, "AnimMats"); dtor
                                    //      frees it; [U] getAnimMats returns it, getAnimMat / updateMeshVelocity index
                                    //      it
    cMeshAnimFrame* AnimFrames;     // 0x48 [O]; [U] setAnimMeshCache: new cMeshAnimFrame[NumAnimMeshes] (0xD0 each,
                                    //      tag "IntersectInfo") or 0; the dtor deletes the array; cacheFrame,
                                    //      getFrameMat, the ctor (cAnimFrame_getStartTime) read it
    tMeshVelocity* MeshVelocity;    // 0x4C [O]; [U] setAnimMeshCache: new 0x20-byte entries[model mesh count]
                                    //      ("MeshVelocity"); updateMeshVelocity fills it, updateIntersectInfo reads it;
                                    //      the dtor frees it

    // Methods bound to their retail symbols by asm labels; overrides take the base virtuals' signatures.
    cAnimNode(int bucket, tObjNodeType type, tInstanceRecord* pInstance, bool forceVisible)
        __asm__("cAnimNode_cAnimNode");
    cAnimNode(int bucket, cBxReplayFrame* data) __asm__("cAnimNode_cAnimNode1");
    virtual ~cAnimNode();   // 1; g++'s own symbol _$_9cAnimNode (the retail label renamed)
    virtual void writeToReplayFrame(cBxReplayFrame* data) __asm__("cAnimNode_writeToReplayFrame");          // 12
    virtual bool updateNode() __asm__("cAnimNode_updateNode__FPv");                                        // 15
    virtual bool hasAnimMats() const __asm__("cAnimNode_hasAnimMats__FPv");                                // 26
    virtual const t4Matrix* getAnimMats() __asm__("cAnimNode_getAnimMats");                                // 27
    virtual const t4Matrix* getAnimMat(int i) __asm__("cAnimNode_getAnimMat");                             // 29
    virtual float getAnimFrame() const __asm__("cAnimNode_getAnimFrame");                                  // 30
    virtual int frameUpdateEvent(float frame) __asm__("cAnimNode_frameUpdateEvent");                       // 32
    virtual void makeAnimMats(const t4Matrix* root, t4Matrix* animMats) __asm__("cAnimNode_makeAnimMats");  // 33
    virtual void updateIntersectInfo(tIntersectInfo& intInfo) __asm__("cAnimNode_updateIntersectInfo");    // 42
    virtual void updateRootTransform() __asm__("cAnimNode_updateRootTransform");                           // 51
    virtual void cacheFrame() __asm__("cAnimNode_cacheFrame");                                             // 52
    virtual float getAnimSpeed() __asm__("cAnimNode_getAnimSpeed__FPv");                                   // 53
    void setAnimMeshCache() __asm__("cAnimNode_setAnimMeshCache");
    void calcPosition(tInstanceRecord* inst, int mesh, t4Vector& pos) __asm__("cAnimNode_calcPosition");
    void updateMeshVelocity() __asm__("cAnimNode_updateMeshVelocity");
    bool frameUpdate() __asm__("cAnimNode_frameUpdate");
    void* getFrameMat(int i) const __asm__("cAnimNode_getFrameMat");
    void clearFrameEvent() __asm__("cAnimNode_clearFrameEvent");
};

CHECK_OFFSET(cAnimNode, NumAnimMeshes, 0x40);
CHECK_OFFSET(cAnimNode, AnimMats, 0x44);
CHECK_OFFSET(cAnimNode, AnimFrames, 0x48);
CHECK_OFFSET(cAnimNode, MeshVelocity, 0x4C);
CHECK_SIZE(cAnimNode, 0x50);
RETAIL_VTABLE_ALIAS("_vt$9cAnimNode", "cAnimNode_vtbl")
#define ANIMNODE_VPTR 0x20       // where cAnimNode's vptr sits: cMoveNode's, at 0x14 + 0xC

#endif /* OBJECT_ANIMNODE_H */
