// pc/ctm/event_peak.h: online Conquer the Mountain, the solo rival events and peak runs (round K3e, 2026-12-21;
// docs/online/CTM3_DESIGN.md 1.1-1.3, 4, 8; CTM3_TECH.md 11). Host build only. Everything is behind the race
// descriptor's "career 1" without "freeride 1" (an event segment, pc/ctm/event.cpp) with a backcountry event (4-11):
// inert without it.
#ifndef PC_CTM_EVENT_PEAK_H
#define PC_CTM_EVENT_PEAK_H

#ifdef __cplusplus
extern "C" {
#endif

struct PcRaceDesc;

/** The kind of career event a descriptor's game event is (CTM3_DESIGN.md 1.1's events 4-11). */
enum PcCtmPeakKind {
    kPcCtmPeakNone = 0,             ///< not a backcountry event: a Race or a Freestyle event (event.cpp's own)
    kPcCtmPeakRival = 1,            ///< events 4 (rival time) and 5 (rival points): the human and one AI rival
    kPcCtmPeakRun = 2               ///< events 6-8 (the peak time runs) and 9-11 (the points runs): the human alone
};

/** @return the PcCtmPeakKind of game event @p event (any path) */
int PcCtmPeakKindOf(int event);

/** 1 when descriptor @p d is a backcountry event (4-11: PcCtmEventCheck's dispatch, as round K3d's), else 0. */
int PcCtmPeakEvent(const struct PcRaceDesc* d);
/**
 * An event segment's descriptor rules for the backcountry events (pc/ctm/event.cpp PcCtmEventCheck's dispatch). A
 * rival event: path 0, its mode (5 rival time, 6 rival points), a backcountry (14-16), one human and one AI (the
 * rival: the handler's own getRival), 2 riders. A peak run: path 0, its mode (5 time, 6 points) at its peak's
 * backcountry (Peak 1 at 14, Peak 2 at 15, All Peaks at 16), one human, no AI. Neither takes stats_max, a format,
 * match, dropin or career_commit lines. Round K11b: "career 2" (co-op) with two humans: a rival event with the rival
 * pair in slots 2-3 (a stand-in for a human of the pair; both humans the pair: the duel, no AI), a peak run alone.
 * @return -1 when @p d is no backcountry event (the caller's rules), 1 when fine, 0 with @p err set
 */
int PcCtmPeakCheck(const struct PcRaceDesc* d, char* err, int errSize);

/** The event segment's start (PcCtmEventBegin, the records pinned): 1 when it is a backcountry event (logged). */
int PcCtmPeakBegin(const struct PcRaceDesc* d);
/** Its end (PcCtmEventEnd). */
void PcCtmPeakEnd(void);
/** The running segment's PcCtmPeakKind (kPcCtmPeakNone outside one). */
int PcCtmPeakOn(void);

/**
 * Whether the ridden record (profile 0's character @p character, pinned) may start backcountry event @p event at
 * @p location: the map's own rule (cUITemplate_MAP::isMapEventLocked: cBENewPlayerInterface::isRivalEventLocked for
 * 4 and 5, isEventLocked for 6-11) and the location's peak unlocked.
 * @return 1 when it may, 0 with @p why set
 */
int PcCtmPeakUnlocked(int event, int location, int character, char* why, int size);
/** Round K11b: PcCtmPeakUnlocked for rider @p rider's record (0 the host's, profile 0; 1 the co-op partner's). */
int PcCtmPeakUnlockedFor(int rider, int event, int location, int character, char* why, int size);
/**
 * Round K11b: the co-op rival events and peak runs (CTM3_DESIGN.md 4, 8). Each returns 0 outside a co-op backcountry
 * event's heat.
 *  - PcCtmPeakCoopFinish (career_coop_event_finish's dispatch): rider @p idx's result kept as its handler keeps it
 *    (a time, or a score; a did-not-finish's); once both humans are across, the heat decided: a rival event's 2v2 by
 *    place points 3/2/1/0 (a tie by who crossed first) or the added scores, the duel by the better result; a peak
 *    run by both riders inside the goal, the slower time's (the lower score's) tier. @return 1 handled
 *  - PcCtmPeakCoopRank (career_coop_ranking's, at the lock): human @p k's medal rank (*@p rank: 0 first / gold, 1
 *    silver, 2 bronze, 3 none, the game's processRiderRanking reads it), the score its platinum check takes (the
 *    faster human's time; the duo's score halved: at twice the target; the duel: its own), and *@p medal a medal the
 *    game's rival rule cannot give (the duel's silver for the loser), else -1.
 *  - PcCtmPeakCoopHeat (the event page's heat record at E): *@p duo 1 the duo's win, 2 not (the duel: the winner's
 *    rider + 1, 0 none), *@p pts0 / *@p pts1 the duo's and the pair's place points or scores (a run: the graded
 *    value and the tier).
 *  - PcCtmPeakGhosts: 1 in a co-op peak run (no contact between the riders: CTM3_DESIGN.md 8).
 */
int PcCtmPeakCoopFinish(int idx);
int PcCtmPeakCoopRank(int k, int* rank, int* score, int* medal);
int PcCtmPeakCoopHeat(int* duo, int* pts0, int* pts1);
int PcCtmPeakGhosts(void);
/** Round K11b: a co-op rival event's or run's PcCtmCoopResult::kind (event.h: rival, duel, run); 0 otherwise. */
int PcCtmPeakCoopKind(void);
/** Round K11b: a co-op rival event's or run's racing riders (the humans and the handler's AI: a duel's and a run's
 *  race also loads the game's two podium actors after them, cAI::initAIActors); 0 otherwise. */
int PcCtmPeakCoopRiders(void);
/** Round K11b: the duel's loser's silver for record @p k (rider @p rider): processRiderRanking's medal path (its
 *  messages out, cBERewardInterface::calculateUserTrackMedalRewards with kMEDAL_SILVER), which the game's rival rule
 *  (first place gold, else none) cannot reach. The caller is inside the record's award targets. */
void PcCtmPeakCoopSilver(int k, int rider);
/**
 * The most heats an event segment runs (pc/ctm/event.cpp): 1 for a peak run (a run that misses its goal ends the
 * segment: the game's restart does not survive the Marathon's world, so the hub starts the run again as a new
 * segment, from its top as the offline Retry reloads it), else @p heats (a Race's, a rival event's).
 */
int PcCtmPeakHeatsMax(int heats);
/**
 * Each tick of an event segment (pc/ctm/event.cpp PcCtmEventTickEnd; simulation): a peak run's rider entering a
 * location sets the record's visited flag and (a station) its last hub, as the offline location start does on the
 * way down (pc/ctm/world.cpp's ApplyLocation for a world). Idempotent: derived from the Marathon's rider location.
 */
void PcCtmPeakTickEnd(struct cGame* game);
/**
 * Round COSCREEN: a co-op peak run's end: the riders (bits 0, 1) outside its goal *@p goal (race ticks with *@p time,
 * else points), *@p dnf those who did not finish. @return 0: both inside it, or no such run
 */
int PcCtmPeakRunMissed(unsigned int* goal, int* time, int* dnf);
/**
 * The end text of a rival event's or peak run's segment (pc/ctm/event.cpp PcCtmEventEnd's "event over" line) into
 * @p buf: @p outcome 1 decided (@p medal its name), 2 out of heats, 0 a quit; @p place and @p score the last heat's
 * (the score a time in ticks or points), @p run the segment's heat. @return 1 when written (one of these events)
 */
int PcCtmPeakWhy(char* buf, int size, int outcome, const char* medal, int place, int score, int run);
/**
 * Each tick (pc/ctm/event.cpp PcCtmEventDiag; offline careers too): the backcountry events' tests: SSX3_CTM_TEST_LOAD,
 * SSX3_CTM_TEST_MAXSTATS, SSX3_CTM_TEST_DUMP and SSX3_CTM_EVENT_LOG (event_peak.cpp). Nothing without them.
 */
void PcCtmPeakDiag(struct cGame* game);

#ifdef __cplusplus
}
#endif

#endif /* PC_CTM_EVENT_PEAK_H */
