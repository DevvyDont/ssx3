#ifndef OBJECT_MOVENODE_H
#define OBJECT_MOVENODE_H
#pragma interface

// cMoveNode: the scene node of a placed instance that can move or carry modifiers (tModifierBlock: root-transform,
// UV-scroll, tex-flip, physics, effect and rail modifiers); base of cFloatingNode, cAnimNode, cParticleNode,
// cObjectNode, cDebounceNode, ... (not of cFlexRailNode / cFlexBridgeNode: their ctors call
// cInstanceNode::cInstanceNode directly). EA's source: d:/ssx/code/source/object/movenode.cpp.
// Size 0x2C: subclasses that add no members are allocated 0x2C in retail - cMemMan_alloc(0x2C, "ParticleNode") and
// (0x2C, "cParticleNode") for cParticleNode (cParticleNode::cParticleNode), (0x2C, "Object") for cObjectNode (cObjectNode::cObjectNode); On Tour has
// cParticleNode/cObjectNode == cMoveNode == 0x28 (its cObjNode is 4 bytes smaller, see object/instancenode.h).
// Constructors cMoveNode::cMoveNode (bucket, type, inst: sets RootTransformDirty) and cMoveNode::cMoveNode, the replay-frame
// one (reads Debounce/Fade/TransferHack as three 4-byte blocks at +0x20/+0x24/+0x28, then
// tModifierBlock::readFromReplayFrame);
// destructor cMoveNode__cMoveNode; vtable cMoveNode_vtbl. Methods: src/object/movenode.cpp and the one-liners in
// src/object/railmodifier.cpp (methods.txt).
// Derives from cInstanceNode (0x00-0x1C, object/instancenode.h); its own fields FLAT: On Tour's members in On Tour's
// order, each 4 bytes later (TransferHack is a 4-byte bool).
// Evidence tags: [P] preview inline accessors (via instancenode.h); [R] ctors/dtor/allocation; [U] retail use; [O] On Tour.

#include "layout.h"
#include "vtable.h"
#include "wscript/wscriptnull.h"
#include "object/instancenode.h"

struct cObjNode;
struct tInstanceRecord;
struct tModifierBlock;
struct tMaterialBlockRecord;
struct tAddHaloData;

// World-script data that the cMoveNode add* functions take (On Tour tAddFadeData / tAddDebounceData 0xC,
// tAddRailData 0x10; same layouts). [O] On Tour's cMoveNode::addFade(const tAddFadeData&), addDebounce(const
// tAddDebounceData&), addRail(const tAddRailData&) (cRailModifier(const tAddRailData&, ...)); [U] cMoveNode_addFade /
// addDebounce / addRail (src/object/movenode.cpp) and cRailModifier_cRailModifier (src/object/railmodifier.cpp)
// read the members below.
struct tAddFadeData {
    tResourceID InstId;             // 0x00 [O] tResourceID; [U] AddFadeFunc's instance lookup (-1: the script's
                                    //      current instance)
    float Fade;                     // 0x4 [O]; [U] cMoveNode_addFade's fade value
    WScriptNullType null;           // 0x8 [O]

    tAddFadeData() {}
    tAddFadeData(tResourceID _InstId, float _Fade, const WScriptNullType& _null = WScriptNullType())
        : InstId(_InstId), Fade(_Fade), null(_null)
    {
    }
};

CHECK_OFFSET(tAddFadeData, InstId, 0x0);
CHECK_OFFSET(tAddFadeData, Fade, 0x4);
CHECK_OFFSET(tAddFadeData, null, 0x8);
CHECK_SIZE(tAddFadeData, 0xC);

struct tAddDebounceData {
    tResourceID InstId;             // 0x00 [O] tResourceID; [U] AddDebounceFunc's instance lookup (-1: the script's
                                    //      current instance)
    float Time;                     // 0x4 [O]; [U] cMoveNode::addDebounce passes it to the node's debounce setter
                                    //      (virtual slot 41)
    WScriptNullType null;           // 0x8 [O]

    tAddDebounceData() {}
    tAddDebounceData(tResourceID _InstId, float _Time, const WScriptNullType& _null = WScriptNullType())
        : InstId(_InstId), Time(_Time), null(_null)
    {
    }
};

CHECK_OFFSET(tAddDebounceData, InstId, 0x0);
CHECK_OFFSET(tAddDebounceData, Time, 0x4);
CHECK_OFFSET(tAddDebounceData, null, 0x8);
CHECK_SIZE(tAddDebounceData, 0xC);

struct tAddRailData {
    tResourceID InstId;             // 0x00 [O] tResourceID; [U] AddRailFunc's instance lookup (-1: the script's
                                    //      current instance)
    tResourceID SplineId;           // 0x4 [O] tResourceID; [U] addRail: tModifierBlock_findRail(block, SplineId);
                                    //      cRailModifier_cRailModifier stores it as SplineId
    int Mesh;                       // 0x8 [O]; [U] cRailModifier_cRailModifier stores it as Mesh
    WScriptNullType null;           // 0xC [O]

    tAddRailData() {}
    tAddRailData(tResourceID _InstId, tResourceID _SplineId, int _Mesh,
                 const WScriptNullType& _null = WScriptNullType())
        : InstId(_InstId), SplineId(_SplineId), Mesh(_Mesh), null(_null)
    {
    }
};

CHECK_OFFSET(tAddRailData, InstId, 0x0);
CHECK_OFFSET(tAddRailData, SplineId, 0x4);
CHECK_OFFSET(tAddRailData, Mesh, 0x8);
CHECK_OFFSET(tAddRailData, null, 0xC);
CHECK_SIZE(tAddRailData, 0x10);

struct cInstanceNode;
struct cPhysicsModifier;
struct cRailModifier;
struct cTexFlipModifier;
struct cTransformModifier;
struct cUVScrollModifier;
struct tAddUVScrollData;
struct tAddSplineData;
struct tAddMultiSplineData;
struct tAddBoostData;
struct tParticleData;
struct t4Matrix;
struct t4Vector;

struct cMoveNode : public cInstanceNode {
    // cInstanceNode (object/instancenode.h, 0x1C): the vptr at 0x0C holds [R] cMoveNode_vtbl (0x00491028) or a
    // subclass's (each ctor stores its own); [U] every virtual call (cMoveNode::apply, update, render, ...). Its new
    // slots ([R] cMoveNode_vtbl, 51 in all; names from its entries, types [O] On Tour's cMoveNode definitions):
    virtual void updateAnimState();   // 47
    virtual void setupOverlapSystem();                              // 48
    virtual void restoreOverlapSystem();                            // 49
    virtual void updateOverlapSystem();                             // 50
    virtual void updateRootTransform();                             // 51
    // cMoveNode's notes on its bases' fields:
    //   Flags: [R] cMoveNode::cMoveNode sets bit 0 (RootTransformDirty); [U] cMoveNode::updateRootTransform,
    //       preUpdateModifierBlock
    //   Instance: [U] the add* builders pass it to the modifier ctors, render, getRootTransform
    // --- cMoveNode
    tModifierBlock* ModifierBlock;  // 0x1C [O]; [R] cMoveNode::addModifierBlock allocates it (cMemMan_alloc(0x28,
                                    //      "ModifierBlock")); [U] every forwarder (cMoveNode::getParentMesh..cMoveNode::fadeEffectModifier, add*/rem*,
                                    //      update, render)
    int Debounce;                   // 0x20 [O] int; [U] setDebounce stores (int)(seconds * fps) (cvt.w.s + swc1),
                                    //      update/onCollide count it down (lw/sw); [R] replay ctor reads 4 bytes
    float Fade;                     // 0x24 [O]; [U] addFade cMoveNode_addFade stores data +0x4, render/renderModel read it
                                    //      (lwc1); [R] replay ctor
    int TransferHack;               // 0x28 [O] bool (4 bytes); [U] render tests it (lw); [R] replay ctor

    // Methods bound to their retail symbols by asm labels.
    virtual ~cMoveNode();   // g++'s own symbol _$_9cMoveNode (the retail label renamed)
    cMoveNode(int bucket, tObjNodeType type, tInstanceRecord* instRecord);
    cMoveNode(int bucket, cBxReplayFrame* stream);
    void addModifierBlock();
    void addTransformModifier(cTransformModifier* mod);
    void addUVScrollModifier(cUVScrollModifier* modifier);
    void addTexFlipModifier(cTexFlipModifier* modifier);
    void addPhysicsModifier(cPhysicsModifier* modifier);
    void addEffectModifier(void* effect) __asm__("cMoveNode_addEffectModifier__FP9cMoveNodePv");
    void addRailModifier(cRailModifier* item);
    void preUpdateModifierBlock();
    void postUpdateModifierBlock();
    float addFade(void* vfadeData) __asm__("cMoveNode_addFade__FPvT0");
    void addDebounce(const tAddDebounceData& data);
    void addPosition1(const t4Matrix& desc);
    void addMagnet(const t4Matrix& mat, float radius, float magnetSpeed);
    void addAvaSpline() __asm__("addAvaSpline__9cMoveNodeP15tInstanceRecord");
    void addSpline1(tAddSplineData* desc) __asm__("cMoveNode_addSpline1");
    void addSpline(const tAddMultiSplineData& desc);
    void addUVScroll(const tAddUVScrollData& udata);
    void addTexFlip(void* desc) __asm__("cMoveNode_addTexFlip");
    void addBoost(tAddBoostData* desc) __asm__("cMoveNode_addBoost");
    void addParticle(tParticleData* desc) __asm__("cMoveNode_addParticle");
    void addDynamicParticle(void* desc, int index, t4Vector* offset);
    void addRoller(void* rdata, const void* ii, const void* ci) __asm__("cMoveNode_addRoller");
    void addRail(tAddRailData* desc) __asm__("cMoveNode_addRail");
    void addHalo(const tAddHaloData& desc);
    void transferFromOld(cInstanceNode* srcv);
    void transferEffectModifier(cMoveNode* other);
    int getParentMesh() const;
    int getTransformModifier() const;
    int hasTextureMat() const;
    int hasMaterialBlock() const;
    const tMaterialBlockRecord* getMaterialBlock() const;
    t4Matrix* getTextureMat(t4Matrix& mat) const;
    void remTransformModifier();
    void remUVScrollModifier();
    void remTexFlipModifier();
    void remPhysicsModifier();
    void remHaloModifier();
    void remEffectModifier();
    void fadeEffectModifier();
    virtual bool shouldRebound();
    virtual void setDebounce(float secs);
    virtual void update();
    virtual void render();
    virtual bool hasBoundBox();
    virtual bool hasIntersect() const;
    virtual bool hasFocusCount() const;
    virtual int getFocusCount() const;
    void addPosition(const t4Vector& pos);
    void addParent(tInstanceRecord* parentinst, int mesh, const t4Vector& pos);
    virtual const t4Matrix* getInstAnimMats(tInstanceRecord* inst);
    virtual void apply();
    virtual bool isMoveNode();
    virtual void renderModel(const t4Matrix* tex, int flags);
    virtual void applyForce(const tIntersectInfo&, const t4Vector&);
    virtual void updateIntersectInfo(tIntersectInfo& intInfo);
    virtual void signal(int id, float value);
    virtual int incFocusCount(tInstanceRecord* pInst);
    virtual int decFocusCount(tInstanceRecord* pInst);
    virtual const tBoundBox* getBoundBox() const;
    virtual const t4Matrix* getRootTransform();
    virtual const t4Matrix* getRootTransform1(tInstanceRecord*);
    virtual int intersect(cWorldIntersectType& w, tIntersectInfo* intInfo, int num, int flags);
    virtual void writeToReplayFrame(cBxReplayFrame* stream);
    virtual void onCollide(const tCollideInfo* tc, const tIntersectInfo* ti, cBeing* pBeing);
};

CHECK_OFFSET(cMoveNode, ModifierBlock, 0x1C);
CHECK_OFFSET(cMoveNode, Debounce, 0x20);
CHECK_OFFSET(cMoveNode, Fade, 0x24);
CHECK_OFFSET(cMoveNode, TransferHack, 0x28);
CHECK_SIZE(cMoveNode, 0x2C);
RETAIL_VTABLE_ALIAS("_vt$9cMoveNode", "cMoveNode_vtbl")

#endif /* OBJECT_MOVENODE_H */
