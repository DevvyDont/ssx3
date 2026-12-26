// pc/net/podium.cpp: the career's podium after an online event (round PO, 2026-12-14; fork issue #76;
// docs/online/MODES_ONLINE.md section 25). Host build only; nothing changes outside a descriptor race (PcRaceActive).
//
// What the game has (the decomp; the disc's script filter tables, scfilter<location>.dat):
//  - The finish line's flow (cGFFinishlineState::update, sub-state 0, once every human has stopped) queues the
//    end-of-event sequence in NIS list 0 (cSSXScriptEngine::AppendEndEventSequence) and, when the list is not empty,
//    goes to the podium (kGFSM_Podium) instead of the results (PostEvent); the finish line's loseFocus plays the list
//    (no skip: DisallowNISListSkip), the podium state waits for it to end, then PostEvent shows the results.
//  - AppendEndEventSequence queues the podium on the career's path (0) only, after the last heat, with one view, when
//    a human is in the first three: the champion's script (category 9, win_ps_<character>a/b/c, the winner's line;
//    10, win_ps_cheat, for a cheat character) when the human won, else placeshow_2nd / placeshow_3rd (7 / 8), cast
//    with the riders in places 1-3 (cGameModeMan::iCharRank). Online (path 2) nothing was queued.
//  - Every race course (0-4) and every trick course (5-13) has the five podium categories; the backcountry (14-16)
//    has none (a Marathon run's too: its scripts are its start's); an imported track (22) has no scripts of the
//    disc's.
//
// Here (hook net_podium, at AppendEndEventSequence's top): in a descriptor race the podium is the champion's, whoever
// won (an AI rider too: its own character's line), cast with the first three of the race's standings (PcRaceStandings
// Now: the game's tables with a format's result and a match's totals, as the race's end logs them and the server
// reports them to the hub), a rider who did not finish in its place as the career's rule has it (round MPD; PO left
// them out), none when nobody finished; nothing where the course has no podium or the event is a free ride. It runs
// in the simulation's flow on every machine, the server included, from simulation state only: the
// same script, the same cast and the same variant (its draw on the race's own cast stream) everywhere. No ring runs
// there (round PQ, ROLLBACK.md section 17): the ring's last frame is the one that enters the finish line, whose update
// runs from the next frame on, so no restore re-runs the queue or the champion's script file's load (data/scripts/
// 000000NN.big, through the file layer, which a restore leaves live); and nothing is hashed that the queue changes.
// The podium itself plays after the race (PcRaceFinished: each client's session has ended there; the server exits):
// it is each client's presentation, from the same start and of the same length, so the clients leave it together.
// The game's own skip ("Press X to skip": cSSXScriptEngine::Update, any human's skip input) works there as in the
// career, on that machine only (the session has ended: nothing is sent); that player goes on to the results and the
// lobby, and waits there for the others. A cap (kCapMs) ends it should a script never stop. A client whose session
// ended with a desync it did not recover (round N5's watching on) skips it: its standings may not be the server's.
// SSX3_NET_PODIUM=0 (tests): the game's own rule (no podium online), as before this round.
// SSX3_PODIUM_ANCHOR=0 (tests, round MP): a Marathon run's podium on the game's anchor section (the run's start's).
//
// Round MPD (MODES_ONLINE.md section 25.8): the podium's end reset its cast for a new run (cRider::OnEndObjectUse ->
// initAlways: unfinished, at its start gate, a Marathon run's riders riding from the run's start again). Once the
// podium has begun there is no such reset (hook net_podium_reset): the riders keep the race's results and stay where
// the podium left them (0.8.2's All Peak Showoff: the winner timed out after the podium, "Draw").
//
// Round MP (fork issue #76's rest; MODES_ONLINE.md section 25.6): a Marathon run's podium. Every run ends on a course
// with a podium (the game's finish rule: BRA2 or a trick course), but the track start loads the scripts of the back
// end's location, which stays the run's start (the backcountry: no podium categories, no script bank). So the run's
// track start (hook net_podium_load, at cSSXScriptEngine::AsyncLoadTrack's end) also loads its finish course's (the
// run's: BRA2 for the Races and All Peak Jam, ASS1 for Peak 1 Jam, DSS2 for Peak 2 Jam): the script filter table,
// kept aside (the backcountry's stays the engine's: the opening's helicopter scripts are its), and the script bank
// into bank 1 (the backcountry's has none), with the game's own synchronous loaders, before the race's barrier, on
// every machine alike. Not at the finish: the rollback set holds the engine and its heap while the file layer stays
// live across a restore, so a load inside the ring could be taken back under a request still writing; here there is
// no ring yet, and nothing has to fit the results gate. The queue then takes the champion's script from that table
// (the engine's table swapped in for the one call, the script chosen at once by the game's own draw) and "the current
// location's" anchors (the stage: hook net_podium_anchor) are the winner's finish course's (its rider's location, as
// the finish rule read it; else the run's). Every course's podium categories (6-10) hold the same scripts and filters
// (the disc's tables differ only in a padding halfword), and the podium scripts carry their own animation and sound
// (data/scripts/000000NN.big, loaded on demand as on any course), so a rider who finishes on another course than the
// run's gets the same podium, on its own course's stage.
#include <stdio.h>
#include <string.h>

#define SKIP_ASM 1
#define HOST 1
#include "ai/ai.h"
#include "ai/rider.h"
#include "ai/riderhandler.h"
#include "be/beintnewrace.h"
#include "main/game.h"
#include "main/gamemode.h"
#include "main/gamestate.h"
#include "main/ssxapp.h"
#include "scripter/nislist.h"
#include "scripter/ssxscriptengine.h"
#include "pc_hook.h"

#include "../../host/plat/hostlog.h"
#include "../ctm/coophud.h"
#include "../ctm/event.h"
#include "marathon.h"
#include "match.h"
#include "podium.h"
#include "race.h"
#include "rollback.h"

extern "C" char* getenv(const char* name);  // not <stdlib.h>: its ulong clashes with common.h's (as race.cpp)
extern "C" unsigned long long HostMonotonicNs(void);     // host/plat/eekernel.c
extern "C" int PcNetEndUnchecked(void);                  // pc/net/netgame.cpp
extern "C" void PlatInputTestPress(int player, unsigned int buttons, int frames);    // host/plat/input.c
extern "C" int atoi(const char* s);
extern "C" signed char cBELibrary_getCheatCharacterID(int index) __asm__("getCheatCharacterID__10cBELibraryi");
signed char cBELibrary_getCharacterID(int index);       // be/belibrary: a race rider's character
extern "C" int BXFILE_size(const char* name);            // bx: a file's size (0: none)
extern "C" int FILE_loadatz(const char* name, void* address, int maxSize);  // ealib: a synchronous load; its bytes
extern tBELocationDB cBELibrary_locationDB[];           // be/belibrary: the locations (fileName "BRA2" ...)
extern int cSSXScriptEngine_locationSectionTable[];     // scripter: each location's anchor section

namespace {

enum {
    kLastPodiumCourse = 13,         ///< EHP3: the race courses 0-4 and the trick courses 5-13 have the podium's scripts
    kCapMs = 40000,                 ///< the longest podium (the scripts run about 11 s): then it is ended
    kCrossButton = 0x4000,          ///< the DualShock's Cross (PlatInputTestPress's button word)
    kTestPressFrames = 4,           ///< a test press's pad samples (as pc/net/race.cpp's)
    kFilterBytes = 16384,           ///< the finish course's filter table at most (the disc's largest: 5,316 bytes)
    kChampionCheatCategory = keSSXScriptCategory_wcraceendpodiumchampioncheat   ///< the last podium category
};

/** Round MP: a Marathon run's finish course's scripts (hook net_podium_load). */
struct {
    int race;                       ///< PcRaceNumber of the run whose track start loaded them (0: none)
    int course;                     ///< the course (location id)
    int filterBytes;                ///< the filter table's size (0: not loaded)
    int bankBytes;                  ///< script bank 1's file size (0: not loaded)
    tSSXHiveScriptFilterTableHeader* table;    ///< the filter table (in words[], its offsets made pointers)
    int words[kFilterBytes / 4];    ///< its bytes (read only once loaded)
} sRun;

struct {
    int race;                       ///< PcRaceNumber of the race whose podium was queued (0: none)
    int cast[3];                    ///< its riders, places 1-3 (-1: none)
    int category;                   ///< its script category (9 or 10)
    int playing;                    ///< 1 from the podium state's first frame (the start logged)
    int ended;                      ///< 1 once it has ended (or been skipped, or capped)
    unsigned long long startNs;     ///< the podium state's first frame (wall clock)
    int frames;                     ///< the podium's frames so far
    int pressed;                    ///< SSX3_PODIUM_PRESS's press made
    int anchorCourse;               ///< round MP: a Marathon run's podium: the course of its stage (-1: the race's)
} sPod;

/** Round PQ: the finish line's queue calls in this race (outside the rollback set, as all of pc/'s data). */
struct {
    int race;                       ///< PcRaceNumber of the race (0: none)
    int aiTick;                     ///< the AI tick of the first call
    int calls;                      ///< the calls (a re-simulated one: a restore went back past the queue)
} sQueue;

/** SSX3_NET_PODIUM (default 1): 0 leaves the game's own rule (tests). */
bool On()
{
    static int on = -1;
    if (on < 0) {
        const char* e = getenv("SSX3_NET_PODIUM");
        on = !(e && *e == '0');
    }
    return on != 0;
}

/** Whether descriptor @p d's event has a podium: SSX 3's race and trick courses (not yet a Marathon run). */
bool HasPodium(const PcRaceDesc& d, const char** why)
{
    if (d.fr.on || d.gameMode == kGAMEMODE_FREERIDE) {
        *why = "a free ride";
        return false;
    }
    if (PcNetMarathonKind(&d)) {
        // round MP: the run's finish course's scripts, loaded at its track start (net_podium_load)
        if (sRun.race != PcRaceNumber() || !sRun.table) {
            *why = "a Marathon run whose finish course's scripts did not load";
            return false;
        }
        *why = "a Marathon run's podium";
        return true;
    }
    if (d.location < 0 || d.location > kLastPodiumCourse) {
        *why = d.location == 22 ? "an imported track (its podium: later)" : "the backcountry has no podium";
        return false;
    }
    *why = "the course's podium";
    return true;
}

/**
 * SSX3_PODIUM_PRESS=S (a test): presses Cross on this machine's pad S seconds into the podium, once (the player's
 * skip; as round CF's SSX3_RESULTS_PRESS in the results).
 */
void TestPress()
{
    static int sAtMs = -2;
    if (sAtMs == -2) {
        const char* e = getenv("SSX3_PODIUM_PRESS");
        sAtMs = e && *e >= '0' && *e <= '9' ? atoi(e) * 1000 : -1;
    }
    if (sAtMs < 0 || sPod.pressed || HostMonotonicNs() - sPod.startNs < (unsigned long long)sAtMs * 1000000ull)
        return;
    sPod.pressed = 1;
    HostLog("podium", "race %d: SSX3_PODIUM_PRESS: Cross at frame %d of the podium", sPod.race, sPod.frames);
    PlatInputTestPress(0, kCrossButton, kTestPressFrames);
}

/**
 * The first three of standings @p rows (by place, then the rider: a tie keeps the race's order). Round MPD: a rider
 * who did not finish stands in its place, as the career's rule casts places 1-3 whoever holds them
 * (AppendEndEventSequence reads cGameModeMan::iCharRank and leaves out only a place past the riders: a two-rider event
 * casts both); round PO left such riders out (a Showoff's winner stood alone). The places put every finisher before
 * every did-not-finish, so a first place that did not finish means nobody did: no podium, as before (no champion).
 * @return the riders cast (0: none)
 */
int Podium(const PcRaceResultRow* rows, int n, int cast[3])
{
    int used[kPcRaceSlots] = {};
    int k = 0;
    for (; k < 3; k++) {
        int best = -1;
        for (int i = 0; i < n; i++) {
            if (used[i])
                continue;
            if (best < 0 || rows[i].place < rows[best].place
                || (rows[i].place == rows[best].place && rows[i].rider < rows[best].rider))
                best = i;
        }
        if (best < 0 || (k == 0 && rows[best].dnf))
            break;
        used[best] = 1;
        cast[k] = rows[best].rider;
    }
    for (int j = k; j < 3; j++)
        cast[j] = -1;
    return k;
}

/** Whether location @p loc ends a Marathon run (cRider::flagEventPathEvent's rule: pc/net/marathon.cpp's). */
bool PodiumCourse(int loc)
{
    return loc == kLOCATION_BRA2 || (loc >= kLOCATION_ASS1 && loc <= kLOCATION_EHP3);
}

/**
 * The course where Marathon event @p event's run ends (MODES_ONLINE.md 18.1, 18.5): the Races (6-8) and All Peak Jam
 * (11: the time run's route, path files UID 1) at BRA2's line; Peak 1 Jam (9) at ASS1's, Peak 2 Jam (10) at DSS2's.
 */
int RunCourse(int event)
{
    return event == kGAMEEVENT_POINTS_PEAK1 ? kLOCATION_ASS1
           : event == kGAMEEVENT_POINTS_PEAK2 ? kLOCATION_DSS2 : kLOCATION_BRA2;
}

/**
 * Loads course @p course's script filter table into sRun (the game's synchronous loader) and turns its category
 * offsets into pointers, as cSSXScriptEngine::ProcessAsyncLoadTrackTableComplete does for the engine's own.
 * @return its size, or 0 (none, too big, or no podium categories)
 */
int LoadFilter(int course)
{
    char path[96];
    snprintf(path, sizeof path, "data/scripts/scdat.big|data/scripts/scfilter%s.dat",
             cBELibrary_locationDB[course].fileName);
    const int size = BXFILE_size(path);
    if (size <= (int)sizeof(tSSXHiveScriptFilterTableHeader) || size > kFilterBytes
        || FILE_loadatz(path, sRun.words, kFilterBytes) != size)
        return 0;
    tSSXHiveScriptFilterTableHeader* header = (tSSXHiveScriptFilterTableHeader*)sRun.words;
    tSSXHiveScriptFilterCategory* cats = &header->scriptFilterCategoryStart;
    const int n = header->numScriptCategories;
    if (n <= kChampionCheatCategory || 4 + 8 * n > size)
        return 0;
    for (int i = 0; i < n; i++) {
        if (cats[i].numScripts == 0)
            continue;
        const int at = cats[i].scriptFilterPtr.scriptFilterOffset;
        if (at < 4 + 8 * n || at + cats[i].numScripts * (int)sizeof(tSSXHiveScriptFilter) > size)
            return 0;
        cats[i].scriptFilterPtr.scriptFilterOffset = (int)(size_t)((char*)sRun.words + at);
    }
    sRun.table = header;
    return size;
}

} // namespace

/**
 * Hook net_podium_load (cSSXScriptEngine::AsyncLoadTrack, at its end: the track start's script load, every machine
 * alike, before the race's barrier). A Marathon run: its finish course's filter table (sRun, beside the backcountry's,
 * which stays the engine's) and script bank (bank 1, left empty by the backcountry: it has no scdat_<location>.big);
 * the load's size and time logged. Nothing in any other race.
 * @param engine the script engine
 */
extern "C" void PcHook_net_podium_load(struct cSSXScriptEngine* engine)
{
    PcRaceDesc d;
    if (!engine || !PcRaceActive() || !PcRaceGetDesc(&d) || !On() || !PcNetMarathonKind(&d))
        return;
    memset(&sRun, 0, sizeof sRun);
    sRun.course = RunCourse(d.gameEvent);
    const unsigned long long t0 = HostMonotonicNs();
    sRun.filterBytes = LoadFilter(sRun.course);
    tSSXScriptBankInfo* bank = &engine->mScriptDataBanks[1];
    char path[96], own[96];
    snprintf(path, sizeof path, "data/scripts/scdat.big|data/scripts/scdat_%s.big",
             cBELibrary_locationDB[sRun.course].fileName);
    snprintf(own, sizeof own, "data/scripts/scdat.big|data/scripts/scdat_%s.big",
             cBELibrary_locationDB[d.location].fileName);
    const int pending = bank->asyncHandle != 0;
    if (sRun.filterBytes && !bank->dataBankHandle && BXFILE_size(own) <= 0) {
        // the backcountry has no bank: AsyncLoadTrack's load of it (still pending: the file layer fails the open
        // later) is cancelled, as the game's PurgeScriptBank cancels one, and the finish course's takes bank 1
        engine->PurgeScriptBank(1);
        engine->SyncLoadScriptBank(1, path, 0, -1, 0, 0);          // the game's own (the boot's bank 0: scdat_main)
        if (engine->mScriptDataBanks[1].dataBankHandle)
            sRun.bankBytes = BXFILE_size(path);
    }
    const unsigned long long t1 = HostMonotonicNs();
    if (sRun.filterBytes)
        sRun.race = PcRaceNumber();
    HostLog("podium", "race %d: a Marathon run: its finish course %s's scripts: the filter table %d bytes, bank 1 %d "
            "bytes (%s), in %.2f ms", PcRaceNumber(), cBELibrary_locationDB[sRun.course].fileName, sRun.filterBytes,
            sRun.bankBytes,
            sRun.bankBytes ? (pending ? "the start course's pending load cancelled: it has none" : "bank 1 was empty")
                           : bank->dataBankHandle ? "bank 1 held already" : "not loaded",
            (t1 - t0) / 1e6);
}

/**
 * Hook net_podium_anchor (cSSXScriptEngine::FillOrientationFromObjectOrientationInfo: "the current location's" anchor
 * section, the back end's location's). While a Marathon run's podium is queued and until it ends, the stage's course
 * (sPod.anchorCourse): the back end's location is the run's start, whose section has no podium anchors.
 * SSX3_PODIUM_ANCHOR=0 (a test): the game's section (what the podium looks like without this hook).
 * @param section the anchor section the table gave; replaced
 */
extern "C" void PcHook_net_podium_anchor(int* section)
{
    static int sGame = -1;
    if (sGame < 0) {
        const char* e = getenv("SSX3_PODIUM_ANCHOR");
        sGame = e && *e == '0';
    }
    if (section && !sGame && sPod.race && sPod.race == PcRaceNumber() && !sPod.ended && sPod.anchorCourse >= 0)
        *section = cSSXScriptEngine_locationSectionTable[sPod.anchorCourse];
}

// 1 once this race's podium has begun (its first frame) and to the race's leave, whether it plays whole, is skipped or
// capped (round MPD).
static int PodiumBegun(void)
{
    return PcRaceActive() && sPod.race && sPod.race == PcRaceNumber() && sPod.playing;
}

/**
 * Hook net_podium_reset (cRider::OnEndObjectUse, before its cRider::initAlways). The end of a rider's part in a script
 * resets the rider for a new run: the podium's cast at its end. initAlways makes it unfinished (mFinishTime -1, the
 * did-not-finish and finish tick cleared, the metrix's points too) and puts it at its start gate (initPath), and a
 * Marathon run's (the game's time and points challenges) back at the run's start point, riding. A race or trick event
 * shows the race's replay behind the results, which hides it; a Marathon run has none (the results start no replay
 * for events 6-11: cOVStateManager_gotoOverlay), and there the reset showed: the riders at a start again, riding the
 * run behind the results (the user's "the event restarted"), and a rider past a clock that had ended the race (the
 * event's timer stops at the race's end) timed out at once (cRider::updateFinishTest): the handler's did-not-finish,
 * the format's result again (0.8.2's All Peak Showoff: the winner DNF, "Draw"); a rider who rode on re-finished with
 * new points. Once this race's podium has begun, on every machine that plays it: no reset. The rider keeps the race's
 * finish and result and stays where the podium left it, static (MS_Static, CS_Gate: the pose the game's reset gives a
 * race's riders). After the race only (the server never plays the podium); nothing outside a descriptor race.
 * @param rider the rider whose part in the script ends
 * @return 1 (no reset) once this race's podium has begun, else 0
 */
extern "C" int PcHook_net_podium_reset(struct cRider* rider)
{
    if (!rider || !PodiumBegun())
        return 0;
    cRider* r = rider;
    r->setMotionState(MS_Static);
    r->setControlState(CS_Gate);
    HostLog("podium", "race %d: rider %d's part in the script ends (game flow %d): no reset for a new run; it keeps "
            "its result and stays where the podium left it, static", sPod.race, r->mAIIndex,
            SSXApp && SSXApp->Game ? SSXApp->Game->mCurrentStateID : -1);
    return 1;
}

/**
 * Hook net_podium (cSSXScriptEngine::AppendEndEventSequence, at its top: the finish line's end-of-event sequence,
 * NIS list 0 just reset). Offline: the game's own rule. In a descriptor race: the champion's podium where the event
 * has one, cast with the first three of the race's standings; else nothing (the results follow at once, as before).
 * @param engine the script engine
 * @return 1 (handled) in a descriptor race, else 0
 */
extern "C" int PcHook_net_podium(struct cSSXScriptEngine* engine)
{
    PcRaceDesc d;
    if (!engine || !PcRaceActive() || !PcRaceGetDesc(&d) || !On())
        return 0;
    {
        // round PQ: the queue's frame, logged (the finish line's update: never a ring frame, never re-simulated)
        const cGame* game = SSXApp ? SSXApp->Game : 0;
        const int ai = game && game->AI ? game->AI->AITick : -1;
        if (sQueue.race != PcRaceNumber()) {
            sQueue.race = PcRaceNumber();
            sQueue.aiTick = ai;
            sQueue.calls = 0;
        }
        sQueue.calls++;
        HostLog("podium", "race %d: the queue (call %d) at AI tick %d, race tick %d (game flow %d): the ring %s%s",
                PcRaceNumber(), sQueue.calls, ai, PcRaceTick(), game ? game->mCurrentStateID : -1,
                PcRollbackRingTicks() > 0 ? "runs" : "is off",
                PcRollbackResimulating() ? ", a re-simulated frame" : "");
    }
    const char* why = "";
    if (!HasPodium(d, &why)) {
        HostLog("podium", "race %d: no podium (%s)", PcRaceNumber(), why);
        return 1;
    }
    if (PcNetMatchHeat() < PcNetMatchHeats()) {
        HostLog("podium", "race %d: no podium after heat %d of %d (the last heat's only)", PcRaceNumber(),
                PcNetMatchHeat(), PcNetMatchHeats());
        return 1;
    }
    if (d.ctm.on && !PcCtmEventGaveMedal()) {   // round K16: as the career's own rule (a player among the first three)
        HostLog("podium", "race %d: no podium (a career's event without a medal)", PcRaceNumber());
        return 1;
    }
    PcCtmRunPlaces();                           // (round K16: a career's peak run sets no places of its own)
    PcRaceResultRow rows[kPcRaceSlots];
    int n = PcRaceStandingsNow(rows, kPcRaceSlots);
    int cast[3];
    if (!Podium(rows, n, cast)) {
        HostLog("podium", "race %d: no podium (nobody finished)", PcRaceNumber());
        return 1;
    }
    // the career's choice for its champion (AppendEndEventSequence): the cheat characters' own script
    eSSXScriptCategory category = keSSXScriptCategory_wcraceendpodiumchampion;
    const int cheat = cBELibrary_getCheatCharacterID(cast[0]);
    if ((unsigned)(cheat - 10) < 11 || cheat == 0x1C)
        category = keSSXScriptCategory_wcraceendpodiumchampioncheat;
    int anchor = -1;
    if (PcNetMarathonKind(&d)) {
        // round MP: the run's finish course's table for this call (the script chosen now: the game's own draw, as
        // the list's ready would make it), the stage on the winner's finish course
        tSSXHiveScriptFilterTableHeader* const header = engine->mpFilterTableHeader;
        tSSXHiveScriptFilterCategory* const cats = engine->mpCategoryFilterTable;
        engine->mpFilterTableHeader = sRun.table;
        engine->mpCategoryFilterTable = &sRun.table->scriptFilterCategoryStart;
        engine->AddToNISListByScriptCategory(keNISList_Main, category, 1, 1, cast[0], cast[1], cast[2]);
        engine->mpFilterTableHeader = header;
        engine->mpCategoryFilterTable = cats;
        const int at = PcNetMarathonRiderLocation(cast[0]);
        anchor = PodiumCourse(at) ? at : sRun.course;
        HostLog("podium", "race %d: the winner (rider %d) on location %d: the stage of %s", PcRaceNumber(), cast[0],
                at, cBELibrary_locationDB[anchor].fileName);
    } else {
        engine->AddToNISListByScriptCategory(keNISList_Main, category, 1, 0, cast[0], cast[1], cast[2]);
    }
    const int queued = engine->GetNISListLength(keNISList_Main);
    memset(&sPod, 0, sizeof sPod);
    sPod.race = queued > 0 ? PcRaceNumber() : 0;
    sPod.anchorCourse = anchor;
    memcpy(sPod.cast, cast, sizeof cast);
    sPod.category = category;
    HostLog("podium", "race %d: %s: riders %d, %d, %d (characters %d, %d, %d), category %d: %s", PcRaceNumber(), why,
            cast[0], cast[1], cast[2], cast[0] >= 0 ? (int)cBELibrary_getCharacterID(cast[0]) : -1,
            cast[1] >= 0 ? (int)cBELibrary_getCharacterID(cast[1]) : -1,
            cast[2] >= 0 ? (int)cBELibrary_getCharacterID(cast[2]) : -1, category,
            queued > 0 ? "queued" : "no script of the category here: none");
    return 1;
}

extern "C" void PcNetPodiumSkip(void)
{
    if (sPod.playing && !sPod.ended && sPod.race == PcRaceNumber()) {
        ScriptEngine->SkipNISListScripts(keNISList_Main, 1, false);
        HostLog("podium", "race %d: skipped (the replay viewer's press)", sPod.race);
    }
}

extern "C" int PcNetPodiumFrame(struct cGame* game)
{
    if (!game || !sPod.race || sPod.race != PcRaceNumber() || sPod.ended)
        return 0;
    if (game->mCurrentStateID != kGFSM_Podium) {
        if (sPod.playing) {
            sPod.ended = 1;
            HostLog("podium", "race %d: the podium ended after %d frames, %d ms (game flow %d)", sPod.race,
                    sPod.frames, (int)((HostMonotonicNs() - sPod.startNs) / 1000000ull), game->mCurrentStateID);
        }
        return 0;
    }
    if (!sPod.playing) {
        sPod.playing = 1;
        sPod.startNs = HostMonotonicNs();
        HostLog("podium", "race %d: the podium plays (riders %d, %d, %d; %d script(s))", sPod.race, sPod.cast[0],
                sPod.cast[1], sPod.cast[2], ScriptEngine->GetNISListLength(keNISList_Main));
        if (PcNetEndUnchecked()) {
            // round N5's watching on: this machine's standings may not be the server's
            ScriptEngine->SkipNISListScripts(keNISList_Main, 1, false);
            HostLog("podium", "race %d: skipped: the session ended with a desync not recovered", sPod.race);
        }
    }
    sPod.frames++;
    TestPress();
    if (HostMonotonicNs() - sPod.startNs > (unsigned long long)kCapMs * 1000000ull) {
        ScriptEngine->SkipNISListScripts(keNISList_Main, 1, false);
        sPod.ended = 1;
        HostLog("podium", "race %d: the podium ended by its cap (%d ms)", sPod.race, kCapMs);
        return 0;
    }
    return 1;
}

extern "C" int PcNetPodiumQueueTick(void)
{
    return sQueue.race && sQueue.race == PcRaceNumber() ? sQueue.aiTick : -1;
}

extern "C" int PcNetPodiumOn(void)
{
    const cGame* game = SSXApp ? SSXApp->Game : 0;
    return game && sPod.race && sPod.race == PcRaceNumber() && sPod.playing && !sPod.ended
           && game->mCurrentStateID == kGFSM_Podium;
}
