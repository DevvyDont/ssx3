// pc/hub/hubrace.cpp: the online hub's race hand-off (round H2; notes/online/HUB.md section 14). Host build only.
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
// the hub (H3: the popups, Rejoin), and the server's bot rides the slot (AUTO).
#include <stdio.h>
#include <string.h>

#define SKIP_ASM 1
#define HOST 1
#include "pc_hook.h"
#include "hub.h"
#include "hubpage.h"

#include "fe/fereal.h"
#include "main/ssxapp.h"
#include "ui/uiengine.h"
#include "ui/uistate.h"
#include "ui/uistatestack.h"

#include "../../host/plat/hostlog.h"
#include "../net/nethub.h"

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

int gStep;
PcHubRace gRace;
int gReturn;                    ///< the next front end's start opens the hub (hub_return)
int gRacesBack;                 ///< races this process came back from (SSX3_HUB_TEST's raced:N)
char gFailWhy[200];             ///< round H3: the newest hand-off failure, for the error popup (PcHubTakeRaceFailure)
bool gFailNew;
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

/** The hand-off failed: back to idle, the reason in the log. */
void Fail(const char* why)
{
    HostLog("hub", "race hand-off: %s; the race goes on without this client (AUTO), the hub stays up", why);
    snprintf(gFailWhy, sizeof gFailWhy, "%s", why);
    gFailNew = true;
    PcNetHubReset();
    gStep = kStepIdle;
    memset(&gRace, 0, sizeof gRace);
}

} // namespace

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
    gStep = kStepReady;
    gReadyMs = PcHubNowMs();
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
        HostLog("hub", "race hand-off: race %d, connecting to %s as slot %d", gRace.raceId, gRace.server, gRace.slot);
        gStep = kStepConnecting;
        gConnectMs = PcHubNowMs();
        break;
    case kStepConnecting: {
        int st = PcNetHubPoll();
        if (st == kPcNetHubFailed) {
            char why[200];
            snprintf(why, sizeof why, "the race session failed (%s)", PcNetHubFailText());
            Fail(why);
            return;
        }
        unsigned int hash, now = PcHubNowMs();
        if (!PcNetHubDataHash(&hash)) {
            gConnectMs = now;               // the 10 s count from the data hash's end
        } else if (st == kPcNetHubConnecting && now - gConnectMs > kConnectWaitMs) {
            // round H3: HUB.md 2.7: no word from the race server in 10 s: UDP blocked, or the server gone. The race
            // goes on with AUTO; Rejoin Race stays on the hub.
            Fail("no reply from the race server in 10 s");
            return;
        }
        if (st != kPcNetHubLoad)
            return;
        if (!PcRaceFrontEndSubmit() || !StartGameModule()) {
            Fail("the race did not start from the front end");
            return;
        }
        HostLog("hub", "race hand-off: race %d accepted; the game module loads it", gRace.raceId);
        gStep = kStepRacing;
        gReturn = 1;
        break;
    }
    default:
        break;
    }
}

int PcHubRacing(void)
{
    return gStep != kStepIdle;
}

int PcHubTakeRaceFailure(char* why, int size)
{
    if (!gFailNew)
        return 0;
    gFailNew = false;
    snprintf(why, size, "%s", gFailWhy);
    return 1;
}

/** The races this process came back from (hub_return's count; SSX3_HUB_TEST's raced:N). */
int PcHubRacesBack(void)
{
    return gRacesBack;
}

/**
 * hub_return (cRealFE::loadStartState's title case: the front end after a game module): after a hub race the hub
 * opens in place of the title: the lobby when this client is in one (its post-race state), else the hub's first page
 * (Quick Match's results and the Race Again vote are the hub's).
 * @param ui  the front end's UI engine
 * @return 1 when a hub page was pushed (the title is not), else 0
 */
extern "C" int PcHook_hub_return(struct cUIEngine* ui)
{
    if (!gReturn || !ui)
        return 0;
    PcHubUpdate();          // what came in during the race (no hub page pumped it): the results, the lobby, the vote
    gReturn = 0;
    gRacesBack++;
    gStep = kStepIdle;
    PcNetHubReset();
    // the lobby screen: the lobby's post-race state, or (pc/ui's screens) a quick match's standings and its vote when
    // the results are in (the server reports at the race's end, so usually during this client's results screen)
    const PcHubLastRace& lr = PcHubGetLastRace();
    bool lobby = PcHubGetLobby().state != kPcHubLobbyNone;
    bool quick = !lobby && PcHubNewUi() && lr.known && !lr.fromLobby && lr.raceId == gRace.raceId;
    ui->mStateStack.push(lobby || quick ? PcHubNewLobby(ui, 0) : PcHubNewHub(ui, 0));
    HostLog("hub", "back from race %d: the %s", gRace.raceId,
            lobby ? "lobby" : quick ? "quick match's results and vote" : "hub (no results yet)");
    return 1;
}
