// Host platform layer: plat/gfx, the PC renderer's rider shadows (round S7; docs/port/RENDERER3D.md "S7 results").
// Never compiled by the PS2 build.
//
// cRider::RenderShadow (ai/rider.cpp) on the PS2: LockFrameToTexture points the GS at the rider's 128 x 128 shadow
// texture (XYOFFSET centring it on 2048), ShadowClearLockTexture fills it with 0 and shrinks the scissor by a pixel,
// SetShadowCharMatrices hands chain 6 the light's clip matrix with a scale and translation to those pixels, and
// cAnimModel::rendershadow draws the _Shdw parts with DrawCharShadowModel (program 0xCB8: skinned positions, one flat
// colour, grey 0.3 x 128 for the body, the board's for the board); RestoreFrameLock points the GS back at the frame.
// cPlayerShadow::AddShadow then registers the texture as a projector, and DrawPatches draws one more pass of every
// 8 x 8 or mixed patch whose box its clip volume does not exclude: uv = (p, 1) x projMat, ALPHA mode 8,
// (Cd - Cs) x As with As 0x80 (the texture's alpha is TEXA's TA0 everywhere): the frame minus the shadow's grey.
// Here the silhouettes are triangles in their target's own clip space, drawn first in the frame (sGfxDraw::mTarget),
// and each projector pass is a mesh record of the patch's grid drawn right after its patch (the same vertices and
// view, so the same depth: Z test GEQUAL passes where the patch is the front surface).
#include <string.h>

#include "framepace.h"
#include "pcgraphicsman.h"
#include "charcache.h"
#include "gfxslots.h"
#include "../plat/hostlog.h"

extern int cRenderToggles_m_DisablePatchReflection;     // the debug menu's "Disable Patch Reflection" (the shine)

namespace {

/**
 * Round V1: the unit normal of patch record @p rec at its grid point (@p i, @p j) as cBezierCache::computePatchNormals
 * gives it: T1 = dP/ds (the derivative basis (3 s^2, 2 s, 1, 0) down the rows), T2 = dP/dt (along them), n =
 * normalize(T2 x T1), left as it is when its length is 0. s and t step as GfxEvalPatchGrid's (1 / 7 in float32).
 */
void PatchNormal(const sGfxRecord& rec, int i, int j, float n[3])
{
    const float step = 0.14285715f;
    float s = (float)i * step, t = (float)j * step;
    const float bs[4] = {s * s * s, s * s, s, 1.0f}, ds[4] = {3.0f * s * s, 2.0f * s, 1.0f, 0.0f};
    const float bt[4] = {t * t * t, t * t, t, 1.0f}, dt[4] = {3.0f * t * t, 2.0f * t, 1.0f, 0.0f};
    float t1[3], t2[3];
    for (int e = 0; e < 3; e++) {
        float a1 = 0.0f, a2 = 0.0f;
        for (int a = 0; a < 4; a++) {
            float rd = 0.0f, rb = 0.0f;         // row a of the patch through the derivative / plain basis in s
            for (int k = 0; k < 4; k++)
                rd += rec.mCoeff[4 * a + k][e] * ds[k], rb += rec.mCoeff[4 * a + k][e] * bs[k];
            a1 += rd * bt[a];
            a2 += rb * dt[a];
        }
        t1[e] = a1, t2[e] = a2;
    }
    float c[3] = {t2[1] * t1[2] - t2[2] * t1[1], t2[2] * t1[0] - t2[0] * t1[2], t2[0] * t1[1] - t2[1] * t1[0]};
    float l = __builtin_sqrtf(c[0] * c[0] + c[1] * c[1] + c[2] * c[2]);
    float k = l != 0.0f ? 1.0f / l : 1.0f;
    n[0] = c[0] * k, n[1] = c[1] * k, n[2] = c[2] * k;
}

/** Round V1: the terrain's shine pass, unless SSX3_GFX_SHINE=0 or the debug menu's Disable Patch Reflection. */
int ShineOn()
{
    static int sOn = -1;
    if (sOn < 0) {
        const char* v = GfxGetEnv("SSX3_GFX_SHINE");
        sOn = !v || *v != '0';
    }
    return sOn && cRenderToggles_m_DisablePatchReflection == 0;
}

/** A 32-bit word of game data at @p p + @p off. */
unsigned int Word(const void* p, int off)
{
    unsigned int v;
    memcpy(&v, (const char*)p + off, 4);
    return v;
}

/** A GS colour byte of @p c (0..1 as 0..0x80, as BoneHeader / ShadowClearLockTexture convert). */
unsigned char GsByte(float c)
{
    int v = (int)(c * 128.0f);
    return (unsigned char)(v < 0 ? 0 : (v > 255 ? 255 : v));
}

/** (x, y, z, 1) x @p m (row vectors): @p out x, y, z, w. */
void RowTransform(const float m[4][4], float x, float y, float z, float out[4])
{
    for (int j = 0; j < 4; j++)
        out[j] = x * m[0][j] + y * m[1][j] + z * m[2][j] + m[3][j];
}

/**
 * The box [@p mn, @p mx] against the clip volume of @p m (row vectors; -w <= x, y, z <= w): 0 when every corner is
 * outside the same plane (ClipBoundBox's GM_CLIPCODE_OUTSIDE), else 1.
 */
int BoxHits(const float* mn, const float* mx, const float m[4][4])
{
    unsigned int all = 0x3F;
    for (int c = 0; c < 8; c++) {
        float q[4];
        RowTransform(m, (c & 1) ? mx[0] : mn[0], (c & 2) ? mx[1] : mn[1], (c & 4) ? mx[2] : mn[2], q);
        unsigned int code = (q[0] < -q[3]) | (q[0] > q[3]) << 1 | (q[1] < -q[3]) << 2 | (q[1] > q[3]) << 3 |
                            (q[2] < -q[3]) << 4 | (q[2] > q[3]) << 5;
        all &= code;
    }
    return all == 0;
}

} // namespace

/** AddLockedFrameTexture (slot 52): the texture id, made a render target of the GS size (TEX0.TW / TH). */
int cPCGraphicsMan::AddLockedFrameTexture(int width, int height, int texelType)
{
    int id = cNullGraphicsMan::AddLockedFrameTexture(width, height, texelType);
    int w = 1, h = 1;
    while (w < width)
        w <<= 1;
    while (h < height)
        h <<= 1;
    if (id >= 0 && mNumTargets < kMaxTargets && w <= 1024 && h <= 1024) {
        mTargets[mNumTargets].mTexture = id;
        mTargets[mNumTargets].mWidth = w;
        mTargets[mNumTargets].mHeight = h;
        mNumTargets++;
        mBackend->CreateTarget(id, w, h);
    }
    return id;
}

/** The render target of texture @p texId, or 0. */
const cPCGraphicsMan::sTarget* cPCGraphicsMan::target(int texId) const
{
    for (int k = 0; k < mNumTargets; k++)
        if (mTargets[k].mTexture == texId)
            return &mTargets[k];
    return 0;
}

/** The batch of the current lock (opened on its first use), or 0 when nothing is locked or the frame is full. */
cPCGraphicsMan::sShadowBatch* cPCGraphicsMan::shadowBatch()
{
    if (mLockedTexture < 0 || !target(mLockedTexture))
        return 0;
    if (mShadowOpen >= 0 && mShadowBatches[mShadowOpen].mTexture == mLockedTexture)
        return &mShadowBatches[mShadowOpen];
    if (mNumShadowBatches >= kMaxTargets)
        return 0;
    mShadowOpen = mNumShadowBatches++;
    sShadowBatch* b = &mShadowBatches[mShadowOpen];
    memset(b, 0, sizeof *b);
    b->mTexture = mLockedTexture;
    b->mFirst = mNumShadowVerts;
    return b;
}

/** RestoreFrameLock (slot 54): the current lock's batch is complete. */
bool cPCGraphicsMan::RestoreFrameLock()
{
    mShadowOpen = -1;
    return cNullGraphicsMan::RestoreFrameLock();
}

/** ShadowClearLockTexture (slot 55): the locked target cleared to @p clearCol (GS bytes) before its silhouettes. */
void cPCGraphicsMan::ShadowClearLockTexture(int texId, const tARGB& clearCol)
{
    cNullGraphicsMan::ShadowClearLockTexture(texId, clearCol);
    sShadowBatch* b = texId == mLockedTexture ? shadowBatch() : 0;
    if (!b)
        return;
    b->mClear = 1;
    b->mClearColour[0] = GsByte(clearCol.R);
    b->mClearColour[1] = GsByte(clearCol.G);
    b->mClearColour[2] = GsByte(clearCol.B);
    b->mClearColour[3] = GsByte(clearCol.A);
}

/** SetShadowCharMatrices (slot 101): the shadow's clip matrix, scale and translation for DrawCharShadowModel. */
void cPCGraphicsMan::SetShadowCharMatrices(const t4Matrix& sproj, const t4Vector& sscale, const t4Vector& strans)
{
    cNullGraphicsMan::SetShadowCharMatrices(sproj, sscale, strans);
    mShadowProj = sproj;
    mShadowScale = sscale;
    mShadowTrans = strans;
}

/**
 * DrawCharShadowModel (slot 100; cPS2GraphicsMan::DrawCharShadowModel + chain 6's 0xCB8): every chunk with flag 1 of
 * the part, its shadow batches (cPCCharCache) skinned by the blended matrices (GenerateBlendedMatrices, as
 * DrawCharModel), through SetShadowCharMatrices' matrix to the locked texture's pixels, in @p shadowCol (GS bytes,
 * alpha 0 as the program writes it) into the current lock's batch.
 */
void cPCGraphicsMan::DrawCharShadowModel(const tMdfModelHeader* header, const char* data, const tARGB& shadowCol)
{
    cNullGraphicsMan::DrawCharShadowModel(header, data, shadowCol);
    if (!header || !data || !GfxFxEnabled(kGfxFxShadow) || !GfxCharsEnabled() || GfxLean())
        return;
    sShadowBatch* b = shadowBatch();
    const sTarget* t = target(mLockedTexture);
    const sGfxCharMesh* mesh = b && t ? cPCCharCache::Get().Mesh(header, data) : 0;
    if (!mesh)
        return;
    const unsigned char* chunks = (const unsigned char*)data + Word(header, 0x20);
    int numChunks = (short)Word(header, 0x48);
    float w = (float)t->mWidth, h = (float)t->mHeight;
    float ox = 2048.0f - 0.5f * w, oy = 2048.0f - 0.5f * h;      // the lock's XYOFFSET
    sGfxVertex v;
    memset(&v, 0, sizeof v);
    v.mW = 1.0f;
    v.mR = GsByte(shadowCol.R), v.mG = GsByte(shadowCol.G), v.mB = GsByte(shadowCol.B), v.mA = 0;
    for (int c = 0; c < numChunks && c < mesh->mNumChunks; c++) {
        const sGfxCharChunk& ch = mesh->mChunks[c];
        if (!(Word(chunks + 0x14 * c, 0) & 1) || ch.mNumShadowIndices <= 0)
            continue;
        if (!mShadowVerts || mNumShadowVerts + ch.mNumShadowIndices > kMaxShadowVerts)
            return;
        const unsigned short* ix = mesh->mIndices + ch.mFirstShadowIndex;
        for (int k = 0; k < ch.mNumShadowIndices; k++) {
            const sGfxCharVertex& s = mesh->mVertices[ch.mFirstVertex + ix[k]];
            const t4Matrix& m = mPalette[s.mBone < kMaxPalette ? s.mBone : 0];
            float p[3], q[4];
            for (int j = 0; j < 3; j++)
                p[j] = (&m.row[0].x)[j] * s.mX + (&m.row[1].x)[j] * s.mY + (&m.row[2].x)[j] * s.mZ
                       + (&m.row[3].x)[j];
            RowTransform((const float(*)[4])&mShadowProj, p[0], p[1], p[2], q);
            float px = q[0] * mShadowScale.x + mShadowTrans.x - ox;
            float py = q[1] * mShadowScale.y + mShadowTrans.y - oy;
            v.mX = 2.0f * px / w - 1.0f;
            v.mY = 1.0f - 2.0f * py / h;
            mShadowVerts[mNumShadowVerts++] = v;
        }
        b->mCount += ch.mNumShadowIndices;
    }
}

/** AddProjectiveTexture (slot 67): a projector for this frame's terrain in the current view (8 per view). */
void cPCGraphicsMan::AddProjectiveTexture(const t4Vector& pos, const t4Matrix& clipMat, const t4Matrix& projMat,
                                          float intensity, int texId)
{
    cNullGraphicsMan::AddProjectiveTexture(pos, clipMat, projMat, intensity, texId);
    if (!GfxFxEnabled(kGfxFxShadow) || mNumProjectors >= kMaxProjectors || !target(texId))
        return;
    int view = recordView();
    int inView = 0;
    for (int k = 0; k < mNumProjectors; k++)
        inView += mProjectors[k].mView == view;
    if (view < 0 || inView >= kMaxProjectorsPerView)
        return;
    sProjector& p = mProjectors[mNumProjectors++];
    memcpy(p.mClip, &clipMat, sizeof p.mClip);
    memcpy(p.mUv, &projMat, sizeof p.mUv);
    p.mIntensity = intensity;
    p.mTexture = texId;
    p.mView = view;
}

/**
 * DrawFrame, after the sort: the frame's shadow batches become draws into their targets at the front of the list
 * (the PS2's layer 1: before any surface samples them), and every 8 x 8 or mixed patch a projector of its view hits
 * gets the projector pass (a mesh record of its grid, the shadow texture, (Cd - Cs) x FIX, FIX = 0x80 x intensity,
 * Z test GEQUAL without writes, clamped, bilinear) right after it. Resets the frame's shadows and projectors.
 */
void cPCGraphicsMan::queueShadows()
{
    int first = mList.mNumDraws;
    static const unsigned int kLayer1[5] = {0, 0, 1u << 5, 0, 0};
    for (int i = 0; i < mNumShadowBatches; i++) {
        const sShadowBatch& b = mShadowBatches[i];
        const sTarget* t = target(b.mTexture);
        if (!t)
            continue;
        sGfxRenderState st;
        memset(&st, 0, sizeof st);
        st.mTexture = -1;
        st.mZFunc = kGfxZAlways;
        st.mScissor[2] = (short)(t->mWidth - 1);
        st.mScissor[3] = (short)(t->mHeight - 1);
        if (b.mClear) {
            sGfxVertex* v = GfxDrawListAdd(&mList, st, 6, kLayer1, -1);
            if (v) {
                static const float kQuad[6][2] = {{-1, 1}, {1, 1}, {-1, -1}, {1, 1}, {1, -1}, {-1, -1}};
                for (int k = 0; k < 6; k++) {
                    memset(&v[k], 0, sizeof v[k]);
                    v[k].mX = kQuad[k][0], v[k].mY = kQuad[k][1], v[k].mW = 1.0f;
                    memcpy(&v[k].mR, b.mClearColour, 4);
                }
                mList.mDraws[mList.mNumDraws - 1].mTarget = b.mTexture;
            }
            st.mScissor[0] = st.mScissor[1] = 1;      // the clear's packet shrinks the scissor by a pixel
            st.mScissor[2] = (short)(t->mWidth - 2);
            st.mScissor[3] = (short)(t->mHeight - 2);
        }
        if (b.mCount >= 3) {
            sGfxVertex* v = GfxDrawListAdd(&mList, st, b.mCount, kLayer1, -1);
            if (v) {
                memcpy(v, mShadowVerts + b.mFirst, sizeof(sGfxVertex) * (size_t)b.mCount);
                mList.mDraws[mList.mNumDraws - 1].mTarget = b.mTexture;
                if (GfxPaceKeep())          // round FX1: the pose between ticks (framepace.cpp)
                    GfxDrawListAddFx(&mList, kGfxFxSilhouette, t, 0, 0, 0);
            }
        }
    }
    GfxDrawListMoveToFront(&mList, first);
    int n0 = mList.mNumDraws;
    const int shine = ShineOn();
    int* after = mNumProjectors || shine ? (int*)GfxFrameAlloc((int)sizeof(int) * 5 * (n0 + 1)) : 0;
    int placed = 0, maxPlaced = 5 * (n0 + 1), shined = 0;
    for (int d = 0; after && d < n0; d++) {
        if (mList.mDraws[d].mRecord < 0)
            continue;
        sGfxDraw draw = mList.mDraws[d];
        sGfxRecord rec = mList.mRecords[draw.mRecord];
        if (rec.mKind != kGfxRecordPatch || !rec.mGrid)
            continue;
        if (shine && (rec.mFlags & 0x600000) && placed < maxPlaced && shinePass(draw, rec)) {
            after[placed++] = d;            // the PS2's ring: the patch, its shine pass, then its projector passes
            shined++;
        }
        if (rec.mQueue < 2)
            continue;
        for (int i = 0; i < mNumProjectors && placed < maxPlaced; i++) {
            const sProjector& p = mProjectors[i];
            if (p.mView != rec.mView || !BoxHits(rec.mMin, rec.mMax, p.mClip))
                continue;
            sGfxModelVertex* mv = (sGfxModelVertex*)GfxFrameAlloc((int)sizeof(sGfxModelVertex) * kGfxPatchVertices);
            if (!mv)
                break;
            for (int k = 0; k < kGfxPatchVertices; k++) {
                const sGfxTerrainVertex& g = rec.mGrid->mVertices[k];
                float q[4];
                RowTransform(p.mUv, g.mX, g.mY, g.mZ, q);
                memset(&mv[k], 0, sizeof mv[k]);
                mv[k].mX = g.mX, mv[k].mY = g.mY, mv[k].mZ = g.mZ;
                mv[k].mU = q[0], mv[k].mV = q[1];
            }
            sGfxRenderState st;
            memset(&st, 0, sizeof st);
            st.mTexture = (short)p.mTexture;
            st.mTexFunc = kGfxTfxModulate;
            st.mBlend = 1;
            st.mBlendA = kGfxBlendCd, st.mBlendB = kGfxBlendCs, st.mBlendC = kGfxBlendFix, st.mBlendD = kGfxBlendZero;
            int fix = (int)(p.mIntensity * 128.0f);
            st.mBlendFix = (unsigned char)(fix < 0 ? 0 : (fix > 255 ? 255 : fix));
            st.mAlphaFunc = kGfxAlphaAlways;
            st.mZTest = 1;
            st.mZFunc = kGfxZGEqual;
            st.mClampU = st.mClampV = 1;
            st.mBilinear = 1;
            st.mPerspective = 1;
            st.mWriteMask = kGfxWriteNoAlpha;  // round V2: GS context 2, FRAME_2 FBMSK 0xFF000000 (flipDisplayBuffers)
            memcpy(st.mScissor, draw.mState.mScissor, sizeof st.mScissor);
            sGfxRecord* r = GfxDrawListAddRecord(&mList, st, draw.mSortState, draw.mSortView);
            if (!r)
                break;
            r->mKind = kGfxRecordMesh;
            r->mView = rec.mView;
            r->mSource = rec.mSource;
            r->mId = rec.mId;
            for (int a = 0; a < 4; a++)
                for (int c = 0; c < 4; c++)
                    r->mWorld[a][c] = a == c ? 1.0f : 0.0f;
            memcpy(r->mMin, rec.mMin, sizeof r->mMin);
            memcpy(r->mMax, rec.mMax, sizeof r->mMax);
            r->mOpacity = 1.0f;
            r->mMeshVertices = mv;
            r->mMeshIndices = GfxPatchGridIndices();
            r->mNumMeshVertices = kGfxPatchVertices;
            r->mNumMeshIndices = kGfxPatchIndices;
            r->mColour[0] = r->mColour[1] = r->mColour[2] = r->mColour[3] = 0x80;
            if (GfxPaceKeep()) {            // round FX1: the UVs follow the projector between ticks (framepace.cpp)
                r->mOwner = target(p.mTexture);
                r->mPaceVertices = 1;
            }
            after[placed++] = d;
        }
    }
    if (placed)
        GfxDrawListPlaceAfter(&mList, n0, after);
    if (mFxLog > 0 && mList.mFrame % mFxLog == 0)
        HostLog("gfx", "shadows frame %d: %d targets, %d batches (%d triangles), %d projectors, %d projector passes;"
                " %d shine passes", mList.mFrame, mNumTargets, mNumShadowBatches, mNumShadowVerts / 3, mNumProjectors,
                placed - shined, shined);
    mStats.mShinePasses += shined;
    mNumShadowBatches = 0;
    mShadowOpen = -1;
    mNumShadowVerts = 0;
    mNumProjectors = 0;
}

/**
 * Round V1: the shine pass of patch record @p rec (drawn by @p draw), cPS2BezierMan::addShinePass's: a mesh record of
 * its grid in the same view and sort words, coloured 0x80 as chains 1 / 2 colour every vertex, with uv = (n, 1) x the
 * shine matrix AddPatch kept (n the patch's normal at the grid point), texture 1 = the patch's m_sTextures[2] or
 * mSpecTexID when that is negative, with its function, clamped (word 0 |= 0x30), and ALPHA_2 mode 17 (Cs x Ad + Cd)
 * for flag 0x400000, else mode 2 (Cs + Cd). The PS2 queues the pass in the draw ring right behind the patch
 * (continuation flag 1: the patch's bucket; TERRAIN.md sections 5-6). Round V2 (the white streaks seen through the
 * map):
 *   - the tests are DrawPatches' pushed state's, which addShinePass copies: TEST from the patch's word 1 (ZTST
 *     GEQUAL, so the same depth as the patch and nothing nearer; ATE ALWAYS, AREF) and ZBUF's ZMSK (bit 22). The
 *     patch record's own draw state carries none (the back ends draw patches with the terrain's fixed tests), so a copy
 *     of it drew the shine with no Z test, through everything in front of the patch;
 *   - GS context 2 never writes the frame alpha (FRAME_2 FBMSK 0xFF000000, flipDisplayBuffers), so Ad is what the
 *     patch's base pass wrote, the base texel's alpha (GfxTerrainShade): on the shine patches' snow and ice a gloss
 *     mask (0-81 of 0x80, means 6-19), so the glint shows on the mask's specks only.
 * @return 1 when queued
 */
int cPCGraphicsMan::shinePass(const sGfxDraw& draw, const sGfxRecord& rec)
{
    int tex = rec.mTextures[2] >= 0 ? rec.mTextures[2] : mSpecTexID;
    if (tex < 0 || tex >= kMaxTextures)
        return 0;
    sGfxModelVertex* mv = (sGfxModelVertex*)GfxFrameAlloc((int)sizeof(sGfxModelVertex) * kGfxPatchVertices);
    if (!mv)
        return 0;
    for (int i = 0, k = 0; i < kGfxPatchGrid; i++) {
        for (int j = 0; j < kGfxPatchGrid; j++, k++) {
            const sGfxTerrainVertex& g = rec.mGrid->mVertices[k];
            float n[3];
            PatchNormal(rec, i, j, n);
            mv[k].mX = g.mX, mv[k].mY = g.mY, mv[k].mZ = g.mZ;
            mv[k].mU = n[0] * rec.mUvMatrix[0][0] + n[1] * rec.mUvMatrix[1][0] + n[2] * rec.mUvMatrix[2][0]
                       + rec.mUvMatrix[3][0];
            mv[k].mV = n[0] * rec.mUvMatrix[0][1] + n[1] * rec.mUvMatrix[1][1] + n[2] * rec.mUvMatrix[2][1]
                       + rec.mUvMatrix[3][1];
            mv[k].mNx = n[0], mv[k].mNy = n[1], mv[k].mNz = n[2];
        }
    }
    sGfxRenderState st = draw.mState;          // the patch's scissor
    const unsigned int w1 = draw.mSortState[1];  // round V2: sGifPacket::addTest / sGifPacket::addZBuf of the patch's word 1
    const unsigned int atest = (w1 >> 20) & 3, ztest = (w1 >> 23) & 3;
    st.mAlphaTest = 1;
    st.mAlphaFunc = atest == 2 ? kGfxAlphaLess : (atest == 3 ? kGfxAlphaGreater : kGfxAlphaAlways);
    st.mAlphaRef = (unsigned char)((w1 >> 12) & 0xFF);
    st.mAlphaFail = kGfxAFailFbOnly;
    st.mZTest = 1;
    st.mZFunc = ztest == 1 ? kGfxZGEqual : (ztest == 0 ? kGfxZGreater : kGfxZAlways);
    st.mZWrite = ((w1 >> 22) & 1) == 0;
    st.mTexture = (short)tex;
    st.mTexFunc = mTexFunc[tex];
    st.mBlend = 1;
    if (rec.mFlags & 0x400000) {                // Cs x Ad + Cd
        st.mBlendA = kGfxBlendCs, st.mBlendB = kGfxBlendZero, st.mBlendC = kGfxBlendAd, st.mBlendD = kGfxBlendCd;
    } else {                                    // Cs + Cd (FIX 0x80)
        st.mBlendA = kGfxBlendCs, st.mBlendB = kGfxBlendZero, st.mBlendC = kGfxBlendFix, st.mBlendD = kGfxBlendCd;
    }
    st.mBlendFix = 0x80;
    st.mClampU = st.mClampV = 1;
    st.mBilinear = 1;
    st.mPerspective = 1;
    st.mMipmap = 1;
    st.mWriteMask |= kGfxWriteNoAlpha;          // round V2: context 2 leaves the frame alpha (FRAME_2 FBMSK)
    sGfxRecord* r = GfxDrawListAddRecord(&mList, st, draw.mSortState, draw.mSortView);
    if (!r)
        return 0;
    r->mKind = kGfxRecordMesh;
    r->mView = rec.mView;
    r->mSource = rec.mSource;
    r->mId = rec.mId;
    for (int a = 0; a < 4; a++)
        for (int c = 0; c < 4; c++)
            r->mWorld[a][c] = a == c ? 1.0f : 0.0f;
    memcpy(r->mMin, rec.mMin, sizeof r->mMin);
    memcpy(r->mMax, rec.mMax, sizeof r->mMax);
    r->mOpacity = 1.0f;
    r->mMeshVertices = mv;
    r->mMeshIndices = GfxPatchGridIndices();
    r->mNumMeshVertices = kGfxPatchVertices;
    r->mNumMeshIndices = kGfxPatchIndices;
    r->mColour[0] = r->mColour[1] = r->mColour[2] = r->mColour[3] = 0x80;
    return 1;
}
