# cPS2DeferManager (include/render/bxps2deferman.h): where the names and the types come from

One instance, cPS2GraphicsMan::mpDeferMan. 0x6B100 bytes: cPS2GraphicsMan_Init's allocation "DEFER MAN". No base class and no
vtable. EA's file is source/render/bxps2deferman.cpp and .h (the preview's asserts, which also name the counters and their
limits). cDrawStateList is EA's name; the structs named tDefer* and tTextureUse are ours.

**Sources.** *[R]* retail's constructor and the allocation. *[P]* the July 2003 preview: its asserts, and its inline
functions Find. *[U]* how retail code uses the field. *[X]* the notes of andersfischernielsen/ssx3-decomp (guesses). A name
with no source given is ours.

| Struct | Offset | Member | Evidence |
|---|---|---|---|
| tDeferSubmit | 0x00 | `mDrawState` | [R] the ctor fills the texture ids with -1; [U] interned by Find (w[4], tex[2]) |
| tDeferSubmit | 0x14 | `mPacket` | [U] DMA packet start |
| tDeferSubmit | 0x18 | `mTail` | [U] DMA packet end |
| tDeferSubmit | 0x1C | `mViewIndex` | [U] index into mViewStates (sRmEntry_2DE8::mtxIndex; passed to Find1) |
| tDeferSubmit | 0x1E | `mContinuation` | [U] nonzero: continue the previous bucket |
| cDrawStateList | 0x00 | `mDrawState` | [R] ctor fills the texture ids with -1; [U] Find compares the 4 words + texture |
| cDrawStateList | 0x14 | `mpNext` | [U] the hash chain (mStateHash) cPS2DeferManager::Find walks |
| tDeferBucket | 0x00 | `mpState` | [P] Find(const cDrawStateList*, ...); [U] Find1 compares it |
| tDeferBucket | 0x04 | `mTexKey` | [P] cTexKey (passed by value; two shorts); [U] Find1 compares it |
| tDeferBucket | 0x08 | `mViewIndex` | [P] Find's int argument; [U] Find1 compares it (sRmNode::layer/mtxIndex) |
| tDeferBucket | 0x0C | `mPacket` | [U] tDeferBucket::appendPacket: first packet (0 = empty) |
| tDeferBucket | 0x10 | `mTail` | [U] tDeferBucket::appendPacket: last packet's end (the next packet is chained there) |
| tDeferBucket | 0x14 | `mLinked` | [U] cPS2DeferManager::bucketRecords: set for a continuation bucket (not hashed) |
| tDeferBucket | 0x18 | `mpLink` | [U] cPS2DeferManager::bucketRecords / cPS2DeferManager_buildDmaChains: the continuation chain |
| tDeferBucket | 0x1C | `mpNext` | [U] the hash chain (mBucketHash) Find1 walks |
| tDeferSortItem | 0x0 | `mKey` | [U] sDrawState_makeSortKey(state, texKey) |
| tDeferSortItem | 0x4 | `mpBucket` | [U] |
| tDeferViewState | 0x000 | `mWorld` | [U] copied (m0); [X] world |
| tDeferViewState | 0x040 | `mView` | [U] copied (m1); [X] view |
| tDeferViewState | 0x080 | `mWorldView` | [U] copied (m2); [X] worldView |
| tDeferViewState | 0x0C0 | `mGuardScale` | [U] copied (v0); [X] guardScale |
| tDeferViewState | 0x0D0 | `mGuardOffset` | [U] copied (v1); [X] guardOffset |
| tDeferViewState | 0x0E0 | `mViewProj` | [U] compared + copied (key0); [X] viewProj |
| tDeferViewState | 0x120 | `mWorldClip` | [U] compared + copied (key1); [X] worldClip |
| tDeferViewState | 0x160 | `mScreenScale` | [U] compared + copied (key2); [X] screenScale |
| tDeferViewState | 0x170 | `mScreenOffset` | [U] compared + copied (key3); [X] screenOffset |
| tDeferViewPort | 0x0 | `x` | [U] compared (a); the scissor register is made of it |
| tDeferViewPort | 0x2 | `y` | [U] compared (b); the scissor register is made of it |
| tDeferViewPort | 0x4 | `w` | [U] compared (c); the scissor register is made of it |
| tDeferViewPort | 0x6 | `h` | [U] compared (d); the scissor register is made of it |
| cPS2DeferManager | 0x00000 | `mNumSubmitDMA` | [P] "mNumSubmitDMA < kMaxSubmitDMA" reads the manager's first word; [U] cPS2DeferManager::resetFrame 0; cPS2DeferManager::bucketRecords loops over it |
| cPS2DeferManager | 0x00080 | `mSubmits` | [R] ctor (2600 records, stride 0x80); [U] cPS2DeferManager::bucketRecords (entries) |
| cPS2DeferManager | 0x51480 | `mUsedDrawStates` | [P] "mUsedDrawStates < kMaxDrawStates" in Find, "mUsedDrawStates == kMaxStaticStates" after the presets; [U] Find appends at it; cPS2DeferManager::resetFrame resets it to mNumStaticStates |
| cPS2DeferManager | 0x51484 | `mDrawStates` | [R] ctor (1024); [P] kMaxDrawStates 1024; [U] Find |
| cPS2DeferManager | 0x57484 | `mNumStaticStates` | [U] cPS2DeferManager::buildPresetStates 0, then the count after the 3 presets; cPS2DeferManager::resetFrame copies it to mUsedDrawStates |
| cPS2DeferManager | 0x57488 | `mpPresetStates` | (name ours) [U] cPS2DeferManager::buildPresetStates saves the three presets (blend modes 1/17, 1/2, then 5/3 with alpha sort 1); cPS2GraphicsMan_RenderModel picks [0], [2] or [1] by its flags (& 0x660000: 0 or 0x600000, 0x20000, 0x200000) |
| cPS2DeferManager | 0x57494 | `mUsedStates` | [P] "mUsedStates < kMaxStates" (preview kMaxStates 2048) after a failed bucket Find; [U] cPS2DeferManager::resetFrame 0; cPS2DeferManager::bucketRecords appends at it (nNodes) |
| cPS2DeferManager | 0x57498 | `mBuckets` | [R] ctor (2048 empty ctors); [U] cPS2DeferManager::bucketRecords (nodes) |
| cPS2DeferManager | 0x674A0 | `mStateHash` | [U] Find walks bucket [hash]; cPS2DeferManager::resetFrame invalidates/clears it |
| cPS2DeferManager | 0x678A0 | `mBucketHash` | [U] Find1 walks bucket [hash]; cPS2DeferManager::bucketRecords pushes; cPS2DeferManager::resetFrame clears |
| cPS2DeferManager | 0x67CA0 | `mpLastBucket` | [U] cPS2DeferManager::bucketRecords: the previous bucket (continuations chain to it) |
| cPS2DeferManager | 0x67CA4 | `mNumSortItems` | [P] "length <= kMaxSortElements"; [U] cPS2DeferManager::resetFrame 0; cPS2DeferManager::bucketRecords appends; cPS2DeferManager::sortItems sorts that many; cPS2DeferManager_buildDmaChains walks them |
| cPS2DeferManager | 0x67CA8 | `mSortItems` | [P] kMaxSortElements 1024; [U] cPS2DeferManager::sortItems (src), cPS2DeferManager_buildDmaChains |
| cPS2DeferManager | 0x69CA8 | `mCurrentState` | [R] ctor (texture ids -1); [U] cPS2DeferManager::resetFrame = sDrawState::s_defaultDrawState; cPS2DeferManager::setCurrentState copies one in; cPS2DeferManager_writeStateChange reads it |
| cPS2DeferManager | 0x69CC0 | `mActiveViewIndex` | (name ours) [U] the active view state: cPS2DeferManager::resetFrame -1; cPS2DeferManager_findOrAddViewState sets the index it found or added; the submitters store it as tDeferSubmit::mViewIndex |
| cPS2DeferManager | 0x69CC4 | `mActivePortIndex` | [P] "mActivePortIndex >= 0" (the word after the view index); [U] cPS2DeferManager::resetFrame -1; cPS2DeferManager_findOrAddScissor sets it |
| cPS2DeferManager | 0x69CC8 | `mIndexView` | [P] "mIndexView < kMaxNumViewState"; [U] cPS2DeferManager::resetFrame 0; cPS2DeferManager_findOrAddViewState appends at it |
| cPS2DeferManager | 0x69CD0 | `mViewStates` | [R] ctor (12 empty ctors); [U] cPS2DeferManager_findOrAddViewState (entries) |
| cPS2DeferManager | 0x6AED0 | `mIndexPort` | [P] "mIndexPort < kMaxNumViewPort"; [U] cPS2DeferManager::resetFrame 0; cPS2DeferManager_findOrAddScissor appends at it |
| cPS2DeferManager | 0x6AED4 | `mViewPorts` | [P] kMaxNumViewPort 64; [U] cPS2DeferManager_findOrAddScissor (keys), cPS2DeferManager_writeStateChange |
