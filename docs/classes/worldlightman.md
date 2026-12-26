# cWorldLightMan: where the names and the layout come from

**Tags.** *[O]* SSX On Tour's debug data; *[P]* the July 2003 preview; *[R]* retail's allocations and
constructors; *[U]* how retail code uses a field.

## The header's types (include/visualfx/worldlightman.h)

cWorldLightMan: the world light manager. It caches, per lit instance, the real-time lighting (an irradiance set plus
the strongest nearby world lights), keyed by the instance's resource id in a 32-chain hash, and keeps 8 overlap
lists (the world lights around a cached position) that the entries share. The game's instance is
cGame::WorldLightMan (main/game.h, +0x90). EA's source: d:/ssx/code/source/visualfx/worldlightman.cpp (preview assert
strings); retail code: the ctor and dtor in visualfx/worldlightman (0x2F5180, 0x2F5230), the rest in
visualfx/worldlightman
(cWorldLightMan::initLightCache 0x2F5298 ... cWorldLightMan::CalcLightDist 0x2F6168).

Size 0x32A0: *[R]* cGame's load allocates it with operator new(0x32A0, "WorldLightMan") +
cWorldLightMan::cWorldLightMan (src/main/gameload.cpp); the last field, the entry count at 0x3290, plus the 16-byte
alignment gives 0x32A0.
*[O]* On Tour's class is 0x14A0 with the same members in the same order; its cache entries are 0x90 (retail 0x180: two
0xA0-byte irradiance sets instead of a tRTLightInfo and a 0x44-byte cIrradiance), so offsets from 0x210 on differ.
Base: none, no virtuals (no vptr).

A FLAT layout, like main/game.h: every field at its retail offset, no C++ inheritance yet. Evidence tags:
  *[R]* retail's constructor / destructor / initLightCache and the allocation size;
  *[U]* how retail code uses the field (the C bodies in src/visualfx/worldlightman.cpp and
      their asm);
  *[O]* SSX On Tour's DWARF (cWorldLightMan, tOverlapListNode, tLightCacheEntry): names, types and order.
The irradiance sets are cIrradiance (render/irradiance.h: 0xA0 bytes, copied as 10 qwords; the preview's
SetIrradiance__15cPS2GraphicsManRC15tIrradianceInfob takes the same block as tIrradianceInfo).

## `tWorldPainterQuery`

A world light (On Tour struct tLightRecord : tLightRecord_PSP, 0x68; retail 0x70: *[R]* cPS2LightMan::CreateLights
steps its record array by 0x70). It is a Nash space node of type kSNT_Light (6): cOverlapList::typed[] points at
it (cWorldLightMan::IntersectLights keeps the typed nodes whose type word (+0x8) is 6 and scores them with
GetIntensity). Retail agrees with On Tour's offsets from 0x14 on; its light type is at 0x10 (On Tour: m_eLightType at
0xC, m_iFlags at 0x10). Readers: cWorldLightMan::GetIntensity (*[O]* GetIntensity(const t4Vector&, const tLightRecord&)),
cWorldLightMan::CalcLightDist, cWorldLightMan::IntersectLights (*[O]* ..., tLightRecord** Lights, int Max),
cPS2LightMan::CreateLights (render/ps2lightman). EA's header for it is not known.

## `eNEWLightType`

A world light's type (tLightRecord::m_eLightType). *[O]* On Tour's enum eNEWLightType, names and values; *[U]*
cIrradiance::addWorldLight lights a point with the spot (1) and point (2) tests and adds nothing for a directional light (0).

## `tOverlapListNode`

*[O]* On Tour's ctor marks the node unused; *[R]* cWorldLightMan's ctor runs it over OverlapNodeList.

## `tLightCacheEntry`

*[O]* On Tour's ctor marks the entry unused; *[R]* cWorldLightMan's ctor runs it over LightCacheArray.

## Member by member

### `tLightRecord`

| Offset | Member | Evidence |
|---|---|---|
| 0x0C | `m_iFlags` | *[O]* m_iFlags (On Tour's m_eLightType / m_iFlags pair is swapped here: the halo records keep their flags at 0xC too, see cLightHalo::Process); *[U]* cChunkResolve::resolveLight / unresolveLight reject a light with 0x100 set |
| 0x10 | `m_eLightType` | *[O]* eNEWLightType (On Tour at 0xC): 0 directional, 1 spot, 2 point, 3 ambient; *[U]* GetIntensity and CreateLights switch on it |
| 0x14 | `m_fIntensity` | *[O]*; *[U]* GetIntensity, CreateLights |
| 0x18 | `m_fRGBIntensity` | *[O]*; *[U]* GetIntensity scales by it (and returns it for type 0) |
| 0x1C | `m_fMaxDistance` | *[O]*; *[U]* GetIntensity (fade past 3750 when >= 5000), CalcLightDist (range) |
| 0x20 | `m_fvColor` | *[O]* tf3Vector; *[U]* CreateLights: the colour's r, g, b |
| 0x2C | `m_fvDirection` | *[O]* tf3Vector; *[U]* CalcLightDist, CreateLights (normalised) |
| 0x38 | `m_fvWorldPos` | *[O]* tf3Vector; *[U]* CalcLightDist, CreateLights |
| 0x44 | `m_fvMin` | *[O]* tf3Vector (the bound box) |
| 0x50 | `m_fvMax` | *[O]* tf3Vector |
| 0x5C | `mSpotInnerCos` | (name ours) *[O]* anonymous union (spot cone); *[U]* GetIntensity: inner cosine; CreateLights: cone angle = pi/2 - func_0031C128(it) |
| 0x60 | `mSpotOuterCos` | (name ours) *[O]* anonymous union; *[U]* GetIntensity: outer cosine |
| 0x64 | `m_cDecayRate` | *[O]* char; *[U]* GetIntensity falloff power (1..3), CreateLights decay (lb) |
| 0x65 | `m_cDropOff` | *[O]* char; *[U]* GetIntensity cone power, CreateLights dropoff (lb) |

### `tOverlapListNode`

| Offset | Member | Evidence |
|---|---|---|
| 0x000 | `RID` | *[O]* tResourceID (world/worldcache.h; Invalid() = 0xFFFFFFFF); *[R]* ctor and initLightCache set -1; *[U]* flushOverlapCache sets -1, evictOverlapNode takes a -1 node first (RID == tResourceID::Invalid(), a word compare), getRealTimeLights stores the owning entry's id |
| 0x004 | `iTick` | *[O]*; *[R]* initLightCache 0; *[U]* getRealTimeLights stores the app tick; evictOverlapNode picks the oldest |
| 0x010 | `box` | *[O]*; *[U]* getRealTimeLights tests the entry position against it and rebuilds it as a 2000-unit cube around the position |
| 0x030 | `pOverlapList` | *[O]*; *[R]* initLightCache allocates it (cMemMan_alloc(0xA14, "RTLOverlapList"), On Tour cOverlapList 0xA14); *[U]* purgeLightCache frees it, getRealTimeLights fills it (cOverlapList::gettyped), IntersectLights walks it |

### `tLightCacheEntry`

| Offset | Member | Evidence |
|---|---|---|
| 0x000 | `RID` | *[O]*; *[R]* ctor and initLightCache set -1; *[U]* getRealTimeLights matches the instance id (+0x78); evictHashTableEntry hashes it (it loads RID and iTick as one doubleword, see the report) |
| 0x004 | `iTick` | *[O]*; *[R]* initLightCache 0; *[U]* getRealTimeLights stores the app tick; evictHashTableEntry picks the lowest |
| 0x010 | `RTlightInfo` | *[O]* (On Tour tRTLightInfo; retail a cIrradiance, render/irradiance.h); *[U]* getRealTimeLights copies ObjIrradiance here, adds the 4 strongest lights (IntersectLights1) and returns its address |
| 0x0B0 | `pos` | *[O]*; *[R]* initLightCache t4vect_Zero; *[U]* getRealTimeLights: the position the entry was lit at (relit after a move of 10, reloaded after 500) |
| 0x0C0 | `pOverlapNode` | *[O]*; *[R]* initLightCache 0; *[U]* getRealTimeLights takes it from evictOverlapNode |
| 0x0D0 | `ObjIrradiance` | *[O]* cIrradiance (On Tour's PSP one is 0x44; retail's 0xA0); *[U]* getRealTimeLights loads it from the world painter's object / light irradiance name, the default, or the custom irradiance |
| 0x170 | `pNext` | *[O]*; *[R]* initLightCache 0; *[U]* the hash chain (getRealTimeLights, evictHashTableEntry) |
| 0x174 | `pPrev` | *[O]*; *[R]* initLightCache 0; *[U]* ditto |

### `cWorldLightMan`

| Offset | Member | Evidence |
|---|---|---|
| 0x000 | `m_pNash` | *[O]*; *[R]* the ctor's pNash (cGame's BXNash); *[U]* initLightCache gives each overlap list it |
| 0x004 | `m_pWPQuery` | *[O]*; *[R]* ctor: cWorldPainterMan::getQuery(world painter, kWPR_Lighting); the dtor deletes it (virtual dtor); *[U]* getRealTimeLights queries it at the entry position (slot 2) and reads its irradiance names |
| 0x010 | `OverlapNodeList` | *[O]*; *[R]* ctor/initLightCache (see the node); *[U]* flushOverlapCache, evictOverlapNode, purgeLightCache |
| 0x210 | `LightCacheArray` | *[O]*; *[R]* ctor/initLightCache; *[U]* getRealTimeLights takes the next free one, evictHashTableEntry the least recently used |
| 0x3210 | `LightCacheHashTable` | *[O]*; *[R]* initLightCache zeroes; *[U]* getRealTimeLights: chain (RID >> 8) & 0x1F; evictHashTableEntry unlinks from it |
| 0x3290 | `m_uiNumLightCacheEntry` | *[O]*; *[R]* initLightCache 0; *[U]* getRealTimeLights counts up to 32 |
