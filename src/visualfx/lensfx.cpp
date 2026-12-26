#include "common.h"
#include "bx/bxutil.h"
#include "bx/math3d.h"
#include "render/ps2graphicsman.h"
#include "visualfx/fxloader.h"
#include "visualfx/lensfx.h"
#include "world/instancerecord.h"

#ifdef SKIP_ASM
// EA's names; units.
static const float kLensSmallRadius = 100.0f;
static const float kLensMediumRadius = 180.0f;
static const float kLensLargeRadius = 350.0f;
// How far in front of a light the depth must be free.
static const float kLensSmallZOffset = 80.0f;
static const float kLensMediumZOffset = 100.0f;
static const float kLensLargeZOffset = 200.0f;
#endif

//100%
INCLUDE_ASM("visualfx/lensfx", getHaloRadius__10cLensFxMani);
#ifdef SKIP_ASM
float cLensFxMan::getHaloRadius(int type)
{
    switch (type) {
    case tHaloRecord::kHaloType_Medium:
        return kLensMediumRadius;
    case tHaloRecord::kHaloType_Small:
        return kLensSmallRadius;
    case tHaloRecord::kHaloType_Large:
        return kLensLargeRadius;
    }
    return 0.0f;
}
#endif

//100%
INCLUDE_ASM("visualfx/lensfx", __5cHalo);
#ifdef SKIP_ASM
cHalo::cHalo()
{
}
#endif

//100%
INCLUDE_ASM("visualfx/lensfx", Render__10cLightHaloi);
#ifdef SKIP_ASM
// Draws the halo in its light's colour, over everything if its depth was looked at: how much of it is to be seen is
// then in its alpha.
void cLightHalo::Render(int idx)
{
    if (!mbOnScreen) {
        return;
    }
    t3Vector light = !as3Vector(mpHalo->m_fvColor);
    tARGB colour;
    colour.R = light.x;
    colour.G = light.y;
    colour.B = light.z;
    cPS2GraphicsMan* gfx = cGraphicsMan_TheGraphicsMan;
    if (mbRequestZSample) {
        colour.A = mpHalo->m_fOcclude[idx];
        gfx->SetPixelTest(GM_DEPTH_ALWAYS, GM_ATEST_NONE, 20);
    } else {
        colour.A = 1.0f;
        gfx->SetPixelTest(GM_DEPTH_GREATER_EQUAL, GM_ATEST_NONE, 20);
    }
    if (colour.A <= 0.0f) {
        return;
    }
    float radius = 0.0f;
    switch (mpHalo->m_iFlags & tHaloRecord::kHaloType_Mask) {
    case tHaloRecord::kHaloType_Medium:
        gfx->SetTexture(gfx->getEffectTexMap(kEffectTex_SmallHalo), 0);
        radius = kLensMediumRadius;
        break;
    case tHaloRecord::kHaloType_Small:
        gfx->SetTexture(gfx->getEffectTexMap(kEffectTex_MediumHalo), 0);
        radius = kLensSmallRadius;
        break;
    case tHaloRecord::kHaloType_Large:
        gfx->SetTexture(gfx->getEffectTexMap(kEffectTex_SmallHalo), 0);
        radius = kLensLargeRadius;
        break;
    }
    gfx->DrawRotatedSprite(t4Vector(as3Vector(mpHalo->m_fvWorldPos), 1.0f), t2Vector(radius, radius),
                           t2Vector(0.0f, 0.0f), t2Vector(1.0f, 1.0f), colour, mAngle, 2);
}
#endif

//100%
INCLUDE_ASM("visualfx/lensfx", Process__10cLightHaloR9tViewInfo);
#ifdef SKIP_ASM
static inline int clamp(int value, int min, int max)
{
    return value < min ? min : (value > max ? max : value);
}

// From peak3project's fork (github.com/peak3project/ssx3).
// Finds the halo on the screen, and the square around it whose depth SampleLens will look at: the smaller, the further
// away the light is.
void cLightHalo::Process(tViewInfo& viewInfo)
{
    cPS2GraphicsMan* gfx = cGraphicsMan_TheGraphicsMan;
    t4Vector position(as3Vector(mpHalo->m_fvWorldPos), 1.0f);
    if (gfx->GetOutCode(position)) {
        mbOnScreen = 0;
        mbRequestZSample = 0;
    } else {
        mbOnScreen = 1;
        t4Vector screen = gfx->GetScreenCoord(position);
        float nearness = screen.z * (1.0f / 16777215.0f);
        if (nearness <= 0.005f) {
            return;
        }
        int width = (int)(nearness * 800.0f);
        int height = (int)(nearness * 400.0f);
        mbRequestZSample = 1;
        width = clamp(width, 1, 16);
        height = clamp(height, 1, 8);
        mZRect.X = screen.x - (float)(width >> 1);
        mZRect.Y = screen.y - (float)(height >> 1);
        mZRect.W = (float)width;
        mZRect.H = (float)height;
        mZSRect.X = screen.x - 8.0f;
        mZSRect.Y = screen.y - 4.0f;
        mZSRect.W = 16.0f;
        mZSRect.H = 8.0f;
        mZSRect.X = bracket(0.0f, mZSRect.X, viewInfo.mViewRect.X + viewInfo.mViewRect.W - mZSRect.W);
        mZSRect.Y = bracket(0.0f, mZSRect.Y, viewInfo.mViewRect.Y + viewInfo.mViewRect.H - mZSRect.H);
        float zOffset = 0.0f;
        switch (mpHalo->m_iFlags & tHaloRecord::kHaloType_Mask) {
        case tHaloRecord::kHaloType_Medium:
            zOffset = kLensMediumZOffset;
            break;
        case tHaloRecord::kHaloType_Small:
            zOffset = kLensSmallZOffset;
            break;
        case tHaloRecord::kHaloType_Large:
            zOffset = kLensLargeZOffset;
            break;
        }
        t3Vector forward(viewInfo.mViewMat.row[0].z, viewInfo.mViewMat.row[1].z, viewInfo.mViewMat.row[2].z);
        t4Vector inFront = position - t4Vector(forward * zOffset, 0.0f);
        t4Vector inFrontOnScreen = gfx->GetScreenCoord(inFront);
        mZDist = inFrontOnScreen.z;
        // Turns by a quarter each way from the middle of the screen to its sides.
        float side = screen.x - viewInfo.mViewRect.X;
        side = (side + side) / viewInfo.mViewRect.W - 1.0f;
        mAngle = side * (3.1415927f * 0.5f);
    }
}
#endif

//100%
INCLUDE_ASM("visualfx/lensfx", __10cLensFxMan);
#ifdef SKIP_ASM
cLensFxMan::cLensFxMan()
{
    mbLocked = 1;
    for (int buffer = 0; buffer < 1; buffer++) {
        mNumHalo[buffer][0] = 0;
        mNumHalo[buffer][1] = 0;
    }
    cGraphicsMan_TheGraphicsMan->SetLensFXCallBack((void*)_drawFrameCallBack, this);
    mbDrawSun = 1;
}
#endif

//100%
INCLUDE_ASM("visualfx/lensfx", Reset__10cLensFxMani);
#ifdef SKIP_ASM
void cLensFxMan::Reset(int i)
{
    mNumHalo[0][i] = 0;
}
#endif

//100%
INCLUDE_ASM("visualfx/lensfx", AddHalo__10cLensFxManP11tHaloRecordi);
#ifdef SKIP_ASM
void cLensFxMan::AddHalo(tHaloRecord* haloRecord, int i)
{
    int n = mNumHalo[0][i];
    mLightHalo[0][i][n].mpHalo = haloRecord;
    mLightHalo[0][i][n].mbOnScreen = 0;
    mLightHalo[0][i][n].mbRequestZSample = 0;
    mLightHalo[0][i][n].mAngle = 0.0f;
    mNumHalo[0][i]++;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("visualfx/lensfx", AddLightHalos__10cLensFxManPCP11tHaloRecordiii);
#ifdef SKIP_ASM
void cLensFxMan::AddLightHalos(tHaloRecord* const* halos, int count, int clip, int i)
{
    for (int n = 0; n < count; n++) {
        AddHalo(halos[n], i);
    }
}
#endif

//100%
INCLUDE_ASM("visualfx/lensfx", _$_10cLensFxMan);
#ifdef SKIP_ASM
cLensFxMan::~cLensFxMan()
{
    cGraphicsMan_TheGraphicsMan->SetLensFXCallBack(0, 0);
    mbDrawSun = 0;
}
#endif

//100%
INCLUDE_ASM("visualfx/lensfx", render__10cLensFxMani);
#ifdef SKIP_ASM
void cLensFxMan::render(int i)
{
    ProcessLens(i);
    DrawLens(i);
}
#endif

//100%
INCLUDE_ASM("visualfx/lensfx", _drawFrameCallBack__10cLensFxManPv);
#ifdef SKIP_ASM
void cLensFxMan::_drawFrameCallBack(void* data)
{
    ((cLensFxMan*)data)->SampleLens();
}
#endif

//100%
INCLUDE_ASM("visualfx/lensfx", SampleLens__10cLensFxMan);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
// Looks at the finished picture's depth: how much of the sun and of each halo is behind something.
// The arrays have a first dimension for two buffers, but only one of them is left. Without a sample retail takes the
// other one's value, and so reads past the arrays; the PC keeps the last value.
void cLensFxMan::SampleLens()
{
    if (mbLocked) {
        return;
    }
    int bufferId = 0;
    if (mbDrawSun) {
        for (int view = 0; view < mNumViews; view++) {
#ifndef HOST
            int lastBufferId = !bufferId;
#endif /* !HOST */
            if (mSunHalo[bufferId][view].mbRequestZSample) {
                float visibility = 0.0f;
                if (sampleZBuffer(&mSunHalo[bufferId][view], &visibility)) {
                    mSunHalo[bufferId][view].mfOcclude = visibility;
                }
#ifndef HOST
                else {
                    mSunHalo[bufferId][view].mfOcclude = mSunHalo[lastBufferId][view].mfOcclude;
                }
#endif /* !HOST */
            }
        }
    }
    for (int view = 0; view < mNumViews; view++) {
#ifndef HOST
        int lastBufferId = !bufferId;
#endif /* !HOST */
        for (int i = 0; i < mNumHalo[bufferId][view]; i++) {
            if (mLightHalo[bufferId][view][i].mbRequestZSample) {
                float visibility = 0.0f;
                if (sampleZBuffer(&mLightHalo[bufferId][view][i], &visibility)) {
                    mLightHalo[bufferId][view][i].mpHalo->m_fOcclude[view] = visibility;
                }
#ifndef HOST
                else {
                    mLightHalo[bufferId][view][i].mpHalo->m_fOcclude[view] =
                        mLightHalo[lastBufferId][view][i].mpHalo->m_fOcclude[view];
                }
#endif /* !HOST */
            }
        }
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("visualfx/lensfx", ProcessLens__10cLensFxMani);
#ifdef SKIP_ASM
void cLensFxMan::ProcessLens(int idx)
{
    cPS2GraphicsMan* gfx = cGraphicsMan_TheGraphicsMan;
    mViewInfo.mViewRect = gfx->GetViewportWindow();
    Mat4CopyVolatile(&mViewInfo.mViewMat, gfx->GetView());
    gfx->GetViewportPerspective(mViewInfo.mFOV, mViewInfo.mZNear, mViewInfo.mZFar);
    int bufferId = 0;
    mSunHalo[bufferId][idx].Process(mViewInfo, idx);
    for (int i = 0; i < mNumHalo[bufferId][idx]; i++) {
        mLightHalo[bufferId][idx][i].Process(mViewInfo);
    }
}
#endif

//100%
INCLUDE_ASM("visualfx/lensfx", DrawLens__10cLensFxMani);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
void cLensFxMan::DrawLens(int i)
{
    int bufferId = 0;
    if (mbDrawSun) {
        mSunHalo[bufferId][i].Render(mViewInfo, i);
    }
    beginDrawFrame();
    for (int n = 0; n < mNumHalo[bufferId][i]; n++) {
        if (mLightHalo[bufferId][i][n].mbOnScreen) {
            mLightHalo[bufferId][i][n].Render(i);
        }
    }
    endDrawFrame();
}
#endif

//100%
INCLUDE_ASM("visualfx/lensfx", beginDrawFrame__10cLensFxMan);
#ifdef SKIP_ASM
void cLensFxMan::beginDrawFrame()
{
    cPS2GraphicsMan* gfx = cGraphicsMan_TheGraphicsMan;
    gfx->PushDrawState();
    gfx->SetDefaultDrawState();
    gfx->SetDepthMask(1);
    gfx->SetAlphaSort(GM_SORT_TRANSLUCENT, 0);
    gfx->SetBlendMode(GM_SRCxSRC_ALPHA__DSTxONE, 0);
    gfx->SetDrawLayer(GM_DRAWLAYER_FX);
}
#endif

//100%
INCLUDE_ASM("visualfx/lensfx", endDrawFrame__10cLensFxMan);
#ifdef SKIP_ASM
void cLensFxMan::endDrawFrame()
{
    GrMan->PopDrawState();
}
#endif
