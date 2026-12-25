#include "vtable.h"
#include "common.h"
#include "object/railmodifier.h"
#include "object/effectmodifier.h"
#include "bx/math3d.h"
#include "object/movenode.h"
#include "replay/frameptr.h"
#include "object/skybox.h"
#include "object/flexbridgenode.h"
#include "object/physicsmodifier.h"
#include "object/effectlink.h"
#include "object/modifierblock.h"
#include "replay/bxreplayframe.h"
#include "object/transformmodifier.h"
#include "placementnew.h"
#include "object/rollermodifier.h"
#include "object/texflipmodifier.h"
#include "object/uvscrollmodifier.h"
#include "bx/memnew.h"
#include "bx/memory.h"
#include "object/raillink.h"
#include "visualfx/visualeffectsman.h"
#include "object/splinemodifier.h"
#include "object/multisplinemodifier.h"
#include "object/parentmodifier.h"
#include "object/positionmodifier.h"
#include "object/magnetmodifier.h"
#include "object/avasplinemodifier.h"
#include "object/boostmodifier.h"

//100%
INCLUDE_ASM("object/modifierblock", tModifierBlock_tModifierBlock__FP14tModifierBlock);
#ifdef SKIP_ASM
#if RETAIL_VTABLES
/**
 * Constructs an empty modifier block.
 *
 * Clears RootTransform, UVScroll, TexFlip and Physics and the heads of the Effect and Rail lists, and stores the
 * cEffectLink and cRailLink vtables in those two heads.
 *
 * @return @p self
 */
tModifierBlock* tModifierBlock_tModifierBlock(tModifierBlock* self)
{
    VPTR_OF(cEffectLink, &self->Effect) = cEffectLink_vtbl;
    VPTR_OF(cRailLink, &self->Rail) = cRailLink_vtbl;
    self->Effect.Next = 0;
    self->Effect.Prev = 0;
    self->Rail.Next = 0;
    self->Rail.Prev = 0;
    self->RootTransform = 0;
    self->UVScroll = 0;
    self->TexFlip = 0;
    self->Physics = 0;
    return self;
}
#else
/**
 * Constructs an empty modifier block: no root transform, UV scroll, texture flip or physics modifier, and empty
 * effect and rail lists (the Effect head's constructor clears its links; the Rail head's are cleared here).
 */
tModifierBlock::tModifierBlock()
{
    Rail.Next = 0;
    Rail.Prev = 0;
    RootTransform = 0;
    UVScroll = 0;
    TexFlip = 0;
    Physics = 0;
}
#endif /* RETAIL_VTABLES */
#endif
#if !RETAIL_VTABLES
/**
 * Host build: retail's constructor under its C name, for the C caller (cMoveNode's modifier block).
 *
 * @param self  the memory to build the block in
 * @return the block (@p self)
 */
tModifierBlock* tModifierBlock_tModifierBlock(tModifierBlock* self)
{
    return new (self) tModifierBlock;
}
#endif /* !RETAIL_VTABLES */

//100%
INCLUDE_ASM("object/modifierblock", tModifierBlock__tModifierBlock);
#ifdef SKIP_ASM
extern "C" void remTransformModifier__14tModifierBlock(tModifierBlock* self);
extern "C" void remUVScrollModifier__14tModifierBlock(tModifierBlock* self);
extern "C" void remTexFlipModifier__14tModifierBlock(tModifierBlock* self);
extern "C" void remPhysicsModifier__14tModifierBlock(tModifierBlock* self);
extern "C" void remEffectModifier__14tModifierBlock(tModifierBlock* self);
extern "C" void tModifierBlock_remRailModifier(tModifierBlock* self, unsigned int mask);

#if RETAIL_VTABLES
/**
 * Destroys a modifier block and everything it owns.
 *
 * Deletes the node, frees the two buffers at offsets 4 and 8, deletes the object at offset 0xC, every effect
 * link and every rail link (tModifierBlock_remRailModifier with id ~0), then tears down the two list heads.
 *
 * @param flags  g++ destructor flags; bit 0 set frees the object's memory
 */
extern "C" void tModifierBlock__tModifierBlock(tModifierBlock* self, int flags)
{
    self->remTransformModifier();
    self->remUVScrollModifier();
    self->remTexFlipModifier();
    self->remPhysicsModifier();
    self->remEffectModifier();
    self->remRailModifier(0xFFFFFFFF);
    VPTR_OF(cRailLink, &self->Rail) = cRailLink_vtbl;
    self->Rail.unlink();
    VPTR_OF(cEffectLink, &self->Effect) = cEffectLink_vtbl;
    self->Effect.unlink();
    if (flags & 1) {
        operator_delete((int*)self);
    }
}
#else
/**
 * Destroys a modifier block and everything it owns: the root transform, UV scroll, texture flip and physics
 * modifiers, every effect link and every rail link (remRailModifier with every id bit set). The Rail and Effect
 * list heads then unlink themselves in their destructors.
 */
tModifierBlock::~tModifierBlock()
{
    remTransformModifier();
    remUVScrollModifier();
    remTexFlipModifier();
    remPhysicsModifier();
    remEffectModifier();
    remRailModifier(0xFFFFFFFF);
}
#endif /* RETAIL_VTABLES */
#endif
#if !RETAIL_VTABLES
/**
 * Host build: retail's destructor under g++ 2.95's name, with its delete flag, for the C caller (cMoveNode's
 * destructor).
 *
 * @param flags  g++ destructor flags; bit 0 frees the object
 */
extern "C" void tModifierBlock__tModifierBlock(tModifierBlock* self, int flags)
{
    self->tModifierBlock::~tModifierBlock();
    if (flags & 1) {
        operator_delete((int*)self);
    }
}
#endif /* !RETAIL_VTABLES */

//100%
INCLUDE_ASM("object/modifierblock", getBoundBox__C14tModifierBlock);
#ifdef SKIP_ASM
/**
 * Returns the bounding box of the modifier block's node.
 *
 * Calls slot 12 of the node at offset 0.
 *
 * @return the node's result, or 0 when the block has no node
 */
const tBoundBox* tModifierBlock::getBoundBox() const
{
    cTransformModifier* node = RootTransform;
    if (node != 0) {
        return node->getBoundBox();
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("object/modifierblock", setBoundBox__14tModifierBlockRC9tBoundBox);
#ifdef SKIP_ASM
// PORT: the symbol's mangling says one parameter, but the body passes $5 through
// to the virtual call untouched, so the real function takes a second argument.

/**
 * Passes a bounding box to the modifier block's node.
 *
 * Calls slot 13 of the node with @p box; does nothing when the block has no node.
 *
 * @param box  the bounding box, passed through unchanged
 */
void tModifierBlock::setBoundBox(const tBoundBox& box)
{
    cTransformModifier* node = RootTransform;
    if (node != 0) {
        node->setBoundBox(box);
    }
}
#endif

//100%
INCLUDE_ASM("object/modifierblock", getRadius__C14tModifierBlock);
#ifdef SKIP_ASM
/**
 * Returns the block's bounding radius from its transform modifier (slot 14), or 0 without one.
 *
 * @return the radius (0.0 when the block has no transform modifier)
 */
float tModifierBlock::getRadius() const
{
    cTransformModifier* node = RootTransform;
    if (node != 0) {
        return node->getRadius();
    }
    return 0.0f;
}
#endif

//100%
INCLUDE_ASM("object/modifierblock", setRadius__14tModifierBlockf);
#ifdef SKIP_ASM
/**
 * Passes a radius to the modifier block's root transform modifier through its virtual setRadius (slot 15).
 *
 * Does nothing without a root transform modifier (+0x0, On Tour RootTransform). The radius (On Tour's float
 * argument) travels in $f12 untouched; the mangled name declares no float parameter.
 *
 * @param radius  the new radius
 */
void tModifierBlock::setRadius(float radius)
{
    cTransformModifier* node = RootTransform;
    if (node != 0) {
        node->setRadius(radius);
    }
}
#endif

//100%
INCLUDE_ASM("object/modifierblock", preUpdate__14tModifierBlock);
#ifdef SKIP_ASM
/**
 * Updates every modifier in the block before the instance moves, dropping a physics modifier that has gone
 * inactive.
 *
 * Runs RootTransform's update (slot 2), cUVScrollModifier::update and cTexFlipModifier::update, then Physics' update
 * (slot 2); when Physics' isActive (slot 4) is 0 afterwards it is removed (tModifierBlock::remPhysicsModifier).
 */
void tModifierBlock::preUpdate()
{
    cTransformModifier* node = RootTransform;
    if (node != 0) {
        node->update();
    }
    if (UVScroll != 0) {
        UVScroll->update();
    }
    if (TexFlip != 0) {
        TexFlip->update();
    }
    cPhysicsModifier* physicsModifier = Physics;
    if (physicsModifier != 0) {
        physicsModifier->update();
        physicsModifier = Physics;
        if (physicsModifier->isActive() == 0) {
            remPhysicsModifier();
        }
    }
}
#endif

//100%
INCLUDE_ASM("object/modifierblock", postUpdate__14tModifierBlock);
#ifdef SKIP_ASM
/**
 * Runs a modifier block's post-update pass: updates its effects and rails, then its root transform modifier.
 *
 * Calls update (slot 5) on every effect link (Effect, +0x10), update (slot 3) on every rail modifier (Rail,
 * +0x1C) and postUpdate (slot 4) on the root transform modifier (+0x0) when there is one. Each link's next
 * pointer is read before its call.
 */
void tModifierBlock::postUpdate()
{
    void* head = Effect.Next;  // one local for both list heads (the effect list, then the rail list)
    if (head != 0) {
        cEffectModifier* link = (cEffectModifier*)head;
        do {
            cEffectModifier* next = (cEffectModifier*)link->Next;
            link->update();
            link = next;
        } while (link != 0);
    }
    head = Rail.Next;
    if (head != 0) {
        cRailModifier* link = (cRailModifier*)head;
        do {
            cRailModifier* next = (cRailModifier*)link->Next;
            link->update();
            link = next;
        } while (link != 0);
    }
    cTransformModifier* node = RootTransform;
    if (node != 0) {
        node->postUpdate();
    }
}
#endif

//100%
INCLUDE_ASM("object/modifierblock", render__14tModifierBlock);
#ifdef SKIP_ASM
/**
 * Renders a modifier block: slot 6 of each effect link in the list at +0x10, then slot 11 of the transform modifier.
 */
void tModifierBlock::render()
{
    if (Effect.Next != 0) {
        cEffectModifier* effect = (cEffectModifier*)Effect.Next;
        cEffectModifier* next;
        do {
            next = (cEffectModifier*)effect->Next;
            effect->render();
            effect = next;
        } while (effect != 0);
    }
    cTransformModifier* node = RootTransform;
    if (node != 0) {
        node->render();
    }
}
#endif

//100%
INCLUDE_ASM("object/modifierblock", isRootTransformDirty__C14tModifierBlock);
#ifdef SKIP_ASM
/**
 * Tells whether the block's transform modifier reports a changed transform (slot 17).
 *
 * @return true when there is a transform modifier and it is dirty
 */
bool tModifierBlock::isRootTransformDirty() const
{
    cTransformModifier* node = RootTransform;
    if (node != 0) {
        if (node->isRootTransformDirty() != 0) {
            return true;
        }
    }
    return false;
}
#endif

//100%
INCLUDE_ASM("object/modifierblock", updateRootTransform__14tModifierBlock);
#ifdef SKIP_ASM
/**
 * Updates the block's root transform: slot 3 of its transform modifier (+0x0), when it has one.
 */
void tModifierBlock::updateRootTransform()
{
    cTransformModifier* node = RootTransform;
    if (node != 0) {
        node->updateRootTransform();
    }
}
#endif

//100%
INCLUDE_ASM("object/modifierblock", isComplete__14tModifierBlock);
#ifdef SKIP_ASM
/**
 * Asks the modifier block's node whether it is complete.
 *
 * Calls slot 6 of the node at offset 0.
 *
 * @return the node's answer, or 0 when the block has no node
 */
int tModifierBlock::isComplete()
{
    cTransformModifier* node = RootTransform;
    if (node != 0) {
        return node->isComplete();
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("object/modifierblock", clearComplete__14tModifierBlock);
#ifdef SKIP_ASM
/**
 * Clears the modifier block node's complete state.
 *
 * Calls slot 7 of the node at offset 0; does nothing when the block has no node.
 */
void tModifierBlock::clearComplete()
{
    cTransformModifier* node = RootTransform;
    if (node != 0) {
        node->clearComplete();
    }
}
#endif

//100%
INCLUDE_ASM("object/modifierblock", signal__14tModifierBlockif);
#ifdef SKIP_ASM
/**
 * Passes a script signal to every modifier in the block and to each linked effect.
 *
 * Sends (@p id, @p value) to RootTransform (slot 5), the UV-scroll and tex-flip modifiers, Physics (slot 3) and every
 * node of the effect link list (+0x10, slot 7).
 *
 * @param id  the signal id (On Tour signal)
 * @param value  the signal's argument value (On Tour arg)
 */
void tModifierBlock::signal(int id, float value)
{
    cTransformModifier* node = RootTransform;
    if (node != 0) {
        node->signal(id, value);
    }
    if (UVScroll != 0) {
        UVScroll->signal(id, value);
    }
    if (TexFlip != 0) {
        TexFlip->signal(id, value);
    }
    cPhysicsModifier* physicsModifier = Physics;
    if (physicsModifier != 0) {
        physicsModifier->signal(id, value);
    }
    cEffectLink* firstEffect = Effect.Next;
    if (firstEffect != 0) {
        cEffectModifier* effect = (cEffectModifier*)firstEffect;
        do {
            cEffectModifier* next = (cEffectModifier*)effect->Next;
            effect->signal(id, value);
            effect = next;
        } while (effect != 0);
    }
}
#endif

//100%
INCLUDE_ASM("object/modifierblock", applyForce__14tModifierBlockRC14tIntersectInfoRC8t4Vector);
#ifdef SKIP_ASM
/**
 * Passes a force on to the move node that owns the modifier block's root transform modifier.
 *
 * Asks the root transform modifier (+0x0) for its parent (getParent, slot 25) and calls that node's
 * applyForce (slot 43); does nothing without either.
 *
 * @param intInfo  the intersect info, passed through
 * @param force    the force vector, passed through
 */
void tModifierBlock::applyForce(const tIntersectInfo& intInfo, const t4Vector& force)
{
    cTransformModifier* node = RootTransform;
    cMoveNode* obj;
    if (node != 0) {
        obj = node->getParent();
    } else {
        obj = 0;
    }
    if (((void*)obj) != 0) {
        obj->applyForce(intInfo, force);
    }
}
#endif

//100%
INCLUDE_ASM("object/modifierblock", updateIntersectInfo__14tModifierBlockR14tIntersectInfo);
#ifdef SKIP_ASM
/**
 * Lets the modifier block's root transform modifier add its motion to an intersect info.
 *
 * Calls the modifier's virtual updateIntersectInfo (slot 22); does nothing when the block has no root
 * transform modifier.
 *
 * @param intInfo  the intersect info to update (On Tour tIntersectInfo&)
 */
void tModifierBlock::updateIntersectInfo(tIntersectInfo& intInfo)
{
    cTransformModifier* node = RootTransform;
    if (node != 0) {
        node->updateIntersectInfo(intInfo);
    }
}
#endif

//100%
INCLUDE_ASM("object/modifierblock", remTransformModifier__14tModifierBlock);
#ifdef SKIP_ASM
/**
 * Deletes the block's transform modifier through its destructor virtual (slot 1, flags 3) and clears the slot.
 */
void tModifierBlock::remTransformModifier()
{
    cTransformModifier* node = RootTransform;
    if (node != 0) {
        delete node;
        RootTransform = 0;
    }
}
#endif

//100%
INCLUDE_ASM("object/modifierblock", remUVScrollModifier__14tModifierBlock);
#ifdef SKIP_ASM
/**
 * Frees the block's UV-scroll modifier (operator_delete only, no destructor runs) and clears the slot.
 */
void tModifierBlock::remUVScrollModifier()
{
    if (UVScroll != 0) {
        operator_delete((int*)UVScroll);
        UVScroll = 0;
    }
}
#endif

//100%
INCLUDE_ASM("object/modifierblock", remTexFlipModifier__14tModifierBlock);
#ifdef SKIP_ASM
/**
 * Frees the block's tex-flip modifier (operator_delete only, no destructor runs) and clears the slot.
 */
void tModifierBlock::remTexFlipModifier()
{
    if (TexFlip != 0) {
        operator_delete((int*)TexFlip);
        TexFlip = 0;
    }
}
#endif

//100%
INCLUDE_ASM("object/modifierblock", remPhysicsModifier__14tModifierBlock);
#ifdef SKIP_ASM
/**
 * Deletes the block's physics modifier through its destructor virtual (vtable at +0x4, slot 1, flags 3) and clears
 * the slot.
 */
void tModifierBlock::remPhysicsModifier()
{
    cPhysicsModifier* obj = Physics;
    if (obj != 0) {
        delete obj;
        Physics = 0;
    }
}
#endif

//100%
INCLUDE_ASM("object/modifierblock", remEffectModifier__14tModifierBlock);
#ifdef SKIP_ASM
/**
 * Removes and deletes all of a modifier block's effect modifiers.
 *
 * Walks the Effect list (head at +0x10), reading each link's next first, and deletes each one through virtual slot 1
 * (the destructor, flags 3); each destructor unlinks itself (On Tour asserts the list is empty afterwards).
 */
void tModifierBlock::remEffectModifier()
{
    cEffectLink* head = Effect.Next;
    if (head != 0) {
        cEffectLink* effect = head;
        do {
            cEffectLink* next = effect->Next;
            delete effect;
            effect = next;
        } while (effect != 0);
    }
}
#endif

//100%
INCLUDE_ASM("object/modifierblock", fadeEffectModifier__14tModifierBlock);
#ifdef SKIP_ASM
/**
 * Tells every effect on a modifier block to fade out.
 *
 * Walks the effect chain (+0x10, cEffectLink list) and calls each link's vtable entry 3 (fadeEffect), reading the next
 * link first.
 */
void tModifierBlock::fadeEffectModifier()
{
    cEffectLink* head = Effect.Next;
    if (head != 0) {
        cEffectLink* link = head;
        do {
            cEffectLink* next = link->Next;
            link->fadeEffect();
            link = next;
        } while (link != 0);
    }
}
#endif

//100%
INCLUDE_ASM("object/modifierblock", remHaloModifier__14tModifierBlock);
#ifdef SKIP_ASM
/**
 * Removes every halo effect from a modifier block.
 *
 * Walks the effect chain (+0x10) and deletes (vtable entry 1, flags 3) each link whose getType (vtable entry 2) is
 * cEffectLink::kEffect_Halo, the halo modifier's type.
 */
void tModifierBlock::remHaloModifier()
{
    cEffectLink* head = Effect.Next;
    if (head != 0) {
        cEffectLink* link = head;
        do {
            cEffectLink* next = link->Next;
            if (link->getType() == cEffectLink::kEffect_Halo) {
                if (link != 0) {
                    delete link;
                }
            }
            link = next;
        } while (link != 0);
    }
}
#endif

//100%
INCLUDE_ASM("object/modifierblock", tModifierBlock_remRailModifier);
#ifdef SKIP_ASM
/**
 * Removes and deletes one rail modifier of a modifier block, or all of them.
 *
 * With @p id -1 (an invalid tResourceID) every link of the Rail list (head at +0x1C) is deleted through virtual slot
 * 1 (the destructor, flags 3). Otherwise only the first link whose spline id (+0x30) equals @p id is deleted.
 *
 * @param id  the rail's spline resource id (On Tour splineId), or -1 for all
 */
void tModifierBlock::remRailModifier(unsigned int id)
{
    cRailModifier* head = (cRailModifier*)Rail.Next;
    if (head == 0) return;
    cRailModifier* rail = head;
    if (~id) {
    loop:
        if (rail == 0) return;
        if (rail->SplineId == id) {
            delete rail;
            return;
        }
        rail = ((cRailModifier*)rail->Next);
        goto loop;
    } else {
        do {
            cRailModifier* next = ((cRailModifier*)rail->Next);
            if (rail != 0) {
                delete rail;
            }
            rail = next;
        } while (rail != 0);
    }
}
#endif

//100%
INCLUDE_ASM("object/modifierblock", transferEffectModifier__14tModifierBlockR11cEffectLink);
#ifdef SKIP_ASM
/**
 * Takes over the effect modifiers of another effect list (another node's modifier block).
 *
 * For each effect of @p list (read next first) it calls the effect's virtual slot 3, then appends it to this block's
 * Effect list (+0x10) with cEffectLink::append; finally the source list's Next and Prev are cleared.
 *
 * @param list  the effect list head to empty (On Tour link): another modifier block's +0x10
 */
void tModifierBlock::transferEffectModifier(cEffectLink& list)
{
    cEffectLink* effect = list.Next;
    while (effect != 0) {
        cEffectLink* next = effect->Next;
        effect->fadeEffect();
        Effect.append(effect);
        effect = next;
    }
    list.Next = 0;
    list.Prev = 0;
}
#endif

//100%
INCLUDE_ASM("object/modifierblock", tModifierBlock_findRail);
#ifdef SKIP_ASM
/**
 * Tells whether the modifier block has a rail modifier for a given spline.
 *
 * Walks the rail list (Rail, +0x1C) comparing each rail's SplineId (+0x30).
 *
 * @param id  the spline's resource id (On Tour tResourceID splineId)
 * @return true if a rail with that spline id is found
 */
bool tModifierBlock::findRail(int id)
{
    cRailModifier* rail = (cRailModifier*)Rail.Next;
    while (rail != 0) {
        if (rail->SplineId == id) {
            return true;
        }
        rail = (cRailModifier*)rail->Next;
    }
    return false;
}
#endif

//100%
INCLUDE_ASM("object/modifierblock", writeToReplayFrame__14tModifierBlockP14cBxReplayFrame);
#ifdef SKIP_ASM
/**
 * Writes a modifier block to a replay frame: a header saying which modifiers it has, then each modifier.
 *
 * The 0x34-byte header (On Tour tModifierBlockInfo) holds the flags (1 root transform, 2 UV scroll, 4 tex
 * flip, 8 physics, 0x10 effects, 0x20 rails), the transform and physics types (getTransformType slot 26,
 * getPhysicsType slot 5), the effect and rail counts and each effect's type (slot 2). Each present modifier
 * then writes itself in that order. The 32-entry effect type table is filled without a bound.
 *
 * @param stream  replay frame to write to (On Tour cBxReplayFrame*)
 */
void tModifierBlock::writeToReplayFrame(cBxReplayFrame* stream)
{
    tModifierBlockInfo info;
    info.Flags = 0;
    info.PhysicsType = 0;
    info.TransformType = 0;
    info.NumEffects = 0;
    info.NumRails = 0;
    for (int i = 0; i < 32; i++) {
        info.EffectType[i] = 0;
    }
    cTransformModifier* transformModifier = RootTransform;
    if (transformModifier != 0) {
        info.Flags |= 1;
        info.TransformType = transformModifier->getTransformType();
    }
    if (UVScroll != 0) {
        info.Flags |= 2;
    }
    if (TexFlip != 0) {
        info.Flags |= 4;
    }
    cPhysicsModifier* physics = Physics;
    if (physics != 0) {
        info.Flags |= 8;
        info.PhysicsType = physics->getPhysicsType();
    }
    for (cEffectLink* link = Effect.Next; link; link = link->Next) {
        info.EffectType[info.NumEffects++] = link->getType();
    }
    if (info.NumEffects > 0) {
        info.Flags |= 0x10;
    }
    for (cRailLink* link = Rail.Next; link; link = link->Next) {
        info.NumRails++;
    }
    if (info.NumRails > 0) {
        info.Flags |= 0x20;
    }
    {
        stream->write((const char*)&info, 52);
    }
    cTransformModifier* transform = RootTransform;
    if (transform != 0) {
        transform->writeToReplayFrame(stream);
    }
    if (UVScroll != 0) {
        UVScroll->writeToReplayFrame(stream);
    }
    if (TexFlip != 0) {
        TexFlip->writeToReplayFrame(stream);
    }
    cPhysicsModifier* physicsOut = Physics;
    if (physicsOut != 0) {
        physicsOut->writeToReplayFrame(stream);
    }
    if (info.NumEffects > 0) {
        for (cEffectLink* link = Effect.Next; link; link = link->Next) {
            link->writeToReplayFrame(stream);
        }
    }
    if (info.NumRails > 0) {
        for (cRailLink* link = Rail.Next; link; link = link->Next) {
            link->writeToReplayFrame(stream);
        }
    }
}
#endif

//100%
INCLUDE_ASM("object/modifierblock", readFromReplayFrame__14tModifierBlockP14cBxReplayFrame);
#ifdef SKIP_ASM
/**
 * Rebuilds a modifier block from a replay frame: reads the header and re-creates every modifier it lists.
 *
 * The root transform is built by its cTransformModifier::eTransformType (kTransform_Spline ... kTransform_AvaSpline);
 * UV scroll, tex flip and (physics type kPhysics_Boost) boost modifiers follow their flags. Effects are rebuilt by
 * their cEffectLink::eEffectType (kEffect_Particle, kEffect_DynamicParticle, kEffect_Halo) and appended to Effect
 * (+0x10), rails to Rail (+0x1C). An unknown effect type appends a null pointer, which cEffectLink::append writes
 * through.
 *
 * @param stream  replay frame to read from (On Tour cBxReplayFrame*)
 */
void tModifierBlock::readFromReplayFrame(cBxReplayFrame* stream)
{
    tModifierBlockInfo hdr;
    int i;

    RootTransform = 0;
    UVScroll = 0;
    TexFlip = 0;
    Physics = 0;
    stream->read((char*)&hdr, 52);

    if (hdr.Flags & 1) {
        if (hdr.TransformType == cTransformModifier::kTransform_Spline) {
            RootTransform = new ("SplineModifier", 0x20000000, 0) cSplineModifier(stream);
        } else if (hdr.TransformType == cTransformModifier::kTransform_MultiSpline) {
            RootTransform = new ("SplineModifier", 0x20000000, 0) cMultiSplineModifier(stream);
        } else if (hdr.TransformType == cTransformModifier::kTransform_Parent) {
            RootTransform = new ("ParentModifier", 0x20000000, 0) cParentModifier(stream);
        } else if (hdr.TransformType == cTransformModifier::kTransform_Position) {
            RootTransform = new ("PositionModifier", 0x20000000, 0) cPositionModifier(stream);
        } else if (hdr.TransformType == cTransformModifier::kTransform_Roller) {
            RootTransform = new ("RollerModifier", 0x20000000, 0) cRollerModifier(stream);
        } else if (hdr.TransformType == cTransformModifier::kTransform_Magnet) {
            RootTransform = new ("MagnetModifier", 0x20000000, 0) cMagnetModifier(stream);
        } else if (hdr.TransformType == cTransformModifier::kTransform_AvaSpline) {
            RootTransform = new ("AvaSplineModifier", 0x20000000, 0) cAvaSplineModifier(stream);
        }
    }
    if (hdr.Flags & 2) {
        UVScroll = new ("UVScrollModifier", 0x20000000, 0) cUVScrollModifier(stream);
    }
    if (hdr.Flags & 4) {
        TexFlip = new ("TexFlipModifier", 0x20000000, 0) cTexFlipModifier(stream);
    }
    if ((hdr.Flags & 8) && hdr.PhysicsType == cPhysicsModifier::kPhysics_Boost) {
        Physics = new ("BoostModifier", 0x20000000, 0) cBoostModifier(stream);
    }
    for (i = 0; i < hdr.NumEffects; i++) {
        void* effect;
        if (hdr.EffectType[i] == cEffectLink::kEffect_Particle) {
            effect = new ("ParticleModifier", 0x20000000, 0) cParticleModifier(stream);
        } else if (hdr.EffectType[i] == cEffectLink::kEffect_DynamicParticle) {
            effect = new ("DynamicParticleModifier", 0x20000000, 0) cDynamicParticleModifier(stream);
        } else if (hdr.EffectType[i] == cEffectLink::kEffect_Halo) {
            effect = new ("HaloModifier", 0x20000000, 0) cHaloModifier(stream);
        } else {
            effect = 0;
        }
        Effect.append((cEffectLink*)effect);
    }
    for (i = 0; i < hdr.NumRails; i++) {
        Rail.append((cRailLink*)((cRailModifier*)cMemMan_alloc(144, "RailModifier", 0x20000000,
                0))->cRailModifier1(stream));
    }
}
#endif
