// pc/net/freeride.cpp: Free Ride's world for 2-6 riders exploring the mountain (round OF1, 2026-12-07; docs/online/
// MODES_ONLINE.md section 8). Host build only; behind the descriptor's "freeride 1" (pc/net/race.cpp), off otherwise.
//
// SSX 3's free ride follows one rider: a world script's Section command, fired by any human, loads or activates a
// location (cSectionMan::load / activate), and both unload every section outside that location's list; a station's
// UserSelect or an event gate (SetGameMode) switches the whole game. With several riders the others fall through the
// world (MODES_ONLINE.md 3.1). Here:
//  - Per-rider locations (hook freeroam_section in SectionFunc): a rider's Load sets its next location, its Activate
//    its current one; the game's cSectionMan::load / activate are not called. UserSelect (the stations' menus) and
//    SetGameMode (the event gates, hook freeroam_game_mode) are ignored. SkySwap sets that rider's sky (round MW).
//  - The world is the union of every rider's current and next locations (each location's list in
//    cSectionMan_mLocationMap, its sky and transport sections). A change is decided at the tick it appears (D) and
//    committed after tick D + kCommitDelay, before the next one, on every machine (cGame::update's entry, race_hold;
//    an online client begins tick D + kCommitDelay, and the tick after it, only once confirmed: PcNetFreeRideLockFrom;
//    round FR: the tick after it runs outside any ring, so a correction of it was lost: fork issue #7). The commit uses
//    the game's own section requests: activateSection for the new sections (the game stops the simulation until they
//    are loaded: the stream pause), unloadSection for evicted ones (round OF2). A commit loads or unloads, never both
//    (MODES_ONLINE.md 8.2: an unload queued with a load never settled); sections no rider needs stay until the pool
//    needs their room. Section data streams in outside the simulation, so no rollback may cross a commit: the
//    rollback ends its ring at the commit and takes no point until the sections have settled (PcNetFreeRideSettling;
//    an online client runs only confirmed ticks meanwhile). Round SP (fork issue #30): the commit streams its
//    sections in within its own frame (Pump: the stream pause's frame work in rounds, the reader threads let run
//    between them), not one stream buffer a frame over 2-13 frames.
//  - The sections a commit loaded get their global world scripts once settled (round FS1: the game runs them only at a
//    location's start; they make the sections' multi-particle systems and avalanches), before the frame's rollback
//    point; then their missions' world-update scripts (round MW: the game runs them at every location's start, from
//    cGFTrackStartState::loseFocus; with every mission answering 0 they take the Big Challenges' gates, objects and
//    icons out of the world).
//  - The sky (round MW, fork issue #31): every sky section stays loaded (the game never unloads one but in its swap,
//    hook sky_swap), each rider's sky is the location of its last SkySwap (the start's before one: sSim), and each
//    machine's view draws the sky of the rider it shows (hook sky_view; pc/net/viewer.cpp's PcNetViewRider).
//  - The state that decides (the riders' locations, the committed set) is simulation state: one page, sSim, in the
//    rollback set (PcNetFreeRideRollRange), so a re-simulated tick decides as its first run did.
//  - The section pool (cWorldMemoryMan_m_BlockMemType's 128 KB blocks) is raised for the union (memory
//    pc-raise-hardware-limits): kPoolBlocks, SSX3_FREEROAM_BLOCKS to measure.
//  - Spawns (hook freeroam_spawn in cRider::initPath): every rider starts at the host's start point (the descriptor's
//    "start": an entry of the path system's start points, -1 the game's), in a row across its direction.
//  - No collectibles or money (hooks freeroam_cash, freeroam_collectible; round FR: freeroam_collect_inst takes the
//    career's collectibles out of the world, as every game path but the career's does). The HUD is the game's free-ride
//    HUD without the collectibles, the money, the two-rider points comparison and the place (round FR), with the
//    points as single-player Free Ride shows them (round FR), plus the session's clock when the host set a timer
//    (round OF2: hooks freeroam_hud, freeroam_hud_clock).
//  - Finish zones (hook freeroam_finish in cRider::flagEventPathEvent): never the game's finish here; "finish 0"
//    ignores them. Round FZ (fork issue #80): with "finish 1" a finish line offers that rider a reset to the start
//    (every course and the backcountry alike; the line's first crossing is still recorded for the results): the
//    rider rides on, the HUD shows "Press <reset> to reset" (pc/net/frprompt.cpp), and only the rider's own press of
//    the game's reset button (ResetPath, Select / Tab / Share: read from the tick's pad, PcNetFreeRideTickInput, so
//    every machine and the server's replay agree) takes it back to its start, as a new run (Respawn). While the reset
//    is offered the button no longer does the game's own reset (back onto the course; hook freeroam_reset).
//  - The session ends for everyone at one tick: the timer ("session" seconds) or the host's end ("end": a race tick,
//    the test stand-in for the hub's command). The end leaves the race (PcRaceLeave). Round FZ: no longer when every
//    rider has crossed a finish line (the backcountry's rule until then): a finish line offers the reset instead.
#include <stdio.h>
#include <string.h>

#define SKIP_ASM 1
#define HOST 1
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Weverything"
#include "ai/ai.h"
#include "ai/player.h"
#include "ai/rider.h"
#include "ai/ridermetrix.h"
#include "input/input.h"
#include "main/game.h"
#include "main/gamemode.h"
#include "main/gamestate.h"
#include "main/sectionman.h"
#include "replay/replay.h"
#include "main/ssxapp.h"
#include "object/instancenode.h"
#include "object/objnode.h"
#include "object/skybox.h"
#include "luno/lunofunc.h"
#include "luno/lunotable.h"
#include "luno/lunovar.h"
#include "luno/lunovm.h"
#include "path/pathsys.h"
#include "world/instancerecord.h"
#include "world/world.h"
#include "world/worldcache.h"
#include "wscript/wscriptcache.h"
#include "wscript/wscriptman.h"
#pragma clang diagnostic pop

#include "../../host/plat/arena.h"
#include "../../host/plat/udp.h"

#include "../../host/plat/hostlog.h"
#include "../ctm/ctm.h"
#include "../ctm/world.h"
#include "format.h"
#include "freeride.h"
#include "marathon.h"
#include "../sitstart.h"
#include "../tracks/tracks.h"
#include "pc_hook.h"
#include "race.h"
#include "rollback.h"
#include "snapjoin.h"
#include "viewer.h"
#include "../tracks/tracks.h"
#include "../ctm/coopmission.h"

extern "C" char* getenv(const char* name);  // not <stdlib.h>: its ulong clashes with common.h's
extern "C" int atoi(const char* s);
extern "C" void* cPathSys_getStartpoint(void* paths, int type, int id);
extern "C" void PcNetClientQuit(const char* why);   // pc/net/netgame.cpp (a no-op off a client)
extern "C" int PcNetIsServer(void);                 // pc/net/netgame.cpp
extern "C" void PcFreeRideMusicReset(const char* why);  // pc/freeridemusic.cpp (round AU2)
extern "C" int cPauseState_Flags;               // the watchdog's view of what stops a tick
extern "C" int cPauseState_Stack[];
extern "C" int cPauseState_StackIdx;
extern "C" int cPauseState_FlagsTable[];
extern "C" int cOVStateManager_mStatus;
extern "C" void PcNetClientLodge(struct cGame* game);    // pc/net/netgame.cpp (round LODGE1)
extern "C" int cReplay_isPauseAI(void* replay) __asm__("isPauseAI__C7cReplay");
extern "C" void cGameViewMan_updateAll(void* viewMan) __asm__("updateAll__12cGameViewMan");
extern "C" void cSectionMan_update(void* sectionMan) __asm__("update__11cSectionMan");
extern "C" int cGameViewMan_isStreamReady(void* viewMan) __asm__("isStreamReady__12cGameViewMan");
extern "C" void HostYieldEeThreads(void);       // host/plat/eekernel.c (round SP)
extern "C" int cPlaybackMan_isPauseAI(void* playback) __asm__("isPauseAI__12cPlaybackMan");
int cInput_getState(void* input, int state) __asm__("cInput_getState__FPvi");     // input/input.h (as pause.cpp)
extern char gPaths[];
extern cWScriptMan* sFrWScriptMan __asm__("cWScriptMan_TheWScriptMan");

namespace {

/**
 * Round MR: the multi-rider world (the union of the riders' locations, the staged commits, the event triggers,
 * missions, money and collectibles off) runs in a free ride and in a Marathon run (pc/net/marathon.cpp); Free Ride's
 * own session (its start row's rules, timer, finish zones, host's end, HUD) in a free ride only.
 */
bool WorldOn()
{
    return PcNetFreeRideOn() || PcNetMarathonOn();
}

enum {
    kRiders = 6,
    kSections = 50,             // cSectionMan_mSectionMap's rows
    kLocations = 22,            // eBELocationID 0 .. 21 (22 is the debug / imported location)
    kSkyFirst = 43,             // the sections the game never unloads: 43 and the skies 44-48 (cSectionMan::load)
    kSkyLast = 48,
    kNoSection = 49,            // a location's "no sky" (0x31)
    kCommitDelay = 32,          // ticks from a decision to its commit (the results gate's delay: past the prediction
                                // cap)
    kPumpRounds = 4000,         // round SP: a commit's stream-in in its own frame: at most this many rounds
    kPumpMs = 100,              // and this long (then the next frames, held, pump on)
    kTicksPerSecond = 60,       // cAI ticks
    kPoolBlocks = 384,          // 128 KB blocks while a free ride is loaded (48 MB; the PS2's 53, the host's 96 in a
                                // race): the largest six-location union (287 estimated, 271 used) and room to keep
                                // what riders left (round MEM1, the arena past 64 MB: MODES_ONLINE.md 12.6, LIMITS.md)
    kBlockMargin = 2,           // the estimate's blocks per section on top of its global page's size (packing)
    kSpacing = 250,             // the spawn row's spacing (world units)
    kCoopSpacing = 300,         // round K16: a co-op career's two riders on a course's gate, at least
    kCourseFirst = 0,           // round FC: SSX 3's courses, eBELocationID 0-13 (races ARA1-ERA5, Slopestyle ASS1-ESS3,
    kCourseLast = 13,           // Big Air ABA1-EBA3, Super Pipe BHP1-EHP3)
    kImported = 22,             // round TN: an imported track (pc/tracks: the Track Packs' courses), one course too
    kInputReset = 46,           // round FZ: the game's reset button (DATA/CONFIG/INPUT.MAP: ResetPath = Select.pressed;
                                // every control command's Reset bit, include/ai/controlcmd.h)
    kZoneNone = 0,              // round FZ: a rider's finish-zone reset (Sim::zone): none offered
    kZoneOffered = 1,           // a finish line crossed: the reset is offered (the prompt)
    kZoneAsked = 2,             // pressed: the reset waits for the start's sections (a rider far from the start)
    kCmdLoad = 0,               // SectionFunc's commands (src/wscript/wscriptfunc.cpp eSectionCmd)
    kCmdActivate = 2,
    kCmdUserSelectDJ = 3,
    kCmdUserSelect = 4,
    kCmdSkySwap = 5,
    kPlaceMax = 32,             // SSX3_FREEROAM_PLACE entries
    kHudPlace = 0x1,            // cOVStateHUD1P's widget flags (docs/tracks/FREERIDE.md 1): the race's place (top
                                // left; onUpdate sets it for two riders or more, and a free ride ranks nobody)
    kHudPoints = 0x2,           // the points (top right; the points events' row, single-player Free Ride's HUD)
    kHudClock = 0x4,            // the clock
    kHudCollectibles = 0x80,    // the collectibles' count
    kHudMoney = 0x100,          // the money
    kHudOpponent = 0x8000000    // the two-rider points comparison ("OPPONENT"): reads Players[1 - rider], so a
                                // rider in slot 2-5 read before the array (OF1's crash: mMetrix->Totals.TotalPoints)
};

/** One cSectionMan_mLocationMap row (On Tour tLocationMap; src/main/game.cpp's views). */
struct FrLocation {
    int LocationID;
    int iNumSection;
    int iBESkySectionID;        // -1: the default (none)
    int iBETransportSectionID;  // -1: none
    int iBESectionID[6];
};
/** One cWorldMemoryMan_m_BlockMemType row (as pc/tracks/pools.cpp). */
struct FrBlockMemType {
    int id;
    int count;
    int blockSize;
};

typedef unsigned long long Mask;

/**
 * The simulation state that decides the world: one page in the rollback set (restored with the game's memory, so a
 * re-simulated tick sees what its first run saw).
 */
struct Sim {
    int on;                     // set up for this race (the first free-ride tick)
    int startTick;              // the AI tick of that first tick
    int cur[kRiders];           // each rider's current location (Activate), -1 none
    int next[kRiders];          // each rider's next location (Load ahead of an Activate), -1 none
    Mask committed;             // the sections committed (requested from the game)
    Mask pending;               // the decided set waiting for its commit
    int pendingTick;            // the AI tick it was decided at, -1 none
    int finished[kRiders];      // the AI tick of the rider's first finish line, -1 none
    int ended;                  // the session's end was taken
    int commits;                // commits so far
    int unloads;                // unload commits among them (round OF2)
    Mask scripts;               // round FS1: sections a commit loaded whose global world scripts have not run yet
    int sky[kRiders];           // round MW: each rider's sky: the location of its last SkySwap (the start's first)
    int zone[kRiders];          // round FZ: each rider's finish-zone reset (kZoneNone, kZoneOffered, kZoneAsked)
    int startLoc;               // round FZ: the start's location (a reset's)
    int resets;                 // round FZ: resets taken (the session's log line)
    char pad[4096 - 2 * 4 - 2 * kRiders * 4 - 3 * 8 - 4 - kRiders * 4 - 3 * 4 - kRiders * 4 - kRiders * 4 - 2 * 4];
} __attribute__((aligned(4096)));
Sim sSim;

/** The loaded race's settings and this machine's view (outside the rollback set). */
struct Config {
    PcFreeRideDesc fr;
    int location;               // the descriptor's location (the start location)
    int humans;
    int listed;                 // the start points were logged
    int lastLogged;             // the last commit logged (a re-simulated tick logs nothing)
    tPathStartpoint spawn[kRiders];
    int settling;               // a commit's sections are on their way (its measure follows once they settle)
    unsigned long long settleNs;    // when that commit was made (wall clock)
    unsigned int settleFrames;      // ticks since
    unsigned int pumpRounds;        // round SP: the commit's pump (Pump): its rounds, frames and time
    unsigned int pumpFrames;
    unsigned long long pumpNs;
    int place[kPlaceMax][3];    // SSX3_FREEROAM_PLACE: race tick, rider, location (a test: the location set, not
    int places;                 // the rider moved)
    int lastTick;               // the watchdog: the last AI tick seen at a frame, and frames since it changed
    unsigned int stillFrames;
    int spawnAt[kRiders];       // SSX3_FREEROAM_SPAWN (a test, round OF2): each slot's own start point, -1 the host's
};
Config sCfg;
int sSavedBlocks = -1;          // the 128 KB pool's count before a free ride raised it; -1: not raised
int sCollectOut;                // round FR: the collectibles taken out of the world (the log's count)

extern "C" FrLocation cSectionMan_mLocationMap_fr[] __asm__("cSectionMan_mLocationMap");
extern "C" tSectionMap cSectionMan_mSectionMap_fr[] __asm__("cSectionMan_mSectionMap");
extern "C" FrBlockMemType cWorldMemoryMan_m_BlockMemType_fr[] __asm__("cWorldMemoryMan_m_BlockMemType");

/** The sections location @p loc needs: its list, its sky and transport (only those with a world section). */
Mask LocationMask(int loc)
{
    if (loc < 0 || loc >= kLocations)
        return 0;
    const FrLocation& l = cSectionMan_mLocationMap_fr[loc];
    Mask m = 0;
    for (int j = 0; j < l.iNumSection && j < 6; j++)
        if (l.iBESectionID[j] >= 0 && l.iBESectionID[j] < kSections)
            m |= 1ull << l.iBESectionID[j];
    if (l.iBESkySectionID >= 0 && l.iBESkySectionID < kSections && l.iBESkySectionID != kNoSection)
        m |= 1ull << l.iBESkySectionID;
    if (l.iBETransportSectionID >= 0 && l.iBETransportSectionID < kSections)
        m |= 1ull << l.iBETransportSectionID;
    for (int i = 0; i < kSections; i++)
        if ((m >> i & 1) && cSectionMan_mSectionMap_fr[i].iWorldSectionID < 0)
            m &= ~(1ull << i);
    return m;
}

/**
 * The 128 KB blocks section @p i needs, estimated from its global page's decoded size (every machine reads the same
 * data, so the estimate is the same everywhere); a sky's blocks are 16 KB ones (none here).
 */
int SectionBlocks(cGame* game, int i)
{
    const int ws = cSectionMan_mSectionMap_fr[i].iWorldSectionID;
    const cWorldCache* wc = game->World ? game->World->m_pWorldCache : 0;
    if (ws < 0 || !wc || (i >= kSkyFirst + 1 && i <= kSkyLast))
        return 0;
    const cWorldView* view = &wc->m_WorldView;
    if (!view->mp_Hdr || (unsigned int)ws >= view->mp_Hdr->m_uiNumSections)
        return 0;
    const int hull = view->mp_Section[ws].m_BSP.m_iGlobalHull;
    const unsigned int size = hull >= 0 ? view->mp_Hulls[hull].m_uiTotalDataSize : 0;
    return (int)((size + 131071u) / 131072u) + kBlockMargin;
}

/** The estimated blocks of every section in @p m. */
int MaskBlocks(cGame* game, Mask m)
{
    int n = 0;
    for (int i = 0; i < kSections; i++)
        if (m >> i & 1)
            n += SectionBlocks(game, i);
    return n;
}

/** The section pool's 128 KB blocks (the estimate's budget), 0 when the world is not up. */
int Budget(cGame* game)
{
    const cWorldCache* wc = game->World ? game->World->m_pWorldCache : 0;
    return wc && wc->m_pWorldMemMan ? (int)wc->m_pWorldMemMan->m_BlockAllocator[2].m_uiTotalBlocks : 0;
}

/** The sections the game never unloads (cSectionMan::load: 43 and the skies 44-48): never evicted here either. */
Mask Kept(void)
{
    Mask m = 0;
    for (int i = kSkyFirst; i <= kSkyLast; i++)
        m |= 1ull << i;
    return m;
}

/**
 * The next section set (round OF2: with eviction). The need is the union of every rider's locations within the
 * section pool: the riders' current locations first, by slot, then their next ones (round FZ: a finish-zone reset's
 * start first among them); a location that would take the estimate past the pool is left out (its rider rides on the
 * resident world; the game's own out-of-bounds reset catches a fall). What is resident and no rider needs stays until
 * the pool needs its room (lazy eviction: riders going back and forth across a boundary cost nothing). A commit is
 * either loads or unloads, never both (OF1: an unload queued with a load stayed in UnLoading under the load's stream
 * pause): when the needed sections do not fit beside the resident ones, the unloads come first, and the loads follow
 * in the next commit. Never unloaded: a section of any rider's current or next location, even one the cap left out
 * (an unload ends at a time the machine's streaming decides, while the simulation runs: a rider on an unloading
 * section desynchronised a 6-rider loopback), and the sections the game itself keeps. Deterministic: simulation state
 * and the disc's data only.
 * @param capped  the first location left out (-1 none)
 * @param needBlocks  the needed set's estimate (128 KB blocks)
 * @return the set to commit (the committed set: no change)
 */
Mask Wanted(cGame* game, int* capped, int* needBlocks)
{
    const int budget = Budget(game);
    Mask need = 0, held = Kept();
    *capped = -1;
    // The locations in their order: the riders' current ones, by slot, then (round FZ) the start a rider's finish-zone
    // reset waits for (its next: before the others' next ones, so the cap never leaves it out while a rider's next
    // location fits), then the other next ones
    int order[3 * kRiders], n = 0;
    for (int r = 0; r < kRiders; r++)
        order[n++] = sSim.cur[r];
    for (int asked = 1; asked >= 0; asked--)
        for (int r = 0; r < kRiders; r++)
            if ((sSim.zone[r] == kZoneAsked) == (asked != 0))
                order[n++] = sSim.next[r];
    for (int i = 0; i < n; i++) {
        const int loc = order[i];
        const Mask with = need | LocationMask(loc);
        held |= LocationMask(loc);
        if (with == need)
            continue;
        if (budget && MaskBlocks(game, with) > budget) {
            if (*capped < 0)
                *capped = loc;
            continue;
        }
        need = with;
    }
    *needBlocks = MaskBlocks(game, need);
    const Mask add = need & ~sSim.committed;
    if (!add)
        return sSim.committed;          // everything needed is resident (unneeded sections stay: lazy)
    if (!budget || MaskBlocks(game, sSim.committed | add) <= budget)
        return sSim.committed | add;    // a load commit
    const Mask drop = sSim.committed & ~held;
    if (drop)
        return sSim.committed & ~drop;  // an unload commit first (the loads next)
    Mask fit = sSim.committed;          // no room can be made: the needed locations that fit beside the resident
    for (int i = 0; i < n; i++) {
        const Mask with = fit | (LocationMask(order[i]) & need);
        if (MaskBlocks(game, with) <= budget)
            fit = with;
        else if (*capped < 0)
            *capped = order[i];
    }
    return fit;
}

/** "3,17,18" of @p m's sections into @p out. */
const char* MaskText(Mask m, char* out, int size)
{
    int n = 0;
    out[0] = 0;
    for (int i = 0; i < kSections && n < size - 4; i++)
        if (m >> i & 1)
            n += snprintf(out + n, (size_t)(size - n), "%s%d", n ? "," : "", i);
    return out;
}

/** Logs, except in a re-simulated tick (whose first run logged it). */
bool Quiet(void)
{
    return PcRollbackResimulating() != 0;
}

/**
 * Round OF2: an online client's lockstep after a commit settled: the AI tick before which it still begins confirmed
 * ticks only (the ring restarts at the first settled frame; a tick begun unconfirmed in the frames around it found no
 * point to roll back to: the 6-human loopback's "AI tick 643 not in the ring"). The client's own, outside the
 * simulation (not in sSim, so a rollback leaves it).
 */
int sLockUntil = -1;

enum { kSettleLock = 8 };   ///< confirmed-only ticks after a commit has settled

/**
 * Round FS1: a commit's sections are on their way (set by Commit, cleared once they have settled). This machine's own
 * (outside the simulation): the world view's states and the game's stream pause count as settling only then. Without
 * a commit the stream pause is the local camera waiting for its streamed data (cGame's own, per machine: the race
 * rollback copes with it), not a section change: counted, it ended the ring with no commit and no hold (the 6-human
 * loopback's client 4 at AI ticks 46 and 3,539: MODES_ONLINE.md 12.7).
 */
int sInFlight;

/**
 * Round SP: 1 while a load commit's sections have not settled within the frames' pump (Pump): the frames are held
 * whole (PcNetFreeRideHold: drawn, not simulated) and each pumps on, so the tick after the commit runs only once they
 * have settled, on every machine, whether that took the commit's frame or more.
 */
int sPumping;

/**
 * Round K12b (pc/net/snapjoin.cpp): this process's section commits in the world, in order (the server sends its list
 * to a snapshot joiner), and a joiner's replay of the server's list in place of its own decisions. Per process.
 */
struct sJoinLog {
    enum { kMax = 1024 };
    int n;                          ///< commits logged (past kMax: the list is too long for a join)
    int aiTick[kMax];
    Mask mask[kMax];
    int settleWatch;                ///< a commit's sections settle: its end is noted at a tick's end
    int settledAi;                  ///< the AI tick the newest commit had settled by (-1: settling)
    int replay;                     ///< 1: replaying rep[]
    int repN, repNext;
    Mask rep[kMax];
    int repLoaded;                  ///< the replay's sections as loaded: hashed (PcSnapJoinSectionsLoaded)
} sJl;

/** The session's first tick: every rider at the start location, the committed set what the game loaded for it. */
void SetUp(cGame* game)
{
    if (sSim.on)
        return;
    sLockUntil = -1;
    sInFlight = 0;
    sPumping = 0;
    sJl.n = 0;                      // round K12b: a new world's commit list
    sJl.settleWatch = 0;
    sJl.settledAi = game->AI->AITick;
    memset(&sSim, 0, sizeof sSim);
    sSim.on = 1;
    sSim.startTick = game->AI->AITick;
    sSim.pendingTick = -1;
    const int start = game->SectionMan->mBELocationID;
    sSim.startLoc = start;
    for (int r = 0; r < kRiders; r++) {
        sSim.cur[r] = r < sCfg.humans ? start : -1;
        sSim.next[r] = -1;
        sSim.finished[r] = -1;
        sSim.sky[r] = start;
        sSim.zone[r] = kZoneNone;
    }
    sSim.committed = LocationMask(start);
    if (!Quiet()) {                     // each location's estimate (the notes' table; the cap's data)
        char line[400];
        int n = 0;
        for (int l = 0; l < kLocations; l++)
            n += snprintf(line + n, sizeof line - (size_t)n, "%s%d:%d", l ? " " : "", l,
                          MaskBlocks(game, LocationMask(l)));
        HostLog("freeroam", "location estimates (128 KB blocks): %s", line);
        if (getenv("SSX3_FREEROAM_SETS")) { // round MEM1: the largest location sets (MODES_ONLINE.md 12.6)
            n = 0;
            for (int i = 0; i < kSections; i++)
                n += snprintf(line + n, sizeof line - (size_t)n, "%s%d", i ? " " : "", SectionBlocks(game, i));
            HostLog("freeroam", "section estimates (128 KB blocks, sections 0-%d): %s", kSections - 1, line);
            for (int l = 0; l < kLocations; l++) {
                char m[160];
                HostLog("freeroam", "location %d sections %s", l, MaskText(LocationMask(l), m, sizeof m));
            }
        }
    }
    if (!Quiet()) {
        char m[160];
        HostLog("freeroam", "session: %d riders at location %d from AI tick %d; sections %s (pool %d blocks); timer %d "
                "s, finish zones %s, host end %s; %d collectibles out of the world", sCfg.humans, start, sSim.startTick,
                MaskText(sSim.committed, m, sizeof m), Budget(game), sCfg.fr.session, sCfg.fr.finish ? "on" : "off",
                sCfg.fr.end ? "scripted" : "none", sCollectOut);
    }
    sCollectOut = 0;
}

/**
 * PcNetFreeRideSettling's test. Round SP: @p pause 0 leaves the game's stream pause out (Pump's: the frames' views set
 * it, at a render too, for their own pages, which the simulation does not read).
 */
int Settling(int pause)
{
    for (int i = 0; i < kSections; i++) {
        const int st = cSectionMan_mSectionMap_fr[i].State;
        if (st != kSectionMap_Empty && st != kSectionMap_Loaded && st != kSectionMap_Active)
            return 1;
    }
    // The section map can call a section active before the world view has its data (its global page): while a commit's
    // sections are on their way, the world view's own state for every committed section the map holds, and the game's
    // stream pause, decide (a ring restarted on the map's word alone restored the world cache mid-load: the sync test
    // held, but its run left the plain run's at AI 660). Round FS1: only then (sInFlight).
    if (!sInFlight)
        return 0;
    const cGame* game = SSXApp ? SSXApp->Game : 0;
    const cWorldCache* wc = game && game->World ? game->World->m_pWorldCache : 0;
    if (!game || !wc || (pause && game->IsStreamPaused) || !game->SectionMan->m_bStreamReady)
        return 1;
    const cWorldView* view = &wc->m_WorldView;
    for (int i = 0; i < kSections; i++) {
        const int ws = cSectionMan_mSectionMap_fr[i].iWorldSectionID;
        if (!(sSim.committed >> i & 1) || ws < 0 || ws >= 64
            || cSectionMan_mSectionMap_fr[i].State == kSectionMap_Empty)   // (one the game left empty: not waited for)
            continue;
        const int st = view->mp_SectionState[ws].state;
        if (st != kSection_Loaded && st != kSection_Active)
            return 1;
    }
    sInFlight = 0;
    return 0;
}

/**
 * Round SP (fork issue #30): a load commit's sections streamed in at once. The game streams a section's data through
 * one buffer that main empties once a frame, under the stream pause, and the CD reader thread (EE priority 12, under
 * main's 1) refills it only while main waits for the next vblank: a commit took 2 to 13 frames (65-290 ms) on every
 * machine at once, the race server's included (the user's All Peaks; measured: 0.3-0.7 MB read a frame). Here the
 * stream pause's own frame work (cGame::update's paused branch, without the flow's step: the world's update with the
 * bandwidth limit lifted, the views', the section manager's while its stream is not ready) runs in rounds, the reader
 * threads let run between them (HostYieldEeThreads), until the sections are in (Settling(0)) and the views' pages too,
 * or kPumpRounds / kPumpMs pass. Sections still out hold the next frames whole (PcNetFreeRideHold), each pumping on,
 * so the tick after the commit always runs on them and after their scripts. No tick runs meanwhile; the frames and
 * rounds it takes differ between machines as the count of paused frames did (the server's 7 and a client's 2 hashed
 * alike), and a run pumped one round a frame hashes as one pumped at once.
 */
void Pump(cGame* game)
{
    const unsigned long long t0 = PlatNetNowNs();
    unsigned int rounds = 0;
    cSectionMan* sm = game->SectionMan;
    while ((Settling(0) || !cGameViewMan_isStreamReady(game->ViewMan)) && rounds < kPumpRounds
           && PlatNetNowNs() - t0 < kPumpMs * 1000000ull) {
        game->World->m_pWorldCache->m_StreamMan.m_bLimitBandWidth = 0;
        game->World->update();
        cGameViewMan_updateAll(game->ViewMan);
        if (!sm->m_bStreamReady)
            cSectionMan_update(sm);
        HostYieldEeThreads();
        rounds++;
    }
    sCfg.pumpRounds += rounds;
    sCfg.pumpFrames++;
    sCfg.pumpNs += PlatNetNowNs() - t0;
}

/** The commit of the decided set: the game's own section requests, then the rollback's fence. */
void Commit(cGame* game, int tick)
{
    const Mask add = sSim.pending & ~sSim.committed;
    const Mask drop = sSim.committed & ~sSim.pending;
    cSectionMan* sm = game->SectionMan;
    // Loads or unloads, never both (Wanted): an unload runs with the simulation (no stream pause; the rollback takes
    // no point until it has settled and an online client runs in lockstep meanwhile), a load under the game's stream
    // pause.
    for (int i = 0; i < kSections; i++)
        if (drop >> i & 1)
            sm->unloadSection(i);
    for (int i = 0; i < kSections; i++)
        if (add >> i & 1)
            sm->activateSection(i);
    sSim.unloads += drop != 0;
    sSim.scripts |= add;            // their global world scripts, once loaded (RunSectionScripts)
    if (!Quiet() && sSim.commits != sCfg.lastLogged) {
        char a[160], d[160], w[160];
        HostLog("freeroam", "AI tick %d: commit %d (decided at %d): + %s, - %s; resident %s", tick, sSim.commits + 1,
                sSim.pendingTick, MaskText(add, a, sizeof a), MaskText(drop, d,
                sizeof d), MaskText(sSim.pending, w, sizeof w));
        sCfg.lastLogged = sSim.commits;
    }
    if (!PcRollbackResimulating()) {        // round K12b: the list a snapshot joiner replays
        if (sJl.n < sJoinLog::kMax) {
            sJl.aiTick[sJl.n] = tick;
            sJl.mask[sJl.n] = sSim.pending;
        }
        sJl.n++;
        sJl.settleWatch = 1;
        sJl.settledAi = -1;
    }
    sSim.committed = sSim.pending;
    sSim.pendingTick = -1;
    sSim.commits++;
    PcRollbackFence("free ride: a section commit");
    sInFlight = 1;
    if (!Quiet()) {
        sCfg.settling = 1;
        sCfg.settleNs = PlatNetNowNs();
        sCfg.settleFrames = 0;
    }
    sCfg.pumpRounds = sCfg.pumpFrames = 0;
    sCfg.pumpNs = 0;
    sLockUntil = tick + kSettleLock;    // round SP: an online client's confirmed-only ticks after the commit, as after
                                        // a settle over frames (PcNetFreeRideLockFrom: one in its frame never shows)
    if (add) {                      // round SP: a load's sections in now (an unload runs with the ticks)
        cSectionMan_update(sm);     // (the requests taken, as the frame's own update would: its stream not ready)
        Pump(game);
        sPumping = Settling(0);
    }
}

/** Once a commit's sections have settled: the frames and time it took, the section pool and the arena. */
void MeasureSettled(cGame* game)
{
    if (!sCfg.settling || Quiet())
        return;
    sCfg.settleFrames++;
    if (PcNetFreeRideSettling())
        return;
    sCfg.settling = 0;
    const cWorldCache* wc = game->World ? game->World->m_pWorldCache : 0;
    const cWorldMemoryMan* mem = wc ? wc->m_pWorldMemMan : 0;
    char m[160];
    HostLog("freeroam", "commit %d settled by tick %u after it, %.1f ms after it (the pump: %u rounds in %u frames, "
            "%.1f ms); 128 KB blocks used %u of %u (estimate %d); resident %s; arena high-water %.1f MB", sSim.commits,
            sCfg.settleFrames, (PlatNetNowNs() - sCfg.settleNs) / 1e6, sCfg.pumpRounds, sCfg.pumpFrames,
            sCfg.pumpNs / 1e6,
            mem ? mem->m_BlockAllocator[2].m_uiTotalBlocks - mem->m_BlockAllocator[2].m_uiNumFreeBlocks : 0,
            mem ? mem->m_BlockAllocator[2].m_uiTotalBlocks : 0, MaskBlocks(game, sSim.committed),
            MaskText(sSim.committed, m, sizeof m), PlatArenaHighWater() / 1048576.0);
}


/**
 * Round MW (fork issue #29): the missions' world-update scripts of world section @p ws, as cWScriptMan::updateWorld
 * runs them for every loaded section (cWScriptMan::setupMissions, from cGFTrackStartState::loseFocus at a location's
 * start, on every game path and mode): each mission but the local one runs its script MissionScriptId[3] in a fresh
 * 8-entry local table. They set the mission's objects as the career stands; here every mission query answers 0
 * (freeroam_mission), so they hide the Big Challenges' gates, icons and objects (ERA5's first: 44 objects and its
 * icons). The game's own updateWorld runs every loaded section's again; this one runs the commit's new ones only.
 * @return the scripts run
 */
int RunMissionWorldScripts(cWScriptMan* wm, int ws)
{
    const int n = wm->World->getNumMissionScripts(ws);
    const tWScriptMissionData* defs = wm->World->getMissionScripts(ws);
    int ran = 0;
    for (int j = 0; defs && j < n; j++) {
        const char* code = defs[j].ProcessId != wm->LocalMissionId && !PcCtmMissionSkip(defs[j].ProcessId)
                         ? wm->getScriptCode(defs[j].MissionScriptId[3]) : 0;   // round K10: co-op, either rider's
        if (!code)
            continue;
        luno_cLunoTable table(8);
        luno_cLunoFunc func;
        luno_cLunoVar ret;
        luno_cLunoVM vm;
        func.init(code, 0);
        vm.run(func, table, ret);
        ran++;
    }
    return ran;
}

/**
 * Round FS1: the global world scripts of the sections a commit loaded, once they have settled (before the frame's
 * rollback point and its tick: every machine at the same AI tick, the commit's). The game runs a section's global
 * scripts only at a location's start (cWScriptMan::runGlobalScripts from cGFTrackStartState::gainFocus, for the
 * sections loaded then); they set the section up: its multi-particle systems (MultiParticle), avalanche nodes and
 * emitters, its collectibles' pool. Without them a section loaded by a commit had none, and an instance's focus script
 * that adds itself to its multi-particle system (MultiParticleInst -> cMultiParticleMan::addInst) read a null system
 * (MODES_ONLINE.md 12.7: every machine crashed when rider 0 rode past ERA5's instances beside Peak 3's hub).
 * As runGlobalScripts: no rider (Being -1) and no instance, process or collision context. The collectibles' pool is
 * the game's one pool, emptied by runGlobalScripts before the location's scripts fill it (64 instances, unchecked;
 * each location's scripts collect about 30 into pool 0): a free ride has no collectibles (D8), so the pool is set
 * aside, emptied before each section's scripts (one location's own, as at its start) and put back. Emptied once for
 * all (a commit of locations 0, 2, 3 and 4 together), 115 ids ran past it into cWScriptMan::GlobalTables and ERA5's
 * fifth script crashed in cLunoTable's operator[] (the six-location run, fr6).
 */
void RunSectionScripts(cGame* game)
{
    cWScriptMan* wm = sFrWScriptMan;
    if (!wm || !wm->World || !wm->World->m_pWScriptCache)
        return;
    const cCollectPool pool = wm->CollectPools[0];
    const int being = wm->Being;
    wm->Being = -1;
    int sections = 0, scripts = 0;
    // Round K2: in a career world segment the sections run in world section order (runGlobalScripts' order: a
    // location's collectibles' bits follow it), each from its location's pool so far (PcCtmCollectSection)
    int order[kSections], no = 0;
    for (int i = 0; i < kSections; i++)
        order[no++] = i;
    if (PcCtmWorldOn())
        for (int a = 1; a < no; a++)
            for (int b = a; b > 0 && cSectionMan_mSectionMap_fr[order[b - 1]].iWorldSectionID
                                         > cSectionMan_mSectionMap_fr[order[b]].iWorldSectionID; b--) {
                const int x = order[b];
                order[b] = order[b - 1];
                order[b - 1] = x;
            }
    for (int oi = 0; oi < no; oi++) {
        const int i = order[oi];
        const int ws = cSectionMan_mSectionMap_fr[i].iWorldSectionID;
        if (!(sSim.scripts >> i & 1) || ws < 0 || wm->World->m_pWScriptCache->mpCache[ws].mState != kWSCacheState_Ready)
            continue;
        const tWScriptGlobalData* script = wm->World->getGlobalScripts(ws);
        const int n = script ? wm->World->getNumGlobalScripts(ws) : 0;
        wm->CollectPools[0].init();     // (each section's scripts from an empty pool)
        PcCtmCollectSection(ws, &wm->CollectPools[0]);  // round K2: a career's: its location's pool so far
        for (int j = 0; j < n; j++, script++) {
            wm->Inst = 0;
            wm->CollideInfo = 0;
            wm->IntersectInfo = 0;
            wm->CurrentProcess = 0;
            wm->CurrentTask = 0;
            wm->runScript(script->ScriptId);
        }
        sections++;
        scripts += n;
    }
    int missions = 0;                   // round MW: then their missions' world-update scripts (the game's order)
    for (int i = 0; i < kSections; i++) {
        const int ws = cSectionMan_mSectionMap_fr[i].iWorldSectionID;
        if ((sSim.scripts >> i & 1) && ws >= 0 && wm->World->m_pWScriptCache->mpCache[ws].mState == kWSCacheState_Ready)
            missions += RunMissionWorldScripts(wm, ws);
    }
    wm->Inst = 0;
    wm->CollideInfo = 0;
    wm->IntersectInfo = 0;
    wm->CurrentProcess = 0;
    wm->CurrentTask = 0;
    wm->Being = being;
    wm->CollectPools[0] = pool;
    PcCtmCollectSection(-1, &wm->CollectPools[0]);  // round K2: the race's location and pool the rider's again
    if (!Quiet()) {
        char m[160];
        HostLog("freeroam", "AI tick %d: the global world scripts of sections %s: %d scripts in %d sections; %d "
                "collectibles out of the world; %d missions' world updates", game->AI->AITick,
                MaskText(sSim.scripts, m, sizeof m), scripts, sections, sCollectOut, missions);
    }
    sCollectOut = 0;
    sSim.scripts = 0;
}

/**
 * SSX3_FREEROAM_TRACE=N (a test): every N race ticks, each rider's position, speed, motion state and distance left on
 * the start location's track path (the free ride's race tick: the game's event clock does not run in a free ride, so
 * SSX3_TICK_LOG says nothing there).
 */
void Trace(cGame* game, int raceTick)
{
    static int every = -1;
    if (every < 0) {
        const char* e = getenv("SSX3_FREEROAM_TRACE");
        every = e && *e ? atoi(e) : 0;
    }
    if (every <= 0 || raceTick % every || Quiet())
        return;
    char line[720];
    int n = snprintf(line, sizeof line, "race tick %d:", raceTick);
    for (int r = 0; r < sCfg.humans && r < kRiders && n < (int)sizeof line - 80; r++) {
        cRider* rider = game->AI->Riders[r];
        if (!rider)
            continue;
        const t4Vector& p = rider->mPosition;
        const t4Vector& v = rider->mVelocity;
        n += snprintf(line + n, sizeof line - (size_t)n, " r%d (%.0f %.0f %.0f) v %.0f m%d d %.0f", r, p.x, p.y, p.z,
                      __builtin_sqrtf(v.x * v.x + v.y * v.y + v.z * v.z), rider->getMotionState(),
                      rider->MinDistanceLeft);
    }
    HostLog("freeroam", "%s", line);
}

/** Round ACLOG: how each rider came to its current location, and its starts again (PcNetFreeRideStarts; no simulation
 *  state: the race server never re-simulates, and nobody else reads it). */
int sHow[kRiders], sStarts[kRiders];

/** SSX3_FREEROAM_PLACE ("tick:rider:location,..."): a test's location changes at race ticks (riders not moved). */
void Place(int raceTick)
{
    for (int i = 0; i < sCfg.places; i++) {
        const int r = sCfg.place[i][1];
        if (sCfg.place[i][0] != raceTick || r < 0 || r >= kRiders)
            continue;
        if (sSim.cur[r] == sCfg.place[i][2])
            continue;                   // (a tick's end can come twice: once is enough)
        sSim.cur[r] = sCfg.place[i][2];
        sHow[r] = kPcFreeRideByTransport;
        sSim.next[r] = -1;
        if (!Quiet())
            HostLog("freeroam", "race tick %d: SSX3_FREEROAM_PLACE puts rider %d's location at %d (a test)", raceTick,
                    r, sCfg.place[i][2]);
    }
}

/**
 * Round FC: the free ride is on one of SSX 3's courses (a race, Slopestyle, Big Air or Super Pipe course: locations
 * 0-13), or (round TN) an imported track's (location 22: one course, its sections the track's own), not the
 * backcountry. A course is one run from its gate to its finish line: its riders start on the gate, and with finish
 * zones on (round FZ) a rider past its finish line may ride it again from the gate (Respawn).
 */
bool Course(void)
{
    return (sCfg.location >= kCourseFirst && sCfg.location <= kCourseLast) || sCfg.location == kImported;
}

/**
 * Round FC: the course's own start spots for riders 0 .. n - 1: the type-1 start points with those arguments (a race
 * course's gate has six, the race's grid; a trick course's three). getStartpoint gives a rider with no spot of its own
 * the list's first entry, so the count decides: below the riders, the gate's row (CourseSpawn).
 */
int CourseSpots(int n)
{
    const int count = ((const int*)(void*)gPaths)[0];
    const tPathStartpoint* points = *(tPathStartpoint**)(void*)(gPaths + 4);
    int spots = 0;
    for (int k = 0; k < n; k++)
        for (int i = 0; i < count; i++)
            if (points[i].Type == 1 && points[i].Arg == k) {
                spots++;
                break;
            }
    return spots;
}

/**
 * Round FC: rider @p idx's start on a course's gate (the descriptor's start -1, the course's start): its own spot when
 * the course has one for every rider (a race course's six; up to three riders on a trick course), else the gate's two
 * spots and a row beside them (riders 2-5: the backcountry Race's gate, round EV: PcNetGateRow). The course's data
 * only: the same on every machine.
 * @return the start point, or null for the game's pick
 */
tPathStartpoint* CourseSpawn(int idx)
{
    const int riders = sCfg.humans < kRiders ? sCfg.humans : kRiders;
    if (idx == 1 && PcCtmWorldOn() && PcCtmCoop()) {
        // round K16: a co-op career's world: a gate's first two spots stand 150 apart, shoulder to shoulder, and the
        // two riders fell over each other at once; the second one's moves out on their line
        const tPathStartpoint* a = (const tPathStartpoint*)cPathSys_getStartpoint(gPaths, 1, 0);
        const tPathStartpoint* b = (const tPathStartpoint*)cPathSys_getStartpoint(gPaths, 1, 1);
        const float dx = b ? b->Pos.x - a->Pos.x : 0.0f, dy = b ? b->Pos.y - a->Pos.y : 0.0f;
        const float len = __builtin_sqrtf(dx * dx + dy * dy);
        if (len > 1.0f && len < (float)kCoopSpacing) {
            tPathStartpoint& sp = sCfg.spawn[1];
            sp = *b;
            sp.Pos.x = a->Pos.x + dx * ((float)kCoopSpacing / len);
            sp.Pos.y = a->Pos.y + dy * ((float)kCoopSpacing / len);
            return &sp;
        }
    }
    if (CourseSpots(riders) == riders || idx < 2)
        return (tPathStartpoint*)cPathSys_getStartpoint(gPaths, 1, CourseSpots(riders) == riders ? idx : idx & 1);
    return PcNetGateRow(idx, &sCfg.spawn[idx]) ? &sCfg.spawn[idx] : 0;
}

/**
 * Round FC: a course's next run for rider @p r: the game's own reset of a rider for a new run (cRider::initAlways: the
 * run's points, path, timers and the start, which hook freeroam_spawn puts on its gate spot, as at the session's
 * start), then the game's placement cleanup with the camera told (cleanupAfterPutAt(1), as the game's own resets: the
 * chase camera following that rider snaps to it). At a tick's end on every machine, from simulation state only.
 * Round FZ: the finish-zone reset the rider asked for (finish zones on), on a course or the backcountry (its start:
 * the host's start point, at the start's location: the rider's location, next location and sky become the start's).
 */
void Respawn(cGame* game, int r, bool zone = true)
{
    cRider* rider = r < game->AI->NumberOfRidersAllocated ? game->AI->Riders[r] : 0;
    sSim.zone[r] = kZoneNone;
    if (!rider)
        return;
    const int was = sSim.cur[r];
    sStarts[r]++;
    sSim.cur[r] = sSim.startLoc;
    sSim.next[r] = -1;
    sSim.sky[r] = sSim.startLoc;
    sSim.resets += zone;
    const int points = rider->mMetrix ? (int)rider->mMetrix->Totals.TotalPoints : 0;
    rider->initAlways();
    rider->cleanupAfterPutAt(true);
    PcTracksRiderPlaced(r);     // an imported course's forces let go of it (round MX: a ZBoost catch held it)
    if (!zone)
        return;
    if (!Quiet())
        HostLog("freeroam", "AI tick %d: rider %d resets to the %s (its reset button at a finish zone; the run "
                "before: %d points; from location %d)", game->AI->AITick, r, Course() ? "gate" : "start", points, was);
    if (!Quiet() && r == PcNetViewRider())  // round RM1: the rider this machine shows (its own, or the one watched)
        PcFreeRideMusicReset("finish-zone reset");  // round AU2: the next song (pc/freeridemusic.cpp)
}

/**
 * The session's end for everyone (one tick on every machine). The server logs the session's line (the hub's
 * results: tools/online/ssx3hub/races.py) and exits as at a race's end; a client says its goodbye and goes back to the
 * front end (a hub race: the lobby, hook hub_return).
 */
void End(cGame* game, const char* why)
{
    sSim.ended = 1;
    if (Quiet())
        return;
    char pts[96];
    int n = 0;
    pts[0] = 0;
    for (int r = 0; r < sCfg.humans && r < kRiders; r++) {
        const cRider* rider = game->AI->Riders[r];
        n += snprintf(pts + n, sizeof pts - (size_t)n, "%s%d", r ? " / " : "",
                      rider && rider->mMetrix ? (int)rider->mMetrix->Totals.TotalPoints : 0);
    }
    HostLog("freeroam", "AI tick %d: the session ends (%s); points %s; %d commits (%d of them unloads); %d resets at "
            "a finish zone", game->AI->AITick, why, pts, sSim.commits, sSim.unloads, sSim.resets);
    char fin[64];
    n = 0;
    fin[0] = 0;
    for (int r = 0; r < sCfg.humans && r < kRiders; r++)
        n += snprintf(fin + n, sizeof fin - (size_t)n, "%s%d", r ? " " : "", sSim.finished[r] >= 0 ? 1 : 0);
    PcNetRideLog("the free ride's end");    // round R1: the server's riding line (before the hub's end line)
    HostLog("race", "race %d free ride: %s at race tick %d; riders %d; finished %s", PcRaceNumber(), why,
            PcRaceTick(), sCfg.humans, fin);
    char what[64];
    snprintf(what, sizeof what, "free ride: %s", why);
    if (PcNetIsServer()) {
        PcRaceSessionOver(what);        // the server: exits as at a race's end (its goodbye at exit)
        return;
    }
    PcNetClientQuit(what);  // a client: the goodbye first, as the pause menu's Quit (else its UI still thinks it races)
    PcRaceLeave(what);
}

} // namespace

extern "C" int PcNetFreeRideParseKey(const char* key, const char* value, PcFreeRideDesc* fr)
{
    int* const ints[] = {&fr->on, &fr->start, &fr->session, &fr->finish, &fr->end};
    const char* const names[] = {"freeride", "start", "session", "finish", "end"};
    for (int k = 0; k < (int)(sizeof names / sizeof names[0]); k++)
        if (!strcmp(key, names[k]))
            return sscanf(value, "%d", ints[k]) == 1;
    return -1;
}

extern "C" int PcNetFreeRideFormat(const PcFreeRideDesc* fr, char* buf, int size, int n)
{
    if (!fr->on)
        return n;
    int m = snprintf(n < size ? buf + n : 0, n < size ? (size_t)(size - n) : 0,
                     "freeride %d\nstart %d\nsession %d\nfinish %d\n", fr->on, fr->start, fr->session, fr->finish);
    n = m > 0 ? n + m : n;
    if (fr->end > 0) {      // round OF2: the scripted end only when set (as in race.cpp: the hub's descriptor has none)
        m = snprintf(n < size ? buf + n : 0, n < size ? (size_t)(size - n) : 0, "end %d\n", fr->end);
        n = m > 0 ? n + m : n;
    }
    return n;
}

extern "C" void PcNetFreeRideLoad(const PcFreeRideDesc* fr, int location, int humans)
{
    memset(&sSim, 0, sizeof sSim);
    memset(sHow, 0, sizeof sHow);
    memset(sStarts, 0, sizeof sStarts);
    sCollectOut = 0;
    sCfg.fr = *fr;
    sCfg.location = location;
    sCfg.humans = humans;
    sCfg.listed = 0;
    sCfg.lastLogged = -1;
    sCfg.settling = 0;
    sCfg.places = 0;
    for (const char* p = getenv("SSX3_FREEROAM_PLACE"); p && *p && sCfg.places < kPlaceMax;) {
        int* e = sCfg.place[sCfg.places];
        int used = 0;
        if (sscanf(p, "%d:%d:%d%n", &e[0], &e[1], &e[2], &used) != 3 || used <= 0)
            break;
        sCfg.places++;
        p += used;
        p += *p == ',';
    }
    for (int r = 0; r < kRiders; r++)
        sCfg.spawnAt[r] = -1;
    const char* sp = getenv("SSX3_FREEROAM_SPAWN");   // "i0,i1,...": slot k at start point ik (riders apart)
    for (int r = 0; sp && *sp && r < kRiders; r++) {
        int used = 0;
        if (sscanf(sp, "%d%n", &sCfg.spawnAt[r], &used) != 1 || used <= 0)
            break;
        sp += used;
        sp += *sp == ',';
    }
    FrBlockMemType& pool = cWorldMemoryMan_m_BlockMemType_fr[2];
    if (!fr->on && !PcNetMarathonLoaded()) {   // a race: the pool as it was (untouched unless a free ride raised it)
        if (sSavedBlocks >= 0)
            pool.count = sSavedBlocks;
        sSavedBlocks = -1;
        return;
    }
    if (sSavedBlocks < 0)
        sSavedBlocks = pool.count;
    const char* e = getenv("SSX3_FREEROAM_BLOCKS");
    pool.count = e && *e ? atoi(e) : kPoolBlocks;
    HostLog("freeroam", "%s for %d riders at location %d, start point %d: the section pool %d x %d KB",
            fr->on ? "free ride" : "a Marathon run's world", humans, location, fr->start, pool.count,
            pool.blockSize / 1024);
}

/**
 * Round K2 (pc/ctm/world.cpp): location @p location's world sections (its list, sky and transport sections:
 * LocationMask), ascending and each once. @return their number (at most @p max)
 */
extern "C" int PcNetFreeRideLocationSections(int location, int* ws, int max)
{
    const Mask m = LocationMask(location);
    int n = 0;
    for (int i = 0; i < kSections; i++) {
        if (!(m >> i & 1))
            continue;
        const int w = cSectionMan_mSectionMap_fr[i].iWorldSectionID;
        int k = 0;
        while (k < n && ws[k] < w)
            k++;
        if (w < 0 || (k < n && ws[k] == w) || n >= max)
            continue;
        memmove(ws + k + 1, ws + k, (size_t)(n - k) * sizeof *ws);
        ws[k] = w;
        n++;
    }
    return n;
}

extern "C" int PcNetFreeRideOn(void)
{
    return sCfg.fr.on && PcRaceActive();
}

extern "C" int PcNetFreeRideRiderLocation(int rider, int next)
{
    if (!WorldOn() || !sSim.on || rider < 0 || rider >= kRiders)
        return -1;
    return next ? sSim.next[rider] : sSim.cur[rider];
}

extern "C" int PcNetFreeRideStarts(int rider, int* how)
{
    *how = rider >= 0 && rider < kRiders ? sHow[rider] : kPcFreeRideByRide;
    return rider >= 0 && rider < kRiders ? sStarts[rider] : 0;
}

extern "C" int PcNetFreeRideFollow(int rider, int mate)
{
    if (!WorldOn() || !sSim.on || rider < 0 || rider >= kRiders || mate < 0 || mate >= kRiders)
        return 0;
    const int was = sSim.cur[rider];
    sSim.cur[rider] = sSim.cur[mate];
    sHow[rider] = kPcFreeRideByTransport;
    sSim.next[rider] = sSim.next[mate];
    sSim.sky[rider] = sSim.sky[mate];
    if (was != sSim.cur[rider])
        PcCtmWorldActivate(rider, sSim.cur[rider]);
    return 1;
}

extern "C" void PcNetFreeRideRollRange(unsigned int* lo, unsigned int* hi)
{
    *lo = (unsigned int)(size_t)&sSim;
    *hi = *lo + sizeof sSim;
}

extern "C" int PcNetFreeRideCommitList(int from, int* aiTick, unsigned long long* mask, int max)
{
    if (!sSim.on || sJl.n > sJoinLog::kMax)
        return -1;
    for (int i = 0; i < max && from + i < sJl.n; i++) {
        aiTick[i] = sJl.aiTick[from + i];
        mask[i] = sJl.mask[from + i];
    }
    return sJl.n;
}

extern "C" int PcNetFreeRideCommitState(int* settledAi)
{
    *settledAi = sJl.settleWatch || PcNetFreeRideSettling() ? -1 : sJl.settledAi;
    return sSim.on ? sSim.commits : -1;
}

extern "C" void PcNetFreeRideReplay(const unsigned long long* masks, int n)
{
    if (n < 0 || n > sJoinLog::kMax)
        return;
    if (!sJl.replay) {
        sJl.repNext = 0;
        sJl.repLoaded = 0;
        HostLog("freeroam", "snapshot join: replaying the server's %d section commit%s", n, n == 1 ? "" : "s");
    }
    for (int i = 0; i < n; i++)
        sJl.rep[i] = masks[i];
    sJl.repN = n;
    sJl.replay = 1;
}

extern "C" int PcNetFreeRideReplayLeft(void)
{
    if (!sJl.replay)
        return -1;
    return sJl.repN - sJl.repNext + (sSim.pendingTick >= 0) + (sJl.settleWatch || PcNetFreeRideSettling());
}

extern "C" void PcNetFreeRideReplayEnd(void)
{
    sJl.replay = 0;
}

extern "C" int PcNetFreeRideSettling(void)
{
    return WorldOn() && sSim.on ? Settling(1) : 0;
}

extern "C" int PcNetFreeRideHold(struct cGame* game)
{
    if (sPumping && WorldOn() && game && game->AI && sSim.on && !sSim.ended) {
        Pump(game);                     // round SP: a load commit's sections still on their way: this frame held
        sPumping = Settling(0);
        return sPumping;
    }
    sPumping = 0;
    if (!WorldOn() || !game || !game->AI || !sSim.on || sSim.ended || sSim.pendingTick < 0)
        return 0;
    const int next = game->AI->AITick + 1;          // the tick this frame would simulate
    const int last = next - 1;                      // the commit goes between ticks D + kCommitDelay and the next
    if (Quiet() || last - sSim.pendingTick < (sJl.replay ? 1 : kCommitDelay))
        return 0;                                   // (round K12b: a joiner's replay commits at once)
    // Round OF2: an online client began tick C = D + kCommitDelay only once it was confirmed (PcNetFreeRideLockFrom:
    // the net layer's own hold, which polls and sends while it waits, so nothing deadlocks), so C's state is final
    // here and no correction can reach back past the commit. The server and offline runs commit at once.
    Commit(game, last);
    return sPumping;                    // round SP: held while its sections settle
}

extern "C" int PcNetFreeRideLockFrom(void)
{
    if (!WorldOn() || !sSim.on || sSim.ended || !SSXApp || !SSXApp->Game || !SSXApp->Game->AI)
        return -1;
    const int now = PcRaceTick();                   // the race tick of the AI tick just run
    const int ai = SSXApp->Game->AI->AITick;
    if (PcNetFreeRideSettling()) {
        sLockUntil = ai + kSettleLock;
        return now + 1;                             // no ring point while sections settle: confirmed ticks only
    }
    if (ai < sLockUntil)
        return now + 1;                             // the ring's first ticks after the settle: still confirmed only
    if (sSim.pendingTick < 0)
        return -1;
    const int commitAi = sSim.pendingTick + kCommitDelay;
    const int ahead = commitAi - SSXApp->Game->AI->AITick;
    // Tick C until it has run; then (ahead 0: the commit comes in this frame's race_hold, after the net layer's frame)
    // the tick after it. Round FR (fork issue #7): that tick runs after the fence, outside any ring; begun predicted,
    // a correction of it found no ring and was lost (PcRollbackRequest: inactive), so the client's own rider left the
    // server's when its input reached the server late (a client held at C sends C + 1's late: the server's carried
    // input; the user's 0.2.3 test, commit 2's AI tick 16343) and the next hash sent it to the lobby.
    return ahead > 0 ? now + ahead : now + 1;
}

extern "C" void PcNetFreeRideFrame(struct cGame* game)
{
    if (!WorldOn() || !game || !game->AI || !game->SectionMan || !sSim.on || sSim.ended)
        return;
    if (sSim.scripts && !PcNetFreeRideSettling())   // round FS1: a commit's sections loaded: their global scripts
        RunSectionScripts(game);
    const cGame* g = game;
    if (g->AI->AITick != sCfg.lastTick) {
        sCfg.lastTick = g->AI->AITick;
        sCfg.stillFrames = 0;
        return;
    }
    if (++sCfg.stillFrames != 600 && sCfg.stillFrames != 6000)
        return;
    const cSectionMan* sm = g->SectionMan;
    char st[kSections * 2 + 1];
    for (int i = 0; i < kSections; i++)
        st[i] = (char)('0' + cSectionMan_mSectionMap_fr[i].State);
    st[kSections] = 0;
    HostLog("freeroam", "watchdog: no tick for %u frames at AI tick %d: game state %d (pending %d), AI state %d, "
            "stream paused %d, section stream ready %d, mode state %d mode %d, location %d; pause flags %#x, "
            "replay %d / %d, playback %d, loading module %d; section states %s", sCfg.stillFrames, g->AI->AITick,
            g->mCurrentStateID, g->mPendingStateID, g->AI->CurrentAIState, g->IsStreamPaused, sm->m_bStreamReady,
            sm->mModeState, sm->mMode, sm->mBELocationID, cPauseState_Flags, g->Replay ? g->Replay->State : -1,
            g->Replay ? cReplay_isPauseAI(g->Replay) : -1, g->PlaybackMan ? cPlaybackMan_isPauseAI(g->PlaybackMan) : -1,
            SSXApp && SSXApp->LoadingModule ? 1 : 0, st);
    char ps[160];
    int n = 0;
    for (int i = 0; i <= cPauseState_StackIdx && i < 8 && n < (int)sizeof ps - 16; i++)
        n += snprintf(ps + n, sizeof ps - (size_t)n, " %d(%#x)", cPauseState_Stack[i],
                      cPauseState_FlagsTable[cPauseState_Stack[i]]);
    HostLog("freeroam", "watchdog: pause stack%s; overlay status %d", ps, cOVStateManager_mStatus);
}

extern "C" void PcNetFreeRideTickEnd(struct cGame* game)
{
    if (!WorldOn() || !game || !game->AI || !game->SectionMan || sSim.ended)
        return;
    SetUp(game);
    MeasureSettled(game);
    const int t = game->AI->AITick;
    if (sCfg.places)
        Place(t - sSim.startTick);
    if (sJl.settleWatch && !PcNetFreeRideSettling()) {
        sJl.settleWatch = 0;                        // round K12b: the newest commit's sections have settled
        sJl.settledAi = t;
        if (sJl.replay)
            PcSnapJoinSectionsLoaded(game);         // (a joiner's own loads: the section check's reference)
    }
    if (sJl.replay) {                               // round K12b: a snapshot joiner replays the server's commits
        if (!sJl.repLoaded) {
            sJl.repLoaded = 1;
            PcSnapJoinSectionsLoaded(game);         // (the segment's start, as loaded)
        }
        if (sSim.pendingTick < 0 && !sJl.settleWatch && sJl.repNext < sJl.repN) {
            sSim.pending = sJl.rep[sJl.repNext++];
            sSim.pendingTick = t;
        }
        return;
    }
    int capped, needBlocks = 0;
    const Mask want = Wanted(game, &capped, &needBlocks);
    if (sSim.pendingTick < 0 && want != sSim.committed) {
        sSim.pending = want;
        sSim.pendingTick = t;
        if (capped >= 0 && !Quiet())
            HostLog("freeroam", "AI tick %d: location %d left out: the section pool is full (the riders' other "
                    "locations need %d of its %d blocks)", t, capped, needBlocks, Budget(game));
    }
    // The commit itself runs at cGame::update's entry after tick D + kCommitDelay (PcNetFreeRideHold), once that
    // tick is final everywhere: an online client's own input for it is only sent when it runs.
    const int raceTicks = t - sSim.startTick;
    Trace(game, raceTicks);
    char why[160];
    if (PcCtmBoundaryDue(why, sizeof why)) {
        End(game, why);         // round K2: a career's boundary request (an event gate, a station's menu, a Quit)
        return;
    }
    if (sCfg.fr.session > 0 && raceTicks >= sCfg.fr.session * kTicksPerSecond) {
        End(game, "the timer");
        return;
    }
    if (sCfg.fr.end > 0 && raceTicks >= sCfg.fr.end) {
        End(game, "the host's end");
        return;
    }
    if (!sCfg.fr.finish)
        return;
    // Round FZ: a reset asked for (PcNetFreeRideTickInput) is taken once the start's sections are committed (at once on
    // a course, whose start the riders never leave; a rider far across the backcountry first brings the start's
    // location back into the world: its next location, a commit). The commit is made between ticks on every machine
    // (PcNetFreeRideHold), so the committed set at a tick's end is the same everywhere.
    const Mask start = LocationMask(sSim.startLoc);
    for (int r = 0; r < sCfg.humans && r < kRiders; r++)
        if (sSim.zone[r] == kZoneAsked && (sSim.committed & start) == start)
            Respawn(game, r);
}

extern "C" int PcNetFreeRideSpawnOf(int rider, float* xy)
{
    if (!PcNetFreeRideOn() || rider < 0 || rider >= kRiders)
        return 0;
    const tPathStartpoint& sp = sCfg.spawn[rider];
    xy[0] = sp.Pos.x, xy[1] = sp.Pos.y;
    return xy[0] != 0.0f || xy[1] != 0.0f;
}

extern "C" void PcNetFreeRideStartAgain(struct cGame* game, int rider)
{
    if (PcNetFreeRideOn() && sSim.on && game && game->AI && rider >= 0 && rider < kRiders)
        Respawn(game, rider, false);
}

extern "C" void PcNetFreeRideTickInput(struct cGame* game)
{
    if (!PcNetFreeRideOn() || !sSim.on || sSim.ended || !sCfg.fr.finish || !game || !game->AI)
        return;
    cAI* ai = game->AI;
    for (int r = 0; r < sCfg.humans && r < kRiders && r < ai->NumberOfPlayersAllocated; r++) {
        cPlayer* pl = ai->Players[r];
        if (sSim.zone[r] != kZoneOffered || !pl || !pl->Input || !pl->Input->Pad
            || !cInput_getState(pl->Input, kInputReset))
            continue;
        sSim.zone[r] = kZoneAsked;
        if (sSim.cur[r] != sSim.startLoc)
            sSim.next[r] = sSim.startLoc;   // (as a Section Load: the start's sections wanted, not evicted)
        if (!Quiet())
            HostLog("freeroam", "AI tick %d: rider %d presses reset at a finish zone (at location %d, the start's %d)",
                    ai->AITick, r, sSim.cur[r], sSim.startLoc);
    }
}

extern "C" int PcNetFreeRideResetOffered(int rider)
{
    return PcNetFreeRideOn() && sSim.on && !sSim.ended && sCfg.fr.finish && rider >= 0 && rider < kRiders
           && sSim.zone[rider] == kZoneOffered;
}

namespace {

/**
 * Round MR2: a Section command's gate stays shown. The stations' gates come in pairs that take turns, made for the
 * career's one rider: the Load gate's collide script hides itself and shows the Activate gate, whose script hides
 * itself and shows the Load gate again (HideInstance, ShowInstance, Section; DBC2_D's instances 120 and 148, before
 * station D). With several riders, a rider close behind another found the gate hidden and had no Load or Activate:
 * its location stayed behind it (a Marathon run: the backcountry's paths in station D, its run's finish never
 * counted; Free Ride: its sections not in the union). Here the gate that ran the command is shown again as the game's
 * ShowInstance does (its Hide node deleted), in a collide script only; the gate it showed stays shown: from the first
 * rider through on, every rider passes both gates of a pair and has its own Load and Activate. Round MW: a SkySwap gate
 * too (it hides itself: Peak 1's into station B gave the first rider through its sky, and nobody else's).
 * @param changed  the command changed the rider's location (the log)
 */
void KeepGate(int being, int cmd, int location, bool changed)
{
    tInstanceRecord* inst = sFrWScriptMan && sFrWScriptMan->CollideInfo ? sFrWScriptMan->Inst : 0;
    cInstanceNode* node = inst ? inst->m_pActiveNode : 0;
    if (!node || !node->isType(ATYPE_HIDE))
        return;
    delete node;                    // (a rider still on the gate runs its script again: the command repeats, unlogged)
    if (changed && !Quiet())
        HostLog("freeroam", "AI tick %d: rider %d's %s gate to location %d (instance 0x%x) stays shown for the other "
                "riders", SSXApp->Game->AI->AITick, being, cmd == kCmdLoad ? "Load" : cmd == kCmdActivate ?
                "Activate" : "SkySwap", location,
                inst->m_RID);
}

} // namespace

/**
 * Hook freeroam_section (SectionFunc, the world scripts' Section command, once the script's rider is known to be a
 * human): the command becomes that rider's location (Load: its next, Activate: its current); UserSelect is ignored;
 * SkySwap becomes that rider's sky (round MW: sky_view draws it on the machines that show the rider).
 * @param being     the script's rider (cWScriptMan::Being)
 * @param cmd       the command (eSectionCmd)
 * @param location  the command's location (eBELocationID)
 * @return 1 when handled here (the game does nothing more), 0 for the game's own handling
 */
extern "C" int PcHook_freeroam_section(int being, int cmd, int location)
{
    if (!WorldOn() || being < 0 || being >= kRiders)
        return 0;
    if (cmd == kCmdLoad || cmd == kCmdActivate) {
        if (SSXApp && SSXApp->Game && SSXApp->Game->AI && SSXApp->Game->SectionMan)
            SetUp(SSXApp->Game);
        const int was = cmd == kCmdLoad ? sSim.next[being] : sSim.cur[being];
        if (cmd == kCmdLoad) {
            sSim.next[being] = location;
        } else {
            sSim.cur[being] = location;
            sSim.next[being] = -1;
            sHow[being] = kPcFreeRideByRide;
            PcCtmWorldActivate(being, location);    // round K2: a career's location start (pc/ctm/world.cpp)
        }
        if (!Quiet() && was != location)
            HostLog("freeroam", "AI tick %d: rider %d %s location %d", SSXApp->Game->AI->AITick, being,
                    cmd == kCmdLoad ? "approaches" : "enters", location);
        KeepGate(being, cmd, location, was != location);
        return 1;
    }
    // Round MW (fork issue #31): SkySwap (a station's or a course's gate) swaps the game's one sky to the newest loaded
    // sky (cSectionMan::skySwap), unloading the others: one rider's gate gave every screen its sky (round MR had made
    // it wait for a commit: the unload is a section change). Here it is that rider's sky, the command's location's;
    // nothing is loaded or unloaded (sky_swap), and each machine draws the sky of the rider it shows (sky_view).
    if (cmd == kCmdSkySwap) {
        if (SSXApp && SSXApp->Game && SSXApp->Game->AI && SSXApp->Game->SectionMan)
            SetUp(SSXApp->Game);
        const bool changed = sSim.sky[being] != location;
        if (!Quiet() && changed)
            HostLog("freeroam", "AI tick %d: rider %d's sky: location %d's (was %d's)", SSXApp->Game->AI->AITick,
                    being, location, sSim.sky[being]);
        sSim.sky[being] = location;
        KeepGate(being, cmd, location, changed);
        return 1;
    }
    if (cmd == kCmdUserSelect || cmd == kCmdUserSelectDJ) {
        if (PcCtmWorldOn() && PcRaceTick() >= 0) {  // round K2: a career's station menu leaves the world: a boundary
                                                    // (Transport, the lodge; before the start: ignored, as here)
            if (PcCtmWorldRiderParked(being) || PcCtmWorldRiderAuto(being)
                || PcCtmWorldLodgeDoor(being, cmd, sSim.cur[being]))
                return 1;           // round COLODGE: co-op: a lodge's door asks the partner
            if (!PcCtmStationSkip(being, cmd, sSim.cur[being]))   // round K6: unless the rider rode on from its menu
                PcCtmBoundary(kPcCtmBoundaryStation, cmd, sSim.cur[being]);
            return 1;
        }
        if (!Quiet())
            HostLog("freeroam", "rider %d: a station's menu (UserSelect %d) ignored", being, cmd);
        return 1;
    }
    return 0;
}

/**
 * Hook freeroam_game_mode (SetGameModeFunc, an event gate's start): ignored in the free ride.
 * @param mode  the section manager mode the gate would start
 * @return 1 (handled: no event, no mission failed) in the free ride, else 0
 */
extern "C" int PcHook_freeroam_game_mode(int mode)
{
    if (!WorldOn())
        return 0;
    if (PcCtmWorldOn() && PcRaceTick() >= 0) {  // round K2: a career's event gate leaves the world: a boundary (the
                                                // event's segment); round K11: in co-op the partner's Join first
        const cWScriptMan* wm = sFrWScriptMan;
        const int being = wm && wm->Being >= 0 && wm->Being < 2 ? wm->Being : 0;
        if (!PcCtmGateAsk(mode, sSim.cur[being], being))
            PcCtmBoundary(kPcCtmBoundaryEvent, mode, sSim.cur[0]);
        return 1;
    }
    if (!Quiet())
        HostLog("freeroam", "an event gate (mode %d) ignored", mode);
    return 1;
}

/**
 * Hook sky_swap (cSectionMan::skySwap, a sky pending and its swap triggered: the game's load, a transport's end):
 * round MW. The game's swap unloads every sky section but the newest loaded and points the one sky box at it; in the
 * multi-rider world each rider has its own sky (sSim.sky, from its SkySwap commands) and every sky section stays
 * loaded (Kept: the commits never unload one either; the 16 KB pool holds the five skies). The swap's flags clear as
 * the game's do; what is drawn is each view's (sky_view).
 * @param sm  the section manager
 * @return 1 (handled) in the multi-rider world, else 0
 */
extern "C" int PcHook_sky_swap(cSectionMan* sm)
{
    if (!WorldOn())
        return 0;
    if (!Quiet())
        HostLog("freeroam", "the game's sky swap (to section %d) left to each view: no sky unloaded",
                sm->m_iNextSkySectionID);
    sm->m_bTriggerSkySwap = 0;
    sm->m_bSkySwapPending = 0;
    sm->m_iNextSkySectionID = -1;
    return 1;
}

/**
 * Hook sky_view (cGame::render, before a view's sky box is drawn): round MW, presentation only. View 0 draws the sky
 * of the rider this machine shows (PcNetViewRider: the local rider, or the watched one): the sky section of its sky
 * location (sSim.sky; the descriptor's start before the session's first tick), once that section is loaded; until
 * then, or for a location with no sky of its own, the sky drawn last stays. The sky box (cGame::SkyBox) is read by its
 * render only (cSectionMan::skySwap, the only other user, is the game's no more here): the simulation never reads it.
 * @param game  the game
 * @param view  the view (ViewMan's index)
 */
extern "C" void PcHook_sky_view(cGame* game, int view)
{
    static int sLogged = -1;
    if (!WorldOn() || view != 0 || !game || !game->SkyBox)
        return;
    const int rider = PcNetViewRider();
    int loc = sCfg.location;
    if (sSim.on && rider >= 0 && rider < kRiders && sSim.sky[rider] >= 0)
        loc = sSim.sky[rider];
    // location 22 too, the location map's last row: a Track Packs course's world and its sky section (round TRK, fork
    // issue #91: with the game's swap left to the views, a free ride on an imported course drew no sky)
    if (loc < 0 || loc > kLocations)
        return;
    const int row = cSectionMan_mLocationMap_fr[loc].iBESkySectionID;
    if (row <= kSkyFirst || row > kSkyLast || cSectionMan_mSectionMap_fr[row].State != kSectionMap_Active)
        return;
    const int ws = cSectionMan_mSectionMap_fr[row].iWorldSectionID;
    cSkyBox* sky = game->SkyBox;
    if (ws < 0 || sky->m_iSectionID == ws)
        return;
    const int was = sky->m_iSectionID;
    tInstanceRecord* const inst = sky->m_pInstanceSky;
    sky->reset();
    sky->setSection(ws);
    if (!sky->m_pInstanceSky) {         // (its model not there yet: the last sky stays)
        sky->m_iSectionID = was;
        sky->m_pInstanceSky = inst;
        return;
    }
    if (!Quiet() && sLogged != ws)
        HostLog("freeroam", "the sky shown: rider %d's, location %d's (world section %d, was %d)", rider, loc, ws, was);
    sLogged = ws;
}

namespace {

/**
 * Round MST: the world sections view_sections left out of the view's draw (world view indexes), restored by
 * view_sections_end. This machine's presentation (outside the simulation).
 */
int sHidden[64];
int sNumHidden;
int sDrawnSwitch = -1;          // SSX3_WORLD_DRAWN=0 (a test): every resident section drawn, as before round MST
Mask sDrawnLogged = ~0ull;      // the last drawn set logged

/**
 * Round MST (fork issue #96): the sections the career would draw for rider @p r, from its own Section commands
 * (sSim.cur, sSim.next). The career's Activate (cSectionMan::activate) makes its location's sections active, and the
 * PS2 draws only active sections (FrustumIntersector's patch and instance tests, the crowds, flags and conveyors: the
 * world view's state 6); its Load of the next location (cSectionMan::load) unloads every section outside that
 * location's list and loads the next one's resident but inactive (state 5: collidable, not drawn) until its Activate.
 * So in a transition the career draws only what the two locations share (the transition section), and before its
 * Load only its own location's. The multi-rider world activates every section a commit loads and keeps those no rider
 * needs (lazy eviction), so the next course (a commit decided by the leader: before this rider's Activate) and the
 * last location's or other riders' sections were drawn where the courses' terrain overlaps (All Peaks' station C
 * before Ruthless Ridge: CRA3 and station C's branch to location 9; station D: DRA4, station D's branch to Peak 2's
 * backcountry). The skies and the transport section (43-48) are left to the game (the sky box: sky_view).
 * @return the sections to draw; every section (nothing left out) when the rider has no location of the mountain's
 */
Mask DrawnMask(int r)
{
    if (!sSim.on || r < 0 || r >= kRiders)
        return ~0ull;
    const int cur = sSim.cur[r], next = sSim.next[r];
    if (cur < 0 || cur >= kLocations || next >= kLocations)
        return ~0ull;               // (no location yet, or an imported track's location 22: its own world)
    Mask m = LocationMask(cur);
    if (next >= 0 && next != cur) {
        const Mask both = m & LocationMask(next);
        if (both & ~Kept())         // a career transition (the two lists share a section); else (a finish-zone reset's
            m = both;               // start, far from here) the rider's own location stays drawn
    }
    return m | Kept();
}

} // namespace

/**
 * Hook view_sections (cGame::render, at a view's start): round MST, presentation only. In a multi-rider world, view 0
 * draws the sections the shown rider's career would draw (DrawnMask): every other active section is marked loaded
 * (the world view's state 5) for the view's draw, so the game's own tests leave it out, as the PS2 leaves out a
 * resident section that is not active. Its loaded state (cWorldView::isSectionLoaded: 5 or 6), its pages and its
 * collision are unchanged, and view_sections_end marks it active again before anything else runs. Nothing the
 * simulation reads changes: the draw reads these states between the two hooks (the render's culling and draws; the
 * views' stream focus runs before them).
 * @param game  the game
 * @param view  the view (ViewMan's index)
 */
extern "C" void PcHook_view_sections(cGame* game, int view)
{
    sNumHidden = 0;
    if (sDrawnSwitch < 0) {
        const char* e = getenv("SSX3_WORLD_DRAWN");
        sDrawnSwitch = !(e && e[0] == '0');
    }
    if (!sDrawnSwitch || view != 0 || !WorldOn() || !game || !game->World || !game->World->m_pWorldCache)
        return;
    const int rider = PcNetViewRider();
    const Mask drawn = DrawnMask(rider);
    if (drawn == ~0ull)
        return;
    cWorldView* wv = &game->World->m_pWorldCache->m_WorldView;
    for (int i = 0; i < kSkyFirst; i++) {
        const int ws = cSectionMan_mSectionMap_fr[i].iWorldSectionID;
        if ((drawn >> i & 1) || ws < 0 || ws >= 64 || wv->mp_SectionState[ws].state != kSection_Active)
            continue;
        wv->mp_SectionState[ws].state = kSection_Loaded;
        sHidden[sNumHidden++] = ws;
    }
    if (drawn != sDrawnLogged && !Quiet()) {
        char m[160];
        HostLog("freeroam", "drawn: rider %d's sections (location %d, next %d): %s", rider, sSim.cur[rider],
                sSim.next[rider], MaskText(drawn & ~Kept(), m, sizeof m));
        sDrawnLogged = drawn;
    }
}

/**
 * Hook view_sections_end (cGame::render, after a view's patches): round MST. The sections view_sections left out of
 * the view's draw are active again.
 * @param game  the game
 * @param view  the view
 */
extern "C" void PcHook_view_sections_end(cGame* game, int view)
{
    (void)view;
    if (!sNumHidden || !game || !game->World || !game->World->m_pWorldCache)
        return;
    cWorldView* wv = &game->World->m_pWorldCache->m_WorldView;
    for (int k = 0; k < sNumHidden; k++)
        if (wv->mp_SectionState[sHidden[k]].state == kSection_Loaded)
            wv->mp_SectionState[sHidden[k]].state = kSection_Active;
    sNumHidden = 0;
}

/**
 * Hook freeroam_cash (cRiderMetrix::evAddCash): no money in the free ride (D8). Round K1: an online career's world
 * segment earns it, on the career's record (pc/ctm/ctm.cpp; the game's own evAddCash, as offline).
 * @return 1 (no cash, no popup) in the free ride, else 0
 */
extern "C" int PcHook_freeroam_cash(int kind, int amount)
{
    PcCtmDiag(1, (unsigned int)kind, amount);  // round K2: SSX3_CTM_POOL_LOG (a test's log, offline careers too)
    return WorldOn() && !PcCtmOn();
}

/**
 * Hook freeroam_collectible (cRider::flagEventAddCollectible): no collectibles in the free ride (D8). Round K1: an
 * online career's world segment collects them, on the career's record (the game's own credit, as offline).
 * @return 1 (nothing credited or awarded) in the free ride, else 0
 */
extern "C" int PcHook_freeroam_collectible(struct cRider* rider)
{
    (void)rider;
    return WorldOn() && !PcCtmOn();
}

/**
 * The start point of @p rider (hook freeroam_spawn below): every rider starts at the host's start point, in a
 * row across its direction (rider 0 in the middle, then right, left, ...). The path system's start points are listed
 * once (the candidates the host can pick, by index). Round FC: on a course with no start picked (-1), the course's
 * gate (CourseSpawn), at the session's start and at each new run (Respawn). Round TS: an imported Tricky course (the
 * rules word's kRuleStartCentred) takes Tricky's centred start lanes first (PcTracksStartLane, pc/tracks/race.cpp).
 * @param rider  the rider being placed
 * @param start  the start point initPath uses, replaced
 */
static void SpawnPoint(struct cRider* rider, struct tPathStartpoint** start)
{
    if (PcNetMarathonReattaching())                // round MR: a Marathon rider re-attached to its location's paths:
        return;                                    // its system's own start point (the game's swap), no row
    if (PcNetPackRowSpawn(rider, start))           // round BC1: 3-6 riders on an imported backcountry course
        return;
    if (!PcNetFreeRideOn() && PcTracksStartLane(rider, start))  // round TS: an imported Tricky course's centred
        return;                                                   // start lanes (not the free ride's own row)
    if (PcNetFormatJamSpawn(rider, start))         // round OM1b: a Jam's riders across the gate's two spots
        return;
    if (PcNetGateSpawn(rider, start))              // round EV: the backcountry's gate for 3-6 riders with contact
        return;
    if (!PcNetFreeRideOn() || !rider || !start)
        return;
    const int* list = (const int*)(void*)gPaths;      // the path system: the start point count, then the array
    const int count = list[0];
    tPathStartpoint* points = *(tPathStartpoint**)(void*)(gPaths + 4);
    if (!sCfg.listed && !Quiet()) {
        sCfg.listed = 1;
        for (int i = 0; i < count && i < 32; i++)
            HostLog("freeroam", "start point %d: type %d arg %d at (%.0f, %.0f, %.0f) facing (%.2f, %.2f)", i,
                    points[i].Type, points[i].Arg, points[i].Pos.x, points[i].Pos.y, points[i].Pos.z,
                    points[i].Dir.x, points[i].Dir.y);
    }
    const cRider* const r = rider;
    const int idx = r->mAIIndex;
    if (idx < 0 || idx >= kRiders)
        return;
    int pick = sCfg.spawnAt[idx] >= 0 ? sCfg.spawnAt[idx] : sCfg.fr.start;   // SSX3_FREEROAM_SPAWN: a test
    if (pick == kPcCtmStartBottom && PcCtmWorldOn()) {  // round K4: a course's bottom, after its event (a career world)
        for (int i = count - 1; i >= 0 && pick == kPcCtmStartBottom; i--)
            if (points[i].Type == 2)
                pick = i;                   // (the last Session point: the run's end, as the start points' order goes)
    }
    if (pick < 0 && Course()) {                     // round FC: a course's start is its gate
        if (tPathStartpoint* gate = CourseSpawn(idx))
            *start = gate;
        return;
    }
    tPathStartpoint* base = pick >= 0 && pick < count ? &points[pick]
                                                      : (tPathStartpoint*)cPathSys_getStartpoint(gPaths, 1, 0);
    if (!base)
        return;
    static const int kRow[kRiders] = {0, 1, -1, 2, -2, 3};
    tPathStartpoint& sp = sCfg.spawn[idx];
    sp = *base;
    float dx = base->Dir.x, dy = base->Dir.y;
    float len = dx * dx + dy * dy;
    if (len > 1e-6f) {
        float inv = 1.0f / __builtin_sqrtf(len);
        sp.Pos.x += -dy * inv * (float)(kRow[idx] * kSpacing);
        sp.Pos.y += dx * inv * (float)(kRow[idx] * kSpacing);
    }
    *start = &sp;
}

/**
 * Hook freeroam_spawn (cRider::initPath and the start point placements of cRider::initAlways: the rider's start
 * point): SpawnPoint's, then the way the rider faces there (round BC1b: PcSitStartFacing, pc/sitstart.cpp).
 * @param rider  the rider being placed
 * @param start  the start point the game uses, replaced
 */
extern "C" void PcHook_freeroam_spawn(struct cRider* rider, struct tPathStartpoint** start)
{
    SpawnPoint(rider, start);
    PcSitStartFacing(rider, start);
}

/**
 * Hook freeroam_finish (cRider::flagEventPathEvent, before its finish test): never the game's finish in the free ride;
 * with finish zones on (round FZ), a finish line offers the rider a reset to its start (the HUD's prompt; the press:
 * PcNetFreeRideTickInput), and its first crossing is recorded for the results. Round AF: the test fault
 * SSX3_RACE_MISS_TEST (PcRaceMissTest) clears it for its rider in any descriptor race.
 * @param rider   the rider at the path event
 * @param type    the event (ePathEventType; PE_FinishLine 1)
 * @param finish  the game's "trigger the finish line", cleared in the free ride
 */
extern "C" void PcHook_freeroam_finish(struct cRider* rider, int type, int* finish)
{
    PcNetMarathonFinish(rider, type, finish);   // round MR: a Marathon rider's finish line by its own location
    if (finish && type == PE_FinishLine && rider && PcRaceMissTest(((const cRider*)rider)->mAIIndex))
        *finish = 0;                    // round AF: a test fault, the rider misses the line (pc/net/race.cpp)
    if (!PcNetFreeRideOn() || !finish)
        return;
    *finish = 0;
    const cRider* const r = rider;
    if (!sCfg.fr.finish || type != PE_FinishLine || !r || r->mAIIndex < 0 || r->mAIIndex >= kRiders
        || r->mAIIndex >= sCfg.humans || !SSXApp || !SSXApp->Game || !SSXApp->Game->AI)
        return;
    const int idx = r->mAIIndex, tick = SSXApp->Game->AI->AITick;
    if (sSim.finished[idx] < 0)
        sSim.finished[idx] = tick;
    if (sSim.zone[idx] != kZoneNone)
        return;                         // (offered already, or asked)
    sSim.zone[idx] = kZoneOffered;
    if (!Quiet())
        HostLog("freeroam", "AI tick %d: rider %d crosses a finish line (%d points): its reset is offered", tick, idx,
                r->mMetrix ? (int)r->mMetrix->Totals.TotalPoints : 0);
}

/**
 * Hook freeroam_reset (cRider::checkForReset, the game's reset: the reset button's press, or an automatic reset): while
 * a free ride offers @p rider the finish-zone reset (or it was just asked for: the same tick's press), the button's
 * press is that reset (PcNetFreeRideTickInput, TickEnd's Respawn), not the game's own (back onto the course where the
 * rider is). An automatic reset (a reset surface, a stuck rider, a wipeout's) is the game's, as before.
 * @param rider         the rider
 * @param isResetInput  the button's press, cleared then
 */
extern "C" void PcHook_freeroam_reset(struct cRider* rider, bool* isResetInput)
{
    if (isResetInput && *isResetInput)
        PcCtmResetTest(rider, 1);       // (round K14's test log: SSX3_CTM_RESET_LOG)
    if (!PcNetFreeRideOn() || !rider || !isResetInput || !*isResetInput || !sSim.on || !sCfg.fr.finish)
        return;
    const int idx = ((const cRider*)rider)->mAIIndex;
    if (idx < 0 || idx >= kRiders || sSim.zone[idx] == kZoneNone)
        return;
    *isResetInput = 0;
    if (!Quiet() && SSXApp && SSXApp->Game && SSXApp->Game->AI)
        HostLog("freeroam", "AI tick %d: rider %d's reset button is the finish zone's reset, not the game's own",
                SSXApp->Game->AI->AITick, idx);
}

/**
 * Hook freeroam_mission (cWScriptMan::doMissionCmd; requestMessageCenter with @p cmd -1): no missions and no message
 * center in the free ride (D9: their offers and menus push a pause state that stops every rider); every question
 * answers 0.
 * @return 1 (handled, the answer 0) in the free ride, else 0
 */
extern "C" int PcHook_freeroam_mission(int cmd)
{
    if (PcCtmWorldOn())
        return cmd == -1;       // round K2: a career's Big Challenges are the game's own; the Message Center stays shut
    return WorldOn();
}

/**
 * Hook freeroam_paths (cAI::swaploadInjectedPathFile): the path system is one per game, and a location's path file
 * re-attaches every rider to that location's paths. The free ride keeps the one its start loaded (before its first
 * tick); per-rider path systems are the next step (MODES_ONLINE.md 8.5). Round K14: a career world segment takes the
 * game's rule and keeps each location's system (pc/net/marathon.cpp's per-location paths, as a Marathon run's).
 * @param section  the back-end section the file came with
 * @return 1 (refused: the file is freed) once the session runs, else 0
 */
extern "C" int PcHook_freeroam_paths(int section)
{
    if (!PcNetFreeRideOn() || !sSim.on || PcCtmWorldOn())
        return 0;                       // (round K14: a career world keeps each location's: pc/net/marathon.cpp)
    static int last = -1;               // (a section's files come in threes: UIDs 0, 1 and 2)
    if (!Quiet() && section != last)
        HostLog("freeroam", "section %d's path files refused (the start's paths stay)", section);
    last = section;
    return 1;
}

/**
 * Hook freeroam_track_start (cGFTrackStartState::gainFocus, its next state chosen; round FC). On the career's path the
 * game rides a course's location straight from the track start (kGFSM_Riding: the career's free roam passes through
 * the courses), and only the backcountry (14-16) goes through the event start. A multi-rider free ride on a course goes
 * the backcountry's way, EventStart (the riders' free-ride start: cAI::initFreeride, the replay's race start), PreEvent
 * (the race layer's load barrier: every machine starts the session at one tick) and Gate (skipped in a free ride) to
 * Riding; without the barrier the race layer never started the session (no race ticks, no inputs, no rollback).
 * Round K2: a career world segment that starts at a station (the lodge door: Peak 1's station, location 17) likewise.
 * @param next     the state after the track start, replaced
 * @param startup  its startup flag, replaced (the backcountry's 1)
 */
extern "C" void PcHook_freeroam_track_start(int* next, int* startup)
{
    if (PcCtmEventOn() && next && startup && *next == kGFSM_Riding) {
        // round K3 (pc/ctm/event.cpp): a career event segment starts its event as the event's gate does offline
        // (cSectionMan::eventbegin: cGame::setState(kGFSM_EventStart, 1, 0)), on the handler its load set up
        *next = kGFSM_EventStart;
        *startup = 1;
        const cGameModeMan* gm = SSXApp ? SSXApp->GameModeMan : 0;
        HostLog("freeroam", "a career event: the track start goes on to the event start (start flag 1, as the "
                "event's gate); handler %d, heat %d", gm ? gm->iCurrModeHandler : -1, gm ? gm->iNextHeat : -1);
        return;
    }
    if (!PcNetFreeRideOn() || !(Course() || PcCtmWorldOn()) || !next || !startup || *next != kGFSM_Riding)
        return;                 // (round K2: a career world segment's station start, the lodge door, likewise)
    *next = kGFSM_EventStart;
    *startup = 1;
    if (!Quiet())
        HostLog("freeroam", "the course's track start goes on to the event start (the barrier), as the backcountry's");
}

/**
 * Hook freeroam_collect_inst (cCollectPool::collectInst: a location's global scripts list its collectibles, at its start
 * or a commit's RunSectionScripts): on the career's game path (a free ride's) the game takes out only those the
 * career has collected, so every other one sat in the world (round FR, fork issue #13); every other path takes them all
 * out. A multi-rider free ride has none (D8): each becomes a dead node at its listing, on every machine at one tick.
 * Round K2: an online career's world segment keeps the game's own rule for every collectible (those its record has
 * collected stay out, S5): each one is recorded for its location's pool (pc/ctm/world.cpp), and a commit's sections
 * run their scripts from their location's pool so far, so each one's bit is its place in the offline pool.
 * @param inst  the collectible's instance resource id
 * @return 1 (out of the world) in a free ride that is no career's, else 0
 */
extern "C" int PcHook_freeroam_collect_inst(unsigned int inst)
{
    PcCtmDiag(0, inst, 0);      // round K2: SSX3_CTM_POOL_LOG (a test's log, offline careers too)
    if (!WorldOn())
        return 0;
    if (PcCtmWorldOn()) {
        PcCtmCollectInst(inst); // round K2: recorded for its location's pool; the game's own rule takes it out or not
        return 0;
    }
    sCollectOut++;
    return 1;
}

/**
 * Hook freeroam_hud (cOVStateHUD1P::onUpdate, its flags set, before the clock): a multi-rider free ride's HUD shows
 * neither collectibles nor money (D8) nor the two-rider points comparison (OF1's crash in slots 2-5: the row reads
 * Players[1 - rider]) nor the race's place (round FR, fork issue #14: onUpdate shows it for two riders or more, and a
 * free ride ranks nobody); it shows the rider's points top right, as single-player Free Ride's HUD does (fork issue
 * #15; the career's free-ride row has no points); with the host's timer, the session's clock.
 * @param flags  the HUD's widget flags
 * @param timer  the clock's kind (0 none, 1 the event's, 2 a mission's): 1 with a timer
 */
extern "C" void PcHook_freeroam_hud(int* flags, int* timer)
{
    PcNetMarathonHud(flags);                    // round MH: a Marathon run's progress bar
    if (PcNetFreeRideOn() && flags && PcCtmCoop()) {
        *flags &= ~(kHudOpponent | kHudPlace);  // round K9: a co-op career world: no comparison, no place
        return;
    }
    if (!PcNetFreeRideOn() || !flags || !timer || PcCtmWorldOn())
        return;                                 // (round K2: a career's world shows the career's own HUD)
    *flags &= ~(kHudCollectibles | kHudMoney | kHudOpponent | kHudPlace);
    *flags |= kHudPoints;
    if (sCfg.fr.session > 0)
        *timer = 1;                     // (onUpdate then sets kHudClock)
}

/**
 * Hook freeroam_hud_clock (cOVStateHUD1P::onUpdate, the clock's ticks just taken): the session's time left, counted
 * down (the game's last-ten-seconds warning included).
 * @param ticks  the clock's ticks, replaced
 * @param warn   a countdown (1), set
 */
extern "C" void PcHook_freeroam_hud_clock(int* ticks, int* warn)
{
    PcNetMarathonHudClock(ticks, warn);         // round MH: a Marathon Race's stopwatch
    if (!PcNetFreeRideOn() || !sSim.on || sCfg.fr.session <= 0 || !ticks || !warn || !SSXApp || !SSXApp->Game
        || !SSXApp->Game->AI)
        return;
    const cGame* g = SSXApp->Game;
    const int left = sCfg.fr.session * kTicksPerSecond - (g->AI->AITick - sSim.startTick);
    *ticks = left > 0 ? left : 0;
    *warn = 1;
}
