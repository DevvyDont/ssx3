#include "common.h"
#include "vu0.h"
#include "object/being.h"
#include "object/multisplinemodifier.h"
#include "world/instancerecord.h"
#include "ai/rider.h"
#include "bx/appman.h"
#include "pc_hook.h"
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
#include "units.h"
#include "bx/memnew.h"
#include "bx/memory.h"
#include "util/objectinterface.h"
#include "visualfx/avalanche.h"
#include "object/splinemodifier.h"
#include "object/boostmodifier.h"

#ifdef SKIP_ASM
extern "C" void* __15cMagnetModifierP15tInstanceRecordPC8t4Matrixff(cMagnetModifier* self, tInstanceRecord* owner, const t4Matrix* a2,
                                                 float f0, float f1);
#endif
typedef int cQuad128 __attribute__((mode(TI)));

//100%
INCLUDE_ASM("object/magnetmodifier", __15cMagnetModifierP15tInstanceRecordPC8t4Matrixff);
#ifdef SKIP_ASM
/**
 * Constructs a magnet modifier that pulls riders toward a point.
 *
 * Installs cMagnetModifier_vtbl, stores Instance and Radius, Speed = speed * 27.78 (100 / 3.6), Being -1, Time 0,
 * AllowCollide 0, copies mat into Transform, sets RootTransformDirty and takes Offset from the translation row.
 *
 * @param inst  instance record
 * @param mat  magnet transform
 * @param radius  pull radius
 * @param speed  pull speed (scaled by 100/3.6)
 */
cMagnetModifier::cMagnetModifier(tInstanceRecord* inst, const t4Matrix* mat, float radius, float speed)
{
    Instance = (tInstanceRecord*)inst;
    Radius = radius;
    Speed = kph2cps(speed);
    Being = -1;
    Time = 0.0f;
    AllowCollide = false;
    Mat4CopySetReorderVolatile(&Transform, mat);
    RootTransformDirty = 1;
    t4Vector translation = Transform.row[3];
    Offset = translation;
}
#endif

//100%
INCLUDE_ASM("object/magnetmodifier", __15cMagnetModifierP14cBxReplayFrame);
#ifdef SKIP_ASM
/**
 * Constructs a magnet modifier from a replay frame.
 *
 * Installs cMagnetModifier_vtbl, reads Instance through the stream's instance slot (vtable entry 3), then 80 bytes at
 * +0x10 and 0x40 bytes at +0x60, and sets RootTransformDirty.
 *
 * @param stream  replay stream to read from
 */
cMagnetModifier::cMagnetModifier(cBxReplayFrame* stream)
{
    char* payload = (char*)&Offset;
    Instance = (tInstanceRecord*)(void*)stream->readReplayInstance();
    stream->read(payload, 80);
    stream->read((char*)&Transform, 0x40);
    RootTransformDirty = 1;
}
#endif

//100%
INCLUDE_ASM("object/magnetmodifier", update__15cMagnetModifier);
#ifdef SKIP_ASM
/**
 * Pulls the magnet's object toward the rider it has caught, faster the longer it chases.
 *
 * With a rider attached (Being >= 0) Time grows by the frame time; d = the rider's position (cObjectInterface_getPosition) -
 * Offset. Within 50 units AllowCollide is set; otherwise Offset moves by d * Speed * Time / |d|, clamped to d
 * (which also sets AllowCollide). Marks the root transform dirty.
 */
void cMagnetModifier::update()
{
    if (Being < 0) {
        return;
    }
    Time += cObjectInterface_getUpdateTime();
    t4Vector delta = *cObjectInterface_getPosition(Being) - Offset;
    float len = Vec4Length(delta);
    if (len < 50.0f) {
        AllowCollide = true;
    } else {
        t4Vector step = delta * (Speed / len * Time);
        if (len < Vec4Length(step)) {
            AllowCollide = true;
            step = delta;
        }
        Offset += step;
    }
    RootTransformDirty = 1;
}
#endif

//100%
INCLUDE_ASM("object/magnetmodifier", updateRootTransform__15cMagnetModifier);
#ifdef SKIP_ASM
/**
 * Rebuilds the magnet's transform: Offset goes into the matrix's row 3 (translation) and the dirty flag is cleared.
 */
void cMagnetModifier::updateRootTransform()
{
    cQuad128 offset = *(cQuad128*)&Offset;
    RootTransformDirty = 0;
    *(cQuad128*)&Transform.row[3] = offset;
}
#endif

INCLUDE_ASM("object/magnetmodifier", cMagnetModifier_intersect);

//100%
INCLUDE_ASM("object/magnetmodifier", runCollide__15cMagnetModifieri);
#ifdef SKIP_ASM
/**
 * Decides whether the magnet object collides with a rider, catching the first human rider that touches it.
 *
 * With a rider attached only that rider may collide, once AllowCollide is set. Otherwise the rider
 * (cObjectInterface_getBeing(id), which returns the being, not a count) is attached when its slot 8 (On Tour
 * cBeing::isHuman) is set.
 *
 * @param id  the rider's being index (On Tour being)
 * @return AllowCollide for the attached rider, otherwise false
 */
bool cMagnetModifier::runCollide(int id)
{
    if (PC_HOOK_HANDLED(jam_pickup_touch, this, id))     // PC: a Jam's own pickups (pc/net/jampickups.cpp)
        return false;
    int cur = Being;
    if (cur >= 0) {
        if (cur == id) {
            return AllowCollide;
        }
        return false;
    }
    cBeing* obj = cObjectInterface_getBeing(id);
    if (obj->isHuman() != 0) {
        Being = id;
    }
    return false;
}
#endif

//100%
INCLUDE_ASM("object/magnetmodifier", writeToReplayFrame__15cMagnetModifierP14cBxReplayFrame);
#ifdef SKIP_ASM
/**
 * Saves a magnet modifier to a replay frame: Instance (writeReplayInstance, slot 5), the 0x50 bytes from +0x10
 * (Offset through AllowCollide) and Transform (0x40 bytes from +0x60).
 *
 * @param stream  the replay frame (On Tour cBxReplayFrame* data)
 */
void cMagnetModifier::writeToReplayFrame(cBxReplayFrame* stream)
{
    stream->writeReplayInstance((const tInstanceRecord*)Instance);
    stream->write((const char*)&Offset, 80);
    stream->write((const char*)&Transform, 0x40);
}
#endif
