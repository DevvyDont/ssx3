# cVisualEffectsMan and its effects: where the names and the layout come from

**Tags.** *[O]* SSX On Tour's debug data; *[P]* the July 2003 preview; *[R]* retail's allocations and
constructors; *[U]* how retail code uses a field.

## The header's types (include/visualfx/visualeffectsman.h)

cVisualEffectsMan: the manager of the screen / world visual effects. It holds one small cVisualEffect object per
effect system (render toggles, light glow, plants, depth and height fog, detail textures, screen tint, shadow, snow
surface, board trail, flags, power-up / snowfall / splash toggles, tube, path arrow); most of their state is static.
An abstract base (update and render are pure virtuals, func_00411530) whose ctor clears the 17 slots, sets default
effect texture ids on the graphics manager and makes the object the current manager (gVisualEffectsMan, returned by
visualEffectsMan()); commonUpdate copies one camera's render-state values into the effect statics and the graphics
manager's per-view arrays. cVisualEffectsMan_construct builds the platform class cPS2VisualEffectsMan, whose ctor
allocates the 17 objects (4 bytes each) and whose update / render call each one's slots 2 / 3 (then commonUpdate per
camera). cGame::load wraps the result in a cVisualEffectsObjNode (main/gameobjnodes.h).
EA's source: d:/ssx/code/source/visualfx/visualeffectsman.cpp (July 2003 preview assert strings). Retail methods:
unit visualfx/visualeffectsman (0x002EFF90 visualEffectsMan .. 0x002F00A0 commonUpdate, 0x002F0510 construct),
visualfx/all_in_one_visualfx (0x002F8310, the base dtor) and, for cPS2VisualEffectsMan, visualfx/ps2visualeffectsman
(0x002F0548 ctor ..
0x002F0CD0 render).

Sizes: cVisualEffectsMan 0x48 and cPS2VisualEffectsMan 0x48 (it adds no members): *[R]* cVisualEffectsMan_construct
does cMemMan_alloc(72, "PS2VisualEffectsMan") + cPS2VisualEffectsMan::cPS2VisualEffectsMan; both ctors write
0x0-0x44. On Tour: cVisualEffectsMan 0x48 (the same 17 pointers at 0x0-0x40), cPSPVisualEffectsMan 0x48 (no members).
No base class; g++ 2.95 puts the vptr after the class's data: 0x44. Vtables (3 slots: 1 dtor, 2 update, 3 render):
cVisualEffectsMan_vtbl 0x00487DA0 (slots 2 / 3 pure), cPS2VisualEffectsMan_vtbl 0x00487D28.

Real classes (cPS2VisualEffectsMan : cVisualEffectsMan). cVisualEffectsMan's destructor is inline (the PS2 one
inlines it); its out-of-line copy cVisualEffectsMan::~cVisualEffectsMan stays a C function. Evidence tags:
  *[R]* retail ctors cVisualEffectsMan::cVisualEffectsMan (clears 0x0-0x40) and cPS2VisualEffectsMan::cPS2VisualEffectsMan
      (cMemMan_alloc(4, "<name>") per slot: the tags are On Tour's member names without "m_"), the dtors and the
      72-byte allocation;
  *[P]* tools/layout_xlate.py pairs three cPS2VisualEffectsMan methods: 0x0-0x40 preview == retail; no inline
      accessors;
  *[U]* how retail code uses the field;
  *[O]* SSX On Tour's DWARF (class cVisualEffectsMan 0x48: m_RenderToggles .. m_PathArrow; cPSPVisualEffectsMan).

## `cVisualEffect`

The base of the 17 effect objects: *[O]* On Tour class cVisualEffect (size 0x4, the vptr only; ~cVisualEffect,
update, render). *[R]* every effect's destructor stores cVisualEffect_vtbl before freeing (render/font.cpp) and the
effects are 4-byte allocations holding their own vtable (the cPS2VisualEffectsMan ctor); the manager's dtor, update
and render call their slots 1, 2 and 3. The destructor is inline (every effect's destructor inlines it); retail's
out-of-line copies cVisualEffect::~cVisualEffect and cVisualEffect__cVisualEffect_2 stay C functions.

## `cRenderToggles`

The effects (*[O]* On Tour's classes of these names, 0x4 each: their tweak values are statics; *[R]* their own vtables
cRenderToggles_vtbl .. cTube_vtbl, cDetailSystem::cDetailSystem / cPathArrow::cPathArrow; dtors in render/font.cpp).

## `cTube`

cTube's constructor and destructor are inline (*[R]* the PS2 manager's ctor and cSimpleTube's ctor / dtor inline
them); their out-of-line copies cTube_cTube and _$_5cTube stay C functions.

## `cVisualEffectsMan`

  the vptr 0x44 *[R]* cVisualEffectsMan_vtbl (ctor and dtor); *[U]* cVisualEffectsObjNode calls slots 1-3

## `cPS2VisualEffectsMan`

cPS2VisualEffectsMan: the PS2 platform class (On Tour's PSP twin is cPSPVisualEffectsMan); adds no members. *[U]* its
dtor deletes all 17 objects through their slot 1, update calls each one's slot 2 then commonUpdate per camera, render
each one's slot 3 (all 17 read; preview == retail per tools/layout_xlate.py).

## `cPS2VisualEffectsMan`

cVisualEffectsMan: the vptr 0x44 *[R]* cPS2VisualEffectsMan_vtbl (ctor; dtor, which then stores
  cVisualEffectsMan_vtbl); the ctor allocates the 17 effects (*[R]* the tags are the member names)

## Member by member

### `cVisualEffect`

| Offset | Member | Evidence |
|---|---|---|
| 1 | `virtual ~cVisualEffect() {}` | *[O]*; *[U]* the manager's dtor deletes each effect through it |
| 2 | `update` | *[O]*; *[U]* cPS2VisualEffectsMan::update |
| 3 | `render` | *[O]*; *[U]* cPS2VisualEffectsMan::render |
| 4 | `deferredRender` | *[R]* cVisualEffect_vtbl |

### `cVisualEffectsMan`

| Offset | Member | Evidence |
|---|---|---|
| 0x00 | `m_RenderToggles` | *[O]*; *[R]* ctor 0; PS2 ctor "RenderToggles" (cRenderToggles_vtbl) |
| 0x04 | `m_VisualEffectsTest` | *[O]*; *[R]* ctor 0; PS2 ctor "VisualEffectsTest" (cVisualEffectsTest_vtbl) |
| 0x08 | `m_LightGlow` | *[O]*; *[R]* ctor 0; PS2 ctor "LightGlow" (cLightGlow_vtbl) |
| 0x0C | `m_Plants` | *[O]*; *[R]* ctor 0; PS2 ctor "Plants" (cPlants_vtbl) |
| 0x10 | `m_DepthFog` | *[O]*; *[R]* ctor 0; PS2 ctor "DepthFog" (cDepthFog_vtbl) |
| 0x14 | `m_HeightFog` | *[O]*; *[R]* ctor 0; PS2 ctor "HeightFog" (cHeightFog_vtbl) |
| 0x18 | `m_DetailSystem` | *[O]*; *[R]* ctor 0; PS2 ctor "DetailSystem" (cDetailSystem::cDetailSystem) |
| 0x1C | `m_ScreenTint` | *[O]*; *[R]* ctor 0; PS2 ctor "ScreenTint" (cScreenTint_vtbl) |
| 0x20 | `m_Shadow` | *[O]*; *[R]* ctor 0; PS2 ctor "Shadow" (cShadow_vtbl) |
| 0x24 | `m_SnowSurface` | *[O]*; *[R]* ctor 0; PS2 ctor "SnowSurface" (cSnowSurface_vtbl) |
| 0x28 | `m_BoardTrail` | *[O]*; *[R]* ctor 0; PS2 ctor "BoardTrail" (cBoardTrail_vtbl) |
| 0x2C | `m_Flags` | *[O]*; *[R]* ctor 0; PS2 ctor "Flags" (cFlags_vtbl) |
| 0x30 | `m_PowerUpFXToggles` | *[O]*; *[R]* ctor 0; PS2 ctor "PowerUpFXToggles" (cPowerUpFXToggles_vtbl) |
| 0x34 | `m_SnowfallToggles` | *[O]*; *[R]* ctor 0; PS2 ctor "SnowfallToggles" (cSnowfallToggles_vtbl) |
| 0x38 | `m_SplashToggles` | *[O]*; *[R]* ctor 0; PS2 ctor "SplashToggles" (cSplashToggles_vtbl) |
| 0x3C | `m_Tube` | *[O]*; *[R]* ctor 0; PS2 ctor "Tube" (cTube_vtbl) |
| 0x40 | `m_PathArrow` | *[O]*; *[R]* ctor 0; PS2 ctor "PathArrow" (cPathArrow::cPathArrow) |

## The header's types (include/visualfx/aivisualeffectsman.h)

cAIVisualEffectsMan: the manager of the AI-driven visual effects, i.e. the avalanche (cAvalanche,
visualfx/avalanche.h). An abstract base (update and render are pure virtuals, func_00411530) whose ctor makes the
object the current manager (gAIVisualEffectsMan, returned by aivisualEffectsMan()); cAIVisualEffectsMan_construct builds the
platform class cPS2AIVisualEffectsMan, which allocates the cAvalanche and forwards update / render to it.
cGame::load wraps the result in a cAIVisualEffectsObjNode (main/gameobjnodes.h). On Tour also declares
commonUpdate(eRenderStateQueryId); retail's empty cAIVisualEffectsMan::commonUpdate sits where cVisualEffectsMan's commonUpdate sits
(right after the ctor), so it is probably that, unreferenced.
EA's source: d:/ssx/code/source/visualfx/aivisualeffectsman.cpp (July 2003 preview assert strings). Retail
methods: unit visualfx/aivisualeffectsman (0x002F0360 aivisualEffectsMan .. 0x002F04E0
cPS2AIVisualEffectsMan::render) and visualfx/all_in_one_visualfx (0x002F8340, the base dtor).

Sizes: cAIVisualEffectsMan 0x8 and cPS2AIVisualEffectsMan 0x8 (it adds no members): *[R]* cAIVisualEffectsMan_construct
does cMemMan_alloc(8, "PS2AIVisualEffectsMan") + cPS2AIVisualEffectsMan::cPS2AIVisualEffectsMan; the ctors write 0x0
and 0x4. On Tour: cAIVisualEffectsMan 0x8 (m_Avalanche 0x0), cPSPAIVisualEffectsMan 0x8 (no members).
No base class; g++ 2.95 puts the vptr after the class's data: 0x4. Vtables (3 slots: 1 dtor, 2 update, 3 render):
cAIVisualEffectsMan_vtbl 0x00487D78 (slots 2 / 3 pure), cPS2AIVisualEffectsMan_vtbl 0x00487D50
(_$_22cPS2AIVisualEffectsMan, _update, _render).

Real C++ classes (`#pragma interface`; the equates bind g++'s vtable names to the retail tables; the base's inline
destructor keeps its out-of-line copy cAIVisualEffectsMan::~cAIVisualEffectsMan as a C function). Evidence tags:
  *[R]* retail ctors cAIVisualEffectsMan::cAIVisualEffectsMan / cPS2AIVisualEffectsMan::cPS2AIVisualEffectsMan, dtors
      and the 8-byte allocation;
  *[P]* tools/layout_xlate.py pairs three cPS2AIVisualEffectsMan methods: 0x0 and 0x4, preview == retail; no inline
      accessors;
  *[U]* how retail code uses the field;
  *[O]* SSX On Tour's DWARF (class cAIVisualEffectsMan 0x8: m_Avalanche; cPSPAIVisualEffectsMan).

## `cAIVisualEffectsMan`

vptr at 0x4: *[R]* cAIVisualEffectsMan_vtbl (ctor and dtor); *[U]* cAIVisualEffectsObjNode calls slots 1-3

## `cPS2AIVisualEffectsMan`

inherited (0x0-0x7): m_Avalanche (*[R]* the ctor stores the new "Avalanche"; *[U]* update / render call its slots
2 / 3, the dtor its slot 1 (flags 3) when non-null), the vptr (0x4: *[R]* cPS2AIVisualEffectsMan_vtbl, ctor; dtor,
which then stores cAIVisualEffectsMan_vtbl)

## Member by member

### `cAIVisualEffectsMan`

| Offset | Member | Evidence |
|---|---|---|
| 0x0 | `m_Avalanche` | *[O]*; *[R]* base ctor 0; the PS2 ctor stores a new 4-byte "Avalanche" (cAvalanche_vtbl + cAvalanche::init) |
