#include "common.h"
#include "pc_hook.h"
#include "ai/ai.h"
#include "ai/rider.h"
#include "ai/riderhandler.h"
#include "bx/math3d.h"
#include "bx/memnew.h"
#include "bx/memory.h"
#include "render/2drender.h"
#include "render/ps2graphicsman.h"
#include "visualfx/fxloader.h"
#include "visualfx/visualeffectsman.h"

//100%
INCLUDE_ASM("visualfx/airstreamer", cAirStreamerFX_cAirStreamerFX);
#ifdef SKIP_ASM
// The ribbons in units: their width, wider while the trick power-up runs, and how far apart they are.
static const float kAirStreamWidth = 15.0f;
static const float kTrickBoostWidth = 37.5f;
static const float kAirStreamMaxAlpha = 0.3f;
static const float kAirStreamBoardLen = 180.0f;
// How much of the rider's own movement the ribbons are carried along with.
static const float kAirStreamOffsetFade = 0.7f;

// From peak3project's fork (github.com/peak3project/ssx3).
cAirStreamerFX::cAirStreamerFX()
{
    StreamBuf = new ("cAirStreamerFX", 0, 0) tAirStreamerSeg[kNumStreamerSegs];
    reset();
}
#endif

//100%
INCLUDE_ASM("visualfx/airstreamer", _$_14cAirStreamerFX);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
cAirStreamerFX::~cAirStreamerFX()
{
    if (StreamBuf != 0) cMemMan_free(StreamBuf);
}
#endif

//100%
INCLUDE_ASM("visualfx/airstreamer", reset__14cAirStreamerFX);
#ifdef SKIP_ASM
void cAirStreamerFX::reset()
{
    int maxSegments = (mViewIndex >= 0) ? kNumStreamerSegs : 18;    // shorter for a rider nobody plays
    mVOffset = 0.0f;
    StreamBufHead = 0;
    StreamBufLen = 0;
    mMaxStreamerSegments = maxSegments;
}
#endif

//100%
INCLUDE_ASM("visualfx/airstreamer", update__14cAirStreamerFX);
#ifdef SKIP_ASM
static inline int approachZero(int n, int step)
{
    return n > step ? n - step : (n > -step - 1 ? 0 : n + step);
}

// In the air the ribbons grow at the two ends of the board; after a landing they run out from their old ends.
void cAirStreamerFX::update()
{
    if (getMotionState() == MS_Air) {
        t4Vector hips = mAnimModel->getBonePosition(mBoneHips);
        t4Vector board = mAnimModel->getBonePosition(mBoneBoardChild);
        t4Vector boardAxis = mAnimModel->getScaledBone(mBoneBoardChild).getXAxis();
        t4Vector base = board - hips * kAirStreamOffsetFade;
        StreamBuf[StreamBufHead].l = base + boardAxis * (kAirStreamBoardLen * 0.5f);
        StreamBuf[StreamBufHead].r = base - boardAxis * (kAirStreamBoardLen * 0.5f);
        if ((AITick() & 1) == 0) {
            int last = StreamBufHead;
            StreamBufHead = last + 1;
            StreamBufHead %= kNumStreamerSegs;
            if (StreamBufLen < mMaxStreamerSegments) StreamBufLen++;
            StreamBuf[StreamBufHead] = StreamBuf[last];
        }
    } else {
        StreamBufLen = approachZero(StreamBufLen, 2);
    }
    mVOffset -= Vec4Length(mVelocity) * (1.0f / 6000.0f);
    if (mVOffset < 0.0f) mVOffset += 1.0f;
    if (mVOffset > 1.0f) mVOffset -= 1.0f;
}
#endif

//100%
INCLUDE_ASM("visualfx/airstreamer", render__14cAirStreamerFX);
#ifdef SKIP_ASM
// Draws the two ribbons, fading out towards their ends.
void cAirStreamerFX::render()
{
    if (StreamBufLen < 2) {
        return;
    }
    GrMan->PushDrawState();
    GrMan->SetDefaultDrawState();
    int trickBoost = 0;
    float maxAlpha = kAirStreamMaxAlpha;
    float vStart = 0.0f;
    if (cPowerUpFXToggles::m_TestTrickBoost != 0 || 0.0f < mPowerUpTrickTimer) {
        trickBoost = 1;
        maxAlpha = 1.0f;
        GrMan->SetTexture(GrMan->getEffectTexMap(kEffectTex_PurpleRibbon), 0);
        GrMan->SetTextureClamp(GM_CLAMP_WRAPU_WRAPV, 0);
        vStart = mVOffset;
    } else {
        GrMan->SetTextureClamp(GM_CLAMP_CLAMPU_CLAMPV, 0);
        GrMan->SetTexture(GrMan->getEffectTexMap(kEffectTex_Streamer), 0);
    }
    GrMan->SetDepthMask(1);
    GrMan->SetPixelTest(GM_DEPTH_GREATER, GM_ATEST_NONE, 20);
    GrMan->SetAlphaSort(GM_SORT_OPAQUE, 0);
    GrMan->SetDrawLayer(GM_DRAWLAYER_SCREENFX);
    GrMan->SetBlendMode(GM_SRCxSRC_ALPHA__DSTxONE, 0);

    tBxVertex left[2 * kNumStreamerSegs + 2];
    tBxVertex right[2 * kNumStreamerSegs + 2];
    float v = vStart;
    float invLengthSq = 1.0f / (float)((mMaxStreamerSegments - 1) * (mMaxStreamerSegments - 1));
    t4Vector offset = kAirStreamOffsetFade * mAnimModel->getBonePosition(mBoneHips);
    float dv = 1.0f / (float)StreamBufLen;
    float age = 0.0f;
    int numVertices = 0;
    tARGB colour(1.0f, 1.0f, 1.0f, 1.0f);
    t4Vector l;
    t4Vector r;
    t4Vector boardUp = mAnimModel->getScaledBone(mBoneBoardChild).getZAxis();
    float width = kAirStreamWidth;
    if (trickBoost) {
        float tint = glowTint;
        colour = tARGB(1.0f, tint, tint, tint);
        width = kTrickBoostWidth;
    }
    t4Vector half = width * 0.5f * boardUp;
    int seg = StreamBufHead;
    int k = 0;
    for (int i = 0; i < StreamBufLen; i++) {
        if (seg < 0) {
            seg = kNumStreamerSegs - 1;
        }
        colour.A = maxAlpha * (1.0f - age * age * invLengthSq);
        if (colour.A < 0.0f) {
            colour.A = 0.0f;
        }
        l = StreamBuf[seg].l + offset;
        r = StreamBuf[seg].r + offset;
        SetVertex(left[k], 0.0f, v, colour, l - half);
        SetVertex(right[k], 0.0f, v, colour, r - half);
        k++;
        SetVertex(left[k], 1.0f, v, colour, l + half);
        SetVertex(right[k], 1.0f, v, colour, r + half);
        k++;
        v += dv;
        numVertices += 2;
        seg--;
        age += 1.0f;
    }
    if (PC_HOOK_HANDLED(air_trail, static_cast<cRider*>(this), numVertices, left, right, trickBoost))
        numVertices = 0;    // PC: the player's coloured trail is drawn in their place (pc/trails.cpp)
    GrMan->RenderTriStrip(numVertices, left, 0);
    GrMan->RenderTriStrip(numVertices, right, 0);
    GrMan->PopDrawState();
}
#endif
