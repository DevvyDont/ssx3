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
#include "bx/memnew.h"
#include "bx/memory.h"
#include "bx/ps2main.h"
#include "render/lightman.h"
#include "util/objectinterface.h"
#include "bx/math3d.h"

#ifdef SKIP_ASM
extern "C" void cRigidBody_updateImplicit(cRigidBody* self);
extern "C" void cRigidBody_writeToReplayFrame(cRigidBody* self, cBxReplayFrame* obj);
#endif

//100%
INCLUDE_ASM("object/rollermodifier", cRollerModifier_cRollerModifier);
#ifdef SKIP_ASM
void* cRigidBody_cRigidBody(void* self) __asm__("cRigidBody_cRigidBody__FPv");
extern "C" void __10SphereTree(void* p);
extern "C" void* bxSphereTree_operatorE(void* self, void* src);
extern "C" void cRollerModifier_updateMOI(cRollerModifier* self);

extern "C" void* cRollerModifier_Collision_DA70(void* self, void* a1, void* a2) __asm__("cRollerModifier_Collision");


extern "C" tPose tPose_tPose(void* m);

struct sV4c_DA70 {
    float x, y, z, w;
    sV4c_DA70(float ax, float ay, float az, float aw) : x(ax), y(ay), z(az), w(aw) {}
} __attribute__((aligned(16)));

static inline void SetBits_DA70(unsigned int* w, unsigned int mask, unsigned int bits)
{
    *w = (*w & mask) | bits;
}

#if RETAIL_VTABLES
/**
 * Constructs a roller modifier: a rigid body that sends a hit object rolling.
 *
 * Takes the instance from the hit, copies its sphere tree, mass, elasticity, centre-of-mass offset and
 * inverse inertia (halved); starts at the instance's pose moved to the centre of mass; sets the contact
 * constants (elasticity 0.1, friction 0.4, stop speed 277.78, no drag), updates the instance's flag bits and
 * gives it its first kick with cRollerModifier_Collision().
 *
 * @param rdata  the roller data (On Tour tAddRollerData): mass at +0x4, elasticity at +0x8
 * @param ii     the hit (On Tour tIntersectInfo*): sphere tree at +0x48, instance at +0x50
 * @param ci     the collision (On Tour tCollideInfo*)
 * @return self
 */
extern "C" char* cRollerModifier_cRollerModifier(cRollerModifier* self, tAddRollerData* rdata, tIntersectInfo* ii, char* ci)
{
    float* timing = (float*)(&self->mKineticEnergy);
    *(void***)self = cTransformModifier_vtbl;
    cRigidBody_cRigidBody(&self->Pose);
    *(void***)self = cRollerModifier_vtbl;
    __10SphereTree(&self->SphTree);
    self->Life = 0.0f;
    self->m_pInstance = ii->Inst;
    bxSphereTree_operatorE(&self->SphTree, ii->SphTree);
    self->mMass = rdata->Mass;
    tSphTreeInfo* info = self->SphTree.treeInfo;
    self->mElast = rdata->Elast;
    self->InvM = 1.0f / timing[1];
    t4Vector offset;
    offset.x = info->centerOfMass[0];
    offset.y = info->centerOfMass[1];
    offset.z = info->centerOfMass[2];
    offset.w = 0.0f;
    self->COMOffset = offset;
    self->InvBodyMOI = info->invMomentOfInertia;
    self->InvBodyMOI.m[0] *= 0.5f;
    self->InvBodyMOI.m[1] *= 0.5f;
    self->InvBodyMOI.m[2] *= 0.5f;
    self->InvBodyMOI.m[3] *= 0.5f;
    self->InvBodyMOI.m[4] *= 0.5f;
    self->InvBodyMOI.m[5] *= 0.5f;
    self->InvBodyMOI.m[6] *= 0.5f;
    self->InvBodyMOI.m[7] *= 0.5f;
    self->InvBodyMOI.m[8] *= 0.5f;
    tPose x = tPose_tPose(&self->m_pInstance->m_fmTransform);
    {
        t4Vector rotated;
        QuatRotateOut(rotated, x.Q, self->COMOffset);
        offset = rotated;
        t4Vector shift;
        t4Vector rotatedAgain;
        QuatRotateOut(rotatedAgain, x.Q, offset);
        shift = rotatedAgain;
        Vec4AddInPlaceSplit(x.P, shift);
    }
    *(&self->Pose) = x;
    tPose y = self->getBodyPose();
    QuatPosToMat4Volatile(&self->Transform, y.Q, y.P);
    self->updateMOI();
    cRigidBody_updateImplicit((cRigidBody*)&self->Pose);
    self->ContactElastic = 0.1f;
    self->ContactFriction = 0.4f;
    self->StopContactSpeed = kph2cps(10.0f);
    self->ViscousDrag = 0.0f;
    SetBits_DA70((unsigned int*)(&self->m_pInstance->m_iFlags), 0xFFFFFFDFu, 0x40);
    SetBits_DA70((unsigned int*)(&self->m_pInstance->m_iFlags), 0xFFFFFFFDu, 0x4);
    self->m_pInstance->m_iFlags |= 0x1;
    cRollerModifier_Collision_DA70(((char*)self), ci, ii);
    return ((char*)self);
}
#else
/**
 * Constructs a roller modifier: a rigid body that sends a hit object rolling.
 *
 * Takes the instance from the hit, copies its sphere tree, mass, elasticity, centre-of-mass offset and
 * inverse inertia (halved); starts at the instance's pose moved to the centre of mass; sets the contact
 * constants (elasticity 0.1, friction 0.4, stop speed 277.78, no drag), updates the instance's flag bits and
 * gives it its first kick with cRollerModifier_Collision(). The rigid body part has an empty constructor.
 *
 * @param rdata  the roller data (On Tour tAddRollerData)
 * @param ii     the hit (On Tour tIntersectInfo*): its sphere tree and instance
 * @param ci     the collision (On Tour tCollideInfo*)
 */
cRollerModifier::cRollerModifier(tAddRollerData* rdata, tIntersectInfo* ii, tCollideInfo* ci)
{
    __10SphereTree(&SphTree);
    Life = 0.0f;
    m_pInstance = ii->Inst;
    SphTree.operatorE(ii->SphTree);
    mMass = rdata->Mass;
    tSphTreeInfo* info = SphTree.treeInfo;
    mElast = rdata->Elast;
    InvM = 1.0f / mMass;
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
    tPose x = tPose_tPose(&m_pInstance->m_fmTransform);
    {
        t4Vector rotated;
        QuatRotateOut(rotated, x.Q, COMOffset);
        offset = rotated;
        t4Vector shift;
        t4Vector rotatedAgain;
        QuatRotateOut(rotatedAgain, x.Q, offset);
        shift = rotatedAgain;
        Vec4AddInPlaceSplit(x.P, shift);
    }
    Pose = x;
    tPose y = getBodyPose();
    QuatPosToMat4Volatile(&Transform, y.Q, y.P);
    updateMOI();
    cRigidBody_updateImplicit((cRigidBody*)&Pose);
    ContactElastic = 0.1f;
    ContactFriction = 0.4f;
    StopContactSpeed = kph2cps(10.0f);
    ViscousDrag = 0.0f;
    SetBits_DA70((unsigned int*)(&m_pInstance->m_iFlags), 0xFFFFFFDFu, 0x40);
    SetBits_DA70((unsigned int*)(&m_pInstance->m_iFlags), 0xFFFFFFFDu, 0x4);
    m_pInstance->m_iFlags |= 0x1;
    cRollerModifier_Collision_DA70(this, ci, ii);
}
#endif /* RETAIL_VTABLES */
#endif
#if !RETAIL_VTABLES
/**
 * Host build: retail's constructor under its C name, for the C caller (cMoveNode's add-roller path).
 *
 * @param self  memory for the modifier
 * @param rdata  the roller data
 * @param ii  the hit
 * @param ci  the collision
 * @return the roller modifier (@p self)
 */
extern "C" char* cRollerModifier_cRollerModifier(cRollerModifier* self, tAddRollerData* rdata, tIntersectInfo* ii,
                                                 char* ci)
{
    return (char*)new (self) cRollerModifier(rdata, ii, (tCollideInfo*)ci);
}
#endif /* !RETAIL_VTABLES */

//100%
INCLUDE_ASM("object/rollermodifier", cRollerModifier_Collision);
#ifdef SKIP_ASM
// A t4Vector built from its four components.
struct t4VectorInit : public t4Vector {
    t4VectorInit(float ax, float ay, float az, float aw)
    {
        x = ax;
        y = ay;
        z = az;
        w = aw;
    }
};

struct cRigidBody_DDE8 {
    char pad_0x00[0x20];
    t4Vector P;         // 0x20
    t4Vector L;         // 0x30
    float InvM;             // 0x40
    char pad_0x44[0x3C];
    t4Vector V;         // 0x80
    t4Vector W;         // 0x90
    float getInvM() const { return InvM; }
    void setW(const t4Vector& w) __asm__("cRigidBody_setW");
};

struct cTransformModifier_DDE8 {
    void* vptr;             // 0x00
};

struct cRollerNodeState_DDE8 {
    float mKineticEnergy;   // 0x04 in cRollerModifier
    float mMass;            // 0x08
    float mElast;           // 0x0C
    float ViscousDrag;      // 0x10
    float ContactElastic;   // 0x14
    float ContactFriction;  // 0x18
    float StopContactSpeed; // 0x1C
    float Life;             // 0x20
    float Radius;           // 0x24
    float HitFrequency;     // 0x28
};

// On Tour (debug DWARF): cRollerModifier : cTransformModifier (+0), cRollerNodeState (+4), cRigidBody (+0x30).
struct cRollerModifier_DDE8 : public cTransformModifier_DDE8, public cRollerNodeState_DDE8, public cRigidBody_DDE8 {
    // On Tour has this as cRigidBody::setV; in SSX 3 the P/V stores are this-relative while InvM goes
    // through the cRigidBody base pointer, so here it lives in the derived class.
    void setV(const t4Vector& v)
    {
        P = Vec4Div(v, getInvM());
        V = v;
    }
    void Collision(const tCollideInfo* tc) __asm__("cRollerModifier_Collision");
};

/**
 * Sets a roller's motion from a collision: a push along the hit direction plus an upward kick and a spin.
 *
 * Zeroes HitFrequency, sets V (and momentum P) to tc->dir * tc->len / 2 plus z = min(5000 / mMass + 100, 600),
 * so lighter bodies get a bigger kick, sets W (and L) to tc->up * 10, then stores mKineticEnergy = V.P + W.L.
 * On Tour's Collision also takes a tIntersectInfo*, which this body never reads.
 *
 * @param tc  collision info (On Tour tCollideInfo): direction at +0x10, up vector at +0x20, length at +0x30
 */
// PORT: the unit declares cRollerModifier_Collision(void*) for its caller; this is the method (On Tour: cRollerModifier::Collision).
void cRollerModifier_DDE8::Collision(const tCollideInfo* tc)
{
    float addZ = 5000.0f / mMass + 100.0f;
    HitFrequency = 0.0f;
    if (addZ > 600.0f) {
        addZ = 600.0f;
    }
    setV(Vec4Add(Vec4Div(Vec4Scale(tc->Direct, tc->Vel), 2.0f),
                 t4VectorInit(0.0f, 0.0f, addZ, 0.0f)));
    setW(Vec4Scale(tc->Reflect, 10.0f));
    mKineticEnergy = Vec4Dot(V, P) + Vec4Dot(W, L);
}
#endif

//100%
INCLUDE_ASM("object/rollermodifier", cRollerModifier_cRollerModifier1);
#ifdef SKIP_ASM
void* cWorld_getPolyModelInfo(void* a, void* b) __asm__("cWorld_getPolyModelInfo__FPvT0");
extern "C" void SphereTree_TransformAbs(void* self, void* m, float scale);




struct sRmSrcDF70 {
    char pad_0x00[0x2C];
    float x, y, z;          // 0x2C
    char pad_0x38[0x5C - 0x38];
    t3Matrix rot;       // 0x5C
};


/**
 * Constructs a roller modifier from a replay frame.
 *
 * Builds the bases (cTransformModifier_vtbl, then cRigidBody_cRigidBody and cRollerModifier_vtbl), constructs the
 * sphere tree, reads the rigid body (cRigidBody_readFromReplayFrame), 40 bytes of roller data and the instance through
 * the stream, attaches the instance's mesh sphere tree, restores the centre-of-mass offset and the halved body inertia
 * from the instance data, rebuilds Transform from the body pose, transforms the sphere tree and recomputes the inertia
 * (cRollerModifier_updateMOI, cRigidBody_updateImplicit).
 *
 * @param stream  replay stream to read from
 * @return self
 */
cRollerModifier* cRollerModifier::cRollerModifier1(cBxReplayFrame* stream)
{
#if RETAIL_VTABLES
    VPTR_AT(this, 0) = cTransformModifier_vtbl;
    cRigidBody_cRigidBody(((char*)&Pose));
    VPTR_AT(this, 0) = cRollerModifier_vtbl;
    __10SphereTree(((char*)&SphTree));
    ((cRigidBody*)(((char*)&Pose)))->readFromReplayFrame(stream);
    stream->read((char*)&mKineticEnergy, 40);
    m_pInstance = stream->readReplayInstance();
    void* meshTree = ((tSphTreeList*)cWorld_getPolyModelInfo(cObjectInterface_getWorld(),
            m_pInstance))->getMeshTree(0);
    bxSphereTree_operatorE(((char*)&SphTree), meshTree);
    sRmSrcDF70* src = ((sRmSrcDF70*)SphTree.treeInfo);
    t4Vector off;
    off.x = src->x;
    off.y = src->y;
    off.z = src->z;
    off.w = 0.0f;
    COMOffset = off;
    InvBodyMOI = src->rot;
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
    SphereTree_TransformAbs(((char*)&SphTree), &Transform, 1.0f);
    updateMOI();
    cRigidBody_updateImplicit((cRigidBody*)&Pose);
    return this;
#else
    return new (this) cRollerModifier(stream);
#endif /* RETAIL_VTABLES */
}
#endif
#if !RETAIL_VTABLES
/**
 * Host build: the constructor retail's cRollerModifier1 is the out-of-line form of. Constructs the sphere tree, reads
 * the rigid body, 40 bytes of roller data and the instance from the stream, attaches the instance's mesh sphere tree,
 * restores the centre-of-mass offset and the halved body inertia from its tree data, rebuilds Transform from the body
 * pose, transforms the sphere tree and recomputes the inertia. The rigid body part has an empty constructor.
 *
 * @param stream  replay stream to read from
 */
cRollerModifier::cRollerModifier(cBxReplayFrame* stream)
{
    __10SphereTree(&SphTree);
    cRigidBody* body = (cRigidBody*)&Pose;
    body->readFromReplayFrame(stream);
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
    body->updateImplicit();
}
#endif /* !RETAIL_VTABLES */

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("object/rollermodifier", cRollerModifier_writeToReplayFrame);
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
    cRigidBody_writeToReplayFrame((cRigidBody*)(&Pose), obj);
    obj->write((const char*)&mKineticEnergy, 40);
    obj->writeReplayInstance((const tInstanceRecord*)m_pInstance);
}
#endif

//100%
INCLUDE_ASM("object/rollermodifier", cRollerModifier_updateMOI);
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
 * +0x280) as the rigid body's InvMOI (+0x80), ready for cRigidBody_updateImplicit.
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
INCLUDE_ASM("object/rollermodifier", cRollerModifier_getBodyPose);
#ifdef SKIP_ASM
// PORT: PS2-only VU0 inline asm (dst = v rotated by quaternion q).
static inline void vu0QuatRotToRM(t4Vector& dst, const t4Vector& q, const t4Vector& v)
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
    Vec4AddInPlaceSplitNoClobber(pose.P, posDelta);
    return pose;
}
#endif

INCLUDE_ASM("object/rollermodifier", cRollerModifier_update);

//100%
INCLUDE_ASM("object/rollermodifier", cRollerModifier_updateRootTransform__FPv);
#ifdef SKIP_ASM
/**
 * Does nothing: the roller modifier's updateRootTransform has an empty body.
 */
void cRollerModifier::updateRootTransform()
{
}
#endif

//100%
INCLUDE_ASM("object/rollermodifier", cRollerModifier_translateMe);
#ifdef SKIP_ASM
extern "C" void SphereTree_MoveOffset(void* p, const t4Vector* d);

/**
 * Moves the roller by an offset: its rigid body's position and its collision sphere tree.
 *
 * Adds @p off to the body position (+0x30) and shifts the sphere tree (+0xE0) by the same amount with
 * SphereTree_MoveOffset. cRollerModifier_collide uses it to push the roller out of what it hit.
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
INCLUDE_ASM("object/rollermodifier", cRollerModifier_collide);
#ifdef SKIP_ASM
extern "C" float SphereTree_GetResolution(void* self);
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



// The momentum of a velocity: v / InvM.
static inline t4Vector toDirEDC8(cRigidBody* b, const t4Vector& v)
{
    return Vec4DivNoClobber(v, b->InvM);
}

static inline t4Vector xformEDC8(cRollerModifier* rollerModifier)
{
    t4Vector o;
    float x = rollerModifier->L.x;
    float y = rollerModifier->L.y;
    float z = rollerModifier->L.z;
    o.x = rollerModifier->InvMOI.m[0] * x + rollerModifier->InvMOI.m[3] * y + rollerModifier->InvMOI.m[6] * z;
    o.y = rollerModifier->InvMOI.m[1] * x + rollerModifier->InvMOI.m[4] * y + rollerModifier->InvMOI.m[7] * z;
    o.z = rollerModifier->InvMOI.m[2] * x + rollerModifier->InvMOI.m[5] * y + rollerModifier->InvMOI.m[8] * z;
    o.w = rollerModifier->L.w;
    return o;
}

static inline void setPosEDC8(cRollerModifier* rollerModifier, const t4Vector& v)
{
    rollerModifier->L = v;
    rollerModifier->W = xformEDC8(rollerModifier);
}

static inline void setOutDirEDC8(cRollerModifier* rollerModifier, const t4Vector& v)
{
    rollerModifier->P = toDirEDC8((cRigidBody*)&rollerModifier->Pose, v);
    rollerModifier->V = v;
}

/**
 * Resolves a roller's contact with the world for this frame (cRollerModifier_update calls it directly).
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
    overlap -= SphereTree_GetResolution((char*)&SphTree);
    if (zeroF < overlap) {
        t4Vector push = Vec4Scale(hit.normal, overlap + 2.0f);
        translateMe(push);
        float k = 0.975f;
        setPosEDC8((this), Vec4Scale(L, k));
        setOutDirEDC8((this), Vec4Scale(V, k));
        float dp = Vec4Dot(Vec4AddNoClobber(V, Vec3CrossNoClobber(W, Vec4SubNoClobber(hit.pos, Pose.P))),
                hit.normal);
        if (dp < zeroF) {
            float lim = StopContactSpeed;
            float len = Vec4Length(V);
            float elastic = ContactElastic;
            float friction = ContactFriction;
            if (len < lim)
                elastic = zeroF;
            cRigidBody_rigidImpact_EDC8((cRollerModifier*)&Pose, &hit, &hit.normal, elastic, friction);
            HitFrequency += 1.0f / 60.0f;
            if (5.0f < Life)
                Life = 10.0f;
        }
    }
}
#endif
