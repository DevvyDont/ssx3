#ifndef FE_HEARTBEAT_H
#define FE_HEARTBEAT_H

// cHeartBeat: the debug front end's heartbeat trace (fe/debugfe): two angles and phases and a 64-entry history ring
// that draw draws. Methods: update, draw.
//
// Size 0x214 (On Tour's; retail's methods reach 0x210, the last member). A FLAT layout, like main/game.h: member names,
// order and offsets are EA's, from SSX On Tour's PSP DWARF ([O]), and every retail access through `this` in the methods
// falls on a member start (tools/gen/self_offsets.py).

#include "layout.h"
#include "bx/math3d.h"


struct cHeartBeat {
    t2Vector Angle;                 // 0x000 the sines' angles, a little further each step
    t2Vector Phase;                 // 0x008 the angles' own drift
    t2Vector History[64];           // 0x010 the trail
    int HistoryIdx;                 // 0x210 [O]

    cHeartBeat();
    void update();
    void draw(int tid);
};

CHECK_OFFSET(cHeartBeat, Angle, 0x000);
CHECK_OFFSET(cHeartBeat, Phase, 0x008);
CHECK_OFFSET(cHeartBeat, History, 0x010);
CHECK_OFFSET(cHeartBeat, HistoryIdx, 0x210);
CHECK_SIZE(cHeartBeat, 0x214);

#endif
