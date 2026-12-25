#ifndef OBJECT_MAGNETMODIFIER_H
#define OBJECT_MAGNETMODIFIER_H
#pragma interface

// cMagnetModifier: the transform modifier that pulls an object towards a being (rider) inside a radius (cMoveNode::addMagnet).
// Unnamed in retail: vtable cMagnetModifier_vtbl (27 slots), identified by the "MagnetModifier" tag and On Tour's layout.
// Size 0xB0: retail cMemMan_alloc(0xB0, "MagnetModifier") in cMoveNode's addMagnet and the replay loader (type 6); On Tour 0xB0.
// Constructors cMagnetModifier::cMagnetModifier (matrix, radius, speed; src/object/magnetmodifier.cpp) and
// cMagnetModifier::cMagnetModifier (replay frame);
// destructor cMagnetModifier__cMagnetModifier. EA's source file is unknown.
// A FLAT layout: cTransformModifier (0x0: vptr) + cMagnetModifierState (0x10-0x58) + own fields; On Tour's state order,
// with 4-byte bools (RootTransformDirty 0x50, AllowCollide 0x54 instead of 0x50/0x51).

#include "layout.h"
#include "vtable.h"
#include "object/transformmodifier.h"
#include "bx/math3d.h"
#include "world/worldview.h"

struct tInstanceRecord;

struct cBxReplayFrame;

struct cMagnetModifier : public cTransformModifier {
    // cTransformModifier (object/transformmodifier.h, 0x4): the vptr at 0x00:
    //   [R] ctors store cMagnetModifier_vtbl; dtor cMagnetModifier__cMagnetModifier
    char unk_04[0xc];               // 0x04 padding (the state is 16-byte aligned)
    // --- cMagnetModifierState
    t4Vector Offset;                // 0x10 [O]; [R] ctor copies Transform row 3 here; [U] update cMagnetModifier::update,
                                    //      updateRootTransform cMagnetModifier::updateRootTransform
    tBoundBox BoundBox;             // 0x20 [O]; [U] getBoundBox cMagnetModifier::getBoundBox returns +0x20, setBoundBox cMagnetModifier::setBoundBox
                                    //      (sq 0x20/0x30), intersect cMagnetModifier_intersect
    float Radius;                   // 0x40 [O]; [R] ctor ($f12); [U] getRadius cMagnetModifier::getRadius
    int Being;                      // 0x44 [O]; [R] ctor; [U] update, runCollide cMagnetModifier::runCollide
    float Speed;                    // 0x48 [O]; [R] ctor ($f13); [U] update
    float Time;                     // 0x4C [O]; [R] ctor zeroes it; [U] update
    int RootTransformDirty;         // 0x50 [O] bool; [R] ctors; [U] cMagnetModifier::isRootTransformDirty,
                                    //      getRootTransform cMagnetModifier::getRootTransform, update
    bool AllowCollide;              // 0x54 [O]; [R] ctor zeroes it; [U] update, runCollide
    char unk_58[0x8];               // 0x58 padding (Transform is 16-byte aligned)
    // --- cMagnetModifier
    t4Matrix Transform;             // 0x60 [O]; [R] ctor copies the matrix arg; [U] getRootTransform returns +0x60,
                                    //      updateRootTransform writes row 3 (sq 0x90)
    tInstanceRecord* Instance;      // 0xA0 [O]; [R] ctor stores the instance arg, the replay ctor reads it; [U]
                                    //      intersect, writeToReplayFrame cMagnetModifier::writeToReplayFrame
    char unk_A4[0xc];               // 0xA4 padding to the 0xB0 allocation

    // Methods bound to their retail symbols by asm labels.
    cMagnetModifier(tInstanceRecord* inst, const t4Matrix* mat, float radius, float speed)
        __asm__("__15cMagnetModifierP15tInstanceRecordPC8t4Matrixff");
    cMagnetModifier(cBxReplayFrame* stream);
    virtual ~cMagnetModifier();   // g++'s own symbol _$_15cMagnetModifier (the retail label renamed)
    virtual void update();
    virtual void updateRootTransform();
    virtual void writeToReplayFrame(cBxReplayFrame* stream);
    virtual bool isRootTransformDirty() const;
    virtual bool hasIntersect() const;
    virtual const tBoundBox* getBoundBox() const;
    virtual float getRadius() const;
    virtual int getTransformType() const;
    virtual void setRadius(float);
    virtual void setBoundBox(const tBoundBox& boundbox);
    virtual const t4Matrix* getRootTransform();
    virtual bool runCollide(int id);
    // Overrides of base-class virtuals: the functions retail's vtable holds in their slots.
    virtual int intersect(cWorldIntersectType& w, tIntersectInfo* intInfo, int num, int flags)
        __asm__("cMagnetModifier_intersect");
};

CHECK_OFFSET(cMagnetModifier, unk_04, 0x04);
CHECK_OFFSET(cMagnetModifier, Offset, 0x10);
CHECK_OFFSET(cMagnetModifier, BoundBox, 0x20);
CHECK_OFFSET(cMagnetModifier, Radius, 0x40);
CHECK_OFFSET(cMagnetModifier, Being, 0x44);
CHECK_OFFSET(cMagnetModifier, Speed, 0x48);
CHECK_OFFSET(cMagnetModifier, Time, 0x4C);
CHECK_OFFSET(cMagnetModifier, RootTransformDirty, 0x50);
CHECK_OFFSET(cMagnetModifier, AllowCollide, 0x54);
CHECK_OFFSET(cMagnetModifier, unk_58, 0x58);
CHECK_OFFSET(cMagnetModifier, Transform, 0x60);
CHECK_OFFSET(cMagnetModifier, Instance, 0xA0);
CHECK_OFFSET(cMagnetModifier, unk_A4, 0xA4);
CHECK_SIZE(cMagnetModifier, 0xB0);
RETAIL_VTABLE_ALIAS("_vt$15cMagnetModifier", "cMagnetModifier_vtbl")

#endif /* OBJECT_MAGNETMODIFIER_H */
