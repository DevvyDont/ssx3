#ifndef VISUALFX_FOG_H
#define VISUALFX_FOG_H
#pragma interface

// cFogParticleMan / cPS2FogParticleMan: the camera-facing fog sprites drawn for placed fog-sphere instances (EA source
// d:/ssx/code/source/visualfx/fog.cpp: the preview's asserts pair the sort comparator cFogParticleMan__FogSortFuc with it; retail
// unit visualfx/fog, plus the two destructors in src/visualfx/worldlightman.cpp). One instance, cGame::FogMan
// (main/game.h +0x18): cMemMan_alloc(0x3010, "cPS2FogParticleMan") + cFogParticleMan ctor cFogParticleMan_cFogParticleMan + the
// cPS2FogParticleMan vtable cPS2FogParticleMan_vtbl stored inline + 256 sprites constructed at +0x10
// (cGame::loadTrack).
//   cFogParticleMan     0x8 (On Tour 0x8): miNumSphere + vptr. Vtable cFogParticleMan_vtbl: 1 dtor cFogParticleMan__cFogParticleMan, 2
//                       addFogInstance and 3 platformrender pure (__pure_virtual). render (cFogParticleMan_render) is
//                       non-virtual. Static mSortKey = cFogParticleMan_mSortKey (0x800 bytes: 256 tFogSortKey; On Tour has 128).
//   cPS2FogParticleMan  0x3010: + 256 tFogSprite. Vtable cPS2FogParticleMan_vtbl: 1 dtor _$_18cPS2FogParticleMan, 2 addFogInstance
//                       cPS2FogParticleMan_addFogInstance, 3 platformrender cPS2FogParticleMan_platformrender.
//
// Real C++ classes (`#pragma interface`; the vtable equates after each class bind g++'s vtable names to the retail
// tables). cFogParticleMan's destructor is inline (cPS2FogParticleMan's destructor inlines it: retail stores only
// cFogParticleMan_vtbl); its out-of-line copy cFogParticleMan__cFogParticleMan (visualfx/all_in_one_visualfx) is
// written as
// a C function. Evidence tags: [R] ctor/dtors/allocation; [U] matched retail use; [O] SSX On Tour's DWARF
// (cFogParticleMan, tFogSortKey; its cPSPFogParticleMan is a different platform class).

#include "layout.h"
#include "vtable.h"
#include "bx/math3d.h"
#include "bx/memman.h"                  // __builtin_delete (the destructors' delete)

// One sort key per queued sprite (On Tour tFogSortKey, 8 bytes).
struct tFogSortKey {
    int mIdx;                       // 0x000 [O]; [U] addFogInstance stores the sprite index
    int miZ;                        // 0x004 [O]; [U] addFogInstance stores the view depth; _FogSortFuc (cFogParticleMan__FogSortFuc)
                                    //       sorts far-to-near on it
};

CHECK_OFFSET(tFogSortKey, mIdx, 0x00);
CHECK_OFFSET(tFogSortKey, miZ, 0x04);
CHECK_SIZE(tFogSortKey, 0x8);

// One queued screen-space fog sprite (0x30; addFogInstance/platformrender; no On Tour twin).
struct tFogSprite {
    t4Vector mTopLeft;              // 0x000 [U] addFogInstance: screen position - half size; platformrender
    t4Vector mBottomRight;          // 0x010 [U] addFogInstance: screen position + half size
    float mColour[4];               // 0x020 [U] addFogInstance: {alpha, r, g, b} * 128 (GS colour scale);
                                    //       platformrender packs them

    // [R] cGame::loadTrack runs the empty constructor loop over cPS2FogParticleMan's 256 sprites.
    tFogSprite() {}
};

CHECK_OFFSET(tFogSprite, mTopLeft, 0x00);
CHECK_OFFSET(tFogSprite, mBottomRight, 0x10);
CHECK_OFFSET(tFogSprite, mColour, 0x20);
CHECK_SIZE(tFogSprite, 0x30);

struct tParticleInstanceRecord;

struct cFogParticleMan {
    int miNumSphere;                // 0x000 [O]; [R] ctor cFogParticleMan_cFogParticleMan zeroes it; [U] render sorts mSortKey[0..n),
                                    //       draws (slot 3) and clears it; addFogInstance appends (lw/sw, and lhu for
                                    //       its unsigned-short index)
    // vptr at 0x004: [R] the ctor stores cFogParticleMan_vtbl (dtor + 2 pure virtuals); render calls slot 3

    cFogParticleMan() __asm__("cFogParticleMan_cFogParticleMan");

    // The virtuals, in retail slot order (cFogParticleMan_vtbl).
    virtual ~cFogParticleMan() {}
    virtual void addFogInstance(tParticleInstanceRecord* const* instances, int count, int clip) = 0;
    virtual void platformrender() = 0;

    // Methods bound to their retail symbols by asm labels.
    void render() __asm__("cFogParticleMan_render");

    static char mSortKey[] __asm__("cFogParticleMan_mSortKey");
};

CHECK_OFFSET(cFogParticleMan, miNumSphere, 0x00);
CHECK_SIZE(cFogParticleMan, 0x8);
RETAIL_VTABLE_ALIAS("_vt$15cFogParticleMan", "cFogParticleMan_vtbl")

struct cPS2FogParticleMan : cFogParticleMan {
    // inherited from cFogParticleMan (0x000-0x007): miNumSphere, the vptr (0x004)
    char unk_008[0x8];              // 0x008 padding (On Tour's cPSPFogParticleMan keeps m_drawState here; retail has
                                    //       nothing: the sprite array is 16-aligned)
    tFogSprite mSprites[256];       // 0x010 [R] cGame::loadTrack constructs 256 x 0x30 at +0x10 (alloc 0x3010); [U]
                                    //       addFogInstance writes [miNumSphere++] (no bound check), platformrender
                                    //       reads [mSortKey[i].mIdx]

    // [R] cGame::loadTrack inlines it: the base constructor (out of line), cPS2FogParticleMan_vtbl, the sprites' loop.
    cPS2FogParticleMan() {}

    // The cFogParticleMan virtuals it overrides (cPS2FogParticleMan_vtbl slots 1-3).
    virtual ~cPS2FogParticleMan();
    virtual void addFogInstance(tParticleInstanceRecord* const* instances, int count, int clip)
        __asm__("cPS2FogParticleMan_addFogInstance");
    virtual void platformrender() __asm__("cPS2FogParticleMan_platformrender");
};

CHECK_OFFSET(cPS2FogParticleMan, unk_008, 0x08);
CHECK_OFFSET(cPS2FogParticleMan, mSprites, 0x10);
CHECK_SIZE(cPS2FogParticleMan, 0x3010);
RETAIL_VTABLE_ALIAS("_vt$18cPS2FogParticleMan", "cPS2FogParticleMan_vtbl")

extern void* cFogParticleMan_vtbl[];

#endif /* VISUALFX_FOG_H */
