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
// online) is unchanged, but for a co-op career's world after an event (round COFLOW: descriptor "start -3",
// pc/ctm/world.h kPcCtmStartSit): its riders sit at the course's start, as Free Ride's, until each pushes up.
// Round GS1b: a descriptor race (online, a replay, a kept log's re-run, an SSX3_RACE run) takes the start its
// descriptor names: "sit_start 1" (its race server writes it since GS1b: pc/net/race.h PcRaceSitStartEnv) the sit-down
// start, none the old starts, so a log made before re-runs the race it recorded. SSX3_SIT_START=0 is a test switch:
// the old starts in a race from the menus (Track Packs), and no sit_start in a descriptor made on this machine.
// Round GS1c (2026-12-22, the user's word on GS1's clips: the countdown start's held get-up is awkward): "sit_start 2"
// (what a race server writes since GS1c, and a race from the menus) pushes the countdown's riders off at their get-up's
// halfway, as Free Ride's get-up pushes (the game's doGetupFromSit), on the same tick for every rider (the race
// clock's), so they roll forward through the rest of the countdown with no control (the gate control's state: the pad
// is not read, the AI rides no line), and hands every rider its controls on the let-go tick: the cruise control reads
// the pad from the next tick, GO!'s first frame. "sit_start 1" keeps GS1's held get-up exactly (the logs of 0.9.10);
// Free Ride is the same in both. SSX3_SIT_START=1 (a test switch) gives GS1's in a race from the menus and in a
// descriptor made on this machine.
// Round BC1b (2026-12-22): the riders of SSX (2000)'s Untracked face 14 degrees right of its hold's opening in
// sit_start 2 (kFacings, PcSitStartFacing), Free Ride included: straight out of it they fall 11 m onto the top of the
// slope and just reach the game's medium landing (a second bent over on the hands); a little right of it they meet
// the steeper slope beside it, a normal landing. And the computer's riders throw their first punch two seconds after
// GO, not on it (RollingGetup). sit_start 1 keeps the starts of 0.9.10's logs.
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
#include "path/pathsys.h"
#pragma clang diagnostic pop
#include "pc_hook.h"

#include "../host/plat/hostlog.h"
#include "sitstart.h"
#include "ctm/ctm.h"
#include "ctm/world.h"
#include "net/freeride.h"
#include "net/race.h"
#include "net/rollback.h"
#include "tracks/tracks.h"

extern "C" char* getenv(const char* name);      // not <stdlib.h>: its ulong clashes with common.h's
extern "C" void* cPathSys_getStartpoint(void* paths, int type, int index);
extern char gPaths[];                           // the loaded world's path system
extern tBELocationDB cBELibrary_locationDB[];   // the 23 location records (location 22's: the imported world)

namespace {

enum { kSitNone = 0, kSitCountdown = 1, kSitFreeRide = 2 };

/** The courses whose every start but Free Ride's is the countdown start: their worlds' engine names, less the mode's
 *  suffix (_R, _S, _F). */
const char* const kCountdownCourses[] = {"TRK_UNTRACK_", "TRK_TRICK_", "OG_UNTRACK_"};

/**
 * Round BC1b: the way the riders of a course's sit-down start face, for a course whose own lanes send them badly.
 * SSX (2000)'s Untracked drops its riders about 11 m from an aircraft's hold onto a slope that steepens to the right.
 * The game grades a landing by its speed into the snow (cAirMotion::chooseLandAnim: from 1250 cm/s kAID_LandMedium,
 * the rider bent over on the hands for a second; from 2222 kAID_LandHard). Along the course's own directions (lane 0's
 * 20 degrees left, lane 1's 12 right, the back row's their mean) riders 0, 2, 3 and 5 met 39 to 41 degrees of slope at
 * 1243 to 1304; facing 14 degrees right all six meet 41 to 52 degrees at 1038 to 1204 (every character in every
 * place). The push's speed does not do it: from 300 to 1400 cm/s the hardest of the six stays over 1250.
 */
struct Facing {
    const char* world;          ///< the world's engine name, less the mode's suffix
    float x, y;                 ///< the direction (the world's axes, unit length)
};
const Facing kFacings[] = {{"OG_UNTRACK_", 0.25f, 0.96824584f}};
const float kFacingReach = 800.0f;          ///< cm from the lanes' middle: the riders who start in the hold or by it

const float kPush = 555.5555419921875f;     ///< cm/s along the rider's front: the get-up's push (cGateControl::
                                            ///< doGetupFromSit; the gate's plain launch, 20 km/h)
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
/** The get-up's steps: kGetupTicks + kGoDrawLag + 1 (104: from its start tick's animation pass to GO!'s first frame's). */
const int kGetupSteps = kGetupTicks + kGoDrawLag + 1;
/**
 * Round GS1c (sit_start 2): the push's tick, as many ticks before the let-go: the game's get-up pushes the rider off
 * once its control pass sees more than half of the get-up played (doGetupFromSit: the frame percent over 0.5). A
 * tick's control pass runs before its animation pass, so it sees (kGetupTicks - ticks) steps played: more than half
 * of kGetupSteps from 49 ticks before the let-go (the get-up's tick 78 start: tick 131, 11 ticks after the "1" beep).
 * Counted on the race clock, so every rider (human or AI) is pushed on the same tick.
 */
const int kPushTicks = kGetupTicks - kGetupSteps / 2 - 1;
const int kTraceTicks = 240;        ///< SSX3_SIT_TRACE's ticks after GO (4 s)
const int kSegmentStart = 2;        ///< round COFLOW: the AI ticks a career segment's start resets its riders in
const int kNoSection = 49;          ///< a new rider's mGroundMaterial (cRider::cRider): no section ridden yet

struct State {
    int read;                   ///< SSX3_SIT_START / SSX3_SIT_TRACE read
    int off;                    ///< SSX3_SIT_START=0: the old starts (a test switch)
    int menuVersion;            ///< a race from the menus' start: kPcSitStartVersion, 1 with SSX3_SIT_START=1 (round
                                ///< GS1's held get-up: a test switch), 0 with SSX3_SIT_START=0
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
    s.menuVersion = s.off ? 0 : e && !strcmp(e, "1") ? 1 : kPcSitStartVersion;
    e = getenv("SSX3_SIT_TRACE");
    s.trace = e && !strcmp(e, "1");
    for (int i = 0; i < 6; i++)
        s.lastLog[i] = -1;
    if (s.off)
        HostLog("sitstart", "SSX3_SIT_START=0: the old starts in a race from the menus, and no sit_start in a "
                "descriptor made here (a test switch)");
    else if (s.menuVersion == 1)
        HostLog("sitstart", "SSX3_SIT_START=1: round GS1's held get-up in a race from the menus, and sit_start 1 in a "
                "descriptor made here (a test switch)");
}

/** 1 when @p world, a world's engine name, starts with @p name. */
int Named(const char* world, const char* name)
{
    return !strncmp(world, name, strlen(name));
}

/** The engine name of the imported world the race is on (location 22), or 0. */
const char* ImportedWorld()
{
    if (cBENewRaceInterface_newRace.iLocationIdx != kPcTracksLocation || !PcTracksActive())
        return 0;
    return cBELibrary_locationDB[kPcTracksLocation].bigfileName;
}

/** 1 when location 22 holds one of kCountdownCourses (an imported course with no gate of its own). */
int CountdownCourse()
{
    const char* world = ImportedWorld();
    for (unsigned int k = 0; world && k < sizeof kCountdownCourses / sizeof kCountdownCourses[0]; k++)
        if (Named(world, kCountdownCourses[k]))
            return 1;
    return 0;
}

/** The sit-down start this race's mode and course call for: kSitFreeRide, kSitCountdown or kSitNone. */
int Wanted()
{
    if (cBENewRaceInterface_newRace.cGameMode == kGAMEMODE_FREERIDE)
        return PcCtmWorldOn() ? (PcCtmStartPoint() == kPcCtmStartSit ? kSitFreeRide : kSitNone)
               : PcFreeRideStandalone() || PcNetFreeRideOn() ? kSitFreeRide : kSitNone;
    return CountdownCourse() ? kSitCountdown : kSitNone;
}

/**
 * This race's sit-down start's version: a descriptor race's sit_start (round GS1b; 0: none, the old starts, a log made
 * before; 1: round GS1's; 2: round GS1c's), a race from the menus' s.menuVersion. Simulation state only: the
 * descriptor's line is the same on every machine of the race.
 */
int Version()
{
    Read();
    return PcRaceActive() ? PcRaceSitStart() : s.menuVersion;
}

/** This race's sit-down start: Wanted's, if the race has it (Version 1 or later). */
int Mode()
{
    if (Version() < 1)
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

/** The dot product of @p a and @p b's directions (x, y, z). */
float Dot(const t4Vector& a, const t4Vector& b)
{
    return a.x * b.x + a.y * b.y + a.z * b.z;
}

/** The rider's speed, cm/s. */
float Speed(const cRider* r)
{
    const t4Vector& v = r->mVelocity;
    return __builtin_sqrtf(v.x * v.x + v.y * v.y + v.z * v.z);
}

/** Round GS1c: the riders' positions at their push (cm; the distance rolled to GO is logged from it), logging only. */
t4Vector sPushedAt[6];

/**
 * Round GS1's countdown get-up (sit_start 1, kept exactly: the logs of 0.9.10 re-run on it): held static, its get-up
 * playing (its time scale fitted each tick), until the riders are let go, then pushed off along its front as the
 * game's get-up pushes it (MS_Ground); the game's own code then ends the get-up (CS_Cruise once its animation is over,
 * from the tick after GO!'s first frame).
 * @return 1 (handled) while it holds the rider or pushes it, 0 once pushed (the game's own)
 */
int HeldGetup(cRider* r, cAI* ai)
{
    if (r->getMotionState() != MS_Static)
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
 * Round BC1: what a rider still has of the run before, cleared for the push, so that a later heat's and a Restart's
 * start is the first heat's (the game's reset leaves these to the ride):
 *  - the tick it last left the ground: cGroundMotion::gainFocus takes the push for a landing and cuts its speed to 0.7
 *    when that is 40 AI ticks ago or less, and the AI's tick counts from 0 again at every start (a tick of the last
 *    run lies ahead: "ago" is below 0, cut: 15.7 km/h instead of 20.6 after the push);
 *  - the section it last rode (mGroundMaterial, named so by our header; cGroundMotion::getBoostForce reads it): a new
 *    rider's is 49, none, for the push's tick;
 *  - the held jump and the smoothed heading.
 */
void FreshGround(cRider* r)
{
    static_cast<cGroundMotion*>(r->mRiderHandler)->AITickOnLoseFocus = 0;
    r->mGroundMaterial = kNoSection;
    r->JumpHeldSec = 0.0f;
    r->mSmoothedHeading = 0.0f;
}

/**
 * Round GS1c's countdown get-up (sit_start 2): the game's get-up on the race clock. Its time scale fitted each tick
 * (it ends on GO!'s first frame, as GS1's); the rider pushed off along its front kPushTicks before the let-go (the
 * get-up's halfway, as doGetupFromSit pushes: 555.56 cm/s, MS_Ground), every rider on the same tick; then it rolls
 * on in the gate control (the get-up's crouch, no brake, no lean: the gate command's only axis is not read here, the
 * cruise command not built, so neither a player's pad nor the AI's line steers it); on the let-go tick it is handed
 * its controls as the game's get-up hands them at its end (CS_Cruise, or CS_NaturalAir in the air; the gate state
 * back to the gate rock), so the cruise control reads the pad from the next tick, GO!'s first frame (the HUD draws
 * GO! in the frame after the let-go tick: kGoDrawLag).
 * Round BC1b: the computer's riders may punch from two seconds after GO: the game's own wait between two punches
 * (LastPunchTick), which it counts from the start's reset, so that it is over before GO. SSX 3's backcountry gate
 * stands its riders 250 cm apart, out of a punch's reach (200 cm); these stand 107 to 120 apart, and on Tricky's
 * Untracked the computer's knocked down one or two riders in most races within half a second of GO.
 * @return 1 (handled)
 */
int RollingGetup(cRider* r, cAI* ai)
{
    const int ticks = TicksToGo(ai);
    r->setupCrouchBrake(1.0f, 0.0f);
    cAnimSequence* seq = GetupSequence(r);
    if (seq)
        Fit(r, seq, ticks);
    const int slot = Slot(r);
    if (r->getMotionState() == MS_Static && ticks <= kPushTicks) {
        r->mVelocity = r->mMatrix.row[1];
        r->mVelocity.x *= kPush;
        r->mVelocity.y *= kPush;
        r->mVelocity.z *= kPush;
        r->mVelocity.w *= kPush;
        FreshGround(r);
        r->setMotionState(MS_Ground);
        Trace(r, "pushed off");
        if (!PcRollbackResimulating() && slot >= 0) {
            sPushedAt[slot] = r->mPosition;
            HostLog("sitstart", "AI tick %d: rider %d pushed off, %d tick(s) before GO (its get-up at %.3f of %.3f s)",
                    ai->AITick, slot, ticks, seq ? (double)seq->SubAnims[0].Time : -1.0,
                    seq ? (double)seq->SubAnims[0].TotalTime : -1.0);
        }
    } else {
        Trace(r, r->getMotionState() == MS_Static ? "getting up" : "rolling");
    }
    if (ticks != 0)
        return 1;
    r->setControlState(r->getMotionState() == MS_Air ? CS_NaturalAir : CS_Cruise);
    r->mRiderHandler->GateState = cGateControlState::kGS_GateRock;
    r->LastPunchTick = ai->AITick;              // (a computer's first punch: 120 ticks on, checkForPunching)
    Trace(r, "GO: its controls");
    if (!PcRollbackResimulating() && slot >= 0) {
        const t4Vector& p = r->mPosition;
        const t4Vector& q = sPushedAt[slot];
        const float dx = p.x - q.x, dy = p.y - q.y, dz = p.z - q.z;
        HostLog("sitstart", "AI tick %d: GO: rider %d takes its controls (from the next tick, GO!'s first frame): "
                "%.2f km/h, rolled %.2f m since its push, motion %d, at (%.1f %.1f %.1f)", ai->AITick, slot,
                (double)(Speed(r) * 0.036f), (double)(__builtin_sqrtf(dx * dx + dy * dy + dz * dz) * 0.01f),
                r->getMotionState(), (double)p.x, (double)p.y, (double)p.z);
    }
    return 1;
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
    const cAI* now = Ai();
    if (PcCtmWorldOn() && now && now->AITick > kSegmentStart)
        return;                         // (a career's later resets, a Big Challenge's end: the game's own)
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

extern "C" void PcSitStartFacing(struct cRider* rider, struct tPathStartpoint** start)
{
    static tPathStartpoint sFacing[6];          // the turned copies (made again at every placement)
    const cRider* const r = rider;
    if (Version() < 2 || !Wanted() || !r || r->mAIIndex < 0 || r->mAIIndex >= 6 || !start || !*start)
        return;
    const char* world = ImportedWorld();
    const Facing* f = 0;
    for (const Facing& e : kFacings)
        if (world && Named(world, e.world))
            f = &e;
    const tPathStartpoint* a = (const tPathStartpoint*)cPathSys_getStartpoint(gPaths, 1, 0);
    const tPathStartpoint* b = (const tPathStartpoint*)cPathSys_getStartpoint(gPaths, 1, 1);
    if (!f || !a || !b)
        return;
    tPathStartpoint& sp = sFacing[r->mAIIndex];
    sp = **start;
    const float dx = sp.Pos.x - 0.5f * (a->Pos.x + b->Pos.x), dy = sp.Pos.y - 0.5f * (a->Pos.y + b->Pos.y);
    if (dx * dx + dy * dy > kFacingReach * kFacingReach)
        return;                                 // (a Free Ride started elsewhere on the course)
    sp.Dir.x = f->x;
    sp.Dir.y = f->y;
    *start = &sp;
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
    r->mRiderAnim->play(kAID_SitToCruiseFwd, false, -1.0f);
    r->mRiderHandler->GateState = cGateControlState::kGS_GetupFromSit;
    if (cAnimSequence* seq = GetupSequence(r))
        Fit(r, seq, ticks);
    Trace(r, "the get-up starts");
    if (!PcRollbackResimulating())
        HostLog("sitstart", "AI tick %d: rider %d gets up, %d tick(s) before GO", ai->AITick, Slot(r), ticks);
    return 1;
}

/**
 * Hook gate_getup (cGateControl::doGetupFromSit, the rider getting up). The countdown start: sit_start 2 (round GS1c)
 * RollingGetup, the push at the get-up's halfway and the controls at GO; sit_start 1 (round GS1) HeldGetup, held to
 * the let-go and pushed off there. Free Ride: the game's own (logged: the get-up's first tick, the push at its
 * halfway).
 * @param rider the rider getting up
 * @return 1 (handled) while the countdown start runs it, else 0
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
    if (mode != kSitCountdown || !r || !ai)
        return 0;
    if (Version() < 2)
        return HeldGetup(r, ai);
    if (TicksToGo(ai) < 0)
        return 0;                   // (no get-up of the countdown start: it starts in the countdown)
    return RollingGetup(r, ai);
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

/**
 * Round GS1c: SSX3_SIT_TRACE=1 (a test switch) also logs every race rider at the end of each tick of a countdown
 * start's get-up and the 4 s after GO (pc/hooks.cpp's tick_end; ticks simulated the first time only): its control,
 * motion and gate states, position (cm), speed (km/h) and lean (its first slewed channel); round BC1b: its animation
 * (tAIAnimID: 61 to 63 are the normal, medium and hard landings), its last landing's speed into the snow (cm/s, what
 * the game grades it by), and three cosines, its board's up to the ground's normal, its front to its velocity and the
 * ground's normal to the vertical. A Free Ride's sit-down start is logged from its first tick. Read only.
 * @param game the game module that has just simulated a tick
 */
extern "C" void PcSitStartTickEnd(struct cGame* game)
{
    (void)game;
    cAI* ai = Ai();
    if (!s.trace || !ai || PcRollbackResimulating() || !Mode())
        return;
    const int ticks = TicksToGo(ai);
    if (ticks < 0 || (ai->CurrentAIState == AIS_Countdown && ticks > kGetupTicks + 1)
        || (ai->CurrentAIState == AIS_Race && ai->EventTimerTick > kTraceTicks))
        return;
    for (int i = 0; i < ai->NumberOfRidersAllocated && i < 6; i++) {
        cRider* r = ai->Riders[i];
        if (!r || !r->mRiderHandler)
            continue;
        const t4Vector& p = r->mPosition;
        const t4Vector& n = r->mGroundNormal;
        const float v = Speed(r);
        HostLog("sitstart", "trace: after AI tick %d (race tick %d): rider %d control %d motion %d gate %d at "
                "(%.2f %.2f %.2f) %.3f km/h lean %.4f anim %d impact %.0f up %.3f front %.3f ground %.3f",
                ai->AITick - 1, ai->EventTimerTick, i, r->getControlState(), r->getMotionState(),
                r->mRiderHandler->GateState, (double)p.x, (double)p.y, (double)p.z, (double)(v * 0.036f),
                (double)r->mSlewed[0].cur, r->mRiderAnim ? r->mRiderAnim->getCurrentAnimID(2) : -1,
                (double)r->LastLandSpeed, (double)Dot(r->mMatrix.row[2], n),
                v > 0.0f ? (double)(Dot(r->mMatrix.row[1], r->mVelocity) / v) : 0.0, (double)n.z);
    }
}
