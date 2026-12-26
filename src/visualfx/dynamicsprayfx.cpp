#include "common.h"
#include "pc_hook.h"
#include "ai/ai.h"
#include "ai/rider.h"
#include "ai/rideranim.h"
#include "ai/riderhandler.h"
#include "animation/animmodel.h"
#include "animation/rideranimbase.h"
#include "bx/bxutil.h"
#include "bx/math3d.h"
#include "bx/mathconst.h"
#include "bx/matrixvu.h"
#include "bx/memnew.h"
#include "bx/memory.h"
#include "main/game.h"
#include "main/ssxapp.h"
#include "render/particle.h"
#include "units.h"
#include "util/surfprop.h"
#include "visualfx/attachedemitterfx.h"
#include "visualfx/fxloader.h"
#include "visualfx/fxrand.h"
#include "visualfx/renderstateman.h"
#include "visualfx/splashfx.h"
#include "vu0.h"

// The snow a rider throws up: ten emitters (cDynamicSprayFX::eEmitter), each with its own reason to be on.

#ifdef SKIP_ASM
// An emitter's settings.
struct tSprayData {
    tParticleData particle;         // 0x00
    // How the particles start (names ours): the share of the rider's velocity, how fast away from the ground, that and
    // how fast to the side for each unit of the rider's speed.
    float mVelocityScale;           // 0xD8
    float mNormalScale;             // 0xDC
    float mNormalSpeedScale;        // 0xE0
    float mSideSpeedScale;          // 0xE4
};
CHECK_SIZE(tSprayData, 0xE8);

static const float kTimeStep = 1.0f / 60.0f;

inline t4Vector& cDynamicSprayFX::getRiderVelocity()
{
    cBeing& being = *this;
    return *being.getVelocity();
}
#endif

//100%
INCLUDE_ASM("visualfx/dynamicsprayfx", Clear__11cWakeParams);
#ifdef SKIP_ASM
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
INCLUDE_ASM("visualfx/dynamicsprayfx", scatterEmitPosition__15cDynamicSprayFXP8t4Vector);
#ifdef SKIP_ASM
// Somewhere under the board, or at the end of it that is pressed.
void cDynamicSprayFX::scatterEmitPosition(t4Vector* pos)
{
    float reach = (1.0f - AbsF(mLeanSide)) * 55.0f;
    *pos += mBoardForward * (mLeanSide * 55.0f + FXRand(-reach, reach));
    *pos += mBoardSide * FXRand(-10.0f, 10.0f);
}
#endif

//100%
INCLUDE_ASM("visualfx/dynamicsprayfx", cDynamicSprayFX_cDynamicSprayFX);
#ifdef SKIP_ASM
// Each setting is for one emitter.
inline void cDynamicSprayFX::setColours(int emitter, float startAlpha, float endAlpha, float shade)
{
    mSprayData[emitter].particle.StartColA = startAlpha;
    mSprayData[emitter].particle.StartColR = shade;
    mSprayData[emitter].particle.StartColG = shade;
    mSprayData[emitter].particle.StartColB = shade;
    mSprayData[emitter].particle.EndColA = endAlpha;
    mSprayData[emitter].particle.EndColR = shade;
    mSprayData[emitter].particle.EndColG = shade;
    mSprayData[emitter].particle.EndColB = shade;
    mSprayData[emitter].particle.R0A = 0.0f;
    mSprayData[emitter].particle.R0R = 0.0f;
    mSprayData[emitter].particle.R0G = 0.0f;
    mSprayData[emitter].particle.R0B = 0.0f;
    mSprayData[emitter].particle.R1A = 0.0f;
    mSprayData[emitter].particle.R1R = 0.0f;
    mSprayData[emitter].particle.R1G = 0.0f;
    mSprayData[emitter].particle.R1B = 0.0f;
    mSprayData[emitter].particle.BlendMode = 1;
}

inline void cDynamicSprayFX::setThrow(int emitter, float velocityScale, float normalScale, float normalSpeedScale,
                                      float sideSpeedScale)
{
    mSprayData[emitter].mVelocityScale = velocityScale;
    mSprayData[emitter].mNormalScale = normalScale;
    mSprayData[emitter].mNormalSpeedScale = normalSpeedScale;
    mSprayData[emitter].mSideSpeedScale = sideSpeedScale;
}

cDynamicSprayFX::cDynamicSprayFX()
{
    mPowderLevel = 0.0f;
    mBreathAccum = 0.0f;
    mBreathOut = 0;
    mBreathTimer = 0.0f;
    mBreathPeriod = 0.0f;
    mBurstStrength = 0.0f;
    mBurstSurface = 0;
    unk_008 = 50.0f;
    unk_00C = 1;
    mbReinitEmitters = 1;
    mEmitters = new ("DynamicSprayEmitter", 0, 0) cDynamicColourEmitter[kNumEmitters];
    mSprayData = (tSprayData*)operator new[](sizeof(tSprayData) * kNumEmitters, "DynamicSprayData", 0, 0);

    mSprayData[kEmitter_Board].particle.NumParticles = 2;
    mSprayData[kEmitter_Board].particle.NumBlur = 0;
    mSprayData[kEmitter_Board].particle.Duration = -1.0f;
    mSprayData[kEmitter_Board].particle.Damp = 2.5f;
    mSprayData[kEmitter_Board].particle.Size = 10.0f;
    mSprayData[kEmitter_Board].particle.Life = 0.6f;
    mSprayData[kEmitter_Board].particle.SizeR = 10.0f;
    mSprayData[kEmitter_Board].particle.LifeR = 0.0f;
    mSprayData[kEmitter_Board].particle.BlurStep = 0.0f;
    mSprayData[kEmitter_Board].particle.OffX = 0.0f;
    mSprayData[kEmitter_Board].particle.OffY = 0.0f;
    mSprayData[kEmitter_Board].particle.OffZ = 0.0f;
    mSprayData[kEmitter_Board].particle.R0X = 5.0f;
    mSprayData[kEmitter_Board].particle.R0Y = 5.0f;
    mSprayData[kEmitter_Board].particle.R0Z = 5.0f;
    mSprayData[kEmitter_Board].particle.R1X = 0.0f;
    mSprayData[kEmitter_Board].particle.R1Y = 0.0f;
    mSprayData[kEmitter_Board].particle.R1Z = 0.0f;
    mSprayData[kEmitter_Board].particle.VelX = 0.0f;
    mSprayData[kEmitter_Board].particle.VelY = 0.0f;
    mSprayData[kEmitter_Board].particle.VelZ = 0.0f;
    mSprayData[kEmitter_Board].particle.R0VX = 50.0f;
    mSprayData[kEmitter_Board].particle.R0VY = 0.0f;
    mSprayData[kEmitter_Board].particle.R0VZ = 0.0f;
    mSprayData[kEmitter_Board].particle.R1VX = 0.0f;
    mSprayData[kEmitter_Board].particle.R1VY = 50.0f;
    mSprayData[kEmitter_Board].particle.R1VZ = 0.0f;
    mSprayData[kEmitter_Board].particle.R2VX = 0.0f;
    mSprayData[kEmitter_Board].particle.R2VY = 0.0f;
    mSprayData[kEmitter_Board].particle.R2VZ = 50.0f;
    mSprayData[kEmitter_Board].particle.ForceX = 0.0f;
    mSprayData[kEmitter_Board].particle.ForceY = 0.0f;
    mSprayData[kEmitter_Board].particle.ForceZ = -150.0f;
    setColours(kEmitter_Board, 0.4f, 0.0f, 1.0f);
    mSprayData[kEmitter_Board].particle.SizeFinal = 35.0f;
    mSprayData[kEmitter_Board].particle.TextureId = kEffectTex_Spray;
    mSprayData[kEmitter_Board].particle.NumFlipTextures = 1;
    mSprayData[kEmitter_Board].particle.FlipTextureRate = 20.0f;
    setThrow(kEmitter_Board, 0.4f, 0.0f, 0.0f, 0.0f);

    mSprayData[kEmitter_LargeChunks].particle.NumParticles = 5;
    mSprayData[kEmitter_LargeChunks].particle.NumBlur = 0;
    mSprayData[kEmitter_LargeChunks].particle.Duration = -1.0f;
    mSprayData[kEmitter_LargeChunks].particle.Damp = 1.0f;
    mSprayData[kEmitter_LargeChunks].particle.Size = 8.0f;
    mSprayData[kEmitter_LargeChunks].particle.Life = 1.0f;
    mSprayData[kEmitter_LargeChunks].particle.SizeR = 6.0f;
    mSprayData[kEmitter_LargeChunks].particle.LifeR = 0.0f;
    mSprayData[kEmitter_LargeChunks].particle.BlurStep = 0.0f;
    mSprayData[kEmitter_LargeChunks].particle.OffX = 0.0f;
    mSprayData[kEmitter_LargeChunks].particle.OffY = 0.0f;
    mSprayData[kEmitter_LargeChunks].particle.OffZ = 0.0f;
    mSprayData[kEmitter_LargeChunks].particle.R0X = 0.0f;
    mSprayData[kEmitter_LargeChunks].particle.R0Y = 0.0f;
    mSprayData[kEmitter_LargeChunks].particle.R0Z = 0.0f;
    mSprayData[kEmitter_LargeChunks].particle.R1X = 0.0f;
    mSprayData[kEmitter_LargeChunks].particle.R1Y = 0.0f;
    mSprayData[kEmitter_LargeChunks].particle.R1Z = 0.0f;
    mSprayData[kEmitter_LargeChunks].particle.VelX = 0.0f;
    mSprayData[kEmitter_LargeChunks].particle.VelY = 0.0f;
    mSprayData[kEmitter_LargeChunks].particle.VelZ = 0.0f;
    mSprayData[kEmitter_LargeChunks].particle.R0VX = 200.0f;
    mSprayData[kEmitter_LargeChunks].particle.R0VY = 0.0f;
    mSprayData[kEmitter_LargeChunks].particle.R0VZ = 0.0f;
    mSprayData[kEmitter_LargeChunks].particle.R1VX = 0.0f;
    mSprayData[kEmitter_LargeChunks].particle.R1VY = 200.0f;
    mSprayData[kEmitter_LargeChunks].particle.R1VZ = 0.0f;
    mSprayData[kEmitter_LargeChunks].particle.R2VX = 0.0f;
    mSprayData[kEmitter_LargeChunks].particle.R2VY = 0.0f;
    mSprayData[kEmitter_LargeChunks].particle.R2VZ = 200.0f;
    mSprayData[kEmitter_LargeChunks].particle.ForceX = 0.0f;
    mSprayData[kEmitter_LargeChunks].particle.ForceY = 0.0f;
    mSprayData[kEmitter_LargeChunks].particle.ForceZ = -3000.0f;
    setColours(kEmitter_LargeChunks, 1.0f, 1.0f, 1.0f);
    mSprayData[kEmitter_LargeChunks].particle.SizeFinal = 0.0f;
    mSprayData[kEmitter_LargeChunks].particle.TextureId = kEffectTex_Tumble;
    mSprayData[kEmitter_LargeChunks].particle.NumFlipTextures = 8;
    mSprayData[kEmitter_LargeChunks].particle.FlipTextureRate = 30.0f;
    setThrow(kEmitter_LargeChunks, 0.4f, 1000.0f, 0.02f, 0.15f);

    mSprayData[kEmitter_SmallChunks].particle.NumParticles = 6;
    mSprayData[kEmitter_SmallChunks].particle.NumBlur = 0;
    mSprayData[kEmitter_SmallChunks].particle.Duration = -1.0f;
    mSprayData[kEmitter_SmallChunks].particle.Damp = 1.0f;
    mSprayData[kEmitter_SmallChunks].particle.Size = 2.5f;
    mSprayData[kEmitter_SmallChunks].particle.Life = 1.0f;
    mSprayData[kEmitter_SmallChunks].particle.SizeR = 1.2f;
    mSprayData[kEmitter_SmallChunks].particle.LifeR = 0.0f;
    mSprayData[kEmitter_SmallChunks].particle.BlurStep = 0.0f;
    mSprayData[kEmitter_SmallChunks].particle.OffX = 0.0f;
    mSprayData[kEmitter_SmallChunks].particle.OffY = 0.0f;
    mSprayData[kEmitter_SmallChunks].particle.OffZ = 0.0f;
    mSprayData[kEmitter_SmallChunks].particle.R0X = 0.0f;
    mSprayData[kEmitter_SmallChunks].particle.R0Y = 0.0f;
    mSprayData[kEmitter_SmallChunks].particle.R0Z = 0.0f;
    mSprayData[kEmitter_SmallChunks].particle.R1X = 0.0f;
    mSprayData[kEmitter_SmallChunks].particle.R1Y = 0.0f;
    mSprayData[kEmitter_SmallChunks].particle.R1Z = 0.0f;
    mSprayData[kEmitter_SmallChunks].particle.VelX = 0.0f;
    mSprayData[kEmitter_SmallChunks].particle.VelY = 0.0f;
    mSprayData[kEmitter_SmallChunks].particle.VelZ = 0.0f;
    mSprayData[kEmitter_SmallChunks].particle.R0VX = 200.0f;
    mSprayData[kEmitter_SmallChunks].particle.R0VY = 0.0f;
    mSprayData[kEmitter_SmallChunks].particle.R0VZ = 0.0f;
    mSprayData[kEmitter_SmallChunks].particle.R1VX = 0.0f;
    mSprayData[kEmitter_SmallChunks].particle.R1VY = 200.0f;
    mSprayData[kEmitter_SmallChunks].particle.R1VZ = 0.0f;
    mSprayData[kEmitter_SmallChunks].particle.R2VX = 0.0f;
    mSprayData[kEmitter_SmallChunks].particle.R2VY = 0.0f;
    mSprayData[kEmitter_SmallChunks].particle.R2VZ = 200.0f;
    mSprayData[kEmitter_SmallChunks].particle.ForceX = 0.0f;
    mSprayData[kEmitter_SmallChunks].particle.ForceY = 0.0f;
    mSprayData[kEmitter_SmallChunks].particle.ForceZ = -3000.0f;
    setColours(kEmitter_SmallChunks, 1.0f, 1.0f, 1.0f);
    mSprayData[kEmitter_SmallChunks].particle.SizeFinal = 2.5f;
    mSprayData[kEmitter_SmallChunks].particle.TextureId = kEffectTex_Tumble;
    mSprayData[kEmitter_SmallChunks].particle.NumFlipTextures = 8;
    mSprayData[kEmitter_SmallChunks].particle.FlipTextureRate = 45.0f;
    setThrow(kEmitter_SmallChunks, 0.4f, 1000.0f, 0.02f, 0.3f);

    mSprayData[kEmitter_Carve].particle.NumParticles = 3;
    mSprayData[kEmitter_Carve].particle.NumBlur = 0;
    mSprayData[kEmitter_Carve].particle.Duration = -1.0f;
    mSprayData[kEmitter_Carve].particle.Damp = 1.0f;
    mSprayData[kEmitter_Carve].particle.Size = 3.5f;
    mSprayData[kEmitter_Carve].particle.Life = 1.0f;
    mSprayData[kEmitter_Carve].particle.SizeR = 1.2f;
    mSprayData[kEmitter_Carve].particle.LifeR = 0.0f;
    mSprayData[kEmitter_Carve].particle.BlurStep = 0.0f;
    mSprayData[kEmitter_Carve].particle.OffX = 0.0f;
    mSprayData[kEmitter_Carve].particle.OffY = 0.0f;
    mSprayData[kEmitter_Carve].particle.OffZ = 0.0f;
    mSprayData[kEmitter_Carve].particle.R0X = 0.0f;
    mSprayData[kEmitter_Carve].particle.R0Y = 0.0f;
    mSprayData[kEmitter_Carve].particle.R0Z = 0.0f;
    mSprayData[kEmitter_Carve].particle.R1X = 0.0f;
    mSprayData[kEmitter_Carve].particle.R1Y = 0.0f;
    mSprayData[kEmitter_Carve].particle.R1Z = 0.0f;
    mSprayData[kEmitter_Carve].particle.VelX = 0.0f;
    mSprayData[kEmitter_Carve].particle.VelY = 0.0f;
    mSprayData[kEmitter_Carve].particle.VelZ = 0.0f;
    mSprayData[kEmitter_Carve].particle.R0VX = 100.0f;
    mSprayData[kEmitter_Carve].particle.R0VY = 0.0f;
    mSprayData[kEmitter_Carve].particle.R0VZ = 0.0f;
    mSprayData[kEmitter_Carve].particle.R1VX = 0.0f;
    mSprayData[kEmitter_Carve].particle.R1VY = 100.0f;
    mSprayData[kEmitter_Carve].particle.R1VZ = 0.0f;
    mSprayData[kEmitter_Carve].particle.R2VX = 0.0f;
    mSprayData[kEmitter_Carve].particle.R2VY = 0.0f;
    mSprayData[kEmitter_Carve].particle.R2VZ = 100.0f;
    mSprayData[kEmitter_Carve].particle.ForceX = 0.0f;
    mSprayData[kEmitter_Carve].particle.ForceY = 0.0f;
    mSprayData[kEmitter_Carve].particle.ForceZ = -2500.0f;
    setColours(kEmitter_Carve, 1.0f, 1.0f, 0.2f);
    mSprayData[kEmitter_Carve].particle.SizeFinal = 0.0f;
    mSprayData[kEmitter_Carve].particle.TextureId = kEffectTex_Tumble;
    mSprayData[kEmitter_Carve].particle.NumFlipTextures = 8;
    mSprayData[kEmitter_Carve].particle.FlipTextureRate = 45.0f;
    setThrow(kEmitter_Carve, 1.0f, 900.0f, 0.12f, 0.25f);

    mSprayData[kEmitter_Breath].particle.NumParticles = 1;
    mSprayData[kEmitter_Breath].particle.NumBlur = 0;
    mSprayData[kEmitter_Breath].particle.Duration = -1.0f;
    mSprayData[kEmitter_Breath].particle.Damp = 1.1f;
    mSprayData[kEmitter_Breath].particle.Size = 5.0f;
    mSprayData[kEmitter_Breath].particle.Life = 0.45f;
    mSprayData[kEmitter_Breath].particle.SizeR = 0.0f;
    mSprayData[kEmitter_Breath].particle.LifeR = 0.0f;
    mSprayData[kEmitter_Breath].particle.BlurStep = 0.0f;
    mSprayData[kEmitter_Breath].particle.OffX = 0.0f;
    mSprayData[kEmitter_Breath].particle.OffY = 0.0f;
    mSprayData[kEmitter_Breath].particle.OffZ = 0.0f;
    mSprayData[kEmitter_Breath].particle.R0X = 0.0f;
    mSprayData[kEmitter_Breath].particle.R0Y = 0.0f;
    mSprayData[kEmitter_Breath].particle.R0Z = 0.0f;
    mSprayData[kEmitter_Breath].particle.R1X = 0.0f;
    mSprayData[kEmitter_Breath].particle.R1Y = 0.0f;
    mSprayData[kEmitter_Breath].particle.R1Z = 0.0f;
    mSprayData[kEmitter_Breath].particle.VelX = 0.0f;
    mSprayData[kEmitter_Breath].particle.VelY = 0.0f;
    mSprayData[kEmitter_Breath].particle.VelZ = 0.0f;
    mSprayData[kEmitter_Breath].particle.R0VX = 40.0f;
    mSprayData[kEmitter_Breath].particle.R0VY = 0.0f;
    mSprayData[kEmitter_Breath].particle.R0VZ = 0.0f;
    mSprayData[kEmitter_Breath].particle.R1VX = 40.0f;
    mSprayData[kEmitter_Breath].particle.R1VY = 0.0f;
    mSprayData[kEmitter_Breath].particle.R1VZ = 0.0f;
    mSprayData[kEmitter_Breath].particle.R2VX = 0.0f;
    mSprayData[kEmitter_Breath].particle.R2VY = 0.0f;
    mSprayData[kEmitter_Breath].particle.R2VZ = 40.0f;
    mSprayData[kEmitter_Breath].particle.ForceX = 0.0f;
    mSprayData[kEmitter_Breath].particle.ForceY = 0.0f;
    mSprayData[kEmitter_Breath].particle.ForceZ = 300.0f;
    setColours(kEmitter_Breath, 0.08f, 0.0f, 1.0f);
    mSprayData[kEmitter_Breath].particle.SizeFinal = 32.0f;
    mSprayData[kEmitter_Breath].particle.TextureId = kEffectTex_Breath;
    mSprayData[kEmitter_Breath].particle.NumFlipTextures = 1;
    mSprayData[kEmitter_Breath].particle.FlipTextureRate = 20.0f;
    setThrow(kEmitter_Breath, 1.0f, 0.0f, 0.0f, 0.0f);

    mSprayData[kEmitter_BigBurst].particle.NumParticles = 2;
    mSprayData[kEmitter_BigBurst].particle.NumBlur = 0;
    mSprayData[kEmitter_BigBurst].particle.Duration = -1.0f;
    mSprayData[kEmitter_BigBurst].particle.Damp = 4.0f;
    mSprayData[kEmitter_BigBurst].particle.Size = 55.0f;
    mSprayData[kEmitter_BigBurst].particle.Life = 1.0f;
    mSprayData[kEmitter_BigBurst].particle.SizeR = 25.0f;
    mSprayData[kEmitter_BigBurst].particle.LifeR = 0.0f;
    mSprayData[kEmitter_BigBurst].particle.BlurStep = 0.0f;
    mSprayData[kEmitter_BigBurst].particle.OffX = 0.0f;
    mSprayData[kEmitter_BigBurst].particle.OffY = 0.0f;
    mSprayData[kEmitter_BigBurst].particle.OffZ = 0.0f;
    mSprayData[kEmitter_BigBurst].particle.R0X = 60.0f;
    mSprayData[kEmitter_BigBurst].particle.R0Y = 60.0f;
    mSprayData[kEmitter_BigBurst].particle.R0Z = 10.0f;
    mSprayData[kEmitter_BigBurst].particle.R1X = 0.0f;
    mSprayData[kEmitter_BigBurst].particle.R1Y = 0.0f;
    mSprayData[kEmitter_BigBurst].particle.R1Z = 0.0f;
    mSprayData[kEmitter_BigBurst].particle.VelX = 0.0f;
    mSprayData[kEmitter_BigBurst].particle.VelY = 0.0f;
    mSprayData[kEmitter_BigBurst].particle.VelZ = 400.0f;
    mSprayData[kEmitter_BigBurst].particle.R0VX = 500.0f;
    mSprayData[kEmitter_BigBurst].particle.R0VY = 0.0f;
    mSprayData[kEmitter_BigBurst].particle.R0VZ = 0.0f;
    mSprayData[kEmitter_BigBurst].particle.R1VX = 0.0f;
    mSprayData[kEmitter_BigBurst].particle.R1VY = 500.0f;
    mSprayData[kEmitter_BigBurst].particle.R1VZ = 0.0f;
    mSprayData[kEmitter_BigBurst].particle.R2VX = 0.0f;
    mSprayData[kEmitter_BigBurst].particle.R2VY = 0.0f;
    mSprayData[kEmitter_BigBurst].particle.R2VZ = 200.0f;
    mSprayData[kEmitter_BigBurst].particle.ForceX = 0.0f;
    mSprayData[kEmitter_BigBurst].particle.ForceY = 0.0f;
    mSprayData[kEmitter_BigBurst].particle.ForceZ = -1800.0f;
    setColours(kEmitter_BigBurst, 0.6f, 0.0f, 1.0f);
    mSprayData[kEmitter_BigBurst].particle.SizeFinal = 170.0f;
    mSprayData[kEmitter_BigBurst].particle.TextureId = kEffectTex_Impact;
    mSprayData[kEmitter_BigBurst].particle.NumFlipTextures = 1;
    mSprayData[kEmitter_BigBurst].particle.FlipTextureRate = 20.0f;
    setThrow(kEmitter_BigBurst, 0.0f, 0.0f, 0.0f, 0.0f);

    mSprayData[kEmitter_SmallBurst].particle.NumParticles = 1;
    mSprayData[kEmitter_SmallBurst].particle.NumBlur = 0;
    mSprayData[kEmitter_SmallBurst].particle.Duration = -1.0f;
    mSprayData[kEmitter_SmallBurst].particle.Damp = 4.0f;
    mSprayData[kEmitter_SmallBurst].particle.Size = 30.0f;
    mSprayData[kEmitter_SmallBurst].particle.Life = 1.0f;
    mSprayData[kEmitter_SmallBurst].particle.SizeR = 20.0f;
    mSprayData[kEmitter_SmallBurst].particle.LifeR = 0.0f;
    mSprayData[kEmitter_SmallBurst].particle.BlurStep = 0.0f;
    mSprayData[kEmitter_SmallBurst].particle.OffX = 0.0f;
    mSprayData[kEmitter_SmallBurst].particle.OffY = 0.0f;
    mSprayData[kEmitter_SmallBurst].particle.OffZ = 0.0f;
    mSprayData[kEmitter_SmallBurst].particle.R0X = 10.0f;
    mSprayData[kEmitter_SmallBurst].particle.R0Y = 10.0f;
    mSprayData[kEmitter_SmallBurst].particle.R0Z = 0.0f;
    mSprayData[kEmitter_SmallBurst].particle.R1X = 0.0f;
    mSprayData[kEmitter_SmallBurst].particle.R1Y = 0.0f;
    mSprayData[kEmitter_SmallBurst].particle.R1Z = 0.0f;
    mSprayData[kEmitter_SmallBurst].particle.VelX = 0.0f;
    mSprayData[kEmitter_SmallBurst].particle.VelY = 0.0f;
    mSprayData[kEmitter_SmallBurst].particle.VelZ = 200.0f;
    mSprayData[kEmitter_SmallBurst].particle.R0VX = 60.0f;
    mSprayData[kEmitter_SmallBurst].particle.R0VY = 0.0f;
    mSprayData[kEmitter_SmallBurst].particle.R0VZ = 0.0f;
    mSprayData[kEmitter_SmallBurst].particle.R1VX = 0.0f;
    mSprayData[kEmitter_SmallBurst].particle.R1VY = 60.0f;
    mSprayData[kEmitter_SmallBurst].particle.R1VZ = 0.0f;
    mSprayData[kEmitter_SmallBurst].particle.R2VX = 0.0f;
    mSprayData[kEmitter_SmallBurst].particle.R2VY = 0.0f;
    mSprayData[kEmitter_SmallBurst].particle.R2VZ = 0.0f;
    mSprayData[kEmitter_SmallBurst].particle.ForceX = 0.0f;
    mSprayData[kEmitter_SmallBurst].particle.ForceY = 0.0f;
    mSprayData[kEmitter_SmallBurst].particle.ForceZ = -1250.0f;
    setColours(kEmitter_SmallBurst, 0.5f, 0.0f, 1.0f);
    mSprayData[kEmitter_SmallBurst].particle.SizeFinal = 60.0f;
    mSprayData[kEmitter_SmallBurst].particle.TextureId = kEffectTex_Impact;
    mSprayData[kEmitter_SmallBurst].particle.NumFlipTextures = 1;
    mSprayData[kEmitter_SmallBurst].particle.FlipTextureRate = 20.0f;
    setThrow(kEmitter_SmallBurst, 0.0f, 0.0f, 0.0f, 0.0f);

    mSprayData[kEmitter_Cloud].particle.NumParticles = 2;
    mSprayData[kEmitter_Cloud].particle.NumBlur = 0;
    mSprayData[kEmitter_Cloud].particle.Duration = -1.0f;
    mSprayData[kEmitter_Cloud].particle.Damp = 1.5f;
    mSprayData[kEmitter_Cloud].particle.Size = 30.0f;
    mSprayData[kEmitter_Cloud].particle.Life = 0.6f;
    mSprayData[kEmitter_Cloud].particle.SizeR = 15.0f;
    mSprayData[kEmitter_Cloud].particle.LifeR = 0.0f;
    mSprayData[kEmitter_Cloud].particle.BlurStep = 0.0f;
    mSprayData[kEmitter_Cloud].particle.OffX = 0.0f;
    mSprayData[kEmitter_Cloud].particle.OffY = 0.0f;
    mSprayData[kEmitter_Cloud].particle.OffZ = 0.0f;
    mSprayData[kEmitter_Cloud].particle.R0X = 0.0f;
    mSprayData[kEmitter_Cloud].particle.R0Y = 0.0f;
    mSprayData[kEmitter_Cloud].particle.R0Z = 0.0f;
    mSprayData[kEmitter_Cloud].particle.R1X = 0.0f;
    mSprayData[kEmitter_Cloud].particle.R1Y = 0.0f;
    mSprayData[kEmitter_Cloud].particle.R1Z = 0.0f;
    mSprayData[kEmitter_Cloud].particle.VelX = 0.0f;
    mSprayData[kEmitter_Cloud].particle.VelY = 0.0f;
    mSprayData[kEmitter_Cloud].particle.VelZ = 0.0f;
    mSprayData[kEmitter_Cloud].particle.R0VX = 40.0f;
    mSprayData[kEmitter_Cloud].particle.R0VY = 0.0f;
    mSprayData[kEmitter_Cloud].particle.R0VZ = 0.0f;
    mSprayData[kEmitter_Cloud].particle.R1VX = 0.0f;
    mSprayData[kEmitter_Cloud].particle.R1VY = 40.0f;
    mSprayData[kEmitter_Cloud].particle.R1VZ = 0.0f;
    mSprayData[kEmitter_Cloud].particle.R2VX = 0.0f;
    mSprayData[kEmitter_Cloud].particle.R2VY = 0.0f;
    mSprayData[kEmitter_Cloud].particle.R2VZ = 40.0f;
    mSprayData[kEmitter_Cloud].particle.ForceX = 0.0f;
    mSprayData[kEmitter_Cloud].particle.ForceY = 0.0f;
    mSprayData[kEmitter_Cloud].particle.ForceZ = -20.0f;
    setColours(kEmitter_Cloud, 0.3f, 0.0f, 1.0f);
    mSprayData[kEmitter_Cloud].particle.SizeFinal = 65.0f;
    mSprayData[kEmitter_Cloud].particle.TextureId = kEffectTex_Spray;
    mSprayData[kEmitter_Cloud].particle.NumFlipTextures = 1;
    mSprayData[kEmitter_Cloud].particle.FlipTextureRate = 20.0f;
    setThrow(kEmitter_Cloud, 0.65f, 20.0f, 0.0f, 0.0f);

    mSprayData[kEmitter_PowderTrail].particle.NumParticles = 1;
    mSprayData[kEmitter_PowderTrail].particle.NumBlur = 0;
    mSprayData[kEmitter_PowderTrail].particle.Duration = -1.0f;
    mSprayData[kEmitter_PowderTrail].particle.Damp = 1.75001f;
    mSprayData[kEmitter_PowderTrail].particle.Size = 40.0f;
    mSprayData[kEmitter_PowderTrail].particle.Life = 0.8f;
    mSprayData[kEmitter_PowderTrail].particle.SizeR = 10.0f;
    mSprayData[kEmitter_PowderTrail].particle.LifeR = 0.0f;
    mSprayData[kEmitter_PowderTrail].particle.BlurStep = 0.0f;
    mSprayData[kEmitter_PowderTrail].particle.OffX = 0.0f;
    mSprayData[kEmitter_PowderTrail].particle.OffY = 0.0f;
    mSprayData[kEmitter_PowderTrail].particle.OffZ = 0.0f;
    mSprayData[kEmitter_PowderTrail].particle.R0X = 0.0f;
    mSprayData[kEmitter_PowderTrail].particle.R0Y = 0.0f;
    mSprayData[kEmitter_PowderTrail].particle.R0Z = 0.0f;
    mSprayData[kEmitter_PowderTrail].particle.R1X = 0.0f;
    mSprayData[kEmitter_PowderTrail].particle.R1Y = 0.0f;
    mSprayData[kEmitter_PowderTrail].particle.R1Z = 0.0f;
    mSprayData[kEmitter_PowderTrail].particle.VelX = 0.0f;
    mSprayData[kEmitter_PowderTrail].particle.VelY = 0.0f;
    mSprayData[kEmitter_PowderTrail].particle.VelZ = 0.0f;
    mSprayData[kEmitter_PowderTrail].particle.R0VX = 0.0f;
    mSprayData[kEmitter_PowderTrail].particle.R0VY = 0.0f;
    mSprayData[kEmitter_PowderTrail].particle.R0VZ = 0.0f;
    mSprayData[kEmitter_PowderTrail].particle.R1VX = 0.0f;
    mSprayData[kEmitter_PowderTrail].particle.R1VY = 0.0f;
    mSprayData[kEmitter_PowderTrail].particle.R1VZ = 0.0f;
    mSprayData[kEmitter_PowderTrail].particle.R2VX = 0.0f;
    mSprayData[kEmitter_PowderTrail].particle.R2VY = 0.0f;
    mSprayData[kEmitter_PowderTrail].particle.R2VZ = 0.0f;
    mSprayData[kEmitter_PowderTrail].particle.ForceX = 0.0f;
    mSprayData[kEmitter_PowderTrail].particle.ForceY = 0.0f;
    mSprayData[kEmitter_PowderTrail].particle.ForceZ = 0.0f;
    setColours(kEmitter_PowderTrail, 0.35f, 0.0f, 1.0f);
    mSprayData[kEmitter_PowderTrail].particle.SizeFinal = 65.0f;
    mSprayData[kEmitter_PowderTrail].particle.TextureId = kEffectTex_Spray;
    mSprayData[kEmitter_PowderTrail].particle.NumFlipTextures = 1;
    mSprayData[kEmitter_PowderTrail].particle.FlipTextureRate = 20.0f;
    setThrow(kEmitter_PowderTrail, 0.3f, 0.0f, 0.0f, 0.0f);

    mSprayData[kEmitter_BodyShed].particle.NumParticles = 2;
    mSprayData[kEmitter_BodyShed].particle.NumBlur = 0;
    mSprayData[kEmitter_BodyShed].particle.Duration = -1.0f;
    mSprayData[kEmitter_BodyShed].particle.Damp = 1.5f;
    mSprayData[kEmitter_BodyShed].particle.Size = 0.00001f;
    mSprayData[kEmitter_BodyShed].particle.Life = 0.4f;
    mSprayData[kEmitter_BodyShed].particle.SizeR = 0.0f;
    mSprayData[kEmitter_BodyShed].particle.LifeR = 0.0f;
    mSprayData[kEmitter_BodyShed].particle.BlurStep = 0.0f;
    mSprayData[kEmitter_BodyShed].particle.OffX = 0.0f;
    mSprayData[kEmitter_BodyShed].particle.OffY = 0.0f;
    mSprayData[kEmitter_BodyShed].particle.OffZ = 0.0f;
    mSprayData[kEmitter_BodyShed].particle.R0X = 0.0f;
    mSprayData[kEmitter_BodyShed].particle.R0Y = 0.0f;
    mSprayData[kEmitter_BodyShed].particle.R0Z = 0.0f;
    mSprayData[kEmitter_BodyShed].particle.R1X = 0.0f;
    mSprayData[kEmitter_BodyShed].particle.R1Y = 0.0f;
    mSprayData[kEmitter_BodyShed].particle.R1Z = 0.0f;
    mSprayData[kEmitter_BodyShed].particle.VelX = 0.0f;
    mSprayData[kEmitter_BodyShed].particle.VelY = 0.0f;
    mSprayData[kEmitter_BodyShed].particle.VelZ = 0.0f;
    mSprayData[kEmitter_BodyShed].particle.R0VX = 200.0f;
    mSprayData[kEmitter_BodyShed].particle.R0VY = 0.0f;
    mSprayData[kEmitter_BodyShed].particle.R0VZ = 0.0f;
    mSprayData[kEmitter_BodyShed].particle.R1VX = 0.0f;
    mSprayData[kEmitter_BodyShed].particle.R1VY = 200.0f;
    mSprayData[kEmitter_BodyShed].particle.R1VZ = 0.0f;
    mSprayData[kEmitter_BodyShed].particle.R2VX = 0.0f;
    mSprayData[kEmitter_BodyShed].particle.R2VY = 0.0f;
    mSprayData[kEmitter_BodyShed].particle.R2VZ = 200.0f;
    mSprayData[kEmitter_BodyShed].particle.ForceX = 0.0f;
    mSprayData[kEmitter_BodyShed].particle.ForceY = 0.0f;
    mSprayData[kEmitter_BodyShed].particle.ForceZ = 0.0f;
    setColours(kEmitter_BodyShed, 0.25f, 0.0f, 1.0f);
    mSprayData[kEmitter_BodyShed].particle.SizeFinal = 51.22f;
    mSprayData[kEmitter_BodyShed].particle.TextureId = kEffectTex_Spray;
    mSprayData[kEmitter_BodyShed].particle.NumFlipTextures = 1;
    mSprayData[kEmitter_BodyShed].particle.FlipTextureRate = 20.0f;
    setThrow(kEmitter_BodyShed, 0.8f, 0.0f, 0.0f, 0.0f);

    mBoneIndicies = new ("BoneIndicies", 0, 0) int[kNumBones];
    tuneBurstEmitters();
    reinitEmitters();
    reset();
}
#endif

//100%
INCLUDE_ASM("visualfx/dynamicsprayfx", _$_15cDynamicSprayFX);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
cDynamicSprayFX::~cDynamicSprayFX()
{
    delete[] mEmitters;
    if (mSprayData != 0) cMemMan_free(mSprayData);
    if (mBoneIndicies != 0) cMemMan_free(mBoneIndicies);
}
#endif

//100%
INCLUDE_ASM("visualfx/dynamicsprayfx", reset__15cDynamicSprayFX);
#ifdef SKIP_ASM
void cDynamicSprayFX::reset()
{
    mColour = t4Vector(1.0f, 1.0f, 1.0f, 1.0f);
    mBurstAlpha = 0.5f;
    mPowderLevel = 0.0f;
    mLastSpeed = 0.0f;
    mShedAmount = 0.0f;
    mExhaustion = 0.0f;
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
INCLUDE_ASM("visualfx/dynamicsprayfx", reinitEmitters__15cDynamicSprayFX);
#ifdef SKIP_ASM
void cDynamicSprayFX::reinitEmitters()
{
    for (int i = 0; i < kNumEmitters; i++) {
        mEmitters[i].setupEmitter(&mSprayData[i].particle, mEmitters[i].m_emitter.SeedX0);
    }
    mbReinitEmitters = 0;
}
#endif

//100%
INCLUDE_ASM("visualfx/dynamicsprayfx", lookUpBones__15cDynamicSprayFX);
#ifdef SKIP_ASM
// The bones that shed snow, some of them twice.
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
    for (int i = 0; i < kNumBones; i++) {       // what is left of a check
    }
    mBoneIndiciesValid = 1;
}
#endif

//100%
INCLUDE_ASM("visualfx/dynamicsprayfx", update__15cDynamicSprayFX);
#ifdef SKIP_ASM
void cDynamicSprayFX::update()
{
    if (mbReinitEmitters) {
        reinitEmitters();
    }
    if (!mBoneIndiciesValid) {
        lookUpBones();
    }

    // Pressing the board's nose or tail, the spray comes from that end.
    mLeanSide = 0.0f;
    if (PressMode != 0) {
        int animId = mRiderAnim->getCurrentAnimID(2);
        if ((animId >= kAID_NoseChangeFakie && animId <= kAID_NoseBalance) || animId == kAID_TailPivotL ||
            animId == kAID_TailPivotR) {
            mLeanSide = IsRidingFakie ? -1.0f : 1.0f;
        } else {
            mLeanSide = IsRidingFakie ? 1.0f : -1.0f;
        }
    }
    mEdgeLean = -mSlewed[0].cur * (1.0f - AbsF(mSlewed[3].cur));
    if (IsRidingFakie) {
        mEdgeLean = -mEdgeLean;
    }
    float speed = Vec4Length(getRiderVelocity());
    mSpeed = speed;
    mAbsSpeed = AbsF(speed);
    mVelocityDir = mVelocity;
    if (0.0f < speed) {
        mVelocityDir /= Vec4Length(mVelocityDir);
    }

    mbSprayOn = 1;
    mMotionState = getMotionState();
    if (mMotionState == MS_Air || mMotionState == MS_Wipeout || mMotionState == MS_Railslide ||
        getControlState() == CS_Reset) {
        mbSprayOn = 0;
    } else if (mIsInNIS != 0) {
        int isShown = mHiddenNIS == 0 && mNISShowBoardVisualFX != 0;
        if (!isShown || mOnGroundNIS == 0) {
            mbSprayOn = 0;
        }
    }
    if (PC_HOOK_HANDLED(board_fx_off, static_cast<cRider*>(this))) // PC: Tricky's moving ground (pc/tracks)
        mbSprayOn = 0;

    mBoardForward = mAnimModel->getBone(mBoneBoardChild).getXAxis();
    float slowdown = (mLastSpeed - mSpeed) * (1.0f / kTimeStep);
    mBoardUp = mAnimModel->getBone(mBoneBoardChild).getYAxis();
    mBoardSide = mAnimModel->getBone(mBoneBoardChild).getZAxis();
    mBoardPos = mAnimModel->getBone(mBoneBoardChild).getOffset();
    mpSurfData = &SSXApp->Game->SurfPropCache->SurfData[mSurfaceType];

    // Braking hard throws snow forwards.
    int isBraking = 0;
    if (kph2cps(20.0f) < slowdown && kph2cps(20.0f) < mSpeed) {
        isBraking = getControlState() != CS_Reset;
    }
    float burstStrength = slowdown * 0.5f;
    if (DoForceBoardVisualFXForNIS()) {
        isBraking = kph2cps(1.0f) <= slowdown;
        burstStrength = slowdown;
    }
    if (mbSprayOn && isBraking) {
        t4Vector burstPos = mBoardPos + mGroundNormal * 10.0f;
        recordBurst(&burstPos, &mGroundNormal, mSurfaceType, 1, burstStrength);
    }
    mLastSpeed = mSpeed;

    if (mLOD != cRider::mLOD) {
        selectEmittersForLOD();
    }
    const tARGB& groundColour = cRenderStateMan::m_state[getAIIndex()].m_colour;
    mColour = t4Vector(groundColour.R, groundColour.G, groundColour.B, groundColour.A);
    mColour *= 2.0f;
    mColour.w = 1.0f;

    if (mEmitters[kEmitter_LargeChunks].m_enabled) updateChunkSpray();
    if (mEmitters[kEmitter_Carve].m_enabled) updateCarveSpray();
    if (mEmitters[kEmitter_Board].m_enabled) updateBoardSpray();
    if (mEmitters[kEmitter_Breath].m_enabled) updateBreath();
    if (mEmitters[kEmitter_BigBurst].m_enabled) updateBurst();
    if (mEmitters[kEmitter_Cloud].m_enabled) updateCloud();
    if (mEmitters[kEmitter_BodyShed].m_enabled) updateBodyShed();
    if (mEmitters[kEmitter_PowderTrail].m_enabled) updatePowderTrail();
}
#endif

//100%
INCLUDE_ASM("visualfx/dynamicsprayfx", updateCarveSpray__15cDynamicSprayFX);
#ifdef SKIP_ASM
static inline float Cap(const float& v, const float& max)
{
    if (v < max) return v;
    return max;
}

// Bits of rock, off the edge the board is on.
void cDynamicSprayFX::updateCarveSpray()
{
    cDynamicColourEmitter* emitter = &mEmitters[kEmitter_Carve];
    if (mbSprayOn) {
        if (FXRand() < mpSurfData->RockSprayChance) {
            t4Vector pos = mBoardPos + mBoardUp * 15.0f;
            scatterEmitPosition(&pos);
            float across = AbsF(Vec4Dot(mGroundSide, mVelocityDir)) * 1.5f;
            float turn = Cap(across, 1.0f);
            float leanFactor = (AbsF(mSlewed[3].cur) - 0.2f) * 3.0f;
            float carveFactor = (AbsF(mEdgeLean) - -0.2f) * 0.8f + turn;
            float leanChance = bracket(0.0f, leanFactor, 1.0f) * 0.3f;
            float chance = MAX(bracket(0.0f, carveFactor, 1.0f), leanChance);
            chance *= bracket(0.0f, (cps2kph(mSpeed) - 20.0f) * (1.0f / 60.0f), 1.0f);
            bool emit = FXRand() < chance;
            t4Vector side = Vec3Cross(mBoardForward, mGroundNormal);
            if (mEdgeLean < 0.0f) {
                side = side * -1.0f;
            }
            t4Vector vel = getRiderVelocity() * mSprayData[kEmitter_Carve].mVelocityScale
                + mGroundNormal * mSprayData[kEmitter_Carve].mNormalScale
                + mGroundNormal * mSprayData[kEmitter_Carve].mNormalSpeedScale * mAbsSpeed
                + side * mSprayData[kEmitter_Carve].mSideSpeedScale * mAbsSpeed;
            emitter->update(&pos, &vel, &mColour, emit, kTimeStep);
            return;
        }
    }
    emitter->update(&mBoardPos, 0, 0, 0, kTimeStep);
}
#endif

//100%
INCLUDE_ASM("visualfx/dynamicsprayfx", updateChunkSpray__15cDynamicSprayFX);
#ifdef SKIP_ASM
// The two chunk emitters, the small chunks' first.
struct tChunkEmitters {
    int index[2];
};
extern const tChunkEmitters kChunkEmitters[];

static inline float FXRandSpan(float min, float max)
{
    float span = max - min;
    return min + span * FXRand();
}

static inline float AtMostOne(const float& t, const float& one)
{
    if (t <= one) return t;
    return 1.0f;
}

static inline float Ramp(float lo, float range, float v) { return (v - lo) / range; }
static inline float Fraction(float range, float v) { return v / range; }

static inline float Scaled(float value, float scale) { return value * scale; }
static inline float RandomUpTo(const float& hi) { return Scaled(FXRand(), hi); }

struct tRandomBurst : t4Vector {
    tRandomBurst(float lo, float hi, float iw)
    {
        x = FXRand(lo, hi);
        y = FXRand(lo, hi);
        z = RandomUpTo(500.0f);
        w = iw;
    }
};

// Lumps of snow: thrown forwards by an impact, or off the edge in a turn, or up from a slide.
void cDynamicSprayFX::updateChunkSpray()
{
    tChunkEmitters emitters = kChunkEmitters[0];
    float chances[2] = { mpSurfData->SmallChunkySprayChanceScale, mpSurfData->LargeChunkySprayChanceScale };
    float minBurst = kph2cps(2.0f);
    if (minBurst < mBurstStrength && !mbBurstIsSlowdown) {
        for (int i = 0; i < 2; i++) {
            int id = emitters.index[i];
            t4Vector pos = mBurstPos;
            if (mMotionState == MS_Wipeout) {
                pos += t4Vector(FXRandSpan(-55.0f, 55.0f), FXRandSpan(-55.0f, 55.0f), 0.0f, 0.0f);
            }
            float strength = AtMostOne(Fraction(2.52f, mSpeed), 1.0f);
            strength = strength * strength;
            if (!mpSurfData->ImpactLarge) {
                strength *= 0.4f;
            }
            strength *= AtMostOne(Fraction(kph2cps(30.0f), mBurstStrength), 1.0f);
            t4Vector vel = mBurstDir * 1200.0f + tRandomBurst(-500.0f, 500.0f, 1.0f);
            vel *= strength;
            vel += mVelocity * 0.75f;
            mEmitters[id].update(&pos, &vel, &mColour, 1, kTimeStep);
        }
    } else {
        int hasChunks = 0;
        if (0.01f < mpSurfData->SmallChunkySprayChanceScale || 0.01f < mpSurfData->LargeChunkySprayChanceScale) {
            hasChunks = 1;
        }
        if (mbSprayOn && hasChunks) {
            float across = AbsF(Vec4Dot(mGroundSide, mVelocityDir)) * 1.5f;
            float turn = across < 1.0f ? across : 1.0f;
            float carve = bracket(0.0f, (AbsF(mEdgeLean) - -0.2f) * 0.8f + turn, 1.0f);
            float slideA = (AbsF(mSlewed[3].cur) - 0.2f) * 3.0f;
            float slideB = AbsF(mSlewed[11].cur) - 0.4f;
            float slide = slideA <= slideB ? slideB : slideA;
            float chance;
            if (slide < carve) {
                chance = carve * bracket(0.0f, Ramp(kph2cps(20.0f), kph2cps(70.0f), mSpeed), 1.2f);
            } else {
                chance = slide * bracket(0.0f, Ramp(kph2cps(15.0f), kph2cps(30.0f), mSpeed), 1.2f);
            }
            t4Vector vel = t4vect_Zero;
            t4Vector side = Vec3Cross(mBoardForward, mGroundNormal);
            if (mEdgeLean < 0.0f) {
                side = side * -1.0f;
            }
            for (int i = 0; i < 2; i++) {
                float one = 1.0f;
                t4Vector pos = mBoardPos;
                int emit = 0;
                scatterEmitPosition(&pos);
                int id = emitters.index[i];
                if (FXRand() < chance * chances[i]) {
                    emit = 1;
                }
                if (slide < carve) {
                    if (mpSurfData->ChunksUseWakeVelocity && mRiderHandler->mNumWakeLines > 0) {
                        cBoardWakeFX& wake = *mRiderHandler;
                        t4Vector wakeVel = wake.mWakeLines[wake.mCurrentWakeLine].mVel[wake.mWakeLineSegs - 1];
                        float speed = Vec4Length(wakeVel);
                        float scale = FXRand(mpSurfData->MinChunkWakeVelocityMult,
                                             mpSurfData->MaxChunkWakeVelocityMult);
                        float spread = FXRand(-0.3f, 0.5f);
                        vel = wakeVel * scale + side * speed * scale * spread;
                        vel += mBoardForward * (FXRand(0.05f, -0.05f) * speed)
                            + mGroundNormal * (Vec4Length(wakeVel) * 0.84f);
                    } else {
                        vel = getRiderVelocity() * mSprayData[emitters.index[i]].mVelocityScale
                            + mGroundNormal * mSprayData[emitters.index[i]].mNormalScale
                            + mGroundNormal * mSprayData[emitters.index[i]].mNormalSpeedScale * mAbsSpeed
                            + side * AbsF(mEdgeLean) * mSprayData[emitters.index[i]].mSideSpeedScale * mAbsSpeed;
                    }
                } else {
                    t4Vector scatter;
                    scatter.w = 1.0f;
                    scatter.x = FXRand(-200.0f, 200.0f);
                    scatter.y = FXRand(-200.0f, 200.0f);
                    scatter.z = FXRand() * 200.0f;
                    float strength = AtMostOne(Fraction(kph2cps(45.0f), mSpeed), one);
                    vel = getRiderVelocity() * 0.8f + mGroundNormal * 1100.0f * strength + scatter * strength;
                }
                mEmitters[id].update(&pos, &vel, &mColour, emit, kTimeStep);
            }
        } else {
            for (int i = 0; i < 2; i++) {
                mEmitters[emitters.index[i]].update(&mBoardPos, &t4vect_Zero, 0, 0, kTimeStep);
            }
        }
    }
}
#endif

//100%
INCLUDE_ASM("visualfx/dynamicsprayfx", updateBoardSpray__15cDynamicSprayFX);
#ifdef SKIP_ASM
static inline float minBoardSpraySpeed() { return kph2cps(8.0f); }

// The trail of snow behind the board on most surfaces.
void cDynamicSprayFX::updateBoardSpray()
{
    int disabled = mAttachedEmitterFX->mDisableSnowTrailSpray;
    cDynamicColourEmitter* emitter = &mEmitters[kEmitter_Board];
    if (mbSprayOn && minBoardSpraySpeed() < mAbsSpeed && mpSurfData->ParticleSnowTrailActive && !disabled) {
        t4Vector pos = mBoardPos + mBoardUp * 15.0f;
        scatterEmitPosition(&pos);
        t4Vector vel = getRiderVelocity() * mSprayData[kEmitter_Board].mVelocityScale
            + mGroundNormal * mSprayData[kEmitter_Board].mNormalScale
            + mGroundNormal * mSprayData[kEmitter_Board].mNormalSpeedScale * mAbsSpeed;
        emitter->update(&pos, &vel, &mColour, 1, kTimeStep);
    } else {
        emitter->update(&mBoardPos, 0, 0, 0, kTimeStep);
    }
}
#endif

//100%
INCLUDE_ASM("visualfx/dynamicsprayfx", initBreath__15cDynamicSprayFX);
#ifdef SKIP_ASM
void cDynamicSprayFX::initBreath()
{
    mBreathOut = 1;
    mBreathTimer = 0.0f;
    mBreathPeriod = FXRand(0.4f, 0.5f);
}
#endif

//100%
INCLUDE_ASM("visualfx/dynamicsprayfx", updateBreath__15cDynamicSprayFX);
#ifdef SKIP_ASM
// A slow rider's breath in the cold: 0.4 seconds out, then in for a second, or less after a wipeout. The colder, the
// thicker.
void cDynamicSprayFX::updateBreath()
{
    cDynamicColourEmitter* emitter = &mEmitters[kEmitter_Breath];
    const t4MatrixVU* bones = (const t4MatrixVU*)mAnimModel->SkelMatrices;
    t4MatrixVU head = bones[mBoneHead];
    t4Vector pos = head * t4Vector(-3.0f, 0.0f, 4.0f, 1.0f);
    if (kph2cps(40.0f) < mAbsSpeed) {
        mBreathAccum = 0.0f;
        emitter->update(&pos, 0, 0, 0, kTimeStep);
        return;
    }
    float exhaustion = 0.0f;
    if (mRiderAnim->getCurrentAnimCategory(2) == kANCAT_WRecover) {
        exhaustion = 1.0f;
    }
    if (mExhaustion <= exhaustion) {
        mExhaustion = exhaustion;
    } else {
        mExhaustion -= kTimeStep * 0.1f;
    }
    mBreathTimer += kTimeStep;
    if (mBreathPeriod <= mBreathTimer) {
        mBreathTimer = 0.0f;
        mBreathOut ^= 1;
        if (mBreathOut) {
            mBreathPeriod = 0.4f;
        } else {
            mBreathPeriod = (1.0f - mExhaustion) * 0.6f + 0.4f;
        }
    }
    cBeing& being = *this;
    float temperature = cRenderStateMan::Temperature(being.getAIIndex());
    float alpha = bracket(0.0f, (mExhaustion + 0.5f) * (1.0f - (temperature + 5.0f) * 0.04f), 2.0f);
    t4Vector colour(1.0f, 1.0f, 1.0f, alpha);
    if (mBreathOut && 0.02f < alpha) {
        mBreathAccum += FXRand(18.0f, 24.0f) * kTimeStep;
        if (1.0f < mBreathAccum) {
            mBreathAccum -= 1.0f;
            head.row[3] = t4vect_Origin;
            t4Vector vel = getRiderVelocity() * mSprayData[kEmitter_Breath].mVelocityScale
                + mGroundNormal * mSprayData[kEmitter_Breath].mNormalScale
                + mGroundNormal * mSprayData[kEmitter_Breath].mNormalSpeedScale * mAbsSpeed;
            vel += head * t4Vector(0.0f, 0.0f, 150.0f, 1.0f);
            emitter->update(&pos, &vel, &colour, 1, kTimeStep);
            return;
        }
        emitter->update(&pos, 0, 0, 0, kTimeStep);
    } else {
        mBreathAccum = 0.0f;
        emitter->update(&pos, 0, 0, 0, kTimeStep);
    }
}
#endif

//100%
INCLUDE_ASM("visualfx/dynamicsprayfx", updateBurst__15cDynamicSprayFX);
#ifdef SKIP_ASM
static inline float AtMost(float v, float max) { return v <= max ? v : max; }

// The cloud of an impact, or of braking hard, as it dies down. Some of it stays on the rider, for updateBodyShed.
void cDynamicSprayFX::updateBurst()
{
    tSurfData* surfData = mpSurfData;
    if (kph2cps(1.0f) < mBurstStrength && surfData->ImpactActive) {
        int burst = kEmitter_SmallBurst;
        int otherBurst = kEmitter_BigBurst;
        if (surfData->ImpactLarge && kph2cps(10.0f) < mBurstStrength) {
            burst = kEmitter_BigBurst;
            otherBurst = kEmitter_SmallBurst;
        }
        if (burst == kEmitter_BigBurst && mIsInNIS == 0) {
            cSplashManager::ReportImpact(mBurstStrength, mBurstPos);
        }
        t4Vector pos = mBurstPos;
        float share = 1.0f;
        if (burst == kEmitter_SmallBurst) {
            share = 0.5f;
            pos += 20.0f * mBurstDir;
        } else {
            pos += 45.0f * mBurstDir;
        }
        float fullStrength = kph2cps(120.0f);
        float strength = bracket(0.0f, mBurstStrength / fullStrength, 1.0f);
        float shed = mShedAmount;
        if (shed < 1.0f || burst == kEmitter_BigBurst) {
            if (mMotionState == MS_Wipeout) {
                if (shed < 2.0f) {
                    mShedAmount = AtMost(shed + (strength + strength) * share, 2.0f);
                }
            } else if (!mbBurstIsSlowdown) {
                if (shed < 1.5f) {
                    mShedAmount = MinOf(shed + strength * (share * 1.5f), 2.0f);
                }
            } else {
                if (shed < 1.0f) {
                    mShedAmount = MinOf(shed + strength * share, 2.0f);
                }
            }
        }
        float scatter = 25.0f;
        if (surfData->ImpactLarge && mIsPlayer) {
            scatter = 60.0f;
        }
        pos += t4Vector(FXRand(-scatter, scatter), FXRand(-scatter, scatter), 0.0f, 0.0f);

        t4Vector flatVel =
            getRiderVelocity() - Vec4Dot(getRiderVelocity(), mGroundNormal) * 0.75f * mGroundNormal;
        float velScale = 0.3f;
        if (!mbBurstIsSlowdown) velScale = 0.4f;
        t4Vector vel = velScale * flatVel;
        float alpha = 0.5f;
        if (!mbBurstIsSlowdown) alpha = 1.0f;
        if (mBurstAlpha < alpha) {
            mBurstAlpha = alpha;
        } else {
            mBurstAlpha = mBurstAlpha * 0.8f + alpha * (1.0f - 0.8f);
        }
        t4Vector colour = mColour;
        colour.w = mBurstAlpha;
        mEmitters[burst].update(&pos, &vel, &colour, 1, kTimeStep);
        mEmitters[otherBurst].update(&mBurstPos, 0, 0, 0, kTimeStep);
        if (mBurstStrength < kph2cps(3.0f)) {
            mBurstStrength = 0.0f;
        } else {
            float decay = surfData->ImpactMultiplier;
            if (!mIsPlayer) {
                decay *= 0.4f;
            }
            mBurstStrength *= decay;
        }
    } else {
        mEmitters[kEmitter_SmallBurst].update(&mBoardPos, 0, 0, 0, kTimeStep);
        mEmitters[kEmitter_BigBurst].update(&mBoardPos, 0, 0, 0, kTimeStep);
        mBurstStrength = 0.0f;
    }
}
#endif

//100%
INCLUDE_ASM("visualfx/dynamicsprayfx", updateCloud__15cDynamicSprayFX);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
// The cloud that hangs behind a board going sideways.
void cDynamicSprayFX::updateCloud()
{
    float across = AbsF(Vec4Dot(mGroundSide, mVelocityDir));
    across = across + across;
    cDynamicColourEmitter* emitter = &mEmitters[kEmitter_Cloud];
    float turn = 1.0f;
    if (across <= 1.0f) turn = across;
    float absTurn = AbsF(turn);
    float speedRamp = Ramp(kph2cps(15.0f), kph2cps(45.0f), mSpeed);
    float lean = AbsF(mSlewed[0].cur) + absTurn - 0.1f;
    float fast = 1.0f;
    if (speedRamp < 1.0f) fast = speedRamp;
    fast *= fast;
    float chance = lean * fast;
    float roll = FXRandTo(0.4f);
    if (mbSprayOn && roll <= chance && mpSurfData->CloudySprayActive && AbsF(mLeanSide) < 0.2f) {
        t4Vector pos = mBoardPos;
        float maxHeight = mpSurfData->CloudySprayMaxHeight;
        float lift = FXRand() + 0.5f;
        pos += mGroundNormal * (lift * maxHeight) - mVelocity * 3.0f * kTimeStep * lift;
        t4Vector side = Vec3Cross(mBoardForward, mGroundNormal);
        if (mEdgeLean < 0.0f)
            side = side * -1.0f;
        t4Vector boardDir = IsRidingFakie ? mBoardForward * -1.0f : mBoardForward;
        t4Vector back = boardDir * -1.0f * mSpeed;
        t4Vector against = mVelocity * -1.0f;
        t4Vector drift = (back - against) * 0.3f;
        t4Vector vel = getRiderVelocity() * mSprayData[kEmitter_Cloud].mVelocityScale + side * mSpeed * 0.0f
            + mGroundNormal * mSprayData[kEmitter_Cloud].mNormalScale
            + mGroundNormal * mSprayData[kEmitter_Cloud].mNormalSpeedScale * mAbsSpeed + drift;
        emitter->update(&pos, &vel, &mColour, 1, kTimeStep);
    } else {
        emitter->update(&mBoardPos, 0, 0, 0, kTimeStep);
    }
}
#endif

//100%
INCLUDE_ASM("visualfx/dynamicsprayfx", updatePowderTrail__15cDynamicSprayFX);
#ifdef SKIP_ASM
static inline float minPowderSpeed() { return kph2cps(10.0f); }

// Deep snow collects on the board, and comes off it in the air: less of it the faster the rider falls.
void cDynamicSprayFX::updatePowderTrail()
{
    int isCollecting = 0;
    cDynamicColourEmitter* emitter = &mEmitters[kEmitter_PowderTrail];
    if (!mbSprayOn || mpSurfData->SnowBuildupAmount < 0.01f) {
        mPowderLevel = MaxOf(mPowderLevel - kTimeStep, 0.0f);
    } else {
        isCollecting = 1;
        mPowderLevel = MinOf(mPowderLevel + kTimeStep * 0.6f, mpSurfData->SnowBuildupAmount);
    }
    if ((!mbSprayOn && getRiderVelocity().z < -kph2cps(120.0f)) || mAbsSpeed < minPowderSpeed()) {
        mPowderLevel = 0.0f;
    }
    t4Vector pos = mBoardPos;
    if (!isCollecting && 0.0f < mPowderLevel) {
        float alpha = bracket(0.0f, mPowderLevel * 1.25f, 1.0f);
        if (getRiderVelocity().z < 0.0f) {
            alpha *= bracket(0.0f, (getRiderVelocity().z + kph2cps(120.0f)) / kph2cps(120.0f), 1.0f);
        }
        t4Vector colour = mColour;
        colour.w = alpha;
        t4Vector vel = getRiderVelocity() * mSprayData[kEmitter_PowderTrail].mVelocityScale
            + mBoardUp * mSprayData[kEmitter_PowderTrail].mNormalScale
            + mBoardUp * mSprayData[kEmitter_PowderTrail].mNormalSpeedScale * mAbsSpeed;
        scatterEmitPosition(&pos);
        emitter->update(&pos, &vel, &colour, 1, kTimeStep);
    } else {
        emitter->update(&mBoardPos, 0, 0, 0, kTimeStep);
    }
}
#endif

//100%
INCLUDE_ASM("visualfx/dynamicsprayfx", updateBodyShed__15cDynamicSprayFX);
#ifdef SKIP_ASM
static inline float minShedSpeed() { return kph2cps(3.0f); }

// What a burst left on the rider comes off, a bone a frame.
void cDynamicSprayFX::updateBodyShed()
{
    cDynamicColourEmitter* emitter = &mEmitters[kEmitter_BodyShed];
    if (0.0f < mShedAmount && minShedSpeed() < mSpeed) {
        float alpha = bracket(0.0f, mShedAmount * 1.5f, 1.0f);
        t4Vector colour = mColour;
        colour.w = alpha;
        t4Vector pos = mAnimModel->getBonePosition(mBoneIndicies[mShedBone]);
        t4Vector vel = mVelocity * mSprayData[kEmitter_BodyShed].mVelocityScale;
        emitter->update(&pos, &vel, &colour, 1, kTimeStep);
        mShedBone++;
        if (mShedBone >= kNumBones) {
            mShedBone = 0;
        }
        if (mMotionState != MS_Wipeout) {
            mShedAmount = MaxOf(mShedAmount - kTimeStep, 0.0f);
        }
    } else {
        t4Vector pos = mAnimModel->getBonePosition(mBoneHips);
        emitter->update(&pos, 0, 0, 0, kTimeStep);
    }
}
#endif

//100%
INCLUDE_ASM("visualfx/dynamicsprayfx", recordBurst__15cDynamicSprayFXP8t4VectorT1iif);
#ifdef SKIP_ASM
// For updateBurst. One too near the last does not count.
void cDynamicSprayFX::recordBurst(t4Vector* pos, t4Vector* dir, int surfaceType, int isSlowdown, float speed)
{
    float absSpeed = AbsF(speed);
    float distance = AbsF(Vec4Length(mBurstPos - *pos));
    float minDistance = 180.0f;
    if (mIsPlayer) minDistance = 100.0f;
    if (mBurstStrength < absSpeed) {
        if (minDistance < distance || (DoForceBoardVisualFXForNIS() && IsOnGroundInNIS())) {
            if (!isSlowdown)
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
INCLUDE_ASM("visualfx/dynamicsprayfx", render__15cDynamicSprayFX);
#ifdef SKIP_ASM
void cDynamicSprayFX::render()
{
    if (mIsOnScreen) {
        for (int i = 0; i < kNumEmitters; i++) {
            cDynamicColourEmitter* emitter = &mEmitters[i];
            if (emitter->m_enabled && emitter->m_enabledCount > 0) {
                emitter->render(GM_DRAWLAYER_FX);
            }
        }
    }
}
#endif

//100%
INCLUDE_ASM("visualfx/dynamicsprayfx", selectEmittersForLOD__15cDynamicSprayFX);
#ifdef SKIP_ASM
void cDynamicSprayFX::selectEmittersForLOD()
{
    mLOD = cRider::mLOD;
    switch (mLOD) {
    case cRider::kLOD_Near:
        mEmitters[kEmitter_BigBurst].m_enabled = 1;
        mEmitters[kEmitter_SmallBurst].m_enabled = 1;
        mEmitters[kEmitter_Board].m_enabled = 1;
        {
            int hasBreath = 0;
            if (mIsPlayer || mIsInNIS) hasBreath = 1;
            mEmitters[kEmitter_Breath].m_enabled = hasBreath;
        }
        mEmitters[kEmitter_LargeChunks].m_enabled = mIsPlayer;
        mEmitters[kEmitter_SmallChunks].m_enabled = mIsPlayer;
        mEmitters[kEmitter_Carve].m_enabled = mIsPlayer;
        mEmitters[kEmitter_Cloud].m_enabled = mIsPlayer;
        mEmitters[kEmitter_PowderTrail].m_enabled = mIsPlayer;
        mEmitters[kEmitter_BodyShed].m_enabled = mIsPlayer;
        break;
    case cRider::kLOD_Mid:
        mEmitters[kEmitter_BigBurst].m_enabled = 1;
        mEmitters[kEmitter_SmallBurst].m_enabled = 1;
        mEmitters[kEmitter_Board].m_enabled = 1;
        mEmitters[kEmitter_LargeChunks].m_enabled = mIsPlayer;
        mEmitters[kEmitter_SmallChunks].m_enabled = mIsPlayer;
        mEmitters[kEmitter_Carve].m_enabled = mIsPlayer;
        mEmitters[kEmitter_Cloud].m_enabled = mIsPlayer;
        mEmitters[kEmitter_PowderTrail].m_enabled = mIsPlayer;
        mEmitters[kEmitter_Breath].m_enabled = 0;
        mEmitters[kEmitter_BodyShed].m_enabled = 0;
        break;
    default:
        mEmitters[kEmitter_BigBurst].m_enabled = 1;
        mEmitters[kEmitter_SmallBurst].m_enabled = mIsPlayer;
        mEmitters[kEmitter_LargeChunks].m_enabled = 0;
        mEmitters[kEmitter_Board].m_enabled = 0;
        mEmitters[kEmitter_SmallChunks].m_enabled = 0;
        mEmitters[kEmitter_Carve].m_enabled = 0;
        mEmitters[kEmitter_Cloud].m_enabled = 0;
        mEmitters[kEmitter_Breath].m_enabled = 0;
        mEmitters[kEmitter_PowderTrail].m_enabled = 0;
        mEmitters[kEmitter_BodyShed].m_enabled = 0;
        break;
    }
}
#endif

//100%
INCLUDE_ASM("visualfx/dynamicsprayfx", tuneBurstEmitters__15cDynamicSprayFX);
#ifdef SKIP_ASM
// The computer's riders make smaller ones.
void cDynamicSprayFX::tuneBurstEmitters()
{
    mIsPlayer = mViewIndex >= 0;
    if (mIsPlayer) {
        mSprayData[kEmitter_BigBurst].particle.Size = 55.0f;
        mSprayData[kEmitter_BigBurst].particle.SizeR = 25.0f;
        mSprayData[kEmitter_BigBurst].particle.SizeFinal = 170.0f;
        mSprayData[kEmitter_SmallBurst].particle.Size = 30.0f;
        mSprayData[kEmitter_SmallBurst].particle.SizeR = 20.0f;
        mSprayData[kEmitter_SmallBurst].particle.SizeFinal = 60.0f;
    } else {
        mSprayData[kEmitter_BigBurst].particle.Size = 24.75f;
        mSprayData[kEmitter_BigBurst].particle.SizeR = 5.0f;
        mSprayData[kEmitter_BigBurst].particle.SizeFinal = 76.5f;
        mSprayData[kEmitter_SmallBurst].particle.Size = 19.5f;
        mSprayData[kEmitter_SmallBurst].particle.SizeR = 8.0f;
        mSprayData[kEmitter_SmallBurst].particle.SizeFinal = 39.0f;
    }
    mEmitters[kEmitter_BigBurst].setupEmitter(&mSprayData[kEmitter_BigBurst].particle,
                                              mEmitters[kEmitter_BigBurst].m_emitter.SeedX0);
    mEmitters[kEmitter_SmallBurst].setupEmitter(&mSprayData[kEmitter_SmallBurst].particle,
                                                mEmitters[kEmitter_SmallBurst].m_emitter.SeedX0);
}
#endif
