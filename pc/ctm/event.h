// pc/ctm/event.h: online Conquer the Mountain, the solo event segment (round K3, 2026-12-21; docs/online/CTM3_TECH.md
// 5.2, 7.3, 8.1, 11). Host build only. Everything is behind the race descriptor's "career 1" without "freeride 1"
// (pc/net/race.cpp, pc/ctm/ctm.cpp): inert without it.
#ifndef PC_CTM_EVENT_H
#define PC_CTM_EVENT_H

#ifdef __cplusplus
extern "C" {
#endif

struct cGame;
struct PcRaceDesc;

enum {
    kPcCtmEventRuns = 8,            ///< the most heats an event segment runs, repeats included (the input log's heats)
};

/** How an event segment ended (its end commit names it; the "[ctm] event" line). */
enum PcCtmEventOutcome {
    kPcCtmEventRunning = 0,         ///< not over (a quit or a lost session ends it there)
    kPcCtmEventDone = 1,            ///< the handler's own end: the final heat placed (the medal decided)
    kPcCtmEventRunsOut = 2,         ///< kPcCtmEventRuns heats without the final placed: over as a quit
    kPcCtmEventLost = 3             ///< round K14: a Race's or Freestyle event's final lost (solo or the duo): the
                                    ///< event over with no medal, back to the mountain, as offline (its standings go
                                    ///< there)
};

/**
 * A career event's descriptor rules (pc/ctm/ctm.cpp PcCtmCheck, "career 1" without "freeride 1"): one human, path 0,
 * stats_max 0, an event K3 runs (a Race at a race course, 5 AI riders), none of the online formats' lines.
 * @return 1 when fine, 0 with @p err set
 */
int PcCtmEventCheck(const struct PcRaceDesc* d, char* err, int errSize);
/** The segment's start (PcCtmLoad, the records pinned) and its end (PcCtmSegmentEnd, before the end commit). */
void PcCtmEventBegin(const struct PcRaceDesc* d);
void PcCtmEventEnd(void);
/** 1 in a career event segment (its records pinned), else 0. */
int PcCtmEventOn(void);
/** Round CTMDROP1: 1 when the last career event ended before it was decided: no results to show. */
int PcCtmEventCut(void);
/** Round COCHAL (eventvote.cpp): 1 while a heat is ridden (past its gate, before its end). */
int PcCtmEventRiding(void);
/** 1 when a co-op event can restart from its first heat. */
int PcCtmEventRestartOk(void);
/** The server: the riders agreed that this part ends now (PcCtmEventVoteWhat: End Event, a peak run's restart), or 0. */
int PcCtmEventCutAsked(void);
/** 1 when the part ended by both riders' word (kept after its end): no "the event was stopped" line. */
int PcCtmEventAgreed(void);
/** The end commit's reason ("the event's end: gold in heat 3", "a quit in heat 2", ...): @p why when not an event. */
const char* PcCtmEventWhy(const char* why);

/**
 * The event's heats: the game's own (the retail path-0 handler: cGMRaceHandler's three heats, a heat not placed in
 * the top 3 run again), one session. The online match layer (pc/net/match.cpp) answers the session (pc/net/netgame.cpp)
 * from these while an event segment runs:
 *  - PcCtmEventHeats: kPcCtmEventRuns until the event is decided, then the heats run (so the last one is the last);
 *  - PcCtmEventHeat: the heat under way (a run: 1, 2, ...; a repeated heat counts again);
 *  - PcCtmEventTickEnd: a heat's end at the first finish-line tick (every machine, re-simulated too): its result, and
 *    whether the event is over (cGameModeMan::bIsEventDone, set by the handler at the final's top-3 finish);
 *  - PcCtmEventHold: after a heat with another to come: no tick past its end + 1 (a client: until confirmed), a short
 *    wait, then the next heat restarted as a match's (cGame::restart: the handler's next heat or the same again, the
 *    AI riders of its line-up loaded), its load and barrier as a heat restart's (pc/net/race.cpp).
 */
int PcCtmEventHeats(void);
int PcCtmEventHeat(void);
void PcCtmEventTickEnd(struct cGame* game);
int PcCtmEventHold(struct cGame* game);
unsigned long long PcCtmEventCardDueNs(void);
/**
 * Right after a next heat's cGame::restart (pc/net/race.cpp PcRaceCareerHeatRestart; the handler's next heat set):
 * every computer rider gets what the offline career's next heat gives its fresh computers (cGFNextHeatState purges
 * them; cAI::initComputerRiders makes new ones: cComputer::Init, setAttributeLevels, updateRiderDifficulty for the new
 * heat and the record's difficulty, the custom rules). cGame::restart keeps them, so the segment's heats 2 and 3 rode
 * against heat 1's computers (no shortcuts for the final's rival, heat 1's path and rider difficulty).
 */
void PcCtmEventHeatComputers(struct cGame* game);
int PcCtmEventHeatBase(void);
int PcCtmEventBetweenHeats(void);
int PcCtmEventLockFrom(void);
int PcCtmEventNextHeat(void);
/**
 * The race's end (pc/net/race.cpp race_hold): 1 once the event's last heat ended (decided, or out of heats) and its
 * E + 1 ran (an online client: confirmed); the flow stays at the finish line (the career's results overlays), so the
 * race layer ends there.
 */
int PcCtmEventOver(void);
/** Round K13: a co-op event's newest finished heat and the event's end (pc/ctm/coophud.cpp's results for two). */
struct PcCtmCoopResult {
    int run;                        ///< its segment heat (1, 2, ...)
    int heat;                       ///< the game's heat (3: the final)
    int next;                       ///< the game's next heat (the same: the heat again)
    int over;                       ///< the heat under way is this one, over (between heats, or the event's end)
    int last;                       ///< it ended the event (decided, or out of heats)
    int endTick;                    ///< its end E (race tick)
    int place[2];                   ///< each human's place (1-6): rider 0 (the host's career), rider 1 (the partner's)
    int duo;                        ///< the humans' duo's place among the three (1-3)
    int points[3];                  ///< each duo's place points: the humans', AI duo A, AI duo B
    int duoMedal;                   ///< the final's duo medal as a rank (0 gold, 1 silver, 2 bronze, 3 none; -1)
    int medal[2];                   ///< each career's medal at the event's end (mLastEventMedal: 0 platinum .. 3
                                    ///< bronze; -1 none)
    unsigned int cash[2];           ///< each career's cash for it
    int kind;                       ///< round K11b: the event's kind (kPcCtmCoopResult*): what points[] holds
    int own[2];                     ///< round K15: each human's own time (ticks) or points in that heat (-1: none)
};
/** Round K11b: PcCtmCoopResult::kind. Race: points[] each duo's place points; Freestyle: points[0] the duo's score
 *  (both riders' own added); rival: points[0] / [1] the duo's and the pair's place points (rival time) or scores
 *  (rival points), duo 1 won, 2 not; duel: duo the winner (1 the host, 2 the partner, 0 a tie), no duo medal; run:
 *  one run a segment (its end only). */
enum { kPcCtmCoopResultRace = 0, kPcCtmCoopResultFreestyle, kPcCtmCoopResultRival, kPcCtmCoopResultDuel,
       kPcCtmCoopResultRun };
/** Round K13: fills @p out (presentation only). @return 0 outside a co-op event or before its first heat's end */
int PcCtmEventCoopResult(struct PcCtmCoopResult* out);
/** Round K16 (after an event's end): whether it gave a rider of this machine's career segment a medal. */
int PcCtmEventGaveMedal(void);
/** Round K16: rider @p i's place in the game's tables, from 1; 0: none set (a career's peak run without a medal). */
int PcCtmEventPlace(int i);
/** The event page of the rollback set (its heats' results, the outcome); empty when off. */
void PcCtmEventRollRange(unsigned int* lo, unsigned int* hi);
/** The event page's words for the state hash (PcCtmSimHash). */
unsigned int PcCtmEventHash(unsigned int h);

/**
 * Round K11b: a co-op event's difficulty step for profile @p profile's record of its rider's character, as
 * cBENewPlayerInterface::recordDifficultyWin / recordDifficultyLoss step profile 0's (S16): @p which 1 the Race
 * difficulty, 0 the Freestyle one; @p up 1 a win, 0 a loss.
 */
void PcCtmEventCoopDifficulty(int profile, int which, int up);
/** Round DUOUI: the rival pair of location @p location's peak (their characters). */
void PcCtmEventRivalPair(int location, int* a, int* b);
/** Round K11b: 1 while a co-op career event runs whose humans are ghosts of each other (a Freestyle event, a peak run:
 *  CTM3_DESIGN.md 3, 8; pc/net/format.cpp's net_contact_off), else 0. */
int PcCtmEventGhosts(void);

/**
 * SSX3_CTM_EVENT_LOG=1 (a test's log, the career path offline too, the comparison's other side): at each heat's end
 * of a career event (path 0, a heat handler; the first finish-line tick) one line: the heat, the next, the event's
 * end, each rider's character, place and time, and the ridden record's medal, money and difficulty; and each change
 * of the game flow with its pad frame (a pad script's frame numbers). Never re-simulated. SSX3_CTM_TEST_MAXSTATS=1
 * (a test): the human's attributes at the character's maximum from each heat's start (event.cpp TestMaxStats);
 * SSX3_CTM_TEST_DUMP=FILE (a test, offline only): profile 0's records at the career event's start (TestDump). Also
 * each heat's computer riders' difficulty as its ride starts (the offline career's side of the comparison).
 */
void PcCtmEventDiag(struct cGame* game);

#ifdef __cplusplus
}
#endif

#endif /* PC_CTM_EVENT_H */
