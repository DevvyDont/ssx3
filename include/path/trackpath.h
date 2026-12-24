#ifndef PATH_TRACKPATH_H
#define PATH_TRACKPATH_H
#pragma interface

// cTrackPath: one track path of the path file (the race line a rider follows) - a cPath (path/basepath.h) plus the
// distance left from its start to the finish (BaseDistanceLeft): getEventsInRange / isForkInPath take distances left
// and turn them into path distances (BaseDistanceLeft - d) before calling cPath's. cPathSys::TrackPaths (path/pathsys.h) is
// the array cPathSys_loadTrackPaths allocates ("TrackPaths") and builds with the inlined array ctor (vtable cTrackPath_vtbl
// at +0x34), then cPath_initPath fills each one (populateDataWithDefaults / populateData: slots 3 / 4).
// cRider::TrackPath (ai/rider.h) points to one; the preview's cRider::getTrackPath returns it.
// EA's source: d:/ssx/code/source/path/trackpath.cpp (preview assert path). Retail code: unit path/trackpath
// (0x0026A068..0x0026A138) and the out-of-line inline getter in path/all_in_one_path (0x0026C430).
//
// Size 0x3C: [R] cPathSys_loadTrackPaths steps the array 0x3C (vptr 0x34, word 0x38); [O] On Tour's cTrackPath is
// 0x3C (BaseDistanceLeft 0x38).
// Base: cPath (0x00-0x38, path/basepath.h; its vptr at 0x34 is the only one).
// Vtable cTrackPath_vtbl (cTrackPath's; preview _vt$10cTrackPath; 4 slots: 1 cTrackPath_getEventsInRange,
// 2 cTrackPath_isForkInPath, 3 cTrackPath_populateDataWithDefaults, 4 cTrackPath_populateData).
//
// A real C++ class (`#pragma interface`): cTrackPath : cPath, its own members at their retail offsets. Evidence tags:
//   [R] the inlined array ctor in cPathSys_loadTrackPaths;
//   [P] the preview's inline getter getBaseDistanceLeft__C10cTrackPath (lwc1 0x38; tools/layout_xlate.py: "seen",
//       preview == retail); cPath's getNumEvents / getAllEvents;
//   [U] how retail code uses the field;
//   [O] SSX On Tour's DWARF (class cTrackPath; class cPath): names, types, order and offsets.
// t3Vector members are float[3], as in path/basepath.h.

#include "layout.h"
#include "vtable.h"
#include "path/basepath.h"

struct cPath;
class cTrackPath : public cPath {
public:
    // 0x000-0x037: cPath's members and its vptr (0x034; path/basepath.h)
    float BaseDistanceLeft;         // 0x038 [O]; [P] getBaseDistanceLeft (lwc1 0x38); [U] populateDataWithDefaults = 0
                                    //       (sw $0), populateData(id 0) reads a float into it; getEventsInRange /
                                    //       isForkInPath subtract from it (lwc1; view sBXRangeList field_0x38)

    // Methods bound to their retail symbols by asm labels.
    cTrackPath() {}                 // inline ([R] cPathSys_loadTrackPaths' array new)
    // Overrides, slots [R] cTrackPath_vtbl:
    virtual int getEventsInRange(float ldist, float hdist, tPathEventNode* out, int maxOut)
        __asm__("cTrackPath_getEventsInRange");                               // 1
    virtual bool isForkInPath(float ldist, float hdist) __asm__("cTrackPath_isForkInPath");   // 2
    virtual void populateDataWithDefaults() __asm__("cTrackPath_populateDataWithDefaults__FPv");   // 3
    virtual void populateData(char* src, int fieldId, int size) __asm__("cTrackPath_populateData");   // 4
    float getBaseDistanceLeft() const __asm__("cTrackPath_getBaseDistanceLeft");
    static float getFinishLineParam(cPath* table) __asm__("cTrackPath_getFinishLineParam");
};

CHECK_OFFSET(cTrackPath, BaseDistanceLeft, 0x038);
CHECK_SIZE(cTrackPath, 0x3C);

RETAIL_VTABLE_ALIAS("_vt$10cTrackPath", "cTrackPath_vtbl")

#endif /* PATH_TRACKPATH_H */
