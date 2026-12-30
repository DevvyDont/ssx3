// pc/ctm/coopstand.h: a co-op career event's standings by team (round DUOUI; docs/online/CTM3_TECH.md 11): the game's own
// heat standings between its heats, which close by themselves, and its final results. Host build only; presentation only.
#ifndef PC_CTM_COOPSTAND_H
#define PC_CTM_COOPSTAND_H
#ifdef __cplusplus
extern "C" {
#endif

struct cGame;
struct cUIState;

/** A frame between two heats (pc/ctm/event.cpp's hold, no tick runs): the standings open, count down @p leftMs to the
 *  next heat, on a machine with a screen. */
void PcCtmStandFrame(struct cGame* game, int leftMs);
/** The next heat starts now: they are closed and gone. */
void PcCtmStandClose(struct cGame* game);
/** The heat standings' screen (hooks net_heat_standings, net_heat_standings_focus). @return 1: ours, filled here */
int PcCtmStandScreen(struct cUIState* state);
int PcCtmStandFocus(struct cUIState* state);

/** The event's end as its results will show it, kept while the game's tables still hold it. */
void PcCtmStandKeepEnd(void);
/** The final results' screen, or a finish overlay's place card, filled by team. @return 1 when it was one of ours */
int PcCtmStandFinal(struct cUIState* state);
void PcCtmStandFinishCard(struct cUIState* top);
/** Forgets the event kept (the next segment's load). */
void PcCtmStandReset(void);

#ifdef __cplusplus
}
#endif
#endif // PC_CTM_COOPSTAND_H
