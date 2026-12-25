/**
 * @file lines.cpp
 * GS lines (round S9): RenderSpline (slot 75, chain 3's spline program 0x3BF0) and RenderLineStrip (slot 73), as
 * thin quads.
 *
 * The GS draws a line one pixel thick along its minor axis (one pixel per step of the major axis, no
 * antialiasing). The PC draws each segment as a parallelogram one logical pixel (1/448 of the picture's height)
 * thick along the minor axis, so it scales with the render resolution as the rest of the 640 x 448 picture does.
 */

#include <string.h>

#include "pcgraphicsman.h"
#include "gfxslots.h"
#include "render/2drender.h"

namespace {

/** A transformed line vertex: pixels x w, GS depth x w, w; the colour; 1 when CLIPW put it outside. */
struct sLineVertex {
    float mX, mY, mZ, mW;
    unsigned char mRgba[4];
    int mOut;
};

/** @p p (a row vector, w 1) through @p m. */
static void Transform(const t4Matrix& m, const float* p, float* r)
{
    for (int c = 0; c < 4; c++)
        r[c] = (&m.row[0].x)[c] * p[0] + (&m.row[1].x)[c] * p[1] + (&m.row[2].x)[c] * p[2] + (&m.row[3].x)[c];
}

/** VU CLIPW: outside when |x|, |y| or |z| > |w|. */
static int ClipW(const float* c)
{
    float aw = c[3] < 0.0f ? -c[3] : c[3];
    return c[0] > aw || c[0] < -aw || c[1] > aw || c[1] < -aw || c[2] > aw || c[2] < -aw;
}

/** One vertex in clip space (gfxdraw.h) from pixels x w. */
static void Put(sGfxVertex* v, float sx, float sy, float sz, float sw, const unsigned char* c)
{
    v->mX = sx / (kGfxScreenWidth * 0.5f) - sw;
    v->mY = sw - sy / (kGfxScreenHeight * 0.5f);
    v->mZ = sw - sz;
    v->mW = sw;
    v->mU = 0.0f, v->mV = 0.0f;
    v->mR = c[0], v->mG = c[1], v->mB = c[2], v->mA = c[3];
}

}  // namespace

/**
 * Queues the segments of @p n line vertices whose both ends are inside (the PS2's ADC on the second vertex when
 * either end fails CLIPW) and in front of the eye, as quads 1 pixel thick along the minor axis; @p flat: the
 * first vertex's colour for every segment (a flat PRIM), else per vertex. @p noBlend: PRIM.ABE 0. @return the
 * segments queued.
 */
int cPCGraphicsMan::addLines(const void* vertsp, int n, int flat, int noBlend)
{
    const sLineVertex* lv = (const sLineVertex*)vertsp;
    int segs = 0;
    for (int i = 1; i < n; i++)
        segs += !lv[i - 1].mOut && !lv[i].mOut && lv[i - 1].mW > 0.0f && lv[i].mW > 0.0f;
    if (segs == 0)
        return 0;
    sDrawState* ds = m_pCurrentDrawState;
    ds->m_bitGroups[2] = (ds->m_bitGroups[2] & ~0x1Fu) | (unsigned int)(scissorIndex() & 0x1F);
    unsigned int words[5];
    memcpy(words, ds->m_bitGroups, sizeof ds->m_bitGroups);
    memcpy(&words[4], &ds->m_textureState, sizeof words[4]);
    sGfxRenderState st = stateFor(!mViewport.mOrthographic);
    st.mTexture = -1;
    if (noBlend)
        st.mBlend = 0;
    sGfxVertex* out = GfxDrawListAdd(&mList, st, segs * 6, words, viewIndex(screenWorld()));
    if (!out)
        return 0;
    mList.mDraws[mList.mNumDraws - 1].mProjected = !mViewport.mOrthographic;   // round AR1 (addDraw's rule)
    tagProj(screenWorld(), mList.mNumDraws - 1);
    for (int i = 1; i < n; i++) {
        const sLineVertex& a = lv[i - 1];
        const sLineVertex& b = lv[i];
        if (a.mOut || b.mOut || a.mW <= 0.0f || b.mW <= 0.0f)
            continue;
        float dx = b.mX / b.mW - a.mX / a.mW, dy = b.mY / b.mW - a.mY / a.mW;
        int xMajor = (dx < 0.0f ? -dx : dx) >= (dy < 0.0f ? -dy : dy);
        float ox = xMajor ? 0.0f : 0.5f, oy = xMajor ? 0.5f : 0.0f;
        const unsigned char* ca = a.mRgba;
        const unsigned char* cb = flat ? lv[0].mRgba : b.mRgba;
        if (flat)
            ca = cb;
        // a - o, a + o, b - o, b + o (the offset in pixels, times each end's w)
        Put(out + 0, a.mX - ox * a.mW, a.mY - oy * a.mW, a.mZ, a.mW, ca);
        Put(out + 1, a.mX + ox * a.mW, a.mY + oy * a.mW, a.mZ, a.mW, ca);
        Put(out + 2, b.mX - ox * b.mW, b.mY - oy * b.mW, b.mZ, b.mW, cb);
        out[3] = out[1];
        Put(out + 4, b.mX + ox * b.mW, b.mY + oy * b.mW, b.mZ, b.mW, cb);
        out[5] = out[2];
        out += 6;
    }
    mStats.mLineStrips++;
    return segs;
}

/**
 * RenderSpline (slot 75; cPS2GraphicsMan::RenderSpline + chain 3's 0x3BF0): @p numPoints points p(t) = (t^3, t^2,
 * t, 1) x @p bezMat, t = 0, 1 / (n - 1), ... 1, through the guard-band matrix (ADC per segment) as a GS line strip:
 * PRIM 2 (line strip, flat, untextured, no blending), the colour R, G, B, A x 128 set once by an A+D RGBAQ. The
 * draw state's program bits are 3 and word 3 cleared (kept so after the call, as the PS2 does). cMultiSplineModifier
 * draws its path (DrawPath) through cSpline::draw: the lift cables.
 */
void cPCGraphicsMan::RenderSpline(const t4Matrix& bezMat, const tARGB& col, int numPoints)
{
    GFX_SLOT("RenderSpline", "%d", numPoints);
    sDrawState* ds = m_pCurrentDrawState;
    ds->m_bitGroups[0] = (ds->m_bitGroups[0] & ~0x3C0u) | 0xC0u;
    ds->m_bitGroups[3] &= 0xC0000000u;
    if (numPoints < 2 || numPoints > 256 || !GfxEffectsEnabled())
        return;
    updateMatrices();
    t4Matrix sw = screenWorld();
    sLineVertex lv[256];
    unsigned char c[4] = {(unsigned char)(int)(col.R * 128.0f), (unsigned char)(int)(col.G * 128.0f),
                          (unsigned char)(int)(col.B * 128.0f), (unsigned char)(int)(col.A * 128.0f)};
    float step = 1.0f / (float)(numPoints - 1), t = 0.0f;
    for (int i = 0; i < numPoints; i++, t += step) {
        float k[4] = {t * t * t, t * t, t, 1.0f}, p[4];
        for (int a = 0; a < 4; a++)
            p[a] = k[0] * (&bezMat.row[0].x)[a] + k[1] * (&bezMat.row[1].x)[a] + k[2] * (&bezMat.row[2].x)[a] +
                   k[3] * (&bezMat.row[3].x)[a];
        float g[4], s[4];
        Transform(mGuardBandMatrix, p, g);
        Transform(sw, p, s);
        lv[i].mX = s[0], lv[i].mY = s[1], lv[i].mZ = s[2], lv[i].mW = s[3];
        memcpy(lv[i].mRgba, c, 4);
        lv[i].mOut = ClipW(g);
    }
    addLines(lv, numPoints, 1, 1);
}

/**
 * RenderLineStrip (slot 73; cPS2GraphicsMan::RenderLineStrip, transformed on the EE): @p numVerts vertices (colour
 * words' low bytes per vertex, position) through the view and the screen matrix. The PS2 clips each segment to the
 * guard band; the PC draws the segments with both ends inside it [G: Gouraud colour and the draw state's blending].
 * The callers are debug draws (avalanche paths, menus, light and patch debug views).
 */
void cPCGraphicsMan::RenderLineStrip(int numVerts, const tBxVertex* verts, int isStatic)
{
    GFX_SLOT("RenderLineStrip", "%d, %p, %d", numVerts, (const void*)verts, isStatic);
    if (numVerts < 2 || !verts || !GfxEffectsEnabled())
        return;
    updateMatrices();
    t4Matrix sw = screenWorld();
    for (int base = 0; base < numVerts - 1; base += 255) {
        sLineVertex lv[256];
        int n = numVerts - base < 256 ? numVerts - base : 256;
        for (int i = 0; i < n; i++) {
            const tBxVertex& v = verts[base + i];
            float p[4] = {v.p.x, v.p.y, v.p.z, 1.0f}, g[4], s[4];
            Transform(mGuardBandMatrix, p, g);
            Transform(sw, p, s);
            lv[i].mX = s[0], lv[i].mY = s[1], lv[i].mZ = s[2], lv[i].mW = s[3];
            lv[i].mRgba[0] = (unsigned char)v.r, lv[i].mRgba[1] = (unsigned char)v.g;
            lv[i].mRgba[2] = (unsigned char)v.b, lv[i].mRgba[3] = (unsigned char)v.a;
            lv[i].mOut = ClipW(g);
        }
        addLines(lv, n, 0, 0);
    }
}
