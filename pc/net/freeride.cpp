// pc/net/freeride.cpp: Free Ride's world for 2-6 riders exploring the mountain (round OF1, 2026-12-07; notes/online/
// MODES_ONLINE.md section 8). Host build only; behind the descriptor's "freeride 1" (pc/net/race.cpp), off otherwise.
//
// SSX 3's free ride follows one rider: a world script's Section command, fired by any human, loads or activates a
// location (cSectionMan::load / activate), and both unload every section outside that location's list; a station's
// UserSelect or an event gate (SetGameMode) switches the whole game. With several riders the others fall through the
// world (MODES_ONLINE.md 3.1). Here:
//  - Per-rider locations (hook freeroam_section in SectionFunc): a rider's Load sets its next location, its Activate
//    its current one; the game's cSectionMan::load / activate are not called. UserSelect (the stations' menus) and
//    SetGameMode (the event gates, hook freeroam_game_mode) are ignored; SkySwap stays the game's.
//  - The world is the union of every rider's current and next locations (each location's list in
//    cSectionMan_mLocationMap, its sky and transport sections). A change is decided at the tick it appears (D) and
//    committed after tick D + kCommitDelay, before the next one, on every machine (cGame::update's entry, race_hold;
//    an online client waits there until tick D + kCommitDelay is confirmed). The commit uses the game's own section
//    requests: activateSection for the new sections (the game stops the simulation until they are loaded: the
//    stream pause). Sections are only added (MODES_ONLINE.md 8.2: an unload under the stream pause never settled),
//    within the section pool's estimate. Section data streams in outside the simulation, so no rollback may cross a
//    commit: the rollback ends its ring at the commit and takes no point until the sections have settled
//    (PcNetFreeRideSettling).
//  - The state that decides (the riders' locations, the committed set) is simulation state: one page, sSim, in the
//    rollback set (PcNetFreeRideRollRange), so a re-simulated tick decides as its first run did.
//  - The section pool (cWorldMemoryMan_m_BlockMemType's 128 KB blocks) is raised for the union (memory
//    pc-raise-hardware-limits): kPoolBlocks, SSX3_FREEROAM_BLOCKS to measure.
//  - Spawns (hook freeroam_spawn in cRider::initPath): every rider starts at the host's start point (the descriptor's
//    "start": an entry of the path system's start points, -1 the game's), in a row across its direction.
//  - No collectibles or money (hooks freeroam_cash, freeroam_collectible). The HUD shows the points and the clock
//    (pc/tracks/freeride.cpp's freeride_hud, as the standalone free ride).
//  - Finish zones (hook freeroam_finish in cRider::flagEventPathEvent): never the game's finish here; with "finish 1"
//    a rider's first finish line is recorded, and once every rider has one the session ends. "finish 0" ignores them.
//  - The session ends for everyone at one tick: the timer ("session" seconds), every rider finished, or the host's end
//    ("end": a race tick, the test stand-in for the hub's command). The end leaves the race (PcRaceLeave).
#include <stdio.h>
#include <string.h>

#define SKIP_ASM 1
#define HOST 1
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Weverything"
#include "ai/ai.h"
#include "ai/rider.h"
#include "ai/ridermetrix.h"
#include "main/game.h"
#include "main/sectionman.h"
#include "replay/replay.h"
#include "main/ssxapp.h"
#include "path/pathsys.h"
#include "world/world.h"
#include "world/worldcache.h"
#pragma clang diagnostic pop

#include "../../host/plat/arena.h"
#include "../../host/plat/udp.h"

#include "../../host/plat/hostlog.h"
#include "format.h"
#include "freeride.h"
#include "pc_hook.h"
#include "race.h"
#include "rollback.h"

extern "C" char* getenv(const char* name);  // not <stdlib.h>: its ulong clashes with common.h's
extern "C" int atoi(const char* s);
extern "C" void* cPathSys_getStartpoint(void* paths, int type, int id);
extern "C" void PcNetClientQuit(const char* why);   // pc/net/netgame.cpp (a no-op off a client)
extern "C" int cPauseState_Flags;               // the watchdog's view of what stops a tick
extern "C" int cPauseState_Stack[];
extern "C" int cPauseState_StackIdx;
extern "C" int cPauseState_FlagsTable[];
extern "C" int cOVStateManager_mStatus;
extern "C" int cReplay_isPauseAI(void* replay);
extern "C" int cPlaybackMan_isPauseAI(void* playback);
extern char gPaths[];

namespace {

enum {
    kRiders = 6,
    kSections = 50,             // cSectionMan_mSectionMap's rows
    kLocations = 22,            // eBELocationID 0 .. 21 (22 is the debug / imported location)
    kSkyFirst = 43,             // the sections the game never unloads: 43 and the skies 44-48 (cSectionMan::load)
    kSkyLast = 48,
    kNoSection = 49,            // a location's "no sky" (0x31)
    kCommitDelay = 32,          // ticks from a decision to its commit (the results gate's delay: past the prediction
                                // cap)
    kTicksPerSecond = 60,       // cAI ticks
    kPoolBlocks = 120,          // 128 KB blocks while a free ride is loaded (15 MB; the PS2's 53, the host's 96): what
                                // fits below 64 MB beside the rollback's 16 MB presentation pool (section 8.3)
    kBlockMargin = 2,           // the estimate's blocks per section on top of its global page's size (packing)
    kSpacing = 250,             // the spawn row's spacing (world units)
    kCmdLoad = 0,               // SectionFunc's commands (src/seg/seg_1FBE38.cpp eSectionCmd)
    kCmdActivate = 2,
    kCmdUserSelectDJ = 3,
    kCmdUserSelect = 4,
    kPlaceMax = 32              // SSX3_FREEROAM_PLACE entries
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
    char pad[4096 - 2 * 4 - 2 * kRiders * 4 - 2 * 8 - 4 - kRiders * 4 - 2 * 4];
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
    unsigned int settleFrames;      // frames since
    int place[kPlaceMax][3];    // SSX3_FREEROAM_PLACE: race tick, rider, location (a test: the location set, not
    int places;                 // the rider moved)
    int lastTick;               // the watchdog: the last AI tick seen at a frame, and frames since it changed
    unsigned int stillFrames;
};
Config sCfg;
int sSavedBlocks = -1;          // the 128 KB pool's count before a free ride raised it; -1: not raised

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

/**
 * The union of every rider's locations, within the section pool: the riders' current locations first, by slot, then
 * their next ones; a location that would take the estimate past the pool is left out (its rider rides on the
 * resident world; the game's own out-of-bounds reset catches a fall). Deterministic: simulation state and the data.
 */
Mask Wanted(cGame* game, int* capped)
{
    const cWorldCache* wc = game->World ? game->World->m_pWorldCache : 0;
    const int budget = wc && wc->m_pWorldMemMan ? (int)wc->m_pWorldMemMan->m_BlockAllocator[2].m_uiTotalBlocks : 0;
    Mask m = sSim.committed;            // no unloads (8.4): what is resident stays, the riders' new locations are added
    *capped = -1;
    for (int pass = 0; pass < 2; pass++)
        for (int r = 0; r < kRiders; r++) {
            const int loc = pass ? sSim.next[r] : sSim.cur[r];
            const Mask with = m | LocationMask(loc);
            if (with == m)
                continue;
            if (budget && MaskBlocks(game, with) > budget) {
                if (*capped < 0)
                    *capped = loc;
                continue;
            }
            m = with;
        }
    return m;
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

/** The session's first tick: every rider at the start location, the committed set what the game loaded for it. */
void SetUp(cGame* game)
{
    if (sSim.on)
        return;
    memset(&sSim, 0, sizeof sSim);
    sSim.on = 1;
    sSim.startTick = game->AI->AITick;
    sSim.pendingTick = -1;
    const int start = game->SectionMan->mBELocationID;
    for (int r = 0; r < kRiders; r++) {
        sSim.cur[r] = r < sCfg.humans ? start : -1;
        sSim.next[r] = -1;
        sSim.finished[r] = -1;
    }
    sSim.committed = LocationMask(start);
    if (!Quiet()) {                     // each location's estimate (the notes' table; the cap's data)
        char line[400];
        int n = 0;
        for (int l = 0; l < kLocations; l++)
            n += snprintf(line + n, sizeof line - (size_t)n, "%s%d:%d", l ? " " : "", l,
                          MaskBlocks(game, LocationMask(l)));
        HostLog("freeroam", "location estimates (128 KB blocks): %s", line);
    }
    if (!Quiet()) {
        char m[160];
        HostLog("freeroam", "session: %d riders at location %d from AI tick %d; sections %s; timer %d s, finish zones "
                "%s, host end %s", sCfg.humans, start, sSim.startTick, MaskText(sSim.committed, m, sizeof m),
                sCfg.fr.session, sCfg.fr.finish ? "on" : "off", sCfg.fr.end ? "scripted" : "none");
    }
}

/** The commit of the decided set: the game's own section requests, then the rollback's fence. */
void Commit(cGame* game, int tick)
{
    const Mask add = sSim.pending & ~sSim.committed;
    const Mask drop = sSim.committed & ~sSim.pending;
    cSectionMan* sm = game->SectionMan;
    // No unloads (MODES_ONLINE.md 8.4: an unload under the stream pause never settles), so drop is empty: Wanted
    // starts from the committed set.
    for (int i = 0; i < kSections; i++)
        if (add >> i & 1)
            sm->activateSection(i);
    if (!Quiet() && sSim.commits != sCfg.lastLogged) {
        char a[160], d[160], w[160];
        HostLog("freeroam", "AI tick %d: commit %d (decided at %d): + %s, - %s; resident %s", tick, sSim.commits + 1,
                sSim.pendingTick, MaskText(add, a, sizeof a), MaskText(drop, d,
                sizeof d), MaskText(sSim.pending, w, sizeof w));
        sCfg.lastLogged = sSim.commits;
    }
    sSim.committed = sSim.pending;
    sSim.pendingTick = -1;
    sSim.commits++;
    PcRollbackFence("free ride: a section commit");
    if (!Quiet()) {
        sCfg.settling = 1;
        sCfg.settleNs = PlatNetNowNs();
        sCfg.settleFrames = 0;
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
    HostLog("freeroam", "commit %d settled after %u frames, %.1f ms: 128 KB blocks used %u of %u (estimate %d); "
            "resident %s; arena high-water %.1f MB", sSim.commits, sCfg.settleFrames,
            (PlatNetNowNs() - sCfg.settleNs) / 1e6,
            mem ? mem->m_BlockAllocator[2].m_uiTotalBlocks - mem->m_BlockAllocator[2].m_uiNumFreeBlocks : 0,
            mem ? mem->m_BlockAllocator[2].m_uiTotalBlocks : 0, MaskBlocks(game, sSim.committed),
            MaskText(sSim.committed, m, sizeof m), PlatArenaHighWater() / 1048576.0);
}

/** SSX3_FREEROAM_PLACE ("tick:rider:location,..."): a test's location changes at race ticks (riders not moved). */
void Place(int raceTick)
{
    for (int i = 0; i < sCfg.places; i++) {
        const int r = sCfg.place[i][1];
        if (sCfg.place[i][0] != raceTick || r < 0 || r >= kRiders)
            continue;
        sSim.cur[r] = sCfg.place[i][2];
        sSim.next[r] = -1;
        if (!Quiet())
            HostLog("freeroam", "race tick %d: SSX3_FREEROAM_PLACE puts rider %d's location at %d (a test)", raceTick,
                    r, sCfg.place[i][2]);
    }
}

/** The session's end for everyone (one tick on every machine): back to the menus (the hub's lobby, later). */
void End(cGame* game, const char* why)
{
    sSim.ended = 1;
    if (Quiet())
        return;
    char pts[96];
    int n = 0;
    pts[0] = 0;
    for (int r = 0; r < sCfg.humans && r < kRiders; r++) {
        cRider* rider = game->AI->Riders[r];
        n += snprintf(pts + n, sizeof pts - (size_t)n, "%s%d", r ? " / " : "",
                      rider && rider->mMetrix ? (int)rider->mMetrix->Totals.TotalPoints : 0);
    }
    HostLog("freeroam", "AI tick %d: the session ends (%s); points %s; %d commits", game->AI->AITick, why, pts,
            sSim.commits);
    PcNetClientQuit(why);   // a client: the goodbye first, as the pause menu's Quit (else its UI still thinks it races)
    PcRaceLeave(why);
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
                     "freeride %d\nstart %d\nsession %d\nfinish %d\nend %d\n", fr->on, fr->start, fr->session,
                     fr->finish, fr->end);
    return m > 0 ? n + m : n;
}

extern "C" void PcNetFreeRideLoad(const PcFreeRideDesc* fr, int location, int humans)
{
    memset(&sSim, 0, sizeof sSim);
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
    FrBlockMemType& pool = cWorldMemoryMan_m_BlockMemType_fr[2];
    if (!fr->on) {                      // a race: the pool as it was (untouched unless a free ride raised it)
        if (sSavedBlocks >= 0)
            pool.count = sSavedBlocks;
        sSavedBlocks = -1;
        return;
    }
    if (sSavedBlocks < 0)
        sSavedBlocks = pool.count;
    const char* e = getenv("SSX3_FREEROAM_BLOCKS");
    pool.count = e && *e ? atoi(e) : kPoolBlocks;
    HostLog("freeroam", "free ride for %d riders at location %d, start point %d: the section pool %d x %d KB",
                humans, location, fr->start, pool.count, pool.blockSize / 1024);
}

extern "C" int PcNetFreeRideOn(void)
{
    return sCfg.fr.on && PcRaceActive();
}

extern "C" void PcNetFreeRideRollRange(unsigned int* lo, unsigned int* hi)
{
    *lo = (unsigned int)(size_t)&sSim;
    *hi = *lo + sizeof sSim;
}

extern "C" int PcNetFreeRideSettling(void)
{
    if (!PcNetFreeRideOn() || !sSim.on)
        return 0;
    for (int i = 0; i < kSections; i++) {
        const int st = cSectionMan_mSectionMap_fr[i].State;
        if (st != kSectionMap_Empty && st != kSectionMap_Loaded && st != kSectionMap_Active)
            return 1;
    }
    // The section map can call a section active before the world view has its data (its global page): the world
    // view's own state for every committed section the map holds, and the game's stream pause, decide (a ring
    // restarted on the map's word alone restored the world cache mid-load: the sync test held, but its run left the
    // plain run's at AI 660).
    const cGame* game = SSXApp ? SSXApp->Game : 0;
    const cWorldCache* wc = game && game->World ? game->World->m_pWorldCache : 0;
    if (!game || !wc || game->IsStreamPaused || !game->SectionMan->m_bStreamReady)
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
    return 0;
}

extern "C" int PcNetFreeRideHold(struct cGame* game)
{
    if (!PcNetFreeRideOn() || !game || !game->AI || !sSim.on || sSim.ended || sSim.pendingTick < 0)
        return 0;
    const int next = game->AI->AITick + 1;          // the tick this frame would simulate
    const int last = next - 1;                      // the commit goes between ticks D + kCommitDelay and the next
    if (Quiet() || last - sSim.pendingTick < kCommitDelay)
        return 0;
    // An online client should make it only once tick D + kCommitDelay is confirmed, holding its clock until then; but
    // a held client neither receives nor sends (the net client runs at its ticks' ends: a loopback deadlocked, the
    // server's bot took both riders). Until the net layer polls during held frames (MODES_ONLINE.md 8.4), every
    // machine commits at once; a correction that reaches a tick before the commit is the ring's backstop (a rollback
    // past the ring: the desync's recovery).
    Commit(game, last);
    return 0;
}

extern "C" void PcNetFreeRideFrame(struct cGame* game)
{
    if (!PcNetFreeRideOn() || !game || !game->AI || !game->SectionMan || !sSim.on || sSim.ended)
        return;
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
    if (!PcNetFreeRideOn() || !game || !game->AI || !game->SectionMan || sSim.ended)
        return;
    SetUp(game);
    MeasureSettled(game);
    const int t = game->AI->AITick;
    if (sCfg.places)
        Place(t - sSim.startTick);
    int capped;
    const Mask want = Wanted(game, &capped);
    if (sSim.pendingTick < 0 && want != sSim.committed) {
        sSim.pending = want;
        sSim.pendingTick = t;
        if (capped >= 0 && !Quiet())
            HostLog("freeroam", "AI tick %d: location %d left out: the section pool is full (estimate %d of %d "
                    "blocks)", t, capped, MaskBlocks(game, want), (int)game->World->m_pWorldCache->m_pWorldMemMan
                    ->m_BlockAllocator[2].m_uiTotalBlocks);
    }
    // The commit itself runs at cGame::update's entry after tick D + kCommitDelay (PcNetFreeRideHold), once that
    // tick is final everywhere: an online client's own input for it is only sent when it runs.
    const int raceTicks = t - sSim.startTick;
    if (sCfg.fr.session > 0 && raceTicks >= sCfg.fr.session * kTicksPerSecond) {
        End(game, "free ride: the timer");
        return;
    }
    if (sCfg.fr.end > 0 && raceTicks >= sCfg.fr.end) {
        End(game, "free ride: the host's end");
        return;
    }
    if (sCfg.fr.finish) {
        int all = sCfg.humans > 0;
        for (int r = 0; r < sCfg.humans && r < kRiders; r++)
            all &= sSim.finished[r] >= 0;
        if (all)
            End(game, "free ride: every rider finished");
    }
}

/**
 * Hook freeroam_section (SectionFunc, the world scripts' Section command, once the script's rider is known to be a
 * human): the command becomes that rider's location (Load: its next, Activate: its current); UserSelect is ignored.
 * @param being     the script's rider (cWScriptMan::Being)
 * @param cmd       the command (eSectionCmd)
 * @param location  the command's location (eBELocationID)
 * @return 1 when handled here (the game does nothing more), 0 for the game's own handling
 */
extern "C" int PcHook_freeroam_section(int being, int cmd, int location)
{
    if (!PcNetFreeRideOn() || being < 0 || being >= kRiders)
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
        }
        if (!Quiet() && was != location)
            HostLog("freeroam", "AI tick %d: rider %d %s location %d", SSXApp->Game->AI->AITick, being,
                    cmd == kCmdLoad ? "approaches" : "enters", location);
        return 1;
    }
    if (cmd == kCmdUserSelect || cmd == kCmdUserSelectDJ) {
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
    if (!PcNetFreeRideOn())
        return 0;
    if (!Quiet())
        HostLog("freeroam", "an event gate (mode %d) ignored", mode);
    return 1;
}

/**
 * Hook freeroam_cash (cRiderMetrix::evAddCash): no money in the free ride (D8).
 * @return 1 (no cash, no popup) in the free ride, else 0
 */
extern "C" int PcHook_freeroam_cash(int kind, int amount)
{
    (void)kind;
    (void)amount;
    return PcNetFreeRideOn();
}

/**
 * Hook freeroam_collectible (cRider::flagEventAddCollectible): no collectibles in the free ride (D8).
 * @return 1 (nothing credited or awarded) in the free ride, else 0
 */
extern "C" int PcHook_freeroam_collectible(struct cRider* rider)
{
    (void)rider;
    return PcNetFreeRideOn();
}

/**
 * Hook freeroam_spawn (cRider::initPath, the rider's start point): every rider starts at the host's start point, in a
 * row across its direction (rider 0 in the middle, then right, left, ...). The path system's start points are listed
 * once (the candidates the host can pick, by index).
 * @param rider  the rider being placed
 * @param start  the start point initPath uses, replaced
 */
extern "C" void PcHook_freeroam_spawn(struct cRider* rider, struct tPathStartpoint** start)
{
    if (PcNetFormatJamSpawn(rider, start))         // round OM1b: a Jam's riders across the gate's two spots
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
    tPathStartpoint* base = sCfg.fr.start >= 0 && sCfg.fr.start < count
                                ? &points[sCfg.fr.start]
                                : (tPathStartpoint*)cPathSys_getStartpoint(gPaths, 1, 0);
    const cRider* const r = rider;
    const int idx = r->mAIIndex;
    if (!base || idx < 0 || idx >= kRiders)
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
 * Hook freeroam_finish (cRider::flagEventPathEvent, before its finish test): never the game's finish in the free ride;
 * with finish zones on, a rider's first finish line is recorded (the session ends once every rider has one).
 * @param rider   the rider at the path event
 * @param type    the event (ePathEventType; PE_FinishLine 1)
 * @param finish  the game's "trigger the finish line", cleared in the free ride
 */
extern "C" void PcHook_freeroam_finish(struct cRider* rider, int type, int* finish)
{
    if (!PcNetFreeRideOn() || !finish)
        return;
    *finish = 0;
    const cRider* const r = rider;
    if (!sCfg.fr.finish || type != PE_FinishLine || !r || r->mAIIndex < 0 || r->mAIIndex >= kRiders
        || sSim.finished[r->mAIIndex] >= 0 || !SSXApp || !SSXApp->Game || !SSXApp->Game->AI)
        return;
    sSim.finished[r->mAIIndex] = SSXApp->Game->AI->AITick;
    if (!Quiet())
        HostLog("freeroam", "AI tick %d: rider %d crosses a finish line (%d points)", SSXApp->Game->AI->AITick,
                r->mAIIndex, r->mMetrix ? (int)r->mMetrix->Totals.TotalPoints : 0);
}

/**
 * Hook freeroam_mission (cWScriptMan::doMissionCmd; requestMessageCenter with @p cmd -1): no missions and no message
 * center in the free ride (D9: their offers and menus push a pause state that stops every rider); every question
 * answers 0.
 * @return 1 (handled, the answer 0) in the free ride, else 0
 */
extern "C" int PcHook_freeroam_mission(int cmd)
{
    (void)cmd;
    return PcNetFreeRideOn();
}

/**
 * Hook freeroam_paths (cAI::swaploadInjectedPathFile): the path system is one per game, and a location's path file
 * re-attaches every rider to that location's paths. The free ride keeps the one its start loaded (before its first
 * tick); per-rider path systems are the next step (MODES_ONLINE.md 8.5).
 * @param section  the back-end section the file came with
 * @return 1 (refused: the file is freed) once the session runs, else 0
 */
extern "C" int PcHook_freeroam_paths(int section)
{
    if (!PcNetFreeRideOn() || !sSim.on)
        return 0;
    static int last = -1;               // (a section's files come in threes: UIDs 0, 1 and 2)
    if (!Quiet() && section != last)
        HostLog("freeroam", "section %d's path files refused (the start's paths stay)", section);
    last = section;
    return 1;
}
