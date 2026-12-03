// Host platform layer: plat/gfx, the null twins of the other renderer factories (notes/port/PLATFORM.md plat/gfx;
// notes/port/INVENTORY.md §8). Never compiled by the PS2 build.
//
// EA's factories pick the platform subclass of each generic renderer class. Per factory, on the host:
//   cGraphicsMan_construct      cPS2GraphicsMan   -> cNullGraphicsMan (nullgraphicsman.h)
//   cBezierMan_construct        cPS2BezierMan     -> cNullBezierMan: its Init allocates three VIF packet caches
//                               (300 KB) and its drawing builds VIF / GIF packets in the uncached mirror, on the
//                               scratchpad and through cPS2GraphicsMan's own defer manager (mpDeferMan,
//                               computeMatrices), which the null renderer does not have
//   cLensFxMan_construct        cPS2LensFxMan     -> cNullLensFxMan: its one platform slot, sampleZBuffer, reads the
//                               GS depth buffer back over the GIF
//   cLightMan_construct         cPS2LightMan      kept: the light array, the dynamic lights and the channel masks are
//                               plain memory (render/font.cpp, render/lightman.cpp); no register, scratchpad or
//                               cPS2GraphicsMan member is touched
//   cChunkResolve_construct     cPS2ChunkResolve  kept: the pointer fixups of streamed models, instances and patches
//                               are memory work the game's collision and world code read; the model DMA packets it
//                               patches in place stay in memory (the D3D11 renderer converts them); textures go to
//                               the renderer through cGraphicsMan's AddTexture / RemoveTexture slots
//   CreateGridMesh (virtual)    cPS2GridMesh      -> cNullGridMesh (nullgraphicsman.h)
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
#pragma clang diagnostic pop

#include "gfxslots.h"

/**
 * cNullBezierMan: the terrain patch manager with no patch cache. The LOD distances, the light-map start and the
 * render switches are kept (the world code sets and reads them); patches are accepted and dropped.
 * TODO(plat/gfx): the D3D11 renderer's Bezier terrain (PLATFORM.md plat/gfx step 5) tessellates the added patches.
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
    virtual void EnableWireMode(int enable);
    virtual void EnableLightMaps(int enable);
    virtual void EnableShadows(int enable);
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
};

/**
 * cNullLensFxMan: the lens flare manager. The halos, their processing and drawing are the generic cLensFxMan's; only
 * the depth-buffer test is the platform's. With nothing drawn, every halo is unoccluded.
 * TODO(plat/gfx): the D3D11 renderer tests the halo rectangle against its depth buffer (a query or a readback).
 */
class cNullLensFxMan : public cLensFxMan {
public:
    cNullLensFxMan() {}
    virtual ~cNullLensFxMan() {}
    virtual int sampleZBuffer(cHalo* halo, float* visibility);
};

#endif /* HOST_GFX_NULLFACTORIES_H */
