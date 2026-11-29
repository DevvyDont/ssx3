#ifndef INTERSECT_WORLDINTTYPES_H
#define INTERSECT_WORLDINTTYPES_H

// cWorldIntersectType: the base of every world-intersection query shape (cWorldSphTree, cWorldSphere, cWorldLine,
// cWorldRider):
// precision, transformed flag, an optional reject normal and the query's world bound box, then the vptr. The nash
// queries (cBXNash_terrainIntersect / _staticObjectIntersect, cOverlapList_terrainIntersect / _staticObjectIntersect)
// take one and read its box (boxMax / boxMin) for the overlap test.
// EA's header: ../source/intersect/worldinttypes.h ([P] the preview's inline assert "!isTransformed" files under it).
// Size 0x60: [O] On Tour's cWorldIntersectType is 0x60; [R] the derived classes (intersect/worldsphtree.h,
// worldsphere.h, worldline.h, worldrider.h) put their first member at 0x60 (worldrider.h still writes this base out
// inline).
// Retail bools are words (useRejectNormal at 0x8, On Tour 0x5); every other offset equals On Tour's.
//
// A real class; cWorldSphTree, cWorldSphere and cWorldLine derive from it, cWorldRider stays flat (it is held by
// value). Evidence tags: [O] On Tour's DWARF; [P] the preview; [R] the derived ctors; [U] how retail code uses the
// field.

#include "layout.h"
#include "bx/math3d.h"

struct bxSphereTree;
struct tIntersectInfo;
struct tPatchRecord;
struct tPolyModelMesh;
struct tAIFwdDiff;
struct t2Vector;
struct tIntHint;
struct t3Vector;

// cWorldIntersectType::mPrecision. [O] On Tour's enum tIntPrecision, names and values; [U] the cWorldSphTree ctor
// stores Low or Med, cBXNash_getGroundHeight builds its line with High; cWorldIntersectType_IsPatchInt walks the coarse
// cells for Low and refines a High hit's uv (virtual slot 8).
enum tIntPrecision { kIntPrecision_Low = 0, kIntPrecision_Med = 1, kIntPrecision_High = 2 };

struct cWorldIntersectType {
    int mPrecision;                 // 0x000 [O] tIntPrecision; [R] cWorldSphTree ctor: 0 when isLow, else 1
    int isTransformed;              // 0x004 [O] bool (retail word); [P] assert !isTransformed; [U] Transform 1,
                                    //       UnTransform 0
    int useRejectNormal;            // 0x008 [O] bool (retail word: On Tour 0x5); [U] cWorldIntersectType_IsMeshInt
    char unk_00C[0x4];              // 0x00C padding
    t4Vector rejectNormal;          // 0x010 [O]; [U] cWorldIntersectType_IsMeshInt / _IsPatchInt
    t4Vector boxMax;                // 0x020 [O]; [R] the derived ctors; [U] the nash queries' box (views sQuery_334458 /
                                    //       sQuery_333EF8 / sQry_336F30 / sQry_335D78 max at 0x20)
    t4Vector boxMin;                // 0x030 [O]; [R] ditto; [U] ditto (min at 0x30)
    t4Vector boxCenter;             // 0x040 [O]; [R] the derived ctors
    // 0x050: the vptr (the size rounds up to 0x60, the class's 16-byte alignment). [R] the derived ctors / dtors store
    //   their vtable here. Slots: [R] cWorldSphTree_vtbl / cWorldSphere_vtbl / cWorldRider_vtbl 1-9 (10 is the derived
    //   destructor, where there is one); [O] On Tour's cWorldIntersectType: names and order (its pure entries lost
    //   their parameters: those come from On Tour's cWorldSphTree / cWorldRider).
    virtual void Transform(const t4Matrix& mat, float scale) = 0;                       // 1 [R] cWorldSphTree_Transform (t4Matrix*, float)
    virtual void UnTransform() = 0;                                                      // 2
    virtual float GetIdealParam() const = 0;                                             // 3
    virtual bool IsTriInt(const t4Vector& a, const t4Vector& b, const t4Vector& c, const t4Vector& n, t4Vector& ipos, t4Vector& inorm, float& param) const = 0; // 4
    virtual bool Is2SidedTriInt(const t4Vector& a, const t4Vector& b, const t4Vector& c, const t4Vector& n, t4Vector& ipos, t4Vector& inorm, float& param) const = 0; // 5
    virtual int IsSphTreeInt(bxSphereTree* tree, tIntersectInfo* ti, int num) const = 0;  // 6 [U] callers pass num (64); the
                                    //   implementations ignore it
    virtual int IsBoxInt(const t3Vector& bMin, const t3Vector& bMax, tIntersectInfo* ti, int num) const = 0; // 7 ditto
    virtual void IntersectSubPatch(const tPatchRecord* pPatch, float& s, float& t, t4Vector& ipos, t4Vector& inorm, float& param) const; // 8 cWorldIntersectType_IntersectSubPatch
    virtual bool IsInBoxTransformed(const t3Vector& bMin, const t3Vector& bMax) const = 0; // 9 ([O] const t3vect&, t3Vector's base there)

    // Methods bound to their retail symbols by asm labels.
    int IsMeshInt(tPolyModelMesh* mesh, int is2Sided, tIntersectInfo* ti) const
        __asm__("cWorldIntersectType_IsMeshInt");
    bool IsPatchInt(const tPatchRecord* pPatch, tAIFwdDiff* pFwdDiff, t4Vector& ipos, t4Vector& inorm, float& hitParam,
                    t2Vector& uv, tIntHint* hint) const __asm__("cWorldIntersectType_IsPatchInt");
};

// Where the vptr sits (it follows the class's own data; the size rounds up to 0x60): for the hand-written slot calls
// that stay (VPTR_AT; VPTR_OF would give 0x5C).
#define WORLDINTERSECTTYPE_VPTR 0x50

CHECK_OFFSET(cWorldIntersectType, mPrecision, 0x000);
CHECK_OFFSET(cWorldIntersectType, isTransformed, 0x004);
CHECK_OFFSET(cWorldIntersectType, useRejectNormal, 0x008);
CHECK_OFFSET(cWorldIntersectType, unk_00C, 0x00C);
CHECK_OFFSET(cWorldIntersectType, rejectNormal, 0x010);
CHECK_OFFSET(cWorldIntersectType, boxMax, 0x020);
CHECK_OFFSET(cWorldIntersectType, boxMin, 0x030);
CHECK_OFFSET(cWorldIntersectType, boxCenter, 0x040);
CHECK_SIZE(cWorldIntersectType, 0x60);

#endif /* INTERSECT_WORLDINTTYPES_H */
