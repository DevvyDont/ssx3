#ifndef INTERSECT_WORLDSPHERE_H
#define INTERSECT_WORLDSPHERE_H
#pragma interface

// cWorldSphere: a world-intersection query shaped as a sphere (centre + radius), a cWorldIntersectType. The Nash
// grid's terrain/static-object intersectors call its virtuals (Transform into a model's space, IsTriInt,
// IsSphTreeInt, IsBoxInt, ...); tAvalancheNode_calculate builds one on the stack. EA's source:
// d:/ssx/code/source/intersect/worldsphere.cpp (preview asserts); retail methods are in the intersect/riderspheretree
// splat unit (0x32FB48..0x3303F0) plus GetIdealParam in intersect/worldsphtree (0x340A18).
// Vtable cWorldSphere_vtbl (0x0048E650, 9 slots: Transform, UnTransform, GetIdealParam, IsTriInt, Is2SidedTriInt,
// IsSphTreeInt, IsBoxInt, cWorldIntersectType_IntersectSubPatch__FPv, IsInBoxTransformed; no destructor slot), stored
// by the only constructor cWorldSphere_cWorldSphere.
// Size 0xA0: On Tour's cWorldSphere is 0xA0; retail's last member origRad is at 0x90 and the class is 16-byte
// aligned (t4Vector members). Base: cWorldIntersectType (0x00-0x60; EA header intersect/worldinttypes.h, preview
// asserts).
//
// A real C++ class (`#pragma interface`; the equate after it binds g++'s vtable name to the retail table; the
// overrides take the base's On Tour signatures). Evidence tags:
//   [R] retail constructor cWorldSphere_cWorldSphere (stores 0x0, 0x4, 0x8, 0x20, 0x30, 0x40, the vptr 0x50, 0x60,
//       0x70, 0x80, 0x90);
//   [U] how retail code uses the field (src/intersect/riderspheretree.cpp, the retail asm; cWorldIntersectType's own
//       methods cWorldIntersectType_IsMeshInt / _IsPatchInt for the base);
//   [O] SSX On Tour's DWARF (class cWorldIntersectType 0x60, class cWorldSphere 0xA0). On Tour's bools are 1 byte
//       (isTransformed 0x4, useRejectNormal 0x5); retail's are words (0x4, 0x8). Every other offset equals retail's.
// The preview's cWorldIntersectType was 0x10 smaller (tools/layout_xlate.py: preview 0x50/0x60 -> retail 0x60/0x70).

#include "layout.h"
#include "vtable.h"
#include "bx/math3d.h"
#include "intersect/worldinttypes.h"

struct t4Vector;
struct tIntersectInfo;

struct cWorldSphere : cWorldIntersectType {
    // inherited from cWorldIntersectType (0x000-0x05F): mPrecision ([R] ctor: 0 when isLow, else 1; [U]
    // GetIdealParam returns -1 when 0), isTransformed ([R] ctor 0; [U] Transform 1, UnTransform 0), useRejectNormal
    // ([R] ctor 0), rejectNormal, boxMax / boxMin ([R] ctor: centre +/- radius, w = 1), boxCenter ([R] ctor: the
    // centre), the vptr (0x050: [R] cWorldSphere_vtbl; [U] IsMeshInt / IsPatchInt call virtuals through it)
    t4Vector cen;                   // 0x060 [O]; [R] ctor = acen; [U] Transform = mat * origCen, UnTransform = origCen;
                                    //       IsTriInt/Is2SidedTriInt/isIntersectingPlane/edgeSphereCollision/IsInBoxTransformed read it,
                                    //       IsSphTreeInt/IsBoxInt pass &cen
    float rad;                      // 0x070 [O]; [R] ctor = arad; [U] Transform = scale * origRad, UnTransform =
                                    //       origRad;
                                    //       GetIdealParam returns 2 * rad; every test reads it (lwc1)
    char unk_074[0xC];              // 0x074 padding (t4Vector alignment)
    t4Vector origCen;               // 0x080 [O]; [R] ctor = acen; [U] Transform/UnTransform read it
    float origRad;                  // 0x090 [O]; [R] ctor = arad; [U] Transform/UnTransform read it
    char unk_094[0xC];              // 0x094 padding (16-byte aligned class)

    cWorldSphere(const t4Vector& sphereCenter, int flag, float sphereRadius) __asm__("cWorldSphere_cWorldSphere");

    // The cWorldIntersectType virtuals (cWorldSphere_vtbl slots 1-7 and 9; slot 8 is the base's IntersectSubPatch).
    virtual void Transform(const t4Matrix& mat, float scale) __asm__("cWorldSphere_Transform");
    virtual void UnTransform() __asm__("cWorldSphere_UnTransform");
    virtual float GetIdealParam() const __asm__("cWorldSphere_GetIdealParam");
    virtual bool IsTriInt(const t4Vector& vertA, const t4Vector& vertB, const t4Vector& vertC, const t4Vector& plane,
                          t4Vector& outPos, t4Vector& outDir, float& outDist) const __asm__("cWorldSphere_IsTriInt");
    virtual bool Is2SidedTriInt(const t4Vector& vertA, const t4Vector& vertB, const t4Vector& vertC,
                                const t4Vector& plane, t4Vector& outPos, t4Vector& outDir, float& outDist) const
        __asm__("cWorldSphere_Is2SidedTriInt");
    virtual int IsSphTreeInt(bxSphereTree* tree, tIntersectInfo* hit, int) const __asm__("cWorldSphere_IsSphTreeInt");
    virtual int IsBoxInt(const t3Vector& bMin, const t3Vector& bMax, tIntersectInfo* box, int) const
        __asm__("cWorldSphere_IsBoxInt");
    virtual bool IsInBoxTransformed(const t3Vector& mn, const t3Vector& mx) const
        __asm__("cWorldSphere_IsInBoxTransformed");

    // Methods bound to their retail symbols by asm labels.
    bool edgeSphereCollision(const t4Vector& vert0, const t4Vector& vert1, const t4Vector& vert2) const
        __asm__("cWorldSphere_edgeSphereCollision");
    bool isIntersectingPlane(const t4Vector& plane, const t4Vector& point, float& out) const
        __asm__("cWorldSphere_isIntersectingPlane");
};

CHECK_OFFSET(cWorldSphere, cen, 0x060);
CHECK_OFFSET(cWorldSphere, rad, 0x070);
CHECK_OFFSET(cWorldSphere, unk_074, 0x074);
CHECK_OFFSET(cWorldSphere, origCen, 0x080);
CHECK_OFFSET(cWorldSphere, origRad, 0x090);
CHECK_OFFSET(cWorldSphere, unk_094, 0x094);
CHECK_SIZE(cWorldSphere, 0xA0);
RETAIL_VTABLE_ALIAS("_vt$12cWorldSphere", "cWorldSphere_vtbl")

extern "C" t4Vector closestPointOnLine(t4Vector* lineStart, t4Vector* lineEnd, t4Vector* testPoint);

#endif /* INTERSECT_WORLDSPHERE_H */
