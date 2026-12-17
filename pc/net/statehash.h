// pc/net/statehash.h: the per-tick state hash of the simulation (online N0b; docs/online/DESIGN.md §4.8,
// docs/online/DETERMINISM.md). Host build only.
#ifndef PC_NET_STATEHASH_H
#define PC_NET_STATEHASH_H

#ifdef __cplusplus
extern "C" {
#endif

struct cAI;

/** The number of named field groups a line carries (the per-rider groups for 6 riders, then the global ones). */
enum { kStateHashGroupsPerRider = 10, kStateHashRiders = 6, kStateHashGlobalGroups = 4,
       kStateHashGroups = kStateHashGroupsPerRider * kStateHashRiders + kStateHashGlobalGroups };

/**
 * The state hash of @p ai's race as it stands: a 64-bit FNV-1a over the per-group hashes, each group a 32-bit FNV-1a
 * over named numeric fields (never raw bytes: no pointers, padding or uninitialised words).
 * @param ai      the race's AI (cAI): its clocks and riders
 * @param groups  if not null, receives the kStateHashGroups group hashes (an absent rider's groups are 0)
 * @return the tick's hash
 */
unsigned long long PcStateHash(const struct cAI* ai, unsigned int* groups);

/** pc/hooks.cpp's tick_end: the hash line (SSX3_STATE_HASH) and the scripted stop (SSX3_EXIT_TICK) of a tick. */
struct cGame;
void PcStateHashTickEnd(struct cGame* game);

/** pc/net/rollback.cpp: an online correction's re-simulated tick, its hash line again marked "c " (round N3I). */
void PcStateHashCorrected(struct cGame* game, unsigned long long h, const unsigned int* g);
/**
 * Round N4B: a snapshot of the state at AI tick @p aiTick's frame was put back (pc/net/rollback
 * PcRollbackSnapRestore): the ticks re-run up to the newest one already written are the abandoned timeline's
 * corrections, so their lines are "c " lines (as PcStateHashCorrected's), and tools/online/compare_runs.py
 * --corrected takes them in place of the first runs.
 */
void PcStateHashRestored(int aiTick);

/** The name of group @p i (0 .. kStateHashGroups - 1), e.g. "r2.vel" or "rand.ai". */
const char* PcStateHashGroupName(int i);

/**
 * Round RP1 (docs/online/REPLAYS.md 3.1; the input log's hash_version): the state hash's definition and the motion
 * hash's. A round that changes what a group hashes bumps kStateHashVersion; one that changes the pos or vel group
 * (the motion hash's) bumps both. A replay made where the state hash had another definition is checked by its motion
 * hash alone.
 */
enum { kStateHashVersion = 1, kMotionHashVersion = 1 };

/** Round RP1: 1 for the groups the motion hash folds (every rider's pos and vel: where the riders are and go). */
int PcStateHashMotionGroup(int i);

#ifdef __cplusplus
}
#endif

#endif // PC_NET_STATEHASH_H
