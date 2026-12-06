// pc/net/prerace.cpp: the online race's way from the intro to the countdown (round N3G; notes/online/SESSION.md
// section 16). Host build only; inert offline and in races without the intro (desc.intro 0) or a local rider.
//
// The pre-race (the event's opening: the riders' fly-by, 419 ticks of AI states 2-3 on Snow Jam) runs on each machine
// during its load, before the load barrier, so the same number of ticks everywhere (round N3F: the pads are held
// neutral, the game never sees a press). Then each machine waits at the barrier (PreEvent, every frame held whole)
// until the server starts the race: until then the game drew a black screen (the intro's own fade out, cTransitionMan,
// stays where it was, its update held with the frame) for as long as the last machine took to load: the user's "3-7 s
// where it feels like the game is frozen" (ssx3_online.bat starts its bot 10 s after the player).
//
// What is seen now (presentation only; nothing here reaches the simulation):
//  - At the barrier the screen fades in on the start as the game holds it there (the views update on each held frame,
//    each machine its own; the picture is the low shot along the gates the fly-by ends on, the local rider in view)
//    with "WAITING FOR PLAYERS" in the HUD's big text, until the release; the countdown follows. The intro's held
//    fade is not drawn from the barrier until it has run out after the release (hook transition_alpha); a black quad
//    of our own fades out instead (hook game_render_top).
//  - The intro's skip: the player's Cross (read beside the neutral hold: PlatInputNeutralPresses) fades the intro to
//    black over kFadeOutMs; then the rest of the pre-race runs unseen at up to 32 times real time (the vblank rate,
//    cNullGraphicsMan's discard: the catch-up's way) and the barrier's fade-in follows. Every tick of the pre-race
//    still runs: the count at the countdown is the same as without the skip (the harness's "pre-race together").
#define SKIP_ASM 1
#define HOST 1
#include "pc_hook.h"

#include <stdio.h>
#include <string.h>

#include "fe/ovstatehud.h"
#include "main/game.h"
#include "main/gamestate.h"
#include "main/gameviewman.h"
#include "main/ssxapp.h"
#include "render/2drender.h"
#include "render/graphicsman.h"
#include "ui/uiengine.h"

#include "../../host/gfx/nullgraphicsman.h"
#include "../../host/plat/eekernel.h"
#include "../../host/plat/hostlog.h"
#include "../../host/plat/input.h"
#include "race.h"

extern "C" void cGameViewMan_updateAll(void* p);
extern "C" void PcNetDrawBigText(struct cOVStateHUD1P* h, const char* id, const char* fallback, float r, float g,
                                 float b, float a);           // pc/net/notice.cpp
extern c2DRender* sPreG2D __asm__("G2D");
extern cGraphicsMan* sPreGrMan __asm__("GrMan");
extern sDrawState sPreDefaultDrawState __asm__("sDrawState_s_defaultDrawState");
extern t4Matrix sPreIdentity __asm__("t4mat_Identity");
int GetHashValue32(const char* name) __asm__("GetHashValue32__FPc");

namespace {

enum {
    kCross = 0x4000,                ///< the PS2 button word's Cross: the intro's "press X to skip"
    kFadeOutMs = 350,               ///< the skip's fade to black
    kFadeInMs = 700,                ///< the barrier's fade in
    kTextInMs = 400,                ///< the waiting text's fade in, after the picture's
    kAfterMs = 4000                 ///< after the release, the intro's fade stays undrawn this long (it has run out)
};
const double kFastRate = 32.0;      ///< the skipped pre-race's tick rate (HostSetVblankRate's most)

enum Skip { kNone, kFading, kFast, kDone };

struct State {
    int on;                         ///< a descriptor race with the intro and a local rider (PcPreRaceBegin)
    Skip skip;
    unsigned long long skipNs;      ///< the skip's press
    unsigned long long fastNs;      ///< the fast-forward's start
    int fastTicks;                  ///< the pre-race's ticks at the skip (logged)
    int wasDiscarding;              ///< cNullGraphicsMan's discard before the fast-forward (a recovery's freeze)
    int waiting;                    ///< held at the barrier
    unsigned long long waitNs;      ///< the first held frame
    unsigned long long releaseNs;   ///< the barrier's release (0: not yet)
} s;

double MsSince(unsigned long long ns)
{
    return (double)(HostMonotonicNs() - ns) / 1e6;
}

float Clamp01(float v)
{
    return v < 0.0f ? 0.0f : v > 1.0f ? 1.0f : v;
}

/** The fast-forward's end (the barrier reached, or the race left): the rate and the pictures as before. */
void EndFast(const char* why)
{
    if (s.skip != kFast)
        return;
    s.skip = kDone;
    HostSetVblankRate(1.0);
    cNullGraphicsMan::setDiscard(s.wasDiscarding);
    HostLog("race", "intro skipped: the rest of the pre-race ran unseen in %.0f ms (%s)", MsSince(s.fastNs), why);
}

/** The black quad over the whole picture (cFadeScreen::drawFade's draw, any alpha). */
void DrawBlack(float alpha)
{
    if (alpha <= 0.0f || !sPreG2D || !sPreGrMan)
        return;
    cGraphicsMan* gm = sPreGrMan;
    gm->m_pCurrentDrawState[1] = gm->m_pCurrentDrawState[0];
    gm->m_pCurrentDrawState++;
    *gm->m_pCurrentDrawState = sPreDefaultDrawState;
    gm->SetViewportOrthographic(-1.0f, -1.0f, 1.0f, 1.0f, 0.0f, 1.0f, 0, 0);
    gm->SetView1(sPreIdentity);
    gm->m_pCurrentDrawState->m_bitGroups[2] |= 0x3E0;
    gm->m_pCurrentDrawState->m_bitGroups[1] = (gm->m_pCurrentDrawState->m_bitGroups[1] & ~0x1800000) | 0x1000000;
    gm->m_pCurrentDrawState->m_bitGroups[1] &= ~0x300000;
    gm->m_pCurrentDrawState->m_bitGroups[1] &= ~0xFF000;
    float lo[2] = {-1.0f, -1.0f}, hi[2] = {1.0f, 1.0f}, col[4] = {Clamp01(alpha), 0.0f, 0.0f, 0.0f};
    sPreG2D->drawRect4(lo, hi, col, 0.0f);
    gm->m_pCurrentDrawState--;
}

} // namespace

/**
 * A descriptor race's load (pc/net/race.cpp, PcRaceLoad / race_fe): the presentation starts over.
 * @param on 1 with the intro (desc.intro) and a local rider
 */
extern "C" void PcPreRaceBegin(int on)
{
    EndFast("a new load");
    memset(&s, 0, sizeof s);
    s.on = on;
    PlatInputNeutralPresses();      // a press before the race's load skips nothing
}

/**
 * Each frame of the load (race_hold, before the barrier): the intro's skip. A press counts while the event's opening
 * plays (EventStart, its pre-race ticking: @p preTicks > 0); after kFadeOutMs of fading the rest runs fast.
 * @param game     the game module
 * @param preTicks the pre-race's ticks so far
 */
extern "C" void PcPreRaceLoadFrame(struct cGame* game, int preTicks)
{
    unsigned int presses = PlatInputNeutralPresses();
    if (!s.on || !game)
        return;
    if (s.skip == kNone && (presses & kCross) && preTicks > 0 && game->mCurrentStateID == kGFSM_EventStart) {
        s.skip = kFading;
        s.skipNs = HostMonotonicNs();
        s.fastTicks = preTicks;
        HostLog("race", "intro skipped by the player at pre-race tick %d: fading out", preTicks);
    }
    if (s.skip == kFading && MsSince(s.skipNs) >= kFadeOutMs) {
        s.skip = kFast;
        s.fastNs = HostMonotonicNs();
        s.wasDiscarding = cNullGraphicsMan::discarding();
        cNullGraphicsMan::setDiscard(1);
        HostSetVblankRate(kFastRate);
    }
}

/**
 * Each held frame at the barrier (race_hold; the frame's update is skipped whole): the fast-forward ends, and the
 * views update (presentation: never hashed), so the fade-in shows the start.
 * @param game the game module
 */
extern "C" void PcPreRaceHeldFrame(struct cGame* game)
{
    if (!s.on || !game)
        return;
    if (!s.waiting) {
        EndFast("at the barrier");
        s.waiting = 1;
        s.waitNs = HostMonotonicNs();
        HostLog("race", "waiting for players: the start shown");
    }
    if (game->ViewMan)
        cGameViewMan_updateAll(game->ViewMan);
}

/** The barrier's release (race_hold, the start): the countdown is next; the text goes. */
extern "C" void PcPreRaceRelease(void)
{
    EndFast("released");
    if (!s.on || s.releaseNs)
        return;
    s.waiting = 0;
    s.releaseNs = HostMonotonicNs();
}

/** The race left or ended (race.cpp's leave, abort): the rate and the pictures as before. */
extern "C" void PcPreRaceEnd(void)
{
    EndFast("the race was left");
    s.on = 0;
}

/**
 * transition_alpha (cTransitionMan::render, the alpha it draws): from the barrier until kAfterMs after the release,
 * the intro's held fade is not drawn (DrawBlack's fade replaces it); its state, and what it decides, are untouched.
 * @param tm    the view's transition manager (unused)
 * @param alpha the alpha it draws, in and out
 */
extern "C" void PcHook_transition_alpha(struct cTransitionMan* tm, float* alpha)
{
    (void)tm;
    if (s.on && alpha && (s.waiting || (s.releaseNs && MsSince(s.releaseNs) < kAfterMs)))
        *alpha = 0.0f;
}

/**
 * game_render_top (cGame::render, after the UI, before the frame is closed): the skip's fade to black, the barrier's
 * fade in and its "WAITING FOR PLAYERS".
 * @param game the game module
 */
extern "C" void PcHook_game_render_top(struct cGame* game)
{
    if (!s.on || !game)
        return;
    float black = 0.0f;
    if (s.skip == kFading)
        black = (float)(MsSince(s.skipNs) / kFadeOutMs);
    else if (s.skip == kFast)
        black = 1.0f;
    if (s.waiting)
        black = 1.0f - (float)(MsSince(s.waitNs) / kFadeInMs);
    DrawBlack(black);
    if (!s.waiting || !game->UI)
        return;
    static int hud;
    if (!hud)
        hud = GetHashValue32("hud");
    cOVStateHUD1P* h = (cOVStateHUD1P*)game->UI->mStateStack.findState(hud);
    float a = Clamp01((float)((MsSince(s.waitNs) - kFadeInMs * 0.5) / kTextInMs));
    if (h && a > 0.0f)
        PcNetDrawBigText(h, "kT_PCNetWaiting", "WAITING FOR PLAYERS", 1.0f, 1.0f, 1.0f, a);
}
