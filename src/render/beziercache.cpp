#include "common.h"
#include "eefpu.h"
#include "vu0.h"
#include "bx/memnew.h"
#include "bx/memory.h"
#include "mem/memfill.h"
#include "render/beziercache.h"
#include "render/ps2bezierman.h"
#include "world/patchrecord.h"

//100%
INCLUDE_ASM("render/beziercache", compareIntsAscending);
#ifdef SKIP_ASM
// A qsort comparator nothing uses.
extern "C" int compareIntsAscending(int* lhs, int* rhs)
{
    return *lhs - *rhs;
}
#endif

//100%
INCLUDE_ASM("render/beziercache", __12cBezierCache);
#ifdef SKIP_ASM
cBezierCache::cBezierCache()
{
    m4x4CacheRecord = 0;
    m6x6CacheRecord = 0;
    m8x8CacheRecord = 0;
}
#endif

//100%
INCLUDE_ASM("render/beziercache", allocateCaches__12cBezierCacheiiiiii);
#ifdef SKIP_ASM
inline void cBezierCache::fillFreeList(int size, int count)
{
    for (int i = 0; i < count; i++) mFreeList[size][mFreeListSP[size]++] = i;
}

inline void cBezierCache::fillFreeNrmList(int size, int count)
{
    for (int i = 0; i < count; i++) mFreeNrmList[size][mFreeNrmListSP[size]++] = i;
}

// A step of the basis tables, t from 0 to 1 across the patch, and of their derivatives.
static inline t4Vector basisRow(float t) { return t4Vector(t * t * t, t * t, t, 1.0f); }
static inline t4Vector derivativeRow(float t) { return t4Vector(t * (t * 3.0f), t + t, 1.0f, 0.0f); }

// A grid of points or UVs for each of count records.
#define NEW_GRIDS(cache, T, order, name, count) \
    { \
        T*& grids = cache; \
        grids = (T*)new (name, 0, 0) tPatchGrid<T, order>[count]; \
    }

void cBezierCache::allocateCaches(int count4x4, int count6x6, int count8x8, int nn4, int nn6, int nn8)
{
    float t;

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
    fillFreeList(0, count4x4);
    fillFreeList(1, count6x6);
    fillFreeList(2, count8x8);

    NEW_GRIDS(mPosCache[0], t3Vector, 4, "4x4PosCache", count4x4);
    NEW_GRIDS(mPosCache[1], t3Vector, 6, "6x6PosCache", count6x6);
    NEW_GRIDS(mPosCache[2], t3Vector, 8, "8x8PosCache", count8x8);
    NEW_GRIDS(mUVCache[0], t2Vector, 4, "4x4UVCache", count4x4);
    NEW_GRIDS(mUVCache[1], t2Vector, 6, "6x6UVCache", count6x6);
    NEW_GRIDS(mUVCache[2], t2Vector, 8, "8x8UVCache", count8x8);
    NEW_GRIDS(mLMUVCache[0], t2Vector, 4, "4x4LMUVCache", count4x4);
    NEW_GRIDS(mLMUVCache[1], t2Vector, 6, "6x6LMUVCache", count6x6);
    NEW_GRIDS(mLMUVCache[2], t2Vector, 8, "8x8LMUVCache", count8x8);

    for (int i = 0; i < 4; i++) {
        t = i * (1.0f / 3.0f);
        m4x4Basis[i] = basisRow(t);
    }
    for (int i = 0; i < 6; i++) {
        t = i * 0.2f;
        m6x6Basis[i] = basisRow(t);
    }
    for (int i = 0; i < 8; i++) {
        t = i * (1.0f / 7.0f);
        m8x8Basis[i] = basisRow(t);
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

    for (int size = 0; size < 3; size++) {
        for (int j = 0; j < mCacheSize[size]; j++) mCacheRecord[size][j].mNrmSlot = -1;
    }

    if (nn4 > 0) NEW_GRIDS(mNrmCache[0], t3Vector, 4, "4x4NrmCache", nn4);
    if (nn6 > 0) NEW_GRIDS(mNrmCache[1], t3Vector, 6, "6x6NrmCache", nn6);
    if (nn8 > 0) NEW_GRIDS(mNrmCache[2], t3Vector, 8, "8x8NrmCache", nn8);
    if (nn4 > 0) mFreeNrmListBuffer[0] = new ("4x4FreeNrmList", 0, 0) int[nn4];
    if (nn6 > 0) mFreeNrmListBuffer[1] = new ("6x6FreeNrmList", 0, 0) int[nn6];
    if (nn8 > 0) mFreeNrmListBuffer[2] = new ("8x8FreeNrmList", 0, 0) int[nn8];
    mFreeNrmList[0] = mFreeNrmListBuffer[0];
    mFreeNrmList[1] = mFreeNrmListBuffer[1];
    mFreeNrmList[2] = mFreeNrmListBuffer[2];
    mFreeNrmListSP[0] = 0;
    mFreeNrmListSP[1] = 0;
    mFreeNrmListSP[2] = 0;
    fillFreeNrmList(0, nn4);
    fillFreeNrmList(1, nn6);
    fillFreeNrmList(2, nn8);

    for (int i = 0; i < 4; i++) {
        t = i * (1.0f / 3.0f);
        m4x4DBasis[i] = derivativeRow(t);
    }
    for (int i = 0; i < 6; i++) {
        t = i * 0.2f;
        m6x6DBasis[i] = derivativeRow(t);
    }
    for (int i = 0; i < 8; i++) {
        t = i * (1.0f / 7.0f);
        m8x8DBasis[i] = derivativeRow(t);
    }
    mDBasis[0] = m4x4DBasis;
    mDBasis[1] = m6x6DBasis;
    mDBasis[2] = m8x8DBasis;
}
#endif

//100%
INCLUDE_ASM("render/beziercache", freeCaches__12cBezierCache);
#ifdef SKIP_ASM
// Frees one kind of buffer for the three grid sizes.
#define FREE_BUFFERS(for4x4, for6x6, for8x8) \
    if (for4x4) cMemMan_free(for4x4); \
    if (for6x6) cMemMan_free(for6x6); \
    if (for8x8) cMemMan_free(for8x8); \
    for4x4 = 0; \
    for6x6 = 0; \
    for8x8 = 0

// Nothing calls this: the cache lives as long as the game.
void cBezierCache::freeCaches()
{
    FREE_BUFFERS(m4x4CacheRecord, m6x6CacheRecord, m8x8CacheRecord);
    FREE_BUFFERS(mFreeListBuffer[0], mFreeListBuffer[1], mFreeListBuffer[2]);
    FREE_BUFFERS(mPosCache[0], mPosCache[1], mPosCache[2]);
    FREE_BUFFERS(mUVCache[0], mUVCache[1], mUVCache[2]);
    FREE_BUFFERS(mLMUVCache[0], mLMUVCache[1], mLMUVCache[2]);
    FREE_BUFFERS(mNrmCache[0], mNrmCache[1], mNrmCache[2]);
    FREE_BUFFERS(mFreeNrmListBuffer[0], mFreeNrmListBuffer[1], mFreeNrmListBuffer[2]);
}
#endif

//100%
INCLUDE_ASM("render/beziercache", clearRecords__12cBezierCache);
#ifdef SKIP_ASM
void cBezierCache::clearRecords()
{
    int count4x4 = mCacheSize[0];
    int count6x6 = mCacheSize[1];
    int count8x8 = mCacheSize[2];
    MEM_fill(m4x4CacheRecord, 0, count4x4 * sizeof(sBezierCacheRecord));
    MEM_fill(m6x6CacheRecord, 0, count6x6 * sizeof(sBezierCacheRecord));
    MEM_fill(m8x8CacheRecord, 0, count8x8 * sizeof(sBezierCacheRecord));
    mFreeListSP[0] = 0;
    mFreeListSP[1] = 0;
    mFreeListSP[2] = 0;
    int i;
    fillFreeList(0, count4x4);
    fillFreeList(1, count6x6);
    fillFreeList(2, count8x8);

    int nn4 = mNrmCacheSize[0];
    int nn6 = mNrmCacheSize[1];
    int nn8 = mNrmCacheSize[2];
    for (int size = 0; size < 3; size++) {
        for (int j = 0; j < mCacheSize[size]; j++) {
            mCacheRecord[size][j].mNrmSlot = -1;
            mCacheRecord[size][j].mFlags = 0;
            mCacheRecord[size][j].mPatch = 0;
        }
    }
    mFreeNrmListSP[0] = 0;
    mFreeNrmListSP[1] = 0;
    mFreeNrmListSP[2] = 0;
    fillFreeNrmList(0, nn4);
    fillFreeNrmList(1, nn6);
    fillFreeNrmList(2, nn8);
}
#endif

//100%
INCLUDE_ASM("render/beziercache", blendTransformPointXYZ);
#ifdef SKIP_ASM
// One coordinate of a point moved by four matrices, blended by three weights. The fourth matrix's part has no weight:
// nothing calls this, so whether that is a bug can't be told.
static inline float blendCoordinate(const t3vect& point, const t4Matrix* matrices, const float* weights, int axis)
{
    float x = point.x;
    float y = point.y;
    float z = point.z;
#define MOVED(k) (matrices[k].row[0][axis] * x + matrices[k].row[1][axis] * y + matrices[k].row[2][axis] * z \
                  + matrices[k].row[3][axis])
    return MOVED(0) * weights[0] + MOVED(1) * weights[1] + MOVED(2) * weights[2] + MOVED(3);
#undef MOVED
}

extern "C" void blendTransformPointXYZ(void*, t3Vector* point, t4Matrix* matrices, float* weights, float* out)
{
    out[0] = blendCoordinate(*point, matrices, weights, 0);
    out[1] = blendCoordinate(*point, matrices, weights, 1);
    out[2] = blendCoordinate(*point, matrices, weights, 2);
}
#endif

//100%
INCLUDE_ASM("render/beziercache", blendTransformPointXYZW);
#ifdef SKIP_ASM
// The same with the point's w and all four weights. Nothing calls this either.
static inline float blendCoordinate(const t4vect& point, const t4Matrix* matrices, const float* weights, int axis)
{
    float x = point.x;
    float y = point.y;
    float z = point.z;
    float w = point.w;
#define MOVED(k) (matrices[k].row[0][axis] * x + matrices[k].row[1][axis] * y + matrices[k].row[2][axis] * z \
                  + matrices[k].row[3][axis] * w)
    return MOVED(0) * weights[0] + MOVED(1) * weights[1] + MOVED(2) * weights[2] + MOVED(3) * weights[3];
#undef MOVED
}

extern "C" void blendTransformPointXYZW(void*, t4vect* point, t4Matrix* matrices, float* weights, float* out)
{
    out[0] = blendCoordinate(*point, matrices, weights, 0);
    out[1] = blendCoordinate(*point, matrices, weights, 1);
    out[2] = blendCoordinate(*point, matrices, weights, 2);
}
#endif

//100%
INCLUDE_ASM("render/beziercache", evalPatchPositions__12cBezierCacheP12tPatchRecordP8t3Vectori);
#ifdef SKIP_ASM
// A patch's surface: setRow picks a curve across it, point a point on that curve. Each takes a row of a basis table.
// The PS2 keeps the patch in the vector unit's registers vf1-vf16 and the curve in vf18-vf21, so nothing else may use
// them from the constructor to the last point.
class cPatchSurface {
public:
    cPatchSurface(const tPatchRecord& patch)
#if !EE_INLINE_ASM
        : mPatch(patch)
#endif /* !EE_INLINE_ASM */
    {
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
            : "r"(patch.m_fBm0));
#endif /* EE_INLINE_ASM */
    }

    void setRow(const t4vect* basis, int i)
    {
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
        mCurve.row[0] = *(const t4Matrix*)mPatch.m_fBm0 * basis[i];
        mCurve.row[1] = *(const t4Matrix*)mPatch.m_fBm1 * basis[i];
        mCurve.row[2] = *(const t4Matrix*)mPatch.m_fBm2 * basis[i];
        mCurve.row[3] = *(const t4Matrix*)mPatch.m_fBm3 * basis[i];
#endif /* EE_INLINE_ASM */
    }

    void point(t4Vector& out, const t4vect* basis, int j) const
    {
#if EE_INLINE_ASM
        __asm__(
            "lqc2      $vf22, 0x0(%1)\n"
            "vmulax.xyzw ACC, $vf18, $vf22x\n"
            "vmadday.xyzw ACC, $vf19, $vf22y\n"
            "vmaddaz.xyzw ACC, $vf20, $vf22z\n"
            "vmaddw.xyzw $vf23, $vf21, $vf22w\n"
            "sqc2      $vf23, %0\n"
            : "=m"(out)
            : "r"(&basis[j]));
#else
        out = mCurve * basis[j];
#endif /* EE_INLINE_ASM */
    }

#if !EE_INLINE_ASM
private:
    const tPatchRecord& mPatch;
    t4Matrix mCurve;
#endif /* !EE_INLINE_ASM */
};

void cBezierCache::evalPatchPositions(tPatchRecord* patch, t3Vector* out, int size)
{
    int order = mPatchOrder[size];
    t4vect* basis = mBasis[size];
    cPatchSurface surface(*patch);
    for (int i = 0; i < order; i++) {
        surface.setRow(basis, i);
        for (int j = 0; j < order; j++) {
            t4Vector point;
            surface.point(point, basis, j);
            *out++ = (const t3Vector&)point;
        }
    }
}
#endif

//100%
INCLUDE_ASM("render/beziercache", fillPatchUVs__12cBezierCacheP12tPatchRecordP8t2Vectori);
#ifdef SKIP_ASM
void cBezierCache::fillPatchUVs(tPatchRecord* patch, t2Vector* out, int size)
{
    int order = mPatchOrder[size];
    t2Vector left = patch->getCornerUV(0);
    t2Vector right = patch->getCornerUV(1);
    t2Vector lastLeft = patch->getCornerUV(2);
    t2Vector lastRight = patch->getCornerUV(3);
    float step = 1.0f / (float)(order - 1);
    t2Vector leftStep = (lastLeft - left) * step;
    t2Vector rightStep = (lastRight - right) * step;
    for (int i = 0; i < order; i++) {
        t2Vector uv = left;
        t2Vector uvStep = (right - left) * step;
        for (int j = 0; j < order; j++) {
            *out = uv;
            out++;
            uv += uvStep;
        }
        left += leftStep;
        right += rightStep;
    }
}
#endif

//100%
INCLUDE_ASM("render/beziercache", fillPatchLightmapUVs__12cBezierCacheP12tPatchRecordP8t2Vectori);
#ifdef SKIP_ASM
void cBezierCache::fillPatchLightmapUVs(tPatchRecord* patch, t2Vector* out, int size)
{
    int order = mPatchOrder[size];
    t2Vector start = patch->getLightmapOffset();
    t2Vector step = patch->getLightmapSize();
    step *= 1.0f / (float)(order - 1);
    for (int i = 0; i < order; i++) {
        t2Vector uv = start;
        for (int j = 0; j < order; j++) {
            *out++ = uv;
            uv.y += step.y;
        }
        start.x += step.x;
    }
}
#endif

//100%
INCLUDE_ASM("render/beziercache", computePatchNormals__12cBezierCacheP12tPatchRecordP8t3Vectori);
#ifdef SKIP_ASM
void cBezierCache::computePatchNormals(tPatchRecord* patch, t3Vector* normals, int size)
{
    int order = mPatchOrder[size];
    t4vect* basis = mBasis[size];
    t4vect* dbasis = mDBasis[size];
    int i;

    // The slope along one side of the grid, kept where the normal goes.
    t3Vector* out = normals;
    cPatchSurface surface(*patch);
    for (i = 0; i < order; i++) {
        surface.setRow(dbasis, i);
        for (int j = 0; j < order; j++) {
            t4Vector slope;
            surface.point(slope, basis, j);
            *out++ = (const t3Vector&)slope;
        }
    }

    // The slope along the other; the normal is at right angles to both.
    out = normals;
    for (i = 0; i < order; i++) {
        surface.setRow(basis, i);
        for (int j = 0; j < order; j++) {
            t4Vector slope;
            surface.point(slope, dbasis, j);
            t3Vector normal = !((const t3Vector&)slope % *out);
            *out++ = normal;
        }
    }
}
#endif

//100%
INCLUDE_ASM("render/beziercache", cachePatch__12cBezierCacheP12tPatchRecordiii);
#ifdef SKIP_ASM
// A free record's number, -1 when all are in use.
inline int cBezierCache::takeRecord(int size)
{
    int record;
    if (mFreeListSP[size] > 0) {
        record = mFreeList[size][--mFreeListSP[size]];
    } else {
        record = -1;
    }
    return record;
}

inline t3Vector* cBezierCache::getPositions(int size, int record)
{
    switch (size) {
    case kPatchLod_4x4: return mPosCache[0] + record * k4x4Points;
    case kPatchLod_6x6: return mPosCache[1] + record * k6x6Points;
    case kPatchLod_8x8: return mPosCache[2] + record * k8x8Points;
    }
    return 0;
}

inline t2Vector* cBezierCache::getUVs(int size, int record)
{
    switch (size) {
    case kPatchLod_4x4: return mUVCache[0] + record * k4x4Points;
    case kPatchLod_6x6: return mUVCache[1] + record * k6x6Points;
    case kPatchLod_8x8: return mUVCache[2] + record * k8x8Points;
    }
    return 0;
}

inline t2Vector* cBezierCache::getLightmapUVs(int size, int record)
{
    switch (size) {
    case kPatchLod_4x4: return mLMUVCache[0] + record * k4x4Points;
    case kPatchLod_6x6: return mLMUVCache[1] + record * k6x6Points;
    case kPatchLod_8x8: return mLMUVCache[2] + record * k8x8Points;
    }
    return 0;
}

inline t3Vector* cBezierCache::getNormals(int size, int slot)
{
    switch (size) {
    case kPatchLod_4x4: return mNrmCache[0] + slot * k4x4Points;
    case kPatchLod_6x6: return mNrmCache[1] + slot * k6x6Points;
    case kPatchLod_8x8: return mNrmCache[2] + slot * k8x8Points;
    }
    return 0;
}

// Likely bug: with every record in use this writes before the start of each cache. The preview asserts that there is
// one left; retail has no check.
int cBezierCache::cachePatch(tPatchRecord* patch, int size, int view, int normals)
{
    int record = takeRecord(size);
    t3Vector* positions = getPositions(size, record);
    t2Vector* uvs = getUVs(size, record);
    t2Vector* lightmapUVs = getLightmapUVs(size, record);
    evalPatchPositions(patch, positions, size);
    fillPatchUVs(patch, uvs, size);
    fillPatchLightmapUVs(patch, lightmapUVs, size);
    sBezierCacheRecord* cached = &mCacheRecord[size][record];
    cached->mPatch = patch;
    patch->m_sCacheRecord[size] = record;
    cached->mFlags |= sBezierCacheRecord::kInUse | (1 << view);
    if (normals) {
        int slot = mFreeNrmList[size][--mFreeNrmListSP[size]];
        computePatchNormals(patch, getNormals(size, slot), size);
        cached->mNrmSlot = slot;
    }
    return record;
}
#endif

//100%
INCLUDE_ASM("render/beziercache", markPatchesUsed__12cBezierCacheiP17tBezierPatchEntryii);
#ifdef SKIP_ASM
void cBezierCache::markPatchesUsed(int count, tBezierPatchEntry* patches, int size, int view)
{
    int used = (1 << view) | sBezierCacheRecord::kInUse;
    for (int i = 0; i < count; i++) {
        short record = patches[i].mCacheRecord;
        if (record >= 0) {
            sBezierCacheRecord* cached = &mCacheRecord[size][record];
            cached->mFlags |= used;
        }
    }
}
#endif

//100%
INCLUDE_ASM("render/beziercache", markMixedPatchesUsed__12cBezierCacheiP22tBezierMixedPatchEntryii);
#ifdef SKIP_ASM
void cBezierCache::markMixedPatchesUsed(int count, tBezierMixedPatchEntry* patches, int size, int view)
{
    int used = (1 << view) | sBezierCacheRecord::kInUse;
    for (int i = 0; i < count; i++) {
        short record = patches[i].mCacheRecord;
        if (record >= 0) {
            sBezierCacheRecord* cached = &mCacheRecord[size][record];
            cached->mFlags |= used;
        }
    }
}
#endif

//100%
INCLUDE_ASM("render/beziercache", ageRecords__12cBezierCache);
#ifdef SKIP_ASM
void cBezierCache::ageRecords()
{
    for (int size = 0; size < 3; size++) {
        int count = mCacheSize[size];
        sBezierCacheRecord* records = mCacheRecord[size];
        for (int i = 0; i < count; i++) {
            sBezierCacheRecord* cached = &records[i];
            int flags = cached->mFlags;
            if (flags & sBezierCacheRecord::kUsedThisFrame) {
                cached->mFlags = flags & ~sBezierCacheRecord::kUsedThisFrame;
            } else if (flags & sBezierCacheRecord::kUsedLastFrame) {
                cached->mFlags = flags & ~sBezierCacheRecord::kUsedLastFrame;
            } else if (flags != 0) {
                cached->mFlags = 0;
                cached->mPatch->m_sCacheRecord[size] = -1;
                if (cached->mNrmSlot >= 0) {
                    mFreeNrmList[size][mFreeNrmListSP[size]++] = cached->mNrmSlot;
                    cached->mNrmSlot = -1;
                }
                mFreeList[size][mFreeListSP[size]++] = i;
            }
        }
    }
}
#endif
