#include "common.h"
#include "eeasm.h"
#include "bx/math3d.h"
#include "util/surfprop.h"
#include "render/particle.h"
#include "ai/rider.h"
#include "vtable.h"
#include "bx/appman.h"
#include "ai/riderhandler.h"
#include "animation/animmodel.h"
#include "render/ps2graphicsman.h"
#include "main/game.h"
#include "main/ssxapp.h"

//100%
INCLUDE_ASM("visualfx/boardsparkfx", cBoardSparkFX_cBoardSparkFX);
#ifdef SKIP_ASM
extern char str_mEmitter[];
extern char str_mEmitterData[];
extern char str_Board_Spark_Emitter[];

extern "C" void* cMemMan_alloc(int size, const char* tag, unsigned int flags, int d);
void* operator new(unsigned int size, const char* tag, unsigned int flags, int d) __asm__("cMemMan_alloc");
extern "C" void tParticleEmitter_randomize(void* self);
extern "C" void tParticleEmitter_setSize(void* self, float a, float b, float c);
extern "C" void tParticleEmitter_setLife(void* self, float a, float b);
extern "C" void tParticleEmitter_stopMotion(void* self);
extern "C" void tParticleEmitter_setTime(void* self, float val);
extern "C" void memset(void* dst, int c, int n);
extern "C" void cBoardSparkFX_reset(cBoardSparkFX* self);

struct sBsVec4 {
    float x, y, z, w;
    sBsVec4() {}
};

extern "C" void tParticleEmitter_init(void* sys, int w, int h, float x, float y, float s, sBsVec4* v);

struct sBsIds {
    short id[2];
    sBsIds()
    {
        for (unsigned int i = 0; i < 2; i++) {
            id[i] = -1;
        }
    }
};

struct sBsSlot {
    char data[0x10];
    sBsIds ids;
    sBsSlot() { memset(data, 0, 0x10); }
    void* operator new(unsigned int, void* p) { return p; }
};

struct sBsElem {
    float v[4];
    sBsElem() {}
    void* operator new[](unsigned int, void* p) { return p; }
};




/**
 * Constructs a rider's board spark effect: a particle emitter for grit, a glow and three spark points.
 *
 * The cRider virtual base (at +0xB0 in a complete object) is built first when this object is complete.
 *
 * It creates the emitter (0x210 bytes), its particle settings (0xD8 bytes: brown grit, probably with gravity
 * -800) and the glow object (0x150 bytes, set up through tParticleEmitter_init and related calls). It hands the
 * settings to the emitter, then resets the render states (cBoardSparkFX_reset).
 */
cBoardSparkFX::cBoardSparkFX()
{
    new ((char*)this + 0x2C) sBsElem[3];
    mSetupEmitters = 1;
    new (&(*(sBsSlot*)&mSparkDrawState)) sBsSlot;
    new (&(*(sBsSlot*)&mSparkFlashDrawState)) sBsSlot;
    float zeroF = 0.0f;
    mEmitter = new (str_mEmitter, 0, 0) cDynamicColourEmitter;
    mEmitterData = (tParticleData*)cMemMan_alloc(216, str_mEmitterData, 0, 0);
    mSparkEmitter = new (str_Board_Spark_Emitter, 0, 0) tParticleEmitter;
    tParticleEmitter_randomize(((void*)mSparkEmitter));
    sBsVec4 force;
    force.x = zeroF;
    force.y = zeroF;
    force.z = -3000.0f;
    force.w = zeroF;
    tParticleEmitter_init(((void*)mSparkEmitter), 0x1E, 8, 0.4000000059604645f, 0.012000000104308128f, 1.5f, &force);
    tParticleEmitter_setSize(((void*)mSparkEmitter), 7.5f, zeroF, 7.5f);
    tParticleEmitter_setLife(((void*)mSparkEmitter), 0.10000000149011612f, 0.1940000057220459f);
    tParticleEmitter_stopMotion(((void*)mSparkEmitter));
    tParticleEmitter_setTime(((void*)mSparkEmitter), zeroF);
    mEmitterData->NumParticles = 1;
    mEmitterData->NumBlur = 0;
    mEmitterData->Duration = -1.0f;
    mEmitterData->Damp = 1.0f;
    mEmitterData->Size = 6.0f;
    mEmitterData->Life = 4.0f;
    mEmitterData->SizeR = 6.0f;
    mEmitterData->LifeR = zeroF;
    mEmitterData->BlurStep = zeroF;
    mEmitterData->OffX = zeroF;
    mEmitterData->OffY = zeroF;
    mEmitterData->OffZ = zeroF;
    mEmitterData->R0X = zeroF;
    mEmitterData->R0Y = zeroF;
    mEmitterData->R0Z = zeroF;
    mEmitterData->R1X = zeroF;
    mEmitterData->R1Y = zeroF;
    mEmitterData->R1Z = zeroF;
    mEmitterData->VelX = zeroF;
    mEmitterData->VelY = zeroF;
    mEmitterData->VelZ = 600.0f;
    mEmitterData->R0VX = 200.0f;
    mEmitterData->R0VY = zeroF;
    mEmitterData->R0VZ = zeroF;
    mEmitterData->R1VX = zeroF;
    mEmitterData->R1VY = 200.0f;
    mEmitterData->R1VZ = zeroF;
    mEmitterData->R2VX = zeroF;
    mEmitterData->R2VY = zeroF;
    mEmitterData->R2VZ = 100.0f;
    mEmitterData->ForceX = zeroF;
    mEmitterData->ForceY = zeroF;
    mEmitterData->ForceZ = -800.0f;
    mEmitterData->StartColA = 1.0f;
    mEmitterData->StartColR = 1.0f;
    mEmitterData->StartColG = 1.0f;
    mEmitterData->StartColB = 1.0f;
    mEmitterData->EndColA = zeroF;
    mEmitterData->EndColR = 0.21559999883174896f;
    mEmitterData->EndColG = 0.18000000715255737f;
    mEmitterData->EndColB = 0.13699999451637268f;
    mEmitterData->R0A = zeroF;
    mEmitterData->R0R = zeroF;
    mEmitterData->R0G = zeroF;
    mEmitterData->R0B = zeroF;
    mEmitterData->R1A = zeroF;
    mEmitterData->R1R = zeroF;
    mEmitterData->R1G = zeroF;
    mEmitterData->R1B = zeroF;
    mEmitterData->BlendMode = 1;
    mEmitterData->SizeFinal = 6.0f;
    mEmitterData->TextureId = 5;
    mEmitterData->NumFlipTextures = 8;
    mEmitterData->FlipTextureRate = 27.0f;
    mEmitterData->TextureId = 14;
    cDynamicColourEmitter* em = mEmitter;
    em->setupEmitter(mEmitterData, em->m_emitter.SeedX0);
    mSetupEmitters = 0;
    reset();
}
#endif

//100%
INCLUDE_ASM("visualfx/boardsparkfx", _$_13cBoardSparkFX);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
#include "render/graphicsman.h"

/**
 * Destroys a board spark effect's parts: the emitter (+0x20), the particle settings (+0x24) and the glow
 * (+0x28).
 */
cBoardSparkFX::~cBoardSparkFX()
{
    delete mEmitter;
    delete mEmitterData;
    delete mSparkEmitter;
}
#endif

//100%
INCLUDE_ASM("visualfx/boardsparkfx", cBoardSparkFX_reset);
#ifdef SKIP_ASM
extern t4Vector t4vect_Origin;
extern sDrawState sDrawState_s_defaultDrawState;

// Render-state field setters (mask, shift, value) on words 1 and 2 of a draw state's m_bitGroups, as the unit's other
// effects write them.
#define RS_SETA_AA78(rs, mask, shift, v) \
    ((rs).m_bitGroups[1] = ((int)(rs).m_bitGroups[1] & ~(mask)) | (((v) << (shift)) & (mask)))
#define RS_SETB_AA78(rs, mask, shift, v) \
    ((rs).m_bitGroups[2] = ((int)(rs).m_bitGroups[2] & ~(mask)) | (((v) << (shift)) & (mask)))

/**
 * Resets a board spark effect; despite the name it reads no replay data (it takes no frame).
 *
 * Clears the position and flags and builds the two additive render states (glow and sparks, effect texture
 * 22).
 *
 * @param vself  the spark effect
 */
// Spark FX init: two render states copied from the defaults with their mode bits set (the second also sets bits 2-3
// of m_bitGroups[0]).
void cBoardSparkFX::reset()
{
    mFlashBasePosition = t4vect_Origin;
    mRenderSparks = 0;
    mRenderSparkFlash = 0;
    mRenderChunks = 0;
    mSparkDrawState = sDrawState_s_defaultDrawState;
    RS_SETB_AA78(mSparkDrawState, 0x3E0, 5, 7);
    RS_SETA_AA78(mSparkDrawState, 0x400000, 22, 1);
    RS_SETA_AA78(mSparkDrawState, 0x1800000, 23, 0);
    RS_SETA_AA78(mSparkDrawState, 0x300000, 20, 0);
    RS_SETA_AA78(mSparkDrawState, 0xFF000, 12, 0);
    RS_SETA_AA78(mSparkDrawState, 0x3, 0, 2);
    RS_SETA_AA78(mSparkDrawState, 0x7C, 2, 7);
    int texA = GrMan->_EffectTexMap[22];
    mSparkDrawState.m_textureState.m_texid[0] = texA;
    mSparkFlashDrawState = sDrawState_s_defaultDrawState;
    RS_SETB_AA78(mSparkFlashDrawState, 0x3E0, 5, 7);
    RS_SETA_AA78(mSparkFlashDrawState, 0x400000, 22, 1);
    RS_SETA_AA78(mSparkFlashDrawState, 0x1800000, 23, 0);
    RS_SETA_AA78(mSparkFlashDrawState, 0x300000, 20, 0);
    RS_SETA_AA78(mSparkFlashDrawState, 0xFF000, 12, 9);
    RS_SETA_AA78(mSparkFlashDrawState, 0x3, 0, 2);
    RS_SETA_AA78(mSparkFlashDrawState, 0x7C, 2, 7);
    int texB = GrMan->_EffectTexMap[22];
    mSparkFlashDrawState.m_textureState.m_texid[0] = texB;
    mSparkFlashDrawState.m_bitGroups[0] |= 0xC;
}
#endif

//100%
INCLUDE_ASM("visualfx/boardsparkfx", cBoardSparkFX_update);
#ifdef SKIP_ASM
struct sV4_ABC8 {
    float x, y, z, w;
    sV4_ABC8() {}
    sV4_ABC8(float ax, float ay, float az, float aw) : x(ax), y(ay), z(az), w(aw) {}
} __attribute__((aligned(16)));

struct sCol_ABC8 {
    float a, r, g, b;
};

struct sEnt_ABC8 {
    sCol_ABC8 col;              // 0x00
    char pad10[0xE0];
};



struct sSparkFx_ABC8 {
    char* rider;                // 0x00 the PS2 virtual-base pointer to the cRider; read it through RIDER_ABC8
    char pad04[0xC];
    sV4_ABC8 pos;               // 0x10
    cDynamicColourEmitter* emitter; // 0x20
    void* params;               // 0x24
    void* gfx;                  // 0x28
    char pad2C[0x4];
    sV4_ABC8 pts[3];            // 0x30
    float size[3];              // 0x60
    int active;                 // 0x6C
    int f70;                    // 0x70
    int f74;                    // 0x74
    int f78;                    // 0x78
};

extern int cPowerUpFXToggles_m_SuperUberStateTest;
extern int cPowerUpFXToggles_m_UberStateTest;
extern int D_004A3AFC;
// cRenderStateMan_m_state: the lens/surface table, 8 rows of 0xF0 bytes (config size 0x780); sEnt_ABC8 views a row from its +0x28 field
extern char cRenderStateMan_m_state[];

extern "C" void tParticleEmitter_stepContinous(void* self, float val);
extern "C" void cDynamicColourEmitter_update(void* em, void* pos, void* d, void* vel, int alive, float dt);
extern "C" void tParticleEmitter_setColour(void* self, sV4_ABC8* a, sV4_ABC8* b, sV4_ABC8* c, sV4_ABC8* d, float t);
extern "C" void tParticleEmitter_setVelocity1(void* self, sV4_ABC8* a, sV4_ABC8* b, sV4_ABC8* c, sV4_ABC8* d);
extern "C" void tParticleEmitter_setPlane(void* self, sV4_ABC8* a, sV4_ABC8* b, sV4_ABC8* c);

// PORT: PS2-only VU0 inline asm (vector times scalar).
static inline sV4_ABC8 Scale_ABC8(const sV4_ABC8& v, float s)
{
#if EE_INLINE_ASM
    sV4_ABC8 r;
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
    sV4_ABC8 r;
    r.x = v.x * s;
    r.y = v.y * s;
    r.z = v.z * s;
    r.w = v.w * s;
    return r;
#endif /* EE_INLINE_ASM */
}

// PORT: PS2-only VU0 inline asm (vector times scalar, into r).
static inline void ScaleTo_ABC8(sV4_ABC8& r, const sV4_ABC8& v, float s)
{
#if EE_INLINE_ASM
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
#else
    r.x = v.x * s;
    r.y = v.y * s;
    r.z = v.z * s;
    r.w = v.w * s;
#endif /* EE_INLINE_ASM */
}

// PORT: PS2-only VU0 inline asm (a + b).
static inline sV4_ABC8 Add_ABC8(const sV4_ABC8& a, const sV4_ABC8& b)
{
#if EE_INLINE_ASM
    sV4_ABC8 r;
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
    sV4_ABC8 r;
    r.x = a.x + b.x;
    r.y = a.y + b.y;
    r.z = a.z + b.z;
    r.w = a.w + b.w;
    return r;
#endif /* EE_INLINE_ASM */
}

// PORT: PS2-only VU0 inline asm (a - b).
static inline sV4_ABC8 Sub_ABC8(const sV4_ABC8& a, const sV4_ABC8& b)
{
#if EE_INLINE_ASM
    sV4_ABC8 r;
    __asm__(
        "lqc2      $vf3, %1\n"
        "lqc2      $vf4, %2\n"
        "vsub.xyzw $vf5, $vf3, $vf4\n"
        "sqc2      $vf5, %0\n"
        : "=m"(r)
        : "m"(a), "m"(b)
        : "memory");
    return r;
#else
    sV4_ABC8 r;
    r.x = a.x - b.x;
    r.y = a.y - b.y;
    r.z = a.z - b.z;
    r.w = a.w - b.w;
    return r;
#endif /* EE_INLINE_ASM */
}

// PORT: PS2-only VU0 inline asm (4-component vector length).
static inline float Len_ABC8(const sV4_ABC8& v)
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

// PORT: the seed is reinterpreted as a float in [1,2) through memory (type pun).
static inline float Rand_ABC8()
{
    D_004A3AFC = ((D_004A3AFC * 0x18FCD + 0xE9507C) & 0x7FFFFF) | 0x3F800000;
    return *(float*)&D_004A3AFC - 1.0f;
}

static inline float RandRange_ABC8(float lo, float range)
{
    return Rand_ABC8() * range + lo;
}

/**
 * The shared cRider of a board spark effect: the virtual base of the cBoardSparkFX that @p self views. The PS2 build
 * reads g++ 2.95's virtual-base pointer as the plain word at 0x00 where it is used (retail reloads it after a VU0 asm
 * block). Other compilers convert: clang keeps the virtual-base offset in the vtable and has the vptr at 0x00. A
 * macro, not an inline function: an inline call loads the pointer once, ahead of the asm.
 */
#if RETAIL_VTABLES
#define RIDER_ABC8(self) ((cRider*)(self)->rider)
#else
#define RIDER_ABC8(self) (&static_cast<cRider&>(*(cBoardSparkFX*)(self)))
#endif /* RETAIL_VTABLES */

/**
 * Row @p i of the rider's board bone matrix (mBoneBoardChild in its model's SkelMatricesScaled).
 *
 * @param rider  the rider
 * @param i      the row (0 front, 2 side)
 * @return the row
 */
static inline sV4_ABC8 BoneRow_ABC8(cRider* rider, int i)
{
    return ((sV4_ABC8*)((char*)rider->mAnimModel->SkelMatricesScaled + (rider->mBoneBoardChild << 6)))[i];
}

/**
 * The rider's side vector: row 0 of mMatrix.
 *
 * @param rider  the rider
 * @return the side vector
 */
static inline sV4_ABC8 RiderSide_ABC8(cRider* rider)
{
    return *(sV4_ABC8*)&rider->mMatrix;
}

#define MIN_ABC8(a, b) ((a) < (b) ? (a) : (b))

/**
 * Updates a rider's board sparks: grit particles, the glow under the board and random spark points.
 *
 * Above a speed of about 278 the surface decides: a surface with glow (+0x8C) lights the glow, and while rail
 * sliding also the sparks. Grit is thrown on eST_Wood_Surface (brown) or on a rail whose surface has grit
 * (+0x88), with a chance that grows with speed. The glow is magenta in the uber states, otherwise blue and
 * red.
 */
// sBoardSparkFXView::update(void) (On Tour name, unverified pairing; callees fit).
// Board spark FX update: emitter direction/colour from the rider's motion, then the glow and spark points.
extern "C" void cBoardSparkFX_update(sSparkFx_ABC8* self)
{
    cRider* rider = RIDER_ABC8(self);
    float dt = 1.0f / (float)cAppMan_TheAppMan->TimerHz;
    tSurfData* surfaceData = &SSXApp->Game->SurfPropCache->SurfData[rider->mSurfaceType];
    tParticleEmitter_stepContinous(self->gfx, dt);
    if (self->active) {
        cDynamicColourEmitter* em = self->emitter;
        em->setupEmitter((tParticleData*)self->params, em->m_emitter.SeedX0);
        self->active = 1;
    }
    self->f70 = 0;
    self->f74 = 0;
    self->f78 = 0;
    float bspeed = Len_ABC8(*(sV4_ABC8*)&RIDER_ABC8(self)->mVelocity);
    bool fastEnough = 277.77777099609375f < bspeed;
    bool isRailSlide = RIDER_ABC8(self)->getMotionState() == MS_Railslide;
    if (fastEnough) {
        if (surfaceData->GrindingSparks) {
            self->f70 = 1;
            if (isRailSlide) {
                self->f74 = 1;
            }
        }
        if ((isRailSlide && surfaceData->GrindingParticles) || RIDER_ABC8(self)->mSurfaceType == eST_Wood_Surface) {
            self->f78 = 1;
        }
    }
    sV4_ABC8 particlePosition = Add_ABC8(*(sV4_ABC8*)&RIDER_ABC8(self)->mGroundContactPoint,
                                         Scale_ABC8(*(sV4_ABC8*)&RIDER_ABC8(self)->mVelocity, 0.009999999776482582f));
    self->pos = particlePosition;
    if (self->f78) {
        float maxChance = 0.6000000238418579f;
        sV4_ABC8 groundColour;
        if (RIDER_ABC8(self)->mSurfaceType == eST_Wood_Surface) {
            sV4_ABC8 presetColour;
            presetColour.x = 0.21559999883174896f;
            presetColour.y = 0.18000000715255737f;
            presetColour.z = 0.13699999451637268f;
            presetColour.w = 1.0f;
            groundColour = presetColour;
            maxChance = 0.10000000149011612f;
        } else {
            cBeing& being = *RIDER_ABC8(self);
            sCol_ABC8 c = ((sEnt_ABC8*)(cRenderStateMan_m_state + 0x28))[being.getAIIndex()].col;
            groundColour = sV4_ABC8(c.r, c.g, c.b, c.a);
            ScaleTo_ABC8(groundColour, groundColour, 2.0f);
            groundColour.w = 1.0f;
        }
        sV4_ABC8 sideways = Scale_ABC8(Scale_ABC8(RiderSide_ABC8(RIDER_ABC8(self)), bspeed), 0.25f);
        sV4_ABC8 particleVelocity = Sub_ABC8(Add_ABC8(Scale_ABC8(*(sV4_ABC8*)&RIDER_ABC8(self)->mVelocity,
                                                                 1.2000000476837158f), sideways),
                                Scale_ABC8(sideways, Rand_ABC8() * 2.0f));
        float chance = MIN_ABC8(bspeed / 1666.666748046875f * 0.10000000149011612f, maxChance);
        bool active = Rand_ABC8() < chance;
        cDynamicColourEmitter_update(self->emitter, &particlePosition, &particleVelocity, &groundColour, active, 0.01666666753590107f);
    } else {
        cDynamicColourEmitter_update(self->emitter, &particlePosition, 0, 0, 0, 0.01666666753590107f);
    }
    if (self->f70) {
        cRider* riderObj = RIDER_ABC8(self);
        const sV4_ABC8& side = BoneRow_ABC8(riderObj, 2);
        const sV4_ABC8& front = BoneRow_ABC8(riderObj, 0);
        bool uberState = cPowerUpFXToggles_m_SuperUberStateTest != 0 || cPowerUpFXToggles_m_UberStateTest != 0 || 0.0f < riderObj->mUberTimer;
        if (uberState) {
            sV4_ABC8 a, b, c, d;
            a.x = 255.0f; a.y = 0.0f; a.z = 255.0f; a.w = 153.0f;
            b.x = 255.0f; b.y = 0.0f; b.z = 255.0f; b.w = 102.0f;
            c.x = 0.0f; c.y = 0.0f; c.z = 0.0f; c.w = 0.0f;
            d.x = 0.0f; d.y = 0.0f; d.z = 0.0f; d.w = 0.0f;
            tParticleEmitter_setColour(self->gfx, &a, &b, &c, &d, 0.1940000057220459f);
        } else {
            sV4_ABC8 a, b, c, d;
            a.x = 77.0f; a.y = 77.0f; a.z = 255.0f; a.w = 153.0f;
            b.x = 255.0f; b.y = 51.0f; b.z = 51.0f; b.w = 102.0f;
            c.x = 0.0f; c.y = 0.0f; c.z = 0.0f; c.w = 0.0f;
            d.x = 0.0f; d.y = 0.0f; d.z = 0.0f; d.w = 0.0f;
            tParticleEmitter_setColour(self->gfx, &a, &b, &c, &d, 0.1940000057220459f);
        }
        {
            sV4_ABC8 a, b, c, d;
            a.x = 0.0f; a.y = 0.0f; a.z = 400.0f; a.w = 0.0f;
            b.x = 600.0f; b.y = 0.0f; b.z = 0.0f; b.w = 0.0f;
            c.x = 0.0f; c.y = 600.0f; c.z = 0.0f; c.w = 0.0f;
            d.x = 0.0f; d.y = 0.0f; d.z = 600.0f; d.w = 0.0f;
            tParticleEmitter_setVelocity1(self->gfx, &a, &b, &c, &d);
        }
        if (isRailSlide) {
            sV4_ABC8 a = Scale_ABC8(side, 10.0f);
            sV4_ABC8 b = Scale_ABC8(front, 10.0f);
            tParticleEmitter_setPlane(self->gfx, &particlePosition, &a, &b);
        } else {
            sV4_ABC8 a = Scale_ABC8(side, 15.0f);
            sV4_ABC8 b = Scale_ABC8(front, 90.0f);
            tParticleEmitter_setPlane(self->gfx, &particlePosition, &a, &b);
        }
    }
    if (self->f74 && 0.699999988079071f < Rand_ABC8()) {
        for (int i = 0; i < 3; i++) {
            self->size[i] = RandRange_ABC8(20.0f, 10.0f);
            self->pts[i] = Add_ABC8(self->pos, sV4_ABC8(RandRange_ABC8(-4.0f, 8.0f), RandRange_ABC8(-4.0f, 8.0f),
                                                         RandRange_ABC8(-4.0f, 8.0f), 0.0f));
        }
    } else {
        self->f74 = 0;
    }
}
#endif

//100%
INCLUDE_ASM("visualfx/boardsparkfx", cBoardSparkFX_render);
#ifdef SKIP_ASM
extern "C" void cDynamicColourEmitter_render(void* self, int a1);


struct sVec4_B478 {
    float x, y, z, w;
    sVec4_B478(float ax, float ay, float az, float aw) : x(ax), y(ay), z(az), w(aw) {}
};

// Function-local statics `uv0(0,0)`, `uv1(1,1)`, `col(1,1,1,1)` and their init guards, spelled out
// as the globals splat named.
extern t2Vector cBoardSparkFX_render_uv0;
extern int cBoardSparkFX_render_uv0InitFlag;
extern t2Vector cBoardSparkFX_render_uv1;
extern int cBoardSparkFX_render_uv1InitFlag;
extern int D_004A54EC;
extern sVec4_B478 D_004D57A0;

static inline void push_B478(cPS2GraphicsMan* ctx)
{
    ctx->m_pCurrentDrawState[1] = ctx->m_pCurrentDrawState[0];
    ctx->m_pCurrentDrawState++;
}

static inline void pop_B478(cPS2GraphicsMan* ctx)
{
    ctx->m_pCurrentDrawState--;
}

/**
 * Draws a rider's board sparks: the emitter's particles, the glow (graphics slot 82) and up to three spark
 * sprites.
 *
 * The sprites use the second render state and a full white UV quad (statics set up on first use).
 */
void cBoardSparkFX::render()
{
    cDynamicColourEmitter* gfx = mEmitter;
    if (gfx->m_enabledCount > 0) {
        cDynamicColourEmitter_render(gfx, 7);
    }
    if (mRenderSparks != 0) {
        push_B478(GrMan);
        *GrMan->m_pCurrentDrawState = mSparkDrawState;
        cPS2GraphicsMan* ctx = GrMan;
        ctx->RenderParticleEmitter(*mSparkEmitter);
        pop_B478(GrMan);
    }
    if (mRenderSparkFlash != 0) {
        push_B478(GrMan);
        *GrMan->m_pCurrentDrawState = mSparkFlashDrawState;
        if (cBoardSparkFX_render_uv0InitFlag == 0) {
            cBoardSparkFX_render_uv0InitFlag = 1;
            cBoardSparkFX_render_uv0.x = 0.0f;
            cBoardSparkFX_render_uv0.y = 0.0f;
        }
        if (cBoardSparkFX_render_uv1InitFlag == 0) {
            cBoardSparkFX_render_uv1InitFlag = 1;
            cBoardSparkFX_render_uv1.x = 1.0f;
            cBoardSparkFX_render_uv1.y = 1.0f;
        }
        if (D_004A54EC == 0) {
            D_004A54EC = 1;
            D_004D57A0.x = 1.0f;
            D_004D57A0.y = 1.0f;
            D_004D57A0.z = 1.0f;
            D_004D57A0.w = 1.0f;
        }
        t2Vector* uv0 = &cBoardSparkFX_render_uv0;
        t2Vector* uv1 = &cBoardSparkFX_render_uv1;
        for (int i = 0; i < 3; i++) {
            t2Vector size(((float*)(((char*)this) + 0x60))[i], ((float*)(((char*)this) + 0x60))[i]);
            cPS2GraphicsMan* ctx = cGraphicsMan_TheGraphicsMan;
            ctx->DrawSprite(*(const t4Vector*)(((char*)this) + 0x30 + i * 0x10), size, *uv0, *uv1,
                    *(const tARGB*)&D_004D57A0);
        }
        pop_B478(GrMan);
    }
}
#endif

