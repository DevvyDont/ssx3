// pc/ctm/world.cpp: online Conquer the Mountain, the solo world segment (round K2, 2026-12-20; docs/online/CTM3_TECH.md
// 5.2, 5.4, 8.1, 8.2, 11). Host build only; behind the race descriptor's "career 1" with "freeride 1" (one human):
// without it every function here returns at once and nothing changes.
//
// A world segment is Free Ride's world (pc/net/freeride.cpp: per-rider locations, the union of sections committed
// between ticks, the section scripts run once settled) with the career's hooks back on for its one rider:
//  - Money and collectibles (round K1), Big Challenges (the game's own: freeroam_mission passes their commands; the
//    Message Center's own opening stays refused), the career's HUD (money and flakes; freeroam_hud leaves it).
//  - The rider's location is followed as the offline career's location start does it (cGFTrackStartState): at the
//    tick its Activate runs, the race's location (newRace and raceDB) becomes the new one, its visited flag and (a
//    station) the last hub are set, the collectibles' pool becomes that location's and the missions are set up again
//    (purgeMissions, setupMissions: the location's Big Challenges and their playback). So the game's own collect
//    (S2), its bit's record (S3), its cash and peak (S17), the scripts' counts (S19) and the missions' location read
//    the location the rider is in, as offline.
//  - The collectibles' pools (S4): the game has one pool, filled at a location's start by the global scripts of every
//    loaded section in world section order (cWScriptMan::runGlobalScripts); each instance's bit is its place there.
//    Free Ride keeps several locations resident and runs a section's scripts once (RunSectionScripts). Here every
//    instance the scripts register is recorded with its section (the running section; the start's: its resource id's
//    bank byte), and a location's pool is rebuilt from its sections' records in that order: the offline pool, bit for
//    bit. Before a commit's section runs its scripts (in world section order), the pool holds its location's earlier
//    instances and the race's location is that location, so the game's own collectInst takes out exactly the
//    instances that location's record has collected (S5).
//  - Boundaries: an event gate (SetGameMode) or a station's menu (UserSelect) leaves the world: the request is kept
//    (simulation state), the segment's end commit names it at that tick's end and the session ends; the "[ctm]
//    boundary" line is the hub's next step (round K4: the event segment, Transport, the lodge).
//  - Commands (protocol 15's CAREER message): the solo pause freezes the world on every machine (the client's pause
//    menu holds it at once and asks; the server freezes at that tick or its own, whichever is later, holds in
//    race_hold and echoes it; the client runs on to that tick and holds under its menu, which reads its own pad: the
//    device pad outside a tick; the resume runs on at once and tells the server); a pausing prompt (the Big
//    Challenge's offer and its failed card: pause state 3) freezes every machine at one tick by the game's own pause,
//    and its answer is a command: the local menu's choice is not acted on (career_prompt), the server applies it
//    through the overlay's own onWidgetEvent at the frozen tick and echoes it, the client applies the same there.
//    The overlays cannot read the timeline while the world is frozen (round K0: SSXApp->Inputs carries it only at a
//    simulated tick). Offline the process is the authority: a command is applied at once.
#include <stdio.h>
#include <string.h>

#define SKIP_ASM 1
#define HOST 1
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Weverything"
#include "pc_hook.h"
#include "ai/ai.h"
#include "be/beintnewrace.h"
#include "fe/ovstatebigchallenge.h"
#include "main/game.h"
#include "main/ssxapp.h"
#include "ui/uiengine.h"
#include "ui/uiscreen.h"
#include "ui/uistate.h"
#include "ui/uistatestack.h"
#include "ui/uithing.h"
#include "util/list.h"
#include "world/world.h"
#include "world/worldcache.h"
#include "wscript/wscriptcache.h"
#include "wscript/wscriptman.h"
#pragma clang diagnostic pop

#include "../../host/plat/hostlog.h"
#include "../net/race.h"
#include "../net/rollback.h"
#include "ctm.h"
#include "event.h"
#include "world.h"
#include "coopmission.h"

extern "C" char* getenv(const char* name);  // not <stdlib.h>: its ulong clashes with common.h's
extern "C" int atoi(const char* s);
extern cBERaceDB cBELibrary_raceDB;
extern void* cWScriptMan_TheWScriptMan;
extern "C" void* cBE_getBE();
struct cBEInterface;
cBEInterface* cBE_getInterface_Fv(void* be, int kind) __asm__("cBE_getInterface__Fv");
extern "C" void cWScriptMan_purgeMissions(void* a);
extern "C" void cWScriptMan_setupMissions(void* a);
extern "C" void cBENewPlayerInterface_setLastHub(void* player, int a, int b);
extern "C" void cBENewPlayerInterface_setFirstTimeOnTrack(void* iface, int a1, int a2, int a3);
extern "C" int cWScriptMan_isLocalMissionActive(void* self);
extern "C" void cWScriptMan_doMissionCmd(void* p, int a, int b, int c);
extern "C" int cOVStateManager_pauseOverlayActive(void);
// the host's vtables of the two prompts (the Itanium C++ ABI's: offset-to-top, the type info, then the slots; emitted
// with the overlays' constructors in src/fe/all_in_one_fe.cpp)
int GetHashValue32(const char* str) __asm__("GetHashValue32__FPc");
extern char str_63bc_start[]; // the Big Challenge offer's screen (cOVState_BIGCHALLENGE_START::onCreateScreen)
extern char str_90bc_fail[];  // the failed card's (cOVState_BIGCHALLENGE_FAIL::onCreateScreen)
extern "C" int cPauseState_StackIdx;
extern "C" int cUITemplate_MAP_mMapState;      // fe/uitemplatemap: the map's menus (SSX3_CTM_MENU_TEST's log)
extern "C" int cUITemplate_MAP_mMapStyle;
extern "C" int cUITemplate_MAP_mPeak;
extern "C" int cUITemplate_MAP_mSelectedEvent;
extern "C" int cPauseState_Stack[];
extern "C" int PcNetSessionOn(void);                    // pc/net/netgame.cpp
extern "C" int PcNetIsServer(void);
extern "C" int PcNetCareerSend(int slot, int kind, int arg, int seq, int tick);
extern "C" int PcNetCareerTake(int* slot, int* kind, int* arg, int* seq, int* tick);
extern "C" void PcNetClientQuit(const char* why);
extern "C" int PcNetFreeRideLocationSections(int location, int* ws, int max);   // pc/net/freeride.cpp (round K2)
extern "C" int PcNetFreeRideRiderLocation(int rider, int next);
extern "C" unsigned long long HostMonotonicNs(void);
extern "C" int PcNetConfirmedTick(void);
extern "C" void PlatInputTestPress(int port, unsigned int buttons, int frames);
extern tBELocationDB cBELibrary_locationDB[];          // be/beintnewrace: the 23 locations (round K11: the names)
extern "C" int PcNetViewRider(void);                    // pc/net/viewer.h
struct cOVStateHUD1P;
extern "C" int PcNetCardBegin(cOVStateHUD1P* h);        // pc/net/notice.cpp: the HUD's 2D pass (its 640 x 480 view)
extern "C" void PcNetCardEnd(void);
extern "C" void PcNetCardText(cOVStateHUD1P* h, int fe, const char* text, float x, float y, int align, float scale,
                              const float argb[4]);

namespace {

enum {
    kMaxCollect = 1024,             ///< the instances recorded for the pools (about 30 a location, 23 locations)
    kLocations = 23,                ///< eBELocationID's
    kPoolIds = 64,                  ///< cCollectPool::InstIds
    kHubFirst = 17, kHubLast = 21,  ///< the five stations (kLOCATIONTYPE_HUB: cBELibrary_locationDB)
    kResend = 6,                    ///< frames between a command's (or an echo's) resends
    kEchoSends = 20,                ///< an echo's sends
    kHeldRuns = 8,                  ///< the held frames' runs a client keeps (a rollback reaches back a few seconds)
    kPauseLimitS = 600,             ///< the user's answer 17 (CTM3): 10 minutes paused end the segment
    kPromptTestFrames = 30,         ///< SSX3_CTM_PROMPT: frames a prompt shows before the test's answer
    kStartButton = 0x0008,          ///< PlatInputTestPress's button word: Start, Cross
    kCrossButton = 0x4000,
    kTestPressFrames = 4,
    kGateAskTicks = 600,            ///< round K11: the gate's ask waits 10 s for the partner's answer (CTM.md 2.6)
    kPadTriangle = 8,               ///< the pad sample's values (cInputPad order, host/plat/input.c): Triangle, Cross
    kPadCross = 10
};

/** Simulation state: restored with the game by the rollback (PcCtmWorldRollRange). */
struct WSim {
    int on;
    int loc;                        ///< the race's location as the career follows it
    int pendLoc;                    ///< the rider's Activate this tick (-1: none): applied at the tick's end
    int loc1, pendLoc1;             ///< round K9: the co-op partner's (rider 1's) location and its Activate
    int boundary, boundaryArg, boundaryLoc, boundaryTick;   ///< the segment's boundary request (0: none)
    int locChanges;
    int gateRider;                  ///< round K11: a co-op event gate's ask: the rider at the gate (-1: none open)
    int gateMode, gateLoc, gateTick;    ///< its SetGameMode, the gate's location, the AI tick it opened at
    int gateHeld;                   ///< the partner's Cross / Triangle held at the last tick read (a press is new)
    int n;                          ///< instances recorded
    unsigned int id[kMaxCollect];   ///< each one's resource id, in the order the scripts registered them
    unsigned char ws[kMaxCollect];  ///< its section (world section id)
} __attribute__((aligned(4096)));
WSim sW;

/** Per process (never rolled back). */
struct WCfg {
    int on;
    int sectionWs;                  ///< RunSectionScripts: the section whose scripts run (-1: none)
    int sectionLoc;                 ///< and the location its instances' bits are read in
    int authority;                  ///< 1: offline or the server (commands decided here)
    // commands
    int seq;                        ///< the client's last command's sequence number
    int pendKind, pendArg, pendSeq, pendTick, pendFrames;   ///< a client's command until answered (0: none)
    int localPause;                 ///< the local pause menu is open (a client)
    int frozen;                     ///< the solo pause holds the world here
    int frozenTick;                 ///< the tick after which it holds (a client: may lie ahead)
    int wantFreezeAt;               ///< the server: freeze once this tick has run (-1: none)
    int freezeSlot, freezeSeq;
    unsigned long long frozenNs;
    int pauseLimitS;
    int echoKind, echoArg, echoSeq, echoTick, echoSlot, echoSends, echoFrames;   ///< the server's last echo
    int promptKind;                 ///< a prompt open here: 0 offer, 1 failed card, -1 none
    int promptTick, promptFrames;
    int localArg;                   ///< offline: a local answer to apply (-1: none)
    int applying;                   ///< career_prompt: a command's own call passes through
    // tests
    const char* promptTest;         ///< SSX3_CTM_PROMPT: "yes,no,..." (the last repeats)
    int promptAnswered;
    int pauseAt, pauseFrames, pauseFrame;   ///< SSX3_CTM_PAUSE_TEST=tick:frames (a client)
    int previewTest;                ///< SSX3_CTM_PREVIEW_TEST=1: a preview tried before the offer's answer (S21)
    int offerAt;                    ///< SSX3_CTM_OFFER_TEST=tick: a Big Challenge offered then (as its trigger does)
    int transportAt, transportLoc, transportStart;  ///< round K4: SSX3_CTM_TRANSPORT_TEST=tick:location[:start]
    int menuAt, menuEvery, menuFrame, menuKeys, menuKey[24];  ///< round K5: SSX3_CTM_MENU_TEST (a client)
    int gateAt;                     ///< round K4: SSX3_CTM_GATE_TEST=tick (the server, a course's world at its gate)
    int gateAskAt;                  ///< round K11: SSX3_CTM_GATE_ASK_TEST=tick[:rider] (co-op, every machine)
    int gateAskRider;
    int poolLogs;
    int ansTick[16], ansArg[16], ansN;  ///< the prompts' answers applied here, by tick (re-applied when re-simulated)
    unsigned int heldA[kHeldRuns], heldB[kHeldRuns];  ///< a client's runs of frames its solo pause held (first and last frame numbers)
    int heldN;
    int heldFrames;                 ///< a client's frames held (its life signs every kResend)
    int menuSeen;                   ///< a client's pause menu seen open (its close is the resume)
    int srvSeq, srvSeqSeen;         ///< the server: the newest command's sequence number
    int inKind, inArg, inSeq, inTick, appliedSeq;   ///< a client: the newest echo, until applied
    char boundaryWhy[160];
};
WCfg sC;

int Tick()
{
    return PcRaceTick();
}

int AiTick()
{
    return SSXApp && SSXApp->Game && SSXApp->Game->AI ? SSXApp->Game->AI->AITick : -1;
}

cWScriptMan* WM()
{
    return (cWScriptMan*)cWScriptMan_TheWScriptMan;
}

bool First()
{
    return !PcRollbackResimulating();
}

/** The world sections of location @p loc (ascending; freeride's location map: its list, sky and transport). */
int Sections(int loc, int* ws, int max)
{
    return loc >= 0 && loc < kLocations ? PcNetFreeRideLocationSections(loc, ws, max) : 0;
}

bool HasSection(int loc, int ws)
{
    int s[64];
    const int n = Sections(loc, s, 64);
    for (int i = 0; i < n; i++)
        if (s[i] == ws)
            return true;
    return false;
}

/**
 * Location @p loc's pool as its start would build it: the recorded instances of its sections in world section order,
 * each section's in registration order, only sections below @p belowWs (-1: all). @return the count (at most 64)
 */
int PoolOf(int loc, int belowWs, unsigned int* out)
{
    int s[64], n = 0;
    const int ns = Sections(loc, s, 64);
    for (int k = 0; k < ns; k++) {
        if (belowWs >= 0 && s[k] >= belowWs)
            break;
        for (int i = 0; i < sW.n; i++)
            if (sW.ws[i] == s[k]) {
                if (n >= kPoolIds) {
                    if (First())
                        HostLog("ctm", "location %d's pool: more than %d collectibles (the rest have no bit)", loc,
                                kPoolIds);
                    return n;
                }
                out[n++] = sW.id[i];
            }
    }
    return n;
}

/** The game's one pool (CollectPools[0]) as location @p loc's (S4). */
void RebuildPool(int loc)
{
    cWScriptMan* wm = WM();
    if (!wm)
        return;
    cCollectPool& p = wm->CollectPools[0];
    const unsigned int pid = p.PoolId == 0xFFFFFFFFu ? 0 : p.PoolId;
    const int size = p.Size;
    p.init();
    unsigned int ids[kPoolIds];
    const int n = PoolOf(loc, -1, ids);
    if (n > 0) {
        p.PoolId = pid;
        p.Size = size;
        for (int i = 0; i < n; i++)
            p.InstIds[i] = ids[i];
        p.NumInstIds = n;
    }
}

/** SSX3_CTM_POOL_LOG (PcCtmDiag). */
bool DiagOn()
{
    static int on = -1;
    if (on < 0)
        on = getenv("SSX3_CTM_POOL_LOG") && atoi(getenv("SSX3_CTM_POOL_LOG")) > 0;
    return on > 0;
}

void SetLocation(int loc)
{
    cBENewRaceInterface_newRace.iLocationIdx = loc;
    cBELibrary_raceDB.iLocationIdx = loc;
}

/** The location start's career parts (cGFTrackStartState gainFocus / loseFocus), for location @p loc. */
void ApplyLocation(int loc)
{
    const int was = sW.loc;
    SetLocation(loc);
    sW.loc = loc;
    sW.locChanges++;
    void* player = cBE_getInterface_Fv(cBE_getBE(), 1);
    if (loc >= kHubFirst && loc <= kHubLast)
        cBENewPlayerInterface_setLastHub(player, 0, loc);
    cBENewPlayerInterface_setFirstTimeOnTrack(player, 0, 0, loc);   // the visited flag (loseFocus)
    RebuildPool(loc);
    const int active = WM() ? cWScriptMan_isLocalMissionActive(WM()) : 0;
    PcCtmMissionLocationLeft(0);    // round K10b: a co-op world ends rider 0's challenge only (coopmission.cpp)
    cWScriptMan_purgeMissions(WM());
    cWScriptMan_setupMissions(WM());
    if (First() && DiagOn() && WM())
        for (unsigned int i = 0; i < WM()->CollectPools[0].NumInstIds; i++)
            HostLog("ctm", "pool rebuilt: location %d bit %u inst %#x", loc, i, WM()->CollectPools[0].InstIds[i]);
    if (First())
        HostLog("ctm", "AI tick %d: the career's location %d -> %d (as its start: the race's location, visited%s, "
                "the collectibles' pool %d instances, the missions set up again%s)", AiTick(), was, loc,
                loc >= kHubFirst && loc <= kHubLast ? ", the last hub" : "", WM() ? WM()->CollectPools[0].NumInstIds
                : -1, active ? "; a Big Challenge ran: purged, as offline" : "");
}

/**
 * Round K9: the co-op partner (rider 1, profile 1) enters location @p loc: its record's visited flag and (a station)
 * its last hub, as the location start sets them for rider 0 (ApplyLocation). The race's location, the collectibles'
 * pool and the missions stay the host's (rider 0's): the shared-credit collect finds each instance's own location
 * (pc/ctm/coop.cpp). Round K10b: its running Big Challenge ends (as rider 0's at its location start).
 */
void ApplyPartnerLocation(int loc)
{
    const int was = sW.loc1;
    sW.loc1 = loc;
    sW.locChanges++;
    void* player = cBE_getInterface_Fv(cBE_getBE(), 1);
    if (loc >= kHubFirst && loc <= kHubLast)
        cBENewPlayerInterface_setLastHub(player, 1, loc);
    cBENewPlayerInterface_setFirstTimeOnTrack(player, 0, 1, loc);   // the visited flag (loseFocus's, rider 1)
    PcCtmMissionLocationLeft(1);    // round K10b: its running Big Challenge ends, as rider 0's (coopmission.cpp)
    if (First())
        HostLog("ctm", "AI tick %d: the partner's location %d -> %d (its record: visited%s)", AiTick(), was, loc,
                loc >= kHubFirst && loc <= kHubLast ? ", the last hub" : "");
}

const char* BoundaryName(int kind)
{
    switch (kind) {
    case kPcCtmBoundaryEvent: return "event";
    case kPcCtmBoundaryStation: return "station";
    case kPcCtmBoundaryPause: return "pause";
    case kPcCtmBoundaryQuit: return "quit";
    case kPcCtmBoundaryTransport: return "transport";
    case kPcCtmBoundaryDrop: return "drop";
    case kPcCtmBoundaryHub: return "hub";
    }
    return "none";
}

// ---- prompts -------------------------------------------------------------------------------------------------

/** The pausing prompt open here (its overlay), @p kind 0 the offer, 1 the failed card; null when none. */
cUIState* FindPrompt(int* kind)
{
    if (!SSXApp || !SSXApp->Game || !SSXApp->Game->UI)
        return 0;
    cUIStateStack* st = &SSXApp->Game->UI->mStateStack;
    cList* lists[2] = {&st->mStack, &st->mExplicitStack};
    // Each overlay is known by its screen (the name its onCreateScreen adds), not by its vtable: the same test on
    // both layouts, no read of the object's first word (tools/pc/pun_check.py, offset_check.py).
    const int offer = GetHashValue32(str_63bc_start), fail = GetHashValue32(str_90bc_fail);
    for (int l = 0; l < 2; l++) {
        cUIState* n = (cUIState*)lists[l]->first();
        for (; n && !((cListNode*)n)->isSentinel(); n = (cUIState*)n->mpNext) {
            const int h = n->mpScreen ? n->mpScreen->getHashName() : 0;
            if (h != 0 && (h == offer || h == fail)) {
                *kind = h == fail;
                return n;
            }
        }
    }
    return 0;
}

/** A prompt's answer @p arg (the choice | the widget event << 8) through the overlay's own onWidgetEvent. */
int ApplyPrompt(int arg, const char* who)
{
    int kind = -1;
    cUIState* ov = FindPrompt(&kind);
    const int choice = arg & 0xFF, msg = arg >> 8;
    if (!ov) {
        HostLog("ctm", "a prompt's answer (choice %d, event %d; %s) with no prompt open at tick %d: dropped", choice,
                msg, who, Tick());
        return 0;
    }
    static unsigned char buf[sizeof(cUIThing)] __attribute__((aligned(16)));
    memset(buf, 0, sizeof buf);
    cUIThing* item = (cUIThing*)buf;
    item->mMiscData = choice;
    const int mission = ((cOVState_BIGCHALLENGE_START*)ov)->mMissionId;   // (both overlays keep it at 0x9C)
    if (First()) {                          // kept: a re-simulated run of this tick answers it the same (PcCtmFrame)
        sC.ansTick[sC.ansN & 15] = Tick();
        sC.ansArg[sC.ansN++ & 15] = arg;
    }
    sC.applying = 1;
    if (kind == 0)
        ((cOVState_BIGCHALLENGE_START*)ov)->cOVState_BIGCHALLENGE_START::onWidgetEvent(item, (unsigned int)msg);
    else
        ((cOVState_BIGCHALLENGE_FAIL*)ov)->cOVState_BIGCHALLENGE_FAIL::onWidgetEvent(item, (unsigned int)msg);
    sC.applying = 0;
    if (First())
        HostLog("ctm", "tick %d (AI tick %d): Big Challenge %d's %s answered (choice %d, event %d; %s): pause stack %d",
            Tick(), AiTick(), mission, kind ? "failed card" : "offer", choice, msg, who, cPauseState_StackIdx);
    sC.promptKind = -1;
    return 1;
}

/** SSX3_CTM_PROMPT's answer for the @p nth prompt: the choice | event << 8. */
int TestAnswer(int nth, int kind)
{
    const char* p = sC.promptTest;
    char w[16] = "no";
    for (int i = 0; p && *p; i++) {
        int k = 0;
        while (p[k] && p[k] != ',' && k < 15)
            k++;
        memcpy(w, p, (size_t)k);
        w[k] = 0;
        if (i == nth || !p[k])
            break;
        p += k + 1;
    }
    if (!strcmp(w, "yes") || !strcmp(w, "retry"))
        return 0 | cUIState::kONNEXT << 8;
    if (!strcmp(w, "info") && kind == 1)
        return 2 | cUIState::kONNEXT << 8;
    return 0 | cUIState::kONPREV << 8;
}

/**
 * Round K5 (a test, a client): SSX3_CTM_MENU_TEST=TICK:FRAMES:KEY.KEY...[;...] presses the pad's KEYs (start, cross,
 * circle, triangle, square, up, down, left, right) one every FRAMES frames from world tick TICK on, the frames counted
 * while the world is frozen too: the pause menu and the map driven as a player would. Entry N (from 0, ';'-separated)
 * is the process's world segment N's; an empty entry presses nothing there.
 */
void MenuTestParse(const char* all)
{
    static int sSegments;                   // the process's world segments so far
    const char* e = all;
    for (int i = 0; e && i < sSegments; i++)
        e = (e = strchr(e, ';')) ? e + 1 : 0;
    sSegments++;
    static const struct {
        const char* name;
        int bits;
    } kKeys[] = {{"start", 0x0008}, {"up", 0x0010}, {"right", 0x0020}, {"down", 0x0040}, {"left", 0x0080},
                 {"triangle", 0x1000}, {"circle", 0x2000}, {"cross", 0x4000}, {"square", 0x8000}};
    int n = 0;
    sC.menuAt = -1;
    sC.menuKeys = sC.menuFrame = 0;
    if (!e || sscanf(e, "%d:%d:%n", &sC.menuAt, &sC.menuEvery, &n) != 2 || n <= 0 || sC.menuEvery < 1) {
        sC.menuAt = -1;
        return;
    }
    for (const char* p = e + n; *p && sC.menuKeys < (int)(sizeof sC.menuKey / sizeof sC.menuKey[0]);) {
        size_t len = strcspn(p, ".;");
        if (!len)
            break;
        for (unsigned k = 0; k < sizeof kKeys / sizeof kKeys[0]; k++)
            if (strlen(kKeys[k].name) == len && !strncmp(p, kKeys[k].name, len))
                sC.menuKey[sC.menuKeys++] = kKeys[k].bits;
        p += len + (p[len] == '.');
    }
    if (!sC.menuKeys)
        sC.menuAt = -1;
}

// ---- commands ------------------------------------------------------------------------------------------------

/**
 * Round K4: a Transport to PcCtmTransportArg @p arg (the authority's): a boundary when the ridden record may go there
 * (PcCtmTravelOk: no locked peak); else logged and nothing happens, on every machine alike (CTM3_TECH.md 3.3).
 * @return 1 taken, 0 refused
 */
int Transport(int arg, const char* who)
{
    char why[96];
    const int target = arg & 0xFF;
    if (!PcCtmTravelOk(target, why, sizeof why)) {
        HostLog("ctm", "a Transport to location %d refused (%s; %s)", target, why, who);
        return 0;
    }
    HostLog("ctm", "a Transport to location %d (start %d) from location %d at tick %d (%s)", target,
            PcCtmTransportStart(arg), sW.loc, Tick(), who);
    PcCtmBoundary(kPcCtmBoundaryTransport, arg, sW.loc);
    return 1;
}

/** This machine's command @p kind (@p arg): offline applied at once; a client sends it until answered. */
void Command(int kind, int arg)
{
    if (sC.authority) {                     // offline (a server has no local menu)
        if (kind == kPcCtmCmdPrompt)
            sC.localArg = arg;
        else if (kind == kPcCtmCmdQuit)
            PcCtmBoundary(kPcCtmBoundaryQuit, 0, sW.loc);
        else if (kind == kPcCtmCmdTransport)
            Transport(arg, "offline: the local menu");
        return;
    }
    sC.pendKind = kind;
    sC.pendArg = arg;
    sC.pendSeq = ++sC.seq & 0xFFFF;
    sC.pendTick = Tick();
    sC.pendFrames = 0;
    HostLog("ctm", "command %d (arg %#x, seq %d) at tick %d: sent to the server", kind, arg, sC.pendSeq, sC.pendTick);
}

void Echo(int slot, int kind, int arg, int seq, int tick)
{
    sC.echoKind = kind;
    sC.echoArg = arg;
    sC.echoSeq = seq;
    sC.echoTick = tick;
    sC.echoSlot = slot;
    sC.echoSends = 0;
    sC.echoFrames = kResend;                // (sent this frame)
}

/**
 * Round K5: the server's world runs again (a Quit or a Transport from the pause menu: the client's pause is over, and
 * the boundary is at a tick's end, which a frozen world never reaches).
 */
void Unfreeze(const char* why)
{
    if (!sC.frozen && sC.wantFreezeAt < 0)
        return;
    HostLog("ctm", "the world runs again after tick %d (%s; %.1f s paused)", Tick(), why,
            sC.frozen ? (HostMonotonicNs() - sC.frozenNs) / 1e9 : 0.0);
    sC.frozen = 0;
    sC.wantFreezeAt = -1;
}

/** The server: a client's command. */
void ServerCommand(int slot, int kind, int arg, int seq, int tick)
{
    if (kind == kPcCtmCmdHeld)
        return;                             // (a life sign only: the session counted it)
    if (PcCtmMissionServerCommand(slot, kind, arg, seq, tick))
        return;                             // round K10: a co-op Big Challenge offer's answer (its own sequence)
    if (sC.echoKind && sC.echoSeq == seq && sC.echoSlot == slot) {
        sC.echoSends = 0;                   // (a resend of one answered: answered again)
        return;
    }
    if (sC.srvSeqSeen && (short)(seq - sC.srvSeq) <= 0)
        return;                             // (an older command arriving late: its successor stands)
    sC.srvSeqSeen = 1;
    sC.srvSeq = seq;
    switch (kind) {
    case kPcCtmCmdPause:
        if (sC.frozen || sC.wantFreezeAt >= 0)
            return;
        sC.wantFreezeAt = tick > Tick() ? tick : Tick();
        sC.freezeSlot = slot;
        sC.freezeSeq = seq;
        HostLog("ctm", "slot %d's pause (seq %d, its tick %d): the world freezes after tick %d", slot, seq, tick,
                sC.wantFreezeAt);
        return;
    case kPcCtmCmdResume:
        if (sC.frozen)
            HostLog("ctm", "slot %d's resume (seq %d): the world runs again after tick %d (%.1f s paused)", slot, seq,
                    Tick(), (HostMonotonicNs() - sC.frozenNs) / 1e9);
        sC.frozen = 0;
        sC.wantFreezeAt = -1;
        Echo(slot, kPcCtmCmdResumed, 0, seq, Tick());
        return;
    case kPcCtmCmdPrompt:
        if (sC.promptKind < 0) {
            HostLog("ctm", "slot %d's prompt answer (seq %d) with no prompt open here (tick %d): ignored", slot, seq,
                    Tick());
            return;
        }
        if (ApplyPrompt(arg, "the client's command"))
            Echo(slot, kPcCtmCmdApplied, arg, seq, Tick());
        return;
    case kPcCtmCmdQuit:
        HostLog("ctm", "slot %d's Quit (seq %d) at tick %d", slot, seq, Tick());
        Unfreeze("its Quit");               // round K5: its tick runs (the boundary is at a tick's end)
        PcCtmBoundary(kPcCtmBoundaryQuit, 0, sW.loc);
        return;
    case kPcCtmCmdTransport:                // round K4: a boundary when the ridden record may go there
        Unfreeze("its Transport");          // round K5: the pause menu's Transport closed the client's pause
        Echo(slot, kPcCtmCmdTransported, Transport(arg, "the client's command"), seq, Tick());
        return;
    }
}

/** A client: the server's echo (kept until it can be applied: ClientApply). */
void ClientEcho(int kind, int arg, int seq, int tick)
{
    if (sC.pendKind && sC.pendSeq == seq)
        sC.pendKind = 0;                    // answered
    if (seq == sC.appliedSeq)
        return;                             // (a resend)
    sC.inKind = kind;
    sC.inArg = arg;
    sC.inSeq = seq;
    sC.inTick = tick;
}

/** A client: the kept echo, once it can be applied. */
void ClientApply()
{
    if (!sC.inKind)
        return;
    switch (sC.inKind) {
    case kPcCtmCmdFrozen:
        if (sC.localPause) {                // (a pause closed meanwhile: its resume follows)
            sC.frozen = 1;
            sC.frozenTick = sC.inTick;      // (at or after the tick it held at: runs on to it)
            HostLog("ctm", "the server froze the world after tick %d (seq %d; here tick %d)", sC.inTick, sC.inSeq,
                    Tick());
        }
        break;
    case kPcCtmCmdResumed:
        HostLog("ctm", "the server resumed the world after tick %d (seq %d)", sC.inTick, sC.inSeq);
        break;
    case kPcCtmCmdTransported:              // round K4: the session ends (the server's goodbye: netgame.cpp)
        HostLog("ctm", "the server %s the Transport (seq %d) at tick %d", sC.inArg ? "took" : "refused", sC.inSeq,
                sC.inTick);
        break;
    case kPcCtmCmdApplied:
        // at the prompt's frozen tick, every input up to it final: no rollback can go back past the answer
        if (Tick() != sC.inTick || sC.promptKind < 0 || PcNetConfirmedTick() < sC.inTick)
            return;
        ApplyPrompt(sC.inArg, "the server's echo");
        break;
    }
    sC.appliedSeq = sC.inSeq;
    sC.inKind = 0;
}

void Traffic(cGame* game)
{
    (void)game;
    int slot, kind, arg, seq, tick;
    while (PcNetCareerTake(&slot, &kind, &arg, &seq, &tick)) {
        if (PcNetIsServer())
            ServerCommand(slot, kind, arg, seq, tick);
        else if (!PcCtmMissionClientEcho(kind, arg, seq, tick))    // round K10: a co-op answer's tick
            ClientEcho(kind, arg, seq, tick);
    }
    if (!PcNetIsServer()) {
        ClientApply();
        if (sC.pendKind && sC.pendFrames++ % kResend == 0)
            PcNetCareerSend(0, sC.pendKind, sC.pendArg, sC.pendSeq, sC.pendTick);
        else if ((PcCtmPromptHolds() || PcCtmPauseHolds() || sC.localPause) && sC.heldFrames++ % kResend == 0)
            PcNetCareerSend(0, kPcCtmCmdHeld, 0, 0, Tick());   // alive while held (no inputs go meanwhile)

    }
    if (PcNetIsServer() && sC.echoKind && sC.echoSends < kEchoSends && ++sC.echoFrames >= kResend) {
        sC.echoFrames = 0;
        sC.echoSends++;
        PcNetCareerSend(sC.echoSlot, sC.echoKind, sC.echoArg, sC.echoSeq, sC.echoTick);
    }
}

} // namespace

extern "C" int PcCtmWorldOn(void)
{
    return sC.on && PcCtmOn();
}

extern "C" void PcCtmWorldBegin(int on, int humans, int location)
{
    memset(&sW, 0, sizeof sW);
    memset(&sC, 0, sizeof sC);
    sW.loc = -1;
    sW.pendLoc = -1;
    sW.loc1 = -1;
    sW.pendLoc1 = -1;
    sC.sectionWs = -1;
    sC.sectionLoc = -1;
    sC.wantFreezeAt = -1;
    sC.promptKind = -1;
    sC.localArg = -1;
    sC.appliedSeq = -1;
    sC.pauseAt = -1;
    sC.menuAt = -1;
    if (!on)
        return;
    sC.on = 1;
    sW.on = 1;
    sC.authority = !PcNetSessionOn() || PcNetIsServer();
    sW.loc = location;
    sW.loc1 = humans > 1 ? location : -1;  // round K9: the co-op partner starts where its host does
    sC.promptTest = getenv("SSX3_CTM_PROMPT");
    const char* lim = getenv("SSX3_CTM_PAUSE_LIMIT");       // a test: the pause's limit in seconds
    sC.pauseLimitS = lim && atoi(lim) > 0 ? atoi(lim) : kPauseLimitS;
    const char* pt = getenv("SSX3_CTM_PAUSE_TEST");         // a test (a client): "tick:frames"
    if (!pt || sscanf(pt, "%d:%d", &sC.pauseAt, &sC.pauseFrames) != 2)
        sC.pauseAt = -1;
    MenuTestParse(getenv("SSX3_CTM_MENU_TEST"));
    const char* ot = getenv("SSX3_CTM_OFFER_TEST");
    sC.offerAt = ot && atoi(ot) > 0 ? atoi(ot) : -1;
    // round K4 (tests): the ride into a course's start gate, which a world segment spawned at the course's gate cannot
    // ride into (Free Ride's course start is past it): SSX3_CTM_GATE_TEST=tick, the server's, a course (0-13) at its
    // descriptor's start -1 only
    const char* gt = getenv("SSX3_CTM_GATE_TEST");
    sC.gateAt = gt && *gt && location >= 0 && location <= 13 && PcCtmStartPoint() == -1 ? atoi(gt) : -1;
    // round K11 (tests): a co-op gate's ask at race tick T, as rider R's gate opens it (every machine: simulation)
    const char* ga = getenv("SSX3_CTM_GATE_ASK_TEST");
    sC.gateAskRider = 0;
    if (!ga || sscanf(ga, "%d:%d", &sC.gateAskAt, &sC.gateAskRider) < 1 || humans < 2)
        sC.gateAskAt = -1;
    sW.gateRider = -1;
    const char* tt = getenv("SSX3_CTM_TRANSPORT_TEST");     // round K4 (a client or offline): "tick:location[:start]"
    sC.transportStart = -1;
    if (!tt || sscanf(tt, "%d:%d:%d", &sC.transportAt, &sC.transportLoc, &sC.transportStart) < 2)
        sC.transportAt = -1;
    const char* pv = getenv("SSX3_CTM_PREVIEW_TEST");
    sC.previewTest = pv && atoi(pv) > 0;
    HostLog("ctm", "the world segment: %d human(s) at location %d; Big Challenges, the career's HUD, per-location "
            "collectibles' pools, boundaries at event gates and stations; %s", humans, sW.loc,
            sC.authority ? "commands decided here" : "commands sent to the server");
}

extern "C" void PcCtmBoundary(int kind, int arg, int location)
{
    if (!PcCtmWorldOn() || sW.boundary)
        return;
    sW.boundary = kind;
    sW.boundaryArg = arg;
    sW.boundaryLoc = location;
    sW.boundaryTick = AiTick();
    if (First())
        HostLog("ctm", "AI tick %d: a boundary request: %s (%d) at location %d: the segment ends at this tick's end",
                AiTick(), BoundaryName(kind), arg, location);
}

extern "C" int PcCtmBoundaryDue(char* why, int size)
{
    if (!PcCtmWorldOn() || !sW.boundary)
        return 0;
    switch (sW.boundary) {
    case kPcCtmBoundaryEvent:
        snprintf(sC.boundaryWhy, sizeof sC.boundaryWhy, "boundary: an event gate (mode %d) at location %d",
                 sW.boundaryArg, sW.boundaryLoc);
        break;
    case kPcCtmBoundaryStation:
        snprintf(sC.boundaryWhy, sizeof sC.boundaryWhy, "boundary: a station's menu (UserSelect %d) at location %d",
                 sW.boundaryArg, sW.boundaryLoc);
        break;
    case kPcCtmBoundaryTransport:           // round K4
        snprintf(sC.boundaryWhy, sizeof sC.boundaryWhy,
                 "boundary: Transport to location %d (start %d) from location %d", sW.boundaryArg & 0xFF,
                 PcCtmTransportStart(sW.boundaryArg), sW.boundaryLoc);
        break;
    case kPcCtmBoundaryDrop:                // round K4
        snprintf(sC.boundaryWhy, sizeof sC.boundaryWhy, "boundary: the rider dropped at location %d", sW.boundaryLoc);
        break;
    case kPcCtmBoundaryHub:                 // round K4
        snprintf(sC.boundaryWhy, sizeof sC.boundaryWhy, "boundary: the hub's end at location %d", sW.boundaryLoc);
        break;
    default:
        snprintf(sC.boundaryWhy, sizeof sC.boundaryWhy, "boundary: %s at location %d", BoundaryName(sW.boundary),
                 sW.boundaryLoc);
        break;
    }
    snprintf(why, (size_t)size, "%s", sC.boundaryWhy);
    if (First()) {
        // the hub's line (round K4 reads it): the kind, its argument, the location, the AI tick
        HostLog("ctm", "boundary %s arg %d location %d ai_tick %d race_tick %d", BoundaryName(sW.boundary),
                sW.boundaryArg, sW.boundaryLoc, sW.boundaryTick, Tick());
        PcCtmSegmentEnd(sC.boundaryWhy);   // the end commit names it (written before the session ends)
    }
    return 1;
}

extern "C" void PcCtmWorldActivate(int rider, int location)
{
    if (!PcCtmWorldOn() || location < 0 || location >= kLocations)
        return;
    if (rider == 0)
        sW.pendLoc = location;
    else if (rider == 1 && PcCtmCoop())
        sW.pendLoc1 = location;             // round K9: the co-op partner's own location (its record's)
}

/** Location @p loc's name (the game's location table), or "" outside the courses. */
const char* EventName(int loc)
{
    return loc >= 0 && loc <= 16 ? cBELibrary_locationDB[loc].locationName : "";
}

/**
 * Round K11 (CTM.md 2.6 model A, CTM3_DESIGN.md 5): the partner's answer to an open gate's ask, read at each tick's
 * end from its pad as the simulation fed it (rollback re-reads it): a new Cross joins (the event's boundary, as the
 * gate's own), a new Triangle or 10 s without an answer cancels the start for both (the gate rider rides on).
 */
void GateTick()
{
    if (sW.gateRider < 0)
        return;
    if (sW.boundary) {                      // (another boundary came first: the ask is moot)
        sW.gateRider = -1;
        return;
    }
    const int partner = 1 - sW.gateRider;
    PcPadSample p;
    const int held = PcRaceSampleAt(partner, Tick(), &p) ? (p.v[kPadCross] >= 0.5f) | (p.v[kPadTriangle] >= 0.5f) << 1
                                                          : 0;
    const int press = held & ~sW.gateHeld;
    sW.gateHeld = held;
    const int left = sW.gateTick + kGateAskTicks - AiTick();
    if (!(press & 3) && left > 0)
        return;
    const int join = (press & 1) != 0;
    if (First())
        HostLog("ctm", "co-op: tick %d: rider %d %s the gate's ask (rider %d's, mode %d at location %d)%s", Tick(),
                partner, join ? "joins" : press & 2 ? "declines (Not now)" : "did not answer", sW.gateRider,
                sW.gateMode, sW.gateLoc, join ? ": the event for both" : ": the start cancelled for both");
    const int mode = sW.gateMode, loc = sW.gateLoc;
    sW.gateRider = -1;
    if (join)
        PcCtmBoundary(kPcCtmBoundaryEvent, mode, loc);
}

extern "C" int PcCtmGateAsk(int mode, int location, int rider)
{
    if (!PcCtmWorldOn() || !PcCtmCoop())
        return 0;                           // (solo: the gate's boundary at once, as before)
    if (sW.boundary || sW.gateRider >= 0 || rider < 0 || rider > 1)
        return 1;                           // (one ask at a time; a boundary pending: nothing more)
    sW.gateRider = rider;
    sW.gateMode = mode;
    sW.gateLoc = location;
    sW.gateTick = AiTick();
    PcPadSample p;
    sW.gateHeld = PcRaceSampleAt(1 - rider, Tick(), &p) ? (p.v[kPadCross] >= 0.5f) | (p.v[kPadTriangle] >= 0.5f) << 1
                                                        : 0;
    if (First())
        HostLog("ctm", "co-op: AI tick %d: rider %d at an event gate (mode %d, location %d): the partner's card (Join "
                "/ Not now, %d s)", AiTick(), rider, mode, location, kGateAskTicks / 60);
    return 1;
}

extern "C" void PcCtmGateHudRender(struct cOVStateHUD1P* h)
{
    const int view = PcNetViewRider();
    if (!PcCtmWorldOn() || !PcCtmCoop() || sW.gateRider < 0 || view < 0 || view > 1 || !h)
        return;
    const int left = (sW.gateTick + kGateAskTicks - AiTick() + 59) / 60;
    char line[2][72];
    if (view == sW.gateRider) {
        snprintf(line[0], sizeof line[0], "Waiting for Partner");
        snprintf(line[1], sizeof line[1], "%d", left < 0 ? 0 : left);
    } else {
        snprintf(line[0], sizeof line[0], "Partner: %s", EventName(sW.gateLoc));
        snprintf(line[1], sizeof line[1], "Cross: Join   Triangle: Not now   %d", left < 0 ? 0 : left);
    }
    if (!PcNetCardBegin(h))
        return;
    const float white[4] = {1.0f, 1.0f, 1.0f, 1.0f};
    for (int i = 0; i < 2; i++)
        PcNetCardText(h, 1, line[i], 320.0f, 140.0f + 30.0f * i, 0, i ? 0.8f : 1.0f, white);
    PcNetCardEnd();
}

extern "C" int PcCtmWorldRiderLocation(int rider)
{
    return !PcCtmWorldOn() ? -1 : rider == 0 ? sW.loc : rider == 1 && PcCtmCoop() ? sW.loc1 : -1;
}

extern "C" int PcCtmWorldPoolOf(int location, unsigned int* ids)
{
    return PcCtmWorldOn() && location >= 0 && location < kLocations ? PoolOf(location, -1, ids) : 0;
}

extern "C" void PcCtmWorldTickEnd(struct cGame* game)
{
    (void)game;
    if (!PcCtmWorldOn())
        return;
    if (sW.pendLoc >= 0 && sW.pendLoc != sW.loc)
        ApplyLocation(sW.pendLoc);
    sW.pendLoc = -1;
    if (sW.pendLoc1 >= 0 && sW.pendLoc1 != sW.loc1)
        ApplyPartnerLocation(sW.pendLoc1);  // round K9: the co-op partner's record (its visited flag, last hub)
    sW.pendLoc1 = -1;
    if (sC.gateAskAt >= 0 && Tick() == sC.gateAskAt) {
        if (First())
            HostLog("ctm", "SSX3_CTM_GATE_ASK_TEST: tick %d: rider %d at an event gate (location %d)", Tick(),
                    sC.gateAskRider, PcCtmWorldRiderLocation(sC.gateAskRider));
        PcCtmGateAsk(0, PcCtmWorldRiderLocation(sC.gateAskRider), sC.gateAskRider);
    }
    GateTick();                             // round K11: the partner's answer to a gate's ask
    if (sC.offerAt >= 0 && Tick() == sC.offerAt && WM() && WM()->World) {
        // the test: the first Big Challenge of the rider's location offered, as its trigger script does (every
        // machine at this tick: simulation)
        const int n = (int)WM()->World->m_pWorldCache->m_WorldView.getNumSections();
        for (int i = 0; i < n; i++)
            if (WM()->World->getNumMissionScripts(i) > 0 && HasSection(sW.loc, i)) {
                const tWScriptMissionData* defs = (const tWScriptMissionData*)(unsigned long)
                                                       WM()->World->getMissionScripts(i);  // (returns the address)
                if (First())
                    HostLog("ctm", "SSX3_CTM_OFFER_TEST: tick %d: section %d's Big Challenge %u offered (location %d)",
                            Tick(), i, defs->ProcessId, sW.loc);
                cWScriptMan_doMissionCmd(WM(), (int)defs->ProcessId, kMissionCmd_MenuStart, 0);
                break;
            }
    }
}

extern "C" void PcCtmCollectSection(int ws, struct cCollectPool* pool)
{
    if (!PcCtmWorldOn())
        return;
    if (ws < 0) {
        sC.sectionWs = -1;
        sC.sectionLoc = -1;
        SetLocation(sW.loc);
        unsigned int ids[kPoolIds];
        const int n = PoolOf(sW.loc, -1, ids);
        int same = n == pool->NumInstIds;
        for (int i = 0; same && i < n; i++)
            same = ids[i] == pool->InstIds[i];
        if (!same && First() && sC.poolLogs++ < 8)
            HostLog("ctm", "location %d's pool: %d instances kept, %d rebuilt from the sections' records (%s)", sW.loc,
                    pool->NumInstIds, n, n > pool->NumInstIds ? "a commit's section added some" : "DIFFERENT");
        RebuildPool(sW.loc);                // (a commit's sections may add to the rider's location's pool)
        return;
    }
    // the location whose record decides: the rider's next location if the section is in it, else its current one,
    // else the lowest location with the section (a location left behind, or one beside the path)
    const int next = PcNetFreeRideRiderLocation(0, 1), cur = PcNetFreeRideRiderLocation(0, 0);
    int loc = next >= 0 && HasSection(next, ws) ? next : cur >= 0 && HasSection(cur, ws) ? cur : -1;
    if (loc < 0 && PcCtmCoop()) {           // round K9: else the co-op partner's next or current location
        const int n1 = PcNetFreeRideRiderLocation(1, 1), c1 = PcNetFreeRideRiderLocation(1, 0);
        loc = n1 >= 0 && HasSection(n1, ws) ? n1 : c1 >= 0 && HasSection(c1, ws) ? c1 : -1;
    }
    for (int l = 0; loc < 0 && l < kLocations; l++)
        if (HasSection(l, ws))
            loc = l;
    if (loc < 0)
        loc = sW.loc;
    sC.sectionWs = ws;
    sC.sectionLoc = loc;
    SetLocation(loc);
    unsigned int ids[kPoolIds];
    const int n = PoolOf(loc, ws, ids);
    pool->init();
    if (n > 0) {
        pool->PoolId = 0;
        for (int i = 0; i < n; i++)
            pool->InstIds[i] = ids[i];
        pool->NumInstIds = n;
    }
}

extern "C" int PcCtmCollectInst(unsigned int inst)
{
    if (!PcCtmWorldOn())
        return 0;
    for (int i = 0; i < sW.n; i++)
        if (sW.id[i] == inst)
            return 1;                       // (a section's scripts run once; a repeat is no new instance)
    if (sW.n >= kMaxCollect) {
        if (First())
            HostLog("ctm", "the collectibles' records are full (%d): instance %#x has no pool", kMaxCollect, inst);
        return 0;
    }
    const int ws = sC.sectionWs >= 0 ? sC.sectionWs : (int)(inst & 0xFF);
    if (First() && sC.sectionWs >= 0 && (int)(inst & 0xFF) != ws)
        HostLog("ctm", "collectible %#x registered by section %d's scripts lies in section %d (kept with %d)", inst,
                ws, inst & 0xFF, ws);
    sW.id[sW.n] = inst;
    sW.ws[sW.n++] = (unsigned char)ws;
    return 1;
}

extern "C" int PcCtmHold(struct cGame* game)
{
    (void)game;
    if (PcCtmDropHolds())
        return 1;                           // round K4: an absent human holds the world (any career segment)
    if (!PcCtmWorldOn() || PcRollbackResimulating())
        return 0;
    if (!PcNetSessionOn() || !PcNetIsServer())
        return 0;                           // (a client holds under its pause menu: PcCtmPauseHolds)
    if (PcCtmPromptHolds())
        return 1;                           // a pausing prompt: held at its tick until the answer's command
    if (sC.frozen && !sW.boundary
        && (HostMonotonicNs() - sC.frozenNs) / 1000000000ull >= (unsigned long long)sC.pauseLimitS) {
        HostLog("ctm", "the solo pause passed %d s: the segment commits and ends (the user's answer 17 in CTM3)", sC.pauseLimitS);
        sW.boundary = kPcCtmBoundaryPause;  // (no tick runs while frozen: ended here, at the frozen tick)
        sW.boundaryLoc = sW.loc;
        sW.boundaryTick = AiTick();
        char why[160];
        PcCtmBoundaryDue(why, sizeof why);
        PcRaceSessionOver(why);
        return 1;
    }
    return sC.frozen;
}

extern "C" int PcCtmServerFrame(void)
{
    const bool world = PcCtmWorldOn() && PcNetSessionOn() && PcNetIsServer();
    if (world) {
        Traffic(0);                         // (first: a Quit's or a Transport's boundary before an absence's hold)
        PcCtmMissionFrame(0);               // round K10: the co-op answers' echoes to both clients
    }
    if (PcCtmDropHold())
        return 1;                           // round K4: an absent human, an event's Quit, the hub's end (ctm.cpp)
    if (!world)
        return 0;
    if (sC.gateAt >= 0 && AiTick() >= sC.gateAt && !sW.boundary) {  // round K4 (tests): a course's gate
        HostLog("ctm", "SSX3_CTM_GATE_TEST: the course's gate at AI tick %d (location %d)", AiTick(), sW.loc);
        sC.gateAt = -1;
        PcCtmBoundary(kPcCtmBoundaryEvent, 0, sW.loc);
    }
    if (sC.wantFreezeAt >= 0 && Tick() >= sC.wantFreezeAt && !sC.frozen) {
        sC.frozen = 1;
        sC.frozenTick = Tick();
        sC.frozenNs = HostMonotonicNs();
        sC.wantFreezeAt = -1;
        Echo(sC.freezeSlot, kPcCtmCmdFrozen, 0, sC.freezeSeq, Tick());
        HostLog("ctm", "the world freezes after tick %d (the solo pause)", Tick());
    }
    return sC.frozen || PcCtmPromptHolds();
}

extern "C" int PcCtmRollbackCrossesAnswer(int fromTick)
{
    for (int i = sC.ansN - 1; i >= 0 && i >= sC.ansN - 16; i--)
        if (sC.ansTick[i & 15] >= fromTick)
            return 1;
    return 0;
}

extern "C" int PcCtmPromptHolds(void)
{
    int kind;
    return PcCtmWorldOn() && cPauseState_StackIdx > 0 && cPauseState_Stack[cPauseState_StackIdx] == 3 && FindPrompt(&kind);
}

extern "C" int PcCtmPauseHolds(void)
{
    if (!PcCtmWorldOn() || sC.authority)
        return 0;
    unsigned int f = PcRollbackFrameNo();
    if (PcRollbackResimulating()) {         // a rollback's re-run: the frames its first run held, held again
        for (int i = sC.heldN - 1; i >= 0 && i >= sC.heldN - kHeldRuns; i--)
            if (f >= sC.heldA[i % kHeldRuns] && f <= sC.heldB[i % kHeldRuns])
                return 1;
        return 0;
    }
    if (!(sC.localPause && sC.frozen && Tick() >= sC.frozenTick))
        return 0;
    int last = (sC.heldN - 1) % kHeldRuns;
    if (sC.heldN && (f == sC.heldB[last] || f == sC.heldB[last] + 1)) {
        sC.heldB[last] = f;
    } else {
        sC.heldA[sC.heldN % kHeldRuns] = sC.heldB[sC.heldN % kHeldRuns] = f;
        sC.heldN++;
    }
    return 1;
}

extern "C" void PcCtmFrame(struct cGame* game)
{
    if (!PcCtmWorldOn())
        return;
    if (PcRollbackResimulating()) {         // a rollback's re-run: a prompt answered at this tick is answered again
        int kind;
        if (cPauseState_StackIdx > 0 && cPauseState_Stack[cPauseState_StackIdx] == 3 && FindPrompt(&kind))
            for (int i = sC.ansN - 1; i >= 0 && i >= sC.ansN - 16; i--)
                if (sC.ansTick[i & 15] == Tick()) {
                    ApplyPrompt(sC.ansArg[i & 15], "re-simulated");
                    break;
                }
        return;
    }
    // a pausing prompt open here (the game's own pause holds the world at one tick on every machine)
    int kind = -1;
    const bool open = cPauseState_StackIdx > 0 && cPauseState_Stack[cPauseState_StackIdx] == 3 && FindPrompt(&kind);
    if (open && sC.promptKind < 0) {
        sC.promptKind = kind;
        sC.promptTick = Tick();
        sC.promptFrames = 0;
        HostLog("ctm", "tick %d (AI tick %d): a Big Challenge %s is open: the world waits for its answer (a command)",
                Tick(), AiTick(), kind ? "failed card" : "offer");
        if (sC.previewTest && kind == 0 && WM()) {
            const bool shown = WM()->previewLocalMission();     // S21: refused in a career segment (career_preview)
            HostLog("ctm", "SSX3_CTM_PREVIEW_TEST: the preview %s", shown ? "RAN: FAILED" : "was refused: ok");
        }
    } else if (!open) {
        sC.promptKind = -1;
    }
    if (open)
        sC.promptFrames++;
    if (PcNetSessionOn() && !PcNetIsServer())
        Traffic(game);                      // (the server's: PcCtmServerFrame, before its frame closes)
    PcCtmMissionFrame(game);                // round K10: a co-op Big Challenge offer's answer, its resends
    // the tests' local choices (as the player's menu would make them)
    if (open && sC.promptTest && !(PcNetSessionOn() && PcNetIsServer()) && sC.promptFrames == kPromptTestFrames
        && !sC.pendKind && sC.localArg < 0) {
        const int arg = TestAnswer(sC.promptAnswered++, kind);
        HostLog("ctm", "SSX3_CTM_PROMPT: answer %d (choice %d, event %d)", sC.promptAnswered, arg & 0xFF, arg >> 8);
        Command(kPcCtmCmdPrompt, arg);
    }
    if (sC.localArg >= 0) {                 // offline: the local answer, at once
        const int arg = sC.localArg;
        sC.localArg = -1;
        if (open)
            ApplyPrompt(arg, "offline: the local menu");
    }
    if (sC.transportAt >= 0 && game && Tick() >= sC.transportAt && !(PcNetSessionOn() && PcNetIsServer())) {
        HostLog("ctm", "SSX3_CTM_TRANSPORT_TEST: Transport to location %d (start %d) at tick %d", sC.transportLoc,
                sC.transportStart, Tick());
        sC.transportAt = -1;
        PcCtmLocalTransport(sC.transportLoc, sC.transportStart);
    }
    if (!sC.authority && sC.pauseAt >= 0 && game && Tick() >= sC.pauseAt) {
        if (!sC.pauseFrame) {               // the test: Start opens the pause menu (pause_open: PcCtmLocalPause)
            HostLog("ctm", "SSX3_CTM_PAUSE_TEST: Start at tick %d; Return after %d frames", Tick(), sC.pauseFrames);
            PlatInputTestPress(0, kStartButton, kTestPressFrames);
        } else if (sC.pauseFrame == sC.pauseFrames) {
            PlatInputTestPress(0, kCrossButton, kTestPressFrames);     // Return (the menu's first row)
            sC.pauseAt = -1;
        }
        sC.pauseFrame++;
    }
    if (!sC.authority && sC.menuAt >= 0 && game && (sC.menuFrame > 0 || Tick() >= sC.menuAt)) {
        if (sC.menuFrame % sC.menuEvery == 0) {     // round K5: the menus by the pad (the world may be frozen)
            const int k = sC.menuFrame / sC.menuEvery;
            HostLog("ctm", "SSX3_CTM_MENU_TEST: press %d of %d (%#x) at tick %d", k + 1, sC.menuKeys, sC.menuKey[k],
                    Tick());
            PlatInputTestPress(0, (unsigned int)sC.menuKey[k], kTestPressFrames);
            if (k + 1 >= sC.menuKeys)
                sC.menuAt = -1;
        }
        sC.menuFrame++;
        static int sWas = -1;                       // the map's place in its menus, logged as it moves
        const int now = cUITemplate_MAP_mMapState | cUITemplate_MAP_mMapStyle << 4 | cUITemplate_MAP_mPeak << 8
                        | cUITemplate_MAP_mSelectedEvent << 12 | (cOVStateManager_pauseOverlayActive() ? 1 << 20 : 0);
        if (now != sWas)
            HostLog("ctm", "SSX3_CTM_MENU_TEST: the map's state %d, style %d, peak %d, event %d; pause menu %d",
                    now & 15, now >> 4 & 15, now >> 8 & 15, now >> 12 & 15, now >> 20 & 1);
        sWas = now;
    }
    if (sC.localPause && cOVStateManager_pauseOverlayActive())
        sC.menuSeen = 1;
    else if (sC.localPause && sC.menuSeen)
        PcCtmLocalPause(0);                 // the pause menu closed (Return)
}

extern "C" void PcCtmLocalPause(int open)
{
    if (!PcCtmWorldOn() || sC.authority || (open != 0) == (sC.localPause != 0))
        return;
    if (PcCtmCoop())
        return;                             // round K9: co-op: the world runs on under one player's menu (the freeze
                                            // when both pause: round K12, CTM3_TECH.md 11)
    sC.localPause = open != 0;
    if (open) {
        sC.menuSeen = 0;
        sC.frozen = 1;                      // held here at once (pause_live); the server's echo may move it ahead
        sC.frozenTick = Tick();
        Command(kPcCtmCmdPause, 0);
    } else {
        sC.frozen = 0;                      // runs on at once (its inputs reach the server ahead of its resume)
        Command(kPcCtmCmdResume, 0);
    }
}

extern "C" int PcCtmLocalQuit(void)
{
    if (!PcCtmWorldOn() && !(PcCtmOn() && PcCtmEventOn() && PcNetSessionOn() && !PcNetIsServer()))
        return 0;                           // (round K4: an event segment's Quit is a command too: ctm.cpp)
    if (!PcCtmWorldOn()) {
        PcNetCareerSend(0, kPcCtmCmdQuit, 0, ++sC.seq & 0xFFFF, Tick());
        PcNetCareerSend(0, kPcCtmCmdQuit, 0, sC.seq & 0xFFFF, Tick());
        return 0;
    }
    if (!sC.authority) {
        PcNetCareerSend(0, kPcCtmCmdQuit, 0, ++sC.seq & 0xFFFF, Tick());
        PcNetCareerSend(0, kPcCtmCmdQuit, 0, sC.seq & 0xFFFF, Tick());
    }
    return 0;                               // (the pause menu's own Quit follows: the client leaves)
}

extern "C" int PcCtmLocalTransport(int location, int start)
{
    if (!PcCtmWorldOn() || location < 0 || location >= kLocations - 1 || start < -1 || start > 250)
        return 0;
    Command(kPcCtmCmdTransport, PcCtmTransportArg(location, start));
    return 1;
}

extern "C" int PcHook_ctm_transport(int location, int event)
{
    if (!PcCtmWorldOn())
        return 0;
    HostLog("ctm", "the map's Transport to location %d%s at tick %d", location, event ? ", its event" : "", Tick());
    PcCtmLocalPause(0);                     // (its resume is overtaken: the Transport unfreezes the server's world)
    if (location >= 0 && location < kLocations - 1)
        Command(kPcCtmCmdTransport, PcCtmTransportArg(location, event ? kPcCtmStartEvent : -1));
    return 1;
}

extern "C" int PcCtmWorldBoundaryPending(void)
{
    return PcCtmWorldOn() && sW.boundary != 0;
}

extern "C" void PcCtmWorldEndNow(int kind)
{
    if (!PcCtmWorldOn())
        return;
    if (!sW.boundary) {                     // (no tick runs any more: ended here, after the last simulated tick)
        sW.boundary = kind;
        sW.boundaryArg = 0;
        sW.boundaryLoc = sW.loc;
        sW.boundaryTick = AiTick();
    }
    char why[160];
    PcCtmBoundaryDue(why, sizeof why);
    PcRaceSessionOver(why);
}

/**
 * career_prompt (cOVState_BIGCHALLENGE_START / _FAIL::onWidgetEvent; pc_hook.h): in a career world segment the local
 * menu's choice becomes a command (applied at the frozen tick on every machine, through this same function with the
 * hook passing); nothing is done now.
 */
extern "C" int PcHook_career_prompt(int kind, void* overlay, struct cUIThing* item, unsigned int msg)
{
    (void)overlay;
    if (!PcCtmWorldOn() || sC.applying || !item)
        return 0;
    if (msg != (unsigned int)cUIState::kONNEXT && msg != (unsigned int)cUIState::kONPREV)
        return 0;                           // (no other event acts)
    if (sC.pendKind == kPcCtmCmdPrompt)
        return 1;                           // (one answer in flight)
    HostLog("ctm", "the %s's local choice %d (event %u): a command", kind ? "failed card" : "offer", item->mMiscData,
            msg);
    Command(kPcCtmCmdPrompt, (item->mMiscData & 0xFF) | (int)msg << 8);
    return 1;
}

extern "C" void PcCtmDiag(int what, unsigned int a, int b)
{
    static int lines;
    if (!DiagOn() || PcRollbackResimulating() || lines >= 4000 || !WM())
        return;
    lines++;
    if (what == 0)
        HostLog("ctm", "pool: location %d bit %d inst %#x (AI tick %d%s)", cBELibrary_raceDB.iLocationIdx,
                WM()->CollectPools[0].NumInstIds, a, AiTick(), PcCtmWorldOn() && sC.sectionWs >= 0 ? ", a commit's section" : "");
    else
        HostLog("ctm", "money: location %d kind %u $%d (AI tick %d)", cBELibrary_raceDB.iLocationIdx, a, b, AiTick());
}

extern "C" void PcCtmWorldRollRange(unsigned int* lo, unsigned int* hi)
{
    *lo = (unsigned int)(unsigned long)&sW;
    *hi = PcCtmWorldOn() ? *lo + (unsigned int)sizeof sW : *lo;
}

extern "C" unsigned int PcCtmWorldHash(unsigned int h)
{
    if (!PcCtmWorldOn())
        return h;
    const int w[] = {sW.loc, sW.pendLoc, sW.boundary, sW.boundaryArg, sW.boundaryLoc, sW.n, sW.loc1, sW.pendLoc1,
                     sW.gateRider, sW.gateMode, sW.gateLoc, sW.gateTick, sW.gateHeld};
    const unsigned int n = PcCtmCoop() ? 13 : 6;    // (round K9: the partner's two, K11: the gate's ask, in co-op only)
    for (unsigned int i = 0; i < n; i++)
        h = (h ^ (unsigned int)w[i]) * 16777619u;
    for (int i = 0; i < sW.n; i++)
        h = (h ^ sW.id[i] ^ ((unsigned int)sW.ws[i] << 24)) * 16777619u;
    return h;
}
