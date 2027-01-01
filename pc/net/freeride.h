/**
 * @file freeride.h
 * @brief Free Ride's world for 2-6 riders (round OF1; docs/online/MODES_ONLINE.md section 8): every rider's
 *        surroundings resident (the union of the riders' locations), the section commits staged on the tick, six
 *        spawns at the host's start point, the world's event triggers ignored, no collectibles or money, a session
 *        timer, finish zones on (a finish line offers a reset to the start: round FZ) or off and the host's end.
 *        Behind the descriptor's "freeride 1" (pc/net/race.cpp).
 */
#ifndef PC_NET_FREERIDE_H
#define PC_NET_FREERIDE_H

#ifdef __cplusplus
extern "C" {
#endif

struct cGame;

/** A descriptor's Free Ride settings (the text form's "freeride", "start", "session", "finish" and "end" lines). */
typedef struct PcFreeRideDesc {
    int on;         ///< 1: the multi-rider free ride (game mode 4, event 12); 0: everything below is ignored
    int start;      ///< the host's start point: a start point index of the descriptor's location (cPathSys type 1)
    int session;    ///< the session's length in seconds (0: no timer, the host ends it)
    int finish;     ///< 1: a finish zone offers that rider a reset to its start (round FZ); 0: they are ignored
    int end;        ///< the host's end at this race-start-relative AI tick (0: none; a test stand-in for the hub)
} PcFreeRideDesc;

/**
 * The descriptor parser's hook for the keys it does not know (pc/net/race.cpp).
 * @return 1 when @p key is one of Free Ride's and its value parsed, 0 when its value is bad, -1 when not ours
 */
int PcNetFreeRideParseKey(const char* key, const char* value, PcFreeRideDesc* fr);

/** Appends @p fr's lines (none when off) to @p buf at @p n, as PcRaceFormat's other lines. @return the new length */
int PcNetFreeRideFormat(const PcFreeRideDesc* fr, char* buf, int size, int n);

/** A descriptor race is about to load (PcRaceLoad): takes its Free Ride settings and sizes the section pool. */
void PcNetFreeRideLoad(const PcFreeRideDesc* fr, int location, int humans);

/** True while the loaded descriptor race is a multi-rider free ride. */
int PcNetFreeRideOn(void);

/**
 * tick_end (pc/hooks.cpp, every simulated tick, re-simulated ones too): the riders' locations, the section set's
 * decisions, the finish and the session's end.
 */
void PcNetFreeRideTickEnd(struct cGame* game);

/**
 * Round FZ (fork issue #80) tick_input (pc/hooks.cpp, every simulated tick, re-simulated ones too, after the race's
 * pads are set for the tick): a rider offered the finish-zone reset who presses the game's reset button (ResetPath)
 * asks for it; TickEnd takes it (the rider back at its start) once the start's sections are in the world.
 */
void PcNetFreeRideTickInput(struct cGame* game);

/** Round FZ: true while rider @p rider is offered the finish-zone reset (the HUD's prompt: pc/net/frprompt.cpp). */
int PcNetFreeRideResetOffered(int rider);

/**
 * race_hold (pc/net/race.cpp, cGame::update's entry: between two ticks): a pending section commit is made after tick
 * C = D + 32, before the next tick, on every machine. An online client begins tick C only once it is confirmed
 * (PcNetFreeRideLockFrom), so the commit never follows a tick a correction can still change.
 * @return 1 to skip the frame's simulation (drawn, not simulated); 0 today
 */
int PcNetFreeRideHold(struct cGame* game);

/**
 * Round OF2 (pc/net/netgame.cpp's client, each frame before it begins a tick): the race tick from which the client
 * begins only confirmed ticks (PcNetClient lockFrom): a pending commit's tick C until it has run (its frame then takes
 * every correction, so the commit after it is final), and the next tick while a commit's sections settle (no ring
 * point is taken then, so nothing predicted could be rolled back) and for 8 AI ticks after (the new ring's first
 * points). -1: none.
 */
int PcNetFreeRideLockFrom(void);

/** update_begin (pc/net/rollback.cpp, each frame's entry): a watchdog that logs why no tick ran for 600 frames. */
void PcNetFreeRideFrame(struct cGame* game);

/**
 * Round MR (pc/net/marathon.cpp): rider @p rider's current location (@p next 0: the world scripts' Section Activate)
 * or next one (@p next 1: Load), as the multi-rider world keeps them; -1 none, or outside a free ride or Marathon run.
 */
int PcNetFreeRideRiderLocation(int rider, int next);
enum {
    kPcFreeRideByRide = 0,      ///< the rider rode through the location's gate (Section Activate)
    kPcFreeRideByTransport = 1  ///< put there (beside its partner, a test's placing)
};
/**
 * Round ACLOG (pc/net/feats.cpp, the race server's log only; not simulation state): how rider @p rider came to its
 * current location into @p how. @return how often it has been put back at its start (Respawn)
 */
int PcNetFreeRideStarts(int rider, int* how);
/** Round CTMDROP1: rider @p rider takes rider @p mate's location, next one and sky (it is put beside it). @return 1 */
int PcNetFreeRideFollow(int rider, int mate);

/** The simulation state the rollback keeps (pc/net/rollback.cpp's set): one page. */
void PcNetFreeRideRollRange(unsigned int* lo, unsigned int* hi);

/**
 * True while a commit's sections are still loading or unloading: the rollback takes no point and restores none
 * (pc/net/rollback.cpp: a section's data streams in outside the simulation, so no rollback may cross a commit).
 */
int PcNetFreeRideSettling(void);

/**
 * Round K12b (pc/net/snapjoin.cpp): this process's section commits in the world, entries [@p from, @p from + @p max)
 * into @p aiTick and @p mask. @return the commits in all (-1: no world, or too many for a join)
 */
int PcNetFreeRideCommitList(int from, int* aiTick, unsigned long long* mask, int max);
/** Round K12b: the commits made (-1: no world); the AI tick the newest had settled by into @p settledAi (-1: not
 *  yet). */
int PcNetFreeRideCommitState(int* settledAi);
/** Round K12b, a snapshot joiner: commits the @p n masks in order (each once the last has settled), not its own. */
void PcNetFreeRideReplay(const unsigned long long* masks, int n);
/** Round K12b: the replay's commits still to make or settle (0: done), -1 when none runs. */
int PcNetFreeRideReplayLeft(void);
/** Round K12b: the replay ends (the state restored decides from here on). */
void PcNetFreeRideReplayEnd(void);

#ifdef __cplusplus
}
#endif

#endif /* PC_NET_FREERIDE_H */
