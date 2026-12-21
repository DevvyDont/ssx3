// pc/ctm/coopmission.h: online Conquer the Mountain, co-op Big Challenges: both riders at once, credited to both
// (round K10, 2026-12-21; docs/online/CTM3.md answer 14, CTM3_TECH.md 11). Host build only; behind the race
// descriptor's "career 2" (a co-op world segment): inert without it.
#ifndef PC_CTM_COOPMISSION_H
#define PC_CTM_COOPMISSION_H
#ifdef __cplusplus
extern "C" {
#endif

struct cGame;
struct cRider;
struct cUIState;

/** The segment's start (PcCtmLoad: @p on 1 for "career 2") and end (0). */
void PcCtmMissionBegin(int on);

/** The co-op missions' page of the rollback set (the two banks, the offers); empty when off. */
void PcCtmMissionRollRange(unsigned int* lo, unsigned int* hi);

/** The page's words for the state hash (PcCtmSimHash); @p h unchanged when off. */
unsigned int PcCtmMissionHash(unsigned int h);

/** tick_end (PcCtmTickEnd; re-simulated ticks too): the banks' menu queues taken as offers and fails. */
void PcCtmMissionTickEnd(struct cGame* game);

/** ai_rider (pc/net/race.cpp; cAI::update's passes): rider @p rider's bank in the manager (null: rider 0's). */
void PcCtmMissionRider(struct cRider* rider);

/**
 * wscript_callc (pc/net/jampickups.cpp, a script's C call, when no Jam take runs): SSX3_CTM_MISSION_LOG's log of the
 * world scripts' calls (any career segment, solo too: probe P3b). @return 0 (never handled)
 */
int PcCtmMissionCallC(int func, int numArgs, void* args, void* ret);

/**
 * The world-update scripts of pc/net/freeride.cpp's section commits (RunMissionWorldScripts): nonzero skips mission
 * @p id (a co-op rider runs it), as career_mission_skip does for the game's updateWorld.
 */
int PcCtmMissionSkip(unsigned int id);

/** A client's frame (PcCtmFrame, first runs): the offer card's answer and the commands' resends. */
void PcCtmMissionFrame(struct cGame* game);

/** The server's CAREER message from slot @p slot: a co-op offer's answer (world.cpp's ServerCommand). @return 1 */
int PcCtmMissionServerCommand(int slot, int kind, int arg, int seq, int tick);

/** A client's CAREER message: the server's decided answer to apply at a tick (world.cpp's Traffic). @return 1 */
int PcCtmMissionClientEcho(int kind, int arg, int seq, int tick);

/** The local rider's offer card is up: its rider's input is neutral (pc/net/pause.cpp's PcNetPauseNeutral). */
int PcCtmMissionCardOpen(void);

/** After the HUD's onRender2D (PcCtmCoopHudRender): the offer card and the notices on this machine's HUD. */
void PcCtmMissionHudRender(struct cUIState* state);

struct cMoveNode;
/**
 * cMoveNode::render (pc/net/jampickups.cpp's jam_pickup_hidden when no Jam runs): nonzero, @p node is a Big
 * Challenge's icon that the shown rider's own career does not show (icons per local rider; drawing only).
 */
int PcCtmMissionIconHidden(struct cMoveNode* node);

#ifdef __cplusplus
}
#endif
#endif /* PC_CTM_COOPMISSION_H */
