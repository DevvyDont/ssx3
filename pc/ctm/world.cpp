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
#include "ai/rider.h"
#include "be/beintnewrace.h"
#include "bx/math3d.h"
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
#include "../net/nethub.h"
#include "../net/protocol.h"
#include "../net/race.h"
#include "../net/rollback.h"
#include "../net/teamui.h"
#include "ctm.h"
#include "event.h"
#include "eventvote.h"
#include "gear.h"
#include "event_peak.h"
#include "record.h"
#include "world.h"
#include "coophud.h"
#include "coopmission.h"

extern "C" char* getenv(const char* name);  // not <stdlib.h>: its ulong clashes with common.h's
extern "C" int PcNetServerSlotState(int slot);         // pc/net/netgame.cpp (round K4)
extern "C" int PcNetServerSlotHasInput(int slot, int tick);
extern "C" int atoi(const char* s);
extern cBERaceDB cBELibrary_raceDB;
signed char cBELibrary_getCharacterID(int index);
extern void* cWScriptMan_TheWScriptMan;
extern "C" void* cBE_getBE();
struct cBEInterface;
cBEInterface* cBE_getInterface_Fv(void* be, int kind) __asm__("cBE_getInterface__Fv");
extern "C" void cWScriptMan_purgeMissions(void* a) __asm__("purgeMissions__11cWScriptMan");
extern "C" void cWScriptMan_setupMissions(void* a) __asm__("setupMissions__11cWScriptMan");
extern "C" void cBENewPlayerInterface_setLastHub(void* player, int a, int b);
extern "C" void cBENewPlayerInterface_setFirstTimeOnTrack(void* iface, int a1, int a2, int a3);
extern "C" void cBENewPlayerInterface_setIsFirstTimeWC(void* iface, int i, int a)
    __asm__("setIsFirstTimeWC__21cBENewPlayerInterfaceib");    // round K14 (S13)
extern "C" int cBENewPlayerInterface_isFirstTimeWC(void* iface, int i)
    __asm__("isFirstTimeWC__C21cBENewPlayerInterfacei");
extern "C" int cWScriptMan_isLocalMissionActive(void* self) __asm__("isLocalMissionActive__C11cWScriptMan");
extern "C" void cWScriptMan_doMissionCmd(void* p, int a, int b, int c) __asm__("doMissionCmd__11cWScriptManUiii");
extern "C" int cOVStateManager_pauseOverlayActive(void);
extern "C" void cWScriptMan_failActiveLocalMission(void* self)
    __asm__("failActiveLocalMission__11cWScriptMan");                // round K14: a Session point's
extern "C" int PcNetPathsSession(struct cRider* rider, int id);                // pc/net/marathon.cpp (round K14)
extern "C" int PcNetPathsBeside(struct cRider* rider, int mate, const float* pos, const float* dir);
extern "C" int PcNetFreeRideFollow(int rider, int mate);                       // pc/net/freeride.cpp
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
extern "C" int PcNetWaitsForPartner(int slot);          // pc/net/netgame.cpp: the partner's player is absent

namespace {

enum {
    kMaxCollect = 1024,             ///< the instances recorded for the pools (about 30 a location, 23 locations)
    kLocations = 23,                ///< eBELocationID's
    kPoolIds = 64,                  ///< cCollectPool::InstIds
    kHubFirst = 17, kHubLast = 21,  ///< the five stations (kLOCATIONTYPE_HUB: cBELibrary_locationDB)
    kBackcountryFirst = 14, kBackcountryLast = 16,  ///< round K14: the peaks' backcountries (UserSelect's rule)
    kResetRiders = 6,               ///< round K14's reset test: a race's riders
    kResend = 6,                    ///< frames between a command's (or an echo's) resends
    kEchoSends = 20,                ///< an echo's sends
    kHeldRuns = 8,                  ///< the held frames' runs a client keeps (a rollback reaches back a few seconds)
    kPauseLimitS = 600,             ///< the user's answer 17 (CTM3): 10 minutes paused end the segment
    kPromptTestFrames = 30,         ///< SSX3_CTM_PROMPT: frames a prompt shows before the test's answer
    kStartButton = 0x0008,          ///< PlatInputTestPress's button word: Start, Cross
    kCrossButton = 0x4000,
    kTestPressFrames = 4,
    kGateAskTicks = 600,            ///< round K11: the gate's ask waits 10 s for the partner's answer (CTM.md 2.6)
    kGatePassTicks = 600,           ///< round K18b: after an event alone, a gate in the first 10 s passes (PcCtmGateAsk)
    kPadTriangle = 8,               ///< the pad sample's values (cInputPad order, host/plat/input.c): Triangle, Cross
    kPadCross = 10,
    kPadLeftDown = 23,              ///< round COCHAL: the left stick back (CruiseBrake: the input map's LStickD)
    kUserSelect = 4,                ///< a lodge's door: the game's UserSelect menu (a station boundary's argument)
    kDoorAgainTicks = 300,          ///< round COLODGE: a lodge's door asks again once its rider was away from it so long
    kVoteBusy = 4,                  ///< round COCHAL: a question's outcome: the partner has a Big Challenge, not asked
    kVoteTicks = 900,               ///< round K12: a Transport proposal waits 15 s for the partner (CTM3_DESIGN.md 7)
    kVoteShowTicks = 180,           ///< round K12: "Partner declined" / "No answer" on the proposer's screen, 3 s
    kPcCtmTransportLocked = 3,      ///< round K11b: ProposeTransport's (and kPcCtmCmdTransported's arg): refused, the
                                    ///< host's record has the backcountry event locked
    kVoteLead = 30,                 ///< round K12: the server opens a proposal this far ahead (its echo's way)
    kSched = 160,                   ///< round K12: the scheduled parks and proposals a process keeps (by tick)
    kOut = 32,                      ///< round K12: the server's co-op echoes in flight (each to one slot)
    kSeen = 160,                     ///< round K12: a client's scheduled echoes already taken (their server sequence)
    kParkAnim = 5,                  ///< round K12: a parked rider's pose (putAtStartpoint's: on the ground)
    kRegroupWaitS = 60,             ///< round K12: a regroup waits at most this long for a staying rider's challenge
    kResumeWaitMs = 2000,           ///< round K12: a co-op Return's wait for the partner's inputs, at most
    kFreezeLead = 30,               ///< round K12: the co-op freeze's tick ahead of the server's (both clients hold
                                    ///< there: they run ahead of it)
    kAwayRing = 256,                ///< round CTMDROP1: ticks of the slots' flags kept (the session's kNetRing)
    kAwayParkTicks = 150,           ///< ... absent this long (after the session's 0.5 s: 3 s of silence) parks a rider
    kTrail = 4, kTrailTicks = 30,   ///< ... each rider's last places on the ground, one each half second
    kParkLead = 15                  ///< round K12: a park's tick ahead of the server's (its echo before its hash)
};

const unsigned long long kLockedShowNs = 3000000000ull;   ///< round K11b: "Event locked" shows 3 s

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
    // round K12: the co-op park (CTM3_TECH.md 5.6) and the Transport vote (CTM3_DESIGN.md 7)
    int parked[2];                  ///< PcCtmParkKind per rider (0: riding)
    int parkTick[2];                ///< the race tick it parked at
    unsigned int parkSeq[2];        ///< the commit its park made (its record's last file in this segment)
    float parkPos[2][4];            ///< where it is held (its position at the park)
    float parkDir[2][2];            ///< its facing then (putAt's direction)
    int gateOutRider, gateOutcome, gateEnd; ///< round DUOUI: the last ask's: its rider, 1 join / 2 no / 3 none, AI tick
    int voteRider;                  ///< a proposal's rider (-1: none open)
    int voteArg, voteTick, voteHeld;    ///< its PcCtmTransportArg, the AI tick it opened at, the partner's buttons
    int voteOutRider, voteOutcome, voteEnd; ///< the last one's: its rider, 1 accepted / 2 declined / 3 none, AI tick
    int voteLodge;                  ///< round COLODGE: 1: that question is the lodge's (voteArg its station)
    int doorFree[2];                ///< ... the AI tick from which each rider's lodge door asks (again)
    int awayTicks[2];               ///< round CTMDROP1: ticks in a row the rider's player has been absent
    struct Trail { float pos[3], dir[2]; int loc; } trail[2][kTrail];   ///< each rider's last places on the ground
    int trails[2];                  ///< places recorded (the newest at (trails - 1) % kTrail)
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
    int sessionAt, sessionId;       ///< round K14: SSX3_CTM_SESSION_TEST=tick:point (a client or offline: the
                                    ///< map's Yes)
    int menuAt, menuEvery, menuFrame, menuKeys, menuKey[24];  ///< round K5: SSX3_CTM_MENU_TEST (a client)
    int gateAt;                     ///< round K4: SSX3_CTM_GATE_TEST=tick (the server, a course's world at its gate)
    int gateAskAt;                  ///< round K11: SSX3_CTM_GATE_ASK_TEST=tick[:rider] (co-op, every machine)
    int lodge[8][2], lodges;        ///< round K12: SSX3_CTM_LODGE_TEST=tick[:rider],... (co-op, every machine)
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
    // round K12 (co-op): each slot's command sequence on the server, the pauses, the scheduled parks and proposals
    int srvSeqS[kPcCtmSlots], srvSeqSeenS[kPcCtmSlots];
    int paused[2];                  ///< the server: each co-op player's pause menu open (the world freezes when both)
    struct Sched { int tick, kind, slot, arg, seq; } sched[kSched];  ///< kind 2 a proposal,
                                    ///< (round K14: 4 a Session point, arg: the point)
    int scheds;
    struct Out { int slot, kind, arg, seq, tick, sends, frames; } out[kOut];    ///< the server's co-op echoes
    int outs;
    int srvBc;                      ///< the server's own sequence for co-op echoes (0x8000 | n)
    int seen[kSeen], seenN;         ///< a client: the scheduled echoes taken (their sequence)
    int srvInSeen, srvInSeq;        ///< a client: the newest server-numbered echo taken (co-op)
    int heldTickS[kPcCtmSlots];     ///< the server: each client's tick as its last life sign said (co-op resume)
    int resumeWait;                 ///< the server: a co-op Return taken: frozen until both clients' inputs are in
    unsigned long long resumeNs;
    int regroupLogged;
    int parkLogged[2];
    int joinedAt;                   ///< round K12b: a snapshot joiner: -1 joining, else its snapshot's race tick (0:
                                    ///< none); echoes of ticks up to it are in the state it restored
    unsigned long long lockedNs;    ///< round K11b: "Event locked" on this machine's screen until then (0: none; the
                                    ///< host's record has the proposed backcountry event locked)
};
WCfg sC;

/** Round CTMDROP1: the slots' flags by tick (PcCtmWorldSetAway); fed again by a rollback, never rolled back. */
struct AwayIn { int tick, flags; };
AwayIn sAway[2][kAwayRing];

int Tick()
{
    return PcRaceTick();
}

/** Rider @p k's flags at this tick (kNetSlotAuto, kNetSlotAbsent); 0 offline. */
int AwayNow(int k)
{
    const int t = Tick();
    return t >= 0 && k >= 0 && k < 2 && sAway[k][t % kAwayRing].tick == t ? sAway[k][t % kAwayRing].flags : 0;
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

/**
 * Round K14: rider @p rider's first-time flag (its record's bFirstTimeWorldCircuit; -1: every rider of the race)
 * cleared, as the offline career's section load does when a rider rides into another location or a Transport takes
 * it there (cGFSectionLoadState::gainFocus: setIsFirstTimeWC(i, 0) for each of the race's riders). Read from the
 * record at the segment's start (a new career's first ride: the drop-off at Happiness, cRider::initAlways), it now
 * leaves the record where offline's would.
 */
void ClearFirstTime(int rider)
{
    void* player = cBE_getInterface_Fv(cBE_getBE(), 1);
    for (int i = 0; i < cBENewRaceInterface_newRace.iNumberRiders && i < 6; i++) {
        if ((rider >= 0 && i != rider) || !cBENewPlayerInterface_isFirstTimeWC(player, i))
            continue;
        cBENewPlayerInterface_setIsFirstTimeWC(player, i, 0);
        if (First())
            HostLog("ctm", "AI tick %d: rider %d's first time in the career over (its record's bFirstTimeWorldCircuit "
                    "0, as offline's section load)", AiTick(), i);
    }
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
    ClearFirstTime(0);              // round K14: the section load's (another location)
    RebuildPool(loc);
    const int active = WM() ? cWScriptMan_isLocalMissionActive(WM()) : 0;
    PcCtmMissionLocationLeft(0);    // round K10b: a co-op world ends rider 0's challenge only (coopmission.cpp)
    cWScriptMan_purgeMissions(WM());
    cWScriptMan_setupMissions(WM());
    if (First() && DiagOn() && WM())
        for (unsigned int i = 0; i < WM()->CollectPools[0].NumInstIds; i++)
            HostLog("ctm", "pool rebuilt: location %d bit %u inst %#x", loc, i,
                    WM()->CollectPools[0].InstIds[i].m_uiRID);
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
    ClearFirstTime(1);              // round K14: the section load's, its own
    PcCtmMissionLocationLeft(1);    // round K10b: its running Big Challenge ends, as rider 0's (coopmission.cpp)
    if (First())
        HostLog("ctm", "AI tick %d: the partner's location %d -> %d (its record: visited%s)", AiTick(), was, loc,
                loc >= kHubFirst && loc <= kHubLast ? ", the last hub" : "");
}

} // namespace

extern "C" void PcNetFreeRideStartAgain(struct cGame* game, int rider);     // pc/net/freeride.cpp
extern "C" int PcNetFreeRideSpawnOf(int rider, float* xy);
extern "C" int PcCtmRiderPlace(int rider, float* xyz);                      // (below)

/**
 * Round K16: a first visit opens with the game's scripts (a new career's first ride: 15 s of helicopter), which hold
 * and place one rider, the career's own: rider 0. The partner stood free on its start all that time and slid off: two
 * new players began their first ride together 280 m apart. Once the scripts have put the host on its start (before
 * that it stands wherever they need it), or at the first shared tick at the latest (@p start), a partner far from it
 * starts as the host does (cRider::initAlways: its own record's drop-off, or its place beside the host's). Before the
 * race's ticks every machine runs the same ones, so the place is the same everywhere.
 */
extern "C" void PcCtmPartnerPlace(struct cGame* game, int start)
{
    if (!PcCtmWorldOn() || !game || !game->AI || game->AI->NumberOfRidersAllocated < 2)
        return;
    const float kApart = 1500.0f;           // (cm; the starts stand 250 to 330 apart)
    float a[3], b[3], s[2];
    if (!PcCtmRiderPlace(0, a) || !PcCtmRiderPlace(1, b))
        return;
    const float dx = a[0] - b[0], dy = a[1] - b[1];
    if (dx * dx + dy * dy <= kApart * kApart)
        return;
    if (!start && (!PcNetFreeRideSpawnOf(0, s) || (a[0] - s[0]) * (a[0] - s[0]) + (a[1] - s[1]) * (a[1] - s[1])
                                                      > 0.25f * kApart * kApart))
        return;                             // (the host is still in the opening)
    PcNetFreeRideStartAgain(game, 1);
    if (First())
        HostLog("ctm", "co-op: the partner rode off during the opening (%.0f from the host): put back at the start",
                __builtin_sqrtf(dx * dx + dy * dy));
}

extern "C" void PcCtmPartnerStart(int loc)
{
    if (loc < 0 || loc >= kLocations)
        return;
    void* player = cBE_getInterface_Fv(cBE_getBE(), 1);
    const bool hub = loc >= kHubFirst && loc <= kHubLast;
    if (hub)
        cBENewPlayerInterface_setLastHub(player, 1, loc);
    cBENewPlayerInterface_setFirstTimeOnTrack(player, 0, 1, loc);
    if (First())
        HostLog("ctm", "co-op: the start at location %d in the partner's record too: visited%s", loc,
                hub ? ", the last hub" : "");
}

namespace {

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
    case kPcCtmBoundaryRegroup: return "regroup";   // round K12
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
 * is the process's world segment N's; an empty entry presses nothing there. A rider coming back into a running segment
 * (round LODGE2) presses once it rides again.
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


// ---- round K12: the co-op park, the Transport vote, the scheduled commands ---------------------------------------

/** Rider @p k (0, 1) of the co-op world, or 0. */
cRider* RiderOf(int k)
{
    cGame* g = SSXApp ? SSXApp->Game : 0;
    return g && g->AI && k >= 0 && k < 2 && k < g->AI->NumberOfPlayersAllocated ? g->AI->Riders[k] : 0;
}

/**
 * Rider @p k's Cross (1) and Triangle (2) as the simulation fed its pad at this tick. The bot answers nothing: both
 * read as held, so the player who is back must press anew (round CTMDROP1).
 */
int AnswerPad(int k)
{
    PcPadSample p;
    if (AwayNow(k) & kNetSlotAuto)
        return 3;
    return PcRaceSampleAt(k, Tick(), &p) ? (p.v[kPadCross] >= 0.5f) | (p.v[kPadTriangle] >= 0.5f) << 1 : 0;
}

/**
 * What rider @p k newly presses of its answers (AnswerPad's), @p held its last. Round COLODGE: nothing while the bot has
 * it: a player whose connection broke off while it was asked answered Yes (the bot's 3 after its own 0).
 */
int AnswerPress(int k, int* held)
{
    const int was = *held;
    *held = AnswerPad(k);
    return AwayNow(k) & kNetSlotAuto ? 0 : *held & ~was;
}

/** Location @p loc's name (the game's location table: the courses, the backcountry, the stations), or "". */
const char* PlaceName(int loc)
{
    return loc >= 0 && loc < kLocations - 1 ? cBELibrary_locationDB[loc].locationName : "";
}

/** Round K13: the partner's park notice (pc/ctm/coophud.cpp) as it shows: 0 when rider @p k is no longer parked so. */
int ParkText(char* out, int size, int k, int kind, int unused)
{
    (void)unused;
    if (k < 0 || k > 1 || sW.parked[k] != kind)
        return 0;
    char name[32];
    PcCtmPartnerName(k, name, sizeof name);
    snprintf(out, size, kind == kPcCtmParkLodge ? "LODGE|%s" : "CONNECTION|%s|_Dropped", name);
    return 1;
}

/**
 * Rider @p k parks (kind @p kind; simulation state, at a tick's end, the first run and any re-run alike): it is held
 * where it is from here (HoldParked), its pads neutral (race.cpp), no contact (format.cpp), its record earning nothing
 * (coop.cpp, coopmission.cpp), its running Big Challenge ended as a location change ends it, an ask it is part of
 * closed; the commit at this tick's end writes its record one last time (its progress to here: CTM3_TECH.md 11).
 */
void Park(int k, int kind)
{
    cRider* r = RiderOf(k);
    if (!PcCtmCoop() || !r || sW.parked[k] || kind <= kPcCtmParkNone)
        return;
    sW.parked[k] = kind;
    sW.parkTick[k] = Tick();
    sW.parkSeq[k] = PcCtmCommitNow();
    sW.parkPos[k][0] = r->mPosition.x;
    sW.parkPos[k][1] = r->mPosition.y;
    sW.parkPos[k][2] = r->mPosition.z;
    sW.parkPos[k][3] = 1.0f;
    const t4vect& f = r->mMatrix.row[1];
    const float len = f.x * f.x + f.y * f.y;
    sW.parkDir[k][0] = len > 1e-6f ? f.x : 0.0f;
    sW.parkDir[k][1] = len > 1e-6f ? f.y : 1.0f;
    PcCtmMissionLocationLeft(k);            // (its challenge, offer or retry card ends: K10b's location change)
    if (sW.voteRider == 1 - k && sW.voteLodge) {    // round COLODGE: nobody is there to say yes: in, on its own
        sW.voteRider = -1;
        PcCtmBoundary(kPcCtmBoundaryStation, kUserSelect, sW.voteArg);
    }
    if (sW.voteRider >= 0) {                // (a proposal it made or must answer is moot)
        sW.voteOutRider = sW.voteRider;
        sW.voteOutcome = 3;
        sW.voteEnd = AiTick();
        sW.voteRider = -1;
    }
    if (sW.gateRider >= 0)
        sW.gateRider = -1;
    if (PcNetViewRider() == 1 - k)          // round K13: the partner's notice on this screen (presentation)
        PcCtmNoticeFmt(kPcCtmNoticePark, k * 4 + kind, Tick(), ParkText, k, kind, 0);
    if (First())                            // the hub's line (round K12 reads it): the slot, the kind, the place
        HostLog("ctm", "park slot %d kind %s location %d race_tick %d commit %u: rider %d is held where it is (%s; the "
                "partner rides on)", PcCtmCareerSlot(k), kind == kPcCtmParkLodge ? "lodge" : "drop",
                k == 0 ? sW.loc : sW.loc1, Tick(), sW.parkSeq[k], k,
                kind == kPcCtmParkLodge ? "its player shops in the lodge" : "its player dropped");
}

/**
 * Round CTMDROP1: rider @p k, back from a drop, beside its partner: where the partner was on the ground some two
 * seconds ago in the location it rides now (else where it is), on that location's paths, under its sky.
 */
void Beside(int k)
{
    cRider *r = RiderOf(k), *mate = RiderOf(1 - k);
    if (!r || !mate)
        return;
    const int loc = PcNetFreeRideRiderLocation(1 - k, 0);
    float pos[3] = {mate->mPosition.x, mate->mPosition.y, mate->mPosition.z};
    float dir[2] = {mate->mMatrix.row[1].x, mate->mMatrix.row[1].y};
    for (int i = sW.trails[1 - k] < kTrail ? 0 : sW.trails[1 - k] - kTrail; i < sW.trails[1 - k]; i++) {
        const WSim::Trail& t = sW.trail[1 - k][i % kTrail];
        if (t.loc != loc)
            continue;
        memcpy(pos, t.pos, sizeof pos);
        memcpy(dir, t.dir, sizeof dir);
        break;                              // (the oldest)
    }
    PcNetFreeRideFollow(k, 1 - k);
    if (!PcNetPathsBeside(r, 1 - k, pos, dir) && First())
        HostLog("ctm", "co-op: rider %d could not be put beside its partner: it rides on where it parked", k);
    sW.trails[k] = 0;
}

/**
 * Rider @p k rides again from this tick's end (every machine): round CTMDROP1, its player is back after a drop, beside
 * the partner (Beside); round LODGE1, back from its lodge, on its own: at the station's start, as the game's own
 * entry to one (cRider::initAlways: session point 0, off at 30 km/h; at the door it stood against the building and
 * hardly got away), on the career its visit @p ver left it (0: nothing changed).
 */
void Unpark(int k, int ver)
{
    if (k < 0 || k > 1 || !sW.parked[k])
        return;
    const int lodge = sW.parked[k] == kPcCtmParkLodge;
    const int changed = lodge && ver > 0 && PcCtmSwapApply(k, ver);
    if (lodge) {
        cRider* r = RiderOf(k);
        if (r && !PcNetPathsSession(r, 0)) {        // (no such point: at the door, turned round)
            const t4Vector pos(sW.parkPos[k][0], sW.parkPos[k][1], sW.parkPos[k][2], 1.0f);
            const t4Vector dir(-sW.parkDir[k][0], -sW.parkDir[k][1], 0.0f, 0.0f);
            r->putAt(pos, dir, 0.0f, kParkAnim);
        }
    } else {
        Beside(k);
    }
    sW.parked[k] = 0;
    if (First())                            // the hub's line (round K12b reads it): the slot rides and earns again
    {
        char hex[65] = "-";
        if (changed)
            PcCtmHex(PcCtmSwapCareer(k, ver)->hash, hex);
        HostLog("ctm", "unpark slot %d race_tick %d career %s after commit %u: rider %d rides again (%s; parked at "
                "tick %d)", PcCtmCareerSlot(k), Tick(), hex, PcCtmCommitsNow(), k, lodge
                ? "back from its lodge, at the station's start" : "its player is back, beside the partner",
                sW.parkTick[k]);
        const cRider* r = RiderOf(k);
        int at[7];
        PcRaceAttributes(k, r ? cBELibrary_getCharacterID(r->mAIIndex) : -1, at);
        HostLog("ctm", "rider %d rides on attributes %d %d %d %d %d %d %d from race tick %d", k, at[0], at[1], at[2],
                at[3], at[4], at[5], at[6], Tick());
    }
}

/**
 * Round CTMDROP1, each tick's end in a co-op world: a rider whose player has been absent for kAwayParkTicks parks; one
 * parked so rides again at the first tick its player rides (the session's handover). From the frames' flags alone, so
 * every machine does it at the same tick, the one that was gone too (it catches up over it). The bot of a player who
 * is there (a desync, a catch-up) parks nobody.
 */
void AwayTick()
{
    for (int k = 0; k < 2; k++) {
        const int f = AwayNow(k);
        cRider* r = RiderOf(k);
        sW.awayTicks[k] = (f & kNetSlotAbsent) && sW.parked[k] != kPcCtmParkLodge ? sW.awayTicks[k] + 1 : 0;
        if (!sW.parked[k] && sW.awayTicks[k] >= kAwayParkTicks && !sW.boundary)
            Park(k, kPcCtmParkDrop);
        else if (sW.parked[k] == kPcCtmParkDrop && !(f & (kNetSlotAuto | kNetSlotAbsent)) && !sW.boundary)
            Unpark(k, 0);
        if (r && !sW.parked[k] && Tick() % kTrailTicks == 0 && r->getMotionState() == MS_Ground) {
            WSim::Trail& t = sW.trail[k][sW.trails[k]++ % kTrail];
            t.pos[0] = r->mPosition.x, t.pos[1] = r->mPosition.y, t.pos[2] = r->mPosition.z;
            t.dir[0] = r->mMatrix.row[1].x, t.dir[1] = r->mMatrix.row[1].y;
            t.loc = PcNetFreeRideRiderLocation(k, 0);
        }
    }
}

/** Each tick's end: the parked riders held where they parked (velocity 0, on the ground's pose). */
void HoldParked()
{
    for (int k = 0; k < 2; k++) {
        cRider* r = sW.parked[k] ? RiderOf(k) : 0;
        if (!r)
            continue;
        t4Vector pos;
        pos.x = sW.parkPos[k][0];
        pos.y = sW.parkPos[k][1];
        pos.z = sW.parkPos[k][2];
        pos.w = 1.0f;
        const t4Vector dir(sW.parkDir[k][0], sW.parkDir[k][1], 0.0f, 0.0f);
        r->putAt(pos, dir, 0.0f, kParkAnim);
    }
}

/** Rider @p k's question opens now (simulation state; every machine): a Transport (PcCtmTransportArg @p arg), or with
 *  @p lodge the lodge at station @p arg (round COLODGE: it stands still meanwhile, PcCtmWorldRiderStop). */
void OpenVote(int k, int arg, int lodge)
{
    const char* const what = lodge ? "lodge" : "Transport";
    if (sW.boundary || sW.voteRider >= 0 || sW.gateRider >= 0 || k < 0 || k > 1 || sW.parked[k] || sW.parked[1 - k])
        return;
    if (PcCtmMissionHolds(k)) {             // round COCHAL: the menu was open as its challenge began
        if (First())
            HostLog("ctm", "co-op: tick %d: rider %d's %s refused: it has a Big Challenge", Tick(), k, what);
        return;
    }
    if (PcCtmMissionHolds(1 - k)) {
        // round COCHAL: the partner's challenge is not disturbed by a card (Cross, its Yes, is the jump): the proposer
        // reads why, the partner that it was asked
        sW.voteArg = arg;
        sW.voteLodge = lodge;
        sW.voteTick = AiTick();
        sW.voteOutRider = k;
        sW.voteOutcome = kVoteBusy;
        sW.voteEnd = AiTick();
        if (PcNetViewRider() == 1 - k) {
            char name[32], line[96];
            PcCtmPartnerName(k, name, sizeof name);
            snprintf(line, sizeof line, lodge ? "LODGE|%s wants to go in|%s" : "TRANSPORT|%s wants to go to|%s", name,
                     PlaceName(arg & 0xFF));
            PcCtmNotice(kPcCtmNoticeVote, arg, Tick(), line);
        }
        if (First())
            HostLog("ctm", "co-op: tick %d: rider %d's %s at location %d not asked: rider %d has a Big Challenge",
                    Tick(), k, what, arg & 0xFF, 1 - k);
        return;
    }
    sW.voteRider = k;
    sW.voteLodge = lodge;
    sW.voteArg = arg;
    sW.voteTick = AiTick();
    sW.voteHeld = AnswerPad(1 - k);
    if (First() && lodge)
        HostLog("ctm", "co-op: tick %d: rider %d at the lodge's door (location %d): it stands, the partner's card "
                "(Yes / No, %d s)", Tick(), k, arg, kVoteTicks / 60);
    else if (First())
        HostLog("ctm", "co-op: tick %d: rider %d proposes a Transport to location %d (start %d): the partner's card "
                "(Accept / Decline, %d s)", Tick(), k, arg & 0xFF, PcCtmTransportStart(arg), kVoteTicks / 60);
}

/**
 * Each tick's end: the partner's answer to an open proposal, read from its pad as the simulation fed it (the gate
 * ask's way: a rollback re-reads it): a new Cross accepts (the Transport's boundary for both), a new Triangle declines,
 * 15 s without an answer drops it.
 */
void VoteTick()
{
    if (sW.voteRider < 0)
        return;
    if (sW.boundary) {
        sW.voteRider = -1;
        return;
    }
    const int partner = 1 - sW.voteRider;
    const int press = AnswerPress(partner, &sW.voteHeld);
    const int left = sW.voteTick + kVoteTicks - AiTick();
    if (!(press & 3) && left > 0)
        return;
    const int accept = (press & 1) != 0;
    if (First())
        HostLog("ctm", "co-op: tick %d: rider %d %s rider %d's %s location %d%s", Tick(), partner,
                accept ? "accepts" : press & 2 ? "declines" : "did not answer", sW.voteRider,
                sW.voteLodge ? "lodge at" : "Transport to", sW.voteArg & 0xFF,
                accept ? ": both go" : ": both ride on");
    sW.voteOutRider = sW.voteRider;
    sW.voteOutcome = accept ? 1 : press & 2 ? 2 : 3;
    sW.voteEnd = AiTick();
    const int arg = sW.voteArg;
    sW.doorFree[sW.voteRider] = AiTick() + kDoorAgainTicks;
    sW.voteRider = -1;
    if (accept && sW.voteLodge)
        PcCtmBoundary(kPcCtmBoundaryStation, kUserSelect, arg);     // round COLODGE: both into the lodge
    else if (accept)
        PcCtmBoundary(kPcCtmBoundaryTransport, arg, sW.loc);
}

/** Keeps scheduled command @p c (once; the oldest dropped when full). */
void SchedKeep(const WCfg::Sched& c)
{
    for (int i = 0; i < sC.scheds; i++)
        if (sC.sched[i].seq == c.seq && sC.sched[i].kind == c.kind && sC.sched[i].tick == c.tick)
            return;
    if (sC.scheds >= kSched) {
        memmove(&sC.sched[0], &sC.sched[1], (kSched - 1) * sizeof sC.sched[0]);
        sC.scheds--;
    }
    sC.sched[sC.scheds++] = c;
}

/**
 * Round K14: rider @p k's Session point @p id (a scheduled command, at its tick's end: first runs and re-runs alike),
 * as the offline cGFSessionTeleportState for that rider only: its active Big Challenge failed (in co-op its own bank),
 * then put at the point of the location whose paths it rides (pc/net/marathon.cpp). The offline state's partial
 * restart of the whole game and its white fade stay out (the world is both riders').
 */
void Session(int k, int id)
{
    cAI* const ai = SSXApp && SSXApp->Game ? SSXApp->Game->AI : 0;
    cRider* const rd = ai && k >= 0 && k < ai->NumberOfRidersAllocated ? ai->Riders[k] : 0;
    if (!rd || sW.boundary || (PcCtmCoop() && sW.parked[k & 1]))
        return;
    if (PcCtmCoop() && PcCtmMissionHolds(k)) {  // round COCHAL: as offline, whose menu has no Session in a challenge
        if (First())
            HostLog("ctm", "tick %d: rider %d's Session point %d refused: it has a Big Challenge", Tick(), k, id);
        return;
    }
    PcHook_career_event_rider(rd, 1);
    cWScriptMan_failActiveLocalMission(cWScriptMan_TheWScriptMan);
    PcHook_career_event_rider(rd, 0);
    const int ok = id > 0 ? PcNetPathsSession(rd, id) : 0;
    if (First())
        HostLog("ctm", "tick %d: rider %d's Session point %d: %s", Tick(), k, id,
                ok ? "put there, its challenge failed" : "no such point here (its challenge failed)");
}

/** The scheduled commands due at this tick (its end; first runs and re-runs alike). */
void SchedDue()
{
    const int t = Tick();
    for (int i = 0; i < sC.scheds; i++)
        if (sC.sched[i].tick == t) {
            if (sC.sched[i].kind == 2)
                OpenVote(sC.sched[i].slot, sC.sched[i].arg, 0);
            else if (sC.sched[i].kind == 3)
                Unpark(sC.sched[i].slot, sC.sched[i].arg);
            else if (sC.sched[i].kind == 4)
                Session(sC.sched[i].slot, sC.sched[i].arg);
        }
}

/** The server: an echo of a co-op command or schedule to slot @p slot (resent kEchoSends times). */
void OutQueue(int slot, int kind, int arg, int seq, int tick)
{
    const bool pause = kind == kPcCtmCmdFrozen || kind == kPcCtmCmdResumed || kind == kPcCtmCmdPauseNoted;
    int n = 0;                              // (the finished ones out; a pause's state replaces that slot's last)
    for (int i = 0; i < sC.outs; i++) {
        const WCfg::Out& o = sC.out[i];
        const bool same = o.slot == slot && (o.kind == kPcCtmCmdFrozen || o.kind == kPcCtmCmdResumed
                                             || o.kind == kPcCtmCmdPauseNoted);
        if (o.sends < kEchoSends && !(pause && same))
            sC.out[n++] = o;
    }
    sC.outs = n;
    if (sC.outs >= kOut)                    // (full: the oldest out)
        memmove(&sC.out[0], &sC.out[1], --sC.outs * sizeof sC.out[0]);
    WCfg::Out& o = sC.out[sC.outs++];
    o.slot = slot;
    o.kind = kind;
    o.arg = arg;
    o.seq = seq;
    o.tick = tick;
    o.sends = 0;
    o.frames = kResend;                     // (sent this frame)
}

/** The server's next sequence number of its own (the co-op echoes: never a client's). */
int ServerSeq()
{
    return 0x8000 | (++sC.srvBc & 0x7FFF);
}

/**
 * The server or offline: command @p kind (2 proposal, 3 unpark, 4 Session point: a solo world's too) for rider
 * @p slot (@p arg) at race tick @p at, kept and told to every client (one past it rolls back to it).
 */
void Decide(int kind, int slot, int arg, int at)
{
    WCfg::Sched c = {at, kind, slot, arg, ServerSeq()};
    SchedKeep(c);
    HostLog("ctm", "%s%s for rider %d scheduled at tick %d", PcCtmCoop() ? "co-op: " : "",
            kind == 3 ? "an unpark" : kind == 4 ? "a Session point" : "a Transport proposal", slot, at);
    if (!(PcNetSessionOn() && PcNetIsServer()))
        return;
    const int k = kind == 3 ? kPcCtmCmdUnparkAt : kind == 4 ? kPcCtmCmdSessionAt
                  : slot ? kPcCtmCmdVoteAt1 : kPcCtmCmdVoteAt0;
    const int a = kind == 4 || kind == 3 ? slot | arg << 1 : arg;
    for (int s = 0; s < 2; s++)
        if (PcCtmCareerSlot(s) >= 0)
            OutQueue(PcCtmCareerSlot(s), k, a, c.seq, at);
}

/** A client: a scheduled command's echo (kinds kPcCtmCmdVoteAt0/1, UnparkAt, SessionAt). @return 1 taken here */
int ClientSchedEcho(int kind, int arg, int seq, int tick)
{
    if (kind != kPcCtmCmdVoteAt0 && kind != kPcCtmCmdVoteAt1 && kind != kPcCtmCmdUnparkAt
        && kind != kPcCtmCmdSessionAt)
        return 0;
    if (sC.joinedAt > 0 && tick <= sC.joinedAt)
        return 1;                           // round K12b: in the snapshot a join restored
    if (kind == kPcCtmCmdUnparkAt) {        // round K12b
        WCfg::Sched u = {tick, 3, arg & 1, arg >> 1, seq};
        for (int i = 0; i < sC.seenN && i < kSeen; i++)
            if (sC.seen[i] == seq)
                return 1;
        sC.seen[sC.seenN++ % kSeen] = seq;
        SchedKeep(u);
        HostLog("ctm", "co-op: the server scheduled the unpark of rider %d at tick %d (here tick %d)%s", u.slot, tick,
                Tick(), Tick() >= tick ? ": rolled back to it" : "");
        if (Tick() >= tick && PcRaceAiTick(tick - 1) >= 0)
            PcRollbackRequest(PcRaceAiTick(tick - 1));
        return 1;
    }
    for (int i = 0; i < sC.seenN && i < kSeen; i++)
        if (sC.seen[i] == seq)
            return 1;                       // (a resend)
    sC.seen[sC.seenN++ % kSeen] = seq;
    const bool two = kind == kPcCtmCmdSessionAt;    // (arg: the rider | its value << 1)
    WCfg::Sched c = {tick, two ? 4 : 2, two ? arg & 1
                     : kind == kPcCtmCmdVoteAt1, two ? arg >> 1 : arg, seq};
    SchedKeep(c);
    const int now = Tick();
    HostLog("ctm", "%sthe server scheduled %s for rider %d at tick %d (here tick %d)%s", PcCtmCoop() ? "co-op: " : "",
            c.kind == 4 ? "a Session point" : "a Transport proposal", c.slot, tick, now,
            now >= tick ? ": rolled back to it" : "");
    if (now >= tick) {
        const int ai = PcRaceAiTick(tick - 1);
        if (ai >= 0)
            PcRollbackRequest(ai);
    }
    return 1;
}

/** A command's slot index into the per-slot sequences (0 for anything out of range). */
int SlotIx(int slot)
{
    return slot >= 0 && slot < kPcCtmSlots ? slot : 0;
}

/** The co-op rider of human slot @p slot (0, 1), or -1. */
int RiderOfSlot(int slot)
{
    return PcCtmCareerSlot(0) == slot ? 0 : PcCtmCareerSlot(1) == slot ? 1 : -1;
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
    const int kind = PcCtmTransportEvent(arg);  // round K3e: a backcountry event only where the record unlocked it
    if (!PcCtmTravelOk(target, why, sizeof why)
        || (kind > 0 && !PcCtmPeakUnlocked(kind, target, PcCtmCareerCharacter(0), why, sizeof why))) {
        HostLog("ctm", "a Transport to location %d refused (%s; %s)", target, why, who);
        return 0;
    }
    HostLog("ctm", "a Transport to location %d (start %d) from location %d at tick %d (%s)", target,
            PcCtmTransportStart(arg), sW.loc, Tick(), who);
    PcCtmBoundary(kPcCtmBoundaryTransport, arg, sW.loc);
    return 1;
}

/**
 * Round K12 (CTM3_DESIGN.md 7: every move a proposal the partner accepts): rider @p k's Transport
 * (PcCtmTransportArg @p arg) in a co-op world opens a proposal at race tick @p at on every machine, when the ridden
 * record may go there; with the partner parked (dropped, or in the lodge) it is a Transport at once, the riding rider's
 * own (the hub starts the next segment for the riders who ride). @return 0 refused, 1 a Transport, 2 proposed
 */
int ProposeTransport(int k, int arg, int at, const char* who)
{
    char why[96];
    const int target = arg & 0xFF;
    if (!PcCtmTravelOk(target, why, sizeof why)) {
        HostLog("ctm", "a Transport to location %d refused (%s; %s)", target, why, who);
        return 0;
    }
    // round K11b: a backcountry event (a rival event, a peak run) on the host's mountain (CTM3_DESIGN.md 2.3 A): the
    // host's record must have it open (the solo Transport's check: else refused, "Event locked" on the proposer's
    // screen); the partner's record locked is carried (it rides the host's event, paid by its own record's walk)
    const int kind = PcCtmTransportEvent(arg);
    if (kind > 0) {
        if (!PcCtmPeakUnlockedFor(0, kind, target, PcCtmCareerCharacter(0), why, sizeof why)) {
            HostLog("ctm", "rider %d's Transport to event %d at location %d refused: the host's record has it locked "
                    "(%s; the host's mountain; %s)", k, kind, target, why, who);
            return kPcCtmTransportLocked;
        }
        if (!PcCtmPeakUnlockedFor(1, kind, target, PcCtmCareerCharacter(1), why, sizeof why))
            HostLog("ctm", "rider %d's Transport to event %d at location %d: the partner's record has it locked (%s): "
                    "carried, the host's mountain (%s)", k, kind, target, why, who);
    }
    if (k < 0 || k > 1 || sW.parked[k])
        return 0;
    if (PcCtmMissionHolds(k)) {             // round COCHAL
        HostLog("ctm", "rider %d's Transport to location %d refused: it has a Big Challenge (%s)", k, target, who);
        return 0;
    }
    if (sW.parked[1 - k])
        return Transport(arg, who);
    if (sW.boundary || sW.voteRider >= 0 || sW.gateRider >= 0) {
        HostLog("ctm", "rider %d's Transport to location %d refused (an ask or a boundary is open; %s)", k, target,
                who);
        return 0;
    }
    Decide(2, k, arg, at);
    return 2;
}

/** This machine's command @p kind (@p arg): offline applied at once; a client sends it until answered. */
void Command(int kind, int arg)
{
    if (sC.authority) {                     // offline (a server has no local menu)
        if (kind == kPcCtmCmdPrompt)
            sC.localArg = arg;
        else if (kind == kPcCtmCmdQuit)
            PcCtmBoundary(kPcCtmBoundaryQuit, 0, sW.loc);
        else if (kind == kPcCtmCmdTransport && PcCtmCoop()) {   // round K12: the co-op vote (the view rider's)
            if (ProposeTransport(PcNetViewRider() == 1 ? 1 : 0, arg, Tick() + 1, "offline: the local menu")
                == kPcCtmTransportLocked)
                sC.lockedNs = HostMonotonicNs() + kLockedShowNs;    // round K11b: the notice (this screen's)
        }
        else if (kind == kPcCtmCmdTransport)
            Transport(arg, "offline: the local menu");
        else if (kind == kPcCtmCmdSession)  // round K14: the view rider's Session point (the next tick's end)
            Decide(4, PcCtmCoop() && PcNetViewRider() == 1 ? 1 : 0, arg, Tick() + 1);
        return;
    }
    sC.pendKind = kind;
    sC.pendArg = arg;
    sC.pendSeq = ++sC.seq & 0xFFFF;
    sC.pendTick = Tick();
    sC.pendFrames = 0;
    HostLog("ctm", "command %d (arg %#x, seq %d) at tick %d: sent to the server", kind, arg, sC.pendSeq, sC.pendTick);
}

void OutQueue(int slot, int kind, int arg, int seq, int tick);

void Echo(int slot, int kind, int arg, int seq, int tick)
{
    if (PcCtmCoop()) {                      // round K12: co-op: each client's echoes apart (two can be on the way)
        OutQueue(slot, kind, arg, seq, tick);
        return;
    }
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
    sC.resumeWait = 0;
}

/** Round K12: the co-op world's state of the pauses at tick @p at to both clients (the origin's with its seq). */
void CoopEchoBothAt(int slot, int kind, int seq, int at)
{
    Echo(slot, kind, 0, seq, at);
    for (int s = 0; s < 2; s++)
        if (PcCtmCareerSlot(s) >= 0 && PcCtmCareerSlot(s) != slot)
            OutQueue(PcCtmCareerSlot(s), kind, 0, ServerSeq(), at);
}

void CoopEchoBoth(int slot, int kind, int seq)
{
    CoopEchoBothAt(slot, kind, seq, Tick());
}

/**
 * Round K12, the server in a co-op world (CTM3_TECH.md 11): a pause freezes the world only when both players
 * pause (until then its menu runs over the live world, its rider on neutral pads); either one's Return runs it for
 * both; a Quit is that player's leaving (the boundary's argument: its slot); a Transport is a proposal. @return 1 taken
 */
int CoopServerCommand(int slot, int kind, int arg, int seq, int tick)
{
    const int k = RiderOfSlot(slot);
    if (k < 0)
        return 0;
    switch (kind) {
    case kPcCtmCmdPause:
        sC.paused[k] = 1;
        if (sC.paused[1 - k] && !sC.frozen && sC.wantFreezeAt < 0) {
            // every machine holds at one tick (the solo pause's rule: the client's hold is the server's freeze), so
            // the freeze is stamped ahead of both clients (they run ahead of the server) and told to both at once
            const int at = Tick() + kFreezeLead;
            sC.wantFreezeAt = tick > at ? tick : at;
            sC.freezeSlot = slot;
            sC.freezeSeq = seq;
            CoopEchoBothAt(slot, kPcCtmCmdFrozen, seq, sC.wantFreezeAt);
            HostLog("ctm", "co-op: slot %d's pause (seq %d): both players paused: the world freezes after tick %d",
                    slot, seq, sC.wantFreezeAt);
        } else {
            HostLog("ctm", "co-op: slot %d's pause (seq %d) at tick %d: the world runs on until the partner pauses",
                    slot, seq, Tick());
            Echo(slot, kPcCtmCmdPauseNoted, 0, seq, Tick());
        }
        return 1;
    case kPcCtmCmdResume:
        sC.paused[k] = 0;
        if (sC.frozen || sC.wantFreezeAt >= 0) {
            HostLog("ctm", "co-op: slot %d's resume (seq %d) after tick %d (%.1f s frozen): both clients run on; the "
                    "server once their inputs are in", slot, seq, Tick(),
                    sC.frozen ? (HostMonotonicNs() - sC.frozenNs) / 1e9 : 0.0);
            sC.wantFreezeAt = -1;
            if (sC.frozen) {                // (the partner learns it from the echo: the server waits for its inputs,
                sC.resumeWait = 1;          // else they would be late: the server's bot, a desync)
                sC.resumeNs = HostMonotonicNs();
            }
            CoopEchoBoth(slot, kPcCtmCmdResumed, seq);
        } else {
            Echo(slot, kPcCtmCmdResumed, 0, seq, Tick());
        }
        return 1;
    case kPcCtmCmdQuit:
        HostLog("ctm", "co-op: slot %d's Quit (seq %d) at tick %d: it leaves the session", slot, seq, Tick());
        sC.paused[k] = 0;
        if (sC.frozen)
            CoopEchoBoth(slot, kPcCtmCmdResumed, ServerSeq());
        Unfreeze("its Quit");
        PcCtmBoundary(kPcCtmBoundaryQuit, slot, k == 0 ? sW.loc : sW.loc1);
        return 1;
    case kPcCtmCmdSession:                  // round K14: that rider's Session point, both worlds at the same tick
        sC.paused[k] = 0;                   // (the map's Yes closed its pause menu: its Resume is overtaken)
        if (sC.frozen)
            CoopEchoBoth(slot, kPcCtmCmdResumed, ServerSeq());
        Unfreeze("its Session point");
        Decide(4, k, arg, Tick() + kVoteLead);
        return 1;
    case kPcCtmCmdTransport: {
        sC.paused[k] = 0;                   // (the map's Yes closed its pause menu: its Resume is overtaken)
        if (sC.frozen)
            CoopEchoBoth(slot, kPcCtmCmdResumed, ServerSeq());
        Unfreeze("its Transport");
        const int r = ProposeTransport(k, arg, Tick() + kVoteLead, "the client's command");
        Echo(slot, kPcCtmCmdTransported, r, seq, Tick());
        return 1;
    }
    }
    return 0;
}

/** The server: a client's command. */
void ServerCommand(int slot, int kind, int arg, int seq, int tick)
{
    if (kind == kPcCtmCmdHeld) {
        sC.heldTickS[SlotIx(slot)] = tick;  // (round K12: where it holds: a co-op Return waits for its next input)
        return;                             // (a life sign only: the session counted it)
    }
    if (PcCtmMissionServerCommand(slot, kind, arg, seq, tick))
        return;                             // round K10: a co-op Big Challenge offer's answer (its own sequence)
    if (sC.echoKind && sC.echoSeq == seq && sC.echoSlot == slot) {
        sC.echoSends = 0;                   // (a resend of one answered: answered again)
        return;
    }
    const int ix = SlotIx(slot);            // round K12: each slot's own sequence (co-op: two clients count apart)
    if (sC.srvSeqSeenS[ix] && (short)(seq - sC.srvSeqS[ix]) <= 0)
        return;                             // (an older command arriving late: its successor stands)
    sC.srvSeqSeenS[ix] = 1;
    sC.srvSeqS[ix] = seq;
    sC.srvSeqSeen = 1;
    sC.srvSeq = seq;
    if (PcCtmCoop() && CoopServerCommand(slot, kind, arg, seq, tick))
        return;                             // round K12: the co-op pause, Quit and Transport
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
    case kPcCtmCmdSession:                  // round K14: the map's Yes closed the pause: the world runs, the point
        sC.frozen = 0;                      // at a tick ahead (the client rolls back to it if past)
        sC.wantFreezeAt = -1;
        Echo(slot, kPcCtmCmdResumed, 0, seq, Tick());
        Decide(4, RiderOfSlot(slot), arg, Tick() + kVoteLead);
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
    if (seq & 0x8000) {                     // round K12: the server's own (co-op): the newest stands, a resend late
        if (sC.srvInSeen && (short)(seq - sC.srvInSeq) <= 0)   // behind a newer one is dropped
            return;
        sC.srvInSeen = 1;
        sC.srvInSeq = seq;
    }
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
            HostLog("ctm", "the server froze the world after tick %d (seq %d; here tick %d)%s", sC.inTick, sC.inSeq,
                    Tick(), PcCtmCoop() && Tick() > sC.inTick ? ": past it (the resync's)" : "");
        }
        break;
    case kPcCtmCmdResumed:
        HostLog("ctm", "the server resumed the world after tick %d (seq %d)", sC.inTick, sC.inSeq);
        if (PcCtmCoop())
            sC.frozen = 0;                  // round K12: the partner's Return runs the world again here too
        break;
    case kPcCtmCmdPauseNoted:               // round K12: co-op: the world runs on until the partner pauses too
        HostLog("ctm", "co-op: the server noted the pause (seq %d): the world runs on until the partner pauses",
                sC.inSeq);
        break;
    case kPcCtmCmdTransported:              // round K4: the session ends (the server's goodbye: netgame.cpp)
        HostLog("ctm", "the server %s the Transport (seq %d) at tick %d", sC.inArg == kPcCtmTransportLocked
                ? "refused (the host's record has the event locked)" : sC.inArg == 2 ? "proposed" : sC.inArg ? "took"
                : "refused", sC.inSeq, sC.inTick);
        if (sC.inArg == kPcCtmTransportLocked)
            sC.lockedNs = HostMonotonicNs() + kLockedShowNs;        // round K11b: the notice (this screen's)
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
    if (sC.joinedAt < 0) {                  // round K12b: joining: the state to restore holds what they said
        while (PcNetCareerTake(&slot, &kind, &arg, &seq, &tick)) {
        }
        return;
    }
    while (PcNetCareerTake(&slot, &kind, &arg, &seq, &tick)) {
        if (!PcNetIsServer() && sC.joinedAt > 0 && tick <= sC.joinedAt && kind == kPcCtmCmdMissionAt)
            continue;                       // round K12b: in the snapshot a join restored
        if (PcNetIsServer())
            ServerCommand(slot, kind, arg, seq, tick);
        else if (!PcCtmMissionClientEcho(kind, arg, seq, tick)     // round K10: a co-op answer's tick
                 && !ClientSchedEcho(kind, arg, seq, tick))         // round K12: a park's or a proposal's tick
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
    for (int i = 0; PcNetIsServer() && i < sC.outs; i++) {  // round K12: the co-op echoes, each to its slot
        WCfg::Out& o = sC.out[i];
        if (o.sends < kEchoSends && ++o.frames >= kResend) {
            o.frames = 0;
            o.sends++;
            PcNetCareerSend(o.slot, o.kind, o.arg, o.seq, o.tick);
        }
    }
}

} // namespace

const char* PcHubCtmEventName(int location, int event);     // pc/hub/hubctm.cpp (round K15)

extern "C" int PcCtmWorldOn(void)
{
    return sC.on && PcCtmOn();
}

/**
 * Round K14's test (SSX3_CTM_RESET_LOG=1, offline and online): a rider's reset button press (cRider::checkForReset,
 * @p pressed 1) and, 60 AI ticks later (@p pressed 0, each rider's update), where the reset put it: the race's location
 * and how far it moved (offline the reset puts the rider back on the location it rides, the path system the stream
 * loaded last).
 */
extern "C" void PcCtmResetTest(struct cRider* rider, int pressed)
{
    static int sOn = -1, sAt[kResetRiders];
    static float sPos[kResetRiders][3];
    if (sOn < 0) {
        const char* e = getenv("SSX3_CTM_RESET_LOG");
        sOn = e && *e == '1';
        memset(sAt, -1, sizeof sAt);
    }
    if (!sOn || !rider || !SSXApp || !SSXApp->Game || !SSXApp->Game->AI)
        return;
    const int r = rider->mAIIndex, tick = SSXApp->Game->AI->AITick;
    if (r < 0 || r >= kResetRiders)
        return;
    const t4Vector* p = rider->getPosition();
    if (pressed) {
        if (sAt[r] >= 0)
            return;
        sAt[r] = tick;
        sPos[r][0] = p->x, sPos[r][1] = p->y, sPos[r][2] = p->z;
        HostLog("ctm", "reset test: rider %d's reset at AI tick %d at location %d, (%.0f %.0f %.0f)", r, tick,
                cBENewRaceInterface_newRace.iLocationIdx, p->x, p->y, p->z);
    } else if (sAt[r] >= 0 && tick >= sAt[r] + 60) {
        const float dx = p->x - sPos[r][0], dy = p->y - sPos[r][1], dz = p->z - sPos[r][2];
        HostLog("ctm", "reset test: rider %d at AI tick %d (the reset's + %d) at location %d, (%.0f %.0f %.0f): "
                "moved %.0f", r, tick, tick - sAt[r], cBENewRaceInterface_newRace.iLocationIdx, p->x, p->y, p->z,
                __builtin_sqrtf(dx * dx + dy * dy + dz * dz));
        sAt[r] = -1;
    }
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
    // round K12 (tests): rider R at a lodge's door at race tick T (its location a lodge's; every machine: simulation)
    const char* lt = getenv("SSX3_CTM_LODGE_TEST");
    sC.lodges = 0;
    while (lt && *lt && humans == 2 && sC.lodges < 8) {
        int* e = sC.lodge[sC.lodges];
        e[1] = 0;
        if (sscanf(lt, "%d:%d", &e[0], &e[1]) < 1)
            break;
        sC.lodges++;
        lt = strchr(lt, ',');
        lt += lt ? 1 : 0;
    }
    sW.gateRider = -1;
    sW.voteRider = -1;                      // round K12
    sW.voteOutRider = -1;
    sW.gateOutRider = -1;
    const char* tt = getenv("SSX3_CTM_TRANSPORT_TEST");     // round K4 (a client or offline): "tick:location[:start]"
    sC.transportStart = -1;
    if (!tt || sscanf(tt, "%d:%d:%d", &sC.transportAt, &sC.transportLoc, &sC.transportStart) < 2)
        sC.transportAt = -1;
    const char* st = getenv("SSX3_CTM_SESSION_TEST");       // round K14 (a client or offline): "tick:point"
    if (!st || sscanf(st, "%d:%d", &sC.sessionAt, &sC.sessionId) < 2)
        sC.sessionAt = -1;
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
    const int target = arg & 0xFF;
    if (kind == kPcCtmBoundaryTransport && (target != location || (target >= kBackcountryFirst
                                                                    && target <= kBackcountryLast)))
        ClearFirstTime(-1);         // round K14: offline's Transport loads the target (UserSelect -> SectionLoad)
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
    case kPcCtmBoundaryRegroup:             // round K12
        snprintf(sC.boundaryWhy, sizeof sC.boundaryWhy, "boundary: the regroup at location %d", sW.boundaryLoc);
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

extern "C" int PcCtmWorldNext(int slot, int* location, int* event)
{
    *location = -1;
    *event = 0;
    if (slot < 0 || slot > 1)
        return kPcCtmNextNone;
    *location = sW.boundaryLoc;
    switch (sW.boundary) {
    case kPcCtmBoundaryEvent:
        return kPcCtmNextEvent;
    case kPcCtmBoundaryRegroup:
        return kPcCtmNextWorld;
    case kPcCtmBoundaryStation:                 // round COLODGE: both into the lodge
        return PcCtmCoop() && sW.boundaryArg == kUserSelect ? kPcCtmNextLodge : kPcCtmNextNone;
    case kPcCtmBoundaryTransport: {
        const int kind = PcCtmTransportEvent(sW.boundaryArg);
        *location = sW.boundaryArg & 0xFF;
        *event = kind > 0 ? kind : 0;
        return kind > 0 || (kind == 0 && *location < kBackcountryFirst) ? kPcCtmNextEvent : kPcCtmNextWorld;
    }
    default:
        return kPcCtmNextNone;
    }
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
    const int press = AnswerPress(partner, &sW.gateHeld);
    const int left = sW.gateTick + kGateAskTicks - AiTick();
    if (!(press & 3) && left > 0)
        return;
    const int join = (press & 1) != 0;
    if (First())
        HostLog("ctm", "co-op: tick %d: rider %d %s the gate's ask (rider %d's, mode %d at location %d)%s", Tick(),
                partner, join ? "joins" : press & 2 ? "declines (Not now)" : "did not answer", sW.gateRider,
                sW.gateMode, sW.gateLoc, join ? ": the event for both" : ": the start cancelled for both");
    const int mode = sW.gateMode, loc = sW.gateLoc;
    sW.gateOutRider = sW.gateRider;
    sW.gateOutcome = join ? 1 : press & 2 ? 2 : 3;
    sW.gateEnd = AiTick();
    sW.gateRider = -1;
    if (join)
        PcCtmBoundary(kPcCtmBoundaryEvent, mode, loc);
}

extern "C" int PcCtmGateAsk(int mode, int location, int rider)
{
    if (PcCtmWorldOn() && !PcCtmCoop() && PcCtmStartPoint() == kPcCtmStartBottom && AiTick() < kGatePassTicks) {
        // round K18b: Crow's Nest's last Session point is its gate: alone, each event there led straight into the next
        if (First())
            HostLog("ctm", "AI tick %d: the event gate at location %d (mode %d) passes: the rider comes from its event",
                    AiTick(), location, mode);
        return 1;
    }
    if (!PcCtmWorldOn() || !PcCtmCoop())
        return 0;                           // (solo: the gate's boundary at once, as before)
    if (sW.boundary || sW.gateRider >= 0 || rider < 0 || rider > 1)
        return 1;                           // (one ask at a time; a boundary pending: nothing more)
    if (AwayNow(rider) & kNetSlotAuto)
        return 1;                           // round CTMDROP1: the bot starts no event
    if (sW.parked[rider] || sW.voteRider >= 0) {
        if (First() && sC.parkLogged[rider]++ < 4)   // round K12: a parked rider's gate, a gate under a proposal:
            HostLog("ctm", "co-op: rider %d at an event gate (location %d) with %s: ignored", rider, location,
                    sW.voteRider >= 0 ? "a proposal open" : "the rider parked");     // ignored
        return 1;
    }
    if (sW.parked[1 - rider])
        return 0;                           // round K12: the partner away: the gate's boundary at once, as solo (the
                                            // hub's event for the riders who ride)
    if (PcCtmMissionHolds(1 - rider)) {     // round COCHAL: as a Transport's (OpenVote): the partner is not asked
        if (First() && sW.gateOutcome != kVoteBusy)
            HostLog("ctm", "co-op: AI tick %d: rider %d at an event gate (location %d): not asked, rider %d has a Big "
                    "Challenge", AiTick(), rider, location, 1 - rider);
        if (sW.gateOutcome != kVoteBusy || AiTick() - sW.gateEnd >= kVoteShowTicks)
            sW.gateTick = AiTick();         // (its card's number)
        sW.gateMode = mode;
        sW.gateLoc = location;
        sW.gateOutRider = rider;
        sW.gateOutcome = kVoteBusy;
        sW.gateEnd = AiTick();
        return 1;
    }
    sW.gateRider = rider;
    sW.gateMode = mode;
    sW.gateLoc = location;
    sW.gateTick = AiTick();
    sW.gateHeld = AnswerPad(1 - rider);
    if (First())
        HostLog("ctm", "co-op: AI tick %d: rider %d at an event gate (mode %d, location %d): the partner's card (Join "
                "/ Not now, %d s)", AiTick(), rider, mode, location, kGateAskTicks / 60);
    return 1;
}

/** What this player answered to prompt @p n (outcome @p out: 1 yes, 2 no, 3 none in time): its sound, once. */
void AnswerSound(int kind, int n, int out, const char* what)
{
    PcUiSoundOnce(out == 1 ? kPcUiAccept : out == 2 ? kPcUiDecline : kPcUiRefused,
                  0x60000000 | kind << 24 | (n & 0xFFFFFF), what);
}

/** 1 once a prompt opened or closed at AI tick @p ai is confirmed (online: no rollback undoes it). */
int Sure(int ai)
{
    return !PcNetSessionOn() || Tick() - (AiTick() - ai) <= PcNetConfirmedTick();
}

/** A question's card for its two riders: @p asker's (its wait, then the partner's answer @p out), the partner's (its
 *  buttons). */
void AskCard(PcCard* c, int kind, int key, int asks, const char* partner, const char* place, int left, int out)
{
    static const char* const kAnswer[4] = {"", "Yes", "No", "No answer"};
    c->key = kind << 24 | (key & 0xFFFFFF);
    char count[8];
    PcCountText(left, count, sizeof count);
    if (!asks) {
        snprintf(c->line[0], sizeof c->line[0], kind == 14 ? "%s wants to go in" : "%s", partner);
        snprintf(c->line[1], sizeof c->line[1], "%s", place);
        snprintf(c->buttons, sizeof c->buttons, "@cross %s   @triangle No   %s", kind == 13 ? "Join" : "Yes", count);
        c->sound = kind == 10 ? kPcUiTransport : kPcUiAsk;
        return;
    }
    snprintf(c->line[0], sizeof c->line[0], "%s", place);
    c->dark = kind == 14 && !out ? 0 : 2;       // (round COLODGE: at the lodge's door the wait is the news)
    c->key += out ? 2 << 24 : 1 << 24;
    if (out == kVoteBusy)
        snprintf(c->line[1], sizeof c->line[1], "%s is on a Big Challenge", partner);
    else if (out)
        snprintf(c->line[1], sizeof c->line[1], "%s: %s", partner, kAnswer[out & 3]);
    else
        snprintf(c->line[1], sizeof c->line[1], "Waiting for %s   %s", partner, count);
    c->sound = !out ? kPcUiAccept : out == 1 ? kPcUiNews : kPcUiRefused;
}

extern "C" int PcCtmGateCard(struct PcCard* c)
{
    const int view = PcNetViewRider();
    if (!PcCtmCoop() || view < 0 || view > 1 || !c)
        return 0;
    char partner[32];
    PcCtmPartnerName(1 - view, partner, sizeof partner);
    if (!PcCtmWorldRiderParked(1 - view) && PcNetWaitsForPartner(PcCtmCareerSlot(1 - view))) {
        // round CTMDROP1: the partner's connection is gone (from 0.5 s; parked, the notice says it dropped)
        static unsigned long long lastNs;
        static int n;
        const unsigned long long now = HostMonotonicNs();
        n += now - lastNs > 2000000000ull;      // (one wait: the partner's link may flicker)
        lastNs = now;
        snprintf(c->head, sizeof c->head, "CONNECTION");
        snprintf(c->line[0], sizeof c->line[0], "Waiting for %s", partner);
        c->key = 16 << 24 | n;
        c->sound = kPcUiNews;
        return 1;
    }
    if (!PcCtmWorldOn())
        return PcCtmEventVoteCard(c);       // round COCHAL: an event's End Event, Restart Event
    if (sC.lockedNs && HostMonotonicNs() < sC.lockedNs && sW.voteRider < 0) {
        // round K11b: this player's Transport to a backcountry event the host's record has locked (not simulation
        // state: this screen's notice only)
        snprintf(c->head, sizeof c->head, "TRANSPORT");
        snprintf(c->line[0], sizeof c->line[0], "Event locked");
        c->key = 17 << 24 | (int)(sC.lockedNs / 1000000ull & 0xFFFFFF);
        c->sound = kPcUiRefused;
        return 1;
    }
    const int parked = PcCtmWorldRiderParked(1 - view);
    if (sW.voteRider < 0 && sW.voteOutRider == 1 - view && sW.voteOutcome && sW.voteOutcome != kVoteBusy
        && AiTick() - sW.voteEnd < kVoteShowTicks
        && !parked)
        AnswerSound(1, sW.voteTick, sW.voteOutcome, sW.voteLodge ? "LODGE, own answer"
                                                                       : "TRANSPORT, own answer");
    if (sW.gateRider < 0 && sW.gateOutRider == 1 - view && sW.gateOutcome && sW.gateOutcome != kVoteBusy
        && AiTick() - sW.gateEnd < kVoteShowTicks
        && !parked)
        AnswerSound(2, sW.gateTick, sW.gateOutcome, "event gate, own answer");
    if ((sW.voteRider >= 0 && Sure(sW.voteTick))
        || (sW.voteRider < 0 && sW.voteOutRider == view && sW.voteOutcome && !parked && Sure(sW.voteEnd)
            && AiTick() - sW.voteEnd < kVoteShowTicks)) {
        // round K12: a Transport proposal: the partner's card (Yes / No), the proposer's wait, its answer
        const int left = (sW.voteTick + kVoteTicks - AiTick() + 59) / 60, loc = sW.voteArg & 0xFF;
        const char* place = PlaceName(loc);
        // round K15: which event: a course's own, or a backcountry's (kinds 4-11)
        const int kind = sW.voteLodge ? -1 : PcCtmTransportEvent(sW.voteArg);
        char where[64];
        snprintf(where, sizeof where, "%s%s%s", place[0] ? place : "the mountain", kind >= 0 ? " - " : "",
                 kind >= 0 ? PcHubCtmEventName(loc, kind) : "");
        snprintf(c->head, sizeof c->head, "%s", sW.voteLodge ? "LODGE" : "TRANSPORT");
        AskCard(c, sW.voteLodge ? 14 : 10, sW.voteTick, sW.voteRider < 0 || view == sW.voteRider, partner, where,
                left < 0 ? 0 : left, sW.voteRider < 0 ? sW.voteOutcome : 0);
        return 1;
    }
    const int open = sW.gateRider >= 0;
    if (!(open ? Sure(sW.gateTick) : sW.gateOutRider == view && sW.gateOutcome && !parked && Sure(sW.gateEnd)
                                     && AiTick() - sW.gateEnd < kVoteShowTicks))
        return 0;
    const int left = (sW.gateTick + kGateAskTicks - AiTick() + 59) / 60;
    snprintf(c->head, sizeof c->head, "%s", PcHubCtmEventName(sW.gateLoc, sW.gateMode));
    for (char* p = c->head; *p; p++)
        if (*p >= 'a' && *p <= 'z')
            *p -= 32;
    AskCard(c, 13, sW.gateTick, !open || view == sW.gateRider, partner, EventName(sW.gateLoc), left < 0 ? 0 : left,
            open ? 0 : sW.gateOutcome);
    return 1;
}

extern "C" int PcCtmWorldRiderLocation(int rider)
{
    return !PcCtmWorldOn() ? -1 : rider == 0 ? sW.loc : rider == 1 && PcCtmCoop() ? sW.loc1 : -1;
}

/** Round K15 (tests: SSX3_CTM_COOP_OFFER's id N under 1000): the N-th Big Challenge (from 1) of rider @p rider's
 *  location, by the sections' order. @return its id, or 0 */
extern "C" unsigned int PcCtmWorldMissionOf(int rider, int nth)
{
    const int loc = PcCtmWorldRiderLocation(rider);
    if (loc < 0 || !WM() || !WM()->World)
        return 0;
    const int n = (int)WM()->World->m_pWorldCache->m_WorldView.getNumSections();
    for (int i = 0; i < n; i++)
        for (int k = 0, m = HasSection(loc, i) ? (int)WM()->World->getNumMissionScripts(i) : 0; k < m; k++)
            if (--nth <= 0)
                return ((const tWScriptMissionData*)(unsigned long)WM()->World->getMissionScripts(i))[k].ProcessId;
    return 0;
}

/** Round K15 (pc/testctl.cpp's where): rider @p rider's position. @return 1 with @p xyz */
extern "C" int PcCtmRiderPlace(int rider, float* xyz)
{
    const cRider* r = PcCtmWorldOn() ? RiderOf(rider) : 0;
    if (!r)
        return 0;
    xyz[0] = r->mPosition.x, xyz[1] = r->mPosition.y, xyz[2] = r->mPosition.z;
    return 1;
}

extern "C" int PcCtmWorldPoolOf(int location, unsigned int* ids)
{
    return PcCtmWorldOn() && location >= 0 && location < kLocations ? PoolOf(location, -1, ids) : 0;
}

static void StopHold(int rider);             // (below, beside PcCtmWorldStopPad)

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
    StopHold(0);                            // round COCHAL: a rider a question stops, on a slope
    StopHold(1);
    GateTick();                             // round K11: the partner's answer to a gate's ask
    for (int i = 0; i < sC.lodges; i++)
        if (Tick() == sC.lodge[i][0]) {
            const int r = sC.lodge[i][1] & 1, here = PcCtmWorldRiderLocation(r);
            const int at = here >= kHubFirst && here <= kHubLast ? here : kHubFirst;   // (a course: the first station's)
            if (First())
                HostLog("ctm", "SSX3_CTM_LODGE_TEST: tick %d: rider %d at a lodge's door (location %d)", Tick(), r, at);
            PcCtmWorldLodgeDoor(r, 4, at);
        }
    SchedDue();                             // (round K14: solo too: a Session point)
    if (PcCtmCoop()) {                      // round K12: the parks and proposals due, a proposal's answer, the held
        VoteTick();
        AwayTick();                         // round CTMDROP1: a drop's park, a return
        HoldParked();
    }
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
            same = ids[i] == pool->InstIds[i].m_uiRID;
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
        if (!PcCtmCoop())                   // (round K12: co-op's was told ahead, at the second pause)
            Echo(sC.freezeSlot, kPcCtmCmdFrozen, 0, sC.freezeSeq, Tick());
        HostLog("ctm", "the world freezes after tick %d (%s)", Tick(), PcCtmCoop() ? "both co-op players paused"
                : "the solo pause");
    }
    if (sC.frozen && sC.resumeWait) {       // round K12: a co-op Return: run once both clients' next inputs are in
        int in = 1;
        for (int p = 0; p < 2 && in; p++) {
            const int slot = PcCtmCareerSlot(p);
            const int held = slot >= 0 ? sC.heldTickS[SlotIx(slot)] : 0;
            if (slot >= 0 && !PcCtmWorldRiderParked(p) && PcNetServerSlotState(slot) == 0)
                in = PcNetServerSlotHasInput(slot, (held > Tick() ? held : Tick()) + 1);
        }
        const unsigned long long ms = (HostMonotonicNs() - sC.resumeNs) / 1000000ull;
        if (in || ms >= kResumeWaitMs) {
            HostLog("ctm", "co-op: the world runs again after tick %d (%s after %llu ms)", Tick(),
                    in ? "both clients' inputs in" : "the wait's limit", ms);
            sC.frozen = 0;
            sC.resumeWait = 0;
        }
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
    PcCtmGearFrame();                       // round LODGE1: a lodge visit's new clothes (pc/ctm/gear.cpp)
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
    if (sC.sessionAt >= 0 && game && Tick() >= sC.sessionAt && !(PcNetSessionOn() && PcNetIsServer())) {
        HostLog("ctm", "SSX3_CTM_SESSION_TEST: Session point %d at tick %d", sC.sessionId, Tick());
        sC.sessionAt = -1;
        PcHook_ctm_session(sC.sessionId);   // (the map's Yes)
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
    int cover;
    if (!sC.authority && sC.menuAt >= 0 && game && (sC.menuFrame > 0 || (Tick() >= sC.menuAt
        && !PcNetCatchUpCover(&cover) && !PcCtmWorldRiderParked(RiderOfSlot(PcRaceLocalSlot()))))) {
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
    if (PcCtmCoop()) {                      // round K12 (CTM3_TECH.md 11): the world runs on under one player's menu
        sC.localPause = open != 0;          // (its rider on neutral pads) and freezes when both pause: the server's
        if (open) {                         // Frozen holds it here (PcCtmPauseHolds), either one's Return ends it
            sC.menuSeen = 0;
            Command(kPcCtmCmdPause, 0);
        } else {
            sC.frozen = 0;
            Command(kPcCtmCmdResume, 0);
        }
        return;
    }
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
    // EVENT: the map entry's game event + 1 (0 none). A course's event (a Race, K5; Slopestyle, Super Pipe or Big
    // Air, K3d) sends kPcCtmStartEvent: the hub starts the course's event segment; a backcountry event's (5-12: kinds
    // 4-11) its own start (round K3e); anything else is the world at the location
    const int kind = event - 1;
    const int start = kind >= kGAMEEVENT_RACE && kind <= kGAMEEVENT_BIGAIR ? kPcCtmStartEvent
                      : PcCtmPeakKindOf(kind) != kPcCtmPeakNone ? kPcCtmStartEventKind + kind : -1;
    HostLog("ctm", "the map's Transport to location %d%s at tick %d", location,
            start == kPcCtmStartEvent ? ", its event" : start >= 0 ? ", a backcountry event" : "", Tick());
    PcCtmLocalPause(0);                     // (its resume is overtaken: the Transport unfreezes the server's world)
    if (location >= 0 && location < kLocations - 1)
        Command(kPcCtmCmdTransport, PcCtmTransportArg(location, start));
    return 1;
}

/**
 * Hook ctm_session (cOVState_MAP::onWidgetEvent, the Session map's Yes): in an online career's world segment the
 * session point is a career command (that rider's, at a stamped tick: Session above), not the offline state change.
 * @param id  the session point (startpoint type 2)
 * @return 1 (taken: the map closes as the offline Yes, with no state change) in a career world, else 0
 */
extern "C" int PcHook_ctm_session(int id)
{
    if (!PcCtmWorldOn())
        return 0;
    HostLog("ctm", "the map's Session point %d at tick %d", id, Tick());
    PcCtmLocalPause(0);                     // (its resume is overtaken: the command unfreezes the server's world)
    Command(kPcCtmCmdSession, id);
    return 1;
}

extern "C" int PcCtmSessionRow(void)
{
    return PcCtmWorldOn() && !sW.boundary && !PcCtmMissionHolds(PcNetViewRider())
           && (!PcCtmCoop() || PcNetViewRider() != 1 || sW.loc1 == sW.loc);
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
        if (kind == kPcCtmBoundaryRegroup && PcCtmCoop() && sW.parked[0] && !sW.parked[1] && sW.loc1 >= 0)
            sW.boundaryLoc = sW.loc1;       // round K12: the regroup at the staying rider's location
        sW.boundaryTick = AiTick();
    }
    char why[160];
    PcCtmBoundaryDue(why, sizeof why);
    PcRaceSessionOver(why);
}

extern "C" int PcCtmWorldRiderParked(int rider)
{
    return PcCtmWorldOn() && PcCtmCoop() && rider >= 0 && rider < 2 ? sW.parked[rider] : 0;
}

extern "C" int PcCtmWorldRiderStop(int rider)
{
    if (!PcCtmWorldOn() || !PcCtmCoop() || rider < 0 || rider > 1 || sW.parked[rider])
        return kPcCtmStopNone;
    if (sW.voteRider == rider && sW.voteLodge && !sW.boundary)
        return kPcCtmStopLodge;
    return PcCtmMissionAsks(rider) ? kPcCtmStopChallenge : kPcCtmStopNone;
}

extern "C" void PcCtmWorldStopPad(int slot, float* v, int n)
{
    const int k = PcCtmWorldRiderStop(RiderOfSlot(slot));
    cRider* r = k ? (cRider*)RiderOf(RiderOfSlot(slot)) : 0;
    if (!r || !v || n <= kPadLeftDown)
        return;
    memset(v, 0, (size_t)n * sizeof *v);
    if (r->getControlState() == CS_Cruise)  // (elsewhere the stick back pitches the rider or leans on the rail)
        v[kPadLeftDown] = 1.0f;
}

/**
 * The end of a stop on a slope. The brake alone stops a rider within about 1.5 s on any street, but the game holds one
 * still only below 30 degrees (groundmotion.cpp). On a steeper one (Metro-City's: 45 to 50) it creeps, slips sideways,
 * after some seconds rolls backwards (which lets the brake go), turns and brakes again. So once the brake is on and the
 * rider slow, what is left of its speed is taken off, as the finish line's stop does (cFinishLineControl). Not on a
 * wall (over 60 degrees): there it slides on to a flatter place. Simulation: once a tick on every machine.
 */
static void StopHold(int rider)
{
    const float kFrom = 4000.0f, kOff = 150.0f, kMinZ = 0.5f;
    cRider* r = PcCtmWorldRiderStop(rider) ? (cRider*)RiderOf(rider) : 0;
    if (!r || r->getControlState() != CS_Cruise || r->getMotionState() != MS_Ground || r->mGroundNormal.z < kMinZ
        || (r->Brake.cur < 0.5f && r->Brake.cur > -0.5f))
        return;
    t4Vector v = r->mVelocity - r->GroundVelocity;
    const float speed = Vec4Length(v);
    if (speed > kFrom)
        return;
    v *= speed > kOff ? 1.0f - kOff / speed : 0.0f;
    r->mVelocity = r->GroundVelocity + v;
}

extern "C" int PcCtmWorldCommitsRider(int rider, unsigned int seq)
{
    return !(PcCtmWorldRiderParked(rider) && seq > sW.parkSeq[rider]);
}

extern "C" void PcCtmWorldSetAway(int slot, int tick, int flags)
{
    const int k = PcCtmWorldAwayMatters() && tick >= 0 ? RiderOfSlot(slot) : -1;
    if (k < 0)
        return;
    sAway[k][tick % kAwayRing].tick = tick;
    sAway[k][tick % kAwayRing].flags = flags & (kNetSlotAuto | kNetSlotAbsent);
}

extern "C" int PcCtmWorldAwayMatters(void)
{
    return PcCtmWorldOn() && PcCtmCoop();
}

extern "C" int PcCtmWorldRiderAuto(int rider)
{
    return PcCtmWorldAwayMatters() && (AwayNow(rider) & kNetSlotAuto) != 0;
}

extern "C" int PcCtmWorldParkTick(int rider)
{
    return PcCtmWorldRiderParked(rider) ? sW.parkTick[rider] : -1;
}

extern "C" int PcCtmWorldUnparkLater(int slot)
{
    const int k = RiderOfSlot(slot);
    if (!PcCtmWorldOn() || !PcCtmCoop() || k < 0 || !sW.parked[k])
        return 0;
    for (int i = 0; i < sC.scheds; i++)
        if (sC.sched[i].kind == 3 && sC.sched[i].slot == k && sC.sched[i].tick > Tick())
            return 1;                       // (already scheduled)
    const int ver = PcCtmSwapCount(k);      // round LODGE1: its last visit's career, when it is a new one
    Decide(3, k, ver > PcCtmSwapNow(k) ? ver : 0, Tick() + kParkLead);
    return 1;
}

/** Scheduled command @p c as its echo to the clients: the kind, the argument. */
static void EchoOf(const WCfg::Sched& c, int* kind, int* arg)
{
    *kind = c.kind == 3 ? kPcCtmCmdUnparkAt : c.kind == 4 ? kPcCtmCmdSessionAt
            : c.slot ? kPcCtmCmdVoteAt1 : kPcCtmCmdVoteAt0;
    *arg = c.kind == 2 ? c.arg : c.slot | c.arg << 1;
}

extern "C" void PcCtmWorldJoinEchoes(int slot, int tick)
{
    for (int i = 0; i < sC.scheds; i++) {
        const WCfg::Sched& c = sC.sched[i];
        if (c.tick <= tick)
            continue;
        int k, a;
        EchoOf(c, &k, &a);
        OutQueue(slot, k, a, c.seq, c.tick);
        HostLog("ctm", "co-op: the scheduled command of tick %d (kind %d) told to slot %d again (its snapshot join of "
                "tick %d)", c.tick, c.kind, slot, tick);
    }
}

extern "C" int PcCtmWorldSchedList(int tick, int (*out)[4], int max)
{
    int n = 0;
    for (int i = 0; i < sC.scheds && n < max; i++)
        if (sC.sched[i].tick > tick) {
            EchoOf(sC.sched[i], &out[n][0], &out[n][1]);
            out[n][2] = sC.sched[i].seq;
            out[n++][3] = sC.sched[i].tick;
        }
    return n;
}

extern "C" void PcCtmWorldSchedTake(int kind, int arg, int seq, int tick)
{
    if (!PcCtmMissionClientEcho(kind, arg, seq, tick))
        ClientSchedEcho(kind, arg, seq, tick);
}

extern "C" void PcCtmWorldJoined(int tick)
{
    sC.joinedAt = tick;
}

extern "C" int PcCtmWorldLodgeDoor(int rider, int cmd, int location)
{
    if (!PcCtmWorldOn() || !PcCtmCoop() || cmd != kUserSelect || location < kHubFirst || location > kHubLast
        || rider < 0 || rider > 1)
        return 0;
    if (sW.parked[rider] || (AwayNow(rider) & kNetSlotAuto) || PcCtmStationSkip(rider, cmd, location) || sW.boundary)
        return 1;                           // (a parked rider opens nothing, nor does the bot, nor who comes from it)
    const int free = AiTick() >= sW.doorFree[rider];
    sW.doorFree[rider] = AiTick() + kDoorAgainTicks;        // (one question a visit to the door)
    if (sW.parked[1 - rider]) {             // (the partner's connection is gone: nobody to ask)
        if (First())
            HostLog("ctm", "co-op: rider %d at the lodge's door (location %d), the partner gone: in, on its own", rider,
                    location);
        PcCtmBoundary(kPcCtmBoundaryStation, cmd, location);
    } else if (free) {
        OpenVote(rider, location, 1);
    }
    return 1;
}

extern "C" int PcCtmWorldRegroupReady(unsigned long long sinceNs)
{
    if (!PcCtmWorldOn())
        return 0;
    if (!PcCtmCoop())
        return 1;
    const bool waited = (HostMonotonicNs() - sinceNs) / 1000000000ull >= (unsigned long long)kRegroupWaitS;
    for (int k = 0; k < 2 && !waited; k++)
        if (!sW.parked[k] && PcCtmMissionRunning(k)) {
            if (!sC.regroupLogged++)
                HostLog("ctm", "co-op: the regroup waits for rider %d's Big Challenge (at most %d s)", k,
                        kRegroupWaitS);
            return 0;
        }
    return 1;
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
                     sW.gateRider, sW.gateMode, sW.gateLoc, sW.gateTick, sW.gateHeld, sW.parked[0], sW.parked[1],
                     sW.parkTick[0], sW.parkTick[1], sW.voteRider, sW.voteArg, sW.voteTick, sW.voteHeld,
                     sW.voteOutcome, sW.voteEnd, sW.awayTicks[0], sW.awayTicks[1], sW.trails[0], sW.trails[1],
                     sW.voteLodge, sW.doorFree[0], sW.doorFree[1]};
    const unsigned int n = PcCtmCoop() ? 30 : 6;    // (round K9: the partner's two, K11: the gate's ask, K12: the
                                                    // parks and the proposal, in co-op only)
    for (unsigned int i = 0; i < n; i++)
        h = (h ^ (unsigned int)w[i]) * 16777619u;
    for (int i = 0; i < sW.n; i++)
        h = (h ^ sW.id[i] ^ ((unsigned int)sW.ws[i] << 24)) * 16777619u;
    return h;
}
