#ifndef INTERSECT_WORLDSPHTREE_H
#define INTERSECT_WORLDSPHTREE_H
#pragma interface

// cWorldSphTree: a world-intersection query shaped as a sphere tree (a cWorldIntersectType wrapping a bxSphereTree).
// Transform copies the wrapped tree into a private working copy and moves that into a model's space; the Is*Int
// virtuals forward to the current tree's SphereTree_* tests. cRollerModifier::collide builds one on the stack around
// its own tree. EA's source: d:/ssx/code/source/intersect/worldsphtree.cpp (preview asserts); methods are the first
// functions of the retail intersect/worldsphtree splat unit (0x3303F0..0x3309D4).
// Vtable cWorldSphTree_vtbl (0x0048E5F0, 10 slots: Transform, UnTransform, GetIdealParam, IsTriInt, Is2SidedTriInt,
// IsSphTreeInt, IsBoxInt, cWorldIntersectType_IntersectSubPatch__FPv, IsInBoxTransformed, ~cWorldSphTree), stored by
// the constructor and the destructor.
// Size 0x70: On Tour's cWorldSphTree is 0x70; retail's last member localTree is at 0x68 and the class is 16-byte
// aligned; cRollerModifier::collide reserves 0x70 stack bytes for it. Base: cWorldIntersectType (0x00-0x60; EA header
// intersect/worldinttypes.h).
//
// A real C++ class (`#pragma interface`; the equate after it binds g++'s vtable name to the retail table; the
// constructor and the overrides take On Tour's signatures, as cWorldLine's do). Evidence tags:
//   [R] retail constructor cWorldSphTree_cWorldSphTree and destructor _$_13cWorldSphTree;
//   [U] how retail code uses the field (src/intersect/worldsphtree.cpp and the retail asm);
//   [O] SSX On Tour's DWARF (class cWorldIntersectType, class cWorldSphTree). Retail bools are words (useRejectNormal
//       at 0x8, On Tour 0x5); every other offset equals retail's.
// The preview's cWorldIntersectType was 0x10 smaller (tools/layout_xlate.py: preview 0x40/0x50/0x58 -> retail
// 0x50/0x60/0x68).

#include "layout.h"
#include "vtable.h"
#include "bx/math3d.h"
#include "bx/memman.h"
#include "intersect/worldinttypes.h"

struct bxSphereTree;
struct t4Matrix;
struct t4Vector;
struct tIntersectInfo;

struct cWorldSphTree : cWorldIntersectType {
    // inherited from cWorldIntersectType (0x000-0x05F): mPrecision ([R] ctor: Low when isLow, else Med; [U]
    // GetIdealParam returns -1 for Low), isTransformed ([R] ctor 0; [U] Transform 1, UnTransform 0), useRejectNormal
    // ([R] ctor 0), rejectNormal, boxMax / boxMin ([R] ctor: tree centre +/- SphereTree_GetRadius, w = 1), boxCenter
    // ([R] ctor: the tree's transCenter), the vptr (0x050: [R] cWorldSphTree_vtbl, ctor and dtor)
    bxSphereTree* st;               // 0x060 [O]; [R] ctor = ast; [U] the current tree: every Is*Int and GetIdealParam
                                    //       pass it to SphereTree_*; Transform sets it to localTree, UnTransform back
                                    //       to origSt
    bxSphereTree* origSt;           // 0x064 [O]; [R] ctor = ast; [U] UnTransform restores st from it
    bxSphereTree* localTree;        // 0x068 [O]; [R] ctor: cMemMan_alloc(0x140, "SphereTree") + SphereTree::SphereTree;
                                    //       dtor deletes it; [U] Transform copies st into it (bxSphereTree_operatorE)
    char unk_06C[0x4];              // 0x06C padding (16-byte aligned class)

    cWorldSphTree(bxSphereTree* ast, bool isLow) __asm__("cWorldSphTree_cWorldSphTree");
    virtual ~cWorldSphTree();       // g++'s own symbol _$_13cWorldSphTree (cWorldSphTree_vtbl slot 10)

    // The cWorldIntersectType virtuals (cWorldSphTree_vtbl slots 1-9; slot 8 is the base's IntersectSubPatch).
    virtual void Transform(const t4Matrix& mat, float scale) __asm__("cWorldSphTree_Transform");
    virtual void UnTransform() __asm__("cWorldSphTree_UnTransform__FPv");
    virtual float GetIdealParam() const __asm__("cWorldSphTree_GetIdealParam");
    virtual bool IsTriInt(const t4Vector& a, const t4Vector& b, const t4Vector& c, const t4Vector& n, t4Vector& ipos,
                          t4Vector& inorm, float& param) const __asm__("cWorldSphTree_IsTriInt");
    virtual bool Is2SidedTriInt(const t4Vector& a, const t4Vector& b, const t4Vector& c, const t4Vector& n,
                                t4Vector& ipos, t4Vector& inorm, float& param) const
        __asm__("cWorldSphTree_Is2SidedTriInt");
    virtual int IsSphTreeInt(bxSphereTree* tree, tIntersectInfo* ti, int num) const
        __asm__("cWorldSphTree_IsSphTreeInt");
    virtual int IsBoxInt(const t3Vector& bMin, const t3Vector& bMax, tIntersectInfo* ti, int num) const
        __asm__("cWorldSphTree_IsBoxInt");
    virtual bool IsInBoxTransformed(const t3Vector& bMin, const t3Vector& bMax) const
        __asm__("cWorldSphTree_IsInBoxTransformed");
};

RETAIL_VTABLE_ALIAS("_vt$13cWorldSphTree", "cWorldSphTree_vtbl")

CHECK_OFFSET(cWorldSphTree, st, 0x060);
CHECK_OFFSET(cWorldSphTree, origSt, 0x064);
CHECK_OFFSET(cWorldSphTree, localTree, 0x068);
CHECK_OFFSET(cWorldSphTree, unk_06C, 0x06C);
CHECK_SIZE(cWorldSphTree, 0x70);

extern "C" void func_003400D8(int initialize, int priority);

#endif /* INTERSECT_WORLDSPHTREE_H */
