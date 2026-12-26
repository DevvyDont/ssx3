# cSplashManager: where the names and the layout come from

**Tags.** *[O]* SSX On Tour's debug data; *[P]* the July 2003 preview; *[R]* retail's allocations and
constructors; *[U]* how retail code uses a field.

## The header's types (include/visualfx/splashfx.h)

cSplashManager: the camera snow-splash effect of one view - snow drops (tDrop) and ice crystals (tCrystal) drawn on
the screen when the camera moves through falling snow or a rider's impact spray reaches it ("Camera Snow Splash
Effects"; tuned by the static cSplashToggles, the "SplashToggles" debug menu). A scene node (cObjNode) in a bucket:
cGame::load builds one per view; cGame::getSplashManager(i) returns it. EA's source:
d:/ssx/code/source/visualfx/splashfx.cpp (the preview keeps that path next to the "SplashToggles" tag and the
_vt$14cSplashManager / _vt$14cSplashToggles vtables); retail: splat unit visualfx/splashfx (tDrop::tDrop 0x002F2588
..
cSplashManager::ReportSnowfall 0x002F4330).

Size 0x1030: *[R]* cGame::load: cMemMan_alloc(0x1030, "cSplashManager") + cSplashManager::cSplashManager(p, bucket 2,
view); the ctor builds 30 tDrop of 0x3C from +0x1C and 30 tCrystal of 0x4C from +0x724 (= 0x1C + 30 * 0x3C) and
zeroes 0x100C..0x1024 (0x724 + 30 * 0x4C = 0x100C). *[O]* On Tour's is 0x14F0 (16-aligned t4Vector/tARGB in its drops
and crystals, a 0xC-byte cObjNode); member order is the same.
Base: cObjNode (object/objnode.h, 0x10). Its vptr at 0xC is the only one: cSplashManager_vtbl
(D_00488230, 14 slots: 1 dtor, 2 update, 4 render, 14 reset; the rest are cObjNode's).

Derives from cObjNode; its own members FLAT, every field at its retail offset. Tags: *[R]* retail
constructors (cSplashManager::cSplashManager, tDrop::tDrop, tCrystal::tCrystal) and the allocation; *[U]* how retail
code uses the field; *[O]* SSX On Tour's DWARF (cSplashManager, tDrop, tCrystal); *[P]* layout_xlate.py pairs 4 methods
(dtor, update, render, reset): preview == retail at 0xC, 0x10, 0x14, 0x18, 0x100C, 0x1010, 0x1020.

## `cSplashManager`

cObjNode (object/objnode.h, 0x10): the vptr at 0x0C:
  *[R]* cSplashManager::cSplashManager / __cSplashManager store cSplashManager_vtbl; *[P]* 0xC; *[U]*
      cSplashManager::CameraSnapped calls slot 14 (reset)
14 *[O]* cSplashManager::reset; *[R]* cSplashManager_vtbl slot 14 is cSplashManager::reset; *[U]*
cSplashManager::CameraSnapped

## Member by member

### `tDrop`

| Offset | Member | Evidence |
|---|---|---|
| 0x000 | `mActive` | *[O]* bool (a word in retail); *[R]* tDrop::tDrop zeroes it; *[U]* init / update |
| 0x004 | `mPosition` | *[O]* t2Vector; *[U]* init (ldl/ldr copy), update, render |
| 0x00C | `mSize` | *[O]* t2Vector; *[U]* init, update, render |
| 0x014 | `mVelocity` | *[O]* t2Vector; *[U]* init, update |
| 0x01C | `mAge` | *[O]*; *[U]* init zeroes it, update, render |
| 0x020 | `mDeath` | *[O]*; *[U]* init, update, render |
| 0x024 | `mColour` | *[O]* tARGB {A, R, G, B}; *[U]* init, render (ldl/ldr) |
| 0x034 | `mRotation` | *[O]*; *[U]* init, render |
| 0x038 | `mRotationChangeOverLifetime` | *[O]*; *[U]* init, render |

### `tCrystal`

| Offset | Member | Evidence |
|---|---|---|
| 0x000 | `mNumSpawned` | *[O]*; *[U]* init zeroes it; cSplashManager::update counts the drops it sheds |
| 0x004 | `mActive` | *[O]* bool (a word); *[R]* tCrystal::tCrystal zeroes it; *[U]* init, update |
| 0x008 | `mPosition` | *[O]* t2Vector; *[U]* init, update, render |
| 0x010 | `mSize` | *[O]* t2Vector; *[U]* init, render |
| 0x018 | `mVelocity` | *[O]* t2Vector; *[U]* init, update |
| 0x020 | `mAge` | *[O]*; *[U]* init, update, render |
| 0x024 | `mDeath` | *[O]*; *[U]* init, update, render |
| 0x028 | `mColour` | *[O]* tARGB; *[U]* init, render (ldl/ldr) |
| 0x038 | `mRotation` | *[O]*; *[U]* init, render |
| 0x03C | `mRotationChangeOverLifetime` | *[O]*; *[U]* init, render |
| 0x040 | `mSmallMovementTimeLeft` | *[O]*; *[U]* init, update |
| 0x044 | `mSmallMovementX` | *[O]*; *[U]* init, update |
| 0x048 | `mSmallMovementY` | *[O]*; *[U]* init, update |

### `cSplashManager`

| Offset | Member | Evidence |
|---|---|---|
| 0x010 | `mViewIndex` | *[O]*; *[R]* the ctor's viewIndex; *[P]* 0x10; *[U]* update / render pick the view |
| 0x014 | `mNumActiveDrops` | *[O]*; *[R]* zeroed; *[P]*; *[U]* AddDrop, reset, update, render |
| 0x018 | `mNumActiveCrystals` | *[O]*; *[R]* zeroed; *[P]*; *[U]* AddCrystal, reset, update, render |
| 0x01C | `mDropList` | *[O]*; *[R]* 30 x tDrop::tDrop, stride 0x3C; *[U]* update / render walk them |
| 0x724 | `mCrystalList` | *[O]*; *[R]* 30 x tCrystal::tCrystal, stride 0x4C; *[U]* update / render |
| 0x100C | `mLastCameraPositionValid` | *[O]* bool (a word); *[R]* zeroed; *[P]*; *[U]* reset clears, update sets / tests |
| 0x1010 | `mLastCameraPosition` | *[O]*; *[R]* (0, 0, 0, 1.0); *[P]*; *[U]* update (lq/sq, lqc2), ReportImpactLocal (lqc2) |
| 0x1020 | `mLastCameraSpeed` | *[O]*; *[R]* zeroed; *[P]*; *[U]* update stores it, ReportSnowfall reads it |
| 0x1024 | `mNumSplashesToAdd` | *[O]*; *[R]* zeroed; *[U]* reset, AddSplashes, ReportImpactLocal, ReportSnowfall |
| 0x1028 | `mLastSnowfallIntensity` | *[O]*; *[U]* reset zeroes it; ReportSnowfall / ReportImpactLocal |
