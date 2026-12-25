#ifndef RENDER_PS2GRAPHICSMAN_H
#define RENDER_PS2GRAPHICSMAN_H
#pragma interface

// cPS2GraphicsMan: the PS2 renderer (one instance). It owns the matrix/viewport stacks, the projective textures,
// the deferred draw list (cPS2DeferManager), the texture manager, the VIF/GIF double buffers and the DMA kick thread
// that flips the frame. Size 0x75E0: cMemMan_alloc(0x75E0, "PS2GraphicsMan") + cPS2GraphicsMan ctor cPS2GraphicsMan_cPS2GraphicsMan in
// its create function cGraphicsMan_construct. Base class cGraphicsMan (ctor cGraphicsMan_cGraphicsMan, dtor cGraphicsMan__cGraphicsMan, vtable
// cGraphicsMan_vtbl): its data is 0x0-0x10D8 and it declares the virtuals, so the vptr is at +0x10D8 (cPS2GraphicsMan's
// vtable cPS2GraphicsMan_vtbl, 124 slots, stored by cPS2GraphicsMan_cPS2GraphicsMan). EA paths (preview asserts): source/render/graphicsman.cpp,
// source/render/graphicsman.h, source/render/ps2graphicsman.cpp/.h.
// Instance: cGraphicsMan::TheGraphicsMan = cGraphicsMan_TheGraphicsMan (gp+0x2A90), stored by the cGraphicsMan ctor (cGraphicsMan_cGraphicsMan)
// and cleared by its dtor (cGraphicsMan__cGraphicsMan); every holder points at this cPS2GraphicsMan.
//
// A FLAT layout, like main/game.h: every field at its retail offset, no C++ inheritance yet. Evidence tags:
//   [R] retail's constructors (cGraphicsMan_cGraphicsMan, cPS2GraphicsMan_cPS2GraphicsMan), Init (vtable slot 2, cPS2GraphicsMan_Init) and the allocation;
//   [P] the July 2003 preview's out-of-line accessors (GetView, GetDeferMan, GetTextureMan, GetNumProjTextures,
//       GetGuardBandMatrix, GetNetMatrix, GetTVDisplayFormat, GetIrradiance, Get/SetSpecID, SkipNextPageFlip,
//       ActiveDrawState, CurrentDrawState, GetCurrentFBFormat ...), matched to retail's own accessors in
//       render/all_in_one_render
//       (0x394020-0x3946D8, 0x395318-0x3956E0) by body shape and order; the preview->retail shift is +0xB54 for the
//       cGraphicsMan block, +0xBD0 up to 0x5930, +0xC2C/+0xC30 for the frame-buffer block, +0xC40 from 0x6B90;
//   [U] how retail code uses the field;
//   [O] SSX On Tour's DWARF: cGraphicsMan (same member order as retail's base, minus m_senseOfSpeed; retail's
//       tARGBs are 4-aligned, its sDrawState carries 2 texture ids) and cPSPGraphicsMan (a different platform class:
//       only DisplayModes/NumDisplayModes/CurrentDisplayMode carry over);
//   [X] refs/ssx3-rust docs/investigation/structs/render.md (names are guesses; used where retail code agrees).

#include "common.h"
#include "layout.h"
#include "bx/math3d.h"
#include "render/graphicsman.h"
#include "render/irradiance.h"

struct cPS2DeferManager;
struct cTextureMan;
struct sPartGsCtx;
struct sPartGsPos;
struct sPartGsVtx;


// A GS pixel storage format: the PSM field of the GS FRAME / ZBUF / TEX0 / BITBLTBUF registers (names ours, after the
// PSM names the GS documentation and the existing notes use). [U] the display modes' formats
// (tDisplayMode::mDisplayPSM, mFramePSM, mZBufferPSM; mCurrentFBFormat / mCurrentZBFormat): cPS2GraphicsMan_applyDisplayMode counts 32-row
// pages for kGS_PSMCT32, PSMCT24, PSMZ32 and PSMZ24 and 64-row pages for kGS_PSMCT16, PSMCT16S, PSMZ16 and PSMZ16S, and
// gs_isZFormatCompatible pairs the colour formats with the z formats 48, 49 and 58 or 50.
enum eGSPixelStorage {
    kGS_PSMCT32 = 0, kGS_PSMCT24 = 1, kGS_PSMCT16 = 2, kGS_PSMCT16S = 10, kGS_PSMT8 = 19, kGS_PSMT4 = 20,
    kGS_PSMZ32 = 48, kGS_PSMZ24 = 49, kGS_PSMZ16 = 50, kGS_PSMZ16S = 58
};

// EE interrupt sources the renderer installs handlers for (names after Sony's eekernel.h INTC_VBLANK_S and DMAC_VIF1).
// [U] cPS2GraphicsMan_Init installs intc_handleVblankStart for INTC cause 2 and dmac_handleVif1End for DMA channel 1 (VIF1), and each
// handler traps on any other cause.
enum { kINTC_VBLANK_S = 2 };

// The data format of a VIF UNPACK code (the low 4 bits of the 0x60..0x6F command: vn << 2 | vl; names after the EE
// User's Manual's S-32 ... V4-5). [U] vifPacket_closeUnpack (render/ps2dmabuffer) divides a block's byte count by each
// format's element
// size from that manual: 12 for V3-32, 6 for V3-16, 3 for V3-8, 16 for V4-32, 8 for V2-32 / V4-16, 4 for S-32 /
// V2-16 / V4-8 and 2 for S-16 / V2-8 / V4-5.
enum eVIFUnpackFormat {
    kVIF_UNPACK_S_32 = 0, kVIF_UNPACK_S_16 = 1, kVIF_UNPACK_S_8 = 2, kVIF_UNPACK_V2_32 = 4, kVIF_UNPACK_V2_16 = 5,
    kVIF_UNPACK_V2_8 = 6, kVIF_UNPACK_V3_32 = 8, kVIF_UNPACK_V3_16 = 9, kVIF_UNPACK_V3_8 = 10, kVIF_UNPACK_V4_32 = 12,
    kVIF_UNPACK_V4_16 = 13, kVIF_UNPACK_V4_8 = 14, kVIF_UNPACK_V4_5 = 15
};
enum { kDMAC_VIF1 = 1 };

// The FIFO field of the GS CSR register (bits 14-15; names ours). [U] the kick thread and cPS2GraphicsMan_flipDisplayBuffers wait until it
// reads "empty" (01) before starting DMA or writing the display registers.
enum { kGS_CSR_FIFO_MASK = 0xC000, kGS_CSR_FIFO_EMPTY = 0x4000 };

// The GS's alpha scale: 0x80 is fully opaque (1.0) (name ours). [U] cPS2GraphicsMan_flipDisplayBuffers draws the filter pass with alpha
// blending only when the filter alpha (cPS2GraphicsMan::mScreenAlpha) is not 0x80.
enum { kGSAlphaOne = 0x80 };

// SMODE2's FFMD bit, the field / frame read mode (names after Sony's libgraph SCE_GS_FIELD / SCE_GS_FRAME). [U]
// cPS2GraphicsMan_applyDisplayMode keeps it in cPS2GraphicsMan::mFieldMode for sceGsResetGraph; cPS2GraphicsMan_flipDisplayBuffers doubles the display height
// for an interlaced frame-mode display.
enum { kGS_FFMD_FIELD = 0, kGS_FFMD_FRAME = 1 };

// A GS drawing context, as an index (names ours). [U] cPS2GraphicsMan_writeFrameRegPacket writes FRAME_1 (register 76) for 0 and FRAME_2
// (77) for 1.
enum eGSContext { kGS_Context1 = 0, kGS_Context2 = 1 };

// A DMA tag's ID field (bits 28-30 of a source-chain tag; names ours, after the tag names the EE DMA documentation
// uses). [U] dma_rebaseChainRefs, dma_flattenChain and dma_packChainCntBlocks walk a chain: cnt and ret tags carry QWC quadwords of
// data after the tag, a ref tag points elsewhere, and the ret tag ends the walk.
enum eDMATagID {
    kDMATag_REFE = 0, kDMATag_CNT = 1, kDMATag_NEXT = 2, kDMATag_REF = 3, kDMATag_REFS = 4, kDMATag_CALL = 5,
    kDMATag_RET = 6, kDMATag_END = 7
};

// One display mode of cPS2GraphicsMan::DisplayModes (EA's name: [O] tDisplayMode, the type of cPSPGraphicsMan's
// DisplayModes; On Tour's PSP record is 0x54 and only its leading name lines up). Size 0xA4: [P] GetScreenWidth /
// GetScreenHeight index DisplayModes[CurrentDisplayMode] by 0xA4; [U] cPS2GraphicsMan_GetDisplayModeName returns
// DisplayModes + mode * 0xA4, cPS2GraphicsMan_GetDisplayMode walks NumDisplayModes records of 0xA4.
struct tDisplayMode {
    char m_name[64];                // 0x00 [O] char m_name[64]; [U] GetDisplayModeName returns the record's start ([O]
                                    //      const char* GetDisplayModeName(int mode))
    char unk_040[0x40];             // 0x40 no retail access seen
    int mDisplayWidth;              // 0x80 (name ours) [U] SetDisplayMode1 passes it to cPS2GraphicsMan_applyDisplayMode, which stores it
                                    //        as the display width (+0x5A54) and picks MAGH from it (256 / 320 / 384 /
                                    //        512 / 640)
    int mDisplayHeight;             // 0x84 (name ours) [U] SetDisplayMode1 -> cPS2GraphicsMan_applyDisplayMode: the display height
                                    //        (+0x5A58)
    int mFrameWidth;                // 0x88 (name ours) [P] GetScreenWidth; [U] GetDisplayMode matches the width;
                                    //        cPS2GraphicsMan_applyDisplayMode stores it in mFBWidth
    int mFrameHeight;               // 0x8C (name ours) [P] GetScreenHeight; [U] GetDisplayMode matches the height;
                                    //        cPS2GraphicsMan_applyDisplayMode stores it in mFBHeight
    int mDisplayPSM;                // 0x90 (name ours) [U] the display pixel format (GetDisplayMode: 32 -> 0, 24 -> 1,
                                    //        16 -> 2); cPS2GraphicsMan_applyDisplayMode stores it at +0x5A38
    int mFramePSM;                  // 0x94 (name ours) [U] the frame-buffer pixel format (GetDisplayMode);
                                    //        cPS2GraphicsMan_applyDisplayMode stores it in mCurrentFBFormat
    int mZBufferPSM;                // 0x98 (name ours) [U] the z-buffer format (GetDisplayMode: 49 = PSMZ24);
                                    //        cPS2GraphicsMan_applyDisplayMode stores it in mCurrentZBFormat
    int mInterlace;                 // 0x9C (name ours) [U] SetDisplayMode1 passes it and its inverse to cPS2GraphicsMan_applyDisplayMode
                                    //        (+0x5A44 / +0x5A46; [X] interlace / ffmd)
    int mDTV;                       // 0xA0 (name ours) [U] the mode id GetDisplayMode matches; SetDisplayMode1's last
                                    //        argument, which cPS2GraphicsMan_applyDisplayMode stores at +0x5A4C (the accessor
                                    //        cPS2GraphicsMan_GetDTV returns it)
};

CHECK_OFFSET(tDisplayMode, m_name, 0x00);
CHECK_OFFSET(tDisplayMode, unk_040, 0x40);
CHECK_OFFSET(tDisplayMode, mDisplayWidth, 0x80);
CHECK_OFFSET(tDisplayMode, mDisplayHeight, 0x84);
CHECK_OFFSET(tDisplayMode, mFrameWidth, 0x88);
CHECK_OFFSET(tDisplayMode, mFrameHeight, 0x8C);
CHECK_OFFSET(tDisplayMode, mDisplayPSM, 0x90);
CHECK_OFFSET(tDisplayMode, mFramePSM, 0x94);
CHECK_OFFSET(tDisplayMode, mZBufferPSM, 0x98);
CHECK_OFFSET(tDisplayMode, mInterlace, 0x9C);
CHECK_OFFSET(tDisplayMode, mDTV, 0xA0);
CHECK_SIZE(tDisplayMode, 0xA4);

// The TV display format (tTVDisplayFormat::mDisplayFormat). [O] On Tour's enum GMDisplayFormat, names and values; [U]
// cPS2GraphicsMan_SetTVDisplayFormat letterboxes GM_WIDESCREEN (offset 0.125, scales 0.75) and narrows only the x
// aspect for GM_ANIMORPHIC.
enum GMDisplayFormat { GM_FULLSCREEN = 0, GM_WIDESCREEN = 1, GM_ANIMORPHIC = 2 };

// [O] tTVDisplayFormat (0x14 in On Tour too). [P] GetTVDisplayFormat returns &self->mTVDisplayFormat.
struct tTVDisplayFormat {
    int mDisplayFormat;             // 0x00 [O] GMDisplayFormat
    float mfTVYOffset;              // 0x04 [O]
    float mfTVYScale;               // 0x08 [O]
    float mfXAspectAdjust;          // 0x0C [O]
    float mfYAspectAdjust;          // 0x10 [O]
};

// One projective texture (0xA0). [P] GetProjTexInfo(i) = self + 0x13F0 + i * 0xA0; the members follow
// cGraphicsMan::AddProjectiveTexture(const t4Vector&, const t4Matrix&, const t4Matrix&, float, int), which
// cPS2GraphicsMan_AddProjectiveTexture (cPS2GraphicsMan's override) copies in order. EA's type name is not known.
struct tProjTexInfo {
    t4Vector mShdwProjPos;                // 0x00 [U] cPS2GraphicsMan_AddProjectiveTexture (first argument)
    t4Matrix mShdwClipMat;                // 0x10 [U] cPS2GraphicsMan_AddProjectiveTexture (second argument); passed to slot 93 by cPS2GraphicsMan_CheckProjectiveTexturesHits
    t4Matrix mShdwProjMat;                // 0x50 [U] cPS2GraphicsMan_AddProjectiveTexture (third argument)
    float mShdwIntensity;                 // 0x90 (name ours, On Tour's argument name) [U]
                                          //        cPS2GraphicsMan_AddProjectiveTexture (On Tour
                                          //        AddProjectiveTexture(pos, clipMat, projMat, intensity, texid)): the
                                          //        intensity
    int mShdwTexID;                     // 0x94 [U] cPS2GraphicsMan_AddProjectiveTexture (int argument)
    char unk_98[0x8];               // 0x98 padding to 16
};

// [P] cPS2GraphicsMan::sViewportStack (the preview's __as__Q215cPS2GraphicsMan14sViewportStack = cPS2GraphicsMan_sViewportStack_operatorE):
// one pushed viewport/projection state, 0x230 bytes. PushViewport (cPS2GraphicsMan_PushViewport) saves the live members listed
// below into it, PopViewport (cPS2GraphicsMan_PopViewport) restores them.
struct sViewportStack {
    float mWindow[4];               // 0x000 (name ours) [U] cPS2GraphicsMan_SetViewportWindow stores,
                                    //        cPS2GraphicsMan_GetViewportWindow reads, the projections read the viewport
                                    //        x, y, w, h
    float mProjParams[3];           // 0x010 (name ours) [U] cPS2GraphicsMan_SetViewportPerspective stores zNear, zFar,
                                    //        fov, cPS2GraphicsMan_SetViewportOrthographic zNear and zFar;
                                    //        cPS2GraphicsMan_GetViewportPerspective reads them
    float mZBias;                   // 0x01C (name ours) [U] cPS2GraphicsMan_SetViewportZBias stores the depth offset,
                                    //        cPS2GraphicsMan_SetViewportPerspective adds it to the screen z offset; [R]
                                    //        Init zeroes entry 0
    int mProjectionType;            // 0x020 (name ours) [U] cPS2GraphicsMan_SetViewportPerspective stores 0,
                                    //        cPS2GraphicsMan_SetViewportOrthographic 1; [X] projection type
    float mPerspFar;                // 0x024 (name ours) [U] PushViewport's copy of cPS2GraphicsMan::mPerspFar
    float mPerspFov;                // 0x028 (name ours) [U] PushViewport's copy of cPS2GraphicsMan::mPerspFov
    float mSortZFar;                // 0x02C (name ours) [U] PushViewport's copy of cPS2GraphicsMan::mSortZFar
    t4Vector mClipMin;              // 0x030 (name ours) [U] PushViewport's copy of cPS2GraphicsMan::mClipMin
    t4Vector mClipMax;              // 0x040 (name ours) [U] PushViewport's copy of cPS2GraphicsMan::mClipMax
    t4Vector mSortZScale;           // 0x050 (name ours) [U] PushViewport's copy of cPS2GraphicsMan::mSortZScale
    t4Matrix mScreenMatrix;         // 0x060 [U] copy of mScreenMatrix
    t4Matrix mWorld;                // 0x0A0 [U] copy of mWorld
    t4Matrix mView;                 // 0x0E0 [U] copy of mView
    t4Matrix mGuardBandMatrix;      // 0x120 [U] copy of mGuardBandMatrix
    t4Vector mGuardScale;           // 0x160 [U] copy of mGuardScale
    t4Vector mGuardOffset;          // 0x170 [U] copy of mGuardOffset
    t4Matrix mViewProj;             // 0x180 [U] copy of mViewProj
    t4Matrix mNetMatrix;            // 0x1C0 [U] copy of mNetMatrix
    t4Vector mScreenScale;          // 0x200 [U] copy of mScreenScale
    t4Vector mScreenOffset;         // 0x210 [U] copy of mScreenOffset
    unsigned short mScissor[4];     // 0x220 [U] copy of mScissor
    int mDeferScissorIndex;         // 0x228 [U] the DeferMan's scissor index (+0x69CC4); -1 = re-register
    char unk_22C[0x4];              // 0x22C padding to 16
};

struct t4Vector;

struct BoardTrailInfoT;
struct tBxVertex;
struct tRGB;

class cPS2GraphicsMan : public cGraphicsMan {
public:
#if !RETAIL_VTABLES
    // Host build: the constructor retail has only as the C function cPS2GraphicsMan_cPS2GraphicsMan
    // (render/all_in_one_render).
    cPS2GraphicsMan();
#endif
    // 0x0000-0x10DB: cGraphicsMan (render/graphicsman.h), the vptr at 0x10D8
    int mViewportDepth;             // 0x10DC [U] index into mViewportStack (cPS2GraphicsMan_PushViewport/cPS2GraphicsMan_PopViewport); [X] viewDepth
    t4Matrix mViewStack[12];        // 0x10E0 [R] ctor's first array loop (12); [U] PushView/PopView step 0x40
    int mViewStackIdx;                 // 0x13E0 [P] asserts "mViewStackIdx < kViewMatrixStackSize", "mViewStackIdx > 0"; [U] PushView (cPS2GraphicsMan_PushView) +1, PopView -1; [X] matrixDepth
    t4Matrix* mCurrentView;         // 0x13E4 [P] GetView; [R] Init points it at mViewStack
    void* mpScratchpad;             // 0x13E8 [R] Init stores 0x70000000; [X] spad
    int mNumShdw;           // 0x13EC [P] assert "Index < mNumShdw"; GetNumProjTextures / ClearProjTextures
    tProjTexInfo mProjTextures[8];  // 0x13F0 [P] GetProjTexInfo; [R] ctor's second array loop (8)
    cPS2DeferManager* mpDeferMan;   // 0x18F0 [P] GetDeferMan (cPS2GraphicsMan_GetDeferMan); [X] "DEFER MAN" (0x6B100)
    cTextureMan* mTexMan;      // 0x18F4 [P] asserts "mTexMan->GetTextureWidth(iTexId) == ..."; GetTextureMan (cPS2GraphicsMan_GetTextureMan); [X] "TEX MAN" (0x6740)
    int mTextureUploaded[2000];     // 0x18F8 (name ours) [U] per texture id, the table in use:
                                    //        cPS2GraphicsMan_PlatformUploadTextures copies mTextureAdded into it,
                                    //        cPS2GraphicsMan_PlatformPurgeTextures removes each non-zero one,
                                    //        cPS2GraphicsMan_RemoveTexture clears it
    int mTextureAdded[2000];        // 0x3838 (name ours) [U] per texture id, the staged table:
                                    //        cPS2GraphicsMan_AddTexture1 sets 1 after creating it,
                                    //        cPS2GraphicsMan_InitTextures clears it
    char unk_5778[0x8];             // 0x5778 padding to 16
    t4Matrix mWorld;                // 0x5780 [X] world (copy of *mCurrentView); [U] cPS2GraphicsMan_PopViewport restores it
    t4Matrix mView;                 // 0x57C0 [X] view; [U] cPS2GraphicsMan_SetViewportPerspective / cPS2GraphicsMan_SetViewportOrthographic build it
    t4Matrix mGuardBandMatrix;      // 0x5800 [P] GetGuardBandMatrix returns its address (cPS2GraphicsMan_GetGuardBandMatrix)
    t4Vector mGuardScale;           // 0x5840 [X] guardScale (uploaded to VU1)
    t4Vector mGuardOffset;          // 0x5850 [X] guardOffset
    t4Matrix mViewProj;             // 0x5860 [X] viewProj
    t4Matrix mNetMatrix;            // 0x58A0 [P] GetNetMatrix copies it after updateNetMat (cPS2GraphicsMan_GetNetMatrix)
    t4Vector mScreenScale;          // 0x58E0 [X] screenScale
    t4Vector mScreenOffset;         // 0x58F0 [X] screenOffset
    unsigned short mScissor[4];     // 0x5900 [X] scissor x, y, w, h; [U] cPS2GraphicsMan_setClippedScissor, func_0036B158
    float mPerspFov;                // 0x5908 (name ours) [U] cPS2GraphicsMan_SetViewportPerspective stores its fov;
                                    //        saved by cPS2GraphicsMan_PushViewport; [X] fovOrAspect?
    float mPerspFar;                // 0x590C (name ours) [U] cPS2GraphicsMan_SetViewportPerspective stores its zFar;
                                    //        saved by cPS2GraphicsMan_PushViewport
    float mSortZFar;                // 0x5910 (name ours) [U] both projections set 40000, the depth range of the sort
                                    //        keys (mSortZScale.w = 1023 / it); saved by cPS2GraphicsMan_PushViewport;
                                    //        [X] far
    char unk_5914[0xC];             // 0x5914 padding to 16
    t4Vector mSortZScale;           // 0x5920 (name ours) [U] both projections set (1023, 0, 0, 1023 / 40000);
                                    //        cPS2GraphicsMan_CalcSortZ scales w by .w and clamps it to 0...x; saved by
                                    //        cPS2GraphicsMan_PushViewport
    t4Matrix mViewScreenMatrix[2];  // 0x5930 (name ours) [R] ctor's third array loop (2); [U] per view:
                                    //        cPS2GraphicsMan_RenderFullScreenEffects copies mScreenMatrix into [view],
                                    //        func_0036A428 reads it; [X] viewMatrices
    unsigned short mViewScissor[2][4]; // 0x59B0 (name ours) [R] ctor's fourth array loop (2); [U] per view:
                                       //        cPS2GraphicsMan_RenderFullScreenEffects copies mScissor into [view];
                                       //        func_0036B158 / cPS2GraphicsMan_queueLightGlowPass draw over it
    int mNumViews;                  // 0x59C0 (name ours) [U] cPS2GraphicsMan_RenderFullScreenEffects sets view + 1;
                                    //        accessor cPS2GraphicsMan_getNumViews; cPS2DeferManager_buildDmaChains and cRailModifier's split-screen
                                    //        loops run over it; [X] numViews (split screen)
    int NumDisplayModes;            // 0x59C4 [O] cPSPGraphicsMan; [P] GetNumDisplayModes (cPS2GraphicsMan_GetNumDisplayModes)
    int CurrentDisplayMode;         // 0x59C8 [O]; [P] GetDisplayMode (cPS2GraphicsMan_GetDisplayMode1); [R] Init stores -1
    tDisplayMode* DisplayModes;     // 0x59CC [O]; [P] GetScreenWidth/Height read [CurrentDisplayMode] (0xA4 each)
    int mDither;                    // 0x59D0 (name ours) [R] Init; [U] cPS2GraphicsMan_applyDisplayMode sets 1 for a 16-bit display
                                    //        format, cPS2GraphicsMan_flipDisplayBuffers sends it as DTHE; [X] dither
    char unk_59D4[0xC];             // 0x59D4
    ulong mDitherMatrix;            // 0x59E0 (name ours; 64-bit: EE long) [U] cPS2GraphicsMan_setDitherMatrix packs the
                                    //        4 x 4 dither matrix into it (ld/sd), cPS2GraphicsMan_flipDisplayBuffers
                                    //        sends it as DIMX; [X] dimx
    int mFilterEnabled;             // 0x59E8 [P] EnableFilter/DisableFilter (cPS2GraphicsMan_EnableFilter/cPS2GraphicsMan_DisableFilter); [X] blitToDisplay
    int mBrightnessColour[3];       // 0x59EC (name ours) [U] cPS2GraphicsMan_setBrightnessColour sets r, g, b (0..128), cPS2GraphicsMan_getBrightnessColour
                                    //        returns them, cPS2GraphicsMan_flipDisplayBuffers colours the filter pass with them; [X]
                                    //        brightness r, g, b
    int mScreenAlpha;               // 0x59F8 (name ours) [U] cPS2GraphicsMan_setScreenFade sets (1 - fade) * 128, cPS2GraphicsMan_getScreenFade
                                    //        returns the fade, cPS2GraphicsMan_flipDisplayBuffers blends the filter pass with it; [X] alpha
    float mScreenBrightness;        // 0x59FC [P] Get/SetScreenBrightness (cPS2GraphicsMan_GetScreenBrightness/cPS2GraphicsMan_SetScreenBrightness)
    unsigned int mVifCursor;        // 0x5A00 [X] vifCursor; [U] draw slots append packets here
    unsigned int mVifHalfStart;     // 0x5A04 [X]; [R] Init
    void* mpVifBuffRaw;             // 0x5A08 [X]; [R] Init: operator new(0x199940, "VifBuff")
    unsigned int mVifBuffBase;      // 0x5A0C [X]; [R] Init: raw rounded up to 128
    int mBuildIndex;                // 0x5A10 [X]; [U] cPS2GraphicsMan_claimBuildBuffer
    unsigned int mGifCursor;        // 0x5A14 [X]
    unsigned int mGifHalfStart;     // 0x5A18 [X]
    void* mpGifBuffRaw;             // 0x5A1C [X]; [R] Init: operator new(0x4CC40, "GifBuff")
    unsigned int mGifBuffBase;      // 0x5A20 [X]
    int mGifBuildIndex;             // 0x5A24 [X]
    unsigned int mStripPacketStart; // 0x5A28 (name ours) [U] cPS2GraphicsMan_beginTriStripPacket keeps the strip packet's start (mVifCursor)
                                    //        here, cPS2GraphicsMan_endTriStripPacket queues the packet from it and clears it
    ulong* mStripCursor;            // 0x5A2C (name ours) [U] the strip packet's write cursor:
                                    //        cPS2GraphicsMan_beginTriStripPacket writes the headers through it,
                                    //        cPS2GraphicsMan_endTriStripPacket ends the packet there and clears it
    int mFBWidth;                   // 0x5A30 [X] fbWidth; [U] cPS2GraphicsMan_applyDisplayMode (SetDisplayMode)
    int mFBHeight;                  // 0x5A34 [X] fbHeight
    int mDisplayFormat;             // 0x5A38 (name ours) [U] cPS2GraphicsMan_applyDisplayMode stores the display buffer's pixel format,
                                    //        cPS2GraphicsMan_flipDisplayBuffers sends it in DISPFB1; [X] displayPsm
    int mCurrentFBFormat;           // 0x5A3C [P] GetCurrentFBFormat / GetPSMFormat (cPS2GraphicsMan_GetCurrentFBFormat, cPS2GraphicsMan_GetPSMFormat)
    int mCurrentZBFormat;           // 0x5A40 [P] GetCurrentZBFormat (cPS2GraphicsMan_GetCurrentZBFormat; layout_xlate "seen")
    short mInterlace;               // 0x5A44 (name ours) [U] cPS2GraphicsMan_applyDisplayMode / cPS2GraphicsMan_flipDisplayBuffers: SMODE2.INT; [X] interlace
    short mFieldMode;               // 0x5A46 (name ours) [U] cPS2GraphicsMan_applyDisplayMode / cPS2GraphicsMan_flipDisplayBuffers: SMODE2.FFMD; [X] ffmd
    short mOutputMode;              // 0x5A48 (name ours) [U] cPS2GraphicsMan_applyDisplayMode stores 2, the sceGsResetGraph mode; [X]
                                    //        omode
    char unk_5A4A[0x2];             // 0x5A4A padding
    int mDTV;                       // 0x5A4C (name ours) [U] accessor cPS2GraphicsMan_GetDTV ([O] GetDTV);
                                    //        cPS2GraphicsMan_applyDisplayMode stores tDisplayMode::mDTV; [X] progressive
    int mFrameBufferWidth;          // 0x5A50 [P] GetFrameBufferWidth (cPS2GraphicsMan_GetFrameBufferWidth, by position; shift +0xC30); [X] fbw
    int mDisplayWidth;              // 0x5A54 (name ours) [U] cPS2GraphicsMan_applyDisplayMode: the display width; [X] dispWidth
    int mDisplayHeight;             // 0x5A58 (name ours) [U] cPS2GraphicsMan_applyDisplayMode: the display height; [X] dispHeight
    int mDisplayBufferWidth;        // 0x5A5C (name ours) [U] accessor cPS2GraphicsMan_getDisplayBufferWidth; cPS2GraphicsMan_applyDisplayMode: the display width
                                    //        in 64-pixel units (DISPFB1.FBW); [X] dispFbw
    int mMagV;                      // 0x5A60 (name ours) [U] DISPLAY1.MAGV (cPS2GraphicsMan_applyDisplayMode clears it); [X] magv
    int mMagH;                      // 0x5A64 (name ours) [U] DISPLAY1.MAGH, from the display width; [X] magh
    int mDisplayPages;              // 0x5A68 (name ours) [U] cPS2GraphicsMan_applyDisplayMode: the display buffer's VRAM pages; [X]
                                    //        displayPages
    int mDrawPages;                 // 0x5A6C (name ours) [U] cPS2GraphicsMan_applyDisplayMode: the draw buffer's VRAM pages; [X] drawPages
    int mZBufferPages;              // 0x5A70 (name ours) [U] cPS2GraphicsMan_applyDisplayMode: the z buffer's VRAM pages; [X] zPages
    int mCurrentFrameCount;         // 0x5A74 [P] getCurrentFrameCount (cPS2GraphicsMan_getCurrentFrameCount); [X] vsyncFlipCount
    int mDrawBufferPage;            // 0x5A78 (name ours) [U] cPS2GraphicsMan_applyDisplayMode allocates it with mDrawPages; cPS2GraphicsMan_flipDisplayBuffers
                                    //        draws into it (and shows mDisplayBufferPage) with the filter on, else
                                    //        swaps the two every frame; [X] fbp0
    int mDisplayBufferPage;         // 0x5A7C (name ours) [U] cPS2GraphicsMan_applyDisplayMode allocates it with mDisplayPages; [X] fbp1
    int mCurrentZBufferPage;        // 0x5A80 [P] GetCurrentZBufferPage (cPS2GraphicsMan_GetCurrentZBufferPage)
    int mCurrentFrameBufferPage;    // 0x5A84 [P] GetCurrentFrameBufferPage (cPS2GraphicsMan_GetCurrentFrameBufferPage)
    int mDisplayBufferAddress;      // 0x5A88 [P] GetDisplayBufferAddress (cPS2GraphicsMan_GetDisplayBufferAddress)
    volatile int mKickState;        // 0x5A8C [X] kickState; [U] the DMA kick thread and IRQ handlers
    volatile int mBufState[2];      // 0x5A90 [X] bufState

    // mKickState: where the frame being sent is (names ours). [U] the DMA kick thread cPS2GraphicsMan_runDmaKickThread starts phase 1
    // from idle (1) and phase 2 once phase 1 is done (2 -> 3); the VIF1 DMA handler's cPS2GraphicsMan_handleVif1DmaEnd moves 1 -> 2 and
    // 3 -> 4; the VBlank handler's cPS2GraphicsMan_handleVblank moves 4 -> 5 after mMinFlipWait blanks; the thread then flips and goes
    // back to 0 (cPS2GraphicsMan_isKickIdle tests for it).
    enum eKickState {
        kKick_Idle = 0, kKick_Phase1Sent = 1, kKick_Phase1Done = 2, kKick_Phase2Sent = 3, kKick_Phase2Done = 4,
        kKick_FlipDue = 5
    };
    // mBufState[i]: one packet buffer's state (names ours). [U] cPS2GraphicsMan_claimBuildBuffer marks a free buffer as being built,
    // EndFrame queues the built one (2), the kick thread sends a queued one (3) and frees it after the flip (0).
    enum eBufState { kBuf_Free = 0, kBuf_Building = 1, kBuf_Queued = 2, kBuf_Sending = 3 };
    volatile int mInFlightIndex;    // 0x5A98 [X]
    int mInFlightVif2;              // 0x5A9C [X]
    int mInFlightGif2;              // 0x5AA0 [X]
    volatile int mQueuedIndex;      // 0x5AA4 [X]
    int mQueuedVif1;                // 0x5AA8 [X]
    int mQueuedVif2;                // 0x5AAC [X]
    int mQueuedGif1;                // 0x5AB0 [X]
    int mQueuedGif2;                // 0x5AB4 [X]
    int mMinFlipWait;               // 0x5AB8 [P] SetMinFlipWait (cPS2GraphicsMan_SetMinFlipWait; layout_xlate "seen"); [X] vblanksPerFlip
    int mVblankCounter;             // 0x5ABC [X]; [U] cPS2GraphicsMan_handleVblank
    int mIntcHandlerId;             // 0x5AC0 [X]; [U] cPS2GraphicsMan_Purge (vtable slot 3) removes it
    int mDmacHandlerId;             // 0x5AC4 [X]; [U] ditto
    int mKickSema;                  // 0x5AC8 [X]; [U] ditto
    int mQueueMutex;                // 0x5ACC [X]; [U] ditto
    int mKickThreadId;              // 0x5AD0 [X]; [U] ditto
    char unk_5AD4[0xC];             // 0x5AD4 padding to 16
    char mKickThreadStack[0x1000];  // 0x5AE0 [X]; [R] Init passes self + 0x5AE0
    unsigned int mClearColour;      // 0x6AE0 [U] cPS2GraphicsMan_SetScreenClearColour (slot 15, [X] SetClearColor) stores it
    char unk_6AE4[0xC];             // 0x6AE4 padding to 16
    t4Matrix mScreenMatrix;         // 0x6AF0 [X] screenMatrix (clip -> GS coordinates)
    t4Matrix mScreenWorld;          // 0x6B30 [X] screenWorld; [U] the draw slots load it
    t4Vector mClipMin;              // 0x6B70 (name ours) [U] the screen clip bounds' minimum (x, y, z at the near
                                    //        plane, 1 / zNear), set by both projections; cPS2GraphicsMan_GetOutCode /
                                    //        projOutCode test against it; saved by cPS2GraphicsMan_PushViewport; [X]
                                    //        screenOffset4
    t4Vector mClipMax;              // 0x6B80 (name ours) [U] the screen clip bounds' maximum (x + w, y + h, z at the
                                    //        far plane, 1 / zFar), set by both projections; cPS2GraphicsMan_GetOutCode
                                    //        tests against it; saved by cPS2GraphicsMan_PushViewport
    int mMatricesValid;             // 0x6B90 [P] updateNetMat recomputes when 0; [U] PopView clears it; [X] matricesValid
    tTVDisplayFormat mTVDisplayFormat; // 0x6B94 [P] GetTVDisplayFormat returns its address (cPS2GraphicsMan_GetTVDisplayFormat)
    char unk_6BA8[0x8];             // 0x6BA8 padding to 16
    tIrradianceInfo mIrradianceInfo; // 0x6BB0 [P] Get/SetIrradiance (tIrradianceInfo, copied as 10 qwords)
    int unk_6C50;                   // 0x6C50 [R] Init zeroes it
    int unk_6C54[4];                // 0x6C54 [R] Init zeroes them
    char mDepthFogEntries[0x40];    // 0x6C64 (name ours) [U] per-view depth-fog entries, 0x20 each
                                    //        (cPS2GraphicsMan_copyDepthFog, func_0036A428, writeFogBlend)
    float mScreenTint[2][6];        // 0x6CA4 name ours: [U] per-view screen-tint entries (colour r, g, b, fill
                                    //        r, g, b): cPS2GraphicsMan_copyScreenTint writes cScreenTint_m_ColourR
                                    //        .. m_FillB at +0x6CA4 + view * 0x18; cPS2GraphicsMan_queueScreenTintPass
                                    //        reads the six floats (skips the neutral 1, 1, 1 / 0, 0, 0)
    float mLightGlow[2][7];         // 0x6CD4 name ours: [U] per-view light-glow (bloom) parameters:
                                    //        cPS2GraphicsMan_copyLightGlow writes the seven cLightGlow_m_PS2* tweaks
                                    //        at +0x6CD4 + view * 28; cPS2GraphicsMan_queueLightGlowPass reads them
    void (*mPhase2Callback)(void*); // 0x6D0C [X] phase2Callback; [U] cPS2GraphicsMan_SetLensFXCallBack sets, cPS2GraphicsMan_runDmaKickThread calls
    void* mPhase2CallbackArg;       // 0x6D10 [X]
    int mShinyBoarder;              // 0x6D14 [P] SetShinyBoarder (cPS2GraphicsMan_SetShinyBoarder) bool
    char unk_6D18[0x8];             // 0x6D18 padding to 16
    sViewportStack mViewportStack[4]; // 0x6D20 [P] sViewportStack; [R] ctor's fifth array loop (4); [U] mViewportDepth
    // [R] cPS2GraphicsMan_vtbl's slots past cGraphicsMan_vtbl's 121
    // slot 122: [U] SetDTV passes six arguments, which it forwards unchanged to GetDisplayMode ([O] bool return)
    virtual bool SetDisplayMode(int width, int height, unsigned int bpp, unsigned int clutBpp, int fmt, int id)
        __asm__("cPS2GraphicsMan_SetDisplayMode");
    virtual int GetDisplayMode(int width, int height, unsigned int bpp, unsigned int clutBpp, int fmt, int id)
        __asm__("cPS2GraphicsMan_GetDisplayMode"); // slot 123: [R] cPS2GraphicsMan_GetDisplayMode
    // slot 124: [R] cPS2GraphicsMan_InitCharMatrices; [U] its one caller (DrawCharModel) passes 1.0f in $f12
    virtual void InitCharMatrices(float scale) __asm__("cPS2GraphicsMan_InitCharMatrices");

    // Methods bound to their retail symbols by asm labels.
    tARGB getConstantColour(tARGB v, int idx) __asm__("cPS2GraphicsMan_getConstantColour"); // v unused
    int GetNumProjTextures() const __asm__("cPS2GraphicsMan_GetNumProjTextures");
    char* GetProjTexInfo(unsigned int idx) const __asm__("cPS2GraphicsMan_GetProjTexInfo");
    void SetVifCodeState(int value) __asm__("cPS2GraphicsMan_SetVifCodeState");
    void SetVUCodeInitType(int value) __asm__("cPS2GraphicsMan_SetVUCodeInitType");
    void SetFixAlpha(int alpha, unsigned int context) __asm__("cPS2GraphicsMan_SetFixAlpha");
    int GetCurrentFrameBufferPage() const __asm__("cPS2GraphicsMan_GetCurrentFrameBufferPage");
    int GetCurrentZBufferPage() const __asm__("cPS2GraphicsMan_GetCurrentZBufferPage");
    int GetCurrentFBFormat() const __asm__("cPS2GraphicsMan_GetCurrentFBFormat");
    int GetCurrentZBFormat() const __asm__("cPS2GraphicsMan_GetCurrentZBFormat");
    cTextureMan* GetTextureMan() __asm__("cPS2GraphicsMan_GetTextureMan");
    void SetMinFlipWait(int minWait) __asm__("cPS2GraphicsMan_SetMinFlipWait");
    int GetDisplayBufferAddress() __asm__("cPS2GraphicsMan_GetDisplayBufferAddress");
    int GetFrameBufferWidth() __asm__("cPS2GraphicsMan_GetFrameBufferWidth");
    int GetPSMFormat() __asm__("cPS2GraphicsMan_GetPSMFormat");
    void EnableFilter() __asm__("cPS2GraphicsMan_EnableFilter");
    void DisableFilter() __asm__("cPS2GraphicsMan_DisableFilter");
    void SetScreenBrightness(float x) __asm__("cPS2GraphicsMan_SetScreenBrightness");
    float GetScreenBrightness() __asm__("cPS2GraphicsMan_GetScreenBrightness");
    void AddDMAToWorld(unsigned int buf, unsigned int next, int flag) __asm__("cPS2GraphicsMan_AddDMAToWorld");
    cPS2DeferManager* GetDeferMan() const __asm__("cPS2GraphicsMan_GetDeferMan");
    void updateNetMat() __asm__("cPS2GraphicsMan_updateNetMat");
    int CalcSortZ(void* vec) __asm__("cPS2GraphicsMan_CalcSortZ");
    int projOutCode(const t4Vector& vec) __asm__("cPS2GraphicsMan_projOutCode");
    void PageFlip(bool arg1) __asm__("cPS2GraphicsMan_PageFlip");
    virtual void ClearProjTextures() __asm__("cPS2GraphicsMan_ClearProjTextures__FPv");
    virtual void SetViewportZBias(float worldBias, const t4Vector& wpos) __asm__("cPS2GraphicsMan_SetViewportZBias");
    virtual void Purge() __asm__("cPS2GraphicsMan_Purge");
    virtual bool SetDisplayMode1(int idx) __asm__("cPS2GraphicsMan_SetDisplayMode1");
    virtual const char* GetDisplayModeName(int mode) __asm__("cPS2GraphicsMan_GetDisplayModeName");
    virtual void SetDTV(bool enable) __asm__("cPS2GraphicsMan_SetDTV");
    virtual void PushViewport() __asm__("cPS2GraphicsMan_PushViewport");
    virtual void PopViewport() __asm__("cPS2GraphicsMan_PopViewport");
    virtual float GetViewportFOV() __asm__("cPS2GraphicsMan_GetViewportFOV");
    virtual void SetViewportPerspective(float fov, float zNear, float zFar)
        __asm__("cPS2GraphicsMan_SetViewportPerspective");
    virtual void SetTVDisplayFormat(int mode) __asm__("cPS2GraphicsMan_SetTVDisplayFormat");
    virtual void InitTextures(int memtype) __asm__("cPS2GraphicsMan_InitTextures");
    virtual void PlatformPurgeTextures() __asm__("cPS2GraphicsMan_PlatformPurgeTextures");
    virtual void SetTextureMemType(int memType) __asm__("cPS2GraphicsMan_SetTextureMemType");
    virtual void RemoveTexture(int idx) __asm__("cPS2GraphicsMan_RemoveTexture");
    virtual bool IsValidTexture(int idx) __asm__("cPS2GraphicsMan_IsValidTexture");
    virtual bool RestoreFrameLock() __asm__("cPS2GraphicsMan_RestoreFrameLock");
    virtual int GetTextureWidth(int idx) __asm__("cPS2GraphicsMan_GetTextureWidth");
    virtual int GetTextureHeight(int idx) __asm__("cPS2GraphicsMan_GetTextureHeight");
    virtual void DrawSphere(t4Vector* pos, float* col, float radius, int segs) __asm__("cPS2GraphicsMan_DrawSphere");
    virtual void UpdateFullScreenEffects(int view) __asm__("cPS2GraphicsMan_UpdateFullScreenEffects");
    virtual void RenderFullScreenEffects(int i) __asm__("cPS2GraphicsMan_RenderFullScreenEffects");
    virtual void update() __asm__("cPS2GraphicsMan_update");
    virtual void RenderMultipleBoardTrails(BoardTrailInfoT* strips, int n)
        __asm__("cPS2GraphicsMan_RenderMultipleBoardTrails");
    virtual void loadexecpurge() __asm__("cPS2GraphicsMan_loadexecpurge");
    virtual int GetNumDisplayModes() __asm__("cPS2GraphicsMan_GetNumDisplayModes__FPv");
    virtual int GetDisplayMode1() __asm__("cPS2GraphicsMan_GetDisplayMode1__FPv");
    virtual unsigned int GetScreenWidth() __asm__("cPS2GraphicsMan_GetScreenWidth");
    virtual unsigned int GetScreenHeight() __asm__("cPS2GraphicsMan_GetScreenHeight");
    virtual const tTVDisplayFormat* GetTVDisplayFormat() __asm__("cPS2GraphicsMan_GetTVDisplayFormat__FPv");
    virtual void* GetIrradiance() __asm__("cPS2GraphicsMan_GetIrradiance__FPv");
    virtual int getCurrentFrameCount() __asm__("cPS2GraphicsMan_getCurrentFrameCount__FPv");
    virtual void SetShinyBoarder(bool state) __asm__("cPS2GraphicsMan_SetShinyBoarder__FPvi");
    virtual void PushView() __asm__("cPS2GraphicsMan_PushView");
    virtual void PopView() __asm__("cPS2GraphicsMan_PopView__FPv");
    virtual void IdentityView() __asm__("cPS2GraphicsMan_IdentityView");
    virtual void SetViewportWindow(float x, float y, float w, float rectHeight, int)
        __asm__("cPS2GraphicsMan_SetViewportWindow");
    virtual void SetViewportOrthographic(float cx, float cy, float fx, float fy, float zNear, float zFar, int, int)
        __asm__("cPS2GraphicsMan_SetViewportOrthographic");
    virtual void RenderTriStrip(int numVerts, tBxVertex* src, int) __asm__("cPS2GraphicsMan_RenderTriStrip");
    virtual void PlatformUploadTextures() __asm__("cPS2GraphicsMan_PlatformUploadTextures__FPv");
    virtual void SetNewTextureData(int textureId, const SHAPE* objp, int copyMem)
        __asm__("cPS2GraphicsMan_SetNewTextureData");
    virtual bool LockFrameToTexture(int idx, int) __asm__("cPS2GraphicsMan_LockFrameToTexture");
    virtual void RenderDynamicParticleEmitter(const cDynamicEmitter* obj)
        __asm__("cPS2GraphicsMan_RenderDynamicParticleEmitter");
    virtual void InitCharModelPart(tMdfModelHeader*, int, tMdfBlendedMatrix*, const t4Matrix*)
        __asm__("cPS2GraphicsMan_InitCharModelPart__FPv");
    virtual void SetLightMats(void*) __asm__("cPS2GraphicsMan_SetLightMats__FPv");
    virtual void SetIrradiance(const tIrradianceInfo& src, bool) __asm__("cPS2GraphicsMan_SetIrradiance");
    virtual void SetTVDisplayFormat1(const tTVDisplayFormat& src) __asm__("cPS2GraphicsMan_SetTVDisplayFormat1");
    virtual int AddTexture(const SHAPE* pShp, const char* textureName, int lockType, int copyMem, int bindId)
        __asm__("cPS2GraphicsMan_AddTexture");
    virtual void CreateScreenGrabTexture(tScreenGrabHandle& out, unsigned int width, unsigned int height)
        __asm__("cPS2GraphicsMan_CreateScreenGrabTexture");
    virtual void RemoveScreenGrabTexture(tScreenGrabHandle& item) __asm__("cPS2GraphicsMan_RemoveScreenGrabTexture");
    virtual int GetOutCode(const t4Vector& point) __asm__("cPS2GraphicsMan_GetOutCode");
    virtual void RenderSnowBoxFlakes(const tSnowBoxData& obj) __asm__("cPS2GraphicsMan_RenderSnowBoxFlakes");
    virtual void RenderSnowBoxFluffs(const tSnowBoxData& obj) __asm__("cPS2GraphicsMan_RenderSnowBoxFluffs");
    virtual void GenerateBlendedMatrices(const t4Matrix* matlist, int* partBoneOffsets,
                                         const tMdfBlendedMatrix* blendedMatrixTranslationTable, int n,
                                         t4Matrix* blendedmatlist)
        __asm__("cPS2GraphicsMan_GenerateBlendedMatrices");
    void writeImageUpload16x16(int x, int y, char** pp) __asm__("cPS2GraphicsMan_writeImageUpload16x16");
    void copyDepthFog(int idx) __asm__("cPS2GraphicsMan_copyDepthFog");
    void queueDepthFogPass(int idx, void* pkt2, int* handle) __asm__("cPS2GraphicsMan_queueDepthFogPass");
    void writeZToFrameCopy(int idx, int texBase, int frameBase, int n, char** pp)
        __asm__("cPS2GraphicsMan_writeZToFrameCopy");
    void writeFogBlend(int idx, char** pp) __asm__("cPS2GraphicsMan_writeFogBlend");
    void writeDepthFog(int idx, int texBlock, char** pp) __asm__("func_0036B158");      // (name ours)
    void queueOffsetBlur(int tbp, int tw, int srcU, int srcV, int uw, int vh, int fbp, float intensity, int w,
                         int height, int off, int passes, int* handle)
        __asm__("cPS2GraphicsMan_queueOffsetBlur");
    void queueGreySubtract(int x, int w, int y, int grey, int alpha, int* handle)
        __asm__("cPS2GraphicsMan_queueGreySubtract");
    void queueTextureAdd(int tbp, int tw, int th, int fbp, int x, int y, int w, int height, int grey, int alpha,
                         int* handle)
        __asm__("cPS2GraphicsMan_queueTextureAdd");
    void copyLightGlow(int idx) __asm__("cPS2GraphicsMan_copyLightGlow");
    void queueLightGlowPass(int idx, void* pkt2, int* handle) __asm__("cPS2GraphicsMan_queueLightGlowPass");
    void copyScreenTint(int idx) __asm__("cPS2GraphicsMan_copyScreenTint");
    void queueScreenTintPass(int idx, void* pkt, int* addr) __asm__("cPS2GraphicsMan_queueScreenTintPass");
    void writeScreenTint(int idx, int* mark) __asm__("func_003905E8");      // (name ours)
    void setClippedScissor(float x, float y, float w, float rectHeight) __asm__("cPS2GraphicsMan_setClippedScissor");
    ulong* beginTriStripPacket(int n) __asm__("cPS2GraphicsMan_beginTriStripPacket");
    void endTriStripPacket() __asm__("cPS2GraphicsMan_endTriStripPacket");
    bool applyDisplayMode(unsigned int displayWidth, unsigned int displayHeight, unsigned int w,
                          unsigned int bufferHeight, unsigned int psm, unsigned int psm2, unsigned int zpsm,
                          short resetMode, short interlaceMode, short fieldMode, int flag)
        __asm__("cPS2GraphicsMan_applyDisplayMode");
    void setDitherMatrix(int* src) __asm__("cPS2GraphicsMan_setDitherMatrix");
    void setBrightnessColour(tRGB* colour) __asm__("cPS2GraphicsMan_setBrightnessColour");
    void setScreenFade(float alpha) __asm__("cPS2GraphicsMan_setScreenFade");
    float getScreenFade() __asm__("cPS2GraphicsMan_getScreenFade");
    void setTextureFunction(int idx, int tfx) __asm__("cPS2GraphicsMan_setTextureFunction__FPv");
    void setTextureFilter(int idx, int mmin, int mmag, int lodL, int k)
        __asm__("cPS2GraphicsMan_setTextureFilter__FPv");
    void computeMatrices() __asm__("cPS2GraphicsMan_computeMatrices");
    void handleVblank() __asm__("cPS2GraphicsMan_handleVblank");
    void handleVif1DmaEnd() __asm__("cPS2GraphicsMan_handleVif1DmaEnd");
    bool claimBuildBuffer() __asm__("cPS2GraphicsMan_claimBuildBuffer");
    bool isKickIdle() __asm__("cPS2GraphicsMan_isKickIdle");
    void* runDmaKickThread() __asm__("cPS2GraphicsMan_runDmaKickThread");
    void flipDisplayBuffers(int en1, int waitVsync) __asm__("cPS2GraphicsMan_flipDisplayBuffers");
    int uploadImageToDrawBuffer(int destX, int destY, int width, int height, int src)
        __asm__("cPS2GraphicsMan_uploadImageToDrawBuffer");
    bool clipLineSegment(tBxVertex* verts, t4Vector* points, int* codes) __asm__("cPS2GraphicsMan_clipLineSegment");
    void drawTrailRibbons(BoardTrailInfoT* strips, int n, int firstRing, int secondRing, int textured,
                          float alphaScale, float alphaStep)
        __asm__("cPS2GraphicsMan_drawTrailRibbons");
    void drawTrailRibbonsOwnAlpha(BoardTrailInfoT* strips, int n, int firstRing, int secondRing, int textured)
        __asm__("cPS2GraphicsMan_drawTrailRibbonsOwnAlpha");
    unsigned int CheckProjectiveTexturesHits(const t4Vector& boxMin, const t4Vector& boxMax)
        __asm__("cPS2GraphicsMan_CheckProjectiveTexturesHits");
    void sendWakeRibbon(tBxVertex** strips, int start, int ring, int count, int firstRow, int secondRow,
                        float alphaStart, float dt)
        __asm__("cPS2GraphicsMan_sendWakeRibbon");
    virtual void SetViewportWindow1(const tRect& rect, int applyScreenOffset)
        __asm__("cPS2GraphicsMan_SetViewportWindow1");
    int getDisplayBufferWidth() __asm__("cPS2GraphicsMan_getDisplayBufferWidth");
    int getNumViews() __asm__("cPS2GraphicsMan_getNumViews");
    virtual void SetView(float rx, float ry, float rz, const t4Vector& pos) __asm__("cPS2GraphicsMan_SetView");
    virtual void SetView1(const t4Matrix& viewMat) __asm__("cPS2GraphicsMan_SetView1");
    virtual const t4Matrix* GetView() __asm__("cPS2GraphicsMan_GetView__FPv");
    virtual void AppendView(const t4Matrix& mat) __asm__("cPS2GraphicsMan_AppendView");
    virtual void TranslateView(const t4Vector& pos) __asm__("cPS2GraphicsMan_TranslateView");
    virtual void RotateView(float angle, const t4Vector& axis) __asm__("cPS2GraphicsMan_RotateView");
    virtual bool IsRenderReady() __asm__("cPS2GraphicsMan_IsRenderReady__FPv");
    virtual bool IsRenderIdle() __asm__("cPS2GraphicsMan_IsRenderIdle__FPv");
    virtual void DrawCharModel(const tMdfModelHeader* mdfheader, const char* base, float, int shadow, int)
        __asm__("cPS2GraphicsMan_DrawCharModel");
    void writeFrameRegPacket(ulong** pp, int frameMask, int mode)
        __asm__("cPS2GraphicsMan_writeFrameRegPacket");
    virtual void GetMeshQuad(const tInstanceRecord* obj, int idx, t3Vector* pos, t2Vector* uv, tARGB* col)
        __asm__("cPS2GraphicsMan_GetMeshQuad");
    virtual void RenderSpline(const t4Matrix& BezMat, const tARGB& col, int n) __asm__("cPS2GraphicsMan_RenderSpline");
    virtual void SetLensFXCallBack(void* callback, void* callbackArg)
        __asm__("cPS2GraphicsMan_SetLensFXCallBack__FPvii");
    virtual void ResolveCharModel(tMdfModelHeader* baseInModel, char* base, int* tbl, int& count,
                                  tMdfBlendedMatrix* slots, float* morphWeights)
        __asm__("cPS2GraphicsMan_ResolveCharModel");
    virtual void RenderBoardWake(tBoardWakeVertex** verts, int numSegmentsWide, int startIndex, int numIndices,
                                 int stripLength, float alphaMultiplier, float alphaDelta)
        __asm__("cPS2GraphicsMan_RenderBoardWake");
    virtual void SetScreenClearColour(const tRGB& col) __asm__("cPS2GraphicsMan_SetScreenClearColour");
    virtual void GetViewportPerspective(float& fov, float& minz, float& maxz)
        __asm__("cPS2GraphicsMan_GetViewportPerspective");
    virtual void DrawString3D(cFont& font, float x, float y, const char* text, float sx, float sy, float su, float sv,
                              const tARGB& color, float z)
        __asm__("cPS2GraphicsMan_DrawString3D");
    virtual void DrawString3D1(cFont& font, float x, float y, const unsigned short* wideText, float sx, float sy,
                               float su, float sv, const tARGB& color, float z)
        __asm__("cPS2GraphicsMan_DrawString3D1");
    virtual cGridMesh* CreateGridMesh(int width, int height, int flags) __asm__("cPS2GraphicsMan_CreateGridMesh");
    virtual void DrawCharShadowModel(const tMdfModelHeader* baseModel, const char* base, const tARGB& col)
        __asm__("cPS2GraphicsMan_DrawCharShadowModel");
    virtual int AddTexture1(const char* pixels, const char* name, unsigned int width, unsigned int height,
                            unsigned int mipmapCount, int texelFormat, int clutFormat, const char* clutData,
                            int lockType, int copyMem, int bindId)
        __asm__("cPS2GraphicsMan_AddTexture1");
    virtual void SetNewTextureData1(int texId, const char* pixels, unsigned int width, unsigned int height,
                                    unsigned int mipCount, int texelFormat, int clutFormat, const char* clutData,
                                    int copyData)
        __asm__("cPS2GraphicsMan_SetNewTextureData1");
    virtual void ShadowClearLockTexture(int idx, const tARGB& color) __asm__("cPS2GraphicsMan_ShadowClearLockTexture");
    virtual void SetShadowCharMatrices(const t4Matrix& mat, const t4Vector& sscale, const t4Vector& strans)
        __asm__("cPS2GraphicsMan_SetShadowCharMatrices");
    virtual int AddLockedFrameTexture(int, int, int) __asm__("cPS2GraphicsMan_AddLockedFrameTexture__FPv");
    virtual void AddProjectiveTexture(const t4Vector& pos, const t4Matrix& clipMat, const t4Matrix& projMat,
                                      float intensity, int i)
        __asm__("cPS2GraphicsMan_AddProjectiveTexture");
    virtual int ClipBoundBox(const t4vect& minp, const t4vect& maxp, const t4Matrix& mat)
        __asm__("cPS2GraphicsMan_ClipBoundBox");
    t4Vector projectToScreen(t4Vector* point) __asm__("cPS2GraphicsMan_projectToScreen");
    t4Vector transformByNetMatrix(t4Vector* point) __asm__("cPS2GraphicsMan_transformByNetMatrix");
    // Overrides of base-class virtuals: the functions retail's vtable holds in their slots.
    virtual void DrawFrame() __asm__("cPS2GraphicsMan_DrawFrame");
    virtual void DrawRotatedSprite(const t4Vector& pos, const t2Vector& halfSize, const t2Vector& uv0,
                                   const t2Vector& uv1, const tARGB& colour, float rotationRads, int numPass)
        __asm__("cPS2GraphicsMan_DrawRotatedSprite");
    virtual void DrawSprite(const t4Vector& pos, const t2Vector& halfSize, const t2Vector& uv0, const t2Vector& uv1,
                            const tARGB& colour)
        __asm__("cPS2GraphicsMan_DrawSprite");
    virtual bool GetDTV() const __asm__("cPS2GraphicsMan_GetDTV__FPv");
    virtual t4Matrix GetNetMatrix() __asm__("cPS2GraphicsMan_GetNetMatrix");
    virtual t4Vector GetScreenCoord(const t4Vector& point) __asm__("cPS2GraphicsMan_GetScreenCoord");
    virtual tARGB GetTexel(unsigned int textureId, float u, float v, int filter) __asm__("cPS2GraphicsMan_GetTexel");
    virtual tRect GetViewportWindow() __asm__("cPS2GraphicsMan_GetViewportWindow");
    virtual void Init() __asm__("cPS2GraphicsMan_Init");
    virtual void RenderDynamicParticleEmitter1(const cDynamicColourEmitter* emitter)
        __asm__("cPS2GraphicsMan_RenderDynamicParticleEmitter1");
    virtual void RenderIndexedTriList(int NumTris, int NumVerts, const unsigned char* Indices, const t3Vector* P,
                                      const t2Vector* UV, const tARGB* Color, const t3Vector& Offset)
        __asm__("cPS2GraphicsMan_RenderIndexedTriList");
    virtual void RenderLineStrip(int numverts, const tBxVertex* verts, int isstatic)
        __asm__("cPS2GraphicsMan_RenderLineStrip");
    virtual void RenderModel(const tInstanceRecord* pInstance, const tMaterialBlockRecord* material,
                             const t4Matrix& BMat, float opacity, const t4Matrix* animmats, const t4Matrix* TexMat,
                             int flags)
        __asm__("cPS2GraphicsMan_RenderModel");
    // cGraphicsMan's other RenderModel, unchanged: declared again because the override above hides it (g++ 2.95 has
    // no member using-declarations).
    virtual void RenderModel(const tInstanceRecord* obj, const t4Matrix* animMats, const t4Matrix* texMat,
                             int renderFlags) __asm__("cGraphicsMan_RenderModel");
    virtual void RenderParticleEmitter(const tParticleEmitter& emitter)
        __asm__("cPS2GraphicsMan_RenderParticleEmitter");
    virtual void TakeScreenGrab(const tScreenGrabHandle& screenGrabHandle) __asm__("cPS2GraphicsMan_TakeScreenGrab");
    static int GS_Revision() __asm__("cPS2GraphicsMan_GS_Revision");
    static int GS_ID() __asm__("cPS2GraphicsMan_GS_ID");
    static int GetCurrentField() __asm__("cPS2GraphicsMan_GetCurrentField");
    static int WaitVSync() __asm__("cPS2GraphicsMan_WaitVSync");

    static char depthFogTableArray[] __asm__("cPS2GraphicsMan_depthFogTableArray");
    static char intcHandlerTable[] __asm__("cPS2GraphicsMan_intcHandlerTable");
    static int trailRibbonFirstFlag __asm__("cPS2GraphicsMan_trailRibbonFirstFlag");
    static int triStripFirstFlag __asm__("cPS2GraphicsMan_triStripFirstFlag");
    static int wakeRibbonFirstFlag __asm__("cPS2GraphicsMan_wakeRibbonFirstFlag");
    static t4Vector vifMaskPath3Quad __asm__("cPS2GraphicsMan_vifMaskPath3Quad");
    static ulong flipPacketBuffer[] __asm__("cPS2GraphicsMan_flipPacketBuffer");
};

// --- layout checks

CHECK_OFFSET(tTVDisplayFormat, mDisplayFormat, 0x00);
CHECK_OFFSET(tTVDisplayFormat, mfTVYOffset, 0x04);
CHECK_OFFSET(tTVDisplayFormat, mfTVYScale, 0x08);
CHECK_OFFSET(tTVDisplayFormat, mfXAspectAdjust, 0x0C);
CHECK_OFFSET(tTVDisplayFormat, mfYAspectAdjust, 0x10);
CHECK_SIZE(tTVDisplayFormat, 0x14);

CHECK_OFFSET(tProjTexInfo, mShdwProjPos, 0x00);
CHECK_OFFSET(tProjTexInfo, mShdwClipMat, 0x10);
CHECK_OFFSET(tProjTexInfo, mShdwProjMat, 0x50);
CHECK_OFFSET(tProjTexInfo, mShdwIntensity, 0x90);
CHECK_OFFSET(tProjTexInfo, mShdwTexID, 0x94);
CHECK_OFFSET(tProjTexInfo, unk_98, 0x98);
CHECK_SIZE(tProjTexInfo, 0xA0);

CHECK_OFFSET(sViewportStack, mWindow, 0x000);
CHECK_OFFSET(sViewportStack, mProjParams, 0x010);
CHECK_OFFSET(sViewportStack, mZBias, 0x01C);
CHECK_OFFSET(sViewportStack, mProjectionType, 0x020);
CHECK_OFFSET(sViewportStack, mPerspFar, 0x024);
CHECK_OFFSET(sViewportStack, mPerspFov, 0x028);
CHECK_OFFSET(sViewportStack, mSortZFar, 0x02C);
CHECK_OFFSET(sViewportStack, mClipMin, 0x030);
CHECK_OFFSET(sViewportStack, mClipMax, 0x040);
CHECK_OFFSET(sViewportStack, mSortZScale, 0x050);
CHECK_OFFSET(sViewportStack, mScreenMatrix, 0x060);
CHECK_OFFSET(sViewportStack, mWorld, 0x0A0);
CHECK_OFFSET(sViewportStack, mView, 0x0E0);
CHECK_OFFSET(sViewportStack, mGuardBandMatrix, 0x120);
CHECK_OFFSET(sViewportStack, mGuardScale, 0x160);
CHECK_OFFSET(sViewportStack, mGuardOffset, 0x170);
CHECK_OFFSET(sViewportStack, mViewProj, 0x180);
CHECK_OFFSET(sViewportStack, mNetMatrix, 0x1C0);
CHECK_OFFSET(sViewportStack, mScreenScale, 0x200);
CHECK_OFFSET(sViewportStack, mScreenOffset, 0x210);
CHECK_OFFSET(sViewportStack, mScissor, 0x220);
CHECK_OFFSET(sViewportStack, mDeferScissorIndex, 0x228);
CHECK_OFFSET(sViewportStack, unk_22C, 0x22C);
CHECK_SIZE(sViewportStack, 0x230);

CHECK_OFFSET(cPS2GraphicsMan, m_screenOffset, 0x000);
CHECK_OFFSET(cPS2GraphicsMan, m_AIUpdatesPerRender, 0x008);
CHECK_OFFSET(cPS2GraphicsMan, m_PatchSpecularTextureId, 0x02C);
CHECK_OFFSET(cPS2GraphicsMan, m_SnowSparkleTextureId, 0x04C);
CHECK_OFFSET(cPS2GraphicsMan, m_RimTextureId, 0x06C);
CHECK_OFFSET(cPS2GraphicsMan, m_isInNIS, 0x08C);
CHECK_OFFSET(cPS2GraphicsMan, m_DrawDistance, 0x0CC);
CHECK_OFFSET(cPS2GraphicsMan, m_FogDensity, 0x0EC);
CHECK_OFFSET(cPS2GraphicsMan, m_FogColourR, 0x10C);
CHECK_OFFSET(cPS2GraphicsMan, m_FogColourG, 0x12C);
CHECK_OFFSET(cPS2GraphicsMan, m_FogColourB, 0x14C);
CHECK_OFFSET(cPS2GraphicsMan, m_FogNear, 0x16C);
CHECK_OFFSET(cPS2GraphicsMan, m_FogFar, 0x18C);
CHECK_OFFSET(cPS2GraphicsMan, m_ScreenTintScaleR, 0x1AC);
CHECK_OFFSET(cPS2GraphicsMan, m_ScreenTintScaleG, 0x1CC);
CHECK_OFFSET(cPS2GraphicsMan, m_ScreenTintScaleB, 0x1EC);
CHECK_OFFSET(cPS2GraphicsMan, m_ScreenTintOffsetR, 0x20C);
CHECK_OFFSET(cPS2GraphicsMan, m_ScreenTintOffsetG, 0x22C);
CHECK_OFFSET(cPS2GraphicsMan, m_ScreenTintOffsetB, 0x24C);
CHECK_OFFSET(cPS2GraphicsMan, mFarPlane, 0x26C);
CHECK_OFFSET(cPS2GraphicsMan, mViewIndex, 0x274);
CHECK_OFFSET(cPS2GraphicsMan, mNumTextureFiles, 0x278);
CHECK_OFFSET(cPS2GraphicsMan, mTextureFiles, 0x27C);
CHECK_OFFSET(cPS2GraphicsMan, mNumTexRefs, 0xE80);
CHECK_OFFSET(cPS2GraphicsMan, m_pCurrentDrawState, 0xE84);
CHECK_OFFSET(cPS2GraphicsMan, m_activeDrawState, 0xED8);
CHECK_OFFSET(cPS2GraphicsMan, m_pCurrentTextureState, 0xEEC);
CHECK_OFFSET(cPS2GraphicsMan, m_textureStateStack, 0xEF0);
CHECK_OFFSET(cPS2GraphicsMan, m_activeTextureState, 0xF00);
CHECK_OFFSET(cPS2GraphicsMan, m_constantColours, 0xF04);
CHECK_OFFSET(cPS2GraphicsMan, m_lastConstantColours, 0xF24);
CHECK_OFFSET(cPS2GraphicsMan, mSkipNextPageFlip, 0xF44);
CHECK_OFFSET(cPS2GraphicsMan, m_blendedMatrixHistory, 0xF48);
CHECK_OFFSET(cPS2GraphicsMan, m_blendedMatrixHistorySize, 0xF4C);
CHECK_OFFSET(cPS2GraphicsMan, mSpecTexID, 0x10A8);
CHECK_OFFSET(cPS2GraphicsMan, mPatchSpecTexID, 0x10AC);
CHECK_OFFSET(cPS2GraphicsMan, mViewportDepth, 0x10DC);
CHECK_OFFSET(cPS2GraphicsMan, mViewStack, 0x10E0);
CHECK_OFFSET(cPS2GraphicsMan, mViewStackIdx, 0x13E0);
CHECK_OFFSET(cPS2GraphicsMan, mCurrentView, 0x13E4);
CHECK_OFFSET(cPS2GraphicsMan, mpScratchpad, 0x13E8);
CHECK_OFFSET(cPS2GraphicsMan, mNumShdw, 0x13EC);
CHECK_OFFSET(cPS2GraphicsMan, mProjTextures, 0x13F0);
CHECK_OFFSET(cPS2GraphicsMan, mpDeferMan, 0x18F0);
CHECK_OFFSET(cPS2GraphicsMan, mTexMan, 0x18F4);
CHECK_OFFSET(cPS2GraphicsMan, mTextureUploaded, 0x18F8);
CHECK_OFFSET(cPS2GraphicsMan, mTextureAdded, 0x3838);
CHECK_OFFSET(cPS2GraphicsMan, unk_5778, 0x5778);
CHECK_OFFSET(cPS2GraphicsMan, mWorld, 0x5780);
CHECK_OFFSET(cPS2GraphicsMan, mView, 0x57C0);
CHECK_OFFSET(cPS2GraphicsMan, mGuardBandMatrix, 0x5800);
CHECK_OFFSET(cPS2GraphicsMan, mGuardScale, 0x5840);
CHECK_OFFSET(cPS2GraphicsMan, mGuardOffset, 0x5850);
CHECK_OFFSET(cPS2GraphicsMan, mViewProj, 0x5860);
CHECK_OFFSET(cPS2GraphicsMan, mNetMatrix, 0x58A0);
CHECK_OFFSET(cPS2GraphicsMan, mScreenScale, 0x58E0);
CHECK_OFFSET(cPS2GraphicsMan, mScreenOffset, 0x58F0);
CHECK_OFFSET(cPS2GraphicsMan, mScissor, 0x5900);
CHECK_OFFSET(cPS2GraphicsMan, mPerspFov, 0x5908);
CHECK_OFFSET(cPS2GraphicsMan, mPerspFar, 0x590C);
CHECK_OFFSET(cPS2GraphicsMan, mSortZFar, 0x5910);
CHECK_OFFSET(cPS2GraphicsMan, unk_5914, 0x5914);
CHECK_OFFSET(cPS2GraphicsMan, mSortZScale, 0x5920);
CHECK_OFFSET(cPS2GraphicsMan, mViewScreenMatrix, 0x5930);
CHECK_OFFSET(cPS2GraphicsMan, mViewScissor, 0x59B0);
CHECK_OFFSET(cPS2GraphicsMan, mNumViews, 0x59C0);
CHECK_OFFSET(cPS2GraphicsMan, NumDisplayModes, 0x59C4);
CHECK_OFFSET(cPS2GraphicsMan, CurrentDisplayMode, 0x59C8);
CHECK_OFFSET(cPS2GraphicsMan, DisplayModes, 0x59CC);
CHECK_OFFSET(cPS2GraphicsMan, mDither, 0x59D0);
CHECK_OFFSET(cPS2GraphicsMan, unk_59D4, 0x59D4);
CHECK_OFFSET(cPS2GraphicsMan, mDitherMatrix, 0x59E0);
CHECK_OFFSET(cPS2GraphicsMan, mFilterEnabled, 0x59E8);
CHECK_OFFSET(cPS2GraphicsMan, mBrightnessColour, 0x59EC);
CHECK_OFFSET(cPS2GraphicsMan, mScreenAlpha, 0x59F8);
CHECK_OFFSET(cPS2GraphicsMan, mScreenBrightness, 0x59FC);
CHECK_OFFSET(cPS2GraphicsMan, mVifCursor, 0x5A00);
CHECK_OFFSET(cPS2GraphicsMan, mVifHalfStart, 0x5A04);
CHECK_OFFSET(cPS2GraphicsMan, mpVifBuffRaw, 0x5A08);
CHECK_OFFSET(cPS2GraphicsMan, mVifBuffBase, 0x5A0C);
CHECK_OFFSET(cPS2GraphicsMan, mBuildIndex, 0x5A10);
CHECK_OFFSET(cPS2GraphicsMan, mGifCursor, 0x5A14);
CHECK_OFFSET(cPS2GraphicsMan, mGifHalfStart, 0x5A18);
CHECK_OFFSET(cPS2GraphicsMan, mpGifBuffRaw, 0x5A1C);
CHECK_OFFSET(cPS2GraphicsMan, mGifBuffBase, 0x5A20);
CHECK_OFFSET(cPS2GraphicsMan, mGifBuildIndex, 0x5A24);
CHECK_OFFSET(cPS2GraphicsMan, mStripPacketStart, 0x5A28);
CHECK_OFFSET(cPS2GraphicsMan, mStripCursor, 0x5A2C);
CHECK_OFFSET(cPS2GraphicsMan, mFBWidth, 0x5A30);
CHECK_OFFSET(cPS2GraphicsMan, mFBHeight, 0x5A34);
CHECK_OFFSET(cPS2GraphicsMan, mDisplayFormat, 0x5A38);
CHECK_OFFSET(cPS2GraphicsMan, mCurrentFBFormat, 0x5A3C);
CHECK_OFFSET(cPS2GraphicsMan, mCurrentZBFormat, 0x5A40);
CHECK_OFFSET(cPS2GraphicsMan, mInterlace, 0x5A44);
CHECK_OFFSET(cPS2GraphicsMan, mFieldMode, 0x5A46);
CHECK_OFFSET(cPS2GraphicsMan, mOutputMode, 0x5A48);
CHECK_OFFSET(cPS2GraphicsMan, unk_5A4A, 0x5A4A);
CHECK_OFFSET(cPS2GraphicsMan, mDTV, 0x5A4C);
CHECK_OFFSET(cPS2GraphicsMan, mFrameBufferWidth, 0x5A50);
CHECK_OFFSET(cPS2GraphicsMan, mDisplayWidth, 0x5A54);
CHECK_OFFSET(cPS2GraphicsMan, mDisplayHeight, 0x5A58);
CHECK_OFFSET(cPS2GraphicsMan, mDisplayBufferWidth, 0x5A5C);
CHECK_OFFSET(cPS2GraphicsMan, mMagV, 0x5A60);
CHECK_OFFSET(cPS2GraphicsMan, mMagH, 0x5A64);
CHECK_OFFSET(cPS2GraphicsMan, mDisplayPages, 0x5A68);
CHECK_OFFSET(cPS2GraphicsMan, mDrawPages, 0x5A6C);
CHECK_OFFSET(cPS2GraphicsMan, mZBufferPages, 0x5A70);
CHECK_OFFSET(cPS2GraphicsMan, mCurrentFrameCount, 0x5A74);
CHECK_OFFSET(cPS2GraphicsMan, mDrawBufferPage, 0x5A78);
CHECK_OFFSET(cPS2GraphicsMan, mDisplayBufferPage, 0x5A7C);
CHECK_OFFSET(cPS2GraphicsMan, mCurrentZBufferPage, 0x5A80);
CHECK_OFFSET(cPS2GraphicsMan, mCurrentFrameBufferPage, 0x5A84);
CHECK_OFFSET(cPS2GraphicsMan, mDisplayBufferAddress, 0x5A88);
CHECK_OFFSET(cPS2GraphicsMan, mKickState, 0x5A8C);
CHECK_OFFSET(cPS2GraphicsMan, mBufState, 0x5A90);
CHECK_OFFSET(cPS2GraphicsMan, mInFlightIndex, 0x5A98);
CHECK_OFFSET(cPS2GraphicsMan, mInFlightVif2, 0x5A9C);
CHECK_OFFSET(cPS2GraphicsMan, mInFlightGif2, 0x5AA0);
CHECK_OFFSET(cPS2GraphicsMan, mQueuedIndex, 0x5AA4);
CHECK_OFFSET(cPS2GraphicsMan, mQueuedVif1, 0x5AA8);
CHECK_OFFSET(cPS2GraphicsMan, mQueuedVif2, 0x5AAC);
CHECK_OFFSET(cPS2GraphicsMan, mQueuedGif1, 0x5AB0);
CHECK_OFFSET(cPS2GraphicsMan, mQueuedGif2, 0x5AB4);
CHECK_OFFSET(cPS2GraphicsMan, mMinFlipWait, 0x5AB8);
CHECK_OFFSET(cPS2GraphicsMan, mVblankCounter, 0x5ABC);
CHECK_OFFSET(cPS2GraphicsMan, mIntcHandlerId, 0x5AC0);
CHECK_OFFSET(cPS2GraphicsMan, mDmacHandlerId, 0x5AC4);
CHECK_OFFSET(cPS2GraphicsMan, mKickSema, 0x5AC8);
CHECK_OFFSET(cPS2GraphicsMan, mQueueMutex, 0x5ACC);
CHECK_OFFSET(cPS2GraphicsMan, mKickThreadId, 0x5AD0);
CHECK_OFFSET(cPS2GraphicsMan, unk_5AD4, 0x5AD4);
CHECK_OFFSET(cPS2GraphicsMan, mKickThreadStack, 0x5AE0);
CHECK_OFFSET(cPS2GraphicsMan, mClearColour, 0x6AE0);
CHECK_OFFSET(cPS2GraphicsMan, unk_6AE4, 0x6AE4);
CHECK_OFFSET(cPS2GraphicsMan, mScreenMatrix, 0x6AF0);
CHECK_OFFSET(cPS2GraphicsMan, mScreenWorld, 0x6B30);
CHECK_OFFSET(cPS2GraphicsMan, mClipMin, 0x6B70);
CHECK_OFFSET(cPS2GraphicsMan, mClipMax, 0x6B80);
CHECK_OFFSET(cPS2GraphicsMan, mMatricesValid, 0x6B90);
CHECK_OFFSET(cPS2GraphicsMan, mTVDisplayFormat, 0x6B94);
CHECK_OFFSET(cPS2GraphicsMan, unk_6BA8, 0x6BA8);
CHECK_OFFSET(cPS2GraphicsMan, mIrradianceInfo, 0x6BB0);
CHECK_OFFSET(cPS2GraphicsMan, unk_6C50, 0x6C50);
CHECK_OFFSET(cPS2GraphicsMan, unk_6C54, 0x6C54);
CHECK_OFFSET(cPS2GraphicsMan, mDepthFogEntries, 0x6C64);
CHECK_OFFSET(cPS2GraphicsMan, mScreenTint, 0x6CA4);
CHECK_OFFSET(cPS2GraphicsMan, mLightGlow, 0x6CD4);
CHECK_OFFSET(cPS2GraphicsMan, mPhase2Callback, 0x6D0C);
CHECK_OFFSET(cPS2GraphicsMan, mPhase2CallbackArg, 0x6D10);
CHECK_OFFSET(cPS2GraphicsMan, mShinyBoarder, 0x6D14);
CHECK_OFFSET(cPS2GraphicsMan, unk_6D18, 0x6D18);
CHECK_OFFSET(cPS2GraphicsMan, mViewportStack, 0x6D20);
CHECK_SIZE(cPS2GraphicsMan, 0x75E0);

// The graphics manager: GrMan holds what cSSXApp_init got from cGraphicsMan::construct() (On Tour: GrMan), and
// the cGraphicsMan constructor stores itself in the class static (cGraphicsMan::TheGraphicsMan). Both point to the
// one cPS2GraphicsMan.
extern cPS2GraphicsMan* GrMan;
extern cPS2GraphicsMan* cGraphicsMan_TheGraphicsMan;

extern void* cPS2GraphicsMan_vtbl[];
extern void* SPRMan;

extern "C" int morton_spreadByte(int value);
extern "C" void func_0036A428(void* self, void* mat, int idx);
extern "C" void func_00386128(void* self, int rows, int pitch, char* dst, char* src);
extern "C" void gs_uploadImage(void* self, int src, int dbp, int w, int height, int dbw, int psm, int dsax, int dsay);
extern "C" void lineStripPacket_addVertex(sPartGsCtx* ctx, sPartGsVtx* vtx, sPartGsPos* pos);
extern "C" void lineStripPacket_beginStrip(sPartGsCtx* ctx, sPartGsVtx* stripVertex, sPartGsPos* pos);
extern "C" void lineStripPacket_closeStrip(void* self);
extern "C" void* cPS2GraphicsMan_cPS2GraphicsMan(cPS2GraphicsMan* self);
extern "C" void* lineStripPacket_open(void* self, unsigned int* src);
void cPS2GraphicsMan__cPS2GraphicsMan(void* vself, int flags) __asm__("cPS2GraphicsMan__cPS2GraphicsMan__FPv");

#endif /* RENDER_PS2GRAPHICSMAN_H */
