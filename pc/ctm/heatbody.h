// pc/ctm/heatbody.h: a career event's computer riders wear their own bodies in every heat (round HEATBODY,
// docs/online/CTM3_TECH.md 11). Host build only; called by pc/net/race.cpp's heat restart, for a career event's.
#ifndef PC_CTM_HEATBODY_H
#define PC_CTM_HEATBODY_H

#ifdef __cplusplus
extern "C" {
#endif

struct cGame;

/** Before a career event's cGame::restart: the characters the computer riders were made for. */
void PcCtmBodiesBefore(struct cGame* game);
/** After it (the next line-up set): when a character changed, the computer riders (or the podium's actors) are hidden
 *  and due to be made again. */
void PcCtmBodiesAfter(struct cGame* game);
/**
 * Each frame of the heat's load, before the game's update: once no picture shows the old riders, they are purged and
 * new ones made and loaded, as cGFNextHeatState does offline.
 * @return 1 to skip the frame (still waiting or loading), else 0
 */
int PcCtmBodiesHold(struct cGame* game);
/** At a career event's barrier: logs each computer rider's character and a print of the model it has
 *  (tools/online/ctm_session.py compares them), the heap and the textures. */
void PcCtmBodiesLog(struct cGame* game);
/** A segment starts: nothing is due. */
void PcCtmBodiesReset(void);

#ifdef __cplusplus
}
#endif

#endif // PC_CTM_HEATBODY_H
