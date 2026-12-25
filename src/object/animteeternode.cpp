#include "common.h"
#include "eefpu.h"
#include "vu0.h"
#include "object/debouncenode.h"
#include "object/movenode.h"
#include "world/worldrecords.h"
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
#endif

//100%
INCLUDE_ASM("object/animteeternode", __15cAnimTeeterNodeiP15tInstanceRecordPC19tMakeAnimTeeterData);
#ifdef SKIP_ASM
struct sFloat_003421A0 {
    float v;
};

static inline void setRate_003421A0(sFloat_003421A0* dst, float v, float dflt)
{
    float r;
    if (v >= 0.0f) {
        r = v * (1.0f / 30.0f);
    } else {
        r = dflt;
    }
    dst->v = r;
}

static inline void setRateMax_003421A0(sFloat_003421A0* dst, float v, char* vinfo)
{
    tModelRecord* info = (tModelRecord*)vinfo;
    float r;
    if (v < 0.0f) {
        r = info->m_fAnimTime;
    } else {
        r = v * (1.0f / 30.0f);
    }
    dst->v = r;
}

/**
 * Constructs an animated teeter node from its script data (the record counterpart of the replay constructor
 * cAnimTeeterNode::cAnimTeeterNode).
 *
 * Builds the animation-node base (at +0x30) with @p bucket, ATYPE_ANIMTEETER, @p obj and no forced visibility. From
 * @p def (On Tour tMakeAnimTeeterData) it sets min (+0x10) from FromTime (+0x20, a 30 fps
 * frame; negative means the animation's start time) and max (+0x14) from ToTime (+0x24; negative means the animation
 * length, the instance's info +0x80, +0x14); BounceFactor (+0x8) to +0xC; TorqueScale (+0x4) times 1e-6 to +0x8;
 * MaxSpeed (+0xC) / 30 / the frame rate to +0x18; AnimSign (+0x1C) to +0x2C; PivotTime (+0x14) / 30 to +0x24; Damp
 * (+0x18) to +0x1C; and Spring (+0x10) to +0x20. It sets the dirty flag (bit 0 of +0x56) and clears the torque (+0x0),
 * step (+0x4) and velocity (+0x28).
 *
 * MakeAnimTeeterFunc (a world-script maker) allocates it as 0x80 bytes tagged "AnimTeeter" and passes bucket 1.
 *
 * @param bucket  the bucket list the node joins
 * @param obj  the instance record
 * @param def  the script's teeter data (On Tour tMakeAnimTeeterData)
 */
cAnimTeeterNode::cAnimTeeterNode(int bucket, tInstanceRecord* obj, const tMakeAnimTeeterData* def)
    : cAnimNode(bucket, ATYPE_ANIMTEETER, obj, false)
{
    float animStart = 0.0f;
    char* info = (char*)obj->m_Model;
    if (AnimFrames != 0) {
        animStart = AnimFrames->getStartTime();
    }
    setRate_003421A0((sFloat_003421A0*)&FromTime, def->FromTime, animStart);
    setRateMax_003421A0((sFloat_003421A0*)&ToTime, def->ToTime, info);
    BounceFactor = def->BounceFactor;
    TorqueScale = def->TorqueScale * 0.000001f;
    MaxAnimSpeed = def->MaxSpeed * (1.0f / 30.0f) / (float)cAppMan_TheAppMan->TimerHz;
    AnimSign = def->AnimSign;
    PivotTime = def->PivotTime * (1.0f / 30.0f);
    Damp = def->Damp;
    Spring = def->Spring;
    Flags |= 1;
    TorqueSum = 0.0f;
    AnimSpeed = 0.0f;
    W = 0.0f;
}
#endif

//100%
INCLUDE_ASM("object/animteeternode", __15cAnimTeeterNodeiP14cBxReplayFrame);
#ifdef SKIP_ASM
/**
 * Constructs an animated teeter node from a replay frame.
 *
 * Builds the animation node base (at +0x30) from @p stream, reads the 0x30-byte cAnimTeeterNodeState and sets the
 * root-transform-dirty flag (bit 0 of Flags).
 *
 * @param bucket  bucket list the node joins, passed on to the base constructor
 * @param stream  the replay frame to read from (On Tour cBxReplayFrame* data)
 */
cAnimTeeterNode::cAnimTeeterNode(int bucket, cBxReplayFrame* stream) : cAnimNode(bucket, stream)
{
    stream->read((char*)static_cast<cAnimTeeterNodeState*>(this), sizeof(cAnimTeeterNodeState));
    Flags |= 1;
}
#endif

//100%
INCLUDE_ASM("object/animteeternode", updateNode__15cAnimTeeterNode);
#ifdef SKIP_ASM
/**
 * Advances a teeter by one step: a damped spring that turns the accumulated torque into animation-frame motion.
 *
 * Saves the frame (+0x30) in +0x38 and, with dt = cObjectInterface_getUpdateTime(), computes the acceleration -Spring *
 * (frame - PivotTime) + |TorqueScale| * torque - Damp * velocity (+0x20, +0x24, +0x8, +0x0, +0x1C, +0x28). The step
 * (+0x4) is velocity * dt limited to +-MaxSpeed (+0x18); the frame advances by it (also copied to +0x3C) and the
 * velocity by acceleration * dt. Past min (+0x10) or max (+0x14) the frame is clamped and the velocity multiplied by
 * BounceFactor (+0xC), or step and velocity zeroed when |velocity| <= 0.1.
 *
 * It then clears the torque, copies the frame to +0x34 and runs cAnimNode::frameUpdate on the animation part; on success it sets
 * the dirty flag (bit 0 of +0x56). Slot 15 of cAnimTeeterNode_vtbl.
 *
 * @return cAnimNode::frameUpdate's result: true after a successful frame update, else false
 */
bool cAnimTeeterNode::updateNode()
{
    FrameStart = CurrTime;
    float dt = cObjectInterface_getUpdateTime();
    float force = TorqueScale * TorqueSum;
    if (TorqueScale < 0.0f) {
        force = -force;
    }
    float vel = W;
    float maxStep = MaxAnimSpeed;
    float step = vel * dt;
    float acc = -Spring * (CurrTime - PivotTime);
    acc += force;
    acc += -Damp * vel;
    AnimSpeed = step;
    if (maxStep < AbsF(step)) {
        if (step < 0.0f) {
            AnimSpeed = -maxStep;
        } else {
            AnimSpeed = maxStep;
        }
    }
    float pos = CurrTime + AnimSpeed;
    float nv = W + acc * dt;
    CurrTime = pos;
    FrameEnd = pos;
    W = nv;
    if (pos < FromTime) {
        CurrTime = FromTime;
        if (AbsF(nv) > 0.1f) {
            W = nv * BounceFactor;
        } else {
            AnimSpeed = 0.0f;
            W = 0.0f;
        }
    } else if (ToTime < pos) {
        CurrTime = ToTime;
        if (AbsF(nv) > 0.1f) {
            W = nv * BounceFactor;
        } else {
            AnimSpeed = 0.0f;
            W = 0.0f;
        }
    }
    TorqueSum = 0.0f;
    CacheTime = CurrTime;
    if (!frameUpdate()) {
        return false;
    }
    Flags |= 1;
    return true;
}
#endif

//100%
INCLUDE_ASM("object/animteeternode", getAnimSpeed__15cAnimTeeterNode);
#ifdef SKIP_ASM
/**
 * Returns the teeter's animation speed: its current step, or 0 while it rests against an end of its range.
 *
 * Returns 0 when the frame (+0x30) is at or below min (+0x10) with a negative step (+0x4), or at or above max (+0x14)
 * with a positive one. Last slot of cAnimTeeterNode_vtbl, where cAnimObjectNode_vtbl has cAnimObjectNode::getAnimSpeed.
 *
 * @return the step per update, or 0
 */
float cAnimTeeterNode::getAnimSpeed()
{
    if (CurrTime <= FromTime && AnimSpeed < 0.0f) {
        return 0.0f;
    }
    if (CurrTime >= ToTime && AnimSpeed > 0.0f) {
        return 0.0f;
    }
    return AnimSpeed;
}
#endif

//100%
INCLUDE_ASM("object/animteeternode", applyForce__15cAnimTeeterNodeRC14tIntersectInfoRC8t4Vector);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
// ---- Shared declarations: one type per real thing, used by the functions below ----


extern t4Vector t4vect_YAxis_342538[] __asm__("t4vect_YAxis");

// PORT: PS2-only VU0 inline asm (matrix times vector).
static inline void vu0Xform_342538(t4Vector& r, const t4Vector& v, const t4Matrix* m)
{
#if EE_INLINE_ASM
    __asm__(
        "lqc2      $vf8, %2\n"
        "lqc2      $vf4, 0x0(%1)\n"
        "lqc2      $vf5, 0x10(%1)\n"
        "lqc2      $vf6, 0x20(%1)\n"
        "lqc2      $vf7, 0x30(%1)\n"
        "vmulax.xyzw ACC, $vf4, $vf8x\n"
        "vmadday.xyzw ACC, $vf5, $vf8y\n"
        "vmaddaz.xyzw ACC, $vf6, $vf8z\n"
        "vmaddw.xyzw $vf12, $vf7, $vf8w\n"
        "sqc2      $vf12, %0\n"
        : "=m"(r)
        : "r"(m), "o"(v)
        : "memory");
#else
    float r_x = m->row[0].x * v.x + m->row[1].x * v.y + m->row[2].x * v.z + m->row[3].x * v.w;
    float r_y = m->row[0].y * v.x + m->row[1].y * v.y + m->row[2].y * v.z + m->row[3].y * v.w;
    float r_z = m->row[0].z * v.x + m->row[1].z * v.y + m->row[2].z * v.z + m->row[3].z * v.w;
    float r_w = m->row[0].w * v.x + m->row[1].w * v.y + m->row[2].w * v.z + m->row[3].w * v.w;
    r.x = r_x;
    r.y = r_y;
    r.z = r_z;
    r.w = r_w;
#endif /* EE_INLINE_ASM */
}

/**
 * Adds the torque a force applied at a hit point exerts about the teeter's pivot axis.
 *
 * Only for a hit on a mesh (@p intInfo +0x5C >= 0) whose entry in the instance model's m_MeshHeirarchy has a non-zero
 * m_MeshAnim, and only when |@p force| > 100. It fetches the mesh's animation matrix (slot 29
 * of the move-node part at +0x44, cAnimNode::getAnimMat), takes the lever arm from the matrix's translation (row[3]) to
 * the hit position (@p intInfo +0x0), negates it when TorqueScale (+0x8) is negative and again when the mesh's bit in
 * AnimSign (+0x2C) is set, and adds dot(matrix * Y axis, cross(arm, force)) to the torque (+0x0).
 *
 * cAnimTeeterNode's update (cAnimTeeterNode::updateNode) consumes the torque. Slot of cAnimTeeterNode_vtbl where cAnimObjectNode_vtbl has
 * cMoveNode::applyForce.
 *
 * @param intInfo  the hit (On Tour tIntersectInfo: position at +0x0, mesh index at +0x5C)
 * @param force  the force vector
 */
void cAnimTeeterNode::applyForce(const tIntersectInfo& intInfo, const t4Vector& force)
{
    int idx = intInfo.Mesh;
    if (idx >= 0) {
        cMoveNode* sub = this;
        tMeshHeirarchyRecord* ents = sub->Instance->m_Model->m_MeshHeirarchy;
        if (ents[idx].m_MeshAnim != 0) {
            const t4Matrix* animMat = getAnimMat(idx);
            const t4Matrix* pivotMat = animMat;
            if (Vec4Length(force) > 100.0f) {
                t4Vector leverArm;
                t4Vector scratch;
                t4Vector vuResult;
                t4Vector torqueVec;
                scratch = animMat->getOffset();
                Vec4SubOut(vuResult, intInfo.Ipos, scratch);
                leverArm = vuResult;
                if (TorqueScale < 0.0f) {
                    Vec4ScaleOut(vuResult, leverArm, -1.0f);
                    scratch = vuResult;
                    leverArm = vuResult;
                }
                if ((AnimSign >> intInfo.Mesh) & 1) {
                    Vec4ScaleOut(vuResult, leverArm, -1.0f);
                    scratch = vuResult;
                    leverArm = vuResult;
                }
                vu0Xform_342538(vuResult, t4vect_YAxis_342538[0], pivotMat);
                scratch = vuResult;
                Vec3CrossOut(torqueVec, leverArm, force);
                vuResult = torqueVec;
                TorqueSum += Vec4Dot(scratch, vuResult);
            }
        }
    }
}
#endif

//100%
INCLUDE_ASM("object/animteeternode", writeToReplayFrame__15cAnimTeeterNodeP14cBxReplayFrame);
#ifdef SKIP_ASM
/**
 * Writes an animated teeter node to a replay frame.
 *
 * Writes the animation-node part (+0x30) with cAnimNode::writeToReplayFrame, then the 0x30-byte teeter state at +0x0 with the frame's
 * write virtual (slot 1). Slot 12 of cAnimTeeterNode_vtbl.
 *
 * @param stream  the replay frame to write to (On Tour cBxReplayFrame* data)
 */
void cAnimTeeterNode::writeToReplayFrame(cBxReplayFrame* stream)
{
    cAnimNode::writeToReplayFrame(stream);
    stream->write((const char*)static_cast<cAnimTeeterNodeState*>(this), sizeof(cAnimTeeterNodeState));
}
#endif
