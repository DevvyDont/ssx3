#ifndef RENDER_PS2BEZIERMAN_H
#define RENDER_PS2BEZIERMAN_H
#pragma interface

// cPS2BezierMan: the Bezier patch manager (cBezierMan::TheBezierMan): queues the visible terrain patches per LOD
// (4x4, 6x6, 8x8 tessellation, or mixed edges) and draws them through three VIF caches. Retail keeps On Tour's PSP
// class name (cPS2BezierMan_cPS2BezierMan__FPv, vtables.tsv); the allocation tag says "PS2BezierMan".
// Size 0x9C90: [R] cBezierMan_construct__Fv (render/ps2bezierman) does cMemMan_alloc(0x9C90, "PS2BezierMan") + the ctor
// cPS2BezierMan_cPS2BezierMan__FPv (render/ps2bezierman): cBezierMan ctor cBezierMan_cBezierMan (vtable cBezierMan_vtbl, stores
// TheBezierMan), vtable cPS2BezierMan_vtbl, cBezierCache::cBezierCache on this + 0x10, then Init (cPS2BezierMan_Init). Dtor _$_13cPS2BezierMan (Purge,
// then cBezierMan dtor _$_10cBezierMan, which clears TheBezierMan).
// Bases: cBezierMan (On Tour 0x8: m_currPatchDist 0x0, then its vptr at 0x4) <- cPS2BezierMan.
// Methods (cPS2BezierMan_vtbl; the same order as On Tour's cBezierMan declarations): 0 ~ _$_13cPS2BezierMan, 1 Init cPS2BezierMan_Init,
// 2 Purge cPS2BezierMan_Purge, 3 Reset cPS2BezierMan_Reset__FPv, 4 UpdatePatchesCache cBezierMan_UpdatePatchesCache__FPv (empty), 5/6 SetNearLOD/
// SetFarLOD cPS2BezierMan_SetNearLOD/C8__FPvf, 7/8 GetNearLOD/GetFarLOD cPS2BezierMan_GetNearLOD/D8__FPv, 9 SetLmapStart cPS2BezierMan_SetLmapStart__FPvi,
// 10-12 EnableWireMode/EnableLightMaps/EnableShadows cPS2BezierMan_EnableWireMode/F0/F8__FPvi, 13-15 IsWireModeEnabled/
// IsLightMapsEnabled/IsShadowsEnabled cPS2BezierMan_IsWireModeEnabled/08/10__FPv, 16 ClearPatches cPS2BezierMan_ClearPatches__FPv, 17 DrawPatches
// cPS2BezierMan_DrawPatches, 18/19 SetPatchDist/GetPatchDist cBezierMan_SetPatchDist__FPvf / cBezierMan_GetPatchDist__FPv (cBezierMan's), 20 AddPatch
// cPS2BezierMan_AddPatch, 21 cPS2BezierMan_queuePatch (queues one patch by its edge LODs). cBezierMan's own slots (cBezierMan_vtbl):
// cBezierMan_Reset__FPv (3), cBezierMan_UpdatePatchesCache__FPv (4), cBezierMan_AddPatch (21: calls slot 20). Non-virtual accessors:
// cPS2BezierMan_GetVifCache (cache pointer + slot), cPS2BezierMan_GetBezST (lw 0x1A0), cPS2BezierMan_GetBezdST (lw 0x320).
// Instance global: cBezierMan_TheBezierMan (gp+0x1158) = cBezierMan::TheBezierMan (cBezierMan_cBezierMan stores it, _$_10cBezierMan clears
// it); cBezierMan_getBezierMan returns it (getBezierMan).
//
// A real C++ class (`#pragma interface`; the equate after the class binds g++'s vtable name to the retail table; the
// constructor stays C, see render/ps2bezierman). Members: [O] On Tour's cBezierMan / cPSPBezierMan (mNearLODcm, mFarLODcm and the four enable flags, which
// are bools there and words here), [R] Init (cPS2BezierMan_Init), [U] the accessors and the patch-queue functions. The
// patch cache at 0x10 is cBezierCache; the tail from 0x5364 is DrawPatches' deferred-patch list.

#include "layout.h"
#include "vtable.h"
#include "render/bezierman.h"
#include "render/beziercache.h"

// A patch's tessellation (names ours, after the lists m4x4Patches / m6x6Patches / m8x8Patches): the n x n grid named by
// its edge LODs (mEdgeLods; ePatchGrid) and the index of that grid's list and VIF cache (mLod; ePatchLod). [U]
// cPS2BezierMan_queuePatch queues a patch whose four edge LODs are all kPatchGrid_4x4 / 6x6 / 8x8 into the list with mLod
// kPatchLod_4x4 / 6x6 / 8x8; cPS2BezierMan_buildVifCachePacket / cPS2BezierMan_emitUniformPatch build an n x n grid for LOD index l with n = l * 2 + 4.
enum ePatchGrid { kPatchGrid_4x4 = 4, kPatchGrid_6x6 = 6, kPatchGrid_8x8 = 8 };
enum ePatchLod { kPatchLod_4x4 = 0, kPatchLod_6x6 = 1, kPatchLod_8x8 = 2 };

// One queued patch (0x10). [U] cPS2BezierMan_queuePatch stores mpPatch (a1), mClip (t0), mLod (0/1/2 for the
// 4x4/6x6/8x8 lists), and the patch record's m_sCacheRecord[mLod] (mCacheRecord).
struct tBezierPatchEntry {
    void* mpPatch;                   // 0x0 [U]
    int mClip;                       // 0x4 (name ours) [O] AddPatch's bool clip argument (On Tour's AddPatch);
                                     //     [U] cPS2BezierMan_queuePatch stores it; the draw paths index a table with it
                                     //     (tbl + mClip * 8)
    int mLod;                        // 0x8 [U] 0, 1 or 2
    short mCacheRecord;              // 0xC (name ours) [U] cPS2BezierMan_queuePatch copies the patch record's
                                     //     m_sCacheRecord[mLod] (sh); cBezierCache::markPatchesUsed reads it (lh),
                                     //     -1 = none
    char unk_0E[0x2];                // 0xE padding
};

CHECK_OFFSET(tBezierPatchEntry, mpPatch, 0x0);
CHECK_OFFSET(tBezierPatchEntry, mClip, 0x4);
CHECK_OFFSET(tBezierPatchEntry, mLod, 0x8);
CHECK_OFFSET(tBezierPatchEntry, mCacheRecord, 0xC);
CHECK_SIZE(tBezierPatchEntry, 0x10);

// One queued patch with mixed edge LODs (0x14): a tBezierPatchEntry plus its four edge LOD bytes (copied in a loop).
struct tBezierMixedPatchEntry {
    void* mpPatch;                   // 0x00 [U]
    int mClip;                       // 0x04 (name ours) [U] as tBezierPatchEntry::mClip
    int mLod;                        // 0x08 [U] 2 if any edge is 8, else 0
    short mCacheRecord;              // 0x0C (name ours) [U] as tBezierPatchEntry::mCacheRecord
                                     //     (cBezierCache::markMixedPatchesUsed)
    char unk_0E[0x2];                // 0x0E padding
    unsigned char mEdgeLods[4];      // 0x10 [U] sb loop over the four edge LODs
};

CHECK_OFFSET(tBezierMixedPatchEntry, mpPatch, 0x00);
CHECK_OFFSET(tBezierMixedPatchEntry, mEdgeLods, 0x10);
CHECK_SIZE(tBezierMixedPatchEntry, 0x14);

// One patch whose draw cPS2BezierMan_emitUniformPatch deferred (0x10; names ours): it needs no extra pass, so
// DrawPatches draws it later in a run of the same textures. [U] cPS2BezierMan_emitUniformPatch appends it (no bounds
// check); cPS2BezierMan_DrawPatches reads the two texture ids as one word to group the runs.
struct tBezierDeferredPatch {
    short mTextures[2];              // 0x0 [U] the patch record's m_sTextures[0] / [1]
    int mLod;                        // 0x4 [U] the list's ePatchLod (indexes str_at_HP)
    unsigned int mVifAddr;           // 0x8 [U] the cached packet's VIF address (mVifCachePos[mLod] + sub * 256)
    tBezierPatchEntry* mpEntry;      // 0xC [U] the queued entry (DrawPatches reads its mClip)
};

CHECK_OFFSET(tBezierDeferredPatch, mTextures, 0x0);
CHECK_OFFSET(tBezierDeferredPatch, mLod, 0x4);
CHECK_OFFSET(tBezierDeferredPatch, mVifAddr, 0x8);
CHECK_OFFSET(tBezierDeferredPatch, mpEntry, 0xC);
CHECK_SIZE(tBezierDeferredPatch, 0x10);

struct tPatchRecord;

struct cPS2BezierMan : cBezierMan {
    // inherited (0x0000-0x0007): m_currPatchDist ([U] cBezierMan_SetPatchDist / cBezierMan_GetPatchDist), the vptr
    // (0x0004: [R] cPS2BezierMan_vtbl, ctor and dtor; cBezierMan_vtbl again in the base dtor)
    char unk_0008[0x8];              // 0x0008 (no retail access found)
    cBezierCache mPatchCache;        // 0x0010 [R] cBezierCache::cBezierCache / cBezierCache_allocateCaches(this + 0x10, 900, 220, 140, ...) in the
                                     //        ctor and Init, cBezierCache_clearRecords in Reset (render/beziercache.h; cPS2BezierMan_GetBezST
                                     //        reads this + 0x1A0 = mPatchCache.mBasis, cPS2BezierMan_GetBezdST this +
                                     //        0x320 = mPatchCache.mDBasis)
    char unk_0330[0xC];              // 0x0330 (no retail access found; the 0x32C-byte span before mNearLODcm ends here)
    float mNearLODcm;                // 0x033C [O]; [R] Init = 3000.0; [U] slots 5 / 7
    float mFarLODcm;                 // 0x0340 [O]; [R] Init = 15000.0; [U] slots 6 / 8
    int mWireModeEnabled;            // 0x0344 [O] bool (a word); [R] Init = 1; [U] slots 10 / 13
    int mBasePassEnabled;            // 0x0348 [O] bool (a word; On Tour order); [R] Init = 1
    int mLightMapsEnabled;           // 0x034C [O] bool (a word); [R] Init = 1; [U] slots 11 / 14
    int mShadowsEnabled;             // 0x0350 [O] bool (a word); [R] Init = 1; [U] slots 12 / 15
    int mLmapStart;                  // 0x0354 [U] SetLmapStart (slot 9, cPS2BezierMan_SetLmapStart); [R] Init = 0
    float unk_0358;                  // 0x0358 [R] Init = 8.0
    char unk_035C[0x4];              // 0x035C (no retail access found)
    t4Matrix mShineMatrix;           // 0x0360 (name ours) [U] DrawPatches: cPS2BezierMan_shineBaseMatrix times the
                                     //        camera-position rotation; cPS2BezierMan_addShinePass uploads it
    char unk_03A0[0x40];             // 0x03A0 (no retail access found)
    t4Matrix mSparkleMatrix;         // 0x03E0 (name ours) [U] DrawPatches: identity rotated about X, Y and Z by
                                     //        the camera position (cDetailSystem_m_SpinScale); addSnowSparklePass
                                     //        uploads it
    t4Vector mSparkleColour;         // 0x0420 (name ours) [U] DrawPatches = 128 each; addSnowSparklePass uploads it and
                                     //        the next quadword (the sizes and the count)
    float mSparkleSize;              // 0x0430 (name ours) [U] DrawPatches = cDetailSystem_m_PS2SparkleSize
    float mSparkleMinSize;           // 0x0434 (name ours) [U] DrawPatches = cDetailSystem_m_PS2MinSparkleSize
    float mSparkleMaxSize;           // 0x0438 (name ours) [U] DrawPatches = cDetailSystem_m_PS2MaxSparkleSize
    int mSparkleCount;               // 0x043C (name ours) [U] addSnowSparklePass: the patch's sparkle count
    void* mVifCache[3];              // 0x0440 [R] Init: new(0x38400, "4x4VifCache"), new(0xDC00, "6x6VifCache"),
                                     //        new(0x8C00, "8x8VifCache"); [U] Purge frees them
    void* mVifCachePos[3];           // 0x044C [R] Init copies mVifCache; [U] cPS2BezierMan_GetVifCache returns mVifCachePos[i] + (n << 8)
    int mNum4x4Patches;              // 0x0458 [U] ClearPatches = 0; cPS2BezierMan_queuePatch appends (limit 900)
    tBezierPatchEntry m4x4Patches[900];   // 0x045C [U] cPS2BezierMan_queuePatch (lod 4)
    int mNum6x6Patches;              // 0x3C9C [U] ClearPatches = 0; cPS2BezierMan_queuePatch appends (limit 220)
    tBezierPatchEntry m6x6Patches[220];   // 0x3CA0 [U] cPS2BezierMan_queuePatch (lod 6)
    int mNum8x8Patches;              // 0x4A60 [U] ClearPatches = 0; cPS2BezierMan_queuePatch appends (limit 50)
    tBezierPatchEntry m8x8Patches[50];    // 0x4A64 [U] cPS2BezierMan_queuePatch (lod 8)
    int mNumMixedPatches;            // 0x4D84 [U] ClearPatches = 0; cPS2BezierMan_queuePatch appends (limit 75)
    tBezierMixedPatchEntry mMixedPatches[75]; // 0x4D88 [U] cPS2BezierMan_queuePatch (edges differ)
    int mNumDeferredPatches;         // 0x5364 (name ours) [U] DrawPatches = 0, then draws them; emitUniformPatch
                                     //        appends
    tBezierDeferredPatch mDeferredPatches[1170]; // 0x5368 (name ours) [U] emitUniformPatch / DrawPatches; room for the
                                     //        three uniform lists (900 + 220 + 50)
    char unk_9C88[0x8];              // 0x9C88 (no retail access found)

    cPS2BezierMan() __asm__("cPS2BezierMan_cPS2BezierMan__FPv");

    // The cBezierMan virtuals it implements (cPS2BezierMan_vtbl; slots 5, 19 and 20 stay cBezierMan's).
    virtual ~cPS2BezierMan();                                                       // 1
    virtual void Init() __asm__("cPS2BezierMan_Init");                              // 2
    virtual void Purge() __asm__("cPS2BezierMan_Purge");                            // 3
    virtual void Reset() __asm__("cPS2BezierMan_Reset__FPv");                       // 4
    virtual void SetNearLOD(float nearLOD) __asm__("cPS2BezierMan_SetNearLOD__FPvf"); // 6
    virtual void SetFarLOD(float farLOD) __asm__("cPS2BezierMan_SetFarLOD__FPvf");  // 7
    virtual float GetNearLOD() __asm__("cPS2BezierMan_GetNearLOD__FPv");            // 8
    virtual float GetFarLOD() __asm__("cPS2BezierMan_GetFarLOD__FPv");              // 9
    virtual void SetLmapStart(int lmapStart) __asm__("cPS2BezierMan_SetLmapStart__FPvi");     // 10
    virtual void EnableWireMode(bool enable) __asm__("cPS2BezierMan_EnableWireMode__FPvi");    // 11
    virtual void EnableLightMaps(bool enable) __asm__("cPS2BezierMan_EnableLightMaps__FPvi");  // 12
    virtual void EnableShadows(bool enable) __asm__("cPS2BezierMan_EnableShadows__FPvi");      // 13
    virtual int IsWireModeEnabled() __asm__("cPS2BezierMan_IsWireModeEnabled__FPv");          // 14
    virtual int IsLightMapsEnabled() __asm__("cPS2BezierMan_IsLightMapsEnabled__FPv");        // 15
    virtual int IsShadowsEnabled() __asm__("cPS2BezierMan_IsShadowsEnabled__FPv");            // 16
    virtual void ClearPatches() __asm__("cPS2BezierMan_ClearPatches__FPv");         // 17
    virtual void DrawPatches() __asm__("cPS2BezierMan_DrawPatches");                // 18
    // 21: queues unless patches are disabled; 22: queues one patch by its edge LODs (the preview's 5-argument AddPatch)
    virtual void AddPatch(tPatchRecord* patch, const unsigned char* edgeLods, const int* textureIds, int clip)
        __asm__("cPS2BezierMan_AddPatch");
    virtual void AddPatch(tPatchRecord* patch, const unsigned char* edgeLods, const int* textureIds, int clip,
                          tLightMats* lightMats) __asm__("cPS2BezierMan_queuePatch");

    // Methods bound to their retail symbols by asm labels.
    int GetVifCache(int shift, int idx) __asm__("cPS2BezierMan_GetVifCache");
    t4Vector* GetBezST() __asm__("cPS2BezierMan_GetBezST");
    t4Vector* GetBezdST() __asm__("cPS2BezierMan_GetBezdST");
    void buildVifCachePacket(int type, int idx) __asm__("cPS2BezierMan_buildVifCachePacket");
    unsigned int testProjectiveTextureHits(void* obj) __asm__("cPS2BezierMan_testProjectiveTextureHits");
    void addProjectorPasses(int kind, void* tbl, void* patch, int mask, unsigned int* handle)
        __asm__("cPS2BezierMan_addProjectorPasses");
    void emitUniformPatch(int kind, int sub, tBezierPatchEntry* patch, unsigned int* handle)
        __asm__("cPS2BezierMan_emitUniformPatch");
    void emitMixedPatch(int sub, tBezierMixedPatchEntry* patch, const unsigned char* edgeLods, unsigned int* handle)
        __asm__("cPS2BezierMan_emitMixedPatch");
    void addSnowSparklePass(void* obj, tBezierPatchEntry* patch, unsigned int* handle)
        __asm__("cPS2BezierMan_addSnowSparklePass");
    void drawSnowSparkles(unsigned int* packetHandle) __asm__("cPS2BezierMan_drawSnowSparkles");
    void invokeClearPatches() __asm__("cPS2BezierMan_invokeClearPatches");
};

CHECK_OFFSET(cPS2BezierMan, unk_0008, 0x0008);
CHECK_OFFSET(cPS2BezierMan, mPatchCache, 0x0010);
CHECK_OFFSET(cPS2BezierMan, unk_0330, 0x0330);
CHECK_OFFSET(cPS2BezierMan, mNearLODcm, 0x033C);
CHECK_OFFSET(cPS2BezierMan, mFarLODcm, 0x0340);
CHECK_OFFSET(cPS2BezierMan, mWireModeEnabled, 0x0344);
CHECK_OFFSET(cPS2BezierMan, mBasePassEnabled, 0x0348);
CHECK_OFFSET(cPS2BezierMan, mLightMapsEnabled, 0x034C);
CHECK_OFFSET(cPS2BezierMan, mShadowsEnabled, 0x0350);
CHECK_OFFSET(cPS2BezierMan, mLmapStart, 0x0354);
CHECK_OFFSET(cPS2BezierMan, unk_0358, 0x0358);
CHECK_OFFSET(cPS2BezierMan, unk_035C, 0x035C);
CHECK_OFFSET(cPS2BezierMan, mShineMatrix, 0x0360);
CHECK_OFFSET(cPS2BezierMan, unk_03A0, 0x03A0);
CHECK_OFFSET(cPS2BezierMan, mSparkleMatrix, 0x03E0);
CHECK_OFFSET(cPS2BezierMan, mSparkleColour, 0x0420);
CHECK_OFFSET(cPS2BezierMan, mSparkleSize, 0x0430);
CHECK_OFFSET(cPS2BezierMan, mSparkleMinSize, 0x0434);
CHECK_OFFSET(cPS2BezierMan, mSparkleMaxSize, 0x0438);
CHECK_OFFSET(cPS2BezierMan, mSparkleCount, 0x043C);
CHECK_OFFSET(cPS2BezierMan, mVifCache, 0x0440);
CHECK_OFFSET(cPS2BezierMan, mVifCachePos, 0x044C);
CHECK_OFFSET(cPS2BezierMan, mNum4x4Patches, 0x0458);
CHECK_OFFSET(cPS2BezierMan, m4x4Patches, 0x045C);
CHECK_OFFSET(cPS2BezierMan, mNum6x6Patches, 0x3C9C);
CHECK_OFFSET(cPS2BezierMan, m6x6Patches, 0x3CA0);
CHECK_OFFSET(cPS2BezierMan, mNum8x8Patches, 0x4A60);
CHECK_OFFSET(cPS2BezierMan, m8x8Patches, 0x4A64);
CHECK_OFFSET(cPS2BezierMan, mNumMixedPatches, 0x4D84);
CHECK_OFFSET(cPS2BezierMan, mMixedPatches, 0x4D88);
CHECK_OFFSET(cPS2BezierMan, mNumDeferredPatches, 0x5364);
CHECK_OFFSET(cPS2BezierMan, mDeferredPatches, 0x5368);
CHECK_OFFSET(cPS2BezierMan, unk_9C88, 0x9C88);
CHECK_SIZE(cPS2BezierMan, 0x9C90);
RETAIL_VTABLE_ALIAS("_vt$13cPS2BezierMan", "cPS2BezierMan_vtbl")

extern void* cPS2BezierMan_vtbl[16];

extern "C" void cPS2BezierMan_addShinePass(void* self, void* patch, void* obj, int type, char* progs, void* prog,
                                           unsigned int* handle);
void func_0038D660(void* self);

#endif /* RENDER_PS2BEZIERMAN_H */
