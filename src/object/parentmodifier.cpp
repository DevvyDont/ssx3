#include "common.h"
#include "vu0.h"
#include "object/multisplinemodifier.h"
#include "world/instancerecord.h"
#include "ai/rider.h"
#include "bx/appman.h"
#include "object/objectnode.h"
#include "render/particle.h"
#include "object/modifierblock.h"
#include "object/instancenode.h"
#include "object/physicsmodifier.h"
#include "bx/math3d.h"
#include "object/particlenode.h"
#include "replay/bxreplayframe.h"
#include "object/positionmodifier.h"
#include "object/parentmodifier.h"
#include "object/magnetmodifier.h"
#include "object/avasplinemodifier.h"
#include "object/effectmodifier.h"
#include "bx/memory.h"
#include "visualfx/avalanche.h"
#include "object/splinemodifier.h"
#include "object/boostmodifier.h"

#ifdef SKIP_ASM
extern "C" void* cParentModifier_cParentModifier1(cParentModifier* self, tInstanceRecord* parentInstance, int meshIndex,
                                                  const t4Vector* pos);
#endif

//100%
INCLUDE_ASM("object/parentmodifier", cParentModifier_cParentModifier1);
#ifdef SKIP_ASM
/**
 * Constructs a parent modifier: an offset that follows a mesh of another instance.
 *
 * Builds the position-modifier base from pos (cPositionModifier_cPositionModifier), installs cParentModifier_vtbl and stores ParentInst and
 * Mesh.
 *
 * @param parentInstance  instance record to follow
 * @param meshIndex  mesh of that instance
 * @param pos  offset from it
 */
cParentModifier::cParentModifier(tInstanceRecord* parentInstance, int meshIndex, const t4Vector* pos)
    : cPositionModifier(pos)
{
    ParentInst = parentInstance;
    Mesh = meshIndex;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("object/parentmodifier", cParentModifier_cParentModifier);
#ifdef SKIP_ASM
/**
 * Constructs a parent modifier from a replay frame: the position-modifier part, then Mesh and ParentInst.
 *
 * Runs cPositionModifier_cPositionModifier2 (On Tour cPositionModifier(cBxReplayFrame*)), stores cParentModifier_vtbl, reads 4 bytes into
 * Mesh (+0x90, frame slot 2) and ParentInst (slot 3).
 *
 * @param stream  the replay frame to read from (On Tour cBxReplayFrame* data)
 */
cParentModifier::cParentModifier(cBxReplayFrame* stream) : cPositionModifier(stream)
{
    stream->read((char*)&Mesh, 4);
    ParentInst = (tInstanceRecord*)(void*)stream->readReplayInstance();
}
#endif

//100%
INCLUDE_ASM("object/parentmodifier", cParentModifier_updateRootTransform);
#ifdef SKIP_ASM
extern "C" void cInstanceNode_buildMeshMat(void* model, int bone, t4Matrix* out);

// PORT: PS2-only VU0 inline asm (matrix * vector).
static inline t4Vector vu0MtxApply_357108(t4Matrix* m, t4Vector* v)
{
#if EE_INLINE_ASM
    t4Vector out;
    __asm__(
        ".set push\n"
        ".set noreorder\n"
        "lqc2      $vf8, %1\n"
        "lqc2      $vf4, 0x0(%2)\n"
        "lqc2      $vf5, 0x10(%2)\n"
        "lqc2      $vf6, 0x20(%2)\n"
        "lqc2      $vf7, 0x30(%2)\n"
        "vmulax.xyzw  ACC, $vf4, $vf8x\n"
        "vmadday.xyzw ACC, $vf5, $vf8y\n"
        "vmaddaz.xyzw ACC, $vf6, $vf8z\n"
        "vmaddw.xyzw  $vf12, $vf7, $vf8w\n"
        "sqc2      $vf12, %0\n"
        ".set pop\n"
        : "=m"(out)
        : "m"(*v), "r"(m)
        : "memory");
    return out;
#else
    t4Vector out;
    out.x = m->row[0].x * v->x + m->row[1].x * v->y + m->row[2].x * v->z + m->row[3].x * v->w;
    out.y = m->row[0].y * v->x + m->row[1].y * v->y + m->row[2].y * v->z + m->row[3].y * v->w;
    out.z = m->row[0].z * v->x + m->row[1].z * v->y + m->row[2].z * v->z + m->row[3].z * v->w;
    out.w = m->row[0].w * v->x + m->row[1].w * v->y + m->row[2].w * v->z + m->row[3].w * v->w;
    return out;
#endif /* EE_INLINE_ASM */
}

static inline t4Vector vel_357108(char* vself)
{
    cParentModifier* self = (cParentModifier*)vself;
    return self->Transform.row[3];
}


/**
 * Follows the parent instance: copies the parent mesh's matrix and places the offset in its space.
 *
 * With the parent's node set (+0xC), Transform is the node's mesh matrix for Mesh (slot 29) when its slot 26 is
 * nonzero, else cInstanceNode_buildMeshMat (On Tour cInstanceNode::buildMeshMat) builds it; row 3 becomes that position plus the
 * matrix applied to Offset (the local view's vel_357108 is Transform row 3, +0x80). Clears RootTransformDirty in
 * any case.
 */
void cParentModifier::updateRootTransform()
{
    cInstanceNode* parentNode = (cInstanceNode*)ParentInst->m_pActiveNode;
    if (((char*)parentNode) != 0) {
        if (parentNode->hasAnimMats() != 0) {
            Mat4CopyVolatile(&Transform, (t4Matrix*)parentNode->getAnimMat(Mesh));
        } else {
            cInstanceNode_buildMeshMat(ParentInst, Mesh, ((&Transform)));
        }
        *(&Transform.row[3]) = Vec4Add(vel_357108(((char*)this)), vu0MtxApply_357108(((&Transform)),
                ((&Offset))));
    }
    RootTransformDirty = false;
}
#endif

//100%
INCLUDE_ASM("object/parentmodifier", cParentModifier_updateIntersectInfo);
#ifdef SKIP_ASM
/**
 * Lets the parent instance's node fill an intersection record as if it hit Mesh.
 *
 * Temporarily stores Mesh in the record's mesh index (+0x5C), calls the parent node's slot 42 with it, then
 * restores the index. Does nothing without a parent or its node.
 *
 * @param obj  the intersection record (On Tour tIntersectInfo& intInfo)
 */
void cParentModifier::updateIntersectInfo(tIntersectInfo& obj)
{
    tInstanceRecord* parentInst = ParentInst;
    if (((void*)parentInst) == 0) {
        return;
    }
    cInstanceNode* parentNode = parentInst->m_pActiveNode;
    if (((void*)parentNode) == 0) {
        return;
    }
    int saved = obj.Mesh;
    obj.Mesh = Mesh;
    parentNode->updateIntersectInfo(obj);
    obj.Mesh = saved;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("object/parentmodifier", cParentModifier_writeToReplayFrame);
#ifdef SKIP_ASM
/**
 * Saves a parent modifier to a replay frame: the position-modifier state, Mesh (+0x90) and ParentInst
 * (writeReplayInstance, slot 5).
 *
 * @param stream  the replay frame (On Tour cBxReplayFrame* data)
 */
void cParentModifier::writeToReplayFrame(cBxReplayFrame* stream)
{
    this->cPositionModifier::writeToReplayFrame(stream);
    stream->write((const char*)&Mesh, 4);
    stream->writeReplayInstance((const tInstanceRecord*)ParentInst);
}
#endif
