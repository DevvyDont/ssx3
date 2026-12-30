// pc/ctm/event_trick.h: online Conquer the Mountain, the solo Freestyle event segment (round K3d, 2026-12-21;
// docs/online/CTM3_TECH.md 11; CTM3_DESIGN.md 1.1, 1.2). Host build only. Everything is behind the race descriptor's
// "career 1" without "freeride 1" and a Freestyle event (pc/ctm/event.cpp dispatches here on the event kind): inert
// otherwise.
#ifndef PC_CTM_EVENT_TRICK_H
#define PC_CTM_EVENT_TRICK_H

#ifdef __cplusplus
extern "C" {
#endif

struct cGame;
struct PcRaceDesc;

/** 1 when @p d is a Freestyle event's descriptor (game events 1-3: Slopestyle, Super Pipe, Big Air), else 0. */
int PcCtmTrickEvent(const struct PcRaceDesc* d);
/**
 * A Freestyle career event's descriptor rules (PcCtmEventCheck's dispatch): one human ("career 1"), path 0, the
 * event's own game mode at one of its courses (Slopestyle 5-7, Big Air 8-10, Super Pipe 11-13), no AI rider (the
 * handler's five scores are simulated), stats_max 0, none of the online formats' lines. Round K11b: co-op ("career
 * 2") the same with two humans (the duo's score against the podium doubled, CTM3_DESIGN.md 3).
 * @return 1 when fine, 0 with @p err set
 */
int PcCtmTrickCheck(const struct PcRaceDesc* d, char* err, int errSize);
/** The segment's start (PcCtmEventBegin's dispatch; null: off). */
void PcCtmTrickBegin(const struct PcRaceDesc* d);
/** 1 while a Freestyle event segment runs, else 0. */
int PcCtmTrickOn(void);
/**
 * 1 once the event is decided: the final placed in the top 3 (cGMBigAirHandler::raceFinish on path 0: the results
 * locked in the final, the next heat 0; the medal and its cash already in the record, cGameModeMan::raceFinish's
 * processRiderRanking). The Race handler's bIsEventDone has no twin here: the Freestyle handler never sets it.
 */
int PcCtmTrickDecided(void);
/**
 * A heat's end E (PcCtmEventTickEnd's dispatch, every machine, re-simulated too): the human's heat score (the
 * handler's own, uiScore of the heat: its finish's points, 0 for a time-out), and outside a re-simulation the heat's
 * line ("[ctm] event heat H (segment heat N) over at race tick T: place P, score S; next heat X; ...; riders 0: cC pP
 * sS; 1: ...", the simulated riders as slots 1-5: their characters, places and heat scores as the handler ranked
 * them; a human's time-out -1). @return the human's score
 */
int PcCtmTrickHeatEnd(int run, int tick, int place, int next, const char* state);

/**
 * Round K11b: co-op Freestyle (CTM3_DESIGN.md 3 A: the duo's score against the podium doubled). Each returns 0 outside
 * a co-op Freestyle event's heat (the caller's own path).
 *  - PcCtmTrickCoopFinish (career_coop_event_finish's dispatch): rider @p idx's finish kept (its own score in the
 *    handler's column 6 + k, the duo's so far in rider 0's column); once both humans are across, the heat decided by
 *    cGMBigAirHandler::raceFinish's own rules with the duo's column as the human's, both records' Freestyle difficulty
 *    moved by the duo's result. @return 1 handled
 *  - PcCtmTrickCoopScore (career_coop_score's dispatch): *@p score rider @p idx's own heat score (its stats, its best).
 *  - PcCtmTrickCoopRank (career_coop_ranking's, at the final's lock): *@p rank the duo's place as a medal rank (0
 *    gold, 1 silver, 2 bronze, 3 none), *@p score half the duo's final score (the game's platinum check: the duo's at
 *    twice the platinum score).
 *  - PcCtmTrickCoopHeat (the event page's heat record at E): *@p place1 the duo's place, *@p score1 the partner's own
 *    score (-1 a did-not-finish).
 */
int PcCtmTrickCoopFinish(int idx);
int PcCtmTrickCoopScore(int idx, unsigned int* score);
/** Round CTMPOL1: while rider @p idx is across and its partner still rides, the duo's score so far (the points of who is
 *  across) in *@p value: the final scores wait for both. @return 1 with *@p value set, else 0. Read only. */
int PcCtmTrickCoopSoFar(int idx, int* value);
int PcCtmTrickCoopRank(int* rank, int* score);
int PcCtmTrickCoopHeat(int* place1, int* score1);

struct PcTeamTable;
/** Round DUOUI: a co-op Freestyle event's teams on the score sheet into @p t (pc/net/teams.h), after the humans'. */
void PcCtmTrickTeams(const struct PcRaceDesc* d, struct PcTeamTable* t);
enum { kPcCtmTrickBars = 3 };       ///< the teams on the sheet: the places that give a medal
/**
 * Round DUOUI: a co-op Freestyle event's scores as the heat under way ranks them, the team table's teams in order (0 the
 * humans', then the sheet's best three): @p score[team][heat 0-2], @p own[human][heat]; heats 1 and 2 add up, the final
 * stands alone (the others 0). @p live: a rider still on the course with its points so far. Read only.
 * @return 1 with *@p heat (1-3) set, 0 outside such an event
 */
int PcCtmTrickTable(unsigned int score[1 + kPcCtmTrickBars][3], unsigned int own[2][3], int* heat, int live);

/**
 * The tests' and the comparison's diagnostics (PcCtmEventDiag's dispatch; every career Freestyle event, offline ones
 * too): with SSX3_CTM_EVENT_LOG=1 a line at each Freestyle heat's end on path 0 (the heat, the next, the place and
 * score, the simulated scores, the record's money, Freestyle difficulty, medals and award levels); with
 * SSX3_CTM_TEST_SCORES=a,b,... (a test, every machine as a ride file; never in play) the human's points in its n-th
 * career Freestyle heat (a segment's heat run n, offline the n-th Freestyle heat started: its EventStart) held at the
 * list's n-th value while it rides (never in a replay), so a test steers the handler's outcomes (straight to the
 * final, heat 2, the final again, platinum);
 * round K11b: SSX3_CTM_TEST_SCORES1=a,b,... the co-op partner's (rider 1) the same way;
 * with SSX3_CTM_TEST_DUMP=FILE (round K3b's knob: the records at the event's start) offline also FILE.end, profile 0's
 * records once the event is decided (the comparison's other side: career_rec.py from-dump, then diff).
 */
void PcCtmTrickDiag(struct cGame* game);

#ifdef __cplusplus
}
#endif

#endif /* PC_CTM_EVENT_TRICK_H */
