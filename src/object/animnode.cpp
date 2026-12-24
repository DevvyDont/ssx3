#include "vtable.h"
#include "common.h"
#include "vu0.h"
#include "object/flagnode.h"
#include "object/movenode.h"
#include "ai/rider.h"
#include "object/animframe.h"
#include "render/ps2gridmesh.h"
#include "world/instancerecord.h"
#include "world/worldrecords.h"
#include "bx/appman.h"
#include "object/flagset.h"
#include "object/animnode.h"
#include "object/fencenode.h"
#include "bx/math3d.h"
#include "replay/bxreplayframe.h"
#include "object/instancenode.h"
#include "render/ps2graphicsman.h"
#include "placementnew.h"
#include "bx/mathconst.h"
#include "bx/memnew.h"
#include "bx/memory.h"
#include "visualfx/visualeffectsman.h"
#include "pc_hook.h"
#include "object/floatingnode.h"
#include "units.h"
#include "bx/ps2main.h"

#ifdef SKIP_ASM
void* operator new[](unsigned int size, const char* tag, unsigned int flags, int d) __asm__("operator_new__FUi");
#endif

//100%
INCLUDE_ASM("object/animnode", cAnimNode_cAnimNode);
#ifdef SKIP_ASM
struct sFlagOwner_E348;
// PORT: operator_new__FUi really takes (size, tag, flags, d); bound by asm label

// t4Matrix with EA's empty constructor: the array new keeps only its element loop.
struct tAnimMat : t4Matrix {
    tAnimMat() {}
};

/**
 * Constructs the animation-node base of an animated object for a placed instance.
 *
 * Builds the cMoveNode part (at +0x14), then allocates one 64-byte matrix per mesh of the instance's model into
 * AnimMats ("AnimMats") and builds the mesh cache (setAnimMeshCache). The animation state starts at the first frame's
 * start time (cAnimFrame_getStartTime of AnimFrames, else 0) in CurrTime and CacheTime, with no frame event (1e10)
 * and the mesh velocities stale. When forceVisible is set or the record flags have bit 0, the record flags get bit 0x4
 * and lose bit 0x2. Ends with cacheFrame.
 *
 * @param bucket  update bucket
 * @param type  node type
 * @param pInstance  instance record to animate
 * @param forceVisible  force the instance visible
 */
cAnimNode::cAnimNode(int bucket, tObjNodeType type, tInstanceRecord* pInstance, bool forceVisible)
    : cMoveNode(bucket, type, pInstance)
{
    cMoveNode* node = this;
    t4Matrix** slot = &AnimMats;
    *slot = new ("AnimMats", 0x20000000, 0) tAnimMat[node->Instance->m_Model->m_iNumMeshes];
    setAnimMeshCache();
    float startTime = 0.0f;
    if (AnimFrames != 0) {
        startTime = AnimFrames->getStartTime();
    }
    CurrTime = startTime;
    FrameStart = 1.0e10f;
    CacheTime = startTime;
    MeshVelocityDirty = 1;
    FrameEnd = 1.0e10f;
    cMoveNode* sub = this;
    if (forceVisible || ((unsigned int)sub->Instance->m_iFlags & 1)) {
        tInstanceRecord* n = sub->Instance;
        n->m_iFlags = ((unsigned int)n->m_iFlags & ~2u) | 4;
    }
    cAnimNode::cacheFrame();
}
#endif

//100%
INCLUDE_ASM("object/animnode", cAnimNode_cAnimNode1);
#ifdef SKIP_ASM
/**
 * Constructs the animation-node base of an animated object from a replay frame.
 *
 * Runs the cMoveNode replay constructor, allocates AnimMats like the placed-instance constructor, builds the mesh
 * cache, reads the 20-byte cAnimNodeState and one more 4-byte word that it discards, then cacheFrame.
 *
 * @param bucket  update bucket
 * @param data  replay stream to read from
 */
cAnimNode::cAnimNode(int bucket, cBxReplayFrame* data) : cMoveNode(bucket, data)
{
    int skippedWord;
    cMoveNode* node = this;
    t4Matrix** slot = &AnimMats;
    // The element type has an empty constructor (tAnimMat, cAnimNode_cAnimNode); the array new keeps its loop.
    *slot = new ("AnimMats", 0x20000000, 0) tAnimMat[node->Instance->m_Model->m_iNumMeshes];
    setAnimMeshCache();
    data->read((char*)static_cast<cAnimNodeState*>(this), sizeof(cAnimNodeState));
    data->read((char*)&skippedWord, 4);
    cAnimNode::cacheFrame();
}
#endif

//100%
INCLUDE_ASM("object/animnode", _$_9cAnimNode);
#ifdef SKIP_ASM
/**
 * Destroys the animation-node base of an animated object.
 *
 * Frees AnimMats, runs each AnimFrames element's destructor (in reverse) and frees the array, and frees MeshVelocity;
 * the cMoveNode part does the rest, and the node frees itself when asked.
 */
cAnimNode::~cAnimNode()
{
    if (AnimMats != 0) {
        cMemMan_free(AnimMats);
    }
    delete[] AnimFrames;
    if (MeshVelocity != 0) {
        cMemMan_free(MeshVelocity);
    }
}
#endif

//100%
INCLUDE_ASM("object/animnode", cAnimNode_updateRootTransform);
#ifdef SKIP_ASM
/**
 * Rebuilds the animation matrices after the node's root transform changed.
 *
 * Calls virtual slot 52 (cAnimNode_cacheFrame, cache the frame) first, then makeAnimMats (slot 33,
 * cAnimNode_makeAnimMats) on the root transform from slot 24 (cMoveNode_getRootTransform) into AnimMats (+0x44),
 * and clears RootTransformDirty (bit 0 of the cMoveNode part's Flags, +0x26). Overrides
 * cMoveNode_updateRootTransform (vtable slot 51).
 */
void cAnimNode::updateRootTransform()
{
    cacheFrame();
    makeAnimMats(getRootTransform(), AnimMats);
    Flags &= ~1;
}
#endif

//100%
INCLUDE_ASM("object/animnode", cAnimNode_makeAnimMats);
#ifdef SKIP_ASM
struct sFsMat44_DD18 {
    float m[4][4];
} __attribute__((aligned(16)));

// PORT: PS2-only VU0 inline asm (4x4 matrix multiply, d = b * a).
static inline void vu0MulMatFS(sFsMat44_DD18* d, const sFsMat44_DD18* a, const sFsMat44_DD18* b)
{
#if EE_INLINE_ASM
    __asm__ __volatile__(
        "lqc2      $vf4, 0x0(%1)\n"
        "lqc2      $vf5, 0x10(%1)\n"
        "lqc2      $vf6, 0x20(%1)\n"
        "lqc2      $vf7, 0x30(%1)\n"
        "lqc2      $vf8, 0x0(%2)\n"
        "lqc2      $vf9, 0x10(%2)\n"
        "lqc2      $vf10, 0x20(%2)\n"
        "lqc2      $vf11, 0x30(%2)\n"
        "vmulax.xyzw ACC, $vf4, $vf8x\n"
        "vmadday.xyzw ACC, $vf5, $vf8y\n"
        "vmaddaz.xyzw ACC, $vf6, $vf8z\n"
        "vmaddw.xyzw $vf12, $vf7, $vf8w\n"
        "vmulax.xyzw ACC, $vf4, $vf9x\n"
        "vmadday.xyzw ACC, $vf5, $vf9y\n"
        "vmaddaz.xyzw ACC, $vf6, $vf9z\n"
        "vmaddw.xyzw $vf13, $vf7, $vf9w\n"
        "vmulax.xyzw ACC, $vf4, $vf10x\n"
        "vmadday.xyzw ACC, $vf5, $vf10y\n"
        "vmaddaz.xyzw ACC, $vf6, $vf10z\n"
        "vmaddw.xyzw $vf14, $vf7, $vf10w\n"
        "vmulax.xyzw ACC, $vf4, $vf11x\n"
        "vmadday.xyzw ACC, $vf5, $vf11y\n"
        "vmaddaz.xyzw ACC, $vf6, $vf11z\n"
        "vmaddw.xyzw $vf15, $vf7, $vf11w\n"
        "sqc2      $vf12, 0x0(%0)\n"
        "sqc2      $vf13, 0x10(%0)\n"
        "sqc2      $vf14, 0x20(%0)\n"
        "sqc2      $vf15, 0x30(%0)\n"
        :
        : "r"(d), "r"(a), "r"(b)
        : "memory");
#else
    sFsMat44_DD18 result;
    for (int i = 0; i < 4; i++) {
        result.m[i][0] = a->m[0][0] * b->m[i][0] + a->m[1][0] * b->m[i][1] + a->m[2][0] * b->m[i][2]
            + a->m[3][0] * b->m[i][3];
        result.m[i][1] = a->m[0][1] * b->m[i][0] + a->m[1][1] * b->m[i][1] + a->m[2][1] * b->m[i][2]
            + a->m[3][1] * b->m[i][3];
        result.m[i][2] = a->m[0][2] * b->m[i][0] + a->m[1][2] * b->m[i][1] + a->m[2][2] * b->m[i][2]
            + a->m[3][2] * b->m[i][3];
        result.m[i][3] = a->m[0][3] * b->m[i][0] + a->m[1][3] * b->m[i][1] + a->m[2][3] * b->m[i][2]
            + a->m[3][3] * b->m[i][3];
    }
    *d = result;
#endif /* EE_INLINE_ASM */
}

// PORT: PS2-only VU0 inline asm (4x4 matrix copy through VU0 registers).
static inline void vu0CopyMatFS(sFsMat44_DD18* d, const sFsMat44_DD18* s)
{
#if EE_INLINE_ASM
    __asm__ __volatile__(
        "lqc2      $vf1, 0x0(%1)\n"
        "lqc2      $vf2, 0x10(%1)\n"
        "lqc2      $vf3, 0x20(%1)\n"
        "lqc2      $vf4, 0x30(%1)\n"
        "sqc2      $vf1, 0x0(%0)\n"
        "sqc2      $vf2, 0x10(%0)\n"
        "sqc2      $vf3, 0x20(%0)\n"
        "sqc2      $vf4, 0x30(%0)\n"
        :
        : "r"(d), "r"(s)
        : "memory");
#else
    *d = *s;
#endif /* EE_INLINE_ASM */
}

struct sFsV4_DD18 {
    float v[4];
    sFsV4_DD18() {}
    sFsV4_DD18(const float& x, const float& y, const float& z, const float& w)
    {
        v[0] = x;
        v[1] = y;
        v[2] = z;
        v[3] = w;
    }
} __attribute__((aligned(16)));

static inline sFsV4_DD18 operator*(const sFsV4_DD18& a, const sFsV4_DD18& b)
{
    return sFsV4_DD18(a.v[0] * b.v[0], a.v[1] * b.v[1], a.v[2] * b.v[2], a.v[3] * b.v[3]);
}

struct sFsMtx_DD18 {
    float m[4][4];
    sFsMtx_DD18() {}
    sFsMtx_DD18(const sFsMtx_DD18& o) { vu0CopyMatFS((sFsMat44_DD18*)this, (const sFsMat44_DD18*)&o); }
    sFsV4_DD18 getRow(int i) const { return *(const sFsV4_DD18*)m[i]; }
    sFsMtx_DD18& operator=(const sFsMtx_DD18& o)
    {
        vu0CopyMatFS((sFsMat44_DD18*)this, (const sFsMat44_DD18*)&o);
        return *this;
    }
} __attribute__((aligned(16)));

// parent * (local bone matrix with its translation scaled)
static inline sFsMtx_DD18 mulScaledFS(const sFsMtx_DD18& parent, const sFsMtx_DD18& src, const sFsV4_DD18& s)
{
    sFsMtx_DD18 m;
    *(sFsV4_DD18*)m.m[0] = src.getRow(0);
    *(sFsV4_DD18*)m.m[1] = src.getRow(1);
    *(sFsV4_DD18*)m.m[2] = src.getRow(2);
    *(sFsV4_DD18*)m.m[3] = src.getRow(3) * s;
    sFsMtx_DD18 r;
    vu0MulMatFS((sFsMat44_DD18*)&r, (const sFsMat44_DD18*)&parent, (const sFsMat44_DD18*)&m);
    return r;
}

struct sFsBone_DD18 {
    int parent;             // 0x0
    char pad_0x4[0x4];
    int animated;           // 0x8: matrix comes from cAnimNode_getFrameMat
    sFsMtx_DD18* mtx;       // 0xC
};

struct sFsSkel_DD18 {
    char pad_0x0[0x4];
    int count;              // 0x4
    sFsBone_DD18* bones;    // 0x8
};

struct sFsModel_DD18 {
    char pad_0x0[0x80];
    sFsSkel_DD18* skel;     // 0x80
    float scale;            // 0x84
};

/**
 * Builds the world matrix of every bone of the node's model from the root or its parent bone.
 *
 * Animated bones take the current animation matrix (cAnimNode_getFrameMat), others their rest matrix; translations
 * are
 * scaled by the model's scale.
 *
 * @param vroot  the root transform (On Tour const t4Matrix* root)
 * @param animMats  receives one matrix per bone
 */
// Builds the world matrix of every bone: root or parent * (bone matrix with its translation scaled).
void cAnimNode::makeAnimMats(const t4Matrix* vroot, t4Matrix* animMats)
{
    sFsMtx_DD18* root = (sFsMtx_DD18*)vroot;
    sFsMtx_DD18* out = (sFsMtx_DD18*)animMats;
    sFsModel_DD18* model = (sFsModel_DD18*)Instance;
    sFsSkel_DD18* skel = model->skel;
    float modelScale = model->scale;
    sFsBone_DD18* bone = skel->bones;
    sFsV4_DD18 scale(modelScale, modelScale, modelScale, 1.0f);
    int k = 0;
    for (int i = 0; i < skel->count; i++, bone++) {
        if (bone->animated) {
            if (bone->parent != tMeshHeirarchyRecord::kNoParent) {
                out[i] = mulScaledFS(out[bone->parent], *(sFsMtx_DD18*)getFrameMat(k++), scale);
            } else {
                out[i] = mulScaledFS(*root, *(sFsMtx_DD18*)getFrameMat(k++), scale);
            }
        } else {
            if (bone->parent != tMeshHeirarchyRecord::kNoParent) {
                out[i] = mulScaledFS(out[bone->parent], *bone->mtx, scale);
            } else {
                out[i] = mulScaledFS(*root, *bone->mtx, scale);
            }
        }
    }
}
#endif

//100%
INCLUDE_ASM("object/animnode", cAnimNode_getFrameMat);
#ifdef SKIP_ASM
/**
 * Returns the frame matrix of one animated mesh, or the identity matrix when there are no anim frames.
 *
 * @param i  animated-mesh index
 * @return AnimFrames[i] +0x90 (0xD0-byte frames at +0x48), or t4mat_Identity
 */
void* cAnimNode::getFrameMat(int i) const
{
    char* base = (char*)AnimFrames;
    if (base == 0) {
        return &t4mat_Identity;
    }
    return base + i * 208 + 0x90;
}
#endif

//100%
INCLUDE_ASM("object/animnode", cAnimNode_cacheFrame);
#ifdef SKIP_ASM
struct sFlagOwner_E348 {
    int field_0x0;
    float time;                 // 0x4
    char pad8[0x8];
    int dirty;                  // 0x10
    char pad14[0x2C];
    int count;                  // 0x40
    int field_0x44;
    cMeshAnimFrame* items;      // 0x48
};

/**
 * Brings every animated mesh's frame to the node's cache time and marks the mesh velocities stale.
 *
 * For each of NumAnimMeshes (+0x40) entries of AnimFrames (+0x48, 0xD0 bytes each) it calls the frame's virtual slot
 * 2 with CacheTime (+0x4); then sets MeshVelocityDirty (+0x10) so cAnimNode_updateMeshVelocity recomputes the velocities on demand.
 * Slot 52 of cAnimNode's vtable.
 */
void cAnimNode::cacheFrame()
{
    int i;
    if (AnimFrames != 0) {
        for (i = 0; i < NumAnimMeshes; i++) {
#if RETAIL_VTABLES
            // PORT: pointer arithmetic done in int (gives the target's offset-first addu).
            cMeshAnimFrame* animFrame = (cMeshAnimFrame*)(i * 0xD0 + (int)AnimFrames);
#else
            cMeshAnimFrame* animFrame = &AnimFrames[i];
#endif /* RETAIL_VTABLES */
            animFrame->update(CacheTime);
        }
    }
    MeshVelocityDirty = 1;
}
#endif

//100%
INCLUDE_ASM("object/animnode", cAnimNode_writeToReplayFrame);
#ifdef SKIP_ASM
/**
 * Writes the animation-node base of an animated object to a replay frame.
 *
 * Writes the cMoveNode part, then the 20-byte cAnimNodeState and a 4-byte stack word that is never set (the replay
 * constructor reads and drops it).
 *
 * @param data  replay stream to write to
 */
void cAnimNode::writeToReplayFrame(cBxReplayFrame* data)
{
    int dummy;
    cMoveNode::writeToReplayFrame(data);
    data->write((const char*)static_cast<cAnimNodeState*>(this), sizeof(cAnimNodeState));
    data->write((const char*)&dummy, 4);
}
#endif

//100%
INCLUDE_ASM("object/animnode", cAnimNode_setAnimMeshCache);
#ifdef SKIP_ASM
// PORT: operator_new__FUi really takes (size, tag, flags, d); bound by asm label
void* operator new[](unsigned int size, const char* tag, unsigned int flags, int d) __asm__("operator_new__FUi");





/**
 * Allocates an animation node's per-mesh caches: one cMeshAnimFrame per animated mesh and one tMeshVelocity
 * per mesh.
 *
 * Counts the meshes of the instance's model (Instance->m_Model) whose m_MeshHeirarchy entry has an animation
 * record (m_MeshAnim) into NumAnimMeshes. AnimFrames gets that many 0xD0-byte frames (tag "IntersectInfo"; 0 when
 * none) and MeshVelocity one 0x20-byte entry per mesh ("MeshVelocity"); each animated mesh's frame is then pointed
 * at its record (cAnimFrame_setAnimRecord).
 */
void cAnimNode::setAnimMeshCache()
{
    tModelRecord* def = Instance->m_Model;
    tMeshHeirarchyRecord* entry = (def->m_MeshHeirarchy);
    int i;
    NumAnimMeshes = 0;
    for (i = 0; i < def->m_iNumMeshes; i++, entry++) {
        if (((void*)entry->m_MeshAnim) != 0)
            NumAnimMeshes++;
    }
    if (NumAnimMeshes != 0) {
        cMeshAnimFrame*& frames = AnimFrames;
        frames = new ("IntersectInfo", 0x20000000, 0) cMeshAnimFrame[NumAnimMeshes];
    } else {
        AnimFrames = 0;
    }
    tMeshVelocity*& refs = (MeshVelocity);
    refs = new ("MeshVelocity", 0x20000000, 0) tMeshVelocity[def->m_iNumMeshes];
    entry = (def->m_MeshHeirarchy);
    int k = 0;
    for (i = 0; i < def->m_iNumMeshes; i++, entry++) {
        if (((void*)entry->m_MeshAnim) != 0) {
            AnimFrames[k++].setAnimRecord((float*)entry->m_MeshAnim);
        }
    }
}
#endif

//100%
INCLUDE_ASM("object/animnode", cAnimNode_calcPosition);
#ifdef SKIP_ASM
// t4Matrix with an empty constructor, as the matrix array here was declared (ctor only).
struct t4MatrixCtor : t4Matrix {
    t4MatrixCtor() {}
};

// An instance record's transform (plain floats in the record) as a t4Matrix.
static inline t4Matrix AsT4Matrix(const tf4Matrix& f)
{
    t4Matrix m;
    for (int r = 0; r < 4; r++) {
        m.row[r].x = f.m[r][0];
        m.row[r].y = f.m[r][1];
        m.row[r].z = f.m[r][2];
        m.row[r].w = f.m[r][3];
    }
    return m;
}

/**
 * Finds the world position of one animated mesh of an instance: the translation row of its animation matrix.
 *
 * When @p inst is the node's own Instance, the position is row 3 of getAnimMat(@p mesh); otherwise makeAnimMats builds
 * 24 matrices on the stack from the record's root transform and row 3 of matrix @p mesh is used. On the PS2 both
 * virtual calls are written through the vtable: retail computes the cMoveNode part's address before the Instance test,
 * which the plain calls do not reproduce.
 *
 * @param inst  the instance record whose mesh is wanted
 * @param mesh  the mesh index
 * @param pos   receives the position (x, y, z, w)
 */
void cAnimNode::calcPosition(tInstanceRecord* inst, int mesh, t4Vector& pos)
{
    cMoveNode* obj = this;
    if (inst == Instance) {
        t4Vector position = getAnimMat(mesh)->row[3];
        pos = position;
        return;
    }
    t4MatrixCtor buf[24];
#if RETAIL_VTABLES
    sVEntry<void(void*, const t4Matrix*, t4Matrix*)>* vt =
        (sVEntry<void(void*, const t4Matrix*, t4Matrix*)>*)VPTR_AT(this, ANIMNODE_VPTR);
    vt[33].fn(vthis(obj, vt[33]), (const t4Matrix*)&inst->m_fmTransform, buf);
#else
    t4Matrix root = AsT4Matrix(inst->m_fmTransform);
    makeAnimMats(&root, buf);
#endif /* RETAIL_VTABLES */
    t4Vector position = buf[mesh].row[3];
    pos = position;
}
#endif

//100%
INCLUDE_ASM("object/animnode", cAnimNode_updateIntersectInfo);
#ifdef SKIP_ASM
/**
 * Adds the motion of the animated mesh that was hit to an intersection's velocity and angular velocity.
 *
 * Runs cMoveNode's updateIntersectInfo first. If the hit names a mesh (@p intInfo Mesh >= 0), it refreshes the
 * per-mesh velocities with updateMeshVelocity when MeshVelocityDirty is set, gets the mesh's position with
 * calcPosition (instance @p intInfo Inst), and with that mesh's MeshVelocity entry (Vel, AngVel) does
 * vel += Vel + (hit point - mesh position) x AngVel and angVel += AngVel.
 *
 * @param intInfo  the intersection info: hit point Ipos, velocity Ivel, angular velocity Iangvel, instance Inst,
 *                 mesh index Mesh
 */
// Applies the attached bone's motion delta to the body: vel += delta.pos + (body.pos - bonePos) x delta.rot; angVel += delta.rot.
void cAnimNode::updateIntersectInfo(tIntersectInfo& intInfo)
{
    cMoveNode::updateIntersectInfo(intInfo);
    int bone = intInfo.Mesh;
    if (bone < 0)
        return;
    if (PC_HOOK_HANDLED(anim_ground_still, &intInfo)) // PC: SSX 2000's ground carries no motion (pc/tracks)
        return;
    if (MeshVelocityDirty != 0)
        updateMeshVelocity();
    t4Vector meshPos;
    calcPosition(intInfo.Inst, bone, meshPos);
    t4Vector offset = Vec4Sub(intInfo.Ipos, meshPos);
    t4Vector rot = MeshVelocity[bone].AngVel;
    Vec4AddInPlace(intInfo.Ivel, Vec4Add(MeshVelocity[bone].Vel, Vec3Cross(offset, MeshVelocity[bone].AngVel)));
    Vec4AddInPlace(intInfo.Iangvel, rot);
}
#endif

//100%
INCLUDE_ASM("object/animnode", cAnimNode_updateMeshVelocity);
#ifdef SKIP_ASM
// A t4Vector with EA's constructors (ours has none): returned by value (hidden result pointer) and built from
// four floats.
struct t4VectorXYZW : t4Vector {
    t4VectorXYZW() {}
    t4VectorXYZW(float ax, float ay, float az, float aw) { x = ax; y = ay; z = az; w = aw; }
};








// PORT: PS2-only VU0 inline asm (4x4 matrix * vector).
static inline t4VectorXYZW vu0MulMat_E798(const t4Matrix* m, const t4Vector& v)
{
#if EE_INLINE_ASM
    t4VectorXYZW r;
    __asm__(
        "lqc2      $vf8, %2\n"
        "lqc2      $vf4, 0x0(%1)\n"
        "lqc2      $vf5, 0x10(%1)\n"
        "lqc2      $vf6, 0x20(%1)\n"
        "lqc2      $vf7, 0x30(%1)\n"
        "vmulax.xyzw ACC, $vf4, $vf8x\n"
        "vmadday.xyzw ACC, $vf5, $vf8y\n"
        "vmaddaz.xyzw ACC, $vf6, $vf8z\n"
        "vmaddw.xyzw $vf12, $vf7, $vf8w\n"
        "sqc2      $vf12, %0\n"
        : "=m"(r)
        : "r"(m), "m"(v)
        : "memory");
    return r;
#else
    t4VectorXYZW r;
    r.x = m->row[0].x * v.x + m->row[1].x * v.y + m->row[2].x * v.z + m->row[3].x * v.w;
    r.y = m->row[0].y * v.x + m->row[1].y * v.y + m->row[2].y * v.z + m->row[3].y * v.w;
    r.z = m->row[0].z * v.x + m->row[1].z * v.y + m->row[2].z * v.z + m->row[3].z * v.w;
    r.w = m->row[0].w * v.x + m->row[1].w * v.y + m->row[2].w * v.z + m->row[3].w * v.w;
    return r;
#endif /* EE_INLINE_ASM */
}

// PORT: PS2-only VU0 inline asm (a - b).
static inline t4VectorXYZW vu0Sub_E798(const t4Vector& a, const t4Vector& b)
{
#if EE_INLINE_ASM
    t4VectorXYZW r;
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
    t4VectorXYZW r;
    r.x = a.x - b.x;
    r.y = a.y - b.y;
    r.z = a.z - b.z;
    r.w = a.w - b.w;
    return r;
#endif /* EE_INLINE_ASM */
}

// PORT: PS2-only VU0 inline asm (a + b).
static inline t4VectorXYZW vu0Add_E798(const t4Vector& a, const t4Vector& b)
{
#if EE_INLINE_ASM
    t4VectorXYZW r;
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
    t4VectorXYZW r;
    r.x = a.x + b.x;
    r.y = a.y + b.y;
    r.z = a.z + b.z;
    r.w = a.w + b.w;
    return r;
#endif /* EE_INLINE_ASM */
}

// PORT: PS2-only VU0 inline asm (cross product, w = 0).
static inline t4VectorXYZW vu0Cross_E798(const t4Vector& a, const t4Vector& b)
{
#if EE_INLINE_ASM
    t4VectorXYZW r;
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
    t4VectorXYZW r;
    r.x = a.y * b.z - b.y * a.z;
    r.y = a.z * b.x - b.z * a.x;
    r.z = a.x * b.y - b.x * a.y;
    r.w = 0.0f;
    return r;
#endif /* EE_INLINE_ASM */
}

// The translation row of mesh @p i's animation matrix. Same-layout cast: t4VectorXYZW only adds constructors to
// t4Vector.
static inline t4VectorXYZW boneE798Pos(cAnimNode* self, int i)
{
    return *(t4VectorXYZW*)&self->AnimMats[i].row[3];
}

/**
 * Recomputes the per-mesh linear and angular velocities (MeshVelocity) of an animated instance.
 *
 * If the cMoveNode part's RootTransformDirty flag (Flags bit 0) is set, virtual slot 51 refreshes the root first.
 * For each mesh of the model's hierarchy (Instance->m_Model: m_iNumMeshes entries of m_MeshHeirarchy) the
 * MeshVelocity entry is zeroed; meshes with an animation (m_MeshAnim) take the next AnimFrames entry and
 * cAnimFrame_getDeriv gives its position/rotation derivatives at CacheTime. Both are scaled by the animation speed
 * (virtual slot 53) times the frame rate (cAppMan_TheAppMan->TimerHz), the rotation also by degrees-to-radians and an
 * Euler matrix built from the frame's negated angles (Vals[3..5]), then transformed by the mesh's AnimMats matrix. A
 * mesh with a parent adds the parent's velocity plus (offset x parent angular velocity) and the parent's angular
 * velocity. Clears MeshVelocityDirty at the end.
 */
void cAnimNode::updateMeshVelocity()
{
    cMoveNode* obj = this;
    if (Flags & 1) {
        updateRootTransform();
    }
    tModelRecord* info = (tModelRecord*)obj->Instance->m_Model;
    int k = 0;
    tMeshHeirarchyRecord* ent = info->m_MeshHeirarchy;
    for (int i = 0; i < info->m_iNumMeshes; i++, ent++) {
        MeshVelocity[i].Vel = t4vect_Zero;
        MeshVelocity[i].AngVel = t4vect_Zero;
        float d2r = deg2rad(1.0f);
        if (((int)ent->m_MeshAnim) == 0) continue;
        cMeshAnimFrame* node = &AnimFrames[k];
        k++;
        float animSpeed = getAnimSpeed();
        t4VectorXYZW pos;
        t4VectorXYZW rotv;
        node->getDeriv(CacheTime, pos, rotv);
        t4VectorXYZW rot;
        rot = t4VectorXYZW(-node->Vals[3], -node->Vals[4], -node->Vals[5], 0.0f);
        Vec4ScaleInPlace(pos, animSpeed * (float)cAppMan_TheAppMan->TimerHz);
        Vec4ScaleInPlace(rotv, animSpeed * (float)cAppMan_TheAppMan->TimerHz * d2r);
        t4Matrix eulerMat;
        {
            t3Vector eulerAngles;
            eulerAngles.x = rot.x;
            eulerAngles.y = rot.y;
            eulerAngles.z = rot.z;
            float sinY, cosY, sinZ, cosZ;
            fSinCos(&sinY, &cosY, eulerAngles.y);
            fSinCos(&sinZ, &cosZ, eulerAngles.z);
            ((&eulerMat.row[0]))[0].x = cosY * cosZ;
            ((&eulerMat.row[0]))[0].y = -cosY * sinZ;
            ((&eulerMat.row[0]))[0].z = sinY;
            ((&eulerMat.row[0]))[0].w = 0.0f;
            ((&eulerMat.row[0]))[1].x = sinZ;
            ((&eulerMat.row[0]))[1].y = cosZ;
            ((&eulerMat.row[0]))[1].z = 0.0f;
            ((&eulerMat.row[0]))[1].w = 0.0f;
            ((&eulerMat.row[0]))[2].x = 0.0f;
            ((&eulerMat.row[0]))[2].y = 0.0f;
            ((&eulerMat.row[0]))[2].z = 1.0f;
            ((&eulerMat.row[0]))[2].w = 0.0f;
            ((&eulerMat.row[0]))[3].x = 0.0f;
            ((&eulerMat.row[0]))[3].y = 0.0f;
            ((&eulerMat.row[0]))[3].z = 0.0f;
            ((&eulerMat.row[0]))[3].w = 1.0f;
        }
        rotv = vu0MulMat_E798(&eulerMat, rotv);
        pos = vu0MulMat_E798(&AnimMats[i], pos);
        rotv = vu0MulMat_E798(&AnimMats[i], rotv);
        if (ent->m_iParentID >= 0) {
            t4VectorXYZW parentOffset = vu0Sub_E798(boneE798Pos(this, i), boneE798Pos(this, ent->m_iParentID));
            Vec4AddInPlace(rotv, MeshVelocity[ent->m_iParentID].AngVel);
            Vec4AddInPlace(pos, vu0Add_E798(MeshVelocity[ent->m_iParentID].Vel,
                                            vu0Cross_E798(parentOffset, MeshVelocity[ent->m_iParentID].AngVel)));
        }
        MeshVelocity[i].Vel = pos;
        Vec4AddInPlace(MeshVelocity[i].AngVel, rotv);
    }
    MeshVelocityDirty = 0;
}
#endif

//100%
INCLUDE_ASM("object/animnode", cAnimNode_frameUpdate);
#ifdef SKIP_ASM
extern "C" void cObjectInterface_runFrameUpdateScript(tInstanceRecord* list);

/**
 * Runs the frame-update world script of the node's instance, and returns whether this node is still the instance's
 * active node.
 *
 * Passes Instance to cObjectInterface_runFrameUpdateScript, which runs the record's type-5 script through
 * cWScriptMan_doOnFrameUpdateScript (the type cWScriptMan uses for frame-update scripts), then compares the record's
 * active node with this node's cInstanceNode part. Its callers (cAnimObjectNode, cAnimTeeterNode and cAnimComboNode's
 * updateNode) return false from their node update when it returns false.
 *
 * @return true if this node is still the record's active node
 */
bool cAnimNode::frameUpdate()
{
    cInstanceNode* node = this;
    cObjectInterface_runFrameUpdateScript(Instance);
    return node->Instance->m_pActiveNode == node;
}
#endif

//100%
INCLUDE_ASM("object/animnode", cAnimNode_frameUpdateEvent);
#ifdef SKIP_ASM
/**
 * Tells whether a time lies inside the range stored at offsets 8 and 0xC.
 *
 * With start < end the range is [start, end); otherwise it is [end, start). A start of 1e10 means the range is
 * unset, and the answer is then 0.
 *
 * @param frame  the time to test
 * @return 1 if @p frame is inside the range, otherwise 0
 */
// Is t between the two bounds: [start, end) when start < end, else [end, start).
int cAnimNode::frameUpdateEvent(float frame)
{
    int inRange = 0;
    if (FrameStart != 1e10f) {
        if (FrameStart < FrameEnd) {
            if (FrameStart <= frame && frame < FrameEnd) inRange = 1;
        } else {
            if (!(FrameEnd <= frame)) return 0;
            inRange = frame < FrameStart;
        }
    }
    return inRange;
}
#endif
