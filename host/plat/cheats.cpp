// Host platform layer: plat/cheats, the developer console's game commands (round C1; docs/port/CONSOLE.md). Never
// compiled by the PS2 build.
//
// The console (plat/console.c) runs these on the game thread at a frame end, so game state is never touched in the
// middle of an update. They go through the game's own classes and functions (compiled with the game's headers, so the
// host layout is the compiler's business), the way the game itself changes the same state:
// - the attributes: the lodge's cBEEconInterface::buyAttribute writes the profile's statDB (the save) and the stat
//   interface's working table follows; a race reads the working table on every use (cBEStatInterface::getSpeedAttrib
//   and the other get*Attrib), so a change shows in the FE and takes effect in a running race at once.
// - "warp": the game's own teleport, cRider::transport (the Transport menu's rider move), so the motion state, camera,
//   replay and FX resets are the game's; for reproductions (round C1: the spectral backtrack crash).
// - "spectral": the in-race cheat code (cCheatFX, a part of every cRiderHandler). The rider's controls send each boost,
//   jump and handplant press to cCheatFX::setCheatInput; cCheatFX::updateState counts boosts between jumps against
//   cCheatFX_m_cheatStateEnterCounts (9 steps); once on, cCheatFX::update holds the rider at uber level eUS_UltraUber
//   (11) with a full, unlimited boost bar: the rider and board draw additive (cRider::renderBody), the ultra speed
//   trail (cSpeedBoostFX::update). `spectral` enters that code through setCheatInput, one press per update.
// - the replay (round T5F8): the race's replay re-rides the race from its recorded control commands (cReplayCache) and
//   its frames. A change made outside them is lost there: the replay's riders part from the race's, and the commands,
//   packed per control state, are then read in another state (the user's crash after a race with `spectral`: a spin
//   command's GrabID out of kGrabDB in cSpinControl::isGrabPlaying). So `spectral`'s presses and `warp` are made at an
//   AI tick (PlatCheatsTick, just before cAI::update) and kept by tick for the event; the replay (and a rollback's
//   re-simulation) makes each again at its tick. The attributes are the profile's, not the race's: `stats` /
//   `maxstats` in a race reach its replay from its start (docs/port/CONSOLE.md).
//
// To add a command: write a handler (int argc, char** argv) and add a row to kPlatGameCommands at the end of this file.
#include "console.h"

#include <stdio.h>
#include <string.h>

// The game's own declarations of the classes, seen as the game's host units see them (host_compile.py: -DSKIP_ASM
// -DHOST, warnings off), so the layouts and the asm-labelled method names are the ones the game's code uses.
#define SKIP_ASM 1
#define HOST 1
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Weverything"
#include "ai/ai.h"
#include "ai/player.h"
#include "ai/rider.h"
#include "ai/riderhandler.h"
#include "be/bedbbolt.h"
#include "be/bedbprofile.h"
#include "be/beintbolt.h"
#include "be/beintplayer.h"
#include "be/beintstat.h"
#include "fe/feridermanager.h"
#include "visualfx/boltonfx.h"
#include "main/game.h"
#include "main/sectionman.h"     // round FP3: SSX3_RATE_LOG (the stream)
#include "main/ssxapp.h"
#include "replay/replay.h"
#include "bx/appman.h"
#include "fe/fereal.h"
#include "input/padcache.h"
#include "ui/uiengine.h"
#include "ui/uistate.h"
#pragma clang diagnostic pop
#include "hostlog.h"            // round F1: SSX3_TICK_LOG (after the game headers: their typedefs come first)
#include "arena.h"              // round N0E: SSX3_ARENA_DUMP, SSX3_WW_TRACE
#include "input.h"
#include "eekernel.h"           // round FP2: SSX3_RATE_LOG (HostMonotonicNs, HostVblankCount)
#include "../../pc/tracks/thumbs.h"   // round TH: the thumbnail cameras (thumbcam, the thumbnail run)
#include "../../pc/freecam.h"         // round FCAM: the free camera (freecam)
extern "C" void PcTracksSunCommand(int argc, char** argv);  // round SUN: the sun (pc/tracks/sun.cpp)
extern "C" char* getenv(const char* name);
extern void* PadCache;          // the game's cPadCache (input/padcache.h)

extern cBECharProfileDB cBELibrary_profileLib[][10];        // [human profile][character] (be/beprofilelib.h)
extern signed char cCheatFX_m_cheatStateEnterCounts[];      // the code: boosts before each of its 9 jumps

namespace {

// ---- the console's rider changes, by AI tick (round T5F8) -----------------------------------------------------------

enum eConsoleOp { kOpCheatReset, kOpCheatInput, kOpWarp };

/** One change: made at AI tick @c tick on rider @c rider (cAI::Riders index). */
struct sConsoleOp {
    int tick;
    short rider;
    short op;           // eConsoleOp
    int input;          // kOpCheatInput: the cCheatFX::eCheatInput
    t4Matrix to;        // kOpWarp: cRider::transport's matrix
};

enum { kMaxOps = 512, kMaxPending = 8 };

/** The event's changes in tick order, and the ones the console asked for since the last tick. */
struct sConsoleOps {
    sConsoleOp op[kMaxOps];
    int count;
    sConsoleOp pending[kMaxPending];
    int numPending;
    int lastLiveTick;   // the last tick played live (not a replay's or a rollback's): a smaller one is a new timeline
    int full;           // the log said kMaxOps was reached
};
sConsoleOps gOps = {{}, 0, {}, 0, -1, 0};

enum { kHuman = 0, kCharacters = 10, kStatLevelMax = kAttribPointsMax / 5 };

const char* const kAttribNames[kATTRIB_NUM] = {"speed", "accel", "trick", "edging", "spin", "toughness", "stability"};
const char* const kMotionNames[MS_Num] = {"ground", "air", "wipeout", "static", "railslide", "handplant"};
const char* const kUberNames[] = {"none", "uber capable", "uber", "uber 2", "uber 3", "super uber capable",
                                  "super uber", "super uber 2", "super uber 3", "super uber 4", "super uber max",
                                  "ultra uber (spectral)"};

// ---- the game's state ---------------------------------------------------------------------------------------------

/**
 * The user's (player 1's) race rider, or 0 outside a race (or free ride) or while it loads: the game module is the
 * active one, its AI is past GameInit and before Shutdown, and the rider has finished loading.
 */
cRider* PlayerRider()
{
    if (!SSXApp || !SSXApp->Game || SSXApp->ActiveModule != static_cast<cAppModule*>(SSXApp->Game))
        return 0;
    cAI* ai = SSXApp->Game->AI;
    if (!ai || ai->CurrentAIState <= AIS_GameInit || ai->CurrentAIState >= AIS_Shutdown
        || ai->NumberOfPlayersAllocated < 1 || !ai->Players[cAI::kHostPlayer])
        return 0;
    cRider* rider = ai->Players[cAI::kHostPlayer];
    if (rider->mLoadStep != cRider::kLoadStepDone || !rider->mRiderHandler)
        return 0;
    return rider;
}

/** The rider's cheat part (cCheatFX is a base of its cRiderHandler). */
cCheatFX* CheatOf(cRider* rider)
{
    return rider->mRiderHandler;
}

/** Whether the race is being replayed (cReplay's playback states, as pc/tracks/race.cpp reads them). */
int Replaying()
{
    const int st = SSXApp && SSXApp->Game && SSXApp->Game->Replay ? SSXApp->Game->Replay->State : 0;
    return (st > kGameRecording && st < kPreRace) || st == kReplayEnd || st == kReplayPaused;
}

/** Asks for a change to @p rider at the next tick (PlatCheatsTick); 0 when kMaxPending are waiting already. */
int QueueOp(cRider* rider, int op, int input, const t4Matrix* to)
{
    if (gOps.numPending >= kMaxPending)
        return 0;
    sConsoleOp& o = gOps.pending[gOps.numPending++];
    memset(&o, 0, sizeof o);
    o.rider = (short)rider->mAIIndex;
    o.op = (short)op;
    o.input = input;
    if (to)
        o.to = *to;
    return 1;
}

/** Makes change @p o on its rider, if that rider is loaded. */
void ApplyOp(const sConsoleOp& o)
{
    cAI* ai = SSXApp->Game->AI;
    if (o.rider < 0 || o.rider >= ai->NumberOfRidersAllocated)
        return;
    cRider* rider = ai->Riders[o.rider];
    if (!rider || rider->mLoadStep != cRider::kLoadStepDone || !rider->mRiderHandler)
        return;
    if (o.op == kOpCheatReset) {
        CheatOf(rider)->resetStates();
    } else if (o.op == kOpCheatInput) {
        CheatOf(rider)->setCheatInput(o.input);
    } else {
        t4Matrix to = o.to;
        rider->transport(&to);
    }
}

/** The stat interface (cBEStatInterface::instance), or 0 before the back end made it. */
cBEStatInterface* Stats()
{
    return cBEStatInterface_instance;
}

/** Player 1's character (cBELibrary::playerDB[0].cCharacterID), or -1 when none is chosen yet. */
int HumanCharacter()
{
    int ch = cBELibrary_playerDB[kHuman].cCharacterID;
    return ch >= 0 && ch < kCharacters ? ch : -1;
}

/** Profile @p human's working attributes of character @p ch (the stat interface's table), in points. */
void WorkingStats(cBEStatInterface* s, int human, int ch, int out[kATTRIB_NUM])
{
    out[kATTRIB_SPEED] = s->getHumanSpeed(human, ch);
    out[kATTRIB_ACCEL] = s->getHumanAccel(human, ch);
    out[kATTRIB_TRICK] = s->getHumanTrick(human, ch);
    out[kATTRIB_EDGING] = s->getHumanEdging(human, ch);
    out[kATTRIB_SPIN] = s->getHumanSpin(human, ch);
    out[kATTRIB_TOUGH] = s->getHumanToughness(human, ch);
    out[kATTRIB_STAB] = s->getHumanStability(human, ch);
}

/** "speed 8.0, accel 7.2, ..." (the FE's scale: points x 0.2) of @p points into @p text. */
void StatsText(const int points[kATTRIB_NUM], char* text, int size)
{
    int n = 0;
    text[0] = 0;
    for (int i = 0; i < kATTRIB_NUM && n < size; i++)
        n += snprintf(text + n, size - n, "%s%s %.1f", i ? ", " : "", kAttribNames[i], points[i] * 0.2f);
}

/**
 * Sets every attribute of character @p ch of profile @p human to @p points: the profile's statDB (where the lodge's
 * buyAttribute adds its points; the save holds it) and the stat interface's working table (setHuman*, as its discard
 * would copy it), the one a race and the FE's Select Character read.
 */
void SetStats(cBEStatInterface* s, int human, int ch, int points)
{
    tBEStatDB& p = cBELibrary_profileLib[human][ch].statDB;
    p.cSpeed = p.cAccel = p.cTrick = p.cEdging = p.cSpin = p.cToughness = p.cStability = (signed char)points;
    s->setHumanSpeed(human, points, ch);
    s->setHumanAccel(human, points, ch);
    s->setHumanTrick(human, points, ch);
    s->setHumanEdging(human, points, ch);
    s->setHumanSpin(human, points, ch);
    s->setHumanToughness(human, points, ch);
    s->setHumanStability(human, points, ch);
}

/** The race's view of the rider's attributes: the stat interface's per-slot getters and the speed / trick factors. */
void PrintRaceStats(cRider* rider)
{
    cBEStatInterface* s = Stats();
    int slot = rider->mAIIndex, pts[kATTRIB_NUM];
    char text[160];
    pts[kATTRIB_SPEED] = s->getSpeed(slot);
    pts[kATTRIB_ACCEL] = s->getAccel(slot);
    pts[kATTRIB_TRICK] = s->getTrick(slot);
    pts[kATTRIB_EDGING] = s->getEdging(slot);
    pts[kATTRIB_SPIN] = s->getSpin(slot);
    pts[kATTRIB_TOUGH] = s->getToughness(slot);
    pts[kATTRIB_STAB] = s->getStability(slot);
    StatsText(pts, text, sizeof text);
    PlatConsolePrint("  race stats (slot %d): %s", slot, text);
    PlatConsolePrint("  race factors: speed %.3f, trick %.3f, spin %.3f (level / the character's maximum)%s",
                     s->getSpeedAttrib(slot, rider->mStatsIndex), s->getTrickAttrib(slot, rider->mStatsIndex),
                     s->getSpinAttrib(slot, rider->mStatsIndex),
                     rider->mStatsIndex > 0 ? " (this race fixes the level: mStatsIndex)" : "");
}

// ---- spectral: the cheat code, entered through the game's input path ----------------------------------------------

enum eSpectralJob { kJobNone, kJobOn, kJobOff };

struct sSpectral {
    int job;                // eSpectralJob
    int inputs[64];         // the presses still to send (cCheatFX::eCheatInput; -1: jump and handplant together)
    int numInputs, next;
    int frames;             // frames since the job started
    int tries;              // restarts after the code broke (a press of the player's own in between)
};
sSpectral gSpectral;

enum { kJumpAndHandplant = -1, kMaxTries = 3, kTimeoutFrames = 1200 };

/** The code's presses: for each of its steps, the boosts it counts, then a jump. */
void BuildCode()
{
    gSpectral.numInputs = gSpectral.next = 0;
    for (int step = 0; step < tCheatState::kCheatCodeSteps; step++) {
        for (int b = 0; b < cCheatFX_m_cheatStateEnterCounts[step]; b++)
            gSpectral.inputs[gSpectral.numInputs++] = cCheatFX::kCheatInput_Boost;
        gSpectral.inputs[gSpectral.numInputs++] = cCheatFX::kCheatInput_Jump;
    }
}

/** The cheat code's state (tCheatState::eCheatState) as a word. */
const char* CheatStateName(int state)
{
    return state == tCheatState::kCheat_On ? "on" : state == tCheatState::kCheat_Failed ? "failed" : "entering";
}

/** Reports the uber state the cheat left (what the HUD and the renderer read). */
void PrintUber(cRider* rider)
{
    int level = rider->mUberLevel;
    PlatConsolePrint("  uber level %d (%s), boost bar %.2f, boost mode %d, uber timer %.1f", level,
                     level >= 0 && level <= eUS_UltraUber ? kUberNames[level] : "?", rider->BoostPowerBar,
                     rider->mBoostMode, rider->mUberTimer);
}

/**
 * One frame of the job: asks for the next press (made at the next tick) once cCheatFX::updateState has taken the last
 * one and seen a gap.
 */
void SpectralFrame()
{
    if (gSpectral.job == kJobNone)
        return;
    cRider* rider = PlayerRider();
    if (!rider || Replaying()) {
        PlatConsolePrint("spectral: the race ended before the code was in");
        gSpectral.job = kJobNone;
        return;
    }
    cCheatFX* fx = CheatOf(rider);
    tCheatState& st = fx->m_cheatState;
    if (++gSpectral.frames > kTimeoutFrames) {
        PlatConsolePrint("spectral: no progress in %d frames (paused?): stopped, cheat %s", kTimeoutFrames,
                         CheatStateName(st.m_state));
        gSpectral.job = kJobNone;
        return;
    }
    // updateState (once per AI tick) takes the pending input and sets the held bit 0; a tick with no input clears it.
    if (gOps.numPending || fx->getInput() != 0 || (st.m_misc & 1))
        return;
    if (gSpectral.job == kJobOn && st.m_state == tCheatState::kCheat_Failed) {
        if (++gSpectral.tries > kMaxTries) {
            PlatConsolePrint("spectral: the code kept breaking (the rider's own boost / jump presses): gave up");
            gSpectral.job = kJobNone;
            return;
        }
        QueueOp(rider, kOpCheatReset, 0, 0);
        BuildCode();
        return;
    }
    if (gSpectral.next < gSpectral.numInputs) {
        int input = gSpectral.inputs[gSpectral.next++];
        if (input == kJumpAndHandplant) {
            QueueOp(rider, kOpCheatInput, cCheatFX::kCheatInput_Jump, 0);
            QueueOp(rider, kOpCheatInput, cCheatFX::kCheatInput_Handplant, 0);
        } else {
            QueueOp(rider, kOpCheatInput, input, 0);
        }
        return;
    }
    if (gSpectral.job == kJobOn && st.m_state == tCheatState::kCheat_On) {
        PlatConsolePrint("spectral: on (the code took %d frames%s): the rider glows, unlimited boost", gSpectral.frames,
                         gSpectral.tries ? ", after a restart" : "");
        PrintUber(rider);
    } else if (gSpectral.job == kJobOff && st.m_state != tCheatState::kCheat_On) {
        PlatConsolePrint("spectral: off (%d frames)", gSpectral.frames);
        PrintUber(rider);
    } else if (gSpectral.frames < kTimeoutFrames && gSpectral.job == kJobOff) {
        return;                 // cCheatFX_m_resetStates counts down over the next updates
    } else {
        PlatConsolePrint("spectral: the code went in but the cheat is %s", CheatStateName(st.m_state));
    }
    gSpectral.job = kJobNone;
}

// ---- the commands ---------------------------------------------------------------------------------------------------

/** `rider`: the race rider's position, speed, motion, uber state, cheat code and the race's view of its stats. */
void CmdRider(int argc, char** argv)
{
    (void)argc, (void)argv;
    cRider* rider = PlayerRider();
    if (!rider) {
        PlatConsolePrint("rider: no race running (the stats command shows the FE's)");
        return;
    }
    const t4Vector& p = rider->mPosition;
    const t4Vector& v = rider->mVelocity;
    int ms = rider->getMotionState();
    PlatConsolePrint("rider: slot %d, position (%.0f, %.0f, %.0f), speed %.0f, motion %s, control state %d",
                     rider->mAIIndex, p.x, p.y, p.z, __builtin_sqrtf(v.x * v.x + v.y * v.y + v.z * v.z),
                     ms >= 0 && ms < MS_Num ? kMotionNames[ms] : "?", rider->getControlState());
    PrintUber(rider);
    const tCheatState& st = CheatOf(rider)->m_cheatState;
    PlatConsolePrint("  cheat code: %s (step %d, count %d)", CheatStateName(st.m_state), st.m_index, st.m_count);
    if (Stats())
        PrintRaceStats(rider);
}

/** `stats [level]`: player 1's character's attributes; with a level 1-11, every attribute set to it first. */
void CmdStats(int argc, char** argv)
{
    cBEStatInterface* s = Stats();
    int ch = HumanCharacter(), pts[kATTRIB_NUM];
    char text[160];
    if (!s || ch < 0) {
        PlatConsolePrint("stats: no character chosen yet");
        return;
    }
    if (argc > 1) {
        int level = 0;
        for (const char* d = argv[1]; *d >= '0' && *d <= '9' && level < 100; d++)
            level = level * 10 + (*d - '0');
        if (level < 1 || level > kStatLevelMax) {
            PlatConsolePrint("stats: the level is 1 to %d", kStatLevelMax);
            return;
        }
        SetStats(s, kHuman, ch, level * 5);
        PlatConsolePrint("stats: character %d: every attribute %d.0 (the saved profile changed too)", ch, level);
    }
    WorkingStats(s, kHuman, ch, pts);
    StatsText(pts, text, sizeof text);
    PlatConsolePrint("stats: character %d: %s", ch, text);
    if (cRider* rider = PlayerRider())
        PrintRaceStats(rider);
}

/** `maxstats [all]`: every attribute at kAttribPointsMax (11.0), player 1's character or every character. */
void CmdMaxStats(int argc, char** argv)
{
    cBEStatInterface* s = Stats();
    int all = argc > 1 && !strcmp(argv[1], "all");
    int ch = HumanCharacter(), pts[kATTRIB_NUM];
    char text[160];
    if (argc > 1 && !all) {
        PlatConsolePrint("maxstats: the only argument is 'all'");
        return;
    }
    if (!s || (!all && ch < 0)) {
        PlatConsolePrint("maxstats: no character chosen yet (pick one, or 'maxstats all')");
        return;
    }
    for (int c = all ? 0 : ch; c < (all ? kCharacters : ch + 1); c++)
        SetStats(s, kHuman, c, kAttribPointsMax);
    if (all) {
        PlatConsolePrint("maxstats: all %d characters: every attribute %d.0", kCharacters, kStatLevelMax);
    } else {
        WorkingStats(s, kHuman, ch, pts);
        StatsText(pts, text, sizeof text);
        PlatConsolePrint("maxstats: character %d: %s", ch, text);
    }
    PlatConsolePrint("  this changes the saved profile: it persists if you save");
    if (cRider* rider = PlayerRider()) {
        PlatConsolePrint("  the race reads them live: in effect now");
        PrintRaceStats(rider);
    }
}

/** `spectral [on|off]`: starts entering the cheat code (or its way out); SpectralFrame does the presses. */
void CmdSpectral(int argc, char** argv)
{
    int off = argc > 1 && !strcmp(argv[1], "off");
    if (argc > 1 && !off && strcmp(argv[1], "on")) {
        PlatConsolePrint("spectral: on or off");
        return;
    }
    cRider* rider = PlayerRider();
    if (!rider) {
        PlatConsolePrint("spectral: needs a race (the cheat code is entered while riding)");
        return;
    }
    if (Replaying()) {
        PlatConsolePrint("spectral: not in a replay (it rides the race as it was ridden)");
        return;
    }
    cCheatFX* fx = CheatOf(rider);
    int on = fx->m_cheatState.m_state == tCheatState::kCheat_On;
    if (gSpectral.job != kJobNone) {
        PlatConsolePrint("spectral: busy (the last one is still going in)");
        return;
    }
    if (on != off) {
        PlatConsolePrint("spectral: already %s", on ? "on" : "off");
        PrintUber(rider);
        return;
    }
    memset(&gSpectral, 0, sizeof gSpectral);
    if (off) {
        gSpectral.job = kJobOff;            // the code's own way out: a jump and a handplant together
        gSpectral.inputs[0] = kJumpAndHandplant;
        gSpectral.numInputs = 1;
        PlatConsolePrint("spectral: off: sending jump + handplant");
        return;
    }
    QueueOp(rider, kOpCheatReset, 0, 0);    // from the start of the code, whatever the player pressed before
    BuildCode();
    gSpectral.job = kJobOn;
    PlatConsolePrint("spectral: entering the cheat code (%d presses: about %d frames)", gSpectral.numInputs,
                     gSpectral.numInputs * 2);
}

/**
 * `warp X Y Z`: moves player 1's race rider to (X, Y, Z) with cRider::transport, keeping its heading and speed.
 * transport heads the rider along the matrix's row 0 (mMatrix's row 1 is the front) and adds its per-rider offset
 * (200 units ahead for rider 0). With no arguments it prints the position.
 * The world streams around the new position as it does after a Transport: a warp into a section that is not loaded
 * falls through until the game's out-of-bounds reset (round C1, docs/port/MODES.md).
 */
void CmdWarp(int argc, char** argv)
{
    cRider* rider = PlayerRider();
    float x, y, z;
    if (!rider) {
        PlatConsolePrint("warp: no race rider (in a race or free ride only)");
        return;
    }
    if (Replaying()) {
        PlatConsolePrint("warp: not in a replay (it rides the race as it was ridden)");
        return;
    }
    if (argc != 4 || sscanf(argv[1], "%f", &x) != 1 || sscanf(argv[2], "%f", &y) != 1
        || sscanf(argv[3], "%f", &z) != 1) {
        const t4Vector& p = rider->mPosition;
        PlatConsolePrint("warp X Y Z: the rider is at %.0f %.0f %.0f", p.x, p.y, p.z);
        return;
    }
    t4Matrix to = rider->mMatrix;
    to.row[0] = rider->mMatrix.row[1];      // the front: transport's new heading
    to.row[3].x = x;
    to.row[3].y = y;
    to.row[3].z = z;
    to.row[3].w = 1.0f;
    if (!QueueOp(rider, kOpWarp, 0, &to)) {
        PlatConsolePrint("warp: busy (the last ones are still waiting for a tick)");
        return;
    }
    PlatConsolePrint("warp: %.0f %.0f %.0f (at the next tick)", x, y, z);
}

// ---- bolt: a character's bolt-on effects (round AR1) ----------------------------------------------------------------

const char* const kCharNames[kCharacters] = {"moby", "kaori", "allegra", "mac", "zoe",
                                             "griff", "elise", "nate", "psymon", "viggo"};

/** "kaori" or "1" -> the character (eBECharacters), else -1. */
int ParseCharacter(const char* s)
{
    for (int i = 0; i < kCharacters; i++)
        if (!strcmp(s, kCharNames[i]))
            return i;
    int ch = -1;
    return sscanf(s, "%d", &ch) == 1 && ch >= 0 && ch < kCharacters ? ch : -1;
}

/** The effect kind of bolt definition @p d (+0x11: cBoltOnFXInterface::rebuild's; -1: none). */
int BoltFxKind(const tBEBoltDef& d)
{
    return (signed char)d.unk_11[0];
}

/**
 * `bolt CHAR [ID [on|off]]`: player 1's profile's bolt-ons of character CHAR that carry an effect (the hand flares
 * and the other attached emitters cBoltOnFXInterface::rebuild builds): the list with their flags (2 bought, 0x10
 * shown, 4 its stored copy); with ID, bought and shown (or hidden), as the equip screen's buy and toggle leave them
 * (cBECharProfileDB::setBoltBought / setBoltVisible, then the stored copy). The front end's riders rebuild their
 * effects at once; a race's riders take the profile's bolts when they load. For checking the effects (round AR1)
 * without a save that owns them.
 */
void CmdBolt(int argc, char** argv)
{
    int ch = argc > 1 ? ParseCharacter(argv[1]) : HumanCharacter();
    cBEBoltDB* db = (cBEBoltDB*)cBEBoltInterface::getBoltDB();
    cBECharProfileDB* recp = ch >= 0 ? &cBELibrary_profileLib[kHuman][ch] : 0;
    if (!recp || !db || !db->mpCharBolts || !recp->mpBoltsMap || !cBEBoltInterface_instance) {
        PlatConsolePrint("bolt CHAR [ID [on|off]]: CHAR moby .. viggo or 0-9%s", recp ? " (no bolt data yet)" : "");
        return;
    }
    cBECharProfileDB& rec = *recp;
    int n = db->getNumCharBolts(ch);
    tBEBoltDef* defs = db->getCharBolts(ch);
    if (argc <= 2) {
        PlatConsolePrint("bolt %s: the bolt-ons with an effect (profile %d)", kCharNames[ch], kHuman);
        for (int i = 0; i < n; i++) {
            const tBEBoltDef& d = defs[i];
            int idx = BoltFxKind(d) >= 0 && d.id >= 0 ? rec.mpBoltsMap[d.id] : -1;
            if (idx >= 0)
                PlatConsolePrint("  id %d kind %d flags %04x %.40s", d.id, BoltFxKind(d), rec.mBolts[idx].flags,
                                 d.name ? d.name : "");
        }
        return;
    }
    int id = -1, found = 0;
    sscanf(argv[2], "%d", &id);
    for (int i = 0; i < n && !found; i++)
        found = defs[i].id == id && BoltFxKind(defs[i]) >= 0 && id >= 0 && rec.mpBoltsMap[id] >= 0;
    int on = argc < 4 || strcmp(argv[3], "off") != 0;
    if (!found || (argc > 3 && on && strcmp(argv[3], "on"))) {
        PlatConsolePrint("bolt: %s has no bolt-on %s with an effect (bolt %s lists them)", kCharNames[ch], argv[2],
                         kCharNames[ch]);
        return;
    }
    rec.setBoltBought(id, on);
    int ok = rec.setBoltVisible(id, on);
    cBEBoltInterface_instance->storeVisibleFlags(kHuman, ch);
    for (int i = 0; SSXApp && SSXApp->RealFE && i < cFERiderManager::kMaxHumans; i++) {
        cFERider& r = SSXApp->RealFE->mRiderManager.mHumans[i];
        if (r.mpBoltOnFX)
            r.mpBoltOnFX->BoltOnsHaveBeenUpdated();
    }
    PlatConsolePrint("bolt: %s's %d %s%s (flags %04x)", kCharNames[ch], id, on ? "bought and shown" : "hidden",
                     ok ? "" : " (a rule refused part of it)", rec.mBolts[rec.mpBoltsMap[id]].flags);
}

} // namespace

const sPlatConsoleCommand kPlatGameCommands[] = {
    {"rider", "", "the race rider: position, speed, motion, uber state, cheat code, stats", CmdRider},
    {"stats", "[level]", "player 1's character's attributes; with 1-11, sets all seven to it", CmdStats},
    {"maxstats", "[all]", "every attribute 11.0 for player 1's character ('all': every character)", CmdMaxStats},
    {"spectral", "[on|off]", "the cheat code's ultra uber (glowing rider, unlimited boost), in a race", CmdSpectral},
    {"warp", "X Y Z", "moves player 1's rider to a position (the game's teleport); no arguments: where it is", CmdWarp},
    {"bolt", "CHAR [ID [on|off]]", "a character's bolt-ons with an effect (hand flares ...); with ID: bought and shown",
     CmdBolt},
    {"thumbcam", "[show|from|load|set ...|move F R U|turn Y P|fov D|far M|snow 0|1|world R|F|S|shot [DIR]|save|off]",
     "an imported course's thumbnail camera (docs/tracks/THUMBNAILS.md): place, shoot, save; no arguments: where",
     PcThumbCommand},
    {"freecam", "[on|off|freeze [0|1]|hud 0|1|speed M|sens S|invert 0|1|fov DEG|show]",
     "a free-flying camera, offline (docs/port/CONSOLE.md): WASD + mouse or the sticks; F freeze, Esc leaves",
     PcFreeCamCommand},
    {"sun", "[show|none|on|yaw D|pitch D|dir Y P|here|colour R G B|intensity X|lens X|radius X|type N|reset|line|"
            "look [Y P [FOV]]|look off]",
     "the sun record (docs/tracks/SUN.md); on an imported course, sets its sun live (`here`: the view's direction)",
     PcTracksSunCommand},
};
const int kPlatNumGameCommands = sizeof kPlatGameCommands / sizeof kPlatGameCommands[0];

/**
 * Round F1 (docs/port/FRAMERATE.md): SSX3_TICK_LOG=N logs the race at the first frame end of every N race ticks
 * (cAI::EventTimerTick, the race clock): the AI tick and each rider's position, speed and motion state, so two runs
 * (say the settings' fps native and uncapped) can be compared tick by tick.
 */
static void TickLogFrame()
{
    static int sEvery = -1, sLast = -1;
    if (sEvery < 0) {               // (no <stdlib.h> here: its int64_t is not the game headers' one)
        const char* e = getenv("SSX3_TICK_LOG");
        sEvery = 0;
        for (; e && *e >= '0' && *e <= '9'; e++)
            sEvery = sEvery * 10 + (*e - '0');
    }
    if (sEvery <= 0 || !PlayerRider())
        return;
    cAI* ai = SSXApp->Game->AI;
    int tick = ai->EventTimerTick;
    if (tick / sEvery == sLast)
        return;
    sLast = tick / sEvery;
    char line[640];
    int n = snprintf(line, sizeof line, "race tick %d, AI tick %d:", tick, ai->AITick);
    for (int i = 0; i < ai->NumberOfRidersAllocated && i < 6 && n < (int)sizeof line; i++) {
        cRider* r = ai->Riders[i];
        if (!r)
            continue;
        const t4Vector& p = r->mPosition;
        const t4Vector& v = r->mVelocity;
        n += snprintf(line + n, sizeof line - n, " r%d (%.2f %.2f %.2f) v %.2f m%d", i, p.x, p.y, p.z,
                      __builtin_sqrtf(v.x * v.x + v.y * v.y + v.z * v.z), r->getMotionState());
    }
    HostLog("tick", "%s", line);
}

/**
 * Round N0E (docs/online/ROLLBACK_HOST.md), at race frame ends: SSX3_ARENA_DUMP=TICK:DIR dumps the arena once at the
 * first frame end at race tick TICK or later (PlatArenaDump, for tools/pc/arena_scan.py); SSX3_WW_TRACE=1 measures
 * the arena's write tracking (GetWriteWatch / soft-dirty and its reset) once per frame end (PlatArenaTrackTick).
 */
static void ArenaFrame()
{
    static int sInit, sDumpTick = -1, sTrace;
    static const char* sDumpDir;
    if (!sInit) {
        sInit = 1;
        const char* e = getenv("SSX3_ARENA_DUMP");
        if (e && *e >= '0' && *e <= '9') {
            for (sDumpTick = 0; *e >= '0' && *e <= '9'; e++)
                sDumpTick = sDumpTick * 10 + (*e - '0');
            sDumpDir = *e == ':' ? e + 1 : ".";
        }
        e = getenv("SSX3_WW_TRACE");
        sTrace = e && *e == '1';
    }
    if ((sDumpTick < 0 && !sTrace) || !PlayerRider())
        return;
    int tick = SSXApp->Game->AI->EventTimerTick;
    if (sTrace)
        PlatArenaTrackTick(tick);
    if (sDumpTick >= 0 && tick >= sDumpTick) {
        PlatArenaDump(sDumpDir);
        sDumpTick = -1;
    }
}

/**
 * Round N0E: SSX3_FPGUARD_TEST=TICK plays a DLL that changes the FP control state: at the first race frame end at or
 * after TICK it sets flush-to-zero and denormals-are-zero in MXCSR and 24-bit precision in the x87 control word on
 * this EE thread. The guard (fpguard.c) must log it and restore both before the next tick: the race stays identical.
 */
static void FpGuardTestFrame()
{
    static int sTick = -2;
    if (sTick == -2) {
        const char* e = getenv("SSX3_FPGUARD_TEST");
        sTick = -1;
        if (e && *e >= '0' && *e <= '9')
            for (sTick = 0; *e >= '0' && *e <= '9'; e++)
                sTick = sTick * 10 + (*e - '0');
    }
    if (sTick < 0 || !PlayerRider() || SSXApp->Game->AI->EventTimerTick < sTick)
        return;
    sTick = -1;
    unsigned int mx;
    unsigned short cw;
    __asm__ __volatile__("stmxcsr %0" : "=m"(mx));
    __asm__ __volatile__("fnstcw %0" : "=m"(cw));
    mx |= 0x8040u;                              // FZ, DAZ
    cw = (unsigned short)(cw & ~0x300u);        // PC 00: 24 bits
    __asm__ __volatile__("ldmxcsr %0" : : "m"(mx));
    __asm__ __volatile__("fldcw %0" : : "m"(cw));
    HostLog("fpguard", "test: MXCSR %#06x, x87 %#06x set on this EE thread", mx, cw);
}

/** The state id (cUIState::mHashName) of the first state of an FE state list, or -1 when it is empty. */
static int FirstStateId(cList* list)
{
    cListNode* node = list->first();
    return node && node != &list->mEnd ? ((cUIState*)node)->mHashName : -1;
}

/**
 * Round F1: SSX3_SYNC_LOG=1 logs, at frame ends, what decides where a pad script's inputs land. The counters: the
 * game's update tick (cAppMan::Tick), the pad lines cached (PlatInputFrame: one per vblank) and still unread in the
 * pad cache, and the lines lost: cached but never updated with (cAppMan_mainLoop flushes the cache when a module
 * swaps in and after more than MaxUpdateSteps updates in one go; the 30-line ring overwrites unread lines when the
 * game falls 30 behind). A line is written when the lost count, the module load state or the FE's top states change.
 */
static void SyncLogFrame()
{
    static int sOn = -1, sLost = -1, sLoad = -1, sTop = -2, sPopup = -2, sStates = -1;
    if (sOn < 0) {
        const char* e = getenv("SSX3_SYNC_LOG");
        sOn = e && *e && *e != '0';
    }
    cAppMan* app = cAppMan_TheAppMan;
    cPadCache* pads = (cPadCache*)PadCache;
    if (!sOn || !app || !pads)
        return;
    int cached = PlatInputFrame() + 1;
    int unread = (int)((pads->CacheWritePos + 30 - pads->CacheReadPos - 1) % 30);
    int lost = cached - app->Tick - unread;
    int load = *(volatile int*)&app->LoadState;
    int top = -2, popup = -2, states = -1;
    cFE* fe = SSXApp ? SSXApp->RealFE : 0;
    if (fe && fe->mpUI) {
        top = FirstStateId(&fe->mpUI->mStateStack.mStack);
        popup = FirstStateId(&fe->mpUI->mStateStack.mExplicitStack);
        states = fe->mpUI->mStateStack.mStack.size();
    }
    if (lost == sLost && load == sLoad && top == sTop && popup == sPopup && states == sStates)
        return;
    HostLog("sync", "tick %d, pad line %d (%d unread), lost %d (%+d), load state %d, fe top %d (%d states), popup %d",
            app->Tick, cached, unread, lost, sLost < 0 ? 0 : lost - sLost, load, top, states, popup);
    sLost = lost;
    sLoad = load;
    sTop = top;
    sPopup = popup;
    sStates = states;
}

/**
 * Round FP2, a test switch: SSX3_RATE_LOG=1 logs, once a wall second at a frame end, the game's speed in that second:
 * its update ticks (cAppMan::Tick), the vblanks delivered (one per pad line, HostVblankCount) and the frames drawn (the
 * game's renders: pictures at fps native), with where the game is (the FE's top state, or the race's game state, AI
 * state and race tick); and a line at each game state change (the intro is kGFSM_PreEvent: its wall length and ticks).
 * Game speed is 59.94 ticks a second whatever the picture rate (docs/port/FRAMERATE.md section 13).
 */
static void RateLogFrame()
{
    static int sOn = -1, sTick, sFrames, sState = -1, sStateTick;
    static unsigned long long sNs, sVblank, sStateNs, sLate;
    if (sOn < 0) {
        const char* e = getenv("SSX3_RATE_LOG");
        sOn = e && *e && *e != '0';
    }
    cAppMan* app = cAppMan_TheAppMan;
    if (!sOn || !app)
        return;
    unsigned long long now = HostMonotonicNs(), vblank = HostVblankCount();
    cGame* game = SSXApp ? SSXApp->Game : 0;
    int state = game ? game->mCurrentStateID : -1;
    sFrames++;
    static int sPaused, sUnready;           // round FP3: frames with the game held for the stream, or it not ready
    if (game && game->AI) {
        sPaused += game->IsStreamPaused != 0;
        sUnready += game->SectionMan && !game->SectionMan->m_bStreamReady;
    }
    static int sLoad = -1;                  // round FP3: a module load's start and end, in pad frames and wall time
    static unsigned long long sLoadNs;
    int load = *(volatile int*)&app->LoadState;
    if (load != sLoad) {
        if (sLoad >= 0)
            HostLog("rate", "load state %d -> %d at pad frame %d: %.3f s after the last change", sLoad, load,
                    PlatInputFrame(), (double)(now - sLoadNs) / 1e9);
        sLoad = load;
        sLoadNs = now;
    }
    if (state != sState) {
        if (sState >= 0 || state >= 0)
            HostLog("rate", "game state %d -> %d at tick %d (pad frame %d): %.3f s and %d ticks after the last change",
                    sState, state, app->Tick, PlatInputFrame(), sStateNs ? (double)(now - sStateNs) / 1e9 : 0.0,
                    app->Tick - sStateTick);
        sState = state;
        sStateNs = now;
        sStateTick = app->Tick;
    }
    if (!sNs) {
        sNs = now, sVblank = vblank, sTick = app->Tick, sFrames = 0, sLate = HostVblankCaughtUp();
        return;
    }
    if (now - sNs < 1000000000ull)
        return;
    double s = (double)(now - sNs) / 1e9;
    char where[160];
    cFE* fe = SSXApp ? SSXApp->RealFE : 0;
    if (game && game->AI)
        snprintf(where, sizeof where, "race: game state %d, AI state %d, race tick %d; stream paused %d, not ready %d",
                 state, game->AI->CurrentAIState, game->AI->EventTimerTick, sPaused, sUnready);
    else if (fe && fe->mpUI)
        snprintf(where, sizeof where, "fe: top state %d", FirstStateId(&fe->mpUI->mStateStack.mStack));
    else
        snprintf(where, sizeof where, "load state %d", *(volatile int*)&app->LoadState);
    unsigned long long late = HostVblankCaughtUp(), yields, backNs, backMaxNs;
    static unsigned long long sYields, sBackNs;
    HostGsWaitStats(&yields, &backNs, &backMaxNs);   // round FP3: pictures main drew without the baton
    HostLog("rate", "%.2f ticks/s, %.2f vblanks/s, %.2f frames/s (%d ticks, %llu vblanks (%llu caught up), %d frames "
            "in %.3f s; %llu drawn without the baton, %.2f ms back); %s", (app->Tick - sTick) / s,
            (double)(vblank - sVblank) / s, sFrames / s, app->Tick - sTick, vblank - sVblank, late - sLate, sFrames, s,
            yields - sYields, (double)(backNs - sBackNs) / 1e6, where);
    sNs = now, sVblank = vblank, sTick = app->Tick, sFrames = 0, sLate = late, sYields = yields, sBackNs = backNs;
    sPaused = sUnready = 0;
}

int PlatAppLoading(void)
{
    cAppMan* app = cAppMan_TheAppMan;
    return app && *(volatile int*)&app->LoadState != cAppMan::kLoadIdle;
}

int PlatInputLinesRead(void)
{
    cPadCache* pads = (cPadCache*)PadCache;
    if (!pads)
        return -1;
    int unread = (int)((pads->CacheWritePos + 30 - pads->CacheReadPos - 1) % 30);
    return PlatInputFrame() + 1 - unread;
}

void PlatCheatsTick(int resimulated)
{
    cGame* game = SSXApp ? SSXApp->Game : 0;
    if (!game || !game->AI)
        return;
    const int tick = game->AI->AITick;
    if (Replaying()) {
        gOps.numPending = 0;            // (the commands refuse in a replay)
    } else if (!resimulated) {
        if (tick < gOps.lastLiveTick)   // a restart or another event: the changes kept were another race's
            gOps.count = gOps.full = 0;
        gOps.lastLiveTick = tick;
        for (int i = 0; i < gOps.numPending; i++) {
            if (gOps.count >= kMaxOps) {
                if (!gOps.full)
                    PlatConsolePrint("console: %d rider changes in this race: the next ones are not made", kMaxOps);
                gOps.full = 1;
                break;
            }
            gOps.pending[i].tick = tick;
            gOps.op[gOps.count++] = gOps.pending[i];
        }
        gOps.numPending = 0;
    }
    for (int i = 0; i < gOps.count; i++)
        if (gOps.op[i].tick == tick)
            ApplyOp(gOps.op[i]);
}

void PcHubLodgeFrame(void);     // pc/hub/hublodge.cpp (round K6)
extern "C" void PcTestCtlFrame(void);  // pc/testctl.cpp (round K15)

void PlatCheatsFrame(void)
{
    SpectralFrame();
    TickLogFrame();
    SyncLogFrame();
    RateLogFrame();
    ArenaFrame();
    FpGuardTestFrame();
    PcFreeCamFrame();           // round FCAM: the free camera's inputs, pose and freeze (pc/freecam.cpp)
    PcThumbsFrame();            // round TH: a thumbnail shot, the thumbnail run (pc/tracks/thumbs.cpp)
    PcTestCtlFrame();           // round K15: a test script's live commands (pc/testctl.cpp; a development build's)
    PcHubLodgeFrame();          // round K6: the online lodge's test steps (pc/hub/hublodge.cpp; no hub page pumps)
}
