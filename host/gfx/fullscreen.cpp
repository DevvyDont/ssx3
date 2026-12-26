/**
 * @file fullscreen.cpp
 * The full-screen passes (round S7; docs/port/RENDERER3D.md §5 and "S7 results"): depth fog, light glow, screen tint
 * and the lens flares' depth test, queued at the PS2's layer splits.
 *
 * cPS2DeferManager::buildDmaChains cuts the sorted buckets at draw layers 6 and 9. After layers 0-5 it runs
 * queueDepthFogPass per view; after layers 6-8 the DMA thread calls the lens manager's frame callback (its depth
 * reads), then queueLightGlowPass and queueScreenTintPass run per view; layers 9 and up (movies, 2D) follow. The
 * settings come from the game's tweak globals (cDepthFog_m_*, cScreenTint_m_*, cLightGlow_m_*), copied per view by
 * UpdateFullScreenEffects; RenderFullScreenEffects records each view's screen matrix and scissor. This file builds
 * the same decisions and tables on the CPU and leaves the pixel work to the back ends (sGfxPass).
 */

#include <string.h>

#include "pcgraphicsman.h"
#include "gfxslots.h"
#include "nullfactories.h"
#include "../plat/hostlog.h"

extern int cDepthFog_m_Enable;
extern int cDepthFog_m_OverrideWP;
extern float cDepthFog_m_NearPlane;
extern float cDepthFog_m_FarPlane;
extern int cDepthFog_m_Exponent;
extern float cDepthFog_m_Density;
extern float cDepthFog_m_Colour[4];             // a, r, g, b
extern int cScreenTint_m_Enable;
extern int cScreenTint_m_OverrideWP;
extern float cScreenTint_m_ColourR, cScreenTint_m_ColourG, cScreenTint_m_ColourB;
extern float cScreenTint_m_FillR, cScreenTint_m_FillG, cScreenTint_m_FillB;
extern int cLightGlow_m_Enable;
extern int cLightGlow_m_OverrideWP;
extern int cLightGlow_m_PS2CaptureSize;
extern float cLightGlow_m_PS2MinIntensity, cLightGlow_m_PS2ModIntensity, cLightGlow_m_PS2CopyIntensity;
extern float cLightGlow_m_PS2FrameSrcScale, cLightGlow_m_PS2FrameDstScale;
extern float cLightGlow_m_PS2IntensityTex0, cLightGlow_m_PS2IntensityTex1;
extern float cLightGlow_m_PS2IntensityTex2, cLightGlow_m_PS2IntensityTex3;
extern float cLightGlow_m_PS2JitterTex;
extern int cSnowfallToggles_m_EnableTest;          // round S9: the snowfall debug test (SSX3_SNOW_TEST)
extern float cSnowfallToggles_m_TestSnowIntensity, cSnowfallToggles_m_SnowFluffItensity;
extern float cSnowfallToggles_m_TestFlakeSize;
extern "C" float cRenderStateMan_SnowIntensity(int i);
extern "C" float cRenderStateMan_SnowFluffItensity(int i);
extern "C" float cRenderStateMan_FlakeSize(int i);

namespace {

/** The PS2's exp: its Taylor polynomial to x^7 (cPS2GraphicsMan::buildDepthFogTable's constants). */
float ExpTaylor(float x)
{
    float t = (((x * 0.0001984127302421257f + 0.0013888890389353037f) * x + 0.008333333767950535f) * x
               + 0.0416666679084301f) * x + 0.1666666716337204f;
    t = t * x + 0.5f;
    return (t * x + 1.0f) * x + 1.0f;
}

/** The GS depth >> 8 of view distance @p d through screen matrix @p m (cPS2GraphicsMan::buildDepthFogTable), clamped to 0..255. */
int FogIndex(const t4Matrix& m, float d)
{
    float z = d * m.row[2].z + m.row[3].z;
    float w = d * m.row[2].w + m.row[3].w;
    int i = (int)(z * (1.0f / w)) >> 8;
    return i < 0 ? 0 : (i > 0xFF ? 0xFF : i);
}

/** The layer (draw-state word 2 bits 5-9) a sorted draw was bucketed by. */
int DrawLayer(const sGfxDraw& d)
{
    return (int)((d.mSortState[2] & 0x3E0u) >> 5);
}

/** A GS colour channel from a tweak value: (int)(v * 127.5), as the pass builders convert. */
int Gs(float v)
{
    return (int)(v * 127.5f);
}

}  // namespace

/**
 * copyDepthFog, copyScreenTint and copyLightGlow for view @p view: the tweak globals into the view's entries
 * (cPS2GraphicsMan::UpdateFullScreenEffects; also each pass's OverrideWP refresh).
 */
void cPCGraphicsMan::copyFxSettings(int view)
{
    sFxView& v = mFxViews[view];
    v.mFogNear = cDepthFog_m_NearPlane;
    v.mFogFar = cDepthFog_m_FarPlane;
    v.mFogMode = cDepthFog_m_Exponent;
    v.mFogDensity = cDepthFog_m_Density;
    memcpy(v.mFogColour, cDepthFog_m_Colour, sizeof v.mFogColour);
    const float tint[6] = {cScreenTint_m_ColourR, cScreenTint_m_ColourG, cScreenTint_m_ColourB,
                           cScreenTint_m_FillR, cScreenTint_m_FillG, cScreenTint_m_FillB};
    memcpy(v.mTint, tint, sizeof v.mTint);
    const float glow[7] = {cLightGlow_m_PS2MinIntensity, cLightGlow_m_PS2ModIntensity, cLightGlow_m_PS2CopyIntensity,
                           cLightGlow_m_PS2FrameSrcScale, cLightGlow_m_PS2FrameDstScale,
                           cLightGlow_m_PS2IntensityTex2, cLightGlow_m_PS2IntensityTex3};
    memcpy(v.mGlow, glow, sizeof v.mGlow);
}

/** Slot 115: the view's effect settings from the tweak globals (cPS2VisualEffectsMan's per-view update calls it). */
void cPCGraphicsMan::UpdateFullScreenEffects(int view)
{
    cNullGraphicsMan::UpdateFullScreenEffects(view);
    if (view >= 0 && view < 2)
        copyFxSettings(view);
    // debug: "flakes[,fluffs[,size]]" turns on the snowfall menu's test with these ratios (flakes x 500, fluffs x 6
    // per box) and flake size, in place of the world painter's (cSnowFall::update reads them each frame)
    if (const char* t = GfxGetEnv("SSX3_SNOW_TEST")) {
        float v[3] = {0.0f, 0.0f, cSnowfallToggles_m_TestFlakeSize};
        for (int k = 0; k < 3 && t && *t; k++) {
            float x = 0.0f, scale = 0.0f;     // a plain decimal (stdlib.h's sys/types.h clashes with common.h)
            for (; (*t >= '0' && *t <= '9') || *t == '.'; t++) {
                if (*t == '.')
                    scale = 1.0f;
                else if (scale > 0.0f)
                    x += (float)(*t - '0') * (scale *= 0.1f);
                else
                    x = x * 10.0f + (float)(*t - '0');
            }
            v[k] = x;
            t = *t == ',' ? t + 1 : 0;
        }
        cSnowfallToggles_m_EnableTest = 1;
        cSnowfallToggles_m_TestSnowIntensity = v[0];
        cSnowfallToggles_m_SnowFluffItensity = v[1];
        cSnowfallToggles_m_TestFlakeSize = v[2];
    }
}

/**
 * Slot 116 (cPS2GraphicsMan::RenderFullScreenEffects): records view @p view's screen matrix and scissor and makes the
 * passes run for views 0 .. @p view. cGame::render calls it with -1 first (no views; the PS2 then writes the
 * matrix one entry before the array, a retail slip the host does not copy).
 */
void cPCGraphicsMan::RenderFullScreenEffects(int view)
{
    cNullGraphicsMan::RenderFullScreenEffects(view);
    mRaceViews = 1;                             // round S8: cGame::render's frame (the next one may go Hor+)
    if (view >= 0 && view < 2) {
        updateMatrices();
        mFxViews[view].mScreen = mViewport.mProj.mScreenMatrix;
        memcpy(mFxViews[view].mScissor, mViewport.mScissor, sizeof mFxViews[view].mScissor);
    }
    mFxNumViews = view + 1 < 0 ? 0 : (view + 1 > 2 ? 2 : view + 1);
}

/**
 * queueDepthFogPass's decisions and cPS2GraphicsMan::buildDepthFogTable's table for view @p view: the GS depths >> 8 of the fog's near and
 * far distances (zn, zf), then per index i < zn the alpha (0x80 = no fog): linear ((max(i, zf) - zf) << 7) /
 * (zn - zf + 1), exp / exp2 of density * 0.1 * (zn - max(i, zf) + 1) / (zn - zf + 1); 0x80 from zn up.
 * @return 1 when the pass runs
 */
int cPCGraphicsMan::fogPass(int view, sGfxPass* pass)
{
    if (!cDepthFog_m_Enable || !GfxFxEnabled(kGfxFxFog))
        return 0;
    if (cDepthFog_m_OverrideWP)
        copyFxSettings(view);
    const sFxView& v = mFxViews[view];
    if (v.mFogDensity == 0.0f && v.mFogMode != 0)
        return 0;
    int zn = FogIndex(v.mScreen, v.mFogNear);
    int zf = FogIndex(v.mScreen, v.mFogFar);
    int range = zn - zf + 1;
    if (range <= 0)
        range = 1;
    float inv = 1.0f / (float)range;
    pass->mKind = kGfxPassDepthFog;
    for (int c = 0; c < 3; c++)
        pass->mFogColour[c] = (int)(v.mFogColour[1 + c] * 255.0f) & 0xFF;
    for (int i = 0; i < 0x100; i++) {
        int a = 0x80;
        if (i < zn) {
            int k = i > zf ? i : zf;
            if (v.mFogMode == 0) {
                a = ((k - zf) << 7) / range;
                a = a < 0 ? 0 : (a > 0x80 ? 0x80 : a);
            } else {
                float x = v.mFogDensity * 0.1f * (float)(zn - k + 1) * inv;
                float e = ExpTaylor(v.mFogMode == 1 ? -x : -(x * x));
                e = e < 0.0f ? 0.0f : (e > 1.0f ? 1.0f : e);
                a = (int)(e * 128.0f);
            }
        }
        pass->mFogAlpha[i] = (unsigned char)a;
    }
    return 1;
}

/** queueLightGlowPass's settings for view @p view. @return 1 when the pass runs (some level is added) */
int cPCGraphicsMan::glowPass(int view, sGfxPass* pass)
{
    if (!cLightGlow_m_Enable || !GfxFxEnabled(kGfxFxGlow))
        return 0;
    if (cLightGlow_m_OverrideWP)
        copyFxSettings(view);
    const float* g = mFxViews[view].mGlow;
    pass->mGlowAlpha[0] = Gs(cLightGlow_m_PS2IntensityTex0);
    pass->mGlowAlpha[1] = Gs(cLightGlow_m_PS2IntensityTex1);
    pass->mGlowAlpha[2] = Gs(g[5]);
    pass->mGlowAlpha[3] = Gs(g[6]);
    const char* force = GfxGetEnv("SSX3_FX_GLOW");     // debug: the four strengths in GS units, "a0,a1,a2,a3"
    for (int k = 0; force && k < 4; k++) {
        int v = 0;
        for (; *force >= '0' && *force <= '9'; force++)
            v = v * 10 + (*force - '0');
        pass->mGlowAlpha[k] = v;
        force = *force == ',' ? force + 1 : 0;
    }
    if (!pass->mGlowAlpha[0] && !pass->mGlowAlpha[1] && !pass->mGlowAlpha[2] && !pass->mGlowAlpha[3])
        return 0;
    int size = cLightGlow_m_PS2CaptureSize;
    pass->mKind = kGfxPassLightGlow;
    pass->mGlowSize = 1 << (size < 5 ? 5 : (size > 9 ? 9 : size));
    pass->mGlowSrcScale = Gs(g[3]);
    pass->mGlowMinGrey = Gs(g[0]);
    pass->mGlowMod = Gs(cLightGlow_m_PS2ModIntensity);     // the global, not the entry (as the PS2)
    pass->mGlowCopy = (int)(g[2] * 127.5f / 4.0f);         // queueOffsetBlur: intensity / passes per tap
    pass->mGlowDstScale = Gs(g[4]);
    pass->mGlowJitter = (float)(int)(cLightGlow_m_PS2JitterTex * 16.0f) / 16.0f;
    return 1;
}

/** queueScreenTintPass / cPS2GraphicsMan::writeScreenTint's settings for view @p view. @return 1 unless neutral (or off) */
int cPCGraphicsMan::tintPass(int view, sGfxPass* pass)
{
    if (!cScreenTint_m_Enable || !GfxFxEnabled(kGfxFxTint))
        return 0;
    if (cScreenTint_m_OverrideWP)
        copyFxSettings(view);
    const float* t = mFxViews[view].mTint;
    if (t[0] == 1.0f && t[1] == 1.0f && t[2] == 1.0f && t[3] == 0.0f && t[4] == 0.0f && t[5] == 0.0f)
        return 0;
    pass->mKind = kGfxPassScreenTint;
    for (int c = 0; c < 3; c++) {
        pass->mTintColour[c] = Gs(t[c]) & 0xFF;
        int f = Gs(t[3 + c]);
        pass->mTintFill[c] = f > 0 ? f & 0xFF : 0;
    }
    if (pass->mTintFill[0] <= 0 && pass->mTintFill[1] <= 0 && pass->mTintFill[2] <= 0)
        pass->mTintFill[0] = pass->mTintFill[1] = pass->mTintFill[2] = 0;
    return 1;
}

/**
 * Puts the frame's full-screen passes into the sorted draw list where cPS2DeferManager::buildDmaChains runs them:
 * depth fog per view before the first draw of layer 6 or up; the lens depth reads, then glow and tint per view,
 * before the first of layer 9 or up (the end of the list when there is none). A frame without draws gets none.
 * Called by DrawFrame after GfxDrawListSortLikePs2. The PS2 runs the lens callback here too (SampleLens).
 */
void cPCGraphicsMan::queuePasses()
{
    if (mLensFxCallback && GfxFxEnabled(kGfxFxLens))
        ((void (*)(void*))mLensFxCallback)(mLensFxParam);  // cLensFxMan::_drawFrameCallBack: the halos' depth reads
    if (!mList.mNumDraws)
        return;
    int split6 = 0;
    while (split6 < mList.mNumDraws && DrawLayer(mList.mDraws[split6]) < 6)
        split6++;
    int split9 = split6;
    while (split9 < mList.mNumDraws && DrawLayer(mList.mDraws[split9]) < 9)
        split9++;
    for (int k = 0; k < mFxNumViews; k++) {
        sGfxPass p;
        memset(&p, 0, sizeof p);
        memcpy(p.mRect, mFxViews[k].mScissor, sizeof p.mRect);
        if (fogPass(k, &p) && GfxDrawListInsertPass(&mList, p, split6))
            split6++, split9++;
    }
    if (mList.mNumZSamples) {
        sGfxPass p;
        memset(&p, 0, sizeof p);
        p.mKind = kGfxPassZSamples;
        if (GfxDrawListInsertPass(&mList, p, split9))
            split9++;
    }
    for (int pass = 0; pass < 2; pass++) {
        for (int k = 0; k < mFxNumViews; k++) {
            sGfxPass p;
            memset(&p, 0, sizeof p);
            memcpy(p.mRect, mFxViews[k].mScissor, sizeof p.mRect);
            int on = pass == 0 ? glowPass(k, &p) : tintPass(k, &p);
            if (on && GfxDrawListInsertPass(&mList, p, split9))
                split9++;
        }
    }
    if (mFxLog > 0 && mList.mFrame % mFxLog == 0) {
        const sFxView& v = mFxViews[0];
        HostLog("gfx", "fx frame %d: views %d fog %d/%d near %.0f far %.0f mode %d dens %.3f col %.2f %.2f %.2f"
                " tint %d/%d %.3f %.3f %.3f + %.3f %.3f %.3f glow %d/%d size %d min %.3f mod %.3f copy %.3f src"
                " %.3f dst %.3f tex %.3f %.3f %.3f %.3f jit %.3f zs %d", mList.mFrame, mFxNumViews,
                cDepthFog_m_Enable, cDepthFog_m_OverrideWP, v.mFogNear, v.mFogFar, v.mFogMode, v.mFogDensity,
                v.mFogColour[1], v.mFogColour[2], v.mFogColour[3], cScreenTint_m_Enable, cScreenTint_m_OverrideWP,
                v.mTint[0], v.mTint[1], v.mTint[2], v.mTint[3], v.mTint[4], v.mTint[5], cLightGlow_m_Enable,
                cLightGlow_m_OverrideWP, cLightGlow_m_PS2CaptureSize, v.mGlow[0], cLightGlow_m_PS2ModIntensity,
                v.mGlow[2], v.mGlow[3], v.mGlow[4], cLightGlow_m_PS2IntensityTex0, cLightGlow_m_PS2IntensityTex1,
                v.mGlow[5], v.mGlow[6], cLightGlow_m_PS2JitterTex, mList.mNumZSamples);
        if (mFxNumViews > 0)        // the world painter's queries exist once a race renders views
            HostLog("gfx", "fx frame %d: snow %.3f fluff %.3f size %.3f test %d: %d boxes, %d sprites", mList.mFrame,
                cRenderStateMan_SnowIntensity(6), cRenderStateMan_SnowFluffItensity(6), cRenderStateMan_FlakeSize(6),
                cSnowfallToggles_m_EnableTest, mStats.mEmitters[3], mStats.mParticleQuads);
    }
}

/** GfxSetZSampleHook's function: @p ctx is the cPCGraphicsMan. */
int cPCGraphicsMan::ZSampleHook(void* ctx, cHalo* halo, float* visibility)
{
    return ((cPCGraphicsMan*)ctx)->zSample(halo, visibility);
}

namespace {
/**
 * Online rollback (round N0A4): the depth answers each drawn frame's halos read, by (frame, halo), so a re-simulated
 * frame's dropped render (sDiscard) reads what its first run read. The back end's newest answer belongs to a later
 * frame by then, and the lens flares integrate their answers over frames (the D3D11 pictures differed after rollbacks).
 */
struct sZAnswer {
    int mFrame;
    const void* mKey;
    int mOk, mVisible, mTotal;
};
enum { kZAnswers = 32768 };                 // a power of two: some hundred halos a frame over the ring's frames
sZAnswer* sZAnswers;

sZAnswer& ZAnswerSlot(int frame, const void* key)
{
    unsigned int h = ((unsigned int)frame * 2654435761u) ^ ((unsigned int)(unsigned long)key * 40503u);
    for (unsigned int k = 0;; k++) {    // linear probing over a few slots, else the home slot is overwritten
        sZAnswer& a = sZAnswers[(h + k) & (kZAnswers - 1)];
        if (k == 8 || (a.mFrame == frame && a.mKey == key) || !a.mKey)
            return k == 8 ? sZAnswers[h & (kZAnswers - 1)] : a;
    }
}
} // namespace

/**
 * The back end's depth answer for halo @p key (ZSampleResult), recorded by frame in a drawn frame and replayed in a
 * dropped one (online rollback: the record of its first run; the back end's when there is none).
 */
int cPCGraphicsMan::zAnswer(const void* key, int* visible, int* total)
{
    if (!sZAnswers)
        sZAnswers = new sZAnswer[kZAnswers]();     // (the host heap: outside the rollback set)
    sZAnswer& a = ZAnswerSlot(mFrameCount, key);
    if (sDiscard && a.mFrame == mFrameCount && a.mKey == key) {
        *visible = a.mVisible;
        *total = a.mTotal;
        return a.mOk;
    }
    int ok = mBackend->ZSampleResult(key, visible, total);
    if (!sDiscard) {
        a.mFrame = mFrameCount;
        a.mKey = key;
        a.mOk = ok;
        a.mVisible = ok ? *visible : 0;
        a.mTotal = ok ? *total : 0;
    }
    return ok;
}

/**
 * cPS2LensFxMan::sampleZBuffer on the PC: queues this frame's read of the halo's sample rectangle (mZSRect cut to
 * mZRect, against mZDist) and answers from the newest read of the same halo that has come back (a frame or more
 * old; the PS2's is the frame being drawn): the visible fraction when the read covered all of mZRect, else
 * max((visible - area / 2) / (area / 2), 0). Halos are keyed by their record (mpHalo; the sun by its cHalo).
 * @return 1, or 0 while no read has come back (SampleLens then keeps the halo's last value)
 */
int cPCGraphicsMan::zSample(cHalo* halo, float* visibility)
{
    int zx0 = (int)halo->mZRect.X, zy0 = (int)halo->mZRect.Y, zw = (int)halo->mZRect.W, zh = (int)halo->mZRect.H;
    int sx0 = (int)halo->mZSRect.X, sy0 = (int)halo->mZSRect.Y;
    int sx1 = sx0 + (int)halo->mZSRect.W, sy1 = sy0 + (int)halo->mZSRect.H;
    sGfxZSample s;
    s.mKey = halo->mpHalo ? (const void*)halo->mpHalo : (const void*)halo;
    s.mRect[0] = sx0 > zx0 ? sx0 : zx0;
    s.mRect[1] = sy0 > zy0 ? sy0 : zy0;
    s.mRect[2] = (sx1 < zx0 + zw ? sx1 : zx0 + zw) - s.mRect[0];
    s.mRect[3] = (sy1 < zy0 + zh ? sy1 : zy0 + zh) - s.mRect[1];
    float zd = halo->mZDist;
    s.mZ = zd <= 0.0f ? 0u : (zd >= 4294967040.0f ? 0xFFFFFFFFu : (unsigned int)zd);
    if (s.mRect[2] > 0 && s.mRect[3] > 0)
        GfxDrawListAddZSample(&mList, s);
    int visible = 0, total = 0;
    if (!zAnswer(s.mKey, &visible, &total))
        return 0;
    float area = halo->mZRect.W * halo->mZRect.H;
    float fraction;
    if ((float)total == area && total > 0) {
        fraction = (float)visible / (float)total;
    } else {
        float half = area * 0.5f;
        fraction = half > 0.0f ? ((float)visible - half) / half : 0.0f;
        fraction = fraction > 0.0f ? fraction : 0.0f;
    }
    *visibility = fraction;
    return 1;
}
