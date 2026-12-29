// pc/net/rollback.h: whole-state rollback of the simulation, and its sync test (online N0a; docs/online/ROLLBACK.md,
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
 * Round K2: the number of the frame being updated (a re-simulated frame's is its first run's): a per-frame decision
 * taken outside the rolled-back state (pc/ctm/world.cpp's held frames) is kept by it.
 */
unsigned int PcRollbackFrameNo(void);
/**
 * host/gfx/frustumlists.cpp's GfxFrustumListsDone (a view's world walk ended): in a first run's render, records the
 * view's lit instances for its re-simulations, whose dropped renders skip the walk (round RX, frustum_walk).
 */
struct FrustumIntersector;
void PcRollbackFrustumDone(const struct FrustumIntersector* fi);
/**
 * The online layer's confirmed tick (round N0F): a finish asked for at or before it may start the results (the results
 * gate, docs/online/COVERAGE.md); until the first call the sync test's window stands in.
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
 * Round HD: the AI tick whose frame's entry the results gate releases the finish line at (the finish tick asked +
 * 32, once confirmed), or -1 (no online ring, no finish asked yet). The frame of that tick is the ring's last in the
 * race's flow: the next frame's entry ends it (the finish line's replay), so a heat's end takes its corrections there.
 */
int PcRollbackGateTick(void);

/**
 * The AI ticks between the newest frame and the oldest point a rollback can still reach (the ring holds the
 * session's depth + 10 points, less a margin of 2; paused frames take points without ticks). 0 when no ring runs.
 */
int PcRollbackRingTicks(void);

/**
 * The same once one more tick has run. Its frame pushes the ring's oldest point out, and the up to three frames behind
 * that one may have no point (re-simulated ones keep one in four): the reach then falls by three at once.
 * @return the AI ticks between the next tick and the oldest point left; 0 while the ring fills (nothing leaves it) or
 *         when no ring runs
 */
int PcRollbackRingTicksNext(void);

/** Online statistics of the race (round HD: reset by PcRollbackOnline): rollbacks done, frames re-simulated, requests
 * too deep for the ring. */
void PcRollbackOnlineStats(unsigned int* rollbacks, unsigned int* frames, unsigned int* tooDeep);
/**
 * Round N4 (docs/online/ROLLBACK.md section 15): the server's state hash of race tick @p raceTick (AI tick @p aiTick)
 * has matched this client's: when the newest snapshot is SSX3_NET_SNAP_EVERY seconds older (default 5), the ring's
 * point of the frame entered after that tick is copied into the chain (SSX3_NET_SNAPS of them, default 3; 0: none),
 * with the tick's rebuilt pads. A snapshot is only ever of a confirmed state the server's hash vouches for.
 * @return 1 when kept, 0 when not (not due; no point of that tick in the ring, e.g. a catch-up's frames), -1 not
 *         yet (round N4B: the frame after that tick is not entered yet, as for a watcher, whose hashes are compared
 *         as soon as it simulates the tick: the caller asks again at the next frame)
 */
int PcRollbackSnapKeep(int raceTick, int aiTick);
/**
 * Round HD: PcRollbackSnapKeep with the log's reason @p why (a heat's start: pc/net/netgame.cpp keeps the restart's
 * state, the ring's first point, before any hash of the heat is compared).
 */
int PcRollbackSnapKeepWhy(int raceTick, int aiTick, const char* why);
/**
 * Round N4: a desync's resynchronisation without the reload. Called at a frame's entry (pc/net/race's frame hook,
 * before cGame::update): puts the newest snapshot back, as a rollback's restore does (the kept ranges stay live:
 * the sound, the streamer, the file layer, the presentation's notes; and the frame's pads and cAppMan's clocks), the
 * race's pads and tick (PcRaceSnapPut), and empties the ring (no frame before is a target). The frames after it
 * simulate the ticks from there as first runs (the session's catch-up). Round N4B: the sounds the abandoned frames
 * started are stopped (pc/net/sndseam PcSndSeamForget); a snapshot older than the seam's start log is not used.
 * @param raceTick receives the snapshot's race tick (the next tick simulated is the one after it)
 * @return 1 restored; 0 not now (the sound thread is busy: at a later frame); -1 no snapshot (or no ring): the race
 *         must be reloaded
 */
int PcRollbackSnapRestore(struct cGame* game, int* raceTick);
/** Round N4: forgets the snapshots of race tick @p raceTick on (a resynchronisation from one desynchronised again). */
void PcRollbackSnapDrop(int raceTick);

/** Round K12b (pc/net/snapjoin.cpp, docs/online/CTM3_TECH.md 5.6): the rollback set's ranges for a snapshot join. */
enum { kPcJoinMaxRanges = 16 };
typedef struct PcJoinSet {
    int nset;                       ///< the set's ranges; range 0 is the arena
    unsigned int lo[kPcJoinMaxRanges], hi[kPcJoinMaxRanges];
    unsigned int arenaLimit;        ///< the arena's end a join may write up to (the presentation pool's start)
    unsigned int keepHash;          ///< a hash of the kept-live ranges' list (both processes' should match)
    int nkeep;
} PcJoinSet;
/**
 * Round K12b: the set as the ring has it (a lean-point ring: the partner's), or, before this process's ring starts,
 * as @p game's state makes it (the joiner's). @return 0 no join possible here
 */
int PcRollbackJoinSet(struct cGame* game, PcJoinSet* out);

/**
 * Round K12c: the ranges a restore keeps live (the kept ranges, then the presentation's noted ranges), up to @p max
 * into @p out: a snapshot join's received bytes there are never written. @return their number, -1 more than @p max
 */
int PcRollbackJoinKept(unsigned int (*out)[2], int max);
/** The name of range @p i of PcRollbackJoinKept's (the audit's lines). */
const char* PcRollbackJoinKeptName(int i);

/** Round K12b: a snapshot picked for a join (its view lasts until the frame ends). */
typedef struct PcJoinSnap {
    int index;                      ///< the chain's entry (-1: none)
    int raceTick, aiTick, finishTick;
    unsigned int arenaPages;        ///< the set's arena pages (past them: zero)
    unsigned char pads[4096];       ///< its rebuilt pads (pc/net/race kPcRaceSnapBytes)
} PcJoinSnap;
/** Round K12b, the partner: the newest snapshot of race tick @p minRaceTick or later. @return 0 none */
int PcRollbackJoinPick(int minRaceTick, PcJoinSnap* out);
/**
 * Round K12b: arena page @p page as snapshot @p snap holds it (0 past the set's arena: zero), and its PlatPageHash
 * into @p rawHash.
 */
const char* PcRollbackJoinPage(const PcJoinSnap* snap, unsigned int page, unsigned int* rawHash);
/** Round K12b: set range @p range (1 ..) as snapshot @p snap holds it. */
const char* PcRollbackJoinRange(const PcJoinSnap* snap, int range);

/** Round K12b, the joiner: the blocks a snapshot join writes (each kPage bytes apart in data). */
typedef struct PcJoinApply {
    int n;
    const unsigned int* addr;
    const unsigned short* len;
    const char* data;
    int raceTick, aiTick, finishTick;
    const unsigned char* pads;      ///< kPcRaceSnapBytes
} PcJoinApply;
/**
 * Round K12b: puts a snapshot join's blocks into the set at a frame's entry, as PcRollbackSnapRestore puts a snapshot
 * back (the kept-live ranges, the noted presentation ranges, the frame's pads and the clocks stay this process's); the
 * ring ends (the next frame starts one). @return 1 done, 0 not now (the sound thread is busy), -1 not possible
 */
int PcRollbackJoinApply(struct cGame* game, const PcJoinApply* a);
/**
 * Round HS: the scene after an online heat's end, presentation only. PcRollbackPresentBegin keeps the state (the set)
 * once the ring has ended (1: kept, frames may run; 0: not possible: hold as before), PcRollbackPresenting is 1 until
 * PcRollbackPresentEnd puts it back (1: done; 0: not now, the sound thread is busy: ask again at a later frame).
 */
int PcRollbackPresentBegin(struct cGame* game);
int PcRollbackPresenting(void);
int PcRollbackPresentEnd(struct cGame* game);

/**
 * Round OF1 (pc/net/freeride.cpp): no rollback may cross the current tick. The ring ends at the next frame's entry and
 * starts again only once the free ride's sections have settled (PcNetFreeRideSettling): a section's data streams in
 * outside the simulation, so a restore before its commit could not be re-simulated. Inert without a ring. Round FR: an
 * online client's restarted ring keeps its first point as a snapshot (the restart dropped the others), so a desync
 * before the next hash-confirmed snapshot resynchronises in place.
 * @param why the log's reason
 */
void PcRollbackFence(const char* why);

#ifdef __cplusplus
}
#endif

#endif // PC_NET_ROLLBACK_H
