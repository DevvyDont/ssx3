// Host platform layer: plat/gfx, the frame pacer (round F1; notes/port/FRAMERATE.md). Never compiled by the PS2 build.
//
// The game logic keeps its fixed tick (one per vblank, 59.94 Hz: cAppMan_mainLoop); with the settings' `fps` other
// than native, the pictures are no longer tied to it. The pacer wraps the back end: the game's frame of each tick
// (cPCGraphicsMan::DrawFrame) is kept instead of drawn, and the pictures are drawn from the last two ticks, the camera
// (the 3D views), the models' object matrices and the characters' skinned vertices interpolated between them by the
// time since the newer one came. The kernel (plat/eekernel.c) calls the presenter on the main thread while the game
// waits for its next tick. The rest of the frame (2D, particles, ribbons, lines, the full-screen passes) is the newer
// tick's.
#ifndef HOST_GFX_FRAMEPACE_H
#define HOST_GFX_FRAMEPACE_H

class cGfxBackend;

/**
 * 1 when pictures are presented between the ticks (the settings' fps not native) or have been earlier in the run
 * (round O2: fps changes live; once on, the caches keep their storage for the rest of the run). The frame's storage
 * the kept ticks point into (the frame arena, the caches' retired entries) then lives two frames longer.
 */
int GfxPaceKeep();

/**
 * Round O2: the frame just drawn was a race, not paused (cNullGraphicsMan::DrawFrame): the pictures until the next
 * tick keep to fps; otherwise (the front end, the pause menu, loading) to menu_fps as well.
 */
void GfxPaceSetGameplay(int gameplay);
/** Forgets the kept ticks (a cache they point into was freed whole); the pictures resume after two new ticks. */
void GfxPaceDrop();

/**
 * @p real wrapped in the pacer (which owns it; round O2: always, native or not: native draws each tick at once).
 * @p tickSema returns the semaphore the game's main loop waits on between ticks (sHostPresenter::tickSema): pictures
 * only then.
 */
cGfxBackend* GfxPaceWrap(cGfxBackend* real, int (*tickSema)());

#endif /* HOST_GFX_FRAMEPACE_H */
