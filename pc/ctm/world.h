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
    kPcCtmBoundaryQuit = 4          ///< the player's Quit
};

/** A career command's kind (CTM3_TECH.md 8.1: every decision is simulation input; protocol 15's kNetMsgCareer). */
enum PcCtmCmdKind {
    kPcCtmCmdNone = 0,
    kPcCtmCmdPause = 1,             ///< the solo pause: the world freezes from the stamped tick (client -> server)
    kPcCtmCmdResume = 2,            ///< the pause's end (client -> server)
    kPcCtmCmdPrompt = 3,            ///< a pausing prompt's answer: arg = the overlay's choice (item misc data) | msg << 8
    kPcCtmCmdQuit = 4,              ///< the pause menu's Quit: a boundary (the segment commits and ends)
    kPcCtmCmdHeld = 5,              ///< client -> server, every 100 ms while its world holds: alive (no sequence; a
                                    ///< held client sends no inputs, and a silent one is absent after 500 ms)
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
/** The free ride's tick end: 1 (with @p why filled) when a boundary request ends the segment at this tick. */
int PcCtmBoundaryDue(char* why, int size);

/** freeroam_section's Activate for rider @p rider (in a script): its new location, applied at the tick's end. */
void PcCtmWorldActivate(int rider, int location);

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
/** The pause menu's Quit in a career world segment: a boundary (the segment commits and ends). @return 1 handled */
int PcCtmLocalQuit(void);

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
