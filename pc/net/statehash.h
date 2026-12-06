// pc/net/statehash.h: the per-tick state hash of the simulation (online N0b; notes/online/DESIGN.md §4.8,
// notes/online/DETERMINISM.md). Host build only.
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

#ifdef __cplusplus
}
#endif

#endif // PC_NET_STATEHASH_H
