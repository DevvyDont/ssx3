# The world painter's queries: where the names and the layout come from

**Tags.** *[O]* SSX On Tour's debug data; *[P]* the July 2003 preview; *[R]* retail's allocations and
constructors; *[U]* how retail code uses a field.

## The header's types (include/worldpainter/worldpainterquery.h)

The world painter's query side. A system that wants painted values at a position (lens flares, audio ambience
and mix, the rider's lighting, ...) asks cWorldPainterMan::getQuery(kWPR_<X>) for a cWorldPainterQuery (0x18 bytes,
tag "WorldPainterQuery"); its constructor allocates the matching tWPInGameData_<X> (tag "tWPIGD_<X>") into
m_data and links the query into the global list cWorldPainterQuery::m_queryListStart. queryPosition(fx, fy, blend)
adds the distance moved to m_data->m_wpTravelDistance, looks the position up in the current section's layer
m_regionType.m_layer (cWorldPainterLayer, worldpainter/worldpainterlayer.h), and when the region's m_iRegionType
is m_regionType.m_id, calls the data's virtual blend(region data, blend) / isEqual / setDefaults; it returns m_data,
whose virtual getters (FogNear(), SunColorR(), ...) the caller reads. cWorldPainterQuery::reset (via
cWorldPainterMan::reset) sets every query's m_data->m_wpTravelDistance back to -99999.0f ("no position yet").

Classes here (sizes *[R]* from the allocations; On Tour: the same sizes and members):
  tWorldPainterRegionType 0x4, tWPNameField 0x8, tWPData 0x4 + tWPData_<X> (the file's region data),
  tWPInGameData 0x8 + 14 tWPInGameData_<X> (vptr at 0x4, after tWPInGameData's one data member), tWorldPainterQuery
  0x8 (m_data + vptr; vtable tWorldPainterQuery_vtbl {dtor, pure queryPosition}), cWorldPainterQuery 0x18 (derives from
  tWorldPainterQuery; vtable cWorldPainterQuery_vtbl = D_00483E00 {dtor cWorldPainterQuery__cWorldPainterQuery, queryPosition cWorldPainterQuery::queryPosition}).
tWPInGameData's vtable (base D_00485D50, 69 slots): 1-63 the getters in On Tour's order (Type, Value, MixPreset,
BankID, SpeechID, DrawDistance, FogDensity ... PointRate; each subclass overrides its own and they return
this + offset), 64 writeToReplayFrame, 65 readFromReplayFrame (64/65 order from On Tour's declaration order,
not verified), 66 blend(const tWPData*, float), 67 debugBlend, 68 isEqual(const tWPData*), 69 setDefaults; the
base's 64-66/68/69 are pure (__pure_virtual), its getters return 0. No virtual destructor.
EA's source: d:/ssx/code/source/worldpainter/worldpainterquery.cpp (preview: the "tWPIGD_<X>" and
"WorldPainterQuery" tags, "iContents < pWPLayer->getNumRegions()"); it is one translation unit in retail
(0x002BC500-0x002C16A8: tWPInGameData's code from 0x002BC500 in worldpainter/worldpainterquery, then
cWorldPainterQuery from
0x002C03A8, its static initializer __sti__worldpainterquery_cpp and the inline getters at 0x002C1490). The header EA declared
these in is not known; worldpainterquery.h is our choice.
Methods: cWorldPainterQuery/methods.txt (queries), tWPInGameData/methods.txt (the data classes).

Statics (not declared here: the .cpp files declare these D_ symbols with differing types):
  cWorldPainterQuery::m_queryListStart = cWorldPainterQuery_m_queryListStart (*[O]* static member; *[U]* ctor, dtor, reset);
  kNullNameField (static const tWPNameField, a copy per translation unit, kNullNameField_<unit>; *[O]* On Tour
  globals; *[R]* the static initializers zero it, the Lighting ctor/setDefaults copy it into the names);
  kWPR_MusicTrigger..kWPR_Danger (worldpainter/regiontypes.h: a copy per translation unit, kWPR_<name>_<unit>).

A FLAT layout, like main/game.h. Evidence tags:
  *[R]* retail's constructors (cWorldPainterQuery::cWorldPainterQuery, tWPInGameData_MusicTrigger::tWPInGameData_MusicTrigger ... tWPInGameData_Danger::tWPInGameData_Danger for the
      tWPInGameData_<X>), destructors (cWorldPainterQuery__cWorldPainterQuery, tWorldPainterQuery::~tWorldPainterQuery) and allocations;
  *[U]* how retail code uses the field (getters, blend/isEqual, queryPosition cWorldPainterQuery::queryPosition);
  *[O]* SSX On Tour's DWARF (all of these types): member names, order and, here, the same offsets (no bools or
      vectors in these classes).

## `tWPNameField`

m_nameId[1] of a resolved field (name ours). *[U]* cRenderStateMan::resolveIrradianceName replaces the name in
m_nameId[0] with its id and stores this; cRenderStateMan_Irradiance resolves a field without it first.

## `tWPInGameData`

0x4: the vptr (after the one data member, as g++ 2.95 places it). *[R]* the subclass ctors store their vtable;
base vtable D_00485D50. Slots: *[R]* the vtables (tools/.harness/classes/tWPInGameData/methods.txt maps each
entry), names and types *[O]* On Tour's tWPInGameData (the getters in its declaration order; it lost the pure
virtuals' parameters, which come from the subclasses' retail code). 64 / 65: the version in slot 64 calls the
frame's slot 1 (cReplayFramePtr::write), the one in slot 65 its slot 2 (read).

## `tWPData_MusicTrigger`

---- The painted data of one region (the file side; tWPRegion::m_pData points at one). On Tour: tWPData_<X>, a
tWPData (m_blendData) followed by the values; *[U]* each subclass's blend (vtable slot 66) and isEqual (slot 68)
read exactly these offsets (ints through lw, or lwc1 for the int->float blend).

## `tWPInGameData_MusicTrigger`

---- The blended in-game values, one subclass per region type (tWorldPainterQuery::m_data points at one).
Each value has a pair: m_<X> (the blended value the getter returns) and m_last<X> (the last target blended
towards; blend stores the rhs value there). Sizes *[R]* from cWorldPainterQuery's cMemMan_alloc(size, "tWPIGD_<X>")
(= On Tour sizes); the constructor stores the vtable at 0x4, -99999.0f into m_wpTravelDistance and the defaults.

## `tWPInGameData_MusicTrigger`

tWPInGameData (worldpainter/worldpainterquery.h, 0x8): the vptr at 0x4:
  *[R]* tWPInGameData_MusicTrigger::tWPInGameData_MusicTrigger stores the vtable tWPInGameData_MusicTrigger_vtbl
--- tWPInGameData_MusicTrigger (alloc tag "tWPIGD_MusicTrigger", 0x18 bytes)

## `tWPInGameData_Mix`

tWPInGameData (worldpainter/worldpainterquery.h, 0x8): the vptr at 0x4:
  *[R]* tWPInGameData_Mix::tWPInGameData_Mix stores the vtable tWPInGameData_Mix_vtbl
--- tWPInGameData_Mix (alloc tag "tWPIGD_Mix", 0x10 bytes)

## `tWPInGameData_Ambience`

tWPInGameData (worldpainter/worldpainterquery.h, 0x8): the vptr at 0x4:
  *[R]* tWPInGameData_Ambience::tWPInGameData_Ambience stores the vtable tWPInGameData_Ambience_vtbl
--- tWPInGameData_Ambience (alloc tag "tWPIGD_Ambience", 0x10 bytes)

## `tWPInGameData_Speech`

tWPInGameData (worldpainter/worldpainterquery.h, 0x8): the vptr at 0x4:
  *[R]* tWPInGameData_Speech::tWPInGameData_Speech stores the vtable tWPInGameData_Speech_vtbl
--- tWPInGameData_Speech (alloc tag "tWPIGD_Speech", 0x10 bytes)

## `tWPInGameData_Camera`

tWPInGameData (worldpainter/worldpainterquery.h, 0x8): the vptr at 0x4:
  *[R]* tWPInGameData_Camera::tWPInGameData_Camera stores the vtable tWPInGameData_Camera_vtbl
--- tWPInGameData_Camera (alloc tag "tWPIGD_Camera", 0x10 bytes)

## `tWPInGameData_Fog`

tWPInGameData (worldpainter/worldpainterquery.h, 0x8): the vptr at 0x4:
  *[R]* tWPInGameData_Fog::tWPInGameData_Fog stores the vtable tWPInGameData_Fog_vtbl
--- tWPInGameData_Fog (alloc tag "tWPIGD_Fog", 0x38 bytes)

## `tWPInGameData_LightGlow`

tWPInGameData (worldpainter/worldpainterquery.h, 0x8): the vptr at 0x4:
  *[R]* tWPInGameData_LightGlow::tWPInGameData_LightGlow stores the vtable tWPInGameData_LightGlow_vtbl
--- tWPInGameData_LightGlow (alloc tag "tWPIGD_LightGlow", 0x40 bytes)

## `tWPInGameData_ScreenTint`

tWPInGameData (worldpainter/worldpainterquery.h, 0x8): the vptr at 0x4:
  *[R]* tWPInGameData_ScreenTint::tWPInGameData_ScreenTint stores the vtable tWPInGameData_ScreenTint_vtbl
--- tWPInGameData_ScreenTint (alloc tag "tWPIGD_ScreenTint", 0x38 bytes)

## `tWPInGameData_SkyBox`

tWPInGameData (worldpainter/worldpainterquery.h, 0x8): the vptr at 0x4:
  *[R]* tWPInGameData_SkyBox::tWPInGameData_SkyBox stores the vtable tWPInGameData_SkyBox_vtbl
--- tWPInGameData_SkyBox (alloc tag "tWPIGD_SkyBox", 0x10 bytes)

## `tWPInGameData_Sun`

tWPInGameData (worldpainter/worldpainterquery.h, 0x8): the vptr at 0x4:
  *[R]* tWPInGameData_Sun::tWPInGameData_Sun stores the vtable tWPInGameData_Sun_vtbl
--- tWPInGameData_Sun (alloc tag "tWPIGD_Sun", 0x50 bytes)

## `tWPInGameData_Surface`

tWPInGameData (worldpainter/worldpainterquery.h, 0x8): the vptr at 0x4:
  *[R]* tWPInGameData_Surface::tWPInGameData_Surface stores the vtable tWPInGameData_Surface_vtbl
--- tWPInGameData_Surface (alloc tag "tWPIGD_Surface", 0x10 bytes)

## `tWPInGameData_Lighting`

tWPInGameData (worldpainter/worldpainterquery.h, 0x8): the vptr at 0x4:
  *[R]* tWPInGameData_Lighting::tWPInGameData_Lighting stores the vtable tWPInGameData_Lighting_vtbl
--- tWPInGameData_Lighting (alloc tag "tWPIGD_Lighting", 0x58 bytes)

## `tWPInGameData_Weather`

tWPInGameData (worldpainter/worldpainterquery.h, 0x8): the vptr at 0x4:
  *[R]* tWPInGameData_Weather::tWPInGameData_Weather stores the vtable tWPInGameData_Weather_vtbl
--- tWPInGameData_Weather (alloc tag "tWPIGD_Weather", 0xA0 bytes)

## `tWPInGameData_Danger`

tWPInGameData (worldpainter/worldpainterquery.h, 0x8): the vptr at 0x4:
  *[R]* tWPInGameData_Danger::tWPInGameData_Danger stores the vtable tWPInGameData_Danger_vtbl
--- tWPInGameData_Danger (alloc tag "tWPIGD_Danger", 0x18 bytes)

## `tWorldPainterQuery`

0x4: the vptr. *[R]* tWorldPainterQuery::~tWorldPainterQuery (dtor) stores tWorldPainterQuery_vtbl. Slots:
1 (*[R]* tWorldPainterQuery_vtbl {dtor, pure queryPosition}). Inline: cWorldPainterQuery's destructor inlines it
(stores tWorldPainterQuery_vtbl last); retail's out-of-line copy tWorldPainterQuery::~tWorldPainterQuery stays a
C function

## `cWorldPainterQuery`

tWorldPainterQuery (worldpainter/worldpainterquery.h, 0x8): the vptr at 0x4:
  *[R]* ctor and dtor store cWorldPainterQuery_vtbl (D_00483E00); the dtor then the base's tWorldPainterQuery_vtbl
--- cWorldPainterQuery

## Member by member

### `tWPNameField`

| Offset | Member | Evidence |
|---|---|---|
| 0x0 | `m_nameId` | *[O]* m_nameId (written as two words); *[R]* kNullNameField's ctor zeroes both |
| 0x0 | `m_name` | (name ours) the name before it is resolved: *[U]* setCustomIrradiance strcpy's into it, cIrradianceDataBase::GetIDByName looks it up, cRenderStateMan_Irradiance tests its first char (lb) |

### `tWPData`

| Offset | Member | Evidence |
|---|---|---|
| 0x0 | `m_blendData` | *[O]* |

### `tWPInGameData`

| Offset | Member | Evidence |
|---|---|---|
| 0x0 | `m_wpTravelDistance` | *[O]*; *[R]* every subclass ctor stores -99999.0f; *[U]* cWorldPainterQuery::reset stores -99999.0f, queryPosition adds the distance moved |

### `tWPData_MusicTrigger`

| Offset | Member | Evidence |
|---|---|---|
| 0x00 | `m_blendData` | *[O]* tWPData::m_blendData (no retail reader seen) |
| 0x04 | `m_Type` | *[O]*; *[U]* tWPInGameData_MusicTrigger::blend / tWPInGameData_MusicTrigger::isEqual |
| 0x08 | `m_Value` | *[O]*; *[U]* tWPInGameData_MusicTrigger::blend / tWPInGameData_MusicTrigger::isEqual |

### `tWPData_Mix`

| Offset | Member | Evidence |
|---|---|---|
| 0x00 | `m_blendData` | *[O]* tWPData::m_blendData (no retail reader seen) |
| 0x04 | `m_MixPreset` | *[O]*; *[U]* tWPInGameData_Mix::blend / tWPInGameData_Mix::isEqual |

### `tWPData_Ambience`

| Offset | Member | Evidence |
|---|---|---|
| 0x00 | `m_blendData` | *[O]* tWPData::m_blendData (no retail reader seen) |
| 0x04 | `m_BankID` | *[O]*; *[U]* tWPInGameData_Ambience::blend / tWPInGameData_Ambience::isEqual |

### `tWPData_Speech`

| Offset | Member | Evidence |
|---|---|---|
| 0x00 | `m_blendData` | *[O]* tWPData::m_blendData (no retail reader seen) |
| 0x04 | `m_SpeechID` | *[O]*; *[U]* tWPInGameData_Speech::blend / tWPInGameData_Speech::isEqual |

### `tWPData_Camera`

| Offset | Member | Evidence |
|---|---|---|
| 0x00 | `m_blendData` | *[O]* tWPData::m_blendData (no retail reader seen) |
| 0x04 | `m_DrawDistance` | *[O]*; *[U]* tWPInGameData_Camera::blend / tWPInGameData_Camera::isEqual |

### `tWPData_Fog`

| Offset | Member | Evidence |
|---|---|---|
| 0x00 | `m_blendData` | *[O]* tWPData::m_blendData (no retail reader seen) |
| 0x04 | `m_FogDensity` | *[O]*; *[U]* tWPInGameData_Fog::blend / tWPInGameData_Fog::isEqual |
| 0x08 | `m_FogNear` | *[O]*; *[U]* tWPInGameData_Fog::blend / tWPInGameData_Fog::isEqual |
| 0x0C | `m_FogFar` | *[O]*; *[U]* tWPInGameData_Fog::blend / tWPInGameData_Fog::isEqual |
| 0x10 | `m_FogColourR` | *[O]*; *[U]* tWPInGameData_Fog::blend / tWPInGameData_Fog::isEqual |
| 0x14 | `m_FogColourG` | *[O]*; *[U]* tWPInGameData_Fog::blend / tWPInGameData_Fog::isEqual |
| 0x18 | `m_FogColourB` | *[O]*; *[U]* tWPInGameData_Fog::blend / tWPInGameData_Fog::isEqual |

### `tWPData_LightGlow`

| Offset | Member | Evidence |
|---|---|---|
| 0x00 | `m_blendData` | *[O]* tWPData::m_blendData (no retail reader seen) |
| 0x04 | `m_LightGlowCutoff` | *[O]*; *[U]* tWPInGameData_LightGlow::blend / tWPInGameData_LightGlow::isEqual |
| 0x08 | `m_LightGlowCutoffScale` | *[O]*; *[U]* tWPInGameData_LightGlow::blend / tWPInGameData_LightGlow::isEqual |
| 0x0C | `m_LightGlowCopyIntensity` | *[O]*; *[U]* tWPInGameData_LightGlow::blend / tWPInGameData_LightGlow::isEqual |
| 0x10 | `m_LightGlowSourceIntensity` | *[O]*; *[U]* tWPInGameData_LightGlow::blend / tWPInGameData_LightGlow::isEqual |
| 0x14 | `m_LightGlowFrameIntensity` | *[O]*; *[U]* tWPInGameData_LightGlow::blend / tWPInGameData_LightGlow::isEqual |
| 0x18 | `m_LightGlowBlend2` | *[O]*; *[U]* tWPInGameData_LightGlow::blend / tWPInGameData_LightGlow::isEqual |
| 0x1C | `m_LightGlowBlend3` | *[O]*; *[U]* tWPInGameData_LightGlow::blend / tWPInGameData_LightGlow::isEqual |

### `tWPData_ScreenTint`

| Offset | Member | Evidence |
|---|---|---|
| 0x00 | `m_blendData` | *[O]* tWPData::m_blendData (no retail reader seen) |
| 0x04 | `m_ScreenTintScaleR` | *[O]*; *[U]* tWPInGameData_ScreenTint::blend / tWPInGameData_ScreenTint::isEqual |
| 0x08 | `m_ScreenTintScaleG` | *[O]*; *[U]* tWPInGameData_ScreenTint::blend / tWPInGameData_ScreenTint::isEqual |
| 0x0C | `m_ScreenTintScaleB` | *[O]*; *[U]* tWPInGameData_ScreenTint::blend / tWPInGameData_ScreenTint::isEqual |
| 0x10 | `m_ScreenTintOffsetR` | *[O]*; *[U]* tWPInGameData_ScreenTint::blend / tWPInGameData_ScreenTint::isEqual |
| 0x14 | `m_ScreenTintOffsetG` | *[O]*; *[U]* tWPInGameData_ScreenTint::blend / tWPInGameData_ScreenTint::isEqual |
| 0x18 | `m_ScreenTintOffsetB` | *[O]*; *[U]* tWPInGameData_ScreenTint::blend / tWPInGameData_ScreenTint::isEqual |

### `tWPData_SkyBox`

| Offset | Member | Evidence |
|---|---|---|
| 0x00 | `m_blendData` | *[O]* tWPData::m_blendData (no retail reader seen) |
| 0x04 | `m_SkyBoxRotation` | *[O]*; *[U]* tWPInGameData_SkyBox::blend / tWPInGameData_SkyBox::isEqual |

### `tWPData_Sun`

| Offset | Member | Evidence |
|---|---|---|
| 0x00 | `m_blendData` | *[O]* tWPData::m_blendData (no retail reader seen) |
| 0x04 | `m_SunPitchOffset` | *[O]*; *[U]* tWPInGameData_Sun::blend / tWPInGameData_Sun::isEqual |
| 0x08 | `m_SunYawOffset` | *[O]*; *[U]* tWPInGameData_Sun::blend / tWPInGameData_Sun::isEqual |
| 0x0C | `m_SunColorR` | *[O]*; *[U]* tWPInGameData_Sun::blend / tWPInGameData_Sun::isEqual |
| 0x10 | `m_SunColorG` | *[O]*; *[U]* tWPInGameData_Sun::blend / tWPInGameData_Sun::isEqual |
| 0x14 | `m_SunColorB` | *[O]*; *[U]* tWPInGameData_Sun::blend / tWPInGameData_Sun::isEqual |
| 0x18 | `m_SunIntensity` | *[O]*; *[U]* tWPInGameData_Sun::blend / tWPInGameData_Sun::isEqual |
| 0x1C | `m_SunType` | *[O]*; *[U]* tWPInGameData_Sun::blend / tWPInGameData_Sun::isEqual |
| 0x20 | `m_LensIntensity` | *[O]*; *[U]* tWPInGameData_Sun::blend / tWPInGameData_Sun::isEqual |
| 0x24 | `m_SunRadius` | *[O]*; *[U]* tWPInGameData_Sun::blend / tWPInGameData_Sun::isEqual |

### `tWPData_Surface`

| Offset | Member | Evidence |
|---|---|---|
| 0x00 | `m_blendData` | *[O]* tWPData::m_blendData (no retail reader seen) |
| 0x04 | `m_SnowSparkleDensity` | *[O]*; *[U]* tWPInGameData_Surface::blend / tWPInGameData_Surface::isEqual |

### `tWPData_Lighting`

| Offset | Member | Evidence |
|---|---|---|
| 0x00 | `m_blendData` | *[O]* tWPData::m_blendData (no retail reader seen) |
| 0x04 | `m_LightIrradianceName` | *[O]*; *[U]* tWPInGameData_Lighting::blend copies it (ldl/ldr) |
| 0x0C | `m_ShadowIrradianceName` | *[O]*; *[U]* tWPInGameData_Lighting::blend copies it (ldl/ldr) |
| 0x14 | `m_TunnelIrradianceName` | *[O]*; *[U]* tWPInGameData_Lighting::blend copies it (ldl/ldr) |
| 0x1C | `m_ObjectIrradianceName` | *[O]*; *[U]* tWPInGameData_Lighting::blend copies it (ldl/ldr) |
| 0x24 | `m_AmbientLightIntensityOffset` | *[O]*; *[U]* tWPInGameData_Lighting::blend / tWPInGameData_Lighting::isEqual |
| 0x28 | `m_RimLightIntensityOffset` | *[O]*; *[U]* tWPInGameData_Lighting::blend / tWPInGameData_Lighting::isEqual |

### `tWPData_Weather`

| Offset | Member | Evidence |
|---|---|---|
| 0x00 | `m_blendData` | *[O]* tWPData::m_blendData (no retail reader seen) |
| 0x04 | `m_SnowIntensity` | *[O]*; *[U]* tWPInGameData_Weather::blend / tWPInGameData_Weather::isEqual |
| 0x08 | `m_FlakeSize` | *[O]*; *[U]* tWPInGameData_Weather::blend / tWPInGameData_Weather::isEqual |
| 0x0C | `m_WindIntensity` | *[O]*; *[U]* tWPInGameData_Weather::blend / tWPInGameData_Weather::isEqual |
| 0x10 | `m_WindRotation` | *[O]*; *[U]* tWPInGameData_Weather::blend / tWPInGameData_Weather::isEqual |
| 0x14 | `m_PlayerWindIntensity` | *[O]*; *[U]* tWPInGameData_Weather::blend / tWPInGameData_Weather::isEqual |
| 0x18 | `m_Temperature` | *[O]*; *[U]* tWPInGameData_Weather::blend / tWPInGameData_Weather::isEqual |
| 0x1C | `m_SnowFlurries` | *[O]*; *[U]* tWPInGameData_Weather::blend / tWPInGameData_Weather::isEqual |
| 0x20 | `m_SnowGravityMultiplier` | *[O]*; *[U]* tWPInGameData_Weather::blend / tWPInGameData_Weather::isEqual |
| 0x24 | `m_SnowFluffItensity` | *[O]*; *[U]* tWPInGameData_Weather::blend / tWPInGameData_Weather::isEqual |
| 0x28 | `m_SnowFluffWindIntensity` | *[O]*; *[U]* tWPInGameData_Weather::blend / tWPInGameData_Weather::isEqual |
| 0x2C | `m_LightningChance` | *[O]*; *[U]* tWPInGameData_Weather::blend / tWPInGameData_Weather::isEqual |
| 0x30 | `m_SnowFlakeColourA` | *[O]*; *[U]* tWPInGameData_Weather::blend / tWPInGameData_Weather::isEqual |
| 0x34 | `m_SnowFlakeColourR` | *[O]*; *[U]* tWPInGameData_Weather::blend / tWPInGameData_Weather::isEqual |
| 0x38 | `m_SnowFlakeColourG` | *[O]*; *[U]* tWPInGameData_Weather::blend / tWPInGameData_Weather::isEqual |
| 0x3C | `m_SnowFlakeColourB` | *[O]*; *[U]* tWPInGameData_Weather::blend / tWPInGameData_Weather::isEqual |
| 0x40 | `m_SnowFluffColourA` | *[O]*; *[U]* tWPInGameData_Weather::blend / tWPInGameData_Weather::isEqual |
| 0x44 | `m_SnowFluffColourR` | *[O]*; *[U]* tWPInGameData_Weather::blend / tWPInGameData_Weather::isEqual |
| 0x48 | `m_SnowFluffColourG` | *[O]*; *[U]* tWPInGameData_Weather::blend / tWPInGameData_Weather::isEqual |
| 0x4C | `m_SnowFluffColourB` | *[O]*; *[U]* tWPInGameData_Weather::blend / tWPInGameData_Weather::isEqual |

### `tWPData_Danger`

| Offset | Member | Evidence |
|---|---|---|
| 0x00 | `m_blendData` | *[O]* tWPData::m_blendData (no retail reader seen) |
| 0x04 | `m_Level` | *[O]*; *[U]* tWPInGameData_Danger::blend / tWPInGameData_Danger::isEqual |
| 0x08 | `m_PointRate` | *[O]*; *[U]* tWPInGameData_Danger::blend / tWPInGameData_Danger::isEqual |

### `tWPInGameData_MusicTrigger`

| Offset | Member | Evidence |
|---|---|---|
| 0x08 | `m_Type` | *[O]*; *[R]* ctor default; *[U]* getter vtable slot 1 (tWPInGameData_MusicTrigger::Type) returns this + 0x8 |
| 0x0C | `m_lastType` | *[O]*; *[R]* ctor default; *[U]* blend stores the target |
| 0x10 | `m_Value` | *[O]*; *[R]* ctor default; *[U]* getter vtable slot 2 (tWPInGameData_MusicTrigger::Value) returns this + 0x10 |
| 0x14 | `m_lastValue` | *[O]*; *[R]* ctor default; *[U]* blend stores the target |

### `tWPInGameData_Mix`

| Offset | Member | Evidence |
|---|---|---|
| 0x08 | `m_MixPreset` | *[O]*; *[R]* ctor default; *[U]* getter vtable slot 3 (tWPInGameData_Mix::MixPreset) returns this + 0x8 |
| 0x0C | `m_lastMixPreset` | *[O]*; *[R]* ctor default; *[U]* blend stores the target |

### `tWPInGameData_Ambience`

| Offset | Member | Evidence |
|---|---|---|
| 0x08 | `m_BankID` | *[O]*; *[R]* ctor default; *[U]* getter vtable slot 4 (tWPInGameData_Ambience::BankID) returns this + 0x8 |
| 0x0C | `m_lastBankID` | *[O]*; *[R]* ctor default; *[U]* blend stores the target |

### `tWPInGameData_Speech`

| Offset | Member | Evidence |
|---|---|---|
| 0x08 | `m_SpeechID` | *[O]*; *[R]* ctor default; *[U]* getter vtable slot 5 (tWPInGameData_Speech::SpeechID) returns this + 0x8 |
| 0x0C | `m_lastSpeechID` | *[O]*; *[R]* ctor default; *[U]* blend stores the target |

### `tWPInGameData_Camera`

| Offset | Member | Evidence |
|---|---|---|
| 0x08 | `m_DrawDistance` | *[O]*; *[R]* ctor default; *[U]* getter vtable slot 6 (tWPInGameData_Camera::DrawDistance) returns this + 0x8 |
| 0x0C | `m_lastDrawDistance` | *[O]*; *[R]* ctor default; *[U]* blend stores the target |

### `tWPInGameData_Fog`

| Offset | Member | Evidence |
|---|---|---|
| 0x08 | `m_FogDensity` | *[O]*; *[R]* ctor default; *[U]* getter vtable slot 7 (tWPInGameData_Fog::FogDensity) returns this + 0x8 |
| 0x0C | `m_lastFogDensity` | *[O]*; *[R]* ctor default; *[U]* blend stores the target |
| 0x10 | `m_FogNear` | *[O]*; *[R]* ctor default; *[U]* getter vtable slot 8 (tWPInGameData_Fog::FogNear) returns this + 0x10 |
| 0x14 | `m_lastFogNear` | *[O]*; *[R]* ctor default; *[U]* blend stores the target |
| 0x18 | `m_FogFar` | *[O]*; *[R]* ctor default; *[U]* getter vtable slot 9 (tWPInGameData_Fog::FogFar) returns this + 0x18 |
| 0x1C | `m_lastFogFar` | *[O]*; *[R]* ctor default; *[U]* blend stores the target |
| 0x20 | `m_FogColourR` | *[O]*; *[R]* ctor default; *[U]* getter vtable slot 10 (tWPInGameData_Fog::FogColourR) returns this + 0x20 |
| 0x24 | `m_lastFogColourR` | *[O]*; *[R]* ctor default; *[U]* blend stores the target |
| 0x28 | `m_FogColourG` | *[O]*; *[R]* ctor default; *[U]* getter vtable slot 11 (tWPInGameData_Fog::FogColourG) returns this + 0x28 |
| 0x2C | `m_lastFogColourG` | *[O]*; *[R]* ctor default; *[U]* blend stores the target |
| 0x30 | `m_FogColourB` | *[O]*; *[R]* ctor default; *[U]* getter vtable slot 12 (tWPInGameData_Fog::FogColourB) returns this + 0x30 |
| 0x34 | `m_lastFogColourB` | *[O]*; *[R]* ctor default; *[U]* blend stores the target |

### `tWPInGameData_LightGlow`

| Offset | Member | Evidence |
|---|---|---|
| 0x08 | `m_LightGlowCutoff` | *[O]*; *[R]* ctor default; *[U]* getter vtable slot 13 (tWPInGameData_LightGlow::LightGlowCutoff) returns this + 0x8 |
| 0x0C | `m_lastLightGlowCutoff` | *[O]*; *[R]* ctor default; *[U]* blend stores the target |
| 0x10 | `m_LightGlowCutoffScale` | *[O]*; *[R]* ctor default; *[U]* getter vtable slot 14 (tWPInGameData_LightGlow::LightGlowCutoffScale) returns this + 0x10 |
| 0x14 | `m_lastLightGlowCutoffScale` | *[O]*; *[R]* ctor default; *[U]* blend stores the target |
| 0x18 | `m_LightGlowCopyIntensity` | *[O]*; *[R]* ctor default; *[U]* getter vtable slot 15 (tWPInGameData_LightGlow::LightGlowCopyIntensity) returns this + 0x18 |
| 0x1C | `m_lastLightGlowCopyIntensity` | *[O]*; *[R]* ctor default; *[U]* blend stores the target |
| 0x20 | `m_LightGlowSourceIntensity` | *[O]*; *[R]* ctor default; *[U]* getter vtable slot 16 (tWPInGameData_LightGlow::LightGlowSourceIntensity) returns this + 0x20 |
| 0x24 | `m_lastLightGlowSourceIntensity` | *[O]*; *[R]* ctor default; *[U]* blend stores the target |
| 0x28 | `m_LightGlowFrameIntensity` | *[O]*; *[R]* ctor default; *[U]* getter vtable slot 17 (tWPInGameData_LightGlow::LightGlowFrameIntensity) returns this + 0x28 |
| 0x2C | `m_lastLightGlowFrameIntensity` | *[O]*; *[R]* ctor default; *[U]* blend stores the target |
| 0x30 | `m_LightGlowBlend2` | *[O]*; *[R]* ctor default; *[U]* getter vtable slot 18 (tWPInGameData_LightGlow::LightGlowBlend2) returns this + 0x30 |
| 0x34 | `m_lastLightGlowBlend2` | *[O]*; *[R]* ctor default; *[U]* blend stores the target |
| 0x38 | `m_LightGlowBlend3` | *[O]*; *[R]* ctor default; *[U]* getter vtable slot 19 (tWPInGameData_LightGlow::LightGlowBlend3) returns this + 0x38 |
| 0x3C | `m_lastLightGlowBlend3` | *[O]*; *[R]* ctor default; *[U]* blend stores the target |

### `tWPInGameData_ScreenTint`

| Offset | Member | Evidence |
|---|---|---|
| 0x08 | `m_ScreenTintScaleR` | *[O]*; *[R]* ctor default; *[U]* getter vtable slot 20 (tWPInGameData_ScreenTint::ScreenTintScaleR) returns this + 0x8 |
| 0x0C | `m_lastScreenTintScaleR` | *[O]*; *[R]* ctor default; *[U]* blend stores the target |
| 0x10 | `m_ScreenTintScaleG` | *[O]*; *[R]* ctor default; *[U]* getter vtable slot 21 (tWPInGameData_ScreenTint::ScreenTintScaleG) returns this + 0x10 |
| 0x14 | `m_lastScreenTintScaleG` | *[O]*; *[R]* ctor default; *[U]* blend stores the target |
| 0x18 | `m_ScreenTintScaleB` | *[O]*; *[R]* ctor default; *[U]* getter vtable slot 22 (tWPInGameData_ScreenTint::ScreenTintScaleB) returns this + 0x18 |
| 0x1C | `m_lastScreenTintScaleB` | *[O]*; *[R]* ctor default; *[U]* blend stores the target |
| 0x20 | `m_ScreenTintOffsetR` | *[O]*; *[R]* ctor default; *[U]* getter vtable slot 23 (tWPInGameData_ScreenTint::ScreenTintOffsetR) returns this + 0x20 |
| 0x24 | `m_lastScreenTintOffsetR` | *[O]*; *[R]* ctor default; *[U]* blend stores the target |
| 0x28 | `m_ScreenTintOffsetG` | *[O]*; *[R]* ctor default; *[U]* getter vtable slot 24 (tWPInGameData_ScreenTint::ScreenTintOffsetG) returns this + 0x28 |
| 0x2C | `m_lastScreenTintOffsetG` | *[O]*; *[R]* ctor default; *[U]* blend stores the target |
| 0x30 | `m_ScreenTintOffsetB` | *[O]*; *[R]* ctor default; *[U]* getter vtable slot 25 (tWPInGameData_ScreenTint::ScreenTintOffsetB) returns this + 0x30 |
| 0x34 | `m_lastScreenTintOffsetB` | *[O]*; *[R]* ctor default; *[U]* blend stores the target |

### `tWPInGameData_SkyBox`

| Offset | Member | Evidence |
|---|---|---|
| 0x08 | `m_SkyBoxRotation` | *[O]*; *[R]* ctor default; *[U]* getter vtable slot 26 (tWPInGameData_SkyBox::SkyBoxRotation) returns this + 0x8 |
| 0x0C | `m_lastSkyBoxRotation` | *[O]*; *[R]* ctor default; *[U]* blend stores the target |

### `tWPInGameData_Sun`

| Offset | Member | Evidence |
|---|---|---|
| 0x08 | `m_SunPitchOffset` | *[O]*; *[R]* ctor default; *[U]* getter vtable slot 27 (tWPInGameData_Sun::SunPitchOffset) returns this + 0x8 |
| 0x0C | `m_lastSunPitchOffset` | *[O]*; *[R]* ctor default; *[U]* blend stores the target |
| 0x10 | `m_SunYawOffset` | *[O]*; *[R]* ctor default; *[U]* getter vtable slot 28 (tWPInGameData_Sun::SunYawOffset) returns this + 0x10 |
| 0x14 | `m_lastSunYawOffset` | *[O]*; *[R]* ctor default; *[U]* blend stores the target |
| 0x18 | `m_SunColorR` | *[O]*; *[R]* ctor default; *[U]* getter vtable slot 29 (tWPInGameData_Sun::SunColorR) returns this + 0x18 |
| 0x1C | `m_lastSunColorR` | *[O]*; *[R]* ctor default; *[U]* blend stores the target |
| 0x20 | `m_SunColorG` | *[O]*; *[R]* ctor default; *[U]* getter vtable slot 30 (tWPInGameData_Sun::SunColorG) returns this + 0x20 |
| 0x24 | `m_lastSunColorG` | *[O]*; *[R]* ctor default; *[U]* blend stores the target |
| 0x28 | `m_SunColorB` | *[O]*; *[R]* ctor default; *[U]* getter vtable slot 31 (tWPInGameData_Sun::SunColorB) returns this + 0x28 |
| 0x2C | `m_lastSunColorB` | *[O]*; *[R]* ctor default; *[U]* blend stores the target |
| 0x30 | `m_SunIntensity` | *[O]*; *[R]* ctor default; *[U]* getter vtable slot 32 (tWPInGameData_Sun::SunIntensity) returns this + 0x30 |
| 0x34 | `m_lastSunIntensity` | *[O]*; *[R]* ctor default; *[U]* blend stores the target |
| 0x38 | `m_SunType` | *[O]*; *[R]* ctor default; *[U]* getter vtable slot 33 (tWPInGameData_Sun::SunType) returns this + 0x38 |
| 0x3C | `m_lastSunType` | *[O]*; *[R]* ctor default; *[U]* blend stores the target |
| 0x40 | `m_LensIntensity` | *[O]*; *[R]* ctor default; *[U]* getter vtable slot 34 (tWPInGameData_Sun::LensIntensity) returns this + 0x40 |
| 0x44 | `m_lastLensIntensity` | *[O]*; *[R]* ctor default; *[U]* blend stores the target |
| 0x48 | `m_SunRadius` | *[O]*; *[R]* ctor default; *[U]* getter vtable slot 35 (tWPInGameData_Sun::SunRadius) returns this + 0x48 |
| 0x4C | `m_lastSunRadius` | *[O]*; *[R]* ctor default; *[U]* blend stores the target |

### `tWPInGameData_Surface`

| Offset | Member | Evidence |
|---|---|---|
| 0x08 | `m_SnowSparkleDensity` | *[O]*; *[R]* ctor default; *[U]* getter vtable slot 36 (tWPInGameData_Surface::SnowSparkleDensity) returns this + 0x8 |
| 0x0C | `m_lastSnowSparkleDensity` | *[O]*; *[R]* ctor default; *[U]* blend stores the target |

### `tWPInGameData_Lighting`

| Offset | Member | Evidence |
|---|---|---|
| 0x08 | `m_LightIrradianceName` | *[O]*; *[R]* ctor default; *[U]* getter vtable slot 37 (tWPInGameData_Lighting::LightIrradianceName) returns this + 0x8 |
| 0x10 | `m_lastLightIrradianceName` | *[O]*; *[R]* ctor default; *[U]* blend stores the target |
| 0x18 | `m_ShadowIrradianceName` | *[O]*; *[R]* ctor default; *[U]* getter vtable slot 38 (tWPInGameData_Lighting::ShadowIrradianceName) returns this + 0x18 |
| 0x20 | `m_lastShadowIrradianceName` | *[O]*; *[R]* ctor default; *[U]* blend stores the target |
| 0x28 | `m_TunnelIrradianceName` | *[O]*; *[R]* ctor default; *[U]* getter vtable slot 39 (tWPInGameData_Lighting::TunnelIrradianceName) returns this + 0x28 |
| 0x30 | `m_lastTunnelIrradianceName` | *[O]*; *[R]* ctor default; *[U]* blend stores the target |
| 0x38 | `m_ObjectIrradianceName` | *[O]*; *[R]* ctor default; *[U]* getter vtable slot 40 (tWPInGameData_Lighting::ObjectIrradianceName) returns this + 0x38 |
| 0x40 | `m_lastObjectIrradianceName` | *[O]*; *[R]* ctor default; *[U]* blend stores the target |
| 0x48 | `m_AmbientLightIntensityOffset` | *[O]*; *[R]* ctor default; *[U]* getter vtable slot 41 (tWPInGameData_Lighting::AmbientLightIntensityOffset) returns this + 0x48 |
| 0x4C | `m_lastAmbientLightIntensityOffset` | *[O]*; *[R]* ctor default; *[U]* blend stores the target |
| 0x50 | `m_RimLightIntensityOffset` | *[O]*; *[R]* ctor default; *[U]* getter vtable slot 42 (tWPInGameData_Lighting::RimLightIntensityOffset) returns this + 0x50 |
| 0x54 | `m_lastRimLightIntensityOffset` | *[O]*; *[R]* ctor default; *[U]* blend stores the target |

### `tWPInGameData_Weather`

| Offset | Member | Evidence |
|---|---|---|
| 0x08 | `m_SnowIntensity` | *[O]*; *[R]* ctor default; *[U]* getter vtable slot 43 (tWPInGameData_Weather::SnowIntensity) returns this + 0x8 |
| 0x0C | `m_lastSnowIntensity` | *[O]*; *[R]* ctor default; *[U]* blend stores the target |
| 0x10 | `m_FlakeSize` | *[O]*; *[R]* ctor default; *[U]* getter vtable slot 44 (tWPInGameData_Weather::FlakeSize) returns this + 0x10 |
| 0x14 | `m_lastFlakeSize` | *[O]*; *[R]* ctor default; *[U]* blend stores the target |
| 0x18 | `m_WindIntensity` | *[O]*; *[R]* ctor default; *[U]* getter vtable slot 45 (tWPInGameData_Weather::WindIntensity) returns this + 0x18 |
| 0x1C | `m_lastWindIntensity` | *[O]*; *[R]* ctor default; *[U]* blend stores the target |
| 0x20 | `m_WindRotation` | *[O]*; *[R]* ctor default; *[U]* getter vtable slot 46 (tWPInGameData_Weather::WindRotation) returns this + 0x20 |
| 0x24 | `m_lastWindRotation` | *[O]*; *[R]* ctor default; *[U]* blend stores the target |
| 0x28 | `m_PlayerWindIntensity` | *[O]*; *[R]* ctor default; *[U]* getter vtable slot 47 (tWPInGameData_Weather::PlayerWindIntensity) returns this + 0x28 |
| 0x2C | `m_lastPlayerWindIntensity` | *[O]*; *[R]* ctor default; *[U]* blend stores the target |
| 0x30 | `m_Temperature` | *[O]*; *[R]* ctor default; *[U]* getter vtable slot 48 (tWPInGameData_Weather::Temperature) returns this + 0x30 |
| 0x34 | `m_lastTemperature` | *[O]*; *[R]* ctor default; *[U]* blend stores the target |
| 0x38 | `m_SnowFlurries` | *[O]*; *[R]* ctor default; *[U]* getter vtable slot 49 (tWPInGameData_Weather::SnowFlurries) returns this + 0x38 |
| 0x3C | `m_lastSnowFlurries` | *[O]*; *[R]* ctor default; *[U]* blend stores the target |
| 0x40 | `m_SnowGravityMultiplier` | *[O]*; *[R]* ctor default; *[U]* getter vtable slot 50 (tWPInGameData_Weather::SnowGravityMultiplier) returns this + 0x40 |
| 0x44 | `m_lastSnowGravityMultiplier` | *[O]*; *[R]* ctor default; *[U]* blend stores the target |
| 0x48 | `m_SnowFluffItensity` | *[O]*; *[R]* ctor default; *[U]* getter vtable slot 51 (tWPInGameData_Weather::SnowFluffItensity) returns this + 0x48 |
| 0x4C | `m_lastSnowFluffItensity` | *[O]*; *[R]* ctor default; *[U]* blend stores the target |
| 0x50 | `m_SnowFluffWindIntensity` | *[O]*; *[R]* ctor default; *[U]* getter vtable slot 52 (tWPInGameData_Weather::SnowFluffWindIntensity) returns this + 0x50 |
| 0x54 | `m_lastSnowFluffWindIntensity` | *[O]*; *[R]* ctor default; *[U]* blend stores the target |
| 0x58 | `m_LightningChance` | *[O]*; *[R]* ctor default; *[U]* getter vtable slot 53 (tWPInGameData_Weather::LightningChance) returns this + 0x58 |
| 0x5C | `m_lastLightningChance` | *[O]*; *[R]* ctor default; *[U]* blend stores the target |
| 0x60 | `m_SnowFlakeColourA` | *[O]*; *[R]* ctor default; *[U]* getter vtable slot 54 (tWPInGameData_Weather::SnowFlakeColourA) returns this + 0x60 |
| 0x64 | `m_lastSnowFlakeColourA` | *[O]*; *[R]* ctor default; *[U]* blend stores the target |
| 0x68 | `m_SnowFlakeColourR` | *[O]*; *[R]* ctor default; *[U]* getter vtable slot 55 (tWPInGameData_Weather::SnowFlakeColourR) returns this + 0x68 |
| 0x6C | `m_lastSnowFlakeColourR` | *[O]*; *[R]* ctor default; *[U]* blend stores the target |
| 0x70 | `m_SnowFlakeColourG` | *[O]*; *[R]* ctor default; *[U]* getter vtable slot 56 (tWPInGameData_Weather::SnowFlakeColourG) returns this + 0x70 |
| 0x74 | `m_lastSnowFlakeColourG` | *[O]*; *[R]* ctor default; *[U]* blend stores the target |
| 0x78 | `m_SnowFlakeColourB` | *[O]*; *[R]* ctor default; *[U]* getter vtable slot 57 (tWPInGameData_Weather::SnowFlakeColourB) returns this + 0x78 |
| 0x7C | `m_lastSnowFlakeColourB` | *[O]*; *[R]* ctor default; *[U]* blend stores the target |
| 0x80 | `m_SnowFluffColourA` | *[O]*; *[R]* ctor default; *[U]* getter vtable slot 58 (tWPInGameData_Weather::SnowFluffColourA) returns this + 0x80 |
| 0x84 | `m_lastSnowFluffColourA` | *[O]*; *[R]* ctor default; *[U]* blend stores the target |
| 0x88 | `m_SnowFluffColourR` | *[O]*; *[R]* ctor default; *[U]* getter vtable slot 59 (tWPInGameData_Weather::SnowFluffColourR) returns this + 0x88 |
| 0x8C | `m_lastSnowFluffColourR` | *[O]*; *[R]* ctor default; *[U]* blend stores the target |
| 0x90 | `m_SnowFluffColourG` | *[O]*; *[R]* ctor default; *[U]* getter vtable slot 60 (tWPInGameData_Weather::SnowFluffColourG) returns this + 0x90 |
| 0x94 | `m_lastSnowFluffColourG` | *[O]*; *[R]* ctor default; *[U]* blend stores the target |
| 0x98 | `m_SnowFluffColourB` | *[O]*; *[R]* ctor default; *[U]* getter vtable slot 61 (tWPInGameData_Weather::SnowFluffColourB) returns this + 0x98 |
| 0x9C | `m_lastSnowFluffColourB` | *[O]*; *[R]* ctor default; *[U]* blend stores the target |

### `tWPInGameData_Danger`

| Offset | Member | Evidence |
|---|---|---|
| 0x08 | `m_Level` | *[O]*; *[R]* ctor default; *[U]* getter vtable slot 62 (tWPInGameData_Danger::Level) returns this + 0x8 |
| 0x0C | `m_lastLevel` | *[O]*; *[R]* ctor default; *[U]* blend stores the target |
| 0x10 | `m_PointRate` | *[O]*; *[R]* ctor default; *[U]* getter vtable slot 63 (tWPInGameData_Danger::PointRate) returns this + 0x10 |
| 0x14 | `m_lastPointRate` | *[O]*; *[R]* ctor default; *[U]* blend stores the target |

### `tWorldPainterQuery`

| Offset | Member | Evidence |
|---|---|---|
| 0x0 | `m_data` | *[O]* |
| 2 | `queryPosition` | (types *[O]*) |

### `cWorldPainterQuery`

| Offset | Member | Evidence |
|---|---|---|
| 0x08 | `m_x` | *[O]*; *[R]* ctor stores a sentinel; *[U]* queryPosition: the last fx (distance moved), then stores fx |
| 0x0C | `m_y` | *[O]*; *[R]* ctor like m_x; *[U]* queryPosition: the last fy |
| 0x10 | `m_regionType` | *[O]*; *[R]* ctor's argument (sb low byte, then the word with the id) |
| 0x14 | `m_next` | *[O]*; *[R]* ctor links this in front of m_queryListStart; dtor unlinks; *[U]* reset walks the list |
