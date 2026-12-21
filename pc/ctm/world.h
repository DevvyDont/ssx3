// pc/ctm/world.h: online Conquer the Mountain, the solo world segment (round K2, 2026-12-20; docs/online/CTM3_TECH.md
// 5.2, 5.4, 8.2, 11). Host build only. Everything is behind the race descriptor's "career 1" with "freeride 1"
// (pc/net/race.cpp, pc/ctm/ctm.cpp): inert without it.
#ifndef PC_CTM_WORLD_H
#define PC_CTM_WORLD_H

#ifdef __cplusplus
extern "C" {
#endif

struct cGame;
struct cCollectPool;

/** A boundary request's kind (CTM3_TECH.md 5.2: a world segment ends where the offline career shows a load). */
enum PcCtmBoundaryKind {
    kPcCtmBoundaryNone = 0,
    kPcCtmBoundaryEvent = 1,        ///< an event gate (SetGameMode): the next segment is that event's (round K3 / K4)
    kPcCtmBoundaryStation = 2,      ///< a station's menu (the world scripts' UserSelect): Transport / the lodge (K4, K6)
    kPcCtmBoundaryPause = 3,        ///< the solo pause held past its limit (the user's answer 17 in CTM3: 10 minutes)
    kPcCtmBoundaryQuit = 4,         ///< the player's Quit
    kPcCtmBoundaryTransport = 5,    ///< round K4: the pause menu's Transport (a command; arg: PcCtmTransportArg)
    kPcCtmBoundaryDrop = 6,         ///< round K4: the solo rider's client silent past the drop's grace (the server)
    kPcCtmBoundaryHub = 7           ///< round K4: the hub's end (SSX3_CTL's "end": its stop, a maintenance)
};

/** Round K4: a world segment's descriptor "start -2": a course's bottom (its last Session point), after its event. */
enum { kPcCtmStartBottom = -2 };

/**
 * Round K4: a Transport's argument: the target location (0-21) and its start point + 1 (0: the game's start). Round
 * K5: start kPcCtmStartEvent is the pause menu's Transport to an event (the hub starts a Race course's event segment
 * at once, as its gate would: a world spawned there starts past the gate; another event's place is the world there,
 * from the game's start). The argument stays 16 bits (kNetMsgCareer's).
 */
enum { kPcCtmStartEvent = 254 };
static inline int PcCtmTransportArg(int location, int start)
{
    return location | (start + 1) << 8;
}
/** Round K5: a Transport argument's start point (-1: the game's). */
static inline int PcCtmTransportStart(int arg)
{
    return ((arg >> 8) & 0xFF) - 1;
}

/** A career command's kind (CTM3_TECH.md 8.1: every decision is simulation input; protocol 15's kNetMsgCareer). */
enum PcCtmCmdKind {
    kPcCtmCmdNone = 0,
    kPcCtmCmdPause = 1,             ///< the solo pause: the world freezes from the stamped tick (client -> server)
    kPcCtmCmdResume = 2,            ///< the pause's end (client -> server)
    kPcCtmCmdPrompt = 3,            ///< a pausing prompt's answer: arg = the overlay's choice (item misc data) | msg << 8
    kPcCtmCmdQuit = 4,              ///< the pause menu's Quit: a boundary (the segment commits and ends)
    kPcCtmCmdHeld = 5,              ///< client -> server, every 100 ms while its world holds: alive (no sequence; a
                                    ///< held client sends no inputs, and a silent one is absent after 500 ms)
    kPcCtmCmdTransport = 6,         ///< round K4: the pause menu's Transport: arg = PcCtmTransportArg (a boundary)
    kPcCtmCmdMission = 7,           ///< round K10: a co-op Big Challenge offer's answer (client -> server): arg = yes
                                    ///< | the offer's serial << 1 (pc/ctm/coopmission.cpp)
    kPcCtmCmdMissionAt = 0x85,      ///< round K10: server -> clients: an offer's answer to apply at race tick T: arg =
                                    ///< the slot | yes << 1 | the serial << 2 (seq: the server's own)
    kPcCtmCmdTransported = 0x84,    ///< round K4: server -> client: a Transport's answer (arg 1 taken: the segment
                                    ///< ends at this tick's end, the server's goodbye follows; 0 refused)
    kPcCtmCmdFrozen = 0x81,         ///< server -> client: frozen after tick T (the pause's echo)
    kPcCtmCmdResumed = 0x82,        ///< server -> client: resumed (the next tick is T + 1)
    kPcCtmCmdApplied = 0x83         ///< server -> client: a prompt's answer, applied at its frozen tick T
};

/** 1 in a career world segment: "career 1" with "freeride 1", its records pinned (PcCtmOn). */
int PcCtmWorldOn(void);

/**
 * The world scripts' requests that leave the world (pc/net/freeride.cpp's freeroam_section, freeroam_game_mode; in a
 * simulated tick, re-simulated ones too): the first one of the segment is kept (simulation state) and the segment ends
 * at that tick's end (PcCtmBoundaryDue): the authority's end commit names it, and the "[ctm] boundary" line is the
 * hub's next step (round K4).
 * @param kind      PcCtmBoundaryKind
 * @param arg       the event gate's mode, or the UserSelect command
 * @param location  the rider's location
 */
void PcCtmBoundary(int kind, int arg, int location);
/**
 * Round K11 (CTM.md 2.6 model A: together only): rider @p rider's event gate (SetGameMode @p mode) at location
 * @p location in a co-op world opens the gate's ask (simulation state): the partner's card, Join (Cross) or Not now
 * (Triangle), 10 s; Join is the gate's boundary for both, Not now or no answer cancels the start for both.
 * @return 1 handled (co-op: asked, or ignored while an ask or a boundary is open), 0 solo (the boundary at once)
 */
int PcCtmGateAsk(int mode, int location, int rider);
struct cOVStateHUD1P;
/** Round K11: the gate's ask on the view rider's HUD (the partner's card; the gate rider's wait), presentation. */
void PcCtmGateHudRender(struct cOVStateHUD1P* h);
/** The free ride's tick end: 1 (with @p why filled) when a boundary request ends the segment at this tick. */
int PcCtmBoundaryDue(char* why, int size);

/**
 * freeroam_section's Activate for rider @p rider (in a script): its new location, applied at the tick's end. Round
 * K9: rider 1 too in a co-op world (its own record's location: PcCtmWorldRiderLocation).
 */
void PcCtmWorldActivate(int rider, int location);
/** Round K9: rider @p rider's (0, or 1 in a co-op world) location as its career follows it; -1 when none. */
int PcCtmWorldRiderLocation(int rider);
/**
 * Round K9: location @p location's collectibles' pool as its start builds it (the recorded instances of its sections
 * in world section order; at most 64) into @p ids (64). @return the count (0 outside a career world)
 */
int PcCtmWorldPoolOf(int location, unsigned int* ids);

/**
 * The collectibles' pools (S3, S4, S17, S19). Before a section's global scripts (RunSectionScripts, sections in world
 * section order in a career segment): @p pool is the game's one pool, prefilled with the section's location's earlier
 * instances, and the race's location is that location's while they run, so the game's own collectInst finds each
 * instance's bit there. -1 after the last section: the race's location back, the pool the rider's location's.
 */
void PcCtmCollectSection(int worldSection, struct cCollectPool* pool);
/** freeroam_collect_inst: a career segment records instance @p inst (its section); @return 1 when recorded. */
int PcCtmCollectInst(unsigned int inst);

/** The race layer's race_hold: 1 while the solo pause holds the world (drawn, not simulated). */
int PcCtmHold(struct cGame* game);
/** pause_live (a client's pause menu open): nonzero while the solo pause holds the world here (the menu still runs). */
int PcCtmPauseHolds(void);
/**
 * pause_live (a pausing prompt open: the Big Challenge's offer or failed card): nonzero in a career world segment, so
 * the world stops under it on every machine at its tick, as offline (online the race otherwise runs on under a pause
 * overlay); its answer comes as a command.
 */
int PcCtmPromptHolds(void);
/**
 * The server's frame entry (pc/net/netgame.cpp, before the coming tick's frame closes): the clients' commands, the
 * solo pause's freeze. @return nonzero while the world holds (no frame closes: a frozen client sends no inputs)
 */
int PcCtmServerFrame(void);
/**
 * pc/net/rollback.cpp's sync test: nonzero when a rollback to race tick @p fromTick would re-simulate across a prompt's
 * answer (applied between ticks, outside the inputs): such a rollback is not done. Online none happens: a client
 * applies an answer at a tick its inputs confirm, and no rollback reaches back past those.
 */
int PcCtmRollbackCrossesAnswer(int fromTick);
/**
 * SSX3_CTM_POOL_LOG=1 (a test's log, any career path, offline included): @p what 0: collectible @p a registered in the
 * game's pool (its bit: the pool's count, the race's location); 1: money of kind @p a, @p b dollars, at the location.
 */
void PcCtmDiag(int what, unsigned int a, int b);
/** Each game frame (race_hold, before PcCtmHold; never re-simulated): the commands' traffic and the prompts. */
void PcCtmFrame(struct cGame* game);
/** The pause menu opened (pause_open) or closed (Return) on this machine in a career world segment. */
void PcCtmLocalPause(int open);
/** The pause menu's Quit in a career segment (round K4: an event's too): a boundary (the segment commits and ends). */
int PcCtmLocalQuit(void);
/**
 * Round K4: the pause menu's Transport in a career world segment (the menu itself: round K5): a command, a boundary
 * where the server takes it (offline at once). The server refuses a target the ridden record cannot go to (a locked
 * peak, no such location): nothing happens. @param location 0-21 @param start a start point of it, -1 the game's
 * @return 1 sent (or applied), 0 not a world segment or a bad target
 */
int PcCtmLocalTransport(int location, int start);
/**
 * Round K4, the solo drop (CTM3_TECH.md 5.6; the server's frame entry, before PcCtmServerFrame's world part, in any
 * career segment): the human's client absent (silent past kNetAbsentMs, or its goodbye) holds the world (no tick
 * closes; no bot rides a career: session.cpp's holdAbsent); back within the grace (SSX3_CTM_DROP_MS, default 5 s) it
 * rides on; past it the segment commits at its last tick and ends (the boundary "drop"), and the server exits. The
 * server's bot riding the slot for another reason (a rejoin's catch-up) ends it at once. SSX3_CTM_DROP_BOT=1 (tests):
 * the bot rides on, as before round K4. Also an event segment's career commands (its Quit) and the hub's end.
 * @return nonzero while the world holds (no frame closes)
 */
int PcCtmDropHold(void);
/** Round K4: the server's race_hold (PcCtmHold) while an absent human holds the world: 1, drawn, not simulated. */
int PcCtmDropHolds(void);
/** Round K4: a world segment's drop or the hub's end at this moment (PcCtmDropHold): the boundary, the end commit. */
void PcCtmWorldEndNow(int kind);
/** Round K4: a world segment's boundary request is pending (its tick's end ends the segment). */
int PcCtmWorldBoundaryPending(void);

/** The world page of the rollback set (the pools, the location, a boundary request); empty when off. */
void PcCtmWorldRollRange(unsigned int* lo, unsigned int* hi);
/** The world page's words for the state hash (PcCtmSimHash). */
unsigned int PcCtmWorldHash(unsigned int h);
/** The segment's start (PcCtmLoad) and end (PcCtmSegmentEnd). */
void PcCtmWorldBegin(int on, int humans, int location);
/** PcCtmTickEnd: a location change applied at the tick's end (the game's own location start, as offline). */
void PcCtmWorldTickEnd(struct cGame* game);

#ifdef __cplusplus
}
#endif

#endif /* PC_CTM_WORLD_H */
