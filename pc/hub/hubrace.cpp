// pc/hub/hubrace.cpp: the online hub's race hand-off (round H2; docs/online/HUB.md section 14). Host build only.
//
// race.ready with a connect token (the Http back end) starts pc/net's client race from the front end, with no .bat:
//   1. PcHubRaceReady (the client's sink, during a pump): the race is noted;
//   2. PcHubRaceFrame (PcHubUpdate's end, every hub page's frame): pc/net's session starts (PcNetHubConnect: the
//      server, the token, the slot), then is pumped each frame (PcNetHubPoll: the data hash, the connect, the token
//      handshake, the accept) until the accept's descriptor asks for the race;
//   3. the race's descriptor goes into the back end (PcRaceFrontEndSubmit) and the front end starts the game module as
//      its own Start does (cFECustom::getNextState's case 23: a cPreGameLoadScreen);
//   4. the race runs as a .bat client's (the barrier and N3G's wait, maxed stats, spectating); at its end N3D's
//      results, then the game module ends and the front end comes back: hook hub_return opens the hub (the lobby
//      when this client is in one, else the hub's first page) in place of the title.
// A session that fails before the load (the server unreachable, a refusal) ends with a log line; the player stays in
// the hub (H3: the popups, Rejoin), and the server's bot rides the slot (AUTO). Round H6: a race.results for the race
// still being handed off (the service called it off, or its server never started) ends the hand-off with that
// outcome's popup, and every return from a race asks the service for the account again (Rejoin Race after a leave).
// Round SV2 (SPECTATORS.md 4.4): race.ready with `spectate` (a lobby spectator's, its token's slot 0xFF) connects
// with slot 0xFF (pc/net's kNetSpectator); pc/net's accept makes the session a spectator's (round SV1).
#include <stdio.h>
#include <string.h>

#define SKIP_ASM 1
#define HOST 1
#include "pc_hook.h"
#include "coopload.h"
#include "hub.h"
#include "hubpage.h"
#include "hubui.h"

#include "fe/fereal.h"
#include "main/ssxapp.h"
#include "sound/ssxaudio.h"
#include "ui/uiengine.h"
#include "ui/uistate.h"
#include "ui/uistatestack.h"

#include "../../host/plat/hostlog.h"
#include "../net/nethub.h"
#include "../net/race.h"

extern "C" char* getenv(const char* name);  // not <stdlib.h>: its ulong clashes with common.h's (as pc/net/race.cpp)
extern "C" int atoi(const char* s);

namespace {

enum Step {
    kStepIdle = 0,
    kStepReady,                 ///< race.ready noted: the session starts at the next frame
    kStepConnecting,            ///< the session connects (PcNetHubPoll each frame)
    kStepRacing,                ///< the game module was started: the race runs; the front end comes back after it
};

enum { kStartGameState = 23 };  ///< cFECustom::getNextState's case that sets a cPreGameLoadScreen and returns 0
/** Round SV2: a lobby spectator's slot for PcNetHubConnect (pc/net/protocol.h kNetSpectator: no rider). */
enum { kSpectatorSlot = 0xFF };

int gStep;
PcHubRace gRace;
int gReturn;                    ///< the next front end's start opens the hub (hub_return)
int gRacesBack;                 ///< races this process came back from (SSX3_HUB_TEST's raced:N)
char gFailWhy[200];             ///< round H3: the newest hand-off failure, for the error popup (PcHubTakeRaceFailure)
bool gFailNew;
int gFailKind;                  ///< round H6: PcHubTakeRaceFailure's kind (PcHubRaceFailure)
bool gFailSpectate;             ///< round SV2: ... of a spectator's hand-off
int gLostRace;                  ///< round N10: the race whose server this client lost (PcHubRaceLost), else 0
int gCrashedRace;               ///< round N10: the newest race the service said crashed (race.results), else 0
int gEndedRace;                 ///< round OL1b: the newest race the service said the host ended, else 0
int gOverRace;                  ///< round K16: the newest race the service said is over (race.results), else 0
unsigned int gReadyMs;          ///< when race.ready came (SSX3_HUB_TEST_HOLD)
unsigned int gConnectMs;        ///< round H3: when the connect began, or the data hash was done if later
const unsigned int kConnectWaitMs = 10000;

/** The game module from the front end: the real front end's custom interface, its case 23 (as Track Packs does). */
bool StartGameModule()
{
    cFE* fe = SSXApp ? SSXApp->RealFE : 0;
    cUIEngine* ui = fe ? fe->mpUI : 0;
    cUIState* cur = ui ? (cUIState*)ui->mStateStack.getCurrentState() : 0;
    if (!ui || !ui->mpCustom || !cur || !SSXApp->UseRealFE) {
        HostLog("hub", "race hand-off: no real front end to start the race from");
        return false;
    }
    int keep = cur->mHashName;
    cur->mHashName = kStartGameState;
    cUIState* next = ui->mpCustom->getNextState(cur, 0);   // sets the loading module; no state
    cur->mHashName = keep;
    if (next)
        delete next;
    return true;
}

/** Tests (round H3): SSX3_HUB_TEST_HOLD=ms holds the connect after race.ready (a slow rider: the AUTO deadline). */
bool HoldConnect()
{
    const char* hold = getenv("SSX3_HUB_TEST_HOLD");
    return hold && atoi(hold) > 0 && PcHubNowMs() - gReadyMs < (unsigned int)atoi(hold);
}

/** The hand-off failed: back to idle, the reason in the log (@p kind: PcHubRaceFailure). */
void Fail(const char* why, int kind = kPcHubFailConnect)
{
    if (kind == kPcHubFailConnect && gRace.spectate)    // round SV2: nobody rides for a spectator
        HostLog("hub", "race hand-off: %s; the spectator's session ends, the hub stays up", why);
    else if (kind == kPcHubFailConnect)
        HostLog("hub", "race hand-off: %s; the race goes on without this client (AUTO), the hub stays up", why);
    else
        HostLog("hub", "race hand-off: %s; the hand-off ends, the hub stays up", why);
    snprintf(gFailWhy, sizeof gFailWhy, "%s", why);
    gFailNew = true;
    gFailKind = kind;
    gFailSpectate = gRace.spectate;
    PcNetHubReset();
    gStep = kStepIdle;
    memset(&gRace, 0, sizeof gRace);
}

} // namespace

/** Round RP3 (pc/hub/hubreplays.cpp): the game module from the front end, as a hub race's hand-off starts it. */
bool PcHubStartGameModule(void)
{
    return StartGameModule();
}

void PcHubRaceReady(const PcHubRace& r)
{
    if (gStep != kStepIdle) {
        HostLog("hub", "race.ready for race %d while race %d is under way: ignored", r.raceId, gRace.raceId);
        return;
    }
    if (!PcNetHubArmed()) {
        HostLog("hub", "race.ready: this process is not armed for online races (online_hub was not http at boot)");
        return;
    }
    gRace = r;
    if (r.spectate)
        gRace.slot = kSpectatorSlot;    // round SV2: a spectator's session (its token says so too: the server's word)
    gStep = kStepReady;
    gReadyMs = PcHubNowMs();
}

/**
 * Round H6: race.results (the client's sink, during a pump). Results for the race this client is still handing off
 * (race.ready noted, or connecting) mean the service ended it before this client was in: called off at the server's
 * load cap (no rider joined in time), or its server never started. The hand-off ends with the outcome's popup instead
 * of the "no reply from the race server" that the late connect would give. A race already loading or running is left
 * alone: its own end brings the front end back (hub_return).
 */
void PcHubRaceOver(const PcHubLastRace& r)
{
    gOverRace = r.raceId;
    if (r.rankedQueue && r.outcome == kPcHubRaceCalledOff && gLostRace == r.raceId && gFailNew
        && gFailKind == kPcHubFailOver) {
        // round R3: a ranked match called off at the go (too few riders came): the hub's toast says so and that
        // the search goes on (RANKED.md 3.6), so no "Event over" popup over the Ranked tile's search (round URC:
        // the separate ranked queue's match only)
        gFailNew = false;
        HostLog("hub", "race %d: a ranked call-off: no popup (the toast says it)", r.raceId);
    }
    if (r.outcome == kPcHubRaceEnded) {
        // round OL1b: the host ended the match. A client whose session then loses the server (a server that only
        // exits) is back in the lobby with the host's words, not a lost server's; one back already is told now.
        gEndedRace = r.raceId;
        HostLog("hub", "race %d: the host ended the match (race.results)", r.raceId);
        if (gLostRace == r.raceId && gFailNew) {
            gFailKind = kPcHubFailEnded;
        } else if ((gStep == kStepIdle || gStep == kStepRacing) && gLostRace != r.raceId) {
            snprintf(gFailWhy, sizeof gFailWhy, "race %d: the host ended the match", r.raceId);
            gFailNew = true;
            gFailKind = kPcHubFailEnded;
            gLostRace = r.raceId;
        }
    }
    if (r.outcome == kPcHubRaceCrashed) {
        // round N10: the race's server crashed. A client whose session lost it says so (its popup, still to be
        // shown, names the crash); one back from the race some other way (it finished, or left) or not in it (it
        // watched from the hub) is told now (a race's results are read when the front end returns: hub_return);
        // one still handing off ends its hand-off below.
        gCrashedRace = r.raceId;
        HostLog("hub", "race %d: its server crashed (race.results)", r.raceId);
        if (gLostRace == r.raceId && gFailNew && gFailKind == kPcHubFailLost) {
            gFailKind = kPcHubFailCrashed;
        } else if ((gStep == kStepIdle || gStep == kStepRacing) && gLostRace != r.raceId) {
            snprintf(gFailWhy, sizeof gFailWhy, "race %d's server crashed", r.raceId);
            gFailNew = true;
            gFailKind = kPcHubFailCrashed;
            gLostRace = r.raceId;
        }
    }
    if ((gStep != kStepReady && gStep != kStepConnecting) || r.raceId != gRace.raceId)
        return;
    char why[200];
    snprintf(why, sizeof why, "race %d %s before this client joined", r.raceId,
             r.outcome == kPcHubRaceCalledOff ? "was called off (nobody joined in time)"
             : r.outcome == kPcHubRaceFailed  ? "did not start (no race server)"
             : r.outcome == kPcHubRaceCrashed ? "ended: its server crashed"
                                              : "is over");
    Fail(why, r.outcome == kPcHubRaceCalledOff ? kPcHubFailCalledOff
              : r.outcome == kPcHubRaceFailed  ? kPcHubFailNotRun
              : r.outcome == kPcHubRaceCrashed ? kPcHubFailCrashed
                                               : kPcHubFailOver);
}

/**
 * Round OL1b: the rules of the race this client took (the server's descriptor, as parsed: PcRaceGetDesc), one log
 * line: every key but the slots', the seed's and the fixed ones: the event's (location, path, mode, event, humans) and
 * the rules' (format, heats, heat_score, race_score, contact, freeride, start, session, finish: whichever this build's
 * parser takes). hub_check compares each member's line with the lobby's rules. (Not a list of the rules' keys: the
 * service reads this exe's strings to see which keys its parser takes.) Round GS1b: not sit_start, which the race
 * server adds itself (not a rule: the hub's descriptor never has it); round DR1: nor leavers
 * and reset_loops; round DR2: nor finish_clock.
 */
static void LogRules()
{
    static const char* const kSkip[] = {"ssx3race", "difficulty", "race_time", "bam", "mission", "ai", "riders",
                                        "gates", "players", "seed", "intro", "rider_streams", "stats_max", "slot",
                                        "name", "look", "ubers", "sit_start", "leavers",
                                        "reset_loops", "finish_clock"};
    PcRaceDesc d;
    char text[kPcRaceTextMax], out[256];
    if (!PcRaceGetDesc(&d) || PcRaceFormat(&d, text, sizeof text) <= 0)
        return;
    int n = 0;
    out[0] = 0;
    for (const char* p = text; p && *p && n < (int)sizeof out - 1; p = strchr(p, '\n') ? strchr(p, '\n') + 1 : 0) {
        int len = strchr(p, '\n') ? (int)(strchr(p, '\n') - p) : (int)strlen(p);
        int kl = (int)strcspn(p, " \n");
        bool skip = kl == 0 || kl == len || *p == '#';     // (the text's comment line)
        for (unsigned k = 0; k < sizeof kSkip / sizeof kSkip[0] && !skip; k++)
            skip = (int)strlen(kSkip[k]) == kl && !strncmp(p, kSkip[k], kl);
        if (!skip)
            n += snprintf(out + n, sizeof out - n, "%s%.*s", n ? "; " : "", len, p);
    }
    HostLog("hub", "race hand-off: race %d: the descriptor's rules: %s", gRace.raceId, out);
}

void PcHubRaceFrame(void)
{
    switch (gStep) {
    case kStepReady:
        if (HoldConnect())
            return;
        if (!PcNetHubConnect(gRace.server, gRace.token, gRace.tokenBytes, gRace.slot)) {
            Fail("pc/net refused the session");
            return;
        }
        memset(gRace.token, 0, sizeof gRace.token);     // pc/net holds it now
        if (gRace.spectate)
            HostLog("hub", "race hand-off: race %d, connecting to %s as a spectator (%d watching)", gRace.raceId,
                    gRace.server, gRace.spectators);
        else
            HostLog("hub", "race hand-off: race %d, connecting to %s as slot %d", gRace.raceId, gRace.server,
                    gRace.slot);
        gStep = kStepConnecting;
        gConnectMs = PcHubNowMs();
        break;
    case kStepConnecting: {
        int st = PcNetHubPoll();
        if (st == kPcNetHubFailed) {
            char why[200];
            snprintf(why, sizeof why, "the online session failed (%s)", PcNetHubFailText());
            Fail(why);
            return;
        }
        unsigned int hash, now = PcHubNowMs();
        if (!PcNetHubDataHash(&hash)) {
            gConnectMs = now;               // the 10 s count from the data hash's end
        } else if (st == kPcNetHubConnecting && now - gConnectMs > kConnectWaitMs) {
            // round H3: HUB.md 2.7: no word from the race server in 10 s: UDP blocked, or the server gone. The race
            // goes on with AUTO; Rejoin Race stays on the hub.
            Fail("no reply from the game server in 10 s");
            return;
        }
        if (st != kPcNetHubLoad)
            return;
        if (!PcRaceFrontEndSubmit() || !StartGameModule()) {
            Fail("the event did not start from the front end");
            return;
        }
        HostLog("hub", "race hand-off: race %d accepted; the game module loads it", gRace.raceId);
        LogRules();
        gStep = kStepRacing;
        gReturn = 1;
        break;
    }
    default:
        break;
    }
}

/**
 * Round N10: pc/net's session of the race under way failed after the load (nethub.h): the hand-off stays in its racing
 * step, so the front end's return opens the hub (hub_return), where the failure's popup says why.
 */
void PcHubRaceLost(const char* why, int over)
{
    if (gStep != kStepRacing)
        return;
    int kind = gEndedRace == gRace.raceId ? kPcHubFailEnded : over ? kPcHubFailOver
               : gCrashedRace == gRace.raceId ? kPcHubFailCrashed : kPcHubFailLost;
    HostLog("hub", "race hand-off: race %d: %s; back to the hub", gRace.raceId, why ? why : "the session failed");
    snprintf(gFailWhy, sizeof gFailWhy, "%s", why ? why : "the session failed");
    gFailNew = true;
    gFailKind = kind;
    gLostRace = gRace.raceId;
    if (kind == kPcHubFailLost)
        PcHubCtmLost();
}

int PcHubRaceGone(void)
{
    if (gStep != kStepRacing)
        return 0;
    PcHubListen();
    int over = 0;
    if (PcHubCtmSegmentOver(&over))
        return over;
    return gOverRace == gRace.raceId;
}

int PcHubRacing(void)
{
    return gStep != kStepIdle;
}

int PcHubSpectating(void)
{
    return gStep != kStepIdle && gRace.spectate;
}

int PcHubRaceFailSpectating(void)
{
    return gFailSpectate;
}

int PcHubTakeRaceFailure(char* why, int size)
{
    if (!gFailNew)
        return 0;
    gFailNew = false;
    snprintf(why, size, "%s", gFailWhy);
    return gFailKind;
}

/** The races this process came back from (hub_return's count; SSX3_HUB_TEST's raced:N). */
int PcHubRacesBack(void)
{
    return gRacesBack;
}

/** Round LS: 1 while the next front end's start opens the hub (hub_return; the return screen's crossfade). */
int PcHubRaceReturning(void)
{
    return gReturn || PcHubWatchReturning();    // (round RP3: a replay's watch too)
}

/**
 * Round AU (fork issue #42): the menu music when a PC page opens in place of the title after a game module (hooks
 * track_packs_return, hub_return). cSSXAudio::FrontEndLoad (cRealFE::load) starts the menu song with no music state
 * (front-end music mode 10), and the song plays from a state on: the title sets mode 0 (cFEStateTitle::onCreateScreen;
 * cSSXAudio::SetFrontEndMusicMode), the menus after it 1. With the title skipped no state came, so the menus were
 * silent until a retail screen set its mode. The page sets mode 1, the main menu's and the online main menu's.
 * @param page the page that opens (the log)
 */
extern "C" void PcFeMenuMusic(const char* page)
{
    cSSXAudio* a = gSSXAudio;
    if (!a)
        return;
    const int was = static_cast<cMusicSys*>(a)->mMusicState, mode = a->mFrontEndMusicMode;
    a->SetFrontEndMusicMode(1);
    HostLog("pc", "menu music: %s opens in place of the title: front-end music mode %d -> 1, music state %d -> %d "
            "(song tag %d)", page, mode, was, static_cast<cMusicSys*>(a)->mMusicState,
            static_cast<cMusicSys*>(a)->GetSongTag());
}

/**
 * hub_return (cRealFE::loadStartState's title case: the front end after a game module): after a hub race the hub
 * opens in place of the title: the lobby when this client is in one (its post-race state), else the hub's first page
 * (Quick Match's results and the Race Again vote are the hub's). Round RP3: after a replay's watch, the page it was
 * watched from (PcHubWatchReturn).
 * @param ui  the front end's UI engine
 * @return 1 when a hub page was pushed (the title is not), else 0
 */
extern "C" int PcHook_hub_return(struct cUIEngine* ui)
{
    if (PcHubWatchReturn(ui))
        return 1;           // round RP3: back from a replay (pc/hub/hubreplays.cpp): the page it was watched from
    if (!gReturn || !ui)
        return 0;
    PcHubUpdate();          // what came in during the race (no hub page pumped it): the results, the lobby, the vote
    gReturn = 0;
    gRacesBack++;
    gStep = kStepIdle;
    PcNetHubReset();
    // round H6: the account again: a race left before its end (a desync's leave, the pause menu's Quit) is still on
    // for the service, with this account's slot on its bot: the hub then shows Rejoin Race (active_race)
    int meReq = PcHubRequestMe();
    PcHubSearchOver();      // and the Quick Match search that found the race is over (no stale "Searching")
    // the lobby screen: the lobby's post-race state, or (pc/ui's screens) a quick match's standings and its vote when
    // the results are in (the server reports at the race's end, so usually during this client's results screen)
    if (PcHubCtmReturn()) {
        // round K5: an online Conquer the Mountain segment came back (a boundary: the server's goodbye): the career
        // page, where the next segment's hand-off starts (pc/hub/hubctm.cpp), or how the session ended
        ui->mStateStack.push(PcHubNewCareer(ui));
        if (!PcCoopLoadOn())    // (round COOPLOAD: its loading screen goes on over the page; the page starts it)
            PcFeMenuMusic("the career page");
        PcHubReturnOpened();    // round K15: an event's results dissolve over the page
        HostLog("hub", "back from race %d: a career segment: the career page; the account asked again (request %d)",
                gRace.raceId, meReq);
        PcHubCtmSaveDump("back from a career segment");
        return 1;
    }
    const PcHubLastRace& lr = PcHubGetLastRace();
    bool lobby = PcHubGetLobby().state != kPcHubLobbyNone;
    // (round TV2: a voted match's lobby is the lobby above; without it, the late rider's note on the Play tab)
    bool quick = !lobby && PcHubNewUi() && PcHubLastRaceShown() && !lr.fromLobby && !lr.matchmade
                 && lr.raceId == gRace.raceId;
    ui->mStateStack.push(lobby || quick ? PcHubNewLobby(ui, 0) : PcHubNewHub(ui, 0));
    PcFeMenuMusic("the hub");   // round AU (fork issue #42): the menu music, as the title would have started it
    PcHubReturnOpened();    // round LS: the results screen dissolves over the page (pc/hub/hubreturn.cpp)
    HostLog("hub", "back from race %d: the %s; the account asked again (request %d)", gRace.raceId,
            lobby ? "lobby" : quick ? "quick match's results and vote" : "hub (no results yet)", meReq);
    return 1;
}
