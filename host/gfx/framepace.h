// Host platform layer: plat/gfx, the frame pacer (round F1; docs/port/FRAMERATE.md). Never compiled by the PS2 build.
//
// The game logic keeps its fixed tick (one per vblank, 59.94 Hz: cAppMan_mainLoop); with the settings' `fps` other
// than native, the pictures are no longer tied to it. The pacer wraps the back end: the game's frame of each tick
// (cPCGraphicsMan::DrawFrame) is kept instead of drawn, and the pictures are drawn from the last two ticks, the camera
// (the 3D views), the models' object matrices and the characters' skinned vertices interpolated between them by the
// time since the newer one came. The kernel (plat/eekernel.c) calls the presenter on the main thread while the game
// waits for its next tick; round R1 (settings render_thread, docs/port/RENDERTHREAD.md): a host thread of its own
// draws them instead, main only hands each tick over. The rest of the frame (2D, particles, ribbons, lines, the
// full-screen passes) is the newer tick's.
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
/**
 * Round T5F14: the frame being drawn moves its views up to @p units further than an ordinary camera does in a tick, on
 * purpose (a catch-up, not a cut): the pictures before it still interpolate them (the largest call of the frame counts;
 * taken at the frame's end: GfxPaceTakeViewLeap).
 */
void GfxPaceViewLeap(float units);
/** Round T5F14: the frame's GfxPaceViewLeap (0 when none), cleared for the next frame. */
float GfxPaceTakeViewLeap();
/**
 * Round SR (tests, tools/online/view_test.py): with SSX3_VIEW_TRACE=file (framepace.cpp ViewTracePicture: what each
 * picture shows of the riders), @p fn writes a tick's own line at its frame end (main thread; @return its length, 0
 * for none): the race tick and the riders, as pc/net/viewtrace.cpp has them.
 */
void GfxPaceSetTraceTag(int (*fn)(char* buf, int size));
/** Forgets the kept ticks (a cache they point into was freed whole); the pictures resume after two new ticks. */
void GfxPaceDrop();

/**
 * Round R1: how many drawn frames the frame's storage (the frame arena, the caches' retired entries) must outlive the
 * frame that made it: 0 when the pacer has not paced (freed at once), 2 when main draws the pictures (the two ticks
 * shown), 3 with the render thread (settings render_thread; it may still draw the pair before the newest for a
 * moment after main published it: docs/port/RENDERTHREAD.md §3).
 */
int GfxPaceKeepFrames();

/** Round R1: SSX3_RT_CHECK=1 (the render thread's ownership rules checked; released storage poisoned). */
int GfxPaceChecking();

/**
 * Round R1, SSX3_RT_CHECK: storage that drawn frames pointed into is released now (@p what names it): fatal when the
 * render thread may still draw one of those frames.
 */
void GfxPaceCheckFree(const char* what);

/** Round R1, SSX3_RT_CHECK: fills heap block @p p (malloc'd; may be 0) with kGfxPoisonByte before it is freed. */
void GfxPacePoison(void* p);

/** Round R1, SSX3_RT_CHECK: the byte released storage is filled with, and the word a record must never point at. */
enum { kGfxPoisonByte = 0xDB };
const unsigned int kGfxPoisonWord = 0xDBDBDBDBu;

/**
 * @p real wrapped in the pacer (which owns it; round O2: always, native or not: native draws each tick at once).
 * @p tickSema returns the semaphore the game's main loop waits on between ticks (sHostPresenter::tickSema): pictures
 * only then.
 */
cGfxBackend* GfxPaceWrap(cGfxBackend* real, int (*tickSema)());

#endif /* HOST_GFX_FRAMEPACE_H */
