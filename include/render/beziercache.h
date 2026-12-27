#ifndef RENDER_BEZIERCACHE_H
#define RENDER_BEZIERCACHE_H

// The ground's patches as grids of vertices: worked out when a patch is first drawn at a size, kept while it is drawn.
// Three sizes of grid (ePatchLod): 4x4, 6x6 and 8x8 points. The evidence: docs/classes/beziercache.md.

#include "layout.h"
#include "bx/math3d.h"

struct tPatchRecord;
struct tBezierPatchEntry;
struct tBezierMixedPatchEntry;

struct sBezierCacheRecord {
    // mFlags' low bits say which views drew the patch. A record is freed when neither of these is left.
    enum { kUsedThisFrame = 0x4, kUsedLastFrame = 0x8, kInUse = kUsedThisFrame | kUsedLastFrame };

    tPatchRecord* mPatch;               // 0x0
    int mFlags;                         // 0x4
    int mNrmSlot;                       // 0x8  its grid of normals, -1 = none
};

CHECK_OFFSET(sBezierCacheRecord, mPatch, 0x0);
CHECK_OFFSET(sBezierCacheRecord, mFlags, 0x4);
CHECK_OFFSET(sBezierCacheRecord, mNrmSlot, 0x8);
CHECK_SIZE(sBezierCacheRecord, 0xC);

// What each record has in one of the caches: a value for each point.
template <class T, int kPoints>
struct tPatchGrid {
    T m[kPoints][kPoints];
};

// An array of three has one entry for each size of grid.
class cBezierCache {
public:
    enum { k4x4Points = 4 * 4, k6x6Points = 6 * 6, k8x8Points = 8 * 8 };

    cBezierCache() __asm__("__12cBezierCache");

    // The number of patches to keep at each size, and of those with normals.
    void allocateCaches(int count4x4, int count6x6, int count8x8, int nn4, int nn6, int nn8);
    void freeCaches();
    void clearRecords();

    // Works out a patch's grids and returns its record's number, which the patch keeps too (m_sCacheRecord).
    int cachePatch(tPatchRecord* patch, int size, int view, int normals);
    // Each frame: the patches about to be drawn are marked, then the ones no longer drawn are freed.
    void markPatchesUsed(int count, tBezierPatchEntry* patches, int size, int view);
    void markMixedPatchesUsed(int count, tBezierMixedPatchEntry* patches, int size, int view);
    void ageRecords();

    int mCacheSize[3];                  // 0x000  how many records
    sBezierCacheRecord* m4x4CacheRecord; // 0x00C
    sBezierCacheRecord* m6x6CacheRecord; // 0x010
    sBezierCacheRecord* m8x8CacheRecord; // 0x014
    sBezierCacheRecord* mCacheRecord[3]; // 0x018  the same three
    int* mFreeListBuffer[3];            // 0x024
    int* mFreeList[3];                  // 0x030  the numbers of the free records, a stack
    int mFreeListSP[3];                 // 0x03C  how many are on it
    t3Vector* mPosCache[3];             // 0x048  a grid for each record
    t2Vector* mUVCache[3];              // 0x054
    t2Vector* mLMUVCache[3];            // 0x060  the UVs in the lightmap
    char unk_06C[0x4];                  // 0x06C
    t4Vector m4x4Basis[4];                // 0x070  (t^3, t^2, t, 1) at each step across the patch
    t4Vector m6x6Basis[6];                // 0x0B0
    t4Vector m8x8Basis[8];                // 0x110
    t4vect* mBasis[3];                  // 0x190
    int mPatchOrder[3];                 // 0x19C  the points along a side: 4, 6, 8
    int mNrmCacheSize[3];               // 0x1A8
    t3Vector* mNrmCache[3];             // 0x1B4
    int* mFreeNrmListBuffer[3];         // 0x1C0
    int* mFreeNrmList[3];               // 0x1CC
    int mFreeNrmListSP[3];              // 0x1D8
    char unk_1E4[0xC];                  // 0x1E4
    t4Vector m4x4DBasis[4];               // 0x1F0  the derivatives: (3t^2, 2t, 1, 0)
    t4Vector m6x6DBasis[6];               // 0x230
    t4Vector m8x8DBasis[8];               // 0x290
    t4vect* mDBasis[3];                 // 0x310

private:
    // Each fills one grid of a patch.
    void evalPatchPositions(tPatchRecord* patch, t3Vector* out, int size);
    void fillPatchUVs(tPatchRecord* patch, t2Vector* out, int size);
    void fillPatchLightmapUVs(tPatchRecord* patch, t2Vector* out, int size);
    void computePatchNormals(tPatchRecord* patch, t3Vector* normals, int size);

    void fillFreeList(int size, int count);
    void fillFreeNrmList(int size, int count);
    int takeRecord(int size);
    // A record's grids.
    t3Vector* getPositions(int size, int record);
    t2Vector* getUVs(int size, int record);
    t2Vector* getLightmapUVs(int size, int record);
    t3Vector* getNormals(int size, int slot);
};

CHECK_OFFSET(cBezierCache, mCacheSize, 0x000);
CHECK_OFFSET(cBezierCache, m4x4CacheRecord, 0x00C);
CHECK_OFFSET(cBezierCache, m6x6CacheRecord, 0x010);
CHECK_OFFSET(cBezierCache, m8x8CacheRecord, 0x014);
CHECK_OFFSET(cBezierCache, mCacheRecord, 0x018);
CHECK_OFFSET(cBezierCache, mFreeListBuffer, 0x024);
CHECK_OFFSET(cBezierCache, mFreeList, 0x030);
CHECK_OFFSET(cBezierCache, mFreeListSP, 0x03C);
CHECK_OFFSET(cBezierCache, mPosCache, 0x048);
CHECK_OFFSET(cBezierCache, mUVCache, 0x054);
CHECK_OFFSET(cBezierCache, mLMUVCache, 0x060);
CHECK_OFFSET(cBezierCache, m4x4Basis, 0x070);
CHECK_OFFSET(cBezierCache, m6x6Basis, 0x0B0);
CHECK_OFFSET(cBezierCache, m8x8Basis, 0x110);
CHECK_OFFSET(cBezierCache, mBasis, 0x190);
CHECK_OFFSET(cBezierCache, mPatchOrder, 0x19C);
CHECK_OFFSET(cBezierCache, mNrmCacheSize, 0x1A8);
CHECK_OFFSET(cBezierCache, mNrmCache, 0x1B4);
CHECK_OFFSET(cBezierCache, mFreeNrmListBuffer, 0x1C0);
CHECK_OFFSET(cBezierCache, mFreeNrmList, 0x1CC);
CHECK_OFFSET(cBezierCache, mFreeNrmListSP, 0x1D8);
CHECK_OFFSET(cBezierCache, m4x4DBasis, 0x1F0);
CHECK_OFFSET(cBezierCache, m6x6DBasis, 0x230);
CHECK_OFFSET(cBezierCache, m8x8DBasis, 0x290);
CHECK_OFFSET(cBezierCache, mDBasis, 0x310);
CHECK_SIZE(cBezierCache, 0x320);

#endif /* RENDER_BEZIERCACHE_H */
