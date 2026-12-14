// Host platform layer: plat/pointer, the mouse for the PC's own menus (round UX2; pointer.h). Never compiled by the
// PS2 build.
#include "pointer.h"
#include "input.h"
#include "hostlog.h"
#include "console.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifdef _WIN32
#include <SDL3/SDL.h>
#endif

enum { kMaxSteps = 64 };

static volatile int gKnown, gX, gY, gMoved, gPressed, gReleased, gDown, gWheel;
static volatile int gLookX16, gLookY16, gLookWheel;   // round FCAM: relative motion (1/16 pixel) and wheel steps
static volatile int gWantRelative;                      // round FCAM: PlatPointerWantRelative

/** SSX3_POINTER_SCRIPT's steps (pointer.h). */
static struct {
    int frame, x, y, click, wheel;
} gSteps[kMaxSteps];
static int gNumSteps = -1, gNextStep;

static void ParseScript(void)
{
    const char* s = getenv("SSX3_POINTER_SCRIPT");
    gNumSteps = 0;
    while (s && *s && gNumSteps < kMaxSteps) {
        int frame, x, y, n = 0;
        if (sscanf(s, "%d:%d,%d%n", &frame, &x, &y, &n) != 3)
            break;
        gSteps[gNumSteps].frame = frame, gSteps[gNumSteps].x = x, gSteps[gNumSteps].y = y;
        gSteps[gNumSteps].click = gSteps[gNumSteps].wheel = 0;
        s += n;
        while (*s == ',') {
            if (s[1] == 'c')
                gSteps[gNumSteps].click = 1, s += 2;
            else if (s[1] == 'w')
                gSteps[gNumSteps].wheel = (int)strtol(s + 2, (char**)&s, 10);
            else
                break;
        }
        gNumSteps++;
        if (*s == ';')
            s++;
    }
    if (gNumSteps)
        HostLog("input", "SSX3_POINTER_SCRIPT: %d step(s), the first at pad frame %d", gNumSteps, gSteps[0].frame);
}

void PlatPointerSdlEvent(const void* sdlEvent)
{
#ifdef _WIN32
    const SDL_Event* e = (const SDL_Event*)sdlEvent;
    float fx, fy, density = 1.0f;
    SDL_Window* w;
    switch (e->type) {
    case SDL_EVENT_MOUSE_MOTION:
        w = SDL_GetWindowFromID(e->motion.windowID);
        density = w ? SDL_GetWindowPixelDensity(w) : 1.0f;
        fx = e->motion.x * density, fy = e->motion.y * density;
        gX = (int)fx, gY = (int)fy, gKnown = 1;
        __atomic_add_fetch(&gMoved, 1, __ATOMIC_SEQ_CST);
        __atomic_add_fetch(&gLookX16, (int)(e->motion.xrel * 16.0f), __ATOMIC_SEQ_CST);     // round FCAM
        __atomic_add_fetch(&gLookY16, (int)(e->motion.yrel * 16.0f), __ATOMIC_SEQ_CST);
        break;
    case SDL_EVENT_MOUSE_BUTTON_DOWN:
    case SDL_EVENT_MOUSE_BUTTON_UP:
        if (e->button.button != SDL_BUTTON_LEFT)
            break;
        w = SDL_GetWindowFromID(e->button.windowID);
        density = w ? SDL_GetWindowPixelDensity(w) : 1.0f;
        gX = (int)(e->button.x * density), gY = (int)(e->button.y * density), gKnown = 1;
        gDown = e->type == SDL_EVENT_MOUSE_BUTTON_DOWN;
        __atomic_add_fetch(gDown ? &gPressed : &gReleased, 1, __ATOMIC_SEQ_CST);
        break;
    case SDL_EVENT_MOUSE_WHEEL: {
        float y = e->wheel.direction == SDL_MOUSEWHEEL_FLIPPED ? -e->wheel.y : e->wheel.y;
        int steps = y > 0.0f ? (int)(y + 0.5f) : -(int)(-y + 0.5f);
        if (steps == 0)
            steps = y > 0.0f ? 1 : y < 0.0f ? -1 : 0;
        __atomic_add_fetch(&gWheel, steps, __ATOMIC_SEQ_CST);
        __atomic_add_fetch(&gLookWheel, steps, __ATOMIC_SEQ_CST);  // round FCAM
        break;
    }
    default:
        break;
    }
#else
    (void)sdlEvent;
#endif
}

void PlatPointerTake(sPlatPointer* out)
{
    int frame = PlatInputFrame();
    if (gNumSteps < 0)
        ParseScript();
    while (gNextStep < gNumSteps && gSteps[gNextStep].frame <= frame) {
        gX = gSteps[gNextStep].x, gY = gSteps[gNextStep].y, gKnown = 1;
        __atomic_add_fetch(&gMoved, 1, __ATOMIC_SEQ_CST);
        if (gSteps[gNextStep].click) {
            __atomic_add_fetch(&gPressed, 1, __ATOMIC_SEQ_CST);
            __atomic_add_fetch(&gReleased, 1, __ATOMIC_SEQ_CST);
        }
        __atomic_add_fetch(&gWheel, gSteps[gNextStep].wheel, __ATOMIC_SEQ_CST);
        HostLog("input", "pointer script: (%d, %d)%s wheel %d at pad frame %d", gX, gY,
                gSteps[gNextStep].click ? " click" : "", gSteps[gNextStep].wheel, frame);
        gNextStep++;
    }
    out->known = gKnown;
    out->x = gX, out->y = gY;
    out->down = gDown;
    out->moved = __atomic_exchange_n(&gMoved, 0, __ATOMIC_SEQ_CST);
    out->pressed = __atomic_exchange_n(&gPressed, 0, __ATOMIC_SEQ_CST);
    out->released = __atomic_exchange_n(&gReleased, 0, __ATOMIC_SEQ_CST);
    out->wheel = __atomic_exchange_n(&gWheel, 0, __ATOMIC_SEQ_CST);
}

void PlatPointerTakeLook(float* dx, float* dy, int* wheel)
{
    *dx = (float)__atomic_exchange_n(&gLookX16, 0, __ATOMIC_SEQ_CST) / 16.0f;
    *dy = (float)__atomic_exchange_n(&gLookY16, 0, __ATOMIC_SEQ_CST) / 16.0f;
    *wheel = __atomic_exchange_n(&gLookWheel, 0, __ATOMIC_SEQ_CST);
}

void PlatPointerWantRelative(int on)
{
    gWantRelative = on != 0;
}

void PlatPointerPump(void* sdlWindow, int focused)
{
#ifdef _WIN32
    static int sOn;
    int want = gWantRelative && focused && !PlatConsoleIsOpen() && sdlWindow;
    if (want == sOn)
        return;
    if (!SDL_SetWindowRelativeMouseMode((SDL_Window*)sdlWindow, want ? true : false))
        HostLog("input", "free camera: the mouse's relative mode refused (%s)", SDL_GetError());
    sOn = want;
#else
    (void)sdlWindow, (void)focused;
#endif
}
