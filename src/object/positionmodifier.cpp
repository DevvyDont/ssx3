#include "common.h"
#include "vu0.h"
#include "object/being.h"
#include "object/multisplinemodifier.h"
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
#include "visualfx/avalanche.h"
#include "object/splinemodifier.h"
#include "object/boostmodifier.h"

#ifdef SKIP_ASM
extern "C" void* __17cPositionModifierPC8t4Vector(cPositionModifier* self, const t4Vector* pos);
extern "C" void* __17cPositionModifierPC8t4Matrix(cPositionModifier* mem, t4Matrix* desc);
struct sMoveQuad;
extern sMoveQuad t4mat_Identity[];
#endif

//100%
INCLUDE_ASM("object/positionmodifier", __17cPositionModifierPC8t4Vector);
#ifdef SKIP_ASM
struct sMoveQuad {
    float v[4];
} __attribute__((aligned(16)));

/**
 * Constructs a position modifier for a fixed offset.
 *
 * Installs cPositionModifier_vtbl, stores pos in Offset, copies t4mat_Identity into Transform, sets RootTransformDirty
 * and puts Offset in Transform's translation row.
 *
 * @param pos  offset
 */
cPositionModifier::cPositionModifier(const t4Vector* pos)
{
    Offset = *pos;
    Mat4CopySetReorderVolatile(&Transform, t4mat_Identity);
    RootTransformDirty = true;
    Transform.row[3] = Offset;
}
#endif

//100%
INCLUDE_ASM("object/positionmodifier", __17cPositionModifierPC8t4Matrix);
#ifdef SKIP_ASM
/**
 * Constructs a position modifier from a matrix.
 *
 * Installs cPositionModifier_vtbl, takes Offset from the matrix's translation row (src +0x30), copies the matrix into
 * Transform and sets RootTransformDirty.
 *
 * @param src  matrix (t4Matrix)
 */
cPositionModifier::cPositionModifier(const t4Matrix* src)
{
    t4Vector translation = src->row[3];
    Offset = translation;
    Mat4CopySetReorderVolatile(&Transform, src);
    RootTransformDirty = true;
}
#endif

//100%
INCLUDE_ASM("object/positionmodifier", __17cPositionModifierP14cBxReplayFrame);
#ifdef SKIP_ASM
/**
 * Constructs a position modifier from a replay frame.
 *
 * Installs cPositionModifier_vtbl, reads the 0x40-byte state at +0x10 (BoundBox, Offset, Radius, RootTransformDirty)
 * through the stream's read slot (vtable entry 2), copies t4mat_Identity into Transform and sets RootTransformDirty.
 *
 * @param stream  replay stream to read from
 */
cPositionModifier::cPositionModifier(cBxReplayFrame* stream)
{
    stream->read((char*)&BoundBox, 0x40);
    Mat4CopySetReorderVolatile(&Transform, t4mat_Identity);
    RootTransformDirty = true;
}
#endif

typedef int cQuad128 __attribute__((mode(TI)));

//100%
INCLUDE_ASM("object/positionmodifier", updateRootTransform__17cPositionModifier);
#ifdef SKIP_ASM
/**
 * Rebuilds the position modifier's transform: Offset goes into the matrix's row 3 (translation) and the dirty flag
 * is cleared.
 */
void cPositionModifier::updateRootTransform()
{
    cQuad128 offset = *(cQuad128*)&Offset;
    RootTransformDirty = false;
    *(cQuad128*)&Transform.row[3] = offset;
}
#endif

//100%
INCLUDE_ASM("object/positionmodifier", writeToReplayFrame__17cPositionModifierP14cBxReplayFrame);
#ifdef SKIP_ASM
/**
 * Saves a position modifier to a replay frame: the 0x40 bytes from +0x10 (BoundBox, Offset, Radius,
 * RootTransformDirty) through the frame's write (slot 1).
 *
 * @param obj  the replay frame (On Tour cBxReplayFrame* data)
 */
void cPositionModifier::writeToReplayFrame(cBxReplayFrame* obj)
{
    obj->write((const char*)&BoundBox, 0x40);
}
#endif
