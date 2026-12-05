// pc/net/rollback.h: whole-state rollback of the simulation, and its sync test (online N0a; notes/online/ROLLBACK.md,
// DESIGN.md §4.2.3, §4.3, §4.3.1, RESIDENCY.md H1-H3). Host build only.
#ifndef PC_NET_ROLLBACK_H
#define PC_NET_ROLLBACK_H

#ifdef __cplusplus
extern "C" {
#endif

struct cGame;

/**
 * pc/hooks.cpp's tick_input: during a re-simulated tick, nothing to record (the pads hold the tick's recorded input).
 * @return 1 for a re-simulated tick (the input recorder skips it), 0 otherwise
 */
int PcRollbackTickInput(struct cGame* game);

/**
 * pc/hooks.cpp's tick_end: with rollback on, records the state hash of a tick simulated the first time, or checks a
 * re-simulated tick's hash against it (the sync test; a difference is logged with the tick and the field groups).
 * @return 1 for a re-simulated tick (no hash line, no scripted stop), 0 otherwise
 */
int PcRollbackTickEnd(struct cGame* game);

/** True while the rollback re-simulates frames (the sound layer and the page work check it). */
int PcRollbackResimulating(void);
/**
 * The online layer's confirmed tick (round N0F): a finish asked for at or before it may start the results (the results
 * gate, notes/online/COVERAGE.md); until the first call the sync test's window stands in.
 * @param aiTick the newest AI tick whose inputs are all final
 */
void PcRollbackConfirm(int aiTick);

#ifdef __cplusplus
}
#endif

#endif // PC_NET_ROLLBACK_H
