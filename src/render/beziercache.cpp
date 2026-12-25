#include "common.h"
#include "eefpu.h"
#include "vu0.h"
#include "world/patchrecord.h"
#include "render/beziercache.h"
#include "visualfx/snowbox.h"
#include "render/graphicsman.h"
#include "visualfx/visualeffectsman.h"
#include "visualfx/transitionman.h"
#include "render/simpletube.h"
#include "render/ps2gridmesh.h"
#include "render/particle.h"
#include "render/ps2bezierman.h"
#include "bx/memnew.h"
#include "bx/memory.h"

#ifdef SKIP_ASM
void* operator new[](unsigned int size, const char* tag, int flags, int d) __asm__("operator_new__FUi");
#endif

//100%
INCLUDE_ASM("render/beziercache", compareIntsAscending);
#ifdef SKIP_ASM
/**
 * Compares two ints for sorting: returns *@p lhs - *@p rhs.
 *
 * A qsort-style comparator (ascending order). No caller or table in retail references it.
 *
 * @param lhs  the first int
 * @param rhs  the second int
 * @return negative, zero or positive as *lhs is below, equal to or above *rhs
 */
extern "C" int compareIntsAscending(int *lhs, int *rhs) {
    return *lhs - *rhs;
}
#endif

//100%
INCLUDE_ASM("render/beziercache", __12cBezierCache);
#ifdef SKIP_ASM
inline void* operator new[](unsigned int, void* p) { return p; }

struct sPtElem2B30 {
    float v[4];
    sPtElem2B30() {}
};

/**
 * Constructs the Bezier patch cache that cPS2BezierMan embeds at +0x10 (mPatchCache): clears its three record pointers.
 *
 * Zeroes the 4x4, 6x6 and 8x8 record arrays at +0xC, +0x10 and +0x14 (the preview's asserts name them m4x4CacheRecord,
 * m6x6CacheRecord, m8x8CacheRecord and check they are NULL before cBezierCache::allocateCaches allocates them). The six placement-new
 * array constructions (4, 6 and 8 t4Vectors, twice: the basis and derivative-basis tables) compile to empty loops;
 * their offsets in the C (+0x20 to +0x1E0) do not match where cBezierCache::allocateCaches keeps the tables (+0x70, +0x1F0), which is
 * harmless since they emit no stores. cPS2BezierMan_cPS2BezierMan calls it.
 */
cBezierCache::cBezierCache()
{
    new ((char*)&mCacheRecord[2]) sPtElem2B30[4];
    new ((char*)&mLMUVCache[0]) sPtElem2B30[6];
    new ((char*)&m6x6Basis[1]) sPtElem2B30[8];
    new ((char*)&m8x8Basis[3]) sPtElem2B30[4];
    new ((char*)&m8x8Basis[7]) sPtElem2B30[6];
    new ((char*)&mFreeNrmListSP[2]) sPtElem2B30[8];
    m4x4CacheRecord = 0;
    m6x6CacheRecord = 0;
    m8x8CacheRecord = 0;
}
#endif

//100%
INCLUDE_ASM("render/beziercache", allocateCaches__12cBezierCacheiiiiii);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
#include "bx/math3d.h"
extern "C" void MEM_fill(void* dst, int c, int n);
// cBezierCache (render/beziercache.cpp): per patch order (4x4, 6x6, 8x8 control points) a record cache with a free
// list, point / uv grids, a normal cache with its own free list, and the cubic basis tables.

struct sBzV2_2B78 {
    float u, v;
    sBzV2_2B78() {}
};

struct sBzPts4_2B78 { t3Vector p[4][4]; };
struct sBzPts6_2B78 { t3Vector p[6][6]; };
struct sBzPts8_2B78 { t3Vector p[8][8]; };
struct sBzUV4_2B78 { sBzV2_2B78 p[4][4]; };
struct sBzUV6_2B78 { sBzV2_2B78 p[6][6]; };
struct sBzUV8_2B78 { sBzV2_2B78 p[8][8]; };

/**
 * Sets up the Bezier patch cache: allocates the record, free-list, position and UV caches for the 4x4, 6x6 and 8x8
 * patch orders and builds their cubic basis tables.
 *
 * For each order it stores the size (mCacheSize, +0x0), allocates that many 12-byte records ("4x4CacheRecord", ...) at
 * +0xC and zero-fills them, an int free list ("4x4FreeList", ...) at +0x24 filled with every index (free-list top
 * +0x3C), a grid of order x order points ("4x4PosCache", 12 bytes each) at +0x48, and two grids of uv pairs at +0x54
 * ("4x4UVCache") and +0x60 ("4x4LMUVCache", the lightmap UVs). The basis tables at +0x70/+0xB0/+0x110 hold (t^3, t^2,
 * t, 1) for t = i / (order - 1); +0x190 points at them and +0x19C holds the orders 4, 6, 8. Every record's third word
 * is set to -1 (no normal entry).
 *
 * The normal cache is optional per order: when @p nn4, @p nn6 or @p nn8 is positive it allocates that many normal grids
 * ("4x4NrmCache", +0x1B4) and a free list ("4x4FreeNrmList", +0x1C0, top +0x1D8) filled with every index; the sizes go
 * to +0x1A8. The derivative tables at +0x1F0/+0x230/+0x290 hold (3t^2, 2t, 1, 0), with pointers at +0x310.
 * cPS2BezierMan::Init calls it with 900, 220, 140 records and 0, 146, 93 normal grids.
 *
 * @param count4x4  number of 4x4 cache records
 * @param count6x6  number of 6x6 cache records
 * @param count8x8  number of 8x8 cache records
 * @param nn4  number of 4x4 normal grids (none when 0)
 * @param nn6  number of 6x6 normal grids
 * @param nn8  number of 8x8 normal grids
 */
void cBezierCache::allocateCaches(int count4x4, int count6x6, int count8x8, int nn4, int nn6, int nn8)
{
    int i, k;
    float curveT;

    mCacheSize[0] = count4x4;
    mCacheSize[1] = count6x6;
    mCacheSize[2] = count8x8;
    m4x4CacheRecord = new ("4x4CacheRecord", 0, 0) sBezierCacheRecord[count4x4];
    m6x6CacheRecord = new ("6x6CacheRecord", 0, 0) sBezierCacheRecord[count6x6];
    m8x8CacheRecord = new ("8x8CacheRecord", 0, 0) sBezierCacheRecord[count8x8];
    mCacheRecord[0] = m4x4CacheRecord;
    mCacheRecord[1] = m6x6CacheRecord;
    mCacheRecord[2] = m8x8CacheRecord;
    MEM_fill(m4x4CacheRecord, 0, count4x4 * sizeof(sBezierCacheRecord));
    MEM_fill(m6x6CacheRecord, 0, count6x6 * sizeof(sBezierCacheRecord));
    MEM_fill(m8x8CacheRecord, 0, count8x8 * sizeof(sBezierCacheRecord));

    mFreeListBuffer[0] = new ("4x4FreeList", 0, 0) int[count4x4];
    mFreeListBuffer[1] = new ("6x6FreeList", 0, 0) int[count6x6];
    mFreeListBuffer[2] = new ("8x8FreeList", 0, 0) int[count8x8];
    mFreeList[0] = mFreeListBuffer[0];
    mFreeList[1] = mFreeListBuffer[1];
    mFreeList[2] = mFreeListBuffer[2];
    mFreeListSP[0] = 0;
    mFreeListSP[1] = 0;
    mFreeListSP[2] = 0;
    for (i = 0; i < count4x4; i++)
        mFreeList[0][mFreeListSP[0]++] = i;
    for (i = 0; i < count6x6; i++)
        mFreeList[1][mFreeListSP[1]++] = i;
    for (i = 0; i < count8x8; i++)
        mFreeList[2][mFreeListSP[2]++] = i;

    {
        t3Vector*& cacheSlot = mPosCache[0];
        cacheSlot = (t3Vector*)new ("4x4PosCache", 0, 0) sBzPts4_2B78[count4x4];
    }
    {
        t3Vector*& cacheSlot = mPosCache[1];
        cacheSlot = (t3Vector*)new ("6x6PosCache", 0, 0) sBzPts6_2B78[count6x6];
    }
    {
        t3Vector*& cacheSlot = mPosCache[2];
        cacheSlot = (t3Vector*)new ("8x8PosCache", 0, 0) sBzPts8_2B78[count8x8];
    }
    {
        t2Vector*& cacheSlot = mUVCache[0];
        cacheSlot = (t2Vector*)new ("4x4UVCache", 0, 0) sBzUV4_2B78[count4x4];
    }
    {
        t2Vector*& cacheSlot = mUVCache[1];
        cacheSlot = (t2Vector*)new ("6x6UVCache", 0, 0) sBzUV6_2B78[count6x6];
    }
    {
        t2Vector*& cacheSlot = mUVCache[2];
        cacheSlot = (t2Vector*)new ("8x8UVCache", 0, 0) sBzUV8_2B78[count8x8];
    }
    {
        t2Vector*& cacheSlot = mLMUVCache[0];
        cacheSlot = (t2Vector*)new ("4x4LMUVCache", 0, 0) sBzUV4_2B78[count4x4];
    }
    {
        t2Vector*& cacheSlot = mLMUVCache[1];
        cacheSlot = (t2Vector*)new ("6x6LMUVCache", 0, 0) sBzUV6_2B78[count6x6];
    }
    {
        t2Vector*& cacheSlot = mLMUVCache[2];
        cacheSlot = (t2Vector*)new ("8x8LMUVCache", 0, 0) sBzUV8_2B78[count8x8];
    }

    for (i = 0; i < 4; i++) {
        t4Vector basisRow;
        curveT = i * (1.0f / 3.0f);
        basisRow.x = curveT * curveT * curveT;
        basisRow.y = curveT * curveT;
        basisRow.z = curveT;
        basisRow.w = 1.0f;
        m4x4Basis[i] = basisRow;
    }
    for (i = 0; i < 6; i++) {
        t4Vector basisRow;
        curveT = i * 0.2f;
        basisRow.x = curveT * curveT * curveT;
        basisRow.y = curveT * curveT;
        basisRow.z = curveT;
        basisRow.w = 1.0f;
        m6x6Basis[i] = basisRow;
    }
    for (i = 0; i < 8; i++) {
        t4Vector basisRow;
        curveT = i * (1.0f / 7.0f);
        basisRow.x = curveT * curveT * curveT;
        basisRow.y = curveT * curveT;
        basisRow.z = curveT;
        basisRow.w = 1.0f;
        m8x8Basis[i] = basisRow;
    }
    mBasis[0] = m4x4Basis;
    mBasis[1] = m6x6Basis;
    mBasis[2] = m8x8Basis;
    mPatchOrder[0] = 4;
    mPatchOrder[1] = 6;
    mPatchOrder[2] = 8;
    mNrmCacheSize[0] = nn4;
    mNrmCacheSize[1] = nn6;
    mNrmCacheSize[2] = nn8;

    for (k = 0; k < 3; k++) {
        int j;
        for (j = 0; j < mCacheSize[k]; j++)
            mCacheRecord[k][j].mNrmSlot = -1;
    }

    if (nn4 > 0)
        {
        t3Vector*& cacheSlot = mNrmCache[0];
        cacheSlot = (t3Vector*)new ("4x4NrmCache", 0, 0) sBzPts4_2B78[nn4];
    }
    if (nn6 > 0)
        {
        t3Vector*& cacheSlot = mNrmCache[1];
        cacheSlot = (t3Vector*)new ("6x6NrmCache", 0, 0) sBzPts6_2B78[nn6];
    }
    if (nn8 > 0)
        {
        t3Vector*& cacheSlot = mNrmCache[2];
        cacheSlot = (t3Vector*)new ("8x8NrmCache", 0, 0) sBzPts8_2B78[nn8];
    }
    if (nn4 > 0)
        mFreeNrmListBuffer[0] = new ("4x4FreeNrmList", 0, 0) int[nn4];
    if (nn6 > 0)
        mFreeNrmListBuffer[1] = new ("6x6FreeNrmList", 0, 0) int[nn6];
    if (nn8 > 0)
        mFreeNrmListBuffer[2] = new ("8x8FreeNrmList", 0, 0) int[nn8];
    mFreeNrmList[0] = mFreeNrmListBuffer[0];
    mFreeNrmList[1] = mFreeNrmListBuffer[1];
    mFreeNrmList[2] = mFreeNrmListBuffer[2];
    mFreeNrmListSP[0] = 0;
    mFreeNrmListSP[1] = 0;
    mFreeNrmListSP[2] = 0;
    for (i = 0; i < nn4; i++)
        mFreeNrmList[0][mFreeNrmListSP[0]++] = i;
    for (i = 0; i < nn6; i++)
        mFreeNrmList[1][mFreeNrmListSP[1]++] = i;
    for (i = 0; i < nn8; i++)
        mFreeNrmList[2][mFreeNrmListSP[2]++] = i;

    for (i = 0; i < 4; i++) {
        t4Vector basisRow;
        curveT = i * (1.0f / 3.0f);
        basisRow.x = curveT * (curveT * 3.0f);
        basisRow.y = curveT + curveT;
        basisRow.z = 1.0f;
        basisRow.w = 0.0f;
        m4x4DBasis[i] = basisRow;
    }
    for (i = 0; i < 6; i++) {
        t4Vector basisRow;
        curveT = i * 0.2f;
        basisRow.x = curveT * (curveT * 3.0f);
        basisRow.y = curveT + curveT;
        basisRow.z = 1.0f;
        basisRow.w = 0.0f;
        m6x6DBasis[i] = basisRow;
    }
    for (i = 0; i < 8; i++) {
        t4Vector basisRow;
        curveT = i * (1.0f / 7.0f);
        basisRow.x = curveT * (curveT * 3.0f);
        basisRow.y = curveT + curveT;
        basisRow.z = 1.0f;
        basisRow.w = 0.0f;
        m8x8DBasis[i] = basisRow;
    }
    mDBasis[0] = m4x4DBasis;
    mDBasis[1] = m6x6DBasis;
    mDBasis[2] = m8x8DBasis;
}
#endif

//100%
INCLUDE_ASM("render/beziercache", freeCaches__12cBezierCache);
#ifdef SKIP_ASM
// Frees one patch size's three tables (each only when allocated), then clears the three pointers.
#define BZ_FREE_TABLES(t4, t6, t8) \
    if (t4) cMemMan_free(t4); \
    if (t6) cMemMan_free(t6); \
    if (t8) cMemMan_free(t8); \
    t4 = 0; \
    t6 = 0; \
    t8 = 0

/**
 * Frees every buffer of the Bezier patch cache and clears the pointers.
 *
 * Covers the seven three-pointer sets that cBezierCache::allocateCaches allocates: the records (+0xC), free lists (+0x24), position
 * grids (+0x48), UV grids (+0x54), lightmap UV grids (+0x60), normal grids (+0x1B4) and normal free lists (+0x1C0);
 * each non-null pointer goes to cMemMan_free and is then set to 0. No caller in retail references it.
 */
void cBezierCache::freeCaches()
{
    BZ_FREE_TABLES(m4x4CacheRecord, m6x6CacheRecord, m8x8CacheRecord);
    BZ_FREE_TABLES(mFreeListBuffer[0], mFreeListBuffer[1], mFreeListBuffer[2]);
    BZ_FREE_TABLES(mPosCache[0], mPosCache[1], mPosCache[2]);
    BZ_FREE_TABLES(mUVCache[0], mUVCache[1], mUVCache[2]);
    BZ_FREE_TABLES(mLMUVCache[0], mLMUVCache[1], mLMUVCache[2]);
    BZ_FREE_TABLES(mNrmCache[0], mNrmCache[1], mNrmCache[2]);
    BZ_FREE_TABLES(mFreeNrmListBuffer[0], mFreeNrmListBuffer[1], mFreeNrmListBuffer[2]);
}
#endif

//100%
INCLUDE_ASM("render/beziercache", clearRecords__12cBezierCache);
#ifdef SKIP_ASM
/**
 * Empties the Bezier patch cache: zero-fills the records and refills both free lists with every index.
 *
 * Zero-fills the 4x4, 6x6 and 8x8 record arrays (+0xC, 12 bytes each, counts from +0x0), resets the free-list tops
 * (+0x3C) and pushes every record index again, marks every record's normal entry -1 and clears its other two words,
 * then does the same for the normal free lists (+0x1CC, tops +0x1D8, counts +0x1A8). cPS2BezierMan::Reset calls it on
 * mPatchCache.
 */
void cBezierCache::clearRecords()
{
    int count4x4 = mCacheSize[0];
    int count6x6 = mCacheSize[1];
    int count8x8 = mCacheSize[2];
    int size = sizeof(sBezierCacheRecord);
    MEM_fill(m4x4CacheRecord, 0, count4x4 * size);
    MEM_fill(m6x6CacheRecord, 0, count6x6 * size);
    MEM_fill(m8x8CacheRecord, 0, count8x8 * size);
    mFreeListSP[0] = 0;
    mFreeListSP[1] = 0;
    mFreeListSP[2] = 0;
    int i;
    for (i = 0; i < count4x4; i++) {
        mFreeList[0][mFreeListSP[0]++] = i;
    }
    for (i = 0; i < count6x6; i++) {
        mFreeList[1][mFreeListSP[1]++] = i;
    }
    for (i = 0; i < count8x8; i++) {
        mFreeList[2][mFreeListSP[2]++] = i;
    }
    int nrmCount4x4 = mNrmCacheSize[0];
    int nrmCount6x6 = mNrmCacheSize[1];
    int nrmCount8x8 = mNrmCacheSize[2];
    int k;
    for (k = 0; k < 3; k++) {
        int j;
        for (j = 0; j < mCacheSize[k]; j++) {
            mCacheRecord[k][j].mNrmSlot = -1;
            mCacheRecord[k][j].mFlags = 0;
            mCacheRecord[k][j].mPatch = 0;
        }
    }
    mFreeNrmListSP[0] = 0;
    mFreeNrmListSP[1] = 0;
    mFreeNrmListSP[2] = 0;
    for (i = 0; i < nrmCount4x4; i++) {
        mFreeNrmList[0][mFreeNrmListSP[0]++] = i;
    }
    for (i = 0; i < nrmCount6x6; i++) {
        mFreeNrmList[1][mFreeNrmListSP[1]++] = i;
    }
    for (i = 0; i < nrmCount8x8; i++) {
        mFreeNrmList[2][mFreeNrmListSP[2]++] = i;
    }
}
#endif

//100%
INCLUDE_ASM("render/beziercache", blendTransformPointXYZ);
#ifdef SKIP_ASM
static inline float ptBlend_3C28(t3Vector* p, t4Matrix* mt, float* w, int j)
{
    float x = p->x;
    float y = p->y;
    float z = p->z;
    return (((float (*)[4])&mt[0].row[0])[0][j] * x + ((float (*)[4])&mt[0].row[0])[1][j] * y + ((float (*)[4])&mt[0].row[0])[2][j] * z + ((float (*)[4])&mt[0].row[0])[3][j]) * w[0]
         + (((float (*)[4])&mt[1].row[0])[0][j] * x + ((float (*)[4])&mt[1].row[0])[1][j] * y + ((float (*)[4])&mt[1].row[0])[2][j] * z + ((float (*)[4])&mt[1].row[0])[3][j]) * w[1]
         + (((float (*)[4])&mt[2].row[0])[0][j] * x + ((float (*)[4])&mt[2].row[0])[1][j] * y + ((float (*)[4])&mt[2].row[0])[2][j] * z + ((float (*)[4])&mt[2].row[0])[3][j]) * w[2]
         + (((float (*)[4])&mt[3].row[0])[0][j] * x + ((float (*)[4])&mt[3].row[0])[1][j] * y + ((float (*)[4])&mt[3].row[0])[2][j] * z + ((float (*)[4])&mt[3].row[0])[3][j]);
}

/**
 * Transforms the 3D point @p points by four matrices and blends the results with weights into @p out (x, y, z).
 *
 * Each output component j is sum over k of (row 0 * x + row 1 * y + row 2 * z + row 3)[j] of matrix k, with matrices 0
 * to 2 weighted by w[0] to w[2] and matrix 3 added unweighted (likely bug, or the caller is meant to fold w[3] in; the
 * four-weight version blendTransformPointXYZW weights all four). @p self is not used. No caller in retail references it.
 *
 * @param points  the point (x, y, z)
 * @param mt  four consecutive 4x4 matrices (rows 0-2 scale x, y, z; row 3 is the translation)
 * @param w  the blend weights (only w[0] to w[2] are read)
 * @param out  receives x, y, z
 */
extern "C" void blendTransformPointXYZ(void* self, t3Vector* points, t4Matrix* mt, float* w, float* out)
{
    out[0] = ptBlend_3C28(points, mt, w, 0);
    out[1] = ptBlend_3C28(points, mt, w, 1);
    out[2] = ptBlend_3C28(points, mt, w, 2);
}
#endif
//100%
INCLUDE_ASM("render/beziercache", blendTransformPointXYZW);
#ifdef SKIP_ASM
struct sPtVec4_3EA8 {
    float x, y, z, w;
};

// One bone matrix: 4 rows of 4 floats; column j of each row is used for output component j.
struct sPtMtx_3EA8 {
    float m[4][4];
};

static inline float ptBlend4_3EA8(sPtVec4_3EA8* p, sPtMtx_3EA8* mt, float* w, int j)
{
    float x = p->x;
    float y = p->y;
    float z = p->z;
    float h = p->w;
    return (mt[0].m[0][j] * x + mt[0].m[1][j] * y + mt[0].m[2][j] * z + mt[0].m[3][j] * h) * w[0]
         + (mt[1].m[0][j] * x + mt[1].m[1][j] * y + mt[1].m[2][j] * z + mt[1].m[3][j] * h) * w[1]
         + (mt[2].m[0][j] * x + mt[2].m[1][j] * y + mt[2].m[2][j] * z + mt[2].m[3][j] * h) * w[2]
         + (mt[3].m[0][j] * x + mt[3].m[1][j] * y + mt[3].m[2][j] * z + mt[3].m[3][j] * h) * w[3];
}

/**
 * Transforms the homogeneous point @p points by four matrices and blends the results by four weights into @p out.
 *
 * Each output component j is sum over k of w[k] * (row 0 * x + row 1 * y + row 2 * z + row 3 * w)[j] of matrix k; only
 * x, y and z are written. @p self is not used. No caller in retail references it.
 *
 * @param points  the point (x, y, z, w)
 * @param mt  four consecutive 4x4 matrices
 * @param w  the four blend weights
 * @param out  receives x, y, z
 */
extern "C" void blendTransformPointXYZW(void* self, sPtVec4_3EA8* points, sPtMtx_3EA8* mt, float* w, float* out)
{
    out[0] = ptBlend4_3EA8(points, mt, w, 0);
    out[1] = ptBlend4_3EA8(points, mt, w, 1);
    out[2] = ptBlend4_3EA8(points, mt, w, 2);
}
#endif

//100%
INCLUDE_ASM("render/beziercache", evalPatchPositions__12cBezierCacheP12tPatchRecordP8t3Vectori);
#ifdef SKIP_ASM
/**
 * Evaluates a cubic Bezier patch on an order x order grid into a position cache entry (VU0 macro code).
 *
 * Loads the patch's 16 coefficient vectors (four 4x4 power-basis blocks, from +0x40 of @p mat) into VU0, and for each
 * row i and column j of the grid (order mPatchOrder[@p idx], basis rows (t^3, t^2, t, 1) from mBasis[@p idx]) combines
 * them with basis[i] and basis[j]; writes x, y, z of each point (12 bytes) to @p out in row order. cachePatch calls it.
 *
 * @param mat  the patch record (tPatchRecord): coefficients m_fBm0..m_fBm3 (+0x40)
 * @param out  the order x order position grid to fill
 * @param idx  the patch order: 0 = 4x4, 1 = 6x6, 2 = 8x8
 */
// PORT: PS2-only VU0 inline asm (tensor-product patch evaluation: out[i][j] =
// sum over basis[i] (x) basis[j] of the 4x4 control block at mat->m_fBm0).
void cBezierCache::evalPatchPositions(tPatchRecord* mat, t3Vector* out, int idx)
{
    int n = mPatchOrder[idx];
    t4vect* basis = mBasis[idx];
    int i;
    int j;
#if EE_INLINE_ASM
    __asm__ __volatile__(
        "lqc2      $vf1, 0x0(%0)\n"
        "lqc2      $vf2, 0x10(%0)\n"
        "lqc2      $vf3, 0x20(%0)\n"
        "lqc2      $vf4, 0x30(%0)\n"
        "lqc2      $vf5, 0x40(%0)\n"
        "lqc2      $vf6, 0x50(%0)\n"
        "lqc2      $vf7, 0x60(%0)\n"
        "lqc2      $vf8, 0x70(%0)\n"
        "lqc2      $vf9, 0x80(%0)\n"
        "lqc2      $vf10, 0x90(%0)\n"
        "lqc2      $vf11, 0xA0(%0)\n"
        "lqc2      $vf12, 0xB0(%0)\n"
        "lqc2      $vf13, 0xC0(%0)\n"
        "lqc2      $vf14, 0xD0(%0)\n"
        "lqc2      $vf15, 0xE0(%0)\n"
        "lqc2      $vf16, 0xF0(%0)\n"
        :
        : "r"(mat->m_fBm0));
#else
    // The host reads the coefficient matrices in the loop below.
#endif /* EE_INLINE_ASM */
    for (i = 0; i < n; i++) {
#if EE_INLINE_ASM
        __asm__ __volatile__(
            "lqc2      $vf17, 0x0(%0)\n"
            "vmulax.xyzw ACC, $vf1, $vf17x\n"
            "vmadday.xyzw ACC, $vf2, $vf17y\n"
            "vmaddaz.xyzw ACC, $vf3, $vf17z\n"
            "vmaddw.xyzw $vf18, $vf4, $vf17w\n"
            "vmulax.xyzw ACC, $vf5, $vf17x\n"
            "vmadday.xyzw ACC, $vf6, $vf17y\n"
            "vmaddaz.xyzw ACC, $vf7, $vf17z\n"
            "vmaddw.xyzw $vf19, $vf8, $vf17w\n"
            "vmulax.xyzw ACC, $vf9, $vf17x\n"
            "vmadday.xyzw ACC, $vf10, $vf17y\n"
            "vmaddaz.xyzw ACC, $vf11, $vf17z\n"
            "vmaddw.xyzw $vf20, $vf12, $vf17w\n"
            "vmulax.xyzw ACC, $vf13, $vf17x\n"
            "vmadday.xyzw ACC, $vf14, $vf17y\n"
            "vmaddaz.xyzw ACC, $vf15, $vf17z\n"
            "vmaddw.xyzw $vf21, $vf16, $vf17w\n"
            :
            : "r"(&basis[i]));
#else
        // the patch's four coefficient matrices, each combined by basis[i]
        t4Matrix curve;
        curve.row[0] = (*(const t4Matrix*)&mat->m_fBm0[0][0]) * basis[i];
        curve.row[1] = (*(const t4Matrix*)&mat->m_fBm1[0][0]) * basis[i];
        curve.row[2] = (*(const t4Matrix*)&mat->m_fBm2[0][0]) * basis[i];
        curve.row[3] = (*(const t4Matrix*)&mat->m_fBm3[0][0]) * basis[i];
#endif /* EE_INLINE_ASM */
        for (j = 0; j < n; j++) {
            t4Vector point;
#if EE_INLINE_ASM
            __asm__(
                "lqc2      $vf22, 0x0(%1)\n"
                "vmulax.xyzw ACC, $vf18, $vf22x\n"
                "vmadday.xyzw ACC, $vf19, $vf22y\n"
                "vmaddaz.xyzw ACC, $vf20, $vf22z\n"
                "vmaddw.xyzw $vf23, $vf21, $vf22w\n"
                "sqc2      $vf23, %0\n"
                : "=m"(point)
                : "r"(&basis[j]));
#else
            point = curve * basis[j];
#endif /* EE_INLINE_ASM */
            *out++ = *(t3Vector*)&point;
        }
    }
}
#endif

//100%
INCLUDE_ASM("render/beziercache", fillPatchUVs__12cBezierCacheP12tPatchRecordP8t2Vectori);
#ifdef SKIP_ASM
struct sV2_4298 {
    float x, y;
    sV2_4298() {}
    sV2_4298(float ax, float ay) : x(ax), y(ay) {}
    sV2_4298& operator+=(const sV2_4298& b) { x += b.x; y += b.y; return *this; }
};

static inline sV2_4298 operator-(const sV2_4298& a, const sV2_4298& b)
{
    return sV2_4298(a.x - b.x, a.y - b.y);
}

static inline sV2_4298 operator*(const sV2_4298& a, float k)
{
    return sV2_4298(a.x * k, a.y * k);
}

/**
 * Fills a patch's texture-UV grid by bilinear interpolation between its four corner UVs.
 *
 * The corners come from @p src's m_fUV0: [0][0..1] and [0][2..3] (first row's ends), [1][0..1] and [1][2..3] (last
 * row's ends). With order n from mPatchOrder[@p idx], each of the n rows steps its two ends by 1 / (n - 1) of the way
 * to the last row and writes n evenly spaced uv pairs from one end to the other. cachePatch calls it.
 *
 * @param src  the patch record (tPatchRecord)
 * @param uvs  the n x n uv grid to fill
 * @param idx  the patch order: 0 = 4x4, 1 = 6x6, 2 = 8x8
 */
void cBezierCache::fillPatchUVs(tPatchRecord* src, t2Vector* uvs, int idx)
{
    sV2_4298* out = (sV2_4298*)uvs;
    int n = mPatchOrder[idx];
    sV2_4298 leftEdge = *(sV2_4298*)&src->m_fUV0[0][0];
    sV2_4298 rightEdge = *(sV2_4298*)&src->m_fUV0[0][2];
    sV2_4298 bottomLeft = *(sV2_4298*)&src->m_fUV0[1][0];
    sV2_4298 bottomRight = *(sV2_4298*)&src->m_fUV0[1][2];
    float step = 1.0f / (float)(n - 1);
    sV2_4298 dl = (bottomLeft - leftEdge) * step;
    sV2_4298 dr = (bottomRight - rightEdge) * step;
    int i;
    for (i = 0; i < n; i++) {
        sV2_4298 point = leftEdge;
        sV2_4298 colStep = (rightEdge - leftEdge) * step;
        int j;
        for (j = 0; j < n; j++) {
            *out = point;
            out++;
            point += colStep;
        }
        leftEdge += dl;
        rightEdge += dr;
    }
}
#endif

//100%
INCLUDE_ASM("render/beziercache", fillPatchLightmapUVs__12cBezierCacheP12tPatchRecordP8t2Vectori);
#ifdef SKIP_ASM
struct sPtVec2 {
    float x, y;
};

struct sPtRect {
    char pad_0x0[0x10];
    sPtVec2 origin;
    sPtVec2 size;
};

/**
 * Fills a patch's lightmap-UV grid: an even n x n grid over the patch's lightmap rectangle (m_fMapScale).
 *
 * With order n from mPatchOrder[@p idx], the step is the rectangle's size (+0x18) / (n - 1); for each column x from the
 * origin (+0x10) it writes n points stepping y. cachePatch calls it for the lightmap UV cache.
 *
 * @param patch  the patch record: lightmap origin at +0x10, size at +0x18 (read as two uv pairs through sPtRect)
 * @param uvs  the n x n uv grid to fill
 * @param idx  the patch order: 0 = 4x4, 1 = 6x6, 2 = 8x8
 */
void cBezierCache::fillPatchLightmapUVs(tPatchRecord* patch, t2Vector* uvs, int idx)
{
    int i, j;
    sPtRect* rect = (sPtRect*)patch;
    sPtVec2* out = (sPtVec2*)uvs;
    int n = mPatchOrder[idx];
    sPtVec2 pos = rect->origin;
    sPtVec2 step = rect->size;
    float inv = 1.0f / (float)(n - 1);
    step.x *= inv;
    step.y *= inv;
    for (i = 0; i < n; i++) {
        sPtVec2 cur = pos;
        for (j = 0; j < n; j++) {
            *out++ = cur;
            cur.y += step.y;
        }
        pos.x += step.x;
    }
}
#endif

//100%
INCLUDE_ASM("render/beziercache", computePatchNormals__12cBezierCacheP12tPatchRecordP8t3Vectori);
#ifdef SKIP_ASM
struct sPatchOut4518 {
    float x, y, z;
    sPatchOut4518() {}
    sPatchOut4518(float ax, float ay, float az) : x(ax), y(ay), z(az) {}
    sPatchOut4518(const sPatchOut4518& o) : x(o.x), y(o.y), z(o.z) {}
};

static inline sPatchOut4518 Cross4518(const sPatchOut4518& a, const sPatchOut4518& b)
{
    return sPatchOut4518(a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x);
}

static inline sPatchOut4518 Normalize4518(const sPatchOut4518& v)
{
    float d2 = v.x * v.x + v.y * v.y + v.z * v.z;
    float d;
    d = SqrtF(d2);
    if (d != 0.0f) {
        float k = 1.0f / d;
        return sPatchOut4518(v.x * k, v.y * k, v.z * k);
    }
    return v;
}


/**
 * Computes a patch's n x n grid of unit normals (VU0 macro code).
 *
 * Loads the 16 coefficient vectors of @p mat (m_fBm0 .. m_fBm3). A first pass evaluates the patch with the
 * derivative basis (3t^2, 2t, 1, 0; mDBasis[@p idx]) in one direction and the basis (mBasis[@p idx]) in the other,
 * storing that tangent in @p normals; a second pass evaluates the other tangent and replaces each entry with the
 * normalised cross product of the two (left unnormalised when its length is 0). cachePatch calls it for patches that
 * need normals.
 *
 * @param mat  the patch record: its coefficient rows m_fBm0 .. m_fBm3
 * @param normals  the n x n normal grid to fill
 * @param idx  the patch order: 0 = 4x4, 1 = 6x6, 2 = 8x8
 */
// PORT: PS2-only VU0 inline asm (tensor-product patch evaluation, then normals
// as the normalised cross product of the two partial derivatives).
void cBezierCache::computePatchNormals(tPatchRecord* mat, t3Vector* normals, int idx)
{
    sPatchOut4518* out = (sPatchOut4518*)normals;
    int n = mPatchOrder[idx];
    t4vect* basis = mBasis[idx];
    t4vect* dbasis = mDBasis[idx];
    sPatchOut4518* cursor = out;
    int i;
#if EE_INLINE_ASM
    __asm__ __volatile__(
        "lqc2      $vf1, 0x0(%0)\n"
        "lqc2      $vf2, 0x10(%0)\n"
        "lqc2      $vf3, 0x20(%0)\n"
        "lqc2      $vf4, 0x30(%0)\n"
        "lqc2      $vf5, 0x40(%0)\n"
        "lqc2      $vf6, 0x50(%0)\n"
        "lqc2      $vf7, 0x60(%0)\n"
        "lqc2      $vf8, 0x70(%0)\n"
        "lqc2      $vf9, 0x80(%0)\n"
        "lqc2      $vf10, 0x90(%0)\n"
        "lqc2      $vf11, 0xA0(%0)\n"
        "lqc2      $vf12, 0xB0(%0)\n"
        "lqc2      $vf13, 0xC0(%0)\n"
        "lqc2      $vf14, 0xD0(%0)\n"
        "lqc2      $vf15, 0xE0(%0)\n"
        "lqc2      $vf16, 0xF0(%0)\n"
        :
        : "r"(mat->m_fBm0));
#else
    // The host reads the coefficient matrices in the loop below.
#endif /* EE_INLINE_ASM */
    for (i = 0; i < n; i++) {
#if EE_INLINE_ASM
        __asm__ __volatile__(
            "lqc2      $vf17, 0x0(%0)\n"
            "vmulax.xyzw ACC, $vf1, $vf17x\n"
            "vmadday.xyzw ACC, $vf2, $vf17y\n"
            "vmaddaz.xyzw ACC, $vf3, $vf17z\n"
            "vmaddw.xyzw $vf18, $vf4, $vf17w\n"
            "vmulax.xyzw ACC, $vf5, $vf17x\n"
            "vmadday.xyzw ACC, $vf6, $vf17y\n"
            "vmaddaz.xyzw ACC, $vf7, $vf17z\n"
            "vmaddw.xyzw $vf19, $vf8, $vf17w\n"
            "vmulax.xyzw ACC, $vf9, $vf17x\n"
            "vmadday.xyzw ACC, $vf10, $vf17y\n"
            "vmaddaz.xyzw ACC, $vf11, $vf17z\n"
            "vmaddw.xyzw $vf20, $vf12, $vf17w\n"
            "vmulax.xyzw ACC, $vf13, $vf17x\n"
            "vmadday.xyzw ACC, $vf14, $vf17y\n"
            "vmaddaz.xyzw ACC, $vf15, $vf17z\n"
            "vmaddw.xyzw $vf21, $vf16, $vf17w\n"
            :
            : "r"(&dbasis[i]));
#else
        // the patch's four coefficient matrices, each combined by dbasis[i]
        t4Matrix curve;
        curve.row[0] = (*(const t4Matrix*)&mat->m_fBm0[0][0]) * dbasis[i];
        curve.row[1] = (*(const t4Matrix*)&mat->m_fBm1[0][0]) * dbasis[i];
        curve.row[2] = (*(const t4Matrix*)&mat->m_fBm2[0][0]) * dbasis[i];
        curve.row[3] = (*(const t4Matrix*)&mat->m_fBm3[0][0]) * dbasis[i];
#endif /* EE_INLINE_ASM */
        for (int j = 0; j < n; j++) {
            t4Vector point;
#if EE_INLINE_ASM
            __asm__(
                "lqc2      $vf22, 0x0(%1)\n"
                "vmulax.xyzw ACC, $vf18, $vf22x\n"
                "vmadday.xyzw ACC, $vf19, $vf22y\n"
                "vmaddaz.xyzw ACC, $vf20, $vf22z\n"
                "vmaddw.xyzw $vf23, $vf21, $vf22w\n"
                "sqc2      $vf23, %0\n"
                : "=m"(point)
                : "r"(&basis[j]));
#else
            point = curve * basis[j];
#endif /* EE_INLINE_ASM */
            *cursor++ = *(sPatchOut4518*)&point;
        }
    }
    cursor = out;
    for (i = 0; i < n; i++) {
#if EE_INLINE_ASM
        __asm__ __volatile__(
            "lqc2      $vf17, 0x0(%0)\n"
            "vmulax.xyzw ACC, $vf1, $vf17x\n"
            "vmadday.xyzw ACC, $vf2, $vf17y\n"
            "vmaddaz.xyzw ACC, $vf3, $vf17z\n"
            "vmaddw.xyzw $vf18, $vf4, $vf17w\n"
            "vmulax.xyzw ACC, $vf5, $vf17x\n"
            "vmadday.xyzw ACC, $vf6, $vf17y\n"
            "vmaddaz.xyzw ACC, $vf7, $vf17z\n"
            "vmaddw.xyzw $vf19, $vf8, $vf17w\n"
            "vmulax.xyzw ACC, $vf9, $vf17x\n"
            "vmadday.xyzw ACC, $vf10, $vf17y\n"
            "vmaddaz.xyzw ACC, $vf11, $vf17z\n"
            "vmaddw.xyzw $vf20, $vf12, $vf17w\n"
            "vmulax.xyzw ACC, $vf13, $vf17x\n"
            "vmadday.xyzw ACC, $vf14, $vf17y\n"
            "vmaddaz.xyzw ACC, $vf15, $vf17z\n"
            "vmaddw.xyzw $vf21, $vf16, $vf17w\n"
            :
            : "r"(&basis[i]));
#else
        // the patch's four coefficient matrices, each combined by basis[i]
        t4Matrix curve;
        curve.row[0] = (*(const t4Matrix*)&mat->m_fBm0[0][0]) * basis[i];
        curve.row[1] = (*(const t4Matrix*)&mat->m_fBm1[0][0]) * basis[i];
        curve.row[2] = (*(const t4Matrix*)&mat->m_fBm2[0][0]) * basis[i];
        curve.row[3] = (*(const t4Matrix*)&mat->m_fBm3[0][0]) * basis[i];
#endif /* EE_INLINE_ASM */
        for (int j = 0; j < n; j++) {
            t4Vector point;
#if EE_INLINE_ASM
            __asm__(
                "lqc2      $vf22, 0x0(%1)\n"
                "vmulax.xyzw ACC, $vf18, $vf22x\n"
                "vmadday.xyzw ACC, $vf19, $vf22y\n"
                "vmaddaz.xyzw ACC, $vf20, $vf22z\n"
                "vmaddw.xyzw $vf23, $vf21, $vf22w\n"
                "sqc2      $vf23, %0\n"
                : "=m"(point)
                : "r"(&dbasis[j]));
#else
            point = curve * dbasis[j];
#endif /* EE_INLINE_ASM */
            sPatchOut4518 normal = Normalize4518(Cross4518(*(sPatchOut4518*)&point, *cursor));
            *cursor++ = normal;
        }
    }
}
#endif

//100%
INCLUDE_ASM("render/beziercache", cachePatch__12cBezierCacheP12tPatchRecordiii);
#ifdef SKIP_ASM
// Pops a record index from the free list of patch order @p idx; -1 when the list is empty.
static inline int PopSlot_47A0(cBezierCache* cache, int idx)
{
    int r;
    if (cache->mFreeListSP[idx] > 0) {
        r = cache->mFreeList[idx][--cache->mFreeListSP[idx]];
    } else {
        r = -1;
    }
    return r;
}

// The grids of record @p slot in the caches of patch order @p idx: n x n entries per record (n = 4, 6, 8).
static inline t3Vector* PosOf_47A0(cBezierCache* cache, int idx, int slot)
{
    switch (idx) {
    case 0:
        return cache->mPosCache[0] + slot * 16;
    case 1:
        return cache->mPosCache[1] + slot * 36;
    case 2:
        return cache->mPosCache[2] + slot * 64;
    }
    return 0;
}

static inline t2Vector* UVOf_47A0(cBezierCache* cache, int idx, int slot)
{
    switch (idx) {
    case 0:
        return cache->mUVCache[0] + slot * 16;
    case 1:
        return cache->mUVCache[1] + slot * 36;
    case 2:
        return cache->mUVCache[2] + slot * 64;
    }
    return 0;
}

static inline t2Vector* ColOf_47A0(cBezierCache* cache, int idx, int slot)
{
    switch (idx) {
    case 0:
        return cache->mLMUVCache[0] + slot * 16;
    case 1:
        return cache->mLMUVCache[1] + slot * 36;
    case 2:
        return cache->mLMUVCache[2] + slot * 64;
    }
    return 0;
}

static inline t3Vector* NrmOf_47A0(cBezierCache* cache, int idx, int slot)
{
    switch (idx) {
    case 0:
        return cache->mNrmCache[0] + slot * 16;
    case 1:
        return cache->mNrmCache[1] + slot * 36;
    case 2:
        return cache->mNrmCache[2] + slot * 64;
    }
    return 0;
}

/**
 * Caches a patch in the Bezier patch cache: takes a free record and fills its position, UV, lightmap UV and
 * (optionally) normal grids.
 *
 * Pops a record index from the free list of order @p idx (-1 when empty), evaluates the positions
 * (evalPatchPositions), UVs (fillPatchUVs) and lightmap UVs (fillPatchLightmapUVs) into that entry of each cache,
 * stores @p mat in the record, the index in the patch's m_sCacheRecord[@p idx], and ORs 0xC | (1 << @p bit) into the
 * record's flags (marked in use for two ageing passes of ageRecords). With @p normals it also pops a normal-grid
 * index, fills it with computePatchNormals and stores it in the record. Likely bug: there is no check for an empty free
 * list (the preview asserts mFreeListSP[Size] > 0), so a full cache writes entry -1. cPS2BezierMan::DrawPatches
 * calls it for each queued patch without a cached slot.
 *
 * @param mat  the patch record (tPatchRecord)
 * @param idx  the patch order: 0 = 4x4, 1 = 6x6, 2 = 8x8
 * @param bit  the view index; sets that bit in the record's flags
 * @param normals  nonzero to also cache normals
 * @return the record index (-1 when the cache was full)
 */
int cBezierCache::cachePatch(tPatchRecord* mat, int idx, int bit, int normals)
{
    int slot = PopSlot_47A0(this, idx);
    t3Vector* pos = PosOf_47A0(this, idx, slot);
    t2Vector* uv = UVOf_47A0(this, idx, slot);
    t2Vector* col = ColOf_47A0(this, idx, slot);
    evalPatchPositions(mat, pos, idx);
    fillPatchUVs(mat, uv, idx);
    fillPatchLightmapUVs(mat, col, idx);
    sBezierCacheRecord* entry = &mCacheRecord[idx][slot];
    entry->mPatch = mat;
    mat->m_sCacheRecord[idx] = slot;
    entry->mFlags |= 0xC | (1 << bit);
    if (normals) {
        int nslot = mFreeNrmList[idx][--mFreeNrmListSP[idx]];
        t3Vector* nrm = NrmOf_47A0(this, idx, nslot);
        computePatchNormals(mat, nrm, idx);
        entry->mNrmSlot = nslot;
    }
    return slot;
}
#endif

//100%
INCLUDE_ASM("render/beziercache", markPatchesUsed__12cBezierCacheiP17tBezierPatchEntryii);
#ifdef SKIP_ASM
/**
 * Marks the cached records of a list of queued patches as used in this frame and view.
 *
 * For each of the @p count entries of @p items whose cache record (mCacheRecord) is not negative, ORs 0xC | (1 <<
 * @p bit) into that record's mFlags in mCacheRecord[@p idx]. cPS2BezierMan::DrawPatches calls it for the 4x4, 6x6 and
 * 8x8 lists; markMixedPatchesUsed is the same for the mixed-edge list.
 *
 * @param count  number of queued patches
 * @param items  the queued patches
 * @param idx  the patch order: 0 = 4x4, 1 = 6x6, 2 = 8x8
 * @param bit  the view index
 */
void cBezierCache::markPatchesUsed(int count, tBezierPatchEntry* items, int idx, int bit)
{
    int mask = (1 << bit) | 0xC;
    for (int i = 0; i < count; i++) {
        short listIndex = items[i].mCacheRecord;
        if (listIndex >= 0) {
            sBezierCacheRecord* entry = mCacheRecord[idx] + listIndex;
            entry->mFlags |= mask;
        }
    }
}
#endif

//100%
INCLUDE_ASM("render/beziercache", markMixedPatchesUsed__12cBezierCacheiP22tBezierMixedPatchEntryii);
#ifdef SKIP_ASM
/**
 * Marks the cached records of the mixed-edge patch list as used in this frame and view.
 *
 * The same loop as markPatchesUsed over the mixed-edge entries: for each one with a cache record (mCacheRecord) of 0
 * or more, ORs 0xC | (1 << @p bit) into that record's mFlags in mCacheRecord[@p idx]. cPS2BezierMan::DrawPatches calls
 * it with order 2 (8x8).
 *
 * @param count  number of mixed patches
 * @param items  the mixed patches
 * @param idx  the patch order (2 = 8x8)
 * @param bit  the view index
 */
void cBezierCache::markMixedPatchesUsed(int count, tBezierMixedPatchEntry* items, int idx, int bit)
{
    int mask = (1 << bit) | 0xC;
    for (int i = 0; i < count; i++) {
        short listIndex = items[i].mCacheRecord;
        if (listIndex >= 0) {
            sBezierCacheRecord* entry = mCacheRecord[idx] + listIndex;
            entry->mFlags |= mask;
        }
    }
}
#endif

//100%
INCLUDE_ASM("render/beziercache", ageRecords__12cBezierCache);
#ifdef SKIP_ASM
/**
 * Ages the Bezier patch cache records and frees those unused for two passes.
 *
 * For each order and record: a set bit 2 is cleared first, then bit 3 on the next pass; a record with other flags but
 * neither bit is freed: flags 0, the owning patch's m_sCacheRecord[order] set to -1, its normal-grid index (if
 * 0 or more) pushed back on the normal free list and set to -1, and the record index pushed on the free list. Records
 * with no flags are left alone. cPS2BezierMan::DrawPatches calls it once a frame (for view 0) after marking the used
 * ones.
 */
void cBezierCache::ageRecords()
{
    int i;
    for (i = 0; i < 3; i++) {
        int j;
        int n = mCacheSize[i];
        sBezierCacheRecord* list = mCacheRecord[i];
        for (j = 0; j < n; j++) {
            sBezierCacheRecord* entry = &list[j];
            int curFlags = entry->mFlags;
            if (curFlags & 4) {
                entry->mFlags = curFlags & ~4;
            } else if (curFlags & 8) {
                entry->mFlags = curFlags & ~8;
            } else if (curFlags != 0) {
                entry->mFlags = 0;
                entry->mPatch->m_sCacheRecord[i] = -1;
                if (entry->mNrmSlot >= 0) {
                    mFreeNrmList[i][mFreeNrmListSP[i]++] = entry->mNrmSlot;
                    entry->mNrmSlot = -1;
                }
                mFreeList[i][mFreeListSP[i]++] = j;
            }
        }
    }
}
#endif
