// pc/sitstart.cpp: the sit-down start (round GS1, 2026-12-21: the user's idea, a proof of concept for the user to
// watch and refine; docs/port/RIDER.md section "The sit-down start"). Host build only.
//
// Some starts have no start gate or no countdown and just send the riders off with no warning: every Free Ride
// (Track Packs' standalone free ride, an online or descriptor Free Ride), and the courses with no gate of their own:
// SSX Tricky's Untracked and Trick Tutorial and SSX (2000)'s Untracked (Untracked's Slopestyle is SSX 3's Happiness
// Jam, game mode 6, which skips the gate and its countdown: cGFGateState::gainFocus). Their riders now start sitting
// in the snow, as the career's Big Challenges start (cRider::initForMission: MS_Static, the gate control's kGS_Sit,
// CS_Gate; cGateControl::gainFocus plays kAID_SitCycle), and get up with the game's own get-up (kAID_SitToCruiseFwd;
// cGateControl::doSit, doGetupFromSit: halfway through it the rider is pushed off at the gate's plain 20 km/h):
//  - Free Ride: no countdown; each rider gets up when its player pushes up (the game's own doSit: the gate command's
//    forward axis from that rider's pad, so online each player separately, from the tick's input);
//  - the countdown courses: every rider sits, the countdown runs (in game mode 6 too: hook gate_countdown), each
//    rider's get-up starts on the race clock (the AI's CountdownTicksLeft) and its sequence's time scale is fitted to
//    the ticks left so that it ends on GO!'s first frame (the tick after the riders are let go, AIS_Race), and the
//    rider is held until the let-go (hook gate_getup), then pushed off as the game's get-up pushes.
// The rider is put down at the end of the game's own reset for a new run (hook rider_reset, cRider::initAlways): the
// event's start, a restart, a heat, a Free Ride's finish-zone reset. Simulation state only (the race's mode and course,
// the AI's countdown, the riders' pads), the same on every machine. The career (Conquer the Mountain, offline or
// online) is unchanged.
// Round GS1b: a descriptor race (online, a replay, a kept log's re-run, an SSX3_RACE run) takes the start its
// descriptor names: "sit_start 1" (its race server writes it since GS1b: pc/net/race.h PcRaceSitStartEnv) the sit-down
// start, none the old starts, so a log made before re-runs the race it recorded. SSX3_SIT_START=0 is a test switch:
// the old starts in a race from the menus (Track Packs), and no sit_start in a descriptor made on this machine.
#include <string.h>

#define SKIP_ASM 1
#define HOST 1
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Weverything"
#include "ai/ai.h"
#include "ai/rider.h"
#include "ai/rideranim.h"
#include "ai/riderhandler.h"
#include "animation/animsequencer.h"
#include "animation/rideranimbase.h"
#include "be/beintnewrace.h"
#include "main/game.h"
#include "main/ssxapp.h"
#pragma clang diagnostic pop
#include "pc_hook.h"

#include "../host/plat/hostlog.h"
#include "sitstart.h"
#include "ctm/world.h"
#include "net/freeride.h"
#include "net/race.h"
#include "net/rollback.h"
#include "tracks/tracks.h"

extern "C" char* getenv(const char* name);      // not <stdlib.h>: its ulong clashes with common.h's
extern tBELocationDB cBELibrary_locationDB[];   // the 23 location records (location 22's: the imported world)

namespace {

enum { kSitNone = 0, kSitCountdown = 1, kSitFreeRide = 2 };

/** The courses whose every start but Free Ride's is the countdown start: their worlds' engine names, less the mode's
 *  suffix (_R, _S, _F). */
const char* const kCountdownCourses[] = {"TRK_UNTRACK_", "TRK_TRICK_", "OG_UNTRACK_"};

const float kPush = 555.5555419921875f;     ///< cm/s along the rider's front at GO: the get-up's push
                                            ///< (cGateControl::doGetupFromSit; the gate's plain launch, 20 km/h)
const float kAnimStep = 0.01666666753590107f;  ///< an AI tick's animation step at the rider's time scale 1
                                                ///< (cRiderAnim::onUpdateFWD: the rider's mTimeScale / 60)
/** GO! is first drawn one tick after the riders are let go: the gate state's update sends the HUD its GO event at the
 *  start of the let-go tick's frame, and the HUD draws it from the next tick's frame (measured, round GS1: software
 *  frames, one per tick). The get-up ends on that tick, the rider pushed off one tick before. */
const int kGoDrawLag = 1;
/** The get-up's lead: it starts this many AI ticks before the let-go, so that it plays at its natural speed: 104
 *  steps of 1/60 s to GO!'s first frame, kAID_SitToCruiseFwd's 53 frames at 30 per second (1.733 s; measured, round
 *  GS1). Its scale is fitted to the ticks left each tick (Fit): a get-up of another length ends on GO! too. */
const int kGetupTicks = 102;

struct State {
    int read;                   ///< SSX3_SIT_START / SSX3_SIT_TRACE read
    int off;                    ///< SSX3_SIT_START=0: the old starts (a test switch)
    int trace;                  ///< SSX3_SIT_TRACE=1: rider 0's get-up, tick by tick (a test switch)
    int lastLog[6];             ///< the AI tick of each rider's last sit log (one per start)
    int oldLogged;              ///< PcRaceNumber of the last descriptor race logged as keeping the old start
} s;

void Read()
{
    if (s.read)
        return;
    s.read = 1;
    const char* e = getenv("SSX3_SIT_START");
    s.off = e && !strcmp(e, "0");
    e = getenv("SSX3_SIT_TRACE");
    s.trace = e && !strcmp(e, "1");
    for (int i = 0; i < 6; i++)
        s.lastLog[i] = -1;
    if (s.off)
        HostLog("sitstart", "SSX3_SIT_START=0: the old starts in a race from the menus, and no sit_start in a "
                "descriptor made here (a test switch)");
}

/** 1 when location 22 holds one of kCountdownCourses (an imported course with no gate of its own). */
int CountdownCourse()
{
    if (cBENewRaceInterface_newRace.iLocationIdx != kPcTracksLocation || !PcTracksActive())
        return 0;
    const char* world = cBELibrary_locationDB[kPcTracksLocation].bigfileName;
    for (unsigned int k = 0; k < sizeof kCountdownCourses / sizeof kCountdownCourses[0]; k++)
        if (!strncmp(world, kCountdownCourses[k], strlen(kCountdownCourses[k])))
            return 1;
    return 0;
}

/** The sit-down start this race's mode and course call for: kSitFreeRide, kSitCountdown or kSitNone. */
int Wanted()
{
    if (cBENewRaceInterface_newRace.cGameMode == kGAMEMODE_FREERIDE)
        return (PcFreeRideStandalone() || PcNetFreeRideOn()) && !PcCtmWorldOn() ? kSitFreeRide : kSitNone;
    return CountdownCourse() ? kSitCountdown : kSitNone;
}

/**
 * This race's sit-down start: Wanted's, if the race has it (round GS1b): a descriptor race's sit_start (none: the old
 * starts, a log made before), a race from the menus unless SSX3_SIT_START=0. Simulation state only: the descriptor's
 * line is the same on every machine of the race.
 */
int Mode()
{
    Read();
    if (PcRaceActive() ? PcRaceSitStart() < 1 : s.off)
        return kSitNone;
    return Wanted();
}

/** The race's AI, or 0. */
cAI* Ai()
{
    return SSXApp && SSXApp->Game ? SSXApp->Game->AI : 0;
}

/** The slot of @p r among the race's riders (0-5), or -1 (a mission rider, an actor, the podium's cast). */
int Slot(const cRider* r)
{
    cAI* ai = Ai();
    for (int i = 0; ai && r && i < ai->NumberOfRidersAllocated && i < 6; i++)
        if (ai->Riders[i] == r)
            return i;
    return -1;
}

/** The get-up's sequence (anim sequencer 2's newest) while it plays kAID_SitToCruiseFwd, else 0. */
cAnimSequence* GetupSequence(cRider* r)
{
    if (!r->mRiderAnim || r->mRiderAnim->getCurrentAnimID(2) != kAID_SitToCruiseFwd)
        return 0;
    return r->mRiderAnim->getCurrentAnimSequence(2);
}

/**
 * The AI ticks from now (this tick's rider update) to the one in which the riders are let go: 0 once the AI races
 * (AIS_Race), else the countdown's ticks left and one (the countdown handler, run before the riders each tick, shows
 * 0 on the last countdown tick and sets AIS_Race on the next). -1 before the countdown.
 */
int TicksToGo(const cAI* ai)
{
    if (ai->CurrentAIState == AIS_Race)
        return 0;
    if (ai->CurrentAIState == AIS_Countdown)
        return ai->CountdownTicksLeft + 1;
    return -1;
}

/**
 * Fits the get-up's time scale so that it ends on the tick of GO!'s first frame (@p ticks to the let-go, and
 * kGoDrawLag): the time left in it over the steps left, each tick (the sequence's own scale: cAnimSequence::
 * updateSubAnim multiplies the rider's step by it). This tick's step is one of them: the animation's pass runs after
 * the control's.
 */
void Fit(cRider* r, cAnimSequence* seq, int ticks)
{
    const tSubAnim& sub = seq->SubAnims[0];
    const float left = sub.TotalTime - sub.Time;
    const float step = r->mTimeScale * sub.TimeScale * kAnimStep;   // the sequence's step at its own scale 1
    // a hair over the even share, so float rounding never leaves the last step short of the end (ending a tick late)
    const float steps = (float)(ticks + kGoDrawLag + 1);
    seq->TimeScale = left > 0.0f && step > 0.0f ? left / (steps * step) * 1.0001f : 1.0f;
}

void Trace(cRider* r, const char* what)
{
    cAI* ai = Ai();
    if (!s.trace || !ai || PcRollbackResimulating() || Slot(r) != 0)
        return;
    cAnimSequence* seq = r->mRiderAnim ? r->mRiderAnim->getCurrentAnimSequence(2) : 0;
    HostLog("sitstart", "AI tick %d: %s: AI state %d, countdown %d, gate state %d, motion %d, control %d, anim %d, "
            "time %.4f of %.4f (scale %.4f)", ai->AITick, what, ai->CurrentAIState, ai->CountdownTicksLeft,
            r->mRiderHandler->GateState, r->getMotionState(), r->getControlState(), r->mRiderAnim->getCurrentAnimID(2),
            seq ? (double)seq->SubAnims[0].Time : -1.0, seq ? (double)seq->SubAnims[0].TotalTime : -1.0,
            seq ? (double)seq->TimeScale : -1.0);
}

} // namespace

/**
 * The end of cRider::initAlways (hook rider_reset; pc/hooks.cpp): a race rider just reset for a new run sits down at
 * its start (the sit-down start's courses and Free Ride), as cRider::initForMission sits a Big Challenge's rider: the
 * gate control's sit (its gain of focus plays the sit cycle), static, no speed.
 * @param rider the rider just reset
 */
extern "C" void PcSitStartRiderReset(struct cRider* rider)
{
    const int mode = Mode();
    cRider* r = rider;
    const int slot = Slot(r);
    if (!mode && slot >= 0 && PcRaceActive() && !PcRaceSitStart() && s.oldLogged != PcRaceNumber() && Wanted()
        && !PcRollbackResimulating()) {
        s.oldLogged = PcRaceNumber();   // (once a race: the descriptor without the line, a log made before GS1b)
        HostLog("sitstart", "the old start (the race's descriptor has no sit_start: made before round GS1b, or with "
                "SSX3_SIT_START=0)");
    }
    if (!mode || slot < 0 || !r->mRiderHandler || !r->mRiderAnim)
        return;
    r->setControlState(CS_Void);
    r->setMotionState(MS_Static);
    r->mRiderHandler->GateState = cGateControlState::kGS_Sit;
    r->setControlState(CS_Gate);
    r->mVelocity.x = r->mVelocity.y = r->mVelocity.z = 0.0f;
    cAI* ai = Ai();
    const int tick = ai ? ai->AITick : 0;
    if (!PcRollbackResimulating() && s.lastLog[slot] != tick) {
        s.lastLog[slot] = tick;
        HostLog("sitstart", "AI tick %d: rider %d sits at its start (%s)", tick, slot,
                mode == kSitFreeRide ? "Free Ride: it gets up when its player pushes up"
                                     : "the countdown: it gets up to be ready at GO");
    }
}

extern "C" int PcSitStartWaiting(const struct cRider* rider)
{
    cRider* r = const_cast<cRider*>(rider);
    return r && Mode() == kSitFreeRide && Slot(r) >= 0 && r->mRiderHandler && r->getMotionState() == MS_Static
           && r->getControlState() == CS_Gate && r->mRiderHandler->GateState == cGateControlState::kGS_Sit;
}

/**
 * Hook gate_sit (cGateControl::doSit, the sitting rider's tick): no speed while sitting, its sit cycle playing (an
 * online finish zone's reset stops it). Free Ride: then the game's own (the player's push up gets the rider up). The
 * countdown start: the pad is not read; the get-up starts kGetupTicks before the let-go, its time scale fitted to the
 * ticks left (Fit).
 * @param rider the sitting rider
 * @return 1 (handled) in the countdown start, else 0
 */
extern "C" int PcHook_gate_sit(struct cRider* rider)
{
    const int mode = Mode();
    cRider* r = rider;
    cAI* ai = Ai();
    if (!mode || !r || !r->mRiderAnim)
        return 0;
    // an online finish zone's reset (pc/net/freeride.cpp) places the rider after initAlways sat it: the placement's
    // cleanupAfterPutAt pushed it and stopped the current animation, the sit cycle
    r->mVelocity.x = r->mVelocity.y = r->mVelocity.z = 0.0f;
    cAnimSequence* cycle = r->mRiderAnim->getCurrentAnimSequence(2);
    if (cycle && cycle->TimeScale == 0.0f && r->mRiderAnim->getCurrentAnimID(2) == kAID_SitCycle)
        cycle->TimeScale = 1.0f;
    if (mode != kSitCountdown || !ai)
        return 0;
    const int ticks = TicksToGo(ai);
    if (ticks < 0)
        return 1;                   // (the event start's ticks before the countdown: sitting)
    if (ticks > kGetupTicks)
        return 1;
    r->mRiderAnim->play(kAID_SitToCruiseFwd, 0, -1.0f);
    r->mRiderHandler->GateState = cGateControlState::kGS_GetupFromSit;
    if (cAnimSequence* seq = GetupSequence(r))
        Fit(r, seq, ticks);
    Trace(r, "the get-up starts");
    if (!PcRollbackResimulating())
        HostLog("sitstart", "AI tick %d: rider %d gets up, %d tick(s) before GO", ai->AITick, Slot(r), ticks);
    return 1;
}

/**
 * Hook gate_getup (cGateControl::doGetupFromSit, the rider getting up). The countdown start: held (static, its get-up
 * playing, its time scale fitted each tick) until the riders are let go, then pushed off along its front as the game's
 * get-up pushes it (MS_Ground); the game's own code then ends the get-up (CS_Cruise once its animation is over).
 * Free Ride: the game's own (logged: the get-up's first tick, the push at its halfway).
 * @param rider the rider getting up
 * @return 1 (handled) while the countdown start holds it, else 0
 */
extern "C" int PcHook_gate_getup(struct cRider* rider)
{
    cRider* r = rider;
    cAI* ai = Ai();
    const int mode = Mode();
    if (mode == kSitFreeRide && r && ai && r->getMotionState() == MS_Static && !PcRollbackResimulating()) {
        const cAnimSequence* seq = GetupSequence(r);
        const float at = seq ? seq->SubAnims[0].Time / seq->SubAnims[0].TotalTime : -1.0f;
        if (seq && seq->SubAnims[0].Time <= 1.5f * kAnimStep * r->mTimeScale)
            HostLog("sitstart", "AI tick %d: rider %d gets up (its player pushed up)", ai->AITick, Slot(r));
        else if (seq && at > 0.5f)
            HostLog("sitstart", "AI tick %d: rider %d pushed off (its get-up at %.3f of %.3f s)", ai->AITick, Slot(r),
                    (double)seq->SubAnims[0].Time, (double)seq->SubAnims[0].TotalTime);
    }
    if (mode != kSitCountdown || !r || !ai || r->getMotionState() != MS_Static)
        return 0;
    const int ticks = TicksToGo(ai);
    r->setupCrouchBrake(1.0f, 0.0f);
    cAnimSequence* seq = GetupSequence(r);
    if (ticks != 0) {
        if (seq)
            Fit(r, seq, ticks);
        Trace(r, "getting up");
        return 1;
    }
    if (seq)
        Fit(r, seq, 0);             // (its last steps: this tick's and GO!'s first frame's)
    r->mVelocity = r->mMatrix.row[1];
    r->mVelocity.x *= kPush;
    r->mVelocity.y *= kPush;
    r->mVelocity.z *= kPush;
    r->mVelocity.w *= kPush;
    r->setMotionState(MS_Ground);
    Trace(r, "GO: pushed off");
    if (!PcRollbackResimulating() && Slot(r) == 0)
        HostLog("sitstart", "AI tick %d: GO: rider 0 pushed off (its get-up at %.3f of %.3f s)", ai->AITick,
                seq ? (double)seq->SubAnims[0].Time : -1.0, seq ? (double)seq->SubAnims[0].TotalTime : -1.0);
    return 1;
}

/**
 * Hook gate_countdown (cGFGateState::gainFocus, in game modes 4-6, which skip the gate): the countdown start runs the
 * gate's countdown in them too (Untracked's Slopestyle, SSX 3's Happiness Jam: game mode 6), as a race's.
 * @param mode the race's game mode
 * @return 1 to run the countdown, else 0 (the game's own: straight to riding)
 */
extern "C" int PcHook_gate_countdown(int mode)
{
    if (mode == kGAMEMODE_FREERIDE || Mode() != kSitCountdown)
        return 0;
    HostLog("sitstart", "game mode %d: the countdown runs (the sit-down start)", mode);
    return 1;
}
