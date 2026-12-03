// Host platform layer: plat/window, the game window (see window.h). Never compiled by the PS2 build.
#include "window.h"

/** The 4:3 picture: x / y scaled from the larger of the two fits, centred (width * 3 vs height * 4). */
void PlatWindowPictureRect(int width, int height, int rect[4])
{
    int w = width, h = height;
    if (w * 3 > h * 4)
        w = h * 4 / 3;              // wider than 4:3: bars left and right
    else
        h = w * 3 / 4;              // taller: bars top and bottom
    rect[0] = (width - w) / 2;
    rect[1] = (height - h) / 2;
    rect[2] = w;
    rect[3] = h;
}

#ifdef _WIN32

#include "hostlog.h"
#include "input.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <SDL3/SDL.h>

enum {
    kWindowWidth = 960,             ///< the initial size: 1.5 x the 640 x 480 4:3 picture
    kWindowHeight = 720
};

static SDL_Window* gWindow;
static SDL_ThreadID gOwner;         // the thread that opened the window (it pumps)
static int gHidden;
static int gPumps;                  // PlatWindowPump calls (frames) so far
static int gResizeAt = -1;          // SSX3_WINDOW_RESIZE: the pump that resizes the window, and to what
static int gResizeWidth, gResizeHeight;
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
    if (getenv("SSX3_WINDOW") && !ParseSize(getenv("SSX3_WINDOW"), &width, &height)) {
        HostLog("window", "SSX3_WINDOW=%s: not WxH", getenv("SSX3_WINDOW"));
        width = kWindowWidth, height = kWindowHeight;
    }
    if (resize && (sscanf(resize, "%d:", &gResizeAt) != 1
                   || !ParseSize(strchr(resize, ':') ? strchr(resize, ':') + 1 : 0, &gResizeWidth, &gResizeHeight))) {
        HostLog("window", "SSX3_WINDOW_RESIZE=%s: not FRAME:WxH", resize);
        gResizeAt = -1;
    }
    if (!PlatWindowInit())
        return 0;
    gWindow = SDL_CreateWindow("SSX 3", width, height, flags);
    if (!gWindow) {
        HostLog("window", "SDL_CreateWindow failed: %s", SDL_GetError());
        return 0;
    }
    gOwner = SDL_GetCurrentThreadID();
    gLastPump = SDL_GetTicksNS();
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

void PlatWindowPump(void)
{
    SDL_Event e;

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
    if (gPumps++ == gResizeAt) {
        HostLog("window", "SSX3_WINDOW_RESIZE: %dx%d", gResizeWidth, gResizeHeight);
        SDL_SetWindowSize(gWindow, gResizeWidth, gResizeHeight);
    }
    while (SDL_PollEvent(&e)) {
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

void PlatWindowPump(void)
{
}

#endif /* _WIN32 */
