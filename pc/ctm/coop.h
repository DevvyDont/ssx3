// pc/ctm/coop.h: online Conquer the Mountain, the co-op world and shared credit (round K9, 2026-12-21;
// docs/online/CTM3_TECH.md 8.2 and 11 (shared credit)). Host build only; behind the race descriptor's "career 2" (a
// co-op world segment: two humans, each on their own career): inert without it.
#ifndef PC_CTM_COOP_H
#define PC_CTM_COOP_H
#ifdef __cplusplus
extern "C" {
#endif

struct cGame;
struct cUIState;

/** The segment's start (PcCtmLoad: @p on 1 for "career 2") and end (0). */
void PcCtmCoopBegin(int on);

/** The co-op page of the rollback set (the award banks, the shared takes); empty when off. */
void PcCtmCoopRollRange(unsigned int* lo, unsigned int* hi);

/** The co-op page's words for the state hash (PcCtmSimHash); @p h unchanged when off. */
unsigned int PcCtmCoopHash(unsigned int h);

/** tick_end (PcCtmTickEnd; re-simulated ticks too): the award banks' start, the flake log (a test's). */
void PcCtmCoopTickEnd(struct cGame* game);

/**
 * After a UI state's onRender2D (host/gfx/uigroups.cpp, after the HUD's): round K13's co-op presentation on this
 * machine's screen (pc/ctm/coophud.cpp: the cards, the partner's notices, the results for two). Presentation only:
 * it reads the simulation, nothing else; nothing outside a career segment or on a machine with no rider (the server).
 */
void PcCtmCoopHudRender(struct cUIState* state);

/**
 * Round K11 (pc/ctm/event.cpp, a co-op event's medals): with @p profile's award targets in the game's globals (the
 * earnings, collectibles and Big Challenges awards' next levels, S13), around a reward paid to that profile's career;
 * Leave puts the previous ones back (nested as career_awards). Nothing outside a co-op segment.
 */
void PcCtmCoopAwardsEnter(int profile);
void PcCtmCoopAwardsLeave(void);
/** Round K16: the partner's awards log (tUserAwardsData: what its record was given since the segment's start; the
 *  game's own log is the host's). */
const struct tUserAwardsData* PcCtmCoopAwardsLog(void);

#ifdef __cplusplus
}
#endif
#endif /* PC_CTM_COOP_H */
