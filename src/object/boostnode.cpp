#include "common.h"
#include "vu0.h"
#include "object/being.h"
#include "object/debouncenode.h"
#include "object/instancenode.h"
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
#include "units.h"
#include "object/animframe.h"
#include "object/flexrailnode.h"
#include "util/objectinterface.h"
#include "bx/math3d.h"

//100%
INCLUDE_ASM("object/boostnode", __10cBoostNodei12tObjNodeTypeP15tInstanceRecordP14tMakeBoostData);
#ifdef SKIP_ASM
/**
 * Constructs a boost node from its script data (the record counterpart of the replay constructor
 * cBoostNode::cBoostNode).
 *
 * Runs the base constructor cInstanceNode::cInstanceNode(self, @p bucket, @p nodeType, @p instance) and stores
 * cBoostNode_vtbl as the vptr. From @p def (On Tour tMakeBoostData) it takes the Type (read as a short); the duration
 * BoostTime times the frame rate (cAppMan_TheAppMan->TimerHz) into BoostTime as a frame count; the direction
 * BoostX/Y/Z normalised into Boost, or when it is zero the Y axis (t4vect_YAxis) for type 2 and the zero vector
 * otherwise; MaxSpeed times 27.7778 (km/h to cm/s) into MaxSpeed; and Drag. The timer (Time) starts at the duration
 * for a non-zero type, else 0. For type 2 the direction is negated and transformed by the instance's matrix
 * (Instance->m_fmTransform) and the speed is negated.
 *
 * MakeBoostFunc (a world-script maker) allocates it as 0x50 bytes tagged "Boost" and passes bucket 1, type 8.
 *
 * @param bucket  the bucket list the node joins
 * @param nodeType  the object-node type (8)
 * @param instance  the instance record
 * @param def  the script's boost data (On Tour tMakeBoostData)
 */
cBoostNode::cBoostNode(int bucket, tObjNodeType nodeType, tInstanceRecord* instance, tMakeBoostData* def)
    : cInstanceNode(bucket, nodeType, instance)
{
    int type = (short)def->Type;
    Type = type;
    BoostTime = (int)(def->BoostTime * (float)cAppMan_TheAppMan->TimerHz);
    if (def->BoostX == 0.0f && def->BoostY == 0.0f && def->BoostZ == 0.0f) {
        if (type == kBoostType_Local) {
            Boost = t4vect_YAxis;
        } else {
            Boost = t4vect_Zero;
        }
    } else {
        Boost = Vec4Normalize(t4Vector(def->BoostX, def->BoostY, def->BoostZ, 0.0f));
    }
    MaxSpeed = kph2cps(def->MaxSpeed);
    Drag = def->Drag;
    Time = Type ? BoostTime : 0;
    if (Type == kBoostType_Local) {
        char* instMatrix = (char*)&Instance->m_fmTransform;
        Boost = Mat4MulVec((const t4Matrix*)instMatrix, Boost * -1.0f);
        MaxSpeed = -MaxSpeed;
    }
}
#endif

//100%
INCLUDE_ASM("object/boostnode", __10cBoostNodeiP14cBxReplayFrame);
#ifdef SKIP_ASM
/**
 * Constructs a boost node from a replay frame (the replay counterpart of the record constructor
 * cBoostNode::cBoostNode).
 *
 * Runs the cInstanceNode replay constructor, stores cBoostNode's vtable at +0xC, then reads the node's
 * 0x30-byte boost state (direction, speed, factor, duration, timer, type: +0x20 to +0x4F) from @p stream
 * through its read virtual (slot 2).
 *
 * @param bucket  bucket list the node joins, passed to cInstanceNode::cInstanceNode()
 * @param stream  the replay frame to read from (On Tour cBxReplayFrame* data)
 */
cBoostNode::cBoostNode(int bucket, cBxReplayFrame* stream) : cInstanceNode(bucket, stream)
{
    stream->read((char*)&Boost, 0x30);
}
#endif

//100%
INCLUDE_ASM("object/boostnode", _$_10cBoostNode);
#ifdef SKIP_ASM
/**
 * Destroys the boost-zone node; it owns nothing of its own, so its cInstanceNode part does the work and frees it when
 * asked.
 */
cBoostNode::~cBoostNode()
{
}
#endif

//100%
INCLUDE_ASM("object/boostnode", update__10cBoostNode);
#ifdef SKIP_ASM
extern "C" int cObjectInterface_getNumBeings();


/**
 * Applies the boost node to every being touching it, and expires a timed (kBoostType_Timed) node once nothing keeps it
 * alive.
 *
 * Counts the timer (Time) down. For kBoostType_Timed, or once the timer is out, each being touching the node (being
 * slot 3 with the node's Instance; type 2 skips computer riders, slot 9) is slowed (slot 48: velocity times
 * (1 + factor)) when the factor (Drag) is negative, else pushed along the boost direction (slot 47). A type
 * 1 node that no being touches and whose timer is out expires (slot 34, runscript 1); slots 49/50 (empty)
 * bracket the loop.
 */
void cBoostNode::update()
{
    int hit = 0;
    if (Type != cBoostNode::kBoostType_Timed) {
        hit = 1;
    }
    int timeLeft = Time;
    if (timeLeft > 0) {
        int n = timeLeft - 1;
        Time = n;
        if (n > 0) {
            hit = 1;
        }
    }
    boostStart();
    if (Type == cBoostNode::kBoostType_Timed || Time <= 0) {
        for (int i = 0; i < cObjectInterface_getNumBeings(); i++) {
            cBeing* obj = cObjectInterface_getBeing(i);
            if (Type == cBoostNode::kBoostType_Local) {
                if (obj->isComputer() != 0) continue;
            }
            if (obj->isIntersecting(Instance) != 0) {
                hit = 1;
                if (Drag < 0.0f) {
                    applyDrag(obj);
                } else {
                    applyBoost(obj);
                }
            }
        }
    }
    boostEnd();
    if (hit == 0) {
        expire(true);
    }
}
#endif

//100%
INCLUDE_ASM("object/boostnode", applyDrag__10cBoostNodeP6cBeing);
#ifdef SKIP_ASM
/**
 * Applies the node's drag to a rider.
 *
 * Passes the rider's velocity * (1 + Drag) * cObjectInterface_getUpdateTime() to its applyBoost (cBeing
 * vtable slot 4).
 *
 * @param obj  the rider (cBeing)
 */
void cBoostNode::applyDrag(cBeing* obj)
{
    t4Vector newVel = *obj->getVelocity() * (Drag + 1.0f) * cObjectInterface_getUpdateTime();
    obj->applyBoost(newVel);
}
#endif

//100%
INCLUDE_ASM("object/boostnode", applyBoost__10cBoostNodeP6cBeing);
#ifdef SKIP_ASM
/**
 * Applies the boost to a rider passing through the node.
 *
 * Takes the boost direction from the node (or the rider's own direction of travel when it is zero) and the rider's
 * speed along it. For node type 2 it passes direction * speed * scale * update time while the rider is not going
 * backwards; otherwise the missing speed (target minus current, when positive) * direction * scale * update time. The
 * vector goes to the rider's applyBoost (cBeing vtable slot 4).
 *
 * @param obj  the rider (cBeing) being boosted
 */
void cBoostNode::applyBoost(cBeing* obj)
{
    t4Vector vel = *obj->getVelocity();
    t4Vector dir = Boost;
    if (dir.x == 0.0f && dir.y == 0.0f && dir.z == 0.0f) {
        dir = Vec4Normalize(vel);
    }
    float alongSpeed = Vec4Dot(vel, dir);
    float diff = MaxSpeed - alongSpeed;
    cBoostNodeState* boostParams = (cBoostNodeState*)&Boost;
    if (Type == kBoostType_Local) {
        if (alongSpeed >= 0.0f) {
            t4Vector newVel = dir * boostParams->MaxSpeed * boostParams->Drag * cObjectInterface_getUpdateTime();
            obj->applyBoost(newVel);
        }
    } else if (diff > 0.0f) {
        t4Vector newVel = dir * diff * boostParams->Drag * cObjectInterface_getUpdateTime();
        obj->applyBoost(newVel);
    }
}
#endif

//100%
INCLUDE_ASM("object/boostnode", signal__10cBoostNodeif);
#ifdef SKIP_ASM
/**
 * Handles a signal sent to the boost node: kBoostSignal_Restart (1) restarts its timer.
 *
 * Reloads the timer (+0x3C) from the duration (+0x38); other signals are ignored. On Tour's float argument is
 * not taken.
 *
 * @param msg  the signal number
 */
void cBoostNode::signal(int msg, float)
{
    if (msg == cBoostNode::kBoostSignal_Restart) {
        Time = BoostTime;
    }
}
#endif

//100%
INCLUDE_ASM("object/boostnode", writeToReplayFrame__10cBoostNodeP14cBxReplayFrame);
#ifdef SKIP_ASM
/**
 * Writes a boost node's state to a replay frame.
 *
 * Writes the instance-node part with cInstanceNode::writeToReplayFrame(), then the 0x30 bytes at offset 0x20
 * through the stream's write virtual (slot 1). The stream constructor reads the same block back.
 *
 * @param stream  replay stream to write to
 */
void cBoostNode::writeToReplayFrame(cBxReplayFrame* stream)
{
    cInstanceNode::writeToReplayFrame(stream);
    stream->write((char*)&Boost, 0x30);
}
#endif
