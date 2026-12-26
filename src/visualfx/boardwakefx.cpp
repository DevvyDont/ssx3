#include "common.h"
#include "ai/rider.h"
#include "ai/riderhandler.h"
#include "bx/bxutil.h"
#include "bx/math3d.h"
#include "bx/memnew.h"
#include "bx/memory.h"
#include "eefpu.h"
#include "main/game.h"
#include "main/ssxapp.h"
#include "minmax.h"
#include "pc_hook.h"
#include "render/ps2graphicsman.h"
#include "units.h"
#include "util/objectinterface.h"
#include "util/surfprop.h"
#include "visualfx/boardwakefx.h"
#include "visualfx/fxloader.h"
#include "visualfx/renderstateman.h"
#include "visualfx/visualeffectsman.h"

//100%
INCLUDE_ASM("visualfx/boardwakefx", cBoardWakeFX_cBoardWakeFX);
#ifdef SKIP_ASM
// EA's names. A turn is how hard the board digs in: from 0 to 1, by its angle to the way it goes and by the lean.
static const float kMaxBoardPressAllowed = 0.15f;
static const float kWakeLineSeperation = 50.0f;
static const float kBoardWakeGravity = -25.000002f;
static const float kBoardWakeDecayRate = 3.3333333f;
static const float kWakeUFactor = 0.5f;
static const float kBoardWakeDigFactor = 0.8f;
static const float kBoardWakeLeanFactor = 0.5f;
static const float kBaseMax = 0.25f;
static const float kTightTurnStart = 0.25f;
static const float kTightTurnGrowthRate = 2.7f;
static const float kTightTurnMinSpeed = 20.0f;          // km/h
static const float kTightTurnMax = 0.35f;
static const float kVeryTightTurnStart = 0.54f;
static const float kVeryTightTurnGrowthRate = 35.0f;
static const float kVeryTightTurnMinSpeed = 40.0f;      // km/h
static const float kVeryTightTurnMax = 4.5f;
static const float kWakeRandomnessRange = 0.25f;
static const float kUpdateTime = 1.0f / 60.0f;

cBoardWakeFX::cBoardWakeFX()
{
    mWakeLines = new ("WakeLines_cBoardWakeFX", 0, 0) tWakeLine[kMaxWakeNumLines];
    mWakeVerts[0] = new ("WakeVerts_cBoardWakeFX", 0, 0) tBoardWakeVertex[kMaxWakeLineSegs * kMaxWakeNumLines];
    for (int i = 1; i < kMaxWakeLineSegs; i++) {
        mWakeVerts[i] = mWakeVerts[0] + i * kMaxWakeNumLines;
    }
    mWakeLineSegs = -1;
    reset();
}
#endif

//100%
INCLUDE_ASM("visualfx/boardwakefx", _$_12cBoardWakeFX);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
cBoardWakeFX::~cBoardWakeFX()
{
    if (mWakeLines != 0) cMemMan_free(mWakeLines);
    if (mWakeVerts[0] != 0) cMemMan_free(mWakeVerts[0]);
}
#endif

//100%
INCLUDE_ASM("visualfx/boardwakefx", reset__12cBoardWakeFX);
#ifdef SKIP_ASM
// A player's wake is finer and longer than the computer riders'.
void cBoardWakeFX::reset()
{
    int oldLineSegs = mWakeLineSegs;
    if (mViewIndex >= 0) {
        mWakeLineSegs = kMaxWakeLineSegs;
        mWakeMaxNumLines = kMaxWakeNumLines;
        mWakeLife = 1.25f;
    } else {
        mWakeLineSegs = 4;
        mWakeMaxNumLines = 22;
        mWakeLife = 0.8f;
    }
    mGroundColour = tARGB(1.0f, 1.0f, 1.0f, 1.0f);
    mWakeRandomnessSeed = 0.0f;
    mNumWakeLines = 0;
    mCurrentWakeLine = 0;
    mWasSpraying = 0;
    mWakeLength = 0;
    mWakeParams.Clear();
    if (oldLineSegs != mWakeLineSegs) {
        for (int i = 0; i < kMaxWakeLineSegs; i++) {
            float v = 0.99f - (float)i * (0.98f / (float)(mWakeLineSegs - 1));
            for (int j = 0; j < kMaxWakeNumLines; j++) {
                mWakeVerts[i][j].u = 0.0f;
                mWakeVerts[i][j].v = v;
                mWakeVerts[i][j].one = 1.0f;
                mWakeVerts[i][j].w = 0;
            }
            mPreCalculatedGravityMultiplier[i] = (float)i / (float)(mWakeLineSegs - 1) * kBoardWakeGravity;
        }
    }
}
#endif

//100%
INCLUDE_ASM("visualfx/boardwakefx", update__12cBoardWakeFX);
#ifdef SKIP_ASM
// As functions, because retail loads each anew.
static inline float maxWakeSpeed() { return kph2cps(60.0f); }
static inline float minWakeSpeed() { return kph2cps(15.0f); }

// Moves the lines of snow in the air, then throws up a new one if the rider carves hard enough.
void cBoardWakeFX::update()
{
    const tSurfData* surface = SSXApp->Game->SurfPropCache->getSurfData(mSurfaceType);
    for (int i = 0; i < mNumWakeLines; i++) {
        int index = (mCurrentWakeLine + i) % mWakeMaxNumLines;
        tWakeLine* line = &mWakeLines[index];
        line->mAge += kUpdateTime;
        if (mWakeLife < line->mAge) {
            mNumWakeLines = i;
            break;
        }
        float growth =
            ((1.0f - MinOf(line->mAge * 20.0f, 1.0f)) * line->mExtraInitalVelocityFactor + 1.0f) * kUpdateTime;
        float fade = MaxOf(1.0f - line->mAge * kBoardWakeDecayRate, 0.0f);
        t4Vector drift = line->mAngleCorrection * fade * kUpdateTime;
        mWakeVerts[0][index].p += drift;
        for (int j = 1; j < mWakeLineSegs; j++) {
            mWakeVerts[j][index].p += line->mVel[j] * growth + drift;
            line->mVel[j].z += mPreCalculatedGravityMultiplier[j];
        }
    }

    float lean = -Lean.cur;
    float dig = AbsF(lean) * (1.0f - AbsF(Brake.cur));
    cWakeParams params;
    params.mUp = mGroundNormal;
    params.mForward = mAnimModel->getScaledBone(mBoneBoardChild).getXAxis();
    if (IsRidingFakie) {
        params.mForward = params.mForward * -1.0f;
    }
    t4Vector right = Vec3Cross(params.mForward, params.mUp);
    params.mSide = lean < 0.0f ? right * -1.0f : right;
    float speed = 0.0f <= MIN(maxWakeSpeed(), Vec4Length(mVelocity)) ? MIN(maxWakeSpeed(), Vec4Length(mVelocity))
                                                                     : 0.0f;
    params.mAlpha = surface->WakeAlpha;
    float direction = 1.0f;
    if (IsRidingFakie) {
        direction = -1.0f;
    }

    // From the edge that digs in, further back the more the rider leans backwards.
    float along = AbsF(TiltBwd.cur) * 118.0f + -40.0f;
    t4Vector pos = mAnimModel->getBonePosition(mBoneBoardChild)
                   + mAnimModel->getBone(mBoneBoardChild).getXAxis() * along * direction
                   + mAnimModel->getBone(mBoneBoardChild).getZAxis() * 15.0f * (lean < 0.0f ? -1.0f : 1.0f) * direction;
    t4Vector travel = Vec4Normalize(mVelocity);
    float turn = MinOf(AbsF(Vec4Dot(mGroundSide, travel)) * kBoardWakeDigFactor + dig * kBoardWakeLeanFactor, 1.0f);
    float base = bracket(0.0f, turn + turn, kBaseMax);
    float tight = 0.0f;
    if (kph2cps(kTightTurnMinSpeed) < speed) {
        tight = bracket(0.0f, (turn - kTightTurnStart) * kTightTurnGrowthRate, kTightTurnMax);
    }
    float veryTight = 0.0f;
    if (surface->HasVeryTightTurnWake && kph2cps(kVeryTightTurnMinSpeed) < speed) {
        veryTight = bracket(0.0f, (turn - kVeryTightTurnStart) * kVeryTightTurnGrowthRate, kVeryTightTurnMax);
    }
    params.mSpeed = speed * (base + tight) * surface->WakeSpeed;
    int spraying = 1;
    if (getMotionState() != MS_Ground || AbsF(BoardPressBal.cur) > kMaxBoardPressAllowed ||
        minWakeSpeed() > params.mSpeed || dig < 0.15f || params.mAlpha < 0.05f) {
        params.mSpeed = 0.0f;
        spraying = 0;
    }
    if (PC_HOOK_HANDLED(board_fx_off, static_cast<cRider*>(this))) // PC: Tricky's moving ground (pc/tracks)
        params.mSpeed = 0.0f, spraying = 0;

    if (mWasSpraying) {
        if (mLeanPositive ? lean < 0.0f : lean > 0.0f) {
            params.mSpeed = 0.0f;
            mWakeParams.mSpeed = 0.0f;
        }
        if (getMotionState() == MS_Ground) {
            mWakeParams.mUp = mWakeParams.mUp * 0.8f + params.mUp * 0.19999999f;
            mWakeParams.mSide = mWakeParams.mSide * 0.8f + params.mSide * 0.19999999f;
            mWakeParams.mForward = mWakeParams.mForward * 0.8f + params.mForward * 0.19999999f;
            mWakeParams.mAlpha = mWakeParams.mAlpha * 0.7f + params.mAlpha * 0.3f;
            mWakeParams.mSpeed = mWakeParams.mSpeed * 0.8f + params.mSpeed * 0.19999999f;
            if (mWakeParams.mAlpha > 0.05f && mWakeParams.mSpeed > kph2cps(2.0f)) {
                if (Vec4Length(pos - mLastWakePos) > kWakeLineSeperation) {
                    createSeg(surface, pos);
                    mLastWakePos = pos;
                }
                fillCurrentSeg(pos, params.mForward, veryTight);
            } else {
                mWakeParams.mAlpha = 0.0f;
                mWasSpraying = 0;
                fillCurrentSeg(pos, params.mForward, mWakeParams.mAlpha);
            }
        } else {
            mWakeParams.mAlpha = 0.0f;
            mWasSpraying = 0;
            fillCurrentSeg(pos, params.mForward, mWakeParams.mAlpha);
        }
    } else if (spraying) {
        // The first line is clear, so that the wake fades in from it.
        mWakeParams.mSpeed = 0.0f;
        mWakeParams.mForward = params.mForward;
        mWakeParams.mSide = params.mSide;
        mWakeParams.mUp = params.mUp;
        mLastWakePos = pos;
        mWakeLength = 0;
        mLeanPositive = 0.0f < lean;
        mWakeParams.mAlpha = 0.0f;
        createSeg(surface, pos);
        fillCurrentSeg(pos, params.mForward, 0.0f);
        mWakeParams.mAlpha = params.mAlpha;
        createSeg(surface, pos);
        fillCurrentSeg(pos, params.mForward, 0.0f);
        mWasSpraying = 1;
    }
}
#endif

//100%
INCLUDE_ASM("visualfx/boardwakefx", render__12cBoardWakeFX);
#ifdef SKIP_ASM
// Draws the wake, fading out towards its oldest line.
void cBoardWakeFX::render()
{
    if (cRenderToggles::m_DisableBoardWake != 0 || mNumWakeLines == 0) {
        return;
    }
    GrMan->PushDrawState();
    GrMan->SetDefaultDrawState();
    GrMan->SetTexture(GrMan->getEffectTexMap(kEffectTex_Wake), 0);
    GrMan->SetTextureClamp(GM_CLAMP_WRAPU_WRAPV, 0);
    GrMan->SetDepthMask(1);
    GrMan->SetPixelTest(GM_DEPTH_GREATER, GM_ATEST_NONE, 20);
    GrMan->SetAlphaSort(GM_SORT_TRANSLUCENT, 0);
    GrMan->SetDrawLayer(GM_DRAWLAYER_FX);
    GrMan->SetBlendMode(GM_SRCxSRC_ALPHA__DSTxONE_MINUS_SRC_ALPHA, 0);

    float alpha = 1.25f;
    int numLines = mNumWakeLines;
    int numDrawn = numLines;
    int over = numLines + 2;
    over -= mWakeMaxNumLines;       // the last two places of a full ring stay free
    if (over >= 1) numDrawn -= over;
    int last = (mCurrentWakeLine + numLines - 1) % mWakeMaxNumLines;
    float lifeLeft = (mWakeLife - mWakeLines[last].mAge) / mWakeLife;
    float endAlpha = 1.0f;
    if (lifeLeft <= 0.8f) endAlpha = lifeLeft * alpha;
    float alphaStep = (endAlpha - alpha) / (float)numLines;
    if (numDrawn >= 2) {
        GrMan->RenderBoardWake(mWakeVerts, mWakeLineSegs, mCurrentWakeLine, mWakeMaxNumLines, numDrawn, alpha,
                               alphaStep);
    }
    GrMan->PopDrawState();
}
#endif

//100%
INCLUDE_ASM("visualfx/boardwakefx", fillCurrentSeg__12cBoardWakeFXRC8t4VectorT1f);
#ifdef SKIP_ASM
// The current line starts at the board again, and with the wake's speed as it is now. Its points fly up and to the
// side, the higher ones faster.
void cBoardWakeFX::fillCurrentSeg(const t4Vector& pos, const t4Vector& forward, float extraInitialVelocity)
{
    float speed =
        mWakeParams.mSpeed * (perlinNoise(3, mWakeRandomnessSeed) * kWakeRandomnessRange + 1.0f);
    tWakeLine* line = &mWakeLines[mCurrentWakeLine];
    line->mAge = 0.0f;
    line->mVel[0] = t4vect_Zero;
    t4Vector straight = mWakeParams.mForward * -1.0f * Vec4Length(mVelocity);
    t4Vector back = mVelocity * -1.0f;
    line->mAngleCorrection = (straight - back) * 0.85f;
    for (int i = 0; i < mWakeLineSegs; i++) {
        float t = (float)i / (float)(mWakeLineSegs - 1);
        float tSquared = t * t;
        if (i == mWakeLineSegs - 1) {
            t *= 0.9f;
        }
        line->mVel[i] = (mWakeParams.mSide * tSquared * 0.75f + mWakeParams.mUp * t) * speed;
    }
    mWakeVerts[0][mCurrentWakeLine].p = pos - mGroundNormal * 5.0f;
    mWakeVerts[0][mCurrentWakeLine].a = (int)(mWakeParams.mAlpha * 128.0f);
    for (int j = 1; j < mWakeLineSegs; j++) {
        mWakeVerts[j][mCurrentWakeLine].p = mWakeVerts[0][mCurrentWakeLine].p;
        mWakeVerts[j][mCurrentWakeLine].a = mWakeVerts[0][mCurrentWakeLine].a;
    }
    line->mExtraInitalVelocityFactor = extraInitialVelocity;
}
#endif

//100%
INCLUDE_ASM("visualfx/boardwakefx", createSeg__12cBoardWakeFXPC9tSurfDataRC8t4Vector);
#ifdef SKIP_ASM
// Begins a new line, in the colour of the snow under the rider.
void cBoardWakeFX::createSeg(const tSurfData* surface, const t4Vector& pos)
{
    mWakeRandomnessSeed += 1.0f / 30.0f;
    if (mWakeRandomnessSeed >= 4.0f) {
        mWakeRandomnessSeed -= 4.0f;
    }
    if (mNumWakeLines < mWakeMaxNumLines) {
        mNumWakeLines++;
    }
    mCurrentWakeLine = (mCurrentWakeLine + mWakeMaxNumLines - 1) % mWakeMaxNumLines;
    tARGB colour = cRenderStateMan::m_state[getAIIndex()].m_colour;
    colour.A *= 2.0f;
    colour.R *= 2.0f;
    colour.G *= 2.0f;
    colour.B *= 2.0f;
    colour.R = bracket(0.0f, colour.R, 1.0f);
    colour.G = bracket(0.0f, colour.G, 1.0f);
    colour.B = bracket(0.0f, colour.B, 1.0f);
    colour.A = bracket(0.0f, colour.A, 1.0f);
    mGroundColour = colour;
    // The texture's coordinate runs on with the wake; whole repeats are taken off it.
    mWakeVerts[0][mCurrentWakeLine].u = (float)mWakeLength * kWakeUFactor;
    mWakeVerts[0][mCurrentWakeLine].u -=
        (float)(int)(mWakeVerts[0][mCurrentWakeLine].u * (1.0f / 64.0f)) * 64.0f + 32.0f;
    mWakeVerts[0][mCurrentWakeLine].r = (int)(mGroundColour.R * 128.0f);
    mWakeVerts[0][mCurrentWakeLine].g = (int)(mGroundColour.G * 128.0f);
    mWakeVerts[0][mCurrentWakeLine].b = (int)(mGroundColour.B * 128.0f);
    for (int i = 1; i < kMaxWakeLineSegs; i++) {
        mWakeVerts[i][mCurrentWakeLine].u = mWakeVerts[0][mCurrentWakeLine].u;
        mWakeVerts[i][mCurrentWakeLine].r = mWakeVerts[0][mCurrentWakeLine].r;
        mWakeVerts[i][mCurrentWakeLine].g = mWakeVerts[0][mCurrentWakeLine].g;
        mWakeVerts[i][mCurrentWakeLine].b = mWakeVerts[0][mCurrentWakeLine].b;
    }
    mWakeLength++;
}
#endif
