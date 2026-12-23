# cDangerMan (include/ai/dangerman.h): where the names come from

One instance per cAI: `cAI::cAI` allocates 0xB60 bytes tagged "DangerMan". Retail's code is at 0x101310-0x101A28 and, for
the two inline functions, 0x1441A0-0x144364.

**Sources.** *On Tour*: the debug data of SSX On Tour (PSP): class cDangerMan (0xB48), its nested types, member names, types
and order, the functions' signatures and locals, and `source/ai/dangerman.cpp` / `ai.h` as file names in asserts. *Retail*:
what the PS2 code does. The July 2003 preview names `getDangerMan__C3cAI`, nothing of cDangerMan itself.

**Layout.** Retail has 6 rider records where On Tour has 4, so every member from `mDangerZoneTrackHeap` on lies 0x18
further (0x73C -> 0x754). The constructor's two loops of -1 are the constructors of the elements and zones (their
`tResourceID`); `Reset` shows the rest: elements dead, 6 rider records cleared, 64 zones chained into the inactive list.

| Member or constant | Evidence beyond On Tour's name |
|---|---|
| `eDangerElemState` | On Tour's enum, names and values; Reset stores 2, AddDangerElem takes a 2 and makes it 0 |
| `endDelaySecsLeft` | Update takes 1/60 off it while the state is 1 |
| `mNumActiveAvalanche` | visualfx/avalanche.cpp counts it up and down |
| `mRiderIndexDangerZoneCheck` | Update reads it; only Reset writes it |
| `kDangerLevelExpirySecs`, `kDangerAvalancheProximityLevel2` / `3`, `kUpdateTime`, `kFrameUpdateHz` | On Tour's globals; the values are retail's (On Tour keeps the distances in metres and multiplies by 100) |
| `kMaxDangerElems`, `kMaxDangerZones`, `kMaxRiders` | names are ours |

**A retail bug.** Update tests one rider a tick against the zones, `mRiderIndexDangerZoneCheck`, but never stores the next
index: only rider 0 is ever tested. On Tour's Update stores index + 1 at that place.

**Compiler.** Update matches as plain C++ only with `-fforce-addr` (configure.py). The two inline functions stand in
src/ai/dangerman.inl, after their callers, and src/ai/all_in_one_ai.cpp emits them.
