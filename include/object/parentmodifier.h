#ifndef OBJECT_PARENTMODIFIER_H
#define OBJECT_PARENTMODIFIER_H
#pragma interface

// cParentModifier: a cPositionModifier that follows another instance's mesh (cMoveNode::addParent: attach an object to a
// parent instance's bone). Unnamed in retail: vtable cParentModifier_vtbl (27 slots; shares the position slots cPositionModifier::isRootTransformDirty..
// cPositionModifier::getRootTransform), identified by the "ParentModifier" tag and On Tour's layout. EA's source:
// d:/ssx/code/source/object/parentmodifier.cpp (preview assert).
// Size 0xB0: retail cMemMan_alloc(0xB0, "ParentModifier") in cMoveNode's addParent and the replay loader (type 3); On
// Tour 0xA0 (ParentInst at 0x94 there; retail puts it at 0xA0: cParentModifier::cParentModifier sw 0xA0, the replay ctor cParentModifier::cParentModifier
// reads 4 bytes into +0x90 and the pointer into +0xA0).
// Constructors cParentModifier::cParentModifier (parent inst, mesh, offset: calls the cPositionModifier ctor cPositionModifier::cPositionModifier) and cParentModifier::cParentModifier
// (replay; calls cPositionModifier::cPositionModifier); destructor cParentModifier__cParentModifier.
// A FLAT layout: cPositionModifier (0x00-0x90, object/positionmodifier.h) + cParentModifierState (Mesh) + ParentInst.

#include "layout.h"
#include "vtable.h"
#include "object/positionmodifier.h"
#include "bx/math3d.h"
#include "world/worldview.h"

struct tInstanceRecord;

struct t4Vector;

struct cParentModifier : public cPositionModifier {
    // cPositionModifier (object/positionmodifier.h, 0x90): the vptr at 0x00:
    //   [R] ctors store cPositionModifier_vtbl (cPositionModifier; cParentModifier: cParentModifier_vtbl); dtor
    //       cPositionModifier__cPositionModifier
    // --- cParentModifierState / cParentModifier
    int Mesh;                       // 0x90 [O] cParentModifierState::Mesh; [R] ctor stores the mesh arg, replay ctor
                                    //      reads 4 bytes here; [U] getMesh cParentModifier::getMesh,
                                    //      updateRootTransform
    char unk_94[0xc];               // 0x94 padding (no access)
    tInstanceRecord* ParentInst;    // 0xA0 [O]; [R] ctors; [U] updateRootTransform cParentModifier::updateRootTransform, updateIntersectInfo
                                    //      cParentModifier::updateIntersectInfo; cParentModifier::setParent (unreferenced setter) stores it
    char unk_A4[0xc];               // 0xA4 padding to the 0xB0 allocation

    // Methods bound to their retail symbols by asm labels.
    cParentModifier(cBxReplayFrame* stream);
    void setParent(tInstanceRecord* parentInst);
    virtual ~cParentModifier();   // g++'s own symbol _$_15cParentModifier (the retail label renamed)
    virtual void updateRootTransform();
    virtual void writeToReplayFrame(cBxReplayFrame* stream);
    cParentModifier(tInstanceRecord* parentInstance, int meshIndex, const t4Vector* pos)
        __asm__("__15cParentModifierP15tInstanceRecordiPC8t4Vector");
    virtual void update();
    virtual int getMesh() const;
    virtual int getTransformType() const;
    virtual void updateIntersectInfo(tIntersectInfo& obj);
};

CHECK_OFFSET(cParentModifier, Mesh, 0x90);
CHECK_OFFSET(cParentModifier, unk_94, 0x94);
CHECK_OFFSET(cParentModifier, ParentInst, 0xA0);
CHECK_OFFSET(cParentModifier, unk_A4, 0xA4);
CHECK_SIZE(cParentModifier, 0xB0);
RETAIL_VTABLE_ALIAS("_vt$15cParentModifier", "cParentModifier_vtbl")

#endif /* OBJECT_PARENTMODIFIER_H */
