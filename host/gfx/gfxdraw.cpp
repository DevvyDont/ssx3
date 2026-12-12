// Host platform layer: plat/gfx, the draw list's storage and the PS2 draw order (see gfxdraw.h).

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "framepace.h"
#include "gfxdraw.h"

static float sDisplayAspect = 4.0f / 3.0f;

float GfxDisplayAspect()
{
    return sDisplayAspect;
}

void GfxSetDisplayAspect(float aspect)
{
    sDisplayAspect = aspect > 0.1f ? aspect : 4.0f / 3.0f;
}

const char* GfxGetEnv(const char* name)
{
    const char* v = getenv(name);
    return v && *v ? v : 0;
}

const char* GfxSubFrameSuffix(const sGfxDrawList& list)
{
    static char sSuffix[16];
    sSuffix[0] = 0;
    if (list.mSubFrame > 0)
        snprintf(sSuffix, sizeof sSuffix, "_%02d", list.mSubFrame);
    return sSuffix;
}

void GfxDrawListReset(sGfxDrawList* list)
{
    list->mNumVertices = 0;
    list->mNumDraws = 0;
    list->mNumRecords = 0;
    list->mNumViews = 0;
    list->mNumPasses = 0;
    list->mNumZSamples = 0;
    list->mNumProjs = 0;
    list->mNumFx = 0;
    list->mNumFxData = 0;
}

void GfxDrawListFree(sGfxDrawList* list)
{
    free(list->mVertices);
    free(list->mDraws);
    free(list->mRecords);
    free(list->mViews);
    free(list->mPasses);
    free(list->mZSamples);
    free(list->mProjs);
    free(list->mFx);
    free(list->mFxData);
    list->mProjs = 0;
    list->mFx = 0;
    list->mFxData = 0;
    list->mMaxProjs = list->mMaxFx = list->mMaxFxData = 0;
    list->mPasses = 0;
    list->mZSamples = 0;
    list->mMaxPasses = list->mMaxZSamples = 0;
    list->mVertices = 0;
    list->mDraws = 0;
    list->mRecords = 0;
    list->mViews = 0;
    list->mMaxVertices = list->mMaxDraws = list->mMaxRecords = list->mMaxViews = 0;
    GfxDrawListReset(list);
}

/** Grows @p *array (of @p size-byte items, @p *max of them) to hold @p need. @return 0 when out of memory */
static int Grow(void** array, int* max, int need, int first, size_t size)
{
    if (need <= *max)
        return 1;
    int n = *max ? *max : first;
    while (n < need)
        n *= 2;
    void* p = realloc(*array, size * n);
    if (!p)
        return 0;
    *array = p;
    *max = n;
    return 1;
}

static sGfxDrawList* sFadeList;     ///< round N3E: the list the fade's first draw went to (0: none yet)
static int sFadeFirst;              ///< and its index
static float sFadeAlpha = 1.0f;     ///< the fade under way (1: none)

void GfxUiFadeBegin(float alpha)
{
    sFadeAlpha = alpha < 0.0f ? 0.0f : alpha;
    sFadeList = 0;
}

void GfxUiFadeEnd()
{
    if (sFadeList) {
        for (int i = sFadeFirst; i < sFadeList->mNumDraws; i++) {
            sGfxDraw* d = &sFadeList->mDraws[i];
            if (!d->mState.mBlend) {        // opaque: blended as the UI's translucent draws are
                d->mState.mBlend = 1;
                d->mState.mBlendA = 0, d->mState.mBlendB = 1, d->mState.mBlendC = 0, d->mState.mBlendD = 1;
            }
            sGfxVertex* v = sFadeList->mVertices + d->mFirstVertex;
            for (int k = 0; k < d->mNumVertices; k++)
                v[k].mA = (unsigned char)(v[k].mA * sFadeAlpha + 0.5f);
        }
    }
    sFadeList = 0;
    sFadeAlpha = 1.0f;
}

static const void* sMarkKey;        ///< round N8: the world mark under way (0: none)
static sGfxWorldMark sMark;         ///< and its state

void GfxWorldMarkBegin(const void* key, const float anchor[3], const float toLayout[4][4])
{
    sMarkKey = GfxPaceKeep() ? key : 0;
    if (!sMarkKey)
        return;
    memcpy(sMark.mAnchor, anchor, sizeof sMark.mAnchor);
    sMark.mLayoutW = 640.0f;
    sMark.mLayoutH = 480.0f;
    memcpy(sMark.mToLayout, toLayout, sizeof sMark.mToLayout);
}

void GfxWorldMarkEnd()
{
    sMarkKey = 0;
}

static const char* sFlareKey;       ///< round F2: the sun's flare under way (0: none)
static sGfxFlare sFlare;            ///< its sun
static float sFlareFactors[32];     ///< draw j's factor
static int sFlareNext, sFlareCount; ///< the next draw's j, and how many are tagged

void GfxFlareTag(const void* key, const sGfxWorldMark* mark, const float* factors, int count)
{
    sFlareKey = key && mark && count > 0 ? (const char*)key : 0;
    if (!sFlareKey)
        return;
    sFlare.mMark = *mark;
    sFlareCount = count < 32 ? count : 32;
    memcpy(sFlareFactors, factors, sizeof(float) * (size_t)sFlareCount);
    sFlareNext = 0;
}

sGfxVertex* GfxDrawListAdd(sGfxDrawList* list, const sGfxRenderState& state, int numVertices,
                           const unsigned int* sortState, int sortView)
{
    if (list->mNumVertices + numVertices > list->mMaxVertices) {
        int n = list->mMaxVertices ? list->mMaxVertices : 4096;
        while (n < list->mNumVertices + numVertices)
            n *= 2;
        sGfxVertex* v = (sGfxVertex*)realloc(list->mVertices, sizeof(sGfxVertex) * n);
        if (!v)
            return 0;
        list->mVertices = v;
        list->mMaxVertices = n;
    }
    if (list->mNumDraws + 1 > list->mMaxDraws) {
        int n = list->mMaxDraws ? list->mMaxDraws * 2 : 512;
        sGfxDraw* d = (sGfxDraw*)realloc(list->mDraws, sizeof(sGfxDraw) * n);
        if (!d)
            return 0;
        list->mDraws = d;
        list->mMaxDraws = n;
    }
    if (sFadeAlpha < 1.0f && !sFadeList) {
        sFadeList = list;           // round N3E: a UI fade's first draw
        sFadeFirst = list->mNumDraws;
    }
    sGfxDraw* d = &list->mDraws[list->mNumDraws++];
    d->mState = state;
    d->mFirstVertex = list->mNumVertices;
    d->mNumVertices = numVertices;
    d->mRecord = -1;
    d->mPass = -1;
    d->mTarget = -1;
    d->mOverlay = 0;
    d->mOverlayTo = 0;
    d->mOverlayMix = 0.0f;
    d->mUiTag = GfxUiCurrentTag();
    d->mUiPart = GfxUiCurrentPart();
    d->mWarpX[0] = d->mWarpX[1] = 0.0f;
    d->mWarpEdge[0] = d->mWarpEdge[1] = kGfxWarpCentre;
    memcpy(d->mSortState, sortState, sizeof d->mSortState);
    d->mSortView = sortView;
    d->mProj = -1;
    d->mFx = -1;
    d->mProjected = 0;
    sGfxVertex* v = list->mVertices + list->mNumVertices;
    list->mNumVertices += numVertices;
    if (sMarkKey)                   // round N8: a world mark's draw (its own entry: the pacer pairs them by key)
        GfxDrawListAddFx(list, kGfxFxWorldMark, sMarkKey, &sMark, (int)sizeof sMark, 0);
    if (sFlareKey && sFlareNext < sFlareCount) {     // round F2: a sprite of the sun's flare, keyed by its place
        sFlare.mFactor = sFlareFactors[sFlareNext];
        GfxDrawListAddFx(list, kGfxFxFlare, sFlareKey + sFlareNext++, &sFlare, (int)sizeof sFlare, 0);
    }
    return v;
}

sGfxRecord* GfxDrawListAddRecord(sGfxDrawList* list, const sGfxRenderState& state, const unsigned int* sortState,
                                 int sortView)
{
    if (!Grow((void**)&list->mRecords, &list->mMaxRecords, list->mNumRecords + 1, 256, sizeof(sGfxRecord)))
        return 0;
    if (!GfxDrawListAdd(list, state, 0, sortState, sortView))
        return 0;
    sGfxDraw* d = &list->mDraws[list->mNumDraws - 1];
    d->mRecord = list->mNumRecords;
    sGfxRecord* r = &list->mRecords[list->mNumRecords++];
    memset(r, 0, sizeof *r);
    return r;
}

sGfxPass* GfxDrawListInsertPass(sGfxDrawList* list, const sGfxPass& pass, int before)
{
    if (!Grow((void**)&list->mPasses, &list->mMaxPasses, list->mNumPasses + 1, 8, sizeof(sGfxPass)))
        return 0;
    static const unsigned int kNoWords[5] = {0, 0, 0, 0, 0};
    sGfxRenderState st;
    memset(&st, 0, sizeof st);
    if (!GfxDrawListAdd(list, st, 0, kNoWords, -1))
        return 0;
    sGfxDraw d = list->mDraws[list->mNumDraws - 1];
    d.mPass = list->mNumPasses;
    if (before < 0 || before > list->mNumDraws - 1)
        before = list->mNumDraws - 1;
    memmove(&list->mDraws[before + 1], &list->mDraws[before],
            sizeof(sGfxDraw) * (size_t)(list->mNumDraws - 1 - before));
    list->mDraws[before] = d;
    sGfxPass* p = &list->mPasses[list->mNumPasses++];
    *p = pass;
    return p;
}

void GfxDrawListMoveToFront(sGfxDrawList* list, int first)
{
    int n = list->mNumDraws, m = n - first;
    if (first <= 0 || m <= 0)
        return;
    sGfxDraw* t = (sGfxDraw*)malloc(sizeof(sGfxDraw) * (size_t)m);
    if (!t)
        return;
    memcpy(t, list->mDraws + first, sizeof(sGfxDraw) * (size_t)m);
    memmove(list->mDraws + m, list->mDraws, sizeof(sGfxDraw) * (size_t)first);
    memcpy(list->mDraws, t, sizeof(sGfxDraw) * (size_t)m);
    free(t);
}

void GfxDrawListPlaceAfter(sGfxDrawList* list, int first, const int* after)
{
    int n = list->mNumDraws, m = n - first;
    if (m <= 0)
        return;
    sGfxDraw* t = (sGfxDraw*)malloc(sizeof(sGfxDraw) * (size_t)n);
    if (!t)
        return;
    int out = 0, k = 0;
    for (int d = 0; d < first; d++) {
        t[out++] = list->mDraws[d];
        for (; k < m && after[k] == d; k++)
            t[out++] = list->mDraws[first + k];
    }
    for (; k < m; k++)
        t[out++] = list->mDraws[first + k];
    memcpy(list->mDraws, t, sizeof(sGfxDraw) * (size_t)n);
    free(t);
}

void cGfxBackend::CreateTarget(int id, int width, int height)
{
    unsigned char* zero = (unsigned char*)calloc((size_t)width * height, 4);
    if (zero)
        CreateTexture(id, width, height, zero, 1, 0.0f);
    free(zero);
}

void cGfxTeeBackend::CreateTarget(int id, int width, int height)
{
    mFirst->CreateTarget(id, width, height);
    mSecond->CreateTarget(id, width, height);
}

int GfxDrawListAddZSample(sGfxDrawList* list, const sGfxZSample& sample)
{
    if (!Grow((void**)&list->mZSamples, &list->mMaxZSamples, list->mNumZSamples + 1, 64, sizeof(sGfxZSample)))
        return 0;
    list->mZSamples[list->mNumZSamples++] = sample;
    return 1;
}

int GfxFxEnabled(int kind)
{
    static int sMask = -1;
    if (sMask < 0) {
        const char* e = GfxGetEnv("SSX3_GFX_FX");
        if (!e || !strcmp(e, "1")) {
            sMask = kGfxFxFog | kGfxFxGlow | kGfxFxTint | kGfxFxLens | kGfxFxShadow;
        } else {
            sMask = 0;
            sMask |= strstr(e, "fog") ? kGfxFxFog : 0;
            sMask |= strstr(e, "glow") ? kGfxFxGlow : 0;
            sMask |= strstr(e, "tint") ? kGfxFxTint : 0;
            sMask |= strstr(e, "lens") ? kGfxFxLens : 0;
            sMask |= strstr(e, "shadow") ? kGfxFxShadow : 0;
        }
    }
    return (sMask & kind) != 0;
}

int GfxDrawListAddView(sGfxDrawList* list, const float clip[4][4])
{
    for (int i = list->mNumViews - 1; i >= 0; i--)
        if (!memcmp(list->mViews[i].mClip, clip, sizeof list->mViews[i].mClip))
            return i;
    if (!Grow((void**)&list->mViews, &list->mMaxViews, list->mNumViews + 1, 16, sizeof(sGfxView)))
        return -1;
    memcpy(list->mViews[list->mNumViews].mClip, clip, sizeof list->mViews[0].mClip);
    return list->mNumViews++;
}

int GfxDrawListAddProj(sGfxDrawList* list, const float screenWorld[4][4])
{
    for (int i = list->mNumProjs - 1; i >= 0; i--)
        if (!memcmp(list->mProjs[i].mScreenWorld, screenWorld, sizeof list->mProjs[i].mScreenWorld))
            return i;
    if (!Grow((void**)&list->mProjs, &list->mMaxProjs, list->mNumProjs + 1, 16, sizeof(sGfxProj)))
        return -1;
    memcpy(list->mProjs[list->mNumProjs].mScreenWorld, screenWorld, sizeof list->mProjs[0].mScreenWorld);
    return list->mNumProjs++;
}

unsigned char* GfxDrawListAddFx(sGfxDrawList* list, int kind, const void* key, const void* data, int size,
                                int maxVertices)
{
    int padded = (size + 15) & ~15;     // each state 16-byte aligned (they hold floats and pointers)
    if (list->mNumDraws <= 0 || size < 0
        || !Grow((void**)&list->mFx, &list->mMaxFx, list->mNumFx + 1, 64, sizeof(sGfxFx))
        || !Grow((void**)&list->mFxData, &list->mMaxFxData, list->mNumFxData + padded, 65536, 1))
        return 0;
    sGfxFx& f = list->mFx[list->mNumFx];
    f.mKind = kind;
    f.mKey = key;
    f.mData = list->mNumFxData;
    f.mSize = size;
    f.mMaxVertices = maxVertices;
    unsigned char* state = list->mFxData + list->mNumFxData;
    if (size > 0 && data)
        memcpy(state, data, (size_t)size);
    list->mNumFxData += padded;
    list->mDraws[list->mNumDraws - 1].mFx = list->mNumFx++;
    return state;
}

void GfxScreenToClip(float m[4][4])
{
    // ToClip: x' = x / 320 - w, y' = w - y / 224, z' = w - z, w' = w
    memset(m, 0, sizeof(float) * 16);
    m[0][0] = 1.0f / (kGfxScreenWidth * 0.5f);
    m[3][0] = -1.0f;
    m[1][1] = -1.0f / (kGfxScreenHeight * 0.5f);
    m[3][1] = 1.0f;
    m[2][2] = -1.0f;
    m[3][2] = 1.0f;
    m[3][3] = 1.0f;
}

int GfxBoxesEnabled()
{
    static int sBoxes = -1;
    if (sBoxes < 0) {
        const char* v = GfxGetEnv("SSX3_GFX_BOXES");
        if (!v || *v == '0')
            sBoxes = 0;
        else if (!strcmp(v, "models"))
            sBoxes = kGfxBoxesModels;
        else if (!strcmp(v, "patches"))
            sBoxes = kGfxBoxesPatches;
        else
            sBoxes = kGfxBoxesModels | kGfxBoxesPatches;
    }
    return sBoxes;
}

int GfxTerrainEnabled()
{
    static int sTerrain = -1;
    if (sTerrain < 0) {
        const char* v = GfxGetEnv("SSX3_GFX_TERRAIN");
        sTerrain = !v || *v != '0';
    }
    return sTerrain;
}

int GfxModelsEnabled()
{
    static int sModels = -1;
    if (sModels < 0) {
        const char* v = GfxGetEnv("SSX3_GFX_MODELS");
        sModels = !v || *v != '0';
    }
    return sModels;
}

static int sLean;                       // GfxSetLean

int GfxEffectsEnabled()
{
    static int sEffects = -1;
    if (sEffects < 0) {
        const char* v = GfxGetEnv("SSX3_GFX_EFFECTS");
        sEffects = !v || *v != '0';
    }
    return sEffects && !sLean;
}

int GfxLean()
{
    return sLean;
}

void GfxSetLean(int on)
{
    sLean = on;
}

int GfxMipsEnabled()
{
    static int sMips = -1;
    if (sMips < 0) {
        const char* v = GfxGetEnv("SSX3_GFX_MIPS");
        sMips = !v || *v != '0';
    }
    return sMips;
}

float GfxMipLevel(float w, int levels, float lodK)
{
    if (levels <= 1 || !(w > 0.0f) || !GfxMipsEnabled())
        return 0.0f;
    float lod = log2f(w) + lodK;
    float top = (float)(levels - 1);
    return lod < 0.0f ? 0.0f : (lod > top ? top : lod);
}

int GfxAtEyeClip(const float world[4][4], const float view[4][4], float out[4][4])
{
    // the eye e: e x view[0..2][c] = -view[3][c] for the columns c = x, y, w (Cramer's rule, double)
    static const int kCol[3] = {0, 1, 3};
    double a[3][3], b[3];
    for (int r = 0; r < 3; r++) {
        for (int k = 0; k < 3; k++)
            a[r][k] = view[k][kCol[r]];
        b[r] = -(double)view[3][kCol[r]];
    }
    double det = a[0][0] * (a[1][1] * a[2][2] - a[1][2] * a[2][1]) - a[0][1] * (a[1][0] * a[2][2] - a[1][2] * a[2][0])
                 + a[0][2] * (a[1][0] * a[2][1] - a[1][1] * a[2][0]);
    double scale = fabs(a[2][0]) + fabs(a[2][1]) + fabs(a[2][2]);   // the w column: 0 when orthographic
    if (!(scale > 1e-12) || !(fabs(det) > 1e-12 * scale)) {
        for (int i = 0; i < 4; i++)
            for (int j = 0; j < 4; j++)
                out[i][j] = world[i][0] * view[0][j] + world[i][1] * view[1][j] + world[i][2] * view[2][j]
                            + world[i][3] * view[3][j];
        return 0;
    }
    double eye[3];
    for (int k = 0; k < 3; k++) {
        double t[3][3];
        memcpy(t, a, sizeof t);
        for (int r = 0; r < 3; r++)
            t[r][k] = b[r];
        eye[k] = (t[0][0] * (t[1][1] * t[2][2] - t[1][2] * t[2][1]) - t[0][1] * (t[1][0] * t[2][2] - t[1][2] * t[2][0])
                  + t[0][2] * (t[1][0] * t[2][1] - t[1][1] * t[2][0])) / det;
    }
    for (int j = 0; j < 4; j++) {
        for (int i = 0; i < 3; i++)
            out[i][j] = (float)((double)world[i][0] * view[0][j] + (double)world[i][1] * view[1][j]
                                + (double)world[i][2] * view[2][j] + (double)world[i][3] * view[3][j]);
        // row 3: the point (eye, 1) x w, where the object's translation was: x, y and w come out 0, z the depth offset
        out[3][j] = (float)(world[3][3] * (eye[0] * view[0][j] + eye[1] * view[1][j] + eye[2] * view[2][j]
                                           + (double)view[3][j]));
    }
    return 1;
}

void GfxMeshVertex(const sGfxRecord& rec, const float clip[4][4], int i, sGfxVertex* out)
{
    const sGfxModelVertex& v = rec.mMeshVertices[i];
    for (int j = 0; j < 4; j++)
        (&out->mX)[j] = v.mX * clip[0][j] + v.mY * clip[1][j] + v.mZ * clip[2][j] + clip[3][j];
    if (rec.mUvMode == 2) {
        const float(*t)[2] = rec.mUvMatrix;
        out->mU = v.mU * t[0][0] + v.mV * t[1][0] + t[2][0];
        out->mV = v.mU * t[0][1] + v.mV * t[1][1] + t[2][1];
    } else if (rec.mUvMode == 8) {
        // VU1.md §5 mode 8 / 0x100: (u, v) = T0.xy n.x + T1.xy n.y + T2.xy n.z + T3.xy, n the batch's third array
        const float(*t)[2] = rec.mUvMatrix;
        float nx = v.mNx, ny = v.mNy, nz = v.mNz;
        if (rec.mUvFromColours) {
            const unsigned char* c = rec.mColours ? rec.mColours + 4 * i : 0;
            nx = c ? c[0] * (1.0f / 32768.0f) : 0.0f;
            ny = c ? c[1] * (1.0f / 32768.0f) : 0.0f;
            nz = c ? c[2] * (1.0f / 32768.0f) : 0.0f;
        }
        out->mU = t[0][0] * nx + t[1][0] * ny + t[2][0] * nz + t[3][0];
        out->mV = t[0][1] * nx + t[1][1] * ny + t[2][1] * nz + t[3][1];
    } else {
        out->mU = v.mU, out->mV = v.mV;
    }
    const unsigned char* c = rec.mColours ? rec.mColours + 4 * i : rec.mColour;
    out->mR = c[0], out->mG = c[1], out->mB = c[2], out->mA = c[3];
}

int GfxImmediateEnabled()
{
    static int sImmediate = -1;
    if (sImmediate < 0) {
        const char* v = GfxGetEnv("SSX3_GFX_2D");
        sImmediate = !v || *v != '0';
    }
    return sImmediate;
}

const unsigned short* GfxPatchGridIndices()
{
    static unsigned short sIndices[kGfxPatchIndices];
    static int sBuilt;
    if (!sBuilt) {
        const int n = kGfxPatchGrid;
        int k = 0;
        for (int r = 0; r + 1 < n; r++) {
            for (int c = 0; c + 1 < n; c++) {
                // chain 1's strip (r, c) (r + 1, c) (r, c + 1) (r + 1, c + 1): two triangles per cell
                unsigned short a = (unsigned short)(r * n + c), b = (unsigned short)((r + 1) * n + c);
                sIndices[k++] = a, sIndices[k++] = b, sIndices[k++] = (unsigned short)(a + 1);
                sIndices[k++] = b, sIndices[k++] = (unsigned short)(b + 1), sIndices[k++] = (unsigned short)(a + 1);
            }
        }
        sBuilt = 1;
    }
    return sIndices;
}

void GfxTerrainShade(const int base[4], const int lm[4], int out[4])
{
    for (int k = 0; k < 3; k++) {
        int d = base[k] - lm[k];                        // a negative difference ends at 0 (COLCLAMP)
        int v = d > 0 ? (d * lm[3]) >> 7 : 0;
        out[k] = v > 255 ? 255 : v;
    }
    out[3] = base[3] > 255 ? 255 : base[3];         // round V2: the base pass's As (FRAME_2 masks alpha)
}

/** World point (@p x, @p y, @p z) through view @p m into a line vertex of colour @p rgb. */
static void WirePoint(sGfxVertex* v, const float m[4][4], float x, float y, float z, unsigned int rgb)
{
    v->mX = m[0][0] * x + m[1][0] * y + m[2][0] * z + m[3][0];
    v->mY = m[0][1] * x + m[1][1] * y + m[2][1] * z + m[3][1];
    v->mZ = m[0][2] * x + m[1][2] * y + m[2][2] * z + m[3][2];
    v->mW = m[0][3] * x + m[1][3] * y + m[2][3] * z + m[3][3];
    v->mU = v->mV = 0.0f;
    v->mR = (unsigned char)(rgb >> 16), v->mG = (unsigned char)(rgb >> 8), v->mB = (unsigned char)rgb;
    v->mA = 0x80;
}

/** P(s, t) of a patch's power-basis vectors (TERRAIN.md §3): coeff[4a + k] multiplies s^(3-k) t^(3-a). */
static void PatchPoint(const sGfxRecord& rec, float s, float t, float* p)
{
    float bs[4] = {s * s * s, s * s, s, 1.0f}, bt[4] = {t * t * t, t * t, t, 1.0f};
    for (int e = 0; e < 3; e++) {
        float sum = 0.0f;
        for (int a = 0; a < 4; a++) {
            float row = 0.0f;
            for (int k = 0; k < 4; k++)
                row += rec.mCoeff[4 * a + k][e] * bs[k];
            sum += row * bt[a];
        }
        p[e] = sum;
    }
}

int GfxRecordWireframe(const sGfxDrawList& list, const sGfxRecord& rec, sGfxVertex* out)
{
    if (rec.mView < 0 || rec.mView >= list.mNumViews || rec.mKind == kGfxRecordMesh)
        return 0;
    if (!(GfxBoxesEnabled() & (rec.mKind == kGfxRecordModel ? kGfxBoxesModels : kGfxBoxesPatches)))
        return 0;
    const float(*m)[4] = list.mViews[rec.mView].mClip;
    int n = 0;
    if (rec.mKind == kGfxRecordModel) {
        // mClip: the view test (0 inside, 2 crossing: GMClipCodes); flags 0x20: crossing the guard band too
        unsigned int rgb = rec.mClip == 0 ? 0x40FF40u : ((rec.mFlags & 0x20) ? 0xFF8020u : 0xFFFF40u);
        const float* lo = rec.mMin;
        const float* hi = rec.mMax;
        for (int i = 0; i < 12; i++) {
            // edge i: axis i / 4, the other two axes from the bits of i % 4
            int axis = i / 4, b0 = i & 1, b1 = (i >> 1) & 1;
            float a[3], b[3];
            for (int e = 0; e < 3; e++) {
                int bit = e == axis ? 0 : (e == (axis + 1) % 3 ? b0 : b1);
                a[e] = bit ? hi[e] : lo[e];
                b[e] = e == axis ? hi[e] : a[e];
            }
            WirePoint(&out[n++], m, a[0], a[1], a[2], rgb);
            WirePoint(&out[n++], m, b[0], b[1], b[2], rgb);
        }
        return n;
    }
    if (rec.mKind != kGfxRecordPatch)
        return 0;
    const unsigned char* l = rec.mEdgeLods;
    unsigned int rgb = 0xFF60FFu;                               // mixed
    if (l[0] == l[1] && l[0] == l[2] && l[0] == l[3])
        rgb = l[0] == 8 ? 0xFF6050u : (l[0] == 6 ? 0x50FF60u : 0x6080FFu);
    enum { kSegments = 8 };
    // the four edges (s = 0, s = 1, t = 0, t = 1) and the iso-lines s = 1/2, t = 1/2
    static const float kFixed[6] = {0.0f, 1.0f, 0.0f, 1.0f, 0.5f, 0.5f};
    for (int c = 0; c < 6; c++) {
        int fixS = c == 0 || c == 1 || c == 4;
        unsigned int col = c < 4 ? rgb : ((rgb >> 1) & 0x7F7F7Fu);
        float prev[3];
        for (int k = 0; k <= kSegments; k++) {
            float u = (float)k / kSegments, p[3];
            if (fixS)
                PatchPoint(rec, kFixed[c], u, p);
            else
                PatchPoint(rec, u, kFixed[c], p);
            if (k > 0) {
                WirePoint(&out[n++], m, prev[0], prev[1], prev[2], col);
                WirePoint(&out[n++], m, p[0], p[1], p[2], col);
            }
            prev[0] = p[0], prev[1] = p[1], prev[2] = p[2];
        }
    }
    return n;
}

unsigned int GfxPs2SortKey(const unsigned int* s)
{
    // the draw layer (word 2 bits 5-9): layer 0 first
    unsigned int layerRank = 31 - ((s[2] & 0x3E0) >> 5);
    // the alpha-sort mode (word 1 bits 0-1): 0 first, then 1, then 2 by its sort key (word 2 bits 10-28, high first;
    // not masked to 10 bits, as in retail: a key above 0x3FF spills into the layer bits), then 3
    unsigned int alphaRank;
    switch (s[1] & 3) {
    case 0:
        alphaRank = 0x3FF;
        break;
    case 1:
        alphaRank = 0x3FE;
        break;
    case 2:
        alphaRank = (s[2] & 0x1FFFFC00) >> 10;
        break;
    default:
        alphaRank = 0;
        break;
    }
    // the VU1 program type (word 0 bits 6-9): snow 5, patches 2 / 1, models and strips 3, characters 6 / 7,
    // particles 4 / 8, then GS-direct 0 (sprites, text)
    unsigned int programRank;
    switch ((s[0] & 0x3C0) >> 6) {
    case 5:
        programRank = 6;
        break;
    case 2:
        programRank = 5;
        break;
    case 1:
        programRank = 4;
        break;
    case 3:
        programRank = 3;
        break;
    case 6:
    case 7:
        programRank = 2;
        break;
    case 4:
    case 8:
        programRank = 1;
        break;
    default:
        programRank = 0;
        break;
    }
    // the textures (sTextureState: context 1 in the low half, context 2 in the high half of word 4): higher id first
    int tex0 = (short)(s[4] & 0xFFFF);
    int tex1 = (int)s[4] >> 16;
    unsigned int texBits = 0;
    if (tex0 >= 0)
        texBits = (unsigned int)tex0;
    if (tex1 >= 0)
        texBits |= (unsigned int)(tex1 & 0xF) << 6;
    texBits &= 0x3FF;
    return (layerRank << 26) | (alphaRank << 16) | (programRank << 13) | (texBits << 3);
}

/** qsort order of unsigned 64-bit keys, ascending. */
static int CompareU64(const void* a, const void* b)
{
    unsigned long long x = *(const unsigned long long*)a, y = *(const unsigned long long*)b;
    return x < y ? -1 : (x > y ? 1 : 0);
}

/** A hash of a draw's bucket identity (its view and draw-state words). */
static unsigned int BucketHash(const sGfxDraw& d)
{
    unsigned int h = 2166136261u ^ (unsigned int)d.mSortView;
    for (int i = 0; i < 5; i++)
        h = (h ^ d.mSortState[i]) * 16777619u;
    return h ^ (h >> 15);
}

void GfxDrawListSortLikePs2(sGfxDrawList* list)
{
    int n = list->mNumDraws;
    if (n < 2)
        return;
    // buckets in creation order: the first draw of each, its key; the draws of a bucket chained in list order
    int slots = 64;
    while (slots < 2 * n)
        slots *= 2;
    int* table = (int*)malloc(sizeof(int) * slots);         // bucket index per hash slot, -1 empty
    int* firstDraw = (int*)malloc(sizeof(int) * n);
    int* lastDraw = (int*)malloc(sizeof(int) * n);
    int* nextDraw = (int*)malloc(sizeof(int) * n);
    unsigned int* key = (unsigned int*)malloc(sizeof(unsigned int) * n);
    int* order = (int*)malloc(sizeof(int) * n);
    sGfxDraw* sorted = (sGfxDraw*)malloc(sizeof(sGfxDraw) * n);
    if (!table || !firstDraw || !lastDraw || !nextDraw || !key || !order || !sorted) {
        free(table), free(firstDraw), free(lastDraw), free(nextDraw), free(key), free(order), free(sorted);
        return;
    }
    memset(table, 0xFF, sizeof(int) * slots);
    int buckets = 0;
    for (int i = 0; i < n; i++) {
        const sGfxDraw& d = list->mDraws[i];
        nextDraw[i] = -1;
        unsigned int h = BucketHash(d) & (unsigned int)(slots - 1);
        int b;
        for (;; h = (h + 1) & (unsigned int)(slots - 1)) {
            b = table[h];
            if (b < 0)
                break;
            const sGfxDraw& f = list->mDraws[firstDraw[b]];
            if (f.mSortView == d.mSortView && !memcmp(f.mSortState, d.mSortState, sizeof d.mSortState))
                break;
        }
        if (b < 0) {
            b = buckets++;
            table[h] = b;
            firstDraw[b] = lastDraw[b] = i;
            key[b] = GfxPs2SortKey(d.mSortState);
            order[b] = b;
        } else {
            nextDraw[lastDraw[b]] = i;
            lastDraw[b] = i;
        }
    }
    // stable: decreasing key, ties in creation order (the retail radix sort on the complemented key)
    unsigned long long* pairs = (unsigned long long*)malloc(sizeof(unsigned long long) * buckets);
    if (pairs) {
        for (int b = 0; b < buckets; b++)
            pairs[b] = (unsigned long long)~key[b] << 32 | (unsigned int)b;
        qsort(pairs, (size_t)buckets, sizeof pairs[0], CompareU64);
        for (int b = 0; b < buckets; b++)
            order[b] = (int)(unsigned int)pairs[b];
        free(pairs);
    }
    int m = 0;
    for (int k = 0; k < buckets; k++)
        for (int i = firstDraw[order[k]]; i >= 0; i = nextDraw[i])
            sorted[m++] = list->mDraws[i];
    memcpy(list->mDraws, sorted, sizeof(sGfxDraw) * n);
    free(table), free(firstDraw), free(lastDraw), free(nextDraw), free(key), free(order), free(sorted);
}

// ---- cGfxTeeBackend ---------------------------------------------------------------------------------------------

cGfxTeeBackend::~cGfxTeeBackend()
{
    delete mFirst;
    delete mSecond;
}

void cGfxTeeBackend::CreateTexture(int id, int width, int height, const unsigned char* rgba, int levels, float lodK)
{
    mFirst->CreateTexture(id, width, height, rgba, levels, lodK);
    mSecond->CreateTexture(id, width, height, rgba, levels, lodK);
}

void cGfxTeeBackend::DestroyTexture(int id)
{
    mFirst->DestroyTexture(id);
    mSecond->DestroyTexture(id);
}

void cGfxTeeBackend::BeginFrame(const sGfxDrawList& list)
{
    mFirst->BeginFrame(list);
    mSecond->BeginFrame(list);
}

void cGfxTeeBackend::Draw(const sGfxDrawList& list)
{
    mFirst->Draw(list);
    mSecond->Draw(list);
}

int cGfxTeeBackend::ZSampleResult(const void* key, int* visible, int* total)
{
    return mFirst->ZSampleResult(key, visible, total);
}

void cGfxTeeBackend::EndFrame(const sGfxDrawList& list)
{
    mFirst->EndFrame(list);
    mSecond->EndFrame(list);
}
