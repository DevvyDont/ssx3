#include "common.h"
#include "vu0.h"
#include "object/being.h"
#include "object/debouncenode.h"
#include "world/instancerecord.h"
#include "ai/rider.h"
#include "bx/appman.h"
#include "intersect/worldline.h"
#include "object/animteeternode.h"
#include "object/boostnode.h"
#include "object/animobject.h"
#include "intersect/worldsphtree.h"
#include "intersect/worldsphere.h"
#include "object/rollermodifier.h"
#include "object/boostmodifier.h"
#include "replay/bxreplayframe.h"
#include "object/animframe.h"
#include "object/flexrailnode.h"
#include "util/objectinterface.h"
#include "bx/math3d.h"

#ifdef SKIP_ASM
struct t4Vector;
extern "C" int cObjectInterface_getNumBeings();
#endif

//100%
INCLUDE_ASM("object/boostmodifier", cBoostModifier_cBoostModifier);
#ifdef SKIP_ASM
/**
 * Constructs a boost modifier from its script data and instance.
 *
 * Sets Active (the inline cPhysicsModifier ctor), g++ stores cBoostModifier_vtbl; stores Instance (@p instRecord),
 * and from @p def (On Tour tAddBoostData) takes Type (+0x4, read as a short), BoostTime (+0x8 seconds times the
 * frame rate at cAppMan_TheAppMan +0x10, in frames), Boost (BoostX/Y/Z at +0x14, w = 0, not normalised), MaxSpeed
 * (+0x10 times 100) and Drag (+0xC). Time starts at BoostTime for type 1, else 0. Unlike the boost node
 * (cBoostNode_cBoostNode1), which converts MaxSpeed from km/h, it scales by 100.
 *
 * Called by cMoveNode_addBoost.
 *
 * @param def  the script's boost data (On Tour tAddBoostData)
 * @param instRecord  the instance record the modifier belongs to
 */
cBoostModifier::cBoostModifier(tAddBoostData* def, tInstanceRecord* instRecord)
{
    Instance = instRecord;
    int type = (short)def->Type;
    Type = type;
    int boostFrames = (int)(def->BoostTime * (float)cAppMan_TheAppMan->TimerHz);
    BoostTime = boostFrames;
    t4Vector boostDir;
    boostDir.x = def->BoostX;
    boostDir.y = def->BoostY;
    boostDir.z = def->BoostZ;
    boostDir.w = 0.0f;
    Boost = boostDir;
    MaxSpeed = def->MaxSpeed * 100.0f;
    Drag = def->Drag;
    Time = type == kBoostModType_Timed ? boostFrames : 0;
}
#endif

//100%
INCLUDE_ASM("object/boostmodifier", cBoostModifier_cBoostModifier1);
#ifdef SKIP_ASM
/**
 * Constructs a boost modifier from a replay frame.
 *
 * Sets Active (the inline cPhysicsModifier ctor), g++ stores cBoostModifier_vtbl; reads the 0x30-byte boost state
 * (Boost .. Type) with the frame's read virtual (slot 2) and Instance with readReplayInstance (slot 3). Called by
 * tModifierBlock_readFromReplayFrame.
 *
 * @param stream  the replay frame to read from (On Tour cBxReplayFrame* data)
 */
cBoostModifier::cBoostModifier(cBxReplayFrame* stream)
{
    stream->read((char*)&Boost, 0x30);
    Instance = stream->readReplayInstance();
}
#endif

//100%
INCLUDE_ASM("object/boostmodifier", cBoostModifier_update);
#ifdef SKIP_ASM
/**
 * Applies the boost modifier to every being touching it and updates its active flag (+0x0).
 *
 * The flag starts as type == 0; the timer (+0x2C) counts down and keeps it set while running. For type 1, or
 * once the timer is out, each being whose slot 3 test accepts the instance at +0x40 sets the flag and is
 * slowed (slot 8, cBoostModifier_applyDrag) when the factor (+0x24) is negative, else pushed (slot 7, cBoostModifier_applyBoost).
 * boostStart (slot 9) and boostEnd (slot 10) bracket the loop.
 */
void cBoostModifier::update()
{
    Active = 0;
    if (Type == 0) {
        Active = 1;
    }
    int timeLeft = Time;
    if (timeLeft > 0) {
        timeLeft--;
        Time = timeLeft;
        if (timeLeft > 0) {
            Active = 1;
        }
    }
    boostStart();
    if (Type == cBoostModifier::kBoostModType_Timed || Time <= 0) {
        for (int i = 0; i < cObjectInterface_getNumBeings(); i++) {
            cBeing* obj = cObjectInterface_getBeing(i);
            if (obj->isIntersecting(Instance) != 0) {
                Active = 1;
                if (Drag < 0.0f) {
                    applyDrag(obj);
                } else {
                    applyBoost(obj);
                }
            }
        }
    }
    boostEnd();
}
#endif

//100%
INCLUDE_ASM("object/boostmodifier", cBoostModifier_applyDrag);
#ifdef SKIP_ASM
/**
 * Applies the boost zone's drag to a rider: an impulse of velocity * (Drag + 1) * the frame time.
 *
 * Reads the velocity (slot 2) and passes the result to the being's slot 4,
 * applyBoost(const t4Vector&) in On Tour's cBeing: an added impulse.
 *
 * @param obj  the rider in the zone (On Tour cBeing* pBeing)
 */
void cBoostModifier::applyDrag(cBeing*obj)
{
    t4Vector newVelocity = Vec4Scale(Vec4Scale(*obj->getVelocity(), Drag + 1.0f),
            cObjectInterface_getUpdateTime());
    obj->applyBoost(newVelocity);
}
#endif

//100%
INCLUDE_ASM("object/boostmodifier", cBoostModifier_applyBoost);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
#include "bx/math3d.h"
#include "replay/bxreplayframe.h"

// Interface of a moving object (getVelocity / applyBoost at slots 2 and 4).

struct t4Vector;



static inline void setVel_342A88(cBeing* o, t4Vector* v)
{
    o->applyBoost(*v);
}


/**
 * Pushes a rider along the boost direction while its speed along it is below MaxSpeed.
 *
 * With d = MaxSpeed - velocity . Boost > 0 it passes Boost * d * (the word at +0x24, Drag) * the frame time to the
 * being's slot 4 (On Tour cBeing::applyBoost). The view sPlane_342A88 reads
 * MaxSpeed and Drag as the plane's d and k.
 *
 * @param pBeing  the rider in the zone (On Tour cBeing* pBeing)
 */
void cBoostModifier::applyBoost(cBeing* pBeing)
{
    cBeing* obj = pBeing;
    float speedDeficit = MaxSpeed - Vec4Dot(*obj->getVelocity(), Boost);
    if (speedDeficit > 0.0f) {
        cBoostModifierState* pl = (cBoostModifierState*)&Boost;
        t4Vector impulse = Vec4Scale(Vec4Scale(Vec4Scale(pl->Boost, speedDeficit), pl->Drag),
                                     cObjectInterface_getUpdateTime());
        setVel_342A88(obj, &impulse);
    }
}
#endif

//100%
INCLUDE_ASM("object/boostmodifier", cBoostModifier_signal);
#ifdef SKIP_ASM
/**
 * Handles a signal sent to the boost modifier: kBoostModSignal_Restart (600) restarts its timer.
 *
 * Reloads the timer (+0x2C) from the duration (+0x28); other signals are ignored.
 *
 * @param msg  the signal number
 */
void cBoostModifier::signal(int msg, float)
{
    if (msg == cBoostModifier::kBoostModSignal_Restart) {
        Time = BoostTime;
    }
}
#endif

//100%
INCLUDE_ASM("object/boostmodifier", cBoostModifier_writeToReplayFrame);
#ifdef SKIP_ASM
/**
 * Writes the boost modifier to a replay frame: the physics-modifier part, the 0x30-byte boost state and the
 * instance.
 *
 * After cPhysicsModifier_writeToReplayFrame it writes Boost .. Type (+0x10, 0x30 bytes) with the frame's write
 * virtual (slot 1) and the Instance pointer with slot 5.
 *
 * @param stream  the replay frame to write to (On Tour cBxReplayFrame* data)
 */
void cBoostModifier::writeToReplayFrame(cBxReplayFrame* stream)
{
    cPhysicsModifier::writeToReplayFrame(stream);
    stream->write((const char*)&Boost, 0x30);
    stream->writeReplayInstance((const tInstanceRecord*)Instance);
}
#endif
