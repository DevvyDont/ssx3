// Host platform layer: "any input" for the title screen (round T1; anyinput.h, notes/port/TEXT.md). Never compiled
// by the PS2 build.
#include "anyinput.h"
#include "input.h"
#include "hostlog.h"

#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
#include <SDL3/SDL.h>
#endif

enum {
    kButtons = 16,              ///< values 0..15 are buttons (input.h); the sticks (16..23) do not count as presses
    kValueStart = 1,
    kValueCross = 10,
    kHoldSamples = 6,           ///< a press needs about 4 samples held (cInputPad::update ignores 3 after a change)
    kArmSamples = 8,            ///< PlatAnyInputTake keeps the recording on for this many samples
    kMaxClicks = 16
};

static volatile int gRaw;                       // a key or a left click since the last sample (window's thread)
static volatile int gArmUntil = -1;             // the pad frame up to which presses are recorded
static volatile int gPending = -1;              // the player of a recorded press, or -1
static volatile int gHold[kPlatInputPlayers];   // samples left of a held Start
static float gPrev[kPlatInputPlayers][kButtons];    // the previous sample's buttons, before the held Start
static int gClicks[kMaxClicks];                 // SSX3_CLICK_SCRIPT's frames
static int gNumClicks = -1;                     // -1: not parsed yet

/** Parses SSX3_CLICK_SCRIPT (a test hook: frames at which a left click is pushed through SDL's queue). */
static void ParseClicks(void)
{
    const char* s = getenv("SSX3_CLICK_SCRIPT");
    gNumClicks = 0;
    while (s && *s && gNumClicks < kMaxClicks) {
        char* end;
        long frame = strtol(s, &end, 10);
        if (end == s)
            break;
        gClicks[gNumClicks++] = (int)frame;
        s = *end == ',' ? end + 1 : end;
    }
    if (gNumClicks)
        HostLog("input", "SSX3_CLICK_SCRIPT: %d left click(s), the first at pad frame %d", gNumClicks, gClicks[0]);
}

/** SSX3_CLICK_SCRIPT: pushes a left button press and release at the listed pad frames (SDL hosts only). */
static void PushScriptedClicks(int frame)
{
    int i;
    if (gNumClicks < 0)
        ParseClicks();
    for (i = 0; i < gNumClicks; i++) {
        if (gClicks[i] != frame)
            continue;
#ifdef _WIN32
        {
            SDL_Event e;
            memset(&e, 0, sizeof e);
            e.type = SDL_EVENT_MOUSE_BUTTON_DOWN;
            e.button.button = SDL_BUTTON_LEFT;
            e.button.down = true;
            e.button.clicks = 1;
            SDL_PushEvent(&e);
            e.type = SDL_EVENT_MOUSE_BUTTON_UP;
            e.button.down = false;
            SDL_PushEvent(&e);
            HostLog("input", "pad frame %d: scripted left click", frame);
        }
#else
        HostLog("input", "pad frame %d: scripted left click ignored (no SDL on this host)", frame);
#endif
    }
}

void PlatAnyInputSdlEvent(const void* sdlEvent)
{
#ifdef _WIN32
    const SDL_Event* e = (const SDL_Event*)sdlEvent;
    if ((e->type == SDL_EVENT_KEY_DOWN && !e->key.repeat)
        || (e->type == SDL_EVENT_MOUSE_BUTTON_DOWN && e->button.button == SDL_BUTTON_LEFT))
        gRaw = 1;
#else
    (void)sdlEvent;
#endif
}

void PlatAnyInputSample(int player, float* values, int count, int heldBack)
{
    int b, fresh = 0, own = 0;
    if (player < 0 || player >= kPlatInputPlayers || count < kButtons)
        return;
    if (player == 0)
        PushScriptedClicks(PlatInputFrame());
    for (b = 0; b < kButtons; b++) {
        if (values[b] > 0.0f && gPrev[player][b] <= 0.0f) {
            fresh = 1;
            if (b == kValueStart || b == kValueCross)
                own = 1;            // the game's own continue: it takes this one itself
        }
        gPrev[player][b] = values[b];
    }
    if (player == 0 && gRaw) {
        gRaw = 0;                   // a key the map does not use, or a click (a mapped key shows in the values too)
        fresh = 1;
    }
    if (heldBack)
        fresh = own = 0;            // a rebinding's capture (K2's Controls page): the press is the binding's
    if (own)
        gPending = -1;
    else if (fresh && PlatInputFrame() <= gArmUntil && gPending < 0)
        gPending = player;
    if (gHold[player] > 0) {
        gHold[player]--;
        values[kValueStart] = 1.0f;
    }
}

int PlatAnyInputTake(void)
{
    int player = gPending;
    gPending = -1;
    gArmUntil = PlatInputFrame() + kArmSamples;
    return player;
}

void PlatAnyInputPressStart(int player)
{
    if (player >= 0 && player < kPlatInputPlayers)
        gHold[player] = kHoldSamples;
}
