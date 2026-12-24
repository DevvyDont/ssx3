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

INCLUDE_ASM("render/playershadow", func_00374D00);

//100%
INCLUDE_ASM("render/playershadow", cPlayerShadow_AddShadow);
#ifdef SKIP_ASM
// A t4Vector with constructors (ours has none), for the by-value temporaries and VU0 helpers below
// (On Tour t4Vector(), t4Vector(float, float, float, float)).
struct t4VectorInit : t4Vector {
    t4VectorInit() {}
    t4VectorInit(float ax, float ay, float az, float aw)
    {
        x = ax;
        y = ay;
        z = az;
        w = aw;
    }
};

/**
 * Registers a rider's shadow with the renderer as a projective texture.
 *
 * Calls cGraphicsMan_TheGraphicsMan's virtual slot 67 (cPS2GraphicsMan_AddProjectiveTexture) with the position
 * (mProjPos, w = 1), the matrices mCProjMat and mUVProjMat, intensity 1.0 and the texture id mLockTexture.
 * cRider_RenderShadow calls it.
 */
void cPlayerShadow::AddShadow()
{
    cGraphicsMan_TheGraphicsMan->AddProjectiveTexture(
        t4VectorInit(mProjPos[0], mProjPos[1], mProjPos[2], 1.0f), mCProjMat, mUVProjMat,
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
 * mShadowTexHeight) in texel format 2 and stores the id. cRider_loadRider calls it.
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
