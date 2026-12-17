// pc/net/replayview.h: the replay viewer (round RP1; docs/online/REPLAYS.md 5, 12). Host build only; inert unless
// the game starts as a viewer (`--replay FILE [--names FILE] [--slot N]`, or SSX3_REPLAY_VIEW=1 with
// SSX3_NET_REPLAY=FILE). Presentation only: the race is the log's (pc/net/netgame.cpp), the viewer never feeds it.
#ifndef PC_NET_REPLAYVIEW_H
#define PC_NET_REPLAYVIEW_H
#ifdef __cplusplus
extern "C" {
#endif

struct cGame;

/** 1 while the game is a replay viewer: a viewer's process (from the constructors on), or round RP3's in-process
 *  view from the online hub (PcReplayViewBegin .. PcReplayViewEnd). */
int PcReplayViewOn(void);

/**
 * Round RP3 (pc/net/netgame.cpp's PcNetHubReplayOpen): the hub starts a view in this process: the viewer's state as at
 * a viewer process's start. Its leaves end the race to the front end (no exit): PcReplayViewOutcome says how.
 */
void PcReplayViewBegin(void);
/** Round RP3: the in-process view is over (PcNetHubReplayEnd): the viewer is off again. */
void PcReplayViewEnd(void);
/**
 * Round RP3: how the in-process view ended: 0 (left, or watched to the end), 7 (the race changed: the stop's message
 * shown); -1 while it runs or restarts. A viewer process exits with the same codes.
 */
int PcReplayViewOutcome(void);

/** What pc/net/netgame.cpp knows of the replay (PcNetViewerInfo). */
typedef struct PcReplayViewInfo {
    int loaded;                 ///< the race was asked for (the log read and playable here)
    int ticks;                  ///< the log's frames (race ticks 0 .. ticks - 1)
    int heats;                  ///< the log's heats
    int heat;                   ///< the heat under way (1 ..; 0 before the start)
    int ended;                  ///< the log's last frame is simulated: no tick after it
    int stopTick;               ///< the race changed at this race tick (-1: it plays as the log has it)
    unsigned int checked;       ///< hashes compared (state or motion, as the log allows)
    char build[80];             ///< the build that made the log (its SSX3_BUILD_REV)
} PcReplayViewInfo;

// ---- pc/net/netgame.cpp's side (the log, the race) ----
/** The replay as it stands into @p out. */
void PcNetViewerInfo(PcReplayViewInfo* out);
/** The race again from its load (a running race is abandoned; a finished one's leave is race.cpp's). */
void PcNetViewerRestart(void);
/** The race tick a skip runs to: the next heat's first tick after now, else the log's end (its tick count). */
int PcNetViewerSkipTarget(void);
/** Fast-forward on (@p on 1: 32 vblanks a tick, the race's pictures dropped, the sound effects muted) or off. */
void PcNetViewerFast(int on);

// ---- pc/net/replayview.cpp's side (the presentation) ----
/** The vblank rate a replay plays at now (the chosen speed: 0.5 .. 4). */
float PcReplayViewRate(void);
/**
 * race_hold (cGame::update's entry), first: the viewer's controls and its pace. @return 1 to hold the frame (drawn, not
 * simulated: paused, the race changed, the log's end)
 */
int PcReplayViewHold(struct cGame* game);
/**
 * After a viewer's race (pc/net/race.cpp, past the podium): the results card's frame. @return 0 while it shows, 1 to
 * watch again (the caller leaves the race; the replay loads again), 2 to leave
 */
int PcReplayViewRaceEnd(struct cGame* game);
/** game_render_top: the viewer's overlay (its state and controls, the race changed, the results card). */
void PcReplayViewDraw(void);

#ifdef __cplusplus
}
#endif
#endif // PC_NET_REPLAYVIEW_H
