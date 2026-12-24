#include "vtable.h"
#include "common.h"
#include "object/movenode.h"
#include "object/objnode.h"
#include "placementnew.h"
#include "pc_hook.h"
#include "bx/memory.h"
#include "vu0.h"
#include "object/being.h"
#include "object/multisplinemodifier.h"
#include "world/worldrecords.h"
#include "world/instancerecord.h"
#include "ai/rider.h"
#include "world/worldview.h"
#include "bx/appman.h"
#include "object/objectnode.h"
#include "render/particle.h"
#include "object/modifierblock.h"
#include "object/instancenode.h"
#include "object/railmodifier.h"
#include "object/physicsmodifier.h"
#include "object/texflipmodifier.h"
#include "object/uvscrollmodifier.h"
#include "object/transformmodifier.h"
#include "bx/math3d.h"
#include "object/particlenode.h"
#include "replay/bxreplayframe.h"
#include "object/positionmodifier.h"
#include "object/parentmodifier.h"
#include "object/magnetmodifier.h"
#include "object/avasplinemodifier.h"
#include "render/ps2graphicsman.h"
#include "world/world.h"
#include "object/effectmodifier.h"
#include "bx/memnew.h"
#include "util/objectinterface.h"
#include "visualfx/avalanche.h"
#include "object/splinemodifier.h"
#include "object/boostmodifier.h"

//100%
INCLUDE_ASM("object/movenode", cMoveNode_cMoveNode1);
#ifdef SKIP_ASM
/**
 * Constructs a cMoveNode for a placed instance.
 *
 * Runs the cInstanceNode constructor cInstanceNode_cInstanceNode1, installs cMoveNode_vtbl, sets Fade to 1.0, sets the
 * RootTransformDirty bit in Flags and zeroes ModifierBlock, Debounce and TransferHack. Subclass constructors call it as
 * their base with their node type: cFloatingNode (0xE), cParticleNode (0xD), the object node (17).
 *
 * @param bucket  the bucket the node is added to
 * @param type  the node type (tObjNodeType)
 * @param instRecord  the instance record the node belongs to
 */
cMoveNode::cMoveNode(int bucket, tObjNodeType type, tInstanceRecord* instRecord)
    : cInstanceNode(bucket, type, instRecord)
{
    Fade = 1.0f;
    Flags |= 1;
    ModifierBlock = 0;
    Debounce = 0;
    TransferHack = 0;
}
#endif

//100%
INCLUDE_ASM("object/movenode", cMoveNode_cMoveNode);
#ifdef SKIP_ASM
struct cMoveNode;

// PORT: the unit declares cMoveNode_cMoveNode(void*) (1 arg) for its callers; the body reads a1/a2
// (forwarded to cInstanceNode_cInstanceNode), so the 3-arg body is bound by asm label.

/**
 * Recreates a moving world object from a replay frame: the instance-node part, debounce, fade and transfer
 * flag, and its modifiers.
 *
 * A modifier block is created and read back only when the frame says the node had one. Joins the overlap
 * system
 * and marks the node for update.
 *
 * @param bucket  the bucket the node belongs to (On Tour const int bucket)
 * @param stream  the replay frame (On Tour cBxReplayFrame* data)
 */
cMoveNode::cMoveNode(int bucket, cBxReplayFrame* stream) : cInstanceNode(bucket, stream)
{
    int flag;
    ModifierBlock = 0;
    stream->read((char*)&Debounce, 4);
    stream->read((char*)&Fade, 4);
    stream->read((char*)&TransferHack, 4);
    stream->read((char*)&flag, 4);
    if (flag) {
        addModifierBlock();
        ModifierBlock->readFromReplayFrame(stream);
    }
    cMoveNode::setupOverlapSystem();
    Flags |= 1;
}
#endif

//100%
INCLUDE_ASM("object/movenode", _$_9cMoveNode);
#ifdef SKIP_ASM
extern "C" void cMoveNode_restoreOverlapSystem(cMoveNode* self);

/**
 * Destroys a moving node: restores its overlap system (cMoveNode::restoreOverlapSystem) and deletes its modifier block
 * (ModifierBlock) when it has one; the cInstanceNode part does the rest and frees it when asked.
 */
cMoveNode::~cMoveNode()
{
    cMoveNode::restoreOverlapSystem();
    tModifierBlock* block = ModifierBlock;
    if (block != 0) {
        tModifierBlock__tModifierBlock(block, 3);
    }
}
#endif

//100%
INCLUDE_ASM("object/movenode", cMoveNode_shouldRebound);
#ifdef SKIP_ASM
/**
 * Tells whether a rider should rebound off this node, asking its transform modifier when it has one.
 *
 * @return 1 when the node has no modifier block or no transform modifier in it, otherwise the modifier's
 *         shouldRebound() (vtable slot 8)
 */
bool cMoveNode::shouldRebound()
{
    tModifierBlock* block = ModifierBlock;
    if (block == 0) {
        return true;
    }
    cTransformModifier* node = block->RootTransform;
    if (node == 0) {
        return true;
    }
    return node->shouldRebound();
}
#endif

struct tModifierBlock;


//100%
INCLUDE_ASM("object/movenode", cMoveNode_addModifierBlock__FP9cMoveNode);
#ifdef SKIP_ASM
/**
 * Gives the node a new, empty modifier block ("ModifierBlock").
 */
void cMoveNode::addModifierBlock()
{
    void* mem = cMemMan_alloc(40, "ModifierBlock", 0x20000000, 0);
    ModifierBlock = tModifierBlock_tModifierBlock((tModifierBlock*)mem);
}
#endif

//100%
INCLUDE_ASM("object/movenode", cMoveNode_addTransformModifier);
#ifdef SKIP_ASM
/**
 * Makes a transform modifier the node's root transform, replacing (deleting) any earlier one.
 *
 * Leaves the overlap system first (restoreOverlapSystem, slot 49) and rejoins it after (setupOverlapSystem,
 * slot
 * 48), then switches the object's flags from static (0x20) to moving (0x40).
 *
 * @param mod  the transform modifier (On Tour cTransformModifier* modifier)
 */
void cMoveNode::addTransformModifier(cTransformModifier* mod)
{
    restoreOverlapSystem();
    if (((void*)ModifierBlock) == 0) {
        addModifierBlock();
    } else {
        ModifierBlock->remTransformModifier();
    }
    *(void**)ModifierBlock = ((void*)mod);
    setupOverlapSystem();
    unsigned int* instFlags = (unsigned int*)(&Instance->m_iFlags);
    *instFlags = (*instFlags & ~0x20u) | 0x40;
}
#endif

//100%
INCLUDE_ASM("object/movenode", cMoveNode_addUVScrollModifier);
#ifdef SKIP_ASM
/**
 * Gives the node a UV-scroll modifier, replacing any it had.
 *
 * Creates the modifier block when the node has none (cMoveNode_addModifierBlock), else removes the old UV-scroll
 * modifier (tModifierBlock_remUVScrollModifier), then stores @p modifier at block + 0x4.
 *
 * @param modifier  the new modifier (On Tour cUVScrollModifier* modifier)
 */
void cMoveNode::addUVScrollModifier(cUVScrollModifier* modifier)
{
    if (((void*)ModifierBlock) == 0) {
        addModifierBlock();
    } else {
        ModifierBlock->remUVScrollModifier();
    }
    ModifierBlock->UVScroll = (cUVScrollModifier*)((void*)modifier);
}
#endif

//100%
INCLUDE_ASM("object/movenode", cMoveNode_addTexFlipModifier);
#ifdef SKIP_ASM
/**
 * Gives the node a texture-flip modifier, replacing any it had.
 *
 * Creates the modifier block when the node has none, else removes the old one (tModifierBlock_remTexFlipModifier),
 * then stores @p modifier at block + 0x8.
 *
 * @param modifier  the new modifier (On Tour cTexFlipModifier* modifier)
 */
void cMoveNode::addTexFlipModifier(cTexFlipModifier* modifier)
{
    if (((void*)ModifierBlock) == 0) {
        addModifierBlock();
    } else {
        ModifierBlock->remTexFlipModifier();
    }
    ModifierBlock->TexFlip = (cTexFlipModifier*)((void*)modifier);
}
#endif

//100%
INCLUDE_ASM("object/movenode", cMoveNode_addPhysicsModifier);
#ifdef SKIP_ASM
/**
 * Gives the node a physics modifier, replacing any it had.
 *
 * Creates the modifier block when the node has none, else removes the old one (tModifierBlock_remPhysicsModifier),
 * then stores @p modifier at block + 0xC.
 *
 * @param modifier  the new modifier (On Tour cPhysicsModifier* modifier)
 */
void cMoveNode::addPhysicsModifier(cPhysicsModifier* modifier)
{
    if (((void*)ModifierBlock) == 0) {
        addModifierBlock();
    } else {
        ModifierBlock->remPhysicsModifier();
    }
    ModifierBlock->Physics = (cPhysicsModifier*)((void*)modifier);
}
#endif

struct cEffectLink;

//99.74%
INCLUDE_ASM("object/movenode", cMoveNode_addEffectModifier__FP9cMoveNodePv);
#ifdef SKIP_ASM
/**
 * Adds an effect modifier (particles, halo...) to the node's effect list, creating the modifier block if
 * needed.
 *
 * @param effect  the effect modifier (On Tour cEffectModifier* modifier)
 */
void cMoveNode::addEffectModifier(void* effect)
{
    if (((void*)ModifierBlock) == 0) {
        addModifierBlock();
    }
    ModifierBlock->Effect.add((cEffectLink*)effect);
}
#endif

//100%
INCLUDE_ASM("object/movenode", cMoveNode_addRailModifier);
#ifdef SKIP_ASM
/**
 * Adds a rail modifier to the node's rail list, creating the modifier block if needed.
 *
 * @param item  the rail modifier (On Tour cRailModifier* modifier)
 */
void cMoveNode::addRailModifier(cRailModifier* item)
{
    if (((void*)ModifierBlock) == 0) {
        addModifierBlock();
    }
    ModifierBlock->Rail.add(item);
}
#endif

//100%
INCLUDE_ASM("object/movenode", cMoveNode_preUpdateModifierBlock);
#ifdef SKIP_ASM
/**
 * Runs the modifier block's pre-update and marks the node for update when its root transform asks for it.
 */
void cMoveNode::preUpdateModifierBlock()
{
    if (((void*)ModifierBlock) != 0) {
        ModifierBlock->preUpdate();
        if (ModifierBlock->isRootTransformDirty() != 0) {
            Flags |= 1;
        }
    }
}
#endif

//100%
INCLUDE_ASM("object/movenode", cMoveNode_postUpdateModifierBlock);
#ifdef SKIP_ASM
/**
 * Runs tModifierBlock_postUpdate() on the node's modifier block (+0x1C), when it has one.
 */
void cMoveNode::postUpdateModifierBlock()
{
    if (((void*)ModifierBlock) != 0) {
        ModifierBlock->postUpdate();
    }
}
#endif

//100%
INCLUDE_ASM("object/movenode", cMoveNode_onCollide);
#ifdef SKIP_ASM
/**
 * Handles a collision with the node: the root transform reacts first, then the collision is passed on at most
 * every half second.
 *
 * When the root transform's slot-9 test rejects the colliding being, nothing more happens. Otherwise, once
 * the
 * debounce has run out it is re-armed to half a second and cInstanceNode_runCollideScript forwards the collision (probably to
 * the
 * script system, cWScriptMan_TheWScriptMan).
 *
 * @param tc  collision info
 * @param ti  intersection info
 * @param pBeing  the colliding being
 */
void cMoveNode::onCollide(const tCollideInfo* tc, const tIntersectInfo* ti, cBeing* pBeing)
{
    tModifierBlock* modBlock = ModifierBlock;
    if (modBlock != 0) {
        cTransformModifier* obj = modBlock->RootTransform;
        if (obj != 0) {
            obj->collide(tc, ti);
            if (!ModifierBlock->RootTransform->runCollide(cObjectInterface_getAIIndex(pBeing))) {
                return;
            }
        }
    }
    if (Debounce <= 0) {
        Debounce = cAppMan_TheAppMan->TimerHz / 2;
        runCollideScript((int)tc, (int)ti, (int)pBeing);
    }
}
#endif

//100%
INCLUDE_ASM("object/movenode", cMoveNode_setDebounce);
#ifdef SKIP_ASM
/**
 * Sets the node's collision debounce, in seconds, as a count of app timer ticks.
 *
 * @param secs  debounce time in seconds
 */
void cMoveNode::setDebounce(float secs)
{
    Debounce = (int)((float)cAppMan_TheAppMan->TimerHz * secs);
}
#endif

//100%
INCLUDE_ASM("object/movenode", cMoveNode_addFade__FPvT0);
#ifdef SKIP_ASM
/**
 * Sets a move node's fade from add-fade data: Fade (+0x24) = fadeData +0x4.
 *
 * @param vfadeData  add-fade make-data
 * @return the new Fade (left in f0; callers ignore it)
 */
float cMoveNode::addFade(void* vfadeData)
{
    tAddFadeData* fadeData = (tAddFadeData*)vfadeData;
    float fade = fadeData->Fade;
    Fade = fade;
    return fade;
}
#endif

//100%
INCLUDE_ASM("object/movenode", cMoveNode_addDebounce);
#ifdef SKIP_ASM
/**
 * Sets the node's debounce time from a placement record: setDebounce (slot 41) with the record's float at +0x4.
 *
 * @param data  the debounce data (On Tour const tAddDebounceData& data); +0x4 holds the time in seconds
 */
void cMoveNode::addDebounce(const tAddDebounceData& data)
{
    setDebounce(data.Time);
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("object/movenode", cMoveNode_addPosition);
#ifdef SKIP_ASM
extern "C" void* cPositionModifier_cPositionModifier(cPositionModifier* self, const t4Vector* pos);

/**
 * Gives a move node a fixed position offset.
 *
 * Allocates a 144-byte "PositionModifier", builds it from pos (cPositionModifier_cPositionModifier) and installs it with
 * cMoveNode_addTransformModifier.
 *
 * @param pos  offset to apply
 */
void cMoveNode::addPosition(const t4Vector& pos)
{
    addTransformModifier(new ("PositionModifier", 0x20000000, 0) cPositionModifier(&pos));
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("object/movenode", cMoveNode_addPosition1);
#ifdef SKIP_ASM
extern "C" void* cPositionModifier_cPositionModifier1(cPositionModifier* mem, t4Matrix* desc);

/**
 * Gives a move node a fixed transform taken from a matrix.
 *
 * Allocates a 144-byte "PositionModifier", builds it from the matrix (cPositionModifier_cPositionModifier1) and installs it with
 * cMoveNode_addTransformModifier.
 *
 * @param desc  matrix (t4Matrix) to use
 */
void cMoveNode::addPosition1(const t4Matrix& desc)
{
    addTransformModifier(new ("PositionModifier", 0x20000000, 0) cPositionModifier(&desc));
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("object/movenode", cMoveNode_addParent);
#ifdef SKIP_ASM
extern "C" void* cParentModifier_cParentModifier1(cParentModifier* self, tInstanceRecord* parentInstance, int meshIndex,
                                                  const t4Vector* pos);

/**
 * Attaches the node to a parent instance: a new cParentModifier ("ParentModifier", cParentModifier_cParentModifier1) as its transform
 * modifier.
 *
 * @param parentinst  the parent instance (On Tour tInstanceRecord* parentinst)
 * @param mesh  the parent's mesh index (On Tour int mesh)
 * @param pos  the offset from the parent (On Tour const t4Vector& offset)
 */
void cMoveNode::addParent(tInstanceRecord* parentinst, int mesh, const t4Vector& pos)
{
    addTransformModifier(new ("ParentModifier", 0x20000000, 0) cParentModifier(parentinst, mesh, &pos));
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("object/movenode", cMoveNode_addMagnet);
#ifdef SKIP_ASM
extern "C" void* cMagnetModifier_cMagnetModifier(cMagnetModifier* self, tInstanceRecord* owner, const t4Matrix* a2,
                                                 float f0, float f1);

/**
 * Makes the node a magnet: a new cMagnetModifier ("MagnetModifier", cMagnetModifier_cMagnetModifier) on its instance as its transform
 * modifier.
 *
 * @param mat  the magnet's matrix (On Tour const t4Matrix& mat)
 * @param radius  the radius (On Tour radius)
 * @param magnetSpeed  the speed (On Tour speed)
 */
void cMoveNode::addMagnet(const t4Matrix& mat, float radius, float magnetSpeed)
{
    addTransformModifier(new ("MagnetModifier", 0x20000000, 0) cMagnetModifier(Instance, &mat, radius, magnetSpeed));
}
#endif

//100%
INCLUDE_ASM("object/movenode", cMoveNode_addAvaSpline);
#ifdef SKIP_ASM
extern "C" void* cAvaSplineModifier_cAvaSplineModifier(cAvaSplineModifier* self, tInstanceRecord* src);

/**
 * Puts a move node on the avalanche spline, unless the avalanche cookie check failed.
 *
 * When cAvalanche::m_badCookie is 0, allocates a 144-byte "AvaSplineModifier" for Instance
 * (cAvaSplineModifier_cAvaSplineModifier) and installs it with cMoveNode_addTransformModifier. Its caller in
 * seg_1FBE38 passes the instance record as a second argument, which this body never reads.
 */
void cMoveNode::addAvaSpline()
{
    if (cAvalanche::m_badCookie == 0) {
        addTransformModifier(new ("AvaSplineModifier", 0x20000000, 0) cAvaSplineModifier(Instance));
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("object/movenode", cMoveNode_addSpline1);
#ifdef SKIP_ASM
/**
 * Gives the node a spline path: builds a cSplineModifier from the spline data and attaches it.
 *
 * Allocates 0xF0 bytes tagged "SplineModifier", runs cSplineModifier_cSplineModifier1() on them, and passes the
 * result to cMoveNode_addTransformModifier().
 *
 * @param desc  the spline setup data (On Tour const tAddSplineData&)
 */
void cMoveNode::addSpline1(tAddSplineData* desc)
{
    addTransformModifier(new ("SplineModifier", 0x20000000, 0) cSplineModifier(desc));
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("object/movenode", cMoveNode_addSpline);
#ifdef SKIP_ASM
/**
 * Makes a new spline-path modifier ("MultiSplineModifier") the node's root transform.
 *
 * @param desc  the spline description (On Tour const tAddSplineData& sdata)
 */
void cMoveNode::addSpline(const tAddMultiSplineData& desc)
{
    addTransformModifier(new ("MultiSplineModifier", 0x20000000, 0) cMultiSplineModifier(&desc, Instance));
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("object/movenode", cMoveNode_addUVScroll);
#ifdef SKIP_ASM
/**
 * Adds a UV-scroll modifier built from a placement record: a new "UVScrollModifier" on the node.
 *
 * @param udata  the UV-scroll make-data
 */
void cMoveNode::addUVScroll(const tAddUVScrollData& udata)
{
    addUVScrollModifier(new ("UVScrollModifier", 0x20000000, 0) cUVScrollModifier(udata));
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("object/movenode", cMoveNode_addTexFlip);
#ifdef SKIP_ASM
/**
 * Adds a texture-flip modifier built from a placement record: a new "TexFlipModifier" (cTexFlipModifier::cTexFlipModifier, with the node's
 * instance) on the node.
 *
 * @param desc  the texture-flip data (On Tour const tAddTexFlipData& tdata)
 */
void cMoveNode::addTexFlip(void* desc)
{
    addTexFlipModifier(new ("TexFlipModifier", 0x20000000, 0) cTexFlipModifier(desc, Instance));
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("object/movenode", cMoveNode_addBoost);
#ifdef SKIP_ASM
/**
 * Adds a boost modifier built from a placement record: a new "BoostModifier" (cBoostModifier_cBoostModifier, with the node's
 * instance) as the node's physics modifier.
 *
 * @param desc  the boost data (On Tour const tAddBoostData& adata)
 */
void cMoveNode::addBoost(tAddBoostData* desc)
{
    addPhysicsModifier(new ("BoostModifier", 0x20000000, 0) cBoostModifier(desc, Instance));
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("object/movenode", cMoveNode_addParticle);
#ifdef SKIP_ASM
/**
 * Adds a particle-emitter effect ("ParticleModifier") to the node.
 *
 * @param desc  the particle description (On Tour tAddParticleData* pdata)
 */
void cMoveNode::addParticle(tParticleData* desc)
{
    addEffectModifier(new ("ParticleModifier", 0x20000000, 0) cParticleModifier(desc, Instance));
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("object/movenode", cMoveNode_addDynamicParticle);
#ifdef SKIP_ASM
/**
 * Adds a particle effect tied to one of the node's meshes ("DynamicParticleModifier"); a bad mesh index frees
 * the description instead.
 *
 * @param desc  the particle description (On Tour tAddDynamicParticleData* pdata); owned by the call
 * @param index  the mesh index (On Tour mesh)
 * @param offset  emitter offset from the mesh (On Tour const t4Vector&)
 */
void cMoveNode::addDynamicParticle(void* desc, int index, t4Vector* offset)
{
    if (index < 0 || index >= Instance->m_Model->m_iNumMeshes) {
        operator_delete((int*)desc);
        return;
    }
    addEffectModifier(((cDynamicParticleModifier*)cMemMan_alloc(624,
            "DynamicParticleModifier", 0x20000000, 0))->cDynamicParticleModifier1(
                    (tParticleData*)desc, Instance, index, offset));
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("object/movenode", cMoveNode_addRoller);
#ifdef SKIP_ASM
extern "C" void* cRollerModifier_cRollerModifier(void* mem, void* a1, void* a2, void* a3);

/**
 * Makes a new roller modifier ("RollerModifier") the node's root transform.
 *
 * @param rdata  the roller description (On Tour const tAddRollerData&)
 * @param ii  intersection info of the trigger (On Tour const tIntersectInfo*)
 * @param ci  collision info of the trigger (On Tour const tCollideInfo*)
 */
void cMoveNode::addRoller(void* rdata, void* ii, void* ci)
{
    addTransformModifier((cTransformModifier*)cRollerModifier_cRollerModifier(cMemMan_alloc(720, "RollerModifier",
            0x20000000, 0), rdata, ii, ci));
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("object/movenode", cMoveNode_addRail);
#ifdef SKIP_ASM
/**
 * Adds a rail modifier ("RailModifier") for a rail description, unless the node already has a rail with that
 * ID.
 *
 * @param desc  the rail description (On Tour const tAddRailData& rdata); its ID is at +4
 */
void cMoveNode::addRail(tAddRailData* desc)
{
    tModifierBlock* block = ModifierBlock;
    if (block != 0 && block->findRail((int)desc->SplineId) != 0) {
        return;
    }
    addRailModifier((cRailModifier*)cRailModifier_cRailModifier((cRailModifier*)cMemMan_alloc(144, "RailModifier",
            0x20000000, 0),
            desc,
                                      Instance));
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("object/movenode", cMoveNode_addHalo);
#ifdef SKIP_ASM
/**
 * Adds a halo effect ("HaloModifier") to the node.
 *
 * @param desc  the halo description (On Tour const tAddHaloData& hdata)
 */
void cMoveNode::addHalo(const tAddHaloData& desc)
{
    addEffectModifier(new ("HaloModifier", 0x20000000, 0) cHaloModifier((tAddHaloData*)&desc, Instance));
}
#endif

//100%
INCLUDE_ASM("object/movenode", cMoveNode_transferFromOld);
#ifdef SKIP_ASM
extern "C" void cMoveNode_transferEffectModifier(cMoveNode* self, cMoveNode* other);



/**
 * Takes over an old instance node's effects and transform, then deletes the old node.
 *
 * When the old node has effects (slot 16) they move over (cMoveNode_transferEffectModifier). If its transform (slot
 * 24) is this node's own instance matrix (Instance + 0x10) the old node is just deleted; otherwise the matrix is
 * copied, the old node deleted (keeping Instance's word +0x8), the copy applied with cMoveNode_addPosition1, TransferHack
 * set and virtual slot 50 called.
 *
 * @param srcv  the node being replaced (On Tour cInstanceNode* pOldNode); null is ignored
 */
void cMoveNode::transferFromOld(cInstanceNode* srcv)
{
    if (srcv == 0) {
        return;
    }
    if (srcv->isMoveNode()) {
        transferEffectModifier((cMoveNode*)srcv);
    }
    char* transform = (char*)srcv->getRootTransform();
    if (transform == (char*)&Instance->m_fmTransform) {
        delete srcv;
        return;
    }
    t4Matrix copy;
    Mat4CopyVolatile(&copy, transform);
    int keep = Instance->m_iFlags;
    delete srcv;
    Instance->m_iFlags = keep;
    addPosition1(copy);
    TransferHack = 1;
    updateOverlapSystem();
}
#endif

//100%
INCLUDE_ASM("object/movenode", cMoveNode_transferEffectModifier);
#ifdef SKIP_ASM
/**
 * Moves another node's effect links into this node's modifier block, creating the block when needed.
 *
 * Uses tModifierBlock_transferEffectModifier (On Tour tModifierBlock::transferEffectModifier) on the other block's effect link (+0x10).
 *
 * @param other  the node giving up its effects (On Tour oldNode)
 */
void cMoveNode::transferEffectModifier(cMoveNode* other)
{
    if (((void*)other->ModifierBlock) != 0) {
        if (((void*)ModifierBlock) == 0) {
            addModifierBlock();
        }
        ModifierBlock->transferEffectModifier(other->ModifierBlock->Effect);
    }
}
#endif

//100%
INCLUDE_ASM("object/movenode", cMoveNode_getRootTransform);
#ifdef SKIP_ASM
// The root transform modifier's getRootTransform (slot 18); taking the modifier by reference matches the register
// allocation (as a direct call g++ keeps the block pointer in $2, retail $3).
static inline const t4Matrix* rootTransform_6078(cTransformModifier*& m)
{
    return m->getRootTransform();
}
/**
 * Returns the node's world transform: its root transform modifier's (slot 18), or the object's own matrix.
 *
 * @return the transform matrix (On Tour const t4Matrix*)
 */
const t4Matrix* cMoveNode::getRootTransform()
{
    tModifierBlock* modBlock = ModifierBlock;
    cTransformModifier* transformModifier = modBlock ? modBlock->RootTransform : 0;
    if (transformModifier != 0)
        return rootTransform_6078(transformModifier);
    return (const t4Matrix*)&Instance->m_fmTransform;
}
#endif

//100%
INCLUDE_ASM("object/movenode", cMoveNode_getInstAnimMats);
#ifdef SKIP_ASM
// The root transform modifier's getAnimMats (slot 23); taking the modifier by reference matches the target's register
// allocation (see cMoveNode_getRootTransform).
static inline const t4Matrix* animMats_60C0(cTransformModifier*& m, tInstanceRecord* inst)
{
    return m->getAnimMats(inst);
}
/**
 * Returns the animation matrices for an instance: the root transform modifier's (slot 23), else the node's
 * own (slot 27).
 *
 * @param inst  the instance record (On Tour tInstanceRecord*)
 * @return the matrices (On Tour const t4Matrix*), or 0
 */
// Asks the modifier object (slot 23, passing a through), then falls back to the node's own slot 27.
const t4Matrix* cMoveNode::getInstAnimMats(tInstanceRecord* inst)
{
    tModifierBlock* modBlock = ModifierBlock;
    cTransformModifier* transformModifier = modBlock ? modBlock->RootTransform : 0;
    if (transformModifier != 0) {
        const t4Matrix* animMats = animMats_60C0(transformModifier, inst);
        if (animMats != 0) return animMats;
    }
    return getAnimMats();
}
#endif

//100%
INCLUDE_ASM("object/movenode", cMoveNode_getRootTransform1);
#ifdef SKIP_ASM
struct sMnVEntryP_6128 {
    short delta;
    short index;
    const t4Matrix* (*fn)(void*);
};
/**
 * Returns the transform for an instance: the root transform modifier's getRootTransform1 (slot 19) or else its
 * getRootTransform (slot 18), or the object's own matrix.
 *
 * @param inst  the instance, passed on to the modifier's getRootTransform1
 * @return the transform matrix (On Tour const t4Matrix*)
 */
// Returns the modifier object's slot-19 value, else its slot-18 value; without one, the node's object position.
const t4Matrix* cMoveNode::getRootTransform1(tInstanceRecord* inst)
{
    tModifierBlock* modBlock = ModifierBlock;
    cTransformModifier* transformModifier = modBlock ? modBlock->RootTransform : 0;
    if (transformModifier != 0) {
#if RETAIL_VTABLES
        // Slots 19 and 18 by hand, through a reference to the pointer (it matches the target's register allocation).
        cTransformModifier*& o = transformModifier;
        sVEntry<const t4Matrix*(void*, tInstanceRecord*)>* vt =
            (sVEntry<const t4Matrix*(void*, tInstanceRecord*)>*)VPTR_OF(cTransformModifier, o);
        const t4Matrix* transform = vt[19].fn(vthis(o, vt[19]), inst);
        if (transform != 0) return transform;
        sMnVEntryP_6128* vt2 = (sMnVEntryP_6128*)VPTR_OF(cTransformModifier, o);
        return vt2[18].fn(vthis(o, vt2[18]));
#else
        const t4Matrix* transform = transformModifier->getRootTransform1(inst);
        if (transform != 0) return transform;
        return transformModifier->getRootTransform();
#endif /* RETAIL_VTABLES */
    }
    return (const t4Matrix*)&Instance->m_fmTransform;
}
#endif

//100%
INCLUDE_ASM("object/movenode", cMoveNode_update);
#ifdef SKIP_ASM
int cInstanceNode_runOnLoseFocusScript(void* self) __asm__("cInstanceNode_runOnLoseFocusScript__FPv");


/**
 * Updates a moving node for one tick: debounce, losing focus, its modifiers, and expiry once they complete.
 *
 * A node with a focus count that has dropped to 0 loses focus (slot 35) unless its lose-focus script handles
 * it.
 * When the modifier block reports completion the node expires (slot 34 with 1).
 *
 */
void cMoveNode::update()
{
    cMoveNode* self = (cMoveNode*)this;
    if (Debounce > 0) {
        Debounce -= 1;
    }
    if (hasFocusCount() != 0) {
        if (getFocusCount() <= 0 && cInstanceNode_runOnLoseFocusScript(self) == 0) {
            loseFocus();
            return;
        }
    }
    self->preUpdateModifierBlock();
    if (updateNode() != 0) {
        self->postUpdateModifierBlock();
        if (((void*)self->ModifierBlock) != 0 && self->ModifierBlock->isComplete() != 0) {
            self->ModifierBlock->clearComplete();
            expire(true);
        }
    }
}
#endif

//100%
INCLUDE_ASM("object/movenode", cMoveNode_render);
#ifdef SKIP_ASM
struct sMoveQuad;
extern sMoveQuad t4mat_Identity[];



struct sMnSlot_6298 {
    int f0;
    int type;                       // 0x4 (array at 0x20 + 4)
};

struct sMnCam_6298 {
    char pad_0x0[0x20];
    sMnSlot_6298 slots[(0x3F0 - 0x20) / 8];  // 0x20
    struct {
        int kind;
        char pad[0x14];
    } paths[1];                     // 0x3F0
};

struct sMnObj_6298 {
    char pad_0x0[0x8];
    int flags;                      // 0x8
    char pad_0xC[0x50 - 0xC];
    char box[0x10];                 // 0x50
    float pos[3];                   // 0x60
    float scl[3];                   // 0x6C
    char pad_0x78[0x7D - 0x78];
    unsigned char slot;             // 0x7D
    short path;                     // 0x7E
    char pad_0x80[0x94 - 0x80];
    void* light;                    // 0x94
};

struct sMnMod_6298 {
    cTransformModifier* owner;      // 0x0
    void* rot;                      // 0x4
    char* volatile light;           // 0x8
};

struct sMnGfxVt_6298 {
    short delta;
    short index;
    void* fn;
};

typedef int (*MnCullFn_6298)(void*, const t4Vector*, const t4Vector*, const t4Matrix&);



static inline int HasRot_6298(sMnMod_6298* m)
{
    return m != 0 && m->rot != 0;
}

static inline int HasLight_6298(sMnMod_6298* m)
{
    return m != 0 && m->light != 0;
}

static inline void* Mat_6298(void* rot, t4Matrix* m)
{
    void* r;
    if (rot) {
        r = ((cUVScrollModifier*)rot)->getTextureMat(*m);
    } else {
        r = 0;
    }
    return r;
}

static inline void* LmSub_6298(char* vl)
{
    cTexFlipModifier* l = (cTexFlipModifier*)vl;
    return &l->MaterialBlock;
}

static inline void* Lm_6298(char* l)
{
    if (l == 0) {
        return 0;
    }
    return LmSub_6298(l);
}

static inline void* RotOf_6298(cMoveNode* n, t4Matrix* m)
{
    if (HasRot_6298((sMnMod_6298*)n->ModifierBlock)) {
        return Mat_6298(((sMnMod_6298*)n->ModifierBlock)->rot, m);
    }
    return 0;
}

static inline void* LightOf_6298(cMoveNode* n)
{
    if (HasLight_6298((sMnMod_6298*)n->ModifierBlock)) {
        return Lm_6298(((sMnMod_6298*)n->ModifierBlock)->light);
    }
    return ((sMnObj_6298*)n->Instance)->light;
}

static inline bool IsT6_6298(sMnCam_6298* c, int i)
{
    return c->slots[i].type == 6;
}

static inline int Visible_6298(sMnCam_6298* cam, sMnObj_6298* obj)
{
    if (obj->slot == 0xFF) {
        return 1;
    }
    if (IsT6_6298(cam, obj->slot)) {
        return cam->paths[obj->path].kind == 3;
    }
    return 0;
}

/**
 * Draws a moving node's object when it is visible, enabled, not culled, and not hidden by the transfer flag.
 *
 * Culls with its bound box or the object's bounds (GrMan's ClipBoundBox, skipped on GM_CLIPCODE_OUTSIDE), picks
 * animation matrices or the root transform, applies modifier rotation and lighting (flag 0x2000 under a
 * kTransform_AvaSpline modifier), and draws with its fade through GrMan slot 95.
 */
void cMoveNode::render()
{
    sMnCam_6298* cam = (sMnCam_6298*)cWorld_m_pTheWorld->m_pWorldCache;
    sMnObj_6298* obj = ((sMnObj_6298*)Instance);
    if (!Visible_6298(cam, obj)) {
        return;
    }
#ifdef HOST
    if (PC_HOOK_HANDLED(jam_pickup_hidden, this))       // PC: a Jam's own pickups (pc/net/jampickups.cpp)
        return;
    const bool jamFlight = PC_HOOK_HANDLED(jam_pickup_flight, this);
#endif /* HOST */
    int flags = 0;
    cPS2GraphicsMan* gfx = cGraphicsMan_TheGraphicsMan;
    if (((sMnMod_6298*)ModifierBlock)) {
#ifdef HOST
        if (!jamFlight)                         // PC: one in flight to the shown rider: no halo at its home
#endif /* HOST */
        ModifierBlock->render();
        cTransformModifier* modOwner = ModifierBlock->RootTransform;
        if (modOwner) {
            if (modOwner->getTransformType() == cTransformModifier::kTransform_AvaSpline) {
                flags |= 0x2000;
            }
        }
    }
    if (!(((sMnObj_6298*)Instance)->flags & 4)) {
        return;
    }
    if (TransferHack) {
        return;
    }
    bool hasBox = hasBoundBox();
    int res;
    if (hasBox) {
        const tBoundBox* boundBox = getBoundBox();
        PC_HOOK(jam_pickup_box, this, &boundBox);   // PC: a Jam pickup in flight: culled at its flight's place
        res = gfx->ClipBoundBox(boundBox->MinPoint, boundBox->MaxPoint, gfx->GetNetMatrix());
    } else {
#if RETAIL_VTABLES
        sMnGfxVt_6298* vt = (sMnGfxVt_6298*)VPTR_OF(cGraphicsMan, gfx);
        char* thisp = (char*)gfx + vt[93].delta;
        t4Vector objBounds[2];
        objBounds[0].x = ((sMnObj_6298*)Instance)->pos[0];
        objBounds[0].y = ((sMnObj_6298*)Instance)->pos[1];
        objBounds[0].z = ((sMnObj_6298*)Instance)->pos[2];
        objBounds[0].w = 1.0f;
        objBounds[1].x = ((sMnObj_6298*)Instance)->scl[0];
        objBounds[1].y = ((sMnObj_6298*)Instance)->scl[1];
        objBounds[1].z = ((sMnObj_6298*)Instance)->scl[2];
        objBounds[1].w = 1.0f;
        res = ((MnCullFn_6298)vt[93].fn)(thisp, &objBounds[0], &objBounds[1], gfx->GetNetMatrix());
#else
        t4Vector objBounds[2];
        objBounds[0].x = ((sMnObj_6298*)Instance)->pos[0];
        objBounds[0].y = ((sMnObj_6298*)Instance)->pos[1];
        objBounds[0].z = ((sMnObj_6298*)Instance)->pos[2];
        objBounds[0].w = 1.0f;
        objBounds[1].x = ((sMnObj_6298*)Instance)->scl[0];
        objBounds[1].y = ((sMnObj_6298*)Instance)->scl[1];
        objBounds[1].z = ((sMnObj_6298*)Instance)->scl[2];
        objBounds[1].w = 1.0f;
        res = gfx->ClipBoundBox(objBounds[0], objBounds[1], gfx->GetNetMatrix());
#endif /* RETAIL_VTABLES */
    }
    if (res == GM_CLIPCODE_OUTSIDE) {
        return;
    }
    flags |= 0x400;
    if (res) {
        flags |= 0x20;
    }
    if (!hasBox) {
        if (cObjectInterface_isSphereOccluded((t4Vector*)(((sMnObj_6298*)Instance)->box))) {
            return;
        }
    }
    void* rot = 0;
    const t4Matrix* tex;
    const t4Matrix* xf;
    if (hasAnimMats()) {
        tex = getAnimMats();
        xf = (const t4Matrix*)t4mat_Identity;
    } else {
        tex = 0;
        xf = getRootTransform();
    }
    PC_HOOK(jam_pickup_xf, this, &xf);          // PC: a Jam pickup in flight to the shown rider (pc/net/jampickups)
    t4Matrix rm;
    if (HasRot_6298(((sMnMod_6298*)ModifierBlock))) {
        rot = RotOf_6298(this, &rm);
        flags |= 2;
    }
    void* light = HasLight_6298(((sMnMod_6298*)ModifierBlock)) ? LightOf_6298(this) : ((sMnObj_6298*)Instance)->light;
    gfx->RenderModel(Instance, (const tMaterialBlockRecord*)light, *xf, Fade, tex, (const t4Matrix*)rot, flags);
}
#endif

//100%
INCLUDE_ASM("object/movenode", cMoveNode_renderModel);
#ifdef SKIP_ASM
/**
 * Draws the node's model with caller-supplied animation matrices and draw flags.
 *
 * Returns early when the same world-cache visibility test as cMoveNode_render() fails. Otherwise draws through
 * the graphics manager's virtual slot 95 with an identity root transform, the modifier block's texture matrix
 * (adding flag 2) and light override when present, and the node's Fade (+0x24).
 *
 * @param tex    the animation matrices to draw with (On Tour renderModel's animMats)
 * @param flags  draw flags passed on to the graphics manager
 */
// Draws the node with a caller-supplied texture and flags (visibility, rotation and light as in cMoveNode_render).
void cMoveNode::renderModel(const t4Matrix* tex, int flags)
{
    sMnCam_6298* cam = (sMnCam_6298*)cWorld_m_pTheWorld->m_pWorldCache;
    sMnObj_6298* obj = ((sMnObj_6298*)Instance);
    if (!Visible_6298(cam, obj)) {
        return;
    }
    void* rot = 0;
    cPS2GraphicsMan* gfx = cGraphicsMan_TheGraphicsMan;
    t4Matrix rm;
    if (HasRot_6298(((sMnMod_6298*)ModifierBlock))) {
        rot = RotOf_6298(this, &rm);
        flags |= 2;
    }
    void* light = HasLight_6298(((sMnMod_6298*)ModifierBlock)) ? LightOf_6298(this) : ((sMnObj_6298*)Instance)->light;
    gfx->RenderModel((const tInstanceRecord*)((sMnObj_6298*)Instance), (const tMaterialBlockRecord*)light,
            *(const t4Matrix*)t4mat_Identity, Fade, tex, (const t4Matrix*)rot, flags);
}
#endif

//100%
INCLUDE_ASM("object/movenode", cMoveNode_setupOverlapSystem);
#ifdef SKIP_ASM
// PORT: these take the box / radius as a second argument; the symbols are mangled with one parameter.


/**
 * Copies the instance's bounding box and radius into the node's modifier block.
 *
 * Does nothing unless the node has a modifier block that holds a transform modifier. The box and radius come
 * from cInstanceNode_getBoundBoxInfo().
 *
 * @param self_  the move node
 */
// Copies the instance's bounding box and radius into its modifier block, when it has one with data.
void cMoveNode::setupOverlapSystem()
{
    int* mb = (int*)ModifierBlock;
    int n = mb != 0;
    if (n)
        n = *mb;
    else
        n = 0;
    if (n) {
        tBoundBox box;
        float radius;
        getBoundBoxInfo(box, radius);
        ModifierBlock->setBoundBox(box);
        ModifierBlock->setRadius(radius);
    }
}
#endif

//100%
INCLUDE_ASM("object/movenode", cMoveNode_restoreOverlapSystem);
#ifdef SKIP_ASM
#include "common.h"
#include "replay/bxreplayframe.h"


extern "C" void nash_Nash_movenode_67E0(void* mgr, int a, void* obj, tBoundBox* box, tBoundBox* old) __asm__("nash_Nash_movenode");

/**
 * Puts the node back in the overlap system with the object's own bound box, moving it from the old box.
 *
 * @param vself  the node
 */
// Sets the modifier block's bound box from the node's own extents (self->18 + 0x60) and re-files it.
void cMoveNode::restoreOverlapSystem()
{
    char** modBlock = (char**)ModifierBlock;
    char* blk = modBlock ? *modBlock : 0;
    // Binding a reference to the object matches the target register allocation (see cMoveNode_getRootTransform).
    char*& transformModifier = blk;
    if (transformModifier == 0)
        return;
    tBoundBox box;
    tBoundBox old = *ModifierBlock->getBoundBox();
    tInstanceRecord* n = Instance;
    t4Vector corner;
    corner.x = n->m_fvMin.m[0];
    corner.y = n->m_fvMin.m[1];
    corner.z = n->m_fvMin.m[2];
    corner.w = 1.0f;
    box.MinPoint = corner;
    corner.x = n->m_fvMax.m[0];
    corner.y = n->m_fvMax.m[1];
    corner.z = n->m_fvMax.m[2];
    box.MaxPoint = corner;
    ModifierBlock->setBoundBox(box);
    void* obj = Instance;
    nash_Nash_movenode_67E0(cObjectInterface_getNash(), 0, obj, &box, &old);
}
#endif

//100%
INCLUDE_ASM("object/movenode", cMoveNode_updateOverlapSystem);
#ifdef SKIP_ASM
extern "C" void nash_Nash_movenode(void* mgr, int a, void* obj, tBoundBox* box, tBoundBox* old);

// World position: translation row of the node's transform (getRootTransform, virtual slot 24).
static inline t4Vector pos_68B0(cMoveNode* node)
{
    return node->getRootTransform()->row[3];
}

// The root transform modifier's updateOverlapSystem (slot 24), the modifier taken by reference (see
// cMoveNode_getRootTransform).
static inline void updateOverlap_68B0(cTransformModifier*& m)
{
    m->updateOverlapSystem();
}

/**
 * Refits the node's overlap box around its position with the root transform's radius and re-files it in the
 * overlap system.
 */
// Refits the modifier block's bound box around the node's position (radius from the block) and re-files it.
void cMoveNode::updateOverlapSystem()
{
    tModifierBlock* modBlock = ModifierBlock;
    cTransformModifier* transformModifier = modBlock ? modBlock->RootTransform : 0;
    if (transformModifier == 0)
        return;
    tBoundBox box;
    tBoundBox old = *ModifierBlock->getBoundBox();
    float radius = ModifierBlock->getRadius();
    t4Vector rv;
    rv.w = 0.0f;
    rv.x = radius;
    rv.y = radius;
    rv.z = radius;
    t4Vector corner;
    Vec4SubOutCopy(corner, pos_68B0(this), rv);
    box.MinPoint = corner;
    Vec4AddOutCopy(corner, pos_68B0(this), rv);
    box.MaxPoint = corner;
    ModifierBlock->setBoundBox(box);
    void* obj = Instance;
    nash_Nash_movenode(cObjectInterface_getNash(), 0, obj, &box, &old);
    updateOverlap_68B0(transformModifier);
}
#endif

//100%
INCLUDE_ASM("object/movenode", cMoveNode_hasBoundBox);
#ifdef SKIP_ASM
/**
 * Tells whether the node's modifier block provides a bounding box.
 *
 * @return true when the node has a modifier block whose tModifierBlock_getBoundBox() is non-null
 */
bool cMoveNode::hasBoundBox()
{
    if (((void*)ModifierBlock) != 0) {
        return ModifierBlock->getBoundBox() != 0;
    }
    return false;
}
#endif

//100%
INCLUDE_ASM("object/movenode", cMoveNode_getBoundBox);
#ifdef SKIP_ASM
/**
 * Returns the bounding box of the node's modifier block.
 *
 * @return tModifierBlock_getBoundBox() of the block at +0x1C, or 0 when the node has no modifier block
 */
const tBoundBox* cMoveNode::getBoundBox() const
{
    if (((void*)ModifierBlock) != 0) {
        return ModifierBlock->getBoundBox();
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("object/movenode", cMoveNode_hasIntersect);
#ifdef SKIP_ASM
/**
 * Tells whether the node can be intersected, asking its transform modifier.
 *
 * @return 0 without a modifier block or transform modifier, otherwise the modifier's hasIntersect() (vtable
 *         slot 20)
 */
bool cMoveNode::hasIntersect() const
{
    tModifierBlock* block = ModifierBlock;
    if (block == 0) {
        return false;
    }
    cTransformModifier* node = block->RootTransform;
    if (node == 0) {
        return false;
    }
    return node->hasIntersect();
}
#endif

//100%
INCLUDE_ASM("object/movenode", cMoveNode_intersect);
#ifdef SKIP_ASM
/**
 * Intersects against the node's root transform modifier (slot 21), if it has one.
 *
 * @param w  the intersection query
 * @param intInfo  receives the hits
 * @param num  maximum number of hits
 * @param flags  intersection flags
 * @return the number of hits, or 0 without a root transform
 */
int cMoveNode::intersect(cWorldIntersectType& w, tIntersectInfo* intInfo, int num, int flags)
{
    tModifierBlock* block = ModifierBlock;
    if (block == 0) {
        return 0;
    }
    cTransformModifier* node = block->RootTransform;
    if (node == 0) {
        return 0;
    }
    return node->intersect(w, intInfo, num, flags);
}
#endif

//100%
INCLUDE_ASM("object/movenode", cMoveNode_applyForce);
#ifdef SKIP_ASM
/**
 * Passes a force to the node's modifier block (tModifierBlock::applyForce), when it has one.
 *
 * @param intInfo  the intersect info, passed through
 * @param force    the force vector, passed through
 */
void cMoveNode::applyForce(const tIntersectInfo& intInfo, const t4Vector& force)
{
    if (ModifierBlock != 0) {
        ModifierBlock->applyForce(intInfo, force);
    }
}
#endif

//100%
INCLUDE_ASM("object/movenode", cMoveNode_updateIntersectInfo);
#ifdef SKIP_ASM
/**
 * Lets the node's modifier block fill in intersect info through tModifierBlock_updateIntersectInfo().
 *
 * Does nothing without a modifier block.
 *
 * @param intInfo  the intersect info to fill in
 */
void cMoveNode::updateIntersectInfo(tIntersectInfo& intInfo)
{
    if (((void*)ModifierBlock) != 0) {
        ModifierBlock->updateIntersectInfo(intInfo);
    }
}
#endif

//100%
INCLUDE_ASM("object/movenode", cMoveNode_signal);
#ifdef SKIP_ASM
/**
 * Passes a signal to the node's modifier block (tModifierBlock_signal, On Tour tModifierBlock::signal), when it has
 * one.
 *
 * @param id  the signal number
 * @param value  the signal's argument
 */
void cMoveNode::signal(int id, float value)
{
    if (((void*)ModifierBlock) != 0) {
        ModifierBlock->signal(id, value);
    }
}
#endif

//100%
INCLUDE_ASM("object/movenode", cMoveNode_writeToReplayFrame);
#ifdef SKIP_ASM
/**
 * Writes a moving node to a replay frame: the instance-node part, debounce, fade, transfer flag and its
 * modifiers.
 *
 * @param stream  the replay frame (On Tour cBxReplayFrame* data)
 */
void cMoveNode::writeToReplayFrame(cBxReplayFrame* stream)
{
    cInstanceNode::writeToReplayFrame(stream);
    stream->write((const char*)&Debounce, 4);
    stream->write((const char*)&Fade, 4);
    stream->write((const char*)&TransferHack, 4);
    int flag = ModifierBlock != 0;
    stream->write((const char*)&flag, 4);
    tModifierBlock* block = ModifierBlock;
    if (block != 0) {
        block->writeToReplayFrame(stream);
    }
}
#endif

//100%
INCLUDE_ASM("object/movenode", cMoveNode_hasFocusCount);
#ifdef SKIP_ASM
/**
 * Tells whether the node keeps a focus count, which only a kTransform_MultiSpline root transform modifier does.
 *
 * @return true when it does
 */
bool cMoveNode::hasFocusCount() const
{
    if (ModifierBlock != 0) {
        cTransformModifier* transformModifier = ModifierBlock->RootTransform;
        if (transformModifier != 0
            && transformModifier->getTransformType() == cTransformModifier::kTransform_MultiSpline)
            return true;
    }
    return false;
}
#endif

//100%
INCLUDE_ASM("object/movenode", cMoveNode_incFocusCount);
#ifdef SKIP_ASM
// PORT: cMultiSplineModifier_incFocusCount takes one argument, but this caller passes a second ($5 = a1);
// the original declaration it was compiled against must have had two parameters.
int cMultiSplineModifier_incFocusCount_2(void* self, void* a1) __asm__("cMultiSplineModifier_incFocusCount__FPv");

/**
 * Increments the focus count of a kTransform_MultiSpline root transform modifier.
 *
 * @param pInst  the instance gaining focus (unused by the counter)
 * @return the new count, or 0 when the node keeps no focus count
 */
int cMoveNode::incFocusCount(tInstanceRecord* pInst)
{
    tModifierBlock* block = ModifierBlock;
    if (block != 0) {
        cTransformModifier* node = block->RootTransform;
        if (node != 0) {
            if (node->getTransformType() == cTransformModifier::kTransform_MultiSpline) {
                return cMultiSplineModifier_incFocusCount_2(*(void**)ModifierBlock, pInst);
            }
        }
        return 0;
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("object/movenode", cMoveNode_decFocusCount);
#ifdef SKIP_ASM
// PORT: cMultiSplineModifier_decFocusCount takes one argument, but this caller passes a second ($5 = a1);
// the original declaration it was compiled against must have had two parameters.
int cMultiSplineModifier_decFocusCount_2(void* self, void* a1) __asm__("cMultiSplineModifier_decFocusCount__FPv");

/**
 * Decrements the focus count of a kTransform_MultiSpline root transform modifier.
 *
 * @param pInst  the instance losing focus (unused by the counter)
 * @return the new count, or 0 when the node keeps no focus count
 */
int cMoveNode::decFocusCount(tInstanceRecord* pInst)
{
    tModifierBlock* block = ModifierBlock;
    if (block != 0) {
        cTransformModifier* node = block->RootTransform;
        if (node != 0) {
            if (node->getTransformType() == cTransformModifier::kTransform_MultiSpline) {
                return cMultiSplineModifier_decFocusCount_2(*(void**)ModifierBlock, pInst);
            }
        }
        return 0;
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("object/movenode", cMoveNode_getFocusCount);
#ifdef SKIP_ASM
/**
 * Returns the focus count of a node driven by a multi-spline modifier.
 *
 * Only a transform modifier whose getTransformType() (slot 26) is kTransform_MultiSpline, cMultiSplineModifier, has
 * one: its FocusCount (+0x34).
 *
 * @return the modifier's count, or 0 when there is no modifier block, no modifier or another modifier type
 */
int cMoveNode::getFocusCount() const
{
    tModifierBlock* block = ModifierBlock;
    if (block == 0) {
        return 0;
    }
    cTransformModifier* node = block->RootTransform;
    if (node == 0) {
        return 0;
    }
    if (node->getTransformType() != cTransformModifier::kTransform_MultiSpline) {
        return 0;
    }
    return ((cMultiSplineModifier*)ModifierBlock->RootTransform)->FocusCount;
}
#endif
