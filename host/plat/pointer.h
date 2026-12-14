// Host platform layer: plat/pointer, the mouse for the PC's own menus (round UX2; docs/online/UX1.md section 4.2).
// Never compiled by the PS2 build.
//
// pc/ui takes the mouse from here: where it is over the window (pixels of the back buffer), its left button's
// presses and releases, and the wheel. The game never sees the mouse. The window's thread notes SDL's events
// (PlatPointerSdlEvent, from plat/window); the game's thread takes the state once a frame (PlatPointerTake).
// Test hook: SSX3_POINTER_SCRIPT="frame:x,y[,c][,wN];..." moves the pointer to window pixel (x, y) at pad frame
// `frame` (PlatInputFrame), with c a left click there and wN N wheel steps (positive: away from the player), so
// hidden runs and the Linux host (no SDL) can drive it.
#ifndef HOST_PLAT_POINTER_H
#define HOST_PLAT_POINTER_H

#ifdef __cplusplus
extern "C" {
#endif

/** The mouse since the last PlatPointerTake. */
typedef struct sPlatPointer {
    int known;                      ///< 1 once it has been over the window (or scripted)
    int x, y;                       ///< its position, back-buffer pixels
    int moved;                      ///< it moved
    int pressed;                    ///< left-button presses
    int released;                   ///< left-button releases
    int down;                       ///< the left button is held
    int wheel;                      ///< wheel steps (positive: away from the player)
} sPlatPointer;

/** Notes one SDL event (motion, buttons, wheel); never consumes it. The window's thread. */
void PlatPointerSdlEvent(const void* sdlEvent);

/** The state in @p out, and clears the counts. The game's thread, once a frame. */
void PlatPointerTake(sPlatPointer* out);

/**
 * Round FCAM (pc/freecam.cpp): the mouse's relative motion (SDL's xrel / yrel, window pixels; y down) and the wheel's
 * steps since the last call, counted apart from PlatPointerTake's (pc/ui's), so the free camera's look and field of
 * view see every event. The game's thread.
 */
void PlatPointerTakeLook(float* dx, float* dy, int* wheel);
/**
 * Round FCAM: @p on 1 asks for the mouse to be captured (SDL's relative mode: hidden, held in the window) while the
 * window has the focus and the console is closed; 0 gives it back. Any thread: the window's thread applies it
 * (PlatPointerPump).
 */
void PlatPointerWantRelative(int on);
/** Round FCAM: the window's thread, once per pump (plat/window): applies PlatPointerWantRelative to @p sdlWindow. */
void PlatPointerPump(void* sdlWindow, int focused);

#ifdef __cplusplus
}
#endif

#endif /* HOST_PLAT_POINTER_H */
