// Host platform layer: plat/gfx, the null twins of the other renderer factories (docs/port/PLATFORM.md plat/gfx;
// docs/port/INVENTORY.md §8). Never compiled by the PS2 build.
//
// EA's factories pick the platform subclass of each generic renderer class. Per factory, on the host:
//   cGraphicsMan_construct      cPS2GraphicsMan   -> cNullGraphicsMan (nullgraphicsman.h)
//   cBezierMan_construct        cPS2BezierMan     -> cPCBezierMan (bezierman.h; cNullBezierMan with SSX3_GFX=null):
//                               its Init allocates three VIF packet caches
//                               (300 KB) and its drawing builds VIF / GIF packets in the uncached mirror, on the
//                               scratchpad and through cPS2GraphicsMan's own defer manager (mpDeferMan,
//                               computeMatrices), which the null renderer does not have
//   cLensFxMan_construct        cPS2LensFxMan     -> cNullLensFxMan: its one platform slot, sampleZBuffer, reads the
//                               GS depth buffer back over the GIF
//   cLightMan::construct         cPS2LightMan      kept: the light array, the dynamic lights and the channel masks are
//                               plain memory (render/font.cpp, render/ps2lightman.cpp); no register, scratchpad or
//                               cPS2GraphicsMan member is touched
//   cChunkResolve_construct     cPS2ChunkResolve  -> cPCChunkResolve (chunkresolve.h), which runs the PS2 class and
//                               then tells the renderer: the pointer fixups of streamed models, instances and patches
//                               are memory work the game's collision and world code read; the model DMA packets it
//                               patches in place stay in memory (the D3D11 renderer converts them); textures go to
//                               the renderer through cGraphicsMan's AddTexture / RemoveTexture slots; patches go to
//                               cPCBezierMan (their grids)
//   CreateGridMesh (virtual)    cPS2GridMesh      -> cNullGridMesh (nullgraphicsman.h)
//   (cGame::load's own new)      cPS2FogParticleMan -> cNullFogParticleMan through cFogParticleMan_construct (no retail
//                               factory: a HOST branch in main/game.cpp calls it); the PS2 class draws the fog
//                               volumes on the scratchpad and the GIF with cPS2GraphicsMan's own matrices
//   cVisualEffectsMan_construct, cAIVisualEffectsMan_construct: kept for now (in-game only, not on the boot path; no
//                               register or cPS2GraphicsMan member in their own methods); audited with the 3D work
#ifndef HOST_GFX_NULLFACTORIES_H
#define HOST_GFX_NULLFACTORIES_H

#ifndef SKIP_ASM
#define SKIP_ASM 1
#endif
#ifndef HOST
#define HOST 1
#endif
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Weverything"
#include "render/bezierman.h"
#include "visualfx/lensfx.h"
#include "visualfx/fog.h"
#pragma clang diagnostic pop

#include "gfxslots.h"

/**
 * Where cNullBezierMan reports the patches it is given (the PC renderer's 3D records, round S1): @p list is the PS2
 * queue the patch went to (0: 4 x 4, 1: 6 x 6, 2: 8 x 8, 3: mixed), or -1 when that queue was full and the PS2 would
 * have dropped it.
 */
typedef void (*tGfxPatchHook)(void* ctx, const tPatchRecord* patch, const unsigned char* edgeLods,
                              const int* textureIds, int clip, int list);

/** Sets the patch hook (0: none) and its context. */
void GfxSetPatchHook(tGfxPatchHook hook, void* ctx);

/**
 * Round G1: where cNullBezierMan::DrawPatches reports that the queued patches are drawn. The PS2's DrawPatches ends
 * with cPS2BezierMan::drawSnowSparkles over its 8 x 8 and mixed lists; the PC renderer's hook does that pass.
 */
typedef void (*tGfxPatchDrawHook)(void* ctx);

/** Round G1: sets the DrawPatches hook (0: none) and its context. */
void GfxSetPatchDrawHook(tGfxPatchDrawHook hook, void* ctx);

/**
 * cNullBezierMan: the terrain patch manager with no patch cache. The LOD distances, the light-map start and the
 * render switches are kept (the world code sets and reads them). AddPatch queues as cPS2BezierMan::AddPatch does
 * (uniform 4 x 4 / 6 x 6 / 8 x 8 lists of 900 / 220 / 50, a mixed list of 75, until ClearPatches) and reports each
 * patch to the patch hook; nothing is cached or drawn here.
 * The PC renderer's subclass, cPCBezierMan (bezierman.h), keeps the patches' grids.
 */
class cNullBezierMan : public cBezierMan {
public:
    cNullBezierMan();
    virtual ~cNullBezierMan();
    virtual void Init();
    virtual void Purge();
    virtual void SetNearLOD(float nearLOD);
    virtual void SetFarLOD(float farLOD);
    virtual float GetNearLOD();
    virtual float GetFarLOD();
    virtual void SetLmapStart(int lmapStart);
    virtual void EnableWireMode(bool enable);
    virtual void EnableLightMaps(bool enable);
    virtual void EnableShadows(bool enable);
    virtual int IsWireModeEnabled();
    virtual int IsLightMapsEnabled();
    virtual int IsShadowsEnabled();
    virtual void ClearPatches();
    virtual void DrawPatches();
    virtual void AddPatch(tPatchRecord* patch, const unsigned char* edgeLods, const int* textureIds, int clip);
    virtual void AddPatch(tPatchRecord* patch, const unsigned char* edgeLods, const int* textureIds, int clip,
                          tLightMats* lightMats);

protected:
    float mNearLOD;         ///< cm (cPS2BezierMan::mNearLODcm; Init: 3000)
    float mFarLOD;          ///< cm (Init: 15000)
    int mLmapStart;
    int mWireMode;
    int mLightMaps;
    int mShadows;
    int mNumQueued[4];      ///< patches queued since ClearPatches: 4 x 4, 6 x 6, 8 x 8, mixed (the PS2's counts)
};

/**
 * Where cNullLensFxMan::sampleZBuffer asks the PC renderer for a halo's depth test (round S7: cPCGraphicsMan::
 * zSampleHook); it answers as cPS2LensFxMan::sampleZBuffer does, or returns 0 while no answer has come back.
 */
typedef int (*tGfxZSampleHook)(void* ctx, cHalo* halo, float* visibility);
/** Sets the depth-test hook (0: none, every halo unoccluded) and its context. */
void GfxSetZSampleHook(tGfxZSampleHook hook, void* ctx);
/**
 * cNullLensFxMan: the lens flare manager. The halos, their processing and drawing are the generic cLensFxMan's; only
 * the depth-buffer test is the platform's: the PC renderer's hook (GfxSetZSampleHook), else every halo unoccluded.
 * The test runs from the frame callback (cLensFxMan::SampleLens), which the PS2's DMA thread calls before the second
 * DMA phase and the PC renderer calls in DrawFrame (round S7).
 */
class cNullLensFxMan : public cLensFxMan {
public:
    cNullLensFxMan() {}
    virtual ~cNullLensFxMan() {}
    virtual int sampleZBuffer(cHalo* halo, float* visibility);
};

/**
 * cNullFogParticleMan: the fog-volume particles. The generic cFogParticleMan::render sorts the sort keys and calls
 * platformrender under the draw state it pushed. With the PC renderer's hooks (GfxSetFogHooks, round S9) addFogInstance
 * queues the sprites there and platformrender draws them; without them the instances are dropped.
 */
class cNullFogParticleMan : public cFogParticleMan {
public:
    cNullFogParticleMan() {}
    virtual ~cNullFogParticleMan() {}
    virtual void addFogInstance(tParticleInstanceRecord* const* instances, int count, int clip);
    virtual void platformrender();
};

/**
 * The PC renderer's fog sprites (round S9): @p add projects the instances' points into its queue, setting the manager's
 * miNumSphere and cFogParticleMan_mSortKey as cPS2FogParticleMan::addFogInstance does; @p render draws the queue in
 * sort-key order (cPS2FogParticleMan::platformrender). Null hooks drop them.
 */
typedef void (*tGfxFogAddHook)(void* ctx, cFogParticleMan* man, void* instances, int count, int clip);
typedef void (*tGfxFogRenderHook)(void* ctx, cFogParticleMan* man);
void GfxSetFogHooks(tGfxFogAddHook add, tGfxFogRenderHook render, void* ctx);

/** The host's fog-particle factory (main/game.cpp's HOST branch of cGame::loadTrack; retail news the PS2 class). */
cFogParticleMan* cFogParticleMan_construct();

#endif /* HOST_GFX_NULLFACTORIES_H */
