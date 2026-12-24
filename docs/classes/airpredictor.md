# cAirPredictor (include/ai/airpredictor.h): where the names come from

One per rider: `cRider::loadRider` allocates 0xB0 bytes tagged "AirPredictor" (`cRider::mAirPredictor`). Retail's code is at
0x113138-0x113AD8; the July 2003 preview's asserts name the file, `source/ai/airpredictor.cpp`.

**Sources.** *On Tour*: the debug data of SSX On Tour (PSP). Its cAirPredictor has the same 0xB0 bytes in a base
cAirPredictorState: every member at the offset retail uses, `eSimState` with names and values, the functions'
signatures and locals, the getters, and the tuning constants' names. *Retail*: what the PS2 code does. The preview names no
method of it.

| Member or constant | Evidence beyond On Tour's name |
|---|---|
| `GuessLandPatchRID` | the constructor and reset store -1, simStep the hit patch's id |
| `GuessLandPatchUV` | reset copies 8 bytes from `t2vect_Zero`, simStep stores the hit's u and v |
| `GuessLandSurface` | reset -1; simStep the hit's surface; 13 (`eST_Impassable`) for an object or after giving up |
| `SurfaceFlags` | simStep stores the patch's flags or -1; cAirMotion::step tests the orientable bit |
| `SimState` | simStep searches the terrain in 0 and the objects otherwise; updateFlightPath sets 2 and 3 |
| `kAirDamping`, `kAirGravUp`, `kAirGravDown` | On Tour's globals; the values are retail's, turned back into per second |
| `kLongestIntersectRay`, `kMaxRayCosineError`, `kMaxPossibleAirSec` | the same |
| `kNoSurfaceFlags` | name ours |

**Compiler.** simStep keeps one FAKEMATCH: two equal arms, without which two registers swap. `p1 += ray` is a helper that
forbids the assembler to move it into the next call's delay slot; retail has a nop there.
