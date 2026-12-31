// pc/ctm/coophud.h: online Conquer the Mountain, the co-op presentation (round K13, 2026-12-21; docs/online/
// CTM3_TECH.md 11, CTM3_DESIGN.md 6, 9): the partner's notices and marker, the co-op cards, the results for two.
// Host build only; presentation only (it reads the simulation, never writes it); inert outside a co-op career segment.
#ifndef PC_CTM_COOPHUD_H
#define PC_CTM_COOPHUD_H
#ifdef __cplusplus
extern "C" {
#endif

struct PcRaceDesc;
struct cUIState;

/** A notice's kind (the queue keeps one notice per kind and key). */
enum PcCtmNoticeKind {
    kPcCtmNoticeCollect = 1,        ///< the partner took a collectible (round K9's shared credit)
    kPcCtmNoticeMission = 2,        ///< a Big Challenge notice (round K10: the partner's pass, the rider-along, ended)
    kPcCtmNoticePark = 3,           ///< the partner dropped or went into the lodge (round K12's park)
    kPcCtmNoticeSegment = 4,        ///< at a segment's start: the partner joined, left, is back, won a medal
    kPcCtmNoticeVote = 5            ///< a Transport proposal's outcome on the proposer's screen
};

/**
 * Formats a notice's text when it is about to show (@p a, @p b, @p c: its arguments). @return 0 when it no longer
 * holds (a rollback undid it): the notice is dropped
 */
typedef int (*PcCtmNoticeText)(char* out, int size, int a, int b, int c);

/**
 * A notice on this machine's HUD from race tick @p tick on (shown once that tick is confirmed online), @p text as is;
 * a second notice of the same @p kind and @p key is the same one (a re-simulated tick posts it again).
 */
void PcCtmNotice(int kind, int key, int tick, const char* text);

/** As PcCtmNotice, the text made by @p fmt (a, b, c) when it shows; it may drop the notice. */
void PcCtmNoticeFmt(int kind, int key, int tick, PcCtmNoticeText fmt, int a, int b, int c);

/** The partner's display name for rider @p rider (its slot's player name, "Player N" without one). */
void PcCtmPartnerName(int rider, char* out, int size);

/**
 * Round K13: the partner's marker (pc/net/spectate.cpp's nametags pass, once a frame, in the world's tag): the rider
 * the marker follows (-1: none: not a co-op world, or no partner); @p away its park (kPcCtmPark*).
 */
int PcCtmPartnerMarkRider(int* away);

/**
 * Round K13: the last co-op event's end as this machine saw it (K11's numbers: pc/ctm/event.cpp
 * PcCtmEventCoopResult, kept from its confirmed end until the next segment's load), for pc/hub/hubreturn.cpp's results
 * screen: the duo's medal ("Gold", "" for none) into @p duo, each rider's place, medal ("" none) and cash.
 * @return 1 when there is one
 */
int PcCtmCoopEndSummary(char* duo, int duoSize, int place[2], char medal[2][16], unsigned int cash[2]);

/** Round K16: the career event just ended was a peak run without a medal: the hub starts it again from the top. */
int PcCtmRunMissed(void);

/** Distance @p units (world units: centimetres) in the game's units (its metric option): "350 m", "0.4 mi". */
void PcCtmDistanceText(float units, char* out, int size);

/**
 * After a UI state's onRender2D (pc/ctm/coop.cpp's PcCtmCoopHudRender): over the HUD the card (a co-op prompt: the
 * world's gate ask or vote, a Big Challenge's offer; else a heat's results) and the notices; over the results overlays
 * the event's end for two.
 */
void PcCtmCoopHudDraw(struct cUIState* state);

/**
 * A race's load (pc/ctm/ctm.cpp PcCtmLoad, every race: @p d's "career" 0, 1 or 2): this process's segments, for the
 * next one's start notice (the partner joined, left, is back); the queue emptied.
 */
void PcCtmCoopHudBegin(const struct PcRaceDesc* d);

/** Round K15: the game's results list after a co-op event's end (pc/net/format.cpp's row count, pc/net/race.cpp's
 *  net_results_medals): a rival event's four riders (the game lists two), and the medal and line by the duo's rule
 *  (a duel: each its own), where the game goes by rider 0's place ("Sorry, you didn't win." under a gold).
 *  @return 1 when it is one (the online race's own rules stay out) */
int PcCtmCoopResultsRows(int* count);
/** @return 1 in co-op Freestyle's results list: rider 0's row is the duo's, rider 1's a simulated rider's (both pages
 *  mark the duo's row, and only it is named after the players) */
int PcCtmCoopResultsDuo(void);
/** The co-op event's end kept for the results list and the results screen after the race (PcCtmSegmentEnd, before the
 *  event's state goes; else at the first question). @return 1 when one is kept */
int PcCtmCoopHudEnd(void);
/** Co-op Freestyle's end: human @p rider's own points in the final and the duo's place, for the hub's results screen
 *  (the game's table has the duo's sum and simulated riders). @return 0 at another event's end */
int PcCtmCoopResultsOwn(int rider, int* points, int* place);
int PcCtmCoopResultsScreen(struct cUIState* state);
/**
 * Round COSCREEN: the HUD's flags @p flags (cOVStateHUD1P's, just worked out for two riders) of a co-op peak run back
 * to the solo run's: its goal, no place and no OPPONENT, which the game shows any two riders. @return 1 in such a run
 */
int PcCtmCoopHudFlags(int* flags);
/**
 * Round COSCREEN: the menu's row of the final standings @p state and the line under it, for a co-op event's results
 * that wait for both players: @p ready this player is done, @p partner the partner is, @p left the seconds left.
 */
void PcCtmCoopResultsWait(struct cUIState* state, int ready, int partner, int left);
/** Round K16: a career's peak run: its riders' places set (the podium's, the results'); its results list's name, medals
 *  and line. @return 1 when the event was one */
void PcCtmRunPlaces(void);
int PcCtmRunResultsScreen(struct cUIState* state);
/** @return 1 when the results shown are a co-op peak run's (both riders on the list, one duo) */
int PcCtmCoopResultsRun(void);
/** @return 1 while a co-op event's table or results list stands (no rider's name tag shows through it) */
int PcCtmCoopTableUp(void);
/** Round K16: a frame of the results, @p top the UI's top state: the list's medal icons kept on the players' rows. */
void PcCtmCoopResultsFrame(const struct cUIState* top);

#ifdef __cplusplus
}
#endif
#endif /* PC_CTM_COOPHUD_H */
