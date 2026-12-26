#include "common.h"
#include "ai/rider.h"
#include "ai/riderhandler.h"
#include "animation/animmodel.h"
#include "bx/appman.h"
#include "bx/bxutil.h"
#include "bx/math3d.h"
#include "bx/memnew.h"
#include "main/game.h"
#include "main/ssxapp.h"
#include "placementnew.h"
#include "render/particle.h"
#include "render/ps2graphicsman.h"
#include "units.h"
#include "util/surfprop.h"
#include "visualfx/fxloader.h"
#include "visualfx/fxrand.h"
#include "visualfx/renderstateman.h"
#include "visualfx/visualeffectsman.h"

//100%
INCLUDE_ASM("visualfx/boardsparkfx", cBoardSparkFX_cBoardSparkFX);
#ifdef SKIP_ASM
static const float kSparkLife = 0.194f;     // seconds

// mEmitter throws the chips that a board grinds out of wood or stone, mSparkEmitter the sparks.
cBoardSparkFX::cBoardSparkFX()
    : mSetupEmitters(1)
{
    mEmitter = new ("mEmitter", 0, 0) cDynamicColourEmitter;
    mEmitterData = new ("mEmitterData", 0, 0) tParticleData;
    mSparkEmitter = new ("Board Spark Emitter", 0, 0) tParticleEmitter;
    mSparkEmitter->randomize();
    mSparkEmitter->init(30, 8, 0.4f, 0.012f, t4Vector(0.0f, 0.0f, -3000.0f, 0.0f), 1.5f);
    mSparkEmitter->setSize(7.5f, 0.0f, 7.5f);
    mSparkEmitter->setLife(0.1f, kSparkLife);
    mSparkEmitter->stopMotion();
    mSparkEmitter->setTime(0.0f);
    mEmitterData->NumParticles = 1;
    mEmitterData->NumBlur = 0;
    mEmitterData->Duration = -1.0f;
    mEmitterData->Damp = 1.0f;
    mEmitterData->Size = 6.0f;
    mEmitterData->Life = 4.0f;
    mEmitterData->SizeR = 6.0f;
    mEmitterData->LifeR = 0.0f;
    mEmitterData->BlurStep = 0.0f;
    mEmitterData->OffX = 0.0f;
    mEmitterData->OffY = 0.0f;
    mEmitterData->OffZ = 0.0f;
    mEmitterData->R0X = 0.0f;
    mEmitterData->R0Y = 0.0f;
    mEmitterData->R0Z = 0.0f;
    mEmitterData->R1X = 0.0f;
    mEmitterData->R1Y = 0.0f;
    mEmitterData->R1Z = 0.0f;
    mEmitterData->VelX = 0.0f;
    mEmitterData->VelY = 0.0f;
    mEmitterData->VelZ = 600.0f;
    mEmitterData->R0VX = 200.0f;
    mEmitterData->R0VY = 0.0f;
    mEmitterData->R0VZ = 0.0f;
    mEmitterData->R1VX = 0.0f;
    mEmitterData->R1VY = 200.0f;
    mEmitterData->R1VZ = 0.0f;
    mEmitterData->R2VX = 0.0f;
    mEmitterData->R2VY = 0.0f;
    mEmitterData->R2VZ = 100.0f;
    mEmitterData->ForceX = 0.0f;
    mEmitterData->ForceY = 0.0f;
    mEmitterData->ForceZ = -800.0f;
    mEmitterData->StartColA = 1.0f;
    mEmitterData->StartColR = 1.0f;
    mEmitterData->StartColG = 1.0f;
    mEmitterData->StartColB = 1.0f;
    mEmitterData->EndColA = 0.0f;
    mEmitterData->EndColR = 0.2156f;
    mEmitterData->EndColG = 0.18f;
    mEmitterData->EndColB = 0.137f;
    mEmitterData->R0A = 0.0f;
    mEmitterData->R0R = 0.0f;
    mEmitterData->R0G = 0.0f;
    mEmitterData->R0B = 0.0f;
    mEmitterData->R1A = 0.0f;
    mEmitterData->R1R = 0.0f;
    mEmitterData->R1G = 0.0f;
    mEmitterData->R1B = 0.0f;
    mEmitterData->BlendMode = 1;
    mEmitterData->SizeFinal = 6.0f;
    mEmitterData->TextureId = 5;
    mEmitterData->NumFlipTextures = 8;
    mEmitterData->FlipTextureRate = 27.0f;
    mEmitterData->TextureId = 14;
    mEmitter->setupEmitter(mEmitterData, mEmitter->m_emitter.SeedX0);
    mSetupEmitters = 0;
    reset();
}
#endif

//100%
INCLUDE_ASM("visualfx/boardsparkfx", _$_13cBoardSparkFX);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
cBoardSparkFX::~cBoardSparkFX()
{
    delete mEmitter;
    delete mEmitterData;
    delete mSparkEmitter;
}
#endif

//100%
INCLUDE_ASM("visualfx/boardsparkfx", reset__13cBoardSparkFX);
#ifdef SKIP_ASM
void cBoardSparkFX::reset()
{
    mFlashBasePosition = t4vect_Origin;
    mRenderSparks = 0;
    mRenderSparkFlash = 0;
    mRenderChunks = 0;

    mSparkDrawState = sDrawState::s_defaultDrawState;
    mSparkDrawState.drawLayer(GM_DRAWLAYER_FX);
    mSparkDrawState.depthMask(1);
    mSparkDrawState.depthTestMode(GM_DEPTH_GREATER);
    mSparkDrawState.alphaTestMode(GM_ATEST_NONE);
    mSparkDrawState.alphaTestRef(0);
    mSparkDrawState.alphaSort(GM_SORT_TRANSLUCENT);
    mSparkDrawState.blendMode(GM_SRCxSRC_ALPHA__DSTxONE, 0);
    mSparkDrawState.m_textureState.m_texid[0] = GrMan->getEffectTexMap(kEffectTex_Spark);

    mSparkFlashDrawState = sDrawState::s_defaultDrawState;
    mSparkFlashDrawState.drawLayer(GM_DRAWLAYER_FX);
    mSparkFlashDrawState.depthMask(1);
    mSparkFlashDrawState.depthTestMode(GM_DEPTH_GREATER);
    mSparkFlashDrawState.alphaTestMode(GM_ATEST_NONE);
    mSparkFlashDrawState.alphaTestRef(9);
    mSparkFlashDrawState.alphaSort(GM_SORT_TRANSLUCENT);
    mSparkFlashDrawState.blendMode(GM_SRCxSRC_ALPHA__DSTxONE, 0);
    mSparkFlashDrawState.m_textureState.m_texid[0] = GrMan->getEffectTexMap(kEffectTex_Spark);
    mSparkFlashDrawState.clampMode(GM_CLAMP_CLAMPU_CLAMPV, 0);
}
#endif

//100%
INCLUDE_ASM("visualfx/boardsparkfx", update__13cBoardSparkFX);
#ifdef SKIP_ASM
static const float kGrindParticlesFXVelocityMultiplier = 1.2f;
static const float kGrindParticlesFXSidewaysMultiplier = 0.25f;

// What comes off the board goes by the surface: sparks where it glows, with a flash on a rail, and chips on wood and on
// rails that have some, more of them the faster the rider goes.
void cBoardSparkFX::update()
{
    const tSurfData* surface = SSXApp->Game->SurfPropCache->getSurfData(mSurfaceType);
    float dt = 1.0f / (float)cAppMan_TheAppMan->TimerHz;
    mSparkEmitter->stepContinous(dt);
    if (mSetupEmitters) {
        mEmitter->setupEmitter(mEmitterData, mEmitter->m_emitter.SeedX0);
        mSetupEmitters = 1;
    }
    mRenderSparks = 0;
    mRenderSparkFlash = 0;
    mRenderChunks = 0;
    float speed = Vec4Length(mVelocity);
    bool fastEnough = kph2cps(10.0f) < speed;
    bool onRail = getMotionState() == MS_Railslide;
    if (fastEnough) {
        if (surface->GrindingSparks) {
            mRenderSparks = 1;
            if (onRail) {
                mRenderSparkFlash = 1;
            }
        }
        if ((onRail && surface->GrindingParticles) || mSurfaceType == eST_Wood_Surface) {
            mRenderChunks = 1;
        }
    }
    t4Vector position = mGroundContactPoint + mVelocity * 0.01f;
    mFlashBasePosition = position;
    if (mRenderChunks) {
        float maxChance = 0.6f;
        t4Vector colour;        // red, green, blue, alpha
        if (mSurfaceType == eST_Wood_Surface) {
            colour = t4Vector(0.2156f, 0.18f, 0.137f, 1.0f);
            maxChance = 0.1f;
        } else {
            tARGB snow = cRenderStateMan::m_state[getAIIndex()].m_colour;
            colour = t4Vector(snow.R, snow.G, snow.B, snow.A);
            colour *= 2.0f;
            colour.w = 1.0f;
        }
        t4Vector sideways = getSide() * speed * kGrindParticlesFXSidewaysMultiplier;
        t4Vector velocity = mVelocity * kGrindParticlesFXVelocityMultiplier + sideways
                            - sideways * (FXRand() * 2.0f);
        float chance = MIN(speed / kph2cps(60.0f) * 0.1f, maxChance);
        bool emit = FXRand() < chance;
        mEmitter->update(&position, &velocity, &colour, emit, 1.0f / 60.0f);
    } else {
        mEmitter->update(&position, 0, 0, 0, 1.0f / 60.0f);
    }
    if (mRenderSparks) {
        const t4Vector& boardSide = mAnimModel->getScaledBone(mBoneBoardChild).getZAxis();
        const t4Vector& boardForward = mAnimModel->getScaledBone(mBoneBoardChild).getXAxis();
        bool uber = cPowerUpFXToggles::m_SuperUberStateTest != 0 || cPowerUpFXToggles::m_UberStateTest != 0 ||
                    0.0f < mUberTimer;
        if (uber) {
            mSparkEmitter->setColour(t4Vector(255.0f, 0.0f, 255.0f, 153.0f), t4Vector(255.0f, 0.0f, 255.0f, 102.0f),
                                     t4Vector(0.0f, 0.0f, 0.0f, 0.0f), t4Vector(0.0f, 0.0f, 0.0f, 0.0f), kSparkLife);
        } else {
            mSparkEmitter->setColour(t4Vector(77.0f, 77.0f, 255.0f, 153.0f), t4Vector(255.0f, 51.0f, 51.0f, 102.0f),
                                     t4Vector(0.0f, 0.0f, 0.0f, 0.0f), t4Vector(0.0f, 0.0f, 0.0f, 0.0f), kSparkLife);
        }
        mSparkEmitter->setVelocity1(t4Vector(0.0f, 0.0f, 400.0f, 0.0f), t4Vector(600.0f, 0.0f, 0.0f, 0.0f),
                                    t4Vector(0.0f, 600.0f, 0.0f, 0.0f), t4Vector(0.0f, 0.0f, 600.0f, 0.0f));
        if (onRail) {
            mSparkEmitter->setPlane(position, boardSide * 10.0f, boardForward * 10.0f);
        } else {
            mSparkEmitter->setPlane(position, boardSide * 15.0f, boardForward * 90.0f);
        }
    }
    if (mRenderSparkFlash && 0.7f < FXRand()) {
        for (int i = 0; i < 3; i++) {
            mFlashSize[i] = FXRand(20.0f, 30.0f);
            mFlashPos[i] = mFlashBasePosition + t4Vector(FXRand(-4.0f, 4.0f), FXRand(-4.0f, 4.0f), FXRand(-4.0f, 4.0f),
                                                         0.0f);
        }
    } else {
        mRenderSparkFlash = 0;
    }
}
#endif

//100%
INCLUDE_ASM("visualfx/boardsparkfx", render__13cBoardSparkFX);
#ifdef SKIP_ASM
// The function's static locals and g++'s flags for them, written out.
extern t2Vector cBoardSparkFX_render_uv0;
extern int cBoardSparkFX_render_uv0InitFlag;
extern t2Vector cBoardSparkFX_render_uv1;
extern int cBoardSparkFX_render_uv1InitFlag;
extern tARGB cBoardSparkFX_render_colour;
extern int cBoardSparkFX_render_colourInitFlag;

void cBoardSparkFX::render()
{
    if (mEmitter->m_enabledCount > 0) {
        mEmitter->render(GM_DRAWLAYER_FX);
    }
    if (mRenderSparks) {
        GrMan->PushDrawState();
        GrMan->SetDrawState(mSparkDrawState);
        GrMan->RenderParticleEmitter(*mSparkEmitter);
        GrMan->PopDrawState();
    }
    if (mRenderSparkFlash) {
        GrMan->PushDrawState();
        GrMan->SetDrawState(mSparkFlashDrawState);
        if (cBoardSparkFX_render_uv0InitFlag == 0) {
            cBoardSparkFX_render_uv0InitFlag = 1;
            new (&cBoardSparkFX_render_uv0) t2Vector(0.0f, 0.0f);
        }
        if (cBoardSparkFX_render_uv1InitFlag == 0) {
            cBoardSparkFX_render_uv1InitFlag = 1;
            new (&cBoardSparkFX_render_uv1) t2Vector(1.0f, 1.0f);
        }
        if (cBoardSparkFX_render_colourInitFlag == 0) {
            cBoardSparkFX_render_colourInitFlag = 1;
            new (&cBoardSparkFX_render_colour) tARGB(1.0f, 1.0f, 1.0f, 1.0f);
        }
        for (int i = 0; i < 3; i++) {
            t2Vector size(mFlashSize[i], mFlashSize[i]);
            cPS2GraphicsMan* gfx = cGraphicsMan_TheGraphicsMan;
            gfx->DrawSprite(mFlashPos[i], size, cBoardSparkFX_render_uv0, cBoardSparkFX_render_uv1,
                            cBoardSparkFX_render_colour);
        }
        GrMan->PopDrawState();
    }
}
#endif
