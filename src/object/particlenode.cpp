#include "common.h"
#include "object/being.h"
#include "object/multisplinemodifier.h"
#include "world/instancerecord.h"
#include "ai/rider.h"
#include "bx/appman.h"
#include "object/objectnode.h"
#include "render/particle.h"
#include "object/modifierblock.h"
#include "object/instancenode.h"
#include "object/physicsmodifier.h"
#include "object/particlenode.h"
#include "replay/bxreplayframe.h"
#include "object/positionmodifier.h"
#include "object/parentmodifier.h"
#include "object/magnetmodifier.h"
#include "object/avasplinemodifier.h"
#include "object/movenode.h"
#include "object/effectmodifier.h"
#include "visualfx/avalanche.h"
#include "object/splinemodifier.h"
#include "object/boostmodifier.h"

#ifdef SKIP_ASM
struct cMoveNode;
#endif
struct tModifierBlock;

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("object/particlenode", __13cParticleNodeiP15tInstanceRecordP13tParticleDataPv);
#ifdef SKIP_ASM
/**
 * Constructs a particle node (node type 13) for an instance that takes over from its old node.
 *
 * Runs the cMoveNode record constructor cMoveNode::cMoveNode, installs cParticleNode_vtbl, takes the old node's modifiers
 * (cMoveNode::transferFromOld) and adds the particle effect (cMoveNode_addParticle).
 *
 * @param bucket  update bucket
 * @param instRecord  instance record
 * @param particle  particle make-data
 * @param oldNode  node the instance had before
 */
cParticleNode::cParticleNode(int bucket, tInstanceRecord* instRecord, tParticleData* particle, void* oldNode)
    : cMoveNode(bucket, ATYPE_PARTICLE, instRecord)
{
    this->transferFromOld((cInstanceNode*)oldNode);
    this->addParticle(particle);
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("object/particlenode", __13cParticleNodeiP14cBxReplayFrame);
#ifdef SKIP_ASM
/**
 * Constructs a particle node: runs the cMoveNode constructor, then stores cParticleNode's vtable at +0xC.
 *
 * On Tour's version takes a bucket and a replay frame; they pass through in their registers to
 * cMoveNode::cMoveNode().
 *
 * @param bucket  update bucket
 * @param stream  the replay frame, passed on to the cMoveNode replay constructor
 */
cParticleNode::cParticleNode(int bucket, cBxReplayFrame* stream) : cMoveNode(bucket, stream)
{
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("object/particlenode", update__13cParticleNode);
#ifdef SKIP_ASM
/**
 * Updates a particle node and deletes it once nothing keeps it alive.
 *
 * After cMoveNode::update(), returns when the modifier block's word at +0x10 is set (probably the head of its
 * effect link list, so an effect is still attached); otherwise calls the virtual destructor with flags 3.
 */
void cParticleNode::update()
{
    cMoveNode::update();
    tModifierBlock* mb = ModifierBlock;
    if (mb != 0 && mb->Effect.Next != 0) {
        return;
    }
    delete this;
}
#endif

//99.29%
INCLUDE_ASM("object/particlenode", writeToReplayFrame__13cParticleNodeP14cBxReplayFrame);
#ifdef SKIP_ASM
/**
 * Writes the particle node to the replay frame using the cMoveNode implementation.
 *
 * @param stream  the replay frame stream
 */
void cParticleNode::writeToReplayFrame(cBxReplayFrame* stream)
{
    cMoveNode::writeToReplayFrame(stream);
}
#endif
