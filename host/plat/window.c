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

#include "anyinput.h"
#include "pointer.h"
#include "console.h"
#include "eekernel.h"
#include "hostlog.h"
#include "input.h"
#include "settings.h"
#include "textinput.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <SDL3/SDL.h>
#ifndef SSX3_PRODUCT
#define SSX3_PRODUCT "SSX 3"            // the port's name: tools/pc/host_win32.py PRODUCT through host_build.py
#endif
#define WIN32_LEAN_AND_MEAN
#include <windows.h>                    // round ST: SSX3_WINDOW_MOVELOOP (tests) runs Windows' move loop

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
static volatile int gApplyWanted;   // round O2: the window settings changed (PlatWindowApplySettings)
static int gFocused = 1;            // round O2: the window has the focus (PlatWindowFocused)
static int gFocusAt = -1, gFocusTo; // SSX3_WINDOW_FOCUS: the pump that reports the focus lost / gained
static Uint64 gLastPump, gMaxGap;   // SDL_GetTicksNS of the last pump (or the window's creation); the longest gap
static int gFramePump;              // round ST: PlatWindowPump's own events (not the kernel's vblank pump)
static int gModalGs;                // round ST: a move / resize loop handed main's baton on (HostGsWaitBegin's token)
static Uint64 gModalFrom;           // round ST: when it did
static int gMoveLoopAt = -1, gMoveLoopMs; // SSX3_WINDOW_MOVELOOP (tests): the pump that starts a keyboard move loop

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

// ---- round TP: the Track Packs menu's file dialog (a disc image) ----------------------------------------------------

static volatile int gPickWanted;    // PlatWindowPickFile asked; the pump shows the dialog
static volatile int gPickState;     // 0 none / open, 1 a file chosen, -1 cancelled or failed (read once)
static char gPickTitle[128], gPickFrom[1024], gPickPath[1024];
static const SDL_DialogFileFilter kPickFilters[] = {{"Disc images (.iso, .bin, .cue)", "iso;bin;cue;img"},
                                                    {"All files", "*"}};

/** SDL's dialog answer (any thread): the first file, or the cancel / error. */
static void SDLCALL PickDone(void* userdata, const char* const* files, int filter)
{
    (void)userdata, (void)filter;
    if (files && files[0])
        snprintf(gPickPath, sizeof gPickPath, "%s", files[0]);
    else
        HostLog("window", "file dialog: %s", files ? "cancelled" : SDL_GetError());
    __sync_synchronize();
    gPickState = files && files[0] ? 1 : -1;
}

/** The pump's half: shows the asked dialog, modal for the window (SDL wants its main thread: the window's). */
static void ShowPick(void)
{
    SDL_PropertiesID p = SDL_CreateProperties();
    gPickWanted = 0;
    SDL_SetPointerProperty(p, SDL_PROP_FILE_DIALOG_FILTERS_POINTER, (void*)kPickFilters);
    SDL_SetNumberProperty(p, SDL_PROP_FILE_DIALOG_NFILTERS_NUMBER, 2);
    SDL_SetPointerProperty(p, SDL_PROP_FILE_DIALOG_WINDOW_POINTER, gWindow);
    SDL_SetStringProperty(p, SDL_PROP_FILE_DIALOG_TITLE_STRING, gPickTitle);
    if (gPickFrom[0])
        SDL_SetStringProperty(p, SDL_PROP_FILE_DIALOG_LOCATION_STRING, gPickFrom);
    if ((SDL_GetWindowFlags(gWindow) & SDL_WINDOW_FULLSCREEN) && SDL_GetWindowFullscreenMode(gWindow))
        SDL_SetWindowFullscreen(gWindow, false);    // exclusive fullscreen: the dialog is a desktop window
    SDL_ShowFileDialogWithProperties(SDL_FILEDIALOG_OPENFILE, PickDone, 0, p);
    SDL_DestroyProperties(p);
    HostLog("window", "file dialog: %s", gPickTitle);
}

int PlatWindowPickFile(const char* title, const char* folder)
{
    if (!gWindow || gPickWanted)
        return 0;
    snprintf(gPickTitle, sizeof gPickTitle, "%s", title);
    snprintf(gPickFrom, sizeof gPickFrom, "%s", folder ? folder : "");
    gPickState = 0;
    __sync_synchronize();
    gPickWanted = 1;
    return 1;
}

int PlatWindowPickResult(char* out, int cap)
{
    int st = gPickState;
    if (st == 0)
        return 0;
    __sync_synchronize();
    if (st > 0)
        snprintf(out, cap, "%s", gPickPath);
    gPickState = 0;
    return st;
}

/** Round O2: the settings' window mode: 0 windowed, 1 borderless, 2 exclusive (older files: fullscreen = 1). */
static int SettingMode(void)
{
    const char* m = PlatSetting("window_mode");
    if (!strcmp(m, "windowed"))
        return 0;
    if (!strcmp(m, "exclusive"))
        return 2;
    if (!strcmp(m, "borderless"))
        return 1;
    return PlatSettingInt("fullscreen", 0) ? 1 : 0;
}

/** Round O2: the display of monitor @p index (1-based, SDL's order; else the window's, else the primary). */
static SDL_DisplayID DisplayAt(int index)
{
    int n = 0;
    SDL_DisplayID id = 0;
    SDL_DisplayID* ids = gVideo ? SDL_GetDisplays(&n) : 0;
    if (ids && index >= 1 && index <= n)
        id = ids[index - 1];
    SDL_free(ids);
    if (!id && gWindow)
        id = SDL_GetDisplayForWindow(gWindow);
    if (!id && gVideo)
        id = SDL_GetPrimaryDisplay();
    return id;
}

/** Round O2: the settings' monitor (monitor = N), or the window's / the primary. */
static SDL_DisplayID SettingDisplay(void)
{
    int n = 0, i = PlatSettingInt("monitor", 0);
    SDL_DisplayID* ids = gVideo ? SDL_GetDisplays(&n) : 0;
    SDL_free(ids);
    return i >= 1 && i <= n ? DisplayAt(i) : (gWindow ? SDL_GetDisplayForWindow(gWindow) : DisplayAt(0));
}

/** A mode's size in pixels (SDL gives points and a density). */
static void ModePixels(const SDL_DisplayMode* m, int* w, int* h)
{
    float d = m->pixel_density > 0.0f ? m->pixel_density : 1.0f;
    *w = (int)(m->w * d + 0.5f);
    *h = (int)(m->h * d + 0.5f);
}

/**
 * Round O2: the exclusive mode fullscreen_mode names on @p display: WxH@HZ (the nearest rate), WxH (its highest) or
 * empty / not offered (the desktop's size at its highest). @return 1, or 0 when the display offers none
 */
static int ExclusiveMode(SDL_DisplayID display, SDL_DisplayMode* out)
{
    int w = 0, h = 0, n = 0, best = -1;
    float hz = 0.0f;
    const char* v = PlatSetting("fullscreen_mode");
    SDL_DisplayMode** modes = SDL_GetFullscreenDisplayModes(display, &n);
    const SDL_DisplayMode* desk = SDL_GetDesktopDisplayMode(display);
    if (sscanf(v, "%dx%d@%f", &w, &h, &hz) < 2 || w <= 0 || h <= 0) {
        w = h = 0;
        if (desk)
            ModePixels(desk, &w, &h);
        hz = 0.0f;
    }
    for (int pass = 0; pass < 2 && best < 0; pass++) {
        for (int i = 0; modes && i < n; i++) {
            int mw, mh;
            ModePixels(modes[i], &mw, &mh);
            if (pass == 0 && (mw != w || mh != h))
                continue;           // pass 1: the size is not offered: the largest mode
            if (best < 0 || (hz > 0.0f ? fabsf(modes[i]->refresh_rate - hz) < fabsf(modes[best]->refresh_rate - hz)
                                       : modes[i]->refresh_rate > modes[best]->refresh_rate))
                best = i;
            if (pass == 1)
                break;
        }
    }
    if (best >= 0)
        *out = *modes[best];
    SDL_free(modes);
    return best >= 0;
}

/**
 * Round O2: the window as the settings say (window_mode, window_width / window_height, fullscreen_mode, monitor), on
 * the window's thread. The window leaves fullscreen to move to another monitor.
 */
static void ApplyWindow(void)
{
    int mode = SettingMode();
    SDL_DisplayID display = SettingDisplay();
    SDL_DisplayID now = SDL_GetDisplayForWindow(gWindow);
    int full = (SDL_GetWindowFlags(gWindow) & SDL_WINDOW_FULLSCREEN) != 0;
    gApplyWanted = 0;
    if (display && now && display != now) {
        if (full)
            SDL_SetWindowFullscreen(gWindow, false), SDL_SyncWindow(gWindow);
        SDL_SetWindowPosition(gWindow, (int)SDL_WINDOWPOS_CENTERED_DISPLAY(display),
                              (int)SDL_WINDOWPOS_CENTERED_DISPLAY(display));
        SDL_SyncWindow(gWindow);
    }
    if (mode == 0) {
        int w = PlatSettingInt("window_width", kWindowWidth), h = PlatSettingInt("window_height", kWindowHeight);
        SDL_Rect usable;
        if (w < 64 || h < 64)
            w = kWindowWidth, h = kWindowHeight;
        if (display && SDL_GetDisplayUsableBounds(display, &usable) && usable.w > 0 && usable.h > 0
            && (w > usable.w || h > usable.h)) {
            float k = (float)usable.w / w < (float)usable.h / h ? (float)usable.w / w : (float)usable.h / h;
            w = (int)(w * k), h = (int)(h * k);
        }
        SDL_SetWindowFullscreen(gWindow, false);
        SDL_SyncWindow(gWindow);
        SDL_SetWindowSize(gWindow, w, h);
        SDL_SetWindowPosition(gWindow, (int)SDL_WINDOWPOS_CENTERED_DISPLAY(display),
                              (int)SDL_WINDOWPOS_CENTERED_DISPLAY(display));
        HostLog("window", "windowed %dx%d", w, h);
    } else if (mode == 2) {
        SDL_DisplayMode m;
        if (!ExclusiveMode(display, &m)) {
            HostLog("window", "exclusive fullscreen: the monitor lists no modes: borderless");
            SDL_SetWindowFullscreenMode(gWindow, NULL);
        } else if (!SDL_SetWindowFullscreenMode(gWindow, &m)) {
            HostLog("window", "exclusive fullscreen %dx%d@%.2f failed: %s", m.w, m.h, m.refresh_rate, SDL_GetError());
        } else {
            int pw, ph;
            ModePixels(&m, &pw, &ph);
            HostLog("window", "exclusive fullscreen %dx%d at %.2f Hz", pw, ph, m.refresh_rate);
        }
        SDL_SetWindowFullscreen(gWindow, true);
    } else {
        SDL_SetWindowFullscreenMode(gWindow, NULL);  // borderless: the desktop's mode
        SDL_SetWindowFullscreen(gWindow, true);
        HostLog("window", "borderless fullscreen");
    }
    if (!SDL_SyncWindow(gWindow))
        HostLog("window", "the window's changes did not complete in time (SDL_SyncWindow)");
    const SDL_DisplayMode* cur = SDL_GetCurrentDisplayMode(SDL_GetDisplayForWindow(gWindow));
    int w = 0, h = 0, pw = 0, ph = 0;
    SDL_GetWindowSizeInPixels(gWindow, &pw, &ph);
    if (cur)
        ModePixels(cur, &w, &h);
    HostLog("window", "now: monitor %d (%s) at %dx%d %.2f Hz, the window %dx%d pixels", PlatWindowCurrentDisplay(),
            PlatWindowDisplayName(PlatWindowCurrentDisplay()), w, h, cur ? cur->refresh_rate : 0.0f, pw, ph);
}

void PlatWindowApplySettings(void)
{
    gApplyWanted = 1;
}

/** Round O2: an applier of the window's keys (plat/settings). */
static void WindowKeyChanged(const char* key, const char* value, void* user)
{
    (void)key, (void)value, (void)user;
    PlatWindowApplySettings();
}

int PlatWindowDisplayCount(void)
{
    int n = 0;
    SDL_DisplayID* ids = gVideo ? SDL_GetDisplays(&n) : 0;
    SDL_free(ids);
    return ids ? n : 0;
}

const char* PlatWindowDisplayName(int index)
{
    const char* name = index >= 1 && index <= PlatWindowDisplayCount() ? SDL_GetDisplayName(DisplayAt(index)) : 0;
    return name ? name : "";
}

int PlatWindowDisplayModes(int index, sPlatDisplayMode* out, int max)
{
    int n = 0, count = 0;
    SDL_DisplayMode** modes = gVideo ? SDL_GetFullscreenDisplayModes(DisplayAt(index), &n) : 0;
    for (int i = 0; modes && i < n && count < max; i++) {
        sPlatDisplayMode m;
        ModePixels(modes[i], &m.w, &m.h);
        m.hz = modes[i]->refresh_rate;
        int seen = 0;
        for (int j = 0; j < count && !seen; j++)
            seen = out[j].w == m.w && out[j].h == m.h && fabsf(out[j].hz - m.hz) < 0.01f;
        if (!seen)
            out[count++] = m;
    }
    SDL_free(modes);
    return count;
}

int PlatWindowDesktopMode(int index, sPlatDisplayMode* out)
{
    const SDL_DisplayMode* m = gVideo ? SDL_GetDesktopDisplayMode(DisplayAt(index)) : 0;
    if (!m)
        return 0;
    ModePixels(m, &out->w, &out->h);
    out->hz = m->refresh_rate;
    return 1;
}

int PlatWindowCurrentDisplay(void)
{
    int n = 0, at = 0;
    SDL_DisplayID* ids = gVideo ? SDL_GetDisplays(&n) : 0;
    SDL_DisplayID id = gWindow ? SDL_GetDisplayForWindow(gWindow) : SettingDisplay();
    for (int i = 0; ids && i < n; i++)
        if (ids[i] == id)
            at = i + 1;
    SDL_free(ids);
    return at;
}

int PlatWindowFocused(void)
{
    return gFocused;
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

/**
 * Round ST (fork issue #47): while the user drags the window's edge or title bar Windows runs its own message loop
 * inside main's event pump until the button is released, and SDL sends a live-resize SDL_EVENT_WINDOW_EXPOSED (data1
 * 1) from a timer in it. Main held the baton through it: the game stopped and so did the sound thread (an EE thread),
 * and the device ran dry until the button was released. Seen from the frame's pump (PlatWindowPump), main hands the
 * baton on (HostGsWaitBegin, as while it draws a picture) and takes it back once the loop is over: the game waits, the
 * sound and the loaders run on. The kernel's vblank pump (inside a kernel entry) cannot hand it on: a loop that starts
 * there still holds everything (STALLS.md).
 */
static bool SDLCALL ModalWatch(void* data, SDL_Event* e)
{
    (void)data;
    if (e->type == SDL_EVENT_WINDOW_EXPOSED && e->window.data1 == 1 && gFramePump && !gModalGs
        && SDL_GetCurrentThreadID() == gOwner && (gModalGs = HostGsWaitBegin()) != 0)
        gModalFrom = SDL_GetTicksNS();
    return true;
}

/** SSX3_WINDOW_MOVELOOP (tests): after @p arg ms, Escape for the keyboard move loop (it ends the loop). */
static int SDLCALL MoveLoopEnd(void* arg)
{
    HWND hwnd = (HWND)PlatWindowNativeHandle();
    SDL_Delay((Uint32)(uintptr_t)arg);
    PostMessageA(hwnd, WM_KEYDOWN, VK_ESCAPE, 1);
    return 0;
}

/** SSX3_WINDOW_MOVELOOP=PUMP:MS (tests): Windows' move loop (Alt+Space, Move) from PlatWindowPump, ended after MS. */
static void MoveLoop(void)
{
    HWND hwnd = (HWND)PlatWindowNativeHandle();
    SDL_Thread* t = SDL_CreateThread(MoveLoopEnd, "moveloop", (void*)(uintptr_t)gMoveLoopMs);
    Uint64 t0 = SDL_GetTicksNS();
    HostLog("window", "SSX3_WINDOW_MOVELOOP: a move loop for %d ms", gMoveLoopMs);
    SendMessageA(hwnd, WM_SYSCOMMAND, SC_MOVE, 0);
    HostLog("window", "SSX3_WINDOW_MOVELOOP: the loop took %.1f ms", (SDL_GetTicksNS() - t0) / 1e6);
    SDL_WaitThread(t, 0);
}

/**
 * Round ST (fork issue #47): SDL reads a monitor's fullscreen modes the first time they are asked for (Windows' display
 * settings and DXGI: 0.8 s for the window's monitor on the user's PC) and keeps them; the Graphics Options menu asks
 * for them on main, so the menu's first opening froze the game and starved the sound for that long. The window's
 * monitor's (DisplayAt(0), the menu's) are read here instead, at start (the window is up and the game's loading
 * follows: nothing moves or plays yet). Another monitor's are read when the menu's Monitor row picks it.
 */
static void WarmDisplayModes(void)
{
    int n = 0;
    Uint64 t0 = SDL_GetTicksNS();
    SDL_DisplayMode** modes = SDL_GetFullscreenDisplayModes(DisplayAt(0), &n);
    SDL_free(modes);
    HostLog("window", "the monitor's %d display modes read at start in %.1f ms", n, (SDL_GetTicksNS() - t0) / 1e6);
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
    if (getenv("SSX3_WINDOW_MOVELOOP")
        && sscanf(getenv("SSX3_WINDOW_MOVELOOP"), "%d:%d", &gMoveLoopAt, &gMoveLoopMs) != 2)
        gMoveLoopAt = -1;
    if (getenv("SSX3_WINDOW_FOCUS") && sscanf(getenv("SSX3_WINDOW_FOCUS"), "%d:%d", &gFocusAt, &gFocusTo) != 2)
        gFocusAt = -1;
    if ((gHidden || getenv("SSX3_WINDOW")) && !getenv("SSX3_WINDOW_MODE") && SettingMode() != 0) {
        PlatSettingApply("window_mode", "windowed");     // tests: a window of the size asked (this run only)
        HostLog("window", "window_mode = windowed for this run (SSX3_HIDDEN / SSX3_WINDOW; SSX3_WINDOW_MODE: else)");
    }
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
    gWindow = SDL_CreateWindow(SSX3_PRODUCT, width, height, flags);       // the port's name (round DF)
    if (!gWindow) {
        HostLog("window", "SDL_CreateWindow failed: %s", SDL_GetError());
        return 0;
    }
    // round O2: the window mode and monitor as the settings say (windowed: as created), and live from now on
    if (SettingMode() != 0 || PlatSettingInt("monitor", 0) > 0)
        ApplyWindow();
    WarmDisplayModes();                 // round ST: before the game runs (the Graphics Options menu reads them)
    SDL_AddEventWatch(ModalWatch, 0);   // round ST: a move / resize loop hands main's baton on
    gFocused = gHidden || (SDL_GetWindowFlags(gWindow) & SDL_WINDOW_INPUT_FOCUS) != 0;
    static const char* const kKeys[] = {"window_mode", "window_width", "window_height", "fullscreen_mode", "monitor"};
    for (int i = 0; i < (int)(sizeof kKeys / sizeof kKeys[0]); i++)
        PlatSettingsOnChange(kKeys[i], WindowKeyChanged, 0);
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

// round R1: what the window's thread last read, for other threads (the render thread: SDL's window calls belong to
// the window's thread); single words, read relaxed
static int gCachedWidth, gCachedHeight;
static float gCachedHz;

void PlatWindowPixelSize(int* width, int* height)
{
    *width = *height = 0;
    if (gWindow && gOwner && SDL_GetCurrentThreadID() != gOwner) {
        *width = __atomic_load_n(&gCachedWidth, __ATOMIC_RELAXED);
        *height = __atomic_load_n(&gCachedHeight, __ATOMIC_RELAXED);
        return;
    }
    if (gWindow && !(SDL_GetWindowFlags(gWindow) & SDL_WINDOW_MINIMIZED))
        SDL_GetWindowSizeInPixels(gWindow, width, height);
    __atomic_store_n(&gCachedWidth, *width, __ATOMIC_RELAXED);
    __atomic_store_n(&gCachedHeight, *height, __ATOMIC_RELAXED);
}

float PlatWindowRefreshRate(void)
{
    const SDL_DisplayMode* mode;
    float hz;
    if (!gWindow)
        return 0.0f;
    if (gOwner && SDL_GetCurrentThreadID() != gOwner) {
        __atomic_load(&gCachedHz, &hz, __ATOMIC_RELAXED);
        return hz;
    }
    mode = SDL_GetCurrentDisplayMode(SDL_GetDisplayForWindow(gWindow));
    hz = mode ? mode->refresh_rate : 0.0f;
    __atomic_store(&gCachedHz, &hz, __ATOMIC_RELAXED);
    return hz;
}

/**
 * Alt+Enter: windowed <-> fullscreen (exclusive when window_mode says so, else borderless), for this run; the back end
 * follows the new drawable size.
 */
static void ToggleFullscreen(void)
{
    int on = !(SDL_GetWindowFlags(gWindow) & SDL_WINDOW_FULLSCREEN);
    SDL_DisplayMode m;
    if (on && SettingMode() == 2 && ExclusiveMode(SDL_GetDisplayForWindow(gWindow), &m))
        SDL_SetWindowFullscreenMode(gWindow, &m);
    else if (on)
        SDL_SetWindowFullscreenMode(gWindow, NULL);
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
    if (gApplyWanted)
        ApplyWindow();                  // round O2: a window setting changed
    if (gPickWanted)
        ShowPick();                     // round TP: the Track Packs menu's file dialog
    if (gPumps == gFocusAt) {
        gFocused = gFocusTo != 0;
        HostLog("window", "SSX3_WINDOW_FOCUS: focus %s", gFocused ? "gained" : "lost");
    }
    if (gPumps == gFullscreenAt)
        ToggleFullscreen();
    if (gPumps++ == gResizeAt) {
        HostLog("window", "SSX3_WINDOW_RESIZE: %dx%d", gResizeWidth, gResizeHeight);
        SDL_SetWindowSize(gWindow, gResizeWidth, gResizeHeight);
    }
    PlatConsolePump(gWindow);
    PlatTextPump(gWindow);              // round K4: its script, SDL's text input on while the game's keyboard is up
    gFramePump = 1;                     // round ST: a move / resize loop in here hands main's baton on (ModalWatch)
    if (gPumps - 1 == gMoveLoopAt)
        MoveLoop();
    PumpEvents();
    gFramePump = 0;
    if (gModalGs) {
        HostLog("window", "a move or resize loop held the window for %.0f ms: the game waited, the sound went on",
                (SDL_GetTicksNS() - gModalFrom) / 1e6);
        HostGsWaitEnd(gModalGs);
        gModalGs = 0;
    }
    {
        int w, h;
        PlatWindowPixelSize(&w, &h);    // round R1: the size and refresh rate for the render thread (cached)
        PlatWindowRefreshRate();
    }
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
        if (PlatTextSdlEvent(&e))
            continue;                   // round K4: text typed into the game's on-screen keyboard (plat/textinput)
        if (PlatConsoleSdlEvent(&e, gWindow))
            continue;                   // the console's toggle, and every key while it is open (plat/console)
        PlatAnyInputSdlEvent(&e);       // round T1: a key or a left click for the title (plat/anyinput)
        PlatPointerSdlEvent(&e);        // round UX2: the mouse for pc/ui (plat/pointer)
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
            if (!gHidden)
                gFocused = e.type == SDL_EVENT_WINDOW_FOCUS_GAINED;
            break;
        default:
            break;                  // resize: the back end reads PlatWindowPixelSize each frame
        }
    }
    PlatPointerPump(gWindow, gFocused);     // round FCAM: the free camera's captured mouse (plat/pointer)
    PlatInputSdlUpdate();           // the pads and the keyboard into the players' state (plat/input)
}

#else /* !_WIN32: no window (the Linux host is headless) */

int PlatWindowPickFile(const char* title, const char* folder)
{
    (void)title, (void)folder;
    return 0;
}

int PlatWindowPickResult(char* out, int cap)
{
    (void)out, (void)cap;
    return 0;
}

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

int PlatWindowDisplayCount(void)
{
    return 0;
}

const char* PlatWindowDisplayName(int index)
{
    (void)index;
    return "";
}

int PlatWindowDisplayModes(int index, sPlatDisplayMode* out, int max)
{
    (void)index, (void)out, (void)max;
    return 0;
}

int PlatWindowDesktopMode(int index, sPlatDisplayMode* out)
{
    (void)index, (void)out;
    return 0;
}

int PlatWindowCurrentDisplay(void)
{
    return 0;
}

int PlatWindowFocused(void)
{
    return 1;
}

void PlatWindowApplySettings(void)
{
}

#endif /* _WIN32 */
