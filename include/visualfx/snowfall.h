#ifndef VISUALFX_SNOWFALL_H
#define VISUALFX_SNOWFALL_H
#pragma interface

// cSnowFall: the falling snow, six boxes of flakes for each view. docs/classes/snowfall.md says where the names and
// offsets come from.

#include "layout.h"
#include "vtable.h"
#include "object/objnode.h"
#include "bx/math3d.h"

struct cObjNode;
struct cSnowBox;

struct cSnowFall : public cObjNode {
    enum { kMaxNumSnowBoxes = 12 };     // six a view
    cSnowBox* mSnowBoxes[kMaxNumSnowBoxes];           // 0x10
    t4Vector mLastCameraPosition[2];    // 0x40

    cSnowFall(int bucket);
    virtual ~cSnowFall();
    virtual void update();
    virtual void render();
    virtual void writeToReplayFrame(cBxReplayFrame*);
    virtual void readFromReplayFrame(cBxReplayFrame*);
};

CHECK_OFFSET(cSnowFall, mSnowBoxes, 0x10);
CHECK_OFFSET(cSnowFall, mLastCameraPosition, 0x40);
CHECK_SIZE(cSnowFall, 0x60);
RETAIL_VTABLE_ALIAS("_vt$9cSnowFall", "cSnowFall_vtbl")

#endif /* VISUALFX_SNOWFALL_H */
