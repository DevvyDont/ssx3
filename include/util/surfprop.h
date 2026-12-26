#ifndef UTIL_SURFPROP_H
#define UTIL_SURFPROP_H

// cSurfPropCache: the snow-surface physics table, one tSurfData per surface type (cGame::SurfPropCache). EA's header:
// d:/ssx/code/source/util/surfprop.h ([P] the July 2003 preview's assert path, with "type >= 0 && type < eST_Num" from
// the inline getSurfData). Methods in util/bxps2memcard (init, purge).
// Size 0xD10 = 19 x 0xB0: [R] cGame::loadTrack: new (0xD10, "SurfPropCache") with the 19-row array ctor (view sTbl_F6B0 /
// sRow_F6B0 in main/game); [O] On Tour class cSurfPropCache (0xD10: tSurfData SurfData[19]; getSurfData(eSurfaceType)
// returns const tSurfData*). [U] the motions (cAirMotion::step / _resolve, cGroundMotion::resolve) index it by the
// hit's surface type x 0xB0 and read tSurfData members.
// Tags: [O] On Tour's DWARF; [P] preview assert; [R] retail allocation; [U] retail use.

#include "layout.h"
#include "ai/rider.h"   // tSurfData

struct cSurfPropCache {
    tSurfData SurfData[19];         // 0x000 [O]; [P] getSurfData's "type < eST_Num"; [R] 19 rows of 0xB0; [U] indexed by
                                    //       the surface type (eSurfaceType)

    const tSurfData* getSurfData(int type) const { return &SurfData[type]; }    // [O]

    // Methods bound to their retail symbols by asm labels.
    void init();
    void purge();
};

CHECK_OFFSET(cSurfPropCache, SurfData, 0x000);
CHECK_SIZE(cSurfPropCache, 0xD10);

// The slip friction curves, four points each, as cSurfPropCache::init copies them (names ours, after the grounds).
extern t2Vector* slipFriction_Snow_Packed __asm__("D_004A38A4");
extern t2Vector* slipFriction_Snow_Loose __asm__("D_004A38AC");
extern t2Vector* slipFriction_Snow_Powder __asm__("D_004A38B4");
extern t2Vector* slipFriction_Snow_DeepPowder __asm__("D_004A38BC");
extern t2Vector* slipFriction_Ice_Surface __asm__("D_004A38C4");
extern t2Vector* slipFriction_Water_Surface __asm__("D_004A38CC");
extern t2Vector* slipFriction_Slush_Surface __asm__("D_004A38D4");
extern t2Vector* slipFriction_Rock_Surface __asm__("D_004A38DC");
extern t2Vector* slipFriction_Rock_WipeOut __asm__("D_004A38E4");
extern t2Vector* slipFriction_Gravel_Surface __asm__("D_004A38EC");
extern t2Vector* slipFriction_Wood_Surface __asm__("D_004A38F4");
extern t2Vector* slipFriction_Metal_Surface __asm__("D_004A38FC");
extern t2Vector* slipFriction_Glass_Surface __asm__("D_004A3904");
extern t2Vector* slipFriction_Sand_Surface __asm__("D_004A390C");
extern t2Vector* slipFriction_Impassable __asm__("D_004A3914");
extern t2Vector* slipFriction_BlackIce __asm__("D_004A391C");
extern t2Vector* slipFriction_Grass __asm__("D_004A3924");
extern t2Vector* slipFriction_Pavement __asm__("D_004A392C");
extern t2Vector* slipFriction_Concrete __asm__("D_004A3934");

#endif /* UTIL_SURFPROP_H */
