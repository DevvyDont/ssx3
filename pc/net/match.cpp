// pc/net/match.cpp: a private lobby's match rules (round OL1a; docs/online/MODES_ONLINE.md section 10): heats for
// every event, contact, the host's end. The descriptor's lines (pc/net/race.cpp) are `heats N`, `heat_score
// best|total`, `race_score points|time`, `contact 0|1` and `host S`; the free ride's `end T` ends any event for tests.
//
// Heats. A heat ends at the first tick the game flow is at the finish line (kGFSM_Finishline): the results gate
// releases the finish there at finish + 32 on every machine (docs/online/ROLLBACK.md section 13), so the heat's end
// tick E is the same everywhere. Each rider's place, score (trick events: points; races: the finish time in 1/60 s)
// and did-not-finish are recorded then, in a page the rollback keeps (a re-simulated end records again). After a heat
// other than the last, no machine simulates a tick past E: an online client waits until E is confirmed (every input
// up to it final: the riders past the line ride with neutral input, so the state at E is the server's), each machine
// shows a short standings card, then restarts the event as the game's own restart does (cGame::restart: the partial
// restart, the mode handler's heat restart, the event's start) with the race's streams seeded again from (seed, heat).
// The load ends at the barrier (PreEvent) as a race's first load does; the online session starts the next heat there
// at a server tick every machine shares (pc/net/netgame.cpp: the heat's START), its first race tick E + 1, so race
// ticks run on across heats and the session's frames, inputs and hashes never see a tick twice. The last heat's end
// puts the match's standings into the game's tables for the results screen (hook net_results_rows):
//  - races by points: 10, 8, 6, 4, 2, 1 for places 1-6, 0 for a did-not-finish; ties by the best single heat's place,
//    then the last heat's place;
//  - races by time: the heats' times added; a did-not-finish in any heat ranks after every rider who finished all;
//  - trick events: the best heat's score or the heats' total (a did-not-finish scores 0); ties by the last heat.
//
// Contact. `contact 0` ghosts every pair of riders (net_contact_off: no push apart, no momentum, no shove, so no
// knock-down), in races and Showoff; absent, the format's default (races and Showoff on, Jam off). Round PM (fork
// issue #50): a Jam's riders are always ghosts: its descriptor has no `contact` line (`contact 1` is refused).
//
// The between-heats card (round HT1). Once a heat's end is confirmed, a card fades in over the finish's picture
// (kCardInMs: the picture to the card's dark backdrop): "HEAT h OF N", the match's standings after it (place, name,
// the heat's result, the match's total) and the next heat. The event restarts under it as soon as the backdrop is
// opaque, so the restart's load is hidden; the card stays up through the load and the wait at the barrier (its foot
// says which) and fades out as the next heat's countdown begins. Its shortest showing is kCardMs from its start
// (SSX3_HEAT_CARD_MS): the server's START is not earlier (pc/net/netgame.cpp), nor an offline race's release
// (pc/net/race.cpp). Before, the card counted 300 frames (its length followed the frame rate), drew every row at one
// place (its offsets went through a view matrix the native 2D layout does not take) and the restart's load then
// froze the picture under the game's Loading sign (the user's 2-heat Jam, 2026-12-07).
//
// The heat standings (round HR, fork issue #43; docs/online/HEATS_UI.md). Between heats the career shows its own
// screen: cOVState_HEAT_STANDINGS ("42freestyle_standings" over "OV_darkblue": the location and event, "Qualifier Heat
// 1 Standings", a row per rider with its heats and total, "You are currently in 6th place.", the menu). Online the same
// overlay opens over the heat's last picture as the hold begins, filled with the match's (hooks net_heat_standings,
// net_heat_standings_focus): "Heat h of N Standings", each rider's heats and the total (points, a total time, the best
// or total score), the match's places, the local rider's row pulsing and its place line; the menu's first row says what
// comes next ("Next heat", "Final heat"), with no button picture, and the others are hidden: the server starts the
// heat, not a choice. The heat and total columns sit further right than the career's so that a player's name of about
// 12 letters fits (StLayout); longer names are cut with "..". The held frames update the UI (the overlay's own
// entrance, its pulse) and nothing else. After kStandingsMs (SSX3_HEAT_STANDINGS_MS) the card fades in over it, the
// overlay goes, and the restart, the load and the wait at the barrier happen under the card, as before; the card now
// says only which heat comes and what it waits for. SSX3_HEAT_STANDINGS_MS=0 gives round HT1's card with its own
// standings panel. A dedicated server shows nothing but keeps the same times, so every machine's restart and the
// server's START agree.
//
// The host's end. The session's (pc/net/netgame.cpp: the hub's command on the server, or the host's pause menu's End
// match through the server) or the descriptor's `end T`: at race tick T on every machine the results so far are
// logged, marked "ended by the host", and the race is left for the lobby. Between heats the match ends at once.
//
// The restart (round SR1; docs/online/MODES_ONLINE.md section 28). A solo event (one human; not a free ride, a
// Marathon run or a career's event) restarts from its pause menu's Restart, as offline: the request goes to the
// server, which grants it by flagging the slot's next closed frame C (kNetSlotRestart: simulation input, so the input
// log, a rejoin's catch-up and a re-run carry it). Every machine then ends the attempt at R = C + kPcMatchCommitTicks
// (the game flow still riding; else the restart is void) as a heat ends: R + 1 runs, an online client takes R and
// R + 1 only once confirmed, and under a short black card the event restarts as a match's next heat does
// (cGame::restart), from heat 1 with the load's seeds, its first race tick R + 2. The abandoned attempt's heats are
// cleared; race ticks run on, and the session counts a stage per heat start (PcNetMatchStage: its START and READY).
// The log line "[match] restart N at race tick R" is where the hub's results begin again (ssx3hub/races.py).
#include <stdio.h>
#include <string.h>

#define SKIP_ASM 1
#define HOST 1
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Weverything"
#include "ai/ai.h"
#include "ai/player.h"
#include "ai/rider.h"
#include "main/game.h"
#include "main/gamemode.h"
#include "main/gamestate.h"
#include "main/ssxapp.h"
#include "be/beintnewrace.h"
#include "ui/uidata.h"
#include "ui/uiscreen.h"
#include "ui/uistate.h"
#include "ui/uiengine.h"
#include "ui/uitext.h"
#include "fe/ovstate.h"
#include "fe/ovstatehud.h"
#include "sound/ssxaudio.h"
#include "util/list.h"
#include "util/locale.h"
#pragma clang diagnostic pop

#include "../../host/plat/hostlog.h"
#include "format.h"
#include "leaver.h"
#include "match.h"
#include "race.h"
#include "rollback.h"
#include "../ctm/coopstand.h"
#include "../ctm/event.h"

extern "C" char* getenv(const char* name);  // not <stdlib.h>: its ulong clashes with common.h's
extern "C" int atoi(const char* s);
extern int cGameModeMan_iRanking[];         // main/gamemode: each rider's place (0-based)
extern int cGameModeMan_iCharRank[];        // main/gamemode: the rider at each place
extern "C" cUIThing* cUIScreen_getObjectByHashName(void* self, int hash) __asm__("getObjectByHashName__9cUIScreenUi");
int GetHashValue32(const char* str) __asm__("GetHashValue32__FPc");
extern char str_timePointspct_d[];          // "timePoints%d": a results row's score
extern "C" int PcRaceHeatRestart(struct cGame* game, int heat, int base);  // pc/net/race.cpp
extern "C" int PcRaceEventRestart(struct cGame* game, int base);           // pc/net/race.cpp (round SR1)
extern "C" int PcNetMarathonKind(const struct PcRaceDesc* d);              // pc/net/marathon.cpp
extern "C" int PcNetPauseForceClose(const char* why);                      // pc/net/pause.cpp
extern "C" int PcCtmOn(void);                                              // pc/ctm/ctm.cpp
extern "C" int PcNetConfirmedTick(void);    // pc/net/netgame.cpp: an online client's confirmed tick (else INT_MAX)
extern "C" int PcNetIsServer(void);         // pc/net/netgame.cpp
extern "C" void PcNetClientQuit(const char* why);
extern "C" int PcNetGlueMusicKeep(void);    // pc/net/netglue.cpp (round MU)
extern "C" int cAI_isRaceFinished(void* ai)
    __asm__("isRaceFinished__3cAI");                       // ai/ai: every human has crossed the line
extern "C" void* cBE_getBE();
struct cBEInterface;
cBEInterface* cBE_getInterface_Fv(void* be, int kind) __asm__("cBE_getInterface__Fv");
extern "C" int cBENewRaceInterface_getTimeLimit(void* iface, int heat) __asm__("getTimeLimit__C19cBENewRaceInterfacei");
extern "C" int PcNetCardBegin(struct cOVStateHUD1P* h);                   // pc/net/notice.cpp: the card's drawing
extern "C" void PcNetCardEnd(void);
extern "C" void PcNetCardUnderFill(struct cOVStateHUD1P* h, const float argb[4]);   // round HS: under the UI
extern "C" void PcNetCardQuad(struct cOVStateHUD1P* h, float x, float y, float w, float ht, const float argb[4]);
extern "C" void PcNetCardText(struct cOVStateHUD1P* h, int fe, const char* text, float x, float y, int align,
                              float scale, const float argb[4]);
extern "C" void PcNetSpectateHeatRestart(struct cGame* game);              // pc/net/spectate.cpp
extern "C" void PcRaceHeatEndSign(struct cGame* game);                     // pc/net/race.cpp
extern "C" unsigned long long PlatNetNowNs(void);                          // host/plat/udp.h: the session's clock
signed char cBELibrary_getCharacterID(int index);                         // be/belibrary: a race rider's character
extern "C" void cOVStateManager_triggerOverlay(int state);                // fe/ovstates (round HR)
extern "C" void cUIEngine_update(void* engine)
    __asm__("update__9cUIEngine");                           // ui/uiengine: the UI's frame
extern "C" void cUIState_hideObjSafe(void* state, char* name) __asm__("hideObjSafe__8cUIStatePc");
extern "C" void cUIState_showObjSafe(void* state, char* name) __asm__("showObjSafe__8cUIStatePc");
extern "C" void cOVState_triggerTextFade(void* state, char* objName, char* animName)
    __asm__("triggerTextFade__8cOVStatePcT1");
extern "C" void* cAudioInterface_bxAudio(void) __asm__("bxAudio__15cAudioInterface");
extern "C" void cSSXAudio_MenuSound(void* audio, int sound) __asm__("MenuSound__9cSSXAudio14eMenuSoundType");
extern "C" const char* cBENewRaceInterface_getLocationName1(void* iface);
extern "C" char* cBECharacterInterface_getShortNameByCharacter(void* iface, int character, int cheat)
    __asm__("getShortNameByCharacter__21cBECharacterInterfaceii");
extern char str_rider_pct_d[];              // the heat standings' objects (cOVState_HEAT_STANDINGS): "rider_%d",
extern char str_run_1_pct_d[];              // "run_1.%d", "run_2.%d", "total_%d", the "total" head, "title",
extern char str_run_2_pct_d[];              // "track_event", "help_current0%d", "help_advance", "help_sorry",
extern char str_total_pct_d[];              // "overlayOpt%d", "run_%d.%d"
extern char str_total[];
extern char str_title_b[];
extern char str_track_event[];
extern char str_help_current0pct_d[];
extern char str_help_advance[];
extern char str_help_sorry[];
extern char str_overlayOptpct_d[];
extern char str_run_pct_d_pct_d[];
extern char str_at_TextPulseWhiteOrange[];
extern char str_dash_sp_dash_sp_dash[];     // "- - -": a heat not ridden yet

namespace {

enum {
    kRiders = 6,
    kMPSlopeHandler = 9,        ///< cGameModeMan_aHandler[9]: cGMMPSlopeHandler (the descriptor's trick events)
    kCardMs = 5000,             ///< the between-heats card's shortest showing, from its start (SSX3_HEAT_CARD_MS)
    kCardInMs = 600,            ///< its fade in over the finish's picture; the restart follows, under it
    kCardOutMs = 500,           ///< its fade out as the next heat's countdown begins
    kStandingsMs = 7000,        ///< round HR: the career's heat standings shown first (SSX3_HEAT_STANDINGS_MS)
    kReadyMs = 2000,            ///< round HR: then the card's shortest showing after its fade in (the gap's default)
    kOVHeatStandings = 10,      ///< kOVSTATE_HEAT_STANDINGS (the career's trick events' heat standings)
    kSceneMs = 1500,            ///< round HS: the scene runs on after the heat's end (SSX3_HEAT_SCENE_MS), then...
    kBlackInMs = 1000,          ///< ...the standings come in and the scene fades to black under them
    kBlackOutMs = 1000,         ///< the next heat's start fades in from black under them, at its barrier
    kRevealDelayMs = 250,       ///< from the barrier's first frame (its picture drawn) to that fade's start
    kPresentTicks = 150,        ///< the most presentation ticks (the finish line's own delay is 180 frames)
    kStGoneFrames = 30,         ///< the most frames the intro's skip waits for the closed standings to go
    kStSettleUpdates = 120,     ///< round DT2: the most UI updates that finish their entrance before the restart
    kUIIcon = 0x11,             ///< cUIIcon::getType (the menu's button picture)
    kUIText = 0x17,             ///< cUIText::getType
    kNever = 0x7FFFFFFF,
    kRestartInMs = 300,         ///< round SR1: the restart card's fade in (the restart follows, under it)
    kRestartCardMs = 1000,      ///< its shortest showing from its start (the attempt's START is not earlier)
    kRestartOutMs = 400,        ///< its fade out as the attempt's countdown begins
    kRestartAskMs = 2500,       ///< the asking client's card waits this long for the server's grant, then goes
};

const int kPlacePoints[kRiders] = {10, 8, 6, 4, 2, 1};     // main's table (MODES_ONLINE.md section 10)
const char* const kCharName[10] = {"MOBY", "KAORI", "ALLEGRA", "MAC", "ZOE", "GRIFF", "ELISE", "NATE", "PSYMON",
                                   "VIGGO"};                // a computer rider's name on the card (spectate.cpp's)

/** One rider's result in one heat. */
struct HeatRes {
    int place;                  // 0-based (cGameModeMan_iRanking)
    int score;                  // trick events: points; races: the finish time in 1/60 s (cGameModeMan uiFinalScores)
    int dnf;                    // did not finish (the clock ran out, or not over the line)
};

/** The match's settings (not simulation state). */
struct Cfg {
    PcMatchDesc m;
    int heats;                  // 1 .. 3 (1 without a line)
    int trick;                  // a trick event (Slopestyle, Big Air, Super Pipe, the backcountry Jam: round EV)
    int contact;                // the contact in force (1 on, 0 off)
    int riders;                 // riders ranked (the race's riders)
    int humans;
    int format;
    int endAt;                  // the descriptor's `end T` (race tick; 0 none)
    int sessionEnd;             // the session's host's end (race tick; -1 none)
    int cardMs;                 // the card's shortest showing (round HT1); with the standings, the whole gap's
    int standingsMs;            // round HR: the heat standings' showing before the card (0: HT1's card alone)
    int standings;              // round HR: 1 once this machine opened the standings overlay for the gap
    int nextShown;              // round HR: the seconds the menu's row last said (-1: not yet)
    unsigned long long cardNs;  // the card's start (PlatNetNowNs; 0: no card)
    unsigned long long outNs;   // its fade out's start (the next heat's countdown; 0: not yet)
    int cardStatus;             // the foot's last state logged (round HT1)
    int trans;                  // round HS: the heat transition (the scene on, the standings over a fade through
                                // black); 0: round HR's sequence (SSX3_HEAT_TRANSITION=0)
    int sceneMs;                // round HS: the scene's run after the heat's end (kSceneMs)
    int present;                // round HS: 1 while the frames simulate presentation ticks (pc/net/rollback.cpp)
    int presentAi;              // round HS: the AI tick the scene's run began after
    int stTried;                // round HS: the standings were opened in this gap
    int restarted;              // round HS: the next heat's restart is done (under the black)
    unsigned long long revealNs;    // round HS: the black's fade out's start (the next heat's barrier; 0: not yet)
    int stUpdates;              // round HS2: the UI updates the standings have had in this gap (a reopening replays
                                // them: the entrance and the row's pulse go on where they were)
    int stFocused;              // round HS2: their first focus in this gap came: their sound played, the row's pulse
                                // began (a reopening's focus, or a later one, is silent and leaves the pulse be)
    int stFocusAt;              // round HS2: stUpdates at that focus (where the pulse began)
    float black;                // round HS2: the black drawn under them in the last frame (the nametags fade with it)
    int waitLogged;
    char endWhy[64];
    int solo;                   // round SR1: the descriptor's event may restart (one human; no free ride, Marathon run
                                // or career)
    int restartAt;              // the decided restart's tick R (-1: none): the server's flag at R - kPcMatchCommitTicks
    int restarts;               // restarts done in this race
    unsigned long long restartAskNs;    // the local Restart's Yes (the asking client's card; 0: none)
    unsigned long long restartNs;       // the restart card's start at the attempt's end (0: none)
    unsigned long long restartOutNs;    // its fade out's start (the next attempt's countdown; 0: not yet)
    int restartDone;            // the restart under the card has run
    int restartCard;            // the restart (1 ..) whose card state this is
};
Cfg sCfg;

/** Simulation state: restored with the game by the rollback (one page, PcNetMatchRollRange). */
struct Sim {
    int on;                     // 1 while a match with rules is loaded
    int heat;                   // the heat under way (1-based)
    int base;                   // its first race tick
    int endTick;                // its end tick (-1: running)
    int recorded;               // heats recorded
    HeatRes res[kPcMatchMaxHeats][kRiders];
    int standings;              // the match's standings are in the game's tables (the last heat's end)
    int total[kRiders];         // the match's totals (points, 1/60 s, or score)
    int fin[kRiders];           // heats finished
    int ended;                  // the host's end: 1 at its tick (the race is left)
    int endedTick;
    int stage;                  // round SR1: heat starts in this race, restarts included (1: the first)
    int restart;                // round SR1: the attempt ended at endTick by a restart (not a heat's end)
    int attempt;                // round SR1: the attempt under way (1: the first)
} __attribute__((aligned(4096)));  // (one page)
Sim sSim;

const char* EventName(int trick)
{
    return trick ? "trick event" : "race";
}

/**
 * Whether descriptor @p d is a trick event, scored in points: Slopestyle, Big Air and Super Pipe (modes 1-3), and
 * round EV's backcountry Jam (mode 6, the game's Rival Points: cGMRivalPointHandler, a heat's clock its own: none).
 */
int Trick(const PcRaceDesc* d)
{
    return (d->gameMode >= 1 && d->gameMode <= 3) || d->gameMode == kGAMEMODE_PNTSCHALLENGE;
}

cAI* Ai()
{
    return SSXApp && SSXApp->Game ? SSXApp->Game->AI : 0;
}

/** The slot of rider index @p rider (a human), or -1 (an AI rider). */
int SlotOfRider(const cAI* ai, int rider)
{
    for (int k = 0; ai && k < sCfg.humans && k < ai->NumberOfPlayersAllocated; k++) {
        const cRider* r = ai->Players[k];
        if (r && r->mAIIndex == rider)
            return k;
    }
    return -1;
}

/** A rider's name for the card and the log: its player's name, else P<slot + 1>, else RIDER <index + 1>. */
void RiderName(const cAI* ai, int rider, char* buf, int size)
{
    const int k = SlotOfRider(ai, rider);
    if (k >= 0 && PcRaceSlotName(k, buf, size) && buf[0])
        return;
    if (k >= 0) {
        snprintf(buf, (size_t)size, "P%d", k + 1);
    } else {
        const int c = cBELibrary_getCharacterID(rider);
        snprintf(buf, (size_t)size, "%s", c >= 0 && c < 10 ? kCharName[c] : "CPU");
    }
}

int Riders(const cAI* ai)
{
    int n = ai ? ai->NumberOfRidersAllocated : 0;
    return n > kRiders ? kRiders : n;
}

/** Records heat @p h's results from the game's tables (the heat's end tick). */
void Record(const cAI* ai, int h)
{
    const int n = Riders(ai);
    for (int r = 0; r < kRiders; r++) {
        HeatRes& x = sSim.res[h][r];
        x.place = r < n ? cGameModeMan_iRanking[r] : -1;
        x.dnf = r < n ? cGameModeMan::bDidNotFinish[r] != 0 : 1;
        x.score = r < n && !x.dnf ? (int)cGameModeMan::uiFinalScores[r] : 0;
    }
    sSim.recorded = h + 1;
}

/** The match's totals over the recorded heats, and its places (@p place: each rider's, 0-based). */
void Totals(int n, int* place)
{
    int key[kRiders][3];        // the sort keys, best first: (primary, tie 1, tie 2), smaller is better
    for (int r = 0; r < n; r++) {
        int total = 0, fin = 0, bestPlace = kRiders, best = 0;
        for (int h = 0; h < sSim.recorded; h++) {
            const HeatRes& x = sSim.res[h][r];
            fin += !x.dnf;
            if (!sCfg.trick && sCfg.m.raceScore == kPcMatchTime)
                total += x.dnf ? 0 : x.score;
            else if (!sCfg.trick)
                total += x.dnf || x.place < 0 || x.place >= kRiders ? 0 : kPlacePoints[x.place];
            else if (sCfg.m.heatScore == kPcMatchTotal)
                total += x.dnf ? 0 : x.score;
            else
                best = !x.dnf && x.score > best ? x.score : best;
            if (!x.dnf && x.place >= 0 && x.place < bestPlace)
                bestPlace = x.place;
        }
        if (sCfg.trick && sCfg.m.heatScore != kPcMatchTotal)
            total = best;
        sSim.total[r] = total;
        sSim.fin[r] = fin;
        const int last = sSim.recorded ? sSim.res[sSim.recorded - 1][r].place : kRiders;
        if (!sCfg.trick && sCfg.m.raceScore == kPcMatchTime) {
            key[r][0] = sSim.recorded - fin;                    // every heat finished first
            key[r][1] = total;
            key[r][2] = last;
        } else {
            key[r][0] = -total;                                 // the most points / the best score
            key[r][1] = sCfg.trick ? last : bestPlace;
            key[r][2] = sCfg.trick ? r : last;
        }
    }
    for (int r = 0; r < n; r++) {
        place[r] = 0;
        for (int o = 0; o < n; o++) {
            if (o == r)
                continue;
            int better = 0, k = 0;
            while (k < 3 && key[o][k] == key[r][k])
                k++;
            better = k < 3 ? key[o][k] < key[r][k] : o < r;     // full ties: the lower rider index first
            place[r] += better;
        }
    }
}

/** The last heat's end: the match's standings into the game's tables (the results screen and the standings log). */
void Standings(const cAI* ai)
{
    const int n = Riders(ai);
    int place[kRiders];
    Totals(n, place);
    for (int r = 0; r < n; r++) {
        cGameModeMan_iRanking[r] = place[r];
        cGameModeMan_iCharRank[place[r]] = r;
        cGameModeMan::uiFinalScores[r] = (unsigned int)sSim.total[r];
        cGameModeMan::bDidNotFinish[r] = !sCfg.trick && sCfg.m.raceScore == kPcMatchTime ? sSim.fin[r] < sSim.recorded
                                         : sSim.fin[r] == 0;
    }
    sSim.standings = 1;
}

/** The log lines of heat @p h (first simulations only). */
void LogHeat(const cAI* ai, int h)
{
    char line[600];
    int n = 0;
    for (int r = 0; r < Riders(ai) && n < (int)sizeof line - 80; r++) {
        const HeatRes& x = sSim.res[h][r];
        n += snprintf(line + n, sizeof line - (size_t)n, "%s%d: place %d, %s %d, dnf %d", r ? "; " : "", r,
                      x.place + 1, sCfg.trick ? "score" : "time", x.score, x.dnf);
    }
    HostLog("match", "heat %d of %d over at race tick %d: %s", h + 1, sCfg.heats, sSim.endTick, line);
}

/** The text of a total: "12 PTS", "1:23.45" or "4,520". */
void TotalText(int r, char* buf, int size)
{
    const int v = sSim.total[r];
    if (!sCfg.trick && sCfg.m.raceScore == kPcMatchTime) {
        const int cs = v * 100 / 60;
        snprintf(buf, (size_t)size, "%d:%02d.%02d", cs / 6000, cs / 100 % 60, cs % 100);
    } else if (!sCfg.trick) {
        snprintf(buf, (size_t)size, "%d PTS", v);
    } else {
        snprintf(buf, (size_t)size, "%d", v);
    }
}

/**
 * A trick event's clock for the heat starting (its first tick, every machine; re-simulated alike): the two-player
 * handler (cGMMPSlopeHandler::init) runs a single last heat, the career's heat 3, on getTimeLimit(race, 3); a match
 * of N heats runs the career's last N, heat h on getTimeLimit(race, 3 - N + h), so its last heat is the event's own.
 * Only while the clock is still the handler's (no checkpoint bonus yet).
 */
void HeatClock(int tick)
{
    cGameModeMan* gm = SSXApp ? SSXApp->GameModeMan : 0;
    if (!gm || gm->iCurrModeHandler != kMPSlopeHandler)
        return;
    void* race = cBE_getInterface_Fv(cBE_getBE(), 0);
    const int career = 3 - sCfg.heats + sSim.heat;
    const unsigned int own = (unsigned int)cBENewRaceInterface_getTimeLimit(race, 3) * 60u;
    const unsigned int want = (unsigned int)cBENewRaceInterface_getTimeLimit(race, career) * 60u;
    const unsigned int was = gm->uiTimeLimit;
    if (was == own && want > 0)
        gm->uiTimeLimit = want;
    if (!PcRollbackResimulating())
        HostLog("match", "heat %d of %d: the clock %u s (the career's heat %d; getTimeLimit 1 / 2 / 3: %d / %d / %d s) "
                "at race tick %d", sSim.heat, sCfg.heats, gm->uiTimeLimit / 60, career,
                cBENewRaceInterface_getTimeLimit(race, 1), cBENewRaceInterface_getTimeLimit(race, 2),
                cBENewRaceInterface_getTimeLimit(race, 3), tick);
}

/** The end of the match by the host (every machine at the same tick): the results so far, then the lobby. */
void EndByHost(const cAI* ai, const char* why)
{
    sSim.ended = 1;
    sSim.endedTick = PcRaceTick();
    if (PcRollbackResimulating())
        return;
    if (ai && sSim.recorded > 0) {
        int place[kRiders];
        Totals(Riders(ai), place);
    }
    PcNetRideLog("the host's end");    // round R1: the server's riding line (the heat so far)
    HostLog("match", "the match is ended by the host (%s) at race tick %d, heat %d of %d: %d heat%s complete",
            why, sSim.endedTick, sSim.heat, sCfg.heats, sSim.recorded, sSim.recorded == 1 ? "" : "s");
    PcNetMatchLogResults(PcRaceNumber());
    PcNetClientQuit("the match was ended by the host");
    PcRaceLeave("the match was ended by the host");
    PcRaceAbort();              // between heats: the race is at its load or barrier (the leave's own way there)
}

void StandingsOpen(cGame* game);                            // round HR: the heat standings (below)
void StandingsFrame(cGame* game, unsigned long long now);
void StandingsClose(cGame* game);
void StandingsRunIn(cGame* game);                           // round HS: a reopened standings' entrance run through
void StandingsSettle(cGame* game);                          // round DT2: their entrance ended before the restart

/** The next heat's restart (round OL1a; the game's own cGame::restart): its first race tick E + 2. */
void HeatRestart(cGame* game)
{
    const int base = sSim.endTick + 2;
    sCfg.waitLogged = 0;
    sSim.heat++;
    sSim.stage++;                                               // round SR1: the session's heat (START, READY)
    sSim.base = base;
    sSim.endTick = -1;
    PcNetSpectateHeatRestart(game);                             // round HT1: no spectating carried into the heat
    PcNetFormatHeatRestart(sSim.heat, base);                    // a Showoff's AUTO spells carry on (frozen at 0)
    PcNetLeaverHeat();                                          // round DR1: a gone player's rider rides again
    PcRaceHeatRestart(game, sSim.heat, base);
}
int TransitionFrame(cGame* game, unsigned long long now);   // round HS: the heat transition's held frames

/**
 * Round SR1: the restart under its card (every machine at the attempt's end R, after R + 1): the abandoned attempt's
 * heats cleared, the event back to heat 1 (cGame::restart, the load's seeds: pc/net/race.cpp PcRaceEventRestart), its
 * first race tick R + 2.
 */
void AttemptRestart(cGame* game)
{
    const int base = sSim.endTick + 2, was = sSim.heat;
    sCfg.waitLogged = 0;
    sCfg.restarts++;
    sCfg.restartAt = -1;
    sCfg.restartDone = 1;
    memset(sSim.res, 0, sizeof sSim.res);
    memset(sSim.total, 0, sizeof sSim.total);
    memset(sSim.fin, 0, sizeof sSim.fin);
    sSim.recorded = 0;
    sSim.standings = 0;
    sSim.heat = 1;
    sSim.stage++;
    sSim.attempt++;
    sSim.base = base;
    sSim.endTick = -1;
    sSim.restart = 0;
    HostLog("match", "restart %d: attempt %d starts again from heat 1 of %d (heat %d abandoned) at race tick %d "
            "(stage %d)", sCfg.restarts, sSim.attempt, sCfg.heats, was, base, sSim.stage);
    PcNetSpectateHeatRestart(game);
    PcNetFormatHeatRestart(1, base);
    PcNetLeaverHeat();
    PcRaceEventRestart(game, base);
}

} // namespace


// ---- the descriptor ---------------------------------------------------------------------------------------------

extern "C" void PcNetMatchDescInit(PcMatchDesc* m)
{
    m->heats = 0;
    m->heatScore = -1;
    m->raceScore = -1;
    m->contact = -1;
    m->host = -1;
}

extern "C" int PcNetMatchParseKey(const char* key, const char* value, PcMatchDesc* m)
{
    char word[16];
    if (!strcmp(key, "heats"))
        return sscanf(value, "%d", &m->heats) == 1 && m->heats >= 1 && m->heats <= kPcMatchMaxHeats;
    if (!strcmp(key, "contact"))
        return sscanf(value, "%d", &m->contact) == 1 && (m->contact == 0 || m->contact == 1);
    if (!strcmp(key, "host"))
        return sscanf(value, "%d", &m->host) == 1 && m->host >= -1 && m->host < kPcRaceSlots;
    if (!strcmp(key, "heat_score")) {
        if (sscanf(value, "%15s", word) != 1)
            return 0;
        m->heatScore = !strcmp(word, "best") ? kPcMatchBest : !strcmp(word, "total") ? kPcMatchTotal : -2;
        return m->heatScore >= 0;
    }
    if (!strcmp(key, "race_score")) {
        if (sscanf(value, "%15s", word) != 1)
            return 0;
        m->raceScore = !strcmp(word, "points") ? kPcMatchPoints : !strcmp(word, "time") ? kPcMatchTime : -2;
        return m->raceScore >= 0;
    }
    return -1;
}

extern "C" int PcNetMatchFormat(const PcMatchDesc* m, char* buf, int size, int n)
{
    char line[160];
    int k = 0;
    line[0] = 0;
    if (m->heats > 0)
        k += snprintf(line + k, sizeof line - (size_t)k, "heats %d\n", m->heats);
    if (m->heatScore >= 0)
        k += snprintf(line + k, sizeof line - (size_t)k, "heat_score %s\n", m->heatScore ? "total" : "best");
    if (m->raceScore >= 0)
        k += snprintf(line + k, sizeof line - (size_t)k, "race_score %s\n", m->raceScore ? "time" : "points");
    if (m->contact >= 0)
        k += snprintf(line + k, sizeof line - (size_t)k, "contact %d\n", m->contact);
    if (m->host >= 0)
        k += snprintf(line + k, sizeof line - (size_t)k, "host %d\n", m->host);
    if (!k)
        return n;
    int w = snprintf(n < size ? buf + n : 0, n < size ? (size_t)(size - n) : 0, "%s", line);
    return w > 0 ? n + w : n;
}

extern "C" int PcNetMatchCheck(const PcRaceDesc* d, char* err, int errSize)
{
    const PcMatchDesc& m = d->match;
    const int trick = Trick(d);
    if (m.heats > 1 && d->fr.on) {
        snprintf(err, (size_t)errSize, "heats %d: a free ride has no heats", m.heats);
        return 0;
    }
    if (m.heatScore >= 0 && !trick) {
        snprintf(err, (size_t)errSize, "heat_score is the trick events' (Slopestyle, Big Air, Super Pipe, the "
                 "backcountry Jam), not mode %d",
                 d->gameMode);
        return 0;
    }
    if (m.raceScore >= 0 && d->gameMode != 0) {
        snprintf(err, (size_t)errSize, "race_score is the races', not mode %d", d->gameMode);
        return 0;
    }
    if (m.contact == 1 && d->format == kPcRaceFormatJam) {     // round PM (fork issue #50)
        snprintf(err, (size_t)errSize, "contact 1: a Jam's riders are ghosts (a Jam has no contact rule)");
        return 0;
    }
    if (m.host >= d->humans) {
        snprintf(err, (size_t)errSize, "host %d is not a human slot (humans %d)", m.host, d->humans);
        return 0;
    }
    return 1;
}

// ---- the match --------------------------------------------------------------------------------------------------

extern "C" void PcNetMatchLoad(const PcRaceDesc* d)
{
    memset(&sSim, 0, sizeof sSim);
    memset(&sCfg, 0, sizeof sCfg);
    sCfg.m = d->match;
    sCfg.heats = d->match.heats > 1 ? d->match.heats : 1;
    sCfg.trick = Trick(d);
    sCfg.humans = d->humans;
    sCfg.format = d->format;
    sCfg.contact = d->match.contact >= 0 ? d->match.contact : d->format == kPcRaceFormatJam ? 0 : 1;
    sCfg.endAt = !d->fr.on && d->fr.end > 0 ? d->fr.end : 0;     // a free ride ends itself (pc/net/freeride.cpp)
    sCfg.sessionEnd = -1;
    const char* st = getenv("SSX3_HEAT_STANDINGS_MS");         // round HR: the career's screen first
    sCfg.standingsMs = st && *st ? atoi(st) : kStandingsMs;
    if (sCfg.standingsMs < 0)
        sCfg.standingsMs = 0;
    const char* tr = getenv("SSX3_HEAT_TRANSITION");          // round HS: the scene on, then through black
    sCfg.trans = sCfg.standingsMs > 0 && !(tr && *tr == '0');
    const char* sc = getenv("SSX3_HEAT_SCENE_MS");
    sCfg.sceneMs = sc && *sc ? atoi(sc) : kSceneMs;
    if (sCfg.sceneMs < 0)
        sCfg.sceneMs = 0;
    const char* e = getenv("SSX3_HEAT_CARD_MS");
    sCfg.cardMs = e && *e ? atoi(e) : sCfg.standingsMs ? sCfg.standingsMs + kCardInMs + kReadyMs : kCardMs;
    sSim.heat = 1;
    sSim.stage = 1;
    sSim.attempt = 1;
    sSim.endTick = -1;
    sSim.endedTick = -1;
    sCfg.restartAt = -1;
    // round SR1: a solo event may restart (its page in the rollback set from the load: the restart's state is kept)
    sCfg.solo = d->humans == 1 && !d->fr.on && !d->ctm.on && !PcNetMarathonKind(d);
    sSim.on = sCfg.heats > 1 || sCfg.contact == 0 || sCfg.endAt > 0 || d->match.host >= 0 || sCfg.solo;
    if (!sSim.on)
        return;
    const char* scoring = sCfg.heats < 2 ? "" : sCfg.trick ? (d->match.heatScore == kPcMatchTotal
                          ? " (the total of the heats)" : " (the best heat)") : (d->match.raceScore == kPcMatchTime
                          ? " (total time)" : " (points per place)");
    HostLog("match", "match rules: %s, %d heat%s%s, contact %s; the host's slot %d", EventName(sCfg.trick),
            sCfg.heats, sCfg.heats == 1 ? "" : "s", scoring, sCfg.contact ? "on" : "off (every pair ghosted)",
            d->match.host);
    if (sCfg.endAt > 0)
        HostLog("match", "the descriptor's end: the host's end at race tick %d (a test stand-in)", sCfg.endAt);
}

// Round K3: a career event segment's heats are the career's own (pc/ctm/event.cpp): the session's functions below
// answer from there while one runs (its descriptor has no match lines: this module stays off).

extern "C" int PcNetMatchHeats(void)
{
    if (PcCtmEventOn())
        return PcCtmEventHeats();
    return PcRaceActive() ? sCfg.heats : 0;
}

extern "C" int PcNetMatchHeat(void)
{
    if (PcCtmEventOn())
        return PcCtmEventHeat();
    return PcRaceActive() ? sSim.heat : 0;
}

/**
 * Round MU (fork issue #53), hook music_heats (cSSXAudio::OnFinishEvent, the local rider's finish; *@p heat and
 * *@p next its cGameModeMan iHeatNum and iNextHeat). The career's rule (OnFinishEvent): in Big Air and Super Pipe
 * (game modes kGAMEMODE_BIGAIR, kGAMEMODE_HALFPIPE) a heat with another to come (iHeatNum < iNextHeat) holds the song
 * in its prepare phase (music state 36, mRaceMusicOn cleared), and the next heat's gate drop takes it on (state 37:
 * cSSXAudio::CountdownGateDrop); any other finish ends the song (state 10: it plays out its ending, and the next
 * countdown's last beep picks another: cSSXAudio::CountdownBeep). Races and Slopestyle end theirs at every heat. Online
 * the Multi Play handler runs each heat as its one final heat (3 of 3), so every heat ended the song. Here a match's
 * heat with another to come reads as the career's heat before the next one, and its last as a final heat; the game's
 * rule does the rest, by mode. SSX3_NET_MUSIC_KEEP=0: as before.
 */
extern "C" void PcHook_music_heats(int* heat, int* next)
{
    if (!sSim.on || sCfg.heats < 2 || !PcRaceActive() || !PcNetGlueMusicKeep())
        return;
    *heat = sSim.heat;
    *next = sSim.heat < sCfg.heats ? sSim.heat + 1 : sSim.heat;
    const int mode = cBENewRaceInterface_newRace.cGameMode;
    const bool hold = (mode == kGAMEMODE_BIGAIR || mode == kGAMEMODE_HALFPIPE) && *heat < *next;
    HostLog("music", "heat %d of %d finished (game mode %d): %s", sSim.heat, sCfg.heats, mode,
            hold ? "the song holds its prepare phase until the next heat's gate (the career's rule for Big Air and "
            "Super Pipe)" : sSim.heat < sCfg.heats ? "the song ends here (not Big Air or Super Pipe: a song per heat, "
            "as the career)" : "the match's last heat: the song ends");
}

namespace {
enum { kMusicPrepare = 36, kMusicEnd = 10 };  // cSSXAudio's music states: the prepare phase, the ending
cSSXAudio* sMusicHeld;              // round HS: the audio whose song music_finish holds in its prepare phase (0: none)
int sMusicHeat;                     // the heat it was held in

/** Round MUS (fork issue #99): the career carries a song from heat to heat only in Big Air and Super Pipe. */
bool CarriesSong()
{
    const int mode = cBENewRaceInterface_newRace.cGameMode;
    return mode == kGAMEMODE_BIGAIR || mode == kGAMEMODE_HALFPIPE;
}

/**
 * Round COFLOW: the event's heats and the one under way, for the song: a career event's are its own
 * (pc/ctm/event.cpp: this module's match is off there, and every heat read as the last one, so the held song ended
 * without the word to pick another and the later heats rode in silence).
 */
int SongHeats()
{
    return PcCtmEventOn() ? PcCtmEventHeats() : sSim.on ? sCfg.heats : 1;
}

int SongHeat()
{
    return PcCtmEventOn() ? PcCtmEventHeat() : sSim.heat;
}
} // namespace

/**
 * Round HS (fork issue: the user's 0.7.0 play-test; docs/port/AUDIO.md), hook music_finish (cSSXAudio::OnFinishEvent,
 * the local rider's finish, after the game's choice; *@p end set when the song is to end there, state 10). The
 * game ends the song at a finish in races and Slopestyle, and online that left silence while the player watched the
 * others ride and through the gap between heats. Online, a finish with a human still riding, or with another heat of
 * the match to come, holds the song in its prepare phase instead (state 36 and mRaceMusicOn cleared: the career's own
 * way between Big Air heats, so the next gate drop takes the song on with state 37); the song ends (state 10, its
 * ending played out) when the race's results come (PcNetMatchMusicFrame). The race's last finish ends it as before.
 * Round MUS (fork issue #99): another heat to come carries the song only where the career does, in Big Air and Super
 * Pipe (whose finishes the game already holds: music_heats; they never reach here with *@p end set). A Race or
 * Slopestyle heat moves to the next song: a finish with others still riding holds the song while the player watches
 * them, and it ends at the heat's end (PcNetMatchMusicFrame); the heat's last finish ends it at once, as the career
 * does. The next heat's countdown then picks the next song (cSSXAudio::CountdownBeep(1): no song current) and its
 * gate drop starts it with the DJ's song announcement. SSX3_NET_MUSIC_KEEP=0: as before.
 */
extern "C" void PcHook_music_finish(struct cSSXAudio* audio, int* end)
{
    if (!end || !*end || !audio || !PcRaceActive() || !PcNetGlueMusicKeep() || PcNetIsServer() || PcRaceFinished())
        return;
    cAI* ai = Ai();
    const bool riding = ai && !cAI_isRaceFinished(ai);
    const bool next = SongHeat() < SongHeats() && CarriesSong();
    if ((!riding && !next) || !audio->IsMusicRadioMode())
        return;
    audio->SetMusicState(kMusicPrepare);
    audio->mRaceMusicOn = 0;                                    // the next gate drop: state 37, the song on
    *end = 0;
    sMusicHeld = audio;
    sMusicHeat = SongHeat();
    HostLog("music", "the local rider's finish at race tick %d: the song holds its prepare phase (%s), not ended",
            PcRaceTick(), riding ? "others still ride: the player watches them" : "another heat comes");
}

/**
 * Round HS: each frame of an online race (pc/net/race.cpp's race_hold): a song music_finish held ends (state 10) once
 * the race's results come (the game flow at the finish line in the match's last heat, or a race without heats); a
 * heat with another to come keeps it through the gap (the next gate drop takes it on). Round MUS (fork issue #99):
 * only in Big Air and Super Pipe; a Race or Slopestyle heat's song ends at the heat's end (its finish line, or the
 * next heat's restart if that comes first) with mRaceMusicOn set again (as the career leaves it after a heat), so
 * the next heat's countdown picks the next song.
 */
extern "C" void PcNetMatchMusicFrame(struct cGame* game)
{
    if (!sMusicHeld || !game)
        return;
    if (!PcRaceActive() || PcRaceFinished()) {
        sMusicHeld = 0;
        return;
    }
    const int heat = SongHeat();
    const bool last = sMusicHeat >= SongHeats();
    const bool change = !last && !CarriesSong();               // round MUS: the next heat, the next song
    if (!change && heat != sMusicHeat && game->mCurrentStateID == kGFSM_Riding) {
        sMusicHeld = 0;                                         // the next heat is under way: its gate took the song
        return;
    }
    if (PcRollbackResimulating() || (!last && !change) ||
        (game->mCurrentStateID != kGFSM_Finishline && !(change && heat != sMusicHeat)))
        return;
    sMusicHeld->SetMusicState(kMusicEnd);
    if (change) {
        sMusicHeld->mRaceMusicOn = 1;                           // the next countdown's last beep picks the next song
        HostLog("music", "heat %d's end at race tick %d: the held song ends (it plays out its ending); the next heat's "
                "countdown picks the next song", sMusicHeat, PcRaceTick());
    } else {
        HostLog("music", "the race's results at race tick %d: the held song ends (it plays out its ending)",
                PcRaceTick());
    }
    sMusicHeld = 0;
}

extern "C" int PcNetMatchIsHost(int slot)
{
    return PcRaceActive() && sCfg.m.host >= 0 && slot == sCfg.m.host;
}

extern "C" int PcNetMatchHostSlot(void)
{
    return PcRaceActive() ? sCfg.m.host : -1;
}

extern "C" int PcNetMatchContactOff(void)
{
    return sSim.on && !sCfg.contact && PcRaceActive();
}

extern "C" void PcNetMatchTickEnd(struct cGame* game)
{
    if (!sSim.on || !game || !game->AI || !PcRaceActive() || sSim.ended)
        return;
    const int tick = PcRaceTick();
    if (tick < 0)
        return;
    if (sCfg.trick && sCfg.heats > 1 && tick == sSim.base)     // (round SR1: a restarted attempt's heat 1 too)
        HeatClock(tick);
    if (sCfg.restartNs && sCfg.restartDone && !sCfg.restartOutNs && tick >= sSim.base && !PcRollbackResimulating()) {
        sCfg.restartOutNs = PlatNetNowNs();     // round SR1: the next attempt's countdown: the card's fade out
        if (PcNetIsServer())
            sCfg.restartNs = sCfg.restartAskNs = 0;     // (a server draws no card)
    }
    const int endAt = sCfg.sessionEnd >= 0 ? sCfg.sessionEnd : sCfg.endAt;
    if (endAt > 0 && tick >= endAt && sSim.endTick < 0) {
        EndByHost(game->AI, sCfg.sessionEnd >= 0 ? sCfg.endWhy : "the descriptor's end");
        return;
    }
    if (sCfg.restartAt >= 0 && tick == sCfg.restartAt && sSim.endTick < 0 && !sSim.restart) {
        // round SR1: the attempt ends here on every machine while the game flow rides (else the event's end came
        // first: the restart is void, PcNetMatchHold forgets it); restarted under the card after R + 1
        if (game->mCurrentStateID == kGFSM_Riding) {
            sSim.endTick = tick;
            sSim.restart = 1;
            if (!PcRollbackResimulating()) {
                PcNetRideLog("the restart");    // round R1: the server's riding line for the abandoned heat
                HostLog("match", "restart %d at race tick %d: attempt %d is abandoned in heat %d of %d; the event "
                        "restarts from heat 1 at race tick %d (after the barrier)", sCfg.restarts + 1, tick,
                        sSim.attempt, sSim.heat, sCfg.heats, tick + 2);
            }
            return;
        }
        if (!PcRollbackResimulating())
            HostLog("match", "the restart at race tick %d is void: the game flow is at state %d (the event's end "
                    "came first)", tick, game->mCurrentStateID);
    }
    if (sSim.endTick >= 0 || game->mCurrentStateID != kGFSM_Finishline || sCfg.heats < 2)
        return;
    sSim.endTick = tick;                                        // the heat's end: the results gate's tick
    Record(game->AI, sSim.heat - 1);
    if (sSim.heat == sCfg.heats)
        Standings(game->AI);
    if (!PcRollbackResimulating()) {
        PcNetRideLog("the heat's end"); // round R1: the server's riding line for the heat
        LogHeat(game->AI, sSim.heat - 1);
        if (sSim.heat < sCfg.heats)
            HostLog("match", "heat %d: the next heat starts at race tick %d (after the barrier)", sSim.heat + 1,
                    tick + 2);
    }
}

namespace {

int MsSince(unsigned long long now, unsigned long long t);  // below
bool RestartCardUp();                                       // below (round SR1)

/**
 * Round SR1: race_hold's restart part. A void restart (the event ended first) is forgotten once its tick has run.
 * After the attempt's end R and R + 1 (an online client's only once confirmed), the card begins (the asking client's
 * may be up already), and once it is opaque (a dedicated server at once) the event restarts under it.
 * @return 1 to skip the frame
 */
int RestartHold(cGame* game)
{
    if (!sSim.on || !game || sSim.ended)
        return 0;
    if (sCfg.restartAt >= 0 && !sSim.restart && PcRaceTick() > sCfg.restartAt) {
        sCfg.restartAt = -1;                    // (void: TickEnd said why)
        return 0;
    }
    if (!sSim.restart || sSim.endTick < 0 || PcRaceTick() <= sSim.endTick)
        return 0;                               // R + 1 runs first
    if (sCfg.sessionEnd >= 0) {
        EndByHost(game->AI, sCfg.endWhy);       // the host's end, due later: now
        return 1;
    }
    const int confirmed = PcNetConfirmedTick();
    if (confirmed < sSim.endTick + 1) {
        if (!sCfg.waitLogged++)
            HostLog("match", "the restart at race tick %d: waiting for it to be confirmed (confirmed %d)",
                    sSim.endTick, confirmed);
        return 1;
    }
    const unsigned long long now = PlatNetNowNs();
    if (sCfg.restartCard != sCfg.restarts + 1) {
        sCfg.restartCard = sCfg.restarts + 1;   // (the card's state is this restart's)
        sCfg.restartNs = now;
        sCfg.restartOutNs = 0;
        sCfg.restartDone = 0;
        PcNetPauseForceClose("the restart");    // (a menu opened again since the Restart's Yes)
        HostLog("match", "the restart at race tick %d: the card, the restart under it", sSim.endTick);
    }
    const unsigned long long from = sCfg.restartAskNs && sCfg.restartAskNs < sCfg.restartNs ? sCfg.restartAskNs
                                                                                           : sCfg.restartNs;
    const int opaque = PcNetIsServer() || getenv("SSX3_DEDICATED") || MsSince(now, from) >= kRestartInMs;
    if (!sCfg.restartDone && opaque)
        AttemptRestart(game);                   // (the race goes back to its load: race_hold calls no more)
    return 1;
}

} // namespace

static void LogMatch(int race, bool soFar);

extern "C" int PcNetMatchHold(struct cGame* game)
{
    if (PcCtmEventOn())
        return PcCtmEventHold(game);            // round K3: a career event's next heat (pc/ctm/event.cpp)
    if (RestartHold(game))
        return 1;                               // round SR1: the restart's card, then the restart under it
    if (!sSim.on || sSim.endTick < 0 || sSim.heat >= sCfg.heats || !game || sSim.ended || sSim.restart)
        return 0;
    if (PcRaceTick() <= sSim.endTick)
        return 0;                                               // the heat's last tick (E + 1) runs first
    if (sCfg.sessionEnd >= 0) {
        EndByHost(game->AI, sCfg.endWhy);                       // the host's end, due later: between heats, now
        return 1;
    }
    const int confirmed = PcNetConfirmedTick();
    if (confirmed < sSim.endTick + 1) {
        if (!sCfg.waitLogged++)
            HostLog("match", "heat %d over at race tick %d: waiting for it to be confirmed (confirmed %d)", sSim.heat,
                    sSim.endTick, confirmed);
        return 1;
    }
    const unsigned long long now = PlatNetNowNs();
    if (!sCfg.cardNs) {
        int place[kRiders];
        Totals(Riders(game->AI), place);                        // the standings the card shows
        LogMatch(PcRaceNumber(), true);                         // round DR2: for the hub, should this server not end
        sCfg.cardNs = now;
        sCfg.outNs = 0;
        sCfg.cardStatus = -1;
        sCfg.standings = 0;
        sCfg.nextShown = -1;
        PcRaceHeatEndSign(game);                                // the finish line's Loading sign down
        sCfg.stTried = 0;
        sCfg.stUpdates = 0;
        sCfg.stFocused = 0;
        sCfg.stFocusAt = 0;
        sCfg.restarted = 0;
        sCfg.revealNs = 0;
        sCfg.present = 0;
        if (sCfg.trans) {
            // round HS: the scene runs on (presentation ticks from a kept state) on a client that renders
            sCfg.present = !PcNetIsServer() && !getenv("SSX3_DEDICATED") && PcRollbackPresentBegin(game);
            sCfg.presentAi = game->AI ? game->AI->AITick : 0;
            HostLog("match", "heat %d of %d over (race tick %d): the scene %s for %d ms, then the heat standings over "
                    "a fade to black (%d ms), the restart under it; the next heat at least %d ms from now", sSim.heat,
                    sCfg.heats, sSim.endTick, sCfg.present ? "runs on" : "holds", sCfg.sceneMs, kBlackInMs,
                    sCfg.cardMs);
            return TransitionFrame(game, now);
        }
        if (sCfg.standingsMs)
            HostLog("match", "heat %d of %d over (race tick %d): the heat standings for %d ms, then the card (at "
                    "least %d ms from now in all); the restart under it in %d ms", sSim.heat, sCfg.heats,
                    sSim.endTick, sCfg.standingsMs, sCfg.cardMs, sCfg.standingsMs + kCardInMs);
        else
            HostLog("match", "heat %d of %d over (race tick %d): the card, at least %d ms; the restart under it in "
                    "%d ms", sSim.heat, sCfg.heats, sSim.endTick, sCfg.cardMs, kCardInMs);
        StandingsOpen(game);                                    // round HR: the career's heat standings
    }
    if (sCfg.trans)
        return TransitionFrame(game, now);                      // round HS
    if (now - sCfg.cardNs < (unsigned long long)(sCfg.standingsMs + kCardInMs) * 1000000ull) {
        StandingsFrame(game, now);                              // round HR: the standings, then the card's fade in
        return 1;                                               // the card fades in over the finish's picture
    }
    StandingsClose(game);
    HeatRestart(game);
    return 1;
}

extern "C" unsigned long long PcNetMatchCardDueNs(void)
{
    if (PcCtmEventOn())
        return PcCtmEventCardDueNs();
    if (sSim.on && sCfg.restartNs && !sCfg.restartOutNs && !sSim.ended)
        return sCfg.restartNs + (unsigned long long)kRestartCardMs * 1000000ull;  // round SR1: the restart's card
    return sSim.on && sCfg.cardNs && !sSim.ended ? sCfg.cardNs + (unsigned long long)sCfg.cardMs * 1000000ull : 0;
}

extern "C" int PcNetMatchCardShown(void)
{
    return (sCfg.cardNs != 0 || RestartCardUp()) && sSim.on && !sSim.ended && PcRaceActive();
}

extern "C" int PcNetMatchHeatBase(void)
{
    if (PcCtmEventOn())
        return PcCtmEventHeatBase();
    return sSim.on ? sSim.base : 0;     // (0 in the first attempt's first heat; round SR1: a restart's heat 1 too)
}

extern "C" int PcNetMatchBetweenHeats(void)
{
    if (PcCtmEventOn())
        return PcCtmEventBetweenHeats();
    return sSim.on && sSim.endTick >= 0 && (sSim.heat < sCfg.heats || sSim.restart) && !sSim.ended
           && PcRaceActive() && PcRaceTick() > sSim.endTick;   // (round SR1: a restart's gap too)
}

extern "C" int PcNetMatchLockFrom(void)
{
    if (PcCtmEventOn())
        return PcCtmEventLockFrom();
    if (sSim.on && !sSim.ended && (sSim.restart || sCfg.restartAt >= 0))
        return sSim.restart ? sSim.endTick : sCfg.restartAt;   // round SR1: R and R + 1 confirmed only
    return sSim.on && sSim.endTick >= 0 && sSim.heat < sCfg.heats && !sSim.ended ? sSim.endTick + 1 : -1;
}

extern "C" int PcNetMatchNextHeat(void)
{
    if (PcCtmEventOn())
        return PcCtmEventNextHeat();
    return sSim.on && PcRaceActive() ? sSim.stage : 0;    // round SR1: the stage (each heat start, restarts too)
}

extern "C" void PcNetMatchEndAt(int tick, const char* why)
{
    if (!PcRaceActive() || sSim.ended)
        return;
    snprintf(sCfg.endWhy, sizeof sCfg.endWhy, "%s", why ? why : "the host's end");
    if (!sSim.on) {                                             // (a race with no match lines: the end still holds)
        sSim.on = 1;
        sSim.heat = 1;
        sSim.endTick = -1;
    }
    if (tick < 0 || PcNetMatchBetweenHeats()) {
        EndByHost(Ai(), sCfg.endWhy);
        return;
    }
    if (sCfg.sessionEnd < 0 || tick < sCfg.sessionEnd) {
        sCfg.sessionEnd = tick;
        HostLog("match", "the host's end: the match ends at race tick %d (%s)", tick, sCfg.endWhy);
    }
}

extern "C" int PcNetMatchEnded(void)
{
    return sSim.ended;
}

extern "C" int PcNetMatchEndTick(void)
{
    return sCfg.sessionEnd >= 0 ? sCfg.sessionEnd : sCfg.endAt > 0 ? sCfg.endAt : -1;
}

// ---- the restart (round SR1) ------------------------------------------------------------------------------------

extern "C" int PcNetMatchStage(void)
{
    if (PcCtmEventOn())
        return PcCtmEventHeat();
    return PcRaceActive() ? (sSim.stage > 0 ? sSim.stage : sSim.heat) : 0;
}

extern "C" int PcNetMatchCanRestart(const char** why)
{
    const char* no = 0;
    const cGame* game = SSXApp ? SSXApp->Game : 0;
    if (!PcRaceActive())
        no = "no descriptor race";
    else if (!sCfg.solo)
        no = sCfg.humans != 1 ? "not a solo event (a restart vote is not built)" : "this event does not restart online";
    else if (!sSim.on)
        no = "no match state";
    else if (PcCtmOn())
        no = "a career's event";
    else if (sSim.ended)
        no = "the match has ended";
    else if (sCfg.restarts >= kPcMatchMaxRestarts)
        no = "the race's restarts are used up";
    else if (sCfg.restartAt >= 0 || sSim.restart)
        no = "a restart is under way";
    else if (sSim.endTick >= 0 || PcRaceTick() < 0 || !game || game->mCurrentStateID != kGFSM_Riding)
        no = "not riding (before the start, between heats or past the finish)";
    if (why)
        *why = no ? no : "allowed";
    return no == 0;
}

extern "C" int PcNetMatchRestartRow(void)
{
    return PcRaceActive() && sSim.on && sCfg.solo && !PcCtmOn() && sCfg.restarts < kPcMatchMaxRestarts;
}

extern "C" void PcNetMatchRestartAt(int tick, const char* why)
{
    if (!PcRaceActive() || sSim.ended || tick < 0 || tick == sCfg.restartAt)
        return;
    if (sCfg.restartAt >= 0 || sSim.restart) {
        HostLog("match", "a restart at race tick %d while one is under way (at %d): ignored", tick,
                sCfg.restartAt >= 0 ? sCfg.restartAt : sSim.endTick);
        return;
    }
    if (!sSim.on) {                                             // (a server's grant follows its own rule: on)
        sSim.on = 1;
        sSim.heat = sSim.heat > 0 ? sSim.heat : 1;
        sSim.endTick = -1;
    }
    sCfg.restartAt = tick;
    HostLog("match", "restart %d decided (%s): the attempt ends at race tick %d (the race tick now %d)",
            sCfg.restarts + 1, why ? why : "the server's", tick, PcRaceTick());
}

extern "C" int PcNetMatchRestartPending(void)
{
    return sCfg.restartAt >= 0 ? sCfg.restartAt : sSim.restart ? sSim.endTick : -1;
}

extern "C" int PcNetMatchRestarts(void)
{
    return PcRaceActive() ? sCfg.restarts : 0;
}

extern "C" void PcNetMatchRestartAsked(void)
{
    sCfg.restartAskNs = PlatNetNowNs();
    sCfg.restartOutNs = 0;
}

extern "C" int PcNetMatchSlotTotal(int slot, int* score, int* finished)
{
    cAI* ai = Ai();
    if (!sSim.on || sCfg.heats < 2 || sSim.heat < sCfg.heats || !ai || slot < 0
        || slot >= ai->NumberOfPlayersAllocated)
        return 0;                                               // (a heat before the last: the heat's own result)
    if (sSim.recorded < sSim.heat)
        Record(ai, sSim.heat - 1);                              // the last heat's results, as the game has them now
    const cRider* r = ai->Players[slot];
    int place[kRiders];
    Totals(Riders(ai), place);
    *score = sSim.total[r->mAIIndex];
    *finished = sSim.fin[r->mAIIndex] > 0;
    return 1;
}

extern "C" int PcNetMatchLiveScore(int rider, int heatScore)
{
    if (!sSim.on || !sCfg.trick || sCfg.heats < 2 || rider < 0 || rider >= kRiders)
        return heatScore;
    int best = heatScore, total = heatScore;
    for (int h = 0; h < sSim.heat - 1 && h < sSim.recorded; h++) {     // the heats before this one
        const HeatRes& x = sSim.res[h][rider];
        if (x.dnf)
            continue;
        total += x.score;
        best = x.score > best ? x.score : best;
    }
    return sCfg.m.heatScore == kPcMatchTotal ? total : best;
}

// ---- the results ------------------------------------------------------------------------------------------------

/**
 * net_results_rows (cOVState_FINAL_STANDINGS::onGainTransition, before its rows are filled): a match's last heat
 * puts its standings into the game's tables again (the post-race replay may have put a frame's tables back). Round
 * RS (fork issue #10): a Jam's or a 3-6 rider trick event's results list every rider (pc/net/format.cpp).
 * @param count the rows the screen lists
 */
extern "C" void PcHook_net_results_rows(int* count)
{
    PcNetFormatResultsRows(count);
    cAI* ai = Ai();
    if (!sSim.on || !sSim.standings || !ai)
        return;
    Standings(ai);
}

extern "C" int PcNetMatchResultsScreen(struct cUIState* state)
{
    cAI* ai = Ai();
    if (!sSim.on || !sSim.standings || !ai || !state)
        return 0;
    const cUIState* st = state;
    char buf[32], text[32];
    for (int i = 0; i < Riders(ai); i++) {
        const int r = cGameModeMan_iCharRank[i];
        snprintf(buf, sizeof buf, str_timePointspct_d, i + 1);
        cUIThing* t = st->mpScreen ? cUIScreen_getObjectByHashName(st->mpScreen, GetHashValue32(buf)) : 0;
        if (!t || r < 0 || r >= kRiders)
            continue;
        TotalText(r, text, sizeof text);
        if (cGameModeMan::bDidNotFinish[r] && !sCfg.trick && sCfg.m.raceScore == kPcMatchTime)
            snprintf(text, sizeof text, "DNF");
        ((cUIText*)t)->setAsciiString(text);
    }
    HostLog("match", "results: the match's standings over %d heats", sSim.recorded);
    return 0;                                                   // (the medals: the caller's rule, on these places)
}

/** The match's line: its rules, and each rider's place, total and heats, at its end or (@p soFar) after a heat. */
static void LogMatch(int race, bool soFar)
{
    cAI* ai = Ai();
    if (!sSim.on || !ai || (sCfg.heats < 2 && !sSim.ended))
        return;
    int place[kRiders];
    const int n = Riders(ai);
    Totals(n, place);
    char line[900];
    int k = 0;
    for (int r = 0; r < n && k < (int)sizeof line - 120; r++) {
        char name[24];
        RiderName(ai, r, name, sizeof name);
        k += snprintf(line + k, sizeof line - (size_t)k, "; %d: place %d, total %d, finished %d, heats", r,
                      place[r] + 1, sSim.total[r], sSim.fin[r]);
        for (int h = 0; h < sSim.recorded && k < (int)sizeof line - 40; h++)
            k += snprintf(line + k, sizeof line - (size_t)k, " %d/%d/%d", sSim.res[h][r].place + 1,
                          sSim.res[h][r].score, sSim.res[h][r].dnf);
    }
    HostLog("race", "race %d match%s: heats %d, played %d, scoring %s, contact %d, ended %s%s", race,
            soFar ? " so far" : "", sCfg.heats, sSim.recorded,
            sCfg.trick ? (sCfg.m.heatScore == kPcMatchTotal ? "total" : "best")
            : (sCfg.m.raceScore == kPcMatchTime ? "time" : "points"), sCfg.contact,
            sSim.ended ? "by the host" : soFar ? "not yet" : "complete", line);
}

extern "C" void PcNetMatchLogResults(int race)
{
    LogMatch(race, false);
}

namespace {

/** "1ST", "2ND", "3RD", "4TH" .. for place @p p (0-based). */
const char* PlaceText(int p)
{
    static const char* const kPlace[kRiders] = {"1ST", "2ND", "3RD", "4TH", "5TH", "6TH"};
    return p >= 0 && p < kRiders ? kPlace[p] : "-";
}

/** @p v with thousands separators ("873,386"). */
void Grouped(int v, char* buf, int size)
{
    char raw[16];
    snprintf(raw, sizeof raw, "%d", v < 0 ? -v : v);
    const int n = (int)strlen(raw);
    int k = 0;
    if (v < 0 && k < size - 1)
        buf[k++] = '-';
    for (int i = 0; i < n && k < size - 1; i++) {
        if (i && (n - i) % 3 == 0 && k < size - 1)
            buf[k++] = ',';
        buf[k++] = raw[i];
    }
    buf[k] = 0;
}

/** A time in 1/60 s as "1:23.45". */
void TimeText(int v, char* buf, int size)
{
    const int cs = v * 100 / 60;
    snprintf(buf, (size_t)size, "%d:%02d.%02d", cs / 6000, cs / 100 % 60, cs % 100);
}

/** Rider @p r's result in heat @p h (0-based) for the card: a time, a score, or DNF. */
void HeatText(int h, int r, char* buf, int size)
{
    const HeatRes& x = sSim.res[h][r];
    if (x.dnf)
        snprintf(buf, (size_t)size, "DNF");
    else if (!sCfg.trick)
        TimeText(x.score, buf, size);
    else
        Grouped(x.score, buf, size);
}

/** The match's total of rider @p r for the card: points, a total time (DNF: a heat missed), a best or total score. */
void CardTotal(int r, char* buf, int size)
{
    if (!sCfg.trick && sCfg.m.raceScore == kPcMatchTime && sSim.fin[r] < sSim.recorded)
        snprintf(buf, (size_t)size, "DNF");
    else if (!sCfg.trick && sCfg.m.raceScore == kPcMatchTime)
        TimeText(sSim.total[r], buf, size);
    else if (!sCfg.trick)
        snprintf(buf, (size_t)size, "%d PTS", sSim.total[r]);
    else
        Grouped(sSim.total[r], buf, size);
}

/**
 * Whole milliseconds from @p t to @p now (0 if @p now is not later), in integer arithmetic: a 64-bit count converted
 * straight to float or double goes through the x87 unit on i386, which the determinism audit forbids in pc/ code.
 */
int MsSince(unsigned long long now, unsigned long long t)
{
    if (now <= t)
        return 0;
    const unsigned long long ms = (now - t) / 1000000ull;
    return ms > 0x7fffffffull ? 0x7fffffff : (int)ms;
}

/**
 * The card's alpha now (0 when it is not shown): it fades in from its start, stays while the heat that ended is
 * over and the next is loading or at its barrier, and fades out from the next heat's first race frame (its
 * countdown). @p over receives 1 when the card is done (faded out), so its state can go.
 */
float CardAlpha(unsigned long long now, int* over)
{
    *over = 0;
    if (!sCfg.cardNs)
        return 0.0f;
    const unsigned long long from = sCfg.cardNs + (unsigned long long)sCfg.standingsMs * 1000000ull;
    const float in = (float)MsSince(now, from) / (float)kCardInMs;  // round HR: after the heat standings
    float a = in < 1.0f ? in : 1.0f;
    const int running = PcRaceTick() >= 0 && sSim.endTick < 0;  // the next heat's countdown or race
    if (running && !sCfg.outNs)
        sCfg.outNs = now;
    if (sCfg.outNs) {
        const float out = 1.0f - (float)MsSince(now, sCfg.outNs) / (float)kCardOutMs;
        if (out <= 0.0f) {
            *over = 1;
            return 0.0f;
        }
        a = a < out ? a : out;
    }
    return a;
}

} // namespace

namespace {

/**
 * Round HS: the transition's black now (0 .. 1): the scene fades to it from H + sceneMs over kBlackInMs, it stays
 * through the restart, the load and the wait, and the next heat's start fades in from it at the barrier
 * (kRevealDelayMs after its first frame; at once when the START comes first). The START (the countdown's first frame)
 * closes the standings. @p over receives 1 when all is done.
 */
float TransitionBlack(unsigned long long now, int* over)
{
    *over = 0;
    const int ms = MsSince(now, sCfg.cardNs);
    if (!sCfg.restarted)
        return ms < sCfg.sceneMs ? 0.0f : ms >= sCfg.sceneMs + kBlackInMs ? 1.0f
                                                                          : (float)(ms - sCfg.sceneMs) / kBlackInMs;
    const int running = PcRaceTick() >= 0 && sSim.endTick < 0;  // the next heat's countdown (the server's START)
    if (running && sCfg.standings) {
        StandingsClose(0);
        HostLog("match", "heat %d: its countdown begins (%.1f s after the last heat's end): the standings close",
                sSim.heat, ms / 1000.0);
    }
    if (!sCfg.revealNs && (running || PcRaceAtBarrier())) {
        sCfg.revealNs = now + (running ? 0ull : (unsigned long long)kRevealDelayMs * 1000000ull);
        HostLog("match", "heat %d: %s: its start fades in from black (%.1f s after the last heat's end)", sSim.heat,
                running ? "its countdown" : "at its barrier", ms / 1000.0);
    }
    if (!sCfg.revealNs || now < sCfg.revealNs)
        return 1.0f;
    const float a = 1.0f - (float)MsSince(now, sCfg.revealNs) / kBlackOutMs;
    if (a > 0.0f)
        return a;
    *over = running;
    return 0.0f;
}

} // namespace

namespace {

/**
 * Round SR1: the restart card's alpha now (0: not shown). It fades in from the Restart's Yes on the asking client
 * (the request's round trip and the attempt's last half second under it) or from the attempt's end, stays through
 * the restart, its load and the barrier, and fades out as the next attempt's countdown begins; an ask the server did
 * not grant within kRestartAskMs fades out again. @p over receives 1 when it is done (its state can go).
 */
float RestartAlpha(unsigned long long now, int* over)
{
    *over = 0;
    const unsigned long long ask = sCfg.restartAskNs, at = sCfg.restartNs;
    if (!ask && !at)
        return 0.0f;
    const unsigned long long from = ask && (!at || ask < at) ? ask : at;
    const float in = (float)MsSince(now, from) / (float)kRestartInMs;
    float a = in < 1.0f ? in : 1.0f;
    const int refused = !at && sCfg.restartAt < 0 && !sSim.restart && MsSince(now, ask) > kRestartAskMs;
    if (!sCfg.restartOutNs && refused) {        // (a granted one's fade out: the next attempt's first tick, TickEnd)
        sCfg.restartOutNs = now;
        HostLog("match", "the Restart was not granted in %d ms: the card goes", kRestartAskMs);
    }
    if (sCfg.restartOutNs) {
        const float out = 1.0f - (float)MsSince(now, sCfg.restartOutNs) / (float)kRestartOutMs;
        if (out <= 0.0f) {
            *over = 1;
            return 0.0f;
        }
        a = a < out ? a : out;
    }
    return a;
}

bool RestartCardUp()
{
    return sCfg.restartAskNs || sCfg.restartNs;
}

/** Round SR1: the restart card (a dark backdrop over the whole picture, "RESTARTING"). @return 1 when it drew */
int RestartCardFrame(struct cGame* game)
{
    if (!sCfg.restartAskNs && !sCfg.restartNs)
        return 0;
    int over = 0;
    const unsigned long long now = PlatNetNowNs();
    const float alpha = RestartAlpha(now, &over);
    if (over || sSim.ended || !PcRaceActive() || PcRaceFinished()) {
        if (sCfg.restartNs && !sSim.ended && PcRaceActive())
            HostLog("match", "restart %d: the card is gone (%.1f s shown); attempt %d's countdown runs", sCfg.restarts,
                    MsSince(now, sCfg.restartNs) / 1000.0, sSim.attempt);
        sCfg.restartAskNs = sCfg.restartNs = 0;
        return 0;
    }
    static int hud;
    if (!hud)
        hud = GetHashValue32("hud");
    cOVStateHUD1P* h = game && game->UI ? (cOVStateHUD1P*)game->UI->mStateStack.findState(hud) : 0;
    if (!h || alpha <= 0.0f || !PcNetCardBegin(h))
        return 1;
    const float back[4] = {alpha, 0.01f, 0.02f, 0.06f};         // (the heat card's backdrop and title)
    const float gold[4] = {alpha, 1.0f, 0.75f, 0.2f};
    PcNetCardQuad(h, 0.0f, -16.0f, 640.0f, 512.0f, back);      // (past the 448 lines' layout at both ends)
    PcNetCardText(h, 0, "RESTARTING", 320.0f, 214.0f, 0, 1.1f, gold);
    PcNetCardEnd();
    return 1;
}

} // namespace

extern "C" void PcNetMatchRenderTop(struct cGame* game)
{
    if (RestartCardFrame(game))
        return;                                                 // round SR1: the restart's card
    if (!sCfg.cardNs)
        return;
    int over = 0;
    const unsigned long long now = PlatNetNowNs();
    if (sCfg.trans) {                                           // round HS: the black under the standings
        const float black = TransitionBlack(now, &over);
        sCfg.black = black;
        if (over || sSim.ended || !PcRaceActive() || PcRaceFinished()) {
            sCfg.black = 0.0f;
            if (!sSim.ended && PcRaceActive())
                HostLog("match", "heat %d: the transition is over (%.1f s); the heat's countdown runs", sSim.heat,
                        MsSince(now, sCfg.cardNs) / 1000.0);
            if (sCfg.standings)
                StandingsClose(0);
            sCfg.cardNs = 0;
            return;
        }
        static int hudHash;
        if (!hudHash)
            hudHash = GetHashValue32("hud");
        cOVStateHUD1P* hud = game && game->UI ? (cOVStateHUD1P*)game->UI->mStateStack.findState(hudHash) : 0;
        if (black > 0.0f && hud && PcNetCardBegin(hud)) {
            const float fill[4] = {black, 0.0f, 0.0f, 0.0f};
            PcNetCardUnderFill(hud, fill);
            PcNetCardEnd();
        }
        return;
    }
    const float alpha = CardAlpha(now, &over);
    if (over || sSim.ended || !PcRaceActive() || PcRaceFinished()) {
        if (!sSim.ended && PcRaceActive())
            HostLog("match", "heat %d: the card is gone (%.1f s shown); the heat's countdown runs", sSim.heat,
                    MsSince(now, sCfg.cardNs) / 1000.0);
        sCfg.cardNs = 0;
        return;
    }
    cAI* ai = game ? game->AI : 0;
    static int hud;
    if (!hud)
        hud = GetHashValue32("hud");
    cOVStateHUD1P* h = game && game->UI ? (cOVStateHUD1P*)game->UI->mStateStack.findState(hud) : 0;
    if (!ai || !h || alpha <= 0.0f || !PcNetCardBegin(h))
        return;
    // the foot: the next heat, then what it waits for (logged once a state)
    const int done = sSim.recorded;                             // the heat the card is for (1-based)
    const int next = done + 1;
    const int due = now >= sCfg.cardNs + (unsigned long long)sCfg.cardMs * 1000000ull;
    const int status = sSim.endTick >= 0 || (PcRaceTick() < 0 && !PcRaceAtBarrier()) ? 0 : PcRaceAtBarrier() ?
                       (due ? 2 : 1) : 3;
    static const char* const kStatus[4] = {"LOADING...", "GET READY", "WAITING FOR PLAYERS", "STARTING"};
    if (status != sCfg.cardStatus) {
        sCfg.cardStatus = status;
        HostLog("match", "the card: heat %d of %d's standings, next heat %d: %s (%.1f s)", done, sCfg.heats, next,
                kStatus[status], MsSince(now, sCfg.cardNs) / 1000.0);
    }
    const float white[4] = {alpha, 1.0f, 1.0f, 1.0f};
    const float grey[4] = {alpha * 0.85f, 0.72f, 0.78f, 0.9f};
    const float gold[4] = {alpha, 1.0f, 0.75f, 0.2f};
    const float yellow[4] = {alpha, 1.0f, 0.95f, 0.3f};
    // the backdrop (screen-wide: the whole picture; opaque once faded in, so the restart under it is not seen), the
    // panel and its rules
    const float back[4] = {alpha, 0.01f, 0.02f, 0.06f};
    PcNetCardQuad(h, 0.0f, -16.0f, 640.0f, 512.0f, back);      // (past the 448 lines' layout at both ends)
    char text[48];
    if (sCfg.standingsMs) {
        // round HR: the standings were the career's screen; the card says which heat comes and what it waits for
        if (next == sCfg.heats)
            snprintf(text, sizeof text, "FINAL HEAT");
        else
            snprintf(text, sizeof text, "HEAT %d OF %d", next, sCfg.heats);
        PcNetCardText(h, 0, text, 320.0f, 214.0f, 0, 1.1f, gold);
        if (status != 3)                                        // (fading out: the countdown speaks for itself)
            PcNetCardText(h, 1, kStatus[status], 320.0f, 258.0f, 0, 0.5f, grey);
        PcNetCardEnd();
        return;
    }
    const int n = Riders(ai);
    const float rowH = 30.0f, top = 206.0f, panelX = 110.0f, panelW = 420.0f;
    const float panelY = top - 34.0f, panelH = rowH * (float)n + 38.0f;
    const float panel[4] = {alpha * 0.6f, 0.06f, 0.14f, 0.26f};
    const float rule[4] = {alpha * 0.9f, 1.0f, 0.75f, 0.2f};
    PcNetCardQuad(h, panelX, panelY, panelW, panelH, panel);
    PcNetCardQuad(h, panelX, panelY, panelW, 2.0f, rule);
    PcNetCardQuad(h, panelX, panelY + panelH - 2.0f, panelW, 2.0f, rule);
    // the title and the columns' heads
    snprintf(text, sizeof text, "HEAT %d OF %d", done, sCfg.heats);
    PcNetCardText(h, 0, text, 320.0f, 120.0f, 0, 1.1f, gold);
    PcNetCardText(h, 1, "STANDINGS", 320.0f, 150.0f, 0, 0.5f, grey);
    const float xPlace = panelX + 18.0f, xName = panelX + 82.0f, xHeat = panelX + 306.0f, xTotal = panelX + 402.0f;
    snprintf(text, sizeof text, "HEAT %d", done);
    PcNetCardText(h, 1, text, xHeat, top - 18.0f, 1, 0.4f, grey);
    PcNetCardText(h, 1, sCfg.trick && sCfg.m.heatScore != kPcMatchTotal ? "BEST" : "TOTAL", xTotal, top - 18.0f, 1,
                  0.4f, grey);
    // the rows, by the match's places so far (the local rider in yellow)
    int place[kRiders];
    Totals(n, place);
    for (int p = 0; p < n; p++) {
        for (int r = 0; r < n; r++) {
            if (place[r] != p)
                continue;
            const float y = top + 8.0f + rowH * (float)p;
            const int k = SlotOfRider(ai, r);
            const float* c = k >= 0 && k == PcRaceOwnSlot() ? yellow : white;
            char name[24], heat[24], total[24];
            RiderName(ai, r, name, sizeof name);
            for (int i = 0; name[i]; i++)
                name[i] = name[i] >= 'a' && name[i] <= 'z' ? (char)(name[i] - 32) : name[i];   // the big font's
            HeatText(done - 1, r, heat, sizeof heat);
            CardTotal(r, total, sizeof total);
            PcNetCardText(h, 0, PlaceText(p), xPlace, y, -1, 0.55f, c);
            PcNetCardText(h, 0, name, xName, y, -1, 0.55f, c);
            PcNetCardText(h, 0, heat, xHeat, y, 1, 0.55f, c);
            PcNetCardText(h, 0, total, xTotal, y, 1, 0.55f, c);
        }
    }
    // the foot
    if (next == sCfg.heats)
        snprintf(text, sizeof text, "NEXT: THE FINAL HEAT");
    else
        snprintf(text, sizeof text, "NEXT: HEAT %d OF %d", next, sCfg.heats);
    const float footY = panelY + panelH + 28.0f;
    PcNetCardText(h, 0, text, 320.0f, footY, 0, 0.55f, white);
    if (status != 3)                                            // (fading out: the countdown speaks for itself)
        PcNetCardText(h, 1, kStatus[status], 320.0f, footY + 28.0f, 0, 0.5f, grey);
    PcNetCardEnd();
}

extern "C" void PcNetMatchRollRange(unsigned int* lo, unsigned int* hi)
{
    *lo = (unsigned int)(size_t)&sSim;
    *hi = sSim.on ? *lo + (unsigned int)sizeof sSim : *lo;
}

// ---- the heat standings (round HR, fork issue #43; docs/online/HEATS_UI.md) ---------------------------------------

namespace {

/**
 * The table's columns online, by their heads (the layout's units, 640 x 480; the career's: the table at 110, Rank at
 * 93, the riders at 160, Heat 1 at 254, Heat 2 at 359, the total at 464, the panel's inner edge near 580): Rank 12
 * and the riders 15 to the left, the heats and the total to the right, so a name gets about 12 letters' room (145 to
 * 298), the heat columns are 90 apart (a time, "3:00.03", is 75 wide) and the total ("10:31.45" at most, 88) ends by
 * 566. Kept relative to the table's group (the heads' columns' parent), so they move with the panel.
 */
const char* const kColumnHead[5] = {"rank", "riders", "heat1", "heat2", "total"};
const float kTableX = 110.0f;
const float kColumnX[5] = {81.0f, 145.0f, 298.0f, 388.0f, 478.0f};
/** The menu's button picture: an icon (cUIIcon::getType 0x11) at most this far left of, and level with, its row. */
const float kButtonReach = 40.0f;

/**
 * A name's room in the standings' rows, in the font's extent units (cUIText::getTextExtent; about 1.5 to the layout's
 * unit, measured: "PlayerOne" is 165 wide, 108 units on the screen): from the riders' column to the first heat's
 * (kColumnX), less a small gap, about 12 letters. A constant: the objects' places are not set yet when the screen is
 * filled, and the layout scales as a whole, so the room is the same at every window size.
 */
const float kNameRoom = 220.0f;

/** The text object @p name of @p state's screen, or null (also when it is not a text). */
cUIText* StText(cUIState* state, const char* name)
{
    cUIThing* t = state && state->mpScreen ? cUIScreen_getObjectByHashName(state->mpScreen, GetHashValue32(name)) : 0;
    return t && t->getType() == kUIText ? (cUIText*)t : 0;
}

void StAscii(cUIState* state, const char* name, const char* text)
{
    if (cUIText* t = StText(state, name))
        t->setAsciiString(text);
}

/** Row @p row's object of pattern @p fmt ("rider_%d", "run_1.%d", ...) shown with @p text, or hidden (null). */
void StCell(cUIState* state, const char* fmt, int row, const char* text)
{
    char name[32];
    snprintf(name, sizeof name, fmt, row);
    if (!text) {
        cUIState_hideObjSafe(state, name);
        return;
    }
    cUIState_showObjSafe(state, name);
    StAscii(state, name, text);
}

/**
 * Row @p row's name @p full fitted to its column (the career's names are a character's, up to seven letters; a
 * player's may be 16): cut with ".." while the font's extent of it is past kNameRoom.
 */
void StFitName(cUIState* state, int row, const char* full)
{
    char name[32];
    snprintf(name, sizeof name, str_rider_pct_d, row);
    cUIText* t = StText(state, name);
    if (!t)
        return;
    t3Vector ext;
    t->getTextExtent(&ext);
    const float first = ext.x;
    if (ext.x <= kNameRoom)
        return;
    char cut[40];
    snprintf(cut, sizeof cut, "%s", full);
    for (int len = (int)strlen(full) - 1; len > 0 && ext.x > kNameRoom; len--) {
        snprintf(cut, sizeof cut, "%.*s..", len, full);
        t->setAsciiString(cut);
        t->getTextExtent(&ext);
    }
    HostLog("match", "the heat standings: row %d's name (%.0f wide, the room %.0f) cut to \"%s\"", row, first,
            kNameRoom, cut);
}

/** A rider's cell for heat @p h (0-based): a trick event's score, a points race's points, a time race's time. */
void StHeat(int h, int r, char* buf, int size)
{
    const HeatRes& x = sSim.res[h][r];
    if (x.dnf)
        snprintf(buf, (size_t)size, "DNF");
    else if (sCfg.trick)
        snprintf(buf, (size_t)size, "%d", x.score);             // (the career's form: no separators)
    else if (sCfg.m.raceScore == kPcMatchTime)
        TimeText(x.score, buf, size);
    else
        snprintf(buf, (size_t)size, "%d", x.place >= 0 && x.place < kRiders ? kPlacePoints[x.place] : 0);
}

/** A rider's total cell: the best or total score, the points, the total time (DNF: a heat not finished). */
void StTotal(int r, char* buf, int size)
{
    if (!sCfg.trick && sCfg.m.raceScore == kPcMatchTime && sSim.fin[r] < sSim.recorded)
        snprintf(buf, (size_t)size, "DNF");
    else if (!sCfg.trick && sCfg.m.raceScore == kPcMatchTime)
        TimeText(sSim.total[r], buf, size);
    else
        snprintf(buf, (size_t)size, "%d", sSim.total[r]);
}

/** The total column's head: "Best", "Total" or "Points". */
const char* StTotalHead(void)
{
    if (sCfg.trick)
        return sCfg.m.heatScore == kPcMatchTotal ? "Total" : "Best";
    return sCfg.m.raceScore == kPcMatchTime ? "Total" : "Points";
}

/** The local rider's index, or -1 (a spectator, the server). */
int LocalRider(const cAI* ai)
{
    const int k = PcRaceOwnSlot();      // round SV1: none for a spectator
    return ai && k >= 0 && k < sCfg.humans && k < ai->NumberOfPlayersAllocated && ai->Players[k]
           ? ai->Players[k]->mAIIndex : -1;
}

/** A rider's name on the standings: a player's name; a computer rider's the game's short name ("Mac"). */
void StName(const cAI* ai, int r, char* buf, int size)
{
    if (SlotOfRider(ai, r) >= 0) {
        RiderName(ai, r, buf, size);
        return;
    }
    cGameModeMan* gm = SSXApp ? SSXApp->GameModeMan : 0;
    const char* n = gm ? cBECharacterInterface_getShortNameByCharacter(cBE_getInterface_Fv(cBE_getBE(), 2),
                                                                       gm->iCharacters[r], gm->iCheatCharacters[r])
                       : 0;
    if (n && n[0])
        snprintf(buf, (size_t)size, "%s", n);
    else
        RiderName(ai, r, buf, size);
}

/** "<location> - <event>", as the career's line (the game's location name and event word). */
void StEventLine(cUIState* state)
{
    static const char* const kEvent[4] = {"kT_cmnRaceCaps", "kT_cmnSlopeCaps", "kT_cmnBigAirCaps", "kT_cmnPipeCaps"};
    cUIText* t = StText(state, str_track_event);
    if (!t)
        return;
    const int mode = cBENewRaceInterface_newRace.cGameMode;
    const char* loc = cBENewRaceInterface_getLocationName1(cBE_getInterface_Fv(cBE_getBE(), 0));
    cUILocaleInterface* li = state->mpEngine ? state->mpEngine->mpLocaleInterface : 0;
    const unsigned short* ev = li && mode >= 0 && mode < 4
                               ? li->getStringByHash((unsigned int)GetHashValue32(kEvent[mode])) : 0;
    unsigned short line[96];
    int n = 0;
    for (int i = 0; loc && loc[i] && n < 60; i++)
        line[n++] = (unsigned short)(unsigned char)loc[i];
    const char* sep = mode == kGAMEMODE_PNTSCHALLENGE ? " - Jam" : ev && ev[0] && ev[0] != ' ' ? " - " : "";
    for (int i = 0; sep[i] && n < 70; i++)
        line[n++] = (unsigned short)sep[i];
    for (int i = 0; mode != kGAMEMODE_PNTSCHALLENGE && *sep && ev && ev[i] && n < 94; i++)
        line[n++] = ev[i];
    line[n] = 0;
    t->setUnicodeString(line);
}

/** The menu's first row: what comes next ("Next heat in 5", "Final heat in 5"); the other rows hidden. */
void StMenu(cUIState* state, int seconds)
{
    char text[48];
    const int next = sSim.recorded + 1;
    if (seconds > 0)
        snprintf(text, sizeof text, "%s heat in %d", next == sCfg.heats ? "Final" : "Next", seconds);
    else                                                        // round HS: due, a player still loads
        snprintf(text, sizeof text, "Waiting for players");
    for (int i = 0; i < 5; i++) {
        char name[16];
        snprintf(name, sizeof name, str_overlayOptpct_d, i);
        cUIThing* b = state->mpScreen ? cUIScreen_getObjectByHashName(state->mpScreen, GetHashValue32(name)) : 0;
        if (!b)
            continue;
        b->setStatic(1);                                        // nothing to choose: the server starts the heat
        b->mMiscData = 0;
        if (i == 0 && b->getType() == kUIText) {
            ((cUIText*)b)->setAsciiString(text);
            b->setVisible(1);
        } else {
            b->setVisible(0);
        }
    }
}

/** The overlay's state (ours: pushed by StandingsOpen), or null once it is gone. */
cUIState* sStState;
int sStHash;                    // round HS: its state's hash name (still on the stack: findState finds it). Round
                                // DT2: an overlay's is 0, so findState finds the stack's first state of hash 0: the
                                // next heat's pre-event overlay once pushed over the standings (PcNetMatchGapFrame
                                // then opens them again: the push has retired them, StandingsSettle)
cUIState* sStClosed;            // round DT2: the standings StandingsClose closed last (gone at the UI's next update;
                                // compared only, never read: PcNetMatchStandingsUp)

/**
 * The online layout of the career's table, after each UI update (its entrance may move any object): the rank and
 * riders' columns a little left and the heat and total columns further right (kColumnX), so that a player's name of
 * about 12 letters fits; the button picture beside the menu's row hidden (pressing does nothing).
 */
void StLayout(cUIState* state)
{
    cUIScreen* sc = state ? state->mpScreen : 0;
    cUIThing* rank = sc ? cUIScreen_getObjectByHashName(sc, GetHashValue32(kColumnHead[0])) : 0;
    cUIThing* table = rank && rank->mpParent ? rank->mpParent->mpParent : 0;
    if (!table)
        return;
    t3Vector from, at;
    table->getAbsPosition(&from);
    for (int k = 0; k < 5; k++) {
        cUIThing* head = cUIScreen_getObjectByHashName(sc, GetHashValue32(kColumnHead[k]));
        cUIThing* column = head ? head->mpParent : 0;           // the column's group: its head and its six cells
        if (!column)
            continue;
        head->getAbsPosition(&at);
        column->mPosition.x += kColumnX[k] - kTableX - (at.x - from.x);
    }
    char name[16];
    snprintf(name, sizeof name, str_overlayOptpct_d, 0);
    cUIThing* row = cUIScreen_getObjectByHashName(sc, GetHashValue32(name));
    if (!row || !sc->mpObjectBlock || !sc->mppObjectList)
        return;
    row->getAbsPosition(&from);
    for (unsigned i = 0; i < sc->mpObjectBlock->mNumObjects; i++) {  // the menu's button picture: an icon at its left
        cUIThing* t = sc->mppObjectList[i];
        if (!t || t->getType() != kUIIcon || !t->mAttr.isVisible())
            continue;
        t->getAbsPosition(&at);
        const float dy = at.y - from.y;
        if (at.x < from.x && at.x > from.x - kButtonReach && dy > -kButtonReach && dy < kButtonReach)
            t->setVisible(0);
    }
}

void StandingsOpen(cGame* game)
{
    sStClosed = 0;                                              // (round DT2: a gap's own close only)
    if (!sCfg.standingsMs || PcNetIsServer() || getenv("SSX3_DEDICATED") || !game || !game->UI || !game->AI
        || sSim.recorded < 1)
        return;
    cUIStateStack& stack = game->UI->mStateStack;
    if (cUIState* fin = (cUIState*)stack.findState(GetHashValue32("finishov"))) {
        fin->mAttrBits.mMode = 7;                               // the finish's panel goes, as purgeNormalStates
        fin->mAttrBits.mPendingDelete = 1;                      // removes a state (the UI's next update)
        fin->mAttrBits.mEnabled = 1;
    }
    sCfg.standings = 1;                                         // (before the push: its screen's hook reads it)
    cOVStateManager_triggerOverlay(kOVHeatStandings);
    sStState = (cUIState*)stack.getTopState();
    const cOVState* ov = (const cOVState*)sStState;
    if (!sStState || ov->mOVID != kOVHeatStandings) {
        HostLog("match", "the heat standings: not opened (the top state is not the overlay); the card alone");
        sStState = 0;
        sCfg.standings = 0;
        return;
    }
    sStHash = sStState->mHashName;
    cUIEngine_update(game->UI);                                 // its screen is built now (the hook fills it)
    sCfg.stUpdates++;
    StLayout(sStState);
}

void StandingsFrame(cGame* game, unsigned long long now)
{
    if (!sCfg.standings || !sStState || !game || !game->UI)
        return;
    const int ms = MsSince(now, sCfg.cardNs);
    if (ms >= sCfg.standingsMs)
        return;                                                 // the card fades in over it: held as it is
    const int left = (sCfg.standingsMs - ms + 999) / 1000;
    if (left != sCfg.nextShown) {
        sCfg.nextShown = left;
        StMenu(sStState, left);
    }
    cUIEngine_update(game->UI);                                 // the overlay's entrance and its row's pulse only
    StLayout(sStState);
}

void StandingsClose(cGame* game)
{
    (void)game;
    if (!sCfg.standings)
        return;
    if (sStState) {
        sStState->mAttrBits.mMode = 7;                          // gone at the UI's next update (the restart's load)
        sStState->mAttrBits.mPendingDelete = 1;
        sStState->mAttrBits.mEnabled = 1;
    }
    sStClosed = sStState;
    sStState = 0;
    sCfg.standings = 0;
    HostLog("match", "the heat standings closed under the card: the restart follows");
}

/**
 * Round BC1: the standings @p old, still on the UI's stack in their entrance under the next heat's pre-event overlay,
 * retired as the overlay's push retires them when they are in kUPDATE (cUIStateStack::pushSpecial). After a solo
 * Restart they were being created again there (mode 3), and stayed the current state: the pre-event and the standings
 * opened over it waited behind them for ever, without a screen (a null screen in StPulse: the client crashed at the
 * load of the heat after a restarted one).
 */
void StandingsRetire(cGame* game, cUIState* old)
{
    if (game->UI->mStateStack.getCurrentState() != old || old->mAttrBits.mMode >= cUIState::kUPDATE)
        return;
    HostLog("match", "heat %d's load: the old standings are still the UI's current state (mode %d): retired", sSim.heat,
            (int)old->mAttrBits.mMode);
    old->mAttrBits.mMode = cUIState::kLOSEFOCUS;
    old->mAttrBits.mPendingDelete = 1;
}

/**
 * The local rider's row and its latest heat pulse (the career pulses human 1's: its focus, below). Round BC1: not
 * before the state has its screen: the standings opened again at a heat's restart may still wait for theirs (after a
 * solo Restart in a match of 2 or more heats: the text fade read a null screen and the client crashed there).
 */
void StPulse(cUIState* state)
{
    cAI* ai = Ai();
    const int local = ai && state && state->mpScreen ? LocalRider(ai) : -1;
    if (local < 0)
        return;
    int place[kRiders];
    Totals(Riders(ai), place);
    char buf[32];
    snprintf(buf, sizeof buf, str_rider_pct_d, place[local] + 1);
    cOVState_triggerTextFade(state, buf, str_at_TextPulseWhiteOrange);
    snprintf(buf, sizeof buf, str_run_pct_d_pct_d, sSim.recorded < 2 ? 1 : 2, place[local] + 1);
    cOVState_triggerTextFade(state, buf, str_at_TextPulseWhiteOrange);
}

/**
 * Round HS: opens the standings again where the screen shows them already (the state put back after the scene's
 * run, which had none; or a restart that purged them), as they were: on screen they stay. Round HS2: as many UI
 * updates as they had had (their entrance where it was), the row's pulse begun at the update it first began (the
 * reopened state's own focus leaves it be: it came later, and the pulse jumped at the black), and silent (their
 * sound played once, at the first focus). The extra UI updates are UI only (the held game takes no tick).
 */
void StandingsRunIn(cGame* game)
{
    if (!sCfg.trans || !game || !game->UI || PcNetIsServer() || getenv("SSX3_DEDICATED"))
        return;
    const int had = sCfg.stUpdates, focused = sCfg.stFocused, focusAt = sCfg.stFocusAt;
    sCfg.standings = 0;
    sStState = 0;
    sCfg.stUpdates = 0;
    StandingsOpen(game);                                        // (its own update: the first)
    if (!sStState) {
        sCfg.stUpdates = had;
        return;
    }
    sCfg.nextShown = -1;
    if (focused && focusAt < 1)
        StPulse(sStState);
    while (sCfg.stUpdates < had) {
        if (focused && sCfg.stUpdates == focusAt)
            StPulse(sStState);
        cUIEngine_update(game->UI);
        sCfg.stUpdates++;
    }
    StLayout(sStState);
}

/**
 * Round DT2: the standings' entrance run to its end (their state in kUPDATE) before the next heat's restart. The
 * entrance takes about 30 UI updates, one a frame through the scene's fade to black (kBlackInMs). The restart's event
 * start pushes its pre-event overlay (cOVStateManager_triggerOverlay: cUIStateStack::pushSpecial), which retires the
 * current state only in kUPDATE: with fewer frames in that second (a client under about 30 fps, a long frame; round
 * DT's heat-2 video run, every held frame dumped) the standings were still entering (kGAINTRANSITION), stayed
 * current, the pre-event overlay waited behind them, the intro's skip ("next overlay") reached the standings and the
 * heat never left its pre-event (frames running, no ticks). UI only, as StandingsRunIn's (the held game takes no
 * tick); at 30 fps or more nothing is left to run.
 */
void StandingsSettle(cGame* game)
{
    int n = 0;
    while (sCfg.standings && sStState && game->UI && sStState->mAttrBits.mEnabled
           && sStState->mAttrBits.mMode < cUIState::kUPDATE && n < kStSettleUpdates) {
        cUIEngine_update(game->UI);
        sCfg.stUpdates++;
        n++;
    }
    if (!n)
        return;
    StLayout(sStState);
    HostLog("match", "heat %d: the standings' entrance ended before the restart (%d more UI updates; mode %d)",
            sSim.heat, n, sStState ? (int)sStState->mAttrBits.mMode : -1);
}

/** Round HS: the seconds to the next heat's start the standings' menu row says (0: it is due; waiting). */
int SecondsLeft(unsigned long long now)
{
    const unsigned long long due = sCfg.cardNs + (unsigned long long)sCfg.cardMs * 1000000ull;
    return now >= due ? 0 : (int)((due - now + 999999999ull) / 1000000000ull);
}

/**
 * Round HS (docs/online/MODES_ONLINE.md section 24), the held frames of a heat's end with the transition on, from
 * the hold's start H (the heat's confirmed end; every machine and the server keep the same times):
 *  - H .. H + sceneMs: the scene runs on, a presentation frame each (a client that renders and could keep the state:
 *    PcRollbackPresentBegin; otherwise the picture holds, as before);
 *  - from H + sceneMs: the career's heat standings come in and the scene fades to black under them (kBlackInMs);
 *  - once black: the kept state is put back (the presentation ticks dropped), the standings are opened again as
 *    they were, and the next heat restarts under the black (HeatRestart, as before). The load and the barrier follow
 *    with the standings up; the barrier fades the next heat's start in (PcNetMatchBarrierFrame, PcNetMatchRenderTop)
 *    and the server's START closes them (not before PcNetMatchCardDueNs, as before).
 * @return 1 to skip the frame (held), 0 to let it run (a presentation frame)
 */
int TransitionFrame(cGame* game, unsigned long long now)
{
    const int ms = MsSince(now, sCfg.cardNs);
    if (ms >= sCfg.sceneMs && !sCfg.stTried) {
        sCfg.stTried = 1;
        StandingsOpen(game);                                    // its entrance over the fading scene
    }
    if (sCfg.standings && sStState) {
        const int left = SecondsLeft(now);
        if (left != sCfg.nextShown) {
            sCfg.nextShown = left;
            StMenu(sStState, left);
        }
    }
    if (ms < sCfg.sceneMs + kBlackInMs) {
        // the finish line's flow stays (its own delay is 180 frames): a presentation frame runs, else the picture holds
        if (sCfg.present && game->AI && game->mCurrentStateID == kGFSM_Finishline
            && game->AI->AITick - sCfg.presentAi < kPresentTicks) {
            sCfg.stUpdates += sCfg.standings && sStState;       // (the frame's own UI update)
            return 0;
        }
        if (sCfg.standings && sStState) {
            cUIEngine_update(game->UI);                         // (held: the standings' entrance and pulse only)
            sCfg.stUpdates++;
            StLayout(sStState);
        }
        return 1;
    }
    if (sCfg.present) {
        if (!PcRollbackPresentEnd(game))
            return 1;                                           // the sound thread is busy: at the next frame
        sCfg.present = 0;
        if (sCfg.stTried)
            StandingsRunIn(game);                               // the state put back had none: as they were
    }
    HostLog("match", "heat %d of %d: the restart under the black (%.1f s after the heat's end); the standings stay",
            sSim.heat, sCfg.heats, ms / 1000.0);
    sCfg.restarted = 1;
    StandingsSettle(game);                                      // round DT2: not still entering at the restart
    HeatRestart(game);
    return 1;
}

} // namespace

/**
 * net_heat_standings (cOVState_HEAT_STANDINGS::onCreateScreen, its screens added): between a match's heats the
 * career's screen shows the match: "Heat h of N Standings", a row per rider in the match's places (its heats, the
 * total from heat 2 on), the local rider's place line, the menu's one row.
 * @return 1 (handled: the career's own filling skipped) for the standings this machine opened, else 0
 */
extern "C" int PcHook_net_heat_standings(struct cUIState* state)
{
    if (PcCtmStandScreen(state))
        return 1;                               // round DUOUI: a co-op career event's, by team (pc/ctm)
    cAI* ai = Ai();
    if (!sCfg.standings || !sSim.on || !ai || !state)
        return 0;
    const int n = Riders(ai), done = sSim.recorded;
    int place[kRiders];
    Totals(n, place);
    char text[48], name[32];
    StEventLine(state);
    snprintf(text, sizeof text, "Heat %d of %d Standings", done, sCfg.heats);
    StAscii(state, str_title_b, text);
    if (done >= 2) {
        cUIState_showObjSafe(state, str_total);
        StAscii(state, str_total, StTotalHead());
    } else {
        cUIState_hideObjSafe(state, str_total);                // the career's heat 1: no total yet
    }
    const int local = LocalRider(ai);
    char line[400];
    int k = 0;
    for (int p = 0; p < kRiders; p++) {
        int r = -1;
        for (int o = 0; o < n; o++)
            r = place[o] == p ? o : r;
        if (r < 0) {
            StCell(state, "rank_%d", p + 1, 0);
            StCell(state, str_rider_pct_d, p + 1, 0);
            StCell(state, str_run_1_pct_d, p + 1, 0);
            StCell(state, str_run_2_pct_d, p + 1, 0);
            StCell(state, str_total_pct_d, p + 1, 0);
            continue;
        }
        char heat1[24], heat2[24], total[24];
        StName(ai, r, name, sizeof name);
        StHeat(0, r, heat1, sizeof heat1);
        if (done >= 2)
            StHeat(1, r, heat2, sizeof heat2);
        else
            snprintf(heat2, sizeof heat2, "%s", str_dash_sp_dash_sp_dash);
        StTotal(r, total, sizeof total);
        StCell(state, str_rider_pct_d, p + 1, name);
        StFitName(state, p + 1, name);
        StCell(state, str_run_1_pct_d, p + 1, heat1);
        StCell(state, str_run_2_pct_d, p + 1, heat2);
        StCell(state, str_total_pct_d, p + 1, done >= 2 ? total : 0);
        if (k < (int)sizeof line - 80)
            k += snprintf(line + k, sizeof line - (size_t)k, "%s%d. rider %d%s: %s / %s / %s", p ? "; " : "",
                          p + 1, r, r == local ? " (local)" : "", heat1, heat2, done >= 2 ? total : "-");
    }
    for (int row = 1; row <= kRiders; row++) {                  // "You are currently in Nth place."
        snprintf(name, sizeof name, str_help_current0pct_d, row);
        if (local >= 0 && place[local] + 1 == row)
            cUIState_showObjSafe(state, name);
        else
            cUIState_hideObjSafe(state, name);
    }
    cUIState_hideObjSafe(state, str_help_advance);
    cUIState_hideObjSafe(state, str_help_sorry);
    sCfg.nextShown = (sCfg.standingsMs + 999) / 1000;
    StMenu(state, sCfg.nextShown);
    HostLog("match", "the heat standings (the career's screen): heat %d of %d, %s; %s", done, sCfg.heats,
            StTotalHead(), line);
    return 1;
}

/**
 * net_heat_standings_focus (cOVState_HEAT_STANDINGS::onGainFocus, after the base's): the local rider's row and its
 * latest heat pulse (the career pulses human 1's), the career's sound; round HS2: at the gap's first focus only.
 * @return 1 (handled) for the standings this machine opened, else 0
 */
extern "C" int PcHook_net_heat_standings_focus(struct cUIState* state)
{
    if (PcCtmStandFocus(state))
        return 1;
    cAI* ai = Ai();
    if (!sCfg.standings || !sSim.on || !ai || !state)
        return 0;
    if (sCfg.stFocused)
        return 1;                   // round HS2: once a gap (each reopening sounded it again, on top: the doubled,
    sCfg.stFocused = 1;             // louder sound at the black; and began the pulse again: StandingsRunIn)
    sCfg.stFocusAt = sCfg.stUpdates;
    StPulse(state);
    cSSXAudio_MenuSound(cAudioInterface_bxAudio(), 0xE);
    return 1;
}

/**
 * Round HS: a frame of the next heat's load (@p loading 1: cGame::update runs, the UI with it) or of its barrier (0:
 * held; pc/net/race.cpp). The standings' menu row counts on; a restart's load that purged the standings opens them
 * again as they were (StandingsRunIn, in a load frame only: at the barrier the UI's update does not run, so the
 * pre-event's UI does not move on; round HS2: the standings' own screens update there, their row's pulse with them).
 */
extern "C" void PcNetMatchGapFrame(struct cGame* game, int loading)
{
    if (!sCfg.trans || !sCfg.cardNs || !sCfg.restarted || !sCfg.stTried || sSim.ended || !game || !game->UI
        || PcNetIsServer())
        return;
    if (sStState && game->UI->mStateStack.findState(sStHash) != sStState) {
        HostLog("match", "heat %d's load: the standings were purged (%s)", sSim.heat, loading ? "opened again" :
                "at the barrier: not opened again");
        StandingsRetire(game, sStState);
        sStState = 0;
        sCfg.standings = 0;
    }
    if (!sStState && loading && PcRaceTick() < 0)
        StandingsRunIn(game);
    if (sCfg.standings && sStState) {
        const int left = SecondsLeft(PlatNetNowNs());
        if (left != sCfg.nextShown) {
            sCfg.nextShown = left;
            StMenu(sStState, left);
        }
        if (!loading)
            sStState->updateScreens();          // round HS2: their screens only (the row's pulse goes on; the UI's
        sCfg.stUpdates++;                       // states, the pre-event's among them, do not move on)
    }
}

/**
 * Round HS2: game_render_views (cGame::render, before the UI is drawn), each frame the standings are up: their online
 * columns (StLayout) after whichever UI update ran. The scene's presentation frames run the game's own, after which
 * the career's columns were drawn until the black: there the columns moved.
 */
extern "C" void PcNetMatchStandingsDraw(struct cGame* game)
{
    if (sCfg.standings && sStState && game && game->UI && game->UI->mStateStack.findState(sStHash) == sStState)
        StLayout(sStState);
}

/** Round HS2: the black drawn under the standings in the last frame (0 to 1; pc/net/spectate.cpp's nametags). */
extern "C" float PcNetMatchBlack(void)
{
    return sCfg.cardNs && sCfg.trans ? sCfg.black : 0.0f;
}

/**
 * Round HS: the next heat's release with the standings still up (pc/net/race.cpp asks before the intro's skip, whose
 * "next overlay" acts on the UI's current state: the standings' own Next heat if they were it, and the pre-event
 * would never end). The first call after the release closes them; the skip waits until the UI's update has removed
 * them (a frame; at most kStGoneFrames). No AI tick runs in the pre-event: the race's ticks are the same.
 * Round DT2: the wait is while the closed standings are still the UI's current state (what the skip's "next overlay"
 * acts on). It asked findState(sStHash), which with an overlay's hash name 0 waited one frame whatever the UI did: a
 * client whose release frame ran no UI update (seen online with a client slowed between the heats) skipped with the
 * closed standings still current, and its heat never left the pre-event (the server's bot took its rider).
 * @return 1 while the skip must wait
 */
extern "C" int PcNetMatchStandingsUp(struct cGame* game)
{
    static int waited;
    if (!sCfg.trans || !game || !game->UI || PcNetIsServer() || sSim.heat < 2 || (!sCfg.standings && !sStClosed)) {
        waited = 0;
        return 0;
    }
    if (sCfg.standings) {
        StandingsClose(game);
        HostLog("match", "heat %d's release: the standings close before the intro's skip", sSim.heat);
        waited = 0;
    }
    if (sStClosed && game->UI->mStateStack.getCurrentState() == sStClosed && waited++ < kStGoneFrames)
        return 1;
    HostLog("match", "heat %d: the standings are gone (%d frames): the intro's skip follows", sSim.heat, waited);
    sStHash = 0;
    sStClosed = 0;
    waited = 0;
    return 0;
}
