// Host platform layer: plat/pointer, the mouse for the PC's own menus (round UX2; notes/online/UX1.md section 4.2).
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

#ifdef __cplusplus
}
#endif

#endif /* HOST_PLAT_POINTER_H */
