#ifndef INTERSECT_WORLDRIDER_H
#define INTERSECT_WORLDRIDER_H
#pragma interface

// cWorldRider: a world-intersection query shaped as a rider's sphere tree (a cWorldIntersectType wrapping a
// cRiderSphereTree). Transform copies the wrapped tree into the private localTree and moves that into a model's space;
// the Is*Int virtuals forward to the current tree's cRiderSphereTree / bxSphereTree tests. The rider's motion code
// (cGroundMotion_checkWallCollisions, cAirMotion / cRailslideMotion_checkTerrainCollisions, cWipeoutMotion_resolve*,
// cRider_checkObjectCollisions) builds one on the stack around the rider's tree and hands it to the overlap lists.
// EA's source: d:/ssx/code/source/intersect/worldrider.cpp (preview asserts); retail: the first methods of the
// intersect/riderspheretree splat unit (0x0032F650 .. 0x0032FAC0).
// Vtable cWorldRider_vtbl (0x0048E590, 10 slots: Transform, UnTransform, GetIdealParam, IsTriInt, Is2SidedTriInt,
// IsSphTreeInt, IsBoxInt, cWorldIntersectType_IntersectSubPatch__FPv, IsInBoxTransformed, ~cWorldRider), stored by
// the constructor and the destructor _$_11cWorldRider.
// Size 0x320: [O] On Tour's cWorldRider is 0x320 with localTree (cRiderSphereTree, 0x2B0) at 0x70; [R] retail's ctor
// constructs localTree at +0x70 (cRiderSphereTree_cRiderSphereTree__FP16cRiderSphereTree) and cRiderSphereTree is
// 0x2B0 (intersect/riderspheretree.h), so the class ends at 0x320; no allocation (stack objects only; the callers'
// frames hold it with room to spare and store nothing past +0x320).
// Base: cWorldIntersectType (0x00-0x60; EA header intersect/worldinttypes.h).
// The preview's cWorldRider was different: its own useRejectNormal / rejectNormal / rigidRejecting at 0x310 / 0x320 /
// 0x330 (setRejectionNormal__11cWorldRiderRC8t4Vector, setRigidRejecting__11cWorldRiderb); retail and On Tour keep
// the reject normal in the base and have no rigidRejecting. tools/layout_xlate.py: preview 0x50/0x54 -> retail
// 0x60/0x64 (the base grew by 0x10).
//
// A real C++ class (`#pragma interface`; the equate after it binds g++'s vtable name to the retail table; the
// constructor and the overrides take On Tour's signatures, as cWorldSphTree's do). Evidence tags:
//   [R] retail constructor cWorldRider_cWorldRider (stores 0x0, 0x4, 0x8, 0x20/0x30 via GetMaskBoundBox, 0x40, the vptr
//       0x50, 0x60, 0x64, constructs 0x70) and destructor _$_11cWorldRider;
//   [U] how retail code uses the field (src/intersect/riderspheretree.cpp, the retail asm);
//   [O] SSX On Tour's DWARF (class cWorldIntersectType 0x60, class cWorldRider 0x320). On Tour's bools are 1 byte
//       (isTransformed 0x4, useRejectNormal 0x5); retail's are words (0x4, 0x8). Every other offset equals retail's.

#include "layout.h"
#include "bx/math3d.h"
#include "intersect/riderspheretree.h"
#include "intersect/worldinttypes.h"

struct t4Matrix;
struct t4Vector;
struct tIntersectInfo;

struct cWorldRider : cWorldIntersectType {
    // inherited from cWorldIntersectType (0x000-0x05F): mPrecision ([R] ctor: Low when isLow, else Med; [U]
    // GetIdealParam returns -1 for Low), isTransformed ([R] ctor 0; [U] Transform 1, UnTransform 0), useRejectNormal
    // ([R] ctor 0; [U] the motion callers set it with rejectNormal), boxMax / boxMin ([R] ctor:
    // cRiderSphereTree_GetMaskBoundBox), boxCenter ([R] ctor: (boxMin + boxMax) * 0.5), the vptr (0x050: [R]
    // cWorldRider_vtbl, ctor and dtor; [P] 0x50 in the preview's paired dtor)
    cRiderSphereTree* st;           // 0x060 [O]; [R] ctor = ast; [P] preview 0x50; [U] the current tree: every Is*Int,
                                    //       IsInBoxTransformed and GetIdealParam use it; Transform sets it to &localTree,
                                    //       UnTransform back to origSt
    cRiderSphereTree* origSt;       // 0x064 [O]; [R] ctor = ast; [P] preview 0x54; [U] UnTransform restores st from it
    char unk_068[0x8];              // 0x068 padding (localTree is 16-byte aligned)
    cRiderSphereTree localTree;     // 0x070 [O]; [R] ctor constructs it, dtor destroys it (cRiderSphereTree's ctor /
                                    //       dtor, called by hand: the fork declares neither on cRiderSphereTree);
                                    //       [U] Transform copies *st into it (cRiderSphereTree_operatorE) and
                                    //       cRiderSphereTree_ApplyTransform's it

    cWorldRider(cRiderSphereTree* ast, bool isLow) __asm__("cWorldRider_cWorldRider");
    virtual ~cWorldRider();         // g++'s own symbol _$_11cWorldRider (cWorldRider_vtbl slot 10)

    // The cWorldIntersectType virtuals (cWorldRider_vtbl slots 1-9; slot 8 is the base's IntersectSubPatch).
    virtual void Transform(const t4Matrix& mat, float scale) __asm__("cWorldRider_Transform");
    virtual void UnTransform() __asm__("cWorldRider_UnTransform__FPv");
    virtual float GetIdealParam() const __asm__("cWorldRider_GetIdealParam");
    virtual bool IsTriInt(const t4Vector& a, const t4Vector& b, const t4Vector& c, const t4Vector& n, t4Vector& ipos,
                          t4Vector& inorm, float& param) const __asm__("cWorldRider_IsTriInt");
    virtual bool Is2SidedTriInt(const t4Vector& a, const t4Vector& b, const t4Vector& c, const t4Vector& n,
                                t4Vector& ipos, t4Vector& inorm, float& param) const
        __asm__("cWorldRider_Is2SidedTriInt");
    virtual int IsSphTreeInt(bxSphereTree* tree, tIntersectInfo* ti, int num) const
        __asm__("cWorldRider_IsSphTreeInt");
    virtual int IsBoxInt(const t3Vector& bMin, const t3Vector& bMax, tIntersectInfo* ti, int num) const
        __asm__("cWorldRider_IsBoxInt");
    virtual bool IsInBoxTransformed(const t3Vector& bMin, const t3Vector& bMax) const
        __asm__("cWorldRider_IsInBoxTransformed");
};

__asm__("_vt$11cWorldRider = cWorldRider_vtbl");   // g++'s name for the retail vtable (the preview's name)

CHECK_OFFSET(cWorldRider, st, 0x060);
CHECK_OFFSET(cWorldRider, origSt, 0x064);
CHECK_OFFSET(cWorldRider, unk_068, 0x068);
CHECK_OFFSET(cWorldRider, localTree, 0x070);
CHECK_SIZE(cWorldRider, 0x320);

#endif /* INTERSECT_WORLDRIDER_H */
