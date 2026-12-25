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
extern "C" void* __15cParentModifierP15tInstanceRecordiPC8t4Vector(cParentModifier* self, tInstanceRecord* parentInstance, int meshIndex,
                                                  const t4Vector* pos);
#endif

//100%
INCLUDE_ASM("object/parentmodifier", __15cParentModifierP15tInstanceRecordiPC8t4Vector);
#ifdef SKIP_ASM
/**
 * Constructs a parent modifier: an offset that follows a mesh of another instance.
 *
 * Builds the position-modifier base from pos (cPositionModifier::cPositionModifier), installs cParentModifier_vtbl and stores ParentInst and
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
INCLUDE_ASM("object/parentmodifier", __15cParentModifierP14cBxReplayFrame);
#ifdef SKIP_ASM
/**
 * Constructs a parent modifier from a replay frame: the position-modifier part, then Mesh and ParentInst.
 *
 * Runs cPositionModifier::cPositionModifier (On Tour cPositionModifier(cBxReplayFrame*)), stores cParentModifier_vtbl, reads 4 bytes into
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
INCLUDE_ASM("object/parentmodifier", updateRootTransform__15cParentModifier);
#ifdef SKIP_ASM
extern "C" void cInstanceNode_buildMeshMat(void* model, int bone, t4Matrix* out);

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
        Transform.row[3] = vel_357108(((char*)this)) + *((&Transform)) * *((&Offset));
    }
    RootTransformDirty = false;
}
#endif

//100%
INCLUDE_ASM("object/parentmodifier", updateIntersectInfo__15cParentModifierR14tIntersectInfo);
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
INCLUDE_ASM("object/parentmodifier", writeToReplayFrame__15cParentModifierP14cBxReplayFrame);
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
