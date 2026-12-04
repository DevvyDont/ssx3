// Host platform layer: plat/window, the game window (notes/port/PORT_LAYER.md P3). Never compiled by the PS2 build.
//
// One SDL3 window, opened by the D3D11 back end (host/gfx/d3d11backend.cpp) on the game's main thread at its first
// present, so no window sits unpumped through the boot; that thread then owns it: SDL's event pump runs there, once
// per game frame (the back end's EndFrame, after the present). A new longest gap between pumps from 0.25 s on is
// logged, and the longest at exit (Windows marks a window "Not responding" after about 5 s without one: long loads).
// The window is resizable; the back end shows its picture at the aspect the settings give (PlatWindowPictureRect: 4:3,
// 16:9 or the window's own), scaled to fit with black bars. Alt+Enter toggles borderless fullscreen (SDL's desktop
// fullscreen), as the setting fullscreen = 1 does at start (round S8; plat/settings.h). Closing the window exits the
// process. The pump also feeds plat/input (input.h): SDL's
// gamepad subsystem starts with the video one, gamepad and key events go to PlatInputSdlEvent, and after the events
// PlatInputSdlUpdate reads the pads and the keyboard (so input needs the D3D11 back end's window on Windows; the
// script, SSX3_PAD_SCRIPT, needs neither).
// Before the input sees an event, plat/console (console.h) may take it: the grave key toggles the developer console,
// and while it is open every key and text event is the console's (round C1).
//
// SSX3_HIDDEN=1 keeps the window hidden (automated runs: frames are checked through SSX3_FRAME_DIR, not on screen).
// The initial size is the settings' window_width x window_height (1920 x 1080), made to fit the desktop;
// SSX3_WINDOW=WxH overrides it. SSX3_WINDOW_RESIZE=N:WxH resizes the window at the N-th pump (frame) and
// SSX3_WINDOW_FULLSCREEN=N toggles fullscreen there: tests of those paths without a screen.
// Windows only: on other hosts every function is a stub (PlatWindowOpen returns 0) and SDL is not needed.
#ifndef HOST_PLAT_WINDOW_H
#define HOST_PLAT_WINDOW_H
#ifdef __cplusplus
extern "C" {
#endif

/**
 * Initialises SDL's video subsystem on the calling thread (it becomes SDL's main thread; no window yet).
 * @return 1, or 0 when SDL cannot start (the caller falls back to a headless back end)
 */
int PlatWindowInit(void);

/**
 * Opens the game window on the calling thread, which must be the one that called PlatWindowInit.
 * @return 1, or 0 when the window cannot be created
 */
int PlatWindowOpen(void);

/** The open window's native handle (an HWND), or 0. */
void* PlatWindowNativeHandle(void);

/** The window's drawable size in pixels (0 x 0 when no window is open or it is minimized). */
void PlatWindowPixelSize(int* width, int* height);

/** Round F1: the refresh rate (Hz) of the display the window is on, or 0 when unknown (no window). */
float PlatWindowRefreshRate(void);

/**
 * Handles the window's pending events: a close request exits the process (exit(0): the atexit reports run), resize
 * and focus changes are noted (the back end reads the size each frame). Only the thread that opened the window pumps;
 * calls from another thread return at once.
 */
void PlatWindowPump(void);

/**
 * The rectangle a picture of aspect @p aspect (width / height; 0: the drawable's own) fills in a drawable of @p width x
 * @p height pixels: as large as fits, centred, the rest left for black bars. @p rect receives x, y, width, height.
 */
void PlatWindowPictureRect(int width, int height, float aspect, int rect[4]);

#ifdef __cplusplus
}
#endif
#endif /* HOST_PLAT_WINDOW_H */
