// pc/net/marathon.cpp: the Marathon runs online (round MR, fork issue #24; docs/online/MODES_ONLINE.md section 18).
// Host build only; a descriptor race on game path 0 with a peak event (6-11) at its peak's backcountry, off otherwise.
//
// SSX 3's peak runs are the career's time and points challenges down a whole peak (Peak 1: Happiness, HUB_A, Snow
// Jam, HUB_B, BRA2's finish; All Peak: the mountain from The Throne). The 2003 game runs them for one rider on the
// career's world: each location the rider reaches is loaded and activated for it (cSectionMan::load / activate: a
// SectionLoad state, a TrackStart, the AI restarted), and its path file replaces the one path system (gPaths) and
// re-attaches the rider (cAI::swaploadInjectedPathFile). For 2-6 riders:
//  - The world is Free Ride's (pc/net/freeride.cpp, round OF1-FR): every rider's locations resident, the section
//    commits staged on the tick, the event triggers, missions, money and collectibles off. Its sections switch no game
//    state, so the run is one event from the gate to the last finish.
//  - The event: the descriptor's submit sets up the event's handler as the 2003 game's restart of a peak event does
//    (cOVTemplateDialog: the next location, cGameModeMan::initGameMode), which the game's load expects for events 6-11.
//  - Each rider's paths (hook marathon_paths in swaploadInjectedPathFile, ai_rider in cAI::update): a location's path
//    file, as the game's rule accepts it (the hubs' race or points file for the challenges), becomes that location's
//    own path system here instead of replacing gPaths; each rider is attached to the system of its current location
//    once it is resident (cRider::initPath, as the game's swap does for its rider), and gPaths holds the rider's own
//    system while it updates (the start location's, the game's own, between riders).
//  - The finish (hook freeroam_finish): in a challenge the game counts a finish line by the run's one location (the
//    last course of the peak's run: BRA2 is in its list); here by the location of the path file the rider rides.
//  - The result (hook net_event_finish): the handler grades one rider against the peak's goal; here, once every rider
//    is done, the riders are ranked: by time in a race (did-not-finish last: the handler's clock, the peak's easiest
//    goal, is the cut-off), by points in a points run.
// The riders' path attachments are simulation state (one page in the rollback set); the path systems are made at a
// section commit's load, which no rollback crosses (freeride.cpp's fence), and are only read after.
// Round K14: a career world segment (pc/ctm/world.cpp: "career 1/2" with "freeride 1") takes the same per-location
// path systems (Paths mode "world": none of the run's finish, result, HUD, bot or measure). Offline the career's one
// path system is the last location's the stream loaded (cAI::swaploadInjectedPathFile on each location's load), so a
// reset, a finish zone's and the AI read the location the rider rides; a world segment kept its start's (K2's open
// item). Each rider rides its location's here (the location it approaches once loaded, else its current one: the
// swap's order), and outside the riders' passes gPaths is rider 0's, the race's location's (the one system offline's
// world scripts read). Round K14's Session points read a rider's own system (PcNetPathsStartpoint).
#include <stdio.h>
#include <string.h>

#define SKIP_ASM 1
#define HOST 1
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Weverything"
#include "ai/ai.h"
#include "animation/rideranimbase.h"
#include "ai/player.h"
#include "ai/rider.h"
#include "ai/ridermetrix.h"
#include "be/beintnewrace.h"
#include "fe/hudradar.h"
#include "main/game.h"
#include "main/gamemode.h"
#include "main/gamemodehandler.h"
#include "main/sectionman.h"
#include "main/ssxapp.h"
#include "path/basepath.h"
#include "path/pathsys.h"
#include "path/trackpath.h"
#include "replay/replay.h"
#pragma clang diagnostic pop

#include "../../host/plat/hostlog.h"
#include "../ctm/event.h"
#include "../ctm/gear.h"
#include "format.h"
#include "freeride.h"
#include "marathon.h"
#include "pc_hook.h"
#include "race.h"
#include "rollback.h"

extern "C" char* getenv(const char* name);  // not <stdlib.h>: its ulong clashes with common.h's
extern "C" int PcNetGlueBot(struct cGame* game, int rider, float* v);  // pc/net/netglue.cpp
extern "C" int PcNetFreeRideRiderLocation(int rider, int next);        // pc/net/freeride.cpp
extern "C" int cAI_isRaceFinished(void* ai)
    __asm__("isRaceFinished__3cAI");                           // ai/ai: every human has crossed
extern int cGameModeMan_iRanking[];                                    // main/gamemode: each rider's place (0-based)
extern int cGameModeMan_iCharRank[];                                   // main/gamemode: the rider at each place
extern cGameModeHandler* cGameModeMan_aHandler[];                       // main/gamemode: the event handlers
extern int cBENewRaceInterface_mNextLocation_mr __asm__("cBENewRaceInterface_mNextLocation");
extern char gPaths[];
void cMemMan_free(void* p);
extern char* cHUDRadar_markerTable;                                    // fe/ovstatetrophy: the course data's markers
extern int cHUDRadar_ridersResetFlag;                                  // ... its riders' table waits for an update
extern "C" void clearRadarCourseData(void);

namespace {

enum {
    kRiders = 6,
    kLocations = 22,            // eBELocationID 0 .. 21: the locations whose path files the game takes (lvl < 22)
    kTimeHandler = 4,           // cGameModeMan_aHandler[4]: cGMTimeHandler (events 6-8)
    kPointHandler = 7,          // cGameModeMan_aHandler[7]: cGMPointHandler (events 9-11)
};

/** The simulation state: one page in the rollback set. */
struct Sim {
    int on;                     // the run's first rider update has adopted the start location's path system
    int attached[kRiders];      // the location whose path system each rider rides (-1: the game's own, gPaths)
    int switches;               // re-attachments so far (the log)
    float progress[kRiders];    // round MH: each rider's progress along the run at the last places (Progress)
    char pad[4096 - 4 - kRiders * 4 - 4 - kRiders * 4];
} __attribute__((aligned(4096)));
Sim sSim;
typedef char SimIsOnePage[sizeof(Sim) == 4096 ? 1 : -1];

/** The loaded run and this machine's view (outside the rollback set). */
struct Cfg {
    int on;                     // the loaded descriptor is a Marathon run
    int event;                  // 6-11
    int location;               // 14-16: the run's start (its peak's backcountry)
    int humans;
    int reattaching;            // 1 while PcNetMarathonRider re-attaches a rider (freeroam_spawn leaves it alone)
    int bots;                   // SSX3_MARATHON_BOTS
    int lastLogged[kRiders];    // the last attachment logged per rider (a re-simulated tick logs nothing)
    int botLoc[kRiders];        // round MR2: the location whose run-out the bot last followed, + 1 (the log)
    int character[kRiders];     // the descriptor's characters and cheat characters (marathon_lineup)
    int cheat[kRiders];
    int world;                  // round K14: a career world segment: the per-location path systems only (no run)
};
Cfg sCfg;

/**
 * The path systems by location: made from each location's path file as it arrives (a section commit's load, or the
 * start location's own load, adopted from gPaths), kept for the whole run and only read after (no rollback crosses
 * the commit that made one). The start location's is the game's own (gPaths' data: the game's unload frees it).
 */
cPathSys sSets[kLocations];
int sHave[kLocations];          // 1: sSets[i] holds location i's path file
int sGamePaths = -1;            // the location whose system is the game's own (gPaths' data at the run's start)

cPathSys* Paths()
{
    return (cPathSys*)(void*)gPaths;
}

/** Round K14: the per-location path systems run (a Marathon run, or a career world segment's). */
bool PathsOn()
{
    return (sCfg.on || sCfg.world) && PcRaceActive();
}

/** The peak a run's event belongs to: 0-2, or -1. */
int PeakOf(int event)
{
    return event >= kGAMEEVENT_TIME_PEAK1 && event <= kGAMEEVENT_TIME_PEAK3 ? event - kGAMEEVENT_TIME_PEAK1
           : event >= kGAMEEVENT_POINTS_PEAK1 && event <= kGAMEEVENT_POINTS_PEAK3 ? event - kGAMEEVENT_POINTS_PEAK1
           : -1;
}

bool Points()
{
    return sCfg.event >= kGAMEEVENT_POINTS_PEAK1;
}

bool Quiet()
{
    return PcRollbackResimulating() != 0;
}

/** The handler of the loaded run, when it is the game's current one. */
bool HandlerOn()
{
    const cGameModeMan* gm = SSXApp ? SSXApp->GameModeMan : 0;
    return gm && (gm->iCurrModeHandler == kTimeHandler || gm->iCurrModeHandler == kPointHandler);
}

/** gPaths := location @p loc's path system (the game's own when -1 or not held). */
void Install(int loc)
{
    if (loc >= 0 && loc < kLocations && sHave[loc])
        *Paths() = sSets[loc];
    else if (sGamePaths >= 0)
        *Paths() = sSets[sGamePaths];
}

/** The run's first rider update: the start location's path system, the game's own, adopted; every rider on it. */
void SetUp()
{
    if (sSim.on)
        return;
    memset(&sSim, 0, sizeof sSim);
    sSim.on = 1;
    if (sGamePaths < 0 && Paths()->m_bIsFileLoaded) {
        sGamePaths = sCfg.location;
        sSets[sGamePaths] = *Paths();
        sHave[sGamePaths] = 1;
    }
    for (int r = 0; r < kRiders; r++) {
        sSim.attached[r] = sGamePaths;
        sCfg.lastLogged[r] = sGamePaths;
    }
    if (!Quiet())
        HostLog("marathon", "the %s paths: location %d's (the game's own: %d AI paths, %d track paths)",
                sCfg.world ? "career world's" : "run's", sGamePaths, Paths()->NumAIPaths, Paths()->NumTrackPaths);
}

/** Round K14: outside the riders' passes: a run's the game's own; a career world's rider 0's (the race's location). */
int Between()
{
    return sCfg.world && sSim.on ? sSim.attached[0] : sGamePaths;
}

/**
 * The location rider @p r should ride the paths of: the one it approaches (the world scripts' Section Load, per rider
 * in Free Ride's world) once that location's path system is here, as the game swaps a location's file in when the
 * location's load brings it (before the rider enters); else its current one (Section Activate); else the one it has.
 */
int Want(int r)
{
    const int next = PcNetFreeRideRiderLocation(r, 1);
    if (next >= 0 && next < kLocations && sHave[next])
        return next;
    const int cur = PcNetFreeRideRiderLocation(r, 0);
    if (cur >= 0 && cur < kLocations && sHave[cur])
        return cur;
    return sSim.attached[r];
}

/** True while a replay plays (cReplay::State 1-9, 13, 14: the results' background replay re-simulates from frames). */
bool Replaying()
{
    const int st = SSXApp && SSXApp->Game && SSXApp->Game->Replay ? SSXApp->Game->Replay->State : kGameRecording;
    return (st > kGameRecording && st < kPreRace) || st == kReplayEnd || st == kReplayPaused;
}

/** A replay frame's path id: the location (bits 16-23, + 1) and the index in its path system (0xFFFF: none). */
int Encode(int loc, int index)
{
    return (loc + 1) << 16 | (index >= 0 ? index : 0xFFFF);
}

void ResetMeasure();            // round MH: the run's measure forgotten (below)
void LogPlaces(int rider);

} // namespace

extern "C" int PcNetMarathonKind(const PcRaceDesc* d)
{
    if (!d || d->gamePath != kGAMEPATH_WORLDCIRCUIT || PeakOf(d->gameEvent) < 0)
        return 0;
    return d->gameEvent >= kGAMEEVENT_POINTS_PEAK1 ? 2 : 1;
}

extern "C" int PcNetMarathonRiderLocation(int rider)
{
    return PcNetMarathonOn() && rider >= 0 && rider < kRiders ? sSim.attached[rider] : -1;
}

extern "C" void PcNetMarathonLoad(const PcRaceDesc* d)
{
    memset(&sSim, 0, sizeof sSim);
    const int on = PcNetMarathonKind(d) != 0;
    memset(sHave, 0, sizeof sHave);         // (the last run's systems: freed at its game's unload)
    sGamePaths = -1;
    memset(&sCfg, 0, sizeof sCfg);
    ResetMeasure();
    if (!on && d && d->fr.on && d->ctm.on) {   // round K14: a career world segment: each location's paths
        sCfg.world = 1;
        sCfg.location = d->location;
        sCfg.humans = d->humans;
        HostLog("marathon", "a career world segment: each location's path system kept, each rider on its location's "
                "(as the offline career's swap), from location %d", d->location);
        return;
    }
    if (!on)
        return;
    sCfg.on = 1;
    sCfg.event = d->gameEvent;
    sCfg.location = d->location;
    sCfg.humans = d->humans;
    for (int i = 0; i < kRiders; i++) {
        sCfg.character[i] = i < d->riders ? d->slot[i].character : -1;
        sCfg.cheat[i] = i < d->riders ? d->slot[i].cheatCharacter : -1;
    }
    const char* b = getenv("SSX3_MARATHON_BOTS");
    sCfg.bots = b && *b == '1';
    HostLog("marathon", "a Marathon run: event %d (%s, Peak %d's), location %d, %d humans%s", d->gameEvent,
            Points() ? "points" : "time", PeakOf(d->gameEvent) + 1, d->location, d->humans,
            sCfg.bots ? "; test: the other slots ride the input bot (SSX3_MARATHON_BOTS)" : "");
}

extern "C" const char* PcNetMarathonName(int event)
{
    // the 2003 game's names for its peak runs (DATA/LOCALE: kT_EventPk1Race "Peak 1 Race", kT_EventPk2Race "Peak 2
    // Race", kT_EventAllPeakRace "All Peak Race"; the points runs' kT_EventPk1Jam .. "All Peak Jam")
    static const char* const kNames[3] = {"Peak 1", "Peak 2", "All Peak"};
    const int peak = PeakOf(event);
    return peak >= 0 ? kNames[peak] : "";
}

extern "C" int PcNetMarathonTitle(int event, int format, char* buf, int size)
{
    if (PeakOf(event) < 0 || !buf || size <= 0)
        return 0;
    const char* mode = event < kGAMEEVENT_POINTS_PEAK1 ? "Race" : format == kPcRaceFormatShowoff ? "Showoff" : "Jam";
    snprintf(buf, (size_t)size, "%s %s", PcNetMarathonName(event), mode);
    return 1;
}

extern "C" int PcNetMarathonOn(void)
{
    return sCfg.on && PcRaceActive();
}

extern "C" int PcNetMarathonLoaded(void)
{
    return sCfg.on;
}

extern "C" int PcNetMarathonCheck(const PcRaceDesc* d, char* err, int errSize)
{
    const int peak = PeakOf(d->gameEvent);
    if (d->gamePath != kGAMEPATH_WORLDCIRCUIT || peak < 0)
        return 1;
    const int mode = d->gameEvent >= kGAMEEVENT_POINTS_PEAK1 ? kGAMEMODE_PNTSCHALLENGE : kGAMEMODE_TIMECHALLENGE;
    if (d->gameMode != mode || d->location != kLOCATION_ABC1 + peak || d->ai || d->mission || d->fr.on
        || d->match.heats > 1) {
        snprintf(err, (size_t)errSize, "a Marathon run (event %d) is mode %d at location %d, humans only, one heat "
                 "(mode %d, location %d, ai %d, mission %d, freeride %d, heats %d)", d->gameEvent, mode,
                 kLOCATION_ABC1 + peak, d->gameMode, d->location, d->ai, d->mission, d->fr.on, d->match.heats);
        return 0;
    }
    return 1;
}

extern "C" void PcNetMarathonSubmit(const PcRaceDesc* d)
{
    if (!sCfg.on || !d || !SSXApp || !SSXApp->GameModeMan)
        return;
    cBENewRaceInterface_mNextLocation_mr = d->location;     // (cOVTemplateDialog's restart of a peak event)
    SSXApp->GameModeMan->initGameMode(d->gameEvent);
    HostLog("marathon", "the event's handler %d set up (cGameModeMan::initGameMode(%d), as the game's restart of a "
            "peak event)", SSXApp->GameModeMan->iCurrModeHandler, d->gameEvent);
}

/**
 * Hook marathon_paths (cAI::swaploadInjectedPathFile, a location's path file the game's rule accepted, before it would
 * replace gPaths): in a running Marathon run the file becomes its location's own path system (a second copy of one,
 * as when a location is loaded again, is freed); the riders are re-attached as they reach it (PcNetMarathonRider).
 * Before the run's first update (the start location's load) the game swaps it in as always.
 * @param section  the file's back-end section (its location: 0-21)
 * @param data     the path file (the stream's block; the hook's when handled)
 * @return 1 when handled (the file kept or freed here), 0 for the game's own swap
 */
extern "C" int PcHook_marathon_paths(int section, char* data)
{
    if (sCfg.world && PcRaceActive() && !sSim.on && sGamePaths < 0 && Paths()->m_bIsFileLoaded) {
        sGamePaths = sCfg.location;             // round K14: a career world: the start's system adopted at the first
        sSets[sGamePaths] = *Paths();           // other file (a snapshot joiner's replayed commits come before its
        sHave[sGamePaths] = 1;                  // first rider update)
    }
    if (!PathsOn() || (!sSim.on && !(sCfg.world && sGamePaths >= 0)) || section < 0 || section >= kLocations || !data)
        return 0;
    if (sHave[section]) {
        cMemMan_free(data);
        if (!Quiet())
            HostLog("marathon", "location %d's path file again: its system is kept (the copy freed)", section);
        return 1;
    }
    cPathSys& ps = sSets[section];
    memset(&ps, 0, sizeof ps);
    ps.loadInjectedPaths(data);
    sHave[section] = 1;
    if (!Quiet())
        HostLog("marathon", "location %d's path system: %d AI paths, %d track paths, %d start points", section,
                ps.NumAIPaths, ps.NumTrackPaths, ps.NumStartpoints);
    return 1;
}

extern "C" void PcNetMarathonRider(struct cRider* rider)
{
    if (!PathsOn())
        return;
    if (!sSim.on) {
        if (!rider || !(Paths()->m_bIsFileLoaded || (sCfg.world && sGamePaths >= 0)))
            return;
        SetUp();
    }
    cRider* const rd = rider;
    const int r = rd ? rd->mAIIndex : -1;
    if (r < 0 || r >= kRiders || !rd->isHuman()) {
        Install(Between());                 // between riders (and the run's other riders): the game's own; round
        return;                             // K14: a career world's rider 0's
    }
    const int want = Replaying() ? sSim.attached[r] : Want(r);   // (a replay: the frames' attachments)
    if (want == sSim.attached[r]) {
        Install(want);
        return;
    }
    const int was = sSim.attached[r];
    Install(want);
    sCfg.reattaching = 1;
    rd->initPath(false);                        // as the game's swap re-attaches its rider (initPath(false))
    sCfg.reattaching = 0;
    sSim.attached[r] = want;
    sSim.switches++;
    if (!Quiet() && sCfg.lastLogged[r] != want) {
        sCfg.lastLogged[r] = want;
        HostLog("marathon", "AI tick %d: rider %d rides location %d's paths (was %d): distance left %.0f",
                SSXApp->Game->AI->AITick, r, want, was, rd->MinDistanceLeft);
        if (sCfg.on)
            LogPlaces(r);
    }
}

/**
 * Hook marathon_replay_paths (cRiderHandler::writeToReplayFrame / readFromReplayFrame): the game keeps a rider's track
 * and AI path in a replay frame by their index in gPaths, which outside the rider's update is the start location's
 * system; a Marathon rider's are kept by its own location's (Encode) and put back from it, with the rider's
 * attachment (a replay's ticks then ride that system: PcNetMarathonRider re-attaches no one while a replay plays).
 */
extern "C" void PcHook_marathon_replay_paths(struct cRider* rider, int* ids, int write)
{
    if (!PathsOn() || !sSim.on || !rider || !ids)
        return;
    cRider* const rd = rider;
    const int r = rd->mAIIndex;
    if (r < 0 || r >= kRiders || !rd->isHuman())
        return;
    if (write) {
        const int loc = sSim.attached[r];
        if (loc < 0 || loc >= kLocations || !sHave[loc])
            return;
        ids[0] = Encode(loc, sSets[loc].getTrackPathIndex(rd->TrackPath));
        ids[1] = Encode(loc, sSets[loc].getAIPathIndex(rd->AIPath));
        return;
    }
    const int loc = (ids[0] >> 16) - 1, track = ids[0] & 0xFFFF, aiPath = ids[1] & 0xFFFF;
    if (ids[0] < 0 || loc < 0 || loc >= kLocations || !sHave[loc] || (ids[1] >> 16) - 1 != loc)
        return;                             // (a frame of the game's own: gPaths' indices, as read)
    cPathSys& ps = sSets[loc];
    rd->TrackPath = track < ps.NumTrackPaths ? ps.getTrackPath(track) : 0;
    rd->AIPath = aiPath < ps.NumAIPaths ? ps.getAIPath(aiPath) : 0;
    sSim.attached[r] = loc;
}

namespace {

/** Round LODGE2: the path systems of a co-op rider's own snapshot (PcNetPathsKeep): pointers into its arena. */
struct Kept {
    cPathSys sets[kLocations];
    int have[kLocations], gamePaths;
} sKept;

} // namespace

extern "C" void PcNetPathsKeep(void)
{
    memcpy(sKept.sets, sSets, sizeof sKept.sets);
    memcpy(sKept.have, sHave, sizeof sKept.have);
    sKept.gamePaths = sGamePaths;
}

extern "C" int PcNetPathsKept(void)
{
    return !memcmp(sKept.have, sHave, sizeof sKept.have) && sKept.gamePaths == sGamePaths;
}

extern "C" void PcNetPathsBack(void)
{
    memcpy(sSets, sKept.sets, sizeof sKept.sets);
}

extern "C" int PcNetMarathonReattaching(void)
{
    return sCfg.reattaching;
}

extern "C" bool cPathSys_isStartpoint(void* tbl, int kind, int idx)
    __asm__("isStartpoint__C8cPathSys14tPathStartTypei");   // path/pathsys

extern "C" int PcNetPathsSession(struct cRider* rider, int id)
{
    const int r = rider ? rider->mAIIndex : -1;
    if (!sCfg.world || !sSim.on || r < 0 || r >= kRiders || id < 0)
        return 0;
    const int loc = sSim.attached[r];
    Install(loc);
    const bool ok = cPathSys_isStartpoint(Paths(), 2, id);
    if (ok) {
        sCfg.reattaching = 1;               // (freeride.cpp's spawn leaves the point: the game's own)
        rider->putAtStartpoint(id, kPATH_START_Session);
        rider->cleanupAfterPutAt(true);
        sCfg.reattaching = 0;
    }
    HostLog("marathon", "rider %d %s session point %d of location %d's paths", r, ok ? "put at" : "has no", id, loc);
    Install(Between());
    return ok;
}

extern "C" int PcNetPathsBeside(struct cRider* rider, int mate, const float* pos, const float* dir)
{
    const int r = rider ? rider->mAIIndex : -1;
    if (!sCfg.world || !sSim.on || r < 0 || r >= kRiders || mate < 0 || mate >= kRiders)
        return 0;
    const float len = dir[0] * dir[0] + dir[1] * dir[1];
    const t4Vector at(pos[0], pos[1], pos[2], 1.0f);
    const t4Vector to(len > 1e-6f ? dir[0] : 0.0f, len > 1e-6f ? dir[1] : 1.0f, 0.0f, 0.0f);
    sSim.attached[r] = sSim.attached[mate];
    Install(sSim.attached[r]);
    sCfg.reattaching = 1;
    rider->mMetrix->evReset(true);          // (as cRider::putAtStartpoint)
    rider->setControlState(CS_Cruise);
    rider->setMotionState(MS_Ground);
    rider->putAt(at, to, 0.0f, kAID_CruiseFwd);
    rider->cleanupAfterPutAt(true);
    rider->initPath(false);
    sCfg.reattaching = 0;
    if (!Quiet())
        HostLog("marathon", "rider %d put beside rider %d on location %d's paths", r, mate, sSim.attached[r]);
    Install(Between());
    return 1;
}

namespace {

/** The point of track path @p p nearest @p pos (3D): its distance along the path in @p along; @return the distance. */
float Nearest(const cPath& p, const float* pos, float* along)
{
    float a[3] = {p.Start[0], p.Start[1], p.Start[2]}, best = 3.0e38f, run = 0.0f;
    *along = 0.0f;
    for (int i = 0; i < p.NumNodes; i++) {
        const tPathNode& n = p.Nodes[i];
        float t = (pos[0] - a[0]) * n.Dir[0] + (pos[1] - a[1]) * n.Dir[1] + (pos[2] - a[2]) * n.Dir[2];
        t = t < 0.0f ? 0.0f : t > n.Len ? n.Len : t;
        const float d[3] = {a[0] + n.Dir[0] * t - pos[0], a[1] + n.Dir[1] * t - pos[1], a[2] + n.Dir[2] * t - pos[2]};
        const float d2 = d[0] * d[0] + d[1] * d[1] + d[2] * d[2];
        if (d2 < best) {
            best = d2;
            *along = run + t;
        }
        for (int k = 0; k < 3; k++)
            a[k] += n.Dir[k] * n.Len;
        run += n.Len;
    }
    return best;
}

/** Track path @p p's point @p along its length (clamped to its ends): x, y in @p out. */
void PointAt(const cPath& p, float along, float* out)
{
    float a[3] = {p.Start[0], p.Start[1], p.Start[2]};
    for (int i = 0; i < p.NumNodes; i++) {
        const tPathNode& n = p.Nodes[i];
        if (along <= n.Len || i == p.NumNodes - 1) {
            const float t = along < 0.0f ? 0.0f : along < n.Len ? along : n.Len;
            out[0] = a[0] + n.Dir[0] * t;
            out[1] = a[1] + n.Dir[1] * t;
            return;
        }
        for (int k = 0; k < 3; k++)
            a[k] += n.Dir[k] * n.Len;
        along -= n.Len;
    }
    out[0] = a[0];
    out[1] = a[1];
}

/** Track path @p p's length; its end point (3D) in @p end. */
float EndOf(const cPath& p, float* end)
{
    float len = 0.0f;
    for (int k = 0; k < 3; k++)
        end[k] = p.Start[k];
    for (int i = 0; i < p.NumNodes; i++) {
        for (int k = 0; k < 3; k++)
            end[k] += p.Nodes[i].Dir[k] * p.Nodes[i].Len;
        len += p.Nodes[i].Len;
    }
    return len;
}

} // namespace

/**
 * The input bot's target in a Marathon run (pc/net/netglue.cpp PcNetGlueBot: the test autopilot, SSX3_MARATHON_BOTS
 * and the race server's bot on an absent slot), round MR2. The bot steers at the rider's AI-path look-ahead
 * (IntersectPos), but past a finish line that is not the run's (the backcountry's, DRA4's, ERA5's ...) the game stops
 * switching the rider's AI and track paths (cRider::updateAIPath / updateTrackPath switch only while MinDistanceLeft >
 * 0), so the look-ahead stays where the course's AI paths end, in the finish area, and the bot rode circles there
 * (round MR's riders in DRA4's and ERA5's run-outs). A human rides on: each location's path file carries the run-out
 * to the next station as a track path (DRA4's track 10, ERA5's 8, CRA3's 7, the backcountries' gate paths), and the
 * next station's file re-attaches the rider (MinDistanceLeft positive again). There the bot follows the track paths of
 * the rider's location instead: 2,500 units past the nearest point of the nearest one, on into the path that starts
 * where it ends. The same while the bot is stuck (no drop in ten seconds: it steered the fall line, which in a hollow
 * beside the course (BRA2, All Peak) led back into it).
 * @param rider  the rider
 * @param stuck  1 while the bot is stuck
 * @param out    receives the target (x, y)
 * @return 1 when the target is set here, 0 for the game's look-ahead
 */
extern "C" int PcNetMarathonBotTarget(const struct cRider* rider, int stuck, float* out)
{
    if (!PcNetMarathonOn() || !sSim.on || !rider || (rider->MinDistanceLeft > 0.0f && !stuck))
        return 0;
    const int r = rider->mAIIndex;
    int loc = r >= 0 && r < kRiders ? sSim.attached[r] : -1;
    if (loc < 0 || loc >= kLocations || !sHave[loc])
        loc = sGamePaths;
    if (loc < 0 || loc >= kLocations || !sHave[loc] || sSets[loc].NumTrackPaths <= 0)
        return 0;
    const cPathSys& ps = sSets[loc];
    const float pos[3] = {rider->mPosition.x, rider->mPosition.y, rider->mPosition.z};
    int best = 0;
    float bestD = 3.0e38f, along = 0.0f;
    for (int i = 0; i < ps.NumTrackPaths; i++) {
        float s;
        const float d = Nearest(ps.TrackPaths[i], pos, &s);
        if (d < bestD) {
            bestD = d;
            best = i;
            along = s;
        }
    }
    const float kAhead = 2500.0f, kJoin = 2000.0f;
    const cPath& p = ps.TrackPaths[best];
    float end[3];
    const float len = EndOf(p, end);
    if (along + kAhead <= len) {
        PointAt(p, along + kAhead, out);
        return 1;
    }
    int next = -1;
    float nextD = kJoin * kJoin;
    for (int i = 0; i < ps.NumTrackPaths; i++) {
        const float* st = ps.TrackPaths[i].Start;
        const float d2 = (st[0] - end[0]) * (st[0] - end[0]) + (st[1] - end[1]) * (st[1] - end[1])
                         + (st[2] - end[2]) * (st[2] - end[2]);
        if (i != best && d2 < nextD) {
            nextD = d2;
            next = i;
        }
    }
    if (next < 0)
        PointAt(p, len, out);
    else
        PointAt(ps.TrackPaths[next], along + kAhead - len, out);
    if (r >= 0 && r < kRiders && sCfg.botLoc[r] != loc + 1 && !stuck && !Quiet()) {
        sCfg.botLoc[r] = loc + 1;
        HostLog("marathon", "AI tick %d: rider %d's bot past a finish line: it follows location %d's track paths "
                "(track %d at %.0f of %.0f)", SSXApp->Game->AI->AITick, r, loc, best, along, len);
    }
    return 1;
}

// ---- round MH (fork issues #34, #36): each rider's progress along the whole run ------------------------------------

namespace {

/**
 * Each run's locations in its order (MODES_ONLINE.md 18.5's routes, ridden): the Races 6-8 and All Peak's Jam (11, the
 * Race's way: UID 1 as the game takes it); the Jams of Peak 1 and 2 (9, 10) end at ASS1 and DSS2 (the stations' UID 2).
 * -1 ends a route.
 */
const signed char kRoutes[6][12] = {
    {kLOCATION_ABC1, kLOCATION_HUB_A, kLOCATION_ARA1, kLOCATION_HUB_B, kLOCATION_BRA2, -1},
    {kLOCATION_DBC2, kLOCATION_HUB_D, kLOCATION_DRA4, kLOCATION_HUB_A, kLOCATION_ARA1, kLOCATION_HUB_B, kLOCATION_BRA2,
     -1},
    {kLOCATION_EBC3, kLOCATION_HUB_E, kLOCATION_ERA5, kLOCATION_HUB_C, kLOCATION_CRA3, kLOCATION_HUB_D, kLOCATION_DRA4,
     kLOCATION_HUB_A, kLOCATION_ARA1, kLOCATION_HUB_B, kLOCATION_BRA2, -1},
    {kLOCATION_ABC1, kLOCATION_HUB_A, kLOCATION_ASS1, -1},
    {kLOCATION_DBC2, kLOCATION_HUB_D, kLOCATION_DSS2, -1},
    {kLOCATION_EBC3, kLOCATION_HUB_E, kLOCATION_ERA5, kLOCATION_HUB_C, kLOCATION_CRA3, kLOCATION_HUB_D, kLOCATION_DRA4,
     kLOCATION_HUB_A, kLOCATION_ARA1, kLOCATION_HUB_B, kLOCATION_BRA2, -1},
};

/**
 * Each run's length (the progress at its finish line), for the progress bar's scale before the run's last location is
 * here: measured from the disc's path files by this file's rules (the runs' own lengths, logged when the last
 * location's path system arrives: "the run's length").
 */
const float kRunLength[6] = {1283782.0f, 1881168.0f, 2845331.0f, 682972.0f, 702628.0f, 2845331.0f};

/** One location's measure: what its path system says about the run (made once its system is here; static data). */
struct Measure {
    int made;                   // 1 once made from the location's path system
    int fin;                    // the track path with the finish line (-1: none, a station)
    int runout;                 // the track path past the finish track's end (the run-out to the next station; -1)
    float finD;                 // the finish line's distance left
    float startD;               // the largest distance left on the location's paths (its race path's start)
    float exitD;                // the distance left where the next location's paths begin
    float exitPt[3];            // ... and that point: the finish track's end, else the end of the path with the least
};
Measure sMeasure[kLocations];
float sOffset[kLocations];      // the run's progress plus a location's distance left (its offset); for the run's own
int sOffsetMade[kLocations];    // locations, once it and the one before it are here
int sLengthSaid;                // the run's length logged

const int* Route()
{
    static int r[12];
    const int k = sCfg.event - kGAMEEVENT_TIME_PEAK1;
    for (int i = 0; i < 12; i++)
        r[i] = k >= 0 && k < 6 ? kRoutes[k][i] : -1;
    return r;
}

/** The path system of location @p loc, when it is here: the start location's is the game's own (sGamePaths). */
const cPathSys* SetOf(int loc)
{
    return loc >= 0 && loc < kLocations && sHave[loc] ? &sSets[loc] : 0;
}

/** Location @p loc's measure (made the first time its path system is here). @return 0 while it is not */
const Measure* MeasureOf(int loc)
{
    const cPathSys* ps = SetOf(loc);
    if (!ps)
        return 0;
    Measure& m = sMeasure[loc];
    if (m.made)
        return &m;
    memset(&m, 0, sizeof m);
    m.made = 1;
    m.fin = m.runout = -1;
    for (int i = 0; i < ps->NumTrackPaths && m.fin < 0; i++) {
        const cTrackPath& t = ps->TrackPaths[i];
        for (int e = 0; e < t.NumEvents; e++)
            if (t.Events[e].Type == PE_FinishLine) {
                m.fin = i;
                m.finD = t.BaseDistanceLeft - t.Events[e].ParamStart;
                break;
            }
    }
    if (m.fin >= 0) {                       // a course: the next location's paths begin at the finish track's end
        const cTrackPath& f = ps->TrackPaths[m.fin];
        m.exitD = f.BaseDistanceLeft - EndOf(f, m.exitPt);
        float best = 2000.0f * 2000.0f;     // (kJoin: the run-out starts there)
        for (int i = 0; i < ps->NumTrackPaths; i++) {
            const float* st = ps->TrackPaths[i].Start;
            const float dx = st[0] - m.exitPt[0], dy = st[1] - m.exitPt[1], dz = st[2] - m.exitPt[2];
            const float d2 = dx * dx + dy * dy + dz * dz;
            if (i != m.fin && d2 < best) {
                best = d2;
                m.runout = i;
            }
        }
    } else {                                // a station: they begin where its race path ends (its gate's end)
        m.exitD = 3.0e38f;
        for (int i = 0; i < ps->NumTrackPaths; i++) {
            const cTrackPath& t = ps->TrackPaths[i];
            float end[3];
            const float e = t.BaseDistanceLeft - EndOf(t, end);
            if (t.BaseDistanceLeft >= 0.0f && e < m.exitD) {
                m.exitD = e;
                memcpy(m.exitPt, end, sizeof end);
            }
        }
    }
    for (int i = 0; i < ps->NumTrackPaths; i++)
        if (i != m.runout && ps->TrackPaths[i].BaseDistanceLeft > m.startD)
            m.startD = ps->TrackPaths[i].BaseDistanceLeft;
    HostLog("marathon", "location %d's measure: finish track %d (line at %.0f), run-out track %d, start %.0f, the "
            "next location's paths from %.0f", loc, m.fin, m.finD, m.runout, m.startD, m.exitD);
    return &m;
}

/**
 * Location @p loc's distance left at @p pos: the nearest point of its track paths (but the run-out's, whose distances
 * are not the race path's) as the game measures a rider on its track path (cRider_checkTrackPathEvents: the path's
 * BaseDistanceLeft less the distance along it), here without the rider's track path and hint, so the same wherever
 * the rider came from (a re-attached rider's track path is its start point's for a while). @p pastEnd: 1 when the
 * nearest point is the finish track's end (the rider is in the run-out).
 */
float DistLeft(int loc, const float* pos, int* pastEnd)
{
    const cPathSys* ps = SetOf(loc);
    const Measure* m = MeasureOf(loc);
    float best = 3.0e38f, d = 0.0f;
    *pastEnd = 0;
    for (int i = 0; ps && i < ps->NumTrackPaths; i++) {
        const cTrackPath& t = ps->TrackPaths[i];
        if (i == m->runout || t.BaseDistanceLeft < 0.0f)
            continue;
        float along;
        const float d2 = Nearest(t, pos, &along);
        if (d2 < best) {
            best = d2;
            d = t.BaseDistanceLeft - along;
            *pastEnd = i == m->fin && d <= m->exitD;
        }
    }
    return d;
}

/**
 * The offset of the run's location @p loc (the progress at a point of it plus its distance left there): the start's
 * is its largest distance left (progress 0 at the top); each next one's continues the one before at the point where
 * its paths begin (a course's finish track's end, a station's gate's end). Made once both are here. @return 0 when not
 */
const float* OffsetOf(int loc)
{
    if (loc < 0 || loc >= kLocations)
        return 0;
    if (sOffsetMade[loc])
        return &sOffset[loc];
    const int* route = Route();
    int k = 0;
    while (k < 12 && route[k] >= 0 && route[k] != loc)
        k++;
    if (k >= 12 || route[k] != loc)
        return 0;                           // (not on the run's way)
    const Measure* m = MeasureOf(loc);
    if (!m)
        return 0;
    if (k == 0) {
        sOffset[loc] = m->startD;
    } else {
        const float* prev = OffsetOf(route[k - 1]);
        const Measure* pm = MeasureOf(route[k - 1]);
        if (!prev || !pm)
            return 0;
        int past;
        sOffset[loc] = *prev - pm->exitD + DistLeft(loc, pm->exitPt, &past);
    }
    sOffsetMade[loc] = 1;
    const bool last = k == 11 || route[k + 1] < 0;
    HostLog("marathon", "location %d's offset on the run: %.0f (the run's %s location)", loc, sOffset[loc],
            k == 0 ? "first" : last ? "last" : "next");
    if (last && !sLengthSaid) {
        sLengthSaid = 1;
        const int e = sCfg.event - kGAMEEVENT_TIME_PEAK1;
        HostLog("marathon", "the run's length: %.0f (the progress bar's table: %.0f)", sOffset[loc] - m->finD,
                e >= 0 && e < 6 ? kRunLength[e] : 0.0f);
    }
    return &sOffset[loc];
}

/**
 * Rider @p r's progress along the run (units from the top): its location's offset less its distance left there; past
 * a course's finish track's end (the run-out to the next station, before the station's paths take the rider), the
 * distance along the run-out's track path on top. A rider on a location off the run's way (or before its measure is
 * here) keeps @p last. Reads only (simulation state when the places read it, presentation for the progress bar).
 */
float Progress(int r, float last)
{
    const cAI* ai = SSXApp && SSXApp->Game ? SSXApp->Game->AI : 0;
    const cRider* rd = ai && r >= 0 && r < kRiders && r < ai->NumberOfRidersAllocated ? ai->Riders[r] : 0;
    if (!rd || !sSim.on)
        return last;
    const int loc = sSim.attached[r] >= 0 ? sSim.attached[r] : sGamePaths;
    const float* off = OffsetOf(loc);
    if (!off)
        return last;
    const float pos[3] = {rd->mPosition.x, rd->mPosition.y, rd->mPosition.z};
    int past;
    float p = *off - DistLeft(loc, pos, &past);
    const Measure* m = MeasureOf(loc);
    if (past && m->runout >= 0) {
        float along;
        Nearest(SetOf(loc)->TrackPaths[m->runout], pos, &along);
        p += along;
    }
    return p;
}

/** The run's length for the progress bar: from the last location's offset once it is here, else the table's. */
float RunLength()
{
    const int* route = Route();
    int k = 0;
    while (k < 11 && route[k + 1] >= 0)
        k++;
    const int last = route[k];
    if (last >= 0 && last < kLocations && sOffsetMade[last])
        return sOffset[last] - sMeasure[last].finD;
    const int e = sCfg.event - kGAMEEVENT_TIME_PEAK1;
    return e >= 0 && e < 6 ? kRunLength[e] : 0.0f;
}

void ResetMeasure()
{
    memset(sMeasure, 0, sizeof sMeasure);
    memset(sOffsetMade, 0, sizeof sOffsetMade);
    sLengthSaid = 0;
}

/**
 * The log's line of every rider's place and progress at rider @p rider's section change (its re-attachment; its
 * progress at the last places before it, to show the measure continues across the change).
 */
void LogPlaces(int rider)
{
    const cAI* ai = SSXApp && SSXApp->Game ? SSXApp->Game->AI : 0;
    if (!ai || Quiet() || Points())
        return;
    char line[300];
    int n = 0;
    for (int r = 0; r < ai->NumberOfRidersAllocated && r < kRiders && n < (int)sizeof line - 48; r++) {
        const cRider* rd = ai->Riders[r];
        n += snprintf(line + n, sizeof line - (size_t)n, "%s%d: place %d, location %d, %.0f%s", r ? "; " : "", r,
                      rd->RaceRanking + 1, sSim.attached[r], Progress(r, sSim.progress[r]),
                      rd->mFinishTime >= 0.0f ? (rd->mDidNotFinish ? " DNF" : " finished") : "");
    }
    HostLog("marathon", "AI tick %d: rider %d's section change (its progress at the last places %.0f): places and "
            "progress: %s", ai->AITick, rider, sSim.progress[rider], line);
}

} // namespace

/**
 * Hook marathon_rank (cAI::UpdateRankingPlacement, its keys just taken, before the sort): a Marathon Race's places
 * follow each rider's progress along the whole run (Progress), not its distance left on its location's paths (the run's
 * locations each measure their own, and past a course's finish line, in the run-out to the next station, there is
 * none). The game's hysteresis kept (a rider must gain 20 units a place to pass); a rider past the run's finish
 * before every one who is not, by its finish tick (the results' order); a did-not-finish by its progress. A points run
 * keeps the game's (its places are the points'). Simulation state (RaceRanking): the same on every machine.
 * @param ai    the AI
 * @param keys  the riders' keys (larger first), by rider index
 */
extern "C" void PcHook_marathon_rank(struct cAI* ai, int* keys)
{
    if (!PcNetMarathonOn() || !sSim.on || !ai || !keys || Points())
        return;
    const cAI* a = ai;
    for (int i = 0; i < a->NumberOfRidersAllocated && i < kRiders; i++) {
        const cRider* rd = a->Riders[i];
        if (!rd || rd->mIsActor || rd->mAIIndex != i)
            continue;
        const float p = Progress(i, sSim.progress[i]);
        sSim.progress[i] = p;
        if (rd->mFinishTime >= 0.0f && !rd->mDidNotFinish)
            keys[i] = 0x10000000 - rd->mFinishTick;
        else
            keys[i] = (int)p - rd->RaceRanking * 20;
    }
}

/**
 * Hook marathon_radar (cOVStateHUD1P::onUpdate, after the course-progress tracker's riders were updated): a Marathon
 * run's progress bar (cHUDRadar, the strip on the left of a course race's HUD) is the whole run's: its course is the
 * run (its length, the start and the finish markers), each rider at its progress (Progress); lateral offsets none (the
 * run's locations have no common across-the-course axis). Presentation only. Off a Marathon run, the run's course data
 * is taken out again if it is still installed.
 * @param flags  the HUD's widget flags (0x40: the tracker shown)
 */
extern "C" void PcHook_marathon_radar(int flags)
{
    static struct {
        sRadarHeader h;
        sRadarPathNode node[2];
        struct {
            int type;
            float dist;
        } marker[2];
    } sRun;
    if (!PcNetMarathonOn() || !sSim.on) {
        if (cHUDRadar_mpRadarHeader == &sRun.h)
            clearRadarCourseData();
        return;
    }
    const cAI* ai = SSXApp && SSXApp->Game ? SSXApp->Game->AI : 0;
    const float len = RunLength();
    if (!ai || len <= 0.0f || !(flags & 0x40))
        return;
    memset(&sRun, 0, sizeof sRun);
    sRun.h.numRadarPathNodes = 2;
    sRun.h.mPathNodeOffset = (int)((char*)sRun.node - (char*)&sRun.h);
    sRun.h.mNumMarkers = 2;
    sRun.h.mMarkerOffset = (int)((char*)sRun.marker - (char*)&sRun.h);
    sRun.h.mCourseLength = len;
    sRun.node[1].mDistance = len;
    sRun.marker[1].type = 2;                // (0 the start, 2 the finish: the type 21 data's markers)
    sRun.marker[1].dist = len;
    cHUDRadar_mpRadarHeader = &sRun.h;
    cHUDRadar_segmentTable = sRun.node;
    cHUDRadar_markerTable = (char*)sRun.marker;
    for (int r = 0; r < ai->NumberOfRidersAllocated && r < kRiders; r++) {
        float p = Progress(r, sSim.progress[r]);
        p = p < 0.0f ? 0.0f : p > len ? len : p;
        tRadarRiderInfo& s = cHUDRadar_riderSlots[r];
        s.mReset = 0;
        s.mPathNode = p >= len ? 1 : 0;
        s.mDistance = p;
        s.mLateralPos = 0.0f;
    }
    cHUDRadar_ridersResetFlag = 0;
}

/** freeroam_hud's part (round MH): a Marathon run's HUD shows the progress bar (the course-progress tracker). */
extern "C" void PcNetMarathonHud(int* flags)
{
    if (PcNetMarathonOn() && flags)
        *flags |= 0x40;                     // (cOVStateHUD1P's tracker flag: cHUDRadar_showRadarFlag)
}

/**
 * freeroam_hud_clock's part (round MH, fork issue #33): a Marathon Race's clock is the race's stopwatch (the time since
 * the start, as a race on a course shows it), not the career's countdown to the peak's goal; the run's limit (the
 * server's shutoff, PcHook_marathon_lineup) is not shown. A points run keeps its countdown (its event's clock).
 */
extern "C" void PcNetMarathonHudClock(int* ticks, int* warn)
{
    const cAI* ai = SSXApp && SSXApp->Game ? SSXApp->Game->AI : 0;
    if (!PcNetMarathonOn() || Points() || !ticks || !warn || !ai)
        return;
    *ticks = ai->EventTimerTick;
    *warn = 0;
}

extern "C" void PcNetMarathonFinish(struct cRider* rider, int type, int* finish)
{
    if (!PcNetMarathonOn() || !rider || !finish || type != PE_FinishLine || !HandlerOn())
        return;
    const cRider* const rd = rider;
    const int r = rd->mAIIndex;
    const int loc = r >= 0 && r < kRiders ? sSim.attached[r] : -1;
    // cRider::flagEventPathEvent's rule for the challenges (bIsLastHeat stays 0 in them), the location the rider's own
    switch (loc) {
    case kLOCATION_ASS1: case kLOCATION_DSS2: case kLOCATION_ESS3:
    case kLOCATION_ABA1: case kLOCATION_CBA2: case kLOCATION_EBA3:
    case kLOCATION_BHP1: case kLOCATION_CHP2: case kLOCATION_EHP3:
    case kLOCATION_BRA2:
        *finish = 1;
        break;
    default:
        *finish = 0;
        break;
    }
    if (!Quiet() && rd->mFinishTime < 0.0f)
        HostLog("marathon", "AI tick %d: rider %d at a finish line on location %d's paths: %s",
                SSXApp->Game->AI->AITick, r, loc, *finish ? "the run's finish" : "not the run's (the game's rule)");
}

namespace {

/** Rider @p r's result: its time (ticks) or points; @p dnf its did-not-finish. */
unsigned int ResultOf(int r, int* dnf)
{
    *dnf = cGameModeMan::bDidNotFinish[r] != 0;
    return cGameModeMan::uiFinalScores[r];
}

/** Every rider ranked: a finisher before a did-not-finish, then by time (less first) or points (more first), slot. */
void RankAll(const cAI* ai)
{
    const int n = ai->NumberOfRidersAllocated < kRiders ? ai->NumberOfRidersAllocated : kRiders;
    int order[kRiders];
    for (int i = 0; i < n; i++)
        order[i] = i;
    for (int i = 1; i < n; i++)             // insertion sort: stable, the same everywhere
        for (int j = i; j > 0; j--) {
            int da, db;
            const unsigned int a = ResultOf(order[j - 1], &da), b = ResultOf(order[j], &db);
            const bool after = da != db ? da > db : Points() ? b > a : b < a;
            if (!after)
                break;
            const int t = order[j - 1];
            order[j - 1] = order[j];
            order[j] = t;
        }
    for (int p = 0; p < n; p++) {
        cGameModeMan_iRanking[order[p]] = p;
        cGameModeMan_iCharRank[p] = order[p];
    }
}

} // namespace

extern "C" void PcNetMarathonEventFinish(int rider)
{
    cAI* ai = SSXApp && SSXApp->Game ? SSXApp->Game->AI : 0;
    if (!PcNetMarathonOn() || !HandlerOn() || !ai || rider < 0 || rider >= kRiders || PcCtmEventOn())
        return;                             // (round K3e: an online career's peak run: the handler grades its rider)
    int dnf;
    const unsigned int v = ResultOf(rider, &dnf);
    if (!Quiet())
        HostLog("marathon", "race tick %d: rider %d %s: %s %u", PcRaceTick(), rider,
                dnf ? "did not finish (the clock)" : "finished", Points() ? "points" : "ticks", dnf ? 0u : v);
    if (!cAI_isRaceFinished(ai) || PcNetFormatAutoMatters())
        return;                             // (a points run's Jam or Showoff: the format's places, pc/net/format.cpp)
    RankAll(ai);
    if (ai->Riders[rider])
        ai->Riders[rider]->ShouldCelebrateAtFinish = cGameModeMan_iRanking[rider] == 0 && !dnf;
    if (!Quiet()) {
        char line[200];
        int n = 0;
        for (int p = 0; p < ai->NumberOfRidersAllocated && p < kRiders && n < (int)sizeof line - 32; p++) {
            const int r = cGameModeMan_iCharRank[p];
            int d;
            const unsigned int x = ResultOf(r, &d);
            n += snprintf(line + n, sizeof line - (size_t)n, "%s%d. rider %d %u%s", p ? ", " : "", p + 1, r, d ? 0u : x,
                          d ? " DNF" : "");
        }
        HostLog("marathon", "race tick %d: the run is over; the places (by %s): %s", PcRaceTick(),
                Points() ? "points" : "time", line);
    }
}

extern "C" void PcNetMarathonRollRange(unsigned int* lo, unsigned int* hi)
{
    *lo = (unsigned int)(size_t)&sSim;
    *hi = *lo + sizeof sSim;
}

extern "C" void PcNetMarathonTestBots(struct cGame* game, int tick)
{
    if (!PcNetMarathonOn() || !sCfg.bots || !game || !game->AI || PcRollbackResimulating() || tick < 0)
        return;
    const int local = PcRaceLocalSlot();
    for (int k = 0; k < sCfg.humans && k < kRiders && k < game->AI->NumberOfPlayersAllocated; k++) {
        if (k == local || PcRaceGetInput(k, tick, 0))
            continue;                                   // its own pad, or the tick's sample is already kept
        PcPadSample smp;
        memset(&smp, 0, sizeof smp);
        const cRider* rd = game->AI->Players[k];       // (the slot's player: a cRider)
        PcNetGlueBot(game, rd->mAIIndex, smp.v);
        PcRaceSetInput(k, tick, &smp);
    }
}

/**
 * Hook marathon_paths_end (cGame::purge, the game's unload, before it purges gPaths): gPaths back to the game's own
 * system (the start location's: the purge frees it), every other location's freed (the data the game's heap gave its
 * file).
 */
/**
 * Hook marathon_rewards (cBEScoreInterface::processRiderRanking, a human's place after the race): a Marathon run has
 * no career medal, prize, trophy or rival messages; the game's peak run grades its one player against the career's
 * goal (the medal from the place the race layer wrote: a first place was a gold and $5,000 on the rewards screen).
 * @param rider  the race rider
 * @return 1 (the career's step skipped) in a Marathon run, else 0
 */
extern "C" int PcHook_marathon_rewards(int rider)
{
    if (!PcNetMarathonOn() || PcCtmEventOn())
        return 0;                           // (round K3e: an online career's peak run: the career's own medal, prize)
    HostLog("marathon", "rider %d: no career medal or prize (a Marathon run)", rider);
    return 1;
}

/**
 * Hook marathon_results (cOVStateManager_getResultsOverlay): a Marathon run's results are the final standings, every
 * rider by place with the network game's one choice (to the menus), as every online race's. The game's peak events
 * open the career's peak challenge screen: one player's time or points against the goal, and the choices Transport,
 * Restart and Quit, which an online race cannot take.
 * @param event  the game event (6-11)
 * @return 1 (the final standings) in a Marathon run, else 0
 */
extern "C" int PcHook_marathon_results(int event)
{
    if (!PcNetMarathonOn())
        return 0;
    HostLog("marathon", "event %d's results: the final standings, every rider (not the peak challenge screen)", event);
    return 1;
}

/**
 * Hook marathon_lineup (cGMTimeHandler::init, cGMPointHandler::init): a Marathon run's character table holds every
 * rider's character and cheat character, from the descriptor (as the riders ride them). The peak events' handlers
 * write the one player's and leave the rest -1: the results named rider 0 alone, the other rows blank.
 * Round MH (fork issue #32): a Race's clock is the server's shutoff, not the career's goal (Peak 2's 19 minutes, All
 * Peak's 30, the easiest tier's): Peak 1 30 minutes, Peak 2 45, All Peak 60 (kClockMinutes; the hub's race server
 * limit is each run's clock and 10 minutes more, ssx3hub/courses.py MARATHON_CLOCK). The handler's time to beat
 * is the same (a finish inside it is the event's, as before), and a rider still riding at it does not finish (the
 * game's rule, cRider::updateFinishTest). A points run keeps its event's clock.
 * @param gm  the game mode manager
 */
extern "C" void PcHook_marathon_lineup(struct cGameModeMan* gm)
{
    if (!PcNetMarathonOn() || !gm)
        return;
    static const int kClockMinutes[3] = {30, 45, 60};
    const int peak = PeakOf(sCfg.event);
    if (!Points() && peak >= 0 && gm->iCurrModeHandler == kTimeHandler && cGameModeMan_aHandler[kTimeHandler]
        && !PcCtmEventOn()) {               // (round K3e: an online career's peak run keeps the career's goal)
        cGMTimeHandler* h = static_cast<cGMTimeHandler*>(cGameModeMan_aHandler[kTimeHandler]);
        const unsigned int career = h->uiTimeToBeat, ticks = (unsigned int)kClockMinutes[peak] * 60u * 60u;
        h->uiTimeToBeat = ticks;
        gm->uiTimeLimit = ticks;
        if (!PcRollbackResimulating())
            HostLog("marathon", "the run's clock: %u ticks (%d minutes; the career's goal %u: not the online run's)",
                    ticks, kClockMinutes[peak], career);
    }
    // round MPD's test switch, SSX3_MARATHON_CLOCK=S: the run's clock S seconds (a Race's and a points run's alike), so
    // a loopback's run ends on the clock in minutes; every machine of the test needs it (the race server's too)
    const char* tc = getenv("SSX3_MARATHON_CLOCK");
    int testSecs = 0;
    for (; tc && *tc >= '0' && *tc <= '9' && testSecs < 100000; tc++)
        testSecs = testSecs * 10 + (*tc - '0');
    if (testSecs > 0) {
        const unsigned int ticks = (unsigned int)testSecs * 60u;
        if (gm->iCurrModeHandler == kTimeHandler && cGameModeMan_aHandler[kTimeHandler])
            static_cast<cGMTimeHandler*>(cGameModeMan_aHandler[kTimeHandler])->uiTimeToBeat = ticks;
        gm->uiTimeLimit = ticks;
        if (!PcRollbackResimulating())
            HostLog("marathon", "the run's clock: %u ticks (SSX3_MARATHON_CLOCK, a test)", ticks);
    }
    char line[120];
    int n = 0;
    for (int i = 0; i < kRiders && i < sCfg.humans; i++) {
        if (sCfg.character[i] < 0 || sCfg.character[i] >= 10)
            continue;                       // (a slot with no character: the game's entry stays)
        gm->iCharacters[i] = sCfg.character[i];
        gm->iCheatCharacters[i] = sCfg.cheat[i] > 0 ? sCfg.cheat[i] : 0;
        n += snprintf(line + n, sizeof line - (size_t)n, "%s%d: %d", n ? "; " : "", i, sCfg.character[i]);
        if (n >= (int)sizeof line)
            n = (int)sizeof line - 1;
    }
    if (!PcRollbackResimulating())
        HostLog("marathon", "the line-up (rider: character): %s", n ? line : "none");
}

extern "C" void PcHook_marathon_paths_end(char* paths)
{
    (void)paths;
    PcCtmGearEnd();                             // round LODGE1: a co-op world's looks, before the riders go
    int any = 0;
    for (int i = 0; i < kLocations; i++)
        any |= sHave[i];
    if (!any)
        return;
    if (sGamePaths >= 0)
        Install(sGamePaths);
    int n = 0;
    for (int i = 0; i < kLocations; i++)
        if (sHave[i] && i != sGamePaths) {
            sSets[i].purgePaths();
            n++;
        }
    memset(sHave, 0, sizeof sHave);
    sGamePaths = -1;
    ResetMeasure();
    HostLog("marathon", "the run's path systems freed: %d besides the game's own", n);
}

extern "C" void PcNetMarathonLogResults(const struct cGame* game, int race)
{
    if (!sCfg.on || !game || !game->AI)
        return;
    const cAI* ai = game->AI;
    char line[600];
    int n = 0;
    for (int r = 0; r < ai->NumberOfRidersAllocated && r < kRiders && n < (int)sizeof line - 80; r++) {
        int d;
        const unsigned int v = ResultOf(r, &d);
        n += snprintf(line + n, sizeof line - (size_t)n, "; %d: %s %u, dnf %d, place %d, location %d", r,
                      Points() ? "points" : "ticks", d ? 0u : v, d, PcCtmEventPlace(r), sSim.attached[r]);
    }
    HostLog("race", "race %d marathon: event %d, location %d, %d path switches%s", race, sCfg.event, sCfg.location,
            sSim.switches, line);
}
