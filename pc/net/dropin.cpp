// pc/net/dropin.cpp: the backcountry Race's drop-in start (rounds HB, HB2 and HB3, 2026-12-15; fork issue #82;
// docs/online/MODES_ONLINE.md section 16.6). The descriptor's "dropin 1" turns it on for a Race on the backcountry
// (Happiness, Ruthless, The Throne: locations 14-16) that opens with the helicopter (pc/net/intro.cpp), in its first
// heat: since 0.8.2 the online hub writes it for every backcountry Race whose race server and clients all ride this
// drop-in (tools/online/hub_stub.py, Race.dropin_lines); SSX3_NET_DROPIN=1 on the machine that makes the descriptor (a
// race server's, an offline run's) adds the key too. Every other start (the gate races, the trick events, the
// Marathon, Free Ride, later heats, offline modes) never reaches this code.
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
#include "race.h"
#include "rollback.h"
#include "sndseam.h"

// cRiderMetrix::evTakeoff returns a float: declared so, its x87 result is popped (the caller discards it)
extern "C" float cRiderMetrix_evTakeoff(void* metrix, int a1, int a2);
extern "C" void* cPathSys_getStartpoint(void* paths, int type, int arg);
extern char gPaths[];
extern "C" void PcNetDrawCountdown(cOVStateHUD1P* h, int ticksLeft);     // pc/net/notice.cpp
extern "C" int cRenderToggles_m_DisableHUD;     // the debug menu's HUD toggle: cGame::render's UI pass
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

const float kDropHeight = 300.0f;   ///< cm above the snow at the start spot (the career's drop-off: 3,000)
const float kLaunch = 555.5555419921875f;   ///< cm/s along the rider's front as the hold ends: the gate's plain
                                            ///< launch (cGateControl::doGateRock's floor, a push without a timed
                                            ///< rock: 20 km/h)
const float kAirTerminal = 3333.33349609375f;   ///< the air predictor's terminal speed at a takeoff
                                                ///< (cAirMotion::gainFocus)

struct State {
    int lastLog;                    ///< the race tick of the last drop log (one per tick)
    int beeped;                     ///< the countdown digit last beeped (presentation)
    int dropTick;                   ///< the tick the riders dropped at, logged once (-1: not yet)
    int landed;                     ///< rider 0's landing after the drop logged
    int holdLogged;                 ///< the hold's start logged
} s = {-1000000, 0, -1, 0, 0};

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
} v = {-1, 0, 0, 0, {}, {}, {}, {}, {}, {}};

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
 * inside each other, and bumped apart as they landed.)
 */
void Spot(cRider* r, t4Vector* pos, float dir[2])
{
    tPathStartpoint* sp = (tPathStartpoint*)cPathSys_getStartpoint(gPaths, 1, r->mAIIndex);
    PcHook_freeroam_spawn(r, &sp);
    const tPathStartpoint* p = sp;
    const float off = r->getStartGateHorizOffset();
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
 */
void Hold(cRider* r, int leave)
{
    t4Vector pos;
    float dir[2];
    Spot(r, &pos, dir);
    const int lifted = r->getMotionState() == MS_Air && r->getControlState() == CS_NaturalAir;
    r->putAt(&pos, dir, kDropHeight, kAID_AirCycle);
    if (!lifted) {
        r->setMotionState(MS_Air);
        r->setControlState(CS_NaturalAir);
        (void)cRiderMetrix_evTakeoff(r->mMetrix, 0, 0);
    }
    if (leave) {
        const t4Vector& f = r->mMatrix.row[1];
        r->mVelocity.x = f.x * kLaunch;
        r->mVelocity.y = f.y * kLaunch;
        r->mVelocity.z = f.z * kLaunch;
        r->mVelocity.w = 0.0f;
        r->mAirPredictor->startLaunchIntoAir(r->mPosition, r->mVelocity, kAirTerminal);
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
 */
int Holding(int base, int tick)
{
    return base >= 0 && tick >= base && tick < base + kCountdown && DropEnded();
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
    if (base < 0 || !ai || tick != base + kCountdown || s.dropTick == tick || PcRollbackResimulating())
        return;
    int inAir = 0;
    for (int i = 0; i < ai->NumberOfRidersAllocated && i < 6; i++)
        if (ai->Riders[i] && ai->Riders[i]->getMotionState() == MS_Air)
            inAir++;
    s.dropTick = tick;
    const cRider* r = ai->Riders[0];
    // (the hub's DROPIN_MARK, tools/online/hub_stub.py, is this line's "riders leave the hold": a race server with it
    // rides round HB3's drop-in)
    HostLog("race", "drop-in: the gate opens at race tick %d (game flow %d); %d riders leave the hold %.0f cm above "
            "their spots at %.0f cm/s along their fronts (rider 0 at %.0f, %.0f, %.0f, moving %.0f, %.0f, %.0f)", tick,
            game->mCurrentStateID, inAir, (double)kDropHeight, (double)kLaunch, r ? (double)r->mPosition.x : 0.0,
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
 */
extern "C" void PcNetDropInTickEnd(struct cGame* game)
{
    const int base = PcRaceDropInBase();
    cAI* ai = game ? game->AI : 0;
    if (base < 0 || !ai)
        return;
    const int tick = PcRaceTick();
    if (ai->CurrentAIState == AIS_Countdown) {
        const int left = base + kCountdown - 1 - tick;
        ai->CountdownTicksLeft = left > 0 ? left : 0;
    }
    if (!Holding(base, tick))
        return;
    const int flow = game->mCurrentStateID;
    if (flow != kGFSM_TrackStart && flow != kGFSM_EventStart && flow != kGFSM_PreEvent && flow != kGFSM_Gate)
        return;
    for (int i = 0; i < ai->NumberOfRidersAllocated && i < 6; i++)
        if (ai->Riders[i])
            Hold(ai->Riders[i], tick == base + kCountdown - 1);
    if (game->LoadIndicator)
        game->LoadIndicator->Hide(2);
    if (!s.holdLogged && !PcRollbackResimulating()) {
        s.holdLogged = 1;
        HostLog("race", "drop-in: the helicopter's drop ends at race tick %d (game flow %d): the riders held %.0f cm "
                "above their spots to the gate's opening (race tick %d)", tick, flow, (double)kDropHeight,
                base + kCountdown);
    }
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
 * The views' render (prerace.cpp's game_render_views) of a drop-in race's frame from the helicopter's end to the gate's
 * opening (Holding, and the opening's own frame), presentation only, put back by PcNetDropInRenderTop:
 *  - no UI (cGame::render's UI pass, as the debug menu's HUD toggle): the HUD comes with GO! (the frame after the
 *    gate's opening, when the HUD shows it), so the cut's first frame (its clock still the helicopter's) and the
 *    pre-event's overlay (a frame or two) are never seen;
 *  - a frame that ran no tick in the pre-event (the game paused: the camera stays where the AI's restart snapped it, at
 *    Hold's putAt) shows the camera of the last frame drawn before it.
 */
extern "C" void PcNetDropInRenderViews(struct cGame* game)
{
    const int base = PcRaceDropInBase();
    const int tick = PcRaceTick();
    if (base < 0 || !game || !game->ViewMan || !(Holding(base, tick) || (tick == base + kCountdown && DropEnded())))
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

/**
 * Hook rider_reset (cRider::initAlways, at its end): the event start's and the gate's restarts (cAI::restart) stand
 * every rider at the gate, the pre-event's in frames that run no tick, so in the hold (Holding) a race rider just reset
 * is held in the air at once, before anything is drawn (a mission rider, if any, is left alone).
 * @param rider the rider just reset
 */
extern "C" void PcHook_rider_reset(struct cRider* rider)
{
    const int base = PcRaceDropInBase();
    cGame* game = SSXApp ? SSXApp->Game : 0;
    cAI* ai = game ? game->AI : 0;
    if (base < 0 || !rider || !ai || !Holding(base, PcRaceTick()))
        return;
    for (int i = 0; i < ai->NumberOfRidersAllocated && i < 6; i++)
        if (ai->Riders[i] == rider) {
            Hold(rider, PcRaceTick() == base + kCountdown - 1);
            return;
        }
}

/** A new race or heat: the presentation's state reset (race.cpp). */
extern "C" void PcNetDropInReset(void)
{
    s.lastLog = -1000000;
    s.beeped = 0;
    s.dropTick = -1;
    s.landed = 0;
    s.holdLogged = 0;
    v.have = 0;
}
