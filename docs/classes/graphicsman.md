# cPS2GraphicsMan (include/render/ps2graphicsman.h): where the names and the types come from

The PS2 renderer, one instance (cGraphicsMan::TheGraphicsMan, stored by cGraphicsMan's constructor; GrMan is a second
pointer to it). 0x75E0 bytes: cGraphicsMan_construct's allocation. cGraphicsMan's data is 0x0 to 0x10D8, then the vtable
pointer. EA's files, by the preview's asserts: source/render/graphicsman.cpp and .h, ps2graphicsman.cpp and .h.

**Sources.** *[R]* retail's constructors, cPS2GraphicsMan_Init and the allocation. *[P]* the July 2003 preview: its
accessors, matched to retail's by their shape and order, and its asserts. *[U]* how retail code uses the field. *[O]*
SSX On Tour's debug data (cGraphicsMan has retail's order; cPSPGraphicsMan is another platform's class). *[X]* the notes of
andersfischernielsen/ssx3-decomp (guesses, taken where retail code agrees). A name with no source given is ours.

| Struct | Offset | Member | Evidence |
|---|---|---|---|
| tDisplayMode | 0x00 | `m_name` | [O] char m_name[64]; [U] GetDisplayModeName returns the record's start ([O] const char* GetDisplayModeName(int mode)) |
| tDisplayMode | 0x40 | `unk_040` | no retail access seen |
| tDisplayMode | 0x80 | `mDisplayWidth` | (name ours) [U] SetDisplayMode1 passes it to cPS2GraphicsMan::applyDisplayMode, which stores it as the display width (+0x5A54) and picks MAGH from it (256 / 320 / 384 / 512 / 640) |
| tDisplayMode | 0x84 | `mDisplayHeight` | (name ours) [U] SetDisplayMode1 -> cPS2GraphicsMan::applyDisplayMode: the display height (+0x5A58) |
| tDisplayMode | 0x88 | `mFrameWidth` | (name ours) [P] GetScreenWidth; [U] GetDisplayMode matches the width; cPS2GraphicsMan::applyDisplayMode stores it in mFBWidth |
| tDisplayMode | 0x8C | `mFrameHeight` | (name ours) [P] GetScreenHeight; [U] GetDisplayMode matches the height; cPS2GraphicsMan::applyDisplayMode stores it in mFBHeight |
| tDisplayMode | 0x90 | `mDisplayPSM` | (name ours) [U] the display pixel format (GetDisplayMode: 32 -> 0, 24 -> 1, 16 -> 2); cPS2GraphicsMan::applyDisplayMode stores it at +0x5A38 |
| tDisplayMode | 0x94 | `mFramePSM` | (name ours) [U] the frame-buffer pixel format (GetDisplayMode); cPS2GraphicsMan::applyDisplayMode stores it in mCurrentFBFormat |
| tDisplayMode | 0x98 | `mZBufferPSM` | (name ours) [U] the z-buffer format (GetDisplayMode: 49 = PSMZ24); cPS2GraphicsMan::applyDisplayMode stores it in mCurrentZBFormat |
| tDisplayMode | 0x9C | `mInterlace` | (name ours) [U] SetDisplayMode1 passes it and its inverse to cPS2GraphicsMan::applyDisplayMode (+0x5A44 / +0x5A46; [X] interlace / ffmd) |
| tDisplayMode | 0xA0 | `mDTV` | (name ours) [U] the mode id GetDisplayMode matches; SetDisplayMode1's last argument, which cPS2GraphicsMan::applyDisplayMode stores at +0x5A4C (the accessor cPS2GraphicsMan_GetDTV returns it) |
| tTVDisplayFormat | 0x00 | `mDisplayFormat` | [O] GMDisplayFormat |
| tTVDisplayFormat | 0x04 | `mfTVYOffset` | [O] |
| tTVDisplayFormat | 0x08 | `mfTVYScale` | [O] |
| tTVDisplayFormat | 0x0C | `mfXAspectAdjust` | [O] |
| tTVDisplayFormat | 0x10 | `mfYAspectAdjust` | [O] |
| tProjTexInfo | 0x00 | `mShdwProjPos` | [U] cPS2GraphicsMan::AddProjectiveTexture (first argument) |
| tProjTexInfo | 0x10 | `mShdwClipMat` | [U] cPS2GraphicsMan::AddProjectiveTexture (second argument); passed to slot 93 by cPS2GraphicsMan::CheckProjectiveTexturesHits |
| tProjTexInfo | 0x50 | `mShdwProjMat` | [U] cPS2GraphicsMan::AddProjectiveTexture (third argument) |
| tProjTexInfo | 0x90 | `mShdwIntensity` | (name ours, On Tour's argument name) [U] cPS2GraphicsMan::AddProjectiveTexture (On Tour AddProjectiveTexture(pos, clipMat, projMat, intensity, texid)): the intensity |
| tProjTexInfo | 0x94 | `mShdwTexID` | [U] cPS2GraphicsMan::AddProjectiveTexture (int argument) |
| sViewportStack | 0x000 | `mWindow` | (name ours) [U] cPS2GraphicsMan::SetViewportWindow stores, cPS2GraphicsMan::GetViewportWindow reads, the projections read the viewport x, y, w, h |
| sViewportStack | 0x010 | `mProjParams` | (name ours) [U] cPS2GraphicsMan::SetViewportPerspective stores zNear, zFar, fov, cPS2GraphicsMan::SetViewportOrthographic zNear and zFar; cPS2GraphicsMan::GetViewportPerspective reads them |
| sViewportStack | 0x01C | `mZBias` | (name ours) [U] cPS2GraphicsMan::SetViewportZBias stores the depth offset, cPS2GraphicsMan::SetViewportPerspective adds it to the screen z offset; [R] Init zeroes entry 0 |
| sViewportStack | 0x020 | `mProjectionType` | (name ours) [U] cPS2GraphicsMan::SetViewportPerspective stores 0, cPS2GraphicsMan::SetViewportOrthographic 1; [X] projection type |
| sViewportStack | 0x024 | `mPerspFar` | (name ours) [U] PushViewport's copy of cPS2GraphicsMan::mPerspFar |
| sViewportStack | 0x028 | `mPerspFov` | (name ours) [U] PushViewport's copy of cPS2GraphicsMan::mPerspFov |
| sViewportStack | 0x02C | `mSortZFar` | (name ours) [U] PushViewport's copy of cPS2GraphicsMan::mSortZFar |
| sViewportStack | 0x030 | `mClipMin` | (name ours) [U] PushViewport's copy of cPS2GraphicsMan::mClipMin |
| sViewportStack | 0x040 | `mClipMax` | (name ours) [U] PushViewport's copy of cPS2GraphicsMan::mClipMax |
| sViewportStack | 0x050 | `mSortZScale` | (name ours) [U] PushViewport's copy of cPS2GraphicsMan::mSortZScale |
| sViewportStack | 0x060 | `mScreenMatrix` | [U] copy of mScreenMatrix |
| sViewportStack | 0x0A0 | `mWorld` | [U] copy of mWorld |
| sViewportStack | 0x0E0 | `mView` | [U] copy of mView |
| sViewportStack | 0x120 | `mGuardBandMatrix` | [U] copy of mGuardBandMatrix |
| sViewportStack | 0x160 | `mGuardScale` | [U] copy of mGuardScale |
| sViewportStack | 0x170 | `mGuardOffset` | [U] copy of mGuardOffset |
| sViewportStack | 0x180 | `mViewProj` | [U] copy of mViewProj |
| sViewportStack | 0x1C0 | `mNetMatrix` | [U] copy of mNetMatrix |
| sViewportStack | 0x200 | `mScreenScale` | [U] copy of mScreenScale |
| sViewportStack | 0x210 | `mScreenOffset` | [U] copy of mScreenOffset |
| sViewportStack | 0x220 | `mScissor` | [U] copy of mScissor |
| sViewportStack | 0x228 | `mDeferScissorIndex` | [U] the DeferMan's scissor index (+0x69CC4); -1 = re-register |
| cPS2GraphicsMan | 0x10DC | `mViewportDepth` | [U] index into mViewportStack (cPS2GraphicsMan::PushViewport/cPS2GraphicsMan::PopViewport); [X] viewDepth |
| cPS2GraphicsMan | 0x10E0 | `mViewStack` | [R] ctor's first array loop (12); [U] PushView/PopView step 0x40 |
| cPS2GraphicsMan | 0x13E0 | `mViewStackIdx` | [P] asserts "mViewStackIdx < kViewMatrixStackSize", "mViewStackIdx > 0"; [U] PushView (cPS2GraphicsMan::PushView) +1, PopView -1; [X] matrixDepth |
| cPS2GraphicsMan | 0x13E4 | `mCurrentView` | [P] GetView; [R] Init points it at mViewStack |
| cPS2GraphicsMan | 0x13E8 | `mpScratchpad` | [R] Init stores 0x70000000; [X] spad |
| cPS2GraphicsMan | 0x13EC | `mNumShdw` | [P] assert "Index < mNumShdw"; GetNumProjTextures / ClearProjTextures |
| cPS2GraphicsMan | 0x13F0 | `mProjTextures` | [P] GetProjTexInfo; [R] ctor's second array loop (8) |
| cPS2GraphicsMan | 0x18F0 | `mpDeferMan` | [P] GetDeferMan (cPS2GraphicsMan::GetDeferMan); [X] "DEFER MAN" (0x6B100) |
| cPS2GraphicsMan | 0x18F4 | `mTexMan` | [P] asserts "mTexMan->GetTextureWidth(iTexId) == ..."; GetTextureMan (cPS2GraphicsMan::GetTextureMan); [X] "TEX MAN" (0x6740) |
| cPS2GraphicsMan | 0x18F8 | `mTextureUploaded` | (name ours) [U] per texture id, the table in use: cPS2GraphicsMan::PlatformUploadTextures copies mTextureAdded into it, cPS2GraphicsMan::PlatformPurgeTextures removes each non-zero one, cPS2GraphicsMan::RemoveTexture clears it |
| cPS2GraphicsMan | 0x3838 | `mTextureAdded` | (name ours) [U] per texture id, the staged table: cPS2GraphicsMan::AddTexture1 sets 1 after creating it, cPS2GraphicsMan::InitTextures clears it |
| cPS2GraphicsMan | 0x5780 | `mWorld` | [X] world (copy of *mCurrentView); [U] cPS2GraphicsMan::PopViewport restores it |
| cPS2GraphicsMan | 0x57C0 | `mView` | [X] view; [U] cPS2GraphicsMan::SetViewportPerspective / cPS2GraphicsMan::SetViewportOrthographic build it |
| cPS2GraphicsMan | 0x5800 | `mGuardBandMatrix` | [P] GetGuardBandMatrix returns its address (cPS2GraphicsMan_GetGuardBandMatrix) |
| cPS2GraphicsMan | 0x5840 | `mGuardScale` | [X] guardScale (uploaded to VU1) |
| cPS2GraphicsMan | 0x5850 | `mGuardOffset` | [X] guardOffset |
| cPS2GraphicsMan | 0x5860 | `mViewProj` | [X] viewProj |
| cPS2GraphicsMan | 0x58A0 | `mNetMatrix` | [P] GetNetMatrix copies it after updateNetMat (cPS2GraphicsMan_GetNetMatrix) |
| cPS2GraphicsMan | 0x58E0 | `mScreenScale` | [X] screenScale |
| cPS2GraphicsMan | 0x58F0 | `mScreenOffset` | [X] screenOffset |
| cPS2GraphicsMan | 0x5900 | `mScissor` | [X] scissor x, y, w, h; [U] cPS2GraphicsMan::setClippedScissor, func_0036B158 |
| cPS2GraphicsMan | 0x5908 | `mPerspFov` | (name ours) [U] cPS2GraphicsMan::SetViewportPerspective stores its fov; saved by cPS2GraphicsMan::PushViewport; [X] fovOrAspect? |
| cPS2GraphicsMan | 0x590C | `mPerspFar` | (name ours) [U] cPS2GraphicsMan::SetViewportPerspective stores its zFar; saved by cPS2GraphicsMan::PushViewport |
| cPS2GraphicsMan | 0x5910 | `mSortZFar` | (name ours) [U] both projections set 40000, the depth range of the sort keys (mSortZScale.w = 1023 / it); saved by cPS2GraphicsMan::PushViewport; [X] far |
| cPS2GraphicsMan | 0x5920 | `mSortZScale` | (name ours) [U] both projections set (1023, 0, 0, 1023 / 40000); cPS2GraphicsMan::CalcSortZ scales w by .w and clamps it to 0...x; saved by cPS2GraphicsMan::PushViewport |
| cPS2GraphicsMan | 0x5930 | `mViewScreenMatrix` | (name ours) [R] ctor's third array loop (2); [U] per view: cPS2GraphicsMan::RenderFullScreenEffects copies mScreenMatrix into [view], func_0036A428 reads it; [X] viewMatrices |
| cPS2GraphicsMan | 0x59B0 | `mViewScissor` | (name ours) [R] ctor's fourth array loop (2); [U] per view: cPS2GraphicsMan::RenderFullScreenEffects copies mScissor into [view]; func_0036B158 / cPS2GraphicsMan::queueLightGlowPass draw over it |
| cPS2GraphicsMan | 0x59C0 | `mNumViews` | (name ours) [U] cPS2GraphicsMan::RenderFullScreenEffects sets view + 1; accessor cPS2GraphicsMan::getNumViews; cPS2DeferManager::buildDmaChains and cRailModifier's split-screen loops run over it; [X] numViews (split screen) |
| cPS2GraphicsMan | 0x59C4 | `NumDisplayModes` | [O] cPSPGraphicsMan; [P] GetNumDisplayModes (cPS2GraphicsMan::GetNumDisplayModes) |
| cPS2GraphicsMan | 0x59C8 | `CurrentDisplayMode` | [O]; [P] GetDisplayMode (cPS2GraphicsMan::GetDisplayMode1); [R] Init stores -1 |
| cPS2GraphicsMan | 0x59CC | `DisplayModes` | [O]; [P] GetScreenWidth/Height read [CurrentDisplayMode] (0xA4 each) |
| cPS2GraphicsMan | 0x59D0 | `mDither` | (name ours) [R] Init; [U] cPS2GraphicsMan::applyDisplayMode sets 1 for a 16-bit display format, cPS2GraphicsMan::flipDisplayBuffers sends it as DTHE; [X] dither |
| cPS2GraphicsMan | 0x59E0 | `mDitherMatrix` | (name ours; 64-bit: EE long) [U] cPS2GraphicsMan::setDitherMatrix packs the 4 x 4 dither matrix into it (ld/sd), cPS2GraphicsMan::flipDisplayBuffers sends it as DIMX; [X] dimx |
| cPS2GraphicsMan | 0x59E8 | `mFilterEnabled` | [P] EnableFilter/DisableFilter (cPS2GraphicsMan::EnableFilter/cPS2GraphicsMan::DisableFilter); [X] blitToDisplay |
| cPS2GraphicsMan | 0x59EC | `mBrightnessColour` | (name ours) [U] cPS2GraphicsMan::setBrightnessColour sets r, g, b (0..128), cPS2GraphicsMan_getBrightnessColour returns them, cPS2GraphicsMan::flipDisplayBuffers colours the filter pass with them; [X] brightness r, g, b |
| cPS2GraphicsMan | 0x59F8 | `mScreenAlpha` | (name ours) [U] cPS2GraphicsMan::setScreenFade sets (1 - fade) * 128, cPS2GraphicsMan::getScreenFade returns the fade, cPS2GraphicsMan::flipDisplayBuffers blends the filter pass with it; [X] alpha |
| cPS2GraphicsMan | 0x59FC | `mScreenBrightness` | [P] Get/SetScreenBrightness (cPS2GraphicsMan::GetScreenBrightness/cPS2GraphicsMan::SetScreenBrightness) |
| cPS2GraphicsMan | 0x5A00 | `mVifCursor` | [X] vifCursor; [U] draw slots append packets here |
| cPS2GraphicsMan | 0x5A04 | `mVifHalfStart` | [X]; [R] Init |
| cPS2GraphicsMan | 0x5A08 | `mpVifBuffRaw` | [X]; [R] Init: operator new(0x199940, "VifBuff") |
| cPS2GraphicsMan | 0x5A0C | `mVifBuffBase` | [X]; [R] Init: raw rounded up to 128 |
| cPS2GraphicsMan | 0x5A10 | `mBuildIndex` | [X]; [U] cPS2GraphicsMan::claimBuildBuffer |
| cPS2GraphicsMan | 0x5A14 | `mGifCursor` | [X] |
| cPS2GraphicsMan | 0x5A18 | `mGifHalfStart` | [X] |
| cPS2GraphicsMan | 0x5A1C | `mpGifBuffRaw` | [X]; [R] Init: operator new(0x4CC40, "GifBuff") |
| cPS2GraphicsMan | 0x5A20 | `mGifBuffBase` | [X] |
| cPS2GraphicsMan | 0x5A24 | `mGifBuildIndex` | [X] |
| cPS2GraphicsMan | 0x5A28 | `mStripPacketStart` | (name ours) [U] cPS2GraphicsMan::beginTriStripPacket keeps the strip packet's start (mVifCursor) here, cPS2GraphicsMan::endTriStripPacket queues the packet from it and clears it |
| cPS2GraphicsMan | 0x5A2C | `mStripCursor` | (name ours) [U] the strip packet's write cursor: cPS2GraphicsMan::beginTriStripPacket writes the headers through it, cPS2GraphicsMan::endTriStripPacket ends the packet there and clears it |
| cPS2GraphicsMan | 0x5A30 | `mFBWidth` | [X] fbWidth; [U] cPS2GraphicsMan::applyDisplayMode (SetDisplayMode) |
| cPS2GraphicsMan | 0x5A34 | `mFBHeight` | [X] fbHeight |
| cPS2GraphicsMan | 0x5A38 | `mDisplayFormat` | (name ours) [U] cPS2GraphicsMan::applyDisplayMode stores the display buffer's pixel format, cPS2GraphicsMan::flipDisplayBuffers sends it in DISPFB1; [X] displayPsm |
| cPS2GraphicsMan | 0x5A3C | `mCurrentFBFormat` | [P] GetCurrentFBFormat / GetPSMFormat (cPS2GraphicsMan::GetCurrentFBFormat, cPS2GraphicsMan::GetPSMFormat) |
| cPS2GraphicsMan | 0x5A40 | `mCurrentZBFormat` | [P] GetCurrentZBFormat (cPS2GraphicsMan::GetCurrentZBFormat; layout_xlate "seen") |
| cPS2GraphicsMan | 0x5A44 | `mInterlace` | (name ours) [U] cPS2GraphicsMan::applyDisplayMode / cPS2GraphicsMan::flipDisplayBuffers: SMODE2.INT; [X] interlace |
| cPS2GraphicsMan | 0x5A46 | `mFieldMode` | (name ours) [U] cPS2GraphicsMan::applyDisplayMode / cPS2GraphicsMan::flipDisplayBuffers: SMODE2.FFMD; [X] ffmd |
| cPS2GraphicsMan | 0x5A48 | `mOutputMode` | (name ours) [U] cPS2GraphicsMan::applyDisplayMode stores 2, the sceGsResetGraph mode; [X] omode |
| cPS2GraphicsMan | 0x5A4C | `mDTV` | (name ours) [U] accessor cPS2GraphicsMan_GetDTV ([O] GetDTV); cPS2GraphicsMan::applyDisplayMode stores tDisplayMode::mDTV; [X] progressive |
| cPS2GraphicsMan | 0x5A50 | `mFrameBufferWidth` | [P] GetFrameBufferWidth (cPS2GraphicsMan::GetFrameBufferWidth, by position; shift +0xC30); [X] fbw |
| cPS2GraphicsMan | 0x5A54 | `mDisplayWidth` | (name ours) [U] cPS2GraphicsMan::applyDisplayMode: the display width; [X] dispWidth |
| cPS2GraphicsMan | 0x5A58 | `mDisplayHeight` | (name ours) [U] cPS2GraphicsMan::applyDisplayMode: the display height; [X] dispHeight |
| cPS2GraphicsMan | 0x5A5C | `mDisplayBufferWidth` | (name ours) [U] accessor cPS2GraphicsMan::getDisplayBufferWidth; cPS2GraphicsMan::applyDisplayMode: the display width in 64-pixel units (DISPFB1.FBW); [X] dispFbw |
| cPS2GraphicsMan | 0x5A60 | `mMagV` | (name ours) [U] DISPLAY1.MAGV (cPS2GraphicsMan::applyDisplayMode clears it); [X] magv |
| cPS2GraphicsMan | 0x5A64 | `mMagH` | (name ours) [U] DISPLAY1.MAGH, from the display width; [X] magh |
| cPS2GraphicsMan | 0x5A68 | `mDisplayPages` | (name ours) [U] cPS2GraphicsMan::applyDisplayMode: the display buffer's VRAM pages; [X] displayPages |
| cPS2GraphicsMan | 0x5A6C | `mDrawPages` | (name ours) [U] cPS2GraphicsMan::applyDisplayMode: the draw buffer's VRAM pages; [X] drawPages |
| cPS2GraphicsMan | 0x5A70 | `mZBufferPages` | (name ours) [U] cPS2GraphicsMan::applyDisplayMode: the z buffer's VRAM pages; [X] zPages |
| cPS2GraphicsMan | 0x5A74 | `mCurrentFrameCount` | [P] getCurrentFrameCount (cPS2GraphicsMan::getCurrentFrameCount); [X] vsyncFlipCount |
| cPS2GraphicsMan | 0x5A78 | `mDrawBufferPage` | (name ours) [U] cPS2GraphicsMan::applyDisplayMode allocates it with mDrawPages; cPS2GraphicsMan::flipDisplayBuffers draws into it (and shows mDisplayBufferPage) with the filter on, else swaps the two every frame; [X] fbp0 |
| cPS2GraphicsMan | 0x5A7C | `mDisplayBufferPage` | (name ours) [U] cPS2GraphicsMan::applyDisplayMode allocates it with mDisplayPages; [X] fbp1 |
| cPS2GraphicsMan | 0x5A80 | `mCurrentZBufferPage` | [P] GetCurrentZBufferPage (cPS2GraphicsMan::GetCurrentZBufferPage) |
| cPS2GraphicsMan | 0x5A84 | `mCurrentFrameBufferPage` | [P] GetCurrentFrameBufferPage (cPS2GraphicsMan::GetCurrentFrameBufferPage) |
| cPS2GraphicsMan | 0x5A88 | `mDisplayBufferAddress` | [P] GetDisplayBufferAddress (cPS2GraphicsMan::GetDisplayBufferAddress) |
| cPS2GraphicsMan | 0x5A8C | `mKickState` | [X] kickState; [U] the DMA kick thread and IRQ handlers |
| cPS2GraphicsMan | 0x5A90 | `mBufState` | [X] bufState |
| cPS2GraphicsMan | 0x5A98 | `mInFlightIndex` | [X] |
| cPS2GraphicsMan | 0x5A9C | `mInFlightVif2` | [X] |
| cPS2GraphicsMan | 0x5AA0 | `mInFlightGif2` | [X] |
| cPS2GraphicsMan | 0x5AA4 | `mQueuedIndex` | [X] |
| cPS2GraphicsMan | 0x5AA8 | `mQueuedVif1` | [X] |
| cPS2GraphicsMan | 0x5AAC | `mQueuedVif2` | [X] |
| cPS2GraphicsMan | 0x5AB0 | `mQueuedGif1` | [X] |
| cPS2GraphicsMan | 0x5AB4 | `mQueuedGif2` | [X] |
| cPS2GraphicsMan | 0x5AB8 | `mMinFlipWait` | [P] SetMinFlipWait (cPS2GraphicsMan::SetMinFlipWait; layout_xlate "seen"); [X] vblanksPerFlip |
| cPS2GraphicsMan | 0x5ABC | `mVblankCounter` | [X]; [U] cPS2GraphicsMan::handleVblank |
| cPS2GraphicsMan | 0x5AC0 | `mIntcHandlerId` | [X]; [U] cPS2GraphicsMan::Purge (vtable slot 3) removes it |
| cPS2GraphicsMan | 0x5AC4 | `mDmacHandlerId` | [X]; [U] ditto |
| cPS2GraphicsMan | 0x5AC8 | `mKickSema` | [X]; [U] ditto |
| cPS2GraphicsMan | 0x5ACC | `mQueueMutex` | [X]; [U] ditto |
| cPS2GraphicsMan | 0x5AD0 | `mKickThreadId` | [X]; [U] ditto |
| cPS2GraphicsMan | 0x5AE0 | `mKickThreadStack` | [X]; [R] Init passes self + 0x5AE0 |
| cPS2GraphicsMan | 0x6AE0 | `mClearColour` | [U] cPS2GraphicsMan::SetScreenClearColour (slot 15, [X] SetClearColor) stores it |
| cPS2GraphicsMan | 0x6AF0 | `mScreenMatrix` | [X] screenMatrix (clip -> GS coordinates) |
| cPS2GraphicsMan | 0x6B30 | `mScreenWorld` | [X] screenWorld; [U] the draw slots load it |
| cPS2GraphicsMan | 0x6B70 | `mClipMin` | (name ours) [U] the screen clip bounds' minimum (x, y, z at the near plane, 1 / zNear), set by both projections; cPS2GraphicsMan::GetOutCode / projOutCode test against it; saved by cPS2GraphicsMan::PushViewport; [X] screenOffset4 |
| cPS2GraphicsMan | 0x6B80 | `mClipMax` | (name ours) [U] the screen clip bounds' maximum (x + w, y + h, z at the far plane, 1 / zFar), set by both projections; cPS2GraphicsMan::GetOutCode tests against it; saved by cPS2GraphicsMan::PushViewport |
| cPS2GraphicsMan | 0x6B90 | `mMatricesValid` | [P] updateNetMat recomputes when 0; [U] PopView clears it; [X] matricesValid |
| cPS2GraphicsMan | 0x6B94 | `mTVDisplayFormat` | [P] GetTVDisplayFormat returns its address (cPS2GraphicsMan::GetTVDisplayFormat) |
| cPS2GraphicsMan | 0x6BB0 | `mIrradianceInfo` | [P] Get/SetIrradiance (tIrradianceInfo, copied as 10 qwords) |
| cPS2GraphicsMan | 0x6C50 | `unk_6C50` | [R] Init zeroes it |
| cPS2GraphicsMan | 0x6C54 | `unk_6C54` | [R] Init zeroes them |
| cPS2GraphicsMan | 0x6C64 | `mDepthFogEntries` | (name ours) [U] per-view depth-fog entries, 0x20 each (cPS2GraphicsMan::copyDepthFog, func_0036A428, writeFogBlend) |
| cPS2GraphicsMan | 0x6CA4 | `mScreenTint` | name ours: [U] per-view screen-tint entries (colour r, g, b, fill r, g, b): cPS2GraphicsMan::copyScreenTint writes cScreenTint_m_ColourR .. m_FillB at +0x6CA4 + view * 0x18; cPS2GraphicsMan::queueScreenTintPass reads the six floats (skips the neutral 1, 1, 1 / 0, 0, 0) |
| cPS2GraphicsMan | 0x6CD4 | `mLightGlow` | name ours: [U] per-view light-glow (bloom) parameters: cPS2GraphicsMan::copyLightGlow writes the seven cLightGlow_m_PS2* tweaks at +0x6CD4 + view * 28; cPS2GraphicsMan::queueLightGlowPass reads them |
| cPS2GraphicsMan | 0x6D0C | `mPhase2Callback` | [X] phase2Callback; [U] cPS2GraphicsMan::SetLensFXCallBack sets, cPS2GraphicsMan::runDmaKickThread calls |
| cPS2GraphicsMan | 0x6D10 | `mPhase2CallbackArg` | [X] |
| cPS2GraphicsMan | 0x6D14 | `mShinyBoarder` | [P] SetShinyBoarder (cPS2GraphicsMan::SetShinyBoarder) bool |
| cPS2GraphicsMan | 0x6D20 | `mViewportStack` | [P] sViewportStack; [R] ctor's fifth array loop (4); [U] mViewportDepth |
