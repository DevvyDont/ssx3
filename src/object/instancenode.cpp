#include "common.h"
#include "vu0.h"
#include "world/worldrecords.h"
#include "vtable.h"
#include "world/instancerecord.h"
#include "bx/math3d.h"
#include "world/worldview.h"
#include "bx/appman.h"
#include "object/floatingnode.h"
#include "object/instancenode.h"
#include "replay/bxreplayframe.h"
#include "ai/rider.h"
#include "bx/mathconst.h"
#include "bx/memnew.h"
#include "bx/memory.h"
#include "util/objectinterface.h"
#include "eefpu.h"
#include "object/deadnode.h"
#include "object/deadfadenode.h"
#include "object/restorenode.h"
#include "object/hidenode.h"
#include "render/ps2graphicsman.h"
#include "world/world.h"
#include "ealib/mem.h"
#include "object/instanceman.h"
#include "object/animframe.h"
#include "object/meshanimnode.h"
#include "placementnew.h"

//100%
INCLUDE_ASM("object/instancenode", __13cInstanceNodei12tObjNodeTypeP15tInstanceRecord);
#ifdef SKIP_ASM
extern "C" void cObjectInterface_addToFocusBox(void* node);

/**
 * Constructs the instance-node base of a node for a placed instance.
 *
 * Runs the sort-node constructor cSortObjNode::cSortObjNode, stores the record in Instance, installs cInstanceNode_vtbl
 * and makes this node the record's active node (cInstanceNode::setActiveNode). Unless the record flags have bit 0x100
 * or the type is ATYPE_DEAD, ATYPE_HIDE or ATYPE_DEADFADE, it also passes the record to cObjectInterface_addToFocusBox.
 *
 * @param bucket  update bucket
 * @param type  node type (tObjNodeType)
 * @param node  instance record the node drives
 */
cInstanceNode::cInstanceNode(int bucket, tObjNodeType type, tInstanceRecord* node) : cSortObjNode(bucket, type)
{
    Instance = node;
    setActiveNode(node);
    if ((node->m_iFlags & 0x100) == 0) {
        if (type != ATYPE_DEAD && type != ATYPE_HIDE && type != ATYPE_DEADFADE) {
            cObjectInterface_addToFocusBox(node);
        }
    }
}
#endif

//100%
INCLUDE_ASM("object/instancenode", __13cInstanceNodeiP14cBxReplayFrame);
#ifdef SKIP_ASM
/**
 * Rebuilds an instance node from a replay frame: the cSortObjNode part, its vtable and its instance record.
 *
 * The record comes from the frame's readReplayInstance(node) (frame slot 4, given this node).
 *
 * @param bucket      bucket index, passed on to the cSortObjNode constructor (On Tour const int bucket)
 * @param stream  replay frame to read from (On Tour cBxReplayFrame*)
 */
cInstanceNode::cInstanceNode(int bucket, cBxReplayFrame* stream) : cSortObjNode(bucket, stream)
{
    Instance = stream->readReplayInstance(this);
}
#endif

//100%
INCLUDE_ASM("object/instancenode", _$_13cInstanceNode);
#ifdef SKIP_ASM
extern "C" void clearActiveNode__13cInstanceNodeP15tInstanceRecord(cInstanceNode* self, tInstanceRecord* inst);

/**
 * Destroys an instance node: detaches it from its instance record and resets the record's flags; the cSortObjNode part
 * does the rest and frees it when asked.
 *
 * clearActiveNode clears the record's node pointer (+0xC) if it points here. The record's flags (+0x8) keep the upper
 * half and bits 8-9, get the upper half ORed into the lower half and get bit 1 set.
 */
cInstanceNode::~cInstanceNode()
{
    clearActiveNode(Instance);
    Instance->m_iFlags &= 0xFFFF0300;
    {
        tInstanceRecord* instance = Instance;
        int instFlags = instance->m_iFlags;
        instance->m_iFlags = instFlags | (instFlags >> 16);
    }
    Instance->m_iFlags |= 2;
}
#endif

//100%
INCLUDE_ASM("object/instancenode", setActiveNode__13cInstanceNodeP15tInstanceRecord);
#ifdef SKIP_ASM
/**
 * Makes this node the active node of an instance record (m_pActiveNode, record +0xC).
 *
 * @param inst  instance record
 */
void cInstanceNode::setActiveNode(tInstanceRecord* inst)
{
    inst->m_pActiveNode = this;
}
#endif

//100%
INCLUDE_ASM("object/instancenode", clearActiveNode__13cInstanceNodeP15tInstanceRecord);
#ifdef SKIP_ASM
/**
 * Clears an instance record's active node if it is this node.
 *
 * @param inst  instance record (may be 0)
 */
void cInstanceNode::clearActiveNode(tInstanceRecord* inst)
{
    if (inst != 0) {
        if (inst->m_pActiveNode == this) {
            inst->m_pActiveNode = 0;
        }
    }
}
#endif

extern "C" void* cObjectInterface_runExpireScript(tInstanceRecord* inst);

//100%
INCLUDE_ASM("object/instancenode", runInitScript__13cInstanceNode);
#ifdef SKIP_ASM
extern "C" void cObjectInterface_runInitScript(tInstanceRecord* inst);

/**
 * Runs the init world script (type 0) of the node's instance (cObjectInterface_runInitScript on Instance).
 *
 */
void cInstanceNode::runInitScript()
{
    cObjectInterface_runInitScript(Instance);
}
#endif

//100%
INCLUDE_ASM("object/instancenode", runExpireScript__13cInstanceNode);
#ifdef SKIP_ASM
/**
 * Runs the expire world script (type 4) of the node's instance through cObjectInterface_runExpireScript.
 *
 * @return cObjectInterface_runExpireScript's result (nonzero when a script ran)
 */
void* cInstanceNode::runExpireScript()
{
    return cObjectInterface_runExpireScript(Instance);
}
#endif

extern "C" void* cObjectInterface_runOnLoseFocusScript(tInstanceRecord* inst);

//100%
INCLUDE_ASM("object/instancenode", runOnLoseFocusScript__13cInstanceNode);
#ifdef SKIP_ASM
/**
 * Runs the lose-focus script of the node's instance through cObjectInterface_runOnLoseFocusScript().
 *
 * The instance record pointer at +0x18 is passed as the argument.
 *
 * @return cObjectInterface_runOnLoseFocusScript()'s result
 */
void* cInstanceNode::runOnLoseFocusScript()
{
    return cObjectInterface_runOnLoseFocusScript(Instance);
}
#endif

//100%
INCLUDE_ASM("object/instancenode", expire__13cInstanceNodeb);
#ifdef SKIP_ASM
/**
 * Expires an instance node: unless an expire script takes over, resets the record's flags and deletes the
 * node.
 *
 * With @p runscript set, cInstanceNode::runExpireScript (On Tour runExpireScript) looks for the instance's expire script; when
 * one runs, the node is left alone. Otherwise the record's flags (+0x8) are reset as in the destructor and
 * the node deletes itself through its virtual destructor (slot 1, flags 3).
 *
 * @param runscript  nonzero to try the instance's expire script first
 */
void cInstanceNode::expire(bool runscript)
{
    if (runscript != 0) {
        if (runExpireScript() != 0) return;
    }
    Instance->m_iFlags &= 0xFFFF0300;
    {
        tInstanceRecord* instance = Instance;
        int instFlags = instance->m_iFlags;
        instance->m_iFlags = instFlags | (instFlags >> 16);
    }
    Instance->m_iFlags |= 2;
    delete this;
}
#endif

//100%
INCLUDE_ASM("object/instancenode", loseFocus__13cInstanceNode);
#ifdef SKIP_ASM
/**
 * Drops an instance node that has lost focus: resets the record's flags and deletes the node.
 *
 * Like cInstanceNode::expire() without the script check, except that bits 8-9 of the record's flags (+0x8) are
 * cleared too (mask 0xFFFF0000) before the upper half is ORed into the lower half and bit 1 is set.
 */
void cInstanceNode::loseFocus()
{
    int* flagsPtr = (int*)(&Instance->m_iFlags);
    *flagsPtr &= 0xFFFF0000;
    flagsPtr = (int*)(&Instance->m_iFlags);
    *flagsPtr |= *flagsPtr >> 16;
    flagsPtr = (int*)(&Instance->m_iFlags);
    *flagsPtr |= 2;
    delete this;
}
#endif


//100%
INCLUDE_ASM("object/instancenode", cInstanceNode_runCollideScript__FPviii);
#ifdef SKIP_ASM
/**
 * Runs the world script attached to a collision with this instance.
 *
 * Forwards the collision, intersection and being to cObjectInterface_runCollideScript (On Tour cObjectInterface::runCollideScript);
 * the node itself is not used.
 *
 * @param collideInfo  the collision info (On Tour const tCollideInfo* tc)
 * @param intersectInfo  the intersection info (On Tour const tIntersectInfo* ti)
 * @param pBeing  the being that collided (On Tour cBeing* pBeing)
 */
void cInstanceNode::runCollideScript(int collideInfo, int intersectInfo, int pBeing)
{
    cObjectInterface_runCollideScript(collideInfo, intersectInfo, pBeing);
}
#endif

//100%
INCLUDE_ASM("object/instancenode", makeThisDead__13cInstanceNode);
#ifdef SKIP_ASM
extern "C" void* __9cDeadNodeP15tInstanceRecord(cDeadNode* mem, tInstanceRecord* inst);

/**
 * Replaces an instance node by a dead node: deletes this node and creates a cDeadNode for the same record.
 *
 * The node deletes itself through its virtual destructor (slot 1, flags 3), then a 0x1C-byte block
 * ("DeadNode") is constructed as a cDeadNode for the saved instance record by cDeadNode::cDeadNode. The record's
 * flags are not touched.
 */
void cInstanceNode::makeThisDead()
{
    tInstanceRecord* instance = Instance;
    delete this;
    __9cDeadNodeP15tInstanceRecord((cDeadNode*)cMemMan_alloc(0x1C, "DeadNode", 0x20000000, 0), instance);
}
#endif

//100%
INCLUDE_ASM("object/instancenode", writeToReplayFrame__13cInstanceNodeP14cBxReplayFrame);
#ifdef SKIP_ASM
/**
 * Writes an instance node to a replay frame: the cSortObjNode data, then the node through the stream's slot 6.
 *
 * The stream's virtual slot 6 takes the node itself, probably to record which instance it belongs to.
 *
 * @param stream  the replay frame stream to write to (On Tour cBxReplayFrame*)
 */
void cInstanceNode::writeToReplayFrame(cBxReplayFrame* stream)
{
    cSortObjNode::writeToReplayFrame(stream);
    stream->writeReplayInstance((cInstanceNode*)this);
}
#endif

//100%
INCLUDE_ASM("object/instancenode", cInstanceNode_buildMeshMat);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
// Prototype asserts: assert(inst); assert((mesh >= -1) && (mesh < pModel->m_iNumMeshes)); assert((int(a) & 15) == 0) (bx/math3d.h).

struct sInMat_FED8 {
    t4vect r[4];
};



// PORT: PS2-only VU0 inline asm (4x4 matrix copy through VU0 registers).
static inline void vu0CopyMat_FED8(sInMat_FED8* d, const sInMat_FED8* s)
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

static inline t4Vector row_FED8(const sInMat_FED8* m, int i)
{
    return m->r[i];
}

static inline void mulv_FED8(t4Vector& r, const t4Vector& a, const t4Vector& b)
{
    r.x = a.x * b.x;
    r.y = a.y * b.y;
    r.z = a.z * b.z;
    r.w = a.w * b.w;
}

// PORT: PS2-only VU0 inline asm (4x4 matrix multiply into a VU0 temporary, then d = t).
static inline void mul_FED8(sInMat_FED8* d, const sInMat_FED8* a, const sInMat_FED8* b)
{
    sInMat_FED8 t;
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
        : "r"(&t), "r"(a), "r"(b)
        : "memory");
#else
    sInMat_FED8 result_;
    for (int i = 0; i < 4; i++) {
        result_.r[i].x = a->r[0].x * b->r[i].x + a->r[1].x * b->r[i].y + a->r[2].x * b->r[i].z + a->r[3].x * b->r[i].w;
        result_.r[i].y = a->r[0].y * b->r[i].x + a->r[1].y * b->r[i].y + a->r[2].y * b->r[i].z + a->r[3].y * b->r[i].w;
        result_.r[i].z = a->r[0].z * b->r[i].x + a->r[1].z * b->r[i].y + a->r[2].z * b->r[i].z + a->r[3].z * b->r[i].w;
        result_.r[i].w = a->r[0].w * b->r[i].x + a->r[1].w * b->r[i].y + a->r[2].w * b->r[i].z + a->r[3].w * b->r[i].w;
    }
    t = result_;
#endif /* EE_INLINE_ASM */
    vu0CopyMat_FED8(d, &t);
}

// m = a * m
static inline void mulLeft_FED8(sInMat_FED8* m, const sInMat_FED8* a)
{
    sInMat_FED8 t2;
    mul_FED8(&t2, a, m);
    vu0CopyMat_FED8(m, &t2);
}

// dst = (local with its translation row scaled by s) * m.
static inline void mulScaled_FED8(sInMat_FED8* dst, const sInMat_FED8* local, const t4Vector& s, const sInMat_FED8* m)
{
    sInMat_FED8 l;
    l.r[0] = row_FED8(local, 0);
    l.r[1] = row_FED8(local, 1);
    l.r[2] = row_FED8(local, 2);
    t4Vector t;
    t4Vector r3 = local->r[3];
    mulv_FED8(t, r3, s);
    l.r[3] = t;
    mul_FED8(dst, &l, m);
}

/**
 * Builds the world matrix of one mesh of a placed instance, walking up the model's mesh hierarchy.
 *
 * If the instance has an active node (m_pActiveNode) that has animation matrices (hasAnimMats), mesh @p mesh's matrix
 * comes straight from its getAnimMat. Otherwise the base is the node's getRootTransform or the record's own matrix
 * (m_fmTransform). For mesh >= 0 the mesh's local matrix (m_Model's m_MeshHeirarchy[mesh].m_pMeshMatrix) is multiplied
 * by each parent's (m_iParentID, until tMeshHeirarchyRecord::kNoParent), every translation row scaled by the instance
 * scale (m_fScale), and finally by the base; mesh kNoParent gives the base itself.
 *
 * @param self  the instance record (static: On Tour inst)
 * @param mesh  the mesh index, or tMeshHeirarchyRecord::kNoParent for the instance's root
 * @param out   receives the matrix (On Tour mat)
 */
// Builds the world matrix of mesh `mesh` by walking its parent chain.
extern "C" void cInstanceNode_buildMeshMat(tInstanceRecord* self, int mesh, sInMat_FED8* out)
{
    const sInMat_FED8* base = (const sInMat_FED8*)&self->m_fmTransform;
    tModelRecord* pModel = self->m_Model;
    cInstanceNode* instNode = self->m_pActiveNode;
    if (instNode != 0) {
        if (mesh != tMeshHeirarchyRecord::kNoParent && instNode->hasAnimMats()) {
            vu0CopyMat_FED8(out, (const sInMat_FED8*)self->m_pActiveNode->getAnimMat(mesh));
            return;
        }
        base = (const sInMat_FED8*)self->m_pActiveNode->getRootTransform();
    }
    tMeshHeirarchyRecord* parts = pModel->m_MeshHeirarchy;
    if (mesh >= 0) {
        float k = self->m_fScale;
        t4Vector scaleVec;
        scaleVec.x = k;
        scaleVec.y = k;
        scaleVec.z = k;
        scaleVec.w = 1.0f;
        vu0CopyMat_FED8(out, (const sInMat_FED8*)parts[mesh].m_pMeshMatrix);
        {
            t4Vector scaledPos;
            t4Vector translation = out->r[3];
            mulv_FED8(scaledPos, translation, scaleVec);
            out->r[3] = scaledPos;
        }
        for (mesh = parts[mesh].m_iParentID; mesh != tMeshHeirarchyRecord::kNoParent; mesh = parts[mesh].m_iParentID) {
            sInMat_FED8 chained;
            mulScaled_FED8(&chained, (const sInMat_FED8*)parts[mesh].m_pMeshMatrix, scaleVec, out);
            vu0CopyMat_FED8(out, &chained);
        }
        mulLeft_FED8(out, base);
    } else {
        vu0CopyMat_FED8(out, base);
    }
}
#endif

//100%
INCLUDE_ASM("object/instancenode", makeAnimMats__13cInstanceNodePC8t4MatrixP8t4Matrix);
#ifdef SKIP_ASM
static inline void buildBone_0288(t4Matrix* d, const t4Matrix* parent, const t4Matrix* m, const t4Vector& scale)
{
    t4Matrix local;
    t4Vector v;
    t4Vector tr;
    t4Matrix t;
    v = *(t4Vector*)((float (*)[4])&m->row[0])[0];
    *(t4Vector*)((float (*)[4])&local.row[0])[0] = v;
    v = *(t4Vector*)((float (*)[4])&m->row[0])[1];
    *(t4Vector*)((float (*)[4])&local.row[0])[1] = v;
    v = *(t4Vector*)((float (*)[4])&m->row[0])[2];
    *(t4Vector*)((float (*)[4])&local.row[0])[2] = v;
    tr = *(t4Vector*)((float (*)[4])&m->row[0])[3];
    v.x = tr.x * scale.x;
    v.y = tr.y * scale.y;
    v.z = tr.z * scale.z;
    v.w = tr.w * scale.w;
    *(t4Vector*)((float (*)[4])&local.row[0])[3] = v;
    Mat4MulVolatile(&t, parent, &local);
    Mat4CopyVolatile(d, &t);
}

/**
 * Builds the matrix of every mesh of the instance's model from its parent's matrix and the mesh's local
 * matrix.
 *
 * For each mesh (model at record +0x80: count +0x4, 0x10-byte entries +0x8) the local matrix's translation is scaled by
 * the record's scale (+0x84), then combined with out[parent], or with @p parent for a mesh whose parent index is
 * tMeshHeirarchyRecord::kNoParent. A parent mesh must therefore come before its children.
 *
 * @param parent  root transform for meshes without a parent (On Tour root)
 * @param out     receives one matrix per mesh (On Tour animMats)
 */
void cInstanceNode::makeAnimMats(const t4Matrix*parent, t4Matrix*out)
{
    tInstanceRecord* instance = Instance;
    tModelRecord* sk = instance->m_Model;
    float uniformScale = instance->m_fScale;
    tMeshHeirarchyRecord* bone = sk->m_MeshHeirarchy;
    t4Vector scale;
    scale.x = uniformScale;
    scale.y = uniformScale;
    scale.z = uniformScale;
    scale.w = 1.0f;
    for (int i = 0; i < sk->m_iNumMeshes; i++, bone++) {
        t4Matrix boneMat;
        if (bone->m_iParentID != tMeshHeirarchyRecord::kNoParent) {
            buildBone_0288(&boneMat, &out[bone->m_iParentID], ((t4Matrix*)bone->m_pMeshMatrix), scale);
            Mat4CopyVolatile(&out[i], &boneMat);
        } else {
            buildBone_0288(&boneMat, parent, ((t4Matrix*)bone->m_pMeshMatrix), scale);
            Mat4CopyVolatile(&out[i], &boneMat);
        }
    }
}
#endif

//100%
INCLUDE_ASM("object/instancenode", getBoundBoxInfo__C13cInstanceNodeR9tBoundBoxRf);
#ifdef SKIP_ASM
/**
 * Reports the instance's bound box and the radius around the instance's position that holds all of it.
 *
 * The box gets the record's min (+0x60) and max (+0x6C) corners with w = 1; the radius is the
 * largest distance from the record's position (+0x40) to any of the box's eight corners.
 *
 * @param box     receives the min and max corners (On Tour tBoundBox&)
 * @param radius  receives the radius
 */
// Writes the model's bounding box (min, max) and the radius of the sphere around its centre that holds every corner.
void cInstanceNode::getBoundBoxInfo(tBoundBox& box, float& radius) const
{
    t4Vector point;
    point.x = Instance->m_fvMin.m[0];
    point.y = Instance->m_fvMin.m[1];
    point.z = Instance->m_fvMin.m[2];
    point.w = 1.0f;
    box.MinPoint = point;
    point.x = Instance->m_fvMax.m[0];
    point.y = Instance->m_fvMax.m[1];
    point.z = Instance->m_fvMax.m[2];
    box.MaxPoint = point;
    point = *(t4Vector*)&Instance->m_fmTransform.m[3][0];
    t4Vector* mx = &box.MaxPoint;
    t4Vector* ctr = &point;
    float best = 0.0f;
    for (int i = 0; i < 8; i++) {
        float x = (i & 1) ? box.MinPoint.x : mx->x;
        float y = (i & 2) ? box.MinPoint.y : mx->y;
        float z = (i & 4) ? box.MinPoint.z : mx->z;
        t4Vector corner;
        corner.x = x;
        corner.y = y;
        corner.z = z;
        corner.w = 1.0f;
        t4Vector delta = corner - *ctr;
        float distSq = Vec4Dot(delta, delta);
        if (best < distSq) best = distSq;
    }
    radius = SqrtF(best);
}
#endif

//100%
INCLUDE_ASM("object/instancenode", hasAnimationChannels);
#ifdef SKIP_ASM
/**
 * Returns whether any mesh of an instance's model is animated.
 *
 * Walks the model's mesh list (self +0x80: count +0x4, 16-byte entries at +0x8) and checks each entry's animated word
 * (+0x8).
 *
 * @return true if at least one mesh is animated
 */
extern "C" bool hasAnimationChannels(tInstanceRecord* self)
{
    tModelRecord* list = self->m_Model;
    int i;
    int count = list->m_iNumMeshes;
    tMeshHeirarchyRecord* meshEntry = (list->m_MeshHeirarchy);
    for (i = 0; i < count; i++, meshEntry++) {
        if (meshEntry->m_MeshAnim != 0) {
            return true;
        }
    }
    return false;
}
#endif

//100%
INCLUDE_ASM("object/instancenode", __9cDeadNodeP15tInstanceRecord);
#ifdef SKIP_ASM
/**
 * Constructs a dead node: the placeholder that keeps an expired or collected instance out of the world.
 *
 * Runs the cInstanceNode constructor (cInstanceNode::cInstanceNode) for bucket 8 with node type 6 and the record, stores
 * cDeadNode_vtbl, then edits the record's flags (+0x8): clears bits 5-6, clears bit 1 and sets bit 2. Allocated as
 * 0x1C bytes ("DeadNode") by cInstanceNode::makeThisDead, the debounce node and the world scripts.
 *
 * @param pInst  the instance record (On Tour pInst)
 */
cDeadNode::cDeadNode(tInstanceRecord* pInst) : cInstanceNode(8, ATYPE_DEAD, pInst)
{
    unsigned int* recordFlags = (unsigned int*)(&Instance->m_iFlags);
    *recordFlags &= 0xFFFFFF9F;
    recordFlags = (unsigned int*)(&Instance->m_iFlags);
    *recordFlags = (*recordFlags & 0xFFFFFFFD) | 4;
}
#endif

//100%
INCLUDE_ASM("object/instancenode", __13cDeadFadeNodeiP15tInstanceRecordP17tMakeDeadFadeDataP13cInstanceNode);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).

// PORT: array new bound to the tagged allocator
void* operator new[](unsigned int size, const char* tag, int flags, int d) __asm__("operator_new__FUi");


struct sDfMat_0750 {
    t4vect r[4];
};

struct sDfMatElem_0750 {
    t4vect r[4];
    sDfMatElem_0750() {}
};

struct sDfPart_0750 {
    int parent;
    int pad4;
    int pad8;
    sDfMat_0750* mat;   // 0xC
};

struct sDfModel_0750 {
    int pad0;
    int count;              // 0x4
    sDfPart_0750* parts;    // 0x8
};






// PORT: PS2-only VU0 inline asm (4x4 matrix multiply, d = b * a).
static inline void vu0MulMat_0750(sDfMat_0750* d, const void* a, const sDfMat_0750* b)
{
#if EE_INLINE_ASM
    __asm__ __volatile__(
        ".set noreorder\n"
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
        ".set reorder\n"
        :
        : "r"(d), "r"(a), "r"(b)
        : "memory");
#else
    sDfMat_0750 result;
    for (int i = 0; i < 4; i++) {
        result.r[i].x = ((t4Matrix*)a)->row[0].x * b->r[i].x + ((t4Matrix*)a)->row[1].x * b->r[i].y
            + ((t4Matrix*)a)->row[2].x * b->r[i].z + ((t4Matrix*)a)->row[3].x * b->r[i].w;
        result.r[i].y = ((t4Matrix*)a)->row[0].y * b->r[i].x + ((t4Matrix*)a)->row[1].y * b->r[i].y
            + ((t4Matrix*)a)->row[2].y * b->r[i].z + ((t4Matrix*)a)->row[3].y * b->r[i].w;
        result.r[i].z = ((t4Matrix*)a)->row[0].z * b->r[i].x + ((t4Matrix*)a)->row[1].z * b->r[i].y
            + ((t4Matrix*)a)->row[2].z * b->r[i].z + ((t4Matrix*)a)->row[3].z * b->r[i].w;
        result.r[i].w = ((t4Matrix*)a)->row[0].w * b->r[i].x + ((t4Matrix*)a)->row[1].w * b->r[i].y
            + ((t4Matrix*)a)->row[2].w * b->r[i].z + ((t4Matrix*)a)->row[3].w * b->r[i].w;
    }
    *d = result;
#endif /* EE_INLINE_ASM */
}

static inline t4Vector row_0750(const sDfMat_0750* m, int i)
{
    return m->r[i];
}

static inline void mulv_0750(t4Vector& r, const t4Vector& a, const t4Vector& b)
{
    r.x = a.x * b.x;
    r.y = a.y * b.y;
    r.z = a.z * b.z;
    r.w = a.w * b.w;
}

// Builds a part matrix: dst = parent * (local with its translation row scaled by s).
static inline void partMat_0750(sDfMat_0750* dst, const void* parentMat, const sDfMat_0750* m, const t4Vector& s)
{
    sDfMat_0750 l;
    l.r[0] = row_0750(m, 0);
    l.r[1] = row_0750(m, 1);
    l.r[2] = row_0750(m, 2);
    t4Vector t;
    t4Vector r3 = m->r[3];
    mulv_0750(t, r3, s);
    l.r[3] = t;
    sDfMat_0750 tt;
    vu0MulMat_0750(&tt, parentMat, &l);
    Mat4CopyVolatile(dst, &tt);
}

/**
 * Constructs a dead-fade node: the object fades out and sinks while keeping the pose it had when it died.
 *
 * Copies the first 12 bytes of the fade data to +0x1C, sets the fade step to frame time / fade duration (desc
 * +0x8) and the sink speed to desc +0xC * frame time, starting fully opaque at depth 0. Allocates one matrix
 * per model part ("DeadFadeAnimMats"): copied from the old node's animation matrices when it has them (slots
 * 26/27), otherwise built from the part hierarchy under the old node's root transform (slot 24) or the
 * instance's world matrix. Then deletes the old node and updates the instance's flag bits.
 *
 * @param bucket  update bucket passed to the instance-node constructor
 * @param obj     the world instance (On Tour tInstanceRecord*)
 * @param desc    the fade data (On Tour tMakeDeadFadeData*)
 * @param other   the instance's previous node, or 0 (On Tour pOldNode); it is deleted here
 */
cDeadFadeNode::cDeadFadeNode(int bucket, tInstanceRecord* obj, tMakeDeadFadeData* desc, cInstanceNode* other)
    : cInstanceNode(bucket, ATYPE_DEADFADE, obj)
{
    sDfMatElem_0750** pm = (sDfMatElem_0750**)&AnimMats;
    ((unsigned int*)&(Data).InstId)[0] = 0xFFFFFFFF;
    Data = *(tMakeDeadData*)desc;
    FadeRate = cObjectInterface_getUpdateTime() / desc->FadeTime;
    DistRate = desc->ZVel * cObjectInterface_getUpdateTime();
    Dist = 0.0f;
    Fade = 1.0f;
    sDfModel_0750* model = ((sDfModel_0750*)(Instance)->m_Model);
    *pm = new ("DeadFadeAnimMats", 0x20000000, 0) sDfMatElem_0750[model->count];
    if (other != 0 && other->hasAnimMats()) {
        sDfMat_0750* src = (sDfMat_0750*)other->getAnimMats();
        MEM_copy(((sDfMatElem_0750*)AnimMats), src, model->count << 6);
    } else {
        sDfMat_0750* base = &(*(sDfMat_0750*)&Instance->m_fmTransform);
        if (other != 0) {
            base = (sDfMat_0750*)other->getRootTransform();
        }
        sDfPart_0750* part = model->parts;
        float k = Instance->m_fScale;
        t4Vector scaleVec;
        scaleVec.x = k;
        scaleVec.y = k;
        scaleVec.z = k;
        scaleVec.w = 1.0f;
        sDfMat_0750 partMatrix;
        for (int i = 0; i < model->count; i++, part++) {
            int parent = part->parent;
            if (parent != tMeshHeirarchyRecord::kNoParent) {
                partMat_0750(&partMatrix, &((sDfMatElem_0750*)AnimMats)[parent], part->mat, scaleVec);
                Mat4CopyVolatile(&((sDfMatElem_0750*)AnimMats)[i], &partMatrix);
            } else {
                partMat_0750(&partMatrix, base, part->mat, scaleVec);
                Mat4CopyVolatile(&((sDfMatElem_0750*)AnimMats)[i], &partMatrix);
            }
        }
    }
    if (other != 0) {
        delete other;
    }
    (*(unsigned int*)&Instance->m_iFlags) &= ~0x60;
    Instance->m_iFlags = (((unsigned int)(Instance)->m_iFlags) & ~2) | 4;
}
#endif

//100%
INCLUDE_ASM("object/instancenode", __13cDeadFadeNodeiP14cBxReplayFrame);
#ifdef SKIP_ASM
/**
 * Reconstructs a dead-fade node from a replay frame.
 *
 * Runs the replay cInstanceNode constructor (cInstanceNode::cInstanceNode), installs cDeadFadeNode_vtbl, sets the word
 * at +0x1C to -1 and clears the word at +0x38. The replay loader calls it for node type 22 on a cMemMan_alloc(0x3C,
 * "DeadFade") block and deletes the node again at once.
 *
 * @param bucket  update bucket
 * @param stream  the replay frame, passed on to the cInstanceNode replay constructor
 */
cDeadFadeNode::cDeadFadeNode(int bucket, cBxReplayFrame* stream) : cInstanceNode(bucket, stream)
{
    Data.InstId = 0xFFFFFFFFU;
    AnimMats = 0;
}
#endif

//100%
INCLUDE_ASM("object/instancenode", _$_13cDeadFadeNode);
#ifdef SKIP_ASM
/**
 * Destroys the dead-fade node: frees its part matrices (AnimMats) when it has them; the cInstanceNode part does the
 * rest and frees it when asked.
 */
cDeadFadeNode::~cDeadFadeNode()
{
    void* partMats = AnimMats;
    if (partMats != 0) {
        cMemMan_free(partMats);
    }
}
#endif

//100%
INCLUDE_ASM("object/instancenode", update__13cDeadFadeNode);
#ifdef SKIP_ASM
/**
 * Advances a dead-fade node by one frame: sinks it further and fades it out.
 *
 * Adds the sink speed to the depth (+0x30) and subtracts the fade step from the opacity (+0x28). Once the
 * opacity has reached 0, cObjectInterface_makeDead() applies the fade data's follow-up event to the instance (event 0
 * turns it into a dead node, 3 into a restore node).
 */
void cDeadFadeNode::update()
{
    float fade;
    Dist += DistRate;
    fade = Fade;
    if (fade > 0.0f) {
        Fade = fade - FadeRate;
    } else {
        cObjectInterface_makeDead(Instance, &Data);
    }
}
#endif

//100%
INCLUDE_ASM("object/instancenode", loseFocus__13cDeadFadeNode);
#ifdef SKIP_ASM
/**
 * Applies the dead fade node's stored instance event (+0x1C) to its instance record (+0x18) when it loses
 * focus.
 *
 * cObjectInterface_makeDead() passes both to makeDead(), which by event kind deletes the record's node (1), replaces
 * it with a new "DeadNode" (0) or with a "RestoreNode" (3); the update does the same once the fade timer runs
 * out.
 */
void cDeadFadeNode::loseFocus()
{
    cObjectInterface_makeDead(Instance, &Data);
}
#endif

//100%
INCLUDE_ASM("object/instancenode", render__13cDeadFadeNode);
#ifdef SKIP_ASM

struct sDfSlot_350CB8 {
    int f0;
    int type;
};

struct sDfCam_350CB8 {
    char pad_0x0[0x20];
    sDfSlot_350CB8 slots[(0x3F0 - 0x20) / 8];  // 0x20
    struct {
        int kind;
        char pad[0x14];
    } paths[1];                     // 0x3F0
};

struct sDfObj_350CB8 {
    char pad_0x0[0x60];
    float pos[3];                   // 0x60
    float scl[3];                   // 0x6C
    char pad_0x78[0x7D - 0x78];
    unsigned char slot;             // 0x7D
    short path;                     // 0x7E
    char pad_0x80[0x94 - 0x80];
    void* light;                    // 0x94
};


typedef int (*DfCullFn_350CB8)(void*, t4vect*, t4vect*, const t4Matrix&);



// PORT: PS2-only VU0 inline asm (4x4 matrix copy).
static inline void MatCopy_350CB8(t4Matrix* d, const t4Matrix* s)
{
#if EE_INLINE_ASM
    __asm__(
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

static inline bool IsT6_350CB8(sDfCam_350CB8* c, int i)
{
    return c->slots[i].type == 6;
}

static inline int Visible_350CB8(sDfCam_350CB8* cam, sDfObj_350CB8* obj)
{
    if (obj->slot == 0xFF) {
        return 1;
    }
    if (IsT6_350CB8(cam, obj->slot)) {
        return cam->paths[obj->path].kind == 3;
    }
    return 0;
}

/**
 * Draws a fading dead object, lowered by its sink depth and with its current opacity.
 *
 * Skips the object unless the world cache reports its section as drawable, or when its bounding box the
 * graphics manager culls (slot 93), then draws the instance (slot 95) with an identity matrix translated down
 * by the depth (+0x30), the opacity (+0x28) and the saved part matrices (+0x38).
 */
// Draws the fading corpse: culls its box, then draws it lowered by the fade depth at 0x30.
void cDeadFadeNode::render()
{
    sDfCam_350CB8* cam = (sDfCam_350CB8*)cWorld_m_pTheWorld->m_pWorldCache;
    if (!Visible_350CB8(cam, ((sDfObj_350CB8*)Instance))) {
        return;
    }
    cPS2GraphicsMan* gfx = cGraphicsMan_TheGraphicsMan;
    {
#if RETAIL_VTABLES
        sVEntry<void>* vt = (sVEntry<void>*)VPTR_OF(cGraphicsMan, gfx);
        char* thisp = (char*)gfx + vt[93].delta;
        t4vect box[2];
        box[0].x = Instance->m_fvMin.m[0];
        box[0].y = Instance->m_fvMin.m[1];
        box[0].z = Instance->m_fvMin.m[2];
        box[0].w = 1.0f;
        box[1].x = Instance->m_fvMax.m[0];
        box[1].y = Instance->m_fvMax.m[1];
        box[1].z = Instance->m_fvMax.m[2];
        box[1].w = 1.0f;
        int res = ((DfCullFn_350CB8)vt[93].fn)(thisp, &box[0], &box[1], gfx->GetNetMatrix());
#else
        t4vect box[2];
        box[0].x = Instance->m_fvMin.m[0];
        box[0].y = Instance->m_fvMin.m[1];
        box[0].z = Instance->m_fvMin.m[2];
        box[0].w = 1.0f;
        box[1].x = Instance->m_fvMax.m[0];
        box[1].y = Instance->m_fvMax.m[1];
        box[1].z = Instance->m_fvMax.m[2];
        box[1].w = 1.0f;
        int res = gfx->ClipBoundBox(box[0], box[1], gfx->GetNetMatrix());
#endif /* RETAIL_VTABLES */
        if (res == GM_CLIPCODE_OUTSIDE) {
            return;
        }
    }
    t4Matrix xf;
    MatCopy_350CB8(&xf, &t4mat_Identity);
    t4Vector offset;
    offset.x = 0.0f;
    offset.y = 0.0f;
    offset.z = -Dist;
    offset.w = 1.0f;
    xf.row[3] = offset;
    gfx->RenderModel(Instance, Instance->m_MaterialBlock, xf, Fade, AnimMats, 0, 0);
}
#endif

//100%
INCLUDE_ASM("object/instancenode", writeToReplayFrame__13cDeadFadeNodeP14cBxReplayFrame);
#ifdef SKIP_ASM
/**
 * Writes the dead-fade node's replay data using the base cInstanceNode::writeToReplayFrame().
 *
 * @param stream  the replay frame stream
 */
void cDeadFadeNode::writeToReplayFrame(cBxReplayFrame* stream)
{
    cInstanceNode::writeToReplayFrame(stream);
}
#endif

//100%
INCLUDE_ASM("object/instancenode", __9cHideNodeP15tInstanceRecord);
#ifdef SKIP_ASM
/**
 * Constructs a hide node for an instance record (node type 16, bucket 1).
 *
 * Runs the cInstanceNode constructor cInstanceNode::cInstanceNode with bucket 1, type 0x10 and the instance record, installs the
 * vtable cHideNode_vtbl, then in the record's flags (+0x8) clears bits 5 and 6 (0x60) and bit 1 and sets bit 2. The world
 * script code (src/seg/seg_1FBE38.cpp) calls it on a cMemMan_alloc(0x1C) block.
 *
 * @param instRecord  the instance record to hide
 */
cHideNode::cHideNode(tInstanceRecord* instRecord) : cInstanceNode(1, ATYPE_HIDE, instRecord)
{
    unsigned int* recordFlags = (unsigned int*)(&Instance->m_iFlags);
    *recordFlags &= 0xFFFFFF9F;
    recordFlags = (unsigned int*)(&Instance->m_iFlags);
    *recordFlags = (*recordFlags & 0xFFFFFFFD) | 4;
}
#endif

//100%
INCLUDE_ASM("object/instancenode", __9cHideNodeiP14cBxReplayFrame);
#ifdef SKIP_ASM
/**
 * Reconstructs a hide node from a replay frame.
 *
 * Runs the replay cInstanceNode constructor (cInstanceNode::cInstanceNode) and installs the hide node vtable cHideNode_vtbl.
 * The replay loader calls it for node type 16 on a cMemMan_alloc(0x1C, "Hide") block.
 *
 * @param bucket  update bucket
 * @param stream  the replay frame, passed on to the cInstanceNode replay constructor
 */
cHideNode::cHideNode(int bucket, cBxReplayFrame* stream) : cInstanceNode(bucket, stream)
{
}
#endif

//100%
INCLUDE_ASM("object/instancenode", writeToReplayFrame__9cHideNodeP14cBxReplayFrame);
#ifdef SKIP_ASM
/**
 * Writes the node to a replay frame by forwarding to cInstanceNode::writeToReplayFrame.
 *
 * It fills the writeToReplayFrame slot (word 25) of the hide node vtable cHideNode_vtbl.
 *
 * @param stream  the replay frame stream
 */
void cHideNode::writeToReplayFrame(cBxReplayFrame* stream)
{
    cInstanceNode::writeToReplayFrame(stream);
}
#endif

//100%
INCLUDE_ASM("object/instancenode", __12cRestoreNodeP15tInstanceRecord);
#ifdef SKIP_ASM
/**
 * Constructs a restore node for an instance record (node type 19, bucket 1).
 *
 * Runs the cInstanceNode constructor cInstanceNode::cInstanceNode with bucket 1, type 19 and the instance record, installs the vtable
 * cRestoreNode_vtbl, then in the record's flags (+0x8) clears bits 5 and 6 (0x60) and bit 1 and sets bit 2. World script code
 * and the debounce node code call it on a cMemMan_alloc(0x1C, "RestoreNode") block.
 *
 * @param instRecord  the instance record to restore
 */
cRestoreNode::cRestoreNode(tInstanceRecord* instRecord) : cInstanceNode(1, ATYPE_RESTORE, instRecord)
{
    unsigned int* recordFlags = (unsigned int*)(&Instance->m_iFlags);
    *recordFlags &= 0xFFFFFF9F;
    recordFlags = (unsigned int*)(&Instance->m_iFlags);
    *recordFlags = (*recordFlags & 0xFFFFFFFD) | 4;
}
#endif

//100%
INCLUDE_ASM("object/instancenode", __12cRestoreNodeiP14cBxReplayFrame);
#ifdef SKIP_ASM
/**
 * Reconstructs a restore node from a replay frame.
 *
 * Runs the replay cInstanceNode constructor (cInstanceNode::cInstanceNode) and installs the restore node vtable
 * cRestoreNode_vtbl. The replay loader calls it for node type 19 on a cMemMan_alloc(0x1C, "Restore") block.
 *
 * @param bucket  update bucket
 * @param stream  the replay frame, passed on to the cInstanceNode replay constructor
 */
cRestoreNode::cRestoreNode(int bucket, cBxReplayFrame* stream) : cInstanceNode(bucket, stream)
{
}
#endif

//100%
INCLUDE_ASM("object/instancenode", writeToReplayFrame__12cRestoreNodeP14cBxReplayFrame);
#ifdef SKIP_ASM
/**
 * Writes the node to a replay frame by forwarding to cInstanceNode::writeToReplayFrame.
 *
 * It fills the writeToReplayFrame slot (word 25) of the restore node vtable cRestoreNode_vtbl.
 *
 * @param stream  the replay frame stream
 */
void cRestoreNode::writeToReplayFrame(cBxReplayFrame* stream)
{
    cInstanceNode::writeToReplayFrame(stream);
}
#endif

//100%
INCLUDE_ASM("object/instancenode", __12cInstanceManii);
#ifdef SKIP_ASM
/**
 * Despite the name, constructs the instance manager: a pool of instance records on a free list.
 *
 * Its only caller (gameload.cpp) builds the game's InstanceMan with it, and On Tour's cInstanceMan
 * constructor has
 * the same (instanceSectionId, numInstances) parameters. Allocates @p n 0xB0-byte records ("Instance"),
 * resets
 * each and links them all into the free list.
 *
 * @param instanceSectionId  instance section ID, stored in the first word (the game passes 0x80)
 * @param n  number of instance records (On Tour numInstances)
 */
cInstanceMan::cInstanceMan(int instanceSectionId, int n)
{
    int i;
    InstanceSectionId = instanceSectionId;
    NumInstances = n;
    tInstanceManRecord** slot = &Instances;
    tInstanceManRecord* mem = (tInstanceManRecord*)operator_new(n * 176, "Instance", 0x20000000, 0);
    tInstanceManRecord* record = mem;
    int j;
    for (j = n - 1; j != -1; j--, record++) {
        record->m_RID = 0xFFFFFFFF;
        record->m_SMap.m_uiLocked = 0;
        record->m_SMap.m_uiSectionID = 0xFF;
        record->m_SMap.m_iHullID = -1;
    }
    *slot = mem;
    FreeInstances = 0;
    for (i = 0; i < NumInstances; i++) {
        ((tInstanceList*)&Instances[i])->Next = FreeInstances;
        FreeInstances = (tInstanceList*)&Instances[i];
    }
}
#endif

//100%
INCLUDE_ASM("object/instancenode", _$_12cInstanceMan);
#ifdef SKIP_ASM
/**
 * Destroys the world instance manager.
 *
 * Frees the array at +0xC with cMemMan_free if there is one, then calls operator delete when bit 0 of g++'s delete flag
 * is set.
 */
cInstanceMan::~cInstanceMan()
{
    void* instances = Instances;
    if (instances != 0) {
        cMemMan_free(instances);
    }
}
#endif

//100%
INCLUDE_ASM("object/instancenode", cInstanceMan_allocInstance1);
#ifdef SKIP_ASM
struct sWSNode {
    sWSNode* next;
    int pad4;
    unsigned int flags;
    char pad0C[0x78 - 0xC];
    unsigned int type : 8;
    unsigned int index : 24;
    char pad7C[0xB0 - 0x7C];
};

/**
 * Takes an instance record off the instance manager's free list (+0x8) and stamps it.
 *
 * The record's type byte (+0x78) becomes the manager's section ID (low byte of +0x0) and its 24-bit index the record's
 * position in the record array (+0xC, 0xB0 bytes each); flag 0x2000 is set in its flags word (+0x8).
 *
 * Likely bug: an empty free list is not handled; the null record is written to.
 *
 * @return the record
 */
extern "C" sWSNode* cInstanceMan_allocInstance1(cInstanceMan* self)
{
    sWSNode* node = (sWSNode*)self->FreeInstances;
    if (node != 0) {
        self->FreeInstances = (tInstanceList*)node->next;
    }
    node->type = *(unsigned char*)&self->InstanceSectionId;
    node->index = node - (sWSNode*)self->Instances;
    node->flags |= 0x2000;
    return node;
}
#endif

//100%
INCLUDE_ASM("object/instancenode", cInstanceMan_allocInstance);
#ifdef SKIP_ASM
/**
 * Takes a specific instance record out of the instance manager's free list.
 *
 * The record's index is @p id >> 8. When it is found on the free list it is unlinked, given the manager's type
 * (On Tour InstanceSectionId), flag 0x2000 and its index.
 *
 * @param id  the resource ID of the instance (On Tour tResourceID); bits 8 and up are the record index
 * @return the record, or 0 when it is not on the free list
 */
extern "C" sWSNode* cInstanceMan_allocInstance(cInstanceMan* self, unsigned int id)
{
    sWSNode** link = (sWSNode**)&self->FreeInstances;
    sWSNode* inst = (sWSNode*)self->FreeInstances;
    while (inst != 0) {
        if (inst - (sWSNode*)self->Instances == (id >> 8)) {
            *link = inst->next;
            inst->type = *(unsigned char*)&self->InstanceSectionId;
            int idx = inst - (sWSNode*)self->Instances;
            inst->flags |= 0x2000;
            inst->index = idx;
            return inst;
        }
        link = &inst->next;
        inst = inst->next;
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("object/instancenode", freeInstance__12cInstanceManP15tInstanceRecord);
#ifdef SKIP_ASM
/**
 * Puts an instance record back on the instance manager's free list (+0x8): the record's first word links to the old
 * head.
 *
 * @param node  the instance record
 * @return the previous list head
 */
int cInstanceMan::freeInstance(tInstanceRecord* node)
{
    int oldHead = (int)FreeInstances;
    *(int*)node = oldHead;
    FreeInstances = (tInstanceList*)((int)node);
    return oldHead;
}
#endif

//100%
INCLUDE_ASM("object/instancenode", copyInstance__12cInstanceManP15tInstanceRecordT1);
#ifdef SKIP_ASM
/**
 * Copies one instance record over another, keeping the destination's own id (m_RID) and setting its flag
 * 0x2000.
 *
 * MEM_copy of 0xA0 bytes, then the saved m_RID is put back and bit 0x2000 of m_iFlags is set. The manager itself
 * is not used.
 *
 * @param dst  record to overwrite
 * @param src  record to copy from
 */
void cInstanceMan::copyInstance(tInstanceRecord* dst, tInstanceRecord* src)
{
    unsigned int saved = dst->m_RID;
    MEM_copy(dst, src, 160);
    dst->m_RID = saved;
    dst->m_iFlags |= 0x2000;
}
#endif

//100%
INCLUDE_ASM("object/instancenode", cInstanceMan_getInstanceRecord);
#ifdef SKIP_ASM
/**
 * Claims the dynamic instance record with a given id.
 *
 * When the id's low byte matches the manager's section id (+0x0), takes record id >> 8 from the record array (+0xC,
 * 0xB0 bytes each), stamps its id (+0x78: section byte, index) and sets flag 0x2000 (in use).
 *
 * @param handle  instance id (tResourceID)
 * @return the record, or 0 when the id belongs to another section
 */
tInstanceManRecord* cInstanceMan::getInstanceRecord(unsigned int handle)
{
    if ((handle & 0xFF) == InstanceSectionId) {
        tInstanceManRecord* record = &Instances[handle >> 8];
        record->m_bfRID.m_uiSectionID = InstanceSectionId;
        record->m_bfRID.m_uiUID = record - Instances;
        record->m_iFlags |= 0x2000;
        return record;
    }
    return 0;
}
#endif
