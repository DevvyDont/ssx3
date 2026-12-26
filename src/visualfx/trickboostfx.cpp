#include "common.h"
#include "ai/rider.h"
#include "ai/riderhandler.h"
#include "bx/math3d.h"
#include "render/2drender.h"
#include "render/playerlights.h"
#include "render/ps2graphicsman.h"
#include "visualfx/fxloader.h"
#include "visualfx/visualeffectsman.h"

//100%
INCLUDE_ASM("visualfx/trickboostfx", cTrickBoostFX_cTrickBoostFX);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
cTrickBoostFX::cTrickBoostFX()
{
    reset();
}
#endif

//100%
INCLUDE_ASM("visualfx/trickboostfx", _$_13cTrickBoostFX);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
cTrickBoostFX::~cTrickBoostFX()
{
}
#endif

//100%
INCLUDE_ASM("visualfx/trickboostfx", reset__13cTrickBoostFX);
#ifdef SKIP_ASM
void cTrickBoostFX::reset()
{
    mNumActiveBlurBuffers = 0;
    mCurrentBlurBuffer = 0;
}
#endif

//100%
INCLUDE_ASM("visualfx/trickboostfx", update__13cTrickBoostFX);
#ifdef SKIP_ASM
// While the trick power-up runs, lights the rider blue and, in the air, keeps where the board was in the last frames.
void cTrickBoostFX::update()
{
    float timeLeft = mPowerUpTrickTimer;
    if (cPowerUpFXToggles::m_TestTrickBoost != 0) timeLeft = 10.0f;
    if (0.0f < timeLeft) {
        mRiderHandler->BoardIsAdditive(true);
        tRGB colour(2.0f, 2.0f, 2.0f);
        mRiderHandler->AddDirectional(t4Vector(0.0f, 0.0f, 1.0f, 0.0f), colour);
    }
    if (0.0f < timeLeft && getMotionState() == MS_Air) {
        mCurrentBlurBuffer = (mCurrentBlurBuffer + kNumBlurBuffers - 1) % kNumBlurBuffers;
        mNumActiveBlurBuffers = MinOf(mNumActiveBlurBuffers + 1, (int)kNumBlurBuffers);
        t4Vector pos = mAnimModel->getBonePosition(mBoneBoardChild);
        t4Vector forward = mAnimModel->getBone(mBoneBoardChild).getXAxis();
        t4Vector side = mAnimModel->getBone(mBoneBoardChild).getZAxis();
        mConnectVertLeft = pos - side * 12.0f;
        mConnectVertRight = pos + side * 12.0f;
        mPositionBuffer[mCurrentBlurBuffer][0] = pos + forward * 70.0f - side * 18.0f;
        mPositionBuffer[mCurrentBlurBuffer][1] = pos + forward * 70.0f + side * 18.0f;
        mPositionBuffer[mCurrentBlurBuffer][2] = pos - forward * 70.0f + side * 18.0f;
        mPositionBuffer[mCurrentBlurBuffer][3] = pos - forward * 70.0f - side * 18.0f;
    } else {
        mNumActiveBlurBuffers = 0;
    }
}
#endif

//100%
INCLUDE_ASM("visualfx/trickboostfx", render__13cTrickBoostFX);
#ifdef SKIP_ASM
// Draws the smear the board leaves behind: a strip along each of its four edges, fading out towards the oldest. Those
// of the long edges begin at the board as it is now.
void cTrickBoostFX::render()
{
    if (mNumActiveBlurBuffers < 2) {
        return;
    }
    GrMan->PushDrawState();
    GrMan->SetDefaultDrawState();
    GrMan->SetTexture(GrMan->getEffectTexMap(kEffectTex_PowerSmear), 0);
    GrMan->SetTextureClamp(GM_CLAMP_CLAMPU_CLAMPV, 0);
    GrMan->SetPixelTest(GM_DEPTH_GREATER, GM_ATEST_NONE, 20);
    GrMan->SetAlphaSort(GM_SORT_TRANSLUCENT, 0);
    GrMan->SetDrawLayer(GM_DRAWLAYER_FX);
    GrMan->SetBlendMode(GM_SRCxSRC_ALPHA__DSTxONE, 0);
    GrMan->SetDepthMask(1);

    tBxVertex verts[4][2 * kNumBlurBuffers + 1];
    int counts[4];
    for (int k = 3; k >= 0; k--) {
        counts[k] = 0;
    }
    tARGB colour(1.0f, 1.0f, 1.0f, 1.0f);
    SetVertex(verts[1][counts[1]++], 0.5f, 0.0f, colour, mConnectVertRight);
    SetVertex(verts[3][counts[3]++], 0.5f, 0.0f, colour, mConnectVertLeft);
    for (int i = 0; i < mNumActiveBlurBuffers; i++) {
        int buffer = (mCurrentBlurBuffer + i) % kNumBlurBuffers;
        colour.A = 0.5f;
        colour.R = 0.5f;
        colour.G = 0.5f;
        colour.B = 0.5f;
        float v = 1.0f - (float)i / (float)(mNumActiveBlurBuffers - 1);
        SetVertex(verts[0][counts[0]++], 0.0f, v, colour, mPositionBuffer[buffer][0]);
        SetVertex(verts[0][counts[0]++], 1.0f, v, colour, mPositionBuffer[buffer][1]);
        SetVertex(verts[1][counts[1]++], 1.0f, v, colour, mPositionBuffer[buffer][1]);
        SetVertex(verts[1][counts[1]++], 0.0f, v, colour, mPositionBuffer[buffer][2]);
        SetVertex(verts[2][counts[2]++], 0.0f, v, colour, mPositionBuffer[buffer][2]);
        SetVertex(verts[2][counts[2]++], 1.0f, v, colour, mPositionBuffer[buffer][3]);
        SetVertex(verts[3][counts[3]++], 1.0f, v, colour, mPositionBuffer[buffer][3]);
        SetVertex(verts[3][counts[3]++], 0.0f, v, colour, mPositionBuffer[buffer][0]);
    }
    for (int k = 0; k < 4; k++) {
        GrMan->RenderTriStrip(counts[k], verts[k], 0);
    }
    GrMan->PopDrawState();
}
#endif
