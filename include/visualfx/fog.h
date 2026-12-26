#ifndef VISUALFX_FOG_H
#define VISUALFX_FOG_H
#pragma interface

// cFogParticleMan: the patches of fog that stand on the courses, sprites drawn from the farthest to the nearest.
// docs/classes/fog.md says where the names and offsets come from.

#include "layout.h"
#include "vtable.h"
#include "bx/math3d.h"
#include "render/argb.h"
#include "bx/memman.h"                  // __builtin_delete (the destructors' delete)

// One sort key per queued sprite.
struct tFogSortKey {
    int mIdx;                       // 0x000 the sprite
    int miZ;                        // 0x004 its depth
};

CHECK_OFFSET(tFogSortKey, mIdx, 0x00);
CHECK_OFFSET(tFogSortKey, miZ, 0x04);
CHECK_SIZE(tFogSortKey, 0x8);

// One queued screen-space fog sprite (0x30; addFogInstance/platformrender; no On Tour twin).
struct tFogSprite {
    t4Vector mTopLeft;              // 0x000
    t4Vector mBottomRight;          // 0x010
    tARGB mColour;                  // 0x020

    tFogSprite() {}
};

CHECK_OFFSET(tFogSprite, mTopLeft, 0x00);
CHECK_OFFSET(tFogSprite, mBottomRight, 0x10);
CHECK_OFFSET(tFogSprite, mColour, 0x20);
CHECK_SIZE(tFogSprite, 0x30);

struct tParticleInstanceRecord;

struct cFogParticleMan {
    int miNumSphere;                // 0x000 how many are waiting

    cFogParticleMan();

    // The virtuals, in retail slot order (cFogParticleMan_vtbl).
    virtual ~cFogParticleMan() {}
    virtual void addFogInstance(tParticleInstanceRecord* const* instances, int count, int clip) = 0;
    virtual void platformrender() = 0;

    void render();

    static int _FogSortFuc(const void* lhs, const void* rhs);

    static tFogSortKey mSortKey[] __asm__("cFogParticleMan_mSortKey");
};

CHECK_OFFSET(cFogParticleMan, miNumSphere, 0x00);
CHECK_SIZE(cFogParticleMan, 0x8);
RETAIL_VTABLE_ALIAS("_vt$15cFogParticleMan", "cFogParticleMan_vtbl")

struct cPS2FogParticleMan : cFogParticleMan {
    // inherited from cFogParticleMan (0x000-0x007): miNumSphere, the vptr (0x004)
    char unk_008[0x8];              // 0x008 padding
    tFogSprite mSprites[256];       // 0x010

    cPS2FogParticleMan() {}

    // The cFogParticleMan virtuals it overrides (cPS2FogParticleMan_vtbl slots 1-3).
    virtual ~cPS2FogParticleMan();
    virtual void addFogInstance(tParticleInstanceRecord* const* instances, int count, int clip);
    virtual void platformrender();
};

CHECK_OFFSET(cPS2FogParticleMan, unk_008, 0x08);
CHECK_OFFSET(cPS2FogParticleMan, mSprites, 0x10);
CHECK_SIZE(cPS2FogParticleMan, 0x3010);
RETAIL_VTABLE_ALIAS("_vt$18cPS2FogParticleMan", "cPS2FogParticleMan_vtbl")

extern void* cFogParticleMan_vtbl[];

#endif /* VISUALFX_FOG_H */
