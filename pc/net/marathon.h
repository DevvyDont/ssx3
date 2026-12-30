/**
 * @file marathon.h
 * @brief The Marathon runs online (round MR, fork issue #24; docs/online/MODES_ONLINE.md section 18): the career's
 *        peak runs (Peak 1, Peak 2, All Peak) from a descriptor, for 1-6 humans and no AI. A descriptor on game path
 *        0 with a peak event (6-8: the time challenges, cGMTimeHandler; 9-11: the points challenges, cGMPointHandler)
 *        at the peak's backcountry is a Marathon run. Its world is Free Ride's (pc/net/freeride.cpp: every rider's
 *        locations resident, the section commits staged on the tick); here: the event's handler set up as the 2003
 *        game's own restart of a peak event does, each rider on the path file of its own location (the game keeps one
 *        path system: each location's file replaced it for its one rider), each rider's finish line by its own
 *        location (the game's rule read the one rider's), and the riders ranked by time or points instead of graded
 *        against the peak's goal. Nothing here acts in any other race, nor offline without a descriptor.
 */
#ifndef PC_NET_MARATHON_H
#define PC_NET_MARATHON_H

#ifdef __cplusplus
extern "C" {
#endif

struct cGame;
struct cRider;
struct PcRaceDesc;

/**
 * A descriptor's Marathon run (pc/net/race.cpp PcRaceLoad, before the free ride's load, which raises the section pool
 * for it): its event, location and humans; off for any other descriptor.
 */
void PcNetMarathonLoad(const struct PcRaceDesc* d);

/** The kind of run descriptor @p d is: 0 none (no peak event on path 0), 1 a time run (6-8), 2 a points run (9-11). */
int PcNetMarathonKind(const struct PcRaceDesc* d);

/**
 * Round MR2: the run's name as the 2003 game names its peak runs ("Peak 1", "Peak 2", "All Peak": its "Peak 1 Race" ..
 * "All Peak Jam") for event @p event (6-11), "" for any other.
 */
const char* PcNetMarathonName(int event);

/**
 * Round MR2: the run and its mode, "Peak 2 Race", "All Peak Jam" (the game's own names) or "Peak 1 Showoff", into
 * @p buf for event @p event and descriptor format @p format (PcRaceFormat).
 * @return 1 for a peak event, else 0 (@p buf untouched)
 */
int PcNetMarathonTitle(int event, int format, char* buf, int size);

/**
 * Round MP: the location whose path system rider @p rider rides (the location the finish rule reads: a finished
 * rider's is its finish course), or -1 (no Marathon run).
 */
int PcNetMarathonRiderLocation(int rider);

/** 1 while a Marathon run's descriptor race is loaded or running. */
int PcNetMarathonOn(void);

/** 1 when the loaded descriptor is a Marathon run (whatever the race's phase: Free Ride's load reads it). */
int PcNetMarathonLoaded(void);

/**
 * The descriptor's checks (pc/net/race.cpp PcRaceParse): a peak event on path 0 must be a Marathon run: the event's
 * own mode and peak (6 / 9 at Happiness, 7 / 10 at Ruthless, 8 / 11 at The Throne), no AI, no mission riders, no free
 * ride, no heats.
 * @return 1 when @p d is no peak event or a valid Marathon run; 0 with @p err set otherwise
 */
int PcNetMarathonCheck(const struct PcRaceDesc* d, char* err, int errSize);

/**
 * The descriptor's submit (pc/net/race.cpp Submit, after the back end holds the race): the event's handler set up as
 * the 2003 game's own restart of a peak event does (cOVTemplateDialog: the next location, initGameMode); the game's
 * load expects it for events 6-11 (cGFTrackStartState's preload sets up every other event itself).
 */
void PcNetMarathonSubmit(const struct PcRaceDesc* d);

/** Hook ai_rider's part (pc/net/race.cpp): rider @p rider's own path system in gPaths for its update (null: the end) */
void PcNetMarathonRider(struct cRider* rider);

/**
 * Hook freeroam_finish's part (pc/net/freeride.cpp): a Marathon rider's finish line counts by the game's own rule read
 * with that rider's location (the location whose path file it rides).
 */
void PcNetMarathonFinish(struct cRider* rider, int type, int* finish);

/** Hook freeroam_spawn's part: 1 while a rider is re-attached to its location's paths (no start row) */
int PcNetMarathonReattaching(void);

/**
 * Round K14: a career world's Session point for @p rider (pc/ctm/world.cpp's kPcCtmCmdSessionAt): the rider put at
 * session point @p id (startpoint type 2) of the location whose path system it rides, as the offline
 * cGFSessionTeleportState puts Players[0] (putAtStartpoint, cleanupAfterPutAt), that rider only. Point 0 is a station's
 * start (round LODGE1: a rider back from its lodge).
 * @return 1 put, 0 not (no career world, or no such point in its location's paths)
 */
int PcNetPathsSession(struct cRider* rider, int id);
/**
 * Round CTMDROP1: a career world's @p rider put on the ground at @p pos (x, y, z), facing @p dir (x, y) and sent off as
 * from a Session point, on the path system rider @p mate rides. @return 1 put, 0 not (no career world)
 */
int PcNetPathsBeside(struct cRider* rider, int mate, const float* pos, const float* dir);

/**
 * Round LODGE2: the locations' path systems with a co-op rider's own snapshot (pc/net/snapjoin.cpp). They are host
 * tables of pointers into the arena, where a later load of the world puts a section commit's path file elsewhere: kept
 * with the snapshot, put back with it (Back). Kept: 1 when this load has the same locations' systems.
 */
void PcNetPathsKeep(void);
int PcNetPathsKept(void);
void PcNetPathsBack(void);

/**
 * The input bot's target (pc/net/netglue.cpp PcNetGlueBot; round MR2): past a finish line that is not the run's, or
 * while the bot is @p stuck, a point ahead on the track paths of the rider's location (past a line: the run-out to
 * the next station), where the game's AI-path look-ahead stays in the finish area.
 * @return 1 with @p out (x, y) set, 0 for the game's look-ahead (no Marathon run, or the rider has distance left)
 */
int PcNetMarathonBotTarget(const struct cRider* rider, int stuck, float* out);

/** Round MH: freeroam_hud's part (pc/net/freeride.cpp): a Marathon run's HUD shows the progress bar (@p flags). */
void PcNetMarathonHud(int* flags);

/**
 * Round MH (fork issue #33): freeroam_hud_clock's part (pc/net/freeride.cpp): a Marathon Race's HUD clock is the race's
 * stopwatch (@p ticks: the time since the start; @p warn 0), not the career's countdown.
 */
void PcNetMarathonHudClock(int* ticks, int* warn);

/** Hook net_event_finish's part (pc/net/format.cpp): every rider ranked by time or points once the run is over. */
void PcNetMarathonEventFinish(int rider);

/** The run's simulation state: one page in the rollback set (each rider's path system). */
void PcNetMarathonRollRange(unsigned int* lo, unsigned int* hi);

/**
 * A test switch (SSX3_MARATHON_BOTS=1; pc/net/race.cpp PcRaceTickInput, before the pads are read): offline, every human
 * slot but the local one rides the input bot (pc/net/netglue.cpp PcNetGlueBot, as the server's absent humans do), its
 * sample kept as the slot's input for tick @p tick (a re-simulation replays it).
 */
void PcNetMarathonTestBots(struct cGame* game, int tick);

/** The race's end line (the standings' log): each rider's time or points, place, finish. */
void PcNetMarathonLogResults(const struct cGame* game, int race);

#ifdef __cplusplus
}
#endif

#endif
