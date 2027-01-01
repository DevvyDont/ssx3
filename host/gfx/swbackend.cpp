// Host platform layer: plat/gfx, the software back end (see swbackend.h).

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "swbackend.h"
#include "console.h"
#include "framedump.h"
#include "perfoverlay.h"
#include "uipass.h"
#include "versionlabel.h"
#include "../plat/perf.h"

cGfxSoftwareBackend::cGfxSoftwareBackend(const char* dirVariable)
{
    memset(mTextures, 0, sizeof mTextures);
    mFrame = 0;
    mDepth = 0;
    mStencil = 0;
    mActive = 0;
    mDumped = 0;
    mCapture = 0;
    memset(mZResults, 0, sizeof mZResults);
    mZNext = 0;
    mDir = getenv(dirVariable);
    if (mDir && !*mDir)
        mDir = 0;
    const char* every = getenv("SSX3_FRAME_EVERY");
    mEvery = every ? atoi(every) : 1;
    if (mEvery < 1)
        mEvery = 1;
    memset(mRanges, 0, sizeof mRanges);
    const char* ranges = getenv("SSX3_FRAME_RANGES");
    for (int i = 0; ranges && *ranges && i < 8; i++) {
        int a = 0, b = 0, n = 1;
        if (sscanf(ranges, "%d-%d/%d", &a, &b, &n) < 2)
            break;
        mRanges[i][0] = a, mRanges[i][1] = b, mRanges[i][2] = n < 1 ? 1 : n;
        ranges = strchr(ranges, ',');
        ranges = ranges ? ranges + 1 : 0;
    }
    if (mDir) {
        mFrame = (unsigned char*)malloc((size_t)kGfxScreenWidth * kGfxScreenHeight * 4);
        mDepth = (float*)malloc((size_t)kGfxScreenWidth * kGfxScreenHeight * sizeof(float));
        mStencil = (unsigned char*)malloc((size_t)kGfxScreenWidth * kGfxScreenHeight);
        if (!mFrame || !mDepth || !mStencil)
            mDir = 0;
    }
}

/** 1 when frame @p frame is dumped (SSX3_FRAME_EVERY, a SSX3_FRAME_RANGES step, a test's shot). */
int cGfxSoftwareBackend::wantDump(int frame) const
{
    if (frame % mEvery == 0 || GfxShotWanted(frame))        // (round K15: a test's named shot)
        return 1;
    for (int i = 0; i < 8 && mRanges[i][1]; i++)
        if (frame >= mRanges[i][0] && frame <= mRanges[i][1] && (frame - mRanges[i][0]) % mRanges[i][2] == 0)
            return 1;
    return 0;
}

cGfxSoftwareBackend::~cGfxSoftwareBackend()
{
    for (int i = 0; i < kGfxMaxTextures; i++)
        free(mTextures[i].mTexels);
    free(mFrame);
    free(mDepth);
    free(mStencil);
}

void cGfxSoftwareBackend::CreateTexture(int id, int width, int height, const unsigned char* rgba, int levels,
                                        float lodK)
{
    if (id < 0 || id >= kGfxMaxTextures)
        return;
    DestroyTexture(id);
    size_t n = 0;
    for (int k = 0; k < levels; k++) {
        int w = width >> k, h = height >> k;
        n += (size_t)(w < 1 ? 1 : w) * (h < 1 ? 1 : h) * 4;
    }
    unsigned char* t = (unsigned char*)malloc(n);
    if (!t)
        return;
    memcpy(t, rgba, n);
    mTextures[id].mWidth = width;
    mTextures[id].mHeight = height;
    mTextures[id].mTexels = t;
    mTextures[id].mLevels = levels < 1 ? 1 : levels;
    mTextures[id].mLodK = lodK;
}

void cGfxSoftwareBackend::DestroyTexture(int id)
{
    if (id < 0 || id >= kGfxMaxTextures)
        return;
    free(mTextures[id].mTexels);
    mTextures[id].mTexels = 0;
    mTextures[id].mWidth = mTextures[id].mHeight = 0;
}

/** The frame is cleared like flipDisplayBuffers' clear strips: the clear colour with alpha 0x80, Z 0 (far). */
void cGfxSoftwareBackend::BeginFrame(const sGfxDrawList& list)
{
    mCapture = GfxCaptureWanted();          // round TH: a thumbnail camera's picture (pc/tracks/thumbs.cpp)
    if (mCapture && !mFrame) {              // the buffers SSX3_FRAME_DIR would have made
        mFrame = (unsigned char*)malloc((size_t)kGfxScreenWidth * kGfxScreenHeight * 4);
        mDepth = (float*)malloc((size_t)kGfxScreenWidth * kGfxScreenHeight * sizeof(float));
        mStencil = (unsigned char*)malloc((size_t)kGfxScreenWidth * kGfxScreenHeight);
    }
    mCapture = mCapture && mFrame && mDepth && mStencil;
    mActive = (mDir != 0 && wantDump(list.mFrame)) || mCapture;
    if (!mActive)
        return;
    for (int i = 0; i < kGfxScreenWidth * kGfxScreenHeight; i++) {
        unsigned char* p = mFrame + 4 * i;
        p[0] = list.mClear[0], p[1] = list.mClear[1], p[2] = list.mClear[2], p[3] = list.mClear[3];
        mDepth[i] = 0.0f;
    }
    memset(mStencil, 0, (size_t)kGfxScreenWidth * kGfxScreenHeight);
}

void cGfxSoftwareBackend::Draw(const sGfxDrawList& list)
{
    if (!mActive)
        return;
    for (int d = 0; d < list.mNumDraws; d++) {
        const sGfxDraw& draw = list.mDraws[d];
        if (draw.mOverlay == kGfxOverlayExtendLeft || draw.mOverlay == kGfxOverlayExtendRight)
            continue;                           // ui_images=extend's side bars: this back end draws 4:3 only
        if (draw.mPass >= 0) {
            runPass(list, list.mPasses[draw.mPass]);
            continue;
        }
        if (draw.mTarget >= 0) {
            drawTarget(list, draw);
            continue;
        }
        if (draw.mRecord >= 0) {
            const sGfxRecord& rec = list.mRecords[draw.mRecord];
            if (rec.mKind == kGfxRecordPatch && rec.mGrid && GfxTerrainEnabled())
                drawPatch(list, draw, rec);
            else if (rec.mKind == kGfxRecordMesh && GfxModelsEnabled())
                drawMesh(list, draw, rec);
            if (GfxBoxesEnabled()) {
                sGfxVertex wire[kGfxMaxWireVertices];
                int n = GfxRecordWireframe(list, list.mRecords[draw.mRecord], wire);
                for (int i = 0; i + 1 < n; i += 2)
                    drawLine(draw.mState, wire[i], wire[i + 1]);
            }
            continue;
        }
        if (!GfxImmediateEnabled())
            continue;
        if (draw.mState.mStencil & kGfxStencilClear)
            memset(mStencil, 0, (size_t)kGfxScreenWidth * kGfxScreenHeight);
        const sGfxVertex* v = list.mVertices + draw.mFirstVertex;
        for (int i = 0; i + 2 < draw.mNumVertices; i += 3)
            drawTriangle(draw.mState, v + i, v + i + 1, v + i + 2);
    }
}

void cGfxSoftwareBackend::EndFrame(const sGfxDrawList& list)
{
    PlatPerfPresented(list.mFrame, 0);      // round P1: the frame's end is this back end's picture
    GfxUiFrame(list);                       // round UX2: the pc/ui list of this tick
    if (!mActive)
        return;
    if (list.mPresent[0] != 0x80 || list.mPresent[1] != 0x80 || list.mPresent[2] != 0x80) {
        unsigned char* p = mFrame;
        for (int i = 0; i < kGfxScreenWidth * kGfxScreenHeight; i++, p += 4) {
            for (int c = 0; c < 3; c++) {
                unsigned int v = ((unsigned int)p[c] * list.mPresent[c]) >> 7;
                p[c] = (unsigned char)(v > 255 ? 255 : v);
            }
        }
    }
    if (mCapture)                           // round TH: the picture before pc/ui, as the D3D11 back end's
        GfxCapturePut(mFrame, kGfxScreenWidth, kGfxScreenHeight, kGfxScreenWidth * 4);
    mCapture = 0;
    if (!mDir || !wantDump(list.mFrame)) {
        mActive = 0;
        return;
    }
    GfxUiDrawRgba(mFrame, kGfxScreenWidth, kGfxScreenHeight, kGfxScreenWidth * 4, UiText, this);  // pc/ui (UX2)
    GfxPerfOverlayDrawRgba(mFrame, kGfxScreenWidth, kGfxScreenHeight, kGfxScreenWidth * 4);  // round P1
    GfxConsoleDrawRgba(mFrame, kGfxScreenWidth, kGfxScreenHeight, kGfxScreenWidth * 4);  // the dev console (C1)
    GfxVersionLabelDrawRgba(mFrame, kGfxScreenWidth, kGfxScreenHeight, kGfxScreenWidth * 4);  // VS: =1 only
    char path[1024];
    snprintf(path, sizeof path, "%s/frame_%06d%s.png", mDir, list.mFrame, GfxSubFrameSuffix(list));
    if (!GfxWritePng(path, kGfxScreenWidth, kGfxScreenHeight, mFrame, kGfxScreenWidth * 4, 1))
        fprintf(stderr, "[gfx] cannot write %s\n", path);
    mDumped++;
    mActive = 0;
}

void cGfxSoftwareBackend::UiText(void* self, const sGfxDraw* draws, int count, const sGfxVertex* vertices,
                                 int numVertices, const int* rect)
{
    cGfxSoftwareBackend* b = static_cast<cGfxSoftwareBackend*>(self);
    (void)rect;
    // the canvas (GfxUiCanvasWidth x 1080) fills the frame: GS x of the 4:3 layout -> x * 1440 / the canvas's width
    const float k = 1440.0f / GfxUiCanvasWidth();
    for (int i = 0; i < count; i++) {
        const sGfxDraw& d = draws[i];
        if (d.mPass >= 0 || d.mRecord >= 0 || d.mTarget >= 0 || d.mFirstVertex + d.mNumVertices > numVertices)
            continue;
        for (int t = 0; t + 2 < d.mNumVertices; t += 3) {
            sGfxVertex v[3];
            for (int j = 0; j < 3; j++) {
                v[j] = vertices[d.mFirstVertex + t + j];
                v[j].mX = ((v[j].mX / v[j].mW + 1.0f) * k - 1.0f) * v[j].mW;
            }
            b->drawTriangle(d.mState, &v[0], &v[1], &v[2]);
        }
    }
}

// ---- triangles --------------------------------------------------------------------------------------------------

/** Linear interpolation of two clip-space vertices (for the near-plane clip). */
static sGfxVertex Lerp(const sGfxVertex& a, const sGfxVertex& b, float t)
{
    sGfxVertex r;
    r.mX = a.mX + (b.mX - a.mX) * t;
    r.mY = a.mY + (b.mY - a.mY) * t;
    r.mZ = a.mZ + (b.mZ - a.mZ) * t;
    r.mW = a.mW + (b.mW - a.mW) * t;
    r.mU = a.mU + (b.mU - a.mU) * t;
    r.mV = a.mV + (b.mV - a.mV) * t;
    r.mR = (unsigned char)(a.mR + (b.mR - a.mR) * t);
    r.mG = (unsigned char)(a.mG + (b.mG - a.mG) * t);
    r.mB = (unsigned char)(a.mB + (b.mB - a.mB) * t);
    r.mA = (unsigned char)(a.mA + (b.mA - a.mA) * t);
    return r;
}

/**
 * A screen position as the GS takes it: XYZ2 holds 12.4 fixed point, so vertices sit on a 1/16-pixel grid (rounded
 * to the nearest here: the float transform's error must not move an edge that lies on a pixel's sample point).
 */
static float GsSnap(float pixels)
{
    return floorf(pixels * 16.0f + 0.5f) * (1.0f / 16.0f);
}

/** Clips the triangle to z >= 0 and w > 0 (the near side), projects it and rasterizes the pieces. */
void cGfxSoftwareBackend::drawTriangle(const sGfxRenderState& st, const sGfxVertex* v0, const sGfxVertex* v1,
                                       const sGfxVertex* v2)
{
    sGfxVertex in[8], out[8];
    int n = 3;
    in[0] = *v0, in[1] = *v1, in[2] = *v2;
    for (int plane = 0; plane < 2; plane++) {
        int m = 0;
        for (int i = 0; i < n; i++) {
            const sGfxVertex& a = in[i];
            const sGfxVertex& b = in[(i + 1) % n];
            float da = plane == 0 ? a.mZ : a.mW - 1e-5f;
            float db = plane == 0 ? b.mZ : b.mW - 1e-5f;
            if (da >= 0.0f)
                out[m++] = a;
            if ((da >= 0.0f) != (db >= 0.0f))
                out[m++] = Lerp(a, b, da / (da - db));
        }
        n = m;
        if (n < 3)
            return;
        memcpy(in, out, sizeof(sGfxVertex) * n);
    }
    sScreenVertex s[8];
    for (int i = 0; i < n; i++) {
        float q = 1.0f / in[i].mW;
        s[i].mX = GsSnap((in[i].mX * q + 1.0f) * (kGfxScreenWidth * 0.5f));
        s[i].mY = GsSnap((1.0f - in[i].mY * q) * (kGfxScreenHeight * 0.5f));
        s[i].mZ = 1.0f - in[i].mZ * q;
        if (st.mPerspective) {
            s[i].mQ = q, s[i].mS = in[i].mU * q, s[i].mT = in[i].mV * q;
        } else {
            s[i].mQ = 1.0f, s[i].mS = in[i].mU, s[i].mT = in[i].mV;
        }
        s[i].mR = in[i].mR, s[i].mG = in[i].mG, s[i].mB = in[i].mB, s[i].mA = in[i].mA;
    }
    for (int i = 1; i + 1 < n; i++)
        rasterize(st, s[0], s[i], s[i + 1]);
}

// ---- terrain ----------------------------------------------------------------------------------------------------

/**
 * A terrain patch (round S2): its grid through the record's view, every cell's two triangles (GfxPatchGridIndices)
 * filled with the one-pass terrain colour. Opaque, ZTST GEQUAL, Z writes as rec.mZWrite, base CLAMP from flags
 * 0x180000, the light page clamped, both bilinear (level 0), the draw's scissor; both windings.
 */
void cGfxSoftwareBackend::drawPatch(const sGfxDrawList& list, const sGfxDraw& draw, const sGfxRecord& rec)
{
    if (rec.mView < 0 || rec.mView >= list.mNumViews)
        return;
    const float(*m)[4] = list.mViews[rec.mView].mClip;
    sGfxRenderState st;
    memset(&st, 0, sizeof st);
    st.mTexture = rec.mTextures[0];
    st.mZTest = 1;
    st.mZFunc = kGfxZGEqual;
    st.mZWrite = (unsigned char)(rec.mZWrite != 0);
    st.mClampU = (rec.mFlags & 0x80000) != 0;
    st.mClampV = (rec.mFlags & 0x100000) != 0;
    st.mBilinear = 1;
    st.mPerspective = 1;
    st.mMipmap = 1;
    memcpy(st.mScissor, draw.mState.mScissor, sizeof st.mScissor);
    sTerrainPass pass;
    memset(&pass, 0, sizeof pass);
    int base = rec.mTextures[0], light = rec.mTextures[1];
    if (base >= 0 && base < kGfxMaxTextures && mTextures[base].mTexels)
        pass.mBase = &mTextures[base];
    if (light >= 0 && light < kGfxMaxTextures && mTextures[light].mTexels)
        pass.mLight = &mTextures[light];
    pass.mLightState = st;
    pass.mLightState.mClampU = pass.mLightState.mClampV = 1;
    pass.mLightState.mMipmap = 0;
    sTerrainClipVertex cv[kGfxPatchVertices];
    for (int i = 0; i < kGfxPatchVertices; i++) {
        const sGfxTerrainVertex& v = rec.mGrid->mVertices[i];
        float c[4];
        for (int j = 0; j < 4; j++)
            c[j] = v.mX * m[0][j] + v.mY * m[1][j] + v.mZ * m[2][j] + m[3][j];
        cv[i].mX = c[0], cv[i].mY = c[1], cv[i].mZ = c[2], cv[i].mW = c[3];
        cv[i].mU = v.mU, cv[i].mV = v.mV, cv[i].mLu = v.mLu, cv[i].mLv = v.mLv;
    }
    const unsigned short* idx = GfxPatchGridIndices();
    for (int k = 0; k < kGfxPatchIndices; k += 3)
        drawTerrainTriangle(st, pass, &cv[idx[k]], &cv[idx[k + 1]], &cv[idx[k + 2]]);
}

/**
 * A model mesh context (round S3): its triangles through the record's object matrix and view, each as an immediate
 * triangle with the draw's GS state (mipmapped: the state's mMipmap).
 */
void cGfxSoftwareBackend::drawMesh(const sGfxDrawList& list, const sGfxDraw& draw, const sGfxRecord& rec)
{
    if (rec.mView < 0 || rec.mView >= list.mNumViews || !rec.mMeshVertices)
        return;
    const float(*v)[4] = list.mViews[rec.mView].mClip;
    float m[4][4];
    if (rec.mAtEye)                             // round J1: the sky, composed at the view's eye
        GfxAtEyeClip(rec.mWorld, v, m);
    else
        for (int i = 0; i < 4; i++)
            for (int j = 0; j < 4; j++)
                m[i][j] = rec.mWorld[i][0] * v[0][j] + rec.mWorld[i][1] * v[1][j] + rec.mWorld[i][2] * v[2][j]
                          + rec.mWorld[i][3] * v[3][j];
    for (int k = 0; k + 2 < rec.mNumMeshIndices; k += 3) {
        sGfxVertex t[3];
        for (int e = 0; e < 3; e++)
            GfxMeshVertex(rec, m, rec.mMeshIndices[k + e], &t[e]);
        if (t[0].mZ > t[0].mW && t[1].mZ > t[1].mW && t[2].mZ > t[2].mW)
            continue;                           // beyond the far plane (as D3D11's depth clip)
        drawTriangle(draw.mState, &t[0], &t[1], &t[2]);
    }
}

/** Clips a terrain triangle to the near side as drawTriangle does, projects it and rasterizes the pieces. */
void cGfxSoftwareBackend::drawTerrainTriangle(const sGfxRenderState& st, const sTerrainPass& pass,
                                              const sTerrainClipVertex* v0, const sTerrainClipVertex* v1,
                                              const sTerrainClipVertex* v2)
{
    if (v0->mZ < 0.0f && v1->mZ < 0.0f && v2->mZ < 0.0f)
        return;
    if (v0->mZ > v0->mW && v1->mZ > v1->mW && v2->mZ > v2->mW)
        return;                                 // beyond the far plane (as D3D11's depth clip)
    sTerrainClipVertex in[8], out[8];
    int n = 3;
    in[0] = *v0, in[1] = *v1, in[2] = *v2;
    for (int plane = 0; plane < 2; plane++) {
        int m = 0;
        for (int i = 0; i < n; i++) {
            const sTerrainClipVertex& a = in[i];
            const sTerrainClipVertex& b = in[(i + 1) % n];
            float da = plane == 0 ? a.mZ : a.mW - 1e-5f;
            float db = plane == 0 ? b.mZ : b.mW - 1e-5f;
            if (da >= 0.0f)
                out[m++] = a;
            if ((da >= 0.0f) != (db >= 0.0f)) {
                float t = da / (da - db);
                const float* pa = &a.mX;
                const float* pb = &b.mX;
                float* po = &out[m].mX;
                for (int e = 0; e < 8; e++)
                    po[e] = pa[e] + (pb[e] - pa[e]) * t;
                m++;
            }
        }
        n = m;
        if (n < 3)
            return;
        memcpy(in, out, sizeof(sTerrainClipVertex) * n);
    }
    sScreenVertex s[8];
    for (int i = 0; i < n; i++) {
        float q = 1.0f / in[i].mW;
        s[i].mX = GsSnap((in[i].mX * q + 1.0f) * (kGfxScreenWidth * 0.5f));
        s[i].mY = GsSnap((1.0f - in[i].mY * q) * (kGfxScreenHeight * 0.5f));
        s[i].mZ = 1.0f - in[i].mZ * q;
        s[i].mQ = q, s[i].mS = in[i].mU * q, s[i].mT = in[i].mV * q;
        s[i].mR = in[i].mLu * q, s[i].mG = in[i].mLv * q, s[i].mB = s[i].mA = 0.0f;
    }
    for (int i = 1; i + 1 < n; i++)
        rasterize(st, s[0], s[i], s[i + 1], &pass);
}

static float Edge(const float* a, const float* b, float px, float py)
{
    return (b[0] - a[0]) * (py - a[1]) - (b[1] - a[1]) * (px - a[0]);
}

static int FloorI(float f)
{
    int i = (int)f;
    return (float)i > f ? i - 1 : i;
}

static int CeilI(float f)
{
    int i = (int)f;
    return (float)i < f ? i + 1 : i;
}

/**
 * Scan-converts one screen-space triangle: integer sample points, the top-left rule, attributes linear in screen.
 * With @p terrain the pixel is the terrain's (S / T / Q: the base UV, R / G over Q: the lightmap UV, GfxTerrainShade).
 */
void cGfxSoftwareBackend::rasterize(const sGfxRenderState& st, const sScreenVertex& a, const sScreenVertex& b,
                                    const sScreenVertex& c, const sTerrainPass* terrain)
{
    float pa[2] = {a.mX, a.mY}, pb[2] = {b.mX, b.mY}, pc[2] = {c.mX, c.mY};
    float area = Edge(pa, pb, pc[0], pc[1]);
    if (area == 0.0f)
        return;
    const float* p0 = pa;
    const float* p1 = pb;
    const float* p2 = pc;
    const sScreenVertex* v0 = &a;
    const sScreenVertex* v1 = &b;
    const sScreenVertex* v2 = &c;
    if (area < 0.0f) {                  // make the winding positive (the GS draws both)
        p1 = pc, p2 = pb, v1 = &c, v2 = &b;
        area = -area;
    }
    int x0 = CeilI(a.mX < b.mX ? (a.mX < c.mX ? a.mX : c.mX) : (b.mX < c.mX ? b.mX : c.mX));
    int x1 = FloorI(a.mX > b.mX ? (a.mX > c.mX ? a.mX : c.mX) : (b.mX > c.mX ? b.mX : c.mX));
    int y0 = CeilI(a.mY < b.mY ? (a.mY < c.mY ? a.mY : c.mY) : (b.mY < c.mY ? b.mY : c.mY));
    int y1 = FloorI(a.mY > b.mY ? (a.mY > c.mY ? a.mY : c.mY) : (b.mY > c.mY ? b.mY : c.mY));
    if (x0 < st.mScissor[0])
        x0 = st.mScissor[0];
    if (y0 < st.mScissor[1])
        y0 = st.mScissor[1];
    if (x1 > st.mScissor[2])
        x1 = st.mScissor[2];
    if (y1 > st.mScissor[3])
        y1 = st.mScissor[3];
    if (x0 < 0)
        x0 = 0;
    if (y0 < 0)
        y0 = 0;
    if (x1 > kGfxScreenWidth - 1)
        x1 = kGfxScreenWidth - 1;
    if (y1 > kGfxScreenHeight - 1)
        y1 = kGfxScreenHeight - 1;
    // top-left rule: a sample exactly on an edge belongs to the triangle only for a top or a left edge. With the
    // winding positive (clockwise on the y-down screen) a left edge runs up and a top edge runs right
    const float* e0a = p1;
    const float* e0b = p2;
    const float* e1a = p2;
    const float* e1b = p0;
    const float* e2a = p0;
    const float* e2b = p1;
    bool tl0 = (e0a[1] == e0b[1] && e0b[0] > e0a[0]) || e0b[1] < e0a[1];
    bool tl1 = (e1a[1] == e1b[1] && e1b[0] > e1a[0]) || e1b[1] < e1a[1];
    bool tl2 = (e2a[1] == e2b[1] && e2b[0] > e2a[0]) || e2b[1] < e2a[1];
    const sTexture* tex = 0;
    if (st.mTexture >= 0 && st.mTexture < kGfxMaxTextures && mTextures[st.mTexture].mTexels)
        tex = &mTextures[st.mTexture];
    float inv = 1.0f / area;
    for (int y = y0; y <= y1; y++) {
        for (int x = x0; x <= x1; x++) {
            float w0 = Edge(e0a, e0b, (float)x, (float)y);
            float w1 = Edge(e1a, e1b, (float)x, (float)y);
            float w2 = Edge(e2a, e2b, (float)x, (float)y);
            if (w0 < 0.0f || w1 < 0.0f || w2 < 0.0f)
                continue;
            if ((w0 == 0.0f && !tl0) || (w1 == 0.0f && !tl1) || (w2 == 0.0f && !tl2))
                continue;
            w0 *= inv, w1 *= inv, w2 *= inv;
            float z = w0 * v0->mZ + w1 * v1->mZ + w2 * v2->mZ;
            int col[4];
            if (terrain) {
                float q = w0 * v0->mQ + w1 * v1->mQ + w2 * v2->mQ;
                float s = (w0 * v0->mS + w1 * v1->mS + w2 * v2->mS) / q;
                float tt = (w0 * v0->mT + w1 * v1->mT + w2 * v2->mT) / q;
                float lu = (w0 * v0->mR + w1 * v1->mR + w2 * v2->mR) / q;
                float lv = (w0 * v0->mG + w1 * v1->mG + w2 * v2->mG) / q;
                int base[4] = {0, 0, 0, 0x80}, lm[4] = {0, 0, 0, 0x80};
                if (terrain->mBase)
                    sample(*terrain->mBase, st, s, tt, q, base);
                if (terrain->mLight)
                    sample(*terrain->mLight, terrain->mLightState, lu, lv, q, lm);
                GfxTerrainShade(base, lm, col);
                shadePixel(st, x, y, z, col);
                continue;
            }
            col[0] = (int)(w0 * v0->mR + w1 * v1->mR + w2 * v2->mR);
            col[1] = (int)(w0 * v0->mG + w1 * v1->mG + w2 * v2->mG);
            col[2] = (int)(w0 * v0->mB + w1 * v1->mB + w2 * v2->mB);
            col[3] = (int)(w0 * v0->mA + w1 * v1->mA + w2 * v2->mA);
            if (st.mTexture >= 0) {
                int t[4] = {0, 0, 0, 0};
                if (tex) {
                    float q = w0 * v0->mQ + w1 * v1->mQ + w2 * v2->mQ;
                    float s = (w0 * v0->mS + w1 * v1->mS + w2 * v2->mS) / q;
                    float tt = (w0 * v0->mT + w1 * v1->mT + w2 * v2->mT) / q;
                    sample(*tex, st, s, tt, q, t);
                }
                int av = col[3];
                switch (st.mTexFunc) {
                case kGfxTfxDecal:
                    col[0] = t[0], col[1] = t[1], col[2] = t[2], col[3] = t[3];
                    break;
                case kGfxTfxHighlight:
                case kGfxTfxHighlight2:
                    for (int k = 0; k < 3; k++)
                        col[k] = ((t[k] * col[k]) >> 7) + av;
                    col[3] = st.mTexFunc == kGfxTfxHighlight ? t[3] + av : t[3];
                    break;
                default:
                    for (int k = 0; k < 4; k++)
                        col[k] = (t[k] * col[k]) >> 7;
                    break;
                }
                for (int k = 0; k < 4; k++)
                    if (col[k] > 255)
                        col[k] = 255;
            }
            shadePixel(st, x, y, z, col);
        }
    }
}

/**
 * A texel lookup as the GS does it at @p q (1 / w): level 0, or with st.mMipmap the texture's GS LOD
 * (GfxMipLevel(1 / q)) between two levels, each bilinear, blended by the LOD's fraction (MMIN 5).
 */
void cGfxSoftwareBackend::sample(const sTexture& tex, const sGfxRenderState& st, float u, float v, float q,
                                 int out[4]) const
{
    if (!st.mMipmap || tex.mLevels <= 1 || !(q > 0.0f)) {
        sampleLevel(tex, 0, st, u, v, out);
        return;
    }
    float lod = GfxMipLevel(1.0f / q, tex.mLevels, tex.mLodK);
    int l0 = (int)lod;
    float f = lod - (float)l0;
    sampleLevel(tex, l0, st, u, v, out);
    if (f <= 0.0f || l0 + 1 >= tex.mLevels)
        return;
    int hi[4];
    sampleLevel(tex, l0 + 1, st, u, v, hi);
    for (int k = 0; k < 4; k++)
        out[k] = (int)(out[k] + (hi[k] - out[k]) * f + 0.5f);
}

/** Mip level @p level's texel lookup: U = u * width; nearest takes floor(U), bilinear blends around U - 0.5. */
void cGfxSoftwareBackend::sampleLevel(const sTexture& tex, int level, const sGfxRenderState& st, float u, float v,
                                      int out[4]) const
{
    const unsigned char* texels = tex.mTexels;
    int width = tex.mWidth, height = tex.mHeight;
    for (int k = 0; k < level; k++) {
        texels += (size_t)width * height * 4;
        width = width > 1 ? width >> 1 : 1;
        height = height > 1 ? height >> 1 : 1;
    }
    float fu = u * width, fv = v * height;
    if (st.mBilinear)
        fu -= 0.5f, fv -= 0.5f;
    int iu = FloorI(fu), iv = FloorI(fv);
    int xs[2] = {iu, iu + 1}, ys[2] = {iv, iv + 1};
    for (int k = 0; k < 2; k++) {
        if (st.mClampU)
            xs[k] = xs[k] < 0 ? 0 : (xs[k] >= width ? width - 1 : xs[k]);
        else
            xs[k] &= width - 1;
        if (st.mClampV)
            ys[k] = ys[k] < 0 ? 0 : (ys[k] >= height ? height - 1 : ys[k]);
        else
            ys[k] &= height - 1;
    }
    if (!st.mBilinear) {
        const unsigned char* p = texels + 4 * (ys[0] * width + xs[0]);
        out[0] = p[0], out[1] = p[1], out[2] = p[2], out[3] = p[3];
        return;
    }
    float ax = fu - (float)iu, ay = fv - (float)iv;
    const unsigned char* p00 = texels + 4 * (ys[0] * width + xs[0]);
    const unsigned char* p10 = texels + 4 * (ys[0] * width + xs[1]);
    const unsigned char* p01 = texels + 4 * (ys[1] * width + xs[0]);
    const unsigned char* p11 = texels + 4 * (ys[1] * width + xs[1]);
    for (int k = 0; k < 4; k++) {
        float top = p00[k] + (p10[k] - p00[k]) * ax;
        float bot = p01[k] + (p11[k] - p01[k]) * ax;
        out[k] = (int)(top + (bot - top) * ay + 0.5f);
    }
}

static int AlphaPasses(int func, int a, int ref)
{
    switch (func) {
    case kGfxAlphaNever:
        return 0;
    case kGfxAlphaLess:
        return a < ref;
    case kGfxAlphaLEqual:
        return a <= ref;
    case kGfxAlphaEqual:
        return a == ref;
    case kGfxAlphaGEqual:
        return a >= ref;
    case kGfxAlphaGreater:
        return a > ref;
    case kGfxAlphaNotEqual:
        return a != ref;
    }
    return 1;
}

/** Alpha test, Z test, the blend and the frame / Z writes for one pixel. */
void cGfxSoftwareBackend::shadePixel(const sGfxRenderState& st, int x, int y, float z, const int colour[4])
{
    int i = y * kGfxScreenWidth + x;
    unsigned char* fb = mFrame + 4 * i;
    bool writeRgb = true, writeA = true, writeZ = st.mZWrite != 0;
    if (st.mAlphaTest && !AlphaPasses(st.mAlphaFunc, colour[3], st.mAlphaRef)) {
        switch (st.mAlphaFail) {
        case kGfxAFailKeep:
            return;
        case kGfxAFailFbOnly:
            writeZ = false;
            break;
        case kGfxAFailZbOnly:
            writeRgb = writeA = false;
            break;
        case kGfxAFailRgbOnly:
            writeA = writeZ = false;
            break;
        }
    }
    if ((st.mStencil & kGfxStencilTest) && mStencil[i] != st.mStencilRef)
        return;
    if (st.mZTest) {
        float zb = mDepth[i];
        bool pass = st.mZFunc == kGfxZAlways || (st.mZFunc == kGfxZGEqual && z >= zb)
                    || (st.mZFunc == kGfxZGreater && z > zb);
        if (!pass)
            return;
    }
    if (st.mStencil & kGfxStencilWrite)
        mStencil[i] = st.mStencilRef;
    writeRgb = writeRgb && !(st.mWriteMask & kGfxWriteNoRgb);
    writeA = writeA && !(st.mWriteMask & kGfxWriteNoAlpha);
    if (writeRgb) {
        int out[3];
        for (int k = 0; k < 3; k++) {
            if (!st.mBlend) {
                out[k] = colour[k];
                continue;
            }
            int in[3] = {colour[k], fb[k], 0};
            int c = st.mBlendC == kGfxBlendAs ? colour[3] : (st.mBlendC == kGfxBlendAd ? fb[3] : st.mBlendFix);
            int v = (((in[st.mBlendA] - in[st.mBlendB]) * c) >> 7) + in[st.mBlendD];
            out[k] = v < 0 ? 0 : (v > 255 ? 255 : v);
        }
        fb[0] = (unsigned char)out[0], fb[1] = (unsigned char)out[1], fb[2] = (unsigned char)out[2];
    }
    if (writeA)
        fb[3] = (unsigned char)(colour[3] > 255 ? 255 : colour[3]);
    if (writeZ)
        mDepth[i] = z;
}

// ---- lines ------------------------------------------------------------------------------------------------------

/**
 * A wireframe line (3D records, SSX3_GFX_BOXES): clipped to the near side (z >= 0, as triangles), projected (pixel i
 * sampled at i), clipped to the scissor and stepped one pixel along its longer axis; opaque, the vertex colour, alpha
 * 0x80, no Z test or write.
 */
void cGfxSoftwareBackend::drawLine(const sGfxRenderState& st, const sGfxVertex& a, const sGfxVertex& b)
{
    sGfxVertex p = a, q = b;
    if (p.mZ < 0.0f && q.mZ < 0.0f)
        return;
    if (p.mZ < 0.0f)
        p = Lerp(p, q, p.mZ / (p.mZ - q.mZ));
    else if (q.mZ < 0.0f)
        q = Lerp(q, p, q.mZ / (q.mZ - p.mZ));
    if (p.mW <= 1e-6f || q.mW <= 1e-6f)
        return;
    float x0 = (p.mX / p.mW + 1.0f) * (kGfxScreenWidth * 0.5f), y0 = (1.0f - p.mY / p.mW) * (kGfxScreenHeight * 0.5f);
    float x1 = (q.mX / q.mW + 1.0f) * (kGfxScreenWidth * 0.5f), y1 = (1.0f - q.mY / q.mW) * (kGfxScreenHeight * 0.5f);
    // Liang-Barsky against the scissor's sample points
    float lo[2] = {(float)st.mScissor[0] - 0.5f, (float)st.mScissor[1] - 0.5f};
    float hi[2] = {(float)st.mScissor[2] + 0.49f, (float)st.mScissor[3] + 0.49f};
    float t0 = 0.0f, t1 = 1.0f, d[2] = {x1 - x0, y1 - y0}, o[2] = {x0, y0};
    for (int axis = 0; axis < 2; axis++) {
        float num[2] = {o[axis] - lo[axis], hi[axis] - o[axis]};
        float den[2] = {-d[axis], d[axis]};
        for (int side = 0; side < 2; side++) {
            if (den[side] == 0.0f) {
                if (num[side] < 0.0f)
                    return;
                continue;
            }
            float t = num[side] / den[side];
            if (den[side] < 0.0f) {
                if (t > t1)
                    return;
                if (t > t0)
                    t0 = t;
            } else {
                if (t < t0)
                    return;
                if (t < t1)
                    t1 = t;
            }
        }
    }
    float sx = x0 + d[0] * t0, sy = y0 + d[1] * t0, ex = x0 + d[0] * t1, ey = y0 + d[1] * t1;
    float len = fabsf(ex - sx) > fabsf(ey - sy) ? fabsf(ex - sx) : fabsf(ey - sy);
    int steps = (int)ceilf(len);
    if (steps > 4 * (kGfxScreenWidth + kGfxScreenHeight))
        steps = 4 * (kGfxScreenWidth + kGfxScreenHeight);
    for (int k = 0; k <= steps; k++) {
        float t = steps ? (float)k / (float)steps : 0.0f;
        int x = (int)floorf(sx + (ex - sx) * t + 0.5f), y = (int)floorf(sy + (ey - sy) * t + 0.5f);
        if (x < st.mScissor[0] || x > st.mScissor[2] || y < st.mScissor[1] || y > st.mScissor[3])
            continue;
        if (x < 0 || x >= kGfxScreenWidth || y < 0 || y >= kGfxScreenHeight)
            continue;
        unsigned char* px = mFrame + 4 * (y * kGfxScreenWidth + x);
        px[0] = p.mR, px[1] = p.mG, px[2] = p.mB, px[3] = 0x80;
    }
}
