# cPS2BezierMan (include/render/ps2bezierman.h): where the names and the types come from

One instance, cBezierMan::TheBezierMan (cBezierMan's constructor stores it, its destructor clears it). 0x9C90 bytes:
cBezierMan_construct's allocation "PS2BezierMan". cPS2BezierMan is On Tour's name for its PSP class; its virtual functions
have the order of On Tour's cBezierMan. The three grids are named after the lists m4x4Patches, m6x6Patches and m8x8Patches.

**Sources.** *[R]* retail's constructor, Init and the allocation. *[P]* the July 2003 preview. *[U]* how retail code uses the
field. *[O]* SSX On Tour's debug data. A name with no source given is ours.

| Struct | Offset | Member | Evidence |
|---|---|---|---|
| tBezierPatchEntry | 0x0 | `mpPatch` | [U] |
| tBezierPatchEntry | 0x4 | `mClip` | (name ours) [O] AddPatch's bool clip argument (On Tour's AddPatch); [U] cPS2BezierMan::AddPatch stores it; the draw paths index a table with it (tbl + mClip * 8) |
| tBezierPatchEntry | 0x8 | `mLod` | [U] 0, 1 or 2 |
| tBezierPatchEntry | 0xC | `mCacheRecord` | (name ours) [U] cPS2BezierMan::AddPatch copies the patch record's m_sCacheRecord[mLod] (sh); cBezierCache::markPatchesUsed reads it (lh), -1 = none |
| tBezierMixedPatchEntry | 0x10 | `mEdgeLods` | [U] ePatchGrid each |
| tBezierDeferredPatch | 0x0 | `mTextures` | [U] the patch record's m_sTextures[0] / [1] |
| tBezierDeferredPatch | 0x4 | `mLod` | [U] the list's ePatchLod |
| tBezierDeferredPatch | 0x8 | `mVifAddr` | [U] the cached packet's VIF address (mVifCachePos[mLod] + sub * 256) |
| tBezierDeferredPatch | 0xC | `mpEntry` | [U] the queued entry (DrawPatches reads its mClip) |
| cPS2BezierMan | 0x0010 | `mPatchCache` | [R] cBezierCache::cBezierCache / cBezierCache::allocateCaches(this + 0x10, 900, 220, 140, ...) in the ctor and Init, cBezierCache::clearRecords in Reset (render/beziercache.h; cPS2BezierMan::GetBezST reads this + 0x1A0 = mPatchCache.mBasis, cPS2BezierMan::GetBezdST this + 0x320 = mPatchCache.mDBasis) |
| cPS2BezierMan | 0x033C | `mNearLODcm` | [O]; [R] Init = 3000.0; [U] slots 5 / 7 |
| cPS2BezierMan | 0x0340 | `mFarLODcm` | [O]; [R] Init = 15000.0; [U] slots 6 / 8 |
| cPS2BezierMan | 0x0344 | `mWireModeEnabled` | [O] bool (a word); [R] Init = 1; [U] slots 10 / 13 |
| cPS2BezierMan | 0x0348 | `mBasePassEnabled` | [O] bool (a word; On Tour order); [R] Init = 1 |
| cPS2BezierMan | 0x034C | `mLightMapsEnabled` | [O] bool (a word); [R] Init = 1; [U] slots 11 / 14 |
| cPS2BezierMan | 0x0350 | `mShadowsEnabled` | [O] bool (a word); [R] Init = 1; [U] slots 12 / 15 |
| cPS2BezierMan | 0x0354 | `mLmapStart` | [U] SetLmapStart (slot 9, cPS2BezierMan::SetLmapStart); [R] Init = 0 |
| cPS2BezierMan | 0x0358 | `unk_0358` | [R] Init = 8.0 |
| cPS2BezierMan | 0x0360 | `mShineMatrix` | (name ours) [U] DrawPatches: cPS2BezierMan_shineBaseMatrix times the camera-position rotation; cPS2BezierMan::addShinePass uploads it |
| cPS2BezierMan | 0x03E0 | `mSparkleMatrix` | (name ours) [U] DrawPatches: identity rotated about X, Y and Z by the camera position (cDetailSystem_m_SpinScale); addSnowSparklePass uploads it |
| cPS2BezierMan | 0x0420 | `mSparkleColour` | (name ours) [U] DrawPatches = 128 each; addSnowSparklePass uploads it and the next quadword (the sizes and the count) |
| cPS2BezierMan | 0x0430 | `mSparkleSize` | (name ours) [U] DrawPatches = cDetailSystem_m_PS2SparkleSize |
| cPS2BezierMan | 0x0434 | `mSparkleMinSize` | (name ours) [U] DrawPatches = cDetailSystem_m_PS2MinSparkleSize |
| cPS2BezierMan | 0x0438 | `mSparkleMaxSize` | (name ours) [U] DrawPatches = cDetailSystem_m_PS2MaxSparkleSize |
| cPS2BezierMan | 0x043C | `mSparkleCount` | (name ours) [U] addSnowSparklePass: the patch's sparkle count |
| cPS2BezierMan | 0x0440 | `mVifCache` | [R] Init: new(0x38400, "4x4VifCache"), new(0xDC00, "6x6VifCache"), new(0x8C00, "8x8VifCache"); [U] Purge frees them |
| cPS2BezierMan | 0x044C | `mVifCachePos` | [R] Init copies mVifCache; [U] cPS2BezierMan::GetVifCache returns mVifCachePos[i] + (n << 8) |
| cPS2BezierMan | 0x0458 | `mNum4x4Patches` | [U] ClearPatches = 0; cPS2BezierMan::AddPatch appends (limit 900) |
| cPS2BezierMan | 0x045C | `m4x4Patches` | [U] cPS2BezierMan::AddPatch (lod 4) |
| cPS2BezierMan | 0x3C9C | `mNum6x6Patches` | [U] ClearPatches = 0; cPS2BezierMan::AddPatch appends (limit 220) |
| cPS2BezierMan | 0x3CA0 | `m6x6Patches` | [U] cPS2BezierMan::AddPatch (lod 6) |
| cPS2BezierMan | 0x4A60 | `mNum8x8Patches` | [U] ClearPatches = 0; cPS2BezierMan::AddPatch appends (limit 50) |
| cPS2BezierMan | 0x4A64 | `m8x8Patches` | [U] cPS2BezierMan::AddPatch (lod 8) |
| cPS2BezierMan | 0x4D84 | `mNumMixedPatches` | [U] ClearPatches = 0; cPS2BezierMan::AddPatch appends (limit 75) |
| cPS2BezierMan | 0x4D88 | `mMixedPatches` | [U] cPS2BezierMan::AddPatch (edges differ) |
| cPS2BezierMan | 0x5364 | `mNumDeferredPatches` | (name ours) [U] DrawPatches = 0, then draws them; emitUniformPatch appends |
| cPS2BezierMan | 0x5368 | `mDeferredPatches` | (name ours) [U] emitUniformPatch / DrawPatches; room for the three uniform lists (900 + 220 + 50) |
