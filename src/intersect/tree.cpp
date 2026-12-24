#include "common.h"
#include "eefpu.h"
#include "vu0.h"
#include "ai/rider.h"
#include "intersect/worldline.h"
#include "intersect/worldrider.h"
#include "intersect/worldsphere.h"
#include "intersect/spheretree.h"
#include "ui/uithing.h"
#include "bx/math3d.h"
#include "bx/mathconst.h"
#include "bx/memory.h"

#ifdef SKIP_ASM
#include "intersect/riderspheretree_shared.h"
#endif

// R5900 128-bit GPR quadword, for functions that copy a 16-byte block via a
// single lq/sq pair instead of word-by-word.
typedef int cQuad128 __attribute__((mode(TI)));

#ifdef SKIP_ASM
inline void* operator new[](unsigned int, void* p) { return p; }

extern "C" bool gIsBoxSphereInt(const void* a, const void* b, const void* center, void* box, void* boxMin,
                                void* boxMax, float radius);
#endif

//100%
INCLUDE_ASM("intersect/tree", __10SphereTree);
#ifdef SKIP_ASM
// t4Vector with On Tour's empty default constructor (ours has none): constructing axis[8] leaves only the dead loop
// setup (li 7, li -1), which only a non-POD element type produces.
struct tConstructedVector : t4Vector {
    tConstructedVector() {}
};
extern "C" void SphereTree_init(SphereTree* self);

/**
 * Constructs an empty sphere tree: no treeInfo and default axes (SphereTree_init).
 */
SphereTree::SphereTree()
{
    new (axis) tConstructedVector[8];
    treeInfo = 0;
    init();
}
#endif

//100%
INCLUDE_ASM("intersect/tree", SphereTree_init);
#ifdef SKIP_ASM
/**
 * Resets a sphere tree's placement: default axes (gSphTreeAlignAxis), centre at the origin (+0x80) and scale 1 (+0x90).
 */
void SphereTree::init()
{
    t4Vector* dst = (t4Vector*)this;
    for (int i = 0; i < 8; i++) {
        dst[i] = gSphTreeAlignAxis[i];
    }
    transCenter = t4vect_Origin;
    scale = 1.0f;
}
#endif

//100%
INCLUDE_ASM("intersect/tree", SphereTree_GetRadius);
#ifdef SKIP_ASM
/**
 * Returns a sphere tree's radius: its root level's radius times its scale.
 *
 * Reads the first level radius of the tree info (+0x98, levels at +0x20) and multiplies by the scale (+0x90). Called by
 * bxSphereTree_Is2SidedTriCollision and the cWorldSphTree functions.
 *
 * @return the radius
 */
float SphereTree::GetRadius() const
{
    tSphTreeInfo* tree = treeInfo;
    void* levels = tree->levels;
    return *(float*)levels * scale;
}
#endif

//100%
INCLUDE_ASM("intersect/tree", SphereTree_GetResolution);
#ifdef SKIP_ASM
struct sSphereRadius12 {
    float value;
    int pad[2];
};

/**
 * Returns the tree's collision resolution: half the radius of the level at the tree's depth, times its scale.
 *
 * Reads treeInfo (+0x98): levels[depth].radius (levels at +0x20, depth at +0xC) * scale (+0x90) * 0.5.
 *
 * @return the resolution
 */
float SphereTree::GetResolution() const
{
    tSphTreeInfo* treeInfo = this->treeInfo;
    int idx = treeInfo->depth;
    sSphereRadius12* tab = (sSphereRadius12*)treeInfo->levels;
    return tab[idx].value * scale * 0.5f;
}
#endif

//100%
INCLUDE_ASM("intersect/tree", SphereTree_AddOffset);
#ifdef SKIP_ASM
struct sSphereVec4_C5E0 {
    float x, y, z, w;
    sSphereVec4_C5E0() {}
    sSphereVec4_C5E0(float* n) { x = n[5]; y = n[6]; z = n[7]; w = 1.0f; }
} __attribute__((aligned(16)));

// PORT: PS2-only VU0 inline asm (a + b).
static inline sSphereVec4_C5E0 Add_C5E0(const sSphereVec4_C5E0& a, const t4Vector& b)
{
#if EE_INLINE_ASM
    sSphereVec4_C5E0 r;
    __asm__(
        "lqc2      $vf3, %1\n"
        "lqc2      $vf4, %2\n"
        "vadd.xyzw $vf5, $vf3, $vf4\n"
        "sqc2      $vf5, %0\n"
        : "=m"(r)
        : "m"(a), "m"(b)
        : "memory");
    return r;
#else
    sSphereVec4_C5E0 r;
    r.x = a.x + b.x;
    r.y = a.y + b.y;
    r.z = a.z + b.z;
    r.w = a.w + b.w;
    return r;
#endif /* EE_INLINE_ASM */
}

/**
 * Places a sphere tree at its stored root centre plus an offset.
 *
 * Sets the centre (+0x80) to the tree info's root centre (info +0x14, w = 1) + @p offset, unlike SphereTree_MoveOffset,
 * which adds to the current centre. Nothing calls it.
 *
 * @param offset  the offset (On Tour offset)
 */
void SphereTree::AddOffset(const t4Vector& offset)
{
    float* n = (float*)treeInfo;
    sSphereVec4_C5E0 newPos = Add_C5E0(sSphereVec4_C5E0(n), offset);
    *(sSphereVec4_C5E0*)&transCenter = newPos;
}
#endif

//100%
INCLUDE_ASM("intersect/tree", SphereTree_MoveOffset);
#ifdef SKIP_ASM
/**
 * Moves the sphere tree by an offset: adds @p offset to its centre (+0x80).
 *
 * @param offset  the offset to add
 */
// self->(0x80) += *v  (4-wide VU0 add, macro mode)
// PORT: PS2-only VU0 inline asm; the PC port needs a C fallback (4 float adds).
void SphereTree::MoveOffset(t4Vector* offset)
{
#if EE_INLINE_ASM
    __asm__ __volatile__(
        ".set noreorder\n"
        "lqc2      $vf3, 0x80(%0)\n"
        "lqc2      $vf4, 0x0(%1)\n"
        "vadd.xyzw $vf5, $vf3, $vf4\n"
        "sqc2      $vf5, 0x80(%0)\n"
        ".set reorder\n"
        :
        : "r"(((void*)this)), "r"(((void*)offset))
        : "memory");
#else
    ((t4Matrix*)(((void*)this)))[2].row[0].x += ((t4Vector*)(((void*)offset)))->x;
    ((t4Matrix*)(((void*)this)))[2].row[0].y += ((t4Vector*)(((void*)offset)))->y;
    ((t4Matrix*)(((void*)this)))[2].row[0].z += ((t4Vector*)(((void*)offset)))->z;
    ((t4Matrix*)(((void*)this)))[2].row[0].w += ((t4Vector*)(((void*)offset)))->w;
#endif /* EE_INLINE_ASM */
}
#endif

//100%
INCLUDE_ASM("intersect/tree", SphereTree_TransformAbs);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
// PORT: PS2-only VU0 inline asm; the PC port needs a C fallback (4x4 matrix * vector).
static inline t4Vector mtxMulVec_C648(t4Vector* m, const t4Vector& v)
{
#if EE_INLINE_ASM
    t4Vector r;
    __asm__(
        ".set push\n"
        ".set noreorder\n"
        "lqc2         $vf8, %1\n"
        "lqc2         $vf4, 0x0(%2)\n"
        "lqc2         $vf5, 0x10(%2)\n"
        "lqc2         $vf6, 0x20(%2)\n"
        "lqc2         $vf7, 0x30(%2)\n"
        "vmulax.xyzw  ACC, $vf4, $vf8x\n"
        "vmadday.xyzw ACC, $vf5, $vf8y\n"
        "vmaddaz.xyzw ACC, $vf6, $vf8z\n"
        "vmaddw.xyzw  $vf12, $vf7, $vf8w\n"
        "sqc2         $vf12, %0\n"
        ".set pop\n"
        : "=m"(r)
        : "m"(v), "r"(m)
        : "memory");
    return r;
#else
    t4Vector r;
    r.x = m->x * v.x + m[1].x * v.y + m[2].x * v.z + m[3].x * v.w;
    r.y = m->y * v.x + m[1].y * v.y + m[2].y * v.z + m[3].y * v.w;
    r.z = m->z * v.x + m[1].z * v.y + m[2].z * v.z + m[3].z * v.w;
    r.w = m->w * v.x + m[1].w * v.y + m[2].w * v.z + m[3].w * v.w;
    return r;
#endif /* EE_INLINE_ASM */
}

// t3Vector with On Tour's (x, y, z) constructor.
struct tVector3Init : t3Vector {
    tVector3Init(float a, float b, float c) { x = a; y = b; z = c; }
};

// t4Vector with On Tour's t4Vector(const t3vect& a, float iw) constructor.
struct tVector4FromVector3 : t4Vector {
    tVector4FromVector3(const t3Vector& v, const float& ww) { x = v.x; y = v.y; z = v.z; w = ww; }
};


/**
 * Places the sphere tree with an absolute transform and scale.
 *
 * Transforms each of the four scaled default axes (gSphTreeAlignAxis) by @p transMat, storing it and its negative,
 * sets transCenter to the tree info's scaled rootCenter transformed by @p transMat, and the scale to @p scale.
 *
 * @param transMat      the transform (On Tour transMat)
 * @param scale  the scale
 */
void SphereTree::TransformAbs(t4Vector* transMat, float scale)
{
    t4Vector* pos = axis;
    t4Vector* neg = &axis[7];
    for (int i = 0; i < 4; i++) {
        pos[i] = mtxMulVec_C648(transMat, Vec4ScaleNoClobber(gSphTreeAlignAxis[i], scale));
        neg[-i] = Vec4ScaleNoClobber(pos[i], -1.0f);
    }
    tSphTreeInfo* info = treeInfo;
    transCenter = mtxMulVec_C648(transMat, tVector4FromVector3(tVector3Init(info->rootCenter[0] * scale,
        info->rootCenter[1] * scale, info->rootCenter[2] * scale), 1.0f));
    this->scale = scale;
}
#endif

//100%
INCLUDE_ASM("intersect/tree", SphereTree_TransformRel);
#ifdef SKIP_ASM
/**
 * Transforms a sphere tree's four axis directions (their opposites follow) and its centre, then scales them
 * and its radius.
 *
 * @param mat  the transform (On Tour const t4Matrix& transMat)
 * @param scale  uniform scale (On Tour s)
 */
void SphereTree::TransformRel(t4Vector* mat, float scale)
{
    for (int i = 0; i < 4; i++) {
        axis[i] = Vec4Scale(mtxMulVec_9B90(mat, &axis[i]), scale);
        axis[7 - i] = Vec4Scale(axis[i], -1.0f);
    }
    t4Vector scaledCenter;
    t4Vector transformedCenter = mtxMulVec_9B90(mat, (t4Vector*)&transCenter);
    t4Vector sc;
    sc.w = 1.0f;
    sc.x = scale;
    sc.y = scale;
    sc.z = scale;
    scaledCenter.x = transformedCenter.x * sc.x;
    scaledCenter.y = transformedCenter.y * sc.y;
    scaledCenter.z = transformedCenter.z * sc.z;
    scaledCenter.w = transformedCenter.w * sc.w;
    transCenter = scaledCenter;
    this->scale = this->scale * scale;
}
#endif

//100%
INCLUDE_ASM("intersect/tree", SphereTree_IsSphereCollision);
#ifdef SKIP_ASM
extern "C" bool SphereTree_isSphereCollision(SphereTree* self, t4Vector* a1, float f, t4Vector* pos, int a4, int a5,
        t4Vector* a6, t4Vector* a7);

/**
 * Tests a sphere tree against a sphere.
 *
 * Unpacks the tree data when needed (SphereTree_AllocBuf) and runs SphereTree_isSphereCollision from the root (centre +0x80, level 0,
 * index 0). Called by cWorldSphere_IsSphTreeInt.
 *
 * @param spherePos  the sphere's centre (On Tour aCen)
 * @param sphereRadius  its radius (On Tour aRad)
 * @param outPush  out: the overlap vector (On Tour overlap)
 * @param outContact  out: the contact point (On Tour loc)
 * @return 1 on contact, else 0
 */
int SphereTree::IsSphereCollision(t4Vector* spherePos, float sphereRadius, t4Vector& outPush, t4Vector& outContact)
{
    tSphTreeInfo* tree = treeInfo;
    if (tree->isCompressed != 0) {
        treeInfo->bitTree = SphereTree_AllocBuf(tree);
    }
    return isSphereCollision(spherePos, sphereRadius, (t4Vector*)&transCenter, 0, 0, &outPush, &outContact);
}
#endif

//100%
INCLUDE_ASM("intersect/tree", SphereTree_IsBoxCollision);
#ifdef SKIP_ASM
extern "C" bool SphereTree_isBoxCollision(SphereTree* self, t3Vector* a1, t3Vector* a2, t4Vector* pos, int a4, int a5,
        t4Vector* a6, t4Vector* a7);

/**
 * Tests a sphere tree against an axis-aligned box.
 *
 * Unpacks the tree data when needed and runs SphereTree_isBoxCollision from the root. Called by cWorldSphTree_IsBoxInt.
 *
 * @param boxMin  the box minimum (On Tour bMin)
 * @param boxMax  the box maximum (On Tour bMax)
 * @param outPos  out: the push-out vector (On Tour overlap)
 * @param outNormal  out: the contact point (On Tour loc), despite the name
 * @return 1 on contact, else 0
 */
int SphereTree::IsBoxCollision(const t3Vector& boxMin, const t3Vector& boxMax, t4Vector& outPos, t4Vector& outNormal)
{
    tSphTreeInfo* tree = treeInfo;
    if (tree->isCompressed != 0) {
        treeInfo->bitTree = SphereTree_AllocBuf(tree);
    }
    return isBoxCollision(boxMin, boxMax, transCenter, 0, 0, outPos, outNormal);
}
#endif

//100%
INCLUDE_ASM("intersect/tree", SphereTree_IsPlaneCollision);
#ifdef SKIP_ASM
// Non-POD 16-byte vector: passed by reference to a caller-made copy.
struct sVecArg_C9B8 {
    float x, y, z, w;
    sVecArg_C9B8() {}
    sVecArg_C9B8(const sVecArg_C9B8& o) { *(cQuad128*)this = *(const cQuad128*)&o; }
} __attribute__((aligned(16)));

static inline sVecArg_C9B8 zeroW_C9B8(const sVecArg_C9B8& in)
{
    sVecArg_C9B8 r = in;
    r.w = 0;
    return r;
}

extern "C" void SphereTree_populateSortAxis_v(void* self, sVecArg_C9B8 v) __asm__("SphereTree_populateSortAxis");
extern "C" void SphereTree_checkPlaneCollision(SphereTree* self, void* a1, t4Vector* pos, int a3, int a4, t4Vector* a5, t4Vector* a6);

/**
 * Tests a sphere tree against a plane and returns the deepest penetration.
 *
 * Unpacks the tree data when needed, orders the child axes along the plane normal (SphereTree_populateSortAxis with w
 * cleared), resets the best depth (+0x94) to 0 and runs SphereTree_checkPlaneCollision from the root. Nothing calls it.
 *
 * @param plane  the plane: normal, offset in w (On Tour aPlane)
 * @param outPush  out: the push-out vector (On Tour overlap)
 * @param outContact  out: the contact point (On Tour loc)
 * @return true when some leaf sphere crosses the plane (best depth below 0), else false
 */
extern "C" bool SphereTree_IsPlaneCollision(SphereTree* self, sVecArg_C9B8* plane, t4Vector* outPush,
        t4Vector* outContact)
{
    tSphTreeInfo* tree = self->treeInfo;
    if (tree->isCompressed != 0) {
        self->treeInfo->bitTree = SphereTree_AllocBuf(tree);
    }
    SphereTree_populateSortAxis_v(self, zeroW_C9B8(*plane));
    self->worstCase = 0.0f;
    self->checkPlaneCollision(plane, (t4Vector*)&self->transCenter, 0, 0, outPush, outContact);
    if (self->worstCase < 0.0f) {
        return true;
    }
    return false;
}
#endif

//100%
INCLUDE_ASM("intersect/tree", SphereTree_IsTriCollision);
#ifdef SKIP_ASM
extern "C" void SphereTree_populateSortAxis(SphereTree* self, t4Vector* v);

/**
 * Tests the sphere tree against a triangle (one-sided).
 *
 * Fetches the unpacked tree into the cache (SphereTree_AllocBuf) when it is compressed, orders the axes along the normal
 * (SphereTree_populateSortAxis), clears the best depth (+0x94) and runs the recursive test SphereTree_checkTriCollision from the root.
 *
 * @param point1  first triangle corner
 * @param point2  second triangle corner
 * @param point3  third triangle corner
 * @param uNorm   the triangle's unit normal
 * @param overlap  out: how far to push the tree out (On Tour overlap)
 * @param loc  out: the contact point (On Tour loc)
 * @return true on contact
 */
bool SphereTree::IsTriCollision(t4Vector* point1, t4Vector* point2, t4Vector* point3, t4Vector* uNorm,
                               t4Vector& overlap, t4Vector& loc)
{
    tSphTreeInfo* treeInfo = this->treeInfo;
    if (treeInfo->isCompressed != 0) {
        this->treeInfo->bitTree = SphereTree_AllocBuf(treeInfo);
    }
    populateSortAxis(*uNorm);
    worstCase = 0.0f;
    SphereTree_checkTriCollision(
            this, point1, point2, point3, uNorm, (t4Vector*)((char*)&transCenter), 0, 0, &overlap, &loc);
    if (worstCase < 0.0f) {
        return true;
    }
    return false;
}
#endif

//100%
INCLUDE_ASM("intersect/tree", SphereTree_IsTreeCollision);
#ifdef SKIP_ASM
extern "C" bool SphereTree_isTreeCollision(SphereTree* self, SphereTree* other, t4Vector* pos, int a3, int a4,
        t4Vector* a5, t4Vector* a6);

/**
 * Tests a sphere tree against another sphere tree.
 *
 * Unpacks both trees' data when needed and runs SphereTree_isTreeCollision from this tree's root. Called by
 * cWorldSphTree_IsSphTreeInt.
 *
 * @param other  the other tree (On Tour aTree)
 * @param outPush  out: the overlap vector (On Tour overlap)
 * @param outContact  out: the contact point (On Tour loc)
 * @return 1 on contact, else 0
 */
int SphereTree::IsTreeCollision(SphereTree& other, t4Vector& outPush, t4Vector& outContact)
{
    tSphTreeInfo* tree = treeInfo;
    if (tree->isCompressed != 0) {
        treeInfo->bitTree = SphereTree_AllocBuf(tree);
    }
    tree = (tSphTreeInfo*)((void*)other.treeInfo);
    if (tree->isCompressed != 0) {
        other.treeInfo->bitTree = SphereTree_AllocBuf(tree);
    }
    return isTreeCollision((SphereTree*)&other, transCenter, 0, 0, outPush, outContact);
}
#endif

//100%
INCLUDE_ASM("intersect/tree", SphereTree_isTreeCollision);
#ifdef SKIP_ASM
struct sSphereLevel_CBF8 {
    float radius;   // 0x0
    float offset;   // 0x4
    int stride;     // 0x8
};

struct sSphereTreeInfo_CBF8 {
    char pad_0x00[0xC];
    int depth;                      // 0x0C
    char pad_0x10[0x10];
    sSphereLevel_CBF8* levels;      // 0x20
    char pad_0x24[4];
    unsigned char* masks;           // 0x28
};


/**
 * Recursively tests one sphere tree's nodes against another sphere tree.
 *
 * Each child set in this node's occupancy byte (info +0x28, index @p base) is placed at @p posp + axis i x the next
 * level's offset and tested as a sphere against @p other with SphereTree_isSphereCollision, using this level's radius x scale; a hit
 * recurses one level down. Returns 1 at the tree's depth, at level 4 (deeper levels are never tested) or for a node
 * with no children; otherwise 1 only when some child path hits.
 *
 * @param other  the other tree (On Tour aTree)
 * @param posp  this node's centre (On Tour center)
 * @param depth  this node's level (On Tour level)
 * @param base  this node's index (On Tour index)
 * @param outPush  out: the overlap vector (On Tour overlap)
 * @param outContact  out: the contact point (On Tour loc)
 * @return true on contact, else false
 */
bool SphereTree::isTreeCollision(SphereTree* other, const t4Vector& posp, int depth, int base, t4Vector& outPush,
                                t4Vector& outContact)
{
    SphereTree* self = this;
    t4Vector childPos;
    unsigned char mask = ((sSphereTreeInfo_CBF8*)self->treeInfo)->masks[base];
    if (depth < ((sSphereTreeInfo_CBF8*)self->treeInfo)->depth) {
        if (depth >= 4) {
            return true;
        }
        if (mask != 0) {
            float off = ((sSphereTreeInfo_CBF8*)self->treeInfo)->levels[depth + 1].offset;
            for (int i = 0; i < 8; i++) {
                if ((mask >> i) & 1) {
                    childPos = Vec4Add(posp, Vec4Scale(self->axis[i], off));
                    if (other->isSphereCollision((t4Vector*)(&childPos),
                            ((sSphereTreeInfo_CBF8*)self->treeInfo)->levels[depth].radius * self->scale,
                            (t4Vector*)(&other->transCenter), 0, 0, &outPush, &outContact) &&
                        self->isTreeCollision(other, childPos, depth + 1,
                                (i + 1) * ((sSphereTreeInfo_CBF8*)self->treeInfo)->levels[depth].stride + base,
                                outPush, outContact)) {
                        return true;
                    }
                }
            }
            return false;
        }
    }
    return true;
}
#endif

//100%
INCLUDE_ASM("intersect/tree", SphereTree_isSphereCollision);
#ifdef SKIP_ASM
struct sSphereLevel_CDB0 {
    float radius;   // 0x0
    float offset;   // 0x4
    int stride;     // 0x8
};

struct sSphereTreeInfo_CDB0 {
    char pad_0x00[0xC];
    int depth;                      // 0x0C
    char pad_0x10[0x10];
    sSphereLevel_CDB0* levels;      // 0x20
    char pad_0x24[4];
    unsigned char* masks;           // 0x28
};


/**
 * Recursively tests a sphere tree node against a sphere.
 *
 * Returns 0 when the sphere misses this node's sphere (level radius x scale around @p pos). Inner nodes recurse into
 * each child in the occupancy byte (placed at pos + axis i x the next level's offset) and return 1 at the first hit. A
 * leaf (at the tree's depth, or without children) sets *@p outA = n x overlap and *@p outB = the sphere centre - n x
 * (radius - overlap), n pointing from the node to the sphere, and returns 1. Called by bxSphereTree_IsRiderTreeCollision, SphereTree_IsSphereCollision,
 * SphereTree_isTreeCollision and itself.
 *
 * @param spherePos  the sphere's centre (On Tour aCen)
 * @param sphereRadius  its radius (On Tour aRad)
 * @param pos  this node's centre (On Tour center)
 * @param depth  this node's level (On Tour level)
 * @param base  this node's index (On Tour index)
 * @param outA  out: the overlap vector (On Tour overlap)
 * @param outB  out: the contact point (On Tour loc)
 * @return true on contact, else false
 */
bool SphereTree::isSphereCollision(t4Vector* spherePos, float sphereRadius, t4Vector* pos, int depth, int base,
                                  t4Vector* outA, t4Vector* outB)
{
    SphereTree* self = this;
    float sum = sphereRadius + ((sSphereTreeInfo_CDB0*)self->treeInfo)->levels[depth].radius * self->scale;
    t4Vector delta = Vec4Sub(*(t4Vector*)spherePos, *(t4Vector*)pos);
    float dd = Vec4Dot(delta, delta);
    if (!(dd < sum * sum))
        return false;
    float distance;
    unsigned char mask = ((sSphereTreeInfo_CDB0*)self->treeInfo)->masks[base];
    if (depth < ((sSphereTreeInfo_CDB0*)self->treeInfo)->depth && mask != 0) {
        distance = ((sSphereTreeInfo_CDB0*)self->treeInfo)->levels[depth + 1].offset;
        for (int i = 0; i < 8; i++) {
            if ((mask >> i) & 1) {
                t4Vector childPos = Vec4Add(*(t4Vector*)pos, Vec4Scale(self->axis[i], distance));
                if (self->isSphereCollision(spherePos, sphereRadius, (t4Vector*)(&childPos), depth + 1,
                        (i + 1) * ((sSphereTreeInfo_CDB0*)self->treeInfo)->levels[depth].stride + base, outA, outB))
                    return true;
            }
        }
        return false;
    }
    t4Vector n = Vec4Normalize(delta);
    distance = sum - SqrtF(dd);
    *(t4Vector*)outA = Vec4Scale(n, distance);
    *(t4Vector*)outB = Vec4Sub(*(t4Vector*)spherePos, Vec4Scale(n, sphereRadius - distance));
    return true;
}
#endif

//100%
INCLUDE_ASM("intersect/tree", SphereTree_isBoxCollision);
#ifdef SKIP_ASM
/**
 * Recursively tests a sphere tree node against an axis-aligned box.
 *
 * Tests this node's sphere (level radius x scale at @p pos) with gIsBoxSphereInt; a miss returns 0. Inner nodes recurse
 * into their children and return 1 at the first hit; a leaf stores the contact point in *@p outNormal and face normal x
 * depth in *@p outPos and returns 1. Called by SphereTree_IsBoxCollision and itself.
 *
 * @param boxMin  the box minimum (On Tour bMin)
 * @param boxMax  the box maximum (On Tour bMax)
 * @param pos  this node's centre (On Tour center)
 * @param depth  this node's level (On Tour level)
 * @param base  this node's index (On Tour index)
 * @param outPos  out: the push-out vector (On Tour overlap)
 * @param outNormal  out: the contact point (On Tour loc), despite the name
 * @return true on contact, else false
 */
bool SphereTree::isBoxCollision(const t3Vector& boxMin, const t3Vector& boxMax, const t4Vector& pos, int depth,
                                int base, t4Vector& outPos, t4Vector& outNormal)
{
    SphereTree* self = this;
    t4Vector normal;
    t4Vector dir;
    float dist;
    if (gIsBoxSphereInt(&boxMin, &boxMax, &pos, &normal, &dir, &dist,
                        (self->treeInfo->levels)[depth].radius * self->scale) == 0) {
        return false;
    }
    unsigned char mask = self->treeInfo->bitTree[base];
    if (depth < (self->treeInfo)->depth && mask != 0) {
        float off = (self->treeInfo->levels)[depth + 1].cenOffset;
        for (int i = 0; i < 8; i++) {
            if ((mask >> i) & 1) {
                t4Vector childPos = Vec4Add(pos, Vec4Scale(self->axis[i], off));
                if (self->isBoxCollision(boxMin, boxMax, childPos, depth + 1,
                        (i + 1) * (self->treeInfo->levels)[depth].indexOffset + base, outPos, outNormal)) {
                    return true;
                }
            }
        }
        return false;
    }
    outNormal = normal;
    outPos = Vec4Scale(dir, dist);
    return true;
}
#endif

//100%
INCLUDE_ASM("intersect/tree", SphereTree_checkPlaneCollision);
#ifdef SKIP_ASM
static inline t4Vector ZeroW_D208(const t4Vector& in)
{
    t4Vector r = in;
    r.w = 0;
    return r;
}

/**
 * Recursively finds a sphere tree's deepest penetration of a plane.
 *
 * The node's signed distance is the 4-component dot of @p plane with @p pos (the plane's w acting as its offset). Nodes
 * farther than their radius (level radius x scale) plus the best depth so far (+0x94) are skipped. Inner nodes visit
 * their children in the sorted order (+0x9C); a leaf whose distance - radius beats the best stores the plane normal x
 * that depth in *@p outA, the centre moved onto the plane in *@p outB, and the depth in +0x94. Called by SphereTree_IsPlaneCollision
 * and itself.
 *
 * @param plane  the plane (On Tour aPlane)
 * @param pos  this node's centre (On Tour center)
 * @param depth  this node's level (On Tour level)
 * @param base  this node's index (On Tour index)
 * @param outA  out: the push-out vector (On Tour overlap)
 * @param outB  out: the contact point (On Tour loc)
 */
void SphereTree::checkPlaneCollision(void* plane, t4Vector* pos, int depth, int base, t4Vector* outA, t4Vector* outB)
{
    SphereTree* self = this;
    float planeDist = Vec4Dot(*(t4Vector*)plane, *(t4Vector*)pos);
    float nodeRadius = (self->treeInfo->levels)[depth].radius * self->scale;
    if (!(planeDist < nodeRadius + self->worstCase))
        return;
    float distance;
    unsigned char mask = self->treeInfo->bitTree[base];
    if (depth < (self->treeInfo)->depth && mask != 0) {
        distance = (self->treeInfo->levels)[depth + 1].cenOffset;
        for (int i = 0; i < 8; i++) {
            int k = self->sortAxis[i];
            if ((mask >> k) & 1) {
                t4Vector childPos = Vec4Add(*(t4Vector*)pos, Vec4Scale(self->axis[k], distance));
                self->checkPlaneCollision(plane, (t4Vector*)(&childPos), depth + 1,
                        (k + 1) * (self->treeInfo->levels)[depth].indexOffset + base, outA, outB);
            }
        }
        return;
    }
    distance = planeDist - nodeRadius;
    if (distance < self->worstCase) {
        t4Vector n = ZeroW_D208(*(t4Vector*)plane);
        *(t4Vector*)outA = Vec4Scale(n, distance);
        *(t4Vector*)outB = Vec4Sub(*(t4Vector*)pos, Vec4Scale(n, planeDist));
        self->worstCase = distance;
    }
}
#endif

//100%
INCLUDE_ASM("intersect/tree", SphereTree_isSphereInsideTri);
#ifdef SKIP_ASM
// PORT: this caller passes a tolerance in $f12 that the unit's 4-arg gIsPointInsideTri never reads;
// bind the 5-arg form to the same symbol.
extern "C" bool gIsPointInsideTri_tol(t4Vector* a, t4Vector* b, t4Vector* c, t4Vector* d,
        float tol) __asm__("gIsPointInsideTri");

/**
 * Tells whether a sphere's centre lies inside a triangle: forwards to gIsPointInsideTri with tolerance 1e-4.
 *
 * A radius the caller may pass in $f12 is replaced by the tolerance. Called by SphereTree_checkTriCollision.
 *
 * @param corner1  first corner (On Tour p1)
 * @param corner2  second corner (On Tour p2)
 * @param corner3  third corner (On Tour p3)
 * @param sphereCenter  the sphere's centre (On Tour center)
 * @return 1 when the centre is inside, else 0
 */
int SphereTree::isSphereInsideTri(t4Vector* corner1, t4Vector* corner2, t4Vector* corner3, t4Vector* sphereCenter)
{
    return gIsPointInsideTri_tol(corner1, corner2, corner3, sphereCenter, 0.0001f);
}
#endif

//100%
INCLUDE_ASM("intersect/tree", SphereTree_checkTriCollision);
#ifdef SKIP_ASM
// Does the segment from the start point (e = center - start) along g pass within sqrt(rr) of the center?
static inline bool SegHit_D470(const t4Vector& e, const t4Vector& g, float ee, float rr)
{
    float len = Vec4Length(g);
    float proj = Vec4Dot(e, g) / len;
    if (proj < 0.0f) {
        return false;
    }
    float t = ee - proj * proj;
    if (rr < t) {
        return false;
    }
    if (len < proj - SqrtF(rr - t)) {
        return false;
    }
    return true;
}

// PORT: the unit's 5-arg SphereTree_isSphereInsideTri also receives the radius in $f12 here.
extern "C" int SphereTree_isSphereInsideTri_r(void* self, t4Vector* a, t4Vector* b, t4Vector* c, t4Vector* d, float r) __asm__("SphereTree_isSphereInsideTri");
// PORT: the unit declares SphereTree_checkTriCollision as returning int; it returns nothing.

/**
 * Recursive step of the sphere tree's triangle test: checks one sphere and descends into its children.
 *
 * The sphere's signed distance d from the triangle's plane is uNorm . (pos - point1); its radius r is
 * levels[depth].radius * scale (+0x90). It is skipped when it is behind the plane at the root, or when d is not below r
 * plus the deepest penetration so far (worstCase, +0x94). When the sphere's centre projected on the plane is rejected
 * by the VU0 triangle test SphereTree_isSphereInsideTri, a leaf, or a sphere smaller than 20, is skipped, and a larger one goes on
 * only if it contains point1 or touches one of the three edges.
 *
 * A non-leaf sphere (depth below both 3 and the tree's depth, with child bits in the bit tree) recurses into each
 * present child, in sortAxis (+0x9C) order, at pos + axis[k] * levels[depth + 1].cenOffset; a leaf whose d - r is below
 * worstCase stores it there, with the push-out vector uNorm * (r - d) in @p outA and the projected point in @p outB.
 *
 * @param selfp   the sphere tree (On Tour SphereTree)
 * @param point1  first triangle corner
 * @param point2  second triangle corner
 * @param point3  third triangle corner
 * @param uNorm   the triangle's unit normal
 * @param pos     this sphere's centre
 * @param depth   the tree level
 * @param base    this sphere's index at that level
 * @param outA    out: the push-out vector (On Tour overlap)
 * @param outB    out: the contact point (On Tour loc)
 */
// Sphere tree against the triangle (a1, a2, a3) moving along v: records the deepest
// penetration below self->best (*outA = push-out vector, *outB = contact point).
extern "C" void SphereTree_checkTriCollision(void* selfp, t4Vector* point1, t4Vector* point2, t4Vector* point3,
                                             t4Vector* uNorm, t4Vector* pos, int depth, int base, t4Vector* outA,
                                             t4Vector* outB)
{
    SphereTree* self = (SphereTree*)selfp;
    float planeDist = Vec4Dot(*uNorm, Vec4Sub(*pos, *point1));
    float levelRadius = self->treeInfo->levels[depth].radius * self->scale;
    if (depth == 0 && planeDist < 0.0f) {
        return;
    }
    if (!(planeDist < levelRadius + self->worstCase)) {
        return;
    }
    int leaf = 0;
    unsigned char mask = self->treeInfo->bitTree[base];
    if (!(depth < self->treeInfo->depth && depth < 3 && mask != 0)) {
        leaf = 1;
    }
    t4Vector planePoint = Vec4Sub(*pos, Vec4Scale(*uNorm, planeDist));
    if (SphereTree_isSphereInsideTri_r(self, point1, point2, point3, &planePoint, levelRadius) == 0) {
        if (leaf) {
            return;
        }
        if (levelRadius < 20.0f) {
            return;
        }
        t4Vector fromCorner1 = Vec4Sub(*pos, *point1);
        float rr = levelRadius * levelRadius;
        float ee = Vec4Dot(fromCorner1, fromCorner1);
        if (rr < ee) {
            t4Vector edge12 = Vec4Sub(*point2, *point1);
            bool miss = !SegHit_D470(fromCorner1, edge12, ee, rr);
            if (miss) {
                t4Vector edge13 = Vec4Sub(*point3, *point1);
                miss = !SegHit_D470(fromCorner1, edge13, ee, rr);
                if (miss) {
                    t4Vector fromCorner2 = Vec4Sub(*pos, *point2);
                    float ee3 = Vec4Dot(fromCorner2, fromCorner2);
                    t4Vector edge23 = Vec4Sub(*point3, *point2);
                    miss = !SegHit_D470(fromCorner2, edge23, ee3, rr);
                    if (miss) {
                        return;
                    }
                }
            }
        }
    }
    if (!leaf) {
        float offset = self->treeInfo->levels[depth + 1].cenOffset;
        for (int i = 0; i < 8; i++) {
            int k = self->sortAxis[i];
            if ((mask >> k) & 1) {
                t4Vector childPos = Vec4Add(*pos, Vec4Scale(self->axis[k], offset));
                SphereTree_checkTriCollision(self, point1, point2, point3, uNorm, &childPos, depth + 1,
                    (k + 1) * self->treeInfo->levels[depth].indexOffset + base, outA, outB);
            }
        }
        return;
    }
    float offset = planeDist - levelRadius;
    if (offset < self->worstCase) {
        t4Vector n = Vec4Scale(*uNorm, -offset);
        *outA = n;
        *outB = planePoint;
        self->worstCase = offset;
    }
}
#endif

//100%
INCLUDE_ASM("intersect/tree", BXSORT_shell);
#ifdef SKIP_ASM
extern int BXSORT_shell_inctable[];

/**
 * Shell-sorts an array of keys into descending order, moving a parallel value array with them.
 *
 * Gaps come from the table BXSORT_shell_inctable, starting with the largest gap below @p n.
 *
 * @param n     number of entries
 * @param keys  the sort keys (On Tour value)
 * @param vals  the values carried along (On Tour index)
 */
// Shell sort of keys[] (descending) carrying vals[] along, gap table BXSORT_shell_inctable.
extern "C" void BXSORT_shell(int n, int* keys, int* vals)
{
    int k = 1;
    while (BXSORT_shell_inctable[k] < n) {
        k++;
    }
    int gap;
    for (;;) {
        gap = BXSORT_shell_inctable[--k];
        for (int i = gap; i < n; i++) {
            int key = keys[i];
            int val = vals[i];
            int j = i - gap;
            do {
                if (keys[j] >= key) {
                    break;
                }
                keys[j + gap] = keys[j];
                vals[j + gap] = vals[j];
                j -= gap;
            } while (j >= 0);
            keys[j + gap] = key;
            vals[j + gap] = val;
        }
        if (gap < 2) {
            break;
        }
    }
}
#endif

//100%
INCLUDE_ASM("intersect/tree", SphereTree_populateSortAxis);
#ifdef SKIP_ASM
/**
 * Orders the tree's eight child axes by how far they point against a direction, most opposed first.
 *
 * Projects each of the four axes (+0x0) on -1000 times @p vdir (the four opposite axes get the negated value) and sorts
 * the eight indices in sortAxis (+0x9C) by it, descending, with BXSORT_shell.
 *
 * @param vdir   the direction (On Tour norm)
 */
void SphereTree::populateSortAxis(const t4Vector& vdir)
{
    SphereTree* self = this;
    t4Vector* dir = (t4Vector*)&vdir;
    int keys[8];
    t4Vector scaledDir = Vec4ScaleNoClobber(*dir, -1000.0f);
    int i;
    for (i = 0; i < 4; i++) {
        int n = (int)Vec4Dot(self->axis[i], scaledDir);
        keys[i] = n;
        keys[7 - i] = -n;
        self->sortAxis[i] = i;
        self->sortAxis[7 - i] = 7 - i;
    }
    BXSORT_shell(8, keys, self->sortAxis);
}
#endif

//100%
INCLUDE_ASM("intersect/tree", SphereTree_initCache);
#ifdef SKIP_ASM
// PORT: operator_new__FUi really takes (size, tag, flags, d); bound by asm label as a placement operator new[].
void* operator new[](unsigned int size, const char* tag, int flags, int d) __asm__("operator_new__FUi");

/**
 * Allocates the sphere-tree decompression caches: small and big buffers, each holding a full octree of its
 * depth.
 *
 * All buffers start unassigned (-1).
 *
 * @param nSmall  number of small buffers (On Tour numBufs)
 * @param smallDepth  octree depth of a small buffer (On Tour bufDepth)
 * @param nBig  number of big buffers (On Tour numBigBufs)
 * @param threshold  octree depth of a big buffer, also kept in SphereTree::bigBufDepth (On Tour bigDepth)
 */
// Allocates the two decompression caches; each buffer holds a full octree of the given depth
// (1 + 8 + 64 + ... nodes).
void SphereTree::initCache(int nSmall, int smallDepth, int nBig, int threshold)
{
    int smallSize = 0;
    int bigSize = 0;
    int i;
    int k;
    SphereTree::bigBufDepth = threshold;
    k = 1;
    for (i = 0; i <= smallDepth; i++) {
        smallSize += k;
        k <<= 3;
    }
    k = 1;
    for (i = 0; i <= SphereTree::bigBufDepth; i++) {
        bigSize += k;
        k <<= 3;
    }
    SphereTree::buffers = 0;
    SphereTree::bufID = 0;
    SphereTree::bigBuffers = 0;
    SphereTree::bigBufID = 0;
    if (nSmall != 0) {
        SphereTree::buffers = new ("SphereTreeCache", 0, 0) void*[nSmall];
        SphereTree::bufID = new ("SphereTreeCache", 0, 0) int[nSmall];
    }
    if (nBig != 0) {
        SphereTree::bigBuffers = new ("SphereTreeCache", 0, 0) void*[nBig];
        SphereTree::bigBufID = new ("SphereTreeCache", 0, 0) int[nBig];
    }
    for (i = 0; i < nSmall; i++) {
        SphereTree::buffers[i] = new ("SphereTreeCache", 0, 0) char[smallSize];
        SphereTree::bufID[i] = -1;
    }
    for (i = 0; i < nBig; i++) {
        SphereTree::bigBuffers[i] = new ("SphereTreeCache", 0, 0) char[bigSize];
        SphereTree::bigBufID[i] = -1;
    }
    SphereTree::bufNum = nSmall;
    SphereTree::bigBufNum = nBig;
    SphereTree::bufPtr = 0;
    SphereTree::bigBufPtr = 0;
}
#endif

//100%
INCLUDE_ASM("intersect/tree", SphereTree_purgeCache);
#ifdef SKIP_ASM
/**
 * Frees the cache of unpacked sphere trees.
 *
 * Frees each buffer in SphereTree::buffers and SphereTree::bigBuffers, the arrays themselves and the id tables
 * SphereTree::bufID and SphereTree::bigBufID, clearing each pointer.
 */
void SphereTree::purgeCache()
{
    if (SphereTree::buffers != 0) {
        for (int i = 0; i < SphereTree::bufNum; i++) {
            if (SphereTree::buffers[i] != 0) {
                cMemMan_free(SphereTree::buffers[i]);
            }
        }
        if (SphereTree::buffers != 0) {
            cMemMan_free(SphereTree::buffers);
        }
        SphereTree::buffers = 0;
    }
    if (SphereTree::bufID != 0) {
        cMemMan_free(SphereTree::bufID);
        SphereTree::bufID = 0;
    }
    if (SphereTree::bigBuffers != 0) {
        for (int i = 0; i < SphereTree::bigBufNum; i++) {
            if (SphereTree::bigBuffers[i] != 0) {
                cMemMan_free(SphereTree::bigBuffers[i]);
            }
        }
        if (SphereTree::bigBuffers != 0) {
            cMemMan_free(SphereTree::bigBuffers);
        }
        SphereTree::bigBuffers = 0;
    }
    if (SphereTree::bigBufID != 0) {
        cMemMan_free(SphereTree::bigBufID);
        SphereTree::bigBufID = 0;
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("intersect/tree", SphereTree_AllocBuf);
#ifdef SKIP_ASM
extern "C" void* sphTreeUnRLE(void* dst, void* src);

/**
 * Returns the unpacked bit tree for a sphere tree, decompressing it into a cache slot when it is not cached.
 *
 * Trees whose depth is below SphereTree::bigBufDepth use the small cache (SphereTree::buffers, SphereTree::bufID),
 * deeper ones the big one (SphereTree::bigBuffers, SphereTree::bigBufID). Checks the slot remembered in lastBufID,
 * then searches the cache for treeID; on a miss unpacks cmpTree with sphTreeUnRLE into the next slot
 * (round robin through bufPtr / bigBufPtr), records the id and remembers the slot.
 *
 * @param selfp  the tree info (On Tour tSphTreeInfo)
 * @return the unpacked bit tree
 */
extern "C" unsigned char* SphereTree_AllocBuf(tSphTreeInfo* selfp)
{
    tSphTreeInfo* self = selfp;
    int key = self->treeID;
    int* pslot = &self->lastBufID;
    if (self->depth < SphereTree::bigBufDepth) {
        if (SphereTree::bufID[*pslot] == key) {
            return (unsigned char*)SphereTree::buffers[*pslot];
        }
        for (int i = 0; i < SphereTree::bufNum; i++) {
            if (SphereTree::bufID[i] == key) {
                *pslot = i;
                return (unsigned char*)SphereTree::buffers[i];
            }
        }
        sphTreeUnRLE(SphereTree::buffers[SphereTree::bufPtr], self->cmpTree);
        SphereTree::bufID[SphereTree::bufPtr] = key;
        *pslot = SphereTree::bufPtr;
        SphereTree::bufPtr++;
        SphereTree::bufPtr %= SphereTree::bufNum;
        return (unsigned char*)SphereTree::buffers[*pslot];
    } else {
        if (SphereTree::bigBufID[*pslot] == key) {
            return (unsigned char*)SphereTree::bigBuffers[*pslot];
        }
        for (int i = 0; i < SphereTree::bigBufNum; i++) {
            if (SphereTree::bigBufID[i] == key) {
                *pslot = i;
                return (unsigned char*)SphereTree::bigBuffers[i];
            }
        }
        sphTreeUnRLE(SphereTree::bigBuffers[SphereTree::bigBufPtr], self->cmpTree);
        SphereTree::bigBufID[SphereTree::bigBufPtr] = key;
        *pslot = SphereTree::bigBufPtr;
        SphereTree::bigBufPtr++;
        SphereTree::bigBufPtr %= SphereTree::bigBufNum;
        return (unsigned char*)SphereTree::bigBuffers[*pslot];
    }
}
#endif
