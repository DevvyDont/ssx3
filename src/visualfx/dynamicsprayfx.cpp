#include "vtable.h"
#include "common.h"
#include "pc_hook.h"
#include "minmax.h"
#include "eefpu.h"
#include "vu0.h"
#include "camera/camera.h"
#include "util/surfprop.h"
#include "render/particle.h"
#include "visualfx/boardwakefx.h"
#include "visualfx/snowfall.h"
#include "visualfx/lensfx.h"
#include "visualfx/transitionman.h"
#include "visualfx/transitionobj.h"
#include "be/beintnewrace.h"
#include "units.h"
#include "placementnew.h" // cSnowFall's snow boxes, built in place in cMemMan_alloc blocks
#include "ai/riderhandler.h"
#include "be/beintnetwork.h"
#include "scripter/ssxscriptengine.h"
#include "main/game.h"
#include "main/ssxapp.h"
#include "ai/rider.h"
#include "ai/ai.h"
#include "animation/rideranimbase.h"
#include "visualfx/renderstateman.h"
#include "visualfx/attachedemitterfx.h"
#include "ai/rideranim.h"
#include "visualfx/splashfx.h"
#include "bx/mathconst.h"
#include "bx/memory.h"
#include "object/flagnode.h"
#include "visualfx/ps2lensfx.h"
#include "visualfx/sunfx.h"
#include "visualfx/visualeffectsman.h"

#ifdef SKIP_ASM
// g++ 2.95 vtable entry (no thunks): {delta, index, fn}. Vtables are double-aligned.
struct sVtEntBW {
    short delta;
    short index;
    void* fn;
};

struct sVt9_BW {
    sVtEntBW e[9];
} __attribute__((aligned(8)));

struct sVt22_BW {
    sVtEntBW e[22];
} __attribute__((aligned(8)));

extern "C" void cRider_cRider(void* self);
void* operator new[](unsigned int size, const char* tag, unsigned int flags, int d) __asm__("operator_new__FUi");
extern "C" void cWakeParams_Clear(cWakeParams* self);
#endif

//100%
INCLUDE_ASM("visualfx/dynamicsprayfx", cWakeParams_Clear);
#ifdef SKIP_ASM
/**
 * Clears a board wake's parameter block: zeroes its three vectors (+0x0, +0x10, +0x20) and the words at +0x30 and
 * +0x34.
 *
 * cBoardWakeFX_reset (the wake reset) calls it on cBoardWakeFX + 0x60.
 */
void cWakeParams::Clear()
{
    mAlpha = 0.0f;
    mSpeed = 0.0f;
    mUp = t4vect_Zero;
    mForward = t4vect_Zero;
    mSide = t4vect_Zero;
}
#endif

//100%
INCLUDE_ASM("visualfx/dynamicsprayfx", cDynamicSprayFX_scatterEmitPosition);
#ifdef SKIP_ASM
extern int D_004A3AFC;


// PORT: PS2-only inline asm (float absolute value).
static inline float wakeAbsE398(float x)
{
#if EE_INLINE_ASM
    float r;
    __asm__("abs.s %0, %1" : "=f"(r) : "f"(x));
    return r;
#else
    return __builtin_fabsf(x);
#endif /* EE_INLINE_ASM */
}

// PORT: the seed is reinterpreted as a float in [1,2) through memory (type pun).
static inline float wakeRandE398()
{
    D_004A3AFC = ((D_004A3AFC * 0x18FCD + 0xE9507C) & 0x7FFFFF) | 0x3F800000;
    return *(float*)&D_004A3AFC - 1.0f;
}

extern "C" void cDynamicSprayFX_scatterEmitPosition(cDynamicSprayFX* self, t4Vector* out);

/**
 * Scatters a spray emission position randomly around the board.
 *
 * With bias = the lean side (mLeanSide, -1..1) it adds mBoardForward times (bias * 55 + a random value within +-(1 -
 * |bias|) * 55), then mBoardSide times a random value in -10..10. cDynamicSprayFX_update fills both vectors from the board
 * bone's matrix rows 0 and 2. The random numbers come from the generator in D_004A3AFC. The spray updates
 * cDynamicSprayFX_updateCarveSpray, func_002E02B8, cDynamicSprayFX_updateBoardSpray and cDynamicSprayFX_updatePowderTrail call it.
 *
 * @param out  the position, changed in place
 */
void cDynamicSprayFX::scatterEmitPosition(t4Vector* out)
{
    float bias = mLeanSide;
    float spread = (1.0f - wakeAbsE398(bias)) * 55.0f;
    float lo = -spread;
    t4Vector offset;
    t4Vector scaled;
    Vec4ScaleOut(scaled, mBoardForward, bias * 55.0f + (lo + (spread - lo) * wakeRandE398()));
    offset = scaled;
    Vec4AddInPlaceSplit(*out, offset);
    Vec4ScaleOut(scaled, mBoardSide, wakeRandE398() * 20.0f + -10.0f);
    offset = scaled;
    Vec4AddInPlaceSplit(*out, offset);
}
#endif

//100%
INCLUDE_ASM("visualfx/dynamicsprayfx", cDynamicSprayFX_cDynamicSprayFX);
#ifdef SKIP_ASM
// FAKEMATCH: statements 1-32 store through self->p2C[0] and the other 548 through the inline getter, which moves cse's
// 1000-insn flush points; one spelling throughout scores 94.71%. Byte-identical and behaves like the plain form; landed
// marked under the 2026-11-14
// ruling (portable, behaviour-preserving steering only); replace it when an honest spelling matches.
struct sEmitterE4A8 {
    char data[0x210];
    sEmitterE4A8() __asm__("cDynamicColourEmitter_cDynamicColourEmitter");
    ~sEmitterE4A8();
};

struct sSprayParams {
    int f00;
    int f04;
    float f08;
    float f0C;
    float f10;
    float f14;
    float f18;
    int f1C;
    int f20;
    int f24;
    int f28;
    int f2C;
    float f30;
    float f34;
    float f38;
    int f3C;
    int f40;
    int f44;
    int f48;
    int f4C;
    float f50;
    float f54;
    int f58;
    int f5C;
    float f60;
    float f64;
    int f68;
    int f6C;
    int f70;
    float f74;
    int f78;
    int f7C;
    float f80;
    float f84;
    float f88;
    float f8C;
    float f90;
    float f94;
    float f98;
    float f9C;
    float fA0;
    int fA4;
    int fA8;
    int fAC;
    int fB0;
    int fB4;
    int fB8;
    int fBC;
    int fC0;
    int fC4;
    int fC8;
    float fCC;
    int fD0;
    float fD4;
    float velocityScale;        // 0xD8 name ours: [U] the share of the rider's velocity the particles inherit
                                //      (cDynamicSprayFX_updateBoardSpray .. updateBodyShed: riderVel * it)
    float normalScale;          // 0xDC name ours: [U] the push along the ground normal (or the board's up axis)
    float normalSpeedScale;     // 0xE0 name ours: [U] the push along that axis per unit of speed (* mAbsSpeed)
    float sideSpeedScale;       // 0xE4 name ours: [U] the push along the board's side axis per unit of speed
                                //      (* mAbsSpeed; cDynamicSprayFX_updateCarveSpray)
};

struct sSprayFxE4A8 {
    char* vbase;                // 0x00 cRider virtual base
    char pad4[0x4];             // 0x04
    float f8;                   // 0x08
    int iC;                     // 0x0C
    int i10;                    // 0x10
    int i14;                    // 0x14
    int i18;                    // 0x18
    char pad1C[0x4];            // 0x1C
    int i20;                    // 0x20
    int i24;                    // 0x24
    sEmitterE4A8* em;           // 0x28
    sSprayParams* p2C;          // 0x2C
    char pad30[0x30];           // 0x30
    int i60;                    // 0x60
    char pad64[0x18];           // 0x64
    void* mBoneIndicies;                  // 0x7C
    char pad80[0x60];           // 0x80
    int iE0;                    // 0xE0
    char padE4[0x2C];           // 0xE4
    int i110;                   // 0x110
    sSprayParams* SprayData() { return p2C; }
};

extern const sVt9_BW cDynamicSprayFX_cScriptObject_vtbl;
extern const sVt22_BW cDynamicSprayFX_cRider_vtbl;
extern char str_DynamicSprayEmitter[];
extern char str_DynamicSprayData[];
extern char str_BoneIndicies[];
// PORT: operator_new__FUi really takes (size, tag, flags, d); bound by asm label
void* operator new(unsigned int size, const char* tag, unsigned int flags, int d) __asm__("operator_new__FUi");
extern "C" void cDynamicSprayFX_tuneBurstEmitters(cDynamicSprayFX* self);
extern "C" void cDynamicSprayFX_reinitEmitters_E4A8(void* self) __asm__("cDynamicSprayFX_reinitEmitters");
extern "C" void cDynamicSprayFX_reset(cDynamicSprayFX* self);

#if RETAIL_VTABLES
/**
 * Constructs a rider's snow spray effect: ten particle emitters and their ten spray settings.
 *
 * When @p inChrg is set it also constructs the cRider virtual base at +0x130. It patches the rider's vtables
 * (the g++ 2.95 this-adjust fix-ups when not in charge).
 *
 * Allocates the emitters ("DynamicSprayEmitter") and the spray data ("DynamicSprayData", each set filled in
 * here with its particle count, life, size, gravity, colour and speeds) and a 0x78-byte "BoneIndicies" block.
 * It then calls cDynamicSprayFX_tuneBurstEmitters, cDynamicSprayFX_reinitEmitters and cDynamicSprayFX_reset (unknown) to finish the setup.
 *
 * @param inChrg  nonzero when this object is complete and must construct its virtual base
 * @return self
 */
// PORT: hand-written form of g++ 2.95's constructor for a class with a virtual base
// (cRider at +0x130): vtable copies with delta fixups when not in charge.
extern "C" void* cDynamicSprayFX_cDynamicSprayFX(sSprayFxE4A8* self, int inChrg)
{
    sVt9_BW vtbl1;
    sVt22_BW vtbl2;
    if (inChrg) {
        self->vbase = (char*)self + 0x130;
        cRider_cRider((char*)self + 0x130);
    }
    *(void**)(self->vbase + 0x6E8) = (void*)&cDynamicSprayFX_cScriptObject_vtbl;
    *(void**)(self->vbase + 0x6D0) = cRider_cScriptObjRider_vtbl;
    *(void**)(self->vbase + 0x6C0) = (void*)&cDynamicSprayFX_cRider_vtbl;
    sEmitterE4A8*& em = self->em;
    if (inChrg == 0) {
        int vc;
        vtbl1 = cDynamicSprayFX_cScriptObject_vtbl;
        *(void**)(self->vbase + 0x6E8) = &vtbl1;
        {
            char* vbo = self->vbase - 0x130;
            vc = (char*)self - vbo;
        }
        vtbl1.e[1].delta = cDynamicSprayFX_cScriptObject_vtbl.e[1].delta + vc;
        vtbl2 = cDynamicSprayFX_cRider_vtbl;
        *(void**)(self->vbase + 0x6C0) = &vtbl2;
        vtbl2.e[1].delta = cDynamicSprayFX_cRider_vtbl.e[1].delta + vc;
    }
    self->i10 = 0;
    self->i14 = 0;
    self->i18 = 0;
    self->i20 = 0;
    self->i24 = 0;
    self->iE0 = 0;
    self->i110 = 0;
    self->f8 = 50.0f;
    self->iC = 1;
    self->i60 = 1;
    em = new (str_DynamicSprayEmitter, 0, 0) sEmitterE4A8[10];
    self->p2C = new (str_DynamicSprayData, 0, 0) sSprayParams[10];
    self->p2C[0].f00 = 2;
    self->p2C[0].f04 = 0;
    self->p2C[0].f08 = -1.0f;
    self->p2C[0].f0C = 2.5f;
    self->p2C[0].f10 = 10.0f;
    self->p2C[0].f14 = 0.6000000238418579f;
    self->p2C[0].f18 = 10.0f;
    self->p2C[0].f1C = 0;
    self->p2C[0].f20 = 0;
    self->p2C[0].f24 = 0;
    self->p2C[0].f28 = 0;
    self->p2C[0].f2C = 0;
    self->p2C[0].f30 = 5.0f;
    self->p2C[0].f34 = 5.0f;
    self->p2C[0].f38 = 5.0f;
    self->p2C[0].f3C = 0;
    self->p2C[0].f40 = 0;
    self->p2C[0].f44 = 0;
    self->p2C[0].f48 = 0;
    self->p2C[0].f4C = 0;
    self->p2C[0].f50 = 0.0f;
    self->p2C[0].f54 = 50.0f;
    self->p2C[0].f58 = 0;
    self->p2C[0].f5C = 0;
    self->p2C[0].f60 = 0.0f;
    self->p2C[0].f64 = 50.0f;
    self->p2C[0].f68 = 0;
    self->p2C[0].f6C = 0;
    self->p2C[0].f70 = 0;
    self->p2C[0].f74 = 50.0f;
    self->p2C[0].f78 = 0;
    self->p2C[0].f7C = 0;
    self->SprayData()[0].f80 = -150.0f;
    self->SprayData()[0].f84 = 0.4000000059604645f;
    self->SprayData()[0].f88 = 1.0f;
    self->SprayData()[0].f8C = 1.0f;
    self->SprayData()[0].f90 = 1.0f;
    self->SprayData()[0].f94 = 0.0f;
    self->SprayData()[0].f98 = 1.0f;
    self->SprayData()[0].f9C = 1.0f;
    self->SprayData()[0].fA0 = 1.0f;
    self->SprayData()[0].fA4 = 0;
    self->SprayData()[0].fA8 = 0;
    self->SprayData()[0].fAC = 0;
    self->SprayData()[0].fB0 = 0;
    self->SprayData()[0].fB4 = 0;
    self->SprayData()[0].fB8 = 0;
    self->SprayData()[0].fBC = 0;
    self->SprayData()[0].fC0 = 0;
    self->SprayData()[0].fC8 = 1;
    self->SprayData()[0].fCC = 35.0f;
    self->SprayData()[0].fC4 = 5;
    self->SprayData()[0].fD0 = 1;
    self->SprayData()[0].fD4 = 20.0f;
    self->SprayData()[0].velocityScale = 0.4000000059604645f;
    self->SprayData()[0].normalScale = 0.0f;
    self->SprayData()[0].normalSpeedScale = 0.0f;
    self->SprayData()[0].sideSpeedScale = 0.0f;
    self->SprayData()[1].f00 = 5;
    self->SprayData()[1].f04 = 0;
    self->SprayData()[1].f08 = -1.0f;
    self->SprayData()[1].f0C = 1.0f;
    self->SprayData()[1].f10 = 8.0f;
    self->SprayData()[1].f14 = 1.0f;
    self->SprayData()[1].f18 = 6.0f;
    self->SprayData()[1].f1C = 0;
    self->SprayData()[1].f20 = 0;
    self->SprayData()[1].f24 = 0;
    self->SprayData()[1].f28 = 0;
    self->SprayData()[1].f2C = 0;
    self->SprayData()[1].f30 = 0.0f;
    self->SprayData()[1].f34 = 0.0f;
    self->SprayData()[1].f38 = 0.0f;
    self->SprayData()[1].f3C = 0;
    self->SprayData()[1].f40 = 0;
    self->SprayData()[1].f44 = 0;
    self->SprayData()[1].f48 = 0;
    self->SprayData()[1].f4C = 0;
    self->SprayData()[1].f50 = 0.0f;
    self->SprayData()[1].f54 = 200.0f;
    self->SprayData()[1].f58 = 0;
    self->SprayData()[1].f5C = 0;
    self->SprayData()[1].f60 = 0.0f;
    self->SprayData()[1].f64 = 200.0f;
    self->SprayData()[1].f68 = 0;
    self->SprayData()[1].f6C = 0;
    self->SprayData()[1].f70 = 0;
    self->SprayData()[1].f74 = 200.0f;
    self->SprayData()[1].f78 = 0;
    self->SprayData()[1].f7C = 0;
    self->SprayData()[1].f80 = -3000.0f;
    self->SprayData()[1].f84 = 1.0f;
    self->SprayData()[1].f88 = 1.0f;
    self->SprayData()[1].f8C = 1.0f;
    self->SprayData()[1].f90 = 1.0f;
    self->SprayData()[1].f94 = 1.0f;
    self->SprayData()[1].f98 = 1.0f;
    self->SprayData()[1].f9C = 1.0f;
    self->SprayData()[1].fA0 = 1.0f;
    self->SprayData()[1].fA4 = 0;
    self->SprayData()[1].fA8 = 0;
    self->SprayData()[1].fAC = 0;
    self->SprayData()[1].fB0 = 0;
    self->SprayData()[1].fB4 = 0;
    self->SprayData()[1].fB8 = 0;
    self->SprayData()[1].fBC = 0;
    self->SprayData()[1].fC0 = 0;
    self->SprayData()[1].fC8 = 1;
    self->SprayData()[1].fCC = 0.0f;
    self->SprayData()[1].fC4 = 14;
    self->SprayData()[1].fD0 = 8;
    self->SprayData()[1].fD4 = 30.0f;
    self->SprayData()[1].velocityScale = 0.4000000059604645f;
    self->SprayData()[1].normalScale = 1000.0f;
    self->SprayData()[1].normalSpeedScale = 0.019999999552965164f;
    self->SprayData()[1].sideSpeedScale = 0.15000000596046448f;
    self->SprayData()[2].f00 = 6;
    self->SprayData()[2].f04 = 0;
    self->SprayData()[2].f08 = -1.0f;
    self->SprayData()[2].f0C = 1.0f;
    self->SprayData()[2].f10 = 2.5f;
    self->SprayData()[2].f14 = 1.0f;
    self->SprayData()[2].f18 = 1.2000000476837158f;
    self->SprayData()[2].f1C = 0;
    self->SprayData()[2].f20 = 0;
    self->SprayData()[2].f24 = 0;
    self->SprayData()[2].f28 = 0;
    self->SprayData()[2].f2C = 0;
    self->SprayData()[2].f30 = 0.0f;
    self->SprayData()[2].f34 = 0.0f;
    self->SprayData()[2].f38 = 0.0f;
    self->SprayData()[2].f3C = 0;
    self->SprayData()[2].f40 = 0;
    self->SprayData()[2].f44 = 0;
    self->SprayData()[2].f48 = 0;
    self->SprayData()[2].f4C = 0;
    self->SprayData()[2].f50 = 0.0f;
    self->SprayData()[2].f54 = 200.0f;
    self->SprayData()[2].f58 = 0;
    self->SprayData()[2].f5C = 0;
    self->SprayData()[2].f60 = 0.0f;
    self->SprayData()[2].f64 = 200.0f;
    self->SprayData()[2].f68 = 0;
    self->SprayData()[2].f6C = 0;
    self->SprayData()[2].f70 = 0;
    self->SprayData()[2].f74 = 200.0f;
    self->SprayData()[2].f78 = 0;
    self->SprayData()[2].f7C = 0;
    self->SprayData()[2].f80 = -3000.0f;
    self->SprayData()[2].f84 = 1.0f;
    self->SprayData()[2].f88 = 1.0f;
    self->SprayData()[2].f8C = 1.0f;
    self->SprayData()[2].f90 = 1.0f;
    self->SprayData()[2].f94 = 1.0f;
    self->SprayData()[2].f98 = 1.0f;
    self->SprayData()[2].f9C = 1.0f;
    self->SprayData()[2].fA0 = 1.0f;
    self->SprayData()[2].fA4 = 0;
    self->SprayData()[2].fA8 = 0;
    self->SprayData()[2].fAC = 0;
    self->SprayData()[2].fB0 = 0;
    self->SprayData()[2].fB4 = 0;
    self->SprayData()[2].fB8 = 0;
    self->SprayData()[2].fBC = 0;
    self->SprayData()[2].fC0 = 0;
    self->SprayData()[2].fC8 = 1;
    self->SprayData()[2].fCC = 2.5f;
    self->SprayData()[2].fC4 = 14;
    self->SprayData()[2].fD0 = 8;
    self->SprayData()[2].fD4 = 45.0f;
    self->SprayData()[2].velocityScale = 0.4000000059604645f;
    self->SprayData()[2].normalScale = 1000.0f;
    self->SprayData()[2].normalSpeedScale = 0.019999999552965164f;
    self->SprayData()[2].sideSpeedScale = 0.30000001192092896f;
    self->SprayData()[3].f00 = 3;
    self->SprayData()[3].f04 = 0;
    self->SprayData()[3].f08 = -1.0f;
    self->SprayData()[3].f0C = 1.0f;
    self->SprayData()[3].f10 = 3.5f;
    self->SprayData()[3].f14 = 1.0f;
    self->SprayData()[3].f18 = 1.2000000476837158f;
    self->SprayData()[3].f1C = 0;
    self->SprayData()[3].f20 = 0;
    self->SprayData()[3].f24 = 0;
    self->SprayData()[3].f28 = 0;
    self->SprayData()[3].f2C = 0;
    self->SprayData()[3].f30 = 0.0f;
    self->SprayData()[3].f34 = 0.0f;
    self->SprayData()[3].f38 = 0.0f;
    self->SprayData()[3].f3C = 0;
    self->SprayData()[3].f40 = 0;
    self->SprayData()[3].f44 = 0;
    self->SprayData()[3].f48 = 0;
    self->SprayData()[3].f4C = 0;
    self->SprayData()[3].f50 = 0.0f;
    self->SprayData()[3].f54 = 100.0f;
    self->SprayData()[3].f58 = 0;
    self->SprayData()[3].f5C = 0;
    self->SprayData()[3].f60 = 0.0f;
    self->SprayData()[3].f64 = 100.0f;
    self->SprayData()[3].f68 = 0;
    self->SprayData()[3].f6C = 0;
    self->SprayData()[3].f70 = 0;
    self->SprayData()[3].f74 = 100.0f;
    self->SprayData()[3].f78 = 0;
    self->SprayData()[3].f7C = 0;
    self->SprayData()[3].f80 = -2500.0f;
    self->SprayData()[3].f84 = 1.0f;
    self->SprayData()[3].f88 = 0.20000000298023224f;
    self->SprayData()[3].f8C = 0.20000000298023224f;
    self->SprayData()[3].f90 = 0.20000000298023224f;
    self->SprayData()[3].f94 = 1.0f;
    self->SprayData()[3].f98 = 0.20000000298023224f;
    self->SprayData()[3].f9C = 0.20000000298023224f;
    self->SprayData()[3].fA0 = 0.20000000298023224f;
    self->SprayData()[3].fA4 = 0;
    self->SprayData()[3].fA8 = 0;
    self->SprayData()[3].fAC = 0;
    self->SprayData()[3].fB0 = 0;
    self->SprayData()[3].fB4 = 0;
    self->SprayData()[3].fB8 = 0;
    self->SprayData()[3].fBC = 0;
    self->SprayData()[3].fC0 = 0;
    self->SprayData()[3].fC8 = 1;
    self->SprayData()[3].fCC = 0.0f;
    self->SprayData()[3].fC4 = 14;
    self->SprayData()[3].fD0 = 8;
    self->SprayData()[3].fD4 = 45.0f;
    self->SprayData()[3].velocityScale = 1.0f;
    self->SprayData()[3].normalScale = 900.0f;
    self->SprayData()[3].normalSpeedScale = 0.11999999731779099f;
    self->SprayData()[3].sideSpeedScale = 0.25f;
    self->SprayData()[4].f00 = 1;
    self->SprayData()[4].f04 = 0;
    self->SprayData()[4].f08 = -1.0f;
    self->SprayData()[4].f0C = 1.100000023841858f;
    self->SprayData()[4].f10 = 5.0f;
    self->SprayData()[4].f14 = 0.44999998807907104f;
    self->SprayData()[4].f18 = 0.0f;
    self->SprayData()[4].f1C = 0;
    self->SprayData()[4].f20 = 0;
    self->SprayData()[4].f24 = 0;
    self->SprayData()[4].f28 = 0;
    self->SprayData()[4].f2C = 0;
    self->SprayData()[4].f30 = 0.0f;
    self->SprayData()[4].f34 = 0.0f;
    self->SprayData()[4].f38 = 0.0f;
    self->SprayData()[4].f3C = 0;
    self->SprayData()[4].f40 = 0;
    self->SprayData()[4].f44 = 0;
    self->SprayData()[4].f48 = 0;
    self->SprayData()[4].f4C = 0;
    self->SprayData()[4].f50 = 0.0f;
    self->SprayData()[4].f54 = 40.0f;
    self->SprayData()[4].f58 = 0;
    self->SprayData()[4].f5C = 0;
    self->SprayData()[4].f60 = 40.0f;
    self->SprayData()[4].f64 = 0.0f;
    self->SprayData()[4].f68 = 0;
    self->SprayData()[4].f6C = 0;
    self->SprayData()[4].f70 = 0;
    self->SprayData()[4].f74 = 40.0f;
    self->SprayData()[4].f78 = 0;
    self->SprayData()[4].f7C = 0;
    self->SprayData()[4].f80 = 300.0f;
    self->SprayData()[4].f84 = 0.07999999821186066f;
    self->SprayData()[4].f88 = 1.0f;
    self->SprayData()[4].f8C = 1.0f;
    self->SprayData()[4].f90 = 1.0f;
    self->SprayData()[4].f94 = 0.0f;
    self->SprayData()[4].f98 = 1.0f;
    self->SprayData()[4].f9C = 1.0f;
    self->SprayData()[4].fA0 = 1.0f;
    self->SprayData()[4].fA4 = 0;
    self->SprayData()[4].fA8 = 0;
    self->SprayData()[4].fAC = 0;
    self->SprayData()[4].fB0 = 0;
    self->SprayData()[4].fB4 = 0;
    self->SprayData()[4].fB8 = 0;
    self->SprayData()[4].fBC = 0;
    self->SprayData()[4].fC0 = 0;
    self->SprayData()[4].fC8 = 1;
    self->SprayData()[4].fCC = 32.0f;
    self->SprayData()[4].fC4 = 25;
    self->SprayData()[4].fD0 = 1;
    self->SprayData()[4].fD4 = 20.0f;
    self->SprayData()[4].velocityScale = 1.0f;
    self->SprayData()[4].normalScale = 0.0f;
    self->SprayData()[4].normalSpeedScale = 0.0f;
    self->SprayData()[4].sideSpeedScale = 0.0f;
    self->SprayData()[5].f00 = 2;
    self->SprayData()[5].f04 = 0;
    self->SprayData()[5].f08 = -1.0f;
    self->SprayData()[5].f0C = 4.0f;
    self->SprayData()[5].f10 = 55.0f;
    self->SprayData()[5].f14 = 1.0f;
    self->SprayData()[5].f18 = 25.0f;
    self->SprayData()[5].f1C = 0;
    self->SprayData()[5].f20 = 0;
    self->SprayData()[5].f24 = 0;
    self->SprayData()[5].f28 = 0;
    self->SprayData()[5].f2C = 0;
    self->SprayData()[5].f30 = 60.0f;
    self->SprayData()[5].f34 = 60.0f;
    self->SprayData()[5].f38 = 10.0f;
    self->SprayData()[5].f3C = 0;
    self->SprayData()[5].f40 = 0;
    self->SprayData()[5].f44 = 0;
    self->SprayData()[5].f48 = 0;
    self->SprayData()[5].f4C = 0;
    self->SprayData()[5].f50 = 400.0f;
    self->SprayData()[5].f54 = 500.0f;
    self->SprayData()[5].f58 = 0;
    self->SprayData()[5].f5C = 0;
    self->SprayData()[5].f60 = 0.0f;
    self->SprayData()[5].f64 = 500.0f;
    self->SprayData()[5].f68 = 0;
    self->SprayData()[5].f6C = 0;
    self->SprayData()[5].f70 = 0;
    self->SprayData()[5].f74 = 200.0f;
    self->SprayData()[5].f78 = 0;
    self->SprayData()[5].f7C = 0;
    self->SprayData()[5].f80 = -1800.0f;
    self->SprayData()[5].f84 = 0.6000000238418579f;
    self->SprayData()[5].f88 = 1.0f;
    self->SprayData()[5].f8C = 1.0f;
    self->SprayData()[5].f90 = 1.0f;
    self->SprayData()[5].f94 = 0.0f;
    self->SprayData()[5].f98 = 1.0f;
    self->SprayData()[5].f9C = 1.0f;
    self->SprayData()[5].fA0 = 1.0f;
    self->SprayData()[5].fA4 = 0;
    self->SprayData()[5].fA8 = 0;
    self->SprayData()[5].fAC = 0;
    self->SprayData()[5].fB0 = 0;
    self->SprayData()[5].fB4 = 0;
    self->SprayData()[5].fB8 = 0;
    self->SprayData()[5].fBC = 0;
    self->SprayData()[5].fC0 = 0;
    self->SprayData()[5].fC8 = 1;
    self->SprayData()[5].fCC = 170.0f;
    self->SprayData()[5].fC4 = 6;
    self->SprayData()[5].fD0 = 1;
    self->SprayData()[5].fD4 = 20.0f;
    self->SprayData()[5].velocityScale = 0.0f;
    self->SprayData()[5].normalScale = 0.0f;
    self->SprayData()[5].normalSpeedScale = 0.0f;
    self->SprayData()[5].sideSpeedScale = 0.0f;
    self->SprayData()[6].f00 = 1;
    self->SprayData()[6].f04 = 0;
    self->SprayData()[6].f08 = -1.0f;
    self->SprayData()[6].f0C = 4.0f;
    self->SprayData()[6].f10 = 30.0f;
    self->SprayData()[6].f14 = 1.0f;
    self->SprayData()[6].f18 = 20.0f;
    self->SprayData()[6].f1C = 0;
    self->SprayData()[6].f20 = 0;
    self->SprayData()[6].f24 = 0;
    self->SprayData()[6].f28 = 0;
    self->SprayData()[6].f2C = 0;
    self->SprayData()[6].f30 = 10.0f;
    self->SprayData()[6].f34 = 10.0f;
    self->SprayData()[6].f38 = 0.0f;
    self->SprayData()[6].f3C = 0;
    self->SprayData()[6].f40 = 0;
    self->SprayData()[6].f44 = 0;
    self->SprayData()[6].f48 = 0;
    self->SprayData()[6].f4C = 0;
    self->SprayData()[6].f50 = 200.0f;
    self->SprayData()[6].f54 = 60.0f;
    self->SprayData()[6].f58 = 0;
    self->SprayData()[6].f5C = 0;
    self->SprayData()[6].f60 = 0.0f;
    self->SprayData()[6].f64 = 60.0f;
    self->SprayData()[6].f68 = 0;
    self->SprayData()[6].f6C = 0;
    self->SprayData()[6].f70 = 0;
    self->SprayData()[6].f74 = 0.0f;
    self->SprayData()[6].f78 = 0;
    self->SprayData()[6].f7C = 0;
    self->SprayData()[6].f80 = -1250.0f;
    self->SprayData()[6].f84 = 0.5f;
    self->SprayData()[6].f88 = 1.0f;
    self->SprayData()[6].f8C = 1.0f;
    self->SprayData()[6].f90 = 1.0f;
    self->SprayData()[6].f94 = 0.0f;
    self->SprayData()[6].f98 = 1.0f;
    self->SprayData()[6].f9C = 1.0f;
    self->SprayData()[6].fA0 = 1.0f;
    self->SprayData()[6].fA4 = 0;
    self->SprayData()[6].fA8 = 0;
    self->SprayData()[6].fAC = 0;
    self->SprayData()[6].fB0 = 0;
    self->SprayData()[6].fB4 = 0;
    self->SprayData()[6].fB8 = 0;
    self->SprayData()[6].fBC = 0;
    self->SprayData()[6].fC0 = 0;
    self->SprayData()[6].fC8 = 1;
    self->SprayData()[6].fCC = 60.0f;
    self->SprayData()[6].fC4 = 6;
    self->SprayData()[6].fD0 = 1;
    self->SprayData()[6].fD4 = 20.0f;
    self->SprayData()[6].velocityScale = 0.0f;
    self->SprayData()[6].normalScale = 0.0f;
    self->SprayData()[6].normalSpeedScale = 0.0f;
    self->SprayData()[6].sideSpeedScale = 0.0f;
    self->SprayData()[7].f00 = 2;
    self->SprayData()[7].f04 = 0;
    self->SprayData()[7].f08 = -1.0f;
    self->SprayData()[7].f0C = 1.5f;
    self->SprayData()[7].f10 = 30.0f;
    self->SprayData()[7].f14 = 0.6000000238418579f;
    self->SprayData()[7].f18 = 15.0f;
    self->SprayData()[7].f1C = 0;
    self->SprayData()[7].f20 = 0;
    self->SprayData()[7].f24 = 0;
    self->SprayData()[7].f28 = 0;
    self->SprayData()[7].f2C = 0;
    self->SprayData()[7].f30 = 0.0f;
    self->SprayData()[7].f34 = 0.0f;
    self->SprayData()[7].f38 = 0.0f;
    self->SprayData()[7].f3C = 0;
    self->SprayData()[7].f40 = 0;
    self->SprayData()[7].f44 = 0;
    self->SprayData()[7].f48 = 0;
    self->SprayData()[7].f4C = 0;
    self->SprayData()[7].f50 = 0.0f;
    self->SprayData()[7].f54 = 40.0f;
    self->SprayData()[7].f58 = 0;
    self->SprayData()[7].f5C = 0;
    self->SprayData()[7].f60 = 0.0f;
    self->SprayData()[7].f64 = 40.0f;
    self->SprayData()[7].f68 = 0;
    self->SprayData()[7].f6C = 0;
    self->SprayData()[7].f70 = 0;
    self->SprayData()[7].f74 = 40.0f;
    self->SprayData()[7].f78 = 0;
    self->SprayData()[7].f7C = 0;
    self->SprayData()[7].f80 = -20.0f;
    self->SprayData()[7].f84 = 0.30000001192092896f;
    self->SprayData()[7].f88 = 1.0f;
    self->SprayData()[7].f8C = 1.0f;
    self->SprayData()[7].f90 = 1.0f;
    self->SprayData()[7].f94 = 0.0f;
    self->SprayData()[7].f98 = 1.0f;
    self->SprayData()[7].f9C = 1.0f;
    self->SprayData()[7].fA0 = 1.0f;
    self->SprayData()[7].fA4 = 0;
    self->SprayData()[7].fA8 = 0;
    self->SprayData()[7].fAC = 0;
    self->SprayData()[7].fB0 = 0;
    self->SprayData()[7].fB4 = 0;
    self->SprayData()[7].fB8 = 0;
    self->SprayData()[7].fBC = 0;
    self->SprayData()[7].fC0 = 0;
    self->SprayData()[7].fC8 = 1;
    self->SprayData()[7].fCC = 65.0f;
    self->SprayData()[7].fC4 = 5;
    self->SprayData()[7].fD0 = 1;
    self->SprayData()[7].fD4 = 20.0f;
    self->SprayData()[7].velocityScale = 0.6499999761581421f;
    self->SprayData()[7].normalScale = 20.0f;
    self->SprayData()[7].normalSpeedScale = 0.0f;
    self->SprayData()[7].sideSpeedScale = 0.0f;
    self->SprayData()[8].f00 = 1;
    self->SprayData()[8].f04 = 0;
    self->SprayData()[8].f08 = -1.0f;
    self->SprayData()[8].f0C = 1.7500100135803223f;
    self->SprayData()[8].f10 = 40.0f;
    self->SprayData()[8].f14 = 0.800000011920929f;
    self->SprayData()[8].f18 = 10.0f;
    self->SprayData()[8].f1C = 0;
    self->SprayData()[8].f20 = 0;
    self->SprayData()[8].f24 = 0;
    self->SprayData()[8].f28 = 0;
    self->SprayData()[8].f2C = 0;
    self->SprayData()[8].f30 = 0.0f;
    self->SprayData()[8].f34 = 0.0f;
    self->SprayData()[8].f38 = 0.0f;
    self->SprayData()[8].f3C = 0;
    self->SprayData()[8].f40 = 0;
    self->SprayData()[8].f44 = 0;
    self->SprayData()[8].f48 = 0;
    self->SprayData()[8].f4C = 0;
    self->SprayData()[8].f50 = 0.0f;
    self->SprayData()[8].f54 = 0.0f;
    self->SprayData()[8].f58 = 0;
    self->SprayData()[8].f5C = 0;
    self->SprayData()[8].f60 = 0.0f;
    self->SprayData()[8].f64 = 0.0f;
    self->SprayData()[8].f68 = 0;
    self->SprayData()[8].f6C = 0;
    self->SprayData()[8].f70 = 0;
    self->SprayData()[8].f74 = 0.0f;
    self->SprayData()[8].f78 = 0;
    self->SprayData()[8].f7C = 0;
    self->SprayData()[8].f80 = 0.0f;
    self->SprayData()[8].f84 = 0.3499999940395355f;
    self->SprayData()[8].f88 = 1.0f;
    self->SprayData()[8].f8C = 1.0f;
    self->SprayData()[8].f90 = 1.0f;
    self->SprayData()[8].f94 = 0.0f;
    self->SprayData()[8].f98 = 1.0f;
    self->SprayData()[8].f9C = 1.0f;
    self->SprayData()[8].fA0 = 1.0f;
    self->SprayData()[8].fA4 = 0;
    self->SprayData()[8].fA8 = 0;
    self->SprayData()[8].fAC = 0;
    self->SprayData()[8].fB0 = 0;
    self->SprayData()[8].fB4 = 0;
    self->SprayData()[8].fB8 = 0;
    self->SprayData()[8].fBC = 0;
    self->SprayData()[8].fC0 = 0;
    self->SprayData()[8].fC8 = 1;
    self->SprayData()[8].fCC = 65.0f;
    self->SprayData()[8].fC4 = 5;
    self->SprayData()[8].fD0 = 1;
    self->SprayData()[8].fD4 = 20.0f;
    self->SprayData()[8].velocityScale = 0.30000001192092896f;
    self->SprayData()[8].normalScale = 0.0f;
    self->SprayData()[8].normalSpeedScale = 0.0f;
    self->SprayData()[8].sideSpeedScale = 0.0f;
    self->SprayData()[9].f00 = 2;
    self->SprayData()[9].f04 = 0;
    self->SprayData()[9].f08 = -1.0f;
    self->SprayData()[9].f0C = 1.5f;
    self->SprayData()[9].f10 = 9.999999747378752e-06f;
    self->SprayData()[9].f14 = 0.4000000059604645f;
    self->SprayData()[9].f18 = 0.0f;
    self->SprayData()[9].f1C = 0;
    self->SprayData()[9].f20 = 0;
    self->SprayData()[9].f24 = 0;
    self->SprayData()[9].f28 = 0;
    self->SprayData()[9].f2C = 0;
    self->SprayData()[9].f30 = 0.0f;
    self->SprayData()[9].f34 = 0.0f;
    self->SprayData()[9].f38 = 0.0f;
    self->SprayData()[9].f3C = 0;
    self->SprayData()[9].f40 = 0;
    self->SprayData()[9].f44 = 0;
    self->SprayData()[9].f48 = 0;
    self->SprayData()[9].f4C = 0;
    self->SprayData()[9].f50 = 0.0f;
    self->SprayData()[9].f54 = 200.0f;
    self->SprayData()[9].f58 = 0;
    self->SprayData()[9].f5C = 0;
    self->SprayData()[9].f60 = 0.0f;
    self->SprayData()[9].f64 = 200.0f;
    self->SprayData()[9].f68 = 0;
    self->SprayData()[9].f6C = 0;
    self->SprayData()[9].f70 = 0;
    self->SprayData()[9].f74 = 200.0f;
    self->SprayData()[9].f78 = 0;
    self->SprayData()[9].f7C = 0;
    self->SprayData()[9].f80 = 0.0f;
    self->SprayData()[9].f84 = 0.25f;
    self->SprayData()[9].f88 = 1.0f;
    self->SprayData()[9].f8C = 1.0f;
    self->SprayData()[9].f90 = 1.0f;
    self->SprayData()[9].f94 = 0.0f;
    self->SprayData()[9].f98 = 1.0f;
    self->SprayData()[9].f9C = 1.0f;
    self->SprayData()[9].fA0 = 1.0f;
    self->SprayData()[9].fA4 = 0;
    self->SprayData()[9].fA8 = 0;
    self->SprayData()[9].fAC = 0;
    self->SprayData()[9].fB0 = 0;
    self->SprayData()[9].fB4 = 0;
    self->SprayData()[9].fB8 = 0;
    self->SprayData()[9].fBC = 0;
    self->SprayData()[9].fC0 = 0;
    self->SprayData()[9].fC8 = 1;
    self->SprayData()[9].fCC = 51.220001220703125f;
    self->SprayData()[9].fC4 = 5;
    self->SprayData()[9].fD0 = 1;
    self->SprayData()[9].fD4 = 20.0f;
    self->SprayData()[9].velocityScale = 0.800000011920929f;
    self->SprayData()[9].normalScale = 0.0f;
    self->SprayData()[9].normalSpeedScale = 0.0f;
    self->SprayData()[9].sideSpeedScale = 0.0f;
    self->mBoneIndicies = operator new(0x78, str_BoneIndicies, 0, 0);
    cDynamicSprayFX_tuneBurstEmitters((cDynamicSprayFX*)self);
    cDynamicSprayFX_reinitEmitters_E4A8(self);
    cDynamicSprayFX_reset((cDynamicSprayFX*)self);
    return self;
}
#else
/**
 * Constructs a rider's snow spray effect: ten particle emitters and their ten spray settings.
 *
 * The cRider virtual base is built first when this is the complete object. Allocates the emitters
 * ("DynamicSprayEmitter") and the spray data ("DynamicSprayData", each setting filled in here with its particle
 * count, life, size, gravity, colour and speeds) and the 30 bone indices ("BoneIndicies"). It then tunes the burst
 * emitters, re-initialises the emitters and resets the effect.
 */
cDynamicSprayFX::cDynamicSprayFX()
{
    mPowderLevel = 0.0f;
    mHeadPuffAccum = 0.0f;
    mHeadPuffBlink = 0;
    mHeadPuffTimer = 0.0f;
    mHeadPuffPeriod = 0.0f;
    mBurstStrength = 0.0f;
    mBurstSurface = 0;
    unk_008 = 50.0f;
    unk_00C = 1;
    mbReinitEmitters = 1;
    mEmitters = new (str_DynamicSprayEmitter, 0, 0) cDynamicColourEmitter[10];
    mSprayData = new (str_DynamicSprayData, 0, 0) sSprayParams[10];
    mSprayData[0].f00 = 2;
    mSprayData[0].f04 = 0;
    mSprayData[0].f08 = -1.0f;
    mSprayData[0].f0C = 2.5f;
    mSprayData[0].f10 = 10.0f;
    mSprayData[0].f14 = 0.6f;
    mSprayData[0].f18 = 10.0f;
    mSprayData[0].f1C = 0;
    mSprayData[0].f20 = 0;
    mSprayData[0].f24 = 0;
    mSprayData[0].f28 = 0;
    mSprayData[0].f2C = 0;
    mSprayData[0].f30 = 5.0f;
    mSprayData[0].f34 = 5.0f;
    mSprayData[0].f38 = 5.0f;
    mSprayData[0].f3C = 0;
    mSprayData[0].f40 = 0;
    mSprayData[0].f44 = 0;
    mSprayData[0].f48 = 0;
    mSprayData[0].f4C = 0;
    mSprayData[0].f50 = 0.0f;
    mSprayData[0].f54 = 50.0f;
    mSprayData[0].f58 = 0;
    mSprayData[0].f5C = 0;
    mSprayData[0].f60 = 0.0f;
    mSprayData[0].f64 = 50.0f;
    mSprayData[0].f68 = 0;
    mSprayData[0].f6C = 0;
    mSprayData[0].f70 = 0;
    mSprayData[0].f74 = 50.0f;
    mSprayData[0].f78 = 0;
    mSprayData[0].f7C = 0;
    mSprayData[0].f80 = -150.0f;
    mSprayData[0].f84 = 0.4f;
    mSprayData[0].f88 = 1.0f;
    mSprayData[0].f8C = 1.0f;
    mSprayData[0].f90 = 1.0f;
    mSprayData[0].f94 = 0.0f;
    mSprayData[0].f98 = 1.0f;
    mSprayData[0].f9C = 1.0f;
    mSprayData[0].fA0 = 1.0f;
    mSprayData[0].fA4 = 0;
    mSprayData[0].fA8 = 0;
    mSprayData[0].fAC = 0;
    mSprayData[0].fB0 = 0;
    mSprayData[0].fB4 = 0;
    mSprayData[0].fB8 = 0;
    mSprayData[0].fBC = 0;
    mSprayData[0].fC0 = 0;
    mSprayData[0].fC8 = 1;
    mSprayData[0].fCC = 35.0f;
    mSprayData[0].fC4 = 5;
    mSprayData[0].fD0 = 1;
    mSprayData[0].fD4 = 20.0f;
    mSprayData[0].velocityScale = 0.4f;
    mSprayData[0].normalScale = 0.0f;
    mSprayData[0].normalSpeedScale = 0.0f;
    mSprayData[0].sideSpeedScale = 0.0f;
    mSprayData[1].f00 = 5;
    mSprayData[1].f04 = 0;
    mSprayData[1].f08 = -1.0f;
    mSprayData[1].f0C = 1.0f;
    mSprayData[1].f10 = 8.0f;
    mSprayData[1].f14 = 1.0f;
    mSprayData[1].f18 = 6.0f;
    mSprayData[1].f1C = 0;
    mSprayData[1].f20 = 0;
    mSprayData[1].f24 = 0;
    mSprayData[1].f28 = 0;
    mSprayData[1].f2C = 0;
    mSprayData[1].f30 = 0.0f;
    mSprayData[1].f34 = 0.0f;
    mSprayData[1].f38 = 0.0f;
    mSprayData[1].f3C = 0;
    mSprayData[1].f40 = 0;
    mSprayData[1].f44 = 0;
    mSprayData[1].f48 = 0;
    mSprayData[1].f4C = 0;
    mSprayData[1].f50 = 0.0f;
    mSprayData[1].f54 = 200.0f;
    mSprayData[1].f58 = 0;
    mSprayData[1].f5C = 0;
    mSprayData[1].f60 = 0.0f;
    mSprayData[1].f64 = 200.0f;
    mSprayData[1].f68 = 0;
    mSprayData[1].f6C = 0;
    mSprayData[1].f70 = 0;
    mSprayData[1].f74 = 200.0f;
    mSprayData[1].f78 = 0;
    mSprayData[1].f7C = 0;
    mSprayData[1].f80 = -3000.0f;
    mSprayData[1].f84 = 1.0f;
    mSprayData[1].f88 = 1.0f;
    mSprayData[1].f8C = 1.0f;
    mSprayData[1].f90 = 1.0f;
    mSprayData[1].f94 = 1.0f;
    mSprayData[1].f98 = 1.0f;
    mSprayData[1].f9C = 1.0f;
    mSprayData[1].fA0 = 1.0f;
    mSprayData[1].fA4 = 0;
    mSprayData[1].fA8 = 0;
    mSprayData[1].fAC = 0;
    mSprayData[1].fB0 = 0;
    mSprayData[1].fB4 = 0;
    mSprayData[1].fB8 = 0;
    mSprayData[1].fBC = 0;
    mSprayData[1].fC0 = 0;
    mSprayData[1].fC8 = 1;
    mSprayData[1].fCC = 0.0f;
    mSprayData[1].fC4 = 14;
    mSprayData[1].fD0 = 8;
    mSprayData[1].fD4 = 30.0f;
    mSprayData[1].velocityScale = 0.4f;
    mSprayData[1].normalScale = 1000.0f;
    mSprayData[1].normalSpeedScale = 0.02f;
    mSprayData[1].sideSpeedScale = 0.15f;
    mSprayData[2].f00 = 6;
    mSprayData[2].f04 = 0;
    mSprayData[2].f08 = -1.0f;
    mSprayData[2].f0C = 1.0f;
    mSprayData[2].f10 = 2.5f;
    mSprayData[2].f14 = 1.0f;
    mSprayData[2].f18 = 1.2f;
    mSprayData[2].f1C = 0;
    mSprayData[2].f20 = 0;
    mSprayData[2].f24 = 0;
    mSprayData[2].f28 = 0;
    mSprayData[2].f2C = 0;
    mSprayData[2].f30 = 0.0f;
    mSprayData[2].f34 = 0.0f;
    mSprayData[2].f38 = 0.0f;
    mSprayData[2].f3C = 0;
    mSprayData[2].f40 = 0;
    mSprayData[2].f44 = 0;
    mSprayData[2].f48 = 0;
    mSprayData[2].f4C = 0;
    mSprayData[2].f50 = 0.0f;
    mSprayData[2].f54 = 200.0f;
    mSprayData[2].f58 = 0;
    mSprayData[2].f5C = 0;
    mSprayData[2].f60 = 0.0f;
    mSprayData[2].f64 = 200.0f;
    mSprayData[2].f68 = 0;
    mSprayData[2].f6C = 0;
    mSprayData[2].f70 = 0;
    mSprayData[2].f74 = 200.0f;
    mSprayData[2].f78 = 0;
    mSprayData[2].f7C = 0;
    mSprayData[2].f80 = -3000.0f;
    mSprayData[2].f84 = 1.0f;
    mSprayData[2].f88 = 1.0f;
    mSprayData[2].f8C = 1.0f;
    mSprayData[2].f90 = 1.0f;
    mSprayData[2].f94 = 1.0f;
    mSprayData[2].f98 = 1.0f;
    mSprayData[2].f9C = 1.0f;
    mSprayData[2].fA0 = 1.0f;
    mSprayData[2].fA4 = 0;
    mSprayData[2].fA8 = 0;
    mSprayData[2].fAC = 0;
    mSprayData[2].fB0 = 0;
    mSprayData[2].fB4 = 0;
    mSprayData[2].fB8 = 0;
    mSprayData[2].fBC = 0;
    mSprayData[2].fC0 = 0;
    mSprayData[2].fC8 = 1;
    mSprayData[2].fCC = 2.5f;
    mSprayData[2].fC4 = 14;
    mSprayData[2].fD0 = 8;
    mSprayData[2].fD4 = 45.0f;
    mSprayData[2].velocityScale = 0.4f;
    mSprayData[2].normalScale = 1000.0f;
    mSprayData[2].normalSpeedScale = 0.02f;
    mSprayData[2].sideSpeedScale = 0.3f;
    mSprayData[3].f00 = 3;
    mSprayData[3].f04 = 0;
    mSprayData[3].f08 = -1.0f;
    mSprayData[3].f0C = 1.0f;
    mSprayData[3].f10 = 3.5f;
    mSprayData[3].f14 = 1.0f;
    mSprayData[3].f18 = 1.2f;
    mSprayData[3].f1C = 0;
    mSprayData[3].f20 = 0;
    mSprayData[3].f24 = 0;
    mSprayData[3].f28 = 0;
    mSprayData[3].f2C = 0;
    mSprayData[3].f30 = 0.0f;
    mSprayData[3].f34 = 0.0f;
    mSprayData[3].f38 = 0.0f;
    mSprayData[3].f3C = 0;
    mSprayData[3].f40 = 0;
    mSprayData[3].f44 = 0;
    mSprayData[3].f48 = 0;
    mSprayData[3].f4C = 0;
    mSprayData[3].f50 = 0.0f;
    mSprayData[3].f54 = 100.0f;
    mSprayData[3].f58 = 0;
    mSprayData[3].f5C = 0;
    mSprayData[3].f60 = 0.0f;
    mSprayData[3].f64 = 100.0f;
    mSprayData[3].f68 = 0;
    mSprayData[3].f6C = 0;
    mSprayData[3].f70 = 0;
    mSprayData[3].f74 = 100.0f;
    mSprayData[3].f78 = 0;
    mSprayData[3].f7C = 0;
    mSprayData[3].f80 = -2500.0f;
    mSprayData[3].f84 = 1.0f;
    mSprayData[3].f88 = 0.2f;
    mSprayData[3].f8C = 0.2f;
    mSprayData[3].f90 = 0.2f;
    mSprayData[3].f94 = 1.0f;
    mSprayData[3].f98 = 0.2f;
    mSprayData[3].f9C = 0.2f;
    mSprayData[3].fA0 = 0.2f;
    mSprayData[3].fA4 = 0;
    mSprayData[3].fA8 = 0;
    mSprayData[3].fAC = 0;
    mSprayData[3].fB0 = 0;
    mSprayData[3].fB4 = 0;
    mSprayData[3].fB8 = 0;
    mSprayData[3].fBC = 0;
    mSprayData[3].fC0 = 0;
    mSprayData[3].fC8 = 1;
    mSprayData[3].fCC = 0.0f;
    mSprayData[3].fC4 = 14;
    mSprayData[3].fD0 = 8;
    mSprayData[3].fD4 = 45.0f;
    mSprayData[3].velocityScale = 1.0f;
    mSprayData[3].normalScale = 900.0f;
    mSprayData[3].normalSpeedScale = 0.12f;
    mSprayData[3].sideSpeedScale = 0.25f;
    mSprayData[4].f00 = 1;
    mSprayData[4].f04 = 0;
    mSprayData[4].f08 = -1.0f;
    mSprayData[4].f0C = 1.1f;
    mSprayData[4].f10 = 5.0f;
    mSprayData[4].f14 = 0.45f;
    mSprayData[4].f18 = 0.0f;
    mSprayData[4].f1C = 0;
    mSprayData[4].f20 = 0;
    mSprayData[4].f24 = 0;
    mSprayData[4].f28 = 0;
    mSprayData[4].f2C = 0;
    mSprayData[4].f30 = 0.0f;
    mSprayData[4].f34 = 0.0f;
    mSprayData[4].f38 = 0.0f;
    mSprayData[4].f3C = 0;
    mSprayData[4].f40 = 0;
    mSprayData[4].f44 = 0;
    mSprayData[4].f48 = 0;
    mSprayData[4].f4C = 0;
    mSprayData[4].f50 = 0.0f;
    mSprayData[4].f54 = 40.0f;
    mSprayData[4].f58 = 0;
    mSprayData[4].f5C = 0;
    mSprayData[4].f60 = 40.0f;
    mSprayData[4].f64 = 0.0f;
    mSprayData[4].f68 = 0;
    mSprayData[4].f6C = 0;
    mSprayData[4].f70 = 0;
    mSprayData[4].f74 = 40.0f;
    mSprayData[4].f78 = 0;
    mSprayData[4].f7C = 0;
    mSprayData[4].f80 = 300.0f;
    mSprayData[4].f84 = 0.08f;
    mSprayData[4].f88 = 1.0f;
    mSprayData[4].f8C = 1.0f;
    mSprayData[4].f90 = 1.0f;
    mSprayData[4].f94 = 0.0f;
    mSprayData[4].f98 = 1.0f;
    mSprayData[4].f9C = 1.0f;
    mSprayData[4].fA0 = 1.0f;
    mSprayData[4].fA4 = 0;
    mSprayData[4].fA8 = 0;
    mSprayData[4].fAC = 0;
    mSprayData[4].fB0 = 0;
    mSprayData[4].fB4 = 0;
    mSprayData[4].fB8 = 0;
    mSprayData[4].fBC = 0;
    mSprayData[4].fC0 = 0;
    mSprayData[4].fC8 = 1;
    mSprayData[4].fCC = 32.0f;
    mSprayData[4].fC4 = 25;
    mSprayData[4].fD0 = 1;
    mSprayData[4].fD4 = 20.0f;
    mSprayData[4].velocityScale = 1.0f;
    mSprayData[4].normalScale = 0.0f;
    mSprayData[4].normalSpeedScale = 0.0f;
    mSprayData[4].sideSpeedScale = 0.0f;
    mSprayData[5].f00 = 2;
    mSprayData[5].f04 = 0;
    mSprayData[5].f08 = -1.0f;
    mSprayData[5].f0C = 4.0f;
    mSprayData[5].f10 = 55.0f;
    mSprayData[5].f14 = 1.0f;
    mSprayData[5].f18 = 25.0f;
    mSprayData[5].f1C = 0;
    mSprayData[5].f20 = 0;
    mSprayData[5].f24 = 0;
    mSprayData[5].f28 = 0;
    mSprayData[5].f2C = 0;
    mSprayData[5].f30 = 60.0f;
    mSprayData[5].f34 = 60.0f;
    mSprayData[5].f38 = 10.0f;
    mSprayData[5].f3C = 0;
    mSprayData[5].f40 = 0;
    mSprayData[5].f44 = 0;
    mSprayData[5].f48 = 0;
    mSprayData[5].f4C = 0;
    mSprayData[5].f50 = 400.0f;
    mSprayData[5].f54 = 500.0f;
    mSprayData[5].f58 = 0;
    mSprayData[5].f5C = 0;
    mSprayData[5].f60 = 0.0f;
    mSprayData[5].f64 = 500.0f;
    mSprayData[5].f68 = 0;
    mSprayData[5].f6C = 0;
    mSprayData[5].f70 = 0;
    mSprayData[5].f74 = 200.0f;
    mSprayData[5].f78 = 0;
    mSprayData[5].f7C = 0;
    mSprayData[5].f80 = -1800.0f;
    mSprayData[5].f84 = 0.6f;
    mSprayData[5].f88 = 1.0f;
    mSprayData[5].f8C = 1.0f;
    mSprayData[5].f90 = 1.0f;
    mSprayData[5].f94 = 0.0f;
    mSprayData[5].f98 = 1.0f;
    mSprayData[5].f9C = 1.0f;
    mSprayData[5].fA0 = 1.0f;
    mSprayData[5].fA4 = 0;
    mSprayData[5].fA8 = 0;
    mSprayData[5].fAC = 0;
    mSprayData[5].fB0 = 0;
    mSprayData[5].fB4 = 0;
    mSprayData[5].fB8 = 0;
    mSprayData[5].fBC = 0;
    mSprayData[5].fC0 = 0;
    mSprayData[5].fC8 = 1;
    mSprayData[5].fCC = 170.0f;
    mSprayData[5].fC4 = 6;
    mSprayData[5].fD0 = 1;
    mSprayData[5].fD4 = 20.0f;
    mSprayData[5].velocityScale = 0.0f;
    mSprayData[5].normalScale = 0.0f;
    mSprayData[5].normalSpeedScale = 0.0f;
    mSprayData[5].sideSpeedScale = 0.0f;
    mSprayData[6].f00 = 1;
    mSprayData[6].f04 = 0;
    mSprayData[6].f08 = -1.0f;
    mSprayData[6].f0C = 4.0f;
    mSprayData[6].f10 = 30.0f;
    mSprayData[6].f14 = 1.0f;
    mSprayData[6].f18 = 20.0f;
    mSprayData[6].f1C = 0;
    mSprayData[6].f20 = 0;
    mSprayData[6].f24 = 0;
    mSprayData[6].f28 = 0;
    mSprayData[6].f2C = 0;
    mSprayData[6].f30 = 10.0f;
    mSprayData[6].f34 = 10.0f;
    mSprayData[6].f38 = 0.0f;
    mSprayData[6].f3C = 0;
    mSprayData[6].f40 = 0;
    mSprayData[6].f44 = 0;
    mSprayData[6].f48 = 0;
    mSprayData[6].f4C = 0;
    mSprayData[6].f50 = 200.0f;
    mSprayData[6].f54 = 60.0f;
    mSprayData[6].f58 = 0;
    mSprayData[6].f5C = 0;
    mSprayData[6].f60 = 0.0f;
    mSprayData[6].f64 = 60.0f;
    mSprayData[6].f68 = 0;
    mSprayData[6].f6C = 0;
    mSprayData[6].f70 = 0;
    mSprayData[6].f74 = 0.0f;
    mSprayData[6].f78 = 0;
    mSprayData[6].f7C = 0;
    mSprayData[6].f80 = -1250.0f;
    mSprayData[6].f84 = 0.5f;
    mSprayData[6].f88 = 1.0f;
    mSprayData[6].f8C = 1.0f;
    mSprayData[6].f90 = 1.0f;
    mSprayData[6].f94 = 0.0f;
    mSprayData[6].f98 = 1.0f;
    mSprayData[6].f9C = 1.0f;
    mSprayData[6].fA0 = 1.0f;
    mSprayData[6].fA4 = 0;
    mSprayData[6].fA8 = 0;
    mSprayData[6].fAC = 0;
    mSprayData[6].fB0 = 0;
    mSprayData[6].fB4 = 0;
    mSprayData[6].fB8 = 0;
    mSprayData[6].fBC = 0;
    mSprayData[6].fC0 = 0;
    mSprayData[6].fC8 = 1;
    mSprayData[6].fCC = 60.0f;
    mSprayData[6].fC4 = 6;
    mSprayData[6].fD0 = 1;
    mSprayData[6].fD4 = 20.0f;
    mSprayData[6].velocityScale = 0.0f;
    mSprayData[6].normalScale = 0.0f;
    mSprayData[6].normalSpeedScale = 0.0f;
    mSprayData[6].sideSpeedScale = 0.0f;
    mSprayData[7].f00 = 2;
    mSprayData[7].f04 = 0;
    mSprayData[7].f08 = -1.0f;
    mSprayData[7].f0C = 1.5f;
    mSprayData[7].f10 = 30.0f;
    mSprayData[7].f14 = 0.6f;
    mSprayData[7].f18 = 15.0f;
    mSprayData[7].f1C = 0;
    mSprayData[7].f20 = 0;
    mSprayData[7].f24 = 0;
    mSprayData[7].f28 = 0;
    mSprayData[7].f2C = 0;
    mSprayData[7].f30 = 0.0f;
    mSprayData[7].f34 = 0.0f;
    mSprayData[7].f38 = 0.0f;
    mSprayData[7].f3C = 0;
    mSprayData[7].f40 = 0;
    mSprayData[7].f44 = 0;
    mSprayData[7].f48 = 0;
    mSprayData[7].f4C = 0;
    mSprayData[7].f50 = 0.0f;
    mSprayData[7].f54 = 40.0f;
    mSprayData[7].f58 = 0;
    mSprayData[7].f5C = 0;
    mSprayData[7].f60 = 0.0f;
    mSprayData[7].f64 = 40.0f;
    mSprayData[7].f68 = 0;
    mSprayData[7].f6C = 0;
    mSprayData[7].f70 = 0;
    mSprayData[7].f74 = 40.0f;
    mSprayData[7].f78 = 0;
    mSprayData[7].f7C = 0;
    mSprayData[7].f80 = -20.0f;
    mSprayData[7].f84 = 0.3f;
    mSprayData[7].f88 = 1.0f;
    mSprayData[7].f8C = 1.0f;
    mSprayData[7].f90 = 1.0f;
    mSprayData[7].f94 = 0.0f;
    mSprayData[7].f98 = 1.0f;
    mSprayData[7].f9C = 1.0f;
    mSprayData[7].fA0 = 1.0f;
    mSprayData[7].fA4 = 0;
    mSprayData[7].fA8 = 0;
    mSprayData[7].fAC = 0;
    mSprayData[7].fB0 = 0;
    mSprayData[7].fB4 = 0;
    mSprayData[7].fB8 = 0;
    mSprayData[7].fBC = 0;
    mSprayData[7].fC0 = 0;
    mSprayData[7].fC8 = 1;
    mSprayData[7].fCC = 65.0f;
    mSprayData[7].fC4 = 5;
    mSprayData[7].fD0 = 1;
    mSprayData[7].fD4 = 20.0f;
    mSprayData[7].velocityScale = 0.65f;
    mSprayData[7].normalScale = 20.0f;
    mSprayData[7].normalSpeedScale = 0.0f;
    mSprayData[7].sideSpeedScale = 0.0f;
    mSprayData[8].f00 = 1;
    mSprayData[8].f04 = 0;
    mSprayData[8].f08 = -1.0f;
    mSprayData[8].f0C = 1.75001f;
    mSprayData[8].f10 = 40.0f;
    mSprayData[8].f14 = 0.8f;
    mSprayData[8].f18 = 10.0f;
    mSprayData[8].f1C = 0;
    mSprayData[8].f20 = 0;
    mSprayData[8].f24 = 0;
    mSprayData[8].f28 = 0;
    mSprayData[8].f2C = 0;
    mSprayData[8].f30 = 0.0f;
    mSprayData[8].f34 = 0.0f;
    mSprayData[8].f38 = 0.0f;
    mSprayData[8].f3C = 0;
    mSprayData[8].f40 = 0;
    mSprayData[8].f44 = 0;
    mSprayData[8].f48 = 0;
    mSprayData[8].f4C = 0;
    mSprayData[8].f50 = 0.0f;
    mSprayData[8].f54 = 0.0f;
    mSprayData[8].f58 = 0;
    mSprayData[8].f5C = 0;
    mSprayData[8].f60 = 0.0f;
    mSprayData[8].f64 = 0.0f;
    mSprayData[8].f68 = 0;
    mSprayData[8].f6C = 0;
    mSprayData[8].f70 = 0;
    mSprayData[8].f74 = 0.0f;
    mSprayData[8].f78 = 0;
    mSprayData[8].f7C = 0;
    mSprayData[8].f80 = 0.0f;
    mSprayData[8].f84 = 0.35f;
    mSprayData[8].f88 = 1.0f;
    mSprayData[8].f8C = 1.0f;
    mSprayData[8].f90 = 1.0f;
    mSprayData[8].f94 = 0.0f;
    mSprayData[8].f98 = 1.0f;
    mSprayData[8].f9C = 1.0f;
    mSprayData[8].fA0 = 1.0f;
    mSprayData[8].fA4 = 0;
    mSprayData[8].fA8 = 0;
    mSprayData[8].fAC = 0;
    mSprayData[8].fB0 = 0;
    mSprayData[8].fB4 = 0;
    mSprayData[8].fB8 = 0;
    mSprayData[8].fBC = 0;
    mSprayData[8].fC0 = 0;
    mSprayData[8].fC8 = 1;
    mSprayData[8].fCC = 65.0f;
    mSprayData[8].fC4 = 5;
    mSprayData[8].fD0 = 1;
    mSprayData[8].fD4 = 20.0f;
    mSprayData[8].velocityScale = 0.3f;
    mSprayData[8].normalScale = 0.0f;
    mSprayData[8].normalSpeedScale = 0.0f;
    mSprayData[8].sideSpeedScale = 0.0f;
    mSprayData[9].f00 = 2;
    mSprayData[9].f04 = 0;
    mSprayData[9].f08 = -1.0f;
    mSprayData[9].f0C = 1.5f;
    mSprayData[9].f10 = 9.999999747378752e-06f;
    mSprayData[9].f14 = 0.4f;
    mSprayData[9].f18 = 0.0f;
    mSprayData[9].f1C = 0;
    mSprayData[9].f20 = 0;
    mSprayData[9].f24 = 0;
    mSprayData[9].f28 = 0;
    mSprayData[9].f2C = 0;
    mSprayData[9].f30 = 0.0f;
    mSprayData[9].f34 = 0.0f;
    mSprayData[9].f38 = 0.0f;
    mSprayData[9].f3C = 0;
    mSprayData[9].f40 = 0;
    mSprayData[9].f44 = 0;
    mSprayData[9].f48 = 0;
    mSprayData[9].f4C = 0;
    mSprayData[9].f50 = 0.0f;
    mSprayData[9].f54 = 200.0f;
    mSprayData[9].f58 = 0;
    mSprayData[9].f5C = 0;
    mSprayData[9].f60 = 0.0f;
    mSprayData[9].f64 = 200.0f;
    mSprayData[9].f68 = 0;
    mSprayData[9].f6C = 0;
    mSprayData[9].f70 = 0;
    mSprayData[9].f74 = 200.0f;
    mSprayData[9].f78 = 0;
    mSprayData[9].f7C = 0;
    mSprayData[9].f80 = 0.0f;
    mSprayData[9].f84 = 0.25f;
    mSprayData[9].f88 = 1.0f;
    mSprayData[9].f8C = 1.0f;
    mSprayData[9].f90 = 1.0f;
    mSprayData[9].f94 = 0.0f;
    mSprayData[9].f98 = 1.0f;
    mSprayData[9].f9C = 1.0f;
    mSprayData[9].fA0 = 1.0f;
    mSprayData[9].fA4 = 0;
    mSprayData[9].fA8 = 0;
    mSprayData[9].fAC = 0;
    mSprayData[9].fB0 = 0;
    mSprayData[9].fB4 = 0;
    mSprayData[9].fB8 = 0;
    mSprayData[9].fBC = 0;
    mSprayData[9].fC0 = 0;
    mSprayData[9].fC8 = 1;
    mSprayData[9].fCC = 51.22f;
    mSprayData[9].fC4 = 5;
    mSprayData[9].fD0 = 1;
    mSprayData[9].fD4 = 20.0f;
    mSprayData[9].velocityScale = 0.8f;
    mSprayData[9].normalScale = 0.0f;
    mSprayData[9].normalSpeedScale = 0.0f;
    mSprayData[9].sideSpeedScale = 0.0f;
    mBoneIndicies = new (str_BoneIndicies, 0, 0) int[30];  // 0x78 bytes
    tuneBurstEmitters();
    reinitEmitters();
    reset();
}
#endif /* RETAIL_VTABLES */
#endif

//100%
INCLUDE_ASM("visualfx/dynamicsprayfx", cDynamicSprayFX__cDynamicSprayFX);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
#include "visualfx/boardwakefx_classes.h"

#if RETAIL_VTABLES
/**
 * Destroys a snow spray effect's arrays: the emitters (mEmitters), the spray data (mSprayData) and the bone indices
 * (mBoneIndicies).
 */
cVbDtor002DF1C8::~cVbDtor002DF1C8()
{
    delete[] mEmitters;
    if (mSprayData != 0) cMemMan_free(mSprayData);
    if (mBoneIndicies != 0) cMemMan_free(mBoneIndicies);
}

// PORT: the compiler names this dtor _$_15cVbDtor002DF1C8; expose it under the address-derived name.
__asm__(".globl cDynamicSprayFX__cDynamicSprayFX\n.type cDynamicSprayFX__cDynamicSprayFX,@function\ncDynamicSprayFX__cDynamicSprayFX = _$_15cVbDtor002DF1C8\n.size cDynamicSprayFX__cDynamicSprayFX,0x1E8\n");

// PORT: the retail names of the vtables and dtors g++ references here.
__asm__("_vt$15cVbDtor002DF1C8$13cRiderVbC_bwf = cDynamicSprayFX_cScriptObject_vtbl\n"
        "_vt$15cVbDtor002DF1C8$14cRiderVbBC_bwf = cRider_cScriptObjRider_vtbl\n"
        "_vt$15cVbDtor002DF1C8$12cRiderVb_bwf = cDynamicSprayFX_cRider_vtbl\n"
        "_$_12cRiderVb_bwf = _$_6cRider\n");
#else
/**
 * Destroys a snow spray effect's arrays: the emitters (mEmitters), the spray data (mSprayData) and the bone indices
 * (mBoneIndicies). The PS2 build compiles this destructor from the view above (cVbDtor002DF1C8).
 */
cDynamicSprayFX::~cDynamicSprayFX()
{
    delete[] mEmitters;
    if (mSprayData != 0) cMemMan_free(mSprayData);
    if (mBoneIndicies != 0) cMemMan_free(mBoneIndicies);
}
#endif /* RETAIL_VTABLES */
#endif

//100%
INCLUDE_ASM("visualfx/dynamicsprayfx", cDynamicSprayFX_reset);
#ifdef SKIP_ASM
extern "C" void cDynamicSprayFX_selectEmittersForLOD(cDynamicSprayFX* self);

/**
 * Resets a rider's snow spray effect.
 *
 * Sets mBurstAlpha to 0.5 and mColour to white, and zeroes mShedAmount, mPowderLevel, mHeadPuffGlow, mLastSpeed,
 * mShedBone, mBoneIndiciesValid (so the bone table is looked up again), mBurstStrength and the lean side mLeanSide.
 * When the stored player flag (mIsPlayer) no longer matches
 * whether the rider has a view (mViewIndex >= 0) it re-tunes the emitters with cDynamicSprayFX_tuneBurstEmitters; then it picks the
 * emitters for the rider's detail level (cDynamicSprayFX_selectEmittersForLOD). The cDynamicSprayFX constructor and cRiderHandler_resetRiderFX
 * (on cRiderHandler + 0xB40) call it.
 */
void cDynamicSprayFX::reset()
{
    t4Vector white;
    white.x = 1.0f;
    white.y = 1.0f;
    white.z = 1.0f;
    white.w = 1.0f;
    mBurstAlpha = 0.5f;
    mPowderLevel = 0.0f;
    mColour = white;
    mLastSpeed = 0.0f;
    mShedAmount = 0.0f;
    mHeadPuffGlow = 0.0f;
    mBoneIndiciesValid = 0;
    mShedBone = 0;
    mBurstStrength = 0.0f;
    mLeanSide = 0.0f;
    if (mIsPlayer != (mViewIndex >= 0)) {
        tuneBurstEmitters();
    }
    selectEmittersForLOD();
}
#endif

//100%
INCLUDE_ASM("visualfx/dynamicsprayfx", cDynamicSprayFX_reinitEmitters);
#ifdef SKIP_ASM
/**
 * Re-initialises the ten spray emitters from their spray settings and clears the re-init flag (mbReinitEmitters).
 *
 * Emitter i of mEmitters gets setupEmitter (virtual slot 3) with spray setting i of mSprayData and the emitter's
 * m_emitter.SeedX0 (a setting starts with its tParticleData). The cDynamicSprayFX constructor calls it, and update
 * does while mbReinitEmitters is set.
 */
void cDynamicSprayFX::reinitEmitters()
{
    int i;
    for (i = 0; i < 10; i++) {
        mEmitters[i].setupEmitter((tParticleData*)&mSprayData[i], mEmitters[i].m_emitter.SeedX0);
    }
    mbReinitEmitters = 0;
}
#endif

//100%
INCLUDE_ASM("visualfx/dynamicsprayfx", cDynamicSprayFX_lookUpBones);
#ifdef SKIP_ASM
/**
 * Looks up the 30 rider bones the spray effect uses and marks the table as filled (mBoneIndiciesValid = 1).
 *
 * Stores cAnimModel_getBoneSkelIndex results for the rider's mAnimModel into the 0x78-byte table mBoneIndicies: shins,
 * feet, thighs, hips, spine, neck, clavicles, biceps, forearms and hands by name ("shinleft_b", "footleft_b", ...).
 * Entries 0-14 and 15-29 repeat the leg, hip and spine bones; entry 12 is "handright_b" between left-arm bones,
 * possibly a slip. cDynamicSprayFX_update calls it while mBoneIndiciesValid is 0.
 */
void cDynamicSprayFX::lookUpBones()
{
    mBoneIndicies[0] = mAnimModel->getBoneSkelIndex(0, "shinleft");
    mBoneIndicies[1] = mAnimModel->getBoneSkelIndex(0, "footleft");
    mBoneIndicies[2] = mAnimModel->getBoneSkelIndex(0, "shinright");
    mBoneIndicies[3] = mAnimModel->getBoneSkelIndex(0, "footright");
    mBoneIndicies[4] = mAnimModel->getBoneSkelIndex(0, "thighleft");
    mBoneIndicies[5] = mAnimModel->getBoneSkelIndex(0, "thighright");
    mBoneIndicies[6] = mAnimModel->getBoneSkelIndex(0, "hips");
    mBoneIndicies[7] = mAnimModel->getBoneSkelIndex(0, "lowerspine");
    mBoneIndicies[8] = mAnimModel->getBoneSkelIndex(0, "middlespine");
    mBoneIndicies[9] = mAnimModel->getBoneSkelIndex(0, "upperspine");
    mBoneIndicies[10] = mAnimModel->getBoneSkelIndex(0, "neck");
    mBoneIndicies[11] = mAnimModel->getBoneSkelIndex(0, "clavicleleft");
    mBoneIndicies[12] = mAnimModel->getBoneSkelIndex(0, "handright");
    mBoneIndicies[13] = mAnimModel->getBoneSkelIndex(0, "bicepleft");
    mBoneIndicies[14] = mAnimModel->getBoneSkelIndex(0, "biceptwistleft");
    mBoneIndicies[15] = mAnimModel->getBoneSkelIndex(0, "shinleft");
    mBoneIndicies[16] = mAnimModel->getBoneSkelIndex(0, "footleft");
    mBoneIndicies[17] = mAnimModel->getBoneSkelIndex(0, "shinright");
    mBoneIndicies[18] = mAnimModel->getBoneSkelIndex(0, "footright");
    mBoneIndicies[19] = mAnimModel->getBoneSkelIndex(0, "thighleft");
    mBoneIndicies[20] = mAnimModel->getBoneSkelIndex(0, "thighright");
    mBoneIndicies[21] = mAnimModel->getBoneSkelIndex(0, "hips");
    mBoneIndicies[22] = mAnimModel->getBoneSkelIndex(0, "lowerspine");
    mBoneIndicies[23] = mAnimModel->getBoneSkelIndex(0, "middlespine");
    mBoneIndicies[24] = mAnimModel->getBoneSkelIndex(0, "forearmleft");
    mBoneIndicies[25] = mAnimModel->getBoneSkelIndex(0, "handleft");
    mBoneIndicies[26] = mAnimModel->getBoneSkelIndex(0, "clavicleright");
    mBoneIndicies[27] = mAnimModel->getBoneSkelIndex(0, "bicepright");
    mBoneIndicies[28] = mAnimModel->getBoneSkelIndex(0, "biceptwistright");
    mBoneIndicies[29] = mAnimModel->getBoneSkelIndex(0, "forearmright");
    int i;
    for (i = 0; i < 30; i++) {
    }
    mBoneIndiciesValid = 1;
}
#endif

//100%
INCLUDE_ASM("visualfx/dynamicsprayfx", cDynamicSprayFX_update);
#ifdef SKIP_ASM
extern "C" void func_002E02B8_F920(void*) __asm__("func_002E02B8");

static inline t4Vector wakeRowF920(cRider* o, int k)
{
    // through a pointer to the bone's matrix: retail adds base first (SkelMatrices[b].row[k] puts the index first)
    t4Matrix* bone = &o->mAnimModel->SkelMatrices[o->mBoneBoardChild];
    return bone->row[k];
}

/**
 * Updates a rider's snow spray effect for this frame: samples the rider's state, then runs each enabled emitter's
 * update.
 *
 * Re-initialises the emitters when +0x60 is set (cDynamicSprayFX_reinitEmitters) and looks up the bones while +0x80 is 0
 * (cDynamicSprayFX_lookUpBones). Sets the lean side +0x12C to +-1 from PressMode, the layer-2 animation (23..28, 37, 38) and
 * IsRidingFakie, or 0; +0xB4 = -mSlewed[0].cur * (1 - |mSlewed[3].cur|), negated when riding fakie; +0xB8 the speed
 * (length of kRiderVt_getVelocity's vector), +0xBC its absolute value and +0xC0 the normalised mVelocity.
 *
 * The spray flag +0xB0 is cleared in motion states 1, 2 and 4 (cRider_getMotionState), in control state 9, or when
 * mIsInNIS is set without (mHiddenNIS clear, mNISShowBoardVisualFX and mOnGroundNIS set). +0x30/+0x40/+0x50/+0xA0 get
 * rows 1, 2, 0 and 3 of
 * the mBoneBoardChild matrix; +0xD0 the SurfPropCache record for mSurfaceType. A sharp slow-down (speed drop * 60 above
 * 555.6 at a speed above 555.6, or at least 27.8 in the NIS case) reports a burst through cDynamicSprayFX_recordBurst. The emitters
 * are re-chosen (cDynamicSprayFX_selectEmittersForLOD) when mLOD changed, the colour (+0x90) becomes the doubled table colour for the rider
 * (as in cBoardWakeFX_createSeg) with alpha 1, and every emitter whose m_enabled is set runs its update: 0
 * cDynamicSprayFX_updateBoardSpray, 1 func_002E02B8, 3 cDynamicSprayFX_updateCarveSpray, 4 cDynamicSprayFX_updateHeadPuff, 5 cDynamicSprayFX_updateBurst, 7 cDynamicSprayFX_updateSkidSpray, 8 cDynamicSprayFX_updatePowderTrail,
 * 9 cDynamicSprayFX_updateBodyShed. cRiderHandler_updateRiderFX and cAI_update call it on cRiderHandler + 0xB40.
 */
void cDynamicSprayFX::update()
{
    if (mbReinitEmitters != 0) {
        reinitEmitters();
    }
    if (mBoneIndiciesValid == 0) {
        lookUpBones();
    }
    mLeanSide = 0.0f;
    cRider* obj = this;
    if (obj->PressMode != 0) {
        int animId = obj->mRiderAnim->getCurrentAnimID(2);
        if ((animId >= kAID_NoseChangeFakie && animId <= kAID_NoseBalance) || animId == kAID_TailPivotL ||
            animId == kAID_TailPivotR) {
            mLeanSide = IsRidingFakie ? -1.0f : 1.0f;
        } else {
            mLeanSide = IsRidingFakie ? 1.0f : -1.0f;
        }
    }
    obj = this;
    mEdgeLean = -obj->mSlewed[0].cur * (1.0f - wakeAbsE398(obj->mSlewed[3].cur));
    if (obj->IsRidingFakie != 0) {
        mEdgeLean = -mEdgeLean;
    }
    cBeing& being = *this;
    float sp = Vec4Length(*being.getVelocity());
    mSpeed = sp;
    mAbsSpeed = wakeAbsE398(sp);
    mVelocityDir = mVelocity;
    if (0.0f < sp) {
        Vec4DivInPlaceNoClobber(mVelocityDir, Vec4Length(mVelocityDir));
    }
    mbSprayOn = 1;
    int st = getMotionState();
    mMotionState = st;
    if (st == MS_Air || st == MS_Wipeout || st == MS_Railslide || getControlState() == CS_Reset) {
        mbSprayOn = 0;
    } else {
        cRider* riderObj = this;
        if (riderObj->mIsInNIS != 0) {
            int nisSpray = riderObj->mHiddenNIS == 0 && riderObj->mNISShowBoardVisualFX != 0;
            if (!nisSpray || riderObj->mOnGroundNIS == 0) {
                mbSprayOn = 0;
            }
        }
    }
    if (PC_HOOK_HANDLED(board_fx_off, static_cast<cRider*>(this))) // PC: Tricky's moving ground (pc/tracks)
        mbSprayOn = 0;
    cRider* riderObj = this;
    mBoardForward = wakeRowF920(riderObj, 0);
    float acc = (mLastSpeed - mSpeed) * 59.999996f;
    mBoardUp = wakeRowF920(riderObj, 1);
    mBoardSide = wakeRowF920(riderObj, 2);
    mBoardPos = wakeRowF920(riderObj, 3);
    mpSurfData = &SSXApp->Game->SurfPropCache->SurfData[riderObj->mSurfaceType];
    int x = 0;
    if (kph2cps(20.0f) < acc && kph2cps(20.0f) < mSpeed) {
        x = riderObj->getControlState() != CS_Reset;
    }
    float burstStrength = acc * 0.5f;
    cRider* nisRider = this;
    int y = 0;
    if (nisRider->mIsInNIS != 0 && nisRider->mHiddenNIS == 0) {
        y = nisRider->mNISShowBoardVisualFX != 0;
    }
    if (y) {
        x = kph2cps(1.0f) <= acc;
        burstStrength = acc;
    }
    if (mbSprayOn != 0 && x) {
        t4Vector burstPos = Vec4Add(mBoardPos, Vec4Scale(mGroundNormal, 10.0f));
        recordBurst(&burstPos, &mGroundNormal, mSurfaceType, 1, burstStrength);
    }
    mLastSpeed = mSpeed;
    if (mLOD != cRider::mLOD) {
        selectEmittersForLOD();
    }
    int idx = getAIIndex();
    const tARGB* colourRow = &cRenderStateMan::m_state[idx].m_colour;
    t4Vector groundColour;
    groundColour.x = colourRow->R;
    groundColour.y = colourRow->G;
    groundColour.z = colourRow->B;
    groundColour.w = colourRow->A;
    mColour = groundColour;
    Vec4ScaleOut(mColour, mColour, 2.0f);
    mColour.w = 1.0f;
    if (mEmitters[1].m_enabled) func_002E02B8_F920(this);
    if (mEmitters[3].m_enabled) updateCarveSpray();
    if (mEmitters[0].m_enabled) updateBoardSpray();
    if (mEmitters[4].m_enabled) updateHeadPuff();
    if (mEmitters[5].m_enabled) updateBurst();
    if (mEmitters[7].m_enabled) updateSkidSpray();
    if (mEmitters[9].m_enabled) updateBodyShed();
    if (mEmitters[8].m_enabled) updatePowderTrail();
}
#endif

//100%
INCLUDE_ASM("visualfx/dynamicsprayfx", cDynamicSprayFX_updateCarveSpray);
#ifdef SKIP_ASM
// FAKEMATCH: identical if/else arms `if (self) { m = k; } else { m = k; }` inside the `k < 1.0f` arm of the m clamp
// (the extra branch changes
// cse1's path, so the clamps' 1.0 keeps its own copy instead of being folded into fs0); plain form 99.53%.
// Byte-identical and behaves like the plain form; landed marked under
// the 2026-11-14 ruling (portable, behaviour-preserving steering only); replace it when an honest spelling matches.
extern "C" void cDynamicColourEmitter_update(void* em, void* pos, void* d, void* vel, int alive, float dt);

// Member names cDynamicSprayFX's (ai/riderhandler.h).
struct sWakeFxFE88 {
    char* obj;                  // 0x00
    char pad4[0x24];            // 0x04
    char* mEmitters;            // 0x28
    char* mSprayData;           // 0x2C
    t4Vector mBoardUp;          // 0x30
    char pad40[0x10];           // 0x40
    t4Vector mBoardForward;     // 0x50
    char pad60[0x30];           // 0x60
    t4Vector mColour;           // 0x90
    t4Vector mBoardPos;         // 0xA0
    int mbSprayOn;              // 0xB0
    float mEdgeLean;            // 0xB4
    float mSpeed;               // 0xB8
    float mAbsSpeed;            // 0xBC
    t4Vector mVelocityDir;      // 0xC0
    char* mpSurfData;           // 0xD0
};

struct sWakeVtFE88 {
    short delta;
    short index;
    t4Vector* (*fn)(void*);
};

// PORT: PS2-only VU0 inline asm (vector * scalar).
static inline t4Vector wakeScaleFE88(const t4Vector& v, float s)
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
static inline t4Vector wakeAddFE88(const t4Vector& a, const t4Vector& b)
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

// PORT: PS2-only VU0 inline asm (cross product, w = 0).
static inline t4Vector wakeCrossFE88(const t4Vector& a, const t4Vector& b)
{
#if EE_INLINE_ASM
    t4Vector r;
    __asm__(
        "lqc2      $vf4, %1\n"
        "lqc2      $vf5, %2\n"
        "vopmula.xyz ACC, $vf4, $vf5\n"
        "vopmsub.xyz $vf6, $vf5, $vf4\n"
        "vsub.w    $vf6, $vf6, $vf6\n"
        "sqc2      $vf6, %0\n"
        : "=m"(r)
        : "m"(a), "m"(b)
        : "memory");
    return r;
#else
    t4Vector r;
    r.x = a.y * b.z - b.y * a.z;
    r.y = a.z * b.x - b.z * a.x;
    r.z = a.x * b.y - b.x * a.y;
    r.w = 0.0f;
    return r;
#endif /* EE_INLINE_ASM */
}

// PORT: PS2-only VU0 inline asm (4-component dot product).
static inline float wakeDotFE88(const t4Vector& a, const t4Vector& b)
{
#if EE_INLINE_ASM
    float r;
    int t;
    __asm__(
        "lqc2      $vf3, %2\n"
        "lqc2      $vf5, %3\n"
        "vaddw.x   $vf6, $vf0, $vf0w\n"
        "vmul.xyzw $vf4, $vf3, $vf5\n"
        "vadday.x  ACC, $vf4, $vf4y\n"
        "vmaddaz.x ACC, $vf6, $vf4z\n"
        "vmaddw.x  $vf4, $vf6, $vf4w\n"
        "qmfc2.ni  %1, $vf4\n"
        "mtc1      %1, %0\n"
        : "=f"(r), "=&r"(t)
        : "m"(a), "m"(b));
    return r;
#else
    float r;
    r = a.x * b.x + a.y * b.y + a.z * b.z + a.w * b.w;
    return r;
#endif /* EE_INLINE_ASM */
}

// PORT: g++ minimum operator (<?).
static inline float wakeClampFE88(float v, float lo, float hi)
{
    float r;
    if (v >= lo) {
#if EE_INLINE_ASM
        r = v <? hi;
#else
        r = MinOf(v, hi);
#endif /* EE_INLINE_ASM */
    } else {
        r = lo;
    }
    return r;
}

#if RETAIL_VTABLES
/**
 * Updates spray emitter 3 (+0x28 + 0x630): a side spray thrown off the board edge while carving.
 *
 * Runs only while spraying (+0xB0) and when a random number is below the surface record's chance (+0xD0, +0x6C). The
 * emission point is 15 units ahead of the board (+0xA0 plus +0x30 * 15), scattered by cDynamicSprayFX_scatterEmitPosition. The emit chance
 * combines the rider's lean (|mSlewed[3].cur|), the carve value +0xB4 and how far the board faces across its velocity
 * (rider +0x3B0 against +0xC0), scaled down below a speed of about 555. The velocity mixes the rider velocity,
 * mGroundNormal and the board's side direction with settings set 3 (+0x2C, +0x390..+0x39C), the last two scaled by the
 * speed (+0xBC). Otherwise the emitter is updated with nothing to emit. Steps are 1/60 s
 * (cDynamicColourEmitter_update).
 */
extern "C" void cDynamicSprayFX_updateCarveSpray(sWakeFxFE88* self)
{
    void* em = self->mEmitters + 0x630;
    if (self->mbSprayOn != 0) {
        float lim = *(float*)(self->mpSurfData + 0x6C);
        if (wakeRandE398() < lim) {
        t4Vector pos = wakeAddFE88(self->mBoardPos, wakeScaleFE88(self->mBoardUp, 15.0f));
        cDynamicSprayFX_scatterEmitPosition((cDynamicSprayFX*)self, &pos);
        float k = wakeAbsE398(wakeDotFE88(*(t4Vector*)(self->obj + 0x3B0), self->mVelocityDir)) * 1.5f;
        float faceFactor;
        if (k < 1.0f) {
            if (self) {
                faceFactor = k;
            } else {
                faceFactor = k;
            }
        } else {
            faceFactor = 1.0f;
        }
        float leanFactor = (wakeAbsE398(*(float*)(self->obj + 0x214)) - 0.2f) * 3.0f;
        float carveFactor = (wakeAbsE398(self->mEdgeLean) - -0.2f) * 0.8f + faceFactor;
        float leanChance = wakeClampFE88(leanFactor, 0.0f, 1.0f) * 0.3f;
        float w = leanChance < wakeClampFE88(carveFactor, 0.0f, 1.0f) ? wakeClampFE88(carveFactor, 0.0f, 1.0f) : leanChance;
        float dt = 0.01666666753590107f;
        w *= wakeClampFE88((self->mSpeed * 0.035999998450279236f - 20.0f) * dt, 0.0f, 1.0f);
        int alive = wakeRandE398() < w;
        t4Vector side = wakeCrossFE88(self->mBoardForward, *(t4Vector*)(self->obj + 0x370));
        if (self->mEdgeLean < 0.0f) {
            t4Vector n = wakeScaleFE88(side, -1.0f);
            side = n;
        }
        char* sub = self->obj + 0x6C0;
        sWakeVtFE88* vt = *(sWakeVtFE88**)sub;
        t4Vector* riderVel = vt[2].fn(sub + vt[2].delta);
        t4Vector vel = wakeAddFE88(
            wakeAddFE88(
                wakeAddFE88(wakeScaleFE88(*riderVel, *(float*)(self->mSprayData + 0x390)),
                            wakeScaleFE88(*(t4Vector*)(self->obj + 0x370), *(float*)(self->mSprayData + 0x394))),
                wakeScaleFE88(wakeScaleFE88(*(t4Vector*)(self->obj + 0x370), *(float*)(self->mSprayData + 0x398)),
                              self->mAbsSpeed)),
            wakeScaleFE88(wakeScaleFE88(side, *(float*)(self->mSprayData + 0x39C)), self->mAbsSpeed));
        cDynamicColourEmitter_update(em, &pos, &vel, &self->mColour, alive, dt);
        return;
        }
    }
    cDynamicColourEmitter_update(em, &self->mBoardPos, 0, 0, 0, 0.01666666753590107f);
}
#else
/**
 * Updates spray emitter 3: a side spray thrown off the board edge while carving.
 *
 * Runs only while spraying (mbSprayOn) and when a random number is below the surface's RockSprayChance. The emission
 * point is 15 units along mBoardUp from mBoardPos, scattered by scatterEmitPosition. The emit chance combines the
 * rider's lean (|mSlewed[3].cur|), the carve value mEdgeLean and how far the board faces across its motion (mGroundSide
 * against mVelocityDir), scaled down below a speed of about 555. The velocity mixes the rider's velocity, mGroundNormal
 * and the board's side direction with spray settings 3, the last two scaled by mAbsSpeed. Otherwise the emitter is
 * updated with nothing to emit. Steps are 1/60 s (cDynamicColourEmitter_update).
 */
void cDynamicSprayFX::updateCarveSpray()
{
    cDynamicColourEmitter* em = &mEmitters[3];
    if (mbSprayOn != 0) {
        if (wakeRandE398() < mpSurfData->RockSprayChance) {
            t4Vector pos = wakeAddFE88(mBoardPos, wakeScaleFE88(mBoardUp, 15.0f));
            scatterEmitPosition(&pos);
            float k = wakeAbsE398(wakeDotFE88(mGroundSide, mVelocityDir)) * 1.5f;
            float faceFactor = k < 1.0f ? k : 1.0f;
            float leanFactor = (wakeAbsE398(mSlewed[3].cur) - 0.2f) * 3.0f;
            float carveFactor = (wakeAbsE398(mEdgeLean) - -0.2f) * 0.8f + faceFactor;
            float leanChance = wakeClampFE88(leanFactor, 0.0f, 1.0f) * 0.3f;
            float carveChance = wakeClampFE88(carveFactor, 0.0f, 1.0f);
            float w = leanChance < carveChance ? carveChance : leanChance;
            float dt = 0.01666666753590107f;
            w *= wakeClampFE88((mSpeed * 0.035999998450279236f - 20.0f) * dt, 0.0f, 1.0f);
            int alive = wakeRandE398() < w;
            t4Vector side = wakeCrossFE88(mBoardForward, mGroundNormal);
            if (mEdgeLean < 0.0f) {
                t4Vector n = wakeScaleFE88(side, -1.0f);
                side = n;
            }
            cBeing& being = *this;
            t4Vector* riderVel = being.getVelocity();
            const sSprayParams& carve = mSprayData[3];
            t4Vector vel = wakeAddFE88(
                wakeAddFE88(
                    wakeAddFE88(wakeScaleFE88(*riderVel, carve.velocityScale),
                                wakeScaleFE88(mGroundNormal, carve.normalScale)),
                    wakeScaleFE88(wakeScaleFE88(mGroundNormal, carve.normalSpeedScale), mAbsSpeed)),
                wakeScaleFE88(wakeScaleFE88(side, carve.sideSpeedScale), mAbsSpeed));
            cDynamicColourEmitter_update(em, &pos, &vel, &mColour, alive, dt);
            return;
        }
    }
    cDynamicColourEmitter_update(em, &mBoardPos, 0, 0, 0, 0.01666666753590107f);
}
#endif /* RETAIL_VTABLES */
#endif

INCLUDE_ASM("visualfx/dynamicsprayfx", func_002E02B8);

//100%
INCLUDE_ASM("visualfx/dynamicsprayfx", cDynamicSprayFX_updateBoardSpray);
#ifdef SKIP_ASM
static inline float wakeLimit0EE8()
{
    return kph2cps(8.0f);
}

/**
 * Updates spray emitter 0 (+0x28): a spray from the board while moving fast on a spraying surface.
 *
 * Emits when spraying (+0xB0), the speed (+0xBC) is above 222.2, the surface record (+0xD0) flag +0x58 is set and the
 * word at the rider's +0x88C object + 0xA0 is clear. The emission point is 15 units ahead of the board (+0xA0 plus
 * +0x30 * 15), scattered by cDynamicSprayFX_scatterEmitPosition; the velocity mixes the rider velocity and mGroundNormal with settings set 0
 * (+0x2C, +0xD8..+0xE0), the last scaled by the speed. Otherwise the emitter is updated with nothing to emit.
 */
void cDynamicSprayFX::updateBoardSpray()
{
    int flag = mAttachedEmitterFX->mDisableSnowTrailSpray;
    cDynamicColourEmitter* em = mEmitters;
    if (mbSprayOn != 0 && wakeLimit0EE8() < mAbsSpeed && mpSurfData->ParticleSnowTrailActive != 0 &&
        flag == 0) {
        t4Vector pos = Vec4Add(mBoardPos, Vec4Scale(mBoardUp, 15.0f));
        scatterEmitPosition(&pos);
        cBeing& being = *this;
        t4Vector* riderVel = being.getVelocity();
        t4Vector vel = Vec4Add(
            Vec4Add(Vec4Scale(*riderVel, mSprayData[0].velocityScale),
                    Vec4Scale(mGroundNormal, mSprayData[0].normalScale)),
            Vec4Scale(Vec4Scale(mGroundNormal, mSprayData[0].normalSpeedScale), mAbsSpeed));
        em->update(&pos, &vel, &mColour, 1, 1.0f / 60.0f);
    } else {
        em->update(&mBoardPos, 0, 0, 0, 1.0f / 60.0f);
    }
}
#endif

//100%
INCLUDE_ASM("visualfx/dynamicsprayfx", cDynamicSprayFX_initHeadPuff);
#ifdef SKIP_ASM
// PORT: the seed is reinterpreted as a float in [1,2) through memory (type pun).
static inline float wakeRand10B8()
{
    D_004A3AFC = ((D_004A3AFC * 0x18FCD + 0xE9507C) & 0x7FFFFF) | 0x3F800000;
    return *(float*)&D_004A3AFC - 1.0f;
}

/**
 * Initialises the head-puff timing: blink on (+0x18 = 1), timer (+0x20) 0 and the period (+0x24) 0.4 to 0.5 s at
 * random.
 *
 * Nothing in the retail code references it; cDynamicSprayFX_updateHeadPuff runs the puffs from these fields.
 */
void cDynamicSprayFX::initHeadPuff()
{
    mHeadPuffBlink = 1;
    mHeadPuffTimer = 0.0f;
    mHeadPuffPeriod = wakeRand10B8() * 0.099999994f + 0.4f;
}
#endif

//100%
INCLUDE_ASM("visualfx/dynamicsprayfx", cDynamicSprayFX_updateHeadPuff);
#ifdef SKIP_ASM
struct sVec1120 {
    float x, y, z, w;
    sVec1120() {}
    sVec1120(float ax, float ay, float az, float aw) : x(ax), y(ay), z(az), w(aw) {}
    sVec1120(const t4Vector& v) : x(v.x), y(v.y), z(v.z), w(v.w) {}
} __attribute__((aligned(16)));


struct sMat1120 {
    t4Vector v[4];
    sMat1120(const sMat1120& o)
    {
        Mat4CopyVolatile(this, &o);
    }
} __attribute__((aligned(16)));



struct sWakeVtV1120 {
    short delta;
    short index;
    sVec1120* (*fn)(void*);
};

// PORT: PS2-only VU0 inline asm (4x4 matrix * vector).
static inline sVec1120 wakeMulMat1120(const sMat1120* m, const sVec1120& v)
{
#if EE_INLINE_ASM
    sVec1120 r;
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
        : "r"(m), "m"(v)
        : "memory");
    return r;
#else
    sVec1120 r;
    r.x = m->v[0].x * v.x + m->v[1].x * v.y + m->v[2].x * v.z + m->v[3].x * v.w;
    r.y = m->v[0].y * v.x + m->v[1].y * v.y + m->v[2].y * v.z + m->v[3].y * v.w;
    r.z = m->v[0].z * v.x + m->v[1].z * v.y + m->v[2].z * v.z + m->v[3].z * v.w;
    r.w = m->v[0].w * v.x + m->v[1].w * v.y + m->v[2].w * v.z + m->v[3].w * v.w;
    return r;
#endif /* EE_INLINE_ASM */
}

// PORT: PS2-only VU0 inline asm (vector * scalar).
static inline sVec1120 wakeScale1120(const sVec1120& v, float s)
{
#if EE_INLINE_ASM
    sVec1120 r;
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
    sVec1120 r;
    r.x = v.x * s;
    r.y = v.y * s;
    r.z = v.z * s;
    r.w = v.w * s;
    return r;
#endif /* EE_INLINE_ASM */
}

// PORT: PS2-only VU0 inline asm (a + b).
static inline sVec1120 wakeAdd1120(const sVec1120& a, const sVec1120& b)
{
#if EE_INLINE_ASM
    sVec1120 r;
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
    sVec1120 r;
    r.x = a.x + b.x;
    r.y = a.y + b.y;
    r.z = a.z + b.z;
    r.w = a.w + b.w;
    return r;
#endif /* EE_INLINE_ASM */
}

// PORT: PS2-only VU0 inline asm (a += b).
static inline void wakeAddEq1120(sVec1120& a, const sVec1120& b)
{
#if EE_INLINE_ASM
    __asm__(
        ".set push\n"
        ".set noreorder\n"
        "lqc2      $vf3, %0\n"
        "lqc2      $vf4, %1\n"
        "vadd.xyzw $vf5, $vf3, $vf4\n"
        "sqc2      $vf5, %0\n"
        ".set pop\n"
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

static inline float wakeClamp1120(float v, float lo, float hi)
{
    float r;
    if (v >= lo) {
        r = MinOf(v, hi);
    } else {
        r = lo;
    }
    return r;
}

/**
 * Updates spray emitter 4 (+0x28 + 0x840): blinking puffs in front of the rider's head.
 *
 * The emission point is (-3, 0, 4) in the head bone's frame (mBoneHead). Above a speed (+0xBC) of 1111.1 it emits
 * nothing and clears the rate (+0x14). Otherwise the glow (+0x1C) jumps to 1 in animation category 30 (layer 2,
 * cRiderAnimBase_getCurrentAnimCategory) and decays by 0.1 a second otherwise; the blink flag (+0x18) toggles every
 * period (+0x24: 0.4 s on, 0.4 to 1.0 s off by the glow). The alpha is (glow + 0.5) * (1 - (value + 5) * 0.04), clamped
 * to 0..2, where value is cRenderStateMan_Temperature for the rider (kRiderVt_getAIIndex), so the puffs fade out as that value rises
 * to 20. While blinking on with alpha above 0.02 the rate grows by 18 to 24 a second and each whole unit emits one
 * white puff with settings set 4 (+0x2C, +0x478..+0x480) plus 150 units along the head's z axis.
 */
void cDynamicSprayFX::updateHeadPuff()
{
    cDynamicColourEmitter* em = &mEmitters[4];
    cRider* obj = this;
    int k = obj->mBoneHead;
    sMat1120* mats = (sMat1120*)obj->mAnimModel->SkelMatrices;
    sMat1120 mat = mats[k];
    float back = -3.0f;
    float up = 4.0f;
    float one = 1.0f;
    sVec1120 pos = wakeMulMat1120(&mat, sVec1120(back, 0.0f, up, one));
    if (kph2cps(40.0f) < mAbsSpeed) {
        mHeadPuffAccum = 0.0f;
        em->update((t4Vector*)&pos, 0, 0, 0, 1.0f / 60.0f);
        return;
    } else {
        float target = 0.0f;
        if (mRiderAnim->getCurrentAnimCategory(2) == kANCAT_WRecover) {
            target = 1.0f;
        }
        if (mHeadPuffGlow <= target) {
            mHeadPuffGlow = target;
        } else {
            mHeadPuffGlow -= 0.0016666668f;
        }
        mHeadPuffTimer += 1.0f / 60.0f;
        if (mHeadPuffPeriod <= mHeadPuffTimer) {
            mHeadPuffTimer = 0.0f;
            mHeadPuffBlink ^= 1;
            if (mHeadPuffBlink != 0) {
                mHeadPuffPeriod = 0.4f;
            } else {
                mHeadPuffPeriod = (1.0f - mHeadPuffGlow) * 0.6f + 0.4f;
            }
        }
        cBeing& being = *this;
        float stateValue = cRenderStateMan::Temperature(being.getAIIndex());
        float zero = 0.0f;
        float one2 = 1.0f;
        float puffAlpha =
            wakeClamp1120((mHeadPuffGlow + 0.5f) * (one2 - (stateValue + 5.0f) * 0.04f), zero, 2.0f);
        sVec1120 col(one2, one2, one2, puffAlpha);
        sVec1120* pcol = &col;
        if (mHeadPuffBlink == 0 || !(0.02f < puffAlpha)) {
            goto off;
        }
        {
            float dt = 1.0f / 60.0f;
            mHeadPuffAccum += ((wakeRandE398()) * 6.0f + 18.0f) * dt;
            if (1.0f < mHeadPuffAccum) {
                mHeadPuffAccum -= 1.0f;
                mat.v[3] = t4vect_Origin;
#if RETAIL_VTABLES
                char* sub2 = (char*)&VPTR_AT(static_cast<cRider*>(this), sizeof(cRiderState));
                sWakeVtV1120* vv = *(sWakeVtV1120**)sub2;
                sVec1120* riderVel = vv[2].fn(sub2 + vv[2].delta);
#else
                sVec1120 riderVelocity(*being.getVelocity());
                sVec1120* riderVel = &riderVelocity;
#endif /* RETAIL_VTABLES */
                sVec1120 vel = wakeAdd1120(
                    wakeAdd1120(wakeScale1120(*riderVel, mSprayData[4].velocityScale),
                                wakeScale1120(*(sVec1120*)&mGroundNormal, mSprayData[4].normalScale)),
                    wakeScale1120(wakeScale1120(*(sVec1120*)&mGroundNormal, mSprayData[4].normalSpeedScale),
                                  mAbsSpeed));
                wakeAddEq1120(vel, wakeMulMat1120(&mat, sVec1120(zero, zero, 150.0f, one2)));
                em->update((t4Vector*)&pos, (t4Vector*)&vel, (t4Vector*)pcol, 1, dt);
                return;
            }
        }
    }
    em->update((t4Vector*)&pos, 0, 0, 0, 1.0f / 60.0f);
    return;
off:
    mHeadPuffAccum = 0.0f;
    em->update((t4Vector*)&pos, 0, 0, 0, 1.0f / 60.0f);
}
#endif

//100%
INCLUDE_ASM("visualfx/dynamicsprayfx", cDynamicSprayFX_updateBurst);
#ifdef SKIP_ASM
static inline float wakeClamp1598(float v, float lo, float hi)
{
    float r;
    if (v >= lo) {
        r = MinOf(v, hi);
    } else {
        r = lo;
    }
    return r;
}

static inline float wakeMin1598(float a, float b)
{
    return a <= b ? a : b;
}

static inline t4Vector* wakeVel1598(cDynamicSprayFX* spray)
{
    cBeing& being = *spray;
    return being.getVelocity();
}

/**
 * Updates spray emitters 5 and 6 (+0x28 + 0xA50, + 0xC60): the burst thrown up by a sharp slow-down.
 *
 * Runs while the burst strength (+0xE0) is above 27.8 and the surface record (+0xD0) flag +0x60 is set; otherwise both
 * emitters stop and the strength is cleared. Emitter 6 is used, or emitter 5 when the surface flag +0x64 is set and the
 * strength is above 277.8; with emitter 5 and no NIS (mIsInNIS) the burst point +0xF0 is updated by ReportImpact. The
 * point is moved along the burst direction (+0x100) by 20 (emitter 6) or 45 and scattered by up to 25 (60 for a player
 * on a +0x64 surface) in x and y. The level +0x4 grows with strength / 3333 (to 2 in motion state 2, 1.5 with +0x114
 * clear, else 1), the alpha +0x120 eases toward 1 (0.5 with +0x114 set), and the velocity is the rider velocity minus
 * 0.75 of its mGroundNormal part, times 0.4 (0.3 with +0x114 set). Below 83.3 the strength drops to 0, otherwise it is
 * multiplied by the surface's +0x68 (times 0.4 for a non-player).
 */
void cDynamicSprayFX::updateBurst()
{
    tSurfData* cfg = mpSurfData;
    if (kph2cps(1.0f) < mBurstStrength && cfg->ImpactActive != 0) {
        int emitterIdx = cDynamicSprayFX::kEmitter_SmallBurst;
        int otherIdx = cDynamicSprayFX::kEmitter_BigBurst;
        if (cfg->ImpactLarge != 0 && kph2cps(10.0f) < mBurstStrength) {
            emitterIdx = cDynamicSprayFX::kEmitter_BigBurst;
            otherIdx = cDynamicSprayFX::kEmitter_SmallBurst;
        }
        if (emitterIdx == cDynamicSprayFX::kEmitter_BigBurst && mIsInNIS == 0) {
            ReportImpact(&mBurstPos, mBurstStrength);
        }
        t4Vector pos = mBurstPos;
        float k = 1.0f;
        if (emitterIdx == cDynamicSprayFX::kEmitter_SmallBurst) {
            k = 0.5f;
            Vec4AddInPlaceSplit(pos, Vec4Scale(mBurstDir, 20.0f));
        } else {
            Vec4AddInPlaceSplit(pos, Vec4Scale(mBurstDir, 45.0f));
        }
        float lim = kph2cps(120.0f);
        float strengthFrac = wakeClamp1598(mBurstStrength / lim, 0.0f, 1.0f);
        float level = mShedAmount;
        if (level < 1.0f || emitterIdx == cDynamicSprayFX::kEmitter_BigBurst) {
            if (mMotionState == MS_Wipeout) {
                if (level < 2.0f) {
                    float n = level + (strengthFrac + strengthFrac) * k;
                    mShedAmount = wakeMin1598(n, 2.0f);
                }
            } else if (mbBurstIsSlowdown == 0) {
                if (level < 1.5f) {
                    mShedAmount = MinOf(level + strengthFrac * (k * 1.5f), 2.0f);
                }
            } else {
                if (level < 1.0f) {
                    mShedAmount = MinOf(level + strengthFrac * k, 2.0f);
                }
            }
        }
        float j = 25.0f;
        if (cfg->ImpactLarge != 0 && mIsPlayer != 0) {
            j = 60.0f;
        }
        float lo = -j;
        {
            t4Vector jitter;
            jitter.z = 0.0f;
            jitter.w = 0.0f;
            jitter.x = lo + (j - lo) * wakeRandE398();
            jitter.y = lo + (j - lo) * wakeRandE398();
            Vec4AddInPlaceSplit(pos, jitter);
        }
        t4Vector* va = wakeVel1598(this);
        t4Vector* vb = wakeVel1598(this);
        t4Vector* up = &mGroundNormal;
        t4Vector flatVel = Vec4Sub(*va, Vec4Scale(*up, Vec4Dot(*vb, *up) * 0.75f));
        float velScale = 0.3f;
        if (mbBurstIsSlowdown == 0) velScale = 0.4f;
        t4Vector vel = Vec4Scale(flatVel, velScale);
        float al = 0.5f;
        if (mbBurstIsSlowdown == 0) al = 1.0f;
        if (mBurstAlpha < al) {
            mBurstAlpha = al;
        } else {
            mBurstAlpha = mBurstAlpha * 0.8f + al * 0.19999999f;
        }
        t4Vector col = mColour;
        col.w = mBurstAlpha;
        mEmitters[emitterIdx].update(&pos, &vel, &col, 1, 1.0f / 60.0f);
        mEmitters[otherIdx].update(&mBurstPos, 0, 0, 0, 1.0f / 60.0f);
        if (mBurstStrength < kph2cps(3.0f)) {
            mBurstStrength = 0.0f;
        } else {
            float decay = cfg->ImpactMultiplier;
            if (mIsPlayer == 0) {
                decay *= 0.4f;
            }
            mBurstStrength = mBurstStrength * decay;
        }
    } else {
        mEmitters[6].update(&mBoardPos, 0, 0, 0, 1.0f / 60.0f);
        mEmitters[5].update(&mBoardPos, 0, 0, 0, 1.0f / 60.0f);
        mBurstStrength = 0.0f;
    }
}
#endif

//100%
INCLUDE_ASM("visualfx/dynamicsprayfx", cDynamicSprayFX_updateSkidSpray);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
#include "bx/math3d.h"

// ---- Shared declarations: one type per real thing, used by the functions below ----



// PORT: the seed is reinterpreted as a float in [1,2) through memory (type pun).
static inline float wakeRand()
{
    D_004A3AFC = ((D_004A3AFC * 0x18FCD + 0xE9507C) & 0x7FFFFF) | 0x3F800000;
    return *(float*)&D_004A3AFC - 1.0f;
}


static inline float wakeRamp1A80(float lo, float range, float v)
{
    return (v - lo) / range;
}

static inline t4Vector* wakeVel1A80(cDynamicSprayFX* spray)
{
    cBeing& being = *spray;
    return being.getVelocity();
}

/**
 * Updates spray emitter 7 (+0x28 + 0xE70): snow kicked up when the board faces across its motion at speed.
 *
 * The threshold is (|mSlewed[0].cur| + the facing factor - 0.1) * ramp(speed 416.7..1250) squared, where the facing
 * factor is twice |rider +0x3B0 . +0xC0| capped at 1. Emits when spraying (+0xB0), a random value in 0..0.4 is below
 * it, the surface record flag +0x50 is set and the lean side (+0x12C) is near 0. The point is lifted along
 * mGroundNormal by the surface's +0x54 times a random 0.5..1.5 and pulled back along mVelocity; the velocity mixes the
 * rider velocity and mGroundNormal with settings set 7 (+0x2C, +0x730..+0x738) plus 0.3 of (the board's forward axis
 * times -speed + mVelocity).
 */
void cDynamicSprayFX::updateSkidSpray()
{
    float facing = AbsF(Vec4Dot(mGroundSide, mVelocityDir));
    facing = facing + facing;
    cDynamicColourEmitter* em = &mEmitters[7];
    float k = 1.0f;
    if (facing <= 1.0f)
        k = facing;
    float ak = AbsF(k);
    float speedRamp = wakeRamp1A80(kph2cps(15.0f), 1250.0f, mSpeed);
    float leanSum = AbsF(mSlewed[0].cur) + ak - 0.1f;
    float rampSq = 1.0f;
    if (speedRamp < 1.0f)
        rampSq = speedRamp;
    rampSq *= rampSq;
    float thr = leanSum * rampSq;
    float roll = wakeRand() * 0.4f;
    if (mbSprayOn != 0 && roll <= thr && mpSurfData->CloudySprayActive != 0 &&
        AbsF(mLeanSide) < 0.2f) {
        t4Vector pos = mBoardPos;
        float spd = mpSurfData->CloudySprayMaxHeight;
        float lift = wakeRand() + 0.5f;
        Vec4AddInPlaceSplit(pos, Vec4Sub(Vec4Scale(mGroundNormal, lift * spd),
                             Vec4Scale(Vec4Scale(Vec4Scale(mVelocity, 3.0f),
                                                 1.0f / 60.0f), lift)));
        t4Vector side = Vec3Cross(mBoardForward, mGroundNormal);
        if (mEdgeLean < 0.0f)
            side = Vec4Scale(side, -1.0f);
        t4Vector n = IsRidingFakie != 0 ? Vec4Scale(mBoardForward, -1.0f) : mBoardForward;
        t4Vector boardBack = Vec4Scale(Vec4Scale(n, -1.0f), mSpeed);
        t4Vector negVel = Vec4Scale(mVelocity, -1.0f);
        t4Vector w = Vec4Scale(Vec4Sub(boardBack, negVel), 0.3f);
        t4Vector* riderVel = wakeVel1A80(this);
        t4Vector vel = Vec4Add(
            Vec4Add(Vec4Add(Vec4Add(Vec4Scale(*riderVel, mSprayData[7].velocityScale),
                                    Vec4Scale(Vec4Scale(side, mSpeed), 0.0f)),
                            Vec4Scale(mGroundNormal, mSprayData[7].normalScale)),
                    Vec4Scale(Vec4Scale(mGroundNormal, mSprayData[7].normalSpeedScale), mAbsSpeed)),
            w);
        em->update(&pos, &vel, &mColour, 1, 1.0f / 60.0f);
    } else {
        em->update(&mBoardPos, 0, 0, 0, 1.0f / 60.0f);
    }
}
#endif

//100%
INCLUDE_ASM("visualfx/dynamicsprayfx", cDynamicSprayFX_updatePowderTrail);
#ifdef SKIP_ASM
static inline float wakeClamp1F70(float v, float lo, float hi)
{
    float r;
    if (v >= lo) {
        r = MinOf(v, hi);
    } else {
        r = lo;
    }
    return r;
}

static inline float wakeLimit1F70()
{
    return kph2cps(10.0f);
}

static inline t4Vector* wakeVel1F70(cDynamicSprayFX* spray)
{
    cBeing& being = *spray;
    return being.getVelocity();
}

/**
 * Updates spray emitter 8 (+0x28 + 0x1080): a steady powder trail whose level follows the surface.
 *
 * While spraying (+0xB0) with a surface record level (+0xD0, +0x5C) of at least 0.01 the level +0x10 rises by 0.01 a
 * frame up to that value and nothing is emitted that frame; otherwise it falls by 1/60. It drops to 0 when the speed
 * (+0xBC) is below 277.8 or, not spraying, the velocity's z is below -3333.3. With a positive level it emits at the
 * board (+0xA0, scattered by cDynamicSprayFX_scatterEmitPosition) with alpha level * 1.25 (faded as the rider falls), velocity from the rider
 * velocity and +0x30 with settings set 8 (+0x2C, +0x818..+0x820).
 */
void cDynamicSprayFX::updatePowderTrail()
{
    int done = 0;
    cDynamicColourEmitter* em = &mEmitters[8];
    if (mbSprayOn == 0 || mpSurfData->SnowBuildupAmount < 0.01f) {
        mPowderLevel = MaxOf(mPowderLevel - (1.0f / 60.0f), 0.0f);
    } else {
        done = 1;
        mPowderLevel = MinOf(mPowderLevel + 0.010000001f, mpSurfData->SnowBuildupAmount);
    }
    if ((mbSprayOn == 0 && wakeVel1F70(this)->z < -kph2cps(120.0f)) || mAbsSpeed < wakeLimit1F70()) {
        mPowderLevel = 0.0f;
    }
    t4Vector pos = mBoardPos;
    if (!done && 0.0f < mPowderLevel) {
        float alpha = wakeClamp1F70(mPowderLevel * 1.25f, 0.0f, 1.0f);
        if (wakeVel1F70(this)->z < 0.0f) {
            alpha *= wakeClamp1F70((wakeVel1F70(this)->z + kph2cps(120.0f)) / kph2cps(120.0f), 0.0f, 1.0f);
        }
        t4Vector col = mColour;
        col.w = alpha;
        t4Vector* riderVel = wakeVel1F70(this);
        t4Vector vel = Vec4Add(
            Vec4Add(Vec4Scale(*riderVel, mSprayData[8].velocityScale),
                    Vec4Scale(mBoardUp, mSprayData[8].normalScale)),
            Vec4Scale(Vec4Scale(mBoardUp, mSprayData[8].normalSpeedScale), mAbsSpeed));
        scatterEmitPosition(&pos);
        em->update(&pos, &vel, &col, 1, 1.0f / 60.0f);
    } else {
        em->update(&mBoardPos, 0, 0, 0, 1.0f / 60.0f);
    }
}
#endif

//100%
INCLUDE_ASM("visualfx/dynamicsprayfx", cDynamicSprayFX_updateBodyShed);
#ifdef SKIP_ASM
static inline float wakeClamp2260(float v, float lo, float hi)
{
    if (v >= lo) {
        return MinOf(v, hi);
    }
    return lo;
}

static inline float wakeLimit2260()
{
    return kph2cps(3.0f);
}

/**
 * Updates spray emitter 9 (+0x28 + 0x1290): snow shed from the rider's body bones after a fall.
 *
 * While the level (+0x4) is positive and the speed (+0xB8) above 83.3 it emits one particle a frame at the next of the
 * 30 bones in the table (+0x7C, cursor +0x78), with alpha level * 1.5 and velocity mVelocity times settings set 9's
 * +0x900 (+0x2C), and lowers the level by 1/60 unless in motion state 2 (+0xD4). Otherwise the emitter is updated at
 * the hips bone (mBoneHips) with nothing to emit.
 */
void cDynamicSprayFX::updateBodyShed()
{
    float zero = 0.0f;
    cDynamicColourEmitter* em = &mEmitters[9];
    if (zero < mShedAmount && wakeLimit2260() < mSpeed) {
        float dt;
        float alpha;
        t4Vector col;
        t4Vector pos;
        t4Vector vel;
        t4Vector scaledVel;
        cRider* obj;
        t4Matrix* boneMats;
        int k;
        alpha = wakeClamp2260(mShedAmount * 1.5f, zero, 1.0f);
        col = mColour;
        col.w = alpha;
        dt = 1.0f / 60.0f;
        obj = this;
        k = mBoneIndicies[mShedBone];
        boneMats = obj->mAnimModel->SkelMatrices;
        pos = ((t4Vector*)&((t4Matrix*)((char*)boneMats + (k << 6)))->row[0])[3];
        Vec4ScaleOut(scaledVel, obj->mVelocity, mSprayData[9].velocityScale);
        vel = scaledVel;
        em->update(&pos, &vel, &col, 1, dt);
        mShedBone++;
        if (mShedBone >= 30) {
            mShedBone = 0;
        }
        if (mMotionState != MS_Wipeout) {
            mShedAmount = MaxOf(mShedAmount - dt, zero);
        }
    } else {
        cRider* obj = this;
        int k = obj->mBoneHips;
        t4Matrix* boneMats = obj->mAnimModel->SkelMatrices;
        t4Vector pos = ((t4Vector*)&((t4Matrix*)((char*)boneMats + (k << 6)))->row[0])[3];
        em->update(&pos, 0, 0, 0, 1.0f / 60.0f);
    }
}
#endif

//100%
INCLUDE_ASM("visualfx/dynamicsprayfx", cDynamicSprayFX_recordBurst);
#ifdef SKIP_ASM
static inline int Carving_23E0(cRider* r)
{
    return r->mIsInNIS != 0 && r->mHiddenNIS == 0 && r->mNISShowBoardVisualFX != 0;
}

/**
 * Records a spray burst when it is stronger than the current one and far enough from it.
 *
 * Takes it when |@p speed| exceeds the stored strength (+0xE0) and the point is more than 180 units (100 for a player,
 * +0x124) from the stored point (+0xF0), or the rider is in the NIS state that allows a trail (mIsInNIS set,
 * mHiddenNIS clear, mNISShowBoardVisualFX and mOnGroundNIS set). It then stores the strength (doubled when
 * @p isSlowdown is 0), @p pos (+0xF0), @p dir
 * (+0x100), @p surfaceType (+0x110) and @p isSlowdown (+0x114). cDynamicSprayFX_update reports slow-downs with @p isSlowdown = 1; cRiderHandler_recordSprayBurst (wipeout
 * impacts) passes 0. cDynamicSprayFX_updateBurst plays the burst.
 *
 * @param pos  the burst position
 * @param dir  the burst direction (the surface normal)
 * @param surfaceType  the surface type
 * @param isSlowdown  1 for a slow-down spray, 0 for an impact
 * @param speed  the burst strength
 */
void cDynamicSprayFX::recordBurst(t4Vector* pos, t4Vector* dir, int surfaceType, int isSlowdown, float speed)
{
    float absSpeed = AbsF(speed);
    float distance = AbsF(Vec4Length(Vec4SubNoClobber(mBurstPos, *pos)));
    float maxd = 180.0f;
    if (mIsPlayer != 0)
        maxd = 100.0f;
    if (mBurstStrength < absSpeed) {
        if (maxd < distance || (Carving_23E0(this) && mOnGroundNIS != 0)) {
            if (isSlowdown == 0)
                mBurstStrength = absSpeed + absSpeed;
            else
                mBurstStrength = absSpeed;
            mBurstPos = *pos;
            mBurstDir = *dir;
            mBurstSurface = surfaceType;
            mbBurstIsSlowdown = isSlowdown;
        }
    }
}
#endif

//100%
INCLUDE_ASM("visualfx/dynamicsprayfx", cDynamicSprayFX_render);
#ifdef SKIP_ASM
/**
 * Draws a rider's snow spray: renders each enabled emitter that has live particles, when the rider is on screen.
 *
 * Does nothing unless the rider's mIsOnScreen is set. Of the ten mEmitters it renders those whose m_enabled is
 * set and whose m_enabledCount is positive, with cDynamicColourEmitter_render mode 7.
 * cRiderHandler_renderRiderFX and cAI_render call it on cRiderHandler + 0xB40.
 */
void cDynamicSprayFX::render()
{
    if (mIsOnScreen != 0) {
        int i;
        for (i = 0; i < 10; i++) {
            cDynamicColourEmitter* w = &mEmitters[i];
            if (w->m_enabled != 0 && w->m_enabledCount > 0) {
                w->render(7);
            }
        }
    }
}
#endif

//100%
INCLUDE_ASM("visualfx/dynamicsprayfx", cDynamicSprayFX_selectEmittersForLOD);
#ifdef SKIP_ASM
/**
 * Chooses which spray emitters run for the rider's detail level (mLOD), which it also stores in its own mLOD.
 *
 * Sets m_enabled of each of the ten mEmitters. Level 0: emitters 0, 5 and 6 on, 4 on for a player (mIsPlayer) or in
 * an NIS (mIsInNIS), 1, 2, 3, 7, 8 and 9 on for a player. Level 1: 0, 5 and 6 on, 1, 2, 3, 7 and 8 for a player, 4 and
 * 9 off. Other levels: 5 on, 6 for a player, the rest off. cDynamicSprayFX_reset and cDynamicSprayFX_update (when mLOD
 * changes) call it.
 */
void cDynamicSprayFX::selectEmittersForLOD()
{
    int mode = this->cRider::mLOD;
    mLOD = mode;
    switch (mode) {
    case cRider::kLOD_Near:
        mEmitters[5].m_enabled = 1;
        mEmitters[6].m_enabled = 1;
        mEmitters[0].m_enabled = 1;
        {
            int enabled = 0;
            if (mIsPlayer != 0 || mIsInNIS != 0)
                enabled = 1;
            mEmitters[4].m_enabled = enabled;
        }
        mEmitters[1].m_enabled = mIsPlayer;
        mEmitters[2].m_enabled = mIsPlayer;
        mEmitters[3].m_enabled = mIsPlayer;
        mEmitters[7].m_enabled = mIsPlayer;
        mEmitters[8].m_enabled = mIsPlayer;
        mEmitters[9].m_enabled = mIsPlayer;
        break;
    case cRider::kLOD_Mid:
        mEmitters[5].m_enabled = 1;
        mEmitters[6].m_enabled = 1;
        mEmitters[0].m_enabled = 1;
        mEmitters[1].m_enabled = mIsPlayer;
        mEmitters[2].m_enabled = mIsPlayer;
        mEmitters[3].m_enabled = mIsPlayer;
        mEmitters[7].m_enabled = mIsPlayer;
        mEmitters[8].m_enabled = mIsPlayer;
        mEmitters[4].m_enabled = 0;
        mEmitters[9].m_enabled = 0;
        break;
    default:
        mEmitters[5].m_enabled = 1;
        mEmitters[6].m_enabled = mIsPlayer;
        mEmitters[1].m_enabled = 0;
        mEmitters[0].m_enabled = 0;
        mEmitters[2].m_enabled = 0;
        mEmitters[3].m_enabled = 0;
        mEmitters[7].m_enabled = 0;
        mEmitters[4].m_enabled = 0;
        mEmitters[8].m_enabled = 0;
        mEmitters[9].m_enabled = 0;
        break;
    }
}
#endif

//100%
INCLUDE_ASM("visualfx/dynamicsprayfx", cDynamicSprayFX_tuneBurstEmitters);
#ifdef SKIP_ASM
// A spray setting record starts with its emitter's tParticleData (0xD8 bytes; the 4 velocity scales follow).
static inline tParticleData* sprayParticleData(sSprayParams* params)
{
    return (tParticleData*)params;
}

/**
 * Tunes the burst emitters 5 and 6 for a player or a computer rider and re-initialises them.
 *
 * Stores whether the rider has a view (mViewIndex >= 0) in mIsPlayer. Sets the particle sizes (tParticleData Size,
 * SizeR, SizeFinal) of spray settings 5 and 6 (mSprayData) to 55, 25, 170 and 30, 20, 60 for a player, or 24.75, 5,
 * 76.5 and 19.5, 8, 39 otherwise, then re-initialises emitters 5
 * and 6 (setupEmitter) with their settings and their m_emitter.SeedX0. The cDynamicSprayFX constructor and
 * cDynamicSprayFX_reset call it.
 *
 */
void cDynamicSprayFX::tuneBurstEmitters()
{
    int on = mViewIndex >= 0;
    mIsPlayer = on;
    if (on) {
        sprayParticleData(&mSprayData[kEmitter_BigBurst])->Size = 55.0f;
        sprayParticleData(&mSprayData[kEmitter_BigBurst])->SizeR = 25.0f;
        sprayParticleData(&mSprayData[kEmitter_BigBurst])->SizeFinal = 170.0f;
        sprayParticleData(&mSprayData[kEmitter_SmallBurst])->Size = 30.0f;
        sprayParticleData(&mSprayData[kEmitter_SmallBurst])->SizeR = 20.0f;
        sprayParticleData(&mSprayData[kEmitter_SmallBurst])->SizeFinal = 60.0f;
    } else {
        sprayParticleData(&mSprayData[kEmitter_BigBurst])->Size = 24.75f;
        sprayParticleData(&mSprayData[kEmitter_BigBurst])->SizeR = 5.0f;
        sprayParticleData(&mSprayData[kEmitter_BigBurst])->SizeFinal = 76.5f;
        sprayParticleData(&mSprayData[kEmitter_SmallBurst])->Size = 19.5f;
        sprayParticleData(&mSprayData[kEmitter_SmallBurst])->SizeR = 8.0f;
        sprayParticleData(&mSprayData[kEmitter_SmallBurst])->SizeFinal = 39.0f;
    }
    {
        cDynamicColourEmitter* emitters = mEmitters;
        emitters[kEmitter_BigBurst].setupEmitter(sprayParticleData(&mSprayData[kEmitter_BigBurst]),
                                              emitters[kEmitter_BigBurst].m_emitter.SeedX0);
    }
    {
        cDynamicColourEmitter* emitters = mEmitters;
        emitters[kEmitter_SmallBurst].setupEmitter(sprayParticleData(&mSprayData[kEmitter_SmallBurst]),
                                                emitters[kEmitter_SmallBurst].m_emitter.SeedX0);
    }
}
#endif
