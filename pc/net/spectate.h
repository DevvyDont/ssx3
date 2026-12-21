// pc/net/spectate.h: an online race's spectating after the finish and its overhead nametags (round N3H;
// docs/online/RACE.md section 13). Host build only; inert outside a descriptor race. Presentation only: the camera,
// the HUD and the listener follow the watched rider, the simulation never reads them.
#ifndef PC_NET_SPECTATE_H
#define PC_NET_SPECTATE_H
#ifdef __cplusplus
extern "C" {
#endif
struct cGame;
struct cUIState;

/**
 * pc/hooks.cpp's tick_input, before the race's pads (PcRaceTickInput): this machine's L1 / R1, read from its device pad
 * as cSSXApp::preUpdate left it, once per frame, on a tick's first run.
 */
void PcNetSpectateInput(struct cGame* game);

/**
 * pc/hooks.cpp's tick_input, after the race's pads: on a tick's first run the spectate choice (the local rider past
 * the line, 3 s, L1 / R1; a watched rider that finishes passes on), noted by tick; on every run (re-simulated ones
 * too) the camera and the HUD set to the rider the choice names at this tick, so a re-simulated tick sees what its
 * first run saw.
 */
void PcNetSpectateTick(struct cGame* game);

/** The watched rider (cAI::Riders index) now, or -1 (the local rider's own view). */
int PcNetSpectateWatched(void);

/**
 * Round RP1 (pc/net/replayview.cpp): a press of the replay viewer's: the next (@p dir 1, R1) or previous (-1, L1)
 * rider, as this machine's L1 / R1 are (the viewer's game gets no input of its own).
 */
void PcNetSpectatePress(int dir);

/**
 * Round ANN: 1 once this machine has switched its view to another rider in the race (or heat) under way, as of the
 * current race tick, to the race's end, whatever it watches since (the local rider's finish again included); else 0.
 * By the choices noted by tick, so a re-simulated tick answers as its first run did.
 */
int PcNetSpectateStarted(void);

/**
 * Round SR: the race tick spectating began on this machine (its rider's finish, or SSX3_NET_SPECTATE_FROM's tick), or
 * -1 (racing, no race).
 */
int PcNetSpectateFrom(void);

/**
 * Round HT1: a match's next heat restarts the event (pc/net/match.cpp, before cGame::restart): the finish, the choices
 * and the presses of the heat that ended are cleared, and a camera and HUD panel left on another rider go back to the
 * local rider's (the restart's camera snap then follows it), so a heat starts with no spectating.
 */
void PcNetSpectateHeatRestart(struct cGame* game);

/** host/gfx's cUIStateStack::render2D, before state @p state draws: the nametags, under the HUD. */
void PcNetHudUnder(struct cUIState* state);

/** host/gfx's cUIStateStack::render2D, after state @p state drew: the spectate prompt, over the HUD. */
void PcNetSpectateRender(struct cUIState* state);

/**
 * Round SV1 (docs/online/SPECTATORS.md section 8, Q8): game_render_top (pc/net/prerace.cpp), after the UI: on a
 * rider's race HUD drawn this frame, the eye icon and the number of the spectators watching this machine's rider
 * (the race server's WATCHERS: pc/net/netgame PcNetWatchers), centred under the race clock; nothing at 0.
 */
void PcNetWatchersDraw(void);

struct cTransitionMan;
/**
 * Round RM1 (pc/net/prerace.cpp's hook transition_alpha: cTransitionMan::render, the alpha it draws, in and out):
 * while the view shows another rider, the local rider's own reset fade is not drawn (0); anything else is kept.
 */
void PcNetSpectateTransitionAlpha(struct cTransitionMan* tm, float* alpha);

#ifdef __cplusplus
}
#endif
#endif // PC_NET_SPECTATE_H
