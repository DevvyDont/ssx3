#include "common.h"
#include "minmax.h"
#include "eefpu.h"
#include "vu0.h"
#include "bx/floatbits.h"
#include "animation/rideranimbase.h"
#include "ai/rider.h"
#include "vtable.h"
#include "main/gameviewman.h"
#include "bx/math3d.h"
#include "visualfx/visualeffectsman.h"
#include "visualfx/lensfx.h"
#include "visualfx/splashfx.h"
#include "ai/riderhandler.h"
#include "render/ps2graphicsman.h"
#include "main/game.h"
#include "main/ssxapp.h"
#include "visualfx/attachedemitterfx.h"
#include "render/particle.h"
#include "camera/camera.h"
#include "worldpainter/worldpainterquery.h"
#include "units.h"
#include "ai/rideranim.h"
#include "visualfx/renderstateman.h"
#include "bx/bxutil.h"
#include "bx/mathconst.h"
#include "bx/memnew.h"
#include "bx/memory.h"
#include "render/graphicsman.h"

#ifdef SKIP_ASM
extern int D_004A3AFC;
// Sets the @p mask-wide field at bit @p shift of draw-state word @p word to @p v (sDrawState keeps its named bit
// fields as plain words).
static inline void SetDrawBits(sDrawState* drawState, int word, unsigned int v, unsigned int mask, int shift)
{
    drawState->m_bitGroups[word] = (drawState->m_bitGroups[word] & ~(mask << shift)) | ((v << shift) & (mask << shift));
}
#endif

//100%
INCLUDE_ASM("visualfx/splashfx", __5tDrop);
#ifdef SKIP_ASM
/**
 * Constructs a screen-splash drop (0x3C bytes): clears its active flag.
 */
tDrop::tDrop()
{
    mActive = 0;
}
#endif

//100%
INCLUDE_ASM("visualfx/splashfx", tDrop_init);
#ifdef SKIP_ASM
// NOTE: tunables are float members of global records; splat names each field separately.
struct sTun_2598 {
    float v;
};
extern sTun_2598 cSplashToggles_m_DropMinLifeSpan_2598 __asm__("cSplashToggles_m_DropMinLifeSpan");
extern sTun_2598 cSplashToggles_m_DropMaxLifeSpan_2598 __asm__("cSplashToggles_m_DropMaxLifeSpan");
extern sTun_2598 cSplashToggles_m_DropMinSize_2598 __asm__("cSplashToggles_m_DropMinSize");
extern sTun_2598 cSplashToggles_m_DropMaxWidthHeightDifference_2598 __asm__("cSplashToggles_m_DropMaxWidthHeightDifference");
extern sTun_2598 cSplashToggles_m_DropMaxRotationChange_2598 __asm__("cSplashToggles_m_DropMaxRotationChange");


struct sV4_2598 {
    float x, y, z, w;
    sV4_2598() {}
    sV4_2598(float ax, float ay, float az, float aw) : x(ax), y(ay), z(az), w(aw) {}
};

extern sV4_2598 cSplashToggles_m_DropTintMin;
extern sV4_2598 cSplashToggles_m_DropTintMax;

struct sPart_2598 {
    int active;
    t2Vector pos;
    t2Vector size;
    t2Vector vel;
    int age;
    float life;
    sV4_2598 color;
    float angle;
    float spin;
};

// PORT: float bit-pattern random number in [0,1) (seed reused as float storage).
static inline float randf_2598()
{
    D_004A3AFC = ((D_004A3AFC * 0x18FCD + 0xE9507C) & 0x7FFFFF) | 0x3F800000;
    return *(float*)&D_004A3AFC - 1.0f;
}

static inline float randRange_2598(float lo, float hi)
{
    return lo + (hi - lo) * randf_2598();
}

static inline sV4_2598 operator*(const sV4_2598& a, float s)
{
    return sV4_2598(a.x * s, a.y * s, a.z * s, a.w * s);
}

static inline sV4_2598 operator+(const sV4_2598& a, const sV4_2598& b)
{
    return sV4_2598(a.x + b.x, a.y + b.y, a.z + b.z, a.w + b.w);
}

extern "C" void tDrop_init_2598(sPart_2598* p, const t2Vector& pos, t2Vector* range) __asm__("tDrop_init");
/**
 * Starts a screen-splash drop at a position with a random size, life, spin and tint.
 *
 * The width is random between "Drop Min Size" (cSplashToggles_m_DropMinSize) and @p range x; the height is the width plus a random amount
 * within "Drop Max Width Height Difference" (cSplashToggles_m_DropMaxWidthHeightDifference), clamped to the minimum size and @p range y. The life is
 * random between "Drop Min/Max Life Span" (cSplashToggles_m_DropMinLifeSpan, cSplashToggles_m_DropMaxLifeSpan); the velocity starts at t2vect_Zero, the rotation at
 * a random 0-360 degrees and its change over the life within +/- cSplashToggles_m_DropMaxRotationChange (the menu labels this one "Crystal Max
 * Rotation Overall Change"); the tint is a random blend of "Drop Tint Min" (cSplashToggles_m_DropTintMin) and "Drop Tint Max"
 * (cSplashToggles_m_DropTintMax). Sets the drop active and its age to 0.
 *
 * @param drop  the drop
 * @param pos  the screen position
 * @param range  the largest width (x) and height (y)
 */
extern "C" void tDrop_init_2598(sPart_2598* drop, const t2Vector& pos, t2Vector* range)
{
    float maxY = range->y;
    float maxX = range->x;
    float x = randRange_2598(cSplashToggles_m_DropMinSize_2598.v, maxX);
    float rawHeight = x + randRange_2598(-cSplashToggles_m_DropMaxWidthHeightDifference_2598.v, cSplashToggles_m_DropMaxWidthHeightDifference_2598.v);
    float y = (rawHeight >= cSplashToggles_m_DropMinSize_2598.v) ? MinOf(rawHeight, maxY)
                                                              : cSplashToggles_m_DropMinSize_2598.v;
    drop->age = 0;
    drop->life = randRange_2598(cSplashToggles_m_DropMinLifeSpan_2598.v, cSplashToggles_m_DropMaxLifeSpan_2598.v);
    drop->active = 1;
    drop->size = t2Vector(x, y);
    drop->pos = pos;
    drop->vel = t2vect_Zero[0];
    drop->angle = randf_2598() * 360.0f;
    drop->spin = randRange_2598(-cSplashToggles_m_DropMaxRotationChange_2598.v, cSplashToggles_m_DropMaxRotationChange_2598.v);
    float tintMix = randf_2598();
    drop->color = cSplashToggles_m_DropTintMin * (1.0f - tintMix) + cSplashToggles_m_DropTintMax * tintMix;
}
#endif

//100%
INCLUDE_ASM("visualfx/splashfx", tDrop_update);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
struct sTun_2810 {
    float v;
};
extern sTun_2810 cSplashToggles_m_MinVelocityForPushoff_2810 __asm__("cSplashToggles_m_MinVelocityForPushoff");
extern sTun_2810 cSplashToggles_m_DropMinVelocityJiggleX_2810 __asm__("cSplashToggles_m_DropMinVelocityJiggleX");
extern sTun_2810 cSplashToggles_m_DropMaxVelocityJiggleX_2810 __asm__("cSplashToggles_m_DropMaxVelocityJiggleX");
extern sTun_2810 cSplashToggles_m_DropMinVelocityJiggleY_2810 __asm__("cSplashToggles_m_DropMinVelocityJiggleY");
extern sTun_2810 cSplashToggles_m_DropMaxVelocityJiggleY_2810 __asm__("cSplashToggles_m_DropMaxVelocityJiggleY");
extern sTun_2810 cSplashToggles_m_DropMinSizeGrowth_2810 __asm__("cSplashToggles_m_DropMinSizeGrowth");
extern sTun_2810 cSplashToggles_m_DropMaxSizeGrowth_2810 __asm__("cSplashToggles_m_DropMaxSizeGrowth");
extern sTun_2810 cSplashToggles_m_DropMinPushOffSpeed_2810 __asm__("cSplashToggles_m_DropMinPushOffSpeed");
extern sTun_2810 cSplashToggles_m_DropMaxPushOffSpeed_2810 __asm__("cSplashToggles_m_DropMaxPushOffSpeed");
extern sTun_2810 cSplashToggles_m_DropMaxVelocity_2810 __asm__("cSplashToggles_m_DropMaxVelocity");
extern sTun_2810 cSplashToggles_m_DropMinVelocityUsage_2810 __asm__("cSplashToggles_m_DropMinVelocityUsage");
extern sTun_2810 cSplashToggles_m_DropMaxVelocityUsage_2810 __asm__("cSplashToggles_m_DropMaxVelocityUsage");

struct sV2_2810 {
    float x, y;
    sV2_2810() {}
    sV2_2810(float ax, float ay) : x(ax), y(ay) {}
    sV2_2810(const sV2_2810& o) : x(o.x), y(o.y) {}
    float Length() const { return SqrtF(x * x + y * y); }
};

struct sPart_2810 {
    int active;
    sV2_2810 pos;
    sV2_2810 size;
    sV2_2810 vel;
    float age;
    float life;
};

static inline float randf_2810()
{
    D_004A3AFC = ((D_004A3AFC * 0x18FCD + 0xE9507C) & 0x7FFFFF) | 0x3F800000;
    return *(float*)&D_004A3AFC - 1.0f;
}

static inline float randRange_2810(float lo, float hi)
{
    return lo + (hi - lo) * randf_2810();
}

static inline sV2_2810 randScale_2810(const float& x, const float& y, float lo, float hi)
{
    return sV2_2810(randRange_2810(x * lo, x * hi), randRange_2810(y * lo, y * hi));
}

static inline float clamp_2810(float v, float lo, float hi)
{
    return (v >= lo) ? MinOf(v, hi) : lo;
}

static inline sV2_2810 operator*(const sV2_2810& a, float s)
{
    return sV2_2810(a.x * s, a.y * s);
}

static inline float Length2_2810(const float& x, const float& y)
{
    return SqrtF(x * x + y * y);
}

static inline sV2_2810 Normalize_2810(const sV2_2810& v)
{
    float len = v.Length();
    if (len != 0.0f) {
        float inv = 1.0f / len;
        return sV2_2810(v.x * inv, v.y * inv);
    }
    return v;
}

static inline void addRand_2810(float& v, float lo, float hi)
{
    v += randRange_2810(lo, hi);
}

extern "C" void tDrop_update_2810(sPart_2810* p, float t) __asm__("tDrop_update");
/**
 * Moves a screen-splash drop one frame and deactivates it when it expires or leaves the 640x480 screen.
 *
 * Ages it by 1/60, jiggles the velocity by random amounts ("Drop Min/Max Velocity Jiggle X/Y", cSplashToggles_m_DropMinVelocityJiggleX..AC) and
 * pushes it away from the screen centre (kSplashScreenCenter) by a random "Drop Min/Max Push Off Speed" scaled by
 * how far @p cameraSpeed is above "Min Velocity For Pushoff" (cSplashToggles_m_MinVelocityForPushoff) towards 120 (clamped 0-1). The size grows by a random
 * "Drop Min/Max Size Growth", the speed is capped at "Drop Maximum Velocity" and the position moves by the velocity
 * scaled per axis by a random "Drop Min/Max Velocity Usage" factor.
 *
 * @param drop  the drop
 * @param cameraSpeed  the camera speed (km/h) from cSplashManager::update
 */
extern "C" void tDrop_update_2810(sPart_2810* drop, float cameraSpeed)
{
    drop->age += 1.0f / 60.0f;
    addRand_2810(drop->vel.x, cSplashToggles_m_DropMinVelocityJiggleX_2810.v, cSplashToggles_m_DropMaxVelocityJiggleX_2810.v);
    addRand_2810(drop->vel.y, cSplashToggles_m_DropMinVelocityJiggleY_2810.v, cSplashToggles_m_DropMaxVelocityJiggleY_2810.v);
    sV2_2810 dir = Normalize_2810(sV2_2810(drop->pos.x - kSplashScreenCenter.x, drop->pos.y - kSplashScreenCenter.y));
    float k = clamp_2810((cameraSpeed - cSplashToggles_m_MinVelocityForPushoff_2810.v) / (120.0f - cSplashToggles_m_MinVelocityForPushoff_2810.v), 0.0f, 1.0f);
    {
        sV2_2810 push = dir * k * randRange_2810(cSplashToggles_m_DropMinPushOffSpeed_2810.v, cSplashToggles_m_DropMaxPushOffSpeed_2810.v);
        drop->vel.x += push.x;
        drop->vel.y += push.y;
    }
    float speed = Length2_2810(drop->vel.x, drop->vel.y);
    addRand_2810(drop->size.x, cSplashToggles_m_DropMinSizeGrowth_2810.v, cSplashToggles_m_DropMaxSizeGrowth_2810.v);
    addRand_2810(drop->size.y, cSplashToggles_m_DropMinSizeGrowth_2810.v, cSplashToggles_m_DropMaxSizeGrowth_2810.v);
    float maxSpeed = cSplashToggles_m_DropMaxVelocity_2810.v;
    if (speed > maxSpeed) {
        sV2_2810& velocity = drop->vel;
        velocity = (speed != 0.0f ? sV2_2810(drop->vel.x * (1.0f / speed), drop->vel.y * (1.0f / speed)) : velocity) * maxSpeed;
    }
    {
        sV2_2810 step = randScale_2810(drop->vel.x, drop->vel.y, cSplashToggles_m_DropMinVelocityUsage_2810.v, cSplashToggles_m_DropMaxVelocityUsage_2810.v);
        drop->pos.x += step.x;
        drop->pos.y += step.y;
    }
    if (drop->age >= drop->life || drop->pos.x + drop->size.x <= 0.0f || 640.0f <= drop->pos.x - drop->size.x
        || drop->pos.y + drop->size.y <= 0.0f || 480.0f <= drop->pos.y - drop->size.y) {
        drop->active = 0;
    }
}
#endif

//100%
INCLUDE_ASM("visualfx/splashfx", tDrop_render);
#ifdef SKIP_ASM
struct sVec2_2C30 {
    float x, y;
    sVec2_2C30() {}
    sVec2_2C30(float ax, float ay) : x(ax), y(ay) {}
};

struct sVec4_2C30 {
    float x, y, z, w;
    sVec4_2C30() {}
    sVec4_2C30(const sVec2_2C30& v, const float& az, const float& aw) : x(v.x), y(v.y), z(az), w(aw) {}
};

class cRender_2C30 {
public:
    char pad[0x10D8];
    virtual void v0();
    virtual void v1();
    virtual void v2();
    virtual void v3();
    virtual void v4();
    virtual void v5();
    virtual void v6();
    virtual void v7();
    virtual void v8();
    virtual void v9();
    virtual void v10();
    virtual void v11();
    virtual void v12();
    virtual void v13();
    virtual void v14();
    virtual void v15();
    virtual void v16();
    virtual void v17();
    virtual void v18();
    virtual void v19();
    virtual void v20();
    virtual void v21();
    virtual void v22();
    virtual void v23();
    virtual void v24();
    virtual void v25();
    virtual void v26();
    virtual void v27();
    virtual void v28();
    virtual void v29();
    virtual void v30();
    virtual void v31();
    virtual void v32();
    virtual void v33();
    virtual void v34();
    virtual void v35();
    virtual void v36();
    virtual void v37();
    virtual void v38();
    virtual void v39();
    virtual void v40();
    virtual void v41();
    virtual void v42();
    virtual void v43();
    virtual void v44();
    virtual void v45();
    virtual void v46();
    virtual void v47();
    virtual void v48();
    virtual void v49();
    virtual void v50();
    virtual void v51();
    virtual void v52();
    virtual void v53();
    virtual void v54();
    virtual void v55();
    virtual void v56();
    virtual void v57();
    virtual void v58();
    virtual void v59();
    virtual void v60();
    virtual void v61();
    virtual void v62();
    virtual void v63();
    virtual void v64();
    virtual void v65();
    virtual void v66();
    virtual void v67();
    virtual void v68();
    virtual void v69();
    virtual void v70();
    virtual void v71();
    virtual void v72();
    virtual void v73();
    virtual void v74();
    virtual void v75();
    virtual void v76();
    virtual void v77();
    virtual void DrawSprite(const sVec4_2C30& pos, void* tex, void* a, void* b, sVec4_2C30* col, int n, float ang);
};

extern t2Vector tDrop_render_uv0;
extern int tDrop_render_uv0InitFlag;
extern t2Vector tDrop_render_uv1;
extern int tDrop_render_uv1InitFlag;

// Writes *m_texid: the subscript m_texid[0] reschedules tDrop_render against retail.
static inline void setId_2C30(sDrawState* p, int v)
{
    *p->m_textureState.m_texid = v;
}

static inline float lerp_2C30(float a, float d, float t)
{
    t *= d;
    return a + t;
}

// PORT: the unit declares tDrop_render later as (tDrop*, const t2Vector*); typed body bound by asm label.
extern "C" void tDrop_render_impl(tDrop* obj, sVec2_2C30* off) __asm__("tDrop_render");
/**
 * Draws a screen-splash drop as a rotated sprite offset by @p off.
 *
 * The alpha (first tint component) fades by 1 - (age / life)^2 and the angle is rotation + rotation change * age / life
 * degrees. Puts _EffectTexMap[66] into the current draw state's texture and calls cPS2GraphicsMan::DrawRotatedSprite
 * (virtual slot 79) with the drop's size, UVs (0,0)-(1,1) kept in function statics, and count 1. cSplashManager::render
 * calls it.
 *
 * @param obj  the drop
 * @param off  the screen offset added to the drop position
 */
extern "C" void tDrop_render_impl(tDrop* obj, sVec2_2C30* off)
{
    if (!tDrop_render_uv0InitFlag) {
        tDrop_render_uv0.x = 0.0f;
        tDrop_render_uv0InitFlag = 1;
        tDrop_render_uv0.y = 0.0f;
    }
    if (!tDrop_render_uv1InitFlag) {
        tDrop_render_uv1InitFlag = 1;
        tDrop_render_uv1.x = 1.0f;
        tDrop_render_uv1.y = 1.0f;
    }
    // The life ratio time/duration is written out twice (fade, then rotation);
    // CSE turns the second division into the mov.s copy retail has.
    float fade = obj->mAge / obj->mDeath;
    sVec4_2C30 colour = *(sVec4_2C30*)obj->mColour;
    fade = 1.0f - fade * fade;
    colour.x *= fade;
    float ang = lerp_2C30(obj->mRotation, obj->mRotationChangeOverLifetime, obj->mAge / obj->mDeath);
    int id = GrMan->_EffectTexMap[66];
    setId_2C30(GrMan->m_pCurrentDrawState, id);
#if RETAIL_VTABLES
    ((cRender_2C30*)cGraphicsMan_TheGraphicsMan)->DrawSprite(
        sVec4_2C30(sVec2_2C30(obj->mPosition[0] + off->x, obj->mPosition[1] + off->y), 0.0f, 1.0f), obj->mSize,
        &tDrop_render_uv0, &tDrop_render_uv1, &colour, 1, deg2rad(ang));
#else
    t4Vector pos;
    pos.x = obj->mPosition[0] + off->x;
    pos.y = obj->mPosition[1] + off->y;
    pos.z = 0.0f;
    pos.w = 1.0f;
    t2Vector halfSize(obj->mSize[0], obj->mSize[1]);
    tARGB tint(colour.x, colour.y, colour.z, colour.w);
    cGraphicsMan_TheGraphicsMan->DrawRotatedSprite(pos, halfSize, tDrop_render_uv0, tDrop_render_uv1, tint,
                                                   deg2rad(ang), 1);
#endif /* RETAIL_VTABLES */
}
#endif

//100%
INCLUDE_ASM("visualfx/splashfx", __8tCrystal);
#ifdef SKIP_ASM
/**
 * Constructs a screen-splash ice crystal: clears its active flag (+0x4) and returns it.
 */
tCrystal::tCrystal()
{
    mActive = 0;
}
#endif

//100%
INCLUDE_ASM("visualfx/splashfx", tCrystal_init);
#ifdef SKIP_ASM
// NOTE: tunables are float members of global records; splat names each field separately.
struct sTun_2D70 {
    float v;
};
extern sTun_2D70 cSplashToggles_m_CrystalMinLifeSpan_2D70 __asm__("cSplashToggles_m_CrystalMinLifeSpan");
extern sTun_2D70 cSplashToggles_m_CrystalMaxLifeSpan_2D70 __asm__("cSplashToggles_m_CrystalMaxLifeSpan");
extern sTun_2D70 cSplashToggles_m_CrystalMinSize_2D70 __asm__("cSplashToggles_m_CrystalMinSize");
extern sTun_2D70 cSplashToggles_m_CrystalMaxSize_2D70 __asm__("cSplashToggles_m_CrystalMaxSize");
extern sTun_2D70 cSplashToggles_m_CrystalMaxWidthHeightDifference_2D70 __asm__("cSplashToggles_m_CrystalMaxWidthHeightDifference");
extern sTun_2D70 cSplashToggles_m_CrystalMaxRotationChange_2D70 __asm__("cSplashToggles_m_CrystalMaxRotationChange");

struct sV2_2D70 {
    float x, y;
    sV2_2D70() {}
    sV2_2D70(float ax, float ay) : x(ax), y(ay) {}
};

struct sV4_2D70 {
    float x, y, z, w;
    sV4_2D70() {}
    sV4_2D70(float ax, float ay, float az, float aw) : x(ax), y(ay), z(az), w(aw) {}
};

extern sV4_2D70 cSplashToggles_m_CrystalTintMin;
extern sV4_2D70 cSplashToggles_m_CrystalTintMax;
extern sV2_2D70 t2vect_Zero_2D70[] __asm__("t2vect_Zero"); // PORT: 8-byte object, declared unsized so it is not $gp-addressed

struct sPart_2D70 {
    int dead;
    int active;
    sV2_2D70 pos;
    sV2_2D70 size;
    sV2_2D70 vel;
    int age;
    float life;
    sV4_2D70 color;
    float angle;
    float spin;
    int mSmallMovementTimeLeft;     // 0x40 (tCrystal's [O] names)
    int mSmallMovementX;
    int mSmallMovementY;
};

// PORT: float bit-pattern random number in [0,1) (seed reused as float storage).
static inline float randf_2D70()
{
    D_004A3AFC = ((D_004A3AFC * 0x18FCD + 0xE9507C) & 0x7FFFFF) | 0x3F800000;
    return *(float*)&D_004A3AFC - 1.0f;
}

static inline float randRange_2D70(float lo, float hi)
{
    return lo + (hi - lo) * randf_2D70();
}

static inline float randSym_2D70(const float s)
{
    return randRange_2D70(-s, s);
}

static inline float clamp_2D70(float v, float lo, float hi)
{
    return (v >= lo) ? MinOf(v, hi) : lo;
}

static inline sV4_2D70 operator*(const sV4_2D70& a, float s)
{
    return sV4_2D70(a.x * s, a.y * s, a.z * s, a.w * s);
}

static inline sV4_2D70 operator+(const sV4_2D70& a, const sV4_2D70& b)
{
    return sV4_2D70(a.x + b.x, a.y + b.y, a.z + b.z, a.w + b.w);
}

extern "C" void tCrystal_init_2D70(sPart_2D70* p, const sV2_2D70& pos, int n) __asm__("tCrystal_init");
/**
 * Starts a screen-splash ice crystal at a position with a random size, life, tint and spin.
 *
 * The width is random between "Crystal Min/Max Size" (cSplashToggles_m_CrystalMinSize, cSplashToggles_m_CrystalMaxSize); the height is the width plus a random
 * amount within "Crystal Max Width Height Difference", clamped to the same range; both shrink by 0.7 per crystal
 * already placed in the group (@p n). The life is random between "Crystal Min/Max Life Span"; the velocity starts at
 * t2vect_Zero, the tint is a random blend of "Crystal Tint Min/Max" (cSplashToggles_m_CrystalTintMin, cSplashToggles_m_CrystalTintMax), the rotation a random
 * 0-360 degrees and its change within +/- cSplashToggles_m_CrystalMaxRotationChange. Clears the jiggle timer and direction (+0x40..+0x48) and +0x0 (On
 * Tour mNumSpawned), and sets the crystal active.
 *
 * @param crystal  the crystal
 * @param pos  the screen position
 * @param n  its number within the group (0 for the first)
 */
extern "C" void tCrystal_init_2D70(sPart_2D70* crystal, const sV2_2D70& pos, int n)
{
    float x = randRange_2D70(cSplashToggles_m_CrystalMinSize_2D70.v, cSplashToggles_m_CrystalMaxSize_2D70.v);
    float rawHeight = x + randSym_2D70(cSplashToggles_m_CrystalMaxWidthHeightDifference_2D70.v);
    float y = clamp_2D70(rawHeight, cSplashToggles_m_CrystalMinSize_2D70.v, cSplashToggles_m_CrystalMaxSize_2D70.v);
    for (int i = 0; i < n; i++) {
        x *= 0.7f;
        y *= 0.7f;
    }
    crystal->age = 0;
    crystal->life = randRange_2D70(cSplashToggles_m_CrystalMinLifeSpan_2D70.v, cSplashToggles_m_CrystalMaxLifeSpan_2D70.v);
    crystal->active = 1;
    crystal->size = sV2_2D70(x, y);
    crystal->pos = pos;
    crystal->vel = t2vect_Zero_2D70[0];
    float tintMix = randf_2D70();
    crystal->color = cSplashToggles_m_CrystalTintMin * (1.0f - tintMix) + cSplashToggles_m_CrystalTintMax * tintMix;
    crystal->angle = randf_2D70() * 360.0f;
    crystal->spin = randSym_2D70(cSplashToggles_m_CrystalMaxRotationChange_2D70.v);
    crystal->mSmallMovementTimeLeft = 0;
    crystal->mSmallMovementX = 0;
    crystal->mSmallMovementY = 0;
    crystal->dead = 0;
}
#endif

//100%
INCLUDE_ASM("visualfx/splashfx", tCrystal_update);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
struct sTun_3030 {
    float v;
};
extern sTun_3030 cSplashToggles_m_MinVelocityForPushoff_3030 __asm__("cSplashToggles_m_MinVelocityForPushoff");
extern sTun_3030 cSplashToggles_m_CrystalMinVelocityJiggleX_3030 __asm__("cSplashToggles_m_CrystalMinVelocityJiggleX");
extern sTun_3030 cSplashToggles_m_CrystalMaxVelocityJiggleX_3030 __asm__("cSplashToggles_m_CrystalMaxVelocityJiggleX");
extern sTun_3030 cSplashToggles_m_CrystalMinVelocityJiggleY_3030 __asm__("cSplashToggles_m_CrystalMinVelocityJiggleY");
extern sTun_3030 cSplashToggles_m_CrystalMaxVelocityJiggleY_3030 __asm__("cSplashToggles_m_CrystalMaxVelocityJiggleY");
extern sTun_3030 cSplashToggles_m_CrystalMinJiggleTime_3030 __asm__("cSplashToggles_m_CrystalMinJiggleTime");
extern sTun_3030 cSplashToggles_m_CrystalMaxJiggleTime_3030 __asm__("cSplashToggles_m_CrystalMaxJiggleTime");
extern sTun_3030 cSplashToggles_m_CrystalMinSizeGrowth_3030 __asm__("cSplashToggles_m_CrystalMinSizeGrowth");
extern sTun_3030 cSplashToggles_m_CrystalMaxSizeGrowth_3030 __asm__("cSplashToggles_m_CrystalMaxSizeGrowth");
extern sTun_3030 cSplashToggles_m_CrystalMinPushOffSpeed_3030 __asm__("cSplashToggles_m_CrystalMinPushOffSpeed");
extern sTun_3030 cSplashToggles_m_CrystalMaxPushOffSpeed_3030 __asm__("cSplashToggles_m_CrystalMaxPushOffSpeed");
extern sTun_3030 cSplashToggles_m_CrystalMaxVelocity_3030 __asm__("cSplashToggles_m_CrystalMaxVelocity");

struct sV2_3030 {
    float x, y;
    sV2_3030() {}
    sV2_3030(float ax, float ay) : x(ax), y(ay) {}
    sV2_3030(const sV2_3030& o) : x(o.x), y(o.y) {}
    float Length() const { return SqrtF(x * x + y * y); }
};

struct sPart_3030 {
    int dead;
    int active;
    sV2_3030 pos;
    sV2_3030 size;
    sV2_3030 vel;
    float age;
    float life;
    char pad28[0x40 - 0x28];
    float mSmallMovementTimeLeft;   // 0x40 (tCrystal's [O] names)
    float mSmallMovementX;
    float mSmallMovementY;
};

static inline float randf_3030()
{
    D_004A3AFC = ((D_004A3AFC * 0x18FCD + 0xE9507C) & 0x7FFFFF) | 0x3F800000;
    return *(float*)&D_004A3AFC - 1.0f;
}

static inline float randRange_3030(float lo, float hi)
{
    return lo + (hi - lo) * randf_3030();
}

static inline float clamp_3030(float v, float lo, float hi)
{
    return (v >= lo) ? MinOf(v, hi) : lo;
}

static inline sV2_3030 operator*(const sV2_3030& a, float s)
{
    return sV2_3030(a.x * s, a.y * s);
}

static inline float Length2_3030(const float& x, const float& y)
{
    return SqrtF(x * x + y * y);
}

static inline sV2_3030 Normalize_3030(const sV2_3030& v)
{
    float len = v.Length();
    if (len != 0.0f) {
        float inv = 1.0f / len;
        return sV2_3030(v.x * inv, v.y * inv);
    }
    return v;
}

static inline void addRand_3030(float& v, float lo, float hi)
{
    v += randRange_3030(lo, hi);
}

extern "C" void tCrystal_update_3030(sPart_3030* p, float t) __asm__("tCrystal_update");
/**
 * Moves a screen-splash ice crystal one frame and deactivates it when it expires or leaves the 640x480 screen.
 *
 * Ages it by 1/60; when its jiggle timer (+0x40) runs out it picks a new one ("Crsytal Min/Max Time In One Jiggle
 * Direction") and a new random jiggle (+0x44, +0x48, "Crystal Min/Max Velocity Jiggle X/Y") that is added to the
 * velocity every frame. It is pushed away from the screen centre (kSplashScreenCenter) by a random "Crystal Min/Max
 * Push Off Speed" scaled by how far @p cameraSpeed is above "Min Velocity For Pushoff" towards 120 (clamped 0-1), grows by a
 * random "Crystal Min/Max Size Growth", has its speed capped at "Crystal Maximum Velocity" and moves by its velocity.
 *
 * @param crystal  the crystal
 * @param cameraSpeed  the camera speed (km/h) from cSplashManager::update
 */
extern "C" void tCrystal_update_3030(sPart_3030* crystal, float cameraSpeed)
{
    crystal->mSmallMovementTimeLeft -= 1.0f / 60.0f;
    crystal->age += 1.0f / 60.0f;
    if (crystal->mSmallMovementTimeLeft < 0.0f) {
        crystal->mSmallMovementTimeLeft = randRange_3030(cSplashToggles_m_CrystalMinJiggleTime_3030.v,
                                                         cSplashToggles_m_CrystalMaxJiggleTime_3030.v);
        crystal->mSmallMovementX = randRange_3030(cSplashToggles_m_CrystalMinVelocityJiggleX_3030.v,
                                                  cSplashToggles_m_CrystalMaxVelocityJiggleX_3030.v);
        crystal->mSmallMovementY = randRange_3030(cSplashToggles_m_CrystalMinVelocityJiggleY_3030.v,
                                                  cSplashToggles_m_CrystalMaxVelocityJiggleY_3030.v);
    }
    crystal->vel.x += crystal->mSmallMovementX;
    crystal->vel.y += crystal->mSmallMovementY;
    sV2_3030 dir = Normalize_3030(sV2_3030(crystal->pos.x - kSplashScreenCenter.x,
                                           crystal->pos.y - kSplashScreenCenter.y));
    float k = clamp_3030((cameraSpeed - cSplashToggles_m_MinVelocityForPushoff_3030.v) / (120.0f - cSplashToggles_m_MinVelocityForPushoff_3030.v), 0.0f, 1.0f);
    {
        sV2_3030 push = dir * k * randRange_3030(cSplashToggles_m_CrystalMinPushOffSpeed_3030.v, cSplashToggles_m_CrystalMaxPushOffSpeed_3030.v);
        crystal->vel.x += push.x;
        crystal->vel.y += push.y;
    }
    float speed = Length2_3030(crystal->vel.x, crystal->vel.y);
    addRand_3030(crystal->size.x, cSplashToggles_m_CrystalMinSizeGrowth_3030.v, cSplashToggles_m_CrystalMaxSizeGrowth_3030.v);
    addRand_3030(crystal->size.y, cSplashToggles_m_CrystalMinSizeGrowth_3030.v, cSplashToggles_m_CrystalMaxSizeGrowth_3030.v);
    float maxSpeed = cSplashToggles_m_CrystalMaxVelocity_3030.v;
    if (speed > maxSpeed) {
        sV2_3030& velocity = crystal->vel;
        velocity = (speed != 0.0f ? sV2_3030(crystal->vel.x * (1.0f / speed), crystal->vel.y * (1.0f / speed)) : velocity) * maxSpeed;
    }
    crystal->pos.x += crystal->vel.x;
    crystal->pos.y += crystal->vel.y;
    if (crystal->age >= crystal->life || crystal->pos.x + crystal->size.x <= 0.0f || 640.0f <= crystal->pos.x - crystal->size.x
        || crystal->pos.y + crystal->size.y <= 0.0f || 480.0f <= crystal->pos.y - crystal->size.y) {
        crystal->active = 0;
    }
}
#endif

//100%
INCLUDE_ASM("visualfx/splashfx", render__8tCrystalR8t2Vector);
#ifdef SKIP_ASM
struct sV4_3418 {
    float x, y, z, w;
};
struct sPos_3418 {
    float x, y, z, w;
    float u, v;
    sPos_3418(float ax, float ay, const float& az = 0.0f, const float& aw = 1.0f) {
        u = ax;
        v = ay;
        x = ax;
        y = ay;
        w = aw;
        z = az;
    }
};

class cGfx_3418 {
public:
    char pad[0x10D8];
    virtual void v0(); virtual void v1(); virtual void v2(); virtual void v3();
    virtual void v4(); virtual void v5(); virtual void v6(); virtual void v7();
    virtual void v8(); virtual void v9(); virtual void v10(); virtual void v11();
    virtual void v12(); virtual void v13(); virtual void v14(); virtual void v15();
    virtual void v16(); virtual void v17(); virtual void v18(); virtual void v19();
    virtual void v20(); virtual void v21(); virtual void v22(); virtual void v23();
    virtual void v24(); virtual void v25(); virtual void v26(); virtual void v27();
    virtual void v28(); virtual void v29(); virtual void v30(); virtual void v31();
    virtual void v32(); virtual void v33(); virtual void v34(); virtual void v35();
    virtual void v36(); virtual void v37(); virtual void v38(); virtual void v39();
    virtual void v40(); virtual void v41(); virtual void v42(); virtual void v43();
    virtual void v44(); virtual void v45(); virtual void v46(); virtual void v47();
    virtual void v48(); virtual void v49(); virtual void v50(); virtual void v51();
    virtual void v52(); virtual void v53(); virtual void v54(); virtual void v55();
    virtual void v56(); virtual void v57(); virtual void v58(); virtual void v59();
    virtual void v60(); virtual void v61(); virtual void v62(); virtual void v63();
    virtual void v64(); virtual void v65(); virtual void v66(); virtual void v67();
    virtual void v68(); virtual void v69(); virtual void v70(); virtual void v71();
    virtual void v72(); virtual void v73(); virtual void v74(); virtual void v75();
    virtual void v76(); virtual void v77();
    virtual void DrawX(float, const sPos_3418&, const t3Vector&, const t2Vector&, const t2Vector&, const sV4_3418&, int);
};

// The crystal's texture: effect texture map entry 67 (cGraphicsMan::_EffectTexMap, 0x105C), read as a word.
static inline int crystalTexture_3418(cPS2GraphicsMan* graphicsMan)
{
    return graphicsMan->_EffectTexMap[67];
}

extern t2Vector tCrystal_render_uv0;
extern int tCrystal_render_uv0InitFlag;
extern t2Vector tCrystal_render_uv1;
extern int tCrystal_render_uv1InitFlag;

/**
 * Draws a screen-splash ice crystal as a rotated sprite offset by @p off.
 *
 * The alpha (first tint component) fades by 1 - (age / life)^2 and the angle is rotation + rotation change * age / life
 * degrees. Puts _EffectTexMap[67] into the current draw state's texture and calls cPS2GraphicsMan::DrawRotatedSprite
 * (virtual slot 79) with the crystal's size, UVs (0,0)-(1,1) kept in function statics, and count 1.
 * cSplashManager::render calls it.
 *
 * @param off  the screen offset added to the crystal position
 */
void tCrystal::render(t2Vector& off)
{
    if (tCrystal_render_uv0InitFlag == 0) {
        tCrystal_render_uv0.x = 0.0f;
        tCrystal_render_uv0InitFlag = 1;
        tCrystal_render_uv0.y = 0.0f;
    }
    if (tCrystal_render_uv1InitFlag == 0) {
        tCrystal_render_uv1InitFlag = 1;
        tCrystal_render_uv1.x = 1.0f;
        tCrystal_render_uv1.y = 1.0f;
    }
    float fade = mAge / mDeath;
    sV4_3418 col = *(sV4_3418*)&mColour[0];
    fade = 1.0f - fade * fade;
    col.x *= fade;
    *GrMan->m_pCurrentDrawState->m_textureState.m_texid = crystalTexture_3418(GrMan);
#if RETAIL_VTABLES
    ((cGfx_3418*)cGraphicsMan_TheGraphicsMan)->DrawX(
        deg2rad(mRotation + mAge / mDeath * mRotationChangeOverLifetime),
        sPos_3418(mPosition[0] + off.x, mPosition[1] + off.y), *(t3Vector*)&mSize[0], tCrystal_render_uv0,
        tCrystal_render_uv1, col, 1);
#else
    t4Vector pos;
    pos.x = mPosition[0] + off.x;
    pos.y = mPosition[1] + off.y;
    pos.z = 0.0f;
    pos.w = 1.0f;
    t2Vector halfSize(mSize[0], mSize[1]);
    tARGB tint(col.x, col.y, col.z, col.w);
    cGraphicsMan_TheGraphicsMan->DrawRotatedSprite(pos, halfSize, tCrystal_render_uv0, tCrystal_render_uv1, tint,
            deg2rad(mRotation + mAge / mDeath * mRotationChangeOverLifetime), 1);
#endif /* RETAIL_VTABLES */
}
#endif

//100%
INCLUDE_ASM("visualfx/splashfx", __14cSplashManageriUi);
#ifdef SKIP_ASM
/**
 * Constructs a splash manager for one view: an object node with empty pools of drops and ice crystals.
 *
 * Runs the cObjNode constructor with @p bucket, stores @p viewIndex (+0x10) and the vtable (+0xC), builds 30
 * drops (0x3C bytes from +0x1C) and 30 ice crystals (0x4C bytes from +0x724), clears the rest of the state
 * (+0x101C = 1.0) and resets it (cSplashManager::reset). Drop and crystal are the SplashToggles debug menu's words.
 *
 * @param bucket     passed to the cObjNode constructor (On Tour: const int bucket)
 * @param viewIndex  the view whose camera the splashes belong to
 */
// Particle emitter constructor: builds the two 30-entry element pools and resets the emitter state.
cSplashManager::cSplashManager(int bucket, unsigned int viewIndex)
    : cObjNode(bucket), mViewIndex(viewIndex), mNumActiveDrops(0), mNumActiveCrystals(0)
{
    mLastCameraPositionValid = 0;
    mLastCameraPosition.x = 0.0f;
    mLastCameraPosition.y = 0.0f;
    mLastCameraPosition.z = 0.0f;
    mLastCameraPosition.w = 1.0f;
    mLastCameraSpeed = 0.0f;
    mNumSplashesToAdd = 0.0f;
    cSplashManager::reset();
}
#endif

//100%
INCLUDE_ASM("visualfx/splashfx", _$_14cSplashManager);
#ifdef SKIP_ASM
/**
 * Destroys a splash manager; it owns nothing of its own, so its cObjNode part does the work and frees it when asked.
 */
cSplashManager::~cSplashManager()
{
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("visualfx/splashfx", AddCrystal__14cSplashManagerRC8t2Vectori);
#ifdef SKIP_ASM
extern "C" void tCrystal_init(tCrystal*, t2Vector*, int);

// PORT: float bit-pattern random number in [0,1) (seed reused as float storage).
static inline float randf_3640()
{
    D_004A3AFC = ((D_004A3AFC * 0x18FCD + 0xE9507C) & 0x7FFFFF) | 0x3F800000;
    return *(float*)&D_004A3AFC - 1.0f;
}

static inline float randRange_3640(float lo, float hi)
{
    return lo + (hi - lo) * randf_3640();
}

/**
 * Adds a group of @p n ice crystals around a screen position to the splash manager.
 *
 * Each crystal, while fewer than "Max Crystals" (cSplashToggles::m_NumIceCrystals) are active (+0x18), goes to @p
 * basePos plus a random offset within +/- "Crystal Group Spacing X/Y" (cSplashToggles::m_CrystalGroupSpacingX,
 * cSplashToggles::m_CrystalGroupSpacingY) and is started by tCrystal_init with its number in
 * the group; the active count then grows.
 *
 * @param basePos  the group position
 * @param n  how many crystals to add
 */
void cSplashManager::AddCrystal(const t2Vector& basePos, int n)
{
    for (int i = 0; i < n; i++) {
        if (mNumActiveCrystals < cSplashToggles::m_NumIceCrystals) {
            t2Vector off;
            off.x = randRange_3640(-cSplashToggles::m_CrystalGroupSpacingX, cSplashToggles::m_CrystalGroupSpacingX);
            off.y = randRange_3640(-cSplashToggles::m_CrystalGroupSpacingY, cSplashToggles::m_CrystalGroupSpacingY);
            t2Vector pos;
            pos.x = basePos.x + off.x;
            pos.y = basePos.y + off.y;
            tCrystal_init(&((&mCrystalList[0]))[mNumActiveCrystals], &pos, i);
            mNumActiveCrystals++;
        }
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("visualfx/splashfx", cSplashManager_AddDrop);
#ifdef SKIP_ASM
// tDrop_init reads its position through a const t2Vector&. The PS2 passes the by-value t2Vector as the address of a
// caller-made copy, which is what the definition reads; on the host it travels on the stack, so the host passes the
// copy by reference itself.
#ifdef HOST
extern "C" void tDrop_init_byRef(void* drop, const t2Vector& pos, void* range) __asm__("tDrop_init");
static inline void tDrop_init(void* drop, t2Vector pos, void* range)
{
    tDrop_init_byRef(drop, pos, range);
}
#else
extern "C" void tDrop_init(void *, t2Vector, void *);
#endif /* HOST */

/**
 * Adds one drop to the splash manager when fewer than "Max Drops" (cSplashToggles::m_NumDrops) are active.
 *
 * Starts the next free drop (0x3C bytes from +0x1C) with tDrop_init and bumps the active drop count (+0x14).
 * cSplashManager::update (a crystal shedding a drop) and cSplashManager::AddSplashes call it.
 *
 * @param vvsplashManager  the splash manager
 * @param basePos  the drop position (copied)
 * @param maxSize  the largest drop size
 */
extern "C" void cSplashManager_AddDrop(void *vvsplashManager, t2Vector *basePos, void *maxSize) {
    cSplashManager* vsplashManager = (cSplashManager*)vvsplashManager;
    cSplashManager* splashManager = (cSplashManager*)vsplashManager;
    int n = splashManager->mNumActiveDrops;
    if (n < cSplashToggles::m_NumDrops) {
        tDrop_init(&splashManager->mDropList[n], *basePos, maxSize);
        splashManager->mNumActiveDrops = splashManager->mNumActiveDrops + 1;
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("visualfx/splashfx", AddSplashes__14cSplashManager);
#ifdef SKIP_ASM
// PORT: float bit-pattern random number in [0,1) (seed reused as float storage).
static inline float randf_3810()
{
    D_004A3AFC = ((D_004A3AFC * 0x18FCD + 0xE9507C) & 0x7FFFFF) | 0x3F800000;
    return *(float*)&D_004A3AFC - 1.0f;
}

static inline float randScaled_3810(float s)
{
    return randf_3810() * s;
}

/**
 * Spawns the splashes owed this frame at random screen positions.
 *
 * Takes the whole part of the splash counter (+0x1024, On Tour mNumSplashesToAdd) and keeps the fraction. Each splash
 * goes to a random point of the 640x480 screen; with the chance "Percentage Ice Crystals"
 * (cSplashToggles::m_PercentageIceCrystal) it is a group of "Ice Crystal Minimum in Group" to "Maximum in Group"
 * crystals (BXrand, at least 1, all counted) added by cSplashManager::AddCrystal, otherwise one drop of "Drop Max Size"
 * (cSplashToggles::m_DropMaxSize) square added by cSplashManager_AddDrop. Quirk: the group
 * size is BXrand() % (maximum - minimum), a division by zero when the two settings are equal. cSplashManager::update
 * calls it.
 */
void cSplashManager::AddSplashes()
{
    float acc = mNumSplashesToAdd;
    int n = (int)acc;
    mNumSplashesToAdd = acc - (float)n;
    while (n > 0) {
        t2Vector pos;
        pos.x = randScaled_3810(640.0f);
        pos.y = randScaled_3810(480.0f);
        if (randf_3810() < cSplashToggles::m_PercentageIceCrystal) {
            int k = cSplashToggles::m_IceCrystalMinGrouping
                    + BXrand() % (unsigned int)(cSplashToggles::m_IceCrystalMaxGrouping
                            - cSplashToggles::m_IceCrystalMinGrouping);
            if (k <= 0)
                k = 1;
            n -= k;
            AddCrystal(pos, k);
        } else {
            t2Vector dropSize;
            dropSize.x = cSplashToggles::m_DropMaxSize;
            dropSize.y = cSplashToggles::m_DropMaxSize;
            cSplashManager_AddDrop(((char*)this), &pos, &dropSize);
            n--;
        }
    }
}
#endif

//100%
INCLUDE_ASM("visualfx/splashfx", reset__14cSplashManager);
#ifdef SKIP_ASM
/**
 * Resets the screen splash effect: no active drops or crystals and no remembered camera or snowfall.
 *
 * Clears the last-camera-position-valid flag (+0x100C), the splashes still to add (+0x1024), the active drop and
 * crystal counts (+0x14, +0x18) and the last snowfall intensity (+0x1028); the floats are cleared with integer zero
 * stores. Virtual (cSplashManager_vtbl +0x70); called by the constructor and, when a camera snaps, by cSplashManager::CameraSnapped.
 */
void cSplashManager::reset()
{
    mLastCameraPositionValid = 0;
    mNumSplashesToAdd = 0.0f;
    mNumActiveDrops = 0;
    mNumActiveCrystals = 0;
    mLastSnowfallIntensity = 0.0f;
}
#endif

//100%
INCLUDE_ASM("visualfx/splashfx", update__14cSplashManager);
#ifdef SKIP_ASM
// NOTE: tunable float member of a global record; splat names the field separately.
struct sTun_39E0 {
    float v;
};
extern sTun_39E0 cSplashToggles_m_DropMinSize_39E0 __asm__("cSplashToggles_m_DropMinSize");


struct sV2_39E0 {
    float x, y;
    sV2_39E0() {}
    sV2_39E0(float ax, float ay) : x(ax), y(ay) {}
    sV2_39E0 operator*(float s) const { return sV2_39E0(x * s, y * s); }
    float& X() { return x; }
    float& Y() { return y; }
};

struct sSmoke_39E0 {
    int active;
    char pad[0x3C - 4];
};

struct sPart_39E0 {
    int bursts;
    int active;
    sV2_39E0 pos;
    sV2_39E0 size;
    char pad[0x4C - 0x18];
};

struct sBase_39E0 {
    int pad[3];
};

struct sVBase_39E0 : sBase_39E0 {
    virtual void v0(); virtual void v1(); virtual void v2(); virtual void v3();
    virtual void v4(); virtual void v5(); virtual void v6(); virtual void v7();
    virtual void v8(); virtual void v9(); virtual void v10(); virtual void v11();
    virtual void v12(); virtual void Reset();
};

struct sEmitter_39E0 : sVBase_39E0 {
    unsigned int idx;
    int nSmoke;
    int nParts;
    sSmoke_39E0 smoke[30];
    sPart_39E0 parts[30];
    int hasPrev;
    t4Vector prevPos;
    float speed;
};

extern "C" void tDrop_update_39E0(sSmoke_39E0*, float) __asm__("tDrop_update");
extern "C" void tCrystal_update_39E0(sPart_39E0*, float) __asm__("tCrystal_update");

/**
 * Updates this view's screen splashes: tracks the camera speed, spawns ice crystals and lets them shed drops.
 *
 * Needs SplashToggles "Enable" (cSplashToggles::m_Enable) and an existing view. The speed is the view position's
 * change per frame times 60 * 0.036 (probably km/h); above 1000 (a camera cut) everything resets.
 * cSplashManager::AddSplashes spawns crystals, every drop and crystal is updated with the speed and dead ones are
 * replaced by the last. With a chance set by "Percentage Ice Crystal Spawn", one random crystal sheds a drop of 0.6 x
 * its size, at most "Max Spawn Per Crystal" times and only above "Drop Min Size".
 */
void cSplashManager::update()
{
    sEmitter_39E0* self = (sEmitter_39E0*)this;
    if (cSplashToggles::m_Enable == 0)
        return;
    cGameViewMan* w = SSXApp->Game->ViewMan;
    if (self->idx >= w->m_uiNumView)
        return;
    t4Vector pos = w->PlayerCamera[self->idx]->Pose.P;
    if (self->hasPrev) {
        t4Vector moved;
        Vec4SubOutCopy(&moved, pos, self->prevPos);
        self->speed = Vec4Length(moved) * 59.999996f * 0.036f;
    } else {
        self->speed = 0.0f;
        self->hasPrev = 1;
    }
    if (self->speed > 1000.0f) {
        reset();
        self->speed = 0.0f;
    }
    self->prevPos = pos;
    AddSplashes();

    int i = 0;
    while (i < self->nSmoke) {
        sSmoke_39E0* sm = &self->smoke[i];
        tDrop_update_39E0(sm, self->speed);
        if (sm->active) {
            i++;
        } else {
            self->smoke[i] = self->smoke[self->nSmoke - 1];
            self->nSmoke--;
        }
    }

    int pick = -1;
    union {
        unsigned int i;
        float f;
    } rnd;
    rnd.i = (BXrand() & 0x7FFFFF) | kFloatOneBits;
    if ((rnd.f - 1.0f) * (float)self->nParts / (float)cSplashToggles::m_NumIceCrystals
            < cSplashToggles::m_PercentageIceCrystalSpawnChance && self->nParts > 0)
        pick = BXrand() % self->nParts;

    i = 0;
    while (i < self->nParts) {
        sPart_39E0* part = &self->parts[i];
        tCrystal_update_39E0(part, self->speed);
        if (part->active) {
            if (pick == i && self->parts[i].bursts < cSplashToggles::m_MaxSpawnPerCrystal) {
                self->parts[i].bursts++;
                sV2_39E0 sz = part->size * 0.6f;
                if (sz.X() > cSplashToggles_m_DropMinSize_39E0.v && sz.Y() > cSplashToggles_m_DropMinSize_39E0.v)
                    cSplashManager_AddDrop(self, (t2Vector*)(&self->parts[i].pos), &sz);
            }
            i++;
        } else {
            self->parts[i] = self->parts[self->nParts - 1];
            self->nParts--;
        }
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("visualfx/splashfx", render__14cSplashManager);
#ifdef SKIP_ASM
// PORT: the unit declares tDrop_render's typed body by asm label (tDrop_render_impl above).
extern "C" void tDrop_render(tDrop*, const t2Vector*);

/**
 * Draws this view's splash drops and ice crystals as 2D sprites over the 640x480 screen.
 *
 * Needs SplashToggles "Enable" and "Render" and this view (mViewIndex) being the one rendered. When
 * cRenderStateMan::m_indoor (a script-controlled flag that also gates other lens effects) is set, it resets the
 * splashes instead (reset). Draws in its own 2D scene with a pushed copy of the default draw state
 * (sDrawState::s_defaultDrawState), offset by the current viewport window's corner (GetViewportWindow).
 */
void cSplashManager::render()
{
    if (cSplashToggles::m_Enable == 0)
        return;
    if (cSplashToggles::m_Render == 0)
        return;
    if (mViewIndex != SSXApp->Game->ViewMan->m_uiCurrentView)
        return;
    if (cRenderStateMan::m_indoor) {
        reset();
        return;
    }
    cPS2GraphicsMan* ps2GraphicsMan = cGraphicsMan_TheGraphicsMan;
    int i = 0;
    ps2GraphicsMan->PushViewport();
    const tRect& window = ps2GraphicsMan->GetViewportWindow();
    t2Vector off(window.X, window.Y);
    ps2GraphicsMan->SetViewportOrthographic(0.0f, 0.0f, 640.0f, 480.0f, 0.0f, 1.0f, 1, 0);
    ps2GraphicsMan->PushView();
    ps2GraphicsMan->SetView1(t4mat_Identity);
    ps2GraphicsMan->m_pCurrentDrawState[1] = ps2GraphicsMan->m_pCurrentDrawState[0];
    ps2GraphicsMan->m_pCurrentDrawState++;
    *ps2GraphicsMan->m_pCurrentDrawState = sDrawState::s_defaultDrawState;
    SetDrawBits(ps2GraphicsMan->m_pCurrentDrawState, 2, 8, 0x1F, 5);
    SetDrawBits(ps2GraphicsMan->m_pCurrentDrawState, 1, 2, 3, 23);
    SetDrawBits(ps2GraphicsMan->m_pCurrentDrawState, 1, 0, 3, 20);
    SetDrawBits(ps2GraphicsMan->m_pCurrentDrawState, 1, 0, 0xFF, 12);
    SetDrawBits(ps2GraphicsMan->m_pCurrentDrawState, 1, 0, 3, 0);
    SetDrawBits(ps2GraphicsMan->m_pCurrentDrawState, 2, 0, 0x7FFFF, 10);
    SetDrawBits(ps2GraphicsMan->m_pCurrentDrawState, 1, 1, 1, 22);
    for (i = 0; i < mNumActiveDrops; i++)
        tDrop_render(&mDropList[i], &off);
    for (i = 0; i < mNumActiveCrystals; i++)
        mCrystalList[i].render(off);
    ps2GraphicsMan->m_pCurrentDrawState--;
    ps2GraphicsMan->PopView();
    ps2GraphicsMan->PopViewport();
}
#endif

//100%
INCLUDE_ASM("visualfx/splashfx", ReportImpact);
#ifdef SKIP_ASM
// cSplashManager::ReportImpactLocal takes (impactPos, speed); the retail code here sets the speed up first, which this
// order reproduces (on the PS2 the float travels in $f12 either way). The host passes the definition's order.
#ifdef HOST
extern "C" void ReportImpactLocal__14cSplashManagerP8t4Vectorf(void* self, void* impactPos, float speed);
static inline void cSplashManager_ReportImpactLocal_4118(void* self, float speed, void* impactPos)
{
    ((cSplashManager*)self)->ReportImpactLocal((t4Vector*)impactPos, speed);
}
#else
extern "C" void cSplashManager_ReportImpactLocal_4118(void *, float, void *) __asm__("ReportImpactLocal__14cSplashManagerP8t4Vectorf");
#endif /* HOST */

/**
 * Reports a snow impact at a world position to the splash manager of every view.
 *
 * For each view of the game's view manager (m_uiNumView) it calls cSplashManager::ReportImpactLocal on
 * cGame::getSplashManager's result. The board-wake effect calls it with its burst point and strength.
 *
 * @param position  the impact position in the world
 * @param speed  the impact strength (a speed)
 */
extern "C" void ReportImpact(void *position, float speed) {
    unsigned int i = 0;
    if (SSXApp->Game->ViewMan->m_uiNumView != 0) {
        do {
            cSplashManager_ReportImpactLocal_4118(SSXApp->Game->getSplashManager(i++), speed, position);
        } while (i < SSXApp->Game->ViewMan->m_uiNumView);
    }
}
#endif

//100%
INCLUDE_ASM("visualfx/splashfx", CameraSnapped__14cSplashManagerP7cCamera);
#ifdef SKIP_ASM
/**
 * Tells the splash effects that a camera snapped: resets the splash manager of each view using that camera.
 *
 * Loops over the game's views (SSXApp->Game->ViewMan: m_uiNumView, cameras in PlayerCamera); where view i's camera
 * is @p camera and cGame::getSplashManager(game, i) returns a splash manager, it calls that manager's virtual
 * reset (slot 14, cSplashManager::reset), so no splashes carry over a camera cut. Called by cCameraController::snap
 * and cCameraController::snapCurrent (cameracontroller).
 *
 * @param camera  the camera that snapped
 */
void cSplashManager::CameraSnapped(cCamera* camera) {
    unsigned int i = 0;
    if (SSXApp->Game->ViewMan->m_uiNumView != 0) {
        do {
            cGame* game = SSXApp->Game;
            if (camera == game->ViewMan->PlayerCamera[i]) {
                if (game->getSplashManager(i) != 0) {
                    cSplashManager* splashMan = SSXApp->Game->getSplashManager(i);
                    splashMan->reset();
                }
            }
            i += 1;
        } while (i < SSXApp->Game->ViewMan->m_uiNumView);
    }
}
#endif

//100%
INCLUDE_ASM("visualfx/splashfx", ReportImpactLocal__14cSplashManagerP8t4Vectorf);
#ifdef SKIP_ASM
/**
 * Adds screen splashes for a snow impact near the view's camera.
 *
 * Nearness is 1 - (distance from the last camera position (+0x1010) to @p impactPos) / "Farthest Impact Distance"
 * (cSplashToggles::m_FarthestImpactDistance). When that is positive and the last snowfall intensity (+0x1028) is above
 * "Lowest Snowfall For Impacts", it adds nearness * clamp((@p speed * 0.036 - "Lowest Impact Intensity") / (120 -
 * that), 0, 1) * "Impact Multiplier" to the splash counter (+0x1024).
 *
 * @param impactPos  the impact position
 * @param speed  the impact strength (times 0.036, km/h)
 */
void cSplashManager::ReportImpactLocal(t4Vector* impactPos, float speed)
{
    float k = 1.0f - Vec4Length(mLastCameraPosition - *impactPos) / cSplashToggles::m_FarthestImpactDistance;
    if (k > 0.0f && mLastSnowfallIntensity > cSplashToggles::m_MinimumSnowfallForImpacts) {
        float lo = cSplashToggles::m_LowestImpactItensity;
        float impactRamp = (speed * 0.036f - lo) / (120.0f - lo);
        float impactWeight = (impactRamp >= 0.0f) ? MinOf(impactRamp, 1.0f) : 0.0f;
        mNumSplashesToAdd += k * impactWeight * cSplashToggles::m_ImpactMultiplier;
    }
}
#endif

//100%
INCLUDE_ASM("visualfx/splashfx", ReportSnowfall__14cSplashManagerf);
#ifdef SKIP_ASM
/**
 * Records the view's snowfall intensity and adds screen splashes for heavy snowfall.
 *
 * Stores @p intensity in mLastSnowfallIntensity. Above "Lowest Snowfall Amount"
 * (cSplashToggles::m_LowestSnowfallAmount) it adds @p intensity * (mLastCameraSpeed + 10) * "Snowfall Multiplier" /
 * 130 to the splash counter (mNumSplashesToAdd). The board-wake code calls it per view with the snow intensity.
 *
 * @param intensity  the snowfall intensity
 */
void cSplashManager::ReportSnowfall(float intensity)
{
    // stored through a reference: the plain member store sinks below the toggle load, unlike retail
    float& last = mLastSnowfallIntensity;
    last = intensity;
    if (cSplashToggles::m_LowestSnowfallAmount < intensity) {
        mNumSplashesToAdd += intensity * (mLastCameraSpeed + 10.0f)
                                            * (cSplashToggles::m_SnowfallMultiplier * 0.0076923077f);
    }
}
#endif
