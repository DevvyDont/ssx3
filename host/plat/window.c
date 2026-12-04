// Host platform layer: plat/window, the game window (see window.h). Never compiled by the PS2 build.
#include "window.h"

/** The picture: the larger of the two fits, centred. */
void PlatWindowPictureRect(int width, int height, float aspect, int rect[4])
{
    int w = width, h = height;
    if (aspect <= 0.0f || height <= 0)
        aspect = height > 0 ? (float)width / (float)height : 4.0f / 3.0f;
    if ((float)w > (float)h * aspect + 0.5f)
        w = (int)((float)h * aspect + 0.5f);    // wider than the picture: bars left and right
    else
        h = (int)((float)w / aspect + 0.5f);    // taller: bars top and bottom
    w = w > width ? width : w;
    h = h > height ? height : h;
    rect[0] = (width - w) / 2;
    rect[1] = (height - h) / 2;
    rect[2] = w;
    rect[3] = h;
}

#ifdef _WIN32

#include "console.h"
#include "eekernel.h"
#include "hostlog.h"
#include "input.h"
#include "settings.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <SDL3/SDL.h>

enum {
    kWindowWidth = 1920,            ///< the initial size when the settings give none
    kWindowHeight = 1080
};

static SDL_Window* gWindow;
static SDL_ThreadID gOwner;         // the thread that opened the window (it pumps)
static int gHidden;
static int gPumps;                  // PlatWindowPump calls (frames) so far
static int gResizeAt = -1;          // SSX3_WINDOW_RESIZE: the pump that resizes the window, and to what
static int gResizeWidth, gResizeHeight;
static int gFullscreenAt = -1;      // SSX3_WINDOW_FULLSCREEN: the pump that toggles fullscreen
static int gVideo;                  // SDL video is initialised
static Uint64 gLastPump, gMaxGap;   // SDL_GetTicksNS of the last pump (or the window's creation); the longest gap

enum { kGapReportMs = 250 };        ///< a new longest gap between pumps is logged from this length on

/** "WxH" -> @p w, @p h (both > 0). @return 1, or 0 when @p s is not such a size */
static int ParseSize(const char* s, int* w, int* h)
{
    return s && sscanf(s, "%dx%d", w, h) == 2 && *w > 0 && *h > 0;
}

/** At exit: the longest gap between event pumps (the "Not responding" margin of the run). */
static void ReportGap(void)
{
    HostLog("window", "longest gap between event pumps: %.3f s over %d pumps", gMaxGap / 1e9, gPumps);
}

static void PumpEvents(void);

int PlatWindowInit(void)
{
    if (gVideo)
        return 1;
    if (!SDL_Init(SDL_INIT_VIDEO)) {
        HostLog("window", "SDL_Init(video) failed: %s", SDL_GetError());
        return 0;
    }
    gVideo = 1;
    PlatInputSdlInit();             // gamepads: their events come through this thread's pump
    return 1;
}

int PlatWindowOpen(void)
{
    const char* hidden = getenv("SSX3_HIDDEN");
    const char* resize = getenv("SSX3_WINDOW_RESIZE");
    SDL_WindowFlags flags = SDL_WINDOW_RESIZABLE | SDL_WINDOW_HIGH_PIXEL_DENSITY;
    int width = kWindowWidth, height = kWindowHeight;

    if (gWindow)
        return 1;
    gHidden = hidden && *hidden && *hidden != '0';
    if (gHidden)
        flags |= SDL_WINDOW_HIDDEN;
    width = PlatSettingInt("window_width", kWindowWidth);
    height = PlatSettingInt("window_height", kWindowHeight);
    if (width < 64 || height < 64)
        width = kWindowWidth, height = kWindowHeight;
    if (getenv("SSX3_WINDOW") && !ParseSize(getenv("SSX3_WINDOW"), &width, &height)) {
        HostLog("window", "SSX3_WINDOW=%s: not WxH", getenv("SSX3_WINDOW"));
        width = kWindowWidth, height = kWindowHeight;
    }
    if (resize && (sscanf(resize, "%d:", &gResizeAt) != 1
                   || !ParseSize(strchr(resize, ':') ? strchr(resize, ':') + 1 : 0, &gResizeWidth, &gResizeHeight))) {
        HostLog("window", "SSX3_WINDOW_RESIZE=%s: not FRAME:WxH", resize);
        gResizeAt = -1;
    }
    if (getenv("SSX3_WINDOW_FULLSCREEN"))
        gFullscreenAt = atoi(getenv("SSX3_WINDOW_FULLSCREEN"));
    if (!PlatWindowInit())
        return 0;
    if (!getenv("SSX3_WINDOW")) {       // the settings' size, made to fit the desktop (keeping its shape)
        SDL_Rect usable;
        if (SDL_GetDisplayUsableBounds(SDL_GetPrimaryDisplay(), &usable) && usable.w > 0 && usable.h > 0) {
            int maxW = usable.w * 9 / 10, maxH = usable.h * 9 / 10;
            if (width > maxW || height > maxH) {
                float k = (float)maxW / width < (float)maxH / height ? (float)maxW / width : (float)maxH / height;
                width = (int)(width * k), height = (int)(height * k);
            }
        }
    }
    if (PlatSettingInt("fullscreen", 0))
        flags |= SDL_WINDOW_FULLSCREEN;     // borderless desktop fullscreen (no display mode is set)
    gWindow = SDL_CreateWindow("SSX 3", width, height, flags);
    if (!gWindow) {
        HostLog("window", "SDL_CreateWindow failed: %s", SDL_GetError());
        return 0;
    }
    gOwner = SDL_GetCurrentThreadID();
    gLastPump = SDL_GetTicksNS();
    const char* vblankPump = getenv("SSX3_VBLANK_PUMP");
    if (!vblankPump || *vblankPump != '0')
        HostSetInputPump(PumpEvents);   // round P1: the events again before each vblank's pad sample (TELEMETRY.md)
    atexit(ReportGap);
    HostLog("window", "SDL %d.%d.%d window %dx%d%s", SDL_VERSIONNUM_MAJOR(SDL_GetVersion()),
            SDL_VERSIONNUM_MINOR(SDL_GetVersion()), SDL_VERSIONNUM_MICRO(SDL_GetVersion()), width, height,
            gHidden ? " (hidden: SSX3_HIDDEN)" : "");
    return 1;
}

void* PlatWindowNativeHandle(void)
{
    if (!gWindow)
        return 0;
    return SDL_GetPointerProperty(SDL_GetWindowProperties(gWindow), SDL_PROP_WINDOW_WIN32_HWND_POINTER, NULL);
}

void PlatWindowPixelSize(int* width, int* height)
{
    *width = *height = 0;
    if (gWindow && !(SDL_GetWindowFlags(gWindow) & SDL_WINDOW_MINIMIZED))
        SDL_GetWindowSizeInPixels(gWindow, width, height);
}

/** Alt+Enter: borderless (desktop) fullscreen on or off; the back end follows the new drawable size. */
float PlatWindowRefreshRate(void)
{
    const SDL_DisplayMode* mode;
    if (!gWindow)
        return 0.0f;
    mode = SDL_GetCurrentDisplayMode(SDL_GetDisplayForWindow(gWindow));
    return mode ? mode->refresh_rate : 0.0f;
}

static void ToggleFullscreen(void)
{
    int on = !(SDL_GetWindowFlags(gWindow) & SDL_WINDOW_FULLSCREEN);
    if (!SDL_SetWindowFullscreen(gWindow, on))
        HostLog("window", "fullscreen %s failed: %s", on ? "on" : "off", SDL_GetError());
    else
        HostLog("window", "fullscreen %s", on ? "on" : "off");
}

void PlatWindowPump(void)
{
    if (!gWindow || SDL_GetCurrentThreadID() != gOwner)
        return;
    Uint64 now = SDL_GetTicksNS();
    if (now - gLastPump > gMaxGap) {
        gMaxGap = now - gLastPump;
        if (gMaxGap >= (Uint64)kGapReportMs * 1000000u)
            HostLog("window", "longest gap between event pumps so far: %.2f s (before pump %d)", gMaxGap / 1e9,
                    gPumps);
    }
    gLastPump = now;
    if (gPumps == gFullscreenAt)
        ToggleFullscreen();
    if (gPumps++ == gResizeAt) {
        HostLog("window", "SSX3_WINDOW_RESIZE: %dx%d", gResizeWidth, gResizeHeight);
        SDL_SetWindowSize(gWindow, gResizeWidth, gResizeHeight);
    }
    PlatConsolePump(gWindow);
    PumpEvents();
}

/**
 * The window's events: Alt+Enter, the console's keys, the pads and keyboard (plat/input), closing. PlatWindowPump's
 * second half; round P1: also the kernel's pump before each vblank (HostSetInputPump), so the pad sample sees the
 * inputs since the last frame. Main's thread only (the window's).
 */
static void PumpEvents(void)
{
    SDL_Event e;

    if (!gWindow || SDL_GetCurrentThreadID() != gOwner)
        return;
    while (SDL_PollEvent(&e)) {
        if (e.type == SDL_EVENT_KEY_DOWN && !e.key.repeat && (e.key.key == SDLK_RETURN || e.key.key == SDLK_KP_ENTER)
            && (e.key.mod & SDL_KMOD_ALT)) {
            ToggleFullscreen();             // Alt+Enter: the game does not see it
            continue;
        }
        if (PlatConsoleSdlEvent(&e, gWindow))
            continue;                   // the console's toggle, and every key while it is open (plat/console)
        if (PlatInputSdlEvent(&e))
            continue;
        switch (e.type) {
        case SDL_EVENT_QUIT:
        case SDL_EVENT_WINDOW_CLOSE_REQUESTED:
            HostLog("window", "closed: exiting");
            exit(0);
            break;
        case SDL_EVENT_WINDOW_FOCUS_GAINED:
        case SDL_EVENT_WINDOW_FOCUS_LOST:
            HostLog("window", "focus %s", e.type == SDL_EVENT_WINDOW_FOCUS_GAINED ? "gained" : "lost");
            break;
        default:
            break;                  // resize: the back end reads PlatWindowPixelSize each frame
        }
    }
    PlatInputSdlUpdate();           // the pads and the keyboard into the players' state (plat/input)
}

#else /* !_WIN32: no window (the Linux host is headless) */

int PlatWindowInit(void)
{
    return 0;
}

int PlatWindowOpen(void)
{
    return 0;
}

void* PlatWindowNativeHandle(void)
{
    return 0;
}

void PlatWindowPixelSize(int* width, int* height)
{
    *width = *height = 0;
}

float PlatWindowRefreshRate(void)
{
    return 0.0f;
}

void PlatWindowPump(void)
{
}

#endif /* _WIN32 */
