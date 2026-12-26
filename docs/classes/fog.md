# cFogParticleMan: where the names and the layout come from

**Tags.** *[O]* SSX On Tour's debug data; *[P]* the July 2003 preview; *[R]* retail's allocations and
constructors; *[U]* how retail code uses a field.

## The header's types (include/visualfx/fog.h)

cFogParticleMan / cPS2FogParticleMan: the camera-facing fog sprites drawn for placed fog-sphere instances (EA source
d:/ssx/code/source/visualfx/fog.cpp: the preview's asserts pair the sort comparator cFogParticleMan::_FogSortFuc with it; retail
unit visualfx/fog, plus the two destructors in src/visualfx/worldlightman.cpp). One instance, cGame::FogMan
(main/game.h +0x18): cMemMan_alloc(0x3010, "cPS2FogParticleMan") + cFogParticleMan ctor cFogParticleMan::cFogParticleMan + the
cPS2FogParticleMan vtable cPS2FogParticleMan_vtbl stored inline + 256 sprites constructed at +0x10
(cGame::loadTrack).
  cFogParticleMan     0x8 (On Tour 0x8): miNumSphere + vptr. Vtable cFogParticleMan_vtbl: 1 dtor cFogParticleMan::~cFogParticleMan, 2
                      addFogInstance and 3 platformrender pure (__pure_virtual). render (cFogParticleMan::render) is
                      non-virtual. Static mSortKey = cFogParticleMan_mSortKey (0x800 bytes: 256 tFogSortKey; On Tour has 128).
  cPS2FogParticleMan  0x3010: + 256 tFogSprite. Vtable cPS2FogParticleMan_vtbl: 1 dtor _$_18cPS2FogParticleMan, 2 addFogInstance
                      cPS2FogParticleMan::addFogInstance, 3 platformrender cPS2FogParticleMan::platformrender.

Real C++ classes (`#pragma interface`; the vtable equates after each class bind g++'s vtable names to the retail
tables). cFogParticleMan's destructor is inline (cPS2FogParticleMan's destructor inlines it: retail stores only
cFogParticleMan_vtbl); its out-of-line copy cFogParticleMan::~cFogParticleMan (visualfx/all_in_one_visualfx) is
written as
a C function. Evidence tags: *[R]* ctor/dtors/allocation; *[U]* matched retail use; *[O]* SSX On Tour's DWARF
(cFogParticleMan, tFogSortKey; its cPSPFogParticleMan is a different platform class).

## `tFogSprite`

*[R]* cGame::loadTrack runs the empty constructor loop over cPS2FogParticleMan's 256 sprites.

## `cFogParticleMan`

vptr at 0x004: *[R]* the ctor stores cFogParticleMan_vtbl (dtor + 2 pure virtuals); render calls slot 3

## `cPS2FogParticleMan`

*[R]* cGame::loadTrack inlines it: the base constructor (out of line), cPS2FogParticleMan_vtbl, the sprites' loop.

## Member by member

### `tFogSortKey`

| Offset | Member | Evidence |
|---|---|---|
| 0x000 | `mIdx` | *[O]*; *[U]* addFogInstance stores the sprite index |
| 0x004 | `miZ` | *[O]*; *[U]* addFogInstance stores the view depth; _FogSortFuc (cFogParticleMan::_FogSortFuc) sorts far-to-near on it |

### `tFogSprite`

| Offset | Member | Evidence |
|---|---|---|
| 0x000 | `mTopLeft` | *[U]* addFogInstance: screen position - half size; platformrender |
| 0x010 | `mBottomRight` | *[U]* addFogInstance: screen position + half size |
| 0x020 | `mColour` | *[U]* addFogInstance: times 128, as the GS has it; platformrender packs it |

### `cFogParticleMan`

| Offset | Member | Evidence |
|---|---|---|
| 0x000 | `miNumSphere` | *[O]*; *[R]* ctor cFogParticleMan::cFogParticleMan zeroes it; *[U]* render sorts mSortKey[0..n), draws (slot 3) and clears it; addFogInstance appends (lw/sw, and lhu for its unsigned-short index) |

### `cPS2FogParticleMan`

| Offset | Member | Evidence |
|---|---|---|
| 0x010 | `mSprites` | *[R]* cGame::loadTrack constructs 256 x 0x30 at +0x10 (alloc 0x3010); *[U]* addFogInstance writes [miNumSphere++] (no bound check), platformrender reads [mSortKey[i].mIdx] |
