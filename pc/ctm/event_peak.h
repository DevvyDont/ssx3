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
 * match, dropin or career_commit lines. "career 2" (co-op) is refused (round K11b).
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
