// pc/ctm/coopmission.h: online Conquer the Mountain, co-op Big Challenges: both riders at once, credited to both
// (rounds K10 and K10b, 2026-12-21; docs/online/CTM3_TECH.md 11, shared credit). Host build only; behind the race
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
 * world scripts' calls (any career segment, solo too: probe P3b). Round COCHAL: a running challenge's objects are
 * noted, and another challenge's script does not hide them. @return 1 handled (*ret set: nil), else 0
 */
int PcCtmMissionCallC(int func, int numArgs, void* args, void* ret);

/**
 * The world-update scripts of pc/net/freeride.cpp's section commits (RunMissionWorldScripts): nonzero skips mission
 * @p id (a co-op rider runs it), as career_mission_skip does for the game's updateWorld.
 */
int PcCtmMissionSkip(unsigned int id);

/** A client's frame (PcCtmFrame, first runs): the offer card's answer and the commands' resends. */
void PcCtmMissionFrame(struct cGame* game);

/** The server's CAREER message from slot @p slot: a co-op offer's answer, or PcCtmMissionMenu's command (world.cpp's
 *  ServerCommand). @return 1 */
int PcCtmMissionServerCommand(int slot, int kind, int arg, int seq, int tick);

/** A client's CAREER message: the server's decided answer to apply at a tick (world.cpp's Traffic). @return 1 */
/** Round LODGE1, the server: the answers scheduled after race tick @p tick, as PcCtmWorldSchedList's. */
int PcCtmMissionSchedList(int tick, int (*out)[4], int max);
int PcCtmMissionClientEcho(int kind, int arg, int seq, int tick);

/** The local rider's offer card is up: its rider's input is neutral (pc/net/pause.cpp's PcNetPauseNeutral). */
int PcCtmMissionCardOpen(void);

/** The local rider's offer or retry card (pc/net/teamui.h; its key: the prompt's number). @return 1 when it shows */
int PcCtmMissionCard(struct PcCard* card);

/**
 * Round K10b: around the HUD's onRender2D (host/gfx/uigroups.cpp's render2D, @p on 1 before, 0 after): the HUD state's
 * 2D pass reads the shown rider's bank of the mission state (its challenge's goal, points, count, height, trick).
 */
void PcCtmMissionHudBank(struct cUIState* state, int on);

/**
 * Round K10b: rider @p rider leaves its location (pc/ctm/world.cpp: rider 0's location start before its purge, rider
 * 1's ApplyPartnerLocation; a tick's end, every machine): that rider's running challenge ends as the give-up ends it
 * (without the rider's reset), its open offer or retry card goes; the other rider's bank is untouched.
 */
void PcCtmMissionLocationLeft(int rider);
/** Round K12: 1 while co-op rider @p rider's Big Challenge runs (the regroup waits for it), else 0. */
int PcCtmMissionRunning(int rider);


/** Round COCHAL: 1 while co-op rider @p rider has a Big Challenge: started, running, or failed with its retry card up
 *  (no Session, no Transport, no event vote for it: world.cpp). Simulation state. */
int PcCtmMissionHolds(int rider);
/** Round COCHAL: 1 while rider @p rider's offer or retry card waits for its answer (it brakes and stands: world.cpp's
 *  PcCtmWorldRiderStop). Simulation state. */
int PcCtmMissionAsks(int rider);
/** Round COCHAL: the pause menu's Restart Challenge or Quit Challenge (its dialog's Yes) for this machine's rider: a
 *  command the server schedules, as a card's answer. @return 1 taken */
enum { kPcCtmMissionRestart = 1, kPcCtmMissionQuit = 2 };
int PcCtmMissionMenu(int what);

struct tIntersectInfo;
/** Round COCHAL: jam_object_hits (pc/net/jampickups.cpp, no Jam): the partner's challenge's objects leave the hits. */
void PcCtmMissionHits(struct cRider* rider, struct tIntersectInfo* hits, int* n);

/** Round COSCREEN: co-op rider @p rider's Big Challenge as the partner's screen shows it (reads only). */
struct PcCtmMissionNow {
    int id;                         ///< the one it runs, -1 none
    char name[48];                  ///< its short description
    char progress[32];              ///< what its scripts count now ("1 / 2", "3200 / 5000", "0:42"; "" nothing)
    int passes, fails, ended;       ///< this segment's counts
};
int PcCtmMissionNowOf(int rider, struct PcCtmMissionNow* out);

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
