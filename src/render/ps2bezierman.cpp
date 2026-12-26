#include "common.h"
#include "vtable.h"
#include "render/ps2bezierman.h"
#include "render/vu1programs.h"
#include "bx/floatbits.h"
#include "bx/math3d.h"
#include "bx/mathconst.h"
#include "bx/memnew.h"
#include "bx/memory.h"
#include "placementnew.h"
#include "render/2drender.h"
#include "render/bxps2deferman.h"
#include "render/graphicsman.h"
#include "render/ps2graphicsman.h"
#include "render/ps2scratchpad.h"
#include "render/rendermatrix.h"
#include "ui/uithing.h"
#include "visualfx/visualeffectsman.h"
#include "vu0.h"
#include "fakematch.h"
#include "world/patchrecord.h"

extern "C" void __12cBezierCache(void* self);

//100%
INCLUDE_ASM("render/ps2bezierman", cPS2BezierMan_cPS2BezierMan__FPv);
#ifdef SKIP_ASM
// PORT: cBezierMan::cBezierMan (the base constructor) returns this; the unit declares it void.
extern "C" void* cBezierMan_cBezierMan_r(void* self) __asm__("__10cBezierMan");
inline void* operator new[](unsigned int, void* p) { return p; }

struct sBezSlot_8AE0 {
    void* p;
    sBezSlot_8AE0() {}
};

#if RETAIL_VTABLES
void* cPS2BezierMan_cPS2BezierMan(void* vself)
{
    cPS2BezierMan* self = (cPS2BezierMan*)vself;
    cBezierMan_cBezierMan_r(self);
    VPTR_OF(cBezierMan, self) = (void**)cPS2BezierMan_vtbl;
    __12cBezierCache(&self->mPatchCache);
    new ((char*)self + 0x8) sBezSlot_8AE0[2];
    self->cPS2BezierMan::Init();
    return self;
}
#else
cPS2BezierMan::cPS2BezierMan()
{
    Init();
}
#endif /* RETAIL_VTABLES */
#endif
#if !RETAIL_VTABLES
// Host build: retail's constructor under its function name, for cBezierMan_construct.
void* cPS2BezierMan_cPS2BezierMan(void* vself)
{
    return new (vself) cPS2BezierMan;
}
#endif /* !RETAIL_VTABLES */

//100%
INCLUDE_ASM("render/ps2bezierman", _$_13cPS2BezierMan);
#ifdef SKIP_ASM
cPS2BezierMan::~cPS2BezierMan()
{
    cPS2BezierMan::Purge();
}
#endif

void* cPS2BezierMan_cPS2BezierMan(void* self);

//99.23%
INCLUDE_ASM("render/ps2bezierman", cBezierMan_construct__Fv);
#ifdef SKIP_ASM
void* cBezierMan_construct()
{
    void* mem = cMemMan_alloc(sizeof(cPS2BezierMan), "PS2BezierMan", 0, 0);
    return cPS2BezierMan_cPS2BezierMan(mem);
}
#endif

//100%
INCLUDE_ASM("render/ps2bezierman", Init__13cPS2BezierMan);
#ifdef SKIP_ASM
// From candidtheartist's fork (github.com/candidtheartist/ssx3), via its pull request to this repository.
void cPS2BezierMan::Init()
{
    mPatchCache.allocateCaches(kMax4x4Patches, kMax6x6Patches, 140, 0, 146, 93);
    mVifCache[0] = (char*)operator_new(kMax4x4Patches * kVifCacheBytes, "4x4VifCache", 0, 0);
    mVifCache[1] = (char*)operator_new(kMax6x6Patches * kVifCacheBytes, "6x6VifCache", 0, 0);
    mVifCache[2] = (char*)operator_new(140 * kVifCacheBytes, "8x8VifCache", 0, 0);
    mVifCachePos[0] = mVifCache[0];
    mVifCachePos[1] = mVifCache[1];
    mVifCachePos[2] = mVifCache[2];
    mWireModeEnabled = 1;
    mBasePassEnabled = 1;
    mLightMapsEnabled = 1;
    mShadowsEnabled = 1;
    mLmapStart = 0;
    unk_0358 = 8.0f;
    mNearLODcm = 3000.0f;
    mFarLODcm = 15000.0f;
    invokeClearPatches();
    for (int i = 0; i < 6; i++) {
        for (int j = 0; j < 6; j++) {
            tUV uv;
            uv.v = (float)i * (1.0f / 5.0f);
            uv.u = (float)j * (1.0f / 5.0f);
            cPS2BezierMan_shineBaseMatrix.mUV6x6[j][i] = uv;
        }
    }
    for (int i = 0; i < 8; i++) {
        for (int j = 0; j < 8; j++) {
            tUV uv;
            uv.v = (float)i * (1.0f / 7.0f);
            uv.u = (float)j * (1.0f / 7.0f);
            cPS2BezierMan_shineBaseMatrix.mUV8x8[j][i] = uv;
        }
    }
}
#endif

//100%
INCLUDE_ASM("render/ps2bezierman", Purge__13cPS2BezierMan);
#ifdef SKIP_ASM
void cPS2BezierMan::Purge()
{
    func_0038D660(this);
    if (mVifCache[0] != 0) {
        cMemMan_free(mVifCache[0]);
    }
    if (mVifCache[1] != 0) {
        cMemMan_free(mVifCache[1]);
    }
    if (mVifCache[2] != 0) {
        cMemMan_free(mVifCache[2]);
    }
}
#endif

//100%
INCLUDE_ASM("render/ps2bezierman", Reset__13cPS2BezierMan);
#ifdef SKIP_ASM
void cPS2BezierMan::Reset()
{
    mPatchCache.clearRecords();
}
#endif

//100%
INCLUDE_ASM("render/ps2bezierman", ClearPatches__13cPS2BezierMan);
#ifdef SKIP_ASM
void cPS2BezierMan::ClearPatches()
{
    mNum4x4Patches = 0;
    mNum6x6Patches = 0;
    mNum8x8Patches = 0;
    mNumMixedPatches = 0;
}
#endif

//100%
INCLUDE_ASM("render/ps2bezierman", AddPatch__13cPS2BezierManP12tPatchRecordPCUcPCiiP10tLightMats);
#ifdef SKIP_ASM
/**
 * Queues a patch for this view, by its tessellation: a patch whose neighbours all have its own goes to that grid's
 * list, any other is mixed, and is stitched to them when it is drawn. A full list drops the patch.
 *
 * @param edgeLods  an ePatchGrid for each edge
 * @param clip  nonzero: the patch crosses the edge of the view
 */
void cPS2BezierMan::AddPatch(tPatchRecord* patchRec, const unsigned char* edgeLods, const int* textureIds, int clip,
                             tLightMats* lightMats)
{
    if (edgeLods[0] == edgeLods[2] && edgeLods[1] == edgeLods[3] && edgeLods[0] == edgeLods[1]) {
        switch (edgeLods[0]) {
        case kPatchGrid_4x4:
            if (mNum4x4Patches < kMax4x4Patches) {
                tBezierPatchEntry* entry = &m4x4Patches[mNum4x4Patches++];
                entry->mClip = clip;
                entry->mpPatch = patchRec;
                entry->mLod = kPatchLod_4x4;
                entry->mCacheRecord = patchRec->m_sCacheRecord[0];
            }
            break;
        case kPatchGrid_6x6:
            if (mNum6x6Patches < kMax6x6Patches) {
                tBezierPatchEntry* entry = &m6x6Patches[mNum6x6Patches++];
                entry->mClip = clip;
                entry->mLod = kPatchLod_6x6;
                entry->mpPatch = patchRec;
                entry->mCacheRecord = patchRec->m_sCacheRecord[1];
            }
            break;
        case kPatchGrid_8x8:
            if (mNum8x8Patches < kMax8x8Patches) {
                tBezierPatchEntry* entry = &m8x8Patches[mNum8x8Patches++];
                entry->mClip = clip;
                entry->mLod = kPatchLod_8x8;
                entry->mpPatch = patchRec;
                entry->mCacheRecord = patchRec->m_sCacheRecord[2];
            }
            break;
        }
        return;
    }
    if (mNumMixedPatches < kMaxMixedPatches) {
        tBezierMixedPatchEntry* entry = &mMixedPatches[mNumMixedPatches++];
        entry->mClip = clip;
        entry->mpPatch = patchRec;
        int* lod = &entry->mLod;
        *lod = (edgeLods[0] == kPatchGrid_8x8 || edgeLods[1] == kPatchGrid_8x8 || edgeLods[2] == kPatchGrid_8x8
                || edgeLods[3] == kPatchGrid_8x8) ? kPatchLod_8x8 : kPatchLod_4x4;
        entry->mCacheRecord = patchRec->m_sCacheRecord[2];
        for (int i = 0; i < 4; i++) {
            entry->mEdgeLods[i] = edgeLods[i];
        }
    }
}
#endif

//100%
INCLUDE_ASM("render/ps2bezierman", AddPatch__13cPS2BezierManP12tPatchRecordPCUcPCii);
#ifdef SKIP_ASM
void cPS2BezierMan::AddPatch(tPatchRecord* patch, const unsigned char* edgeLods, const int* textureIds, int clip)
{
    if (cRenderToggles::m_DisablePatches == 0) {
        AddPatch(patch, edgeLods, textureIds, clip, 0);
    }
}
#endif

//100%
INCLUDE_ASM("render/ps2bezierman", DrawPatches__13cPS2BezierMan);
#ifdef SKIP_ASM
extern float D_004A4440;        // the shine's turn for a unit of the camera's way, in radians

static inline float fraction(float x) { return x - (float)(int)x; }

// An angle less its whole turns: its sine and cosine are more exact.
#define WRAP_ANGLE(angle) (fraction((angle) * (1.0f / 6.2831855f)) * 6.2831855f)

// Turns a camera's matrix into where the camera is: the transposed rotation, and the position through it.
static inline void invertView(tRenderMatrix& m)
{
    float swapped;
    swapped = m.row[0].y;
    m.row[0].y = m.row[1].x;
    m.row[1].x = swapped;
    swapped = m.row[0].z;
    m.row[0].z = m.row[2].x;
    m.row[2].x = swapped;
    swapped = m.row[1].z;
    m.row[1].z = m.row[2].y;
    m.row[2].y = swapped;
    float back = -1.0f;
    t4Vector position = back * t4Vector(m.row[3]);
    position.w = 0.0f;
    position = Mat4MulVec(&m, position);
    position.w = 1.0f;
    m.row[3] = position;
}

/**
 * Draws the view's patches. A patch's vertices are tessellated once and kept (mPatchCache, mVifCache); here each patch
 * calls its packet with the VU1 program for its grid. What needs no second pass is collected and drawn sorted by
 * texture, since a texture may have to be uploaded for each change.
 */
inline void cPS2BezierMan::renderPatches()
{
    cPS2GraphicsMan* gfx = cGraphicsMan_TheGraphicsMan;
    mNumDeferredPatches = 0;
    ulong** packets = &gfx->mVifCursor;
    gfx->SetTextureClamp(GM_CLAMP_WRAPU_WRAPV, 0);
    gfx->SetTextureClamp(GM_CLAMP_CLAMPU_CLAMPV, 1);
    cPS2DeferManager* deferMan = gfx->mpDeferMan;
    gfx->updateNetMat();
    int viewState = deferMan->mActiveViewIndex;
    tRenderMatrix camera = *gfx->GetView();
    int view = gfx->mViewIndex;
    tRenderMatrix inverse = camera;
    invertView(inverse);
    t4Vector position = inverse.row[3];

    // The shine is a picture of the sky's light: it turns as the camera moves over the snow.
    {
        float sinY, cosY, sinX, cosX;
        float angleY = position.y * D_004A4440;
        float angleX = position.x * D_004A4440;
        angleY = WRAP_ANGLE(angleY);
        angleX = WRAP_ANGLE(angleX);
        fSinCos(angleY, sinY, cosY);
        fSinCos(angleX, sinX, cosX);
        tRenderMatrix turnY;
        turnY.row[0].x = 1.0f; turnY.row[1].x = 0.0f; turnY.row[2].x = 0.0f; turnY.row[3].x = 0.0f;
        turnY.row[0].y = 0.0f; turnY.row[1].y = sinY; turnY.row[2].y = -cosY; turnY.row[3].y = 0.0f;
        turnY.row[0].z = 0.0f; turnY.row[1].z = cosY; turnY.row[2].z = sinY; turnY.row[3].z = 0.0f;
        turnY.row[0].w = 0.0f; turnY.row[1].w = 0.0f; turnY.row[2].w = 0.0f; turnY.row[3].w = 1.0f;
        tRenderMatrix turnX;
        float minusCosX = -cosX;
        turnX.row[0].x = sinX; turnX.row[1].x = 0.0f; turnX.row[2].x = cosX; turnX.row[3].x = 0.0f;
        turnX.row[0].y = 0.0f; turnX.row[1].y = 1.0f; turnX.row[2].y = 0.0f; turnX.row[3].y = 0.0f;
        turnX.row[0].z = minusCosX; turnX.row[1].z = 0.0f; turnX.row[2].z = sinX; turnX.row[3].z = 0.0f;
        turnX.row[0].w = 0.0f; turnX.row[1].w = 0.0f; turnX.row[2].w = 0.0f; turnX.row[3].w = 1.0f;
        tRenderMatrix turn = turnY * turnX;
        tRenderMatrix shine = cPS2BezierMan_shineBaseMatrix.mMatrix * turn;
        Mat4CopyVolatile(mShineMatrix, shine);
    }

    // The sparkles likewise: each lights up when its random axis, turned by this, points the right way.
    float angleY = position.y * cDetailSystem::m_SpinScale;
    float angleX = position.x * cDetailSystem::m_SpinScale;
    float angleZ = position.z * cDetailSystem::m_SpinScale;
    angleY = WRAP_ANGLE(angleY);
    angleX = WRAP_ANGLE(angleX);
    angleZ = WRAP_ANGLE(angleZ);
    float sinY, cosY, sinX, cosX, sinZ, cosZ;
    fSinCos(angleY, sinY, cosY);
    fSinCos(angleX, sinX, cosX);
    fSinCos(angleZ, sinZ, cosZ);
    Mat4CopyVolatile(mSparkleMatrix, t4mat_Identity);
    mSparkleMatrix.rotate(t4vect_XAxis, angleY);
    mSparkleMatrix.rotate(t4vect_YAxis, angleX);
    mSparkleMatrix.rotate(t4vect_ZAxis, angleZ);

    t4Vector white;
    white.x = 128.0f;
    white.y = 128.0f;
    white.z = 128.0f;
    white.w = 128.0f;
    *(quadword*)&mSparkleColour = *(const quadword*)&white;
    // Through pointers: gcc would read the settings before it stores what stands above; retail keeps the order.
    float* sparkleSize = &mSparkleSize;
    float* sparkleMinSize = &mSparkleMinSize;
    float* sparkleMaxSize = &mSparkleMaxSize;
    *sparkleSize = cDetailSystem::m_PS2SparkleSize;
    *sparkleMinSize = cDetailSystem::m_PS2MinSparkleSize;
    *sparkleMaxSize = cDetailSystem::m_PS2MaxSparkleSize;

    gfx->PushDrawState();
    gfx->SetDrawLayer(GM_DRAWLAYER_TRACK);
    gfx->SetAlphaSort(GM_SORT_OPAQUE, 0);
    gfx->SetPixelTest(GM_DEPTH_GREATER_EQUAL, GM_ATEST_NONE, 20);
    gfx->SetBlendMode(GM_SRCxONE__DSTxZERO, 0);
    gfx->SetBlendMode(GM_SRCxMINUS_SRC_ALPHA__DSTxSRC_ALPHA, 1);

    mPatchCache.markPatchesUsed(mNum4x4Patches, m4x4Patches, kPatchLod_4x4, view);
    mPatchCache.markPatchesUsed(mNum6x6Patches, m6x6Patches, kPatchLod_6x6, view);
    mPatchCache.markPatchesUsed(mNum8x8Patches, m8x8Patches, kPatchLod_8x8, view);
    mPatchCache.markMixedPatchesUsed(mNumMixedPatches, mMixedPatches, kPatchLod_8x8, view);
    if (view == 0) {
        mPatchCache.ageRecords();
    }

    gfx->SetVifCodeState(kVifCode_Patches);
    gfx->SetDmaDataPtr(0);
    gfx->m_pCurrentDrawState->viewPort(deferMan->mActivePortIndex);
    const sDrawState& drawState = *gfx->m_pCurrentDrawState;
    cDrawStateList* state = deferMan->Find(drawState, cPS2DeferManager::hashKey(drawState.m_bitGroups[0]
        ^ drawState.m_bitGroups[1] ^ drawState.m_bitGroups[2] ^ drawState.m_bitGroups[3]));

    for (int i = 0; i < mNum8x8Patches; i++) {
        tBezierPatchEntry* entry = &m8x8Patches[i];
        tPatchRecord* patch = entry->mpPatch;
        if (entry->mCacheRecord < 0) {
            entry->mCacheRecord = mPatchCache.cachePatch(patch, kPatchLod_8x8, view,
                                                         (patch->m_iFlags & tPatchRecord::kShine) != 0);
            if (entry->mCacheRecord >= 0) {
                buildVifCachePacket(kPatchLod_8x8, entry->mCacheRecord);
            }
        }
        emitUniformPatch(kPatchLod_8x8, entry->mCacheRecord, entry, packets);
    }
    for (int i = 0; i < mNum6x6Patches; i++) {
        tBezierPatchEntry* entry = &m6x6Patches[i];
        tPatchRecord* patch = entry->mpPatch;
        if (entry->mCacheRecord < 0) {
            entry->mCacheRecord = mPatchCache.cachePatch(patch, kPatchLod_6x6, view,
                                                         (patch->m_iFlags & tPatchRecord::kShine) != 0);
            if (entry->mCacheRecord >= 0) {
                buildVifCachePacket(kPatchLod_6x6, entry->mCacheRecord);
            }
        }
        emitUniformPatch(kPatchLod_6x6, entry->mCacheRecord, entry, packets);
    }
    for (int i = 0; i < mNum4x4Patches; i++) {
        tBezierPatchEntry* entry = &m4x4Patches[i];
        tPatchRecord* patch = entry->mpPatch;
        if (entry->mCacheRecord < 0) {
            entry->mCacheRecord = mPatchCache.cachePatch(patch, kPatchLod_4x4, view, 0);
            if (entry->mCacheRecord >= 0) {
                buildVifCachePacket(kPatchLod_4x4, entry->mCacheRecord);
            }
        }
        emitUniformPatch(kPatchLod_4x4, entry->mCacheRecord, entry, packets);
    }

    gfx->SetVifCodeState(kVifCode_MixedPatches);
    gfx->SetDmaDataPtr(0);
    for (int i = 0; i < mNumMixedPatches; i++) {
        tBezierMixedPatchEntry* entry = &mMixedPatches[i];
        tPatchRecord* patch = entry->mpPatch;
        if (entry->mCacheRecord < 0) {
            entry->mCacheRecord = mPatchCache.cachePatch(patch, kPatchLod_8x8, view,
                                                         (patch->m_iFlags & tPatchRecord::kShine) != 0);
            if (entry->mCacheRecord >= 0) {
                buildVifCachePacket(kPatchLod_8x8, entry->mCacheRecord);
            }
        }
        emitMixedPatch(entry->mCacheRecord, entry, entry->mEdgeLods, packets);
    }

    if (mNumDeferredPatches != 0) {
        int textures = mDeferredPatches[0].mTextures.key;
        gfx->SetTexture(mDeferredPatches[0].mTextures.texid[0], 0);
        gfx->SetTexture(mDeferredPatches[0].mTextures.texid[1], 1);
        gfx->SetTextureClamp(GM_CLAMP_WRAPU_WRAPV, 0);
        gfx->SetTextureClamp(GM_CLAMP_CLAMPU_CLAMPV, 1);
        tDeferBucket* bucket = deferMan->getBucket(state, textures, viewState);
        ulong* start = *packets;
        ulong* packet = UNCACHED(start);
        int i;
        for (i = 0; i < mNumDeferredPatches; i++) {
            tBezierDeferredPatch* deferred = &mDeferredPatches[i];
            int patchTextures = deferred->mTextures.key;
            if (patchTextures != textures) {
                ulong* end = PHYSICAL(packet);
                *packets = end;
                bucket->appendPacket(start, end);
                *packets += 2;
                start = *packets;
                packet = UNCACHED(start);
                gfx->SetTexture(deferred->mTextures.texid[0], 0);
                gfx->SetTexture(deferred->mTextures.texid[1], 1);
                bucket = deferMan->getBucket(state, patchTextures, viewState);
                textures = patchTextures;
            }
            packet[0] = DMA_CALL(deferred->mVifAddr);
            packet[1] = 0;
            packet[2] = DMA_TAG(kDMATag_CNT, 1);
            packet[3] = 0;
            const ulong* programs = cPS2BezierMan_patchPrograms[deferred->mLod];
            int clip = deferred->mpEntry->mClip;
            packet[4] = 0;
            packet[5] = VIF_PAIR(0, VIF_START((int)programs[kProgram_Patch + clip]));
            packet += 6;
        }
        ulong* end = PHYSICAL(packet);
        *packets = end;
        bucket->appendPacket(start, end);
        *packets += 2;
    }

    gfx->PopDrawState();
    gfx->SetTexture(sTextureState::kNoTexture, 0);
    gfx->SetTexture(sTextureState::kNoTexture, 1);
    gfx->SetVifCodeState(kVifCode_None);
    gfx->SetDmaDataPtr(0);
    drawSnowSparkles(packets);
}

void cPS2BezierMan::DrawPatches()
{
    renderPatches();
}
#endif

//100%
INCLUDE_ASM("render/ps2bezierman", drawPatchGridLines);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
static inline void setVertex(tBxVertex* vertex, const t3Vector& position, const t2Vector& uv)
{
    vertex->p = t4Vector(position, 1.0f);
    vertex->u = uv.x;
    vertex->v = uv.y;
    vertex->one = 1.0f;
    vertex->r = vertex->g = vertex->b = 0x80;
    vertex->a = 0x80;
}

// Draws a patch's grid of n x n points as lines, by rows and by columns. (Not used.)
extern "C" void drawPatchGridLines(t3Vector* pts, t2Vector* uvs, int n)
{
    tBxVertex verts[64];
    cPS2GraphicsMan* gfx = cGraphicsMan_TheGraphicsMan;
    for (int i = 0; i < n; i++) {
        for (int j = 0; j < n; j++) {
            setVertex(&verts[j], pts[i * n + j], uvs[i * n + j]);
        }
        gfx->RenderLineStrip(n, verts, 0);
    }
    for (int i = 0; i < n; i++) {
        for (int j = 0; j < n; j++) {
            setVertex(&verts[j], pts[j * n + i], uvs[j * n + i]);
        }
        gfx->RenderLineStrip(n, verts, 0);
    }
}
#endif

//100%
INCLUDE_ASM("render/ps2bezierman", buildVifCachePacket__13cPS2BezierManii);
#ifdef SKIP_ASM
/**
 * Writes the packet that sends a patch's cached points to VU1, for all the frames the patch stays in the cache: the
 * positions to 0x00, the texture's UVs to 0x40 and the light map's to 0x80 of the half being filled. The mask writes
 * what the data lacks: w (and for the UVs z) come from the row registers, 0 0 1 1.
 */
void cPS2BezierMan::buildVifCachePacket(int type, int idx)
{
    int n = type * 2 + 4;
    int positions;
    switch (type) {
    case kPatchLod_4x4: positions = (int)mPatchCache.mPosCache[0] + idx * (16 * sizeof(t3Vector)); break;
    case kPatchLod_6x6: positions = (int)mPatchCache.mPosCache[1] + idx * (36 * sizeof(t3Vector)); break;
    case kPatchLod_8x8: positions = (int)mPatchCache.mPosCache[2] + idx * (64 * sizeof(t3Vector)); break;
    default: positions = 0; break;
    }
    int uvs;
    switch (type) {
    case kPatchLod_4x4: uvs = (int)mPatchCache.mUVCache[0] + idx * (16 * sizeof(t2Vector)); break;
    case kPatchLod_6x6: uvs = (int)mPatchCache.mUVCache[1] + idx * (36 * sizeof(t2Vector)); break;
    case kPatchLod_8x8: uvs = (int)mPatchCache.mUVCache[2] + idx * (64 * sizeof(t2Vector)); break;
    default: uvs = 0; break;
    }
    int lightMapUVs;
    switch (type) {
    case kPatchLod_4x4: lightMapUVs = (int)mPatchCache.mLMUVCache[0] + idx * (16 * sizeof(t2Vector)); break;
    case kPatchLod_6x6: lightMapUVs = (int)mPatchCache.mLMUVCache[1] + idx * (36 * sizeof(t2Vector)); break;
    case kPatchLod_8x8: lightMapUVs = (int)mPatchCache.mLMUVCache[2] + idx * (64 * sizeof(t2Vector)); break;
    default: lightMapUVs = 0; break;
    }
    int points = n * n;
    ulong* packet = UNCACHED(mVifCachePos[type] + (idx << 8));
    packet[0] = DMA_TAG(kDMATag_CNT, 3);
    packet[1] = 0;
    packet[2] = VIF_PAIR(VIF_CODE(kVIF_STMOD, 0, 0), VIF_CODE(kVIF_STROW, 0, 0));
    packet[3] = 0;
    packet[4] = VIF_PAIR(kFloatOneBits, kFloatOneBits);
    packet[5] = VIF_PAIR(VIF_CODE(kVIF_STMASK, 0, 0), VIF_MASK_W_FROM_ROW);
    packet[6] = 0;
    packet[7] = VIF_PAIR(0, VIF_UNPACK_MASKED(kVIF_UNPACK_V3_32, points, VIF_DOUBLE_BUFFER | 0x00));
    packet[8] = DMA_REF((points * 3) >> 2, positions);
    packet[9] = 0;
    packet[10] = DMA_TAG(kDMATag_CNT, 1);
    packet[11] = 0;
    packet[12] = VIF_PAIR(VIF_CODE(kVIF_STMASK, 0, 0), VIF_MASK_ZW_FROM_ROW);
    packet[13] = VIF_PAIR(0, VIF_UNPACK_MASKED(kVIF_UNPACK_V2_32, points, VIF_DOUBLE_BUFFER | 0x40));
    packet[14] = DMA_REF(points >> 1, uvs);
    packet[15] = 0;
    packet += 16;
    packet[0] = DMA_TAG(kDMATag_CNT, 1);
    packet[1] = 0;
    packet[2] = VIF_PAIR(VIF_CODE(kVIF_STMASK, 0, 0), VIF_MASK_ZW_FROM_ROW);
    packet[3] = VIF_PAIR(0, VIF_UNPACK_MASKED(kVIF_UNPACK_V2_32, points, VIF_DOUBLE_BUFFER | 0x80));
    packet[4] = DMA_REF(points >> 1, lightMapUVs);
    packet[5] = 0;
    packet += 6;
    packet[0] = DMA_TAG(kDMATag_RET, 0);
    packet[1] = 0;
}
#endif

//100%
INCLUDE_ASM("render/ps2bezierman", testProjectiveTextureHits__13cPS2BezierManPC12tPatchRecord);
#ifdef SKIP_ASM
// Which projected textures (riders' shadows) fall on a patch, a bit for each.
unsigned int cPS2BezierMan::testProjectiveTextureHits(const tPatchRecord* patch)
{
    t4Vector boxMin;
    t4Vector boxMax;
    boxMin.x = patch->m_fvMin.m[0];
    boxMin.y = patch->m_fvMin.m[1];
    boxMin.z = patch->m_fvMin.m[2];
    boxMin.w = 1.0f;
    boxMax.x = patch->m_fvMax.m[0];
    boxMax.y = patch->m_fvMax.m[1];
    boxMax.z = patch->m_fvMax.m[2];
    boxMax.w = 1.0f;
    return cGraphicsMan_TheGraphicsMan->CheckProjectiveTexturesHits(boxMin, boxMax);
}
#endif

//100%
INCLUDE_ASM("render/ps2bezierman", emitUniformPatch__13cPS2BezierManiiP17tBezierPatchEntryPPUl);
#ifdef SKIP_ASM
// Draws a patch of one grid. One with a second pass (shine, shadows) or a texture that must not repeat is drawn at
// once, so that its passes follow each other; any other goes to the list DrawPatches sorts.
void cPS2BezierMan::emitUniformPatch(int kind, int record, tBezierPatchEntry* entry, ulong** packets)
{
    int drawNow = 0;
    sBezierCacheRecord* cached = &mPatchCache.mCacheRecord[kind][record];
    tPatchRecord* patch = (tPatchRecord*)scratchpad_loadSpareArea(entry->mpPatch, sizeof(tPatchRecord), 2);
    cPS2GraphicsMan* gfx = cGraphicsMan_TheGraphicsMan;
    unsigned int vertices = (unsigned int)mVifCachePos[kind] + (record << 8);
    unsigned int n = kind * 2 + 4;
    int shine = (patch->m_iFlags & tPatchRecord::kShine) && n;
    if (shine) {
        if (cRenderToggles::m_DisablePatchReflection != 0)
            shine = 0;
        else
            drawNow = shine != 0;
    }
    int hits = 0;
    if (kind == kPatchLod_8x8)
        hits = testProjectiveTextureHits(patch);
    int shadows = hits != 0;
    if (shadows) {
        if (cRenderToggles::m_DisablePatchShadow != 0)
            shadows = 0;
        else
            drawNow |= shadows;
    }
    switch (patch->m_iFlags & tPatchRecord::kClampUV) {
    case tPatchRecord::kClampU:
        drawNow = 1;
        gfx->SetTextureClamp(GM_CLAMP_CLAMPU_WRAPV, 0);
        break;
    case tPatchRecord::kClampV:
        drawNow = 1;
        gfx->SetTextureClamp(GM_CLAMP_WRAPU_CLAMPV, 0);
        break;
    case tPatchRecord::kClampUV:
        drawNow = 1;
        gfx->SetTextureClamp(GM_CLAMP_CLAMPU_CLAMPV, 0);
        break;
    default:
        gfx->SetTextureClamp(GM_CLAMP_WRAPU_WRAPV, 0);
        break;
    }
    if (drawNow) {
        gfx->SetTexture(patch->m_sTextures[0], 0);
        gfx->SetTexture(patch->m_sTextures[1], 1);
        ulong* start = *packets;
        ulong* packet = UNCACHED(start);
        packet[0] = DMA_CALL(vertices);
        packet[2] = DMA_TAG(kDMATag_CNT, 1);
        packet[1] = 0;
        packet[3] = 0;
        const ulong* programs = cPS2BezierMan_patchPrograms[kind];
        int clip = entry->mClip;
        packet[4] = 0;
        packet[5] = VIF_PAIR(0, VIF_START((int)programs[kProgram_Patch + clip]));
        packet += 6;
        ulong* end = PHYSICAL(packet);
        *packets = end;
        gfx->AddDMAToWorld(start, end, false);
        *packets += 2;
        if (shine)
            addShinePass(cached, patch, kind, programs, entry, packets);
        if (shadows)
            addProjectorPasses(kind, programs, entry, hits, packets);
    } else {
        mDeferredPatches[mNumDeferredPatches].mTextures.texid[0] = patch->m_sTextures[0];
        mDeferredPatches[mNumDeferredPatches].mTextures.texid[1] = patch->m_sTextures[1];
        mDeferredPatches[mNumDeferredPatches].mLod = kind;
        mDeferredPatches[mNumDeferredPatches].mVifAddr = vertices;
        mDeferredPatches[mNumDeferredPatches].mpEntry = entry;
        mNumDeferredPatches++;
    }
}
#endif

//100%
INCLUDE_ASM("render/ps2bezierman", emitMixedPatch__13cPS2BezierManiP22tBezierMixedPatchEntryPCUcPPUl);
#ifdef SKIP_ASM
// Draws a patch next to coarser or finer ones: VU1 gets the 8 x 8 points, the grid of each edge and the patch's
// coefficients, and works out the points along the edges itself.
void cPS2BezierMan::emitMixedPatch(int record, tBezierMixedPatchEntry* entry, const unsigned char* edgeLods,
                                   ulong** packets)
{
    sBezierCacheRecord* cached = &mPatchCache.mCacheRecord[kPatchLod_8x8][record];
    tPatchRecord* patch = (tPatchRecord*)scratchpad_loadSpareArea(entry->mpPatch, sizeof(tPatchRecord), 2);
    cPS2GraphicsMan* gfx = cGraphicsMan_TheGraphicsMan;
    unsigned int vertices = (unsigned int)mVifCachePos[kPatchLod_8x8] + (record << 8);
    int shine = (patch->m_iFlags & tPatchRecord::kShine) != 0;
    if (shine) {
        if (cRenderToggles::m_DisablePatchReflection != 0)
            shine = 0;
    }
    int hits = testProjectiveTextureHits(patch);
    int shadows = hits != 0;
    if (cRenderToggles::m_DisablePatchShadow != 0)
        shadows = 0;
    gfx->SetTexture(patch->m_sTextures[0], 0);
    gfx->SetTexture(patch->m_sTextures[1], 1);
    switch (patch->m_iFlags & tPatchRecord::kClampUV) {
    case tPatchRecord::kClampU:
        gfx->SetTextureClamp(GM_CLAMP_CLAMPU_WRAPV, 0);
        break;
    case tPatchRecord::kClampV:
        gfx->SetTextureClamp(GM_CLAMP_WRAPU_CLAMPV, 0);
        break;
    case tPatchRecord::kClampUV:
        gfx->SetTextureClamp(GM_CLAMP_CLAMPU_CLAMPV, 0);
        break;
    default:
        gfx->SetTextureClamp(GM_CLAMP_WRAPU_WRAPV, 0);
        break;
    }
    ulong* start = *packets;
    ulong* packet = UNCACHED(start);
    if (edgeLods) {
        packet[0] = DMA_TAG(kDMATag_CNT, 2);
        packet[1] = 0;
        packet[2] = VIF_CODE(kVIF_UNPACK | kVIF_UNPACK_V4_8, 1, VIF_DOUBLE_BUFFER | 0xD0)
                    | ((ulong)*(const int*)edgeLods << 32);     // the four bytes in one go
        packet[3] = 0;
        packet[4] = 0;
        packet[5] = VIF_PAIR(0, VIF_UNPACK_QUADS(16, VIF_DOUBLE_BUFFER | 0xC0));
        packet[6] = DMA_REF(16, entry->mpPatch->m_fBm0);
        packet[7] = 0;
        packet += 8;
    }
    packet[0] = DMA_CALL(vertices);
    packet[2] = DMA_TAG(kDMATag_CNT, 1);
    packet[1] = 0;
    packet[3] = 0;
    const ulong* programs = cPS2BezierMan_mixedPatchProgramTable;
    int clip = entry->mClip;
    packet[4] = 0;
    packet[5] = VIF_PAIR(0, VIF_START((int)cPS2BezierMan_mixedPatchProgramTable[clip + kProgram_Patch]));
    packet += 6;
    ulong* end = PHYSICAL(packet);
    *packets = end;
    gfx->AddDMAToWorld(start, end, false);
    *packets += 2;
    if (shine)
        addShinePass(cached, patch, kPatchLod_8x8, programs, entry, packets);
    if (shadows)
        addProjectorPasses(kPatchLod_8x8, programs, entry, hits, packets);
}
#endif

//100%
INCLUDE_ASM("render/ps2bezierman", addShinePass__13cPS2BezierManP18sBezierCacheRecordP12tPatchRecordiPCUlP17tBezierPatchEntryPPUl);
#ifdef SKIP_ASM
// Draws the patch again with the shine (ice, wet snow): VU1 still has the points, and gets their normals, which look
// the shine's texture up.
void cPS2BezierMan::addShinePass(sBezierCacheRecord* cached, tPatchRecord* patch, int type, const ulong* programs,
                                 tBezierPatchEntry* entry, ulong** packets)
{
    cPS2GraphicsMan* gfx = cGraphicsMan_TheGraphicsMan;
    gfx->PushDrawState();
    int slot = cached->mNrmSlot;
    int normals;
    switch (type) {
    case kPatchLod_4x4: normals = (int)mPatchCache.mNrmCache[0] + slot * (16 * sizeof(t3Vector)); break;
    case kPatchLod_6x6: normals = (int)mPatchCache.mNrmCache[1] + slot * (36 * sizeof(t3Vector)); break;
    case kPatchLod_8x8: normals = (int)mPatchCache.mNrmCache[2] + slot * (64 * sizeof(t3Vector)); break;
    default: normals = 0; break;
    }
    gfx->SetTexture(sTextureState::kNoTexture, 0);
    int texture = patch->m_sTextures[2];
    if (texture < 0) {
        texture = gfx->mSpecTexID;
    }
    gfx->SetTexture(texture, 1);
    gfx->SetTextureClamp(GM_CLAMP_CLAMPU_CLAMPV, 1);
    if (patch->m_iFlags & tPatchRecord::kShineByAlpha) {
        gfx->SetBlendMode(GM_SRCxDST_ALPHA__DSTxONE, 1);
    } else {
        gfx->SetBlendMode(GM_SRCxONE__DSTxONE, 1);
    }

    int n = type * 2 + 4;
    int points = n * n;
    ulong* start = *packets;
    ulong* packet = UNCACHED(start);
    packet[0] = DMA_TAG(kDMATag_CNT, 1);
    packet[1] = 0;
    packet[2] = VIF_PAIR(VIF_CODE(kVIF_STMASK, 0, 0), VIF_MASK_W_FROM_ROW);
    packet[3] = VIF_PAIR(0, VIF_UNPACK_MASKED(kVIF_UNPACK_V3_32, points, VIF_DOUBLE_BUFFER | 0x40));
    packet[4] = DMA_REF((points * 3) >> 2, normals);
    packet[5] = 0;
    packet[6] = DMA_TAG(kDMATag_CNT, 6);
    packet[7] = 0;
    // FAKEMATCH: the register pin: without it this value and the matrix's address change places (99.81%).
    register ulong writeAll FM_REG("$8") = VIF_PAIR(VIF_CODE(kVIF_STMASK, 0, 0), 0);
    packet[8] = writeAll;
    packet[9] = VIF_PAIR(0, VIF_UNPACK_QUADS(4, VIF_DOUBLE_BUFFER | 0x80));
    Mat4CopyVolatile((t4Matrix*)(packet + 10), &mShineMatrix);
    int clip = entry->mClip;
    packet[18] = 0;
    packet[19] = VIF_PAIR(0, VIF_START((int)programs[clip + kProgram_Shine]));
    packet += 20;
    ulong* end = PHYSICAL(packet);
    *packets = end;
    gfx->AddDMAToWorld(start, end, true);
    *packets += 2;
    gfx->PopDrawState();
}
#endif

//100%
INCLUDE_ASM("render/ps2bezierman", addProjectorPasses__13cPS2BezierManiPCUlPC17tBezierPatchEntryiPPUl);
#ifdef SKIP_ASM
// Draws the patch again for each texture projected on it: @p mask has a bit for each.
void cPS2BezierMan::addProjectorPasses(int kind, const ulong* programs, const tBezierPatchEntry* entry, int mask,
                                       ulong** packets)
{
    cPS2GraphicsMan* gfx = cGraphicsMan_TheGraphicsMan;
    int clip = entry->mClip;
    unsigned int i;
    for (i = 0; i < (unsigned int)gfx->mNumShdw; i++) {
        tProjTexInfo* projector = &gfx->mProjTextures[i];
        if ((mask >> i) & 1) {
            ulong* start = *packets;
            gfx->SetTexture(projector->mShdwTexID, 1);
            ulong* packet = UNCACHED(start);
            gfx->SetTextureClamp(GM_CLAMP_CLAMPU_CLAMPV, 1);
            packet[0] = DMA_TAG(kDMATag_CNT, 6);
            packet[1] = 0;
            packet[2] = VIF_PAIR(VIF_CODE(kVIF_STMASK, 0, 0), 0);
            packet[3] = VIF_PAIR(0, VIF_UNPACK_QUADS(4, VIF_DOUBLE_BUFFER | 0x80));
            Mat4CopyVolatile((t4Matrix*)(packet + 4), &projector->mShdwProjMat);
            packet[12] = 0;
            packet[13] = VIF_PAIR(0, VIF_START((int)programs[clip + kProgram_Projector]));
            packet += 14;
            ulong* end = PHYSICAL(packet);
            *packets = end;
            gfx->AddDMAToWorld(start, end, true);
            *packets += 2;
        }
    }
}
#endif

//100%
INCLUDE_ASM("render/ps2bezierman", invokeClearPatches__13cPS2BezierMan);
#ifdef SKIP_ASM
void cPS2BezierMan::invokeClearPatches()
{
    ClearPatches();
}
#endif

//100%
INCLUDE_ASM("render/ps2bezierman", func_0038D660__FPv);
#ifdef SKIP_ASM
void func_0038D660(void* self)
{
}
#endif

//100%
INCLUDE_ASM("render/ps2bezierman", vu0_advanceRandom1);
#ifdef SKIP_ASM
// The next of VU0's random numbers after @p seed.
extern "C" void vu0_advanceRandom1(float* seed)
{
    float rngState = *seed;
#if EE_INLINE_ASM
    __asm__ __volatile__(
        "qmtc2.ni  %0, $vf3\n"
        "vrinit    R, $vf3x\n"
        "vrnext.x  $vf3, R\n"
        "qmfc2.ni  %0, $vf3\n"
        : "=r"(rngState)
        : "0"(rngState));
#else
    rngState = Vu0RandomNext(rngState);
#endif /* EE_INLINE_ASM */
    *seed = rngState;
}
#endif

//100%
INCLUDE_ASM("render/ps2bezierman", addSnowSparklePass__13cPS2BezierManPC12tPatchRecordPC17tBezierPatchEntryPPUl);
#ifdef SKIP_ASM
// Lets VU1 scatter a patch's sparkles over it: as many as its size asks for, half as many on the coarser grids.
void cPS2BezierMan::addSnowSparklePass(const tPatchRecord* patch, const tBezierPatchEntry* entry, ulong** packets)
{
    if ((patch->m_iFlags & tPatchRecord::kSparkles) == 0) {
        return;
    }
    t3Vector diagonal;
    diagonal.z = patch->m_fvMin.m[2] - patch->m_fvMax.m[2];
    cPS2GraphicsMan* gfx = cGraphicsMan_TheGraphicsMan;
    diagonal.x = patch->m_fvMin.m[0] - patch->m_fvMax.m[0];
    diagonal.y = patch->m_fvMin.m[1] - patch->m_fvMax.m[1];
    int count = (int)((diagonal.x * diagonal.x + diagonal.y * diagonal.y + diagonal.z * diagonal.z)
            * (cDetailSystem::m_PS2SparkleCount * (1.0f / 3000000.0f)) * gfx->m_SnowSparkleDensity[6]);
    if (entry->mLod < kPatchLod_8x8) {
        count /= 2;
    }
    if (count <= 0) {
        return;
    }
    ulong* start = *packets;
    ulong* packet = SPRMan->claimBuffer(start, -1, 0);
    packet[0] = DMA_TAG(kDMATag_CNT, 24);
    packet[1] = 0;
    packet[2] = 0;
    packet[3] = VIF_PAIR(0, VIF_UNPACK_QUADS(22, VIF_DOUBLE_BUFFER));
    mSparkleCount = count;
    packet += 4;
    copyQuads(packet, (const t4vect*)patch->m_fBm0, 16);
    copyQuads(packet, mSparkleMatrix.row, 4);
    copyQuads(packet, &mSparkleColour, 2);      // and with it the sizes and the count
    packet[0] = VIF_PAIR(0, VIF_MSCAL(D_1460));
    packet[1] = VIF_PAIR(0, VIF_CODE(kVIF_FLUSH, 0, 0));
    packet += 2;
    ulong* end = SPRMan->flushBufferTo(packet, 4);
    *packets = end;
    gfx->AddDMAToWorld(start, end, false);
    *packets += 2;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("render/ps2bezierman", drawSnowSparkles__13cPS2BezierManPPUl);
#ifdef SKIP_ASM
void cPS2BezierMan::drawSnowSparkles(ulong** packets)
{
    if (cRenderToggles::m_DisableSparkles != 0) {
        return;
    }
    cPS2GraphicsMan* gfx = cGraphicsMan_TheGraphicsMan;
    gfx->PushDrawState();
    gfx->SetTexture(gfx->_EffectTexMap[gfx->m_SnowSparkleTextureId[6]], 0);
    gfx->SetBlendMode(GM_DSTxSRC_ALPHA__DSTxONE, 0);
    gfx->SetDrawLayer(GM_DRAWLAYER_GAME);
    gfx->SetPixelTest(GM_DEPTH_GREATER_EQUAL, GM_ATEST_GREATER, 92);
    gfx->SetDepthMask(1);
    gfx->updateNetMat();
    gfx->SetVifCodeState(kVifCode_Particles);
    gfx->SetDmaDataPtr(0);
    gfx->SetAlphaSort(GM_SORT_TRANSLUCENT, 0);
    for (int i = 0; i < mNum8x8Patches; i++) {
        tBezierPatchEntry* entry = &m8x8Patches[i];
        addSnowSparklePass((tPatchRecord*)scratchpad_loadSpareArea(entry->mpPatch, sizeof(tPatchRecord), 2), entry,
                           packets);
    }
    for (int i = 0; i < mNumMixedPatches; i++) {
        tBezierMixedPatchEntry* entry = &mMixedPatches[i];
        if (entry->mLod > kPatchLod_4x4) {
            addSnowSparklePass((tPatchRecord*)scratchpad_loadSpareArea(entry->mpPatch, sizeof(tPatchRecord), 2), entry,
                               packets);
        }
    }
    gfx->PopDrawState();
}
#endif
