#ifndef PATH_AIPATH_H
#define PATH_AIPATH_H
#pragma interface

// cAIPath: one AI path of the path file - a cPath (path/basepath.h) plus its attribute bits and whether it is a reset
// path. cPathSys::AIPaths (path/pathsys.h) is the array cPathSys_loadAIPaths allocates ("AIPaths") and builds with the
// inlined array ctor (vtable cAIPath_vtbl at +0x34), then cPath_initPath reads each one, which calls the virtual
// populateDataWithDefaults / populateData (slots 3 / 4) to fill the members below. cRider::AIPath (ai/rider.h) points
// to one; the preview's cRider::getAIPath returns it.
// EA's source: d:/ssx/code/source/path/aipath.cpp (preview assert path). Retail code: unit path/aipath
// (0x00269EC0..0x0026A000) and the out-of-line inline getters in path/all_in_one_path (0x0026C420 / 0x0026C428).
//
// Size 0x40: [R] cPathSys_loadAIPaths steps the array 0x40 (vptr 0x34, words 0x38 / 0x3C); [O] On Tour's cAIPath is
// 0x40 (PathAttributes 0x38, IsResetPath 0x3C).
// Base: cPath (0x00-0x38, path/basepath.h; its vptr at 0x34 is the only one).
// Vtable cAIPath_vtbl (cAIPath's; preview _vt$7cAIPath; 4 slots: 1 cPath_getEventsInRange, 2 cPath_isForkInPath,
// 3 cAIPath_populateDataWithDefaults, 4 cAIPath_populateData).
//
// A real C++ class (`#pragma interface`): cAIPath : cPath, its own members at their retail offsets. Evidence tags:
//   [R] the inlined array ctor in cPathSys_loadAIPaths;
//   [P] the preview's inline getters getPathAttributes__C7cAIPath (lw 0x38) and getIsResetPath__C7cAIPath (lw 0x3C)
//       (tools/layout_xlate.py: "seen", preview == retail); cPath's getNumEvents / getAllEvents;
//   [U] how retail code uses the field;
//   [O] SSX On Tour's DWARF (class cAIPath; class cPath): names, types, order and offsets.
// t3Vector members are float[3], as in path/basepath.h.

#include "layout.h"
#include "vtable.h"
#include "path/basepath.h"

struct cPath;
struct t4Vector;

class cAIPath : public cPath {
public:
    // 0x000-0x037: cPath's members and its vptr (0x034; path/basepath.h)
    // The path-file field ids populateData reads (names ours). [U] populateData reads a tInt32 into PathAttributes for
    // 100 and into IsResetPath for 101 and ignores every other id.
    enum eDataField { kFieldPathAttributes = 100, kFieldIsResetPath = 101 };
    // PathAttributes bits 4-6: how the path's speed limit applies. [O] On Tour's enum tPathSpeed, names and values
    // (cComputer::scorePath's local SpeedCheck); [U] cComputer::scorePath rejects the path above its speed limit for
    // PS_SpeedLimit and below it for PS_SpeedMinimum.
    enum tPathSpeed { PS_SpeedLimit = 0, PS_SpeedMatch = 1, PS_NoPref = 2, PS_SpeedMinimum = 3, PS_MaxNum = 4 };
    // PathAttributes bits 7-9: that speed, in km/h ([O]).
    enum tSpeedLimit { SL_None = 0, SL_20 = 1, SL_40 = 2, SL_60 = 3, SL_80 = 4, SL_100 = 5, SL_120 = 6, SL_MaxNum = 7 };

    int PathAttributes;             // 0x038 [O]; [P] getPathAttributes (lw 0x38); [U] populateDataWithDefaults = 46,
                                    //       populateData(id 100) reads a tInt32 into it; cAIPath_getPathAttributes
    int IsResetPath;                // 0x03C [O] (an int in On Tour too); [P] getIsResetPath (lw 0x3C); [U]
                                    //       populateDataWithDefaults = 1, populateData(id 101); cAIPath_getIsResetPath

    // Methods bound to their retail symbols by asm labels.
    cAIPath() {}                    // inline ([R] cPathSys_loadAIPaths' array new)
    // Overrides, slots [R] cAIPath_vtbl (1 / 2 are cPath's):
    virtual void populateDataWithDefaults() __asm__("cAIPath_populateDataWithDefaults__FPv");   // 3
    virtual void populateData(char* src, int fieldId, int size) __asm__("cAIPath_populateData");   // 4
    int getPathAttributes() const __asm__("cAIPath_getPathAttributes");
    int getIsResetPath() const __asm__("cAIPath_getIsResetPath");
    static bool isResetPermitted(cPath* table, float x) __asm__("cAIPath_isResetPermitted");
};

// EA's two helpers for PathAttributes ([O]).
static inline int SpeedLimitConvert(cAIPath::tSpeedLimit value)
{
    if (value == cAIPath::SL_20)
        return 20;
    if (value == cAIPath::SL_40)
        return 40;
    if (value == cAIPath::SL_60)
        return 60;
    if (value == cAIPath::SL_80)
        return 80;
    if (value == cAIPath::SL_100)
        return 100;
    if (value == cAIPath::SL_120)
        return 120;
    return 0;
}

static inline void decodePathAttributes(int arg, int& score, int& speedtype, int& speedlimit, bool& isEasy,
                                        bool& isMedium, bool& isHard, bool& isShortcut)
{
    score = (arg >> 10) * 10;
    speedlimit = (arg >> 7) & 7;
    speedtype = (arg >> 4) & 7;
    isEasy = (arg >> 3) & 1;
    isMedium = (arg >> 2) & 1;
    isHard = (arg >> 1) & 1;
    isShortcut = arg & 1;
    if (speedlimit > 8)
        speedlimit = 0;
}

CHECK_OFFSET(cAIPath, PathAttributes, 0x038);
CHECK_OFFSET(cAIPath, IsResetPath, 0x03C);
CHECK_SIZE(cAIPath, 0x40);

RETAIL_VTABLE_ALIAS("_vt$7cAIPath", "cAIPath_vtbl")

extern "C" t4Vector cAIPath_getResetPos(cPath* path, float* pathParam);

#endif /* PATH_AIPATH_H */
