// Host platform layer: plat/gfx, the PC renderer's terrain patch manager (see bezierman.h).
// Never compiled by the PS2 build.

#include <math.h>
#include <stdlib.h>
#include <string.h>

#include "bezierman.h"
#include "framepace.h"

#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Weverything"
#include "placementnew.h"
#include "world/patchrecord.h"
#pragma clang diagnostic pop

#include "../plat/arena.h"         // PlatHostObjectAlloc (round N0E)

// ---- the factory ------------------------------------------------------------------------------------------------

/**
 * cBezierMan_construct (replaced: _Z20cBezierMan_constructv, host/replaced_functions.txt): on the PS2 it allocates
 * 0x9C90 bytes tagged "PS2BezierMan" and constructs a cPS2BezierMan. The host makes the PC terrain manager, or the
 * null one with SSX3_GFX=null, in the host heap with a 0x9C90-byte stand-in in the game's (round N0E:
 * PlatHostObjectAlloc). The base constructor publishes the object in cBezierMan_TheBezierMan; cSSXApp::init
 * ignores the result.
 */
void* cBezierMan_construct()
{
    const char* which = GfxGetEnv("SSX3_GFX");
    if (which && !strcmp(which, "null")) {
        void* mem = PlatHostObjectAlloc(sizeof(cNullBezierMan), 0x9C90, "PS2BezierMan", 0);
        return new (mem) cNullBezierMan;
    }
    void* mem = PlatHostObjectAlloc(sizeof(cPCBezierMan), 0x9C90, "PS2BezierMan", 0);
    return new (mem) cPCBezierMan;
}

// ---- the grid ---------------------------------------------------------------------------------------------------

void GfxEvalPatchGrid(const tPatchRecord* patch, sGfxPatchGrid* grid)
{
    const int n = kGfxPatchGrid;
    const float step = 0.14285715f;             // cBezierCache::allocateCaches' 8 x 8 step, 1 / 7 in float32
    float basis[kGfxPatchGrid][4];
    for (int i = 0; i < n; i++) {
        float s = (float)i * step;
        float ss = s * s;
        basis[i][0] = ss * s, basis[i][1] = ss, basis[i][2] = s, basis[i][3] = 1.0f;
    }
    const float(*blocks[4])[4] = {patch->m_fBm0, patch->m_fBm1, patch->m_fBm2, patch->m_fBm3};
    grid->mId = patch->m_RID;
    grid->mSource = patch;
    for (int i = 0; i < n; i++) {
        // row_a(s) = sum_k Bm_a[k] * basis(s)[k], then P(s, t) = sum_a row_a(s) * basis(t)[a], both in lane order
        float rows[4][3];
        for (int a = 0; a < 4; a++)
            for (int e = 0; e < 3; e++)
                rows[a][e] = ((blocks[a][0][e] * basis[i][0] + blocks[a][1][e] * basis[i][1])
                              + blocks[a][2][e] * basis[i][2]) + blocks[a][3][e] * basis[i][3];
        for (int j = 0; j < n; j++) {
            float p[3];
            for (int e = 0; e < 3; e++)
                p[e] = ((rows[0][e] * basis[j][0] + rows[1][e] * basis[j][1]) + rows[2][e] * basis[j][2])
                       + rows[3][e] * basis[j][3];
            sGfxTerrainVertex& v = grid->mVertices[i * n + j];
            v.mX = p[0], v.mY = p[1], v.mZ = p[2];
        }
    }
    // fillPatchUVs: row i's ends step from the first row's to the last row's; the row's points step between them.
    // fillPatchLightmapUVs: u = origin.u + size.u * s, v = origin.v + size.v * t
    const float(*uv)[4] = patch->m_fUV0;
    const float* map = patch->m_fMapScale;
    const float inv = 1.0f / (float)(n - 1);
    for (int i = 0; i < n; i++) {
        float fi = (float)i * inv;
        float lu = uv[0][0] + (uv[1][0] - uv[0][0]) * fi, lv = uv[0][1] + (uv[1][1] - uv[0][1]) * fi;
        float ru = uv[0][2] + (uv[1][2] - uv[0][2]) * fi, rv = uv[0][3] + (uv[1][3] - uv[0][3]) * fi;
        for (int j = 0; j < n; j++) {
            float fj = (float)j * inv;
            sGfxTerrainVertex& v = grid->mVertices[i * n + j];
            v.mU = lu + (ru - lu) * fj;
            v.mV = lv + (rv - lv) * fj;
            v.mLu = map[0] + map[2] * fi;
            v.mLv = map[1] + map[3] * fj;
        }
    }
}

// ---- the cache --------------------------------------------------------------------------------------------------

cPCBezierMan* cPCBezierMan::sActive;
const float cPCBezierMan::kDefaultWeld = 2.0f;

cPCBezierMan::cPCBezierMan()
{
    mBuckets = (sEntry**)calloc(kBuckets, sizeof(sEntry*));
    mRetiredList = 0;
    mRetiredOld[0] = mRetiredOld[1] = mRetiredOld[2] = 0;
    memset(&mCache, 0, sizeof mCache);
    const char* weld = GfxGetEnv("SSX3_GFX_WELD");
    mWeldDistance = weld ? (float)atof(weld) : kDefaultWeld;
    mWeldBuckets = (int*)malloc(kWeldBuckets * sizeof(int));
    if (mWeldBuckets)
        memset(mWeldBuckets, 0xFF, kWeldBuckets * sizeof(int));
    else
        mWeldDistance = 0.0f;
    mPoints = 0;
    mNumPoints = mMaxPoints = 0;
    mFreePoint = -1;
    sActive = this;
}

cPCBezierMan::~cPCBezierMan()
{
    GfxPaceDrop();                      // round F1: the paced pictures' grids go (round R1: first: the render
                                        // thread lets go of them before they are freed)
    for (int b = 0; mBuckets && b < kBuckets; b++) {
        while (sEntry* e = mBuckets[b]) {
            mBuckets[b] = e->mNext;
            free(e);
        }
    }
    EndFrame();
    for (int g = 0; g < 3; g++) {
        while (sEntry* e = mRetiredOld[g]) {
            mRetiredOld[g] = e->mNext;
            free(e);
        }
    }
    free(mBuckets);
    free(mWeldBuckets);
    free(mPoints);
    if (sActive == this)
        sActive = 0;
}

/** Purge (PS2: frees nothing the host keeps): the grids follow the stream's resolve / unresolve, not this slot. */
void cPCBezierMan::Purge()
{
    cNullBezierMan::Purge();
}

unsigned int cPCBezierMan::bucketOf(unsigned int rid)
{
    return (rid * 2654435761u) >> 20 & (kBuckets - 1);
}

cPCBezierMan::sEntry* cPCBezierMan::find(unsigned int rid) const
{
    if (!mBuckets)
        return 0;
    for (sEntry* e = mBuckets[bucketOf(rid)]; e; e = e->mNext)
        if (e->mGrid.mId == rid)
            return e;
    return 0;
}

/** Evaluates @p patch's grid into a new cache entry (the caller has removed any older one). @return it, or 0 */
cPCBezierMan::sEntry* cPCBezierMan::build(const tPatchRecord* patch)
{
    sEntry* e = mBuckets ? (sEntry*)malloc(sizeof(sEntry)) : 0;
    if (!e)
        return 0;
    GfxEvalPatchGrid(patch, &e->mGrid);
    weld(e);
    unsigned int b = bucketOf(patch->m_RID);
    e->mNext = mBuckets[b];
    mBuckets[b] = e;
    if (++mCache.mLive > mCache.mPeak)
        mCache.mPeak = mCache.mLive;
    return e;
}

/** Moves resource @p rid's grid (if any) from the cache to the retired list. */
void cPCBezierMan::retire(unsigned int rid)
{
    for (sEntry** link = &mBuckets[bucketOf(rid)]; *link; link = &(*link)->mNext) {
        sEntry* e = *link;
        if (e->mGrid.mId != rid)
            continue;
        *link = e->mNext;
        unweld(e);
        e->mNext = mRetiredList;
        mRetiredList = e;
        mCache.mLive--;
        mCache.mRetired++;
        return;
    }
    mCache.mUnknown++;
}

// ---- welding ----------------------------------------------------------------------------------------------------

/** The weld hash bucket of grid cell (@p x, @p y, @p z) (cells of mWeldDistance). */
int cPCBezierMan::cellOf(int x, int y, int z) const
{
    unsigned int h = (unsigned int)x * 73856093u ^ (unsigned int)y * 19349663u ^ (unsigned int)z * 83492791u;
    return (int)(h & (kWeldBuckets - 1));
}

/**
 * Snaps @p e's boundary vertices (rows 0 and N - 1, columns 0 and N - 1) to the nearest shared point within
 * mWeldDistance, or makes each a new shared point; records the points used in e->mWeld.
 */
void cPCBezierMan::weld(sEntry* e)
{
    const int n = kGfxPatchGrid;
    for (int k = 0; k < kBoundary; k++)
        e->mWeld[k] = -1;
    if (mWeldDistance <= 0.0f)
        return;
    const float cell = mWeldDistance;
    for (int k = 0; k < kBoundary; k++) {
        // boundary vertex k: row 0 left to right, column N - 1 down, row N - 1 right to left, column 0 up
        int side = k / (n - 1), t = k % (n - 1), i, j;
        if (side == 0)
            i = 0, j = t;
        else if (side == 1)
            i = t, j = n - 1;
        else if (side == 2)
            i = n - 1, j = n - 1 - t;
        else
            i = n - 1 - t, j = 0;
        sGfxTerrainVertex& v = e->mGrid.mVertices[i * n + j];
        float p[3] = {v.mX, v.mY, v.mZ};
        int c[3];
        for (int a = 0; a < 3; a++)
            c[a] = (int)floorf(p[a] / cell);
        int best = -1;
        float bestD = mWeldDistance * mWeldDistance;
        for (int dz = -1; dz <= 1; dz++)
            for (int dy = -1; dy <= 1; dy++)
                for (int dx = -1; dx <= 1; dx++)
                    for (int q = mWeldBuckets[cellOf(c[0] + dx, c[1] + dy, c[2] + dz)]; q >= 0; q = mPoints[q].mNext) {
                        const float* s = mPoints[q].mPos;
                        float d = (s[0] - p[0]) * (s[0] - p[0]) + (s[1] - p[1]) * (s[1] - p[1])
                                  + (s[2] - p[2]) * (s[2] - p[2]);
                        if (d <= bestD)
                            best = q, bestD = d;
                    }
        if (best >= 0) {
            const float* s = mPoints[best].mPos;
            v.mX = s[0], v.mY = s[1], v.mZ = s[2];
            mPoints[best].mRefs++;
            e->mWeld[k] = best;
            mCache.mWelded++;
            float d = sqrtf(bestD);
            if (d > mCache.mWeldMax)
                mCache.mWeldMax = d;
            continue;
        }
        if (mFreePoint < 0) {
            if (mNumPoints == mMaxPoints) {
                int m = mMaxPoints ? mMaxPoints * 2 : 32768;
                sPoint* pts = (sPoint*)realloc(mPoints, sizeof(sPoint) * m);
                if (!pts)
                    continue;
                mPoints = pts;
                mMaxPoints = m;
            }
            mPoints[mNumPoints].mNext = -1;
            mFreePoint = mNumPoints++;
        }
        int q = mFreePoint;
        mFreePoint = mPoints[q].mNext;
        sPoint& pt = mPoints[q];
        pt.mPos[0] = p[0], pt.mPos[1] = p[1], pt.mPos[2] = p[2];
        pt.mRefs = 1;
        pt.mCell = cellOf(c[0], c[1], c[2]);
        pt.mNext = mWeldBuckets[pt.mCell];
        mWeldBuckets[pt.mCell] = q;
        e->mWeld[k] = q;
        mCache.mWeldPoints++;
    }
}

/** Releases @p e's shared boundary points; a point no grid uses leaves the hash. */
void cPCBezierMan::unweld(sEntry* e)
{
    for (int k = 0; k < kBoundary; k++) {
        int q = e->mWeld[k];
        e->mWeld[k] = -1;
        if (q < 0 || --mPoints[q].mRefs > 0)
            continue;
        for (int* link = &mWeldBuckets[mPoints[q].mCell]; *link >= 0; link = &mPoints[*link].mNext) {
            if (*link == q) {
                *link = mPoints[q].mNext;
                break;
            }
        }
        mPoints[q].mNext = mFreePoint;
        mFreePoint = q;
        mCache.mWeldPoints--;
    }
}

void cPCBezierMan::PatchResolved(const tPatchRecord* patch)
{
    sEntry* e = find(patch->m_RID);
    if (e && e->mGrid.mSource == patch)
        return;                                 // resolved twice at the same address: the grid is current
    if (e)
        retire(patch->m_RID);
    if (build(patch))
        mCache.mBuilt++;
}

void cPCBezierMan::PatchUnresolved(const tPatchRecord* patch)
{
    retire(patch->m_RID);
}

const sGfxPatchGrid* cPCBezierMan::Grid(const tPatchRecord* patch)
{
    sEntry* e = find(patch->m_RID);
    if (e && e->mGrid.mSource == patch)
        return &e->mGrid;
    if (e) {
        mCache.mStale++;
        retire(patch->m_RID);
    }
    e = build(patch);
    if (!e)
        return 0;
    mCache.mLate++;
    return &e->mGrid;
}

void cPCBezierMan::EndFrame()
{
    if (int keep = GfxPaceKeepFrames()) {   // round F1: the two ticks the paced pictures show may still use them
        sEntry* e = mRetiredOld[keep - 1];  // (round R1: three with the render thread)
        for (int i = keep - 1; i > 0; i--)
            mRetiredOld[i] = mRetiredOld[i - 1];
        mRetiredOld[0] = mRetiredList;
        mRetiredList = e;
    }
    if (mRetiredList)
        GfxPaceCheckFree("the Bezier cache's grids");
    while (sEntry* e = mRetiredList) {
        mRetiredList = e->mNext;
        GfxPacePoison(e);
        free(e);
        mCache.mFreed++;
    }
    mCache.mRetired = 0;
}
