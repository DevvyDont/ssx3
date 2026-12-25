#include "common.h"
#include "vu0.h"
#include "object/effectmodifier.h"
#include "object/boostnode.h"
#include "object/deadfadenode.h"
#include "intersect/worldsphtree.h"
#include "render/ps2bezierman.h"
#include "ai/rider.h"
#include "ui/uithing.h"
#include "bx/appman.h"
#include "object/objectnode.h"
#include "object/restorenode.h"
#include "object/particlenode.h"
#include "object/hidenode.h"
#include "object/flexbridgenode.h"
#include "object/debouncenode.h"
#include "object/deadnode.h"
#include "object/counternode.h"
#include "object/conveyornode.h"
#include "object/animdeltanode.h"
#include "object/animframe.h"
#include "object/flagset.h"
#include "object/animteeternode.h"
#include "object/springrailnode.h"
#include "object/floatrailnode.h"
#include "object/animcombonode.h"
#include "object/splinemodifier.h"
#include "replay/bxreplayframe.h"
#include "object/positionmodifier.h"
#include "object/physicsmodifier.h"
#include "object/parentmodifier.h"
#include "object/multisplinemodifier.h"
#include "object/magnetmodifier.h"
#include "object/floatingnode.h"
#include "object/boostmodifier.h"
#include "object/avasplinemodifier.h"
#include "object/rigidbody.h"
#include "object/rollermodifier.h"
#include "placementnew.h"
#include "bx/memnew.h"
#include "bx/memory.h"
#include "render/lightman.h"
#include "bx/math3d.h"

//100%
INCLUDE_ASM("object/rigidbody", __10cRigidBody);
#ifdef SKIP_ASM
/**
 * Constructs a rigid body: there is nothing to initialise.
 *
 * Run on a roller modifier's body (+0x30) by cRollerModifier::cRollerModifier and the replay constructor
 * cRollerModifier::cRollerModifier.
 */
cRigidBody::cRigidBody()
{
}
#endif

//100%
INCLUDE_ASM("object/rigidbody", cRigidBody_setW);
#ifdef SKIP_ASM
// t3Matrix holds its nine floats row-major: m[3 * row + column].

static inline t3Matrix scaleCFF0(const t3Matrix& a, float s)
{
    t3Matrix r;
    r.m[0] = a.m[0] * s;
    r.m[1] = a.m[1] * s;
    r.m[2] = a.m[2] * s;
    r.m[3] = a.m[3] * s;
    r.m[4] = a.m[4] * s;
    r.m[5] = a.m[5] * s;
    r.m[6] = a.m[6] * s;
    r.m[7] = a.m[7] * s;
    r.m[8] = a.m[8] * s;
    return r;
}

static inline void invertCFF0(t3Matrix& a)
{
    t3Matrix adj;
    adj.m[0] = a.m[4] * a.m[8] - a.m[5] * a.m[7];
    adj.m[1] = a.m[7] * a.m[2] - a.m[8] * a.m[1];
    adj.m[2] = a.m[1] * a.m[5] - a.m[2] * a.m[4];
    adj.m[3] = a.m[6] * a.m[5] - a.m[8] * a.m[3];
    adj.m[4] = a.m[0] * a.m[8] - a.m[2] * a.m[6];
    adj.m[5] = a.m[3] * a.m[2] - a.m[5] * a.m[0];
    adj.m[6] = a.m[3] * a.m[7] - a.m[4] * a.m[6];
    adj.m[7] = a.m[6] * a.m[1] - a.m[7] * a.m[0];
    adj.m[8] = a.m[0] * a.m[4] - a.m[1] * a.m[3];
    float inv = a.m[0] * adj.m[0] + a.m[3] * adj.m[1] + a.m[6] * adj.m[2];
    inv = 1.0f / inv;
    a = scaleCFF0(adj, inv);
}

static inline t4Vector xformCFF0(const t3Matrix& m, cRigidBody* b)
{
    t4Vector r;
    float x = b->W.x;
    float y = b->W.y;
    float z = b->W.z;
    r.x = m.m[0] * x + m.m[3] * y + m.m[6] * z;
    r.y = m.m[1] * x + m.m[4] * y + m.m[7] * z;
    r.z = m.m[2] * x + m.m[5] * y + m.m[8] * z;
    r.w = b->W.w;
    return r;
}

/**
 * Sets a rigid body's angular velocity and recomputes its angular momentum to match.
 *
 * Stores newW as W, inverts the inverse inertia InvMOI (3x3, by adjugate over determinant) and sets the angular
 * momentum L to that inertia times W.
 *
 * @param newW  new angular velocity W
 */
void cRigidBody::setW(const t4Vector& newW)
{
    W = newW;
    t3Matrix invRot = InvMOI;
    invertCFF0(invRot);
    L = xformCFF0(invRot, this);
}
#endif

//100%
INCLUDE_ASM("object/rigidbody", updateImplicit__10cRigidBody);
#ifdef SKIP_ASM
// InvMOI * L, keeping L's w.
static inline t4Vector xformRM(cRigidBody* b)
{
    t4Vector r;
    float x = b->L.x;
    float y = b->L.y;
    float z = b->L.z;
    r.x = b->InvMOI.m[0] * x + b->InvMOI.m[3] * y + b->InvMOI.m[6] * z;
    r.y = b->InvMOI.m[1] * x + b->InvMOI.m[4] * y + b->InvMOI.m[7] * z;
    r.z = b->InvMOI.m[2] * x + b->InvMOI.m[5] * y + b->InvMOI.m[8] * z;
    r.w = b->L.w;
    return r;
}

/**
 * Recomputes a rigid body's velocities from its momenta.
 *
 * V (+0x80) = linear momentum (+0x20) times the inverse mass (+0x40); W (+0x90) = the world inverse inertia matrix
 * (InvMOI, 3x3 at +0x50) applied to the angular momentum (+0x30), keeping its w. Called after the inertia changes
 * (cRollerModifier::updateMOI) and after each simulation step.
 */
void cRigidBody::updateImplicit()
{
    V = P * InvM;
    W = xformRM(this);
}
#endif

//100%
INCLUDE_ASM("object/rigidbody", cRigidBody_stepMotion);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
#include "bx/math3d.h"
#include "replay/bxreplayframe.h"


// PORT: PS2-only VU0 inline asm (quaternion derivative 0.5 * (0, w) * q).
static inline void QuatDerivD340(t4vect& out, const t4vect& q, const t4vect& w)
{
    t4Vector r;
#if EE_INLINE_ASM
    __asm__(
        "qmtc2.ni   %3, $vf1\n"
        "lqc2       $vf4, %1\n"
        "lqc2       $vf5, %2\n"
        "vsuba.w    ACC, $vf0, $vf0\n"
        "vmsubx.w   $vf2, $vf0, $vf1x\n"
        "vmul.xyz   $vf7, $vf4, $vf5\n"
        "vmulw.xyz  $vf3, $vf5, $vf4w\n"
        "vopmula.xyz ACC, $vf5, $vf4\n"
        "vopmsub.xyz $vf6, $vf4, $vf5\n"
        "vmulax.w   ACC, $vf2, $vf7x\n"
        "vmadday.w  ACC, $vf2, $vf7y\n"
        "vmaddz.w   $vf8, $vf2, $vf7z\n"
        "vmulax.xyz ACC, $vf3, $vf1x\n"
        "vmaddx.xyz $vf8, $vf6, $vf1x\n"
        "sqc2       $vf8, %0\n"
        : "=m"(r)
        : "m"(q), "m"(w), "r"(0x3F000000)
        : "memory");
#else
    r.x = w.x * q.w * 0.5f + (w.y * q.z - q.y * w.z) * 0.5f;
    r.y = w.y * q.w * 0.5f + (w.z * q.x - q.z * w.x) * 0.5f;
    r.z = w.z * q.w * 0.5f + (w.x * q.y - q.x * w.y) * 0.5f;
    r.w = -0.5f * (q.x * w.x) + -0.5f * (q.y * w.y) + -0.5f * (q.z * w.z);
#endif /* EE_INLINE_ASM */
    out = r;
}

/**
 * Integrates a rigid body over one time step under a force and torque.
 *
 * Position (+0x0) += V (+0x80) * dt; the orientation quaternion (+0x10) += its derivative from W (+0x90) * dt and is
 * renormalised; the linear momentum (+0x20) += force * dt and the angular momentum (+0x30) += torque * dt.
 *
 * @param force  force applied over the step
 * @param torque  torque applied over the step
 * @param dt  time step
 */
void cRigidBody::stepMotion(const t4Vector& force, const t4Vector& torque, float dt)
{
    t4Vector step;
    Vec4ScaleOutCopy(step, V, dt);
    Pose.P += step;
    {
        t4Vector quatDeriv;
        QuatDerivD340(quatDeriv, Pose.Q, W);
        Vec4ScaleOutCopy(step, quatDeriv, dt);
    }
    Pose.Q.x += step.x;
    Pose.Q.y += step.y;
    Pose.Q.z += step.z;
    Pose.Q.w += step.w;
    Vec4NormalizeInPlace(Pose.Q);
    Vec4ScaleOutCopy(step, force, dt);
    P += step;
    Vec4ScaleOutCopy(step, torque, dt);
    L += step;
}
#endif

//100%
INCLUDE_ASM("object/rigidbody", cRigidBody_rigidImpact);
#ifdef SKIP_ASM
struct sRmRigid_D4A0 {
    t4Vector pos;        // 0x00
    char pad_0x10[0x30];
    float invMass;      // 0x40
    char pad_0x44[0xC];
    t3Matrix invI;      // 0x50
    char pad_0x74[0xC];
    t4Vector vel;        // 0x80
    t4Vector angVel;     // 0x90
};

static inline t4Vector MulID4A0(sRmRigid_D4A0* b, const t4Vector& v)
{
    t4Vector r;
    float x = v.x;
    float y = v.y;
    float z = v.z;
    r.x = b->invI.m[0] * x + b->invI.m[3] * y + b->invI.m[6] * z;
    r.y = b->invI.m[1] * x + b->invI.m[4] * y + b->invI.m[7] * z;
    r.z = b->invI.m[2] * x + b->invI.m[5] * y + b->invI.m[8] * z;
    r.w = v.w;
    return r;
}

static inline t4Vector PointVelD4A0(sRmRigid_D4A0* b, const t4Vector& p)
{
    return b->vel + Vec3Cross(b->angVel, p - b->pos);
}

/**
 * Resolves a rigid body's contact with a surface by friction and bounce impulses.
 *
 * With nonzero mu and a tangential point velocity above 0.001, applies a friction impulse against the sliding direction
 * (applyImpulse) and stops if the point now separates. Then applies the normal impulse -(1 + restitution) * normal
 * speed / (inverse mass + angular term) along n (applyImpulse).
 *
 * @param body  the rigid body
 * @param point  contact point
 * @param n  contact normal
 * @param restitution  elasticity
 * @param mu  friction coefficient
 */
extern "C" void cRigidBody_rigidImpact(sRmRigid_D4A0* body, t4Vector* point, t4Vector* n, float restitution, float mu)
{
    t4Vector arm = *point - body->pos;
    t4Vector vp = PointVelD4A0(body, *point);
    float normalVel = Vec4Dot(vp, *n);
    if (mu != 0.0f) {
        t4Vector tangentVel = vp - *n * normalVel;
        float len = Vec4Length(tangentVel);
        if (len > 0.001f) {
            t4Vector dir = tangentVel / len;
            float j = -mu * len / (body->invMass + Vec4Dot(dir, Vec3Cross(MulID4A0(body, Vec3Cross(arm, dir)), arm)));
            t4Vector imp = dir * j;
            ((cRigidBody*)body)->applyImpulse(arm, imp);
            vp = PointVelD4A0(body, *point);
            normalVel = Vec4Dot(vp, *n);
            if (normalVel > 0.0f) {
                return;
            }
        }
    }
    float j = -(restitution + 1.0f) * normalVel /
              (body->invMass + Vec4Dot(*n, Vec3Cross(MulID4A0(body, Vec3Cross(arm, *n)), arm)));
    t4Vector imp = *n * j;
    ((cRigidBody*)body)->applyImpulse(arm, imp);
}
#endif

//100%
INCLUDE_ASM("object/rigidbody", func_0035D908);
#ifdef SKIP_ASM
/**
 * Adds an impulse to the body: to its momentum, to its angular momentum by the lever @p arm, and to the velocities.
 *
 * @param arm  from the centre of mass to where the impulse acts
 * @param impulse  the change of momentum
 */
void cRigidBody::applyImpulse(const t4Vector& arm, const t4Vector& impulse)
{
    P += impulse;
    L += Vec3Cross(arm, impulse);
    V = P * InvM;
    W = xformRM(this);
}
#endif

//100%
INCLUDE_ASM("object/rigidbody", writeToReplayFrame__10cRigidBodyP14cBxReplayFrame);
#ifdef SKIP_ASM
/**
 * Writes a rigid body's state (its first 0x50 bytes: pose, momentum, inverse mass) to a replay frame.
 *
 * @param obj  the replay frame (On Tour cBxReplayFrame*)
 */
void cRigidBody::writeToReplayFrame(cBxReplayFrame* obj)
{
    obj->write((const char*)this, 80);
}
#endif

//100%
INCLUDE_ASM("object/rigidbody", readFromReplayFrame__10cRigidBodyP14cBxReplayFrame);
#ifdef SKIP_ASM
/**
 * Restores a rigid body's state from a replay frame.
 *
 * Reads 0x50 bytes (the momenta, pose and mass fields) straight into the body through the frame's virtual read
 * (slot 2). The counterpart of cRigidBody::writeToReplayFrame.
 *
 * @param obj  the replay frame to read from (On Tour data)
 */
void cRigidBody::readFromReplayFrame(cBxReplayFrame* obj)
{
    obj->read((char*)this, 80);
}
#endif
