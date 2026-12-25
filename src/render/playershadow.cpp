#include "vtable.h"
#include "common.h"
#include "eefpu.h"
#include "vu0.h"
#include "render/bezierman.h"
#include "visualfx/snowbox.h"
#include "ealib/shape.h"
#include "visualfx/visualeffectsman.h"
#include "visualfx/transitionman.h"
#include "render/simpletube.h"
#include "render/ps2gridmesh.h"
#include "render/playershadow.h"
#include "render/particle.h"
#include "render/ps2bezierman.h"
#include "render/ps2graphicsman.h"
#include "render/bxps2tex.h"
#include "bx/memnew.h"
#include "bx/memory.h"
#include "bx/math3d.h"

//100%
INCLUDE_ASM("render/playershadow", cPlayerShadow_InitBones);
#ifdef SKIP_ASM
/**
 * Sets the six bones the rider's shadow is projected from.
 *
 * Stores the bone indices into ShadowBone[0..5] (+0x17C..+0x190), right after mShadowTexHeight.
 *
 * @param head  the head bone
 * @param lHand  the left hand bone
 * @param rHand  the right hand bone
 * @param lFoot  the left foot bone
 * @param rFoot  the right foot bone
 * @param hips  the hips bone
 */
void cPlayerShadow::InitBones(int head, int lHand, int rHand, int lFoot, int rFoot, int hips)
{
    ShadowBone[0] = head;
    ShadowBone[1] = lHand;
    ShadowBone[2] = rHand;
    ShadowBone[3] = lFoot;
    ShadowBone[4] = rFoot;
    ShadowBone[5] = hips;
}
#endif

//100%
INCLUDE_ASM("render/playershadow", func_00374D00);
#ifdef SKIP_ASM
// The largest float and its negative.
extern const float kMostPositive[] __asm__("D_004A431C");
extern const float kMostNegative[] __asm__("D_004A4320");

inline tProjMatrix::tProjMatrix(const tProjMatrix& o) { Mat4CopyVolatile(this, &o); }

inline tProjMatrix& tProjMatrix::operator=(const tProjMatrix& o)
{
    Mat4CopyVolatile(this, &o);
    return *this;
}

// PORT: PS2-only VU0 inline asm: vu0.h's Mat4MulVolatile, which has to stand in the operator itself: through the helper
// gcc takes the addresses of the two temporaries in the other order.
inline tProjMatrix tProjMatrix::operator*(const tProjMatrix& b) const
{
    tProjMatrix r;
#if EE_INLINE_ASM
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
        : "r"(&r), "r"(this), "r"(&b)
        : "memory");
#else
    Mat4MulVolatile(&r, this, &b);
#endif /* EE_INLINE_ASM */
    return r;
}

// PORT: PS2-only MMI inline asm (4x4 transpose in place, as libvu0's sceVu0TransposeMatrix).
inline void tProjMatrix::transpose()
{
#if EE_INLINE_ASM
    typedef unsigned int tQuad __attribute__((mode(TI)));
    tQuad r0, r1, r2, r3, t0, t1, t2, t3;
    __asm__ __volatile__(
        "lq        %0, 0x0(%8)\n"
        "lq        %1, 0x10(%8)\n"
        "lq        %2, 0x20(%8)\n"
        "lq        %3, 0x30(%8)\n"
        "pextlw    %4, %1, %0\n"
        "pextuw    %5, %1, %0\n"
        "pextlw    %6, %3, %2\n"
        "pextuw    %7, %3, %2\n"
        "pcpyld    %0, %6, %4\n"
        "pcpyud    %1, %4, %6\n"
        "pcpyld    %2, %7, %5\n"
        "pcpyud    %3, %5, %7\n"
        "sq        %0, 0x0(%8)\n"
        "sq        %1, 0x10(%8)\n"
        "sq        %2, 0x20(%8)\n"
        "sq        %3, 0x30(%8)\n"
        : "=&r"(r0), "=&r"(r1), "=&r"(r2), "=&r"(r3), "=&r"(t0), "=&r"(t1), "=&r"(t2), "=&r"(t3)
        : "r"(this)
        : "memory");
#else
    tProjMatrix in = *this;
    for (int i = 0; i < 4; i++)
        for (int j = 0; j < 4; j++)
            (*this)(i, j) = in(j, i);
#endif /* EE_INLINE_ASM */
}

static inline t4Vector operator*(const t4vect& v, const tProjMatrix& m)
{
    return t4Vector(v.x * m(0, 0) + v.y * m(1, 0) + v.z * m(2, 0) + v.w * m(3, 0),
                    v.x * m(0, 1) + v.y * m(1, 1) + v.z * m(2, 1) + v.w * m(3, 1),
                    v.x * m(0, 2) + v.y * m(1, 2) + v.z * m(2, 2) + v.w * m(3, 2),
                    v.x * m(0, 3) + v.y * m(1, 3) + v.z * m(2, 3) + v.w * m(3, 3));
}

/**
 * Sets up the projections that draw a rider's shadow and lay it on the ground.
 *
 * mProjMat looks along the light at the rider: its axes are mProjRight, mProjUp and the light's direction, its origin
 * is the rider's position. The six shadow bones, seen through it, give the picture's edges (mDXL, mDXR, mDYD, mDYU)
 * with a margin of 70. From those come mCProjMat (to -1 .. 1, the ground patches' clip space), mUVProjMat (to the
 * texture's 0 .. 1, top down) and mTUVProjMat with mTUVScale and mTUVTrans (to the shadow texture's pixels around the
 * GS's centre, 2048). The last three are stored transposed.
 *
 * @param objPos  the rider's position
 * @param objUp  the rider's up direction; nudged when the light runs along it
 * @param lightNorm  the light's direction
 * @param pBones  the rider's bone matrices, indexed by ShadowBone
 * @param pHotSpot  not read
 */
void cPlayerShadow::CalculateShadowProjection(const t3Vector& objPos, const t3Vector& objUp, const t3Vector& lightNorm,
                                              const t4Matrix* pBones, const t4Vector* pHotSpot)
{
    mObjUp = !objUp;
    mProjNorm = !lightNorm;
    float pdist = 0.0f;
    mProjPos = objPos - mProjNorm * pdist;
    mProjD = -mProjNorm * mProjPos;
    if (mObjUp == mProjNorm || mObjUp == -mProjNorm) {
        mObjUp.x += 0.01f;
    }
    mProjRight = !(mObjUp % mProjNorm);
    mProjUp = !(mProjNorm % mProjRight);
    mProjMat(0, 0) = mProjRight.x;
    mProjMat(1, 0) = mProjRight.y;
    mProjMat(2, 0) = mProjRight.z;
    mProjMat(3, 0) = 0.0f;
    mProjMat(0, 1) = mProjUp.x;
    mProjMat(1, 1) = mProjUp.y;
    mProjMat(2, 1) = mProjUp.z;
    mProjMat(3, 1) = 0.0f;
    mProjMat(0, 2) = mProjNorm.x;
    mProjMat(1, 2) = mProjNorm.y;
    mProjMat(2, 2) = mProjNorm.z;
    mProjMat(3, 2) = 0.0f;
    mProjMat(0, 3) = 0.0f;
    mProjMat(1, 3) = 0.0f;
    mProjMat(2, 3) = 0.0f;
    mProjMat(3, 3) = 1.0f;
    t4Vector temp4;
    temp4 = t4Vector(mProjPos.x, mProjPos.y, mProjPos.z, 1.0f) * mProjMat;
    mProjMat(3, 0) = -temp4.x;
    mProjMat(3, 1) = -temp4.y;
    mProjMat(3, 2) = -temp4.z;
    float minx = kMostPositive[0];
    float miny = kMostPositive[0];
    float minz = kMostPositive[0];
    float maxx = kMostNegative[0];
    float maxy = kMostNegative[0];
    float maxz = kMostNegative[0];
    for (int i = 0; i < 6; i++) {
        t4Vector bone;
        bone = t4Vector(pBones[ShadowBone[i]].getOffset()) * mProjMat;
        if (bone.x < minx) minx = bone.x;
        if (bone.x > maxx) maxx = bone.x;
        if (bone.y < miny) miny = bone.y;
        if (bone.y > maxy) maxy = bone.y;
        if (bone.z < minz) minz = bone.z;
        if (bone.z > maxz) maxz = bone.z;
    }
    mDXL = minx - 70.0f;
    mDXR = maxx + 70.0f;
    mDYD = miny - 70.0f;
    mDYU = maxy + 70.0f;

    // From here on the near and the far plane.
    minz = 1.0f;
    maxz = 3000.0f;

    tProjMatrix OCM;
    OCM(0, 0) = 2.0f / (mDXR - mDXL);
    OCM(1, 0) = 0.0f;
    OCM(2, 0) = 0.0f;
    OCM(3, 0) = -(mDXR + mDXL) / (mDXR - mDXL);
    OCM(0, 1) = 0.0f;
    OCM(1, 1) = 2.0f / (mDYU - mDYD);
    OCM(2, 1) = 0.0f;
    OCM(3, 1) = -(mDYU + mDYD) / (mDYU - mDYD);
    OCM(0, 2) = 0.0f;
    OCM(1, 2) = 0.0f;
    OCM(2, 2) = 2.0f / (maxz - minz);
    OCM(3, 2) = -(maxz + minz) / (maxz - minz);
    OCM(0, 3) = 0.0f;
    OCM(1, 3) = 0.0f;
    OCM(2, 3) = 0.0f;
    OCM(3, 3) = 1.0f;
    mCProjMat = mProjMat * OCM;
    OCM(0, 0) = 1.0f / (mDXR - mDXL);
    OCM(1, 0) = 0.0f;
    OCM(2, 0) = 0.0f;
    OCM(3, 0) = -mDXL / (mDXR - mDXL);
    OCM(0, 1) = 0.0f;
    OCM(1, 1) = -1.0f / (mDYU - mDYD);
    OCM(2, 1) = 0.0f;
    OCM(3, 1) = mDYD / (mDYU - mDYD) + 1.0f;
    OCM(0, 2) = 0.0f;
    OCM(1, 2) = 0.0f;
    OCM(2, 2) = 0.0f;
    OCM(3, 2) = 1.0f;
    OCM(0, 3) = 0.0f;
    OCM(1, 3) = 0.0f;
    OCM(2, 3) = 0.0f;
    OCM(3, 3) = 1.0f;
    mUVProjMat = mProjMat * OCM;
    OCM(0, 0) = 2.0f / (mDXR - mDXL);
    OCM(1, 0) = 0.0f;
    OCM(2, 0) = 0.0f;
    OCM(3, 0) = -(mDXR + mDXL) / (mDXR - mDXL);
    OCM(0, 1) = 0.0f;
    OCM(1, 1) = -2.0f / (mDYU - mDYD);
    OCM(2, 1) = 0.0f;
    OCM(3, 1) = (mDYU + mDYD) / (mDYU - mDYD);
    OCM(0, 2) = 0.0f;
    OCM(1, 2) = 0.0f;
    OCM(2, 2) = 0.0f;
    OCM(3, 2) = 1.0f;
    OCM(0, 3) = 0.0f;
    OCM(1, 3) = 0.0f;
    OCM(2, 3) = 0.0f;
    OCM(3, 3) = 1.0f;
    mTUVProjMat = mProjMat * OCM;
    mTUVScale.x = (float)mShadowTexWidth * 0.5f;
    mTUVScale.y = (float)mShadowTexHeight * 0.5f;
    mTUVScale.z = 0.0f;
    mTUVScale.w = 0.0f;
    mTUVTrans.x = 2048.0f;
    mTUVTrans.y = 2048.0f;
    mTUVTrans.z = 0.0f;
    mTUVTrans.w = 0.0f;
    mCProjMat.transpose();
    mTUVProjMat.transpose();
    mUVProjMat.transpose();
}
#endif

//100%
INCLUDE_ASM("render/playershadow", cPlayerShadow_AddShadow);
#ifdef SKIP_ASM
/**
 * Registers a rider's shadow with the renderer as a projective texture.
 *
 * Calls cGraphicsMan_TheGraphicsMan's virtual slot 67 (cPS2GraphicsMan_AddProjectiveTexture) with the position
 * (mProjPos, w = 1), the matrices mCProjMat and mUVProjMat, intensity 1.0 and the texture id mLockTexture.
 * cRider::RenderShadow calls it.
 */
void cPlayerShadow::AddShadow()
{
    cGraphicsMan_TheGraphicsMan->AddProjectiveTexture(
        t4Vector(mProjPos.x, mProjPos.y, mProjPos.z, 1.0f), mCProjMat, mUVProjMat,
        1.0f, mLockTexture);
}
#endif

//100%
INCLUDE_ASM("render/playershadow", cPlayerShadow_cPlayerShadow__FPv);
#ifdef SKIP_ASM
/**
 * Constructs a rider's shadow: no locked texture yet and a 128 x 128 shadow texture size.
 *
 * Sets mLockTexture (+0x170) to -1 and mShadowTexWidth/mShadowTexHeight (+0x174/+0x178) to 0x80, the values On Tour's
 * constructor stores at the same offsets. cRider_cRider_impl builds its mShadow with it on a 0x1A0-byte "BoaderShadow"
 * block.
 */
cPlayerShadow::cPlayerShadow()
{
    mLockTexture = -1;
    mShadowTexWidth = 0x80;
    mShadowTexHeight = 0x80;
}
#endif

//100%
INCLUDE_ASM("render/playershadow", _$_13cPlayerShadow);
#ifdef SKIP_ASM
/**
 * Destroys a rider's shadow: releases its locked texture and frees it if asked.
 *
 * When mLockTexture is a valid id, frees it in cGraphicsMan_TheGraphicsMan's texture manager (mTexMan,
 * cTextureMan_unlockTexture), removes it through the graphics manager's vtable slot 50 (cPS2GraphicsMan_RemoveTexture) and resets
 * it to -1. Then operator_delete on g++'s delete flag bit 0 (_$_6cRider passes 3).
 */
cPlayerShadow::~cPlayerShadow()
{
    int tex = mLockTexture;
    if (tex >= 0) {
#ifndef HOST
        // The PS2's VRAM lock is its texture manager's (cPS2GraphicsMan::mTexMan, no cGraphicsMan slot); a host
        // renderer releases the locked texture with the RemoveTexture slot below.
        cGraphicsMan_TheGraphicsMan->mTexMan->unlockTexture(tex);
#endif /* !HOST */
        cPS2GraphicsMan* mgr = cGraphicsMan_TheGraphicsMan;
        mgr->RemoveTexture(mLockTexture);
        mLockTexture = -1;
    }
}
#endif
#if !RETAIL_VTABLES
/**
 * Host build: retail's destructor under g++ 2.95's name, with its delete flag, for the C callers that name it.
 *
 * @param flags  g++ destructor flags; bit 0 set frees the object's memory
 */
extern "C" void cPlayerShadow__cPlayerShadow(cPlayerShadow* self, int flags) __asm__("_$_13cPlayerShadow");
extern "C" void cPlayerShadow__cPlayerShadow(cPlayerShadow* self, int flags)
{
    self->cPlayerShadow::~cPlayerShadow();
    if (flags & 1) {
        operator_delete((int*)self);
    }
}
#endif /* !RETAIL_VTABLES */

//100%
INCLUDE_ASM("render/playershadow", cPlayerShadow_LockShadowTexture);
#ifdef SKIP_ASM
extern char* cGraphicsMan_TheGraphicsMan_particle __asm__("cGraphicsMan_TheGraphicsMan");


/**
 * Creates the render target texture for a rider's shadow if it has none yet.
 *
 * When the texture id at +0x170 (On Tour's cPlayerShadow mLockTexture) is negative, it asks
 * cGraphicsMan_TheGraphicsMan's virtual slot 52 (cPS2GraphicsMan_AddLockedFrameTexture__FPv; On Tour
 * AddLockedFrameTexture(width, height, texeltype)) for a texture of the size at +0x174 and +0x178 (mShadowTexWidth,
 * mShadowTexHeight) in texel format 2 and stores the id. cRider::loadRider calls it.
 */
void cPlayerShadow::LockShadowTexture()
{
    cPlayerShadow* shadow = (cPlayerShadow*)this;
    if (shadow->mLockTexture < 0) {
        cPS2GraphicsMan* mgr = (cPS2GraphicsMan*)cGraphicsMan_TheGraphicsMan_particle;
        shadow->mLockTexture = mgr->AddLockedFrameTexture(shadow->mShadowTexWidth, shadow->mShadowTexHeight, 2);
    }
}
#endif
