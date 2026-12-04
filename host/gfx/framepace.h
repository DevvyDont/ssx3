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
 * 1 when the settings' fps is not native: pictures are presented between the ticks. The frame's storage the kept
 * ticks point into (the frame arena, the caches' retired entries) then lives two frames longer.
 */
int GfxPaceKeep();

/** Forgets the kept ticks (a cache they point into was freed whole); the pictures resume after two new ticks. */
void GfxPaceDrop();

/**
 * With GfxPaceKeep, @p real wrapped in the pacer (which owns it), else @p real itself. @p tickSema returns the
 * semaphore the game's main loop waits on between ticks (sHostPresenter::tickSema): pictures only then.
 */
cGfxBackend* GfxPaceWrap(cGfxBackend* real, int (*tickSema)());

#endif /* HOST_GFX_FRAMEPACE_H */
