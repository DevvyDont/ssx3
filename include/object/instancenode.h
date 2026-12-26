#ifndef OBJECT_INSTANCENODE_H
#define OBJECT_INSTANCENODE_H
#pragma interface

// cInstanceNode: the scene node of one placed world instance (a tInstanceRecord). It sits in a cBucketMan bucket
// list and is the base of cMoveNode (-> cFloatingNode, cAnimNode, cDebounceNode, ...), cFlexRailNode and
// cFlexBridgeNode (their ctors call cInstanceNode::cInstanceNode directly), and of cHideNode, cRestoreNode, cDeadNode,
// cFlagNode, cCounterNode, cConveyorNode, cBoostNode, cDeadFadeNode and cMeshAnimNode (object/*node.h).
// Methods: src/object/instancenode.cpp, plus the one-line virtuals in src/object/railmodifier.cpp.
//
// Derives from cSortObjNode (object/objnode.h); its own member FLAT. The chain is
//   cObjNode (0x00-0x10: links + vptr) -> cTypeObjNode (0x10-0x14) -> cSortObjNode (0x14-0x18) -> cInstanceNode
// (retail ctors chain cObjNode::cObjNode -> cTypeObjNode::cTypeObjNode -> cSortObjNode::cSortObjNode -> cInstanceNode::cInstanceNode, each
// storing its own vtable at 0xC: cObjNode_vtbl, cTypeObjNode_vtbl, cSortObjNode_vtbl, cInstanceNode_vtbl = _vt$13cInstanceNode).
// Evidence tags:
//   [P] the July 2003 preview's inline accessors (getInstance lw 0x18, getSortIndex lw 0x14, getType lh 0x10,
//       is/set/resetRootTransformDirty lhu/sh 0x12 bit 0, cObjNode() zeroing 0x4/0x8); preview == retail here;
//   [R] retail constructors (src/object/objnode.cpp, src/object/instancenode.cpp cInstanceNode::cInstanceNode);
//   [U] how matched retail code uses the field;
//   [O] SSX On Tour's DWARF (cObjNode Next/Prev, cTypeObjNodeState, cSortObjNodeState, cInstanceNode::Instance).
// On Tour's chain is 4 bytes smaller (cObjNode 0xC: Next 0, Prev 4, vptr 8); retail has an extra leading word.

#include "layout.h"
#include "vtable.h"
#include "object/objnode.h"

struct cObjNode;
struct tInstanceRecord;
struct t4Vector;
struct t4Matrix;
struct cWorldIntersectType;
struct tIntersectInfo;
struct tCollideInfo;
struct cBeing;
struct tBoundBox;

struct cInstanceNode : public cSortObjNode {
    // cSortObjNode (object/objnode.h, 0x18): the vptr at 0x0C holds [R] cInstanceNode_vtbl (_vt$13cInstanceNode) in
    // cInstanceNode::cInstanceNode / cInstanceNode::cInstanceNode. Its new slots ([R] cInstanceNode_vtbl, 46 in all:
    // names from its entries cInstanceNode_*; types [O] On Tour's cInstanceNode / cMoveNode definitions):
    virtual bool updateNode();             // 15
    virtual bool isMoveNode();                                                      // 16
    virtual bool isComplete();                                                      // 17
    virtual void throwMe(const t4Vector& vel);                                      // 18
    virtual void* getNodeState();                                                   // 19
    virtual bool hasFocusCount() const;                                             // 20
    virtual int incFocusCount(tInstanceRecord* pInst);                              // 21
    virtual int decFocusCount(tInstanceRecord* pInst);                              // 22
    virtual int getFocusCount() const;                                              // 23
    virtual const t4Matrix* getRootTransform();                                     // 24
    virtual const t4Matrix* getRootTransform1(tInstanceRecord* inst);               // 25 On Tour's second
                                                                                    //    getRootTransform overload
    virtual bool hasAnimMats() const;                                               // 26
    virtual const t4Matrix* getAnimMats();                                          // 27
    virtual const t4Matrix* getInstAnimMats(tInstanceRecord* inst);                 // 28
    virtual const t4Matrix* getAnimMat(int animmat);                                // 29
    virtual float getAnimFrame() const;                                             // 30
    virtual int getAnimDir() const;                                                 // 31
    virtual int frameUpdateEvent(float frame);                                      // 32
    virtual void makeAnimMats(const t4Matrix* root, t4Matrix* animMats);            // 33
    virtual void expire(bool runscript);                                             // 34 On Tour bool
    virtual void loseFocus();                                                       // 35
    virtual void signal(int signal, float arg);                                     // 36
    virtual void makeActive();                                                      // 37
    virtual bool hasIntersect() const;                                              // 38
    virtual int intersect(cWorldIntersectType& w, tIntersectInfo* intInfo, int num, int flags); // 39
    virtual void onCollide(const tCollideInfo* tc, const tIntersectInfo* ti, cBeing* pBeing); // 40
    virtual void setDebounce(float seconds);                                        // 41
    virtual void updateIntersectInfo(tIntersectInfo& info);                         // 42
    virtual void applyForce(const tIntersectInfo& intInfo, const t4Vector& force);  // 43
    virtual bool hasBoundBox();                                                     // 44
    virtual const tBoundBox* getBoundBox() const;                                   // 45
    virtual bool isFlexRail() const;                                                // 46
    // --- cInstanceNode ---
    tInstanceRecord* Instance;   // 0x018 [P] getInstance (lw 0x18); [O] cInstanceNode::Instance; [R] cInstanceNode::cInstanceNode stores
                                 //       its record arg; [U] record flags at +0x8, root transform at +0x10, model at +0x80

    // Methods bound to their retail symbols by asm labels.
    void getBoundBoxInfo(tBoundBox& box, float& radius) const;
    virtual ~cInstanceNode();   // g++'s own symbol _$_13cInstanceNode (the retail label renamed)
    cInstanceNode(int bucket, tObjNodeType type, tInstanceRecord* node) __asm__("__13cInstanceNodei12tObjNodeTypeP15tInstanceRecord");
    cInstanceNode(int bucket, cBxReplayFrame* stream) __asm__("__13cInstanceNodeiP14cBxReplayFrame");
    void setActiveNode(tInstanceRecord* inst);
    void clearActiveNode(tInstanceRecord* inst);
    void runInitScript();
    void* runExpireScript();
    void* runOnLoseFocusScript();
    void makeThisDead();
    tInstanceRecord* getInstance();
    // Where a mesh of an instance's model is now (0: the whole model), in the world.
    static void buildMeshMat(tInstanceRecord* inst, int mesh, t4Matrix* mat) __asm__("cInstanceNode_buildMeshMat");
    virtual void writeToReplayFrame(cBxReplayFrame* stream);
    void runCollideScript(int collideInfo, int intersectInfo, int pBeing)
        __asm__("cInstanceNode_runCollideScript__FPviii");
    virtual unsigned int getSectionId();
    virtual void update();
};

CHECK_OFFSET(cInstanceNode, Instance, 0x18);
// [R] cDeadNode (adds no fields: its ctor cDeadNode::cDeadNode writes only 0xC and the record) is allocated with
// cMemMan_alloc(0x1C, "DeadNode") in cInstanceNode::makeThisDead, debouncenode.cpp and wscriptman.cpp; [U] cMoveNode's first own
// field (ModifierBlock, On Tour 0x18) is at 0x1C in cMoveNode::cMoveNode.
CHECK_SIZE(cInstanceNode, 0x1C);
RETAIL_VTABLE_ALIAS("_vt$13cInstanceNode", "cInstanceNode_vtbl")

#endif /* OBJECT_INSTANCENODE_H */
