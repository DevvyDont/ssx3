#include "common.h"
#include "ai/rider.h"
#include "object/animframe.h"
#include "bx/appman.h"
#include "object/animdeltanode.h"
#include "object/railmannode.h"
#include "object/animcombonode.h"
#include "object/splinemodifier.h"
#include "object/physicsmodifier.h"
#include "replay/bxreplayframe.h"
#include "render/particle.h"

//100%
INCLUDE_ASM("object/physicsmodifier", __16cPhysicsModifierP14cBxReplayFrame);
#ifdef SKIP_ASM
// Same stream-like class as cPhysicsModifier_writeToReplayFrame_cObj; v01 sits at vtable offset 8, v02 at 0x10.

/**
 * Constructs a physics modifier from a replay frame: g++ installs cPhysicsModifier_vtbl; reads its first 4 bytes.
 *
 * @param obj  replay stream (its read slot, vtable entry 2)
 */
cPhysicsModifier::cPhysicsModifier(cBxReplayFrame* obj)
{
    obj->read((char*)&Active, 4);
}
#endif

//100%
INCLUDE_ASM("object/physicsmodifier", writeToReplayFrame__16cPhysicsModifierP14cBxReplayFrame);
#ifdef SKIP_ASM
/**
 * Writes the physics modifier's Active word (4 bytes at +0x0) through the replay frame's write virtual (slot 1).
 *
 * @param obj  the replay frame to write to (On Tour cBxReplayFrame* data)
 */
void cPhysicsModifier::writeToReplayFrame(cBxReplayFrame* obj)
{
    obj->write((const char*)&Active, 4);
}
#endif
