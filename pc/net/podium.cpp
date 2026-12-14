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
// reports them to the hub), did-not-finish riders left out; nothing where the course has no podium or the event is a
// free ride. It runs in the simulation's flow on every machine, the server included, from simulation state only: the
// same script, the same cast and the same variant (its draw on the race's own cast stream) everywhere. The ring has
// ended by then (the finish line's flow: ROLLBACK.md section 13), and nothing is hashed that the queue changes.
// The podium itself plays after the race (PcRaceFinished: each client's session has ended there; the server exits):
// it is each client's presentation, from the same start and of the same length, so the clients leave it together.
// The game's own skip ("Press X to skip": cSSXScriptEngine::Update, any human's skip input) works there as in the
// career, on that machine only (the session has ended: nothing is sent); that player goes on to the results and the
// lobby, and waits there for the others. A cap (kCapMs) ends it should a script never stop. A client whose session
// ended with a desync it did not recover (round N5's watching on) skips it: its standings may not be the server's.
// SSX3_NET_PODIUM=0 (tests): the game's own rule (no podium online), as before this round.
#include <stdio.h>
#include <string.h>

#define SKIP_ASM 1
#define HOST 1
#include "ai/ai.h"
#include "ai/rider.h"
#include "be/beintnewrace.h"
#include "main/game.h"
#include "main/gamemode.h"
#include "main/gamestate.h"
#include "main/ssxapp.h"
#include "scripter/nislist.h"
#include "scripter/ssxscriptengine.h"
#include "pc_hook.h"

#include "../../host/plat/hostlog.h"
#include "marathon.h"
#include "match.h"
#include "podium.h"
#include "race.h"

extern "C" char* getenv(const char* name);  // not <stdlib.h>: its ulong clashes with common.h's (as race.cpp)
extern "C" unsigned long long HostMonotonicNs(void);     // host/plat/eekernel.c
extern "C" int PcNetEndUnchecked(void);                  // pc/net/netgame.cpp
extern "C" void PlatInputTestPress(int player, unsigned int buttons, int frames);    // host/plat/input.c
extern "C" int atoi(const char* s);
extern "C" signed char cBELibrary_getCheatCharacterID(int index);
signed char cBELibrary_getCharacterID(int index);       // be/belibrary: a race rider's character

namespace {

enum {
    kLastPodiumCourse = 13,         ///< EHP3: the race courses 0-4 and the trick courses 5-13 have the podium's scripts
    kCapMs = 40000,                 ///< the longest podium (the scripts run about 11 s): then it is ended
    kCrossButton = 0x4000,          ///< the DualShock's Cross (PlatInputTestPress's button word)
    kTestPressFrames = 4            ///< a test press's pad samples (as pc/net/race.cpp's)
};

struct {
    int race;                       ///< PcRaceNumber of the race whose podium was queued (0: none)
    int cast[3];                    ///< its riders, places 1-3 (-1: none)
    int category;                   ///< its script category (9 or 10)
    int playing;                    ///< 1 from the podium state's first frame (the start logged)
    int ended;                      ///< 1 once it has ended (or been skipped, or capped)
    unsigned long long startNs;     ///< the podium state's first frame (wall clock)
    int frames;                     ///< the podium's frames so far
    int pressed;                    ///< SSX3_PODIUM_PRESS's press made
} sPod;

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
        // Every run ends on a course with a podium (BRA2, ASS1, DSS2), but its scripts are the start's backcountry's
        // (TrackStart loads the descriptor's location's), which has none; the career plays none after a peak run
        // either. Its podium needs the finish course's scripts loaded at the finish (MODES_ONLINE.md 25.4).
        *why = "a Marathon run (its scripts are the backcountry's: later)";
        return false;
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

/** The first three of standings @p rows (by place, then the rider: a tie keeps the race's order), no DNF. */
int Podium(const PcRaceResultRow* rows, int n, int cast[3])
{
    int used[kPcRaceSlots] = {};
    int k = 0;
    for (; k < 3; k++) {
        int best = -1;
        for (int i = 0; i < n; i++) {
            if (used[i] || rows[i].dnf)
                continue;
            if (best < 0 || rows[i].place < rows[best].place
                || (rows[i].place == rows[best].place && rows[i].rider < rows[best].rider))
                best = i;
        }
        if (best < 0)
            break;
        used[best] = 1;
        cast[k] = rows[best].rider;
    }
    for (int j = k; j < 3; j++)
        cast[j] = -1;
    return k;
}

} // namespace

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
    PcRaceResultRow rows[kPcRaceSlots];
    int n = PcRaceStandingsNow(rows, kPcRaceSlots);
    int cast[3];
    if (!Podium(rows, n, cast)) {
        HostLog("podium", "race %d: no podium (nobody finished)", PcRaceNumber());
        return 1;
    }
    // the career's choice for its champion (AppendEndEventSequence): the cheat characters' own script
    int category = keSSXScriptCategory_wcraceendpodiumchampion;
    const int cheat = cBELibrary_getCheatCharacterID(cast[0]);
    if ((unsigned)(cheat - 10) < 11 || cheat == 0x1C)
        category = keSSXScriptCategory_wcraceendpodiumchampioncheat;
    engine->AddToNISListByScriptCategory(keNISList_Main, category, 1, 0, cast[0], cast[1], cast[2]);
    const int queued = engine->GetNISListLength(keNISList_Main);
    memset(&sPod, 0, sizeof sPod);
    sPod.race = queued > 0 ? PcRaceNumber() : 0;
    memcpy(sPod.cast, cast, sizeof cast);
    sPod.category = category;
    HostLog("podium", "race %d: %s: riders %d, %d, %d (characters %d, %d, %d), category %d: %s", PcRaceNumber(), why,
            cast[0], cast[1], cast[2], cast[0] >= 0 ? (int)cBELibrary_getCharacterID(cast[0]) : -1,
            cast[1] >= 0 ? (int)cBELibrary_getCharacterID(cast[1]) : -1,
            cast[2] >= 0 ? (int)cBELibrary_getCharacterID(cast[2]) : -1, category,
            queued > 0 ? "queued" : "no script of the category here: none");
    return 1;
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
            ScriptEngine->SkipNISListScripts(keNISList_Main, 1, 0);
            HostLog("podium", "race %d: skipped: the session ended with a desync not recovered", sPod.race);
        }
    }
    sPod.frames++;
    TestPress();
    if (HostMonotonicNs() - sPod.startNs > (unsigned long long)kCapMs * 1000000ull) {
        ScriptEngine->SkipNISListScripts(keNISList_Main, 1, 0);
        sPod.ended = 1;
        HostLog("podium", "race %d: the podium ended by its cap (%d ms)", sPod.race, kCapMs);
        return 0;
    }
    return 1;
}

extern "C" int PcNetPodiumOn(void)
{
    const cGame* game = SSXApp ? SSXApp->Game : 0;
    return game && sPod.race && sPod.race == PcRaceNumber() && sPod.playing && !sPod.ended
           && game->mCurrentStateID == kGFSM_Podium;
}
