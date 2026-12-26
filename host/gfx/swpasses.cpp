/**
 * @file swpasses.cpp
 * The software back end's full-screen passes (round S7; gfxdraw.h sGfxPass, RENDERER3D.md "S7 results"): the PS2's
 * GS steps on the frame bytes, each integer step floored as the GS does ((A - B) * C >> 7, COLCLAMP).
 */

#include <pthread.h>
#include <stdlib.h>
#include <string.h>

#include "swbackend.h"

/**
 * Round R1: the depth answers' table (mZResults): written by the picture that read them (the render thread with
 * render_thread = 1) and read by the game's render on main (ZSampleResult), which so never waits for a picture.
 */
static pthread_mutex_t gZLock = PTHREAD_MUTEX_INITIALIZER;

namespace {

/** v >> 7 rounded toward minus infinity (the GS's arithmetic shift of a signed blend term). */
inline int Shr7(int v)
{
    return v >= 0 ? v >> 7 : -((-v + 127) >> 7);
}

inline int Clamp255(int v)
{
    return v < 0 ? 0 : (v > 255 ? 255 : v);
}

/**
 * A bilinear GS read of an RGBA8 image (@p stride texels a row) at texel position (@p x, @p y) (texel k covers k ..
 * k + 1), clamped to the region [@p x0, @p x1] x [@p y0, @p y1] (REGION_CLAMP). @p out: R, G, B.
 */
void Bilinear(const unsigned char* img, int stride, float x, float y, int x0, int y0, int x1, int y1, int out[3])
{
    float fx = x - 0.5f, fy = y - 0.5f;
    int ix = fx < 0.0f ? (int)fx - 1 : (int)fx, iy = fy < 0.0f ? (int)fy - 1 : (int)fy;
    float ax = fx - (float)ix, ay = fy - (float)iy;
    int xs[2] = {ix, ix + 1}, ys[2] = {iy, iy + 1};
    for (int k = 0; k < 2; k++) {
        xs[k] = xs[k] < x0 ? x0 : (xs[k] > x1 ? x1 : xs[k]);
        ys[k] = ys[k] < y0 ? y0 : (ys[k] > y1 ? y1 : ys[k]);
    }
    const unsigned char* p00 = img + 4 * (ys[0] * stride + xs[0]);
    const unsigned char* p10 = img + 4 * (ys[0] * stride + xs[1]);
    const unsigned char* p01 = img + 4 * (ys[1] * stride + xs[0]);
    const unsigned char* p11 = img + 4 * (ys[1] * stride + xs[1]);
    for (int c = 0; c < 3; c++) {
        float top = p00[c] + (p10[c] - p00[c]) * ax;
        float bot = p01[c] + (p11[c] - p01[c]) * ax;
        out[c] = (int)(top + (bot - top) * ay + 0.5f);
    }
}

/** The pass's rectangle as the PS2 covers it (w / 32 strips of 32 pixels), cut to the screen: x0, y0, x1, y1 (excl). */
void PassArea(const sGfxPass& pass, int strips, int a[4])
{
    int w = strips ? pass.mRect[2] / 32 * 32 : pass.mRect[2];
    a[0] = pass.mRect[0] < 0 ? 0 : pass.mRect[0];
    a[1] = pass.mRect[1] < 0 ? 0 : pass.mRect[1];
    a[2] = pass.mRect[0] + w > kGfxScreenWidth ? kGfxScreenWidth : pass.mRect[0] + w;
    a[3] = pass.mRect[1] + pass.mRect[3] > kGfxScreenHeight ? kGfxScreenHeight : pass.mRect[1] + pass.mRect[3];
}

}  // namespace

/** Runs one full-screen pass on the frame being rasterized. */
void cGfxSoftwareBackend::runPass(const sGfxDrawList& list, const sGfxPass& pass)
{
    switch (pass.mKind) {
    case kGfxPassDepthFog:
        fogPass(pass);
        break;
    case kGfxPassZSamples:
        zSamples(list);
        break;
    case kGfxPassLightGlow:
        glowPass(pass);
        break;
    case kGfxPassScreenTint:
        tintPass(pass);
        break;
    }
}

/**
 * Depth fog (cPS2GraphicsMan::writeDepthFog): where the GS depth is below 0xFFFF (its sprite at Z 0xFFFF with ZTST GREATER), the
 * table's alpha for Z >> 8 blends the frame toward the fog colour: ((Cd - fog) * A >> 7) + fog. Frame alpha kept.
 */
void cGfxSoftwareBackend::fogPass(const sGfxPass& pass)
{
    int a[4];
    PassArea(pass, 1, a);
    for (int y = a[1]; y < a[3]; y++) {
        for (int x = a[0]; x < a[2]; x++) {
            int i = y * kGfxScreenWidth + x;
            int z = (int)(mDepth[i] * 16777215.0f + 0.5f);
            if (z >= 0xFFFF)
                continue;
            int alpha = pass.mFogAlpha[z >> 8];
            unsigned char* p = mFrame + 4 * i;
            for (int c = 0; c < 3; c++)
                p[c] = (unsigned char)Clamp255(Shr7((p[c] - pass.mFogColour[c]) * alpha) + pass.mFogColour[c]);
        }
    }
}

/**
 * Screen tint (cPS2GraphicsMan::writeScreenTint): the frame redrawn over itself with MODULATE by the tint colour (C * colour >> 7), then
 * with a fill, an additive untextured sprite (Cs * 0x80 >> 7 + Cd).
 */
void cGfxSoftwareBackend::tintPass(const sGfxPass& pass)
{
    int a[4];
    PassArea(pass, 1, a);
    int fill = pass.mTintFill[0] | pass.mTintFill[1] | pass.mTintFill[2];
    for (int y = a[1]; y < a[3]; y++) {
        unsigned char* p = mFrame + 4 * (y * kGfxScreenWidth + a[0]);
        for (int x = a[0]; x < a[2]; x++, p += 4) {
            for (int c = 0; c < 3; c++) {
                int v = Clamp255((p[c] * pass.mTintColour[c]) >> 7);
                if (fill)
                    v = Clamp255(v + pass.mTintFill[c]);
                p[c] = (unsigned char)v;
            }
        }
    }
}

/**
 * queueTextureAdd: the glow buffer @p buf (@p size texels square) stretched over the view, bilinear, MODULATE by
 * @p alpha, added onto the frame scaled by the pass's FrameDstScale: Cs + (Cd * FIX >> 7).
 */
void cGfxSoftwareBackend::glowAdd(const unsigned char* buf, int size, const sGfxPass& pass, int alpha)
{
    int a[4];
    PassArea(pass, 0, a);
    float sx = (float)size / (float)pass.mRect[2], sy = (float)size / (float)pass.mRect[3];
    for (int y = a[1]; y < a[3]; y++) {
        unsigned char* p = mFrame + 4 * (y * kGfxScreenWidth + a[0]);
        for (int x = a[0]; x < a[2]; x++, p += 4) {
            int t[3];
            Bilinear(buf, size, ((float)(x - pass.mRect[0]) + 0.5f) * sx, ((float)(y - pass.mRect[1]) + 0.5f) * sy,
                     0, 0, size - 1, size - 1, t);
            for (int c = 0; c < 3; c++)
                p[c] = (unsigned char)Clamp255(Clamp255((t[c] * alpha) >> 7) + ((p[c] * pass.mGlowDstScale) >> 7));
        }
    }
}

/**
 * Light glow (queueLightGlowPass): the view downsampled into a size x size buffer (bilinear, x FrameSrcScale), the
 * grey level cut off and the rest scaled ((C - min) * mod >> 7); then for levels 0-2 the buffer is added onto the
 * view (its strength permitting) and blurred into the next, half-size buffer (four bilinear taps at +-jitter, each
 * x CopyIntensity / 4, summed with COLCLAMP); level 3 adds the last buffer.
 */
void cGfxSoftwareBackend::glowPass(const sGfxPass& pass)
{
    int n = pass.mGlowSize;
    if (n < 2 || pass.mRect[2] <= 0 || pass.mRect[3] <= 0)
        return;
    unsigned char* bufs[2];
    bufs[0] = (unsigned char*)calloc((size_t)n * n, 4);
    bufs[1] = (unsigned char*)calloc((size_t)n * n, 4);
    if (!bufs[0] || !bufs[1]) {
        free(bufs[0]), free(bufs[1]);
        return;
    }
    int r[4];
    PassArea(pass, 0, r);
    float sx = (float)pass.mRect[2] / (float)n, sy = (float)pass.mRect[3] / (float)n;
    for (int j = 0; j < n; j++) {
        for (int i = 0; i < n; i++) {
            int t[3];
            Bilinear(mFrame, kGfxScreenWidth, (float)pass.mRect[0] + ((float)i + 0.5f) * sx,
                     (float)pass.mRect[1] + ((float)j + 0.5f) * sy, r[0], r[1], r[2] - 1, r[3] - 1, t);
            unsigned char* q = bufs[0] + 4 * (j * n + i);
            for (int c = 0; c < 3; c++) {
                int v = Clamp255((t[c] * pass.mGlowSrcScale) >> 7);
                q[c] = (unsigned char)Clamp255(Shr7((v - pass.mGlowMinGrey) * pass.mGlowMod));
            }
        }
    }
    static const float kTaps[4][2] = {{-1.0f, -1.0f}, {1.0f, 1.0f}, {1.0f, -1.0f}, {-1.0f, 1.0f}};
    int cur = 0, size = n;
    for (int level = 0; level < 3; level++) {
        if (pass.mGlowAlpha[level])
            glowAdd(bufs[cur], size, pass, pass.mGlowAlpha[level]);
        int half = size / 2;
        if (half < 1)
            break;
        unsigned char* dst = bufs[cur ^ 1];
        for (int j = 0; j < half; j++) {
            for (int i = 0; i < half; i++) {
                int acc[3] = {0, 0, 0};
                for (int k = 0; k < 4; k++) {
                    int t[3];
                    Bilinear(bufs[cur], size, 2.0f * i + 1.0f + kTaps[k][0] * pass.mGlowJitter,
                             2.0f * j + 1.0f + kTaps[k][1] * pass.mGlowJitter, 0, 0, size - 1, size - 1, t);
                    for (int c = 0; c < 3; c++)
                        acc[c] = Clamp255(acc[c] + Clamp255((t[c] * pass.mGlowCopy) >> 7));
                }
                unsigned char* q = dst + 4 * (j * half + i);
                q[0] = (unsigned char)acc[0], q[1] = (unsigned char)acc[1], q[2] = (unsigned char)acc[2];
            }
        }
        cur ^= 1;
        size = half;
    }
    if (pass.mGlowAlpha[3])
        glowAdd(bufs[cur], size, pass, pass.mGlowAlpha[3]);
    free(bufs[0]), free(bufs[1]);
}

/**
 * A draw into a render target (round S7: a rider's shadow texture, sGfxDraw::mTarget): its triangles flat in the
 * first vertex's colour, opaque, no tests, into the target's level 0 within the draw's scissor; vertex clip space is
 * the target's (x, y / w in -1 .. 1), pixel centres at +0.5 as D3D11 samples them.
 */
void cGfxSoftwareBackend::drawTarget(const sGfxDrawList& list, const sGfxDraw& draw)
{
    if (draw.mTarget >= kGfxMaxTextures || !mTextures[draw.mTarget].mTexels)
        return;
    sTexture& t = mTextures[draw.mTarget];
    int w = t.mWidth, h = t.mHeight;
    const sGfxRenderState& st = draw.mState;
    int sx0 = st.mScissor[0] < 0 ? 0 : st.mScissor[0], sy0 = st.mScissor[1] < 0 ? 0 : st.mScissor[1];
    int sx1 = st.mScissor[2] >= w ? w - 1 : st.mScissor[2], sy1 = st.mScissor[3] >= h ? h - 1 : st.mScissor[3];
    const sGfxVertex* v = list.mVertices + draw.mFirstVertex;
    for (int i = 0; i + 2 < draw.mNumVertices; i += 3) {
        float x[3], y[3];
        for (int k = 0; k < 3; k++) {
            float q = v[i + k].mW != 0.0f ? 1.0f / v[i + k].mW : 1.0f;
            x[k] = (v[i + k].mX * q + 1.0f) * 0.5f * (float)w;
            y[k] = (1.0f - v[i + k].mY * q) * 0.5f * (float)h;
        }
        float area = (x[1] - x[0]) * (y[2] - y[0]) - (x[2] - x[0]) * (y[1] - y[0]);
        if (area == 0.0f)
            continue;
        float fx0 = x[0] < x[1] ? x[0] : x[1], fx1 = x[0] > x[1] ? x[0] : x[1];
        float fy0 = y[0] < y[1] ? y[0] : y[1], fy1 = y[0] > y[1] ? y[0] : y[1];
        fx0 = fx0 < x[2] ? fx0 : x[2], fx1 = fx1 > x[2] ? fx1 : x[2];
        fy0 = fy0 < y[2] ? fy0 : y[2], fy1 = fy1 > y[2] ? fy1 : y[2];
        int px0 = (int)fx0 - 1, px1 = (int)fx1 + 1, py0 = (int)fy0 - 1, py1 = (int)fy1 + 1;
        px0 = px0 < sx0 ? sx0 : px0, px1 = px1 > sx1 ? sx1 : px1;
        py0 = py0 < sy0 ? sy0 : py0, py1 = py1 > sy1 ? sy1 : py1;
        float s = area > 0.0f ? 1.0f : -1.0f;
        for (int py = py0; py <= py1; py++) {
            for (int px = px0; px <= px1; px++) {
                float cx = (float)px + 0.5f, cy = (float)py + 0.5f;
                int inside = 1;
                for (int e = 0; e < 3 && inside; e++) {
                    int a = e, b = (e + 1) % 3;
                    float f = s * ((x[b] - x[a]) * (cy - y[a]) - (y[b] - y[a]) * (cx - x[a]));
                    inside = f > 0.0f || (f == 0.0f && (y[b] < y[a] || (y[b] == y[a] && x[b] > x[a])));
                }
                if (!inside)
                    continue;
                unsigned char* p = t.mTexels + 4 * (py * w + px);
                p[0] = v[i].mR, p[1] = v[i].mG, p[2] = v[i].mB, p[3] = v[i].mA;
            }
        }
    }
}

/** The lens flares' depth reads (cPS2LensFxMan::sampleZBuffer): per request, its pixels with GS Z <= the halo's. */
void cGfxSoftwareBackend::zSamples(const sGfxDrawList& list)
{
    for (int s = 0; s < list.mNumZSamples; s++) {
        const sGfxZSample& q = list.mZSamples[s];
        int x0 = q.mRect[0] < 0 ? 0 : q.mRect[0], y0 = q.mRect[1] < 0 ? 0 : q.mRect[1];
        int x1 = q.mRect[0] + q.mRect[2], y1 = q.mRect[1] + q.mRect[3];
        x1 = x1 > kGfxScreenWidth ? kGfxScreenWidth : x1;
        y1 = y1 > kGfxScreenHeight ? kGfxScreenHeight : y1;
        int visible = 0, total = 0;
        for (int y = y0; y < y1; y++) {
            for (int x = x0; x < x1; x++) {
                unsigned int z = (unsigned int)(mDepth[y * kGfxScreenWidth + x] * 16777215.0f + 0.5f);
                total++;
                visible += z <= q.mZ;
            }
        }
        int slot = -1;
        pthread_mutex_lock(&gZLock);
        for (int k = 0; k < kZResults && slot < 0; k++)
            if (mZResults[k].mKey == q.mKey)
                slot = k;
        if (slot < 0) {
            slot = mZNext;
            mZNext = (mZNext + 1) % kZResults;
        }
        mZResults[slot].mKey = q.mKey;
        mZResults[slot].mVisible = visible;
        mZResults[slot].mTotal = total;
        mZResults[slot].mFrame = list.mFrame;
        pthread_mutex_unlock(&gZLock);
    }
}

int cGfxSoftwareBackend::ZSampleResult(const void* key, int* visible, int* total)
{
    int found = 0;
    pthread_mutex_lock(&gZLock);            // round R1 (gZLock)
    for (int k = 0; k < kZResults && !found; k++) {
        if (mZResults[k].mKey == key) {
            *visible = mZResults[k].mVisible;
            *total = mZResults[k].mTotal;
            found = 1;
        }
    }
    pthread_mutex_unlock(&gZLock);
    return found;
}
