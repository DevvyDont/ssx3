#ifndef OBJECT_TRANSFORMMODIFIER_H
#define OBJECT_TRANSFORMMODIFIER_H
#pragma interface

// cTransformModifier: the abstract base of every root-transform modifier a cMoveNode can own (tModifierBlock::
// RootTransform): cSplineModifier, cMultiSplineModifier, cPositionModifier (-> cParentModifier), cMagnetModifier,
// cAvaSplineModifier, cRollerModifier. Size 0x4 (vptr only): On Tour 0x4; every derived retail ctor stores its vtable at
// +0x0 and its own state from +0x4 (cMultiSplineModifier) or +0x10 (the 16-byte-aligned states).
// EA's header: d:/ssx/code/source/object/transformmodifier.h (preview assert string). Base vtable cTransformModifier_vtbl (27 slots):
// ~cTransformModifier cTransformModifier__cTransformModifier, update cTransformModifier::update, updateRootTransform cTransformModifier::updateRootTransform, postUpdate, signal,
// isComplete, clearComplete, shouldRebound, runCollide, collide, render, getBoundBox cTransformModifier::getBoundBox, setBoundBox
// cTransformModifier::setBoundBox, getRadius cTransformModifier::getRadius, setRadius cTransformModifier::setRadius, getMesh, isRootTransformDirty, getRootTransform()
// cTransformModifier::getRootTransform, getRootTransform(inst), hasIntersect, intersect, updateIntersectInfo, getAnimMats, updateOverlapSystem,
// getParent, getTransformType cTransformModifier::getTransformType, writeToReplayFrame cTransformModifier::writeToReplayFrame (all one-line defaults, src/object/
// railmodifier.cpp 0x360B00..0x360C08; slot order = On Tour's declaration order).

#include "layout.h"
#include "vtable.h"
#include "bx/memman.h"

struct tCollideInfo;
struct tIntersectInfo;
struct tBoundBox;
struct t4Matrix;
struct tInstanceRecord;
struct cWorldIntersectType;
struct cMoveNode;
struct cBxReplayFrame;

struct cTransformModifier {
    // What getTransformType (slot 26) reports (names ours, from the classes): [R] cTransformModifier::getTransformType
    // returns 0, cSplineModifier 1, cMultiSplineModifier 2, cPositionModifier 3, cParentModifier 4, cRollerModifier 5,
    // cMagnetModifier 6, cAvaSplineModifier 7; [U] cMoveNode's focus-count methods act only on kTransform_MultiSpline.
    enum eTransformType {
        kTransform_None = 0, kTransform_Spline = 1, kTransform_MultiSpline = 2, kTransform_Position = 3,
        kTransform_Parent = 4, kTransform_Roller = 5, kTransform_Magnet = 6, kTransform_AvaSpline = 7
    };

    // 0x00: the vptr. [R] cTransformModifier__cTransformModifier (dtor) stores cTransformModifier_vtbl; derived ctors
    // store their own. Slots [R] cTransformModifier_vtbl (27; names from its entries), types [O] On Tour's class
    // cTransformModifier (same order; its second getRootTransform overload is retail's getRootTransform1):
    // inline: every derived destructor inlines it (retail's out-of-line copy cTransformModifier__cTransformModifier
    // stays a C function)
    virtual ~cTransformModifier() {}                                                // 1
    virtual void update();                                                          // 2
    virtual void updateRootTransform();                                             // 3
    virtual void postUpdate();                                                      // 4
    virtual void signal(int signal, float arg);                                     // 5
    virtual bool isComplete();                                                      // 6
    virtual void clearComplete();                                                   // 7
    virtual bool shouldRebound();                                                   // 8
    virtual bool runCollide(int Being);                                             // 9
    virtual void collide(const tCollideInfo* tc, const tIntersectInfo* ti);         // 10
    virtual void render();                                                          // 11
    virtual const tBoundBox* getBoundBox() const;                                   // 12
    virtual void setBoundBox(const tBoundBox& boundbox);                            // 13
    virtual float getRadius() const;                                                // 14
    virtual void setRadius(float radius);                                           // 15
    virtual int getMesh() const;                                                    // 16
    virtual bool isRootTransformDirty() const;                                      // 17
    virtual const t4Matrix* getRootTransform();                                     // 18
    virtual const t4Matrix* getRootTransform1(tInstanceRecord* inst);               // 19
    virtual bool hasIntersect() const;                                              // 20
    virtual int intersect(cWorldIntersectType& w, tIntersectInfo* intInfo, int num, int flags); // 21
    virtual void updateIntersectInfo(tIntersectInfo& intInfo);                      // 22
    virtual const t4Matrix* getAnimMats(tInstanceRecord* inst);                     // 23
    virtual void updateOverlapSystem();                                             // 24
    virtual cMoveNode* getParent() const;                                           // 25
    virtual int getTransformType() const;                                           // 26
    virtual void writeToReplayFrame(cBxReplayFrame* data);                          // 27
};

CHECK_SIZE(cTransformModifier, 0x4);
RETAIL_VTABLE_ALIAS("_vt$18cTransformModifier", "cTransformModifier_vtbl")

extern void* cTransformModifier_vtbl[];

#endif /* OBJECT_TRANSFORMMODIFIER_H */
