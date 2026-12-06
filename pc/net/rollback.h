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

/**
 * Turns rollback on for an online client (round N1B, pc/net/netgame.cpp): the ring holds @p maxDepth ticks plus
 * margin, no sync test. A re-simulated tick's pads come from the race's input timeline at tick_input (pc/net/race.cpp,
 * which the session corrects with PcRaceSetInput first), and its state hash becomes the frame's own (no comparison).
 * Call it before the race's first frame.
 */
void PcRollbackOnline(int maxDepth);

/**
 * The results gate without a ring (round N3C) for a process that simulates the race but rolls nothing back: the
 * dedicated server and spectators. A pending kGFSM_Finishline is released in the update entered at AI tick
 * finishTick + 32, as on the clients (whose ring gates it the same way), so every process enters the results at the
 * same tick; every tick such a process simulates counts as confirmed. Call it before the race's first frame; nothing
 * happens when a ring runs already (SSX3_ROLLBACK, SSX3_SYNCTEST). SSX3_ROLLBACK_GATE=0 turns it off (a test).
 */
void PcRollbackGateOnly(void);
/**
 * Round N3D: an online client's race is over (the results follow: no simulation is shared from there on). The ring's
 * memory goes, and rollback and the results gate are off again, as before PcRollbackOnline: a race the player then
 * starts from the menus is offline and classic. The cost summary is logged now. Nothing happens when rollback is a
 * test's (SSX3_ROLLBACK, SSX3_SYNCTEST).
 */
void PcRollbackOff(void);
/** PcRollbackRequest's answers (round N0A4). */
enum { kPcRollbackQueued = 0, kPcRollbackOutOfRing = -1, kPcRollbackInactive = -2 };

/**
 * Asks for a rollback to the frame that simulated AI tick @p aiTick, done at the next frame's entry (the earliest
 * of several requests wins); the frames from there to the present are re-simulated.
 * @return kPcRollbackQueued; kPcRollbackOutOfRing when the ring no longer holds a point that old (more than
 *         PcRollbackRingTicks() ticks back: nothing is done, the session must resynchronise); kPcRollbackInactive
 *         when no online race ring runs (PcRollbackOnline not called, or outside a race)
 */
int PcRollbackRequest(int aiTick);

/**
 * A fast-forward (a reconnect's catch-up) to AI tick @p untilAiTick: frames whose tick is more than the ring's reach
 * (PcRollbackRingTicks at full ring) before it take no point, so they cost only their own update; they cannot be a
 * rollback's target. The points resume on their own before the target; 0 cancels. Round N0A4.
 */
void PcRollbackCatchUp(int untilAiTick);

/**
 * The AI ticks between the newest frame and the oldest point a rollback can still reach (the ring holds the
 * session's depth + 10 points, less a margin of 2; paused frames take points without ticks). 0 when no ring runs.
 */
int PcRollbackRingTicks(void);

/** Online statistics: rollbacks done, frames re-simulated, requests too deep for the ring. */
void PcRollbackOnlineStats(unsigned int* rollbacks, unsigned int* frames, unsigned int* tooDeep);

#ifdef __cplusplus
}
#endif

#endif // PC_NET_ROLLBACK_H
