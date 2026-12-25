// pc/net/dropin.cpp: the backcountry Race's drop-in start (rounds HB, HB2 and HB3, 2026-12-15; fork issue #82;
// docs/online/MODES_ONLINE.md section 16.6). The descriptor's "dropin 1" turns it on for a Race on the backcountry
// (Happiness, Ruthless, The Throne: locations 14-16) that opens with the helicopter (pc/net/intro.cpp), in its first
// heat: since 0.8.2 the online hub writes it for every backcountry Race whose race server and clients all ride this
// drop-in (tools/online/ssx3hub/races.py dropin_lines); SSX3_NET_DROPIN=1 on the machine that makes the descriptor (a
// race server's, an offline run's) adds the key too. Every other start (the gate races, the trick events, Free Ride,
// offline modes; before round HB4 the Marathon and later heats too) never reaches this code.
//
// Round HB4 (0.8.3): with "dropin 2" (the hub's since 0.8.3, when the race server and every client have this round's
// code) the Race's later heats and the Marathon's runs drop in too:
//  - a later heat (heat 2 or 3) restarts at the event start (cGame::restart): no track start, so no helicopter. Its
//    riders are held in the air above their spots from the restart on (hook rider_reset, each tick's end: the restart's
//    ticks, the barrier's frozen picture under the heat standings), through the gate's own 3-2-1 (its beeps and camera;
//    held to end at the release + kCountdown as heat 1's), and leave the hold at the gate's opening with the same push
//    (PcRaceDropInLater). Replaying the helicopter there would need the track start's NIS from the restart and some
//    15 s more per heat (the helicopter's 742 updates to the barrier, then 175; MODES_ONLINE.md 16.6). Round HB5: as
//    drawn, its countdown looks as heat 1's: no HUD from the release to GO!, heat 1's digits (PcNetDropInRenderViews,
//    PcNetDropInDraw);
//  - a Marathon run (Peak 1, Peak 2, All Peak; one heat) opens with the helicopter's arrival as the career's peak run
//    does on its first visit (pc/net/intro.cpp), the drop of its rider from it: its start is heat 1's drop-in, except
//    that game modes 5 and 6 have no gate (cGFGateState::gainFocus goes straight to riding, a tick before the GO): the
//    hold and the neutral pads run to the GO whatever the flow, its riders are held at their own start points (as
//    cRider::initAlways puts them: no gate offset), and at the GO the HUD's GO! comes as the gate's opening sends it
//    and the drop-in's beeps end with the GO's.
//
// Round DT (0.9.2; fork issue #102): with "dropin 3" (the hub's since 0.9.2, when the race server and every client
// have this round's code) the backcountry's trick event drops in too: the Backcountry Jam and Showoff (the game's
// Rival Points event on path 2, game mode 6, event 5, at Happiness, Ruthless and The Throne), every heat. It has no
// gate and no countdown (as the Marathon's runs: cGFGateState::gainFocus goes straight to riding), so it takes the
// Marathon's way (NoGate): heat 1's barrier in the helicopter's last script, the 3-2-1 over the drop, the riders held
// above their own start points (as cRider::initAlways puts them: no gate offset; a Jam's riders 2-5 on the gate's row
// beside the two spots, pc/net/format.cpp PcNetFormatJamSpawn), the HUD's GO! and the GO's beep at the race tick of a
// Race's gate opening. A later heat holds its riders from the restart as the Race's later heats do; with no gate its
// 3-2-1 is the drop-in's own digits and beeps. The trick event's own rules start at the GO: the riders ride (the AI
// in AIS_Race) from before it, so the event's clock (cAI::EventTimerTick, against cGameModeMan::uiTimeLimit) is held
// at 0 to the GO and runs its full length from there; the pads are neutral to the GO and the riders held, so nothing
// scores before it. A later heat's riders land as heat 1's (Hold restarts their left-the-ground tick at the leave),
// and its song, which the pre-event overlay's close starts at the restart, starts at the GO (hook event_music).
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
//  - from the helicopter's end to the gate's opening every rider is held kDropHeight above the snow at its own start
//    spot, in the air as cRider::initAlways starts the career's backcountry drop-off (the air cycle, MS_Air,
//    CS_NaturalAir, a takeoff): at each tick's end (PcNetDropInTickEnd) and at once when the event start's or the
//    gate's restart stands it at the gate (hook rider_reset), so the gate's stance is never drawn; at the gate's
//    opening the hold ends and the riders fall (round HB2), launched forward at the gate's plain push (round HB3);
//  - as drawn (presentation only) the course's frames before GO! show no UI and the pre-event's paused frames keep
//    the last frame's camera (PcNetDropInRenderViews / Top): one cut from the helicopter to the riders in the air.
// The race's start, the riders' spawn and the countdown are simulation state, the same on every machine (the
// descriptor, the course's data, the race tick); the digits, beeps and the held frames' render are presentation only.
#include <string.h>

#define SKIP_ASM 1
#define HOST 1
#include "pc_hook.h"

#include "ai/ai.h"
#include "ai/airpredictor.h"
#include "ai/rider.h"
#include "ai/riderhandler.h"
#include "animation/rideranimbase.h"
#include "camera/camera.h"
#include "fe/bxloadindicator.h"
#include "fe/ovstatehud.h"
#include "inseq/scriptplayermain.h"
#include "main/game.h"
#include "main/gamestate.h"
#include "main/gameviewman.h"
#include "main/ssxapp.h"
#include "path/pathsys.h"
#include "scripter/nislist.h"
#include "scripter/ssxscriptengine.h"
#include "sound/ssxaudio.h"
#include "ui/uiengine.h"
#include "ui/uistate.h"

#include "../../host/plat/hostlog.h"
#include "marathon.h"
#include "race.h"
#include "rollback.h"
#include "sndseam.h"

// cRiderMetrix::evTakeoff returns a float: declared so, its x87 result is popped (the caller discards it)
extern "C" float cRiderMetrix_evTakeoff(void* metrix, bool a1, bool a2) __asm__("evTakeoff__12cRiderMetrixbT1");
extern "C" void* cPathSys_getStartpoint(void* paths, int type, int arg);
extern char gPaths[];
extern "C" void PcNetDrawCountdown(cOVStateHUD1P* h, int ticksLeft);     // pc/net/notice.cpp
extern "C" int cRenderToggles_m_DisableHUD;     // the debug menu's HUD toggle: cGame::render's UI pass
extern "C" int PcNetMatchHeat(void);            // pc/net/match.cpp
int GetHashValue32(const char* s) __asm__("GetHashValue32__FPc");

namespace {

enum {
    kCountdown = kPcDropInCountdown,    ///< the countdown's ticks (the game's: cCountdownHandler::OnGainState)
    kLead = 175,                    ///< the drop's updates left at the barrier: its last update is race tick kLead -
                                    ///< 1, the event start's 4 ticks follow, the gate comes at kLead + 4 (measured:
                                    ///< MODES_ONLINE.md 16.6) and opens at kCountdown, the earliest (the gate's
                                    ///< update reads the counter the tick before left)
    kTickSecond = 60                ///< ticks per countdown digit
};

const float kDropHeight = 300.0f;   ///< cm above the snow at the start spot (the career's drop-off: 3,000)
const float kLaunch = 555.5555419921875f;   ///< cm/s along the rider's front as the hold ends: the gate's plain
                                            ///< launch (cGateControl::doGateRock's floor, a push without a timed
                                            ///< rock: 20 km/h)
const float kAirTerminal = 3333.33349609375f;   ///< the air predictor's terminal speed at a takeoff
                                                ///< (cAirMotion::gainFocus)

struct State {
    int lastLog;                    ///< the race tick of the last drop log (one per tick)
    int beeped;                     ///< the countdown digit last beeped (presentation; -1 none; round HB4: 0, a
                                    ///< Marathon run's GO)
    int dropTick;                   ///< the tick the riders dropped at, logged once (-1: not yet)
    int landed;                     ///< rider 0's landing after the drop logged
    int holdLogged;                 ///< the hold's start logged
    int song;                       ///< round DT: a later trick heat's song started at its GO
} s = {-1000000, -1, -1, 0, 0, 0};

/**
 * A drop-in race's frames from the helicopter's end to the gate's opening, as drawn (presentation only; between the
 * render hooks game_render_views and game_render_top): no UI (the HUD comes with GO!), and the frames that run no tick
 * (the pre-event's: the game paused) show the camera of the last frame that did.
 */
struct View {
    int hudSaved;                   ///< cRenderToggles_m_DisableHUD as found (-1: not changed this render)
    int swapped;                    ///< the camera's pose fields stand in for this render (put back at the top)
    int have;                       ///< last holds a ticked frame's camera
    cCamera* cam;
    tPose pose, ownPose;            ///< the last ticked frame's; the camera's own this render
    t4Matrix camMat, ownMat;
    t4Vector direction, ownDir;
} v = {-1};        // (the vectors have constructors: they start as zero with the rest of the static)

/**
 * Round DT: whether this drop-in has no gate to open (game modes 4-6 go from the pre-event straight to riding): a
 * Marathon run (round HB4) or the backcountry's trick event (round DT). Its GO is the drop-in's own (NoGateGo), its
 * riders stand at their start points with no gate offset, and its later heats' 3-2-1 is the drop-in's digits and beeps.
 */
bool NoGate(void)
{
    return PcNetMarathonOn() || PcRaceDropInTrick();
}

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

/**
 * Rider @p r's start spot, as cRider::initPath stands it at the gate: its start point (type 1, its AI index; hook
 * freeroam_spawn's pick, as initPath's: riders 2-5 on the backcountry gate's row beside the course's two spots,
 * pc/net/format.cpp PcNetGateSpawn) moved along the start direction by its gate offset. A pure function of the course's
 * data. (Round HB2 took the start point without the hook: the backcountry has two, so riders 1-5 were held on one spot,
 * inside each other, and bumped apart as they landed.) Round HB4: a Marathon run's rider stands at its start point
 * itself (cRider::initAlways's putAtStartpoint for game modes 5 and 6: the same point, no gate offset). Round DT: so
 * does a rider of the backcountry's trick event (game mode 6).
 */
void Spot(cRider* r, t4Vector* pos, float dir[2])
{
    tPathStartpoint* sp = (tPathStartpoint*)cPathSys_getStartpoint(gPaths, 1, r->mAIIndex);
    PcHook_freeroam_spawn(r, &sp);
    const tPathStartpoint* p = sp;
    const float off = NoGate() ? 0.0f : r->getStartGateHorizOffset();
    pos->x = p->Pos.x + p->Dir.x * off;
    pos->y = p->Pos.y + p->Dir.y * off;
    pos->z = p->Pos.z + p->Dir.z * off;
    pos->w = 1.0f;
    dir[0] = p->Dir.x;
    dir[1] = p->Dir.y;
}

/**
 * Holds rider @p r kDropHeight above the snow at its start spot, in the air as the career's backcountry drop-off
 * starts it (cRider::initAlways: the air cycle, MS_Air, CS_NaturalAir, a takeoff): cRider::putAt each held tick (its
 * velocity 0, its pose the air cycle's first, the chase camera snapped behind it), the states and the takeoff when
 * the game has just stood it at the gate (the event start's and the gate's restart). In the hold's last tick
 * (@p leave) the rider also gets the gate's launch as cGateControl::doGateLaunch gives it, its velocity kLaunch along
 * its front (its matrix's row 1, which putAt has just set: the start direction, tilted to the snow below), and its
 * flight starts from there as cAirMotion::gainFocus starts one (the air predictor launched from its position and
 * velocity: the air motion moves the rider along the predictor's path, not by its velocity): the next tick, the gate's
 * opening, it leaves the hold moving forward, a jump onto the slope rather than a fall straight down.
 *
 * Round DT: a later heat of the backcountry's trick event rides (the game flow's Riding) through its hold, so its
 * riders' left-the-ground tick (cGroundMotion::AITickOnLoseFocus, set when the ground motion loses focus) is the
 * restart's, not the GO's as in heat 1 (and in a Race's later heats, held in the gate's countdown, where nothing rides
 * until the GO). cGroundMotion::gainFocus cuts a landing's speed to 0.7 when the rider left the ground 40 ticks ago
 * or less, so heat 1's riders land at 0.7 of their speed and a later heat's at its whole (measured: 1.43 times heat
 * 1's speed at the landing, rel 213). The leave restarts that tick, so a later heat lands as heat 1 does.
 */
void Hold(cRider* r, int leave)
{
    t4Vector pos;
    float dir[2];
    Spot(r, &pos, dir);
    const int lifted = r->getMotionState() == MS_Air && r->getControlState() == CS_NaturalAir;
    const t4Vector front(dir[0], dir[1], 0.0f, 0.0f);
    r->putAt(pos, front, kDropHeight, kAID_AirCycle);
    if (!lifted) {
        r->setMotionState(MS_Air);
        r->setControlState(CS_NaturalAir);
        (void)cRiderMetrix_evTakeoff(r->mMetrix, false, false);
    }
    if (leave) {
        const t4vect& f = r->mMatrix.row[1];
        r->mVelocity.x = f.x * kLaunch;
        r->mVelocity.y = f.y * kLaunch;
        r->mVelocity.z = f.z * kLaunch;
        r->mVelocity.w = 0.0f;
        r->mAirPredictor->startLaunchIntoAir(r->mPosition, r->mVelocity, kAirTerminal);
        if (PcRaceDropInTrick() && PcRaceDropInLater() && r->mRiderHandler)
            static_cast<cGroundMotion*>(r->mRiderHandler)->AITickOnLoseFocus = SSXApp->Game->AI->AITick;
    }
}

/** Whether the helicopter's drop has ended: its NIS list (1) no longer plays (cGFTrackStartState::update's test). */
int DropEnded(void)
{
    return ScriptEngine && ScriptEngine->GetNISListPlayState(keNISList_AuxTransition) == 0;
}

/**
 * Whether the riders are held in the air now: a drop-in race (@p base: its barrier's release) after the helicopter's
 * drop (DropEnded) and before the gate's opening (the race tick @p tick, the last run, before base + kCountdown).
 * Round HB4: a later heat's drop-in (PcRaceDropInLater) from its restart on: its load and barrier too (@p base -1,
 * no race tick yet) and its ticks before the gate's opening.
 */
int Holding(int base, int tick)
{
    if (PcRaceDropInLater())
        return base < 0 || tick < base + kCountdown;
    return base >= 0 && tick >= base && tick < base + kCountdown && DropEnded();
}

/**
 * Round HB4: a Marathon run's GO (game modes 5 and 6 have no gate): the HUD's GO! as cGFGateState::update's opening
 * sends it (the HUD's event 6), at the race tick of a Race's gate opening; simulation side (the UI is rolled back:
 * re-simulated ticks send it again). Round DT: the backcountry's trick event's GO too, every heat.
 */
void NoGateGo(cGame* game)
{
    static int hud;
    if (!hud)
        hud = GetHashValue32("hud");
    cUIState* h = game->UI ? (cUIState*)game->UI->mStateStack.findState(hud) : 0;
    if (h)
        h->handleEvent(6, 0);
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
 * riders, held in the air since the helicopter's end (PcNetDropInTickEnd), fall from here: the drop's log (first runs).
 * @param tick the race tick about to run
 */
extern "C" void PcNetDropInTick(struct cGame* game, int tick)
{
    const int base = PcRaceDropInBase();
    cAI* ai = game ? game->AI : 0;
    if (base < 0 || !ai || tick != base + kCountdown)
        return;
    if (NoGate())
        NoGateGo(game);             // round HB4: a Marathon run's GO! (no gate to send it); round DT: a trick event's
    if (s.dropTick == tick || PcRollbackResimulating())
        return;
    int inAir = 0;
    for (int i = 0; i < ai->NumberOfRidersAllocated && i < 6; i++)
        if (ai->Riders[i] && ai->Riders[i]->getMotionState() == MS_Air)
            inAir++;
    s.dropTick = tick;
    const cRider* r = ai->Riders[0];
    // (the hub's DROPIN_MARK, ssx3hub/server_exe.py, is this line's "riders leave the hold": a race server with it
    // rides round HB3's drop-in)
    HostLog("race", "drop-in: the %s at race tick %d (game flow %d); %d riders leave the hold %.0f cm above "
            "their spots at %.0f cm/s along their fronts (rider 0 at %.0f, %.0f, %.0f, moving %.0f, %.0f, %.0f)",
            PcNetMarathonOn() ? "Marathon run's GO" : PcRaceDropInTrick() ? "trick event's GO" : "gate opens", tick,
            game->mCurrentStateID, inAir,
            (double)kDropHeight, (double)kLaunch, r ? (double)r->mPosition.x : 0.0,
            r ? (double)r->mPosition.y : 0.0, r ? (double)r->mPosition.z : 0.0, r ? (double)r->mVelocity.x : 0.0,
            r ? (double)r->mVelocity.y : 0.0, r ? (double)r->mVelocity.z : 0.0);
}

/**
 * Each tick's end in a drop-in race (pc/hooks.cpp's tick_end, re-simulated ticks too), after the tick's update and
 * before the views and the render:
 *  - the game's countdown (cGFGateState, AIS_Countdown), which follows the drop, holds what is left of the drop-in's,
 *    so the gate opens at the barrier's release + kCountdown: after tick t the counter is base + kCountdown - 1 - t (at
 *    least 0), as cCountdownHandler::OnUpdate would have left it had the gate come at the release (it also overrides
 *    the countdown's first 180, set within the gate's first tick);
 *  - from the helicopter's end to the gate's opening every rider is held in the air above its start spot (Hold): the
 *    event start's and the gate's placements stand the riders at the gate within the tick, and the tick's end lifts
 *    them again before anything is drawn, so the course's first frame after the cut shows them in the air; the
 *    loading mark the event start shows meanwhile (its bit 2) is hidden. A pure function of the tick and the state.
 *  - round DT: the backcountry's trick event has no gate: a later heat rides (the game flow's Riding, the AI's
 *    AIS_Race) from the tick after its restart, 179 ticks before its GO. The event's clock (cAI::EventTimerTick,
 *    against cGameModeMan::uiTimeLimit; cRaceHandler::OnUpdate counts it) stays 0 through the hold, so it counts
 *    from the GO's tick as from heat 1's first riding tick (Hold restarts its landing's tick too).
 */
extern "C" void PcNetDropInTickEnd(struct cGame* game)
{
    const int base = PcRaceDropInBase();
    const int later = PcRaceDropInLater();      // round HB4: a later heat's, from its restart (base -1 until released)
    cAI* ai = game ? game->AI : 0;
    if ((base < 0 && !later) || !ai)
        return;
    const int tick = PcRaceTick();
    if (base >= 0 && ai->CurrentAIState == AIS_Countdown) {
        const int left = base + kCountdown - 1 - tick;
        ai->CountdownTicksLeft = left > 0 ? left : 0;
    }
    if (!Holding(base, tick))
        return;
    // (round HB4: a Marathon run rides from the countdown's last tick, a tick before the GO: held there too)
    const int flow = game->mCurrentStateID;
    if (flow != kGFSM_TrackStart && flow != kGFSM_EventStart && flow != kGFSM_PreEvent && flow != kGFSM_Gate
        && flow != kGFSM_Riding)
        return;
    for (int i = 0; i < ai->NumberOfRidersAllocated && i < 6; i++)
        if (ai->Riders[i])
            Hold(ai->Riders[i], base >= 0 && tick == base + kCountdown - 1);
    const bool trick = PcRaceDropInTrick() != 0;
    if (trick && ai->CurrentAIState == AIS_Race)
        ai->EventTimerTick = 0;     // round DT: the trick event's clock starts at its GO
    if (game->LoadIndicator && !later)
        game->LoadIndicator->Hide(2);
    if (!s.holdLogged && !PcRollbackResimulating()) {
        s.holdLogged = 1;
        // (the hub's DROPIN_TRICK_MARK, ssx3hub/server_exe.py, is heat 1's "the trick event drops in": a race server
        // with it rides round DT's drop-in of the Backcountry Jam and Showoff)
        if (trick && !later)
            HostLog("race", "drop-in: the trick event drops in (round DT): the helicopter's drop ends at race tick %d "
                    "(game flow %d), the riders held %.0f cm above their spots to the GO (race tick %d); the clock, "
                    "scoring and the song from there", tick, flow, (double)kDropHeight, base + kCountdown);
        else if (later)
            HostLog("race", "drop-in: heat %d's riders held %.0f cm above their spots from its restart (game flow %d) "
                    "to the %s", PcNetMatchHeat(), (double)kDropHeight, flow,
                    trick ? "trick event's GO" : "gate's opening");
        else
            HostLog("race", "drop-in: the helicopter's drop ends at race tick %d (game flow %d): the riders held %.0f "
                    "cm above their spots to the %s (race tick %d)", tick, flow, (double)kDropHeight,
                    PcNetMarathonOn() ? "Marathon run's GO" : "gate's opening", base + kCountdown);
    }
}

/**
 * Each game frame of a drop-in race (race.cpp's race_hold; never a re-simulated frame): the countdown's beeps while
 * the drop plays (the gate's own beeps follow it, cGFGateState::update), and the drop's log. Round DT: with no gate
 * (a Marathon run, the backcountry's trick event) the beeps are the drop-in's own to the GO's, every heat.
 * @param tick the race tick of the frame (the last tick run)
 */
extern "C" void PcNetDropInFrame(struct cGame* game, int tick)
{
    const int base = PcRaceDropInBase();
    if (base < 0 || !game || !gSSXAudio || tick < base)
        return;
    const int left = base + kCountdown - tick;
    const int digit = (left + kTickSecond - 1) / kTickSecond;     // 3 from 180, 2 from 120, 1 from 60 (the gate's)
    // round HB4: a later heat's 3-2-1 is the gate's own; a Marathon run has no gate: its digits to the GO's (0) here
    // (round DT: the backcountry's trick event's too, in every heat: no gate beeps its later heats)
    const bool nogate = NoGate();
    const bool own = nogate
                     || (!PcRaceDropInLater() && game->mCurrentStateID != kGFSM_Gate
                         && game->mCurrentStateID != kGFSM_Riding);
    const bool trickLater = PcRaceDropInTrick() && PcRaceDropInLater();
    if (own && left >= (nogate ? 0 : 1) && digit <= 3 && digit != s.beeped) {
        s.beeped = digit;
        const int was = PcSndSeamPresentation(1);
        const int music = gSSXAudio->mRaceMusicOn;
        if (trickLater)                         // round DT: (below)
            gSSXAudio->mRaceMusicOn = 0;
        gSSXAudio->CountdownBeep(digit);        // the gate's beep (its music rules: no change here)
        gSSXAudio->mRaceMusicOn = music;
        PcSndSeamPresentation(was);
    }
    // round DT: a later trick heat's song starts at its GO, as heat 1's (hook event_music left out the overlay's start
    // at the restart). Its beep 1 picks none: with the heat's song ended (mRaceMusicOn set at the last heat's end,
    // pc/net/match.cpp) cSSXAudio::CountdownBeep(1) would start the next one paused for a gate drop it never gets
    if (left <= 0 && !s.song && trickLater) {
        s.song = 1;                             // round DT: the song hook event_music left out at the restart
        const int was = PcSndSeamPresentation(1);
        gSSXAudio->StartEventWithNoStartGate();
        PcSndSeamPresentation(was);
        HostLog("music", "drop-in: heat %d's GO at race tick %d: the event's music starts (cSSXAudio::"
                "StartEventWithNoStartGate, left out at the restart's overlay close)", PcNetMatchHeat(), tick);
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
 * plays (its HUD hidden); from the gate on the HUD draws its own. Round HB5: a later heat's too, through its gate's
 * 3-2-1 (its HUD hidden to GO! as heat 1's: PcNetDropInRenderViews; the gate's beeps stay). Round DT: with no gate (a
 * Marathon run, the backcountry's trick event) to the GO, in the riding flow too.
 */
extern "C" void PcNetDropInDraw(struct cGame* game)
{
    const int base = PcRaceDropInBase();
    const bool gate = game && (game->mCurrentStateID == kGFSM_Gate || game->mCurrentStateID == kGFSM_Riding);
    if (base < 0 || !game || !game->UI || (gate && !PcRaceDropInLater() && !NoGate()))
        return;                     // (round HB4: a Marathon has no gate; round HB5: a later heat's gate HUD hidden)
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
 * The views' render (prerace.cpp's game_render_views) of a drop-in race's frame from the helicopter's end to the gate's
 * opening (Holding, and the opening's own frame), presentation only, put back by PcNetDropInRenderTop:
 *  - no UI (cGame::render's UI pass, as the debug menu's HUD toggle): the HUD comes with GO! (the frame after the
 *    gate's opening, when the HUD shows it), so the cut's first frame (its clock still the helicopter's) and the
 *    pre-event's overlay (a frame or two) are never seen;
 *  - a frame that ran no tick in the pre-event (the game paused: the camera stays where the AI's restart snapped it, at
 *    Hold's putAt) shows the camera of the last frame drawn before it.
 * Round HB5: a later heat (PcRaceDropInLater) from its release to its gate's opening, and the opening's frame, has no
 * UI either, as heat 1 (the user, 2026-12-15: every heat looks the same): its gate's 3-2-1 comes as heat 1's digits
 * (PcNetDropInDraw) and the HUD with GO!. Not before the release: the heat standings and the card (pc/net/match.cpp)
 * are up then, and they close at the release. Its camera stays the gate's (the restart has no helicopter shot to cut
 * from; prerace.cpp's wait camera covers its release).
 */
extern "C" void PcNetDropInRenderViews(struct cGame* game)
{
    const int base = PcRaceDropInBase();
    const int tick = PcRaceTick();
    if (base >= 0 && game && PcRaceDropInLater() && tick <= base + kCountdown) {
        v.hudSaved = cRenderToggles_m_DisableHUD;
        cRenderToggles_m_DisableHUD = 1;
        return;
    }
    if (base < 0 || !game || !game->ViewMan || PcRaceDropInLater()
        || !(Holding(base, tick) || (tick == base + kCountdown && DropEnded())))
        return;
    cCamera* cam = game->ViewMan->PlayerCamera[0];
    if (cam && game->mCurrentStateID != kGFSM_PreEvent) {
        v.pose = cam->Pose;
        v.camMat = cam->CamMat;
        v.direction = cam->Direction;
        v.have = 1;
    } else if (cam && v.have) {
        v.cam = cam;
        v.ownPose = cam->Pose;
        v.ownMat = cam->CamMat;
        v.ownDir = cam->Direction;
        cam->Pose = v.pose;
        cam->CamMat = v.camMat;
        cam->Direction = v.direction;
        v.swapped = 1;
    }
    v.hudSaved = cRenderToggles_m_DisableHUD;
    cRenderToggles_m_DisableHUD = 1;
}

/** The render's end (prerace.cpp's game_render_top): what PcNetDropInRenderViews changed, put back. */
extern "C" void PcNetDropInRenderTop(struct cGame* game)
{
    (void)game;
    if (v.swapped && v.cam) {
        v.cam->Pose = v.ownPose;
        v.cam->CamMat = v.ownMat;
        v.cam->Direction = v.ownDir;
    }
    v.swapped = 0;
    if (v.hudSaved >= 0)
        cRenderToggles_m_DisableHUD = v.hudSaved;
    v.hudSaved = -1;
}

/**
 * Hook countdown_beep (cGFGateState::gainFocus, its first beep): in a drop-in race the gate comes at the end of the
 * countdown (its first beep would sound inside the drop's last second): left out; cGFGateState::update beeps the rest.
 * @return 1 to leave the beep out
 */
extern "C" int PcHook_countdown_beep(int second)
{
    (void)second;
    return PcRaceDropInBase() >= 0 && !PcRaceDropInLater();   // (round HB4: a later heat's gate beeps all three)
}

/**
 * Hook nis_skip_prompt (cOVStateHUD1P::onUpdate, a skippable NIS: its "Press X to skip"): after a drop-in race's
 * barrier the helicopter's drop plays on the race's ticks with neutral pads (no skip is taken): no prompt.
 * @return 1 to show no prompt
 */
extern "C" int PcHook_nis_skip_prompt(int unused)
{
    (void)unused;
    return PcRaceDropInBase() >= 0 && !PcRaceDropInLater();
}

/**
 * Hook event_music (cOVState_MULTI_PREEVENT::onLoseFocus, the pre-event overlay's close: the event's song,
 * cSSXAudio::StartEventWithNoStartGate). Round DT: a later heat of the backcountry's drop-in trick event closes the
 * overlay at its restart, 179 ticks before its GO (heat 1's closes at its GO, after the helicopter): left out there,
 * PcNetDropInFrame starts the song at the GO. A pure function of the race's state (the same in a re-simulation).
 * @return 1 to leave the song's start out
 */
extern "C" int PcHook_event_music(int unused)
{
    (void)unused;
    const int base = PcRaceDropInBase();
    return PcRaceDropInTrick() && PcRaceDropInLater() && (base < 0 || PcRaceTick() < base + kCountdown);
}

/**
 * Hook rider_reset's drop-in part (cRider::initAlways, at its end; pc/hooks.cpp dispatches the hook): the event
 * start's and the gate's restarts (cAI::restart) stand every rider at the gate, the pre-event's in frames that run no
 * tick, so in the hold (Holding) a race rider just reset is held in the air at once, before anything is drawn (a
 * mission rider, if any, is left alone).
 * @param rider the rider just reset
 */
extern "C" void PcNetDropInRiderReset(struct cRider* rider)
{
    const int base = PcRaceDropInBase();
    cGame* game = SSXApp ? SSXApp->Game : 0;
    cAI* ai = game ? game->AI : 0;
    if ((base < 0 && !PcRaceDropInLater()) || !rider || !ai || !Holding(base, PcRaceTick()))
        return;                     // (round HB4: a later heat's restart stands them at the gate before its release)
    for (int i = 0; i < ai->NumberOfRidersAllocated && i < 6; i++)
        if (ai->Riders[i] == rider) {
            Hold(rider, base >= 0 && PcRaceTick() == base + kCountdown - 1);
            return;
        }
}

/** A new race or heat: the presentation's state reset (race.cpp). */
extern "C" void PcNetDropInReset(void)
{
    s.lastLog = -1000000;
    s.beeped = -1;
    s.dropTick = -1;
    s.landed = 0;
    s.holdLogged = 0;
    s.song = 0;
    v.have = 0;
}
