#include "common.h"
#include "vu0.h"
#include "object/being.h"
#include "object/multisplinemodifier.h"
#include "world/instancerecord.h"
#include "ai/rider.h"
#include "bx/appman.h"
#include "object/objectnode.h"
#include "render/particle.h"
#include "object/modifierblock.h"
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
#include "util/objectinterface.h"
#include "visualfx/avalanche.h"
#include "object/splinemodifier.h"
#include "object/boostmodifier.h"

#ifdef SKIP_ASM
extern "C" void* __18cAvaSplineModifierP15tInstanceRecord(cAvaSplineModifier* self, tInstanceRecord* src);
#endif

//100%
INCLUDE_ASM("object/avasplinemodifier", __18cAvaSplineModifierP15tInstanceRecord);
#ifdef SKIP_ASM
/**
 * Constructs an avalanche spline modifier for an instance.
 *
 * Installs cAvaSplineModifier_vtbl, stores Instance, zeroes Radius and copies the instance's matrix into the transform.
 *
 * @param src  instance record
 */
cAvaSplineModifier::cAvaSplineModifier(tInstanceRecord* src)
{
    Instance = (tInstanceRecord*)src;
    Radius = 0.0f;
    Mat4CopySetReorderVolatile(&Transform, &src->m_fmTransform);
}
#endif

//100%
INCLUDE_ASM("object/avasplinemodifier", __18cAvaSplineModifierP14cBxReplayFrame);
#ifdef SKIP_ASM
/**
 * Constructs an avalanche spline modifier from a replay frame.
 *
 * Installs cAvaSplineModifier_vtbl, reads Instance (stream vtable entry 3) and 0x30 bytes at +0x10, then refetches the
 * instance transform into +0x40 (cObjectInterface_getAvaSplineTransform).
 *
 * @param stream  replay stream to read from
 */
cAvaSplineModifier::cAvaSplineModifier(cBxReplayFrame* stream)
{
    char* payload = (char*)&BoundBox;
    Instance = (tInstanceRecord*)(void*)stream->readReplayInstance();
    stream->read(payload, 0x30);
    cObjectInterface_getAvaSplineTransform(Instance, (t4Matrix*)((char*)&Transform));
}
#endif

//100%
INCLUDE_ASM("object/avasplinemodifier", update__18cAvaSplineModifier);
#ifdef SKIP_ASM
/**
 * Updates the avalanche spline modifier: fills Transform (+0x40) from its instance (cObjectInterface_getAvaSplineTransform, called with two
 * arguments though declared with one).
 */
void cAvaSplineModifier::update()
{
    cObjectInterface_getAvaSplineTransform(Instance, (t4Matrix*)((char*)&Transform));
}
#endif

//100%
INCLUDE_ASM("object/avasplinemodifier", writeToReplayFrame__18cAvaSplineModifierP14cBxReplayFrame);
#ifdef SKIP_ASM
/**
 * Saves an avalanche-spline modifier to a replay frame: Instance (writeReplayInstance, slot 5), then the 0x30 bytes
 * from +0x10 (BoundBox, Radius).
 *
 * @param stream  the replay frame (On Tour cBxReplayFrame* data)
 */
void cAvaSplineModifier::writeToReplayFrame(cBxReplayFrame* stream)
{
    stream->writeReplayInstance((const tInstanceRecord*)Instance);
    stream->write((const char*)&BoundBox, 0x30);
}
#endif
