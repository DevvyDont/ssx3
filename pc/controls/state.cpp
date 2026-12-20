// pc/controls/state.cpp: round C1, the controls' groundwork (docs/port/CONTROLS.md 1.3, 12; state.h). Host build only.
//
// Two hooks:
//  - tick_end (pc/hooks.cpp, every simulated tick, re-simulated ones too, before the rollback's record): each pad
//    port's rider state (PcRiderState: control, motion, rail mode ...) is published, then plat/input's rider-state
//    stamp moves on. Read only: no game state changes, no game code runs.
//  - pad_line (cSSXApp::preUpdate, for each of the two ports, just before cInputPad::update takes the line): the
//    driver. Once per consumed line (port 0 comes first) it evaluates the context (menus or gameplay: Gameplay below)
//    and hands it to plat/input; per port it finds the line's side data (plat/input, by cPadCache's read position),
//    counts the lines consumed late, and runs the filters in order. Round C1 has none: the line passes through
//    untouched, so the game, its replay and the online client get today's line.
//
// SSX3_CONTROLS_TRACE (a test switch): 1 logs each published rider state that changes (the tick, the port, the
// states), each context change, each late line and a summary every 1800 lines; 2 also logs every consumed line in
// gameplay (its pad frame, the rider stamps of its sample and of its consume, and the values held) and checks the
// side data against the line (PlatInputLineCompose of the keys): a difference is logged.
#include <stdio.h>
#include <string.h>

#define SKIP_ASM 1
#define HOST 1
#include "pc_hook.h"
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Weverything"
#include "ai/ai.h"
#include "ai/player.h"
#include "ai/rider.h"
#include "ai/riderhandler.h"
#include "bx/appman.h"
#include "input/padcache.h"
#include "main/game.h"
#include "main/ssxapp.h"
#include "replay/replay.h"
#include "ui/uiengine.h"
#include "ui/uistate.h"
#include "ui/uistatestack.h"
#pragma clang diagnostic pop

#include "../../host/plat/hostlog.h"
#include "../net/race.h"
#include "../net/replayview.h"
#include "../net/rollback.h"
#include "menus.h"
#include "punchguard.h"
#include "kblayer.h"
#include "state.h"

// round C4: punchguard.c's plain copies of the game's states (a negative array size if one differs)
typedef char PcPgControlCheck[(int)kPgCruise == (int)CS_Cruise && (int)kPgBoardPress == (int)CS_BoardPress
                                      && (int)kPgPrewind == (int)CS_Prewind && (int)kPgBump == (int)CS_Bump
                                      && (int)kPgNaturalAir == (int)CS_NaturalAir && (int)kPgSpin == (int)CS_Spin
                                      && (int)kPgRailslide == (int)CS_Railslide
                                      && (int)kPgHandplant == (int)CS_Handplant
                                      && (int)kPgUberGrind == (int)CS_UberGrind && (int)kPgVoid == (int)CS_Void
                                  ? 1 : -1];
typedef char PcPgMotionCheck[(int)kPgGround == (int)MS_Ground && (int)kPgAir == (int)MS_Air
                                     && (int)kPgMotionRail == (int)MS_Railslide
                                 ? 1 : -1];

extern "C" char* getenv(const char* name);     // <stdlib.h> clashes with common.h's ulong (as in pc/net/statehash.cpp)
extern "C" int atoi(const char* s);
extern "C" void exit(int status);
extern void* PadCache;              // the game's cPadCache (input/padcache.h)
extern int cPauseState_Flags;       // main/gameload.cpp: the pause state's flags (0: the game runs on)
extern "C" int cOVStateManager_pauseOverlayActive(void);  // round C2: the pause menu is up (online: over the race)

namespace {

PcRiderState sRider[kPlatInputPlayers];
unsigned sLines;                    // lines consumed (port 0's calls)
unsigned sLate;                     // lines consumed after a tick ran since their sample (port 0's)
unsigned sMismatch;                 // trace 2: side data that did not give the line back
int sContext = kPlatContextMenu;
int sWhy = -1;                      // the reason of the last context (kWhy*), for the trace
int sTrace = -1;                    // SSX3_CONTROLS_TRACE

/** Why the context is what it is (the trace's words). */
enum { kWhyGameplay, kWhyNoGame, kWhyReplayView, kWhyPause, kWhyReplay, kWhyOverlay, kWhyCount };
const char* const kWhyName[kWhyCount] = {"gameplay", "no game running", "replay viewer", "paused", "replay playback",
                                         "overlay"};

const char* const kControlName[CS_Num] = {"Cruise", "BoardPress", "Prewind", "Bump", "NaturalAir", "Spin", "Gate",
                                          "Railslide", "Wipeout", "Reset", "FinishLine", "Handplant", "UberGrind",
                                          "Void"};
const char* const kMotionName[MS_Num] = {"Ground", "Air", "Wipeout", "Static", "Railslide", "Handplant"};

/** Round C3: pc/controls/kblayer.h's rider states (C, no game headers) are the game's eControlState / eMotionState. */
typedef char KbLayerStatesMatch[kPcKbCsCruise == CS_Cruise && kPcKbCsBoardPress == CS_BoardPress
                                && kPcKbCsPrewind == CS_Prewind && kPcKbCsBump == CS_Bump
                                && kPcKbCsNaturalAir == CS_NaturalAir && kPcKbCsSpin == CS_Spin
                                && kPcKbCsGate == CS_Gate && kPcKbCsRailslide == CS_Railslide
                                && kPcKbCsWipeout == CS_Wipeout && kPcKbCsReset == CS_Reset
                                && kPcKbCsFinishLine == CS_FinishLine && kPcKbCsHandplant == CS_Handplant
                                && kPcKbCsUberGrind == CS_UberGrind && kPcKbCsVoid == CS_Void
                                && kPcKbMsGround == MS_Ground && kPcKbMsAir == MS_Air && kPcKbMsWipeout == MS_Wipeout
                                && kPcKbMsStatic == MS_Static && kPcKbMsRailslide == MS_Railslide
                                && kPcKbMsHandplant == MS_Handplant ? 1 : -1];

int Trace()
{
    if (sTrace < 0) {
        const char* e = getenv("SSX3_CONTROLS_TRACE");
        sTrace = e && *e ? atoi(e) : 0;
        if (sTrace)
            HostLog("controls", "SSX3_CONTROLS_TRACE=%d: rider states, contexts and late lines logged", sTrace);
    }
    return sTrace;
}

const char* ControlName(int cs)
{
    return cs >= 0 && cs < CS_Num ? kControlName[cs] : "?";
}

const char* MotionName(int ms)
{
    return ms >= 0 && ms < MS_Num ? kMotionName[ms] : "?";
}

/**
 * The human port @p pad drives at this tick, or 0. In a descriptor race (online) this machine's own slot drives port
 * 0 (pc/net/race.cpp feeds the other slots' pads through the game's ports too, so cPlayer::Pad says nothing there);
 * offline, the human whose pad is the port's device (cAI::InitPlayers binds cPlayer::Pad to PadDevices[ctrl id]).
 */
cPlayer* PlayerOf(cAI* ai, int pad, int* slot)
{
    *slot = -1;
    if (PcRaceActive()) {
        const int own = pad == 0 ? PcRaceOwnSlot() : -1;
        if (own < 0 || own >= cAI::kMaxPlayers || !ai->Players[own])
            return 0;
        *slot = own;
        return ai->Players[own];
    }
    const cPadCache* cache = (const cPadCache*)PadCache;
    if (!cache || pad >= cache->NumPadDevices || !cache->PadDevices[pad])
        return 0;
    for (int k = 0; k < cAI::kMaxPlayers && k < ai->NumberOfPlayersAllocated; k++)
        if (ai->Players[k] && ai->Players[k]->Pad == cache->PadDevices[pad]) {
            *slot = k;
            return ai->Players[k];
        }
    return 0;
}

/** Port @p pad's rider state after the tick @p game has just simulated into @p out. */
void ReadRider(cGame* game, int pad, PcRiderState* out)
{
    memset(out, 0, sizeof *out);
    out->slot = -1;
    cAI* ai = game ? game->AI : 0;
    if (!ai || ai->CurrentAIState <= AIS_GameInit || ai->CurrentAIState >= AIS_Shutdown)
        return;
    int slot;
    cPlayer* player = PlayerOf(ai, pad, &slot);
    if (!player || player->mLoadStep != cRider::kLoadStepDone || !player->mRiderHandler)
        return;
    out->valid = 1;
    out->control = player->mRiderHandler->ControlState;    // cRider::getControlState's field
    out->motion = player->mRiderHandler->MotionState;      // cRider::getMotionState's
    out->railMode = player->RailslideMode;
    out->finished = player->mFinishTime >= 0.0f;
    out->aiState = ai->CurrentAIState;
    out->aiTick = ai->AITick;
    out->slot = slot;
}

/** Trace: a published state that changed. */
void TraceRider(int pad, const PcRiderState* was, const PcRiderState* now)
{
    const int level = Trace();
    if (!level)
        return;
    const int changed = was->valid != now->valid || was->control != now->control || was->motion != now->motion
                        || was->railMode != now->railMode || was->finished != now->finished;
    if (!changed && level < 2)
        return;
    if (!now->valid) {
        if (was->valid)
            HostLog("controls", "stamp %u: p%d no rider", now->stamp, pad + 1);
        return;
    }
    HostLog("controls", "stamp %u AI tick %d: p%d slot %d %s/%s rail %d%s%s%s", now->stamp, now->aiTick, pad + 1,
            now->slot, ControlName(now->control), MotionName(now->motion), now->railMode,
            now->finished ? " finished" : "", PcRollbackResimulating() ? " (re-simulated)" : "",
            changed ? "" : " =");
}

/** A visible state on the game UI's normal stack (overlays and popups; the HUD lives on the explicit one). */
int OverlayUp(cGame* game, unsigned* hash)
{
    cList* list = &game->UI->mStateStack.mStack;
    cListNode* n = list->mStart.mpNext;
    for (int guard = 0; n && n != &list->mEnd && guard < 64; guard++, n = n->mpNext) {
        const cUIState* s = (const cUIState*)n;
        if ((s->mAttrState >> 3) & 1) {    // tAttrState::mVisible
            *hash = (unsigned)s->mHashName;
            return 1;
        }
    }
    return 0;
}

/**
 * The menu-context predicate (CONTROLS.md 3): gameplay while the game module runs a world whose riders the pads
 * drive: not paused (cPauseState_Flags 0: the pause menus and the pre-event screen set it), no visible overlay or
 * popup on the game UI's normal stack (the pause menus, the results and record screens, the career's popups, the
 * dialogs), no replay playing back (the post-race replay viewer: cReplay states 1..9, the game's own test) and no
 * online replay viewer. Everything else is a menu: the front end, the hub, module loads. The pre-race intros, the
 * start gate and the NIS cut scenes are gameplay (their skip is the player's own Cross). Round C2: the online pause
 * menu (over the running race, cPauseState_Flags 0) is a menu too.
 * @param why  out: the kWhy* reason; @p hash out: the overlay's state hash (kWhyOverlay)
 */
int Gameplay(int* why, unsigned* hash)
{
    cGame* game = SSXApp ? SSXApp->Game : 0;
    *hash = 0;
    if (!game || SSXApp->ActiveModule != static_cast<cAppModule*>(game) || !game->AI || !game->UI || !game->Replay) {
        *why = kWhyNoGame;
        return 0;
    }
    if (PcReplayViewOn()) {
        *why = kWhyReplayView;
        return 0;
    }
    if (cPauseState_Flags != 0 || cOVStateManager_pauseOverlayActive()) {
        *why = kWhyPause;           // round C2: online the pause menu opens over the running race (flags 0)
        return 0;
    }
    const int replay = game->Replay->State;
    if (replay != kGameRecording && replay < kPreRace) {
        *why = kWhyReplay;
        return 0;
    }
    if (OverlayUp(game, hash)) {
        *why = kWhyOverlay;
        return 0;
    }
    *why = kWhyGameplay;
    return 1;
}

/** "cross+l1 lx=-1.00" of a line, for the trace. */
void LineText(const float* v, char* buf, int size)
{
    static const char* const kName[kPlatInputValues] = {
        "select", "start", "l3", "r3", "right", "left", "up", "down", "triangle", "circle", "cross", "square",
        "l1", "r1", "l2", "r2", "rsl", "rsr", "rsu", "rsd", "lsl", "lsr", "lsu", "lsd"};
    int n = 0;
    buf[0] = 0;
    for (int i = 0; i < kPlatInputValues && n < size - 24; i++)
        if (v[i] != 0.0f)
            n += snprintf(buf + n, size - n, i < 12 ? "%s%s" : "%s%s=%.2f", n ? " " : "", kName[i], (double)v[i]);
    if (!n)
        snprintf(buf, size, "-");
}

/** Trace 2: does the side data give the line back (the keys' composition)? (Round C2: the menu line is the menus'.) */
void CheckSide(const PcPadLine* pl)
{
    float composed[kPlatInputValues];
    PlatInputLineCompose(pl->side, pl->side->keys, composed);
    const int n = pl->count < kPlatInputValues ? pl->count : kPlatInputValues;
    for (int i = 0; i < n; i++)
        if (composed[i] != pl->values[i]) {
            if (++sMismatch <= 20)
                HostLog("controls", "line %u p%d frame %d: side data differs at value %d: line %.3f, composed %.3f "
                        "(keys %06x)", pl->line, pl->pad + 1, pl->side->frame, i, (double)pl->values[i],
                        (double)composed[i], pl->side->keys);
            return;
        }
}

/**
 * SSX3_INPUT_SELFTEST (a test switch): at the first consumed line, the filters' self-tests run (round C3's keyboard
 * layer), the results are logged and the process ends: exit 0 when every check passed, else 1.
 */
void SelfTest()
{
    static int done;
    if (done)
        return;
    done = 1;
    const char* e = getenv("SSX3_INPUT_SELFTEST");
    if (!e || !*e || !atoi(e))
        return;
    int failed = PcKbLayerSelfTest();   // round C3: the keyboard's Spin layer
    HostLog("controls", "SSX3_INPUT_SELFTEST: %d failed checks: %s", failed, failed ? "FAILED" : "PASSED");
    exit(failed ? 1 : 0);
}

} // namespace

extern "C" const PcRiderState* PcControlsRider(int pad)
{
    static const PcRiderState kNone = {0, 0, 0, 0, 0, 0, 0, -1, 0};
    return pad >= 0 && pad < kPlatInputPlayers ? &sRider[pad] : &kNone;
}

extern "C" void PcControlsCounters(unsigned* lines, unsigned* late)
{
    if (lines)
        *lines = sLines;
    if (late)
        *late = sLate;
}

/**
 * Hook tick_end (pc/hooks.cpp): publishes each port's rider state after the tick, then moves plat/input's stamp on.
 * @param game the game module that has just simulated a tick
 */
extern "C" void PcControlsTickEnd(struct cGame* game)
{
    const unsigned stamp = PlatInputRiderStamp() + 1;
    for (int p = 0; p < kPlatInputPlayers; p++) {
        PcRiderState now;
        ReadRider(game, p, &now);
        now.stamp = stamp;
        TraceRider(p, &sRider[p], &now);
        sRider[p] = now;
    }
    PlatInputRiderTick();
}

/**
 * Hook pad_line (pc/hooks.cpp; cSSXApp::preUpdate): the driver of the consume-time filters (state.h).
 * @param pad     the port (0, then 1)
 * @param count   the line's values (cPadCache::numButtons: 0 with no device in the port)
 * @param values  the line in the pad cache's ring (cPadCache::buttonValues), written in place by the filters
 */
extern "C" void PcControlsPadLine(int pad, int count, float* values)
{
    if (pad < 0 || pad >= kPlatInputPlayers || !values)
        return;
    const int level = Trace();
    SelfTest();
    if (pad == 0) {
        int why;
        unsigned hash;
        sLines++;
        const int context = Gameplay(&why, &hash) ? kPlatContextGameplay : kPlatContextMenu;
        if (level && (context != sContext || why != sWhy)) {
            cGame* game = SSXApp ? SSXApp->Game : 0;
            char state[24] = "";
            if (why == kWhyOverlay)
                snprintf(state, sizeof state, " %08x", hash);
            HostLog("controls", "line %u frame %d: %s (%s%s, game state %d)", sLines, PlatInputFrame(),
                    context == kPlatContextGameplay ? "gameplay" : "menu", kWhyName[why], state,
                    game && SSXApp->ActiveModule == static_cast<cAppModule*>(game) ? game->mCurrentStateID : -1);
        }
        sContext = context;
        sWhy = why;
        PlatInputSetContext(context);
        if (level && sLines % 1800 == 0)
            HostLog("controls", "line %u: %u late (%.2f%%), %u side data differences", sLines, sLate,
                    100.0 * sLate / (sLines ? sLines : 1), sMismatch);
    }
    const cPadCache* cache = (const cPadCache*)PadCache;
    PcPadLine pl;
    pl.pad = pad;
    pl.count = count;
    pl.values = values;
    pl.side = cache ? PlatInputLine((int)cache->CacheReadPos, pad) : 0;
    if (pl.side && !pl.side->valid)
        pl.side = 0;
    pl.rider = PcControlsRider(pad);
    pl.context = sContext;
    pl.late = pl.side && pl.side->stamp != PlatInputRiderStamp();
    pl.line = sLines;
    if (pl.late && pad == 0)
        sLate++;                    // both ports' lines come from one vblank: counted once, at port 0
    if (count <= 0)
        return;
    if (pl.late) {
        if (level && pl.context == kPlatContextGameplay)
            HostLog("controls", "line %u p%d frame %d: late (sampled at stamp %u, consumed at %u)", pl.line, pad + 1,
                    pl.side->frame, pl.side->stamp, PlatInputRiderStamp());
    }
    if (level >= 2 && pl.context == kPlatContextGameplay) {
        char text[200];
        LineText(values, text, sizeof text);
        HostLog("controls", "line %u p%d frame %d stamp %u/%u: %s", pl.line, pad + 1, pl.side ? pl.side->frame : -1,
                pl.side ? pl.side->stamp : 0u, PlatInputRiderStamp(), text);
        if (pl.side)
            CheckSide(&pl);
    }
    // The filters, in this order (CONTROLS.md 1.3, 3, 4.3, 5; state.h's contract). Each round adds its call here.
    // - round C2, the menus (pc/controls/menus.c): in menu context the menu layout's line (pl.side->menu); its idle
    //   (a button held across a context switch reads 0 until released) runs after every filter, below;
    PcControlsMenus(&pl);
    // - round C3, the keyboard's Spin layer (pc/controls/kblayer.c): the keys (pl.side->keys) composed again with
    //   W A S D on the d-pad while the layer is on (PlatInputLineCompose);
    PcControlsKbLayer(&pl);
    // - round C4, the punch guard (pc/controls/punchguard.c): the attack values (12..15) read 0 where a rule says so.
    PcControlsPunchGuard(&pl);
    PcControlsMenusIdle(&pl);       // round C2: last (a filter that composes the line again must not undo it)
}
