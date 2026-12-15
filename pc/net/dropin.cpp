// pc/net/dropin.cpp: the backcountry Race's drop-in start, an experiment (round HB, 2026-12-15; fork issue #82;
// docs/online/MODES_ONLINE.md section 16.6). Off by default: the descriptor's "dropin 1" turns it on for a Race on the
// backcountry (Happiness, Ruthless, The Throne: locations 14-16) that opens with the helicopter (pc/net/intro.cpp), in
// its first heat; SSX3_NET_DROPIN=1 on the machine that makes the descriptor (a race server's, an offline run's) adds
// the key. Every other start (the gate races, the trick events, the Marathon, Free Ride, later heats, offline modes)
// never reaches this code.
//
// Today (the switch off) the helicopter's drop plays before the load barrier, on each machine at its own pace; the
// riders then line up at the backcountry's gate (the event's restart) and the countdown runs there, its forward / back
// inputs live. With the switch on:
//  - the load barrier is no longer the pre-event state but the helicopter's last script with kLead updates left
//    (PcNetDropInBarrier): every machine waits there (the skip's fast-forward ends there too), then the rest of the
//    drop plays on the race's ticks, the same on every machine;
//  - the countdown is those ticks: 3-2-1 drawn over the drop with the HUD's own digits and beeped (presentation:
//    PcNetDropInDraw, PcNetDropInFrame); the game's countdown (cGFGateState, AIS_Countdown), which follows the drop,
//    is held to what is left of it at each tick's end (PcNetDropInTickEnd: a pure function of the race tick, so a
//    re-simulated tick sets the same), so the gate opens kCountdown ticks after the barrier's release;
//  - the pads are neutral until then (race.cpp's pre-race rule covers the track start and the gate);
//  - at the gate's opening every rider still at the gate (CS_Gate) is put kDropHeight above the snow at its own start
//    spot (where the event's restart stood it: cRider::putAt with the career's backcountry drop-off animation, then
//    in the air as cRider::initAlways starts the career's drop-off: MS_Air, CS_NaturalAir, a takeoff), so the riders
//    drop in (PcNetDropInTick).
// The race's start, the riders' spawn and the countdown are simulation state, the same on every machine (the
// descriptor, the course's data, the race tick); the digits and beeps are presentation only.
#include <string.h>

#define SKIP_ASM 1
#define HOST 1
#include "pc_hook.h"

#include "ai/ai.h"
#include "ai/rider.h"
#include "ai/riderhandler.h"
#include "animation/rideranimbase.h"
#include "fe/ovstatehud.h"
#include "inseq/scriptplayermain.h"
#include "main/game.h"
#include "main/gamestate.h"
#include "main/ssxapp.h"
#include "scripter/nislist.h"
#include "scripter/ssxscriptengine.h"
#include "sound/ssxaudio.h"
#include "ui/uiengine.h"
#include "ui/uistate.h"

#include "../../host/plat/hostlog.h"
#include "race.h"
#include "rollback.h"
#include "sndseam.h"

extern "C" float cRiderMetrix_evTakeoff(void* metrix, int a1, int a2);   // returns float: declared so the x87 result is popped
extern "C" void PcNetDrawCountdown(cOVStateHUD1P* h, int ticksLeft);     // pc/net/notice.cpp
int GetHashValue32(const char* s) __asm__("GetHashValue32__FPc");

namespace {

enum {
    kCountdown = 180,               ///< the countdown's ticks (the game's: cCountdownHandler::OnGainState)
    kLead = 175,                    ///< the drop's updates left at the barrier: its last update is race tick kLead -
                                    ///< 1, the event start's 4 ticks follow, the gate comes at kLead + 4 (measured:
                                    ///< MODES_ONLINE.md 16.6) and opens at kCountdown, the earliest (the gate's
                                    ///< update reads the counter the tick before left)
    kTickSecond = 60                ///< ticks per countdown digit
};

const float kDropHeight = 100.0f;   ///< cm above the snow at the start spot (the career's drop-off: 3,000)

struct State {
    int lastLog;                    ///< the race tick of the last drop log (one per tick)
    int beeped;                     ///< the countdown digit last beeped (presentation)
    int dropTick;                   ///< the tick the riders dropped at, logged once (-1: not yet)
    int landed;                     ///< rider 0's landing after the drop logged
} s = {-1000000, 0, -1, 0};

/** The helicopter's last script's updates left (NIS list 1 playing its last entry), else -1. */
int UpdatesLeft(void)
{
    cSSXScriptEngine* e = ScriptEngine;
    if (!e || e->mPlayingNISList != keNISList_AuxTransition || !e->mpNISLists)
        return -1;
    tNISList& l = e->mpNISLists[keNISList_AuxTransition];
    if (l.mList.GetNumEntries() != 1)
        return -1;
    const tNISListEntry* head = (const tNISListEntry*)l.mList.mBuffer + l.mList.mHeadIndex;
    cScriptPlayerMain* p = e->GetRequestPlayerByReqHandle(head->scriptHandle);
    return p && p->mPlayState >= keScriptPlayState_PlayExecuting ? p->GetNumUpdatesToEndLeft() : -1;
}

/** Puts rider @p r kDropHeight above the snow at its spot, in the air, as the career's backcountry drop-off starts. */
void Drop(cRider* r)
{
    t4Vector pos = r->mPosition;
    const float dir[2] = {r->mMatrix.row[1].x, r->mMatrix.row[1].y};   // its facing (the start spot's direction)
    r->putAt(&pos, dir, kDropHeight, kAID_AirCycle);
    r->setMotionState(MS_Air);
    r->setControlState(CS_NaturalAir);
    (void)cRiderMetrix_evTakeoff(r->mMetrix, 0, 0);
}

} // namespace

/**
 * Whether the loading race's barrier is the drop-in's: the switch's race (PcRaceDropInWanted) in its track start with
 * the helicopter's last script kLead updates or fewer from its end. race.cpp's barrier takes it in place of the
 * pre-event state.
 */
extern "C" int PcNetDropInBarrier(struct cGame* game)
{
    if (!game || game->mCurrentStateID != kGFSM_TrackStart || !PcRaceDropInWanted())
        return 0;
    const int left = UpdatesLeft();
    return left >= 0 && left <= kLead;
}

/**
 * Each tick of a drop-in race (race.cpp's PcRaceTickInput, first runs and re-simulated ticks alike), before the tick's
 * update: at the gate's opening (the barrier's release + kCountdown: cGFGateState::update has just opened it) the
 * riders still at the gate (CS_Gate) are put in the air above their spots instead of launching. A pure function of the
 * tick and the state.
 * @param tick the race tick about to run
 */
extern "C" void PcNetDropInTick(struct cGame* game, int tick)
{
    const int base = PcRaceDropInBase();
    cAI* ai = game ? game->AI : 0;
    if (base < 0 || !ai || base + kCountdown - tick > 0)
        return;
    const int flow = game->mCurrentStateID;
    if (flow != kGFSM_Gate && flow != kGFSM_Riding)
        return;
    int dropped = 0;
    for (int i = 0; i < ai->NumberOfRidersAllocated && i < 6; i++) {
        cRider* r = ai->Riders[i];
        if (r && r->getControlState() == CS_Gate) {
            Drop(r);
            dropped++;
        }
    }
    if (dropped && s.dropTick != tick && !PcRollbackResimulating()) {
        s.dropTick = tick;
        const cRider* r = ai->Riders[0];
        HostLog("race", "drop-in: the gate opens at race tick %d (game flow %d); %d riders dropped %.0f cm above their "
                "spots (rider 0 at %.0f, %.0f, %.0f)", tick, flow, dropped, (double)kDropHeight,
                r ? (double)r->mPosition.x : 0.0, r ? (double)r->mPosition.y : 0.0, r ? (double)r->mPosition.z : 0.0);
    }
}

/**
 * Each tick's end in a drop-in race (pc/hooks.cpp's tick_end, re-simulated ticks too): the game's countdown
 * (cGFGateState, AIS_Countdown), which follows the drop, holds what is left of the drop-in's, so the gate opens at the
 * barrier's release + kCountdown: after tick @p tick the counter is base + kCountdown - 1 - tick (at least 0), as
 * cCountdownHandler::OnUpdate would have left it had the gate come at the release (it also overrides the countdown's
 * first 180, set within the gate's first tick).
 */
extern "C" void PcNetDropInTickEnd(struct cGame* game)
{
    const int base = PcRaceDropInBase();
    cAI* ai = game ? game->AI : 0;
    if (base < 0 || !ai || ai->CurrentAIState != AIS_Countdown)
        return;
    const int left = base + kCountdown - 1 - PcRaceTick();
    ai->CountdownTicksLeft = left > 0 ? left : 0;
}

/**
 * Each game frame of a drop-in race (race.cpp's race_hold; never a re-simulated frame): the countdown's beeps while
 * the drop plays (the gate's own beeps follow it, cGFGateState::update), and the drop's log.
 * @param tick the race tick of the frame (the last tick run)
 */
extern "C" void PcNetDropInFrame(struct cGame* game, int tick)
{
    const int base = PcRaceDropInBase();
    if (base < 0 || !game || !gSSXAudio || tick < base)
        return;
    const int left = base + kCountdown - tick;
    const int digit = (left + kTickSecond - 1) / kTickSecond;     // 3 from 180, 2 from 120, 1 from 60 (the gate's)
    if (game->mCurrentStateID != kGFSM_Gate && game->mCurrentStateID != kGFSM_Riding && left > 0 && digit <= 3
        && digit != s.beeped) {
        s.beeped = digit;
        const int was = PcSndSeamPresentation(1);
        gSSXAudio->CountdownBeep(digit);        // the gate's beep (its music rules: no change here)
        PcSndSeamPresentation(was);
    }
    const cRider* r0 = game->AI ? game->AI->Riders[0] : 0;
    if (s.dropTick >= 0 && !s.landed && r0 && const_cast<cRider*>(r0)->getMotionState() == MS_Ground) {
        s.landed = 1;
        HostLog("race", "drop-in: rider 0 lands at race tick %d, %d ticks after the drop", tick, tick - s.dropTick);
    }
    if (tick - s.lastLog >= 30 && game->mCurrentStateID == kGFSM_TrackStart) {
        s.lastLog = tick;
        HostLog("race", "drop-in: race tick %d, the countdown's %d ticks left, the drop's last script %d updates left",
                tick, left, UpdatesLeft());
    }
}

/**
 * The countdown's digit over the drop (prerace.cpp's game_render_top): the HUD's own 3-2-1 while the helicopter's drop
 * plays (its HUD hidden); from the gate on the HUD draws its own.
 */
extern "C" void PcNetDropInDraw(struct cGame* game)
{
    const int base = PcRaceDropInBase();
    if (base < 0 || !game || !game->UI || game->mCurrentStateID == kGFSM_Gate
        || game->mCurrentStateID == kGFSM_Riding)
        return;
    const int left = base + kCountdown - PcRaceTick();
    if (left <= 0 || left > kCountdown)
        return;
    static int hud;
    if (!hud)
        hud = GetHashValue32("hud");
    cOVStateHUD1P* h = (cOVStateHUD1P*)game->UI->mStateStack.findState(hud);
    if (h)
        PcNetDrawCountdown(h, left);
}

/**
 * Hook countdown_beep (cGFGateState::gainFocus, its first beep): in a drop-in race the gate comes at the end of the
 * countdown (its first beep would sound inside the drop's last second): left out; cGFGateState::update beeps the rest.
 * @return 1 to leave the beep out
 */
extern "C" int PcHook_countdown_beep(int second)
{
    (void)second;
    return PcRaceDropInBase() >= 0;
}

/**
 * Hook nis_skip_prompt (cOVStateHUD1P::onUpdate, a skippable NIS: its "Press X to skip"): after a drop-in race's
 * barrier the helicopter's drop plays on the race's ticks with neutral pads (no skip is taken): no prompt.
 * @return 1 to show no prompt
 */
extern "C" int PcHook_nis_skip_prompt(int unused)
{
    (void)unused;
    return PcRaceDropInBase() >= 0;
}

/** A new race or heat: the presentation's state reset (race.cpp). */
extern "C" void PcNetDropInReset(void)
{
    s.lastLog = -1000000;
    s.beeped = 0;
    s.dropTick = -1;
    s.landed = 0;
}
