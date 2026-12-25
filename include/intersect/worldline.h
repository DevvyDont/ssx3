#ifndef INTERSECT_WORLDLINE_H
#define INTERSECT_WORLDLINE_H
#pragma interface

// cWorldLine: a world-intersection query shaped as a line segment (start point + direction), a cWorldIntersectType.
// The rider, camera and AI code build one on the stack (cGroundMotion / cAirPredictor::simStep / cRider_putAt /
// cCamera's view-blocking test / the hand-plant and wipeout probes, cBXNash_getGroundHeight) and hand it to the Nash
// grid (cBXNash_terrainIntersect1, the overlap lists), which call its virtuals. EA's source:
// d:/ssx/code/source/intersect/worldline.cpp (preview asserts); retail methods are in the intersect/worldline
// splat unit (0x32E100..0x32F650, before cWorldRider) plus GetIdealParam in intersect/all_in_one_intersect (0x340A10).
// Vtable cWorldLine_vtbl (0x0048E6A8, 9 slots: Transform, UnTransform, GetIdealParam, IsTriInt, Is2SidedTriInt,
// IsSphTreeInt, IsBoxInt, IntersectSubPatch, IsInBoxTransformed; no destructor slot), stored by the only constructor
// cWorldLine_cWorldLine.
// Size 0xB0: On Tour's cWorldLine is 0xB0; retail's last member idealParam is at 0xA0 and the class is 16-byte
// aligned (t4Vector members); every retail caller reserves exactly 0xB0 (176) stack bytes for it (the callers build
// cWorldLine locals; cBXNash_getGroundHeight placement-news it into a char seg[176] buffer, since a local there
// moves its stack frame). Base: cWorldIntersectType (0x00-0x60; EA header intersect/worldinttypes.h, preview asserts).
//
// A real C++ class (`#pragma interface`; the equate after it binds g++'s vtable name to the retail table; the
// constructor and the overrides take On Tour's signatures, as cWorldSphere's do). Evidence tags:
//   [R] retail constructor cWorldLine_cWorldLine (stores 0x0, 0x4, 0x8, 0x20, 0x30, 0x40, the vptr 0x50, 0x60, 0x70,
//       0x80, 0x90, 0xA0);
//   [U] how retail code uses the field (src/intersect/worldinttypes.cpp, the retail asm; cWorldIntersectType's own
//       methods cWorldIntersectType_IsMeshInt / _IsPatchInt for the base);
//   [O] SSX On Tour's DWARF (class cWorldIntersectType 0x60, class cWorldLine 0xB0). On Tour's bools are 1 byte
//       (isTransformed 0x4, useRejectNormal 0x5); retail's are words (0x4, 0x8). Every other offset equals retail's.

#include "layout.h"
#include "vtable.h"
#include "bx/math3d.h"
#include "intersect/worldinttypes.h"

struct t4Vector;
struct tIntersectInfo;

struct cWorldLine : cWorldIntersectType {
    // inherited from cWorldIntersectType (0x000-0x05F): mPrecision ([R] ctor stores the precision argument, 0..2),
    // isTransformed ([R] ctor 0; [U] Transform 1, UnTransform 0), useRejectNormal ([R] ctor 0; [U]
    // cWorldIntersectType_IsMeshInt / _IsPatchInt test it), rejectNormal, boxMax / boxMin ([R] ctor: per-axis max /
    // min of the two end points, w = 1), boxCenter ([R] ctor: (boxMin + boxMax) / 2), the vptr (0x050: [R]
    // cWorldLine_vtbl; [U] Is2SidedTriInt calls IsTriInt through it)
    t4Vector p0;                    // 0x060 [O]; [R] ctor = ap0; [U] Transform = mat * origP0 * scale, UnTransform =
                                    //       origP0; IsTriInt / IsBoxInt / IntersectSubPatch / IsInBoxTransformed read it
    t4Vector dp;                    // 0x070 [O]; [R] ctor = ap1 - ap0; [U] Transform = mat * origDp * scale,
                                    //       UnTransform = origDp; Is2SidedTriInt dots it with the normal
    t4Vector origP0;                // 0x080 [O]; [R] ctor = ap0; [U] Transform / UnTransform read it
    t4Vector origDp;                // 0x090 [O]; [R] ctor = ap1 - ap0; [U] Transform / UnTransform read it
    float idealParam;               // 0x0A0 [O]; [R] ctor = aIdealParam; [U] GetIdealParam returns it (lwc1)
    char unk_0A4[0xC];              // 0x0A4 padding (16-byte aligned class)

    cWorldLine(const t4Vector& ap0, const t4Vector& ap1, float aIdealParam, tIntPrecision precision)
        __asm__("cWorldLine_cWorldLine");

    // The cWorldIntersectType virtuals (cWorldLine_vtbl slots 1-9).
    virtual void Transform(const t4Matrix& mat, float scale) __asm__("cWorldLine_Transform");
    virtual void UnTransform() __asm__("cWorldLine_UnTransform");
    virtual float GetIdealParam() const __asm__("cWorldLine_GetIdealParam__FPv");
    virtual bool IsTriInt(const t4Vector& a, const t4Vector& b, const t4Vector& c, const t4Vector& n, t4Vector& ipos,
                          t4Vector& inorm, float& param) const __asm__("cWorldLine_IsTriInt");
    virtual bool Is2SidedTriInt(const t4Vector& a, const t4Vector& b, const t4Vector& c, const t4Vector& n,
                                t4Vector& ipos, t4Vector& inorm, float& param) const
        __asm__("cWorldLine_Is2SidedTriInt");
    virtual int IsSphTreeInt(bxSphereTree* tree, tIntersectInfo* ti, int num) const
        __asm__("cWorldLine_IsSphTreeInt__FPv");
    virtual int IsBoxInt(const t3Vector& bMin, const t3Vector& bMax, tIntersectInfo* ti, int num) const
        __asm__("cWorldLine_IsBoxInt");
    virtual void IntersectSubPatch(const tPatchRecord* pPatch, float& s, float& t, t4Vector& ipos, t4Vector& inorm,
                                   float& param) const __asm__("cWorldLine_IntersectSubPatch");
    virtual bool IsInBoxTransformed(const t3Vector& bMin, const t3Vector& bMax) const
        __asm__("cWorldLine_IsInBoxTransformed");
};

RETAIL_VTABLE_ALIAS("_vt$10cWorldLine", "cWorldLine_vtbl")

CHECK_OFFSET(cWorldLine, p0, 0x060);
CHECK_OFFSET(cWorldLine, dp, 0x070);
CHECK_OFFSET(cWorldLine, origP0, 0x080);
CHECK_OFFSET(cWorldLine, origDp, 0x090);
CHECK_OFFSET(cWorldLine, idealParam, 0x0A0);
CHECK_OFFSET(cWorldLine, unk_0A4, 0x0A4);
CHECK_SIZE(cWorldLine, 0xB0);

extern t4Vector gSphTreeAlignAxis[8];

extern "C" bool gIsPointInsideTri(t4Vector* corner1, t4Vector* corner2, t4Vector* corner3, t4Vector* testPoint);
extern "C" void BXSORT_shell(int n, int* keys, int* vals);

#endif /* INTERSECT_WORLDLINE_H */
