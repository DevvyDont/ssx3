#include "common.h"
#include "vu0.h"
#include "camera/camera.h"
#include "util/surfprop.h"
#include "render/particle.h"
#include "main/gameviewman.h"
#include "bx/appman.h"
#include "visualfx/snowfall.h"
#include "visualfx/lensfx.h"
#include "visualfx/transitionman.h"
#include "visualfx/transitionobj.h"
#include "be/beintnewrace.h"
#include "visualfx/snowbox.h"
#include "units.h"
#include "placementnew.h" // cSnowFall's snow boxes, built in place in cMemMan_alloc blocks
#include "ai/riderhandler.h"
#include "render/ps2graphicsman.h"
#include "be/beintnetwork.h"
#include "scripter/ssxscriptengine.h"
#include "main/game.h"
#include "main/ssxapp.h"
#include "ai/ai.h"
#include "animation/rideranimbase.h"
#include "visualfx/renderstateman.h"
#include "visualfx/attachedemitterfx.h"
#include "ai/rideranim.h"
#include "visualfx/splashfx.h"
#include "bx/bxutil.h"
#include "bx/mathconst.h"
#include "bx/memory.h"
#include "object/flagnode.h"
#include "visualfx/ps2lensfx.h"
#include "visualfx/visualeffectsman.h"
#include "bx/math3d.h"

#ifdef SKIP_ASM
void* operator new[](unsigned int size, const char* tag, unsigned int flags, int d) __asm__("operator_new__FUi");
extern int D_004A3AFC;
// PORT: the seed is reinterpreted as a float in [1,2) through memory (type pun).
static inline float wakeRandE398()
{
    D_004A3AFC = ((D_004A3AFC * 0x18FCD + 0xE9507C) & 0x7FFFFF) | 0x3F800000;
    return *(float*)&D_004A3AFC - 1.0f;
}

void* operator new(unsigned int size, const char* tag, unsigned int flags, int d) __asm__("operator_new__FUi");
#endif

//100%
INCLUDE_ASM("visualfx/snowfall", __8cSnowBoxiiffff);
#ifdef SKIP_ASM
struct sMatD88 {
    t4Vector r[4];
};


// PORT: PS2-only VU0 inline asm (4x4 matrix copy).
static inline void wakeCopyMatD88(sMatD88* dst, const sMatD88* src)
{
#if EE_INLINE_ASM
    __asm__ __volatile__(
        "lqc2       $vf1, 0x0(%1)\n"
        "lqc2       $vf2, 0x10(%1)\n"
        "lqc2       $vf3, 0x20(%1)\n"
        "lqc2       $vf4, 0x30(%1)\n"
        "sqc2       $vf1, 0x0(%0)\n"
        "sqc2       $vf2, 0x10(%0)\n"
        "sqc2       $vf3, 0x20(%0)\n"
        "sqc2       $vf4, 0x30(%0)\n"
        :
        : "r"(dst), "r"(src)
        : "memory");
#else
    *dst = *src;
#endif /* EE_INLINE_ASM */
}

// PORT: PS2-only VU0 inline asm (scale matrix rows by the components of s).
static inline void wakeScaleMatD88(sMatD88* dst, const sMatD88* src, const t4Vector& s)
{
#if EE_INLINE_ASM
    __asm__ __volatile__(
        "lqc2       $vf1, %2\n"
        "lqc2       $vf4, 0x0(%1)\n"
        "lqc2       $vf5, 0x10(%1)\n"
        "lqc2       $vf6, 0x20(%1)\n"
        "lqc2       $vf7, 0x30(%1)\n"
        "vmulx.xyzw $vf8, $vf4, $vf1x\n"
        "vmuly.xyzw $vf9, $vf5, $vf1y\n"
        "vmulz.xyzw $vf10, $vf6, $vf1z\n"
        "vmulw.xyzw $vf11, $vf7, $vf1w\n"
        "sqc2       $vf8, 0x0(%0)\n"
        "sqc2       $vf9, 0x10(%0)\n"
        "sqc2       $vf10, 0x20(%0)\n"
        "sqc2       $vf11, 0x30(%0)\n"
        :
        : "r"(dst), "r"(src), "m"(s)
        : "memory");
#else
    sMatD88 result;
    result.r[0].x = src->r[0].x * s.x;
    result.r[0].y = src->r[0].y * s.x;
    result.r[0].z = src->r[0].z * s.x;
    result.r[0].w = src->r[0].w * s.x;
    result.r[1].x = src->r[1].x * s.y;
    result.r[1].y = src->r[1].y * s.y;
    result.r[1].z = src->r[1].z * s.y;
    result.r[1].w = src->r[1].w * s.y;
    result.r[2].x = src->r[2].x * s.z;
    result.r[2].y = src->r[2].y * s.z;
    result.r[2].z = src->r[2].z * s.z;
    result.r[2].w = src->r[2].w * s.z;
    result.r[3].x = src->r[3].x * s.w;
    result.r[3].y = src->r[3].y * s.w;
    result.r[3].z = src->r[3].z * s.w;
    result.r[3].w = src->r[3].w * s.w;
    *dst = result;
#endif /* EE_INLINE_ASM */
}

/**
 * Constructs one snowfall box for a view.
 *
 * Zeroes the state fields, sets the wind scale (+0xA4..+0xAC) to 1 and the reset flag (+0xB0), stores the view at +0x0,
 * the type at +0x4 and the four floats at +0xC, +0x14, +0x18 and +0x1C, takes three BXrand values for +0x98..+0xA0, and
 * sets the matrix at +0x50 to the identity scaled by @p boxScale, with the position at +0x20 at the origin.
 *
 * @param viewNum  the view this box belongs to (On Tour viewNum)
 * @param snowBoxType  kind of snow box (On Tour eSnowBoxType snowBoxType)
 * @param boxScale  size of the box (On Tour boxScale)
 * @param flakeSize  flake size (On Tour flakeSize)
 * @param opacity  flake opacity (On Tour opacity)
 * @param gravity  fall speed (On Tour gravity)
 */
cSnowBox::cSnowBox(int viewNum, int snowBoxType, float boxScale, float flakeSize, float opacity, float gravity)
{
    mNumFlakes = 0;
    mWindScale = 0.0f;
    mOffset.x = 0.0f;
    mOffset.y = 0.0f;
    mOffset.z = 0.0f;
    mOffset.w = 1.0f;
    mWindNext.x = 0.0f;
    mWindNext.y = 0.0f;
    mWindNext.z = 0.0f;
    mWindNext.w = 0.0f;
    mWindLast.x = 0.0f;
    mWindLast.y = 0.0f;
    mWindLast.z = 0.0f;
    mWindLast.w = 0.0f;
    mCurrentTimeToWindChange = 0.0f;
    mTotalTimeToWindChange = 0.0f;
    mColourR = 1.0f;
    mColourG = 1.0f;
    mColourB = 1.0f;
    mViewNum = viewNum;
    mSnowBoxType = snowBoxType;
    mBoxScale = boxScale;
    mFlakeSize = flakeSize;
    mOpacity = opacity;
    mGravity = gravity;
    mResetWind = 1;
    mRandSeed = BXrand();
    mRandSeed2 = BXrand();
    mRandSeed3 = BXrand();
    wakeCopyMatD88((sMatD88*)&mBoxMatrix, (sMatD88*)&t4mat_Identity);
    {
        sMatD88 scaledCopy;
        t4Vector scale;
        sMatD88 scaled;
        scale.x = mBoxScale;
        scale.y = mBoxScale;
        scale.z = mBoxScale;
        scale.w = 1.0f;
        wakeScaleMatD88(&scaled, (sMatD88*)&mBoxMatrix, scale);
        wakeCopyMatD88(&scaledCopy, &scaled);
        wakeCopyMatD88((sMatD88*)&mBoxMatrix, &scaledCopy);
    }
    {
        t4Vector origin;
        origin.x = 0.0f;
        origin.y = 0.0f;
        origin.z = 0.0f;
        origin.w = 1.0f;
        *(&mOffset) = origin;
    }
}
#endif

//100%
INCLUDE_ASM("visualfx/snowfall", cSnowBox_resetWind__FPv);
#ifdef SKIP_ASM
/**
 * Resets a snow box's wind so it is recomputed.
 *
 * Zeroes +0x90 and +0x94 and sets +0xB0 to 1.
 */
void cSnowBox::resetWind()
{
    mTotalTimeToWindChange = 0.0f;
    mResetWind = 1;
    mCurrentTimeToWindChange = 0.0f;
}
#endif

//100%
INCLUDE_ASM("visualfx/snowfall", _$_8cSnowBox);
#ifdef SKIP_ASM
/**
 * Destroys a snow box.
 *
 * Has nothing to release; frees the object with operator delete when bit 0 of g++'s delete flag is set.
 */
cSnowBox::~cSnowBox()
{
}
#endif

//100%
INCLUDE_ASM("visualfx/snowfall", cSnowBox_update);
#ifdef SKIP_ASM
// t4Vector with EA's 4-float constructor.
struct t4VectorXYZW : t4Vector {
    t4VectorXYZW(float ax, float ay, float az, float aw) { x = ax; y = ay; z = az; w = aw; }
};


static inline float FXRand_4F50(float lo, float hi)
{
    return lo + (hi - lo) * wakeRandE398();
}

static inline float deg2rad_4F50(float d)
{
    return deg2rad(d);
}

static inline void sincos_4F50(float a, float& s, float& c)
{
    int i = (int)(a * 81.48733f) & 0x1FF;
    s = cSinCosTable_gSinCosTable[i];
    c = cSinCosTable_gSinCosTable[i + 0x80];
}

static inline void BringIntoRange_4F50(float& v, float range)
{
    if (v > range * 0.5f) {
        float q = v / range;
        v = (q - (float)(int)q) * range - range;
    } else if (v < -(range * 0.5f)) {
        float q = v / range;
        v = (q - (float)(int)q) * range + range;
    }
}

/**
 * Updates a snow box for this frame: takes its flake settings from the snowfall parameters, varies the wind and moves
 * the box offset.
 *
 * A flake box (mSnowBoxType 0) takes its opacity and colour from the flake colour, mNumFlakes = mFlakeRatio * 500,
 * mWindScale = mFlakeWindRatio * 500 and mFlakeSize; a fluff box (1) the fluff colour, mFluffRatio * 6 flakes and
 * mFluffWindRatio * 250 wind. When the wind timer mCurrentTimeToWindChange runs out the old wind mWindNext is kept in
 * mWindLast and a new one is picked: the strength along the mWindRotation angle, mixed with random flurries by
 * mSnowFlurries, for 1 to 5 seconds. mOffset moves by the blended wind and the fall (mGravity * mGravityMultiplier)
 * times the frame time (1 / cAppMan_TheAppMan->TimerHz) and is wrapped into the box size mBoxScale. cSnowFall_update
 * calls it per box.
 *
 * @param params  the snowfall parameters filled by cSnowFall_update
 */
void cSnowBox::update(const tWorldPainterSnowfallParameters& params)
{
    switch (mSnowBoxType) {
    case 0:
        mOpacity = params.mFlakeColourA;
        mColourR = params.mFlakeColourR;
        mColourG = params.mFlakeColourG;
        mColourB = params.mFlakeColourB;
        mNumFlakes = (int)(params.mFlakeRatio * 500.0f);
        mWindScale = params.mFlakeWindRatio * 500.0f;
        mFlakeSize = params.mFlakeSize;
        break;
    case eSnowBoxFluff:
        mOpacity = params.mFluffColourA;
        mColourR = params.mFluffColourR;
        mColourG = params.mFluffColourG;
        mColourB = params.mFluffColourB;
        mNumFlakes = (int)(params.mFluffRatio * 6.0f);
        mWindScale = params.mFluffWindRatio * 250.0f;
        break;
    }
    const float kTimeDiff = 1.0f / (float)cAppMan_TheAppMan->TimerHz;
    float windBlend;
    float x;
    float y;
    float z;
    mCurrentTimeToWindChange -= kTimeDiff;
    if (mCurrentTimeToWindChange < 0.0f) {
        mWindLast = mWindNext;
        float windSin;
        float windCos;
        sincos_4F50(deg2rad_4F50(params.mWindRotation), windSin, windCos);
        t4VectorXYZW windBaseRotated(mWindScale * windCos, mWindScale * windSin, 0.0f, 0.0f);
        t4VectorXYZW windBaseFlurries(
            windBaseRotated.x * (1.0f - params.mSnowFlurries) +
                params.mSnowFlurries * FXRand_4F50(-mWindScale, mWindScale),
            windBaseRotated.y * (1.0f - params.mSnowFlurries) +
                params.mSnowFlurries * FXRand_4F50(-mWindScale, mWindScale),
            params.mSnowFlurries * FXRand_4F50(-mWindScale, mWindScale), 0.0f);
        mWindNext = windBaseFlurries;
        mCurrentTimeToWindChange = mTotalTimeToWindChange = FXRand_4F50(1.0f, 5.0f);
        if (mResetWind) {
            mWindLast = mWindNext;
            mResetWind = 0;
        }
    }
    windBlend = mCurrentTimeToWindChange / mTotalTimeToWindChange;
    Vec4AddInPlaceSplit(mOffset, Vec4Scale(Vec4Add(Vec4Scale(mWindNext, 1.0f - windBlend),
                                                         Vec4Scale(mWindLast, windBlend)),
                                             kTimeDiff));
    Vec4AddInPlaceSplit(mOffset, Vec4ScaleOffsettable(mGravity * params.mGravityMultiplier * kTimeDiff,
                                                      t4vect_ZAxis));
    x = mOffset.x;
    y = mOffset.y;
    z = mOffset.z;
    BringIntoRange_4F50(x, mBoxScale);
    BringIntoRange_4F50(y, mBoxScale);
    BringIntoRange_4F50(z, mBoxScale);
    mOffset = t4VectorXYZW(x, y, z, 1.0f);
}
#endif

//100%
INCLUDE_ASM("visualfx/snowfall", cSnowBox_updateForCameraPosition);
#ifdef SKIP_ASM
// t4Vector with On Tour's t4Vector() and t4Vector(float, float, float, float) constructors (the snow and speed boost
// temporaries), and the placement new[] cSnowFall's constructor runs over its camera positions.
struct t4VectorCtor : t4Vector {
    t4VectorCtor() {}
    t4VectorCtor(float ax, float ay, float az, float aw)
    {
        x = ax;
        y = ay;
        z = az;
        w = aw;
    }
    void* operator new[](unsigned int, void* p) { return p; }
};

static inline void wakeWrap5430(float& r, float v, float s)
{
    if (v > s * 0.5f) {
        float q = v / s;
        r = (q - (float)(int)q) * s - s;
    } else if (v < -(s * 0.5f)) {
        float q = v / s;
        r = (q - (float)(int)q) * s + s;
    }
}

/**
 * Moves a snow box's offset by the camera's movement and wraps it back into the box size.
 *
 * Subtracts @p delta from mOffset and wraps each axis into the box size (mBoxScale). cSnowFall_render calls it with
 * the camera's change in position.
 *
 * @param delta  the camera movement since the last frame
 */
void cSnowBox::updateForCameraPosition(const t4Vector& delta)
{
    Vec4SubInPlace(mOffset, delta);
    float x = mOffset.x;
    float y = mOffset.y;
    float z = mOffset.z;
    float px = x;
    float py = y;
    float pz = z;
    wakeWrap5430(x, px, mBoxScale);
    wakeWrap5430(y, py, mBoxScale);
    wakeWrap5430(z, pz, mBoxScale);
    mOffset = t4VectorCtor(x, y, z, 1.0f);
}
#endif

//100%
INCLUDE_ASM("visualfx/snowfall", cSnowBox_render);
#ifdef SKIP_ASM
// t4Matrix copied through the VU0 registers (lqc2/sqc2), as retail's inlined matrix copies.
struct t4MatrixVu0 : t4Matrix {
    t4MatrixVu0() {}
    t4MatrixVu0(const t4MatrixVu0& o)
    {
        Mat4CopyVolatile(this, &o);
    }
};





// PORT: 128-bit TImode quadword (the PC port needs a 16-byte struct); retail takes the axes' addresses into a register
// (lui/addiu) before the lqc2, as for a TImode object.
typedef int cQuad128 __attribute__((mode(TI)));
extern cQuad128 t4vect_XAxis_view __asm__("t4vect_XAxis");
extern cQuad128 t4vect_YAxis_view __asm__("t4vect_YAxis");
extern cQuad128 t4vect_ZAxis_view __asm__("t4vect_ZAxis");

// PORT: PS2-only VU0 inline asm (4x4 matrix * matrix).
static inline t4MatrixVu0 wakeMulMat55D8(const t4Matrix& a, const t4Matrix& b)
{
#if EE_INLINE_ASM
    t4MatrixVu0 r;
    __asm__ __volatile__(
        "lqc2      $vf4, 0x0(%1)\n"
        "lqc2      $vf5, 0x10(%1)\n"
        "lqc2      $vf6, 0x20(%1)\n"
        "lqc2      $vf7, 0x30(%1)\n"
        "lqc2      $vf8, 0x0(%2)\n"
        "lqc2      $vf9, 0x10(%2)\n"
        "lqc2      $vf10, 0x20(%2)\n"
        "lqc2      $vf11, 0x30(%2)\n"
        "vmulax.xyzw ACC, $vf4, $vf8x\n"
        "vmadday.xyzw ACC, $vf5, $vf8y\n"
        "vmaddaz.xyzw ACC, $vf6, $vf8z\n"
        "vmaddw.xyzw $vf12, $vf7, $vf8w\n"
        "vmulax.xyzw ACC, $vf4, $vf9x\n"
        "vmadday.xyzw ACC, $vf5, $vf9y\n"
        "vmaddaz.xyzw ACC, $vf6, $vf9z\n"
        "vmaddw.xyzw $vf13, $vf7, $vf9w\n"
        "vmulax.xyzw ACC, $vf4, $vf10x\n"
        "vmadday.xyzw ACC, $vf5, $vf10y\n"
        "vmaddaz.xyzw ACC, $vf6, $vf10z\n"
        "vmaddw.xyzw $vf14, $vf7, $vf10w\n"
        "vmulax.xyzw ACC, $vf4, $vf11x\n"
        "vmadday.xyzw ACC, $vf5, $vf11y\n"
        "vmaddaz.xyzw ACC, $vf6, $vf11z\n"
        "vmaddw.xyzw $vf15, $vf7, $vf11w\n"
        "sqc2      $vf12, 0x0(%0)\n"
        "sqc2      $vf13, 0x10(%0)\n"
        "sqc2      $vf14, 0x20(%0)\n"
        "sqc2      $vf15, 0x30(%0)\n"
        :
        : "r"(&r), "r"(&a), "r"(&b)
        : "memory");
    return r;
#else
    t4MatrixVu0 r;
    t4MatrixVu0 result;
    for (int i = 0; i < 4; i++) {
        result.row[i].x = a.row[0].x * b.row[i].x + a.row[1].x * b.row[i].y + a.row[2].x * b.row[i].z
            + a.row[3].x * b.row[i].w;
        result.row[i].y = a.row[0].y * b.row[i].x + a.row[1].y * b.row[i].y + a.row[2].y * b.row[i].z
            + a.row[3].y * b.row[i].w;
        result.row[i].z = a.row[0].z * b.row[i].x + a.row[1].z * b.row[i].y + a.row[2].z * b.row[i].z
            + a.row[3].z * b.row[i].w;
        result.row[i].w = a.row[0].w * b.row[i].x + a.row[1].w * b.row[i].y + a.row[2].w * b.row[i].z
            + a.row[3].w * b.row[i].w;
    }
    r = result;
    return r;
#endif /* EE_INLINE_ASM */
}

// PORT: PS2-only VU0 inline asm (a += b).
static inline void wakeAddEq55D8(t4Vector& a, const cQuad128& b)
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
    t4Vector bv; // b holds a t4Vector's bits
    __builtin_memcpy(&bv, &b, sizeof(bv));
    a.x += bv.x;
    a.y += bv.y;
    a.z += bv.z;
    a.w += bv.w;
#endif /* EE_INLINE_ASM */
}

// PORT: PS2-only VU0 inline asm (a -= b).
static inline void wakeSubEq55D8(t4Vector& a, const cQuad128& b)
{
#if EE_INLINE_ASM
    __asm__(
        "lqc2      $vf3, %0\n"
        "lqc2      $vf4, %1\n"
        "vsub.xyzw $vf5, $vf3, $vf4\n"
        "sqc2      $vf5, %0\n"
        : "+m"(a)
        : "m"(b)
        : "memory");
#else
    t4Vector bv; // b holds a t4Vector's bits
    __builtin_memcpy(&bv, &b, sizeof(bv));
    a.x -= bv.x;
    a.y -= bv.y;
    a.z -= bv.z;
    a.w -= bv.w;
#endif /* EE_INLINE_ASM */
}

/**
 * Draws one snow box: builds its draw record and hands it to the graphics manager.
 *
 * Does nothing while the box has no flakes (mNumFlakes). The record holds @p snowMatrix times mBoxMatrix, mOffset
 * divided by mBoxScale and shifted by one box toward the cell (@p x, @p y, @p z) to (x+1, y+1, z+1), minus 1.5; the
 * colour (mColourR..B) and mOpacity times 128; mNumFlakes and the three random seeds; and the cell bounds with
 * mFlakeSize and mBoxScale. Type 0 (mSnowBoxType) draws through RenderSnowBoxFlakes (GrMan slot 85), type 1 through
 * RenderSnowBoxFluffs (slot 86). cSnowFall_render calls it for each box.
 *
 * @param snowMatrix  the snow matrix
 * @param x  minimum x of the cell
 * @param y  minimum y of the cell
 * @param z  minimum z of the cell
 */
void cSnowBox::render(t4Matrix& snowMatrix, float x, float y, float z)
{
    if (mNumFlakes == 0) {
        return;
    }
    float x1 = x + 1.0f;
    float y1 = y + 1.0f;
    float z1 = z + 1.0f;
    tSnowBoxData info;
    Mat4CopyVolatile(info.mSnowBoxToWorldMatrix, wakeMulMat55D8(snowMatrix, mBoxMatrix));
    t4Vector tempVec = Vec4Div(mOffset, mBoxScale);
    info.mParticleOffset = tempVec;
    float red = mColourR * 128.0f;
    float green = mColourG * 128.0f;
    float blue = mColourB * 128.0f;
    float alpha = mOpacity * 128.0f;
    tempVec.y = green;
    info.mNumFlakes = mNumFlakes;
    info.mRandSeed = mRandSeed;
    info.mRandSeed2 = mRandSeed2;
    info.mRandSeed3 = mRandSeed3;
    info.mFlakeSize = mFlakeSize;
    info.mBoxScale = mBoxScale;
    tempVec.x = red;
    tempVec.z = blue;
    info.mMinX = x;
    info.mMinY = y;
    info.mMinZ = z;
    info.mMaxX = x1;
    info.mMaxY = y1;
    info.mMaxZ = z1;
    tempVec.w = alpha;
    *(t4Vector*)&info.mColour = tempVec; // the colour as one quadword (tARGB, same layout as t4Vector here)
    if (info.mParticleOffset.x < x + -0.5f) {
        wakeAddEq55D8(info.mParticleOffset, t4vect_XAxis_view);
    }
    if (x1 + 0.5f < info.mParticleOffset.x) {
        wakeSubEq55D8(info.mParticleOffset, t4vect_XAxis_view);
    }
    if (info.mParticleOffset.y < y + -0.5f) {
        wakeAddEq55D8(info.mParticleOffset, t4vect_YAxis_view);
    }
    if (y1 + 0.5f < info.mParticleOffset.y) {
        wakeSubEq55D8(info.mParticleOffset, t4vect_YAxis_view);
    }
    if (info.mParticleOffset.z < z + -0.5f) {
        wakeAddEq55D8(info.mParticleOffset, t4vect_ZAxis_view);
    }
    if (z1 + 0.5f < info.mParticleOffset.z) {
        wakeSubEq55D8(info.mParticleOffset, t4vect_ZAxis_view);
    }
    tempVec.x = 1.5f;
    tempVec.y = 1.5f;
    tempVec.z = 1.5f;
    tempVec.w = 0.0f;
    Vec4SubInPlace(info.mParticleOffset, tempVec);
    switch (mSnowBoxType) {
    case 0: {
        GrMan->RenderSnowBoxFlakes(info);
        break;
    }
    case eSnowBoxFluff: {
        GrMan->RenderSnowBoxFluffs(info);
        break;
    }
    }
}
#endif

//100%
INCLUDE_ASM("visualfx/snowfall", cSnowFall_cSnowFall);
#ifdef SKIP_ASM
extern "C" void* cMemMan_alloc(int size, const char* tag, unsigned int flags, int d);

/**
 * Constructs the falling snow: six snow boxes ("SnowBox") per view, the second set only for two players.
 *
 * Each view gets four boxes of one kind (sizes probably 1500, 1500, 2000 and 3000) and two of another kind
 * (probably the fluff). cMemMan_validate (unknown) is called before and after.
 *
 * @param bucket  update bucket (On Tour const int bucket)
 */
cSnowFall::cSnowFall(int bucket) : cObjNode(bucket)
{
    new (mLastCameraPosition) t4VectorCtor[2];
    cMemMan_validate();
    for (int i = 11; i >= 0; i--) {
        mSnowBoxes[i] = 0;
    }
    for (int j = 0; j < 2; j++) {
        mLastCameraPosition[j] = t4VectorCtor(0.0f, 0.0f, 0.0f, 1.0f);
    }
    mSnowBoxes[0] = new (cMemMan_alloc(sizeof(cSnowBox), "SnowBox", 0, 0))
        cSnowBox(0, eSnowBoxFlake, 1500.0f, 3.0f, 1.0f, -200.0f);
    mSnowBoxes[1] = new (cMemMan_alloc(sizeof(cSnowBox), "SnowBox", 0, 0))
        cSnowBox(0, eSnowBoxFlake, 1500.0f, 3.0f, 1.0f, -200.0f);
    mSnowBoxes[2] = new (cMemMan_alloc(sizeof(cSnowBox), "SnowBox", 0, 0))
        cSnowBox(0, eSnowBoxFlake, 2000.0f, 3.0f, 1.0f, -200.0f);
    mSnowBoxes[3] = new (cMemMan_alloc(sizeof(cSnowBox), "SnowBox", 0, 0))
        cSnowBox(0, eSnowBoxFlake, 3000.0f, 3.0f, 1.0f, -200.0f);
    mSnowBoxes[4] = new (cMemMan_alloc(sizeof(cSnowBox), "SnowBox", 0, 0))
        cSnowBox(0, eSnowBoxFluff, 2000.0f, 600.0f, 0.06f, -100.0f);
    mSnowBoxes[5] = new (cMemMan_alloc(sizeof(cSnowBox), "SnowBox", 0, 0))
        cSnowBox(0, eSnowBoxFluff, 2000.0f, 600.0f, 0.06f, -100.0f);
    if (SSXApp->Game->AI->NumberOfPlayersAllocated >= 2) {
        mSnowBoxes[6] = new (cMemMan_alloc(sizeof(cSnowBox), "SnowBox", 0, 0))
            cSnowBox(1, eSnowBoxFlake, 1500.0f, 3.0f, 1.0f, -200.0f);
        mSnowBoxes[7] = new (cMemMan_alloc(sizeof(cSnowBox), "SnowBox", 0, 0))
            cSnowBox(1, eSnowBoxFlake, 1500.0f, 3.0f, 1.0f, -200.0f);
        mSnowBoxes[8] = new (cMemMan_alloc(sizeof(cSnowBox), "SnowBox", 0, 0))
            cSnowBox(1, eSnowBoxFlake, 2000.0f, 3.0f, 1.0f, -200.0f);
        mSnowBoxes[9] = new (cMemMan_alloc(sizeof(cSnowBox), "SnowBox", 0, 0))
            cSnowBox(1, eSnowBoxFlake, 3000.0f, 3.0f, 1.0f, -200.0f);
        mSnowBoxes[10] = new (cMemMan_alloc(sizeof(cSnowBox), "SnowBox", 0, 0))
            cSnowBox(1, eSnowBoxFluff, 2000.0f, 600.0f, 0.06f, -100.0f);
        mSnowBoxes[11] = new (cMemMan_alloc(sizeof(cSnowBox), "SnowBox", 0, 0))
            cSnowBox(1, eSnowBoxFluff, 2000.0f, 600.0f, 0.06f, -100.0f);
    }
    cMemMan_validate();
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("visualfx/snowfall", _$_9cSnowFall);
#ifdef SKIP_ASM
/**
 * Destroys the falling snow: deletes its twelve snow boxes (checking the heap before and after); the cObjNode part does
 * the rest and frees it when asked.
 */
cSnowFall::~cSnowFall()
{
    cMemMan_validate();
    int i;
    for (i = 0; i < 12; i++) {
        int* snowBox = ((int*)mSnowBoxes[i]);
        delete (cSnowBox*)snowBox;
    }
    cMemMan_validate();
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("visualfx/snowfall", cSnowFall_update);
#ifdef SKIP_ASM
/**
 * Updates the falling snow from each view's snow settings, then advances every snow box with its view's
 * settings.
 *
 * The settings (snow and wind intensity, fluff, flake size, wind rotation, flurries, gravity and two colours)
 * come from the debug snowfall toggles when cSnowfallToggles::m_EnableTest is set. Otherwise they come from
 * the render-state manager (entries 6 and 7). The snow intensity also goes to cSplashManager_ReportSnowfall with the view's
 * cGame_getSplashManager object.
 *
 */
void cSnowFall::update()
{
    tWorldPainterSnowfallParameters params[2];
    unsigned int i;
    for (i = 0; i < SSXApp->Game->ViewMan->m_uiNumView; i++) {
        if (cSnowfallToggles::m_EnableTest != 0) {
            params[i].mFlakeRatio = cSnowfallToggles::m_TestSnowIntensity;
            params[i].mFlakeWindRatio = cSnowfallToggles::m_TestWindIntensity;
            params[i].mFluffRatio = cSnowfallToggles::m_SnowFluffItensity;
            params[i].mFluffWindRatio = cSnowfallToggles::m_SnowFluffWindIntensity;
            params[i].mFlakeSize = cSnowfallToggles::m_TestFlakeSize;
            params[i].mWindRotation = cSnowfallToggles::m_TestWindRotation;
            params[i].mSnowFlurries = cSnowfallToggles::m_TestSnowFlurries;
            params[i].mGravityMultiplier = cSnowfallToggles::m_SnowGravityMultiplier;
            const tARGB* flakeColour = &cSnowfallToggles::m_SnowFlakeColour;
            params[i].mFlakeColourA = flakeColour->A;
            params[i].mFlakeColourR = flakeColour->R;
            params[i].mFlakeColourG = flakeColour->G;
            params[i].mFlakeColourB = flakeColour->B;
            const tARGB* fluffColour = &cSnowfallToggles::m_SnowFluffColour;
            params[i].mFluffColourA = fluffColour->A;
            params[i].mFluffColourR = fluffColour->R;
            params[i].mFluffColourG = fluffColour->G;
            params[i].mFluffColourB = fluffColour->B;
        } else {
            int k = (i == 0) ? 6 : 7;
            params[i].mFlakeRatio = cRenderStateMan::SnowIntensity(k);
            params[i].mFlakeWindRatio = cRenderStateMan::WindIntensity(k);
            params[i].mFluffRatio = cRenderStateMan::SnowFluffItensity(k);
            params[i].mFluffWindRatio = cRenderStateMan::SnowFluffWindIntensity(k);
            params[i].mFlakeSize = cRenderStateMan::FlakeSize(k);
            params[i].mWindRotation = cRenderStateMan::WindRotation(k);
            params[i].mSnowFlurries = cRenderStateMan::SnowFlurries(k);
            params[i].mGravityMultiplier = cRenderStateMan::SnowGravityMultiplier(k);
            params[i].mFlakeColourA = cRenderStateMan::SnowFlakeColourA(k);
            params[i].mFlakeColourR = cRenderStateMan::SnowFlakeColourR(k);
            params[i].mFlakeColourG = cRenderStateMan::SnowFlakeColourG(k);
            params[i].mFlakeColourB = cRenderStateMan::SnowFlakeColourB(k);
            params[i].mFluffColourA = cRenderStateMan::SnowFluffColourA(k);
            params[i].mFluffColourR = cRenderStateMan::SnowFluffColourR(k);
            params[i].mFluffColourG = cRenderStateMan::SnowFluffColourG(k);
            params[i].mFluffColourB = cRenderStateMan::SnowFluffColourB(k);
        }
        SSXApp->Game->getSplashManager(i)->ReportSnowfall(params[i].mFlakeRatio);
    }
    int j;
    for (j = 0; j < 12; j++) {
        cSnowBox* snowBox = mSnowBoxes[j];
        if (snowBox != 0) {
            snowBox->update(params[snowBox->mViewNum]);
        }
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("visualfx/snowfall", cSnowFall_render);
#ifdef SKIP_ASM
// The view matrix copy: a t4Matrix assigned through the VU0 registers (lqc2/sqc2), as retail's inlined copy.
struct t4MatrixVu0Set : t4Matrix {
    t4MatrixVu0Set& operator=(const t4Matrix& o)
    {
        Mat4CopySetReorderVolatile(this, &o);
        return *this;
    }
};

extern sDrawState sDrawState_s_defaultDrawState_6008[] __asm__("sDrawState_s_defaultDrawState");

static inline cGameViewMan* riders_6008()
{
    return SSXApp->Game->ViewMan;
}

static inline void rsSetA_6008(cPS2GraphicsMan* ctx, int mask, int shift, int v)
{
    ctx->m_pCurrentDrawState->m_bitGroups[1] = ((int)ctx->m_pCurrentDrawState->m_bitGroups[1] & ~mask)
        | ((v << shift) & mask);
}

static inline void rsSetB_6008(cPS2GraphicsMan* ctx, int mask, int shift, int v)
{
    ctx->m_pCurrentDrawState->m_bitGroups[2] = ((int)ctx->m_pCurrentDrawState->m_bitGroups[2] & ~mask)
        | ((v << shift) & mask);
}

/**
 * Draws the falling snow for the current view, moving its boxes with the camera.
 *
 * The boxes of the current view move by that view's camera position change since the last frame
 * (mLastCameraPosition). The cell the boxes draw in starts at the camera direction times 0.6, minus 0.5. Skipped when
 * cRenderToggles::m_DisableSnowFall is set; cSnowfallToggles::m_TestAdditive selects additive blending.
 */
void cSnowFall::render()
{
    if (cRenderToggles::m_DisableSnowFall != 0) {
        return;
    }
    cGameViewMan* views = riders_6008();
    int k = views->m_uiCurrentView;
    t4Vector camPos = views->PlayerCamera[k]->Pose.P;
    t4Vector camDiff = Vec4Sub(camPos, mLastCameraPosition[k]);
    mLastCameraPosition[k] = camPos;
    cPS2GraphicsMan* ctx = cGraphicsMan_TheGraphicsMan;
    ctx->m_pCurrentDrawState[1] = ctx->m_pCurrentDrawState[0];
    ctx->m_pCurrentDrawState++;
    *ctx->m_pCurrentDrawState = sDrawState_s_defaultDrawState_6008[0];
    rsSetA_6008(ctx, 0x400000, 22, 1);
    rsSetB_6008(ctx, 0x3E0, 5, 7);
    if (cSnowfallToggles::m_TestAdditive[0] != 0) {
        rsSetA_6008(ctx, 0x7C, 2, 7);
    } else {
        rsSetA_6008(ctx, 0x7C, 2, 5);
    }
    rsSetA_6008(ctx, 0x3, 0, 2);
    rsSetB_6008(ctx, 0x1FFFFC00, 10, 0);
    *ctx->m_pCurrentDrawState->m_textureState.m_texid = ctx->getEffectTexMap(8);
    t4MatrixVu0Set snowMatrix;
    snowMatrix = *ctx->GetView();
    snowMatrix.row[3] = t4vect_Origin;
    cGameViewMan* viewsNow = riders_6008();
    t4Vector camDir = viewsNow->PlayerCamera[viewsNow->m_uiCurrentView]->Direction;
    float boxMinX = camDir.x * 0.6f + -0.5f;
    float boxMinY = camDir.y * 0.6f + -0.5f;
    float boxMinZ = camDir.z * 0.6f + -0.5f;
    int i;
    for (i = 0; i < 12; i++) {
        cSnowBox* snowBox = mSnowBoxes[i];
        if (snowBox != 0 && snowBox->mViewNum == k) {
            snowBox->updateForCameraPosition(camDiff);
            mSnowBoxes[i]->render(snowMatrix, boxMinX, boxMinY, boxMinZ);
        }
    }
    ctx->m_pCurrentDrawState--;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("visualfx/snowfall", cSnowFall_readFromReplayFrame);
#ifdef SKIP_ASM
/**
 * Resets every snow box (cSnowBox_resetWind); despite the name it reads no replay data (it takes no frame).
 *
 */
void cSnowFall::readFromReplayFrame(cBxReplayFrame*)
{
    int i;
    void** snowBoxes = (void**)(&mSnowBoxes[0]);
    for (i = 0; i < 12; i++) {
        if (snowBoxes[i] != 0) {
            ((cSnowBox*)snowBoxes[i])->resetWind();
        }
    }
}
#endif
