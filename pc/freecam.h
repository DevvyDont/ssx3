// pc/freecam.h: the free camera, the console's `freecam` (round FCAM; docs/port/CONSOLE.md "freecam"). Host build only.
//
// A free-flying camera on any course, SSX 3's own and imported, offline only: the pad (the sticks, the triggers) or the
// keyboard and mouse (WASD, the mouse captured) fly it; the riders get no input meanwhile; a freeze holds the world
// still; a small overlay names the controls, the speed, the field of view and the position; on an imported course the
// thumbnail tools (`thumbcam`, docs/tracks/THUMBNAILS.md section 5) take its pose. Presentation only: the camera stands
// in for the game's while a frame is drawn (pc/tracks/thumbcam.cpp), as a thumbnail camera does; nothing the
// simulation reads changes, the freeze aside (no tick runs while it holds).
#ifndef PC_FREECAM_H
#define PC_FREECAM_H

#include "tracks/thumbs.h"

#ifdef __cplusplus
extern "C" {
#endif

struct cGame;

/** The console command `freecam` (host/plat/cheats.cpp's table). */
void PcFreeCamCommand(int argc, char** argv);
/**
 * Each frame's end (host/plat/cheats.cpp PlatCheatsFrame, the game thread): the inputs, the pose (time-based), the
 * buttons' actions (the freeze, the thumbnail's preview and save, the exit); off when the race is left.
 */
void PcFreeCamFrame(void);
/**
 * game_render_top (pc/net/prerace.cpp): the overlay (pc/ui), unless hidden or a thumbnail is being shot, and the last
 * thumbnail's preview in the same list.
 */
void PcFreeCamDraw(void);
/**
 * The free camera's view as a thumbnail camera (its target 10 m down the view, the course's far plane, no snowfall
 * kept), for pc/tracks/thumbcam.cpp's stand-in and `thumbcam from`. @return 1 while it is on, else 0
 */
int PcFreeCamView(PcThumbCamera* out);
/** 1 while the free camera is on. */
int PcFreeCamOn(void);
/** race_hold (pc/net/race.cpp, cGame::update's entry): 1 while the freeze holds @p game (the frame is drawn only). */
int PcFreeCamHold(struct cGame* game);

#ifdef __cplusplus
}
#endif
#endif /* PC_FREECAM_H */
