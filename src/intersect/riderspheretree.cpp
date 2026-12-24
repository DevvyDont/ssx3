#include "common.h"
#include "eefpu.h"
#include "vu0.h"
#include "world/worldview.h"
#include "ai/rider.h"
#include "intersect/worldline.h"
#include "intersect/worldrider.h"
#include "intersect/worldsphere.h"
#include "ui/uithing.h"
#include "bx/math3d.h"
#include "intersect/riderspheretree.h"
#include "bx/memory.h"
#include "ealib/mem.h"

#ifdef SKIP_ASM
#include "intersect/riderspheretree_shared.h"
#endif



//100%
INCLUDE_ASM("intersect/riderspheretree", cRiderSphereTree_cRiderSphereTree__FP16cRiderSphereTree);
#ifdef SKIP_ASM
inline void* operator new[](unsigned int, void* p) { return p; }

// tSphereList with On Tour's (implicit) default constructor, which ours lacks: [O] On Tour's tSphereList lists one (its
// t4Vector has an empty constructor); [R] the constructors keep the dead array-constructor loop over sphList (li 0x13,
// li -1), which only a non-POD element type produces. Not in the header: cWorldRider embeds a cRiderSphereTree and
// calls its constructor by hand, which an implicit member constructor would duplicate.
struct tSphereListInit : tSphereList {
    tSphereListInit() {}
};

/**
 * Constructs a rider sphere tree with its 20 spheres and no source assigned (both IDs -1).
 *
 * @return @p self
 */
cRiderSphereTree* cRiderSphereTree_cRiderSphereTree(cRiderSphereTree* self)
{
    new (self->sphList) tSphereListInit[20];
    self->boundBone = -1;
    self->sphMask = 0xFFFFFFFF;
    return self;
}
#endif

//100%
INCLUDE_ASM("intersect/riderspheretree", cRiderSphereTree_cRiderSphereTree1);
#ifdef SKIP_ASM
/**
 * Copy-constructs a rider sphere tree: builds its sphere list and assigns the source tree to it.
 *
 * Runs the (empty) constructor over the 20 sphere entries and calls cRiderSphereTree_operatorE with @p src. Nothing
 * calls it.
 *
 * @param src  the tree to copy
 * @return @p self
 */
// NOTE: the array's offset is unconstrained by the target: the empty-ctor loop is deleted
// (vec_mark), leaving only the dead `li 0x13; li -1` pair.
void* cRiderSphereTree::cRiderSphereTree1(cRiderSphereTree* src)
{
    new (sphList) tSphereListInit[20];
    operatorE(src);
    return ((void*)this);
}
#endif

//100%
INCLUDE_ASM("intersect/riderspheretree", cRiderSphereTree__cRiderSphereTree);
#ifdef SKIP_ASM
/**
 * Destroys a rider sphere tree; the only work is freeing the object when asked to.
 *
 * @param flags  g++ destructor flags; bit 0 set frees the object's memory
 */
extern "C" void cRiderSphereTree__cRiderSphereTree(cRiderSphereTree* self, int flags)
{
    if (flags & 1) {
        operator_delete((int*)self);
    }
}
#endif

//100%
INCLUDE_ASM("intersect/riderspheretree", cRiderSphereTree_Init1);
#ifdef SKIP_ASM
/**
 * Sets a rider sphere tree up as a single sphere of the given radius with no bones (a cursor).
 *
 * Sets the sphere mask (+0x28) to all ones, the sphere count (+0x2C) to 1, the bounding radius (+0x20) and sphere 0's
 * radius (+0x40) to @p radius, the bound bone (+0x24) and sphere 0's bone (+0x44) to -1 and the pose array (+0x0) to 0.
 * Nothing calls it.
 *
 * @param radius  the sphere's radius (On Tour cursorRadius)
 */
void cRiderSphereTree::Init1(float radius)
{
    sphMask = 0xFFFFFFFF;
    listLen = 1;
    boundRad = radius;
    sphList[0].rad = radius;
    boundBone = -1;
    sphList[0].bone = -1;
    bonePoses = 0;
}
#endif

//100%
INCLUDE_ASM("intersect/riderspheretree", cRiderSphereTree_Init);
#ifdef SKIP_ASM
/**
 * Sets up a rider's collision spheres: one per listed bone, plus a bounding sphere.
 *
 * Sets the parent to -1, stores the count @p n and, per sphere, the bone id and radius (+0x44/+0x40 in
 * 0x20-byte entries); then the bone pose array, the bound bone and its radius. The C calls the bound bone `user`
 * (On Tour _boundBone).
 *
 * @param poses   the rider's bone poses (On Tour _bonePoses)
 * @param n       number of spheres
 * @param ids     bone index of each sphere
 * @param radii   radius of each sphere
 * @param user    bone of the bounding sphere (On Tour _boundBone)
 * @param radius  radius of the bounding sphere
 */
void cRiderSphereTree::Init(tPose* poses, int n, const int* ids, const float* radii, int user, float radius)
{
    sphMask = 0xFFFFFFFF;
    listLen = n;
    for (int i = 0; i < listLen; i++) {
        sphList[i].bone = ids[i];
        sphList[i].rad = radii[i];
    }
    bonePoses = poses;
    boundRad = radius;
    boundBone = user;
}
#endif

//100%
INCLUDE_ASM("intersect/riderspheretree", cRiderSphereTree_operatorE);
#ifdef SKIP_ASM
/**
 * Copies a rider sphere tree into this one.
 *
 * Copies the pose array pointer (+0x0), bounding sphere (+0x10, +0x20), bound bone (+0x24), sphere mask (+0x28), count
 * (+0x2C) and the count x 0x20 bytes of the sphere list (+0x30, MEM_copy). Called by cRiderSphereTree_cRiderSphereTree1 and
 * cWorldRider_Transform.
 *
 * @param src  the tree to copy (On Tour copy)
 * @return @p self
 */
cRiderSphereTree* cRiderSphereTree::operatorE(cRiderSphereTree* src)
{
    bonePoses = src->bonePoses;
    boundRad = src->boundRad;
    boundCen = (src->boundCen);
    boundBone = src->boundBone;
    listLen = src->listLen;
    sphMask = ((int)src->sphMask);
    MEM_copy(((char*)&sphList[0]), ((char*)&src->sphList[0]), listLen << 5);
    return this;
}
#endif

//100%
INCLUDE_ASM("intersect/riderspheretree", cRiderSphereTree_Update);
#ifdef SKIP_ASM
/**
 * Sets a rider sphere tree's spheres and bounding sphere from explicit centres and radii.
 *
 * Stores @p n as listLen, copies each centre and radius into sphList and sets the bounding sphere (boundCen,
 * boundRad). Bones are not touched. Called by cWipeoutMotion_updateBoardSphereTree.
 *
 * @param n  number of spheres (On Tour numSphere)
 * @param pos  the sphere centres (On Tour sphCenter)
 * @param radii  the sphere radii (On Tour sphRadius)
 * @param center  the bounding sphere's centre (On Tour boundCenter)
 * @param radius  its radius (On Tour boundRadius)
 */
void cRiderSphereTree::Update(int n, const t4Vector* pos, const float* radii, const t4Vector& center, float radius)
{
    listLen = n;
    for (int i = 0; i < listLen; i++) {
        sphList[i].cen = pos[i];
        sphList[i].rad = radii[i];
    }
    boundCen = center;
    boundRad = radius;
}
#endif

//100%
INCLUDE_ASM("intersect/riderspheretree", cRiderSphereTree_Update1);
#ifdef SKIP_ASM
/**
 * Moves a rider sphere tree's spheres to the current positions of their bones.
 *
 * Each listed sphere's centre becomes the position (P) of its bone in the pose array (bonePoses), and the bounding
 * centre that of the bound bone (boundBone). The sphere mask
 * is ignored. Called by cRider_updateCollideInfo.
 *
 */
void cRiderSphereTree::Update1()
{
    for (int i = 0; i < listLen; i++) {
        sphList[i].cen = bonePoses[sphList[i].bone].P;
    }
    boundCen = bonePoses[boundBone].P;
}
#endif

//100%
INCLUDE_ASM("intersect/riderspheretree", cRiderSphereTree_ApplyOffset);
#ifdef SKIP_ASM
/**
 * Moves a rider sphere tree by an offset: its bounding centre and every sphere centre.
 *
 * Called by cRider_reactToCollision and cWipeoutMotion_resolveThrownBoard.
 *
 * @param node  the rider sphere tree (this)
 * @param offset  the offset to add (On Tour offset)
 */
// boundCen += *offset, then every sphere's cen += *offset
void cRiderSphereTree::ApplyOffset(const t4Vector& offset)
{
    boundCen += offset;
    for (int i = 0; i < listLen; i++) {
        sphList[i].cen += offset;
    }
}
#endif

//100%
INCLUDE_ASM("intersect/riderspheretree", cRiderSphereTree_ApplyTransform);
#ifdef SKIP_ASM
// (s, s, s, 1): the uniform scale as a vector.
struct tUniformScale {
    float x, y, z, w;
    tUniformScale(float s) { x = s; y = s; z = s; w = 1.0f; }
};

// The component-wise product a * b.
struct tScaledVector : t4Vector {
    tScaledVector(const t4Vector& a, const tUniformScale& b)
    {
        x = a.x * b.x;
        y = a.y * b.y;
        z = a.z * b.z;
        w = a.w * b.w;
    }
};

/**
 * Moves a sphere tree node and its child spheres by a matrix, then scales their positions and radii.
 *
 * @param mat  the transform (On Tour const t4Matrix& mat)
 * @param scale  uniform scale applied after the transform
 */
void cRiderSphereTree::ApplyTransform(const t4Matrix& mat, float scale)
{
    tUniformScale sc(scale);
    boundCen = tScaledVector(mtxMulVec_9B90(mat, &boundCen), sc);
    boundRad = boundRad * scale;
    for (int i = 0; i < listLen; i++) {
        sphList[i].cen = tScaledVector(mtxMulVec_9B90(mat, &sphList[i].cen), sc);
        sphList[i].rad = sphList[i].rad * scale;
    }
}
#endif

//100%
INCLUDE_ASM("intersect/riderspheretree", cRiderSphereTree_GetBoundBox);
#ifdef SKIP_ASM
/**
 * Computes the bounding box of all of a rider sphere tree's spheres.
 *
 * Starts the box at the bounding centre (boundCen) and grows it by every listed sphere's centre +/- radius, ignoring
 * the sphere mask (cRiderSphereTree_GetMaskBoundBox honours it). Nothing calls it.
 *
 * @param box  receives the box: min at +0x0, max at +0x10 (On Tour bb)
 */
// Bounding box of all child spheres, seeded with the node's own center.
void cRiderSphereTree::GetBoundBox(tBoundBox* box)
{
    box->MinPoint = box->MaxPoint = boundCen;
    for (int i = 0; i < listLen; i++) {
        tSphereList* child = &sphList[i];
        float childRadius = child->rad;
        float bound;
        bound = child->cen.x - childRadius;
        if (bound < box->MinPoint.x)
            box->MinPoint.x = bound;
        bound = child->cen.y - childRadius;
        if (bound < box->MinPoint.y)
            box->MinPoint.y = bound;
        bound = child->cen.z - childRadius;
        if (bound < box->MinPoint.z)
            box->MinPoint.z = bound;
        bound = child->cen.x + childRadius;
        if (box->MaxPoint.x < bound)
            box->MaxPoint.x = bound;
        bound = child->cen.y + childRadius;
        if (box->MaxPoint.y < bound)
            box->MaxPoint.y = bound;
        bound = child->cen.z + childRadius;
        if (box->MaxPoint.z < bound)
            box->MaxPoint.z = bound;
    }
}
#endif

//100%
INCLUDE_ASM("intersect/riderspheretree", cRiderSphereTree_GetMaskBoundBox);
#ifdef SKIP_ASM
struct sSphereKid_9DC8 {
    t4Vector pos;     // 0x00
    float radius;           // 0x10
    int pad[3];
};

struct sSphereBox_9DC8 {
    char pad_0x00[0x10];
    t4Vector center;  // 0x10
    float radius;           // 0x20
    int pad_0x24;
    unsigned int mask;      // 0x28
    int count;              // 0x2C
    sSphereKid_9DC8 kids[1]; // 0x30
};

/**
 * Computes the bounding box of the rider spheres selected by the tree's mask.
 *
 * Starts from an empty box (min 1e10, max -1e10). With no bits in sphMask (+0x28) the box is the bounding sphere's
 * (boundCen +0x10, boundRad +0x20); otherwise it grows the box by each masked sphere of sphList (+0x30, listLen +0x2C
 * entries of 0x20 bytes) as centre plus and minus radius.
 *
 * @param mnp   out: the box minimum
 * @param mxp   out: the box maximum
 */
void cRiderSphereTree::GetMaskBoundBox(t4Vector& mnp, t4Vector& mxp) const
{
    sSphereBox_9DC8* node = (sSphereBox_9DC8*)this;
    t4Vector* mn = (t4Vector*)&mnp;
    t4Vector* mx = (t4Vector*)&mxp;
    *mn = t4Vector(1.0e10f, 1.0e10f, 1.0e10f, 1.0f);
    *mx = t4Vector(-1.0e10f, -1.0e10f, -1.0e10f, 1.0f);
    if (node->mask == 0) {
        *mn = node->center - t4Vector(node->radius, node->radius, node->radius, 0.0f);
        *mx = node->center + t4Vector(node->radius, node->radius, node->radius, 0.0f);
        return;
    }
    for (int i = 0; i < node->count; i++) {
        if (node->mask & (1 << i)) {
            t4Vector radVect(node->kids[i].radius, node->kids[i].radius, node->kids[i].radius, 1.0f);
            t4Vector corner = node->kids[i].pos - radVect;
            if (corner.x < mn->x) mn->x = corner.x;
            if (corner.y < mn->y) mn->y = corner.y;
            if (corner.z < mn->z) mn->z = corner.z;
            corner = node->kids[i].pos + radVect;
            if (corner.x > mx->x) mx->x = corner.x;
            if (corner.y > mx->y) mx->y = corner.y;
            if (corner.z > mx->z) mx->z = corner.z;
        }
    }
}
#endif

//100%
INCLUDE_ASM("intersect/riderspheretree", cRiderSphereTree_IsRiderCollision);
#ifdef SKIP_ASM
/**
 * Tests two rider sphere trees against each other and returns the first overlapping pair of spheres.
 *
 * Returns 0 when the bounding spheres are apart. Otherwise each sphere of @p nodeA that reaches @p nodeB's bounding
 * sphere is tested against each of @p nodeB's spheres; the first overlapping pair sets *@p outA = n x overlap (n the
 * unit vector from A's sphere to B's, overlap = rA + rB - distance) and *@p outB = A's centre - n x (rA - overlap), and
 * returns 1. That contact point lies on the side of A's sphere away from B, apparently a sign slip (SphereTree_isSphereCollision's
 * equivalent moves towards the other body). Sphere masks are ignored and the first hit wins, not the deepest. Called by
 * cRider_checkOpponentCollisions.
 *
 * @param nodeB  the other rider's tree (On Tour oppBoarder)
 * @param outA  out: the overlap vector (On Tour overlap)
 * @param outB  out: the contact point (On Tour loc)
 * @return true on contact, else false
 */
bool cRiderSphereTree::IsRiderCollision(const cRiderSphereTree& nodeB, t4Vector& outA, t4Vector& outB)
{
    t4Vector delta;
    float sum;
    float ss;
    float dd;
    sum = nodeB.boundRad + boundRad;
    delta = nodeB.boundCen - boundCen;
    ss = sum * sum;
    dd = Vec4Dot(delta, delta);
    if (ss < dd)
        return false;
    for (int i = 0; i < listLen; i++) {
        sum = nodeB.boundRad + sphList[i].rad;
        delta = nodeB.boundCen - sphList[i].cen;
        ss = sum * sum;
        dd = Vec4Dot(delta, delta);
        if (ss < dd)
            continue;
        for (int j = 0; j < nodeB.listLen; j++) {
            sum = nodeB.sphList[j].rad + sphList[i].rad;
            delta = nodeB.sphList[j].cen - sphList[i].cen;
            ss = sum * sum;
            dd = Vec4Dot(delta, delta);
            if (!(ss < dd)) {
                t4Vector n = Vec4Normalize(delta);
                float overlap = sum - SqrtF(dd);
                outA = n * overlap;
                outB = sphList[i].cen - n * (sphList[i].rad - overlap);
                return true;
            }
        }
    }
    return false;
}
#endif

//100%
INCLUDE_ASM("intersect/riderspheretree", cRiderSphereTree_IsTriCollision);
#ifdef SKIP_ASM
struct sKid_A1C0 {
    sV_A1C0 pos;        // 0x00
    float radius;       // 0x10
    int pad[3];
};

struct sNode_A1C0 {
    char pad_0x00[0x10];
    sV_A1C0 center;     // 0x10
    float radius;       // 0x20
    int pad_0x24;
    unsigned int mask;  // 0x28
    int count;          // 0x2C
    sKid_A1C0 kids[1];  // 0x30
};

// PORT: the unit declares gIsPointInsideTri with four pointer args; callers also pass a float tolerance in $f12.
extern "C" bool gIsPointInsideTri_eps(t4Vector* a, t4Vector* b, t4Vector* c, t4Vector* d,
        float eps) __asm__("gIsPointInsideTri");

// Does the segment from the point v is measured from along e come within sqrt(rr)?
static inline int SegHit_A1C0(const sV_A1C0& v, float d2, const sV_A1C0& e, float rr)
{
    float len = Vec4Length(e);
    float t = Dot_A1C0(v, e) / len;
    if (t < 0.0f) {
        return 0;
    }
    float h = d2 - t * t;
    if (rr < h) {
        return 0;
    }
    if (len < t - SqrtF(rr - h)) {
        return 0;
    }
    return 1;
}

static inline int Touch_A1C0(const sV_A1C0& c, float r, sV_A1C0* p, sV_A1C0* a, sV_A1C0* b, sV_A1C0* q)
{
    if (gIsPointInsideTri_eps(p, a, b, q, 0.0001f) != 0) {
        return 1;
    }
    float rr = r * r;
    sV_A1C0 v = c - *p;
    float d2 = Dot_A1C0(v, v);
    if (d2 < rr) {
        return 1;
    }
    if (SegHit_A1C0(v, d2, *a - *p, rr)) {
        return 1;
    }
    if (SegHit_A1C0(v, d2, *b - *p, rr)) {
        return 1;
    }
    sV_A1C0 v2 = c - *a;
    if (SegHit_A1C0(v2, Dot_A1C0(v2, v2), *b - *a, rr)) {
        return 1;
    }
    return 0;
}

// PORT: the unit declares it later as (void*, int, int, int, int, t4Vector*, int); defined under its own name bound to the symbol.
extern "C" bool cRiderSphereTree_IsTriCollision_impl(sNode_A1C0* self, sV_A1C0* p, sV_A1C0* a, sV_A1C0* b, sV_A1C0* n,
        sV_A1C0* outPush, sV_A1C0* outPoint) __asm__("cRiderSphereTree_IsTriCollision");
/**
 * Tests the rider's collision spheres against a triangle (one-sided).
 *
 * Returns 0 when the bounding sphere's centre is farther from the triangle's plane than its radius; otherwise
 * checks the projected centre and each sphere against the triangle (gIsPointInsideTri) and returns the deepest
 * penetration in @p outPush and its contact point in @p outPoint.
 *
 * @param point1         first triangle corner
 * @param point2         second triangle corner
 * @param point3         third triangle corner
 * @param n         the triangle's unit normal
 * @param outPush   out: how far to push the rider out (On Tour overlap)
 * @param outPoint  out: the contact point (On Tour loc)
 * @return true on contact
 */
extern "C" bool cRiderSphereTree_IsTriCollision_impl(sNode_A1C0* self, sV_A1C0* point1, sV_A1C0* point2,
        sV_A1C0* point3, sV_A1C0* n, sV_A1C0* outPush, sV_A1C0* outPoint)
{
    float dist = Dot_A1C0(*n, self->center - *point1);
    float sphereRadius = self->radius;
    if (sphereRadius < __builtin_fabsf(dist)) {
        return false;
    }
    sV_A1C0 contactPoint = self->center - *n * dist;
    if (!Touch_A1C0(self->center, sphereRadius, point1, point2, point3, &contactPoint)) {
        return false;
    }
    if (self->mask == 0) {
        *outPush = *n * (sphereRadius - dist);
        *outPoint = contactPoint;
        return true;
    }
    float best = 1.0e10f;
    for (int i = 0; i < self->count; i++) {
        if (self->mask & (1 << i)) {
            dist = Dot_A1C0(*n, self->kids[i].pos - *point1);
            sphereRadius = self->kids[i].radius;
            if (__builtin_fabsf(dist) < sphereRadius && dist < best) {
                contactPoint = self->kids[i].pos - *n * dist;
                if (Touch_A1C0(self->kids[i].pos, sphereRadius, point1, point2, point3, &contactPoint)) {
                    *outPush = *n * (sphereRadius - dist);
                    *outPoint = contactPoint;
                    best = dist;
                }
            }
        }
    }
    return best != 1.0e10f;
}
#endif

//100%
INCLUDE_ASM("intersect/riderspheretree", cRiderSphereTree_Is2SidedTriCollision);
#ifdef SKIP_ASM
typedef t4Vector sV_AA28;

struct sKid_AA28 {
    sV_AA28 pos;        // 0x00
    float radius;       // 0x10
    int pad[3];
};

struct sNode_AA28 {
    char pad_0x00[0x10];
    sV_AA28 center;     // 0x10
    float radius;       // 0x20
    int pad_0x24;
    unsigned int mask;  // 0x28
    int count;          // 0x2C
    sKid_AA28 kids[1];  // 0x30
};

// PORT: the unit declares gIsPointInsideTri with four pointer args; callers also pass a float tolerance in $f12.
extern "C" bool gIsPointInsideTri_eps(t4Vector* a, t4Vector* b, t4Vector* c, t4Vector* d,
        float eps) __asm__("gIsPointInsideTri");

// Does the segment from the point v is measured from along e come within sqrt(rr)?
static inline int SegHit_AA28(const sV_AA28& v, float d2, const sV_AA28& e, float rr)
{
    float len = Vec4Length(e);
    float t = Vec4Dot(v, e) / len;
    if (t < 0.0f) {
        return 0;
    }
    float h = d2 - t * t;
    if (rr < h) {
        return 0;
    }
    if (len < t - SqrtF(rr - h)) {
        return 0;
    }
    return 1;
}

static inline int Touch_AA28(const sV_AA28& c, float r, sV_AA28* p, sV_AA28* a, sV_AA28* b, sV_AA28* q)
{
    if (gIsPointInsideTri_eps(p, a, b, q, 0.0001f) != 0) {
        return 1;
    }
    float rr = r * r;
    sV_AA28 v = c - *p;
    float d2 = Vec4Dot(v, v);
    if (d2 < rr) {
        return 1;
    }
    if (SegHit_AA28(v, d2, *a - *p, rr)) {
        return 1;
    }
    if (SegHit_AA28(v, d2, *b - *p, rr)) {
        return 1;
    }
    sV_AA28 v2 = c - *a;
    if (SegHit_AA28(v2, Vec4Dot(v2, v2), *b - *a, rr)) {
        return 1;
    }
    return 0;
}

// PORT: the unit declares it later as (void*, int, int, int, int, t4Vector*, int); defined under its own name bound to the symbol.
extern "C" bool cRiderSphereTree_Is2SidedTriCollision_impl(sNode_AA28* self, sV_AA28* p, sV_AA28* a, sV_AA28* b,
        sV_AA28* np, sV_AA28* outPush, sV_AA28* outPoint) __asm__("cRiderSphereTree_Is2SidedTriCollision");
/**
 * Tests the rider's collision spheres against a triangle from either side.
 *
 * Like cRiderSphereTree_IsTriCollision, but the normal is flipped first when the spheres are behind the triangle.
 *
 * @param point1         first triangle corner
 * @param point2         second triangle corner
 * @param point3         third triangle corner
 * @param np        the triangle's unit normal
 * @param outPush   out: how far to push the rider out (On Tour overlap)
 * @param outPoint  out: the contact point (On Tour loc)
 * @return true on contact
 */
extern "C" bool cRiderSphereTree_Is2SidedTriCollision_impl(sNode_AA28* self, sV_AA28* point1, sV_AA28* point2,
        sV_AA28* point3, sV_AA28* np, sV_AA28* outPush, sV_AA28* outPoint)
{
    sV_AA28 n = *np;
    float dist = Vec4Dot(n, self->center - *point1);
    float sphereRadius = self->radius;
    if (sphereRadius < __builtin_fabsf(dist)) {
        return false;
    }
    if (dist < 0.0f) {
        dist = -dist;
        n = n * -1.0f;
    }
    sV_AA28 contactPoint = self->center - n * dist;
    if (!Touch_AA28(self->center, sphereRadius, point1, point2, point3, &contactPoint)) {
        return false;
    }
    if (self->mask == 0) {
        *outPush = n * (sphereRadius - dist);
        *outPoint = contactPoint;
        return true;
    }
    float best = 1.0e10f;
    for (int i = 0; i < self->count; i++) {
        if (self->mask & (1 << i)) {
            dist = Vec4Dot(n, self->kids[i].pos - *point1);
            sphereRadius = self->kids[i].radius;
            if (dist < sphereRadius && dist < best) {
                contactPoint = self->kids[i].pos - n * dist;
                if (Touch_AA28(self->kids[i].pos, sphereRadius, point1, point2, point3, &contactPoint)) {
                    *outPush = n * (sphereRadius - dist);
                    *outPoint = contactPoint;
                    best = dist;
                }
            }
        }
    }
    return best != 1.0e10f;
}
#endif

//100%
INCLUDE_ASM("intersect/riderspheretree", cRiderSphereTree_IsBoxCollision);
#ifdef SKIP_ASM
extern "C" bool gIsBoxSphereInt(const void* a, const void* b, const void* center, void* box, void* boxMin,
                                void* boxMax, float radius);

struct sSphereHit_B2B8 {
    char pad_0x00[0x10];
    t4Vector center; // 0x10
    float radius;       // 0x20
    int pad_0x24;
    unsigned int mask;  // 0x28
    int count;          // 0x2C
};

/**
 * Tests a rider sphere tree against an axis-aligned box.
 *
 * Tests the bounding sphere (+0x10, +0x20) with gIsBoxSphereInt; a miss returns 0. With an empty sphere mask (+0x28) that
 * result is final: *@p outPos = face normal x depth and *@p hit = the contact point. Otherwise, for each masked sphere
 * index it keeps the deepest result, but every iteration re-tests the bounding sphere rather than the indexed sphere
 * (+0x30 list), so the listed spheres are never looked at: likely a bug. Called by cWorldRider_IsBoxInt.
 *
 * @param boxMin  the box minimum (On Tour bMin)
 * @param boxMax  the box maximum (On Tour bMax)
 * @param outPos  out: the push-out vector (On Tour overlap)
 * @param hit  out: the contact point (On Tour loc)
 * @return true on contact, else false
 */
bool cRiderSphereTree::IsBoxCollision(const t3Vector& boxMin, const t3Vector& boxMax, t4Vector* outPos,
                                      tIntersectInfo* hit)
{
    sSphereHit_B2B8* self = (sSphereHit_B2B8*)this;
    t4Vector* outNormal = (t4Vector*)hit;
    t4Vector normal;
    t4Vector dir;
    float dist;
    if (gIsBoxSphereInt(&boxMin, &boxMax, &self->center, &normal, &dir, &dist, self->radius) == 0) {
        return false;
    }
    if (self->mask == 0) {
        *outPos = dir * dist;
        *outNormal = normal;
        return true;
    }
    float best = -1.0f;
    for (int i = 0; i < self->count; i++) {
        if (self->mask & (1 << i)) {
            if (gIsBoxSphereInt(&boxMin, &boxMax, &self->center, &normal, &dir, &dist, self->radius) && best < dist) {
                *outPos = dir * dist;
                *outNormal = normal;
                best = dist;
            }
        }
    }
    return best != -1.0f;
}
#endif
