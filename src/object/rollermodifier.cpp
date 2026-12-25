#include "vtable.h"
#include "common.h"
#include "minmax.h"
#include "vu0.h"
#include "object/effectmodifier.h"
#include "object/boostnode.h"
#include "object/deadfadenode.h"
#include "world/instancerecord.h"
#include "world/worldrecords.h"
#include "intersect/spheretree.h"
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
#include "object/transformmodifier.h"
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
#include "units.h"
#include "bx/bxutil.h"
#include "bx/memnew.h"
#include "bx/memory.h"
#include "bx/ps2main.h"
#include "render/lightman.h"
#include "util/objectinterface.h"
#include "bx/math3d.h"

//100%
INCLUDE_ASM("object/rollermodifier", __15cRollerModifierPC14tAddRollerDataPC14tIntersectInfoPC12tCollideInfo);
#ifdef SKIP_ASM

static inline void SetBits_DA70(unsigned int* w, unsigned int mask, unsigned int bits)
{
    *w = (*w & mask) | bits;
}

/**
 * Constructs a roller modifier: a rigid body that sends a hit object rolling.
 *
 * Takes the instance from the hit, copies its sphere tree, mass, elasticity, centre-of-mass offset and
 * inverse inertia (halved); starts at the instance's pose moved to the centre of mass; sets the contact
 * constants (elasticity 0.1, friction 0.4, stop speed 277.78, no drag), updates the instance's flag bits and
 * gives it its first kick with cRollerModifier::Collision().
 *
 * @param rdata  the roller data (On Tour tAddRollerData)
 * @param ii     the hit (On Tour tIntersectInfo*): its sphere tree and instance
 * @param ci     the collision (On Tour tCollideInfo*)
 */
cRollerModifier::cRollerModifier(const tAddRollerData* rdata, const tIntersectInfo* ii, const tCollideInfo* ci)
{
    Life = 0.0f;
    m_pInstance = ii->Inst;
    SphTree.operatorE(ii->SphTree);
    mMass = rdata->Mass;
    tSphTreeInfo* info = SphTree.treeInfo;
    mElast = rdata->Elast;
    setM(mMass);
    t4Vector offset;
    offset.x = info->centerOfMass[0];
    offset.y = info->centerOfMass[1];
    offset.z = info->centerOfMass[2];
    offset.w = 0.0f;
    COMOffset = offset;
    InvBodyMOI = info->invMomentOfInertia;
    InvBodyMOI.m[0] *= 0.5f;
    InvBodyMOI.m[1] *= 0.5f;
    InvBodyMOI.m[2] *= 0.5f;
    InvBodyMOI.m[3] *= 0.5f;
    InvBodyMOI.m[4] *= 0.5f;
    InvBodyMOI.m[5] *= 0.5f;
    InvBodyMOI.m[6] *= 0.5f;
    InvBodyMOI.m[7] *= 0.5f;
    InvBodyMOI.m[8] *= 0.5f;
    tPose x((const t4Matrix&)m_pInstance->m_fmTransform);
    {
        t4Vector rotated;
        QuatRotateOut(rotated, x.Q, COMOffset);
        offset = rotated;
        t4Vector shift;
        t4Vector rotatedAgain;
        QuatRotateOut(rotatedAgain, x.Q, offset);
        shift = rotatedAgain;
        x.P += shift;
    }
    Pose = x;
    tPose y = getBodyPose();
    QuatPosToMat4Volatile(&Transform, y.Q, y.P);
    updateMOI();
    updateImplicit();
    ContactElastic = 0.1f;
    ContactFriction = 0.4f;
    StopContactSpeed = kph2cps(10.0f);
    ViscousDrag = 0.0f;
    SetBits_DA70((unsigned int*)(&m_pInstance->m_iFlags), 0xFFFFFFDFu, 0x40);
    SetBits_DA70((unsigned int*)(&m_pInstance->m_iFlags), 0xFFFFFFFDu, 0x4);
    m_pInstance->m_iFlags |= 0x1;
    Collision(ci, ii);
}
#endif

//100%
INCLUDE_ASM("object/rollermodifier", Collision__15cRollerModifierPC12tCollideInfoPC14tIntersectInfo);
#ifdef SKIP_ASM
/**
 * Sets a roller's motion from a collision: a push along the hit direction plus an upward kick and a spin.
 *
 * Zeroes HitFrequency, sets V (and momentum P) to tc->dir * tc->len / 2 plus z = min(5000 / mMass + 100, 600),
 * so lighter bodies get a bigger kick, sets W (and L) to tc->up * 10, then stores mKineticEnergy = V.P + W.L.
 * On Tour's Collision also takes a tIntersectInfo*, which this body never reads.
 *
 * @param tc  collision info (On Tour tCollideInfo): direction at +0x10, up vector at +0x20, length at +0x30
 */
void cRollerModifier::Collision(const tCollideInfo* tc, const tIntersectInfo*)
{
    float addZ = 5000.0f / mMass + 100.0f;
    HitFrequency = 0.0f;
    if (addZ > 600.0f) {
        addZ = 600.0f;
    }
    setV(tc->Direct * tc->Vel / 2.0f + t4Vector(0.0f, 0.0f, addZ, 0.0f));
    setW(tc->Reflect * 10.0f);
    mKineticEnergy = getKineticEnergy();
}
#endif

//100%
INCLUDE_ASM("object/rollermodifier", __15cRollerModifierP14cBxReplayFrame);
#ifdef SKIP_ASM
void* cWorld_getPolyModelInfo(void* a, void* b) __asm__("getPolyModelInfo__6cWorldPC15tInstanceRecord");
extern "C" void SphereTree_TransformAbs(void* self, void* m, float scale);

/**
 * Constructs a roller modifier from a replay frame.
 *
 * Builds the bases (cTransformModifier_vtbl, then cRigidBody::cRigidBody and cRollerModifier_vtbl), constructs the
 * sphere tree, reads the rigid body (cRigidBody::readFromReplayFrame), 40 bytes of roller data and the instance through
 * the stream, attaches the instance's mesh sphere tree, restores the centre-of-mass offset and the halved body inertia
 * from the instance data, rebuilds Transform from the body pose, transforms the sphere tree and recomputes the inertia
 * (cRollerModifier::updateMOI, cRigidBody::updateImplicit).
 *
 * @param stream  replay stream to read from
 */
cRollerModifier::cRollerModifier(cBxReplayFrame* stream)
{
    cRigidBody::readFromReplayFrame(stream);
    stream->read((char*)&mKineticEnergy, 40);
    m_pInstance = stream->readReplayInstance();
    void* meshTree = ((tSphTreeList*)cWorld_getPolyModelInfo(cObjectInterface_getWorld(),
            m_pInstance))->getMeshTree(0);
    SphTree.operatorE((bxSphereTree*)meshTree);
    tSphTreeInfo* info = SphTree.treeInfo;
    t4Vector off;
    off.x = info->centerOfMass[0];
    off.y = info->centerOfMass[1];
    off.z = info->centerOfMass[2];
    off.w = 0.0f;
    COMOffset = off;
    InvBodyMOI = info->invMomentOfInertia;
    InvBodyMOI.m[0] *= 0.5f;
    InvBodyMOI.m[1] *= 0.5f;
    InvBodyMOI.m[2] *= 0.5f;
    InvBodyMOI.m[3] *= 0.5f;
    InvBodyMOI.m[4] *= 0.5f;
    InvBodyMOI.m[5] *= 0.5f;
    InvBodyMOI.m[6] *= 0.5f;
    InvBodyMOI.m[7] *= 0.5f;
    InvBodyMOI.m[8] *= 0.5f;
    tPose x = getBodyPose();
    QuatPosToMat4Volatile(&Transform, x.Q, x.P);
    SphereTree_TransformAbs(&SphTree, &Transform, 1.0f);
    updateMOI();
    updateImplicit();
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("object/rollermodifier", writeToReplayFrame__15cRollerModifierP14cBxReplayFrame);
#ifdef SKIP_ASM
/**
 * Writes the roller modifier to a replay frame: its rigid body (+0x30), the 0x28-byte cRollerNodeState (+0x4) and
 * Instance (+0xD0).
 *
 * The same order as On Tour's writeToReplayFrame (cRigidBody first, then the state, then the instance pointer with
 * slot 5).
 *
 * @param obj  the replay frame to write to (On Tour cBxReplayFrame* data)
 */
void cRollerModifier::writeToReplayFrame(cBxReplayFrame* obj)
{
    cRigidBody::writeToReplayFrame(obj);
    obj->write((const char*)&mKineticEnergy, 40);
    obj->writeReplayInstance((const tInstanceRecord*)m_pInstance);
}
#endif

//100%
INCLUDE_ASM("object/rollermodifier", updateMOI__15cRollerModifier);
#ifdef SKIP_ASM
// The 3x3 rotation part of a 4x4 matrix.
static inline t3Matrix Get33_E248(const t4Matrix& m)
{
    t3Matrix r;
    r.m[0] = ((float (*)[4])&m.row[0])[0][0];
    r.m[1] = ((float (*)[4])&m.row[0])[0][1];
    r.m[2] = ((float (*)[4])&m.row[0])[0][2];
    r.m[3] = ((float (*)[4])&m.row[0])[1][0];
    r.m[4] = ((float (*)[4])&m.row[0])[1][1];
    r.m[5] = ((float (*)[4])&m.row[0])[1][2];
    r.m[6] = ((float (*)[4])&m.row[0])[2][0];
    r.m[7] = ((float (*)[4])&m.row[0])[2][1];
    r.m[8] = ((float (*)[4])&m.row[0])[2][2];
    return r;
}

static inline void Transpose33_E248(t3Matrix& m)
{
    float t;
    t = m.m[1]; m.m[1] = m.m[3]; m.m[3] = t;
    t = m.m[2]; m.m[2] = m.m[6]; m.m[6] = t;
    t = m.m[5]; m.m[5] = m.m[7]; m.m[7] = t;
}

// r = b * a (a applied first).
static inline t3Matrix Mul33_E248(const t3Matrix& a, const t3Matrix& b)
{
    t3Matrix r;
    r.m[0] = a.m[0] * b.m[0] + a.m[3] * b.m[1] + a.m[6] * b.m[2];
    r.m[3] = a.m[0] * b.m[3] + a.m[3] * b.m[4] + a.m[6] * b.m[5];
    r.m[6] = a.m[0] * b.m[6] + a.m[3] * b.m[7] + a.m[6] * b.m[8];
    r.m[1] = a.m[1] * b.m[0] + a.m[4] * b.m[1] + a.m[7] * b.m[2];
    r.m[4] = a.m[1] * b.m[3] + a.m[4] * b.m[4] + a.m[7] * b.m[5];
    r.m[7] = a.m[1] * b.m[6] + a.m[4] * b.m[7] + a.m[7] * b.m[8];
    r.m[2] = a.m[2] * b.m[0] + a.m[5] * b.m[1] + a.m[8] * b.m[2];
    r.m[5] = a.m[2] * b.m[3] + a.m[5] * b.m[4] + a.m[8] * b.m[5];
    r.m[8] = a.m[2] * b.m[6] + a.m[5] * b.m[7] + a.m[8] * b.m[8];
    return r;
}

// r = I * a, with I the body inertia (passed through its owner so each element is an offset from it).
static inline t3Matrix MulI_E248(const t3Matrix& a, const cRollerModifier* body)
{
    t3Matrix r;
    r.m[0] = a.m[0] * body->InvBodyMOI.m[0] + a.m[3] * body->InvBodyMOI.m[1] + a.m[6] * body->InvBodyMOI.m[2];
    r.m[3] = a.m[0] * body->InvBodyMOI.m[3] + a.m[3] * body->InvBodyMOI.m[4] + a.m[6] * body->InvBodyMOI.m[5];
    r.m[6] = a.m[0] * body->InvBodyMOI.m[6] + a.m[3] * body->InvBodyMOI.m[7] + a.m[6] * body->InvBodyMOI.m[8];
    r.m[1] = a.m[1] * body->InvBodyMOI.m[0] + a.m[4] * body->InvBodyMOI.m[1] + a.m[7] * body->InvBodyMOI.m[2];
    r.m[4] = a.m[1] * body->InvBodyMOI.m[3] + a.m[4] * body->InvBodyMOI.m[4] + a.m[7] * body->InvBodyMOI.m[5];
    r.m[7] = a.m[1] * body->InvBodyMOI.m[6] + a.m[4] * body->InvBodyMOI.m[7] + a.m[7] * body->InvBodyMOI.m[8];
    r.m[2] = a.m[2] * body->InvBodyMOI.m[0] + a.m[5] * body->InvBodyMOI.m[1] + a.m[8] * body->InvBodyMOI.m[2];
    r.m[5] = a.m[2] * body->InvBodyMOI.m[3] + a.m[5] * body->InvBodyMOI.m[4] + a.m[8] * body->InvBodyMOI.m[5];
    r.m[8] = a.m[2] * body->InvBodyMOI.m[6] + a.m[5] * body->InvBodyMOI.m[7] + a.m[8] * body->InvBodyMOI.m[8];
    return r;
}

/**
 * Rotates the roller's body-space inverse inertia into world space for its rigid body.
 *
 * Turns the body's orientation quaternion (+0x40) into a rotation R and stores R * InvBodyMOI * R^T (InvBodyMOI at
 * +0x280) as the rigid body's InvMOI (+0x80), ready for cRigidBody::updateImplicit.
 */
void cRollerModifier::updateMOI()
{
    t4Matrix rotMat4;
    QuatToMat4Volatile(rotMat4, Pose.Q);
    t3Matrix rot;
    t3Matrix rotT;
    rotT = Get33_E248(rotMat4);
    rot = rotT;
    Transpose33_E248(rotT);
    InvMOI = Mul33_E248(MulI_E248(rot, this), rotT);
}
#endif

//100%
INCLUDE_ASM("object/rollermodifier", getBodyPose__C15cRollerModifier);
#ifdef SKIP_ASM
// PORT: PS2-only VU0 inline asm (dst = v rotated by quaternion q).
static inline void vu0QuatRotToRM(t4vect& dst, const t4vect& q, const t4vect& v)
{
#if EE_INLINE_ASM
    __asm__(
        "lqc2      $vf4, %1\n"
        "lqc2      $vf5, %2\n"
        "vsub.w    $vf8, $vf8, $vf8\n"
        "vopmula.xyz ACC, $vf4, $vf5\n"
        "vopmsub.xyz $vf6, $vf5, $vf4\n"
        "vopmula.xyz ACC, $vf4, $vf6\n"
        "vopmsub.xyz $vf7, $vf6, $vf4\n"
        "vmulaw.xyz ACC, $vf5, $vf0w\n"
        "vmaddaw.xyz ACC, $vf6, $vf4w\n"
        "vmaddaw.xyz ACC, $vf6, $vf4w\n"
        "vmaddaw.xyz ACC, $vf7, $vf0w\n"
        "vmaddw.xyz $vf8, $vf7, $vf0w\n"
        "sqc2      $vf8, %0\n"
        : "=m"(dst)
        : "m"(q), "m"(v));
#else
    float diff = q.y * v.z - v.y * q.z;
    float prod = diff * q.w;
    float diff1 = q.x * v.y - v.x * q.y;
    float diff2 = q.z * v.x - v.z * q.x;
    float diff3 = q.y * diff1 - diff2 * q.z;
    float prod1 = diff2 * q.w;
    float diff4 = q.z * diff - diff1 * q.x;
    float prod2 = diff1 * q.w;
    float diff5 = q.x * diff2 - diff * q.y;
    float dst_x = v.x + prod + prod + diff3 + diff3;
    float dst_y = v.y + prod1 + prod1 + diff4 + diff4;
    float dst_z = v.z + prod2 + prod2 + diff5 + diff5;
    float dst_w = 0.0f;
    dst.x = dst_x;
    dst.y = dst_y;
    dst.z = dst_z;
    dst.w = dst_w;
#endif /* EE_INLINE_ASM */
}

/**
 * Returns the pose of the roller's model: the rigid body's pose shifted back by the centre-of-mass offset.
 *
 * Copies the body's pose (+0x30: position, orientation quaternion at +0x40), rotates the centre-of-mass offset
 * (+0x2B0) by the orientation, negates it, rotates that by the pose's orientation again and adds it to the
 * position. On Tour does the same two rotations.
 *
 * @return the pose (position and orientation quaternion)
 */
tPose cRollerModifier::getBodyPose() const
{
    tPose pose = Pose;
    t4Vector negatedCom;
    t4Vector rotatedCom;
    t4Vector comOffset;
    t4Vector posDelta;
    t4Vector poseOffset;
    vu0QuatRotToRM(comOffset, Pose.Q, COMOffset);
    rotatedCom = comOffset;
    Vec4ScaleOutNoClobber(comOffset, rotatedCom, -1.0f);
    negatedCom = comOffset;
    vu0QuatRotToRM(poseOffset, pose.Q, negatedCom);
    posDelta = poseOffset;
    pose.P += posDelta;
    return pose;
}
#endif

//100%
INCLUDE_ASM("object/rollermodifier", update__15cRollerModifier);
#ifdef SKIP_ASM
/**
 * Runs the roller for one frame.
 *
 * Once its energy is gone, or after 10 seconds, it lies still (Life 11) and, from 16 on, sinks into the snow. Until
 * then the snow slows it, the more the more often it has touched the ground of late and the longer it rolls; gravity
 * pulls it; and the world stops it (collideWorld).
 */
void cRollerModifier::update()
{
    Life += 1.0f / 60.0f;
    if (Life >= 11.0f) {
        if (Life >= 16.0f) {
            translateMe(t4Vector(0.0f, 0.0f, -10.0f, 0.0f));
            getBodyPose().matrix(Transform);
            SphereTree_TransformAbs(&SphTree, &Transform, 1.0f);
        }
        return;
    }
    const float kSmooth = 0.05f;
    const float kMinEnergy = 10000.0f;
    mKineticEnergy = (1.0f - kSmooth) * mKineticEnergy + kSmooth * getKineticEnergy() / getM();
    if (mKineticEnergy < kMinEnergy || Life >= 10.0f) {
        Life = 11.0f;
        setP(t4Vector(0.0f, 0.0f, 0.0f, 0.0f));
        setL(t4Vector(0.0f, 0.0f, 0.0f, 0.0f));
        return;
    }
    const float kGravity = -980.0f;
    float kHitDecay = 1.0f / 6.0f;
    HitFrequency *= 1.0f - kHitDecay;
    float drag = bracket(0.0f, HitFrequency * 10.0f, 2.0f);
    drag *= Life * 2.0f + 1.0f;
    t4Vector force = t4Vector(0.0f, 0.0f, kGravity / getInvM(), 0.0f) - getP() * drag;
    t4Vector torque = t4Vector(0.0f, 0.0f, 0.0f, 0.0f) - getL() * drag;
    stepMotion(force, torque, 1.0f / 60.0f);
    updateMOI();
    updateImplicit();
    getBodyPose().matrix(Transform);
    SphereTree_TransformAbs(&SphTree, &Transform, 1.0f);
    collideWorld();
    getBodyPose().matrix(Transform);
}
#endif

//100%
INCLUDE_ASM("object/rollermodifier", updateRootTransform__15cRollerModifier);
#ifdef SKIP_ASM
/**
 * Does nothing: the roller modifier's updateRootTransform has an empty body.
 */
void cRollerModifier::updateRootTransform()
{
}
#endif

//100%
INCLUDE_ASM("object/rollermodifier", translateMe__15cRollerModifierRC8t4Vector);
#ifdef SKIP_ASM
extern "C" void SphereTree_MoveOffset(void* p, const t4Vector* d);

/**
 * Moves the roller by an offset: its rigid body's position and its collision sphere tree.
 *
 * Adds @p off to the body position (+0x30) and shifts the sphere tree (+0xE0) by the same amount with
 * SphereTree_MoveOffset. cRollerModifier::collideWorld uses it to push the roller out of what it hit.
 *
 * @param off  the offset (On Tour off)
 */
void cRollerModifier::translateMe(const t4Vector& off)
{
    Vec4AddInPlaceSplitNoClobberNoReorder(Pose.P, off);
    SphereTree_MoveOffset(&SphTree, &off);
}
#endif

//100%
INCLUDE_ASM("object/rollermodifier", collideWorld__15cRollerModifier);
#ifdef SKIP_ASM
extern "C" float GetResolution__C10SphereTree(void* self);
extern void cRigidBody_rigidImpact_EDC8(void* self, void* hit, void* normal, float a, float b) __asm__("cRigidBody_rigidImpact");

struct sHitEDC8 {
    t4Vector pos;        // 0x00
    t4Vector normal;     // 0x10
    float pad20[8];
    float dist;         // 0x40
    int pad44[3];
    char* obj;          // 0x50
    char* tri;          // 0x54
    int pad58[10];
    sHitEDC8() {}
} __attribute__((aligned(16)));

/**
 * Resolves a roller's contact with the world for this frame (cRollerModifier::update calls it directly).
 *
 * Queries the Nash grid with the roller's sphere tree. If it penetrates, it is pushed out along the normal
 * (depth + 2) and its linear and angular motion is damped to 97.5 %. If the contact point is moving into the
 * surface, a contact impulse is applied (inelastic below the stop speed), HitFrequency grows by 1/60 and a
 * Life above 5 is set to 10.
 */
void cRollerModifier::collideWorld()
{
    sHitEDC8 hit;
    cWorldSphTree tree(&SphTree, true);
    float zeroF = 0.0f;
    float overlap = ((cBXNash*)cObjectInterface_getNash())->terrainIntersect1(tree, *(tIntersectInfo*)&hit,
                                                                              (tIntHint*)&RollerHint);
    overlap -= GetResolution__C10SphereTree((char*)&SphTree);
    if (zeroF < overlap) {
        t4Vector push = hit.normal * (overlap + 2.0f);
        translateMe(push);
        float k = 0.975f;
        setL(L * k);
        setV(V * k);
        float dp = Vec4Dot(V + Vec3Cross(W, hit.pos - Pose.P),
                hit.normal);
        if (dp < zeroF) {
            float lim = StopContactSpeed;
            float len = Vec4Length(V);
            float elastic = ContactElastic;
            float friction = ContactFriction;
            if (len < lim)
                elastic = zeroF;
            cRigidBody_rigidImpact_EDC8((cRigidBody*)this, &hit, &hit.normal, elastic, friction);
            HitFrequency += 1.0f / 60.0f;
            if (5.0f < Life)
                Life = 10.0f;
        }
    }
}
#endif
