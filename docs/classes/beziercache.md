# cBezierCache (include/render/beziercache.h): where the names and the types come from

Part of cPS2BezierMan (mPatchCache, +0x10): the patches of the ground as grids of 4x4, 6x6 or 8x8 vertices, kept from
frame to frame while they are drawn. The class's name follows EA's file, d:/ssx/code/source/render/beziercache.cpp.
On Tour's debug data has no such class.

**Sources.** *[P]* the July 2003 preview: the asserts "m4x4CacheRecord == NULL" (and 6x6, 8x8), "mFreeListSP[Size] > 0",
"Patch->m_sCacheRecord[Size] < 0" and the allocations' names ("4x4PosCache", ...). *[R]* retail's allocations. *[U]* how
retail code uses the member. The methods' names, sBezierCacheRecord and a name with no source given are ours.

cPS2BezierMan's Init asks for 900, 220 and 140 records and 0, 146 and 93 grids of normals. A constructor in the same
place as three words' clearing also has six array constructions in retail, all empty: g++ 2.95 leaves no code for them.

| Struct | Offset | Member | Evidence |
|---|---|---|---|
| sBezierCacheRecord | 0x0 | `mPatch` | [U] cBezierCache::cachePatch stores the cached patch; clearRecords 0 |
| sBezierCacheRecord | 0x4 | `mFlags` | [U] cachePatch / markPatchesUsed OR in 0xC \| 1 << view (in use per view) |
| sBezierCacheRecord | 0x8 | `mNrmSlot` | [U] the normal-cache index (cachePatch); -1 = none (allocateCaches) |
| cBezierCache | 0x000 | `mCacheSize` | [R] the table sizes per patch size (900, 220, 140 from cPS2BezierMan) |
| cBezierCache | 0x00C | `m4x4CacheRecord` | [P] "m4x4CacheRecord == NULL"; [R] "4x4CacheRecord" table, 12-byte records (word 8 = -1 when free) |
| cBezierCache | 0x010 | `m6x6CacheRecord` | [P] "m6x6CacheRecord == NULL"; [R] "6x6CacheRecord" |
| cBezierCache | 0x014 | `m8x8CacheRecord` | [P] "m8x8CacheRecord == NULL"; [R] "8x8CacheRecord" |
| cBezierCache | 0x018 | `mCacheRecord` | (name ours, after the tags) [U] the three record tables again, indexed by patch size |
| cBezierCache | 0x024 | `mFreeListBuffer` | (name ours) [R] the "4x4FreeList" / 6x6 / 8x8 buffers |
| cBezierCache | 0x030 | `mFreeList` | (name ours, after the tags) [U] the same free lists, indexed by patch size (cBezierCache::cachePatch pops mFreeList[Size][--mFreeListSP[Size]]) |
| cBezierCache | 0x03C | `mFreeListSP` | [U] free-list stack pointers (counts), indexed by patch size |
| cBezierCache | 0x048 | `mPosCache` | (name ours, after the tags) [R] "4x4PosCache" / 6x6 / 8x8: n x n positions per record |
| cBezierCache | 0x054 | `mUVCache` | (name ours, after the tags) [R] "4x4UVCache" / 6x6 / 8x8 |
| cBezierCache | 0x060 | `mLMUVCache` | (name ours, after the tags) [R] "4x4LMUVCache" / 6x6 / 8x8 (light-map UVs) |
| cBezierCache | 0x070 | `m4x4Basis` | (name ours) [U] 4x4 basis table (t^3, t^2, t, 1) |
| cBezierCache | 0x0B0 | `m6x6Basis` | (name ours) [U] 6x6 basis table |
| cBezierCache | 0x110 | `m8x8Basis` | (name ours) [U] 8x8 basis table |
| cBezierCache | 0x190 | `mBasis` | (name ours) [U] the three basis tables, indexed by patch size (cPS2BezierMan::GetBezST) |
| cBezierCache | 0x19C | `mPatchOrder` | (name ours) [U] the patch order per size (4, 6, 8): the grid side n |
| cBezierCache | 0x1A8 | `mNrmCacheSize` | [R] normal-cache sizes per patch size |
| cBezierCache | 0x1B4 | `mNrmCache` | (name ours, after the tags) [R] "4x4NrmCache" / 6x6 / 8x8 |
| cBezierCache | 0x1C0 | `mFreeNrmListBuffer` | (name ours) [R] "4x4FreeNrmList" / 6x6 / 8x8 buffers |
| cBezierCache | 0x1CC | `mFreeNrmList` | (name ours, after the tags) [U] the same normal free lists, indexed by patch size |
| cBezierCache | 0x1D8 | `mFreeNrmListSP` | [U] normal free-list stack pointers |
| cBezierCache | 0x1F0 | `m4x4DBasis` | (name ours) [U] 4x4 derivative basis table (3t^2, 2t, 1, 0) |
| cBezierCache | 0x230 | `m6x6DBasis` | (name ours) [U] 6x6 derivative basis table |
| cBezierCache | 0x290 | `m8x8DBasis` | (name ours) [U] 8x8 derivative basis table |
| cBezierCache | 0x310 | `mDBasis` | (name ours) [U] the three derivative tables, indexed by patch size (cPS2BezierMan::GetBezdST) |
