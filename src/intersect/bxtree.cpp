#include "vtable.h"
#include "common.h"
#include "vu0.h"
#include "intersect/spheretree.h"
#include "intersect/riderspheretree.h"
#include "object/rollermodifier.h"
#include "bx/math3d.h"
#include "render/ps2graphicsman.h"
#include "bx/memory.h"
#include "ealib/mem.h"
#include "render/lightman.h"

//100%
INCLUDE_ASM("intersect/bxtree", bxSphereTree_operatorE);
#ifdef SKIP_ASM
/**
 * Copies a sphere tree's placement and static info into this one.
 *
 * Copies the eight axis vectors (+0x0..+0x7F), the centre (+0x80) and the 0x80-byte static info (+0xC0), then points
 * the info pointer (+0x98) at this tree's own copy. The scale (+0x90), worst case (+0x94) and sort axes (+0x9C) are not
 * copied. Called by cRollerModifier_cRollerModifier, cWorldSphTree_Transform and cRollerModifier_cRollerModifier1.
 *
 * @param src  the tree to copy (On Tour aTree)
 * @return @p self
 */
bxSphereTree* bxSphereTree::operatorE(bxSphereTree* src)
{
    int i;
    for (i = 0; i < 8; i++) {
        ((&axis[0]))[i] = ((&src->axis[0]))[i];
    }
    (*(&transCenter)) = (*(&src->transCenter));
    (*(&staticInfo)) = (*(&src->staticInfo));
    treeInfo = &staticInfo;
    return this;
}
#endif

//100%
INCLUDE_ASM("intersect/bxtree", bxSphereTree_Load);
#ifdef SKIP_ASM
/**
 * Sets up a sphere tree from its packed data in a loaded collision resource.
 *
 * Returns 0 for a null @p buf. Otherwise stores the tree id, points the tree's info pointer at its own info block,
 * copies the header fields (lengths, level count, centre, extents) out of the buffer with MEM_copy, points the
 * level table (+0x20) and the packed bit tree (+0x24, or +0x28 when not compressed) into the buffer and caches
 * the centre with w = 1.
 *
 * @param buf  the packed tree data (On Tour staticBuf)
 * @param aTreeID   the tree's id (On Tour aTreeID)
 * @return the number of bytes of @p buf the tree uses
 */
int bxSphereTree::Load(char* buf, int aTreeID)
{
    if (buf == 0) {
        return 0;
    }
    staticInfo.treeID = aTreeID;
    staticInfo.lastBufID = 0;
    treeInfo = &staticInfo;
    staticInfo.refCount = 1;
    int len0;
    int len1;
    MEM_copy(&len0, buf, 4);
    MEM_copy(&len1, buf + 4, 4);
    MEM_copy(&this->treeInfo->isCompressed, buf + 0x8, 4);
    MEM_copy(&this->treeInfo->depth, buf + 0xC, 4);
    MEM_copy(&this->treeInfo->rootCenter[0], buf + 0x10, 0xC);
    MEM_copy(&this->treeInfo->centerOfMass[0], buf + 0x1C, 0xC);
    MEM_copy(&this->treeInfo->momentOfInertia[0][0], buf + 0x28, 36);
    MEM_copy(&this->treeInfo->invMomentOfInertia, buf + 0x4C, 36);
    char* cursor = buf + 0x70;
    this->treeInfo->levels = (tLevel*)cursor;
    cursor += (this->treeInfo->depth + 1) * 0xC;
    this->treeInfo->cmpTree = (unsigned char*)cursor;
    cursor += len1;
    cursor += len0;
    tSphTreeInfo* treeInfo = (tSphTreeInfo*)((char*)(this->treeInfo));
    if (treeInfo->isCompressed != 0) {
        treeInfo->bitTree = 0;
    } else {
        treeInfo->bitTree = (unsigned char*)((char*)treeInfo->cmpTree);
    }
    t4Vector centre;
    tSphTreeInfo* infoBlock = (tSphTreeInfo*)((char*)(this->treeInfo));
    centre.x = infoBlock->rootCenter[0];
    centre.y = infoBlock->rootCenter[1];
    centre.z = infoBlock->rootCenter[2];
    centre.w = 1.0f;
    (*(&transCenter)) = centre;
    return cursor - buf;
}
#endif

//100%
INCLUDE_ASM("intersect/bxtree", bxSphereTree_IsRiderTreeCollision);
#ifdef SKIP_ASM
extern "C" int SphereTree_isSphereCollision(void* self, void* pos, float radius, void* out, int a3, int a4, int a5,
                                            int a6);


/**
 * Tests a sphere tree against a rider's spheres.
 *
 * Makes sure the tree's data buffer is loaded (SphereTree_AllocBuf when the info word +0x8 is set; the buffer goes to
 * info +0x28), then tests the rider's bounding sphere (+0x10, radius +0x20) with SphereTree_isSphereCollision from the
 * root (centre +0x80). A miss returns false. A hit returns true when the rider has no sphere list (+0x2C = 0);
 * otherwise each listed sphere (from +0x30, 0x20 bytes each) is tested and the first hit returns true. The push-out and
 * contact outputs are filled by SphereTree_isSphereCollision. Called by cWorldRider_IsSphTreeInt.
 *
 * @param shape  the rider's sphere tree (On Tour const cRiderSphereTree*)
 * @param outPush  out: how far to push apart (On Tour overlap)
 * @param outContact  out: the contact point (On Tour loc)
 * @return true on contact, else false
 */
bool bxSphereTree::IsRiderTreeCollision(const cRiderSphereTree* shape, int outPush, int outContact)
{
    tSphTreeInfo* tree = treeInfo;
    if (tree->isCompressed != 0) {
        treeInfo->bitTree = SphereTree_AllocBuf(tree);
    }
    if (SphereTree_isSphereCollision(this, ((float*)&shape->boundCen), shape->boundRad, &transCenter, 0, 0, outPush,
            outContact) == 0) {
        return false;
    }
    if (shape->listLen == 0) {
        return true;
    }
    for (int i = 0; i < shape->listLen; i++) {
        if (SphereTree_isSphereCollision(this, ((float*)&((&shape->sphList[0]))[i].cen), ((&shape->sphList[0]))[i].rad,
                &transCenter, 0, 0, outPush, outContact) != 0) {
            return true;
        }
    }
    return false;
}
#endif

//100%
INCLUDE_ASM("intersect/bxtree", bxSphereTree_Is2SidedTriCollision);
#ifdef SKIP_ASM
/**
 * Tests the sphere tree against a triangle from either side.
 *
 * Returns 0 when the tree's centre (+0x80) is farther from the triangle's plane than its radius
 * (SphereTree_GetRadius). Otherwise flips the normal to face the tree when needed and runs SphereTree_IsTriCollision (the one-sided
 * test), which fills the push-out vector and contact point.
 *
 * @param point1    first triangle corner
 * @param point2   second triangle corner
 * @param point3   third triangle corner
 * @param dir  the triangle's unit normal
 * @param overlap   out: how far to push the tree out (On Tour overlap)
 * @param loc   out: the contact point (On Tour loc)
 * @return 1 on contact
 */
int bxSphereTree::Is2SidedTriCollision(t4Vector* point1, t4Vector* point2, t4Vector* point3, t4Vector* dir,
                                       t4Vector& overlap, t4Vector& loc)
{
    float dot;
    {
        t4Vector toCentre = Vec4SubNoClobber(*(&transCenter), *point1);
        dot = Vec4Dot(*dir, toCentre);
    }
    if (((SphereTree*)this)->GetRadius() < __builtin_fabsf(dot)) {
        return 0;
    }
    if (dot < 0.0f) {
        t4Vector nd = Vec4ScaleNoClobber(*dir, -1.0f);
        return ((SphereTree*)this)->IsTriCollision(point1, point2, point3, &nd, overlap, loc);
    }
    return ((SphereTree*)this)->IsTriCollision(point1, point2, point3, dir, overlap, loc);
}
#endif

//100%
INCLUDE_ASM("intersect/bxtree", bxSphereTree_Draw);
#ifdef SKIP_ASM
/**
 * Debug-draws a sphere tree's occupied leaf cells.
 *
 * Makes sure the tree's data buffer is loaded (as bxSphereTree_IsRiderTreeCollision does) and calls bxSphereTree_drawLeaves from the root: centre
 * +0x80, level 0, index 0, down to the depth stored at info +0xC. Nothing calls it.
 *
 */
void bxSphereTree::Draw()
{
    tSphTreeInfo* temp_4;

    temp_4 = (tSphTreeInfo*)((void*)treeInfo);
    if ((temp_4->isCompressed) != 0) {
        treeInfo->bitTree = SphereTree_AllocBuf(temp_4);
    }
    drawLeaves(treeInfo->depth, &transCenter, 0, 0);
}
#endif
//100%
INCLUDE_ASM("intersect/bxtree", bxSphereTree_drawLeaves);
#ifdef SKIP_ASM
/**
 * Recursively draws the occupied leaf cells of a sphere tree as magenta boxes.
 *
 * Above the target level each set bit i of the occupancy byte at @p off (the info's bitTree) selects child i: its
 * centre is @p pos plus axis[i] scaled by the next level's cenOffset (the info's levels table), and its index is off +
 * (i + 1) x the level's indexOffset. At the target level it draws a box of size the level's radius x the tree's scale
 * at @p pos in colour (1, 0, 1, 0) through DrawSphere (virtual slot 87) of cGraphicsMan_TheGraphicsMan. Called by
 * bxSphereTree_Draw and itself.
 *
 * @param end  the level whose cells are drawn (On Tour desLevel)
 * @param pos  this cell's centre (On Tour center)
 * @param level  this cell's level
 * @param off  this cell's index into the occupancy bytes (On Tour index)
 */
void bxSphereTree::drawLeaves(int end, t4Vector* pos, int level, int off)
{
    if (level < end) {
        float levelOffset = treeInfo->levels[level + 1].cenOffset;
        for (int i = 0; i < 8; i++) {
            if ((treeInfo->bitTree[off] >> i) & 1) {
                t4Vector sum;
                t4Vector offsetVec;
                t4Vector tmpVec;
                Vec4ScaleOutNoClobber(tmpVec, axis[i], levelOffset);
                offsetVec = tmpVec;
                Vec4AddOut(tmpVec, *pos, offsetVec);
                sum = tmpVec;
                int st = (treeInfo->levels)[level].indexOffset;
                drawLeaves(end, &sum, level + 1, (i + 1) * st + off);
            }
        }
    } else {
        cPS2GraphicsMan* w = cGraphicsMan_TheGraphicsMan;
#if RETAIL_VTABLES
        sVEntry<void(void*, float, void*, void*, int)>* vtable =
            (sVEntry<void(void*, float, void*, void*, int)>*)VPTR_OF(cGraphicsMan, w);
        sVEntry<void(void*, float, void*, void*, int)>* vt = &vtable[87]; // DrawSphere
        void* thisp = vthis(w, *vt);
        t4Vector color;
        float boxSize = (treeInfo->levels)[level].radius * scale;
        color.x = 1.0f;
        color.y = 0.0f;
        color.z = 1.0f;
        color.w = 0.0f;
        vt->fn(thisp, boxSize, pos, &color, 4);
#else
        t4Vector color;
        float boxSize = (treeInfo->levels)[level].radius * scale;
        color.x = 1.0f;
        color.y = 0.0f;
        color.z = 1.0f;
        color.w = 0.0f;
        w->DrawSphere(pos, &color.x, boxSize, 4);
#endif /* RETAIL_VTABLES */
    }
}
#endif
