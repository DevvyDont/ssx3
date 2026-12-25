// pc/net/statehash.cpp: the per-tick state hash of the simulation (online N0b; docs/online/DESIGN.md §4.8,
// docs/online/DETERMINISM.md). Host build only.
//
// Two machines (or a run and its rollback replay) that simulate the same ticks must end each tick with the same
// state. The hash covers the simulation's named numeric fields, never raw memory: the game's structs hold pointers
// (different on every run), padding and uninitialised host stack words (CollideInfo, NP2). Per rider: position and
// rotation, the matrices, the velocities, the 19 slewed control channels, the motion state and flags, the timers and
// boost meter, the ground contact, the course path and ranking, the per-opponent table, the attributes (round N3F:
// the inputs of cBEStatInterface's attribute getters); then the race clocks (on an imported track with its
// behaviours' state, round TN: pc/tracks/sim.h) and the three random streams, a group each (BXrandom, AIrandom,
// GMrandom). Each group is a 32-bit FNV-1a over the fields' bit patterns (floats as their
// IEEE bits: -0 and +0 differ, as they may in later ticks), and the tick's hash a 64-bit FNV-1a over
// the groups, so a difference names its group (tools/online/compare_runs.py).
//
// The hook tick_end (cGame::update, after a simulated tick's updates; include/pc_hook.h) writes one line per tick
// when SSX3_STATE_HASH=1: to the file SSX3_STATE_HASH_FILE names (a header line, then the lines), else to the log
// ("[hash] ..."). A line: AI tick, race tick (cAI::EventTimerTick), AI state, the 64-bit hash, then the 64 group
// hashes (8 hex digits; "0" for a rider slot that is empty). SSX3_EXIT_TICK=N ends the process (exit(0), the
// atexit reports run) at the end of the first tick whose race tick reaches N: a scripted run's clean stop.
//
// It only reads the game's state (cRider::getMotionState reads a field) and allocates nothing from the game's heap,
// so the race is the same with it on or off; like the input recorder it reads its keys from the environment, not
// PcSettingOr (pc/README.md "Classic": features with no effect on the game are exempt). Online rollback (N0a) will
// call PcStateHash for confirmed ticks itself.
#include <stdio.h>
#include <string.h>

#define SKIP_ASM 1
#define HOST 1
#include "pc_hook.h"
#include "ai/ai.h"
#include "ai/rider.h"
#include "main/game.h"
#include "be/bedbprofile.h"

#include "../../host/plat/hostlog.h"
#include "../ctm/ctm.h"
#include "../tracks/sim.h"
#include "statehash.h"

// (no <stdlib.h>: its int64_t is not the game headers' one; host/plat/cheats.cpp does the same)
extern "C" char* getenv(const char* name);
extern "C" int atoi(const char* s);
extern "C" void exit(int status);

extern "C" const unsigned int BXrandom[6];     // bx/bxrandom.cpp: the game's main generator (cBxPseudoRng, 0x18)
extern "C" const unsigned int AIrandom[6];     // the AI's generator (AIrand, AIrandf)
extern "C" const unsigned int GMrandom[6];     // main/gamestate.cpp: the game generator networked players share
extern tBEStatDB cBEStatInterface_currentStat[][10];    // be/beintplayer, [3][10]: the attributes a race reads
extern tBEStatDefault cBELibrary_statDefault[];         // be/belibrary: each character's start and maximum levels
int cBELibrary_getProfileIndex(int index);              // be/belibrary: a race rider's profile (2: a computer)
signed char cBELibrary_getCharacterID(int index);       // be/belibrary: a race rider's character
int cBENewPlayerInterface_isMissionMan(int index);      // be: a mission rider (its attributes are 0.5)
extern "C" int cBEBAGTInterface_chooseUberVar(const void* self, int rider, int idx, int second)
    __asm__("chooseUberVar__C16cBEBAGTInterfaceiii");  // be/beintbagt
extern "C" int PcRaceUberGrab(int g);                    // pc/net/race.cpp: the grabs with ubers (kGrabDB indices)

namespace {

/** A 32-bit FNV-1a over 32-bit words, each added as its four bytes, low first. */
struct sFnv32 {
    unsigned int h;
    sFnv32() : h(2166136261u) {}
    void word(unsigned int w)
    {
        for (int i = 0; i < 4; i++, w >>= 8)
            h = (h ^ (w & 0xFF)) * 16777619u;
    }
    void i(int v) { word((unsigned int)v); }
    void f(float v)
    {
        unsigned int w;
        memcpy(&w, &v, sizeof w);
        word(w);
    }
    void v4(const t4Vector& v) { f(v.x); f(v.y); f(v.z); f(v.w); }
    void m4(const t4Matrix& m)
    {
        for (int r = 0; r < 4; r++)
            v4(m.row[r]);
    }
};

const char* const kRiderGroups[kStateHashGroupsPerRider] = {
    "pos", "mat", "vel", "slew", "motion", "timers", "ground", "path", "rel", "stats"};
const char* const kGlobalGroups[kStateHashGlobalGroups] = {"clock", "rand.bx", "rand.ai", "rand.gm"};

/** Rider @p r's group @p g (kRiderGroups' order). */
unsigned int RiderGroup(cRider* r, int g)
{
    sFnv32 h;
    switch (g) {
    case 0:     // pos: where the rider is and how it is turned
        h.v4(r->mPosition);
        h.v4(r->mRotation);
        break;
    case 1:     // mat: the root pose and the world matrix built from them
        h.m4(r->RiderRoot);
        h.m4(r->mMatrix);
        break;
    case 2:     // vel
        h.v4(r->mVelocity);
        h.v4(r->GroundVelocity);
        h.v4(r->mImpulse);
        h.f(r->mSpinRate);
        h.f(r->mFlipRate);
        h.f(r->mSmoothedHeading);
        h.f(r->VerticalJump);
        break;
    case 3:     // slew: the slewed control channels (current, rate, target)
        for (int i = 0; i < (int)(sizeof r->mSlewed / sizeof r->mSlewed[0]); i++) {
            h.f(r->mSlewed[i].cur);
            h.f(r->mSlewed[i].rate);
            h.f(r->mSlewed[i].target);
        }
        break;
    case 4:     // motion: the motion state and the riding modes
        h.i(r->getMotionState());
        h.i(r->mWasFlipped);
        h.i(r->IsRidingFakie);
        h.i(r->IsGoofyStance);
        h.i(r->RailslideMode);
        h.i(r->HandplantMode);
        h.i(r->PressMode);
        h.i(r->mBoostMode);
        h.i(r->mAllowNaturalAir);
        h.i(r->mUberLevel);
        h.i(r->ConsecutiveAirFrames);
        h.i(r->DidPop ? 1 : 0);
        h.i(r->RidingFlexRail ? 1 : 0);
        h.i(r->InTunnel);
        h.i(r->DangerLevel);
        h.i(r->ReactionEventTick);
        h.i(r->ReactionEventType);
        break;
    case 5:     // timers: power-ups, uber, the boost meter, the race's own ticks, punches
        h.f(r->mPowerUpBoostTimer);
        h.f(r->mPowerUpTrickTimer);
        h.f(r->mUberTimer);
        h.f(r->BoostPowerBar);
        h.f(r->mBoostStrength);
        h.f(r->mTimeScale);
        h.f(r->mBoostMaxSpeed);
        h.f(r->JumpHeldSec);
        h.f(r->ProximityActionDelay);
        h.f(r->mFinishTime);
        h.i(r->mStartTick);
        h.i(r->mFinishTick);
        h.i(r->mPenaltyTicks);
        h.i(r->mDidNotFinish);
        h.i(r->mEndOfTheWorldTimer);
        h.i(r->LastPunchTick);
        h.f(r->PunchStrength);
        h.v4(r->PunchVect);
        break;
    case 6:     // ground: the contact the physics sees
        h.v4(r->mGroundNormal);
        h.v4(r->LastGroundNormal);
        h.v4(r->DampGroundNormal);
        h.v4(r->mGroundForward);
        h.v4(r->mGroundSide);
        h.v4(r->HalfPipeNormal);
        h.v4(r->mGroundContactPoint);
        h.i(r->mGroundMaterial);
        h.i(r->mSurfaceType);
        h.i(r->TestSurfaceType);
        h.f(r->SnowOffset);
        h.f(r->mImpactAccum);
        h.f(r->mImpactAccum2);
        break;
    case 7:     // path: the course path, the ranking and the AI's rubber band
        h.v4(r->PathPos);
        h.v4(r->IntersectPos);
        h.v4(r->AimTargetPos);
        h.f(r->PrevPathParam);
        h.f(r->PathParam);
        h.f(r->PathDistXY);
        h.f(r->PathHeading);
        h.f(r->mDistToFinish);
        h.f(r->MinDistanceLeft);
        h.f(r->TotalPathDistance);
        h.i(r->NumPathEventsCur);
        h.i(r->RaceRanking);
        h.i(r->PrevRanking);
        h.f(r->mRubberBandBehind);
        h.f(r->mRubberBandAhead);
        h.i(r->mGlueStrengthLevel);
        h.i(r->PissedOff);
        h.i(r->PissedAIIndex);
        h.i(r->PissedOffType);
        break;
    case 9: {   // stats (round N3F): what the attribute getters read (be/beintstat, beintplayer): the rider's
                // profile and character, their row of the working table, the character's maxima, the forced level;
                // round DS: what the uber getters read (be/beintbagt)
        int p = cBELibrary_getProfileIndex(r->mAIIndex), c = cBELibrary_getCharacterID(r->mAIIndex);
        h.i(p);
        h.i(c);
        if (p >= 0 && p < 3 && c >= 0 && c < 10) {
            const signed char* v = &cBEStatInterface_currentStat[p][c].cSpeed;
            const signed char* m = &cBELibrary_statDefault[c].cMaxSpeed;
            for (int k = 0; k < kATTRIB_NUM; k++) {
                h.i(v[k]);
                h.i(m[k]);
            }
        }
        h.i(r->mStatsIndex);
        h.i(cBENewPlayerInterface_isMissionMan(r->mAIIndex));
        // round DS (SESSION.md section 37): the rider's uber tricks, each grab's two variants as the uber getters
        // choose them (cBEBAGTInterface::chooseUberVar: the staged trick records, a career's store choice): a machine
        // that rides another choice differs from the race's first tick, not at the trick (0.6.2's r0.mat at 2490)
        for (int g = 0; g < 6; g++) {
            h.i(cBEBAGTInterface_chooseUberVar(0, r->mAIIndex, PcRaceUberGrab(g), 0));
            h.i(cBEBAGTInterface_chooseUberVar(0, r->mAIIndex, PcRaceUberGrab(g), 1));
        }
        break;
    }
    default:    // rel: the per-opponent table (rider-vs-rider timing)
        for (int i = 0; i < 6; i++) {
            const sRiderPair& p = r->mRelations[i];
            h.i(p.mValid);
            h.i(p.IsHuman);
            h.f(p.mDistance);
            h.f(p.mAngle);
            h.i(p.CollideTick);
            h.i(p.OverlapTick);
            h.i(p.PunchTick);
            h.i(p.mAggressive);
            h.i(p.LastTauntTick);
        }
        break;
    }
    return h.h;
}

/** Global group @p g (kGlobalGroups' order) of @p ai's race. */
unsigned int GlobalGroup(const cAI* ai, int g)
{
    sFnv32 h;
    if (g == 0) {               // clock: the AI's state and clocks
        h.i(ai->CurrentAIState);
        h.i(ai->AITick);
        h.i(ai->EventTimerTick);
        h.i(ai->EndOfRaceTimer);
        h.i(ai->NumberOfRidersAllocated);
        if (unsigned int track = PcTracksSimHash())
            h.word(track);      // round TN: an imported track's behaviours (pc/tracks/sim.h; none on SSX 3's own)
        if (unsigned int career = PcCtmSimHash())
            h.word(career);     // round K1: a career segment's ridden records and reward streams (pc/ctm/ctm.h)
    } else {                    // rand.bx, rand.ai, rand.gm: the random streams' states, one group each
        const unsigned int* s = g == 1 ? BXrandom : g == 2 ? AIrandom : GMrandom;
        for (int i = 0; i < 6; i++)
            h.word(s[i]);
    }
    return h.h;
}

struct sOut {
    int on;                     // -1: not read yet
    int exitTick;               // SSX3_EXIT_TICK, -1: none
    FILE* file;                 // SSX3_STATE_HASH_FILE, else 0: the log
    int lines;
    int newest;                 // round N4B: the AI tick of the newest first-run line (-1: none)
    int rerunFrom, rerunUntil;  // PcStateHashRestored: the re-run's AI ticks (rerunUntil -1: none)
};
sOut sHash = {-1, -1, 0, 0, -1, -1, -1};

/** Reads SSX3_STATE_HASH, SSX3_STATE_HASH_FILE and SSX3_EXIT_TICK once; opens the file and writes its header. */
void Init()
{
    const char* on = getenv("SSX3_STATE_HASH");
    const char* path = getenv("SSX3_STATE_HASH_FILE");
    const char* ex = getenv("SSX3_EXIT_TICK");
    sHash.on = on && *on && *on != '0';
    sHash.exitTick = ex && *ex ? atoi(ex) : -1;
    if (sHash.on && path && *path) {
        sHash.file = fopen(path, "w");
        if (!sHash.file)
            HostLog("hash", "SSX3_STATE_HASH_FILE: cannot write %s: hashes go to the log", path);
    }
    if (sHash.on && sHash.file) {
        fprintf(sHash.file, "# ssx3 state hash v1, build %s: AI tick, race tick, AI state, hash, then", HostBuildRev());
        for (int i = 0; i < kStateHashGroups; i++)
            fprintf(sHash.file, " %s", PcStateHashGroupName(i));
        fputc('\n', sHash.file);
    }
    if (sHash.on)
        HostLog("hash", "SSX3_STATE_HASH: a line per tick to %s", sHash.file ? path : "the log");
    if (sHash.exitTick >= 0)
        HostLog("hash", "SSX3_EXIT_TICK: the run ends at race tick %d", sHash.exitTick);
}

/** Writes one hash line (@p prefix, then AI tick, race tick, AI state, the hash, the group hashes). */
void WriteLine(const char* prefix, const cAI* ai, unsigned long long h, const unsigned int* g)
{
    char line[2 + 16 + 3 * 12 + kStateHashGroups * 9 + 8];
    int n = snprintf(line, sizeof line, "%s%d %d %d %016llx", prefix, ai->AITick, ai->EventTimerTick,
                     ai->CurrentAIState, h);
    for (int i = 0; i < kStateHashGroups && n < (int)sizeof line; i++)
        n += snprintf(line + n, sizeof line - n, g[i] ? " %08x" : " 0", g[i]);
    if (sHash.file) {
        fprintf(sHash.file, "%s\n", line);
        if (++sHash.lines % 600 == 0)
            fflush(sHash.file);
    } else {
        HostLog("hash", "%s", line);
    }
}

} // namespace

extern "C" unsigned long long PcStateHash(const struct cAI* ai, unsigned int* groups)
{
    unsigned long long h = 14695981039346656037ull;
    for (int i = 0; i < kStateHashGroups; i++) {
        unsigned int g;
        if (i < kStateHashGroupsPerRider * kStateHashRiders) {
            int ri = i / kStateHashGroupsPerRider;
            cRider* r = ri < ai->NumberOfRidersAllocated ? ai->Riders[ri] : 0;
            g = r ? RiderGroup(r, i % kStateHashGroupsPerRider) : 0;
        } else {
            g = GlobalGroup(ai, i - kStateHashGroupsPerRider * kStateHashRiders);
        }
        if (groups)
            groups[i] = g;
        for (int b = 0; b < 4; b++, g >>= 8)
            h = (h ^ (g & 0xFF)) * 1099511628211ull;
    }
    return h;
}

extern "C" const char* PcStateHashGroupName(int i)
{
    static char names[kStateHashGroups][16];
    if (i < 0 || i >= kStateHashGroups)
        return "?";
    if (!names[i][0]) {
        if (i < kStateHashGroupsPerRider * kStateHashRiders)
            snprintf(names[i], sizeof names[i], "r%d.%s", i / kStateHashGroupsPerRider,
                     kRiderGroups[i % kStateHashGroupsPerRider]);
        else
            snprintf(names[i], sizeof names[i], "%s", kGlobalGroups[i - kStateHashGroupsPerRider * kStateHashRiders]);
    }
    return names[i];
}

int PcStateHashMotionGroup(int i)
{
    return i >= 0 && i < kStateHashGroupsPerRider * kStateHashRiders
           && (i % kStateHashGroupsPerRider == 0 || i % kStateHashGroupsPerRider == 2);     // pos, vel
}

/**
 * The state hash's part of the hook tick_end (cGame::update, after a simulated tick's AI, world script, crowd and
 * particle updates; include/pc_hook.h, pc/hooks.cpp: never for a re-simulated tick): with SSX3_STATE_HASH=1, the
 * tick's state hash line; with SSX3_EXIT_TICK=N, the end of the run once the race clock reaches N. Off (and outside a
 * race): returns at once.
 * @param game the game module that has just simulated a tick
 */
extern "C" void PcStateHashTickEnd(struct cGame* game)
{
    if (sHash.on < 0)
        Init();
    if (!sHash.on && sHash.exitTick < 0)
        return;
    const cAI* ai = game ? game->AI : 0;
    if (!ai || ai->NumberOfRidersAllocated <= 0)
        return;
    if (sHash.on) {
        unsigned int g[kStateHashGroups];
        unsigned long long h = PcStateHash(ai, g);
        if (sHash.rerunUntil >= 0 && (ai->AITick < sHash.rerunFrom || ai->AITick > sHash.rerunUntil))
            sHash.rerunUntil = -1;  // past the abandoned timeline's newest tick (or a reload: the AI tick went back)
        if (sHash.rerunUntil < 0)
            sHash.newest = ai->AITick;
        WriteLine(sHash.rerunUntil >= 0 ? "c " : "", ai, h, g);
    }
    if (sHash.exitTick >= 0 && ai->EventTimerTick >= sHash.exitTick) {
        HostLog("hash", "SSX3_EXIT_TICK: race tick %d (AI tick %d) reached: exiting", ai->EventTimerTick, ai->AITick);
        if (sHash.file)
            fclose(sHash.file);
        sHash.file = 0;
        exit(0);
    }
}

/**
 * A tick re-simulated by an online rollback (pc/net/rollback.cpp: the correction of a predicted tick): with
 * SSX3_STATE_HASH=1, its line again, prefixed "c " (round N3I). The file's first-run line of that AI tick holds the
 * prediction; the last "c" line of the tick, the state the confirmed inputs gave (what the server's own line holds).
 * tools/online/compare_runs.py --corrected applies them; without it they are skipped.
 * @param game the game module that has just re-simulated a tick
 * @param h    the tick's hash (PcStateHash)
 * @param g    its group hashes
 */
extern "C" void PcStateHashRestored(int aiTick)
{
    sHash.rerunFrom = aiTick - 2;
    sHash.rerunUntil = sHash.newest >= aiTick - 2 ? sHash.newest : -1;
}

extern "C" void PcStateHashCorrected(struct cGame* game, unsigned long long h, const unsigned int* g)
{
    if (sHash.on < 0)
        Init();
    const cAI* ai = game ? game->AI : 0;
    if (sHash.on && ai && ai->NumberOfRidersAllocated > 0)
        WriteLine("c ", ai, h, g);
}
