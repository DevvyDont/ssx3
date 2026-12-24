#include "common.h"
#include "vu0.h"
#include "ai/rider.h"
#include "world/instancerecord.h"
#include "object/movenode.h"
#include "object/animframe.h"
#include "world/worldrecords.h"
#include "bx/appman.h"
#include "bx/math3d.h"
#include "object/animnode.h"
#include "object/floatingnode.h"
#include "replay/bxreplayframe.h"
#include "bx/memory.h"
#include "bx/ps2main.h"
#include "minmax.h"
#include "world/worldview.h"
#include "bx/memnew.h"
#include "util/objectinterface.h"

#ifdef SKIP_ASM
void* operator new[](unsigned int size, const char* tag, unsigned int flags, int d) __asm__("operator_new__FUi");
#endif

//100%
INCLUDE_ASM("object/floatingnode", cFloatingNode_cFloatingNode);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
struct cFloatingNode;

struct sAnimFrame_EC58 {
    char data[0x40];
    sAnimFrame_EC58() {}
};


/**
 * Constructs a floating node from a placed instance and its floating parameters.
 *
 * Runs the cMoveNode constructor cMoveNode_cMoveNode1 with node type 0xE, installs cFloatingNode_vtbl and copies the spring
 * constants from @p info: ZSpring (+0x4), ZDamp (+0x8), ASpring (+0xC), ADamp (+0x10), ForceScale (+0x14) and
 * TorqueScale (+0x18 scaled by 1e-6). Zeroes the tilt state (OX, WX, TX, OY, WY, TY), Vel, Force and Info, and sets Zo
 * and Z to the z of the instance's root translation (record + 0x40). Then calls cFloatingNode_initInfo, allocates
 * AnimMats ("FloatingMats", one 0x40-byte matrix per mesh of the instance's model), sets the RootTransformDirty bit in
 * Flags and, in the instance record's flags (+0x8), clears bit 1 and sets bit 2.
 *
 * The world script loader (src/seg/seg_1FBE38.cpp) calls it on a cMemMan_alloc(0x7C) block.
 *
 * @param bucket  the bucket the node is added to
 * @param instRecord  the instance record (tInstanceRecord) the node animates
 * @param info  the floating parameters (tMakeFloatingData): spring, damping and scale values at +0x4..+0x18
 */
cFloatingNode::cFloatingNode(int bucket, tInstanceRecord* instRecord, tMakeFloatingData* info)
    : cMoveNode(bucket, ATYPE_FLOATING, instRecord)
{
    ZSpring = info->LSpring;
    ZDamp = info->LDamp;
    ForceScale = info->ForceScale;
    ASpring = info->ASpring;
    ADamp = info->ADamp;
    TorqueScale = info->TorqueScale * 1e-6f;
    t4Vector rootPos = *(t4Vector*)&Instance->m_fmTransform.m[3][0];
    *(int*)&OX = 0;
    *(int*)&WX = 0;
    *(int*)&TX = 0;
    *(int*)&OY = 0;
    *(int*)&WY = 0;
    *(int*)&TY = 0;
    *(int*)&Vel = 0;
    *(int*)&Force = 0;
    Info = 0;
    Zo = rootPos.z;
    Z = rootPos.z;
    initInfo();
    sAnimFrame_EC58** pf = (sAnimFrame_EC58**)(&AnimMats);
    *pf = new ("FloatingMats", 0x20000000, 0) sAnimFrame_EC58[Instance->m_Model->m_iNumMeshes];
    Flags |= 1;
    tInstanceRecord* record = Instance;
    record->m_iFlags = ((unsigned int)record->m_iFlags & 0xFFFFFFFD) | 4;
}
#endif

//100%
INCLUDE_ASM("object/floatingnode", cFloatingNode_cFloatingNode1);
#ifdef SKIP_ASM
struct cFloatingNode;

// Element type with an empty constructor; the array new leaves only its loop counters.
struct sAnimFrame_ED88 {
    char data[0x40];
    sAnimFrame_ED88() {}
};

/**
 * Reconstructs a floating node from a replay frame.
 *
 * Runs the replay cMoveNode constructor (cMoveNode_cMoveNode), clears Info and installs cFloatingNode_vtbl. Reads a
 * 4-byte flag from @p stream (virtual slot 2, read) and calls cFloatingNode_initInfo when it is set, then reads the
 * 0x48-byte cFloatingNodeState into +0x2C. Allocates AnimMats ("FloatingMats", one 0x40-byte matrix per mesh of the
 * instance's model) and sets the RootTransformDirty bit in Flags.
 *
 * The replay loader calls it for node type 14 on a cMemMan_alloc(0x7C, "Floating") block.
 *
 * @param bucket  the bucket the node is added to
 * @param stream  the replay frame to read from
 */
cFloatingNode::cFloatingNode(int bucket, cBxReplayFrame* stream) : cMoveNode(bucket, stream)
{
    int hasInfo;
    Info = 0;
    stream->read((char*)&hasInfo, 4);
    if (hasInfo != 0) {
        initInfo();
    }
    stream->read((char*)&ZSpring, 72);
    sAnimFrame_ED88** pf = (sAnimFrame_ED88**)(&AnimMats);
    *pf = new ("FloatingMats", 0x20000000, 0) sAnimFrame_ED88[Instance->m_Model->m_iNumMeshes];
    Flags |= 1;
}
#endif

//100%
INCLUDE_ASM("object/floatingnode", _$_13cFloatingNode);
#ifdef SKIP_ASM
/**
 * Destroys a floating node: restores its own overlap system (cFloatingNode::restoreOverlapSystem) and frees its
 * matrices (AnimMats, with operator delete); the cMoveNode part does the rest and frees it when asked.
 */
cFloatingNode::~cFloatingNode()
{
    cFloatingNode::restoreOverlapSystem();
    operator_delete((int*)AnimMats);
}
#endif

//100%
INCLUDE_ASM("object/floatingnode", cFloatingNode_initInfo__FP13cFloatingNode);
#ifdef SKIP_ASM
/**
 * Allocates a floating node's info block (0x30 bytes, "FloatingBoundBox") and fills it with the instance's
 * bounding box (+0x0) and the value cInstanceNode_getBoundBoxInfo() writes at +0x20 (the radius).
 */
void cFloatingNode::initInfo()
{
    tFloatBoundBoxInfo* mem = (tFloatBoundBoxInfo*)cMemMan_alloc(0x30, "FloatingBoundBox", 0x20000000, 0);
    (*(void**)&Info) = ((void*)mem);
    getBoundBoxInfo(*(tBoundBox*)mem, mem->Radius);
}
#endif

//100%
INCLUDE_ASM("object/floatingnode", cFloatingNode_purgeInfo);
#ifdef SKIP_ASM
/**
 * Frees the floating node's info block (+0x78) with operator delete, when there is one, and clears the pointer.
 */
void cFloatingNode::purgeInfo()
{
    if (((void*)Info) != 0) {
        operator_delete((int*)((void*)Info));
        (*(void**)&Info) = 0;
    }
}
#endif

//100%
INCLUDE_ASM("object/floatingnode", cFloatingNode_updateOverlapSystem);
#ifdef SKIP_ASM
extern "C" void nash_Nash_movenode(void* world, int type, void* id, tBoundBox* box, tBoundBox* old);




static inline t4Vector nodePos_34EF40(char* vself)
{
    cFloatingNode* self = (cFloatingNode*)vself;
    return self->getRootTransform()->row[3];
}

/**
 * Moves a floating object in the Nash space hash to a box of its radius around its current position.
 *
 * Without an info block it falls back to cMoveNode_updateOverlapSystem().
 */
void cFloatingNode::updateOverlapSystem()
{
    tFloatBoundBoxInfo* info = Info;
    if (info != 0) {
        tBoundBox nb;
        tBoundBox old = (*(&info->BoundBox));
        float extent = info->Radius;
        t4Vector ext;
        ext.x = extent;
        ext.y = extent;
        ext.z = extent;
        ext.w = 0.0f;
        nb.MinPoint = Vec4Sub(nodePos_34EF40(((char*)this)), ext);
        nb.MaxPoint = Vec4Add(nodePos_34EF40(((char*)this)), ext);
        (*(&Info->BoundBox)) = nb;
        void* id = Instance;
        nash_Nash_movenode(cObjectInterface_getNash(), 0, id, (tBoundBox*)&nb, (tBoundBox*)&old);
    } else {
        cMoveNode::updateOverlapSystem();
    }
}
#endif

//100%
INCLUDE_ASM("object/floatingnode", cFloatingNode_restoreOverlapSystem);
#ifdef SKIP_ASM
/**
 * Puts a floating object back into the Nash space hash with its instance's own bounding box and frees its
 * info block.
 *
 * Without an info block it falls back to cMoveNode_restoreOverlapSystem().
 */
void cFloatingNode::restoreOverlapSystem()
{
    tBoundBox* info = (tBoundBox*)((void*)Info);
    if (info != 0) {
        tBoundBox nb;
        tBoundBox old = *info;
        tInstanceRecord* inst = Instance;
        t4Vector corner;
        corner.x = inst->m_fvMin.m[0];
        corner.y = inst->m_fvMin.m[1];
        corner.z = inst->m_fvMin.m[2];
        corner.w = 1.0f;
        (*(&nb.MinPoint)) = corner;
        corner.x = inst->m_fvMax.m[0];
        corner.y = inst->m_fvMax.m[1];
        corner.z = inst->m_fvMax.m[2];
        (*(&nb.MaxPoint)) = corner;
        *info = nb;
        void* id = Instance;
        nash_Nash_movenode(cObjectInterface_getNash(), 0, id, &nb, &old);
        purgeInfo();
    } else {
        cMoveNode::restoreOverlapSystem();
    }
}
#endif

//100%
INCLUDE_ASM("object/floatingnode", cFloatingNode_makeAnimMats);
#ifdef SKIP_ASM
struct sVec4_F120 {
    float x, y, z, w;
    sVec4_F120() {}
    sVec4_F120(float ax, float ay, float az, float aw) : x(ax), y(ay), z(az), w(aw) {}
} __attribute__((aligned(16)));




static inline t4Vector Row_F120(const t4Matrix* m, int k)
{
    return m->row[k];
}

static inline sVec4_F120 CompMul_F120(const t4Vector& a, const sVec4_F120& b)
{
    return sVec4_F120(a.x * b.x, a.y * b.y, a.z * b.z, a.w * b.w);
}

// dst = parent * (local with its translation scaled by s).
static inline void Pose_F120(t4Matrix* dst, const t4Matrix* parent, const t4Matrix* local, const sVec4_F120& s)
{
    t4Matrix l;
    l.row[0] = Row_F120(local, 0);
    l.row[1] = Row_F120(local, 1);
    l.row[2] = Row_F120(local, 2);
    sVec4_F120 v = CompMul_F120(Row_F120(local, 3), s);
    l.row[3] = *(t4Vector*)&v;
    t4Matrix t;
    Mat4MulSetReorderVolatile(&t, parent, &l);
    Mat4CopySetReorderVolatile(dst, &t);
}

/**
 * Builds a floating object's part matrices: the bob and tilt on top of the root transform, then each part
 * under its parent.
 *
 * The root gets a rotation from the two tilt angles and a lift of the bob height minus the root's z. Parts
 * are scaled by the instance's scale. Clears the node's dirty bit afterwards.
 *
 * @param mat  the root transform (On Tour root)
 * @param out  receives one matrix per part (On Tour animMats)
 */
// Poses a floating object's skeleton: the root bob/tilt transform, then each bone under its parent.
void cFloatingNode::makeAnimMats(const t4Matrix* mat, t4Matrix* out)
{
    t4Matrix tiltMat;
    t4Vector base = mat->row[3];
    float pos[3];
    float rot[3];
    pos[0] = 0.0f;
    pos[1] = 0.0f;
    pos[2] = Z - base.z;
    cFloatingNodeState* tilt = (cFloatingNodeState*)&ZSpring;
    rot[0] = tilt->OX;
    rot[1] = tilt->OY;
    rot[2] = 0.0f;
    // Rotation from the tilt angles (same construction as cMeshAnimFrame_update), translated by pos.
    float sx, cx, sy, cy, sz, cz;
    fSinCos(&sx, &cx, rot[0]);
    fSinCos(&sy, &cy, rot[1]);
    fSinCos(&sz, &cz, rot[2]);
    float sxsy = sx * sy;
    float cxsy = cx * sy;
    float cxsz = cx * sz;
    tiltMat.row[0].x = cy * cz;
    tiltMat.row[0].y = -cy * sz;
    tiltMat.row[0].z = sy;
    tiltMat.row[0].w = 0.0f;
    tiltMat.row[1].x = sxsy * cz + cxsz;
    tiltMat.row[1].y = cx * cz - sxsy * sz;
    tiltMat.row[1].z = -sx * cy;
    tiltMat.row[1].w = 0.0f;
    tiltMat.row[2].x = sx * sz - cxsy * cz;
    tiltMat.row[2].y = cxsz * sy + sx * cz;
    tiltMat.row[2].z = cx * cy;
    tiltMat.row[2].w = 0.0f;
    tiltMat.row[3].x = pos[0];
    tiltMat.row[3].y = pos[1];
    tiltMat.row[3].z = pos[2];
    tiltMat.row[3].w = 1.0f;
    tModelRecord* skel = Instance->m_Model;
    float sc4 = Instance->m_fScale;
    tMeshHeirarchyRecord* bone = skel->m_MeshHeirarchy;
    sVec4_F120 scale(sc4, sc4, sc4, 1.0f);
    int i;
    for (i = 0; i < skel->m_iNumMeshes; i++, bone++) {
        t4Matrix boneMat;
        if (bone->m_iParentID != tMeshHeirarchyRecord::kNoParent) {
            Pose_F120(&boneMat, &out[bone->m_iParentID], ((t4Matrix*)bone->m_pMeshMatrix), scale);
            Mat4CopySetReorderVolatile(&out[i], &boneMat);
        } else {
            t4Matrix w;
            t4Matrix rootMat;
            Mat4MulSetReorderVolatile(&rootMat, mat, &tiltMat);
            Mat4CopySetReorderVolatile(&w, &rootMat);
            Pose_F120(&boneMat, &w, ((t4Matrix*)bone->m_pMeshMatrix), scale);
            Mat4CopySetReorderVolatile(&out[i], &boneMat);
        }
    }
    Flags &= 0xFFFE;
}
#endif

//100%
INCLUDE_ASM("object/floatingnode", cFloatingNode_applyForce);
#ifdef SKIP_ASM
extern t4Vector t4vect_XAxis_F600[] __asm__("t4vect_XAxis");
extern t4Vector t4vect_YAxis_F600[] __asm__("t4vect_YAxis");

static inline t4Vector pos_F600(t4Vector* m)
{
    return m[3];
}

// PORT: PS2-only VU0 inline asm (4x4 matrix times vector).
static inline t4Vector vu0MtxMul_F600(const t4Vector* m, const t4Vector* v)
{
#if EE_INLINE_ASM
    t4Vector r;
    __asm__(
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
        : "=m"(r)
        : "o"(*v), "r"(m)
        : "memory");
    return r;
#else
    t4Vector r;
    r.x = m->x * v->x + m[1].x * v->y + m[2].x * v->z + m[3].x * v->w;
    r.y = m->y * v->x + m[1].y * v->y + m[2].y * v->z + m[3].y * v->w;
    r.z = m->z * v->x + m[1].z * v->y + m[2].z * v->z + m[3].z * v->w;
    r.w = m->w * v->x + m[1].w * v->y + m[2].w * v->z + m[3].w * v->w;
    return r;
#endif /* EE_INLINE_ASM */
}

/**
 * Adds a push at a hit point to a floating object's bob and tilt inputs for the next update.
 *
 * The bob input gets the force along the hit normal; the two tilt inputs get the torque about the object's
 * local x and y axes.
 *
 * @param intInfo  the hit (On Tour tIntersectInfo): position, then normal
 * @param force    the force
 */
void cFloatingNode::applyForce(const tIntersectInfo& intInfo, const t4Vector& force)
{
    t4Vector* transform = (t4Vector*)getRootTransform();
    t4Vector arm = Vec4Sub(intInfo.Ipos, pos_F600(transform));
    t4Vector axisX = vu0MtxMul_F600(transform, &t4vect_XAxis_F600[0]);
    t4Vector axisY = vu0MtxMul_F600(transform, &t4vect_YAxis_F600[0]);
    Force += Vec4Dot(force, intInfo.Inorm);
    t4Vector torque = Vec3Cross(force, arm);
    TX += Vec4Dot(torque, axisX);
    TY += Vec4Dot(torque, axisY);
}
#endif

//100%
INCLUDE_ASM("object/floatingnode", cFloatingNode_updateIntersectInfo);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
struct sV4_F790 {
    float x, y, z, w;
    sV4_F790() {}
    sV4_F790(float ax, float ay, float az, float aw) : x(ax), y(ay), z(az), w(aw) {}
} __attribute__((aligned(16)));

extern sV4_F790 t4vect_XAxis_F790[] __asm__("t4vect_XAxis");
extern sV4_F790 t4vect_YAxis_F790[] __asm__("t4vect_YAxis");

// PORT: PS2-only VU0 inline asm (a - b).
static inline sV4_F790 vu0Sub_F790(const sV4_F790& a, const sV4_F790& b)
{
#if EE_INLINE_ASM
    sV4_F790 r;
    __asm__(
        "lqc2      $vf3, %1\n"
        "lqc2      $vf4, %2\n"
        "vsub.xyzw $vf5, $vf3, $vf4\n"
        "sqc2      $vf5, %0\n"
        : "=m"(r)
        : "m"(a), "m"(b)
        : "memory");
    return r;
#else
    sV4_F790 r;
    r.x = a.x - b.x;
    r.y = a.y - b.y;
    r.z = a.z - b.z;
    r.w = a.w - b.w;
    return r;
#endif /* EE_INLINE_ASM */
}

// PORT: PS2-only VU0 inline asm (a + b).
static inline sV4_F790 vu0Add_F790(const sV4_F790& a, const sV4_F790& b)
{
#if EE_INLINE_ASM
    sV4_F790 r;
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
    sV4_F790 r;
    r.x = a.x + b.x;
    r.y = a.y + b.y;
    r.z = a.z + b.z;
    r.w = a.w + b.w;
    return r;
#endif /* EE_INLINE_ASM */
}

// PORT: PS2-only VU0 inline asm (a += b).
static inline void vu0AddEq_F790(sV4_F790& a, const sV4_F790& b)
{
#if EE_INLINE_ASM
    __asm__(
        "lqc2      $vf3, %0\n"
        "lqc2      $vf4, %1\n"
        "vadd.xyzw $vf5, $vf3, $vf4\n"
        "sqc2      $vf5, %0\n"
        : "+m"(a)
        : "m"(b)
        : "memory");
#else
    a.x += b.x;
    a.y += b.y;
    a.z += b.z;
    a.w += b.w;
#endif /* EE_INLINE_ASM */
}

static inline sV4_F790 pos_F790(sV4_F790* m)
{
    return m[3];
}

// PORT: PS2-only VU0 inline asm (v * s).
static inline sV4_F790 vu0Scale_F790(const sV4_F790& v, float s)
{
#if EE_INLINE_ASM
    sV4_F790 r;
    int t;
    __asm__(
        "mfc1      %1, %3\n"
        "lqc2      $vf4, %2\n"
        "qmtc2.ni  %1, $vf3\n"
        "vmulx.xyzw $vf5, $vf4, $vf3x\n"
        "sqc2      $vf5, %0\n"
        : "=m"(r), "=&r"(t)
        : "m"(v), "f"(s)
        : "memory");
    return r;
#else
    sV4_F790 r;
    r.x = v.x * s;
    r.y = v.y * s;
    r.z = v.z * s;
    r.w = v.w * s;
    return r;
#endif /* EE_INLINE_ASM */
}

// PORT: PS2-only VU0 inline asm (4x4 matrix times vector).
static inline sV4_F790 vu0MtxMul_F790(const sV4_F790* m, const sV4_F790* v)
{
#if EE_INLINE_ASM
    sV4_F790 r;
    __asm__(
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
        : "=m"(r)
        : "o"(*v), "r"(m)
        : "memory");
    return r;
#else
    sV4_F790 r;
    r.x = m->x * v->x + m[1].x * v->y + m[2].x * v->z + m[3].x * v->w;
    r.y = m->y * v->x + m[1].y * v->y + m[2].y * v->z + m[3].y * v->w;
    r.z = m->z * v->x + m[1].z * v->y + m[2].z * v->z + m[3].z * v->w;
    r.w = m->w * v->x + m[1].w * v->y + m[2].w * v->z + m[3].w * v->w;
    return r;
#endif /* EE_INLINE_ASM */
}

// PORT: PS2-only VU0 inline asm (cross product, w = 0).
static inline sV4_F790 vu0Cross_F790(const sV4_F790& a, const sV4_F790& b)
{
#if EE_INLINE_ASM
    sV4_F790 r;
    __asm__(
        "lqc2      $vf4, %1\n"
        "lqc2      $vf5, %2\n"
        "vopmula.xyz ACC, $vf4, $vf5\n"
        "vopmsub.xyz $vf6, $vf5, $vf4\n"
        "vsub.w    $vf6, $vf6, $vf6\n"
        "sqc2      $vf6, %0\n"
        : "=m"(r)
        : "m"(a), "m"(b)
        : "memory");
    return r;
#else
    sV4_F790 r;
    r.x = a.y * b.z - b.y * a.z;
    r.y = a.z * b.x - b.z * a.x;
    r.z = a.x * b.y - b.x * a.y;
    r.w = 0.0f;
    return r;
#endif /* EE_INLINE_ASM */
}



/**
 * Adds a floating object's motion to an intersection's velocities.
 *
 * After cMoveNode_updateIntersectInfo(), adds the bob speed (along z) plus the tilt rotation's velocity at
 * the hit point to intInfo's v[2] and the tilt angular velocity to v[3].
 *
 * @param intInfo  the hit (On Tour tIntersectInfo)
 */
extern "C" void cFloatingNode_updateIntersectInfo(cFloatingNode* self, sV4_F790* intInfo)
{
    self->cMoveNode::updateIntersectInfo(*(tIntersectInfo*)intInfo);
    sV4_F790* transform = (sV4_F790*)self->getRootTransform();
    cFloatingNodeState* base = (cFloatingNodeState*)&self->ZSpring;
    sV4_F790 arm = vu0Sub_F790(intInfo[0], pos_F790(transform));
    sV4_F790 axisX = vu0MtxMul_F790(transform, &t4vect_XAxis_F790[0]);
    sV4_F790 axisY = vu0MtxMul_F790(transform, &t4vect_YAxis_F790[0]);
    sV4_F790 angVel = vu0Add_F790(vu0Scale_F790(axisX, base->WX), vu0Scale_F790(axisY, base->WY));
    vu0AddEq_F790(intInfo[2], vu0Add_F790(sV4_F790(0.0f, 0.0f, base->Vel, 0.0f), vu0Cross_F790(arm, angVel)));
    vu0AddEq_F790(intInfo[3], angVel);
}
#endif

//100%
INCLUDE_ASM("object/floatingnode", cFloatingNode_updateNode);
#ifdef SKIP_ASM
/**
 * Steps a floating object's springs by one frame: the bob height and the two tilt angles.
 *
 * Each is a damped spring driven by the inputs gathered by applyForce (the bob towards its rest height); the
 * step is 1 / the app's frame rate. The tilts are clamped to +/-80 degrees, the inputs are cleared and the
 * dirty bit is set.
 *
 * @return always 1 (the node stays alive)
 */
// Steps the float spring (bob height plus two tilt axes) by one frame.
bool cFloatingNode::updateNode()
{
    float dt = 1.0f / (float)cAppMan_TheAppMan->TimerHz;
    float accelZ = -ZSpring * (Z - Zo) + ForceScale * Force + -ZDamp * Vel;
    float accelX = -ASpring * OX + TorqueScale * TX + -ADamp * WX;
    float accelY = -ASpring * OY + TorqueScale * TY + -ADamp * WY;
    Z += Vel * dt;
    Vel += accelZ * dt;
    OX += WX * dt;
    WX += accelX * dt;
    OY += WY * dt;
    WY += accelY * dt;
    cFloatingNodeState* tilt = (cFloatingNodeState*)&ZSpring;
    float lo = -1.3962635f;    // +-80 degrees
    float hi = 1.3962635f;
    OX = tilt->OX >= lo ? MinOf(tilt->OX, hi) : lo;
    OY = tilt->OY >= lo ? MinOf(tilt->OY, hi) : lo;
    Force = 0.0f;
    TX = 0.0f;
    TY = 0.0f;
    Flags |= 1;
    return true;
}
#endif

//100%
INCLUDE_ASM("object/floatingnode", cFloatingNode_writeToReplayFrame);
#ifdef SKIP_ASM
/**
 * Writes a floating node's state to a replay frame: the cMoveNode part, whether it has an info block, and the
 * 0x48 bytes of spring state at +0x2C.
 *
 * @param stream  replay frame to write to (On Tour cBxReplayFrame*)
 */
void cFloatingNode::writeToReplayFrame(cBxReplayFrame* stream)
{
    int has;
    cMoveNode::writeToReplayFrame(stream);
    has = ((void*)Info) != 0;
    stream->write((const char*)&has, 4);
    stream->write((const char*)&ZSpring, 72);
}
#endif
