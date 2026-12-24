#include "common.h"
#include "vu0.h"
#include "animation/rideranimbase.h"
#include "ai/rider.h"
#include "animation/animmodel.h"
#include "vtable.h"
#include "ui/uithing.h"
#include "bx/math3d.h"
#include "visualfx/visualeffectsman.h"
#include "visualfx/lensfx.h"
#include "visualfx/splashfx.h"
#include "ai/riderhandler.h"
#include "main/game.h"
#include "main/ssxapp.h"
#include "visualfx/attachedemitterfx.h"
#include "render/particle.h"
#include "camera/camera.h"
#include "fe/ferider.h"
#include "worldpainter/worldpainterquery.h"
#include "ai/rideranim.h"
#include "bx/mathconst.h"
#include "bx/memnew.h"
#include "bx/memory.h"
#include "util/objectinterface.h"

#ifdef SKIP_ASM
#include "visualfx/powerupfx_shared.h"
#endif

#ifdef SKIP_ASM
extern int D_004A3AFC;
// A bone matrix as cAttachedEmitterFX_update (below) reads it; cPunchFX_update uses t4Matrix.
struct sMat_1150 {
    t4Vector r[4];
};

// The same copy on cAttachedEmitterFX_update's matrix view.
static inline void CopyMat_1150(sMat_1150* dst, sMat_1150* src) { CopyMat_1150((t4Matrix*)dst, (t4Matrix*)src); }

// PORT: float bit-pattern random number in [0,1) (seed reused as float storage).
static inline float randf_1150()
{
    D_004A3AFC = ((D_004A3AFC * 0x18FCD + 0xE9507C) & 0x7FFFFF) | 0x3F800000;
    return *(float*)&D_004A3AFC - 1.0f;
}

static inline float randRange_1150(float lo, float hi)
{
    return lo + (hi - lo) * randf_1150();
}
#endif

//100%
INCLUDE_ASM("visualfx/attachedemitterfx", cAttachedDynamicEmitter_cAttachedDynamicEmitter);
#ifdef SKIP_ASM
/**
 * Constructs an attached dynamic emitter (0x210 bytes, "cAttachedDynamicEmitter").
 *
 * Runs the cBaseClass_DynamicEmitter constructor, then installs the subclass vtable cAttachedDynamicEmitter_vtbl
 * and zeroes the attach-bone index (mBoneIndex), the stopped flag (mStopped) and the pulse phase (mPhase).
 * cAttachedEmitterFX_createEmitter is its only caller.
 */
cAttachedDynamicEmitter::cAttachedDynamicEmitter() : mBoneIndex(0), mStopped(0), mPhase(0.0f)
{
}
#endif

//100%
INCLUDE_ASM("visualfx/attachedemitterfx", _$_23cAttachedDynamicEmitter);
#ifdef SKIP_ASM
/**
 * Destroys an attached dynamic emitter: restores its vtable cAttachedDynamicEmitter_vtbl, then runs the base
 * destructor, which gets the g++ destructor flags and frees the object when bit 0 is set (slot 4 of
 * cAttachedDynamicEmitter_vtbl).
 */
cAttachedDynamicEmitter::~cAttachedDynamicEmitter()
{
}
#endif

//100%
INCLUDE_ASM("visualfx/attachedemitterfx", cAttachedEmitterFX_loadEmitterTypes);
#ifdef SKIP_ASM
/**
 * Allocates and fills the shared attached-emitter type table cAttachedEmitterFX::mEmitterDataArray.
 *
 * Takes 5440 bytes (20 records of 0x110) through operator new[] tagged "AttachedEmitterTypeData", then fills types 0 to
 * 9 (cAttachedEmitterFX_fillEmitterTypes0To9) and 10 to 19 (cAttachedEmitterFX_fillEmitterTypes10To19). cAttachedEmitterFX_init calls it when the first attached-emitter FX object is
 * set up.
 */
void cAttachedEmitterFX::loadEmitterTypes() {
    cAttachedEmitterFX::mEmitterDataArray = (tAttachedEmitterTypeData*)(char*)operator_new(5440,
            "AttachedEmitterTypeData", 0, 0);
    cAttachedEmitterFX::fillEmitterTypes0To9();
    cAttachedEmitterFX::fillEmitterTypes10To19();
}
#endif

//100%
INCLUDE_ASM("visualfx/attachedemitterfx", cAttachedEmitterFX_freeEmitterTypes);
#ifdef SKIP_ASM
extern "C" void func_002F8FF8__FPv();
extern "C" void func_002FA5F8__FPv();

/**
 * Frees the shared attached-emitter type table cAttachedEmitterFX::mEmitterDataArray and clears the pointer.
 *
 * Calls the two empty hooks func_002F8FF8__FPv and func_002FA5F8__FPv first and frees only a non-null table.
 * _$_18cAttachedEmitterFX calls it when the last attached-emitter FX object is destroyed.
 */
void cAttachedEmitterFX::freeEmitterTypes() {
    func_002F8FF8__FPv();
    func_002FA5F8__FPv();
    if (cAttachedEmitterFX::mEmitterDataArray != 0) {
        cMemMan_free(cAttachedEmitterFX::mEmitterDataArray);
    }
    cAttachedEmitterFX::mEmitterDataArray = 0;
}
#endif

//100%
INCLUDE_ASM("visualfx/attachedemitterfx", cAttachedEmitterFX_cAttachedEmitterFX);
#ifdef SKIP_ASM
/**
 * Constructs an attached-emitter FX object for an in-game rider.
 *
 * The attached-emitter FX object (0xA8 bytes, "AttachedEmitterFX", visualfx/attachedemitterfx.h): the bone lookup,
 * 10 emitter slots, model, cRider or front-end rider, the spread flag and the vtable cAttachedEmitterFX_vtbl.
 *
 * g++ stores the vtable; the body clears mModel and mFERider, stores @p rider as mRider, then sets the object up with
 * init. The cRider constructor builds one into mAttachedEmitterFX.
 *
 * @param rider  the owning cRider
 */
cAttachedEmitterFX::cAttachedEmitterFX(cRider* rider)
{
    mModel = 0;
    mFERider = 0;
    mRider = rider;
    init();
}
#endif

//100%
INCLUDE_ASM("visualfx/attachedemitterfx", cAttachedEmitterFX_cAttachedEmitterFX1);
#ifdef SKIP_ASM
/**
 * Constructs an attached-emitter FX object for a front-end rider.
 *
 * Like the cRider constructor, but mRider stays 0 and @p feRider goes to mFERider; after the set-up (init) it also
 * clears the spread flag (clearDisableSnowTrailSpray). The front-end rider builds one at its +0xC70.
 *
 * @param feRider  the owning front-end rider
 */
cAttachedEmitterFX::cAttachedEmitterFX(cFERider* feRider)
{
    mModel = 0;
    mRider = 0;
    mFERider = feRider;
    init();
    clearDisableSnowTrailSpray();
}
#endif

//100%
INCLUDE_ASM("visualfx/attachedemitterfx", cAttachedEmitterFX_init);
#ifdef SKIP_ASM
/**
 * Sets up an attached-emitter FX object: counts it in and empties its 10 emitter slots (mEmitters).
 *
 * The first instance (the count cAttachedEmitterFX::mInstanceCount still 0) loads the shared type table with
 * cAttachedEmitterFX_loadEmitterTypes; the count then goes up by one.
 *
 */
void cAttachedEmitterFX::init()
{
    if (cAttachedEmitterFX::mInstanceCount == 0) {
        cAttachedEmitterFX::loadEmitterTypes();
    }
    cAttachedEmitterFX::mInstanceCount += 1;
    for (int i = 9; i >= 0; i--)
        mEmitters[i] = 0;
}
#endif

//100%
INCLUDE_ASM("visualfx/attachedemitterfx", _$_18cAttachedEmitterFX);
#ifdef SKIP_ASM
/**
 * Destroys an attached-emitter FX object: deletes its emitters and, with the last instance, the type table.
 *
 * Slot 1 of the vtable cAttachedEmitterFX_vtbl (g++ restores the vptr first). Drops the instance count
 * cAttachedEmitterFX::mInstanceCount and calls cAttachedEmitterFX_freeEmitterTypes when it reaches 0, then deletes
 * every emitter in mEmitters through its virtual destructor and clears the slot (g++ frees the object when bit 0 of
 * its flags is set).
 */
cAttachedEmitterFX::~cAttachedEmitterFX()
{
    int remaining = cAttachedEmitterFX::mInstanceCount - 1;
    cAttachedEmitterFX::mInstanceCount = remaining;
    if (remaining == 0) {
        cAttachedEmitterFX::freeEmitterTypes();
    }
    for (int i = 0; i < 10; i++) {
        delete mEmitters[i];
        mEmitters[i] = 0;
    }
}
#endif

//100%
INCLUDE_ASM("visualfx/attachedemitterfx", cAttachedEmitterFX_setModel);
#ifdef SKIP_ASM
/**
 * Gives an attached-emitter FX object its model (mModel) and clears mBonesLookedUp.
 *
 * The next update (cAttachedEmitterFX_update) then finds the bones again in the new model (cAttachedEmitterFX_lookUpBones). The front-end rider
 * calls it with its new cAnimModel.
 *
 * @param model  the cAnimModel the emitters follow
 */
void cAttachedEmitterFX::setModel(cAnimModel* model)
{
    mModel = model;
    mBonesLookedUp = 0;
}
#endif

//100%
INCLUDE_ASM("visualfx/attachedemitterfx", cAttachedEmitterFX_clearDisableSnowTrailSpray);
#ifdef SKIP_ASM
/**
 * Clears an attached-emitter FX object's spread flag (mDisableSnowTrailSpray).
 *
 * cAttachedEmitterFX_update clears the flag at the start of every update and sets it while an emitter sits on attach point 25.
 * cRider's reset paths and cAttachedEmitterFX_cAttachedEmitterFX1 call this.
 *
 */
void cAttachedEmitterFX::clearDisableSnowTrailSpray()
{
    mDisableSnowTrailSpray = 0;
}
#endif

//100%
INCLUDE_ASM("visualfx/attachedemitterfx", cAttachedEmitterFX_update);
#ifdef SKIP_ASM
// FAKEMATCH: one local `side` carries 75.0f into both bone-23/24 arms (assigned in each, so loop.c never treats it as a
// movable and each arm loads the constant inline, as retail does); plain form (`ox + 75.0f` / `ox - 75.0f`) 95.54
// UNPOSITIONED. Byte-identical and behaves like the plain form; landed marked under the 2026-11-14 ruling (portable,
// behaviour-preserving steering only); replace it when an honest spelling matches.
struct sObj_22C8;
extern "C" void cAttachedEmitterFX_lookUpBones(sObj_22C8* self);
extern "C" float perlinNoise(int n, float x);
extern "C" void cBaseClass_DynamicEmitter_updateBASE(void* fx, t4Vector* pos, t4Vector* vel, int withVel, float dt);

// Emitter parameters (an emitter's +0x20C).
struct sFxParams_1A08 {
    char pad0[0xD8];
    float velScale;         // 0xD8: rider velocity factor
    float nrmScale;         // 0xDC: ground normal factor
    float nrmSpeedScale;    // 0xE0: ground normal factor, times speed
    float offX;             // 0xE4: offset from the bone
    float offY;             // 0xE8
    float offZ;             // 0xEC
    float dirX;             // 0xF0: extra velocity in bone space
    float dirY;             // 0xF4
    float dirZ;             // 0xF8
    float minSpeed;         // 0xFC: km/h (x 27.78 = units/s)
    float maxSpeed;         // 0x100
    float chance;           // 0x104
    float pulse;            // 0x108
    float pulseRate;        // 0x10C
};

struct sFxEmit_1A08 {
    char pad0[0x200];
    int bone;               // 0x200: index into the owner's bone handles
    int off;                // 0x204
    float phase;            // 0x208
    sFxParams_1A08* params; // 0x20C
};

struct sFxVE_1A08 {
    short delta;
    short index;
    t4Vector* (*fn)(void*);
};

// Same object as sObj_22C8 (cAttachedEmitterFX_lookUpBones fills ready/h).
// cAttachedEmitterFX (visualfx/attachedemitterfx.h) under its member names.
struct sFxMgr_1A08 {
    int mBonesLookedUp;             // 0x00
    int mBoneIndices[26];           // 0x04: bone handles
    sFxEmit_1A08* mEmitters[10];    // 0x6C
    char* mModel;                   // 0x94 (cAnimModel*)
#if RETAIL_VTABLES
    char* mRider;                   // 0x98 (cRider*)
#else
    cRider* mRider;                 // 0x98
#endif /* RETAIL_VTABLES */
    int mFERider;                   // 0x9C
    int mDisableSnowTrailSpray;     // 0xA0
};

// PORT: PS2-only VU0 inline asm (4-component vector length).
static inline float len_1A08(const t4Vector& v)
{
#if EE_INLINE_ASM
    float r;
    int t;
    __asm__(
        "lqc2      $vf3, %2\n"
        "vaddw.x   $vf6, $vf0, $vf0w\n"
        "vmul.xyzw $vf4, $vf3, $vf3\n"
        "vadday.x  ACC, $vf4, $vf4y\n"
        "vmaddaz.x ACC, $vf6, $vf4z\n"
        "vmaddw.x  $vf4, $vf6, $vf4w\n"
        "vsqrt     Q, $vf4x\n"
        "vwaitq\n"
        "cfc2.ni   %1, $vi22\n"
        "mtc1      %1, %0\n"
        : "=f"(r), "=&r"(t)
        : "m"(v));
    return r;
#else
    float r;
    r = __builtin_sqrtf(v.x * v.x + v.y * v.y + v.z * v.z + v.w * v.w);
    return r;
#endif /* EE_INLINE_ASM */
}

// PORT: PS2-only VU0 inline asm (vector * scalar).
static inline t4Vector scale_1A08(const t4Vector& v, float s)
{
#if EE_INLINE_ASM
    t4Vector r;
    int t;
    __asm__(
        "mfc1      %1, %3\n"
        "lqc2      $vf4, %2\n"
        "qmtc2.ni  %1, $vf3\n"
        "vmulx.xyzw $vf5, $vf4, $vf3x\n"
        "sqc2      $vf5, %0\n"
        : "=m"(r), "=&r"(t)
        : "m"(v), "f"(s)
        : "memory");
    return r;
#else
    t4Vector r;
    r.x = v.x * s;
    r.y = v.y * s;
    r.z = v.z * s;
    r.w = v.w * s;
    return r;
#endif /* EE_INLINE_ASM */
}

// PORT: PS2-only VU0 inline asm (a + b).
static inline t4Vector add_1A08(const t4Vector& a, const t4Vector& b)
{
#if EE_INLINE_ASM
    t4Vector r;
    __asm__(
        "lqc2      $vf3, %1\n"
        "lqc2      $vf4, %2\n"
        "vadd.xyzw $vf5, $vf3, $vf4\n"
        "sqc2      $vf5, %0\n"
        : "=m"(r)
        : "m"(a), "m"(b)
        : "memory");
    return r;
#else
    t4Vector r;
    r.x = a.x + b.x;
    r.y = a.y + b.y;
    r.z = a.z + b.z;
    r.w = a.w + b.w;
    return r;
#endif /* EE_INLINE_ASM */
}

// PORT: PS2-only VU0 inline asm (a += b).
static inline void addEq_1A08(t4Vector& a, const t4Vector& b)
{
#if EE_INLINE_ASM
    __asm__(
        "lqc2      $vf3, %0\n"
        "lqc2      $vf4, %1\n"
        "vadd.xyzw $vf5, $vf3, $vf4\n"
        "sqc2      $vf5, %0\n"
        : "+m"(a)
        : "m"(b)
        : "memory");
#else
    a.x += b.x;
    a.y += b.y;
    a.z += b.z;
    a.w += b.w;
#endif /* EE_INLINE_ASM */
}

// PORT: PS2-only VU0 inline asm (matrix * vector).
static inline t4Vector mul_1A08(const sMat_1150& m, const t4Vector& v)
{
#if EE_INLINE_ASM
    t4Vector r;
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
        : "r"(&m), "m"(v)
        : "memory");
    return r;
#else
    t4Vector r;
    r.x = m.r[0].x * v.x + m.r[1].x * v.y + m.r[2].x * v.z + m.r[3].x * v.w;
    r.y = m.r[0].y * v.x + m.r[1].y * v.y + m.r[2].y * v.z + m.r[3].y * v.w;
    r.z = m.r[0].z * v.x + m.r[1].z * v.y + m.r[2].z * v.z + m.r[3].z * v.w;
    r.w = m.r[0].w * v.x + m.r[1].w * v.y + m.r[2].w * v.z + m.r[3].w * v.w;
    return r;
#endif /* EE_INLINE_ASM */
}

static inline t4Vector groundNormal_1A08(char* rider)
{
    return *(t4Vector*)(rider + 0x370);
}

static inline t4Vector bonePos_1A08(char* model, int i)
{
    return *(t4Vector*)(*(char**)(model + 0x30) + (i << 6) + 0x30);
}

/**
 * Updates an attached-emitter FX object's emitters: moves each to its bone and decides whether it emits.
 *
 * Looks the bones up first if needed (cAttachedEmitterFX_lookUpBones). The rider's velocity (cRider virtual getVelocity) and
 * mGroundNormal give the motion (zero velocity and +Z without a rider); speed is the velocity's length. For each used
 * slot of the 10, the emitter (type record at its +0x20C) emits only when it is not stopped (+0x204) and the speed lies
 * between the record's minimum and maximum (km/h times 27.78); a chance below 0.99 can veto it at random, and a pulse
 * below 0.99 advances the emitter's phase (+0x208, by rate / 60, wrapping at 4) and vetoes it while (perlinNoise(3,
 * phase) + 1) / 2 exceeds the pulse.
 *
 * The position is the bone's translation (model +0x30 matrices) plus the record's offset scaled by the model's scale
 * (+0x140..+0x148) and turned by the bone matrix; attach points 23 and 24 add +75 and -75 to x, and point 25 adds a
 * random -85..85 to x and -14..14 to z and sets the spread flag (mDisableSnowTrailSpray). An emitting update passes
 * velocity * velocity factor + normal * normal factor + normal * speed factor * speed, plus the record's direction
 * turned by the bone; cBaseClass_DynamicEmitter_updateBASE runs with dt 1/60 either way (no velocity and enable 0 when
 * not emitting).
 */
#if RETAIL_VTABLES
extern "C" void cAttachedEmitterFX_update(sFxMgr_1A08* self)
{
    if (self->mBonesLookedUp == 0)
        cAttachedEmitterFX_lookUpBones((sObj_22C8*)self);
    t4Vector vel = t4vect_Zero;
    self->mDisableSnowTrailSpray = 0;
    t4Vector nrm;
    nrm.x = 0.0f;
    nrm.y = 0.0f;
    nrm.z = 1.0f;
    nrm.w = 1.0f;
    if (self->mRider != 0) {
#else
/**
 * The host form of the update above: it reads the effect through cAttachedEmitterFX's members, where the PS2 side
 * reads it through its retail layout view sFxMgr_1A08.
 */
extern "C" void cAttachedEmitterFX_update(cAttachedEmitterFX* self)
{
    if (self->mBonesLookedUp == 0)
        self->lookUpBones();
    t4Vector vel = t4vect_Zero;
    self->mDisableSnowTrailSpray = 0;
    t4Vector nrm;
    nrm.x = 0.0f;
    nrm.y = 0.0f;
    nrm.z = 1.0f;
    nrm.w = 1.0f;
    if (self->mRider != 0) {
#endif /* RETAIL_VTABLES */
#if RETAIL_VTABLES
        char* sub = self->mRider + 0x6C0;
        sFxVE_1A08* vt = *(sFxVE_1A08**)sub;
        vel = *vt[2].fn(vthis(sub, vt[2]));
        nrm = groundNormal_1A08(self->mRider);
#else
        vel = *self->mRider->getVelocity();
        nrm = self->mRider->mGroundNormal;
#endif /* RETAIL_VTABLES */
    }
#if RETAIL_VTABLES
    float speed = len_1A08(vel);
    for (int i = 0; i < 10; i++) {
        int emit = 0;
        if (self->mEmitters[i] == 0)
            continue;
        sFxParams_1A08* typeData = self->mEmitters[i]->params;
        if (self->mEmitters[i]->off == 0 && typeData->minSpeed * 27.77777862548828f <= speed
            && speed <= typeData->maxSpeed * 27.77777862548828f)
            emit = 1;
        if (typeData->chance < 0.99f && typeData->chance < randf_1150())
            emit = 0;
        if (typeData->pulse < 0.99f) {
            self->mEmitters[i]->phase += typeData->pulseRate * 0.01666666753590107f;
            if (self->mEmitters[i]->phase >= 4.0f)
                self->mEmitters[i]->phase -= 4.0f;
            if (typeData->pulse < (perlinNoise(3, self->mEmitters[i]->phase) + 1.0f) * 0.5f)
                emit = 0;
        }
        t4Vector pos = bonePos_1A08(self->mModel, self->mBoneIndices[self->mEmitters[i]->bone]);
        {
            float ox = typeData->offX;
            float oy = typeData->offY;
            float oz = typeData->offZ;
            t4Vector off;
            off.x = ox;
            off.y = oy;
            off.z = oz;
            off.w = 1.0f;
            int which = self->mEmitters[i]->bone;
            float side;
            if (which == 25) {
                self->mDisableSnowTrailSpray = 1;
                float rx = randRange_1150(-85.0f, 85.0f);
                float rz = randRange_1150(-14.0f, 14.0f);
                off.x = ox + rx;
                off.z = oz + rz;
            } else if (which == 23) {
                side = 75.0f;
                off.x = ox + side;
            } else if (which == 24) {
                side = 75.0f;
                off.x = ox - side;
            }
            off.x *= *(float*)(self->mModel + 0x140);
            off.y *= *(float*)(self->mModel + 0x144);
            off.z *= *(float*)(self->mModel + 0x148);
            if (off.x != 0.0f || off.y != 0.0f || off.z != 0.0f) {
                sMat_1150 boneMatrix;
                CopyMat_1150(&boneMatrix,
                             &(*(sMat_1150**)(self->mModel + 0x30))[self->mBoneIndices[self->mEmitters[i]->bone]]);
                boneMatrix.r[3] = t4vect_Zero;
                off = mul_1A08(boneMatrix, off);
                addEq_1A08(pos, off);
            }
        }
        if (emit) {
            t4Vector emitVel = add_1A08(add_1A08(scale_1A08(vel, typeData->velScale), scale_1A08(nrm, typeData->nrmScale)),
                                    scale_1A08(scale_1A08(nrm, typeData->nrmSpeedScale), speed));
            if (typeData->dirX != 0.0f || typeData->dirY != 0.0f || typeData->dirZ != 0.0f) {
                sMat_1150 boneMatrix;
                CopyMat_1150(&boneMatrix,
                             &(*(sMat_1150**)(self->mModel + 0x30))[self->mBoneIndices[self->mEmitters[i]->bone]]);
                boneMatrix.r[3] = t4vect_Zero;
                float dx = typeData->dirX;
                float dy = typeData->dirY;
                float dz = typeData->dirZ;
                t4Vector dir;
                dir.x = dx;
                dir.y = dy;
                dir.z = dz;
                dir.w = 1.0f;
                dir = mul_1A08(boneMatrix, dir);
                addEq_1A08(emitVel, dir);
            }
            cBaseClass_DynamicEmitter_updateBASE(self->mEmitters[i], &pos, &emitVel, 1, 0.01666666753590107f);
        } else {
            cBaseClass_DynamicEmitter_updateBASE(self->mEmitters[i], &pos, 0, 0, 0.01666666753590107f);
        }
    }
}
#else
    float speed = len_1A08(vel);
    for (int i = 0; i < 10; i++) {
        int emit = 0;
        if (self->mEmitters[i] == 0)
            continue;
        // createEmitter builds every slot as a cAttachedDynamicEmitter.
        cAttachedDynamicEmitter* emitter = static_cast<cAttachedDynamicEmitter*>(self->mEmitters[i]);
        tAttachedEmitterTypeData* typeData = static_cast<tAttachedEmitterTypeData*>(emitter->mTypeData);
        if (emitter->mStopped == 0 && typeData->minSpeed * 27.77777862548828f <= speed
            && speed <= typeData->maxSpeed * 27.77777862548828f)
            emit = 1;
        if (typeData->chance < 0.99f && typeData->chance < randf_1150())
            emit = 0;
        if (typeData->pulse < 0.99f) {
            emitter->mPhase += typeData->pulseRate * 0.01666666753590107f;
            if (emitter->mPhase >= 4.0f)
                emitter->mPhase -= 4.0f;
            if (typeData->pulse < (perlinNoise(3, emitter->mPhase) + 1.0f) * 0.5f)
                emit = 0;
        }
        const t4Matrix* bone = &self->mModel->SkelMatrices[self->mBoneIndices[emitter->mBoneIndex]];
        t4Vector pos = bone->row[3];
        {
            float ox = typeData->offX;
            float oy = typeData->offY;
            float oz = typeData->offZ;
            t4Vector off;
            off.x = ox;
            off.y = oy;
            off.z = oz;
            off.w = 1.0f;
            int which = emitter->mBoneIndex;
            float side;
            if (which == 25) {
                self->mDisableSnowTrailSpray = 1;
                float rx = randRange_1150(-85.0f, 85.0f);
                float rz = randRange_1150(-14.0f, 14.0f);
                off.x = ox + rx;
                off.z = oz + rz;
            } else if (which == 23) {
                side = 75.0f;
                off.x = ox + side;
            } else if (which == 24) {
                side = 75.0f;
                off.x = ox - side;
            }
            off.x *= self->mModel->ScaleVect.x;
            off.y *= self->mModel->ScaleVect.y;
            off.z *= self->mModel->ScaleVect.z;
            if (off.x != 0.0f || off.y != 0.0f || off.z != 0.0f) {
                t4Matrix boneMatrix;
                CopyMat_1150(&boneMatrix, bone);
                boneMatrix.row[3] = t4vect_Zero;
                off = Mat4MulVec(&boneMatrix, off);
                addEq_1A08(pos, off);
            }
        }
        if (emit) {
            t4Vector emitVel = add_1A08(add_1A08(scale_1A08(vel, typeData->velScale),
                                                 scale_1A08(nrm, typeData->nrmScale)),
                                        scale_1A08(scale_1A08(nrm, typeData->nrmSpeedScale), speed));
            if (typeData->dirX != 0.0f || typeData->dirY != 0.0f || typeData->dirZ != 0.0f) {
                t4Matrix boneMatrix;
                CopyMat_1150(&boneMatrix, bone);
                boneMatrix.row[3] = t4vect_Zero;
                float dx = typeData->dirX;
                float dy = typeData->dirY;
                float dz = typeData->dirZ;
                t4Vector dir;
                dir.x = dx;
                dir.y = dy;
                dir.z = dz;
                dir.w = 1.0f;
                dir = Mat4MulVec(&boneMatrix, dir);
                addEq_1A08(emitVel, dir);
            }
            cBaseClass_DynamicEmitter_updateBASE(emitter, &pos, &emitVel, 1, 0.01666666753590107f);
        } else {
            cBaseClass_DynamicEmitter_updateBASE(emitter, &pos, 0, 0, 0.01666666753590107f);
        }
    }
}
#endif /* RETAIL_VTABLES */
#endif

//100%
INCLUDE_ASM("visualfx/attachedemitterfx", cAttachedEmitterFX_render);
#ifdef SKIP_ASM
/**
 * Renders an attached-emitter FX object's emitters with cDynamicEmitter_render.
 *
 * Each used slot of the 10 (mEmitters) is drawn only when mRider is on screen (mIsOnScreen) or mFERider is shown
 * (mVisible). The draw layer is 7, or for a front-end rider its mDrawLayer + 1, or 22 when that layer is negative.
 * cRider's cRider_renderAttachedEmitterFX and cFERider_render call it.
 */
void cAttachedEmitterFX::render()
{
    int i;
    for (i = 0; i < 10; i++) {
        if (mEmitters[i] != 0) {
            int level = 7;
            if (mFERider != 0)
                level = (mFERider->mDrawLayer < 0) ? 22 : mFERider->mDrawLayer + 1;
            cFERider* feRider = mFERider;
            if ((mRider != 0 && mRider->mIsOnScreen != 0) || (feRider != 0 && feRider->mVisible != 0))
                ((cDynamicEmitter*)mEmitters[i])->render(level);
        }
    }
}
#endif

//100%
INCLUDE_ASM("visualfx/attachedemitterfx", cAttachedEmitterFX_createEmitter);
#ifdef SKIP_ASM
/**
 * Creates an attached dynamic emitter of a type on a bone in the first free emitter slot.
 *
 * Builds it with cMemMan_alloc(528, "cAttachedDynamicEmitter") and cAttachedDynamicEmitter_cAttachedDynamicEmitter, stores @p boneIndex as its bone (+0x200),
 * clears its stopped flag (+0x204) and points it (+0x20C) at type record @p typeIndex of
 * cAttachedEmitterFX::mEmitterDataArray (0x110 bytes each), then
 * calls its virtual setupEmitter (slot 3) with that record and the emitter's current seed (m_emitter.SeedX0) and its
 * virtual reset (slot 2). The bolt-on FX code (cBoltOnFXInterface_createEntry) calls it.
 *
 * @param typeIndex  the emitter type (record index in cAttachedEmitterFX::mEmitterDataArray)
 * @param boneIndex  the attach point (index into the 26 bone indices)
 * @return the slot index (0-9), or -1 when all 10 slots are used
 */
int cAttachedEmitterFX::createEmitter(int typeIndex, int boneIndex)
{
    cBaseClass_DynamicEmitter** slot = mEmitters;
    int i;
    for (i = 0; i < 10; i++, slot++) {
        if (*slot == 0) {
            cAttachedDynamicEmitter* n = new ("cAttachedDynamicEmitter", 0, 0) cAttachedDynamicEmitter;
            char* typeData = (char*)cAttachedEmitterFX::mEmitterDataArray + typeIndex * 272;
            *slot = n;
            ((cAttachedDynamicEmitter*)*slot)->mBoneIndex = boneIndex;
            ((cAttachedDynamicEmitter*)*slot)->mStopped = 0;
            ((cAttachedDynamicEmitter*)*slot)->mTypeData = typeData;
            cAttachedDynamicEmitter* emitter = (cAttachedDynamicEmitter*)*slot;
            emitter->setupEmitter((tParticleData*)emitter->mTypeData, emitter->m_emitter.SeedX0);
            (*slot)->reset();
            return i;
        }
    }
    return -1;
}
#endif

//100%
INCLUDE_ASM("visualfx/attachedemitterfx", cAttachedEmitterFX_deleteEmitter);
#ifdef SKIP_ASM
/**
 * Deletes the emitter in one slot of an attached-emitter FX object and clears the slot.
 *
 * A used slot's emitter is destroyed through its virtual destructor (slot 4) with flags 3 (destroy and free). The
 * bolt-on FX code calls it to release its entries.
 *
 * @param idx  the slot index (0-9)
 */
void cAttachedEmitterFX::deleteEmitter(int idx)
{
    delete mEmitters[idx];
    mEmitters[idx] = 0;
}
#endif

//100%
INCLUDE_ASM("visualfx/attachedemitterfx", cAttachedEmitterFX_stopEmitter);
#ifdef SKIP_ASM
/**
 * Stops the emitter in one slot from emitting: sets its stopped flag (mStopped) to 1.
 *
 * cAttachedEmitterFX_update then updates it with emission off. No retail code calls it.
 *
 * @param emitterIndex  the slot index (0-9); the slot must be used
 */
void cAttachedEmitterFX::stopEmitter(int emitterIndex)
{
    // the slots hold cAttachedDynamicEmitters (cAttachedEmitterFX_createEmitter)
    ((cAttachedDynamicEmitter*)mEmitters[emitterIndex])->mStopped = 1;
}
#endif

//100%
INCLUDE_ASM("visualfx/attachedemitterfx", cAttachedEmitterFX_resumeEmitter);
#ifdef SKIP_ASM
/**
 * Lets the emitter in one slot emit again: clears its stopped flag (mStopped).
 *
 * The counterpart of cAttachedEmitterFX_stopEmitter. No retail code calls it.
 *
 * @param emitterIndex  the slot index (0-9); the slot must be used
 */
void cAttachedEmitterFX::resumeEmitter(int emitterIndex)
{
    // the slots hold cAttachedDynamicEmitters (cAttachedEmitterFX_createEmitter)
    ((cAttachedDynamicEmitter*)mEmitters[emitterIndex])->mStopped = 0;
}
#endif

//100%
INCLUDE_ASM("visualfx/attachedemitterfx", cAttachedEmitterFX_disableEmitter);
#ifdef SKIP_ASM
/**
 * Disables the emitter in one slot: clears its m_enabled.
 *
 * No retail code calls it.
 *
 * @param emitterIndex  the slot index (0-9); the slot must be used
 */
void cAttachedEmitterFX::disableEmitter(int emitterIndex)
{
    mEmitters[emitterIndex]->m_enabled = 0;
}
#endif

//100%
INCLUDE_ASM("visualfx/attachedemitterfx", cAttachedEmitterFX_enableEmitter);
#ifdef SKIP_ASM
/**
 * Enables the emitter in one slot: sets its m_enabled to 1.
 *
 * The counterpart of cAttachedEmitterFX_disableEmitter. No retail code calls it.
 *
 * @param emitterIndex  the slot index (0-9); the slot must be used
 */
void cAttachedEmitterFX::enableEmitter(int emitterIndex)
{
    mEmitters[emitterIndex]->m_enabled = 1;
}
#endif

//100%
INCLUDE_ASM("visualfx/attachedemitterfx", cAttachedEmitterFX_lookUpBones);
#ifdef SKIP_ASM
/**
 * Looks up the 26 attach-point bone indices of an attached-emitter FX object's model and marks them found.
 *
 * Indices 0-21 come from model part 0 with cAnimModel_getBoneSkelIndex: head, neck, upper/middle/lower spine, hips,
 * then the left arm (clavicle, bicep, bicep twist, forearm, hand), the right arm, the left leg (thigh, shin, foot) and
 * the right leg. Indices 22-25 are all "board_childg" in part 1 (the board); the update offsets 23 and 24 along x and
 * spreads 25 at random. Sets mBonesLookedUp; cAttachedEmitterFX_update calls it on demand.
 */
void cAttachedEmitterFX::lookUpBones()
{
    mBoneIndices[0] = mModel->getBoneSkelIndex(0, "head");
    mBoneIndices[1] = mModel->getBoneSkelIndex(0, "neck");
    mBoneIndices[2] = mModel->getBoneSkelIndex(0, "upperspine");
    mBoneIndices[3] = mModel->getBoneSkelIndex(0, "middlespine");
    mBoneIndices[4] = mModel->getBoneSkelIndex(0, "lowerspine");
    mBoneIndices[5] = mModel->getBoneSkelIndex(0, "hips");
    mBoneIndices[6] = mModel->getBoneSkelIndex(0, "clavicleleft");
    mBoneIndices[7] = mModel->getBoneSkelIndex(0, "bicepleft");
    mBoneIndices[8] = mModel->getBoneSkelIndex(0, "biceptwistleft");
    mBoneIndices[9] = mModel->getBoneSkelIndex(0, "forearmleft");
    mBoneIndices[10] = mModel->getBoneSkelIndex(0, "handleft");
    mBoneIndices[11] = mModel->getBoneSkelIndex(0, "clavicleright");
    mBoneIndices[12] = mModel->getBoneSkelIndex(0, "bicepright");
    mBoneIndices[13] = mModel->getBoneSkelIndex(0, "biceptwistright");
    mBoneIndices[14] = mModel->getBoneSkelIndex(0, "forearmright");
    mBoneIndices[15] = mModel->getBoneSkelIndex(0, "handright");
    mBoneIndices[16] = mModel->getBoneSkelIndex(0, "thighleft");
    mBoneIndices[17] = mModel->getBoneSkelIndex(0, "shinleft");
    mBoneIndices[18] = mModel->getBoneSkelIndex(0, "footleft");
    mBoneIndices[19] = mModel->getBoneSkelIndex(0, "thighright");
    mBoneIndices[20] = mModel->getBoneSkelIndex(0, "shinright");
    mBoneIndices[21] = mModel->getBoneSkelIndex(0, "footright");
    mBoneIndices[22] = mModel->getBoneSkelIndex(1, "board_childg");
    mBoneIndices[23] = mModel->getBoneSkelIndex(1, "board_childg");
    mBoneIndices[24] = mModel->getBoneSkelIndex(1, "board_childg");
    mBoneIndices[25] = mModel->getBoneSkelIndex(1, "board_childg");
    for (int i = 0; i < 26; i++) {
        // NOTE: empty in retail (likely a compiled-out per-handle assert)
    }
    mBonesLookedUp = 1;
}
#endif
