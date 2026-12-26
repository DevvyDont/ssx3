#ifndef VISUALFX_BOARDWAKEFX_H
#define VISUALFX_BOARDWAKEFX_H

// cWakeParams: how a board's wake is shaped and coloured now (cBoardWakeFX is in ai/riderhandler.h).
// docs/classes/riderfx.md says where the names and offsets come from.

#include "layout.h"
#include "bx/math3d.h"

struct cWakeParams {
    t4Vector mUp;                   // 0x00
    t4Vector mSide;                 // 0x10
    t4Vector mForward;              // 0x20
    float mSpeed;                   // 0x30
    float mAlpha;                   // 0x34
    float mVeryTightTurn;           // 0x38
    char unk_3C[0x4];               // 0x3C padding (t4Vector alignment)

    void Clear();
};

CHECK_OFFSET(cWakeParams, mUp, 0x00);
CHECK_OFFSET(cWakeParams, mSide, 0x10);
CHECK_OFFSET(cWakeParams, mForward, 0x20);
CHECK_OFFSET(cWakeParams, mSpeed, 0x30);
CHECK_OFFSET(cWakeParams, mAlpha, 0x34);
CHECK_OFFSET(cWakeParams, mVeryTightTurn, 0x38);
CHECK_OFFSET(cWakeParams, unk_3C, 0x3C);
CHECK_SIZE(cWakeParams, 0x40);

#endif /* VISUALFX_BOARDWAKEFX_H */
