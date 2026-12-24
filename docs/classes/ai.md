# cAI, cAIState and the state handlers (include/ai/ai.h): where the names come from

One instance per cGame: `cGame::load` allocates 0xD0 bytes tagged "AI". Retail's code: src/ai/aigroup.cpp (0x10F398),
aistate.cpp (0x113B10), ai.cpp (0x1286A0-0x12BE1F) and the inline functions at 0x144070 (src/ai/all_in_one_ai.cpp).

**Sources.** *On Tour*: the debug data of SSX On Tour (PSP): cAI, its base cAIState, the seven handlers, the enums,
the functions' signatures and the names of their locals. *Preview*: the July 2003 preview's inline functions, which
give the offsets of nearly every member up to 0x88 and of the two managers (`getRider` 0x24, retail 0x28 ...).
*Retail*: what the PS2 code does.

**Layout.** Retail has 6 riders, 2 players, 5 computers and 5 actors where On Tour has 4 / 4 / 3 / 3, and its bools
are words. cAIState is 0x28 bytes, On Tour's 0x24: its two bools share a word there. A replay frame holds the 0x28
bytes. The vptr follows the data, at 0xCC. The host's `Players` has six entries, so what follows it lies 16 bytes
further on.

| Member or constant | Evidence beyond On Tour's name |
|---|---|
| `CurrentAIState` | `forceAIState` installs a handler for each of 1 to 7, in the order of `tAIState` |
| `RaceRankType` | `UpdateRankingPlacement` does nothing for 0, ranks by the distance left for 1, by points for 2 |
| `EndOfRaceTimer` | `commonInit` stores -1; `onlineAICheck` starts it at 7200 ticks or less and counts it down |
| `kHostPlayer`, `kGuestPlayer` | ours: `InitPlayers` gives the host's player 1 and the guest's player 0 the remote input |
| `kOnePlayer`, `kTwoPlayers`, `kMaxPlayers` | ours |
| `isRiderCharacterRanked` | ours. On Tour's `isRiderStillNeeded(int RiderID)` stands in the same place with the same locals |

The handlers have three virtuals in the order of their tables, no destructor and no data but
`cPreRaceHandler::mState`. cRaceHandler has no `OnLoseState` of its own; its table holds cAIStateHandler's empty one,
the only body the base has.

**Retail oddities.** `UpdateAggression` keeps only the last rider's level in `PissedOffType`. The purge functions
leave deleted riders in `Riders`, past its count. `PodiumActorList` holds two characters, and nothing stops a third
actor from reading on.

**Compiler.** ai.cpp is built with `-fforce-addr` (configure.py): the constructor is plain C++ only with it.
`cAI::UpdateRankingPlacement` matches with `getNumRiders()` and not with the member: EA's code called its
inline functions.
