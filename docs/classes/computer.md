# cComputer and cComputerState (include/ai/computer.h): where the names come from

A computer rider: `cAI::initComputerRiders` and `initComputerActors` allocate 0x1A90 bytes tagged "ComputerRider" and
"ComputerActorRider". Retail's code: src/ai/cmpturn.cpp (0x100250-0x10130F: the cruise logics), src/ai/computer.cpp
(0x108C80-0x10E027) and four inline functions, 0x144000-0x144067. EA's files: ai/computer.cpp and ai/cmpturn.cpp
(asserts).

**Sources.** *On Tour*: the debug data of SSX On Tour (PSP): the classes cComputer and cComputerState, their members
and order, the functions' signatures and the names of their locals and constants (`kAIMaxTargetDist`,
`kAIJumpSpeedDelta` ...). *Preview*: the July 2003 preview's inline functions (`getCurrentTarget`, `setInput`,
`setCruiseLogic`, `isAboutToRail`), 0x50 lower for this block. *Retail*: what the PS2 code does. The numbers in the
code are always retail's.

**Layout.** cRiderHandler 0x000, cComputerState 0xDF0 (0x150 bytes; On Tour's is 0xD0), cComputer's own two members
0xF40, the virtual base cRider 0xF50. Retail's bools are words and its three history tables have 15 entries where On
Tour's have 7: On Tour's offsets, counted again with those sizes, give every offset `Init` writes to. A replay frame
holds the 0x150 bytes, which confirms the size.

| Member or constant | Evidence beyond On Tour's name |
|---|---|
| `mGrabID`, `mTargetID` | `Init` stores -1; `kNoGrab` and `kNoTarget` are our names |
| `kNumGrabs` | ours; the tables' size, and `chooseRandomGrab` rolls 0 to 14 |
| `mPathDifficulty` | a short (`sh` / `lh`); `calculateDifficultyScore` asks for a path's easy, medium or hard flag for 0, 1 and 2; `ePathDifficulty` is our name |
| `mBoardPressTimer` | `followPathCruise` counts 60 ticks down, then leaves it at -1 |
| `eCruiseLogic` | ours, after the functions in `mCruiseLogic`, whose order is retail's table |
| `cruiseLogic` | On Tour: a pointer to a member function, `void ::* cruiseLogic` |
| `getTargetID` | ours: retail reads `mTargetID` through the address of the cComputerState base where the riders' array is indexed, as an inline function of the base does |
| `Deg2Rad` (computer.cpp) | EA's `deg2rad` was an inline function (On Tour has it): `checkForPunching` matches only with one |
| `kKphInCps` | 27.77778, one bit above `kph2cps`'s 1000 / 36. Retail's constants here (5 and 30 km/h) are made with it |

**Retail oddities.** `getRailslideCmd` stores a jump event's rail flag even when there was no event, so it stores
whatever the stack held. `getGateCmd` scales a random number of 32 bits by 0.01 and keeps the lowest bits of the
result. `getSpinCmd` ends in an empty `if`, in On Tour as well.

**Compiler.** computer.cpp is built with `-fforce-addr` (configure.py): getPrewindCmd, getSpinCmd, getGateCmd,
setupPrewindState and checkForBlock are plain C++ only with it. The inline functions' copies stand in
src/ai/all_in_one_ai.cpp.
