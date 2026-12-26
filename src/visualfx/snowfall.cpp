#include "common.h"
#include "ai/ai.h"
#include "bx/appman.h"
#include "bx/bxutil.h"
#include "bx/math3d.h"
#include "bx/mathconst.h"
#include "bx/matrixvu.h"
#include "bx/memman.h"
#include "bx/memnew.h"
#include "bx/memory.h"
#include "camera/camera.h"
#include "main/game.h"
#include "main/gameviewman.h"
#include "main/ssxapp.h"
#include "object/flagnode.h"
#include "render/ps2graphicsman.h"
#include "render/ps2packet.h"
#include "units.h"
#include "visualfx/fxloader.h"
#include "visualfx/fxrand.h"
#include "visualfx/renderstateman.h"
#include "visualfx/snowbox.h"
#include "visualfx/snowfall.h"
#include "visualfx/splashfx.h"
#include "visualfx/visualeffectsman.h"

//100%
INCLUDE_ASM("visualfx/snowfall", __8cSnowBoxiiffff);
#ifdef SKIP_ASM
static const float kMinTimeToWindChange = 1.0f;     // seconds
static const float kMaxTimeToWindChange = 5.0f;
static const float kMaxWindScaleFlakes = 500.0f;

cSnowBox::cSnowBox(int viewNum, int snowBoxType, float boxScale, float flakeSize, float opacity, float gravity)
    : mViewNum(viewNum), mSnowBoxType(snowBoxType), mNumFlakes(0), mBoxScale(boxScale), mWindScale(0.0f),
      mFlakeSize(flakeSize), mOpacity(opacity), mGravity(gravity), mOffset(0.0f, 0.0f, 0.0f, 1.0f),
      mWindNext(0.0f, 0.0f, 0.0f, 0.0f), mWindLast(0.0f, 0.0f, 0.0f, 0.0f), mCurrentTimeToWindChange(0.0f),
      mTotalTimeToWindChange(0.0f), mColourR(1.0f), mColourG(1.0f), mColourB(1.0f), mResetWind(1)
{
    mRandSeed = BXrand();
    mRandSeed2 = BXrand();
    mRandSeed3 = BXrand();
    mBoxMatrix = t4mat_Identity;
    mBoxMatrix = mBoxMatrix.scale(t4Vector(mBoxScale, mBoxScale, mBoxScale, 1.0f));
    mOffset = t4Vector(0.0f, 0.0f, 0.0f, 1.0f);
}
#endif

//100%
INCLUDE_ASM("visualfx/snowfall", resetWind__8cSnowBox);
#ifdef SKIP_ASM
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
cSnowBox::~cSnowBox()
{
}
#endif

//100%
INCLUDE_ASM("visualfx/snowfall", update__8cSnowBoxRC31tWorldPainterSnowfallParameters);
#ifdef SKIP_ASM
// From the table, 512 steps a turn.
static inline void sincos(float angle, float& sine, float& cosine)
{
    int i = (int)(angle * 81.48733f) & 0x1FF;
    sine = cSinCosTable_gSinCosTable[i];
    cosine = cSinCosTable_gSinCosTable[i + 0x80];
}

// The box repeats: brings a coordinate back to within half a box of its middle.
static inline void BringIntoRange(float& value, float range)
{
    if (value > range * 0.5f) {
        float boxes = value / range;
        value = (boxes - (float)(int)boxes) * range - range;
    } else if (value < -(range * 0.5f)) {
        float boxes = value / range;
        value = (boxes - (float)(int)boxes) * range + range;
    }
}

// Takes on the settings and moves the box with the wind, which changes every few seconds from one direction and
// strength to the next; how much it does is chance (the flurries).
void cSnowBox::update(const tWorldPainterSnowfallParameters& params)
{
    switch (mSnowBoxType) {
    case eSnowBoxFlake:
        mOpacity = params.mFlakeColourA;
        mColourR = params.mFlakeColourR;
        mColourG = params.mFlakeColourG;
        mColourB = params.mFlakeColourB;
        mNumFlakes = (int)(params.mFlakeRatio * 500.0f);
        mWindScale = params.mFlakeWindRatio * kMaxWindScaleFlakes;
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
        sincos(deg2rad(params.mWindRotation), windSin, windCos);
        t4Vector windBaseRotated(mWindScale * windCos, mWindScale * windSin, 0.0f, 0.0f);
        t4Vector windBaseFlurries(
            windBaseRotated.x * (1.0f - params.mSnowFlurries) +
                params.mSnowFlurries * FXRand(-mWindScale, mWindScale),
            windBaseRotated.y * (1.0f - params.mSnowFlurries) +
                params.mSnowFlurries * FXRand(-mWindScale, mWindScale),
            params.mSnowFlurries * FXRand(-mWindScale, mWindScale), 0.0f);
        mWindNext = windBaseFlurries;
        mCurrentTimeToWindChange = mTotalTimeToWindChange = FXRand(kMinTimeToWindChange, kMaxTimeToWindChange);
        if (mResetWind) {
            mWindLast = mWindNext;
            mResetWind = 0;
        }
    }
    windBlend = mCurrentTimeToWindChange / mTotalTimeToWindChange;
    mOffset += (mWindNext * (1.0f - windBlend) + mWindLast * windBlend) * kTimeDiff;
    mOffset += mGravity * params.mGravityMultiplier * kTimeDiff * t4vect_ZAxis;
    x = mOffset.x;
    y = mOffset.y;
    z = mOffset.z;
    BringIntoRange(x, mBoxScale);
    BringIntoRange(y, mBoxScale);
    BringIntoRange(z, mBoxScale);
    mOffset = t4Vector(x, y, z, 1.0f);
}
#endif

//100%
INCLUDE_ASM("visualfx/snowfall", updateForCameraPosition__8cSnowBoxRC8t4Vector);
#ifdef SKIP_ASM
// The box stays with the camera, so the snow in it moves the other way.
void cSnowBox::updateForCameraPosition(const t4Vector& delta)
{
    mOffset -= delta;
    float x = mOffset.x;
    float y = mOffset.y;
    float z = mOffset.z;
    BringIntoRange(x, mBoxScale);
    BringIntoRange(y, mBoxScale);
    BringIntoRange(z, mBoxScale);
    mOffset = t4Vector(x, y, z, 1.0f);
}
#endif

//100%
INCLUDE_ASM("visualfx/snowfall", render__8cSnowBoxR8t4Matrixfff);
#ifdef SKIP_ASM
// PORT: v += axis and v -= axis. The operators would let the compiler merge the constant's address into the load; for a
// quadword it does as retail did.
static inline void add(t4Vector& v, const quadword& axis)
{
#if EE_INLINE_ASM
    __asm__(
        "lqc2      $vf3, %0\n"
        "lqc2      $vf4, %1\n"
        "vadd.xyzw $vf5, $vf3, $vf4\n"
        "sqc2      $vf5, %0\n"
        : "+m"(v)
        : "m"(axis)
        : "memory");
#else
    v += (const t4Vector&)axis;
#endif /* EE_INLINE_ASM */
}

static inline void subtract(t4Vector& v, const quadword& axis)
{
#if EE_INLINE_ASM
    __asm__(
        "lqc2      $vf3, %0\n"
        "lqc2      $vf4, %1\n"
        "vsub.xyzw $vf5, $vf3, $vf4\n"
        "sqc2      $vf5, %0\n"
        : "+m"(v)
        : "m"(axis)
        : "memory");
#else
    v -= (const t4Vector&)axis;
#endif /* EE_INLINE_ASM */
}

// The box's matrix, then the snow's. (t4MatrixVU's operator makes one copy less than retail does here.)
static inline t4MatrixVU boxToWorld(const t4Matrix& snowMatrix, const cSnowBox* box)
{
    t4MatrixVU result;
    t4Matrix* to = &result;
    Mat4MulVolatile(to, &snowMatrix, &box->mBoxMatrix);
    return result;
}

void cSnowBox::render(t4Matrix& snowMatrix, float x, float y, float z)
{
    if (mNumFlakes == 0) {
        return;
    }
    float maxX = x + 1.0f;
    float maxY = y + 1.0f;
    float maxZ = z + 1.0f;
    tSnowBoxData data;
    data.mSnowBoxToWorldMatrix = boxToWorld(snowMatrix, this);
    data.mParticleOffset = mOffset / mBoxScale;
    data.mNumFlakes = mNumFlakes;
    data.mRandSeed = mRandSeed;
    data.mRandSeed2 = mRandSeed2;
    data.mRandSeed3 = mRandSeed3;
    data.mFlakeSize = mFlakeSize;
    data.mBoxScale = mBoxScale;
    data.mMinX = x;
    data.mMinY = y;
    data.mMinZ = z;
    data.mMaxX = maxX;
    data.mMaxY = maxY;
    data.mMaxZ = maxZ;
    data.mColour = t4Vector(mColourR * 128.0f, mColourG * 128.0f, mColourB * 128.0f, mOpacity * 128.0f);
    if (data.mParticleOffset.x < x + -0.5f) add(data.mParticleOffset, (const quadword&)t4vect_XAxis);
    if (maxX + 0.5f < data.mParticleOffset.x) subtract(data.mParticleOffset, (const quadword&)t4vect_XAxis);
    if (data.mParticleOffset.y < y + -0.5f) add(data.mParticleOffset, (const quadword&)t4vect_YAxis);
    if (maxY + 0.5f < data.mParticleOffset.y) subtract(data.mParticleOffset, (const quadword&)t4vect_YAxis);
    if (data.mParticleOffset.z < z + -0.5f) add(data.mParticleOffset, (const quadword&)t4vect_ZAxis);
    if (maxZ + 0.5f < data.mParticleOffset.z) subtract(data.mParticleOffset, (const quadword&)t4vect_ZAxis);
    data.mParticleOffset -= t4Vector(1.5f, 1.5f, 1.5f, 0.0f);
    switch (mSnowBoxType) {
    case eSnowBoxFlake:
        GrMan->RenderSnowBoxFlakes(data);
        break;
    case eSnowBoxFluff:
        GrMan->RenderSnowBoxFluffs(data);
        break;
    }
}
#endif

//100%
INCLUDE_ASM("visualfx/snowfall", __9cSnowFalli);
#ifdef SKIP_ASM
// Four boxes of flakes and two of fluff, a veil of snow in the wind, for each view.
cSnowFall::cSnowFall(int bucket) : cObjNode(bucket)
{
    cMemMan_validate();
    for (int i = kMaxNumSnowBoxes - 1; i >= 0; i--) {
        mSnowBoxes[i] = 0;
    }
    for (int j = 0; j < 2; j++) {
        mLastCameraPosition[j] = t4Vector(0.0f, 0.0f, 0.0f, 1.0f);
    }
    mSnowBoxes[0] = new ("SnowBox", 0, 0) cSnowBox(0, eSnowBoxFlake, 1500.0f, 3.0f, 1.0f, -200.0f);
    mSnowBoxes[1] = new ("SnowBox", 0, 0) cSnowBox(0, eSnowBoxFlake, 1500.0f, 3.0f, 1.0f, -200.0f);
    mSnowBoxes[2] = new ("SnowBox", 0, 0) cSnowBox(0, eSnowBoxFlake, 2000.0f, 3.0f, 1.0f, -200.0f);
    mSnowBoxes[3] = new ("SnowBox", 0, 0) cSnowBox(0, eSnowBoxFlake, 3000.0f, 3.0f, 1.0f, -200.0f);
    mSnowBoxes[4] = new ("SnowBox", 0, 0) cSnowBox(0, eSnowBoxFluff, 2000.0f, 600.0f, 0.06f, -100.0f);
    mSnowBoxes[5] = new ("SnowBox", 0, 0) cSnowBox(0, eSnowBoxFluff, 2000.0f, 600.0f, 0.06f, -100.0f);
    if (SSXApp->Game->AI->NumberOfPlayersAllocated >= 2) {
        mSnowBoxes[6] = new ("SnowBox", 0, 0) cSnowBox(1, eSnowBoxFlake, 1500.0f, 3.0f, 1.0f, -200.0f);
        mSnowBoxes[7] = new ("SnowBox", 0, 0) cSnowBox(1, eSnowBoxFlake, 1500.0f, 3.0f, 1.0f, -200.0f);
        mSnowBoxes[8] = new ("SnowBox", 0, 0) cSnowBox(1, eSnowBoxFlake, 2000.0f, 3.0f, 1.0f, -200.0f);
        mSnowBoxes[9] = new ("SnowBox", 0, 0) cSnowBox(1, eSnowBoxFlake, 3000.0f, 3.0f, 1.0f, -200.0f);
        mSnowBoxes[10] = new ("SnowBox", 0, 0) cSnowBox(1, eSnowBoxFluff, 2000.0f, 600.0f, 0.06f, -100.0f);
        mSnowBoxes[11] = new ("SnowBox", 0, 0) cSnowBox(1, eSnowBoxFluff, 2000.0f, 600.0f, 0.06f, -100.0f);
    }
    cMemMan_validate();
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("visualfx/snowfall", _$_9cSnowFall);
#ifdef SKIP_ASM
cSnowFall::~cSnowFall()
{
    cMemMan_validate();
    for (int i = 0; i < kMaxNumSnowBoxes; i++) {
        delete mSnowBoxes[i];
    }
    cMemMan_validate();
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("visualfx/snowfall", update__9cSnowFall);
#ifdef SKIP_ASM
// Collects each view's settings, from the world's (or the debug menu's), and hands them to its boxes.
void cSnowFall::update()
{
    tWorldPainterSnowfallParameters params[2];
    for (unsigned int i = 0; i < SSXApp->Game->ViewMan->m_uiNumView; i++) {
        if (cSnowfallToggles::EnableTest() != 0) {
            params[i].mFlakeRatio = cSnowfallToggles::TestSnowIntensity();
            params[i].mFlakeWindRatio = cSnowfallToggles::TestWindIntensity();
            params[i].mFluffRatio = cSnowfallToggles::SnowFluffItensity();
            params[i].mFluffWindRatio = cSnowfallToggles::SnowFluffWindIntensity();
            params[i].mFlakeSize = cSnowfallToggles::TestFlakeSize();
            params[i].mWindRotation = cSnowfallToggles::TestWindRotation();
            params[i].mSnowFlurries = cSnowfallToggles::TestSnowFlurries();
            params[i].mGravityMultiplier = cSnowfallToggles::SnowGravityMultiplier();
            params[i].mFlakeColourA = cSnowfallToggles::SnowFlakeColour().A;
            params[i].mFlakeColourR = cSnowfallToggles::SnowFlakeColour().R;
            params[i].mFlakeColourG = cSnowfallToggles::SnowFlakeColour().G;
            params[i].mFlakeColourB = cSnowfallToggles::SnowFlakeColour().B;
            params[i].mFluffColourA = cSnowfallToggles::SnowFluffColour().A;
            params[i].mFluffColourR = cSnowfallToggles::SnowFluffColour().R;
            params[i].mFluffColourG = cSnowfallToggles::SnowFluffColour().G;
            params[i].mFluffColourB = cSnowfallToggles::SnowFluffColour().B;
        } else {
            int camera = (i == 0) ? eRSCamera0 : eRSCamera1;
            params[i].mFlakeRatio = cRenderStateMan::SnowIntensity(camera);
            params[i].mFlakeWindRatio = cRenderStateMan::WindIntensity(camera);
            params[i].mFluffRatio = cRenderStateMan::SnowFluffItensity(camera);
            params[i].mFluffWindRatio = cRenderStateMan::SnowFluffWindIntensity(camera);
            params[i].mFlakeSize = cRenderStateMan::FlakeSize(camera);
            params[i].mWindRotation = cRenderStateMan::WindRotation(camera);
            params[i].mSnowFlurries = cRenderStateMan::SnowFlurries(camera);
            params[i].mGravityMultiplier = cRenderStateMan::SnowGravityMultiplier(camera);
            params[i].mFlakeColourA = cRenderStateMan::SnowFlakeColourA(camera);
            params[i].mFlakeColourR = cRenderStateMan::SnowFlakeColourR(camera);
            params[i].mFlakeColourG = cRenderStateMan::SnowFlakeColourG(camera);
            params[i].mFlakeColourB = cRenderStateMan::SnowFlakeColourB(camera);
            params[i].mFluffColourA = cRenderStateMan::SnowFluffColourA(camera);
            params[i].mFluffColourR = cRenderStateMan::SnowFluffColourR(camera);
            params[i].mFluffColourG = cRenderStateMan::SnowFluffColourG(camera);
            params[i].mFluffColourB = cRenderStateMan::SnowFluffColourB(camera);
        }
        SSXApp->Game->getSplashManager(i)->ReportSnowfall(params[i].mFlakeRatio);
    }
    for (int i = 0; i < kMaxNumSnowBoxes; i++) {
        if (mSnowBoxes[i] != 0) {
            mSnowBoxes[i]->update(params[mSnowBoxes[i]->mViewNum]);
        }
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("visualfx/snowfall", render__9cSnowFall);
#ifdef SKIP_ASM
// Draws the current view's boxes around the camera, most of each in front of it.
void cSnowFall::render()
{
    if (cRenderToggles::m_DisableSnowFall != 0) {
        return;
    }
    int view = SSXApp->Game->ViewMan->getCurrentViewNum();
    t4Vector position = SSXApp->Game->ViewMan->getCurrentView()->Pose.P;
    t4Vector delta = position - mLastCameraPosition[view];
    mLastCameraPosition[view] = position;
    cPS2GraphicsMan* gfx = cGraphicsMan_TheGraphicsMan;
    gfx->PushDrawState();
    gfx->SetDefaultDrawState();
    gfx->SetDepthMask(1);
    gfx->SetDrawLayer(GM_DRAWLAYER_FX);
    if (cSnowfallToggles::m_TestAdditive[0] != 0) {
        gfx->SetBlendMode(GM_SRCxSRC_ALPHA__DSTxONE, 0);
    } else {
        gfx->SetBlendMode(GM_SRCxSRC_ALPHA__DSTxONE_MINUS_SRC_ALPHA, 0);
    }
    gfx->SetAlphaSort(GM_SORT_TRANSLUCENT, 0);
    gfx->SetTexture(gfx->getEffectTexMap(kEffectTex_Snowfall), 0);
    t4MatrixVU snowMatrix;
    snowMatrix = *gfx->GetView();
    snowMatrix.row[3] = t4vect_Origin;
    t4Vector direction = SSXApp->Game->ViewMan->getCurrentView()->Direction;
    float x = direction.x * 0.6f + -0.5f;
    float y = direction.y * 0.6f + -0.5f;
    float z = direction.z * 0.6f + -0.5f;
    for (int i = 0; i < kMaxNumSnowBoxes; i++) {
        if (mSnowBoxes[i] != 0 && mSnowBoxes[i]->mViewNum == view) {
            mSnowBoxes[i]->updateForCameraPosition(delta);
            mSnowBoxes[i]->render(snowMatrix, x, y, z);
        }
    }
    gfx->PopDrawState();
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("visualfx/snowfall", readFromReplayFrame__9cSnowFallP14cBxReplayFrame);
#ifdef SKIP_ASM
// The replay has nothing for the snow; the wind starts anew.
void cSnowFall::readFromReplayFrame(cBxReplayFrame*)
{
    for (int i = 0; i < kMaxNumSnowBoxes; i++) {
        if (mSnowBoxes[i] != 0) {
            mSnowBoxes[i]->resetWind();
        }
    }
}
#endif
